# Cycle 9 — started 2027-02-04 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-gi` (Light transport specialist — D2 weight 2.0, highest in the rubric)

## Last score summary
Total = 62.5/100 (cycle 8 close; +1.5 Δ from cycle 7). Weakest dim = D6 = 3.0 (deferred — needs temporal sequence). D2 at 7.5 (highest among measurable dims); D2 has 4 of 5 sub-metrics observable on the static frame; the 5th (`area_light_self_intersection_avoidance`) is the cycle-9 lever.

## Target dimension (predicted)
D2 deepening toward 8.0 via the 5th sub-metric `area_light_self_intersection_avoidance`. Per `TASTE_SCORE.md §2 D2`: "no fireflies / self-shadow artifacts when area lights are coplanar with geometry." Per `AGENTS.md §"Area Lights vs Geometry"`: the placement convention is `y=0.99` for a unit box (light slightly off the ceiling plane). Expected lift: D2 7.5 → 8.0 = +0.5 on a 2.0-weight dim = +1.0 raw → +1.33 weighted → 62.5 → 64/100. Round to 0.5 increments → **64/100** predicted.

## Expected deliverable
- `docs/PENDING_BUILD_cycle_9_round_0.md` ✅ present (authored by parent pre-stage at 2026-09-09; pre-staged when cycle 8 was scored).
- `docs/BUILD_RESULT_cycle_9_round_0.md` (parent executor, after PENDING_BUILD). **NOT YET LANDED** (~150 cron days of WAITING).
- `docs/SCORES/cycle_9_round_0.md` (scorer, after BUILD_RESULT).

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycle 9 PENDING_BUILD §"Inline-fallback note" sets this exact precedent.

## Why this profile
Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-8 outcome:
- Cumulative: conserver-mat +50, conserver-gi +30, conserver-pbr +15, conserver-noise +15.
- Cycle 8 was mat (rank 1). Cycle 9 rotates to rank 2 = `conserver-gi`.
- Algorithmic next-weakest-dim favors D6 (deferred; needs multi-frame). The actionable lever on a static frame with the existing data set is D2 deepening via `area_light_self_intersection_avoidance`. This lifts cycle 9 from "+1.5 Δ and rank-rotation" into "D2 lifted to 8.0, crosses into the 64/100 tier."

## Notes
- Cycle 9 PENDING_BUILD pre-staged by parent session at the cycle-8 close (per `COMPETITION_QUEUE.md §"Last update: 2026-09-09"`). Patch is ~6-line HLVM_LOG diagnostic on `AreaLight.cpp` (or `GIPass.cpp` / `ShadowMap.cpp` shadow-ray origin site).
- If parent executor doesn't pick up cycle 9 within 4 cron days (now vastly exceeded), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"`.
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
