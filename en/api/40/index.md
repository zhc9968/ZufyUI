###block_green_start
**Recommended**

- Create tracks with `SetColumnCount/SetRowCount` or stretch setters, then place each child in an explicit cell.
###block_green_end

###block_red_start
**Error**

- Do not add Label/ColumnBox spacers to create missing tracks; empty tracks exist and fake spacers break spacing and hit testing.
###block_red_end

```cpp
using Alignment = LayoutAlignment;   // Start / Center / End / Stretch
void AddChild(std::shared_ptr<UIElement>, int row, int col, int rowSpan=1, int colSpan=1,
              Alignment hAlign=Alignment::Stretch, Alignment vAlign=Alignment::Stretch);
void SetColumnCount(int);  void SetRowCount(int);
void SetSpacing(float h, float v);
void SetColumnStretch(int col, float weight);  void SetRowStretch(int row, float weight);
void SetHorizontalAlignment(Alignment);        void SetVerticalAlignment(Alignment);
void SetCellAlignment(int row, int col, Alignment h, Alignment v);
void ClearChildren();
```
- Row/column counts come from `SetColumnCount/SetRowCount` (or `SetColumnStretch/SetRowStretch`); **empty tracks still exist**, so no placeholder children are needed.
- `SetCellAlignment` controls how a child sits inside its own cell (default `Stretch`); `SetHorizontalAlignment/SetVerticalAlignment` align the whole grid content in the leftover space.
- A 1×1 grid can also use content alignment; `SetColumnStretch(2, ...)` creates a third column.
- Without explicit row/col stretch, the cell weight is the **max** of spanned children's weights.
- **`Version`**: since `v1.26.0`, an explicit `SetWidth/SetHeight` on the Grid is also used as the cell measurement scope; it no longer reports 260 while arranging rows at 274+.