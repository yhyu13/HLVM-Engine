/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FEventStream — JSONL structured event stream (spec FR-007).
 *
 * Contract:
 *   - One JSON object per line (JSONL); every line parses on its own.
 *   - Every line carries a `correlation_id` shared by all events of one stream
 *     so an orchestrator can join events from a single run.
 *   - Machine-specific absolute paths are redacted before serialization:
 *     the project root becomes `$PROJECT_ROOT` and any other absolute path
 *     becomes `<redacted-path>`. URLs (`http:`, `https:`) are left intact.
 *   - Writes are serialized by an internal mutex; Emit may be called from
 *     multiple threads. IO failure is reported through the bool return, never
 *     through an exception.
 *
 * This header is an interface (Public/); the implementation lives in
 * Private/Telemetry/EventStream.cpp.
 */

#pragma once

#include "Core/String.h"
#include "Core/Container/ContainerDefinition.h"

#include <fstream>
#include <mutex>

namespace hlvm
{
	/**
	 * One key/value pair on an event. Keys and values are redacted and
	 * JSON-escaped before they reach the output file.
	 */
	struct FTelemetryField
	{
		FString Key;
		FString Value;
	};

	/**
	 * One structured event. Type is required; Severity defaults to "info".
	 */
	struct FTelemetryEvent
	{
		FString				 Type;
		FString				 Severity = FString(TXT("info"));
		FString				 Message;
		TVector<FTelemetryField> Fields;
	};

	/**
	 * Append-only JSONL writer with a stable correlation id.
	 */
	class FEventStream final
	{
	public:
		/** Schema tag written on every line. */
		static constexpr const char* SchemaId = "hlvm.telemetry/1";

		/**
		 * Open OutputPath in append mode, creating parent directories when
		 * possible. When InCorrelationId is empty a unique id is generated.
		 */
		explicit FEventStream(const FString& OutputPath, const FString& InCorrelationId = FString());

		~FEventStream();

		FEventStream(const FEventStream&) = delete;
		FEventStream& operator=(const FEventStream&) = delete;
		FEventStream(FEventStream&&) = delete;
		FEventStream& operator=(FEventStream&&) = delete;

		/** True when the output file was opened successfully. */
		bool IsValid() const
		{
			return mValid;
		}

		/** Serialize one event and append it as a single line. */
		bool Emit(const FTelemetryEvent& Event);

		/** Flush pending bytes. Safe to call after Emit from another thread. */
		void Flush();

		/** Correlation id shared by every line this stream writes. */
		const FString& GetCorrelationId() const
		{
			return mCorrelationId;
		}

		/** Generate a fresh process-unique correlation id. */
		static FString MakeCorrelationId();

		/**
		 * Replace project-root prefixes with `$PROJECT_ROOT` and any other
		 * absolute machine path with `<redacted-path>`.
		 */
		static FString Redact(const FString& Input);

	private:
		FString			 mCorrelationId;
		std::mutex		 mMutex;
		std::ofstream	 mOutput;
		bool			 mValid = false;
	};
} // namespace hlvm
