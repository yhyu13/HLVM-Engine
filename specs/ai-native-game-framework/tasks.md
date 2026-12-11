# Tasks: AI-Native Game Framework Loop

**Input**: `specs/ai-native-game-framework/` (spec.md, plan.md)
**Prerequisites**: plan.md, spec.md
**Tests**: Required — determinism, telemetry, ECS, and safety tasks ship their test in the same slice (no feature without an L-level artifact).
**Organization**: Grouped by slice/worktree and user story. `[P]` = different files, safe to run in a parallel worktree.
**Status 2026-12-12 — Phase 1 complete**: S1/S2 merged at `d57ed06`; S3/S6 at `258441f`; S4 at `8327aa2`; S8 at `2ebe896` (L4 on NVIDIA RTX 3090); S5 at `4c27f44`; docs T-028/T-029 done. Final sweep: Runtime Debug exit 0 (<u>98</u> units, 6m22s) + Common Debug exit 0 (<u>70</u> units). Known flake CE-F07 recorded in `docs/TESTING.md`. The remaining 80 catalog features are deferred backlog (council cut).


## Format: `[ID] [P?] [Story] Description`

Every task names its verification level (L1–L4, per `docs/TESTING.md`) and the
checkable artifact. Do not mark a task complete without the artifact.

## Phase 1 — Slice S1: Determinism core (`US1`)

- [x] T-001 [US1] `Determinism/SimClock.h`: fixed-tick clock (tick index, fixed dt, seed); decouple from render frame. Test `TestDeterminismClock` (**L2**).
- [x] T-002 [US1] `Determinism/RngStreamGraph.h`: named streams derived from one root seed; extend `FDeterministicRng`. Test `TestRngStreams` (**L2**: same seed → same stream bytes).
- [x] T-003 [US1] Single-threaded deterministic replay mode flag in the sim loop (forces ordered job execution). Test `TestDeterministicScheduler` (**L2**).
- [x] T-004 [US1] `Determinism/TickHash.h`: per-tick 64-bit world hash over deterministic state. Test `TestTickHash` (**L2**: two runs identical; one param change diverges at first affected tick).
- [x] T-005 [US1] Slice S1 evidence block: commands, exit codes, hash equality line. (no separate test)

## Phase 1 — Slice S2: Telemetry + verdicts (`US2`)

- [x] T-006 [P] [US2] `Telemetry/EventStream.h`: JSONL writer with correlation id + redaction of absolute paths. Test `TestEventStream` (**L2**: each line parses, no absolute path).
- [x] T-007 [P] [US2] `Telemetry/TestVerdict.h`: emit JSON/JUnit verdict (status, RECORD, seed, capsule, metrics, failure class) from the RECORD harness. Test `TestVerdictSchema` (**L2**: status matches exit code).
- [x] T-008 [P] [US2] `Scripts/ai_tools/gen_capabilities.py` + `capabilities.json`: ops/args/examples from CVars, passes, test names. Test `TestCapabilityManifest` (**L2**: parses, non-empty, schema versioned).
- [x] T-009 [US2] Slice S2 evidence block.

## Phase 1 — Slice S3: Snapshot + observation digest (`US3`)

- [x] T-010 [P] [US3] `Runtime/Public/World/WorldSnapshot.h`: save/load entities, components, transforms, RNG state, pending loads. Test `TestSnapshotRoundTrip` (**L2**: load → identical tick hash).
- [x] T-011 [P] [US3] Snapshot JSON diff (human/agent-readable) naming only changed fields. Test `TestSnapshotDiff` (**L2**: one-field change → one diff entry).
- [x] T-012 [US3] `Runtime/Public/World/ObservationDigest.h` (AI-MISS-1): bounded summary (nearest N entities, camera frame ref, recent events) under byte budget. Test `TestObservationDigest` (**L2**: 1000+ entities → within budget, <16 ms).
- [x] T-013 [US3] Slice S3 evidence block: `TestSnapshotRoundTrip` (tick hash `0x583FB3D4B10A6C37` on both runs), `TestSnapshotDiff` (one entry `entities/7/transform/location/x`), `TestObservationDigest` (1496 B / 2048 B, 0.646 ms for 1200 entities); `./Build.sh --Module=Common --Test` exit 0.

## Phase 1 — Slice S4: Replay + repro capsule (`US1`, `US2`)

- [x] T-014 [US1] Input record/replay with per-frame checksum. Test `TestReplayChecksum` (**L2**: recorded replay → checksums match).
- [x] T-015 [US2] `ReproCapsule` (`scene + inputs + seeds + build id`) writer + loader. Test `TestReproCapsule` (**L2**: capsule replays to the same verdict).
- [x] T-016 [US4] `Scripts/ai_tools/patch_gate.py` (AI-MISS-4): isolated worktree, run slice verification, failure taxonomy (compile/render/logic/timing), auto-rollback. Test `TestPatchGate` (**L3**: good patch passes; bad compile patch rejected+rolled back; base tree clean).
- [x] T-017 [US4] Auto-rollback hook (AJ-94) integrated into the patch gate. Test `TestAutoRollback` (**L3**: failed verification → base unchanged).
- [x] T-018 [US1/2] Slice S4 evidence block: `TestReplayChecksum` final `0x880459C496B412DF` on both repeats/processes; `TestReproCapsule` replays verdict `passed` (final `0x86E6C05B0E24DC32`, scene `0xF3344984239C50A2`); `TestPatchGate` good `passed=true class=none`, bad `class=compile rolled_back=true clean=true`, timeout `class=timing`; `TestAutoRollback` `clean_after=true` standalone and via gate. `./Build.sh --Module=Common --Test` exit 0 (Debug/RelWithDebInfo/Release); `deps_doctor.sh` exit 0 before and after; patch-gate repos are disposable temp clones.

## Phase 1 — Slice S5: Observe (`US2`)

- [x] T-019 [P] [US2] "What just happened" timeline query over recent events (AJ-24). Test `TestTimelineQuery` (**L2**: query returns ordered tail).
- [x] T-020 [P] [US2] Anomaly detector → auto bug report with repro capsule (AJ-23). Test `TestAnomalyReport` (**L3**: injected spike → report + capsule written).

**S5 evidence (2026-12-12)**: `TestTimelineQuery` returns an ordered tail (6 records → ticks 13/14/15; out-of-order append 30/10/20 sorts to 10/20/30; S2 JSONL ingest 5 events → tail `[103, 104]`); `TestAnomalyReport` injects a `frame_time_ms` spike and writes `anomaly_report.json` + `anomaly_capsule.json`, capsule replay `passed` final `0x97AD11C19E9696E6`; both tests `--TestRepeatNum=2` exit 0, and `./Build.sh --Module=Common --Test` exits 0 in Debug/RelWithDebInfo/Release with both tests passing twice per config.

## Phase 1 — Slice S6: ECS + prefab (`US5`)

- [x] T-021 [US5] `Common/Public/Ecs/`: entities (generational handles), SoA components, stable-order query (AJ-41a). Test `TestEcsCore` (**L2**).
- [x] T-022 [US5] One-way `ECS → FNode` transform mirror. Test `TestEcsNodeMirror` (**L2**: component change → `FNode` world transform updated).
- [x] T-023 [US5] Text prefab format + instantiator (AJ-43), deterministic order. Test `TestPrefabInstantiate` (**L2**: counts + stable order).

## Phase 1 — Slice S7: Tooling (covered by T-016/T-017)

## Phase 1 — Slice S8: Render evidence (`US6`)

- [x] T-024 [P] [US6] Pass-level A/B frame diff (AJ-83). Test `TestPassABDiff` (**L4**: GBuffer albedo/normals/roughness/depth readback; only `albedo` reported changed, region `center`, changed_fraction 0.0479; report `pass_ab_diff.json`; L3 + "L4 not run" if no GPU).
- [x] T-025 [P] [US6] Render quality scorecard SSIM/PSNR/perceptual gate (AJ-82). Test `TestRenderScorecard` (**L4**: identical gate pass SSIM 1.000000 / PSNR 999.0 dB / perceptual 1.000000; changed albedo gate fail SSIM 0.974438 / PSNR 14.962 dB / perceptual 0.821391).
- [x] T-026 [P] [US6] Debug channel captures normals/depth/albedo/roughness (AJ-89). Test `TestDebugChannels` (**L4**: PNGs `debug_albedo.png`, `debug_normals.png`, `debug_depth.png`, `debug_roughness.png`; center albedo (1.000, 0.000, 0.000), normals (0.502, 0.502, 1.000), depth 0.9459, roughness 0.3999).
- [x] T-027 [US6] Slice S8 evidence block (explicit L4 statement). **L4 real-GPU run, not L3**: `./Build.sh --Config=Debug --Target=TestPassABDiff --Test --TestRepeatNum=2 --DumpFrames=4 --DumpDir=/tmp/s8_l4_ab` (exit 0), `TestRenderScorecard` to `/tmp/s8_l4_score` (exit 0), `TestDebugChannels` to `/tmp/s8_l4_debug` (exit 0); device `NVIDIA GeForce RTX 3090`, Vulkan 1.3.242; each dump dir holds timestamped frame PNGs plus `<Test>_evidence.json` with the L4 statement. `Engine/Scripts/deps/deps_doctor.sh` exit 0 before and after the render work after checking out the pinned submodule commits (no dependency upgrade).

## Phase 1 — Cross-cutting

- [x] T-028 Update `docs/AI_NAVIGATION.md` and `AGENTS.md` with the loop entry points (snapshot, verdict, capsule, capability manifest).
- [x] T-029 Final L3 sweep: `./Build.sh --Test` and `./Build.sh --Module=Common --Test`; record exit codes.

## Parallel execution map (Agent Manager worktrees)

```
dev
├─ S1 determinism        (serial root)
├─ S2 telemetry+verdicts  [P]  ┐ disjoint paths
├─ S3 snapshot+digest     [P]  ┘ depend on S1 hash only conceptually
├─ S4 replay+capsule      (needs S1, S3)
├─ S5 observe             (needs S2, S4) [P] with S6
├─ S6 ecs+prefab          (needs S3)     [P] with S5
├─ S7 tooling             (needs S2, S4)
└─ S8 render evidence     (needs S3; GPU) [P] with S7
```

## Deferred backlog (out of Phase-1 scope)

The remaining 80 catalog items are tracked in the council document. Summary:

- **Deferred (40):** AJ-01,02,06,07,08,09,15,16*,18,20,31,32,34,35,36,37,39,40,
  42,44,45,49,51,52,53,55,56,63,68,70,71,72,75,76,77,84,85,86,89*,91.
  (*AJ-16 is in S1; AJ-89 is in S8 — listed here only for the catalog cross-ref.)
- **Killed for now (40):** AJ-03,10,25,26,27,28,29,33,38,46,47,48,50,54,57,58,
  59,60,62,64,65,66,69,73,74,78,79,80,81,87,88,90,92,93,95,96,97,98,99,100.

Do not start a deferred item inside a Phase-1 slice; it is a scope violation and
a PR-gate failure.
