#include "Image/FRenderScorecard.h"
#include "Core/Log.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>

DECLARE_LOG_CATEGORY(LogRenderEvidence)

namespace hlvm
{
namespace RenderEvidence
{
	namespace
	{
		float Luma(const float R, const float G, const float B)
		{
			return 0.2126f * R + 0.7152f * G + 0.0722f * B;
		}

		float ComputeSSIM(const std::vector<float>& LumaA, const std::vector<float>& LumaB,
			const TUINT32 Width, const TUINT32 Height)
		{
			constexpr TUINT32 Window = 8;
			constexpr TUINT32 Stride = 4;
			constexpr double C1 = 0.01 * 0.01;
			constexpr double C2 = 0.03 * 0.03;

			const TUINT32 ActualWindowX = std::min(Window, Width);
			const TUINT32 ActualWindowY = std::min(Window, Height);
			const TUINT32 ActualStrideX = std::min(Stride, ActualWindowX);
			const TUINT32 ActualStrideY = std::min(Stride, ActualWindowY);

			double Total = 0.0;
			std::size_t WindowCount = 0;

			for (TUINT32 BaseY = 0; BaseY + ActualWindowY <= Height; BaseY += ActualStrideY)
			{
				for (TUINT32 BaseX = 0; BaseX + ActualWindowX <= Width; BaseX += ActualStrideX)
				{
					double SumA = 0.0;
					double SumB = 0.0;
					double SumAA = 0.0;
					double SumBB = 0.0;
					double SumAB = 0.0;

					for (TUINT32 Y = 0; Y < ActualWindowY; ++Y)
					{
						const std::size_t Row = static_cast<std::size_t>(BaseY + Y) * Width;
						for (TUINT32 X = 0; X < ActualWindowX; ++X)
						{
							const std::size_t Index = Row + BaseX + X;
							const double A = static_cast<double>(LumaA[Index]);
							const double B = static_cast<double>(LumaB[Index]);
							SumA += A;
							SumB += B;
							SumAA += A * A;
							SumBB += B * B;
							SumAB += A * B;
						}
					}

					const double Count = static_cast<double>(ActualWindowX) * static_cast<double>(ActualWindowY);
					const double MeanA = SumA / Count;
					const double MeanB = SumB / Count;
					const double VarianceA = std::max(SumAA / Count - MeanA * MeanA, 0.0);
					const double VarianceB = std::max(SumBB / Count - MeanB * MeanB, 0.0);
					const double Covariance = SumAB / Count - MeanA * MeanB;

					const double Numerator = (2.0 * MeanA * MeanB + C1) * (2.0 * Covariance + C2);
					const double Denominator = (MeanA * MeanA + MeanB * MeanB + C1) * (VarianceA + VarianceB + C2);
					Total += Denominator > 1e-12 ? Numerator / Denominator : 1.0;
					++WindowCount;
				}
			}

			if (WindowCount == 0)
			{
				return 0.0f;
			}
			return static_cast<float>(Total / static_cast<double>(WindowCount));
		}
	} // namespace

	FScorecardMetrics FRenderScorecard::Compute(
		const FPassImage& Baseline,
		const FPassImage& Candidate)
	{
		FScorecardMetrics Metrics;

		if (!Baseline.IsValid() || !Candidate.IsValid()
			|| Baseline.Width != Candidate.Width
			|| Baseline.Height != Candidate.Height)
		{
			return Metrics;
		}

		const TUINT32 Width = Baseline.Width;
		const TUINT32 Height = Baseline.Height;
		const std::size_t PixelCount = static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height);

		std::vector<float> LumaA(PixelCount);
		std::vector<float> LumaB(PixelCount);

		double SumSquaredError = 0.0;
		double SumSquaredColorDifference = 0.0;

		for (std::size_t Index = 0; Index < PixelCount; ++Index)
		{
			const std::size_t BaseIndex = Index * 4u;
			const float AR = Baseline.RGBA[BaseIndex + 0];
			const float AG = Baseline.RGBA[BaseIndex + 1];
			const float AB = Baseline.RGBA[BaseIndex + 2];
			const float BR = Candidate.RGBA[BaseIndex + 0];
			const float BG = Candidate.RGBA[BaseIndex + 1];
			const float BB = Candidate.RGBA[BaseIndex + 2];

			LumaA[Index] = Luma(AR, AG, AB);
			LumaB[Index] = Luma(BR, BG, BB);

			const double DeltaR = static_cast<double>(AR) - static_cast<double>(BR);
			const double DeltaG = static_cast<double>(AG) - static_cast<double>(BG);
			const double DeltaB = static_cast<double>(AB) - static_cast<double>(BB);
			SumSquaredError += DeltaR * DeltaR + DeltaG * DeltaG + DeltaB * DeltaB;
			SumSquaredColorDifference += (DeltaR * DeltaR + DeltaG * DeltaG + DeltaB * DeltaB) / 3.0;
		}

		const double PixelCountDouble = static_cast<double>(PixelCount);
		const double MeanSquaredError = SumSquaredError / (PixelCountDouble * 3.0);
		const double RootMeanSquaredColorDifference = std::sqrt(SumSquaredColorDifference / PixelCountDouble);

		Metrics.SSIM = ComputeSSIM(LumaA, LumaB, Width, Height);
		Metrics.PSNRDb = MeanSquaredError <= 1e-12
			? 999.0f
			: static_cast<float>(10.0 * std::log10(1.0 / MeanSquaredError));
		Metrics.Perceptual = static_cast<float>(std::clamp(1.0 - RootMeanSquaredColorDifference, 0.0, 1.0));
		Metrics.bValid = true;
		return Metrics;
	}

	FScorecardVerdict FRenderScorecard::Evaluate(
		const FScorecardMetrics& Metrics,
		const FScorecardThresholds& Thresholds)
	{
		FScorecardVerdict Verdict;
		Verdict.Metrics = Metrics;
		Verdict.Thresholds = Thresholds;

		if (!Metrics.bValid)
		{
			Verdict.bPass = false;
			Verdict.Reason = "scorecard metrics unavailable";
			return Verdict;
		}
		if (Metrics.SSIM < Thresholds.MinSSIM)
		{
			Verdict.bPass = false;
			Verdict.Reason = "SSIM below threshold";
			return Verdict;
		}
		if (Metrics.PSNRDb < Thresholds.MinPSNRDb)
		{
			Verdict.bPass = false;
			Verdict.Reason = "PSNR below threshold";
			return Verdict;
		}
		if (Metrics.Perceptual < Thresholds.MinPerceptual)
		{
			Verdict.bPass = false;
			Verdict.Reason = "perceptual similarity below threshold";
			return Verdict;
		}

		Verdict.bPass = true;
		Verdict.Reason = "ok";
		return Verdict;
	}

	bool FRenderScorecard::WriteReport(
		const FString& Path,
		const FString& Label,
		const FScorecardVerdict& Verdict)
	{
		if (!Verdict.Metrics.bValid)
		{
			return false;
		}

		std::ofstream Stream(std::string(Path.ToCharCStr()).c_str(), std::ios::out | std::ios::trunc);
		if (!Stream.is_open())
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Scorecard: cannot open report {}"), Path);
			return false;
		}

		Stream << "{\n";
		Stream << "  \"schema\": \"hlvm.render-scorecard/1\",\n";
		Stream << "  \"label\": \"" << std::string(Label.ToCharCStr()) << "\",\n";
		Stream << "  \"level\": \"L4\",\n";
		Stream << "  \"passed\": " << (Verdict.bPass ? "true" : "false") << ",\n";
		Stream << "  \"reason\": \"" << Verdict.Reason << "\",\n";
		Stream << "  \"metrics\": {\n";
		Stream << "    \"ssim\": " << std::fixed << std::setprecision(6) << Verdict.Metrics.SSIM << ",\n";
		Stream << "    \"psnr_db\": " << std::fixed << std::setprecision(3) << Verdict.Metrics.PSNRDb << ",\n";
		Stream << "    \"perceptual\": " << std::fixed << std::setprecision(6) << Verdict.Metrics.Perceptual << "\n";
		Stream << "  },\n";
		Stream << "  \"thresholds\": {\n";
		Stream << "    \"min_ssim\": " << std::fixed << std::setprecision(6) << Verdict.Thresholds.MinSSIM << ",\n";
		Stream << "    \"min_psnr_db\": " << std::fixed << std::setprecision(3) << Verdict.Thresholds.MinPSNRDb << ",\n";
		Stream << "    \"min_perceptual\": " << std::fixed << std::setprecision(6) << Verdict.Thresholds.MinPerceptual << "\n";
		Stream << "  }\n";
		Stream << "}\n";
		return Stream.good();
	}
} // namespace RenderEvidence
} // namespace hlvm
