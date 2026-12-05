# Shared Vulkan UI tests

Link the same toolkit as the app, include `SpatialUI/Glass/Testing.hpp`, and use the window's actual GPU interaction outputs:

```cpp
glass::testing::step(window);                     // GPU dispatch + render + present
glass::testing::click(window, 430, 390);          // click in logical scene coordinates
glass::testing::expect(window.takeAction() == 1, "The front button activates");
```

`step` uses a fixed 1/60-second simulation delta by default. For longer steps use an explicit `Input::delta` (capped at 100 ms per tick) and repeat. The optional injected pointer/input uses the same compute path as native input and is not an OS input test. A test can also inspect `interaction()`, `emphasis(NodeId)`, or `themeWeight(Theme)`. An action is consumable once per completed frame; read it immediately after the frame that produces it. Call these APIs on the window-owning UI thread.

For a downstream test target, call `enable_testing()` then use `spatialui_add_glass_test(my_glass_test my_glass_test.cpp)`. Optional extra arguments go to the test process. The helper stages the real shaders and font and registers the executable with CTest.

For visual regression baselines, pass a .ppm output path to `Window::frame` at a known simulation state. Use a supported swapchain format/transfer operation and keep tolerances across drivers. Focus Timer also supports `--reduce-motion --frames 12 --capture focus.ppm` to capture a reference. A desktop session or Xvfb plus a Vulkan driver is required; the suite includes no browser.
