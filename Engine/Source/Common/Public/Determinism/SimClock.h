/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FSimClock — fixed-tick simulation clock decoupled from render frame rate.
 *
 * The clock owns two independent timelines:
 *   - the simulation timeline: an integer tick index advanced by a fixed
 *     delta, which is what gameplay systems and replay consume;
 *   - the accumulator: real (render) frame deltas that are converted into
 *     whole simulation ticks.
 *
 * Determinism contract:
 *   - AdvanceTicks() is exact integer arithmetic; two runs that call it with
 *     the same tick counts start and end on the same tick index.
 *   - AdvanceRealtime() folds realtime deltas into whole ticks. Its output is
 *     deterministic for an identical delta sequence, but it is not
 *     authoritative for replay; replay should drive AdvanceTicks() directly.
 *   - The clock never reads the wall clock, so a headless test and an
 *     interactive run share the same tick semantics.
 */

#pragma once

#include <cmath>

#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"

namespace hlvm
{
	class FSimClock
	{
	public:
		// 60 Hz by default, expressed in seconds.
		static constexpr TDOUBLE kDefaultFixedDeltaSeconds = 1.0 / 60.0;

		// Upper bound on catch-up ticks per render frame. Prevents the classic
		// "spiral of death" when one frame is much slower than the tick budget.
		static constexpr TUINT32 kDefaultMaxTicksPerFrame = 8;

		FSimClock() = default;

		explicit FSimClock(TDOUBLE InFixedDeltaSeconds, TUINT64 InRootSeed = 0) noexcept;

		// Reset the tick index, accumulator, and root seed. Fixed delta is kept.
		void Reset(TUINT64 InRootSeed = 0) noexcept;

		// Fixed delta in seconds. Non-positive values are rejected by assertion
		// and ignored so a bad config cannot divide the tick budget by zero.
		void SetFixedDeltaSeconds(TDOUBLE InFixedDeltaSeconds) noexcept;

		HLVM_NODISCARD TDOUBLE GetFixedDeltaSeconds() const noexcept;

		HLVM_NODISCARD TUINT64 GetRootSeed() const noexcept;

		HLVM_NODISCARD TUINT64 GetTickIndex() const noexcept;

		// Simulation time in seconds: TickIndex * FixedDeltaSeconds.
		HLVM_NODISCARD TDOUBLE GetSimTimeSeconds() const noexcept;

		// Exact, replay-safe advance. Returns the new tick index.
		TUINT64 AdvanceTicks(TUINT64 TickCount) noexcept;

		// Forcibly set the tick index (snapshot restore / replay seek).
		void SetTickIndex(TUINT64 InTickIndex) noexcept;

		// Fold a realtime delta into whole simulation ticks. Returns how many
		// ticks the caller should simulate this frame. Negative or zero deltas
		// produce zero ticks. If the backlog exceeds MaxTicksPerFrame, the
		// unprocessed remainder is dropped rather than accumulated forever.
		TUINT32 AdvanceRealtime(TDOUBLE DeltaSeconds,
			TUINT32 MaxTicksPerFrame = kDefaultMaxTicksPerFrame) noexcept;

	private:
		TDOUBLE FixedDeltaSeconds = kDefaultFixedDeltaSeconds;
		TDOUBLE AccumulatorSeconds = 0.0;
		TUINT64 TickIndex = 0;
		TUINT64 RootSeed = 0;
	};
} // namespace hlvm
