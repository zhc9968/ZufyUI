###block_green_start
**Recommended**

- Fill options with `SetDropItems` or index APIs; theme painting renders hover/selection as inset full-row rounded items.
###block_green_end

###block_orange_start
**Warning**

- Closed body width, dropdown geometry and layout share one contract; set FillWidth/explicit width under finite parents.
###block_orange_end

```cpp
ZSignal<int> SelectionChanged;   ZSignal<> DropDownOpened, DropDownClosed;
void AddItem/SetItems/InsertItem/RemoveItemAt/ClearItems(...);
void SetSelectedIndex(int);  int GetSelectedIndex() const;             // filtered/visible index
void SetSelectedSourceIndex(int);  int GetSelectedSourceIndex() const; // v1.15.0: source index
void SetItemDisabled(int visibleIndex, bool);   // persists by source index
void SetEditable(bool);  void SetFilterEnabled(bool);  void ApplyFilter();
void SetMaxPopupWidth(float);   float GetMaxPopupWidth() const;   // popup width cap
void SetAutoSizeToContent(bool);   bool IsAutoSizeToContent() const;   // default false
```

###block_red_start
**Pitfall**

- the dropdown draws on the global `DrawOverlay` and may exceed the control's bounds; the built-in panel and shadow use the same `OverlayDrawScope` DamagePlan rather than bypassing it.
- the popup defaults to a 360 px maximum width; long items ellipsize instead of stretching forever.
- the collapsed control keeps its configured width by default; opt into growth with `SetAutoSizeToContent(true)`.
- `GetSelectedIndex()` is the **filtered/visible** index; `SetItemDisabled` persists by **source** index (v1.15.0).
- `SetSelectedIndex` commits the internal selection, text, and collapsed state before emitting `SelectionChanged`; the callback may replace the data or destroy the control, and execution never touches the old data after it returns. Filtering preserves selection by source index first (stable even for duplicate text); insert/remove adjust the mapping, and automatic selection skips disabled items.
###block_red_end

- **`Version`**: dropdown geometry/state `v1.12.0`; source-index API `v1.15.0`; the dropdown arrow rotates with expansion progress (smoothstep, `v1.19.0`). Since `v1.31.0`, drawing, hover, click and width clamping share one animated geometry rectangle.