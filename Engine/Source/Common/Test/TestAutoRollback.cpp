/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestAutoRollback — L3 tests for the auto-rollback hook (T-017 / AJ-94).
 *
 * Hermetic: each RECORD creates a disposable git repository under the system
 * temp directory. It proves two things:
 *   - the standalone hook restores a dirty tree to its base commit and removes
 *     untracked files;
 *   - the patch gate invokes the hook when verification fails, so the clone
 *     returns to the base and the source repository is untouched.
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

	std::string ShellQuote(const std::string& Value)
	{
		std::string Quoted = "'";
		for (const char Character : Value)
		{
			if (Character == '\'')
			{
				Quoted += "'\\''";
			}
			else
			{
				Quoted += Character;
			}
		}
		Quoted += "'";
		return Quoted;
	}

	std::string ReadWholeFile(const std::string& Path)
	{
		std::ifstream Input(Path.c_str(), std::ios::in | std::ios::binary);
		if (!Input.is_open())
		{
			return std::string();
		}
		return std::string(std::istreambuf_iterator<char>(Input), std::istreambuf_iterator<char>());
	}

	bool WriteWholeFile(const std::string& Path, const std::string& Content)
	{
		std::ofstream Output(Path.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
		if (!Output.is_open())
		{
			return false;
		}
		Output.write(Content.data(), static_cast<std::streamsize>(Content.size()));
		return Output.good();
	}

	std::string Join(const std::string& Directory, const std::string& Name)
	{
		return (boost::filesystem::path(Directory) / boost::filesystem::path(Name)).string();
	}

	std::string MakeTempDir(const std::string& Prefix)
	{
		boost::system::error_code		  Ec;
		const boost::filesystem::path Temp = boost::filesystem::temp_directory_path(Ec)
			/ boost::filesystem::unique_path(Prefix + "-%%%%-%%%%");
		boost::filesystem::create_directories(Temp, Ec);
		return Temp.string();
	}

	std::string FindRepoRoot()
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
				if (boost::filesystem::is_regular_file(
						Current / "Scripts" / "ai_tools" / "auto_rollback.py"))
				{
					return Current.string();
				}
				const boost::filesystem::path Parent = Current.parent_path();
				if (Parent == Current)
				{
					break;
				}
				Current = Parent;
			}
		}
		return std::string(GProjectRoot.ToCharCStr());
	}

	int Git(const std::string& Repo, const std::string& Arguments)
	{
		return RunCommand("git -C " + ShellQuote(Repo) + " " + Arguments);
	}

	std::string GitCapture(const std::string& Repo, const std::string& Arguments,
		const std::string& CaptureFile)
	{
		const std::string Command = "git -C " + ShellQuote(Repo) + " " + Arguments
			+ " > " + ShellQuote(CaptureFile) + " 2>&1";
		(void)std::system(Command.c_str());
		return ReadWholeFile(CaptureFile);
	}

	std::string Trim(const std::string& Value)
	{
		const std::string Whitespace = " \t\r\n";
		const size_t	  First = Value.find_first_not_of(Whitespace);
		if (First == std::string::npos)
		{
			return std::string();
		}
		const size_t Last = Value.find_last_not_of(Whitespace);
		return Value.substr(First, Last - First + 1);
	}

	bool InitRepo(const std::string& Repo)
	{
		if (Git(Repo, "init -q") != 0)
		{
			return false;
		}
		(void)Git(Repo, "symbolic-ref HEAD refs/heads/testbase");
		(void)Git(Repo, "config user.email test@example.com");
		(void)Git(Repo, "config user.name Tester");
		if (!WriteWholeFile(Join(Repo, "data.txt"), "base\n"))
		{
			return false;
		}
		if (Git(Repo, "add -A") != 0)
		{
			return false;
		}
		return Git(Repo, "commit -q -m base") == 0;
	}

	bool ParseJsonFile(const std::string& Path, rapidjson::Document& Document)
	{
		const std::string Content = ReadWholeFile(Path);
		if (Content.empty())
		{
			return false;
		}
		Document.Parse(Content.c_str());
		return !Document.HasParseError() && Document.IsObject();
	}

	bool BoolField(const rapidjson::Value& Document, const char* Name)
	{
		return Document.HasMember(Name) && Document[Name].IsBool() && Document[Name].GetBool();
	}

	std::string StringField(const rapidjson::Value& Document, const char* Name)
	{
		if (!Document.HasMember(Name) || !Document[Name].IsString())
		{
			return std::string();
		}
		return std::string(Document[Name].GetString());
	}

	struct FTempRepo
	{
		std::string Root;
		std::string Repo;
		std::string Capture;
	};

	FTempRepo MakeRepo(const std::string& Prefix, bool& bOutOk)
	{
		FTempRepo Temp;
		Temp.Root = MakeTempDir(Prefix);
		Temp.Repo = Join(Temp.Root, "repo");
		boost::system::error_code Ec;
		boost::filesystem::create_directories(Temp.Repo, Ec);
		Temp.Capture = Join(Temp.Root, "capture.txt");
		bOutOk = InitRepo(Temp.Repo);
		return Temp;
	}

	void RemoveRepo(const FTempRepo& Temp)
	{
		boost::system::error_code Ec;
		boost::filesystem::remove_all(Temp.Root, Ec);
	}
} // namespace

RECORD(test_auto_rollback_restores_dirty_tree, true)
{
	bool	 bInitOk = false;
	FTempRepo Temp = MakeRepo("hlvm_auto_rollback", bInitOk);
	HLVM_TEST_EXPECT_TRUE(bInitOk);
	if (!bInitOk)
	{
		RemoveRepo(Temp);
		return;
	}

	const std::string RepoRoot = FindRepoRoot();
	const std::string ScriptPath = Join(RepoRoot, "Scripts/ai_tools/auto_rollback.py");
	HLVM_TEST_EXPECT_TRUE(boost::filesystem::is_regular_file(ScriptPath));

	const std::string HeadBefore = Trim(GitCapture(Temp.Repo, "rev-parse HEAD", Temp.Capture));

	// Dirty the tree: modify a tracked file and add an untracked one.
	HLVM_TEST_EXPECT_TRUE(WriteWholeFile(Join(Temp.Repo, "data.txt"), "mutated\n"));
	HLVM_TEST_EXPECT_TRUE(WriteWholeFile(Join(Temp.Repo, "scratch.txt"), "scratch\n"));
	HLVM_TEST_EXPECT_NE(GitCapture(Temp.Repo, "status --porcelain", Temp.Capture), std::string());

	const std::string ResultPath = Join(Temp.Root, "rollback.json");
	const std::string Command = "python3 " + ShellQuote(ScriptPath)
		+ " --repo " + ShellQuote(Temp.Repo)
		+ " --base HEAD --json-out " + ShellQuote(ResultPath);
	HLVM_TEST_EXPECT_EQ(RunCommand(Command), 0);

	rapidjson::Document Result;
	if (!ParseJsonFile(ResultPath, Result))
	{
		HLVM_TEST_EXPECT_TRUE(false);
		RemoveRepo(Temp);
		return;
	}

	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "invoked"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "dirty_before"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "clean_after"));
	HLVM_TEST_EXPECT_EQ(StringField(Result, "head_after"), HeadBefore);

	// Base unchanged: tracked content restored, untracked file removed.
	HLVM_TEST_EXPECT_EQ(ReadWholeFile(Join(Temp.Repo, "data.txt")), std::string("base\n"));
	HLVM_TEST_EXPECT_FALSE(boost::filesystem::exists(Join(Temp.Repo, "scratch.txt")));
	HLVM_TEST_EXPECT_EQ(GitCapture(Temp.Repo, "status --porcelain", Temp.Capture), std::string());

	HLVM_LOG(LogTest, info, TXT("auto-rollback: dirty_before=true clean_after=true head=restored"));
	RemoveRepo(Temp);
}

RECORD(test_patch_gate_invokes_auto_rollback_on_failure, true)
{
	bool	 bInitOk = false;
	FTempRepo Temp = MakeRepo("hlvm_auto_rollback_gate", bInitOk);
	HLVM_TEST_EXPECT_TRUE(bInitOk);
	if (!bInitOk)
	{
		RemoveRepo(Temp);
		return;
	}

	const std::string RepoRoot = FindRepoRoot();
	const std::string ScriptPath = Join(RepoRoot, "Scripts/ai_tools/patch_gate.py");
	const std::string PatchPath = Join(Temp.Root, "probe.patch");
	const std::string ResultPath = Join(Temp.Root, "gate.json");
	const char*		  Patch =
		"diff --git a/probe.py b/probe.py\n"
		"new file mode 100644\n"
		"--- /dev/null\n"
		"+++ b/probe.py\n"
		"@@ -0,0 +1 @@\n"
		"+VALUE = 1\n";
	HLVM_TEST_EXPECT_TRUE(WriteWholeFile(PatchPath, Patch));

	const std::string HeadBefore = Trim(GitCapture(Temp.Repo, "rev-parse HEAD", Temp.Capture));

	const std::string Command = "python3 " + ShellQuote(ScriptPath)
		+ " --repo " + ShellQuote(Temp.Repo)
		+ " --patch " + ShellQuote(PatchPath)
		+ " --verify " + ShellQuote("python3 -c \"raise SystemExit(3)\"")
		+ " --json-out " + ShellQuote(ResultPath);
	HLVM_TEST_EXPECT_NE(RunCommand(Command), 0);

	rapidjson::Document Result;
	if (!ParseJsonFile(ResultPath, Result))
	{
		HLVM_TEST_EXPECT_TRUE(false);
		RemoveRepo(Temp);
		return;
	}

	HLVM_TEST_EXPECT_FALSE(BoolField(Result, "passed"));
	HLVM_TEST_EXPECT_EQ(StringField(Result, "failure_class"), std::string("logic"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "rolled_back"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "source_unchanged"));

	HLVM_TEST_EXPECT_TRUE(Result.HasMember("rollback") && Result["rollback"].IsObject());
	if (Result.HasMember("rollback") && Result["rollback"].IsObject())
	{
		HLVM_TEST_EXPECT_TRUE(BoolField(Result["rollback"], "invoked"));
		HLVM_TEST_EXPECT_TRUE(BoolField(Result["rollback"], "clean_after"));
	}

	// AJ-94 effect: the clone returned to base and the source is untouched.
	const std::string HeadAfter = Trim(GitCapture(Temp.Repo, "rev-parse HEAD", Temp.Capture));
	HLVM_TEST_EXPECT_EQ(HeadAfter, HeadBefore);
	HLVM_TEST_EXPECT_EQ(GitCapture(Temp.Repo, "status --porcelain", Temp.Capture), std::string());
	HLVM_TEST_EXPECT_FALSE(boost::filesystem::exists(Join(Temp.Repo, "probe.py")));

	HLVM_LOG(LogTest, info, TXT("auto-rollback via gate: failed verification -> clean_after=true"));
	RemoveRepo(Temp);
}
