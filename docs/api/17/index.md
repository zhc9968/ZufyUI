> 拖放由 `ZufyUIDragDrop.h` 提供（`ZufyUI.h` 末尾已包含）。应用内默认 MOVE，跨应用 COPY。

```cpp
// ---- 拖放：载荷 / 事件 ----
class DragData {                                   // 拖入方只读访问
    bool HasText() const;   std::wstring GetText() const;
    bool HasFiles() const;  std::vector<std::wstring> GetFiles() const;
    bool HasFormat(const std::wstring& fmt) const;
    bool GetFormatData(const std::wstring& fmt, std::vector<BYTE>& out) const;
};
struct DragEventArgs { const DragData& data; float x, y; DWORD allowed, effect, keyState; };   // x/y 为元素相对 DIP

// ---- 拖放：源端发起 ----
class DragDataBuilder {
    DragDataBuilder& AddText(const std::wstring&);
    DragDataBuilder& AddFile(const std::wstring& path);
    DragDataBuilder& AddFiles(const std::vector<std::wstring>& paths);
    DragDataBuilder& AddCustom(const std::wstring& fmt, const void* bytes, size_t n);
    DragDataBuilder& SetPreferredEffect(DWORD);
};
DWORD Window::BeginDrag(DragDataBuilder&, DWORD allowed = COPY|MOVE|LINK, UIElement* source = nullptr);

// ---- 拖放：目标端（元素）----
void UIElement::SetDropTargetEnabled(bool);   bool IsDropTargetEnabled() const;
DWORD UIElement::GetAllowedDropEffects() const;                   // 默认 COPY|MOVE|LINK
DWORD UIElement::OnDragEnter/OnDragOver(DragEventArgs&);         // 返回 effect
void  UIElement::OnDragLeave(DragEventArgs&);   DWORD UIElement::OnDrop(DragEventArgs&);
void UIElement::SetDragSource(std::function<void(DragDataBuilder&)>, DWORD allowed = COPY|MOVE|LINK);
ZSignal<DragEventArgs&> DragEnter, DragOver, DragLeave, Drop;

// ---- 拖放：整窗接收（光标未命中任何“启用落点”的元素时由窗口接收）----
void Window::SetDropTargetEnabled(bool);   bool Window::IsDropTargetEnabled() const;
ZSignal<DragEventArgs&> Window::DragEnter, DragOver, DragLeave, Drop;   // x/y = 客户区 DIP

// ---- Expander：可折叠卡片 ----
class Expander : public UIElement {
    Expander(const std::wstring& title = L"", const std::wstring& subtitle = L"");
    void SetTitle/SetSubtitle(const std::wstring&);   void SetContent(std::shared_ptr<UIElement>);
    std::shared_ptr<UIElement> GetContent() const;
    void SetExpanded(bool);   bool IsExpanded() const;   void Toggle();
    void SetIcon(Icon, float size = 22.0f);   // 标题前图标（None = 无）
    ZSignal<bool> ExpandedChanged;
};

// ---- SettingsList：设置行列表 ----
class SettingsList : public UIElement {
    void AddRow(Icon, const std::wstring& text, const std::wstring& subtitle, std::function<void()> onClick, const std::wstring& id = {});
    ZSignal<int> RowClicked;
};
```
- 同控件内文本拖动：源端先删原选区、再按落点插入并左移修正；目标端检测私有格式 `ZufyUI.TextSource` 跳过重复插入。
- `DragData` 按 `GlobalSize` 有界读取 HGLOBAL，不假设载荷已终止；文本在缓冲区中找不到 `L'\0'`、文件列表为空或结构非法、格式/存储介质不匹配时返回空结果，`GetFormatData` 会先清空输出。
- `DragDataBuilder` 会忽略含嵌入 NUL 的文本、空文件列表、含空路径/NUL 的路径列表和无效自定义格式名；没有任何有效载荷时 `Window::BeginDrag` 返回 `DROPEFFECT_NONE`。
- 落点在每次拖动更新时重新检查有效启用、可见、只读和元素生命周期；目标在回调中隐藏、禁用或被销毁时会派发离开并取消效果。窗口在 `IDataObject::SetData(..., fRelease=TRUE)` 的不支持格式、介质不匹配和错误路径上也会释放 `STGMEDIUM`。

###block_red_start
**易错**

- `DragEventArgs.x/y` 是**元素相对 DIP**（不是屏幕像素）。
- 拖放路由不持有会跨回调失效的裸目标；目标/窗口在 `DragEnter`、`DragOver`、`DragLeave` 或 `Drop` 中销毁后，旧悬停与数据对象会立即清理。`BeginDrag` 的已执行效果使用独立 receipt，`DoDragDrop` 期间源窗口销毁也不会在消息循环返回后访问已亡窗口。
- `Expander` 的展开高度由动画进度进入 `Measure`，不再写用户可见的 `height_`；父布局仍会随动画收拢/推开后续元素。
- 初始折叠时也会测量一次 content；展开状态的内容始终留在 `childrenView_` 中，避免折叠再展开后内容不显示。
- 内容裁剪会留 at least 4px bleed（并叠加 content 自身 bleed），避免 ComboBox 边框/阴影/焦点环被切。
###block_red_end

- **`版本`**：折叠/展开用与页面切换相同的 **smoothstep 缓动**；箭头随同一缓动**旋转**（收起向下 → 展开向上）。`v1.26.0` 修复首次展开未测量、折叠再展开内容丢失和内容裁剪。
- **`版本`**：标题条悬停**高亮**（圆角）；`ComboBox` 下拉箭头同样改为随展开**旋转**的 chevron。
- 图片展示用 `Label`：`SetImage` + `SetImageFit(true)`（等比缩放至完整可见）+ `SetDragSource`（拖出）。
- **`版本`**：整窗接收——`Window::SetDropTargetEnabled(true)` + 窗口级 `DragEnter/DragOver/DragLeave/Drop`（`x/y` 为客户区 DIP）。
- **`版本`**：`Expander::SetIcon(Icon, size)` 在标题前加图标；`TextEdit` 撤销/重做改为标准方案（撤销/重做都还原当时的选区与光标）。