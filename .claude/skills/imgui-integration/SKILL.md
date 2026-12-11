## FImgui_NVRHI Adapter Pattern

**Context**: Establish a stable ImGui integration path using the FImgui_NVRHI adapter to render ImGui UI via the HLVM-Engine NVRHI backend. Ensures fonts, draw data, and draw commands flow correctly through the Vulkan/NVRHI path.

**Code**:
```cpp
// HLVM-style usage example (conceptual)
FImgui_NVRHI ImguiAdapter;
ImguiAdapter.Init(Context.DeviceManagerVk, Context.BindingCache, Context.FontTextureCache);
ImguiAdapter.NewFrame();
ImGui::Begin("Demo");
ImGui::Text("Hello HLVM ImGui");
ImGui::End();
ImguiAdapter.Render(Context.NvrhiCommandList, Context.Framebuffer);
```

**Common Mistake**: 
- ❌ Initialize without a proper device-bound context or forget to bind fonts/textures, leading to blank draw data.
- ✅ Initialize with device context, fonts loaded via GetTexDataAsRGBA32, and proper Bindings created before first NewFrame.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestImguiVk --Test`

**Evidence**: File:Engine/Source/Runtime/Public/Renderer/ImGui/FImgui_NVRHI.h:1
```

## FImguiRenderer Input Handling

**Context**: Forward input events from the windowing system (GLFW) to ImGui so widgets respond to mouse/keyboard input.

**Code**:
```cpp
// HLVM-style input forwarding (conceptual)
auto& io = ImGui::GetIO();
io.MousePos = ImVec2(mouseX, mouseY);
io.MouseDown[0] = leftPressed;
io.MouseDown[1] = rightPressed;

io.KeysDown[GLFW_KEY_A] = (action == GLFW_PRESS && key == GLFW_KEY_A);
io.AddInputCharacter((unsigned int)c);
```

**Common Mistake**: 
- ❌ Rely on ImGui to poll window state; ImGui never receives events, so UI does not react.
- ✅ Route GLFW/OS input events into ImGui IO each frame (mouse, keyboard, text input).

**Build Verification**: `./Build.sh --Config=Debug --Target=TestImguiVk --Test`

**Evidence**: File:Engine/Source/Runtime/Private/Renderer/ImGui/ImGui_NVRHI.cpp:220

## ImGui 1.90 API Changes

**Context**: HLVM-Engine targetting ImGui 1.90 changes, specifically GetDrawData and tex data helpers for font textures.

**Code**:
```cpp
// HLVM-style API usage (1.90 features)
ImDrawData* drawData = ImGui::GetDrawData(); // Obtain latest draw data

unsigned char* texPixels = nullptr;
int texWidth = 0, texHeight = 0, bytesPerPixel = 0;
ImGuiIO& io = ImGui::GetIO();
io.Fonts->GetTexDataAsRGBA32(&texPixels, &texWidth, &texHeight, &bytesPerPixel); // font atlas
```

**Common Mistake**: 
- ❌ Assuming older API without GetDrawData or GetTexDataAsRGBA32 returns valid font atlas without migration.
- ✅ Use GetDrawData() for rendering and GetTexDataAsRGBA32 to extract font texture data for uploader bindings.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestImguiVk --Test`

**Evidence**: File:Engine/Source/Runtime/Private/Renderer/ImGui/ImGui_NVRHI.cpp:42

## GLFW to ImGui Key Conversion

**Context**: Need mapping from GLFW key codes to ImGui key map for correct keyboard interactions.

**Code**:
```cpp
// HLVM-style key mapping (conceptual)
ImGuiIO& io = ImGui::GetIO();
io.KeyMap[ImGuiKey_Tab] = GLFW_KEY_TAB;
io.KeyMap[ImGuiKey_LeftArrow] = GLFW_KEY_LEFT;
io.KeyMap[ImGuiKey_RightArrow] = GLFW_KEY_RIGHT;
io.KeyMap[ImGuiKey_UpArrow] = GLFW_KEY_UP;
io.KeyMap[ImGuiKey_DownArrow] = GLFW_KEY_DOWN;
io.KeyMap[ImGuiKey_PageUp] = GLFW_KEY_PAGE_UP;
io.KeyMap[ImGuiKey_PageDown] = GLFW_KEY_PAGE_DOWN;
io.KeyMap[ImGuiKey_Home] = GLFW_KEY_HOME;
io.KeyMap[ImGuiKey_End] = GLFW_KEY_END;
io.KeyMap[ImGuiKey_Insert] = GLFW_KEY_INSERT;
io.KeyMap[ImGuiKey_Delete] = GLFW_KEY_DELETE;
io.KeyMap[ImGuiKey_Backspace] = GLFW_KEY_BACKSPACE;
io.KeyMap[ImGuiKey_Space] = GLFW_KEY_SPACE;
```

**Common Mistake**:
- ❌ Hard-coding one-to-one GLFW->ImGui mapping and neglecting modifier keys (Ctrl/Shift/Alt) or text input handling.
- ✅ Establish a full KeyMap once during initialization and forward character inputs per frame.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestImguiVk --Test`

**Evidence**: File:Engine/Source/Runtime/Public/Renderer/ImGui/FImgui_NVRHI.h:1

## Command List Close() Requirement

**Context**: Correct lifecycle of command lists in NVRHI-based rendering requires closing command lists after recording. Not closing can lead to incomplete GPU work and resource contention.

**Code**:
```cpp
// HLVM-style command list lifecycle
Context.NvrhiCommandList->Close(); // required after recording commands for the frame
Context.NvrhiCommandList->Submit();
```

**Common Mistake**:
- ❌ Forgetting to call Close() before submitting or destroying surfaces, causing partial frames.
- ✅ Call Close() on every command list after recording and before submission/destruction.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestImguiVk --Test`

**Evidence**: File:Engine/Source/Runtime/Test/TestImguiVk.cpp:88

## Shutdown() Before Device Destruction (CRITICAL)

**Context**: The Vulkan device must be destroyed after ImGui/NVRHI resources are released to avoid vkDestroyDevice errors during teardown.

**Code**:
```cpp
// HLVM-style teardown sequence
ImguiAdapter.Shutdown(); // release fonts, pipelines, and bindings
DeviceManagerVk->Shutdown(); // or device destruction occurs after adapter shutdown
```

**Common Mistake**: 
- ❌ Destroying the device first, which leads to vkDestroyDevice errors due to leaked resources.
- ✅ Always call Shutdown() on ImGui/NVRHI adapters before tearing down the device.

**Build Verification**: `./Build.sh --Config=Debug --Target=TestImguiVk --Test`

**Evidence**: File:Engine/Source/Runtime/Private/Renderer/ImGui/ImGui_NVRHI.cpp:999

"Shutdown() before device destruction" is a CRITICAL requirement in HLVM-Engine ImGui integration. Ensure this order in all teardown paths.
