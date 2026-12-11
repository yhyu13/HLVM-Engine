/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestPatchGate — L3 tests for the prompt-to-patch sandbox (T-016 / AI-MISS-4).
 *
 * Hermetic: every RECORD builds its own disposable git repository under the
 * system temp directory (never this checkout), applies a generated patch
 * through Scripts/ai_tools/patch_gate.py, and asserts the gate verdict.
 *
 *   - a valid patch passes and leaves the source repo untouched;
 *   - a patch that breaks compilation is rejected, classified `compile`, and
 *     rolled back so the working tree is clean;
 *   - a verification timeout is classified `timing` and rolled back.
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
						Current / "Scripts" / "ai_tools" / "patch_gate.py"))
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

	bool InitRepo(const std::string& Repo)
	{
		if (Git(Repo, "init -q") != 0)
		{
			return false;
		}
		// git 2.25 (this machine) has no `init -b`, so set the branch explicitly.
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

	std::string GateCommand(const std::string& ScriptPath, const FTempRepo& Temp,
		const std::string& PatchPath, const std::string& Verify, const std::string& ResultPath,
		const std::string& ExtraArguments = std::string())
	{
		return "python3 " + ShellQuote(ScriptPath)
			+ " --repo " + ShellQuote(Temp.Repo)
			+ " --patch " + ShellQuote(PatchPath)
			+ " --verify " + ShellQuote(Verify)
			+ " --json-out " + ShellQuote(ResultPath)
			+ (ExtraArguments.empty() ? std::string() : (" " + ExtraArguments));
	}

	const char* kGoodPatch =
		"diff --git a/good_module.py b/good_module.py\n"
		"new file mode 100644\n"
		"--- /dev/null\n"
		"+++ b/good_module.py\n"
		"@@ -0,0 +1,2 @@\n"
		"+def add(a, b):\n"
		"+    return a + b\n";

	const char* kBadCompilePatch =
		"diff --git a/bad_module.py b/bad_module.py\n"
		"new file mode 100644\n"
		"--- /dev/null\n"
		"+++ b/bad_module.py\n"
		"@@ -0,0 +1,2 @@\n"
		"+def add(a, b)\n"
		"+    return a + b\n";
} // namespace

RECORD(test_patch_gate_accepts_good_patch, true)
{
	bool	 bInitOk = false;
	FTempRepo Temp = MakeRepo("hlvm_patch_gate_good", bInitOk);
	HLVM_TEST_EXPECT_TRUE(bInitOk);
	if (!bInitOk)
	{
		RemoveRepo(Temp);
		return;
	}

	const std::string RepoRoot = FindRepoRoot();
	const std::string ScriptPath = Join(RepoRoot, "Scripts/ai_tools/patch_gate.py");
	HLVM_TEST_EXPECT_TRUE(boost::filesystem::is_regular_file(ScriptPath));

	const std::string PatchPath = Join(Temp.Root, "good.patch");
	const std::string ResultPath = Join(Temp.Root, "good.json");
	HLVM_TEST_EXPECT_TRUE(WriteWholeFile(PatchPath, kGoodPatch));

	const std::string HeadBefore = GitCapture(Temp.Repo, "rev-parse HEAD", Temp.Capture);
	const std::string Verify =
		"python3 -c \"import good_module; raise SystemExit(0 if good_module.add(2,3)==5 else 1)\"";
	const int ExitCode = RunCommand(GateCommand(ScriptPath, Temp, PatchPath, Verify, ResultPath));
	HLVM_TEST_EXPECT_EQ(ExitCode, 0);

	rapidjson::Document Result;
	if (!ParseJsonFile(ResultPath, Result))
	{
		HLVM_TEST_EXPECT_TRUE(false);
		RemoveRepo(Temp);
		return;
	}

	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "passed"));
	HLVM_TEST_EXPECT_EQ(StringField(Result, "failure_class"), std::string("none"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "applied"));
	HLVM_TEST_EXPECT_FALSE(BoolField(Result, "rolled_back"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "source_unchanged"));

	// Hermetic: the source repo is untouched and still clean.
	const std::string HeadAfter = GitCapture(Temp.Repo, "rev-parse HEAD", Temp.Capture);
	HLVM_TEST_EXPECT_EQ(HeadAfter, HeadBefore);
	HLVM_TEST_EXPECT_EQ(GitCapture(Temp.Repo, "status --porcelain", Temp.Capture), std::string());
	HLVM_TEST_EXPECT_FALSE(boost::filesystem::exists(Join(Temp.Repo, "good_module.py")));
	HLVM_TEST_EXPECT_EQ(ReadWholeFile(Join(Temp.Repo, "data.txt")), std::string("base\n"));
	HLVM_TEST_EXPECT_TRUE(Temp.Repo.find(RepoRoot) == std::string::npos);

	HLVM_LOG(LogTest, info, TXT("patch-gate good: passed=true class=none source_unchanged=true"));
	RemoveRepo(Temp);
}

RECORD(test_patch_gate_rejects_bad_compile_and_rolls_back, true)
{
	bool	 bInitOk = false;
	FTempRepo Temp = MakeRepo("hlvm_patch_gate_bad", bInitOk);
	HLVM_TEST_EXPECT_TRUE(bInitOk);
	if (!bInitOk)
	{
		RemoveRepo(Temp);
		return;
	}

	const std::string RepoRoot = FindRepoRoot();
	const std::string ScriptPath = Join(RepoRoot, "Scripts/ai_tools/patch_gate.py");
	const std::string PatchPath = Join(Temp.Root, "bad.patch");
	const std::string ResultPath = Join(Temp.Root, "bad.json");
	HLVM_TEST_EXPECT_TRUE(WriteWholeFile(PatchPath, kBadCompilePatch));

	const std::string HeadBefore = GitCapture(Temp.Repo, "rev-parse HEAD", Temp.Capture);
	const int ExitCode = RunCommand(GateCommand(ScriptPath, Temp, PatchPath,
		"python3 -m py_compile bad_module.py", ResultPath));
	HLVM_TEST_EXPECT_NE(ExitCode, 0);

	rapidjson::Document Result;
	if (!ParseJsonFile(ResultPath, Result))
	{
		HLVM_TEST_EXPECT_TRUE(false);
		RemoveRepo(Temp);
		return;
	}

	HLVM_TEST_EXPECT_FALSE(BoolField(Result, "passed"));
	HLVM_TEST_EXPECT_EQ(StringField(Result, "failure_class"), std::string("compile"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "applied"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "rolled_back"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "source_unchanged"));

	HLVM_TEST_EXPECT_TRUE(Result.HasMember("rollback") && Result["rollback"].IsObject());
	if (Result.HasMember("rollback") && Result["rollback"].IsObject())
	{
		HLVM_TEST_EXPECT_TRUE(BoolField(Result["rollback"], "invoked"));
		HLVM_TEST_EXPECT_TRUE(BoolField(Result["rollback"], "clean_after"));
	}

	// Rollback happened inside the disposable clone; the source stayed clean.
	const std::string HeadAfter = GitCapture(Temp.Repo, "rev-parse HEAD", Temp.Capture);
	HLVM_TEST_EXPECT_EQ(HeadAfter, HeadBefore);
	HLVM_TEST_EXPECT_EQ(GitCapture(Temp.Repo, "status --porcelain", Temp.Capture), std::string());
	HLVM_TEST_EXPECT_FALSE(boost::filesystem::exists(Join(Temp.Repo, "bad_module.py")));

	HLVM_LOG(LogTest, info, TXT("patch-gate bad: passed=false class=compile rolled_back=true clean=true"));
	RemoveRepo(Temp);
}

RECORD(test_patch_gate_classifies_timing, true)
{
	bool	 bInitOk = false;
	FTempRepo Temp = MakeRepo("hlvm_patch_gate_timing", bInitOk);
	HLVM_TEST_EXPECT_TRUE(bInitOk);
	if (!bInitOk)
	{
		RemoveRepo(Temp);
		return;
	}

	const std::string RepoRoot = FindRepoRoot();
	const std::string ScriptPath = Join(RepoRoot, "Scripts/ai_tools/patch_gate.py");
	const std::string PatchPath = Join(Temp.Root, "good.patch");
	const std::string ResultPath = Join(Temp.Root, "timing.json");
	HLVM_TEST_EXPECT_TRUE(WriteWholeFile(PatchPath, kGoodPatch));

	const int ExitCode = RunCommand(GateCommand(ScriptPath, Temp, PatchPath, "sleep 5", ResultPath,
		"--timeout 0.5"));
	HLVM_TEST_EXPECT_NE(ExitCode, 0);

	rapidjson::Document Result;
	if (!ParseJsonFile(ResultPath, Result))
	{
		HLVM_TEST_EXPECT_TRUE(false);
		RemoveRepo(Temp);
		return;
	}

	HLVM_TEST_EXPECT_FALSE(BoolField(Result, "passed"));
	HLVM_TEST_EXPECT_EQ(StringField(Result, "failure_class"), std::string("timing"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "timed_out"));
	HLVM_TEST_EXPECT_TRUE(BoolField(Result, "rolled_back"));

	HLVM_LOG(LogTest, info, TXT("patch-gate timing: passed=false class=timing rolled_back=true"));
	RemoveRepo(Temp);
}
