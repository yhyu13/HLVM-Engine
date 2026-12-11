# AI Agent Navigation Map — HLVM-Engine

**Read this first.** 5-minute orientation for any AI agent (or human) entering this repo.
Dated 2026-09-01 — Phase 2 of the four-phase autonomous run.
Extended 2026-09-09 (P0-114): added the docs/memory map below.

## Docs & memory map (what is where, what is current)

| What | Where | Status |
|---|---|---|
| Goal, roadmap era 1 (2026-09-01) | `docs/GOAL_2026-09-01.md` | complete |
| Roadmap #1: 100 rendering features | `docs/FEATURE_ROADMAP_2026-09-01.md` | statuses stale — see refreshes |
| Roadmap #1 P1 re-anchor | `docs/ROADMAP_REFRESH_2026-09-03.md` | current (12 items were mislabeled) |
| Roadmap #1 P2 re-anchor | `docs/ROADMAP_P2_REFRESH_2026-09-07.md` | current |
| Roadmap #1 P0 exec evidence | `docs/P0_EXEC_2026-09-03.md` | done |
| Full-suite baseline + races fixed | `docs/P0_R2_BASELINE_2026-09-03.md` | done (60/60 green) |
| Queue UAF fix (ConcurrentQueue) | `docs/P0_R3_QUEUE_FIX_2026-09-04.md` | done |
| Harness exit-code root cause | `docs/P0_R4_MOPUP_2026-09-04.md` | done (was the measurement tool) |
| Goal, roadmap era 2 (2026-09-09) | `docs/GOAL_2026-09-09.md` | active |
| Roadmap #2: 100 infra/tooling tasks | `docs/FEATURE_ROADMAP_2026-09-09.md` | P0 in exec |
| Roadmap #2 P0 plan | `docs/P0_PLAN_2026-09-09.md` | current |
| Agent run history (ME/YOU) | `JOURNEY.md` (repo root) | appended per round |
| Durable facts/gotchas | `.memory/project/patterns.md` | appended per round |
| Pipeline working dir (cron) | `docs/archive/run-artifacts/` (was `docs/BUILD_RESULT_*`, `OVERSEER_*`, `COMPETITION_*`) | archived 2026-12-11 — ignore for navigation |

**Archived 2026-12-11:** historical run artifacts (`COMPETITION_*`,
`OVERSEER_*`, `BUILD_RESULT_*`, `PENDING_*`, `DIAGNOSTIC_*`, `SCORES/`,
`VERIFY*`, `WIN_*`, `PHASE_*`, old goals) were moved under `docs/archive/`.
They are reference-only; nothing in them is a specification.

**Stale:** `docs/P0_CRITIQUE_2026-09-09.md` reviews a superseded P0 draft
(P0-A01..A15) — the live P0 set is P0-101..115 in the roadmap #2 doc.


## What this is

A Vulkan/NVRHI game engine written in modern C++ (C++23, Clang-17). It has a deferred renderer, GI / path tracing, scene graph, shader make pipeline, and ~57 test executables.

- **Branch:** `rhi2`
- **Root:** `/home/hangyu5/Documents/Gitrepo-My/HLVM-Engine`
- **Docs:** `docs/` (this dir is the new home for architecture / nav / policy)
- **Build:** `./Build.sh --Config=Debug --Target=<name> --Test`
- **Tests live as binaries:** `Engine/Source/{Common,Runtime}/Binary/<Config>/<TestName>`

## Module map (one line per area)

When you need to:
| Touch | Look at |
|---|---|
| The test framework, `RECORD`/`HLVM_TEST_EXPECT_*` | `Engine/Source/Common/Test/Test.h` |
| A renderer pass (GBuffer, shadow, etc.) | `Engine/Source/Runtime/Public/Renderer/<Name>/` |
| The scene graph / FNode | `Engine/Source/Runtime/Public/Renderer/SceneGraph/FNode.h` |
| Cameras, math | `Engine/Source/Runtime/Public/Math/`, `Renderer/SceneGraph/PerspectiveCameraNode.h` |
| Window + Vulkan device | `Engine/Source/Runtime/Private/Renderer/DeviceManagerVk*.cpp` |
| Shaders (HLSL → SPIR-V) | `Engine/Source/Runtime/Public/Renderer/ShaderMake/`, `Private/ShaderMakeBuild.py` |
| Texture cache, async loader | `Engine/Source/Runtime/Public/Renderer/Texture/` |
| Scene GPU data, resource lifetime | `Engine/Source/Runtime/Public/Renderer/FSceneResourceManager.h` |
| Materials (PBR) | `Engine/Source/Runtime/Public/Renderer/Material/` |
| GI / path tracing / ReSTIR | `Engine/Source/Runtime/Private/Renderer/Shader/GI/`, `Test/TestReSTIR_GI_Temporal*.cpp` |

## Test authoring (the rule, also in `TEST_GUIDELINES.md`)

**Use `HLVM_TEST_EXPECT_*` for assertions. Use `HLVM_ENSURE` only in production invariants.**

```cpp
#include "Test.h"
DECLARE_LOG_CATEGORY(LogMyModule)

RECORD(my_test_name)
{
    // arrange
    auto obj = MakeThing();
    // act
    auto r = obj.Do();
    // assert (RED → GREEN loop, one slice at a time)
    HLVM_TEST_EXPECT_TRUE(r.IsValid());
    HLVM_TEST_EXPECT_EQ(r.GetValue(), 42);
}
```

The test framework logs `EXPECT FAILED at <file>:<line>` and exits **non-zero** if any assertion fails. Pre-Phase 1 tests that mixed `HLVM_ENSURE` and the new macros are tracked in `PHASE_1_SDD_TDD_AUDIT.md`.

## Public/Private split (Unreal-style)

Every module has:
- `Public/` — header-only interfaces (`#pragma once`, includes nothing from `Private/`)
- `Private/` — implementation; never included from outside the module
- `Test/` — tests for the module's public API

**When editing `Public/`** you are changing the API; rebuild all dependents.
**When editing `Private/`** only the module's test needs to be rebuilt.

## Common gotchas (also in `AGENTS.md`)

- `constantBufferOffset` defaults to 256 — set to 0 for GLSL binding 0 (NVRHI Vulkan)
- RT payloads: keep ≤ 64 bytes, init all fields in raygen, move hit-shading into closesthit
- Area lights: never coplanar with occluding geometry (normal-offset shadow rays self-occlude)
- `FNode::UpdateWorldTransform()` must be called after `Set*`
- Camera looks in `-Z`; position the camera *above* the target Z
- `GExecutablePath` = CWD; use `GProjectRoot` for paths that must work regardless of CWD
- `mi::Mallocator::thread_done()` on thread exit
- Logging: `HLVM_LOG(LogCat, critical, ...)` — `critical` is the correct enum (not `error`)
- `TCHAR` is `char8_t` on Linux, `wchar_t` on Windows. `TXT("…")` makes a `TCHAR` literal
- `FString` (basic_string<TCHAR>) ≠ std::string; `c_str()` returns `const char8_t*` on Linux

## Pipeline / build

CMakeLists.txt is **generated** from PyCMake scripts:
- `GenerateCMakeProjects.sh` (root) — runs `Engine/Source/{Common,Runtime}/*_cmake.py`
- A test target = `Test<Name>` is detected from `Test/Test<Name>.cpp`
- Adding a new test file: drop it in the right `Test/`, `git add` it, rerun `./GenerateCMakeProjects.sh`, build. Registration is glob-driven (`Common_cmake.py:287`), so an untracked test builds locally and vanishes on a fresh clone.

Build artifact directory:
```
Engine/Source/Common/Binary/<Config>/<Test>
Engine/Source/Common/Build/<Config>/         # ninja intermediates
Engine/Source/Runtime/Binary/<Config>/<Test>
Engine/Source/Runtime/Build/<Config>/
```

## Phase 1 (already done) — what changed

`Test.h` got `HLVM_TEST_EXPECT_*` macros with real failure detection + non-zero exit. Two high-visibility test files migrated:
- `Engine/Source/Runtime/Test/TestSceneGraphNode.cpp` (78 assertions migrated, copy-paste dupes removed)
- `Engine/Source/Common/Test/TestString.cpp` (6 new real assertions on FName / FString::Format)

## What is in scope for Phase 2 cleanup

- ✅ This navigation map (`docs/AI_NAVIGATION.md`)
- ✅ `docs/TEST_GUIDELINES.md` — assertion policy
- ⏸ Other "AI-native" refactors (per-file intent headers, CVar↔Test conventions, etc.) are deferred to specific feature work in Phase 4.

## How to ask the human about intent (when blocked)

Default: do not ask. The user explicitly authorized autonomous execution on 2026-09-01 ("all go non stop no queston ask all permission"). Only pause on real blockers:
- Build error you cannot diagnose after one round
- API/behavior contract ambiguity (silent vs. fail-fast)
- Data-loss risk (deletes, force-pushes)

For minor decisions, pick the HLVM-style-consistent option and document it in your commit message.

## AI-native loop entry points (2026-12-12)

Observe → act → prove → reproduce, as headless Common code plus a Runtime render layer. Spec: `specs/ai-native-game-framework/`.

| Stage | Where |
|---|---|
| Determinism (clock, RNG streams, replay scheduler, tick hash) | `Engine/Source/Common/Public/Determinism/` |
| World snapshot, JSON diff, observation digest | `Engine/Source/Common/Public/World/` |
| JSONL telemetry + machine verdicts | `Engine/Source/Common/Public/Telemetry/`; `Scripts/ai_tools/capabilities.json` |
| Input replay + repro capsule | `Engine/Source/Common/Public/Replay/` |
| Patch gate + auto-rollback | `Scripts/ai_tools/patch_gate.py`, `Scripts/ai_tools/auto_rollback.py` |
| Timeline query + anomaly report | `Engine/Source/Common/Public/Observe/` |
| ECS + text prefab + FNode mirror | `Engine/Source/Common/Public/Ecs/`, `Engine/Source/Runtime/Public/Renderer/SceneGraph/EcsNodeMirror.h` |
| Render evidence (A/B diff, scorecard, channels) | `Engine/Source/Runtime/Public/Image/` |
| Dependency state | `Engine/Scripts/deps/deps_doctor.sh`, `docs/DEPENDENCY_BRACING.md` |

**Known issue (CE-F07):** the `Build.sh --Test` runner executes up to four tests in parallel and can abort one unrelated test with an empty log. Observed 2026-12-12 on `TestEcsCore` and `TestEventStream` (each passes alone at `--TestRepeatNum=2`). Verify the named test alone and record both; do not treat it as a code regression. Fixing the runner is an open TODO.