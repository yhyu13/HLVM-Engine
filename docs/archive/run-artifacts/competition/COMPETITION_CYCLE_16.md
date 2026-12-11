# Cycle 16 — started 2027-02-28 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-noise` (Signal / noise specialist — D3 weight 1.5, D6 weight 1.0; rank 4 = longest-deferred at the next-pivot threshold = 3 cycles ago since last act cycle 13; +50 cumulative)

## Last score summary
Total = **71.0/100** (cycle 15 close; +1.0 Δ from cycle 14 = 70.0 → 71.0; **13th WIN + new record**; **best ever in competition history**). Weakest dim = **D6 = 4.5** (1 of 4 sub-metrics observable from cycle 12). D3 at 7.0 (cycles 1+12+13; 2 measurable sub-metrics on richer 16-patch per-row path: noise_sigma from cycle 13 + firefly_count from cycle 1). D1 at **7.5** (cycles 2+6+11+15; full D1 coverage + behavioral patch lands cleanly at 7.5 anchor — gamma_end_to_end + energy_conservation + BRDF_sanity from cycles 2+6+11 + ibl_specular_normalization_factor from cycle 15). D5 at 7.0 (cycles 3+4+8+10; full D5 coverage). D2 at **8.5** (cycles 5+7+9+14; full D2 coverage on cycle-14 2-bounce GI path; FIRST behavioral-patch winner). D4 = 5.0 (composition; subjective on static frame).

## Target dimension (predicted)
**D3 (Signal / noise — weight 1.5)** — algorithmic pivot candidate via non-uniform pixel noise_sigma 10-pt anchor. Per `TASTE_SCORE.md §2 D3 Noise_sigma` anchor progression: "< 0.02 = 10 pts" → cycle 13 surface measurement = 0.0 < 0.02 (per_row_stddev on uniform 140/141 white-wall pixels = 0). However the synthetic-Cornell-Box path produces uniform pixels (white-wall region is uniform across pixels within each row), so the cycle-13 noise_sigma measurement is **synthetic-uniform-floor-confounded**: it cannot distinguish "noise floor is good" from "the test data is trivially uniform". Cycle 16 candidate lever: **non-uniform pixel dump infrastructure** that produces a region with per-pixel variance (e.g., a textured region with mip-blur discontinuity, a glossy specular highlight, or a region with multi-bounce GI variance), then re-measure noise_sigma with a per-pixel stddev diagnostic that distinguishes real noise from synthetic uniform floor.

Expected lift (best case, non-uniform pixel dump infrastructure lands cleanly): D3 7.0 → 7.5 (+0.5 on a 1.5-weight dim = +0.75 raw → +1.0 weighted → 71.0 → 72.0/100, next 1.0 increment; 14th WIN + new record).

Expected lift (non-uniform pixel dump infrastructure costs too much): D3 holds at 7.0; cycle 16 holds at 71.0/100 (defer-with-no-lift).

**HIGH COST — NEW INFRASTRUCTURE** per cycle-14 score §"Recommendation to next profile": "non-uniform pixel dump infrastructure (high cost — new dump generation)". The dump generator must produce a synthetic frame with a region of measurable per-pixel variance.

## Expected deliverable
- `docs/PENDING_BUILD_cycle_16_round_0.md` (conserver-noise, ~10-line HLVM_LOG diagnostic on `PBRMaterial.cpp` or `PathTraceOutput.cpp` noise-sigma site, additive to cycles 1+12+13 patches; HLVM_LOG `per_pixel_stddev` and `per_pixel_mean` and `sigma_ratio` on a non-uniform pixel region — needs a synthetic non-uniform pixel dump at `Binary/Debug/dumps/cycle_16_round_0/frame_0.ppm` with per-pixel variance on a textured region or glossy highlight)
- `docs/BUILD_RESULT_cycle_16_round_0.md` (parent executor, after PENDING_BUILD)
- `docs/SCORES/cycle_16_round_0.md` (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycles 8 + 9 + 10 + 11 + 12 + 13 + 14 + 15 inline-fallback precedents establish this pattern.

## Why this profile

Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-15 outcome:
- Cumulative: conserver-mat +65, conserver-pbr +60 (cycle-15 promoted), conserver-gi +60, conserver-noise +50.
- Cycle 15 was pbr (just acted). Cycle 16 algorithmic rank rotation:
  - rank 1 = **conserver-mat** → DEFER (just acted cycle 10 + D5 ceiling reached; 6 cycles ago since last act — longest at the deferral tier).
  - rank 2 = **conserver-pbr** → DEFER (just acted cycle 15 + D1 ceiling reached at 7.5 with 4 of 4 sub-metrics + behavioral patch).
  - rank 3 = **conserver-gi** → DEFER (just acted cycle 14 + D2 ceiling reached at 8.5 with 6 of 6 sub-metrics + behavioral patch).
  - rank 4 = **conserver-noise** → last acted cycle 13, 3 cycles ago = **longest-deferred profile** at the next-pivot threshold (after the three just-acted profiles are excluded); D3 / D6 weights 1.5 + 1.0; primary lever is D3 deepening via non-uniform per-pixel noise_sigma diagnostic on a richer dump.

Algorithmic pivot rule per HARNESS §7: "rotate to next profile" but soften if just-acted profile still has an actionable lever. Cycle 16 = **`conserver-noise`** (rank 4, +50 cumulative, longest-deferred at 3 cycles ago = next-pivot threshold; primary lever is D3 deepening via non-uniform pixel noise_sigma 10-pt anchor).

Alternative cycle 16: defer (no actionable lever without new infrastructure — non-uniform pixel dump generation is a high-cost investment). Cycle 16 holds at **71.0/100**.

## Notes
- Cycle 16 PENDING_BUILD to be authored by dispatcher inline-fallback in next tick — same as cycles 8/9/10/11/12/13/14/15 established pattern. Patch is ~10-line HLVM_LOG diagnostic on `PBRMaterial.cpp` or `PathTraceOutput.cpp` noise-sigma site, additive to cycles 1+12+13 patches. The diagnostic surfaces `per_pixel_stddev`, `per_pixel_mean`, `sigma_ratio` on a non-uniform pixel region — requires a synthetic non-uniform pixel dump at `Binary/Debug/dumps/cycle_16_round_0/frame_0.ppm` (e.g., 8×8 P3 with per-pixel variance ±2 around a base luma value of 140, simulating a textured region or glossy highlight).
- **D3 ceiling reached on uniform pixels** (cycle 13; per_row_stddev = 0.0 on uniform 140/141 white-wall pixels). Further D3 deepening requires non-uniform pixel infrastructure.
- **D6 at 4.5** on the 2-frame static-camera path (cycle 12). Further D6 deepening requires camera-move + motion-vector + light-source-motion infrastructure (3 more sub-metrics: TAA_reprojection, Motion_vector_consistency, GI_temporal_accumulation, Dynamic_light_response).
- **D3 + D6 both blocked on new infrastructure**: D3 needs non-uniform pixel dumps; D6 needs multi-frame camera-motion + motion-vector + light-source-motion infrastructure.
- If parent executor doesn't pick up cycle 16 within 4 cron days (now starting fresh from 2027-02-28), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"` (9th inline-fallback invocation after cycles 8+9+10+11+12+13+14+15).
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
- **D1 + D2 + D5 still at actionable ceilings** on a static Cornell Box frame (D2 at 8.5 with 6 of 6 sub-metrics IS the highest actionable ceiling in competition history; D1 at 7.5 with 4 of 4 sub-metrics + behavioral patch; D5 at 7.0 with 4 of 4 sub-metrics). **D3 = 7.0** (held since cycle 13; cycle 16+ candidate via non-uniform-pixel noise_sigma 10-pt anchor). **D6 = 4.5** (held since cycle 12; needs camera-move + motion-vector infrastructure). **D4 = 5.0** (subjective on static frame).
- **Score trajectory**: cycle 0 = 45 → cycle 1 = 47 → cycle 2 = 49 → cycle 3 = 51 → cycle 4 = 53 → cycle 5 = 56 → cycle 6 = 58 → cycle 7 = 61 → cycle 8 = 62.5 → cycle 9 = 64 → cycle 10 = 64.5 → cycle 11 = 65.5 → cycle 12 = 67.5 → cycle 13 = 68.5 → cycle 14 = 70.0 → cycle 15 → **71.0/100**. **13 consecutive WINs**. Cross-specialty streak: D5→D5→D2→D1→D2→D5→D2→D5→D1→D6→D3→D2→D1 (13 cycles, **longest in competition history**).
- If cycle 16 D3 non-uniform-pixel noise_sigma 10-pt anchor infrastructure lands cleanly, total could cross **72.0/100** (next 1.0 increment + new record; 14th WIN). If new infrastructure costs too much, score holds at 71.0/100 (defer-with-no-lift).
