/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Determinism/DeterministicScheduler.h"

#include <atomic>
#include <utility>

namespace
{
	// Process-wide replay flag. The name is prefixed to stay unique in the
	// Common unity build, where all private translation units share one TU.
	std::atomic<bool> GS1GlobalDeterministicReplay{ false };
} // namespace

namespace hlvm
{
	void FDeterministicScheduler::SetDeterministicMode(bool bEnabled) noexcept
	{
		bDeterministicMode = bEnabled;
	}

	bool FDeterministicScheduler::IsDeterministicMode() const noexcept
	{
		return bDeterministicMode;
	}

	void FDeterministicScheduler::Submit(std::function<void()> Job)
	{
		if (!Job)
		{
			return;
		}

		++SubmittedCount;

		if (!bDeterministicMode)
		{
			// Normal mode: dispatch inline. The calling loop is responsible for
			// any parallelism; this class only guarantees ordered replay.
			Job();
			++ExecutedCount;
			return;
		}

		PendingJobs.push_back(FJob{ SubmittedCount, std::move(Job) });
	}

	TUINT64 FDeterministicScheduler::ExecuteAll()
	{
		TUINT64 ExecutedNow = 0;

		// Index-based drain so a job that submits more work appends to the same
		// vector and is picked up later in this loop, in sequence order.
		for (TSIZE Index = 0; Index < PendingJobs.size(); ++Index)
		{
			std::function<void()> Function = std::move(PendingJobs[Index].Function);
			PendingJobs[Index].Function = nullptr;
			if (Function)
			{
				Function();
				++ExecutedCount;
				++ExecutedNow;
			}
		}

		PendingJobs.clear();
		return ExecutedNow;
	}

	TUINT64 FDeterministicScheduler::GetPendingCount() const noexcept
	{
		return static_cast<TUINT64>(PendingJobs.size());
	}

	TUINT64 FDeterministicScheduler::GetExecutedCount() const noexcept
	{
		return ExecutedCount;
	}

	TUINT64 FDeterministicScheduler::GetSubmittedCount() const noexcept
	{
		return SubmittedCount;
	}

	void FDeterministicScheduler::Reset() noexcept
	{
		PendingJobs.clear();
		SubmittedCount = 0;
		ExecutedCount = 0;
	}

	void FDeterministicScheduler::SetGlobalDeterministicReplay(bool bEnabled) noexcept
	{
		GS1GlobalDeterministicReplay.store(bEnabled, std::memory_order_relaxed);
	}

	bool FDeterministicScheduler::IsGlobalDeterministicReplay() noexcept
	{
		return GS1GlobalDeterministicReplay.load(std::memory_order_relaxed);
	}
} // namespace hlvm
