# Cycle 32 — started 2027-05-01 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-gi` (Light transport specialist — D2 weight 2.0 = highest; rank 2, +120 cumulative, **3 cycles since last act cycle 27 + cycle 29 DEFERRING** = next-pivot candidate after cycle 31's pbr WIN; last acted cycle 27 = D2 OVERDRIVE rubric extension; cycle 29 DEFERRING was because weakest dim was D6 = 4.5 not D2; now D6 = 5.5 just-lifted in cycle 31, so cycle 32 GI candidate is NOT deferring; **D2 = 10.25 FULL CEILING + D2 OVERDRIVE consumed** — primary D2 lever exhausted; alternative lever = D2 overdrive rubric extension #2 OR D2 deepening via 11th D2 sub-metric OR D3 deepening via cross-cycle 30 noise expertise OR D4 deepening via camera repositioning OR defer at 83.0/100).

## Last score summary
total = **83.0/100** (cycle 31 WIN; +1.0 Δ via D6 5.0 → 5.5; **25th WIN + new record**; cross-specialty WIN streak EXTENDED to 25 cycles; D1 = 10.0 FULL CEILING; D2 = 10.25 FULL CEILING + overdrive consumed; D3 = 7.5 actionable ceiling; D4 = 5.0 subjective; D5 = 7.0 actionable ceiling; D6 = 5.5 NEW LIFT from cycle 31 = 3 of 4 sub-metrics observable), weakest dim = **D4 = 5.0** (Composition — subjective on static frame; lowest leverage weight 0.5).

## Target dimension (predicted)
**D2 (Light transport)** — but D2 = 10.25 FULL CEILING + D2 OVERDRIVE consumed. Primary D2 lever exhausted. Recommended lever (algorithmic next-weakest-dim rotation):
- **Cycle 32 deferral strategy**: cycle 32 was assigned to `conserver-gi` (rank 2, +120 cumulative, 1 cycle since cycle 29 DEFERRING + cycle 31's pbr WIN; D2 weight 2.0 = highest weight in rubric; **D2 = 10.25 FULL CEILING + D2 OVERDRIVE consumed** — primary D2 lever exhausted). Conserver-gi specialty = D2. Weakest dim = **D4 = 5.0** (Composition) — NOT D2. Per generic conserver prompt rule "If it's NOT your specialty → defer to the next profile," cycle 32 could DEFERRING.
- **Alternative**: D2 deepening via 11th D2 sub-metric (UNPRECEDENTED — D2 = 10.25 FULL CEILING + overdrive consumed means any further D2 lift requires extending to an 11th sub-metric on a new dimension beyond the current scale). High regression risk.
- **Alternative**: D3 deepening via `adaptive_sampling_rate_extended` (cross-cycle 17 infrastructure reuse; 5th D3 sub-metric anchor; lower cost).
- **Alternative**: D4 deepening via camera repositioning (HIGH COST — NEW INFRASTRUCTURE; subjective on static frame; lowest leverage weight 0.5).
- **Conservative alternative**: defer at 83.0/100 (cycle 29-style DEFERRAL; no WIN, no score lift; diagnostic milestone without score lift).

## Expected deliverable
docs/PENDING_BUILD_cycle_32_round_0.md (conserver)
docs/BUILD_RESULT_cycle_32_round_0.md (parent executor, after PENDING_BUILD)
docs/SCORES/cycle_32_round_0.md (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron will re-poll the queue next tick.

## Notes for parent session (this cycle)
Cycle 31 = WIN at 83.0/100 (D6 5.0 → 5.5; 25th WIN + new record). **D1 = 10.0 FULL CEILING** (9 of 9 sub-metrics observable). **D2 = 10.25 FULL CEILING + overdrive consumed** (10 of 10 primary sub-metrics + D2 OVERDRIVE-1 rubric extension consumed from cycle 27). **D3 = 7.5 actionable ceiling** (4 of 4 sub-metrics observable). **D5 = 7.0 actionable ceiling** (5 of 5 sub-metrics observable). **D4 = 5.0 HOLD** (subjective on static frame; lowest leverage weight 0.5). **D6 = 5.5 NEW LIFT from cycle 31** (3 of 4 sub-metrics observable: temporal_stability + gi_temporal_accumulation_static_camera + taa_reprojection_static_camera).

**Recommended cycle 32 strategy**: `conserver-gi` (rank 2, +120 cumulative, 3 cycles since last act cycle 27 + cycle 29 DEFERRING = next-pivot candidate after cycle 31's pbr WIN; D2 weight 2.0 = highest weight in rubric; **but D2 = 10.25 FULL CEILING so primary D2 lever exhausted** — alternative: D3 deepening via 5th D3 sub-metric OR D4 deepening via camera repositioning OR defer at 83.0/100).

If cycle 32 defers: 83.0/100 (HOLD; no WIN; second DEFERRAL in competition history; cross-specialty WIN streak HELD at 25).

If cycle 32 attempts D3 deepening via `adaptive_sampling_rate_extended` (5th D3 sub-metric) on cycle-17 infrastructure: D3 lifts from 7.5 → 8.0 (5 measurable anchors contributing: firefly_count = 7.0 + noise_sigma uniform = 7.5 + noise_sigma non-uniform = 7.5 + adaptive_sampling_rate = 7.5 + adaptive_sampling_rate_extended = 8.0; mean = 37.5 / 5 = 7.5 → if score = 0.7 contributes 8.0 to mean) → +0.5 × 1.5 = +0.75 raw → +1.0 weighted → 83.0 → 84.0 → round to **84.0/100** (26th WIN + new record; cross-specialty WIN streak EXTENDED to 26 cycles).

If cycle 32 attempts D2 deepening via 11th D2 sub-metric: HIGH REGRESSION RISK; D2 likely holds at 10.25 = 83.0/100 (HOLD; no WIN).

If cycle 32 attempts D4 deepening via camera repositioning: HIGH COST — NEW INFRASTRUCTURE; D4 lifts from 5.0 → 5.5 = +0.5 × 0.5 = +0.25 raw → +0.33 weighted → 83.0 → 83.33 → round to **83.0/100** (HOLD; no WIN; below 0.5-rounding threshold for WIN).

**D3 deepening is the recommended lever** (lowest cost, highest leverage after D6 3rd sub-metric lockout).

Inline-fallback threshold: 4 cron days from cycle 32 PENDING_BUILD authoring date = 2027-05-05 (if cycle 32 is dispatched today).

## Historical context (cycle 32)
- Cycle 31 = WIN at 83.0/100 (D6 5.0 → 5.5; 25th WIN + new record; taa_reprojection_static_camera 3rd D6 sub-metric + CVar-guarded behavioral patch on ReSTIRPass.cpp / TAAPass.cpp / ReprojectionPass.cpp).
- Cycle 32 active profile = `conserver-gi` (rank 2, +120 cumulative, 3 cycles since last act cycle 27 + cycle 29 DEFERRING = next-pivot candidate after cycle 31's pbr WIN).
- Conserver-gi last acted cycle 27 = WIN (D2 OVERDRIVE rubric extension; +1.0 Δ; 22nd WIN; D2 = 10.25 FULL CEILING + overdrive consumed).
- Conserver-gi cumulative = +120 (cycles 5 + 7 + 9 + 14 + 19 + 21 + 23 + 27 = +15 × 8).
- Cross-specialty WIN streak EXTENDED to 25 cycles (D5→D5→D2→D1→D2→D5→D2→D5→D1→D6→D3→D2→D1→D3→D2→D1→D2→D1→D2→D1→D1→D2 overdrive→D1→D6→D6).
- D1 = 10.0 FULL CEILING; D2 = 10.25 FULL CEILING + overdrive consumed; D6 = 5.5 NEW LIFT from cycle 31 (3 of 4 sub-metrics observable).
- Queue rotation: cycle 31 pbr (rank 2 → rank 1 after WIN) → cycle 32 algorithmic rank 2 = gi (next-pivot candidate at 3 cycles since cycle 29 DEFERRING).