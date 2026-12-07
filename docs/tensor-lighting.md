# Tensor scene lighting and ray tracing

Lighting Lab uses the normal Tensor UI renderer, not Viewport3D or an
application-specific shader. A point light shines on a UI surface, a raised
disk casts a shadow onto the interface, and a tilted metal tensor reflects a
card that is not under that screen pixel.

```cpp
using namespace spatialui::tensor;
Options options;
options.rayTracing = RayTracing::sceneControlled;
options.sceneRayTracing = true;
Scene scene(options);
spatialui::glass::Config config;
config.assets = spatialui::glass::Runtime::executableDirectory(argv[0]);
config.uiHardwareRayTracing = true;  // Optional: default is false.
const auto light = scene.addLight({330, 276, 225, {1, .79f, .55f}, 3, 430, true});

// An authored Element. Defaults receive direct light unless pinned.
set(caster, field::lighting, rayGeometry);         // casts shadows and appears in reflections
set(mirror, field::lighting, rayMirror);           // can receive reflections
set(chrome, field::lighting, unlit);               // preserve exact text/chrome colors
// Flags combine, e.g. rayGeometry | unlit.

// After creating Window with config and scene:
auto moving = window.light(light);                 // copy before editing
moving.x += 120;
window.setLight(light, moving);
window.setSceneRayTracing(false);                  // only affects sceneControlled
window.setRayTracing(RayTracing::always);          // overrides the scene grant
window.setRayTracing(RayTracing::off);             // disables rays, not direct lighting
window.setHardwareRayTracing(false);              // keep rays but use shader fallback
window.setHardwareRayTracing(true);               // requires opt-in at window creation
bool available = window.hardwareRayTracingAvailable();
bool active = window.hardwareRayTracingActive();
```

Lights have stable one-based IDs; up to four per scene. Each has a linear RGB
color, a strength from 0 to 16 (0 to disable), a positive range in tensor-world
units and a switch for casting shadows. The window can also add lights at
runtime. Existing applications with no lights and ray tracing off keep their
standard appearance. Pinned HUD and ink-only tensors are not shaded or traced.
Text captions and focus rings are drawn above local surface shading. Lights and
ray policies are not serialized by Tape.

Ray effects use GPU analytic intersections against solved UI planes and
ellipsoids (rounded rectangles, ellipses and vector paths use their actual
outline). Shadows are hard, and a mirror takes one reflection sample using
the hit object's authored material tint, not its full shaded contents. Only
explicitly opted-in visible geometry contributes; clipping, cutaways and
semantic zoom apply. There is no recursive reflection, global illumination, or path tracing.

The optional Vulkan 1.2 ray-query backend uses GPU acceleration-structure
traversal for these same UI rays. On NVIDIA RTX GPUs that is the RT-core
path. Solved tensor bounds are built on the GPU; the shader still evaluates
the exact rounded, vector, or ellipsoid shape and shades the hit. Off and
inactive scenes neither build the UI acceleration structures nor trace
rays. If the GPU, driver, or packaged shader cannot provide the optional
backend, the shader-core backend handles the same effects. Built-in Clear
Glass refraction and backdrop sampling are not accelerated by this option.
Viewport3D mesh lights and its separately selectable hardware shadow backend
remain separate.

The stock renderer builds conservative per-tile candidate lists before shading.
This reduces searches without reducing UI pixels, scaling back the framebuffer,
or changing pointer hit-testing.

```sh
cmake --build build/linux-clear-glass --target SpatialLightingLab
./build/linux-clear-glass/bin/lighting/SpatialLightingLab
./build/linux-clear-glass/bin/lighting/SpatialLightingLab --self-test
./build/linux-clear-glass/bin/lighting/SpatialLightingLab --rt=always --require-hardware-rt --hdr10 --offscreen --animate-light --benchmark 3840 2160 1800
./build/linux-clear-glass/bin/lighting/SpatialLightingLab --hardware-rt --hdr10
./build/linux-clear-glass/bin/prism/SpatialPrism --require-hardware-rt --hdr10 --benchmark 3840 2160 720
```

In the demo, **1** disables rays, **2** uses the scene switch, **3** forces rays
on, **4** toggles the scene switch, **5** moves the light, and **6** switches
backends when started with `--hardware-rt`. The status reports the active
backend, not just the request. Use `--require-hardware-rt` in benchmarks to
fail rather than silently benchmark the fallback. The benchmark
requires an actual 3840×2160 framebuffer. Without `--offscreen`, it includes
swapchain presentation. With `--offscreen`, the same shaders render every
pixel to a device-local image, without the compositor or display; with
`--hdr10` that image uses a 10-bit PQ format. See [HDR output](hdr-output.md) for HDR10 capability and limitations.

## Measured on RTX 4060 Laptop GPU

Arch Linux, NVIDIA 620.73.04, native 3840×2160 offscreen, 10-bit PQ
destination. Renderer throughput, not display scanout:

| Animated workload | Vulkan hardware rays | Shader-core rays |
| --- | ---: | ---: |
| Lighting Lab, moving light (1,200 frames) | 291.20 FPS | 202.72 FPS |
| PRISM, fully unfolded and orbiting (720 frames) | 87.31 FPS | 75.59 FPS |

PRISM hardware p95 was 13.05 ms end to end, with shaders also running
the original glass transmission and optics. It is not a generic
performance guarantee for other materials, scenes or physical displays.
