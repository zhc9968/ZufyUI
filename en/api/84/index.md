Each ListView row can host any unparented `UIElement` in addition to the normal text `Label`. Button mode, rounded hover/selection backgrounds, the indicator and the built-in checkbox remain owned by ListView; custom content is arranged inside the button's real inner content rect.

```cpp
using ItemContentProvider = std::function<std::shared_ptr<UIElement>(int)>;
bool AddItemContent(std::shared_ptr<UIElement> content, const std::wstring& text = {});
bool SetItemContent(int row, std::shared_ptr<UIElement> content);
bool ClearItemContent(int row);
bool SetItemContentProvider(int count, ItemContentProvider provider);
void SetItemContentPadding(const Thickness& padding);
const Thickness& GetItemContentPadding() const;
std::shared_ptr<UIElement> GetItemContent(int row) const;
int GetHoveredIndex() const;
```

###block_green_start
**Recommended**

- Use `AddItemContent` / `SetItemContent` for fixed rows; use `SetItemContentProvider` for large lists so content is created only when a row first becomes visible.
- Interactive children such as buttons, inputs and checkboxes should implement `IsFocusable()` (or override `IsPointerInteractive()`); interactive clicks are consumed by the child, while clicking empty space in the row still selects the row.
- The caller owns data refreshes: after provider content changes call `NotifyChanged(first, count)`, or `NotifyReset()` for a full reload.
###block_green_end

###block_orange_start
**Warning**

- One `UIElement` cannot be bound to multiple rows; call `ClearItemContent` or replace the old row before reusing it.
- `MoveItem` / swaps / sorting move row content together with normal text; `RemoveItem` / `Clear` detach custom content but never destroy a `shared_ptr` still held by the caller.
- Virtual provider content is cached and owned by ListView; `NotifyChanged` invalidates that range and detaches it, recreating content through the provider when it becomes visible again.
###block_orange_end

- **`Version`**: `v2.3.0` adds arbitrary content, lazy providers, unified button-mode content bounds and interactive routing.