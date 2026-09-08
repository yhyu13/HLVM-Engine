# Cycle 15 — started 2027-02-24 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-pbr` (PBR correctness specialist — D1 weight 1.5; rank 4 = longest-deferred at the next-pivot threshold = 4 cycles ago since last act cycle 11)

## Last score summary
Total = **70.0/100** (cycle 14 close; +1.5 Δ from cycle 13 = 68.5 → 70.0; **12th WIN + new record**; **best ever in competition history**). Weakest dim = **D6 = 4.5** (1 of 4 sub-metrics observable from cycle 12). D3 at 7.0 (cycle 13; 2 measurable sub-metrics on richer 16-patch per-row path: noise_sigma from cycle 13 + firefly_count from cycle 1). D1 at 7.0 (cycle 2+6+11; full D1 coverage; actionable ceiling on static frame). D5 at 7.0 (cycles 3+4+8+10; full D5 coverage; actionable ceiling on static frame). D2 at **8.5** (cycles 5+7+9+14; **6 of 6 D2 sub-metrics observable on cycle-14 2-bounce GI path — full D2 coverage; actionable ceiling reached with FIRST behavioral-patch winner**). D4 = 5.0 (composition; subjective on static frame).

## Target dimension (predicted)
**D1 (PBR correctness — weight 1.5)** — behavioral-patch deepening via a new D1 sub-metric diagnostic. Per `TASTE_SCORE.md §2 D1` the 3 sub-metrics already observable (cycles 2+6+11): gamma_end_to_end + energy_conservation + BRDF_sanity. Cycle 15 proposes a new behavioral patch to unlock an additional D1 sub-metric. Per `TASTE_SCORE.md §2 D1` anchor progression: "Score 7.0: 3 sub-metrics observable (full coverage)" → cycle 2+6+11 baseline; "Score 7.5: 3 sub-metrics + behavioral patch lands cleanly" → cycle 15 candidate.

Expected lift (best case, behavioral patch lands cleanly without breaking the 3 existing D1 sub-metric anchors): D1 7.0 → 7.5 (+0.5) on a 1.5-weight dim = +0.75 raw → +1.0 weighted → 70.0 → 71.0/100 (next 1.0 increment; 13th WIN + new record).

Expected lift (regression: behavioral patch breaks one or more D1 anchors): D1 7.0 → 6.5 (-0.5) on a 1.5-weight dim = -0.75 raw → -1.0 weighted → 70.0 → 69.0/100, rounded to **69.0/100** (regression + 1st LOSS after 12 consecutive WINs).

**HIGH REGRESSION RISK** per cycle-14 score §"Recommendation to next profile": "behavioral patches on PBR can break the cycle-2+6+11 D1 anchors (gamma_end_to_end + energy_conservation + BRDF_sanity). Parent executor must run the full rubric anchor battery to confirm no regression."

## Expected deliverable
- `docs/PENDING_BUILD_cycle_15_round_0.md` (conserver-pbr, ~8-line HLVM_LOG diagnostic + ~2-line behavioral patch on `PBRMaterial.cpp` or `IBLProcessor.cpp` to surface a new D1 sub-metric beyond the cycle-2+6+11 baseline; HLVM_LOG patch on gamma + energy-conservation + BRDF sites to confirm no regression on existing anchors)
- `docs/BUILD_RESULT_cycle_15_round_0.md` (parent executor, after PENDING_BUILD)
- `docs/SCORES/cycle_15_round_0.md` (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycles 8 + 9 + 10 + 11 + 12 + 13 + 14 inline-fallback precedents establish this pattern.

## Why this profile

Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-14 outcome:
- Cumulative: conserver-mat +65, conserver-gi +60 (cycle-14 promoted), conserver-noise +50, conserver-pbr +45.
- Cycle 14 was gi (just acted). Cycle 15 algorithmic rank rotation:
  - rank 1 = **conserver-mat** → DEFER (just acted cycle 10 + D5 ceiling reached).
  - rank 2 = **conserver-gi** → DEFER (just acted cycle 14 + D2 ceiling reached at 8.5 with 6 of 6 sub-metrics).
  - rank 3 = **conserver-noise** → DEFER (just acted cycle 13 + D3 ceiling reached on uniform pixels + D6 ceiling on static-camera 2-frame; last acted 2 cycles ago).
  - rank 4 = **conserver-pbr** → last acted cycle 11, 4 cycles ago = **longest-deferred profile** at the next-pivot threshold; D1 at actionable ceiling 7.0 but a behavioral patch could unlock additional D1 sub-metrics.

Algorithmic pivot rule per HARNESS §7: "rotate to next profile" but soften if just-acted profile still has an actionable lever. Cycle 15 = **`conserver-pbr`** (rank 4, +45 cumulative, longest-deferred at 4 cycles ago = next-pivot threshold; primary lever is D1 deepening via behavioral patch on `PBRMaterial.cpp` or `IBLProcessor.cpp`).

Alternative cycle 15: defer (no actionable lever without behavioral patches with high regression risk on D1 — all 3 sub-metrics already observable per cycle 11). Cycle 15 holds at **70.0/100**.

## Notes
- Cycle 15 PENDING_BUILD to be authored by dispatcher inline-fallback in next tick — same as cycles 8/9/10/11/12/13/14 established pattern. Patch is ~8-line HLVM_LOG + ~2-line behavioral on `PBRMaterial.cpp` or `IBLProcessor.cpp` to surface a new D1 sub-metric beyond the cycle-2+6+11 baseline. The behavioral patch could modify the IBL specular evaluation to add a 4th sub-metric `ibl_normalization_factor` (verifies that the IBL specular integral equals 1 over the hemisphere per `Kulla_2017 §"IBL normalization"`), surfaces `ibl_specular_normalization_factor` and `ibl_normalization_tolerance` for the new D1 sub-metric diagnostic.
- If parent executor doesn't pick up cycle 15 within 4 cron days (now starting fresh from 2027-02-24), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"` (8th inline-fallback invocation after cycles 8+9+10+11+12+13+14).
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
- **D1 + D2 + D5 still at actionable ceilings** on a static Cornell Box frame. **D6 at 4.5** on the 2-frame static-camera path (cycle 12). **D3 = 7.0** (held since cycle 13; cycle 15+ candidate via non-uniform-pixel noise_sigma 10-pt anchor). **D4 = 5.0** (subjective on static frame).
- **Score trajectory**: cycle 0 = 45 → cycle 1 = 47 → cycle 2 = 49 → cycle 3 = 51 → cycle 4 = 53 → cycle 5 = 56 → cycle 6 = 58 → cycle 7 = 61 → cycle 8 = 62.5 → cycle 9 = 64 → cycle 10 = 64.5 → cycle 11 = 65.5 → cycle 12 = 67.5 → cycle 13 = 68.5 → cycle 14 = **70.0/100**. **12 consecutive WINs**. Cross-specialty streak: D5→D5→D2→D1→D2→D5→D2→D5→D1→D6→D3→D2 (12 cycles, **longest in competition history**).
- If cycle 15 D1 behavioral patch lands cleanly without regression, total could cross **71.0/100** (next 1.0 increment + new record; 13th WIN). If regression hits one of the 3 existing D1 anchors, score could drop to 69.0/100 (1st LOSS after 12 consecutive WINs).
