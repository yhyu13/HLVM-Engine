# Execution Plan — current session spec + core library follow-up

Date: 2026-11-09
Branch: `rhi2` @ `5e1c76b`

## Current spec: Rendering Correctness Gate

Problem: the historical render gate measured only mean luminance, so noise, flat
frames, and wrong scenes could pass. The spec added structural metrics, convergence,
a normalized dump, a ReSTIR gate, a shader drift guard, and a full regression run.

### Task status

| Task | Before this session | Now | Evidence |
|---|---|---|---|
| RC-01 metrics library | DONE | DONE | 7 tests / 25 assertions |
| RC-02 path-trace gate | DONE | DONE | lag1 0.7781, HF 0.2465, refCorr 0.6145 |
| RC-03 convergence | DONE | DONE | 0.4456 → 0.7781 |
| RC-04 AccumAvg dump | DONE | DONE | `AccumAvg_frame0016.png` |
| RC-05 doc correction | DONE | DONE | `docs/INTEGRITY_AUDIT_2026-09-08.md` |
| RC-06 ReSTIR gate | DONE | DONE | lag1 0.9989, HF 0.0052 |
| RC-07 commit FGIPass fix | BLOCKED | BLOCKED | no commit authorization |
| RC-08 shader drift guard | PENDING | DONE | 17 configs / 84 blobs / 0 drift |
| RC-09 full regression | PENDING | DONE | Common pass; Runtime Debug pass; RelWithDebInfo pass; Release pass |

Completion: 6/9 (67%) before this session; 8/9 (89%) now (RC-07 blocked on commit authorization; every other task DONE).

### Dependency graph

```mermaid
graph TD
  U[User commit authorization] --> RC07[RC-07 commit FGIPass]
  RC01[RC-01 metrics] --> RC02[RC-02 PT gate]
  RC01 --> RC06[RC-06 ReSTIR gate]
  RC01 --> RC08[RC-08 shader guard]
  RC02 --> RC03[RC-03 convergence]
  RC02 --> RC04[RC-04 AccumAvg]
  RC02 --> RC05[RC-05 doc correction]
  RC02 --> RC09[RC-09 full regression]
  RC06 --> RC09
  RC08 --> RC09
  classDef blocked fill:#fdd,stroke:#a00;
  class RC07 blocked;
```

### Session plan (retrospective)

| Step | Sessions in parallel | Depends on | Deliverable |
|---|---|---|---|
| 1 | S0 metrics library + spec | — | `spec.md`, `tasks.md`, `TestImageMetrics` |
| 2 | S1 path-trace gate, S2 doc correction | S0 | RC-02..RC-05 |
| 3 | S3 ReSTIR gate, S4 FGIPass commit | S0/S1 | RC-06, RC-07 (blocked) |
| 4 | S5 shader guard + full regression | S1/S3 | RC-08, RC-09 |
| 5 | S6 independent review, S7 acceptance | S1..S5 | `agent-review.md`, `acceptance.md` |

## Core library follow-up

Problem: `Engine/Source/Common` has no single review artifact or coverage map; a
recent MPMC use-after-free repair shows the risk. The review is complete; the fix
slices are the next work.

### Dependency graph

```mermaid
graph TD
  CR01[CR-01 inventory] --> CR02[CR-02 memory]
  CR01 --> CR03[CR-03 concurrency]
  CR01 --> CR04[CR-04 utilities]
  CR01 --> CR05[CR-05 tests/docs]
  CR02 --> CR06[CR-06 findings]
  CR03 --> CR06
  CR04 --> CR06
  CR05 --> CR06
  CR06 --> F01[F-01 correctness]
  CR06 --> F02[F-02 allocator safety]
  CR06 --> F03[F-03 policy/docs]
  CR06 --> F05[F-05 shader hygiene]
  F01 --> F04[F-04 coverage]
  F02 --> F04
  F03 --> F04
  F01 --> S6[Independent review]
  F02 --> S6
  F03 --> S6
  F05 --> S6
  F04 --> S6
  S6 --> S7[Acceptance/merge]
```

### Recommended sessions

| Step | Sessions in parallel | Depends on | Scope |
|---|---|---|---|
| 1 | S1 concurrency, S2 IO/CVar/log/path, S3 allocator safety, S4 policy/docs + shader hygiene | CR-06 | F-01 split by path, F-02, F-03, F-05 |
| 2 | S5 coverage | S1..S4 | F-04 negative tests for untested headers |
| 3 | S6 independent review | S1..S5 | adversarial review + APPROVED/CHANGES |
| 4 | S7 acceptance | S6 | evidence, slice table, merge gates |

Parallel rule: S1 and S2 must not touch the same files. S3 owns
`Core/Mallocator`; S4 owns docs and `TestSponzaDeferred_Data`; S1 owns
`Core/Parallel`; S2 owns `Platform/FileSystem`, `Utility/CVar`,
`Utility/Serialization`, `Core/Log.h`. S5 starts only after the fixes land so the
new tests do not encode the old behaviour.

## Conflict policy

- One file, one writer, split by `.github/CODEOWNERS`.
- The spec/plan/tasks PR lands before parallel fix slices.
- A slice that depends on an unmerged slice stays draft.
- The merge gate requires a clean base, including untracked files; the agent never stashes.
