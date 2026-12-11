/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * Implementation of FTestVerdictWriter (Public/Telemetry/TestVerdict.h).
 */

#include "Telemetry/TestVerdict.h"

#include "Global.h"
#include "Telemetry/EventStream.h"

#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <boost/filesystem.hpp>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>
#include <string>

namespace
{
	std::string TestVerdictToNarrow(const FString& Input)
	{
		return std::string(Input.ToCharCStr(), Input.size());
	}

	std::string TestVerdictMakeIsoTimestamp()
	{
		using SystemClock = std::chrono::system_clock;

		const SystemClock::time_point Now = SystemClock::now();
		const auto					 MsSinceEpoch =
			std::chrono::duration_cast<std::chrono::milliseconds>(Now.time_since_epoch()).count();
		const std::time_t Seconds = static_cast<std::time_t>(MsSinceEpoch / 1000);
		const long long	  Millis = static_cast<long long>(MsSinceEpoch % 1000);

		std::tm Tm{};
#if defined(_WIN32)
		gmtime_s(&Tm, &Seconds);
#else
		gmtime_r(&Seconds, &Tm);
#endif

		char Buffer[40] = {};
		std::snprintf(Buffer, sizeof(Buffer), "%04d-%02d-%02dT%02d:%02d:%02d.%03lldZ",
			Tm.tm_year + 1900, Tm.tm_mon + 1, Tm.tm_mday,
			Tm.tm_hour, Tm.tm_min, Tm.tm_sec, Millis);
		return std::string(Buffer);
	}

	std::string TestVerdictEscapeXml(const std::string& Input)
	{
		std::string Result;
		Result.reserve(Input.size());
		for (const char Value : Input)
		{
			switch (Value)
			{
			case '&':
				Result.append("&amp;");
				break;
			case '<':
				Result.append("&lt;");
				break;
			case '>':
				Result.append("&gt;");
				break;
			case '"':
				Result.append("&quot;");
				break;
			case '\'':
				Result.append("&apos;");
				break;
			case '\n':
				Result.append("&#10;");
				break;
			case '\r':
				Result.append("&#13;");
				break;
			case '\t':
				Result.append("&#9;");
				break;
			default:
				Result.push_back(Value);
				break;
			}
		}
		return Result;
	}

	bool TestVerdictWriteTextFile(const std::string& FilePath, const std::string& Content)
	{
		std::ofstream Output(FilePath.c_str(), std::ios::out | std::ios::trunc | std::ios::binary);
		if (!Output.is_open())
		{
			return false;
		}
		Output.write(Content.data(), static_cast<std::streamsize>(Content.size()));
		Output.flush();
		return Output.good();
	}

	FString TestVerdictJoinPath(const FString& Directory, const std::string& FileName)
	{
		const boost::filesystem::path Joined =
			boost::filesystem::path(Directory.ToCharCStr()) / boost::filesystem::path(FileName);
		return FString(Joined.string());
	}
} // namespace

namespace hlvm
{
	bool FTestVerdictWriter::Emit(const FSuiteVerdict& Verdict)
	{
		FSuiteVerdict Effective = Verdict;

		if (Effective.SuiteName.empty())
		{
			Effective.SuiteName = TXT("unknown");
		}
		if (Effective.Status.empty())
		{
			Effective.Status = Effective.bPassed ? TXT("passed") : TXT("failed");
		}
		if (Effective.BuildId.empty())
		{
			Effective.BuildId = BuildId();
		}
		if (Effective.CorrelationId.empty())
		{
			Effective.CorrelationId = FEventStream::MakeCorrelationId();
		}

		const FString					OutputDir = ResolveOutputDirectory();
		const boost::filesystem::path DirPath(OutputDir.ToCharCStr());

		boost::system::error_code Ec;
		boost::filesystem::create_directories(DirPath, Ec);
		if (Ec && !boost::filesystem::is_directory(DirPath))
		{
			return false;
		}

		const std::string				CapsuleName = TestVerdictToNarrow(Effective.SuiteName) + ".repro.capsule.json";
		const boost::filesystem::path CapsulePath = DirPath / boost::filesystem::path(CapsuleName);
		Effective.ReproCapsulePath = FString(CapsulePath.string());

		boost::system::error_code ExistsEc;
		Effective.bReproCapsulePresent = boost::filesystem::exists(CapsulePath, ExistsEc);

		FString	   JsonPath;
		FString	   JunitPath;
		const bool bJsonWritten = WriteJson(Effective, OutputDir, JsonPath);
		const bool bJunitWritten = WriteJUnit(Effective, OutputDir, JunitPath);
		return bJsonWritten && bJunitWritten;
	}

	FString FTestVerdictWriter::ResolveOutputDirectory()
	{
		const char* EnvDirectory = std::getenv("HLVM_VERDICT_DIR");
		const boost::filesystem::path Candidate =
			(EnvDirectory != nullptr && EnvDirectory[0] != '\0')
			? boost::filesystem::path(EnvDirectory)
			: boost::filesystem::path(GExecutableDirectory.ToCharCStr());

		if (Candidate.empty())
		{
			return FString(TXT("."));
		}

		boost::system::error_code Ec;
		const boost::filesystem::path AbsolutePath = boost::filesystem::absolute(Candidate, Ec);
		return FString(Ec ? Candidate.string() : AbsolutePath.string());
	}

	FString FTestVerdictWriter::BuildId()
	{
		const TCHAR* Configuration = TXT("release");
		if (HLVM_BUILD_DEBUG)
		{
			Configuration = TXT("debug");
		}
		else if (HLVM_BUILD_DEVELOPMENT)
		{
			Configuration = TXT("development");
		}
		return FString::Format(TXT("{}.{}.{}-{}"),
			HLVM_MAJOR_VERSION, HLVM_MINOR_VERSION, HLVM_PATCH_VERSION, Configuration);
	}

	FString FTestVerdictWriter::ClassifyFailure(bool bReturnFailure, const FString& Detail)
	{
		if (!Detail.empty())
		{
			return FString(TXT("assertion"));
		}
		if (bReturnFailure)
		{
			return FString(TXT("return"));
		}
		return FString(TXT("none"));
	}

	bool FTestVerdictWriter::WriteJson(const FSuiteVerdict& Verdict, const FString& OutputDir, FString& OutPath)
	{
		rapidjson::StringBuffer						   Buffer;
		rapidjson::PrettyWriter<rapidjson::StringBuffer> Writer(Buffer);

		const std::string Timestamp = TestVerdictMakeIsoTimestamp();

		TUINT64 TotalAssertions = 0;
		TUINT64 TotalFailures = 0;
		TUINT32 FailedTests = 0;
		for (const FTestResultRecord& Test : Verdict.Tests)
		{
			TotalAssertions += Test.Assertions;
			TotalFailures += Test.Failures;
			if (Test.Failures > 0 || Test.Status != FString(TXT("passed")))
			{
				++FailedTests;
			}
		}

		Writer.StartObject();
		Writer.Key("schema");
		Writer.String("hlvm.test-verdict/1");
		Writer.Key("suite");
		Writer.String(TestVerdictToNarrow(Verdict.SuiteName).c_str());
		Writer.Key("status");
		Writer.String(TestVerdictToNarrow(Verdict.Status).c_str());
		Writer.Key("passed");
		Writer.Bool(Verdict.bPassed);
		Writer.Key("exit_code");
		Writer.Int(static_cast<int>(Verdict.ExitCode));
		Writer.Key("seed");
		Writer.Uint64(static_cast<std::uint64_t>(Verdict.RootSeed));
		Writer.Key("build_id");
		Writer.String(TestVerdictToNarrow(Verdict.BuildId).c_str());
		Writer.Key("correlation_id");
		Writer.String(TestVerdictToNarrow(Verdict.CorrelationId).c_str());
		Writer.Key("generated_at");
		Writer.String(Timestamp.c_str());
		Writer.Key("repro_capsule");
		Writer.String(TestVerdictToNarrow(Verdict.ReproCapsulePath).c_str());
		Writer.Key("repro_capsule_present");
		Writer.Bool(Verdict.bReproCapsulePresent);

		Writer.Key("tests");
		Writer.StartArray();
		for (const FTestResultRecord& Test : Verdict.Tests)
		{
			const std::string Detail = TestVerdictToNarrow(FEventStream::Redact(Test.Detail));

			Writer.StartObject();
			Writer.Key("record");
			Writer.String(TestVerdictToNarrow(Test.RecordName).c_str());
			Writer.Key("status");
			Writer.String(TestVerdictToNarrow(Test.Status).c_str());
			Writer.Key("seed");
			Writer.Uint(static_cast<unsigned int>(Test.Seed));
			Writer.Key("assertions");
			Writer.Uint(static_cast<unsigned int>(Test.Assertions));
			Writer.Key("failures");
			Writer.Uint(static_cast<unsigned int>(Test.Failures));
			Writer.Key("failure_class");
			Writer.String(TestVerdictToNarrow(Test.FailureClass).c_str());
			Writer.Key("duration_sec");
			Writer.Double(Test.DurationSeconds);
			Writer.Key("detail");
			Writer.String(Detail.c_str());
			Writer.EndObject();
		}
		Writer.EndArray();

		Writer.Key("counts");
		Writer.StartObject();
		Writer.Key("tests");
		Writer.Uint(static_cast<unsigned int>(Verdict.Tests.size()));
		Writer.Key("failed");
		Writer.Uint(static_cast<unsigned int>(FailedTests));
		Writer.Key("assertions");
		Writer.Uint64(static_cast<std::uint64_t>(TotalAssertions));
		Writer.Key("failures");
		Writer.Uint64(static_cast<std::uint64_t>(TotalFailures));
		Writer.EndObject();

		Writer.EndObject();

		OutPath = TestVerdictJoinPath(OutputDir, TestVerdictToNarrow(Verdict.SuiteName) + ".verdict.json");
		return TestVerdictWriteTextFile(TestVerdictToNarrow(OutPath), std::string(Buffer.GetString(), Buffer.GetSize()));
	}

	bool FTestVerdictWriter::WriteJUnit(const FSuiteVerdict& Verdict, const FString& OutputDir, FString& OutPath)
	{
		TUINT32			 FailedTests = 0;
		double			 TotalSeconds = 0.0;
		std::ostringstream Xml;

		for (const FTestResultRecord& Test : Verdict.Tests)
		{
			TotalSeconds += Test.DurationSeconds;
			if (Test.Failures > 0 || Test.Status != FString(TXT("passed")))
			{
				++FailedTests;
			}
		}

		const std::string SuiteName = TestVerdictEscapeXml(TestVerdictToNarrow(Verdict.SuiteName));

		Xml << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
		Xml << "<testsuites tests=\"" << Verdict.Tests.size() << "\" failures=\"" << FailedTests << "\">\n";
		Xml << "  <testsuite name=\"" << SuiteName << "\" tests=\"" << Verdict.Tests.size()
			<< "\" failures=\"" << FailedTests << "\" errors=\"0\" time=\"" << TotalSeconds << "\">\n";

		for (const FTestResultRecord& Test : Verdict.Tests)
		{
			const std::string RecordName = TestVerdictEscapeXml(TestVerdictToNarrow(Test.RecordName));
			const std::string Detail = TestVerdictEscapeXml(TestVerdictToNarrow(FEventStream::Redact(Test.Detail)));

			Xml << "    <testcase classname=\"" << SuiteName << "\" name=\"" << RecordName
				<< "\" time=\"" << Test.DurationSeconds << "\"";

			if (Test.Failures > 0 || Test.Status != FString(TXT("passed")))
			{
				Xml << ">\n";
				Xml << "      <failure message=\"" << Detail << "\">" << Detail << "</failure>\n";
				Xml << "    </testcase>\n";
			}
			else
			{
				Xml << " />\n";
			}
		}

		Xml << "  </testsuite>\n";
		Xml << "</testsuites>\n";

		OutPath = TestVerdictJoinPath(OutputDir, TestVerdictToNarrow(Verdict.SuiteName) + ".junit.xml");
		return TestVerdictWriteTextFile(TestVerdictToNarrow(OutPath), Xml.str());
	}
} // namespace hlvm
