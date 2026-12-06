# SpatialUI vector films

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
