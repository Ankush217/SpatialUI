# SpatialUI RoadBook

Start here even if you have never used SpatialUI. You will build a window,
wire up a button, and then change one of the tensors underneath. You do not
need to know Vulkan, shaders, or how the tensor stores its fields.

Need a signature, default, or complete example? Open the [SDK and API reference](docs.md).

## 1. Get your first window

**Already have an installed SDK?** Skip to step 2. It contains headers,
compiled libraries, shaders, fonts, and a copy of the starter.

**Building the SDK yourself?** In the SpatialUI repository, install the
[build dependencies](docs/platform-builds.md). Build and install into a
local folder (no administrator install needed):

```sh
cmake --preset linux-tensor
cmake --build --preset linux-tensor --target SpatialStarter
cmake --install build/linux-tensor --component SDK --prefix "$HOME/spatialui-sdk"
```

On Debian 13, the `debian` preset also works. On **Windows 10/11 x64**,
use the **MSYS2 UCRT64** terminal and the Windows preset:

```sh
cmake --preset windows-ucrt64
cmake --build --preset windows-ucrt64 --target SpatialStarter
cmake --install build/windows-ucrt64 --component SDK --prefix "$HOME/spatialui-sdk"
```

The SDK is compiled for your OS, architecture and C++ toolchain. A prebuilt
SDK still needs the platform development dependencies to link an app, but
does not need the engine source or a shader compiler. Running your app needs
a working Vulkan graphics driver. Keep the executable with its shader and
font folders.

## 2. Build an independent app

Copy the installed starter to a folder you can edit. Run this from any
working directory; it does not read or build the SpatialUI repository:

```sh
cp -r "$HOME/spatialui-sdk/share/SpatialUI-Starter" HelloSpatial
cmake -S HelloSpatial -B HelloSpatial/build -G Ninja -DCMAKE_PREFIX_PATH="$HOME/spatialui-sdk"
cmake --build HelloSpatial/build
./HelloSpatial/build/HelloSpatial
```

On Windows run `./HelloSpatial/build/HelloSpatial.exe` in UCRT64. If your SDK
uses a different prefix, pass that prefix to `CMAKE_PREFIX_PATH`. Inside the
starter's `CMakeLists.txt`, these two lines do the work:

```cmake
find_package(SpatialUI 0.9 CONFIG REQUIRED)
spatialui_add_app(HelloSpatial main.cpp)
```

The helper links the SDK and puts the stock assets beside your executable.
If you use your own executable target, use the helper or stage those assets
yourself; linking the static library alone does not copy files.

## 3. Read the whole first app

```cpp
#include <SpatialUI/App.hpp>

int main() {
    spatialui::App app("Hello SpatialUI");
    app.label("Hello, SpatialUI!", 38);
    auto message = app.label("Try the Liquid Glass button.");
    app.button("Click me", [&] { app.setText(message, "You clicked a SpatialUI tensor."); });
    return app.run();
}
```

Read it in this order:

1. The first line in `main` gives the window a title. It does not open
   the window yet.
2. Labels and buttons without coordinates go into a centered column.
   The second label returns an ID so you can change that **same** label later.
3. The function inside `[&] { ... }` is the click handler. It runs on
   activation, not when the button is created. Tab to the button and press
   Enter or Space to activate it from the keyboard.
4. `run()` opens the window and draws frames until the window closes or
   a callback calls `app.quit()`.

**Try it:** Change the message in the callback and rebuild. Then give
`app.button` a third argument, `spatialui::Material::woodLight`. The text
and click behavior stay the same, but the material changes.

## 4. Build something useful

Inside `main`, before `app.run()`, add an input, a label, and a button:

```cpp
auto name = app.input("Ada");
auto greeting = app.label("Edit your name, then click Greet.");
app.button("Greet", [&] {
    app.setText(greeting, "Hello, " + std::string(app.text(name)) + "!");
});
```

Click the input to edit. Enter commits, Escape cancels, and clicking outside
commits. Read `app.text(name)` to get the current value; turn the returned
view into a string if you need to keep it across edits.

The defaults are intended for short forms and demos. If the column fills,
place a widget with `spatialui::Bounds{x, y, width, height, depth}`, or use
the [Tensor layout helpers](include/SpatialUI/Tensor/Layout.hpp). Coordinates
are center-based design units on the 860 × 720 canvas, not physical pixels.
A larger depth brings an element toward you. For example, place a dark wood
button at the lower right without moving the defaults:

```cpp
app.button("Done", [&] { app.quit(); }, spatialui::Material::woodDark,
           spatialui::Bounds{680, 602, 182, 54, 30});
```

## 5. Keep the power when you need it

You do **not** leave the simple SDK when you need something advanced.
`app.scene()` before opening is the real Tensor scene. After opening,
`app.window()` is the real Tensor window. The IDs returned by `app.label`
and `app.button` are actual element IDs.

For your first mixed example, keep the stock button but animate its depth:

```cpp
namespace t = spatialui::tensor;
t::Id card{};
card = app.button("Pull forward", [&] {
    auto& window = app.window();
    auto element = window.authored(card); // Copy the authored element.
    t::set(element, t::field::z, 55.f);
    window.write(card, element);
});
```

Use the same access to add lights, custom vector paths, or glTF/FBX model
viewports before opening. Use runtime window methods for animation, focus
and updates after opening. If a raw Tensor button has a nonzero action, you
can wire it to the same event loop with `app.onClick(id, callback)`.

| I want to… | Start with |
| --- | --- |
| Build a window and handle input | `<SpatialUI/App.hpp>` |
| Precisely arrange or animate elements | `Tensor/Layout.hpp`, `Tensor/Scene.hpp`, `Tensor/Motion.hpp` |
| Use the materials or drop in 3D content | [Materials](docs/tensor-materials.md), `Tensor/Viewport3D.hpp` |
| Control the frame loop | `app.frame()`, `app.closed()`, and `app.window()` |
| Use only the low-level layout/render API | Link `SpatialUI::Tensor`; manage assets and frames yourself |

You can add controls before or after the first frame. Once the window is open,
remove them with `app.remove(id)`. The convenience column is not a scrolling
toolkit or a new scene graph. It uses the same Tensor limits and graphics
backend as the rest of SpatialUI.
For large, scrollable datasets or rich text, use the Tensor data and
document views rather than adding hundreds of simple widgets.

See [Live UI](docs/live-ui.md) for a working live-button program, native PNG/JPEG
images, and a hover-to-reveal sidebar.

## 6. Stage and check an app

The starter's `spatialui_install_app(HelloSpatial)` makes a runnable folder
with CMake. It does not change the machine when you build:

```sh
cmake --install HelloSpatial/build --prefix "$PWD/HelloSpatial-package"
```

On native Windows/UCRT64 the helper collects the linked application DLLs.
The Vulkan driver/loader stays on the destination system. Keep the whole
folder together and test it off the UCRT64 PATH before shipping. If you
redistribute it, include the applicable third-party notices and fulfill
the dependency licenses. Linux staging keeps system runtime libraries
external. On another distro, build against that distro's libraries or test
a compatible package.

If a window fails to open, first check for a Vulkan-capable driver, then
check that `Inter.ttf`, `fonts/`, and `spatialui-shaders/` are beside the
binary. For missing build dependencies, see [Platform builds](docs/platform-builds.md).
Windows has a portable build smoke check; its native GPU test needs a Windows
desktop with a Vulkan driver. Windows ships the app-local fonts (Inter and Bengali, Arabic, and Hebrew
fallbacks); it does not depend on a machine-wide fontconfig setup. Windows
UI Automation and IME preedit are not yet equivalent to the Linux desktop
integrations.

**Next exercise:** Build a two-button form that updates a status label.
Then give one button a new material without changing how it works.
