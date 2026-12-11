# Spec: Rendering Correctness Gate (v2)

| Field | Value |
|---|---|
| Base branch | `rhi2` (the spec's original base). Deviation from the `AGENTS.md` `main` default is recorded: a `main`-based worktree would drop the uncommitted spec work. The review worktree is `docs/systematic-review-core-engine-lib` at `5e1c76b`; no commit was made. |
| Status | In review — implementation tasks done (RC-10 completed); delivery gates pending user authorization |
| Created | 2026-11-08 |
| Updated | 2026-11-09 |
| Source of truth | this file; `tasks.md` tracks execution |
| Critique of v1 | `docs/RENDERING_SPEC_CRITIQUE_2026-11-09.md` (review worktree) |

## Problem

The rendering tests reported PASSED while the only measured signal was mean
luminance. Mean luminance cannot distinguish a correct image from white noise:
a 1-frame path-traced frame has mean 0.8329 and a 16-frame converged frame has
mean 0.8565, yet their lag-1 neighbour correlations are 0.1406 and 0.7781.
The 1-frame frame is pure sampling noise and still passed the historical gate.

Three classes of failure were invisible to CI:

1. A noise-dominated or partially converged frame.
2. A flat / washed-out frame.
3. A frame that is structurally plausible but the wrong scene.

The same weakness let the autonomous scoring loop claim "measured evidence"
for 60+ cycles while never measuring an image.

## Measured facts (evidence)

Environment: Linux, Vulkan device present, Debug build, `rhi2` HEAD `5e1c76b`
plus the uncommitted gate implementation. Measurements from 2026-11-09.

| Case | mean | std | lag-1 H | lag-1 V | HF share | ref corr | verdict |
|---|---|---|---|---|---|---|---|
| 1 frame (negative control) | 0.8329 | 0.0766 | 0.1406 | 0.1384 | 0.8544 | — | must FAIL |
| 16 frames (test default) | 0.8565 | 0.0337 | 0.7781 | 0.7654 | 0.2465 | 0.6145 | PASS |
| 64 frames | 0.8576 | 0.0309 | 0.9316 | 0.9174 | 0.0991 | 0.6106 | PASS |
| CPU reference (direct) | 0.4226 | 0.2448 | 0.9978 | — | ~0 | 1.000 | reference |
| ReSTIR display | 0.5365 | 0.1361 | 0.9990 | 0.9989 | 0.0052 | — | PASS |
| CornellBoxGI display | 0.6570 | 0.0722 | 0.9971 | 0.9991 | 0.0104 | — | PASS |
| RTShadowsGBuffer display | 0.1831 | 0.1827 | 0.9483 | 0.9413 | 0.1033 | — | PASS |

The 64-frame display is a correct Cornell box (red wall left, green wall
right, grey back wall). The CPU reference is *direct lighting only*, so its
absolute brightness is not comparable to the full-GI display; only structure
is compared.

## Requirements

### RC-01 — Structural image metrics library (DONE)

`Engine/Source/Common/Public/Test/ImageMetrics.h`, header-only:

- `Compute(RGBA, W, H)` → mean, stddev, horizontal lag-1, vertical lag-1,
  high-frequency variance share, saturated fraction, left/centre/right region
  means.
- `DownsampledPearson(A, B, W, H)` → block-averaged structural correlation.
- `Evaluate(metrics, thresholds)` → pass/fail with a human-readable reason.
- `EvaluateLayout(metrics, ESceneLayout)` → optional scene-specific region rule.

Acceptance: `TestImageMetrics` has 10 tests / 41 assertions, two repeats, and
rejects black, flat, noise, horizontal-stripe, and inverted-layout images;
accepts a structured image. Evidence: `TestImageMetrics.log`,
`TEST SUITE PASSED`.

Implementation notes:

- `Lag1Vertical` closes the horizontal-only blind spot; a frame with
  horizontal scanline noise fails on the vertical axis.
- `HighFreqShare` uses an integral-image box mean so every pixel contributes,
  including partial 8x8 blocks at non-multiple-of-8 resolutions.
- Layout is a scene profile (`Any` vs `CornellBox`), not a hardcoded check in
  the test.

### RC-02 — Structural gate in `TestPathTraceGI` (DONE)

Replace the mean-luma-only gate with:

- metrics gate: mean > 0.01, stddev > 0.02, lag-1 H ≥ 0.30, lag-1 V ≥ 0.30,
  HF share ≤ 0.75, saturated fraction ≤ 0.50;
- scene-layout gate: `ESceneLayout::CornellBox` (left R > G, right G > R);
- reference gate: when a CPU reference exists, downsampled correlation ≥ 0.40;
  absence of a reference is detected by `HasCPUReference()`, not by a zero
  correlation value;
- one cached final readback shared by mean, metrics, and correlation.

Acceptance: 16-frame run passes; 1-frame run exits 1 with
`Structural gate failed: horizontal lag-1 correlation too low`.

### RC-03 — Convergence assertion (DONE)

Capture display metrics at the first frame `>= 4` and again at the final frame.
Require final lag-1 H, lag-1 V increase and final HF share decrease. A
multi-frame run with no early sample fails instead of silently skipping. The
final gate independently applies the RC-02/RC-06 mean, stddev, and saturated
fraction thresholds; the convergence comparison only covers the noise metrics.

Evidence: `early(f4) lag1=0.4456 lag1v=0.4381 hf=0.5630 -> final
lag1=0.7781 lag1v=0.7654 hf=0.2465`.

### RC-04 — Normalized accumulation dump (DONE)

`Accum` is an HDR sum; written as 8-bit PNG it clips to pure white for any
frame count > 2. Dump `AccumAvg = Accum / FrameCount` alongside it so the
evidence image is meaningful. `Accum` is kept for range diagnostics.

### RC-05 — Documentation correction (DONE)

Append-only correction in `docs/INTEGRITY_AUDIT_2026-09-08.md`:

- the `Binding 384` errors belong to `TestReSTIR_GI_Temporal` at
  2026-09-13 22:07, before `rhi2` HEAD at 22:16;
- `TestPathTraceGI` passed at 22:27 with mean 0.8565;
- the scoring loop's real defect is the absence of a structural metric, not a
  black engine.

### RC-06 — Structural gate in `TestReSTIR_GI_Temporal` (DONE)

The test previously returned `true` unconditionally after the message loop.
It now reads back the final display and requires the RC-02 default mean/
stddev/saturated-fraction checks plus lag-1 H ≥ 0.60, lag-1 V ≥ 0.60, and HF
share ≤ 0.40. A readback failure is a test failure (fail closed), not a
skipped gate.

Evidence: measured 0.9990 / 0.9989 / 0.0052, `TEST SUITE PASSED`.

### RC-08 — Shader blob drift guard (DONE)

`Scripts/check_shader_blobs.py`:

- parses the generated `Engine/Source/Runtime/CMakeLists.txt` for every
  `SHADERMAKE_CMD` block (the build flags are the source of truth);
- copies each config directory into a temp sandbox, recompiles with ShaderMake
  and `slangc`, and compares the generated `.sblob` bytes with the tracked
  blobs;
- treats a generated blob in a source-tree helper config as a warning (the
  consuming `Test/<Name>_Data` directory is the tracked contract) and a
  missing counterpart in a Test data directory as a failure;
- reports a tracked blob that is no longer produced as a warning; `--strict`
  makes both warning classes fatal.

Acceptance: `python3 Scripts/check_shader_blobs.py` → 17 configs, 84 blobs,
0 failures (warnings: generated source-tree `GIPathTracing.sblob`, stale
tracked `SSAO_cs.sblob`). Negative control: flipping one byte in
`TestPathTraceTriangle_Data/PathTraceTriangle.sblob` produces
`FAIL: drift ...` and exit 1 (verified 2026-11-10).

Usage:

```bash
./GenerateCMakeProjects.sh
python3 Scripts/check_shader_blobs.py
```

### RC-09 — Full Common + Runtime regression (DONE)

Canonical commands, run 2026-11-09:

```bash
./Build.sh --Module=Common --Config=Debug --Test --TestRepeatNum=1   # 17/17, exit 0
./Build.sh --Config=Debug --Test --TestRepeatNum=1                  # 45 test binaries, exit 0
```

Evidence: `/tmp/common_suite2.log` (Common after the layout-profile change)
and `/tmp/runtime_suite3.log` (Runtime after RC-10; all four gated tests
pass). An earlier run overlapped a concurrent RelWithDebInfo suite and
reported a false failure for `TestSceneGraphSimple` whose own log showed
`Passed 23.86 sec`. The wrapper's log-grep result is
known to be fragile; the sequential `ctest` result and the per-test binaries
are the authority. See CE-F07/CE-09 in the core-engine review.

### RC-10 — Coverage expansion (DONE)

Integrated the structural gate into two more render tests:

- `TestCornellBoxGI`: reads back the final display after the message loop,
  applies the metrics gate and a `ESceneLayout::CornellBoxSwapped` profile
  (this test's camera is rotated 180 degrees relative to `TestPathTraceGI`:
  green left, red right). Negative control: `HLVM_CORNELL_FORCE_BLACK=1`.
- `TestRTShadowsGBuffer`: reads back the final HDR display, applies the
  metrics gate with no layout rule (Sponza, rotating light). Negative
  control: `HLVM_RTSHADOWS_FORCE_BLACK=1`.

Both gates are in the same `TestImageMetrics` library, so thresholds and
failure reasons are consistent. The forced-black hooks are test-only paths
that return a black image after readback; they prove the integration rejects
a black frame.

Incidental fix found by the new gate: `TestCornellBoxGI` was rendering a
black image while returning success. The ReSTIR pass bound its 1x1
`DummyReservoir` as a UAV fallback but created it without `isUAV`, so the
device rejected the binding and the dispatch produced black. Fixed in
`FReSTIRPass.cpp` by giving `DummyReservoir` `isUAV=true` and
`UnorderedAccess` initial state (the `DummyGuide` remains an SRV). This was a
real hidden failure, not a test-only issue.

Acceptance evidence:

| Test | Positive (standalone / full suite) | Negative control |
|---|---|---|
| `TestCornellBoxGI` | 0.6570 / 0.5438 mean, 0.9971 / 0.9964 lag1, 0.9990 / 0.9979 lag1v, 0.0105 / 0.0186 hf → exit 0 | `HLVM_CORNELL_FORCE_BLACK=1` → exit 1, "mean luminance below threshold" |
| `TestRTShadowsGBuffer` | 0.1831 / 0.1149 mean, 0.9483 / 0.9001 lag1, 0.9413 / 0.8902 lag1v, 0.1033 / 0.2039 hf → exit 0 | `HLVM_RTSHADOWS_FORCE_BLACK=1` → exit 1, "mean luminance below threshold" |

Both also pass inside the full Runtime suite (`/tmp/runtime_suite3.log`).

### RC-11 — Readback budget (DONE)

The final gate used three readbacks (mean, metrics, reference), each with a
GPU wait. It now uses one cached readback (`EnsureFinalDisplayReadback`), and
the three accessors share it. Evidence: code inspection + positive run.

## Delivery gates (not implementation requirements)

These require explicit user authorization and are outside the spec's
implementation acceptance:

0. **Stage the untracked deliverables (P0).** `specs/`, 
   `Engine/Source/Common/Public/Test/ImageMetrics.h`,
   `Engine/Source/Common/Test/TestImageMetrics.cpp`,
   `Scripts/check_shader_blobs.py`, `docs/TESTING.md`, and the modified test files are untracked
   or modified. A fresh clone loses the gate, the negative controls, and the
   shader guard. The commit slice must include them.
1. Commit the uncommitted `FGIPass` binding fix
   (`Engine/Source/Runtime/Private/Renderer/GI/FGIPass.cpp` / `.h`, 176-line
   diff) deliberately or revert it. The repo red line forbids an agent from
   committing without user instruction. The fix is not required for the two
   GI tests to pass (verified in the previous session by building HEAD with
   and without it), but it is real work and should not be left ambiguous.
2. Create the PR slice(s) with `Refs #N` (never Closes/Fixes/Resolves).
3. Independent review with an APPROVED comment, reviewed SHA, and the
   verification command rerun.

## Non-goals

- Changing the competition rubric or deleting historical cycle artifacts.
- Changing the path-tracing algorithm.
- Making the GPU display a pixel-exact match of the CPU reference: the CPU
  reference is direct-light only.
- Claiming coverage of render tests outside the four instrumented ones.

## Verification commands

```bash
./GenerateCMakeProjects.sh
./Build.sh --Module=Common --Config=Debug --Target=TestImageMetrics --Test --TestRepeatNum=2
./Build.sh --Config=Debug --Target=TestPathTraceGI
./Build.sh --Config=Debug --Target=TestReSTIR_GI_Temporal
cd Engine/Source/Runtime/Binary/Debug
HLVM_DUMP_PTGI=1 ./TestPathTraceGI          # positive: structural gate passes
HLVM_PT_ACCUM_FRAMES=1 ./TestPathTraceGI    # negative: must exit 1
HLVM_RGI_MINIMIZED=1 ./TestReSTIR_GI_Temporal
python3 Scripts/check_shader_blobs.py
```

## Risks

- Thresholds are calibrated on the Cornell box at 800x600. A different scene
  needs its own profile and negative control (RC-10).
- The reference correlation runs only when the CPU reference is generated
  (dump mode); normal CI still gets structure + layout + convergence. The
  spec must not describe the two paths as equivalent.
- The ReSTIR thresholds are loose (0.60 / 0.40 vs measured 0.9990 / 0.0052);
  they catch catastrophic regressions, not quality regressions.
- The full-suite wrapper's log-grep can report a false failure; use the
  sequential per-test result until CE-F07 is fixed.
- The gate rejects black/flat/noise/wrong-scene frames; it does not prove
  radiometric correctness. An energy test against the CPU reference is future
  work.
- Coverage is four tests (`TestPathTraceGI`, `TestReSTIR_GI_Temporal`,
  `TestCornellBoxGI`, `TestRTShadowsGBuffer`). Other render tests still
  return true without measuring the image.
- RC-04 asserts that `AccumAvg` is written, not that it is non-clipped. The
  retained 16-frame `AccumAvg` is usable (mean 0.7394 on the historical
  float run), but a future regression that clips it would only be caught by
  visual inspection. Add a non-clipped assertion if this becomes a gate.
- `Scripts/check_shader_blobs.py` reports two warnings by default: a
  generated source-tree `GIPathTracing.sblob` (no tracked counterpart) and a
  tracked `SSAO_cs.sblob` that is no longer produced. Neither is drift; the
  `SSAO_cs.sblob` decision is a cleanup, not an acceptance blocker.
- The `TestCornellBoxGI` gate uses the swapped layout profile because that
  test's camera is rotated 180 degrees. A future camera change must update
  the profile, not the metric thresholds.
