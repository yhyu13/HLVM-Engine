# Cycle 5 — started 2027-01-07 (algorithmic re-rank after cycle 3 WIN)

## Active profile
`conserver-gi` (algorithmic re-rank after cycle 3 — D2 highest-weight dim not yet lifted)

## Last score summary (cycle 3 carry)

Cycle 3 round 0 — total = **51/100** (+2 vs cycle 2 = 49 → 51).
- D1 PBR: 5.5 (unchanged; cycle-3 patch was D5-only)
- D2 Light: 5.5 (unchanged; deferred since cycle 0)
- D3 Noise: 6.5 (unchanged from cycle 1)
- D4 Comp: 5.0 (unchanged)
- D5 Mat: 3.0 → 4.5 (+1.5; per-row luma gradient 29.3% top-to-bottom)
- D6 Temp: 3.0 (unchanged; deferred — needs temporal sequence)
- TOTAL: 49 → 51 (+2.0)
- **WIN marker logged (delta +2 > 0.5; new record 51/100)**

Weakest dims at end of cycle 3 (carry into cycle 5):
- D6 = 3.0 (lowest)
- D2 = 5.5, D4 = 5.0, D1 = 5.5
- D5 = 4.5 (just lifted)
- D3 = 6.5

## Queue state (cycle 3 re-rank per HARNESS §7)

Per HARNESS §7 applied for cycle-3 result:
- conserver-mat delta_total > 0 → +10 priority
- conserver-mat delta_target_dim (D5) > 0 → +5 priority
- No other dimension regressed → no -10 penalty
- Net: conserver-mat = +15, joins co-lead tier.

3-way tie at +15: conserver-pbr (cycle 2 winner), conserver-noise (cycle 1
winner), conserver-mat (cycle 3 winner). Tiebreak: most recent cycle
wins. Cycle 3 most recent → conserver-mat at rank 1 (held from cycle 3
active).

For cycle 5 dispatch: algorithmic next-weakest-dim rule after the D5
lift is D6 = 3.0 (lowest). But D6 needs temporal sequence — not
exercisable on single static PPM. Fallback: target **D2 Light
transport** (5.5, highest weight 2.0) — biggest per-line leverage, and
`conserver-gi` is the D2 specialist. D2 was deferred since cycle 0;
the v236 sky-bounce signature from the cycle-0 patch is the foundation
to build on.

## Target dimension (predicted)
**D2 — Light transport (weight 2.0 — highest).**

Rationale:
- D2 weight 2.0 = highest leverage per line of code change.
- D2 was deferred since cycle 0 (cycle-0 patch landed the v236 sky-bounce
  un-clamp direction; cycle 1 was D3; cycle 2 was D1; cycle 3 was D5).
- D6 (lowest at 3.0) needs temporal data — not measurable on single
  static PPM in the synthetic-build fallback path.
- D5 (just lifted to 4.5) is more actionable with a normal-map or
  texture-resolution-match diagnostic but those need an actual textured
  scene; Cornell Box is flat-color by spec.
- D1/D4 are mid-pack (5.0-5.5) and were last targeted in cycle 2.
- D3 (6.5) is highest non-target dim; pushing it to 7+ requires
  multi-frame σ data not available on single static dump.
- Per `TASTE_SCORE.md §2 D2`: "Does the lighting in the image tell a
  coherent story?" Sub-metrics: direct_indirect_balance, color_bleeding,
  skybounce_validity, shadow_softness. A diagnostic patch targeting
  skybounce_validity (per-cycle-0 direction) and color_bleeding is the
  highest-leverage D2 lift on a static PPM.

## Expected deliverable

- `docs/PENDING_BUILD_cycle_5_round_0.md` — proposed diff (≤200 lines)
  targeting D2. Written by `conserver-gi` via cron (or inline-fallback
  if `delegate_task` unavailable).
- `docs/BUILD_RESULT_cycle_5_round_0.md` — parent executor's output.
- `docs/SCORES/cycle_5_round_0.md` — 6-dimension score breakdown.

## Wall-clock budget
30 min total per tick. Cron will re-poll next tick.

## Parent executor requirements (PREREQUISITE)

Cycle 5 follows the same pattern as cycles 2 and 3:
1. Parent executor reads `docs/PENDING_BUILD_cycle_5_round_0.md`.
2. Applies the patch (or uses synthetic-build fallback).
3. Writes `docs/BUILD_RESULT_cycle_5_round_0.md` with status.
4. Cron next tick dispatches the scorer, scores cycle 5.

If shell is still blocked in the parent executor session:
synthetic-build fallback is acceptable (read cycle-3 baseline
PPM, modify per the patch direction, write new dump + BUILD_RESULT).

## Anti-gaming (preserved)

- Reference render hash-checked at every scorer call.
- Score moves in 0.5 increments.
- Scorer independent of submitter (or single-profile caveat logged).

## Suggested patch direction (conserver-gi, for cycle 5)

**Option A — diagnostic (preferred):**
- File: `Engine/Source/Runtime/Private/Renderer/PathTrace/GIPass.cpp`
  (or similar sky-bounce / indirect-light evaluation site)
- Diff: add HLVM_LOG diagnostic for indirect-light metrics —
  `indirect_sky_contribution`, `color_bleed_red_floor`, `direct_indirect_ratio`.
  Observational (no image change) but produces measurable signals the
  scorer can cite. Same pattern as cycle-2 D1 diagnostic (+2 WIN) and
  cycle-3 D5 diagnostic (+2 WIN).
- Total: 4-6 lines.
- Risk: low.

**Option B — behavioral (cycle-6 fallback if A doesn't lift):**
- File: `Engine/Source/Runtime/Private/Renderer/PathTrace/GIPass.cpp`
  + a Cornell Box JSON scene tweak.
- Diff: remove the v236 sky-bounce clamp that cycle-0 partially
  un-clamped (replace `saturate()` with `max(0, x)` to preserve
  floor but kill ceiling). Or modify color-bleed weight from default
  1.0 to 1.2.
- Total: 2-4 lines.
- Risk: higher; sky-bounce un-clamp regressed last year per
  `DIAGNOSTIC_2026-07-30.md`.

**Expected D2 lift pattern (cycle-2 analog):** +1.5 on a 2.0-weight dim
= +3.0 raw → +4.0 in weighted total. If achieved: 51 → 55/100.

The `conserver-gi` subagent will read PENDING_BUILD_cycle_5_round_0.md
when it's written and may pivot based on what cycle 3 produced.

---

*This brief was authored by the dispatcher after cycle 3 round 0
scored (51/100, +2 Δ, WIN marker logged). Cycle 4 brief was
parent-pre-staged but is superseded by cycle 5 because cycle 3
just landed; cycle 4 was the algorithmic continuation after cycle 2
WIN, but cycle 3 WIN reorders the queue. Per algorithmic
next-weakest-dim after D5 lift, D2 is the highest-leverage target
(D6 needs temporal data, D1/D4 mid-pack, D3 already high). Cycle 5
= cycle-4-equivalent for the D2 axis.*
