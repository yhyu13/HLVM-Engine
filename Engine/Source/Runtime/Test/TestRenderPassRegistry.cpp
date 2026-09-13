/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 *
 * TestRenderPassRegistry — P0-06 unit test for FRenderPassRegistry.
 * No device required: factories are plain callables, so register/create
 * round-trip is verified with a dummy IRenderPass subclass.
 */

#include "Test.h"

#include "Renderer/FRenderPassRegistry.h"

DECLARE_LOG_CATEGORY(LogTest)

namespace
{
	class FDummyPass : public IRenderPass
	{
	public:
		explicit FDummyPass(FDeviceManager* DeviceManager)
			: IRenderPass(DeviceManager)
		{
		}
		void Render(nvrhi::IFramebuffer* Framebuffer) override
		{
			(void)Framebuffer;
			RenderCallCount++;
		}
		int RenderCallCount = 0;
	};
} // namespace

RECORD(render_pass_registry_test, true)
{
	auto& Registry = FRenderPassRegistry::Get();

	// Unique name keeps the test idempotent across repeated runs in one binary.
	const FString PassName = TXT("DummyPass_P0_06");

	HLVM_TEST_EXPECT_FALSE(Registry.IsRegistered(PassName));
	HLVM_TEST_EXPECT(Registry.Create(PassName) == nullptr);

	HLVM_TEST_EXPECT_TRUE(Registry.Register(
		PassName, []() { return std::make_shared<FDummyPass>(nullptr); }));
	HLVM_TEST_EXPECT_TRUE(Registry.IsRegistered(PassName));

	// Duplicate registration is rejected, original factory kept.
	HLVM_TEST_EXPECT_FALSE(Registry.Register(
		PassName, []() { return std::make_shared<FDummyPass>(nullptr); }));

	auto Pass = Registry.Create(PassName);
	HLVM_TEST_EXPECT(Pass != nullptr);

	// The created instance is alive and functional.
	Pass->Render(nullptr);
	HLVM_TEST_EXPECT_EQ(std::dynamic_pointer_cast<FDummyPass>(Pass)->RenderCallCount, 1);

	// Create() returns a fresh instance per call, not a shared singleton.
	auto Pass2 = Registry.Create(PassName);
	HLVM_TEST_EXPECT(Pass2 != nullptr);
	HLVM_TEST_EXPECT(Pass2 != Pass);
	HLVM_TEST_EXPECT_EQ(std::dynamic_pointer_cast<FDummyPass>(Pass2)->RenderCallCount, 0);
}
