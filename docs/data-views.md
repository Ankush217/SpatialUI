# Tensor data views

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
