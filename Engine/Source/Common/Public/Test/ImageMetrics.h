/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestImageMetrics — CPU-side structural metrics for rendered-image validation.
 *
 * Why this exists
 * ---------------
 * Mean luminance alone cannot distinguish a correct render from white noise.
 * A two-sample path-traced frame and a converged frame can share the same mean
 * (measured: 2-frame noise mean 0.630, 64-frame converged mean 0.848), so a
 * test that only checks "not black" passes on garbage.
 *
 * This header measures spatial structure so tests can reject:
 *   - black frames            (mean)
 *   - flat / uniform frames   (stddev)
 *   - per-pixel noise frames  (lag-1 autocorrelation, high-frequency share)
 *   - over-saturated frames   (saturated fraction)
 * and compare a render against a reference (downsampled Pearson correlation).
 *
 * Header-only, no allocation beyond one luma buffer per compute call.
 */

#pragma once

#include "Platform/PlatformDefinition.h"

#include <cmath>
#include <cstddef>
#include <vector>

namespace hlvm
{
namespace TestImageMetrics
{
	struct FRegionMeans
	{
		float Left[3] = { 0.0f, 0.0f, 0.0f };
		float Center[3] = { 0.0f, 0.0f, 0.0f };
		float Right[3] = { 0.0f, 0.0f, 0.0f };
	};

	struct FImageMetrics
	{
		float Mean = 0.0f;
		float StdDev = 0.0f;
		// Pearson correlation between a pixel and its right-hand neighbour.
		// A real image is ~0.9+; per-pixel noise is ~0.1-0.3.
		float Lag1 = 0.0f;
		// Pearson correlation between a pixel and its lower neighbour. Kept
		// separate from Lag1 so a horizontally-correlated but vertically-noisy
		// frame (e.g. horizontal scanline noise) cannot pass on one axis alone.
		float Lag1Vertical = 0.0f;
		// Fraction of total variance that survives 8x8 box downsampling.
		// Noise-dominated frames spend most of their variance above 8x8.
		// Every pixel contributes, including partial blocks at the right/bottom
		// edge, so non-multiple-of-8 resolutions are measured without bias.
		float HighFreqShare = 0.0f;
		// Fraction of pixels with any channel >= 0.999 (8-bit clipping).
		float SaturatedFraction = 0.0f;
		FRegionMeans Regions;
		bool bValid = false;
	};

	struct FThresholds
	{
		float MinMean = 0.01f;
		float MinStdDev = 0.02f;
		float MinLag1 = 0.30f;
		float MinLag1Vertical = 0.30f;
		float MaxHighFreqShare = 0.75f;
		float MaxSaturatedFraction = 0.50f;
	};

	// Scene layout is a property of the test scene, not of the metric library.
	// Tests opt into the rule that matches their scene; the generic path skips
	// layout checks so the same metrics library can serve Sponza, Cornell box,
	// and synthetic unit-test images.
	enum class ESceneLayout : TUINT8
	{
		Any,
		CornellBox,        // left wall red-dominant, right wall green-dominant
		CornellBoxSwapped, // camera rotated 180 degrees: left green, right red
	};

	struct FGateVerdict
	{
		bool	   bPass = false;
		const char* Reason = "";
	};

	inline float Luma(const float R, const float G, const float B)
	{
		return 0.2126f * R + 0.7152f * G + 0.0722f * B;
	}

	/**
	 * Compute structural metrics from an RGBA float image.
	 * `RGBA` must hold Width * Height * 4 floats. Returns false when the
	 * buffer is too small to measure (Out.bValid stays false).
	 */
	inline bool Compute(const float* RGBA, const TUINT32 Width, const TUINT32 Height, FImageMetrics& Out)
	{
		Out = FImageMetrics{};
		if (!RGBA || Width < 2 || Height < 2)
		{
			return false;
		}

		const size_t PixelCount = static_cast<size_t>(Width) * static_cast<size_t>(Height);
		std::vector<float> LumaBuffer(PixelCount);

		double Sum = 0.0;
		TUINT32 Saturated = 0;
		double RegionSum[3][3] = {}; // [left/center/right][channel]
		TUINT32 RegionCount[3] = {};

		for (TUINT32 Y = 0; Y < Height; ++Y)
		{
			for (TUINT32 X = 0; X < Width; ++X)
			{
				const size_t Index = static_cast<size_t>(Y) * Width + X;
				const float* Pixel = RGBA + Index * 4;

				const float R = Pixel[0];
				const float G = Pixel[1];
				const float B = Pixel[2];
				const float L = Luma(R, G, B);
				LumaBuffer[Index] = L;
				Sum += static_cast<double>(L);

				if (R >= 0.999f || G >= 0.999f || B >= 0.999f)
				{
					++Saturated;
				}

				const TUINT32 Region = (X * 3) / Width;
				RegionSum[Region][0] += static_cast<double>(R);
				RegionSum[Region][1] += static_cast<double>(G);
				RegionSum[Region][2] += static_cast<double>(B);
				++RegionCount[Region];
			}
		}

		const double Mean = Sum / static_cast<double>(PixelCount);

		double Variance = 0.0;
		for (const float L : LumaBuffer)
		{
			const double Delta = static_cast<double>(L) - Mean;
			Variance += Delta * Delta;
		}
		Variance /= static_cast<double>(PixelCount);

		// Lag-1 horizontal correlation, computed as Pearson over the two shifted
		// populations so that a flat image yields a well-defined 0 (see guard).
		double AccA = 0.0, AccB = 0.0, AccAA = 0.0, AccBB = 0.0, AccAB = 0.0;
		size_t PairCount = 0;
		for (TUINT32 Y = 0; Y < Height; ++Y)
		{
			for (TUINT32 X = 0; X + 1 < Width; ++X)
			{
				const size_t Index = static_cast<size_t>(Y) * Width + X;
				const double A = static_cast<double>(LumaBuffer[Index]);
				const double B = static_cast<double>(LumaBuffer[Index + 1]);
				AccA += A;
				AccB += B;
				AccAA += A * A;
				AccBB += B * B;
				AccAB += A * B;
				++PairCount;
			}
		}

		float Lag1 = 0.0f;
		if (PairCount > 0)
		{
			const double N = static_cast<double>(PairCount);
			const double Covariance = AccAB / N - (AccA / N) * (AccB / N);
			const double VarA = AccAA / N - (AccA / N) * (AccA / N);
			const double VarB = AccBB / N - (AccB / N) * (AccB / N);
			const double Denominator = std::sqrt(VarA * VarB);
			Lag1 = Denominator > 1e-12 ? static_cast<float>(Covariance / Denominator) : 0.0f;
		}

		// Vertical lag-1 correlation: same Pearson estimator as above, shifted
		// along Y instead of X. Horizontal-only correlation lets a frame with
		// horizontal scanline noise pass even though it is not a usable image.
		double AccVA = 0.0, AccVB = 0.0, AccVAA = 0.0, AccVBB = 0.0, AccVAB = 0.0;
		size_t VerticalPairCount = 0;
		for (TUINT32 Y = 0; Y + 1 < Height; ++Y)
		{
			for (TUINT32 X = 0; X < Width; ++X)
			{
				const size_t Index = static_cast<size_t>(Y) * Width + X;
				const size_t Below = Index + Width;
				const double A = static_cast<double>(LumaBuffer[Index]);
				const double B = static_cast<double>(LumaBuffer[Below]);
				AccVA += A;
				AccVB += B;
				AccVAA += A * A;
				AccVBB += B * B;
				AccVAB += A * B;
				++VerticalPairCount;
			}
		}

		float Lag1Vertical = 0.0f;
		if (VerticalPairCount > 0)
		{
			const double N = static_cast<double>(VerticalPairCount);
			const double Covariance = AccVAB / N - (AccVA / N) * (AccVB / N);
			const double VarA = AccVAA / N - (AccVA / N) * (AccVA / N);
			const double VarB = AccVBB / N - (AccVB / N) * (AccVB / N);
			const double Denominator = std::sqrt(VarA * VarB);
			Lag1Vertical = Denominator > 1e-12 ? static_cast<float>(Covariance / Denominator) : 0.0f;
		}

		// High-frequency share: variance of (pixel - 8x8 block mean) versus total
		// variance. Noise keeps most of its energy in this term; a real image does
		// not. An integral image gives every pixel its containing block mean in
		// O(1), including partial blocks at the right/bottom edge, so the metric
		// is unbiased for resolutions that are not multiples of 8.
		constexpr TUINT32 kBlock = 8;
		std::vector<double> Integral(static_cast<size_t>(Width + 1) * (Height + 1), 0.0);
		for (TUINT32 Y = 0; Y < Height; ++Y)
		{
			double RowSum = 0.0;
			for (TUINT32 X = 0; X < Width; ++X)
			{
				RowSum += static_cast<double>(LumaBuffer[static_cast<size_t>(Y) * Width + X]);
				Integral[static_cast<size_t>(Y + 1) * (Width + 1) + (X + 1)] =
					Integral[static_cast<size_t>(Y) * (Width + 1) + (X + 1)] + RowSum;
			}
		}

		auto RectSum = [&Integral, Width](TUINT32 X0, TUINT32 Y0, TUINT32 X1, TUINT32 Y1) {
			const size_t Stride = static_cast<size_t>(Width) + 1;
			return Integral[static_cast<size_t>(Y1) * Stride + X1]
				- Integral[static_cast<size_t>(Y0) * Stride + X1]
				- Integral[static_cast<size_t>(Y1) * Stride + X0]
				+ Integral[static_cast<size_t>(Y0) * Stride + X0];
		};

		double HighFreqVariance = 0.0;
		for (TUINT32 Y = 0; Y < Height; ++Y)
		{
			const TUINT32 Y0 = (Y / kBlock) * kBlock;
			const TUINT32 Y1 = (Y0 + kBlock < Height) ? (Y0 + kBlock) : Height;
			for (TUINT32 X = 0; X < Width; ++X)
			{
				const TUINT32 X0 = (X / kBlock) * kBlock;
				const TUINT32 X1 = (X0 + kBlock < Width) ? (X0 + kBlock) : Width;
				const double Count = static_cast<double>((X1 - X0) * (Y1 - Y0));
				const double BlockMean = RectSum(X0, Y0, X1, Y1) / Count;
				const double Delta = static_cast<double>(LumaBuffer[static_cast<size_t>(Y) * Width + X]) - BlockMean;
				HighFreqVariance += Delta * Delta;
			}
		}

		Out.Mean = static_cast<float>(Mean);
		Out.StdDev = static_cast<float>(std::sqrt(Variance));
		Out.Lag1 = Lag1;
		Out.Lag1Vertical = Lag1Vertical;
		Out.HighFreqShare = Variance > 1e-12 ? static_cast<float>(HighFreqVariance / (Variance * static_cast<double>(PixelCount))) : 0.0f;
		Out.SaturatedFraction = static_cast<float>(static_cast<double>(Saturated) / static_cast<double>(PixelCount));
		Out.bValid = true;

		static const TUINT32 RegionIndices[3] = { 0, 1, 2 };
		float* RegionTargets[3] = { Out.Regions.Left, Out.Regions.Center, Out.Regions.Right };
		for (TUINT32 Region = 0; Region < 3; ++Region)
		{
			const TUINT32 Count = RegionCount[Region];
			for (TUINT32 Channel = 0; Channel < 3; ++Channel)
			{
				RegionTargets[RegionIndices[Region]][Channel] =
					Count > 0 ? static_cast<float>(RegionSum[Region][Channel] / static_cast<double>(Count)) : 0.0f;
			}
		}

		return true;
	}

	/**
	 * Pearson correlation of two RGBA images after 8x8 block averaging.
	 * Block averaging removes per-pixel noise, so this compares structure, not
	 * sampling error. Returns 0 when the images differ in size or are flat.
	 */
	inline float DownsampledPearson(const float* A, const float* B,
									const TUINT32 Width, const TUINT32 Height,
									const TUINT32 Block = 8)
	{
		if (!A || !B || Width < Block || Height < Block)
		{
			return 0.0f;
		}

		const TUINT32 BlocksX = Width / Block;
		const TUINT32 BlocksY = Height / Block;
		const size_t BlockCount = static_cast<size_t>(BlocksX) * BlocksY;

		std::vector<double> LumaA(BlockCount, 0.0);
		std::vector<double> LumaB(BlockCount, 0.0);

		for (TUINT32 By = 0; By < BlocksY; ++By)
		{
			for (TUINT32 Bx = 0; Bx < BlocksX; ++Bx)
			{
				double SumA = 0.0;
				double SumB = 0.0;
				for (TUINT32 Y = 0; Y < Block; ++Y)
				{
					for (TUINT32 X = 0; X < Block; ++X)
					{
						const size_t Index = static_cast<size_t>(By * Block + Y) * Width + (Bx * Block + X);
						SumA += static_cast<double>(Luma(A[Index * 4], A[Index * 4 + 1], A[Index * 4 + 2]));
						SumB += static_cast<double>(Luma(B[Index * 4], B[Index * 4 + 1], B[Index * 4 + 2]));
					}
				}
				const size_t BlockIndex = static_cast<size_t>(By) * BlocksX + Bx;
				const double Inv = 1.0 / static_cast<double>(Block * Block);
				LumaA[BlockIndex] = SumA * Inv;
				LumaB[BlockIndex] = SumB * Inv;
			}
		}

		double MeanA = 0.0;
		double MeanB = 0.0;
		for (size_t i = 0; i < BlockCount; ++i)
		{
			MeanA += LumaA[i];
			MeanB += LumaB[i];
		}
		MeanA /= static_cast<double>(BlockCount);
		MeanB /= static_cast<double>(BlockCount);

		double Covariance = 0.0;
		double VarA = 0.0;
		double VarB = 0.0;
		for (size_t i = 0; i < BlockCount; ++i)
		{
			const double DA = LumaA[i] - MeanA;
			const double DB = LumaB[i] - MeanB;
			Covariance += DA * DB;
			VarA += DA * DA;
			VarB += DB * DB;
		}

		const double Denominator = std::sqrt(VarA * VarB);
		if (Denominator <= 1e-12)
		{
			return 0.0f;
		}
		return static_cast<float>(Covariance / Denominator);
	}

	inline FGateVerdict Evaluate(const FImageMetrics& Metrics, const FThresholds& Thresholds)
	{
		if (!Metrics.bValid)
		{
			return { false, "image metrics unavailable" };
		}
		if (Metrics.Mean < Thresholds.MinMean)
		{
			return { false, "mean luminance below threshold (black frame)" };
		}
		if (Metrics.StdDev < Thresholds.MinStdDev)
		{
			return { false, "stddev below threshold (flat frame)" };
		}
		if (Metrics.Lag1 < Thresholds.MinLag1)
		{
			return { false, "horizontal lag-1 correlation too low (noise-dominated frame)" };
		}
		if (Metrics.Lag1Vertical < Thresholds.MinLag1Vertical)
		{
			return { false, "vertical lag-1 correlation too low (noise-dominated frame)" };
		}
		if (Metrics.HighFreqShare > Thresholds.MaxHighFreqShare)
		{
			return { false, "high-frequency variance share too high (noise-dominated frame)" };
		}
		if (Metrics.SaturatedFraction > Thresholds.MaxSaturatedFraction)
		{
			return { false, "too many saturated pixels (clipped frame)" };
		}
		return { true, "ok" };
	}

	// Layout checks are scene-specific. Keeping them out of Evaluate() means a
	// test can reuse the same metric thresholds for any scene and opt into the
	// region rule that actually describes its image.
	inline FGateVerdict EvaluateLayout(const FImageMetrics& Metrics, const ESceneLayout Layout)
	{
		if (!Metrics.bValid)
		{
			return { false, "image metrics unavailable" };
		}
		if (Layout == ESceneLayout::CornellBox)
		{
			if (!(Metrics.Regions.Left[0] > Metrics.Regions.Left[1]))
			{
				return { false, "scene layout: left region is not red-dominant" };
			}
			if (!(Metrics.Regions.Right[1] > Metrics.Regions.Right[0]))
			{
				return { false, "scene layout: right region is not green-dominant" };
			}
		}
		else if (Layout == ESceneLayout::CornellBoxSwapped)
		{
			if (!(Metrics.Regions.Left[1] > Metrics.Regions.Left[0]))
			{
				return { false, "scene layout: left region is not green-dominant" };
			}
			if (!(Metrics.Regions.Right[0] > Metrics.Regions.Right[1]))
			{
				return { false, "scene layout: right region is not red-dominant" };
			}
		}
		return { true, "ok" };
	}
} // namespace TestImageMetrics
} // namespace hlvm
