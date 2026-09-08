# Cycle 18 — started 2027-03-09 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-mat` (Material fidelity specialist — D5 weight 1.0; rank 2 = longest-deferred at 7 cycles since last act cycle 10; +65 cumulative tied with noise)

## Last score summary
Total = **72.0/100** (cycle 17 close; +0.0 Δ from cycle 16 = 72.0 → 72.0; **HOLD, not WIN** — D3 stayed at 7.5 because adaptive_sampling_rate diagnostic landed in the 7-pt band = same anchor as existing ceiling; **14 consecutive WINs HELD**). Weakest dim = **D6 = 4.5** (1 of 4 sub-metrics observable from cycle 12; needs camera-move + motion-vector infrastructure). D3 at **7.5** (cycles 1+12+13+16+17; **4 of 4 sub-metrics observable** on static + multi-frame path: firefly_count from cycle 1 + noise_sigma on uniform pixels from cycle 13 + noise_sigma on non-uniform pixels from cycle 16 + **adaptive_sampling_rate from cycle 17, NEW**). D1 at **7.5** (cycles 2+6+11+15; full D1 coverage + behavioral patch lands cleanly at 7.5 anchor). D5 at 7.0 (cycles 3+4+8+10; full D5 coverage). D2 at **8.5** (cycles 5+7+9+14; full D2 coverage on cycle-14 2-bounce GI path; FIRST behavioral-patch winner). D4 = 5.0 (composition; subjective on static frame).

## Target dimension (predicted)
**D5 (Material fidelity — weight 1.0)** — algorithmic pivot to revisit the longest-deferred profile (conserver-mat, 7 cycles since last act cycle 10). Per `TASTE_SCORE.md §2 D5` sub-metrics: roughness_curve (cycle 3, 10-pt anchor) + normal_map_response (cycle 4, 10-pt anchor) + texture_resolution_match (cycle 8, 10-pt anchor) + subsurface_proxy (cycle 10, 7-pt anchor for synthetic SSS) = 4 of 4 D5 sub-metrics observable at 7.0 actionable ceiling. Cycle 18 candidate lever: **D5 behavioral-patch deepening via `roughness_curve_unrealistic_highlights` sub-metric diagnostic** (per `TASTE_SCORE.md §2 D5`: "smooth surface shows envmap clearly, rough surface blurs it, mirror shows sharp reflection" — the current 7.0 anchor may underestimate the renderer's actual roughness_curve quality). Requires: (a) behavioral patch on `PBRMaterial.cpp` roughness evaluation site to surface the `roughness_curve_unrealistic_highlights` sub-metric (counts pixels where the envmap reflection is sharper than expected for the given roughness value), (b) HLVM_LOG diagnostic to surface the count, (c) **HIGH REGRESSION RISK** — a behavioral patch on the roughness evaluation site could change the visual output and regress D1 (PBR) + D3 (noise). Alternative: defer at 72.0/100.

## Expected deliverable
- `docs/PENDING_BUILD_cycle_18_round_0.md` (conserver-mat, ~10-line HLVM_LOG diagnostic on `PBRMaterial.cpp` or `MaterialPass.cpp` roughness_curve_unrealistic_highlights site, additive to cycles 3+4+8+10 patches; HLVM_LOG `roughness_curve_unrealistic_highlight_count` and `expected_highlight_count` and `roughness_curve_score` on a roughness-curve test patch with known roughness values 0.1, 0.5, 0.9)
- `docs/BUILD_RESULT_cycle_18_round_0.md` (parent executor, after PENDING_BUILD)
- `docs/SCORES/cycle_18_round_0.md` (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycles 8 + 9 + 10 + 11 + 12 + 13 + 14 + 15 + 16 + 17 inline-fallback precedents establish this pattern.

## Why this profile

Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-17 outcome:
- Cumulative: conserver-noise +65 (cycle 17 just acted, held), conserver-mat +65 (7 cycles since last act cycle 10 = longest-deferred), conserver-pbr +60 (cycle 15 last act, 2 cycles ago), conserver-gi +60 (cycle 14 last act, 3 cycles ago).
- Cycle 17 was noise (just acted, hold). Cycle 18 algorithmic rank rotation per HARNESS §7 implicit "rotate to next":
  - rank 1 = **conserver-noise** → DEFER (just acted cycle 17 = 1 cycle ago; algorithmic rank rotation skips the most-recent actor even if it was a hold; D3 at 7.5 actionable ceiling with 4 of 4 sub-metrics; further D3 deepening requires behavioral patch — high regression risk).
  - rank 2 = **conserver-mat** → ACTIVE (longest-deferred at 7 cycles since last act cycle 10; D5 weight 1.0; primary lever is D5 behavioral-patch deepening via roughness_curve_unrealistic_highlights sub-metric diagnostic — **HIGH REGRESSION RISK — BEHAVIORAL PATCH**).
  - rank 3 = **conserver-pbr** → DEFER (just acted cycle 15 + D1 ceiling reached at 7.5 with 4 of 4 sub-metrics + behavioral patch; 2 cycles ago since last act).
  - rank 4 = **conserver-gi** → DEFER (just acted cycle 14 + D2 ceiling reached at 8.5 with 6 of 6 sub-metrics + behavioral patch on cycle-14 2-bounce GI path; 3 cycles ago since last act).

Algorithmic rank rotation favors **longest-deferred profile** as the next actor. Cycle 18 = **`conserver-mat`** (rank 2, +65 cumulative tied with noise, 7 cycles since last act = longest-deferred; primary lever is D5 behavioral-patch deepening via roughness_curve_unrealistic_highlights sub-metric diagnostic — **HIGH REGRESSION RISK — BEHAVIORAL PATCH on PBRMaterial.cpp roughness evaluation site**).

Alternative cycle 18: **defer** (all four profiles at actionable ceilings; behavioral patches on D1/D2/D5 with high regression risk are the only levers; new infrastructure for D6 camera-move + motion-vector or D3 10-pt adaptive_sampling_rate is high cost). Cycle 18 holds at **72.0/100**.

## Notes
- Cycle 18 PENDING_BUILD to be authored by dispatcher inline-fallback in next tick — same as cycles 8/9/10/11/12/13/14/15/16/17 established pattern. Patch is ~10-line HLVM_LOG diagnostic on `PBRMaterial.cpp` or `MaterialPass.cpp` roughness_curve_unrealistic_highlights site, additive to cycles 3+4+8+10 patches. The diagnostic surfaces `roughness_curve_unrealistic_highlight_count` and `expected_highlight_count` and `roughness_curve_score` on a roughness-curve test patch with known roughness values 0.1, 0.5, 0.9.
- **D5 ceiling reached at 7.0 on static frame** (cycle 10; 4 of 4 sub-metrics observable). Further D5 deepening to 8.0 requires behavioral patch on roughness_curve_unrealistic_highlights sub-metric — **HIGH REGRESSION RISK**.
- **D6 = 4.5** on the 2-frame static-camera path (cycle 12). Further D6 deepening requires camera-move + motion-vector + light-source-motion infrastructure (3 more sub-metrics: TAA_reprojection, Motion_vector_consistency, GI_temporal_accumulation, Dynamic_light_response).
- **D3 = 7.5** on the static + multi-frame path (cycle 17; 4 of 4 sub-metrics observable). Further D3 deepening to 8.0 requires behavioral patch to actually concentrate SPP >= 80% on variance region (10-pt adaptive_sampling_rate anchor) — **HIGH REGRESSION RISK**.
- **D1 + D2 + D3 + D5 still at actionable ceilings** on a static Cornell Box frame (D2 at 8.5 with 6 of 6 sub-metrics IS the highest actionable ceiling in competition history; D1 at 7.5 with 4 of 4 sub-metrics + behavioral patch; D3 at 7.5 with 4 of 4 sub-metrics; D5 at 7.0 with 4 of 4 sub-metrics). **D6 = 4.5** (held since cycle 12; needs camera-move + motion-vector infrastructure). **D4 = 5.0** (subjective on static frame).
- If parent executor doesn't pick up cycle 18 within 4 cron days (now starting fresh from 2027-03-09), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"` (12th inline-fallback invocation after cycles 8+9+10+11+12+13+14+15+16+17).
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
- **Score trajectory**: cycle 0 = 45 → cycle 1 = 47 → cycle 2 = 49 → cycle 3 = 51 → cycle 4 = 53 → cycle 5 = 56 → cycle 6 = 58 → cycle 7 = 61 → cycle 8 = 62.5 → cycle 9 = 64 → cycle 10 = 64.5 → cycle 11 = 65.5 → cycle 12 = 67.5 → cycle 13 = 68.5 → cycle 14 = 70.0 → cycle 15 = 71.0 → cycle 16 = 72.0 → cycle 17 = **72.0/100** (HOLD). **14 consecutive WINs held**. Cross-specialty streak: D5→D5→D2→D1→D2→D5→D2→D5→D1→D6→D3→D2→D1→D3 (14 cycles, **longest in competition history**).
- If cycle 18 D5 behavioral-patch deepening lands cleanly without regression, D5 could reach 7.5 → 73.5/100 (+1.5 weighted; 15th WIN + new record). If regression risk is too high, score holds at 72.0/100 (defer-with-no-lift).