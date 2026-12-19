###block_green_start
**Recommended**

- Prefer element-level `SetDropTargetEnabled`/Drag signals; images can be drag sources and Expander exposes content/expanded APIs.
###block_green_end

###block_orange_start
**Warning**

- Every drag update rechecks visibility, enabled/read-only state and lifetime; hiding or destroying a target cancels the effect.
###block_orange_end

###block_red_start
**Error**

- Never reintroduce `IDragSourceHelper::InitializeFromWindow`; Shell can call `GlobalFree` on an error path and crash.
###block_red_end

> Drag & drop comes from `ZufyUIDragDrop.h` (already included at the end of `ZufyUI.h`). In-app default is MOVE, cross-app is COPY.

- Same-control text drag: the source deletes the original selection first, then inserts at the drop point (with left-shift fix); the target detects the private `ZufyUI.TextSource` format and skips the duplicate insert.
- `DragData` reads HGLOBAL payloads with `GlobalSize` bounds and never assumes termination: text missing `L'\0'` inside the buffer, an empty or malformed file list, or a format/storage mismatch yields an empty result; `GetFormatData` clears its output first.
- `DragDataBuilder` ignores text containing embedded NUL, empty file lists, path lists containing empty/NUL paths, and invalid custom format names; with no valid payload, `Window::BeginDrag` returns `DROPEFFECT_NONE`.
- Drop routing rechecks effective enabled state, visibility, read-only state, and object lifetime on every drag update; hiding, disabling, or destroying the target from a callback sends leave and cancels the effect. `IDataObject::SetData(..., fRelease=TRUE)` also releases `STGMEDIUM` on unsupported-format, storage-mismatch, and error paths.

###block_red_start
**Pitfall**

- `DragEventArgs.x/y` are **element-relative DIP** (not screen pixels).
- Drag routing never retains a raw target across callbacks; when a target/window is destroyed during `DragEnter`, `DragOver`, `DragLeave`, or `Drop`, its old hover and data object are cleared immediately. `BeginDrag` records the performed effect in an independent receipt, so destroying the source window during `DoDragDrop` never dereferences the dead window after the message loop returns.
- `Expander` drives its expanded height through `Measure`; it no longer writes the user-visible `height_`. The parent layout still shrinks/grows with the animation.
- The content is measured once even while initially collapsed; while expanded it always stays in `childrenView_`, so collapse/re-expand no longer loses the content.
- Content clipping keeps at least a 4 px bleed (plus the content's own bleed), so ComboBox borders/shadows/focus rings are not cut off.
###block_red_end

- **`Version`**: collapse/expand uses the same **smoothstep easing** as page transitions; the arrow **rotates** with that easing (collapsed points down → expanded points up). `v1.26.0` fixes first-expand measurement, lost content after collapse/re-expand, and content clipping.
- **`Version`**: the header **highlights** on hover (rounded); the `ComboBox` dropdown arrow is likewise a chevron that **rotates** with expansion.
- Image display uses `Label`: `SetImage` + `SetImageFit(true)` (scale to fully visible) + `SetDragSource` (drag-out).
- **`Version`**: whole-window receive — `Window::SetDropTargetEnabled(true)` + window-level `DragEnter/DragOver/DragLeave/Drop` (`x/y` = client-area DIP).
- **`Version`**: `Expander::SetIcon(Icon, size)` adds a leading icon; `TextEdit` undo/redo uses the standard scheme (both restore the selection and cursor of that point).