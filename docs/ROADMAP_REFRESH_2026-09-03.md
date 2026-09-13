# Feature Roadmap Status Refresh — 2026-09-03

**Re-anchors:** `docs/FEATURE_ROADMAP_2026-09-01.md` P1 section against current source.
**Method:** fresh-context explore agent verified each item with file:line anchors; the
main-rerender wiring grep is `FDeferredFrameRenderer.cpp` (dispatch chain:
Shadow→GBuffer→SSAO→BilateralBlur→ContactShadows→Lighting→SSR→TAA→MotionBlur→DOF→Bloom→Exposure→ToneMap→LensEffects→Blit).
**Verdict key:** DONE = implemented AND wired into `FDeferredFrameRenderer` (CVar
default ON) or has a dedicated passing test; PARTIAL = exists but test-only /
not integrated; NEW = nothing in source.

**结论先行：P1 的 35 项里 12 项状态过时（实为 DONE），7 项确认未开工（NEW），其余 PARTIAL 维持。引擎的延迟渲染后处理链比 roadmap 记录的完整得多。**

## Corrections (stale → verified)

| Item | Was | Now | Anchor |
|------|-----|-----|--------|
| P1-16 TAA | NEW | **DONE** | `FDeferredFrameRenderer.cpp:520,1219`, CVar `r_TAA` default true `:40` |
| P1-17 ToneMapping | NEW | **DONE** | `FDeferredFrameRenderer.cpp:1422`; `TestToneMapping.cpp:354` |
| P1-18 Bloom | NEW | **DONE** | `FDeferredFrameRenderer.cpp:1352`, CVar `:74` |
| P1-19 ExposureAdaptation | NEW | **DONE** | `FDeferredFrameRenderer.cpp:568,1382` |
| P1-20 MotionBlur | NEW | **DONE** | `FDeferredFrameRenderer.cpp:532,1272` |
| P1-21 DOF | NEW | **DONE** | `FDeferredFrameRenderer.cpp:544,1316` |
| P1-22 LensEffects | NEW | **DONE** | `FDeferredFrameRenderer.cpp:556,1458` |
| P1-25 ContactShadows | NEW | **DONE** | `FDeferredFrameRenderer.cpp:157,950` |
| P1-26 SSR | PARTIAL | **DONE** | `FDeferredFrameRenderer.cpp:137,1160` |
| P1-34 SSAO (HBAO) | PARTIAL | **DONE** | `FDeferredFrameRenderer.cpp:123,888`; `Shader/HBAO_cs.hlsl:16-17` |
| P1-38 JointBilateralUpsample | NEW | **DONE** | `FDeferredFrameRenderer.cpp:130,899-907` (SSAO full-res upsample) |
| P1-41 Shader hot-reload | NEW | **DONE** | `FDeferredFrameRenderer.cpp:174,351,379-383`; `TestShaderLibrary.cpp:75` |
| P1-47 PBR material | PARTIAL | **DONE** | `PBRMaterial.h:19-39`; Cook-Torrance GGX in `SponzaDeferredLighting_cs.hlsl:44-70` |
| P1-51 CVar browser | NEW | **DONE** | `FCVarBrowser.cpp:14-180`; drawn in `TestSponzaDeferred.cpp:300` |

## Confirmed genuinely NEW (no implementation)

| Item | Evidence |
|------|----------|
| P1-24 Cascaded shadow maps | `ShadowCascades[4]` field exists (`FLightingConstants.h:55`) but is never populated |
| P1-28 Screen-space GI | zero `SSGI`/`ScreenSpaceGI` matches in `Engine/Source` |
| P1-40 Native glTF loader | only Assimp path (`Scene3DLoader.cpp:200`) |
| P1-42 Asset packing (.pak) | only low-level `FPackedFileHandle`, no asset archive |
| P1-44 Mesh LOD generation | no LOD symbols outside deprecated headers |
| P1-53 RenderDoc integration | no capture/annotation code in Engine |
| P1-56 Pipeline statistics queries | only a deprecated enum value |

## PARTIAL that stays PARTIAL (test-only or missing a sub-feature)

- P1-23 PCF: fixed PCF-2x2 hard-coded in lighting shader (`SponzaDeferredLighting_cs.hlsl:116-143`), no selectable kernel; RT shadows test-only.
- P1-27 RT reflections: `FRTReflectionsPass` lives inside the test file only.
- P1-29/30/31 ReSTIR/ReBLUR/FGIPass: full dispatches exist, exercised only by GI tests, not in `FDeferredFrameRenderer`.
- P1-37 BilateralDenoise: GI-test-only.
- P1-43 Async texture streaming: works, but **no priority mechanism** (0 priority hits).
- P1-45 Mesh dedup: keyed `(ScenePath, MeshIndex)`, not content-based; instancing off by default.
- P1-46 Bindless texture cache: used by RT pipeline + tests; main deferred path is classic bindings.
- P1-52 Tracy: macros exist, runtime passes not instrumented.
- P1-54 Frame-time histogram: overlay has per-pass bars, no rolling histogram.
- P1-55 GPU memory budget: software accounting in caches, not device-memory query.
- P1-57 CI matrix: Linux GCC/Clang + Windows MSVC; **no macOS lane**.

## What this means for the next P0/P1 pick

The deferred renderer's post-process chain is complete. The real gaps are now:
1. **Shadow quality** — no CSM (P1-24), no selectable PCF (P1-23).
2. **GI integration** — ReSTIR/ReBLUR/FGIPass are proven in tests but not in the frame renderer (P1-29..31).
3. **Asset pipeline** — no pak (P1-42), no LOD (P1-44), no native glTF (P1-40), no streaming priority (P1-43).
4. **Observability** — no RenderDoc (P1-53), no pipeline stats (P1-56), Tracy not instrumented (P1-52).

LastVerified: 2026-09-03 (P1 section only; P2 not re-anchored this round).
