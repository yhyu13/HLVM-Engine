# Tasks: Rendering Correctness Gate (v2)

Status legend: DONE / IN PROGRESS / PENDING / BLOCKED.
Updated 2026-11-10. The v1 → v2 changes are documented in
`docs/RENDERING_SPEC_CRITIQUE_2026-11-09.md`.

| ID | Task | Owner | Depends on | Status | Evidence |
|---|---|---|---|---|---|
| RC-01 | Image metrics library + negative controls | S0 | — | DONE | `TestImageMetrics`: 10 tests / 41 assertions, 2 repeats, PASSED |
| RC-02 | Structural gate in `TestPathTraceGI` | S1 | RC-01 | DONE | 16f: lag1 0.7781, lag1v 0.7654, HF 0.2465, refCorr 0.6145 → PASS |
| RC-03 | Convergence assertion (frame 4 vs final) | S1 | RC-02 | DONE | 0.4456/0.4381/0.5630 → 0.7781/0.7654/0.2465 |
| RC-04 | `AccumAvg` normalized dump | S1 | — | DONE | `AccumAvg_frame0016.png` produced |
| RC-05 | Documentation correction | S2 | RC-02 | DONE | appended to `docs/INTEGRITY_AUDIT_2026-09-08.md` |
| RC-06 | Structural gate in `TestReSTIR_GI_Temporal` | S3 | RC-01 | DONE | lag1 0.9990, lag1v 0.9989, HF 0.0052 → PASS; readback failure fails closed |
| RC-08 | Shader blob drift guard | S4 | — | DONE | `Scripts/check_shader_blobs.py`: 17 configs / 84 blobs, 0 failures; tampered blob negative control exit 1 |
| RC-09 | Full Common + Runtime regression | S5 | RC-01..RC-08 | DONE | Common 17/17 exit 0 (`/tmp/common_suite2.log`); Runtime 45 binaries exit 0 (`/tmp/runtime_suite3.log`) |
| RC-10 | Gate coverage in `TestCornellBoxGI` + `TestRTShadowsGBuffer` | S6 | RC-01, RC-02 | DONE | Cornell: 0.6570/0.9971/0.9990/0.0105; RTShadows: 0.1831/0.9483/0.9413/0.1033; both negative controls exit 1 |
| RC-11 | Single cached readback in the final gate | S1 | RC-02 | DONE | three accessors share `EnsureFinalDisplayReadback()` |

Implementation completion: **10/10 tasks DONE**. The spec is **in review**,
not delivered: the files are uncommitted and no PR exists.

## Delivery gates (pending user authorization)

| Gate | Task | Status | Evidence |
|---|---|---|---|
| D0 | Stage untracked deliverables: `specs/`, `ImageMetrics.h`, `TestImageMetrics.cpp`, `Scripts/check_shader_blobs.py`, `docs/TESTING.md`, modified tests | PENDING | `git status` shows `??` / ` M`; a fresh clone loses the gate |
| D1 | Decide and commit/revert the 176-line `FGIPass` fix | PENDING | diff preserved; no commit authorization |
| D2 | Open PR with `Refs #N` (never Closes/Fixes/Resolves) | PENDING | no PR |
| D3 | Independent review with APPROVED, reviewed SHA, rerun evidence | PENDING | no review |

## Negative controls (must keep failing)

| Control | Command | Required result | Last result |
|---|---|---|---|
| Noise frame rejected | `HLVM_PT_ACCUM_FRAMES=1 ./TestPathTraceGI` | exit 1, "horizontal lag-1 correlation too low" | exit 1, PASS (rejected) |
| Black frame rejected | `TestImageMetrics` | `image_metrics_black_frame_is_rejected` passes | PASS |
| Flat frame rejected | `TestImageMetrics` | `image_metrics_flat_frame_is_rejected` passes | PASS |
| Noise image rejected | `TestImageMetrics` | `image_metrics_noise_frame_is_rejected` passes | PASS |
| Vertical/horizontal stripes rejected | `TestImageMetrics` | `image_metrics_vertical_lag1_detects_horizontal_stripes` passes | PASS |
| Inverted scene rejected by layout profile | `TestImageMetrics` | `image_metrics_layout_rule_is_scene_specific` passes | PASS |
| Shader drift detected | tamper `TestPathTraceTriangle_Data/PathTraceTriangle.sblob`, then `python3 Scripts/check_shader_blobs.py --limit TestPathTraceTriangle` | exit 1, `FAIL: drift` | PASS (restored after the check) |
| Cornell black frame rejected | `HLVM_CORNELL_FORCE_BLACK=1 ./TestCornellBoxGI` | exit 1, mean luminance below threshold | PASS (exit 1) |
| RTShadows black frame rejected | `HLVM_RTSHADOWS_FORCE_BLACK=1 ./TestRTShadowsGBuffer` | exit 1, mean luminance below threshold | PASS (exit 1) |

## Verification evidence (2026-11-09)

| Check | Command | Exit | Key output |
|---|---|---|---|
| Metrics unit test | `./Build.sh --Module=Common --Config=Debug --Target=TestImageMetrics --Test --TestRepeatNum=2` | 0 | 10 tests / 41 assertions, `TEST SUITE PASSED` |
| Positive render | `HLVM_DUMP_PTGI=1 ./TestPathTraceGI` | 0 | `mean=0.8565 std=0.0337 lag1=0.7781 lag1v=0.7654 hf=0.2465 refCorr=0.6145` |
| Negative render | `HLVM_PT_ACCUM_FRAMES=1 ./TestPathTraceGI` | 1 | `Structural gate failed: horizontal lag-1 correlation too low` |
| ReSTIR | `HLVM_RGI_MINIMIZED=1 ./TestReSTIR_GI_Temporal` | 0 | `mean=0.5365 lag1=0.9990 lag1v=0.9989 hf=0.0052` |
| Shader blobs | `python3 Scripts/check_shader_blobs.py` | 0 | 17 configs / 84 blobs, 0 failures; tampered blob negative control exit 1 |
| Common suite | `./Build.sh --Module=Common --Config=Debug --Test --TestRepeatNum=1` | 0 | 17 test binaries passed |
| Runtime suite | `./Build.sh --Config=Debug --Test --TestRepeatNum=1` | 0 | 45 test binaries, 45 `Test cmd:` runs, 0 failure lines; all four gated tests pass |
| Cornell positive | `./TestCornellBoxGI` | 0 | `mean=0.6570 lag1=0.9971 lag1v=0.9990 hf=0.0105` |
| Cornell negative | `HLVM_CORNELL_FORCE_BLACK=1 ./TestCornellBoxGI` | 1 | `mean luminance below threshold (black frame)` |
| RTShadows positive | `./TestRTShadowsGBuffer` | 0 | `mean=0.1831 lag1=0.9483 lag1v=0.9413 hf=0.1033` |
| RTShadows negative | `HLVM_RTSHADOWS_FORCE_BLACK=1 ./TestRTShadowsGBuffer` | 1 | `mean luminance below threshold (black frame)` |

## Not done / next session

1. **Delivery gates.** The `FGIPass` fix is still uncommitted; committing it
   requires explicit user authorization. No PR exists, so nothing is in
   review.
2. **Core-library hardening.** The systematic review found separate issues
   (allocator lifetime, refcount ordering, CVar races, packed-file crashes,
   cross-module ctest path). They are specified in
   `specs/core-engine-hardening/` in the review worktree, not in this spec.
3. **Wrapper false failure.** `Build.sh --Test` can report a false failure for
   `TestSceneGraphSimple` under parallel load. Rerunning the suite alone
   passed. Tracked as CE-F07/CE-09 in the core review.

> Disclaimer: This output was generated with AI assistance. It is intended only for information organization and research reference and does not constitute professional advice or a basis for decision-making.
