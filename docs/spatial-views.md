# Features 9–17: API and acceptance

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

The anchor graph is bounded at eight ancestor links. The current renderer composites at most two front surfaces per pixel from at most 64 tensors. Batch edits are synchronized on the UI thread; do not infer concurrent transactions or hardware performance from cloud tests. Typography remains printable ASCII with the 39-character caption cap. Keyboard focus follows stable IDs; explicit shortcuts and edit sessions are still accessible even when visual detail is hidden.

The spatial suite checks frame pixels and click results, edits one tensor through two views, verifies that HUD controls ignore camera changes, tests a captured XY drag when its tensor changes depth, and asserts an interrupted position-and-rotation transition. Timeline and Workbench do not load any app-provided shaders. See [roadmap.md](roadmap.md) for the remaining features.
