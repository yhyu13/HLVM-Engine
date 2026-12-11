---
name: rendering-verification
description: Use when a render test passes or fails and you need to know whether the image is actually correct, when adding a pass/fail gate to a GPU test, or when a report claims "the renderer is black / fixed / 99.5 out of 100". Covers structural image validation for this engine (TestPathTraceGI, TestReSTIR_GI_Temporal, FImageDump output).
---

# Rendering Verification

## The one rule

**Mean luminance is not evidence.** A pure-noise frame and a converged frame can
have the same mean. Measured in this repo: 1-frame noise mean 0.833, 16-frame
converged mean 0.857; lag-1 neighbour correlation 0.141 vs 0.778. Any gate that
only checks "not black" passes garbage.

## What to measure instead

Use `Engine/Source/Common/Public/Test/ImageMetrics.h`:

| Signal | Meaning | Noise | Converged |
|---|---|---|---|
| `Lag1` | adjacent-pixel correlation | 0.13-0.25 | 0.78-0.99 |
| `HighFreqShare` | variance above 8x8 blocks | 0.77-0.86 | 0.005-0.25 |
| `StdDev` | flat-frame detector | — | 0.03-0.24 |
| `Regions.Left/Right` | scene-layout check | — | left R>G, right G>R (Cornell) |
| `DownsampledPearson` | structure vs CPU reference | <0.4 unrelated | 0.61 here |

Thresholds used by `TestPathTraceGI`: mean > 0.01, std > 0.02, lag-1 >= 0.30,
HF share <= 0.75, saturated <= 0.50, reference correlation >= 0.40.
`TestReSTIR_GI_Temporal` uses the stricter lag-1 >= 0.60, HF <= 0.40 because its
display is denoised.

## Dump semantics — do not confuse the four images

| Dump | Contents | Trap |
|---|---|---|
| `Output_frameNNNN.png` | one-sample raw radiance | always noisy; not the converged result |
| `Accum_frameNNNN.png` | raw HDR sum (RGBA32F) | clips to pure white as 8-bit PNG for N > ~2 |
| `AccumAvg_frameNNNN.png` | `Accum / N` | use this as evidence |
| `Display_frameNNNN.png` | accumulated + ACES tonemap + sRGB | the image the user sees |
| `CPUReference_Direct.png` | direct light only, CPU | geometry/light reference, not brightness |

Reading `Accum` and concluding "the renderer is white" is a dump artifact, not
a renderer bug.

## Negative control discipline

A gate is unproven until it fails on bad input. Every render gate must ship with:

- a black-frame control,
- a flat-frame control,
- a noise-frame control,
- a structured-frame control that passes.

For `TestPathTraceGI`, the cheapest integration control is
`HLVM_PT_ACCUM_FRAMES=1`; it must exit 1 with "lag-1 correlation too low".
`TestImageMetrics` encodes all four as unit tests.

## Verification recipe

```bash
./GenerateCMakeProjects.sh                       # required after adding Test/*.cpp
./Build.sh --Module=Common --Config=Debug --Target=TestImageMetrics --Test
./Build.sh --Config=Debug --Target=TestPathTraceGI
cd Engine/Source/Runtime/Binary/Debug
HLVM_DUMP_PTGI=1 ./TestPathTraceGI               # positive
HLVM_PT_ACCUM_FRAMES=1 ./TestPathTraceGI         # negative, expect exit 1
```

Analyse a dump without opening an image viewer:

```python
from PIL import Image; import numpy as np
g = np.asarray(Image.open(f).convert('RGB'), dtype=np.float32).mean(2)/255
lag1 = np.corrcoef(g[:,:-1].ravel(), g[:,1:].ravel())[0,1]
```

## Pitfalls (observed, with evidence)

1. **`background_process monitor` can report `exit=0`** for a test that returned
   1. Re-run the binary with a plain shell `echo $?` before trusting CI status.
2. **New `Test/*.cpp` files need `./GenerateCMakeProjects.sh`.** `Build.sh`
   alone leaves `ninja: error: unknown target`.
3. **`-Wdouble-promotion` is `-Werror`** in Common. Cast every `float` to
   `double` explicitly in accumulators.
4. **`Accum` is HDR.** A white PNG does not mean a broken accumulator.
5. **The CPU reference is direct-only.** Do not compare absolute brightness to
   a full-GI display; compare block-averaged structure.
6. **Do not run `ctest -j N`** (repo red line: mallocator failures).

## Boundary

This skill validates *image correctness*. It does not tell you whether a
physically-based shading model is right, and its thresholds are calibrated for
the Cornell-box scene at 800x600. A different scene needs its own region-layout
rule. For non-image tests use the plain `RECORD`/`HLVM_TEST_EXPECT` patterns.
