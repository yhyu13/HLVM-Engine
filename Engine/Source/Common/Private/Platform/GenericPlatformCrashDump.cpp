/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Platform/GenericPlatformCrashDump.h"

#include <chrono>
#include <cstdint>

#include <boost/stacktrace.hpp>
#include <boost/filesystem.hpp>

#if defined(PLATFORM_WINDOWS)
	#include <process.h>
	#define HLVM_CURRENT_PID static_cast<std::int64_t>(::_getpid())
#elif defined(PLATFORM_LINUXGNU)
	#include <unistd.h>
	#define HLVM_CURRENT_PID static_cast<std::int64_t>(::getpid())
#endif

FPath FGenericPlatformCrashDump::CrashDumpFilePath{ "./hlvm_crash.dump" };
FPath FGenericPlatformCrashDump::CrashStackFilePath{ "./hlvm_crash.stack" };

namespace
{
	std::int64_t UnixSecondsNow()
	{
		return std::chrono::duration_cast<std::chrono::seconds>(
			std::chrono::system_clock::now().time_since_epoch())
			.count();
	}

	/**
	 * P0-05: most recent previous-session dump file in Directory whose filename
	 * starts with Stem and ends with Extension. Returns an empty path when
	 * nothing matches (Directory empty/missing, or no candidate).
	 * Kept here (not in FPath) because it is crash-dump-specific: filename
	 * prefix + extension matching with newest-wins ordering.
	 *
	 * MUST NOT throw: this runs inside crash-reporting at startup. All test
	 * binaries share the same GExecutableDirectory, and under the parallel
	 * ctest harness another test's ReportDump can delete a dump file while we
	 * iterate — the throwing boost::filesystem overloads then raise
	 * filesystem_error (ENOENT) out of directory_entry::status(), which hits
	 * std::terminate. Use error_code overloads everywhere.
	 */
	FPath FindLatestSessionDump(const FPath& Directory, const FString& Stem, const TCHAR* Extension)
	{
		FPath Latest;
		std::time_t LatestTime = 0;
		boost::system::error_code Ec;
		if (Directory.empty() || !boost::filesystem::is_directory(Directory, Ec) || Ec)
		{
			return Latest;
		}
		const std::string StemUtf8 = Stem.ToCharCStr();
		const std::string ExtUtf8 = CHARSTR(Extension);
		for (boost::filesystem::directory_iterator It(Directory, Ec), End; !Ec && It != End; It.increment(Ec))
		{
			const boost::filesystem::path EntryPath = It->path();
			boost::system::error_code StatEc;
			if (!boost::filesystem::is_regular_file(EntryPath, StatEc) || StatEc)
			{
				continue;
			}
			const std::string FileName = EntryPath.filename().string();
			if (FileName.size() <= StemUtf8.size() + ExtUtf8.size())
			{
				continue;
			}
			if (FileName.compare(0, StemUtf8.size(), StemUtf8) != 0)
			{
				continue;
			}
			if (FileName.compare(FileName.size() - ExtUtf8.size(), ExtUtf8.size(), ExtUtf8) != 0)
			{
				continue;
			}
			const std::time_t Modified = boost::filesystem::last_write_time(EntryPath, StatEc);
			if (StatEc)
			{
				continue;
			}
			if (Modified >= LatestTime)
			{
				LatestTime = Modified;
				Latest = EntryPath;
			}
		}
		return Latest;
	}
} // namespace

void FGenericPlatformCrashDump::Init()
{
	static std::once_flag once;
	std::call_once(once, []() {
		// P0-05: per-session dump paths. The old fixed "./hlvm_crash.dump" made
		// every crashed session overwrite the previous one in the CWD; tagging
		// with executable + pid + timestamp keeps each session's dump distinct
		// under the executable directory.
		if (!GExecutableDirectory.empty() && !GExecutableName.empty())
		{
			const FString SessionStem = FString::Format(TXT("{}_{}_{}"),
				*GExecutableName, HLVM_CURRENT_PID, UnixSecondsNow());
			CrashDumpFilePath = GExecutableDirectory / CHARSTR((SessionStem + TXT(".dump")).c_str());
			CrashStackFilePath = GExecutableDirectory / CHARSTR((SessionStem + TXT(".stack")).c_str());
		}
		{
			sInstance->InternalInit();
			sInstance->ReportDump();
		}
	});
}

HLVM_NORETURN void FGenericPlatformCrashDump::Terminate(bool DumpStackStrace)
{
	if (std::get_terminate())
	{
		if (!DumpStackStrace)
		{
			CrashDumpFilePath.clear();
			CrashStackFilePath.clear();
		}
		std::terminate();
	}
	else
	{
		if (DumpStackStrace && !CrashDumpFilePath.empty())
		{
			boost::stacktrace::safe_dump_to(CrashDumpFilePath);
		}
		if (DumpStackStrace && !CrashStackFilePath.empty())
		{
			// open a file stream and dump to it
			std::ofstream file(CrashStackFilePath);
			file << (FGenericPlatformStackTrace::GetStackTraceStream()).view() << std::endl;
			file.close();
		}
		std::abort();
	}
}

void FGenericPlatformCrashDump::ReportDump(bool DeleteDumpAfterReport)
{
	// P0-05: with per-session dump names, the current session's exact path never
	// exists at startup. Fall back to the most recent previous-session dump of
	// this executable so the restart report (the whole point of safe_dump_to)
	// keeps working — DeleteDumpAfterReport then consumes it once.
	// All exists()/remove() calls use error_code overloads: this is a crash
	// reporting path running while sibling test binaries delete their own dumps
	// in the same shared directory — it must never throw (see P0-R2-1).
	boost::system::error_code ExistsEc;
	if (!boost::filesystem::exists(CrashDumpFilePath, ExistsEc) || ExistsEc)
	{
		if (const FPath PreviousDump = FindLatestSessionDump(GExecutableDirectory, GExecutableName, TXT(".dump"));
			!PreviousDump.empty())
		{
			CrashDumpFilePath = PreviousDump;
			CrashStackFilePath = FindLatestSessionDump(GExecutableDirectory, GExecutableName, TXT(".stack"));
		}
	}
	if (boost::filesystem::exists(CrashDumpFilePath, ExistsEc) && !ExistsEc)
	{
		{
			// https://www.boost.org/doc/libs/1_65_0/doc/html/stacktrace/getting_started.html
			// Quote: "Writing a signal handler requires high attention! Only a few system calls allowed in signal handlers,
			// so there's no cross platform way to print a stacktrace without a risk of deadlocking.
			// The only way to deal with the problem - dump raw stacktrace into file/socket and parse it on program restart."
			std::ifstream file(CrashDumpFilePath);
			auto		  st = boost::stacktrace::stacktrace::from_dump(file);
			auto		  human_readable = boost::stacktrace::to_string(st);
			std::cerr << "Previous crash dump: ";
			std::cerr << CrashDumpFilePath.ToCharCStr() << "\n";
			std::cerr << human_readable.c_str();
			// logging system may not be avaiable at report previous crash dump
			HLVM_LOG(LogCrashDump, warn, TXT("Previous crash dump: {}\n{}"),
				*CrashDumpFilePath, TO_TCHAR_CSTR(human_readable.c_str()));
			file.close();
		}
		if (DeleteDumpAfterReport)
		{
			boost::system::error_code RemoveEc;
			boost::filesystem::remove(CrashDumpFilePath, RemoveEc);
		}
	}

	if (boost::filesystem::exists(CrashStackFilePath, ExistsEc) && !ExistsEc)
	{
		{
			std::ifstream file(CrashStackFilePath);
			// read as string and log to cerr and hlvm log
			std::stringstream buffer;
			buffer << file.rdbuf();
			std::cerr << "Previous crash stack: ";
			std::cerr << CrashStackFilePath.ToCharCStr() << "\n";
			std::cerr << buffer.str();
			HLVM_LOG(LogCrashDump, warn, TXT("Previous crash stack: {}\n{}"),
				*CrashStackFilePath, TO_TCHAR_CSTR(buffer.str().c_str()));
		}
		if (DeleteDumpAfterReport)
		{
			boost::system::error_code RemoveEc;
			boost::filesystem::remove(CrashStackFilePath, RemoveEc);
		}
	}
}
