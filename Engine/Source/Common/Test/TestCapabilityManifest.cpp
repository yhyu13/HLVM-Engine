/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestCapabilityManifest — L2 contract test for S2 (T-008 / FR-009).
 *
 * Runs Scripts/ai_tools/gen_capabilities.py into a temporary file, parses the
 * result with RapidJSON, and asserts:
 *   - the manifest is schema-versioned and every operation group is non-empty;
 *   - known anchors (a CVar, a render pass, a RECORD) are present;
 *   - every `source` path is repository-relative (no absolute machine path);
 *   - the committed Scripts/ai_tools/capabilities.json stays parseable.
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

	int RunCommand(const std::string& Command)
	{
		return DecodeSystemStatus(std::system(Command.c_str()));
	}

	bool ParseJsonFile(const FPath& File, rapidjson::Document& Document)
	{
		std::ifstream Input(File.ToCharCStr(), std::ios::in | std::ios::binary);
		if (!Input.is_open())
		{
			return false;
		}
		std::string Content;
		Content.assign(std::istreambuf_iterator<char>(Input), std::istreambuf_iterator<char>());
		Document.Parse(Content.c_str());
		return !Document.HasParseError() && Document.IsObject();
	}

	bool ContainsName(const rapidjson::Value& Array, const char* Name)
	{
		if (!Array.IsArray())
		{
			return false;
		}
		for (const rapidjson::Value& Item : Array.GetArray())
		{
			if (Item.IsObject() && Item.HasMember("name") && Item["name"].IsString()
				&& std::string(Item["name"].GetString()) == Name)
			{
				return true;
			}
		}
		return false;
	}

	/**
	 * The worktree root, not the shared GProjectRoot: in an Agent Manager
	 * worktree HLVM_ROOT still points at the primary checkout, which would
	 * scan the wrong tree. Walk up from the executable and the working
	 * directory until the generator script is found.
	 */
	FPath FindRepoRoot()
	{
		const boost::filesystem::path ExecutableDirectory(GExecutableDirectory.ToCharCStr());
		const boost::filesystem::path WorkingDirectory = boost::filesystem::current_path();

		const boost::filesystem::path Seeds[] = { ExecutableDirectory, WorkingDirectory };
		for (const boost::filesystem::path& Seed : Seeds)
		{
			boost::system::error_code Ec;
			boost::filesystem::path	  Current = boost::filesystem::absolute(Seed, Ec);
			if (Ec)
			{
				continue;
			}
			while (!Current.empty())
			{
				const boost::filesystem::path Candidate =
					Current / "Scripts" / "ai_tools" / "gen_capabilities.py";
				if (boost::filesystem::is_regular_file(Candidate))
				{
					return FPath(Current.string().c_str());
				}
				const boost::filesystem::path Parent = Current.parent_path();
				if (Parent == Current)
				{
					break;
				}
				Current = Parent;
			}
		}

		return FPath(GProjectRoot.ToCharCStr());
	}

	bool AllSourcesRelative(const rapidjson::Value& Array, std::string& OutOffender)
	{
		if (!Array.IsArray())
		{
			return false;
		}
		for (const rapidjson::Value& Item : Array.GetArray())
		{
			if (!Item.IsObject() || !Item.HasMember("source") || !Item["source"].IsString())
			{
				return false;
			}
			const std::string Source = Item["source"].GetString();
			const bool		  bAbsolutePosix = !Source.empty() && Source.front() == '/';
			const bool		  bAbsoluteWindows = Source.size() > 1 && Source[1] == ':';
			const bool		  bUnc = Source.rfind("\\\\", 0) == 0;
			if (Source.empty() || bAbsolutePosix || bAbsoluteWindows || bUnc)
			{
				OutOffender = Source;
				return false;
			}
		}
		return true;
	}
} // namespace

RECORD(CapabilityManifest_Schema, true)
{
	const FPath RepoRoot = FindRepoRoot();
	const FPath ScriptPath = FPath::Combine(RepoRoot, FPath(TXT("Scripts/ai_tools/gen_capabilities.py")));
	const FPath OutputPath = FPath::Combine(GExecutableDirectory, FPath(TXT("capabilities.test.json")));
	const FPath CommittedPath = FPath::Combine(RepoRoot, FPath(TXT("Scripts/ai_tools/capabilities.json")));

	HLVM_TEST_EXPECT_TRUE(boost::filesystem::is_regular_file(ScriptPath.ToCharCStr()));

	boost::system::error_code Ec;
	boost::filesystem::remove(OutputPath.ToCharCStr(), Ec);

	const std::string Command = "python3 '" + Narrow(FString(ScriptPath.ToCharCStr())) + "' --root '"
		+ Narrow(FString(RepoRoot.ToCharCStr())) + "' --out '" + Narrow(FString(OutputPath.ToCharCStr())) + "'";
	HLVM_TEST_EXPECT_EQ(RunCommand(Command), 0);

	rapidjson::Document Manifest;
	if (!ParseJsonFile(OutputPath, Manifest))
	{
		HLVM_TEST_EXPECT_TRUE(false);
		return;
	}

	HLVM_TEST_EXPECT_TRUE(Manifest.HasMember("schema_version"));
	if (!Manifest.HasMember("schema_version"))
	{
		return;
	}
	HLVM_TEST_EXPECT_TRUE(Manifest["schema_version"].IsInt());
	if (Manifest["schema_version"].IsInt())
	{
		HLVM_TEST_EXPECT_EQ(Manifest["schema_version"].GetInt(), 1);
	}

	HLVM_TEST_EXPECT_TRUE(Manifest.HasMember("operations"));
	HLVM_TEST_EXPECT_TRUE(Manifest.HasMember("counts"));
	if (!Manifest.HasMember("operations") || !Manifest["operations"].IsObject())
	{
		return;
	}

	const rapidjson::Value& Operations = Manifest["operations"];
	HLVM_TEST_EXPECT_TRUE(Operations.HasMember("cvars"));
	HLVM_TEST_EXPECT_TRUE(Operations.HasMember("passes"));
	HLVM_TEST_EXPECT_TRUE(Operations.HasMember("tests"));
	if (!Operations.HasMember("cvars") || !Operations.HasMember("passes") || !Operations.HasMember("tests"))
	{
		return;
	}

	const rapidjson::Value& Cvars = Operations["cvars"];
	const rapidjson::Value& Passes = Operations["passes"];
	const rapidjson::Value& Tests = Operations["tests"];

	HLVM_TEST_EXPECT_TRUE(Cvars.IsArray() && Cvars.Size() > 0);
	HLVM_TEST_EXPECT_TRUE(Passes.IsArray() && Passes.Size() > 0);
	HLVM_TEST_EXPECT_TRUE(Tests.IsArray() && Tests.Size() > 0);

	HLVM_TEST_EXPECT_TRUE(ContainsName(Cvars, "r_VSync"));
	HLVM_TEST_EXPECT_TRUE(ContainsName(Passes, "FGBufferFillPass"));
	HLVM_TEST_EXPECT_TRUE(ContainsName(Tests, "CapabilityManifest_Schema"));

	std::string Offender;
	HLVM_TEST_EXPECT_TRUE(AllSourcesRelative(Cvars, Offender));
	HLVM_TEST_EXPECT_TRUE(AllSourcesRelative(Passes, Offender));
	HLVM_TEST_EXPECT_TRUE(AllSourcesRelative(Tests, Offender));

	if (Manifest.HasMember("counts") && Manifest["counts"].IsObject())
	{
		const rapidjson::Value& Counts = Manifest["counts"];
		HLVM_TEST_EXPECT_TRUE(Counts.HasMember("cvars") && Counts["cvars"].IsUint());
		HLVM_TEST_EXPECT_TRUE(Counts.HasMember("passes") && Counts["passes"].IsUint());
		HLVM_TEST_EXPECT_TRUE(Counts.HasMember("tests") && Counts["tests"].IsUint());
		if (Counts.HasMember("cvars") && Counts["cvars"].IsUint())
		{
			HLVM_TEST_EXPECT_EQ(Counts["cvars"].GetUint(), Cvars.Size());
		}
		if (Counts.HasMember("passes") && Counts["passes"].IsUint())
		{
			HLVM_TEST_EXPECT_EQ(Counts["passes"].GetUint(), Passes.Size());
		}
		if (Counts.HasMember("tests") && Counts["tests"].IsUint())
		{
			HLVM_TEST_EXPECT_EQ(Counts["tests"].GetUint(), Tests.Size());
		}
	}

	// The committed snapshot must remain parseable and schema-versioned; it is
	// the artifact an agent reads without running the generator.
	rapidjson::Document Committed;
	if (!ParseJsonFile(CommittedPath, Committed))
	{
		HLVM_TEST_EXPECT_TRUE(false);
		return;
	}
	HLVM_TEST_EXPECT_TRUE(Committed.HasMember("schema_version"));
	if (Committed.HasMember("schema_version") && Committed["schema_version"].IsInt())
	{
		HLVM_TEST_EXPECT_EQ(Committed["schema_version"].GetInt(), 1);
	}
	HLVM_TEST_EXPECT_TRUE(Committed.HasMember("operations"));
	if (Committed.HasMember("operations") && Committed["operations"].IsObject())
	{
		const rapidjson::Value& CommittedOps = Committed["operations"];
		HLVM_TEST_EXPECT_TRUE(CommittedOps.HasMember("cvars"));
		HLVM_TEST_EXPECT_TRUE(CommittedOps.HasMember("tests"));
	}

	boost::filesystem::remove(OutputPath.ToCharCStr(), Ec);
}
