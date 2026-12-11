/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FTimeline — "what just happened" query over recent structured events
 * (spec FR-014, task T-019, catalog AJ-24).
 *
 * The timeline stores ordered copies of the structured events emitted by the
 * S2 telemetry stream (`Telemetry/EventStream.h`). Three inputs are supported:
 *
 *   - Record(Tick, FTelemetryEvent): append an in-process event; the timeline
 *     assigns a monotonically increasing sequence number.
 *   - Append(FTimelineEvent): append an already-numbered event.
 *   - IngestJsonlFile(Path): read a JSONL file produced by FEventStream and
 *     append every line. The tick comes from a `tick` field when the caller put
 *     a numeric one there, otherwise from the 1-based line index so the file
 *     order is preserved.
 *
 * Query() returns the matching events ordered by (tick, sequence). A "tail"
 * query keeps only the most recent MaxEvents matches, which is exactly the
 * "what just happened" view. Newest-first order is available for callers that
 * want the freshest event at index 0.
 *
 * The class is a plain in-memory container: it is not synchronized and is
 * intended for a single writer (the event-producing thread) plus readers that
 * do not mutate concurrently. The header is device-free; the implementation
 * lives in Private/Observe/TimelineQuery.cpp.
 */

#pragma once

#include "Core/Container/ContainerDefinition.h"
#include "Core/String.h"
#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"
#include "Telemetry/EventStream.h"

namespace hlvm
{
	/**
	 * One event on the timeline. CorrelationId is copied from the source stream
	 * when known so the query result can be joined with the JSONL log.
	 */
	struct FTimelineEvent
	{
		TUINT64					  Tick = 0;
		TUINT64					  Sequence = 0;
		FString					  CorrelationId;
		FString					  Type;
		FString					  Severity = FString(TXT("info"));
		FString					  Message;
		TVector<FTelemetryField>  Fields;

		/** Value of the first field named Key, or an empty string. */
		HLVM_NODISCARD FString GetField(const FString& Key) const;
	};

	/**
	 * Filter for a timeline query. Empty Type / Severity match everything.
	 * MaxEvents == 0 means "all matching events".
	 */
	struct FTimelineQuery
	{
		bool	bHasFromTick = false;
		TUINT64 FromTick = 0;
		bool	bHasToTick = false;
		TUINT64 ToTick = 0;
		FString Type;
		FString Severity;

		/** Keep only the most recent N matches; 0 keeps every match. */
		TUINT64 MaxEvents = 0;

		/** Order the kept events newest first instead of oldest first. */
		bool bNewestFirst = false;
	};

	/**
	 * Result of a timeline query. MatchedEvents counts every event that passed
	 * the filters before the tail was trimmed; bTruncated is true when the tail
	 * dropped matches.
	 */
	struct FTimelineQueryResult
	{
		TVector<FTimelineEvent> Events;
		TUINT64					MatchedEvents = 0;
		bool					bTruncated = false;
	};

	/**
	 * Append-only timeline with filtering and tail queries.
	 */
	class FTimeline final
	{
	public:
		FTimeline() = default;

		/** Append a telemetry event; assigns the next sequence number. */
		HLVM_NODISCARD FTimelineEvent Record(TUINT64 Tick, const FTelemetryEvent& Event);

		/** Append with an explicit correlation id. */
		HLVM_NODISCARD FTimelineEvent Record(TUINT64 Tick, const FString& CorrelationId,
			const FTelemetryEvent& Event);

		/**
		 * Append an event. A Sequence of 0 is replaced with the next sequence
		 * number; a non-zero Sequence advances the allocator past it.
		 */
		void Append(const FTimelineEvent& Event);

		void Clear();

		HLVM_NODISCARD TUINT64 NumEvents() const;

		HLVM_NODISCARD const TVector<FTimelineEvent>& GetEvents() const;

		/** Filter and order events; MaxEvents keeps the most recent tail. */
		HLVM_NODISCARD FTimelineQueryResult Query(const FTimelineQuery& InQuery) const;

		/** Convenience wrapper for the last MaxEvents events, oldest first. */
		HLVM_NODISCARD FTimelineQueryResult RecentTail(TUINT64 MaxEvents) const;

		/**
		 * Parse a JSONL file written by FEventStream and append every line.
		 * Returns the number of events appended, or -1 when the file cannot be
		 * opened or contains a malformed / non-object line.
		 */
		HLVM_NODISCARD TINT64 IngestJsonlFile(const FString& FilePath);

	private:
		TVector<FTimelineEvent> mEvents;
		TUINT64					mNextSequence = 1;
	};
} // namespace hlvm
