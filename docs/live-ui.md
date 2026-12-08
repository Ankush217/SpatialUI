# Live tensors, images, and reveal sidebars

## Create and remove tensors while the window is open

App's high-level controls use real tensor IDs, including controls created
from a callback after the first frame. For example, this creates a real
button, then lets you remove it by clicking it:

~~~cpp
#include <SpatialUI/App.hpp>

int main() {
    spatialui::App app("Live buttons");
    spatialui::Widget next = 0;
    app.button("New", [&] {
        if (next) return;
        next = app.button("Remove me", [&] {
            app.remove(next);
            next = 0;
        });
    });
    return app.run();
}
~~~

Use the SDK's usual app staging helper to compile and run this program.
Explicit bounds are useful when you don't want the automatic column.
Removing an automatic-column button makes room for another one.

For lower-level scene work, use Window::add, Window::remove, and
Window::contains. Use Window::transact(SceneChanges) when removals,
edits to retained elements, and additions must publish together. The
returned IDs correspond to the additions in order; existing IDs do
not change. To move a retained child before removing its old parent,
include both operations in one transaction:

~~~cpp
auto child = window.authored(childId);
set(child, field::parent, 0.f);
set(child, field::layoutKind, float(Layout::free));
const auto added = window.transact({
    {{childId, child}},       // Edit a retained tensor.
    {parentId},              // Remove the old parent.
    {replacementButton}     // Add a new element to the same frame.
});
~~~

The snippet above uses variables from a live application, so it is a
fragment. Elements in a batch must have a valid final graph. Don't use
an ID created by the same batch until it's returned. Duplicate/dead IDs
and removing a still-referenced parent cause the whole validation to
fail. Build the initial scene and add legacy helper pools as usual.
Manage the helper's own rows and buttons through that helper rather
than deleting its internal tensors individually.

Removal cancels an unfinished edit on the removed tensor, clears its
selection, and moves focus to the next eligible control if possible.
Other tensors keep their IDs, state, drafts and active animations.
The same GPU state feeds drawing and picking on the next frame. If a
pressed tensor is removed, a stale release cannot activate its replacement.
The hard limit remains **128 simultaneously live tensors**. The internal
GPU slot can be reused, but the retired public handle never is.

Allocate caption tokens with Scene::text before opening or Window::addText
afterward. releaseText frees an unreferenced token. Removal of a raw tensor
doesn't automatically release its caption because resources can be shared.
App::remove releases facade-managed captions when no other tensor references
them. Tape supports live graph changes and caption creation/release in v4;
older tape formats remain readable.

Try the **New clip** and **Remove selected** commands in SpatialTimeline.
New clips go into the selected or focused track if there's room. The toolbar
keeps current edit focus when adding or removing another clip.

## Images as native tensors

The simple SDK can display a local PNG or JPEG:

~~~cpp
#include <SpatialUI/App.hpp>

int main() {
    spatialui::App app("Image");
    app.image("art.png", {430, 350, 480, 300, 12},
              spatialui::tensor::image::Fit::contain);
    return app.run();
}
~~~

The file path above is relative to the process working directory; a
shipping app can resolve its packaged art beside the executable.
Use image::Pixels for in-memory, straight-alpha sRGB RGBA pixels packed
via image::rgba in top-left row order. One image source can be shared
by multiple tensors. The 8×8 tensor stores a resource handle and fit mode,
not the pixel data. The normal compositor samples the asset, including
in-scene refraction, subject to the renderer's existing layer budget.

Use image::panel from Tensor/ImagePanel.hpp for raw scene authoring.
Its fit can stretch to bounds, contain (transparent letterboxing),
or cover (center-crop). Register a source with Scene::image or
Window::addImage, and replace its pixels with Window::setImage.
Window::releaseImage frees a source after its last tensor is removed.
Use a nonzero action to make the panel actionable. The hit area is the
ordinary rounded or elliptical geometry; transparent pixels do not
change the hit shape. Specify clipping/opacity using the normal tensor
fields. Budgets: 32 images, maximum edge 2,048 pixels, 4,194,304 pixels
combined. The file decoder accepts PNG and JPEG up to 32 MiB; live
image resource changes are not recorded by Tape.

## Sliding reveal sidebar

Include Tensor/Sidebar.hpp, create a Sidebar with the Scene, options, and
a short array of SidebarItems, then pass the Window's Action to
Sidebar::handle first. Handle application actions that it didn't consume,
and call sidebar.update(window, elapsedSeconds) once after each successful
frame. Use your frame delta rather than counting frames to set the speed.
The sidebar lives in pinned design coordinates and comes with a narrow
trigger rail on the left. Its width, height, rail width, vertical position,
depth, material, reveal duration, hide delay and optional keyboard
shortcut are configurable through SidebarOptions.

Hover the rail to reveal it; moving into the bar keeps it open. Leaving it
starts the hide delay, then the bar slides and fades shut. A pointer click,
touch that the platform maps to a click, or keyboard activation pins or
unpins it. Escape dismisses it. Reduced motion snaps to the same open or
closed state. While the bar hides, items stop responding to input instead
of accepting clicks as invisible targets. It does not require the window
to allocate a second scene or custom shaders. For a full example, run
SpatialSidebar. Keyboard activation is supported through the GLFW
input path; native touchscreen gesture recognition is separate.
