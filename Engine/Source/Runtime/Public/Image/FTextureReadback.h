#pragma once

#include "Image/FPassImage.h"

#include <nvrhi/nvrhi.h>

namespace hlvm
{
namespace RenderEvidence
{
	/**
	 * CPU readback helpers for render-evidence tests.
	 *
	 * Each call owns one command list and blocks until the copy is complete, so
	 * callers must not have another command list open. This is intentionally
	 * simple: evidence runs are not on the frame-time critical path.
	 */
	class FTextureReadback
	{
	public:
		/** Read an RGBA color texture into a normalized float image. */
		static bool ReadColor(
			nvrhi::IDevice* Device,
			nvrhi::ITexture* Texture,
			FPassImage& Out,
			const FString& Name);

		/**
		 * Read a D32 depth texture into a grayscale image.
		 * Depth is linearized with the supplied near/far planes and normalized so
		 * near geometry is bright and the far-plane clear is black. This is a
		 * debug visualization, not a raw depth buffer.
		 */
		static bool ReadDepth(
			nvrhi::IDevice* Device,
			nvrhi::ITexture* Texture,
			FPassImage& Out,
			const FString& Name,
			float NearPlane = 0.1f,
			float FarPlane = 100.0f);

		/** Extract one channel (0=R, 1=G, 2=B, 3=A) to a grayscale image. */
		static bool ExtractChannel(
			const FPassImage& Source,
			TUINT32 Channel,
			FPassImage& Out,
			const FString& Name);

	private:
		static bool CopyToStaging(
			nvrhi::IDevice* Device,
			nvrhi::ITexture* Texture,
			nvrhi::StagingTextureHandle& OutStaging);
	};
} // namespace RenderEvidence
} // namespace hlvm
