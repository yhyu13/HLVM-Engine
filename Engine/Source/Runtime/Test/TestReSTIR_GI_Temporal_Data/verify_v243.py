#!/usr/bin/env python3
"""v243 verifier — runs TestReSTIR_GI_Temporal in five debug modes and
asserts the GBuffer SRV binding contract per the bisect methodology.

Per `docs/PENDING_TESTS_v243.md` (cycle v243 spec-complete, operator-executable).

Exit codes (v246 bug-C reconciliation — match the actual return statements
in main() and the recipe's case statement in v243-recipe.sh:25-31):
  0  = all 5 modes PASS + validator PASS
  10 = mode 20 returns zero (SRV universally broken — v244-class bug)
  11 = mode 30 sentinel returns zero at (0,0,0) (binding universally broken)
  12 = mode 31 fail OR any other mode fail (catch-all for modes 21/22)
  30 = validator regression (validate_restir_gi.py exits non-zero)
"""
from __future__ import annotations

import glob
import os
import subprocess
import sys

import numpy as np
from PIL import Image

EXE = "Engine/Source/Runtime/Binary/Debug/TestReSTIR_GI_Temporal"
# v246 bug-A fix: dump path must match the canonical producer path in
# TestReSTIR_GI_Temporal.cpp:2951-2953 — dumps land under the test-data
# directory, NOT under the binary directory. Allow override via env var.
DUMPS = os.environ.get(
    "HLVM_DUMPS_DIR",
    "Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/dumps",
)

MODES = [20, 21, 22, 30, 31]
EXPECTATIONS = {
    20: {"min_nonzero_channels": 3, "min_unique_values": 100, "label": "GBufferMaterial SRV read"},
    21: {"min_nonzero_channels": 3, "min_unique_values": 50,  "label": "GBufferNormal SRV read"},
    22: {"min_nonzero_channels": 3, "min_unique_values": 100, "label": "GBufferWorldPos SRV read"},
    30: {"pixel_0_0_rgb": (1.0, 0.0, 1.0), "label": "Sentinel magenta at (0,0,0)"},
    31: {"not_uniform_zero": True, "not_solid_blue": True, "label": "Slanged-alive sentinel"},
}


def run_mode(mode: int, fresh_set: set[str] | None = None) -> tuple[bool, str | None]:
    """Run the binary in the given debug mode. Returns (success, latest_dump_path).

    If `fresh_set` is provided, the function records the directory state before
    the run and identifies which dumps were produced BY THIS RUN. This is the
    v246 bug-D fix: cross-contamination between back-to-back runs is prevented
    by snapshotting os.listdir(DUMPS) before/after the subprocess.call.
    """
    env = os.environ.copy()
    env["HLVM_DUMP_RGI"] = "1"
    env["HLVM_RGI_ACCUM"] = "8"
    env["HLVM_PT_DEBUG_MODE"] = str(mode)
    # v246 bug-D fix: snapshot the dump directory BEFORE the run.
    before = set(os.listdir(DUMPS)) if os.path.isdir(DUMPS) else set()
    try:
        result = subprocess.run(
            [f"./{EXE}"],
            cwd="Engine/Source/Runtime/Binary/Debug",
            env=env,
            capture_output=True,
            timeout=300,
        )
    except FileNotFoundError:
        print(f"  ERROR: {EXE} not built yet. Run `./Build.sh --Rebuild --Config=Debug --Target=TestReSTIR_GI_Temporal` first.")
        return False, None
    # v246 bug-D fix: snapshot AFTER, take the diff, return the freshest dump.
    latest_path: str | None = None
    if os.path.isdir(DUMPS):
        after = set(os.listdir(DUMPS))
        # If a fresh_set was passed in, intersect with it (multi-mode run);
        # otherwise fall back to the after-set (single-mode run).
        produced = (after - before) & fresh_set if fresh_set is not None else (after - before)
        if produced:
            produced_paths = [os.path.join(DUMPS, p) for p in produced]
            latest_path = max(produced_paths, key=os.path.getmtime)
    return result.returncode == 0, latest_path


def find_latest_dump_for_mode(mode: int) -> str | None:
    """v246 bug-B fix: filenames are `{timestamp}_display_frame{N}.png` per
    `FRenderPassDumper.cpp:191-195` + `TestReSTIR_GI_Temporal.cpp:3022`. The
    mode number is in the `HLVM_PT_DEBUG_MODE` env var, NOT in the filename.
    Previous pattern `*_mode{mode}_frame48.png` matched zero files because
    no such file is ever produced.
    """
    pattern = os.path.join(DUMPS, "*_display_frame*.png")
    files = sorted(glob.glob(pattern), key=os.path.getmtime, reverse=True)
    return files[0] if files else None


def analyze_mode_with_path(mode: int, path: str | None) -> tuple[bool, str]:
    """v246 bug-B/D consolidated: caller provides the exact dump path from the
    fresh-run snapshot, so this analyze step trusts caller intent rather than
    a second glob lookup that could re-find a stale dump."""
    if path is None or not os.path.isfile(path):
        return False, f"no fresh dump for mode {mode} (run produced no PNG)"
    img = np.array(Image.open(path).convert("RGBA"))
    rgb = img[..., :3].astype(np.float32) / 255.0

    if mode in (20, 21, 22):
        nonzero_channels = sum(1 for c in range(3) if rgb[..., c].max() > 0.05)
        unique_values = int(len(np.unique(rgb[..., :3])))
        ok = (
            nonzero_channels >= EXPECTATIONS[mode]["min_nonzero_channels"]
            and unique_values >= EXPECTATIONS[mode]["min_unique_values"]
        )
        return ok, f"nonzero_channels={nonzero_channels}, unique_values={unique_values}, file={os.path.basename(path)}"

    if mode == 30:
        pixel = rgb[0, 0]
        target = EXPECTATIONS[30]["pixel_0_0_rgb"]
        ok = all(abs(float(pixel[c]) - target[c]) < 0.1 for c in range(3))
        return ok, f"pixel(0,0,0)={tuple(float(pixel[c]) for c in range(3))} target={target}, file={os.path.basename(path)}"

    if mode == 31:
        std = float(rgb[..., :3].std())
        is_solid = std < 0.01
        mean_rgb = rgb[..., :3].mean(axis=(0, 1))
        is_blue = all(abs(float(mean_rgb[c]) - (0.0, 0.0, 1.0)[c]) < 0.1 for c in range(3))
        is_zero = all(float(mean_rgb[c]) < 0.05 for c in range(3))
        ok = (not is_solid) and (not is_blue) and (not is_zero)
        return ok, f"std={std:.4f}, is_solid={is_solid}, is_blue={is_blue}, is_zero={is_zero}, mean={tuple(float(mean_rgb[c]) for c in range(3))}, file={os.path.basename(path)}"

    return False, "unknown mode"


def main() -> int:
    failures: list[tuple[int, str]] = []
    # v246 bug-D fix: collect the union of fresh filenames across all mode runs,
    # then ask run_mode to scope its after-snapshot diff against this union.
    fresh_set: set[str] = set(os.listdir(DUMPS)) if os.path.isdir(DUMPS) else set()
    for mode in MODES:
        print(f"=== mode {mode}: {EXPECTATIONS[mode]['label']} ===")
        ok, latest_path = run_mode(mode, fresh_set)
        if latest_path is not None:
            fresh_set.add(os.path.basename(latest_path))
        if not ok:
            failures.append((mode, "run failed (non-zero exit or binary missing)"))
            continue
        ok, info = analyze_mode_with_path(mode, latest_path)
        print(f"  result: {'PASS' if ok else 'FAIL'} ({info})")
        if not ok:
            failures.append((mode, info))

    if failures:
        print(f"\nv243 FAIL: {len(failures)}/{len(MODES)} modes failed:")
        for mode, info in failures:
            print(f"  mode {mode}: {info}")
        first_mode = failures[0][0]
        if first_mode == 20:
            return 10
        if first_mode == 30:
            return 11
        if first_mode == 31:
            return 12
        return 12

    print("\n=== validator ===")
    result = subprocess.run(
        ["python3", "validate_restir_gi.py", DUMPS],
        cwd="Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data",
    )
    if result.returncode != 0:
        print(f"\nvalidator FAILED (exit={result.returncode})")
        return 30

    print("\nv243 PASS: all 5 modes + validator")
    return 0


if __name__ == "__main__":
    sys.exit(main())
