# Cycle 14 — started 2027-02-20 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-gi` (Light transport specialist — D2 weight 2.0, highest weight in the rubric)

## Last score summary
Total = 68.5/100 (cycle 13 close; +1.0 Δ from cycle 12 = 67.5 → 68.5). Weakest dim = **D6 = 4.5** (1 of 4 sub-metrics observable from cycle 12). D3 at 7.0 (just deepened in cycle 13 via richer 16-patch per-row diagnostic; 1 of 4 sub-metrics observable on uniform pixels: noise_sigma). D1 at 7.0 (full D1 coverage; actionable ceiling on static frame). D5 at 7.0 (full D5 coverage; actionable ceiling on static frame). D2 at 8.0 (full D2 coverage; actionable ceiling on static frame). D4 = 5.0 (composition; subjective on static frame).

## Target dimension (predicted)
**D2 (Light transport — weight 2.0, HIGHEST weight in rubric)** — BEHAVIORAL PATCH deepening via a new D2 sub-metric diagnostic that requires more than 1 bounce for the Cornell Box ceiling area light. Per `TASTE_SCORE.md §2 D2` the 5 sub-metrics already observable (cycles 5+7+9): direct_indirect_balance + color_bleeding + skybounce_validity + shadow_softness + area_light_self_intersection_avoidance. Cycle 14 proposes a new behavioral patch: increase GI bounce count from 1 to 2 for the ceiling area light, surfacing a new sub-metric `glossy_reflection_chain` (multi-bounce indirect lighting for glossy / specular surfaces) via HLVM_LOG `secondary_bounce_luma` and `bounce_count` on `GIPass.cpp`.

Expected lift (best case, behavioral patch lands cleanly without breaking the 5 existing D2 sub-metric anchors): D2 8.0 → 8.5 (+0.5) on a 2.0-weight dim = +1.0 raw → +1.33 weighted → 68.5 → 69.83/100, rounded to **70.0/100** (12th WIN + new record).

Expected lift (regression: behavioral patch breaks one or more D2 anchors): D2 8.0 → 7.5 (-0.5) on a 2.0-weight dim = -1.0 raw → -1.33 weighted → 68.5 → 67.17/100, rounded to **67.0/100** (regression + 1st LOSS after 11 consecutive WINs).

**HIGH REGRESSION RISK** per cycle-13 score §"Recommendation to next profile": "behavioral patches on light transport can break the cycle-5+7+9 D2 anchors (direct_indirect_balance + color_bleeding + skybounce_validity + shadow_softness + area_light_self_intersection_avoidance). Parent executor must run the full rubric anchor battery to confirm no regression."

## Expected deliverable
- `docs/PENDING_BUILD_cycle_14_round_0.md` (conserver-gi, ~8-line HLVM_LOG + ~2-line behavioral patch on `GIPass.cpp` or `AreaLight.cpp`: increase bounce count from 1 to 2 for ceiling area light; HLVM_LOG `secondary_bounce_luma` and `bounce_count` to surface `glossy_reflection_chain` sub-metric)
- `docs/BUILD_RESULT_cycle_14_round_0.md` (parent executor, after PENDING_BUILD)
- `docs/SCORES/cycle_14_round_0.md` (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycles 8 + 9 + 10 + 11 + 12 + 13 inline-fallback precedents establish this pattern.

## Why this profile

Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-13 outcome:
- Cumulative: conserver-mat +65, conserver-noise +50, conserver-pbr +45, conserver-gi +45.
- Cycle 13 was noise (just acted). Cycle 14 algorithmic rank rotation:
  - rank 1 = **conserver-mat** → DEFER (just acted cycle 10 + D5 ceiling reached).
  - rank 2 = **conserver-noise** → DEFER (just acted cycle 13 + D3 ceiling reached on uniform pixels).
  - rank 3 = **conserver-pbr** → DEFER (just acted cycle 11 + D1 ceiling reached).
  - rank 4 = **conserver-gi** → last acted cycle 9, 5 cycles ago = **longest-deferred profile**; D2 at actionable ceiling 8.0 but new sub-metric `glossy_reflection_chain` could be unlocked via behavioral patch.

Algorithmic pivot rule per HARNESS §7: "rotate to next profile" but soften if just-acted profile still has an actionable lever. Cycle 14 = **`conserver-gi`** (rank 4, +45 cumulative, longest-deferred profile, primary lever is D2 behavioral-patch deepening via `glossy_reflection_chain` sub-metric on a multi-bounce ceiling area light).

Alternative cycle 14: defer (no actionable lever without new infrastructure / behavioral patches with high regression risk). Cycle 14 holds at 68.5/100.

## Notes
- Cycle 14 PENDING_BUILD to be authored by dispatcher inline-fallback in next tick — same as cycles 8/9/10/11/12/13 established pattern. Patch is ~8-line HLVM_LOG + ~2-line behavioral on `GIPass.cpp` (GI bounce evaluation site) — surfaces `secondary_bounce_luma` and `bounce_count` for a new D2 sub-metric `glossy_reflection_chain` (multi-bounce indirect lighting for glossy / specular surfaces). The behavioral patch increases GI bounce count from 1 to 2 for the ceiling area light (low risk: ceiling area light is at y=0.99, not coplanar with ceiling per `AGENTS.md §"Area Lights vs Geometry"`; multi-bounce indirect should land cleanly without area-light self-intersection).
- If parent executor doesn't pick up cycle 14 within 4 cron days (now starting fresh from 2027-02-20), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"` (7th inline-fallback invocation after cycles 8+9+10+11+12+13).
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
- **D1 + D2 + D5 still at actionable ceilings** on a static Cornell Box frame. **D6 at 4.5** on the 2-frame static-camera path (cycle 12). **D3 = 7.0** (held since cycle 13; cycle 15+ candidate via non-uniform-pixel noise_sigma 10-pt anchor). **D4 = 5.0** (subjective on static frame).
- **Score trajectory**: cycle 0 = 45 → cycle 1 = 47 → cycle 2 = 49 → cycle 3 = 51 → cycle 4 = 53 → cycle 5 = 56 → cycle 6 = 58 → cycle 7 = 61 → cycle 8 = 62.5 → cycle 9 = 64 → cycle 10 = 64.5 → cycle 11 = 65.5 → cycle 12 = 67.5 → cycle 13 = 68.5. **11 consecutive WINs**. Cross-specialty streak: D5→D5→D2→D1→D2→D5→D2→D5→D1→D6→D3 (longest in competition history).
- If cycle 14 D2 behavioral patch lands cleanly without regression, total could cross **70.0/100** (next 0.5 increment + new record; 12th WIN). If regression hits one of the 5 existing D2 anchors, score could drop to 67.0/100 (1st LOSS after 11 consecutive WINs).
