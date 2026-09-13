/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestDescriptorTable — P0-11 tests for FDescriptorTableManager.
 *
 * Contract under test: CreateDescriptor deduplicates by resource, and on
 * exhaustion at the bindless layout's maxCapacity it fails gracefully
 * (returns -1) instead of tripping NVRHI's resizeDescriptorTable assert
 * (vulkan-resource-bindings.cpp:702). RAII handles release their slot on
 * destruction.
 *
 * Requires a real Vulkan device: the manager writes through
 * nvrhi::IDevice::writeDescriptorTable / resizeDescriptorTable.
 */

#include "Test.h"

#include "Renderer/DeviceManager.h"
#include "Renderer/DescriptorTableManager.h"

DECLARE_LOG_CATEGORY(LogTest)

#ifdef HLVM_VULKAN_RENDERER

RECORD_BOOL(test_DescriptorTable)
{
	try
	{
		TUniquePtr<FDeviceManager> DeviceManager = FDeviceManager::Create(nvrhi::GraphicsAPI::VULKAN);
		if (!DeviceManager)
		{
			throw std::runtime_error("Failed to create DeviceManager");
		}

		FDeviceCreationParameters& DeviceParams = const_cast<FDeviceCreationParameters&>(
			DeviceManager->GetDeviceParams());
		DeviceParams.BackBufferWidth = 800;
		DeviceParams.BackBufferHeight = 600;
		DeviceParams.SwapChainBufferCount = 2;
		DeviceParams.VSyncMode = 0;
		DeviceParams.bEnableDebugRuntime = false;
		DeviceParams.bEnableNVRHIValidationLayer = false;

		IWindow::Properties WindowProps;
		WindowProps.Title = "DescriptorTable Test";
		WindowProps.Extent = { 800, 600 };
		WindowProps.Resizable = false;
		WindowProps.VSync = IWindow::EVsync::Off;

		if (!DeviceManager->CreateWindowDeviceAndSwapChain(WindowProps))
		{
			throw std::runtime_error("Failed to create window, device and swap chain");
		}
		nvrhi::IDevice* NvrhiDevice = DeviceManager->GetDevice();

		// ---- Phase 1: dedup — same resource maps to the same slot ----
		nvrhi::BindingLayoutHandle Layout = FDescriptorTableManager::CreateTextureBindlessLayout(NvrhiDevice, 4);
		HLVM_TEST_EXPECT(Layout != nullptr);

		auto Manager = std::make_shared<FDescriptorTableManager>(NvrhiDevice, Layout.Get());
		HLVM_TEST_EXPECT(Manager->GetDescriptorTable() != nullptr);

		nvrhi::TextureDesc TexDesc;
		TexDesc.dimension = nvrhi::TextureDimension::Texture2D;
		TexDesc.width = 1;
		TexDesc.height = 1;
		TexDesc.format = nvrhi::Format::RGBA8_UNORM;
		TexDesc.initialState = nvrhi::ResourceStates::ShaderResource;
		TexDesc.keepInitialState = true;
		TexDesc.debugName = "P011DedupTex";
		nvrhi::TextureHandle Tex = NvrhiDevice->createTexture(TexDesc);
		HLVM_TEST_EXPECT(Tex != nullptr);

		const int FirstIndex = Manager->CreateDescriptor(nvrhi::BindingSetItem::Texture_SRV(0, Tex));
		const int SecondIndex = Manager->CreateDescriptor(nvrhi::BindingSetItem::Texture_SRV(1, Tex));
		HLVM_TEST_EXPECT(FirstIndex >= 0);
		HLVM_TEST_EXPECT(SecondIndex == FirstIndex);
		HLVM_TEST_EXPECT(Manager->GetAllocatedCount() == 1);
		HLVM_TEST_EXPECT(Manager->HasDescriptor(nvrhi::BindingSetItem::Texture_SRV(0, Tex)));

		// ---- Phase 2: exhaustion at the layout ceiling fails gracefully ----
		// The layout was created with maxCapacity=4, so the table can hold 4
		// descriptors. One slot is taken by Tex; fill the remaining 3, then
		// the next allocation must return -1 WITHOUT crashing (pre-fix, the
		// auto-resize tripped NVRHI's resizeDescriptorTable assert).
		const uint32_t Capacity = Manager->GetDescriptorTable()->getCapacity();
		HLVM_TEST_EXPECT(Capacity == 4);

		auto MakeTexture = [&]() -> nvrhi::TextureHandle {
			nvrhi::TextureDesc FillDesc;
			FillDesc.dimension = nvrhi::TextureDimension::Texture2D;
			FillDesc.width = 1;
			FillDesc.height = 1;
			FillDesc.format = nvrhi::Format::RGBA8_UNORM;
			FillDesc.initialState = nvrhi::ResourceStates::ShaderResource;
			FillDesc.keepInitialState = true;
			FillDesc.debugName = "P011FillTex";
			return NvrhiDevice->createTexture(FillDesc);
		};

		std::vector<nvrhi::TextureHandle> FillTextures;
		for (uint32_t i = 1; i < Capacity; ++i)
		{
			FillTextures.push_back(MakeTexture());
			HLVM_TEST_EXPECT(FillTextures.back() != nullptr);
			const int Index = Manager->CreateDescriptor(nvrhi::BindingSetItem::Texture_SRV(0, FillTextures.back()));
			HLVM_TEST_EXPECT(Index >= 0);
		}
		HLVM_TEST_EXPECT(Manager->GetAllocatedCount() == Capacity);

		// The table is full: the next distinct texture fails gracefully.
		nvrhi::TextureHandle OverflowTex = MakeTexture();
		HLVM_TEST_EXPECT(OverflowTex != nullptr);
		const int OverflowIndex = Manager->CreateDescriptor(nvrhi::BindingSetItem::Texture_SRV(0, OverflowTex));
		HLVM_TEST_EXPECT(OverflowIndex < 0);
		HLVM_TEST_EXPECT(Manager->GetAllocatedCount() == Capacity);
		HLVM_TEST_EXPECT(!Manager->HasDescriptor(nvrhi::BindingSetItem::Texture_SRV(0, OverflowTex)));

		// ---- Phase 3: release frees a slot; RAII handle releases on destruction ----
		Manager->ReleaseDescriptor(FirstIndex);
		HLVM_TEST_EXPECT(Manager->GetAllocatedCount() == Capacity - 1);
		HLVM_TEST_EXPECT(!Manager->HasDescriptor(nvrhi::BindingSetItem::Texture_SRV(0, Tex)));

		{
			FDescriptorHandle Handle = Manager->CreateDescriptorHandle(nvrhi::BindingSetItem::Texture_SRV(0, OverflowTex));
			HLVM_TEST_EXPECT(Handle.IsValid());
			HLVM_TEST_EXPECT(Manager->GetAllocatedCount() == Capacity);
		}
		HLVM_TEST_EXPECT(Manager->GetAllocatedCount() == Capacity - 1);

		HLVM_LOG(LogTest, info, TXT("test_DescriptorTable passed"));
		return true;
	}
	catch (const std::exception& e)
	{
		HLVM_LOG(LogTest, critical, TXT("test_DescriptorTable failed: {}"), TO_TCHAR_CSTR(e.what()));
		return false;
	}
}

#else // HLVM_VULKAN_RENDERER

RECORD_BOOL(test_DescriptorTable)
{
	HLVM_LOG(LogTest, warn, TXT("Vulkan renderer not enabled - skipping test"));
	return true;
}

#endif // HLVM_VULKAN_RENDERER
