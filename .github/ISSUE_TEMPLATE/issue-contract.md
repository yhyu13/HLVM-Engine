---
name: issue-contract
about: An issue may produce one or many PR slices. Every slice has its own branch/worktree/PR; every acceptance criterion must be mechanically checkable.
title: "<verb> <object> (<area>)"
labels: []
---

## Context

<Link the spec / previous PR; why now.>

## Base branch

`main` (default) | `rhi2` (only when the user explicitly asks for the RHI integration branch)

## Acceptance criteria (one checkable line each)

- [ ] `./GenerateCMakeProjects.sh && ./Build.sh --Config=Debug --Target=<Test>` exits 0
- [ ] `./Build.sh --Config=Debug --Target=<Test> --Test` exits 0
- [ ] <file exists / byte count / screenshot shows a specific state>

## PR slices

One issue may need multiple PRs. Each row is one branch + one worktree + one PR. Parallel rows must not touch the same paths.

| Slice | Branch | Paths | Depends on | Status |
|---|---|---|---|---|
| 1. spec/plan/tasks | `docs/<issue>-spec` | `specs/<feature>/` | none | pending |
| 2. <name> | `feat/<issue>-<slug>` | `<paths>` | slice 1 | pending |

## In scope (exact paths the slice may touch)

<paths>

## Out of scope (paths that must not change)

<paths>

## Verification command (the one the reviewer reruns for this slice)

```bash
./Build.sh --Config=Debug --Target=<Test> --Test
```

## Blocking edges

#<issue> / #<PR> (must merge first) | none

## Status updates

The agent updates this issue at every slice boundary (start, PR opened, review, merge) and **never closes it**. Only the user closes the issue.

## Agent hint

<model / tool / GPU requirement / build directory / expected duration>
