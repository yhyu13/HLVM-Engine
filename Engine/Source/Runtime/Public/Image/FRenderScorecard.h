#pragma once

#include "Image/FPassImage.h"

namespace hlvm
{
namespace RenderEvidence
{
	struct FScorecardThresholds
	{
		float MinSSIM = 0.98f;
		float MinPSNRDb = 30.0f;
		float MinPerceptual = 0.98f;
	};

	struct FScorecardMetrics
	{
		float SSIM = 0.0f;
		float PSNRDb = 0.0f;
		/** 1 - RMS normalized RGB error; 1 means identical. */
		float Perceptual = 0.0f;
		bool bValid = false;
	};

	struct FScorecardVerdict
	{
		bool bPass = false;
		const char* Reason = "";
		FScorecardMetrics Metrics;
		FScorecardThresholds Thresholds;
	};

	/**
	 * Render quality scorecard (spec FR-018 / AJ-82).
	 *
	 * SSIM measures structure, PSNR measures pixel error, and the perceptual
	 * term measures RMS color error so a pure luminance shift (which keeps
	 * structure identical and would fool a correlation-only metric) still
	 * lowers the score. The gate passes only when all three meet their
	 * thresholds.
	 */
	class FRenderScorecard
	{
	public:
		static FScorecardMetrics Compute(const FPassImage& Baseline, const FPassImage& Candidate);
		static FScorecardVerdict Evaluate(
			const FScorecardMetrics& Metrics,
			const FScorecardThresholds& Thresholds);

		/** Write one labeled scorecard entry as JSON. */
		static bool WriteReport(
			const FString& Path,
			const FString& Label,
			const FScorecardVerdict& Verdict);
	};
} // namespace RenderEvidence
} // namespace hlvm
