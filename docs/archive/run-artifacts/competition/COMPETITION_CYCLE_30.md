# Cycle 30 — started 2027-04-22 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-noise` (Signal / noise specialist — D3 weight 1.5 / D6 weight 1.0; rank 3, +65 cumulative, **10 cycles since last act cycle 17** = longest-deferred at this rank; last acted cycle 17 (D3 noise_sigma non-uniform anchor) = 10 cycles ago; **closest specialty to D6 (Temporal & interactive coherence) which is the lowest dim at 4.5**; D3 actionable ceiling from cycles 1+12+13+16+17; D6 deferred since cycle 0)

## Last score summary
total = **81.0/100** (cycle 29 HOLD; +0.0 Δ via deferral; **DEFERRAL — first in competition history**; cross-specialty WIN streak HELD at 23 cycles; D1 = 10.0 FULL CEILING; D2 = 10.25 FULL CEILING + overdrive consumed; D3 = 7.5 actionable ceiling; D4 = 5.0 subjective; D5 = 7.0 actionable ceiling; D6 = 4.5 LOWEST), weakest dim = **D6 = 4.5** (Temporal & interactive coherence)

## Target dimension (predicted)
**D6 (Temporal & interactive coherence)** — but D6 is deferred (needs camera-move + motion-vector infrastructure; deferred since cycle 0). Recommended lever:
- **Static-camera-2-frame infrastructure for D6 deepening**: cycle 12 + cycle 17 already established 2-frame static-camera path (`Binary/Debug/dumps/cycle_12_round_0/frame_0.ppm` + `frame_1.ppm` + `cycle_17_round_0/frame_0.ppm` + `frame_1.ppm`). Could unlock `gi_temporal_accumulation_static_camera` as 1st D6 sub-metric anchor without camera-move + motion-vector infrastructure. Mirrors cycle 23's anisotropic_GI_chain 9th D2 sub-metric (D2 FULL CEILING was 10.0 at the time; cycle 23 added the 9th sub-metric to reach 10.0).
- Alternative: defer at 81.0/100 until D6 multi-frame infrastructure is staged (camera-move + motion-vector path).
- Conservative alternative: attempt D3 deepening via `noise_sigma_on_non_uniform_pixels_extended` (cross-cycle-12+16+17 infrastructure reuse; lower regression risk than D6 attempt).

## Expected deliverable
docs/PENDING_BUILD_cycle_30_round_0.md (conserver)
docs/BUILD_RESULT_cycle_30_round_0.md (parent executor, after PENDING_BUILD)
docs/SCORES/cycle_30_round_0.md (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron will re-poll the queue next tick.

## Notes for parent session (this cycle)
Cycle 29 was a DEFERRAL (first in competition history): D1 = 10.0 + D2 = 10.25 both at FULL CEILINGS; D3 + D5 actionable ceilings; D4 + D6 HOLD. All four profiles either at FULL CEILING (pbr D1, gi D2) or actionable ceiling / HOLD (noise D3/D6, mat D5). No primary lever available without EXTREME HIGH REGRESSION RISK or another rubric extension.

**Recommended cycle 30 strategy**: `conserver-noise` (rank 3, longest-deferred at 10 cycles since last act) attempts D6 deepening via static-camera-2-frame infrastructure. The lever is `gi_temporal_accumulation_static_camera` (1st D6 sub-metric anchor on 2-frame static-camera path; mirrors cycle 23's anisotropic_GI_chain 9th D2 sub-metric). The diagnostic measures per-frame GI accumulation delta on a static camera (cycle-12 + cycle-17 multi-frame path; ≤2% delta = 10-pt anchor per `TASTE_SCORE.md §2 D6` temporal_stability progression).

If D6 attempt succeeds: D6 lifts from 4.5 → 5.0 (or higher if multiple sub-metrics unlock) → +0.5 × 1.0 = +0.5 raw → +0.67 weighted → 81.0 → 81.67 → round to 82.0/100 (24th WIN + new record; cross-specialty WIN streak EXTENDED to 24 cycles).

If D6 attempt fails: D6 holds at 4.5 → 81.0/100 (defer-with-no-lift, diagnostic milestone; 23-WIN streak HELD at 23).

**D6 deepening options** (parent session picks):
1. **D6 sub-metric diagnostic** (recommended): `gi_temporal_accumulation_static_camera` on cycle-12 + cycle-17 2-frame dumps. Lower regression risk (observational + minimal behavioral on AccumulationPass.cpp / GIPass.cpp / ReSTIRPass.cpp; CVar-guarded via `r_GITemporalAccumulationStaticCamera` defaulting to `true` for cycle-30).
2. **D6 multi-frame infrastructure staging**: extend cycle-12 + cycle-17 2-frame path to 3-frame or 4-frame for richer D6 sub-metric inventory. HIGH COST — NEW INFRASTRUCTURE.
3. **D3 deepening** (alternative if D6 deferred): `noise_sigma_on_non_uniform_pixels_extended` (cross-cycle-12+16+17 infrastructure reuse). Lower cost than D6 attempt; 5th D3 sub-metric anchor on non-uniform pixels.

Inline-fallback threshold: 4 cron days from cycle 30 PENDING_BUILD authoring date = 2027-04-26 (if cycle 30 is dispatched today).

## Historical context (cycle 30)
- Cycle 29 = first DEFERRAL in competition history (no patch applied; deferral milestone; 23-WIN streak HELD).
- Cycle 30 active profile = `conserver-noise` (rank 3, +65 cumulative, **10 cycles since last act cycle 17** = longest-deferred).
- Conserver-noise last acted cycle 17 = WIN (D3 noise_sigma on non-uniform pixels; +1.0 Δ; 14th WIN; first non-uniform pixel noise diagnostic in competition history).
- Conserver-noise cumulative = +65 (cycles 1 + 12 + 13 + 16 + 17 = +15 + +15 + +15 + +15 + HOLD; HOLD = 0 per HARNESS §7).
- Cross-specialty WIN streak HELD at 23 cycles (D5→D5→D2→D1→D2→D5→D2→D5→D1→D6→D3→D2→D1→D3→D2→D1→D2→D1→D2→D1→D1→D2 overdrive→D1 → cycle 29 = HOLD, streak HELD).
- D6 lowest at 4.5; deferred since cycle 0; needs camera-move + motion-vector infrastructure OR static-camera-2-frame sub-metric on existing infrastructure.
