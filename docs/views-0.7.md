# SpatialUI 0.7 | Spatial Views & Arrangements

Implements roadmap **9–17** on the tensor-native API. The same scene is used in **Layer Workbench** and **Tensor Timeline**, with no app-specific shaders. Feature scope, staging and regressions are described in [spatial-views.md](spatial-views.md). The [full roadmap](roadmap.md) remains the planning reference.

## Run

From the extracted Linux x86-64 release folder:

```sh
./linux-x86_64/workbench/SpatialWorkbench
./linux-x86_64/timeline/SpatialTimeline
```

**Layer Workbench**:

- Click the overlapping layers to select the frontmost one, or hover and press **U** to cycle the ones underneath. Drag a layer along its locked XY plane.
- **1** brings the selected group to a focus shelf. **2** slices the near layers away. **3** zooms to reveal depth labels. **4** shows a second camera of the same scene. **5** switches between two named layouts. Press **5** again mid-motion to retarget it.
- The command bar is screen-pinned and resizes as a row of controls. It remains accessible independently of the camera or cutaway. The workbench starts in one view; `--split --zoom` previews both lenses and detail.

**Tensor Timeline**: **1** separates/restacks tracks; **2** renames a clip; **3–7** add shelf, cutaway, detail, dual view and compact arrangement. **U** cycles overlapping targets. Drag clips and scrub as in 0.6. Both apps support **T** theme, **M** reduced motion, and Ctrl+Q to close.

The ELF binaries use the system Vulkan driver, loader, GLFW, and FreeType. Keep font and shader assets beside each executable. Calculator, Focus Timer and Tensor Lab are included for regression and compatibility.

## Build/test

Requires CMake, Ninja, C++20 compiler, glslc, GLFW, FreeType, Vulkan headers/loader and a Vulkan driver.

```sh
cd source
cmake --preset linux-tensor
cmake --build --preset linux-tensor
ctest --test-dir build/linux-tensor --output-on-failure
./build/linux-tensor/bin/SpatialViewsTest/SpatialViewsTest --validate
```

Requires a graphical display or Xvfb; the last command also requires the installed Khronos Vulkan validation layer. Use `spatialui_use_tensor(target)` to build an independent consumer with the public tensor API. Cloud verification used Mesa Lavapipe/X11, not physical NVIDIA hardware, native Arch or Wayland. See [tensor-scene.md](tensor-scene.md) and [the prior Glass API](glass-toolkit.md).

Inter is redistributed under the SIL Open Font License; see `Inter-LICENSE.txt`.
