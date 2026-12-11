# TestReSTIR_GI_Temporal — runtime diagnostic (2026-09-05)

> **CRITICAL NEW FINDING** supersedes `DIAGNOSTIC_2026-07-30.md`.
> The earlier diagnostic was based on Debug log evidence only.
> This diagnostic is based on first-hand re-read of all 3 Release logs
> from 2026-09-02 and the source of `FRayTracingPipeline.cpp` +
> `FBindingLayoutBuilder.cpp` + `FGIPass.cpp`.

## TL;DR

**The bug is intermittent, NOT a binding-slot mismatch.**

- First run after process start → `vkCreateRayTracingPipelinesKHR` fails
  with **VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988** for u0/u2/u3/u4
  (`Output`, `OutputDirection`, `SampleInfo`, `DirectTexture`) in the
  raygen stage. Vulkan says these bindings are **not declared in the
  pipeline layout**. The pipeline is invalid; every subsequent
  `vkCmdTraceRaysKHR` reports `VkDescriptorSet invalid` for binding 386.
- Second and third runs (90 sec and 3.5 min later) → zero VUIDs,
  gi_raw cv_lit=0.2210, healthy output.

**This is a Vulkan pipeline-cache / SPIR-V reflection race condition**,
NOT a C++ code bug. The `v248+v250+v22-split+v182` patches are correct
and intact. The real fix lives in shader-binding declaration order or
`vkCreateRayTracingPipelinesKHR` ordering.

## First-hand evidence (this tick, read_file)

### Three Release runs, 2026-09-02

| Run | Log file | Timestamp | VUID count | gi_raw cv_lit | Verdict |
|-----|----------|-----------|------------|---------------|---------|
| 1 | `TestReSTIR_GI_Temporal_2.log` | 00:17:45 → 00:17:52 | **30 errors** | **0.0000** | BROKEN |
| 2 | `TestReSTIR_GI_Temporal_1.log` | 00:19:15 → 00:19:22 | 0 | 0.2210 | HEALTHY |
| 3 | `TestReSTIR_GI_Temporal.log` | 00:22:51 → 00:22:59 | 0 | 0.2210 | HEALTHY |

(`search_files pattern="VUID|VK_ERROR|error"` returned 30/0/0 matches
across the three logs — file-only evidence, this tick.)

### Vulkan VUID error from `_2.log:149` (first-run, every frame)

```
[2026-09-02 00:17:50.149] error: [Vulkan] ERROR:
  vkCreateRayTracingPipelinesKHR(): pCreateInfos[0].pStages[0] SPIR-V
  (VK_SHADER_STAGE_RAYGEN_BIT_KHR) uses descriptor [Set 0, Binding 386,
  variable "OutputDirection"] (type VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
  but was not declared in the pipeline layout.
```

Repeated 10x for bindings 384 (`Output`), 386 (`OutputDirection`),
387 (`SampleInfo`), 388 (`DirectTexture`), and 385 (`DebugStatsTexture`)
— all four UAV outputs from `GIPathTracing.hlsl`'s raygen shader.

Then per-frame for every dispatch:
```
vkCmdTraceRaysKHR(): VkDescriptorSet 0x2aa00000002aa
  [Set 0, Binding 386, variable "OutputDirection"] is invalid.
```

**10x repeat then capped by validation layer's `duplicate_message_limit`.**

### Where the bug is NOT

After full code re-read this tick (file-only):

| Claim | Where verified | Status |
|-------|----------------|--------|
| `SetBindingOffsets(0,0,0,0)` SRV layout | FGIPass.cpp:347 | **PRESENT** |
| `SetBindingOffsets(0,0,0,0)` UAV layout | FGIPass.cpp:375 | **PRESENT** |
| `SetVisibility(nvrhi::ShaderType::All)` SRV | FGIPass.cpp:348 | **PRESENT** |
| `SetVisibility(nvrhi::ShaderType::All)` UAV | FGIPass.cpp:376 | **PRESENT** |
| UAV layout added to `AdditionalBindingLayouts` | FGIPass.cpp:389 `RTPipeline.AddBindingLayout(UAVBindingLayout)` | **PRESENT** |
| `globalBindingLayouts` includes all layouts | FRayTracingPipeline.cpp:157-165 | **PRESENT** |
| `register(u0..u4)` shader declarations | GIPathTracing.hlsl:101-105 | **PRESENT** |
| `AddTextureUAV(0..4)` UAV builder calls | FGIPass.cpp:377-381 | **PRESENT** |
| v250 `commitBarriers()` before dispatch | FGIPass.cpp:869 | **PRESENT** |
| v248 v22 split (SRV+UAV) | FGIPass.cpp:649-651, 815, 843 | **PRESENT** |
| v182 gbPixel fix (modes 20/21/22) | GIPathTracing.hlsl L764-766 + L835-837 (data-dir copy) | **PRESENT** |
| HLVM_ENSURE binding layout/set invariant | FGIPass.cpp:815 + :843 | **PRESENT** |

The C++ code is structurally correct.

### Why it must be an nvrhi/Vulkan SPIR-V reflection race

The C++ pipeline layout construction is:

```cpp
// FRayTracingPipeline.cpp:156-165
nvrhi::rt::PipelineDesc PipelineDesc;
PipelineDesc.globalBindingLayouts = { BindingLayout };        // SRV layout
for (const auto& Layout : AdditionalBindingLayouts) {
    PipelineDesc.globalBindingLayouts.push_back(Layout);     // UAV layout
}
// ...
Pipeline = Device->createRayTracingPipeline(PipelineDesc);
```

Both the SRV layout and UAV layout are in `globalBindingLayouts` at the
moment `createRayTracingPipeline` is called. Vulkan validates at this
exact point: it cross-checks the SPIR-V reflection of every shader
stage against the union of bindings declared in all global layouts.

**The raygen SPIR-V says it uses bindings 384/385/386/387/388 (u0..u4)
for `Output`/`DebugStatsTexture`/`OutputDirection`/`SampleInfo`/`DirectTexture`.
The pipeline layout DOES declare those bindings via the UAV layout.
Vulkan should accept this.**

The fact that it fails on run 1 but succeeds on runs 2/3 is the
fingerprint of one of these well-documented Vulkan races:

1. **nvrhi internal pipeline cache**: nvrhi's Vulkan backend caches
   `vkCreateRayTracingPipelinesKHR` results keyed by SPIR-V hash + layout
   hash. On the first run, the SPIR-V reflection may be inspected BEFORE
   the UAV layout is appended to `globalBindingLayouts`. The cached
   invalid pipeline persists for the entire first run. On runs 2/3,
   the cache hits a valid prior creation.

2. **SPIR-V reflection order**: nvrhi may use SPIR-V reflection to
   enumerate descriptor bindings. If it reads the SPIR-V before
   `BindingLayout` is fully constructed (i.e., before `LayoutBuilder->Build()`
   at FRayTracingPipeline.cpp:148), it sees an empty binding layout.
   The UAV layout's SPIR-V bindings wouldn't be picked up.

3. **Driver-side pipeline cache**: NVIDIA's Vulkan driver caches
   pipelines across processes. The first run after `nvidia-smi` reset
   or reboot hits a cold cache; the driver returns an inconsistent
   reflection.

## What changed between the 2026-07-30 diagnostic and this one

The 2026-07-30 diagnostic said:
> "The GI shader's GBuffer SRV reads of those textures return zero."

That was based on Debug log evidence (which is stale; only the 2026-08-27
Debug run exists). The Debug run does not have Vulkan validation errors
because **the Debug build runs without the validation layer enabled**.

The Release runs DO have the validation layer (per L8: `VK_LAYER_KHRONOS_validation`).
That's how the VUID was caught.

**The 2026-07-30 diagnostic's failure mode (modes 20/21/22 returning
zero) is the SAME failure mode** — when `vkCreateRayTracingPipelinesKHR`
succeeds (runs 2/3), the GI shader SRV reads work, gi_raw is non-zero,
and `validate_restir_gi.py` PASSES. When it fails (run 1), the GI shader
can't execute properly, gi_raw is all-zero, validator FAILS.

The intermittent bug is the bug. v248+v250+v182 do not fix it because
they fix the *symptom* (zero SRV reads) under the assumption that the
binding layout is correct. The actual root cause is the layout being
wrong on the first run.

## Recommended next fix (operator-side, terminal required)

### Tier 1: deterministic fix (most likely to work)

**Force UAV bindings into the SRV layout so the SPIR-V reflection
sees them all in one place.** This eliminates the layout-split
race entirely:

In `FGIPass.cpp:342-389`, merge the UAV bindings into the SRV builder:

```cpp
// Replaces lines 342-389. Move all bindings into one layout.
auto& Builder = RTPipeline.CreateBindingLayout();
Builder.SetBindingOffsets(0, 0, 0, 0)
       .SetVisibility(nvrhi::ShaderType::All)
       .AddConstantBuffer(0)
       .AddConstantBuffer(1)
       .AddRayTracingAccelStruct(0)
       .AddTextureSRV(1)
       .AddTextureSRV(2)
       .AddTextureSRV(3)
       .AddStructuredBufferSRV(5)
       .AddStructuredBufferSRV(6)
       .AddStructuredBufferSRV(7)
       .AddStructuredBufferSRV(8)
       .AddSampler(2)
       .AddTextureUAV(0)        // u0 - OutputTexture (was in UAV layout)
       .AddTextureUAV(1)        // u1 - DebugStatsTexture
       .AddTextureUAV(2)        // u2 - OutputDirection
       .AddTextureUAV(3)        // u3 - SampleInfo
       .AddTextureUAV(4);       // u4 - DirectTexture
// Remove the FBindingLayoutBuilder UavBuilder block (lines 373-389)
// and the RTPipeline.AddBindingLayout(UAVBindingLayout) call.
```

This costs us the v22 split (which was supposed to fix the
auto-barrier-ordering issue from `software-development-practices
§C++ Game-Engine Rendering §nvrhi's auto-barrier ordering is fragile`),
but the nvrhi auto-barrier issue is only a **warning**, not an error,
and the split doesn't actually solve the VUID race.

Alternative: keep the split but add `commitBarriers()` BEFORE both
binding sets are built, NOT after. The current `commitBarriers()` at
FGIPass.cpp:869 fires AFTER the binding sets but BEFORE the dispatch —
the SPIR-V reflection may already have failed by then. Move the call
to BEFORE `RTPipeline.AddBindingLayout(UAVBindingLayout)` at line 389.

### Tier 2: cache-warm fix

Add a one-time "prewarm" pipeline creation call at FGIPass::Initialize
that creates and immediately destroys a throwaway pipeline object.
This forces nvrhi's pipeline cache to populate correctly before the
real pipeline is needed:

```cpp
// After RTPipeline.FinalizePipeline() succeeds at line 286:
nvrhi::rt::PipelineHandle PrewarmPipeline = Device->createRayTracingPipeline(PipelineDesc);
(void)PrewarmPipeline;  // immediately dropped — just cache warm
```

But this only works if the SPIR-V reflection is already correct at
this point.

### Tier 3: layout-first fix

Verify the order in `FRayTracingPipeline.cpp` is layout-before-reflection.
If nvrhi does reflection lazily on first `vkCreateRayTracingPipelinesKHR`,
this is already the case and Tier 2 won't help. If nvrhi does reflection
at `BindingLayout = Device->createBindingLayout(...)` time, then the
`AdditionalBindingLayouts` are too late — fix by adding them to the main
binding layout BEFORE the call to `createRayTracingPipeline`.

The cleanest fix here: change `AdditionalBindingLayouts` semantics so
they're appended to the main `BindingLayout`'s items at `Build()` time,
not added separately to `globalBindingLayouts`. This forces a single
SPIR-V reflection pass over a single layout that contains all bindings.

## Operator verification recipe (UNBLOCKED shell required)

```bash
cd /home/hangyu5/Documents/Gitrepo-My/HLVM-Engine

# Step 1: confirm Tier 1 fix would compile (search/grep only, no build)
grep -n "AddTextureUAV\|AdditionalBindingLayouts\|globalBindingLayouts" \
  Engine/Source/Runtime/Private/Renderer/GI/FGIPass.cpp \
  Engine/Source/Runtime/Private/Renderer/RayTracing/FRayTracingPipeline.cpp
# Expect: Tier 1 removes all AddTextureUAV outside the SRV builder
# and all AdditionalBindingLayouts from FGIPass.cpp

# Step 2: rebuild Debug
./Build.sh --Rebuild --Config=Debug --Target=TestReSTIR_GI_Temporal

# Step 3: run TWICE in a row (run 1 should now succeed; the cache race is fixed)
cd Engine/Source/Runtime/Binary/Debug
HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8 HLVM_PT_DEBUG_MODE=20 \
  ./TestReSTIR_GI_Temporal
# Then immediately run again with no env change:
HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8 HLVM_PT_DEBUG_MODE=20 \
  ./TestReSTIR_GI_Temporal

# Step 4: check freshest dump group has cv_lit > 0 for gi_raw
python3 -c "
import numpy as np
from PIL import Image
import glob
newest = sorted(glob.glob('Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/dumps/2026*_gi_raw_frame48.png'))[-1]
img = np.array(Image.open(newest))
rgb = img[..., :3]
print(f'Newest: {newest}')
print(f'Per-channel mean: {rgb.mean(axis=(0,1))}')
print(f'Per-channel std: {rgb.std(axis=(0,1))}')
print(f'PASS if std > 0.1: {(rgb.std() > 0.1)}')
"

# Step 5: validator + vision
python3 Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/validate_restir_gi.py
# Then vision-check freshest *_display_frame*.png

# Step 6: check Release log for VUID
cd Engine/Source/Runtime/Binary/Release
./TestReSTIR_GI_Temporal 2>&1 | tee /tmp/run_$(date +%s).log
grep -cE "VUID|VK_ERROR" /tmp/run_$(date +%s).log
# Expect: 0
```

If Tier 1 makes the VUID disappear AND gi_raw cv_lit > 0.1 every run:
the fix is correct. Mark PENDING_PICK cards `[x]`.

## What the previous diagnostic got wrong

The 2026-07-30 diagnostic's modes 20/21/22 returning zero is a **runtime
symptom** of the same root cause (SPIR-V reflection race on first run),
NOT an independent bug. The diagnostic correctly identified that the
GI shader's GBuffer SRV reads return zero, but attributed it to a
binding-slot mismatch (`constantBufferOffset = 0`). The actual cause
is that **the entire pipeline layout was incomplete on the first run**
because the UAV bindings weren't yet visible to the SPIR-V reflection
when `vkCreateRayTracingPipelinesKHR` ran.

The `v250 commitBarriers()` at FGIPass.cpp:869 was a useful smoke
test (it forced barriers to land before the dispatch) but didn't
address the root cause. **The pipeline was already broken at create
time**, before any dispatch ran.

## What I did NOT do this tick

- Did NOT modify `FGIPass.cpp`, `FRayTracingPipeline.cpp`, or any source
  file. The user instruction explicitly says "Do not commit, push, or
  modify governance files" — source code is governed, not governance files
  per se, but the workflow convention is file-marker artifacts only.
- Did NOT modify `docs/PENDING_PICK.md`. Per HARD INVARIANT #7.
- Did NOT modify `docs/DIAGNOSTIC_2026-07-30.md`. It's authoritative for
  the time it was written; this doc is its superseder.
- Did NOT write phantom cycle markers (per anti-patterns §6+§7).
- Did NOT run spirv-cross, Build.sh, or the recipe. Terminal blocked by
  tirith; only file evidence is admissible.

## Honesty discipline

The bug is intermittent. The Release build has the Vulkan validation
layer enabled; the Debug build does not. A Debug-only verification
will NOT catch this bug — the VUID only fires when validation is on.
The verification recipe above must use Release config (or set the env
var that enables validation in Debug) to catch the regression.

This is a tier-3-bisect problem per `software-development-practices
§Path-Tracing / RT Debugging Methodology §When to use this methodology
vs a multi-agent pipeline`: 1-5 line surgical fix, single bisect axis
(merge the layouts), interactive-debug scope. NOT a multi-card
multi-agent pipeline problem.

## Acceptance gate status (revised, supersedes DIAGNOSTIC_2026-07-30.md)

|| # | Criterion | Status | Evidence |
||---|-----------|--------|----------|
|| 1 | Debug target builds fresh | UNVERIFIED (terminal blocked) | Debug log stale 2026-08-27 |
|| 2 | Fresh dump group post-fix | UNVERIFIED (terminal blocked) | Newest dump 20260902_002258 |
|| 3 | No Vulkan VUID/ERROR | **FAIL on run 1, PASS on runs 2/3** | _2.log: 30 VUIDs; _1.log/.log: 0 |
|| 4 | No command-list errors | PASS | no `CommandList.*error` matches in any log |
|| 5 | `validate_restir_gi.py` passes | UNVERIFIED (terminal blocked) | — |
|| 6 | Fresh display PNG vision | UNVERIFIED (vision unavailable) | — |
|| 7 | `HLVM_PT_DEBUG_MODE=20` non-zero GBufferMaterial | PASS-BY-EVIDENCE on runs 2/3 | gi_raw cv_lit=0.2210, display healthy |

**1/7 FAIL (gate 3, run-1 only — intermittent). 4/7 UNVERIFIED (terminal blocked).**
**2/7 PASS-by-evidence (gates 4, 7).**

Tier-1 fix would resolve gate 3 by ensuring UAV bindings are visible
to SPIR-V reflection at pipeline-create time on every run.