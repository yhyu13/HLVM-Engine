# Verification Levels

Pick the lowest level that proves the change. Level depends on whether the change needs real time, a network, or a device.

| Level | Name | Applies to | Form |
|---|---|---|---|
| L1 | Compile | syntax / header / type-only changes | `./GenerateCMakeProjects.sh && ./Build.sh --Config=Debug --Target=<Test>` (no `--Test`) |
| L2 | Behaviour | logic changes with no external dependency | `./Build.sh --Config=Debug --Target=<Test> --Test --TestRepeatNum=2` |
| L3 | Full suite | cross-module or pre-delivery changes | `./Build.sh --Test` (Runtime) + `./Build.sh --Module=Common --Test` (Common); sequential, never `ctest -j N` |
| L4 | Real environment | render / GPU / device / timing changes | real Vulkan device run + frame dump (`--DumpFrames=N --DumpDir=<path>`) or screenshot evidence |

Rules:

- `ctest -j N` is banned: it produces mallocator errors that do not reproduce. The ban is documented at `Engine/Source/Runtime/Build.sh:254`.
- CI green is not proof of a local build. Before delivery, run the build locally.
- Shader edits require regenerating the paired `.sblob` (PyCMake/ShaderMake) and rerunning the consuming test; a stale blob passes CI and fails at runtime.
- Shader blob drift guard: `python3 Scripts/check_shader_blobs.py` recompiles every tracked config into a temp sandbox and compares bytes with the tracked `.sblob`. It requires `VULKAN_SDK` and a generated `Engine/Source/Runtime/CMakeLists.txt`. It compares 17 configs / 84 blobs and reports stale tracked blobs as warnings; `--strict` turns those warnings into failures. A tampered tracked blob is detected as `FAIL: drift` (verified 2026-11-10).
- If no GPU is available, stop at L3 and say L4 was not run in the PR evidence block.
- A slice is not done until its issue slice row and task checkboxes are updated. Evidence without the tracker update is an unfinished slice.
- Test names map to `Engine/Source/{Common,Runtime}/Test/*.cpp`; `./Build.sh --Target=<Name>` validates the name and fails fast on typos.
- Run the module-specific runner: `./Build.sh --Config=Debug --Test` for Runtime and `./Build.sh --Module=Common --Config=Debug --Test` for Common. A bare `ctest` from `Engine/Source/Runtime/Build/Debug` also picks up Common tests with the Runtime `GExecutablePath`; `TestLuajit` aborts and can hang the run (CE-F13 in `docs/CORE_ENGINE_REVIEW_2026-11-09.md`).
- `Build.sh --Test` runs up to four tests in parallel and decides success by grepping each log for `100% tests passed`. Under load it can report a false failure (observed for `TestSceneGraphSimple`); rerun the named test alone and record both results until CE-F07 is fixed.
- *Observed again 2026-12-12 (CE-F07 still open):* two consecutive full Common runs aborted a different single test each time (`TestEcsCore`, then `TestEventStream`) with an empty per-test log; both pass alone at `--TestRepeatNum=2`. Treat one unrelated abort as the known parallel-runner flake, verify the named test alone, and record both. TODO: fix the `Build.sh` test runner to isolate per-test temp state or serialize the aborting tests.

`DELETED-ON-PURPOSE`: no lint or static-analysis stage is configured in this repository. Do not invent one in a PR; add it as its own issue if wanted.
