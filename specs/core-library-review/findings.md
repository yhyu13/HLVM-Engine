# Findings: Core Library Systematic Review

Base: `rhi2` @ `5e1c76b` (worktree `docs/systematic-review-core-engine-lib`)
Date: 2026-11-09
Method: four parallel read-only reviews (memory/containers, concurrency, utilities/platform, tests/docs) plus spot verification of every P0/P1 claim in the main checkout.

## Severity rubric

| Severity | Meaning |
|---|---|
| P0 | Data corruption, use-after-free, silent false success, or a test that would disappear on a fresh clone. Fix before the next merge touching the file. |
| P1 | Deadlock/hang, data race, wrong result on a plausible input, or a contract the code contradicts. Fix in the next slice for that subsystem. |
| P2 | Hygiene, naming, stale artifact, documentation drift without wrong behaviour. Batch with nearby work. |
| Suspected | Reported by a reviewer but not reproduced or not confirmed against the exact code path. Not actionable until verified. |

Verification status: `verified` = read the exact code path in the main checkout; `repro-needed` = plausible but needs a failing test or sanitizer run; `rejected` = the code already guards it.

## Verified findings

| ID | Sev | Status | file:line | Problem | Evidence | Fix | Test |
|---|---|---|---|---|---|---|---|
| CL-01 | P0 | verified | `Engine/Source/Common/Test/TestImageMetrics.cpp` | New test file is untracked; a fresh clone silently loses it because test registration is `glob.glob("./Test/*.cpp")` in `Common_cmake.py:287`. | `git ls-files` returns empty; file exists on disk; `TestImageMetrics` built and passed locally. | Stage the file in the next commit slice; add a clone/tracked-file check. | Fresh-clone CI check: every `Test/*.cpp` is tracked. |
| CL-02 | P1 | verified | `Core/Parallel/ConcurrentQueue.h:299-311` | SPSC/MPSC blocking pop uses `mCV.wait(lock, []{return true;})` and never rechecks emptiness under the lock; a spurious wake returns immediately and the consumer spins. The MPMC path above it has the correct recheck loop. | `mCV.wait(lock, [] { return true; });` then waiter decrement, no emptiness predicate. | Mirror the MPMC pattern: increment waiter, loop `while (locked-empty && !stop) wait`, recheck under the pop guard, decrement on exit. | `PopFront<false>` on an empty MPSC queue with a delayed producer: bounded completion, no spin. |
| CL-03 | P1 | verified | `Core/Parallel/Async/TaskQueue.h:126-171` | Priority-agnostic `PopFront<false>(task)` with zero timeout waits on `mCV` with an always-true predicate; `SignalStop()` only signals the priority queues and never notifies `mCV`, so a blocked consumer can hang shutdown. | `mCV.wait(lock, []{return true;});`; `SignalStop()` loops `mTaskQueues[i].SignalStop()` only. | Lock `mMutex` and `notify_all()` in `SignalStop`; use a predicate that checks stop/empty. | Blocking pop thread + `SignalStop()` + timed join. |
| CL-04 | P1 | verified | `Platform/FileSystem/FileHandle.h:174-177` | `operator&(EWhence, EWhence)` is implemented with `==`, not bitwise `&`; flag combinations give the wrong answer. | `return static_cast<TUINT8>(a) == static_cast<TUINT8>(b);` | Use `&`. | Truth table for every `EWhence` pair in `TestFileSystem`. |
| CL-05 | P1 | verified | `Utility/Serialization/JsonFacade.h:50-52` | `Load` returns `true` unconditionally after `LoadObject`; malformed JSON that opens the stream reports success. | `BitSerializer::LoadObject<...>(Object, Stream); return true;` | Return `Stream.good()` / surface the parse status. | Truncated and malformed JSON must return `false`. |
| CL-06 | P1 | verified | `Core/Mallocator/PMR.h:72` | `size_t realSize = n * sizeof(T);` can overflow, then `new TBYTE[realSize]` allocates an undersized buffer. The allocation path also throws `std::bad_alloc` despite the no-exception policy. | `size_t realSize = n * sizeof(T);` with no `SIZE_MAX / sizeof(T)` guard. | Guard the multiply; return nullptr/assert instead of throwing. | Allocate `SIZE_MAX/sizeof(T)+1` elements. |
| CL-07 | P1 | repro-needed | `Core/Mallocator/Mi/MiMalloc.h:1467` | When `is_ours` is false, `Free` reads `ptr[-1]`; a foreign pointer (e.g. libc `malloc`) is out of bounds before the read. | `void* raw = static_cast<void**>(ptr)[-1];` in the `!is_ours` branch. | Return early for unknown pointers, or only use the fallback for pointers from a known sibling heap. | Free a libc `malloc` pointer through the allocator under ASan. |
| CL-08 | P1 | verified | `Utility/CVar/CVar.h:122-123`; `Private/Utility/CVar/CVar.cpp:144-162` | Typed `GetValue`/`operator T`/`SetValue` touch the external variable without `CVarMutex`; manager-mediated access locks, direct access does not. Mixed use is a data race. | `const T& GetValue() const { return *ExternalValue; }` with no lock. | Lock typed accessors or document manager-only access; prefer atomic for scalars. | Concurrent `CVar_X.SetValue` + `manager.GetCVarValue`. |
| CL-09 | P1 | verified | `Core/Parallel/Async/WorkStealThreadPool.h:49-52,71-74`; `.cpp:92-107` | Raw `new`/`delete` for tasks in a public header; worker executes `task()` with no exception containment; the worker never calls `mi::Mallocator::thread_done()` on exit. | `auto task = new TaskType(...); auto work = [task]() { (*task)(); delete task; };`; `GMallocatorTLS->Collect()` only. | Use an RAII deleter; contain exceptions per project policy; call `thread_done()` before thread exit. | Throwing task + ASan leak check + thread-exit allocator cleanup. |
| CL-10 | P1 | verified | `Core/Log.h:91-97,157-174`; `Platform/FileSystem/Path.h:164,209-211` | Logger device list and the static path-replacement map are read/written without a lock; concurrent `AddDevice`/log or `RegisterPathValue`/path construction is a race. | Plain `bool bEnable`; unlocked `for (auto& Device : LogDevices)`; static `TMapSmall` map. | Guard the device list and the path map, or freeze registration before first use. | Concurrent log + add-device; concurrent register + resolve. |
| CL-11 | P1 | verified | `Private/Core/Assert.cpp:77`; `Definition/MacroDefinition.h:19` | `HLVM_ASSERT`/`HLVM_ENSURE` throw `std::runtime_error`; the project rule says "NO exceptions". `HLVM_SEGFAULT_INLINE` writes through nullptr and then throws, so the throw is unreachable. | `throw std::runtime_error(...)` after crash dump; null write precedes the throw. | Decide the policy: asserts throw after crash dump by design, normal code must not throw. Update `AGENTS.md` wording and remove the unreachable throw. | `TestException` already covers the throw path; add a policy note. |
| CL-12 | P2 | verified | `Test/SponzaDeferred_Data` | `SSAO_cs.sblob` is tracked but no longer produced by the current config; the shader drift guard reports a stale artifact. | `check_shader_blobs.py`: 84 blobs compared, 1 stale warning; `--strict` exits 1 on it. | Delete the stale blob or restore the shader in the config in a deliberate slice. | Drift guard `--strict` after cleanup. |
| CL-13 | P2 | fixed | `Engine/Source/Common/README.md` | No module-level README; ownership, thread-safety, and error-handling contracts were scattered. | File was absent; now added with the subsystem map, six contracts, and verification commands. | Done in this session. | Doc review. |
| CL-14 | P1 | verified | `Engine/Source/Runtime/Private/Renderer/Shader/GI/GIPathTracing.sblob` | The build generates this blob but it is not tracked; a fresh clone lacks the prebuilt artifact. The drift guard only compared bytes, so it passed. | `git ls-files` returns only the `.hlsl` and `ShaderMake.cfg`; `check_shader_blobs.py --strict --limit Private/Renderer/Shader/GI` exits 1 with "exists but is not tracked". | Stage the blob in the commit slice, or remove the output from the config if it is build-only. | `check_shader_blobs.py --strict` after staging. |

| CL-15 | P1 | verified | `Engine/Source/Runtime/ThirdParty/NVRHI/apply_nvrhi_patch.cmake:37-63` | The NVRHI patch fallback can leave a partially patched `_deps/nvrhi-src`; a fresh RelWithDebInfo configure then fails `git apply` and reports incomplete markers (`CMakeLists=0/0 validationCL=1 raytracing=0`), blocking the build before any test runs. | `./Build.sh --Test` failed at `nvrhi-populate-patch`; `git apply --check -v` shows failures at `CMakeLists.txt:197` and `validation-commandlist.cpp:143`; reset + markers 1/4/2/1 lets the marker fallback pass. | Apply the patch atomically (temp worktree or `git apply --3way`), reset the source on failure, and run the marker checks from the fetched source dir. | Fresh RelWithDebInfo configure from a clean `_deps` cache. |

| CL-16 | P2 | verified | `Engine/Source/Runtime/Binary/RelWithDebInfo/TestFewBounceGI` | A stale test binary (May 29, no source, no CMake target) made `Build.sh` run `ctest -R TestFewBounceGI`; ctest exits 8 because no test is registered, so the suite reports a failure while every real test passes. | RelWithDebInfo suite failed at `TestFewBounceGI`; its log contains only "Test project ..."; no source or CMake target exists. Removing the binary lets the rerun proceed. | Delete stale test binaries, or derive the test list from `ctest -N` instead of the `Binary/<Config>` directory. | Clean RelWithDebInfo suite run. |

## Coverage gaps (from the tests/docs review)

| Subsystem | Public headers | Test target | Gap |
|---|---|---|---|
| Core/Object, Core/Delegate, Core/Memory | 5 | none | untested |
| Definition + Global | 9 | none | untested |
| Platform (generic/Windows/Linux/MemoryStats/RenderStats) | ~11 | none | untested |
| Template (.tpp) | 12 | none | untested |
| Utility/Profiler | 6 | none | untested; Logger touches `ProfilerCPU` transitively |
| Core/Compress, Core/Encrypt | 4 | `Test3rdParty` | partial |
| Everything else | — | explicit target | covered |

Registration is glob-driven (`Common_cmake.py:287`), so an untracked `Test/*.cpp` builds locally and vanishes on clone (CL-01).

## Doc drift

- `AGENTS.md` "Error Handling / NO exceptions" vs `Assert.cpp:77` and `PMR.h`/`MiMalloc.h` throwing. Reword to: normal control flow must not throw; assertion failure throws after a crash dump so the test harness can report it.
- `AGENTS.md` says asserts are dev-only; in release `HLVM_ASSERT` becomes a `static_assert` that rejects any call expression (`Assert.h:71-73`), not a no-op.
- `docs/AI_NAVIGATION.md` test-authoring section must say: `git add` the new `Test/*.cpp`, or fresh clones miss it (CL-01).
- Add the shader drift guard command to `docs/TESTING.md` and `AGENTS.md`.

## Fix slices (separate PRs, dependency ordered)

| Slice | Scope | Depends on | Acceptance |
|---|---|---|---|
| F-01 | Correctness: CL-02, CL-03, CL-04, CL-05, CL-08, CL-10 | — | each has a failing test before the fix and a passing test after |
| F-02 | Allocator safety: CL-06, CL-07, CL-09 | — | ASan/UBsan clean for the new tests; no-throw policy respected |
| F-03 | Policy/docs: CL-01, CL-11, CL-13 | — | tracked-file check + doc update |
| F-04 | Coverage: untested headers in the matrix | F-01..F-03 | new tests listed in the matrix |
| F-05 | Shader hygiene: CL-12 + `check_shader_blobs.py --strict` in CI | — | 0 stale blobs |

## Not verified

- CL-07 needs an ASan repro; do not mark P0 until reproduced.
- The logger/path races need a TSAN run; the code path is confirmed, the interleaving is not.
- The full Runtime suite is tracked under the rendering spec (RC-09), not this review.
