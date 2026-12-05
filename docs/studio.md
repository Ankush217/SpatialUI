# SpatialUI 0.8 implementation details

| Roadmap feature | Shipped path |
|---|---|
| 18 Group choreography | Named-field destinations plus timing for each touched tensor. First appearance of an ID sets its order. GPU timeline delays the start and snaps to the correct final value at the end. Retargeting uses the current solved pose. |
| 19 Material library | Glass, opaque, outline and high-contrast presets plus the existing accent, label ink and theme palette. The presets share draw and picking geometry; an outline-style button's interior is deliberately still clickable. |
| 20 Flat/reduced modes | Flat overrides camera rotation but retains depth picking. Reduced motion snaps pending choreography and disables the animated backdrop. Controls remain accessible in both modes. |
| 21 Text | UTF-8 single-line font fallback and shaping (Pango/FreeType/HarfBuzz), GPU glyph rendering, grapheme-aware logical caret and selection, visual bidi ranges, clipboard operations and GTK-backed X11 IME preedit/commit when available. GLFW committed-character fallback when the native adapter is unavailable; no claim of Wayland preedit. |
| 22 Semantics | Stable tensor IDs supply names, roles, child order, states, focus and actions. Optional native Linux AT-SPI D-Bus bridge publishes the tree and responds to an external client's action and text queries. Not a complete all-platform accessibility stack. |
| 23 Standard controls | Tensor recipes for fields, buttons, labels, slider, list/tree rows, menus and modal dialogs, with keyboard shortcuts. Grouped widgets remain tensors; a dialog makes only its group activatable until dismissed. Collections are intentionally small, not virtualized. |
| 24 Inspector | Public authored and resolved snapshots, focus/selection and current visible-hit ID with an outcome explanation; Studio exposes position and hit status. Detailed per-fragment GPU profiling is future work. |
| 25 Record/replay | Explicit local trace captures the deterministic frame clock, input, authored tensor writes, captions, selection and supported view/session settings. Replay uses the same initial authored scene and compatible font/viewport environment; does not serialize arbitrary app business logic, OS state, a full IME preedit session, or external key/service actions. |

Captions are single-line, with a 384-byte cap and up to 96 rendered glyphs per resource. The shared 512-slot font atlas has a reserved compatibility portion; additional unseen glyphs use a visible replacement if capacity or fonts are missing. Caret arrows traverse logical grapheme boundaries, not the fully visual navigation behavior of a desktop word processor. Missing desktop accessibility/GTK services are nonfatal. Tested scopes are documented in the release.

References: [Pango text layout](https://docs.gtk.org/Pango/class.Layout.html), [GTK IM contexts](https://docs.gtk.org/gtk3/class.IMContext.html), [AT-SPI XML interfaces](https://gnome.pages.gitlab.gnome.org/at-spi2-core/devel-docs/xml-interfaces.html).
