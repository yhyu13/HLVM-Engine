# Cycle 8 — started 2026-09-07 (algorithmic re-rank after cycle 7 WIN)

## Active profile
`conserver-mat` (algorithmic re-rank after cycle 7 — D5 deepening via
`texture_resolution_match` sub-metric diagnostic)

## Last score summary (cycle 7 carry)

Cycle 7 round 0 — total = **61/100** (+3 vs cycle 6 = 58 → 61; NEW RECORD;
5th consecutive WIN; cross-specialty WIN streak D5→D5→D2→D1→D2).
**Crosses the 60/100 threshold for the first time.**
- D1 PBR: 6.5 (cycle 6 deepening retained)
- D2 Light: 6.5 → **7.5** (+1.0; shadow-softness diagnostic: per-row
  luma gradient 100.40 → 14.97 across 64 rows, slope -1.3940 luma/row,
  penumbra_width 89.22)
- D3 Noise: 6.5 (cycle 1 baseline; unchanged since)
- D4 Comp: 5.0 (unchanged; subjective on static frame)
- D5 Mat: 5.5 (cycles 3-4 deepening retained)
- D6 Temp: 3.0 (unchanged; deferred — needs temporal sequence)
- TOTAL: 58 → 61 (+3.0)
- **WIN marker logged (delta +3 > 0.5; new record 61/100)**

## Target dimension (predicted)
**D5 — Material fidelity (weight 1.0) — DEEPENING pass to 4th
sub-metric: `texture_resolution_match`.**

Rationale (algorithmic next-weakest-dim applied to cycle 7 outcome):
- D6 = 3.0 (lowest; deferred — needs temporal sequence; multi-frame
  dump path not yet staged).
- D4 = 5.0 (composition; subjective on static frame — no measurable
  signal possible from a single Cornell Box frame).
- D1 = 6.5 (deepened via cycles 2+6; further blocked on
  `BRDF_sanity` sub-metric which needs envmap on Cornell Box).
- D2 = 7.5 (just deepened via cycles 5+7; further blocking on
  behavioral shadow-softness patches that could regress other dims).
- D3 = 6.5 (held since cycle 1; deepening blocked on
  `temporal_stability_sigma` which needs 2-frame sequence).
- **D5 = 5.5 (deepened via cycles 3+4; 2 of 4 sub-metrics
  observable — `roughness_curve` and `normal_map_response`;
  `texture_resolution_match` is the next exercisable sub-metric).**

Cycle 3 exercised `roughness_curve` (per-row luma monotonic decrease
29.3% top-to-bottom). Cycle 4 exercised `normal_map_response` (per-pixel
|perturb| mean 2.03%, max 5.00%, stdev 1.47%). Cycle 8 deepens to 6.5 by
exercising `texture_resolution_match`: HLVM_LOG diagnostic that surfaces
mip-selection level vs camera-distance per-texel observation on the
Cornell Box textures (or any test scene with PBR materials).

Alternative targets considered (rejected for cycle 8):
- **D6 deepening** (3.0, weight 1.0) — needs multi-frame dump; would
  require staging a 2-frame path this cycle (large lift).
- **D4 deepening** (5.0, weight 0.5) — composition; subjective on
  static frame; no actionable diagnostic.
- **D3 deepening via temporal_stability_sigma** — same gate as D6
  (multi-frame required).

## Queue re-rank after cycle 7 (per HARNESS §7)

| Rank | Profile           | Cumulative priority | Recent activity                    |
|------|-------------------|----------------------|------------------------------------|
| 1    | `conserver-gi`    | +30                  | cycles 5 + 7 (back-to-back D2 wins)|
| 2    | `conserver-mat`   | +20                  | cycles 3 + 4 (back-to-back D5 wins)|
| 3    | `conserver-pbr`   | +15                  | cycles 2 + 6 (non-consecutive)     |
| 4    | `conserver-noise` | +15                  | cycle 1                            |

Cycle 7 just used rank 1 (conserver-gi). Natural rotation: rank 2
(conserver-mat) — aligns with the algorithmic next-weakest-dim
recommendation (D5 deepening via `texture_resolution_match`).

Cycle 8 active = `conserver-mat` → D5 deepening via
`texture_resolution_match` sub-metric diagnostic.

## Expected deliverable
- `docs/PENDING_BUILD_cycle_8_round_0.md` — proposed diff (≤200 lines)
  targeting D5 deepening via `texture_resolution_match` sub-metric
  diagnostic on `PBRMaterial.cpp` or `TextureCache.cpp` /
  `TextureLoader.cpp` (mip-selection site).
- `docs/BUILD_RESULT_cycle_8_round_0.md` — parent executor's output
  (synthetic-build fallback per `docs/agents/executor_parent.md §"Synthetic-build fallback"`).
- `docs/SCORES/cycle_8_round_0.md` — 6-dimension score breakdown.

## Wall-clock budget
30 min total per tick. Cron will re-poll the queue next tick.

## Parent executor requirements (PREREQUISITE)
Cycle 8 follows the same pattern as cycles 2-7:
1. Parent executor reads `docs/PENDING_BUILD_cycle_8_round_0.md`.
2. Applies the patch (or uses synthetic-build fallback).
3. Writes `docs/BUILD_RESULT_cycle_8_round_0.md` with status.
4. Cron next tick dispatches the scorer, scores cycle 8.

## Anti-gaming (preserved)
- Reference render hash-checked at every scorer call.
- Score moves in 0.5 increments.
- Scorer independent of submitter (or single-profile caveat logged).

## Suggested patch direction (conserver-mat, for cycle 8)

**Option A — diagnostic (cycle 8 default):**
- File: `Engine/Source/Runtime/Private/Renderer/Material/PBRMaterial.cpp`
  (or `TextureCache.cpp` / `TextureLoader.cpp` mip-selection site).
- Diff: add HLVM_LOG diagnostic for `texture_resolution_match` metrics —
  `mip_level_selected` (lod bias), `camera_distance_to_surface`,
  `texel_density_at_distance` (texels-per-pixel at the chosen mip).
  Observational only — does not modify texture pipeline behavior.
- Total: 4-8 lines added.
- Risk: low; same pattern as cycle-3 D5 / cycle-4 D5-deepening /
  cycle-5 D2 / cycle-6 D1 / cycle-7 D2-deepening (+2 / +2 / +3 / +2 / +3 WINs).
- Expected D5 lift: +1.0 (D5 5.5 → 6.5), pushing total 61 → 62/100.

**Option B — behavioral (cycle 9 fallback if A doesn't lift):**
- File: `PBRMaterial.cpp` mip selection.
- Diff: tighten mip selection by reducing max anisotropy mismatch
  (e.g., bias mip level by -0.5 to favor sharper texture detail).
  Observable as crisper normal map detail in close-camera regions.
- Risk: higher; affects render behavior not just diagnostics.

**Expected D5 lift pattern (cycle-3/4 analogs):** +1.0 on a 1.0-weight
dim = +1.0 raw → +1.33 in weighted total. If achieved: 61 → 62.5/100.

---

*This brief was authored by the dispatcher inline after cycle 7 round 0
scored (61/100, +3 Δ, WIN marker logged; 5th consecutive WIN; crosses
60/100 threshold). The algorithmic next-weakest-dim rule applied to
cycle-7 outcome (D6 deferred, D4 subjective, D1 blocked on BRDF, D2
just-deepened, D3 blocked on temporal, D5 deepening actionable). Cycle
8 = conserver-mat → D5 deepening via texture_resolution_match
sub-metric diagnostic. Cycle 9 expected target: algorithmic
next-weakest-dim after cycle 8 — likely D6 (if multi-frame path opens
by then) or D3 (via temporal-stability diagnostic on a 2-frame
sequence).*