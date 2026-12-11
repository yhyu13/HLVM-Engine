/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestRenderScorecard - L4 render quality scorecard gate (spec FR-018 / AJ-82).
 *
 * Renders the same GBuffer twice (identical) and once with a changed albedo
 * tint, then proves the scorecard gate:
 *   - identical frames pass all three thresholds;
 *   - the changed frame fails at least PSNR/perceptual similarity.
 *
 * Requires a real Vulkan device; run with `--DumpFrames=4` for PNG evidence.
 */

#include "Test.h"
#include "RenderEvidenceTestUtils.h"
#include "Image/FRenderPassDumper.h"
#include "Image/FImageDump.h"
#include "Image/FRenderScorecard.h"
#include "Image/FRenderEvidenceBundle.h"
#include "Platform/FileSystem/Path.h"

#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

#if HLVM_VULKAN_RENDERER

using namespace hlvm::RenderEvidence;
using namespace hlvm::RenderEvidenceTest;

RECORD_BOOL(TestRenderScorecard, true)
{
	FContext Context;
	if (!Initialize(Context, "Render Scorecard"))
	{
		return false;
	}

	bool bSuccess = true;

	FRenderPassDumper BaselineDumper;
	BaselineDumper.Initialize(Context.Device, nvrhi::Format::RGBA16_FLOAT);
	BaselineDumper.SetTestName(TXT("TestRenderScorecard_Baseline"));

	FRenderPassDumper CandidateDumper;
	CandidateDumper.Initialize(Context.Device, nvrhi::Format::RGBA16_FLOAT);
	CandidateDumper.SetTestName(TXT("TestRenderScorecard_Candidate"));

	const glm::vec4 BaselineTint(1.0f, 0.0f, 0.0f, 1.0f);
	const glm::vec4 CandidateTint(0.0f, 1.0f, 0.0f, 1.0f);

	FPassImage BaselineImage;
	FPassImage IdenticalImage;
	FPassImage CandidateImage;

	const int FrameCount = GetFrameCount();
	for (int Frame = 0; Frame < FrameCount; ++Frame)
	{
		if (!RenderFrame(Context, BaselineTint, &BaselineDumper, nullptr))
		{
			HLVM_LOG(LogTest, err, TXT("Scorecard: baseline frame dump failed"));
			bSuccess = false;
			break;
		}
		if (Frame == 0)
		{
			std::vector<FPassImage> Passes;
			if (!CapturePasses(Context, Passes))
			{
				HLVM_LOG(LogTest, err, TXT("Scorecard: baseline pass readback failed"));
				bSuccess = false;
				break;
			}
			const FPassImage* Albedo = FindPass(Passes, TXT("albedo"));
			if (Albedo == nullptr)
			{
				bSuccess = false;
				break;
			}
			BaselineImage = *Albedo;
		}

		if (!RenderFrame(Context, BaselineTint, nullptr, nullptr))
		{
			HLVM_LOG(LogTest, err, TXT("Scorecard: identical render failed"));
			bSuccess = false;
			break;
		}
		if (Frame == 0)
		{
			std::vector<FPassImage> Passes;
			if (!CapturePasses(Context, Passes))
			{
				HLVM_LOG(LogTest, err, TXT("Scorecard: identical pass readback failed"));
				bSuccess = false;
				break;
			}
			const FPassImage* Albedo = FindPass(Passes, TXT("albedo"));
			if (Albedo == nullptr)
			{
				bSuccess = false;
				break;
			}
			IdenticalImage = *Albedo;
		}

		if (!RenderFrame(Context, CandidateTint, &CandidateDumper, nullptr))
		{
			HLVM_LOG(LogTest, err, TXT("Scorecard: candidate frame dump failed"));
			bSuccess = false;
			break;
		}
		if (Frame == 0)
		{
			std::vector<FPassImage> Passes;
			if (!CapturePasses(Context, Passes))
			{
				HLVM_LOG(LogTest, err, TXT("Scorecard: candidate pass readback failed"));
				bSuccess = false;
				break;
			}
			const FPassImage* Albedo = FindPass(Passes, TXT("albedo"));
			if (Albedo == nullptr)
			{
				bSuccess = false;
				break;
			}
			CandidateImage = *Albedo;
		}
	}

	if (!bSuccess)
	{
		BaselineDumper.Shutdown();
		CandidateDumper.Shutdown();
		Shutdown(Context);
		return false;
	}

	const FScorecardMetrics IdenticalMetrics = FRenderScorecard::Compute(BaselineImage, IdenticalImage);
	const FScorecardMetrics CandidateMetrics = FRenderScorecard::Compute(BaselineImage, CandidateImage);

	FScorecardThresholds Thresholds;
	const FScorecardVerdict IdenticalVerdict = FRenderScorecard::Evaluate(IdenticalMetrics, Thresholds);
	const FScorecardVerdict CandidateVerdict = FRenderScorecard::Evaluate(CandidateMetrics, Thresholds);

	HLVM_TEST_EXPECT_TRUE(IdenticalMetrics.bValid);
	HLVM_TEST_EXPECT_TRUE(IdenticalVerdict.bPass);
	HLVM_TEST_EXPECT_GT(IdenticalMetrics.SSIM, 0.999f);
	HLVM_TEST_EXPECT_GT(IdenticalMetrics.PSNRDb, 100.0f);
	HLVM_TEST_EXPECT_GT(IdenticalMetrics.Perceptual, 0.999f);

	HLVM_TEST_EXPECT_TRUE(CandidateMetrics.bValid);
	HLVM_TEST_EXPECT_FALSE(CandidateVerdict.bPass);
	HLVM_TEST_EXPECT_LT(CandidateMetrics.PSNRDb, Thresholds.MinPSNRDb);
	HLVM_TEST_EXPECT_LT(CandidateMetrics.Perceptual, Thresholds.MinPerceptual);
	HLVM_TEST_EXPECT_LT(CandidateMetrics.SSIM, 1.0f);

	const FString EvidenceDir = ResolveEvidenceDir(TXT("TestRenderScorecard"));
	std::vector<FString> Artifacts;

	const FString BaselinePath = ArtifactPath(EvidenceDir, TXT("scorecard_baseline.png"));
	const FString IdenticalPath = ArtifactPath(EvidenceDir, TXT("scorecard_identical.png"));
	const FString CandidatePath = ArtifactPath(EvidenceDir, TXT("scorecard_candidate.png"));

	HLVM_TEST_EXPECT_TRUE(FImageDump::DumpToPNG(
		BaselinePath,
		static_cast<int>(BaselineImage.Width),
		static_cast<int>(BaselineImage.Height),
		BaselineImage.RGBA.data()));
	HLVM_TEST_EXPECT_TRUE(FImageDump::DumpToPNG(
		IdenticalPath,
		static_cast<int>(IdenticalImage.Width),
		static_cast<int>(IdenticalImage.Height),
		IdenticalImage.RGBA.data()));
	HLVM_TEST_EXPECT_TRUE(FImageDump::DumpToPNG(
		CandidatePath,
		static_cast<int>(CandidateImage.Width),
		static_cast<int>(CandidateImage.Height),
		CandidateImage.RGBA.data()));
	Artifacts.push_back(BaselinePath);
	Artifacts.push_back(IdenticalPath);
	Artifacts.push_back(CandidatePath);

	const FString IdenticalReportPath = ArtifactPath(EvidenceDir, TXT("scorecard_identical.json"));
	const FString CandidateReportPath = ArtifactPath(EvidenceDir, TXT("scorecard_candidate.json"));
	HLVM_TEST_EXPECT_TRUE(FRenderScorecard::WriteReport(
		IdenticalReportPath, TXT("identical"), IdenticalVerdict));
	HLVM_TEST_EXPECT_TRUE(FRenderScorecard::WriteReport(
		CandidateReportPath, TXT("changed-albedo"), CandidateVerdict));
	Artifacts.push_back(IdenticalReportPath);
	Artifacts.push_back(CandidateReportPath);

	std::vector<FString> MetricLines;
	MetricLines.push_back(FString::Format(
		TXT("identical ssim={:.4f} psnr_db={:.1f} perceptual={:.4f} gate={}"),
		IdenticalMetrics.SSIM,
		IdenticalMetrics.PSNRDb,
		IdenticalMetrics.Perceptual,
		IdenticalVerdict.bPass ? FString(TXT("pass")) : FString(TXT("fail"))));
	MetricLines.push_back(FString::Format(
		TXT("changed-albedo ssim={:.4f} psnr_db={:.1f} perceptual={:.4f} gate={} reason={}"),
		CandidateMetrics.SSIM,
		CandidateMetrics.PSNRDb,
		CandidateMetrics.Perceptual,
		CandidateVerdict.bPass ? FString(TXT("pass")) : FString(TXT("fail")),
		FString(CandidateVerdict.Reason)));

	const FString GpuName = FString(Context.DeviceManager->GetRendererString());
	const FString ManifestPath = WriteEvidenceManifest(
		EvidenceDir, TXT("TestRenderScorecard"), GpuName, MetricLines, Artifacts);
	HLVM_TEST_EXPECT_FALSE(ManifestPath.empty());

	for (const FString& Artifact : Artifacts)
	{
		HLVM_LOG(LogTest, info, TXT("Scorecard artifact: {}"), Artifact);
		HLVM_TEST_EXPECT_TRUE(FPath::Exists(FPath(Artifact)));
	}

	HLVM_LOG(LogTest, info,
		TXT("Render scorecard passed: identical gate=pass, changed-albedo gate=fail ({})"),
		FString(CandidateVerdict.Reason));
	BaselineDumper.Shutdown();
	CandidateDumper.Shutdown();
	Shutdown(Context);
	return bSuccess;
}

#endif // HLVM_VULKAN_RENDERER
