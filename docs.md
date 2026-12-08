# SpatialUI SDK and API reference

This is the long-form reference for the **SpatialUI 0.9.2 developer SDK**. Read
[RoadBook.md](RoadBook.md) first if you have never opened a SpatialUI window.
Come back here when you need the whole contract, not just the shortest way to
make a button. This manual describes the headers, helpers and programs in the
checkout that ships with it. It is not a promise of compatibility with every
prior preview or a checklist of hypothetical future features.

## How to use this manual

- **Part I: [SDK workflow](#sdk-workflow)**. Install a developer kit, build a downstream
  program, choose a layer and keep the build artifacts separate from the runtime files.
- **Part II: [API contracts](#api-contracts)**. Find the lifecycle, argument units,
  handles, validation rules, and failure modes of the core types.
- **Part III: [Subsystem guides](#subsystem-guides)**. Follow the worked examples
  for text, scrolling, motion, materials, accessibility, 3D and rendering.
- **Part IV: [Public header reference](#public-header-reference)**. Search the
  exact declarations, defaults, overloads, field constants, and compatibility types.
  Source-only headers are marked separately from headers shipped in the developer kit.
- **Part V: [Complete reference programs](#complete-reference-programs)**. Copy
  the small programs into an app project, or build the unchanged reference labs
  from the SpatialUI checkout. Every listing here is identified by its build route.

Code fences marked as fragments intentionally omit setup or surrounding
application logic. The complete listings have a real entry point. In particular,
the words **GPU**, **native**, and **offscreen** describe different test
conditions. A display-free asset import cannot certify rendering. A software
Vulkan test cannot certify NVIDIA performance. An offscreen HDR capture cannot
certify a monitor's HDR presentation. Always record which path you actually ran.

## SDK workflow

### Pick a layer

| Goal | Start here | Ownership boundary |
| --- | --- | --- |
| Open a window and add a few ordinary controls | spatialui::App, header SpatialUI/App.hpp | App builds a Tensor scene, then owns one live Tensor window. The caller owns business state and callbacks. |
| Author a scene with layout, depth, 3D, document editing or testing | spatialui::tensor, headers under SpatialUI/Tensor | Scene builds resource tables; Window owns the live copy. Your application owns persistent model IDs, data and state transitions. |
| Use the older fixed Glass control set | spatialui::glass::Scene and Window | A compatible but different scene format. It has different IDs, coordinate conventions, keyboard mapping and text limits. |
| Drive the shared Vulkan runtime directly | spatialui::glass::Runtime | You are responsible for using the buffer layouts and resources the selected shader set expects. |
| Read the original camera, mesh and text renderer APIs | SpatialUIEngine, source checkout | Engine source interfaces are separate from the installed Tensor SDK and do not accept Tensor IDs. |
| Build a rich illustrated SVG film | SpatialUI::Illustration, source checkout with the option enabled | Separate optional renderer; uses an illustration canvas, not the Tensor slot allocator. |

There is no switch from the small SDK into a separate widget tree. A small SDK
button is already a tensor; the handle returned by App is already the Tensor
ID. An advanced object can be added to the same Scene before opening and the
same hit-tested window can invoke its registered handler. This makes progressive
adoption possible: start with a few App calls, move one control to a recipe if
you need its depth or motion settings, and leave the rest alone. Conversely, a
custom, scene-heavy program can skip App entirely. Do not try to create an
ordinary App and a second live Tensor window just to add an advanced control.

### Develop with an installed kit

The SDK is a C++20 package, not a package-manager-managed runtime service.
Your own project needs a compiler, CMake 3.24 or later, an appropriate build
tool and the SDK's dependency development packages. You build against the
Vulkan loader and the SDK libraries; the end user's compatible GPU driver
must provide the actual Vulkan implementation. A prebuilt SDK is not a
cross-platform static binary: target architecture, compiler ABI, runtime and
dependency versions matter. The Arch Linux SDK is not usable as a Windows SDK.
For Linux distribution across significantly different environments, build and
test against a matching dependency baseline rather than copying Arch binaries
to a machine with older libraries.

A source checkout has additional needs, including the shader compiler and
whatever optional engine/illustration layers you enable. An installed SDK
already contains its Tensor SPIR-V and bundled font assets. A downstream build
of an ordinary app does not need the engine source or a local shader compiler.

A downstream CMakeLists.txt for the first three complete programs in Part V:

~~~cmake
cmake_minimum_required(VERSION 3.24)
project(SpatialManualExamples LANGUAGES CXX)
find_package(SpatialUI 0.9 CONFIG REQUIRED)
spatialui_add_app(ManualHello hello.cpp)
spatialui_add_app(ManualMixed mixed.cpp)
spatialui_add_app(ManualColor color.cpp)
spatialui_install_app(ManualMixed)
~~~

From the directory containing that CMake project:

~~~sh
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="/path/to/SpatialUI SDK"
cmake --build build
./build/ManualHello
cmake --install build --prefix "$PWD/stage"
~~~

The full CMake file in Part V registers tests; run ctest --test-dir build
--output-on-failure from a graphical session after compiling it. The supplied starter
project supports **SPATIALUI_STARTER_TESTS**, which registers a display-free
package check and a real Vulkan interaction smoke. For another complete test,
run **ManualMixed --self-test** in a session with Vulkan display support.
On Windows run the commands from the toolchain environment that matches the
kit, use a Windows installation prefix, and launch the corresponding .exe
from your build or staging directory. On a multi-config generator add
**--config Release** when building and installing, and look inside the selected
configuration output directory. The source preset's dependency list is given
in the platform guide; it deliberately includes optional packages that are
not needed for an already-built kit.

#### Build, package, and runtime are separate steps

**Find package.** Set CMAKE_PREFIX_PATH to the prefix containing the installed
SDK; do not set it to the source repository. Point SpatialUI_DIR directly at
the directory containing SpatialUIConfig.cmake if you have multiple builds
and need an unambiguous selection. Start with a fresh consumer build directory
when switching architectures or toolchains. The version file follows CMake's
same-minor compatibility rule, and this preview makes no stronger ABI promise.

**Choose a helper.** spatialui_add_app creates the executable, links the SDK,
and stages the Tensor runtime resources beside it. Merely linking a target and
forgetting its shaders/fonts can produce a binary that compiles successfully
but cannot open its window. In a source build spatialui_use_tensor, or
spatialui_use_glass for the older Glass preset, can wire existing targets.
The installed package provides the imported targets SpatialUI::SDK,
SpatialUI::Tensor, and SpatialUI::Glass; it is the Tensor shader set that
ships with the installed developer kit. Do not expect the independently
built legacy scene shaders by selecting the Glass library alone. The
source-tree Glass helper accepts the optional shader-set argument; select
a set that was actually built.

**Stage.** spatialui_install_app is for an installed-package consumer. It
installs an executable and the SDK resources into an app folder, not into a
global asset registry. On a native Windows build it also asks CMake to
collect linked runtime dependencies, excluding normal Windows system modules
and the Vulkan loader. Keep that staged folder intact and test it from a
shell without the development toolchain on PATH. The OS still needs a
working graphics driver. Optional plugin data and your own app icon, presets,
models and documents are yours to package; an install helper does not
automatically know which optional files your program will open.

**Run.** Keep the shader directory and font files beside the app. For a test
that may be run from another working directory, locate runtime assets relative
to the executable, not the current working directory. Use an explicit
path or staged app resource for user models. Diagnose a missing shared
library separately from a missing shader and separately from an unsupported
driver capability. On Linux a staging folder is not a self-contained
AppImage; users still need ABI-compatible system libraries. On Windows a
successful cross-compile or Wine run is not the same as a native clean-machine
verification.

### Platform and capability matrix

| Capability | Installed SDK contract or verification boundary |
| --- | --- |
| Native window, Tensor layout, Vulkan composition, input injection | Linux and Windows builds use the shared Vulkan/GLFW path. Real execution needs a suitable driver and window system, unless selecting an explicitly offscreen app. |
| Text shaping and basic text entry | Tensor path uses Pango/Fontconfig and font rasterization; coverage depends on available fonts. Use UTF-8, not platform code-page bytes. |
| Native composition and accessibility bridge | GTK/X11 IME and Linux AT-SPI are scoped desktop integrations. Do not infer native Wayland preedit, Win32 IME preedit or Windows UI Automation support from a successful shaped-text test. |
| Native HDR output | Tensor explicitly requests HDR10 on a capable surface; inspect negotiated status. HDR10+ dynamic metadata is not implemented. |
| Hardware ray traversal | Optional Vulkan ray queries. Require and check the relevant UI or viewport backend if the result is intended to demonstrate hardware traversal. |
| SVG illustration | Optional source target, using its own dependencies and renderer. Not present in an ordinary installed Tensor SDK. |
| Original renderer | Source layer; includes the historical camera, mesh, original rotating rectangle and text experiments. It is not a prerequisite for downstream App users. |
| Windows staging | Intended native UCRT64 workflow. An SDK built with one Windows toolchain should not be mixed with another toolchain's static libraries. A Wine smoke does not establish native IME, GPU-driver matrix, or installer parity. |

## API contracts

### App: lifecycle and every public member

**Aliases.** spatialui::Widget is tensor::Id. It is a small integer scoped to
the owning scene. spatialui::Material aliases the Tensor enum, not the
older source engine Material class. spatialui::Bounds is recipe::Bounds:
center X, center Y, full width, full height, and optional world Z. The fifth
number is depth, not corner radius. A panel need not own its contents as
children; use a layout constraint if you want elements aligned to the
panel rather than just drawn in front of it.

**Construction.** App(title, sceneOptions) creates a CPU-side authoring scene.
No Vulkan window is required just to instantiate App. With default options
there is no built-in theme selector: the simple facade explicitly defaults
that option off. Specify an alternate title at construction rather than
modifying it after open. Use options for initial view/theme/motion; configure
the graphics runtime separately. Keep the App instance alive for the entire
window lifetime and create/use it from the UI thread.

**label.** label(value, size, bounds) creates an ink-only centered caption.
The font size is in logical design units; the facade accepts finite sizes 4 through 128. The default is 20. No pointer action
is attached; treating an ink label as a button is a validation error. If
you want a button-shaped control with zero decoration, use a valid actionable
Tensor material and design its focus and hit behavior explicitly.

**button.** button(value, click, material, bounds) creates an actionable
tensor, using Liquid Glass unless a material is specified. The callback
takes no arguments, so capture app state or a widget ID to know what to do.
The callback is run on the UI thread after action dispatch on a successful
frame, not on a background worker, press edge, or periodic timer. Do not
perform a blocking network operation in it. Update app-owned state, call
setText, enqueue work, or request quit. In callbacks, capture owners that
outlive the UI loop; never capture references to short-lived setup locals
when building controls in a helper.

**input.** input(initial, bounds) makes a neutral single-line text field.
A dispatched action starts editing. Enter commits; Escape rolls back to
the value at the start of editing. Pointer release on another element or
blank space commits before any corresponding App button callback. The
text buffer is live while editing, not a committed-value-only property.
If editing has domain constraints or if commit is a significant
transaction, keep a separate committed model value and validate before
publishing it. Use Document and DocumentView for rich multiline editing
and application-level undo.

**panel.** panel(bounds, material) authors a colored surface without caption
or action. It does not advance App's default layout cursor. App convenience
panels with specific Bounds can be placed behind controls with an explicit
smaller Z. To make a genuine container, add the appropriate Tensor layout
relationship. Use setText only on a handle with a caption managed by the
facade; a plain panel has none.

**Image and removal.** App::image accepts a local PNG/JPEG path or in-memory
RGBA image, plus bounds and optional fit. App::remove removes a live Widget,
releasing unused facade resources. Click handlers can create or remove controls.

**Implicit placements.** Omitting Bounds puts a control into a centered
vertical column, initially around X 430 at design Y 190 plus half of the
first control's height. Each placed item adds its default height plus a
16-unit gap. An explicitly positioned control does not consume a column
slot. Removal makes room for another control. The column rejects additions whose bottom would exceed Y 680.
Do not use it as a scalable layout manager. Switch to explicit Bounds, a
Tensor grid, or a virtualized list before trying to fit app-sized data into it.

**onClick.** onClick(widget, callback) replaces that handle's App callback.
It also applies to tensors added directly to App::scene, if they already
have a nonzero action. It rejects a nonactionable tensor rather than
silently making it clickable. An empty callback clears the registered
function. A raw tensor does not automatically get a facade caption binding
or facade edit policy just because you gave it a callback. To change a raw
caption, keep the Text token and call the Scene or Window caption API.

**setText, text.** Both look up a facade-managed caption by Widget. setText
changes the authored caption before opening or the live caption after
opening. The runtime updates shaping and rendered text after open. text
borrows a view into the current scene storage. Copy it to std::string
before any edit, scene move, or destruction if you need it to survive.
Do not keep a reference returned by scene().authored() while inserting
another tensor. Reading from the wrong handle is a programmer error;
the API is not a widget search by text or object name.

**scene, graphics, window.** scene() and graphics() are pre-open escape
hatches. graphics() accepts the shared glass::Config before the Tensor
window selects the Tensor shader set. window() is the post-open escape
hatch for write/apply, focus, diagnostics, editing and resource updates.
Do not save a reference to the pre-open Scene and keep writing it: the
window makes and owns its own scene. Set up a unique Text token for each
editable widget that needs independent state. For a custom key map,
agree with Tensor's semantic input codes instead of dispatching operating
system virtual key values as if they were Tensor actions.

**open.** Creates the live window once, selecting the bundled asset location
from the current executable if graphics().assets was not supplied. It is
idempotent after a successful open. A window/GPU/resource initialization
error can occur here even if constructing an App and adding controls
worked. Explicit open is useful for handling errors at launch, registering
a platform accessibility bridge, reading negotiated capabilities, or
installing a live scene helper before the first frame.

**frame.** Updates one frame, optionally with a synthetic glass::Input and
capture path. It opens implicitly on first use and returns false if the
app is closed or no frame was processed. A false return does not by itself
mean a crash or an action; a short-lived swapchain transition can defer
work. The call is not reentrant. Don't call it from a click handler.
Modifications made by click callbacks affect following draws. In tests,
step the window with deterministic deltas and read app state after
dispatch; do not assume drawing a visual highlight proves a click ran.

**run, quit, closed.** run repeatedly pumps frame until the app or native
window closes, and returns zero on ordinary exit. Exceptions are not
converted into a status code at this level. quit flips App's stop flag;
it is safe to request inside a click handler on the UI thread. closed
returns that flag or the native window's closure state. Closing is not
an application-specific save callback: explicitly save, confirm discard,
or signal your workers when appropriate.

### Coordinate systems, identity and lifecycle

Do not confuse world coordinates with SDL/GLFW framebuffer positions, mesh
geometry, or Unicode character locations. A default Tensor scene uses an
860 by 720 logical design space. X grows right and Y grows down. Z grows
toward the viewer in the unrotated view. The world camera is orthographic;
yaw, pitch and zoom change how scene planes project, but do not convert a
Tensor window into a general perspective renderer. Embedded 3D viewports
have a separate orbit camera and a mesh-local world. A shader may draw
additional optical depth without adding an actual external three-dimensional
window to the OS desktop.

A logical hit position in a scripted Input belongs to the same reference
space as Tensor UI input. A captured image instead has framebuffer pixels;
DPI, aspect ratio, split views, resize, and offscreen sizes can make those
numbers differ. Window::solved returns resolved Tensor geometry; it is
not a promise that a point at that geometry will be unobstructed in either
view. For pick regressions, drive the input path and assert pick diagnostics
and the emitted Action, not only the authored field values.

IDs are not globally unique and do not survive building a fresh scene in a
different order. Treat them as opaque handles, never array offsets. A removed
handle does not name a later creation, even when the internal slot is reused. Tensor Id, Text, color::FieldId, vector::PathId and viewport::Id
are all integer handles with different owning tables. Zero is ordinarily a
sentinel; zero action is noninteractive, and zero caption means no caption.
A model RowId can be a 64-bit persistent application identity; do not store
it in a float field or mistake it for a recycled visual row. A Triangle
has its own one-based Part index; an animation clip index is zero-based.
Label these different identities at application boundaries so a valid
number from the wrong table cannot silently target the wrong thing.

A Scene builds tensors, captions, images, vector data, color fields and
model resources. Window receives the scene by value. Window::add, remove
and transact mutate its structure while keeping retained IDs. React to
removal by treating the former handle as permanently retired. The renderer
still has a finite simultaneous slot pool. Keep large datasets in an
application model and recycle display slots. For a single transient control,
add or remove it directly instead. Images, lights and captions have their
own resource lifetimes. See the Live UI guide for the complete examples.


### Value domains and validation

The authoritative constraints for the core fields are enforced on Scene::add
and Window::apply, with whole-graph checks when a window is created or a
patch is applied. A named field is still a numeric cell, not a type-safe
enum slot. Prefer static_cast or explicit float conversion when storing a
declared enum value. Preserve exact integer values for references and flags.
Using 0.9 as an enabled value, storing a pointer in a field, or writing an
arbitrary row index is not a supported extension mechanism.

| Row and cells | Unit, values, defaults, and application notes |
| --- | --- |
| Transform: x, y, z | Logical world units, each in minus 3000 through 3000. Default x=430, y=360, z=0. With constraints, the authored coordinates may act as offsets rather than absolute positions. |
| Transform: yaw, pitch, roll | Radians, range about plus or minus one turn. Keep orientation values finite. Positive Z increasing apparent nearness is for the unrotated camera; actual pick depth is ray-relative. |
| Transform: vectorPath, viewport3D or image; morph or imageFit | Resource lanes take their meaning from shape and material. Image fit can stretch, contain or cover. Morph fraction is 0 through 1; vector endpoints use compatible paths. A viewport needs a rounded panel. |
| Geometry: width, height | Whole extents in logical units; range 1 through 5000. Defaults 160 by 60. Role does not change the meaning of these dimensions. |
| Geometry: radius, shape | Radius 0 through 2500; for an ellipsoid it is the depth semiaxis and must be at least 1. A plain ellipse does not itself create a volume. Default rounded and radius 16. |
| Geometry: clipLeft, clipTop, clipRight, clipBottom | Ordered logical clip rectangle; each zero pair disables clipping on that axis. Explicit ranges must be ordered and bounded by minus/plus 5000. Used in both rendering and hit rejection. |
| Material: material, opacity | Declared material enum and coverage multiplier 0 through 1; defaults Glass and 1. A low-opacity interactive surface is not the same concept as a disabled surface. |
| Material: red, green, blue, tint | Components and mix all 0 through 1. For explicit sRGB color use color::paint with solidColor. Light::color is a distinct linear input; don't apply the wrong conversion. |
| Material: colorField, fieldMix | Valid 1-based field token and nonzero mix, or zero plus zero to detach. Bind via color::bind to keep these two cells consistent. A field is a shared scene resource. |
| Input: action, enabled, blocks, shortcut | Action 0 or exact integer up to 16777215; enabled and blocks exact 0 or 1. Default enabled; shortcut 0 or 110 through 118. Blocking a hit requires an eligible surface and is not a callback. |
| Input: draggable, retainFocus, dragPlane, lighting | Two Boolean flags; surface/XY/XZ/YZ drag mode; four-bit SurfaceLighting mask. Retain focus makes toolbar operations possible without replacing edit focus. Ink must not take or block hits. |
| Motion: offsetX, offsetY, offsetZ | Target offsets, range plus or minus 1200; default zero. Keep authored base positions independent from transient offsets. |
| Motion: scale, response, pressDepth | Scale 0.15 to 4 (default 1), response 0 to 80 (0 snaps), press depth magnitude at most 25. Stock Liquid Glass adds its own droplet interaction. |
| Motion: fitX, fitY | Slot fit fractions 0 through 2. layout::slot defaults them to 1. They are not the same as the view's camera zoom or the app's DPI. |
| Layout: anchorX, anchorY, padX, padY | Anchor enum none/start/center/end for each axis; padding within plus or minus 1024. Anchor math and clipping do not add a separate renderer tree. |
| Layout: layerDepth, layerResponse | Arrangement relative Z, within plus or minus 1024, with its independent response 0 through 80. Useful for a mode transition that must not overwrite a clip's own Z. |
| Layout: parent, layoutKind | Parent 0 for free layout or a valid same-space tensor ID. Constrained elements use related/row/column/grid, without cycles or a ninth ancestor. |
| Content: caption, fontSize, align | Caption token 0 or an existing Scene resource; size 4 to 160, default 20. Align left/center/right. Captions are assets; a shared token updates everywhere. |
| Content: slot, columns, gapX, gapY, inset | Zero-based slot 0 to 63, columns 0 to 16, gaps and inset 0 to 500. In slot mode columns and rows must be nonzero and the slot must fit; row layout needs one row, column layout one column. |
| Semantics: group, tags, role, rows | Group/tags exact integers up to 16777215. Role is the declared semantic enum; rows 0 to 16 complements columns. Role alone does not add a behavior or an accessibility platform bridge. |
| Semantics: pinned, minZoom, maxZoom, materialDetail | Pin is a Boolean. Zoom gates between 0 and 3, with zero maximum meaning unbounded. Material detail 0 to 1, default 0.5; each material defines its interpretation. |

The numeric row-major data is exposed for inspection and carefully controlled
authoring, not arbitrary device memory access. Element::at works with Row and
a valid column; use the named fields in app code. The 8×8 fixed authoring
record is independent of 1080p, 4K, texture resolution, anti-aliasing, glyph
atlas resolution or window DPI. Enlarging it does not improve render
resolution. Resource limits include 128 tensors and 128 captions of at most
384 UTF-8 bytes, 32 color fields of at most 16 stops, 12 vector paths of at
most 40 segments and four named light slots for the regular UI. The embedded
viewport also has its own limits. A data set's total number of rows should
not be planned against the number of tensor slots.

### Actions, edits, and selection

A model selection, keyboard focus, pointer capture and text edit are
different state. A card can remain selected after focus moves to Rename.
A title can still be edited while an arrangement lifts its group in depth.
A click can be canceled even if the pressed surface looked highlighted.
Use selected/select for app selection (zero clears selection), focused and
requestFocus for the keyboard target, editing and editState for the current
text draft, and pointer for active/released/dragging information.

Use query with group, role, tagsAll, tagsAny and optional enabled to select
authored records. Filters are combined; tagsAll requires all bits and
tagsAny requires at least one when nonzero. Use mutate to apply a callback to
copies of the matched tensors and commit afterward. Keep that callback a
pure transformation of its supplied Element; arbitrary side effects cannot
be rolled back if a later validation fails. For a known batch, compose an
array of Edit records and pass it to apply. Each ID can appear once.
Invalid records, cycles, cross-space constraints or attempting to detach
the caption of an active editor reject the patch. An empty batch is a no-op.
This is atomic for the authored scene patch, not a database transaction
covering your independent document, network request, or file save.

Call frame before polling actions. takeAction consumes the window's pending
ordinary action once; it is not an unbounded queue and should have one
consumer. With App, the facade owns normal action polling. For raw
Window, handle actions by stable ID and code; using just a code is fine for
one command, but it cannot disambiguate multiple recycled cells that share
the same abstract command. requestAction is a host-mediated action request
that attempts to focus the target; it is not a synthetic pointer edge and
is not evidence about pointer geometry. It refuses zero, disabled,
non-actionable, effectively transparent and modal-excluded targets. Check
its Boolean result.

When pointer hit order is surprising, compare hovered, pickDiagnostics,
and the last successful action. A pinned overlay can outrank the scene.
At equal ray depth, ordering can choose the later tensor. A front surface
can block an action underneath even if it has no action of its own. The
built-in theme selector is another explicit possibility in the raw
window. Questions about current hit eligibility are answered by these
diagnostics; they are not answered by sorting the list of authored Z
coordinates. For drag behavior, maintain a starting model value and use
capture-relative dx/dy/dz instead of adding cumulative deltas each frame.
A released drag is not an extra click.

### Window, views, render state, and time

- **Queries and snapshots:** authored reads the current source tensor, solved
  reads resolved position, full size and orientation, diagnostics returns
  frame and allocation/state reporting, lastInput exposes the latest runtime
  input and frameNumber counts successful frames. Do not keep a live borrowed
  reference through apply or a caption write. Use an owned value if a
  comparison spans operations. validationErrors is a count, not a list.
- **Working views:** setCamera changes the primary orthographic camera.
  setViews also installs the optional secondary camera, split divider and
  cutaway ranges. The divider lies between 0.25 and 0.75. Yaw is limited to
  plus/minus 1.35 radians, pitch to plus/minus 1.05, zoom 0.3 through 3.
  Each ordered depth slab lies within the interval minus/plus 1600.
  Both panes still read one authored scene; a selection or edit in one
  does not make a duplicated document in the other.
- **Focus and layers:** setFocusShelf selects a group, lift, background
  opacity and response; nullopt clears it. arrangeDepth maps authored
  group keys to an independent Z offset and response; unmatched groups
  return to zero. An empty mapping can collapse a stack. setModalGroup
  restricts interaction, not data access, to the modal group; clear it at
  the end of the modal workflow. takeCycle reports the pick-stack cycling
  result once after a successful frame. setFlat switches to the supported
  flat rendering setting rather than rewriting every authored position.
- **Saved arrangements:** defineArrangement copies named FieldEdit targets.
  It validates fields and full resulting scene, rejects duplicate cells,
  and can replace an existing named arrangement. There may be up to 24
  arrangements, 48 bytes per name, and 1024 field edits per arrangement.
  playArrangement retargets the named fields with a response (zero snaps),
  preserving tensor identity and leaving unrelated fields alone.
  playChoreography adds a stagger and duration over those targets. Stagger
  lies between 0 and 2 seconds and duration between 0.07 and 10 seconds.
  Store both destination states; avoid hard-coded guesses about the solved
  motion if a user interrupts partway through.
- **Clock and motion:** fixedDelta accepts 0 for wall-clock timing or a
  fixed step up to 0.1 seconds. Positive synthetic Input delta drives a
  deterministic step. On an ordinary app, use elapsed seconds rather
  than the assumption that all computers run at 60 FPS. reducedMotion
  and setReducedMotion allow the same interaction with a different visual
  response. Test reduced motion explicitly, including readiness gates.
- **Output and lifecycle:** frame can write a capture and can fail to
  produce a frame without closing. A false frame should not be followed
  by a new action assertion. closed reports the native window state,
  resize requests a native extent change. Offscreen uses a fixed drawable
  rather than a swapchain. Inspect diagnostics to find the requested
  output extent versus what the runtime actually negotiated.

### Caption editing and rich documents

At the Scene phase text allocates a token, caption borrows a view, and
setCaption changes that resource without making a Vulkan window. In the
Window phase setCaption shapes and uploads updated text. To allocate a new
caption token, use Window::addText; to retire an unused one, use releaseText. Window::beginEdit requires a textField with
an editable resource, takes a snapshot, and activates native or injected
text entry. Window::insertText replaces the current selection and preserves
grapheme boundaries. backspace and deleteForward erase different sides of
the caret; caretMove moves the caret, optionally extending the selection.
selectText sets byte offsets; do not pass code-point or UTF-16 offsets.
editState includes the currently edited tensor, caret, anchor and
composition preview. setPreedit changes composition presentation without
committing it; commitPreedit inserts committed text. copySelection can cut
when requested; pasteClipboard reads from the native clipboard. finishEdit
commits by default, or restores the snapshot when called with false.
A no-draft operation generally has no useful result; use editing() rather
than assuming a click made the editor active.

For multiline use Document. It owns the UTF-8 text, normalized styled
ranges, byte boundaries, selection, typing style, revision and undo
history. The view maps wrapped lines to reusable row tensors with unique
caption tokens. DocumentView does not replace the document's data model.
Use Document::text, styles and boundaries for reading; anchor/caret and
selection identify ordered or directional ranges as needed; selectedText
borrows the slice. Use select, insert, erase, move, toggle, undo and redo
to modify state. The current caps are one mebibyte of document data and
128 undo entries. These model limits are not equivalent to the per-caption
384-byte limit. A derived display line still has to fit in the renderer's
current text budget. Do not serialize a string_view or a span obtained
from a document if another operation can invalidate its storage.

DocumentView::focus and blur control editing ownership. setWidth rewraps
lines for the new logical width. scroll moves by integer lines, scrollBy
can move fractional targets, tick advances animation and optionally
accepts wheel input. scrollPosition is current position, not an absolute
selection offset. refresh syncs the recycled view after model changes.
handle interprets a row action; accept or reject it before applying an
application-specific command. firstLine/lineCount/lines describe the
wrapped display, preedit the transient composition state. A proportional
font and combining text make "one character exactly one cell" unreliable.
Exercise adding, selecting, replacing and deleting a whole grapheme
such as a base letter plus combining accents. Test keyboard focus
preservation separately from wrapping and clipping.

### Controls, data views, and scrolling

Recipes are functions that populate Elements. A control can allocate multiple Elements, but those elements remain ordinary tensors with ordinary IDs. recipe::panel creates a passive surface, label a caption, button an action, textField a single-line input, slider a track and a movable thumb, glassOrb a volumetric Clear Glass element and viewport3D a 3D panel. sliderValue updates the thumb position; the app interprets captured pointer ratio, decides whether to quantize it, and owns the value. controls::Item is a label/action/indent description; controls::Collection owns the allocated handles, panel and group. controls::list and dialog author small control collections, show toggles visibility/optionally modality, and showRow toggles one slot. They do not virtualize a data set. When adding one to App, consider who will consume actions: either forward from App callbacks or use a raw Window loop. Do not install two independent consumers of the same action.

**Model.** data::Row has a nonzero 64-bit RowId, optional parent (zero for top level), and one cell per Column. Column::editable applies to user edits, not programmatic setCell; Column::less is an optional strict weak ordering. The default comparison is ASCII-case-insensitive, not natural number or locale ordering. Treat type, sorting display, and persistent business order as distinct. A numeric column can sort using a consistent numeric ordering and an explicit fallback for malformed strings. replaceRows validates duplicate IDs, missing parents and cycles before publishing its snapshot. find, rows, columns and children borrow from Model; do not retain the resulting pointer/reference through a model replacement. revision observes model changes. setCell returns false for an invalid row, index or nonconforming single-line UTF-8. It advances the revision only when the value changes.

**View creation.** data::View receives the authoring Scene, a shared Model and Options. Bounds determine the viewport, visibleRows sets the pool height, group and actionBase determine routed commands, pinned selects coordinate space, and elasticSpacing is opt-in. The allocation includes an extra row for fractional scrolling, headers and ancillary controls. Budget against total visual cells, not list length: 10 visible rows times 10 columns means 110 cell tensors before headers and controls. Switching an existing view to list/tree mode does not free the table's allocated visual slots. Keep application RowIds independent of IDs returned by cellTensor. For data integration check data::validText rather than assuming that a path, JSON object or newline-delimited string can always be used as a cell caption.

**View update and dispatch.** Call refresh after Window creation to paint the initial model. Run tick once per successful frame for wheel input, transitions and completed edits, and pass actions to handle. refresh may also be called explicitly after programmatic changes. mode reports projection, selected and selectedColumn describe the logical Position, offset is the first visible ordinal and scrollPosition includes fractional motion. rowCount counts the filtered or expanded visible projection; cellPoolSize counts visual cells. rowInSlot translates a visible ordinal to RowId/depth. cellTensor, headerTensor, jumpTensor, filterTensor, editTensor and scrollTensor expose physical handles; owns tests physical membership. filterText and isEditing expose local state. Accompany a physical ID with its current model identity if you store an interaction beyond its frame.

**Data operations.** show hides or reveals the view and stops hidden hits. sort and filter rebuild the order; setMode switches list, tree or table; expand only applies to a row with children. select takes a Position and, if asked, reveals it only if present in the current projection. beginEdit requires a visible writable cell. While editing, the slot holds the actual model value rather than the truncated display caption. A concurrent model replacement can leave an edit stale; commit must not overwrite a different current value just because a recycled slot still exists. Keep the app's remote conflict handling separate from this local stale-edit guard. scroll/scrollTo snap, whereas scrollBy sets a smooth target given a finite fractional offset.

**Scroll primitives.** Axis manages position, target and maximum in a caller-selected unit. limit clamps to a new maximum; seek and by choose a destination; advance moves current position through elapsed seconds. moving tells whether anything remains to resolve. first/fraction break the current position into a recycle index and the smooth offset. Reduced motion snaps. A Region combines axes, wheel dispatch, content extent and a Viewport clip rectangle. Clip is left/top inclusive and right/bottom exclusive for contains. extent computes scroll range from content minus viewport size; wheel accepts deltas inside the region, advance moves both axes and place applies the resolved offset to an *unscrolled* copy of the tensor. Don't repeatedly feed an already translated result to place. clearClip restores unbounded clip lanes. Nested scrolling needs explicit routing; a parent can accept the input when the inner region cannot scroll farther.

**Push/pull.** PushPull::tune determines travel from available gap and strength. engage records a stable logical anchor for a gesture burst. advance uses signed traveled item distance and elapsed time, and offset computes a local displacement whose influence decays with distance. The model's order and scroll position are unchanged. Use the logical order, not the rotating pool index; use reset for a layout/gesture reset or when discontinuously jumping to another scene. Verify contraction on one side of the anchor and expansion on the other; merely moving every item up the same distance is not the effect.

### Color fields, stock materials and scene lights

**Color values.** color::linear decodes an sRGB component and encoded is its inverse. luminance, contrast and readableInk take encoded RGB and internally use linear luminance as needed. Lab represents OKLab coordinates, not CIELAB, HSV or an RGB triplet. linearSRGB converts that intermediate space to linear channels. swatch maps out-of-gamut coordinates toward neutral while preserving the requested lightness and hue direction where possible; it returns requested and displayed Lab, encoded RGB and a Boolean mapped flag. Contrast against a flat swatch is useful feedback, not proof of accessibility after transparent and specular compositing. Inspect the darkest and brightest background areas and label state with more than color.

**Field authoring.** Field specifies an Axis, ordered stops, first/last bounds, phase, Repeat and autoInk. surfaceU and surfaceV use local normalized coordinates; worldZ uses depth in world units; time follows the motion-aware clock; parameter uses phase directly. Phase adds to the other input axes. Validate data before scheduling an update: stops must increase strictly from values within [0,1], a field needs at least one stop, and first must be less than last. sample computes the CPU value for preview or tests. clamp stops cycling; repeat wraps and mirror reverses on alternate spans. Scene::colorField publishes an initial definition and Window::setColorField replaces it under the same token. color::paint makes a flat sRGB material; color::bind associates the field and mix. An update can change every referring surface without rewriting individual element tensors. Rebind only if the intended association changes.

**Color Volume.** VolumeBounds supplies a center, depth half-extent, chroma scale and swatch size. Volume creates actionable swatch elements preserving the relationship between signed chroma axes and X/Y and between lightness and Z. entries/has enumerate or test identities, value returns the mapped color, move changes the authored position and stored color, drag converts pointer deltas into a horizontal chroma change, and slab makes a cutaway for a lightness range. Application code still owns which palette is approved, how it is persisted and how pinned swatches appear in accessible previews.

**Materials.** Choose neutral, accent, ink, opaque, outline, highContrast, solidColor and glass for ordinary surfaces. Clear Glass is the optically lighter material; glassOrb gives it a volume without making a separate mesh library call. Liquid Glass is raised, with chromatic highlights and an animated droplet interaction. Liquid is a different flowing material. Acrylic offers diffusion; paper and flat wood offer procedural grain. Flat wood can be light or dark; woodDark aliases the older wood value. wood::textured(Tone, Plaque) makes an actual bevelled 3D plaque with generated face and edge grain, normal and roughness textures; display it in Viewport3D. Metallic, neon and hologram looks do not create a general scene light just by being selected. Compare materials with a meaningful background, realistic text and motion. A still at maximum press shimmer and a resting still are not equivalent comparisons.

**Light.** Scene::addLight and Window::addLight allocate a world-space point source within the same four-light budget. setLight modifies a checked LightId and light reads it. Position limits are plus or minus 3000, linear RGB channels 0 to 1, strength 0 to 16, and range 1 to 1800 design units. flags rayGeometry, unlit, rayMirror and softShadow are independent. Set useful caster and receiver properties separately. A shadow on the wrong side of an object can be a world/layout coordinate issue, not a color problem. A light that never reaches a receiver because range is too short cannot be fixed by enabling hardware ray queries. Diagnose the ordinary scene and the optional effect separately.

**Ray policy.** off declines the requested UI ray effects, sceneControlled follows the scene request and always requests the effects. setRayTracing changes policy and setSceneRayTracing changes per-scene intent. rayTracingActive reports requested effect state; hardwareRayTracingAvailable and hardwareRayTracingActive observe the UI traversal variant. The startup glass::Config::uiHardwareRayTracing opt-in is distinct from setHardwareRayTracing runtime selection. Do not claim acceleration from a policy checkbox or a beautiful reflection. The embedded viewport has an independent shadow backend. Neither path implies general physically based transparent light transport, recursive glossy reflections or global illumination.

### Layout, inspection, semantics and replay

layout::relate sets the parent and anchors of a single related element; layout::slot assigns one row/column/grid slot with gaps, inset and fit fractions. Give each sibling an intentional slot. Do not use separate writes for an interdependent graph unless each intermediate graph is valid. Parent and child must share world or pinned space. Layout supplies target bounds, not an inherited 3D rotation; if two world surfaces must rotate as a unit, make that transform explicit. To reconfigure a scene, start from copies of existing tensors and edit only the fields your new arrangement owns.

BackShelfEntry associates an existing tensor with working, reference, alternate or archive tier and rank. Options control front depth, spacing, lift, response and compare/reveal locations. Construct a BackShelf after the Window. reveal and scrub move a stable entry forward; compare uses two distinct free, unanchored candidates; reset restores resting mode. Query the current order and view state to update controls. The shelf does not allocate immutable file versions or persist thumbnails or text. If historical versions must exist beyond the current session, store those in application-owned data and bind a representation to a fixed slot. The shelf should be destroyed before its non-owning Window reference.

inspect copies the named tensor's authored record and caption, asks for resolved shape, and includes resource and picking diagnostics. inspectionRows labels the eight rows. pickReason explains the enum; inspectionReport creates a textual snapshot. An inspector can inspect a selected surface while the current pointer hit refers to another object. That difference often explains a blocker, modality change or pinned HUD. CPU frame duration can include waits/present; interval is end-to-end frame cadence; optional GPU timestamp scope does not include WSI. Report allocations are not comprehensive driver memory. Record dimensions, effects, validation and adapter along with any benchmark.

The semantic tree from semantics(Window&) contains stable ID, role, name, enabled/shown/focus/selection and action. Accessibility(Window&, name) is an optional Linux AT-SPI bridge; pump it on the UI thread, observe connected and busName, destroy it before the window. A native service can be unavailable without breaking the regular app. A focusable action should have a meaningful accessible name and visible focus state. Test dialog entry/exit and focus restoration independently of accessibility transport. Rendering Unicode and receiving accessibility actions are separate capabilities; do not infer either from the other's test results.

Tape stores ReplayEvent variants: ReplayTick, batches of Edit, CaptionChange, SelectChange, ReplayViews, validated live SceneChanges, caption creation/release, and
supported internal RuntimeChange records. append collects, events reads, save and load serialize locally, play applies to the same initial scene and compatible environment. recordTo installs a non-owning Tape and enables fixed timing; detach before destroying it, or when resuming ordinary timing. A trace is not an asset archive, full desktop/IME replay, record of business logic or OS action history. RuntimeChange belongs to the trace protocol, not a portable offset-based rendering API. Prefer synthetic data for a regression trace; captions and text may expose what a user typed.

### Motion, paths and films

motion::Ease shapes a normalized fraction via ease. Track holds increasing Keyframe times starting at zero; an incoming easing mode controls the segment ending at that key. Track::at samples scalar values, wraps for a loop and can select a reduced-motion endpoint/still. Timeline::bind associates one track with a particular existing ID and field and rejects duplicates; apply samples all bindings into a single coherent patch. A motion::Timeline is not the packaged Timeline application or a complete media editor. Use ordinary data/time for progress, reserve interpolation for presentation and test interruption from a genuine intermediate position.

vector::Draw::move begins a path; line appends segments; curve approximates a cubic with an explicit segment count; close returns to the starting point; stroke and fill yield validated Path records. Path coordinates are normalized to [-1,1], stroke is relative to the smaller half extent, and a filled path needs a single connected closed contour. There is a 40-segment budget. For a morph, match segment count, winding/sequence and roles of the corresponding points; the API verifies count and fill rule, not artistic or topological quality. Scene::vectorPath/vectorMorph stores reusable definitions and motion::path authors an element that uses one. field::morph is a normalized interpolation. This subsystem is not a general SVG parser, illustrator or vector editor.

ReadyTransition::start enters forming when appropriate; ready signals the host has a destination; fail returns toward origin if still forming or waiting; reset clears the state. tick returns Stage, morph, burst and destination-visible flag. A host task can finish before the visual formation, or much later; avoid inventing readiness to make an animation finish on cue. Reduced motion can jump to a state but must not ignore whether the destination is ready. This helper does not build the actual second framebuffer, run a network request or transform a raster asset. Decide what cancellation means in the host, and make the failure/return state actionable.

film::Film owns a scene and actor bindings. add, box, ellipse, path, label and segment author ordinary elements; attach follows a parent actor, track binds a scalar lane, move takes positional PoseKeys, visible gates a time range, and say adds speaker/caption bubbles. Call the rvalue-qualified run with std::move when the story is authored. Test deterministic seek and several intermediate frames. The separate IllustratedFilm subsystem can use linked original SVG art, with different drawing semantics and runtime options; compiling it does not make its backend Vulkan or add arbitrary SVG shapes to Tensor Scene. Keep its source-only dependency setup separate from the standard App kit.

### Viewport3D lifecycle

Allocate a viewport through Scene::viewport3D(Model, Settings), then attach the resource through recipe::viewport3D. One rounded panel binds to each resource. If the same model needs independently adjustable orbit cameras, allocate independent resources; two workspace lenses showing the same Tensor panel do not create two internal cameras. Give it a nonzero action when it needs interaction. The host chooses which viewport OrbitGesture can receive and accepts mesh hits on actual pointer actions. viewportHit answers which surface is under the current logical pointer and viewportExtent reports the backing framebuffer after rendering; neither is a copy of the authored rectangle nor a durable data selection.

A Model owns Part, Triangle and Texture arrays. Triangle carries three Vertex corners and a one-based part. A Vertex supplies model-space position/normal, two UV sets, color and tangent. Part controls transparency, sidedness and material values; MapView selects texture/UV, scale/offset/rotation and map strength. Texture stores packed RGBA texels and sampling choices. Default declarations are listed later in this manual. Treat a PBR assignment as data interpreted by the supported renderer, not as a way to attach an arbitrary Blender node graph. Asset stores imported clips, rigs and variants along with its Model. Use openAsset for .glb, .gltf or .fbx metadata; loadGlb is the convenience model API. fit creates a starting Orbit based on model bounds.

Asset::pose takes a zero-based clip, elapsed seconds and loop flag; sample once per frame when views must agree. setViewportPose uploads changed posed triangles for the same topology. replaceViewportModel is the heavier resource replacement when topology/materials change; do not fake a topology change via a pose. setViewport adjusts camera, lighting, selection, exposure, grid or resolution. viewportSettings and viewportModel borrow resource details; copy before replacement or other mutation. When benchmarking an animated viewport, measure actual pose sampling and uploads as well as rendering. A static view may reuse its cached frame and gives a misleading performance estimate for an always-moving scene.

### Glass runtime and original engine

In the older Glass runtime, Rect is top-left based and Point for a label is a baseline. Its NodeId and ActionId are not the Tensor ID and Action pair. Scene::panel, label and button author the older formats; setText and setEnabled exist on the Scene and live Window. Settings select assets/title/validation; takeAction returns an ActionId; interaction is the state snapshot, emphasis and themeWeight query interpolation. Rendering with its older ASCII-oriented resource budget is distinct from the Tensor Unicode path. Use the source route for the older shader bundle. The Calculator uses a custom shader set and its own arithmetic rather than a general public App control.

glass::Runtime owns its implementation and cannot be copied. Config selects asset location, title, shader set, key mapping, validation, float64, output and optional timing/ray/offscreen capabilities. A selected shader set and its expected GPU buffer layout must match. Tensor supplies its own shader set and disables mandatory float64. Runtime::update, state, viewportData, writeViewport and updateFont are low-level protocol methods; use Tensor resource methods instead of inventing offsets. state is a borrowed span. setTextEntry activates native Unicode input, takeTextEvents drains it, clipboard gets/sets plain text, textKeyFilter intercepts a native key and x11Window is a platform handle only where applicable. lastInput, diagnostics, fixedDelta, resize, closed, frame, validationErrors and executableDirectory support the app loop, instrumentation and packaging. The hardware query methods report runtime state, not RT core utilization or physical HDR panel signal.

The source-only Application, Renderer, Scene, Materials, Math, Input and Text families belong to the original renderer and pipeline. Application/Engine/Window own loop and input; Camera and OrbitController describe the original camera; Renderer and TextOverlayRenderer render the original scene and text. MeshFactory, Panel and the original Scene describe source geometry. Text includes font selection, glyph metrics/outlines, shaping, MSDF, atlases, batching, buffers and renderer integration. They are not the Tensor editor, and a source header is not a promise that an installed target links its non-inline implementation. Build the corresponding source target for source-only interfaces. The optional Core timer declaration is present among the installed headers, but check which target owns a non-inline definition before assuming an SDK link will resolve it.

### Applied design recipes

These recipes are sequencing guides, not additional classes. The names in
the developer-owned model are suggestions; the methods they call are from
the SDK. Each recipe includes an acceptance check so you can tell a correct
implementation apart from one that only looks right in a screenshot. The
complete app listings later in the manual show the surrounding entry point,
asset lookup, frame loop, and action handling. You can first run the
closest reference program, then make the smallest change that turns its
feature into part of your own app.

#### Build a preferences editor without leaking draft values into app settings

Start with a preference value in your application state. For example, an
ordinary display-name setting needs a committed string, a validity rule
such as non-whitespace and a length budget, and an error description the
user can understand. Pick a separate caption ID for the input and a
separate label for the validation message. Sharing either caption between
both controls would update both displays and make the origin of a text
change ambiguous. An App label, input and apply button fit the basic case.
Leave complex settings persistence outside the click handler. The handler
can validate synchronously and submit a verified value to the persistence
layer, while the display continues to handle redraw and input normally.

Consider four states: showing the committed value, editing a draft, applying
a valid update, and presenting an error. App::text is the live input
caption, so exposing it through a settings getter while the user is editing
would accidentally propagate draft values. Instead, read it at the
intentional Apply boundary and copy to an owned string. Verify that the
actual value the user saw and the value being applied are the same. If the
draft is invalid, leave the committed model unchanged and use a separate
status label that describes how to fix it. A Cancel command should discard
the draft or restore the committed value; simply requesting keyboard focus
somewhere else is not the same as canceling. If you also use immediate
scroll/keyboard navigation, decide whether moving away accepts the text
for display only or actually saves the setting. Do not bundle those two
decisions into a native focus event.

If a save is asynchronous, use a request generation or another stable
identifier to match the result with the value submitted. An old response
should not change a model that a newer Apply already superseded. Do not
block the Window loop waiting for a worker. Queue data back to its owner
thread before using App or Window methods. Put a visual confirmation near
the control, and move the error text into a state the user can inspect via
keyboard or accessible semantics rather than a brief red tint alone.

Acceptance: set a draft, press Escape, and verify that the visible caption
and committed setting return to their pre-edit values. Then enter a valid
new name, click Apply and assert the exact string is delivered once. Press
Apply again with an invalid value and assert no persistence request. Add
a fake slow save in a test model and deliver acknowledgments out of order.
Test with at least one combining grapheme and check that text selection is
measured in UTF-8 bytes, not code-point count. Begin with the ManualMixed
program for the bridge between the click callback and the live editor.

#### Make a spatial timeline that still behaves like an editor

Put the timeline's durable state in the application: clip identifier,
track identifier, start time, duration, label, and whichever take or
variant is active. A Tensor ID represents a clip only for the lifetime
of this view. If you eventually recycle visible slots, it must not become
your stored clip ID. Author three track rails and their group membership
before allocating labels and controls. Keep the edit command as an
action code distinct from the clip's persistent identifier. At first,
keep one caption token and one tensor for each visible editable clip.
Use explicit world coordinates or constraints as appropriate; a visual
parent relationship does not automatically implement an underlying
time scale. Define the mapping from seconds to design X in the application
and apply the same mapping for layout and hit-driven edits.

When the pointer captures a draggable clip, record the original start
value and the physical slot's current clip identity. As the pointer moves,
convert capture-relative world delta to a timeline position. Avoid adding
the full delta to the last preview on every frame; that produces accelerating
drift with repeated frames at the same pointer position. Choose the
specific drag plane that corresponds to your editor. If a projection is
too oblique for reliable interaction, give the user a flatter editing view
rather than treating every pointer movement as a valid time coordinate.
Make coarse snapping and free motion deliberate modes. On release,
write only the intended clip movement, not unrelated fields such as its
title or thickness. If the active slot changed identity during scrolling,
do not accept the old gesture as a new clip command.

Expand and collapse are presentation operations. Hand an arrangement a
field patch for the group offset and layout values that belong to that
mode. Do not create new tensors to represent "the same clip but bigger",
because a draft and focus are tied to the original ID. If an unrelated
inspector panel must stay visible, pin it and group its actions separately.
Test animation retargeting by pressing collapse while expansion is still
in progress. The visible geometry should start from its current pose, and
the underlying clip start, duration and displayed value should remain
whatever the editor currently owns. A label hidden by a cutaway is not
necessarily deleted or deselected; explicitly decide what keyboard
actions should still be allowed in that view mode.

Acceptance: open a three-track scene, choose a clip from the middle track,
rename it and expand the group. Move it while the layout is expanded,
collapse while its caption is still being edited, and verify the same
stable ID, model timing, focus and caption survive. Inspect authored
versus resolved geometry at the middle of the transition to tell
interpolation from an unexpected data write. Compare reduced-motion mode:
the endpoint and edit state must match even though the sequence of
intermediate poses differs. The Shader-free Timeline and Studio sources
are useful starting points; neither requires a custom effect shader.

#### Build a data browser that can survive large and changing input

Choose a stable application key before wiring the UI: a record UUID
converted to a local stable RowId, a numeric database key or an explicit
application mapping. Do not hash and truncate an arbitrary 64-bit key
into one float. If the UI shows a tree, calculate parent IDs in the
data model, not from indentation depth or a display string with spaces.
Validate a complete snapshot, including referenced parents, before it
becomes the live model. Choose a policy for updates arriving while a
cell is being edited. The built-in stale edit guard protects the same
cell's local old/new values; it does not merge two text edits from
different collaborators. Mark conflict state in the model and choose
whether to retry, keep both revisions, or ask for user intent.

Estimate the visual allocation independently from the record count.
Tens of thousands of ordinary records can occupy a small scroll
viewport if the backing data is application-owned and only visible cells
become tensors. More *visible* rows and columns allocate more physical
controls and unique captions, however. A very wide table that cannot
fit in the current cap needs fewer displayed columns, paging, or a
purpose-built horizontal viewport. A clever data model does not raise
the fixed frame pool by itself. Use dimensions that keep the cell
readable at the smallest supported window. For a numeric or locale-aware
sort, create a comparator that deals consistently with missing and
nonmatching values; never mutate model rows from inside the sort
comparison.

A good test data set has a full range of edge cases, not only ascending
labels. Include repeated sort values, a tree row with children, a
selection outside the viewport, an invalid parent in a rejected snapshot,
long graphemes that cannot fit in the display label, and a read-only
column. Observe what happens when the user edits a cell, filters it out,
and reopens the filter. Distinguish an invisible selection from a fully
cleared one. Confirm keyboard focus is moved deliberately when a cell is
recycled. If the model stores different canonical and formatted values,
do not use a truncated view as the source for serialization or comparison.

For scrolling, pick a consistent physical interval between rows and
translate by an Axis unit appropriate to the view. With elastic spacing,
limit maximum deformation to what the available gap permits. Feed
PushPull actual displacement and time instead of the raw scroll-wheel
value. Disable neighbor effects when geometry is too dense or motion is
reduced. Extend the view with a clear status showing filtered count,
selected identifier and total count if those are distinct concepts.
Do not add thousands of tensor objects just to make a scrollbar report
the full record range; scrollbar state belongs to the app's logical
extent.

Acceptance: given a large model, jump to an exact row, select and edit a
cell, then filter/re-sort without losing or recomputing its RowId.
While a draft is open update the same cell via Model::setCell and confirm
the stale draft cannot clobber it. Resize or change layout and inspect the
reported pool size. Confirm it does not grow in proportion to the model
size. Send a wheel gesture in a region and outside it; only the correct
region should respond. Check clipped partial rows for both draw and
pointer eligibility. Data Lab, Scroll Lab and the data-view tests show
these cases without depending on an external database.

#### Design a readable glass panel instead of a color-only effect

Start with the interaction and typography, not optical settings. Decide
which element is the action, which is description, and which is
decorative. The decorative layer ordinarily has no action and should
not block the intended target. Author separate regular and high-contrast
states or choose stock Material::highContrast where legibility is more
important than realism. Use a normal rendering theme during the
initial placement test so a contrast issue is not mistaken for an
event-routing issue. Mark the label as an explicit caption and give it
a sensible layout; don't rely on a bright edge to mark the control
as primary. A button should be understandable when the user arrives
via keyboard and never sees its hover shimmer.

When moving to optics, compare a transparent Clear Glass surface
with a raised Liquid Glass control on the same background. A truly
flat single-color backdrop cannot make refraction as obvious as a
structured one. Use a local internal visual target like a colored band
or sloped scene surface, not an assumption that you can sample the
desktop behind the native window. Increase tint and materialDetail only
as far as needed to make purpose and depth legible. Test in several
themes. On a busy bright area an ostensibly white caption can blend in;
the CPU estimate from readableInk is not a replacement for checking the
actual rendered backdrop and its changes while pressing or dragging.

If an optical control sinks and deforms while held, keep the actionable
area stable enough that a user moving only a little does not unexpectedly
lose the click. The stock Liquid Glass path maintains nominal input
geometry. Verify the object's visible motion and its final state
separately. A raw capture triggered at release will show a different
glint from a midpoint or fully settled state. For a reference capture,
measure how many deterministic ticks elapse between each edge and the
capture. State whether reduced motion was enabled. To check a material
change, capture the same camera and exact timing rather than retaking
a casual screenshot from unrelated settings.

When deciding between flat and textured wood, ask whether depth and
edge normals are part of the actual UI. A flat wood surface with grain
is cheap and aligns with ordinary text. A closed bevelled plaque that
is lit from the side benefits from the mesh version. Place it in an
embedded viewport; plan picking and control appearance so its internal
mesh is clearly aligned with the external panel action. If the button
needs to be reachable by keyboard, use the normal action mechanism as
well as any pointer-specific internal mesh selection. The textures
and bevel do not change the app's semantic control role.

Acceptance: run Material Lab and Liquid Glass Lab with the same renderer
conditions, verify the three distinct types (Clear Glass, Liquid
Glass, and Liquid), and look at motion and readability. Press inside
and release outside, then press inside and release inside. Assert the
callback count, not just the deformation. Compare reduced motion in
the same state. Check that color cues remain usable with flat or
high-contrast alternatives and that your main action is still reachable
without the pointer.

#### Put a rigged character or model inspector inside an ordinary UI window

Start with the model pipeline separate from the Tensor pipeline. Import
a known fixture and check how many parts, textures, clips and rig joints
the asset reports. A successful parse does not guarantee the artist's
desired reduction, alpha behavior or material semantics. Compare the
asset against the supported importer matrix. If a file depends on
unsupported texture compression, convert the asset before integration.
If it has a complicated material network from a DCC application, bake
a supported base or normal texture rather than expecting opaque authoring
nodes to load. Keep trusted models and dependencies in a clean app asset
directory with relative resource locations preserved. For a packaged
app, use your executable-relative data path or an explicit file picker
rather than loading from a development working directory.

In the authoring phase choose a viewport's size independent of the
model's scale. Set its initial Orbit using fit or a known pose. Keep
exposure, floor and grid decisions in Settings, not in the mesh vertices.
Give an inspector buttons or a data view outside the viewport to select
a joint or clip. A clicked Part is a primitive identity, not necessarily
a rig joint. Store a separate mapping if your tool needs to connect
those concepts. Animating the same asset in two independent viewports
might use two camera settings and one sampled pose. If only one mesh
panel is needed and you have two outer lenses, let them render/pick
against the same world panel resource rather than allocating a redundant
model just to show another workspace angle.

Update the pose only while playing or on a requested seek. Avoid encoding
animation time by incrementing one unit per frame: it runs too fast on
a high-refresh display and too slowly during loading. Accumulate elapsed
seconds and keep animation and UI clocks aligned when a deterministic
test requests a specific sample. Use setViewportPose within the same
topology. Switching material variants or replacing the scanned model is
a separate operation and may reupload associated models/textures.
Frame timing for a resting viewport does not represent performance
while animating. Compare measurements with both resolution and motion
documented. Start with a modest backing resolution and measure a genuine
editing or orbit interaction before increasing it.

When adding a 3D key light, distinguish the viewport light list from
global Tensor UI lights. A viewport light lights its model; a UI light
can light ordinary workspace tensors. Selecting the latter does not
independently supply illumination inside the model. Test fallback
renderer behavior and check the right ray-query status property for
your benchmark. If a hardware-compatible backend is active, document
what it accelerated. Primary mesh rendering and viewport shadows need
not use the same traversal path. UI ray reflection opt-in does not prove
a hardware shadow path within the viewport.

Acceptance: verify a sample fixture using its import-only report, run a
graphical window, pick a named part, and then seek halfway through an
animation. Assert that the expected surface changed while the resource,
panel and part identity stayed stable. Drag to orbit without dislodging
the outer Tensor geometry. Exercise a workspace cutaway or occluding
panel to confirm both rendering and interaction clip together. Deliberately
test on a device without the requested ray feature and validate usable
fallback. Use ORBIT's complete source as a reference for separating
import, renderer settings, mesh hit and animation.

#### Make a loading animation with honest readiness and a safe failure path

Make the transition a view of application state, not the owner of the
action. Start by representing an asynchronous operation with an explicit
request identity and states such as pending, ready, failed, and abandoned.
On a click, record the active request, prepare the ordinary source view,
and begin forming the stock effect in ReadyTransition. The app should
keep a way to quit or cancel useful throughout. If animation elapses
before the result, enter a purposeful holding shape and show text such
as "Preparing preview". Avoid displaying a progress percentage unless
the underlying task can report one. If the result arrives early, it
can be recorded now but revealed at the correct state transition.

Prepare the destination data independently of the visual gate. A
simple showcase can preauthor a second group of hidden Tensor elements
and reveal them when destination becomes true. For heavier future
rendering, prepare scene data or an app resource, and publish only
after it has been constructed. ReadyTransition does not allocate
a separate render target for arbitrary visual content, nor does a
button callback automatically load assets on a separate thread. If
you require more than stock Tensor scene transitions, choose the
resource boundary explicitly and do not present it as a built-in
effect of the state machine.

On failure, fail the active formation or wait state and restore
source visibility/focus. If work completed for an abandoned request,
discard that result rather than restarting an old transition.
With reduced motion, hide the nonessential plane shifts or
sparkles but keep the same readiness, error, and retry decisions.
Some operations can be available immediately while their visual
reveal is still playing; decide whether the destination controls
can receive keyboard or pointer input at that moment, and make the
choice consistent. A visually hidden layer should not steal
focus from an error message or the only Cancel control.

Acceptance: exercise a dependency that completes immediately, one that
completes after holding, and one that fails. Inject exact delta and
assert which stage appears, including final defaults and first
response to retry. Run the same tests with reduced motion; do not
assert a millisecond-by-millisecond position if the reduced mode
correctly snaps. Test a stale callback after an explicit cancel, and
repeat quickly to confirm the sources can't accidentally activate a
destination control while the request is still pending. Motion Lab
demonstrates the reusable shader-free transition shape and state.

#### Capture a useful report for an intermittent rendering issue

First write reproduction steps based on observable actions, not
a theory about why the symptom occurs. Start with the exact app,
the relevant scene demo and output dimensions. Determine whether the
problem appears on running the library from your project, on package
staging, in a clean runner outside the development environment, or
only in a given graphics mode. If you cannot reliably start the app,
confirm dependency resolution and asset layout before looking at
frame timings. If it starts with a black or clipped surface, record
whether you see the same result through the runtime's own capture.
A desktop window capture from an unrelated presentation path can have
different timing and may not reflect the GPU draw you intended to
inspect.

For a picking issue, note the world coordinates, pointer state,
active pane and whether there was a pinned or modal element. Log
authored bounds and resolved bounds from the same frame. Add a
second controlled scene with only two overlapping surfaces, so you
can see if the nearest-ray, pinned or blocker explanation matches
the scene. If the port adds a camera or clip interval, move one
variable at a time. Use frame numbers or a deterministic Tape to
compare an identical input sequence. Do not copy production private
text into a bug report; reproduce with a synthetic caption or typed
phrase and verify what the trace will include before sharing.

For a performance issue, record whether a real swapchain is
presenting, and whether your number is rendered GPU time, CPU
observed call duration or full frame cadence. Use a workload that
really animates if you intend to measure dynamic UI. Offscreen tests
may avoid scheduling and compositor overhead that a desktop config
cannot avoid. Fixed viewports also have an independent resolution cap:
native 4K drawable size does not imply every embedded view renders
at 4K. Report median and a tail metric when measuring latency, with
GPU, window system, build mode, output size, validation state, effects
and flags. Quantify fallback mode separately. If HDR is at issue,
verify the application negotiation and the display's actual signal
and distinguish capture values from display calibration.

Acceptance: a second developer should know which inputs to replay,
what asset and program revision to use, and what result would mark a
failure. A useful report includes one short reproducible sequence and
its observed actual result, rather than requiring a video of the user's
entire environment. Present performance counter numbers only after
citing the conditions and isolate platform-dependent tests. If a
parallel test fails but a serial run passes, record both outcomes
rather than suppressing one as presumed noise. A repeatable minimal
test has more diagnostic value than a yellow or green "GPU" badge.

#### Keep a useful record of UI state without serializing rendering internals

Separate durable state, recoverable session state and a temporary test
recording. Durable state means the user's real document, selected tool
options that should carry across launches, and model relationships.
Recoverable session state means a camera pose, last open panel, current
sort order or collapsed group. A recording means a particular interaction
sequence against a known starting scene for diagnosis. These are three
different artifacts. Saving the Tensor array can be a debugging aid,
but does not reconstruct its caption tables, material resources, view
configuration, or the application data needed to make the scene useful.

For durable state, use application IDs and versioned structured data.
For example, save which clip should appear on which track in your
editor file; recreate the visible Tensor IDs from those relationships
when reopening the file. Save a color intent as requested OKLab or
an explicitly named sRGB color model rather than as a generic triple
with no interpretation. For serializing document formatting, capture
the text and style ranges together. In your loader, validate offsets
against the document's grapheme boundaries and confirm that the style
values are supported. Saving a renderer's line breaks instead would
make the layout brittle when fonts or view width change.

For recoverable state, store semantic values you can validate on startup.
The API already defines camera and depth limits. Clamp or reject an
outdated setting according to its real effect. If a saved selection no
longer exists, choose whether nothing or a meaningful surviving item
should be selected. Do not reassign a stored numeric Window Id to a
different element by accident. Give users a reset-view command. For an
editing application with several layouts, a user who returns at a smaller
window should still be able to navigate to the work item. Pinned controls
may help, but they need an explicit composition that fits the design
space; simply copying an old world pose into screen coordinates does not
make it responsive.

For diagnosis, record using a Tape only after aligning the initial scene
and feature options. Save the minimum sequence that reproduces the issue
and note which events are outside the Tape contract. If reproducing a
problem requires that a rig has a certain pose, prepare it explicitly
in the test fixture before replay rather than assuming the trace includes
it. A scene can look identical to a user but differ internally if the
font set or slot creation order changed. That is why the initial model
and scene reconstruction are part of a deterministic repro, not just
the list of input events.

Acceptance: save a project, create a fresh Window with different tensor
allocation order, and reopen the project. Durable selections and text
must still refer to the same model objects; any unsupported session
option should fall back without corrupting those objects. Save a
separate short Tape from a synthetic reproduction and play it against
its actual original application fixture. Those two tests verify
different guarantees, and neither test should be replaced with a visual
check of the final screenshot.

#### Plan a clean SDK upgrade

Test an SDK change at the place a downstream developer will first
encounter it. Build an app against the old kit, save a representative
user document and preferences, then configure the same app in a new
directory against the new kit. Do not point one build at two kit
prefixes and assume CMake will select the desired libraries. The
consumer should discover the relocated configuration, resolve matching
dependencies, link and launch without consulting the engine source.
Use a prefix containing spaces to catch incorrect argument and resource
quoting. Keep upgrade instructions specific to the actual consumer
workflow instead of making every app author regenerate Vulkan shaders.

Run the installed build from a different working directory and confirm
that the staged kit assets are present, then test deployment independently
from development dependencies. Update the RoadBook only when the
onboarding sequence changes. Update this reference and the appropriate
reference listing when a default, type or cap changes. If an existing
demo relies on older expectations, document the compatibility boundary
rather than implying the source APIs, installed targets, and every
archived preview are interchangeable. Do not infer a native Windows
deployment from setting a Windows target triple. Use each platform's
own packaging smoke and a real graphical check where relevant.

Acceptance: the clean downstream app still opens, handles one real
action, and uses the expected new or preserved behavior. Verify the
installed reference corresponds to the installed header set and that
the sample source genuinely compiles against that package. A green
in-tree build is valuable but cannot substitute for this consumer test.

## Subsystem guides

These chapters fold the feature guides into one reference. Code using
variables such as scene, window, or resource is a focused fragment unless
it provides a complete entry point. Use the standalone examples and
reference programs in Part V for full wiring. Commands in these chapters
starting with a SpatialUI preset are source checkout commands. For working
directly with an installed SDK, use the CMake project in Part V instead.

The guides retain selected implementation and verification observations. A
test result in a guide describes its stated workload and environment, not
a universal claim or a performance target. The signatures, defaults, caps,
and build routes in this manual take precedence over older preview notes.

- [Source builds: Debian and Windows](#guide-platform-builds)
- [Spatial views and arrangements](#guide-spatial-views)
- [Shader-free Timeline workflow](#guide-timeline-0.6)
- [Live tensor lifecycle, image assets and reveal sidebars](#guide-live-ui)
- [Back Shelf navigation](#guide-back-shelf)
- [Shared scrolling and neighbor deformation](#guide-scrolling)
- [Virtualized table, tree and list](#guide-data-views)
- [Multiline document editor](#guide-document)
- [Color Volume and field painting](#guide-color-volume)
- [Tensor material catalog](#guide-tensor-materials)
- [Clear Glass optics](#guide-clear-glass)
- [Liquid Glass optics and gesture](#guide-liquid-glass)
- [Volumetric PRISM example](#guide-prism)
- [Vector motion and ready-gated transitions](#guide-motion-lab)
- [Tensor vector-film workflow](#guide-vector-film)
- [Optional illustrated SVG film](#guide-illustrated-film)
- [Viewport3D lighting, materials, mesh and rig imports](#guide-viewport3d)
- [Ordinary UI lighting and optional ray queries](#guide-tensor-lighting)
- [HDR10 output and captures](#guide-hdr-output)
- [Studio inspector, semantics and replay](#guide-studio)
- [Legacy Glass compatibility toolkit](#guide-glass-toolkit)
- [Integration testing and capture](#guide-glass-testing)

<a id="guide-platform-builds"></a>

### Source builds: Debian and Windows

These are source builds. Presets enable the Tensor and Glass SDKs, the original
renderer, the native GPU demos including ORBIT, and the optional Quiet Pond
SVG player. Shaders, fonts and demo models are staged next to the executables.
Do not move only an executable away from its staged files.

#### Debian 13 (Trixie), amd64

Install build dependencies:

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build pkg-config glslc \
  libvulkan-dev libglfw3-dev libfreetype-dev libglm-dev libpango1.0-dev \
  libfontconfig-dev libglib2.0-dev libgtk-3-dev libatspi2.0-dev \
  libgdk-pixbuf-2.0-dev libharfbuzz-dev libvulkan-memory-allocator-dev \
  libgl-dev librsvg2-dev libcairo2-dev
cmake --preset debian
cmake --build --preset debian --parallel 2
./build/debian/bin/viewport/SpatialViewport3D --model examples/assets/rig-prism.glb
```

Run `ctest --preset debian` from a graphical session with a working Vulkan
driver. For a headless machine, install `xvfb xauth mesa-vulkan-drivers` and
run `xvfb-run -a ctest --preset debian`. This uses the software Vulkan device
if there is no hardware driver. Debian 12's stock GLFW does not meet the
GLFW 3.4 requirement; this preset targets Debian 13.

#### Windows 10/11 x64, MSYS2 UCRT64

Install [MSYS2](https://www.msys2.org/) and open its **UCRT64** terminal. Update
with `pacman -Syu`, reopening UCRT64 and repeating if directed. Then run:

```bash
pacman -S --needed \
  mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,pkgconf,shaderc,glfw,freetype,glm,pango,fontconfig,gdk-pixbuf2,harfbuzz,vulkan-headers,vulkan-loader,vulkan-memory-allocator,librsvg,cairo}
cmake --preset windows-ucrt64
cmake --build --preset windows-ucrt64 --parallel 2
ctest --preset windows-ucrt64
./build/windows-ucrt64/bin/viewport/SpatialViewport3D.exe --model examples/assets/rig-prism.glb
ctest --preset windows-ucrt64-gpu
```

Run from UCRT64 so the dependency DLLs on its PATH remain available. The
`windows-ucrt64` test preset runs portable model/texture/rig import checks
without a display or Vulkan device; the `windows-ucrt64-gpu` preset also
opens Vulkan windows and needs a working graphics driver. Native Windows
UI Automation and IME preedit are not implemented. The Tensor semantic
tree, shaped text, and GLFW character input remain available. AT-SPI and
GTK/X11 IME are Linux desktop integrations.

#### CI and troubleshooting

The source checkout includes a build matrix at .github/workflows/platform-builds.yml. Debian registers the graphical checks through Xvfb; Windows registers portable checks and installed-SDK deployment smoke. Native Windows GPU checks still require a machine with a working desktop Vulkan driver.

If CMake reports a missing `glslc` on Windows, check that you are using the
UCRT64 terminal, not the MSYS or MINGW64 environments. In either setup, Vulkan
development libraries are needed at build time, and a Vulkan-capable graphics
driver is required to actually open the GPU demos.

<a id="guide-spatial-views"></a>

### Spatial views and arrangements

| Feature | API and behavior |
| --- | --- |
| 9. Focus shelf | `setFocusShelf(Shelf{group,lift,backgroundOpacity,response})` adds a GPU-resolved Z offset to that group and dims, rather than hides, the others. Passing null clears it. Authored values, focus and selection are untouched. |
| 10. Cutaway | `Views.first` and `Views.second` are inclusive world-Z slabs. The actual ray intersection is clipped; the same cut removes the pixel and pointer hit. Pinned UI is exempt. This is a cutaway for the current planar scene, not volumetric mesh slicing. |
| 11. Semantic zoom | Author `field::minZoom` and `field::maxZoom` for detail/overview tensors. A zero maximum is unbounded. Each lens independently draws and picks the elements allowed at its zoom. |
| 12. Shared-scene cameras | `setViews` takes a primary camera, optional second camera and divider. Both render and pick from one resolved tensor stack in one window. Edits update both immediately. These are two orthographic views, not separate scenes or OS windows. |
| 13. Screen-pinned controls | Set `field::pinned`. That tensor is projected in screen space, above the world scene, and stays addressable despite camera, dual view, zoom or clipping. Its layout still runs. |
| 14. Depth-aware input | Normal click is visible-front-first. `cyclePickKey` (U by default) selects another eligible overlapping tensor and `takeCycle()` reports the ID without activating it; repeats cycle and wrap. Drags lock a plane at press: surface, world XY, XZ or YZ. Parallel rays yield no valid drag. |
| 15. Responsive constraints | Layout helpers support edge and sibling anchors, viewport/parent fractional fit, rows, columns and equal-cell grids, padding and gaps. Parent graphs are validated for cycles, bad references, excessive depth and mixed coordinate spaces. Parents contribute target bounds, not an inherited 3D rotation; independently animated children can use their own response. |
| 16. Named arrangements | `defineArrangement(name, FieldEdit...)` saves a field patch; `playArrangement(name,response)` atomically applies it. Patches keep IDs and omit any values they shouldn't overwrite. They are in-memory definitions, not project persistence. |
| 17. Interruptible motion | The GPU eases position, size, shortest-path Euler angles and depth from the **current resolved pose**. Retargeting changes the destination without rewinding. Zero response or reduced motion snaps. Camera toggles are immediate, separate from tensor-pose transitions. |

The anchor graph is bounded at eight ancestor links. The current
scene owns up to 128 tensors and 128 UTF-8 captions. The compositor has a
bounded transparency path; do not assume arbitrary order-independent
transparency. Batch edits are on the UI thread, and typography is governed
by the current caption and shaping limits. Ensure keyboard focus and
shortcut availability actually match the visibility of your application.

The spatial suite checks frame pixels and click results, edits one tensor through two views, verifies that HUD controls ignore camera changes, tests a captured XY drag when its tensor changes depth, and asserts an interrupted position-and-rotation transition. Timeline and Workbench do not load any app-provided shaders. See [roadmap.md](docs/roadmap.md) for the remaining features.

<a id="guide-timeline-0.6"></a>

### Shader-free Timeline workflow

The Timeline demonstrates meaningful depth without an app-specific shader.
Tracks, clips, playheads, labels and the toolbar are ordinary tensors. The app
links `SpatialUI::Tensor` through `spatialui_use_tensor()` and uses the SDK's
unmodified renderer and picking pipeline.

#### Try it

After building with the [platform instructions](#guide-platform-builds), run
`build/linux-tensor/bin/timeline/SpatialTimeline` (adjust the build directory
and add `.exe` on Windows).

1. The flat timeline shows **Video**, **Narration**, and **Music**. Click a
   clip to select it, or Tab to focus it. Drag sideways, or press Left/Right
   with a clip focused to nudge it by a quarter second.
2. Press **1** to see all three tracks at different Z depths. Press **1**
   again to restack them. Press **8** to pull only the focused or selected
   clip's track forward while the other two stay visible behind it.
3. Press **2** to rename the clip. Text supports shaped single-line UTF-8,
   selection, and clipboard editing. Enter commits; Escape cancels.
4. Click **Collapse track** while editing. Both the in-progress text and
   keyboard focus stay on the original clip. You can also commit first
   and press **8** to collapse from the keyboard.

5. Click **New clip** to add to the selected or focused track. **Remove selected**
   deletes the clip without recreating the window. Editing another clip keeps
   its caption draft and keyboard focus.

**3–7** toggle the existing shelf, cutaway, detail zoom, dual view, and compact
arrangement. **T** changes theme; **M** toggles reduced motion; **Ctrl+Q**
closes the app. No video or audio decoding, project saving, or export is
provided. The track colors show example audio levels.

#### Verification

```sh
ctest --test-dir build/linux-tensor -R 'tensor_timeline_workflow_gpu|tensor_workflow_gpu' --output-on-failure
./build/linux-tensor/bin/timeline/SpatialTimeline --self-test --capture timeline-proof.ppm
```

The first test drives the actual application through GPU pointer input and
toolbar keyboard actions. It checks all three depths, pointer drag, keyboard
nudging, single-track expansion, renaming, collapse with a live draft, focus
preservation, picking the same ID at the new position, and live addition and
removal without interrupting another clip’s edit. The second test
independently checks exact queries, rejected atomic batches, depth mapping and
draft identity through the public API. The optional capture shows the edited
collapsed view.

<a id="guide-live-ui"></a>

### Live tensor lifecycle, image assets and reveal sidebars

#### Create and remove tensors while the window is open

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

#### Images as native tensors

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

#### Sliding reveal sidebar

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

<a id="guide-back-shelf"></a>

### Back Shelf navigation

`SpatialUI/Tensor/BackShelf.hpp` adds a reusable world-depth presentation to a workspace. The application gives the shelf the IDs of its own existing tensors. It declares which IDs are working content, references, alternates, and archived versions. Within a tier, smaller ranks sit nearer the viewer; ties follow registration order.

```cpp
using namespace spatialui::tensor;
const std::array<BackShelfEntry, 4> entries{{
    {current, BackShelfTier::working},
    {reference, BackShelfTier::reference},
    {alternate, BackShelfTier::alternate},
    {older, BackShelfTier::archive},
}};
BackShelf shelf(window, entries);
shelf.scrub(1);                    // From rest, one step toward the back.
shelf.compare(current, alternate); // Put the pair in front, side by side.
shelf.reset();                     // Restore the tiered stack.
```

Call `reveal(id)` for direct navigation, or `scrub(-1)` for one step nearer. The application decides whether to change selection or focus when handling navigation. Presentation operations never replace an element, its action, or its active caption resource. GPU picking considers the same depth that is drawn. In an orthographic view, cards farther back do not shrink automatically. An off-axis camera, slightly offset resting positions, or a conventional tree/list can make them easier to browse.

A shelf manages unpinned tensors. The optional reveal position and the side-by-side comparison positions use free, unanchored card tensors so their centers are in shared design coordinates. Choose comparison centers for the width of the cards; the API does not resize their content. The shelf writes `layerDepth` / `layerResponse` and applies a reversible translation to `offsetX` / `offsetY`; while active, let it manage those lanes. Other authoring fields can still be edited. Call `restoreAuthoredDepth()` before switching the cards to a different controller. The class does not manage version storage; cards can reference any real project revision model.

Try `SpatialShelfLab`: **1** newer, **2** older, **3** compare the working cut with the chosen take, **4** restack, **5** toggle the depth camera. The same controls are clickable. **`--flat`** keeps the deck front-on; **`--reduce-motion`** snaps changes; **`--compare`** opens the comparison directly.

<a id="guide-scrolling"></a>

### Shared scrolling and neighbor deformation

`SpatialUI/Tensor/Scroll.hpp` is the public SDK. It works without NEXUS,
a special shader, a timer library, or an app-specific animation loop.

- `scroll::Axis` tracks a clamped displayed position and target. Fractional
  wheel offsets retarget from the currently displayed position. Easing
  depends on elapsed time rather than on how many frames were drawn.
- `scroll::Viewport` writes a clipping rectangle into the tensor. Clipping
  happens in the same Vulkan geometry function for pixels, hit tests and
  overlap picking. Coordinates are design-space coordinates of the active
  view (screen design coordinates for pinned tensors).
- `scroll::Region` combines X and Y offsets with clipping for custom content.
  Pass the original authored tensor to `place()`, not the result from an
  earlier scroll. Changes in the window's Reduced Motion setting can snap
  the region without changing the content model.
- `glass::Input::scrollX` and `scrollY` expose GLFW's fractional horizontal and
  vertical offsets. Replay tape v3 keeps both; v1 and v2 still load.
- This is smooth retargeting, not touch-drag momentum or rubber-band bounce.
  For nested regions, the application routes wheel input to the intended
  region; `wheel()` returns whether that region changed its scroll target.
  If you supply custom focusable content, decide how focus should transfer
  when the selected control scrolls away. The built-in data view retains the
  logical selected record across recycling.

#### Custom region

```cpp
scroll::Region page{{100, 150, 760, 610}};
page.extent(960, 1200);

while (!window.closed()) {
    if (!window.frame()) continue;
    const auto input = window.lastInput();
    page.wheel(input);
    if (page.advance(input.delta, window.reducedMotion())) {
        std::vector<Edit> edits;
        for (const auto& [id, original] : authoredCards)
            edits.push_back({id, page.place(original)});
        window.apply(edits);
    }
}
```

See `examples/scroll_lab.cpp` for a complete two-axis demo using the public API.

#### Standard controls

DataView's `tick(window)` handles wheel input over the rows by default and
advances the animation. Remove any application-side wheel-to-row jumps to
avoid consuming the same event twice. `scrollBy(window, distance)` eases;
`scroll(window, rows)` and `scrollTo(window, index)` remain immediate for
programmatic jumps. It holds one spare row in the tensor pool for the line
entering the viewport. Filtering, sorting, and exact jumps remain immediate.

DocumentView takes one extra line tensor when creating a smooth viewport.
For an eight-line viewport, pass nine evenly spaced front-facing pinned line
tensors and construct `DocumentView(window, doc, ids, width, font, 8)`.
Dispatch `view.handle(action)` first, then call `view.tick()` each presented
frame. This keeps caret navigation and forced reveal immediate but wheel
scrolls smoothly. `tick(false)` advances animation without routing wheel
events, for example if another control has the pointer. Existing constructors
without an extra line remain supported, with immediate line scrolling.

#### Push/pull spacing (0.9.2)

`scroll::PushPull` is an optional layout effect layered over ordinary scrolling.
When the row under the pointer moves upward, that row moves ahead of its
neighbors: the item above moves up a little, compressing the gap above, and
the item below follows with a lag, stretching the gap below. Going downward
reverses the behavior. All affected rows return to the original spacing when
motion settles. This is not overscroll or bounce at the edge of the list.

```cpp
scroll::PushPull elastic(20., .9); // resting gap in design pixels, desired strength
// When a wheel or keyboard gesture first targets a row:
elastic.engage(logicalRowIndex);
// On each frame after advancing the ordinary scroll position:
elastic.advance((newScrollPixels - oldScrollPixels) / rowPitch,
                elapsedSeconds, window.reducedMotion());
auto tensor = region.place(original, 0.f, elastic.offset(logicalRowIndex));
```

The effect takes the measured viewport movement in item units. Supply stable
logical ordinals, not recycled tensor-slot numbers. The first anchor stays
latched during the burst. Initial gap and strength bound the displacement;
give the effect the smallest normal gap if spacing varies. Call `reset()` for
an abrupt layout change or when switching effects. For elastic horizontal
layouts, pass the computed offset into the horizontal argument instead.

**Scroll Lab** enables the effect by default and displays live gap measurements.
Press **6** to compare it with uniform scrolling. **5** toggles Reduced Motion,
which bypasses deformation. **Data Lab** turns the same effect on through
`data::Options::elasticSpacing`, reserving a little extra spacing between rows.
The option is off by default for compact layouts and backwards compatibility.
Text Studio keeps its writing lines evenly spaced.

<a id="guide-data-views"></a>

### Virtualized table, tree and list

Include `SpatialUI/Tensor/DataView.hpp` and use `spatialui_use_tensor(app)`.
A `data::Model` owns application rows and columns; model items are app data,
not widgets. A `data::View` preallocates a bounded pool of real GPU scene
tensors for visible cells. Each frame is drawn and picked by the ordinary
tensor renderer. Scrolling rebinds those cells instead of creating one tensor
per record.

```cpp
namespace D = spatialui::tensor::data;
auto model = std::make_shared<D::Model>(
    std::vector<D::Column>{{"Clip", true}, {"State", false}},
    std::vector<D::Row>{{1, 0, {"Take 1", "Ready"}},
                        {2, 0, {"Take 2", "Review"}}});
spatialui::tensor::Scene scene;
D::View view(scene, model,
    {D::Mode::table, {430, 365, 650, 430, 20}, 8, 42, 400, true});
// Construct Window with the moved scene as usual, then:
view.refresh(window);
while (!window.closed()) {
    if (!window.frame()) continue;
    if (auto a = window.takeAction()) view.handle(window, *a);
    view.tick(window);
    // tick() consumes in-viewport wheel input and animates one spare row.
}
```

- Model row IDs are nonzero 64-bit integers. Use parent ID zero for root
  rows and persistent row IDs to preserve selection across model snapshots.
  Row IDs never get down-converted into tensor floats. `replaceRows()`
  validates unique IDs, valid parents, and an acyclic tree before changing
  the model. `setCell()` updates shared data and bumps model revision.
- A model may back multiple views. Each view has its own selection,
  scroll position, expansion, filter, sort order and physical pool.
  Table mode surfaces all columns, while tree and list modes surface
  the first one. Sorting in tree mode orders siblings; filtering shows
  matching rows together with their ancestors. The default comparison
  and substring search fold ASCII case while leaving UTF-8 intact;
  `Column::less` accepts an application-specific strict weak comparator.
- A second click on a selected cell or **Edit cell** starts editing.
  Enter commits; Escape cancels. The application's model receives the
  full value, rather than a shortened cell preview. Read-only columns
  are not user-editable. A stale draft never overwrites a concurrent
  application-side update.
- Use `scrollBy` for animated movement, `scroll` and `scrollTo` for immediate jumps, or the viewport's animated buttons. Clicking the footer
  row count starts an exact, one-based **Jump to row** edit.
- This is row virtualization, not server-side pagination, multi-selection,
  locale collation out of the box, column drag/reordering, or a spreadsheet.
  The model is in memory, the viewport row count is fixed at construction,
  and inline cells are single-line UTF-8. Use the document control for
  editing long multiline text.

<a id="guide-document"></a>

### Multiline document editor

`SpatialUI/Tensor/Document.hpp` provides a grapheme-aware UTF-8 document model and a front-facing multiline tensor viewport. Try `SpatialDocument` (Type Studio). The demo links the public SDK; it does not contain its own shader or editor engine.

#### Build an editor

- Store the text in a `Document`. Offsets used by `select` and `styles` are UTF-8 bytes, not scalar-value or grapheme ordinals. Select only offsets in `boundaries()`.
- Make a fixed pool of front-facing pinned, unrotated line tensors with one unique caption and a nonzero action per line. The viewport uses existing tensor geometry for render/pick and recycles these elements as the document scrolls.
- Pass the line IDs, logical width, and font size to `DocumentView`. Call `view.handle(action)` for received actions; call `view.scroll(lines)` or `view.setWidth(width)` on viewport changes. Call `view.refresh()` after programmatic document edits. The view must not outlive its document or its window.
- `view.focus()` acquires the window's text input. Use `view.blur()` when the application changes focus away. `Window::beginEdit` transfers input back to a single-line editor.
- The document owns rich style ranges, not a separate layout or picking object. Use `toggle(TextStyle::bold)`, `italic`, `underline`, or `monospace` to adjust selected text or subsequent typing. The model exposes plain UTF-8 and byte ranges separately for applications to save.

#### Editing

Click a line to position the caret, scroll the viewport with the mouse wheel, use arrows and Home/End for navigation, and Shift+arrows to select text. Enter inserts a newline. Ctrl+A/C/X/V operate on the document and system plain-text clipboard. Ctrl+B/I/U/M toggle rich styles. Ctrl+Z reverses an edit and Ctrl+Y or Ctrl+Shift+Z repeats it. Escape leaves the editor. Pango/HarfBuzz shapes each visual line and drives wrapping, bidi highlighting, click positioning, and visual horizontal movement.

The native GTK X11 input-method bridge is used for composition, with GLFW Unicode text events where that bridge is unavailable. Clipboard preserves text, not formatting. The current renderer uses a bounded glyph atlas and per-line record; extraordinarily large single graphemes the renderer cannot fit are displayed as an ellipsis, without removing them from the document. Document text is capped at 1 MiB and history is bounded by edit count and approximate storage size. This is an embeddable editor, not a word processor: no images, hyperlinks, rich clipboard format, page layout, mouse-drag selection, file format, full-document accessibility bridge, or native Wayland IME verification.

<a id="guide-color-volume"></a>

### Color Volume and field painting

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

<a id="guide-tensor-materials"></a>

### Tensor material catalog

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
| [`Material::liquidGlass`](#guide-liquid-glass) | Thick transparent bevel, chromatic rim, soft projected shadow and light spill | Bevel width and prominence |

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

#### Wood: four variants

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

<a id="guide-clear-glass"></a>

### Clear Glass optics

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

#### Demo
Build `SpatialClearGlass` with the `linux-tensor` CMake preset and open
`build/linux-tensor/bin/clear-glass/SpatialClearGlass`. Move the pointer to catch
the highlight. Click the main pill or press **1** to compare the old glass
material; press **M** to toggle reduced motion and **Ctrl+Q** to exit.

`SpatialClearGlass --self-test --validate` checks actual captured pixels and
input. It verifies the clear center, live tensor refraction, directional rim,
reduced-motion behavior, and activation of a clear button. `--validate`
requires the Vulkan validation layer installed on the host.

Design reference: [Apple's Liquid Glass materials](https://developer.apple.com/design/human-interface-guidelines/materials).

<a id="guide-liquid-glass"></a>

### Liquid Glass optics and gesture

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

#### Reference app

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

<a id="guide-prism"></a>

### Volumetric PRISM example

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

#### Glass volume API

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

<a id="guide-motion-lab"></a>

### Vector motion and ready-gated transitions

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

#### Preparing the next screen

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

<a id="guide-vector-film"></a>

### Tensor vector-film workflow

POSTMARK is a standalone vector short, not a player for a pre-rendered clip.
Its movie-specific art, keyframes, dialogue and direction are all in
`examples/vector_film.cpp` (136 lines). The reusable film system is in
`include/SpatialUI/Tensor/Film.hpp` and `src/Tensor/Film.cpp`.

~~~cpp
using namespace spatialui::tensor;
film::Film movie(45);
auto light = movie.ellipse({240, 410, 38, 38, 12}, {.98f,.78f,.35f});
movie.move(light, {{0,240,410}, {2,330,270}, {5,490,300}});
movie.say(2, 5, 520, 220, "LIGHT", "I can see the moon.");
return std::move(movie).run(argc, argv, "My short");
~~~

Use `box`, `ellipse`, `path`, `segment` or a regular Tensor element to draw
an actor. `attach` gives a child the parent's translation, rotation and
visibility. `move` sets timed 2D positions, `track` animates a named field,
and `visible` gives a layer an entrance and exit. `say` fills a reusable
speech bubble with up to two lines; use nonoverlapping cue times.

Build `SpatialVectorFilm` with the Linux Tensor preset. **Space** pauses,
**1** restarts, and **Ctrl+Q** closes the app. The timeline holds on its last
frame instead of looping. `--still SEC FILE` captures a specific frame;
`--verify` checks that eleven rendered time samples are distinct.

~~~sh
cmake --preset linux-tensor
cmake --build --preset linux-tensor --target SpatialVectorFilm
./build/linux-tensor/bin/film/SpatialVectorFilm

./build/linux-tensor/bin/film/SpatialVectorFilm --export-ppm |
  ffmpeg -f image2pipe -framerate 24 -vcodec ppm -i pipe:0 \
  -c:v libx264 -pix_fmt yuv420p postmark.mp4
~~~

Export uses the same Vulkan renderer as playback and defaults to 24 frames per second.
Use `--fps 12 --size 516 432` for a smaller preview; match the FFmpeg input rate. The movie is silent by design; the words are on-screen.

<a id="guide-illustrated-film"></a>

### Optional illustrated SVG film

`SpatialUI::Illustration` is an optional animation layer for detailed 2D
vector art. It is separate from the Vulkan/Tensor scene, which still runs
POSTMARK. Illustration rasterizes SVG on the CPU using librsvg/Cairo and
presents the frames with OpenGL. It does not put SVG paths into tensor slots.

The Quiet Pond is a 45-second example. Its only film-specific inputs are
`examples/pond_film.cpp` (direction, joint poses, dialogue and cues) and
`examples/assets/pond-art.svg` (original vector artwork). No imported
reference frames, sprite sheets, or movie-specific code in the runtime.

#### Build and run

Enable `-DSPATIALUI_BUILD_ILLUSTRATED_FILM=ON` at configure time. In addition
to SpatialUI's normal dependencies, the optional target needs pkg-config,
librsvg >= 2.46, Cairo and desktop OpenGL.

```bash
cmake -S . -B build/illustration -DSPATIALUI_BUILD_ILLUSTRATED_FILM=ON -DSPATIALUI_BUILD_ENGINE=OFF
cmake --build build/illustration --target SpatialPondFilm
ctest --test-dir build/illustration -R '^illustrated_film' --output-on-failure
./build/illustration/bin/illustration/SpatialPondFilm
```

Space pauses; R restarts; Escape closes. Keep the asset file beside the
example executable. For a headless PPM still or an editable SVG frame:

```bash
./build/illustration/bin/illustration/SpatialPondFilm --still 17 pond.svg
./build/illustration/bin/illustration/SpatialPondFilm --still 17 pond.ppm
```

To render the full film with FFmpeg:

```bash
./build/illustration/bin/illustration/SpatialPondFilm --export-ppm --fps 24 \
  | ffmpeg -framerate 24 -f image2pipe -vcodec ppm -i - -c:v libx264 -pix_fmt yuv420p pond.mp4
```

#### Make another film

1. Put original reusable art in an SVG `<defs>` block. Give scenery, silhouettes,
   limb parts and props their own IDs. Keep a limb's drawing centered on its joint.
2. Pass the art file and a `Canvas&, double time` callback to `IllustratedFilm`.
   The callback draws back to front. Nested `layer(pose, callback)` calls
   give parts inherited position, rotation, scale and opacity. Use
   `transform(pose, point)` to attach an effect to a moving joint.
3. Use `sample` for timed scalar keys and `cycle` for repeated motion. Compose
   either with vector paths, gradient fills in the art, cubic cables,
   or bubbles. You can play, seek, or export without a frame-update history.

Give the engine trusted SVG definitions, not document uploads you haven't
reviewed. There is no automatic character rigging, Illustrator timeline
import, cross-topology path morphing, masking editor or physics simulation.
The line budget is an authoring target, not a limit on what SVG can contain
or a promise about the source size of arbitrary unique artwork.

<a id="guide-viewport3d"></a>

### Viewport3D lighting, materials, mesh and rig imports

A Viewport3D is an ordinary rounded SpatialUI tensor that references its own
GPU pixel target and 3D scene. The 8×8 authoring record stays at 64 floats.
The mesh, textures, lights, camera, and rendered pixels are separate resources.

The outer workspace is still orthographic. Each viewport has its own perspective
camera; moving, clipping, resizing, stacking, or tilting its parent panel does
not move the camera inside it. An ordinary tint or color field can be layered
over a viewport, and optical materials in front can sample it. Clicks respect
the same panel depth, clip, and modal-group rules as other tensors.

#### Run ORBIT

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

#### Author one in C++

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

#### Supported assets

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

##### Optional hardware ray-query shadows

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

<a id="guide-tensor-lighting"></a>

### Ordinary UI lighting and optional ray queries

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
`--hdr10` that image uses a 10-bit PQ format. See [HDR output](#guide-hdr-output) for HDR10 capability and limitations.

#### Measured on RTX 4060 Laptop GPU

Arch Linux, NVIDIA 620.73.04, native 3840×2160 offscreen, 10-bit PQ
destination. Renderer throughput, not display scanout:

| Animated workload | Vulkan hardware rays | Shader-core rays |
| --- | ---: | ---: |
| Lighting Lab, moving light (1,200 frames) | 291.20 FPS | 202.72 FPS |
| PRISM, fully unfolded and orbiting (720 frames) | 87.31 FPS | 75.59 FPS |

PRISM hardware p95 was 13.05 ms end to end, with shaders also running
the original glass transmission and optics. It is not a generic
performance guarantee for other materials, scenes or physical displays.

<a id="guide-hdr-output"></a>

### HDR10 output and captures

Tensor windows default to SDR. To request 10-bit HDR10 (PQ over BT.2020)
through the ordinary Tensor render path, create the window as follows:

```cpp
spatialui::glass::Config config;
config.assets = spatialui::glass::Runtime::executableDirectory(argv[0]);
config.output = spatialui::glass::OutputMode::hdr10;
config.referenceWhiteNits = 203.f;  // white text and ordinary UI
config.peakNits = 1000.f;           // authored highlight ceiling
spatialui::tensor::Window window(config, std::move(scene));
const auto output = window.diagnostics().runtime;
```

The two output flags describe different parts of the path:

- `hdr10Active` means Vulkan selected a 10-bit PQ/BT.2020 swapchain. If
  the surface does not expose that exact format/color-space pair, the
  runtime stays in SDR.
- `hdrMetadataActive` means the runtime submitted static metadata through
  `VK_EXT_hdr_metadata`. It does not prove that the compositor or display
  applied the metadata. The declared content peak and frame-average
  ceiling are conservative mastering bounds, not measured scene statistics.

SDR uses the original output transfer. The HDR path decodes authored
sRGB-like colors (including highlight headroom), converts linear RGB to
BT.2020 and applies ST 2084 before writing to a 10-bit UNORM framebuffer.
The UI color inputs still use the existing authoring gamut. This is HDR
**presentation**, not a guarantee that every internal texture and blend
uses floating-point linear light. The old 8-bit PPM screenshot format
remains SDR-only; HDR captures are rejected rather than mislabeled.

**HDR10 is not HDR10+.** HDR10+ uses SMPTE ST 2094-40 scene/frame
metadata. The portable Vulkan window path used here exposes HDR10 PQ
and static metadata, not an ST 2094-40 presentation contract. The newer
Vulkan extension for ST 2094-50 describes a different format. A physical
HDR test needs a compatible display, GPU driver, and compositor
configuration. A driver offering an HDR format on Wayland does not turn
an SDR panel into an HDR panel.

References: [Vulkan WSI](https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html),
[Vulkan static HDR metadata](https://docs.vulkan.org/refpages/latest/refpages/source/VK_EXT_hdr_metadata.html),
[HDR10+ dynamic metadata](https://hdr10plus.org/where-does-hdr10s-dynamic-metadata-actually-come-from/).

<a id="guide-studio"></a>

### Studio inspector, semantics and replay

| Roadmap feature | Shipped path |
|---|---|
| 18 Group choreography | Named-field destinations plus timing for each touched tensor. First appearance of an ID sets its order. GPU timeline delays the start and snaps to the correct final value at the end. Retargeting uses the current solved pose. |
| 19 Material library | Glass, opaque, outline and high-contrast presets plus the existing accent, label ink and theme palette. The presets share draw and picking geometry; an outline-style button's interior is deliberately still clickable. |
| 20 Flat/reduced modes | Flat overrides camera rotation but retains depth picking. Reduced motion snaps pending choreography and disables the animated backdrop. Controls remain accessible in both modes. |
| 21 Text | UTF-8 single-line font fallback and shaping (Pango/FreeType/HarfBuzz), GPU glyph rendering, grapheme-aware logical caret and selection, visual bidi ranges, clipboard operations and GTK-backed X11 IME preedit/commit when available. GLFW committed-character fallback when the native adapter is unavailable; no claim of Wayland preedit. |
| 22 Semantics | Stable tensor IDs supply names, roles, child order, states, focus and actions. Optional native Linux AT-SPI D-Bus bridge publishes the tree and responds to an external client's action and text queries. Not a complete all-platform accessibility stack. |
| 23 Standard controls | Tensor recipes for fields, buttons, labels, slider, list/tree rows, menus and modal dialogs, with keyboard shortcuts. Grouped widgets remain tensors; a dialog makes only its group activatable until dismissed. Collections are intentionally small, not virtualized. |
| 24 Inspector | Live authored and resolved values, focus/selection, GPU pointer decision, CPU frame timing and resource counters. Studio can save a full snapshot. |
| 25 Record/replay | Explicit local trace captures the deterministic frame clock, input, authored tensor writes, captions, selection and supported view/session settings. Replay uses the same initial authored scene and compatible font/viewport environment; does not serialize arbitrary app business logic, OS state, a full IME preedit session, or external key/service actions. |

Captions are single-line, with a 384-byte cap and up to 96 rendered glyphs per resource. The shared 512-slot font atlas has a reserved compatibility portion; additional unseen glyphs use a visible replacement if capacity or fonts are missing. Caret arrows traverse logical grapheme boundaries, not the fully visual navigation behavior of a desktop word processor. Missing desktop accessibility/GTK services are nonfatal. Tested scopes are documented in the release.

References: [Pango text layout](https://docs.gtk.org/Pango/class.Layout.html), [GTK IM contexts](https://docs.gtk.org/gtk3/class.IMContext.html), [AT-SPI XML interfaces](https://gnome.pages.gitlab.gnome.org/at-spi2-core/devel-docs/xml-interfaces.html).


#### Inspector

In Studio, press **6** to show or hide the inspector. Click a card or
select one from the tree. Press **8** to cycle through all eight authored
tensor rows. The resolved line shows the rendered position and size next to
the material ID. The pointer line is the actual result of the shared GPU
picking pass, including the front surface if it blocked the click. The
report also includes pane index and ray depth.

```sh
./build/linux-tensor/bin/studio/SpatialStudio --inspect --inspect-report inspector.txt
```

The text report written on exit contains all 64 authored values, the resolved
transform and dimensions, current selection and focus, the pointer result,
and resource counts. The on-screen CPU frame cost includes waits and present
calls; it is not a GPU execution time. Vulkan buffer allocations exclude
swapchain images, pipeline and driver overhead. The Inspector report is not a per-pass GPU profiler. The runtime also has optional aggregate GPU timestamps.

<a id="guide-glass-toolkit"></a>

### Legacy Glass compatibility toolkit

A reusable native GPU interface layer and two sample apps:

- **Liquid Glass Calculator** uses the shared Vulkan window/runtime, glass shaders, type rendering, themes, animations, and hit-testing. Only its calculator-specific layout and GPU arithmetic remain specialized.
- **Focus Timer** uses the public C++ scene API, with no app-specific GLSL. Start, pause, reset, and add five minutes. Theme swatches, material appearance, pointer behavior, keyboard focus, and animation all come from the toolkit.

#### Run the included Linux x86-64 apps

From the extracted release folder:

```sh
./linux-x86_64/calculator/SpatialCalculator
./linux-x86_64/focus/SpatialFocus
```

Keep each app's `Inter.ttf` and `spatialui-shaders/` beside its executable. These dynamically linked programs need GLFW, FreeType, the Vulkan loader, and a Vulkan graphics driver with a present-capable graphics/compute queue. The calculator also needs shaderFloat64 for its arithmetic. The standard toolkit and Focus Timer do not.

**T** cycles themes (or click the swatches), **M** toggles reduced motion, and **Ctrl+Q** closes either window. Focus Timer additionally supports **Tab**, **Shift+Tab**, **Enter/Space**, and shortcuts **1–3**.

#### Build the toolkit and samples

On Arch, use a C++20 compiler, CMake, Ninja, GLFW, Vulkan headers/loader, shaderc (`glslc`) and FreeType. With those available:

```sh
cd source
cmake --preset linux-glass
cmake --build --preset linux-glass
ctest --test-dir build/linux-glass --output-on-failure
```

Tests open a Vulkan window. To explicitly enable the Khronos validation layer (when installed):

```sh
./build/linux-glass/bin/SpatialGlassTest/SpatialGlassTest --validate
./build/linux-glass/bin/calculator/SpatialCalculator --validate --self-test
```

Use `SPATIALUI_BUILD_ENGINE=ON` with the original dependencies if you also need the original renderer demos.

#### Add Glass to another app

```cmake
set(SPATIALUI_BUILD_ENGINE OFF CACHE BOOL "")
set(SPATIALUI_BUILD_CALCULATOR OFF CACHE BOOL "")
set(SPATIALUI_BUILD_GLASS_EXAMPLES OFF CACHE BOOL "")
add_subdirectory(SpatialUI)
add_executable(my_app main.cpp)
spatialui_use_glass(my_app)
```

The helper links `SpatialUI::Glass` and stages the standard shaders and typeface. A minimal app:

```cpp
#include <SpatialUI/Glass/Scene.hpp>
#include <utility>
using namespace spatialui::glass;
int main(int argc, char** argv) {
    Scene ui;
    ui.panel({228, 78, 404, 585});
    auto message = ui.label({430, 285}, "Hello, glass.", 34, Tone::normal, Align::center);
    ui.button({300, 360, 260, 64}, "Try it", 1, Key::one, Tone::primary);
    Window window({Runtime::executableDirectory(argv[0]), "My Glass app"}, std::move(ui));
    while (!window.closed()) {
        if (window.frame() && window.takeAction() == 1)
            window.setText(message, "That was a GPU click.");
    }
}
```

Coordinates are top-left-based logical units on the 860×720 canvas; smaller windows crop the decorative outer backdrop before shrinking the interface. Draw order follows insertion order. Pointer hits search front to back and skip disabled buttons. Only a press and release on the same rounded button emits an action.

The GPU handles scene composition, type drawing, animation, focus bookkeeping, hit-testing, and theme interpolation. The CPU owns the OS window, input ingestion, glyph rasterization at startup, and app-specific business logic. Glass refracts the internal procedural scene, not the desktop behind the window. Current scope: up to 48 panel/label/button nodes per window, ASCII text up to 39 characters per node, and no general layout solver, accessibility-tree integration, or Unicode shaping in this toolkit path. See [the shared test guide](#guide-glass-testing).

Inter is redistributed under the SIL Open Font License; see `Inter-LICENSE.txt`.

<a id="guide-glass-testing"></a>

### Integration testing and capture

Link the same toolkit as the app, include `SpatialUI/Glass/Testing.hpp`, and use the window's actual GPU interaction outputs:

```cpp
glass::testing::step(window);                     // GPU dispatch + render + present
glass::testing::click(window, 430, 390);          // click in logical scene coordinates
glass::testing::expect(window.takeAction() == 1, "The front button activates");
```

`step` uses a fixed 1/60-second simulation delta by default. For longer steps use an explicit `Input::delta` (capped at 100 ms per tick) and repeat. The optional injected pointer/input uses the same compute path as native input and is not an OS input test. A test can also inspect `interaction()`, `emphasis(NodeId)`, or `themeWeight(Theme)`. An action is consumable once per completed frame; read it immediately after the frame that produces it. Call these APIs on the window-owning UI thread.

For a downstream test target, call `enable_testing()` then use `spatialui_add_glass_test(my_glass_test my_glass_test.cpp)`. Optional extra arguments go to the test process. The helper stages the real shaders and font and registers the executable with CTest.

For visual regression baselines, pass a .ppm output path to `Window::frame` at a known simulation state. Use a supported swapchain format/transfer operation and keep tolerances across drivers. Focus Timer also supports `--reduce-motion --frames 12 --capture focus.ppm` to capture a reference. A desktop session or Xvfb plus a Vulkan driver is required; the suite includes no browser.

## Public header reference

Scope: 27 installed SDK headers and 48 source-only
headers, for 75 public-include files in this checkout.
These listings show exact default values, overloads, enum values, aliases,
limits and inline implementations. They are provided by header so that
searching for a qualified family or filename can find it without reliance
on a standalone indexing service. Private implementation is reproduced
where the header contains it; private class data, friend methods, buffer
offsets and implementation helpers are not commitments to a stable ABI.
C++ standard library and external dependency APIs are outside this
SpatialUI reference. Shader internals and third-party source code are not
public API merely because the package contains artifacts or depends on them.

### Installed headers index

- [SpatialUI/App.hpp](#api-spatialui-app-hpp)
- [SpatialUI/Core/ExecutablePath.hpp](#api-spatialui-core-executablepath-hpp)
- [SpatialUI/Core/FrameTimer.hpp](#api-spatialui-core-frametimer-hpp)
- [SpatialUI/Glass/Runtime.hpp](#api-spatialui-glass-runtime-hpp)
- [SpatialUI/Glass/Scene.hpp](#api-spatialui-glass-scene-hpp)
- [SpatialUI/Glass/Testing.hpp](#api-spatialui-glass-testing-hpp)
- [SpatialUI/Tensor/Accessibility.hpp](#api-spatialui-tensor-accessibility-hpp)
- [SpatialUI/Tensor/BackShelf.hpp](#api-spatialui-tensor-backshelf-hpp)
- [SpatialUI/Tensor/ColorField.hpp](#api-spatialui-tensor-colorfield-hpp)
- [SpatialUI/Tensor/ColorVolume.hpp](#api-spatialui-tensor-colorvolume-hpp)
- [SpatialUI/Tensor/Controls.hpp](#api-spatialui-tensor-controls-hpp)
- [SpatialUI/Tensor/DataView.hpp](#api-spatialui-tensor-dataview-hpp)
- [SpatialUI/Tensor/Document.hpp](#api-spatialui-tensor-document-hpp)
- [SpatialUI/Tensor/Film.hpp](#api-spatialui-tensor-film-hpp)
- [SpatialUI/Tensor/Image.hpp](#api-spatialui-tensor-image-hpp)
- [SpatialUI/Tensor/ImagePanel.hpp](#api-spatialui-tensor-imagepanel-hpp)
- [SpatialUI/Tensor/Inspector.hpp](#api-spatialui-tensor-inspector-hpp)
- [SpatialUI/Tensor/Layout.hpp](#api-spatialui-tensor-layout-hpp)
- [SpatialUI/Tensor/Motion.hpp](#api-spatialui-tensor-motion-hpp)
- [SpatialUI/Tensor/Recipes.hpp](#api-spatialui-tensor-recipes-hpp)
- [SpatialUI/Tensor/Replay.hpp](#api-spatialui-tensor-replay-hpp)
- [SpatialUI/Tensor/Scene.hpp](#api-spatialui-tensor-scene-hpp)
- [SpatialUI/Tensor/Scroll.hpp](#api-spatialui-tensor-scroll-hpp)
- [SpatialUI/Tensor/Sidebar.hpp](#api-spatialui-tensor-sidebar-hpp)
- [SpatialUI/Tensor/Vector.hpp](#api-spatialui-tensor-vector-hpp)
- [SpatialUI/Tensor/Viewport3D.hpp](#api-spatialui-tensor-viewport3d-hpp)
- [SpatialUI/Tensor/Wood.hpp](#api-spatialui-tensor-wood-hpp)

### Source-only headers index

- [SpatialUI/Animation/IllustratedFilm.hpp](#api-spatialui-animation-illustratedfilm-hpp)
- [SpatialUI/Application/Application.hpp](#api-spatialui-application-application-hpp)
- [SpatialUI/Application/Engine.hpp](#api-spatialui-application-engine-hpp)
- [SpatialUI/Application/Window.hpp](#api-spatialui-application-window-hpp)
- [SpatialUI/Input/InputState.hpp](#api-spatialui-input-inputstate-hpp)
- [SpatialUI/Materials/Material.hpp](#api-spatialui-materials-material-hpp)
- [SpatialUI/Math/MathTypes.hpp](#api-spatialui-math-mathtypes-hpp)
- [SpatialUI/Renderer/Camera.hpp](#api-spatialui-renderer-camera-hpp)
- [SpatialUI/Renderer/OrbitController.hpp](#api-spatialui-renderer-orbitcontroller-hpp)
- [SpatialUI/Renderer/Renderer.hpp](#api-spatialui-renderer-renderer-hpp)
- [SpatialUI/Renderer/TextOverlayRenderer.hpp](#api-spatialui-renderer-textoverlayrenderer-hpp)
- [SpatialUI/Scene/MeshFactory.hpp](#api-spatialui-scene-meshfactory-hpp)
- [SpatialUI/Scene/Panel.hpp](#api-spatialui-scene-panel-hpp)
- [SpatialUI/Scene/Scene.hpp](#api-spatialui-scene-scene-hpp)
- [SpatialUI/Text/AtlasPacker.hpp](#api-spatialui-text-atlaspacker-hpp)
- [SpatialUI/Text/AtlasPage.hpp](#api-spatialui-text-atlaspage-hpp)
- [SpatialUI/Text/AtlasTexture.hpp](#api-spatialui-text-atlastexture-hpp)
- [SpatialUI/Text/BidiAlgorithm.hpp](#api-spatialui-text-bidialgorithm-hpp)
- [SpatialUI/Text/CharacterMap.hpp](#api-spatialui-text-charactermap-hpp)
- [SpatialUI/Text/EdgeColoring.hpp](#api-spatialui-text-edgecoloring-hpp)
- [SpatialUI/Text/Font.hpp](#api-spatialui-text-font-hpp)
- [SpatialUI/Text/FontAtlas.hpp](#api-spatialui-text-fontatlas-hpp)
- [SpatialUI/Text/FontDescriptor.hpp](#api-spatialui-text-fontdescriptor-hpp)
- [SpatialUI/Text/FontManager.hpp](#api-spatialui-text-fontmanager-hpp)
- [SpatialUI/Text/FontMetrics.hpp](#api-spatialui-text-fontmetrics-hpp)
- [SpatialUI/Text/GlyphCache.hpp](#api-spatialui-text-glyphcache-hpp)
- [SpatialUI/Text/GlyphMetrics.hpp](#api-spatialui-text-glyphmetrics-hpp)
- [SpatialUI/Text/GlyphOutline.hpp](#api-spatialui-text-glyphoutline-hpp)
- [SpatialUI/Text/InterFont.hpp](#api-spatialui-text-interfont-hpp)
- [SpatialUI/Text/Kerning.hpp](#api-spatialui-text-kerning-hpp)
- [SpatialUI/Text/LigatureHandler.hpp](#api-spatialui-text-ligaturehandler-hpp)
- [SpatialUI/Text/MSDFGenerator.hpp](#api-spatialui-text-msdfgenerator-hpp)
- [SpatialUI/Text/MSDFShape.hpp](#api-spatialui-text-msdfshape-hpp)
- [SpatialUI/Text/MultiChannelSDF.hpp](#api-spatialui-text-multichannelsdf-hpp)
- [SpatialUI/Text/ScriptDetector.hpp](#api-spatialui-text-scriptdetector-hpp)
- [SpatialUI/Text/ShapingResult.hpp](#api-spatialui-text-shapingresult-hpp)
- [SpatialUI/Text/SignedDistance.hpp](#api-spatialui-text-signeddistance-hpp)
- [SpatialUI/Text/TextAPI.hpp](#api-spatialui-text-textapi-hpp)
- [SpatialUI/Text/TextBatcher.hpp](#api-spatialui-text-textbatcher-hpp)
- [SpatialUI/Text/TextBuffer.hpp](#api-spatialui-text-textbuffer-hpp)
- [SpatialUI/Text/TextComponent.hpp](#api-spatialui-text-textcomponent-hpp)
- [SpatialUI/Text/TextDrawPass.hpp](#api-spatialui-text-textdrawpass-hpp)
- [SpatialUI/Text/TextIntegration.hpp](#api-spatialui-text-textintegration-hpp)
- [SpatialUI/Text/TextLayout.hpp](#api-spatialui-text-textlayout-hpp)
- [SpatialUI/Text/TextPipeline.hpp](#api-spatialui-text-textpipeline-hpp)
- [SpatialUI/Text/TextRenderer.hpp](#api-spatialui-text-textrenderer-hpp)
- [SpatialUI/Text/TextShaper.hpp](#api-spatialui-text-textshaper-hpp)
- [SpatialUI/Text/TextVertexBuffer.hpp](#api-spatialui-text-textvertexbuffer-hpp)

### Installed SDK declaration listings

<a id="api-spatialui-app-hpp"></a>

#### SpatialUI/App.hpp

Small facade over one owned Tensor scene/window. Widget, Bounds and Material are aliases, so facade and raw Tensor recipes share identity. Build and configure before open; perform transactional scene updates through window after open. Callbacks are synchronous on the frame owner.

~~~cpp
#pragma once

#include <SpatialUI/Tensor/Recipes.hpp>
#include <unordered_map>
#include <memory>

namespace spatialui {
using Widget=tensor::Id;
using Material=tensor::Material;
using Bounds=tensor::recipe::Bounds;

// A small, optional layer over the same Tensor Scene and Window. Every widget
// handle is the actual Tensor ID. Add widgets before or after the first frame.
class App {
public:
 using Click=std::function<void()>;
 explicit App(std::string title="SpatialUI",
              tensor::Options sceneOptions={0,false,{},false});

 Widget label(std::string_view, float size=20, std::optional<Bounds> bounds={});
 Widget button(std::string_view, Click,
               Material=Material::liquidGlass, std::optional<Bounds> bounds={});
 Widget input(std::string_view initial={}, std::optional<Bounds> bounds={});
 Widget panel(Bounds, Material=Material::glass);
 Widget image(const std::filesystem::path&,Bounds,tensor::image::Fit=tensor::image::Fit::contain);
 Widget image(tensor::image::Pixels,Bounds,tensor::image::Fit=tensor::image::Fit::contain);
 void remove(Widget); // requires an open window
 void onClick(Widget, Click); // also works for actionable tensors added directly

 void setText(Widget,std::string_view);
 [[nodiscard]] std::string_view text(Widget)const;
 void open();
 bool frame(std::optional<glass::Input> input={},const std::filesystem::path& capture={});
 int run();
 void quit() noexcept {stop_=true;}
 [[nodiscard]] bool closed()const;

 // Advanced access: scene/config before open; window after open.
 tensor::Scene& scene();
 glass::Config& graphics();
 tensor::Window& window();
private:
 struct Control {
  tensor::Text caption{};Click click;bool editable=false;
  tensor::image::Id source{};
  std::optional<std::pair<float,float>> column;
 };
 std::unordered_map<Widget,Control> controls_;
 glass::Config config_;
 std::optional<tensor::Scene> scene_;
 std::unique_ptr<tensor::Window> window_;
 bool stop_=false,framing_=false;
 Widget addText(std::string_view,float,float,std::optional<Bounds>,
                tensor::Role,Material,Click={});
 const Control& control(Widget)const;
};
}
~~~

<a id="api-spatialui-core-executablepath-hpp"></a>

#### SpatialUI/Core/ExecutablePath.hpp

Resolve runtime file placement relative to an executable rather than the shell's working directory. Glass::Runtime::executableDirectory is the facade's asset-resolution entry point.

~~~cpp
#pragma once
#include <filesystem>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace spatialui::core {
inline std::filesystem::path executableDirectory(const char* arg) {
 namespace fs=std::filesystem;
#ifdef _WIN32
 // The loader supplies the absolute UTF-16 path even when argv[0] is bare.
 std::wstring buffer(512,L'\0');
 while(buffer.size()<=32768){
  const auto n=GetModuleFileNameW(nullptr,buffer.data(),static_cast<DWORD>(buffer.size()));
  if(!n)break;
  if(n<buffer.size()){buffer.resize(n);return fs::path(buffer).parent_path();}
  buffer.resize(buffer.size()*2);
 }
#elif defined(__linux__)
 std::error_code ec;
 auto path=fs::read_symlink("/proc/self/exe",ec);
 if(!ec)return path.parent_path();
#endif
 return arg&&*arg?fs::absolute(arg).parent_path():fs::current_path();
}
}
~~~

<a id="api-spatialui-core-frametimer-hpp"></a>

#### SpatialUI/Core/FrameTimer.hpp

Tick-based elapsed-time utility for the original engine. Do not conflate its wall-time tick with a Tensor replay step, row scroll distance or a requested GPU timestamp.

~~~cpp
#pragma once

#include <chrono>

namespace spatialui::core {

// Supplies monotonic engine-tick time; simulation never runs from input callbacks.
class FrameTimer final {
public:
  struct Tick final { double elapsedSeconds{}; double deltaSeconds{}; };
  FrameTimer();
  [[nodiscard]] Tick advance() noexcept;
private:
  std::chrono::steady_clock::time_point start_;
  std::chrono::steady_clock::time_point previous_;
};

} // namespace spatialui::core
~~~

<a id="api-spatialui-glass-runtime-hpp"></a>

#### SpatialUI/Glass/Runtime.hpp

Base graphics runtime and capability reporting. Use frame to render and gather current input, Config to choose initial settings and Diagnostics to confirm negotiated output. Word-array uploads are coupled to the selected client shader protocol.

~~~cpp
#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>

namespace spatialui::glass {
// Low-level runtime; most applications should use Window from Scene.hpp.
enum class OutputMode { sdr, hdr10 };
struct OffscreenExtent {uint32_t width,height;};
struct Config {
 std::filesystem::path assets;
 std::string title{"SpatialUI Glass"};
 std::string shaderSet{"scene"};
 std::function<int(int,int)> mapKey;
 bool validation=false;
 bool float64=false;
 // HDR10 is opt-in, and falls back to SDR when the tensor surface cannot present PQ.
 OutputMode output=OutputMode::sdr;
 float referenceWhiteNits=203.f, peakNits=1000.f;
 bool gpuTimestamps=false; // Optional GPU profiling, one completed frame behind.
 bool viewportRayTracing=false; // Opt in to Vulkan ray-query shadows if supported.
 std::optional<OffscreenExtent> offscreen; // Fixed drawable, no swapchain/presentation.
 bool uiHardwareRayTracing=false; // Opt in to Vulkan RT traversal for Tensor UI effects.
};
enum class Pointer {none=0, press=1, release=2, move=3};
struct Input {
 int key=-1;
 Pointer mouse=Pointer::none;
 float x=0,y=0;               // logical coordinates for an injected pointer edge
 float delta=0;               // zero uses monotonic clock; positive enables deterministic test steps
 float scrollY=0;            // positive scrolls up; fractional offsets allowed
 float scrollX=0;            // positive follows GLFW horizontal wheel units
};
// CPU-observed interval and frame duration. Allocation sizes
// cover this runtime's buffers; swapchain and driver memory are excluded.
struct Diagnostics {
 double intervalMs{},cpuFrameMs{};
 uint32_t width{},height{},swapchainImages{};
 uint64_t sceneBytes{},fontBytes{},viewportBytes{},captureBytes{};
 // Negotiated PQ surface and whether static metadata was submitted to WSI.
 bool hdr10Active{},hdrMetadataActive{};
 double gpuRenderMs{}; // Zero when disabled/unsupported; excludes WSI presentation.
};
class Runtime {
 struct Impl;
 std::unique_ptr<Impl> p_;
public:
 explicit Runtime(Config);
 ~Runtime();
 Runtime(const Runtime&)=delete;
 Runtime& operator=(const Runtime&)=delete;
 bool frame(std::optional<Input> event={},const std::filesystem::path& capture={});
 [[nodiscard]] bool closed() const;
 void resize(int width,int height);
 void setTextEntry(bool enabled);
 std::string takeTextEvents();
 void viewportData(std::span<const uint32_t>,unsigned slots);
 void imageData(std::span<const uint32_t>);
 void writeViewport(std::size_t,std::span<const uint32_t>);
 void updateFont(std::size_t wordOffset,std::span<const uint32_t>);
 void clipboard(std::string_view);
 [[nodiscard]] std::string clipboard() const;
 [[nodiscard]] Input lastInput() const;
 [[nodiscard]] Diagnostics diagnostics() const;
 [[nodiscard]] bool viewportRayTracingActive() const;
 [[nodiscard]] bool uiHardwareRayTracingAvailable() const;
 [[nodiscard]] bool uiHardwareRayTracingActive() const;
 void setUiHardwareRayTracing(bool);
 void fixedDelta(float);
 void textKeyFilter(std::function<bool(int,int,int)>);
 [[nodiscard]] std::uintptr_t x11Window()const;

 void update(std::size_t offset,std::span<const uint32_t>);
 [[nodiscard]] std::span<const uint32_t> state();
 [[nodiscard]] int validationErrors() const;
 static std::filesystem::path executableDirectory(const char* argv0);
};
}
~~~

<a id="api-spatialui-glass-scene-hpp"></a>

#### SpatialUI/Glass/Scene.hpp

Legacy caption/panel/button scene and Window. NodeId and ActionId are separate scopes, and Rect is top-left based. Build the source Glass scene shaders before using it.

~~~cpp
#pragma once
#include "Runtime.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace spatialui::glass {
struct Point {float x,y;};
struct Rect {float x,y,width,height;};  // top-left origin in an 860x720 logical scene
enum class Theme : uint32_t {aurora, tidal, ember, iris};
enum class Tone : uint32_t {normal, accent, primary};
enum class Align : uint32_t {left, center, right};
enum class Key : int {none=-1, tab=100, backTab, activate, cancel, one=110, two, three, four, five, six, seven, eight, nine};
using NodeId=uint32_t;  // 1-based. Zero means no node.
using ActionId=uint32_t;  // Zero is reserved.
struct SceneOptions { Theme theme=Theme::aurora; bool reducedMotion=false; bool themeControls=true; };
class Scene {
 friend class Window;
 std::vector<uint32_t> nodes_;
 SceneOptions options_;
 NodeId add(Rect rect,float radius,uint32_t kind,Tone tone,ActionId,Key,std::string_view,float size,Align);
public:
 explicit Scene(SceneOptions options={}):options_(options){}
 NodeId panel(Rect,float radius=32.f);
 NodeId label(Point baseline,std::string_view,float size=18.f,Tone=Tone::normal,Align=Align::left);
 NodeId button(Rect,std::string_view,ActionId,Key shortcut=Key::none,Tone=Tone::normal,float size=17.f,float radius=16.f);
 void setText(NodeId,std::string_view);
 void setEnabled(NodeId,bool);
 static constexpr std::size_t maxNodes=48;
 static constexpr std::size_t maxTextBytes=39;
};
struct Settings {
 std::filesystem::path assets; // Runtime::executableDirectory(argv[0]) for a packaged app
 std::string title="SpatialUI Glass";
 bool validation=false;
};
struct Interaction {
 NodeId hover=0,pressed=0,focus=0;
 Theme theme=Theme::aurora;
 bool reducedMotion=false;
 float motionAmount=0.f;
};
class Window {
 Scene scene_;
 Runtime runtime_;
 bool consumed_=true;
 void uploadNode(NodeId);
public:
 Window(Settings,Scene);
 bool frame(std::optional<Input> input={},const std::filesystem::path& capture={});
 [[nodiscard]] bool closed() const;
 void resize(int width,int height);
 void setText(NodeId,std::string_view);
 void setEnabled(NodeId,bool);
 [[nodiscard]] std::optional<ActionId> takeAction();
 [[nodiscard]] Interaction interaction();
 [[nodiscard]] float emphasis(NodeId);
 [[nodiscard]] float themeWeight(Theme);
 [[nodiscard]] int validationErrors() const;
};
}
~~~

<a id="api-spatialui-glass-testing-hpp"></a>

#### SpatialUI/Glass/Testing.hpp

Deterministic synthetic frame and click helpers. step retries a frame up to its implementation limit and throws if no frame succeeds. click injects a press then a release with separate rendered states. These are integration tests, not operating-system automation.

~~~cpp
#pragma once
#include "Runtime.hpp"
#include <stdexcept>
#include <string>
#include <utility>
namespace spatialui::glass::testing {
inline void expect(bool passed, const char* message) {
 if (!passed) throw std::runtime_error(std::string("Glass test: ")+message);
}
// Use with either the low-level Runtime or the declarative Window. Dispatches
// through the same GPU pipeline, rather than mutating hover or action state.
template<class Window> void step(Window& w, Input input={}) {
 if(input.delta<=0)input.delta=1.f/60.f;
 for(int i=0;i<100&&!w.closed();++i) if(w.frame(input))return;
 throw std::runtime_error("Glass test: no frame was presented");
}
template<class Window> void click(Window& w,float x,float y) {
 step(w,Input{-1,Pointer::press,x,y});
 step(w,Input{-1,Pointer::release,x,y});
}
}
~~~

<a id="api-spatialui-tensor-accessibility-hpp"></a>

#### SpatialUI/Tensor/Accessibility.hpp

Get a toolkit-owned semantic snapshot or pump the platform adapter on the Window thread. Hold no pointers into a previous snapshot after replacing it. The bridge is optional; connection does not prove assistive-client behavior.

~~~cpp
#pragma once
#include "Scene.hpp"
namespace spatialui::tensor {
struct SemanticNode {Id id;Role role;std::string name;bool enabled,shown,focused,selected;uint32_t action;};
std::vector<SemanticNode> semantics(Window&);
class Accessibility {
 struct Impl;std::unique_ptr<Impl> p_;
public:
 Accessibility(Window&,std::string name);
 ~Accessibility();
 Accessibility(const Accessibility&)=delete;
 Accessibility& operator=(const Accessibility&)=delete;
 // Poll on the UI thread. A missing accessibility bus is nonfatal.
 void pump();
 [[nodiscard]] bool connected()const;
 [[nodiscard]] std::string busName()const;
};
}
~~~

<a id="api-spatialui-tensor-backshelf-hpp"></a>

#### SpatialUI/Tensor/BackShelf.hpp

Arrange existing world tensors by tier/rank. Compare/reveal positions need free unanchored entries. Call restoreAuthoredDepth when transferring the entries to a different controller. The helper borrows a live Window.

~~~cpp
#pragma once
#include "Scene.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace spatialui::tensor {
enum class BackShelfTier { working, reference, alternate, archive };
enum class BackShelfMode { resting, revealed, comparing };

// Lower ranks are nearer. Ties preserve the application's original order.
struct BackShelfEntry { Id id; BackShelfTier tier; uint32_t rank=0; };
struct BackShelfOptions {
 float frontDepth=24.f, step=26.f, tierGap=28.f, lift=46.f, response=15.f;
 float compareLeft=240.f, compareRight=620.f;
 std::optional<float> compareY;
 std::optional<float> revealX, revealY;
};

// A presentation controller for a Window; does not own or replace elements.
// Entries remain the same tensors (including their actions, text and selection).
// The controller owns layerDepth/layerResponse while in use and adds a reversible
// delta to offsetX/Y. It never changes the caption or keyboard focus. Call restoreAuthoredDepth()
// to return the owned values to their pre-shelf state. The Window must outlive it.
class BackShelf {
 struct Slot { BackShelfEntry entry; float rest, originalDepth, originalRate, dx=0,dy=0; };
 Window& window_;
 std::vector<Slot> slots_;
 std::vector<Id> order_;
 BackShelfOptions options_;
 BackShelfMode mode_=BackShelfMode::resting;
 Id active_=0;
 std::optional<std::array<Id,2>> pair_;

 static bool designPosition(const Element& e){
  return get(e,field::parent)==0&&get(e,field::anchorX)==0&&get(e,field::anchorY)==0;
 }
 std::size_t index(Id id) const{
  const auto it=std::find(order_.begin(),order_.end(),id);
  if(it==order_.end())throw std::out_of_range("Tensor is not on this back shelf");
  return std::size_t(it-order_.begin());
 }
 void apply(BackShelfMode mode, Id active,
            std::optional<std::array<Id,2>> pair, bool release=false){
  std::vector<Edit> edits;
  std::vector<std::array<float,2>> applied;
  for(const auto& s:slots_){
   const Id id=s.entry.id;
   auto e=window_.authored(id);
   float px=get(e,field::offsetX)-s.dx,py=get(e,field::offsetY)-s.dy;
   std::optional<float> x,y;
   float depth=s.rest;
   if(mode==BackShelfMode::revealed&&id==active){
    depth=options_.frontDepth+options_.lift;
    x=options_.revealX;y=options_.revealY;
   }
   if(pair&&(id==(*pair)[0]||id==(*pair)[1])){
    depth=options_.frontDepth+options_.lift+(id==(*pair)[1]?.25f:0.f);
    x=id==(*pair)[0]?options_.compareLeft:options_.compareRight;
    y=options_.compareY;
   }
   if((x||y)&&!designPosition(e))
    throw std::invalid_argument("Positioned BackShelf cards require free unanchored tensors");
   if(get(e,field::pinned)!=0)throw std::invalid_argument("Pinned tensors cannot occupy the back shelf");
   const float dx=x?*x-get(e,field::x)-px:0.f,dy=y?*y-get(e,field::y)-py:0.f;
   set(e,field::offsetX,px+dx);set(e,field::offsetY,py+dy);
   set(e,field::layerDepth,release?s.originalDepth:depth-get(e,field::z)-get(e,field::offsetZ));
   set(e,field::layerResponse,release?s.originalRate:options_.response);
   // Resting depth is independent of x/y movement. Move using the
   // element's existing motion-response field, not a second scheduler.
   edits.push_back({id,e});applied.push_back({dx,dy});
  }
  window_.apply(edits);
  for(std::size_t i=0;i<slots_.size();++i){slots_[i].dx=applied[i][0];slots_[i].dy=applied[i][1];}
  mode_=mode; active_=active;pair_=pair;
 }
public:
 explicit BackShelf(Window& win,std::span<const BackShelfEntry> entries,BackShelfOptions options={})
  :window_(win),options_(options){
  if(entries.empty()||entries.size()>Scene::maxElements)
   throw std::invalid_argument("Back shelf needs a bounded nonempty set of tensors");
  for(float x:{options.frontDepth,options.step,options.tierGap,options.lift,options.response,
               options.compareLeft,options.compareRight,options.compareY.value_or(0),
               options.revealX.value_or(0),options.revealY.value_or(0)})
   if(!std::isfinite(x))throw std::invalid_argument("Nonfinite back shelf option");
  if(options.step<=0||options.tierGap<0||options.lift<=0||options.response<0||options.response>80||
     options.compareLeft>=options.compareRight)throw std::invalid_argument("Invalid back shelf layout");
  std::vector<BackShelfEntry> ordered(entries.begin(),entries.end());
  for(const auto& q:ordered)if(unsigned(q.tier)>unsigned(BackShelfTier::archive))
    throw std::invalid_argument("Unknown back shelf tier");
  std::stable_sort(ordered.begin(),ordered.end(),[](auto a,auto b){
   return a.tier==b.tier?a.rank<b.rank:a.tier<b.tier;
  });
  const float rawSpan=options.step*float(entries.size()-1)+options.tierGap*3.f;
  if(!std::isfinite(rawSpan))throw std::invalid_argument("Invalid back shelf span");
  const float spacing=rawSpan>800.f?800.f/rawSpan:1.f;
  float z=options.frontDepth;
  unsigned last=unsigned(ordered.front().tier);
  for(auto q:ordered){
   if(std::find(order_.begin(),order_.end(),q.id)!=order_.end())
    throw std::invalid_argument("Duplicate back shelf tensor");
   const auto& e=win.authored(q.id);
   const auto tier=unsigned(q.tier);
   if(!order_.empty()) z-=(options.step+float(tier-last)*options.tierGap)*spacing;
   order_.push_back(q.id);
   slots_.push_back({q,z,get(e,field::layerDepth),get(e,field::layerResponse)});
   last=tier;
  }
  reset();
 }
 BackShelf(const BackShelf&)=delete;
 BackShelf& operator=(const BackShelf&)=delete;
 [[nodiscard]] BackShelfMode mode()const{return mode_;}
 [[nodiscard]] Id active()const{return active_;}
 [[nodiscard]] std::optional<std::array<Id,2>> comparison()const{return pair_;}
 [[nodiscard]] std::span<const Id> order()const{return order_;}
 [[nodiscard]] BackShelfTier tier(Id id)const{return slots_[index(id)].entry.tier;}
 [[nodiscard]] float restingDepth(Id id)const{return slots_[index(id)].rest;}
 void reset(){apply(BackShelfMode::resting,0,{});}
 void restoreAuthoredDepth(){apply(BackShelfMode::resting,0,{},true);}
 void reveal(Id id){(void)index(id);apply(BackShelfMode::revealed,id,{});}
 Id scrub(int steps){
  if(!steps)return active_;
  const auto current=active_?index(active_):pair_?index((*pair_)[0]):0;
  const auto target=std::clamp(int64_t(current)+int64_t(steps),int64_t(0),int64_t(order_.size()-1));
  reveal(order_[std::size_t(target)]);
  return active_;
 }
 void compare(Id left, Id right){
  (void)index(left);(void)index(right);
  if(left==right)throw std::invalid_argument("Cannot compare a shelf tensor with itself");
  apply(BackShelfMode::comparing,0,std::array<Id,2>{left,right});
 }
};
}
~~~

<a id="api-spatialui-tensor-colorfield-hpp"></a>

#### SpatialUI/Tensor/ColorField.hpp

Linear/encoded sRGB conversions, WCAG-style contrast arithmetic, OKLab mapping and reusable piecewise color fields. Compare a swatch's requested and mapped coordinates separately; use color::valid before building a stop and Scene::colorField before binding.

~~~cpp
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace spatialui::tensor::color {
struct RGB {float r=0,g=0,b=0;};
struct Lab {float L=0,a=0,b=0;};
inline float linear(float x){return x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);}
inline float encoded(float x){return x<=.0031308f?12.92f*x:1.055f*std::pow(x,1.f/2.4f)-.055f;}
inline float luminance(RGB c){return .2126f*linear(c.r)+.7152f*linear(c.g)+.0722f*linear(c.b);}
inline float contrast(RGB a,RGB b){
 const auto x=luminance(a),y=luminance(b);return (std::max(x,y)+.05f)/(std::min(x,y)+.05f);
}
inline RGB readableInk(RGB background){
 return contrast(background,{})>=contrast(background,{1,1,1})?RGB{}:RGB{1,1,1};
}
inline bool valid(RGB c){
 return c.r>=0&&c.r<=1&&c.g>=0&&c.g<=1&&c.b>=0&&c.b<=1;
}
inline RGB linearSRGB(Lab c){
 float l=c.L+.3963377774f*c.a+.2158037573f*c.b;
 float m=c.L-.1055613458f*c.a-.0638541728f*c.b;
 float s=c.L-.0894841775f*c.a-1.2914855480f*c.b;
 l=l*l*l;m=m*m*m;s=s*s*s;
 return {4.0767416621f*l-3.3077115913f*m+.2309699292f*s,
         -1.2684380046f*l+2.6097574011f*m-.3413193965f*s,
         -.0041960863f*l-.7034186147f*m+1.7076147010f*s};
}
struct Swatch { Lab requested,displayed; RGB rgb; bool mapped; };
// Compress chroma towards neutral along the same OKLab hue, preserving lightness.
inline Swatch swatch(Lab requested){
 if(!(requested.L>=0&&requested.L<=1&&std::abs(requested.a)<=.5f&&std::abs(requested.b)<=.5f))
  throw std::invalid_argument("OKLab coordinate outside supported volume");
 auto lab=requested;auto rgb=linearSRGB(lab);
 const bool mapped=!valid(rgb);
 if(mapped){
  float lo=0,hi=1;
  for(int i=0;i<22;++i){
   float mid=(lo+hi)*.5f;
   if(valid(linearSRGB({lab.L,requested.a*mid,requested.b*mid})))lo=mid;else hi=mid;
  }
  lab.a*=lo;lab.b*=lo;rgb=linearSRGB(lab);
 }
 return {requested,lab,{encoded(std::clamp(rgb.r,0.f,1.f)),encoded(std::clamp(rgb.g,0.f,1.f)),encoded(std::clamp(rgb.b,0.f,1.f))},mapped};
}

using FieldId=uint32_t;
inline constexpr unsigned maxFields=32,maxStops=16;
enum class Axis:uint32_t { surfaceU,surfaceV,worldZ,time,parameter };
enum class Repeat:uint32_t { clamp,repeat,mirror };
struct Stop {float t;RGB rgb;};
// Surface coordinates run 0–1. worldZ is in scene units; time is in motion-aware seconds.
// A parameter field uses phase as its raw coordinate. Other axes add phase to the source.
struct Field {
 Axis axis=Axis::surfaceU;
 std::vector<Stop> stops;
 float first=0,last=1,phase=0;
 Repeat repeat=Repeat::clamp;
 bool autoInk=true;
};
inline void validate(const Field& f){
 auto bound=[](float v){return std::isfinite(v)&&std::abs(v)<=10000;};
 if(unsigned(f.axis)>4||unsigned(f.repeat)>2||f.stops.empty()||f.stops.size()>maxStops||
    !bound(f.first)||!bound(f.last)||!bound(f.phase)||!(f.first<f.last))throw std::invalid_argument("Invalid color field");
 float previous=-1;
 for(auto stop:f.stops){
  if(!(stop.t>=0&&stop.t<=1&&stop.t>previous)||!valid(stop.rgb))throw std::invalid_argument("Invalid or unordered color stop");
  previous=stop.t;
 }
}
inline RGB sample(const Field& f,float source){
 validate(f);
 if(!std::isfinite(source))throw std::invalid_argument("Invalid color field coordinate");
 float t=((f.axis==Axis::parameter?0.f:source)+f.phase-f.first)/(f.last-f.first);
 switch(f.repeat){
 case Repeat::clamp:t=std::clamp(t,0.f,1.f);break;
 case Repeat::repeat:t-=std::floor(t);break;
 case Repeat::mirror:t-=2*std::floor(t*.5f);t=1-std::abs(1-t);break;
 }
 RGB result=f.stops.front().rgb;
 for(std::size_t i=1;i<f.stops.size();i++){
  const auto a=f.stops[i-1], b=f.stops[i];
  float u=std::clamp((t-a.t)/(b.t-a.t),0.f,1.f);
  result={std::lerp(a.rgb.r,b.rgb.r,u),std::lerp(a.rgb.g,b.rgb.g,u),std::lerp(a.rgb.b,b.rgb.b,u)};
  if(t<=b.t)break;
 }
 return result;
}
}
~~~

<a id="api-spatialui-tensor-colorvolume-hpp"></a>

#### SpatialUI/Tensor/ColorVolume.hpp

Paint solid tensors, bind reusable field IDs, and create navigable OKLab samples. Compare the swatch's logical requested position to its mapped display RGB; Volume::slab filters lightness without creating a second palette model.

~~~cpp
#pragma once
#include "Recipes.hpp"
#include <array>

namespace spatialui::tensor::color {
inline Element& paint(Element& e,RGB rgb){
 if(!valid(rgb))throw std::invalid_argument("Invalid sRGB color");
 return set(set(set(set(e,field::material,float(Material::solidColor)),field::red,rgb.r),field::green,rgb.g),field::blue,rgb.b);
}
inline Element& bind(Element& e,FieldId id,float mix=1.f){
 if((!id&&mix!=0)||id>maxFields||!(mix>=0&&mix<=1))throw std::invalid_argument("Invalid field binding");
 set(e,field::colorField,mix==0?0.f:float(id));
 return set(e,field::fieldMix,mix);
}
inline Element bind(Element&& e,FieldId id,float mix=1.f){bind(e,id,mix);return e;}
struct VolumeBounds {
 float x=326,y=327,z=0,depth=200;   // center and half depth
 float abScale=730;                // scene units per OKLab a or b unit
 float width=62,height=45;
};
struct VolumeSwatch {Id id;Lab color;};
class Volume {
 VolumeBounds space_;
 std::vector<VolumeSwatch> entries_;
 static Element& position(Element& e,const VolumeBounds& b,Lab p){
  set(e,field::x,b.x+p.a*b.abScale);
  set(e,field::y,b.y-p.b*b.abScale);
  set(e,field::z,b.z+(p.L*2-1)*b.depth);
  return e;
 }
public:
 Volume(Scene& scene,VolumeBounds space,std::span<const Lab> colors,uint32_t actionBase=400):space_(space){
  if(colors.empty()||colors.size()>Scene::maxElements||!actionBase||actionBase>16777215-colors.size()||
     !(space.abScale>0&&space.depth>0))throw std::invalid_argument("Invalid Color Volume");
  for(auto c:colors){
   auto e=recipe::button({space.x,space.y,space.width,space.height,space.z},
      0,actionBase+uint32_t(entries_.size()),Material::solidColor);
   paint(position(e,space,c),swatch(c).rgb);
   set(e,field::draggable,1);set(e,field::dragPlane,float(DragPlane::xy));
   set(e,field::radius,8);set(e,field::pressDepth,0);set(e,field::tags,1);
   entries_.push_back({scene.add(e),c});
  }
 }
 [[nodiscard]] std::span<const VolumeSwatch> entries()const{return entries_;}
 [[nodiscard]] bool has(Id id)const{
  return std::ranges::any_of(entries_,[id](const auto& e){return e.id==id;});
 }
 [[nodiscard]] Swatch value(Id id)const{
  for(auto e:entries_)if(e.id==id)return swatch(e.color);
  throw std::out_of_range("Unknown volume swatch");
 }
 void move(Window& w,Id id,Lab p){
  auto rgb=swatch(p).rgb;
  for(auto& entry:entries_)if(entry.id==id){
   auto e=w.authored(id);paint(position(e,space_,p),rgb);w.write(id,e);entry.color=p;return;
  }
  throw std::out_of_range("Unknown volume swatch");
 }
 [[nodiscard]] Lab drag(Lab start,const PointerState& input)const{
  return {start.L,std::clamp(start.a+input.dx/space_.abScale,-.24f,.24f),
                  std::clamp(start.b-input.dy/space_.abScale,-.24f,.24f)};
 }
 [[nodiscard]] Slice slab(float lo,float hi)const{
  if(!(lo>=0&&lo<=hi&&hi<=1))throw std::invalid_argument("Invalid lightness slice");
  return {space_.z+(lo*2-1)*space_.depth,space_.z+(hi*2-1)*space_.depth};
 }
};
}
~~~

<a id="api-spatialui-tensor-controls-hpp"></a>

#### SpatialUI/Tensor/Controls.hpp

Build small lists, groups and modal dialogs in a Scene. Collection is a handle set, not a virtual data model. For larger collections use DataView and keep RowIds separate.

~~~cpp
#pragma once
#include "Layout.hpp"
#include "Recipes.hpp"
#include <span>
#include <string_view>
namespace spatialui::tensor::controls {
struct Item {std::string_view label;uint32_t action;unsigned indent=0;};
struct Collection {std::vector<Id> ids;Id panel=0;uint32_t group=0;};
inline Collection list(Scene& scene,recipe::Bounds bounds,std::span<const Item> children,Role kind,uint32_t group,bool pinned=false){
 Collection result;result.group=group;
 auto base=recipe::panel(bounds,Material::opaque);set(base,field::role,float(kind));set(base,field::group,float(group));set(base,field::pinned,float(pinned));
 result.panel=scene.add(base);result.ids.push_back(result.panel);
 for(std::size_t i=0;i<children.size();i++){
  const auto& row=children[i];
  auto cell=recipe::button({float(row.indent)*14,0,bounds.width-24,33,bounds.z+2},scene.text(row.label),row.action);
  set(cell,field::align,float(Align::left));set(cell,field::group,float(group));set(cell,field::pinned,float(pinned));set(cell,field::fontSize,16);
  set(cell,field::role,float(kind==Role::tree?Role::treeItem:kind==Role::menu?Role::menuItem:Role::listItem));
  layout::slot(cell,result.panel,Layout::column,unsigned(i),1,unsigned(children.size()),0,5,9,0,.90f);
  result.ids.push_back(scene.add(cell));
 }
 return result;
}
inline Collection dialog(Scene& s,recipe::Bounds bounds,std::string_view title,std::span<const Item> commands,uint32_t group){
 Collection result;result.group=group;
 auto pane=recipe::panel(bounds,Material::highContrast);
 set(pane,field::role,float(Role::dialog));set(pane,field::group,float(group));set(pane,field::pinned,1);
 set(pane,field::caption,float(s.text(title)));set(pane,field::fontSize,23);
 result.panel=s.add(pane);result.ids.push_back(result.panel);
 for(unsigned j=0;j<commands.size();j++){
  auto b=recipe::button({0,58,100,38,bounds.z+3},s.text(commands[j].label),commands[j].action,Material::opaque);
  set(b,field::group,float(group));set(b,field::pinned,1);set(b,field::fontSize,16);
  layout::slot(b,result.panel,Layout::row,j,unsigned(commands.size()),1,12,0,30,1,0);
  result.ids.push_back(s.add(b));
 }
 return result;
}
inline void show(Window& w,const Collection& c,bool visible,bool modal=false){
 std::vector<Edit> patches;
 for(auto id:c.ids){auto e=w.authored(id);set(e,field::opacity,visible?1.f:0.f);set(e,field::enabled,visible?1.f:0.f);patches.push_back({id,e});}
 w.apply(patches);
 if(modal)w.setModalGroup(visible?std::optional<uint32_t>(c.group):std::nullopt);
}
inline void showRow(Window& w,Id id,bool v){auto e=w.authored(id);set(e,field::opacity,v?1.f:0.f);set(e,field::enabled,v?1.f:0.f);w.write(id,e);}
}
~~~

<a id="api-spatialui-tensor-dataview-hpp"></a>

#### SpatialUI/Tensor/DataView.hpp

Fixed Tensor pool backed by a validated 64-bit row model. Projection changes, scrolling and editing reuse physical IDs. Use View::rowInSlot for mapping, not a slot ID as a database key. Never dispatch a recycled slot without looking at current data and input.

~~~cpp
#pragma once
#include "Recipes.hpp"
#include "Scroll.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
namespace spatialui::tensor::data {
using RowId=std::uint64_t; // Application data identity, never encoded into a float tensor cell.
struct Column {
 std::string name;
 bool editable=true;
 // Optional strict weak ordering (numeric, locale-aware, etc.); default is ASCII-case-insensitive text.
 std::function<bool(std::string_view,std::string_view)> less{};
};
struct Row { RowId id=0,parent=0; std::vector<std::string> cells; };
inline bool validText(std::string_view s){
 // Single-line data columns use the shared caption resource's UTF-8 budget.
 if(s.size()>Scene::maxTextBytes)return false;
 for(std::size_t i=0;i<s.size();){
  auto c=static_cast<unsigned char>(s[i++]);
  if(c<0x80){if(c<0x20||c==0x7f)return false;continue;}
  unsigned n=0; unsigned cp=0,min=0;
  if(c>=0xc2&&c<=0xdf){n=1;cp=c&31;min=0x80;}
  else if(c>=0xe0&&c<=0xef){n=2;cp=c&15;min=0x800;}
  else if(c>=0xf0&&c<=0xf4){n=3;cp=c&7;min=0x10000;}
  else return false;
  if(n>s.size()-i)return false;
  while(n--){auto t=static_cast<unsigned char>(s[i++]);if((t&0xc0)!=0x80)return false;cp=(cp<<6)|(t&63);}
  if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)||(cp>=0x80&&cp<=0x9f)||cp==0x2028||cp==0x2029)return false;
 }
 return true;
}
class Model {
 std::vector<Column> columns_;
 std::vector<Row> rows_;
 std::unordered_map<RowId,std::size_t> index_;
 std::unordered_map<RowId,std::vector<RowId>> children_;
 std::uint64_t revision_=1;
public:
 Model(std::vector<Column> columns,std::vector<Row> rows={}):columns_(std::move(columns)){
  if(columns_.empty())throw std::invalid_argument("Data view model needs columns");
  for(const auto& c:columns_)if(!validText(c.name))throw std::invalid_argument("Invalid data column name");
  replaceRows(std::move(rows));
 }
 // Replaces a data snapshot atomically. Stable RowIds preserve selection across snapshots.
 void replaceRows(std::vector<Row> rows){
  std::unordered_map<RowId,std::size_t> index;
  std::unordered_map<RowId,std::vector<RowId>> children;
  index.reserve(rows.size());
  for(std::size_t i=0;i<rows.size();++i){
   const auto& r=rows[i];
   if(!r.id||!index.emplace(r.id,i).second||r.cells.size()!=columns_.size())throw std::invalid_argument("Invalid data row");
   for(const auto& s:r.cells)if(!validText(s))throw std::invalid_argument("Invalid data cell");
   children[r.parent].push_back(r.id);
  }
  for(const auto& r:rows)if(r.parent&&!index.contains(r.parent))throw std::invalid_argument("Missing data row parent");
  std::vector<unsigned char> seen(rows.size(),0);
  for(std::size_t n=0;n<rows.size();++n){
   std::size_t i=n;
   while(seen[i]==0){
    seen[i]=1;const auto p=rows[i].parent;if(!p){i=rows.size();break;}i=index.at(p);
   }
   if(i!=rows.size()&&seen[i]==1)throw std::invalid_argument("Data row parent cycle");
   for(i=n;i<rows.size()&&seen[i]==1;){
    seen[i]=2;const auto p=rows[i].parent;if(!p)break;i=index.at(p);
   }
  }
  rows_=std::move(rows);index_=std::move(index);children_=std::move(children);++revision_;
 }
 [[nodiscard]] const std::vector<Column>& columns()const noexcept{return columns_;}
 [[nodiscard]] const std::vector<Row>& rows()const noexcept{return rows_;}
 [[nodiscard]] const Row* find(RowId id)const{auto i=index_.find(id);return i==index_.end()?nullptr:&rows_[i->second];}
 [[nodiscard]] const std::vector<RowId>& children(RowId parent)const{
  static const std::vector<RowId> empty;auto p=children_.find(parent);return p==children_.end()?empty:p->second;
 }
 [[nodiscard]] std::uint64_t revision()const noexcept{return revision_;}
 // Read-only columns prohibit end-user editing, not application data updates.
 bool setCell(RowId row,std::size_t column,std::string value){
  auto i=index_.find(row);
  if(i==index_.end()||column>=columns_.size()||!validText(value))return false;
  auto& old=rows_[i->second].cells[column];
  if(old!=value){old=std::move(value);++revision_;}return true;
 }
};
enum class Mode {list,tree,table};
struct Options {
 Mode mode=Mode::table;
 recipe::Bounds bounds{};
 unsigned visibleRows=6;
 uint32_t group=0, actionBase=120;
 bool pinned=false;
 bool elasticSpacing=false; // preserve compact legacy layout unless enabled
};
struct Position {RowId row=0;std::size_t column=0;friend bool operator==(const Position&,const Position&)=default;};
struct VisibleRow {RowId row=0;unsigned depth=0;};
class View {
 struct Cell {Id id=0;Text text=0;};
 struct EditingCell {Position logical;Cell physical;std::string initial;};
 std::shared_ptr<Model> model_;
 Options opts_;
 Cell panel_,status_,up_,down_,edit_,filterBox_;
 std::vector<Cell> cells_,headers_;
 std::vector<Position> mapping_;
 std::vector<VisibleRow> visible_;
 std::unordered_set<RowId> expanded_;
 std::optional<std::size_t> sortColumn_;
 std::optional<EditingCell> editing_;
 bool ascending_=true,filtering_=false,jumping_=false,shown_=true;
 std::uint64_t revision_=0;
 std::string filter_;
 Position chosen_{};
 std::size_t first_=0;
 scroll::Axis scroll_;
 scroll::PushPull neighbors_;
 uint64_t consumedFrame_=0;
 Position pressed_{};
 uint64_t pressFrame_=0;
 void snap(std::size_t first){neighbors_.reset();scroll_.limit(double(maxFirst()));scroll_.seek(double(first),true);first_=scroll_.first();}
 [[nodiscard]] float rowGap(float pitch)const noexcept{return opts_.elasticSpacing?std::clamp(pitch*.30f,3.f,14.f):3.f;}
 [[nodiscard]] scroll::Viewport viewport()const{
  const auto b=opts_.bounds;const auto left=b.x-b.width*.5f,top=b.y-b.height*.5f+59;
  return {left+8,top,left+b.width-8,top+b.height-92};
 }
 static std::string fold(std::string_view text){
  std::string out(text);for(char& c:out)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return out;
 }
 static std::string prefix(std::string_view s,std::size_t max){
  if(s.size()<=max)return std::string(s);
  if(max<3)return {};
  max-=3;while(max&&(static_cast<unsigned char>(s[max])&192)==128)--max;
  return std::string(s.substr(0,max))+"…";
 }
 uint32_t action(unsigned i)const{return opts_.actionBase+i;}
 Cell control(Scene& scene,recipe::Bounds bounds,std::string_view label,uint32_t actionCode,Role role,Material surface){
  const auto text=scene.text(label);
  auto e=recipe::button(bounds,text,actionCode,surface);
  set(e,field::group,float(opts_.group));set(e,field::pinned,float(opts_.pinned));
  set(e,field::role,float(role));set(e,field::fontSize,14);
  set(e,field::align,float(Align::left));
  return {scene.add(e),text};
 }
 void rebuild(){
  visible_.clear();
  std::unordered_set<RowId> matches;
  if(!filter_.empty()){
   const auto query=fold(filter_);
   for(const auto& r:model_->rows()){
    if(std::none_of(r.cells.begin(),r.cells.end(),[&](const std::string& s){return fold(s).find(query)!=std::string::npos;}))continue;
    matches.insert(r.id);
    if(opts_.mode==Mode::tree)for(auto p=r.parent;p;){
     // An already-added ancestor has already had its own ancestors added.
     if(!matches.insert(p).second)break;p=model_->find(p)->parent;
    }
   }
  }
  auto sort=[&](std::vector<RowId>& v){
   if(!sortColumn_)return;
   // Compare case-insensitively for ASCII while leaving non-ASCII UTF-8 intact.
   const auto less=[](std::string_view a,std::string_view b){
    auto foldChar=[](unsigned char c){return c>='A'&&c<='Z'?c+32:int(c);};
    return std::lexicographical_compare(a.begin(),a.end(),b.begin(),b.end(),[&](char x,char y){return foldChar(x)<foldChar(y);});
   };
   auto at=*sortColumn_;
   std::stable_sort(v.begin(),v.end(),[&](RowId x,RowId y){
    const auto& a=model_->find(x)->cells[at];const auto& b=model_->find(y)->cells[at];
    const auto& custom=model_->columns()[at].less;
    if(custom)return ascending_?custom(a,b):custom(b,a);
    return ascending_?less(a,b):less(b,a);
   });
  };
  if(opts_.mode==Mode::tree){
   std::vector<VisibleRow> pending;
   auto push=[&](RowId parent,unsigned depth){
    auto c=model_->children(parent);sort(c);
    for(auto i=c.rbegin();i!=c.rend();++i)if(filter_.empty()||matches.contains(*i))pending.push_back({*i,depth});
   };
   push(0,0);
   while(!pending.empty()){
    auto entry=pending.back();pending.pop_back();
    visible_.push_back(entry);
    if(expanded_.contains(entry.row)||!filter_.empty())push(entry.row,entry.depth+1);
   }
  }else{
   std::vector<RowId> ids;ids.reserve(model_->rows().size());
   for(const auto& r:model_->rows())if(filter_.empty()||matches.contains(r.id))ids.push_back(r.id);
   sort(ids);for(auto id:ids)visible_.push_back({id,0});
  }
  if(!model_->find(chosen_.row))chosen_={};
  scroll_.limit(double(maxFirst()));first_=scroll_.first();revision_=model_->revision();
 }
 [[nodiscard]] std::size_t maxFirst()const noexcept{return visible_.size()>opts_.visibleRows?visible_.size()-opts_.visibleRows:0;}
 [[nodiscard]] std::size_t cols()const noexcept{return model_->columns().size();}
 [[nodiscard]] std::optional<VisibleRow> at(unsigned slot)const{
  if(slot<=opts_.visibleRows&&first_+slot<visible_.size())return visible_[first_+slot];return {};
 }
 static void caption(Window& w,Cell cell,std::string_view s){if(w.caption(cell.text)!=s)w.setCaption(cell.text,s);}
 void resolveEdit(Window& w,bool stop){
  if(jumping_&&(stop||w.editing()!=status_.id)){
   if(w.editing()==status_.id)w.finishEdit(true);
   auto raw=w.caption(status_.text);std::size_t destination=0;
   if(!raw.empty()&&std::all_of(raw.begin(),raw.end(),[](char c){return c>='0'&&c<='9';})){
    for(char c:raw){
     const auto digit=std::size_t(c-'0');
     if(destination>(std::numeric_limits<std::size_t>::max()-digit)/10){destination=std::numeric_limits<std::size_t>::max();break;}
     destination=destination*10+digit;
    }
    if(destination)snap(std::min(destination-1,maxFirst()));
   }
   jumping_=false;
  }
  if(filtering_&&(stop||w.editing()!=filterBox_.id)){
   if(w.editing()==filterBox_.id)w.finishEdit(true);
   filter_=w.caption(filterBox_.text);snap(0);revision_=0;filtering_=false;
  }
  if(editing_&&(stop||w.editing()!=editing_->physical.id)){
   const auto e=std::move(*editing_);editing_.reset();
   if(w.editing()==e.physical.id)w.finishEdit(true);
   // Do not overwrite a concurrent application-side row edit.
   const auto* current=model_->find(e.logical.row);
   if(current&&current->cells[e.logical.column]==e.initial)
    model_->setCell(e.logical.row,e.logical.column,std::string(w.caption(e.physical.text)));
  }
 }
 void beginFilter(Window& w){
  resolveEdit(w,true);caption(w,filterBox_,filter_);w.beginEdit(filterBox_.id);filtering_=true;
 }
public:
 View(Scene& scene,std::shared_ptr<Model> model,Options opts):model_(std::move(model)),opts_(opts){
  const auto b=opts.bounds;
  if(!model_||!opts.visibleRows||opts.visibleRows>32||cols()>12||!std::isfinite(b.width)||!std::isfinite(b.height)||
     b.height<92.f+20.f*opts.visibleRows||b.width<std::max(206.f,62.f*float(cols()))||opts.actionBase>65000u||opts.actionBase==0)
   throw std::invalid_argument("Invalid data view geometry or capacity");
  // Scene is small and copyable; stage pool allocation to avoid leaving a partial view on failure.
  Scene s=scene;
  const auto xt=b.x-b.width*.5f,yt=b.y-b.height*.5f;
  panel_=control(s,b,"",0,opts.mode==Mode::tree?Role::tree:Role::list,Material::opaque);
  filterBox_=control(s,{xt+(b.width-112.f)*.5f+8,yt+18,b.width-112.f,25,b.z+1},"",action(0),Role::textField,Material::neutral);
  edit_=control(s,{xt+b.width-52,yt+18,88,25,b.z+1},"Edit cell",action(1),Role::button,Material::neutral);
  up_=control(s,{xt+b.width-101,yt+b.height-16,65,24,b.z+1},"Up",action(2),Role::button,Material::neutral);
  down_=control(s,{xt+b.width-37,yt+b.height-16,58,24,b.z+1},"Down",action(3),Role::button,Material::neutral);
  status_=control(s,{xt+(b.width-145.f)*.5f+8,yt+b.height-16,b.width-145.f,24,b.z+1},"",action(4),Role::button,Material::outline);
  const float w=(b.width-16.f)/float(cols()),h=(b.height-92.f)/float(opts.visibleRows);
  for(unsigned c=0;c<cols();++c)
   headers_.push_back(control(s,{xt+8+w*(c+.5f),yt+45,w-3,23,b.z+1},"",action(5+c),Role::button,Material::outline));
  for(unsigned r=0;r<=opts.visibleRows;++r)for(unsigned c=0;c<cols();++c)
   cells_.push_back(control(s,{xt+8+w*(c+.5f),yt+59+h*(r+.5f),w-3,h-rowGap(h),b.z+1},"",action(5+unsigned(cols())+r*unsigned(cols())+c),Role::listItem,Material::neutral));
  if(opts_.elasticSpacing)neighbors_.tune(rowGap(h),.45);
  mapping_.resize(cells_.size());rebuild();scene=std::move(s);
 }
 View(const View&)=delete;View& operator=(const View&)=delete;
 View(View&&)=default;View& operator=(View&&)=default;
 [[nodiscard]] std::shared_ptr<Model> model()const{return model_;}
 [[nodiscard]] Mode mode()const noexcept{return opts_.mode;}
 [[nodiscard]] Position selected()const noexcept{return chosen_;}
 [[nodiscard]] std::size_t selectedColumn()const noexcept{return chosen_.column;}
 [[nodiscard]] std::size_t offset()const noexcept{return first_;}
 [[nodiscard]] double scrollPosition()const noexcept{return scroll_.position();}
 [[nodiscard]] std::size_t rowCount()const noexcept{return visible_.size();}
 [[nodiscard]] std::size_t cellPoolSize()const noexcept{return cells_.size();}
 [[nodiscard]] std::optional<VisibleRow> rowInSlot(unsigned slot)const{return at(slot);}
 [[nodiscard]] Id cellTensor(unsigned row,unsigned column)const{
  return row<=opts_.visibleRows&&column<cols()?cells_[row*cols()+column].id:0;
 }
 [[nodiscard]] Id jumpTensor()const noexcept{return status_.id;}
 [[nodiscard]] Id filterTensor()const noexcept{return filterBox_.id;}
 [[nodiscard]] Id editTensor()const noexcept{return edit_.id;}
 [[nodiscard]] Id scrollTensor(bool down)const noexcept{return down?down_.id:up_.id;}
 [[nodiscard]] Id headerTensor(unsigned col)const noexcept{return col<headers_.size()?headers_[col].id:0;}
 [[nodiscard]] std::string_view filterText()const noexcept{return filter_;}
 [[nodiscard]] bool isEditing()const noexcept{return editing_.has_value();}
 [[nodiscard]] bool owns(Id id)const noexcept{return id>=panel_.id&&id<=cells_.back().id;}
 void refresh(Window& w){
  const auto active=w.editing();
  if((editing_&&active==editing_->physical.id)||(filtering_&&active==filterBox_.id)||(jumping_&&active==status_.id))return;
  if(revision_!=model_->revision())rebuild();
  const auto b=opts_.bounds;const auto xt=b.x-b.width*.5f;
  const auto table=opts_.mode==Mode::table;
  const float width=(b.width-16.f)/float(table?cols():1);
  const auto current=w.editing();
  const auto clip=viewport();
  const float pitch=(b.height-92.f)/float(opts_.visibleRows);
  std::vector<Edit> patches;patches.reserve(cells_.size()+headers_.size()+6);
  auto patch=[&](Cell cell,bool active,Role role,std::optional<Material> style={},std::optional<float> x={},std::optional<float> size={},std::optional<float> y={}){
   auto e=w.authored(cell.id);
   set(e,field::opacity,shown_&&active?1.f:0.f);set(e,field::enabled,shown_&&active?1.f:0.f);
   set(e,field::role,float(role));
   if(style)set(e,field::material,float(*style));
   if(x)set(e,field::x,*x);if(size)set(e,field::width,*size);
   if(y){set(e,field::y,*y);clip.clip(e);}
   if(e.data()!=w.authored(cell.id).data())patches.push_back({cell.id,e});
  };
  patch(panel_,true,opts_.mode==Mode::tree?Role::tree:Role::list);
  patch(status_,true,Role::button);
  patch(filterBox_,true,Role::textField);patch(edit_,true,Role::button);
  patch(up_,scroll_.target()>0,Role::button);patch(down_,scroll_.target()<maxFirst(),Role::button);
  if(!shown_){if(!patches.empty())w.apply(patches);return;}
  if(current!=filterBox_.id)caption(w,filterBox_,filter_.empty()?std::string_view("Filter rows…"):std::string_view(filter_));
  caption(w,status_,visible_.empty()?"No matching rows":
      std::to_string(first_+1)+"–"+std::to_string(std::min(first_+opts_.visibleRows+(scroll_.fraction()>0?1:0),visible_.size()))+" / "+std::to_string(visible_.size())+"  |  Jump to row");
  for(unsigned c=0;c<cols();++c){
   auto& cell=headers_[c];patch(cell,table||c==0,Role::button,{},xt+8+width*(c+.5f),width-3);
   if(table||c==0){
    std::string status=sortColumn_==c?(ascending_?" ↑":" ↓"):"";
    caption(w,cell,prefix(model_->columns()[c].name,36)+status);
   }
  }
  const auto focus=w.focused();
  Position logicalFocus{};
  for(unsigned i=0;i<cells_.size();++i)if(cells_[i].id==focus){logicalFocus=mapping_[i];break;}
  Id newFocus=0;
  for(unsigned i=0;i<=opts_.visibleRows;++i){
   auto entry=at(i);
   const float y=clip.top+pitch*(i+.5f-scroll_.fraction())+neighbors_.offset(double(first_)+i);
   for(unsigned c=0;c<cols();++c){
    const auto cell=cells_[i*cols()+c];
    const bool shown=entry&&(table||c==0)&&y+(pitch-rowGap(pitch))*.5f>clip.top&&y-(pitch-rowGap(pitch))*.5f<clip.bottom;
    const auto indent=shown&&!table&&opts_.mode==Mode::tree?std::min(entry->depth,8u)*11.f:0.f;
    const auto position=shown?Position{entry->row,c}:Position{};
    mapping_[i*cols()+c]=position;
    const auto picked=shown&&chosen_==position;
    if(shown&&logicalFocus==position)newFocus=cell.id;
    patch(cell,shown,opts_.mode==Mode::tree?Role::treeItem:Role::listItem,picked?Material::accent:Material::neutral,
          xt+8+width*(c+.5f)+indent*.5f,width-3-indent,y);
    if(!shown||current==cell.id)continue;
    const auto& value=model_->find(entry->row)->cells[c];
    std::string marker;
    if(opts_.mode==Mode::tree&&!model_->children(entry->row).empty())
     marker=expanded_.contains(entry->row)||!filter_.empty()?"−  ":"+  ";
    // Keep full application values in the model; caption is only the visible cell preview.
    const float room=std::max(8.f,width-24.f-indent-float(marker.size())*4.f);
    caption(w,cell,marker+prefix(value,std::size_t(std::clamp(room/6.f,3.f,75.f))));
   }
  }
  if(!patches.empty())w.apply(patches);
  if(logicalFocus.row&&current==0&&newFocus!=focus)
   w.requestFocus(newFocus?newFocus:filterBox_.id);
  for(unsigned i=0;i<=opts_.visibleRows;++i){
   if(mapping_[i*cols()+chosen_.column]==chosen_&&chosen_.row&&(table||chosen_.column==0)){
    const auto cell=cellTensor(i,unsigned(chosen_.column));
    if(current==0&&w.selected()!=cell)w.select(cell);return;
   }
  }
  if(owns(w.selected())&&current==0)w.select(0);
 }
 // Invoked after the normal Window::frame()/native IME processing.
 void tick(Window& w){
  bool completed=(editing_&&w.editing()!=editing_->physical.id)||(filtering_&&w.editing()!=filterBox_.id)||(jumping_&&w.editing()!=status_.id);
  resolveEdit(w,false);if(completed||revision_!=model_->revision())refresh(w);
  if(!shown_||consumedFrame_==w.frameNumber())return;
  consumedFrame_=w.frameNumber();const auto input=w.lastInput();
  if(input.mouse==glass::Pointer::press){
   pressed_={};pressFrame_=consumedFrame_;auto hit=w.hovered();
   for(unsigned i=0;i<cells_.size();++i)if(cells_[i].id==hit){pressed_=mapping_[i];break;}
  }
  if(input.mouse==glass::Pointer::release){pressed_={};pressFrame_=0;}
  const auto clip=viewport();
  if(!w.editing()&&input.scrollY&&clip.contains(input.x,input.y)){
   const double pitch=(clip.bottom-clip.top)/opts_.visibleRows;
   scrollBy(w,-2.4*input.scrollY, std::floor(scroll_.position()+(input.y-clip.top)/pitch));
  }
  const auto last=scroll_.position();const auto reduced=w.reducedMotion();
  const bool moved=scroll_.advance(input.delta,reduced);
  const bool stretched=neighbors_.advance(scroll_.position()-last,input.delta,reduced);
  if(moved||stretched){first_=scroll_.first();refresh(w);}
 }
 void show(Window& w,bool show){
  resolveEdit(w,true);shown_=show;
  if(!show){
   std::vector<Edit> edits;
   for(Id id=panel_.id;id<=cells_.back().id;++id){auto e=w.authored(id);set(e,field::enabled,0);set(e,field::opacity,0);edits.push_back({id,e});}
   w.apply(edits);if(owns(w.selected()))w.select(0);
  }else refresh(w);
 }
 void scroll(Window& w,int rows){
  resolveEdit(w,true);if(revision_!=model_->revision())rebuild();
  snap(std::size_t(std::clamp(double(first_)+rows,0.,double(maxFirst()))));refresh(w);
 }
 void scrollTo(Window& w,std::size_t offset){
  resolveEdit(w,true);if(revision_!=model_->revision())rebuild();
  snap(std::min(offset,maxFirst()));refresh(w);
 }
 void scrollBy(Window& w,double rows,std::optional<double> anchor={}){
  resolveEdit(w,true);if(revision_!=model_->revision())rebuild();
  if(!std::isfinite(rows))return;
  const auto immediate=w.reducedMotion();
  const double prior=scroll_.target();
  scroll_.by(rows,immediate);
  if(opts_.elasticSpacing&&!immediate&&prior!=scroll_.target())
   neighbors_.engage(anchor.value_or(double(first_)+double(opts_.visibleRows/2)));
  if(immediate){neighbors_.reset();first_=scroll_.first();refresh(w);}
 }
 void filter(Window& w,std::string value){
  if(!validText(value))throw std::invalid_argument("Invalid data filter");
  resolveEdit(w,true);filter_=std::move(value);snap(0);rebuild();refresh(w);
 }
 void sort(Window& w,std::size_t column,bool ascending=true){
  if(column>=cols())throw std::out_of_range("Data view sort column");
  resolveEdit(w,true);sortColumn_=column;ascending_=ascending;snap(0);rebuild();refresh(w);
 }
 void setMode(Window& w,Mode mode){
  resolveEdit(w,true);opts_.mode=mode;if(mode!=Mode::table)chosen_.column=0;snap(0);rebuild();refresh(w);
 }
 bool expand(Window& w,RowId row,bool open){
  if(model_->children(row).empty())return false;
  resolveEdit(w,true);if(open)expanded_.insert(row);else expanded_.erase(row);
  rebuild();refresh(w);return true;
 }
 bool select(Window& w,Position target,bool reveal=true){
  if(!model_->find(target.row)||target.column>=cols()||(opts_.mode!=Mode::table&&target.column))return false;
  resolveEdit(w,true);if(revision_!=model_->revision())rebuild();
  chosen_=target;
  if(reveal){
   const auto found=std::find_if(visible_.begin(),visible_.end(),[&](const VisibleRow& row){return row.row==target.row;});
   if(found!=visible_.end()){
    const auto index=std::size_t(found-visible_.begin());
    const auto firstVisible=first_+(scroll_.fraction()>0?1:0);
    if(index<firstVisible)snap(index);else if(index-first_>=opts_.visibleRows)snap(index-opts_.visibleRows+1);
   }
  }
  refresh(w);return true;
 }
 bool beginEdit(Window& w){
  resolveEdit(w,true);
  const auto* row=model_->find(chosen_.row);
  if(!row||!model_->columns()[chosen_.column].editable||!shown_)return false;
  if(scroll_.moving()){scroll_.seek(scroll_.position(),true);first_=scroll_.first();}
  neighbors_.reset();refresh(w);
  for(unsigned i=0;i<=opts_.visibleRows;++i)if(mapping_[i*cols()+chosen_.column]==chosen_&&chosen_.row){
   const auto cell=cells_[i*cols()+chosen_.column];const auto& value=row->cells[chosen_.column];
   caption(w,cell,value);w.beginEdit(cell.id);editing_=EditingCell{chosen_,cell,value};return true;
  }
  return false;
 }
 bool handle(Window& w,Action a){
  if(!shown_||!a.code||!owns(a.tensor))return false;
  if(a.tensor==filterBox_.id){beginFilter(w);return true;}
  if(a.tensor==edit_.id){beginEdit(w);return true;}
  if(a.tensor==status_.id){resolveEdit(w,true);caption(w,status_,std::to_string(first_+1));w.beginEdit(status_.id);
   w.selectText(0,w.caption(status_.text).size());jumping_=true;return true;}
  if(a.tensor==up_.id||a.tensor==down_.id){scrollBy(w,a.tensor==up_.id?-1:1);return true;}
  for(unsigned c=0;c<headers_.size();++c)if(headers_[c].id==a.tensor){
   if(opts_.mode==Mode::table||c==0)sort(w,c,sortColumn_==c?!ascending_:true);return true;
  }
  for(unsigned i=0;i<cells_.size();++i)if(cells_[i].id==a.tensor){
   if(const auto position=mapping_[i];position.row&&model_->find(position.row)){
    if(w.lastInput().mouse==glass::Pointer::release&&pressFrame_&&pressFrame_<w.frameNumber()&&pressed_!=position)return true;
    const auto id=position.row;
    if(opts_.mode==Mode::tree&&!model_->children(id).empty()) { select(w,position,false);expand(w,id,!expanded_.contains(id)); }
    else if(chosen_==position)beginEdit(w);
    else select(w,position,false);
   }
   return true;
  }
  return false;
 }
};
} // namespace spatialui::tensor::data
~~~

<a id="api-spatialui-tensor-document-hpp"></a>

#### SpatialUI/Tensor/Document.hpp

Separate grapheme-aware UTF-8 model and reusable line viewer. Selection/style offsets are bytes on grapheme boundaries. View borrows the model and the Window; destroy it before either owner.

~~~cpp
#pragma once

#include "SpatialUI/Tensor/Scene.hpp"
#include <array>
#include <compare>
#include <memory>

namespace spatialui::tensor {

enum class TextStyle : unsigned {
 plain=0, bold=1, italic=2, underline=4, monospace=8
};
constexpr TextStyle operator|(TextStyle a,TextStyle b){return TextStyle(unsigned(a)|unsigned(b));}

struct StyledRange {
 std::size_t begin=0,end=0;
 TextStyle style=TextStyle::plain;
 auto operator<=>(const StyledRange&)const=default;
};

// Document offsets are UTF-8 byte offsets on grapheme boundaries. Text and
// formatting belong to the document, not to the recycled visual line tensors.
class Document {
 struct Impl;
 std::unique_ptr<Impl> p_;
public:
 static constexpr std::size_t maxBytes=1u<<20,maxUndo=128;
 explicit Document(std::string_view initial={});
 ~Document();
 Document(const Document&)=delete;
 Document& operator=(const Document&)=delete;
 [[nodiscard]] std::string_view text()const;
 [[nodiscard]] std::span<const StyledRange> styles()const;
 [[nodiscard]] std::size_t caret()const,anchor()const;
 [[nodiscard]] std::pair<std::size_t,std::size_t> selection()const;
 [[nodiscard]] std::string_view selectedText()const;
 [[nodiscard]] TextStyle typingStyle()const;
 [[nodiscard]] uint64_t revision()const;
 [[nodiscard]] std::span<const std::size_t> boundaries()const;
 void select(std::size_t anchor,std::size_t caret);
 void insert(std::string_view);
 void erase(bool backward=true);
 void move(int direction,bool extend=false);
 void toggle(TextStyle style);
 bool undo();
 bool redo();
};

struct DocumentLine {
 std::size_t begin,end;
 bool placeholder=false;
 auto operator<=>(const DocumentLine&)const=default;
};

// Supply fixed viewport rows with unique caption assets. Any number of document
// lines are mapped to this pool; the same row tensors perform draw and picking.
class DocumentView {
 friend class Window;
 struct Impl;std::unique_ptr<Impl> p_;
 void input(unsigned code,std::string_view,bool preedit);
 bool ownsRow(Id)const;
public:
 DocumentView(Window&,Document&,std::span<const Id> visibleRows,float widthPx,float fontPx=18,std::size_t viewportLines=0);
 ~DocumentView();
 DocumentView(const DocumentView&)=delete;
 DocumentView& operator=(const DocumentView&)=delete;
 void focus();
 void blur();
 [[nodiscard]] bool focused()const;
 void setWidth(float widthPx);
 void scroll(int lines);
 void scrollBy(double lines);
 void tick(bool acceptWheel=true);
 [[nodiscard]] double scrollPosition()const noexcept;
 void refresh();
 bool handle(Action,bool extend=false);
 [[nodiscard]] std::size_t firstLine()const,lineCount()const;
 [[nodiscard]] std::span<const DocumentLine> lines()const;
 [[nodiscard]] std::string_view preedit()const;
};

}
~~~

<a id="api-spatialui-tensor-film-hpp"></a>

#### SpatialUI/Tensor/Film.hpp

Tensor stock-renderer film assembly. Actors are tensors, authored keys use seconds, and run consumes the Film. Deterministic seeking supports frame-specific checks. For authored SVG artwork instead, see the source-only IllustratedFilm header.

~~~cpp
#pragma once
#include "Motion.hpp"
#include <initializer_list>
#include <optional>
#include <string>

namespace spatialui::tensor::film {
struct PoseKey {float second,x,y;motion::Ease incoming=motion::Ease::smooth;};
// A film owns its authoring scene and can be replayed at arbitrary times.
class Film {
 struct Actor {Id id;Element base;std::optional<std::size_t> parent;};
 struct Channel {std::size_t actor;Field field;motion::Track track;};
 struct PointChannel {std::size_t actor;std::vector<PoseKey> keys;};
 struct Span {std::size_t actor;float from,to,fade;};
 struct Cue {float from,to,x,y;std::string speaker,first,second;bool right;};
 Scene scene_{{0,false,{},false}};
 std::vector<Actor> actors_;
 std::vector<Channel> channels_;
 std::vector<PointChannel> moves_;
 std::vector<Span> windows_;
 std::vector<Cue> cues_;
 float duration_;
 std::size_t check(Id id)const;
public:
 explicit Film(float duration);
 Scene& scene(){return scene_;}
 Id add(Element);
 Id box(recipe::Bounds,color::RGB,float radius=0);
 Id ellipse(recipe::Bounds,color::RGB);
 Id path(recipe::Bounds,vector::PathId,color::RGB);
 Id label(recipe::Bounds,std::string_view,float size,Align align=Align::center,color::RGB ink={.92f,.95f,1.f});
 Id segment(vector::Point from,vector::Point to,float z,float thickness,color::RGB);
 void attach(Id child,Id parent);
 void track(Id,Field,std::initializer_list<motion::Keyframe>);
 void move(Id,std::initializer_list<PoseKey>);
 void visible(Id,float from,float to,float fade=.45f);
 // The small bubble tail points toward the left/right speaker.
 void say(float from,float to,float x,float y,std::string_view speaker,
          std::string_view first,std::string_view second={},bool right=false);
 int run(int argc,char** argv,std::string_view title)&&;
};
}
~~~

<a id="api-spatialui-tensor-image-hpp"></a>

#### SpatialUI/Tensor/Image.hpp

Installed advanced Tensor SDK. See Part II/III for behavior and resource contracts.

~~~cpp
#pragma once
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

namespace spatialui::tensor::image {
using Id = std::uint32_t;
enum class Fit : std::uint32_t { stretch, contain, cover };
inline constexpr unsigned maxImages = 32, maxEdge = 2048;
inline constexpr std::size_t maxPixels = 4u * 1024u * 1024u;
struct Pixels {
 unsigned width{}, height{};
 // Top-left row order, straight sRGB color and alpha; low byte is red.
 std::vector<std::uint32_t> rgba;
};
constexpr std::uint32_t rgba(std::uint8_t r,std::uint8_t g,std::uint8_t b,std::uint8_t a=255) noexcept {
 return std::uint32_t(r)|(std::uint32_t(g)<<8)|(std::uint32_t(b)<<16)|(std::uint32_t(a)<<24);
}
void validate(const Pixels&);
// Load PNG or JPEG. The decoded dimensions must fit maxEdge.
[[nodiscard]] Pixels load(const std::filesystem::path&);
[[nodiscard]] std::vector<std::uint32_t> pack(std::span<const Pixels>);
}
~~~

<a id="api-spatialui-tensor-imagepanel-hpp"></a>

#### SpatialUI/Tensor/ImagePanel.hpp

Installed advanced Tensor SDK. See Part II/III for behavior and resource contracts.

~~~cpp
#pragma once
#include "Image.hpp"
#include "Recipes.hpp"

namespace spatialui::tensor::image {
inline Element panel(recipe::Bounds bounds,Id source,Fit fit=Fit::contain,std::uint32_t action=0){
 auto e=action?recipe::button(bounds,0,action,Material::image):recipe::panel(bounds,Material::image);
 set(e,field::image,float(source));set(e,field::imageFit,float(fit));return e;
}
}
~~~

<a id="api-spatialui-tensor-inspector-hpp"></a>

#### SpatialUI/Tensor/Inspector.hpp

Capture authored values, solved state, pointer winner, focus and allocation diagnostics. Snapshot a reason before changing the pointer or applying the next frame, so your report describes the failure being inspected.

~~~cpp
#pragma once
#include "Scene.hpp"
#include <string_view>
#include <sstream>

namespace spatialui::tensor {
struct Inspection {
 Id tensor{},visibleHit{},selected{},focused{};
 Element authored;
 Sample resolved{};
 std::string text;
 std::string pointerExplanation;
 PickDiagnostics pick;
 WindowDiagnostics resources;
};

inline std::string_view pickReason(PickReason reason){
 switch(reason){
 case PickReason::nearest:return "Nearest eligible surface";
 case PickReason::pinnedOverlay:return "Pinned overlay outranks scene";
 case PickReason::equalDepthOrder:return "Equal depth; later tensor wins";
 case PickReason::blockingSurface:return "Front surface blocks the click";
 case PickReason::themeSelector:return "Built-in theme selector wins";
 default:return "No eligible surface at pointer";
 }
}

inline constexpr std::array<std::string_view,8> inspectionRows{
 "Transform","Geometry","Material","Input","Motion","Layout","Content","Semantics"
};

inline Inspection inspect(Window& window,Id id){
 const auto element=window.authored(id);
 const auto pick=window.pickDiagnostics();
 const Text token=Text(get(element,field::caption));
 return {id,pick.winner,window.selected(),window.focused(),element,window.solved(id),
         token?std::string(window.caption(token)):std::string{},
         std::string(pickReason(pick.reason)),pick,window.diagnostics()};
}

inline std::string inspectionReport(const Inspection& info){
 std::ostringstream out;
 out<<"Tensor "<<info.tensor<<" | selection "<<info.selected<<" | focus "<<info.focused<<"\n";
 out<<"Caption: "<<info.text<<"\nAuthored [8 x 8]:\n";
 for(std::size_t row=0;row<inspectionRows.size();++row){
  out<<inspectionRows[row]<<":";
  for(std::size_t col=0;col<Element::cols;++col)out<<" "<<info.authored.at(Row(row),col);
  out<<"\n";
 }
 const auto& q=info.resolved;
 out<<"Resolved xyz: "<<q.x<<" "<<q.y<<" "<<q.z<<"; size: "<<q.width<<" x "<<q.height
    <<"; yaw/pitch/roll: "<<q.yaw<<" "<<q.pitch<<" "<<q.roll<<"\n";
 out<<"Pointer: "<<info.pointerExplanation<<"; winner "<<info.pick.winner
    <<"; front "<<info.pick.frontSurface<<"; candidates "<<info.pick.candidates
    <<"; view "<<info.pick.view<<"; ray depth "<<info.pick.rayDepth<<"\n";
 const auto& r=info.resources;const auto& t=r.runtime;
 out<<"Frame "<<r.frame<<" | interval "<<t.intervalMs<<" ms | CPU frame "<<t.cpuFrameMs
    <<" ms | "<<t.width<<" x "<<t.height<<" | swapchain images "<<t.swapchainImages<<"\n";
 out<<"Tensors "<<r.elements<<"/"<<Scene::maxElements<<"; captions "<<r.captions<<"/"<<Scene::maxText
    <<"; color fields "<<r.colorFields<<"; vector paths "<<r.vectorPaths<<"; viewports "<<r.viewports<<"\n";
 out<<"Vulkan buffer allocations (bytes): scene "<<t.sceneBytes<<"; glyphs "<<t.fontBytes
    <<"; viewport "<<t.viewportBytes<<"; capture "<<t.captureBytes<<"\n";
 return out.str();
}
}
~~~

<a id="api-spatialui-tensor-layout-hpp"></a>

#### SpatialUI/Tensor/Layout.hpp

Author related and equal-cell row/column/grid constraints in named fields. Helpers set fields only; the Scene/Window graph validator enforces ancestry, same space and slot dimensions.

~~~cpp
#pragma once
#include "Scene.hpp"
namespace spatialui::tensor::layout {
inline Element& relate(Element& child,Id parent,Anchor x,Anchor y,float padX=0,float padY=0){
 set(child,field::parent,float(parent));set(child,field::layoutKind,float(Layout::related));
 set(child,field::anchorX,float(x));set(child,field::anchorY,float(y));set(child,field::padX,padX);set(child,field::padY,padY);
 return child;
}
inline Element& slot(Element& child,Id frame,Layout mode,unsigned index,unsigned columns,
                     unsigned rows,float gapX=0,float gapY=0,float inset=0,float fitX=1,float fitY=1){
 set(child,field::parent,float(frame));set(child,field::layoutKind,float(mode));set(child,field::slot,float(index));
 set(child,field::columns,float(columns));set(child,field::rows,float(rows));set(child,field::gapX,gapX);
 set(child,field::gapY,gapY);set(child,field::inset,inset);set(child,field::fitX,fitX);set(child,field::fitY,fitY);
 return child;
}
}
~~~

<a id="api-spatialui-tensor-motion-hpp"></a>

#### SpatialUI/Tensor/Motion.hpp

Keyframe interpolation, multi-field scenes, stock vector-path authoring and a readiness state machine. The app owns elapsed time and destination readiness; no worker or framebuffer is implicitly created.

~~~cpp
#pragma once
#include "Recipes.hpp"
#include <cmath>
#include <initializer_list>

namespace spatialui::tensor::motion {
enum class Ease {linear,smooth,out};
inline float ease(float x,Ease how=Ease::smooth){
 x=std::clamp(x,0.f,1.f);
 switch(how){
  case Ease::linear:return x;
  case Ease::out:return 1.f-(1.f-x)*(1.f-x)*(1.f-x);
  default:return x*x*(3.f-2.f*x);
 }
}
struct Keyframe {float second,value;Ease incoming=Ease::smooth;};
class Track {
 std::vector<Keyframe> keys_;
public:
 Track(std::initializer_list<Keyframe> keys):keys_(keys){
  if(keys_.size()<2||keys_.front().second!=0)
   throw std::invalid_argument("A track needs at least two keys beginning at zero");
  float previous=-1;
  for(const auto& k:keys_){
   if(!std::isfinite(k.second)||!std::isfinite(k.value)||k.second<=previous)
    throw std::invalid_argument("Track keys must have increasing finite times and finite values");
   previous=k.second;
  }
 }
 [[nodiscard]] float at(float second,bool loop=false,bool reduced=false)const{
  if(!std::isfinite(second))throw std::invalid_argument("Invalid animation time");
  const auto end=keys_.back().second;
  if(reduced)return loop?keys_.front().value:keys_.back().value;
  float t=std::max(0.f,second);
  if(loop)t=std::fmod(t,end);
  if(t>=end)return keys_.back().value;
  auto next=std::upper_bound(keys_.begin(),keys_.end(),t,[](float v,const auto& k){return v<k.second;});
  auto prev=next-1;
  return std::lerp(prev->value,next->value,ease((t-prev->second)/(next->second-prev->second),next->incoming));
 }
};
// Multiple paths/fields share a single authored update per frame.
class Timeline {
 struct Channel {Id id;Field field;Track track;bool loop;};
 std::vector<Channel> channels_;
public:
 Timeline& bind(Id id,Field field,Track track,bool loop=false){
  if(!id||std::any_of(channels_.begin(),channels_.end(),[&](const auto& c){
   return c.id==id&&c.field.row==field.row&&c.field.column==field.column;
  }))throw std::invalid_argument("Invalid or duplicate animation channel");
  channels_.push_back({id,field,std::move(track),loop});return *this;
 }
 void apply(Window& window,float seconds)const{
  std::vector<Edit> edits;
  const bool reduce=window.reducedMotion();
  for(const auto& channel:channels_){
   auto hit=std::find_if(edits.begin(),edits.end(),[&](const auto& e){return e.id==channel.id;});
   if(hit==edits.end()){
    edits.push_back({channel.id,window.authored(channel.id)});
    hit=edits.end()-1;
   }
   set(hit->value,channel.field,channel.track.at(seconds,channel.loop,reduce));
  }
  window.apply(edits);
 }
};
inline Element path(recipe::Bounds bounds,vector::PathId id,Material material=Material::solidColor){
 auto e=recipe::panel(bounds,material);
 set(e,field::shape,float(Shape::vectorPath));set(e,field::vectorPath,float(id));
 return e;
}
enum class Stage {idle,forming,waiting,bursting,done,returning,failed};
struct Frame {Stage stage;float morph,burst;bool destination;};

// Visual state machine: readiness is supplied by the application on the UI
// thread. It has no timers, network calls or callbacks of its own.
class ReadyTransition {
 Stage stage_=Stage::idle;
 float form_,reveal_,p_=0.f;
public:
 explicit ReadyTransition(float form=.45f,float reveal=.55f):form_(form),reveal_(reveal){
  if(!std::isfinite(form)||!std::isfinite(reveal)||form<=0||reveal<=0)
   throw std::invalid_argument("Transition durations must be positive and finite");
 }
 bool start(){
  if(stage_!=Stage::idle&&stage_!=Stage::failed&&stage_!=Stage::done)return false;
  stage_=Stage::forming;p_=0;ready_=false;return true;
 }
 void ready(){if(stage_==Stage::forming||stage_==Stage::waiting)ready_=true;}
 void fail(){if(stage_==Stage::forming||stage_==Stage::waiting){ready_=false;stage_=Stage::returning;}}
 void reset(){stage_=Stage::idle;ready_=false;p_=0;}
 [[nodiscard]] Frame tick(float dt,bool reduced=false){
  if(!std::isfinite(dt)||dt<0)throw std::invalid_argument("Invalid transition step");
  if(stage_==Stage::forming){
   p_=reduced?1.f:std::min(1.f,p_+dt/form_);
   if(p_>=1.f)stage_=Stage::waiting;
  }
  if(stage_==Stage::waiting&&ready_){stage_=Stage::bursting;p_=0;}
  if(stage_==Stage::bursting){
   p_=reduced?1.f:std::min(1.f,p_+dt/reveal_);
   if(p_>=1.f)stage_=Stage::done;
   return {stage_,1.f,ease(p_,Ease::out),true};
  }
  if(stage_==Stage::returning){
   p_=reduced?0.f:std::max(0.f,p_-dt/form_);
   if(p_<=0.f)stage_=Stage::failed;
  }
  if(stage_==Stage::done)return {stage_,1.f,1.f,true};
  return {stage_,ease(p_),0,false};
 }
private:
 bool ready_=false;
};
}
~~~

<a id="api-spatialui-tensor-recipes-hpp"></a>

#### SpatialUI/Tensor/Recipes.hpp

Functions that produce ordinary tensor records or slot pairs. Bounds uses a center and full extents. Helpers return handles, not a second hierarchy. See Bounds discussion in the API contracts before adapting older Glass coordinates.

~~~cpp
#pragma once
#include "Scene.hpp"
#include <algorithm>
namespace spatialui::tensor::recipe {
struct Bounds {float x,y,width,height,z=0;};
inline Element panel(Bounds b,Material m=Material::glass){
 Element e;
 set(e,field::x,b.x);set(e,field::y,b.y);set(e,field::z,b.z);
 set(e,field::width,b.width);set(e,field::height,b.height);
 set(e,field::material,float(m));set(e,field::role,float(Role::panel));
 return e;
}
inline Element label(Bounds b,Text text,float font=18,Align align=Align::center){
 auto e=panel(b,Material::ink);
 set(e,field::caption,float(text));set(e,field::fontSize,font);
 set(e,field::align,float(align));set(e,field::role,float(Role::label));return e;
}
inline Element button(Bounds b,Text title,uint32_t action,Material material=Material::neutral){
 auto e=panel(b,material);
 set(e,field::caption,float(title));set(e,field::action,float(action));
 set(e,field::role,float(Role::button));set(e,field::pressDepth,2.f);return e;
}
// Bounds describes the equatorial extents; depth is an independent semi-axis.
inline Element glassOrb(Bounds b,float depth,uint32_t action=0){
 auto e=button(b,0,action,Material::clearGlass);
 set(e,field::shape,float(Shape::ellipsoid));set(e,field::radius,depth);
 if(!action)set(e,field::role,float(Role::panel));
 return e;
}
inline Element viewport3D(Bounds bounds,viewport::Id id,uint32_t action=0){
 auto e=action?button(bounds,0,action,Material::viewport3D):panel(bounds,Material::viewport3D);
 set(e,field::viewport3D,float(id));set(e,field::blocks,1.f);
 if(action){set(e,field::draggable,1.f);set(e,field::pressDepth,0.f);}
 return e;
}
inline Element textField(Scene& scene,Bounds b,std::string_view value,uint32_t action){
 auto e=button(b,scene.text(value),action);
 set(e,field::role,float(Role::textField));set(e,field::align,float(Align::left));return e;
}
struct SliderIds {Id track,thumb;float x,width;}; // convenience handles only; both elements are tensors
inline SliderIds slider(Scene& scene,Bounds b,uint32_t action,float value=.5f){
 auto track=button(b,0,action);set(track,field::role,float(Role::slider));set(track,field::draggable,1);
 auto thumb=panel({b.x-b.width*.5f+b.width*std::clamp(value,0.f,1.f),b.y,b.height*.86f,b.height*.86f,b.z+1},Material::accent);
 set(thumb,field::radius,b.height*.5f);
 return {scene.add(track),scene.add(thumb),b.x,b.width};
}
inline void sliderValue(Window& window,SliderIds refs,float value){
 auto thumb=window.authored(refs.thumb);
 set(thumb,field::x,refs.x-refs.width*.5f+refs.width*std::clamp(value,0.f,1.f));
 window.write(refs.thumb,thumb);
}
}
~~~

<a id="api-spatialui-tensor-replay-hpp"></a>

#### SpatialUI/Tensor/Replay.hpp

Record and play a bounded local interaction trace for the same scene. Keep a record of the initial authored scene and backend conditions separately; the Tape is not a portable project package.

~~~cpp
#pragma once
#include "Scene.hpp"
#include <filesystem>
#include <variant>
namespace spatialui::tensor {
struct CaptionChange {Text resource;std::string value;};
struct CaptionCreate {Text resource;std::string value;};
struct CaptionRelease {Text resource;};
struct SelectChange {Id element;};
struct ReplayTick {glass::Input input;int width=0,height=0;};
struct ReplayViews {Views views;};
struct RuntimeChange {std::size_t offset;std::vector<uint32_t> words;};
using ReplayEvent=std::variant<ReplayTick,std::vector<Edit>,CaptionChange,SelectChange,ReplayViews,RuntimeChange,SceneChanges,CaptionCreate,CaptionRelease>;
class Tape {
 std::vector<ReplayEvent> data_;
public:
 [[nodiscard]] const std::vector<ReplayEvent>& events()const{return data_;}
 void append(ReplayEvent);
 void save(const std::filesystem::path&)const;
 static Tape load(const std::filesystem::path&);
 // Target must be the same authored scene and app-controlled environment.
 void play(Window&)const;
};
}
~~~

<a id="api-spatialui-tensor-scene-hpp"></a>

#### SpatialUI/Tensor/Scene.hpp

Current Tensor scene, 64 named lanes, authored resources, live Window and input diagnostics. See Part II for field values, identity, timing and activation. Window now supports live transactions with stable authored handles.

~~~cpp
#pragma once
#include "SpatialUI/Glass/Runtime.hpp"
#include "SpatialUI/Tensor/ColorField.hpp"
#include "SpatialUI/Tensor/Vector.hpp"
#include "SpatialUI/Tensor/Image.hpp"
#include "SpatialUI/Tensor/Viewport3D.hpp"
#include <array>
#include <cstdint>
#include <functional>
#include <span>
#include <utility>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace spatialui::tensor {
using Id=uint32_t;            // Scene-local, stable handle. Zero is never an element.
using Text=uint32_t;          // Strongly scoped to this scene; zero means no text.
enum class Row : uint32_t { transform, geometry, material, input, motion, layout, content, semantics, reserved=semantics };
enum class Material : uint32_t { glass, neutral, accent, ink, opaque, outline, highContrast, solidColor, clearGlass, acrylic, paper, metal, wood, liquid, neon, hologram, viewport3D, liquidGlass, woodLight, image=19, woodDark=wood };
enum class Shape : uint32_t { rounded, ellipse, vectorPath, ellipsoid };
enum class Anchor : uint32_t { none, start, center, end };
enum class Align : uint32_t { left, center, right };

// This one row-major float32[8,8] tensor is the complete authoring record.
// Pixels, mesh/texture resources, and resolved state are stored separately.
// Float cells that hold resource/action IDs must be exact small integers.
class Element {
 std::array<float,64> data_{};
public:
 Element();
 static constexpr std::size_t rows=8,cols=8;
 float& at(Row row,std::size_t col);
 [[nodiscard]] float at(Row row,std::size_t col) const;
 [[nodiscard]] const std::array<float,64>& data()const{return data_;}
};
struct Field {Row row;std::size_t column;};
namespace field {
inline constexpr Field x{Row::transform,0},y{Row::transform,1},z{Row::transform,2},yaw{Row::transform,3},pitch{Row::transform,4},roll{Row::transform,5},vectorPath{Row::transform,6},morph{Row::transform,7},viewport3D{Row::transform,6},image{Row::transform,6},imageFit{Row::transform,7};
inline constexpr Field width{Row::geometry,0},height{Row::geometry,1},radius{Row::geometry,2},shape{Row::geometry,3},clipLeft{Row::geometry,4},clipTop{Row::geometry,5},clipRight{Row::geometry,6},clipBottom{Row::geometry,7};
inline constexpr Field material{Row::material,0},opacity{Row::material,1},red{Row::material,2},green{Row::material,3},blue{Row::material,4},tint{Row::material,5},colorField{Row::material,6},fieldMix{Row::material,7};
inline constexpr Field action{Row::input,0},enabled{Row::input,1},blocks{Row::input,2},shortcut{Row::input,3},draggable{Row::input,4},retainFocus{Row::input,5},dragPlane{Row::input,6},lighting{Row::input,7};
inline constexpr Field offsetX{Row::motion,0},offsetY{Row::motion,1},offsetZ{Row::motion,2},scale{Row::motion,3},response{Row::motion,4},pressDepth{Row::motion,5},fitX{Row::motion,6},fitY{Row::motion,7};
inline constexpr Field anchorX{Row::layout,0},anchorY{Row::layout,1},padX{Row::layout,2},padY{Row::layout,3},layerDepth{Row::layout,4},layerResponse{Row::layout,5},parent{Row::layout,6},layoutKind{Row::layout,7};
inline constexpr Field caption{Row::content,0},fontSize{Row::content,1},align{Row::content,2},slot{Row::content,3},columns{Row::content,4},gapX{Row::content,5},gapY{Row::content,6},inset{Row::content,7};
inline constexpr Field group{Row::semantics,0},tags{Row::semantics,1},role{Row::semantics,2},rows{Row::semantics,3},pinned{Row::semantics,4},minZoom{Row::semantics,5},maxZoom{Row::semantics,6},materialDetail{Row::semantics,7};
}
inline float get(const Element& e,Field f){return e.at(f.row,f.column);}
inline Element& set(Element& e,Field f,float v){e.at(f.row,f.column)=v;return e;}
enum class Layout : uint32_t { free, related, row, column, grid };
enum class DragPlane : uint32_t { surface, xy, xz, yz };
inline constexpr int cyclePickKey=122;
enum class Role : uint32_t { none,panel,label,button,slider,textField,list,listItem,tree,treeItem,menu,menuItem,dialog };
struct Query {
 std::optional<uint32_t> group;
 std::optional<Role> role;
 uint32_t tagsAll=0,tagsAny=0;
 std::optional<bool> enabled;
};
struct Edit {Id id;Element value;};
// Validate and publish one final graph; new IDs are returned in add order.
struct SceneChanges {
 std::vector<Edit> edits;
 std::vector<Id> remove;
 std::vector<Element> add;
};
struct Depth {uint32_t group;float offset;};
struct PointerState {
 Id active=0,released=0;
 float dx=0,dy=0,ratio=0;
 bool dragging=false;
 float dz=0;
};
struct Camera {float yaw=0,pitch=0,zoom=1;};
struct Slice {float minimum=-1600,maximum=1600;};
struct Views {Camera primary{};std::optional<Camera> secondary;float divider=.5f;Slice first{},second{};};
struct Shelf {uint32_t group;float lift=100,backgroundOpacity=.52f,response=14.f;};
struct FieldEdit {Id id;Field field;float value;};
enum class RayTracing {off, sceneControlled, always};
// Flags are orthogonal. With no lights and RT off, rendering is unchanged.
enum SurfaceLighting : uint32_t {rayGeometry=1, unlit=2, rayMirror=4, softShadow=8};
using LightId=uint32_t;
struct Light {
 float x=430,y=210,z=220; // World-space tensor layout units. +Z faces the default camera.
 color::RGB color{1,1,1}; // Linear light color.
 float strength=1,range=500;
 bool shadows=true;
};
struct Options {
 uint32_t theme=0;
 bool reducedMotion=false;
 Camera camera{};
 bool showThemeSelector=true;
 RayTracing rayTracing=RayTracing::off;
 bool sceneRayTracing=false;
};
struct Action {Id tensor;uint32_t code;};
struct Sample {float x,y,z,width,height,yaw,pitch,roll;};
enum class PickReason : uint32_t { miss, nearest, pinnedOverlay, equalDepthOrder, blockingSurface, themeSelector };
struct PickDiagnostics {
 Id winner{},frontSurface{};
 uint32_t candidates{},view{}; // view is the pointer's scene pane (0 or 1)
 PickReason reason{};
 float rayDepth{}; // front surface's viewer-relative depth, without HUD priority
};
struct WindowDiagnostics {
 uint64_t frame{};
 std::size_t elements{},captions{},colorFields{},vectorPaths{},viewports{};
 glass::Diagnostics runtime;
};
class Scene {
 friend class Window;
 friend class DocumentView;
 std::vector<Element> tensors_;
 std::vector<Id> ids_;
 Id nextId_=1;
 std::vector<std::string> text_;
 std::vector<Text> textIds_;
 Text nextText_=1;
 std::size_t textSlot(Text)const;
 std::vector<color::Field> colors_;
 std::vector<image::Pixels> images_;
 std::vector<image::Id> imageIds_;
 image::Id nextImage_=1;
 std::vector<vector::Pair> paths_;
 struct Viewport {viewport::Model model;viewport::Settings settings;uint32_t revision=1;};
 std::vector<Viewport> viewports_;
 std::vector<Light> lights_;
 Options options_;
 void validate(const Element&)const;
 static void validateGraph(std::span<const Element>,std::span<const Id>);
public:
 static constexpr std::size_t maxElements=128,maxText=128,maxTextBytes=384;
 static constexpr std::size_t maxLights=4;
 explicit Scene(Options opts={}):options_(opts){}
 Id add(const Element&);
 LightId addLight(Light);
 Text text(std::string_view caption);
 [[nodiscard]] const Element& authored(Id)const;
 [[nodiscard]] std::string_view caption(Text)const;
 void setCaption(Text,std::string_view);
 color::FieldId colorField(const color::Field&);
 image::Id image(image::Pixels);
 vector::PathId vectorPath(const vector::Path&);
 vector::PathId vectorMorph(const vector::Path& from,const vector::Path& to);
 viewport::Id viewport3D(viewport::Model,viewport::Settings={});
 [[nodiscard]] std::vector<Id> query(const Query&)const;
};
class TextEngine;
class Ime;
class Tape;
class DocumentView;
struct StyledRange;
struct Editing {Id tensor;std::size_t caret,anchor;std::string preedit;};
struct Choreography {float stagger=.04f,duration=.32f;};
class Window {
 friend class Tape;
 friend class DocumentView;
 Scene scene_;
 glass::Runtime runtime_;
 struct ViewportUploads;
 std::unique_ptr<ViewportUploads> vpUploads_;
 std::unique_ptr<TextEngine> text_;
 std::unique_ptr<Ime> ime_;
 bool consumed_=true;
 uint64_t frameNumber_=0;
 Id selection_=0;
 std::optional<Action> announcedAction_;
 Tape* tape_=nullptr;
 struct Arrangement {std::string name;std::vector<FieldEdit> fields;};
 std::vector<Arrangement> poses_;
 bool cycleRead_=true;
 struct Draft {Id id;Text resource;std::string before;std::size_t caret,anchor;std::string preedit;};
 std::optional<Draft> draft_;
 DocumentView* document_=nullptr;
 void setDocumentLine(Text,std::string_view,std::span<const StyledRange>,int,int,int,bool);
 void recordedWrite(std::size_t,std::span<const uint32_t>);
 void sendCaption(Text,std::string_view);
 void nativeText();
 void refreshDraft();
 void encode(std::span<const Element>,std::span<const Id>,std::span<uint32_t>)const;
 void sendAll(std::span<const Element>);
 Id idAt(Id slot)const noexcept;
 void uploadLighting();
 void uploadViewports(viewport::Id replace=0,const Scene::Viewport* replacement=nullptr);
 Id checkId(Id)const;
public:
 Window(glass::Config,Scene);
 ~Window();
 [[nodiscard]] const Element& authored(Id)const;
 void write(Id,const Element&);
 void apply(std::span<const Edit>);
 // Outstanding handles on erased tensors never name a later tensor.
 [[nodiscard]] bool contains(Id)const noexcept;
 Id add(const Element&);
 void remove(Id);
 [[nodiscard]] std::vector<Id> transact(const SceneChanges&);
 Text addText(std::string_view);
 // Releases an unreferenced caption; returns false while a tensor uses it.
 bool releaseText(Text);
 [[nodiscard]] std::vector<Id> query(const Query&)const;
 std::size_t mutate(const Query&,const std::function<void(Id,Element&)>&);
 void arrangeDepth(const Query&,std::span<const Depth>,float response=14.f);
 void select(Id id);   // zero clears selection; stable across patches and views
 [[nodiscard]] Id selected()const;
 [[nodiscard]] Id focused();
 bool requestFocus(Id);
 bool requestAction(Id);
 [[nodiscard]] PointerState pointer();
 void setCaption(Text,std::string_view);
 void setColorField(color::FieldId,const color::Field&);
 image::Id addImage(image::Pixels);
 void setImage(image::Id,image::Pixels);
 // Releases a source only if unused and not recording a Tape.
 bool releaseImage(image::Id);
 LightId addLight(Light);
 void setLight(LightId,Light);
 [[nodiscard]] const Light& light(LightId)const;
 void setRayTracing(RayTracing);
 void setSceneRayTracing(bool);
 [[nodiscard]] bool rayTracingActive()const noexcept;
 [[nodiscard]] bool hardwareRayTracingAvailable()const {return runtime_.uiHardwareRayTracingAvailable();}
 [[nodiscard]] bool hardwareRayTracingActive()const {return runtime_.uiHardwareRayTracingActive();}
 void setHardwareRayTracing(bool on){runtime_.setUiHardwareRayTracing(on);}
 void setViewport(viewport::Id,const viewport::Settings&);
 void replaceViewportModel(viewport::Id,viewport::Model,const viewport::Settings&);
 void setViewportPose(viewport::Id,std::vector<viewport::Triangle>);
 [[nodiscard]] const viewport::Settings& viewportSettings(viewport::Id)const;
 [[nodiscard]] const viewport::Model& viewportModel(viewport::Id)const;
 [[nodiscard]] viewport::Extent viewportExtent(viewport::Id);
 [[nodiscard]] std::optional<viewport::Hit> viewportHit();
 [[nodiscard]] std::string_view caption(Text)const;
 void beginEdit(Id);
 void insertText(std::string_view);
 void backspace();
 void deleteForward();
 void caretMove(int direction,bool extend=false);
 void selectText(std::size_t anchor,std::size_t caret);
 void setPreedit(std::string_view);
 void commitPreedit(std::string_view);
 [[nodiscard]] Editing editState() const;
 void copySelection(bool cut=false);
 void pasteClipboard();
 void finishEdit(bool commit=true);
 [[nodiscard]] Id editing()const;

 void setCamera(Camera);
 void setViews(const Views&);
 void setFocusShelf(std::optional<Shelf>);
 [[nodiscard]] Id takeCycle();
 void defineArrangement(std::string_view,std::span<const FieldEdit>);
 void playArrangement(std::string_view,float response=14.f);
 void playChoreography(std::string_view,Choreography={});
 void setFlat(bool);
 void setReducedMotion(bool);
 [[nodiscard]] bool reducedMotion();
 [[nodiscard]] uint64_t frameNumber()const noexcept{return frameNumber_;}
 void setModalGroup(std::optional<uint32_t>);
 [[nodiscard]] glass::Input lastInput()const;
 void fixedDelta(float);
 void recordTo(Tape* tape);
 bool frame(std::optional<glass::Input> input={},const std::filesystem::path& capture={});
 [[nodiscard]] bool closed()const;
 void resize(int,int);
 [[nodiscard]] std::optional<Action> takeAction();
 [[nodiscard]] Id hovered();
 [[nodiscard]] PickDiagnostics pickDiagnostics();
 [[nodiscard]] WindowDiagnostics diagnostics()const;
 [[nodiscard]] bool viewportRayTracingActive()const {return runtime_.viewportRayTracingActive();}
 [[nodiscard]] Sample solved(Id);
 [[nodiscard]] int validationErrors()const;
};
}
~~~

<a id="api-spatialui-tensor-scroll-hpp"></a>

#### SpatialUI/Tensor/Scroll.hpp

Axis, clipping, region and local push/pull spacing. Measure each axis in a consistent unit; pass an unscrolled element to place. Independent logical data order makes this usable with a virtualized row pool.

~~~cpp
#pragma once
#include "Scene.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace spatialui::tensor::scroll {
// Continuous logical units: pixels for an ordinary container, or rows/lines for
// a virtualized model. No input-device-specific assumptions in the model.
class Axis {
 double position_=0,target_=0,maximum_=0;
public:
 [[nodiscard]] double position()const noexcept{return position_;}
 [[nodiscard]] double target()const noexcept{return target_;}
 [[nodiscard]] double maximum()const noexcept{return maximum_;}
 [[nodiscard]] bool moving()const noexcept{return position_!=target_;}
 void limit(double maximum){
  if(!std::isfinite(maximum)||maximum<0||maximum>1e12)throw std::invalid_argument("Invalid scroll extent");
  maximum_=maximum;position_=std::clamp(position_,0.,maximum_);target_=std::clamp(target_,0.,maximum_);
 }
 void seek(double at,bool immediate=false){
  if(!std::isfinite(at))throw std::invalid_argument("Non-finite scroll position");
  target_=std::clamp(at,0.,maximum_);if(immediate)position_=target_;
 }
 void by(double offset,bool immediate=false){seek(target_+offset,immediate);}
 bool advance(double seconds,bool reducedMotion=false){
  if(!moving())return false;
  const double before=position_;
  if(reducedMotion)position_=target_;
  else if(std::isfinite(seconds)&&seconds>0){
   position_=std::lerp(position_,target_,-std::expm1(-16.*std::min(.15,seconds)));
   if(std::abs(target_-position_)<.005)position_=target_;
  }
  return before!=position_;
 }
 [[nodiscard]] std::size_t first()const noexcept{return std::size_t(std::floor(position_));}
 [[nodiscard]] float fraction()const noexcept{return float(position_-std::floor(position_));}
};
// Local neighbor deformation. Item indices are stable logical ordinals, not
// the indices of recycled GPU tensor slots. Distances are signed along the
// design axis (positive Y is down). Same layout works for X or Y.
class PushPull {
 double anchor_=0,amount_=0,travel_=0;
 bool anchored_=false;
public:
 void reset() noexcept{amount_=0;anchored_=false;}
 explicit PushPull(double availableGap=0,double strength=.85){tune(availableGap,strength);}
 void tune(double availableGap,double strength=.85){
  if(!std::isfinite(availableGap)||availableGap<0||!std::isfinite(strength)||strength<0||strength>1)
   throw std::invalid_argument("Invalid elastic spacing configuration");
  travel_=availableGap*strength;
  amount_=std::clamp(amount_,-travel_,travel_);
  if(!travel_)reset();
 }
 void engage(double logicalItem){
  if(!std::isfinite(logicalItem))return;
  // Keep a single anchor for a burst; replacing it during a gesture causes
  // already moving neighbors to jump when the pointer crosses a row.
  if(!anchored_||std::abs(amount_)<.01){anchor_=logicalItem;anchored_=true;}
 }
 bool advance(double traveledItems,double seconds,bool reducedMotion=false){
  const auto before=amount_;
  if(reducedMotion||!travel_){reset();return before!=0;}
  if(!anchored_||!std::isfinite(seconds)||seconds<=0||!std::isfinite(traveledItems))return false;
  const auto dt=std::min(seconds,.15);
  // Actual scroll advances toward increasing row index; contents move up.
  const auto target=-travel_*std::clamp(traveledItems/(dt*6.),-1.,1.);
  const auto rate=std::abs(target)>std::abs(amount_)||target*amount_<0?30.:14.;
  amount_=std::lerp(amount_,target,-std::expm1(-rate*dt));
  if(std::abs(amount_)<.02&&std::abs(target)<.02)reset();
  return before!=amount_;
 }
 [[nodiscard]] double anchor()const noexcept{return anchor_;}
 [[nodiscard]] float offset(double logicalItem)const noexcept{
  if(!anchored_||!std::isfinite(logicalItem))return 0;
  return float(amount_*std::exp(-std::abs(logicalItem-anchor_)*1.05));
 }
};

struct Viewport {
 float left,top,right,bottom;
 [[nodiscard]] bool contains(float x,float y)const noexcept{return x>=left&&x<right&&y>=top&&y<bottom;}
 void validate()const{
  if(!(left>=-5000&&right<=5000&&top>=-5000&&bottom<=5000&&left<right&&top<bottom))
   throw std::invalid_argument("Invalid tensor viewport");
 }
 Element& clip(Element& e)const{
  validate();
  set(e,field::clipLeft,left);set(e,field::clipRight,right);
  set(e,field::clipTop,top);return set(e,field::clipBottom,bottom);
 }
};
inline void clearClip(Element& e){for(auto f:{field::clipLeft,field::clipRight,field::clipTop,field::clipBottom})set(e,f,0);}

// For custom scrollable content: supply the unscrolled authored tensor each time.
// Built-in virtual controls use the same Axis and clip lanes without allocating
// a tensor for every record. The host chooses which nested region receives input.
struct Region {
 Viewport bounds;
 Axis x,y;
 void extent(double width,double height){
  bounds.validate();
  if(!std::isfinite(width)||!std::isfinite(height)||width<0||height<0)
   throw std::invalid_argument("Invalid scroll content size");
  x.limit(std::max(0.,width-(bounds.right-bounds.left)));
  y.limit(std::max(0.,height-(bounds.bottom-bounds.top)));
 }
 bool wheel(glass::Input input,double pixelsPerNotch=48.){
  if(!bounds.contains(input.x,input.y)||(!input.scrollY&&!input.scrollX))return false;
  const auto oldX=x.target(),oldY=y.target();
  x.by(-pixelsPerNotch*input.scrollX);y.by(-pixelsPerNotch*input.scrollY);
  return x.target()!=oldX||y.target()!=oldY;
 }
 bool advance(double dt,bool reducedMotion=false){
  const bool horizontal=x.advance(dt,reducedMotion),vertical=y.advance(dt,reducedMotion);return horizontal||vertical;
 }
 // Optional neighbor offsets do not change the scroll position or bounds.
 [[nodiscard]] Element place(Element unscrolled,float horizontalSpacing=0,float verticalSpacing=0)const{
  bounds.clip(unscrolled);
  set(unscrolled,field::offsetX,get(unscrolled,field::offsetX)-float(x.position())+horizontalSpacing);
  set(unscrolled,field::offsetY,get(unscrolled,field::offsetY)-float(y.position())+verticalSpacing);
  return unscrolled;
 }
};
}
~~~

<a id="api-spatialui-tensor-sidebar-hpp"></a>

#### SpatialUI/Tensor/Sidebar.hpp

Installed advanced Tensor SDK. See Part II/III for behavior and resource contracts.

~~~cpp
#pragma once
#include "Recipes.hpp"
#include <cmath>
#include <span>
#include <stdexcept>

namespace spatialui::tensor {

// Coordinates are in the pinned 860 x 720 design space. Positive z is forward.
struct SidebarOptions {
 float x=12, y=130, width=240, height=440, railWidth=46, z=200;
 float revealSeconds=.22f, hideDelay=.16f;
 Material background=Material::liquidGlass;
 uint32_t toggleAction=8000;
 uint32_t shortcut=0; // optional logical numeric-key code (110..118)
};
struct SidebarItem {
 std::string_view label; // copied into a caption resource during construction
 uint32_t action;
};

// Author once, then call update after each completed frame. Dispatch a trigger
// action through handle before dispatching your own item actions. Pointer hover
// is transient; activating the rail pins/unpins it for touch and keyboard.
class Sidebar {
 SidebarOptions opts_;
 Id rail_{};
 std::vector<Id> elements_;
 std::vector<Id> items_;
 float progress_=0, outside_=0;
 bool locked_=false, wanted_=false, suppressHover_=false, dragging_=false;
 bool over(float x,float y,float left,float right) const {
  return x>=left&&x<=right&&y>=opts_.y&&y<=opts_.y+opts_.height;
 }
 static float ease(float t) { return t*t*(3-2*t); }
public:
 Sidebar(Scene& scene, SidebarOptions opts,std::span<const SidebarItem> items):opts_(opts) {
  if(!(opts.x>=0&&opts.y>=0&&opts.height>=44&&opts.railWidth>=28&&opts.width>opts.railWidth+24&&
       opts.x+opts.width<=860&&opts.y+opts.height<=720&&std::isfinite(opts.z)&&std::abs(opts.z)<=2990&&
       std::isfinite(opts.revealSeconds)&&opts.revealSeconds>0&&std::isfinite(opts.hideDelay)&&opts.hideDelay>=0)||
       items.size()>Scene::maxElements-2||
       float(items.size())*49.f+12.f>opts.height||!opts.toggleAction)
   throw std::invalid_argument("Invalid Sidebar options or item layout");
  Scene draft=scene;
  auto pin=[](Element& e){set(e,field::pinned,1);set(e,field::response,0);};
  auto rail=recipe::button({opts.x+opts.railWidth/2,opts.y+opts.height/2,
        opts.railWidth,opts.height,opts.z+3},draft.text("»"),opts.toggleAction,Material::accent);
  pin(rail);set(rail,field::shortcut,float(opts.shortcut));
  rail_=draft.add(rail);
  const float left=opts.x+opts.railWidth, width=opts.width-opts.railWidth;
  auto addHidden=[&](Element e){
   pin(e);
   set(e,field::clipLeft,left);set(e,field::clipRight,left+width);
   set(e,field::clipTop,opts.y);set(e,field::clipBottom,opts.y+opts.height);
   set(e,field::offsetX,-width);set(e,field::opacity,0);set(e,field::enabled,0);
   auto id=draft.add(e);elements_.push_back(id);return id;
  };
  auto back=recipe::panel({left+width/2,opts.y+opts.height/2,width,opts.height,opts.z},opts.background);
  set(back,field::blocks,1);addHidden(back);
  for(const auto& item:items) {
   if(!item.action||item.action==opts.toggleAction)throw std::invalid_argument("Sidebar item action conflicts with rail");
   auto e=recipe::button({left+width/2,opts.y+31.f+49.f*float(items_.size()),width-18.f,42,opts.z+1},
       draft.text(item.label),item.action,Material::neutral);
   items_.push_back(addHidden(e));
  }
  scene=std::move(draft);
 }
 [[nodiscard]] Id trigger() const noexcept {return rail_;}
 [[nodiscard]] std::span<const Id> items() const noexcept {return items_;}
 [[nodiscard]] float progress() const noexcept {return progress_;}
 [[nodiscard]] bool pinned() const noexcept {return locked_;}
 bool handle(Action action) {
  if(action.tensor!=rail_||action.code!=opts_.toggleAction)return false;
  locked_=!locked_;
  suppressHover_=!locked_;
  outside_=0;
  return true;
 }
 void update(Window& window,float dt) {
  if(!std::isfinite(dt)||dt<0)throw std::invalid_argument("Invalid Sidebar frame delta");
  auto input=window.lastInput();
  float left=opts_.x+opts_.railWidth,width=opts_.width-opts_.railWidth;
  bool onRail=over(input.x,input.y,opts_.x,left)&&window.hovered()==rail_;
  bool onBar=progress_>0&&over(input.x,input.y,left,left+width*ease(progress_));
  if(input.mouse==glass::Pointer::press&&(onRail||onBar))dragging_=true;
  if(input.mouse==glass::Pointer::release)dragging_=false;
  if(!onRail&&!onBar)suppressHover_=false;
  if(input.key==103&&(wanted_||locked_)){
   locked_=false;suppressHover_=true;outside_=opts_.hideDelay;
   if(auto focus=window.focused();std::ranges::find(items_,focus)!=items_.end())
    window.requestFocus(rail_);
  }
  const bool present=locked_||(!suppressHover_&&(onRail||onBar||dragging_));
  outside_=present?0.f:outside_+dt;
  const bool desired=present||(wanted_&&outside_<opts_.hideDelay);
  float next=window.reducedMotion()?(desired?1.f:0.f)
     :std::clamp(progress_+(desired?dt:-dt)/opts_.revealSeconds,0.f,1.f);
  if(next==progress_&&desired==wanted_)return;
  if(!desired)
   if(auto focus=window.focused();std::ranges::find(items_,focus)!=items_.end())
    window.requestFocus(rail_);
  std::vector<Edit> edits;
  for(auto id:elements_){
   auto e=window.authored(id);
   const float visible=ease(next);
   set(e,field::offsetX,-width*(1.f-visible));
   set(e,field::opacity,visible);
   set(e,field::enabled,desired&&visible>=.32f?1.f:0.f);
   edits.push_back({id,e});
  }
  window.apply(edits);
  progress_=next;wanted_=desired;
 }
};
}
~~~

<a id="api-spatialui-tensor-vector-hpp"></a>

#### SpatialUI/Tensor/Vector.hpp

Bounded normalized path geometry and a small polyline/cubic builder. A fill must be one closed connected contour. Register compatible morph endpoints via Scene, and animate the normal morph lane.

~~~cpp
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace spatialui::tensor::vector {
struct Point {float x=0,y=0;};
struct Segment {Point start,end;};
using PathId=uint32_t;
inline constexpr std::size_t maxSegments=40,maxPaths=12;
struct Path {
 std::vector<Segment> segments;
 bool filled=false;
 float stroke=0.025f; // half width as a fraction of the smaller half-extent
};
inline void validate(const Path& p){
 if(p.segments.empty()||p.segments.size()>maxSegments||!std::isfinite(p.stroke)||
    p.stroke<0||p.stroke>.35f||(!p.filled&&p.stroke==0))
  throw std::invalid_argument("Invalid vector path size or stroke");
 for(const auto& s:p.segments)for(Point q:{s.start,s.end})
  if(!std::isfinite(q.x)||!std::isfinite(q.y)||std::abs(q.x)>1||std::abs(q.y)>1)
   throw std::invalid_argument("Vector coordinates must be normalized to [-1,1]");
 if(p.filled){
  for(std::size_t i=0;i<p.segments.size();++i){
   auto a=p.segments[i].end,b=p.segments[(i+1)%p.segments.size()].start;
   if(a.x!=b.x||a.y!=b.y)throw std::invalid_argument("Fill needs one closed contour");
  }
 }
}
class Draw {
 Path path_;
 Point here_{},start_{};
 bool started_=false;
public:
 Draw& move(float x,float y){here_=start_={x,y};started_=true;return *this;}
 Draw& line(float x,float y){
  if(!started_)throw std::logic_error("Move before drawing");
  if(path_.segments.size()>=maxSegments)throw std::length_error("Vector path segment budget exceeded");
  Point next{x,y};path_.segments.push_back({here_,next});here_=next;return *this;
 }
 Draw& curve(Point a,Point b,Point end,unsigned segments=8){
  if(!started_||segments<1||segments>maxSegments-path_.segments.size())
   throw std::invalid_argument("Invalid curve or segment count");
  const Point from=here_;
  for(unsigned n=1;n<=segments;++n){
   const float t=float(n)/float(segments),u=1.f-t;
   line(u*u*u*from.x+3*u*u*t*a.x+3*u*t*t*b.x+t*t*t*end.x,
        u*u*u*from.y+3*u*u*t*a.y+3*u*t*t*b.y+t*t*t*end.y);
  }
  return *this;
 }
 Draw& close(){return line(start_.x,start_.y);}
 [[nodiscard]] Path stroke(float radius=.025f)const{
  auto p=path_;p.stroke=radius;validate(p);return p;
 }
 [[nodiscard]] Path fill(float rim=0)const{
  auto p=path_;p.filled=true;p.stroke=rim;validate(p);return p;
 }
};
struct Pair {Path from,to;};
}
~~~

<a id="api-spatialui-tensor-viewport3d-hpp"></a>

#### SpatialUI/Tensor/Viewport3D.hpp

Resource records for a separate mesh perspective pass. One resource per panel, independent backing extent and camera; select from an actual pointer/action. Asset distinguishes parsed materials and clips from render settings and pose updates.

~~~cpp
#pragma once
#include "SpatialUI/Glass/Runtime.hpp"
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>
#include <utility>

namespace spatialui::tensor::viewport {
using Id=std::uint32_t;
using Vec3=std::array<float,3>;
inline constexpr unsigned maxViewports=4, maxPixels=1024, maxTriangles=100000, maxTexturePixels=1048576;
enum class Wrap : unsigned { repeat, clamp, mirror };
enum class Alpha : unsigned { opaque, mask, blend };
struct Texture {
 unsigned width{},height{};std::vector<std::uint32_t> rgba;
 Wrap wrapU=Wrap::repeat,wrapV=Wrap::repeat;
 bool nearest=false;
 unsigned minFilter=9987; // glTF sampler enum (linear mip filtering by default)
};
enum Map : unsigned { baseColor,metalRough,normal,occlusion,emissive,coat,coatRough,coatNormal,
 specular,specularColor,sheenColor,sheenRough,transmission,thickness,iridescenceMap,iridescenceThickness,anisotropyMap,diffuseTransmissionMap,diffuseTransmissionColorMap,specGlossMap, mapCount };
struct MapView {
 unsigned texture{},uvSet{};
 std::array<float,2> offset{},scale{1,1};
 float rotation=0,strength=1;
};
struct Part {
 std::string name;
 Vec3 color{.65f,.72f,.82f};
 float metallic=.0f,roughness=.65f;
 unsigned texture{}; // compatibility alias for the base map
 float alpha=1,alphaCutoff=.5f;
 Alpha alphaMode=Alpha::opaque;
 bool doubleSided=true,unlit=false;
 Vec3 emission{},specularColorFactor{1,1,1},sheen{},attenuation{1,1,1};
 float emissiveStrength=1,ior=1.5f,specularFactor=1;
 float clearcoat=0,clearcoatRoughness=0,sheenRoughness=0,transmission=0,thickness=0,attenuationDistance=0;
 float iridescence=0,iridescenceIor=1.3f,filmMin=100,filmMax=400;
 float anisotropy=0,anisotropyRotation=0,diffuseTransmission=0,dispersion=0;
 Vec3 diffuseTransmissionColor{1,1,1},legacySpecular{.04f,.04f,.04f};
 bool specGloss=false;
 std::array<MapView,mapCount> maps{};
};
struct Vertex {
 Vec3 position{},normal{};
 std::array<float,2> uv{},uv1{};
 std::array<float,4> color{1,1,1,1},tangent{};
};
struct Triangle { std::array<Vertex,3> corners; unsigned part{}; }; // 1-based
struct Model {
 std::vector<Part> parts;
 std::vector<Triangle> triangles;
 std::vector<Texture> textures;
};
struct Orbit {
 Vec3 target{0,.65f,0};
 float yaw=.6f,pitch=.3f,distance=4.8f,fov=39;
};
// Optional interaction helper. Pointer coordinates are the window's logical
// coordinates; the host chooses which viewport has input and owns the settings.
class OrbitGesture {
 bool pressed_=false,dragging_=false;
 float startX_=0,startY_=0,lastX_=0,lastY_=0;
public:
 bool update(Orbit&,const glass::Input&,bool over);
};
struct Light {
 Vec3 position{-3,5,3},color{1,.91f,.76f};
 float power=42;
 bool shadows=true;
 float radius=0; // world-space light radius for deterministic soft shadows
};
struct Settings {
 Orbit camera;
 std::vector<Light> lights{Light{}};
 Vec3 sky{.19f,.33f,.49f},ground{.24f,.29f,.33f};
 float floorHeight=0,ambient=.32f,exposure=1;
 unsigned resolution=768; // maximum edge in framebuffer pixels
 unsigned selectedPart=0;
 bool floor=true,grid=true;
};
struct Hit {std::uint32_t tensor; Id viewport; unsigned part; Vec3 position; float distance;};
struct Extent {unsigned width,height;};

struct Clip { std::string name; double seconds{}; };
struct Rig { std::string name; std::vector<std::string> joints; };
struct Variant {
 std::string name;
 std::vector<std::pair<unsigned,Part>> replacements; // 1-based part ID
};
class Asset {
 struct Source;
 std::shared_ptr<const Source> source_;
 friend Asset openAsset(const std::filesystem::path&);
public:
 Model model;
 std::vector<Clip> clips;
 std::vector<Rig> rigs;
 std::vector<Variant> variants;
 [[nodiscard]] Model variant(unsigned index) const;
 // clip is zero-based. Samples the source exactly at seconds, or wraps on loop.
 [[nodiscard]] std::vector<Triangle> pose(unsigned clip,double seconds,bool loop=true) const;
};
[[nodiscard]] Asset openAsset(const std::filesystem::path&);

[[nodiscard]] Model loadGlb(const std::filesystem::path&);
[[nodiscard]] Orbit fit(const Model&);
}
~~~

<a id="api-spatialui-tensor-wood-hpp"></a>

#### SpatialUI/Tensor/Wood.hpp

Four material choices across flat light/dark and textured three-dimensional light/dark. Plaque dimensions are local X length, Y thickness and Z width, with bottom at Y=0. Textures are generated in memory.

~~~cpp
#pragma once
#include "SpatialUI/Tensor/Scene.hpp"

namespace spatialui::tensor::wood {
enum class Tone { light, dark };

[[nodiscard]] constexpr Material flat(Tone tone) noexcept {
 return tone==Tone::light?Material::woodLight:Material::woodDark;
}

// Closed, bevelled 3D plaque with face grain, long grain, and end grain.
// Local X is length, Y thickness, Z width; bottom is at Y=0.
// Textures are generated in memory; no assets or custom shaders required.
struct Plaque {
 float length=3.2f,width=1.78f,thickness=.39f,bevel=.095f;
};
[[nodiscard]] viewport::Model textured(Tone,Plaque={});
}
~~~

### Source-only declaration listings

<a id="api-spatialui-animation-illustratedfilm-hpp"></a>

#### SpatialUI/Animation/IllustratedFilm.hpp

Source-only SVG/Cairo illustration and film authoring. Use the optional target and dependency preset. For an entirely Tensor-based path, use Tensor/Film.hpp instead. Keep separate runtime asset and rendering expectations.

~~~cpp
#pragma once

#include <filesystem>
#include <functional>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

namespace spatialui::animation {
struct Point { double x{}, y{}; };
struct Pose { double x{}, y{}, turn{}, sx{1}, sy{1}, alpha{1}; };
enum class Ease { hold, linear, smooth };
struct Key { double time, value; Ease incoming{Ease::smooth}; };
double sample(double time, std::initializer_list<Key> keys);
double cycle(double time, double hz);
std::string number(double);
class Canvas {
    std::string body_;
public:
    void layer(const Pose&, const std::function<void(Canvas&)>&);
    void art(std::string_view id, double x=0, double y=0);
    void path(std::string_view d, std::string_view fill, std::string_view stroke="none", double width=1);
    void oval(Point, double rx, double ry, std::string_view fill, std::string_view stroke="none", double width=1);
    void cable(Point start, Point control1, Point control2, Point end, std::string_view ink, double width);
    void caption(Point, std::string_view, double size, std::string_view ink);
    void bubble(Point topCenter, std::string_view first, std::string_view second={}, double width=236);
    const std::string& body() const { return body_; }
};
Point transform(const Pose&, Point);

class IllustratedFilm {
public:
    using Direction = std::function<void(Canvas&,double)>;
    IllustratedFilm(int width, int height, double seconds, const std::filesystem::path& symbols, Direction);
    std::string svg(double second) const;
    int play(int argc, char** argv, const char* title) const;
private:
    int w_, h_;
    double duration_;
    std::string symbols_;
    Direction direct_;
    void render(double, int, int, unsigned char* bgra) const;
};
}
~~~

<a id="api-spatialui-application-application-hpp"></a>

#### SpatialUI/Application/Application.hpp

Source original-engine facade. Owns its native window, renderer and loop; exposes the original scene and Materials manager. Use one entry point per app, not a second Window for adding raw Tensor elements to App.

~~~cpp
#pragma once
#include "SpatialUI/Application/Engine.hpp"
#include "SpatialUI/Application/Window.hpp"
#include "SpatialUI/Materials/Material.hpp"
#include "SpatialUI/Renderer/Renderer.hpp"

#include <string>
#include <string_view>

namespace spatialui {

class Application final {
public:
  Application(application::Window &window);
  ~Application();

  Application(const Application &) = delete;
  Application &operator=(const Application &) = delete;
  Application(Application &&) = delete;
  Application &operator=(Application &&) = delete;

  void run();
  void enableOrbit(bool enabled);
  void setTriangleMode(bool enabled);

  [[nodiscard]] std::uint32_t loadFont(std::string_view path);
  void addTextOverlay(renderer::TextOverlay overlay);
  void clearTextOverlays();

  [[nodiscard]] application::Window &window() noexcept;
  [[nodiscard]] scene::Scene &scene() noexcept;
  [[nodiscard]] materials::MaterialManager &materials() noexcept;

private:
  application::Window &window_;
  materials::MaterialManager materialManager_;
  renderer::Renderer renderer_;
  application::Engine engine_;
};

} // namespace spatialui
~~~

<a id="api-spatialui-application-engine-hpp"></a>

#### SpatialUI/Application/Engine.hpp

Original engine tick and input snapshot. Use the engine's own scene and clock; its update control is independent of Tensor::Window::frame and of the injected Input test path.

~~~cpp
#pragma once
#include "SpatialUI/Core/FrameTimer.hpp"
#include "SpatialUI/Input/InputState.hpp"
#include "SpatialUI/Scene/Scene.hpp"

namespace spatialui::application { class Window; }
namespace spatialui::renderer { class Renderer; }

namespace spatialui::application {

class Engine final {
public:
  Engine(Window &window, renderer::Renderer &renderer,
         scene::Scene &scene) noexcept;
  void run();
  [[nodiscard]] const input::InputState &input_state() const noexcept;
  [[nodiscard]] const scene::Scene &scene() const noexcept;

private:
  Window &window_;
  renderer::Renderer &renderer_;
  scene::Scene &scene_;
  core::FrameTimer timer_;
  input::InputState input_;
};

} // namespace spatialui::application
~~~

<a id="api-spatialui-application-window-hpp"></a>

#### SpatialUI/Application/Window.hpp

Original native GLFW window ownership, poll/close and native handle access. Integration code must not destroy the borrowed native handle or assume it is a Tensor or OS-global ID.

~~~cpp
#pragma once

#include "SpatialUI/Scene/Scene.hpp"
#include <cstdint>
#include <string_view>

struct GLFWwindow;
namespace spatialui::input { class InputState; }

namespace spatialui::application {

class Window final {
public:
  Window(std::string_view title, std::uint32_t width, std::uint32_t height);
  ~Window();

  Window(const Window &) = delete;
  Window &operator=(const Window &) = delete;
  Window(Window &&) = delete;
  Window &operator=(Window &&) = delete;

  [[nodiscard]] bool should_close() const noexcept;
  void poll_events() const noexcept;
  void wait_events() const noexcept;
  void capture_input(input::InputState &input) const noexcept;
  [[nodiscard]] GLFWwindow *native_handle() const noexcept;
  void framebuffer_size(std::uint32_t &width,
                        std::uint32_t &height) const noexcept;

  void add(const scene::Panel &panel);
  [[nodiscard]] scene::Scene &scene() noexcept;
  [[nodiscard]] const scene::Scene &scene() const noexcept;

private:
  static void scroll_callback(GLFWwindow *window, double xOffset,
                              double yOffset);
  GLFWwindow *window_{};
  scene::Scene scene_;
  mutable double scrollX_{};
  mutable double scrollY_{};
};

} // namespace spatialui::application
~~~

<a id="api-spatialui-input-inputstate-hpp"></a>

#### SpatialUI/Input/InputState.hpp

Original input snapshot with key/button state, pointer and scrolling. Do not use these indices as Tensor action codes. See the Original API definitions for when native state updates.

~~~cpp
#pragma once
#include <array>
#include <bitset>

namespace spatialui::input {

// Snapshot of hardware state consumed only at the next engine tick.
class InputState final {
public:
  static constexpr std::size_t keyCount = 512;
  static constexpr std::size_t mouseButtonCount = 8;
  void begin_tick() noexcept;
  [[nodiscard]] double pointer_x() const noexcept;
  [[nodiscard]] double pointer_y() const noexcept;
  [[nodiscard]] double scroll_x() const noexcept;
  [[nodiscard]] double scroll_y() const noexcept;
  [[nodiscard]] bool key_down(std::size_t key) const noexcept;
  [[nodiscard]] bool mouse_button_down(std::size_t button) const noexcept;
  // Platform adapters populate state but never dispatch UI behavior.
  void set_pointer(double x, double y) noexcept;
  void add_scroll(double x, double y) noexcept;
  void set_key(std::size_t key, bool down) noexcept;
  void set_mouse_button(std::size_t button, bool down) noexcept;
private:
  double pointerX_{}; double pointerY_{}; double scrollX_{}; double scrollY_{};
  std::bitset<keyCount> keys_;
  std::array<bool, mouseButtonCount> mouseButtons_{};
};

} // namespace spatialui::input
~~~

<a id="api-spatialui-materials-material-hpp"></a>

#### SpatialUI/Materials/Material.hpp

Original Material interface and FlatMaterial/manager with shader paths and depth-test behavior. Resource handles are local to that path; overlapping names do not make its enum compatible with Tensor.

~~~cpp
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace spatialui::materials {

enum class MaterialType : std::uint8_t { Flat };

struct MaterialHandle final {
  std::uint32_t index;
};

class Material {
public:
  virtual ~Material() = default;
  [[nodiscard]] virtual MaterialType type() const = 0;
  [[nodiscard]] virtual const char *vertexShaderPath() const = 0;
  [[nodiscard]] virtual const char *fragmentShaderPath() const = 0;
  [[nodiscard]] virtual bool usesDepthTest() const { return true; }
};

class FlatMaterial final : public Material {
public:
  [[nodiscard]] MaterialType type() const override {
    return MaterialType::Flat;
  }
  [[nodiscard]] const char *vertexShaderPath() const override {
    return "shaders/rectrot.vert.spv";
  }
  [[nodiscard]] const char *fragmentShaderPath() const override {
    return "shaders/rectrot.frag.spv";
  }
  [[nodiscard]] bool usesDepthTest() const override { return true; }
};

class MaterialManager final {
public:
  MaterialHandle createFlat();
  [[nodiscard]] Material &get(MaterialHandle handle);
  [[nodiscard]] const Material &get(MaterialHandle handle) const;
  [[nodiscard]] std::size_t count() const noexcept;

private:
  std::vector<std::unique_ptr<Material>> materials_;
};

} // namespace spatialui::materials
~~~

<a id="api-spatialui-math-mathtypes-hpp"></a>

#### SpatialUI/Math/MathTypes.hpp

GLM type aliases and original transform matrix assembly. The original geometry's coordinate transform is distinct from the Tensor field/constraint representation.

~~~cpp
#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace spatialui::math {

using Vec2 = glm::vec2;
using Vec3 = glm::vec3;
using Vec4 = glm::vec4;
using Mat4 = glm::mat4;

struct Transform final {
  Vec3 position{0.0f};
  Vec3 rotation{0.0f};
  Vec3 scale{1.0f};

  [[nodiscard]] Mat4 matrix() const {
    Mat4 m{1.0f};
    m = glm::translate(m, position);
    m = glm::rotate(m, rotation.y, Vec3{0.0f, 1.0f, 0.0f});
    m = glm::rotate(m, rotation.x, Vec3{1.0f, 0.0f, 0.0f});
    m = glm::rotate(m, rotation.z, Vec3{0.0f, 0.0f, 1.0f});
    m = glm::scale(m, scale);
    return m;
  }
};

} // namespace spatialui::math
~~~

<a id="api-spatialui-renderer-camera-hpp"></a>

#### SpatialUI/Renderer/Camera.hpp

Original camera matrices, position, target and projection controls. Units and view/projection transforms do not transfer directly to Tensor::Camera or viewport::Orbit.

~~~cpp
#pragma once

#include <glm/glm.hpp>

namespace spatialui::renderer {

// Stores view and projection matrices for a perspective camera.
class Camera final {
public:
  void setPerspective(float fovDegrees, float aspect, float nearPlane,
                      float farPlane);
  void lookAt(const glm::vec3 &position, const glm::vec3 &target,
              const glm::vec3 &up);

  void setPosition(const glm::vec3 &position);
  void setTarget(const glm::vec3 &target);
  void setUp(const glm::vec3 &up);

  [[nodiscard]] const glm::mat4 &viewMatrix() const noexcept;
  [[nodiscard]] const glm::mat4 &projectionMatrix() const noexcept;
  [[nodiscard]] const glm::vec3 &position() const noexcept;
  [[nodiscard]] const glm::vec3 &target() const noexcept;

private:
  void updateView();

  glm::mat4 view_{1.0f};
  glm::mat4 proj_{1.0f};
  glm::vec3 position_{0.0f, 0.0f, 3.0f};
  glm::vec3 target_{0.0f};
  glm::vec3 up_{0.0f, 1.0f, 0.0f};
};

} // namespace spatialui::renderer
~~~

<a id="api-spatialui-renderer-orbitcontroller-hpp"></a>

#### SpatialUI/Renderer/OrbitController.hpp

Original input/controller wrapper over Camera and native GLFW state. It does not control an embedded Tensor Viewport3D; use viewport::OrbitGesture for that.

~~~cpp
#pragma once

#include <glm/glm.hpp>

struct GLFWwindow;

namespace spatialui::renderer {

class Camera;

// Orbits a camera around a target point using right-mouse-button drag.
class OrbitController final {
public:
  OrbitController(Camera &camera, GLFWwindow *window);
  void update();

  void setTarget(const glm::vec3 &target);
  void setDistance(float distance);
  void setSensitivity(float sensitivity);

private:
  Camera &camera_;
  GLFWwindow *window_;
  glm::vec3 target_{0.0f};
  float distance_ = 3.0f;
  float yaw_ = 0.0f;
  float pitch_ = 0.3f;
  float sensitivity_ = 0.005f;
  double lastX_ = 0.0;
  double lastY_ = 0.0;
  bool dragging_ = false;
};

} // namespace spatialui::renderer
~~~

<a id="api-spatialui-renderer-renderer-hpp"></a>

#### SpatialUI/Renderer/Renderer.hpp

Original renderer facade and text overlay command. Owns presentation, not SDK widget actions. Use native-compatible build dependencies and matching source-built shader assets.

~~~cpp
#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace spatialui::application {
class Window;
}

namespace spatialui::scene {
class Scene;
}

namespace spatialui {

class TextOverlayRenderer;

namespace renderer {

struct TextOverlay {
  std::string text;
  float x{}, y{};
  float fontSize{24.0f};
  float r{1.0f}, g{1.0f}, b{1.0f}, a{1.0f};
};

class Renderer final {
public:
  Renderer();
  ~Renderer();

  Renderer(const Renderer &) = delete;
  Renderer &operator=(const Renderer &) = delete;
  Renderer(Renderer &&) = delete;
  Renderer &operator=(Renderer &&) = delete;

  void initialize(application::Window &window);
  void enableOrbit(bool enabled);
  void setTriangleMode(bool enabled);
  void render(const scene::Scene &scene);
  void resize();
  void shutdown() noexcept;

  std::uint32_t loadFont(std::string_view path);
  void addTextOverlay(TextOverlay overlay);
  void clearTextOverlays();

private:
  class Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace renderer
} // namespace spatialui
~~~

<a id="api-spatialui-renderer-textoverlayrenderer-hpp"></a>

#### SpatialUI/Renderer/TextOverlayRenderer.hpp

Original text overlay graphics/pipeline bridge. Represents text overlay work for the original renderer, rather than shaping a caption resource or implementing the Tensor document editor.

~~~cpp
#pragma once

#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstdint>
#include <array>
#include <string>
#include <vector>

namespace spatialui {

class TextOverlayRenderer final {
public:
  TextOverlayRenderer() = default;
  ~TextOverlayRenderer();
  TextOverlayRenderer(const TextOverlayRenderer &) = delete;
  TextOverlayRenderer &operator=(const TextOverlayRenderer &) = delete;

  bool initialize(VkDevice device, VkPhysicalDevice physicalDevice,
                  VkRenderPass renderPass, VmaAllocator allocator,
                  VkQueue graphicsQueue, uint32_t maxQuads = 4096);
  void shutdown();
  bool loadFont(const char *path, uint32_t pixelSize = 48);

  void beginFrame();
  void addText(const char *text, float x, float y, float fontSize,
               float r, float g, float b, float a);
  void draw(VkCommandBuffer cmd, uint32_t fbWidth, uint32_t fbHeight,
            uint32_t currentFrame);

private:
  struct GlyphInfo {
    float u0{}, v0{}, u1{}, v1{};
    float advance{};
    float bearingX{}, bearingY{};
    float width{}, height{};
  };

  struct Vertex {
    float x{}, y{}, u{}, v{}, r{}, g{}, b{}, a{};
  };

  VkDevice device_{};
  VkPhysicalDevice physicalDevice_{};
  VmaAllocator allocator_{};
  VkRenderPass renderPass_{};
  VkQueue graphicsQueue_{};

  FT_Library ft_{};
  FT_Face face_{};

  VkImage atlasImage_{};
  VkImageView atlasView_{};
  VmaAllocation atlasAllocation_{};
  uint32_t atlasWidth_{512};
  uint32_t atlasHeight_{512};

  std::array<GlyphInfo, 128> glyphs_{};
  uint32_t atlasCursorX_{};
  uint32_t atlasCursorY_{};
  uint32_t atlasRowHeight_{};
  bool atlasDirty_{};
  std::vector<uint8_t> atlasPixels_;

  VkBuffer vertexBuffer_{};
  VmaAllocation vertexAllocation_{};
  uint32_t vertexCount_{};
  uint32_t maxVertices_{};

  VkSampler sampler_{};
  VkDescriptorSetLayout descSetLayout_{};
  VkDescriptorPool descPool_{};
  static constexpr uint32_t kFramesInFlight = 2;
  VkDescriptorSet descSets_[kFramesInFlight]{};
  VkPipelineLayout pipelineLayout_{};
  VkPipeline pipeline_{};

  bool ensureAtlasSpace(uint32_t w, uint32_t h,
                         float &u0, float &v0, float &u1, float &v1);
  void createAtlasImage();
  void createPipeline();
};

} // namespace spatialui
~~~

<a id="api-spatialui-scene-meshfactory-hpp"></a>

#### SpatialUI/Scene/MeshFactory.hpp

Original panel mesh data lookup/cache keyed by MeshID. A MeshID is not a viewport Part, face selection, or a scene-element ID. Treat returned mesh data as belonging to the original factory.

~~~cpp
#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace spatialui::scene {

struct PanelVertex final {
  float x, y, z;
  float r, g, b;
};

struct MeshData final {
  std::vector<PanelVertex> vertices;
  std::vector<std::uint32_t> indices;
};

class MeshFactory final {
public:
  using MeshID = std::uint64_t;

  [[nodiscard]] static MeshID meshID(float width, float height, float depth);
  [[nodiscard]] static const MeshData &get(MeshID id);
  [[nodiscard]] static MeshID createForPanel(float width, float height,
                                             float depth);

private:
  static MeshData generateCuboid(float halfW, float halfH, float halfD);
  static std::unordered_map<MeshID, MeshData> &cache();
};

} // namespace spatialui::scene
~~~

<a id="api-spatialui-scene-panel-hpp"></a>

#### SpatialUI/Scene/Panel.hpp

Original-scene geometry and transform with a material handle. A panel is an original-engine object, not recipe::panel's authored Tensor record.

~~~cpp
#pragma once
#include "SpatialUI/Math/MathTypes.hpp"
#include "SpatialUI/Materials/Material.hpp"

namespace spatialui::scene {

class Panel final {
public:
  Panel() = default;

  Panel &position(float x, float y, float z) {
    transform_.position = math::Vec3{x, y, z};
    return *this;
  }

  Panel &size(float width, float height) {
    size_ = math::Vec2{width, height};
    return *this;
  }

  Panel &depth(float d) {
    depth_ = d;
    return *this;
  }

  Panel &material(materials::MaterialHandle handle) {
    material_ = handle;
    return *this;
  }

  [[nodiscard]] const math::Transform &transform() const noexcept {
    return transform_;
  }
  [[nodiscard]] const math::Vec2 &size() const noexcept { return size_; }
  [[nodiscard]] float panelDepth() const noexcept { return depth_; }
  [[nodiscard]] materials::MaterialHandle material() const noexcept {
    return material_;
  }

private:
  math::Transform transform_;
  math::Vec2 size_{1.0f, 0.5f};
  float depth_ = 0.1f;
  materials::MaterialHandle material_{0};
};

} // namespace spatialui::scene
~~~

<a id="api-spatialui-scene-scene-hpp"></a>

#### SpatialUI/Scene/Scene.hpp

Original-engine container of Panels. Distinct from both Tensor and legacy Glass declarations; build the source engine, then let it own the render synchronization.

~~~cpp
#pragma once
#include "SpatialUI/Scene/Panel.hpp"
#include <vector>

namespace spatialui::scene {

class Scene final {
public:
  void add(const Panel &panel);
  [[nodiscard]] const std::vector<Panel> &panels() const noexcept;
  [[nodiscard]] std::size_t panelCount() const noexcept;
  void clear();

private:
  std::vector<Panel> panels_;
};

} // namespace spatialui::scene
~~~

<a id="api-spatialui-text-atlaspacker-hpp"></a>

#### SpatialUI/Text/AtlasPacker.hpp

CPU glyph rectangle packing input, placements and pages. Preserve padding for signed-distance sampling. Packing coordinates are atlas pixels, not glyph advances or screen coordinates.

~~~cpp
#pragma once
#include <cstdint>
#include <vector>

namespace spatialui::text {

struct PackedGlyphInput {
    uint32_t glyphIndex{};
    const uint8_t* pixels{};
    uint32_t width{}, height{};
};

struct PackedGlyph {
    uint32_t glyphIndex{};
    uint32_t x{}, y{};
    uint32_t width{}, height{};
    float u0{}, v0{};
    float u1{}, v1{};
};

struct PackedPage {
    uint32_t width{}, height{};
    std::vector<PackedGlyph> glyphs;
    std::vector<uint8_t> pixels;
};

class AtlasPacker final {
public:
    AtlasPacker() = default;

    [[nodiscard]] static std::vector<PackedPage> pack(
        const std::vector<PackedGlyphInput>& glyphs,
        uint32_t maxWidth = 1024,
        uint32_t maxHeight = 1024,
        uint32_t padding = 1);

    [[nodiscard]] static bool packPage(
        std::vector<PackedGlyph>& glyphs,
        uint32_t& width, uint32_t& height,
        uint32_t maxWidth, uint32_t maxHeight);

private:
    struct Shelf {
        uint32_t y{}, height{};
        uint32_t usedWidth{};
    };
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-atlaspage-hpp"></a>

#### SpatialUI/Text/AtlasPage.hpp

Single CPU glyph atlas page with placement records, pixels and optional texture handle. Pixels define image content; a texture handle does not imply ownership of a complete text pipeline.

~~~cpp
#pragma once
#include <cstdint>
#include <vector>
#include <memory>

namespace spatialui::text {

struct AtlasGlyph {
    uint32_t glyphIndex{};
    float u0{}, v0{}, u1{}, v1{};  // UV coordinates
    uint32_t width{}, height{};     // Size in pixels
    float offsetX{}, offsetY{};     // Bearing offsets
};

class AtlasPage final {
public:
    AtlasPage(uint32_t width, uint32_t height);
    ~AtlasPage();

    AtlasPage(const AtlasPage&) = delete;
    AtlasPage& operator=(const AtlasPage&) = delete;
    AtlasPage(AtlasPage&&) noexcept;
    AtlasPage& operator=(AtlasPage&&) noexcept;

    // Add a glyph to the page
    bool addGlyph(uint32_t glyphIndex,
                  const uint8_t* pixels, uint32_t width, uint32_t height,
                  float offsetX, float offsetY);

    // Get glyph UV coordinates
    [[nodiscard]] const AtlasGlyph* getGlyph(uint32_t glyphIndex) const;

    // Get raw pixel data
    [[nodiscard]] const uint8_t* data() const { return pixels_.data(); }
    [[nodiscard]] uint32_t width() const { return width_; }
    [[nodiscard]] uint32_t height() const { return height_; }
    [[nodiscard]] bool isFull() const { return usedPixels_ >= width_ * height_; }

    // GPU texture handle (set by renderer)
    void setTextureHandle(uint64_t handle) { textureHandle_ = handle; }
    [[nodiscard]] uint64_t textureHandle() const { return textureHandle_; }

private:
    uint32_t width_{};
    uint32_t height_{};
    std::vector<uint8_t> pixels_;
    std::vector<AtlasGlyph> glyphs_;
    uint32_t usedPixels_{};
    uint64_t textureHandle_{};

    // Shelf allocator
    struct Shelf {
        uint32_t y{}, height{}, usedWidth{};
    };
    std::vector<Shelf> shelves_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-atlastexture-hpp"></a>

#### SpatialUI/Text/AtlasTexture.hpp

Original graphics-side atlas wrapper for image view and sampler. Treat returned platform handles as borrowed and valid only over the corresponding texture's lifetime.

~~~cpp
#pragma once
#include <cstdint>
#include <memory>

namespace spatialui::text {

class AtlasTexture final {
public:
    AtlasTexture();
    ~AtlasTexture();
    AtlasTexture(const AtlasTexture &) = delete;
    AtlasTexture &operator=(const AtlasTexture &) = delete;
    AtlasTexture(AtlasTexture &&) = delete;
    AtlasTexture &operator=(AtlasTexture &&) = delete;

    bool initialize(void *device, void *physicalDevice, void *allocator);
    void shutdown();

    bool upload(const uint8_t *pixels, uint32_t width, uint32_t height);
    void bind(void *commandBuffer, uint32_t set, uint32_t binding) const;

    [[nodiscard]] void *imageView() const;
    [[nodiscard]] void *sampler() const;
    [[nodiscard]] uint32_t width() const;
    [[nodiscard]] uint32_t height() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-bidialgorithm-hpp"></a>

#### SpatialUI/Text/BidiAlgorithm.hpp

Original bidirectional text helpers, levels, runs and UTF-8 decoding. Do not use a bidi visual index as a UTF-8 byte selection. Tensor editing's current behavior is documented in the Document chapter.

~~~cpp
#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace spatialui::text {

enum class BidiDirection : uint8_t {
    LTR,
    RTL,
    AUTO
};

enum class BidiLevel : uint8_t {
    LTR = 0,
    RTL = 1
};

struct BidiRun {
    uint32_t start{};
    uint32_t length{};
    BidiLevel level{};
};

class BidiAlgorithm final {
public:
    BidiAlgorithm() = default;

    [[nodiscard]] static std::vector<uint32_t> reorder(
        std::string_view text, BidiDirection baseDirection = BidiDirection::AUTO);

    [[nodiscard]] static std::vector<BidiLevel> getLevels(
        std::string_view text, BidiDirection baseDirection = BidiDirection::AUTO);

    [[nodiscard]] static std::vector<BidiRun> getRuns(
        std::string_view text, BidiDirection baseDirection = BidiDirection::AUTO);

    [[nodiscard]] static bool isRTL(uint32_t codepoint);

private:
    [[nodiscard]] static BidiLevel getCharDirection(uint32_t codepoint);
    [[nodiscard]] static std::vector<uint32_t> decodeUTF8(std::string_view text);
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-charactermap-hpp"></a>

#### SpatialUI/Text/CharacterMap.hpp

Font character-to-glyph lookup. Codepoints and glyph indices are different domains, and a glyph index must be interpreted with the originating font.

~~~cpp
#pragma once
#include <cstdint>
#include <unordered_map>

namespace spatialui::text {

class CharacterMap final {
public:
    CharacterMap() = default;

    void addMapping(uint32_t codepoint, uint32_t glyphIndex) {
        map_[codepoint] = glyphIndex;
    }

    [[nodiscard]] uint32_t lookup(uint32_t codepoint) const {
        auto it = map_.find(codepoint);
        return (it != map_.end()) ? it->second : 0; // 0 = .notdef glyph
    }

    [[nodiscard]] bool hasCodepoint(uint32_t codepoint) const {
        return map_.count(codepoint) > 0;
    }

    [[nodiscard]] bool empty() const { return map_.empty(); }
    [[nodiscard]] std::size_t size() const { return map_.size(); }
    void clear() { map_.clear(); }

    [[nodiscard]] const std::unordered_map<uint32_t, uint32_t>& mappings() const { return map_; }

private:
    std::unordered_map<uint32_t, uint32_t> map_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-edgecoloring-hpp"></a>

#### SpatialUI/Text/EdgeColoring.hpp

Assign signed-distance channel colors to contour edges. isCorner/nextColor and colored edge records are used for original text geometry, not RGB swatch choice.

~~~cpp
#pragma once
#include <cstdint>
#include <vector>

namespace spatialui::text {

enum class EdgeColor : uint8_t {
    Black = 0,   // Not assigned
    Red = 1,
    Green = 2,
    Blue = 3,
    Yellow = 4,  // Red + Green
    Cyan = 5,    // Green + Blue
    Magenta = 6  // Red + Blue
};

struct ColoredEdge {
    struct EdgeSegment* edge{};
    EdgeColor color{};
};

class EdgeColoring final {
public:
    EdgeColoring() = default;

    // Color edges of a contour for MSDF
    // Implements the paper's coloring algorithm
    [[nodiscard]] static std::vector<ColoredEdge> colorContour(
        std::vector<struct EdgeSegment>& edges);

    // Simple coloring: alternate R, G, B
    [[nodiscard]] static std::vector<EdgeColor> simpleColoring(
        uint32_t edgeCount);

    [[nodiscard]] static EdgeColor nextColor(EdgeColor current);
    [[nodiscard]] static bool isCorner(EdgeColor a, EdgeColor b);
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-font-hpp"></a>

#### SpatialUI/Text/Font.hpp

Original loaded font face abstraction. Read font-specific metrics and outlines through its interface; maintain face/manager ownership and matching data when composing caches.

~~~cpp
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "SpatialUI/Text/CharacterMap.hpp"
#include "SpatialUI/Text/GlyphMetrics.hpp"
#include "SpatialUI/Text/GlyphOutline.hpp"
#include "SpatialUI/Text/Kerning.hpp"


namespace spatialui::text {

class Font final {
public:
  struct Metrics {
    float ascent{};
    float descent{};
    float lineGap{};
    float emSize{};
    float underlineThickness{};
    float underlinePosition{};
  };

  static Font loadFromFile(const std::string &path);
  static Font loadFromMemory(const std::uint8_t *data, std::size_t size);

  Font() = default;
  ~Font();

  Font(const Font &) = delete;
  Font &operator=(const Font &) = delete;

  Font(Font &&) noexcept;
  Font &operator=(Font &&) noexcept;

  std::uint32_t glyphIndex(std::uint32_t codepoint) const;
  float advance(std::uint32_t glyphIndex,
                std::uint32_t nextGlyphIndex = 0) const;
  Metrics metrics() const;
  const GlyphOutline &outline(std::uint32_t glyphIndex) const;
  const GlyphMetrics &glyphMetrics(std::uint32_t glyphIndex) const;
  const Kerning &kerning() const;
  const CharacterMap &charMap() const;
  std::string_view familyName() const;
  std::string_view styleName() const;

private:
  class Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-fontatlas-hpp"></a>

#### SpatialUI/Text/FontAtlas.hpp

Original collection of atlas pages and glyph placement records. A dirty page has CPU updates that a graphics client may need to upload. Pixel positions and glyph metrics have separate roles.

~~~cpp
#pragma once
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace spatialui::text {

struct AtlasGlyphInfo {
    float u0{}, v0{}, u1{}, v1{};
    float width{}, height{};
    float offsetX{}, offsetY{};
    float advance{};
    uint32_t pageIndex{};
};

class FontAtlas final {
public:
    FontAtlas();
    ~FontAtlas();

    FontAtlas(const FontAtlas&) = delete;
    FontAtlas& operator=(const FontAtlas&) = delete;

    // Add a glyph to the atlas, returns UV info
    [[nodiscard]] const AtlasGlyphInfo* addGlyph(
        uint32_t glyphIndex,
        const uint8_t* pixels, uint32_t width, uint32_t height,
        float offsetX, float offsetY, float advance);

    // Get glyph info from atlas
    [[nodiscard]] const AtlasGlyphInfo* getGlyph(uint32_t glyphIndex) const;

    // Get all pages
    [[nodiscard]] const std::vector<std::unique_ptr<class AtlasPage>>& pages() const;

    // Get page count
    [[nodiscard]] std::size_t pageCount() const;

    // Mark texture as needing upload
    void markDirty(uint32_t pageIndex);
    [[nodiscard]] bool isDirty(uint32_t pageIndex) const;
    void clearDirty();

    [[nodiscard]] uint32_t totalGlyphs() const { return static_cast<uint32_t>(glyphs_.size()); }

private:
    std::vector<std::unique_ptr<AtlasPage>> pages_;
    std::vector<AtlasGlyphInfo> glyphs_;
    std::unordered_map<uint32_t, std::size_t> glyphMap_;
    std::vector<bool> dirtyPages_;
    uint32_t nextPageWidth_{256};
    uint32_t nextPageHeight_{256};

    AtlasPage* createPage(uint32_t width, uint32_t height);
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-fontdescriptor-hpp"></a>

#### SpatialUI/Text/FontDescriptor.hpp

Original font source metadata (file path, family, style/weight and variations) and descriptor lookup. A descriptor with a nonempty path is not a proof a face successfully loaded.

~~~cpp
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace spatialui::text {

enum class FontWeight : uint16_t {
    Thin = 100,
    ExtraLight = 200,
    Light = 300,
    Regular = 400,
    Medium = 500,
    SemiBold = 600,
    Bold = 700,
    ExtraBold = 800,
    Black = 900
};

enum class FontStyle : uint8_t {
    Normal,
    Italic,
    Oblique
};

struct FontDescriptor {
    std::string filePath;
    std::string familyName;
    std::string styleName;
    FontWeight weight{FontWeight::Regular};
    FontStyle style{FontStyle::Normal};
    uint32_t index{};

    [[nodiscard]] bool isValid() const { return !filePath.empty(); }
};

struct FontVariation {
    uint32_t tag{};
    float value{};
};

class FontDescriptorSet final {
public:
    FontDescriptorSet() = default;

    void addDescriptor(FontDescriptor desc);
    [[nodiscard]] const FontDescriptor& descriptor(uint32_t index) const;
    [[nodiscard]] uint32_t count() const;
    void clear();

    [[nodiscard]] int findFamily(const std::string& family) const;

private:
    std::vector<FontDescriptor> descriptors_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-fontmanager-hpp"></a>

#### SpatialUI/Text/FontManager.hpp

Load font data from disk or memory and map FontHandles to original font, atlas and shaping resources. Do not interchange these handles across managers or with Tensor caption tokens.

~~~cpp
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

namespace spatialui::text {

class Font;
class FontAtlas;
class TextShaper;

using FontHandle = std::uint32_t;
constexpr FontHandle INVALID_FONT = 0;

class FontManager final {
public:
    FontManager();
    ~FontManager();

    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;

    bool initialize();
    void shutdown();

    [[nodiscard]] FontHandle loadFont(const std::string& path);
    [[nodiscard]] FontHandle loadFontFromMemory(const std::uint8_t* data, std::size_t size);

    [[nodiscard]] const Font* getFont(FontHandle handle) const;

    [[nodiscard]] FontAtlas* atlas();
    [[nodiscard]] const FontAtlas* atlas() const;

    [[nodiscard]] TextShaper* shaper();
    [[nodiscard]] const TextShaper* shaper() const;

    [[nodiscard]] FontHandle defaultFont() const;
    [[nodiscard]] std::size_t fontCount() const;

    void unloadFont(FontHandle handle);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-fontmetrics-hpp"></a>

#### SpatialUI/Text/FontMetrics.hpp

Original font ascent, descent, gap and line-height data with FreeType conversion; includes range/wrapping concepts. Distinguish typographic baseline from a Tensor element's center.

~~~cpp
#pragma once

#include <cstdint>

namespace spatialui::text {

struct FontMetrics final {
    float ascent{};
    float descent{};
    float lineGap{};
    float emSize{};
    float underlineThickness{};
    float underlinePosition{};
    float unitsPerEM{};

    [[nodiscard]] float lineHeight() const { return ascent + descent + lineGap; }
    [[nodiscard]] float baseline() const { return ascent; }

    [[nodiscard]] static FontMetrics fromFreeType(int ascender, int descender, int height,
                                                   int unitsPerEM, int underlinePos,
                                                   int underlineThickness);
};

enum class TextAlignment : uint8_t {
    Left,
    Center,
    Right
};

enum class TextWrapping : uint8_t {
    None,
    Word,
    Character
};

struct TextRange {
    uint32_t start{};
    uint32_t length{};
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-glyphcache-hpp"></a>

#### SpatialUI/Text/GlyphCache.hpp

Original glyph placement cache keyed by font and glyph index. A cache hit describes existing atlas metadata, not presentation; invalidate dependent views when an atlas lifetime ends.

~~~cpp
#pragma once
#include <cstdint>
#include <unordered_map>

namespace spatialui::text {

struct CachedGlyph {
    uint32_t glyphIndex{};
    const struct AtlasGlyphInfo* atlasInfo{};
    float advance{};
    float bearingX{}, bearingY{};
    float width{}, height{};

    [[nodiscard]] bool isValid() const { return atlasInfo != nullptr; }
};

class GlyphCache final {
public:
    GlyphCache() = default;

    void insert(uint32_t glyphIndex, uint32_t fontIndex, CachedGlyph glyph);

    [[nodiscard]] const CachedGlyph* find(uint32_t glyphIndex, uint32_t fontIndex) const;

    [[nodiscard]] bool contains(uint32_t glyphIndex, uint32_t fontIndex) const;

    void clear();

    [[nodiscard]] std::size_t size() const;

private:
    [[nodiscard]] static uint64_t key(uint32_t glyphIndex, uint32_t fontIndex) {
        return (static_cast<uint64_t>(fontIndex) << 32) | static_cast<uint64_t>(glyphIndex);
    }

    std::unordered_map<uint64_t, CachedGlyph> cache_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-glyphmetrics-hpp"></a>

#### SpatialUI/Text/GlyphMetrics.hpp

Original glyph shape/advance and bounding box. Width/height describe the ink bounds; do not replace text advances with bounding box width.

~~~cpp
#pragma once

namespace spatialui::text {

struct GlyphMetrics final {
    float advanceWidth{};
    float advanceHeight{};
    float bearingX{};
    float bearingY{};
    float width{};
    float height{};

    struct BBox {
        float left{};
        float bottom{};
        float right{};
        float top{};

        [[nodiscard]] float width() const { return right - left; }
        [[nodiscard]] float height() const { return top - bottom; }
    };

    BBox bbox{};

    [[nodiscard]] bool isEmpty() const {
        return advanceWidth == 0.0f && width == 0.0f;
    }
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-glyphoutline-hpp"></a>

#### SpatialUI/Text/GlyphOutline.hpp

Raw contour points and contour-end indices for glyph outlines. Contours feed signed-distance generation. Preserve contour structure if transforming outlines; concatenating point arrays does not preserve topology.

~~~cpp
#pragma once

#include <vector>
#include <cstdint>
#include <utility>

namespace spatialui::text {

struct OutlinePoint {
    float x{}, y{};
    enum class Type : uint8_t { MoveTo, LineTo, Conic, Cubic } type{};
};

struct GlyphOutline {
    std::vector<OutlinePoint> points;
    std::vector<uint32_t> contourEnds;
    bool hasOutline{};

    [[nodiscard]] uint32_t contourCount() const { return static_cast<uint32_t>(contourEnds.size()); }
    [[nodiscard]] bool empty() const { return points.empty(); }

    [[nodiscard]] std::pair<const OutlinePoint*, const OutlinePoint*> contour(uint32_t index) const;
};

inline std::pair<const OutlinePoint*, const OutlinePoint*> GlyphOutline::contour(uint32_t index) const {
    uint32_t start = (index == 0) ? 0 : contourEnds[index - 1] + 1;
    uint32_t end = contourEnds[index];
    return {points.data() + start, points.data() + end + 1};
}

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-interfont-hpp"></a>

#### SpatialUI/Text/InterFont.hpp

Original convenience loader for Inter into a FontManager. See shipped font notices; font availability is still an asset/deployment concern, not inferred from the target linking successfully.

~~~cpp
#pragma once

#include <cstdint>
#include <string>

namespace spatialui::text {

class FontManager;
using FontHandle = std::uint32_t;

class InterFont final {
public:
    [[nodiscard]] static FontHandle loadDefault(FontManager& manager);
    [[nodiscard]] static FontHandle loadFromPath(FontManager& manager,
                                                  const std::string& path);
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-kerning-hpp"></a>

#### SpatialUI/Text/Kerning.hpp

Pair adjustments keyed by left and right glyph indices. Apply the rule in the font's glyph domain; it is not a transform on Unicode text or an alteration to document content.

~~~cpp
#pragma once

#include <cstdint>
#include <unordered_map>
#include <utility>

namespace spatialui::text {

class Kerning final {
public:
    Kerning() = default;

    void addPair(uint32_t left, uint32_t right, float value) {
        pairs_[key(left, right)] = value;
    }

    [[nodiscard]] float lookup(uint32_t left, uint32_t right) const {
        auto it = pairs_.find(key(left, right));
        return (it != pairs_.end()) ? it->second : 0.0f;
    }

    [[nodiscard]] bool empty() const { return pairs_.empty(); }
    [[nodiscard]] std::size_t size() const { return pairs_.size(); }
    void clear() { pairs_.clear(); }

private:
    [[nodiscard]] static uint64_t key(uint32_t left, uint32_t right) {
        return (static_cast<uint64_t>(left) << 32) | static_cast<uint64_t>(right);
    }

    std::unordered_map<uint64_t, float> pairs_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-ligaturehandler-hpp"></a>

#### SpatialUI/Text/LigatureHandler.hpp

Original glyph-sequence rule matching and replacement. A synthesized ligature does not mean the original text became one Unicode scalar or that caret rules should ignore the originating cluster.

~~~cpp
#pragma once

#include <cstdint>
#include <string_view>
#include <vector>
#include <unordered_map>

namespace spatialui::text {

struct LigatureRule {
    std::vector<uint32_t> input;       // Input codepoints
    uint32_t output{};                 // Replacement glyph index
    uint32_t componentCount{};         // Number of components (for partial matching)
};

class LigatureHandler final {
public:
    LigatureHandler() = default;

    void addRule(LigatureRule rule);

    [[nodiscard]] std::vector<std::pair<std::size_t, const LigatureRule*>>
        findLigatures(const std::vector<uint32_t>& codepoints) const;

    [[nodiscard]] std::vector<uint32_t> apply(
        const std::vector<uint32_t>& codepoints) const;

    [[nodiscard]] bool empty() const { return rules_.empty(); }
    void clear() { rules_.clear(); rulesByFirst_.clear(); }

private:
    std::vector<LigatureRule> rules_;
    std::unordered_map<uint32_t, std::vector<std::size_t>> rulesByFirst_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-msdfgenerator-hpp"></a>

#### SpatialUI/Text/MSDFGenerator.hpp

Generate original glyph multi-channel signed-distance raster data. Dimensions, range and encoding have to agree with atlas placement and the downstream shader interpretation.

~~~cpp
#pragma once
#include "SpatialUI/Text/MSDFShape.hpp"
#include <cstdint>
#include <vector>

namespace spatialui::text {

struct MSDFMetrics {
    float scale{};
    float translateX{}, translateY{};
    float range{};
};

class MSDFGenerator final {
public:
    MSDFGenerator() = default;

    [[nodiscard]] static std::vector<uint8_t> generate(
        const MSDFShape& shape,
        uint32_t width, uint32_t height,
        float scale, float range,
        MSDFMetrics& metrics);

    [[nodiscard]] static std::vector<uint8_t> generateForGlyph(
        const MSDFShape& shape,
        float fontSize,
        uint32_t padding,
        float range,
        MSDFMetrics& metrics);

    [[nodiscard]] static std::vector<uint8_t> distanceToBytes(
        const std::vector<float>& distances,
        float range);

private:
    static float sampleShape(const MSDFShape& shape, float x, float y);

    static void computeGradient(const MSDFShape& shape,
                                 float x, float y,
                                 float& gx, float& gy);
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-msdfshape-hpp"></a>

#### SpatialUI/Text/MSDFShape.hpp

Original outline shape representation for signed-distance evaluation. Input shape coordinates are outline geometry, not UI layout coordinates or encoded RGB.

~~~cpp
#pragma once
#include "SpatialUI/Text/SignedDistance.hpp"
#include <vector>

namespace spatialui::text {

struct MSDFShape {
    struct Contour {
        std::vector<EdgeSegment> edges;
    };
    std::vector<Contour> contours;
    Vec2 boundsMin{}, boundsMax{};
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-multichannelsdf-hpp"></a>

#### SpatialUI/Text/MultiChannelSDF.hpp

Original per-pixel multi-channel distance and fallback distance generation. Treat output as distance data; color-space conversions intended for photographs would change its meaning.

~~~cpp
#pragma once
#include "SpatialUI/Text/MSDFShape.hpp"
#include <cstdint>
#include <vector>

namespace spatialui::text {

struct MSDFPixel {
    uint8_t r{}, g{}, b{};
};

struct MSDFBitmap {
    std::vector<MSDFPixel> pixels;
    uint32_t width{};
    uint32_t height{};

    [[nodiscard]] MSDFPixel& at(uint32_t x, uint32_t y) {
        return pixels[y * width + x];
    }
    [[nodiscard]] const MSDFPixel& at(uint32_t x, uint32_t y) const {
        return pixels[y * width + x];
    }

    void resize(uint32_t w, uint32_t h) {
        width = w;
        height = h;
        pixels.resize(w * h);
    }
};

class MultiChannelSDF final {
public:
    MultiChannelSDF() = default;

    [[nodiscard]] static MSDFBitmap generate(
        const MSDFShape& shape,
        uint32_t width, uint32_t height,
        float scale, float range);

    [[nodiscard]] static std::vector<float> generateSDF(
        const MSDFShape& shape,
        uint32_t width, uint32_t height,
        float scale, float range);

private:
    static void computePixel(MSDFPixel& pixel,
                             const MSDFShape& shape,
                             float px, float py, float range);
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-scriptdetector-hpp"></a>

#### SpatialUI/Text/ScriptDetector.hpp

Original script classification for codepoints and strings. A text run can still contain multiple scripts; detection alone does not implement shaping, fallback, or locale-sensitive selection.

~~~cpp
#pragma once
#include <cstdint>
#include <string_view>

namespace spatialui::text {

enum class Script : uint8_t {
    Latin,
    Cyrillic,
    Greek,
    Arabic,
    Hebrew,
    Devanagari,
    CJK,         // Chinese/Japanese/Korean
    Thai,
    Hangul,
    Unknown
};

class ScriptDetector final {
public:
    ScriptDetector() = default;

    [[nodiscard]] static Script detect(uint32_t codepoint);
    [[nodiscard]] static Script detectString(std::string_view text);
    [[nodiscard]] static const char* scriptName(Script script);
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-shapingresult-hpp"></a>

#### SpatialUI/Text/ShapingResult.hpp

Glyph, line and run records produced by original text shaping. Keep cluster positions, advances and font references together when passing them to layout rather than converting raw glyph IDs back to characters.

~~~cpp
#pragma once
#include <cstdint>
#include <vector>

namespace spatialui::text {

struct ShapedGlyphInfo {
    uint32_t codepoint{};
    uint32_t glyphIndex{};
    float offsetX{};
    float offsetY{};
    float advance{};
    uint32_t clusterStart{};
    uint32_t clusterEnd{};
    uint16_t fontIndex{};
    uint8_t flags{};

    enum Flags : uint8_t {
        None = 0,
        Whitespace = 1 << 0,
        Newline = 1 << 1,
        Tab = 1 << 2,
        ZeroWidth = 1 << 3
    };

    [[nodiscard]] bool isWhitespace() const { return (flags & Whitespace) != 0; }
    [[nodiscard]] bool isNewline() const { return (flags & Newline) != 0; }
    [[nodiscard]] bool isTab() const { return (flags & Tab) != 0; }
};

struct ShapedLine {
    uint32_t startIndex{};
    uint32_t glyphCount{};
    float width{};
    float ascender{};
    float descender{};
};

struct ShapedRun {
    uint32_t startIndex{};
    uint32_t glyphCount{};
    uint16_t fontIndex{};
    float fontSize{};
};

struct ShapingResult {
    std::vector<ShapedGlyphInfo> glyphs;
    std::vector<ShapedRun> runs;
    std::vector<ShapedLine> lines;
    float totalWidth{};
    float totalHeight{};
    uint32_t lineCount{};

    [[nodiscard]] bool empty() const { return glyphs.empty(); }
    [[nodiscard]] std::size_t glyphCount() const { return glyphs.size(); }
    [[nodiscard]] std::size_t runCount() const { return runs.size(); }

    void clear() {
        glyphs.clear();
        runs.clear();
        lines.clear();
        totalWidth = 0;
        totalHeight = 0;
        lineCount = 0;
    }
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-signeddistance-hpp"></a>

#### SpatialUI/Text/SignedDistance.hpp

Original point/edge primitives and signed-distance queries used by outline rasterization. Edge parameter and geometry are local to a contour, independent of a UI layout position.

~~~cpp
#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace spatialui::text {

struct Vec2 {
    float x{}, y{};
    [[nodiscard]] float length() const { return std::sqrt(x * x + y * y); }
    [[nodiscard]] Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    [[nodiscard]] Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    [[nodiscard]] Vec2 operator*(float s) const { return {x * s, y * s}; }
    [[nodiscard]] float dot(const Vec2& o) const { return x * o.x + y * o.y; }
};

struct SignedDistance {
    float distance{};
    float dot{};

    [[nodiscard]] bool operator<(const SignedDistance& o) const {
        return distance < o.distance;
    }
    [[nodiscard]] bool operator>(const SignedDistance& o) const {
        return distance > o.distance;
    }

    static SignedDistance inf() { return {1e10f, 0}; }
};

struct EdgeSegment {
    enum class Type : uint8_t { Line, Quad, Cubic };

    Type type{Type::Line};
    Vec2 p0, p1;
    Vec2 p2{};
    Vec2 p3{};

    [[nodiscard]] Vec2 pointAtT(float t) const;
    [[nodiscard]] Vec2 directionAtT(float t) const;
    [[nodiscard]] SignedDistance signedDistance(Vec2 point, float& param) const;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-textapi-hpp"></a>

#### SpatialUI/Text/TextAPI.hpp

Higher-level original text facade for loading fonts and queuing drawing work. It is separate from Tensor::Document, even though both can ultimately render Unicode text.

~~~cpp
#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

#include "SpatialUI/Text/FontManager.hpp"

namespace spatialui::text {

class TextRenderer;

class TextAPI final {
public:
    TextAPI();
    ~TextAPI();
    TextAPI(const TextAPI&) = delete;
    TextAPI& operator=(const TextAPI&) = delete;

    bool initialize(void* device, void* physicalDevice, void* renderPass, void* allocator);
    void shutdown();

    [[nodiscard]] FontHandle loadFont(std::string_view path);
    [[nodiscard]] TextRenderer* renderer();

    void drawText(void* commandBuffer,
                   std::string_view text,
                   float x, float y, float fontSize,
                   float r, float g, float b, float a,
                   FontHandle font,
                   uint32_t framebufferWidth, uint32_t framebufferHeight,
                   const float* viewProjectionMatrix);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-textbatcher-hpp"></a>

#### SpatialUI/Text/TextBatcher.hpp

Original grouping of glyph geometry into draw commands. Group by atlas/texture state as required by this renderer; the batch's vertices and commands should be consumed together.

~~~cpp
#pragma once
#include <cstdint>
#include <vector>
#include "SpatialUI/Text/TextVertexBuffer.hpp"

namespace spatialui::text {

struct AtlasGlyphInfo;
struct ShapedGlyphInfo;

struct TextDrawCommand {
    uint32_t startIndex{};
    uint32_t vertexCount{};
    uint64_t textureHandle{};
    float pushConstants[16]{};
};

class TextBatcher final {
public:
    TextBatcher() = default;

    void beginBatch();

    void addGlyphQuad(const AtlasGlyphInfo* glyph,
                      float x, float y, float scale,
                      float cr, float cg, float cb, float ca);

    void addTextQuads(const ShapedGlyphInfo* glyphs, uint32_t count,
                      const AtlasGlyphInfo* atlasInfos,
                      float startX, float startY, float scale,
                      float cr, float cg, float cb, float ca);

    void endBatch();

    [[nodiscard]] const std::vector<TextVertex>& vertices() const { return vertices_; }
    [[nodiscard]] const std::vector<TextDrawCommand>& commands() const { return commands_; }
    [[nodiscard]] bool empty() const { return vertices_.empty(); }
    void clear();

private:
    void emitGlyphQuad(const AtlasGlyphInfo* glyph,
                        float x0, float y0, float x1, float y1,
                        float cr, float cg, float cb, float ca);

    std::vector<TextVertex> vertices_;
    std::vector<TextDrawCommand> commands_;
    uint64_t currentTexture_{};
    uint32_t currentStart_{};
    bool batching_{};
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-textbuffer-hpp"></a>

#### SpatialUI/Text/TextBuffer.hpp

Original input text with Unicode codepoints and run information. length is byte length while codepointCount is a different measure; neither is guaranteed to equal the number of user-visible graphemes.

~~~cpp
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace spatialui::text {

struct TextRun {
    uint32_t startIndex{};
    uint32_t length{};
    uint32_t fontIndex{};
    float fontSize{};
    struct Color { float r{}, g{}, b{}, a{1.0f}; } color{};
};

class TextBuffer final {
public:
    TextBuffer() = default;

    void append(std::string_view text);
    void append(std::string_view text, uint32_t fontIndex, float fontSize,
                TextRun::Color color);
    void clear();

    [[nodiscard]] const std::vector<uint32_t>& codepoints() const { return codepoints_; }
    [[nodiscard]] const std::vector<TextRun>& runs() const { return runs_; }
    [[nodiscard]] const std::string& text() const { return text_; }

    [[nodiscard]] bool empty() const { return text_.empty(); }
    [[nodiscard]] std::size_t length() const { return text_.size(); }
    [[nodiscard]] std::size_t codepointCount() const { return codepoints_.size(); }

private:
    std::string text_;
    std::vector<uint32_t> codepoints_;
    std::vector<TextRun> runs_;
    uint32_t currentFontIndex_{};
    float currentFontSize_{16.0f};
    TextRun::Color currentColor_{1.0f, 1.0f, 1.0f, 1.0f};

    static std::vector<uint32_t> decodeUTF8(std::string_view text);
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-textcomponent-hpp"></a>

#### SpatialUI/Text/TextComponent.hpp

Original app entities' text component records and storage. EntityID is an original-scene identity and not transferable to a Tensor View or semantic tree.

~~~cpp
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace spatialui::text {

using EntityID = std::uint32_t;
constexpr EntityID INVALID_ENTITY = 0;

struct TextComponent {
  EntityID entity{};
  std::string text;
  std::uint32_t fontIndex{};
  float fontSize{16.0f};
  float x{}, y{}, z{};
  float r{1.0f}, g{1.0f}, b{1.0f}, a{1.0f};
  float maxWidth{1e10f};
  float lineHeight{1.2f};
  bool visible{true};
  bool dirty{true};
};

class TextComponentStore final {
public:
  TextComponentStore() = default;

  TextComponent &add(EntityID entity);
  void remove(EntityID entity);
  TextComponent *get(EntityID entity);
  const TextComponent *get(EntityID entity) const;

  [[nodiscard]] std::vector<TextComponent> &components() { return components_; }
  [[nodiscard]] const std::vector<TextComponent> &components() const {
    return components_;
  }
  [[nodiscard]] std::size_t count() const { return components_.size(); }

  void markAllClean();

private:
  std::vector<TextComponent> components_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-textdrawpass-hpp"></a>

#### SpatialUI/Text/TextDrawPass.hpp

Original Vulkan text pass coordinating draw work with its rendering context. Use after the matching context/resources are created, not as an alternate public path into a Tensor window.

~~~cpp
#pragma once

#include <cstdint>
#include <memory>

namespace spatialui::text {

class TextDrawPass final {
public:
    TextDrawPass();
    ~TextDrawPass();

    TextDrawPass(const TextDrawPass&) = delete;
    TextDrawPass& operator=(const TextDrawPass&) = delete;

    bool initialize(void* device, void* renderPass, void* physicalDevice, void* allocator);
    void shutdown();

    void begin(void* commandBuffer, uint32_t framebufferWidth, uint32_t framebufferHeight);

    void drawText(void* commandBuffer,
                  void* vertexBuffer, uint32_t vertexCount,
                  void* texture, void* sampler,
                  const float* mvpMatrix);

    void end(void* commandBuffer);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-textintegration-hpp"></a>

#### SpatialUI/Text/TextIntegration.hpp

Original renderer's integration owner for TextAPI. Check isInitialized before using borrowed interfaces. Does not install platform IME or the Tensor accessibility bridge.

~~~cpp
#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

#include "SpatialUI/Text/TextAPI.hpp"

namespace spatialui::renderer {

class TextIntegration final {
public:
    TextIntegration() = default;
    ~TextIntegration() { shutdown(); }

    TextIntegration(const TextIntegration&) = delete;
    TextIntegration& operator=(const TextIntegration&) = delete;

    TextIntegration(TextIntegration&&) = default;
    TextIntegration& operator=(TextIntegration&&) = default;

    bool initialize(void* device, void* physicalDevice, void* renderPass, void* allocator) {
        textAPI_ = std::make_unique<text::TextAPI>();
        return textAPI_->initialize(device, physicalDevice, renderPass, allocator);
    }

    void shutdown() {
        if (textAPI_) {
            textAPI_->shutdown();
            textAPI_.reset();
        }
    }

    void renderText(void* commandBuffer,
                     std::string_view text,
                     float x,
                     float y,
                     float fontSize,
                     float r,
                     float g,
                     float b,
                     float a,
                     uint32_t fontIndex,
                     uint32_t framebufferWidth,
                     uint32_t framebufferHeight,
                     const float* viewProjectionMatrix) {
        if (textAPI_) {
            textAPI_->drawText(commandBuffer, text, x, y, fontSize,
                               r, g, b, a, fontIndex,
                               framebufferWidth, framebufferHeight,
                               viewProjectionMatrix);
        }
    }

    [[nodiscard]] text::TextAPI* textAPI() const { return textAPI_.get(); }

    [[nodiscard]] bool isInitialized() const { return textAPI_ != nullptr; }

private:
    std::unique_ptr<text::TextAPI> textAPI_;
};

} // namespace spatialui::renderer
~~~

<a id="api-spatialui-text-textlayout-hpp"></a>

#### SpatialUI/Text/TextLayout.hpp

Original line/glyph positioning from shaping results; alignment/wrapping controls are layout choices, not content edits or application selection semantics.

~~~cpp
#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace spatialui::text {

struct ShapingResult;
class FontManager;

enum class TextAlign : uint8_t { Left, Center, Right };
enum class TextWrap : uint8_t { None, Word, Character };

struct LayoutGlyph {
    float x{}, y{};
    float u0{}, v0{}, u1{}, v1{};
    float width{}, height{};
    uint32_t pageIndex{};
};

struct LayoutLine {
    uint32_t startIndex{};
    uint32_t glyphCount{};
    float width{};
    float y{};
};

struct LayoutResult {
    std::vector<LayoutGlyph> glyphs;
    std::vector<LayoutLine> lines;
    float totalWidth{};
    float totalHeight{};
};

class TextLayout final {
public:
    TextLayout() = default;

    void setMaxWidth(float width) { maxWidth_ = width; }
    void setAlignment(TextAlign align) { alignment_ = align; }
    void setWrapping(TextWrap wrap) { wrapping_ = wrap; }
    void setLineHeight(float height) { lineHeight_ = height; }

    [[nodiscard]] LayoutResult layout(
        const ShapingResult& shaped,
        const FontManager& fonts,
        float startX, float startY) const;

private:
    float maxWidth_{1e10f};
    float lineHeight_{1.2f};
    TextAlign alignment_{TextAlign::Left};
    TextWrap wrapping_{TextWrap::Word};

    struct LineBreak {
        uint32_t breakIndex{};
        float width{};
    };

    void wrapLine(const ShapingResult& shaped,
                  uint32_t startGlyph, uint32_t glyphCount,
                  float maxWidth, LineBreak& result) const;

    void alignLine(std::vector<LayoutGlyph>& glyphs,
                   uint32_t startGlyph, uint32_t glyphCount,
                   float lineWidth, float maxWidth) const;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-textpipeline-hpp"></a>

#### SpatialUI/Text/TextPipeline.hpp

Original context-bound graphics pipeline for text. Its descriptor and shader assumptions are coupled to the original text atlas and vertex format.

~~~cpp
#pragma once

#include <memory>
#include <cstdint>

namespace spatialui::text {

class TextPipeline final {
public:
    TextPipeline();
    ~TextPipeline();

    TextPipeline(const TextPipeline&) = delete;
    TextPipeline& operator=(const TextPipeline&) = delete;

    bool initialize(void* device, void* renderPass, uint32_t subpass = 0);
    void shutdown();

    void bind(void* commandBuffer) const;
    void pushConstants(void* commandBuffer, const void* data, uint32_t size) const;

    void* pipelineLayout() const;
    void* pipeline() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-textrenderer-hpp"></a>

#### SpatialUI/Text/TextRenderer.hpp

Original text front end coordinating fonts, shaping, batch and graphics submission. Independent of the Vulkan Tensor caption uploads managed by Window.

~~~cpp
#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

#include "SpatialUI/Text/FontManager.hpp"

namespace spatialui::text {

class TextDrawPass;
class TextBatcher;
class GlyphCache;

class TextRenderer final {
public:
    TextRenderer();
    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    bool initialize(void* device, void* physicalDevice, void* renderPass, void* allocator);
    void shutdown();

    void drawText(void* commandBuffer,
                  std::string_view text,
                  float x, float y, float fontSize,
                  float r, float g, float b, float a,
                  FontHandle font,
                  uint32_t framebufferWidth, uint32_t framebufferHeight,
                  const float* viewProjectionMatrix);

    [[nodiscard]] FontHandle loadFont(std::string_view path);
    [[nodiscard]] FontManager* fontManager();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-textshaper-hpp"></a>

#### SpatialUI/Text/TextShaper.hpp

Original glyph shaping API from input text and font selection. Results expose shaped glyph information; treat text byte spans, glyph indices, advances and visual order as separate concerns.

~~~cpp
#pragma once

#include <cstdint>
#include <string_view>
#include <vector>
#include <memory>

namespace spatialui::text {

struct ShapedGlyph {
    uint32_t codepoint{};
    uint32_t glyphIndex{};
    float x{}, y{};
    float advanceX{}, advanceY{};
    uint32_t cluster{};
};

struct ShapedText {
    std::vector<ShapedGlyph> glyphs;
    float totalAdvanceX{};

    [[nodiscard]] bool empty() const { return glyphs.empty(); }
    [[nodiscard]] std::size_t glyphCount() const { return glyphs.size(); }
};

class TextShaper final {
public:
    TextShaper();
    ~TextShaper();

    TextShaper(const TextShaper&) = delete;
    TextShaper& operator=(const TextShaper&) = delete;
    TextShaper(TextShaper&&) noexcept;
    TextShaper& operator=(TextShaper&&) noexcept;

    [[nodiscard]] ShapedText shape(std::string_view text, float fontSize);

    [[nodiscard]] ShapedText shape(std::string_view text, float fontSize,
                                   uint32_t fontIndex);

    void setFeature(char tag[4], bool enabled);
    void clearFeatures();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
~~~

<a id="api-spatialui-text-textvertexbuffer-hpp"></a>

#### SpatialUI/Text/TextVertexBuffer.hpp

Original graphics buffer for text vertices and their attributes. The buffer's geometry and synchronization belong to the original graphics client, not to Tensor's feature or resource tables.

~~~cpp
#pragma once
#include <cstdint>
#include <memory>

namespace spatialui::text {

struct TextVertex {
    float x{}, y{};     // Position
    float u{}, v{};     // Texture coordinates
};

class TextVertexBuffer final {
public:
    TextVertexBuffer();
    ~TextVertexBuffer();
    TextVertexBuffer(const TextVertexBuffer&) = delete;
    TextVertexBuffer& operator=(const TextVertexBuffer&) = delete;

    bool initialize(void* device, void* physicalDevice, void* allocator);
    void shutdown();

    // Upload vertex data to GPU. Returns false if resize needed.
    bool upload(const TextVertex* vertices, uint32_t count);
    void bind(void* commandBuffer) const;

    uint32_t vertexCount() const;
    uint32_t capacity() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
~~~

### CMake build surface

| Command or property | Where it exists | Contract |
| --- | --- | --- |
| find_package(SpatialUI 0.9 CONFIG REQUIRED) | Installed kit | Imports SDK, Tensor and Glass targets and their dependency configuration. |
| SpatialUI::SDK | Installed or source build with Tensor enabled | Links the App facade and the Tensor/Glass dependency chain. |
| SpatialUI::Tensor | Installed or source build with Tensor enabled | Links Tensor; use a staging helper for assets. |
| SpatialUI::Glass | Installed or source build with Glass enabled | Links shared Glass runtime. Installed resources are for the Tensor client. |
| spatialui_add_app(name sources...) | Installed kit or source Tensor build | Creates and wires a Tensor-backed program and copies assets. |
| spatialui_install_app(name) | Installed kit consumer | Stages a deployment folder, including linked DLLs on the supported native Windows path. |
| spatialui_use_tensor(name) | Source build with Tensor | Links an existing target and stages the stock Tensor assets. |
| spatialui_use_glass(name [program]) | Source build with Glass | Wires a built scene, tensor or calculator preset; selecting an unavailable preset is a configuration failure. |
| spatialui_add_glass_test(name source [args...]) | Source build with Glass | Creates a runnable legacy Glass test and registers it after enable_testing. |
| SpatialUI_ASSETS_DIR; SDK property SPATIALUI_ASSETS_DIR | Installed kit | Root for shipped runtime assets. Use helpers rather than hardcoding the install lib/share layout. |
| SpatialUI::Illustration | Optional source build | The SVG/Cairo/OpenGL illustration target; intentionally not exported by the SDK component. |
| SpatialUIEngine | Optional source build | Original renderer/engine. Not an imported Tensor component. |

~~~cmake
include_guard(GLOBAL)

# The high-level SDK needs the same precompiled shaders and fonts as Tensor.
function(spatialui_add_app target)
    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE SpatialUI::SDK)
    if(TARGET SpatialUIGlassShaders_tensor)
        spatialui_use_glass(${target} tensor)
    else()
        get_target_property(assets SpatialUI::SDK SPATIALUI_ASSETS_DIR)
        add_custom_target(${target}_spatialui_assets
            COMMAND "${CMAKE_COMMAND}" "-Dsource=${assets}" "-Ddestination=$<TARGET_FILE_DIR:${target}>"
                -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/SpatialUIStage.cmake"
            VERBATIM)
        add_dependencies(${target} ${target}_spatialui_assets)
    endif()
endfunction()

# Stage an installed-SDK consumer as a folder; running the build never
# installs to the system. Windows drivers and their Vulkan loader stay on
# the host. Native Windows/UCRT64 is the supported DLL packaging route.
function(spatialui_install_app target)
    get_target_property(assets SpatialUI::SDK SPATIALUI_ASSETS_DIR)
    if(NOT assets)
        message(FATAL_ERROR "Use spatialui_install_app after find_package(SpatialUI).")
    endif()
    if(WIN32 AND NOT CMAKE_CROSSCOMPILING)
        get_filename_component(runtime_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
        install(TARGETS ${target} RUNTIME_DEPENDENCY_SET "${target}_runtime" RUNTIME DESTINATION ".")
        install(RUNTIME_DEPENDENCY_SET "${target}_runtime"
            DIRECTORIES "${runtime_dir}"
            PRE_EXCLUDE_REGEXES "^[Aa][Pp][Ii]-[Mm][Ss]-" "^[Ee][Xx][Tt]-[Mm][Ss]-" "^[Vv][Uu][Ll][Kk][Aa][Nn]-1\\.dll$"
            POST_EXCLUDE_REGEXES "[/\\\\]([Ss][Yy][Ss][Tt][Ee][Mm]32|[Ss][Yy][Ss][Ww][Oo][Ww]64)[/\\\\]"
            RUNTIME DESTINATION ".")
    else()
        install(TARGETS ${target} RUNTIME DESTINATION ".")
    endif()
    install(DIRECTORY "${assets}/" DESTINATION ".")
endfunction()
~~~

## Complete reference programs

### Independent SDK examples

Use these three complete files plus the CMakeLists.txt below in an empty
directory. Install the SpatialUI SDK into a separate prefix as described
earlier. Build the project and run the GUI executables; to exercise two of
them automatically, run CTest in a graphical session or under Xvfb with
a suitable Vulkan driver. These use only the kit and system libraries.
No custom GLSL or assets need to be copied from the source repository.

ManualHello introduces the facade and a real click callback. ManualMixed
activates a raw actionable tensor beside a label/input authored through
App. A click away commits the current input and the callback retargets
the raw button's own depth without replacing its ID. ManualColor changes
a single color field referenced by two distinct surfaces; the app keeps
the field token rather than regenerating the scene. The tests check actual
window dispatch and application state, not operating-system keyboard/IME
automation. The CMake project installs ManualMixed as a runnable folder.

#### CMakeLists.txt

~~~cmake
cmake_minimum_required(VERSION 3.24)
project(SpatialManualExamples LANGUAGES CXX)
find_package(SpatialUI 0.9 CONFIG REQUIRED)
spatialui_add_app(ManualHello hello.cpp)
spatialui_add_app(ManualMixed mixed.cpp)
spatialui_add_app(ManualColor color.cpp)
spatialui_install_app(ManualMixed)
enable_testing()
add_test(NAME manual_mixed COMMAND ManualMixed --self-test)
add_test(NAME manual_color COMMAND ManualColor --self-test)
set_tests_properties(manual_mixed manual_color PROPERTIES TIMEOUT 60)
~~~

#### hello.cpp

~~~cpp
#include <SpatialUI/App.hpp>

int main() {
    spatialui::App app("Hello SpatialUI");
    app.label("Hello, SpatialUI!", 38);
    auto message = app.label("Try the Liquid Glass button.");
    app.button("Click me", [&] { app.setText(message, "You clicked a SpatialUI tensor."); });
    return app.run();
}
~~~

#### mixed.cpp

~~~cpp
#include <SpatialUI/App.hpp>
#include <SpatialUI/Glass/Testing.hpp>
#include <string>
#include <string_view>

int main(int argc, char** argv) {
    namespace s = spatialui::tensor;
    namespace g = spatialui::glass;
    spatialui::App app("Manual: Mixed API");
    const auto heading = app.label("Write a display name", 26, spatialui::Bounds{430, 210, 440, 45});
    const auto editor = app.input("Reader", spatialui::Bounds{430, 285, 330, 54});
    const auto title = app.scene().text("Use this name");
    auto action = s::recipe::button({430, 380, 275, 64, 10}, title, 200, s::Material::liquidGlass);
    const auto button = app.scene().add(action);
    app.onClick(button, [&] {
        app.setText(heading, std::string("Hello, ") + std::string(app.text(editor)));
        auto next = app.window().authored(button);
        s::set(next, s::field::offsetZ, 32);
        s::set(next, s::field::response, 16);
        app.window().write(button, next);
    });

    if (argc > 1 && std::string_view(argv[1]) == "--self-test") {
        g::testing::step(app);
        g::testing::click(app, 430, 285);
        auto& window = app.window();
        g::testing::expect(window.editing() == editor, "text entry owns focus");
        window.selectText(0, app.text(editor).size());
        window.insertText("Ada");
        g::testing::click(app, 430, 380);
        g::testing::expect(!window.editing(), "click away commits the input");
        g::testing::expect(app.text(heading) == "Hello, Ada", "raw Tensor called App callback");
        g::testing::expect(s::get(window.authored(button), s::field::offsetZ) == 32,
                           "callback retargeted the same stable tensor");
        return 0;
    }
    return app.run();
}
~~~

#### color.cpp

~~~cpp
#include <SpatialUI/App.hpp>
#include <SpatialUI/Glass/Testing.hpp>
#include <SpatialUI/Tensor/ColorVolume.hpp>
#include <string_view>

int main(int argc, char** argv) {
    namespace s = spatialui::tensor;
    namespace c = s::color;
    namespace g = spatialui::glass;
    spatialui::App app("Manual: Color field");
    app.label("Change a shared field, not its surfaces", 24,
              spatialui::Bounds{430, 200, 680, 51});
    c::Field field;
    field.stops = {{0, {.09f, .18f, .58f}}, {1, {.43f, .88f, .78f}}};
    const auto resource = app.scene().colorField(field);
    for (float y : {280.f, 362.f}) {
        auto patch = s::recipe::panel({430, y, 410, 69});
        c::paint(patch, {.5f, .5f, .5f});
        c::bind(patch, resource);
        app.scene().add(patch);
    }
    bool reversed = false;
    app.button("Change palette", [&] {
        reversed = !reversed;
        std::swap(field.stops[0].rgb, field.stops[1].rgb);
        app.window().setColorField(resource, field);
    }, spatialui::Material::liquidGlass, spatialui::Bounds{430, 470, 255, 60});
    if (argc > 1 && std::string_view(argv[1]) == "--self-test") {
        g::testing::step(app);
        g::testing::click(app, 430, 470);
        g::testing::expect(reversed, "palette was reversed");
        g::testing::expect(app.window().diagnostics().colorFields == 1,
                           "both surfaces use one existing field resource");
        return 0;
    }
    return app.run();
}
~~~

### Source checkout reference applications

The following complete programs correspond to the repository targets; their
listings are included so you can read the whole reference offline and see
the application responsibilities alongside the API. They build using the
source CMake project, which stages their required shader sets, fonts and
demo assets. Do not paste an ORBIT, Calculator, or Quiet Pond source
listing into an empty SDK project and assume its example assets and shader
staging are automatically included. To run any listed program, pick its
target and output folder from the list and use the workflow below. In
the Developer SDK, these source listings are readable in this document;
the source checkout carries their build scripts and non-code demo assets.

The stock Tensor examples can also teach downstream code without
requiring a custom shader. Begin with ManualMixed, then choose one
reference application whose runtime responsibilities match yours. For
a slide or app demonstration, exercise the interactive acceptance step:
rename and then collapse a clip, cancel a press by releasing outside,
filter and scroll a recycled table, or compare a viewport pose with
the same mesh and material identity.

~~~sh
cmake --preset linux-tensor
cmake --build --preset linux-tensor --target SpatialTimeline
./build/linux-tensor/bin/timeline/SpatialTimeline
./build/linux-tensor/bin/timeline/SpatialTimeline --self-test

# For the optional SVG film, enable its source build option and dependencies.
cmake --preset linux-tensor -DSPATIALUI_BUILD_ILLUSTRATED_FILM=ON
cmake --build --preset linux-tensor --target SpatialPondFilm
./build/linux-tensor/bin/illustration/SpatialPondFilm --verify
~~~

| Application | Translation unit | Output folder | Read this for |
| --- | --- | --- | --- |
| [SpatialTensorLab](#program-spatialtensorlab) | examples/tensor_lab.cpp | bin/tensor | Basic authored tensors, release actions and applying edits to a stable ID. |
| [SpatialTimeline](#program-spatialtimeline) | examples/timeline.cpp | bin/timeline | Three tracks, live clip add/remove, rename, expand/restore and stable focus. Run --self-test to exercise the workflow. |
| [SpatialSidebar](#program-spatialsidebar) | examples/sidebar.cpp | bin/sidebar | Reusable hover reveal with smooth reversal, pinning and Escape dismissal; run --self-test. |
| [SpatialWorkbench](#program-spatialworkbench) | examples/workbench.cpp | bin/workbench | Shared scene in multiple orthographic lenses, pinned controls and cutaway instead of two duplicate scenes. |
| [SpatialStudio](#program-spatialstudio) | examples/studio.cpp | bin/studio | Semantic groups, Inspector and state/replay instrumentation. Use --inspect and optionally --inspect-report FILE. |
| [SpatialShelfLab](#program-spatialshelflab) | examples/shelf_lab.cpp | bin/shelf | Working/reference/alternate/archive navigation and side-by-side compare, keeping IDs stable. |
| [SpatialPaletteLab](#program-spatialpalettelab) | examples/palette_lab.cpp | bin/palette | OKLab swatch volume, thin lightness slice, reusable field and live preview. |
| [SpatialDataLab](#program-spatialdatalab) | examples/data_lab.cpp | bin/data | Virtualized data model, filtering/sorting, edits, list/tree/table switching and row pools. |
| [SpatialDocument](#program-spatialdocument) | examples/document.cpp | bin/document | Rich multiline editor viewport, formatting, wrapping, and recycled captions. |
| [SpatialScrollLab](#program-spatialscrolllab) | examples/scroll_lab.cpp | bin/scroll | Gesture spacing and shared scroll region; compare deformation with reduced motion. |
| [SpatialClearGlass](#program-spatialclearglass) | examples/clear_glass.cpp | bin/clear-glass | Clear Glass optics and editable interactive surfaces; --self-test verifies real scene behavior. |
| [SpatialLiquidGlassLab](#program-spatialliquidglasslab) | examples/liquid_glass_lab.cpp | bin/liquid-glass | Raised droplet styling and natural pointer interaction; --self-test and capture modes. |
| [SpatialMaterialLab](#program-spatialmateriallab) | examples/material_lab.cpp | bin/materials | Stock renderer materials across similar geometry; compare --wood with ordinary material tiles. |
| [SpatialWoodButton](#program-spatialwoodbutton) | examples/wood_button.cpp | bin/materials | Closed bevelled wood mesh, top-down camera and mechanical press. Run --self-test. |
| [SpatialPrism](#program-spatialprism) | examples/prism.cpp | bin/prism | Volumetric Clear Glass, depth tilt and orbital satellites. Use --self-test before claiming input behavior. |
| [SpatialMotionLab](#program-spatialmotionlab) | examples/motion_lab.cpp | bin/motion | Vector paths and morphs with explicitly signaled readiness and failure. |
| [SpatialVectorFilm](#program-spatialvectorfilm) | examples/vector_film.cpp | bin/film | POSTMARK: complete stock-renderer vector scene, standalone timeline, cues and export. Run --verify. |
| [SpatialLightingLab](#program-spatiallightinglab) | examples/lighting_lab.cpp | bin/lighting | UI lights and selectable ray backends; use --self-test, then assert a requested hardware path separately. |
| [SpatialViewport3D](#program-spatialviewport3d) | examples/viewport3d.cpp | bin/viewport | ORBIT: viewport mesh lighting, textures, picking and animation. Use --info for portable import verification; defaults reference staged model assets. |
| [SpatialFocus](#program-spatialfocus) | examples/focus.cpp | bin/focus | Legacy Glass timer: input, haptics-free motion, theming, test and capture patterns. Builds with Glass scene resources, not the installed Tensor shader set. |
| [SpatialCalculator](#program-spatialcalculator) | src/Calculator/main.cpp | bin/calculator | Calculator specialized runtime: C++ interaction and custom compute shaders paired in the source build. Not an installed SDK-only example. |
| [SpatialPondFilm](#program-spatialpondfilm) | examples/pond_film.cpp | bin/illustration | Optional Quiet Pond SVG film. Requires the illustration option, dependencies and its original staged pond-art.svg. Run --verify. |

<a id="program-spatialtensorlab"></a>

#### SpatialTensorLab

Basic authored tensors, release actions and applying edits to a stable ID.

Source: examples/tensor_lab.cpp. Build target: SpatialTensorLab. Output: bin/tensor.

~~~cpp
#include "SpatialUI/Tensor/Scene.hpp"
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
using namespace spatialui::tensor;
static Element plane(float x,float y,float z,float w,float h,Material style,Text text=0,float font=20){
 Element a;
 a.at(Row::transform,0)=x;a.at(Row::transform,1)=y;a.at(Row::transform,2)=z;
 a.at(Row::geometry,0)=w;a.at(Row::geometry,1)=h;
 a.at(Row::geometry,2)=22;
 a.at(Row::material,0)=float(style);a.at(Row::content,0)=float(text);
 a.at(Row::content,1)=font;return a;
}
static void tint(Element& el,std::array<float,3> rgb,float intensity){
 for(int i=0;i<3;i++)el.at(Row::material,2+i)=rgb[i];
 el.at(Row::material,5)=intensity;
}
int main(int argc,char** argv){
 try{
  bool validate=false,reduced=false,split=false,orbit=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;i++){
   const std::string a=argv[i];
   if(a=="--validate")validate=true;
   else if(a=="--reduce-motion")reduced=true;
   else if(a=="--orbit")orbit=true;
   else if(a=="--split")split=true;
   else if(a=="--frames"&&i+1<argc){frames=std::stoi(argv[++i]);if(frames<1)throw std::invalid_argument("Positive frame count required");}
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"SpatialTensorLab [--orbit] [--split] [--validate] [--reduce-motion]\n1 Swap depth, 2 Resize tensor, 3 Orbit camera, 4 Split stack, T theme, M motion.\n";return 0;}
   else throw std::invalid_argument("Unknown or incomplete option: "+a);
  }
  if(!capture.empty()&&!frames)throw std::invalid_argument("--capture requires --frames");
  Scene ui({3,reduced,orbit?Camera{.4f,-.12f,.95f}:Camera{}});
  const auto title=ui.text("Tensor Lab");
  const auto intro=ui.text("One element. One 8 x 8 tensor.");
  const auto ta=ui.text("A / depth tensor");
  const auto tb=ui.text("B / depth tensor");
  const auto swap=ui.text("1  Swap depth"),size=ui.text("2  Resize A"),camera=ui.text("3  Orbit"),stack=ui.text("4  Split stack");
  const auto note=ui.text("Click a plane to test its hit target");
  const auto hitA=ui.text("Hit tensor A"),hitB=ui.text("Hit tensor B");
  ui.add(plane(430,370,-120,504,590,Material::glass));
  auto heading=plane(396,132,6,310,58,Material::ink,title,30);heading.at(Row::content,2)=float(Align::left);ui.add(heading);
  auto subtitle=plane(396,179,5,310,32,Material::ink,intro,15);subtitle.at(Row::content,2)=float(Align::left);ui.add(subtitle);
  auto a=plane(400,318,55,252,122,Material::accent,ta,22);
  a.at(Row::transform,3)=.12f;a.at(Row::transform,5)=-.045f;
  a.at(Row::input,0)=101;a.at(Row::motion,4)=10;a.at(Row::motion,5)=3;
  tint(a,{.25f,.76f,1},.76f);
  auto b=plane(476,362,-36,254,132,Material::accent,tb,22);
  b.at(Row::transform,3)=-.16f;b.at(Row::transform,5)=.055f;
  b.at(Row::input,0)=102;b.at(Row::motion,4)=10;b.at(Row::motion,5)=3;
  tint(b,{1,.51f,.48f},.78f);
  if(split){a.at(Row::motion,1)=-52;b.at(Row::motion,1)=55;}
  const Id aid=ui.add(a),bid=ui.add(b);
  auto status=plane(430,489,15,405,38,Material::ink,note,17);
  const Id sid=ui.add(status);
  const std::array<Text,4> keys{swap,size,camera,stack};
  for(int k=0;k<4;k++){
   auto key=plane(k%2==0?329.f:531.f,k/2==0?547.f:608.f,30,188,48,Material::neutral,keys[k],16);
   key.at(Row::input,0)=float(k+1);key.at(Row::input,3)=float(110+k);key.at(Row::motion,5)=2;
   ui.add(key);
  }
  Window win({spatialui::glass::Runtime::executableDirectory(argv[0]),"SpatialUI | Tensor Lab","tensor",{},validate,false},std::move(ui));
  bool front=true,large=false;int count=0;
  while(!win.closed()&&(!frames||count<frames)){
   if(!win.frame({},count+1==frames?capture:std::filesystem::path{}))continue;
   ++count;
   if(auto event=win.takeAction()){
    if(event->code==101||event->code==102){
     status.at(Row::content,0)=float(event->code==101?hitA:hitB);win.write(sid,status);
    }else if(event->code==1){
     front=!front;a.at(Row::transform,2)=front?55.f:-90.f;b.at(Row::transform,2)=front?-36.f:74.f;
     win.write(aid,a);win.write(bid,b);
    }else if(event->code==2){
     large=!large;a.at(Row::geometry,0)=large?320.f:252.f;a.at(Row::geometry,1)=large?155.f:122.f;win.write(aid,a);
    }else if(event->code==3){
     orbit=!orbit;win.setCamera(orbit?Camera{.4f,-.12f,.95f}:Camera{});
    }else if(event->code==4){
     split=!split;a.at(Row::motion,1)=split?-52.f:0.f;b.at(Row::motion,1)=split?55.f:0.f;
     win.write(aid,a);win.write(bid,b);
    }
   }
  }
  if(win.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& ex){std::cerr<<"SpatialTensorLab: "<<ex.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialtimeline"></a>

#### SpatialTimeline

Three tracks, live clip add/remove, rename, expand/restore and stable focus. Run --self-test to exercise the workflow.

Source: examples/timeline.cpp. Build target: SpatialTimeline. Output: bin/timeline.

~~~cpp
#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include "SpatialUI/Tensor/Layout.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <tuple>
using namespace spatialui::tensor;
namespace R=spatialui::tensor::recipe;
namespace G=spatialui::glass;
static constexpr uint32_t Track=1,Clip=2,Guide=4;
static Element decorate(Element a,unsigned group,uint32_t tags,std::array<float,3> color,float tint){
 set(a,field::group,float(group));set(a,field::tags,float(tags));
 set(a,field::red,color[0]);set(a,field::green,color[1]);set(a,field::blue,color[2]);set(a,field::tint,tint);
 return a;
}
static Element tag(Element a,unsigned group,uint32_t tags){
 set(a,field::group,float(group));set(a,field::tags,float(tags));return a;
}
int main(int argc,char** argv){
 try{
  bool validation=false,reduced=false,startExploded=false,trace=false,selfTest=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;i++){
   const std::string a=argv[i];
   if(a=="--validate")validation=true;else if(a=="--reduce-motion")reduced=true;
   else if(a=="--exploded")startExploded=true;
   else if(a=="--self-test")selfTest=true;
   else if(a=="--trace-actions")trace=true;
   else if(a=="--frames"&&i+1<argc){frames=std::stoi(argv[++i]);if(frames<1)throw std::invalid_argument("Use positive frame limit");}
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"SpatialTimeline [--exploded] [--validate] [--reduce-motion] [--self-test]\nAudio-track colors show example levels (no audio decoding). Drag a clip to move it. Use Rename for the selected clip, then Enter or Esc. 1 separates/restacks all tracks; 2 renames; 8 expands/collapses one track. Tab selects a keyboard target; Left/Right nudge the focused clip. New Clip and Remove operate on the live scene.\n";return 0;}
   else throw std::invalid_argument("Unknown or incomplete option: "+a);
  }
  if(!capture.empty()&&!frames&&!selfTest)throw std::invalid_argument("--capture needs --frames or --self-test");
  Scene scene({0,reduced,{}});
  scene.add(R::panel({430,364,744,582,-62}));
  scene.add(R::label({245,119,260,45,5},scene.text("S P A T I A L U I  /  S T U D I O"),12,Align::left));
  scene.add(R::label({245,157,260,55,5},scene.text("Tensor Timeline"),29,Align::left));
  auto projectTitle=R::textField(scene,{650,153,190,38,8},"Untitled sequence",12);
  set(projectTitle,field::fontSize,14.f);
  auto project=scene.add(projectTitle);
  Text modeLabel=scene.text("FLAT VIEW");
  scene.add(R::label({158,217,140,31,12},modeLabel,12));
  const std::array<std::string,5> times{"0:00","0:04","0:08","0:12","0:16"};
  for(int i=0;i<5;i++){
   auto tick=R::label({254.f+106.f*i,219,58,25,12},scene.text(times[i]),13);
   scene.add(tick);
  }
  const std::array<std::array<float,3>,3> colors{{{.24f,.62f,1.f},{.27f,.87f,.73f},{.95f,.53f,.79f}}};
  const std::array<const char*,3> tracks{"Video","Narration","Music"};
  const std::array<std::array<const char*,3>,3> names{{{"Wide shot","Close-up","End slate"},{"Intro VO","Main VO","Outro VO"},{"Bed A","Stem B","Tail"}}};
  const std::array<std::array<float,3>,3> centers{{{302,465,633},{325,477,617},{279,430,605}}};
  const std::array<std::array<float,3>,3> widths{{{98,128,115},{118,111,96},{80,137,123}}};
  namespace K=spatialui::tensor::color;
  // Representative RMS values, not decoded sound. In an app, provide actual
  // normalized samples when the clip data changes; the shader colors between them.
  auto envelope=[](std::initializer_list<float> levels){
   K::Field f;unsigned j=0;for(float level:levels)
    f.stops.push_back({float(j++)/float(levels.size()-1),{.06f+level*.8f,.16f+level*.53f,.28f+level*.12f}});
   return f;
  };
  const auto narration=scene.colorField(envelope({.18f,.7f,.38f,.91f,.35f,.67f,.15f,.36f}));
  const auto music=scene.colorField(envelope({.08f,.24f,.47f,.71f,.96f,.55f,.39f,.25f,.12f}));
  Id firstClip=0;std::array<Id,3> trackLanes{};
  for(unsigned i=0;i<3;i++){
   const float y=287.f+83.f*i;
   auto lane=R::panel({454,y,665,68,5},Material::neutral);
   set(lane,field::opacity,.81f);set(lane,field::radius,12);
   Id laneId=trackLanes[i]=scene.add(decorate(lane,i+1,Track,colors[i],.17f));
   auto label=R::label({0,0,107,40,9},scene.text(tracks[i]),16);
   layout::relate(label,laneId,Anchor::start,Anchor::center,60,0);
   scene.add(tag(label,i+1,Track));
   for(int t=0;t<5;t++){
    auto tick=R::panel({254.f+106.f*t,y,1.2f,47,7},Material::neutral);
    set(tick,field::opacity,.28f);set(tick,field::radius,0);
    scene.add(tag(tick,i+1,Track));
   }
   for(unsigned j=0;j<3;j++){
    auto clip=R::textField(scene,{centers[i][j],y,widths[i][j],44,21},names[i][j],100+3*i+j);
    clip=decorate(clip,i+1,Track|Clip,colors[i],.77f);
    set(clip,field::align,float(Align::center));set(clip,field::material,float(Material::accent));
    set(clip,field::radius,10);set(clip,field::fontSize,15);set(clip,field::draggable,1);set(clip,field::pressDepth,0);
    if(i>0)K::bind(clip,i==1?narration:music);
    auto id=scene.add(clip);if(!firstClip)firstClip=id;
   }
  }
  for(unsigned i=0;i<3;i++){
   auto h=R::panel({245,287.f+83.f*i,2.f,63.f,25.f},Material::accent);
   set(h,field::radius,1);h=decorate(h,i+1,Track|Guide,{.96f,.95f,1.f},1);
   scene.add(h);
  }
  const auto scrub=R::slider(scene,{454,534,414,23,10},31,0.f);
  Text explodeLabel=scene.text("1  Separate tracks");
 auto explode=R::button({259,594,174,47,12},explodeLabel,1,Material::accent);
  set(explode,field::shortcut,110);set(explode,field::retainFocus,1);set(explode,field::fontSize,16);
  set(explode,field::pinned,1);scene.add(explode);
  auto rename=R::button({453,594,164,47,12},scene.text("2  Rename clip"),2);
  set(rename,field::shortcut,111);set(rename,field::retainFocus,1);set(rename,field::fontSize,16);
  set(rename,field::pinned,1);scene.add(rename);
  const Text status=scene.text("Drag a clip. Select 2 to rename.");
  auto statusLabel=R::label({643,594,209,35,18},status,12);
  set(statusLabel,field::pinned,1);scene.add(statusLabel);
  auto detail=R::label({454,253,380,25,32},scene.text("Detail: clip coordinates in seconds"),12);
  set(detail,field::minZoom,1.2f);scene.add(detail);
  const Text trackMode=scene.text("8 Expand track");
  const std::array<std::string_view,6> tools{"3 Shelf","4 Cutaway","5 Detail","6 Dual view","7 Compact","8 Expand track"};
  for(int i=0;i<6;i++){
   auto button=R::button({169.f+104.f*i,638,100,27,26},i==5?trackMode:scene.text(tools[i]),40+i);
   set(button,field::shortcut,float(112+i));set(button,field::pinned,1);
   set(button,field::retainFocus,1);set(button,field::fontSize,12);set(button,field::radius,9);scene.add(button);
  }
  for(auto [label,code,x]:std::array<std::tuple<const char*,uint32_t,float>,2>{
      {{"New clip",46,325},{"Remove selected",47,516}}}){
   auto command=R::button({x,676,170,32,26},scene.text(label),code,code==46?Material::accent:Material::neutral);
   set(command,field::pinned,1);set(command,field::retainFocus,1);set(command,field::fontSize,14);
   scene.add(command);
  }
  Window window({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Tensor Timeline","tensor",{},validation,false},std::move(scene));
  Query tracksQuery;tracksQuery.tagsAll=Track;
  bool exploded=false,split=false,shelf=false,cut=false,detailOn=false,compact=false;
  unsigned expandedTrack=0;
  auto updateViews=[&](){
   Views v;v.primary=Camera{0,exploded?.22f:expandedTrack?.16f:0.f,detailOn?1.27f:1.f};
   if(split){v.secondary=Camera{.32f,-.17f,1.f};v.divider=.49f;}
   if(cut)v.first.maximum=18;
   window.setViews(v);
  };
  Id compactTarget=0;float fullWidth=0,fullRoll=0;
  auto isClip=[&](Id id){return window.contains(id)&&(uint32_t(get(window.authored(id),field::tags))&Clip);};
  auto activeClip=[&](){
   for(Id id:{window.editing(),window.focused(),window.selected()})if(isClip(id))return id;
   return Id(0);
  };
  auto updateDepth=[&](){
   std::array<Depth,3> layers{{{1,-120},{2,0},{3,120}}};
   if(expandedTrack)for(auto& layer:layers)layer.offset=layer.group==expandedTrack?110.f:-65.f;
   if(exploded||expandedTrack)window.arrangeDepth(tracksQuery,layers);
   else window.arrangeDepth(tracksQuery,{});
   updateViews();
   window.setCaption(modeLabel,expandedTrack?tracks[expandedTrack-1]:exploded?"DEPTH / TRACK":"FLAT VIEW");
   window.setCaption(explodeLabel,exploded?"1  Restack tracks":"1  Separate tracks");
   window.setCaption(trackMode,expandedTrack?"8 Collapse track":"8 Expand track");
  };
  if(startExploded){exploded=true;updateDepth();}
  window.select(firstClip);
  Id dragged=0;float dragBase=0;
  float lastSeek=-1;bool drafting=false;
  auto moveClip=[&](Id id,float target){
   auto clip=window.authored(id);const float half=get(clip,field::width)*.5f;
   const float x=std::clamp(target,244.f+half,779.f-half);
   if(std::abs(x-get(clip,field::x))<.05f)return;
   set(clip,field::x,x);window.write(id,clip);
   char msg[48];std::snprintf(msg,sizeof(msg),"Clip position  %04.1f s",double((x-half-244.f)/26.5f));
   window.setCaption(status,msg);
  };
  unsigned nextClipName=1;
  auto addClip=[&](){
   const auto selected=activeClip();
   const auto track=selected?unsigned(get(window.authored(selected),field::group)):1u;
   Query sameTrack; sameTrack.group=track;sameTrack.tagsAll=Clip;
   constexpr float width=70, gap=5;
   const float y=287.f+83.f*(track-1);
   std::vector<std::pair<float,float>> used;
   for(const auto id:window.query(sameTrack)){
    const auto& clip=window.authored(id);const auto half=get(clip,field::width)*.5f;
    used.emplace_back(get(clip,field::x)-half,get(clip,field::x)+half);
   }
   std::ranges::sort(used);
   float left=245;
   for(auto [start,end]:used){if(left+width+gap<=start)break;left=std::max(left,end+gap);}
   if(left+width>779||window.diagnostics().elements>=Scene::maxElements||
      window.diagnostics().captions>=Scene::maxText){
    window.setCaption(status,"No room for a new clip.");return Id{};
   }
   const auto title=window.addText("Take "+std::to_string(nextClipName++));
   auto e=decorate(R::button({left+width*.5f,y,width,44,21},title,109,Material::accent),
                   track,Track|Clip,colors[track-1],.77f);
   set(e,field::role,float(Role::textField));set(e,field::radius,10);set(e,field::fontSize,15);
   set(e,field::draggable,1);set(e,field::pressDepth,0);
   if(track>1)K::bind(e,track==2?narration:music);
   if(expandedTrack||exploded){
    set(e,field::layerDepth,expandedTrack?(track==expandedTrack?110.f:-65.f):120.f*(float(track)-2.f));
    set(e,field::layerResponse,14);
   }
   const auto id=window.add(e);
   if(!window.editing()){window.select(id);window.requestFocus(id);}
   window.setCaption(status,"Added a live clip.");
   return id;
  };
  auto removeClip=[&](){
   const auto selected=window.selected();
   if(!isClip(selected)){window.setCaption(status,"Select a clip to remove.");return;}
   const auto title=Text(get(window.authored(selected),field::caption));
   window.remove(selected);if(title)(void)window.releaseText(title);
   if(shelf){shelf=false;window.setFocusShelf(std::nullopt);}
   if(dragged==selected)dragged=0;
   if(compactTarget==selected){compactTarget=0;compact=false;}
   window.setCaption(status,"Removed the selected clip.");
  };
  auto process=[&](){
   if(auto picked=window.takeCycle()){
    if(uint32_t(get(window.authored(picked),field::tags))&Clip){window.select(picked);window.setCaption(status,"Cycled to another clip under pointer.");}
   }
   if(auto a=window.takeAction()){
    if(a->code==1){exploded=!exploded;expandedTrack=0;updateDepth();}
    else if(a->code==2){
     const auto id=activeClip();if(id){window.select(id);window.beginEdit(id);window.setCaption(status,"Type, Enter to save, Esc to cancel.");}
    }else if(a->code==40){
     shelf=!shelf;auto id=window.selected();
     window.setFocusShelf(shelf&&id?std::optional<Shelf>(Shelf{uint32_t(get(window.authored(id),field::group)),85,.48f,16}):std::nullopt);
    }else if(a->code==41){cut=!cut;updateViews();}
    else if(a->code==42){detailOn=!detailOn;updateViews();}
    else if(a->code==43){split=!split;updateViews();}
    else if(a->code==44){
     Id target=compact?compactTarget:activeClip();
     if(isClip(target)){
      auto e=window.authored(target);
      if(!compact){compactTarget=target;fullWidth=get(e,field::width);fullRoll=get(e,field::roll);}
      compact=!compact;
      const std::array<FieldEdit,2> pose{{
       {target,field::width,compact?std::min(64.f,fullWidth):fullWidth},
       {target,field::roll,compact?-.10f:fullRoll}}};
      window.defineArrangement("Density",pose);window.playArrangement("Density",11);
     }
    }
    else if(a->code==45){
     if(expandedTrack)expandedTrack=0;
     else if(const Id clip=activeClip()){
      window.select(clip);expandedTrack=unsigned(get(window.authored(clip),field::group));
     }
     exploded=false;updateDepth();
    }else if(a->code==46){(void)addClip();}
    else if(a->code==47){removeClip();}
    else if(a->code==12){window.beginEdit(project);window.setCaption(status,"Editing the sequence name.");}
    else if(a->code>=100&&a->code<=109){window.select(a->tensor);window.setCaption(status,"Selected. Drag or rename this clip.");}
   }
   auto p=window.pointer();Id source=p.active?p.active:p.released;
   if(source==scrub.track){
    if(std::abs(p.ratio-lastSeek)>.001f){
     lastSeek=p.ratio;
     // All three playheads are updated in one atomic query edit.
     Query guides;guides.tagsAll=Guide;
     window.mutate(guides,[&](Id,Element&e){set(e,field::x,245.f+414.f*p.ratio);});
     R::sliderValue(window,scrub,p.ratio);
    }
   }else if(source&&(uint32_t(get(window.authored(source),field::tags))&Clip)){
    if(dragged!=source){
     dragged=source;dragBase=get(window.authored(source),field::x);
     if(window.selected()!=source)window.select(source);
    }
    if(p.dragging)moveClip(source,dragBase+p.dx);
   }
   const int key=window.lastInput().key;
   if(!window.editing()&&(key==120||key==121)){
    const Id clip=window.focused();
    if(isClip(clip)){
     window.select(clip);
     moveClip(clip,get(window.authored(clip),field::x)+(key==120?-6.625f:6.625f));
    }
   }
   if(!p.active)dragged=0;
   if(drafting&&!window.editing())window.setCaption(status,"Rename finished. Drag to move.");
   drafting=window.editing()!=0;
  };
  if(selfTest){
   using G::testing::expect;
   window.setReducedMotion(true);
   auto pump=[&](G::Input input={}){
    G::testing::step(window,input);process();
   };
   auto pointer=[&](G::Pointer p,float x,float y){pump(G::Input{-1,p,x,y});};
   auto click=[&](float x,float y){pointer(G::Pointer::press,x,y);pointer(G::Pointer::release,x,y);};
   const auto near=[](float a,float b){return std::abs(a-b)<.25f;};
   pump();
   const auto orderedLanes=window.query(Query{.role=Role::panel,.tagsAll=Track});
   expect(std::all_of(trackLanes.begin(),trackLanes.end(),[&](Id id){
    return std::find(orderedLanes.begin(),orderedLanes.end(),id)!=orderedLanes.end();
   }),"All three track lanes are present in the actual demo");
   const auto baseline=window.solved(firstClip);
   click(baseline.x,baseline.y);
   expect(window.selected()==firstClip&&window.focused()==firstClip,"Clip selection and keyboard focus come from a real GPU hit");
   pointer(G::Pointer::press,baseline.x,baseline.y);
   pointer(G::Pointer::move,baseline.x+28,baseline.y);
   pointer(G::Pointer::release,baseline.x+28,baseline.y);
   pump(G::Input{121});
   const float moved=baseline.x+28.f+6.625f;
   expect(near(get(window.authored(firstClip),field::x),moved),"Real pointer drag and keyboard nudge update the same clip");
   pump(G::Input{110});pump();
   expect(window.solved(trackLanes[0]).z<window.solved(trackLanes[1]).z&&
          window.solved(trackLanes[1]).z<window.solved(trackLanes[2]).z,"Three tracks have distinct ordered Z values");
   pump(G::Input{110});pump(G::Input{117});pump();
   expect(expandedTrack==1&&window.solved(firstClip).z>baseline.z+100&&
          window.solved(trackLanes[1]).z<0&&window.solved(trackLanes[2]).z<0,"Single-track edit view keeps other tracks as context");
   pump(G::Input{111});
   expect(window.editing()==firstClip&&window.focused()==firstClip,"Rename targets the same focused ID while expanded");
   const Text cap=Text(get(window.authored(firstClip),field::caption));
   window.selectText(0,window.caption(cap).size());window.insertText("Opening take 2");
   click(689,638);pump();
   expect(!expandedTrack&&window.editing()==firstClip&&window.focused()==firstClip&&window.selected()==firstClip,
          "Clicking Collapse does not steal focus or destroy the draft");
   window.finishEdit();
   pump();
   const auto restored=window.solved(firstClip);
   expect(window.caption(cap)=="Opening take 2"&&near(restored.x,moved)&&near(restored.z,baseline.z)&&window.focused()==firstClip,
          "Collapsed view keeps ID, renamed value, moved position and keyboard focus");
   pump(G::Input{-1,G::Pointer::move,restored.x,restored.y});
   expect(window.hovered()==firstClip,"The same clip remains pickable at its edited position");
   if(!capture.empty()){
    bool saved=false;for(int i=0;i<30&&!saved;++i)saved=window.frame(G::Input{-1,G::Pointer::move,restored.x,restored.y,.016f},capture);
    expect(saved,"Rendered capture was not saved");
   }
   // Add and remove from real toolbar actions without rebuilding the window.
   Query clips;clips.tagsAll=Clip;
   const auto count=window.query(clips).size();
   click(325,676);pump();
   const Id added=window.selected();
   expect(window.query(clips).size()==count+1&&added!=firstClip&&isClip(added),"Toolbar created a real tensor after open");
   auto addedAt=window.solved(added);
   click(addedAt.x,addedAt.y);
   expect(window.selected()==added&&window.hovered()==added,"New clip renders and picks through the same scene");
   window.beginEdit(firstClip);
   window.insertText(" draft");
   click(516,676);pump();
   expect(!window.contains(added)&&window.query(clips).size()==count&&window.focused()==firstClip&&
          window.editing()==firstClip&&window.caption(cap)=="Opening take 2 draft","Removing another clip preserves an active draft and focus");
   window.finishEdit(false);pump();
   expect(window.caption(cap)=="Opening take 2","Draft cancel restores preserved caption");
   std::cout<<"PASS: stock Tensor Timeline: depth, move, rename, live add/remove, and stable draft, ID and focus.\n";
  }else for(int n=0;!window.closed()&&(!frames||n<frames);){
   if(!window.frame({},n+1==frames?capture:std::filesystem::path{}))continue;
   ++n;process();
  }
  if(trace&&window.selected()){
   auto id=window.selected();auto clip=window.authored(id);
   std::cout<<"Timeline selection "<<id<<" x="<<get(clip,field::x)
            <<" view="<<(exploded?"depth":"flat")<<" edit="<<window.editing()
            <<" caption="<<window.caption(Text(get(clip,field::caption)))<<'\n';
  }
  if(window.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialTimeline: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialsidebar"></a>

#### SpatialSidebar

Reusable hover reveal with smooth reversal, pinning and Escape dismissal; run --self-test.

Source: examples/sidebar.cpp. Build target: SpatialSidebar. Output: bin/sidebar.

~~~cpp
#include <SpatialUI/Tensor/Sidebar.hpp>
#include <SpatialUI/Glass/Testing.hpp>
#include <array>
#include <iostream>
#include <string_view>

int main(int argc,char** argv) try {
 namespace g=spatialui::glass;
 using namespace spatialui::tensor;
 Scene scene({0,false,{},false});
 const auto title=scene.text("Point at the blue rail • Enter to pin • Esc to dismiss");
 scene.add(recipe::label({450,155,730,55},title,22));
 const auto status=scene.text("Nothing selected");
 scene.add(recipe::label({450,370,500,70},status,30));
 const std::array items{SidebarItem{"Timeline",8010},SidebarItem{"Lighting",8011},SidebarItem{"Assets",8012}};
 Sidebar sidebar(scene,SidebarOptions{},items);
 Window window({g::Runtime::executableDirectory(argv[0]),"SpatialUI Sidebar"},std::move(scene));
 unsigned itemClicks=0;
 auto afterFrame=[&]{
  if(auto action=window.takeAction();action&&!sidebar.handle(*action)) {
   for(const auto& item:items)if(item.action==action->code) {
    window.setCaption(status,item.label);++itemClicks;
   }
  }
  sidebar.update(window,window.lastInput().delta);
 };
 if(argc>1&&std::string_view(argv[1])=="--self-test"){
  using g::testing::expect;
  auto step=[&](float x,float y=.0f,g::Pointer edge=g::Pointer::move,int key=-1){
   g::testing::step(window,{key,edge,x,y,1.f/60.f});afterFrame();
  };
  auto frames=[&](int n,float x,float y){for(int i=0;i<n;i++)step(x,y);};
  auto click=[&](float x,float y){
   step(x,y,g::Pointer::press);step(x,y,g::Pointer::release);
  };
  frames(3,135,161);click(135,161);
  expect(itemClicks==0&&sidebar.progress()==0,"Hidden sidebar must never activate");
  frames(3,35,161);
  expect(sidebar.progress()>0&&sidebar.progress()<1,"Hover reveal eases from closed");
  frames(20,35,161);
  expect(sidebar.progress()==1,"Rail hover fully reveals");
  frames(20,125,161);
  expect(sidebar.progress()==1,"Pointer over content keeps the bar open");
  click(135,161);
  expect(itemClicks==1&&window.caption(status)=="Timeline","Visible button activates through GPU");
  frames(6,450,310);
  expect(sidebar.progress()==1,"Brief pointer exit honors the delay");
  frames(9,450,310);
  expect(sidebar.progress()>0&&sidebar.progress()<1,"Long exit starts smooth dismissal");
  auto before=sidebar.progress();
  frames(2,35,160);
  expect(sidebar.progress()>before&&sidebar.progress()<=1,"Entering mid-close reverses smoothly");
  frames(35,450,310);
  expect(sidebar.progress()==0,"Sidebar reaches closed state");
  window.setReducedMotion(true);
  frames(1,35,160);
  expect(sidebar.progress()==1,"Reduced motion reveals instantly");
  frames(1,650,50);
  expect(window.requestFocus(sidebar.trigger()),"Keyboard can focus rail");
  step(650,50,g::Pointer::move,102);
  expect(sidebar.pinned(),"Keyboard activation pins the panel");
  frames(35,650,50);
  expect(sidebar.progress()==1,"Pinned panel stays open off pointer");
  step(650,50,g::Pointer::move,103);
  expect(!sidebar.pinned()&&sidebar.progress()==0,"Escape dismisses instantly in reduced motion");
  std::cout<<"PASS: rail hover, slide, guarded hits, delay, reversal, keyboard pin and reduced motion\n";
  return 0;
 }
 while(!window.closed())if(window.frame())afterFrame();
 return 0;
}catch(const std::exception& e){std::cerr<<"SpatialSidebar: "<<e.what()<<'\n';return 1;}
~~~

<a id="program-spatialworkbench"></a>

#### SpatialWorkbench

Shared scene in multiple orthographic lenses, pinned controls and cutaway instead of two duplicate scenes.

Source: examples/workbench.cpp. Build target: SpatialWorkbench. Output: bin/workbench.

~~~cpp
#include "SpatialUI/Tensor/Layout.hpp"
#include "SpatialUI/Tensor/Recipes.hpp"
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
static void tintLayer(Element& a,std::array<float,3> c){
 set(a,field::red,c[0]);set(a,field::green,c[1]);set(a,field::blue,c[2]);set(a,field::tint,.78f);
}
int main(int argc,char** argv){
 try{
  bool validate=false,reduced=false,split=false,zoom=false,trace=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;i++){
   std::string a=argv[i];
   if(a=="--validate")validate=true;else if(a=="--reduce-motion")reduced=true;
   else if(a=="--split")split=true;
   else if(a=="--trace-actions")trace=true;else if(a=="--zoom")zoom=true;
   else if(a=="--frames"&&i+1<argc){frames=std::stoi(argv[++i]);if(frames<1)throw std::runtime_error("Positive frames required");}
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"Layer Workbench: 1 Focus shelf, 2 Cutaway, 3 Zoom, 4 Split, 5 Arrangement, U Cycle order. Drag layers.\n";return 0;}
   else throw std::invalid_argument("Unknown or incomplete option: "+a);
  }
  if(!capture.empty()&&!frames)throw std::invalid_argument("--capture requires --frames");
  Scene ui({1,reduced,{}});auto background=R::panel({430,336,546,430,-132});
  ui.add(background);
  auto header=R::label({326,113,316,48,22},ui.text("Layer Workbench"),30,Align::left);set(header,field::pinned,1);ui.add(header);
  auto tag=R::label({326,148,316,41,22},ui.text("ONE SCENE / TWO CAMERAS"),13,Align::left);set(tag,field::pinned,1);ui.add(tag);
  Id ids[3];
  const std::array<std::array<float,3>,3> colors{{{.29f,.66f,1.f},{.29f,.95f,.73f},{.99f,.54f,.50f}}};
  const std::array<const char*,3> captions{"01 Background","02 Midground","03 Foreground"};
  for(int i=0;i<3;i++){
   auto layer=R::button({332.f+94.f*i,302.f+49.f*i,287.f,101,-60.f+61.f*i},ui.text(captions[i]),101+i,Material::accent);
   tintLayer(layer,colors[i]);set(layer,field::group,float(i+1));set(layer,field::yaw,.13f-.11f*i);
   set(layer,field::roll,-.05f+i*.07f);set(layer,field::fontSize,23);set(layer,field::draggable,1);
   set(layer,field::dragPlane,float(DragPlane::xy));set(layer,field::pressDepth,0);
   ids[i]=ui.add(layer);
   auto detail=R::label({0,-18,220,27,-59.f+61.f*i},ui.text(i==0?"Depth -60":i==1?"Depth +1":"Depth +62"),13);
   layout::relate(detail,ids[i],Anchor::center,Anchor::start);set(detail,field::minZoom,1.2f);
   set(detail,field::group,float(i+1));ui.add(detail);
  }
  auto panel=R::panel({0,-87,650,115,40});set(panel,field::pinned,1);set(panel,field::anchorX,float(Anchor::center));
  set(panel,field::anchorY,float(Anchor::end));set(panel,field::fitX,.88f);set(panel,field::inset,16);
  const Id bar=ui.add(panel);
  const std::array<const char*,5> labels{"1  Shelf","2  Cutaway","3  Zoom","4  Dual view","5  Arrange"};
  for(int i=0;i<5;i++){
   auto button=R::button({0,-13,90,37,44},ui.text(labels[i]),1+i);
   set(button,field::pinned,1);set(button,field::retainFocus,1);set(button,field::fontSize,15);
   set(button,field::shortcut,float(110+i));set(button,field::radius,9);
   layout::slot(button,bar,Layout::row,unsigned(i),5,1,8,0,14,1,.53f);
   ui.add(button);
  }
  const Text status=ui.text("Drag a layer. U cycles overlap.");
  auto line=R::label({0,37,390,18,46},status,14);set(line,field::pinned,1);layout::relate(line,bar,Anchor::center,Anchor::center);
  ui.add(line);
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Layer Workbench","tensor",{},validate,false},std::move(ui));
  w.select(ids[2]);bool shelf=false,cut=false,arranged=false;Id grabbed=0;float x0=0,y0=0;
  auto view=[&](){
   Views v;v.primary=Camera{0,0,zoom?1.31f:1.f};
   if(split)v.secondary=Camera{.50f,-.19f,zoom?1.22f:1.f};
   if(cut){v.first.maximum=12;v.second.maximum=12;}
   w.setViews(v);
  };view();
  auto updateShelf=[&](){w.setFocusShelf(shelf?std::optional<Shelf>(Shelf{uint32_t(get(w.authored(w.selected()),field::group)),118,.45f,13}):std::nullopt);};
  const std::array<FieldEdit,6> home{{{ids[0],field::y,302},{ids[1],field::y,351},{ids[2],field::y,400},
                                   {ids[0],field::roll,-.05f},{ids[1],field::roll,.02f},{ids[2],field::roll,.09f}}};
  const std::array<FieldEdit,6> arrayed{{{ids[0],field::y,238},{ids[1],field::y,347},{ids[2],field::y,456},
                                      {ids[0],field::roll,0},{ids[1],field::roll,0},{ids[2],field::roll,0}}};
  w.defineArrangement("stack",home);w.defineArrangement("compare",arrayed);
  for(int n=0;!w.closed()&&(!frames||n<frames);){
   if(!w.frame({},n+1==frames?capture:std::filesystem::path{}))continue;
   ++n;
   if(auto earlier=w.takeCycle()){
    if(get(w.authored(earlier),field::group)>0){w.select(earlier);updateShelf();w.setCaption(status,"Selected another layer under pointer.");}
   }
   if(auto a=w.takeAction()){
    if(a->code==1){shelf=!shelf;updateShelf();w.setCaption(status,shelf?"Selected group moved to focus shelf.":"Focus shelf cleared.");}
    else if(a->code==2){cut=!cut;view();w.setCaption(status,cut?"Cutaway clips world Z above 12.":"Cutaway disabled.");}
    else if(a->code==3){zoom=!zoom;view();w.setCaption(status,zoom?"Zoom reveals depth labels.":"Zoom reset.");}
    else if(a->code==4){split=!split;view();w.setCaption(status,split?"Both cameras share one scene.":"Single camera.");}
    else if(a->code==5){arranged=!arranged;w.playArrangement(arranged?"compare":"stack",7);w.setCaption(status,"Retarget now by pressing 5 again.");}
    else if(a->code>=101&&a->code<=103){w.select(a->tensor);updateShelf();}
   }
   const auto p=w.pointer();const Id source=p.active?p.active:p.released;
   if(source&&get(w.authored(source),field::group)>0){
    auto e=w.authored(source);
    if(grabbed!=source){grabbed=source;x0=get(e,field::x);y0=get(e,field::y);}
    if(p.dragging){
     const float x=std::clamp(x0+p.dx,178.f,682.f),y=std::clamp(y0+p.dy,205.f,514.f);
     if(std::abs(x-get(e,field::x))+std::abs(y-get(e,field::y))>.04f){
      set(e,field::x,x);set(e,field::y,y);w.write(source,e);
     }
    }
   }
   if(!p.active)grabbed=0;
  }
  if(trace)std::cout<<"Workbench split="<<split<<" zoom="<<zoom<<" cut="<<cut<<" shelf="<<shelf
                   <<" arrangement="<<(arranged?"compare":"stack")<<" selection="<<w.selected()<<'\n';
  if(w.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialWorkbench: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialstudio"></a>

#### SpatialStudio

Semantic groups, Inspector and state/replay instrumentation. Use --inspect and optionally --inspect-report FILE.

Source: examples/studio.cpp. Build target: SpatialStudio. Output: bin/studio.

~~~cpp
#include "SpatialUI/Tensor/Accessibility.hpp"
#include "SpatialUI/Tensor/Controls.hpp"
#include "SpatialUI/Tensor/Inspector.hpp"
#include "SpatialUI/Tensor/Replay.hpp"
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <utility>
using namespace spatialui::tensor;
namespace R=spatialui::tensor::recipe;
namespace G=spatialui::glass;
namespace C=spatialui::tensor::controls;
static Id caption(Scene& ui,R::Bounds b,std::string_view t,float font,bool pin=false){
 auto label=R::label(b,ui.text(t),font,Align::left);set(label,field::pinned,float(pin));return ui.add(label);
}
int main(int argc,char** argv){
 try{
  bool a11y=false,validate=false,flat=false,motion=false,trace=false,replayOnly=false,showInspector=false;
  int frames=0;std::filesystem::path capture,record,replay,inspectReport;
  for(int i=1;i<argc;i++){
   std::string a=argv[i];
   if(a=="--accessibility")a11y=true;
   else if(a=="--validate")validate=true;
   else if(a=="--flat")flat=true;
   else if(a=="--reduce-motion")motion=true;
   else if(a=="--trace-actions")trace=true;
   else if(a=="--inspect")showInspector=true;
   else if(a=="--inspect-report"&&i+1<argc){showInspector=true;inspectReport=argv[++i];}
   else if(a=="--record"&&i+1<argc)record=argv[++i];
   else if(a=="--replay"&&i+1<argc){replay=argv[++i];replayOnly=true;}
   else if(a=="--frames"&&i+1<argc){frames=std::stoi(argv[++i]);if(frames<1)throw std::runtime_error("Positive frame limit required");}
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"SpatialStudio [--accessibility] [--flat] [--reduce-motion] [--record file | --replay file]\n1 Fan/restore, 2 Material, 3 Flat, 4 Motion, 5 Menu, 6 Inspect, 7 Edit, 8 Next inspector row. --inspect starts with the inspector open; --inspect-report FILE dumps a snapshot on exit.\n";return 0;}
   else throw std::invalid_argument("Unknown or incomplete option: "+a);
  }
  if(!record.empty()&&!replay.empty())throw std::invalid_argument("Cannot record and replay simultaneously");
  if(!capture.empty()&&!frames)throw std::invalid_argument("Capture needs --frames");
  Scene scene({1,motion,{}});
  scene.add(R::panel({430,362,744,583,-114}));
  caption(scene,{266,118,282,46,10},"SpatialUI Studio",31,true);
  caption(scene,{270,156,289,36,10},"TENSOR TOOLS / RELEASE 0.8",12,true);
  constexpr unsigned panelRows=6;
  std::array<Id,panelRows+1> inspectIds{};std::array<Text,panelRows> inspectText{};
  auto inspectPanel=R::panel({560,506,435,116,108},Material::opaque);
  set(inspectPanel,field::pinned,1);set(inspectPanel,field::opacity,0);
  inspectIds[0]=scene.add(inspectPanel);
  for(unsigned i=0;i<panelRows;++i){
   inspectText[i]=scene.text("");
   auto line=R::label({557,462.f+17.f*i,411,16,110},inspectText[i],i?11:13,Align::left);
   set(line,field::pinned,1);set(line,field::opacity,0);inspectIds[i+1]=scene.add(line);
  }
  const std::array<C::Item,3> folders{{{"Layer tree",111,0},{"Color layer",112,1},{"Text layer",113,1}}};
  auto tree=C::list(scene,{208,314,202,162,14},folders,Role::tree,12,true);
  const std::array<C::Item,2> listItems{{{"Aurora palette",121,0},{"High contrast",122,0}}};
  auto list=C::list(scene,{208,463,202,103,14},listItems,Role::list,13,true);(void)list;
  const std::array<C::Item,2> menuItems{{{"About this scene",141,0},{"Close menu",142,0}}};
  auto menu=C::list(scene,{634,502,232,98,180},menuItems,Role::menu,14,true);
  const std::array<C::Item,1> ok{{{"Close dialog",151,0}}};
  auto dialog=C::dialog(scene,{452,355,382,222,300},"SpatialUI / Unicode studio",ok,15);
  const auto entry=R::textField(scene,{552,218,425,48,49},"SpatialUI • বাংলা • العربية • שלום",70);
  Id text=scene.add(entry);
  caption(scene,{554,183,427,26,16},"Unicode editor  /  Shift-arrow selects",13);
  const Text first=scene.text("Aurora / layer 01"),second=scene.text("Paper / layer 02"),third=scene.text("Outline / layer 03");
  std::array<Id,3> cards{};
  for(int i=0;i<3;i++){
   auto card=R::button({525.f+float(i)*20,318.f+float(i)*45,344,58,29.f+i*15.f},i==0?first:i==1?second:third,201+i,
       i==0?Material::glass:i==1?Material::opaque:Material::outline);
   set(card,field::fontSize,20);set(card,field::roll,-.07f+i*.065f);set(card,field::group,21+i);
   cards[i]=scene.add(card);
  }
  // Children stay in the same pinned space as their parent.
  auto bar=recipe::panel({430,603,695,75,105},Material::opaque);set(bar,field::pinned,1);Id topbar=scene.add(bar);
  // Use ordinary tensors for all commands.
  const std::array<const char*,8> commands{"1 Fan","2 Style","3 Flat","4 Motion","5 Menu","6 Inspect","7 Edit","8 Row"};
  for(unsigned i=0;i<commands.size();i++){
   auto b=R::button({0,0,86,41,106},scene.text(commands[i]),1+i);
   set(b,field::pinned,1);set(b,field::shortcut,float(110+i));set(b,field::retainFocus,1);
   set(b,field::fontSize,14);layout::slot(b,topbar,Layout::row,i,unsigned(commands.size()),1,7,0,8,1,.68f);
   scene.add(b);
  }
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Studio","tensor",{},validate,false},std::move(scene));
  w.setFlat(flat);w.setReducedMotion(motion);
  w.setViews(Views{Camera{.12f,-.055f,1.f}});
  C::show(w,menu,false);C::show(w,dialog,false);
  w.select(cards.front());
  Tape tape;if(!record.empty())w.recordTo(&tape);
  if(replayOnly){Tape::load(replay).play(w);std::cout<<"Replay complete\n";if(!frames)frames=1;}
  std::unique_ptr<Accessibility> bridge;
  if(a11y)bridge=std::make_unique<Accessibility>(w,"SpatialUI Studio");
  const std::array<FieldEdit,3> base{{{cards[0],field::x,525},{cards[1],field::x,545},{cards[2],field::x,565}}};
  const std::array<FieldEdit,3> fan{{{cards[0],field::x,493},{cards[1],field::x,566},{cards[2],field::x,637}}};
  w.defineArrangement("stack",base);w.defineArrangement("fan",fan);
  bool fann=false,showMenu=false,treeExpanded=true,announced=false,inspecting=showInspector;int style=0;unsigned inspectRow=0;
  auto showInspection=[&](bool visible){
   std::array<Edit,panelRows+1> edits{};
   for(unsigned i=0;i<edits.size();++i){
    auto id=inspectIds[i];auto e=w.authored(id);
    set(e,field::opacity,visible?1.f:0.f);edits[i]={id,e};
   }
   w.apply(edits);
  };
  if(inspecting)showInspection(true);
  uint32_t lastAction=0;
  for(int n=0;!w.closed()&&(!frames||n<frames);){
   if(bridge){
    bridge->pump();
    if(bridge->connected()&&!announced){std::cout<<"AT-SPI "<<bridge->busName()<<" ready"<<std::endl;announced=true;}
   }
   if(!w.frame({},n+1==frames?capture:std::filesystem::path{}))continue;
   ++n;
   if(replayOnly)continue;
   if(auto event=w.takeAction()){
    const auto a=event->code;lastAction=a;
    if(a==1){fann=!fann;w.playChoreography(fann?"fan":"stack",{.12f,.45f});}
    else if(a==2||a==121||a==122){
     constexpr std::array<Material,5> styles{Material::glass,Material::neutral,Material::opaque,Material::outline,Material::highContrast};
     style=a==122?4:a==121?0:(style+1)%int(styles.size());
     Id id=w.selected();if(id){auto e=w.authored(id);set(e,field::material,float(styles[style]));w.write(id,e);}
    }else if(a==3){flat=!flat;w.setFlat(flat);}
    else if(a==4){motion=!motion;w.setReducedMotion(motion);}
    else if(a==5||a==142){showMenu=!showMenu;C::show(w,menu,showMenu);}
    else if(a==6){inspecting=!inspecting;showInspection(inspecting);}
    else if(a==8){inspectRow=(inspectRow+1)%inspectionRows.size();}
    else if(a==7||a==70){w.beginEdit(text);}
    else if(a==111){treeExpanded=!treeExpanded;C::showRow(w,tree.ids[2],treeExpanded);C::showRow(w,tree.ids[3],treeExpanded);}
    else if(a==112||a==113){w.select(cards[a==112?0:2]);}
    else if(a==141){showMenu=false;C::show(w,menu,false);C::show(w,dialog,true,true);}
    else if(a==151){C::show(w,dialog,false,true);}
    else if(a>=201&&a<=203)w.select(event->tensor);
   }
   if(inspecting&&w.selected()){
    const auto info=inspect(w,w.selected());
    const auto& q=info.resolved;const auto& p=info.pick;const auto& r=info.resources;
    auto line=[&](unsigned i,const char* format,auto... args){
     char msg[256];std::snprintf(msg,sizeof(msg),format,args...);
     if(w.caption(inspectText[i])!=msg)w.setCaption(inspectText[i],msg);
    };
    line(0,"TENSOR %u   |   SELECTION %u   |   FOCUS %u",info.tensor,info.selected,info.focused);
    line(1,"Resolved  %.1f, %.1f, %.1f  /  %.1f x %.1f  /  material %u",q.x,q.y,q.z,q.width,q.height,unsigned(get(info.authored,field::material)));
    const auto authored=[&](unsigned i){return double(info.authored.at(Row(inspectRow),i));};
    const auto row=inspectionRows[inspectRow];
    line(2,"%.*s  %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g",int(row.size()),row.data(),
         authored(0),authored(1),authored(2),authored(3),authored(4),authored(5),authored(6),authored(7));
    line(3,"%s   |   hit %u, front %u, %u surfaces",info.pointerExplanation.c_str(),p.winner,p.frontSurface,p.candidates);
    line(4,"CPU frame %.2f ms   |   interval %.2f ms   |   %u x %u",r.runtime.cpuFrameMs,r.runtime.intervalMs,r.runtime.width,r.runtime.height);
    const auto bytes=r.runtime.sceneBytes+r.runtime.fontBytes+r.runtime.viewportBytes+r.runtime.captureBytes;
    line(5,"%zu/%zu tensors  |  %zu captions  |  %.2f MiB Vulkan buffers",r.elements,Scene::maxElements,r.captions,double(bytes)/1048576.);
   }
  }
  if(!inspectReport.empty()){
   std::ofstream out(inspectReport);out<<inspectionReport(inspect(w,w.selected()));
   if(!out)throw std::runtime_error("Cannot write inspector report");
  }
  w.recordTo(nullptr);if(!record.empty())tape.save(record);
  if(trace)std::cout<<"Studio action="<<lastAction<<" flat="<<flat<<" motion="<<motion<<" fan="<<fann<<" caption="<<w.caption(Text(get(entry,field::caption)))<<'\n';
  if(w.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialStudio: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialshelflab"></a>

#### SpatialShelfLab

Working/reference/alternate/archive navigation and side-by-side compare, keeping IDs stable.

Source: examples/shelf_lab.cpp. Build target: SpatialShelfLab. Output: bin/shelf.

~~~cpp
#include "SpatialUI/Tensor/BackShelf.hpp"
#include "SpatialUI/Tensor/Recipes.hpp"
#include <iostream>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
int main(int argc,char** argv){
 try{
  bool flat=false,reduced=false,validate=false,initialCompare=false,side=true,trace=false;
  std::filesystem::path capture;int frames=0;
  for(int i=1;i<argc;i++){
   std::string_view arg=argv[i];
   if(arg=="--validate")validate=true;
   else if(arg=="--flat")flat=true;
   else if(arg=="--reduce-motion")reduced=true;
   else if(arg=="--compare")initialCompare=true;
   else if(arg=="--trace-actions")trace=true;
   else if(arg=="--frames"&&i+1<argc)frames=std::stoi(argv[++i]);
   else if(arg=="--capture"&&i+1<argc)capture=argv[++i];
   else if(arg=="--help"){
    std::cout<<"SpatialShelfLab [--compare] [--flat] [--reduce-motion] [--frames N --capture file.ppm]\n"
               "1 newer, 2 older, 3 compare to current cut, 4 restack, 5 depth camera.\n";
    return 0;
   }else throw std::invalid_argument("Unknown or incomplete option");
  }
  if(frames<0||(!capture.empty()&&frames<=0))throw std::invalid_argument("Capture requires a positive frame count");
  Scene scene({1,reduced,{}});
  auto pinned=[&](Element e){set(e,field::pinned,1);return scene.add(e);};
  pinned(R::panel({430,353,704,364,-580},Material::outline));
  pinned(R::label({430,119,660,45,15},scene.text("EDIT SUITE  /  BACK SHELF"),31,Align::left));
  pinned(R::label({430,159,660,30,15},scene.text("Scene 04  /  Riverside  /  alternate cut review"),17,Align::left));
  const Text state=scene.text("Resting stack  /  newest in front");
  pinned(R::label({430,549,660,33,15},state,17,Align::left));
  const std::array<const char*,5> takes{"Working cut","Reference take","Alt 02  /  wide","Alt 01  /  close","Archive  /  assembly"};
  const std::array<std::array<float,3>,5> colors{{{.13f,.51f,.50f},{.24f,.42f,.54f},{.70f,.37f,.26f},{.53f,.32f,.49f},{.38f,.32f,.59f}}};
  std::array<BackShelfEntry,5> entries{};
  for(int i=0;i<5;i++){
   auto card=R::button({345.f+i*36,329.f+i*30,297,98,0},scene.text(takes[i]),100+i,Material::opaque);
   set(card,field::red,colors[i][0]);set(card,field::green,colors[i][1]);set(card,field::blue,colors[i][2]);set(card,field::tint,.72f);
   set(card,field::fontSize,22);set(card,field::response,17);set(card,field::retainFocus,1);
   entries[i]={scene.add(card),i==0?BackShelfTier::working:i==1?BackShelfTier::reference:i==4?BackShelfTier::archive:BackShelfTier::alternate,uint32_t(i)};
  }
  const std::array<const char*,5> commands{"1 Newer","2 Older","3 Compare","4 Restack","5 Depth view"};
  for(int i=0;i<5;i++){
   auto command=R::button({156.f+137*i,603,128,46,15},scene.text(commands[i]),1+i,Material::neutral);
   set(command,field::shortcut,110+i);set(command,field::fontSize,15);set(command,field::retainFocus,1);
   pinned(command);
  }
  Window window({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Back Shelf","tensor",{},validate,false},std::move(scene));
  window.setFlat(flat);
  auto applyView=[&]{window.setViews(Views{side?Camera{-.12f,.065f,1}:Camera{}});};
  applyView();
  BackShelf shelf(window,entries,BackShelfOptions{.response=18.f,.compareLeft=260.f,.compareRight=600.f,
              .compareY=276.f,.revealX=430.f,.revealY=327.f});
  const Id working=entries.front().id;
  Id target=entries[2].id;
  auto description=[&](Id id){for(std::size_t i=0;i<entries.size();i++)if(entries[i].id==id)return takes[i];return "Take";};
  auto showComparison=[&]{
   if(target==working)target=entries[1].id;
   shelf.compare(working,target);
   window.setCaption(state,std::string("COMPARE  /  Working cut vs ") + description(target));
   window.select(target);
  };
  if(initialCompare)showComparison();
  for(int n=0;!window.closed()&&(!frames||n<frames);){
   if(!window.frame({},frames&&n==frames-1?capture:std::filesystem::path{}))continue;
   ++n;
   if(auto action=window.takeAction()){
    switch(action->code){
     case 1:case 2:
      target=shelf.scrub(action->code==1?-1:1);window.select(target);
      window.setCaption(state,std::string("REVEALED  /  ")+description(target));break;
     case 3:showComparison();break;
     case 4:shelf.reset();window.select(0);window.setCaption(state,"Resting stack  /  newest in front");break;
     case 5:side=!side;applyView();break;
     default:
      if(action->code>=100&&action->code<105){
       target=action->tensor;shelf.reveal(target);window.select(target);
       window.setCaption(state,std::string("REVEALED  /  ")+description(target));
      }
    }
    if(trace)std::cout<<"Back Shelf action "<<action->code<<" / "<<window.caption(state)<<std::endl;
   }
  }
  return window.validationErrors()?1:0;
 }catch(const std::exception& e){std::cerr<<"SpatialShelfLab: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialpalettelab"></a>

#### SpatialPaletteLab

OKLab swatch volume, thin lightness slice, reusable field and live preview.

Source: examples/palette_lab.cpp. Build target: SpatialPaletteLab. Output: bin/palette.

~~~cpp
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include <cstdio>
#include <iostream>

using namespace spatialui::tensor;
namespace R=spatialui::tensor::recipe;
namespace K=spatialui::tensor::color;
namespace G=spatialui::glass;

static float uiX=677;
static std::string hex(K::RGB c){
 char buf[8];std::snprintf(buf,sizeof(buf),"#%02X%02X%02X",unsigned(std::lround(c.r*255)),unsigned(std::lround(c.g*255)),unsigned(std::lround(c.b*255)));return buf;
}
int main(int argc,char** argv){
 try{
  int frames=0;bool validate=false,trace=false,flat=false,motion=false;
  std::filesystem::path capture;
  for(int i=1;i<argc;i++){
   const std::string a=argv[i];
   if(a=="--validate")validate=true;
   else if(a=="--flat")flat=true;
   else if(a=="--reduce-motion")motion=true;
   else if(a=="--trace")trace=true;
   else if(a=="--frames"&&i+1<argc)frames=std::stoi(argv[++i]);
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"Palette Lab: 1 toggles slice, 2/3 selects lighter/darker layers, 4 pins current swatch, 5 clears pins, 6 rotates, 7 toggles motion. Drag a swatch, or use Tab and Enter. Click a pin to use it as the preview background. Ctrl+Q quits.\n";return 0;}
   else throw std::invalid_argument("Unknown option: "+a);
  }
  if(frames<0||(!capture.empty()&&!frames))throw std::invalid_argument("Expected positive frame count for capture");
  Scene scene({1,motion,{},false});
  auto pin=[&](Element e){set(e,field::pinned,1);return scene.add(e);};
  auto label=[&](float x,float y,float w,std::string_view t,float size,Align align=Align::left){
   auto text=scene.text(t);return std::pair{pin(R::label({x,y,w,size+13,85},text,size,align)),text};
  };
  label(279,77,420,"Palette Lab",36);
  label(280,119,422,"SPATIALUI   /   OKLAB COLOR VOLUME",13);
  auto viewName=label(282,158,423,"VOLUME   /   LIGHTNESS ON Z",16);
  label(289,556,432,"X: green to red  /  Y: blue to yellow",14);
  label(289,582,432,"Drag a swatch to move it. Scroll or press 2 / 3 for layers.",12);
  auto coords=label(280,611,422,"",13);
  auto side=R::panel({uiX,354,294,483,38},Material::opaque);set(side,field::radius,22);pin(side);
  label(uiX,143,242,"Live palette preview",21);
  label(uiX,173,242,"ACTIVE SWATCH  /  PINNED BACKGROUND",10);
  auto preview=pin(R::panel({uiX,251,244,127,62},Material::solidColor));
  auto text=R::label({uiX,234,211,43,91},scene.text("Aa  Sample title"),24,Align::left);set(text,field::tint,1);auto textId=pin(text);
  auto body=R::label({uiX,270,211,30,91},scene.text("Readable text uses both color and labels."),12,Align::left);set(body,field::tint,1);auto bodyId=pin(body);
  auto ratio=label(uiX,332,244,"",15);
  auto info=label(uiX,365,244,"",12);
  label(uiX,404,244,"PINNED  /  CLICK TO TRY AS BACKGROUND",10);
  std::array<Id,3> pinIds{};
  std::array<Text,3> pinText{};
  for(unsigned i=0;i<3;++i){
   pinText[i]=scene.text("Empty");
   auto chip=R::button({599.f+78*i,444,72,43,88},pinText[i],320+i,Material::opaque);set(chip,field::fontSize,11);set(chip,field::radius,7);pinIds[i]=pin(chip);
  }
  label(uiX,490,244,"FIELD ON A SURFACE  /  GENERATED DATA",10);
  K::Field pulse{K::Axis::time,{{0,{.096f,.28f,.42f}},{.54f,{.2f,.72f,.66f}},{1,{.92f,.68f,.38f}}},0,5,0,K::Repeat::mirror};
  const auto pulseId=scene.colorField(pulse);
  const auto gradientId=scene.colorField({K::Axis::surfaceU,{{0,{.1f,.2f,.3f}},{1,{.16f,.52f,.73f}}}});
  K::Field gradient{K::Axis::surfaceU,{{0,{.1f,.2f,.3f}},{1,{.16f,.52f,.73f}}}};
  auto data=R::panel({uiX,522,244,32,82},Material::opaque);set(data,field::radius,7);K::bind(data,gradientId);pin(data);
  auto timed=R::panel({uiX,564,244,34,82},Material::opaque);set(timed,field::radius,7);K::bind(timed,pulseId);
  set(timed,field::caption,float(scene.text("Time field   /   7 freezes motion")));set(timed,field::fontSize,11);pin(timed);
  const std::array<std::string_view,7> actions{"1  Volume/Slice","2  Darker","3  Lighter","4  Pin swatch","5  Clear pins","6  Turn volume","7  Motion"};
  for(unsigned i=0;i<actions.size();++i){
   auto button=R::button({132.f+i*99,661,92,37,112},scene.text(actions[i]),1+i,Material::neutral);
   set(button,field::fontSize,11);set(button,field::shortcut,float(110+i));set(button,field::retainFocus,1);set(button,field::radius,9);pin(button);
  }
  std::array<K::Lab,27> points;
  const std::array<float,3> levels{.34f,.58f,.82f};
  for(unsigned l=0;l<3;++l)for(unsigned y=0;y<3;++y)for(unsigned x=0;x<3;++x)
   points[l*9+y*3+x]={levels[l],(float(x)-1)*.125f,(1-float(y))*.112f};
  K::Volume volume(scene,{287,355,0,265,820,65,42},points);
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Palette Lab","tensor",{},validate,false},std::move(scene));
  std::array<std::optional<K::RGB>,3> saved{};
  std::size_t next=0,bgSlot=0;
  auto selected=volume.entries()[13].id;
  w.select(selected);
  int layer=1,spin=0;Id captured=0;
  K::Lab dragBase{};
  bool refresh=true;
  auto view=[&]{
   const std::array<Camera,3> cameras{{{.61f,-.37f,1},{-.56f,-.28f,1},{.35f,.44f,1}}};
   w.setFlat(flat);
   Views views{cameras[spin]};if(flat){float q=levels[layer];views.first=volume.slab(q-.07f,q+.07f);}
   w.setViews(views);
   char b[60];std::snprintf(b,sizeof(b),"%s   /   L = %.2f%s",flat?"FLAT SLICE":"VOLUME",double(levels[layer]),flat?"":"  (SLICE READY)");
   w.setCaption(viewName.second,b);
  };
  auto hideOrShow=[&]{
   const auto s=volume.value(selected);
   const K::RGB background=saved[bgSlot].value_or(K::RGB{.065f,.09f,.13f});
   auto e=w.authored(preview);K::paint(e,background);w.write(preview,e);
   std::array<Edit,2> edits{};
   unsigned i=0;
   for(Id id:{textId,bodyId}){auto label=w.authored(id);set(label,field::red,s.rgb.r);set(label,field::green,s.rgb.g);set(label,field::blue,s.rgb.b);edits[i++]={id,label};}
   w.apply(edits);
   float r=K::contrast(s.rgb,background);
   char buf[100];std::snprintf(buf,sizeof(buf),"%.2f : 1   /   %s",double(r),r>=4.5f?"PASS NORMAL TEXT":r>=3.f?"LARGE TEXT ONLY":"LOW CONTRAST");
   w.setCaption(ratio.second,buf);
   w.setCaption(info.second,hex(s.rgb)+" on "+hex(background));
   std::snprintf(buf,sizeof(buf),"a %+.2f    b %+.2f     L %.2f     %s",double(s.requested.a),double(s.requested.b),double(s.requested.L),s.mapped?"CHROMA MAPPED":"IN sRGB GAMUT");
   w.setCaption(coords.second,buf);
   gradient.stops={{0,background},{.3f,s.rgb},{.52f,background},{.66f,s.rgb},{1,background}};
   w.setColorField(gradientId,gradient);
   for(unsigned i=0;i<saved.size();++i){
    auto chip=w.authored(pinIds[i]);
    if(saved[i])K::paint(chip,*saved[i]);else set(chip,field::material,float(Material::opaque));
    w.write(pinIds[i],chip);w.setCaption(pinText[i],saved[i]?hex(*saved[i]):"Empty");
   }
   refresh=false;
  };
  auto stepLayer=[&](int d){
   layer=std::clamp(layer+d,0,2);
   if(flat){
    auto current=volume.value(selected).requested;
    if(std::abs(current.L-levels[layer])>.02f){
     auto all=volume.entries();
     Id best=all[layer*9+4].id;float minimum=100;
     for(const auto c:all)if(std::abs(c.color.L-levels[layer])<.02f){
      auto x=c.color.a-current.a,y=c.color.b-current.b;float h=x*x+y*y;
      if(h<minimum){minimum=h;best=c.id;}
     }
     selected=best;w.select(selected);refresh=true;
    }
   }
   view();
  };
  view();hideOrShow();
  for(int i=0;!w.closed()&&(!frames||i<frames);){
   if(!w.frame({},i+1==frames?capture:std::filesystem::path{}))continue;
   ++i;
   if(auto a=w.takeAction()){
    if(a->code==1){flat=!flat;stepLayer(0);}
    else if(a->code==2||a->code==3)stepLayer(a->code==2?-1:1);
    else if(a->code==4){saved[next]=volume.value(selected).rgb;bgSlot=next;next=(next+1)%saved.size();refresh=true;}
    else if(a->code==5){saved={};next=bgSlot=0;refresh=true;}
    else if(a->code==6){spin=(spin+1)%3;flat=false;view();}
    else if(a->code==7){motion=!motion;w.setReducedMotion(motion);}
    else if(a->code>=320&&a->code<323&&saved[a->code-320]){bgSlot=a->code-320;refresh=true;}
    else if(volume.has(a->tensor)){
     selected=a->tensor;w.select(selected);refresh=true;
     auto points=volume.value(selected).requested;
     for(int j=0;j<3;++j)if(std::abs(points.L-levels[j])<.02f)layer=j;
     view();
    }
   }
   const auto input=w.lastInput();
   if(input.scrollY!=0&&input.x<500&&input.y>177&&input.y<548){flat=true;stepLayer(input.scrollY>0?1:-1);}
   auto pointer=w.pointer();Id source=pointer.active?pointer.active:pointer.released;
   if(volume.has(source)){
    if(captured!=source){captured=source;dragBase=volume.value(source).requested;}
    if(pointer.dragging){
     auto newLab=volume.drag(dragBase,pointer);
     auto old=volume.value(source).requested;
     if(std::abs(newLab.a-old.a)+std::abs(newLab.b-old.b)>.0004f){
      volume.move(w,source,newLab);selected=source;w.select(selected);refresh=true;
     }
    }
   }
   if(!pointer.active)captured=0;
   if(refresh)hideOrShow();
  }
  if(trace)std::cout<<"palette "<<hex(volume.value(selected).rgb)<<" layer="<<layer<<" flat="<<flat<<" pins="<<bool(saved[0])+bool(saved[1])+bool(saved[2])<<" preview="<<w.caption(ratio.second)<<"\n";
  return w.validationErrors()?1:0;
 }catch(const std::exception& e){std::cerr<<"SpatialPaletteLab: "<<e.what()<<"\n";return 1;}
}
~~~

<a id="program-spatialdatalab"></a>

#### SpatialDataLab

Virtualized data model, filtering/sorting, edits, list/tree/table switching and row pools.

Source: examples/data_lab.cpp. Build target: SpatialDataLab. Output: bin/data.

~~~cpp
#include "SpatialUI/Tensor/DataView.hpp"
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace D=spatialui::tensor::data;
namespace R=spatialui::tensor::recipe;
int main(int argc,char** argv){
 try {
  bool validate=false,trace=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;++i){
   const std::string_view a(argv[i]);
   if(a=="--validate")validate=true;
   else if(a=="--trace")trace=true;
   else if(a=="--frames"&&i+1<argc)frames=std::max(1,std::atoi(argv[++i]));
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else throw std::invalid_argument("Usage: SpatialDataLab [--validate] [--trace] [--frames N --capture FILE.ppm]");
  }
  std::vector<D::Row> records;records.reserve(10000);
  const std::array<std::string,5> teams{"Art","Audio","Camera","Light","Rig"};
  for(unsigned p=0;p<100;p++){
   const auto parent=D::RowId(p*100+1);
   records.push_back({parent,0,{"Scene "+std::to_string(p+101),teams[p%teams.size()],"Group"}});
   for(unsigned t=1;t<100;t++){
    records.push_back({parent+t,parent,{"Take "+std::to_string(t+100)+" (scene "+std::to_string(p+101)+")",
          teams[(p+t)%teams.size()], t%7==0?"Review":t%3==0?"Cut":"Ready"}});
   }
  }
  auto model=std::make_shared<D::Model>(std::vector<D::Column>{{"Name",true},{"Team",true},{"Status",true}},std::move(records));
  Scene scene({2,false,{}});
  auto addText=[&](R::Bounds bounds,std::string_view t,float font){
   auto e=R::label(bounds,scene.text(t),font,Align::left);set(e,field::pinned,1);return scene.add(e);
  };
  addText({430,47,750,42,17},"SPATIALUI   /   DATA LAB",25);
  addText({430,82,750,38,17},"10,000 records • 24 reusable cell tensors • one live model",15);
  addText({430,622,750,38,17},"Click a header to sort  •  Filter rows  •  Select a cell twice to edit",14);
  addText({430,657,750,38,17},"Wheel scroll • Click row count to jump • Enter saves • Escape cancels",14);
  constexpr std::array<const char*,3> tabs{"1  Table","2  List","3  Tree"};
  std::array<Id,3> tabIds{};
  for(unsigned i=0;i<tabs.size();i++){
   auto t=R::button({120.f+i*139.f,132,126,32,18},scene.text(tabs[i]),i+21,Material::neutral);
   set(t,field::pinned,1);set(t,field::fontSize,14);set(t,field::shortcut,float(110+i));
   tabIds[i]=scene.add(t);
  }
  const auto description=scene.text("Editable columns");
  auto note=R::label({640,132,318,34,17},description,14,Align::right);set(note,field::pinned,1);scene.add(note);
  D::View view(scene,model,{D::Mode::table,{430,375,750,446,14},7,37,200,true,true});
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Data Lab","tensor",{},validate,false},std::move(scene));
  view.refresh(w);view.select(w,{1,0});
  constexpr std::array names{"Editable columns","Click rows to select records","Click + and − to expand or collapse"};
  auto markTab=[&](unsigned selected){
   for(unsigned i=0;i<tabs.size();i++){
    auto e=w.authored(tabIds[i]);set(e,field::material,float(i==selected?Material::accent:Material::neutral));w.write(tabIds[i],e);
   }
   w.setCaption(description,names[selected]);
  };
  markTab(0);
  unsigned mode=0;std::uint64_t oldRevision=model->revision();
  for(int n=0;!w.closed()&&(!frames||n<frames);){
   if(!w.frame({},n+1==frames?capture:std::filesystem::path{}))continue;
   ++n;
   if(auto ev=w.takeAction()){
    if(ev->code>=21&&ev->code<=23&&ev->tensor==tabIds[ev->code-21]){
     mode=ev->code-21;view.setMode(w,static_cast<D::Mode>(mode==0?2:mode-1));markTab(mode);
    }
    else view.handle(w,*ev);
    if(trace)std::cout<<"action="<<ev->code<<" mode="<<mode<<" row="<<view.selected().row
       <<" offset="<<view.offset()<<" rows="<<view.rowCount()<<" edit="<<view.isEditing()<<std::endl;
   }
   view.tick(w);
   if(trace&&w.lastInput().scrollY)std::cout<<"wheel position="<<view.scrollPosition()<<std::endl;
   if(trace&&oldRevision!=model->revision()){
    oldRevision=model->revision();
    if(auto* selected=model->find(view.selected().row))
     std::cout<<"commit row="<<selected->id<<" value="<<selected->cells[view.selectedColumn()]<<std::endl;
   }
  }
  if(trace)std::cout<<"settled-scroll="<<view.scrollPosition()<<std::endl;
  if(w.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialDataLab: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialdocument"></a>

#### SpatialDocument

Rich multiline editor viewport, formatting, wrapping, and recycled captions.

Source: examples/document.cpp. Build target: SpatialDocument. Output: bin/document.

~~~cpp
#include "SpatialUI/Tensor/Document.hpp"
#include "SpatialUI/Tensor/Recipes.hpp"
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace T=spatialui::tensor;
namespace R=T::recipe;
namespace G=spatialui::glass;
using namespace T;

namespace {
Id label(Scene& s,R::Bounds b,std::string_view text,float font,float tone=1){
 auto e=R::label(b,s.text(text),font,Align::left);
 set(e,field::pinned,1);set(e,field::opacity,tone);return s.add(e);
}
Id panel(Scene& s,R::Bounds b,float r=0,float g=0,float blue=0,float tint=0){
 auto e=R::panel(b,Material::opaque);set(e,field::pinned,1);set(e,field::radius,14);
 set(e,field::red,r);set(e,field::green,g);set(e,field::blue,blue);set(e,field::tint,tint);return s.add(e);
}
Id command(Scene& s,R::Bounds b,std::string_view t,unsigned code){
 auto e=R::button(b,s.text(t),code,Material::glass);
 set(e,field::pinned,1);set(e,field::retainFocus,1);set(e,field::fontSize,14);return s.add(e);
}
}

int main(int argc,char** argv){
 try{
  bool validation=false,trace=false,reduced=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;++i){
   std::string a=argv[i];
   if(a=="--validate")validation=true;
   else if(a=="--frames"&&i+1<argc)frames=std::stoi(argv[++i]);
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--trace")trace=true;
   else if(a=="--reduce-motion")reduced=true;
   else if(a=="--help"){
    std::cout<<"SpatialDocument [--validate] [--frames N --capture file.ppm]\n"
     <<"Click in the document to edit. Enter creates a new line. Scroll or Page Up/Down to browse.\n"
     <<"Ctrl+B/I/U/M styles, Ctrl+Z/Y undo/redo, Ctrl+A/C/X/V selection and clipboard.\n";
    return 0;
   }else throw std::invalid_argument("Unknown or incomplete option: "+a);
  }
  if(frames<0||(!capture.empty()&&!frames))throw std::invalid_argument("Capture requires --frames N");
  Scene s({3,reduced,{},false});
  panel(s,{430,363,765,586,0},.04f,.105f,.13f,.25f);
  label(s,{244,100,340,22,1},"SPATIALUI    /    TYPE STUDIO",12);
  label(s,{235,132,324,42,1},"The Field Journal",34);
  label(s,{596,130,418,29,1},"MULTILINE TENSOR DOCUMENT",13,.8f);
  panel(s,{439,402,684,408,3},.085f,.14f,.16f,.40f);
  label(s,{257,214,271,20,5},"01    /    WORKING DRAFT",11,.75f);
  const std::array<Id,9> constRows=[&]{
   std::array<Id,9> rows{};
   for(unsigned i=0;i<rows.size();++i){
    auto e=R::textField(s,{432,249.f+39.f*float(i),625,39,5},"",1000+i);
    set(e,field::material,float(Material::neutral));set(e,field::tint,0);
    set(e,field::pinned,1);set(e,field::radius,6);rows[i]=s.add(e);
   }
   return rows;
  }();
  command(s,{151,173,92,32,5},"Bold",1);command(s,{250,173,92,32,5},"Italic",2);
  command(s,{357,173,104,32,5},"Underline",3);command(s,{473,173,103,32,5},"Monospace",4);
  command(s,{626,173,77,32,5},"Undo",5);command(s,{711,173,77,32,5},"Redo",6);
  command(s,{712,619,75,31,5},"Narrow",7);command(s,{782,619,57,31,5},"Edit",8);
  auto stat=label(s,{362,619,512,25,5},"",13,.92f);Text token=0;
  label(s,{400,647,595,19,5},"Ctrl+B/I/U/M format   •   Ctrl+Z/Y undo/redo   •   Page keys or wheel to browse",12,.75f);
  Document doc("Observation I — The valley in low light\n"
               "Thin layers of rain move across the open ridge. The foreground is still sharp, but there is a second path behind it in the haze.\n"
               "\n"
               "বাংলা • العربية • שלום\n"
               "A single document can mix scripts, styles, and wrapping. Try selecting part of this paragraph, then choose Bold or Italic.\n"
               "\n"
               "Observation II — At the stone gate\n"
               "Three leaves catch in the glass. Beyond them, the roof almost disappears into a blue-gray sky.\n"
               "Notes: widen the frame, keep the fog, and move the light to the east.\n"
               "End of field entry.");
  auto emphasize=[&](std::string_view needle,TextStyle style){
   auto i=doc.text().find(needle);doc.select(i,i+needle.size());doc.toggle(style);
  };
  emphasize("Observation I",TextStyle::bold);emphasize("second path",TextStyle::italic);
  emphasize("mix scripts, styles, and wrapping",TextStyle::underline);
  emphasize("Observation II",TextStyle::bold);emphasize("Notes:",TextStyle::monospace);
  doc.select(0,0);
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Type Studio","tensor",{},validation,false},std::move(s));
  token=Text(get(w.authored(stat),field::caption));
  DocumentView view(w,doc,constRows,625,18,8);
  bool narrow=false;
  for(int n=0;!w.closed()&&(!frames||n<frames);){
   if(!w.frame({},n+1==frames?capture:std::filesystem::path{}))continue;
   ++n;
   if(auto a=w.takeAction()){
    if(!view.handle(*a)){
     if(a->code>=1&&a->code<=4){doc.toggle(TextStyle(1u<<(a->code-1)));view.focus();}
     else if(a->code==5)doc.undo();
     else if(a->code==6)doc.redo();
     else if(a->code==7){narrow=!narrow;view.setWidth(narrow?410:625);
      std::vector<Edit> changes;
      for(auto id:constRows){auto e=w.authored(id);set(e,field::x,119+get(e,field::width)*.5f);changes.push_back({id,e});}
      w.apply(changes);
     }else if(a->code==8)view.focus();
    }
   }
   view.tick();view.refresh();
   auto status=std::string(view.focused()?"Editing":"Ready")+
     "    |    Lines "+std::to_string(view.firstLine()+1)+"–"+
     std::to_string(std::min(view.firstLine()+constRows.size()-1,view.lineCount()))+
     " of "+std::to_string(view.lineCount())+
     "    |    "+std::to_string(doc.text().size())+" UTF-8 bytes";
   if(w.caption(token)!=status)w.setCaption(token,status);
  }
  if(trace)std::cout<<"settled-scroll="<<view.scrollPosition()<<" Document lines="<<view.lineCount()<<" style-runs="<<doc.styles().size()<<"\n"<<doc.text()<<'\n';
  if(w.validationErrors())throw std::runtime_error("Vulkan validation errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialDocument: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialscrolllab"></a>

#### SpatialScrollLab

Gesture spacing and shared scroll region; compare deformation with reduced motion.

Source: examples/scroll_lab.cpp. Build target: SpatialScrollLab. Output: bin/scroll.

~~~cpp
#include "SpatialUI/Tensor/Scroll.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include <iostream>
#include <cstdio>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
namespace K=spatialui::tensor::color;

int main(int argc,char** argv){
 try{
  int frames=0;bool validate=false,reduced=false,trace=false;std::filesystem::path capture;
  for(int i=1;i<argc;++i){
   std::string a=argv[i];
   if(a=="--validate")validate=true;
   else if(a=="--trace")trace=true;
   else if(a=="--reduce-motion")reduced=true;
   else if(a=="--frames"&&i+1<argc)frames=std::stoi(argv[++i]);
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"SpatialScrollLab: wheel over the canvas, use 1-4 to move, 5 toggles reduced motion, 6 toggles push/pull.\n";return 0;}
   else throw std::invalid_argument("Unknown option: "+a);
  }
  if(frames<0||(!capture.empty()&&!frames))throw std::invalid_argument("Expected positive --frames for capture");
  Scene scene({1,reduced,{},false});
  auto add=[&](Element e){set(e,field::pinned,1);return scene.add(e);};
  add(R::panel({430,389,737,555,0},Material::glass));
  add(R::label({336,146,499,58,3},scene.text("Scroll Lab"),36,Align::left));
  add(R::label({340,183,502,27,3},scene.text("PUSH / PULL    •    SCROLLING WITH ELASTIC SPACING"),13,Align::left));
  add(R::panel({430,381,636,342,1},Material::opaque));
  scroll::Region region{{123,222,737,539}};
  constexpr int columns=5,rows=5;
  constexpr std::array<K::RGB,5> colors{{{.080f,.30f,.34f},{.10f,.343f,.29f},{.20f,.26f,.52f},{.37f,.21f,.35f},{.49f,.30f,.21f}}};
  std::vector<Edit> content;
  scroll::PushPull elastic(20,.90);
  bool elasticEnabled=true;float peak=0;
  region.extent(866,595);
  for(int y=0;y<rows;++y)for(int x=0;x<columns;++x){
   auto e=R::panel({208.f+x*170.f,280.f+y*117.f,154,97,6},Material::solidColor);
   K::paint(e,colors[(x+y)%colors.size()]);
   set(e,field::caption,float(scene.text("Column "+std::to_string(x+1)+"  /  Row "+std::to_string(y+1))));
   set(e,field::fontSize,16);set(e,field::radius,12);set(e,field::pinned,1);
   content.push_back({scene.add(region.place(e)),e});
  }
  for(unsigned i=0;i<6;++i){
   auto button=R::button({167.f+105.f*i,585,96,42,9},scene.text(std::array<const char*,6>{"1 Left","2 Right","3 Up","4 Down","5 Motion","6 Push/Pull"}[i]),i+1);
   set(button,field::shortcut,110.f+i);set(button,field::fontSize,13);add(button);
  }
  auto desc=scene.text("Move over a row and scroll  •  6 compares with ordinary scrolling");
  add(R::label({430,629,610,27,3},desc,13));
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Scroll Lab","tensor",{},validate,false},std::move(scene));
  for(int n=0;!w.closed()&&(!frames||n<frames);){
   if(!w.frame({},n+1==frames?capture:std::filesystem::path{}))continue;++n;
   auto input=w.lastInput();const auto prior=region.y.position(),target=region.y.target();region.wheel(input);
   if(elasticEnabled&&region.y.target()!=target){
    const double item=std::clamp(std::round((input.y+prior-280.)/117.),0.,double(rows-1));
    elastic.engage(item);
   }
   bool force=false;
   if(auto a=w.takeAction()){
    if(a->code==1||a->code==2)region.x.by(a->code==1?-135:135);
    if(a->code==3||a->code==4){
     if(elasticEnabled)elastic.engage(std::clamp(std::round((381.+prior-280.)/117.),0.,double(rows-1)));
     region.y.by(a->code==3?-110:110);
    }
    if(a->code==5){w.setReducedMotion(!w.reducedMotion());force=true;}
    if(a->code==6){elasticEnabled=!elasticEnabled;elastic.reset();force=true;}
   }
   const auto snap=w.reducedMotion();
   const bool slid=region.advance(input.delta,snap);
   const bool bent=elastic.advance((region.y.position()-prior)/117.,input.delta,snap||!elasticEnabled);
   if(slid||bent||force){
    std::vector<Edit> batch;batch.reserve(content.size());
    for(std::size_t i=0;i<content.size();++i){
     auto& e=content[i];batch.push_back({e.id,region.place(e.value,0,elastic.offset(double(i/columns)))});
    }
    w.apply(batch);
    const auto anchor=elastic.anchor();
    const float above=20+elastic.offset(anchor)-elastic.offset(anchor-1);
    const float below=20+elastic.offset(anchor+1)-elastic.offset(anchor);
    peak=std::max(peak,std::abs(above-below));
    char message[110];
    std::snprintf(message,sizeof(message),"%s   •   Gap above %.1f   /   gap below %.1f",
        snap?"REDUCED MOTION":elasticEnabled?"PUSH / PULL":"UNIFORM SCROLL",double(above),double(below));
    if(w.caption(desc)!=message)w.setCaption(desc,message);
   }
  }
  if(trace)std::cout<<"Scroll Lab x="<<region.x.position()<<" y="<<region.y.position()<<" peakGapDelta="<<peak<<'\n';
  return w.validationErrors()?1:0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialclearglass"></a>

#### SpatialClearGlass

Clear Glass optics and editable interactive surfaces; --self-test verifies real scene behavior.

Source: examples/clear_glass.cpp. Build target: SpatialClearGlass. Output: bin/clear-glass.

~~~cpp
#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace S=spatialui::tensor;
namespace R=S::recipe;
namespace C=S::color;
namespace G=spatialui::glass;
namespace T=G::testing;
namespace fs=std::filesystem;

static S::Element color(R::Bounds b,C::RGB rgb,float radius=0.f,S::Shape shape=S::Shape::rounded){
 auto e=R::panel(b,S::Material::solidColor);
 S::set(e,S::field::red,rgb.r); S::set(e,S::field::green,rgb.g); S::set(e,S::field::blue,rgb.b);
 S::set(e,S::field::radius,radius); S::set(e,S::field::shape,float(shape));
 return e;
}

struct Image{
 int w=0,h=0;
 std::vector<unsigned char> data;
 explicit Image(const fs::path& p){
  std::ifstream in(p,std::ios::binary);
  std::string magic; int max=0;
  if(!(in>>magic>>w>>h>>max)||magic!="P6"||max!=255||w<800||h<640)
   throw std::runtime_error("No valid 860x720 render");
  in.get(); data.resize(size_t(w)*size_t(h)*3);
  if(!in.read(reinterpret_cast<char*>(data.data()),std::streamsize(data.size())))
   throw std::runtime_error("Incomplete render capture");
 }
 std::array<int,3> at(int x,int y)const{
  auto n=3*(size_t(y)*size_t(w)+size_t(x));
  return {data.at(n),data.at(n+1),data.at(n+2)};
 }
};

static void render(S::Window& window,const G::Input& input,const fs::path& out){
 for(int n=0;n<120;++n)if(window.frame(input,out))return;
 throw std::runtime_error("No frame presented");
}

static int check(const fs::path& assets,bool validate){
 struct Temp {
  fs::path dir=fs::temp_directory_path()/("spatial-clear-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  Temp(){if(!fs::create_directory(dir))throw std::runtime_error("Unable to stage captures");}
  ~Temp(){std::error_code e;fs::remove_all(dir,e);}
 } tmp;
 S::Scene scene({0,true,{},false});
 scene.add(color({430,360,660,490,-30},{.04f,.09f,.24f}));
 auto stripe=color({277,360,6,215,-20},{.99f,.04f,.06f});
 const S::Id stripeId=scene.add(stripe);
 auto lens=R::button({430,360,350,150,20},0,7,S::Material::clearGlass);
 S::set(lens,S::field::radius,49);
 S::set(lens,S::field::opacity,0);
 const S::Id glass=scene.add(lens);
 S::Window window({assets,"SpatialUI | Clear Glass verification","tensor",{},validate,false},std::move(scene));
 const G::Input frame{-1,G::Pointer::none,0,0,1.f/60};
 auto capture=[&](const char* basename,G::Input input){
  const auto path=tmp.dir/basename;render(window,input,path);return Image(path);
 };
 const auto baseline=capture("clear-disabled.ppm",frame);
 S::set(lens,S::field::opacity,1);window.write(glass,lens);
 const auto clear=capture("clear.ppm",frame);
 for(int y=330;y<390;y+=5)for(int x=315;x<545;x+=5)
  T::expect(clear.at(x,y)==baseline.at(x,y),"Clear lens center introduced tint, blur, or opacity");
 T::expect(clear.at(220,360)==baseline.at(220,360),"Lens affected pixels outside the pane");
 int refracted=0;
 for(int y=327;y<394;++y)for(int x=256;x<272;++x)
  if(baseline.at(x,y)[0]<40&&clear.at(x,y)[0]>110)++refracted;
 T::expect(refracted>12,"Live red stripe was not refracted into the clear bevel");
 S::set(stripe,S::field::red,.03f);S::set(stripe,S::field::green,1.f);
 window.write(stripeId,stripe);
 const auto shifted=capture("green.ppm",frame);
 int live=0;
 for(int y=327;y<394;++y)for(int x=256;x<272;++x)
  if(clear.at(x,y)[0]>110&&shifted.at(x,y)[1]>105&&shifted.at(x,y)[0]<85)++live;
 T::expect(live>12,"Bevel failed to respond to a live underlying tensor color change");
 const auto upper=shifted.at(430,286), lower=shifted.at(430,433);
 T::expect(upper[0]+upper[1]>lower[0]+lower[1]+18,"Specular rim lacks directional contrast");
 const auto frozenLeft=capture("frozen-left.ppm",{-1,G::Pointer::move,180,360,1.f/60});
 const auto frozenRight=capture("frozen-right.ppm",{-1,G::Pointer::move,680,360,1.f/60});
 T::expect(frozenLeft.at(257,360)==frozenRight.at(257,360),"Reduced motion did not freeze the moving key light");
 T::step(window,G::Input{26});
 const auto movingLeft=capture("moving-left.ppm",{-1,G::Pointer::move,65,360,1.f/60});
 const auto movingRight=capture("moving-right.ppm",{-1,G::Pointer::move,795,360,1.f/60});
 int maximumShift=0;
 for(int y=330;y<388;++y)for(int x=255;x<261;++x){
  const auto l=movingLeft.at(x,y),r=movingRight.at(x,y);
  maximumShift=std::max(maximumShift,std::abs(l[0]-r[0])+std::abs(l[1]-r[1])+std::abs(l[2]-r[2]));
 }
 T::expect(maximumShift>18,"Pointer movement did not move the specular highlight");
 T::click(window,430,360);
 const auto hit=window.takeAction();
 T::expect(hit&&hit->tensor==glass&&hit->code==7,"Clear glass button lost its hit target");
 T::expect(window.validationErrors()==0,"Vulkan validation reported an error");
 std::cout<<"PASS: untinted center, live tensor refraction, directional rim, pointer-responsive light, reduced motion, and input\n";
 return 0;
}

int main(int argc,char** argv){
 try{
  fs::path capture;
  int frames=0;
  bool selfTest=false,validate=false,frozen=false;
  for(int i=1;i<argc;++i){
   const std::string arg=argv[i];
   if(arg=="--self-test")selfTest=true;
   else if(arg=="--validate")validate=true;
   else if(arg=="--still")frozen=true;
   else if(arg=="--capture"&&i+1<argc)capture=argv[++i];
   else if(arg=="--frames"&&i+1<argc)frames=std::stoi(argv[++i]);
   else throw std::invalid_argument("Use --self-test, --validate, --still, --frames N or --capture out.ppm.");
  }
  const auto assets=G::Runtime::executableDirectory(argv[0]);
  if(selfTest)return check(assets,validate);
  if(frames<0)throw std::invalid_argument("Negative frame count");
  if(!capture.empty()&&frames==0)frames=1;
  S::Scene scene({0,frozen,{},false});
  using S::Material;
  auto text=[&](float x,float y,float w,float z,const char* str,float f,S::Align align=S::Align::left){
   return scene.add(R::label({x,y,w,f+15,z},scene.text(str),f,align));
  };
  text(427,53,718,100,"S P A T I A L U I     /     M A T E R I A L   S T U D I E S",12);
  text(427,96,718,100,"Clear glass",48);
  text(427,133,718,100,"Zero tint. Live transmission. Directional reflections.",17);

  auto backdrop=color({430,350,718,364,-80},{.06f,.10f,.25f},25);
  auto spectrum=scene.colorField({C::Axis::surfaceU,{{0,{.11f,.15f,.47f}},{.28f,{.30f,.40f,.79f}},{.54f,{.29f,.14f,.50f}},{.79f,{.68f,.21f,.42f}},{1,{.78f,.41f,.25f}}}});
  C::bind(backdrop,spectrum);scene.add(backdrop);

  auto field=[&](R::Bounds b,std::initializer_list<C::Stop> stops,float roll){
   auto data=color(b,{0,0,0},b.height*.5f,S::Shape::ellipse);
   auto id=scene.colorField({C::Axis::surfaceU,stops});
   C::bind(data,id);S::set(data,S::field::roll,roll);scene.add(data);
  };
  field({360,346,453,128,-65},{{0,{.10f,.75f,.91f}},{.46f,{.60f,.76f,1.f}},{1,{.82f,.36f,.64f}}},-.29f);
  field({482,335,391,93,-64},{{0,{.24f,.29f,.83f}},{.53f,{.88f,.41f,.76f}},{1,{1.f,.63f,.43f}}},.22f);
  field({452,429,555,113,-62},{{0,{.18f,.50f,.78f}},{.48f,{.35f,.21f,.64f}},{1,{.91f,.30f,.44f}}},-.19f);
  for(unsigned i=0;i<17;++i){
   const float x=110.f+i*40.f;
   scene.add(color({x,350,1.1f,252,-50},{.29f,.31f,.52f}));
   scene.add(color({x,219,1.5f,i%4==0?20.f:10.f,-50},{.66f,.73f,.94f}));
  }
  text(422,273,626,-41,"01  /  OPTICAL TRANSMISSION",15);
  text(422,469,626,-42,"02  /  SPECTRAL REFLECTION",15);
  auto tracer=color({203,348,8,224,-34},{.91f,.95f,1.f},3);
  const auto tracerId=scene.add(tracer);
  auto upper=R::button({428,333,511,104,20},scene.text("Clear"),11,Material::clearGlass);
  S::set(upper,S::field::radius,52);S::set(upper,S::field::fontSize,29);
  S::set(upper,S::field::shortcut,110);S::set(upper,S::field::retainFocus,1);
  const auto upperId=scene.add(upper);
  auto lens=R::panel({592,432,183,81,21},Material::clearGlass);
  S::set(lens,S::field::radius,40);scene.add(lens);
  text(592,432,137,33,"LIVE LENS",12,S::Align::center);
  const auto status=scene.text("Move the pointer to catch the light");
  scene.add(R::label({430,590,615,84,80},status,19));
  text(426,635,710,100,"1   Compare regular glass     /     M   Reduced motion     /     Ctrl+Q   Quit",14);
  S::Window window({assets,"SpatialUI | Clear Glass","tensor",{},validate,false},std::move(scene));
  int shown=0;
  auto start=std::chrono::steady_clock::now();
  bool regular=false;
  while(!window.closed()){
   if(!frozen){
    float elapsed=std::chrono::duration<float>(std::chrono::steady_clock::now()-start).count();
    auto moving=tracer;S::set(moving,S::field::x,430.f+271.f*std::sin(elapsed*.36f-1.f));
    window.write(tracerId,moving);
   }
   if(!window.frame({},frames&&shown+1==frames?capture:fs::path{}))continue;
   if(auto action=window.takeAction();action&&action->code==11){
    regular=!regular;
    S::set(upper,S::field::material,float(regular?Material::glass:Material::clearGlass));window.write(upperId,upper);
    window.setCaption(status,regular?"Regular glass on the main pill":"Move the pointer to catch the light");
   }
   if(frames&&++shown>=frames)break;
  }
  return window.validationErrors()!=0;
 }catch(const std::exception& e){std::cerr<<"Clear Glass: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialliquidglasslab"></a>

#### SpatialLiquidGlassLab

Raised droplet styling and natural pointer interaction; --self-test and capture modes.

Source: examples/liquid_glass_lab.cpp. Build target: SpatialLiquidGlassLab. Output: bin/liquid-glass.

~~~cpp
#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Tensor/Motion.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace spatialui::tensor;
namespace R=spatialui::tensor::recipe;
namespace G=spatialui::glass;
namespace C=spatialui::tensor::color;
namespace T=spatialui::glass::testing;
namespace fs=std::filesystem;
constexpr float scale=720.f/617.f;
constexpr float gx(float x){return 430+(x-474)*scale;}
constexpr float gy(float y){return 360+(y-308.5f)*scale;}
struct Rect {float x,y,w,h;};
static R::Bounds bounds(Rect r,float z){return {gx(r.x+r.w*.5f),gy(r.y+r.h*.5f),r.w*scale,r.h*scale,z};}
static void tint(Element& e,C::RGB c,float strength=1){
 set(e,field::red,c.r);set(e,field::green,c.g);set(e,field::blue,c.b);set(e,field::tint,strength);
}
static Element solid(Rect r,float z,C::RGB c,float corner){
 auto e=R::panel(bounds(r,z),Material::solidColor);tint(e,c);
 set(e,field::radius,scale*corner);return e;
}
struct Lab {
 Scene scene;
 Material glassMaterial;
 C::FieldId backdrop{},board{},whiteField{},blackField{},boltField{};
 Text startText{},selectText{},editable{},planText{},featureText{},primaryText{},countText{};
 Id whiteEdit{},switchCard{},toggleThumb{},featureCard{},mainColor{},spectralLeft{},spectralMid{};
 std::array<Id,3> tabs{};
 enum Code:unsigned{primary=1,edit,hideSecondary,choose,switchMode,plus,tabA,tabB,tabC,start,feature,icon,pro,colorMenu,leftCard};
 C::FieldId gradient(C::Axis axis,std::initializer_list<C::Stop> stops){
  C::Field f;f.axis=axis;f.stops=stops;f.autoInk=false;return scene.colorField(f);
 }
 void shade(Element& e,C::FieldId id){if(id)C::bind(e,id,1);}
 Id label(Rect r,float z,std::string_view value,float size,C::RGB ink={.025f,.035f,.042f},Align align=Align::left){
  auto e=R::label(bounds(r,z),scene.text(value),size*scale,align);
  tint(e,ink);return scene.add(e);
 }
 Id label(Rect r,float z,Text value,float size,C::RGB ink,Align align=Align::left){
  auto e=R::label(bounds(r,z),value,size*scale,align);
  tint(e,ink);return scene.add(e);
 }
 void control(Element& e,unsigned action,Text text=0,float font=18,Align align=Align::center){
  set(e,field::action,float(action));set(e,field::role,float(Role::button));
  set(e,field::caption,float(text));set(e,field::fontSize,font*scale);set(e,field::align,float(align));
  set(e,field::pressDepth,1.6f);
 }
 Id pill(Rect r,float z,float corner,Text text,unsigned action,C::RGB c,float font=17,C::FieldId fieldId=0,bool drop=false){
  auto e=solid(r,z,c,corner);shade(e,fieldId);control(e,action,text,font);
  if(drop)set(e,field::lighting,float(softShadow));
  return scene.add(e);
 }
 Id glass(Rect r,float z,float corner,C::RGB color,float spectrum,float detail,unsigned action=0){
  auto e=R::panel(bounds(r,z),glassMaterial);tint(e,color,spectrum);
  set(e,field::radius,corner*scale);
  set(e,field::materialDetail,detail);
  if(action)control(e,action);
  return scene.add(e);
 }
 void screw(float x,float y){
  auto e=solid({x-8,y-8,16,16},-98,{.65f,.69f,.74f},8);
  set(e,field::shape,float(Shape::ellipse));set(e,field::lighting,float(softShadow));scene.add(e);
  e=solid({x-7,y-7,13,13},-96,{.19f,.24f,.27f},6);
  set(e,field::shape,float(Shape::ellipse));shade(e,boltField);scene.add(e);
 }
 Lab(Material material,bool frozen):scene({0,frozen,{},false}),glassMaterial(material){
  backdrop=gradient(C::Axis::surfaceU,{{0,{.836f,.866f,.892f}},{.43f,{.804f,.827f,.863f}},
                   {.75f,{.724f,.745f,.792f}},{1,{.624f,.657f,.711f}}});
  board=gradient(C::Axis::surfaceU,{{0,{.876f,.894f,.911f}},{.38f,{.81f,.817f,.857f}},
                 {.72f,{.711f,.733f,.791f}},{1,{.641f,.669f,.723f}}});
  whiteField=gradient(C::Axis::surfaceV,{{0,{.95f,.955f,.963f}},{.75f,{.90f,.92f,.94f}},{1,{.85f,.88f,.915f}}});
  blackField=gradient(C::Axis::surfaceV,{{0,{.18f,.20f,.22f}},{.12f,{.099f,.107f,.116f}},
                      {.84f,{.085f,.090f,.098f}},{1,{.22f,.235f,.253f}}});
  boltField=gradient(C::Axis::surfaceV,{{0,{.72f,.75f,.78f}},{.32f,{.31f,.36f,.40f}},{1,{.17f,.21f,.24f}}});
  auto e=solid({-3,-3,954,623},-160,{.72f,.76f,.81f},0);shade(e,backdrop);scene.add(e);
  auto plateSide=gradient(C::Axis::surfaceV,{{0,{.92f,.94f,.965f}},{.30f,{.775f,.808f,.846f}},
      {.85f,{.61f,.665f,.719f}},{1,{.43f,.50f,.54f}}});
  e=solid({61,37,850,566},-132,{.79f,.82f,.86f},33);shade(e,plateSide);set(e,field::lighting,float(softShadow));scene.add(e);
  e=solid({63,40,846,558},-125,{.81f,.84f,.88f},31);shade(e,board);scene.add(e);
  const auto surfaceLight=gradient(C::Axis::surfaceV,{{0,{.94f,.951f,.971f}},
       {.58f,{.75f,.767f,.817f}},{1,{.46f,.481f,.547f}}});
  e=solid({63,40,846,558},-123,{.78f,.82f,.87f},31);
  shade(e,surfaceLight);set(e,field::opacity,.35f);scene.add(e);
  for(auto p:std::array<std::array<float,2>,4>{{{94,69},{881,68},{93,567},{880,566}}})screw(p[0],p[1]);

  glass({105,88,219,142},-10,38,{.76f,.81f,.87f},0,.86f);
  label({119,103,185,51},12,"Liquid Glass",25);
  primaryText=scene.text("Secondary");
  pill({123,173,183,49},18,25,0,primary,{.875f,.894f,.921f},16);
  label({132,177,132,42},20,primaryText,16,{.48f,.52f,.57f});
  label({269,176,29,42},21,"⌄",22,{.37f,.43f,.48f},Align::center);

  glass({368,85,224,147},-10,39,{.73f,.79f,.85f},0,.84f);
  label({383,104,154,49},12,"Secondary",22);
  pill({541,110,33,33},19,17,scene.text("−"),hideSecondary,{.875f,.898f,.923f},18);
  editable=scene.text("Text field");
  auto input=solid({384,169,192,50},18,{.915f,.926f,.941f},26);
  shade(input,whiteField);control(input,edit,editable,18,Align::left);
  set(input,field::role,float(Role::textField));whiteEdit=scene.add(input);
  mainColor=glass({636,85,232,146},-5,43,{.20f,.86f,.90f},1,.92f,colorMenu);
  vector::Draw chevron;
  chevron.move(-.82f,-.36f).line(-.09f,.37f)
         .curve({-.04f,.43f},{.04f,.43f},{.09f,.37f},4)
         .line(.82f,-.36f);
  auto menuMark=motion::path(bounds({808.7f,189.7f,23.8f,13.7f},18),scene.vectorPath(chevron.stroke(.155f)));
  C::paint(menuMark,{.98f,.88f,.98f});scene.add(menuMark);

  startText=scene.text("Start project");
  pill({108,259,215,58},-6,29,startText,start,{.096f,.10f,.11f},18,blackField,true);
  glass({368,259,141,59},-7,29,{.76f,.82f,.89f},0,.84f,choose);
  selectText=scene.text("Select");
  label({385,265,107,45},12,selectText,21,{},Align::left);
  pill({531,257,61,61},-7,31,0,icon,{.925f,.937f,.948f},26,whiteField,true);
  vector::Draw pin;
  pin.move(0,.89f).curve({.37f,.53f},{.92f,.25f},{.92f,-.13f},7)
     .curve({.89f,-.62f},{.49f,-.88f},{0,-.88f},7)
     .curve({-.49f,-.88f},{-.89f,-.62f},{-.89f,-.13f},7)
     .curve({-.89f,.24f},{-.32f,.57f},{0,.89f},7).move(0,.89f).line(.24f,.1f);
  auto mark=motion::path(bounds({549,275,24,24},14),scene.vectorPath(pin.stroke(.11f)));
  C::paint(mark,{.075f,.10f,.12f});scene.add(mark);

  switchCard=glass({637,263,102,55},-6,28,{.72f,.80f,.86f},0,.47f,switchMode);
  label({644,269,89,42},12,"Switch",20,{.02f,.032f,.04f},Align::center);
  glass({768,263,97,55},-6,28,{.72f,.80f,.86f},0,.52f,plus);
  e=solid({775,272,38,38},11,{.922f,.927f,.937f},19);
  shade(e,whiteField);toggleThumb=scene.add(e);
  countText=scene.text("+");
  label({820,269,34,42},13,countText,32,{.02f,.026f,.04f},Align::center);

  tabs[0]=pill({636,347,77,41},-1,22,scene.text("Tabs"),tabA,{.931f,.934f,.951f},15,whiteField,true);
  tabs[1]=pill({713,347,75,41},-1,22,scene.text("Tabs"),tabB,{.20f,.23f,.27f},15,blackField,true);
  tabs[2]=glass({787,347,80,41},-1,22,{.77f,.82f,.89f},0,.56f,tabC);
  label({793,351,68,34},13,"Tant!",14,{.93f,.94f,.96f},Align::center);

  spectralLeft=glass({102,350,222,197},-5,44,{.24f,.39f,.94f},1,.96f,leftCard);
  spectralMid=glass({364,350,229,198},-5,44,{.95f,.36f,.72f},1,.96f,pro);
  planText=scene.text("Pro plan");
  label({389,425,146,51},15,planText,25,{.98f,.97f,.98f},Align::left);
  pill({534,377,35,35},18,18,0,icon,{.49f,.83f,.87f},19);
  vector::Draw key;
  key.move(.13f,-.76f).curve({.78f,-.79f},{.88f,-.06f},{.33f,.16f},7)
     .curve({-.08f,.32f},{-.41f,-.13f},{-.26f,-.46f},7).curve({-.18f,-.62f},{.03f,-.78f},{.13f,-.76f},5)
     .move(-.02f,.22f).line(-.58f,.76f).line(-.24f,.88f);
  auto keyMark=motion::path(bounds({543,387,16,16},20),scene.vectorPath(key.stroke(.12f)));
  C::paint(keyMark,{.16f,.47f,.51f});scene.add(keyMark);
  featureCard=glass({637,399,228,148},-5,35,{.38f,.35f,.66f},.29f,.78f,feature);
  label({651,410,118,31},13,"Tabs card",12,{.97f,.971f,.98f},Align::left);
  label({649,426,159,41},14,"Feature fan",21,{.98f,.98f,.99f},Align::left);
  label({820,410,30,31},14,"···",14,{.44f,.47f,.63f},Align::center);
  featureText=scene.text("Profile");
  pill({653,481,196,47},17,24,featureText,feature,{.924f,.924f,.941f},17,whiteField);
 }
};

struct State {
 bool started=false,selected=false,toggled=false,secondary=true,featureOpened=false,proOpen=false,iconOpen=false;
 unsigned option=0,added=0,tab=1,accent=0;
 void act(Window& w,Lab const& m,unsigned action){
  auto moveThumb=[&]{
   auto thumb=w.authored(m.toggleThumb);
   set(thumb,field::x,gx(toggled?837:794));
   w.write(m.toggleThumb,thumb);
  };
  switch(action){
   case Lab::primary:{
    constexpr std::array names{"Secondary","Studio","Preview"};
    w.setCaption(m.primaryText,names[++option%names.size()]);break;
   }
   case Lab::edit:w.beginEdit(m.whiteEdit);break;
   case Lab::hideSecondary:{
    auto e=w.authored(m.whiteEdit);secondary=!secondary;set(e,field::opacity,secondary?1.f:0.f);w.write(m.whiteEdit,e);break;
   }
   case Lab::choose:selected=!selected;w.setCaption(m.selectText,selected?"Selected":"Select");break;
   case Lab::switchMode:{
    toggled=!toggled;auto e=w.authored(m.switchCard);tint(e,{.20f,.69f,.79f},toggled?.62f:0.f);
    w.write(m.switchCard,e);moveThumb();break;
   }
   case Lab::plus:w.setCaption(m.countText,std::to_string(++added));break;
   case Lab::tabA:case Lab::tabB:case Lab::tabC:{
    tab=action-Lab::tabA;
    for(unsigned i=0;i<2;++i){
     auto e=w.authored(m.tabs[i]);
     tint(e,i==tab?C::RGB{.20f,.23f,.27f}:C::RGB{.932f,.94f,.95f});
     C::bind(e,i==tab?m.blackField:m.whiteField);
     w.write(m.tabs[i],e);
    }
    auto e=w.authored(m.tabs[2]);tint(e,{.25f,.45f,.56f},tab==2?.55f:0.f);w.write(m.tabs[2],e);break;
   }
   case Lab::start:started=!started;w.setCaption(m.startText,started?"Project started":"Start project");break;
   case Lab::feature:featureOpened=!featureOpened;w.setCaption(m.featureText,featureOpened?"Profile opened":"Profile");break;
   case Lab::icon:{
    iconOpen=!iconOpen;auto e=w.authored(m.featureCard);
    tint(e,{.38f,.35f,.66f},iconOpen?.46f:.29f);w.write(m.featureCard,e);break;
   }
   case Lab::pro:proOpen=!proOpen;w.setCaption(m.planText,proOpen?"Plan active":"Pro plan");break;
   case Lab::colorMenu:case Lab::leftCard:{
    constexpr std::array<C::RGB,3> colors{{{.20f,.86f,.90f},{.24f,.39f,.94f},{.95f,.36f,.72f}}};
    const auto id=action==Lab::colorMenu?m.mainColor:m.spectralLeft;
    auto e=w.authored(id);tint(e,colors[++accent%colors.size()]);w.write(id,e);break;
   }
  }
 }
};

static void frame(Window& w,G::Input input={},const fs::path& capture={}){
 for(int retry=0;retry<90;++retry)if(w.frame(input,capture))return;
 throw std::runtime_error("Liquid Glass Lab did not render");
}

static G::Input pointer(G::Pointer phase,float x,float y,float dt=1.f/60.f){
 return {-1,phase,gx(x),gy(y),dt};
}

static void checkDroplet(Window& w,const Lab& lab){
 const Id card=lab.mainColor;
 auto step=[&](int n){for(int i=0;i<n;++i)frame(w,pointer(G::Pointer::move,755,230));};
 auto quiet=[&](const Sample& a,const Sample& b){
  return std::abs(a.y-b.y)<.03f&&std::abs(a.z-b.z)<.06f&&
         std::abs(a.width-b.width)<.08f&&std::abs(a.height-b.height)<.08f;
 };
 w.setReducedMotion(false);step(2);
 const auto rest=w.solved(card);
 // This pointer is just inside the nominal bottom edge, where the visible
 // glass contracts enough that a visual-only hit region would lose the click.
 frame(w,pointer(G::Pointer::press,755,230));
 T::expect(!w.takeAction(),"Liquid Glass activated before release");
 step(11);
 const auto pressed=w.solved(card);
 T::expect(pressed.z<rest.z-7.f&&pressed.y>rest.y+3.f,"Held glass did not sink into the UI");
 T::expect(pressed.width>rest.width*1.075f&&pressed.height<rest.height*.93f,"Held glass did not elongate");
 T::expect(w.hovered()==card,"Deforming glass lost its nominal hit area");
 frame(w,pointer(G::Pointer::release,755,230));
 const auto action=w.takeAction();
 T::expect(action&&action->tensor==card&&action->code==Lab::colorMenu,"Liquid Glass did not activate the original control on release");
 step(17);
 T::expect(w.solved(card).z>rest.z-.8f,"Glass spring did not rebound");
 step(65);
 T::expect(quiet(w.solved(card),rest),"Liquid Glass did not settle exactly onto the original pose");
 T::expect(!w.takeAction(),"Bounce replayed the click");

 frame(w,pointer(G::Pointer::press,755,230));
 frame(w,pointer(G::Pointer::release,755,230));
 T::expect(w.takeAction().has_value()&&w.solved(card).width>rest.width*1.003f,
           "A one-frame tap did not register or give the droplet momentum");
 step(75);
 frame(w,pointer(G::Pointer::press,755,230));
 frame(w,pointer(G::Pointer::release,725,52));
 T::expect(!w.takeAction(),"Releasing outside the stable footprint triggered a click");
 step(75);
 w.setReducedMotion(true);step(2);
 const auto flat=w.solved(card);
 frame(w,pointer(G::Pointer::press,755,230));step(11);
 T::expect(quiet(w.solved(card),flat),"Droplet moved with reduced motion enabled");
 frame(w,pointer(G::Pointer::release,755,230));
 T::expect(w.takeAction().has_value(),"Reduced motion blocked an ordinary glass click");
 std::cout<<"PASS: spring travel, squash and stretch, stable edge click, quick tap, cancel, and reduced motion\n";
}

static void captureDroplet(Window& w,const fs::path& out){
 fs::create_directories(out);
 constexpr float dt=1.f/30.f;
 for(int i=0;i<4;++i)frame(w,pointer(G::Pointer::move,752,155,dt));
 for(int i=0;i<57;++i){
  std::ostringstream name;name<<"drop-"<<std::setw(3)<<std::setfill('0')<<i<<".ppm";
  auto phase=i==12?G::Pointer::press:i==25?G::Pointer::release:G::Pointer::move;
  frame(w,pointer(phase,752,155,dt),out/name.str());
  (void)w.takeAction(); // Show the material returning, without changing the demo's palette.
 }
}

int main(int argc,char** argv){
 try{
  bool test=false,validated=false,clearBaseline=false;
  fs::path capture,gestureFrames;
  for(int i=1;i<argc;++i){
   std::string_view arg(argv[i]);
   if(arg=="--self-test")test=true;
   else if(arg=="--clear-baseline")clearBaseline=true;
   else if(arg=="--validate")validated=true;
   else if(arg=="--capture"&&i+1<argc)capture=argv[++i];
   else if(arg=="--gesture-frames"&&i+1<argc)gestureFrames=argv[++i];
   else throw std::invalid_argument("Use [--self-test] [--validate] [--clear-baseline] [--capture FILE.ppm] [--gesture-frames DIRECTORY]");
  }
  Lab lab(clearBaseline?Material::clearGlass:Material::liquidGlass,test||!capture.empty());
  G::Config cfg{G::Runtime::executableDirectory(argv[0]),"SpatialUI | Liquid Glass","tensor",{},validated};
  Window w(cfg,std::move(lab.scene));
  w.resize(948,617);
  State state;
  if(!gestureFrames.empty()){captureDroplet(w,gestureFrames);return w.validationErrors()!=0;}
  if(test||!capture.empty()){
   w.fixedDelta(1.f/60.f);
   for(int i=0;i<4;++i)frame(w);
   auto d=w.diagnostics().runtime;
   T::expect(d.width==948&&d.height==617,"Expected the reference 948x617 drawable framebuffer");
   if(!capture.empty())frame(w,{},capture);
   if(test){
    auto click=[&](float x,float y,unsigned expected){
     frame(w,{-1,G::Pointer::press,gx(x),gy(y),1.f/60.f});(void)w.takeAction();
     frame(w,{-1,G::Pointer::release,gx(x),gy(y),1.f/60.f});
     auto act=w.takeAction();
     T::expect(act&&act->code==expected,"Clicked control did not return its expected action");
     state.act(w,lab,act->code);
    };
    click(213,286,Lab::start);T::expect(w.caption(lab.startText)=="Project started","Primary button did not update");
    click(442,291,Lab::choose);T::expect(w.caption(lab.selectText)=="Selected","Select did not update");
    click(683,289,Lab::switchMode);T::expect(get(w.authored(lab.toggleThumb),field::x)==gx(837),"Switch thumb did not move");
    click(839,292,Lab::plus);T::expect(w.caption(lab.countText)=="1","Plus did not increment");
    click(669,365,Lab::tabA);T::expect(state.tab==0,"Tab selection did not update");
    click(753,500,Lab::feature);T::expect(w.caption(lab.featureText)=="Profile opened","Feature CTA did not update");
    click(469,193,Lab::edit);w.insertText(" edited");w.finishEdit();
    T::expect(w.caption(lab.editable)!="Text field","Text field did not accept a committed edit");
    if(!clearBaseline)checkDroplet(w,lab);
    T::expect(w.validationErrors()==0,"Vulkan validation reported errors");
    std::cout<<"PASS: Liquid Glass reference controls and text input at 948x617\n";
   }
   return 0;
  }
  while(!w.closed()){
   if(!w.frame())continue;
   if(const auto a=w.takeAction())state.act(w,lab,a->code);
  }
  return w.validationErrors()!=0;
 }catch(const std::exception& e){std::cerr<<"Liquid Glass Lab: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialmateriallab"></a>

#### SpatialMaterialLab

Stock renderer materials across similar geometry; compare --wood with ordinary material tiles.

Source: examples/material_lab.cpp. Build target: SpatialMaterialLab. Output: bin/materials.

~~~cpp
#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Tensor/Wood.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace S=spatialui::tensor;
namespace R=S::recipe;
namespace G=spatialui::glass;
namespace T=G::testing;
namespace C=S::color;
namespace fs=std::filesystem;

struct Spec {S::Material material;const char* name;const char* note;};
constexpr std::array<Spec,8> specs{{
 {S::Material::acrylic,"Acrylic","Frosted backdrop"},
 {S::Material::paper,"Paper","Matte fibers"},
 {S::Material::metal,"Metal","Brushed highlight"},
 {S::Material::wood,"Wood","Growth rings"},
 {S::Material::liquid,"Liquid","Flowing refraction"},
 {S::Material::neon,"Neon","Emissive edge"},
 {S::Material::hologram,"Hologram","Spectral scanlines"},
 {S::Material::clearGlass,"Clear Glass","Reference lens"}
}};
constexpr int xAt(unsigned i){return 150+187*int(i%4);}
constexpr int yAt(unsigned i){return i<4?248:456;}
static S::Element flat(R::Bounds box,C::RGB rgb,float radius=0){
 auto e=R::panel(box,S::Material::solidColor);
 C::paint(e,rgb);
 S::set(e,S::field::radius,radius);
 return e;
}
static S::Id text(S::Scene& scene,float x,float y,float w,float z,const char* value,float px,S::Align align=S::Align::center){
 return scene.add(R::label({x,y,w,px+9,z},scene.text(value),px,align));
}

struct Pixels {
 int w=0,h=0;
 std::vector<unsigned char> data;
 explicit Pixels(const fs::path& path){
  std::ifstream in(path,std::ios::binary);
  std::string header;int max=0;
  if(!(in>>header>>w>>h>>max)||header!="P6"||max!=255||w<860||h<680)
   throw std::runtime_error("Missing full-size captured material frame");
  in.get();data.resize(size_t(w)*size_t(h)*3);
  if(!in.read(reinterpret_cast<char*>(data.data()),std::streamsize(data.size())))
   throw std::runtime_error("Incomplete captured material frame");
 }
 std::array<int,3> at(int x,int y)const{
  const auto i=3*(size_t(y)*size_t(w)+size_t(x));
  return {data.at(i),data.at(i+1),data.at(i+2)};
 }
 int light(int x,int y)const{
  const auto c=at(x,y);return (c[0]+c[1]+c[2])/3;
 }
};

static void show(S::Window& w,G::Input event,const fs::path& file={}){
 for(int retry=0;retry<120;retry++)if(w.frame(event,file))return;
 throw std::runtime_error("No displayed Vulkan frame");
}

// A live backdrop test is independent from the reference recreation.
static void checkLiquidGlass(const fs::path& assets,const fs::path& dir,bool validate){
 S::Scene scene({0,true,{},false});
 scene.add(flat({430,360,760,475,-45},{.78f,.81f,.85f},25));
 auto band=flat({270,350,20,150,-33},{.95f,.13f,.08f});
 auto stripe=scene.add(band);
 auto plain=R::button({270,350,188,160,27},0,201,S::Material::liquidGlass);
 S::set(plain,S::field::radius,28);S::set(plain,S::field::pressDepth,0);
 const auto neutral=scene.add(plain);
 auto spectral=R::panel({590,347,210,169,43},S::Material::liquidGlass);
 S::set(spectral,S::field::radius,35);S::set(spectral,S::field::materialDetail,.92f);
 S::set(spectral,S::field::red,.24f);S::set(spectral,S::field::green,.39f);S::set(spectral,S::field::blue,.94f);
 S::set(spectral,S::field::tint,1.f);
 const auto color=scene.add(spectral);
 S::Window w({assets,"SpatialUI | Live Liquid Glass","tensor",{},validate},std::move(scene));
 const G::Input idle{-1,G::Pointer::none,0,0,1.f/60.f};
 auto snap=[&](const char* name){auto f=dir/name;show(w,idle,f);return Pixels(f);};
 auto a=snap("liquid-glass-before.ppm");
 C::paint(band,{.07f,.95f,.09f});w.write(stripe,band);
 auto b=snap("liquid-glass-edit.ppm");
 T::expect(a.at(270,350)[0]>b.at(270,350)[0]+45&&b.at(270,350)[1]>a.at(270,350)[1]+45,
           "Liquid Glass did not transmit the edited live backdrop");
 auto hueLeft=a.at(518,394),hueRight=a.at(658,305);
 int spread=0;
 for(unsigned c=0;c<3;++c)spread+=std::abs(hueLeft[c]-hueRight[c]);
 T::expect(spread>65,"Liquid Glass spectrum is flat");
 int rim=0;
 for(int x=506;x<674;++x)for(int y=426;y<=430;++y)
  rim=std::max(rim,a.light(x,y));
 T::expect(rim>a.light(590,348)+25,"Liquid Glass bevel lacks an optical edge highlight");
 auto hidden=plain;S::set(hidden,S::field::opacity,0);w.write(neutral,hidden);
 auto noShadow=snap("liquid-glass-no-shadow.ppm");
 int cast=0;
 for(int y=433;y<=462;++y)for(int x=276;x<=345;++x)
  cast=std::max(cast,noShadow.light(x,y)-a.light(x,y));
 T::expect(cast>30,"Liquid Glass did not cast its depth-dependent shadow outside the glass bounds");
 w.write(neutral,plain);
 T::click(w,270,350);
 const auto hit=w.takeAction();
 T::expect(hit&&hit->tensor==neutral&&hit->code==201,"Liquid Glass affected normal input geometry");
 auto noTint=w.authored(color);S::set(noTint,S::field::tint,0);w.write(color,noTint);
 auto tintOff=snap("liquid-glass-neutral.ppm");
 T::expect(tintOff.light(655,311)>a.light(655,311)+20,"Tint did not respond to the public material fields");
 T::expect(w.validationErrors()==0,"Vulkan validation error in Liquid Glass");
 std::cout<<"PASS: Liquid Glass live transmission, bevel, color, exterior shadow and input\n";
}

// Close-up and flat samples use the same public APIs that apps use.
static int woodLab(const fs::path& assets,bool validate,bool test,bool still,int frames,const fs::path& capture){
 namespace wood=S::wood;
 namespace vp=S::viewport;
 S::Scene scene({0,still||test,{},false});
 scene.add(flat({430,360,792,625,-55},{.106f,.106f,.113f},26));
 scene.add(flat({430,326,743,1,-46},{.28f,.26f,.24f}));
 text(scene,429,74,735,105,"S P A T I A L U I   /   M A T E R I A L   L A B",11,S::Align::left);
 text(scene,429,114,735,105,"Wood studies",42,S::Align::left);
 text(scene,429,151,735,105,"Two tones. Flat controls and beveled 3D meshes.",15,S::Align::left);
 std::array<vp::Id,2> view{};
 std::array<S::Id,2> panes{},buttons{};
 std::array<vp::OrbitGesture,2> gestures{};
 vp::Settings settings;
 settings.camera={{0,.13f,0},.37f,.69f,6.18f,32};
 settings.sky={.30f,.31f,.33f};settings.ground={.24f,.23f,.24f};
 settings.floorHeight=-.02f;settings.grid=false;settings.ambient=.51f;
 settings.lights={{{-3,5,3.3f},{1,.93f,.84f},116,true,.46f},
                  {{4.1f,2,-2.1f},{.94f,.98f,1},33,false}};
 const auto note=scene.text("Drag a mesh to orbit  /  Scroll to zoom  /  1 to reset");
 scene.add(R::label({430,657,741,25,104},note,14,S::Align::center));
 for(unsigned i=0;i<2;++i){
  const float x=i==0?238.f:622.f;
  const auto tone=i==0?wood::Tone::light:wood::Tone::dark;
  text(scene,x,195,342,104,i==0?"01   LIGHT WOOD":"02   DARK WOOD",17,S::Align::left);
  auto e=R::button({x,253,342,78,20},0,301+i,wood::flat(tone));
  S::set(e,S::field::radius,10);S::set(e,S::field::pressDepth,0);
  buttons[i]=scene.add(e);
  text(scene,x,306,340,104,"FLAT 2D  /  PROCEDURAL GRAIN",11,S::Align::left);
  auto model=wood::textured(tone);
  if(test){
   T::expect(model.triangles.size()>1000&&model.textures.size()==3&&model.parts.size()==1,
             "Textured wood must have a bevelled mesh and three maps");
   for(unsigned channel:{vp::baseColor,vp::normal,vp::metalRough}){
    const auto& t=model.textures.at(model.parts[0].maps[channel].texture-1);
    T::expect(t.width==512&&t.height==512&&
              std::find_if(t.rgba.begin(),t.rgba.end(),[&](auto c){return c!=t.rgba.front();})!=t.rgba.end(),
              "Wood map is blank or missing");
   }
  }
  view[i]=scene.viewport3D(std::move(model),settings);
  auto panel=R::viewport3D({x,474,342,248,20},view[i],311+i);
  S::set(panel,S::field::radius,13);S::set(panel,S::field::pressDepth,0);
  panes[i]=scene.add(panel);
  text(scene,x,618,340,104,"TEXTURED 3D  /  BEVEL + PBR MAPS",11,S::Align::left);
 }
 S::Window w({assets,"SpatialUI | Wood Studies","tensor",{},validate,false},std::move(scene));
 auto interact=[&]{
  const auto input=w.lastInput();
  for(unsigned i=0;i<view.size();++i){
   auto current=w.viewportSettings(view[i]);
   if(gestures[i].update(current.camera,input,w.hovered()==panes[i]))w.setViewport(view[i],current);
  }
  if(const auto action=w.takeAction();action&&action->code>=301&&action->code<=302)
   w.setCaption(note,action->code==301?"Selected Light Wood / Flat 2D":"Selected Dark Wood / Flat 2D");
  if(input.key==110){
   for(auto id:view)w.setViewport(id,settings);
   w.setCaption(note,"Drag a mesh to orbit  /  Scroll to zoom  /  1 to reset");
  }
 };
 if(test){
  bool invalid=false;
  try{(void)wood::textured(wood::Tone::light,{3,2,.4f,.25f});}
  catch(const std::invalid_argument&){invalid=true;}
  T::expect(invalid,"Impossible wood bevel was accepted");
  const auto base=fs::temp_directory_path()/("spatial-wood-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  if(!fs::create_directory(base))throw std::runtime_error("Cannot create wood capture directory");
  struct Cleanup{fs::path base;~Cleanup(){std::error_code ec;fs::remove_all(base,ec);}} cleanup{base};
  const G::Input idle{-1,G::Pointer::none,0,0,1.f/60.f};
  const auto firstPath=base/"wood.ppm";
  show(w,idle,firstPath);
  if(!capture.empty())show(w,idle,capture);
  const Pixels first(firstPath);
  auto average=[&](int x,int y,int dy){
   int total=0,lo=255,hi=0,n=0;
   for(int j=-dy;j<=dy;j+=2)for(int i=-24;i<=24;i+=2){
    const int l=first.light(x+i,y+j);lo=std::min(lo,l);hi=std::max(hi,l);total+=l;++n;
   }
   return std::array<int,2>{total/n,hi-lo};
  };
  T::expect(average(238,253,22)[0]>average(622,253,22)[0]+35,"Flat wood tones are not distinct");
  T::expect(average(238,469,12)[0]>average(622,469,12)[0]+20,"3D wood tones are not distinct");
  for(unsigned i=0;i<2;++i){
   const float x=i==0?238.f:622.f;
   T::click(w,x,253);
   const auto action=w.takeAction();
   T::expect(action&&action->tensor==buttons[i]&&action->code==301+i,"Flat wooden control did not accept clicks");
   show(w,{-1,G::Pointer::move,x,464});
   auto top=w.viewportHit();
   T::expect(top&&top->tensor==panes[i]&&top->viewport==view[i]&&top->position[1]>.28f,"GPU did not hit the wood mesh face");
   bool edge=false;
   for(float px=x;px<x+62.f&&!edge;px+=8.f)for(float py=486;py<565&&!edge;py+=5.f){
    show(w,{-1,G::Pointer::move,px,py});
    const auto hit=w.viewportHit();
    edge=hit&&hit->viewport==view[i]&&hit->position[1]>.02f&&hit->position[1]<.22f;
   }
   T::expect(edge,"GPU did not hit an actual beveled edge or slab side below the top");
  }
  show(w,{-1,G::Pointer::press,238,464});interact();
  show(w,{-1,G::Pointer::move,298,480});interact();
  show(w,{-1,G::Pointer::release,302,480});interact();
  T::expect(std::abs(w.viewportSettings(view[0]).camera.yaw-settings.camera.yaw)>.2f,"Wood mesh cannot be orbited by drag");
  T::expect(w.viewportSettings(view[1]).camera.yaw==settings.camera.yaw,"Orbit changed the other wood mesh");
  show(w,{110,G::Pointer::none,0,0});interact();
  T::expect(w.viewportSettings(view[0]).camera.yaw==settings.camera.yaw,"Reset did not restore the wood camera");
  auto noShadow=settings;noShadow.lights[0].shadows=false;
  w.setViewport(view[0],noShadow);
  const auto noShadowFile=base/"wood-no-shadow.ppm";
  show(w,idle,noShadowFile);
  const Pixels noCast(noShadowFile);
  int changed=0;
  for(int y=370;y<590;y+=2)for(int x=80;x<398;x+=2)if(noCast.light(x,y)-first.light(x,y)>12)++changed;
  T::expect(changed>100,"Wood mesh did not cast a floor shadow");
  T::expect(w.validationErrors()==0,"Vulkan validation error in Wood Studies");
  std::cout<<"PASS: four real wood variants, input, material maps, mesh face/edge picking, drag orbit, and cast shadow\n";
  return 0;
 }
 for(int shown=0;!w.closed();){
  if(!w.frame({},frames&&shown+1==frames?capture:fs::path{}))continue;
  interact();
  if(frames&&++shown>=frames)break;
 }
 return 0;
}

static int selfTest(const fs::path& assets,bool validate){
 struct Temp {
  fs::path dir=fs::temp_directory_path()/("spatial-materials-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  Temp(){if(!fs::create_directory(dir))throw std::runtime_error("Could not create capture directory");}
  ~Temp(){std::error_code ec;fs::remove_all(dir,ec);}
 } tmp;
 S::Scene scene({0,true,{},false});
 auto scenePatch=flat({430,350,790,521,-48},{.035f,.075f,.16f});
 scene.add(scenePatch);
 const auto stripe=flat({150,248,6,170,-43},{1.f,.02f,.03f});
 const auto acrylicStripe=scene.add(stripe);
 for(int k=-3;k<=3;++k)
  scene.add(flat({float(xAt(4)+19*k),float(yAt(4)),8,166,-42},
                k%2==0?C::RGB{.96f,.68f,.08f}:C::RGB{.02f,.87f,.83f}));
 std::array<S::Id,8> ids{};
 std::array<S::Element,8> swatches;
 for(unsigned i=0;i<ids.size();++i){
  swatches[i]=R::button({float(xAt(i)),float(yAt(i)),159,140,35},0,100+i,specs[i].material);
  S::set(swatches[i],S::field::radius,21);
  S::set(swatches[i],S::field::pressDepth,0);
  if(i==0)S::set(swatches[i],S::field::opacity,0);
  ids[i]=scene.add(swatches[i]);
 }
 bool rejected=false;
 try{auto bad=swatches[0];S::set(bad,S::field::materialDetail,1.1f);scene.add(bad);}
 catch(const std::invalid_argument&){rejected=true;}
 T::expect(rejected,"Material detail outside [0,1] was accepted");
 S::Window w({assets,"SpatialUI | Material GPU tests","tensor",{},validate,false},std::move(scene));
 const G::Input idle{-1,G::Pointer::none,0,0,1.f/60};
 auto capture=[&](const char* name){
  auto f=tmp.dir/name;show(w,idle,f);return Pixels(f);
 };
 const auto original=capture("bare.ppm");
 S::set(swatches[0],S::field::opacity,1);w.write(ids[0],swatches[0]);
 const auto first=capture("materials.ppm");
 const int x=xAt(0),y=yAt(0);
 T::expect(original.at(x,y)[0]-first.at(x,y)[0]>30 &&
           first.at(x+14,y)[0]-original.at(x+14,y)[0]>35,
           "Acrylic failed to soften and spread a live backdrop stripe");
 auto green=stripe; C::paint(green,{.02f,1.f,.05f});w.write(acrylicStripe,green);
 const auto changed=capture("backdrop-edited.ppm");
 T::expect(changed.at(x+14,y)[1]-first.at(x+14,y)[1]>28,
           "Acrylic blur did not follow the edited backdrop");
 auto range=[&](unsigned i){
  int lo=255,hi=0;
  for(int dy=-43;dy<=43;dy+=2)for(int dx=-47;dx<=47;dx+=2){
   const int l=first.light(xAt(i)+dx,yAt(i)+dy);lo=std::min(lo,l);hi=std::max(hi,l);
  }
  return hi-lo;
 };
 T::expect(first.light(xAt(1),yAt(1))>185&&range(1)>9,"Paper lacks a matte light fiber texture");
 T::expect(range(2)>29,"Metal did not render a brushed highlight sweep");
 const auto warm=first.at(xAt(3),yAt(3));
 T::expect(warm[0]>warm[1]+19&&warm[1]>warm[2]+13&&range(3)>25,"Wood lacks warm growth-ring contrast");
 int peakRim=0;
 for(int dx=-79;dx<=-72;++dx)
  peakRim=std::max(peakRim,first.light(xAt(5)+dx,yAt(5)));
 T::expect(peakRim-first.light(xAt(5),yAt(5))>55,"Neon edge is not emissive relative to the core");
 const auto holoL=first.at(xAt(6)-55,yAt(6)),holoR=first.at(xAt(6)+55,yAt(6));
 int scanlineContrast=0;
 for(int dy=-34;dy<=34;++dy){
  const auto a=first.at(xAt(6),yAt(6)+dy-2),b=first.at(xAt(6),yAt(6)+dy),c=first.at(xAt(6),yAt(6)+dy+2);
  for(int channel=0;channel<3;++channel)
   scanlineContrast=std::max(scanlineContrast,std::abs(2*b[channel]-a[channel]-c[channel]));
 }
 T::expect(std::abs(holoL[0]-holoR[0])+std::abs(holoL[1]-holoR[1])+std::abs(holoL[2]-holoR[2])>38&&scanlineContrast>18,
           "Hologram lacks chromatic sweep and scanline contrast");
 T::expect(changed.at(xAt(4)+9,yAt(4)+6)==first.at(xAt(4)+9,yAt(4)+6),"Reduced motion did not freeze liquid");
 T::step(w,G::Input{26});
 for(int n=0;n<12;++n)show(w,{-1,G::Pointer::none,0,0,.1f});
 const auto later=capture("flowing.ppm");
 int liquidPixels=0;
 for(int dy=-35;dy<=35;dy+=3)for(int dx=-49;dx<=49;dx+=3){
  const auto a=first.at(xAt(4)+dx,yAt(4)+dy),b=later.at(xAt(4)+dx,yAt(4)+dy);
  if(std::abs(a[0]-b[0])+std::abs(a[1]-b[1])+std::abs(a[2]-b[2])>45)++liquidPixels;
 }
 T::expect(liquidPixels>45,"Liquid did not refract moving waves over its underlay");
 for(unsigned i=0;i<7;++i){
  T::click(w,float(xAt(i)),float(yAt(i)));
  const auto action=w.takeAction();
  T::expect(action&&action->tensor==ids[i]&&action->code==100+i,"Material changed shared button hit behavior");
  std::cout<<"PASS: "<<specs[i].name<<" rendered and accepted a click\n";
 }
 T::expect(w.validationErrors()==0,"Vulkan validation errors");
 std::cout<<"PASS: parameter validation, live acrylic blur, liquid motion, and reduced motion\n";
 checkLiquidGlass(assets,tmp.dir,validate);
 return 0;
}

int main(int argc,char** argv){
 try{
  fs::path capture;
  bool verify=false,validate=false,still=false,wood=false;
  int frames=0;
  for(int j=1;j<argc;++j){
   std::string arg=argv[j];
   if(arg=="--self-test")verify=true;
   else if(arg=="--validate")validate=true;
   else if(arg=="--wood")wood=true;
   else if(arg=="--still")still=true;
   else if(arg=="--frames"&&j+1<argc)frames=std::stoi(argv[++j]);
   else if(arg=="--capture"&&j+1<argc)capture=argv[++j];
   else throw std::invalid_argument("Use --wood, --self-test, --validate, --still, --frames N, or --capture FILE.");
  }
  if(frames<0)throw std::invalid_argument("Negative frame count");
  if(!capture.empty()&&frames==0)frames=1;
  const auto assets=G::Runtime::executableDirectory(argv[0]);
  if(wood)return woodLab(assets,validate,verify,still,frames,capture);
  if(verify)return selfTest(assets,validate);

  S::Scene scene({0,still,{},false});
  const auto bgField=scene.colorField({C::Axis::surfaceU,{{0,{.09f,.15f,.28f}},{.53f,{.19f,.16f,.32f}},{1,{.33f,.17f,.24f}}}});
  auto tray=flat({430,357,756,438,-72},{.11f,.16f,.24f},28);
  C::bind(tray,bgField);scene.add(tray);
  text(scene,433,53,738,102,"S P A T I A L U I   /   T E N S O R   S U R F A C E S",12,S::Align::left);
  text(scene,433,95,738,102,"Material Lab",43,S::Align::left);
  text(scene,433,129,738,102,"Seven new surfaces. One renderer.",16,S::Align::left);
  for(unsigned tile : {0u,4u,7u}){
   const auto x=float(xAt(tile)),y=float(yAt(tile));
   for(int k=-5;k<=5;++k){
    const float v=float(k+5)/10.f;
    auto bar=flat({x+v*134.f-67.f,y,5.f+v*5.f,150,-55},
       {(.20f+.68f*v),(.75f-.40f*v),(.90f-.35f*v)},2);
    S::set(bar,S::field::roll,.16f);
    scene.add(bar);
   }
  }
  std::array<S::Id,8> swatches{};
  for(unsigned i=0;i<swatches.size();++i){
   const auto x=float(xAt(i)),y=float(yAt(i));
   auto s=R::button({x,y,159,140,35},0,100+i,specs[i].material);
   S::set(s,S::field::radius,21);S::set(s,S::field::retainFocus,1);
   S::set(s,S::field::shortcut,110.f+float(i));
   swatches[i]=scene.add(s);
   text(scene,x,y+88,165,75,specs[i].name,18);
   auto note=R::label({x,y+111,172,24,76},scene.text(specs[i].note),12);
   S::set(note,S::field::tint,.55f);
   S::set(note,S::field::red,.68f);S::set(note,S::field::green,.75f);S::set(note,S::field::blue,.89f);
   scene.add(note);
  }
  const auto footer=scene.text("Click a swatch or press 1–8 to compare detail.");
  scene.add(R::label({430,625,714,34,98},footer,17));
  text(scene,430,661,725,100,"M   Reduced motion     /     Ctrl+Q   Close",13);
  S::Window w({assets,"SpatialUI | Material Lab","tensor",{},validate,false},std::move(scene));
  int shown=0;
  while(!w.closed()){
   if(!w.frame({},frames&&shown+1==frames?capture:fs::path{}))continue;
   if(const auto action=w.takeAction();action&&action->code>=100&&action->code<108){
    const auto i=action->code-100;
    auto swatch=w.authored(swatches[i]);
    if(i==7){
     const bool clear=S::get(swatch,S::field::material)==float(S::Material::clearGlass);
     S::set(swatch,S::field::material,float(clear?S::Material::glass:S::Material::clearGlass));
     w.setCaption(footer,clear?"Regular glass reference":"Clear glass reference");
    }else{
     const float high=S::get(swatch,S::field::materialDetail)<.75f?.92f:.24f;
     S::set(swatch,S::field::materialDetail,high);
     w.setCaption(footer,std::string(specs[i].name)+(high>.75f?"  /  High detail":"  /  Low detail"));
    }
    w.write(swatches[i],swatch);
   }
   if(frames&&++shown>=frames)break;
  }
  return w.validationErrors()!=0;
 }catch(const std::exception& e){std::cerr<<"Material Lab: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialwoodbutton"></a>

#### SpatialWoodButton

Closed bevelled wood mesh, top-down camera and mechanical press. Run --self-test.

Source: examples/wood_button.cpp. Build target: SpatialWoodButton. Output: bin/materials.

~~~cpp
#include <SpatialUI/Tensor/Recipes.hpp>
#include <SpatialUI/Tensor/Wood.hpp>
#include <SpatialUI/Glass/Testing.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace S=spatialui::tensor;
namespace V=S::viewport;
namespace G=spatialui::glass;
namespace R=S::recipe;
namespace T=G::testing;
namespace fs=std::filesystem;
namespace {
constexpr unsigned start=321;
constexpr float centerX=430,centerY=351;
struct Point {float x,y;};
struct Line {Point a,b;};

// UV face marking: a small play symbol and single-stroke lettering burnt into
// the color map. Grain is retained in the mark; it moves with the physical cap.
constexpr Line cuts[]{
 {{-41,-6},{-41,6}},{{-41,-6},{-30,0}},{{-30,0},{-41,6}},
 {{-10,-5},{-16,-5}},{{-16,-5},{-17,-2}},{{-17,-2},{-10,2}},{{-10,2},{-11,5}},{{-11,5},{-17,5}},
 {{-5,-5},{3,-5}},{{-1,-5},{-1,5}},
 {{7,5},{11,-5}},{{11,-5},{15,5}},{{8.4f,2},{13.6f,2}},
 {{21,5},{21,-5}},{{21,-5},{27,-5}},{{27,-5},{29,-3}},{{29,-3},{27,0}},{{27,0},{21,0}},{{25,0},{29,5}},
 {{34,-5},{42,-5}},{{38,-5},{38,5}}
};
float distance(Point p,Line l){
 const float x=l.b.x-l.a.x,y=l.b.y-l.a.y;
 const float t=std::clamp(((p.x-l.a.x)*x+(p.y-l.a.y)*y)/(x*x+y*y),0.f,1.f);
 return std::hypot(p.x-l.a.x-t*x,p.y-l.a.y-t*y);
}
V::Model makeButton(){
 auto cap=S::wood::textured(S::wood::Tone::dark,{4.2f,1.78f,.39f,.165f});
 // The upper half of this plaque atlas carries face grain. Marks are confined
 // to its center so the long and end grain textures remain untouched.
 auto& albedo=cap.textures[0];
 for(unsigned y=85;y<171;++y)for(unsigned x=95;x<417;++x){
  const Point p{(float(x)-255.5f)*.32f,(float(y)-127.5f)*.32f};
  float d=100.f;
  for(const auto l:cuts)d=std::min(d,distance(p,l));
  const float ink=std::clamp((.75f-d)*2.8f,0.f,1.f);
  if(ink<=0)continue;
  auto& texel=albedo.rgba[y*albedo.width+x];
  const std::uint32_t old=texel;
  for(unsigned c=0;c<3;++c){
   const auto k=c*8;
   auto value=static_cast<std::uint32_t>(std::lerp(float((old>>k)&255u),c==0?15.f:(c==1?8.f:4.f),ink*.92f));
   texel=(texel&~(255u<<k))|(value<<k);
  }
 }
 V::Part seat;
 seat.name="Recessed graphite surround";seat.color={.078f,.091f,.115f};seat.metallic=.48f;seat.roughness=.42f;
 seat.doubleSided=false;
 cap.parts.push_back(seat);
 auto base=cap.triangles;
 for(auto& t:cap.triangles)for(auto& v:t.corners)v.position[1]+=.22f;
 for(auto& t:base){
  t.part=2;
  for(auto& v:t.corners){
   constexpr V::Vec3 scale{1.105f,.58f,1.245f};
   for(unsigned k=0;k<3;++k){v.position[k]*=scale[k];v.normal[k]/=scale[k];}
   const auto norm=std::hypot(v.normal[0],v.normal[1],v.normal[2]);
   for(auto& a:v.normal)a/=norm;
  }
 }
 cap.triangles.insert(cap.triangles.end(),base.begin(),base.end());
 return cap;
}
void frame(S::Window& w,G::Input event,const fs::path& file={}){
 for(int i=0;i<120;++i)if(w.frame(event,file))return;
 throw std::runtime_error("No Vulkan frame");
}
}
int main(int argc,char** argv){
 try{
  fs::path capture;bool test=false,validate=false;
  for(int i=1;i<argc;++i){
   const std::string_view a=argv[i];
   if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--self-test")test=true;
   else if(a=="--validate")validate=true;
   else throw std::invalid_argument("Use --capture FILE.ppm, --self-test, or --validate.");
  }
  S::Scene scene({0,true,{},false});
  V::Settings v;
  v.camera={{0,.23f,0},0,std::numbers::pi_v<float>*.5f,8.03f,30};
  v.grid=false;v.floorHeight=-.015f;v.ambient=.61f;
  v.sky={.21f,.226f,.25f};v.ground={.12f,.13f,.15f};
  v.lights={{{-3.1f,4.4f,-2.f},{1.f,.94f,.81f},153,true,.62f},
            {{3.2f,2.7f,3.f},{.88f,.94f,1.f},34,false}};
  auto model=makeButton();auto rest=model.triangles;auto pressed=rest;
  for(auto& t:pressed)if(t.part==1)for(auto& p:t.corners)p.position[1]-=.087f;
  const auto view=scene.viewport3D(std::move(model),v);
  auto surface=R::viewport3D({centerX,centerY,748,570,20},view,start);
  S::set(surface,S::field::radius,0.f);
  const auto button=scene.add(surface);
  G::Config cfg{G::Runtime::executableDirectory(argv[0]),"SpatialUI | Wooden Start Button","tensor",{},validate};
  S::Window w(std::move(cfg),std::move(scene));
  const G::Input idle{-1,G::Pointer::none,0,0,1.f/60.f};
  if(!capture.empty())frame(w,idle,capture);
  bool down=false;
  unsigned count=0;
  const auto apply=[&]{
   const auto input=w.lastInput();
   const auto hit=w.viewportHit();
   const bool over=hit&&hit->tensor==button&&hit->part==1;
   const bool pointer=input.mouse==G::Pointer::press||input.mouse==G::Pointer::release;
   if(input.mouse==G::Pointer::press&&over){
    down=true;w.setViewportPose(view,pressed);
   }
   if(auto action=w.takeAction();action&&action->code==start&&(!pointer||(down&&over))){
    ++count;std::cout<<"START\n";
   }
   if(input.mouse==G::Pointer::release&&down){
    down=false;w.setViewportPose(view,rest);
   }
  };
  if(test){
   const auto at=[&](G::Pointer p,float x=centerX,float y=centerY){
    frame(w,{-1,p,x,y,1.f/60.f});apply();
   };
   at(G::Pointer::move);
   const auto hit=w.viewportHit();
   T::expect(hit&&hit->part==1&&hit->position[1]>.605f&&std::abs(hit->position[2])<.005f,"Overhead ray missed the wooden face");
   at(G::Pointer::press);
   at(G::Pointer::move);
   const auto lowered=w.viewportHit();
   T::expect(lowered&&lowered->part==1&&lowered->position[1]<hit->position[1]-.08f,"Press did not lower actual mesh geometry");
   at(G::Pointer::release);
   at(G::Pointer::move);
   T::expect(count==1&&w.viewportHit()&&std::abs(w.viewportHit()->position[1]-hit->position[1])<.001f,"Release did not activate once and restore the mesh");
   at(G::Pointer::press,102,160);
   at(G::Pointer::release,102,160);
   T::expect(count==1,"Background unexpectedly activated the button");
   T::expect(w.validationErrors()==0,"Vulkan validation errors in Wooden Start Button");
   std::cout<<"PASS: straight overhead GPU pick, real mesh travel, release and click rejection\n";
  }else if(capture.empty()){
   while(!w.closed())if(w.frame())apply();
  }
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialprism"></a>

#### SpatialPrism

Volumetric Clear Glass, depth tilt and orbital satellites. Use --self-test before claiming input behavior.

Source: examples/prism.cpp. Build target: SpatialPrism. Output: bin/prism.

~~~cpp
#include "SpatialUI/Tensor/Motion.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <vector>

namespace S=spatialui::tensor;namespace R=S::recipe;namespace V=S::vector;
namespace M=S::motion;namespace C=S::color;namespace G=spatialui::glass;
namespace T=G::testing;namespace fs=std::filesystem;
using S::field::opacity;using S::set;using S::get;
constexpr float tau=6.2831853f;

static S::Element solid(R::Bounds bounds,C::RGB color,float corner=0){
 auto e=R::panel(bounds,S::Material::solidColor);C::paint(e,color);set(e,S::field::radius,corner);return e;
}
static S::Element lens(R::Bounds bounds,float depth,uint32_t action,C::RGB tint,float mix=.1f){
 auto e=R::glassOrb(bounds,depth,action);
 set(e,S::field::red,tint.r);set(e,S::field::green,tint.g);set(e,S::field::blue,tint.b);set(e,S::field::tint,mix);
 set(e,S::field::pressDepth,0);
 return e;
}
static std::array<int,3> pixel(const fs::path& path,int x,int y){
 std::ifstream in(path,std::ios::binary);std::string magic;int w=0,h=0,max=0;
 if(!(in>>magic>>w>>h>>max)||magic!="P6"||max!=255||x>=w||y>=h)
  throw std::runtime_error("No valid Prism capture");
 in.get();in.seekg(3*(y*w+x),std::ios::cur);return {in.get(),in.get(),in.get()};
}
static void shot(S::Window& w,const fs::path& path){
 for(int n=0;n<120;++n)if(w.frame(G::Input{-1,G::Pointer::none,0,0,1.f/60},path))return;
 throw std::runtime_error("No Prism frame");
}

static int verify(const fs::path& assets){
 S::Scene scene({0,true,{},false});
 scene.add(solid({430,360,600,410,-70},{.04f,.09f,.25f}));
 for(int j=-6;j<=6;++j)
  scene.add(solid({430.f+16.f*j,360,5,220,-45},j%2==0?C::RGB{.94f,.09f,.06f}:C::RGB{.06f,.83f,.94f}));
 auto orb=lens({430,360,190,172,2},93,51,{.49f,.70f,1.f},.05f);
 set(orb,opacity,0);const auto id=scene.add(orb);
 auto plane=R::button({429,360,190,154,49},0,52,S::Material::opaque);
 set(plane,opacity,0);const auto planeId=scene.add(plane);
 S::Window w({assets,"SpatialUI | Prism checks","tensor"},std::move(scene));
 const auto dir=fs::temp_directory_path()/("spatial-prism-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 struct Clean{fs::path dir;~Clean(){std::error_code ec;fs::remove_all(dir,ec);}} clean{dir};
 if(!fs::create_directory(dir))throw std::runtime_error("Could not create prism captures");
 shot(w,dir/"base.ppm");
 set(orb,opacity,1);w.write(id,orb);
 shot(w,dir/"lens.ppm");
 int warped=0;
 for(int x=346;x<515;x+=4){
  auto a=pixel(dir/"base.ppm",x,350),b=pixel(dir/"lens.ppm",x,350);
  if(std::abs(a[0]-b[0])+std::abs(a[1]-b[1])+std::abs(a[2]-b[2])>100)++warped;
 }
 T::expect(warped>9,"Volume did not bend the live colored background");
 set(plane,opacity,1);w.write(planeId,plane);
 T::click(w,430,360);auto center=w.takeAction();
 T::expect(center&&center->code==51,"Front of glass must cross in front of the depth-test plane");
 T::click(w,516,360);auto edge=w.takeAction();
 T::expect(edge&&edge->code==52,"Glass edge must fall behind the same depth-test plane");
 set(plane,opacity,0);w.write(planeId,plane);
 T::click(w,506,430);T::expect(!w.takeAction(),"An ellipsoid cannot be hit in the corner of its bounds");
 T::expect(w.validationErrors()==0,"Vulkan reported errors");
 std::cout<<"PASS: live volumetric refraction, curved-surface depth crossing, and ellipsoid silhouette picking\n";
 return 0;
}

struct Cast {
 S::Id id;
 S::Element source;
 void edit(std::vector<S::Edit>& edits,S::Element e)const{edits.push_back({id,std::move(e)});}
};
static Cast add(S::Scene& s,S::Element e){return {s.add(e),e};}
static Cast hidden(S::Scene& s,S::Element e){set(e,opacity,0);return add(s,e);}
static void translate(S::Element& e,float x,float y,float z){
 set(e,S::field::x,x);set(e,S::field::y,y);set(e,S::field::z,z);
}

int main(int argc,char** argv){
 try{
  bool test=false,film=false,rays=false,hardware=false,requireHardware=false,hdr=false,validate=false;
  uint32_t benchWidth=0,benchHeight=0,benchCount=0;fs::path capture;
  for(int i=1;i<argc;++i){
   const std::string arg=argv[i];
   if(arg=="--self-test")test=true;
   else if(arg=="--shader-rt")rays=true;
   else if(arg=="--hardware-rt")rays=hardware=true;
   else if(arg=="--require-hardware-rt")rays=hardware=requireHardware=true;
   else if(arg=="--hdr10")hdr=true;
   else if(arg=="--validate")validate=true;
   else if(arg=="--benchmark"&&i+3<argc){
    auto bounded=[](const char* value,uint32_t lo,uint32_t hi){
     size_t used{};const std::string str(value);const auto v=std::stoul(str,&used);
     if(used!=str.size()||v<lo||v>hi)throw std::invalid_argument("PRISM benchmark argument is out of range");
     return uint32_t(v);
    };
    benchWidth=bounded(argv[++i],370,7680);benchHeight=bounded(argv[++i],430,4320);
    benchCount=bounded(argv[++i],1,3600);
   }
   else if((arg=="--sequence"||arg=="--film")&&i+1<argc){film=arg=="--film";capture=argv[++i];}
   else throw std::invalid_argument("Use [--self-test|--sequence DIR|--film DIR|--benchmark W H FRAMES] [--shader-rt|--hardware-rt|--require-hardware-rt] [--hdr10] [--validate]");
  }
  const auto assets=G::Runtime::executableDirectory(argv[0]);
  if(test&&(rays||hdr||validate||benchCount||!capture.empty()))throw std::invalid_argument("--self-test is a standalone PRISM check");
  if(test)return verify(assets);
  if(!capture.empty()&&(benchCount||hdr))throw std::invalid_argument("PRISM PPM capture requires SDR and no benchmark");
  if(!capture.empty())fs::create_directories(capture);
  S::Scene scene({0,false,{},false,rays?S::RayTracing::always:S::RayTracing::off});
  const auto restText=scene.text("ACTIVATE LENS");
  const auto wordmark=scene.text("PRISM");
  const auto hudText=scene.text("A SPATIALUI OPTICS STUDY");
  const auto stateText=scene.text("Click to open the optical volume");
  const auto data=scene.colorField({C::Axis::surfaceU,{{0,{.021f,.12f,.26f}},
     {.37f,{.07f,.22f,.35f}},{.66f,{.20f,.11f,.29f}},{1,{.08f,.13f,.22f}}}});
  auto stage=solid({430,362,750,462,-165},{.05f,.10f,.25f},25);
  C::bind(stage,data);scene.add(stage);
  if(rays)scene.addLight({285,215,350,{.71f,.84f,1.f},1.2f,720,true});
  auto text=[&](float x,float y,float width,float z,S::Text t,float size,S::Align align=S::Align::left){
   auto e=R::label({x,y,width,size+12,z},t,size,align);
   set(e,S::field::pinned,1);return e;
  };
  scene.add(text(430,56,734,120,wordmark,41));
  scene.add(text(430,100,730,120,hudText,11));
  scene.add(text(430,623,700,120,stateText,17,S::Align::center));
  scene.add(text(430,660,705,120,scene.text("1   Open / close     •     2–4   Select a satellite     •     M   Motion     •     Ctrl+Q   Close"),12,S::Align::center));
  const auto axisText=scene.text("OPTICAL BENCH / 01");
  scene.add(text(444,143,703,55,axisText,12));

  for(int j=0;j<23;++j){
   const auto x=93.f+30.6f*float(j);
   const float intensity=j%4==0?.32f:.22f;
   auto rule=solid({x,355,1.f,355,-125},{intensity*.49f,intensity*.78f,intensity});
   set(rule,opacity,.58f);scene.add(rule);
  }
  for(int y=208;y<=525;y+=53){
   auto rule=solid({430,float(y),688,1,-123},{.15f,.29f,.43f});set(rule,opacity,.52f);scene.add(rule);
  }

  // Optical targets beneath the capsule: a bent rainbow, ticks, and type.
  std::array<Cast,11> spectrum;
  for(unsigned j=0;j<spectrum.size();++j){
   const float u=float(j)/10.f;
   auto bar=solid({288.f+28.4f*j,357,7,285,-61},
                  {.15f+.79f*u,.79f-.49f*u,.97f-.29f*u},2);
   set(bar,S::field::roll,-.32f);set(bar,opacity,.79f);
   if(rays)set(bar,S::field::lighting,float(S::rayGeometry));
   spectrum[j]=add(scene,bar);
  }
  auto opticalWords=R::label({430,352,474,88,-44},scene.text("L U M E N   /   2 6"),29);
  const auto targetWord=add(scene,opticalWords);
  V::Draw circle;circle.move(0,-.96f)
   .curve({.53f,-.96f},{.96f,-.53f},{.96f,0},7).curve({.96f,.53f},{.53f,.96f},{0,.96f},7)
   .curve({-.53f,.96f},{-.96f,.53f},{-.96f,0},7).curve({-.96f,-.53f},{-.53f,-.96f},{0,-.96f},7);
  const auto ringResource=scene.vectorPath(circle.stroke(.009f));
  auto arm=scene.vectorPath(V::Draw{}.move(-.88f,0).line(.88f,0).stroke(.11f));
  std::array<Cast,3> rings;
  for(unsigned i=0;i<rings.size();++i){
   auto ring=M::path({430,348,352.f+64.f*i,342.f+65.f*i,-15.f+float(i)*6},ringResource);
   C::paint(ring,{.36f,.70f,.95f});
   rings[i]=hidden(scene,ring);
  }
  auto orb=lens({430,360,254,78,36},36,1,{.81f,.94f,1.f},.08f);
  set(orb,S::field::shortcut,110);set(orb,S::field::retainFocus,1);
  if(rays)set(orb,S::field::lighting,float(S::rayMirror|S::rayGeometry));
  const auto primary=add(scene,orb);
  auto activation=text(430,360,243,144,restText,15,S::Align::center);
  const auto activationLabel=add(scene,activation);
  const std::array<C::RGB,3> colors{{{.61f,.91f,1.f},{1.f,.63f,.83f},{1.f,.83f,.45f}}};
  std::array<Cast,3> satellites;
  for(unsigned i=0;i<satellites.size();++i){
   auto e=lens({430,360,50,44,20},35,2+i,colors[i],.29f);
   set(e,S::field::shortcut,float(111+i));set(e,S::field::retainFocus,1);
   if(rays)set(e,S::field::lighting,float(S::rayMirror|S::rayGeometry));
   satellites[i]=hidden(scene,e);
  }
  std::array<Cast,12> shards;
  for(unsigned i=0;i<shards.size();++i){
   auto e=M::path({430,360,28,8,112},arm);C::paint(e,colors[i%3]);
   shards[i]=hidden(scene,e);
  }

  std::array<Cast,2> panel;
  std::array<S::Text,2> panelName{scene.text("01 / VOLUME"),scene.text("02 / PARALLAX")};
  for(unsigned i=0;i<panel.size();i++){
   auto e=R::panel({i?690.f:163.f,236.f+float(i)*239.f,192,53,35},S::Material::clearGlass);
   set(e,S::field::radius,13);set(e,S::field::caption,float(panelName[i]));set(e,S::field::fontSize,13);
   set(e,S::field::pinned,1);panel[i]=hidden(scene,e);
  }

  G::Config config{assets,"SpatialUI | PRISM","tensor",{},validate};
  config.uiHardwareRayTracing=hardware;
  if(hdr)config.output=G::OutputMode::hdr10;
  if(benchCount){
   config.gpuTimestamps=true;
   config.offscreen=G::OffscreenExtent{benchWidth,benchHeight};
  }
  S::Window w(config,std::move(scene));
  if(requireHardware&&!w.hardwareRayTracingActive())throw std::runtime_error("Hardware UI ray tracing not available");
  const char* backend=w.hardwareRayTracingActive()?"hardware rays":rays?"shader rays":"rays off";
  if(rays)std::cout<<"PRISM UI backend: "<<backend<<'\n';
  float raw=benchCount?1.f:0.f,phase=0,clock=0,focusPhase=0;bool open=benchCount>0;
  std::array<float,3> focusScale{1,1,1};
  unsigned active=0,frames=0;bool simulatedSelection=false;
  std::array<bool,4> saved{};
  using Clock=std::chrono::steady_clock;
  auto stamp=Clock::now(),benchStart=stamp;
  std::vector<double> elapsedFrames,gpuFrames;
  elapsedFrames.reserve(benchCount);gpuFrames.reserve(benchCount);
  constexpr unsigned warmup=32;
  while(!w.closed()){
   const auto now=std::chrono::steady_clock::now();
   if(benchCount&&frames==warmup)benchStart=now;
   const float dt=benchCount?1.f/60.f:capture.empty()?std::clamp(std::chrono::duration<float>(now-stamp).count(),0.f,.08f):1.f/30;
   stamp=now;
   const bool reduced=w.reducedMotion();
   if(!reduced)clock+=dt;
   raw=reduced?float(open):std::clamp(raw+dt*(open?.70f:-.93f),0.f,1.f);
   const float body=M::ease(raw/.54f,M::Ease::out);
   const float unfold=M::ease((raw-.23f)/.66f);
   const float orbit=M::ease((raw-.42f)/.58f);
   if(!reduced)phase+=dt*(.12f+.65f*orbit);
   focusPhase=std::lerp(focusPhase,float(active)*.47f,reduced?1.f:1.f-std::exp(-6.f*dt));
   const float activePhase=phase+focusPhase;
   // Steady camera easing, with physically ordered foreground/background orbits.
   w.setViews({{reduced?-.06f:body*(.16f*std::sin(activePhase*.64f)-.14f),
                reduced?.08f:body*(.09f+.09f*std::sin(activePhase*.42f)),
                std::lerp(1.f,.93f,unfold)},std::nullopt});
   std::vector<S::Edit> edits;
   edits.reserve(36);
   {
    auto e=primary.source;
    const float swell=reduced?0.f:std::sin(raw*3.14159f)*13.f;
    const float wobble=reduced?0.f:std::sin(clock*2.6f)*2.6f*orbit;
    translate(e,430,360-10*body,36+24*body);
    set(e,S::field::width,std::lerp(254.f,277.f,body)+swell+wobble);
    set(e,S::field::height,std::lerp(78.f,276.f,body)+swell-wobble);
    set(e,S::field::radius,std::lerp(36.f,138.f,body)+swell*.5f);
    set(e,S::field::pitch,(reduced?0.f:std::sin(activePhase*.9f))*.22f*body);
    primary.edit(edits,e);
   }
   {
    auto e=activationLabel.source;set(e,opacity,1.f-M::ease(raw/.16f));activationLabel.edit(edits,e);
    auto word=targetWord.source;set(word,opacity,.53f+.40f*body);targetWord.edit(edits,word);
   }
   for(unsigned j=0;j<spectrum.size();++j){
    auto e=spectrum[j].source;
    const float q=(float(j)-5.f);
    set(e,S::field::x,get(e,S::field::x)+q*7.f*unfold);
    set(e,S::field::z,-61.f-37.f*unfold);
    set(e,S::field::roll,-.32f-.26f*unfold+(reduced?0.f:.04f*std::sin(clock+q*.23f)));
    spectrum[j].edit(edits,e);
   }
   for(unsigned i=0;i<rings.size();++i){
    auto e=rings[i].source;const float t=activePhase*.43f+float(i)*.45f;
    set(e,opacity,unfold*(.53f-.11f*i));
    set(e,S::field::yaw,(.46f*i-.55f)+.35f*std::sin(t));
    set(e,S::field::pitch,.72f+.33f*i+.31f*std::cos(t));
    set(e,S::field::roll,-.32f+.38f*i+phase*.11f);
    rings[i].edit(edits,e);
   }
   for(unsigned i=0;i<satellites.size();++i){
    auto e=satellites[i].source;
    const float theta=activePhase+tau*float(i)/3.f;
    const float distance=181.f+33.f*float(i);
    const float selected=focusScale[i]=std::lerp(focusScale[i],active==i+1?1.23f:1.f,reduced?1.f:1.f-std::exp(-9.f*dt));
    translate(e,430+distance*body*std::cos(theta),350+(55+20*float(i))*body*std::sin(theta),35+175*body*std::sin(theta));
    set(e,opacity,orbit);set(e,S::field::enabled,orbit>.83f?1.f:0.f);
    set(e,S::field::width,(39.f+11.f*i)*selected);
    set(e,S::field::height,(36.f+8.f*i)*selected);
    set(e,S::field::radius,(29.f+6.f*i)*selected);
    satellites[i].edit(edits,e);
   }
   for(unsigned i=0;i<shards.size();++i){
    auto e=shards[i].source;
    const float theta=tau*float(i)/float(shards.size())+.19f;
    const float pulse=M::ease((raw-.12f)/.77f,M::Ease::out);
    const float distance=132+130*pulse+float(i%3)*17.f;
    translate(e,430+distance*std::cos(theta),350+distance*.70f*std::sin(theta),145-54*pulse);
    set(e,opacity,reduced?0.f:(std::sin(pulse*3.14159f)*.8f));
    set(e,S::field::roll,theta);
    shards[i].edit(edits,e);
   }
   for(unsigned j=0;j<panel.size();++j){
    auto e=panel[j].source;
    const float f=M::ease((raw-.45f-.12f*float(j))/.42f,M::Ease::out);
    set(e,opacity,f);
    set(e,S::field::x,get(e,S::field::x)+(j?86.f:-86.f)*(1-f));
    panel[j].edit(edits,e);
   }
   w.apply(edits);
   int checkpoint=-1;
   if(!capture.empty()){
    if(!saved[0]&&frames>=2)checkpoint=0;
    else if(!saved[1]&&raw>.34f&&raw<.65f)checkpoint=1;
    else if(!saved[2]&&raw>=1.f)checkpoint=2;
    else if(!saved[3]&&simulatedSelection&&frames>=90)checkpoint=3;
   }
   const std::array names{"01-capsule.ppm","02-unfold.ppm","03-orbit.ppm","04-retarget.ppm"};
   fs::path shot=checkpoint>=0?capture/names[checkpoint]:fs::path{};
   if(film){
    char frameName[32];std::snprintf(frameName,sizeof(frameName),"frame-%03u.ppm",frames);
    shot=capture/frameName;
   }
   if(!w.frame({},shot))continue;
   ++frames;
   if(benchCount&&frames>warmup){
    (void)w.hovered(); // Finish submission before sampling end-to-end frame time.
    elapsedFrames.push_back(std::chrono::duration<double,std::milli>(Clock::now()-now).count());
    gpuFrames.push_back(w.diagnostics().runtime.gpuRenderMs);
    if(elapsedFrames.size()==benchCount){
     const auto elapsed=std::chrono::duration<double>(Clock::now()-benchStart).count();
     std::sort(elapsedFrames.begin(),elapsedFrames.end());std::sort(gpuFrames.begin(),gpuFrames.end());
     const auto d=w.diagnostics().runtime;
     T::expect(d.width==benchWidth&&d.height==benchHeight,"Unexpected PRISM benchmark framebuffer");
     std::cout<<std::fixed<<std::setprecision(2)<<"PRISM "<<d.width<<"x"<<d.height<<" offscreen, "
       <<backend<<(hdr?", 10-bit PQ":", SDR")<<", "<<benchCount<<" animated frames: "<<benchCount/elapsed
       <<" FPS, p95 "<<elapsedFrames[(benchCount*95+99)/100-1]<<" ms, GPU median "<<gpuFrames[benchCount/2]<<" ms\n";
     break;
    }
   }
   if(checkpoint>=0){
    T::expect(fs::is_regular_file(shot),"Missing showcase capture");
    if(film)fs::copy_file(shot,capture/names[checkpoint],fs::copy_options::overwrite_existing);
    saved[checkpoint]=true;
    if(checkpoint==0)T::expect(w.requestAction(primary.id),"Opening action not available");
    if(checkpoint==2){
     T::expect(w.requestAction(satellites[1].id),"Satellite action not available after reveal");
     simulatedSelection=true;
    }
    if(checkpoint==3){std::cout<<"PASS: capsule, deployment, orbit, and satellite retarget rendered\n";break;}
   }
   if(const auto act=w.takeAction()){
    if(act->code==1){open=!open;active=0;w.setCaption(stateText,open?"Click a satellite to retarget the orbit":"Click to open the optical volume");}
    else if(open&&act->code>=2&&act->code<=4){
     active=act->code-1;
     const std::array status{"Satellite 01  /  cyan glass","Satellite 02  /  rose glass","Satellite 03  /  amber glass"};
     w.setCaption(stateText,status[active-1]);
    }
   }
   if(!capture.empty()&&frames>230)throw std::runtime_error("Showcase sequence did not complete");
  }
  return w.validationErrors()!=0;
 }catch(const std::exception& e){std::cerr<<"PRISM: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialmotionlab"></a>

#### SpatialMotionLab

Vector paths and morphs with explicitly signaled readiness and failure.

Source: examples/motion_lab.cpp. Build target: SpatialMotionLab. Output: bin/motion.

~~~cpp
#include "SpatialUI/Tensor/Motion.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

namespace S=spatialui::tensor;namespace V=S::vector;namespace M=S::motion;
namespace R=S::recipe;namespace C=S::color;namespace G=spatialui::glass;
namespace T=G::testing;namespace fs=std::filesystem;

static V::Pair pillBulb(){
 // Point order is shared: top, right shoulder, neck, base and left shoulder.
 V::Draw a,b;
 a.move(0,-.80f).curve({.66f,-.80f},{.94f,-.78f},{.94f,0},6)
  .curve({.94f,.72f},{.62f,.80f},{0,.80f},6)
  .curve({-.62f,.80f},{-.94f,.72f},{-.94f,0},6)
  .curve({-.94f,-.78f},{-.66f,-.80f},{0,-.80f},6);
 b.move(0,-.95f).curve({.84f,-.95f},{1.f,-.22f},{.61f,.14f},6)
  .curve({.34f,.38f},{.43f,.88f},{0,.88f},6)
  .curve({-.43f,.88f},{-.34f,.38f},{-.61f,.14f},6)
  .curve({-1.f,-.22f},{-.84f,-.95f},{0,-.95f},6);
 return {a.fill(0),b.fill(0)};
}
static S::Element painted(S::Element e,C::RGB color){return C::paint(e,color);}
static S::Id label(S::Scene& scene,float x,float y,float w,float z,std::string_view text,float size){
 return scene.add(R::label({x,y,w,size+10,z},scene.text(text),size));
}
static S::Id shape(S::Scene& s,V::Path p,R::Bounds box,C::RGB rgb){
 return s.add(painted(M::path(box,s.vectorPath(p)),rgb));
}

static int test(const fs::path& assets,bool validate){
 const M::Track bounce{{0,0},{.5f,10},{1,0}};
 T::expect(bounce.at(.5f)==10&&bounce.at(1.5f,true)==10&&bounce.at(.5f,true,true)==0,
           "Timeline key, looping, or reduced motion");
 M::ReadyTransition gate;
 T::expect(gate.start()&&!gate.start(),"Repeated input starts a second transition");
 auto a=gate.tick(.8f);T::expect(a.stage==M::Stage::waiting&&!a.destination&&a.morph==1,"Must wait for real readiness");
 T::expect(!gate.tick(5).destination,"Elapsed time can't reveal unfinished content");
 gate.fail();a=gate.tick(1);T::expect(!a.destination&&a.morph==0&&a.stage==M::Stage::failed,"Failure restores the control");
 gate.start();gate.ready();a=gate.tick(.2f);T::expect(!a.destination&&a.morph>0,"Early readiness cannot skip the morph");
 a=gate.tick(.3f);T::expect(a.stage==M::Stage::bursting&&a.destination,"Ready scene becomes visible during the burst");
 gate.reset();gate.start();a=gate.tick(0,true);T::expect(!a.destination&&a.stage==M::Stage::waiting,"Reduced motion still waits");
 gate.ready();a=gate.tick(0,true);T::expect(a.stage==M::Stage::done&&a.destination,"Reduced-motion handoff completes immediately");

 S::Scene scene({0,true,{},false});
 const auto pair=pillBulb();
 auto base=painted(M::path({430,360,200,200,10},scene.vectorMorph(pair.from,pair.to)),{.93f,.27f,.12f});
 S::set(base,S::field::action,42);const auto id=scene.add(base);
 V::Draw line;line.move(-.88f,.55f).curve({-.51f,-.25f},{.25f,-.85f},{.86f,-.30f});
 const auto stroke=shape(scene,line.stroke(.035f),{430,170,190,130,3},{.18f,.81f,.94f});
 S::Window w({assets,"SpatialUI | Motion Test","tensor",{},validate,false},std::move(scene));
 const auto tmp=fs::temp_directory_path()/("spatial-motion-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 struct Temp{fs::path p;~Temp(){std::error_code e;fs::remove_all(p,e);}} cleanup{tmp};
 if(!fs::create_directory(tmp))throw std::runtime_error("Could not create motion test folder");
 auto pixel=[&](const char* name,int x,int y){
  auto file=tmp/name;
  for(int i=0;i<60;++i)if(w.frame(G::Input{-1,G::Pointer::none,0,0,1.f/60},file))break;
  std::ifstream in(file,std::ios::binary);std::string sig;int width=0,height=0,max=0;
  if(!(in>>sig>>width>>height>>max)||sig!="P6"||width<=x||height<=y||max!=255)
   throw std::runtime_error("Cannot read captured motion frame");
  in.get();in.seekg(3*(y*width+x),std::ios::cur);
  return std::array{in.get(),in.get(),in.get()};
 };
 auto pill=pixel("pill.ppm",430,445);
 T::click(w,430,445);T::expect(!w.takeAction(),"Vector hit testing used the bounding rectangle rather than the contour");
 S::set(base,S::field::morph,1);w.write(id,base);
 auto bulb=pixel("bulb.ppm",430,445);
 T::expect(bulb[0]>pill[0]+80,"GPU path morph did not add the bulb base to the capture");
 T::click(w,430,400);auto hit=w.takeAction();T::expect(hit&&hit->code==42&&hit->tensor==id,"Morph lost the original button action");
 M::Timeline drawing;drawing.bind(stroke,S::field::y,{{0,170},{1,199}});drawing.apply(w,1);
 T::step(w);T::expect(std::abs(w.solved(stroke).y-199)<.05f,"A vector stroke did not animate as a tensor");
 T::expect(w.validationErrors()==0,"Vulkan validation errors");
 std::cout<<"PASS: vector contour pixels and hits, stable morph ID, animated stroke, loops, readiness, failure, reduced motion\n";
 return 0;
}

int main(int argc,char** argv){
 try{
  bool verify=false,validate=false;int frames=0;fs::path capture,sequence;
  for(int j=1;j<argc;++j){
   const std::string arg=argv[j];
   if(arg=="--self-test")verify=true;else if(arg=="--validate")validate=true;
   else if(arg=="--frames"&&j+1<argc)frames=std::stoi(argv[++j]);
   else if(arg=="--capture"&&j+1<argc)capture=argv[++j];
   else if(arg=="--sequence"&&j+1<argc)sequence=argv[++j];
   else throw std::invalid_argument("Use --self-test, --validate, --frames N, or --capture FILE.");
  }
  const auto assets=G::Runtime::executableDirectory(argv[0]);
  if(verify)return test(assets,validate);
  if(frames<0)throw std::invalid_argument("Negative frame count");
  if(!capture.empty()&&!frames)frames=1;
  if(!sequence.empty()){
   if(frames||!capture.empty())throw std::invalid_argument("Sequence mode manages its own captures");
   fs::create_directories(sequence);
  }
  S::Scene scene({0,false,{},false});
  auto backdrop=R::panel({430,367,686,438,-35},S::Material::opaque);
  S::set(backdrop,S::field::radius,29);scene.add(backdrop);
  const auto title=scene.text("Motion Lab");
  scene.add(R::label({430,112,650,53,60},title,46));
  label(scene,430,156,654,80,"A tiny drawing. A button that becomes the transition.",16);

  V::Draw cup;cup.move(-.86f,-.62f).line(.86f,-.62f)
   .curve({.92f,.65f},{.42f,.91f},{0,.91f})
   .curve({-.42f,.91f},{-.92f,.65f},{-.86f,-.62f});
  const auto cupId=shape(scene,cup.fill(),{386,345,119,76,4},{.94f,.65f,.26f});
  V::Draw handle;handle.move(-.53f,-.78f).curve({.94f,-.96f},{.94f,.84f},{-.66f,.65f});
  const auto handleId=shape(scene,handle.stroke(.09f),{453,344,58,41,3},{.97f,.73f,.37f});
  V::Draw steam;steam.move(-.25f,.76f).curve({.95f,.20f},{-.94f,-.14f},{.35f,-.82f});
  auto vapor=shape(scene,steam.stroke(.055f),{388,269,44,81,2},{.87f,.82f,.95f});
  V::Draw pen;pen.move(-.12f,.87f).line(-.18f,-.51f).line(.00f,-.90f).line(.19f,-.52f).line(.23f,.87f).close();
  const auto pencilId=shape(scene,pen.fill(),{514,337,38,112,4},{.48f,.83f,.84f});
  V::Draw sun;sun.move(0,-.78f).curve({.96f,-.78f},{.96f,.78f},{0,.78f}).curve({-.96f,.78f},{-.96f,-.78f},{0,-.78f});
  const auto sunId=shape(scene,sun.fill(),{332,284,55,55,1},{.99f,.76f,.21f});
  const std::array<S::Id,5> art{cupId,handleId,vapor,pencilId,sunId};

  const auto forms=pillBulb();
  auto login=M::path({430,472,239,70,49},scene.vectorMorph(forms.from,forms.to),S::Material::liquid);
  S::set(login,S::field::action,1);S::set(login,S::field::shortcut,110);S::set(login,S::field::retainFocus,1);
  const auto loginText=scene.text("Log in");S::set(login,S::field::caption,float(loginText));
  S::set(login,S::field::fontSize,21);const auto button=scene.add(login);

  // The second screen is prepared before the request, but starts invisible.
  std::array<S::Id,6> destination{};
  auto hidden=[&](S::Element e){S::set(e,S::field::opacity,0);return scene.add(e);};
  std::array<S::Id,3> filament{};
  for(unsigned j=0;j<filament.size();++j)
   filament[j]=hidden(painted(R::panel({430,410.f+6.f*j,32.f-3.f*j,3,54}),{.86f,.93f,.98f}));
  V::Draw ray;
  const auto shard=scene.vectorPath(ray.move(-.74f,0).line(.76f,0).stroke(.14f));
  std::array<S::Id,12> sparks{};
  for(unsigned j=0;j<sparks.size();++j)
   sparks[j]=hidden(painted(M::path({430,367,32,12,57},shard),
                           j%2?C::RGB{.99f,.78f,.40f}:C::RGB{.42f,.81f,.96f}));
  destination[0]=hidden(painted(R::panel({430,372,588,335,31}),{.076f,.17f,.25f}));
  destination[1]=hidden(R::label({430,278,490,45,38},scene.text("Workspace ready"),35));
  destination[2]=hidden(R::label({430,324,485,35,39},scene.text("The scene was prepared before the reveal."),17));
  for(int j=0;j<3;++j){
   auto plate=painted(R::panel({280.f+150.f*float(j),420,134,79,40}),{.14f+.07f*float(j),.35f,.38f+.10f*float(j)});
   S::set(plate,S::field::caption,float(scene.text(std::array{"Notes","Palette","Timeline"}[j])));
   destination[3+j]=hidden(plate);
  }
  auto reset=R::button({430,649,230,48,65},scene.text("2  Reset demo"),2);S::set(reset,S::field::shortcut,111);
  S::set(reset,S::field::retainFocus,1);scene.add(reset);
  const auto status=scene.text("Click Log in or press 1.");
  scene.add(R::label({430,565,630,34,90},status,14));

  S::Window w({assets,"SpatialUI | Motion Lab","tensor",{},validate,false},std::move(scene));
  const M::Track floatUp{{0,0},{.95f,-18},{1.9f,0}}, tilt{{0,-7.f},{1.2f,9.f},{2.4f,-7.f}};
  M::ReadyTransition track;
  bool pending=false;float loadingTime=0,clock=0;int shown=0;M::Stage last=M::Stage::idle;
  std::array<bool,4> captured{};
  constexpr std::array<const char*,4> names{"1-drawing.ppm","2-bulb.ppm","3-burst.ppm","4-ready.ppm"};
  int presented=0;
  auto epoch=std::chrono::steady_clock::now();
  while(!w.closed()){
   const auto now=std::chrono::steady_clock::now();
   const float dt=sequence.empty()?std::clamp(std::chrono::duration<float>(now-epoch).count(),0.f,.1f):1.f/30;
   epoch=now;clock+=dt;
   const bool reduced=w.reducedMotion();
   if(pending&&(loadingTime+=dt)>=1.55f){pending=false;track.ready();}
   const auto f=track.tick(dt,reduced);
   std::vector<S::Edit> edits;
   for(std::size_t i=0;i<art.size();++i){
    auto e=w.authored(art[i]);S::set(e,S::field::opacity,1.f-f.morph);
    if(i==2){S::set(e,S::field::y,269+floatUp.at(clock,true,reduced));S::set(e,S::field::roll,tilt.at(clock,true,reduced)*.01745f);}
    if(i==3)S::set(e,S::field::roll,tilt.at(clock,true,reduced)*.01745f);
    edits.push_back({art[i],e});
   }
   auto value=login;
   const bool clickable=f.stage==M::Stage::idle||f.stage==M::Stage::failed;
   S::set(value,S::field::enabled,clickable?1:0);
   S::set(value,S::field::morph,f.morph);S::set(value,S::field::caption,clickable?float(loginText):0);
   S::set(value,S::field::width,std::lerp(239.f,106.f,f.morph)+155*f.burst);
   S::set(value,S::field::height,std::lerp(70.f,147.f,f.morph)+171*f.burst);
   S::set(value,S::field::y,std::lerp(472.f,367.f,f.morph));
   S::set(value,S::field::opacity,1-f.burst);
   edits.push_back({button,value});
   for(auto id:filament){
    auto e=w.authored(id);
    S::set(e,S::field::opacity,M::ease((f.morph-.69f)/.31f)*(1-f.burst));edits.push_back({id,e});
   }
   for(unsigned j=0;j<sparks.size();++j){
    auto e=w.authored(sparks[j]);const float angle=6.2831853f*float(j)/float(sparks.size());
    const float distance=50.f+(95.f+13.f*float(j%4))*f.burst;
    S::set(e,S::field::x,430.f+distance*std::cos(angle));
    S::set(e,S::field::y,367.f+distance*std::sin(angle));
    S::set(e,S::field::roll,angle);
    S::set(e,S::field::opacity,f.stage==M::Stage::bursting?std::min(1.f,f.burst*8.f)*(1-f.burst):0.f);
    edits.push_back({sparks[j],e});
   }
   for(auto id:destination){
    auto e=w.authored(id);S::set(e,S::field::opacity,f.destination?f.burst:0);edits.push_back({id,e});
   }
   w.apply(edits);
   if(f.stage!=last){
    last=f.stage;
    w.setCaption(status,f.stage==M::Stage::waiting?"Waiting for the workspace, not a fixed transition timer.":
                        f.stage==M::Stage::done?"Ready. Press 2 to replay.":f.stage==M::Stage::idle?"Click Log in or press 1.":"");
   }
   int checkpoint=-1;
   if(!sequence.empty()){
    if(f.stage==M::Stage::idle&&!captured[0])checkpoint=0;
    if(f.stage==M::Stage::waiting&&!captured[1])checkpoint=1;
    if(f.stage==M::Stage::bursting&&f.burst>.30f&&!captured[2])checkpoint=2;
    if(f.stage==M::Stage::done&&!captured[3])checkpoint=3;
   }
   const auto target=checkpoint>=0?sequence/names[checkpoint]:frames&&shown+1==frames?capture:fs::path{};
   if(!w.frame({},target))continue;
   if(checkpoint>=0){
    if(!fs::is_regular_file(target))throw std::runtime_error("Missing animation checkpoint capture");
    captured[checkpoint]=true;
    if(checkpoint==0&&!w.requestAction(button))throw std::runtime_error("Could not activate Login in sequence");
    if(checkpoint==3){
     T::expect(std::all_of(captured.begin(),captured.end(),[](bool b){return b;}),"A transition checkpoint was skipped");
     std::cout<<"PASS: drawing, waiting bulb, burst and prepared destination rendered\n";
     break;
    }
   }
   if(!sequence.empty()&&++presented>=360)throw std::runtime_error("Animation sequence never completed");
   if(const auto action=w.takeAction()){
    if(action->code==1&&track.start()){pending=true;loadingTime=0;}
    if(action->code==2){pending=false;track.reset();}
   }
   if(frames&&++shown>=frames)break;
  }
  return w.validationErrors()!=0;
 }catch(const std::exception& e){std::cerr<<"Motion Lab: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialvectorfilm"></a>

#### SpatialVectorFilm

POSTMARK: complete stock-renderer vector scene, standalone timeline, cues and export. Run --verify.

Source: examples/vector_film.cpp. Build target: SpatialVectorFilm. Output: bin/film.

~~~cpp
#include "SpatialUI/Tensor/Film.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include <array>
#include <cmath>
#include <iostream>

using namespace spatialui::tensor;
namespace V=vector;namespace F=field;namespace E=motion;
using RGB=color::RGB;
constexpr RGB navy{.046f,.071f,.165f}, teal{.23f,.77f,.80f}, milk{.92f,.95f,.99f};
constexpr RGB gold{1.f,.75f,.32f}, rust{.91f,.36f,.30f}, lilac{.54f,.56f,.87f};

static V::Path star(){
 V::Draw p;
 for(int i=0;i<10;++i){
  const auto angle=-1.570796f+i*.6283185f, radius=i%2?.44f:.96f;
  auto x=std::cos(angle)*radius,y=std::sin(angle)*radius;
  if(i==0)p.move(x,y);else p.line(x,y);
 }
 return p.close().fill();
}
static V::Path roof(){
 return V::Draw{}.move(-.97f,.9f).line(-.97f,-.26f).line(-.67f,-.79f)
 .line(-.43f,-.27f).line(-.18f,-.27f).line(.03f,-.92f).line(.31f,-.28f)
 .line(.46f,-.28f).line(.46f,-.64f).line(.58f,-.64f).line(.58f,-.29f)
 .line(.96f,-.29f).line(.96f,.9f).close().fill();
}
static V::Path trail(){
 return V::Draw{}.move(-.96f,-.2f).curve({-.45f,-.93f},{-.15f,.91f},{.27f,.27f})
 .curve({.52f,-.14f},{.69f,-.72f},{.97f,-.27f}).stroke(.033f);
}

int main(int argc,char** argv){
 try{
  film::Film f(45);
  const auto starPath=f.scene().vectorPath(star());
  const auto roofPath=f.scene().vectorPath(roof());
  const auto windPath=f.scene().vectorPath(trail());
  const auto wingPath=f.scene().vectorPath(V::Draw{}.move(-.87f,-.12f)
    .curve({-.37f,-.83f},{.63f,-.77f},{.90f,-.46f})
    .curve({.67f,.62f},{-.48f,.96f},{-.87f,-.12f}).fill());
  const auto kitePath=f.scene().vectorPath(V::Draw{}.move(0,-.92f).line(.88f,.02f)
    .line(.08f,.93f).line(-.88f,.02f).close().fill());

  auto sky=recipe::panel({430,360,900,744,-155},Material::solidColor);
  const auto twilight=f.scene().colorField({color::Axis::surfaceV,
    {{0,{.034f,.044f,.127f}},{.60f,{.14f,.20f,.40f}},{1,{.31f,.23f,.45f}}}});
  color::bind(sky,twilight);f.add(sky);
  const auto band=f.ellipse({427,596,1114,275,-144},{.31f,.25f,.49f});
  f.track(band,F::opacity,{{0,.49f},{18,.36f},{31,.09f},{45,.51f}});
  const auto moon=f.ellipse({661,159,114,114,-123},{.96f,.87f,.64f});
  f.move(moon,{{0,661,165},{16,704,203},{29,662,323},{38,664,212},{45,693,154}});
  const auto halo=f.ellipse({661,165,157,157,-127},{.32f,.38f,.56f});
  f.attach(halo,moon);f.track(halo,F::opacity,{{0,.45f},{24,.59f},{34,.34f},{45,.59f}});
  for(int j=0;j<24;++j){
   const float x=42.f+34.f*j,y=94.f+float((j*43)%187),size=j%5==0?4.f:2.4f;
   const auto dot=f.ellipse({x,y,size,size,-135},j%5==0?gold:milk);
   f.track(dot,F::opacity,{{0,.33f+float(j%4)*.12f},{20,.29f},{38,.73f},{45,.67f}});
  }
  const auto far=f.path({452,593,977,197,-90},roofPath,{.12f,.17f,.32f});
  const auto near=f.path({448,603,947,192,-40},roofPath,navy);
  f.move(far,{{0,452,593},{12,438,604},{18,404,690},{29,372,791},{39,446,603},{45,452,593}});
  f.move(near,{{0,448,603},{12,424,608},{18,364,758},{31,356,810},{39,414,620},{45,448,603}});
  for(int j=0;j<11;++j){
   const auto lamp=f.box({107.f+61.f*j,570.f+float((j*13)%32),8,12,-34},j%2?gold:rust,2);
   f.attach(lamp,near);f.track(lamp,F::opacity,{{0,.85f},{10,.64f},{15,.85f},{45,.85f}});
  }

  const auto courier=f.ellipse({158,501,49,59,23},teal);
  f.move(courier,{{0,158,501},{3,209,468},{6,269,500},{9,332,479},{12,342,489},
    {14.4f,412,392,E::Ease::out},{16.8f,503,276},{19,576,237},{21.2f,383,301,E::Ease::out},
    {23,482,406},{24.6f,613,285},{27,580,200},{31,644,225},{33,492,345},
    {35,406,423},{37,295,482},{39.5f,389,501,E::Ease::out},{45,403,500}});
  f.track(courier,F::roll,{{0,-.17f},{6,.07f},{12,-.10f},{15,-.47f},{19,.12f},
    {21.2f,-1.08f},{22.6f,.72f},{24.5f,-.33f},{29,.12f},{34,.54f},{39.5f,-.09f},{45,0}});
  for(auto item:std::array{f.ellipse({164,491,24,19,25},milk),
                          f.ellipse({170,491,8,8,26},navy),
                          f.path({144,514,43,21,27},wingPath,{.16f,.47f,.65f})})f.attach(item,courier);
  const auto scarf=f.path({130,503,48,17,21},windPath,rust);
  f.attach(scarf,courier);
  f.track(scarf,F::roll,{{0,.04f},{10,-.31f},{17,-.48f},{21,1.34f},{24,-.74f},{32,.21f},{45,-.04f}});

  const auto signal=f.path({373,489,35,35,29},starPath,gold);
  f.move(signal,{{0,373,489},{7.2f,375,485},{9.7f,365,458},{12,379,470},
    {14.4f,450,372},{17,543,263},{19.8f,586,219},{21.3f,450,340},
    {22.7f,529,469},{24.5f,620,265,E::Ease::out},{27,609,165},{30.5f,665,154},
    {32,691,110},{34.5f,704,118},{38,704,118},{45,704,118}});
  f.track(signal,F::roll,{{0,0},{7.2f,-.3f},{12,.4f},{18,1.8f},{23,4.5f},{30,5.7f},{39,6.1f},{45,6.1f}});
  f.track(signal,F::scale,{{0,.72f},{6,.78f},{10.1f,1.1f},{18,.90f},{23,.76f},{31,1.25f},{35,.62f},{45,.74f}});
  const auto shimmer=f.ellipse({373,489,65,65,28},{.47f,.35f,.29f});
  f.attach(shimmer,signal);f.track(shimmer,F::opacity,{{0,.41f},{12,.49f},{22,.25f},{32,.72f},{39,.48f},{45,.52f}});

  const auto kite=f.path({191,436,69,78,19},kitePath,lilac);
  f.attach(kite,courier);f.visible(kite,12.5f,29.9f,.7f);
  f.track(kite,F::roll,{{0,.23f},{16,.27f},{19,.39f},{21,-.7f},{24,.23f},{30,1.44f},{45,1.44f}});
  const auto spar=f.segment({191,405},{191,468},20,2.4f,milk);
  f.attach(spar,courier);f.visible(spar,12.5f,29.9f,.7f);
  const auto leash=f.segment({192,466},{155,503},20,1.9f,milk);
  f.attach(leash,courier);f.visible(leash,12.5f,29.9f,.7f);

  for(int j=0;j<5;++j){
   const auto gust=f.path({456,204.f+j*45.f,410.f+j*28.f,57.f+j*7.f,3.f+j},windPath,
     j%2?lilac:RGB{.60f,.75f,.94f});
   f.visible(gust,18.4f+j*.46f,24.4f+j*.37f,1.1f);
   f.move(gust,{{0,835,204.f+j*45.f},{18.5f,776,208.f+j*45.f},
     {21.1f,400,182.f+j*49.f,E::Ease::out},{24.7f,63,223.f+j*45.f},{45,-340,350}});
   f.track(gust,F::roll,{{0,-.03f},{20,.12f},{24,-.21f},{45,-.21f}});
  }

  const std::array<V::Point,6> points{{{704,118},{667,108},{634,137},{593,113},{563,151},{522,128}}};
  for(unsigned j=1;j<points.size();++j){
   const auto node=f.path({points[j].x,points[j].y,13+float(j%2)*3,13+float(j%2)*3,24},starPath,gold);
   f.visible(node,34.0f+j*.78f,45,0);
   f.track(node,F::opacity,{{0,0},{34.f+j*.78f,0},{34.55f+j*.78f,.86f},{45,1}});
   const auto link=f.segment(points[j-1],points[j],20,1.7f,{.80f,.65f,.54f});
   f.visible(link,34.3f+j*.78f,45,0);
   f.track(link,F::opacity,{{0,0},{34.3f+j*.78f,0},{34.9f+j*.78f,.65f},{45,.72f}});
  }

  const auto title=f.label({425,181,680,78,62},"POSTMARK",59,Align::center,milk);
  const auto subtitle=f.label({425,234,600,31,63},"A   M O O N L I T   D E L I V E R Y",15,Align::center,gold);
  f.visible(title,.4f,5.5f,.70f);f.visible(subtitle,1.1f,5.8f,.70f);
  const auto end=f.label({430,221,650,68,65},"DELIVERED",48,Align::center,milk);
  const auto seal=f.label({430,269,620,32,66},"One star. No return address.",17,Align::center,gold);
  f.visible(end,41.3f,45,.55f);f.visible(seal,42.1f,45,.55f);
  f.say(6.0f,9.3f,267,347,"COURIER","The sky dropped something.");
  f.say(9.5f,12.8f,558,374,"STAR","Do you know the way back?");
  f.say(13.1f,16.1f,250,234,"COURIER","Only the long way.");
  f.say(17.5f,20.7f,644,417,"STAR","Is the wind always this loud?");
  f.say(21.2f,24.9f,635,245,"COURIER","Hold on. I'll let it turn us.");
  f.say(26.0f,29.5f,286,211,"STAR","I can see my place from here.");
  f.say(30.0f,33.7f,239,319,"COURIER","Then this is your stop.");
  f.say(37.4f,40.5f,601,358,"STAR","Look up. I left the light on.");
  return std::move(f).run(argc,argv,"POSTMARK • SpatialUI Vector Film");
 }catch(const std::exception& e){std::cerr<<"POSTMARK: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatiallightinglab"></a>

#### SpatialLightingLab

UI lights and selectable ray backends; use --self-test, then assert a requested hardware path separately.

Source: examples/lighting_lab.cpp. Build target: SpatialLightingLab. Output: bin/lighting.

~~~cpp
#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace S=spatialui::tensor;
namespace R=S::recipe;
namespace G=spatialui::glass;
namespace T=G::testing;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;

struct Lab {
 S::Scene scene;
 S::LightId key,fill;
 S::Id disk;
 S::Text status;
 Lab():scene({0,false,{},false,S::RayTracing::sceneControlled,true}){
  auto label=[&](R::Bounds b,std::string_view text,float size,S::Align align=S::Align::left){
   auto el=R::label(b,scene.text(text),size,align);
   scene.add(el);
  };
  auto card=[&](R::Bounds b,S::color::RGB color,unsigned flags,S::Material material=S::Material::solidColor){
   auto el=R::panel(b,material);S::color::paint(el,color);S::set(el,S::field::material,float(material));
   S::set(el,S::field::tint,1);S::set(el,S::field::lighting,float(flags));
   return el;
  };
  label({432,71,714,140,20},"SPATIALUI  /  LIGHTING LAB",17);
  label({432,118,714,140,20},"Rays on the interface",36);
  label({432,164,714,140,20},"Live lights. Real depth. No app shader.",17);
  scene.add(card({430,385,716,350,-30},{.12f,.17f,.23f},0));
  label({268,238,350,36,10},"01   /   LIGHT & SHADOW",16);
  label({657,238,290,36,10},"02   /   REFLECTION",16);
  auto occluder=card({390,360,76,77,70},{.36f,.74f,.87f},S::rayGeometry|S::unlit);
  S::set(occluder,S::field::shape,float(S::Shape::ellipse));disk=scene.add(occluder);
  auto mirror=card({622,405,150,132,35},{.32f,.37f,.48f},S::rayMirror,S::Material::metal);
  S::set(mirror,S::field::yaw,.45f);S::set(mirror,S::field::materialDetail,.18f);scene.add(mirror);
  scene.add(card({780,405,106,110,160},{1.f,.17f,.36f},S::rayGeometry|S::unlit));
  // Colored card lies outside the mirror at the test pixel; a secondary ray finds it.
  label({293,511,402,42,5},"Blue disk casts a geometric shadow.",15);
  label({657,511,294,42,5},"Tilted metal reflects the pink card.",15);
  const std::array<std::string_view,6> buttons{
   "1  OFF","2  PER SCENE","3  ALWAYS","4  SCENE ON/OFF","5  MOVE LIGHT","6  BACKEND"};
  for(unsigned i=0;i<buttons.size();i++){
   auto e=R::button({136.f+118.f*i,610,112,43,20},scene.text(buttons[i]),i+1,S::Material::neutral);
   S::set(e,S::field::shortcut,float(110+i));
   S::set(e,S::field::lighting,float(S::unlit));scene.add(e);
  }
  status=scene.text("PER SCENE   /   RAYS ON");
  scene.add(R::label({430,667,720,38,25},status,16));
  key=scene.addLight({330,276,225,{1,.79f,.55f},3.f,430,true});
  fill=scene.addLight({694,353,275,{.24f,.47f,1.f},1.1f,295,false});
 }
};
void frame(S::Window& w,const fs::path& capture={}){
 for(int retry=0;retry<30;++retry)if(w.frame({},capture))return;
 throw std::runtime_error("Lighting Lab did not render");
}
struct Pixels {
 int w{},h{};std::vector<unsigned char> p;
 explicit Pixels(const fs::path& f){
  std::ifstream in(f,std::ios::binary);std::string magic;int max=0;
  if(!(in>>magic>>w>>h>>max)||magic!="P6"||w<=0||h<=0||max!=255)throw std::runtime_error("Invalid PPM");
  in.get();p.resize(std::size_t(w)*h*3);
  if(!in.read(reinterpret_cast<char*>(p.data()),std::streamsize(p.size())))throw std::runtime_error("Incomplete PPM");
 }
 std::array<int,3> at(int x,int y)const{
  auto off=3*(std::size_t(y)*w+x);return {p.at(off),p.at(off+1),p.at(off+2)};
 }
 int luma(int x,int y)const{auto c=at(x,y);return c[0]+c[1]+c[2];}
};
void verify(S::Window& w,S::LightId key,S::Id disk,const fs::path& save){
 struct Scratch{
  fs::path path=fs::temp_directory_path()/("spatial-rays-"+std::to_string(Clock::now().time_since_epoch().count()));
  Scratch(){if(!fs::create_directory(path))throw std::runtime_error("Test capture directory unavailable");}
  ~Scratch(){std::error_code err;fs::remove_all(path,err);}
 } tmp;
 w.fixedDelta(1.f/60.f);
 auto light=w.light(key);
 auto dark=light;dark.strength=0;
 w.setRayTracing(S::RayTracing::off);
 w.setSceneRayTracing(true);
 T::expect(!w.rayTracingActive()&&!w.hardwareRayTracingActive(),"Off allowed rays");
 w.setLight(key,dark);
 frame(w,tmp.path/"unlit.ppm");
 w.setLight(key,light);
 frame(w,tmp.path/"direct.ppm");
 w.setRayTracing(S::RayTracing::sceneControlled);
 T::expect(w.rayTracingActive(),"Scene did not enable rays");
 frame(w,tmp.path/"traced.ppm");
 w.setSceneRayTracing(false);
 T::expect(!w.rayTracingActive()&&!w.hardwareRayTracingActive(),"Scene did not turn rays off");
 frame(w,tmp.path/"disabled.ppm");
 w.setRayTracing(S::RayTracing::always);
 T::expect(w.rayTracingActive(),"Always did not override disabled scene");
 frame(w,tmp.path/"always.ppm");
 const Pixels unlit(tmp.path/"unlit.ppm"),direct(tmp.path/"direct.ppm"),traced(tmp.path/"traced.ppm"),
              disabled(tmp.path/"disabled.ppm"),always(tmp.path/"always.ppm");
 // Nominal 860x720; transforms use the same public design coordinates as UI.
 T::expect(direct.w==860&&direct.h==720,"Test needs 860x720 drawable framebuffer");
 T::expect(direct.luma(311,385)>unlit.luma(311,385)+25,"Point light did not light an ordinary tensor");
 T::expect(direct.luma(422,405)>traced.luma(422,405)+25,"Geometric occluder did not shadow a shifted receiver");
 T::expect(traced.luma(308,398)==direct.luma(308,398),"Ray shadow affected a ray that missed the disk");
 auto mirror=traced.at(622,405),plain=direct.at(622,405);
 std::cout<<"mirror on RGB "<<mirror[0]<<","<<mirror[1]<<","<<mirror[2]<<"; off "<<plain[0]<<","<<plain[1]<<","<<plain[2]<<"\n";
 T::expect(mirror[0]>plain[0]+16&&mirror[0]>mirror[1]+15,"Mirror did not reflect off-pixel pink card");
 T::expect(disabled.at(422,405)==direct.at(422,405)&&disabled.at(622,405)==plain,
           "Per-scene Off did not disable shadow and reflection");
 T::expect(always.at(422,405)==traced.at(422,405)&&always.at(622,405)==mirror,
           "Always did not restore shadow and reflection");
 if(w.hardwareRayTracingAvailable()){
  T::expect(w.hardwareRayTracingActive(),"Hardware backend not active with Always");
  w.setHardwareRayTracing(false);
  T::expect(w.rayTracingActive()&&!w.hardwareRayTracingActive(),"Hardware switch disabled all UI rays");
  frame(w,tmp.path/"fallback.ppm");
  const Pixels fallback(tmp.path/"fallback.ppm");
  T::expect(fallback.at(422,405)==traced.at(422,405)&&fallback.at(622,405)==mirror,
            "Hardware result differs from shader fallback");
  w.setHardwareRayTracing(true);
  T::expect(w.hardwareRayTracingActive(),"Hardware switch did not reactivate");
  auto old=w.authored(disk),moved=old;
  S::set(moved,S::field::x,172);w.write(disk,moved);
  frame(w,tmp.path/"moved.ppm");
  T::expect(Pixels(tmp.path/"moved.ppm").luma(422,405)==direct.luma(422,405),
            "Hardware bounds did not follow moved geometry");
  S::set(moved,S::field::opacity,0);w.write(disk,moved);
  frame(w,tmp.path/"hidden.ppm");
  T::expect(Pixels(tmp.path/"hidden.ppm").luma(422,405)==direct.luma(422,405),
            "Hidden Tensor still affected hardware traversal");
  w.write(disk,old);
  frame(w,tmp.path/"restored.ppm");
  T::expect(Pixels(tmp.path/"restored.ppm").at(422,405)==traced.at(422,405),
            "Returned Tensor did not reappear in hardware traversal");
  std::cout<<"Hardware traversal verified against shader fallback; moved and hidden geometry verified\n";
 }
 T::expect(w.validationErrors()==0,"Vulkan validation error");
 if(!save.empty())frame(w,save);
 std::cout<<"Point light, geometric shadow, off-pixel reflection and all ray policies verified\n";
}
int main(int argc,char** argv){
 try{
  bool test=false,validate=false,hdr=false,offscreen=false,animateLight=false,hw=false,requireHw=false;
  int width=860,height=720,frames=0;
  fs::path capture;
  auto requested=S::RayTracing::sceneControlled;
  for(int i=1;i<argc;i++){
   const std::string arg=argv[i];
   if(arg=="--self-test")test=true;
   else if(arg=="--validate")validate=true;
   else if(arg=="--hdr10")hdr=true;
   else if(arg=="--hardware-rt")hw=true;
   else if(arg=="--require-hardware-rt")hw=requireHw=true;
   else if(arg=="--offscreen")offscreen=true;
   else if(arg=="--animate-light")animateLight=true;
   else if(arg=="--capture"&&i+1<argc)capture=argv[++i];
   else if(arg=="--rt=off")requested=S::RayTracing::off;
   else if(arg=="--rt=always")requested=S::RayTracing::always;
   else if(arg=="--rt=scene")requested=S::RayTracing::sceneControlled;
   else if(arg=="--benchmark"&&i+3<argc){width=std::stoi(argv[++i]);height=std::stoi(argv[++i]);frames=std::stoi(argv[++i]);}
   else throw std::invalid_argument("Use [--self-test] [--validate] [--capture FILE] [--hdr10] [--hardware-rt|--require-hardware-rt] [--offscreen] [--animate-light] [--rt=off|scene|always] [--benchmark WIDTH HEIGHT FRAMES]");
  }
  if(width<370||height<430||width>7680||height>4320||frames<0||frames>3600)
   throw std::invalid_argument("Benchmark size or frame count out of range");
  if(offscreen&&!frames&&!test)throw std::invalid_argument("--offscreen requires --benchmark or --self-test");
  Lab lab;
  G::Config cfg{G::Runtime::executableDirectory(argv[0]),"SpatialUI | Lighting Lab","tensor",{},validate,false};
  cfg.gpuTimestamps=frames>0;
  cfg.uiHardwareRayTracing=hw;
  if(offscreen)cfg.offscreen=G::OffscreenExtent{uint32_t(width),uint32_t(height)};
  if(hdr&&!test)cfg.output=G::OutputMode::hdr10;
  S::Window w(cfg,std::move(lab.scene));
  if(requireHw&&!w.hardwareRayTracingAvailable())throw std::runtime_error("Hardware UI ray tracing not available");
  auto backend=[&]{return !w.rayTracingActive()?"RAYS OFF":w.hardwareRayTracingActive()?"HARDWARE RAYS":"SHADER RAYS";};
  std::cout<<"UI ray backend: "<<backend()<<'\n';
  if(test){verify(w,lab.key,lab.disk,capture);return 0;}
  auto sync=[&]{w.setCaption(lab.status,std::string(requested==S::RayTracing::off?"OFF":requested==S::RayTracing::always?"ALWAYS":"PER SCENE")+"   /   "+backend());};
  w.setRayTracing(requested);sync();
  if(frames){
   if(!offscreen)w.resize(width,height);
   for(int i=0;i<24;++i)frame(w);
   const auto info=w.diagnostics().runtime;
   if(int(info.width)!=width||int(info.height)!=height)throw std::runtime_error("WSI did not allocate the requested framebuffer");
   std::vector<double> ms,gpu;ms.reserve(std::size_t(frames));gpu.reserve(std::size_t(frames));
   const auto start=Clock::now();
   auto moving=w.light(lab.key);
   const float homeX=moving.x;
   for(int k=0;k<frames;k++){
    const auto begin=Clock::now();
    if(animateLight){moving.x=homeX+135.f*std::sin(float(k)*.036f);w.setLight(lab.key,moving);}
    frame(w);
    gpu.push_back(w.diagnostics().runtime.gpuRenderMs);
    ms.push_back(std::chrono::duration<double,std::milli>(Clock::now()-begin).count());
   }
   (void)w.hovered(); // Wait for the last submitted frame before measuring throughput.
   const auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();
   std::sort(ms.begin(),ms.end());std::sort(gpu.begin(),gpu.end());
   auto q=[&](double frac){return ms[std::size_t(std::ceil(double(ms.size())*frac))-1];};
   std::cout<<std::fixed<<std::setprecision(2)<<info.width<<"x"<<info.height<<(offscreen?" offscreen framebuffer, ":" native swapchain framebuffer, ")
    <<backend()<<(animateLight?", moving light, ":", ")<<(info.hdr10Active?"PQ HDR10":offscreen&&hdr?"10-bit PQ render only":"SDR")<<", "<<frames
    <<" frames, "<<double(frames)/elapsed<<" FPS, median "<<q(.5)<<" ms, p95 "<<q(.95)<<" ms, GPU median "<<gpu[gpu.size()/2]<<" ms"
    <<(info.hdrMetadataActive?", static HDR metadata submitted":"")<<'\n';
   if(!capture.empty())frame(w,capture);
   return w.validationErrors()?1:0;
  }
  bool scene=true,moved=false,useHardware=hw;
  while(!w.closed()){
   if(!w.frame())continue;
   if(auto action=w.takeAction()){
    switch(action->code){
     case 1:requested=S::RayTracing::off;break;
     case 2:requested=S::RayTracing::sceneControlled;break;
     case 3:requested=S::RayTracing::always;break;
     case 4:scene=!scene;w.setSceneRayTracing(scene);break;
     case 5:{moved=!moved;auto l=w.light(lab.key);l.x=moved?480.f:330.f;w.setLight(lab.key,l);break;}
     case 6:useHardware=!useHardware;w.setHardwareRayTracing(useHardware);break;
    }
    w.setRayTracing(requested);sync();
   }
  }
  return w.validationErrors()?1:0;
 }catch(const std::exception& e){std::cerr<<"Lighting Lab: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialviewport3d"></a>

#### SpatialViewport3D

ORBIT: viewport mesh lighting, textures, picking and animation. Use --info for portable import verification; defaults reference staged model assets.

Source: examples/viewport3d.cpp. Build target: SpatialViewport3D. Output: bin/viewport.

~~~cpp
#include <SpatialUI/Tensor/Recipes.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace spatialui;
using namespace spatialui::tensor;
namespace vp=spatialui::tensor::viewport;
namespace fs=std::filesystem;

namespace {
constexpr unsigned orbitAction=1,lightAction=2,shadowAction=3,dockAction=4,resetAction=5,detailAction=6,playAction=7,clipAction=8,seekAction=9;
void require(bool value,const char* why){if(!value)throw std::runtime_error(why);}
std::vector<char> read(const fs::path& p){
 std::ifstream in(p,std::ios::binary);
 if(!in)throw std::runtime_error("Cannot read test capture");
 return {std::istreambuf_iterator<char>(in),{}};
}
std::string asciiCaption(std::string_view name){
 std::string text;
 for(unsigned char c:name){
  if(c>=32&&c<127&&text.size()<50)text+=char(c);
  else if(c>=128&&(text.empty()||text.back()!=' '))text+=' ';
 }
 return text.empty()?"Selected part":text;
}
struct Lab {
 Window window;
 Id pane,cover;
 vp::Id model,reference;
 Text status;
 vp::Settings initial;
 bool docked=false,alternate=false,high=true;
 vp::OrbitGesture gesture;
 const vp::Asset* asset=nullptr;
 bool playing=true;
 unsigned clip=0;
 double playhead=0,accumulator=0;
 void sample(double time){window.setViewportPose(model,asset->pose(clip,time));}
 void advance(){
  if(!asset||!playing||asset->clips.empty()||window.reducedMotion())return;
  const auto dt=std::clamp(double(window.lastInput().delta),0.,.15);
  playhead+=dt;accumulator+=dt;
  if(accumulator>=1./30.){sample(playhead);accumulator=0;}
 }
 Lab(glass::Config cfg,Scene scene,Id a,Id b,vp::Id m,vp::Id ref,Text text,vp::Settings settings)
  :window(std::move(cfg),std::move(scene)),pane(a),cover(b),model(m),reference(ref),status(text),initial(std::move(settings)){}
 void dock(){
  auto e=window.authored(pane);
  docked=!docked;
  set(e,field::x,docked?267.f:373.f);set(e,field::y,docked?303.f:370.f);
  set(e,field::width,docked?400.f:612.f);set(e,field::height,docked?294.f:426.f);
  set(e,field::yaw,docked?-.19f:0.f);set(e,field::roll,docked?-.035f:0.f);
  window.write(pane,e);
 }
 void stepInput(){
  const auto raw=window.lastInput();
  auto s=window.viewportSettings(model);
  if(gesture.update(s.camera,raw,window.hovered()==pane)){
   window.setViewport(model,s);
  }
  if(auto action=window.takeAction()){
   if(action->code==orbitAction&&raw.mouse==glass::Pointer::release){
    const auto h=window.viewportHit();
    s.selectedPart=h&&h->tensor==pane?h->part:0;
    window.setViewport(model,s);
    window.setCaption(status,s.selectedPart?asciiCaption(window.viewportModel(model).parts.at(s.selectedPart-1).name):"No mesh selected");
   }else if(action->code==lightAction){
    alternate=!alternate;
    s.lights[0].position[0]=std::abs(s.lights[0].position[0])*(alternate?1.f:-1.f);
    s.lights[0].position[2]=std::abs(s.lights[0].position[2])*(alternate?-.7f:1.f);
    window.setViewport(model,s);
   }else if(action->code==shadowAction){
    s.lights[0].shadows=!s.lights[0].shadows;window.setViewport(model,s);
   }else if(action->code==dockAction)dock();
   else if(action->code==resetAction){window.setViewport(model,initial);alternate=false;high=true;window.setCaption(status,"Click a rover part");}
   else if(action->code==playAction&&asset&&!asset->clips.empty()){playing=!playing;if(playing)window.setReducedMotion(false);}
   else if(action->code==seekAction&&asset&&!asset->clips.empty()){playing=false;playhead+=.25;sample(playhead);}
   else if(action->code==clipAction&&asset&&!asset->clips.empty()){
    clip=(clip+1)%unsigned(asset->clips.size());playhead=0;sample(0);
    window.setCaption(status,asciiCaption(asset->clips[clip].name));
   }
   else if(action->code==detailAction){high=!high;s.resolution=high?initial.resolution:240;window.setViewport(model,s);}
  }
 }
 void test(const fs::path& target){
  const auto before=target/"orbit-start.ppm";
  require(window.frame(glass::Input{-1,glass::Pointer::move,373,370},before),"First frame failed");
  auto dims=window.viewportExtent(model), refDims=window.viewportExtent(reference);
  require(dims.width>=600&&dims.height>=420&&refDims.width>100&&refDims.width<250,"Independent viewport dimensions differ");
  auto initialPixels=read(before);
  require(initialPixels.size()>200000,"No composite capture");
  auto hit=window.viewportHit();
  require(hit&&hit->tensor==pane&&hit->viewport==model&&hit->part>0&&hit->distance>0,"GPU picking missed the mesh");
  window.frame(glass::Input{-1,glass::Pointer::press,373,370});stepInput();
  window.frame(glass::Input{-1,glass::Pointer::release,373,370});stepInput();
  auto s=window.viewportSettings(model);
  require(s.selectedPart==hit->part,"Mesh click did not select picked part");

  // A front Tensor blocks the geometry hit; hiding it restores the same mesh.
  auto e=window.authored(cover);set(e,field::opacity,1.f);window.write(cover,e);
  window.frame(glass::Input{-1,glass::Pointer::move,373,370});
  require(!window.viewportHit(),"A covered mesh received a hit");
  set(e,field::opacity,0.f);window.write(cover,e);
  window.frame(glass::Input{-1,glass::Pointer::move,373,370});
  require(window.viewportHit().has_value(),"Uncovered mesh failed to receive a hit");

  // At identical camera/light pose only shadow visibility is different.
  const auto shadowOn=target/"orbit-shadows.ppm",shadowOff=target/"orbit-no-shadows.ppm";
  const auto quiet=glass::Input{-1,glass::Pointer::move,670,640,.016f};
  window.setReducedMotion(true);
  window.frame(quiet);window.frame(quiet,shadowOn);
  s.lights[0].shadows=false;window.setViewport(model,s);
  window.frame(quiet,shadowOff);
  auto aa=read(shadowOn),bb=read(shadowOff);
  require(aa.size()==bb.size(),"Shadow captures have different sizes");
  std::size_t pixels=0;
  for(std::size_t i=0;i<aa.size();++i)if(std::abs(int((unsigned char)aa[i])-int((unsigned char)bb[i]))>14)++pixels;
  require(pixels>1200,"Cast shadow toggle did not materially change the image");

  window.frame(glass::Input{-1,glass::Pointer::press,373,370});stepInput();
  window.frame(glass::Input{-1,glass::Pointer::move,443,392});stepInput();
  window.frame(glass::Input{-1,glass::Pointer::release,448,392});stepInput();
  require(std::abs(window.viewportSettings(model).camera.yaw-s.camera.yaw)>.2f,"Pointer drag did not orbit");
  const fs::path orbit=target/"orbit-moved.ppm";
  window.frame(quiet,orbit);
  require(read(orbit)!=initialPixels,"Orbit did not change image");
  auto zoom=quiet;zoom.x=373;zoom.y=370;zoom.scrollY=2;
  const auto distance=window.viewportSettings(model).camera.distance;
  window.frame(zoom);stepInput();
  require(window.viewportSettings(model).camera.distance<distance,"Wheel did not zoom");

  dock();
  window.frame(quiet);
  auto dock=window.viewportExtent(model);
  require(dock.width<dims.width&&dock.height<dims.height,"Dock did not resize backing viewport");
  window.resize(1030,860);
  for(int i=0;i<5;++i)window.frame(quiet);
  require(window.viewportExtent(model).width>dock.width,"Framebuffer resize did not increase viewport pixel density");
  require(window.viewportExtent(reference).width>refDims.width,"Independent reference did not resize");
  vp::Model edit;
  edit.parts.push_back({"Test card",{.19f,.79f,.68f},0,.45f,0});
  edit.triangles.push_back({{{{{-2,0,0},{0,0,1},{}},{{2,0,0},{0,0,1},{}},{{0,2,0},{0,0,1},{}}}},1});
  const auto current=window.viewportSettings(model);
  try{window.replaceViewportModel(model,{},current);throw std::runtime_error("Accepted invalid live model");}
  catch(const std::invalid_argument&){}
  require(window.viewportModel(model).parts.size()>10,"Invalid replacement modified the original");
  auto next=current;next.camera={{0,.55f,0},0,0,4,40};
  window.replaceViewportModel(model,std::move(edit),next);
  require(window.viewportSettings(model).selectedPart==0,"Selection not cleared on replacement");
  window.frame(quiet);
  auto pose=window.solved(pane);
  window.frame(glass::Input{-1,glass::Pointer::move,pose.x,pose.y});
  const auto replacement=window.viewportHit();
  require(replacement&&replacement->part==1&&std::abs(replacement->position[2])<.003f,"Replacement geometry was not picked");
  require(window.viewportModel(reference).parts.size()>10,"Other viewport was changed by replacement");
  require(window.validationErrors()==0,"Vulkan validation errors");
  std::cout<<"PASS: imported GLB with embedded color texture; multiple viewport targets; GPU mesh picks, selection and occlusion; verified shadows, orbit, zoom, docking, framebuffer resize and transactional geometry replacement.\n";
 }
};
}

int main(int argc,char** argv)try{
 const auto assets=glass::Runtime::executableDirectory(argv[0]);
 fs::path source=assets/"orbit-rover.glb",capture;
 bool test=false,assetTest=false,validate=false,external=false,rayTracing=false;
 double atPose=-1;
 int variant=-1,requestedClip=-1;bool info=false;
 for(int i=1;i<argc;++i){
  std::string arg=argv[i];
  if(arg=="--model"&&i+1<argc){source=argv[++i];external=true;}
  else if(arg=="--capture"&&i+1<argc)capture=argv[++i];
  else if(arg=="--self-test")test=true;
  else if(arg=="--asset-self-test")assetTest=true;
  else if(arg=="--pose"&&i+1<argc)atPose=std::stod(argv[++i]);
  else if(arg=="--validate")validate=true;
  else if(arg=="--rt")rayTracing=true;
  else if(arg=="--info")info=true;
  else if(arg=="--clip"&&i+1<argc){requestedClip=std::stoi(argv[++i]);require(requestedClip>=0,"Clip number must be nonnegative");}
  else if(arg=="--variant"&&i+1<argc){variant=std::stoi(argv[++i]);require(variant>=0,"Variant number must be nonnegative");}
  else throw std::runtime_error("Use --model FILE, --info, --clip N, --variant N, --capture FILE.ppm, --pose SECONDS, --self-test, --asset-self-test, --rt, or --validate");
 }
 if(assetTest&&!external){source=assets/"rig-prism.glb";external=true;}
 auto opened=vp::openAsset(source);
 if(info){
  std::cout<<source.filename()<<": "<<opened.model.triangles.size()<<" triangles, "<<opened.model.parts.size()<<" parts, "<<opened.model.textures.size()<<" textures\n";
  for(const auto& rig:opened.rigs){
   std::cout<<"Rig "<<rig.name<<":";
   for(const auto& j:rig.joints)std::cout<<" "<<j;
   std::cout<<"\n";
  }
  for(size_t i=0;i<opened.clips.size();++i)std::cout<<"Clip "<<i<<": "<<opened.clips[i].name<<" ("<<opened.clips[i].seconds<<" s)\n";
  for(size_t i=0;i<opened.variants.size();++i)std::cout<<"Variant "<<i<<": "<<opened.variants[i].name<<"\n";
  return 0;
 }
 auto model=variant>=0?opened.variant(unsigned(variant)):opened.model;
 if(test)require(!external&&model.parts.size()>10&&model.textures.size()==1&&model.triangles.size()>700,"Unexpected demo asset");
 vp::Settings settings;
 settings.camera={{0,.67f,0},.62f,.34f,5.4f,36};
 settings.resolution=900;settings.exposure=1.18f;
 settings.lights={{{-3.8f,5.4f,4.f},{1.f,.86f,.69f},98,true,.57f},{{3.2f,2.8f,-3.2f},{.33f,.67f,1.f},24,false}};
 if(external){
  settings.camera=vp::fit(model);
  float floor=model.triangles.front().corners[0].position[1];
  for(const auto& t:model.triangles)for(const auto& v:t.corners)floor=std::min(floor,v.position[1]);
  settings.floorHeight=floor;
  const auto scale=settings.camera.distance/5.4f;
  for(auto& light:settings.lights){
   for(int j=0;j<3;++j)light.position[j]=std::clamp(settings.camera.target[j]+scale*light.position[j],-99999.f,99999.f);
   light.power=std::min(light.power*scale*scale,100000.f);
   light.radius=std::min(light.radius*scale,10000.f);
  }
 }
 Scene scene({0,false,{},false});
 auto preview=settings;preview.camera.yaw=-.85f;preview.camera.pitch=.64f;preview.camera.distance*=1.12f;preview.resolution=270;
 auto reference=scene.viewport3D(model,preview),main=scene.viewport3D(std::move(model),settings);
 auto caption=[&](std::string_view text,float x,float y,float w,float size,Align align=Align::left){
  const auto id=scene.text(text);
  scene.add(recipe::label({x,y,w,36,70},id,size,align));
  return id;
 };
 auto chrome=recipe::panel({430,356,790,610,-8},Material::clearGlass);
 set(chrome,field::radius,35);
 scene.add(chrome);
 caption("ORBIT   /   MODEL WORKBENCH",305,90,475,28);
 caption("TENSOR SYSTEMS",724,91,178,14,Align::right);
 caption("01   PERSPECTIVE",206,132,238,14);
 caption("02   REFERENCE",748,170,161,14);
 auto e=recipe::viewport3D({373,370,612,426,6},main,orbitAction);
 set(e,field::radius,24);set(e,field::response,13);
 const auto pane=scene.add(e);
 auto side=recipe::viewport3D({746,253,110,122,7},reference);set(side,field::radius,14);
 scene.add(side);
 caption("SELECTED PART",748,360,147,13);
 auto status=caption("Click a model part",749,398,143,16);
 if(!opened.clips.empty())caption(std::to_string(opened.clips.size())+" clips / "+std::to_string(opened.rigs.size())+" rigs",748,428,145,13);
 auto button=[&](std::string_view title,float x,unsigned action,int shortcut,float y=612.f,float width=133.f){
  auto e=recipe::button({x,y,width,36,15},scene.text(title),action,Material::glass);
  set(e,field::fontSize,17);set(e,field::shortcut,float(shortcut));scene.add(e);
 };
 button("1  Relight",143,lightAction,110);button("2  Shadows",287,shadowAction,111);button("3  Dock",431,dockAction,112);
 button("4  Reset",575,resetAction,113);button("5  Detail",719,detailAction,114);
 if(!opened.clips.empty()){
  button("6 Play / pause",744,playAction,115,478,124);
  button("7 Next clip",744,clipAction,116,522,124);
  button("8 Step",744,seekAction,117,566,124);
 }
 caption("DRAG TO ORBIT     /     SCROLL TO ZOOM     /     CLICK TO SELECT",430,676,680,14,Align::center);
 auto cover=recipe::panel({373,370,210,130,200},Material::opaque);
 set(cover,field::opacity,0.f);set(cover,field::blocks,1.f);
 auto coverId=scene.add(cover);
 glass::Config config{assets,"SpatialUI | ORBIT Model Workbench","tensor",{},validate,false};
 config.viewportRayTracing=rayTracing;
 Lab lab(std::move(config),std::move(scene),pane,coverId,main,reference,status,settings);
 if(rayTracing){
  lab.window.frame();
  std::cout<<"Viewport shadows: "<<(lab.window.viewportRayTracingActive()?"Vulkan ray queries":"software BVH fallback")<<"\n";
 }
 lab.asset=&opened;
 if(requestedClip>=0){require(size_t(requestedClip)<opened.clips.size(),"Clip number out of bounds");lab.clip=unsigned(requestedClip);}
 if(atPose>=0){
  require(!opened.clips.empty(),"Model has no animation to pose");
  lab.window.setViewportPose(main,opened.pose(lab.clip,atPose,false));
 }
 if(assetTest){
  require(!opened.clips.empty()&&!opened.rigs.empty(),"Expected a rigged model with animation clips");
  std::vector<vp::Triangle> center,changed;
  double moment=0;
  unsigned selectedClip=0;
  const auto detectable=std::max(.000001f,vp::fit(opened.model).distance*.0005f);
  std::vector<unsigned> priority;
  if(requestedClip>=0)priority.push_back(lab.clip);
  else{
   for(unsigned i=0;i<opened.clips.size();++i)if(opened.clips[i].name.find("Wiggle")!=std::string::npos)priority.push_back(i);
   for(unsigned i=0;i<opened.clips.size();++i)if(std::ranges::find(priority,i)==priority.end())priority.push_back(i);
  }
  for(unsigned clip:priority){
   if(!changed.empty())break;
   center=opened.pose(clip,0,false);
   for(auto frac:{.25,.47,.66,.88}){
    moment=opened.clips[clip].seconds*frac;changed=opened.pose(clip,moment,false);
    require(changed.size()==center.size(),"Animation changed topology");
    float delta=0;
    for(size_t i=0;i<center.size();++i)for(unsigned j=0;j<3;++j)for(unsigned k=0;k<3;++k)
      delta=std::max(delta,std::abs(center[i].corners[j].position[k]-changed[i].corners[j].position[k]));
    if(delta>detectable){selectedClip=clip;break;}
    changed.clear();
   }
  }
  require(!changed.empty(),"Animatable fixture did not deform");
  if(source.filename()=="rig-prism.glb"){
   require(opened.rigs[0].joints.size()==2&&std::abs(changed[2].corners[2].position[2]-.46f)<.002f,
           "glTF cubic morph or two-bone skin evaluated incorrectly");
   const auto& foil=opened.model.parts.at(0);
   require(foil.alphaMode==vp::Alpha::mask&&foil.maps[vp::normal].texture&&foil.maps[vp::metalRough].texture&&
           foil.maps[vp::baseColor].uvSet==1&&foil.clearcoat>0&&foil.emissiveStrength>1&&foil.anisotropy>0&&foil.iridescence>0&&
           opened.model.parts.at(1).alphaMode==vp::Alpha::blend&&opened.model.parts.at(1).transmission>0&&
           opened.variants.size()==1&&opened.variant(0).parts.at(0).unlit,"glTF material fields not imported");
  }
  auto dir=fs::temp_directory_path();
  auto a=dir/("spatialui-rig-"+source.stem().string()+"-rest.ppm"),b=dir/("spatialui-rig-"+source.stem().string()+"-pose.ppm");
  lab.window.setReducedMotion(true);
  lab.window.setViewportPose(main,std::move(center));
  auto input=glass::Input{-1,glass::Pointer::move,662,643,.016f};
  require(lab.window.frame(input,a),"Rig rest capture failed");
  lab.window.setViewportPose(main,std::move(changed));
  require(lab.window.frame(input,b),"Rig pose capture failed");
  const auto poseFrame=read(b);
  require(read(a)!=poseFrame,"GPU captured the same frame after the pose update");
  if(!opened.variants.empty()&&variant<0){
   auto v=opened.variant(0);v.triangles=lab.window.viewportModel(main).triangles;
   lab.window.replaceViewportModel(main,std::move(v),settings);
   auto variantFrame=dir/("spatialui-rig-"+source.stem().string()+"-variant.ppm");
   require(lab.window.frame(input,variantFrame),"Material variant capture failed");
   const auto pixels=read(variantFrame);size_t diff=0;
   require(poseFrame.size()==pixels.size(),"Material variant capture has wrong dimensions");
   for(size_t i=0;i<pixels.size();++i)if(std::abs(int((unsigned char)pixels[i])-int((unsigned char)poseFrame[i]))>12)++diff;
   require(diff>1200,"Material variant did not visibly change the GPU output");
  }
  require(lab.window.validationErrors()==0,"Vulkan validation errors");
  std::cout<<"PASS: "<<source.filename()<<": "<<opened.rigs.size()<<" rigs, "<<opened.clips.size()
           <<" clips, sampled "<<opened.clips[selectedClip].name<<" and rendered a distinct pose at "<<moment<<" seconds.\n";
 }else if(test){
  auto folder=fs::temp_directory_path()/"spatialui-orbit-self-test";
  fs::create_directories(folder);
  lab.test(folder);
 }else if(!capture.empty()){
  lab.window.setReducedMotion(true);
  lab.window.frame(glass::Input{-1,glass::Pointer::move,665,642,.016f},capture);
 }else while(!lab.window.closed()){if(lab.window.frame()){lab.stepInput();lab.advance();}}
 return 0;
}catch(const std::exception& e){std::cerr<<"ORBIT: "<<e.what()<<'\n';return 1;}
~~~

<a id="program-spatialfocus"></a>

#### SpatialFocus

Legacy Glass timer: input, haptics-free motion, theming, test and capture patterns. Builds with Glass scene resources, not the installed Tensor shader set.

Source: examples/focus.cpp. Build target: SpatialFocus. Output: bin/focus.

~~~cpp
#include "SpatialUI/Glass/Scene.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
using namespace spatialui::glass;

int main(int argc,char** argv){
 try{
  bool validate=false,reduced=false,test=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;i++){
   const std::string o=argv[i];
   if(o=="--validate")validate=true;
   else if(o=="--self-test")test=true;
   else if(o=="--reduce-motion")reduced=true;
   else if(o=="--frames"&&i+1<argc){frames=std::stoi(argv[++i]);if(frames<1)throw std::runtime_error("Positive --frames required");}
   else if(o=="--capture"&&i+1<argc)capture=argv[++i];
   else if(o=="--help"){std::cout<<"SpatialFocus [--validate] [--reduce-motion] [--self-test]\nT theme, M reduced motion, Tab / Shift+Tab move focus, Space/Enter activate, 1 - 3 shortcuts.\n";return 0;}
   else throw std::runtime_error("Unknown or incomplete option: "+o);
  }
  if(!capture.empty()&&!frames)throw std::runtime_error("--capture requires --frames");
  Scene ui({Theme::tidal,reduced,true});
  ui.panel({228,78,404,585},35);
  ui.label({256,116},"S P A T I A L   U I",10,Tone::accent);
  ui.label({256,141},"Focus timer",23);
  ui.label({430,240},"F O C U S   S E S S I O N",12,Tone::accent,Align::center);
  const NodeId time=ui.label({430,353},"25:00",87,Tone::normal,Align::center);
  const NodeId status=ui.label({430,405},"Ready when you are.",16,Tone::accent,Align::center);
  const NodeId toggle=ui.button({270,466,320,57},"Start focus",1,Key::one,Tone::primary,20,20);
  ui.button({270,537,153,48},"Reset",2,Key::two,Tone::normal,16,15);
  ui.button({437,537,153,48},"+5 minutes",3,Key::three,Tone::accent,16,15);
  ui.label({430,628},"1 Start/Pause  2 Reset  3 Add time",12,Tone::accent,Align::center);
  Window window({Runtime::executableDirectory(argv[0]),"SpatialUI | Focus Timer",validate},std::move(ui));
  using Clock=std::chrono::steady_clock;
  auto remain=std::chrono::milliseconds(25*60*1000);
  auto last=Clock::now();bool running=false;long shown=-1;
  auto handle=[&](ActionId action){
   if(action==1){
    if(!remain.count())remain=std::chrono::minutes(25);
    running=!running;
    window.setText(toggle,running?"Pause focus":"Resume focus");
    window.setText(status,running?"One task at a time.":"Paused");
   }else if(action==2){
    remain=std::chrono::minutes(25);running=false;
    window.setText(toggle,"Start focus");window.setText(status,"Ready when you are.");
   }else if(action==3){
    remain=std::min(remain+std::chrono::minutes(5),std::chrono::milliseconds(99*60*1000));
    if(!running)window.setText(status,"Time added");
   }
  };
  if(test){
   using testing::step;using testing::click;using testing::expect;
   auto action=[&](ActionId id){
    auto current=window.takeAction();expect(current==id,"Focus timer received expected action");handle(*current);
   };
   step(window);click(window,430,492);action(1);expect(running,"Timer starts");
   step(window,Input{int(Key::one)});action(1);expect(!running,"Timer pauses");
   click(window,512,562);action(3);expect(remain==std::chrono::minutes(30),"Adds five minutes");
   step(window,Input{int(Key::two)});action(2);expect(remain==std::chrono::minutes(25)&&!running,"Resets to 25 minutes");
   step(window);
   expect(window.validationErrors()==0,"Vulkan validation");
   std::cout<<"PASS: Focus Timer start, pause, add time, and reset through shared GPU events\n";
   return 0;
  }
  int count=0;
  while(!window.closed()&&(!frames||count<frames)){
   auto now=Clock::now();
   if(running){
    remain=std::max(std::chrono::milliseconds::zero(),remain-std::chrono::duration_cast<std::chrono::milliseconds>(now-last));
    if(!remain.count()){running=false;window.setText(status,"Session complete");window.setText(toggle,"Start again");}
   }
   last=now;
   const auto secs=(remain.count()+999)/1000;
   if(shown!=secs){
    char text[24];std::snprintf(text,sizeof(text),"%02ld:%02ld",static_cast<long>(secs/60),static_cast<long>(secs%60));
    window.setText(time,text);shown=static_cast<long>(secs);
   }
   if(!window.frame({},count+1==frames?capture:std::filesystem::path{}))continue;
   ++count;
   if(auto a=window.takeAction())handle(*a);
  }
  if(window.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialFocus: "<<e.what()<<'\n';return 1;}
}
~~~

<a id="program-spatialcalculator"></a>

#### SpatialCalculator

Calculator specialized runtime: C++ interaction and custom compute shaders paired in the source build. Not an installed SDK-only example.

Source: src/Calculator/main.cpp. Build target: SpatialCalculator. Output: bin/calculator.

~~~cpp
#include "SpatialUI/Glass/Runtime.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <array>
#include <iostream>
#include <string>
#include <vector>
namespace fs=std::filesystem;
using namespace spatialui::glass;
static int keyCode(int key,int mods){
 if(key>=GLFW_KEY_KP_0&&key<=GLFW_KEY_KP_9)key=GLFW_KEY_0+key-GLFW_KEY_KP_0;
 constexpr int digits[]={16,12,13,14,8,9,10,4,5,6};
 if(key>=GLFW_KEY_0&&key<=GLFW_KEY_9){
 if(mods&GLFW_MOD_SHIFT){if(key==GLFW_KEY_8)return 7;if(key==GLFW_KEY_5)return 2;return -1;}
 return digits[key-GLFW_KEY_0];}
 switch(key){
  case GLFW_KEY_KP_DIVIDE:case GLFW_KEY_SLASH:return 3;
  case GLFW_KEY_KP_MULTIPLY:return 7;
  case GLFW_KEY_KP_SUBTRACT:case GLFW_KEY_MINUS:return 11;
  case GLFW_KEY_KP_ADD:return 15;
  case GLFW_KEY_EQUAL:return (mods&GLFW_MOD_SHIFT)?15:19;
  case GLFW_KEY_KP_EQUAL:case GLFW_KEY_KP_ENTER:case GLFW_KEY_ENTER:return 19;
  case GLFW_KEY_KP_DECIMAL:case GLFW_KEY_PERIOD:return 18;
  case GLFW_KEY_BACKSPACE:return 24;
  case GLFW_KEY_DELETE:case GLFW_KEY_ESCAPE:case GLFW_KEY_C:return 0;
  case GLFW_KEY_N:return 1;
  case GLFW_KEY_T:return 25;
  case GLFW_KEY_M:return 26;
  default:return -1;
 }
}
static std::vector<Input> script(const std::string& str){
 std::vector<Input> out; for(char c:str){int k=-1;
 if(c>='0'&&c<='9')k=keyCode(GLFW_KEY_0+c-'0',0);
 else switch(c){case '+':k=15;break;case '-':k=11;break;case '*':k=7;break;case '/':k=3;break;case '=':k=19;break;case '.':k=18;break;case '%':k=2;break;case 'C':k=0;break;case 'N':k=1;break;case '<':k=24;break;case ' ':continue;default:throw std::runtime_error("Unknown script key");}
 out.push_back(Input{k});
 }return out;
}
int main(int argc,char** argv){
 try{
  bool test=false,validation=false,reduced=false;int frameLimit=0,theme=-1;std::string seq;fs::path capture;
  for(int i=1;i<argc;i++){
   std::string a=argv[i];
   if(a=="--validate")validation=true;else if(a=="--self-test")test=true;else if(a=="--reduce-motion")reduced=true;
   else if(a=="--frames"&&i+1<argc){frameLimit=std::stoi(argv[++i]);if(frameLimit<1)throw std::runtime_error("--frames must be positive");}
   else if(a=="--theme"&&i+1<argc){std::string th=argv[++i];if(th=="aurora")theme=0;else if(th=="tidal")theme=1;else if(th=="ember")theme=2;else if(th=="iris")theme=3;else throw std::runtime_error("No such theme");}
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--script"&&i+1<argc)seq=argv[++i];
   else if(a=="--help"){std::cout<<"SpatialCalculator [--theme aurora|tidal|ember|iris] [--reduce-motion] [--validate] [--self-test]\nKeyboard: digits, + - * / %, Enter, Backspace, Escape/AC, N sign, T theme, M motion, Ctrl+Q.\n";return 0;}
   else throw std::runtime_error("Unknown or incomplete option: "+a);
  }

  {
   if(!capture.empty()&&(!frameLimit||test))throw std::runtime_error("--capture needs --frames N and cannot be used with --self-test");
   Runtime app({Runtime::executableDirectory(argv[0]),"SpatialUI | Liquid Calculator","calculator",keyCode,validation,true});
   auto run=[&](Input e){testing::step(app,e);};
   auto display=[&](){std::string value;auto p=app.state();for(int i=128;i<152&&p[i];i++)value.push_back(p[i]==127?'-':char(p[i]));return value;};
   if(theme>=0)run(Input{20+theme});
   if(reduced)run(Input{26});
   for(auto k:script(seq))run(k);
   if(test){
    const std::array<std::pair<const char*,const char*>,15> cases{{
     {"C12+3=","15"},{"C0.1+0.2=","0.3"},{"C8/0=","Error"},{"C9/4=","2.25"},
     {"C2+3===","11"},{"C9-14=","-5"},{"C3*1.2=","3.6"},{"C999999999*100=","9.99999999e+10"},
     {"C12<3","13"},{"C10N-2=","-12"},{"C200+10%=","220"},{"C200-10%=","180"},
     {"C1/1000000=","1e-6"},{"C1+2*3=","9"},{"C7.5.2","7.52"}
    }};
    int passed=0;for(auto input:cases){for(auto k:script(input.first))run(k);auto got=display();if(got!=input.second)throw std::runtime_error(std::string(input.first)+": expected "+input.second+", got "+got);++passed;}
    for(auto k:script("C"))run(k);
    testing::click(app,292,542);
    if(display()!="1")throw std::runtime_error("Pointer did not hit the 1 key");
    testing::click(app,602,126);
    if(app.state()[1]!=3)throw std::runtime_error("Pointer did not switch to Iris");
    const auto before=app.state()[59];
    run(Input{-1,Pointer::none,0,0,.1f});
    if(app.state()[59]==before)throw std::runtime_error("Liquid clock did not advance");
    run({26});
    if(app.state()[8]!=1u)throw std::runtime_error("Reduced motion did not toggle");
    const auto frozen=app.state()[59];
    run(Input{-1,Pointer::none,0,0,.1f});
    if(app.state()[59]!=frozen)throw std::runtime_error("Liquid clock moved in reduced motion");
    app.resize(640,670);run({});run({});
    if(display()!="1")throw std::runtime_error("Display state lost after resize");
    std::cout<<"PASS: "<<passed<<" GPU arithmetic cases plus pointer input, themes, reduced motion, and resize.\n";
   }else{
    for(int count=0;!app.closed()&&(!frameLimit||count<frameLimit);)if(app.frame({},count+1==frameLimit?capture:fs::path{}))++count;
    if(frameLimit)std::cout<<"GPU display: "<<display()<<"\n";
   }
   if(app.validationErrors())throw std::runtime_error("Vulkan validation reported "+std::to_string(app.validationErrors())+" error(s)");
  }
  return 0;
 }catch(const std::exception& ex){std::cerr<<"SpatialCalculator: "<<ex.what()<<"\n";return 1;}
}
~~~

<a id="program-spatialpondfilm"></a>

#### SpatialPondFilm

Optional Quiet Pond SVG film. Requires the illustration option, dependencies and its original staged pond-art.svg. Run --verify.

Source: examples/pond_film.cpp. Build target: SpatialPondFilm. Output: bin/illustration.

~~~cpp
#include <SpatialUI/Core/ExecutablePath.hpp>
#include <SpatialUI/Animation/IllustratedFilm.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
using namespace spatialui::animation;

int main(int argc,char** argv) try {
    namespace fs=std::filesystem;
    const auto executable=spatialui::core::executableDirectory(argc?argv[0]:nullptr);
    IllustratedFilm film(800,640,45,executable/"pond-art.svg",[](Canvas& c,double t){
        constexpr auto L=Ease::linear;
        auto key=[&](std::initializer_list<Key> k){return sample(t,k);};
        const auto stride=key({{0,0},{3,0},{4,1},{11,1},{12,0},{32,0},{34,1},{41,1},{43,0}});
        const auto walk=cycle(t,1.7)*stride;
        const auto hop=key({{0,0},{24.7,0},{25.15,-17},{25.57,0},{26,-4},{26.4,0}});
        Pose body{key({{0,125},{3,125},{12,423,L},{31,423},{42,125,L},{45,125}}),
                  412+hop-6*std::abs(walk),key({{0,0},{12,0},{14,7},{22.5,5},{23,-14},{25,-6},{28,0}}),
                  t<32.5?1.0:-1.0,1};
        const auto lift=key({{0,0},{22.8,0},{24.2,1},{28.3,1},{31,0}});
        const auto cast=key({{0,0},{12,0},{13.4,-.35},{15,1},{21.9,1},{22.7,1.14},{24,.10},{25.1,.24},{30,.20},{31.9,0}});
        const auto bite=key({{0,0},{20.5,0},{21,1},{22.6,1},{24.7,0}});
        const auto arm=Pose{7,-40,-23-std::clamp(cast,-.4,1.)*47+4*walk};
        const auto hand=transform(body,transform(arm,{0,46}));
        const Point tip{hand.x+body.sx*(125*cast-115*(1-cast)+130*lift),hand.y-108-38*bite-65*lift};
        const auto splash=key({{0,0},{14.92,0},{15.14,1},{16.1,0},{20.5,0},{22.4,.78},{23,1},{24,0}});
        const Point floatAt{638+3*cycle(t,.57),471+2.5*cycle(t,1.4)+bite*6*cycle(t,3.1)};
        const auto fishX=key({{0,638},{22.8,638},{24.2,498},{25.2,512},{28.4,511},{31.4,371}});
        const auto fishY=key({{0,479},{22.8,479},{24.2,266},{25.2,315},{28.4,312},{31.4,473}});
        const auto clouds=[&](Canvas& p){
            p.layer({71+t*2.3,64,0,1.07,1.07,.91},[&](Canvas& a){a.art("cloud");});
            p.layer({535+t*.92,123,0,.76,.76,.86},[&](Canvas& a){a.art("cloud");});
        };
        c.art("scenery");
        clouds(c);
        for(int i=0;i<6;++i){
            const double x=556+39*i+12*cycle(t+i,.16), y=455+19*i;
            c.layer({x,y,0,1,1,.28+.12*cycle(t+i,.33)},[&](Canvas& a){a.oval({0,0},13+i*2,1.35,"#d4edd2");});
        }
        c.layer({661,526,0,1,1,.93},[&](Canvas& a){a.art("lily",2*cycle(t,.26),cycle(t,.65));});
        for(int i=0;i<10;++i){
            const double x=269+47*i+14*cycle(t+i,.18), y=268+13*(i%4)+13*cycle(t+i,.25);
            const double r=1.1+.24*(i%5);
            c.layer({x,y,0,1,1,.57+.28*cycle(t+i,.53)},[&](Canvas& a){a.oval({0,0},r,r,"#fff2a1");});
        }
        c.oval({body.x,477},48+2*stride,10,"#ab965e");
        const bool bucketDown=t>=12.5 && t<32.5;
        const Point bucketAt=bucketDown?Point{367,463}:transform(body,{-31-5*walk,18});
        c.layer({bucketAt.x,bucketAt.y,4*walk},[&](Canvas& a){
            if(t>=31.35) a.layer({3,-24,161,.56,.56},[&](Canvas& b){b.art("fish");});
            a.art("bucket");
        });
        const bool carrying=t<12.7||t>=31.9;
        const auto drawRod=[&]{
            c.cable(hand,{hand.x+body.sx*(18+48*cast),hand.y-40},{tip.x-25*cast,tip.y+bite*9},tip,"#443b30",6);
            c.cable(hand,{hand.x+body.sx*(18+48*cast),hand.y-40},{tip.x-25*cast,tip.y+bite*9},tip,"#b48253",2);
        };
        if(carrying) drawRod();
        c.layer(body,[&](Canvas& a){
            a.layer({17,-1,-17*walk+13*cast},[&](Canvas& b){b.art("leg");});
            a.layer({-13,-1,22*walk-10*cast},[&](Canvas& b){b.art("leg");});
            a.art("torso",0,-21);
            a.layer({-24,-36,-8+12*walk+21*cast},[&](Canvas& b){b.art("arm");});
            a.layer({3,-50,2.8*cycle(t,.7)+bite*8},[&](Canvas& b){
                b.art("head");
                const auto blink=std::fmod(t+.31,3.9);
                b.layer({0,0,0,1,blink<.08?.16:1},[&](Canvas& d){d.art("eyes");});
                if(t>=23 && t<32) b.path("M15 1 Q22 4 33-2 Q32 14 23 11Z","#a95544","#47392d",2);
                else b.path("M17 1 Q24 7 32 0","none","#45372c",2.4);
            });
            a.layer(arm,[&](Canvas& b){b.art("arm");});
        });
        if(!carrying) drawRod();
        if(t>=14.85 && t<23.3){
            c.cable(tip,{tip.x+14,tip.y+39},{floatAt.x-10,floatAt.y-12},floatAt,"#354f4b",1.8);
            c.art("float",floatAt.x,floatAt.y+2);
        }else if(t>=23.3 && t<31.35){
            c.cable(tip,{tip.x,tip.y+20},{fishX+3,fishY-11},{fishX,fishY},"#435950",1.6);
            c.layer({fishX,fishY,12*cycle(t,3.5)*key({{0,1},{26,1},{31,.25}})},[&](Canvas& a){a.art("fish");});
        }
        if(t>=14.85 && t<24) for(int i=0;i<3;++i){
            const double phase=std::fmod(t*.8+i/3.,1.), radius=8+phase*(22+26*splash);
            c.layer({floatAt.x,floatAt.y+2,0,1,1,(1-phase)*(.38+.49*splash)},[&](Canvas& a){a.oval({0,0},radius,radius*.26,"none","#cfede1",1.8);});
        }
        if(splash>.1)for(int i=0;i<9;++i){
            const auto angle=i*.33;
            const auto x=floatAt.x+(i-4)*12*splash;
            const auto y=floatAt.y-42*splash*std::sin(angle+.2);
            c.layer({x,y,21.*(i-4),1,1,splash},[&](Canvas& a){a.oval({0,0},1.6,4.6,"#def4dc");});
        }
        c.art("foreground");
        if(t<3.1){
            c.layer({405,103,0,1,1,key({{0,0},{.6,1},{2.4,1},{3.1,0}})},[&](Canvas& a){
                a.caption({0,0},"THE QUIET POND",32,"#2d514b");
                a.caption({0,26},"A SpatialUI illustrated short",13,"#3f6e60");
            });
        }
        if(t>=3.1 && t<7.3)c.bubble({202,228},"One fish. Then home.");
        if(t>=16 && t<19.9)c.bubble({453,209},"Come on, little pond.","I can wait.");
        if(t>=21.5 && t<23.5)c.bubble({409,192},"Oh! Something’s there.");
        if(t>=26 && t<30.2)c.bubble({328,174},"Look at those colors!",{},226);
        if(t>=36.6 && t<41.2)c.bubble({std::max(123.,body.x),212},"Made it before supper.");
        if(t>=43)c.layer({409,93,0,1,1,key({{42.8,0},{44.1,1}})},[&](Canvas& a){a.caption({0,0},"THE END",28,"#2d514b");});
    });
    return film.play(argc,argv,"The Quiet Pond | SpatialUI");
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
~~~

## Keeping the manual aligned

When an API changes, update the behavior chapter, the affected signature
listing and one example or regression. In a new SDK archive, check that
the archive's docs.md corresponds to its own headers and that the RoadBook
links to it. When adding a developer feature, say what the app owns,
what the framework owns, how the caller handles a failed result,
and which capabilities fall back. Prefer a complete runnable reference
over a snippet that invents declarations.

The installed SDK exports compiled code and resources for a specific
build. A manual is not an ABI check. Build a fresh downstream project
from the published kit and add a behavioral test for any advertised
path that depends on GPU presentation, desktop composition, assistive
technology or packaging. Compare actual results to the advertised scope.
