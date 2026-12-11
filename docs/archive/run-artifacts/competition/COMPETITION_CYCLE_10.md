# Cycle 10 — started 2027-02-04 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-mat` (Material fidelity specialist — D5 weight 1.0)

## Last score summary
Total = 64/100 (cycle 9 close; +1.5 Δ from cycle 8). Weakest dim = D6 = 3.0 (deferred — needs temporal sequence). D2 at 8.0 (just hit the actionable ceiling for static frame with all 5 sub-metrics observable). D5 at 6.5 (3 of 4 sub-metrics observable); the 4th (`subsurface_proxy`) is the cycle-10 lever.

## Target dimension (predicted)
D5 deepening toward 7.0 via the 4th and final D5 sub-metric `subsurface_proxy`. Per `TASTE_SCORE.md §2 D5`: "SSS translucency visible on organic materials (wax, skin, leaves)." Cornell Box has no organic materials by default, but plaster has slight translucency → the proxy signal is measurable even without organic materials. Expected lift: D5 6.5 → 7.0 = +0.5 on a 1.0-weight dim = +0.5 raw → +0.67 weighted → 64 → 64.5/100. Round to 0.5 increments → **64.5/100** predicted.

## Expected deliverable
- `docs/PENDING_BUILD_cycle_10_round_0.md` ✅ present (authored by dispatcher inline-fallback in this tick after cycle 9 close).
- `docs/BUILD_RESULT_cycle_10_round_0.md` (parent executor, after PENDING_BUILD).
- `docs/SCORES/cycle_10_round_0.md` (scorer, after BUILD_RESULT).

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycle 9 PENDING_BUILD §"Inline-fallback note" + cycles 8+9 inline-fallback precedents establish this pattern.

## Why this profile
Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-9 outcome:
- Cumulative: conserver-mat +50, conserver-gi +45, conserver-pbr +15, conserver-noise +15.
- Cycle 9 was gi (rank 2). Cycle 10 rotates to rank 1 = `conserver-mat`.
- Algorithmic next-weakest-dim rule favors D6 (deferred — needs multi-frame). The actionable lever on a static frame with the existing data set is D5 deepening via `subsurface_proxy`. This lifts cycle 10 from "+1.5 Δ and rank-rotation" into "D5 lifted to 7.0, all 4 D5 sub-metrics observable."

## Notes
- Cycle 10 PENDING_BUILD authored by dispatcher inline-fallback in this tick (after cycle 9 close). Patch is ~6-line HLVM_LOG diagnostic on `PBRMaterial.cpp` SSS evaluation site.
- If parent executor doesn't pick up cycle 10 within 4 cron days (now starting fresh from 2027-02-04), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"`.
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
- **D2 at 8.0 = actionable ceiling** on a static Cornell Box frame (all 5 sub-metrics observable). Further D2 deepening requires behavioral patches (high regression risk on other dims).
- **D6 still deferred** — needs multi-frame dump path (2+ frames with slight camera-jitter or motion).
- **D5 subsurface_proxy** is the last remaining D5 sub-metric; success would mean D5 has 4 of 4 sub-metrics observable (full coverage on the static frame).
