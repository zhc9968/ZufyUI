ListView 每一行除了普通文本 `Label`，还可以放任意一个尚未挂载父级的 `UIElement`；按钮模式、圆角选中/悬停背景、指示器和勾选框仍由 ListView 绘制，自定义内容放在按钮内部真实内容区。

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
**推荐**

- 固定行内容用 `AddItemContent` / `SetItemContent`；大列表用 `SetItemContentProvider`，仅在行第一次进入可见视口时创建内容。
- 行中按钮、输入框、勾选框等需要交互的控件实现 `IsFocusable()`（或重写 `IsPointerInteractive()`）；点击交互控件由控件消费，点击行内内容空白区域仍选择该行。
- 内容的数据刷新由调用方完成：provider 内容变化后调用 `NotifyChanged(first, count)`，整批重建调用 `NotifyReset()`。
###block_green_end

###block_orange_start
**警告**

- 同一 `UIElement` 不能同时绑定到多行；先 `ClearItemContent` 或替换原行再复用。
- `MoveItem` / 交换 / 排序会同步移动每行内容和普通文本；`RemoveItem` / `Clear` 会解除自定义内容的父级，不会替调用方销毁外部持有的 `shared_ptr`。
- 虚拟 provider 返回的内容由 ListView 缓存并持有；`NotifyChanged` 会使对应范围的缓存失效并解除父级，下一次可见时才重新调用 provider。
###block_orange_end

- **`版本`**：`v2.3.0` 新增任意内容、懒加载 provider、按钮模式统一内容区与交互路由。