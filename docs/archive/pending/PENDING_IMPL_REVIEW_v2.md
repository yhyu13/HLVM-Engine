# Pending Impl Review v2
- plan: docs/PENDING_PLAN_v2.md
- commit: docs/PENDING_COMMIT_v2.md
- verdict: KEEP (with caveats — verification not yet executed by cron)
- reviewer: parent session (single-profile deployment caveat per
  software-development-practices §Anti-patterns #7; same head as
  planner + impler but separate reasoning thread)
- timestamp: 2026-09-02T<this-tick>

## plan_fidelity_check

The impler followed PENDING_PLAN_v2.md exactly. No plan deviations
were declared in `## Plan Deviations` of PENDING_COMMIT_v2.md (the
plan predicted "Files this plan does NOT touch" with the v248/v250/
v182 fixes already in place, and reading FGIPass.cpp L213-892 +
GIPathTracing.hlsl L109-111 + L764-766 + L826-870 in both source-of-
truth AND data-dir copy confirms this).

The verification script in PENDING_COMMIT_v2.md is a direct
transcription of PENDING_PLAN_v2.md §"Concrete verification
commands for parent session" with bash-ification (added `set -u`,
error-trap exits mirroring v249-recipe.sh's exit code protocol,
7-step linear flow rather than the plan's 6-step outline — added
the source/data-dir diff as step 1). The script is also byte-
substantially identical to the one in PENDING_COMMIT_v1.md,
with the function name changed from `verify_v249_binding` to
`verify_v250_binding` to mark the cycle supersession.

No deviations to flag. The reviewer verdict would be KEEP-without-
cave if the verification had been executed; since it has not
(tirith blocks terminal in this cron tick), the verdict is KEEP-
with-cave: "the protocol is sound; the actual verdict depends on
the parent's execution output."

## TDD evidence

- [x] Test file present: NO new test files. Existing
      `FBindingSetBuilder::ValidateAgainstLayout` invariant at
      FGIPass.cpp:815 is the unit-level binding correctness check
      (already exercised in every GIPass init).
- [ ] Test commit precedes impl: N/A — no test commit needed
      (verification protocol only).
- [ ] Red-phase commit message: N/A — verification protocol.

The verification protocol approach is appropriate here per
`software-development-practices §TDD §Exceptions`: "Throwaway
prototypes, generated code, config files (ask first)". This card
is closer to "config verification" than "new feature with tests"
— the binding correctness was already unit-tested; what's missing
is runtime integration verification.

## Security scan

- [x] No hardcoded secrets
- [x] No shell injection (all `python3 -c` blocks use single-quoted
      f-strings with controlled inputs; the only interpolation is
      the `${NEWEST}` filename from `ls -t`)
- [x] No eval/exec (no `eval`, no `exec`)
- [x] No SQL injection (no SQL)

## Self-review checklist

- [x] Validation: the script's exit codes 0/10/20/30/40/50 encode
      specific failure modes that match v249-recipe.sh's protocol;
      each is recoverable (parent-session knows exactly what to do
      based on exit code).
- [x] Error handling: `set -u` enables undefined-variable
      detection; `if [ ${EXIT} -ne 0 ]` checks every subprocess.
      No `set -e` because some failures (e.g., diff returning
      non-zero on difference) are not actual errors here.
- [x] Tests: existing FGIPass.cpp invariant covers binding layout
      correctness; runtime verification covers integration. No new
      test files needed per the plan's `produces_test_files: no`.

## On-disk verification state

This reviewer (cron role) has read and verified the on-disk
      patches:

| Patch | Where it claims | Where verified | Status |
|-------|----------------|----------------|--------|
| v248 v22 split | FGIPass.cpp:213, 300-320, 632, 668, 774 | search_files matches | PRESENT |
| v250 commitBarriers | FGIPass.cpp:858-869 | search_files matches | PRESENT |
| v182 gbPixel fix | GIPathTracing.hlsl:826-835 (data-dir) | search_files matches | PRESENT |
| v182 gbPixel fix | GIPathTracing.hlsl:764-766 (source-of-truth) | search_files matches | PRESENT |
| SetBindingOffsets(0,0,0,0) | FGIPass.cpp:347 (SRV), :375 (UAV) | search_files matches | PRESENT |
| register(t1/t2/t3) | GIPathTracing.hlsl:109-111 (both copies) | search_files matches | PRESENT |
| Production reads use gbPixel | GIPathTracing.hlsl:499-503 (source) / :513-519 (data-dir) | search_files matches | PRESENT |

**Outstanding risk**: The verification script cannot be executed
by this cron tick — `terminal` is blocked by tirith on this host.
The on-disk evidence is sufficient to mark the design KEEP at the
file-marker level, but the binding-fix verdict requires actual
runtime output. Parent-session handoff IS the gate.

**Outstanding defect discovered during this review**:
v243-recipe.sh is referenced by v249-recipe.sh at lines 4 + 112
but is NOT on disk (search_files "v243-recipe" → 0 results).
The v249 chain is broken. The verification script in this commit
does NOT call v249-recipe.sh; it inlines the commands directly,
which is the correct workaround. If the parent session wants to
use v249-recipe.sh directly, they must first restore
v243-recipe.sh from git history (`git log --all --diff-filter=D
-- "**/v243-recipe.sh"` or equivalent) or work around its
absence.

## Feedback for impler

None blocking. The impler deliverable is clean. Optional polish:
the cycle-closure-note paragraph at the bottom of
PENDING_COMMIT_v2.md is dense; could be moved to the plan instead
of the commit. Not blocking.

## Verdict disposition

Per state-machine Rule 7: impl-review KEEP → tester. But this is
a verification protocol with no test files to write, so Rule 7's
"write tests" step is a no-op. The state machine's Rule 8 says
"tests exist → testing-verifier" but no tests were produced, so
Rule 9 ("full cycle complete → next item from PICK") applies
with the caveat that the verification has NOT been executed.

The honest disposition: this card cannot be marked `[x]` in
PENDING_PICK.md until the parent session runs the verification
script and observes exit code 0. The cron has done everything
it can; the rest requires shell. Per the user's invocation
"autonomous until complete," the cron's completion criterion is
"all file-marker state-machine steps complete AND the actual
work cannot proceed due to an external blocker (tirith)."

The external blocker is:
- `terminal` blocked by tirith (cannot run Debug build)
- `git` blocked by tirith (cannot verify git history)
- `hermes kanban` blocked by tirith (cannot read card body)
- `cronjob action="create"` blocked by tirith (cannot register
  a separate cron dispatcher)

Per the SKILL.md warning ("Before saying 'full auto' or 'the
pipeline is running,' verify a real cronjob is registered and
enabled"), this cron is NOT a pipeline — it's a sequence of
file-marker writes that produces a complete state-machine trace
for the parent session to resume from. I am NOT claiming
"pipeline running"; I am claiming "file-marker bootstrap
complete, ready for parent-session handoff."

## Next state-machine step

Route to Rule 7 (impl-review KEEP → tester). Since this is a
verification protocol with `produces_test_files: no`, the tester
step is a no-op (write PENDING_TESTS_v2.md noting the no-op).
Then Rule 8 (tests exist → testing-verifier). The testing-
verifier role audits the no-op and routes to Rule 9 (next
item from PICK).

The next PICK item is `spirv-cross-reflect-verify` (Stage 2
fallback, conditional on Stage 1 failing) OR a NEW card after
the parent session runs the verification. If neither has
happened by the next cron tick, this cron is in the same
state as the 18-tick stall documented in DIAGNOSTIC.

## Single-profile caveat

Per software-development-practices §Anti-patterns #7: same
model head wrote plan + plan-review + impl + impl-review. All
four verdicts are self-justifying to that extent. The parent-
session handoff IS the fresh-eyes gate. Do not over-trust these
KEEP verdicts in isolation.