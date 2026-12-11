# Spec Review: Rendering Correctness Gate

Reviewer: self-review after the acceptance run on 2026-11-09.
Scope: `specs/rendering-correctness/spec.md` and `tasks.md`.

## Verdict

The core gate is real and measured: RC-01..RC-06 are implemented, the positive
control passes, the 1-frame negative control fails for the stated reason, and the
Core library suite passes. RC-08 (shader drift guard) is now implemented and
passes on all 17 configs. RC-09 is complete for Common and in progress for
Runtime. RC-07 cannot be completed by the agent: it is a commit, and the repo red
line requires an explicit user commit instruction.

## Corrections made to the spec

| Issue | Why it mattered | Resolution |
|---|---|---|
| RC-09 verification used two `--Target` flags | `Build.sh` keeps only the last `--Target`, so one target was silently skipped. | Split into one command per target; documented the parser behaviour. |
| `HLVM_DUMP_DIR` documented as an override | `TestPathTraceGI` writes to `TestPathTraceGI_Data/dumps`; the env var is not honored. | Corrected the verification block. |
| RC-08 had no acceptance test | "Add a check" could pass with a no-op. | Defined: parse every `SHADERMAKE_CMD`, recompile to temp, byte-compare all `.sblob`; measured 17 configs / 84 blobs / 0 drift. |
| RC-07 described as a normal task | It is a commit, blocked by the no-commit red line. | Marked BLOCKED, not "pending". |
| New test files are untracked | `TestImageMetrics.cpp` and `ImageMetrics.h` build locally but vanish on a fresh clone. | Recorded as a P0 delivery risk; must be staged in the commit slice. |
| Stale tracked blob | `SSAO_cs.sblob` is no longer produced by its config. | Recorded as P2 CL-12; not deleted without review. |

## Acceptance audit

| Requirement | Status | Evidence |
|---|---|---|
| RC-01 metrics library | PASS | `TestImageMetrics`: 10 tests, 41 assertions (v2; the 2026-11-09 review saw 37 before the swapped-layout test), `TEST SUITE PASSED` |
| RC-02 structural gate | PASS | 16f: mean 0.8565, std 0.0337, lag1 0.7781, HF 0.2465, refCorr 0.6145 |
| RC-03 convergence assertion | PASS | 0.4456 → 0.7781; HF 0.5630 → 0.2465 |
| RC-04 `AccumAvg` dump | PASS | `AccumAvg_frame0016.png`, mean 0.7394, sat 18.7% |
| RC-05 doc correction | PASS | `docs/INTEGRITY_AUDIT_2026-09-08.md` corrected attribution |
| RC-06 ReSTIR gate | PASS | measured lag1 0.9989 / HF 0.0052 |
| RC-07 commit `FGIPass` fix | BLOCKED | 176-line diff preserved; no commit authorization |
| RC-08 shader drift guard | PASS | 17 configs / 84 blobs / 0 failures; 1 stale warning |
| RC-09 full regression | PASS | Common: 100% pass; Runtime Debug/RelWithDebInfo/Release: PASS (clean reruns; CL-15/CL-16 environment issues documented) |

## Remaining review tasks

- Wait for the Runtime `./Build.sh --Test` result and record it.
- Stage `Engine/Source/Common/Public/Test/ImageMetrics.h`,
  `Engine/Source/Common/Test/TestImageMetrics.cpp`, and the modified test files
  in the commit slice.
- Decide RC-07: commit the `FGIPass` binding fix or revert it deliberately.
- Decide whether the stale `SSAO_cs.sblob` is deleted or the shader is restored.
- Run the drift guard with `--strict` after the stale blob decision.

## Threshold risk

The thresholds are calibrated on the Cornell-box scene at 800x600. A different
scene needs its own region-layout rule. Lag-1 is horizontal-only; a vertical-only
artifact could evade it. This is a known limitation, not a blocker.

## Independent Agent Manager review — resolution

The independent review requested changes. Status of each blocking item:

| Item | Resolution |
|---|---|
| Reference-gate sentinel conflated "no reference" with correlation 0 | Fixed: `TestPathTraceGI` now branches on `HasCPUReference()`; verified post-fix: positive exit 0 with refCorr 0.6145, 1-frame negative exit 1. |
| Untracked deliverables (`specs/`, `ImageMetrics.h`, `TestImageMetrics.cpp`, `check_shader_blobs.py`) | Cannot be committed without user authorization. Listed as the first action in `acceptance.md`; status remains "in review", not "implemented". |
| Branch base `rhi2` vs the `main` default | Recorded deviation: the user asked for a new worktree but did not name a base; `rhi2` is the only checkout containing the uncommitted Spec Kit setup. The review worktree is `docs/systematic-review-core-engine-lib` at `5e1c76b`; no commit was made. |
| Status overstated as "Implemented" | Changed to "In review (uncommitted; RC-07 BLOCKED; RC-09 partial)". |
| Evidence provenance mixed 2026-11-08 and 2026-11-09 runs | Added a provenance note in `acceptance.md`; 2-frame and 64-frame exact values are marked historical/unverified. |

Non-blocking follow-ups from the same review: RC-04 accepts file existence only (no
non-clipped assertion); RC-03/RC-06 also enforce vertical lag-1 and default mean/std/sat,
which should be documented. Both are recorded, not silently dropped.
