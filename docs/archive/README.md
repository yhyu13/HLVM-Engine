# docs/archive/

This directory holds old session outputs, debug logs, and historical artifacts that
are **no longer load-bearing** for the project but kept locally for reference.

**What's here:**

- `cron-tick-logs/` — 9156 auto-generated `PIPELINE_HEALTH_*.md` and `OVERSEER_HEALTH_*.md` files from a now-decommissioned cron pipeline. Each file is a single tick log; nothing in them is unique to any one of them. Deleted 2026-09-01 (Phase 3 cleanup).
- `repair-attempts-2026-07-26-to-2026-07-30/` — pre-Phase-1 repair notes. Kept for historical continuity.

**What was here but moved/deleted 2026-09-01:**

- All `PIPELINE_HEALTH_*.md` and `OVERSEER_HEALTH_*.md` files in `docs/` — moved to `archive/cron-tick-logs/` then deleted (no unique content).
- Stray tick logs in `home/hangyu5/Documents/Gitrepo-My/HLVM-Engine/docs/` (bot path bug, identical content) — deleted.

**What is preserved at root of `docs/`:**

- `GOAL_2026-09-01.md` — the active goal doc (this phase)
- `AI_NAVIGATION.md` — agent orientation map
- `TEST_GUIDELINES.md` — assertion policy
- `PHASE_1_REPORT.md`, `PHASE_1_SDD_TDD_AUDIT.md`, `PHASE_2_AI_NATIVE_AUDIT.md`, `PHASE_3_REDUNDANT_FILES_REPORT.md`
- `DIAGNOSTIC_*.md` — incident-specific investigations (one per incident)
- `MATERIAL_CONVENTIONS.md`, `DISPATCHER_PROMPT.md` — load-bearing policy docs

**What lives in `docs/archive/repair-attempts-2026-07-26-to-2026-07-30/`:**

5.2M of pre-Phase-1 repair attempts. Kept because each one documents a real bug it tried to fix.

## Cleanup 2026-12-11 — archive low-ROI run artifacts

Moved out of the `docs/` top level (history preserved via `git mv`, nothing
deleted except the zero-byte `Document`):

- `run-artifacts/competition/` — `COMPETITION_*` cycle logs.
- `run-artifacts/overseer/` — `OVERSEER_*` health/escalation logs (incl. root strays).
- `run-artifacts/build-results/` — `BUILD_RESULT_cycle_*`.
- `pending/` — `PENDING_*` tick notes and review drafts.
- `diagnostics/` — `DIAGNOSTIC_*`, `INTEGRITY_AUDIT_*`, `PUSH_BLOCKER_*`, `P0_CRITIQUE`/`P0_EXEC`/`P0_R2-R4` evidence.
- `verification/` — `VERIFY_*`, `VERIFICATION_*`, `_verify_*`.
- `scores/` — `WIN_*`, `TASTE_SCORE.md`; `scores-history/` — the old `docs/SCORES/` tree.
- `phases/` — `PHASE_*` reports and the retired `GOAL_2026-09-01.md`.
- `misc/` — tick notes, `.competition.lock`, `.overseer_tick_done_*`.
- `drafts/` — root `AI_Memory.md`, `AI_Task_template.md`, `AI_workflow(for human).md`.

Kept at the `docs/` top level as load-bearing: `AGENTS.md`-referenced workflow
docs (`GIT_WORKFLOW.md`, `REVIEW.md`, `TESTING.md`, `AI_NAVIGATION.md`),
`FEATURE_ROADMAP_2026-09-09.md` (roadmap #2), the new AI-native roadmap,
`GOAL_2026-09-09.md`, `P0_PLAN_2026-09-09.md`, `ROADMAP_*` refreshes,
`TEST_GUIDELINES.md`, `MATERIAL_CONVENTIONS.md`, `DISPATCHER_PROMPT.md`,
`docs/agents/`, `docs/reference_renders/`, and `docs/superpowers/`.