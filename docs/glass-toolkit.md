# SpatialUI Glass Toolkit 0.4

A reusable native GPU interface layer and two sample apps:

- **Liquid Glass Calculator** uses the shared Vulkan window/runtime, glass shaders, type rendering, themes, animations, and hit-testing. Only its calculator-specific layout and GPU arithmetic remain specialized.
- **Focus Timer** uses the public C++ scene API, with no app-specific GLSL. Start, pause, reset, and add five minutes. Theme swatches, material appearance, pointer behavior, keyboard focus, and animation all come from the toolkit.

## Run the included Linux x86-64 apps

From the extracted release folder:

```sh
./linux-x86_64/calculator/SpatialCalculator
./linux-x86_64/focus/SpatialFocus
```

Keep each app's `Inter.ttf` and `spatialui-shaders/` beside its executable. These dynamically linked programs need GLFW, FreeType, the Vulkan loader, and a Vulkan graphics driver with a present-capable graphics/compute queue. The calculator also needs shaderFloat64 for its arithmetic. The standard toolkit and Focus Timer do not.

**T** cycles themes (or click the swatches), **M** toggles reduced motion, and **Ctrl+Q** closes either window. Focus Timer additionally supports **Tab**, **Shift+Tab**, **Enter/Space**, and shortcuts **1–3**.

## Build the toolkit and samples

On Arch, use a C++20 compiler, CMake, Ninja, GLFW, Vulkan headers/loader, shaderc (`glslc`) and FreeType. With those available:

```sh
cd source
cmake --preset linux-glass
cmake --build --preset linux-glass
ctest --test-dir build/linux-glass --output-on-failure
```

Tests open a Vulkan window. To explicitly enable the Khronos validation layer (when installed):

```sh
./build/linux-glass/bin/SpatialGlassTest/SpatialGlassTest --validate
./build/linux-glass/bin/calculator/SpatialCalculator --validate --self-test
```

Use `SPATIALUI_BUILD_ENGINE=ON` with the original dependencies if you also need the original renderer demos.

## Add Glass to another app

```cmake
set(SPATIALUI_BUILD_ENGINE OFF CACHE BOOL "")
set(SPATIALUI_BUILD_CALCULATOR OFF CACHE BOOL "")
set(SPATIALUI_BUILD_GLASS_EXAMPLES OFF CACHE BOOL "")
add_subdirectory(SpatialUI)
add_executable(my_app main.cpp)
spatialui_use_glass(my_app)
```

The helper links `SpatialUI::Glass` and stages the standard shaders and typeface. A minimal app:

```cpp
#include <SpatialUI/Glass/Scene.hpp>
#include <utility>
using namespace spatialui::glass;
int main(int argc, char** argv) {
    Scene ui;
    ui.panel({228, 78, 404, 585});
    auto message = ui.label({430, 285}, "Hello, glass.", 34, Tone::normal, Align::center);
    ui.button({300, 360, 260, 64}, "Try it", 1, Key::one, Tone::primary);
    Window window({Runtime::executableDirectory(argv[0]), "My Glass app"}, std::move(ui));
    while (!window.closed()) {
        if (window.frame() && window.takeAction() == 1)
            window.setText(message, "That was a GPU click.");
    }
}
```

Coordinates are top-left-based logical units on the 860×720 canvas; smaller windows crop the decorative outer backdrop before shrinking the interface. Draw order follows insertion order. Pointer hits search front to back and skip disabled buttons. Only a press and release on the same rounded button emits an action.

The GPU handles scene composition, type drawing, animation, focus bookkeeping, hit-testing, and theme interpolation. The CPU owns the OS window, input ingestion, glyph rasterization at startup, and app-specific business logic. Glass refracts the internal procedural scene, not the desktop behind the window. Current scope: up to 48 panel/label/button nodes per window, ASCII text up to 39 characters per node, and no general layout solver, accessibility-tree integration, or Unicode shaping in this toolkit path. See [the shared test guide](glass-testing.md).

Inter is redistributed under the SIL Open Font License; see `Inter-LICENSE.txt`.
