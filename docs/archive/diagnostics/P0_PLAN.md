# HLVM-Engine P0 Plan (revised) — 2026-09-01

**Source of truth:** `docs/FEATURE_ROADMAP_2026-09-01.md` (roadmap, 100 features)
**Critique:** `docs/P0_CRITIQUE_2026-09-01.md` (one-round critic loop, blocking issues identified)
**This doc:** the revised, executable P0 plan after applying the critique.

---

## What the critique changed

The first draft mislabelled 6/15 P0 items as `NEW` or `PARTIAL` when they were already done, and invented one feature (P0-06) whose premise is false. The revised list below drops the duplicate work, fixes one wrong description (P0-14), and shrinks two scope-bloated items (P0-06, P0-10).

**Net P0 work after revision:** ~9 real items (not 15). 6 items moved to a "DONE — no further work" section.

---

## Revised P0 list (9 executable items)

### ✅ P0-01. DONE — SDD TDD assertion framework
*Shipped in Phase 1.* Anchor: `Engine/Source/Common/Test/Test.h:52-105`.

### ✅ P0-02. DONE — AI agent navigation map
*Shipped in Phase 2.* Anchor: `docs/AI_NAVIGATION.md`.

### ✅ P0-03. DONE — Build script delegation
Root `Build.sh` already implements `--Module=Runtime|Common` delegation and
auto-detects Common targets by name. Anchor: `Build.sh:1-35`.
Only gap: no validation of `--Module=Foo` misspellings. **Demoted to sub-task of
P0-04** (build infra cleanup).

### ✅ P0-07. DONE — GPU profiler visible in tests
4 RECORD tests in `TestGPUProfiler.cpp` (Lifecycle, QueryPool, EMA, EnabledToggle).
Migrated to `HLVM_TEST_EXPECT_*` (was 0 real assertions before Phase 4c).

### ✅ P0-08. DONE — CVar persistence test
`CVarPersistenceTest` at `TestCVar.cpp:318-356`. Cover `SaveToIni`/`LoadFromIni`
round-trip. Path anchor in roadmap was wrong (`Core/CVar/...` vs real
`Utility/CVar/CVarMacros.h`); corrected here.

### ✅ P0-09. DONE — RenderGraph determinism test
9 RECORD tests in `TestRenderGraph.cpp` (topological sort, missing input, cycle,
optional passes, hazards, etc.). Migrate to `HLVM_TEST_EXPECT_*` for parity
with rest of suite.

### ✅ P0-12. DONE — Shader blob round-trip
7 RECORD tests in `TestShaderLibrary.cpp` (empty cache, null device, invalid path,
poll no-change, invalidate no-crash, hot-reloader register, real blob load).
Migrated to `HLVM_TEST_EXPECT_*`.

### 🔨 P0-04. NEW (small) — Test discovery banner
Add 1 line to `Test.h:main()`: print `N tests registered in this binary` before
the loop. ~5 min of work.

### 🔨 P0-05. NEW (small) — Crash dump per-session path
Patch `GenericPlatformCrashDump.cpp` to dump to `{dir}/{pid}_{timestamp}.dump`
not `{dir}/hlvm_crash.dump`. Anchor: `Engine/Source/Common/Private/Platform/GenericPlatformCrashDump.cpp`.

### 🔨 P0-06-REDESIGNED — `FRenderPassRegistry` class + unit test (no engine integration)
Original P0-06 said "every render pass currently self-registers" — that's FALSE.
`FDeferredFrameRenderer` hand-wires 12+ passes via `std::make_unique` + direct
member storage. There is no registry.

**Revised scope:** add a header `Engine/Source/Runtime/Public/Renderer/FRenderPassRegistry.h`
declaring `FRenderPassRegistry` with `Register(name, factory)` / `Create(name)`.
Add a unit test (`Engine/Source/Runtime/Test/TestRenderPassRegistry.cpp`) that
verifies register + create round-trip and returns null for unknown names. NO
integration into `FDeferredFrameRenderer` (that's a follow-up P1).

### 🔨 P0-10-REDESIGNED — `FSceneGPUData::BuildDrawData` size proxy test
Original P0-10 said "verify BLAS mesh counts match CPU-side mesh counts" but
`FSceneGPUData` has no public mesh-count or BLAS accessor.

**Revised scope:** load Cornell Box, walk `FScene3DNode` to count CPU-side meshes,
build `FSceneGPUData`, call `BuildDrawData()`, assert
`DD.ShadowItems.size() + DD.GBufferItems.size() == CPU mesh count`.
Anchor: `FSceneGPUData.h:13-80`.

### 🔨 P0-11. NEW — Descriptor table allocator exhaustion test
`FDescriptorTableManager::CreateDescriptor` returns
`FDescriptorHandle::FDescriptorIndex` (an invalid-index sentinel, not the
literal `-1` — corrected 2026-09-02 after re-reading
`DescriptorTableManager.h:86`). Build a layout with `MaxCapacity=4`, call
`CreateDescriptor` 5 times, assert the 5th `IsValid()` returns false (or
equals the invalid sentinel). Needs fake `nvrhi::BindingSetItem`s (no
real device required if the constructor accepts nulls).
Anchor: `Engine/Source/Runtime/Public/Renderer/DescriptorTableManager.h:61-171`.

### 🔨 P0-13. NEW — File-system path edge cases (3 RECORDs)
Add 3 new RECORDs to `TestFileSystem.cpp`:
- `TestPathResolutionFromProjectRoot` — relative path resolves to `GProjectRoot`
- `TestPathAbsolute` — absolute path works
- `TestPathWithSpaces` — path containing spaces works

### 🔨 P0-14-REWRITTEN — Log startup-rotation helper test
Original P0-14 said "rotation happens at expected size" — FALSE. `Log.cpp` uses
`basic_file_sink_mt` (append-only). Rotation happens only on startup.

**Revised scope:** extract the rotation logic into a static helper
`FRotateLogs(const FPath& LogPath, int KeepN)` in `Engine/Source/Common/Private/Core/Log.cpp`,
then add a test that creates `_2.log` + `_1.log` + `.log`, calls `FRotateLogs`,
asserts the file ordering. ~30 lines + 1 test.

### 🔨 P0-15. NEW (small) — Mallocator `thread_done()` in existing thread tests
Patch `TestMallocator.cpp:127-144` and `TestMallocator.cpp:91-136` (and
`TestMiMallocator2.cpp` if pattern matches) to call `mi::Mallocator::thread_done()`
inside the thread lambdas. Set `MIMALLOC_VERIFY=1` env var to capture leak
report; assert no leak message.
Anchor: `Engine/Source/Common/Public/Core/Mallocator/PMR.h`.

---

## Execution order (one round-trip per item)

| # | Item | Effort | Verified by |
|---|------|--------|-------------|
| 1 | P0-04 test discovery banner | 5 min | build TestString, look for new log line |
| 2 | P0-05 crash dump per-session | 15 min | grep for old vs new pattern; manual crash test if possible |
| 3 | P0-13 file-system edge cases | 30 min | build TestFileSystem; assert new RECORDs visible |
| 4 | P0-15 thread_done in alloc tests | 30 min | build TestMallocator + TestMiMalloc; MIMALLOC_VERIFY=1 run; assert no leak |
| 5 | P0-14 log rotation helper | 1 h | extract helper, write test, build TestLogger |
| 6 | P0-11 descriptor exhaustion | 1 h | new test, build TestDescriptorTable |
| 7 | P0-10 scene GPU data size proxy | 1 h | new test, build TestCornellBoxGI or new TestSceneGPUData |
| 8 | P0-06 redesigned registry | 1-2 h | new header + new test, build TestRenderPassRegistry |
| 9 | P0-03 sub-task: validate --Module= misspellings | 15 min | bash test |

Total: ~5-6 hours of focused work, all unit-testable.

## Success criteria

1. Every item above has a `RECORD(...)` test that runs in <30s and exits 0.
2. Every new feature's test demonstrates the property: a green test means the
   feature works, a red test means it's broken.
3. No regression: `TestString`, `TestSceneGraphNode`, `TestGPUProfiler`,
   `TestShaderLibrary` (the migrated tests) still pass.
4. Build of one full test (e.g. `TestString`) takes <30s (not a long pole).
5. A single red-check per new test: temporarily break the assertion, see the
   test fail with the right diagnostic.

## Out of scope (deferred to P1)

- Integrating `FRenderPassRegistry` into `FDeferredFrameRenderer` (would touch
  12+ pass construction sites and 1-2 days of work)
- Size-based log rotation (would require switching spdlog sinks; defer to P1
  "production quality")
- New `FSceneGPUData::GetMeshCount()` accessor (only useful if multiple tests
  need it; current size-proxy approach suffices for one test)

## Self-review

- Critic round 1 (subagent, fresh context): ✅ complete — `docs/P0_CRITIQUE_2026-09-01.md`
- Critic round 2 (this doc): revisions applied — 6 relabels, 3 scope shrinks
- Hard cap on critic rounds: 1 (per the Phase 4 plan budget)

---

## Execution log — 2026-09-03 (P0 executed)

Note: two agent sessions worked this list concurrently (same repo, same plan).
Attribution below is per evidence (file history + run logs). All 9 items done.

| # | Item | Status | Evidence |
|---|------|--------|----------|
| 1 | P0-04 test discovery banner | ✅ | `Test.h:447-451` prints "N test(s) registered"; visible in every run |
| 2 | P0-05 crash dump per-session | ✅ | `GenericPlatformCrashDump.cpp` — dumps at `{dir}/{exe}_{pid}_{ts}.dump`; restart-report falls back to newest previous dump; verified with planted fake dump (reported + consumed) |
| 3 | P0-13 fs path edge cases | ✅ | `TestFileSystem.cpp` 3 RECORDs green (5+3+4 asserts); red-checked (line 138 failure path) |
| 4 | P0-15 thread_done in alloc tests | ✅ | `TestMallocator.cpp` + `TestMiMallocator2.cpp` thread lambdas call `mi::Mallocator::instance().thread_done()`; MIMALLOC_VERIFY=1 runs show no leak report |
| 5 | P0-14 log rotation helper | ✅ (concurrent session) | `FRotateLogs` extracted (`Log.cpp:62`, decl `Log.h:290`, FPath fwd-declared to break the include cycle); `log_rotation_test` 6 asserts green |
| 6 | P0-11 descriptor exhaustion | ✅ | Contract corrected: Vulkan caps table at layout maxCapacity (`vulkan-resource-bindings.cpp:648,702`) — exhaustion returns documented -1. Two engine bugs fixed: (a) unbounded auto-resize → clamped to `m_MaxCapacity` (`DescriptorTableManager.cpp`), (b) `ReleaseDescriptor` erased the dedup-map entry AFTER nulling `resourceHandle`, so lookup never matched — reordered. `test_DescriptorTable` 24 asserts green (crashed pre-fix, red at 00:39, green at 00:40) |
| 7 | P0-10 scene GPU data size proxy | ✅ | `TestMeshCache.cpp` `test_SceneGPUData_BuildDrawData_SizeProxy`: Sponza CPU count 27 == ShadowItems 27 == GBufferItems 27 (plan's sum formula was wrong — would double-count); red-checked (line 194) |
| 8 | P0-06 render pass registry | ✅ (concurrent session) | `FRenderPassRegistry.h` (singleton `Get()`, `Register`/`Create`/`IsRegistered`) + `TestRenderPassRegistry.cpp` — 10 asserts green; FDeferredFrameRenderer integration still deferred to P1 |
| 9 | P0-03 --Module validation | ✅ | Root `Build.sh` rejects unknown modules with clear error, exit 1 (auto-corrected Common targets still work) |

### Regression (plan success criterion 3)

- TestString 2/2, TestSceneGraphNode 12/12, TestGPUProfiler 4/4, TestShaderLibrary 6/6 — all `TEST SUITE PASSED`, exit 0.
- Per-criterion runtimes: P0-11 binary 0.28 s; P0-10 RECORD 8.2 s (Sponza load); others < 1 s.

### Deviations from the plan

1. P0-11's original premise ("CreateDescriptor returns -1 on exhaustion") was
   false as implemented (auto-resize). The test exposed that the auto-resize
   actually CRASHES on Vulkan past the layout cap. Fixed to honor the header's
   documented "-1 on failure" contract instead of testing the false premise.
2. P0-10's "ShadowItems + GBufferItems == CPU mesh count" formula would
   double-count — BuildDrawData emits one item per mesh on EACH vector; the
   test asserts each equals the CPU count.
3. Red-checks: synthetic for P0-13/P0-10, real-failure evidence for P0-11
   (pre-fix run), shared-mechanism argument for P0-06/P0-14 (agent-owned files,
   not modified to avoid collision).