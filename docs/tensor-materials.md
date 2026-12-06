# Tensor materials

These are public Tensor materials. Pass one to `recipe::panel` or
`recipe::button` or write the named `field::material` on an existing element.
No application-specific shader is required.

| Material | What the Vulkan renderer does | `materialDetail` controls |
| --- | --- | --- |
| `Material::acrylic` | Nine-tap blur of live scene layers with translucent frost and grain | Blur radius and grain strength |
| `Material::paper` | Matte diffuse shading with procedural fibers, no light-following gloss | Fiber contrast |
| `Material::metal` | Directional highlight with anisotropic brushed grain | Brushing contrast |
| `Material::wood` | Warm, warped grain rings with a procedural knot and fine pores | Growth-ring frequency |
| `Material::liquid` | Spatially and temporally warped scene sample with surface glints | Wave displacement and crest strength |
| `Material::neon` | Emissive-looking edge and core with hover emphasis | Edge emission strength |
| `Material::hologram` | Angle-like iridescent color sweep and animated scanlines | Scanline contrast |

```cpp
#include <SpatialUI/Tensor/Recipes.hpp>
using namespace spatialui::tensor;

auto panel = recipe::panel({430, 350, 320, 170}, Material::acrylic);
set(panel, field::materialDetail, 0.8f); // 0–1; default 0.5
set(panel, field::radius, 26.0f);
scene.add(panel);
```

Existing tint, opacity, color fields, picking, focus, and layout still apply.
Labels on these materials choose light or dark ink from the surface color.
Reduced motion freezes time-driven effects and uses a fixed key light.

Acrylic and liquid sample the two closest eligible scene layers behind the
surface, as Clear Glass does. This is local space, not desktop transparency.
Sampling is bounded: overlapping optical materials don't recursively refract
or blur one another. Neon has an in-surface glow, not a global bloom/light
source. Liquid is an optical effect, not fluid simulation. Metal and wood
are stylized procedural surfaces, not imported PBR assets.

Build and run the Material Lab with the Linux Tensor preset:

```sh
cmake --preset linux-tensor
cmake --build --preset linux-tensor --target SpatialMaterialLab
./build/linux-tensor/bin/materials/SpatialMaterialLab
```

Click a swatch or use **1–8** to compare detail levels. **M** toggles reduced
motion. **Ctrl+Q** closes the window. To verify the material pixels and button
interaction on your GPU:

```sh
./build/linux-tensor/bin/materials/SpatialMaterialLab --self-test --validate
```

Omit `--validate` if the Vulkan validation layer is not available.
