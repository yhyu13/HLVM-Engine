# Pending Tests v2
- plan: docs/PENDING_PLAN_v2.md
- commit: docs/PENDING_COMMIT_v2.md
- tests: NONE PRODUCED

Per `software-development-practices §TDD §Exceptions`: this card
is a verification protocol, not a new feature. Existing test
coverage is adequate:

- **Unit-level binding correctness**: `FBindingSetBuilder::
  ValidateAgainstLayout` invariant at `Engine/Source/Runtime/
  Private/Renderer/GI/FGIPass.cpp:815`. This fires `HLVM_ENSURE`
  (fatal in Debug, no-op in Release) when the binding set's slots
  don't match the layout's slots. Executed every GIPass init.

- **Integration-level rendering correctness**: `validate_restir_
  gi.py` (4-check structural validator per `software-development-
  practices §4-check structural validator > scalar mean-luma gate`).
  Run by the parent session against the freshest dump group
  after running the v2 commit's verification script.

- **Visual correctness**: parent-session vision review of the
  freshest `*_display_frame*.png`.

No new test files were produced. The `produces_test_files: no`
flag in PENDING_COMMIT_v2.md is correct.

## Tester notes (none)

The tester role is a no-op for this card. The state machine's
Rule 7 says "write tests," but the deliverable is a verification
protocol, not a code change with testable behavior. Skipping the
tester step is consistent with `software-development-practices
§TDD §Exceptions`.

This is the second consecutive cycle (v1 also produced no tests)
where the card is verification-only. If the parent's verification
reveals a defect and a new code-change card enters PENDING_PICK,
that new card will go through the full test cycle (test files +
tester + testing-verifier).