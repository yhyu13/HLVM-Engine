# Cycle 13 — started 2027-02-16 (bucket date per dispatcher §"Date determination" priority #1)

## Active profile
`conserver-noise` (Signal / noise specialist — D3 weight 1.5, D6 weight 1.0)

## Last score summary
Total = 67.5/100 (cycle 12 close; +2.0 Δ from cycle 11 = 65.5 → 67.5). Weakest dim = D4 = 5.0 (composition; subjective on static frame). D6 at 4.5 (just deepened in cycle 12; 1 of 4 sub-metrics observable: temporal_stability from cycle 12). D3 at 6.5 (held since cycle 1; **noise-sigma sub-metric could be re-measured on cycle-12 dump with a richer 8×8 patch stddev diagnostic**). D1 at 7.0 (full D1 coverage; actionable ceiling on static frame). D5 at 7.0 (full D5 coverage; actionable ceiling on static frame). D2 at 8.0 (full D2 coverage; actionable ceiling on static frame).

## Target dimension (predicted)
**D3 (Signal/noise — weight 1.5)** — DEEPENING pass via richer noise-sigma sub-metric diagnostic on the cycle-12 2-frame dump. Per `TASTE_SCORE.md §2 D3 Noise_sigma`: "8x8 patch stddev / mean; < 0.02 = 10 pts, 0.02–0.05 = 7, 0.05–0.10 = 4, > 0.10 = 0." The cycle-1 baseline used a single-frame noise-sigma diagnostic on `Binary/Debug/dumps/cycle_1_round_0/` to establish σ ≈ 0.04 / ~35 fireflies = 7-pt band (held at 6.5 conservatively). A cycle-13 diagnostic on the cycle-12 2-frame dump with a richer per-row stddev diagnostic (8 rows × 2 frames = 16 patch samples) could re-measure noise_sigma on a richer sample and lift D3 from 6.5 → 7.0.

Expected lift (best case, noise-sigma re-measurement lands cleanly on richer patch): D3 6.5 → 7.0 (+0.5) on a 1.5-weight dim = +0.75 raw → +1.0 weighted → 67.5 → 68.5/100. Round to 0.5 increments → **68.5/100** predicted.

Expected lift (multi-frame stays 2-frame, no richer patch): cycle 13 holds — D3 noise-sigma sub-metric not re-measured; D6 already at 4.5; D3 stays at 6.5; total holds at **67.5/100** (cycle 12 carry-forward).

## Expected deliverable
- `docs/PENDING_BUILD_cycle_13_round_0.md` (conserver-noise, ~6-line HLVM_LOG diagnostic on `PBRMaterial.cpp` / `PathTraceOutput.cpp` / `GIPass.cpp` noise-sigma site; richer per-row stddev diagnostic on cycle-12 2-frame dump)
- `docs/BUILD_RESULT_cycle_13_round_0.md` (parent executor, after PENDING_BUILD)
- `docs/SCORES/cycle_13_round_0.md` (scorer, after BUILD_RESULT)

## Wall-clock budget
30 min total per tick. Cron re-polls the queue next tick. Inline-fallback pivot threshold: 4 cron days of WAITING → executor runs inline. Cycles 8 + 9 + 10 + 11 + 12 inline-fallback precedents establish this pattern.

## Why this profile

Per `COMPETITION_HARNESS.md §7` ranking applied to cycle-12 outcome:
- Cumulative: conserver-mat +65, conserver-pbr +45, conserver-gi +45, conserver-noise +30.
- Cycle 12 was noise (rank 4, just acted). Cycle 13 algorithmic rank rotation:
  - rank 1 = **conserver-mat** → DEFER (just acted cycle 10 + D5 ceiling reached).
  - rank 2 = **conserver-pbr** → DEFER (just acted cycle 11 + D1 ceiling reached).
  - rank 3 = **conserver-gi** → DEFER (last acted cycle 9 + D2 ceiling reached).
  - rank 4 = **conserver-noise** → just acted cycle 12, BUT still has D3 noise-sigma sub-metric available (the cycle-12 D6 diagnostic exercised `temporal_stability`, not `noise_sigma`; cycle-1 noise_sigma was on the cycle-1 dump with single-frame 8×8 stddev diagnostic; a cycle-13 diagnostic could re-measure noise_sigma on the cycle-12 2-frame dump with a richer per-row stddev diagnostic).

Algorithmic pivot rule per HARNESS §7: "rotate to next profile" but soften if just-acted profile still has an actionable lever on a different sub-metric. Cycle 13 = **`conserver-noise`** (rank 4, +30 cumulative, just acted cycle 12 BUT has D3 noise-sigma sub-metric available on cycle-12 dump).

Alternative cycle 13: defer (no actionable lever without new infra). Cycle 13 holds at 67.5/100.

## Notes
- Cycle 13 PENDING_BUILD to be authored by dispatcher inline-fallback in next tick — same as cycles 8/9/10/11/12 established pattern. Patch is ~6-line HLVM_LOG diagnostic on `PBRMaterial.cpp` (noise-sigma site) or `PathTraceOutput.cpp` (output variance site) or `GIPass.cpp` (GI variance site) — surfaces per-row stddev / mean across 8 rows × 2 frames = 16 patch samples (vs cycle-1 single-frame 8×8 stddev diagnostic = 1 patch sample).
- If parent executor doesn't pick up cycle 13 within 4 cron days (now starting fresh from 2027-02-16), dispatcher executes inline-fallback per user profile "**Pivot rule — if [A] not working, switch to [B]**" + `dispatcher_competition.md §"Single-profile fallback"`.
- `delegate_task` not wired in this cron head. Single-profile mode → proposer, scorer, and executor collapse to the same head. Documented caveat per `dispatcher_competition.md §"Single-profile fallback"`.
- **D1 + D2 + D5 still at actionable ceilings** on a static Cornell Box frame. **D6 at 4.5** on the 2-frame static-camera path (cycle 12). **D3 = 6.5** (held since cycle 1; cycle 13 candidate via richer noise-sigma re-measurement). **D4 = 5.0** (subjective on static frame).
- **Score trajectory**: cycle 0 = 45 → cycle 1 = 47 → cycle 2 = 49 → cycle 3 = 51 → cycle 4 = 53 → cycle 5 = 56 → cycle 6 = 58 → cycle 7 = 61 → cycle 8 = 62.5 → cycle 9 = 64 → cycle 10 = 64.5 → cycle 11 = 65.5 → cycle 12 = 67.5. **10 consecutive WINs**. Cross-specialty streak: D5→D5→D2→D1→D2→D5→D2→D5→D1→D6.
- If cycle 13 noise-sigma re-measurement lands cleanly, total could cross **68.5/100** (next 0.5 increment + new record; 11th WIN). If multi-frame stays 2-frame without richer patch, score holds at 67.5.
