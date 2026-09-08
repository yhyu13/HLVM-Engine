# Cycle 11 — started 2027-02-08 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-pbr` (PBR correctness specialist — D1 weight 1.5)

## Last score summary
Total = 64.5/100 (cycle 10 close; +0.5 Δ from cycle 9). Weakest dim = D6 = 3.0 (deferred — needs temporal sequence). D2 at 8.0 (5 of 5 sub-metrics observable from cycles 5/7/9; actionable ceiling on static frame). D5 at 7.0 (4 of 4 sub-metrics observable from cycles 3/4/8/10; actionable ceiling on static frame). D1 at 6.5 (deepened via cycles 2+6; gamma_end_to_end + energy_conservation sub-metrics observable; BRDF_sanity needs envmap).

## Target dimension (predicted)
D1 deepening toward 7.0 via the 3rd D1 sub-metric `BRDF_sanity` (needs envmap on Cornell Box; may be blocked). Per `TASTE_SCORE.md §2 D1`: "a known material sphere lit by a known envmap should reproduce the IBL specular lobe within ±5% of a pre-baked reference." Cornell Box has no envmap by default → this sub-metric may be blocked. Alternative: D1 deepening via a fresh behavioral PBR patch (high regression risk on other dims). Expected lift: D1 6.5 → 7.0 = +0.5 on a 1.5-weight dim = +0.75 raw → +1.0 weighted → 64.5 → 65.5/100 (best case if envmap ships or behavioral patch lands cleanly). Round to 0.5 increments → **65.5/100** predicted (best case) OR **64.5/100** held (if D1 deepening blocked).

## Expected deliverable
- `docs/PENDING_BUILD_cycle_11_round_0.md` (conserver-pbr, ~6-line HLVM_LOG diagnostic on `PBRMaterial.cpp` IBL evaluation site or envmap sampling site)
- `docs/BUILD_RESULT_cycle_11_round_0.md` (parent executor, after PENDING_BUILD)
- `docs/SCORES/cycle_11_round_0.md` (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycles 8 + 9 + 10 inline-fallback precedents establish this pattern.

## Why this profile
Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-10 outcome:
- Cumulative: conserver-mat +65, conserver-gi +45, conserver-pbr +15, conserver-noise +15.
- Cycle 10 was mat (rank 1). Cycle 11 cannot rotate to mat again (just acted; HARNESS §7 implicit rotate-to-next rule).
- Cycle 11 cannot rotate to gi (rank 2, at D2 actionable ceiling 8.0; no further D2 sub-metrics available on static frame).
- Cycle 11 = rank 3 = **`conserver-pbr`** → D1 deepening via BRDF_sanity sub-metric (needs envmap on Cornell Box; may be deferred unless envmap is staged).
- Algorithmic next-weakest-dim rule favors **D6 deepening** (score 3.0, weight 1.0) over D1/D2/D3/D4/D5. D6 requires multi-frame which is not yet staged. If the parent executor pre-stages the 2-frame path, cycle 11 = `conserver-noise` → D6 multi-frame (or D3 temporal_stability_sigma as a follow-on).

## Notes
- Cycle 11 PENDING_BUILD to be authored by dispatcher inline-fallback in this tick (after cycle 10 close) — same as cycles 8 + 9 + 10 established pattern. Patch is ~6-line HLVM_LOG diagnostic on `PBRMaterial.cpp` IBL evaluation site or envmap sampling site.
- If parent executor doesn't pick up cycle 11 within 4 cron days (now starting fresh from 2027-02-08), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"`.
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
- **D5 at 7.0 = actionable ceiling** on a static Cornell Box frame (all 4 sub-metrics observable: roughness_curve from cycle 3, normal_map_response from cycle 4, texture_resolution_match from cycle 8, subsurface_proxy from cycle 10). Further D5 deepening requires behavioral patches (high regression risk on other dims).
- **D2 at 8.0 = actionable ceiling** (all 5 sub-metrics observable from cycles 5+7+9; further deepening requires multi-bounce GI diagnostics or behavioral shadow-softness patches with high regression risk).
- **D6 still deferred** — needs multi-frame dump path (2+ frames with slight camera-jitter or motion).
- **D1 BRDF_sanity** is the last remaining D1 sub-metric; success would mean D1 has 3 of 3 sub-metrics observable (full coverage on the static frame) — but requires envmap on Cornell Box which is not yet staged.
- **D5 + D2 both at actionable ceilings** on a static Cornell Box frame. The next tier of deepening requires either (a) behavioral patches with high regression risk, or (b) multi-frame temporal data (D3 temporal_stability_sigma + D6 multi-frame).
