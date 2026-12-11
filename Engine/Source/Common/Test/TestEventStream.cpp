/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestEventStream — L2 contract test for S2 (T-006 / FR-007).
 *
 * Proves the JSONL event stream contract:
 *   - one JSON object per line, every line parses on its own;
 *   - one stable correlation id across all lines of a stream;
 *   - no absolute machine path survives redaction;
 *   - quotes, backslashes and newlines are JSON-escaped correctly.
 */

#include "Test.h"

#include "Telemetry/EventStream.h"

#include <boost/filesystem.hpp>
#include <boost/system/error_code.hpp>
#include <rapidjson/document.h>

#include <cstring>
#include <fstream>
#include <string>
#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

namespace
{
	FPath MakeTestDirectory(const TCHAR* Name)
	{
		const FPath Directory = FPath::Combine(GExecutableDirectory, FPath(Name));
		boost::system::error_code Ec;
		boost::filesystem::remove_all(Directory.ToCharCStr(), Ec);
		boost::filesystem::create_directories(Directory.ToCharCStr(), Ec);
		return Directory;
	}

	std::vector<std::string> ReadLines(const FPath& File)
	{
		std::vector<std::string> Lines;
		std::ifstream			 Input(File.ToCharCStr());
		std::string				 Line;
		while (std::getline(Input, Line))
		{
			Lines.push_back(Line);
		}
		return Lines;
	}

	std::string Narrow(const FString& Value)
	{
		return std::string(Value.ToCharCStr(), Value.size());
	}
} // namespace

RECORD(EventStream_JsonlLinesParse, true)
{
	const FPath Directory = MakeTestDirectory(TXT("TelemetryEventStreamTest"));
	HLVM_TEST_EXPECT_TRUE(boost::filesystem::is_directory(Directory.ToCharCStr()));

	const FPath File = FPath::Combine(Directory, FPath(TXT("events.jsonl")));

	{
		hlvm::FEventStream Stream(FString(File.ToCharCStr()), FString(TXT("corr-test-001")));
		HLVM_TEST_EXPECT_TRUE(Stream.IsValid());
		HLVM_TEST_EXPECT_EQ(Narrow(Stream.GetCorrelationId()), std::string("corr-test-001"));

		for (int Index = 0; Index < 3; ++Index)
		{
			hlvm::FTelemetryEvent Event;
			Event.Type = FString(TXT("test.event"));
			Event.Severity = FString(TXT("info"));
			Event.Message = FString::Format(TXT("iteration {} root={}"), Index, FString(GProjectRoot.ToCharCStr()));
			Event.Fields.Add({ FString(TXT("index")), FString::Format(TXT("{}"), Index) });
			Event.Fields.Add({ FString(TXT("absolute")), FString(TXT("/home/agent/secret/file.cpp")) });
			HLVM_TEST_EXPECT_TRUE(Stream.Emit(Event));
		}
	}

	const std::vector<std::string> Lines = ReadLines(File);
	HLVM_TEST_EXPECT_EQ(static_cast<int>(Lines.size()), 3);

	for (const std::string& Line : Lines)
	{
		rapidjson::Document Document;
		Document.Parse(Line.c_str());
		HLVM_TEST_EXPECT_FALSE(Document.HasParseError());
		HLVM_TEST_EXPECT_TRUE(Document.IsObject());
		if (Document.HasParseError() || !Document.IsObject())
		{
			continue;
		}
		HLVM_TEST_EXPECT_TRUE(Document.HasMember("schema"));
		HLVM_TEST_EXPECT_TRUE(Document.HasMember("correlation_id"));
		HLVM_TEST_EXPECT_TRUE(Document.HasMember("type"));
		HLVM_TEST_EXPECT_TRUE(Document.HasMember("fields"));
		if (Document.HasMember("fields"))
		{
			HLVM_TEST_EXPECT_TRUE(Document["fields"].IsObject());
		}

		if (Document.HasMember("correlation_id") && Document["correlation_id"].IsString())
		{
			HLVM_TEST_EXPECT_EQ(std::string(Document["correlation_id"].GetString()), std::string("corr-test-001"));
		}

		HLVM_TEST_EXPECT_TRUE(Line.find("/home/") == std::string::npos);
		HLVM_TEST_EXPECT_TRUE(Line.find("<redacted-path>") != std::string::npos);

		if (std::strlen(GProjectRoot.ToCharCStr()) > 1)
		{
			HLVM_TEST_EXPECT_TRUE(Line.find(GProjectRoot.ToCharCStr()) == std::string::npos);
			HLVM_TEST_EXPECT_TRUE(Line.find("$PROJECT_ROOT") != std::string::npos);
		}
	}
}

RECORD(EventStream_JsonEscapingAndGeneratedId, true)
{
	const FPath Directory = MakeTestDirectory(TXT("TelemetryEventStreamEscapeTest"));
	const FPath File = FPath::Combine(Directory, FPath(TXT("escaped.jsonl")));

	const FString Message = FString(TXT("quote=\" backslash=\\ newline=\n tab=\t end"));

	FString GeneratedId;
	{
		hlvm::FEventStream Stream(FString(File.ToCharCStr()));
		HLVM_TEST_EXPECT_TRUE(Stream.IsValid());
		GeneratedId = Stream.GetCorrelationId();
		HLVM_TEST_EXPECT_TRUE(GeneratedId.Num() > 0);

		hlvm::FTelemetryEvent Event;
		Event.Type = FString(TXT("escape.check"));
		Event.Message = Message;
		HLVM_TEST_EXPECT_TRUE(Stream.Emit(Event));
	}

	const std::vector<std::string> Lines = ReadLines(File);
	HLVM_TEST_EXPECT_EQ(static_cast<int>(Lines.size()), 1);

	if (!Lines.empty())
	{
		rapidjson::Document Document;
		Document.Parse(Lines.front().c_str());
		HLVM_TEST_EXPECT_FALSE(Document.HasParseError());
		if (Document.HasParseError() || !Document.IsObject())
		{
			return;
		}
		if (Document.HasMember("message") && Document["message"].IsString())
		{
			HLVM_TEST_EXPECT_EQ(std::string(Document["message"].GetString()), Narrow(Message));
		}
		if (Document.HasMember("correlation_id") && Document["correlation_id"].IsString())
		{
			HLVM_TEST_EXPECT_EQ(std::string(Document["correlation_id"].GetString()), Narrow(GeneratedId));
		}
	}
}
