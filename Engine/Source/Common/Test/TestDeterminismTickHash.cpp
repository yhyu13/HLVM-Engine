/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestDeterminismTickHash — L2 behaviour tests for the per-tick 64-bit hash.
 * Core properties: identical state streams hash identically across runs, and a
 * single changed parameter diverges at the first tick it affects and stays
 * divergent afterwards.
 */

#include "Test.h"

#include "Determinism/TickHash.h"

#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

namespace
{
	TUINT64 ComputeStateHash(TUINT64 Tick, TUINT64 Parameter)
	{
		hlvm::FTickHasher Hasher;
		Hasher.CombineUInt64(Tick);
		Hasher.CombineUInt64(Parameter);

		// A tiny stand-in for world state: position/velocity derived from the
		// tick and the parameter, folded as integers and one float.
		const TUINT64 Position = (Tick * 13u) + (Parameter * 7u);
		const TUINT64 Velocity = (Tick * 3u) ^ (Parameter + 11u);
		const TFLOAT Blend = static_cast<TFLOAT>(Tick) * 0.5F + static_cast<TFLOAT>(Parameter);

		Hasher.CombineUInt64(Position);
		Hasher.CombineUInt64(Velocity);
		Hasher.CombineFloat(Blend);
		return Hasher.Finish();
	}

	std::vector<TUINT64> SimulateTicks(TUINT64 RootSeed, TUINT64 Parameter,
		TUINT64 FirstAffectedTick, TUINT64 TickCount)
	{
		hlvm::FTickHashChain Chain(RootSeed);
		std::vector<TUINT64> Hashes;
		Hashes.reserve(static_cast<size_t>(TickCount));

		for (TUINT64 Tick = 0; Tick < TickCount; ++Tick)
		{
			const TUINT64 EffectiveParameter = (Tick >= FirstAffectedTick) ? Parameter : 0u;
			Hashes.push_back(Chain.Advance(Tick, ComputeStateHash(Tick, EffectiveParameter)));
		}
		return Hashes;
	}
} // namespace

RECORD(test_tick_hash_hasher_contract, true)
{
	hlvm::FTickHasher Empty;
	HLVM_TEST_EXPECT_EQ(Empty.Finish(), hlvm::FTickHasher::kOffsetBasis);

	hlvm::FTickHasher One;
	One.CombineUInt64(1);
	hlvm::FTickHasher Two;
	Two.CombineUInt64(2);
	HLVM_TEST_EXPECT_NE(One.Finish(), Two.Finish());

	// CombineUInt64 folds fixed little-endian bytes.
	hlvm::FTickHasher Typed;
	Typed.CombineUInt64(UINT64_C(0x0102030405060708));
	const TUINT8 LittleEndian[8] = { 0x08u, 0x07u, 0x06u, 0x05u, 0x04u, 0x03u, 0x02u, 0x01u };
	hlvm::FTickHasher Raw;
	Raw.CombineBytes(LittleEndian, 8u);
	HLVM_TEST_EXPECT_EQ(Typed.Finish(), Raw.Finish());

	// Fold order matters.
	hlvm::FTickHasher Forward;
	Forward.CombineUInt32(1u);
	Forward.CombineUInt32(2u);
	hlvm::FTickHasher Reverse;
	Reverse.CombineUInt32(2u);
	Reverse.CombineUInt32(1u);
	HLVM_TEST_EXPECT_NE(Forward.Finish(), Reverse.Finish());

	// A seed changes the starting point.
	hlvm::FTickHasher Seeded(1u);
	HLVM_TEST_EXPECT_NE(Seeded.Finish(), hlvm::FTickHasher().Finish());
}

RECORD(test_tick_hash_two_runs_identical, true)
{
	const std::vector<TUINT64> RunA = SimulateTicks(0x1234u, 0u, 0u, 128u);
	const std::vector<TUINT64> RunB = SimulateTicks(0x1234u, 0u, 0u, 128u);

	HLVM_TEST_EXPECT_EQ(RunA.size(), RunB.size());
	HLVM_TEST_EXPECT_EQ(RunA.size(), static_cast<size_t>(128u));

	for (size_t Index = 0; Index < RunA.size(); ++Index)
	{
		HLVM_TEST_EXPECT_EQ(RunA[Index], RunB[Index]);
	}

	// Cross-process evidence line: the same seed must print the same value on
	// every run. The slice evidence compares this line between two executions.
	HLVM_LOG(LogTest, info, TXT("tickhash-final seed=0x{:016X} final=0x{:016X}"),
		static_cast<TUINT64>(0x1234u), RunA.back());
}

RECORD(test_tick_hash_param_change_diverges_at_first_tick, true)
{
	constexpr TUINT64 FirstAffectedTick = 64u;
	constexpr TUINT64 TickCount = 128u;

	const std::vector<TUINT64> Baseline = SimulateTicks(0xABCu, 0u, FirstAffectedTick, TickCount);
	const std::vector<TUINT64> Changed = SimulateTicks(0xABCu, 1u, FirstAffectedTick, TickCount);

	HLVM_TEST_EXPECT_EQ(Baseline.size(), Changed.size());

	size_t FirstDifference = Baseline.size();
	for (size_t Index = 0; Index < Baseline.size(); ++Index)
	{
		if (Baseline[Index] != Changed[Index])
		{
			FirstDifference = Index;
			break;
		}
	}

	// Divergence starts exactly on the first tick the parameter affects.
	HLVM_TEST_EXPECT_EQ(FirstDifference, static_cast<size_t>(FirstAffectedTick));
	// And the chain keeps the divergence (last tick differs too).
	HLVM_TEST_EXPECT_NE(Baseline.back(), Changed.back());
}

RECORD(test_tick_hash_chain_root_sensitive, true)
{
	// Same state, different root seeds -> different chain.
	const std::vector<TUINT64> ChainA = SimulateTicks(1u, 0u, 0u, 32u);
	const std::vector<TUINT64> ChainB = SimulateTicks(2u, 0u, 0u, 32u);

	HLVM_TEST_EXPECT_NE(ChainA.front(), ChainB.front());
	HLVM_TEST_EXPECT_NE(ChainA.back(), ChainB.back());

	// Reset returns the chain to a known position.
	hlvm::FTickHashChain Chain(1u);
	const TUINT64 First = Chain.Advance(0u, 42u);
	Chain.Reset(1u);
	HLVM_TEST_EXPECT_EQ(First, Chain.Advance(0u, 42u));
	HLVM_TEST_EXPECT_EQ(Chain.GetRootSeed(), 1u);
	HLVM_TEST_EXPECT_EQ(Chain.GetLastHash(), First);
}
