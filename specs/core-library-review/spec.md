# Spec: Core Library Systematic Review

| Field | Value |
|---|---|
| Base | `rhi2` @ `5e1c76b` (new worktree `docs/systematic-review-core-engine-lib`) |
| Status | Draft → in review |
| Created | 2026-11-09 |
| Scope | `Engine/Source/Common` (public headers, private impl, tests, docs) |
| Source of truth | this file; `tasks.md` tracks execution; `findings.md` holds evidence |

## Problem

`Engine/Source/Common` is the base layer for Runtime and every render feature, but its
contracts live in headers, `AGENTS.md`, `CLAUDE.md`, and scattered code comments. There
is no single review artifact that answers:

- which subsystem owns which invariant (allocator ownership, queue thread-safety,
  error handling without exceptions, path/ABI rules);
- which public headers have tests, and which are effectively untested;
- which recent fixes are load-bearing (the uncommitted MPMC consumer-lock fix in
  `Core/Parallel/ConcurrentQueue.h` is a use-after-free repair, not a style change).

The cost of that gap is concrete: the queue fix was needed because the previous
CAS-based pop let one consumer free a node another consumer was reading. Without a
coverage map and a review gate, the same class of regression can land again while
parallel slices change Common.

## Goals

1. Inventory every Common subsystem with public headers, private sources, test target,
   and risk level.
2. Review five axes for each subsystem: ownership/lifetime, thread safety, error
   handling (no exceptions), API consistency, and test coverage.
3. Produce `findings.md` with severity P0/P1/P2, `file:line` evidence, a repro or test,
   and a proposed fix.
4. Update project docs with verified contracts. At minimum: `AGENTS.md` (core gotchas),
   `docs/AI_NAVIGATION.md` (where to look), and `DOC_Coding_Style.md` if a rule is new.
5. Write a prioritized fix plan as PR slices, with dependency order and acceptance
   tests. Fixes are separate slices; this spec's deliverable is the review + plan.
6. Run the Common suite and targeted tests; record command, exit code, and summary.

## Non-goals

- Rewriting the allocator, replacing the queue implementation, or changing public APIs.
- Runtime/rendering behaviour changes (those belong to `specs/rendering-correctness`).
- Committing anything. The review stays uncommitted until the user authorizes a commit.

## Acceptance criteria

- [ ] `findings.md` covers all subsystem groups and cites `file:line` for every P0/P1.
- [ ] A coverage matrix maps each public subsystem to its test target (or marks it untested).
- [ ] `tasks.md` has a slice plan with dependencies and a verification command per slice.
- [ ] Docs contain at least five verified contracts that were not already stated correctly.
- [ ] `spec-review.md` records the adversarial critique and how each blocking item was resolved.
- [ ] `./Build.sh --Module=Common --Test` result is recorded (pass, or failure with the failing test named).
- [ ] No secrets, absolute machine paths, build products, or logs enter the diff.

## Risks

- Review scope is large (95 public headers, 41 private cpp, 15+ tests). Mitigation: split by
  subsystem and run the four reviews in parallel.
- The uncommitted queue fix is not in the worktree baseline. Mitigation: reviewers read
  the main checkout and `git diff` for the two queue headers as well.
- Common tests include timing-sensitive parallel tests. Mitigation: run them sequentially
  (`Build.sh --Test`), never `ctest -j`.

## Verification commands

```bash
./GenerateCMakeProjects.sh
./Build.sh --Module=Common --Config=Debug --Test
./Build.sh --Config=Debug --Target=TestImageMetrics --Test
```

## Deliverables

- `specs/core-library-review/spec.md` (this file)
- `specs/core-library-review/tasks.md`
- `specs/core-library-review/findings.md`
- `specs/core-library-review/spec-review.md`
- `specs/core-library-review/acceptance.md`
