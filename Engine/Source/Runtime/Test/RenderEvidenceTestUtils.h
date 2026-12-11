#pragma once

#include "Test.h"
#include "Renderer/DeviceManager.h"
#include "Renderer/Deferred/FGBufferFillPass.h"
#include "Renderer/RHI/Object/Buffer.h"
#include "Renderer/Mesh/IMesh.h"
#include "Image/FRenderPassDumper.h"
#include "Image/FTextureReadback.h"

#include <nvrhi/nvrhi.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#if HLVM_VULKAN_RENDERER

namespace hlvm
{
namespace RenderEvidenceTest
{
	using RenderEvidence::FPassImage;
	using RenderEvidence::FTextureReadback;

	constexpr TUINT32 kWidth = 512;
	constexpr TUINT32 kHeight = 512;

	// Unit cube in FVertex layout (Position, Normal, UV, Tangent). One cube
	// centred in view is small enough that only the centre 3x3 region changes
	// when the albedo tint changes.
	static const FVertex CubeVertices[24] = {
		{ FVec3(-0.5f, -0.5f, 0.5f), FVec3(0, 0, 1), FVec2(0, 0), FVec3(1, 0, 0) },
		{ FVec3(0.5f, -0.5f, 0.5f), FVec3(0, 0, 1), FVec2(1, 0), FVec3(1, 0, 0) },
		{ FVec3(0.5f, 0.5f, 0.5f), FVec3(0, 0, 1), FVec2(1, 1), FVec3(1, 0, 0) },
		{ FVec3(-0.5f, 0.5f, 0.5f), FVec3(0, 0, 1), FVec2(0, 1), FVec3(1, 0, 0) },
		{ FVec3(0.5f, -0.5f, -0.5f), FVec3(0, 0, -1), FVec2(0, 0), FVec3(-1, 0, 0) },
		{ FVec3(-0.5f, -0.5f, -0.5f), FVec3(0, 0, -1), FVec2(1, 0), FVec3(-1, 0, 0) },
		{ FVec3(-0.5f, 0.5f, -0.5f), FVec3(0, 0, -1), FVec2(1, 1), FVec3(-1, 0, 0) },
		{ FVec3(0.5f, 0.5f, -0.5f), FVec3(0, 0, -1), FVec2(0, 1), FVec3(-1, 0, 0) },
		{ FVec3(-0.5f, 0.5f, -0.5f), FVec3(0, 1, 0), FVec2(0, 0), FVec3(1, 0, 0) },
		{ FVec3(0.5f, 0.5f, -0.5f), FVec3(0, 1, 0), FVec2(1, 0), FVec3(1, 0, 0) },
		{ FVec3(0.5f, 0.5f, 0.5f), FVec3(0, 1, 0), FVec2(1, 1), FVec3(1, 0, 0) },
		{ FVec3(-0.5f, 0.5f, 0.5f), FVec3(0, 1, 0), FVec2(0, 1), FVec3(1, 0, 0) },
		{ FVec3(-0.5f, -0.5f, 0.5f), FVec3(0, -1, 0), FVec2(0, 0), FVec3(1, 0, 0) },
		{ FVec3(0.5f, -0.5f, 0.5f), FVec3(0, -1, 0), FVec2(1, 0), FVec3(1, 0, 0) },
		{ FVec3(0.5f, -0.5f, -0.5f), FVec3(0, -1, 0), FVec2(1, 1), FVec3(1, 0, 0) },
		{ FVec3(-0.5f, -0.5f, -0.5f), FVec3(0, -1, 0), FVec2(0, 1), FVec3(1, 0, 0) },
		{ FVec3(0.5f, -0.5f, 0.5f), FVec3(1, 0, 0), FVec2(0, 0), FVec3(0, 0, -1) },
		{ FVec3(0.5f, 0.5f, 0.5f), FVec3(1, 0, 0), FVec2(1, 0), FVec3(0, 0, -1) },
		{ FVec3(0.5f, 0.5f, -0.5f), FVec3(1, 0, 0), FVec2(1, 1), FVec3(0, 0, -1) },
		{ FVec3(0.5f, -0.5f, -0.5f), FVec3(1, 0, 0), FVec2(0, 1), FVec3(0, 0, -1) },
		{ FVec3(-0.5f, -0.5f, -0.5f), FVec3(-1, 0, 0), FVec2(0, 0), FVec3(0, 0, 1) },
		{ FVec3(-0.5f, 0.5f, -0.5f), FVec3(-1, 0, 0), FVec2(1, 0), FVec3(0, 0, 1) },
		{ FVec3(-0.5f, 0.5f, 0.5f), FVec3(-1, 0, 0), FVec2(1, 1), FVec3(0, 0, 1) },
		{ FVec3(-0.5f, -0.5f, 0.5f), FVec3(-1, 0, 0), FVec2(0, 1), FVec3(0, 0, 1) },
	};

	static const uint32_t CubeIndices[36] = {
		0, 1, 2, 2, 3, 0,
		4, 5, 6, 6, 7, 4,
		8, 9, 10, 10, 11, 8,
		12, 13, 14, 14, 15, 12,
		16, 17, 18, 18, 19, 16,
		20, 21, 22, 22, 23, 20,
	};

	struct FContext
	{
		TUniquePtr<FDeviceManager> DeviceManager;
		nvrhi::IDevice* Device = nullptr;
		FGBufferFillPass GBuffer;
		TUniquePtr<FStaticVertexBuffer> VertexBuffer;
		TUniquePtr<FStaticIndexBuffer> IndexBuffer;
		nvrhi::TextureHandle WhiteTexture;
		nvrhi::TextureHandle BlueNormalTexture;
	};

	inline nvrhi::TextureHandle CreateSolidTexture(
		nvrhi::IDevice* Device,
		nvrhi::ICommandList* CommandList,
		uint8_t R,
		uint8_t G,
		uint8_t B,
		uint8_t A)
	{
		nvrhi::TextureDesc Desc;
		Desc.setWidth(1)
			.setHeight(1)
			.setFormat(nvrhi::Format::RGBA8_UNORM)
			.setIsUAV(false)
			.setInitialState(nvrhi::ResourceStates::ShaderResource)
			.setKeepInitialState(true);
		nvrhi::TextureHandle Texture = Device->createTexture(Desc);

		uint8_t Pixels[4] = { R, G, B, A };
		CommandList->writeTexture(Texture, 0, 0, Pixels, sizeof(Pixels));
		return Texture;
	}

	inline bool Initialize(FContext& Context, const char* WindowTitle)
	{
		IWindow::Properties WindowProps;
		WindowProps.Title = WindowTitle;
		WindowProps.Extent = { kWidth, kHeight };
		WindowProps.Resizable = false;
		WindowProps.VSync = IWindow::EVsync::Off;

		Context.DeviceManager = FDeviceManager::Create(nvrhi::GraphicsAPI::VULKAN);
		if (!Context.DeviceManager)
		{
			HLVM_LOG(LogTemp, err, TXT("Render evidence: failed to create DeviceManager"));
			return false;
		}

		FDeviceCreationParameters& DeviceParams =
			const_cast<FDeviceCreationParameters&>(Context.DeviceManager->GetDeviceParams());
		DeviceParams.BackBufferWidth = kWidth;
		DeviceParams.BackBufferHeight = kHeight;
		DeviceParams.SwapChainBufferCount = 2;
		DeviceParams.VSyncMode = 0;
		DeviceParams.bEnableDebugRuntime = HLVM_BUILD_DEBUG;
		DeviceParams.bEnableNVRHIValidationLayer = HLVM_BUILD_DEBUG;
		DeviceParams.bEnableRayTracingExtensions = false;

		if (!Context.DeviceManager->CreateWindowDeviceAndSwapChain(WindowProps))
		{
			HLVM_LOG(LogTemp, err, TXT("Render evidence: failed to create device and swapchain"));
			return false;
		}

		Context.Device = Context.DeviceManager->GetDevice();
		if (Context.Device == nullptr)
		{
			HLVM_LOG(LogTemp, err, TXT("Render evidence: failed to get NVRHI device"));
			return false;
		}

		nvrhi::CommandListParameters Parameters = {};
		Parameters.enableImmediateExecution = false;
		nvrhi::CommandListHandle CommandList = Context.Device->createCommandList(Parameters);
		CommandList->open();

		Context.VertexBuffer = TUniquePtr<FStaticVertexBuffer>(new FStaticVertexBuffer());
		Context.VertexBuffer->Initialize(
			CommandList.Get(), Context.Device, CubeVertices, sizeof(CubeVertices));

		Context.IndexBuffer = TUniquePtr<FStaticIndexBuffer>(new FStaticIndexBuffer());
		Context.IndexBuffer->Initialize(
			CommandList.Get(),
			Context.Device,
			CubeIndices,
			sizeof(CubeIndices),
			nvrhi::Format::R32_UINT);

		Context.WhiteTexture = CreateSolidTexture(Context.Device, CommandList.Get(), 255, 255, 255, 255);
		// Tangent-space normal (0, 0, 1) encoded as (0.5, 0.5, 1.0).
		Context.BlueNormalTexture = CreateSolidTexture(Context.Device, CommandList.Get(), 128, 128, 255, 255);

		const FString ShaderDataDir = FString::Format(
			TXT("{}/Engine/Source/Runtime/Test/TestGPUInstancing_Data"),
			*GProjectRoot);

		FGBufferFillPass::FDesc GBufferDesc;
		GBufferDesc.Width = kWidth;
		GBufferDesc.Height = kHeight;
		if (!Context.GBuffer.Initialize(Context.Device, ShaderDataDir, GBufferDesc))
		{
			HLVM_LOG(LogTemp, err, TXT("Render evidence: failed to initialize the GBuffer pass"));
			return false;
		}

		CommandList->close();
		Context.Device->executeCommandList(CommandList);
		Context.Device->waitForIdle();
		return true;
	}

	inline void Shutdown(FContext& Context)
	{
		Context.GBuffer.Shutdown();
		Context.WhiteTexture = nullptr;
		Context.BlueNormalTexture = nullptr;
		Context.IndexBuffer = nullptr;
		Context.VertexBuffer = nullptr;
		if (Context.DeviceManager)
		{
			Context.DeviceManager->Shutdown();
		}
		Context.Device = nullptr;
		Context.DeviceManager = nullptr;
	}

	/** Record one GBuffer draw with the requested albedo tint. */
	inline void RenderGBuffer(
		FContext& Context,
		const glm::vec4& AlbedoTint,
		nvrhi::ICommandList* CommandList)
	{
		glm::vec3 CameraPosition(0.0f, 0.0f, 6.0f);
		glm::vec3 Target(0.0f, 0.0f, 0.0f);
		const glm::mat4 View = glm::lookAtLH(CameraPosition, Target, glm::vec3(0.0f, 1.0f, 0.0f));
		const glm::mat4 Projection = glm::perspectiveLH_ZO(
			glm::radians(45.0f), 1.0f, 0.1f, 100.0f);

		FGBufferFillPass::FViewConstants ViewConstants = {};
		const glm::mat4 Identity(1.0f);
		std::memcpy(ViewConstants.ViewMatrix, glm::value_ptr(View), sizeof(ViewConstants.ViewMatrix));
		std::memcpy(ViewConstants.ProjMatrix, glm::value_ptr(Projection), sizeof(ViewConstants.ProjMatrix));
		std::memcpy(ViewConstants.ModelMatrix, glm::value_ptr(Identity), sizeof(ViewConstants.ModelMatrix));
		ViewConstants.CameraPos[0] = CameraPosition.x;
		ViewConstants.CameraPos[1] = CameraPosition.y;
		ViewConstants.CameraPos[2] = CameraPosition.z;
		ViewConstants.CameraPos[3] = 1.0f;

		FGBufferFillPass::FMaterialBinding Material;
		Material.DiffuseTexture = Context.WhiteTexture;
		Material.NormalTexture = Context.BlueNormalTexture;
		Material.MetallicTexture = Context.WhiteTexture;
		Material.RoughnessTexture = Context.WhiteTexture;
		Material.AOTexture = Context.WhiteTexture;
		Material.Constants.AlbedoTint[0] = AlbedoTint.x;
		Material.Constants.AlbedoTint[1] = AlbedoTint.y;
		Material.Constants.AlbedoTint[2] = AlbedoTint.z;
		Material.Constants.AlbedoTint[3] = AlbedoTint.w;
		Material.Constants.Metallic = 0.0f;
		Material.Constants.Roughness = 0.4f;
		Material.Constants.EmissiveStrength = 0.0f;
		Material.Constants.Pad = 0.0f;

		FGBufferFillPass::FMeshDrawItem DrawItem = {};
		DrawItem.VertexBuffer = Context.VertexBuffer->GetBufferHandle().Get();
		DrawItem.IndexBuffer = Context.IndexBuffer->GetBufferHandle().Get();
		DrawItem.IndexCount = 36;
		DrawItem.Material = Material;
		DrawItem.ModelMatrix = glm::mat4(1.0f);

		FGBufferFillPass::FRenderDesc Desc;
		Desc.ViewConstants = ViewConstants;
		Desc.MeshDrawItems = &DrawItem;
		Desc.MeshDrawItemCount = 1;
		Context.GBuffer.Render(CommandList, Desc);
	}

	/**
	 * Render one frame and optionally dump the albedo/normal color passes.
	 * The dumpers use `HLVM_DUMP_RT` / `HLVM_DUMP_FRAMES` / `HLVM_DUMP_DIR`.
	 */
	inline bool RenderFrame(
		FContext& Context,
		const glm::vec4& AlbedoTint,
		FRenderPassDumper* AlbedoDumper = nullptr,
		FRenderPassDumper* NormalsDumper = nullptr)
	{
		nvrhi::CommandListHandle CommandList = Context.Device->createCommandList();
		CommandList->open();
		RenderGBuffer(Context, AlbedoTint, CommandList.Get());

		const bool bDumpAlbedo = AlbedoDumper != nullptr && AlbedoDumper->IsEnabled();
		const bool bDumpNormals = NormalsDumper != nullptr && NormalsDumper->IsEnabled();

		if (bDumpAlbedo)
		{
			AlbedoDumper->BeginDump(
				Context.Device, Context.GBuffer.GetDiffuseTexture().Get(), kWidth, kHeight);
			AlbedoDumper->PrepareCopy(CommandList);
		}
		if (bDumpNormals)
		{
			NormalsDumper->BeginDump(
				Context.Device, Context.GBuffer.GetNormalsTexture().Get(), kWidth, kHeight);
			NormalsDumper->PrepareCopy(CommandList);
		}

		CommandList->close();
		Context.Device->executeCommandList(CommandList);
		Context.Device->waitForIdle();

		bool bDumped = true;
		if (bDumpAlbedo)
		{
			bDumped = AlbedoDumper->ReadbackAndSave() && bDumped;
		}
		if (bDumpNormals)
		{
			bDumped = NormalsDumper->ReadbackAndSave() && bDumped;
		}
		return bDumped;
	}

	/** CPU readback of the four evidence passes: albedo, normals, roughness, depth. */
	inline bool CapturePasses(FContext& Context, std::vector<FPassImage>& Out)
	{
		Out.clear();

		FPassImage Albedo;
		if (!FTextureReadback::ReadColor(
				Context.Device, Context.GBuffer.GetDiffuseTexture().Get(), Albedo, TXT("albedo")))
		{
			return false;
		}

		FPassImage Normals;
		if (!FTextureReadback::ReadColor(
				Context.Device, Context.GBuffer.GetNormalsTexture().Get(), Normals, TXT("normals")))
		{
			return false;
		}

		FPassImage Specular;
		if (!FTextureReadback::ReadColor(
				Context.Device, Context.GBuffer.GetSpecularTexture().Get(), Specular, TXT("specular")))
		{
			return false;
		}

		FPassImage Roughness;
		if (!FTextureReadback::ExtractChannel(Specular, 1u, Roughness, TXT("roughness")))
		{
			return false;
		}

		FPassImage Depth;
		if (!FTextureReadback::ReadDepth(
				Context.Device, Context.GBuffer.GetDepthTexture().Get(), Depth, TXT("depth")))
		{
			return false;
		}

		Out.push_back(std::move(Albedo));
		Out.push_back(std::move(Normals));
		Out.push_back(std::move(Roughness));
		Out.push_back(std::move(Depth));
		return true;
	}

	/** How many frames to render: one normally, `HLVM_DUMP_FRAMES` for a dump run. */
	inline int GetFrameCount()
	{
		const char* Enabled = std::getenv("HLVM_DUMP_RT");
		if (Enabled == nullptr || Enabled[0] == '\0')
		{
			return 1;
		}

		const char* Frames = std::getenv("HLVM_DUMP_FRAMES");
		if (Frames == nullptr)
		{
			return 4;
		}

		const int Requested = std::atoi(Frames);
		if (Requested <= 0 || Requested > 60)
		{
			return 4;
		}
		return Requested;
	}

	inline const FPassImage* FindPass(const std::vector<FPassImage>& Passes, const FString& Name)
	{
		for (const FPassImage& Pass : Passes)
		{
			if (Pass.Name == Name)
			{
				return &Pass;
			}
		}
		return nullptr;
	}

	inline std::size_t PixelIndex(const TUINT32 X, const TUINT32 Y)
	{
		return (static_cast<std::size_t>(Y) * kWidth + X) * 4u;
	}
} // namespace RenderEvidenceTest
} // namespace hlvm

#endif // HLVM_VULKAN_RENDERER
