# Tensor Timeline: the Section A gate

The Timeline demonstrates meaningful depth without an app-specific shader.
Tracks, clips, playheads, labels and the toolbar are ordinary tensors. The app
links `SpatialUI::Tensor` through `spatialui_use_tensor()` and uses the SDK's
unmodified renderer and picking pipeline.

## Try it

After building with the [platform instructions](platform-builds.md), run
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

## Verification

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
