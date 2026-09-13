/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Test.h"

#include "Core/Log.h"
#include "Platform/GenericPlatformDebuggerUtil.h"

#include <fstream>
#include <iterator>

DECLARE_LOG_CATEGORY(LogTest)


/*
	<test method>
*/
static bool test_logger_test()
{
	HLVM_LOG(LogTest, trace, TXT("Hello World!"));

	// 1, Disable
	auto LogDevice = FLogRedirector::Get()->AllDevices().front();
	LogDevice->Disable();
	HLVM_LOG(LogTest, critical, TXT("This message should not be shown!"));

	// 2, Enable
	LogDevice->Enable();
	HLVM_LOG(LogTest, info, TXT("This message should be shown!"));
	HLVM_LOG(LogTest, info, TXT("This message is formatted: {0}"), TXT("Hi"));
	FString msg = FString::Format(TXT("This message is also formatted: {0}"), TXT("Hi2"));
	HLVM_LOG(LogTest, info, *msg);

	return true;
};
RECORD_TEST_FUNC(logger_test);

/*
	P0-14: startup rotation policy — X.log -> X_1.log -> X_2.log, X_2 deleted.
	Exercises FRotateLogs directly on probe files; no spdlog sink involved.
*/
RECORD(log_rotation_test, true)
{
	const FPath Dir = FPath::Combine(GExecutablePath, FPath(TXT("log_rotation_probe")));
	boost::filesystem::create_directories(Dir);
	const FPath LogFile = FPath::Combine(Dir, FPath(TXT("probe.log")));
	const FPath LogFile1 = FPath::Combine(Dir, FPath(TXT("probe_1.log")));
	const FPath LogFile2 = FPath::Combine(Dir, FPath(TXT("probe_2.log")));

	auto WriteFile = [](const FPath& P, const char* Content) {
		std::ofstream Ofs(P.ToCharCStr(), std::ios::trunc);
		Ofs << Content;
	};
	auto ReadFile = [](const FPath& P) {
		std::ifstream Ifs(P.ToCharCStr());
		return std::string((std::istreambuf_iterator<char>(Ifs)), std::istreambuf_iterator<char>());
	};

	WriteFile(LogFile, "current");
	WriteFile(LogFile1, "one");
	WriteFile(LogFile2, "two");

	FRotateLogs(LogFile, 2);

	HLVM_TEST_EXPECT_FALSE(FPath::Exists(LogFile));
	HLVM_TEST_EXPECT_TRUE(FPath::Exists(LogFile1));
	HLVM_TEST_EXPECT_TRUE(FPath::Exists(LogFile2));
	HLVM_TEST_EXPECT_EQ(ReadFile(LogFile1), std::string("current"));
	HLVM_TEST_EXPECT_EQ(ReadFile(LogFile2), std::string("one"));

	boost::filesystem::remove_all(Dir);
	HLVM_TEST_EXPECT_FALSE(FPath::Exists(Dir));
}
