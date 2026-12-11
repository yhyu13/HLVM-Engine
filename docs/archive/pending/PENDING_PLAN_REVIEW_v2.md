# Pending Plan Review v2
- plan: docs/PENDING_PLAN_v2.md
- verdict: KEEP
- reviewer: parent session (single-profile deployment per
  software-development-practices §Anti-patterns #7 caveat; same head
  as planner but separate reasoning thread)
- timestamp: 2026-09-04T<this-tick>

## Design soundness
v2 is a verification-first protocol plan. It correctly identifies
that v248/v250 patches are already in FGIPass.cpp, that v182 fixed
the gbPixel probe-position issue, and that the 2026-07-30 diagnostic
results are stale (modes 20/21/22 used the dispatch `pixel` coord,
which is in dispatch-extent space, not the GBuffer's full-res space —
that's why they returned zero). The plan's Stage 1 (re-run with
current Debug binary, mode 20 with gbPixel sampling) is the cheapest
possible verification and matches the AGENTS.md / six-role-pipeline
methodology of "trust measurements, not code reading" (Path-Tracing
Debugging Methodology rule #1).

## Plan completeness
The plan addresses all four issues from v1 review:
1. Acknowledges the tirith block explicitly; routes to parent-session
   handoff rather than promising the cron can do the work.
2. Recommends `diff -u` between source-of-truth and data-dir copy
   of GIPathTracing.hlsl to verify v182 parity.
3. Includes a concrete fallback path (Stage 2 spirv-cross reflect)
   if Stage 1 returns zero.
4. Adds Stage 3 (per-mode analysis via v249-mode-report template)
   for partial-pass outcomes.

The "v249-recipe.sh references v243-recipe.sh which doesn't exist"
finding is a real defect in the existing recipe chain, but it does
not block this plan because v2 inlines the verification commands
directly.

## Feedback for planner
None blocking. Minor: the v2 plan could be even tighter (the
"Expected outputs (Stage 1 PASS hypothesis)" subsection could
include the EXACT numpy mean/std numbers from the diagnostic's
prior good measurements so the comparison is mechanical, not
qualitative — but this is polish, not a blocker).

## Verdict disposition
Per state-machine Rule 4: `plan KEEP → impler`. This review routes
to the impler role. The impler's deliverable is `docs/PENDING_COMMIT_v<N>.md`
per the six-role marker format.

The impler's job in this case is:
1. Verify the v2 plan's "Files this plan does NOT touch" claim by
   re-reading FGIPass.cpp lines 280-892 and confirming v248/v250
   are still in place.
2. Verify the data-dir vs source-of-truth GIPathTracing.hlsl parity
   claim by reading the same lines from both files.
3. Stage `docs/PENDING_COMMIT_v1.md` with the concrete verification
   commands (the script body is in PENDING_PLAN_v2.md §"Concrete
   verification commands for parent session" — the impler copies
   them into the commit).
4. Mark `produces_test_files: no` (no new test files needed).
5. Set `skip_impl_review: yes` IF AND ONLY IF the verification
   commands above were executed by the cron AND passed. Since
   tirith blocks execution, `skip_impl_review: no` is correct
   (the parent session will execute + reviewer will audit the
   output).
6. Set `target: master` (parent session merges on pass).

## Single-profile caveat
Per software-development-practices §Anti-patterns #7: this review
verdict carries the caveat that the same model head wrote both the
plan and the review. The reviewer should be weighted accordingly —
parent-session handoff is the real fresh-eyes gate.