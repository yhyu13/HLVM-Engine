# HLVM-Engine Agent Guidelines

> One line: a UE-inspired personal C++20 game engine (memory management, RHI/Vulkan rendering, scene graph, telemetry), used to sharpen the Linux toolchain and C++20; it does not cover game-content/animation production workflows.

## Agent Workflow

### Fact priority

When documents conflict: **current code > `AGENTS.md` / `.specify/memory/constitution.md` > old long-form docs under `docs/`**. The constitution and this file are peer rule sources; if they disagree, stop and ask the user. `docs/COMPETITION_*`, `docs/PIPELINE_HEALTH_*`, `docs/OVERSEER_*` and `docs/BUILD_RESULT_*` are historical run artifacts, not specifications.

### Read first

| File | Content |
|---|---|
| `.specify/memory/constitution.md` | ratified project principles (Spec Kit) |
| `specs/<feature>/spec.md` | behaviour source for the active feature |
| `specs/<feature>/tasks.md` | task list mapped to PR slices |
| `specs/core-library-review/findings.md` | verified Common P0/P1 findings and F-01..F-05 fix slices |
| `docs/GIT_WORKFLOW.md` | issue → spec → slices → worktrees → PR → review → merge |
| `docs/REVIEW.md` | reviewer checklist and APPROVED format |
| `docs/TESTING.md` | verification levels (L1 compile / L2 behaviour / L3 full suite / L4 real GPU) |

### Hard red lines

1. Do not `commit` / `push` without an explicit user instruction. Never push to `main`, never force-push `main`, never `git stash` (it leaks across worktrees).
2. **Default base is `main`.** Before new work, run `git branch --show-current`. If it is not `main` and the user did not explicitly name a branch or worktree, STOP immediately and tell the user; do not auto-switch and do not branch off the current checkout.
3. An issue may produce **one or many PR slices**. Every slice has its own branch, its own worktree, and its own PR. State the base branch in the issue: `main` by default; `rhi2` only when the user explicitly asks for the RHI integration branch.
4. **Never close an issue.** Only the user closes issues. Update the issue at every slice boundary: branch/PR link, status, evidence, blockers, next step.
5. The PR body says `Refs #N`; never use Closes/Fixes/Resolves.
6. Evidence precedes "done": give the command, exit code, and key output line. If it was not run, say it was not verified.
7. Never commit keys, user data, `Binary/`, `Build/`, `Testing/`, `*.log`, frame dumps, absolute machine paths, or generated `CMakeLists.txt`.
8. One file, one writer. Parallel agents split by `.github/CODEOWNERS`, not by task name.

### Starting new work

1. Run `git branch --show-current`.
2. If the output is `main`, proceed.
3. If the output is not `main` and the user did not name a branch or worktree for this task: stop and say, "current checkout is `<branch>`, not `main`; confirm the branch/worktree before I start." Do not proceed on a guess.
4. After authorization: `git fetch origin && git worktree add -b <type>/<issue>-<slug> .worktrees/<type>-<issue>-<slug> origin/main`.
5. Never create a worktree from a non-`main` base unless the user explicitly names that base.

### Merge gates

Run every gate in the target-base checkout before merging. Any failure stops the merge.

1. `git fetch origin`.
2. **Clean-base gate — this is how unstaged files are checked.** In the base checkout, `git status --porcelain` must be empty, including untracked files. Any modification is a merge blocker: stop, list the dirty paths, and ask the user to commit or discard them. The agent never stashes.
3. **Conflict gate.** With a clean base:
   `git merge-tree $(git merge-base origin/<base> origin/<head>) origin/<base> origin/<head>` must contain no `changed in both` section. That command always exits 0, so grep the output; never trust the exit code.
4. **PR state gate.** With `gh`: `gh pr view <N> --json mergeable,mergeStateStatus` → `MERGEABLE` / `CLEAN`. Without `gh` (not installed on this machine as of 2026-11-01), check the PR page and verify the merge base locally.
5. **Verification gate.** The slice's verification command passes; no out-of-scope paths and no red-line content.
6. **Review gate.** An APPROVED from a reviewer who is not the author and does not share the session, including the rerun result and reviewed SHA. Any new commit / rebase / force-push after review voids the approval.

### Issue stewardship

- The agent never closes issues; only the user does.
- Update the issue more often than you report in chat: after the spec lands, when a slice starts, when a PR opens, after review, and after merge. Keep it to a short status block, not a narrative.
- One issue can have multiple PRs. Record the slice plan and merge order in the issue and mark each slice `pending / in review / merged`.
- Do not relabel, reassign, reopen, or close an issue without user instruction.

### Spec workflow (Spec Kit)

Spec Kit 1.3.2 is installed; commands are skills under `.claude/skills/speckit-*`, artifacts under `specs/` with machine-local state in `.specify/`.

1. `/speckit-constitution` — principles are ratified in `.specify/memory/constitution.md`; amend only with user approval.
2. `/speckit-specify` — write `specs/<feature>/spec.md` from the issue. Every user story must be independently testable.
3. `/speckit-clarify` (optional) → `/speckit-plan` → `/speckit-tasks`.
4. The spec/plan/tasks commit is the **first PR slice** for the issue. It must land on `main` before parallel implementation slices start.
5. Map `tasks.md` groups to PR slices. One slice = one branch + one worktree + one PR. Parallel slices must not touch the same files; if they do, serialize or re-split.
6. `/speckit-implement` per slice, then `/speckit-converge` until it reports converged.
7. Keep `spec.md`, `tasks.md`, and the issue in sync. The issue is the tracker; `spec.md` is the behaviour source.

Spec Kit does not replace the build/test evidence required by `docs/TESTING.md`. Files managed by `specify` (`.claude/skills/speckit-*`, `.specify/templates/`, `.specify/scripts/`) are generated; do not hand-edit them, customize through Spec Kit presets or project-local overrides.

### Verification baseline

- Local change: `./GenerateCMakeProjects.sh && ./Build.sh --Config=Debug --Target=<Test>`
- Behaviour change: `./Build.sh --Config=Debug --Target=<Test> --Test --TestRepeatNum=2`
- Cross-module / pre-delivery: `./Build.sh --Test` (Runtime) and `./Build.sh --Module=Common --Test` (Common)
- Render / GPU change: L4 with frame-dump or screenshot evidence (`--DumpFrames=N --DumpDir=<path>`)
- `ctest -j N` is banned (mallocator failures; see `Engine/Source/Runtime/Build.sh:254`). CI green does not mean the local build works.

Level selection rules live in `docs/TESTING.md`.

### Context discipline

- Do not read unchanged files end to end; re-read with offset/limit.
- Write full build/test output to a git-ignored log and read only the tail (≤40 lines); capture the exit code immediately.
- Run `git diff --stat` first and expand only the files under review.
- List files with `git ls-files`; locate with `grep -l`, then read.
- `docs/` holds 1800+ historical telemetry files. Never read or grep the whole directory; open only explicit filenames.

### Project-specific constraints

- `.hlsl` and its compiled `.sblob` must change in the same PR. The 76 `.sblob` files are tracked build artifacts; editing HLSL without rebuilding the blob means the change does not take effect. Verify with `python3 Scripts/check_shader_blobs.py` (17 configs, 84 blobs; requires generated Runtime `CMakeLists.txt` and `VULKAN_SDK`).
- New `Engine/Source/{Common,Runtime}/Test/*.cpp` files are registered by glob (`Common_cmake.py:287`). `git add` the file; an untracked test builds locally and disappears on a fresh clone.
- `CMakeLists.txt` is generated by PyCMake and git-ignored. Never hand-edit or commit it.
- Shader/test data lives in `Engine/Source/Runtime/Test/<TestName>_Data/`; load it through `GExecutablePath`, not the working directory.
- Render tests need a real Vulkan device. Without a GPU the change stops at L3 and the PR must say L4 was not run.
- Scripts are bash-first; on PowerShell 5.1 there is no `&&`, and long PR bodies go through `--body-file`.
- `.claude/skills/` is tracked (agent skills are project content); the rest of `.claude/` stays git-ignored. Spec Kit skills are managed by `specify` and refreshed with `specify integration upgrade claude`.

### Distillation discipline

- Do not edit this file or `.memory/` directly (except filling bootstrap placeholders). Write learned pitfalls, conventions, and facts to `.agent/inbox/<YYYY-MM-DD>-<short-name>.md` using the front matter in `.agent/inbox/README.md`.
- A human reviews the inbox periodically. Entries marked `suspected` without evidence are deleted.

### Language

Docs, code, comments, and commit messages are English. Conversation with the user may be Chinese.

---

## Build & Test Commands

```bash
./GenerateCMakeProjects.sh    # Generate CMakeLists.txt from PyCMake
./Build.sh --Test              # Runtime suite (the default module)
./Build.sh --Module=Common --Test                         # Common suite
./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test  # Single test
./Build.sh --Rebuild --Test --TestRepeatNum=2  # Rebuild + repeat
```

**Options**: `--Module=<Runtime|Common>`, `--Config=<Debug|RelWithDebInfo|Release>`, `--Target=<name>`, `--Test`, `--TestRepeatNum=N`, `--Jobs=N`, `--Clean`, `--Rebuild`, `--Verbose`, `--GraphViz`, `--GPerf`, `--DumpFrames=N`, `--DumpDir=<path>`

**WARNING**: Don't use `ctest -j N` - causes mallocator errors.

---

## Project Structure

```
HLVM-Engine/
├── Engine/Source/
│   ├── Common/              # Shared utilities
│   │   ├── Public/         # Header-only interfaces
│   │   ├── Private/        # Implementation
│   │   └── Test/           # Common tests
│   └── Runtime/            # Engine runtime
│       ├── Public/         # RHI, Window, SceneGraph
│       ├── Private/        # DeviceManagerVk, etc.
│       └── Test/           # Runtime tests
├── Binary/                 # Build outputs
├── Build/                  # CMake build dirs
└── Samples/               # Asset files
```

**Public/Private separation** (Unreal Engine pattern).

---

## Code Style

### Include Order
```cpp
#pragma once
#include "Core/String.h"           // 1. Project headers
#include "Platform/PlatformDefinition.h"

#include <atomic>                   // 2. Standard library
#include <memory>

#include <boost/container/vector.hpp>  // 3. Third-party
```

### Naming Conventions
| Element | Convention | Example |
|---------|------------|---------|
| Classes | PascalCase | `FString`, `FVulkanDevice` |
| Functions | camelCase | `GetCurrentThreadId` |
| Member vars | camelCase | `GMallocator`, `Width` |
| Macros | UPPER_CASE | `DECLARE_LOG_CATEGORY` |
| Types/Templates | PascalCase + T prefix | `TFString`, `TSmallVector<T,N>` |

### Types (from `TypeDefinition.h`)
```cpp
typedef std::uint8_t TUINT8;
typedef std::int32_t TINT32;
typedef std::uint64_t TUINT64;
typedef double TFLOAT;  // Note: double precision!
typedef std::basic_string<char8_t> FString;
using FByteBuffer = std::span<TBYTE>;
```

### Error Handling
Normal control flow must not throw: exceptions are disabled for performance.
Assertion failure is the exception boundary — `HLVM_ASSERT` / `HLVM_ENSURE` dump
the crash state and then throw `std::runtime_error` so the test harness can
report the failure. `HLVM_SEGFAULT_INLINE` is a deliberate crash path, not a
recoverable error.

```cpp
HLVM_ASSERT(condition);                    // Dev only
HLVM_ASSERT_F(condition, TXT("msg {}"), x); // Dev only with format
HLVM_ENSURE(condition);                    // Always evaluated
HLVM_LOG(LogCat, error, TXT("Error: {}"), val);
```

### Formatting
- 4 spaces indent, Allman braces (breaking), ~120 char line length
- Trailing commas in struct/class definitions, no trailing whitespace

---

## Critical Gotchas (MUST REMEMBER)

### NVRHI Rendering
1. **`constantBufferOffset` defaults to 256** - Set explicitly to 0 for GLSL binding 0:
   ```cpp
   VulkanBindingOffsets offsets;
   offsets.constantBufferOffset = 0;
   ```
2. Buffers require `isConstantBuffer=true` + `keepInitialState=true`
3. Depth clear: `ClearDepthStencilAttachment(cmd, fb, 1.0f, 0u)` NOT `ClearDepthAttachment`

### Ray-Tracing Payloads (slangc)
- **Keep RT payloads compact (<=64 bytes) with every field written+read on BOTH sides of TraceRay.** slangc compiles each entry point independently and can dead-strip payload fields an entry never uses; asymmetric stripping desyncs the raygen/closesthit payload layout and every returned value arrives as garbage (symptom: valid instance IDs/barycentrics but corrupt normals/albedos - red/black noise GI).
- Fully initialize all payload fields in raygen before `TraceRay`.
- Move bounce shading that needs the hit normal INTO closesthit instead of passing the normal through the payload.

### Area Lights vs Geometry
- **Never place an area light exactly coplanar with occluding geometry** (e.g. a ceiling-sized light at the ceiling plane). Normal-offset shadow rays then hit the coplanar geometry just inside `tMax = lightDistance - eps` and systematically self-occlude (floor black with fireflies). Drop the light slightly off the surface (e.g. y=0.99 for a unit box) - see `TestPathTraceGI_Data/CornellBox_Lights.json`.

### FNode Scene Graph
```cpp
auto& child = parentNode.AddChild<FNode>(TXT("ChildName"));
child.SetPosition(FVec3(1, 2, 3));
child.UpdateWorldTransform();  // MUST call after Set*
```
**Use `IsUpdating` flag** to prevent infinite recursion in transform propagation.

### Camera Coordinates
- Camera looks in **-Z direction** by default
- For camera to see scene at z=-39, camera must be at z > -39
- Use `MoveToAndLookAt(cameraPos, targetPos)` for orientation

### GExecutablePath
```cpp
// WRONG: Points to CWD, not executable
boost::filesystem::current_path()  // This IS GExecutablePath

// CORRECT shader path:
FString::Format(TXT("{}/../../Test/{}_Data"), *GExecutablePath, *GExecutableName);
```

### GExecutableDirectory
```cpp
// Actual directory containing the executable binary (derived from av[0])
FString::Format(TXT("{}/{}.log"), *GExecutableDirectory, *GExecutableName);
```

### GProjectRoot
```cpp
// Use GProjectRoot for paths that must work regardless of CWD
// GProjectRoot is set from compile-time HLVM_ROOT (absolute project root)
FString::Format(TXT("{}/Engine/Source/Runtime/ThirdParty/Imgui/Shader"), *GProjectRoot);
```

### MiMalloc2 Thread Cleanup
```cpp
mi::Mallocator::thread_done();  // MUST call on thread exit
```

### Logging Macros
**Available**: `HLVM_LOG`, `HLVM_CLOG`, `HLVM_CLOG_ELSE_FATAL`
**NOT available**: `HLVM_LOG_F`, `HLVM_LOGF`
```cpp
HLVM_LOG(LogMyModule, info, TXT("Value: {}"), val);
spdlog::level::critical  // correct enum, NOT 'crit'
```

### Matrix Operations
- **COPY** matrices before comparing (not reference)
- `SetFov()` modifies matrix in-place

### shared_from_this Trap
```cpp
// WRONG: Object not owned by shared_ptr
auto n = std::make_unique<Node>();
n->shared_from_this(); // CRASH!

// CORRECT: Use shared_ptr ownership
auto sp = std::make_shared<Node>();
sp->shared_from_this(); // OK
```

### TMap / phmap
```cpp
// TMap<Key, Value, Allocator> — third param is ALLOCATOR, not hash!
// For custom hash, use phmap::node_hash_map directly:
phmap::node_hash_map<FMeshCache::FMeshKey, FMeshCache::FMeshEntry, FMeshCache::FMeshKeyHash> Cache;
```

---

## Core Systems

### Logging
```cpp
DECLARE_LOG_CATEGORY(LogMyModule)
HLVM_LOG(LogMyModule, info, TXT("Message: {}"), val);
HLVM_CLOG(condition, LogMyModule, warning, TXT("Warn: {}"), msg);
```

Test executables automatically register both `FSpdlogConsoleDevice` and `FSpdlogFileDevice`. File logs are written to `{GExecutableDirectory}/{GExecutableName}.log`. On each run the previous log is rotated to `{Name}_1.log` and then `{Name}_2.log`; only the latest 3 runs are kept. There is no per-file size limit.

### Console Variables (CVar)
```cpp
AUTO_CVAR_BOOL(r_VSync, true, "Enable VSync", Saved)
AUTO_CVAR_INT(r_MaxAnisotropy, 8, "Max anisotropic filtering", Saved)
if (CVar_r_VSync) { /* ... */ }
CVar_r_VSync.SetValue(false);
```
**Flags**: `Saved` (persist to INI), `ReadOnly`, `Cheat`, `Console`

---

## Testing
```cpp
DECLARE_LOG_CATEGORY(LogTest)
RECORD(test_name, true) {
    HLVM_LOG(LogTest, info, TXT("Running..."));
    CheckCondition(value == expected);
}
```

Test locations: `Engine/Source/Common/Test/`, `Engine/Source/Runtime/Test/`

---

## ShaderMake (HLSL → SPIR-V)

ShaderMake compiles HLSL shaders to SPIR-V blobs with NVSP header.

**Key files**:
- `Engine/Source/Runtime/ShaderMakeBuild.py` - PyCMake integration
- `Test/TestName_Data/ShaderMake.cfg` - Shader compilation config
- `Test/TestName_Data/*.hlsl` - HLSL shader sources

**Config format**:
```ini
[options]
entry = vsMain
profile = vs_6_7

[reflection]
...

[make]
shader0 0 * vsMain vs vs_6_7
```

**Usage**:
```cpp
#include "ShaderMake/ShaderMakeLoader.h"
ShaderMake::FindPermutationInBlob(blob, "vsMain", &outEntry, &outSize);
```

---

### FShaderLibrary (Shader Permutations)

```cpp
#include "Renderer/Shader/ShaderLibrary.h"

// Load default permutation (no macros)
nvrhi::ShaderHandle Shader = FShaderLibrary::Get().LoadShader(
    Device, ShaderDataDir, TXT("MyShader.sblob"), nvrhi::ShaderType::Compute);

// Load with macros — permutations sorted alphabetically before lookup
TVector<FShaderMacro> Macros;
Macros.push_back({TXT("ENABLE_SSAO"), TXT("1")});
Macros.push_back({TXT("ENABLE_CONTACT_SHADOWS"), TXT("0")});
nvrhi::ShaderHandle Shader = FShaderLibrary::Get().LoadShader(
    Device, ShaderDataDir, TXT("MyShader.sblob"), nvrhi::ShaderType::Compute, Macros);

// Macro order independence: {SSAO=1,CS=0} ≡ {CS=0,SSAO=1}
// Cache key format: "ENABLE_CONTACT_SHADOWS=0 ENABLE_SSAO=1"

// Poll all cached files for modifications
TVector<FPath> Modified = FShaderLibrary::Get().PollAllCachedFiles();
```

---

### FTextureCache (GPU Texture Deduplication)

**NO LONGER a singleton** — owned by `FSceneResourceManager`, persists across scene reloads.

```cpp
// Automatic (preferred): FSceneResourceManager handles lifetime
FSceneResourceManager ResourceManager;
ResourceManager.Initialize(Device, ScenePath);
// ... use ...
ResourceManager.Shutdown(); // Scene released, CACHE PERSISTS for next Initialize()
// ... reload scene ...
ResourceManager.Initialize(Device, ScenePath); // Textures hit cache

// Destructor clears cache (true destruction only)
```

**Key rules**:
- `FTextureCache` is a regular constructable class
- `FAsyncTextureLoader` uses an active cache pointer set by `FSceneResourceManager::Initialize()`
- Cache survives `Shutdown()` — only cleared in destructor

---

### FAsyncTextureLoader (Non-Blocking Async Textures)

```cpp
#include "Renderer/Texture/AsyncTextureLoader.h"

// Begin loading (non-blocking, spawns worker threads)
FAsyncTextureLoader::BeginAsyncLoad(Device, Materials,
    {IMaterial::ETextureType::Albedo,
     IMaterial::ETextureType::Normal,
     IMaterial::ETextureType::Metallic,
     IMaterial::ETextureType::Roughness,
     IMaterial::ETextureType::AmbientOcclusion});

// Poll once per frame — returns number of textures uploaded
uint32_t Uploaded = FAsyncTextureLoader::Poll(Device);

// Check if loads are still in flight
if (FAsyncTextureLoader::HasPendingLoads()) { /* ... */ }
```

---

### FSceneResourceManager (Unified Scene Lifetime)

Replaces manual `FSceneGPUData` + `FTextureCache::Clear()` + `FAsyncTextureLoader::Poll()`.

```cpp
#include "Renderer/FSceneResourceManager.h"

FSceneResourceManager ResourceManager;
ResourceManager.Initialize(Device, ScenePath);

// Each frame:
auto DrawData = ResourceManager.BuildDrawData();
uint32_t Uploaded = ResourceManager.PollAsyncLoads();

// Cleanup (guaranteed order: scene → texture cache → device)
ResourceManager.Shutdown();
```

**Scene bounds accessors** (no need to BuildDrawData just for camera placement):
```cpp
glm::vec3 Center = ResourceManager.GetSceneCenter();
float Radius = ResourceManager.GetSceneRadius();
```

---

### GPU Profiler

```cpp
FGPUProfiler Profiler;
Profiler.Initialize(Device);

// Each frame:
Profiler.BeginFrame();
Profiler.BeginPass(CmdList, TXT("GBuffer"));
// ... render ...
Profiler.EndPass(CmdList);
Profiler.EndFrame();
```

**Timer query budget**: Default `FDeviceCreationParameters::MaxTimerQueries = 1024`. Increase if tests with many passes crash.

---

### GPU Instancing

Both `FGBufferFillPass` and `FShadowMapPass` support instanced drawing via structured buffer instance matrices + `SV_InstanceID`.

```cpp
// Build instance data (one float4x4 per instance)
nvrhi::BufferDesc InstanceBufferDesc;
InstanceBufferDesc.setByteSize(InstanceCount * sizeof(glm::mat4))
    .setStructStride(sizeof(glm::mat4))
    .setInitialState(nvrhi::ResourceStates::ShaderResource)
    .setKeepInitialState(true);
nvrhi::BufferHandle InstanceBuffer = Device->createBuffer(InstanceBufferDesc);
CmdList->writeBuffer(InstanceBuffer, Matrices.data(), InstanceCount * sizeof(glm::mat4));

// GBuffer instanced draw
FGBufferFillPass::FInstancedMeshDrawItem Item;
Item.VertexBuffer = VB;
Item.IndexBuffer = IB;
Item.InstanceBuffer = InstanceBuffer;
Item.IndexCount = 36;
Item.InstanceCount = 100;
Item.Material = /* ... */;

FGBufferFillPass::FInstancedRenderDesc Desc;
Desc.ViewConstants = /* ... */;
Desc.InstancedItems = &Item;
Desc.InstancedItemCount = 1;
GBufferPass.RenderInstanced(CmdList, Desc);

// Shadow instanced draw (same instance buffer)
FShadowMapPass::FInstancedMeshDrawItem ShadowItem;
ShadowItem.VertexBuffer = VB;
ShadowItem.IndexBuffer = IB;
ShadowItem.InstanceBuffer = InstanceBuffer;  // Reuse!
ShadowItem.IndexCount = 36;
ShadowItem.InstanceCount = 100;

FShadowMapPass::FInstancedRenderDesc ShadowDesc;
ShadowDesc.LightViewProj = /* ... */;
ShadowDesc.InstancedItems = &ShadowItem;
ShadowDesc.InstancedItemCount = 1;
ShadowPass.RenderInstanced(CmdList, ShadowDesc);
```

**Key rules**:
- Instanced shaders (`*InstancedVS.sblob`) are **optional** — if missing, the pass logs a warning and disables instancing
- The instance buffer is a `StructuredBuffer<float4>` in HLSL, indexed by `SV_InstanceID * 4` for matrix rows
- Both passes can coexist with non-instanced draws in the same frame

---

## Frame Dump (Generic Render Debugging)

Generic frame dump utility for render tests via `FRenderPassDumper` (header: `Engine/Source/Runtime/Public/Image/FRenderPassDumper.h`).

```cpp
#include "Image/FRenderPassDumper.h"

class FSponzaDeferredPass : public IRenderPass {
    FRenderPassDumper mFrameDumper;  // RAII - auto cleanup

    bool Initialize(...) {
        mFrameDumper.Initialize(NvrhiDevice, nvrhi::Format::RGBA16_FLOAT);
        mFrameDumper.SetTestName(TXT("TestSponzaDeferred"));
    }

    void Render(...) {
        // ... render to HDRTexture ...

        if (mFrameDumper.IsEnabled()) {
            mFrameDumper.BeginDump(NvrhiDevice, HDRTexture.Get(), width, height);
        }

        // ... more rendering ...

        if (mFrameDumper.IsEnabled()) {
            if (mFrameDumper.EndDump(CmdList)) {
                HLVM_LOG(LogTest, info, TXT("Dumped: frame {}"), mFrameDumper.GetCurrentFrame());
            }
            if (mFrameDumper.IsLastFrame()) {
                return;  // Skip blit on last frame
            }
        }

        // ... blit to screen ...
    }
};
```

Environment variables:

| Variable | Default | Description |
|----------|---------|-------------|
| `HLVM_DUMP_RT` | (none) | Enable frame dump when set |
| `HLVM_DUMP_FRAMES` | 4 | Number of frames to dump |
| `HLVM_DUMP_DIR` | (auto) | Output directory override |

```bash
# Direct env var (any test binary)
HLVM_DUMP_RT=1 ./Binary/.../TestSponzaDeferred
HLVM_DUMP_RT=1 HLVM_DUMP_FRAMES=8 HLVM_DUMP_DIR=/tmp ./Binary/.../TestSponzaDeferred

# Via Build.sh (sets the env vars for the test run)
./Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Test --DumpFrames=4
./Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Test --DumpFrames=2 --DumpDir=/tmp/my_dumps
```

Output goes to `Engine/Source/Runtime/Test/<TestName>_Data/` (or `--DumpDir`) with timestamped filenames. Dumps are evidence, not repository content — keep them out of git.

---

## AI-Native Loop Entry Points

Observe → act → prove → reproduce is headless Common code plus a thin Runtime
render layer (spec: `specs/ai-native-game-framework/`).

| Stage | Entry point |
|---|---|
| Determinism | `Engine/Source/Common/Public/Determinism/` (SimClock, RngStreamGraph, DeterministicScheduler, TickHash) |
| World state | `Engine/Source/Common/Public/World/` (WorldSnapshot, SnapshotDiff, ObservationDigest) |
| Telemetry + verdicts | `Engine/Source/Common/Public/Telemetry/` (EventStream, TestVerdict); `Scripts/ai_tools/capabilities.json` |
| Replay + capsule | `Engine/Source/Common/Public/Replay/` (InputReplay, ReproCapsule) |
| Patch gate / rollback | `Scripts/ai_tools/patch_gate.py`, `Scripts/ai_tools/auto_rollback.py` |
| Observe | `Engine/Source/Common/Public/Observe/` (TimelineQuery, AnomalyReport) |
| Gameplay data | `Engine/Source/Common/Public/Ecs/` (EcsWorld, Prefab); `Engine/Source/Runtime/Public/Renderer/SceneGraph/EcsNodeMirror.h` |
| Render evidence | `Engine/Source/Runtime/Public/Image/` (FPassABDiff, FRenderScorecard, FTextureReadback, FRenderEvidenceBundle) |

Dependency state: `Engine/Scripts/deps/deps_doctor.sh` (see `docs/DEPENDENCY_BRACING.md`).

## Key Files

| File | Purpose |
|------|---------|
| `Engine/Source/Runtime/Public/Renderer/SceneGraph/FNode.h` | Scene graph transform hierarchy |
| `Engine/Source/Runtime/Public/Renderer/Deferred/FGBufferFillPass.h` | GBuffer fill pass (instancing supported) |
| `Engine/Source/Runtime/Public/Renderer/Shadow/FShadowMapPass.h` | Shadow map pass (instancing supported) |
| `Engine/Source/Runtime/Public/Renderer/FSceneResourceManager.h` | Unified scene + texture lifetime |
| `Engine/Source/Runtime/Public/Renderer/Texture/TextureCache.h` | GPU texture deduplication cache |
| `Engine/Source/Runtime/Public/Renderer/Texture/AsyncTextureLoader.h` | Non-blocking async texture loading |
| `Engine/Source/Runtime/Public/Renderer/Shader/ShaderLibrary.h` | Shader blob cache with permutations |
| `Engine/Source/Runtime/Private/Renderer/DeviceManagerVk*.cpp` | NVRHI Vulkan device |
| `Engine/Source/Runtime/Test/TestSceneGraphNode.cpp` | 12 FNode/camera tests |
| `Engine/Source/Runtime/Test/TestCubeOnPlane.cpp` | NVRHI rendering example |
| `Engine/Source/Runtime/Test/TestFullDeferredShading2.cpp` | Deferred shading with GBuffer |
| `Engine/Source/Common/Public/Core/CVar/CVarMacros.h` | CVar system |
| `Engine/Source/Common/Public/Test/Test.h` | Testing framework |

---

## Build System

- **PyCMake** (`Runtime_cmake.py`) generates CMakeLists.txt
- **vcpkg** fork at `Engine/Source/Dependency/vcpkg` for dependencies
- **NVRHI**: Forked at `https://github.com/yhyu13/NVRHI.git`
- **Dependencies** (vcpkg fork at `Engine/Source/Dependency/vcpkg`): graphics (Vulkan, GLFW3, GLM), compression (zstd, Botan3), scripting (LuaJIT, sol2), profiling (Tracy, gperftools).
- `CMakeLists.txt` is generated output; regenerate with `./GenerateCMakeProjects.sh`, never edit it by hand.

---

## Pre-Flight Checklist
1. Read `AGENTS.md`, then the workflow docs in `docs/` and relevant project skills in `.claude/skills/`.
2. Build single test: `./Build.sh --Config=Debug --Target=<Test> --Test`
3. Verify compilation before proceeding; record the command and exit code.

---

## Quick Reference

### Thread Safety
```cpp
mi::Mallocator::thread_done();  // On thread exit
LOCK_GUARD(flag);               // RAII lock
```

### Parallelism
```cpp
FWorkStealThreadPool pool(8);
auto future = pool.Submit([]() { return result; });
```

### File Paths
```cpp
FString dataDir = FString::Format(
    TXT("{}/../../Test/{}_Data"), *GExecutablePath, *GExecutableName);
```
