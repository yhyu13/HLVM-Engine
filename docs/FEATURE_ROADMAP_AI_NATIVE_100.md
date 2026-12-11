# HLVM-Engine AI-Native Game Framework — 100 Features (Roadmap #3)

Dated 2026-12-11. Third brainstorm run. Roadmap #1 (2026-09-01) was
rendering-focused; Roadmap #2 (2026-09-09, P0-101..P2-299) covered systems,
serialization, tooling, and testing. This roadmap is deliberately different:
it targets the **game framework** surface — the things a game actually needs —
designed for the **AI-native age**, where agents author, verify, and iterate on
games rather than humans hand-editing C++.

**Why this is additive, not a repeat.** Roadmap #1/#2 shipped engine
infrastructure (RHI, scene graph, shader permutations, texture cache, test
harness). None of them define gameplay rules, determinism-for-agents, an
agent control plane, generative-content gates, or LLM NPC runtime. Those are
this roadmap's subject.

**AI-native design test (applied to every entry).** A feature earns its place
only if it makes one of these cheaper for an autonomous agent: (a) observe the
world, (b) take a valid action, (c) prove a change is correct, (d) iterate
without a human restart. Features that only help a human editor are excluded.

**Effort:** S = ≤1 session · M = 1–3 sessions · L = >3 sessions (multi-slice).
**Risk:** ★ low · ★★ medium · ★★★ high (touches GPU/determinism/safety).
**Grounding anchors** point at existing engine code or docs an implementer can
start from.

---

## A. Agent-Native Control Plane (AJ-01 … AJ-10)

### AJ-01. Headless engine daemon + JSON-RPC control API — M ★★
Run the engine with no window; expose `load_scene`, `spawn`, `step`, `render`,
`snapshot`, `query` over JSON-RPC. Agents drive a persistent world instead of
launching a fresh process per test.
*AI-native:* one long-lived world, cheap actions, no startup tax. *Anchor:*
`GExecutableDirectory`, test harness `main()`.

### AJ-02. MCP server exposing engine tools — M ★★
Wrap the control API as Model Context Protocol tools so any MCP client can
**discover** engine capabilities (`tools/list`) and call them. *AI-native:*
self-describing tool surface, no prompt engineering to call the engine. *Anchor:*
existing `Engine/Source/Plugin/hlvm-engine-mcp/` scaffold.

### AJ-03. Intent router: natural language → console/CVar command — S ★★
A thin mapping layer that turns "increase shadow softness" into the correct
`CVar_*`/console call, with a confidence gate and a dry-run. *AI-native:*
lets a human-language agent operate the engine without memorizing CVars. *Anchor:*
`CVarMacros.h`, `AUTO_CVAR_*`.

### AJ-04. Deterministic world-state snapshot (binary + JSON diff) — M ★★
Serialize the whole playable world (entities, components, transforms, RNG
streams) to one file and emit a human/agent-readable JSON diff between two
snapshots. *AI-native:* agents can compare "before/after my change" without
pixels. *Anchor:* `FNode`, component storage; extends Roadmap #2 serializer facades.

### AJ-05. Engine capability manifest (machine-readable op schema) — S ★
Generate `capabilities.json` from CVars, registered render passes, script
bindings, and test names, with arg types and examples. *AI-native:* tool-use
without hallucinated APIs; the manifest is the contract. *Anchor:* pass
registry, `Test.h` `recorded_test_functions`.

### AJ-06. Sandboxed scripting surface (sol2/Lua) for agent-authored rules — L ★★
Ship a curated, typed binding subset (spawn, query, set component, read input,
emit event) that agents script gameplay in; no raw pointers, bounded CPU per
call. *AI-native:* gameplay iteration in a safe language without recompiling. *Anchor:*
vcpkg `sol2`/`LuaJIT`.

### AJ-07. Gym-style action/observation loop — M ★★
A `reset()/step(action)` facade over the daemon with typed observations
(camera image, entity table, reward hook). *AI-native:* RL and agent loops get
a standard interface; not bespoke per task. *Anchor:* AJ-01, AJ-04.

### AJ-08. Time-scrubbing debugger API — M ★★
`step_frame`, `step_tick`, `seek(frame)` with reproducible seed re-injection.
*AI-native:* an agent can bisect exactly when a bug appears. *Anchor:* AJ-12
fixed-tick clock, AJ-13 replay.

### AJ-09. Budgeted render request — S ★★
`render(budget_ms)` returns the best frame within a deadline (adaptive
resolution/quality). *AI-native:* agents can request screenshots cheaply and
predictably for visual checks. *Anchor:* `FGPUProfiler`, adaptive sampling.

### AJ-10. Auto-generated engine "tour" doc — S ★
Generate an onboarding document from `capabilities.json` + CVar descriptions +
test names, refreshed each build. *AI-native:* a new agent session self-onboards
instead of reading stale prose. *Anchor:* `docs/AI_NAVIGATION.md`.

---

## B. Determinism, Replay & Reproducibility (AJ-11 … AJ-20)

### AJ-11. Fixed-tick simulation clock — M ★★
Decouple gameplay from render frame rate: `SimTick` at fixed Hz, render
interpolates. *AI-native:* test outcomes stop depending on wall-clock jitter. *Anchor:*
main loop in test apps.

### AJ-12. Deterministic RNG graph with named streams — M ★
Named streams ("loot", "vfx", "ai") each seed-derivable from a root seed;
per-frame, per-tick derivation. *AI-native:* any agent can regenerate the same
randomness from one integer. *Anchor:* `FDeterministicRng` (already added
2026-12 P0-A07 — extend with named streams).

### AJ-13. Input record / replay with checksumed frames — M ★★
Record inputs + seeds; replay produces a per-frame checksum. Mismatch is a
hard failure. *AI-native:* the canonical "did my change alter behavior?" gate. *Anchor:*
AJ-04 snapshot, AJ-11 clock.

### AJ-14. Per-tick world-state hash — S ★★
Rolling 64-bit hash of the world each tick, cheap enough to always-on in tests.
*AI-native:* divergence detection without storing full snapshots every tick. *Anchor:*
AJ-04, `ConcurrentQueue.h` hash helpers.

### AJ-15. Rollback snapshot/restore primitive — L ★★★
Fast copy-on-write world snapshot + restore for rollback netcode and agent
"undo". *AI-native:* agents can branch experiments and revert instantly. *Anchor:*
AJ-04, ECS storage (AJ-41).

### AJ-16. Single-threaded deterministic replay mode — S ★★
A build/flag that forces job scheduling to a deterministic order so replays
match. *AI-native:* isolates logic bugs from scheduler nondeterminism. *Anchor:*
`FWorkStealThreadPool`, `TaskQueue.h`.

### AJ-17. Cross-run golden image + perceptual hash — M ★★
Compare rendered frames across runs/machines with PSNR/SSIM + perceptual hash
and a tolerance policy. *AI-native:* visual regression an agent can read as
pass/fail. *Anchor:* `ImageMetrics.h` / `TestImageMetrics.cpp` (new),
`docs/reference_renders/`.

### AJ-18. Deterministic asset import (stable GUIDs, sorted caches) — M ★★
Stable content GUIDs and deterministic traversal so import order never changes
output. *AI-native:* reproducible content for generative pipelines. *Anchor:*
`FTextureCache`, `FSceneResourceManager`.

### AJ-19. Repro capsule (scene+inputs+seeds+build id) — S ★★
One `.repro` file that fully reproduces a bug, auto-attached to crash/failure
reports. *AI-native:* a bug report an agent can replay without asking questions. *Anchor:*
AJ-13, AJ-04, crash dumps.

### AJ-20. Bit-exact physics mode (fixed-point option) — L ★★★
Optional fixed-point or deterministic floating integration for exact replays
across machines. *AI-native:* competitive-fairness and verifiable sim. *Anchor:*
AJ-51 physics backend.

---

## C. Telemetry, Observability & Self-Diagnosis (AJ-21 … AJ-30)

### AJ-21. Structured JSONL event stream — M ★
Every subsystem emits typed events (pass begin/end, asset load, entity spawn)
to JSONL with a correlation id. *AI-native:* agents grep/parse instead of
regexing human logs. *Anchor:* spdlog devices.

### AJ-22. CPU+GPU frame trace spans → Chrome tracing — M ★★
Emit trace spans compatible with `chrome://tracing`/Perfetto. *AI-native:*
agents can diff frame costs between commits. *Anchor:* `FGPUProfiler`,
timer queries.

### AJ-23. Anomaly detector → auto bug report — M ★★★
Watch frame time, memory, validation errors; on threshold breach, auto-write a
bug report with a repro capsule. *AI-native:* the engine reports its own
regressions. *Anchor:* AJ-19, GPU profiler.

### AJ-24. "What just happened" timeline view — M ★★
A queryable timeline of the last N seconds of engine events, renderable as
text or in-engine. *AI-native:* root-cause a crash/bug from the tail of state. *Anchor:*
AJ-21.

### AJ-25. Render diff explainer — M ★★★
Given two frames, say which pass/light/material changed which region (pass
isolation + labeled diff). *AI-native:* turns "the image looks wrong" into a
pass name. *Anchor:* `FRenderPassDumper`, AJ-83.

### AJ-26. Memory attribution report by category — M ★★
Per-allocator/category accounting with an agent-readable top-N report. *AI-native:*
agents can see leaks they introduced. *Anchor:* `MiMallocator2`,
`Engine/Source/Common/Public/Memory`.

### AJ-27. Shader variant census + cold-compile cost — M ★★
Report which permutations exist, which were used this frame, and compile cost.
*AI-native:* trims permutation explosion before it hits CI. *Anchor:*
`FShaderLibrary`, `ShaderMake*.py`.

### AJ-28. Telemetry consent + redaction filter — S ★★
A redaction pass that strips paths, usernames, and secrets from logs/telemetry.
*AI-native:* safe to ship logs to an LLM without leaking. *Anchor:* logger
devices, `AGENTS.md` no-secrets rule.

### AJ-29. Regression radar + auto-bisect — L ★★★
Rolling metric store + automatic `git bisect` hook when a metric regresses.
*AI-native:* self-healing CI that names the culprit commit. *Anchor:* AJ-21,
AJ-22, `Build.sh`.

### AJ-30. Machine-readable test report schema — S ★★
Emit JUnit/JSON verdicts (test, status, seed, repro capsule, metrics) instead
of parsed console text. *AI-native:* orchestrators read verdicts directly. *Anchor:*
`Test.h` `RECORD`, `CheckCondition`.

---

## D. Hot-Reload & Live Iteration (AJ-31 … AJ-40)

### AJ-31. Hot-reload gameplay modules (Lua + native ABI) — L ★★★
Swap gameplay code in-process without losing world state. *AI-native:* iterate
on rules in seconds, not rebuild cycles. *Anchor:* AJ-06, AJ-35.

### AJ-32. In-process HLSL hot-swap — M ★★★
Rebuild a `.sblob` and swap the pipeline without restarting (dev builds).
*AI-native:* shader iteration inside an agent loop. *Anchor:* `ShaderMake`,
`FShaderLibrary::PollAllCachedFiles`.

### AJ-33. Live scene edit protocol with undo journal — M ★★
Structured add/remove/set-param ops with an undo/redo journal. *AI-native:*
each agent edit is a reversible transaction. *Anchor:* `FNode`, AJ-04.

### AJ-34. Asset override layer (watched dir) — S ★★
A dev-only override directory shadows shipped assets. *AI-native:* swap a
generated asset without repackaging. *Anchor:* `FSceneResourceManager`.

### AJ-35. State-preserving reload — M ★★★
Serialize player/world state, reload code, re-apply state. *AI-native:* no
lost progress when code changes mid-experiment. *Anchor:* AJ-04, AJ-31.

### AJ-36. Experiment CVar presets — S ★
Named CVar bundles (`--preset=perf`, `--preset=quality`) with diff. *AI-native:*
agents run controlled A/B experiments. *Anchor:* CVar system.

### AJ-37. In-process telemetry dashboard (HTTP + SSE) — M ★★
Live charts of frame time/memory/entities at `localhost`. *AI-native:* an agent
can scrape live metrics during a run. *Anchor:* AJ-21, AJ-22.

### AJ-38. In-engine AI prompt console — S ★★
A console where a prompt becomes a dry-run command batch. *AI-native:* human
and agent share one interface. *Anchor:* AJ-03.

### AJ-39. Incremental cook — M ★★★
Cook only changed assets with a content-hash cache. *AI-native:* fast content
iteration. *Anchor:* AJ-18, `FTextureCache`.

### AJ-40. Snapshot branching ("save state as experiment base") — M ★★
Fork a world snapshot into a named branch for parallel experiments. *AI-native:*
agents try alternatives from one baseline. *Anchor:* AJ-04, AJ-15.

---

## E. Gameplay Framework Core / ECS (AJ-41 … AJ-50)

### AJ-41. Archetype ECS with SoA storage + stable handles — L ★★★
Cache-friendly archetype storage, generational handles, deterministic iteration
order. *AI-native:* predictable performance and stable references for agents. *Anchor:*
`FNode` is a scene tree, not an ECS — this is the missing gameplay core.

### AJ-42. Query DSL with compile-time validated access — M ★★
`Query<Position, Velocity>(...).ForEach(...)` with access rules checked at
compile time. *AI-native:* agents get compiler errors instead of data races. *Anchor:*
AJ-41.

### AJ-43. Prefab/blueprint text format — M ★★
Human- and agent-authorable text prefabs that diff cleanly in git. *AI-native:*
content generation without binary blobs. *Anchor:* AJ-04.

### AJ-44. Declarative gameplay rules DSL — L ★★★
Events → conditions → actions in a readable DSL, compiled to native or Lua.
*AI-native:* rules are reviewable text, not hidden code. *Anchor:* AJ-06, AJ-45.

### AJ-45. Behavior tree + utility AI authoring as data — M ★★
BT/utility definitions in text with a live debugger. *AI-native:* agents tune
NPC behavior without code. *Anchor:* AJ-63, AJ-68.

### AJ-46. Gameplay tags + effects/modifiers — M ★★
Hierarchical tags and stat modifiers (buffs/debuffs) as data. *AI-native:*
describable, composable game state. *Anchor:* AJ-41.

### AJ-47. Versioned save/load with schema migration — M ★★
Save files carry a schema version and migrate forward. *AI-native:* saved
experiments survive code churn. *Anchor:* AJ-04, Roadmap #2 serializer.

### AJ-48. Deterministic world streaming (cells/chunks) — L ★★★
Load/unload world cells with fixed order and no hitch spikes. *AI-native:*
scales test worlds; reproducible load. *Anchor:* `FSceneResourceManager`.

### AJ-49. Entity relationship graph — S ★
Parent/child/attach and ownership queries on top of ECS. *AI-native:* agents
reason about structure. *Anchor:* `FNode`.

### AJ-50. Simulation inspector (pause/inspect/edit) — M ★★
Pause and edit entities live with a structured inspector API. *AI-native:*
the world becomes an editable document. *Anchor:* AJ-33.

---

## F. Physics, Character & Navigation (AJ-51 … AJ-60)

### AJ-51. Pluggable physics backend (deterministic mode) — L ★★★
A physics interface with a Jolt backend and a deterministic flag. *AI-native:*
swap backends; replay physics. *Anchor:* AJ-20.

### AJ-52. Character controller (capsule sweep, step/slope) — M ★★
Standard kinematic character movement with configurable step/slope. *AI-native:*
the first thing agents build a game with. *Anchor:* AJ-51.

### AJ-53. Navmesh bake + dynamic avoidance — L ★★★
Bake navmesh from scene; dynamic obstacle avoidance at runtime. *AI-native:*
NPC movement without hand-authored paths. *Anchor:* `FNode` scene.

### AJ-54. Hierarchical pathfinding + flow fields — M ★★★
Path queries plus flow fields for crowds. *AI-native:* scalable NPC navigation. *Anchor:*
AJ-53.

### AJ-55. Batched shape-cast query API — M ★★
Batch ray/shape casts with results as a table. *AI-native:* agents can ask many
spatial questions in one call. *Anchor:* AJ-51.

### AJ-56. Trigger volumes + event system — S ★★
Volumes fire typed events; declared as data. *AI-native:* level logic without
code. *Anchor:* AJ-44.

### AJ-57. Basic ragdoll/constraint authoring — M ★★★
Constraints and simple ragdolls from data. *AI-native:* believable hit
reactions. *Anchor:* AJ-51.

### AJ-58. Deterministic character-movement replay tests — S ★★
Golden replay tests for movement (walk/slope/step). *AI-native:* movement bugs
caught as regressions. *Anchor:* AJ-13, AJ-52.

### AJ-59. Physics debug draw + collision visualization — S ★
Draw collision shapes/layers with color channels. *AI-native:* visual debugging
an agent can screenshot. *Anchor:* AJ-89.

### AJ-60. Spatial partition (BVH/grid) with incremental updates — M ★★
Broadphase structure with incremental insert/remove. *AI-native:* big worlds
stay queryable. *Anchor:* AJ-51, AJ-41.

---

## G. AI Behavior & LLM-Driven NPC (AJ-61 … AJ-70)

### AJ-61. LLM NPC dialogue runtime with game-state tool calls — L ★★★
NPCs call whitelisted game tools (give item, set flag) from model output;
responses streamed. *AI-native:* the marquee feature of the AI-native age. *Anchor:*
AJ-06, AJ-02.

### AJ-62. Natural language → behavior tree/DSL authoring — M ★★
Convert "guard patrols then chases" into a BT/DSL draft for review. *AI-native:*
behavior authoring at conversation speed. *Anchor:* AJ-45, AJ-44.

### AJ-63. Perception model (sight/hearing) as components — M ★★
Vision cones and hearing radii as ECS components with events. *AI-native:*
standard building block for believable agents. *Anchor:* AJ-41.

### AJ-64. Squad/formation coordination — M ★★
Shared blackboard + formation slots. *AI-native:* group AI without bespoke
code. *Anchor:* AJ-63.

### AJ-65. NPC episodic memory store — M ★★★
Retrievable memory of events with recency/importance. *AI-native:* long-term
NPC relationships. *Anchor:* AJ-61.

### AJ-66. Moderation + fallback for LLM output — S ★★★
Filter/model-fallback for disallowed output. *AI-native:* shippable LLM NPCs. *Anchor:*
AJ-61.

### AJ-67. Deterministic LLM stub for tests — S ★★
Recorded-response stub so LLM NPC tests are deterministic and offline. *AI-native:*
testable AI without network flakiness. *Anchor:* AJ-13, AJ-61.

### AJ-68. Goal planner (HTN/GOAP) with cost model — L ★★★
Plan action sequences toward goals; costs tunable as data. *AI-native:*
general-purpose NPC problem-solving. *Anchor:* AJ-45.

### AJ-69. Emotion/utility scoring — M ★★
Utility curves/emotions influencing decisions; data-defined. *AI-native:*
believable variety, tunable by agents. *Anchor:* AJ-45.

### AJ-70. "Why did the NPC do X" explain trace — S ★★
Emit the decision trace (scores, chosen action) for any NPC tick. *AI-native:*
debuggable AI behavior. *Anchor:* AJ-24, AJ-69.

---

## H. Generative Content & Asset Pipeline (AJ-71 … AJ-80)

### AJ-71. AI-generated asset ingestion + validation — M ★★
Accept meshes/textures from generators, validate (scale, manifold, UV, budget),
normalize into the engine format. *AI-native:* generative output becomes
engine-ready automatically. *Anchor:* `FTextureCache`, asset loaders.

### AJ-72. Texture encode pipeline (KTX2/BC) with provenance — M ★★
Encode to GPU formats with source metadata carried through. *AI-native:*
generated textures get reproducible builds. *Anchor:* `FTextureCache`.

### AJ-73. Mesh optimize (LOD, dedup, instancing) pipeline — M ★★★
Auto LOD and dedup; feed GPU instancing. *AI-native:* generous AI art without
performance collapse. *Anchor:* `FGBufferFillPass` instancing.

### AJ-74. Procedural material graph → HLSL — L ★★★
Node graph compiled to HLSL/sblob. *AI-native:* material authoring by graph
generation. *Anchor:* `ShaderMake`, `FShaderLibrary`.

### AJ-75. Blockout-from-prompt importer (glTF + JSON) — M ★★
Ingest a prompt-generated glTF/JSON blockout into the scene. *AI-native:*
prototype levels at prompt speed. *Anchor:* `FNode`, glTF loader.

### AJ-76. Asset provenance + license ledger — S ★★
Per-file provenance (source, license, generator) stored and checked. *AI-native:*
ships AI art legally and traceably. *Anchor:* `AGENTS.md` licensing rules.

### AJ-77. Content hash dedup + cross-project cache — M ★★★
Global content-addressed cache shared across projects. *AI-native:* reuse
generated content. *Anchor:* AJ-18.

### AJ-78. Text→animation retarget interface — L ★★★
Ingest generated animation clips and retarget to a rig. *AI-native:*
generated motion becomes gameplay-ready. *Anchor:* animation subsystem (new).

### AJ-79. Audio import + spatialization metadata — M ★★
Audio import with 3D/spatialization params as data. *AI-native:* generated
audio is placeable. *Anchor:* audio subsystem (new).

### AJ-80. Content validation gate (scale/manifold/tri-budget) — S ★★
CI gate that fails on bad generated content. *AI-native:* catches AI art
defects before merge. *Anchor:* AJ-71.

---

## I. Rendering for AI-Authored Content (AJ-81 … AJ-90)

### AJ-81. Auto-lookdev: prompt/style → material params — M ★★★
Map a style reference to material parameter suggestions with previews. *AI-native:*
look development without an artist. *Anchor:* Material system.

### AJ-82. Render quality scorecard CI gate — M ★★
SSIM/PSNR/perceptual score per test with thresholds. *AI-native:* visual
correctness as a number an agent optimizes. *Anchor:* AJ-17.

### AJ-83. Pass-level A/B frame diff tool — M ★★
Diff two frames per pass and label changed regions. *AI-native:* isolates which
pass regressed. *Anchor:* `FRenderPassDumper`, AJ-25.

### AJ-84. GPU-driven scene with budget guard — L ★★★
Indirect draw / GPU culling with an agent-set triangle budget. *AI-native:*
AI-authored density stays within frame budget. *Anchor:* instancing, indirect
draw.

### AJ-85. Adaptive quality governor — M ★★★
Target a frame budget by scaling resolution/quality automatically. *AI-native:*
agents get predictable frame cost. *Anchor:* `FGPUProfiler`.

### AJ-86. Shader variant pruning + prewarm — M ★★★
Prune unused permutations and prewarm hot variants. *AI-native:* no cold-compile
stalls during agent loops. *Anchor:* AJ-27, `FShaderLibrary`.

### AJ-87. Deterministic camera rig / photo mode — S ★
Scriptable cameras for repeatable screenshots. *AI-native:* reproducible visual
evidence. *Anchor:* `MoveToAndLookAt`.

### AJ-88. Sky/lighting presets as data — S ★★
Atmosphere/sky presets (golden hour, overcast) as data. *AI-native:* consistent
environments for tests. *Anchor:* sky/atmosphere code.

### AJ-89. Debug overlay channels as captures — S ★
Normals/depth/albedo/roughness channels dumpable as images. *AI-native:*
inspect the GBuffer without RenderDoc. *Anchor:* `FGBufferFillPass`.

### AJ-90. One-command evidence bundle — S ★
"beauty + wireframe + pass dump + metrics" in one folder per test. *AI-native:*
auditable visual evidence for a PR. *Anchor:* AJ-83, `docs/TESTING.md` L4.

---

## J. Safety, Sandboxing & Governance for Agent-Written Code (AJ-91 … AJ-100)

### AJ-91. Capability-scoped engine API — M ★★★
Agents receive least-privilege handles (read-only, world-edit, render-only). *AI-native:*
contain blast radius of autonomous code. *Anchor:* AJ-02, AJ-06.

### AJ-92. Sandboxed scripting (no FS/network by default) — M ★★★
Lua sandbox denies IO unless granted. *AI-native:* safe agent gameplay code. *Anchor:*
AJ-06, AJ-91.

### AJ-93. Static guardrails for agent C++ — S ★★
clang-tidy/UB rule pack tuned to this codebase. *AI-native:* catch common
agent errors at commit. *Anchor:* CI workflow.

### AJ-94. Auto-rollback on failed verification — M ★★
Snapshot before an agent edit; roll back on verification failure. *AI-native:*
cheap try/fail/retry. *Anchor:* AJ-15, AJ-19.

### AJ-95. Human-in-the-loop approval gates — S ★★
Destructive ops (delete assets, push main) require explicit approval. *AI-native:*
autonomy with a brake. *Anchor:* `AGENTS.md` red lines.

### AJ-96. Secret scanning + redaction pre-commit — S ★★
Block secrets from entering history. *AI-native:* safe autonomous commits. *Anchor:*
`.gitignore`, AJ-28.

### AJ-97. Deterministic build attestation — M ★★★
Reproducible build hash recorded per artifact. *AI-native:* verify an agent's
build matches source. *Anchor:* `Build.sh`, `GenerateCMakeProjects.sh`.

### AJ-98. Agent concurrency ownership map — S ★★
Machine-readable `CODEOWNERS` + per-file lease so two agents never edit one
file. *AI-native:* parallel agents without conflicts. *Anchor:* `.github/CODEOWNERS`.

### AJ-99. Crash artifact bundle — S ★★
On crash, bundle minidump + repro capsule + tail logs. *AI-native:* the bug
report writes itself. *Anchor:* AJ-19, crash dumps.

### AJ-100. Zero-trust tool permission model — M ★★★
Declare permissions per MCP tool; deny-by-default; audited calls. *AI-native:*
tool-using agents with explicit capability grants. *Anchor:* AJ-02, AJ-91.

---

## Effort & risk summary

| Category | Count | S | M | L | ★★★ |
|---|---|---|---|---|---|
| A Control plane | 10 | 4 | 6 | 0 | 0 |
| B Determinism | 10 | 2 | 6 | 2 | 2 |
| C Telemetry | 10 | 3 | 6 | 1 | 3 |
| D Hot-reload | 10 | 2 | 6 | 2 | 4 |
| E ECS/gameplay | 10 | 2 | 5 | 3 | 4 |
| F Physics/nav | 10 | 3 | 4 | 3 | 6 |
| G LLM NPC | 10 | 4 | 3 | 3 | 5 |
| H Generative content | 10 | 3 | 5 | 2 | 5 |
| I Render evidence | 10 | 5 | 3 | 2 | 4 |
| J Safety | 10 | 4 | 5 | 1 | 5 |
| **Total** | **100** | **32** | **49** | **19** | **38** |

**Recommended first vertical slice (roadmap #3 bootstrapping):**
AJ-11 → AJ-12 → AJ-04 → AJ-13 → AJ-14 (deterministic world + snapshot + replay)
then AJ-30 (machine verdicts) then AJ-01 (daemon). That chain turns the engine
into something an agent can *observe, act on, and verify* — the minimum
AI-native loop. Everything else compounds on it.

---

## Open questions for the council (pre-plan)

1. Is a daemon+JSON-RPC control plane (AJ-01) worth it versus in-process-only?
2. Does an archetype ECS (AJ-41) conflict with the existing `FNode` scene tree,
   or should gameplay sit beside it?
3. Which three features give the highest AI-native ROI per unit effort?
4. What is the realistic slice order for a single-owner repo with 2 worktrees?

---

## Council reconciliation (see `FEATURE_ROADMAP_AI_NATIVE_100_COUNCIL.md`)

The three-critic council adopted five corrections: ECS sits beside `FNode`
(AJ-41); the daemon (AJ-01/02/07) is deferred behind the in-process loop;
determinism is ordered AJ-11→12→16→13→14→19; AJ-20/74/97 and full AJ-15/41/61
are research, not slices; and eight missing features are added.

### Missing features added by the council

- **AI-MISS-1** Observation digest — one call returns a compact world summary
  (entities, nearest, camera image, recent events) sized for an LLM context.
- **AI-MISS-2** Action schema versioning — versioned, validated action set so
  recorded trajectories survive engine changes.
- **AI-MISS-3** Verdict diffing — machine comparison of two test reports.
- **AI-MISS-4** Prompt-to-patch sandbox — apply a diff in an isolated worktree
  and run the verification gate before merge.
- **AI-MISS-5** Trajectory dataset export — (obs, action, verdict) tuples.
- **AI-MISS-6** Failure taxonomy — classify compile/render/logic/timing.
- **AI-MISS-7** Natural-language acceptance assertion — e.g. "the cube sits on
  the plane" compiled to a geometric assertion.
- **AI-MISS-8** Cost ledger per action — frame ms, memory, compile seconds.

The revised **Phase-1 backlog (20 items)** and the keep/defer/kill split live in
the council document; only Phase 1 is specced for immediate implementation under
`specs/ai-native-game-framework/`.
