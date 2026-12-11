# Acceptance: Core Library Systematic Review

Date: 2026-11-09
Base: `rhi2` @ `5e1c76b` (worktree `docs/systematic-review-core-engine-lib`)
Deliverable: review + plan, not code fixes.

## Executed

| Check | Command | Result |
|---|---|---|
| Four subsystem reviews | parallel read-only review agents | completed; reports folded into `findings.md` |
| P0/P1 spot verification | exact file:line reads in the main checkout | every P0/P1 marked `verified` or `repro-needed` |
| Common suite | `./Build.sh --Module=Common --Test` | 100% tests passed, Debug + RelWithDebInfo + Release, 2 repeats, 4m41s real |
| Shader drift guard | `python3 Scripts/check_shader_blobs.py` | 17 configs, 84 blobs, 0 drift, 1 stale warning (`SSAO_cs.sblob`) |
| Docs | `AGENTS.md`, `docs/TESTING.md`, `docs/AI_NAVIGATION.md`, `Engine/Source/Common/README.md` | updated |

## Findings summary

- 13 consolidated findings: 1 P0 (untracked `TestImageMetrics.cpp`), 9 P1, 3 P2.
- Coverage matrix: seven subsystem groups; Object/Delegate/Memory, Definition/Global,
  Platform, Template, and Profiler headers have no dedicated test target.
- `repro-needed`: CL-07 foreign-pointer read in `MiMalloc::Free`; needs ASan repro.

## Completion

| Scope | Status | Note |
|---|---|---|
| CR-01..CR-10 (review deliverable) | 10/10 DONE | `findings.md`, `spec-review.md`, this file |
| F-01..F-05 (fix slices) | 0/5 | deliberately separate; not part of this spec |

## Not run

- ASan/TSAN repro for CL-07 and the logger/path races.
- Runtime regression (owned by `specs/rendering-correctness` RC-09).
- No commit: the review and any fixes remain uncommitted until the user authorizes a commit.
