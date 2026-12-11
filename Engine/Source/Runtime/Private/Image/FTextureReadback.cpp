#include "Image/FTextureReadback.h"
#include "Core/Log.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

DECLARE_LOG_CATEGORY(LogRenderEvidence)

namespace hlvm
{
namespace RenderEvidence
{
	namespace
	{
		float HalfToFloat(const uint16_t Half)
		{
			const uint32_t Sign = (Half >> 15) & 0x1u;
			const uint32_t Exponent = (Half >> 10) & 0x1Fu;
			const uint32_t Mantissa = Half & 0x3FFu;

			if (Exponent == 0u)
			{
				if (Mantissa == 0u)
				{
					return Sign != 0u ? -0.0f : 0.0f;
				}
				const float Value = static_cast<float>(Mantissa) / 1024.0f * 0.00006103515625f;
				return Sign != 0u ? -Value : Value;
			}
			if (Exponent == 31u)
			{
				return Mantissa == 0u ? (Sign != 0u ? -1e18f : 1e18f) : 0.0f;
			}

			const float Value = (1.0f + static_cast<float>(Mantissa) / 1024.0f)
				* std::exp2(static_cast<float>(Exponent) - 15.0f);
			return Sign != 0u ? -Value : Value;
		}
	} // namespace

	bool FTextureReadback::CopyToStaging(
		nvrhi::IDevice* Device,
		nvrhi::ITexture* Texture,
		nvrhi::StagingTextureHandle& OutStaging)
	{
		if (Device == nullptr || Texture == nullptr)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Texture readback: null device or texture"));
			return false;
		}

		const nvrhi::TextureDesc SourceDesc = Texture->getDesc();
		nvrhi::TextureDesc StagingDesc = SourceDesc;
		StagingDesc.isRenderTarget = false;
		StagingDesc.isUAV = false;
		StagingDesc.initialState = nvrhi::ResourceStates::CopyDest;
		StagingDesc.keepInitialState = false;

		OutStaging = Device->createStagingTexture(StagingDesc, nvrhi::CpuAccessMode::Read);
		if (!OutStaging)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Texture readback: failed to create staging texture"));
			return false;
		}

		nvrhi::TextureSlice Slice = {};
		Slice.width = SourceDesc.width;
		Slice.height = SourceDesc.height;
		Slice.depth = 1;

		nvrhi::CommandListHandle CommandList = Device->createCommandList();
		CommandList->open();
		CommandList->copyTexture(OutStaging, Slice, Texture, Slice);
		CommandList->close();
		Device->executeCommandList(CommandList);
		Device->waitForIdle();
		return true;
	}

	bool FTextureReadback::ReadColor(
		nvrhi::IDevice* Device,
		nvrhi::ITexture* Texture,
		FPassImage& Out,
		const FString& Name)
	{
		Out = FPassImage{};
		Out.Name = Name;

		if (Device == nullptr || Texture == nullptr)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Color readback: null device or texture"));
			return false;
		}

		const nvrhi::TextureDesc Desc = Texture->getDesc();
		if (Desc.width == 0 || Desc.height == 0)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Color readback: empty texture"));
			return false;
		}

		nvrhi::StagingTextureHandle Staging;
		if (!CopyToStaging(Device, Texture, Staging))
		{
			return false;
		}

		nvrhi::TextureSlice Slice = {};
		Slice.width = Desc.width;
		Slice.height = Desc.height;
		Slice.depth = 1;

		std::size_t RowPitch = 0;
		void* Mapped = Device->mapStagingTexture(Staging, Slice, nvrhi::CpuAccessMode::Read, &RowPitch);
		if (Mapped == nullptr)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Color readback: failed to map staging texture"));
			return false;
		}

		const TUINT32 Width = Desc.width;
		const TUINT32 Height = Desc.height;
		Out.Width = Width;
		Out.Height = Height;
		Out.RGBA.assign(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height) * 4u, 0.0f);

		const uint8_t* Base = static_cast<const uint8_t*>(Mapped);
		bool bSupported = true;

		for (TUINT32 Y = 0; Y < Height; ++Y)
		{
			const uint8_t* Row = Base + static_cast<std::size_t>(Y) * RowPitch;
			for (TUINT32 X = 0; X < Width; ++X)
			{
				const std::size_t Dst = (static_cast<std::size_t>(Y) * Width + X) * 4u;
				if (Desc.format == nvrhi::Format::RGBA16_FLOAT)
				{
					const uint16_t* Pixel = reinterpret_cast<const uint16_t*>(Row + static_cast<std::size_t>(X) * 8u);
					Out.RGBA[Dst + 0] = HalfToFloat(Pixel[0]);
					Out.RGBA[Dst + 1] = HalfToFloat(Pixel[1]);
					Out.RGBA[Dst + 2] = HalfToFloat(Pixel[2]);
					Out.RGBA[Dst + 3] = HalfToFloat(Pixel[3]);
				}
				else if (Desc.format == nvrhi::Format::RGBA32_FLOAT)
				{
					const float* Pixel = reinterpret_cast<const float*>(Row + static_cast<std::size_t>(X) * 16u);
					Out.RGBA[Dst + 0] = Pixel[0];
					Out.RGBA[Dst + 1] = Pixel[1];
					Out.RGBA[Dst + 2] = Pixel[2];
					Out.RGBA[Dst + 3] = Pixel[3];
				}
				else if (Desc.format == nvrhi::Format::RGBA8_UNORM)
				{
					const uint8_t* Pixel = Row + static_cast<std::size_t>(X) * 4u;
					Out.RGBA[Dst + 0] = static_cast<float>(Pixel[0]) / 255.0f;
					Out.RGBA[Dst + 1] = static_cast<float>(Pixel[1]) / 255.0f;
					Out.RGBA[Dst + 2] = static_cast<float>(Pixel[2]) / 255.0f;
					Out.RGBA[Dst + 3] = static_cast<float>(Pixel[3]) / 255.0f;
				}
				else
				{
					bSupported = false;
					break;
				}
			}
			if (!bSupported)
			{
				break;
			}
		}

		Device->unmapStagingTexture(Staging);

		if (!bSupported)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Color readback: unsupported texture format"));
			return false;
		}

		Out.bValid = true;
		return true;
	}

	bool FTextureReadback::ReadDepth(
		nvrhi::IDevice* Device,
		nvrhi::ITexture* Texture,
		FPassImage& Out,
		const FString& Name,
		float NearPlane,
		float FarPlane)
	{
		Out = FPassImage{};
		Out.Name = Name;

		if (Device == nullptr || Texture == nullptr)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Depth readback: null device or texture"));
			return false;
		}

		const nvrhi::TextureDesc Desc = Texture->getDesc();
		if (Desc.format != nvrhi::Format::D32)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Depth readback: only D32 is supported"));
			return false;
		}

		nvrhi::StagingTextureHandle Staging;
		if (!CopyToStaging(Device, Texture, Staging))
		{
			return false;
		}

		nvrhi::TextureSlice Slice = {};
		Slice.width = Desc.width;
		Slice.height = Desc.height;
		Slice.depth = 1;

		std::size_t RowPitch = 0;
		void* Mapped = Device->mapStagingTexture(Staging, Slice, nvrhi::CpuAccessMode::Read, &RowPitch);
		if (Mapped == nullptr)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Depth readback: failed to map staging texture"));
			return false;
		}

		const TUINT32 Width = Desc.width;
		const TUINT32 Height = Desc.height;
		Out.Width = Width;
		Out.Height = Height;
		Out.RGBA.assign(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height) * 4u, 0.0f);

		const uint8_t* Base = static_cast<const uint8_t*>(Mapped);
		for (TUINT32 Y = 0; Y < Height; ++Y)
		{
			const float* Row = reinterpret_cast<const float*>(Base + static_cast<std::size_t>(Y) * RowPitch);
			for (TUINT32 X = 0; X < Width; ++X)
			{
				const float Ndc = std::clamp(Row[X], 0.0f, 1.0f);
				// Invert the LH ZO projection: NDC 0 is the near plane, 1 is far.
				const float EyeDepth = (FarPlane * NearPlane)
					/ (FarPlane - Ndc * (FarPlane - NearPlane));
				const float Normalized = std::clamp(
					(EyeDepth - NearPlane) / (FarPlane - NearPlane), 0.0f, 1.0f);
				const float Value = 1.0f - Normalized;
				const std::size_t Dst = (static_cast<std::size_t>(Y) * Width + X) * 4u;
				Out.RGBA[Dst + 0] = Value;
				Out.RGBA[Dst + 1] = Value;
				Out.RGBA[Dst + 2] = Value;
				Out.RGBA[Dst + 3] = 1.0f;
			}
		}

		Device->unmapStagingTexture(Staging);
		Out.bValid = true;
		return true;
	}

	bool FTextureReadback::ExtractChannel(
		const FPassImage& Source,
		TUINT32 Channel,
		FPassImage& Out,
		const FString& Name)
	{
		Out = FPassImage{};
		Out.Name = Name;

		if (!Source.IsValid() || Channel > 3u)
		{
			HLVM_LOG(LogRenderEvidence, err, TXT("Channel extract: invalid source image or channel"));
			return false;
		}

		Out.Width = Source.Width;
		Out.Height = Source.Height;
		Out.RGBA.assign(Source.RGBA.size(), 0.0f);

		const std::size_t PixelCount = static_cast<std::size_t>(Source.Width) * Source.Height;
		for (std::size_t Index = 0; Index < PixelCount; ++Index)
		{
			const float Value = std::clamp(Source.RGBA[Index * 4u + Channel], 0.0f, 1.0f);
			Out.RGBA[Index * 4u + 0] = Value;
			Out.RGBA[Index * 4u + 1] = Value;
			Out.RGBA[Index * 4u + 2] = Value;
			Out.RGBA[Index * 4u + 3] = 1.0f;
		}

		Out.bValid = true;
		return true;
	}
} // namespace RenderEvidence
} // namespace hlvm
