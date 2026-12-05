# Vulkan renderer foundation

The current executable owns a GLFW window and a Vulkan 1.3 renderer. It presents a clear-only frame while the timer-driven engine tick snapshots hardware input. No UI, entity behavior, layout, compute, text, or material system is implemented.

`Renderer` is a backend-neutral façade. The private Vulkan implementation owns instance, debug messenger, surface, device, VMA allocator, swapchain, image views, render pass, framebuffers, command resources, and synchronization objects. Resize and out-of-date swapchain paths recreate only swapchain-dependent resources after the device is idle.

Configure with the provided Clang preset (Vulkan SDK 1.4.357.0 and vcpkg at
`C:/vcpkg`), for example:

```powershell
cmake --preset clang-debug
cmake --build --preset clang-debug
./build/clang-debug/bin/SpatialUI.exe
```

Debug builds request `VK_LAYER_KHRONOS_validation` and install a debug-utils messenger. No RenderDoc integration code is required: the renderer uses standard Vulkan command submission and shader binaries, which RenderDoc captures directly.

The `mingw-debug` preset targets MSYS2 UCRT64 and uses CMake's MinGW Makefiles
generator with vcpkg's `x64-mingw-dynamic` triplet. Its dependencies must be
installed for that triplet before configuration.
