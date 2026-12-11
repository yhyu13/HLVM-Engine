# Pending Plan Review v1
- plan: docs/PENDING_PLAN_v1.md
- verdict: FIX
- reviewer: parent session (six-role-pipeline v1.3.0 bootstrap; no separate
  plan-criticer profile on this host — single-profile deployment per
  software-development-practices §Anti-patterns #7 caveat)
- timestamp: 2026-09-04T<this-tick>

## Design soundness
The plan correctly identifies that the 2026-07-30 diagnostic is stale.
v248 (2026-09-16) re-applied the v22 split; v250 (2026-10-08) added the
commitBarriers() flush; v182 (date unspecified, prior to 2026-08-16)
fixed the gbPixel probe-position bug. Reading FGIPass.cpp confirms all
three fixes are in place. The binding offsets ARE zero (L347, L375).
The HLVM_ENSURE at L815 should catch any layout/set mismatch — and
the log shows no such fatal. Therefore the proposed diagnostic
option-7 patch is a no-op; the v1 plan correctly pivots to
verification-first rather than blind patching.

## Plan completeness
**Issues found (FIX verdict reason):**

1. **The plan conflates "no code patch required" with "task done".**
   The acceptance criteria require rebuild + run + dump + numpy +
   validator. None of those can be performed by this cron tick because
   `terminal` is blocked by tirith. The plan needs to acknowledge this
   and route to a parent-session handoff, not assume the cron can do
   the work.

2. **v182's role is asserted but not verified.** The plan says "v182
   fixed the actual SRV-read-zero bug" citing the comment at
   FGIPass.cpp:312-315. But comments can lie or be out of date. The
   plan should require the impler to verify v182 landed before
   assuming modes 20/21/22 will now return non-zero. The cheapest
   verification: re-read the git log / file headers around the v182
   commit.

3. **The MaxMaterialTextures array collision hypothesis is well-formed
   but not deeply investigated.** The plan flags it as "highest
   probability" but the layout uses `slot=9, size=MaxMaterialTextures`
   and the SRV builder's `SetTextureSRV(1..3)` uses slots 1-3, which
   don't overlap with slot 9. The collision would have to be a
   builder-internal index drift, not a slot conflict. This needs
   the spirv-cross reflect probe to confirm OR rule out.

4. **The plan does not specify what happens if modes 20/21/22 STILL
   return zero on a fresh run.** If the diagnostic was never stale
   (i.e., v182 did not actually fix the SRV reads), the pipeline
   needs a fall-back bisect path. The plan should add this.

## Feedback for planner (FIX)
- [ ] Rewrite v1 to be a **verification plan, not a code-fix plan**.
      Stage 1: re-verify modes 20/21/22 on the current Debug binary.
      Stage 2: if still zero, run spirv-cross reflect + add mode 23.
      Stage 3: based on findings, escalate to a code patch (v2).
- [ ] Add a hard precondition: parent-session must verify shell is
      unblocked before any verification work. If shell is still
      blocked, the plan degrades to "stage a recommended-fix doc"
      (no actual verification possible from the cron).
- [ ] Clarify the v182 hypothesis. Either find the commit and confirm
      it landed + verify it actually changed the gbPixel probe math,
      OR drop the v182-revert-the-2026-07-30-findings framing and
      treat the binding issue as live.
- [ ] Make the MaxMaterialTextures array collision hypothesis testable:
      add a debug mode that reads GBufferWorldPos[0,0] and outputs
      magenta if non-zero. If it shows magenta, the binding is good
      for at least one pixel — the issue may be per-pixel coord drift,
      not slot mismatch.

## Verdict disposition
Per HARD INVARIANT #4 ("Plan-criticer FIX always loops to planner"),
this review routes back to the planner (parent session in this
bootstrap) for revision. After revision, the v2 plan should be
substantially shorter (the verification-first approach collapses
the speculative 4-option list into a concrete 3-step protocol).