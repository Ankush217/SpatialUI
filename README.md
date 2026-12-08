# SpatialUI

**New to SpatialUI? Start with [RoadBook.md](RoadBook.md).** Build a one-button app with the simple SDK, then use the full Tensor API in the same app when you need it.

**Looking up a feature?** [docs.md](docs.md) is the complete SDK and API reference, with runnable examples.

**A C++20 toolkit for interfaces with depth.** Every authored UI element is
represented by a 64-value tensor. Vulkan renders those tensors and evaluates
what the pointer hits. Panels can overlap in a 3D workspace, move between depth
layers, or stay pinned to the screen like ordinary controls.

**Version 0.9.2 · Developer preview.** Start with Scroll Lab, or build the
small [click-counter app](examples/first-app/main.cpp) below. The tested SDK is
the Tensor/Glass path. Build profiles cover Arch Linux, Debian 13, and Windows
x64 with MSYS2 UCRT64. The original renderer remains available. SpatialUI is not a
Qt or GTK replacement yet. “Tensor” describes the element data model; it does
not require CUDA or use NVIDIA Tensor Cores.

## 1. Get the source

After extracting the source archive, enter its `SpatialUI` directory. If you
already cloned the repository, enter the clone instead. Run the commands in
this guide from the directory containing `CMakeLists.txt` and
`CMakePresets.json`. There is no extra `source/` directory.

## 2. Install prerequisites

Use a C++20 compiler, CMake 3.24+, Ninja, pkg-config, GLFW 3.4+, Vulkan 1.3+
**development headers and loader**, a Vulkan driver for your GPU, `glslc`,
FreeType, Pango/Fontconfig, GLib/GIO, GTK 3, and AT-SPI development files.
The tests also need a graphical session. X11 is the verified window backend.

### Arch Linux (x86-64)

```bash
sudo pacman -Syu --needed base-devel cmake ninja pkgconf git glfw \
  vulkan-headers vulkan-icd-loader shaderc freetype2 pango fontconfig \
  glib2 gtk3 at-spi2-core glm gdk-pixbuf2 vulkan-tools
```

The `-Syu` performs a normal full Arch update. Arch's [GLFW package](https://archlinux.org/packages/extra/x86_64/glfw/)
supplies the window library. [shaderc](https://archlinux.org/packages/extra/x86_64/shaderc/files/)
supplies `glslc`. The Vulkan loader is not the driver: use the driver matching
your GPU. On NVIDIA, use the appropriate driver for your kernel and its
matching userspace package. Do not replace a working graphics driver just to
build SpatialUI.

Optional: `vulkan-validation-layers` enables validation on examples that accept
`--validate`. To use the GitHub CLI on Arch, install `github-cli` with pacman.

### Debian 13 and Windows x64

See [platform build instructions](docs/platform-builds.md) for exact
prerequisites, build commands, and verification. The Windows profile uses
MSYS2 UCRT64 (not the MSYS shell or a vcpkg/MSVC build).

### Verify before building

```bash
cmake --version
ninja --version
glslc --version
pkg-config --modversion glfw3 freetype2 pangoft2 fontconfig gdk-pixbuf-2.0 gio-2.0 atspi-2 gtk+-3.0
vulkaninfo --summary
```

`vulkaninfo` should list a device. A device reported as **llvmpipe** means
software rendering. That is useful for tests, not a measure of GPU performance.

## 3. Build and run

```bash
cmake --preset linux-tensor
cmake --build --preset linux-tensor --parallel
./build/linux-tensor/bin/scroll/SpatialScrollLab
```

If compilation exhausts memory, use `--parallel 2`. The Linux preset disables
the legacy renderer and enables the current SDK and its windowed tests. A
bare `cmake -S . -B build` is not equivalent: it also enables the original
renderer, which has extra dependencies. CMake compiles GLSL to SPIR-V and
copies shaders, fonts, and font notices next to each executable. Keep those
assets beside the program. You do not need to install SpatialUI globally.

| Demo | Path below `build/linux-tensor/bin/` | Try |
| --- | --- | --- |
| Scroll Lab | `scroll/SpatialScrollLab` | Wheel over the grid; **5** toggles reduced motion, **6** compares ordinary and elastic scrolling. |
| Data Lab | `data/SpatialDataLab` | **1–3** switch table/list/tree. Sort, filter, scroll, and edit. |
| Palette Lab | `palette/SpatialPaletteLab` | Drag a swatch; **1** switches volume/slice, **2/3** change lightness, **4** pins. |
| Back Shelf | `shelf/SpatialShelfLab` | **1/2** browse depth, **3** compares two versions, **4** restacks. |
| Document | `document/SpatialDocument` | Click to edit, Enter for a new line; Ctrl+B/I/U and Ctrl+Z. |
| Timeline | `timeline/SpatialTimeline` | Add, move, rename, or remove clips. Expand and collapse tracks without losing edit focus. [Workflow](docs/timeline-0.6.md). |
| Calculator | `calculator/SpatialCalculator` | Try the calculator with a flowing Liquid body, Clear Glass keys, and a Paper equals key. |
| Studio | `studio/SpatialStudio` | Press **6** for authored vs. resolved tensors, pick reasons, and frame diagnostics. [Inspector](docs/studio.md#inspector). |
| Reveal Sidebar | `sidebar/SpatialSidebar` | Hover, pin, or dismiss a reusable sliding menu. [Live UI](docs/live-ui.md). |
| SDK Starter | `starter/SpatialStarter` | A short, clickable first app. Follow [RoadBook.md](RoadBook.md) to build it as a separate project. |
| Material Lab | `materials/SpatialMaterialLab` | Compare acrylic, paper, metal, wood, liquid, neon, hologram, and Clear Glass. Use `--wood` for four light/dark flat and textured-mesh samples. |
| Wooden Start Button | `materials/SpatialWoodButton` | Press a textured wooden mesh into a graphite mount, viewed straight from above. |
| Liquid Glass Lab | `liquid-glass/SpatialLiquidGlassLab` | Interact with the [frosted and spectral glass control board](docs/liquid-glass.md), built from native tensors. |
| Lighting Lab | `lighting/SpatialLightingLab` | Move a point light, compare UI shadows and reflections, and try opt-in `--hardware-rt`. |
| ORBIT Model Workbench | `viewport/SpatialViewport3D` | Orbit, relight, and play rigged glTF or FBX assets inside a tensor. |
| Motion Lab | `motion/SpatialMotionLab` | Move vector art and turn a liquid button into a ready-gated screen transition. |
| PRISM | `prism/SpatialPrism` | Activate the volumetric lens and retarget its orbiting glass satellites. Try `--hardware-rt` for UI ray-query effects. |
| POSTMARK | `film/SpatialVectorFilm` | Watch a 45-second vector short with timed speech bubbles. |
| The Quiet Pond | `illustration/SpatialPondFilm` | Try the [optional SVG animation player](docs/illustrated-film.md). |

## 4. Run the tests

From a Linux graphical session, with a Vulkan driver:

```bash
ctest --test-dir build/linux-tensor --output-on-failure
```

To focus on scrolling: `ctest --test-dir build/linux-tensor -R tensor_scroll_gpu --output-on-failure`.
These tests open windows, exercise the renderer, and include input and picking
checks. They are not display-free unit tests. On a machine with no desktop, an
Xvfb display plus a working Mesa Lavapipe installation can run them. The
current suite also passed on Arch Linux/X11 with an RTX 4060 Laptop GPU.
The Tensor runtime was smoke-tested with HDR10 on Wayland; this is not
a guarantee for other drivers, compositors, or physical displays.

## 5. Build your first app

The included starter builds as its own CMake project against the framework's
public API. It has three steps in the code: create a scene, author tensors
for a panel/labels/button, then run a window loop and update the caption on
each click.

```bash
cmake -S examples/first-app -B build/first-app -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/first-app --parallel
./build/first-app/FirstSpatialApp
```

Click **Count a click**. The label starts at zero and increments on each
activation. To check one click automatically:
`./build/first-app/FirstSpatialApp --smoke-test`.

For a separate project, put a checkout of this repo at
`vendor/SpatialUI/` (or change the relative path below). Copy
[`examples/first-app/main.cpp`](examples/first-app/main.cpp) next to your
project's `CMakeLists.txt`, then use:

```cmake
cmake_minimum_required(VERSION 3.24)
project(MySpatialApp LANGUAGES CXX)

set(SPATIALUI_BUILD_ENGINE OFF CACHE BOOL "Skip the legacy renderer")
set(SPATIALUI_BUILD_CALCULATOR OFF CACHE BOOL "Skip the bundled calculator")
set(SPATIALUI_BUILD_GLASS_EXAMPLES OFF CACHE BOOL "Skip extra Glass demos")
set(SPATIALUI_REGISTER_GPU_TESTS OFF CACHE BOOL "Skip bundled tests")
add_subdirectory(vendor/SpatialUI spatialui EXCLUDE_FROM_ALL)

add_executable(MySpatialApp main.cpp)
spatialui_use_tensor(MySpatialApp)
```

Run `cmake -S . -B build -G Ninja`, `cmake --build build`, then
`./build/MySpatialApp`. Use `spatialui_use_tensor()` rather than just linking
the library: the helper also stages required runtime assets. This is a source
SDK, not an installed `find_package(SpatialUI)` package.

## 6. Where to go next

- [Tensor scene and element model](docs/tensor-scene.md)
- [Smooth and elastic scrolling](docs/scrolling.md)
- [Back Shelf for depth organization](docs/back-shelf.md)
- [Color Volume and fields](docs/color-volume.md)
- [Virtualized lists, trees, and tables](docs/data-views.md)
- [Multiline text editing](docs/document.md)
- [Glass toolkit](docs/glass-toolkit.md) and [roadmap](docs/roadmap.md)

`include/SpatialUI/` is the public C++ surface, `src/` is its implementation,
`shaders/` contains GLSL source, `examples/` contains demos and the starter,
and `test/` contains regression programs. This is the framework repository;
NEXUS is a separate application and is not required to use this SDK.

## Troubleshooting

- **`libglfw.so.3` missing:** Install your distribution's GLFW runtime
  (`glfw` on Arch). Do not copy or symlink a random shared library.
- **CMake cannot find GLFW, Vulkan, or glslc:** Check the development packages
  above. If you installed a separate toolchain, add its bin directory to
  `PATH` and, if needed, pass its prefix via `CMAKE_PREFIX_PATH`. Reconfigure
  using a fresh build directory if CMake has cached the old toolchain.
- **GLFW cannot open a window:** Launch from a graphical desktop, not a bare
  TTY or a headless SSH session. If troubleshooting Wayland, try an X11 session
  to compare against the tested setup.
- **No suitable Vulkan device:** Run `vulkaninfo --summary` and check the
  correct graphics driver is present. `glslc` alone does not install a driver.
- **Shader or font file not found at launch:** Build the app target and run it
  where CMake placed it, with `spatialui-shaders/`, `Inter.ttf`, and
  `fonts/` beside it.

## GitHub and licensing

For the first push, see [Publishing to GitHub](docs/first-push.md).
SpatialUI's own code is licensed under [Apache-2.0](LICENSE). The bundled
fonts retain the SIL Open Font License 1.1. Their credits and license texts
are listed in [Third-party notices](THIRD-PARTY-NOTICES.md).

- [Clear Glass: live optics for Tensor panels and buttons](docs/clear-glass.md)
- [Tensor material library](docs/tensor-materials.md)
- [Vector drawings and ready-gated motion](docs/motion-lab.md)
- [PRISM: volumetric glass and multi-stage transitions](docs/prism.md)
- [Vector films: build and export a short](docs/vector-film.md)
- [Illustrated films: original SVG art, rigging, and export](docs/illustrated-film.md)
- [Viewport3D: import, animate, and pick 3D models inside tensor panels](docs/viewport3d.md)
- [Tensor lighting, optional hardware ray tracing, and 4K benchmarks](docs/tensor-lighting.md)
- [HDR10 output and SDR fallback](docs/hdr-output.md)
