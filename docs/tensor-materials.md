# Tensor materials

These are public Tensor materials. Pass one to `recipe::panel` or
`recipe::button` or write the named `field::material` on an existing element.
No application-specific shader is required.

| Material | What the Vulkan renderer does | `materialDetail` controls |
| --- | --- | --- |
| `Material::acrylic` | Nine-tap blur of live scene layers with translucent frost and grain | Blur radius and grain strength |
| `Material::paper` | Matte diffuse shading with procedural fibers, no light-following gloss | Fiber contrast |
| `Material::metal` | Directional highlight with anisotropic brushed grain | Brushing contrast |
| `Material::woodLight`, `Material::woodDark` (`wood` is the legacy dark alias) | Flat wood in two tones, with warped growth rings and fine pores | Growth-ring frequency |
| `Material::liquid` | Spatially and temporally warped scene sample with surface glints | Wave displacement and crest strength |
| `Material::neon` | Emissive-looking edge and core with hover emphasis | Edge emission strength |
| `Material::hologram` | Angle-like iridescent color sweep and animated scanlines | Scanline contrast |
| [`Material::liquidGlass`](liquid-glass.md) | Thick transparent bevel, chromatic rim, soft projected shadow and light spill | Bevel width and prominence |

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
source. Liquid is an optical effect, not fluid simulation.

## Wood: four variants

Use `Material::woodLight` or `Material::woodDark` on ordinary flat buttons
and panels. For a solid specimen, use the matching tone with
`wood::textured`. It produces a closed beveled triangle mesh with separately
mapped face, long-edge, and end grain. The generated 512×512 color, normal,
and roughness maps need no image files. Thickness and bevel change the
silhouette, hit geometry, and cast shadow; the normal map adds fine grain
detail, not additional geometry. The mesh renders inside a Tensor 3D viewport,
so it uses Viewport3D lights and camera rather than the flat material controls.

```cpp
#include <SpatialUI/Tensor/Recipes.hpp>
#include <SpatialUI/Tensor/Wood.hpp>

using namespace spatialui::tensor;
auto flat = recipe::panel({200, 180, 250, 60}, Material::woodLight);
scene.add(flat);
auto plaque = wood::textured(wood::Tone::dark, {3.2f, 1.78f, 0.39f, 0.095f});
viewport::Settings settings;
settings.camera = viewport::fit(plaque);
auto view = scene.viewport3D(std::move(plaque), settings);
scene.add(recipe::viewport3D({430, 380, 350, 245}, view));
```

Compare all four with `SpatialMaterialLab --wood`. Drag either 3D sample to
orbit it, scroll to zoom, and press **1** to reset both cameras. Run
`SpatialMaterialLab --wood --self-test --validate` to check rendering, mesh
picking, orbiting, and cast shadows.

The overhead button demo shows an actual wooden cap moving into its mount,
with the START lettering in the face texture. It uses the same mesh camera
for rendering and picking; an orbit pitch of π/2 looks straight down.

```sh
cmake --build --preset linux-tensor --target SpatialWoodButton
./build/linux-tensor/bin/materials/SpatialWoodButton
./build/linux-tensor/bin/materials/SpatialWoodButton --self-test --validate
```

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
