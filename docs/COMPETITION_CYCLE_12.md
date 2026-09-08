# Cycle 12 — started 2027-02-12 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-noise` (Signal / noise specialist — D3 weight 1.5, D6 weight 1.0)

## Last score summary
Total = 65.5/100 (cycle 11 close; +1.0 Δ from cycle 10 = 64.5 → 65.5). Weakest dim = D6 = 3.0 (deferred — needs temporal sequence). D2 at 8.0 (5 of 5 sub-metrics observable from cycles 5/7/9; actionable ceiling on static frame). D5 at 7.0 (4 of 4 sub-metrics observable from cycles 3/4/8/10; actionable ceiling on static frame). D1 at 7.0 (3 of 3 sub-metrics observable from cycles 2/6/11; actionable ceiling on static frame; full D1 coverage achieved in cycle 11). D3 at 6.5 (held since cycle 1; **only noise-relevant dim not at actionable ceiling, but blocked on temporal_stability_sigma sub-metric which needs 2-frame sequence**). D4 = 5.0 (composition; subjective on static frame).

## Target dimension (predicted)
D6 (Temporal coherence — weight 1.0) — DEEPENING pass via 2-frame dump path. Per `TASTE_SCORE.md §2 D6`: "multi-frame stability; no flicker between consecutive frames; camera-jitter or motion-vector consistency." Cycle 12's primary lever is D6 multi-frame temporal_stability_sigma; **may be deferred unless the parent executor pre-stages the 2-frame dump path**. Cornell Box has no motion by default; would need a small camera-jitter or animated light source.

Alternative lever: D3 (Signal/noise — weight 1.5) — DEEPENING pass via temporal_stability_sigma sub-metric. Per `TASTE_SCORE.md §2 D3 temporal_stability_sigma`: "σ between consecutive frames < 5% of mean luma; no large-scale flicker." Same 2-frame gate as D6.

Expected lift (best case, multi-frame path opens): D6 3.0 → 4.5 (+1.5) on a 1.0-weight dim = +1.5 raw → +2.0 weighted → 65.5 → 67.5/100. Round to 0.5 increments → **67.5/100** predicted (best case if both D6 and D3 temporal_stability_sigma land cleanly).

Expected lift (multi-frame stays deferred): cycle 12 DEFERS — all noise sub-metrics blocked on temporal data; score holds at **65.5/100** (cycle 11 carry-forward).

## Expected deliverable
- `docs/PENDING_BUILD_cycle_12_round_0.md` (conserver-noise, ~6-line HLVM_LOG diagnostic on `GIPass.cpp` or `AccumulationPass.cpp` or `ReSTIRPass.cpp` temporal-stability site)
- `docs/BUILD_RESULT_cycle_12_round_0.md` (parent executor, after PENDING_BUILD)
- `docs/SCORES/cycle_12_round_0.md` (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycles 8 + 9 + 10 + 11 inline-fallback precedents establish this pattern.

## Why this profile
Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-11 outcome:
- Cumulative: conserver-mat +65, conserver-pbr +45, conserver-gi +45, conserver-noise +15.
- Cycle 11 was pbr (rank 2, just acted). Cycle 12 cannot rotate to mat (rank 1, just acted cycle 10 + D5 ceiling); cannot rotate to pbr (rank 2, just acted cycle 11 + D1 ceiling); cannot rotate to gi (rank 3, D2 ceiling reached); **cycle 12 = rank 4 = `conserver-noise`** — only profile not at actionable ceiling, but blocked on temporal data.
- Algorithmic next-weakest-dim rule favors **D6 deepening** (score 3.0, weight 1.0) over D3 (score 6.5) over D4 (subjective). D6 requires multi-frame which is not yet staged. If parent executor pre-stages the 2-frame path, cycle 12 = `conserver-noise` → D6 multi-frame (also unlocks D3 temporal_stability_sigma as a follow-on).

## Notes
- Cycle 12 PENDING_BUILD to be authored by dispatcher inline-fallback in next tick — same as cycles 8/9/10/11 established pattern. Patch is ~6-line HLVM_LOG diagnostic on `GIPass.cpp` (temporal-stability site) or `AccumulationPass.cpp` (frame-to-frame σ) or `ReSTIRPass.cpp` (temporal-resampling stability site).
- If parent executor doesn't pick up cycle 12 within 4 cron days (now starting fresh from 2027-02-12), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"`.
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
- **D5 + D2 + D1 all at actionable ceilings** on a static Cornell Box frame. The next tier of deepening requires either (a) behavioral patches with high regression risk, or (b) multi-frame temporal data (D3 temporal_stability_sigma + D6 multi-frame).
- **D6 still deferred** — needs multi-frame dump path (2+ frames with slight camera-jitter or motion). If multi-frame path opens, noise promotes to active with D6 as primary lever and D3 temporal_stability_sigma as follow-on.
- **Score trajectory**: cycle 0 = 45 → cycle 1 = 47 → cycle 2 = 49 → cycle 3 = 51 → cycle 4 = 53 → cycle 5 = 56 → cycle 6 = 58 → cycle 7 = 61 → cycle 8 = 62.5 → cycle 9 = 64 → cycle 10 = 64.5 → cycle 11 = 65.5. **9 consecutive WINs**. Cross-specialty streak: D5→D5→D2→D1→D2→D5→D2→D5→D1.
- If cycle 12 multi-frame path opens and both D6 + D3 temporal_stability_sigma land, total could cross **67.5/100** (next 0.5 increment + new record). If multi-frame stays deferred, score holds at 65.5.
