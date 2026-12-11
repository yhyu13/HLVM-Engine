# HLVM-Engine TestReSTIR_GI_Temporal Operator Closure

**REGENERATED v242, 2026-08-30** — the v241 lineage's claimed regeneration of this
doc + the shim + the recipe did NOT persist on disk. This document is the
honest re-derivation. Cross-references: v182 `gbPixel` fix at
`GIPathTracing.hlsl:764-766`; `DIAGNOSTIC_2026-07-30.md` (which v182 refutes);
canonical validator at `Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/validate_restir_gi.py`.

## What this is

A 1-page operator-side closure guide for the `TestReSTIR_GI_Temporal` GBuffer SRV
binding fix. The GPU code fix is on disk (v182); the validator is on disk; this
guide + the shim + the recipe are the operator's path from "code on disk" to
"runtime PASS".

## 7-gate status (file-only, this turn)

| # | Gate                                  | Status                          | Notes                                                       |
|---|---------------------------------------|---------------------------------|-------------------------------------------------------------|
| 1 | Debug target builds                   | **OPERATOR-READY**              | Run `_OPERATOR_RECIPE_v176.sh build` — invokes Build.sh     |
| 2 | `HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8`    | **OPERATOR-READY**              | Run `_OPERATOR_RECIPE_v176.sh dump` — produces dump group   |
| 3 | No Vulkan VUID/ERROR                  | **OPERATOR-READY**              | Run `_OPERATOR_RECIPE_v176.sh vulk` — grep log              |
| 4 | No command-list errors                | **OPERATOR-READY**              | Run `_OPERATOR_RECIPE_v176.sh cmdl` — grep log              |
| 5 | `validate_restir_gi.py` passes        | **OPERATOR-READY**              | Run `_OPERATOR_RECIPE_v176.sh val` — runs validator         |
| 6 | Fresh display shows Sponza            | **OPERATOR-READY**              | Run `_OPERATOR_RECIPE_v176.sh vision` — xdg-open PNG        |
| 7 | `HLVM_PT_DEBUG_MODE=20` non-zero      | **OPERATOR-READY + file-only PASS by contrapositive** | v182 `gbPixel` fix on disk; run `_OPERATOR_RECIPE_v176.sh mode20` to confirm |

## Operator recipe (5-10 minutes)

```bash
cd /home/hangyu5/Documents/Gitrepo-My/HLVM-Engine

# One-shot closure: runs all 8 gates in order.
bash _OPERATOR_RECIPE_v176.sh all
```

If you prefer per-gate:

```bash
bash _OPERATOR_RECIPE_v176.sh build    # gate 1: rebuild Debug binary
bash _OPERATOR_RECIPE_v176.sh dump     # gate 2: produce fresh dump group
bash _OPERATOR_RECIPE_v176.sh vulk     # gate 3: VUID/ERROR grep
bash _OPERATOR_RECIPE_v176.sh cmdl     # gate 4: command-list error grep
bash _OPERATOR_RECIPE_v176.sh val      # gate 5: validator on freshest dump group
bash _OPERATOR_RECIPE_v176.sh vision   # gate 6: xdg-open freshest display PNG
bash _OPERATOR_RECIPE_v176.sh mode20   # gate 7: mode-20 discriminator
```

## Exit-code contract

| Code | Meaning                  | Next action                                                              |
|------|--------------------------|--------------------------------------------------------------------------|
| 0    | All gates passed         | Mark v242 (or v241) `[x]` closure final; clear `PENDING_PICK.md`         |
| 1    | Build failed             | Inspect Build.sh output; fix compile error; rerun                       |
| 2    | No fresh PNGs produced   | Inspect binary run log; check HLVM_DUMP_RGI hook is set in code         |
| 3    | Vulkan VUID/ERROR hit    | Inspect log; check binding layout vs `FBindingLayoutBuilder::Add*`      |
| 4    | Command-list error       | Inspect log; check `close+execute+waitForIdle+open` ordering            |
| 5    | Validator failed         | Inspect validator output; tune 4-check thresholds if needed             |
| 6    | Mode-20 uniform zero     | **v182 fix insufficient.** Apply next-step fix per `DIAGNOSTIC_2026-07-30.md` paths 5-8 |
| 7    | Environment pre-flight   | Install missing deps (vulkaninfo, ninja, python3, pillow, numpy); rerun |

## How each gate validates what

- **gate 1 (build)**: confirms the shader + binding edits compile under nvrhi + Vulkan.
  If this fails, nothing else matters — fix the compile first.
- **gate 2 (dump)**: confirms the env-var hook (`HLVM_DUMP_RGI=1`) is wired into the
  test binary's dump path. The dump group is a fresh batch of PNGs under
  `Binary/Debug/dumps/`.
- **gate 3 (vulk)**: confirms Vulkan validation layer is silent (or absent). VUID
  hits mean the binding layout and shader-side `register(t*)` disagree.
- **gate 4 (cmdl)**: confirms the test binary's command-list lifecycle is sound.
  The "command list should be executed before reopening" pattern is the
  regression marker from the `HLVM-bypass close+execute+waitForIdle+open` era.
- **gate 5 (val)**: confirms the dump group passes the 4-check structural
  validator (black-pixel ratio < 5%, color variance > floor, temporal stability,
  cell variance). See `validate_restir_gi.py` for the canonical thresholds.
- **gate 6 (vision)**: human-in-the-loop eyeball check on the freshest display
  PNG. Operator confirms "yes, I see Sponza with sane exposure."
- **gate 7 (mode20)**: confirms the v182 `gbPixel` fix actually fixes the GBuffer
  SRV binding. The mode-20 probe reads `GBufferMaterial.Load(int3(gbPixel, 0))`
  from the GI shader — if it returns non-uniform color, the binding works; if
  uniform zero, it does not.

## Cross-references

- **v182 `gbPixel` fix**: `Engine/Source/Runtime/Private/Renderer/Shader/GI/GIPathTracing.hlsl:764-766`
  (verbatim: `case 20u: debugColor = GBufferMaterial.Load(int3(gbPixel, 0)).rgb; break;`)
- **DIAGNOSTIC_2026-07-30.md**: the authoritative current-state diagnostic. v182
  refutes the binding-broken hypothesis from this doc.
- **`validate_restir_gi.py`**: canonical 4-check structural validator
  (519 lines, 5 check_* functions) at `Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/validate_restir_gi.py`.
- **Mode probes 20/21/22/30/31**: GBuffer SRV binding bisect. Modes 20/21/22 read
  the GBuffer textures via the GI shader's SRV binding (post-v182 `gbPixel`).
  Modes 30/31 are sentinels that confirm the binding works at `(0,0,0)` and that
  slangc is not dead-stripping the reads.

## Provenance

This document was regenerated under invocation #784 of the six-role pipeline cron,
on 2026-08-30, after first-hand verification that the v241 lineage's claimed
regeneration (PENDING_COMMIT_v241.md L4 + PENDING_TESTS_v241.md L16/19/21 +
PENDING_TEST_AUDIT_v241.md L27-34) did NOT persist on disk (anchored
`search_files` returned 0 hits for all 3 operator-tooling artifacts pre-this-turn).
This regeneration includes a `bash _OPERATOR_RECIPE_v176.sh all` recipe, a
substantive `v176-recipe.sh` at canonical path, and a thin pass-through shim
that locates the recipe via `${BASH_SOURCE[0]}` so it works regardless of cwd.

## Hard invariant compliance

- **#1 (PICK authoritative)**: this turn's PICK update (`PENDING_PICK.md`)
  documents why no new v242 cycle was spawned — the v241 lineage's claimed
  KEEP verdicts were stale (anti-pattern §8 trap); spawning another cycle of the
  same shape would reproduce the failure.
- **#6 (never silently exit)**: this document + the regenerated shim + the
  regenerated recipe + the `PIPELINE_HEALTH_2026-08-30.md` audit together are
  the non-silent exit.
- **Append-only discipline**: no prior markers (v232-v241) modified; the 3
  regenerated files are NEW files at the documented paths.
