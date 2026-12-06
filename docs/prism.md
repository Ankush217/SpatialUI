# PRISM — volumetric Liquid Glass

PRISM is a Tensor showcase, not an imported video or pre-rendered mesh. A
flattened optical volume opens into an ellipsoid, the test target spreads in
depth, orbital rings and shards deploy, and three independently selectable
glass satellites pass both in front of and behind the central lens. Selecting
one retargets the orbit and camera without cutting to a different scene.

From the project folder:

~~~sh
cmake --preset linux-tensor
cmake --build --preset linux-tensor --target SpatialPrism
./build/linux-tensor/bin/prism/SpatialPrism
~~~

Click the capsule or use **1** to open or close the composition. Click a
satellite or use **2–4** to retarget it. **M** uses a steady, reduced-motion
composition and **Ctrl+Q** closes it.

## Glass volume API

~~~cpp
using namespace spatialui::tensor;
auto lens = recipe::glassOrb({430, 350, 280, 250, 45}, 128, 7);
auto id = scene.add(lens);
// width/height are equatorial extents; field::radius is the depth semi-axis
~~~

The ellipsoid is ray-intersected, not shaded onto a flat card. The front
intersection supplies visual depth and hit-testing. The fragment shader
computes analytic entry and exit refraction for the volume, then samples
the tensor layers behind its center plane. The same material includes
Fresnel-weighted reflection and directional highlights.

These are analytic ellipsoids, not an arbitrary glass-mesh renderer or a
fluid simulation. Optical layers are bounded as with Clear Glass: this is
not recursive multi-object path tracing, and it doesn't sample your desktop.
All transitions here use one SpatialUI scene and swapchain.

Use `--self-test` to check the lens against a live stripe target and a plane
that cuts in front of the lens's edge but behind its center. `--sequence DIR`
captures four checkpoints and `--film DIR` additionally emits every frame.
