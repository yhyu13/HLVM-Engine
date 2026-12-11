# Implementation Plan: AI-Native Game Framework Loop

**Branch**: `dev` (slices branch from `dev`; each slice in its own Agent Manager worktree) | **Date**: 2026-12-11 | **Spec**: `specs/ai-native-game-framework/spec.md`

**Input**: Feature specification from `/specs/ai-native-game-framework/spec.md`
**Catalog**: `docs/FEATURE_ROADMAP_AI_NATIVE_100.md`
**Council**: `docs/FEATURE_ROADMAP_AI_NATIVE_100_COUNCIL.md`

## Summary

Land the observe → act → prove → reproduce loop as 20 Phase-1 features grouped
into four parallelizable worktree slices (P-common, P-runtime, P-render,
tooling). Determinism is built first and gated by repeat-hash tests; telemetry
and machine verdicts make results agent-readable; snapshot + observation digest
make the world observable; ECS + text prefab give gameplay a data model; render
evidence and the patch sandbox close the loop. The remaining 80 catalog items
are deferred backlog and are not part of Phase 1 acceptance.

## Technical Context

**Language/Version**: C++20 (no exceptions; HLVM assert/log macros), bash scripts, Python tooling.
**Primary Dependencies**: NVRHI (Vulkan fork), glm, sol2/LuaJIT (deferred scripting), spdlog, boost/asio, phmap, MiMallocator2, PyCMake.
**Storage**: files (JSONL telemetry, JSON verdicts, binary snapshots, repro capsules) — no database.
**Testing**: `RECORD` harness via `./Build.sh`; L1 compile / L2 behaviour / L3 full suite / L4 real GPU (`docs/TESTING.md`).
**Target Platform**: Linux (Vulkan device for L4).
**Project Type**: desktop game engine (Common + Runtime modules; Public/Private split).
**Performance Goals**: tick hash cost <50 µs at 1000 entities; observation digest <16 ms at 1000+ entities; JSONL write not on the critical render path.
**Constraints**: exceptions disabled; `ctest -j` banned; `.hlsl` ships with rebuilt `.sblob`; generated `CMakeLists.txt` never committed; no absolute machine paths in tracked files.
**Scale/Scope**: 20 Phase-1 features, 4 slices, 2 concurrent worktrees per the council's single-owner guidance.

## Constitution Check

| Gate | Pass | Note |
|---|---|---|
| Evidence before claims | ✅ | Every task names L-level + artifact. |
| Spec-to-slice delivery | ✅ | This spec/plan/tasks is the first slice; lands on `dev` before impl. |
| Main-first / worktree isolation | ✅ | `dev` is the phase base; slices branch from `dev`, one worktree each. |
| Build/render integrity | ✅ | `./Build.sh` only; `.sblob` rebuild for shader-adjacent tasks; L4 for render. |
| Issue stewardship | ✅ | PRs use `Refs`, never close; issue updated per slice. |
| No secrets / absolute paths | ✅ | Redaction (FR-007) and relative paths required. |
| Public/Private separation | ✅ | New Common interfaces in `Public/`, impl in `Private/`. |

## Project Structure

### Documentation (this feature)

```text
specs/ai-native-game-framework/
├── spec.md
├── plan.md
└── tasks.md
```

### Source (new work, by slice)

```text
Engine/Source/Common/Public/Determinism/        # clock, rng graph, tick hash
Engine/Source/Common/Public/Telemetry/          # JSONL events, verdict schema
Engine/Source/Common/Public/Ecs/                # entities, components, query
Engine/Source/Common/Test/                      # TestDeterminism*, TestVerdict*
Engine/Source/Runtime/Public/World/             # snapshot, observation digest
Engine/Source/Runtime/Test/                     # TestSnapshot, TestReplay, TestObservation
Engine/Source/Runtime/Test/*_Data/              # golden capsules, prefabs
Scripts/ai_tools/                               # patch sandbox, report diff
```

**Structure decision**: Common owns deterministic data + telemetry schemas
(headless-testable, no device). Runtime owns world snapshot/observation and the
clock that drives scene ticks. Render evidence stays under Runtime/Test. Tooling
stays in `Scripts/` so it can be exercised by CI without a device.

## Phase-1 slices and worktree groups

Slices are ordered; `[P]` slices can run concurrently in separate worktrees
because they touch disjoint paths.

| Slice | Features | Worktree path | Depends on | Parallel |
|---|---|---|---|---|
| S1 Determinism core | AJ-12, AJ-16, AJ-11, AJ-14 | `.worktrees/s1-determinism` | — | — |
| S2 Telemetry + verdicts | AJ-21, AJ-30, AJ-05 | `.worktrees/s2-telemetry` | — | [P] with S3 |
| S3 Snapshot + digest | AJ-04, AI-MISS-1 | `.worktrees/s3-world` | S1 (hash) | [P] with S2 |
| S4 Replay + capsule | AJ-13, AJ-19 | `.worktrees/s4-replay` | S1, S3 | — |
| S5 Timeline + anomaly | AJ-24, AJ-23 | `.worktrees/s5-observe` | S2, S4 | — |
| S6 ECS + prefab | AJ-41a, AJ-43 | `.worktrees/s6-ecs` | S3 | [P] with S5 |
| S7 Patch sandbox + rollback | AI-MISS-4, AJ-94 | `.worktrees/s7-tooling` | S2, S4 | — |
| S8 Render evidence | AJ-83, AJ-82, AJ-89 | `.worktrees/s8-render` | S3 | [P] with S7 (needs GPU) |

## Risk and mitigation

- **Determinism false confidence.** Mitigate: S1 must prove repeat-hash equality
  before S3/S4 may claim reproducibility; single-threaded replay is mandatory.
- **Snapshot of async-loading scene.** Mitigate: record pending load set in the
  snapshot; test the in-flight case explicitly.
- **ECS/FNode duplication.** Mitigate: ECS owns data; `FNode` owns render
  transform; a one-way mirror test asserts consistency.
- **Render slices need a GPU.** Mitigate: accept L3 with an explicit "L4 not
  run" statement; never claim visual correctness without a dump.
- **Scope creep back to 100.** Mitigate: `tasks.md` marks deferred items and the
  PR gate rejects out-of-scope paths.

## Verification command per slice

```bash
# L1 compile
./GenerateCMakeProjects.sh && ./Build.sh --Config=Debug --Target=<Test>
# L2 behaviour (determinism/telemetry/ecs)
./Build.sh --Config=Debug --Target=<Test> --Test --TestRepeatNum=2
# L3 cross-module
./Build.sh --Test && ./Build.sh --Module=Common --Test
# L4 render (GPU)
./Build.sh --Config=Debug --Target=<RenderTest> --Test --DumpFrames=4
```
