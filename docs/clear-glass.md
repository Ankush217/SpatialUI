# Clear Glass
`Material::clearGlass` is a SpatialUI Tensor material inspired by the clear
variant of iOS 26 Liquid Glass. It is implemented in the SpatialUI Vulkan
renderer; it does not use Apple code, assets, or APIs.

```cpp
#include <SpatialUI/Tensor/Recipes.hpp>
using namespace spatialui::tensor;
auto button = recipe::button({430, 350, 270, 66, 25},
                             scene.text("Continue"), 1, Material::clearGlass);
set(button, field::radius, 33);
scene.add(button);
```

Use the existing panel/button recipes, focus, interaction and transforms. The
usual material opacity controls the strength of the optics and caption; tint is
opt-in. With no tint and no caption the flat center transmits the existing
framebuffer color unchanged. A rounded or elliptical bevel distorts actual
SpatialUI tensors underneath it, including animated content. Its edge blends
in a second reflected scene sample and a directional highlight. The key light
responds to the pointer unless reduced motion is enabled. Caption ink adapts to
the transmitted color.

The shader samples the two closest eligible layers behind the glass at each
optical sample. Other clear surfaces in a sample use their flat appearance;
there is no recursive multi-glass refraction. As with other SpatialUI materials,
the window itself is opaque: the material samples the app's own scene, not the
Linux desktop behind the window. Legacy `Material::glass` and the older Glass
Toolkit's material behavior are unchanged.

## Demo
Build `SpatialClearGlass` with the `linux-tensor` CMake preset and open
`build/linux-tensor/bin/clear-glass/SpatialClearGlass`. Move the pointer to catch
the highlight. Click the main pill or press **1** to compare the old glass
material; press **M** to toggle reduced motion and **Ctrl+Q** to exit.

`SpatialClearGlass --self-test --validate` checks actual captured pixels and
input. It verifies the clear center, live tensor refraction, directional rim,
reduced-motion behavior, and activation of a clear button. `--validate`
requires the Vulkan validation layer installed on the host.

Design reference: [Apple's Liquid Glass materials](https://developer.apple.com/design/human-interface-guidelines/materials).
