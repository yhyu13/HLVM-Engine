# Feature Specification: AI-Native Game Framework Loop

**Feature Branch**: `ai-native-game-framework`

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "100 fancy game-framework features for the AI-native age; council-reviewed and sliced for implementation on the dev branch via Agent Manager worktrees."

**Source catalog**: `docs/FEATURE_ROADMAP_AI_NATIVE_100.md` (AJ-01…AJ-100 + AI-MISS-1…8)
**Council review**: `docs/FEATURE_ROADMAP_AI_NATIVE_100_COUNCIL.md`

## Context

HLVM-Engine today renders well but is not yet *agent-operable*: there is no
fixed-tick deterministic clock, no world snapshot, no machine-readable test
verdict, and no compact observation for a model. The 100-feature catalog is the
long horizon. This spec scopes the **first vertical slice**: the
observe → act → prove → reproduce loop that every later feature compounds on.
The remaining catalog items are tracked as deferred backlog in `tasks.md` and
are out of scope for this spec's acceptance.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Deterministic replay & state verification (Priority: P1)

An agent makes a gameplay/engine change, runs the same recorded seed twice, and
gets byte-identical per-tick state hashes, so it can trust that a behaviour
change (or its absence) is real.

**Why this priority**: without determinism every later "verify" claim is
unfounded; this is the base of the loop.

**Independent Test**: run a headless test twice with the same seed and assert
the tick-hash stream is identical; flip one gameplay constant and assert the
stream diverges.

**Acceptance Scenarios**:

1. **Given** a fixed root seed, **When** the simulation ticks N times twice,
   **Then** the two per-tick hash sequences are identical.
2. **Given** a replay recorded at L2, **When** replayed with the single-threaded
   deterministic scheduler, **Then** the frame checksums match.
3. **Given** one changed gameplay parameter, **When** replayed, **Then** the
   state hash diverges at the first affected tick.

---

### User Story 2 - Machine-readable observability (Priority: P1)

Every subsystem emits structured JSONL events and every test emits a
machine-readable verdict (test, status, seed, repro capsule, metrics), so an
orchestrator reads results without parsing console text.

**Why this priority**: an agent must consume results reliably; text logs are a
bottleneck.

**Independent Test**: run one test, parse its JSON verdict, and assert required
fields exist and status matches the process exit code.

**Acceptance Scenarios**:

1. **Given** a passing test, **When** the run completes, **Then** a JSON verdict
   reports `passed` and the process exits 0.
2. **Given** a failing assertion, **When** the run completes, **Then** the JSON
   verdict reports `failed` with the failing RECORD name and a non-zero exit.
3. **Given** a telemetry-enabled run, **When** events are emitted, **Then** each
   line parses as JSON with a correlation id and no absolute machine path.

---

### User Story 3 - World snapshot + observation digest (Priority: P1)

An agent can capture the whole playable world to one file, diff two snapshots
as JSON, and request a compact observation digest sized for a model context.

**Why this priority**: comparison and observation are how an agent knows what
changed and what to do next.

**Independent Test**: capture a snapshot, mutate one entity, capture again,
diff, and assert exactly the mutated field appears; assert the observation
digest stays under a fixed byte budget.

**Acceptance Scenarios**:

1. **Given** a loaded scene, **When** a snapshot is captured, **Then** reloading
   it restores identical entity/component state and the per-tick hash.
2. **Given** two snapshots differing by one transform, **When** diffed, **Then**
   the JSON diff names that entity and field only.
3. **Given** a world of >1000 entities, **When** an observation digest is
   requested, **Then** it returns within the byte budget and includes nearest
   entities plus recent events.

---

### User Story 4 - Agent verification loop / prompt-to-patch sandbox (Priority: P2)

An agent submits a patch; the system applies it in an isolated worktree, runs
the verification gate, and returns a verdict plus a failure taxonomy, rolling
back on failure.

**Why this priority**: this is the autonomy multiplier, but it depends on US1–3.

**Independent Test**: apply a known-good patch and a known-bad patch; assert the
gate passes the first and rejects + rolls back the second.

**Acceptance Scenarios**:

1. **Given** a clean base and a valid patch, **When** submitted, **Then** the
   gate runs the slice's verification and reports `passed`.
2. **Given** a patch that breaks compilation, **When** submitted, **Then** the
   gate reports `failed` with failure class `compile` and the base is unchanged.
3. **Given** a verification failure, **When** the gate finishes, **Then** the
   worktree is rolled back to the base and a repro capsule is attached.

---

### User Story 5 - Gameplay ECS + text prefab foundation (Priority: P2)

A minimal archetype ECS (entities, components, queries) sits beside `FNode` and
a text prefab format instantiates entities, so gameplay data is authorable and
diffable by agents.

**Why this priority**: gameplay features need a data model before content scales.

**Independent Test**: instantiate a text prefab, query components, assert the
entity/component counts and that transforms mirror into `FNode`.

**Acceptance Scenarios**:

1. **Given** a text prefab, **When** instantiated, **Then** entities and
   components exist and deterministic iteration order is stable.
2. **Given** entities with a Position component, **When** queried, **Then** only
   matching entities return, in stable handle order.
3. **Given** an entity transform change, **When** the frame renders, **Then** the
   corresponding `FNode` world transform is updated.

---

### User Story 6 - Render evidence for AI-authored content (Priority: P3)

An agent can request a pass-level A/B diff, a quality scorecard, and debug
channel captures as auditable image evidence.

**Why this priority**: needed before agents can safely change rendering, but
gated on a real GPU and later than the deterministic loop.

**Independent Test**: render one frame, dump pass outputs, and assert the metric
report and per-pass diff files exist and scores are within tolerance.

**Acceptance Scenarios**:

1. **Given** a rendered frame, **When** a pass dump is requested, **Then**
   per-pass images and a metrics report are written.
2. **Given** two builds, **When** compared, **Then** the A/B tool names changed
   passes and regions.
3. **Given** no GPU, **When** a render test runs, **Then** it stops at L3 and the
   evidence block states "L4 not run".

### Edge Cases

- Determinism under multithreading: replay must run single-threaded or prove
  order independence; otherwise hashes are declared non-authoritative.
- Snapshot of a scene with in-flight async texture loads: snapshot must either
  wait or record the pending load set.
- Observation digest for a huge world must degrade gracefully (summarize, not
  truncate mid-JSON).
- Machine verdict when the process crashes before writing: a watchdog writes a
  `crashed` verdict from the crash artifact bundle.

## Requirements *(mandatory)*

- **FR-001**: A fixed-tick simulation clock decoupled from render frame rate.
- **FR-002**: Named deterministic RNG streams derivable from one root seed.
- **FR-003**: Single-threaded deterministic replay mode selectable at runtime.
- **FR-004**: Per-tick 64-bit world-state hash, cheap enough to run in tests.
- **FR-005**: Input record/replay producing per-frame checksums.
- **FR-006**: Repro capsule bundling scene + inputs + seeds + build id.
- **FR-007**: JSONL structured event stream with correlation ids and redaction.
- **FR-008**: Machine-readable test verdict (JSON/JUnit) with seed and capsule.
- **FR-009**: Engine capability manifest (ops, args, examples).
- **FR-010**: World snapshot save/load + human-readable JSON diff.
- **FR-011**: Compact observation digest under a configurable byte budget.
- **FR-012**: Prompt-to-patch sandbox: isolated worktree, gate, taxonomy, rollback.
- **FR-013**: Anomaly detector that writes a bug report with a repro capsule.
- **FR-014**: "What just happened" timeline query over recent events.
- **FR-015**: Minimal archetype ECS beside `FNode` with stable handles.
- **FR-016**: Text prefab format that instantiates entities deterministically.
- **FR-017**: Pass-level A/B frame diff.
- **FR-018**: Render quality scorecard (SSIM/PSNR/perceptual) as a gate.
- **FR-019**: Debug channel captures (normals/depth/albedo/roughness).
- **FR-020**: Auto-rollback on failed verification.

### Key Entities

- **SimulationClock**: tick index, fixed dt, seed, tick-hash stream.
- **RngStreamGraph**: named streams, derived from root seed.
- **WorldSnapshot**: entities, components, transforms, RNG state, pending loads.
- **ObservationDigest**: bounded summary (nearest entities, camera frame, events).
- **TestVerdict**: status, RECORD name, seed, capsule path, metrics, failure class.
- **CapabilityManifest**: operations with typed args and examples.
- **ReproCapsule**: the minimum file set that reproduces a run.
- **PatchGateResult**: passed/failed, failure class, worktree, rolled-back flag.

## Success Criteria *(mandatory)*

- **SC-001**: Two runs of the same seed produce identical tick-hash streams
  (verified by an L2 repeat test).
- **SC-002**: A test run yields a parseable JSON verdict whose status matches the
  process exit code.
- **SC-003**: A one-field entity change produces a JSON snapshot diff naming only
  that field.
- **SC-004**: An observation digest for 1000+ entities respects the byte budget
  and returns in <16 ms on the dev machine.
- **SC-005**: A bad patch is rejected, classified, rolled back, and leaves the
  base tree clean.
- **SC-006**: Every Phase-1 feature cites its `docs/TESTING.md` level and one
  checkable artifact in its PR evidence.

## Assumptions

- Phase 1 runs on the `dev` branch; implementation slices use Agent Manager
  worktrees (one slice per worktree).
- No GPU is guaranteed on every run; render features stop at L3 with an explicit
  statement when L4 is unavailable.
- The existing `FDeterministicRng` and pass registry are extended, not replaced.
- The daemon/control-plane features (AJ-01/02/07) are deferred and out of scope.
