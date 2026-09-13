# HLVM-Engine Feature Roadmap #2 — 100 features, P0 → P2

Dated 2026-09-09. Second brainstorm run ("another 100 tasks"). Companion to
`docs/FEATURE_ROADMAP_2026-09-01.md` (rendering-focused); this roadmap covers
the systems the first one did not: serialization, scripting, input, core
utilities, IO, memory, jobs, developer tooling, and testing infrastructure.

**Exclusion set:** all 100 IDs of the 2026-09-01 roadmap (P0-01..15 are DONE;
P1-16..60 and P2-61..100 are its P1/P2 sets). IDs here continue at 101 to make
collisions impossible. Items also avoid duplicating already-shipped work
(SDD TDD framework, render pass registry, per-session crash dumps, etc.).

**Priority definition (same as roadmap #1):**
- **P0** = foundational blocker, executable in one session (15)
- **P1** = production quality (45)
- **P2** = polish / advanced / experimental (40)

**Grounding:** `TODO_2026.md` standing items (bit serializer, JSON/XML
archives); round-5 flake root cause (`.memory/project/p0_execution.md`);
observed gaps (no test name filter, thin TestSerialization.cpp, dead
`PathReplaceProtocol`).

---

## P0 — Foundational (15 features)

### P0-101. **NEW** — Test name filter (`--filter=NAME`)
`Test.h` `main()` accepts `--filter=NAME` (substring match on RECORD names);
non-matching tests report "skipped by filter" and do not run. Summary prints
kept/skipped counts. Without it, running one test means rebuilding a custom
binary.
Anchor: `Engine/Source/Common/Test/Test.h:377` (options desc — only
help/v-lvl/gperf/no-cpu-profile exist), `Test.h:470` (run loop).

### P0-102. **NEW** — `--list-tests` mode
`--list-tests` prints every registered RECORD name (one per line, machine-
parseable) and exits 0. Complements the P0-04 discovery banner (count only) —
you cannot currently ask a binary WHAT it contains, only HOW MANY.
Anchor: `Engine/Source/Common/Test/Test.h:470` (run loop),
`hlvm_private::recorded_test_functions`.

### P0-103. **NEW** — `FString` Trim / Split / Join
`StartsWith`/`EndsWith`/`ToLower` exist; `Trim`, `Split`, and free-standing
`Join` for `TVector<FString>` do not. Add `Trim()`/`TrimStart()`/`TrimEnd()`,
`Split(TCHAR delimiter)`, and `Join(TVector<FString>, TCHAR sep)`, each with
round-trip tests (split-then-join == original).
Anchor: `Engine/Source/Common/Public/Core/String.h:116-158` (existing utils).

### P0-104. **NEW** — JSON round-trip facade (TODO_2026 item)
`FJson::Save(path, T&)` / `FJson::Load(path, T&)` over the vcpkg
`bitserializer` rapidjson archive — installed v0.80, namespace
`BitSerializer::Json::RapidJson` (code against installed headers, not legacy
docs); fallback: direct rapidjson Dom. Typed
round-trip test with a nested struct. The dependency is installed but ZERO
engine headers use it.
Anchor: `vcpkg.json` (bitserializer), `TestSerialization.cpp:306` (only 1
serialization test today), `TODO_2026.md` ("Rapidjson for json").

### P0-105. **NEW** — XML round-trip via boost archives (TODO_2026 item)
XML save/load via `boost::archive::xml_oarchive`/`xml_iarchive` —
`libboost_serialization` is ALREADY linked (`TestSerialization.cpp:306` has a
boost archive test). Nested-struct round-trip test.
Anchor: `TODO_2026.md` ("Boost archive integration, xml archive");
post-critic revision: bitserializer's pugixml-archive feature + pugixml are
NOT installed, so the original bitserializer-XML premise was impossible
in-session (critic round 1, BLOCKING).

### P0-106. **NEW** — `Build.sh --Target` existence validation
Root `Build.sh` validates `--Module=` (done, P0-03 of roadmap #1) but a
misspelled `--Target` silently produces "no work to do". Add a known-targets
check (per module, mirrored from the sub-Build.sh target lists) that fails
fast with the closest-match suggestion.
Anchor: `Build.sh:14-24` (target auto-detect list),
`Engine/Source/Runtime/Build.sh` (delegation).

### P0-107. **NEW** — De-contaminate shared-CWD test files (flake fix, part 1)
`boostfile_test`/`packed_test` write fixed names (`./test.txt`,
`packed-test.*`) into the shared CWD. Two concurrent instances corrupt each
other (round-5 root cause: instance spin at `Lock.cpp:98`, crash dump
`TestFileSystem_<pid>_<ts>.stack`). Fix: derive names from pid
(`FString::Format(TXT("./test_{}.txt"), getpid())`) and clean up on exit.
Anchor: `Engine/Source/Common/Test/TestFileSystem.cpp:48,60,165` (fixed names).

### P0-108. **NEW** — `LockAtomic` bounded spin (flake fix, part 2)
`hlvm_private::LockAtomic` spins with `yield()` forever
(`Engine/Source/Common/Private/Platform/.../Lock.cpp:98` — round-5 crash stack
pinned there). Reuse the existing `_HLVM_DEADLOCK_TIMER` watchdog hook (Lock.h:19-23,
non-Release builds) but make the timeout ABORT (dump + exit) instead of the
current behavior that did not save the round-5 hang. A hang becomes a
diagnosable dump.
Anchor: `Lock.cpp:98` (yield loop), round-5 crash dump
`.memory/project/p0_execution.md`.

### P0-109. **NEW** — Test log rotation depth override
Evidence half-life is 3 runs: a failing run's log was rotated away before
diagnosis (round-4 flake). Add env `HLVM_TEST_LOG_KEEP=N` read by `FSpdlogFileDevice` startup to choose
the rotation depth. Unit = BACKUPS (matching `FRotateLogs` semantics); default
stays 2 (= 3 runs kept).
Anchor: `Engine/Source/Common/Private/Core/Log.cpp` (`FRotateLogs(LogFilePath, 2)`).

### P0-110. **NEW** — Register `${PROJECT_ROOT}` path protocol
`FPath::ResolvePath` supports `${XXX}` substitution but
`PathReplaceProtocol` is EMPTY everywhere — dead code. Register
`${PROJECT_ROOT}` (→ `GProjectRoot`) at startup, FIX the replace loop
(currently `regex_match` full-string only and last-map-entry-wins for any
`${...}` — Path.cpp:34-42), support partial substitution, and add resolution
tests. Anchor: `Engine/Source/Common/Private/Platform/FileSystem/Path.cpp:15,32-46`
(empty map, defective resolve logic — post-critic revision absorbs the
per-key fix).

### P0-111. **NEW** — `--dump-cvars` headless audit
Print every registered CVar (name, type, value, flags) and exit — CI-visible
config audit without the editor UI (roadmap #1's P1-51 CVar browser is UI-
bound). Base it on the existing `CVarManager::DumpAllCVars()` (CVar.cpp:260-277) +
`GetAllCVars()` (CVar.cpp:298); ICVar exposes name/value/flags (no type —
drop the type column). Test asserts via `GetAllCVars()` in-process.
Anchor: `Engine/Source/Common/Public/Utility/CVar/CVarMacros.h` (NOT
Core/CVar — roadmap #1's P0-08 already corrected this path once),
`Engine/Source/Common/Private/Utility/CVar/CVar.cpp:260`.

### P0-112. **NEW** — CLI repeat override for RECORD tests
`RECORD(name, true, seed, repeat)` bakes repeat at compile time. Add
`--repeat=N` CLI that overrides every test's repeat count (min 1) — the flake
hunter needs "run this suite 5×" without recompiling. Implementation: a
global consulted inside `_make_test_wrapper` (ctx is captured by value at
registration and must not be mutated). Test: a counting RECORD
run with `--repeat=3` reports 3 iterations.
Anchor: `Engine/Source/Common/Test/Test.h:127` (`ctx.repeat` loop),
`Test.h:42` (`TestContext::repeat`).

### P0-113. **NEW** — Root `Build.sh --Test` must fail on build/test failure
The critic verified a CI-integrity bug: sub-Build.sh pipes the build/test
through subshells that swallow non-zero exit codes, then the test loop
matches no binary and reports SUCCESS for a misspelled target or a failed
build. Fix exit-code propagation end-to-end (root script exits non-zero when
the delegated build or the test run failed).
Anchor: `Build.sh:33-40` (delegation without exit-code capture);
`Engine/Source/Runtime/Build.sh` (test loop). Post-critic addition — replaces
P0-113 FGuid, which had no consumer and moved to P1-201.

### P0-114. **NEW** — `AI_NAVIGATION.md` docs index (post-critic revision)
`.memory/` and `docs/` grew across two roadmap eras with no single index.
EXTEND `docs/AI_NAVIGATION.md` (do NOT spawn a parallel index doc): add a
docs/memory map section (what is where, current vs stale) covering both
roadmaps, both P0 plans, and the memory files.
Anchor: `docs/AI_NAVIGATION.md`, `.memory/project/p0_execution.md`.

### P0-115. **NEW** — Intent-to-add helper for untracked sources
Untracked new test files are invisible to `git diff` (round-2 journey risk:
"untracked files get git clean'd"). Add `Scripts/itadd.sh`: `git add -N` every
untracked `*.cpp`/`*.h` under Engine/ ONLY (critic: intent-to-adding the
hundreds of untracked competition docs would blow up every future diff), so
diffs and review tools see them. Test: run in repo, `git status` shows intent-to-add entries.
Anchor: journey round-2 risk table, `git status` (3 untracked test files).

---

## P1 — Production quality (46 features — post-critic; +P1-201, -P2-200)

### Serialization & persistence

- **P1-116. NEW** — Binary archive facade (bitserializer binary / manual) with version header
- **P1-117. NEW** — Save-file schema versioning + migration hooks (version int, up-migrators)
- **P1-118. NEW** — Save slots API (list/create/delete/exists, per-user dir)
- **P1-119. NEW** — CSV archive (bitserializer csv) for telemetry-style dumps
- **P1-120. NEW** — MsgPack archive (bitserializer msgpack) for compact wire format
- **P1-121. NEW** — Delta/diff serializer for config snapshots

### Scripting

- **P1-122. NEW** — Sol2 binding layer for scene graph (node/transform CRUD from Lua)
- **P1-123. NEW** — Lua script component (attach script to node, tick callback)
- **P1-124. NEW** — Script hot-reload (file watcher + re-binding)
- **P1-125. NEW** — Lua sandbox policy (whitelist libs, memory ceiling)
- **P1-126. NEW** — CVar access from Lua (`cvar.get/set`)
- **P1-127. NEW** — Console command registry shared by Lua + CLI

### Input & platform

- **P1-128. NEW** — Input action mapping layer (logical actions → keys, remappable)
- **P1-129. NEW** — Gamepad support (GLFW gamepad polling → action mapping)
- **P1-130. NEW** — Text input / IME plumbing (GLFW codepoint events)
- **P1-131. NEW** — Raw input mode for camera controls (delta mouse, no OS accel)
- **P1-132. NEW** — Multi-window support audit (DeviceManager assumes 1 window)
- **P1-133. NEW** — DPI / display-scale handling on resize

### Core utilities

- **P1-134. NEW** — Event bus (typed pub/sub, order guarantees, per-frame flush)
- **P1-135. NEW** — RTTI-lite (`HLVM_CLASS` macro: name + is-a + safe cast)
- **P1-136. NEW** — Object registry (name → weak lookup, duplicate detection)
- **P1-137. NEW** — Hashed string IDs (FName-style intern pool, exists per-path only)
- **P1-138. NEW** — Math coverage suite (vec/quat/matrix property tests vs glm reference)
- **P1-139. NEW** — Timer manager (timers with repeat/rate, frame-driven)
- **P1-140. NEW** — Profiling mark standardization (CPU/GPU mark naming convention + lint)

### IO & resources

- **P1-141. NEW** — Virtual file system abstraction (disk + pak behind one API)
- **P1-142. NEW** — Async file IO (thread-pool reads with futures)
- **P1-143. NEW** — File watcher (inotify wrapper → reload events)
- **P1-144. NEW** — Directory watcher fan-out for hot-reload consumers

### Memory

- **P1-145. NEW** — Allocation tracing hooks (tag + size histograms per subsystem)
- **P1-146. NEW** — OOM behavior tests (allocation-failure injection, graceful paths)
- **P1-147. NEW** — Arena/linear allocator for frame data (reset-per-frame)

### Jobs & parallelism

- **P1-148. NEW** — `ParallelFor` helper over the work-stealing pool (ranges + partitioning)
- **P1-149. NEW** — Task graph debug dump (who-ran-what-when, text timeline)
- **P1-150. NEW** — Fence/dependency diagnostics (leaked-future detector)

### Developer tooling & CI

- **P1-151. NEW** — Asset import CLI (mesh/texture → engine-ready artifacts, batchable)
- **P1-152. NEW** — Texture compression CLI wrapper (BC7/ASTC via existing stb/compressors)
- **P1-153. NEW** — Shader list audit script (every .hlsl has a build rule; orphan detection)
- **P1-154. NEW** — clang-format gate (format-check lane, one formatted module as seed)
- **P1-155. NEW** — include-what-you-use lane for Common/
- **P1-156. NEW** — Benchmark regression tracker (record/compare run-to-run numbers)
- **P1-157. NEW** — Valgrind lane for allocation-heavy suites
- **P1-158. NEW** — Per-module README generation (auto-indexed from headers)
- **P1-159. NEW** — Example gallery (one minimal runnable sample per core system)
- **P1-160. NEW** — Game-state machine skeleton (bootstrap/pause/shutdown contracts)

### Post-critic addition

- **P1-201. NEW** — `FGuid` engine-wide unique ID (demoted from P0-113 by
  critic: no consumer exists today; two uint64 + string round-trip)

---

## P2 — Polish / advanced / experimental (39 features — post-critic; -P2-200)

### Extensibility

- **P2-161. NEW** — Plugin SDK (dylib load/unload contract; builds on `TestDylib`)
- **P2-162. NEW** — Hot gameplay-module reload (dylib swap with state migration)
- **P2-163. NEW** — Mod loader (mount-order, overrides, per-mod CVars)
- **P2-164. NEW** — Python bridge (pybind11 dep is installed; expose CVar + scene graph)
- **P2-165. NEW** — Visual script graph (node UI over the Lua layer)
- **P2-166. NEW** — WASM module runtime (experimental scripting isolate)

### Data & tooling

- **P2-167. NEW** — Data-oriented ECS core (archetype storage, entity queries)
- **P2-168. NEW** — Snapshot diff tool (serialize two frames, structural diff)
- **P2-169. NEW** — Golden-image test farm (per-GPU reference renders, tolerance keys)
- **P2-170. NEW** — Fuzz harness for parsers (JSON/XML/path protocols, libFuzzer)
- **P2-171. NEW** — Input replay recorder (capture action stream, deterministic replay)
- **P2-172. NEW** — Scheduler visualizer (timeline UI over P1-149 dumps)
- **P2-173. NEW** — Memory visualizer (per-tag live histograms, leak triage UI)
- **P2-174. NEW** — Crash symbol server (dump → symbolized report pipeline)

### Services

- **P2-175. NEW** — Headless server mode (no window/swapchain, render-off paths)
- **P2-176. NEW** — Remote console (TCP REPL over the command registry)
- **P2-177. NEW** — Telemetry sink (opt-in local event log, privacy-safe schema)
- **P2-178. NEW** — Localization layer (string tables, locale switch, plural rules)
- **P2-179. NEW** — Accessibility baseline (text scale, colorblind-safe defaults)
- **P2-180. NEW** — Save encryption-at-rest (Botan is already a dependency)

### Simulation & world

- **P2-181. NEW** — Fixed-timestep simulation clock (decoupled from render tick)
- **P2-182. NEW** — Determinism replay harness (same seed → same frame hashes)
- **P2-183. NEW** — Sparse-set container (data-oriented component storage primitive)
- **P2-184. NEW** — Spatial hash grid (broad-phase queries for scene objects)
- **P2-185. NEW** — Simple rigid-body physics (impulse solver, sphere/box)
- **P2-186. NEW** — Navigation grid (A* over heightfield tiles)
- **P2-187. NEW** — Day/night cycle driver (sun position → scene lights)

### Rendering-adjacent infrastructure

- **P2-188. NEW** — Render-pass graph lint (every pass declares reads/writes; cycle check at edit time)
- **P2-189. NEW** — Resource aliasing planner (transient memory overlap from the graph)
- **P2-190. NEW** — Shader permutation minimizer (drop unused permutation slots)
- **P2-191. NEW** — Capture-and-compare pipeline for regressions (frame hash before/after change)
- **P2-192. NEW** — Descriptor reuse pool (binding-set churn reduction)

### Misc

- **P2-193. NEW** — String interning across modules (unify with P1-137 pool)
- **P2-194. NEW** — Config layering (defaults < INI < CLI, precedence-tested)
- **P2-195. NEW** — Feature-flag registry (compile-time + runtime flags in one table)
- **P2-196. NEW** — Crash-safe write helpers (temp+rename atomic file updates)
- **P2-197. NEW** — Time abstraction (sim time vs wall time, pause/scale)
- **P2-198. NEW** — Random service (seeded streams per system, no global rand)
- **P2-199. NEW** — Build info endpoint (--version dumps git hash, config, deps)
- ~~P2-200~~ DROPPED post-critic (onboarding doc; freed a slot for P1-201 to
  keep the roadmap at exactly 100 items).

---

## Priority rationale

P0 items are (a) standing TODO_2026 debts with zero current coverage
(P0-104/105), (b) root-caused defect fixes whose evidence already exists
(P0-107/108/109), or (c) small tooling gaps that unblock every future session
(P0-101/102/106/110/111/112/115). P1 covers the systems a shippable product
needs beyond rendering (save games, scripting, input, VFS, CI lanes). P2 is
the experimental tail. Rendering itself is deliberately ABSENT here — it is
roadmap #1's territory.

## Critic review

Round budget: 1 fresh-context critic subagent on the P0 subset (blocking
issues fixed before exec). See `docs/P0_PLAN_2026-09-09.md` for the revised
executable plan and the critique outcome.
