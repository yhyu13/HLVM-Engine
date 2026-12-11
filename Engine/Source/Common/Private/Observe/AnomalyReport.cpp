/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * Implementation of FAnomalyDetector, FAnomalyReportWriter and FAnomalyMonitor
 * (Public/Observe/AnomalyReport.h).
 */

#include "Observe/AnomalyReport.h"

#include "Telemetry/EventStream.h"
#include "Telemetry/TestVerdict.h"

#include <boost/filesystem.hpp>
#include <boost/system/error_code.hpp>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>

#include <fstream>
#include <string>

namespace hlvm
{
namespace
{
	bool AnomalyMatches(const FAnomalyRule& Rule, TFLOAT Value)
	{
		switch (Rule.Comparator)
		{
		case EAnomalyComparator::GreaterThan:
			return Value > Rule.Threshold;
		case EAnomalyComparator::GreaterOrEqual:
			return Value >= Rule.Threshold;
		case EAnomalyComparator::LessThan:
			return Value < Rule.Threshold;
		case EAnomalyComparator::LessOrEqual:
			return Value <= Rule.Threshold;
		}
		return false;
	}

	FString AnomalyComparatorName(EAnomalyComparator Comparator)
	{
		switch (Comparator)
		{
		case EAnomalyComparator::GreaterThan:
			return FString(TXT("greater_than"));
		case EAnomalyComparator::GreaterOrEqual:
			return FString(TXT("greater_or_equal"));
		case EAnomalyComparator::LessThan:
			return FString(TXT("less_than"));
		case EAnomalyComparator::LessOrEqual:
			return FString(TXT("less_or_equal"));
		}
		return FString(TXT("unknown"));
	}

	bool AnomalyEnsureParentDirectory(const FString& FilePath)
	{
		const boost::filesystem::path Path(FilePath.ToCharCStr());
		if (!Path.has_parent_path())
		{
			return true;
		}

		boost::system::error_code Ec;
		boost::filesystem::create_directories(Path.parent_path(), Ec);
		return !Ec;
	}

	bool AnomalyWriteFile(const FString& FilePath, const FString& Content)
	{
		std::ofstream Output(FilePath.ToCharCStr(),
			std::ios::out | std::ios::trunc | std::ios::binary);
		if (!Output.is_open())
		{
			return false;
		}

		Output.write(Content.ToCharCStr(), static_cast<std::streamsize>(Content.size()));
		Output.flush();
		const bool bGood = Output.good();
		Output.close();
		return bGood;
	}

	void AnomalyWriteString(rapidjson::PrettyWriter<rapidjson::StringBuffer>& Writer,
		const char* Key, const FString& Value)
	{
		Writer.Key(Key);
		Writer.String(Value.ToCharCStr(), static_cast<rapidjson::SizeType>(Value.size()));
	}

	void AnomalyWriteEvent(rapidjson::PrettyWriter<rapidjson::StringBuffer>& Writer,
		const FTimelineEvent& Event)
	{
		Writer.StartObject();
		Writer.Key("tick");
		Writer.Uint64(Event.Tick);
		Writer.Key("sequence");
		Writer.Uint64(Event.Sequence);
		AnomalyWriteString(Writer, "correlation_id", Event.CorrelationId);
		AnomalyWriteString(Writer, "type", Event.Type);
		AnomalyWriteString(Writer, "severity", Event.Severity);
		AnomalyWriteString(Writer, "message", Event.Message);

		Writer.Key("fields");
		Writer.StartObject();
		for (const FTelemetryField& Field : Event.Fields)
		{
			Writer.Key(Field.Key.ToCharCStr(),
				static_cast<rapidjson::SizeType>(Field.Key.size()));
			Writer.String(Field.Value.ToCharCStr(),
				static_cast<rapidjson::SizeType>(Field.Value.size()));
		}
		Writer.EndObject();
		Writer.EndObject();
	}
} // namespace
	TUINT32 FAnomalyDetector::AddRule(const FAnomalyRule& Rule)
	{
		FRuleState State;
		State.Rule = Rule;
		if (State.Rule.ConsecutiveSamples == 0)
		{
			State.Rule.ConsecutiveSamples = 1;
		}

		mRules.Add(State);
		return static_cast<TUINT32>(mRules.size() - static_cast<size_t>(1));
	}

	void FAnomalyDetector::Clear()
	{
		mRules.clear();
	}

	TUINT64 FAnomalyDetector::NumRules() const
	{
		return static_cast<TUINT64>(mRules.size());
	}

	FAnomalyBreach FAnomalyDetector::Observe(const FAnomalySample& Sample)
	{
		for (FRuleState& State : mRules)
		{
			if (State.Rule.Metric != Sample.Metric)
			{
				continue;
			}

			if (!AnomalyMatches(State.Rule, Sample.Value))
			{
				State.ConsecutiveMatches = 0;
				continue;
			}

			const TUINT32 Required =
				State.Rule.ConsecutiveSamples == 0 ? 1u : State.Rule.ConsecutiveSamples;
			State.ConsecutiveMatches = State.ConsecutiveMatches + 1;
			if (State.ConsecutiveMatches < Required)
			{
				continue;
			}

			FAnomalyBreach Breach;
			Breach.bBreached = true;
			Breach.Metric = Sample.Metric;
			Breach.Severity = State.Rule.Severity;
			Breach.Comparator = AnomalyComparatorName(State.Rule.Comparator);
			Breach.Threshold = State.Rule.Threshold;
			Breach.Observed = Sample.Value;
			Breach.Tick = Sample.Tick;
			Breach.ConsecutiveSamples = State.ConsecutiveMatches;
			Breach.Description = State.Rule.Description;
			return Breach;
		}

		return FAnomalyBreach{};
	}

	TVector<FAnomalyBreach> FAnomalyDetector::ObserveBatch(
		const TVector<FAnomalySample>& Samples)
	{
		TVector<FAnomalyBreach> Breaches;
		for (const FAnomalySample& Sample : Samples)
		{
			const FAnomalyBreach Breach = Observe(Sample);
			if (Breach.bBreached)
			{
				Breaches.Add(Breach);
			}
		}
		return Breaches;
	}

	bool FAnomalyReportWriter::SerializeReport(const FAnomalyBugReport& Report,
		FString& OutJson)
	{
		rapidjson::StringBuffer						   Buffer;
		rapidjson::PrettyWriter<rapidjson::StringBuffer> Writer(Buffer);
		Writer.StartObject();

		Writer.Key("schema");
		Writer.String(FAnomalyBugReport::SchemaId);
		AnomalyWriteString(Writer, "build_id", Report.BuildId);
		AnomalyWriteString(Writer, "correlation_id", Report.CorrelationId);
		AnomalyWriteString(Writer, "test", Report.TestName);
		AnomalyWriteString(Writer, "capsule_test", Report.CapsuleTestName);
		AnomalyWriteString(Writer, "capsule_verdict", Report.CapsuleVerdict);
		AnomalyWriteString(Writer, "capsule_path", Report.CapsulePath);

		Writer.Key("breach");
		Writer.StartObject();
		AnomalyWriteString(Writer, "metric", Report.Breach.Metric);
		AnomalyWriteString(Writer, "severity", Report.Breach.Severity);
		AnomalyWriteString(Writer, "comparator", Report.Breach.Comparator);
		Writer.Key("threshold");
		Writer.Double(static_cast<double>(Report.Breach.Threshold));
		Writer.Key("observed");
		Writer.Double(static_cast<double>(Report.Breach.Observed));
		Writer.Key("tick");
		Writer.Uint64(Report.Breach.Tick);
		Writer.Key("consecutive_samples");
		Writer.Uint(Report.Breach.ConsecutiveSamples);
		AnomalyWriteString(Writer, "description", Report.Breach.Description);
		Writer.EndObject();

		Writer.Key("recent_event_count");
		Writer.Uint64(static_cast<TUINT64>(Report.RecentEvents.size()));
		Writer.Key("recent_events");
		Writer.StartArray();
		for (const FTimelineEvent& Event : Report.RecentEvents)
		{
			AnomalyWriteEvent(Writer, Event);
		}
		Writer.EndArray();

		Writer.Key("notes");
		Writer.StartArray();
		for (const FString& Note : Report.Notes)
		{
			Writer.String(Note.ToCharCStr(), static_cast<rapidjson::SizeType>(Note.size()));
		}
		Writer.EndArray();

		Writer.EndObject();

		OutJson = FString(std::string(Buffer.GetString(), Buffer.GetSize()));
		return true;
	}

	bool FAnomalyReportWriter::Write(FAnomalyBugReport& Report, const FReproCapsule& Capsule,
		const FAnomalyReportOptions& Options,
		const FString& ReportPath, const FString& CapsulePath)
	{
		if (ReportPath.empty() || CapsulePath.empty())
		{
			return false;
		}

		if (!AnomalyEnsureParentDirectory(CapsulePath))
		{
			return false;
		}
		if (!FReproCapsuleIO::Save(Capsule, CapsulePath))
		{
			return false;
		}

		Report.CapsulePath = FEventStream::Redact(CapsulePath);
		Report.CapsuleTestName = Capsule.TestName;
		Report.CapsuleVerdict = Capsule.ExpectedVerdict;
		if (Report.BuildId.empty())
		{
			Report.BuildId = FTestVerdictWriter::BuildId();
		}
		if (Report.CorrelationId.empty())
		{
			Report.CorrelationId = Options.CorrelationId;
		}
		if (Report.TestName.empty())
		{
			Report.TestName = Options.TestName.empty() ? Capsule.TestName : Options.TestName;
		}

		Report.RecentEvents.clear();
		Report.RecentEventCount = 0;
		if (Options.RecentTimeline != nullptr && Options.RecentEventLimit > 0)
		{
			const FTimelineQueryResult Tail =
				Options.RecentTimeline->RecentTail(Options.RecentEventLimit);
			Report.RecentEvents = Tail.Events;
			Report.RecentEventCount = static_cast<TUINT64>(Report.RecentEvents.size());
		}

		if (!AnomalyEnsureParentDirectory(ReportPath))
		{
			return false;
		}

		FString Json;
		if (!SerializeReport(Report, Json))
		{
			return false;
		}
		return AnomalyWriteFile(ReportPath, Json);
	}

	FAnomalyObserveResult FAnomalyMonitor::ObserveAndReport(FAnomalyDetector& Detector,
		const FAnomalySample& Sample, const FReproCapsule& Capsule,
		const FAnomalyReportOptions& Options,
		const FString& ReportPath, const FString& CapsulePath)
	{
		FAnomalyObserveResult Result;
		Result.ReportPath = ReportPath;
		Result.CapsulePath = CapsulePath;
		Result.Breach = Detector.Observe(Sample);
		if (!Result.Breach.bBreached)
		{
			return Result;
		}

		FAnomalyBugReport Report;
		Report.Breach = Result.Breach;
		Report.CorrelationId = Options.CorrelationId;
		Report.TestName = Options.TestName.empty() ? Capsule.TestName : Options.TestName;
		Report.Notes.Add(FString(TXT("auto-generated on threshold breach")));

		Result.bReportWritten =
			FAnomalyReportWriter::Write(Report, Capsule, Options, ReportPath, CapsulePath);
		return Result;
	}
} // namespace hlvm
