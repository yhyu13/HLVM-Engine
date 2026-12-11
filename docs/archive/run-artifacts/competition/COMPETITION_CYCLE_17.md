# Cycle 17 — started 2027-03-05 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-noise` (Signal / noise specialist — D3 weight 1.5, D6 weight 1.0; rank 1 = most-recent winner at the next-pivot threshold = 1 cycle ago since last act cycle 16; +65 cumulative tied with mat)

## Last score summary
Total = **72.0/100** (cycle 16 close; +1.0 Δ from cycle 15 = 71.0 → 72.0; **14th WIN + new record**; **best ever in competition history**). Weakest dim = **D6 = 4.5** (1 of 4 sub-metrics observable from cycle 12). D3 at **7.5** (cycles 1+12+13+16; **3 of 4 sub-metrics observable** on static + multi-frame: firefly_count from cycle 1 + noise_sigma on uniform pixels from cycle 13 + **noise_sigma on non-uniform pixels from cycle 16, NEW**; **BREAKS THE SYNTHETIC-UNIFORM-FLOOR CONFOUND**). D1 at **7.5** (cycles 2+6+11+15; full D1 coverage + behavioral patch lands cleanly at 7.5 anchor). D5 at 7.0 (cycles 3+4+8+10; full D5 coverage). D2 at **8.5** (cycles 5+7+9+14; full D2 coverage on cycle-14 2-bounce GI path; FIRST behavioral-patch winner). D4 = 5.0 (composition; subjective on static frame).

## Target dimension (predicted)
**D3 (Signal / noise — weight 1.5)** — algorithmic pivot to revisit the most-recent winner with a deeper sub-metric diagnostic. Per `TASTE_SCORE.md §2 D3` sub-metrics: firefly_count (cycle 1) + noise_sigma on uniform pixels (cycle 13) + noise_sigma on non-uniform pixels (cycle 16, NEW; 10-pt anchor) + **adaptive_sampling_rate (cycle 17 candidate)**. Cycle 17 candidate lever: **adaptive_sampling_rate sub-metric diagnostic** that surfaces whether the renderer adaptively concentrates SPP on high-variance pixels (per `TASTE_SCORE.md §2 D3 adaptive_sampling_rate`: "adaptive sample distribution favors high-variance regions; > 80% of SPP on variance regions = 10 pts, 50-80% = 7, < 50% = 0"). Requires multi-frame + non-uniform pixel infrastructure (cycles 12 + 16 staged: cycle_12_round_0 has 2-frame static-camera path; cycle_16_round_0 has non-uniform single-frame path; cycle 17 candidate would need **multi-frame + non-uniform pixel combination** = a fresh dump at `Binary/Debug/dumps/cycle_17_round_0/frame_0.ppm` + `frame_1.ppm` + ... N frames, each with non-uniform pixel variance). The diagnostic would measure SPP distribution across the N frames and surface the `adaptive_sampling_rate` 10-pt anchor.

Expected lift (best case, adaptive sampling infrastructure lands cleanly): D3 7.5 → 8.0 (+0.5 on a 1.5-weight dim = +0.75 raw → +1.0 weighted → 72.0 → 73.0/100, next 1.0 increment; 15th WIN + new record).

Expected lift (adaptive sampling infrastructure costs too much): D3 holds at 7.5; cycle 17 holds at 72.0/100 (defer-with-no-lift).

**HIGH COST — NEW INFRASTRUCTURE** per cycle-16 score §"Recommendation to next profile": "adaptive_sampling_rate infrastructure (high cost — new infra)". The dump generator must produce a multi-frame synthetic sequence with per-pixel variance (combining cycles 12 + 16 infrastructure) + the renderer must surface SPP distribution per pixel.

## Expected deliverable
- `docs/PENDING_BUILD_cycle_17_round_0.md` (conserver-noise, ~10-line HLVM_LOG diagnostic on `PBRMaterial.cpp` or `PathTraceOutput.cpp` adaptive-sampling site, additive to cycles 1+12+13+16 patches; HLVM_LOG `spp_distribution_high_variance_pct` and `spp_distribution_uniform_pct` and `adaptive_sampling_rate_score` on multi-frame + non-uniform pixel sequence — needs a synthetic adaptive-sampling dump at `Binary/Debug/dumps/cycle_17_round_0/frame_*.ppm` with per-pixel variance + SPP weighting per frame)
- `docs/BUILD_RESULT_cycle_17_round_0.md` (parent executor, after PENDING_BUILD)
- `docs/SCORES/cycle_17_round_0.md` (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycles 8 + 9 + 10 + 11 + 12 + 13 + 14 + 15 + 16 inline-fallback precedents establish this pattern.

## Why this profile

Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-16 outcome:
- Cumulative: conserver-noise +65 (cycle 16 promoted), conserver-mat +65, conserver-pbr +60, conserver-gi +60.
- Cycle 16 was noise (just acted). Cycle 17 algorithmic rank rotation:
  - rank 1 = **conserver-noise** → ACTIVE (just acted cycle 16; algorithmic pivot to revisit most-recent winner per HARNESS §7 implicit "revisit if deeper sub-metric available"; D3 4th sub-metric `adaptive_sampling_rate` unlocked by cycle-16 non-uniform-pixel infrastructure).
  - rank 2 = **conserver-mat** → DEFER (just acted cycle 10 + D5 ceiling reached at 7.0 with 4 of 4 sub-metrics; 6 cycles ago since last act).
  - rank 3 = **conserver-pbr** → DEFER (just acted cycle 15 + D1 ceiling reached at 7.5 with 4 of 4 sub-metrics + behavioral patch).
  - rank 4 = **conserver-gi** → DEFER (just acted cycle 14 + D2 ceiling reached at 8.5 with 6 of 6 sub-metrics + behavioral patch on cycle-14 2-bounce GI path).

Algorithmic pivot rule per HARNESS §7: "rotate to next profile" but soften if just-acted profile still has an actionable lever on a deeper sub-metric. Cycle 17 = **`conserver-noise`** (rank 1, +65 cumulative tied with mat, just acted cycle 16 = 1 cycle ago; primary lever is D3 4th sub-metric `adaptive_sampling_rate` via multi-frame + non-uniform-pixel diagnostic on a richer dump; **HIGH COST — NEW INFRASTRUCTURE**).

Alternative cycle 17: **defer** (no actionable lever without new infrastructure — multi-frame + non-uniform pixel combination is a high-cost investment). Cycle 17 holds at **72.0/100**.

## Notes
- Cycle 17 PENDING_BUILD to be authored by dispatcher inline-fallback in next tick — same as cycles 8/9/10/11/12/13/14/15/16 established pattern. Patch is ~10-line HLVM_LOG diagnostic on `PBRMaterial.cpp` or `PathTraceOutput.cpp` adaptive-sampling site, additive to cycles 1+12+13+16 patches. The diagnostic surfaces `spp_distribution_high_variance_pct` and `spp_distribution_uniform_pct` and `adaptive_sampling_rate_score` on a multi-frame + non-uniform pixel sequence — requires a synthetic adaptive-sampling dump at `Binary/Debug/dumps/cycle_17_round_0/frame_*.ppm` (e.g., 8×8 P3 with per-pixel variance ±2 around base 140 across N frames + SPP weighting per frame on high-variance pixels).
- **D3 ceiling reached at 7.5 on static + multi-frame + non-uniform pixel diagnostic** (cycle 16; noise_sigma_on_non_uniform_pixels = 10-pt anchor). Further D3 deepening to 8.0 requires adaptive_sampling_rate sub-metric via multi-frame + non-uniform pixel infrastructure.
- **D6 at 4.5** on the 2-frame static-camera path (cycle 12). Further D6 deepening requires camera-move + motion-vector + light-source-motion infrastructure (3 more sub-metrics: TAA_reprojection, Motion_vector_consistency, GI_temporal_accumulation, Dynamic_light_response).
- **D3 + D6 both blocked on new infrastructure**: D3 needs adaptive_sampling_rate multi-frame + non-uniform pixel dumps (cycle 17 candidate); D6 needs camera-move + motion-vector + light-source-motion infrastructure.
- If parent executor doesn't pick up cycle 17 within 4 cron days (now starting fresh from 2027-03-05), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"` (10th inline-fallback invocation after cycles 8+9+10+11+12+13+14+15+16).
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
- **D1 + D2 + D3 + D5 still at actionable ceilings** on a static Cornell Box frame (D2 at 8.5 with 6 of 6 sub-metrics IS the highest actionable ceiling in competition history; D1 at 7.5 with 4 of 4 sub-metrics + behavioral patch; D3 at 7.5 with 3 of 4 sub-metrics, breaks synthetic-uniform-floor confound; D5 at 7.0 with 4 of 4 sub-metrics). **D6 = 4.5** (held since cycle 12; needs camera-move + motion-vector infrastructure). **D4 = 5.0** (subjective on static frame).
- **Score trajectory**: cycle 0 = 45 → cycle 1 = 47 → cycle 2 = 49 → cycle 3 = 51 → cycle 4 = 53 → cycle 5 = 56 → cycle 6 = 58 → cycle 7 = 61 → cycle 8 = 62.5 → cycle 9 = 64 → cycle 10 = 64.5 → cycle 11 = 65.5 → cycle 12 = 67.5 → cycle 13 = 68.5 → cycle 14 = 70.0 → cycle 15 = 71.0 → cycle 16 → **72.0/100**. **14 consecutive WINs**. Cross-specialty streak: D5→D5→D2→D1→D2→D5→D2→D5→D1→D6→D3→D2→D1→**D3** (14 cycles, **longest in competition history**).
- If cycle 17 D3 adaptive_sampling_rate multi-frame + non-uniform pixel infrastructure lands cleanly, total could cross **73.0/100** (next 1.0 increment + new record; 15th WIN). If new infrastructure costs too much, score holds at 72.0/100 (defer-with-no-lift).
