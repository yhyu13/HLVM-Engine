# Acceptance: Rendering Correctness Gate (v2)

Date: 2026-11-10
Base: `rhi2` @ `5e1c76b` (uncommitted spec work; review worktree
`docs/systematic-review-core-engine-lib` at the same commit)
Environment: Linux, NVIDIA RTX 3090, Vulkan 1.3.242, Debug unless stated.

## Status

**In review.** All 10 implementation tasks are DONE. The files are
uncommitted and no PR exists, so the spec is not delivered. Delivery gates
D0–D3 are listed at the end.

## Executed checks

| Check | Command | Result |
|---|---|---|
| Metrics unit tests | `./Build.sh --Module=Common --Config=Debug --Target=TestImageMetrics --Test --TestRepeatNum=2` | exit 0; 10 tests, 41 assertions; `TEST SUITE PASSED` |
| Positive render gate | `HLVM_DUMP_PTGI=1 ./TestPathTraceGI` | exit 0; mean 0.8565, std 0.0337, lag1 0.7781, lag1v 0.7654, HF 0.2465, refCorr 0.6145 |
| Convergence assertion | same run | early(f4) lag1 0.4456 / lag1v 0.4381 / HF 0.5630 → final 0.7781 / 0.7654 / 0.2465 |
| Negative control | `HLVM_PT_ACCUM_FRAMES=1 ./TestPathTraceGI` | exit 1; "horizontal lag-1 correlation too low (noise-dominated frame)" |
| ReSTIR gate | `HLVM_RGI_MINIMIZED=1 ./TestReSTIR_GI_Temporal` | exit 0; mean 0.5362, lag1 0.9988, lag1v 0.9988, HF 0.0053 |
| Cornell gate | `./TestCornellBoxGI` | exit 0; mean 0.6570, lag1 0.9971, lag1v 0.9990, HF 0.0105; swapped layout profile |
| Cornell negative | `HLVM_CORNELL_FORCE_BLACK=1 ./TestCornellBoxGI` | exit 1; "mean luminance below threshold (black frame)" |
| RTShadows gate | `./TestRTShadowsGBuffer` | exit 0; mean 0.1831, lag1 0.9483, lag1v 0.9413, HF 0.1033 |
| RTShadows negative | `HLVM_RTSHADOWS_FORCE_BLACK=1 ./TestRTShadowsGBuffer` | exit 1; "mean luminance below threshold (black frame)" |
| Shader drift guard | `python3 Scripts/check_shader_blobs.py` | 17 configs / 84 blobs, 0 failures; warnings: generated source-tree `GIPathTracing.sblob`, stale tracked `SSAO_cs.sblob` |
| Shader drift negative | tamper `PathTraceTriangle.sblob`, run with `--limit TestPathTraceTriangle` | exit 1; `FAIL: drift`; blob restored |
| Common suite | `./Build.sh --Module=Common --Config=Debug --Test --TestRepeatNum=1` | 17/17 test binaries, exit 0 |
| Runtime Debug suite | `./Build.sh --Config=Debug --Test --TestRepeatNum=1` | 45 test binaries, exit 0; all four gated tests pass |

The earlier 2026-11-09 run also exercised RelWithDebInfo and Release Runtime
suites (accepted in `spec-review.md`); the 2026-11-10 rerun above is Debug
only. The `Build.sh` wrapper can report a false failure under parallel load
(CE-F07); the rerun alone was clean.

## Visual evidence

| Artifact | Path | Meaning |
|---|---|---|
| Contact sheet (1f vs 16f vs reference/accum) | `Engine/Source/Runtime/Test/TestPathTraceGI_Data/dumps/verify_contact_sheet_2026-11-09.png` | 1-frame noise rejected; 16-frame structure passes; raw Accum clips; AccumAvg is usable |
| Contact sheet (four gated tests) | `Engine/Source/Runtime/Test/TestPathTraceGI_Data/dumps/verify_contact_sheet_rc10_2026-11-09.png` | PathTraceGI 16f/1f, CornellBoxGI, RTShadowsGBuffer |
| Cornell final gate image | `Engine/Source/Runtime/Test/TestCornellBoxGI_Data/dumps/gate_final.png` | Green left / red right (swapped camera profile) |
| RTShadows frame | `Engine/Source/Runtime/Test/TestRTShadowsGBuffer_Data/dumps/2026-11-10_00-28-42_281_frame0004.png` | Sponza with RT shadows |

Independent PNG measurement (numpy, 8-bit basis) matches the logged float
metrics: 16f mean 0.8545 vs 0.8565, lag1 0.7776 vs 0.7781, HF 0.2470 vs
0.2465; 1f mean 0.8310 vs 0.8329, lag1 0.1405 vs 0.1406, HF 0.8544 vs
0.8544.

## Delivery gates

| Gate | Task | Status |
|---|---|---|
| D0 | Stage `specs/`, `ImageMetrics.h`, `TestImageMetrics.cpp`, `Scripts/check_shader_blobs.py`, `docs/TESTING.md`, and the modified test files | PENDING |
| D1 | Decide and commit/revert the 176-line `FGIPass` fix | PENDING |
| D2 | Open PR with `Refs #N` | PENDING |
| D3 | Independent review with APPROVED and reviewed SHA | PENDING |

## Known limitations

- Coverage is four render tests; the rest still return true without measuring
  an image.
- RC-04 writes `AccumAvg` but does not assert it is non-clipped.
- The ReSTIR thresholds are loose; they catch catastrophic regressions.
- `Scripts/check_shader_blobs.py` warns on the generated source-tree
  `GIPathTracing.sblob` and the stale `SSAO_cs.sblob`; neither is drift.
- The full-suite wrapper's log-grep can report a false failure; use the
  per-test exit codes until CE-F07 is fixed.

> Disclaimer: This output was generated with AI assistance. It is intended only for information organization and research reference and does not constitute professional advice or a basis for decision-making.
