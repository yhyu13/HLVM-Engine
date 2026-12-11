#pragma once

#include "Core/String.h"

#include <vector>

namespace hlvm
{
namespace RenderEvidence
{
	/**
	 * Resolve the directory for render-evidence artifacts.
	 *
	 * `HLVM_DUMP_DIR` (set by `Build.sh --DumpDir=...`) wins so dumps stay
	 * outside the repository. Otherwise a temporary directory is used.
	 * The directory is created if needed.
	 */
	FString ResolveEvidenceDir(const FString& TestName);

	/** Join the evidence directory and a file name. */
	FString ArtifactPath(const FString& Directory, const FString& FileName);

	/**
	 * Write `<TestName>_evidence.json` with the explicit L4 statement, the GPU
	 * name, metric lines, and artifact paths. Returns the manifest path, or an
	 * empty string when writing failed.
	 */
	FString WriteEvidenceManifest(
		const FString& Directory,
		const FString& TestName,
		const FString& GpuName,
		const std::vector<FString>& MetricLines,
		const std::vector<FString>& ArtifactPaths);
} // namespace RenderEvidence
} // namespace hlvm
