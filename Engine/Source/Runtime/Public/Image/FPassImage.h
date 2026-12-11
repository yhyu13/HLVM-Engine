#pragma once

#include "Core/String.h"
#include "Platform/PlatformDefinition.h"

#include <cstddef>
#include <vector>

namespace hlvm
{
namespace RenderEvidence
{
	/**
	 * One CPU-side RGBA8-in-float image produced by a render pass.
	 *
	 * `RGBA` is Width * Height * 4 floats in [0, 1] (alpha included). The
	 * structure is intentionally plain data so the same image can be dumped to
	 * PNG, diffed, scored, and asserted in tests without a GPU dependency.
	 */
	struct FPassImage
	{
		FString Name;
		TUINT32 Width = 0;
		TUINT32 Height = 0;
		std::vector<float> RGBA;
		bool bValid = false;

		bool IsValid() const
		{
			return bValid
				&& Width > 0
				&& Height > 0
				&& RGBA.size() == static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height) * 4u;
		}
	};
} // namespace RenderEvidence
} // namespace hlvm
