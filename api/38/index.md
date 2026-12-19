###block_green_start
**推荐**

- 需要占满父宽用 `SetFillWidth(true)`；需要固定尺寸就显式设置，不要用拉伸权值猜结果。
###block_green_end

###block_orange_start
**警告**

- `RowBox` 默认按自然宽测量，长文本可能把父级横向滚动区撑开；外层有限宽时先约束子项宽度。
###block_orange_end

```cpp
enum class LayoutAlignment { Start, Center, End, Stretch };
enum class Justify { Start, Center, End, SpaceBetween, SpaceAround };
ColumnBox(); RowBox();
void AddChild(std::shared_ptr<UIElement>);  void ClearChildren();
void RemoveChild(std::shared_ptr<UIElement>);  void RemoveChildAt(int);  void InsertChild(int, std::shared_ptr<UIElement>);
void SetSpacing(float);
void SetJustify(Justify);              // 主轴：Start/Center/End/SpaceBetween/SpaceAround
void SetCrossAlign(LayoutAlignment);   // 交叉轴，默认 Stretch（兼容旧行为）
void SetFitToAvailable(bool);          // RowBox：空间不足时按比例压缩，默认 false
```
- `ColumnBox` 默认水平填满、垂直不拉伸；`RowBox` 相反。
- `Justify` 只在没有 flex/拉伸子元素时分配剩余空间；`CrossAlign` 设为 Center/Start/End 时按子元素 desiredSize 摆放，不再强制拉满。
- `RowBox::SetFitToAvailable(true)` 会在有限父宽度内压缩子元素，避免普通单行表单把页面横向撑开；需要保留横向滚动的行应保持 `false`。

###block_red_start
**易错**

- `AddChild` 会 `SetParent(this)`；容器用 `shared_ptr` 拥有子元素。一个仍属于其它父级或窗口的子元素必须先移除再添加，循环挂载会被拒绝。子元素设了显式 `SetHeight` 时，剩余空间按权值**叠加**到该高度上。
###block_red_end

- **`版本`**：`v1.17.0` 起按子元素拉伸权值分配剩余空间。