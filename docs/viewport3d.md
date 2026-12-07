# Viewport3D

A Viewport3D is an ordinary rounded SpatialUI tensor that references its own
GPU pixel target and 3D scene. The 8×8 authoring record stays at 64 floats.
The mesh, textures, lights, camera, and rendered pixels are separate resources.

The outer workspace is still orthographic. Each viewport has its own perspective
camera; moving, clipping, resizing, stacking, or tilting its parent panel does
not move the camera inside it. An ordinary tint or color field can be layered
over a viewport, and optical materials in front can sample it. Clicks respect
the same panel depth, clip, and modal-group rules as other tensors.

## Run ORBIT

```sh
cmake --preset linux-tensor
cmake --build --preset linux-tensor --target SpatialViewport3D
./build/linux-tensor/bin/viewport/SpatialViewport3D
./build/linux-tensor/bin/viewport/SpatialViewport3D --model /path/to/asset.glb
./build/linux-tensor/bin/viewport/SpatialViewport3D --model /path/to/rig.fbx
./build/linux-tensor/bin/viewport/SpatialViewport3D --model /path/to/rig.gltf --info
ctest --test-dir build/linux-tensor -R 'tensor_viewport3d' --output-on-failure
```

ORBIT shows the same textured model through two separate cameras. Drag on the
main pane to orbit, scroll to zoom, and click to select a model part. Use
**1** to move the key light, **2** to toggle its cast shadows, **3** to dock or
restore the panel, **4** to reset the camera and lighting, and **5** to switch
to a lower backing resolution. For models with clips, **6** plays or pauses,
**7** switches clips, and **8** steps 0.25 seconds. Use **Ctrl+Q** to quit.
Append `--clip N` to start with a different zero-based clip, `--pose SECONDS`
to seek before rendering a still, and `--variant N` to apply a glTF material
variant. `--info` lists rigs, joints, clips, and variants without opening a
window. A static capture can
be saved with `--capture output.ppm`. The bundled rover is original artwork;
its GLB can be regenerated with `python tools/make_viewport_rover.py`. The
original rig fixture `rig-prism.glb` comes with ORBIT; point `--model` at it or
regenerate it with `python tools/make_viewport_rig.py`.

## Author one in C++

```cpp
#include <SpatialUI/Tensor/Recipes.hpp>
using namespace spatialui::tensor;

Scene scene;
auto asset = viewport::openAsset("asset.glb"); // also .gltf and .fbx
auto model = asset.model;
viewport::Settings lighting;
lighting.camera = viewport::fit(model);
lighting.resolution = 896;               // backing pixel cap, not tensor width
lighting.lights[0].radius = .25f;         // zero gives a hard shadow
auto resource = scene.viewport3D(std::move(model), lighting);
auto panel = scene.add(recipe::viewport3D({430, 350, 580, 390}, resource, 1));
```

After creating the window, call `setViewport` to change the camera, light
positions, shadow softness, exposure, selection, or backing resolution. With a
nonzero panel action, `viewportHit()` reports the frontmost mesh part, 3D
position, and ray distance from the most recently rendered pointer. Each
primitive has a stable 1-based part ID and a human-readable name. Use the
ordinary action event to confirm a selection on click; a hover hit alone
does not trigger an action. `viewport::OrbitGesture` is optional and leaves
input policy in the app's control. To drive an animation, pass the elapsed
seconds to `asset.pose(clipIndex, seconds, loop)` and apply the result with
`window.setViewportPose(resource, triangles)`. This preserves the panel ID,
part IDs, material and texture uploads, and picking. Skinning and morph
evaluation run on the CPU; the update refits the existing BVH and uploads
geometry only. The Vulkan pass re-renders the view and its shadows. Rig
metadata describes imported skeletons; this is not an inverse-kinematics
solver, retargeter, or a rig authoring tool.


Render size follows the solved panel dimensions, Vulkan framebuffer scale, and
workspace zoom, capped per viewport. `viewportExtent` reports the actual
backing size after a frame. The Vulkan compute pass produces a separate
10-bit-per-channel linear color buffer which the Tensor compositor samples
and converts for display. The pass runs only for dirty views: unchanged
views keep their pixels, and camera/light/selection and backing-size
edits invalidate them independently. The engine builds a bounding-volume
hierarchy from the model on load; the same GPU triangle tests drive image
depth, shadow visibility, and picking. No hardware ray-tracing extension,
CPU image readback for compositing, Qt, or OpenGL is required.

## Supported assets

| Feature | Support and limits |
| --- | --- |
| glTF input | JSON glTF and binary GLB 2.0. Triangle lists, strips and fans; nested node transforms; normalized attributes and sparse vertex or morph data where supported by cgltf. PNG/JPEG images can be embedded, data URIs, or contained local relative files. Compressed Draco, Meshopt and KTX2/Basis assets, required unknown extensions, and point/line primitives are not supported. |
| glTF animation | Node translation, quaternion rotation, scale, morph weights, and weighted skeletal skinning with inverse bind matrices. LINEAR, STEP and CUBICSPLINE interpolation, plus looping and clamped seeks. Supported morph deltas: position, normal and tangent. |
| FBX animation | Binary and ASCII FBX through ufbx. Meshes, polygon triangulation, scene hierarchy, named animation stacks, skeletal skin deformation and evaluated blend shapes. Tested with Blender-authored FBXs. FBX materials use the mapped base color, roughness, metalness and available supported base/normal maps; DCC-specific shader networks and material parity are out of scope. |
| Core glTF materials | Base-color factor and texture (including alpha), per-vertex RGBA, metallic/roughness factors and shared channels, tangent-space normal texture, occlusion, emissive, double-sidedness, OPAQUE/MASK/BLEND, wrap settings, nearest/linear and mip filtering. Two UV sets and texture transforms. sRGB and linear mip chains are generated separately. |
| Material extensions | Unlit, emissive strength, IOR, specular, clearcoat, sheen, anisotropy, iridescence, transmission, volume, diffuse transmission, dispersion, material variants, and legacy specular/glossiness are mapped. Texture transforms are supported. Material variants swap part assignments via `asset.variant(index)`. |
| Rendering limits | The renderer is not a Khronos-conformance claim. Transparency and transmission use at most eight sorted intersections; transmission, chromatic dispersion, thin-film iridescence, sheen, clearcoat, and volume are interactive approximations. Mip selection uses a geometric footprint estimate; pick and shadow cutouts use level zero. No HDR probe baking, volumetric scattering, deep transparent shadows, or recursive reflections. |
| Resource limits | Four independent viewports per window, one panel per resource, 1,024-pixel maximum backing edge. Each model: up to 100,000 triangles, 1,024 selectable primitives and 1,048,576 original texels in supported textures. Four point lights per viewport. There is also a window-wide geometry/texture upload limit. Use trusted, reasonably sized assets. |

The legacy `--rectrot` renderer is separate and unchanged. Tape replay does
not capture external model assets, poses, or viewport settings changes.

### Optional hardware ray-query shadows

Run `SpatialViewport3D --rt` to enable this path, or set
`glass::Config::viewportRayTracing = true` when constructing a tensor
`Window`. After a successful frame,
`Window::viewportRayTracingActive()` tells you whether the hardware-compatible
pipeline is active. Vulkan 1.2, buffer device addresses, and the Vulkan
acceleration-structure, deferred-host-operations, and ray-query extensions
are required; the normal compute BVH remains the fallback. The application
does not supply a shader.

Each viewport uses its own triangle acceleration structure and an instance
visibility mask. The lighting shader queries finite segments from a shaded
point to the light sample; the same mesh-sidedness and alpha acceptance rules
are used as in the baseline renderer. Animated vertex updates refit the
affected structure without reallocating the other viewports. The path changes
shadow traversal only: primary rays, mouse picking and transmission remain
on the existing renderer. It is not a path tracer or an HDR output feature,
and the viewport backing buffer still has its usual size budget.

GPU regression checks: `SpatialViewport3D --rt --self-test` exercises
lit and shadowed captures, independent targets and geometry replacement;
`SpatialViewport3D --rt --asset-self-test` exercises pose changes and
material variants. A machine without the required Vulkan capabilities reports
the software fallback rather than claiming that the ray-query path ran.
