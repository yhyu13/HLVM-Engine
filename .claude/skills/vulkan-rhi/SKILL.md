## Vulkan RHI Objects and DeviceManager Lifecycle

**Context**: Document Vulkan RHI objects and DeviceManager lifecycle to aid developers in understanding how textures, framebuffers, samplers, and the device lifecycle interact within HLVM-Engine's Vulkan-based RHI, including synchronization and depth buffer handling.

**Code**:
```cpp
// HLVM-style Vulkan RHI usage example (high-level, for documentation)
// Device manager creation (Vulkan backend)
DeviceManagerVk* dm = new DeviceManagerVk(/*platform/instance/physical device params*/);
dm->Initialize();

// Per-frame lifecycle
dm->BeginFrame(/*frameIndex*/ 0);

// RHI objects (textures, framebuffer, sampler)
FTexture* tex       = dm->CreateTexture(TextureDesc{.Width=1024, .Height=1024, .Format=TexFormat::RGBA8});
FFramebuffer* fb      = dm->CreateFramebuffer(FramebufferDesc{/* attachments, width, height*/});
FSampler*   sampler  = dm->CreateSampler(SamplerDesc{.Filter=Filter::Linear, .AddressMode=AddressMode::Repeat});

// Bind and render (high-level calls)
dm->BindTexture(tex, 0);
dm->BindFramebuffer(fb);
dm->Draw(/*pipeline*/nullptr, /*drawCalls*/ 1);

// Synchronization: end frame and present
dm->EndFrame();
dm->Present();

// Cleanup on shutdown
delete sampler;
delete fb;
delete tex;
delete dm;
```

**Common Mistake**:
- ❌ Wrong: Constructing and using FTexture, FFramebuffer, or FSampler without tying lifecycle to DeviceManager or without proper destruction order.
- ✅ Correct: Allocate via DeviceManagerCreate calls, and release in reverse order after EndFrame/Present, ensuring dependencies are respected.

- ❌ Wrong: Attempting to use ClearDepthAttachment for depth buffer clearing.
- ✅ Correct: Use ClearDepthStencilAttachment with depth value 1.0 (infinity) and stencil 0 for depth/stencil clear.

- ❌ Wrong: Beginning rendering outside of BeginFrame/EndFrame boundaries.
- ✅ Correct: Wrap all GPU commands between BeginFrame(frameIndex) and EndFrame() and call Present() afterward.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestCubeOnPlane --Test`

**Evidence**: File:line reference from codebase
```

**Notes**:
- Depth buffer clearing semantics: Depth value of 1.0 means infinity (furthest depth), 0.0 means near plane. This is used in depth clear calls and depth testing configuration.
- The proper depth clear function is ClearDepthStencilAttachment, not ClearDepthAttachment.

**Files (references)**:
- FTexture.h: Engine/Source/Runtime/Public/Renderer/RHIObjects/FTexture.h:1
- FFramebuffer.h: Engine/Source/Runtime/Public/Renderer/RHIObjects/FFramebuffer.h:1
- FSampler.h: Engine/Source/Runtime/Public/Renderer/RHIObjects/FSampler.h:1
- DeviceManagerVk.cpp: Engine/Source/Runtime/Private/Renderer/DeviceManagerVk.cpp:1
## Vulkan Ray Tracing Pipeline

**Context**: Document the Vulkan pNext chain pattern for enabling ray tracing features, including shader compilation, shader table creation, and entry point conventions. This guides Stable Vulkan setups that progressively enable required features via a single pNext chain.

**Code**:
```cpp
// HLVM-style code example: build a pNext chain for Vulkan ray tracing features
VkPhysicalDeviceVulkan13Features vulkan13Features{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
VkPhysicalDeviceVulkan12Features vulkan12Features{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES };
VkPhysicalDeviceRayTracingPipelineFeaturesKHR rayTracingPipelineFeatures{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR };
VkPhysicalDeviceAccelerationStructureFeaturesKHR accelerationStructureFeatures{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR };
VkPhysicalDeviceRayQueryFeaturesKHR rayQueryFeatures{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };

// Chain the pNext structures in the correct order
vulkan13Features.pNext = &vulkan12Features;
vulkan12Features.pNext = &rayTracingPipelineFeatures;
rayTracingPipelineFeatures.pNext = &accelerationStructureFeatures;
accelerationStructureFeatures.pNext = &rayQueryFeatures;
rayQueryFeatures.pNext = nullptr;

// Attach to a single PhysicalDeviceFeatures2 (or an existing features struct)
VkPhysicalDeviceFeatures2 features2{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
features2.pNext = &vulkan13Features;

// Retrieve enabled features (or enable via explicit flags)
vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);

// Enable required features (example flags; actual fields depend on your usage)
rayTracingPipelineFeatures.rayTracingPipeline = VK_TRUE;
accelerationStructureFeatures.accelerationStructure = VK_TRUE;
rayQueryFeatures.rayQuery = VK_TRUE;
```

**Common Mistake**:
- ❌ Not wiring the pNext chain correctly (forgetting to link to the next struct or setting pNext to nullptr prematurely).
- ✅ Correct: The chain is vulkan13Features -> vulkan12Features -> rayTracingPipelineFeatures -> accelerationStructureFeatures -> rayQueryFeatures, with the final pNext = nullptr and all enabled flags set prior to querying devices.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestRayTracedTriangle --Test`

**Evidence**: File:Engine/Source/Runtime/Test/TestRayTracedTriangle.cpp:1
```

**SPIR-V Toolchain**: The SPIR-V toolchain is used to compile the ray tracing shaders into SPIR-V binaries for the pipeline stages.

**SPIR-V Compilation Commands**:
```bash
# Shader sources
# rgen, rmiss, rchit GLSL sources located under your project shaders directory
glslangValidator -V -S rgen -o TestRayGen.rgen.spv path/to/shaders/rgen.glsl
glslangValidator -V -S rmiss -o TestRayMiss.rmiss.spv path/to/shaders/rmiss.glsl
glslangValidator -V -S rchit -o TestRayHit.rchit.spv path/to/shaders/rhit.glsl

# Link SPIR-V into a single pipeline SPIR-V blob (optional depending on toolchain)
spirv-link -o TestRayTracingPipeline.spv TestRayGen.rgen.spv TestRayMiss.rmiss.spv TestRayHit.rchit.spv
```

**Shader Stage Names (Entry Points)**:
- rgen stage entry point names: RayGenMain (in GLSL: void RayGenMain() { ... })
- rmiss stage entry point names: RayMissMain (GLSL: void RayMissMain() { ... })
- rchit stage entry point names: RayHitMain (GLSL: void RayHitMain() { ... })

**Shader Table Creation**:
```cpp
// Pseudo HLVM-style code for Shader Binding Table (SBT) creation
const uint32_t groupHandleSize = device->getRayTracingGroupHandleSize();
const uint32_t sbtStride = alignUp(groupHandleSize, 16);
VkBuffer sbtBuffer;                 // created and filled with 3 groups (raygen/miss/hit)
VkDeviceSize rayGenOffset = 0;
VkDeviceSize missOffset   = sbtStride * 1;
VkDeviceSize hitOffset    = sbtStride * 2;

VkStridedDeviceAddressRegionKHR raygenSBT{ (VkDeviceAddress)sbtBufferDeviceAddress, rayGenOffset, sbtStride, 1 };
VkStridedDeviceAddressRegionKHR missSBT{ (VkDeviceAddress)sbtBufferDeviceAddress, missOffset, sbtStride, 1 };
VkStridedDeviceAddressRegionKHR hitSBT{ (VkDeviceAddress)sbtBufferDeviceAddress, hitOffset, sbtStride, 1 };
```

**Evidence**: File:Engine/Source/Runtime/Test/TestRayTracedTriangle.cpp:1

**Common Mistake**:
- ❌ Forgetting to align SBT strides to the device requirements, causing out-of-bounds and invalid memory reads.
- ✅ Correct: Compute group handle size and align to 16-byte boundaries; populate 3 groups in a single SBT buffer and bind via VkStridedDeviceAddressRegionKHR.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestRayTracedTriangle --Test`

**Evidence**: File:Engine/Source/Runtime/Test/TestRayTracedTriangle.cpp:1

---

## NVRHI API Integration Patterns for HLVM-Engine

**Context**: This skill documents HLVM-Engine's NVRHI integration patterns to ensure consistent, crash-free use of the NVRHI backend, with a focus on correct binding offsets, frame recording, and resource lifecycle management.

## Binding Offset Alignment and Binding Layout Mismatch (CRITICAL)

**Context**: NVRHI defaults constantBufferOffset to 256. GLSL binding 0 expects offset 0. If these diverge, binding mismatches cause silent rendering bugs or GPU validation errors.

**Code**:
```cpp
// HLVM-style: ensure binding offsets align with GLSL binding slots
VulkanBindingOffsets bindingOffsets;
bindingOffsets.constantBufferOffset = 0; // CRITICAL: GLSL binding 0 uses offset 0

BindingSetDesc bindingSetDesc;
bindingSetDesc.addItem(0, nvrhi::BindingType::ConstantBuffer, 0); // slot 0 -> CB
bindingSetDesc.addItem(1, nvrhi::BindingType::Texture, 0);        // slot 1 -> Texture

auto bindingLayout = device->CreateBindingLayout(bindingOffsets, layoutDesc);
auto bindingSet = device->CreateBindingSet(bindingLayout, bindingSetDesc);
```

**Common Mistake**:
- ❌ Forgetting to set bindingOffsets.constantBufferOffset to 0; the GLSL binding 0 buffer is bound at offset 256, causing mismatch.
- ✅ Correct: set bindingOffsets.constantBufferOffset = 0 and ensure all bindings reference the intended slots.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestCubeOnPlane --Test`

**Evidence**: File: Engine/Source/Runtime/Test/TestCubeOnPlane.cpp:120-140 (shows binding offset usage and binding layout setup).

---

## Chainable Setters Pattern

**Context**: Improve readability and reduce boilerplate when configuring pipelines and render states.

**Code**:
```cpp
// HLVM-style: chainable render-state setters
PipelineDesc pipeline;
PipelineDesc::RenderState& state = pipeline.renderState;

state.depthStencilState
    .setDepthTestEnable(true)
    .setDepthWriteEnable(true)
    .setDepthFunc(nvrhi::ComparisonFunc::Less)
    // additional chained setters can continue here
    ;

state.rasterState
    .setCullMode(nvrhi::CullMode::Back)
    .setFillMode(nvrhi::FillMode::Solid);
```

**Common Mistake**:
- ❌ Calling individual setters on separate temporaries or failing to chain, leading to repetitive boilerplate.
- ✅ Correct: chain setters to express intent clearly in a single fluent statement.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestCubeOnPlane --Test`

**Evidence**: File: Engine/Source/Runtime/Test/TestCubeOnPlane.cpp: lines 80-100 (example of chained depth/raster state usage).

---

## Command Recording Patterns

**Context**: Proper command list lifecycle and binding binding sets before issuing draw commands.

**Code**:
```cpp
// HLVM-style: explicit command recording sequence
auto commandList = device->CreateCommandList();
commandList->Begin();

commandList->SetViewport(0, 0, viewportWidth, viewportHeight, 0.0f, 1.0f);
commandList->BindPipeline(pipeline);
commandList->BindBindings(0, { bindingSet.Get() });
commandList->Draw(vertexCount, 1, 0, 0);

commandList->End();
Context.Queue->Submit({ commandList });
```

**Common Mistake**:
- ❌ Missing Begin/End, or binding bindings after draw calls, causing no-ops or GPU errors.
- ✅ Correct: Always Begin/End, Bind pipeline, BindBindings, then Draw, then submit.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestCubeOnPlane --Test`

**Evidence**: File: Engine/Source/Runtime/Test/TestCubeOnPlane.cpp: sections showing command List lifecycle and draws.

---

## Binding Layout Patterns

**Context**: Binding layouts must reflect shader binding slots and stage visibility; mismatches cause binding validation errors.

**Code**:
```cpp
BindingLayoutDesc layoutDesc;
layoutDesc.addBinding(0, nvrhi::BindingType::ConstantBuffer, 0, nvrhi::ShaderStage::Vertex);
layoutDesc.addBinding(1, nvrhi::BindingType::StructuredBuffer, 0, nvrhi::ShaderStage::Fragment);
layoutDesc.addBinding(2, nvrhi::BindingType::Texture, 0, nvrhi::ShaderStage::Fragment);

auto bindingLayout = device->CreateBindingLayout(layoutDesc, bindingOffsets);
```

**Common Mistake**:
- ❌ Mismatched slot indices between layout and shader binding declarations.
- ✅ Correct: keep layout slots in sync with shader bindings and shader reflection data.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestCubeOnPlane --Test`

**Evidence**: File: Engine/Source/Runtime/Test/TestCubeOnPlane.cpp: shows shader bindings and layout definitions aligning.

---

## Volatile Constant Buffers

**Context**: Per-frame or per-draw-call updates to constants without stalling the GPU.

**Code**:
```cpp
// HLVM-style: volatile constant buffer usage
BufferDesc cbDesc;
cbDesc.isConstantBuffer = true;
cbDesc.keepInitialState = true; // allow writes without re-binding entire pipeline
auto cb = device->CreateBuffer(cbDesc, nullptr);

// Per-frame update: map, copy, unmap
void* mapped = nullptr;
cb->Map(&mapped);
std::memcpy(mapped, &perFrameConstants, sizeof(PerFrameConstants));
cb->Unmap();
```

**Common Mistake**:
- ❌ Recreating the constant buffer every frame or not mapping correctly, causing stalls.
- ✅ Correct: reuse a volatile CB and update via Map/Unmap or WriteBuffer per frame.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestCubeOnPlane --Test`

**Evidence**: File: Engine/Source/Runtime/Test/TestCubeOnPlane.cpp: usage notes for volatile constant buffers and per-frame updates.

---

## Garbage Collection of NVRHI Resources

**Context**: NVRHI resources must be released explicitly when no longer in use to avoid leaks and device-side validation issues.

**Code**:
```cpp
// HLVM-style: simple GC for GPU resources
class ResourceGarbageCollector {
public:
    void PushForGC(nvrhi::BufferHandle b) { mBuffers.push_back(b); }
    void Collect() {
        for (auto& b : mBuffers) {
            if (b) b->Destroy();
        }
        mBuffers.clear();
    }
private:
    std::vector<nvrhi::BufferHandle> mBuffers;
};

ResourceGarbageCollector g_GC;
// When a buffer is no longer needed:
g_GC.PushForGC(bufferHandle);
// Periodically:
g_GC.Collect();
```

**Common Mistake**:
- ❌ Relying on automatic destruction only; may hold GPU memory until process exit.
- ✅ Correct: explicitly GC stale resources and tie to frame lifecycle.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestCubeOnPlane --Test`

**Evidence**: File: HLVM-Engine Depth Buffer Implementation Learning (memory patterns) – references to GC concepts in project docs.

---

## Framebuffer State Tracking

**Context**: Track framebuffer state to avoid mismatches between framebuffer attachments and draw calls; helps stabilize draw order when depth/stencil state changes.

**Code**:
```cpp
struct FramebufferState {
    std::vector<nvrhi::TextureViewHandle> colorAttachments;
    nvrhi::TextureViewHandle depthAttachment = nullptr;
};

FrameBufferHandle BuildFramebuffer(const FramebufferState& state) {
    // HLVM-style: create framebuffer with current state
    FramebufferDesc fbDesc;
    fbDesc.ColorAttachments = state.colorAttachments;
    fbDesc.DepthStencilAttachment = state.depthAttachment;
    return device->CreateFramebuffer(fbDesc);
}

FramebufferState g_CurrentFBState;
```

**Common Mistake**:
- ❌ Keeping stale framebuffer state after attachments are swapped; leads to render artifacts.
- ✅ Track and update a dedicated FramebufferState object and rebind when attachments change.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestCubeOnPlane --Test`

**Evidence**: Depth buffer learning note: "Framebuffer state tracking" appears in depth-buffer docs and test patterns.

---

## Common Vulkan Validation Errors and Fixes

### 1. Swapchain Image Layout Error (VUID-VkPresentInfoKHR-pImageIndices-01430)

**Symptom**:
```
Validation Error: [ VUID-VkPresentInfoKHR-pImageIndices-01430 ]
vkQueuePresentKHR(): pPresentInfo->pSwapchains[0] images passed to present must be in layout
VK_IMAGE_LAYOUT_PRESENT_SRC_KHR or VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR but is in VK_IMAGE_LAYOUT_UNDEFINED.
```

**Root Cause**: NVRHI did not open/close/execute a command list in a frame, but `Present()` was still called. Without a command list execution, the swapchain image never transitions to `PRESENT_SRC_KHR`.

**Fix**:
- Ensure every frame that calls `Present()` also opens, records at least one command, closes, and executes a command list.
- Even a no-op clear or barrier is sufficient to drive the image layout transition.

**Prevention**:
- Always pair `BeginFrame()` / `EndFrame()` with actual command list work before `Present()`.

---

### 2. Device Destroy with Living Child Objects (VUID-vkDestroyDevice-device-05137)

**Symptom**:
```
Validation Error: [ VUID-vkDestroyDevice-device-05137 ]
vkDestroyDevice(): VkShaderModule 0x...[:main] has not been destroyed.
All child objects created on device must have been destroyed prior to destroying device.
```

**Root Cause**: Static, global, or local NVRHI/Vulkan resources (shader modules, descriptor set layouts, buffers, textures) were not reset or destroyed before the logical device was destroyed.

**Fix**:
- Destroy all NVRHI handles explicitly before device destruction:
  ```cpp
  pipeline = nullptr;
  bindingSet = nullptr;
  bindingLayout = nullptr;
  shader = nullptr;
  // ... etc
  ```
- Use RAII wrappers or a shutdown routine that releases resources in reverse creation order.
- For global/static resources, provide an explicit `Shutdown()` or `ReleaseAll()` function called before `device->destroy()`.

**Prevention**:
- Keep a central resource tracker.
- Never let `nvrhi::DeviceHandle` outlive the `VkDevice` it wraps.

---

### 3. Ray Tracing Dynamic State Error (VUID-vkCmdTraceRaysKHR-None-08608)

**Symptom**:
```
Validation Error: [ VUID-vkCmdTraceRaysKHR-None-08608 ]
vkCmdTraceRaysKHR(): VkPipeline 0x... doesn't set up VK_DYNAMIC_STATE_VIEWPORT|VK_DYNAMIC_STATE_SCISSOR,
but it calls the related dynamic state setting commands.
```

**Root Cause**: A graphics pipeline earlier in the frame called `SetViewport` / `SetScissor` (or NVRHI's equivalent), and that dynamic state carried over into the subsequent ray-tracing dispatch. Ray-tracing pipelines do **not** declare viewport/scissor as dynamic state.

**Fix**:
- Remove unnecessary viewport/scissor setting from passes that do not truly require dynamic viewport/scissor.
- NVRHI handles viewport/scissor internally for graphics pipelines; explicit calls are often not needed.
- If you must set viewport for a graphics pass, ensure it does not bleed into the RT dispatch by closing the command list before the dispatch.

**Evidence**: Fixed in `TestRTShadowsGBuffer.cpp` by removing the incorrect `State.viewport.addViewportAndScissorRect()` call from the GBuffer pass.

---

### 4. VK_ERROR_DEVICE_LOST — Ray Tracing Shadow Rays (FP Precision)

**Symptom**: GPU crash with `VK_ERROR_DEVICE_LOST`. No validation error precedes it; driver enters an unrecoverable error state.

**Root Cause (bug-047)**: Reconstructing shadow-ray origins from GBuffer using `worldPos = rayOrigin + rayDir * hitT` accumulates floating-point precision errors across multiple shadow rays. The resulting origin can drift behind the surface or into invalid space, causing the GPU to fault.

**Fix**:
- Offset shadow-ray origins along the surface normal instead of recomputing from hit distance:
  ```hlsl
  float3 shadowOrigin = worldPos + normal * 0.1; // small epsilon offset
  ```
- Use `RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH` for shadow rays to skip closest-hit shading.
- Add a `rayType` field to the payload (`0 = primary`, `1 = shadow`) to prevent infinite recursion between hit groups.

**Prevention**:
- Never use `rayOrigin + rayDir * hitT` as a shadow-ray origin.
- Always bias ray origins toward the light by the surface normal.

**Evidence**: `bug-047` and `bug-049` in `.wolf/buglog.json`.

---

### 5. NVRHI Immediate Command List Nesting

**Symptom**:
```
Two or more immediate command lists cannot be open at the same time
```

**Root Cause**: NVRHI immediate mode does **not** support nested immediate command lists. Creating a new command list and issuing commands while another immediate command list is still open causes this fatal error.

**Fix**:
- Use the **same** command list for all operations (copy + close + execute), **or**
- Split work into distinct phases:
  1. `PrepareCopy()` — called **before** closing the caller's command list.
  2. `ReadbackAndSave()` — called **after** `executeCommandList()`.

**Prevention**:
- Never call `device->createCommandList()` while another immediate list is open.
- Always track command list state explicitly.

**Evidence**: `FRenderPassDumper` fix in `.wolf/cerebrum.md`.

---

### 6. Frame Dump Spanning Two Execute Calls

**Symptom**: Frame dump crashes or produces corrupted images.

**Root Cause**: `BeginDump()` was called inside the GBuffer pass, and `EndDump()` was called inside the Lighting pass. Because each pass executes its own command list, the dump spans two separate `executeCommandList()` calls, which NVRHI does not support.

**Fix**:
- `BeginDump()` and `EndDump()` must reside in the **same** pass and the **same** command list lifetime.

**Prevention**:
- Do not span readback operations across multiple `executeCommandList()` boundaries.

---

### 7. Texture Format Mismatch (RGBA16_FLOAT vs RGBA32_FLOAT)

**Symptom**: Crash inside `FRenderPassDumper::ReadbackAndSave()` at the pixel copy loop, or garbled output.

**Root Cause**: `ReadbackAndSave()` always interprets mapped memory as `float*` (4 bytes per component). If the texture is `RGBA16_FLOAT` (2 bytes per component), row pitch and pixel stride are mismatched.

**Fix**:
- Use `RGBA32_FLOAT` for any texture that will be read back as `float*`.

**Prevention**:
- Match C++ readback code to the actual texture format byte size.

---

### 8. ShaderMake / Slang Binding Mismatch

**Symptom**: Validation error: `binding #100 is invalid` or silent black screen.

**Root Cause**: HLSL explicit sampler registers (`SamplerState LinearSampler : register(s0)`) compile to SPIR-V binding 100, but the pipeline layout may declare samplers at binding 128 (via `sRegShift=128` in ShaderMake.cfg).

**Fix**:
- Do **not** use explicit `register(sN)` for samplers in HLSL when using ShaderMake's default reg shifts.
- Use implicit samplers (no register annotation) and ensure the pipeline layout matches the compiled SPIR-V bindings:
  - `--tRegShift 0`
  - `--sRegShift 128`
  - `--bRegShift 256`
  - `--uRegShift 384`

**Prevention**:
- Verify `ShaderMake.cfg` reg shifts match the NVRHI binding layout created at runtime.
- Delete `.sblob` files after HLSL changes to force recompilation (ShaderMake may miss timestamp changes).

---

### 9. C++ / HLSL Constant Buffer Layout Mismatch

**Symptom**: Corrupted constants, wrong lighting direction, or GPU crash.

**Root Cause**: The C++ struct and HLSL `cbuffer` have different member order or padding. Removing a field on one side without updating the other shifts every subsequent member.

**Fix**:
- Keep C++ and HLSL structs **identical** in member order and size.
- Use `hlslcc` or manual padding to enforce 16-byte alignment.
- Example: if the shader adds `CameraUp` at indices 8-11, the C++ struct **must** retain `CameraUp` even if an older shader version did not use it.

**Prevention**:
- Every time a shader constant changes, mirror the change exactly in the C++ side and recompile shaders.

---

### 10. Maintenance5 / Vulkan 1.4 Driver Compatibility

**Symptom**:
```
Validation Error: [ VUID-VkRayTracingPipelineCreateInfoKHR-pNext-pNext ]
VkPipelineCreateFlags2CreateInfoKHR extended struct requires the extensions VK_KHR_maintenance5.
```

**Root Cause**: RTX 3090 drivers may not support `VK_KHR_maintenance5`, which is a Vulkan 1.4 feature. NVRHI or the build may inject `VkPipelineCreateFlags2CreateInfoKHR` into the pNext chain.

**Fix**:
- This is an **acceptable warning** on older drivers if the test still runs.
- For production, query `VK_KHR_maintenance5` support at device creation and avoid the `VkPipelineCreateFlags2CreateInfoKHR` path when unavailable.

**Prevention**:
- Always check feature/extension availability before using 1.4 structures.

---

## Additional References and Notes

- Common NVRHI patterns used in HLVM-Engine are documented in:
  - Engine/Source/Runtime/Test/TestCubeOnPlane.cpp
  - Engine/Source/Runtime/Test/TestRayTracedTriangle.cpp
- Coding conventions and API reference:
  - Vibe_Coding/2_NVRHI_API/v2/DOC_coding_style.md
  - Vibe_Coding/2_NVRHI_API/v2/DOC_api_reference.md
- Bug log: `.wolf/buglog.json`
- Memory / learnings: `.wolf/cerebrum.md`, `.memory/project_rt_shadows_gbuffer.md`

> This skill emphasizes a practical, minimally risky approach: keep the binding slots aligned with shader bindings, use chainable setters, record commands predictably, and manage resource lifecycles with clear GC and framebuffer tracking.

---
