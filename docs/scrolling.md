# Shared scrolling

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

## Custom region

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

## Standard controls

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

## Push/pull spacing (0.9.2)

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
