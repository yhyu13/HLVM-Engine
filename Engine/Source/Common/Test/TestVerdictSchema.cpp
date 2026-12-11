/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestVerdictSchema — L2 contract test for S2 (T-007 / FR-008).
 *
 * The RECORD harness writes the verdict after the last test, so this test
 * spawns the same executable twice with a name filter:
 *
 *   - mode "pass": child exits 0  -> verdict.status == "passed", exit_code == 0
 *   - mode "fail": child exits 1  -> verdict.status == "failed", exit_code == 1
 *
 * Both runs assert that the JSON status matches the real process exit code and
 * that the failing RECORD name, seed, repro-capsule field and failure class are
 * present. The JUnit file is checked in the failing case.
 */

#include "Test.h"

#include <boost/filesystem.hpp>
#include <boost/system/error_code.hpp>
#include <rapidjson/document.h>

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

#if !defined(_WIN32)
	#include <sys/wait.h>
#endif

DECLARE_LOG_CATEGORY(LogTest)

namespace
{
	std::string Narrow(const FString& Value)
	{
		return std::string(Value.ToCharCStr(), Value.size());
	}

	FPath AbsoluteExecutable()
	{
		const boost::filesystem::path Executable = boost::filesystem::path(GExecutableDirectory.ToCharCStr())
			/ boost::filesystem::path(GExecutableName.ToCharCStr());
		const std::string AbsolutePath = boost::filesystem::absolute(Executable).string();
		return FPath(AbsolutePath.c_str());
	}

	int DecodeSystemStatus(int RawStatus)
	{
		if (RawStatus == -1)
		{
			return -1;
		}
#if defined(_WIN32)
		return RawStatus;
#else
		if (WIFEXITED(RawStatus))
		{
			return WEXITSTATUS(RawStatus);
		}
		return -1;
#endif
	}

	int RunSelfTest(const std::string& Mode, const std::string& VerdictDirectory)
	{
#if defined(_WIN32)
		_putenv_s("HLVM_VERDICT_DIR", VerdictDirectory.c_str());
		_putenv_s("HLVM_VERDICT_SELFTEST", Mode.c_str());
#else
		setenv("HLVM_VERDICT_DIR", VerdictDirectory.c_str(), 1);
		setenv("HLVM_VERDICT_SELFTEST", Mode.c_str(), 1);
#endif

		const std::string Command = "'" + Narrow(FString(AbsoluteExecutable().ToCharCStr()))
			+ "' --filter=VerdictSelfTest";
		const int RawStatus = std::system(Command.c_str());

#if defined(_WIN32)
		_putenv_s("HLVM_VERDICT_SELFTEST", "");
		_putenv_s("HLVM_VERDICT_DIR", "");
#else
		unsetenv("HLVM_VERDICT_SELFTEST");
		unsetenv("HLVM_VERDICT_DIR");
#endif
		return DecodeSystemStatus(RawStatus);
	}

	bool ReadWholeFile(const FPath& File, std::string& OutContent)
	{
		std::ifstream Input(File.ToCharCStr(), std::ios::in | std::ios::binary);
		if (!Input.is_open())
		{
			return false;
		}
		OutContent.assign(std::istreambuf_iterator<char>(Input), std::istreambuf_iterator<char>());
		return true;
	}

	bool ParseJsonFile(const FPath& File, rapidjson::Document& Document)
	{
		std::string Content;
		if (!ReadWholeFile(File, Content))
		{
			return false;
		}
		Document.Parse(Content.c_str());
		return !Document.HasParseError() && Document.IsObject();
	}

	const rapidjson::Value* FindTestRecord(const rapidjson::Document& Document, const char* Name)
	{
		if (!Document.HasMember("tests") || !Document["tests"].IsArray())
		{
			return nullptr;
		}
		for (const rapidjson::Value& Item : Document["tests"].GetArray())
		{
			if (!Item.IsObject() || !Item.HasMember("record") || !Item["record"].IsString())
			{
				continue;
			}
			if (std::string(Item["record"].GetString()) == Name)
			{
				return &Item;
			}
		}
		return nullptr;
	}

	FString GetStringField(const rapidjson::Document& Document, const char* Name)
	{
		if (!Document.HasMember(Name) || !Document[Name].IsString())
		{
			return FString();
		}
		return FString(Document[Name].GetString());
	}
} // namespace

// Deliberately fails only when the parent asks for the "fail" mode. The normal
// suite run ("pass" / unset) keeps this green.
RECORD(VerdictSelfTest, true)
{
	const char* Mode = std::getenv("HLVM_VERDICT_SELFTEST");
	if (Mode != nullptr && std::string(Mode) == std::string("fail"))
	{
		HLVM_TEST_EXPECT_EQ(1, 2);
	}
	else
	{
		HLVM_TEST_EXPECT_EQ(2, 2);
	}
}

RECORD(VerdictSchema_StatusMatchesExitCode, true)
{
	const FPath Directory = FPath::Combine(GExecutableDirectory, FPath(TXT("TelemetryVerdictTest")));
	boost::system::error_code Ec;
	boost::filesystem::remove_all(Directory.ToCharCStr(), Ec);
	boost::filesystem::create_directories(Directory.ToCharCStr(), Ec);
	HLVM_TEST_EXPECT_TRUE(boost::filesystem::is_directory(Directory.ToCharCStr()));

	const std::string DirectoryPath = Narrow(FString(Directory.ToCharCStr()));
	const std::string ExeName = Narrow(GExecutableName);
	const std::string JsonFileName = ExeName + ".verdict.json";
	const std::string JunitFileName = ExeName + ".junit.xml";
	const FString	  JsonPathString = FPath::Combine(Directory, FPath(JsonFileName.c_str())).ToCharCStr();
	const FString	  JunitPathString = FPath::Combine(Directory, FPath(JunitFileName.c_str())).ToCharCStr();

	// ---- passing run ----------------------------------------------------
	const int PassExitCode = RunSelfTest("pass", DirectoryPath);
	HLVM_TEST_EXPECT_EQ(PassExitCode, 0);

	rapidjson::Document PassDocument;
	if (!ParseJsonFile(FPath(JsonPathString), PassDocument))
	{
		HLVM_TEST_EXPECT_TRUE(false);
		return;
	}
	HLVM_TEST_EXPECT_EQ(Narrow(GetStringField(PassDocument, "status")), std::string("passed"));
	HLVM_TEST_EXPECT_TRUE(PassDocument.HasMember("exit_code"));
	if (PassDocument.HasMember("exit_code") && PassDocument["exit_code"].IsInt())
	{
		HLVM_TEST_EXPECT_EQ(PassDocument["exit_code"].GetInt(), PassExitCode);
	}
	HLVM_TEST_EXPECT_TRUE(PassDocument.HasMember("seed"));
	HLVM_TEST_EXPECT_TRUE(PassDocument.HasMember("repro_capsule"));
	HLVM_TEST_EXPECT_TRUE(PassDocument.HasMember("repro_capsule_present"));
	HLVM_TEST_EXPECT_TRUE(PassDocument.HasMember("build_id"));
	HLVM_TEST_EXPECT_TRUE(PassDocument.HasMember("correlation_id"));
	HLVM_TEST_EXPECT_EQ(Narrow(GetStringField(PassDocument, "schema")), std::string("hlvm.test-verdict/1"));

	const rapidjson::Value* PassRecord = FindTestRecord(PassDocument, "VerdictSelfTest");
	HLVM_TEST_EXPECT_TRUE(PassRecord != nullptr);
	if (PassRecord != nullptr)
	{
		HLVM_TEST_EXPECT_EQ(std::string((*PassRecord)["status"].GetString()), std::string("passed"));
	}

	// ---- failing run ----------------------------------------------------
	const int FailExitCode = RunSelfTest("fail", DirectoryPath);
	HLVM_TEST_EXPECT_NE(FailExitCode, 0);

	rapidjson::Document FailDocument;
	if (!ParseJsonFile(FPath(JsonPathString), FailDocument))
	{
		HLVM_TEST_EXPECT_TRUE(false);
		return;
	}
	HLVM_TEST_EXPECT_EQ(Narrow(GetStringField(FailDocument, "status")), std::string("failed"));
	HLVM_TEST_EXPECT_TRUE(FailDocument.HasMember("exit_code"));
	if (FailDocument.HasMember("exit_code") && FailDocument["exit_code"].IsInt())
	{
		HLVM_TEST_EXPECT_EQ(FailDocument["exit_code"].GetInt(), FailExitCode);
	}

	const rapidjson::Value* FailRecord = FindTestRecord(FailDocument, "VerdictSelfTest");
	HLVM_TEST_EXPECT_TRUE(FailRecord != nullptr);
	if (FailRecord != nullptr)
	{
		HLVM_TEST_EXPECT_EQ(std::string((*FailRecord)["status"].GetString()), std::string("failed"));
		HLVM_TEST_EXPECT_EQ(std::string((*FailRecord)["failure_class"].GetString()), std::string("assertion"));
		HLVM_TEST_EXPECT_TRUE((*FailRecord).HasMember("seed"));
	}

	// ---- JUnit ----------------------------------------------------------
	std::string JunitContent;
	HLVM_TEST_EXPECT_TRUE(ReadWholeFile(FPath(JunitPathString), JunitContent));
	HLVM_TEST_EXPECT_TRUE(JunitContent.find("<testsuites") != std::string::npos);
	HLVM_TEST_EXPECT_TRUE(JunitContent.find("<testcase") != std::string::npos);
	HLVM_TEST_EXPECT_TRUE(JunitContent.find("failures=\"1\"") != std::string::npos);
	HLVM_TEST_EXPECT_TRUE(JunitContent.find("VerdictSelfTest") != std::string::npos);
}
