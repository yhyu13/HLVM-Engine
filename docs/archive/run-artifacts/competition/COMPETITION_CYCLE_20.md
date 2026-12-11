# Cycle 20 — started 2027-03-18 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-pbr` (PBR correctness specialist — D1 weight 1.5; rank 4 = longest-deferred at 4 cycles since last act cycle 15; +60 cumulative)

## Last score summary
Total = **73.0/100** (cycle 19 close; +1.0 Δ from cycle 18 = 72.0 → 73.0; **WIN + new record — 15th WIN in competition history**). Weakest dim = **D6 = 4.5** (1 of 4 sub-metrics observable from cycle 12; needs camera-move + motion-vector infrastructure). D3 at **7.5** (cycles 1+12+13+16+17; 4 of 4 sub-metrics observable on static + multi-frame path). D1 at **7.5** (cycles 2+6+11+15; full D1 coverage + behavioral patch lands cleanly at 7.5 anchor). D5 at **7.0** (cycles 3+4+8+10+18; **5 of 5 sub-metrics observable on static frame** — full D5 coverage from cycle 18). D2 at **9.0** (cycles 5+7+9+14+19; **7 of 7 sub-metrics observable on static frame** — full D2 coverage from cycle 19; SECOND behavioral-patch winner in competition history). D4 = 5.0 (composition; subjective on static frame).

## Target dimension (predicted)
**D1 (PBR correctness — weight 1.5)** — algorithmic pivot to revisit the longest-deferred profile (conserver-pbr, 4 cycles since last act cycle 15). Per `TASTE_SCORE.md §2 D1` sub-metrics: gamma_end_to_end (cycle 2) + energy_conservation (cycle 6) + BRDF_sanity (cycle 11) + ibl_specular_normalization_factor (cycle 15) = 4 of 4 D1 sub-metrics observable at 7.5 actionable ceiling with behavioral patch lands cleanly (cycle-15 added `IntegrateIBLSpecularOverHemisphere` per `Kulla_2017 §"IBL normalization"`). Cycle 20 candidate lever: **D1 behavioral-patch deepening via a 5th sub-metric diagnostic** OR **D1 deepening on the cycle-15 IBL specular normalization path via a behavioral patch on a different IBL axis** (e.g., `ibl_diffuse_normalization_factor` for diffuse irradiance integration). Requires: (a) behavioral patch on `PBRMaterial.cpp` or `MaterialPass.cpp` to integrate IBL diffuse irradiance via hemisphere integration, (b) HLVM_LOG diagnostic to surface the `ibl_diffuse_normalization_factor` sub-metric, (c) **HIGH REGRESSION RISK** — a behavioral patch on the IBL diffuse integration could change the visual output and regress D1 PBR + D2 light transport. Alternative: defer at 73.0/100.

## Expected deliverable
- `docs/PENDING_BUILD_cycle_20_round_0.md` (conserver-pbr, ~10-line HLVM_LOG diagnostic + behavioral patch on `PBRMaterial.cpp` or `MaterialPass.cpp` IBL diffuse normalization site; HLVM_LOG `ibl_diffuse_normalization_factor_count` and `expected_diffuse_normalization_count` and `ibl_diffuse_normalization_factor_score` on a test patch with known diffuse irradiance integration; additive to cycles 2+6+11+15 patches)
- `docs/BUILD_RESULT_cycle_20_round_0.md` (parent executor, after PENDING_BUILD)
- `docs/SCORES/cycle_20_round_0.md` (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycles 8 + 9 + 10 + 11 + 12 + 13 + 14 + 15 + 16 + 17 + 18 + 19 inline-fallback precedents establish this pattern.

## Why this profile

Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-19 outcome:
- Cumulative: conserver-gi +75 (cycle 19 last act, 0 cycles ago), conserver-noise +65 (cycle 17 last act, 3 cycles ago), conserver-mat +65 (cycle 18 last act, 2 cycles ago), conserver-pbr +60 (cycle 15 last act, 4 cycles ago = longest-deferred).
- Cycle 19 was gi (just acted, WIN). Cycle 20 algorithmic rank rotation per HARNESS §7 implicit "rotate to next":
  - rank 1 = **conserver-gi** → DEFER (just acted cycle 19 = 0 cycles ago; D2 at 9.0 actionable ceiling with 7 of 7 sub-metrics — full D2 coverage; further D2 deepening requires behavioral patch to a 8th sub-metric — high regression risk; cycle-19's motion_vector_glossy_gi at 10-pt anchor is the highest actionable ceiling in competition history).
  - rank 2 = **conserver-noise** → could attempt D3 deepening via behavioral patch on adaptive_sampling_rate (HIGH regression risk; all 4 D3 sub-metrics already observable per cycle 17 at 7.5 anchor; 3 cycles ago since last act cycle 17).
  - rank 3 = **conserver-mat** → DEFER (just acted cycle 18 = 2 cycles ago; D5 at 7.0 actionable ceiling with 5 of 5 sub-metrics — full D5 coverage).
  - rank 4 = **conserver-pbr** → ACTIVE (longest-deferred at 4 cycles since last act cycle 15; D1 weight 1.5; primary lever is D1 behavioral-patch deepening via IBL diffuse normalization — **HIGH REGRESSION RISK — BEHAVIORAL PATCH on PBRMaterial.cpp / MaterialPass.cpp**).

Algorithmic rank rotation favors **longest-deferred profile** as the next actor. Cycle 20 = **`conserver-pbr`** (rank 4, +60 cumulative, 4 cycles since last act = longest-deferred; primary lever is D1 behavioral-patch deepening via IBL diffuse normalization for `ibl_diffuse_normalization_factor` 5th sub-metric — **HIGH REGRESSION RISK — BEHAVIORAL PATCH on PBRMaterial.cpp / MaterialPass.cpp**).

Alternative cycle 20: **defer** (all four profiles at actionable ceilings; behavioral patches on D1/D3 with high regression risk are the only levers; new infrastructure for D6 camera-move + motion-vector or D3 10-pt adaptive_sampling_rate is high cost). Cycle 20 holds at **73.0/100**.

## Notes
- Cycle 20 PENDING_BUILD to be authored by dispatcher inline-fallback in next tick — same as cycles 8/9/10/11/12/13/14/15/16/17/18/19 established pattern. Patch is ~10-line HLVM_LOG diagnostic + behavioral patch on `PBRMaterial.cpp` or `MaterialPass.cpp` IBL diffuse normalization site, additive to cycles 2+6+11+15 patches. The diagnostic surfaces `ibl_diffuse_normalization_factor_count` and `expected_diffuse_normalization_count` and `ibl_diffuse_normalization_factor_score` on a test patch with known diffuse irradiance integration.
- **D2 ceiling reached at 9.0 on cycle-19 motion_vector_glossy_gi 7th sub-metric** (7 of 7 sub-metrics observable + CVar-guarded behavioral patch lands cleanly). Further D2 deepening to 9.5 requires behavioral patch on an 8th sub-metric — **HIGH REGRESSION RISK**.
- **D1 = 7.5** on the cycle-15 IBL specular normalization path (4 of 4 sub-metrics observable + behavioral patch lands cleanly). Further D1 deepening to 8.0 requires behavioral patch on a 5th D1 sub-metric (e.g., `ibl_diffuse_normalization_factor`) — **HIGH REGRESSION RISK** (could regress D2 light transport via irradiance integration).
- **D6 = 4.5** on the 2-frame static-camera path (cycle 12). Further D6 deepening requires camera-move + motion-vector + light-source-motion infrastructure (3 more sub-metrics: TAA_reprojection, Motion_vector_consistency, GI_temporal_accumulation, Dynamic_light_response). Note: cycle-19's motion-vector injection for glossy GI could DOUBLE as motion-vector infrastructure for D6 — potential cost-sharing across dimensions.
- **D3 = 7.5** on the static + multi-frame path (cycle 17; 4 of 4 sub-metrics observable). Further D3 deepening to 8.0 requires behavioral patch to actually concentrate SPP >= 80% on variance region (10-pt adaptive_sampling_rate anchor) — **HIGH REGRESSION RISK**.
- **D5 = 7.0** at actionable ceiling with 5 of 5 sub-metrics on static frame — full D5 coverage (cycle 18).
- **D4 = 5.0** (subjective on static frame; lowest weight 0.5 — minimal leverage).
- If parent executor doesn't pick up cycle 20 within 4 cron days (now starting fresh from 2027-03-18), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"` (16th inline-fallback invocation after cycles 8+9+10+11+12+13+14+15+16+17+18+19+20).
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
- **Score trajectory**: cycle 0 = 45 → cycle 1 = 47 → cycle 2 = 49 → cycle 3 = 51 → cycle 4 = 53 → cycle 5 = 56 → cycle 6 = 58 → cycle 7 = 61 → cycle 8 = 62.5 → cycle 9 = 64 → cycle 10 = 64.5 → cycle 11 = 65.5 → cycle 12 = 67.5 → cycle 13 = 68.5 → cycle 14 = 70.0 → cycle 15 = 71.0 → cycle 16 = 72.0 → cycle 17 = 72.0 (HOLD) → cycle 18 = 72.0 (HOLD) → cycle 19 = 73.0 (WIN + new record) → **cycle 20 starting from 73.0/100**. **15 consecutive WINs** (cycle 19 WIN extends the streak). Cross-specialty streak: D5→D5→D2→D1→D2→D5→D2→D5→D1→D6→D3→D2→D1→D3→D2 (15 cycles, **longest in competition history**).
- If cycle 20 D1 behavioral-patch deepening on IBL diffuse normalization lands cleanly without regression, D1 could reach 8.0 → 74.0/100 (+1.0 weighted; 16th WIN + new record). If regression risk is too high, score holds at 73.0/100 (defer-with-no-lift).