/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * FAnomalyDetector / FAnomalyReportWriter — threshold anomaly detection that
 * writes an auto bug report plus a replayable repro capsule (spec FR-013,
 * task T-020, catalog AJ-23).
 *
 * The detector is a small, deterministic threshold state machine: a rule names
 * a metric, a comparator, a threshold, and how many consecutive breaching
 * samples are required before a breach fires. Observe() returns the first rule
 * that fires for one sample and returns an inactive breach otherwise.
 *
 * When a breach fires, FAnomalyMonitor::ObserveAndReport() composes the S4
 * repro capsule (scene + inputs + seeds + build id) and the S2 timeline tail
 * into one report:
 *
 *   - <CapsulePath>       JSON repro capsule, saved by FReproCapsuleIO
 *   - <ReportPath>        JSON bug report (`hlvm.anomaly-report/1`)
 *
 * The report embeds the breach, the build id, the correlation id, the last N
 * timeline events ("what just happened"), and the redacted capsule path. The
 * capsule is written before the report, so a written report always has a
 * capsule that can be loaded and replayed.
 *
 * The header is device-free; the implementation lives in
 * Private/Observe/AnomalyReport.cpp.
 */

#pragma once

#include "Core/Container/ContainerDefinition.h"
#include "Core/String.h"
#include "Definition/KeywordDefinition.h"
#include "Definition/TypeDefinition.h"
#include "Observe/TimelineQuery.h"
#include "Replay/ReproCapsule.h"

namespace hlvm
{
	/** How a sample value is compared with a rule threshold. */
	enum class EAnomalyComparator : TUINT8
	{
		GreaterThan,
		GreaterOrEqual,
		LessThan,
		LessOrEqual,
	};

	/**
	 * One threshold rule. ConsecutiveSamples is clamped to at least 1; it lets a
	 * caller ignore a single noisy spike and fire on a sustained breach.
	 */
	struct FAnomalyRule
	{
		FString				Metric;
		EAnomalyComparator	Comparator = EAnomalyComparator::GreaterThan;
		TFLOAT				Threshold = 0.0F;
		TUINT32				ConsecutiveSamples = 1u;
		FString				Severity = FString(TXT("warning"));
		FString				Description;
	};

	/** One observed metric sample. */
	struct FAnomalySample
	{
		FString Metric;
		TUINT64 Tick = 0;
		TFLOAT	Value = 0.0F;
	};

	/** The breach the detector reports for one sample. */
	struct FAnomalyBreach
	{
		bool	bBreached = false;
		FString Metric;
		FString Severity;
		FString Comparator;
		TFLOAT	Threshold = 0.0F;
		TFLOAT	Observed = 0.0F;
		TUINT64 Tick = 0;
		TUINT32 ConsecutiveSamples = 0;
		FString Description;
	};

	/**
	 * The JSON bug report written on a breach. CapsulePath is redacted before
	 * serialization so the report never carries a machine-specific path.
	 */
	struct FAnomalyBugReport
	{
		static constexpr const char* SchemaId = "hlvm.anomaly-report/1";

		FString BuildId;
		FString CorrelationId;
		FString TestName;
		FString CapsuleTestName;
		FString CapsuleVerdict;
		FString CapsulePath;

		FAnomalyBreach Breach;

		TUINT64				  RecentEventCount = 0;
		TVector<FTimelineEvent> RecentEvents;
		TVector<FString>		  Notes;
	};

	/**
	 * Inputs shared by the writer and the monitor: where the recent-events tail
	 * comes from and the identity stamped on the report.
	 */
	struct FAnomalyReportOptions
	{
		const FTimeline* RecentTimeline = nullptr;
		TUINT64			 RecentEventLimit = 32;
		FString			 CorrelationId;
		FString			 TestName;
	};

	/** Outcome of ObserveAndReport. */
	struct FAnomalyObserveResult
	{
		FAnomalyBreach Breach;
		bool		   bReportWritten = false;
		FString		   ReportPath;
		FString		   CapsulePath;
	};

	/**
	 * Threshold state machine over named metrics.
	 */
	class FAnomalyDetector final
	{
	public:
		/** Append a rule and return its index. */
		TUINT32 AddRule(const FAnomalyRule& Rule);

		void Clear();

		HLVM_NODISCARD TUINT64 NumRules() const;

		/**
		 * Feed one sample. Returns the first rule (in insertion order) whose
		 * consecutive-break condition fires, or an inactive breach.
		 */
		HLVM_NODISCARD FAnomalyBreach Observe(const FAnomalySample& Sample);

		/** Feed samples in order and return every breach that fired. */
		HLVM_NODISCARD TVector<FAnomalyBreach> ObserveBatch(
			const TVector<FAnomalySample>& Samples);

	private:
		struct FRuleState
		{
			FAnomalyRule Rule;
			TUINT32		 ConsecutiveMatches = 0;
		};

		TVector<FRuleState> mRules;
	};

	/**
	 * Serializes a bug report and its repro capsule to disk.
	 */
	class FAnomalyReportWriter final
	{
	public:
		static constexpr TUINT64 kDefaultRecentEventLimit = 32;

		/**
		 * Save the capsule first, then write the report. Fills BuildId when
		 * empty, copies the capsule identity, and fills RecentEvents from
		 * Options.RecentTimeline when that pointer is non-null. Returns true
		 * only when both files were written.
		 */
		static bool Write(FAnomalyBugReport& Report, const FReproCapsule& Capsule,
			const FAnomalyReportOptions& Options,
			const FString& ReportPath, const FString& CapsulePath);

		/** Serialize the report to deterministic, pretty-printed JSON. */
		static bool SerializeReport(const FAnomalyBugReport& Report, FString& OutJson);
	};

	/**
	 * Convergence point for "detect, then persist": observes one sample and, on
	 * a breach, writes the capsule and the bug report in one call.
	 */
	class FAnomalyMonitor final
	{
	public:
		static FAnomalyObserveResult ObserveAndReport(FAnomalyDetector& Detector,
			const FAnomalySample& Sample, const FReproCapsule& Capsule,
			const FAnomalyReportOptions& Options,
			const FString& ReportPath, const FString& CapsulePath);
	};
} // namespace hlvm
