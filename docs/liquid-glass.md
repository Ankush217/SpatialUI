# Liquid Glass

`Material::liquidGlass` is a thick, beveled Tensor surface. It is separate
from the thin optics of `Material::clearGlass` and the animated wave distortion
of `Material::liquid`. The element is still a normal Tensor. The stock shader
combines live scene transmission, channel-separated rim refraction, specular
highlights with dark optical returns, and a soft projected shadow with
directional colored light spill. Coating palettes are smooth functions of
local surface coordinates; the demo does not embed its reference artwork.

```cpp
using namespace spatialui::tensor;
auto card = recipe::button({430, 350, 252, 170, 32},
                          scene.text("Continue"), 1, Material::liquidGlass);
set(card, field::radius, 32);
set(card, field::materialDetail, .85f);
set(card, field::red, .20f);
set(card, field::green, .86f);
set(card, field::blue, .90f);
set(card, field::tint, .94f);
const auto id = scene.add(card);
```

Set `field::tint` to **0** for neutral glass. The RGB channels steer the
multicolor coating as the tint increases; opacity still controls the whole
surface. `materialDetail` controls the bevel’s width and prominence, not a
change in picking shape. For a soft shadow alone on a non-glass surface,
add the `softShadow` flag to `field::lighting` (preserve other flags by
combining them with `|`). Depth, cutaways, focus, and pointer handling use
the regular Tensor scene. Reduced motion suppresses the pointer-driven
reflection response.

Interactive Liquid Glass controls compress on pointer-down, stretch slightly
across the face, and catch a bright reflected band. A damped spring carries
their momentum back to the authored pose, including on a quick tap. The
nominal hit area remains stable and releasing outside still cancels a click.
Reduced motion makes the controls rigid and suppresses the glint.

The optics sample the app's own scene, not the desktop. The highlights,
shadow blur and reflected color are approximations, not a path-traced fluid
simulation. They do not require or enable the separate hardware ray-query
backend.

## Reference app

```sh
cmake --preset linux-tensor
cmake --build --preset linux-tensor --target SpatialLiquidGlassLab
./build/linux-tensor/bin/liquid-glass/SpatialLiquidGlassLab
./build/linux-tensor/bin/liquid-glass/SpatialLiquidGlassLab --self-test
./build/linux-tensor/bin/liquid-glass/SpatialLiquidGlassLab --capture liquid-glass.ppm
./build/linux-tensor/bin/liquid-glass/SpatialLiquidGlassLab --gesture-frames /tmp/liquid-gesture
```

The 948×617 view is built from editable, interactive Tensor elements. It
does not ship or display the reference image, and uses no app-specific shader.
Try the colored cards, Select, Switch, plus, the tabs, and the text field.
