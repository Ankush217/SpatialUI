# Tensor scene contract

## Author a tensor, not a widget

```cpp
#include <SpatialUI/Tensor/Scene.hpp>
#include <utility>
using namespace spatialui::tensor;

// Inside main(argc, argv):
Scene scene;
const auto caption = scene.text("Tensor A");
Element a;
a.at(Row::transform, 0) = 430.f;
a.at(Row::transform, 1) = 340.f;
a.at(Row::transform, 2) = 25.f;
a.at(Row::geometry, 0) = 198.f;
a.at(Row::geometry, 1) = 60.f;
a.at(Row::material, 0) = float(Material::accent);
a.at(Row::input, 0) = 17.f;
a.at(Row::content, 0) = float(caption);
const auto id = scene.add(a);
Window win({spatialui::glass::Runtime::executableDirectory(argv[0])}, std::move(scene));

while (!win.closed()) {
    if (!win.frame()) continue;
    if (const auto click = win.takeAction(); click && click->tensor == id) {
        auto e = win.authored(id);
        e.at(Row::transform, 2) = 55.f;
        e.at(Row::geometry, 0) = 240.f;
        win.write(id, e);
    }
}
```

The public element is one contiguous row-major `float32[8,8]`. The scene is a bounded stack of these tensors, each with a stable 1-based index. Text is an asset referenced by an exact integer-valued cell, not a retained label object. `Window::write` replaces the addressed tensor. There is no parallel widget-side geometry. The window also supports live tensor and caption creation and retirement, without changing retained element IDs. See [Live UI](live-ui.md).

| Row | Columns in order |
| --- | --- |
| Transform | World x, y, z, yaw, pitch, roll. Radians. |
| Geometry | Width, height, corner radius, shape (rounded rectangle or ellipse). |
| Material | Style (glass, neutral, accent, ink), opacity, tint RGB, tint fraction. |
| Input | Action code, enabled (0/1), blocks pointer (0/1), keyboard code (0 or 110–118 for 1–9). Zero action means no action. |
| Motion | Target offsets dx, dy, dz, scale, exponential response in inverse seconds, press depth. Zero response snaps. |
| Layout | X anchor, Y anchor (none/start/center/end), X padding, Y padding, arrangement Z offset and its response. On an anchored axis the transform value is an offset from the anchor. |
| Content | Caption resource ID (0 means none), font size, alignment. |
| Semantics | Group ID, tag bitmask, role. Unused lanes reserved. |

World X starts at the left and Y starts at the top in the camera's unrotated 860×720 reference view. Z approaches the viewer, and the camera is orthographic; orbiting changes where a depth plane projects. The current depth clip interval is ±1,600 view units. Positive dimensions and finite authored values are checked. The resolver allows up to 128 simultaneous elements and 128 UTF-8 captions of at most 384 bytes.

## One geometry path

A compute workgroup resolves layout and animation into a GPU frame buffer, with 32 lanes striding over the stack. Pointer picking and fragment rendering use the same ray/plane intersection and local shape distance. Overlapping tilted planes resolve depth at the tested pixel, not from draw order or the centers of the planes. Numeric depth wins; equal depth uses later tensor index. Pressing and releasing on the same eligible tensor returns that tensor's ID and action code. Noninteractive surfaces pass through unless their blocker lane is set. Keyboard activation is separate from geometric hit-testing. Ink-only captions are noninteractive.

The renderer blends the nearest two visible surfaces per pixel. This is not a general-purpose translucent compositor, camera rig, layout solver, or full Qt-like widget toolkit. The previous Glass and calculator paths are retained for compatibility; they are not silently converted to tensor-native authoring. Shader compute is Vulkan, not CUDA or Tensor Cores.

## Check the contract

The tensor regression runs the real Vulkan path and reads back frame pixels as well as action IDs. It changes a tensor's width and Z, checks that both displayed colors and clicked tensors change, verifies crossing tilted planes and camera orbit, then checks that layout and animation move the hit target. For new tests include `SpatialUI/Glass/Testing.hpp`. It supplies deterministic injected input, real windowed dispatch and a fixed timestep. This is not an OS mouse/keyboard or physical GPU performance test.

## Workflow API (0.6)

For named cells use `set(e, field::x, 405)` and `get(e, field::group)`. `Recipes.hpp` provides lightweight panel, label, button, slider and editable-field authoring. A slider handle contains tensor IDs, not a widget instance. `query` filters authored semantics such as group, role, all/any tag bits, and enabled state. `mutate` transforms its results; `apply` validates every edit, rejects duplicate IDs, and publishes the new scene through one fenced buffer upload. These operations run on the UI thread; the GPU resolves and consumes the resulting scene in the next draw/pick pair.

`arrangeDepth(query, map, response)` changes a dedicated Z offset without rewriting the original pose. Each map row supplies an application-defined group key and offset. Missing groups map to zero; an empty map collapses the selection. A separate response eases the arrangement and reduced-motion snaps it. `select`, `focused`, and `editing` are keyed by stable ID, not position or depth. Use `retainFocus` on toolbar buttons if they should act without pulling focus from an edited tensor.

`pointer()` supplies captured drag deltas in world coordinates and a local horizontal track ratio. A drag release does not emit an extra click. `beginEdit` switches the window to single-line text editing for that tensor's unique caption resource; Enter commits, Escape cancels, and Backspace edits. The draft is rendered in that tensor and remains active after a group moves. See [Studio](studio.md) for shaping, caret/range selection, the optional AT-SPI bridge and platform-specific IME support. Use an isolated UI thread; these calls do not imply concurrent edit transactions across threads.

## 0.7 extensions

The same tensor's named fields can now describe pinned coordinates, semantic zoom ranges, a parent/slot layout and drag-plane policy. Two optional viewports read the same solved tensor stack. Non-tensor camera and focus-shelf settings refuse invalid values. For examples and limitations see [spatial-views.md](spatial-views.md).

## 0.8 text, semantics and recording

Caption buffers now accept UTF-8 up to 384 bytes; text entry edits grapheme clusters. Shaping and glyph rasterization use CPU font libraries, then the Vulkan renderer draws the cached glyphs. See [Studio](studio.md) for the scoped native IME, accessibility bridge, and replay contract.
