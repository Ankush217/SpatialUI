# Easy vector motion and ready-gated transitions

A vector drawing is a regular Tensor element. Build a small drawing with
`vector::Draw`, register its resource once, and keep using the familiar
position, rotation, opacity, material and picking fields.

~~~cpp
#include <SpatialUI/Tensor/Motion.hpp>
using namespace spatialui::tensor;

vector::Draw steam;
steam.move(-.3f,.8f).curve({.95f,.25f},{-.9f,-.2f},{.34f,-.8f});
auto curve = scene.vectorPath(steam.stroke(.045f));
auto shape = motion::path({430,270,56,90}, curve, Material::solidColor);
auto id = scene.add(shape);

motion::Timeline animation;
animation.bind(id,field::y,{{0,270},{1,252},{2,270}},true);
// One call per frame; no path or mesh rebuild.
animation.apply(window,seconds);
~~~

`move`, `line`, `curve` (cubic Bezier) and `close` build open strokes or one
closed flat fill. Curves flatten into line segments when authored, not every
frame. Vulkan renders those segments from the path resource and uses the
same contour for pointer hits. Path positions are normalized to [-1,1]; the
current per-scene budget is 12 paths of up to 40 segments each. It is not an
SVG importer: joins are round for strokes, fills use an even/odd rule, and
arbitrary compound filled paths and auto-matched morph topology are not
implemented.

For a shape transformation, register `scene.vectorMorph(from,to)` instead.
Use patterns with the same number/order of segments and the same fill rule.
Tween `field::morph` from zero to one. The GPU interpolates the path
endpoints while the element keeps its ID, action, and material. Tracks support
multiple keys, easing, loops, and a reduced-motion result. Apply batches via
`window.apply` when animating multiple elements.

## Preparing the next screen

~~~cpp
motion::ReadyTransition transition;
transition.start();                   // e.g. a button action
// When your async work reports back to the UI thread:
transition.ready();                   // or transition.fail()
// On each frame:
auto f = transition.tick(delta, window.reducedMotion());
// f.morph drives the old control; f.burst drives the reveal.
// f.destination indicates that prepared content may be shown.
~~~

The motion controller won't reveal a destination just because time elapsed.
An early-ready signal waits for the morph, and failure reverses it without
showing the destination. Reduced motion still honors the ready signal. The
app owns actual async work and reports its result on the UI thread.

Motion Lab brings these together: a little illustration loops, a liquid Login
button morphs into a bulb, and a burst reveals the prepared dashboard after a
simulated, nonblocking load. The demo stages the next screen's tensors in the
same Vulkan scene; it does **not** render an independent second framebuffer.
A separately rendered, reusable offscreen scene compositor is still a
distinct renderer feature.

~~~sh
cmake --preset linux-tensor
cmake --build --preset linux-tensor --target SpatialMotionLab
./build/linux-tensor/bin/motion/SpatialMotionLab
~~~

**1** logs in, **2** resets, **M** switches reduced motion, **Ctrl+Q** closes.
Use `--self-test` for the vector, picking, timeline, and transition checks.
