# SpatialUI 0.6 | Tensor Timeline

A working vertical slice of roadmap features **1–8**. Every visible control in the timeline app is authored as a tensor, including the clips, track bands, editable name, buttons and scrub control. The app includes no custom shaders.

## Run the demo

From the extracted Linux x86-64 package:

```sh
./linux-x86_64/timeline/SpatialTimeline
```

1. Click a clip to select it. Press **1** or click **Separate tracks** to move each track to its own Z depth. The camera tilts without changing the horizontal time axis.
2. Drag the clip sideways; the same tensor's X coordinate changes. Drag the scrub control to move the playhead across all three track tensors.
3. Press **2** or click **Rename clip**. Type to append to the caption, use Backspace to edit, and press Enter to commit or Escape to cancel. Click **Restack tracks** while editing to see the draft survive the collapse. That toolbar command retains keyboard focus.
4. **T** cycles themes; **M** toggles reduced motion; **Ctrl+Q** closes. Click the project name to edit it. Launch with `--exploded` for a direct demo of the alternate view.

It edits example data in memory; it does not import/export videos or save projects. Text entry is deliberately limited to printable ASCII with a 39-character caption cap.

## Build and integrate

Install a C++20 compiler, CMake, Ninja, glslc, GLFW, FreeType, Vulkan headers/loader and a suitable driver. Keep each packaged executable next to its font and shader directory. From source:

```sh
cd source
cmake --preset linux-tensor
cmake --build --preset linux-tensor
ctest --test-dir build/linux-tensor --output-on-failure
```

Use `spatialui_use_tensor(my_target)` in a downstream CMake app. See [the tensor scene contract](tensor-scene.md), [the prior Glass APIs](glass-toolkit.md), and [the complete roadmap](roadmap.md). The original calculator, Focus Timer and Tensor Lab remain included. The shared edit/query publication is CPU-side; all resolved geometry, picking, layer motion and rendering use Vulkan. Tests use a display or Xvfb. Cloud validation used Mesa Lavapipe, not an RTX/Arch machine.

Inter is redistributed under the SIL Open Font License; see `Inter-LICENSE.txt`.
