# Review Manual

Reviewer (not the author, not sharing a session) checks a PR in this order:

1. **Slice scope.** The diff stays inside the slice's in-scope paths from the issue table (cross-check `.github/CODEOWNERS`). An issue may have several PRs; do not expect the whole issue in one diff.
2. **Verification.** Rerun the slice's verification command from the issue contract. Record command, exit code, and the key output line.
3. **Red-line scan.** Walk the hard red lines in `AGENTS.md`:
   - no keys / user data / absolute machine paths;
   - no `Binary/`, `Build/`, `Testing/`, `*.log`, or frame dumps;
   - no generated `CMakeLists.txt` (PyCMake output, git-ignored);
   - no direct commit to `main` or `rhi2`.
4. **Project-specific checks.**
   - Every changed `.hlsl` has the matching `.sblob` rebuilt in the same diff (76 blobs are tracked).
   - Shader data stays under `Engine/Source/Runtime/Test/<TestName>_Data/`.
   - No `docs/COMPETITION_*`, `docs/BUILD_RESULT_*`, `docs/PIPELINE_HEALTH_*` noise pulled into the PR.
   - Render changes carry L4 evidence (frame dump or screenshot), or the PR states L4 was not run.
   - If the slice changes behaviour described in `specs/<feature>/spec.md`, the spec and issue are updated in the same PR.
5. **Issue hygiene.** The issue slice row is updated (not left `pending`), the PR uses `Refs #N`, and no Closes/Fixes/Resolves keyword appears.
6. **reviewed SHA.** Record the head SHA at review time; a later rebase invalidates the review.

APPROVED comment format:

```markdown
APPROVED
Reviewed SHA: <sha>
Verification: `<command>` → exit 0, <key output line>
```

For blocking findings write `CHANGES REQUESTED` with file:line and the reason. No content-free LGTM.
