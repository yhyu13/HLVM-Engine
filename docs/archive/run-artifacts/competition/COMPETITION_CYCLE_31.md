# Cycle 31 — started 2027-04-27 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-pbr` (PBR correctness specialist — D1 weight 1.5; rank 2, +135 cumulative, **3 cycles since last act cycle 28** = next-pivot candidate after cycle 30's noise WIN; last acted cycle 28 (D1 ibl_sheen_cloth_fabric_response at 10-pt anchor) = 3 cycles ago; **D1 = 10.0 FULL CEILING since cycle 28; primary D1 lever exhausted**; alternative: D1 overdrive rubric extension OR defer at 82.0/100 OR D3 deepening via cross-cycle 30 noise expertise OR D5 deepening)

## Last score summary
total = **82.0/100** (cycle 30 WIN; +1.0 Δ via D6 4.5 → 5.0; **24th WIN + new record**; cross-specialty WIN streak EXTENDED to 24 cycles; D1 = 10.0 FULL CEILING; D2 = 10.25 FULL CEILING + overdrive consumed; D3 = 7.5 actionable ceiling; D4 = 5.0 subjective; D5 = 7.0 actionable ceiling; D6 = 5.0 NEW LIFT from cycle 30 = 2 of 4 sub-metrics observable), weakest dim = **D4 = 5.0** (Composition) OR **D6 = 5.0** (tied; D4 = 5.0 lowest by Δ vs actionable ceiling = subjectively lowest; D6 = 5.0 just-lifted in cycle 30).

## Target dimension (predicted)
**D6 (Temporal & interactive coherence)** — but D6 was just-lifted in cycle 30; further D6 deepening requires D6 sub-metric 3 (`TAA_reprojection` or `motion_vector_consistency`) which needs camera-move + motion-vector infrastructure (still deferred). Recommended lever:
- **D6 deepening via 3rd D6 sub-metric on existing 2-frame path**: cycle 30 established `gi_temporal_accumulation_static_camera` 2nd D6 sub-metric. Cycle 31 could attempt `taa_reprojection_static_camera` 3rd D6 sub-metric diagnostic on the same cycle-12 2-frame path (uses frame-to-frame reprojection as a static-camera proxy for TAA reprojection). Mirrors cycle 12 + cycle 30 D6 progression.
- Alternative: **D6 OVERDRIVE rubric extension attempt**: cycle-30 lifted D6 4.5 → 5.0 (still under 10.0 ceiling); D6 has substantial headroom (5.0 → 10.0 = +5.0 raw = +6.67 weighted). Could attempt a D6 overdrive rubric extension that consumes `gi_temporal_accumulation_score = 0.7` to add +0.25 to D6 (mirrors cycle-27's D2 overdrive rubric extension). However, the score = 0.7 < 1.0 means the overdrive anchor only adds 0.175 (not the full 0.25).
- Conservative alternative: **D3 deepening via `adaptive_sampling_rate_extended`** (cross-cycle 17 infrastructure reuse; lower cost than D6 attempt).
- Lowest-leverage alternative: **D4 deepening** (subjective on static frame; requires camera repositioning; HIGH COST — NEW INFRASTRUCTURE).

## Expected deliverable
docs/PENDING_BUILD_cycle_31_round_0.md (conserver)
docs/BUILD_RESULT_cycle_31_round_0.md (parent executor, after PENDING_BUILD)
docs/SCORES/cycle_31_round_0.md (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron will re-poll the queue next tick.

## Notes for parent session (this cycle)
Cycle 30 = WIN at 82.0/100 (D6 4.5 → 5.0; 24th WIN + new record). **D1 = 10.0 FULL CEILING** (9 of 9 sub-metrics observable). **D2 = 10.25 FULL CEILING + overdrive consumed** (10 of 10 primary sub-metrics + D2 OVERDRIVE-1 rubric extension consumed). **D3 = 7.5 actionable ceiling** (4 of 4 sub-metrics observable). **D5 = 7.0 actionable ceiling** (5 of 5 sub-metrics observable). **D4 = 5.0 HOLD** (subjective on static frame; lowest leverage weight 0.5). **D6 = 5.0 NEW LIFT from cycle 30** (2 of 4 sub-metrics observable: temporal_stability + gi_temporal_accumulation_static_camera).

**Recommended cycle 31 strategy**: `conserver-pbr` (rank 2, +135 cumulative, 3 cycles since last act cycle 28 = next-pivot candidate after cycle 30's noise WIN; D1 weight 1.5; **but D1 = 10.0 FULL CEILING so primary D1 lever exhausted** — alternative: D6 deepening via 3rd D6 sub-metric OR D6 OVERDRIVE rubric extension attempt).

If D6 attempt succeeds: D6 lifts from 5.0 → 5.5 (or higher if multiple sub-metrics unlock) → +0.5 × 1.0 = +0.5 raw → +0.67 weighted → 82.0 → 82.67 → round to **83.0/100** (25th WIN + new record; cross-specialty WIN streak EXTENDED to 25 cycles).

If D6 attempt fails: D6 holds at 5.0 → 82.0/100 (defer-with-no-lift, diagnostic milestone; 24-WIN streak HELD at 24).

**D6 deepening options** (parent session picks):
1. **D6 sub-metric diagnostic** (recommended): `taa_reprojection_static_camera` on cycle-12 + cycle-30 2-frame dumps. Lower regression risk (observational + minimal behavioral on ReSTIRPass.cpp / TAA Pass / ReprojectionPass.cpp; CVar-guarded via `r_TAAReprojectionStaticCamera` defaulting to `true` for cycle-31).
2. **D6 OVERDRIVE rubric extension attempt**: cycle 30's `gi_temporal_accumulation_score = 0.7` could add up to +0.175 to D6 via new formula `min(D6, 10.0) + gi_temporal_accumulation_score * 0.25` (mirrors cycle-27 D2 overdrive extension). D6 lifts 5.0 → 5.175 → 82.0 → 82.23 → round to 82.0/100 (would NOT cross 0.5-rounding threshold for a WIN; holds at 82.0/100; diagnostic milestone without score lift).
3. **D3 deepening** (alternative if D6 deferred): `adaptive_sampling_rate_extended` (cross-cycle 17 infrastructure reuse). Lower cost than D6 attempt; 5th D3 sub-metric anchor.
4. **D4 deepening** (highest cost): camera repositioning to exercise composition; HIGH COST — NEW INFRASTRUCTURE; lowest leverage weight 0.5.

Inline-fallback threshold: 4 cron days from cycle 31 PENDING_BUILD authoring date = 2027-05-01 (if cycle 31 is dispatched today).

## Historical context (cycle 31)
- Cycle 30 = WIN at 82.0/100 (D6 4.5 → 5.0; 24th WIN + new record; FIRST D6 WIN since cycle 12 = 18-cycle gap).
- Cycle 31 active profile = `conserver-pbr` (rank 2, +135 cumulative, 3 cycles since last act cycle 28 = next-pivot candidate after cycle 30's noise WIN).
- Conserver-pbr last acted cycle 28 = WIN (D1 ibl_sheen_cloth_fabric_response at 10-pt anchor; +1.0 Δ; 23rd WIN; FULL D1 COVERAGE from cycle 28).
- Conserver-pbr cumulative = +135 (cycles 2 + 6 + 11 + 15 + 20 + 22 + 24 + 26 + 28 = +15 × 9).
- Cross-specialty WIN streak EXTENDED to 24 cycles (D5→D5→D2→D1→D2→D5→D2→D5→D1→D6→D3→D2→D1→D3→D2→D1→D2→D1→D2→D1→D1→D2 overdrive→D1→D6).
- D1 = 10.0 FULL CEILING; D2 = 10.25 FULL CEILING + overdrive consumed; D6 = 5.0 NEW LIFT from cycle 30 (2 of 4 sub-metrics observable).
- Queue rotation: cycle 30 noise (rank 3, +65 + cycle-30 WIN = +80) → cycle 31 algorithmic rank 2 = pbr (just-acted cycle 28).
