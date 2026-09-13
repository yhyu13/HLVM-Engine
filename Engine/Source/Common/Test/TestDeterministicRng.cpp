/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestDeterministicRng — P0-A07 contract test for FDeterministicRng.
 * No device, no platform headers, no globals touched.
 */

#include "Test.h"

#include "Utility/Deterministic/DeterministicRng.h"

DECLARE_LOG_CATEGORY(LogTest)

namespace
{
	// Compile-time guarantee that the function is pure constexpr.
	constexpr TUINT64 kCompileTimeSample = hlvm::FDeterministicRng::DeriveSeed(0, 0);
} // namespace

RECORD(test_deterministic_rng_deterministic, true)
{
	// Same input → same output (deterministic, the core property).
	HLVM_TEST_EXPECT_EQ(
		hlvm::FDeterministicRng::DeriveSeed(0xCAFEBABEu, 0),
		hlvm::FDeterministicRng::DeriveSeed(0xCAFEBABEu, 0));
	HLVM_TEST_EXPECT_EQ(
		hlvm::FDeterministicRng::DeriveSeed(0xDEADBEEFu, 12345),
		hlvm::FDeterministicRng::DeriveSeed(0xDEADBEEFu, 12345));
	HLVM_TEST_EXPECT_EQ(
		hlvm::FDeterministicRng::DeriveSeed(0xFFFFFFFFFFFFFFFFu, 1),
		hlvm::FDeterministicRng::DeriveSeed(0xFFFFFFFFFFFFFFFFu, 1));
	HLVM_TEST_EXPECT_EQ(kCompileTimeSample, hlvm::FDeterministicRng::DeriveSeed(0, 0));
}

RECORD(test_deterministic_rng_frame_progression, true)
{
	// Adjacent frames must produce different seeds (otherwise the deterministic
	// mode is useless — every frame would be identical).
	HLVM_TEST_EXPECT_NE(
		hlvm::FDeterministicRng::DeriveSeed(42, 0),
		hlvm::FDeterministicRng::DeriveSeed(42, 1));
	HLVM_TEST_EXPECT_NE(
		hlvm::FDeterministicRng::DeriveSeed(42, 1000),
		hlvm::FDeterministicRng::DeriveSeed(42, 1001));
	HLVM_TEST_EXPECT_NE(
		hlvm::FDeterministicRng::DeriveSeed(1, 9999),
		hlvm::FDeterministicRng::DeriveSeed(1, 10000));
}

RECORD(test_deterministic_rng_base_sensitivity, true)
{
	// Changing the base seed by 1 must change the output (otherwise base
	// parameter is useless and the test wouldn't distinguish "two scenes with
	// different seeds" from "one scene played twice").
	HLVM_TEST_EXPECT_NE(
		hlvm::FDeterministicRng::DeriveSeed(100, 7),
		hlvm::FDeterministicRng::DeriveSeed(101, 7));
	HLVM_TEST_EXPECT_NE(
		hlvm::FDeterministicRng::DeriveSeed(0, 50),
		hlvm::FDeterministicRng::DeriveSeed(1, 50));
}

RECORD(test_deterministic_rng_avalanche, true)
{
	// Avalanche property: flipping one input bit flips ~half the output bits.
	// This is what makes the seed derivation robust against pattern in
	// frame_index (e.g. 0, 1, 2, ...). We can't assert exact bit count, but
	// we can assert that consecutive frame indices don't produce seeds that
	// are equal in the low 32 bits (a common degenerate case for naive hashes).
	for (TUINT64 Frame = 0; Frame < 64; ++Frame)
	{
		const TUINT64 SeedA = hlvm::FDeterministicRng::DeriveSeed(0, Frame);
		const TUINT64 SeedB = hlvm::FDeterministicRng::DeriveSeed(0, Frame + 1);
		const TUINT64 Low32A = SeedA & UINT64_C(0xFFFFFFFF);
		const TUINT64 Low32B = SeedB & UINT64_C(0xFFFFFFFF);
		HLVM_TEST_EXPECT_NE(Low32A, Low32B);
	}
}
