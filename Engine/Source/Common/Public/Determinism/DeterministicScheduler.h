/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FDeterministicScheduler — single-threaded deterministic replay mode.
 *
 * In deterministic mode every submitted job is queued and runs in strict
 * submission order when ExecuteAll() is called. In normal mode Submit() runs
 * the job inline, matching the ordinary "dispatch and continue" behaviour of
 * the engine loop.
 *
 * This is the switch the simulation loop consults before handing work to the
 * worker pool: when deterministic replay is active, the loop keeps work on the
 * calling thread and drains it through this scheduler so the tick order is
 * reproducible. Jobs may submit further jobs while ExecuteAll() drains; those
 * are appended with higher sequence numbers and run later in the same drain.
 *
 * Determinism contract:
 *   - In deterministic mode, jobs run exactly once, in ascending sequence.
 *   - Executed count equals submitted count after ExecuteAll().
 *   - Reset() returns the scheduler to an empty, repeatable state.
 */

#pragma once

#include <cmath>

#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"

#include <functional>
#include <vector>

namespace hlvm
{
	class FDeterministicScheduler
	{
	public:
		FDeterministicScheduler() = default;

		void SetDeterministicMode(bool bEnabled) noexcept;

		HLVM_NODISCARD bool IsDeterministicMode() const noexcept;

		// Deterministic mode: queue for ExecuteAll(). Normal mode: run inline.
		void Submit(std::function<void()> Job);

		// Drain queued jobs in ascending sequence. Returns jobs run this call.
		// Jobs submitted by a running job are appended and also drained.
		TUINT64 ExecuteAll();

		HLVM_NODISCARD TUINT64 GetPendingCount() const noexcept;

		HLVM_NODISCARD TUINT64 GetExecutedCount() const noexcept;

		HLVM_NODISCARD TUINT64 GetSubmittedCount() const noexcept;

		void Reset() noexcept;

		// Process-wide replay flag. The simulation loop reads this to decide
		// whether to serialize work; it is deliberately independent of any one
		// scheduler instance.
		static void SetGlobalDeterministicReplay(bool bEnabled) noexcept;

		HLVM_NODISCARD static bool IsGlobalDeterministicReplay() noexcept;

	private:
		struct FJob
		{
			TUINT64 Sequence = 0;
			std::function<void()> Function;
		};

		bool bDeterministicMode = true;
		TUINT64 SubmittedCount = 0;
		TUINT64 ExecutedCount = 0;
		std::vector<FJob> PendingJobs;
	};
} // namespace hlvm
