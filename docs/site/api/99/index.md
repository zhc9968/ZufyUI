###block_green_start
**推荐**

- 用 `SetContent` 提供折叠内容，`SetExpanded/Toggle` 控制状态，`ExpandedChanged` 同步业务；标题图标由 `SetIcon` 设置。
###block_green_end

```cpp
// ---- Expander：可折叠卡片 ----
class Expander : public UIElement {
    Expander(const std::wstring& title = L"", const std::wstring& subtitle = L"");
    void SetTitle/SetSubtitle(const std::wstring&);   void SetContent(std::shared_ptr<UIElement>);
    std::shared_ptr<UIElement> GetContent() const;
    void SetExpanded(bool);   bool IsExpanded() const;   void Toggle();
    void SetIcon(Icon, float size = 22.0f);   // 标题前图标（None = 无）
    ZSignal<bool> ExpandedChanged;
};

```