/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Common.h"
#include "Core/Log.h"

#include <cstdlib>

#if HLVM_SPDLOG_USE_ASYNC
// Initialize the thread pool for asynchronous logging
// Had to use global variable to avoid thread pool being released before program finishing
HLVM_STATIC_VAR std::shared_ptr<spdlog::details::thread_pool>* SpglogThreadPool = new std::shared_ptr<spdlog::details::thread_pool>(new spdlog::details::thread_pool(
	8192, 1, [] {}, [] {}));
#endif

FSpdlogConsoleDevice::FSpdlogConsoleDevice()
{
	constexpr auto pattern = "%^[%Y-%m-%d %H:%M:%S.%e] %l: %v%$";
	// Create the console sink
	auto						  stdout_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
	std::vector<spdlog::sink_ptr> sinks{ stdout_sink };
#if HLVM_SPDLOG_USE_ASYNC
	// Create the asynchronous logger
	AsyncLogger = std::make_shared<spdlog::async_logger>("CONSOLE", sinks.begin(), sinks.end(), *SpglogThreadPool, spdlog::async_overflow_policy::block);
#else
	// Create the synchronous logger
	AsyncLogger = std::make_shared<spdlog::logger>("CONSOLE", sinks.begin(), sinks.end());
#endif
	// Set the log level
	AsyncLogger->set_level(spdlog::level::trace);
	AsyncLogger->set_pattern(pattern);
	// Register the logger
	spdlog::register_logger(AsyncLogger);

	// Create the error sink
	ImmediateLogger = std::make_shared<spdlog::logger>("CONSOLE_ERR", sinks.begin(), sinks.end());
	// Set the log level
	ImmediateLogger->set_level(spdlog::level::warn);
	AsyncLogger->set_pattern(pattern);
	// Register the logger
	spdlog::register_logger(ImmediateLogger);
}

FSpdlogConsoleDevice::~FSpdlogConsoleDevice()
{
	// Drop the logger
	spdlog::drop("CONSOLE");
	spdlog::drop("CONSOLE_ERR");
	// Set the logger to null
	AsyncLogger = nullptr;
	ImmediateLogger = nullptr;
}

// Log the message
HLVM_INLINE_FUNC void FSpdlogConsoleDevice::Sink(const FLogContext& Context, const FString& Message) const
{
	// Get the loggers
	const auto& Logger = (S_C(int, Context.LogLevel) >= S_C(int, spdlog::level::warn)) ? ImmediateLogger : AsyncLogger;
	// Log the message
	Logger->log(Context.LogLevel, TO_CHAR_CSTR(Message.c_str()));
}

void FRotateLogs(const FPath& LogPath, TINT32 KeepN)
{
	if (KeepN < 1)
	{
		return;
	}
	// error_code overloads everywhere: the parallel ctest harness can run two
	// instances of the SAME binary concurrently (-R regex overlap, e.g.
	// -R TestNVRHI also matches TestNVRHIVulkanWindow), and both rotate the
	// same {exe}.log files — a throwing remove/rename here aborts the process
	// before the first test runs.
	boost::system::error_code Ec;
	const boost::filesystem::path Parent = LogPath.parent_path();
	const FString					Stem = TCHARSTR(LogPath.stem().string().c_str());
	const FString					Ext = TCHARSTR(LogPath.extension().string().c_str());
	auto							BackupPath = [&](TINT32 Index) {
		   return FPath::Combine(FPath(Parent), FString::Format(TXT("{}_{}{}"), *Stem, Index, *Ext));
	};
	// Oldest backup is discarded
	boost::filesystem::remove(BackupPath(KeepN), Ec);
	Ec.clear();
	// Shift backups up: _i -> _i+1
	for (TINT32 i = KeepN - 1; i >= 1; --i)
	{
		boost::filesystem::rename(BackupPath(i), BackupPath(i + 1), Ec);
		Ec.clear();
	}
	// The current log becomes _1
	boost::filesystem::rename(LogPath, BackupPath(1), Ec);
}

FSpdlogFileDevice::FSpdlogFileDevice()
{
	constexpr auto pattern = "%^[%Y-%m-%d %H:%M:%S.%e] %l: %v%$";

	// Build log file path: {GExecutableDirectory}/{GExecutableName}.log
	const FPath LogFilePath = FPath::Combine(GExecutableDirectory, FString::Format(TXT("{}.log"), *GExecutableName));

	// Rotate existing logs on startup: keep up to 3 files (current + 2 backups), no per-file size limit
	// P0-109: rotation depth override — evidence half-life matters when a
	// failing run must be diagnosed after later runs rotated its log away
	// (round-4 flake: the only copy of the failing run's detail was rotated
	// out within minutes). Unit = BACKUPS, matching FRotateLogs semantics;
	// default stays 2 (= 3 runs kept).
	TINT32 KeepBackups = 2;
	if (const char* KeepEnv = std::getenv("HLVM_TEST_LOG_KEEP"))
	{
		const int Parsed = std::atoi(KeepEnv);
		if (Parsed >= 0 && Parsed <= 64)
		{
			KeepBackups = static_cast<TINT32>(Parsed);
		}
	}
	FRotateLogs(LogFilePath, KeepBackups);

	// Create the file sink (truncate to start a fresh log each run)
	auto					  file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(LogFilePath.ToCharCStr(), true);
	std::vector<spdlog::sink_ptr> sinks{ file_sink };
#if HLVM_SPDLOG_USE_ASYNC
	// Create the asynchronous logger
	AsyncLogger = std::make_shared<spdlog::async_logger>("FILE", sinks.begin(), sinks.end(), *SpglogThreadPool, spdlog::async_overflow_policy::block);
#else
	// Create the synchronous logger
	AsyncLogger = std::make_shared<spdlog::logger>("FILE", sinks.begin(), sinks.end());
#endif
	// Set the log level
	AsyncLogger->set_level(spdlog::level::trace);
	AsyncLogger->set_pattern(pattern);
	// Register the logger
	spdlog::register_logger(AsyncLogger);

	// Create the error logger
	ImmediateLogger = std::make_shared<spdlog::logger>("FILE_ERR", sinks.begin(), sinks.end());
	// Set the log level
	ImmediateLogger->set_level(spdlog::level::warn);
	ImmediateLogger->set_pattern(pattern);
	// Register the logger
	spdlog::register_logger(ImmediateLogger);
}

FSpdlogFileDevice::~FSpdlogFileDevice()
{
	// Drop the logger
	spdlog::drop("FILE");
	spdlog::drop("FILE_ERR");
	// Set the logger to null
	AsyncLogger = nullptr;
	ImmediateLogger = nullptr;
}

// Log the message
HLVM_INLINE_FUNC void FSpdlogFileDevice::Sink(const FLogContext& Context, const FString& Message) const
{
	// Get the loggers
	const auto& Logger = (S_C(int, Context.LogLevel) >= S_C(int, spdlog::level::warn)) ? ImmediateLogger : AsyncLogger;
	// Log the message
	Logger->log(Context.LogLevel, TO_CHAR_CSTR(Message.c_str()));
}
