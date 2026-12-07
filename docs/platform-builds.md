# SpatialUI platform builds

These are source builds. Presets enable the Tensor and Glass SDKs, the original
renderer, the native GPU demos including ORBIT, and the optional Quiet Pond
SVG player. Shaders, fonts and demo models are staged next to the executables.
Do not move only an executable away from its staged files.

## Debian 13 (Trixie), amd64

Install build dependencies:

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build pkg-config glslc \
  libvulkan-dev libglfw3-dev libfreetype-dev libglm-dev libpango1.0-dev \
  libfontconfig-dev libglib2.0-dev libgtk-3-dev libatspi2.0-dev \
  libgdk-pixbuf-2.0-dev libharfbuzz-dev libvulkan-memory-allocator-dev \
  libgl-dev librsvg2-dev libcairo2-dev
cmake --preset debian
cmake --build --preset debian --parallel 2
./build/debian/bin/viewport/SpatialViewport3D --model examples/assets/rig-prism.glb
```

Run `ctest --preset debian` from a graphical session with a working Vulkan
driver. For a headless machine, install `xvfb xauth mesa-vulkan-drivers` and
run `xvfb-run -a ctest --preset debian`. This uses the software Vulkan device
if there is no hardware driver. Debian 12's stock GLFW does not meet the
GLFW 3.4 requirement; this preset targets Debian 13.

## Windows 10/11 x64, MSYS2 UCRT64

Install [MSYS2](https://www.msys2.org/) and open its **UCRT64** terminal. Update
with `pacman -Syu`, reopening UCRT64 and repeating if directed. Then run:

```bash
pacman -S --needed \
  mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,pkgconf,shaderc,glfw,freetype,glm,pango,fontconfig,gdk-pixbuf2,harfbuzz,vulkan-headers,vulkan-loader,vulkan-memory-allocator,librsvg,cairo}
cmake --preset windows-ucrt64
cmake --build --preset windows-ucrt64 --parallel 2
ctest --preset windows-ucrt64
./build/windows-ucrt64/bin/viewport/SpatialViewport3D.exe --model examples/assets/rig-prism.glb
ctest --preset windows-ucrt64-gpu
```

Run from UCRT64 so the dependency DLLs on its PATH remain available. The
`windows-ucrt64` test preset runs portable model/texture/rig import checks
without a display or Vulkan device; the `windows-ucrt64-gpu` preset also
opens Vulkan windows and needs a working graphics driver. Native Windows
UI Automation and IME preedit are not implemented. The Tensor semantic
tree, shaped text, and GLFW character input remain available. AT-SPI and
GTK/X11 IME are Linux desktop integrations.

## CI and troubleshooting

The [build matrix](../.github/workflows/platform-builds.yml) builds both
profiles; Debian runs the windowed suite on Xvfb and Mesa, Windows runs the
display-free smoke tests on the native runner. Windows GPU verification
requires a separate machine with a working desktop Vulkan driver.

If CMake reports a missing `glslc` on Windows, check that you are using the
UCRT64 terminal, not the MSYS or MINGW64 environments. In either setup, Vulkan
development libraries are needed at build time, and a Vulkan-capable graphics
driver is required to actually open the GPU demos.
