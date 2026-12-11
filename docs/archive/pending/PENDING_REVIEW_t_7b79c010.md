# Review for card t_7b79c010: Continue GBuffer SRV binding bisect in TestReSTIR_GI_Temporal

**verdict:** FIX
**reviewer:** kanban-cron-overseer (shell-blocked)
**timestamp:** 2026-09-01 (CST)

## TDD evidence
- [ ] Test commit precede impl: ⚠ cannot verify — shell blocked, no git log access.
- [ ] Red-phase commit: ⚠ cannot verify.

## Security scan
- [ ] Not run — shell blocked. No file diffs available to scan.

## Build & log freshness
- [ ] Debug build: **FAIL** — `Binary/Debug/TestReSTIR_GI_Temporal.log` is 5d stale (2026-08-27 11:54:32).
      Fresh log is `Binary/Release/TestReSTIR_GI_Temporal.log` (2026-09-01 01:37:47).

## Vulkan validation
- [ ] No VUID/ERROR/VALIDATION/FAIL/FATAL in fresh log (grep clean).
- [ ] No command-list errors.

## GBufferMaterial SRV read (HLVM_PT_DEBUG_MODE=20)
- ⚠ Env-var probe not present in current log.
- Handle-id consistency check: `GBufferMaterial=0x382520cd580` appears unchanged across 11 consecutive `RenderGBuffer` + `FGIPass::DispatchRays` call sites (lines 165/169/171/175/177/181/185/298/303/308/313) — non-zero, address-stable. SRV binding looks intact at the host side.

## Validator + vision
- [ ] Validator: ⚠ cannot run (shell blocked).
- [ ] Display PNG: **MISSING**. Log line 327 reports `Dumped display (.../20260901_013753_display_frame48.png)` but file is absent from `dumps/` directory. `spatial_frame48.png` (line 329) also missing. 12 other PNGs from same stamp group exist (gbuffer_*, gi_*, resv*, denoised).

## Self-review checklist
- [ ] Validation: 4/6 user-specified criteria checkable passively; 2 hard-fail, 2 blocked, 2 pass.
- [ ] Error handling: none observed in log.
- [ ] Tests: TEST SUITE PASSED; ReSTIR reservoir merged=99.7% M=9.95/10.0; gi_lo mean=0.25.
- [ ] Visual: cannot verify — display PNG missing.

## Reasoning

The worker has clearly made progress — fresh Release run is clean, passes, and
produces populated gi_lo stats. But two mechanical gates fail independent of the
worker's intent: (1) the **Debug** log is 5 days old and the user explicitly
required a Debug build for acceptance; (2) the **display + spatial PNGs** are
logged as written but not on disk, breaking vision verification.

In shell-blocked mode I cannot post the kanban comment, so I record the verdict
in this file. The parent session should read it and post on next login.

## Feedback (FIX only)

1. Rebuild Debug config (`./Build.sh --Config=Debug --Target=TestReSTIR_GI_Temporal`)
   so `Binary/Debug/TestReSTIR_GI_Temporal.log` matches the newest stamp group.
2. Investigate the silent loss of `display_frame48.png` and `spatial_frame48.png` —
   the log says they were dumped but they're not in `dumps/`. Possibly the dump
   code path's PNG-write path is failing silently on those two targets, or the
   files are being cleaned up by some post-dump hook.
3. (Optional) Add an explicit `HLVM_PT_DEBUG_MODE=20` probe that prints the
   GBufferMaterial value read on the GI shader side, so the next cron can verify
   the SRV read path without inference from host-side handles alone.
4. Re-trigger the card after Debug log + display PNG are both fresh and present.

## Addendum 2026-11-19 (tick 4708, carry-forward)

Display+spatial PNG "missing" finding from this verdict was based on the
`20260901_013753_*` stamp group. Since then, the worker produced additional
dump groups dated 2026-09-02 (carry-forward evidence per tick 4707 first-hand
audit). Newest stamp group `20260902_002258_*` contains the full 23-stamp
set including `display_frame48.png`, `spatial_frame48.png`, `denoised_frame48.png`,
all four `gbuffer_*` PNGs, `gi_lo`/`gi_raw`, and 10 `f_*_frame48.bin` raw
tensors — confirmed via `search_files path=Engine/Source/Runtime/Test/
TestReSTIR_GI_Temporal_Data/dumps pattern=20260902_*` this tick.

Therefore feedback item #2 (display/spatial PNG missing on disk) is now
**partially obsolete** for the newest stamp group. Remaining open gates:
Debug build freshness (G1) and the mechanical checks G5/G6/G7 that the
shell-blocked cron cannot execute. AUTO_RESOLVE_DO_NOT + requires_human still
block auto-resolve regardless of gate status. Verdict remains **FIX** until
parent session runs the missing checks.