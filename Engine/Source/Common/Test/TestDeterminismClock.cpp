/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestDeterminismClock — L2 behaviour tests for the fixed-tick simulation clock.
 * No device, no wall clock, no platform headers beyond the Common PCH.
 */

#include "Test.h"

#include "Determinism/SimClock.h"

#include <cmath>

DECLARE_LOG_CATEGORY(LogTest)

RECORD(test_determinism_clock_fixed_tick_advances, true)
{
	hlvm::FSimClock Clock(0.25, 0xABCDEF01u);

	HLVM_TEST_EXPECT_EQ(Clock.GetTickIndex(), 0u);
	HLVM_TEST_EXPECT_EQ(Clock.GetRootSeed(), 0xABCDEF01u);

	HLVM_TEST_EXPECT_EQ(Clock.AdvanceTicks(0), 0u);
	HLVM_TEST_EXPECT_EQ(Clock.AdvanceTicks(1), 1u);
	HLVM_TEST_EXPECT_EQ(Clock.AdvanceTicks(3), 4u);
	HLVM_TEST_EXPECT_EQ(Clock.GetTickIndex(), 4u);

	// 4 ticks of 0.25 s = 1.0 s of simulation time.
	HLVM_TEST_EXPECT_NEAR(Clock.GetSimTimeSeconds(), 1.0, 1e-12);
	HLVM_TEST_EXPECT_NEAR(Clock.GetFixedDeltaSeconds(), 0.25, 1e-12);
}

RECORD(test_determinism_clock_realtime_decoupled, true)
{
	hlvm::FSimClock Clock(0.25);

	// Render frames are not required to line up with simulation ticks.
	HLVM_TEST_EXPECT_EQ(Clock.AdvanceRealtime(0.125), 0u);
	HLVM_TEST_EXPECT_EQ(Clock.AdvanceRealtime(0.125), 1u);
	HLVM_TEST_EXPECT_EQ(Clock.AdvanceRealtime(0.50), 2u);
	HLVM_TEST_EXPECT_EQ(Clock.GetTickIndex(), 3u);

	// Zero and negative deltas are ignored.
	HLVM_TEST_EXPECT_EQ(Clock.AdvanceRealtime(0.0), 0u);
	HLVM_TEST_EXPECT_EQ(Clock.AdvanceRealtime(-1.0), 0u);
	HLVM_TEST_EXPECT_EQ(Clock.GetTickIndex(), 3u);
}

RECORD(test_determinism_clock_catch_up_clamp, true)
{
	hlvm::FSimClock Clock(0.25);

	// A 2 s hitch is 8 ticks, but the per-frame budget is 3.
	HLVM_TEST_EXPECT_EQ(Clock.AdvanceRealtime(2.0, 3u), 3u);
	HLVM_TEST_EXPECT_EQ(Clock.GetTickIndex(), 3u);

	// The unprocessed backlog was dropped, so a half tick does not catch up.
	HLVM_TEST_EXPECT_EQ(Clock.AdvanceRealtime(0.125, 3u), 0u);
	HLVM_TEST_EXPECT_EQ(Clock.AdvanceRealtime(0.125, 3u), 1u);
	HLVM_TEST_EXPECT_EQ(Clock.GetTickIndex(), 4u);
}

RECORD(test_determinism_clock_reset_and_fixed_delta, true)
{
	hlvm::FSimClock Clock(0.25, 7);

	Clock.AdvanceTicks(10);
	HLVM_TEST_EXPECT_EQ(Clock.GetTickIndex(), 10u);

	Clock.SetFixedDeltaSeconds(0.5);
	HLVM_TEST_EXPECT_NEAR(Clock.GetSimTimeSeconds(), 5.0, 1e-12);

	Clock.Reset(99);
	HLVM_TEST_EXPECT_EQ(Clock.GetTickIndex(), 0u);
	HLVM_TEST_EXPECT_EQ(Clock.GetRootSeed(), 99u);
	HLVM_TEST_EXPECT_NEAR(Clock.GetSimTimeSeconds(), 0.0, 1e-12);
	// Reset keeps the configured fixed delta.
	HLVM_TEST_EXPECT_NEAR(Clock.GetFixedDeltaSeconds(), 0.5, 1e-12);

	// Snapshot restore path.
	Clock.SetTickIndex(123);
	HLVM_TEST_EXPECT_EQ(Clock.GetTickIndex(), 123u);
}
