/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestReproCapsule — L2 behaviour tests for the repro capsule (T-015 / FR-006).
 *
 * Proves that a capsule bundling scene + inputs + seeds + build id survives a
 * JSON round trip and replays to the recorded verdict, and that a tampered
 * input or scene makes the replay verdict diverge.
 */

#include "Test.h"

#include "Determinism/RngStreamGraph.h"
#include "Determinism/SimClock.h"
#include "Replay/InputReplay.h"
#include "Replay/ReproCapsule.h"
#include "Telemetry/TestVerdict.h"

#include <filesystem>
#include <string>

DECLARE_LOG_CATEGORY(LogTest)

using namespace hlvm;

namespace
{
	constexpr TUINT32 kFrameCount = 120u;
	constexpr TUINT64 kRootSeed = 0xC0FFEE11u;

	void BuildScene(FWorldSnapshot& Scene)
	{
		Scene.TickIndex = 90;
		Scene.RootSeed = kRootSeed;
		Scene.Camera.Location = FWorldVec3{ 3.0F, 4.0F, 5.0F };
		Scene.Camera.Target = FWorldVec3{ 0.0F, 0.0F, -8.0F };
		Scene.Camera.FieldOfViewDegrees = 70.0F;

		FWorldEntity Player;
		Player.Id = 11;
		Player.Name = TXT("Player");
		Player.Transform.Location = FWorldVec3{ 2.0F, 1.0F, -3.0F };
		Player.Transform.Rotation = FWorldVec3{ 0.0F, 45.0F, 0.0F };
		Player.Transform.Scale = FWorldVec3{ 1.0F, 1.0F, 1.0F };

		FWorldComponent Health;
		Health.Type = TXT("Health");
		Health.Fields.push_back(
			FWorldComponentField{ TXT("value"), FWorldComponentValue::MakeInt(75) });
		Player.Components.push_back(Health);

		Scene.Entities.push_back(Player);

		FRngStreamGraph Graph(kRootSeed);
		const TUINT32	Gameplay = Graph.CreateStream("gameplay");
		for (int Index = 0; Index < 3; ++Index)
		{
			(void)Graph.NextUInt64(Gameplay);
		}

		FWorldRngStreamState Stream;
		Stream.Name = TXT("gameplay");
		Stream.Seed = Graph.GetStreamSeed(Gameplay);
		Stream.State = Graph.GetStreamState(Gameplay);
		Scene.RngStreams.push_back(Stream);

		Scene.PendingLoads.push_back(FWorldPendingLoad{ TXT("Textures/Wall.dds"), TXT("in_flight") });

		FWorldSnapshotIO::RefreshDerivedHash(Scene);
	}

	TVector<FReplayInputFrame> BuildFrames(TUINT32 FrameCount)
	{
		FSimClock Clock(FSimClock::kDefaultFixedDeltaSeconds, kRootSeed);
		TVector<FReplayInputFrame> Frames;
		Frames.reserve(static_cast<size_t>(FrameCount));

		for (TUINT32 Index = 0; Index < FrameCount; ++Index)
		{
			FReplayInputFrame Frame;
			Frame.FrameIndex = Clock.GetTickIndex();
			Clock.AdvanceTicks(1u);
			Frame.MoveX = static_cast<TFLOAT>(Index % 7u) * 0.125F;
			Frame.MoveY = static_cast<TFLOAT>(Index % 5u) * 0.25F;
			Frame.LookX = static_cast<TFLOAT>(Index % 3u) * 0.5F;
			Frame.LookY = static_cast<TFLOAT>(Index % 2u) * 0.75F;
			Frame.ButtonMask = Index % 4u;
			Frame.ActionMask = (Index / 4u) % 8u;
			Frames.push_back(Frame);
		}
		return Frames;
	}

	void BuildCapsule(FReproCapsule& Capsule)
	{
		Capsule.BuildId = FTestVerdictWriter::BuildId();
		Capsule.TestName = TXT("test_repro_capsule_roundtrip_and_replay_same_verdict");
		Capsule.ExpectedVerdict = TXT("passed");
		Capsule.FailureClass = TXT("none");
		Capsule.RootSeed = kRootSeed;
		BuildScene(Capsule.Scene);

		FInputRecorder Recorder;
		Recorder.Reset(kRootSeed);
		for (const FReplayInputFrame& Frame : BuildFrames(kFrameCount))
		{
			(void)Recorder.RecordFrame(Frame);
		}

		Capsule.Inputs = Recorder.GetFrames();
		Capsule.FrameChecksums = Recorder.GetFrameChecksums();
		Capsule.FinalChecksum = Recorder.GetFinalChecksum();
	}
} // namespace

RECORD(test_repro_capsule_roundtrip_and_replay_same_verdict, true)
{
	FReproCapsule Capsule;
	BuildCapsule(Capsule);

	HLVM_TEST_EXPECT_EQ(Capsule.Inputs.size(), static_cast<size_t>(kFrameCount));
	HLVM_TEST_EXPECT_EQ(Capsule.FrameChecksums.size(), Capsule.Inputs.size());
	HLVM_TEST_EXPECT_NE(Capsule.Scene.TickHash, static_cast<TUINT64>(0));
	HLVM_TEST_EXPECT_FALSE(Capsule.BuildId.empty());

	const std::filesystem::path TempPath =
		std::filesystem::temp_directory_path() / "hlvm_s4_repro_capsule.json";
	const FString TempPathString(TempPath.string());

	HLVM_TEST_EXPECT_TRUE(FReproCapsuleIO::Save(Capsule, TempPathString));

	FReproCapsule Loaded;
	HLVM_TEST_EXPECT_TRUE(FReproCapsuleIO::Load(Loaded, TempPathString));
	std::filesystem::remove(TempPath);

	HLVM_TEST_EXPECT_EQ(Loaded.BuildId, Capsule.BuildId);
	HLVM_TEST_EXPECT_EQ(Loaded.TestName, Capsule.TestName);
	HLVM_TEST_EXPECT_EQ(Loaded.ExpectedVerdict, Capsule.ExpectedVerdict);
	HLVM_TEST_EXPECT_EQ(Loaded.RootSeed, Capsule.RootSeed);
	HLVM_TEST_EXPECT_EQ(Loaded.Inputs.size(), Capsule.Inputs.size());
	HLVM_TEST_EXPECT_EQ(Loaded.FrameChecksums.size(), Capsule.FrameChecksums.size());
	HLVM_TEST_EXPECT_EQ(Loaded.FinalChecksum, Capsule.FinalChecksum);
	HLVM_TEST_EXPECT_EQ(Loaded.Scene.TickHash, Capsule.Scene.TickHash);
	HLVM_TEST_EXPECT_EQ(Loaded.Scene.Entities.size(), Capsule.Scene.Entities.size());

	FReproCapsuleReplayResult Result;
	HLVM_TEST_EXPECT_TRUE(FReproCapsuleIO::Replay(Loaded, Result));

	HLVM_TEST_EXPECT_TRUE(Result.bInputsPresent);
	HLVM_TEST_EXPECT_TRUE(Result.bChecksumsMatch);
	HLVM_TEST_EXPECT_TRUE(Result.bSceneHashMatch);
	HLVM_TEST_EXPECT_EQ(Result.ComputedVerdict, FString(TXT("passed")));
	HLVM_TEST_EXPECT_TRUE(Result.bVerdictMatch);
	HLVM_TEST_EXPECT_EQ(Result.FirstDivergentFrame, kNoReplayDivergence);
	HLVM_TEST_EXPECT_EQ(Result.ComputedFinalChecksum, Capsule.FinalChecksum);
	HLVM_TEST_EXPECT_EQ(Result.ComputedSceneTickHash, Capsule.Scene.TickHash);

	HLVM_LOG(LogTest, info, TXT("capsule-replay verdict={} final=0x{:016X} scene=0x{:016X} inputs={}"),
		Result.ComputedVerdict, Result.ComputedFinalChecksum, Result.ComputedSceneTickHash,
		static_cast<TUINT64>(Loaded.Inputs.size()));
}

RECORD(test_repro_capsule_tampering_diverges_verdict, true)
{
	FReproCapsule Capsule;
	BuildCapsule(Capsule);

	// Tampered input: replay must diverge at the changed frame and report failed.
	constexpr size_t ChangedFrame = 50u;
	FReproCapsule	 Tampered = Capsule;
	Tampered.Inputs[ChangedFrame].MoveX += 0.5F;

	FReproCapsuleReplayResult InputResult;
	HLVM_TEST_EXPECT_TRUE(FReproCapsuleIO::Replay(Tampered, InputResult));
	HLVM_TEST_EXPECT_FALSE(InputResult.bChecksumsMatch);
	HLVM_TEST_EXPECT_EQ(InputResult.FirstDivergentFrame, static_cast<TUINT64>(ChangedFrame));
	HLVM_TEST_EXPECT_EQ(InputResult.ComputedVerdict, FString(TXT("failed")));
	HLVM_TEST_EXPECT_FALSE(InputResult.bVerdictMatch);

	// Tampered scene: the derived tick hash no longer matches its content.
	FReproCapsule TamperedScene = Capsule;
	HLVM_TEST_EXPECT_FALSE(TamperedScene.Scene.Entities.empty());
	TamperedScene.Scene.Entities[0].Transform.Location.X += 1.0F;

	FReproCapsuleReplayResult SceneResult;
	HLVM_TEST_EXPECT_TRUE(FReproCapsuleIO::Replay(TamperedScene, SceneResult));
	HLVM_TEST_EXPECT_FALSE(SceneResult.bSceneHashMatch);
	HLVM_TEST_EXPECT_EQ(SceneResult.ComputedVerdict, FString(TXT("failed")));
	HLVM_TEST_EXPECT_FALSE(SceneResult.bVerdictMatch);
}

RECORD(test_repro_capsule_rejects_malformed, true)
{
	FReproCapsule Rejected;
	HLVM_TEST_EXPECT_FALSE(FReproCapsuleIO::DeserializeFromString(FString(TXT("{}")), Rejected));

	HLVM_TEST_EXPECT_FALSE(
		FReproCapsuleIO::DeserializeFromString(FString(TXT("{\"schema\":\"hlvm.repro-capsule/1\"}")), Rejected));

	HLVM_TEST_EXPECT_FALSE(
		FReproCapsuleIO::Load(Rejected, FString(TXT("/nonexistent/hlvm_s4_capsule.json"))));
}
