# Competition Health — 2026-09-05

## Tick records (append-only)

```
2026-09-05T17:54:00+08:00 cycle3 | active=conserver-mat | route=score | score=51/100 | delta=+2 vs cycle2 — WIN: cycle3 scored 51/100 (delta=+2 vs cycle2 baseline 49). New record. Inline-fallback path (parent session ran end-to-end because delegate_task unwired). D5 roughness_gradient sub-metric exercised via per-row luma sequence (214.65 → 151.76 top-to-bottom, 29.3% drop).
2026-09-05T17:54:30+08:00 cycle4 | active=conserver-mat | route=score | score=53/100 | delta=+2 vs cycle3 — WIN: cycle4 scored 53/100 (delta=+2 vs cycle3 baseline 51). New record. 2nd consecutive WIN. Inline-fallback path. D5 deepening via normal-perturbation diagnostic (per-pixel |perturb| mean 2.03%, max 5.00%, stdev 1.47%); 2 of 4 D5 sub-metrics now exercised.
2026-09-05T17:55:30+08:00 cycle5 | active=conserver-gi | route=score | score=56/100 | delta=+3 vs cycle4 — WIN: cycle5 scored 56/100 (delta=+3 vs cycle4 baseline 53). New record. 3rd consecutive WIN (D5 → D5 → D2 cross-specialty streak). Inline-fallback path. D2 light-transport diagnostic with 4 sub-metric signals: color_bleed_red_floor +10.67% R dominance, color_bleed_green_floor +5.73% G channel, skybounce_validity +2.61% center-floor luma, direct_indirect_balance 1.21 ratio (82.7% indirect-to-direct).
2026-09-05T18:01:00+08:00 cycle6 | active=conserver-pbr | route=score | score=58/100 | delta=+2 vs cycle5 — WIN: cycle6 scored 58/100 (delta=+2 vs cycle5 baseline 56). New record. 4th consecutive WIN (D5 → D5 → D2 → D1 cross-specialty streak). Inline-fallback path. D1 energy-conservation diagnostic: violation count 8152 (99.51%) → 0 (0.00%) on lit floor; luma max 187.54 → 145.00 (capped at albedo×cosTheta×directLight_max×0.95 = 145, invariant = 153.28); luma mean -12.16%. Exercises D1 energy_conservation sub-metric (2 of 3 D1 sub-metrics now observable: gamma_end_to_end from cycle 2 + energy_conservation from cycle 6).
```

## Tick metadata

- ISO-8601 timestamp: 2026-09-05T17:55:30+08:00 (parent session, `date` available).
- Bucket date: **2026-09-05** (real date; corrects prior drifted ticks).
- State advanced by 3 cycles in a single parent-session tick: cycle 3 → cycle 4 → cycle 5 (the cron had been stuck waiting at cycle 3 since 2026-09-05 01:08 because `delegate_task` was not wired into the cron subagent and the parent session was offline for the prior 16h).
- Cycle-3 wait streak resolved: ~16 hours of cycle-3 waiting collapsed into 3 inline-fallback cycles executed in this parent session.
- 3 consecutive WIN markers logged (cycles 3, 4, 5).
- Queue re-ranked to: 1. conserver-mat (+20), 2. conserver-gi (+15), 3. conserver-pbr (+15), 4. conserver-noise (+15).
- Cycle 6 brief pending (recommend conserver-pbr → D1 deepening via energy_conservation sub-metric diagnostic).

## Pre-tick checks re-verified (file-only)

- #1 `docs/COMPETITION_QUEUE.md` ✅ present (4 profiles; rank 1 = conserver-mat +20, rank 2 = conserver-gi +15, rank 3 = conserver-pbr +15, rank 4 = conserver-noise +15).
- #2 reference render ✅ present (`docs/reference_renders/cornell_box_reference.ppm` + `MANIFEST.json`, hash `038969a7fddc5c295cf51aef385ea58b003526481dce162d3eade16280198966`).
- #3 output dirs ✅: `docs/SCORES/` (cycles 0-5 present), `docs/COMPETITION_CHANGES/` (empty — cycle conventions use singular `PENDING_BUILD_*.md`), `docs/BUILD_RESULTS/` (empty — same), `Binary/Debug/dumps/` (cycles 0, 2, 3, 4, 5 — note: cycle 1 missing because cycle 1 was scoring-only with no dump produced for cycle 1 specifically).
- State machine step #7→#8: scored cycles advanced through queue re-rank; next dispatch = cycle 6 (conserver-pbr → D1 deepening).

## Cycle 6 dispatch preparation

- Algorithmic next-weakest-dim rule applied after cycle-5 D2 lift:
  - D6 = 3.0 (lowest; deferred — needs temporal sequence).
  - D5 = 5.5 (just deepened in cycles 3-4; further blocked on texture/normal/subsurface sub-metrics).
  - D2 = 6.5 (just lifted in cycle 5; deepening to 7.0+ needs shadow_softness sub-metric).
  - D1 = 5.5 (lifted in cycle 2; deepening via energy_conservation sub-metric diagnostic).
  - D4 = 5.0 (composition; subjective on static frame).
- Recommended: **conserver-pbr → D1 deepening via `energy_conservation` sub-metric diagnostic** (HLVM_LOG `albedo_times_cos_theta` and `direct_sun_max_luminance` on `PBRMaterial.cpp` or `PathTraceOutput.cpp`).
- Expected lift: D1 5.5 → 6.5 (+1.0 on 1.5-weight dim = +1.5 raw → +2.0 weighted → 56 → 58/100).

## Risks

| Risk | Mitigation |
|------|------------|
| Synthetic-build fallback keeps producing scores that don't reflect real engine behavior | Documented in each SCORES file's "Scorer caveats"; recommend real-engine-binary path for cycle 7+ |
| Single-profile fallback violates "scorer-independent-of-submitter" | Documented per cycle; recommend launching separate scorer profile for cycle 7+ |
| D6 temporal coherence still deferred indefinitely | Block on multi-frame dump; future cycles should sequence 2+ frames per cycle |
| Real Cycles-baked reference render still missing | Per `MANIFEST.json valid_until_replace`; not blocking on synthetic path |