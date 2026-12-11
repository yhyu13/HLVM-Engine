/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestAnomalyReport — L3 behaviour tests for S5 T-020 / FR-013 / AJ-23.
 *
 * Proves that the threshold detector fires only after the configured number of
 * consecutive breaching samples, that a fired breach writes both a JSON bug
 * report and an S4 repro capsule, that the report embeds the recent timeline
 * tail and a redacted capsule path, and that the written capsule loads and
 * replays to the recorded verdict.
 */

#include "Test.h"

#include "Determinism/RngStreamGraph.h"
#include "Determinism/SimClock.h"
#include "Observe/AnomalyReport.h"
#include "Observe/TimelineQuery.h"
#include "Replay/InputReplay.h"
#include "Replay/ReproCapsule.h"
#include "Telemetry/TestVerdict.h"

#include <boost/filesystem.hpp>
#include <boost/system/error_code.hpp>
#include <rapidjson/document.h>

#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

DECLARE_LOG_CATEGORY(LogTest)

using namespace hlvm;

namespace
{
	constexpr TUINT32 kFrameCount = 30u;
	constexpr TUINT64 kRootSeed = 0xBEEF5EEDu;

	FPath MakeTestDirectory(const TCHAR* Name)
	{
		const FPath Directory = FPath::Combine(GExecutableDirectory, FPath(Name));
		boost::system::error_code Ec;
		boost::filesystem::remove_all(Directory.ToCharCStr(), Ec);
		boost::filesystem::create_directories(Directory.ToCharCStr(), Ec);
		return Directory;
	}

	void BuildScene(FWorldSnapshot& Scene)
	{
		Scene.TickIndex = 20;
		Scene.RootSeed = kRootSeed;
		Scene.Camera.Location = FWorldVec3{ 2.0F, 3.0F, 4.0F };
		Scene.Camera.Target = FWorldVec3{ 0.0F, 0.0F, -6.0F };
		Scene.Camera.FieldOfViewDegrees = 65.0F;

		FWorldEntity Player;
		Player.Id = 7;
		Player.Name = TXT("Player");
		Player.Transform.Location = FWorldVec3{ 1.0F, 0.0F, -2.0F };
		Player.Components.push_back(FWorldComponent{
			FString(TXT("Health")),
			{ FWorldComponentField{ FString(TXT("value")),
				FWorldComponentValue::MakeInt(100) } } });
		Scene.Entities.push_back(Player);

		FRngStreamGraph Graph(kRootSeed);
		const TUINT32	Gameplay = Graph.CreateStream("gameplay");
		(void)Graph.NextUInt64(Gameplay);

		FWorldRngStreamState Stream;
		Stream.Name = TXT("gameplay");
		Stream.Seed = Graph.GetStreamSeed(Gameplay);
		Stream.State = Graph.GetStreamState(Gameplay);
		Scene.RngStreams.push_back(Stream);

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
			Frame.MoveX = static_cast<TFLOAT>(Index % 5u) * 0.25F;
			Frame.MoveY = static_cast<TFLOAT>(Index % 3u) * 0.5F;
			Frame.LookX = static_cast<TFLOAT>(Index % 2u) * 0.75F;
			Frame.ButtonMask = Index % 4u;
			Frame.ActionMask = (Index / 4u) % 4u;
			Frames.push_back(Frame);
		}
		return Frames;
	}

	void BuildCapsule(FReproCapsule& Capsule, const FString& TestName)
	{
		Capsule.BuildId = FTestVerdictWriter::BuildId();
		Capsule.TestName = TestName;
		Capsule.ExpectedVerdict = FString(TXT("passed"));
		Capsule.FailureClass = FString(TXT("none"));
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

	void BuildRecentTimeline(FTimeline& Timeline)
	{
		for (TUINT32 Index = 0; Index < 5u; ++Index)
		{
			FTelemetryEvent Event;
			Event.Type = FString(TXT("tick.step"));
			Event.Severity = FString(TXT("info"));
			Event.Message = FString::Format(TXT("step-{}"), Index);
			Event.Fields.Add({ FString(TXT("tick")), FString::Format(TXT("{}"), Index + 1u) });
			(void)Timeline.Record(Index + 1u, Event);
		}
	}

	std::string ReadFile(const FPath& File)
	{
		std::ifstream Input(File.ToCharCStr(), std::ios::in | std::ios::binary);
		return std::string((std::istreambuf_iterator<char>(Input)),
			std::istreambuf_iterator<char>());
	}

	FAnomalySample MakeSample(const FString& Metric, TUINT64 Tick, TFLOAT Value)
	{
		FAnomalySample Sample;
		Sample.Metric = Metric;
		Sample.Tick = Tick;
		Sample.Value = Value;
		return Sample;
	}
} // namespace

RECORD(test_anomaly_report_written_on_breach_and_capsule_replays, true)
{
	const FPath Directory = MakeTestDirectory(TXT("AnomalyReportTest"));
	const FPath ReportFile = FPath::Combine(Directory, FPath(TXT("anomaly_report.json")));
	const FPath CapsuleFile = FPath::Combine(Directory, FPath(TXT("anomaly_capsule.json")));

	const FString ReportPath(ReportFile.ToCharCStr());
	const FString CapsulePath(CapsuleFile.ToCharCStr());
	const FString TestName(TXT("test_anomaly_report_written_on_breach_and_capsule_replays"));

	FReproCapsule Capsule;
	BuildCapsule(Capsule, TestName);

	FTimeline Timeline;
	BuildRecentTimeline(Timeline);

	FAnomalyDetector Detector;
	FAnomalyRule	 Rule;
	Rule.Metric = FString(TXT("frame_time_ms"));
	Rule.Comparator = EAnomalyComparator::GreaterThan;
	Rule.Threshold = 33.0F;
	Rule.ConsecutiveSamples = 2u;
	Rule.Severity = FString(TXT("critical"));
	Rule.Description = FString(TXT("frame time above the 33 ms budget"));
	HLVM_TEST_EXPECT_EQ(Detector.AddRule(Rule), static_cast<TUINT32>(0));
	HLVM_TEST_EXPECT_EQ(Detector.NumRules(), static_cast<TUINT64>(1));

	FAnomalyReportOptions Options;
	Options.RecentTimeline = &Timeline;
	Options.RecentEventLimit = 3;
	Options.CorrelationId = FString(TXT("corr-s5-anomaly"));
	Options.TestName = TestName;

	// Below threshold: no report, no capsule.
	const FAnomalyObserveResult Quiet = FAnomalyMonitor::ObserveAndReport(Detector,
		MakeSample(FString(TXT("frame_time_ms")), 10u, 16.0F), Capsule, Options,
		ReportPath, CapsulePath);
	HLVM_TEST_EXPECT_FALSE(Quiet.Breach.bBreached);
	HLVM_TEST_EXPECT_FALSE(Quiet.bReportWritten);
	HLVM_TEST_EXPECT_FALSE(boost::filesystem::exists(ReportFile.ToCharCStr()));
	HLVM_TEST_EXPECT_FALSE(boost::filesystem::exists(CapsuleFile.ToCharCStr()));

	// One spike: the rule requires two consecutive samples, so still quiet.
	const FAnomalyObserveResult FirstSpike = FAnomalyMonitor::ObserveAndReport(Detector,
		MakeSample(FString(TXT("frame_time_ms")), 11u, 100.0F), Capsule, Options,
		ReportPath, CapsulePath);
	HLVM_TEST_EXPECT_FALSE(FirstSpike.Breach.bBreached);
	HLVM_TEST_EXPECT_FALSE(FirstSpike.bReportWritten);

	// Second consecutive spike: breach, report and capsule are written.
	const FAnomalyObserveResult Spike = FAnomalyMonitor::ObserveAndReport(Detector,
		MakeSample(FString(TXT("frame_time_ms")), 12u, 40.0F), Capsule, Options,
		ReportPath, CapsulePath);
	HLVM_TEST_EXPECT_TRUE(Spike.Breach.bBreached);
	HLVM_TEST_EXPECT_TRUE(Spike.bReportWritten);
	HLVM_TEST_EXPECT_EQ(Spike.Breach.Metric, FString(TXT("frame_time_ms")));
	HLVM_TEST_EXPECT_EQ(Spike.Breach.Comparator, FString(TXT("greater_than")));
	HLVM_TEST_EXPECT_EQ(Spike.Breach.Severity, FString(TXT("critical")));
	HLVM_TEST_EXPECT_NEAR(Spike.Breach.Observed, 40.0F, 1e-3F);
	HLVM_TEST_EXPECT_EQ(Spike.Breach.ConsecutiveSamples, static_cast<TUINT32>(2));
	HLVM_TEST_EXPECT_EQ(Spike.Breach.Tick, static_cast<TUINT64>(12));

	HLVM_TEST_EXPECT_TRUE(boost::filesystem::exists(ReportFile.ToCharCStr()));
	HLVM_TEST_EXPECT_TRUE(boost::filesystem::exists(CapsuleFile.ToCharCStr()));
	HLVM_TEST_EXPECT_GT(boost::filesystem::file_size(ReportFile.ToCharCStr()),
		static_cast<boost::uintmax_t>(0));
	HLVM_TEST_EXPECT_GT(boost::filesystem::file_size(CapsuleFile.ToCharCStr()),
		static_cast<boost::uintmax_t>(0));

	// The report must parse and describe the breach, the capsule and the tail.
	const std::string ReportText = ReadFile(ReportFile);
	rapidjson::Document ReportDocument;
	ReportDocument.Parse(ReportText.c_str(), ReportText.size());
	HLVM_TEST_EXPECT_FALSE(ReportDocument.HasParseError());
	HLVM_TEST_EXPECT_TRUE(ReportDocument.IsObject());
	if (ReportDocument.HasParseError() || !ReportDocument.IsObject())
	{
		return;
	}

	HLVM_TEST_EXPECT_TRUE(ReportDocument.HasMember("schema"));
	HLVM_TEST_EXPECT_EQ(std::string(ReportDocument["schema"].GetString()),
		std::string("hlvm.anomaly-report/1"));
	HLVM_TEST_EXPECT_EQ(std::string(ReportDocument["capsule_test"].GetString()),
		std::string("test_anomaly_report_written_on_breach_and_capsule_replays"));
	HLVM_TEST_EXPECT_EQ(std::string(ReportDocument["capsule_verdict"].GetString()),
		std::string("passed"));
	HLVM_TEST_EXPECT_TRUE(ReportDocument.HasMember("breach"));
	HLVM_TEST_EXPECT_EQ(std::string(ReportDocument["breach"]["metric"].GetString()),
		std::string("frame_time_ms"));
	HLVM_TEST_EXPECT_NEAR(ReportDocument["breach"]["observed"].GetDouble(), 40.0, 1e-9);
	HLVM_TEST_EXPECT_EQ(ReportDocument["breach"]["consecutive_samples"].GetUint(),
		static_cast<unsigned>(2));
	HLVM_TEST_EXPECT_TRUE(ReportDocument["recent_events"].IsArray());
	HLVM_TEST_EXPECT_EQ(ReportDocument["recent_events"].Size(), static_cast<rapidjson::SizeType>(3));
	HLVM_TEST_EXPECT_EQ(std::string(ReportDocument["recent_events"][2]["message"].GetString()),
		std::string("step-4"));

	if (std::strlen(GProjectRoot.ToCharCStr()) > 1)
	{
		HLVM_TEST_EXPECT_TRUE(ReportText.find(GProjectRoot.ToCharCStr()) == std::string::npos);
		HLVM_TEST_EXPECT_TRUE(ReportText.find("$PROJECT_ROOT") != std::string::npos);
	}

	// The capsule written with the report loads and replays to its verdict.
	FReproCapsule Loaded;
	HLVM_TEST_EXPECT_TRUE(FReproCapsuleIO::Load(Loaded, CapsulePath));
	HLVM_TEST_EXPECT_EQ(Loaded.TestName, TestName);

	FReproCapsuleReplayResult ReplayResult;
	HLVM_TEST_EXPECT_TRUE(FReproCapsuleIO::Replay(Loaded, ReplayResult));
	HLVM_TEST_EXPECT_TRUE(ReplayResult.bInputsPresent);
	HLVM_TEST_EXPECT_TRUE(ReplayResult.bChecksumsMatch);
	HLVM_TEST_EXPECT_TRUE(ReplayResult.bSceneHashMatch);
	HLVM_TEST_EXPECT_TRUE(ReplayResult.bVerdictMatch);
	HLVM_TEST_EXPECT_EQ(ReplayResult.ComputedVerdict, FString(TXT("passed")));
	HLVM_TEST_EXPECT_EQ(ReplayResult.ComputedFinalChecksum, Capsule.FinalChecksum);
	HLVM_TEST_EXPECT_EQ(ReplayResult.ComputedSceneTickHash, Capsule.Scene.TickHash);

	HLVM_LOG(LogTest, info,
		TXT("anomaly-report written metric={} observed={} capsule-replay={} final=0x{:016X}"),
		Spike.Breach.Metric, Spike.Breach.Observed, ReplayResult.ComputedVerdict,
		ReplayResult.ComputedFinalChecksum);
}

RECORD(test_anomaly_detector_threshold_semantics, true)
{
	FAnomalyDetector Detector;

	FAnomalyRule FpsRule;
	FpsRule.Metric = FString(TXT("fps"));
	FpsRule.Comparator = EAnomalyComparator::LessThan;
	FpsRule.Threshold = 30.0F;
	FpsRule.ConsecutiveSamples = 1u;
	FpsRule.Severity = FString(TXT("warning"));

	FAnomalyRule FrameTimeRule;
	FrameTimeRule.Metric = FString(TXT("frame_time_ms"));
	FrameTimeRule.Comparator = EAnomalyComparator::GreaterThan;
	FrameTimeRule.Threshold = 33.0F;
	FrameTimeRule.ConsecutiveSamples = 3u;
	FrameTimeRule.Severity = FString(TXT("critical"));

	HLVM_TEST_EXPECT_EQ(Detector.AddRule(FpsRule), static_cast<TUINT32>(0));
	HLVM_TEST_EXPECT_EQ(Detector.AddRule(FrameTimeRule), static_cast<TUINT32>(1));
	HLVM_TEST_EXPECT_EQ(Detector.NumRules(), static_cast<TUINT64>(2));

	const FAnomalyBreach LowFps = Detector.Observe(
		MakeSample(FString(TXT("fps")), 1u, 29.0F));
	HLVM_TEST_EXPECT_TRUE(LowFps.bBreached);
	HLVM_TEST_EXPECT_EQ(LowFps.Comparator, FString(TXT("less_than")));
	HLVM_TEST_EXPECT_EQ(LowFps.ConsecutiveSamples, static_cast<TUINT32>(1));

	const FAnomalyBreach GoodFps = Detector.Observe(
		MakeSample(FString(TXT("fps")), 2u, 45.0F));
	HLVM_TEST_EXPECT_FALSE(GoodFps.bBreached);

	HLVM_TEST_EXPECT_FALSE(Detector.Observe(
		MakeSample(FString(TXT("frame_time_ms")), 3u, 40.0F)).bBreached);
	HLVM_TEST_EXPECT_FALSE(Detector.Observe(
		MakeSample(FString(TXT("frame_time_ms")), 4u, 41.0F)).bBreached);

	const FAnomalyBreach FrameTimeBreach = Detector.Observe(
		MakeSample(FString(TXT("frame_time_ms")), 5u, 42.0F));
	HLVM_TEST_EXPECT_TRUE(FrameTimeBreach.bBreached);
	HLVM_TEST_EXPECT_EQ(FrameTimeBreach.ConsecutiveSamples, static_cast<TUINT32>(3));
	HLVM_TEST_EXPECT_NEAR(FrameTimeBreach.Observed, 42.0F, 1e-3F);

	// A value below threshold resets the consecutive counter.
	HLVM_TEST_EXPECT_FALSE(Detector.Observe(
		MakeSample(FString(TXT("frame_time_ms")), 6u, 32.0F)).bBreached);
	HLVM_TEST_EXPECT_FALSE(Detector.Observe(
		MakeSample(FString(TXT("frame_time_ms")), 7u, 40.0F)).bBreached);
	HLVM_TEST_EXPECT_FALSE(Detector.Observe(
		MakeSample(FString(TXT("frame_time_ms")), 8u, 41.0F)).bBreached);

	TVector<FAnomalySample> Batch;
	Batch.Add(MakeSample(FString(TXT("fps")), 9u, 10.0F));
	Batch.Add(MakeSample(FString(TXT("fps")), 10u, 20.0F));
	const TVector<FAnomalyBreach> Breaches = Detector.ObserveBatch(Batch);
	HLVM_TEST_EXPECT_EQ(Breaches.size(), static_cast<size_t>(2));

	HLVM_LOG(LogTest, info, TXT("anomaly-threshold low_fps={} frame_time_consecutive={} batch={}"),
		LowFps.Observed, FrameTimeBreach.ConsecutiveSamples,
		static_cast<TUINT64>(Breaches.size()));
}
