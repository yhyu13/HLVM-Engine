#pragma once

#include "Image/FPassImage.h"

#include <vector>

namespace hlvm
{
namespace RenderEvidence
{
	struct FABDiffOptions
	{
		/** Per-channel absolute difference that marks a pixel as changed. */
		float PixelDiffThreshold = 0.02f;
		/** Fraction of changed pixels that marks a whole pass as changed. */
		float PassChangedFraction = 0.001f;
		/** Fraction of changed pixels that marks one 3x3 region as changed. */
		float RegionChangedFraction = 0.02f;
		/** Mean absolute RGB difference required for a region to count. */
		float RegionMeanAbsDiff = 0.005f;
	};

	struct FRegionDiff
	{
		FString Name;
		float ChangedFraction = 0.0f;
		float MeanAbsDiff = 0.0f;
		bool bChanged = false;
	};

	struct FPassDiff
	{
		FString PassName;
		float ChangedFraction = 0.0f;
		float MeanAbsDiff = 0.0f;
		float MaxAbsDiff = 0.0f;
		bool bChanged = false;
		std::vector<FRegionDiff> Regions;
	};

	struct FABDiffReport
	{
		std::vector<FPassDiff> Passes;
		std::vector<FString> ChangedPasses;
		bool bValid = false;
	};

	/**
	 * Pass-level A/B image diff (spec FR-017 / AJ-83).
	 *
	 * Compares two sets of pass images by name, reports which passes changed,
	 * and breaks each pass into a 3x3 region grid so a report can say where the
	 * change is (for example "albedo / center"). Matching is by image name, so
	 * the caller may pass the images in any order.
	 */
	class FPassABDiff
	{
	public:
		static bool Compute(
			const std::vector<FPassImage>& Baseline,
			const std::vector<FPassImage>& Candidate,
			const FABDiffOptions& Options,
			FABDiffReport& Out);

		/** Write the report as JSON. Returns true when the file was written. */
		static bool WriteReport(const FString& Path, const FABDiffReport& Report);

		/** Write a heat-map PNG where changed pixels are red. */
		static bool WriteDiffImage(
			const FString& Path,
			const FPassImage& Baseline,
			const FPassImage& Candidate);
	};
} // namespace RenderEvidence
} // namespace hlvm
