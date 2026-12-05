# Back Shelf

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
