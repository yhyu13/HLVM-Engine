/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Determinism/SimClock.h"

#include "Core/Assert.h"

namespace hlvm
{
	FSimClock::FSimClock(TDOUBLE InFixedDeltaSeconds, TUINT64 InRootSeed) noexcept
	{
		Reset(InRootSeed);
		SetFixedDeltaSeconds(InFixedDeltaSeconds);
	}

	void FSimClock::Reset(TUINT64 InRootSeed) noexcept
	{
		TickIndex = 0;
		AccumulatorSeconds = 0.0;
		RootSeed = InRootSeed;
	}

	void FSimClock::SetFixedDeltaSeconds(TDOUBLE InFixedDeltaSeconds) noexcept
	{
		HLVM_ASSERT(InFixedDeltaSeconds > 0.0);
		if (InFixedDeltaSeconds > 0.0)
		{
			FixedDeltaSeconds = InFixedDeltaSeconds;
		}
	}

	TDOUBLE FSimClock::GetFixedDeltaSeconds() const noexcept
	{
		return FixedDeltaSeconds;
	}

	TUINT64 FSimClock::GetRootSeed() const noexcept
	{
		return RootSeed;
	}

	TUINT64 FSimClock::GetTickIndex() const noexcept
	{
		return TickIndex;
	}

	TDOUBLE FSimClock::GetSimTimeSeconds() const noexcept
	{
		return static_cast<TDOUBLE>(TickIndex) * FixedDeltaSeconds;
	}

	TUINT64 FSimClock::AdvanceTicks(TUINT64 TickCount) noexcept
	{
		TickIndex += TickCount;
		return TickIndex;
	}

	void FSimClock::SetTickIndex(TUINT64 InTickIndex) noexcept
	{
		TickIndex = InTickIndex;
	}

	TUINT32 FSimClock::AdvanceRealtime(TDOUBLE DeltaSeconds, TUINT32 MaxTicksPerFrame) noexcept
	{
		if (DeltaSeconds <= 0.0 || MaxTicksPerFrame == 0u)
		{
			return 0u;
		}

		AccumulatorSeconds += DeltaSeconds;

		TUINT32 Ticks = 0u;
		while (AccumulatorSeconds >= FixedDeltaSeconds && Ticks < MaxTicksPerFrame)
		{
			AccumulatorSeconds -= FixedDeltaSeconds;
			++TickIndex;
			++Ticks;
		}

		// Drop the backlog if the frame was slower than the catch-up budget.
		// Keeping it would make the next frames simulate stale ticks forever.
		if (Ticks == MaxTicksPerFrame && AccumulatorSeconds >= FixedDeltaSeconds)
		{
			AccumulatorSeconds = 0.0;
		}

		return Ticks;
	}
} // namespace hlvm
