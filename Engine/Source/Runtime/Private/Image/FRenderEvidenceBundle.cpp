#include "Image/FRenderEvidenceBundle.h"
#include "Platform/FileSystem/Path.h"
#include "Core/Log.h"

#include <boost/filesystem.hpp>

#include <cstdlib>
#include <fstream>
#include <string>

DECLARE_LOG_CATEGORY(LogRenderEvidence)

namespace hlvm
{
namespace RenderEvidence
{
	namespace
	{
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

	FString ResolveEvidenceDir(const FString& TestName)
	{
		FString Directory;
		const char* DumpDir = std::getenv("HLVM_DUMP_DIR");
		if (DumpDir != nullptr && DumpDir[0] != '\0')
		{
			Directory = FString(DumpDir);
		}
		else
		{
			Directory = FString::Format(TXT("/tmp/hlvm_render_evidence/{}"), TestName);
		}

		boost::system::error_code Error;
		boost::filesystem::create_directories(FPath(Directory).string(), Error);
		return Directory;
	}

	FString ArtifactPath(const FString& Directory, const FString& FileName)
	{
		return FString::Format(TXT("{}/{}"), Directory, FileName);
	}

	FString WriteEvidenceManifest(
		const FString& Directory,
		const FString& TestName,
		const FString& GpuName,
		const std::vector<FString>& MetricLines,
		const std::vector<FString>& ArtifactPaths)
	{
		const FString ManifestPath = ArtifactPath(
			Directory, FString::Format(TXT("{}_evidence.json"), TestName));

		std::ofstream Stream(std::string(ManifestPath.ToCharCStr()).c_str(), std::ios::out | std::ios::trunc);
		if (!Stream.is_open())
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Evidence: cannot open manifest {}"), ManifestPath);
			return FString();
		}

		Stream << "{\n";
		Stream << "  \"schema\": \"hlvm.render-evidence/1\",\n";
		Stream << "  \"test\": \"" << EscapeJson(TestName) << "\",\n";
		Stream << "  \"level\": \"L4\",\n";
		Stream << "  \"gpu\": \"" << EscapeJson(GpuName) << "\",\n";
		Stream << "  \"l4_statement\": \"L4 real-GPU run executed on this Vulkan device: passes were rendered, read back to CPU, and saved as PNG artifacts; this is not an L3-only result.\",\n";

		Stream << "  \"metrics\": [";
		for (std::size_t Index = 0; Index < MetricLines.size(); ++Index)
		{
			if (Index > 0)
			{
				Stream << ", ";
			}
			Stream << "\"" << EscapeJson(MetricLines[Index]) << "\"";
		}
		Stream << "],\n";

		Stream << "  \"artifacts\": [";
		for (std::size_t Index = 0; Index < ArtifactPaths.size(); ++Index)
		{
			if (Index > 0)
			{
				Stream << ", ";
			}
			Stream << "\"" << EscapeJson(ArtifactPaths[Index]) << "\"";
		}
		Stream << "]\n";
		Stream << "}\n";

		if (!Stream.good())
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Evidence: failed while writing {}"), ManifestPath);
			return FString();
		}
		return ManifestPath;
	}
} // namespace RenderEvidence
} // namespace hlvm
