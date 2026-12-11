/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestImageMetrics — contract tests for the structural image gate.
 *
 * These are the negative controls for the rendering tests: they prove that a
 * black frame, a flat frame and a pure-noise frame are all REJECTED, and that a
 * structured frame is accepted. Without these, "the render test passed" only
 * means "the frame was not black".
 */

#include "Test.h"

#include "Test/ImageMetrics.h"

#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

DECLARE_LOG_CATEGORY(LogTest)

namespace
{
	constexpr TUINT32 kWidth = 64;
	constexpr TUINT32 kHeight = 64;

	// Deterministic LCG so the noise control is reproducible on every machine.
	class FSimpleRng
	{
	public:
		explicit FSimpleRng(TUINT64 Seed) : State(Seed) {}

		float Next01()
		{
			State = State * 6364136223846793005ULL + 1442695040888963407ULL;
			return static_cast<float>((State >> 40) & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
		}

	private:
		TUINT64 State;
	};

	std::vector<float> MakeImage(const TUINT32 Width, const TUINT32 Height,
								 const std::function<void(TUINT32, TUINT32, float*)>& Shade)
	{
		std::vector<float> Data(static_cast<size_t>(Width) * Height * 4);
		for (TUINT32 Y = 0; Y < Height; ++Y)
		{
			for (TUINT32 X = 0; X < Width; ++X)
			{
				float* Pixel = Data.data() + (static_cast<size_t>(Y) * Width + X) * 4;
				Pixel[0] = 0.0f;
				Pixel[1] = 0.0f;
				Pixel[2] = 0.0f;
				Pixel[3] = 1.0f;
				Shade(X, Y, Pixel);
			}
		}
		return Data;
	}

	// A Cornell-box-like synthetic: red wall left, green wall right, grey back
	// wall with a smooth vertical gradient. Edges give real low-frequency
	// structure without per-pixel noise.
	std::vector<float> MakeStructuredImage(const TUINT32 Width, const TUINT32 Height)
	{
		return MakeImage(Width, Height, [Width, Height](TUINT32 X, TUINT32 Y, float* Pixel) {
			const float U = static_cast<float>(X) / static_cast<float>(Width - 1);
			const float V = static_cast<float>(Y) / static_cast<float>(Height - 1);
			const float Shade = 0.25f + 0.55f * V;

			if (U < 0.30f)
			{
				Pixel[0] = 0.78f * Shade + 0.10f;
				Pixel[1] = 0.16f * Shade;
				Pixel[2] = 0.14f * Shade;
			}
			else if (U > 0.70f)
			{
				Pixel[0] = 0.14f * Shade;
				Pixel[1] = 0.74f * Shade + 0.10f;
				Pixel[2] = 0.15f * Shade;
			}
			else
			{
				Pixel[0] = 0.62f * Shade + 0.18f;
				Pixel[1] = 0.62f * Shade + 0.18f;
				Pixel[2] = 0.62f * Shade + 0.18f;
			}
		});
	}
} // namespace

RECORD(image_metrics_black_frame_is_rejected, true)
{
	const std::vector<float> Black = MakeImage(kWidth, kHeight, [](TUINT32, TUINT32, float* Pixel) {
		Pixel[0] = 0.0f;
		Pixel[1] = 0.0f;
		Pixel[2] = 0.0f;
	});

	hlvm::TestImageMetrics::FImageMetrics Metrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Black.data(), kWidth, kHeight, Metrics));

	const auto Verdict = hlvm::TestImageMetrics::Evaluate(Metrics, hlvm::TestImageMetrics::FThresholds{});
	HLVM_TEST_EXPECT_FALSE(Verdict.bPass);
	HLVM_TEST_EXPECT_NEAR(Metrics.Mean, 0.0f, 1e-4f);
}

RECORD(image_metrics_flat_frame_is_rejected, true)
{
	const std::vector<float> Flat = MakeImage(kWidth, kHeight, [](TUINT32, TUINT32, float* Pixel) {
		Pixel[0] = 0.5f;
		Pixel[1] = 0.5f;
		Pixel[2] = 0.5f;
	});

	hlvm::TestImageMetrics::FImageMetrics Metrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Flat.data(), kWidth, kHeight, Metrics));
	HLVM_TEST_EXPECT_LT(Metrics.StdDev, 0.02f);

	const auto Verdict = hlvm::TestImageMetrics::Evaluate(Metrics, hlvm::TestImageMetrics::FThresholds{});
	HLVM_TEST_EXPECT_FALSE(Verdict.bPass);
}

RECORD(image_metrics_noise_frame_is_rejected, true)
{
	FSimpleRng Rng(0x123456789ABCDEFULL);
	const std::vector<float> Noise = MakeImage(kWidth, kHeight, [&Rng](TUINT32, TUINT32, float* Pixel) {
		Pixel[0] = 0.55f + 0.30f * Rng.Next01();
		Pixel[1] = 0.55f + 0.30f * Rng.Next01();
		Pixel[2] = 0.55f + 0.30f * Rng.Next01();
	});

	hlvm::TestImageMetrics::FImageMetrics Metrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Noise.data(), kWidth, kHeight, Metrics));

	// A mean-luma-only gate would pass this frame. The structural gate must not.
	HLVM_TEST_EXPECT_GT(Metrics.Mean, 0.30f);
	HLVM_TEST_EXPECT_LT(Metrics.Lag1, 0.30f);
	HLVM_TEST_EXPECT_GT(Metrics.HighFreqShare, 0.75f);

	const auto Verdict = hlvm::TestImageMetrics::Evaluate(Metrics, hlvm::TestImageMetrics::FThresholds{});
	HLVM_TEST_EXPECT_FALSE(Verdict.bPass);
}

RECORD(image_metrics_structured_frame_is_accepted, true)
{
	const std::vector<float> Structured = MakeStructuredImage(kWidth, kHeight);

	hlvm::TestImageMetrics::FImageMetrics Metrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Structured.data(), kWidth, kHeight, Metrics));

	HLVM_TEST_EXPECT_GT(Metrics.Mean, 0.10f);
	HLVM_TEST_EXPECT_GT(Metrics.StdDev, 0.05f);
	HLVM_TEST_EXPECT_GT(Metrics.Lag1, 0.90f);
	HLVM_TEST_EXPECT_LT(Metrics.HighFreqShare, 0.50f);

	const auto Verdict = hlvm::TestImageMetrics::Evaluate(Metrics, hlvm::TestImageMetrics::FThresholds{});
	HLVM_TEST_EXPECT(Verdict.bPass);
}

RECORD(image_metrics_region_means_match_scene_layout, true)
{
	const std::vector<float> Structured = MakeStructuredImage(kWidth, kHeight);

	hlvm::TestImageMetrics::FImageMetrics Metrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Structured.data(), kWidth, kHeight, Metrics));

	// Left wall is red-dominant, right wall is green-dominant.
	HLVM_TEST_EXPECT_GT(Metrics.Regions.Left[0], Metrics.Regions.Left[1]);
	HLVM_TEST_EXPECT_GT(Metrics.Regions.Right[1], Metrics.Regions.Right[0]);
}

RECORD(image_metrics_correlation_separates_structure_from_noise, true)
{
	const std::vector<float> Reference = MakeStructuredImage(kWidth, kHeight);

	// Noisy copy of the reference: the same structure plus per-pixel jitter.
	FSimpleRng Rng(0xABCDEF0123456789ULL);
	std::vector<float> NoisyCopy(Reference.size());
	for (size_t i = 0; i < Reference.size(); i += 4)
	{
		const float Jitter = 0.15f * (Rng.Next01() - 0.5f);
		NoisyCopy[i + 0] = Reference[i + 0] + Jitter;
		NoisyCopy[i + 1] = Reference[i + 1] + Jitter;
		NoisyCopy[i + 2] = Reference[i + 2] + Jitter;
		NoisyCopy[i + 3] = 1.0f;
	}

	// Independent noise: same size, no shared structure.
	FSimpleRng RngB(0x0F0F0F0F0F0F0F0FULL);
	const std::vector<float> Unrelated = MakeImage(kWidth, kHeight, [&RngB](TUINT32, TUINT32, float* Pixel) {
		Pixel[0] = RngB.Next01();
		Pixel[1] = RngB.Next01();
		Pixel[2] = RngB.Next01();
	});

	const float SelfCorrelation =
		hlvm::TestImageMetrics::DownsampledPearson(Reference.data(), Reference.data(), kWidth, kHeight);
	const float NoisyCorrelation =
		hlvm::TestImageMetrics::DownsampledPearson(Reference.data(), NoisyCopy.data(), kWidth, kHeight);
	const float UnrelatedCorrelation =
		hlvm::TestImageMetrics::DownsampledPearson(Reference.data(), Unrelated.data(), kWidth, kHeight);

	HLVM_TEST_EXPECT_GT(SelfCorrelation, 0.99f);
	HLVM_TEST_EXPECT_GT(NoisyCorrelation, 0.90f);
	HLVM_TEST_EXPECT_LT(UnrelatedCorrelation, 0.40f);
}

RECORD(image_metrics_lag1_detects_stripes, true)
{
	// Alternating black/white columns: adjacent pixels are anti-correlated.
	const std::vector<float> Stripes = MakeImage(kWidth, kHeight, [](TUINT32 X, TUINT32, float* Pixel) {
		const float Value = (X % 2 == 0) ? 0.0f : 1.0f;
		Pixel[0] = Value;
		Pixel[1] = Value;
		Pixel[2] = Value;
	});

	hlvm::TestImageMetrics::FImageMetrics Metrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Stripes.data(), kWidth, kHeight, Metrics));
	HLVM_TEST_EXPECT_LT(Metrics.Lag1, -0.90f);
}

RECORD(image_metrics_vertical_lag1_detects_horizontal_stripes, true)
{
	// Alternating black/white ROWS: horizontal neighbours agree, vertical
	// neighbours anti-correlate. A horizontal-only lag-1 gate would pass this
	// frame; the vertical metric must reject it.
	const std::vector<float> Stripes = MakeImage(kWidth, kHeight, [](TUINT32, TUINT32 Y, float* Pixel) {
		const float Value = (Y % 2 == 0) ? 0.0f : 1.0f;
		Pixel[0] = Value;
		Pixel[1] = Value;
		Pixel[2] = Value;
	});

	hlvm::TestImageMetrics::FImageMetrics Metrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Stripes.data(), kWidth, kHeight, Metrics));
	HLVM_TEST_EXPECT_GT(Metrics.Lag1, 0.90f);
	HLVM_TEST_EXPECT_LT(Metrics.Lag1Vertical, -0.90f);

	const auto Verdict = hlvm::TestImageMetrics::Evaluate(Metrics, hlvm::TestImageMetrics::FThresholds{});
	HLVM_TEST_EXPECT_FALSE(Verdict.bPass);
}

RECORD(image_metrics_layout_rule_is_scene_specific, true)
{
	// Inverted Cornell layout: green on the left, red on the right.
	const std::vector<float> Inverted = MakeImage(kWidth, kHeight, [](TUINT32 X, TUINT32 Y, float* Pixel) {
		const float U = static_cast<float>(X) / static_cast<float>(kWidth - 1);
		const float V = static_cast<float>(Y) / static_cast<float>(kHeight - 1);
		const float Shade = 0.25f + 0.55f * V;
		if (U < 0.30f)
		{
			Pixel[0] = 0.14f * Shade;
			Pixel[1] = 0.74f * Shade + 0.10f;
			Pixel[2] = 0.15f * Shade;
		}
		else if (U > 0.70f)
		{
			Pixel[0] = 0.78f * Shade + 0.10f;
			Pixel[1] = 0.16f * Shade;
			Pixel[2] = 0.14f * Shade;
		}
		else
		{
			Pixel[0] = 0.62f * Shade + 0.18f;
			Pixel[1] = 0.62f * Shade + 0.18f;
			Pixel[2] = 0.62f * Shade + 0.18f;
		}
	});

	hlvm::TestImageMetrics::FImageMetrics Metrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Inverted.data(), kWidth, kHeight, Metrics));

	// The global structure gate does not know the scene, so it accepts the
	// image; only the layout profile distinguishes the two camera orientations.
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Evaluate(Metrics, hlvm::TestImageMetrics::FThresholds{}).bPass);
	HLVM_TEST_EXPECT_FALSE(
		hlvm::TestImageMetrics::EvaluateLayout(Metrics, hlvm::TestImageMetrics::ESceneLayout::CornellBox).bPass);
	HLVM_TEST_EXPECT(
		hlvm::TestImageMetrics::EvaluateLayout(Metrics, hlvm::TestImageMetrics::ESceneLayout::CornellBoxSwapped).bPass);
	HLVM_TEST_EXPECT(
		hlvm::TestImageMetrics::EvaluateLayout(Metrics, hlvm::TestImageMetrics::ESceneLayout::Any).bPass);

	// The normal Cornell image (red left, green right) is the mirror case.
	const std::vector<float> Normal = MakeStructuredImage(kWidth, kHeight);
	hlvm::TestImageMetrics::FImageMetrics NormalMetrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Normal.data(), kWidth, kHeight, NormalMetrics));
	HLVM_TEST_EXPECT(
		hlvm::TestImageMetrics::EvaluateLayout(NormalMetrics, hlvm::TestImageMetrics::ESceneLayout::CornellBox).bPass);
	HLVM_TEST_EXPECT_FALSE(
		hlvm::TestImageMetrics::EvaluateLayout(NormalMetrics, hlvm::TestImageMetrics::ESceneLayout::CornellBoxSwapped).bPass);
}

RECORD(image_metrics_highfreq_handles_non_multiple_of_eight, true)
{
	// 67x61 is deliberately not divisible by 8. The previous block loop skipped
	// the right/bottom edge, biasing HighFreqShare; the integral-image path
	// measures every pixel.
	constexpr TUINT32 Width = 67;
	constexpr TUINT32 Height = 61;

	const std::vector<float> Structured = MakeStructuredImage(Width, Height);
	hlvm::TestImageMetrics::FImageMetrics StructuredMetrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Structured.data(), Width, Height, StructuredMetrics));
	HLVM_TEST_EXPECT_LT(StructuredMetrics.HighFreqShare, 0.50f);

	FSimpleRng Rng(0x0BADF00D12345678ULL);
	const std::vector<float> Noise = MakeImage(Width, Height, [&Rng](TUINT32, TUINT32, float* Pixel) {
		Pixel[0] = 0.55f + 0.30f * Rng.Next01();
		Pixel[1] = 0.55f + 0.30f * Rng.Next01();
		Pixel[2] = 0.55f + 0.30f * Rng.Next01();
	});
	hlvm::TestImageMetrics::FImageMetrics NoiseMetrics;
	HLVM_TEST_EXPECT(hlvm::TestImageMetrics::Compute(Noise.data(), Width, Height, NoiseMetrics));
	HLVM_TEST_EXPECT_GT(NoiseMetrics.HighFreqShare, 0.75f);
}
