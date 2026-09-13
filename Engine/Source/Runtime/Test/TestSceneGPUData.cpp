/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestSceneGPUData — P0-10 contract test between FScene (CPU side) and
 * FSceneGPUData (GPU side).
 *
 * FSceneGPUData::BuildDrawData emits exactly one ShadowItem AND one
 * GBufferItem per loaded mesh (FSceneGPUData.cpp:250-315). This test loads
 * the same scene twice — once through FScene3DLoader for the CPU-side mesh
 * count, once through FSceneGPUData — and pins both counts equal.
 *
 * Note: the Cornell box is procedural (FCornellBoxScene) and has no on-disk
 * scene file, so this test uses Sponza like TestMeshCache does.
 */

#include "Test.h"

#include "Renderer/RendererDefinition.h"
#include "Renderer/DeviceManager.h"
#include "Renderer/Scene3D/FSceneGPUData.h"
#include "Renderer/Scene3D/Scene3DLoader.h"
#include "Renderer/Texture/AsyncTextureLoader.h"

#include <chrono>
#include <thread>

DECLARE_LOG_CATEGORY(LogTest)

#if HLVM_VULKAN_RENDERER

RECORD_BOOL(scene_gpu_data_size_proxy_test)
{
	try
	{
		const FPath ScenePath = FPath(FString::Format(
			TXT("{}/Samples/Assets/Sponza/glTF/Sponza.gltf"), *GProjectRoot));
		HLVM_TEST_EXPECT_TRUE(FPath::Exists(ScenePath));

		// CPU-side mesh count via the same loader FSceneGPUData uses.
		auto CpuScene = FScene3DLoader::LoadFromFile(ScenePath);
		HLVM_TEST_EXPECT(CpuScene != nullptr);
		const size_t CpuMeshCount = CpuScene->GetAllStaticMesh().size();
		HLVM_TEST_EXPECT_GT(CpuMeshCount, 0u);
		HLVM_LOG(LogTest, info, TXT("CPU-side mesh count: {}"), CpuMeshCount);

		// Device setup boilerplate (same pattern as TestMeshCache).
		TUniquePtr<FDeviceManager> DeviceManager = FDeviceManager::Create(nvrhi::GraphicsAPI::VULKAN);
		HLVM_TEST_EXPECT(DeviceManager != nullptr);

		FDeviceCreationParameters& DeviceParams = const_cast<FDeviceCreationParameters&>(
			DeviceManager->GetDeviceParams());
		DeviceParams.BackBufferWidth = 800;
		DeviceParams.BackBufferHeight = 600;
		DeviceParams.SwapChainBufferCount = 2;
		DeviceParams.VSyncMode = 0;
		DeviceParams.bEnableDebugRuntime = false;
		DeviceParams.bEnableNVRHIValidationLayer = false;

		IWindow::Properties WindowProps;
		WindowProps.Title = "SceneGPUData Test";
		WindowProps.Extent = { 800, 600 };
		WindowProps.Resizable = false;
		WindowProps.VSync = IWindow::EVsync::Off;

		HLVM_TEST_EXPECT_TRUE(DeviceManager->CreateWindowDeviceAndSwapChain(WindowProps));
		nvrhi::IDevice* Device = DeviceManager->GetDevice();
		HLVM_TEST_EXPECT(Device != nullptr);

		// GPU side: build draw data and pin the per-mesh item contract.
		FSceneGPUData GPUData;
		HLVM_TEST_EXPECT_TRUE(GPUData.Initialize(Device, ScenePath));

		auto DrawData = GPUData.BuildDrawData();
		HLVM_TEST_EXPECT_EQ(DrawData.GBufferItems.size(), CpuMeshCount);
		HLVM_TEST_EXPECT_EQ(DrawData.ShadowItems.size(), CpuMeshCount);
		HLVM_TEST_EXPECT_GT(DrawData.SceneRadius, 0.0f);

		// Drain async texture uploads so no worker outlives the device.
		for (int i = 0; i < 200 && FAsyncTextureLoader::HasPendingLoads(); ++i)
		{
			FAsyncTextureLoader::Poll(Device);
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
		GPUData.Shutdown();

		return true;
	}
	catch (const std::exception& e)
	{
		HLVM_LOG(LogTest, critical, TXT("Test failed: {}"), TO_TCHAR_CSTR(e.what()));
		return false;
	}
}

#else // HLVM_VULKAN_RENDERER

RECORD_BOOL(scene_gpu_data_size_proxy_test)
{
	HLVM_LOG(LogTest, warn, TXT("Vulkan renderer not enabled - skipping test"));
	return true;
}

#endif // HLVM_VULKAN_RENDERER
