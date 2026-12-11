# Common — core library contracts

`Engine/Source/Common` is the base layer used by Runtime and every render test. This
README records the contracts that are easy to break from a distance; the detailed
review is in `specs/core-library-review/findings.md`.

## Layout

| Area | Path | Notes |
|---|---|---|
| Allocators | `Public/Core/Mallocator` | MiMalloc, stack, PMR, deprecated VM allocator |
| Containers | `Public/Core/Container`, `Public/Template` | TVector/TMap/TString, pointer/alignment helpers |
| Concurrency | `Public/Core/Parallel`, `Core/Parallel/Async` | ConcurrentQueue, TaskQueue, WorkStealThreadPool |
| Utilities | `Public/Utility` | CVar, serialization, deterministic RNG, profiler, time |
| Platform/IO | `Public/Platform` | FileSystem, Path, LinuxGNU/Windows, memory stats |
| Tests | `Test/` | one `Test<Name>.cpp` per executable, glob-registered |

## Contracts

1. **Allocator ownership.** Free with the allocator that allocated. `MiMallocator2`
   owns its heap; call `mi::Mallocator::thread_done()` on worker-thread exit before
   the thread ends. `GMallocatorTLS->Collect()` is not a substitute for thread_done.
2. **MPMC queue consumer side is serialized.** `TConcurrentQueue<..., Mpmc>` takes a
   consumer spin lock; `PeekFront()` returns a reference that escapes the lock, so it
   is only valid in a single-consumer/externally synchronized context. Push remains
   lock-free.
3. **TaskQueue stop must wake blocking pop.** `SignalStop()` currently signals the
   priority queues but not the priority-agnostic `mCV`; a zero-timeout
   `PopFront<false>` can hang. Treat that path as unsafe until CL-03 is fixed.
4. **Normal code does not throw.** Assertion failure is the exception boundary:
   `HLVM_ASSERT`/`HLVM_ENSURE` dump and throw `std::runtime_error` so the test harness
   reports the failure. Do not use exceptions for control flow.
5. **Paths are project-relative.** Load test data through `GExecutablePath`; do not
   depend on the process CWD. CVar ini search paths currently include `"."` (CL-08/R8).
6. **Tests are glob-registered.** A new `Test/*.cpp` builds locally even when
   untracked, but a fresh clone loses it. `git add` the file.

## Verification

```bash
./Build.sh --Module=Common --Test
./Build.sh --Config=Debug --Target=TestImageMetrics --Test
python3 Scripts/check_shader_blobs.py
```

`ctest -j N` is banned (mallocator failures).

## Known findings

`specs/core-library-review/findings.md` lists the verified P0/P1 findings and the
F-01..F-05 fix slices. Do not treat this README as a substitute for that evidence.
