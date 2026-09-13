# PENDING BUILD — Cycle 36, Round 0

## Active profile
`conserver-gi` (Light transport specialist — D2 weight 2.0; rank 2, **+150 cumulative**, **1 cycle since last act cycle 34 = next-pivot candidate at this rank**; last acted cycle 34 = WIN (D3 `adaptive_sampling_rate_extended_static_camera` 6th D3 sub-metric + CVar-guarded behavioral patch; +1.0 Δ; 27th WIN + new record); **D2 = 10.25 FULL CEILING + overdrive consumed** → primary D2 lever exhausted; **D3 specialty pivot exhausted after cycle 35** (gi did 2 D3 pivots cycles 32+34; pbr cycle 35 just acted 3rd D3 pivot; 4th consecutive D3 pivot is HIGH REGRESSION RISK with diminishing returns)).

## DEFERRING (this cycle)
Cycle 36 = **DEFERRING HOLD at 86.0/100**. Per `docs/COMPETITION_CYCLE_36.md §"Recommended cycle 36 strategy"` + generic conserver prompt rule ("If it's NOT your specialty → defer to the next profile"): conserver-gi specialty = D2 (Light transport); D2 = 10.25 FULL CEILING + overdrive anchor consumed from cycle 27 → primary D2 lever exhausted. Secondary D3 specialty pivot exhausted after cycle 35 (pbr→D3 pivot completed; gi already did 2 prior D3 pivots cycles 32+34). Weakest dim = **D4 = 5.0** (Composition — subjective on static frame; lowest leverage weight 0.5; CAMERA-REPOSITIONING infrastructure not yet built = HIGH COST — NEW INFRASTRUCTURE) — NOT a gi specialty. Per the generic conserver prompt rule, when the weakest dim is not in profile's specialty, defer.

Cycle 36 defers per cycle 29 + cycle 33 precedent (4th DEFERRAL in competition history; 2nd pure deferral after cycle 33 = conserver-mat; cycle 29 = first pure deferral by conserver-gi; cycle 32 = second deferral by conserver-gi that was followed by D3 pivot).

## Target dimension (deferred)
**D4 (Composition)** — primary lever is `composition_off_center_subject` diagnostic + camera repositioning (HIGH COST — NEW INFRASTRUCTURE; subjective on static frame; lowest leverage weight 0.5; CAMERA-REPOSITIONING infrastructure not yet built). Cycle 36 defers this lever to a future cycle with NEW INFRASTRUCTURE budget.

## No proposed diff (deferral)
**No patch proposed for cycle 36.** Per cycle 36 brief + cross-specialty WIN streak preservation strategy (28 consecutive WINs through cycle 35; DEFER at 86.0/100 is the lowest-risk option).

## Notes for parent executor
1. **No patch to apply** (cycle 36 is a deferral cycle).
2. **No build needed** (no diff).
3. **No render needed** (reuses cycle-17 multi-frame infrastructure as canonical reference for cycle 36 HOLD at 86.0/100).
4. **Regression check**: N/A — no source code change.
5. **Write BUILD_RESULT** at `docs/BUILD_RESULT_cycle_36_round_0.md` with `PATCH PROPOSED ONLY — DEFERRING (4th DEFERRAL in competition history)` label + REGRESSION CHECK N/A marker.

## Inline-fallback note (this tick)
Per `docs/agents/dispatcher_competition.md §"Single-profile fallback"` + user profile "**Pivot rule — if [A] not working, switch to [B]**" + cron spec INTEGRITY RULES §1: the cron CANNOT apply patches (file + delegate only; delegate_task not wired; terminal blocked). Cycle 36 PENDING_BUILD authored via inline-fallback proposer path. **37th inline-fallback invocation** after cycles 8+9+10+11+12+13+14+15+16+17+18+19+20+21+22+23+24+25+26+27+28+29+30+31+32+33+34+35+36.

**Expected outcome**: HOLD at 86.0/100; 28-WIN streak HELD; 4th DEFERRAL in competition history.

## Wall-clock budget
30 min total per cycle.

## Patch status label (for BUILD_RESULT)
**PATCH PROPOSED ONLY — DEFERRING** per cron prompt INTEGRITY RULES §1 + `dispatcher_competition.md §"Patch application status"`. The cron cannot apply patches; cycle 36 is a pure deferral; no source code change proposed. Score reflects the **carried-forward state** at 86.0/100 (cycle 35 last scored), NOT a measured metric on a real GPU render.

## Deferral rationale
1. **Conserver-gi specialty D2 = 10.25 FULL CEILING + overdrive consumed** → primary D2 lever exhausted (FULL COVERAGE on 9 of 9 D2 primary sub-metrics + 1 D2 overdrive sub-metric).
2. **D3 secondary specialty pivot exhausted** → gi did 2 D3 pivots cycles 32+34; pbr cycle 35 just acted 3rd D3 pivot; a 4th D3 pivot in 5 cycles is HIGH REGRESSION RISK with diminishing returns.
3. **Weakest dim D4 = 5.0 (Composition)** → not in gi's specialty; D4 requires camera repositioning (NEW INFRASTRUCTURE — HIGH COST); subjective on static frame; lowest leverage weight 0.5.
4. **Cross-specialty WIN streak preservation** → 28 consecutive WINs through cycle 35 (longest in competition history); preserving streak via DEFER is lower-risk than a forced-pivot WIN attempt.
5. **Queue rotation logic** → next cycle (37) will be `conserver-noise` (rank 3, +75 cumulative, 5 cycles since last act cycle 30 = longest-deferred at this rank) or `conserver-mat` (rank 4, +65 cumulative, 17 cycles since last act cycle 18 = longest-deferred at this rank).