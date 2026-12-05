# Color Volume and GPU color fields

The shared SDK headers are `SpatialUI/Tensor/ColorField.hpp` and
`SpatialUI/Tensor/ColorVolume.hpp`. Build the app with
`spatialui_use_tensor(target)`; no app-specific shaders are needed.

**Color Volume.** `color::Volume` allocates ordinary interactive tensors with stable
IDs. Worlds normally place +X to the right and +Y down, so the volume maps
OKLab `a` to +X, `b` to **-Y**, and lightness `L` to +Z (nearer the viewer).
`value(id)` exposes the requested and displayed OKLab coordinates plus
encoded sRGB and a gamut-mapping flag. Points outside sRGB are reduced in
chroma along the requested hue rather than clipping individual channels.
`move()` updates position and display color together; a captured XY drag
holds lightness constant. `slab(lo, hi)` converts a lightness interval into
a cutaway for a `Views` camera. This is an orthographic box, not a perspective
scene: a farther swatch is not automatically smaller.

**Palette Lab.** Use the angled volume or switch to one of three sampled
lightness planes. The scroll wheel in the volume selects adjoining slices;
Tab/Enter also works for swatches and controls. Drag a swatch to try a new
hue/chroma. Pin up to three colors and choose one as the background for a
live text sample. The readout measures the two solid sRGB colors, labels
normal text at 4.5:1 and large text at 3:1, and reports low contrast in words.
The panel deliberately shows the chosen pair even when it fails. This is a
color-pair check, not a claim that an entire themed app meets an accessibility
standard. Pins are session-local demo state.

**Color fields.** Create a scene-local resource with `Scene::colorField`;
attach its ID and mix with `color::bind(element, id, mix)`. A field can use
local U or V, world Z (including slope across a rotated tensor), a motion-aware
clock, or a scalar supplied by the application. Up to 16 ordered stops are
interpolated on the GPU in encoded sRGB; choose clamp, repeat or mirror.
The same ID can be shared by any number of tensors. `Window::setColorField`
can replace the stops, scalar (`phase`), or field configuration, updating all
users before the next frame. An automatic ink option chooses black or white
per fragment for legibility on the resulting field. `solidColor` paints an
exact supplied sRGB color on an opaque, fully visible surface. Reduced motion
pauses field clocks, but does not freeze user edits or app-supplied data.

```cpp
using namespace spatialui::tensor;
color::Field levels{color::Axis::surfaceU,
    {{0.f, {.09f,.25f,.44f}}, {.4f, {.3f,.77f,.72f}},
     {1.f, {.91f,.62f,.44f}}}};
auto id = scene.colorField(levels);
auto clip = recipe::panel({430, 350, 330, 48, 0}, Material::opaque);
color::bind(clip, id);
auto clipId = scene.add(clip);
```

Use normalized sample positions for actual application data. Tensor Timeline
uses synthetic audio-level samples; there is no media decoding or live audio
monitor. Fields are shared resources, not extra UI widgets. The runtime
allows 32 fields, 128 active elements and 128 caption resources per scene;
retain the data model separately and reuse visible tensors for large views.
