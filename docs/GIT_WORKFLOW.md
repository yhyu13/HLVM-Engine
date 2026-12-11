# Git Workflow — issue → spec → slices → worktree → PR

Operating manual for the coordinator and parallel worker agents. Bash commands; PowerShell differences at the end.

## 0. Bootstrap (once, owner)

```bash
git status --short && git log --oneline -1 && git remote -v   # all three must work
gh auth status                                                  # optional: gh is not installed on this machine as of 2026-11-01
```

Without `gh`, create and review PRs in the GitHub web UI and keep the local merge gates in §9.

## 1. Model

- **Default base is `main`.** Every new branch and worktree starts from `origin/main`.
- **One issue may produce one or many PR slices.** Each slice is one branch, one worktree, and one PR. The issue is the tracker; the PR count is not fixed.
- Slice branch naming: `<type>/<issue>-<slug>` (`feat/42-shadow-atlas`, `fix/42-shadow-bias`); slug ≤ 40 chars kebab-case.
- Trunk-based: `main` is protected and always releasable; slices are short-lived (target < 2 days).
- `rhi2` is a long-lived RHI integration branch. Use it as a base only when the user explicitly names it.
- Worktree lives at `.worktrees/<slug>` (slug = branch name with `/` → `-`); `.worktrees/` is git-ignored.

## 2. Starting new work (hard gate)

1. Run `git branch --show-current`.
2. If the output is `main`, proceed.
3. If the output is not `main` and the user did not name a branch or worktree for this task: **stop** and say, "current checkout is `<branch>`, not `main`; confirm the branch/worktree before I start." Do not auto-switch and do not branch off the current checkout.
4. After authorization:

```bash
git fetch origin
git worktree add -b feat/42-shadow-atlas .worktrees/feat-42-shadow-atlas origin/main
cd .worktrees/feat-42-shadow-atlas && git status --short
```

Never create a worktree from a non-`main` base unless the user explicitly names that base.

## 3. Roles and handoff artifacts

| Role | Owns | Never does |
|---|---|---|
| Coordinator | issue breakdown, spec, slice plan, file ownership table, integration | implement inside a worker's worktree |
| Worker | exactly one worktree + one slice: implementation + evidence + PR | touch another owner's paths, review own work, merge without independent approval |
| Reviewer | adversarial independent review, records APPROVED + reviewed SHA | be the author, share the worktree/session with the author |

Handoff through files, not chat: issue contract → `spec.md` / `tasks.md` → slice plan → PR body (`.github/PULL_REQUEST_TEMPLATE.md`) → verification log.

## 4. Issue contract and slice plan

The issue title starts with a verb. Every acceptance criterion is mechanically checkable (exit code / byte count / screenshot state). Write In scope / Out of scope paths, the verification command the reviewer must rerun, and blocking edges.

Because one issue can have multiple PRs, the issue also carries a slice table:

| Slice | Branch | Paths | Depends on | Status |
|---|---|---|---|---|
| 1. spec/plan/tasks | `docs/42-spec` | `specs/042-*` | none | pending |
| 2. atlas upload | `feat/42-atlas-upload` | `Engine/Source/Runtime/Private/Renderer/...` | slice 1 | pending |
| 3. shader sampling | `feat/42-atlas-sample` | `Engine/Source/Runtime/Shader/...` | slice 1 | pending |

Update the table and add a short comment at every boundary: slice start, PR opened, review result, merge. **Never close the issue** — only the user does.

## 5. Spec Kit flow

Spec Kit 1.3.2 is installed (`specify init --integration claude`). Commands are skills under `.claude/skills/speckit-*`; spec artifacts live in `specs/`, machine-local state in `.specify/`. If `specify` is not on PATH, run `export PATH="$HOME/.local/bin:$PATH"`.

1. Open a docs worktree from `main`: `git worktree add -b docs/42-spec .worktrees/docs-42-spec origin/main`.
2. Run `/speckit-specify` → `specs/<feature>/spec.md`; every user story is independently testable.
3. Run `/speckit-clarify` (optional) → `/speckit-plan` → `/speckit-tasks`.
4. Map `tasks.md` groups to the slice table. The spec/plan/tasks PR is **slice 1** and must land on `main` before parallel implementation slices start.
5. Implementation slices branch from the updated `main`; run `/speckit-implement`, then `/speckit-converge` until it reports converged.
6. If implementation reveals changed behaviour, update `spec.md` and the issue in the same slice.

Do not hand-edit `specify`-managed files (`.claude/skills/speckit-*`, `.specify/templates/`, `.specify/scripts/`). Customize with presets or project-local overrides.

## 6. Worktree lifecycle

```bash
# From the target base (origin/main unless the user explicitly named another base)
git worktree add -b feat/42-shadow-atlas .worktrees/feat-42-shadow-atlas origin/main
cd .worktrees/feat-42-shadow-atlas && git status --short   # confirm isolation

# ... implement, run the slice's verification command ...
git add <only your own paths> && git commit -m "feat(renderer): ... (#42)"
git push -u origin feat/42-shadow-atlas

# With gh
gh pr create --draft --base main --title "..." --body-file /tmp/pr-42-atlas.md
gh pr ready 42                                        # only after review passes

# After every merge gate passes
gh pr merge 42 --squash

cd -
git worktree remove .worktrees/feat-42-shadow-atlas && git worktree prune
```

## 7. Parallelism

- ≤ 3–4 workers per machine; stabilise shared contracts (interfaces / schema / file layout) on `main` before splitting.
- One branch, one worktree, one writer; split by file ownership (`.github/CODEOWNERS`), not by task name.
- Parallel slices of the **same issue** are allowed only when their path sets do not overlap. If they do, serialize them or re-split the tasks.
- Record the merge order in the issue. A slice that depends on an unmerged slice stays draft.
- Never `git stash`; derive ports and build directories from `WORKTREE_PATH`, never reuse fixed values.
- Never share a build directory across worktrees. Each worktree has its own `Build/`, and `ctest -j` is banned repo-wide.

## 8. Conflict and failure protocol

1. Before requesting review: `git fetch origin && git rebase origin/main` inside the worktree.
2. Resolve conflicts in the worktree, rerun the verification command, `git push --force-with-lease` only to your own branch.
3. Verification fails → keep the PR draft and record the failing command plus exit code in the evidence block. Do not merge "almost green".
4. Integration fails after merge → new PR on `main` with `git revert <sha>`; never rewrite history.
5. A slice blocked for more than a day → coordinator re-splits and updates the issue; do not silently widen scope.

## 9. Merge policy

Run every gate in the target-base checkout before merging. Any failure stops the merge.

1. `git fetch origin`.
2. **Clean-base gate (includes unstaged files).** In the base checkout, `git status --porcelain` must be empty, including untracked files. Any local modification is a merge blocker: stop, list the dirty paths, and ask the user to commit or discard them. The agent never stashes. This is how unstaged changes are included in the conflict check.
3. **Conflict gate.** With a clean base:
   ```bash
   git merge-tree $(git merge-base origin/main origin/<head>) origin/main origin/<head>
   ```
   The output must contain no `changed in both` section. That command always exits 0, so grep the output; never trust the exit code.
4. **PR state gate.** With `gh`: `gh pr view <N> --json mergeable,mergeStateStatus` → `MERGEABLE` / `CLEAN`. Without `gh`, check the PR page and verify the merge base locally.
5. **Verification gate.** The slice's verification command passes; no out-of-scope paths and no red-line content.
6. **Review gate.** Independent APPROVED with the rerun result and reviewed SHA. Any new commit / rebase / force-push after review voids the approval.
7. Squash merge only. The PR body contains `Refs #N`, an evidence block, and risk/rollback. After merge, update the issue's slice row to `merged`.

PowerShell 5.1: no `&&`; use `--body-file` instead of a multi-line `--body`.
