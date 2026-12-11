# Council Review — AI-Native Game Framework 100 (Roadmap #3)

Three independent critic passes over `docs/FEATURE_ROADMAP_AI_NATIVE_100.md`
(AJ-01 … AJ-100). Run 2026-12-11. Subagent execution was unavailable in the
session environment (model sign-in), so the three reviews were performed by the
orchestrator as separate adversarial passes and then synthesized. Verdicts below
are grounded in repo facts checked at review time: `FDeterministicRng` exists
(`Engine/Source/Common/Public/Utility/Deterministic/DeterministicRng.h`), a pass
registry test exists (`Test/TestRenderPassRegistry.cpp`), an MCP plugin scaffold
exists (`Engine/Source/Plugin/hlvm-engine-mcp/`), there is no ECS, and
`docs/TESTING.md` defines L1–L4.

---

## Council 1 — Architect (feasibility)

**Verdict:** Buildable, but only after three architectural corrections. The
catalog is internally coherent; the danger is treating independent clusters as
simultaneous.

1. **ECS vs FNode (AJ-41/AJ-49).** `FNode` is a transform hierarchy, not a data
   model. Do not "extend FNode into an ECS". Introduce an ECS that owns
   gameplay data and mirrors transforms into `FNode` for rendering. AJ-49
   (entity relationship graph) then becomes a thin layer over the ECS, not a
   second hierarchy.
2. **Daemon first is wrong (AJ-01/AJ-07).** A persistent JSON-RPC daemon
   multiplies every downstream feature's test surface. The engine already is a
   process-per-test model and that is fine for agents. Land AJ-04 (snapshot),
   AJ-13 (replay), AJ-14 (state hash), AJ-30 (machine verdicts) in-process
   first; defer AJ-01/AJ-02/AJ-07 until the loop is proven. AJ-05 (capability
   manifest) is cheap and should precede the daemon.
3. **Determinism is a prerequisite, not a peer (AJ-11/12/16/20).** AJ-11
   fixed-tick and AJ-12 named RNG streams must land before any replay/hash
   feature, or AJ-13/14/15/19 produce false confidence. AJ-16
   (single-threaded replay) is required to make AJ-13 trustworthy. AJ-20
   bit-exact physics is a research project — defer behind a real physics
   backend (AJ-51).
4. **Hidden dependencies.** AJ-15 rollback needs the ECS snapshot path (AJ-04 +
   AJ-41). AJ-31 hot-reload needs AJ-06 scripting + AJ-35 state capture. AJ-61
   LLM NPC needs AJ-02 tool surface + AJ-66 moderation + AJ-67 stubs before it
   is testable.
5. **Parallelizable groupings (single owner, 2 worktrees):** Group P (pure
   Common, no GPU): AJ-12, AJ-14, AJ-30, AJ-21. Group R (Runtime, frame/render):
   AJ-11, AJ-17, AJ-83, AJ-89. These do not share files and can run in two
   worktrees.

**Top 5 corrections:** (1) demote AJ-01/07 behind the in-process loop;
(2) ECS beside FNode, not inside it; (3) determinism cluster strictly ordered
AJ-11→12→16→13→14; (4) AJ-20 and AJ-74 (material graph) are research, not
slices; (5) capability manifest AJ-05 moves to Phase 1 because it de-risks tool
use cheaply.

---

## Council 2 — AI-native strategist (value)

**Verdict:** Roughly 60% of the catalog is genuinely AI-native; 40% is a human
editor in costume. Fix the loop, then the marquee features pay off.

1. **Genuinely AI-native (observe/act/prove/iterate):** AJ-04, AJ-11–14, AJ-19,
   AJ-21–24, AJ-30, AJ-41–42, AJ-43, AJ-61, AJ-67, AJ-70, AJ-82, AJ-83, AJ-89,
   AJ-94, AJ-98. These let an agent see, act, and prove.
2. **Human-editor in costume:** AJ-33/AJ-50 (inspector UIs), AJ-57 (ragdoll
   authoring), AJ-59 (debug draw), AJ-80 (content gate UI), AJ-87 (photo mode),
   AJ-88 (sky presets) unless they are exposed as data + captured images. Keep
   only the data/capture half.
3. **Missing features (the real gaps):**
   - **AI-MISS-1** Observation digest: one call returns a compact world summary
     (entities, nearest, camera image, events) sized for an LLM context.
   - **AI-MISS-2** Action schema versioning: versioned, validated action set so
     recorded agent trajectories survive engine changes.
   - **AI-MISS-3** Verdict diffing: machine comparison of two test reports
     (what improved/regressed), not just pass/fail.
   - **AI-MISS-4** Prompt-to-patch sandbox: apply an agent diff in an isolated
     worktree and run the verification gate automatically before merge.
   - **AI-MISS-5** Trajectory dataset export: record (obs, action, verdict)
     tuples for training/eval.
   - **AI-MISS-6** Failure taxonomy: classify failures (compile/render/logic/
     timing) so an agent picks the right fix strategy.
   - **AI-MISS-7** Natural-language acceptance assertion: "the cube sits on the
     plane" compiled to a geometric assertion.
   - **AI-MISS-8** Cost ledger per action (frame ms, memory, compile s) so
     agents optimize under budget.
4. **Highest AI-native ROI:** AJ-11, AJ-14, AJ-04, AJ-30, AJ-21, AJ-83, AJ-82,
   AJ-19, AJ-94, AI-MISS-1.
5. **Lowest value / vanity:** AJ-33, AJ-50, AJ-57, AJ-59, AJ-87, AJ-88, AJ-38,
   AJ-10, AJ-90, AJ-78 (animation retarget is a product in itself).

**Sharpest reframe:** Stop calling it an "AI-native game framework" until the
engine can (1) emit a compact observation, (2) accept a validated action, (3)
return a machine verdict, (4) reproduce it from a capsule. Build that loop;
almost every feature then serves it.

---

## Council 3 — Scope skeptic (delivery)

**Verdict:** 100/100 is a fantasy for one owner with roadmap #2 unfinished.
Ships maybe 18–25 in the next phase. Cut hard now.

1. **Realistic next-phase count:** 20 features, of which at most 6 are L. 38
   items are ★★★ and 19 are L; a single owner cannot carry that alongside the
   existing roadmap #2 tail. A defensible target is 20 landed, 40 deferred,
   40 killed-for-now.
2. **Research projects masquerading as features:** AJ-15 (rollback netcode),
   AJ-20 (bit-exact physics), AJ-41 (full archetype ECS), AJ-61 (LLM NPC
   runtime), AJ-74 (material graph→HLSL), AJ-97 (deterministic builds). Each is
   multi-month or multi-quarter. AJ-108 (none) — but note AJ-84 GPU-driven
   scene and AJ-53 navmesh are also large.
3. **Under-specified acceptance.** The catalog gives effort/risk but no
   per-feature acceptance evidence. Required: every feature names its
   `docs/TESTING.md` level and a checkable artifact. GPU features (AJ-17/25/82/
   83/84/85) require L4 with frame dumps; determinism features (AJ-11–14/19)
   require L2 repeat-run hash equality; safety features (AJ-91/92) require an
   L2 negative test (the violation is blocked).
4. **Tracer bullet (no GPU/determinism landmines):** AJ-12 (named RNG streams)
   → AJ-21 (JSONL events) → AJ-30 (machine test verdicts) → AJ-04 (snapshot +
   JSON diff) → AJ-05 (capability manifest). All Common/Runtime-test level,
   L2-verifiable, no shaders, no device. This gives a demonstrable AI-native
   win in days.
5. **Hard cut:**
   - **Keep (20):** AJ-04,05,11,12,13,14,17,19,21,22,23,24,30,41(phase-1
     subset),43,61(worker+stub),67,82,83,94.
   - **Defer (40):** AJ-01,02,06,07,08,09,15,16,18,20,31,32,34,35,36,37,39,40,
     42,44,45,49,51,52,53,55,56,63,68,70,71,72,75,76,77,84,85,86,89,91.
   - **Kill for now (40):** AJ-03,10,25,26,27,28,29,33,38,46,47,48,50,54,57,58,
     59,60,62,64,65,66,69,73,74,78,79,80,81,87,88,90,92,93,95,96,97,98,99,100.

**Single biggest risk:** building the marquee LLM/ECS/rollback features before
the observation→action→verdict loop exists, which yields impressive demos and
zero verifiable progress.

---

## Synthesis — revised scope

The three councils converge on one move: **build the loop, defer the marquee.**
Their counts differ but the direction is identical.

### Corrections adopted into the catalog
1. ECS (AJ-41) sits **beside** `FNode`, not inside it; AJ-49 is a thin ECS
   layer. (C1, C3)
2. Daemon (AJ-01/02/07) is **deferred**; the in-process snapshot/replay/verdict
   loop comes first; AJ-05 capability manifest promotes to Phase 1. (C1, C3)
3. Determinism order is fixed: AJ-11 → AJ-12 → AJ-16 → AJ-13 → AJ-14 →
   AJ-19. (C1, C3)
4. AJ-20 (bit-exact physics), AJ-74 (material graph), AJ-97 (repro builds), and
   full AJ-41/61/15 are **research**, not slices. (C3)
5. Eight missing features added as **AI-MISS-1…8**, with AI-MISS-1
   (observation digest) and AI-MISS-4 (prompt-to-patch sandbox) promoted to
   Phase 1. (C2)

### Phase-1 backlog (tracer bullet → loop), 20 items
Ordered; each names verification level.

| # | ID | Feature | Level | Worktree group |
|---|---|---|---|---|
| 1 | AJ-12 | Named RNG streams | L2 (repeat hash) | P-common |
| 2 | AJ-16 | Single-threaded deterministic replay | L2 | P-common |
| 3 | AJ-11 | Fixed-tick clock | L2 | P-runtime |
| 4 | AJ-14 | Per-tick state hash | L2 | P-runtime |
| 5 | AJ-21 | JSONL structured events | L2 | P-common |
| 6 | AJ-30 | Machine-readable test verdicts | L2 | P-common |
| 7 | AJ-05 | Capability manifest | L2 | P-common |
| 8 | AJ-04 | World snapshot + JSON diff | L2 | P-runtime |
| 9 | AJ-13 | Input record/replay + checksum | L2 | P-runtime |
| 10 | AJ-19 | Repro capsule | L2 | P-runtime |
| 11 | AI-MISS-1 | Observation digest | L2 | P-runtime |
| 12 | AI-MISS-4 | Prompt-to-patch sandbox | L3 | tooling |
| 13 | AJ-23 | Anomaly → auto bug report | L3 | P-runtime |
| 14 | AJ-24 | "What just happened" timeline | L2 | P-runtime |
| 15 | AJ-41a | Minimal ECS (entities+components+query) | L2 | P-common |
| 16 | AJ-43 | Text prefab format | L2 | P-runtime |
| 17 | AJ-83 | Pass-level A/B diff | L4 | P-render |
| 18 | AJ-82 | Render scorecard gate | L4 | P-render |
| 19 | AJ-89 | Debug channel captures | L4 | P-render |
| 20 | AJ-94 | Auto-rollback on failed verification | L3 | tooling |

### Phase-2/3 (deferred, 40) and Phase-4 (killed-for-now, 40)
As listed in Council 3 §5, reconciled with Council 1/2 rankings. The full
100 remain catalogued for future reconsideration; only the Phase-1 set is
specced for immediate implementation.

### Verification contract (applies to every feature)
- Determinism features: two runs with the recorded seed produce identical
  state hashes (`L2`, `--TestRepeatNum=2`).
- Telemetry features: the emitted JSONL/JUnit parses and asserts a schema (`L2`).
- Render features: frame dump + image metric within tolerance (`L4`), or an
  explicit "L4 not run (no GPU)" statement (`docs/TESTING.md:18`).
- Safety features: a negative test proves the forbidden action is blocked (`L2`).
