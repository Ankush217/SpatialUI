# Illustrated animation in SpatialUI

`SpatialUI::Illustration` is an optional animation layer for detailed 2D
vector art. It is separate from the Vulkan/Tensor scene, which still runs
POSTMARK. Illustration rasterizes SVG on the CPU using librsvg/Cairo and
presents the frames with OpenGL. It does not put SVG paths into tensor slots.

The Quiet Pond is a 45-second example. Its only film-specific inputs are
`examples/pond_film.cpp` (direction, joint poses, dialogue and cues) and
`examples/assets/pond-art.svg` (original vector artwork). No imported
reference frames, sprite sheets, or movie-specific code in the runtime.

## Build and run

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

## Make another film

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
