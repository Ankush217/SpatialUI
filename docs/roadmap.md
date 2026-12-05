# SpatialUI Roadmap

Version 1 • December 2026
Product rule: **Every UI element is a tensor in a 3D workspace.** A widget name is an authoring recipe. Computed layout, rendering and picking agree on what that tensor means. Ordinary apps remain readable and flat by default; spatial views reveal structure without replacing the underlying controls.

## Baseline

- The earlier Glass toolkit verified shared materials, animation and testing in the calculator and Focus Timer. They are compatibility apps, not tensor-native authoring examples.
- Tensor Lab 0.5 proved per-element tensor authoring, oriented planes, shared Vulkan draw/picking geometry, anchors and GPU motion. Verification was cloud Vulkan software rendering, not native Arch or NVIDIA hardware.
- The original spec names CUDA for compute. The working implementation uses Vulkan compute; do not treat that as CUDA parity, or Tensor Core acceleration. Keep the scene contract portable; evaluate CUDA interop only if workloads or the user's platform goals justify it.

## A. Authoring + first useful spatial workflow [features 1–8]

1. **Widget recipes:** panel, label, button, slider and editable field lower to tensors. No hidden widget geometry.
2. **Named fields:** transform, geometry, material, behavior and semantic fields map to the public tensor layout.
3. **Queries:** select by group, role, tags and enabled state.
4. **Batch edits:** apply a transformation to a query result.
5. **Atomic updates:** validate everything before publishing; render and pick the same snapshot.
6. **Stable identity:** selection, focus and drafts survive rearranging the same tensors.
7. **Explode / Edit / Collapse:** separate track groups, edit a clip in place and return to the original view without rolling its edit back.
8. **Meaningful depth:** an app maps a domain value such as track or layer to Z; depth is not hard-wired decoration.

**Gate:** A shader-free timeline uses the public API. It separates three tracks, moves or renames a clip, and collapses while retaining its ID, edited value and keyboard focus. A second public-API test validates atomic rejection, exact querying and reusable depth mapping. Inspect actual rendered frames as well as pointer results.

## B. Spatial interaction [9–14]

9. **Focus shelf:** bring one selected group forward without losing surrounding context.
10. **Cutaway:** reveal behind the front plane with a controllable depth slice.
11. **Semantic zoom:** reveal details in place as a control gets room.
12. **Shared-scene cameras:** flat and exploded views edit the same tensor IDs.
13. **Screen-pinned controls:** keep toolbars and status readable while the content orbits.
14. **Depth-aware interaction:** visible-first click, cycle overlapping hits, and drag on a chosen plane.

**Gate:** Reuse the same mechanisms in a layer editor without a custom shader. Compare pointer and keyboard workflows; keep a flat route to every action.

## C. Layout, motion and materials [15–20]

15. **Responsive constraints:** edge or sibling anchoring, padding, stacks and grids before arbitrary solvers.
16. **Named arrangements:** declaratively switch compact, expanded and inspect poses.
17. **Interruptible motion:** retarget from the current interpolated value.
18. **Group choreography:** shared rules with per-element delay, duration or offset.
19. **Material library:** reusable glass, opaque and high-contrast styles; predictable composition and themes.
20. **Reduced-motion and flat equivalents:** no feature depends on spinning the camera or watching a transition.

**Gate:** The timeline and layer editor share arrangement and layout code. Resize during animation, redirect a transition mid-flight, and assert that focus and targets remain correct.

## D. Product foundations and shipping [21–27]

21. **Text:** font fallback, Unicode shaping and bidirectional text, caret and range selection, clipboard and IME; keep platform text boundaries explicit.
22. **Accessibility:** roles, names, order and actions tied to stable IDs; check real screen reader and keyboard workflows.
23. **Controls:** standard fields, lists, trees, menus, dialogs and shortcuts; select a coherent first set, not a Qt parity promise.
24. **Inspector:** authored vs resolved tensor, selected geometry, why a hit won, frame and resource diagnostics.
25. **Record/replay:** serialize input, tensor edits and clock steps; reproduce a visual or interaction bug.
26. **Cross-layer regression:** assert visual placement, hit targets, selection, focus and draft state; add varied scales and drivers.
27. **Performance:** profile compute, draw, uploads, readback and end-to-end input response; cull invisible elements and batch work.

**Gate:** Complete one keyboard-accessible desktop workflow, run on physical Arch/NVIDIA and a second driver, establish measured budgets and profile real workloads before claiming GPU performance wins. Verify X11 and Wayland separately. Publication or package-manager distribution is a separate user decision.

## Ordering and decision checkpoints

Ship A first. Prototype B on the existing two spatial apps before growing the API. Develop text/accessibility foundations in parallel with C when practical, because they affect every later control. Use D to turn successful prototypes into a dependable toolkit. Revisit architecture at each gate: typed resource IDs and scalable storage, GPU layout costs versus CPU uploads, event and readback latency, and whether any actual workload benefits from CUDA. Do not add a second geometry model or a mandatory 3D presentation. Update the release log when tests actually pass; this document defines goals and gates, not promises that features already exist.

## Workspace and authoring extension (0.9)

The following additions extend the first 25 features without renumbering the
remaining gates: a Back Shelf with revision tiers and two-card comparison;
OKLab Color Volume and reusable GPU color fields; model-backed virtual lists,
trees and tables; and a multiline rich-text editor. The 128 visible-element
budget is separate from the row count of virtualized views. Version storage,
arbitrary document formats, full Qt-equivalent controls and system integration
are not implied.
