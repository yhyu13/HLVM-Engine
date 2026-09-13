# P2 Roadmap Status Refresh — 2026-09-07

**Re-anchors:** `docs/FEATURE_ROADMAP_2026-09-01.md` P2 band against current source.
**Method:** fresh-context explore agent, verdict per item with file:line anchors.
Pairs with `docs/ROADMAP_REFRESH_2026-09-03.md` (P1 refresh).

**结论先行：P2 的 35 项里，4 项实为 DONE、7 项 PARTIAL、24 项确认 NEW。
没有任何 P2 项阻塞其他工作，也没有从 P2 浮现出新的 P0。
编号注意：roadmap 文档的 P2 编号段（P2-61..100）与下面的特性名对照是按特性名锚定的，
文档里该段的"全部 NEW"盖章是被纠正的对象。**

## Actually DONE (roadmap said NEW)

| Item | Anchor | Evidence |
|------|--------|----------|
| P2-90 SceneGraph dirty-flag transforms | `SceneGraph/FNode.h:27-31,101` | `EDirtyState`/`MarkDirty`/`UpdateWorldTransform` + dedicated `node_dirty_flag_propagation` test |
| P2-94 FrameProfilerUI | `FGPUProfiler.h:68` | `DrawUI()` per-pass GPU times in ImGui, wired in `TestSponzaDeferred.cpp:298` |
| P2-98 ShaderVariantAutomation | `ShaderLibrary.h` | sblob permutation cache, macro-order-independent keys, `TestShaderPermutations.cpp:26` loads all 4 deferred-lighting permutations |
| P2-100 APIDocGenerator | `Document/Engine/Doxygen/` | Doxyfile + build script + generated html site (note: output looks stale — documents `_Deprecated` RHI) |

## PARTIAL (something exists, feature incomplete)

| Item | Gap |
|------|-----|
| P2-68 SkyAtmosphere | Procedural gradient sky exists only inside RT-GI test shaders (`CornellBoxGI.hlsl:348 SampleSky`); no renderer pass |
| P2-80 ReflectionProbes | `NumLightProbes` field exists but "not fully implemented" per its own comment; never populated (`FLightingConstants.h:95-110`) |
| P2-82 MeshShader | `VK_*_MESH_SHADER` in the optional extension list only (`DeviceManagerVk.h:235,241`); no mesh/task shader or pipeline |
| P2-86 VRS | Extension named optional; deprecated VRS plumbing hard-disabled |
| P2-95 MemoryTrackerUI | `FTextureCache::DrawUI()` fully implemented, **zero call sites**; `FMemoryBudget` wired into caches |
| P2-96 FrameCaptureAnalysis | `FRenderPassDumper`/`FImageDump` readback+dump infra used by tests; no RenderDoc/PIX |
| P2-97 AutomatedVisualTest | MSE-vs-golden compare + one golden PNG exist, but env-gated, logs-only (never fails the test), exactly 1 call site (`TestSponzaDeferred.cpp:245`, return value ignored) |

## Confirmed NEW (nothing in source, not even stubs)

P2-66 VolumetricLighting, P2-67 Cloud, P2-69 Water, P2-70 Terrain, P2-71 Foliage,
P2-72 ParticleGPU, P2-73 Decal, P2-74 Hair, P2-75 Eye/Skin, P2-76 GPU skinning
(`SkeletalMesh.h` is an empty placeholder), P2-77 VSM, P2-78 VolumetricShadow,
P2-79 GIVolume (GI is ray passes only), P2-81 LightMapBake (lightmap UVs are
remapped to AO), P2-83 Nanite, P2-84 WorkGraphs, P2-85 GPU culling,
P2-87 MultiView, P2-88 HDR10 (swapchain is 8-bit sRGB,
`DeviceManagerVk3_SwapChain.cpp:99-123`), P2-89 DLSS/FSR (note: `FSSRPass` is
screen-space reflections, NOT FidelityFX SR), P2-91 LODStreaming,
P2-92 MultiThreaded cmd recording, P2-93 MultiGPU, P2-99 coverage flags.

## Cheapest available completions (P2-tier, NOT executed — "only exec P0")

1. **P2-95**: one call — `TextureCache::DrawUI()` next to `Profiler->DrawUI()`
   in `TestSponzaDeferred.cpp:298`.
2. **P2-97**: promote `CompareAgainstReference` from log-only to an asserted
   gate at its single call site (`TestSponzaDeferred.cpp:245`).

## P0 status after this refresh

Baseline re-verified green today (Common 15/15, Runtime 45/45, true exit
codes via blocking shell). Nothing in P2 is a foundational blocker. The P0
tier remains empty; real gaps sit in P1 (CSM P1-24, selectable PCF P1-23,
GI-into-frame-renderer P1-29..31, asset pipeline P1-40/42/43/44, observability
P1-52/53/56).

LastVerified: 2026-09-07 (P2 band; P1 refresh 2026-09-03 still stands).
