#include "Image/FPassABDiff.h"
#include "Image/FImageDump.h"
#include "Core/Log.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <string>

DECLARE_LOG_CATEGORY(LogRenderEvidence)

namespace hlvm
{
namespace RenderEvidence
{
	namespace
	{
		const char* const kRegionNames[9] = {
			"top-left", "top-center", "top-right",
			"middle-left", "center", "middle-right",
			"bottom-left", "bottom-center", "bottom-right"
		};

		const FPassImage* FindImage(const std::vector<FPassImage>& Images, const FString& Name)
		{
			for (const FPassImage& Image : Images)
			{
				if (Image.Name == Name)
				{
					return &Image;
				}
			}
			return nullptr;
		}

		std::string EscapeJson(const FString& Value)
		{
			std::string Escaped;
			Escaped.reserve(Value.size());
			for (const TCHAR Character : Value)
			{
				const char Narrow = static_cast<char>(Character);
				if (Narrow == '"' || Narrow == '\\')
				{
					Escaped.push_back('\\');
					Escaped.push_back(Narrow);
				}
				else if (Narrow == '\n')
				{
					Escaped += "\\n";
				}
				else
				{
					Escaped.push_back(Narrow);
				}
			}
			return Escaped;
		}
	} // namespace

	bool FPassABDiff::Compute(
		const std::vector<FPassImage>& Baseline,
		const std::vector<FPassImage>& Candidate,
		const FABDiffOptions& Options,
		FABDiffReport& Out)
	{
		Out = FABDiffReport{};

		if (Baseline.empty() || Baseline.size() != Candidate.size())
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("A/B diff: pass sets are empty or have different sizes"));
			return false;
		}

		for (const FPassImage& BaselineImage : Baseline)
		{
			const FPassImage* CandidateImage = FindImage(Candidate, BaselineImage.Name);
			if (CandidateImage == nullptr)
			{
				HLVM_LOG(LogRenderEvidence, err, TXT("A/B diff: candidate is missing pass {}"), BaselineImage.Name);
				return false;
			}
			if (!BaselineImage.IsValid() || !CandidateImage->IsValid()
				|| BaselineImage.Width != CandidateImage->Width
				|| BaselineImage.Height != CandidateImage->Height)
			{
				HLVM_LOG(LogRenderEvidence, err, TXT("A/B diff: pass {} has invalid or mismatched images"), BaselineImage.Name);
				return false;
			}

			const TUINT32 Width = BaselineImage.Width;
			const TUINT32 Height = BaselineImage.Height;
			const std::size_t PixelCount = static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height);

			FPassDiff Pass;
			Pass.PassName = BaselineImage.Name;
			Pass.Regions.resize(9);
			for (TUINT32 Region = 0; Region < 9; ++Region)
			{
				Pass.Regions[Region].Name = FString(kRegionNames[Region]);
			}

			std::size_t ChangedPixels = 0;
			double SumAbsDiff = 0.0;
			float MaxAbsDiff = 0.0f;

			std::size_t RegionPixels[9] = {};
			std::size_t RegionChanged[9] = {};
			double RegionAbsDiff[9] = {};

			for (TUINT32 Y = 0; Y < Height; ++Y)
			{
				const TUINT32 RegionRow = (Y * 3u) / Height;
				for (TUINT32 X = 0; X < Width; ++X)
				{
					const std::size_t PixelIndex = static_cast<std::size_t>(Y) * Width + X;
					const std::size_t BaseIndex = PixelIndex * 4u;

					const float DeltaR = std::fabs(BaselineImage.RGBA[BaseIndex + 0] - CandidateImage->RGBA[BaseIndex + 0]);
					const float DeltaG = std::fabs(BaselineImage.RGBA[BaseIndex + 1] - CandidateImage->RGBA[BaseIndex + 1]);
					const float DeltaB = std::fabs(BaselineImage.RGBA[BaseIndex + 2] - CandidateImage->RGBA[BaseIndex + 2]);
					const float PixelMax = std::max({ DeltaR, DeltaG, DeltaB });
					const float PixelMean = (DeltaR + DeltaG + DeltaB) / 3.0f;

					if (PixelMax > MaxAbsDiff)
					{
						MaxAbsDiff = PixelMax;
					}
					SumAbsDiff += static_cast<double>(PixelMean);

					const TUINT32 RegionColumn = (X * 3u) / Width;
					const TUINT32 Region = RegionRow * 3u + RegionColumn;
					++RegionPixels[Region];
					RegionAbsDiff[Region] += static_cast<double>(PixelMean);

					if (PixelMax > Options.PixelDiffThreshold)
					{
						++ChangedPixels;
						++RegionChanged[Region];
					}
				}
			}

			Pass.ChangedFraction = static_cast<float>(static_cast<double>(ChangedPixels) / static_cast<double>(PixelCount));
			Pass.MeanAbsDiff = static_cast<float>(SumAbsDiff / static_cast<double>(PixelCount));
			Pass.MaxAbsDiff = MaxAbsDiff;
			Pass.bChanged = Pass.ChangedFraction >= Options.PassChangedFraction;

			for (TUINT32 Region = 0; Region < 9; ++Region)
			{
				FRegionDiff& RegionDiff = Pass.Regions[Region];
				if (RegionPixels[Region] > 0)
				{
					RegionDiff.ChangedFraction = static_cast<float>(
						static_cast<double>(RegionChanged[Region]) / static_cast<double>(RegionPixels[Region]));
					RegionDiff.MeanAbsDiff = static_cast<float>(
						RegionAbsDiff[Region] / static_cast<double>(RegionPixels[Region]));
				}
				RegionDiff.bChanged = RegionDiff.ChangedFraction >= Options.RegionChangedFraction
					&& RegionDiff.MeanAbsDiff >= Options.RegionMeanAbsDiff;
			}

			if (Pass.bChanged)
			{
				Out.ChangedPasses.push_back(Pass.PassName);
			}
			Out.Passes.push_back(Pass);
		}

		Out.bValid = true;
		return true;
	}

	bool FPassABDiff::WriteReport(const FString& Path, const FABDiffReport& Report)
	{
		if (!Report.bValid)
		{
			return false;
		}

		std::ofstream Stream(std::string(Path.ToCharCStr()).c_str(), std::ios::out | std::ios::trunc);
		if (!Stream.is_open())
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("A/B diff: cannot open report {}"), Path);
			return false;
		}

		Stream << "{\n";
		Stream << "  \"schema\": \"hlvm.render-ab-diff/1\",\n";
		Stream << "  \"changed_passes\": [";
		for (std::size_t Index = 0; Index < Report.ChangedPasses.size(); ++Index)
		{
			if (Index > 0)
			{
				Stream << ", ";
			}
			Stream << '"' << EscapeJson(Report.ChangedPasses[Index]) << '"';
		}
		Stream << "],\n";
		Stream << "  \"passes\": [\n";

		for (std::size_t PassIndex = 0; PassIndex < Report.Passes.size(); ++PassIndex)
		{
			const FPassDiff& Pass = Report.Passes[PassIndex];
			Stream << "    {\n";
			Stream << "      \"name\": \"" << EscapeJson(Pass.PassName) << "\",\n";
			Stream << "      \"changed\": " << (Pass.bChanged ? "true" : "false") << ",\n";
			Stream << "      \"changed_fraction\": " << std::fixed << std::setprecision(6) << Pass.ChangedFraction << ",\n";
			Stream << "      \"mean_abs_diff\": " << std::fixed << std::setprecision(6) << Pass.MeanAbsDiff << ",\n";
			Stream << "      \"max_abs_diff\": " << std::fixed << std::setprecision(6) << Pass.MaxAbsDiff << ",\n";
			Stream << "      \"regions\": [";
			bool bFirstRegion = true;
			for (const FRegionDiff& Region : Pass.Regions)
			{
				if (!Region.bChanged)
				{
					continue;
				}
				if (!bFirstRegion)
				{
					Stream << ", ";
				}
				bFirstRegion = false;
				Stream << "{\"name\": \"" << EscapeJson(Region.Name) << "\", "
					<< "\"changed_fraction\": " << std::fixed << std::setprecision(6) << Region.ChangedFraction << ", "
					<< "\"mean_abs_diff\": " << std::fixed << std::setprecision(6) << Region.MeanAbsDiff << "}";
			}
			Stream << "]\n";
			Stream << "    }" << (PassIndex + 1u < Report.Passes.size() ? "," : "") << "\n";
		}

		Stream << "  ]\n";
		Stream << "}\n";
		return Stream.good();
	}

	bool FPassABDiff::WriteDiffImage(
		const FString& Path,
		const FPassImage& Baseline,
		const FPassImage& Candidate)
	{
		if (!Baseline.IsValid() || !Candidate.IsValid()
			|| Baseline.Width != Candidate.Width
			|| Baseline.Height != Candidate.Height)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("A/B diff: cannot write diff image for invalid inputs"));
			return false;
		}

		const std::size_t PixelCount = static_cast<std::size_t>(Baseline.Width) * Baseline.Height;
		std::vector<float> Heat(PixelCount * 4u, 0.0f);
		for (std::size_t Index = 0; Index < PixelCount; ++Index)
		{
			const std::size_t BaseIndex = Index * 4u;
			const float DeltaR = std::fabs(Baseline.RGBA[BaseIndex + 0] - Candidate.RGBA[BaseIndex + 0]);
			const float DeltaG = std::fabs(Baseline.RGBA[BaseIndex + 1] - Candidate.RGBA[BaseIndex + 1]);
			const float DeltaB = std::fabs(Baseline.RGBA[BaseIndex + 2] - Candidate.RGBA[BaseIndex + 2]);
			const float Magnitude = std::clamp(std::max({ DeltaR, DeltaG, DeltaB }) * 6.0f, 0.0f, 1.0f);

			Heat[BaseIndex + 0] = Magnitude;
			Heat[BaseIndex + 1] = Magnitude * 0.25f;
			Heat[BaseIndex + 2] = 0.0f;
			Heat[BaseIndex + 3] = 1.0f;
		}

		return FImageDump::DumpToPNG(
			Path,
			static_cast<int>(Baseline.Width),
			static_cast<int>(Baseline.Height),
			Heat.data());
	}
} // namespace RenderEvidence
} // namespace hlvm
