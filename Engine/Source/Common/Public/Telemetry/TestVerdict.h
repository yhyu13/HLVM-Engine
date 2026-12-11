/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * Machine-readable test verdict (spec FR-008).
 *
 * The RECORD harness (Test/Test.h) records one FTestResultRecord per RECORD
 * invocation and calls FTestVerdictWriter::Emit once per process. Two files are
 * written next to the executable (or under $HLVM_VERDICT_DIR):
 *
 *   <suite>.verdict.json  — schema `hlvm.test-verdict/1`
 *   <suite>.junit.xml     — JUnit-compatible summary
 *
 * The JSON `status` and `exit_code` fields are derived from the same failure
 * counter that controls the process exit code, so an orchestrator can trust
 * them to agree. `repro_capsule` is the path a future capsule writer should
 * populate (S4); `repro_capsule_present` records whether it exists today.
 *
 * Verdict files are runtime artifacts, not repository content; they live in the
 * git-ignored build output directory.
 *
 * This header is an interface (Public/); the implementation lives in
 * Private/Telemetry/TestVerdict.cpp.
 */

#pragma once

#include "Core/String.h"
#include "Core/Container/ContainerDefinition.h"

namespace hlvm
{
	/**
	 * Result of one RECORD invocation (all repeats folded together).
	 */
	struct FTestResultRecord
	{
		/** RECORD name as registered in the harness. */
		FString RecordName;
		/** `passed` or `failed`. */
		FString Status;
		/** `none`, `assertion`, or `return`. */
		FString FailureClass;
		/** Seed baked into the RECORD context (TestContext::randomSeed). */
		TUINT32 Seed = 0;
		/** Total HLVM_TEST_EXPECT checks across all repeats. */
		TUINT32 Assertions = 0;
		/** Total failed HLVM_TEST_EXPECT checks across all repeats. */
		TUINT32 Failures = 0;
		/** Accumulated wall-clock time across all repeats, in seconds. */
		double DurationSeconds = 0.0;
		/** First failure detail, redacted before it is written. */
		FString Detail;
	};

	/**
	 * One process-level verdict.
	 */
	struct FSuiteVerdict
	{
		/** Executable name; also the verdict file stem. */
		FString SuiteName;
		/** `passed` or `failed`; mirrors bPassed. */
		FString Status;
		bool	bPassed = false;
		/** 0 when passed, 1 when failed; matches the process exit code. */
		TINT32 ExitCode = 0;
		/** Seed of the first recorded test; per-test seeds are authoritative. */
		TUINT64 RootSeed = 0;
		/** Path a repro capsule would occupy for this run. */
		FString ReproCapsulePath;
		bool	bReproCapsulePresent = false;
		/** Derived build id; filled by Emit when empty. */
		FString BuildId;
		/** Derived correlation id; filled by Emit when empty. */
		FString CorrelationId;
		TVector<FTestResultRecord> Tests;
	};

	/**
	 * Writes JSON and JUnit verdicts. Stateless; safe to call from one thread.
	 */
	class FTestVerdictWriter final
	{
	public:
		/**
		 * Fill derived fields, create the output directory, and write both
		 * verdict files. Returns true only when both files were written.
		 */
		static bool Emit(const FSuiteVerdict& Verdict);

		/** $HLVM_VERDICT_DIR when set, otherwise the executable directory. */
		static FString ResolveOutputDirectory();

		/** `<major>.<minor>.<patch>-<config>` from compile-time definitions. */
		static FString BuildId();

		/**
		 * Classify a failure from the harness signals: an assertion detail wins
		 * over a bare non-zero/false return.
		 */
		static FString ClassifyFailure(bool bReturnFailure, const FString& Detail);

		/** Write `<OutputDir>/<SuiteName>.verdict.json`; returns its path. */
		static bool WriteJson(const FSuiteVerdict& Verdict, const FString& OutputDir, FString& OutPath);

		/** Write `<OutputDir>/<SuiteName>.junit.xml`; returns its path. */
		static bool WriteJUnit(const FSuiteVerdict& Verdict, const FString& OutputDir, FString& OutPath);
	};
} // namespace hlvm
