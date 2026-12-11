/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestDeterminismRngStreams — L2 behaviour tests for named RNG streams.
 * Core property: the same root seed produces the same stream bytes, and the
 * stream sequence is independent of creation and draw order of other streams.
 */

#include "Test.h"

#include "Determinism/RngStreamGraph.h"

DECLARE_LOG_CATEGORY(LogTest)

RECORD(test_rng_streams_same_seed_same_bytes, true)
{
	hlvm::FRngStreamGraph GraphA(0xDEADBEEFu);
	hlvm::FRngStreamGraph GraphB(0xDEADBEEFu);

	const TUINT32 StreamA = GraphA.CreateStream("gameplay");
	const TUINT32 StreamB = GraphB.CreateStream("gameplay");

	HLVM_TEST_EXPECT_NE(StreamA, hlvm::FRngStreamGraph::kInvalidStream);
	HLVM_TEST_EXPECT_NE(StreamB, hlvm::FRngStreamGraph::kInvalidStream);
	HLVM_TEST_EXPECT_EQ(GraphA.GetStreamSeed(StreamA), GraphB.GetStreamSeed(StreamB));

	for (int Index = 0; Index < 64; ++Index)
	{
		HLVM_TEST_EXPECT_EQ(GraphA.NextUInt64(StreamA), GraphB.NextUInt64(StreamB));
	}
}

RECORD(test_rng_streams_root_seed_sensitive, true)
{
	hlvm::FRngStreamGraph GraphA(1);
	hlvm::FRngStreamGraph GraphB(2);

	const TUINT32 StreamA = GraphA.CreateStream("spawn");
	const TUINT32 StreamB = GraphB.CreateStream("spawn");

	HLVM_TEST_EXPECT_NE(GraphA.GetStreamSeed(StreamA), GraphB.GetStreamSeed(StreamB));
	HLVM_TEST_EXPECT_NE(GraphA.NextUInt64(StreamA), GraphB.NextUInt64(StreamB));
}

RECORD(test_rng_streams_named_streams_independent, true)
{
	hlvm::FRngStreamGraph Graph(123);

	const TUINT32 StreamA = Graph.CreateStream("a");
	const TUINT32 StreamB = Graph.CreateStream("b");

	HLVM_TEST_EXPECT_NE(StreamA, hlvm::FRngStreamGraph::kInvalidStream);
	HLVM_TEST_EXPECT_NE(StreamB, hlvm::FRngStreamGraph::kInvalidStream);
	HLVM_TEST_EXPECT_NE(Graph.GetStreamSeed(StreamA), Graph.GetStreamSeed(StreamB));

	// Draws from stream b must not perturb stream a.
	const TUINT64 A0 = Graph.NextUInt64(StreamA);
	(void)Graph.NextUInt64(StreamB);
	const TUINT64 A1 = Graph.NextUInt64(StreamA);

	hlvm::FRngStreamGraph Reference(123);
	const TUINT32 ReferenceA = Reference.CreateStream("a");
	HLVM_TEST_EXPECT_EQ(A0, Reference.NextUInt64(ReferenceA));
	HLVM_TEST_EXPECT_EQ(A1, Reference.NextUInt64(ReferenceA));
}

RECORD(test_rng_streams_derivation_contract, true)
{
	// FNV-1a 64 golden vectors (verified independently).
	HLVM_TEST_EXPECT_EQ(hlvm::FDeterministicRng::HashName("abc"),
		UINT64_C(0xE71FA2190541574B));
	HLVM_TEST_EXPECT_EQ(hlvm::FDeterministicRng::HashName(""),
		UINT64_C(0xCBF29CE484222325));
	// A null name is treated as the empty string.
	HLVM_TEST_EXPECT_EQ(hlvm::FDeterministicRng::HashName(nullptr),
		hlvm::FDeterministicRng::HashName(""));

	HLVM_TEST_EXPECT_NE(hlvm::FDeterministicRng::HashName("gameplay"),
		hlvm::FDeterministicRng::HashName("spawn"));

	HLVM_TEST_EXPECT_EQ(hlvm::FDeterministicRng::DeriveStreamSeed(42, "x"),
		hlvm::FDeterministicRng::DeriveStreamSeed(42, "x"));
	HLVM_TEST_EXPECT_NE(hlvm::FDeterministicRng::DeriveStreamSeed(42, "x"),
		hlvm::FDeterministicRng::DeriveStreamSeed(43, "x"));
	HLVM_TEST_EXPECT_NE(hlvm::FDeterministicRng::DeriveStreamSeed(42, "x"),
		hlvm::FDeterministicRng::DeriveStreamSeed(42, "y"));
}

RECORD(test_rng_streams_state_resume, true)
{
	hlvm::FRngStreamGraph Graph(555);
	const TUINT32 Stream = Graph.CreateStream("resume");

	HLVM_TEST_EXPECT_NE(Stream, hlvm::FRngStreamGraph::kInvalidStream);

	// Advance once, then snapshot the state (this is what a world snapshot
	// stores so replay resumes exactly where the live run stopped).
	(void)Graph.NextUInt64(Stream);
	const TUINT64 SavedState = Graph.GetStreamState(Stream);

	const TUINT64 First = Graph.NextUInt64(Stream);
	const TUINT64 Second = Graph.NextUInt64(Stream);

	Graph.SetStreamState(Stream, SavedState);
	HLVM_TEST_EXPECT_EQ(First, Graph.NextUInt64(Stream));
	HLVM_TEST_EXPECT_EQ(Second, Graph.NextUInt64(Stream));
}

RECORD(test_rng_streams_float_range, true)
{
	hlvm::FRngStreamGraph Graph(0x12345678u);
	const TUINT32 Stream = Graph.CreateStream("effects");

	for (int Index = 0; Index < 1000; ++Index)
	{
		const TFLOAT Value = Graph.NextFloat01(Stream);
		HLVM_TEST_EXPECT_TRUE(Value >= 0.0F);
		HLVM_TEST_EXPECT_TRUE(Value < 1.0F);
	}
}
