###block_green_start
**Recommended**

- Use `SetFillWidth(true)` to occupy parent width and explicit sizes for fixed geometry; do not guess from stretch weights.
###block_green_end

###block_orange_start
**Warning**

- `RowBox` measures natural width by default; long text can widen an outer horizontal scroller unless children are constrained first.
###block_orange_end

```cpp
enum class LayoutAlignment { Start, Center, End, Stretch };
enum class Justify { Start, Center, End, SpaceBetween, SpaceAround };
ColumnBox(); RowBox();
void AddChild(std::shared_ptr<UIElement>);  void ClearChildren();
void RemoveChild(std::shared_ptr<UIElement>);  void RemoveChildAt(int);  void InsertChild(int, std::shared_ptr<UIElement>);
void SetSpacing(float);
void SetJustify(Justify);              // main axis: Start/Center/End/SpaceBetween/SpaceAround
void SetCrossAlign(LayoutAlignment);   // cross axis; Stretch is the compatibility default
void SetFitToAvailable(bool);          // RowBox: proportionally fit a constrained parent; default false
```
- `ColumnBox` fills width, no vertical stretch; `RowBox` the opposite.
- `Justify` distributes leftover only when no child is flex/stretching; `CrossAlign` set to Center/Start/End uses the child's desiredSize instead of forcing a fill.
- `RowBox::SetFitToAvailable(true)` shrinks children proportionally inside a finite parent, preventing ordinary form rows from widening the page; keep it `false` for rows designed to scroll horizontally.

###block_red_start
**Pitfall**

- `AddChild` calls `SetParent(this)`; the container owns via `shared_ptr`. A child still owned by another parent or window must be removed first, and cyclic mounts are rejected. If a child sets an explicit `SetHeight`, leftover space is **added on top** by weight.
###block_red_end

- **`Version`**: leftover distribution by child stretch weight since `v1.17.0`.