# Spec Review: Core Library Systematic Review

Reviewer: self-review after the four subsystem reviews, plus spot checks of every P0/P1 claim.
Date: 2026-11-09.

## Verdict

The spec is sound in shape but was too broad before revision. It now has a measurable
deliverable, a severity rubric, subsystem ownership, and a fix plan separate from the
review itself. Ready for review; not ready to authorize fixes without a separate slice.

## What was wrong with the first draft

| Issue | Why it mattered | Resolution |
|---|---|---|
| "Review the core library" had no boundary | 95 public headers is not a single reviewable unit; reviewers would each pick a different depth. | Split into seven subsystem groups with explicit paths and test targets. |
| No severity rubric | Every reviewer invented P0/P1/P2. | Added the rubric in `findings.md`; every finding carries a verification status. |
| Review and fixes were mixed | "Implement all findings" could become an unbounded refactor. | Deliverable is review + plan; fixes are F-01..F-05 slices with their own acceptance. |
| No false-positive control | Parallel reviewers can report plausible but wrong issues. | Every P0/P1 was spot-checked against the exact code path; `repro-needed` is explicit. |
| No timebox | The review could expand to the whole Common tree. | Five axes per subsystem, one pass each; anything not confirmed becomes `uncertain`, not a task. |

## What is still weak

- CL-07 (foreign-pointer read in `MiMalloc::Free`) is plausible but not reproduced. It is
  P1 with `repro-needed`, not P0, until an ASan test fails.
- The logger and path-map races are confirmed code paths but need a TSAN interleaving.
- The coverage matrix counts test targets, not assertions; a test target can exist and
  still miss the interesting path. The fix slices must add negative tests.
- The review does not cover performance or allocator fragmentation; those need a
  measurement plan, not a code read.

## Acceptance audit

| Criterion | Status | Evidence |
|---|---|---|
| All subsystem groups covered | PASS | seven groups in `findings.md` + four review reports |
| Every P0/P1 has file:line | PASS | CL-01..CL-11 |
| Coverage matrix present | PASS | matrix in `findings.md` |
| Fix plan with dependencies | PASS | F-01..F-05 |
| Docs updated | PARTIAL | pending the AGENTS/AI_NAVIGATION/README edits in this turn |
| Common suite recorded | PASS | 100% tests passed, 3 configs × 2 repeats, 4m41s |

## Review recommendation

Approve the review artifact. Do not approve F-01..F-05 as one PR. Start with F-01 and
F-03 in parallel; F-02 waits for an ASan repro; F-04 follows the correctness slices.
