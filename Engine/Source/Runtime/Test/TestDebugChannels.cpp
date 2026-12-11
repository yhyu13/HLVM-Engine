/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestDebugChannels - L4 debug channel captures (spec FR-019 / AJ-89).
 *
 * Renders one GBuffer frame and captures normals, depth, albedo, and roughness
 * as PNG evidence, then asserts each channel contains the expected values:
 *   - albedo: red cube on a blue clear;
 *   - normals: encoded front-face normal (0.5, 0.5, 1.0);
 *   - depth: linearized near geometry bright, far clear black;
 *   - roughness: 0.4 on the cube, 0 in the background.
 *
 * Requires a real Vulkan device; run with `--DumpFrames=4` for PNG evidence.
 */

#include "Test.h"
#include "RenderEvidenceTestUtils.h"
#include "Image/FRenderPassDumper.h"
#include "Image/FImageDump.h"
#include "Image/FRenderEvidenceBundle.h"
#include "Platform/FileSystem/Path.h"
#include "Test/ImageMetrics.h"

#include <cmath>
#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

#if HLVM_VULKAN_RENDERER

using namespace hlvm::RenderEvidence;
using namespace hlvm::RenderEvidenceTest;

namespace
{
	bool CheckPixel(
		const FPassImage& Image,
		const TUINT32 X,
		const TUINT32 Y,
		const float ExpectedR,
		const float ExpectedG,
		const float ExpectedB,
		const float Tolerance)
	{
		const std::size_t Index = PixelIndex(X, Y);
		if (Index + 3u >= Image.RGBA.size())
		{
			return false;
		}
		return std::fabs(Image.RGBA[Index + 0] - ExpectedR) <= Tolerance
			&& std::fabs(Image.RGBA[Index + 1] - ExpectedG) <= Tolerance
			&& std::fabs(Image.RGBA[Index + 2] - ExpectedB) <= Tolerance;
	}

	FString DescribePixel(const FPassImage& Image, const TUINT32 X, const TUINT32 Y)
	{
		const std::size_t Index = PixelIndex(X, Y);
		if (Index + 3u >= Image.RGBA.size())
		{
			return FString(TXT("<out-of-range>"));
		}
		return FString::Format(
			TXT("({:.3f}, {:.3f}, {:.3f})"),
			Image.RGBA[Index + 0],
			Image.RGBA[Index + 1],
			Image.RGBA[Index + 2]);
	}
} // namespace

RECORD_BOOL(TestDebugChannels, true)
{
	FContext Context;
	if (!Initialize(Context, "Debug Channels"))
	{
		return false;
	}

	bool bSuccess = true;

	FRenderPassDumper AlbedoDumper;
	AlbedoDumper.Initialize(Context.Device, nvrhi::Format::RGBA16_FLOAT);
	AlbedoDumper.SetTestName(TXT("TestDebugChannels_Albedo"));

	FRenderPassDumper NormalsDumper;
	NormalsDumper.Initialize(Context.Device, nvrhi::Format::RGBA16_FLOAT);
	NormalsDumper.SetTestName(TXT("TestDebugChannels_Normals"));

	const glm::vec4 AlbedoTint(1.0f, 0.0f, 0.0f, 1.0f);
	std::vector<FPassImage> Passes;

	const int FrameCount = GetFrameCount();
	for (int Frame = 0; Frame < FrameCount; ++Frame)
	{
		if (!RenderFrame(Context, AlbedoTint, &AlbedoDumper, &NormalsDumper))
		{
			HLVM_LOG(LogTest, err, TXT("Debug channels: frame dump failed"));
			bSuccess = false;
			break;
		}
		if (Frame == 0 && !CapturePasses(Context, Passes))
		{
			HLVM_LOG(LogTest, err, TXT("Debug channels: pass readback failed"));
			bSuccess = false;
			break;
		}
	}

	if (!bSuccess)
	{
		AlbedoDumper.Shutdown();
		NormalsDumper.Shutdown();
		Shutdown(Context);
		return false;
	}

	const FPassImage* Albedo = FindPass(Passes, TXT("albedo"));
	const FPassImage* Normals = FindPass(Passes, TXT("normals"));
	const FPassImage* Depth = FindPass(Passes, TXT("depth"));
	const FPassImage* Roughness = FindPass(Passes, TXT("roughness"));

	HLVM_TEST_EXPECT_TRUE(Albedo != nullptr);
	HLVM_TEST_EXPECT_TRUE(Normals != nullptr);
	HLVM_TEST_EXPECT_TRUE(Depth != nullptr);
	HLVM_TEST_EXPECT_TRUE(Roughness != nullptr);
	if (Albedo == nullptr || Normals == nullptr || Depth == nullptr || Roughness == nullptr)
	{
		AlbedoDumper.Shutdown();
		NormalsDumper.Shutdown();
		Shutdown(Context);
		return false;
	}

	const TUINT32 CenterX = kWidth / 2u;
	const TUINT32 CenterY = kHeight / 2u;
	const TUINT32 CornerX = 5u;
	const TUINT32 CornerY = 5u;

	// Albedo: red cube (tint 1,0,0) over the blue GBuffer clear.
	HLVM_TEST_EXPECT_TRUE(CheckPixel(*Albedo, CenterX, CenterY, 1.0f, 0.0f, 0.0f, 0.05f));
	HLVM_TEST_EXPECT_TRUE(CheckPixel(*Albedo, CornerX, CornerY, 0.0f, 0.0f, 1.0f, 0.05f));

	// Normals: front face +Z encoded as (0.5, 0.5, 1.0); clear is (0.5, 1.0, 0.5).
	HLVM_TEST_EXPECT_TRUE(CheckPixel(*Normals, CenterX, CenterY, 0.5f, 0.5f, 1.0f, 0.05f));
	HLVM_TEST_EXPECT_TRUE(CheckPixel(*Normals, CornerX, CornerY, 0.5f, 1.0f, 0.5f, 0.05f));

	// Depth: linearized normalization makes the cube bright and the clear black.
	const std::size_t CenterIndex = PixelIndex(CenterX, CenterY);
	const std::size_t CornerIndex = PixelIndex(CornerX, CornerY);
	HLVM_TEST_EXPECT_GT(Depth->RGBA[CenterIndex], 0.5f);
	HLVM_TEST_EXPECT_LT(Depth->RGBA[CornerIndex], 0.01f);

	// Roughness: MRT1.G = 0.4 on the cube, 0 on the clear.
	HLVM_TEST_EXPECT_NEAR(Roughness->RGBA[CenterIndex], 0.4f, 0.05f);
	HLVM_TEST_EXPECT_LT(Roughness->RGBA[CornerIndex], 0.01f);

	hlvm::TestImageMetrics::FImageMetrics AlbedoMetrics;
	hlvm::TestImageMetrics::FImageMetrics NormalMetrics;
	hlvm::TestImageMetrics::FImageMetrics DepthMetrics;
	hlvm::TestImageMetrics::FImageMetrics RoughnessMetrics;
	HLVM_TEST_EXPECT_TRUE(hlvm::TestImageMetrics::Compute(
		Albedo->RGBA.data(), kWidth, kHeight, AlbedoMetrics));
	HLVM_TEST_EXPECT_TRUE(hlvm::TestImageMetrics::Compute(
		Normals->RGBA.data(), kWidth, kHeight, NormalMetrics));
	HLVM_TEST_EXPECT_TRUE(hlvm::TestImageMetrics::Compute(
		Depth->RGBA.data(), kWidth, kHeight, DepthMetrics));
	HLVM_TEST_EXPECT_TRUE(hlvm::TestImageMetrics::Compute(
		Roughness->RGBA.data(), kWidth, kHeight, RoughnessMetrics));

	HLVM_TEST_EXPECT_GT(AlbedoMetrics.StdDev, 0.02f);
	HLVM_TEST_EXPECT_GT(NormalMetrics.StdDev, 0.02f);
	HLVM_TEST_EXPECT_GT(DepthMetrics.StdDev, 0.02f);
	HLVM_TEST_EXPECT_GT(RoughnessMetrics.StdDev, 0.02f);

	const FString EvidenceDir = ResolveEvidenceDir(TXT("TestDebugChannels"));
	std::vector<FString> Artifacts;

	const FString AlbedoPath = ArtifactPath(EvidenceDir, TXT("debug_albedo.png"));
	const FString NormalsPath = ArtifactPath(EvidenceDir, TXT("debug_normals.png"));
	const FString DepthPath = ArtifactPath(EvidenceDir, TXT("debug_depth.png"));
	const FString RoughnessPath = ArtifactPath(EvidenceDir, TXT("debug_roughness.png"));

	HLVM_TEST_EXPECT_TRUE(FImageDump::DumpToPNG(
		AlbedoPath, static_cast<int>(Albedo->Width), static_cast<int>(Albedo->Height), Albedo->RGBA.data()));
	HLVM_TEST_EXPECT_TRUE(FImageDump::DumpToPNG(
		NormalsPath, static_cast<int>(Normals->Width), static_cast<int>(Normals->Height), Normals->RGBA.data()));
	HLVM_TEST_EXPECT_TRUE(FImageDump::DumpToPNG(
		DepthPath, static_cast<int>(Depth->Width), static_cast<int>(Depth->Height), Depth->RGBA.data()));
	HLVM_TEST_EXPECT_TRUE(FImageDump::DumpToPNG(
		RoughnessPath, static_cast<int>(Roughness->Width), static_cast<int>(Roughness->Height), Roughness->RGBA.data()));

	Artifacts.push_back(AlbedoPath);
	Artifacts.push_back(NormalsPath);
	Artifacts.push_back(DepthPath);
	Artifacts.push_back(RoughnessPath);

	std::vector<FString> MetricLines;
	MetricLines.push_back(FString::Format(
		TXT("albedo center={} corner={} stddev={:.4f}"),
		DescribePixel(*Albedo, CenterX, CenterY),
		DescribePixel(*Albedo, CornerX, CornerY),
		AlbedoMetrics.StdDev));
	MetricLines.push_back(FString::Format(
		TXT("normals center={} corner={} stddev={:.4f}"),
		DescribePixel(*Normals, CenterX, CenterY),
		DescribePixel(*Normals, CornerX, CornerY),
		NormalMetrics.StdDev));
	MetricLines.push_back(FString::Format(
		TXT("depth center={:.4f} corner={:.4f} stddev={:.4f}"),
		Depth->RGBA[CenterIndex],
		Depth->RGBA[CornerIndex],
		DepthMetrics.StdDev));
	MetricLines.push_back(FString::Format(
		TXT("roughness center={:.4f} corner={:.4f} stddev={:.4f}"),
		Roughness->RGBA[CenterIndex],
		Roughness->RGBA[CornerIndex],
		RoughnessMetrics.StdDev));

	const FString GpuName = FString(Context.DeviceManager->GetRendererString());
	const FString ManifestPath = WriteEvidenceManifest(
		EvidenceDir, TXT("TestDebugChannels"), GpuName, MetricLines, Artifacts);
	HLVM_TEST_EXPECT_FALSE(ManifestPath.empty());

	for (const FString& Artifact : Artifacts)
	{
		HLVM_LOG(LogTest, info, TXT("Debug channel artifact: {}"), Artifact);
		HLVM_TEST_EXPECT_TRUE(FPath::Exists(FPath(Artifact)));
	}

	HLVM_LOG(LogTest, info, TXT("Debug channel captures passed: albedo, normals, depth, roughness"));
	AlbedoDumper.Shutdown();
	NormalsDumper.Shutdown();
	Shutdown(Context);
	return bSuccess;
}

#endif // HLVM_VULKAN_RENDERER
