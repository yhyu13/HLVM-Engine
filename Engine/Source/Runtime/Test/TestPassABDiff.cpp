/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestPassABDiff - L4 pass-level A/B frame diff (spec FR-017 / AJ-83).
 *
 * Renders the same cube twice with one changed material input (albedo tint
 * red -> green), captures the GBuffer passes on the CPU, and asserts that the
 * report names exactly the changed pass ("albedo") and the changed 3x3 region
 * ("center"), while normals, roughness, and depth stay unchanged.
 *
 * Requires a real Vulkan device; run with `--DumpFrames=4` for PNG evidence.
 */

#include "Test.h"
#include "RenderEvidenceTestUtils.h"
#include "Image/FRenderPassDumper.h"
#include "Image/FImageDump.h"
#include "Image/FPassABDiff.h"
#include "Image/FRenderEvidenceBundle.h"
#include "Platform/FileSystem/Path.h"

#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

#if HLVM_VULKAN_RENDERER

using namespace hlvm::RenderEvidence;
using namespace hlvm::RenderEvidenceTest;

namespace
{
	const FPassDiff* FindPassDiff(const FABDiffReport& Report, const FString& Name)
	{
		for (const FPassDiff& Pass : Report.Passes)
		{
			if (Pass.PassName == Name)
			{
				return &Pass;
			}
		}
		return nullptr;
	}

	const FRegionDiff* FindRegionDiff(const FPassDiff& Pass, const FString& Name)
	{
		for (const FRegionDiff& Region : Pass.Regions)
		{
			if (Region.Name == Name)
			{
				return &Region;
			}
		}
		return nullptr;
	}

	std::size_t CountChangedRegions(const FPassDiff& Pass)
	{
		std::size_t Count = 0;
		for (const FRegionDiff& Region : Pass.Regions)
		{
			if (Region.bChanged)
			{
				++Count;
			}
		}
		return Count;
	}
} // namespace

RECORD_BOOL(TestPassABDiff, true)
{
	FContext Context;
	if (!Initialize(Context, "Pass A/B Diff"))
	{
		return false;
	}

	bool bSuccess = true;

	FRenderPassDumper BaselineDumper;
	BaselineDumper.Initialize(Context.Device, nvrhi::Format::RGBA16_FLOAT);
	BaselineDumper.SetTestName(TXT("TestPassABDiff_Baseline"));

	FRenderPassDumper CandidateDumper;
	CandidateDumper.Initialize(Context.Device, nvrhi::Format::RGBA16_FLOAT);
	CandidateDumper.SetTestName(TXT("TestPassABDiff_Candidate"));

	const glm::vec4 BaselineTint(1.0f, 0.0f, 0.0f, 1.0f);
	const glm::vec4 CandidateTint(0.0f, 1.0f, 0.0f, 1.0f);

	std::vector<FPassImage> BaselinePasses;
	std::vector<FPassImage> CandidatePasses;

	const int FrameCount = GetFrameCount();
	for (int Frame = 0; Frame < FrameCount; ++Frame)
	{
		if (!RenderFrame(Context, BaselineTint, &BaselineDumper, nullptr))
		{
			HLVM_LOG(LogTest, err, TXT("A/B diff: baseline frame dump failed"));
			bSuccess = false;
			break;
		}
		if (Frame == 0)
		{
			if (!CapturePasses(Context, BaselinePasses))
			{
				HLVM_LOG(LogTest, err, TXT("A/B diff: baseline pass readback failed"));
				bSuccess = false;
				break;
			}
		}

		if (!RenderFrame(Context, CandidateTint, &CandidateDumper, nullptr))
		{
			HLVM_LOG(LogTest, err, TXT("A/B diff: candidate frame dump failed"));
			bSuccess = false;
			break;
		}
		if (Frame == 0)
		{
			if (!CapturePasses(Context, CandidatePasses))
			{
				HLVM_LOG(LogTest, err, TXT("A/B diff: candidate pass readback failed"));
				bSuccess = false;
				break;
			}
		}
	}

	if (!bSuccess)
	{
		BaselineDumper.Shutdown();
		CandidateDumper.Shutdown();
		Shutdown(Context);
		return false;
	}

	FABDiffOptions Options;
	FABDiffReport Report;
	HLVM_TEST_EXPECT_TRUE(FPassABDiff::Compute(BaselinePasses, CandidatePasses, Options, Report));
	HLVM_TEST_EXPECT_TRUE(Report.bValid);
	HLVM_TEST_EXPECT_EQ(Report.Passes.size(), static_cast<std::size_t>(4));
	HLVM_TEST_EXPECT_EQ(Report.ChangedPasses.size(), static_cast<std::size_t>(1));

	const FPassDiff* Albedo = FindPassDiff(Report, TXT("albedo"));
	HLVM_TEST_EXPECT_TRUE(Albedo != nullptr);
	if (Albedo != nullptr)
	{
		HLVM_TEST_EXPECT_TRUE(Albedo->bChanged);
		HLVM_TEST_EXPECT_GT(Albedo->ChangedFraction, 0.01f);
		HLVM_TEST_EXPECT_GT(Albedo->MaxAbsDiff, 0.5f);

		const FRegionDiff* Center = FindRegionDiff(*Albedo, TXT("center"));
		HLVM_TEST_EXPECT_TRUE(Center != nullptr);
		if (Center != nullptr)
		{
			HLVM_TEST_EXPECT_TRUE(Center->bChanged);
		}
		HLVM_TEST_EXPECT_EQ(CountChangedRegions(*Albedo), static_cast<std::size_t>(1));
	}

	for (const FString& UnchangedName : { FString(TXT("normals")), FString(TXT("roughness")), FString(TXT("depth")) })
	{
		const FPassDiff* Unchanged = FindPassDiff(Report, UnchangedName);
		HLVM_TEST_EXPECT_TRUE(Unchanged != nullptr);
		if (Unchanged != nullptr)
		{
			HLVM_TEST_EXPECT_FALSE(Unchanged->bChanged);
			HLVM_TEST_EXPECT_LT(Unchanged->ChangedFraction, Options.PassChangedFraction);
		}
	}

	const FString EvidenceDir = ResolveEvidenceDir(TXT("TestPassABDiff"));
	const FPassImage* BaselineAlbedo = FindPass(BaselinePasses, TXT("albedo"));
	const FPassImage* CandidateAlbedo = FindPass(CandidatePasses, TXT("albedo"));

	std::vector<FString> Artifacts;
	if (BaselineAlbedo != nullptr && CandidateAlbedo != nullptr)
	{
		const FString BaselinePath = ArtifactPath(EvidenceDir, TXT("albedo_baseline.png"));
		const FString CandidatePath = ArtifactPath(EvidenceDir, TXT("albedo_candidate.png"));

		HLVM_TEST_EXPECT_TRUE(FImageDump::DumpToPNG(
			BaselinePath,
			static_cast<int>(BaselineAlbedo->Width),
			static_cast<int>(BaselineAlbedo->Height),
			BaselineAlbedo->RGBA.data()));
		HLVM_TEST_EXPECT_TRUE(FImageDump::DumpToPNG(
			CandidatePath,
			static_cast<int>(CandidateAlbedo->Width),
			static_cast<int>(CandidateAlbedo->Height),
			CandidateAlbedo->RGBA.data()));

		Artifacts.push_back(BaselinePath);
		Artifacts.push_back(CandidatePath);
	}

	for (const FPassDiff& Pass : Report.Passes)
	{
		const FPassImage* PassBaseline = FindPass(BaselinePasses, Pass.PassName);
		const FPassImage* PassCandidate = FindPass(CandidatePasses, Pass.PassName);
		if (PassBaseline == nullptr || PassCandidate == nullptr)
		{
			continue;
		}
		const FString DiffPath = ArtifactPath(
			EvidenceDir, FString::Format(TXT("diff_{}.png"), Pass.PassName));
		HLVM_TEST_EXPECT_TRUE(FPassABDiff::WriteDiffImage(DiffPath, *PassBaseline, *PassCandidate));
		Artifacts.push_back(DiffPath);
	}

	const FString ReportPath = ArtifactPath(EvidenceDir, TXT("pass_ab_diff.json"));
	HLVM_TEST_EXPECT_TRUE(FPassABDiff::WriteReport(ReportPath, Report));
	Artifacts.push_back(ReportPath);

	std::vector<FString> MetricLines;
	if (Albedo != nullptr)
	{
		MetricLines.push_back(FString::Format(
			TXT("albedo changed_fraction={:.4f} mean_abs_diff={:.4f} max_abs_diff={:.4f}"),
			Albedo->ChangedFraction,
			Albedo->MeanAbsDiff,
			Albedo->MaxAbsDiff));
		const FRegionDiff* Center = FindRegionDiff(*Albedo, TXT("center"));
		if (Center != nullptr)
		{
			MetricLines.push_back(FString::Format(
				TXT("center changed_fraction={:.4f} mean_abs_diff={:.4f}"),
				Center->ChangedFraction,
				Center->MeanAbsDiff));
		}
	}
	MetricLines.push_back(TXT("changed_passes=albedo"));
	MetricLines.push_back(TXT("unchanged_passes=normals,roughness,depth"));

	const FString GpuName = FString(Context.DeviceManager->GetRendererString());
	const FString ManifestPath = WriteEvidenceManifest(
		EvidenceDir, TXT("TestPassABDiff"), GpuName, MetricLines, Artifacts);
	HLVM_TEST_EXPECT_FALSE(ManifestPath.empty());

	HLVM_TEST_EXPECT_TRUE(FPath::Exists(FPath(ReportPath)));
	for (const FString& Artifact : Artifacts)
	{
		HLVM_LOG(LogTest, info, TXT("A/B artifact: {}"), Artifact);
		HLVM_TEST_EXPECT_TRUE(FPath::Exists(FPath(Artifact)));
	}

	HLVM_LOG(LogTest, info, TXT("Pass A/B diff passed: changed pass albedo, changed region center"));
	BaselineDumper.Shutdown();
	CandidateDumper.Shutdown();
	Shutdown(Context);
	return bSuccess;
}

#endif // HLVM_VULKAN_RENDERER
