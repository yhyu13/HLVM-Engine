/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestReplayChecksum — L2 behaviour tests for input record/replay (T-014 /
 * FR-005).
 *
 * Proves that a recorded frame stream reproduces its exact per-frame checksum
 * chain, that a single changed axis diverges at that frame, and that driving
 * the recording through the deterministic scheduler preserves the order.
 */

#include "Test.h"

#include "Determinism/DeterministicScheduler.h"
#include "Determinism/RngStreamGraph.h"
#include "Determinism/SimClock.h"
#include "Replay/InputReplay.h"

DECLARE_LOG_CATEGORY(LogTest)

using namespace hlvm;

namespace
{
	constexpr TUINT32 kFrameCount = 240u;

	TVector<FReplayInputFrame> BuildFrames(TUINT64 RootSeed, TUINT32 FrameCount)
	{
		FRngStreamGraph Graph(RootSeed);
		const TUINT32	Movement = Graph.CreateStream("input.movement");
		const TUINT32	Look = Graph.CreateStream("input.look");
		const TUINT32	Buttons = Graph.CreateStream("input.buttons");

		FSimClock Clock(FSimClock::kDefaultFixedDeltaSeconds, RootSeed);
		TVector<FReplayInputFrame> Frames;
		Frames.reserve(static_cast<size_t>(FrameCount));

		for (TUINT32 Index = 0; Index < FrameCount; ++Index)
		{
			FReplayInputFrame Frame;
			Frame.FrameIndex = Clock.GetTickIndex();
			Clock.AdvanceTicks(1u);
			Frame.MoveX = (Graph.NextFloat01(Movement) * 2.0F) - 1.0F;
			Frame.MoveY = (Graph.NextFloat01(Movement) * 2.0F) - 1.0F;
			Frame.LookX = (Graph.NextFloat01(Look) * 2.0F) - 1.0F;
			Frame.LookY = (Graph.NextFloat01(Look) * 2.0F) - 1.0F;
			Frame.ButtonMask = Graph.NextUInt32(Buttons) & UINT32_C(0xFF);
			Frame.ActionMask = (Graph.NextUInt32(Buttons) >> 8u) & UINT32_C(0x0F);
			Frames.push_back(Frame);
		}
		return Frames;
	}

	FInputRecorder Record(const TVector<FReplayInputFrame>& Frames, TUINT64 RootSeed)
	{
		FInputRecorder Recorder;
		Recorder.Reset(RootSeed);
		for (const FReplayInputFrame& Frame : Frames)
		{
			(void)Recorder.RecordFrame(Frame);
		}
		return Recorder;
	}
} // namespace

RECORD(test_replay_recording_is_deterministic, true)
{
	constexpr TUINT64 RootSeed = 0x51ED4E2Au;

	const TVector<FReplayInputFrame> Frames = BuildFrames(RootSeed, kFrameCount);
	const FInputRecorder			 First = Record(Frames, RootSeed);
	const FInputRecorder			 Second = Record(Frames, RootSeed);

	HLVM_TEST_EXPECT_EQ(First.GetFrameCount(), static_cast<TUINT64>(kFrameCount));
	HLVM_TEST_EXPECT_EQ(First.GetFrameChecksums().size(), Second.GetFrameChecksums().size());

	for (size_t Index = 0; Index < First.GetFrameChecksums().size(); ++Index)
	{
		HLVM_TEST_EXPECT_EQ(First.GetFrameChecksums()[Index], Second.GetFrameChecksums()[Index]);
	}

	HLVM_TEST_EXPECT_NE(First.GetFinalChecksum(), static_cast<TUINT64>(0));
	HLVM_TEST_EXPECT_EQ(First.GetFinalChecksum(), Second.GetFinalChecksum());

	HLVM_LOG(LogTest, info, TXT("replay-checksum frames={} final=0x{:016X}"),
		First.GetFrameCount(), First.GetFinalChecksum());
}

RECORD(test_replay_playback_matches_recorded_checksums, true)
{
	constexpr TUINT64 RootSeed = 0x51ED4E2Au;

	const TVector<FReplayInputFrame> Frames = BuildFrames(RootSeed, kFrameCount);
	const FInputRecorder			 Recorder = Record(Frames, RootSeed);

	const FInputReplayResult Result = FInputPlayback::Replay(
		Recorder.GetFrames(), Recorder.GetFrameChecksums(), RootSeed);

	HLVM_TEST_EXPECT_TRUE(Result.bMatched);
	HLVM_TEST_EXPECT_EQ(Result.FirstDivergentFrame, kNoReplayDivergence);
	HLVM_TEST_EXPECT_EQ(Result.ReplayedFinalChecksum, Recorder.GetFinalChecksum());

	// The playback recomputes the same chain it was given, frame by frame.
	TVector<TUINT64> ProducedChecksums;
	TUINT64			 FinalChecksum = 0;
	const FInputReplayResult Collected = FInputPlayback::ReplayAndCollect(
		Recorder.GetFrames(), Recorder.GetFrameChecksums(), RootSeed, ProducedChecksums, FinalChecksum);

	HLVM_TEST_EXPECT_TRUE(Collected.bMatched);
	HLVM_TEST_EXPECT_EQ(ProducedChecksums.size(), Recorder.GetFrameChecksums().size());
	HLVM_TEST_EXPECT_EQ(FinalChecksum, Recorder.GetFinalChecksum());
}

RECORD(test_replay_single_frame_change_diverges_at_that_frame, true)
{
	constexpr TUINT64 RootSeed = 0x51ED4E2Au;
	constexpr size_t  ChangedFrame = 100u;

	const TVector<FReplayInputFrame> Frames = BuildFrames(RootSeed, kFrameCount);
	const FInputRecorder			 Recorder = Record(Frames, RootSeed);

	TVector<FReplayInputFrame> Mutated = Recorder.GetFrames();
	HLVM_TEST_EXPECT_EQ(Mutated[ChangedFrame].FrameIndex, static_cast<TUINT64>(ChangedFrame));
	Mutated[ChangedFrame].MoveX += 0.25F;

	const FInputReplayResult Diverged = FInputPlayback::Replay(
		Mutated, Recorder.GetFrameChecksums(), RootSeed);

	HLVM_TEST_EXPECT_FALSE(Diverged.bMatched);
	HLVM_TEST_EXPECT_EQ(Diverged.FirstDivergentFrame, static_cast<TUINT64>(ChangedFrame));
	HLVM_TEST_EXPECT_NE(Diverged.ExpectedChecksum, Diverged.ActualChecksum);
	HLVM_TEST_EXPECT_NE(Diverged.ReplayedFinalChecksum, Recorder.GetFinalChecksum());
}

RECORD(test_replay_scheduler_preserves_frame_order, true)
{
	constexpr TUINT64 RootSeed = 0x51ED4E2Au;

	const TVector<FReplayInputFrame> Frames = BuildFrames(RootSeed, kFrameCount);

	TVector<TUINT64> ScheduledChecksums;
	FDeterministicScheduler Scheduler;
	Scheduler.SetDeterministicMode(true);

	FInputRecorder Recorder;
	Recorder.Reset(RootSeed);
	for (size_t Index = 0; Index < Frames.size(); ++Index)
	{
		Scheduler.Submit([&Recorder, &Frames, &ScheduledChecksums, Index]()
			{
				ScheduledChecksums.push_back(Recorder.RecordFrame(Frames[Index]));
			});
	}

	const TUINT64 Executed = Scheduler.ExecuteAll();
	HLVM_TEST_EXPECT_EQ(Executed, static_cast<TUINT64>(Frames.size()));
	HLVM_TEST_EXPECT_EQ(Scheduler.GetPendingCount(), static_cast<TUINT64>(0));
	HLVM_TEST_EXPECT_EQ(Scheduler.GetExecutedCount(), Scheduler.GetSubmittedCount());

	const FInputRecorder Direct = Record(Frames, RootSeed);
	HLVM_TEST_EXPECT_EQ(ScheduledChecksums.size(), Direct.GetFrameChecksums().size());
	for (size_t Index = 0; Index < Direct.GetFrameChecksums().size(); ++Index)
	{
		HLVM_TEST_EXPECT_EQ(ScheduledChecksums[Index], Direct.GetFrameChecksums()[Index]);
	}
}
