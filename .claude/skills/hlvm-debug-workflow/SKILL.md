# HLVM Debug Workflow

**Context**: Standard debug workflow for HLVM render tests (TestRTShadowsGBuffer, TestSponzaDeferred, etc.). Covers build, shader compilation, visual debugging, and crash debugging.

---

## 1. Build System

### Always Use Build.sh
```bash
# Build single test
./Engine/Source/Runtime/Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Test

# Rebuild if needed
./Engine/Source/Runtime/Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Rebuild --Test
```

**NEVER use cmake directly** — Build.sh wraps cmake with correct paths and flags.

### Binary Location
- Output: `Engine/Source/Runtime/Binary/Debug/` or `Binary/GNULinux-x64/`
- Run from binary directory (HLVM uses CWD-relative paths for assets)

---

## 2. Shader Compilation

### Auto-Generated .sblob Files
**NEVER call ShaderMake or spirv-as directly.**

Shader compilation happens automatically via the build system. If shaders don't recompile:
- Delete the `.sblob` file to force recompilation
- ShaderMake uses timestamps and may miss changes

```bash
# Force shader recompile
rm Engine/Source/Runtime/Test/TestRTShadowsGBuffer_Data/*.sblob
./Engine/Source/Runtime/Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Rebuild --Test
```

### Shader Config
- Config files: `Test/<Name>_Data/ShaderMake.cfg`
- Entrypoint: `ShaderMake::FindPermutationInBlob(blob, "entryName", &outEntry, &outSize)`

---

## 3. Visual Debugging (Render Target Dump)

### Frame Dump Flow
1. Run test with frame dump enabled
2. Images saved to `Test/<Name>_Data/` with timestamp filenames
3. Analyze with `mmx vision` CLI

```bash
# Enable frame dump via environment
HLVM_DUMP_RT=1 HLVM_DUMP_FRAMES=4 ./Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer

# Via Build.sh
./Engine/Source/Runtime/Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Test --DumpFrames=4

# Custom output directory
HLVM_DUMP_RT=1 HLVM_DUMP_DIR=/tmp/my_dumps HLVM_DUMP_FRAMES=2 \
  ./Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer
```

### Analyze with mmx Vision CLI
**DO NOT read images directly** — use `mmx` CLI for AI-powered analysis.

```bash
# Describe a single frame
mmx vision describe --image /path/to/frame.png --prompt "Describe what you see in this render output"

# Batch analyze (script)
for f in Engine/Source/Runtime/Test/TestRTShadowsGBuffer_Data/frame*.png; do
  echo "=== $f ==="
  mmx vision describe --image "$f" --output json
done
```

---

## 4. Crash Debugging (GDB)

### Use GDB Skill
See `.claude/skills/gdb-debugging/SKILL.md` for full reference.

```bash
# Always run from binary directory
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug

# Batch debug (no interactive)
gdb -batch -ex "run" -ex "bt" -ex "bt full" -ex "thread apply all bt" \
    ./TestRTShadowsGBuffer 2>&1 | tee gdb_output.txt

# Set source path for proper backtrace
gdb -ex "dir Engine/Source/Runtime" -ex "dir Engine/Source/Common" \
    -batch -ex "run" -ex "bt" ./TestRTShadowsGBuffer
```

### Common Crash Points
| Symptom | Breakpoint |
|---------|------------|
| MiMalloc2 cleanup | `break mi::Mallocator::thread_done` |
| SIGABRT/assert | `catch signal SIGABRT` |
| Vulkan errors | `break vkEnumeratePhysicalDevices` |

---

## 5. API Boundary Rule

### DO NOT Modify NVRHI or Vulkan API Code
**If you suspect a bug in NVRHI or Vulkan — it's our code.**

- NVRHI is forked from `https://github.com/yhyu13/NVRHI.git`
- Vulkan layer is in `Private/Renderer/DeviceManagerVk*.cpp`
- Root cause is almost always: wrong binding, descriptor set, shader layout, or constant buffer offset

### Debugging NVRHI/Vulkan Issues
Instead of modifying the API:
1. Check HLSL `register(b0)` matches pipeline layout binding
2. Verify `constantBufferOffset = 0` for binding 0
3. Confirm `uRegShift` / `bRegShift` match between ShaderMake.cfg and NVRHI layout
4. Validate descriptor set topology

---

## Debug Workflow Summary

```
1. Suspect bug → use gdb skill to get backtrace
2. Visual issue → dump frames + mmx vision CLI
3. Shader issue → verify .sblob regeneration + binding layout
4. Build issue → use Build.sh --Rebuild
5. NOT NVRHI/VK bug → check our binding/shader/layout code
```

---

## Related Skills
- `vulkan-rhi` — Vulkan RHI + NVRHI integration (merged)
- `plan-critique` — plan critique + dual-agent patterns (merged)
## HLVM-Engine Testing Patterns

**Context**: Document HLVM-Engine testing patterns and CTest integration to guide contributors and ensure consistent test creation across the codebase.

## RECORD Macro Pattern

**Context**: How tests are registered and discovered at runtime for HLVM tests.

**Code**:
```cpp
// HLVM-style code example showing RECORD macro usage
#include "Test.h" // HLVM testing harness

DECLARE_LOG_CATEGORY_STATIC(LogHLVMTest, Log, All);

// Registers a test named "node_basic_lifecycle" and enables it
RECORD(node_basic_lifecycle, true)
{
    // Test steps
    // 1) Create a test node
    auto& TestCtx = HLVMGetTestContext();
    auto Node = TestCtx.CreateNode(TXT("TestNode"));
    HLVM_ENSURE(Node != nullptr);

    // 2) Basic transform
    Node->SetPosition(FVec3(1.0f, 2.0f, 3.0f));
    HLVM_ENSURE(Node->GetPosition() == FVec3(1.0f, 2.0f, 3.0f));
}
```

**Common Mistake**: 
- ❌ Forgetting to register tests (missing RECORD usage)
- ✅ Correct: Use RECORD for every test to ensure it's picked up by CTest integration

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Common/Public/Test/Test.h: RECORD macro declaration

## CTest Integration Pattern

**Context**: How HLVM patterns map to CTest and the HLVM test runner.

**Code**:
```cpp
// Example test invocation entry for CTest integration
// Tests are discovered via RECORD registrations in:
// Engine/Source/Common/Public/Test/Test.h
// and executed by CTest through the generated TestSceneGraphNode test binary.
```

**Common Mistake**: 
- ❌ Assuming tests are auto-registered by separate tooling without RECORD
- ✅ Correct: RECORD macros register tests; CTest executes the compiled test binary

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Runtime/Test/TestSceneGraphNode.cpp: sample test registration

## Test File Location & Naming Pattern

**Context**: Where to place tests and how to name them for consistency.

**Code**:
```cpp
// Example file locations and naming
// Engine/Source/Common/Test/TestMiMallocator2.cpp  (memory tests)
// Engine/Source/Runtime/Test/TestSceneGraphNode.cpp (scene graph tests)
// Engine/Source/Common/Test/TestParallel.cpp         (parallel tests)

// File-level macro usage for naming and logging
DECLARE_LOG_CATEGORY_STATIC(LogHLVM_Test, Log, All);
```

**Common Mistake**: 
- ❌ Placing tests in arbitrary folders
- ✅ Place tests under Engine/Source/Common/Test/ or Engine/Source/Runtime/Test/

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Runtime/Test/TestSceneGraphNode.cpp: test definitions

## DECLARE_LOG_CATEGORY Usage

**Context**: How logging is integrated within tests.

**Code**:
```cpp
// HLVM logging category for tests
DECLARE_LOG_CATEGORY_STATIC(LogHLVM_Test, Log, All);

HLVM_LOG(LogHLVM_Test, info, TXT("Starting test: node_basic_lifecycle"));
```

**Common Mistake**: 
- ❌ Using undefined log categories
- ✅ Define with DECLARE_LOG_CATEGORY and use HLVM_LOG

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: HLVM-Engine test patterns reference in Test.h usage

## Test Naming Conventions

**Context**: How to name tests for clarity and consistency.

**Code**:
```cpp
// Pattern: test name mirrors RECORD macro identifier
RECORD(node_basic_lifecycle, true) {
  // test body
}
```

**Common Mistake**: 
- ❌ Inconsistent or vague test names
- ✅ Use descriptive, stable identifiers that reflect behavior under test

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Common/Public/Test/Test.h: RECORD usage pattern

## References
- Engine/Source/Common/Public/Test/Test.h
- Engine/Source/Runtime/Test/TestSceneGraphNode.cpp
- Engine/Source/Common/Test/TestMiMallocator2.cpp
- Engine/Source/Common/Test/TestParallel.cpp

---

## Shared_fromThis crash

**Context**: SIGABRT crash occurs when calling shared_from_this on objects that are owned by unique_ptr. This happens when a class inherits std::enable_shared_from_this but its instances are not managed by a shared_ptr.

**Code**:
```cpp
// HLVM-style code example
class Node : public std::enable_shared_from_this<Node> {
public:
    void Foo() {
        // WRONG: called on an object not owned by a std::shared_ptr
        auto self = shared_from_this();
    }
};
int main() {
    auto n = std::make_unique<Node>(); // ownership by unique_ptr
    // cannot call shared_from_this() here
}
```
```cpp
// CORRECT pattern: ensure lifetime uses shared_ptr
class Node : public std::enable_shared_from_this<Node> {
public:
    void Foo() {
        auto self = shared_from_this(); // safe only if the object is managed by shared_ptr
    }
};
int main() {
    auto sp = std::make_shared<Node>();
    sp->Foo();
}
```

**Common Mistake**: 
- ❌ Calling shared_from_this() on an object owned by unique_ptr
- ✅ Use a shared_ptr to own the object or avoid shared_from_this() entirely

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Runtime/Public/Renderer/SceneGraph/FNode.h:11

---
## FNode IsUpdating flag

**Context**: Infinite recursion in UpdateWorldTransform() when propagating transforms through the scene graph.

**Code**:
```cpp
// HLVM-style code example
class FNode {
public:
    bool IsUpdating = false;
    void UpdateWorldTransform() {
        if (IsUpdating) return;
        IsUpdating = true;
        // Update local transform
        if (Parent) Parent->UpdateWorldTransform();
        // Propagate to children
        for (auto& child : Children) child->UpdateWorldTransform();
        IsUpdating = false;
    }
};
```

**Common Mistake**: 
- ❌ Entering UpdateWorldTransform recursively without guard
- ✅ Guard with IsUpdating to prevent re-entry

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: hlvm-engine-fnode-fix memory block - IsUpdating flag fix

---
## Matrix copy for in-place modifications

**Context**: Tests and code relied on referencing projection matrices. SetFov modifies the matrix in place, so taking a reference caused the snapshot to reflect changes unexpectedly.

**Code**:
```cpp
// HLVM-style code example
auto camera = /* obtain camera node */;
FMat4 initialProj = camera->GetProjectionMatrix(); // COPY the matrix snapshot
camera->SetFov(glm::radians(60.0f));
FMat4 afterProj = camera->GetProjectionMatrix();
```

**Common Mistake**: 
- ❌ Take a reference to the projection matrix before changes
- ✅ Copy the matrix to snapshot before applying changes

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: hlvm-engine-depth-buffer memory block - Matrix copy; TestSceneGraphNode.cpp camera_fov_aspect_changes

---
## GExecutablePath trap

**Context**: Shader data paths derived from GExecutablePath pointed to CWD rather than the executable directory, causing shader data lookups to fail.

**Code**:
```cpp
// HLVM-style code example
FString DataDir = FString::Format(TXT("{}/../../Test/{}_Data"), *GExecutablePath, *GExecutableName);
```

**Common Mistake**: 
- ❌ Resolve shader data paths from CWD
- ✅ Resolve paths from the executable directory or use a deterministic base path anchored to the executable

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: hlvm-engine-goal1-rendering memory block; Engine/Source/Runtime/Test/TestCubeOnPlane_Data path

---
## MiMalloc thread_done() warning

**Context**: MiMalloc thread cleanup requires calling thread_done() on thread exit to avoid memory leaks or corruption on thread reuse.

**Code**:
```cpp
// HLVM-style code example
mi::Mallocator::thread_done(); // must be called on thread exit
```

**Common Mistake**:
- ❌ Rely on implicit TLS cleanup
- ✅ Explicitly call thread_done() on thread exit

**Build Verification**: `./Build.sh --Config=Debug --Target=TestMiMallocator2 --Test`

**Evidence**: Engine/Source/Common/Public/Mallocator/MiMallocator2.h and MiMalloc2 test notes

---
## Binary Execution Working Directory

**Context**: When running test binaries, always cd to the parent directory of the binary. Binaries expect to find assets relative to the working directory, not the repo root.

**Code**:
```bash
# WRONG: running from repo root
cd /home/hangyu5/Documents/Gitrepo-My/HLVM-Engine
./Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer

# CORRECT: cd to binary's parent directory
cd /home/hangyu5/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug
./TestRTShadowsGBuffer
```

**Common Mistake**:
- ❌ Run binary from repo root or arbitrary directory
- ✅ Always cd to the binary's parent directory before running

**Why**: The binary uses relative paths to find _Data folders and shader assets. CWD must be the binary's parent directory.

**Evidence**: Binary paths:
- Debug: `Engine/Source/Runtime/Binary/Debug/`
- Release: `Engine/Source/Runtime/Binary/Release/`
- RelWithDebInfo: `Engine/Source/Runtime/Binary/RelWithDebInfo/`

---
## References
- hlvm-engine-fnode-fix memory block - IsUpdating flag fix
- hlvm-engine-depth-buffer memory block - Matrix copy and tests
- hlvm-engine-goal1-rendering memory block - GExecutablePath trap
- Engine/Source/Runtime/Public/Renderer/SceneGraph/FNode.h
- Engine/Source/Runtime/Test/TestSceneGraphNode.cpp
- Engine/Source/Common/Public/Mallocator/MiMallocator2.h
---

## GDB Auto-Debugging for HLVM

**Context**: Debugging HLVM test binaries (e.g., `TestRTShadowsGBuffer`) that crash on exit. Use this skill when a test fails with SIGSEGV, SIGABRT, or other exit-time crashes.

---

## Quick Start

**IMPORTANT**: Always run from the binary directory - HLVM tests use relative paths based on CWD.

```bash
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug
./TestRTShadowsGBuffer
```

Inside GDB:
```
(gdb) run
# ... wait for crash or exit ...
(gdb) bt                    # backtrace
(gdb) bt full               # full backtrace with locals
(gdb) thread apply all bt    # all threads
```

---

## HLVM-Specific GDB Commands

```bash
# Set up source path so GDB shows source code
(gdb) dir Engine/Source/Runtime
(gdb) dir Engine/Source/Common

# Break on common crash points
(gdb) break mi::Mallocator::thread_done
(gdb) break exit
(gdb) break _exit

# Catch SIGABRT (common on assert failures)
(gdb) catch signal SIGABRT

# Watch for Vulkan validation errors
(gdb) break vkEnumeratePhysicalDevices
```

---

## Common Exit Crashes

### 1. MiMalloc2 thread_done() on main thread

**Symptom**: Crash in `mi::Mallocator::thread_done()` during exit cleanup.

```bash
# Run with GDB and catch the crash
gdb -ex run -ex bt Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer 2>&1 | tee gdb_output.txt
```

**Fix**: Call `mi::Mallocator::thread_done()` before main() exits:
```cpp
int main(int argc, char** argv) {
    // ... test code ...
    mi::Mallocator::thread_done();  // Add before exit
    return 0;
}
```

### 2. Vulkan device not properly destroyed

**Symptom**: Validation errors or crash in `vkDestroyDevice`.

```bash
# Enable Vulkan validation layers
export VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation
gdb -ex run Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer
```

### 3. NVRHI resource leaks causing shutdown crash

**Symptom**: Crash during `nvrhi::Device::shutdown()` or after.

```bash
# Run with address sanitizer (if built with ASan)
gdb -ex run -ex bt Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer
```

---

## Batch Debugging (No Interactive GDB)

**IMPORTANT**: Always run from the binary directory.

```bash
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug
gdb -batch -ex "run" -ex "bt" -ex "bt full" -ex "thread apply all bt" \
    ./TestRTShadowsGBuffer 2>&1 | tee gdb_output.txt
```

---

## Post-Mortem Debugging with Core Dump

```bash
# Check for core dump
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug
ulimit -c unlimited
./TestRTShadowsGBuffer
ls -la core*

# Debug the core dump
gdb ./TestRTShadowsGBuffer core
(gdb) bt
```

---

## Useful GDB Python Scripts

```bash
# Pretty-print STL containers
(gdb) source /usr/share/gdb/auto-load/usr/lib*/libstdc++.so.*.gdb.py

# Search for heap corruption
(gdb) parange heap 0x0 0xffffffffffffffff
```

---

## Binary Search for Regression

```bash
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug
# Use gdb to bisect - run specific test section
gdb -ex "break main" -ex run ./TestRTShadowsGBuffer
(gdb) # step through initialization
(gdb) # when ready for shutdown, set breakpoint on suspected crash point
(gdb) break mi::Mallocator::thread_done
(gdb) continue
```

---

## Push Constant Debugging (RT Shadows)

**Context**: The RT Shadows GBuffer test uses push constants for ray dispatch. Compare with Donut's correct usage in `rt_shadows.cpp`:

```cpp
LightingConstants constants = {};
constants.ambientColor = float4(0.05f);
m_View.FillPlanarViewConstants(constants.view);
m_SunLight->FillLightConstants(constants.light);
m_CommandList->writeBuffer(m_ConstantBuffer, &constants, sizeof(constants));
```

**Common Issues**:
- ❌ Push constant struct size mismatch between CPU and shader
- ❌ Missing `std140` / `std430` layout alignment
- ❌ Forgetting to call `fillBuffer()` or `writeBuffer()` before dispatch

**Debug Push Constants in GDB**:
```bash
# Set breakpoint on vkCmdPushConstants
break vkCmdPushConstants
run
# Inspect push constant values being passed
info args
# Check the pipeline layout
print pipelineLayout
```

---

## Common HLVM Test Crashes

| Symptom | Likely Cause | Debug Command |
|---------|--------------|----------------|
| SIGABRT on exit | MiMalloc2 thread cleanup | `break mi::Mallocator::thread_done` |
| SIGSEGV in vk* | Vulkan device destruction | `catch signal SIGSEGV` |
| SIGSEGV in nvrhi | NVRHI resource leak | `break nvrhi::Device::destroy` |
| Exit code 134 | Assertion failure | `catch assert` or `catch SIGABRT` |
| RT shadows black | Push constant wrong | Check `LightingConstants` struct alignment |

---

## Build with Debug Symbols

Ensure the binary was built with debug symbols:

```bash
cd ~/Documents/Gitrepo-My/HLVM-Engine
./Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Test
ls -la Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer
file Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer
```

**Expected**: `ELF 64-bit LSB executable... with debug_info`

---

## Example: Debug TestRTShadowsGBuffer Exit Crash

**IMPORTANT**: Always cd to the binary directory first.

```bash
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug

# Full debug session
gdb ./TestRTShadowsGBuffer << 'EOF'
set pagination off
set confirm off
dir Engine/Source/Runtime
dir Engine/Source/Common
run
bt full
thread apply all bt
quit
EOF

# Check output
cat gdb_output.txt
```

---

## References
- `Engine/Source/Common/Public/Mallocator/MiMallocator2.h`
- `Engine/Source/Runtime/Private/Renderer/DeviceManagerVk*.cpp`
- `/home/hangyu5/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug/`
- Correct push constant usage: `/home/hangyu5/Documents/Gitrepo-Other/Graphics/framework/Donut-Samples/examples/rt_shadows/rt_shadows.cpp`

---

## HLVM-Engine Build & Test Configuration

**Context**: Document the build system and test commands for HLVM-Engine to assist developers in compiling, testing, and validating changes consistently. This pattern references the primary build workflow described in AGENTS.md and the test executables located under Engine/Source/Runtime/Test/. 

**Code**:
```bash
# Build command example
./GenerateCMakeProjects.sh
./Build.sh --Config=Debug --Target=TestCubeOnPlane --Test
```

**Common Mistake**: 
- ❌ Relying solely on IDE build/run or manual one-off commands; this breaks consistency across environments.
- ✅ Correct approach: use the centralized GenerateCMakeProjects.sh followed by Build.sh with explicit options to reproduce builds and tests.

**Test Commands Table**:
| Target | Build Command | Run Command |
|--------|----------------|-------------|
| TestCubeOnPlane | ./Build.sh --Config=Debug --Target=TestCubeOnPlane -j8 | ./Engine/Source/Runtime/Build/Debug/TestCubeOnPlane |
| TestSceneGraphNode | ./Build.sh --Config=Debug --Target=TestSceneGraphNode -j8 | ./Engine/Source/Runtime/Build/Debug/TestSceneGraphNode |
| TestImguiVk | ./Build.sh --Config=Debug --Target=TestImguiVk -j8 | ./Engine/Source/Runtime/Build/Debug/TestImguiVk |
> Note: adapt Debug/RelWithDebInfo/Release as needed for your configuration.

**CRITICAL WARNING**: Don't use ctest -j N (e.g. ctest -j 8). It can cause mallocator errors in HLVM-Engine tests.

**Evidence**: File: AGENTS.md (Build Commands section, lines ~1-60). See also Engine/Source/Runtime/Test/ for the test executables directory.

**References**:
- AGENTS.md: Build commands section (lines 1-60 approx)
- Engine/Source/Runtime/Test/ : Test executables directory
```

---

# MiniMax mmx CLI Vision Integration

## When to Use
- Need to analyze images with MiniMax VLM (vision model)
- Building Python scripts that wrap CLI tools for AI vision tasks
- Processing render frame dumps for visual debugging

## Key Learnings

### mmx CLI Vision Command
```bash
mmx vision describe --image <path-or-url> [--prompt <text>] [--output json]
```
- Supports local file paths and URLs
- Auto base64 encodes local images
- Returns JSON with `content` field for description

### MiniMax Proxy vs Direct Anthropic
- MiniMax proxy (`api.minimaxi.com/anthropic`) routes to MiniMax models only
- MiniMax models (M2.1, M2.5, M2.7) do NOT support vision
- Anthropic vision models work through direct Anthropic API (`api.anthropic.com`)
- The `mmx` CLI bypasses the proxy and uses MiniMax's native vision capability

### Python Wrapper Pattern
When wrapping `mmx` CLI in Python:
```python
import subprocess
import json

def analyze_image(image_path, prompt):
    result = subprocess.run(
        ["mmx", "vision", "describe", "--image", image_path,
         "--output", "json", "--quiet"],
        capture_output=True, text=True, timeout=120
    )
    return json.loads(result.stdout)
```

### Error Handling
- Check `result.returncode` for success
- Parse stderr for error messages
- Handle JSON parse errors separately
- Set appropriate timeouts (120s for vision)

## Related Skills
- hlvm-testing-patterns (for frame dump context)

---

# HLVM Debug Workflow

**Context**: Standard debug workflow for HLVM render tests (TestRTShadowsGBuffer, TestSponzaDeferred, etc.). Covers build, shader compilation, visual debugging, and crash debugging.

---

## 1. Build System

### Always Use Build.sh
```bash
# Build single test
./Engine/Source/Runtime/Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Test

# Rebuild if needed
./Engine/Source/Runtime/Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Rebuild --Test
```

**NEVER use cmake directly** — Build.sh wraps cmake with correct paths and flags.

### Binary Location
- Output: `Engine/Source/Runtime/Binary/Debug/` or `Binary/GNULinux-x64/`
- Run from binary directory (HLVM uses CWD-relative paths for assets)

---

## 2. Shader Compilation

### Auto-Generated .sblob Files
**NEVER call ShaderMake or spirv-as directly.**

Shader compilation happens automatically via the build system. If shaders don't recompile:
- Delete the `.sblob` file to force recompilation
- ShaderMake uses timestamps and may miss changes

```bash
# Force shader recompile
rm Engine/Source/Runtime/Test/TestRTShadowsGBuffer_Data/*.sblob
./Engine/Source/Runtime/Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Rebuild --Test
```

### Shader Config
- Config files: `Test/<Name>_Data/ShaderMake.cfg`
- Entrypoint: `ShaderMake::FindPermutationInBlob(blob, "entryName", &outEntry, &outSize)`

---

## 3. Visual Debugging (Render Target Dump)

### Frame Dump Flow
1. Run test with frame dump enabled
2. Images saved to `Test/<Name>_Data/` with timestamp filenames
3. Analyze with `mmx vision` CLI

```bash
# Enable frame dump via environment
HLVM_DUMP_RT=1 HLVM_DUMP_FRAMES=4 ./Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer

# Via Build.sh
./Engine/Source/Runtime/Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Test --DumpFrames=4

# Custom output directory
HLVM_DUMP_RT=1 HLVM_DUMP_DIR=/tmp/my_dumps HLVM_DUMP_FRAMES=2 \
  ./Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer
```

### Analyze with mmx Vision CLI
**DO NOT read images directly** — use `mmx` CLI for AI-powered analysis.

```bash
# Describe a single frame
mmx vision describe --image /path/to/frame.png --prompt "Describe what you see in this render output"

# Batch analyze (script)
for f in Engine/Source/Runtime/Test/TestRTShadowsGBuffer_Data/frame*.png; do
  echo "=== $f ==="
  mmx vision describe --image "$f" --output json
done
```

---

## 4. Crash Debugging (GDB)

### Use GDB Skill
See `.claude/skills/gdb-debugging/SKILL.md` for full reference.

```bash
# Always run from binary directory
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug

# Batch debug (no interactive)
gdb -batch -ex "run" -ex "bt" -ex "bt full" -ex "thread apply all bt" \
    ./TestRTShadowsGBuffer 2>&1 | tee gdb_output.txt

# Set source path for proper backtrace
gdb -ex "dir Engine/Source/Runtime" -ex "dir Engine/Source/Common" \
    -batch -ex "run" -ex "bt" ./TestRTShadowsGBuffer
```

### Common Crash Points
| Symptom | Breakpoint |
|---------|------------|
| MiMalloc2 cleanup | `break mi::Mallocator::thread_done` |
| SIGABRT/assert | `catch signal SIGABRT` |
| Vulkan errors | `break vkEnumeratePhysicalDevices` |

---

## 5. API Boundary Rule

### DO NOT Modify NVRHI or Vulkan API Code
**If you suspect a bug in NVRHI or Vulkan — it's our code.**

- NVRHI is forked from `https://github.com/yhyu13/NVRHI.git`
- Vulkan layer is in `Private/Renderer/DeviceManagerVk*.cpp`
- Root cause is almost always: wrong binding, descriptor set, shader layout, or constant buffer offset

### Debugging NVRHI/Vulkan Issues
Instead of modifying the API:
1. Check HLSL `register(b0)` matches pipeline layout binding
2. Verify `constantBufferOffset = 0` for binding 0
3. Confirm `uRegShift` / `bRegShift` match between ShaderMake.cfg and NVRHI layout
4. Validate descriptor set topology

---

## Debug Workflow Summary

```
1. Suspect bug → use gdb skill to get backtrace
2. Visual issue → dump frames + mmx vision CLI
3. Shader issue → verify .sblob regeneration + binding layout
4. Build issue → use Build.sh --Rebuild
5. NOT NVRHI/VK bug → check our binding/shader/layout code
```

---

## Related Skills
- `vulkan-rhi` — Vulkan RHI + NVRHI integration (merged)
- `plan-critique` — plan critique + dual-agent patterns (merged)
## HLVM-Engine Testing Patterns

**Context**: Document HLVM-Engine testing patterns and CTest integration to guide contributors and ensure consistent test creation across the codebase.

## RECORD Macro Pattern

**Context**: How tests are registered and discovered at runtime for HLVM tests.

**Code**:
```cpp
// HLVM-style code example showing RECORD macro usage
#include "Test.h" // HLVM testing harness

DECLARE_LOG_CATEGORY_STATIC(LogHLVMTest, Log, All);

// Registers a test named "node_basic_lifecycle" and enables it
RECORD(node_basic_lifecycle, true)
{
    // Test steps
    // 1) Create a test node
    auto& TestCtx = HLVMGetTestContext();
    auto Node = TestCtx.CreateNode(TXT("TestNode"));
    HLVM_ENSURE(Node != nullptr);

    // 2) Basic transform
    Node->SetPosition(FVec3(1.0f, 2.0f, 3.0f));
    HLVM_ENSURE(Node->GetPosition() == FVec3(1.0f, 2.0f, 3.0f));
}
```

**Common Mistake**: 
- ❌ Forgetting to register tests (missing RECORD usage)
- ✅ Correct: Use RECORD for every test to ensure it's picked up by CTest integration

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Common/Public/Test/Test.h: RECORD macro declaration

## CTest Integration Pattern

**Context**: How HLVM patterns map to CTest and the HLVM test runner.

**Code**:
```cpp
// Example test invocation entry for CTest integration
// Tests are discovered via RECORD registrations in:
// Engine/Source/Common/Public/Test/Test.h
// and executed by CTest through the generated TestSceneGraphNode test binary.
```

**Common Mistake**: 
- ❌ Assuming tests are auto-registered by separate tooling without RECORD
- ✅ Correct: RECORD macros register tests; CTest executes the compiled test binary

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Runtime/Test/TestSceneGraphNode.cpp: sample test registration

## Test File Location & Naming Pattern

**Context**: Where to place tests and how to name them for consistency.

**Code**:
```cpp
// Example file locations and naming
// Engine/Source/Common/Test/TestMiMallocator2.cpp  (memory tests)
// Engine/Source/Runtime/Test/TestSceneGraphNode.cpp (scene graph tests)
// Engine/Source/Common/Test/TestParallel.cpp         (parallel tests)

// File-level macro usage for naming and logging
DECLARE_LOG_CATEGORY_STATIC(LogHLVM_Test, Log, All);
```

**Common Mistake**: 
- ❌ Placing tests in arbitrary folders
- ✅ Place tests under Engine/Source/Common/Test/ or Engine/Source/Runtime/Test/

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Runtime/Test/TestSceneGraphNode.cpp: test definitions

## DECLARE_LOG_CATEGORY Usage

**Context**: How logging is integrated within tests.

**Code**:
```cpp
// HLVM logging category for tests
DECLARE_LOG_CATEGORY_STATIC(LogHLVM_Test, Log, All);

HLVM_LOG(LogHLVM_Test, info, TXT("Starting test: node_basic_lifecycle"));
```

**Common Mistake**: 
- ❌ Using undefined log categories
- ✅ Define with DECLARE_LOG_CATEGORY and use HLVM_LOG

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: HLVM-Engine test patterns reference in Test.h usage

## Test Naming Conventions

**Context**: How to name tests for clarity and consistency.

**Code**:
```cpp
// Pattern: test name mirrors RECORD macro identifier
RECORD(node_basic_lifecycle, true) {
  // test body
}
```

**Common Mistake**: 
- ❌ Inconsistent or vague test names
- ✅ Use descriptive, stable identifiers that reflect behavior under test

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Common/Public/Test/Test.h: RECORD usage pattern

## References
- Engine/Source/Common/Public/Test/Test.h
- Engine/Source/Runtime/Test/TestSceneGraphNode.cpp
- Engine/Source/Common/Test/TestMiMallocator2.cpp
- Engine/Source/Common/Test/TestParallel.cpp

---

## Shared_fromThis crash

**Context**: SIGABRT crash occurs when calling shared_from_this on objects that are owned by unique_ptr. This happens when a class inherits std::enable_shared_from_this but its instances are not managed by a shared_ptr.

**Code**:
```cpp
// HLVM-style code example
class Node : public std::enable_shared_from_this<Node> {
public:
    void Foo() {
        // WRONG: called on an object not owned by a std::shared_ptr
        auto self = shared_from_this();
    }
};
int main() {
    auto n = std::make_unique<Node>(); // ownership by unique_ptr
    // cannot call shared_from_this() here
}
```
```cpp
// CORRECT pattern: ensure lifetime uses shared_ptr
class Node : public std::enable_shared_from_this<Node> {
public:
    void Foo() {
        auto self = shared_from_this(); // safe only if the object is managed by shared_ptr
    }
};
int main() {
    auto sp = std::make_shared<Node>();
    sp->Foo();
}
```

**Common Mistake**: 
- ❌ Calling shared_from_this() on an object owned by unique_ptr
- ✅ Use a shared_ptr to own the object or avoid shared_from_this() entirely

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Runtime/Public/Renderer/SceneGraph/FNode.h:11

---
## FNode IsUpdating flag

**Context**: Infinite recursion in UpdateWorldTransform() when propagating transforms through the scene graph.

**Code**:
```cpp
// HLVM-style code example
class FNode {
public:
    bool IsUpdating = false;
    void UpdateWorldTransform() {
        if (IsUpdating) return;
        IsUpdating = true;
        // Update local transform
        if (Parent) Parent->UpdateWorldTransform();
        // Propagate to children
        for (auto& child : Children) child->UpdateWorldTransform();
        IsUpdating = false;
    }
};
```

**Common Mistake**: 
- ❌ Entering UpdateWorldTransform recursively without guard
- ✅ Guard with IsUpdating to prevent re-entry

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: hlvm-engine-fnode-fix memory block - IsUpdating flag fix

---
## Matrix copy for in-place modifications

**Context**: Tests and code relied on referencing projection matrices. SetFov modifies the matrix in place, so taking a reference caused the snapshot to reflect changes unexpectedly.

**Code**:
```cpp
// HLVM-style code example
auto camera = /* obtain camera node */;
FMat4 initialProj = camera->GetProjectionMatrix(); // COPY the matrix snapshot
camera->SetFov(glm::radians(60.0f));
FMat4 afterProj = camera->GetProjectionMatrix();
```

**Common Mistake**: 
- ❌ Take a reference to the projection matrix before changes
- ✅ Copy the matrix to snapshot before applying changes

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: hlvm-engine-depth-buffer memory block - Matrix copy; TestSceneGraphNode.cpp camera_fov_aspect_changes

---
## GExecutablePath trap

**Context**: Shader data paths derived from GExecutablePath pointed to CWD rather than the executable directory, causing shader data lookups to fail.

**Code**:
```cpp
// HLVM-style code example
FString DataDir = FString::Format(TXT("{}/../../Test/{}_Data"), *GExecutablePath, *GExecutableName);
```

**Common Mistake**: 
- ❌ Resolve shader data paths from CWD
- ✅ Resolve paths from the executable directory or use a deterministic base path anchored to the executable

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: hlvm-engine-goal1-rendering memory block; Engine/Source/Runtime/Test/TestCubeOnPlane_Data path

---
## MiMalloc thread_done() warning

**Context**: MiMalloc thread cleanup requires calling thread_done() on thread exit to avoid memory leaks or corruption on thread reuse.

**Code**:
```cpp
// HLVM-style code example
mi::Mallocator::thread_done(); // must be called on thread exit
```

**Common Mistake**:
- ❌ Rely on implicit TLS cleanup
- ✅ Explicitly call thread_done() on thread exit

**Build Verification**: `./Build.sh --Config=Debug --Target=TestMiMallocator2 --Test`

**Evidence**: Engine/Source/Common/Public/Mallocator/MiMallocator2.h and MiMalloc2 test notes

---
## Binary Execution Working Directory

**Context**: When running test binaries, always cd to the parent directory of the binary. Binaries expect to find assets relative to the working directory, not the repo root.

**Code**:
```bash
# WRONG: running from repo root
cd /home/hangyu5/Documents/Gitrepo-My/HLVM-Engine
./Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer

# CORRECT: cd to binary's parent directory
cd /home/hangyu5/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug
./TestRTShadowsGBuffer
```

**Common Mistake**:
- ❌ Run binary from repo root or arbitrary directory
- ✅ Always cd to the binary's parent directory before running

**Why**: The binary uses relative paths to find _Data folders and shader assets. CWD must be the binary's parent directory.

**Evidence**: Binary paths:
- Debug: `Engine/Source/Runtime/Binary/Debug/`
- Release: `Engine/Source/Runtime/Binary/Release/`
- RelWithDebInfo: `Engine/Source/Runtime/Binary/RelWithDebInfo/`

---
## References
- hlvm-engine-fnode-fix memory block - IsUpdating flag fix
- hlvm-engine-depth-buffer memory block - Matrix copy and tests
- hlvm-engine-goal1-rendering memory block - GExecutablePath trap
- Engine/Source/Runtime/Public/Renderer/SceneGraph/FNode.h
- Engine/Source/Runtime/Test/TestSceneGraphNode.cpp
- Engine/Source/Common/Public/Mallocator/MiMallocator2.h
---

## GDB Auto-Debugging for HLVM

**Context**: Debugging HLVM test binaries (e.g., `TestRTShadowsGBuffer`) that crash on exit. Use this skill when a test fails with SIGSEGV, SIGABRT, or other exit-time crashes.

---

## Quick Start

**IMPORTANT**: Always run from the binary directory - HLVM tests use relative paths based on CWD.

```bash
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug
./TestRTShadowsGBuffer
```

Inside GDB:
```
(gdb) run
# ... wait for crash or exit ...
(gdb) bt                    # backtrace
(gdb) bt full               # full backtrace with locals
(gdb) thread apply all bt    # all threads
```

---

## HLVM-Specific GDB Commands

```bash
# Set up source path so GDB shows source code
(gdb) dir Engine/Source/Runtime
(gdb) dir Engine/Source/Common

# Break on common crash points
(gdb) break mi::Mallocator::thread_done
(gdb) break exit
(gdb) break _exit

# Catch SIGABRT (common on assert failures)
(gdb) catch signal SIGABRT

# Watch for Vulkan validation errors
(gdb) break vkEnumeratePhysicalDevices
```

---

## Common Exit Crashes

### 1. MiMalloc2 thread_done() on main thread

**Symptom**: Crash in `mi::Mallocator::thread_done()` during exit cleanup.

```bash
# Run with GDB and catch the crash
gdb -ex run -ex bt Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer 2>&1 | tee gdb_output.txt
```

**Fix**: Call `mi::Mallocator::thread_done()` before main() exits:
```cpp
int main(int argc, char** argv) {
    // ... test code ...
    mi::Mallocator::thread_done();  // Add before exit
    return 0;
}
```

### 2. Vulkan device not properly destroyed

**Symptom**: Validation errors or crash in `vkDestroyDevice`.

```bash
# Enable Vulkan validation layers
export VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation
gdb -ex run Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer
```

### 3. NVRHI resource leaks causing shutdown crash

**Symptom**: Crash during `nvrhi::Device::shutdown()` or after.

```bash
# Run with address sanitizer (if built with ASan)
gdb -ex run -ex bt Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer
```

---

## Batch Debugging (No Interactive GDB)

**IMPORTANT**: Always run from the binary directory.

```bash
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug
gdb -batch -ex "run" -ex "bt" -ex "bt full" -ex "thread apply all bt" \
    ./TestRTShadowsGBuffer 2>&1 | tee gdb_output.txt
```

---

## Post-Mortem Debugging with Core Dump

```bash
# Check for core dump
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug
ulimit -c unlimited
./TestRTShadowsGBuffer
ls -la core*

# Debug the core dump
gdb ./TestRTShadowsGBuffer core
(gdb) bt
```

---

## Useful GDB Python Scripts

```bash
# Pretty-print STL containers
(gdb) source /usr/share/gdb/auto-load/usr/lib*/libstdc++.so.*.gdb.py

# Search for heap corruption
(gdb) parange heap 0x0 0xffffffffffffffff
```

---

## Binary Search for Regression

```bash
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug
# Use gdb to bisect - run specific test section
gdb -ex "break main" -ex run ./TestRTShadowsGBuffer
(gdb) # step through initialization
(gdb) # when ready for shutdown, set breakpoint on suspected crash point
(gdb) break mi::Mallocator::thread_done
(gdb) continue
```

---

## Push Constant Debugging (RT Shadows)

**Context**: The RT Shadows GBuffer test uses push constants for ray dispatch. Compare with Donut's correct usage in `rt_shadows.cpp`:

```cpp
LightingConstants constants = {};
constants.ambientColor = float4(0.05f);
m_View.FillPlanarViewConstants(constants.view);
m_SunLight->FillLightConstants(constants.light);
m_CommandList->writeBuffer(m_ConstantBuffer, &constants, sizeof(constants));
```

**Common Issues**:
- ❌ Push constant struct size mismatch between CPU and shader
- ❌ Missing `std140` / `std430` layout alignment
- ❌ Forgetting to call `fillBuffer()` or `writeBuffer()` before dispatch

**Debug Push Constants in GDB**:
```bash
# Set breakpoint on vkCmdPushConstants
break vkCmdPushConstants
run
# Inspect push constant values being passed
info args
# Check the pipeline layout
print pipelineLayout
```

---

## Common HLVM Test Crashes

| Symptom | Likely Cause | Debug Command |
|---------|--------------|----------------|
| SIGABRT on exit | MiMalloc2 thread cleanup | `break mi::Mallocator::thread_done` |
| SIGSEGV in vk* | Vulkan device destruction | `catch signal SIGSEGV` |
| SIGSEGV in nvrhi | NVRHI resource leak | `break nvrhi::Device::destroy` |
| Exit code 134 | Assertion failure | `catch assert` or `catch SIGABRT` |
| RT shadows black | Push constant wrong | Check `LightingConstants` struct alignment |

---

## Build with Debug Symbols

Ensure the binary was built with debug symbols:

```bash
cd ~/Documents/Gitrepo-My/HLVM-Engine
./Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Test
ls -la Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer
file Engine/Source/Runtime/Binary/Debug/TestRTShadowsGBuffer
```

**Expected**: `ELF 64-bit LSB executable... with debug_info`

---

## Example: Debug TestRTShadowsGBuffer Exit Crash

**IMPORTANT**: Always cd to the binary directory first.

```bash
cd ~/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug

# Full debug session
gdb ./TestRTShadowsGBuffer << 'EOF'
set pagination off
set confirm off
dir Engine/Source/Runtime
dir Engine/Source/Common
run
bt full
thread apply all bt
quit
EOF

# Check output
cat gdb_output.txt
```

---

## References
- `Engine/Source/Common/Public/Mallocator/MiMallocator2.h`
- `Engine/Source/Runtime/Private/Renderer/DeviceManagerVk*.cpp`
- `/home/hangyu5/Documents/Gitrepo-My/HLVM-Engine/Engine/Source/Runtime/Binary/Debug/`
- Correct push constant usage: `/home/hangyu5/Documents/Gitrepo-Other/Graphics/framework/Donut-Samples/examples/rt_shadows/rt_shadows.cpp`

---

## HLVM-Engine Build & Test Configuration

**Context**: Document the build system and test commands for HLVM-Engine to assist developers in compiling, testing, and validating changes consistently. This pattern references the primary build workflow described in AGENTS.md and the test executables located under Engine/Source/Runtime/Test/. 

**Code**:
```bash
# Build command example
./GenerateCMakeProjects.sh
./Build.sh --Config=Debug --Target=TestCubeOnPlane --Test
```

**Common Mistake**: 
- ❌ Relying solely on IDE build/run or manual one-off commands; this breaks consistency across environments.
- ✅ Correct approach: use the centralized GenerateCMakeProjects.sh followed by Build.sh with explicit options to reproduce builds and tests.

**Test Commands Table**:
| Target | Build Command | Run Command |
|--------|----------------|-------------|
| TestCubeOnPlane | ./Build.sh --Config=Debug --Target=TestCubeOnPlane -j8 | ./Engine/Source/Runtime/Build/Debug/TestCubeOnPlane |
| TestSceneGraphNode | ./Build.sh --Config=Debug --Target=TestSceneGraphNode -j8 | ./Engine/Source/Runtime/Build/Debug/TestSceneGraphNode |
| TestImguiVk | ./Build.sh --Config=Debug --Target=TestImguiVk -j8 | ./Engine/Source/Runtime/Build/Debug/TestImguiVk |
> Note: adapt Debug/RelWithDebInfo/Release as needed for your configuration.

**CRITICAL WARNING**: Don't use ctest -j N (e.g. ctest -j 8). It can cause mallocator errors in HLVM-Engine tests.

**Evidence**: File: AGENTS.md (Build Commands section, lines ~1-60). See also Engine/Source/Runtime/Test/ for the test executables directory.

**References**:
- AGENTS.md: Build commands section (lines 1-60 approx)
- Engine/Source/Runtime/Test/ : Test executables directory
```

---

# MiniMax mmx CLI Vision Integration

## When to Use
- Need to analyze images with MiniMax VLM (vision model)
- Building Python scripts that wrap CLI tools for AI vision tasks
- Processing render frame dumps for visual debugging

## Key Learnings

### mmx CLI Vision Command
```bash
mmx vision describe --image <path-or-url> [--prompt <text>] [--output json]
```
- Supports local file paths and URLs
- Auto base64 encodes local images
- Returns JSON with `content` field for description

### MiniMax Proxy vs Direct Anthropic
- MiniMax proxy (`api.minimaxi.com/anthropic`) routes to MiniMax models only
- MiniMax models (M2.1, M2.5, M2.7) do NOT support vision
- Anthropic vision models work through direct Anthropic API (`api.anthropic.com`)
- The `mmx` CLI bypasses the proxy and uses MiniMax's native vision capability

### Python Wrapper Pattern
When wrapping `mmx` CLI in Python:
```python
import subprocess
import json

def analyze_image(image_path, prompt):
    result = subprocess.run(
        ["mmx", "vision", "describe", "--image", image_path,
         "--output", "json", "--quiet"],
        capture_output=True, text=True, timeout=120
    )
    return json.loads(result.stdout)
```

### Error Handling
- Check `result.returncode` for success
- Parse stderr for error messages
- Handle JSON parse errors separately
- Set appropriate timeouts (120s for vision)

## Related Skills
- hlvm-testing-patterns (for frame dump context)

---

# Additional Debug Workflow Learnings (from Vibe_Coding sessions)

## Frame Dump Path Issue

**Symptom**: Frame dump fails silently, no PNG files created.

**Root Cause**: `GExecutablePath` is `boost::filesystem::current_path()` (CWD), not the executable directory. Running from `Binary/Debug/` causes path doubling like `Binary/Debug/Engine/Source/Runtime/Test/..._Data/` which doesn't exist.

**Fix**:
```bash
# Always use HLVM_DUMP_DIR for reliable output location
HLVM_DUMP_RT=1 HLVM_DUMP_FRAMES=2 HLVM_DUMP_DIR=/tmp/my_dumps ./TestRTShadowsGBuffer
```

**Prevention**: Never rely on the default dump path when running from outside the project root.

---

## Shader Debugging Pattern (Isolation Strategy)

When a render test produces black / wrong colors, use this 3-step isolation:

### Step 1: Verify Shader Executes
Write an unconditional solid color at the very end of the shader:
```hlsl
u_HDROutput[pixelCoord] = float4(1.0f, 0.5f, 0.0f, 1.0f); // ORANGE
```
- If frame dump shows ORANGE → shader executes, problem is upstream data.
- If still BLACK → shader isn't reached, check dispatch size / binding set / pipeline.

### Step 2: Verify Data Validity (Conditional Colors)
```hlsl
if (diffuseData.r > 0.0f)
    u_HDROutput[pixelCoord] = float4(1.0f, 0.0f, 0.0f, 1.0f);  // RED = data OK
else
    u_HDROutput[pixelCoord] = float4(0.0f, 1.0f, 0.0f, 1.0f);  // GREEN = data ZERO
```

### Step 3: Verify Camera / Geometry
Log camera position and a sample vertex NDC:
```cpp
HLVM_LOG(LogTest, info, TXT("Camera: pos={},{},{}"), CamPos.x, CamPos.y, CamPos.z);
HLVM_LOG(LogTest, info, TXT("FirstVert NDC: x={}, y={}, z={}"), NDC.x, NDC.y, NDC.z);
```
- NDC should be in [-1, 1] range for visible geometry.

**Evidence**: `Vibe_Coding/21_SponzaLoading/LEARNING.md` — used this strategy to isolate GBuffer black-output bug.

---

## NVRHI Single Command List Pattern (MRT State Transitions)

**Symptom**: GBuffer textures render correctly but lighting shader reads all zeros (black). `waitForIdle()` between two command lists does NOT fix it.

**Root Cause**: When GBuffer textures are created as `isRenderTarget=true` and bound as MRT framebuffer attachments, the `RenderTarget → ShaderResource` state transition does not properly flush GPU caches when crossing command list boundaries.

**Fix**: Combine GBuffer pass, state transitions, and lighting pass into a **single** command list:
```cpp
CmdList = NvrhiDevice->createCommandList();
CmdList->open();

// 1. GBuffer pass
CmdList->setGraphicsState(State);
CmdList->drawIndexed(DrawArgs);

// 2. Transition IN THE SAME command list
CmdList->setTextureState(GBufferDiffuseTexture, nvrhi::AllSubresources, nvrhi::ResourceStates::ShaderResource);
// ... other transitions ...

// 3. Lighting pass
CmdList->setComputeState(ComputeState);
CmdList->dispatch(DispatchX, DispatchY, 1);

CmdList->close();
NvrhiDevice->executeCommandList(CmdList);
```

**Prevention**: Never split MRT render → texture transition → compute read across multiple `executeCommandList()` calls.

**Evidence**: `Vibe_Coding/21_SponzaLoading/LEARNING.md` — root cause and fix documented.

---

## Frame Dump Format Mismatch

**Symptom**: Crash in `FRenderPassDumper::ReadbackAndSave()` at pixel copy loop, or garbled PNG output.

**Root Cause**: `ReadbackAndSave()` always interprets mapped memory as `float*` (4 bytes/component). If the texture is `RGBA16_FLOAT` (2 bytes/component), row pitch and pixel stride mismatch.

**Fix**: Use `RGBA32_FLOAT` for any texture that will be read back:
```cpp
Desc.format = nvrhi::Format::RGBA32_FLOAT; // NOT RGBA16_FLOAT
Desc.isUAV = true;
```

**Prevention**: Match C++ readback code to the actual texture format byte size.

**Evidence**: `Vibe_Coding/20_RT_Shadow/02_Plans/phase5_image_dump_workflow.md`

---

## Pixel Inspection with Python (Quantitative Analysis)

When `mmx vision` is too slow or you need exact color statistics:
```python
from PIL import Image
from collections import Counter

img = Image.open('frame.png')
pixels = list(img.getdata())
unique = set(pixels)
print(f'Image: {img.size}, unique colors: {len(unique)}')

# Top colors tell you if output is solid (shader not running)
# or varied (shader running but maybe wrong)
counts = Counter(pixels)
for color, count in counts.most_common(10):
    pct = 100 * count / len(pixels)
    print(f'  {color}: {count} ({pct:.1f}%)')
```

**Use case**: A solid dark color `(61, 57, 51)` across 100% of pixels means `ambient * albedo` only — diffuse lighting and shadows are not contributing.

**Evidence**: `Vibe_Coding/20_RT_Shadow/learning_rtshadow_debugging.md`

---

## Dangling Reference from Return-by-Value

**Symptom**: Intermittent crash inside NVRHI address range (`0x00007ff7...`) during `drawIndexed()`.

**Root Cause**: Scene query returns `TVector<TSharedPtr<FStaticMeshNode>>` **by value**. Storing a reference to an element creates a dangling reference when the temporary vector is destroyed.

**WRONG**:
```cpp
auto& Mesh = Scene->GetAllStaticMesh()[0];  // DANGLING!
uint32_t IndexCount = Mesh->GetIndices().size();
```

**CORRECT**:
```cpp
auto Meshes = Scene->GetAllStaticMesh();
auto Mesh = Meshes[0];  // copy shared_ptr
uint32_t IndexCount = static_cast<uint32_t>(Mesh->GetIndices().size());
// OR store as member: shared_ptr<FStaticMeshNode> SponzaMesh;
```

**Prevention**: Never store `auto&` from a function that returns by value. Always copy the shared_ptr.

**Evidence**: `Vibe_Coding/20_RT_Shadow/claude_plan/phase1_debugging_session.md`

---

## TraceRay Parameter Order (NVRHI / DXR)

**Symptom**: Shadow rays always report `inShadow=1` (all geometry in shadow) or always miss.

**Root Cause**: Wrong parameter order in `TraceRay()` call. The `MissShaderIndex` was swapped with `GeometryOffset`.

**Correct NVRHI order**:
```hlsl
TraceRay(
    SceneBVH,                           // 1. AccelerationStructure
    RAY_FLAG_CULL_BACK_FACING_TRIANGLES,// 2. RayFlags
    0xFF,                               // 3. InstanceInclusionMask
    0,                                  // 4. RayContributionToHitGroupIndex
    1,                                  // 5. MultiplierForGeometryContributionToHitGroupIndex
    0,                                  // 6. MissShaderIndex ← shadow miss is usually index 0
    shadowRay,                          // 7. RayDesc
    shadowPayload                       // 8. Payload
);
```

**Prevention**: Always verify miss shader index matches the shader table layout. Primary miss at index 0, shadow miss at index 1 (if using separate miss shaders).

**Evidence**: `Vibe_Coding/20_RT_Shadow/learning_rtshadow_debugging.md` — `bug-049` fix.

---

## Shadow Ray Precision & `VK_ERROR_DEVICE_LOST`

**Symptom**: GPU crash with `VK_ERROR_DEVICE_LOST`. No validation error precedes it.

**Root Cause**: Reconstructing shadow-ray origin from hit distance using `worldPos = rayOrigin + rayDir * hitT` accumulates FP precision errors. The origin drifts behind the surface, causing the GPU/driver to fault.

**Fix**:
```hlsl
float3 worldPos = payload.rayOrigin + payload.rayDir * payload.hitT;
float3 shadowDir = normalize(g_Lighting.LightDir.xyz);

RayDesc shadowRay;
shadowRay.Origin = worldPos + shadowDir * 0.01;  // Bias along light dir
shadowRay.Direction = shadowDir;
shadowRay.TMin = 0.01;
shadowRay.TMax = 100.0;
```

**Also required**:
- Add `rayType` field to payload (`0=primary, 1=shadow`) to prevent infinite recursion.
- Use `RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH` for shadow rays.
- Shadow result logic: `payload.inShadow = !shadowPayload.missed;`

**Evidence**: `.wolf/buglog.json` bug-047 and bug-049.

---

## Push Constants for Ray Tracing (Avoid Binding Collisions)

**Symptom**: Validation error "binding collision" when adding `cbuffer` alongside `register(t0)` in RT shaders.

**Fix**: Use HLSL `[[vk::push_constant]]` instead of constant buffers:
```hlsl
[[vk::push_constant]]
cbuffer CameraConstants {
    float4 CameraPos;
    float4 CameraRight;
    float4 CameraUp;
    float4 LightDir;
};
```

**C++ layout**:
```cpp
RayTracingLayoutDesc.bindings = {
    nvrhi::BindingLayoutItem::PushConstants(0, sizeof(float) * 16),
    nvrhi::BindingLayoutItem::RayTracingAccelStruct(0),
    nvrhi::BindingLayoutItem::Texture_UAV(1)
};
```

**Rule**: `setPushConstants()` must be called **AFTER** `setRayTracingState()`.

**Evidence**: `Vibe_Coding/20_RT_Shadow/03_Learnings/learning.md`

---

## Light Direction Semantics

**Symptom**: Geometry renders flat/ambient-only even though light should hit it.

**Root Cause**: LightDir semantics are inconsistent between C++ and shader.
- C++: `LightDir` should be the direction **TOWARD** the light source.
- Shader: negates it to get the direction **FROM** which light arrives.

**Example**:
```cpp
// Sun is above the scene (light comes DOWN)
// C++: direction TOWARD sun = UP = (0, 1, 0)  ← WRONG for this convention
// C++: direction TOWARD sun = DOWN = (0, -1, 0) ← CORRECT
```

**Shader**:
```hlsl
float3 lightDir = normalize(-g_Lighting.LightDir.xyz); // light arrival direction
float NdotL = max(dot(normal, lightDir), 0.0);
```

**Evidence**: `Vibe_Coding/20_RT_Shadow/03_Learnings/learning.md` — Phase 4 fix.

---

## Scene Scale / TLAS Transform Consistency

**Symptom**: All rays miss geometry (blue sky only) even though camera looks at the scene.

**Root Cause**: TLAS instance transform has a scale factor (e.g., `0.01x`) but ray calculations assume full-size geometry. Sponza bounds shrink from ~78 units wide to ~0.78 units wide; rays shoot past the tiny geometry.

**Fix**:
```cpp
// WRONG: glm::scale(glm::mat4(1.0f), glm::vec3(0.01f));
// CORRECT: identity transform
 glm::mat4 MeshTransform = glm::mat4(1.0f);
```

**Diagnostic Steps** (when rays miss):
1. Step 0: Verify TraceRay is reached (write a solid color before the call).
2. Step 1: Verify ray direction is correct (UV gradient).
3. Step 2: Verify camera data is readable (blue-ish tint).
4. Step 3: Test ray toward known position — RED = hit, BLUE = miss.

**Evidence**: `Vibe_Coding/20_RT_Shadow/03_Learnings/learning.md` — Phase 3.

---

## Debug Gradient Fallback Trap

**Symptom**: Blue-to-red gradient across the entire screen even though geometry should cover only part of it.

**Root Cause**: Shader has a debug gradient fallback triggered by a condition like `length(albedo) < 0.001`. When the scene is tiny (e.g., 0.01 scale) or albedo is near-black, the fallback colors the entire screen.

**Fix**: Remove debug fallbacks entirely, or use distinct colors (magenta, cyan) that don't resemble expected output.

**Evidence**: `.wolf/cerebrum.md` — "Debug gradient fallback in shaders masks real output."

---

## Shader / C++ Version Mismatch Detection

**Symptom**: Test crashes or renders garbage after restoring an older shader from git history.

**Root Cause**: C++ code is from commit A (e.g., provides 32 floats + GBuffer textures) while shader is from commit B (expects 16 floats, no GBuffer). Push constant size and binding set layout mismatch.

**Fix**: Always verify the shader's expected constants match the C++ side:
| Commit | Push Constant Size | Bindings |
|--------|-------------------|----------|
| 00817b3 | 16 floats (Camera + Light) | TLAS + UAV only |
| ce1114c | 32 floats (+ InvViewProj) | TLAS + 5 GBuffer SRVs + UAV |

**Prevention**: When cherry-picking or reverting shaders, check the matching C++ commit too.

**Evidence**: `Vibe_Coding/20_RT_Shadow/learning_rtshadow_debugging.md`

---

## ShaderMake May Not Detect Changes

**Symptom**: HLSL changes don't appear in output even after rebuild.

**Fix**: Delete `.sblob` files to force recompile:
```bash
rm -f Engine/Source/Runtime/Test/TestRTShadowsGBuffer_Data/*.sblob
./Engine/Source/Runtime/Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Rebuild
```

**Verification**: Check compiled `.sblob` size/timestamp changes after editing HLSL source.

**Evidence**: `.wolf/cerebrum.md`

---

## Validation-Error-First vs Device-Lost-First

**Strategy**: When debugging rendering issues, always enable validation layers first:
```bash
export VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation
./TestRTShadowsGBuffer
```

- If validation errors appear → fix them first; they often explain the visual artifact.
- If `VK_ERROR_DEVICE_LOST` appears with NO validation errors → suspect FP precision, infinite recursion, or out-of-bounds access in shaders.

**Evidence**: `Vibe_Coding/20_RT_Shadow/03_Learnings/learning.md` — Phase 2 notes.

---

## References
- `Vibe_Coding/20_RT_Shadow/03_Learnings/learning.md`
- `Vibe_Coding/20_RT_Shadow/learning_rtshadow_debugging.md`
- `Vibe_Coding/20_RT_Shadow/02_Plans/phase5_image_dump_workflow.md`
- `Vibe_Coding/20_RT_Shadow/claude_plan/phase1_debugging_session.md`
- `Vibe_Coding/20_RT_Shadow/claude_plan/learning_ShaderInvestigation.md`
- `Vibe_Coding/21_SponzaLoading/LEARNING.md`
- `Vibe_Coding/21_SponzaLoading/debug_notes.md`
- `.wolf/buglog.json`
- `.wolf/cerebrum.md`

---
