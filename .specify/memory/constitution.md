# HLVM-Engine Constitution

## Core Principles

### I. Evidence Before Claims (NON-NEGOTIABLE)

Every completion claim carries the command, its exit code, and the key output line. A change is not done because CI is green; it is done when the verification level selected in `docs/TESTING.md` passes locally. If a level was not run, say so explicitly.

### II. Spec-to-Slice Delivery

Behaviour changes start as a Spec Kit feature under `specs/<feature>/`: `spec.md` → `plan.md` → `tasks.md`. Tasks are grouped into independently reviewable PR slices. One issue may carry many slices; each slice has its own branch, worktree, and PR. The spec/plan/tasks PR is the first slice and must land on `main` before parallel implementation starts.

### III. Main-First and Worktree-Isolated

`main` is the default base for all new work. If the current checkout is not `main` and the user has not named a branch or worktree, work stops and the user is asked. Each slice runs in its own git worktree. No two writers share a worktree or a file; ownership follows `.github/CODEOWNERS`. Parallel slices of one issue must not touch the same paths.

### IV. Build and Render Integrity

Build and test only through `./Build.sh`; `ctest -j N` is banned. Every `.hlsl` change ships with its rebuilt `.sblob` in the same PR. Generated `CMakeLists.txt`, `Binary/`, `Build/`, `Testing/`, logs, and frame dumps never enter git. Render changes need L4 evidence or an explicit statement that L4 was not run.

### V. Issue Stewardship

The agent never closes an issue; only the user does. The agent updates the issue at every slice boundary with branch/PR links, status, evidence, and blockers. Multiple PRs per issue are expected, not an exception. PRs reference the issue with `Refs #N` and never use Closes/Fixes/Resolves.

## Additional Constraints

- C++20 without exceptions; use the HLVM assert/log macros.
- Preserve the `Public/` (interface) and `Private/` (implementation) separation.
- One file, one writer, split by `.github/CODEOWNERS`.
- No secrets, user data, or absolute machine paths in the repository.
- Spec Kit managed files (`.claude/skills/speckit-*`, `.specify/templates/`, `.specify/scripts/`) are generated; customize them through Spec Kit presets or project-local overrides, never by hand.

## Development Workflow

Issue → Spec Kit `spec.md` / `plan.md` / `tasks.md` → slice table in the issue → per-slice worktree and branch → verification (`docs/TESTING.md`) → independent review (`docs/REVIEW.md`) → merge gates (`AGENTS.md`) → issue update. A merge never proceeds on a dirty base checkout: unstaged or untracked files in the base are a blocker, and the agent never stashes.

## Governance

This constitution is ratified by the repository owner. Amendments require an explicit user instruction and a version bump. `AGENTS.md` and this constitution are peer rule sources; if they conflict, stop and ask the user. Every PR review verifies compliance with these principles.

**Version**: 1.0.0 | **Ratified**: 2026-11-07 | **Last Amended**: 2026-11-07
