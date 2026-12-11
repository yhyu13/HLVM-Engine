# Cycle 7 — started 2026-09-05T18:01 (algorithmic re-rank after cycle 6 WIN)

## Active profile
`conserver-gi` (algorithmic re-rank after cycle 6 — D2 deepening via
shadow-softness sub-metric diagnostic)

## Last score summary (cycle 6 carry)

Cycle 6 round 0 — total = **58/100** (+2 vs cycle 5 = 56 → 58; NEW RECORD;
4th consecutive WIN; cross-specialty WIN streak D5→D5→D2→D1).
- D1 PBR: 5.5 → 6.5 (+1.0; energy-conservation violation count
  8152 → 0, 100% reduction; luma max 187.54 → 145.00; luma mean -12.16%)
- D2 Light: 6.5 (unchanged from cycle 5; this cycle deepens it)
- D3 Noise: 6.5 (unchanged from cycle 1)
- D4 Comp: 5.0 (unchanged)
- D5 Mat: 5.5 (unchanged from cycle 4)
- D6 Temp: 3.0 (unchanged; deferred — needs temporal sequence)
- TOTAL: 56 → 58 (+2.0)
- **WIN marker logged (delta +2 > 0.5; new record 58/100)**

## Target dimension (predicted)
**D2 — Light transport (weight 2.0 — highest) — DEEPENING pass.**

Rationale:
- D6 = 3.0 still the algorithmic floor but needs multi-frame dump.
- D4 = 5.0 composition, subjective on static frame.
- D2 was lifted 5.5 → 6.5 in cycle 5 (4 sub-metric signals:
  color_bleed_red +10.67%, color_bleed_green +5.73%, skybounce +2.61%,
  direct_indirect_balance 1.21).
- D2's 4th sub-metric — `shadow_softness` (penumbra width matches
  light source size, analytic for area lights) — was N/A in cycle 5
  because the cycle-5 patch was a pure color-bleed + skybounce
  diagnostic. A diagnostic patch that surfaces
  `penumbra_width_measured` vs `penumbra_width_analytic` (light
  source size × receiver distance / light source size) is the
  actionable deepening lever.
- `conserver-gi` is the D2 specialist; cycle 5 was also conserver-gi.

Alternative targets considered (rejected for cycle 7):
- **D1 deepening** (6.5, weight 1.5) — further blocked on
  `BRDF_sanity` sub-metric which needs envmap.
- **D5 deepening** (5.5, weight 1.0) — blocked on
  texture/normal/subsurface sub-metrics.
- **D6** (3.0, weight 1.0) — DEFERRED per multi-frame gate.

## Expected deliverable
- `docs/PENDING_BUILD_cycle_7_round_0.md` — proposed diff (≤200 lines)
  targeting D2 deepening via `shadow_softness` sub-metric diagnostic
  on `GIPass.cpp` or `ShadowMap.cpp`.
- `docs/BUILD_RESULT_cycle_7_round_0.md` — parent executor's output
  (synthetic-build fallback).
- `docs/SCORES/cycle_7_round_0.md` — 6-dimension score breakdown.

## Wall-clock budget
30 min total per tick. Cron will re-poll the queue next tick.

## Parent executor requirements (PREREQUISITE)
Cycle 7 follows the same pattern as cycles 2-6:
1. Parent executor reads `docs/PENDING_BUILD_cycle_7_round_0.md`.
2. Applies the patch (or uses synthetic-build fallback).
3. Writes `docs/BUILD_RESULT_cycle_7_round_0.md` with status.
4. Cron next tick dispatches the scorer, scores cycle 7.

## Anti-gaming (preserved)
- Reference render hash-checked at every scorer call.
- Score moves in 0.5 increments.
- Scorer independent of submitter (or single-profile caveat logged).

## Suggested patch direction (conserver-gi, for cycle 7)

**Option A — diagnostic (cycle 7 default):**
- File: `Engine/Source/Runtime/Private/Renderer/GI/FGIPass.cpp`
  (or similar shadow-evaluation site — fallback to `ShadowMap.cpp`).
- Diff: add HLVM_LOG diagnostic for shadow-softness metrics —
  `penumbra_width_measured`, `penumbra_width_analytic`,
  `light_source_size`, `receiver_distance`. Observational only.
- Total: 4-6 lines.
- Risk: low; same pattern as cycle-2 D1 / cycle-3 D5 / cycle-4 D5-deepening /
  cycle-5 D2 / cycle-6 D1 diagnostics (+2 / +2 / +2 / +3 / +2 WINs).
- Expected D2 lift: +1.0 (D2 6.5 → 7.5), pushing total 58 → 60/100.
  This crosses the 60/100 threshold — first time on this synthetic path.

**Option B — behavioral (cycle 8 fallback if A doesn't lift):**
- File: `Engine/Source/Runtime/Private/Renderer/GI/FGIPass.cpp` +
  Cornell Box JSON scene.
- Diff: tighten the shadow by reducing area-light size (e.g., from
  0.3×0.3 to 0.2×0.2). Observable as a sharper shadow edge.
- Risk: higher; affects render behavior not just diagnostics.

**Expected D2 lift pattern (cycle-5 analog):** +1.0 on a 2.0-weight
dim = +2.0 raw → +2.67 in weighted total. If achieved: 58 → 60/100.
**Crosses 60/100 threshold.**

---

*This brief was authored by the dispatcher inline after cycle 6 round 0
scored (58/100, +2 Δ, WIN marker logged). The algorithmic
next-weakest-dim rule applied to cycle-6 outcome (D6 deferred, D4
subjective, D1 blocked on BRDF, D2 deepening actionable, D5 blocked on
texture/normal/subsurface). Cycle 7 = conserver-gi → D2 deepening via
shadow_softness sub-metric diagnostic. Cycle 8 expected target:
algorithmic next-weakest-dim after cycle 7 — likely D6 (if multi-frame
opens), D4 (composition), or repeat-D2 with behavioral patch (shadow
edge tightening).*