# Tasks: Core Library Systematic Review

Status legend: DONE / IN REVIEW / PENDING / BLOCKED.

| ID | Task | Owner | Depends on | Status | Evidence |
|---|---|---|---|---|---|
| CR-01 | Inventory + five-axis checklist | S0 | — | DONE | header/cpp/test counts, subsystem table |
| CR-02 | Memory, allocator, container review | S1 | CR-01 | DONE | findings with file:line |
| CR-03 | Concurrency, queue, task review | S2 | CR-01 | DONE | findings + MPMC diff evidence |
| CR-04 | Utility/CVar/logging/string/filesystem/serialization review | S3 | CR-01 | DONE | findings with file:line |
| CR-05 | Test coverage, API consistency, docs/build review | S4 | CR-01 | DONE | coverage matrix |
| CR-06 | Aggregate findings, severity, dedupe | S5 | CR-02..CR-05 | DONE | `findings.md` |
| CR-07 | Update AGENTS/AI_NAVIGATION/coding-style docs | S6 | CR-06 | DONE | doc diff |
| CR-08 | Fix plan as PR slices with dependency order | S6 | CR-06 | DONE | slice table in `findings.md` |
| CR-09 | Adversarial spec review + revision | S7 | CR-01..CR-08 | DONE | `spec-review.md` |
| CR-10 | Acceptance run + report | S8 | CR-09 | DONE | `acceptance.md`, Common suite log |

## Subsystem groups

| Group | Paths | Owner | Test target |
|---|---|---|---|
| Memory/allocator | `Public/Core/Mallocator`, `Platform/Memory` | S1 | `TestMallocator`, `TestMiMalloc`, `TestMiMallocator2` |
| Containers/templates | `Public/Core/Container`, `Public/Template` | S1 | `TestString`, `TestUtility`, `Test3rdParty` |
| Concurrency | `Public/Core/Parallel`, `Public/Core/Parallel/Async` | S2 | `TestParallel`, `TestTaskFlow` |
| Utilities | `Public/Utility/CVar`, `Utility/Serialization`, `Utility/Deterministic`, `Utility/Profiler`, `Utility/Time` | S3 | `TestCVar`, `TestSerialization`, `TestDeterministicRng` |
| Platform/IO | `Public/Platform/FileSystem`, `Platform/LinuxGNU`, `Platform/Windows` | S3 | `TestFileSystem` |
| Logging/error | `Public/Definition`, logging headers, `Public/Test` | S3/S4 | `TestLogger`, `TestException`, `TestImageMetrics` |
| Scripting | `Public/Core/Scripting` | S4 | `TestLuajit`, `TestSol2` |
| Compression/encrypt | `Public/Core/Compress`, `Public/Core/Encrypt` | S4 | `Test3rdParty` |
| Object/reflection | `Public/Core/Object` | S4 | none found |

## Fix plan (separate slices; not implemented in this spec)

| Slice | Scope | Depends on | Acceptance |
|---|---|---|---|
| F-01 | P0 correctness fixes (UAF, race, lifetime) + regression tests | CR-06 | targeted test fails before, passes after |
| F-02 | P1 API/contract fixes + docs | F-01 | Common suite + docs review |
| F-03 | Test-coverage gaps for untested public headers | F-01 | new tests listed in coverage matrix |

## Not done in this session

- No commit. The review and any fixes stay uncommitted until the user authorizes a commit.
- Runtime/rendering changes are out of scope.
