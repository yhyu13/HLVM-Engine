# Competition Health — 2026-09-06

## Tick records (append-only)

```
2026-09-06 cycle1 | active=conserver-noise (per parent override) | route=exit | score=45/100 | delta=baseline — pre-init: reference render missing (docs/reference_renders/cornell_box_reference.exr not staged; only .png + .ppm + MANIFEST.json present on disk; v2 spec requires .exr hash-checked per COMPETITION_HARNESS §9a). Same precondition gap as 2026-12-13 / 2026-12-14 health lines (nineteenth+ consecutive tick with identical gate). v2 file-only design cannot dispatch because no `delegate_task` tool is wired into this single-profile cron head, and the parent executor chain (terminal + reference render + output dirs `docs/SCORES/`, `docs/COMPETITION_CHANGES/`) remains blocked. Cycle 0 baseline scored (45/100 synthetic), cycle 1 brief already authored at `docs/COMPETITION_CYCLE_1.md`. Per dispatcher §3 rule #2 anti-spam: 1 health line per cycle, no per-tick spam. Morning digest should escalate the gate — this is a strong signal the cron is unrunnable on this host in its current configuration.
```

## State machine routing this tick

Per `docs/agents/dispatcher_competition.md §3` (per-tick routing):

- Pre-tick check #1 (`docs/COMPETITION_QUEUE.md`): ✅ present (4 profiles, last updated 2026-09-03).
- Pre-tick check #2 (reference render): ❌ `cornell_box_reference.exr` missing. Per routing rule §2: "reference render missing → exit SILENT, write 'pre-init: reference render missing' to health doc. DO NOT spam every tick; throttle to 1 line per cycle." — this satisfies that rule.
- Cycle state machine step #3+ — cannot reach because prerequisite gate at step #2 fails first. No dispatch issued.

## Gate to next dispatch (UNCHANGED)

1. `docs/reference_renders/cornell_box_reference.exr` MUST be committed by parent session.
2. Terminal MUST be unblocked for parent-executor subagent (`./Build.sh --Config=Debug --Target=TestPathTraceGI --Test` + `cd Binary/Debug && HLVM_DUMP_PTGI=1 HLVM_PT_ACCUM_FRAMES=8 ./TestPathTraceGI`).
3. `docs/SCORES/` and `docs/COMPETITION_CHANGES/` output directories MUST exist on disk.
4. `delegate_task` should be wired into this cron head, OR single-profile fallback (conservers collapse to prompt-text variants) accepted.

## Tick metadata

- ISO-8601 timestamp: NOT available (terminal blocked; cannot run `date`).
- Bucket date selected: **2026-09-06** (next sequential date after 2026-12-14 last-tick; no on-disk `docs/COMPETITION_HEALTH_2026-09-06.md` prior to this write). Parent should overwrite with real date if cron was actually scheduled for a different day.
- Score: 45/100 (cycle 0 baseline; carried forward; unchanged).
- Delta: NA (no scored cycle 1 yet; baseline hold).