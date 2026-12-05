# Multiline tensor documents

`SpatialUI/Tensor/Document.hpp` provides a grapheme-aware UTF-8 document model and a front-facing multiline tensor viewport. Try `SpatialDocument` (Type Studio). The demo links the public SDK; it does not contain its own shader or editor engine.

## Build an editor

- Store the text in a `Document`. Offsets used by `select` and `styles` are UTF-8 bytes, not scalar-value or grapheme ordinals. Select only offsets in `boundaries()`.
- Make a fixed pool of front-facing pinned, unrotated line tensors with one unique caption and a nonzero action per line. The viewport uses existing tensor geometry for render/pick and recycles these elements as the document scrolls.
- Pass the line IDs, logical width, and font size to `DocumentView`. Call `view.handle(action)` for received actions; call `view.scroll(lines)` or `view.setWidth(width)` on viewport changes. Call `view.refresh()` after programmatic document edits. The view must not outlive its document or its window.
- `view.focus()` acquires the window's text input. Use `view.blur()` when the application changes focus away. `Window::beginEdit` transfers input back to a single-line editor.
- The document owns rich style ranges, not a separate layout or picking object. Use `toggle(TextStyle::bold)`, `italic`, `underline`, or `monospace` to adjust selected text or subsequent typing. The model exposes plain UTF-8 and byte ranges separately for applications to save.

## Editing

Click a line to position the caret, scroll the viewport with the mouse wheel, use arrows and Home/End for navigation, and Shift+arrows to select text. Enter inserts a newline. Ctrl+A/C/X/V operate on the document and system plain-text clipboard. Ctrl+B/I/U/M toggle rich styles. Ctrl+Z reverses an edit and Ctrl+Y or Ctrl+Shift+Z repeats it. Escape leaves the editor. Pango/HarfBuzz shapes each visual line and drives wrapping, bidi highlighting, click positioning, and visual horizontal movement.

The native GTK X11 input-method bridge is used for composition, with GLFW Unicode text events where that bridge is unavailable. Clipboard preserves text, not formatting. The current renderer uses a bounded glyph atlas and per-line record; extraordinarily large single graphemes the renderer cannot fit are displayed as an ellipsis, without removing them from the document. Document text is capped at 1 MiB and history is bounded by edit count and approximate storage size. This is an embeddable editor, not a word processor: no images, hyperlinks, rich clipboard format, page layout, mouse-drag selection, file format, full-document accessibility bridge, or native Wayland IME verification.
