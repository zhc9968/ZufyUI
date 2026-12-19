###block_green_start
**推荐**

- 整页滚动直接用 `Page::SetScrollableContent`；Card 默认不缓存，阴影模式按需显式选择。
###block_green_end

###block_orange_start
**警告**

- 布局缓存是逐控件的，不是整页位图；内容或状态变化后按契约调用 `RequestRepaint`，不要期待父缓存替子控件失效。
###block_orange_end

```cpp
class LayoutHost : public UIElement {
    std::shared_ptr<UIElement> GetLayout() const;  void SetLayout(...);
    std::shared_ptr<UIElement> GetContent() const; void SetContent(...);   // 单内容别名
    void SetContentAlignment(LayoutAlignment h, LayoutAlignment v);        // 默认 Stretch
};
class Card  : public LayoutHost { DefaultPadding=12; DefaultCornerRadius=8; ... };
void SetHoverAnimationEnabled(bool);   bool IsHoverAnimationEnabled() const;   // 默认 false
void SetClickEnabled(bool);   bool IsClickEnabled() const;   ZSignal<> Clicked;   // 整卡点击
void SetPressedBackgroundColor(Color);
void SetPressAnimationSpeed(float);
void SetContent(const std::wstring& title, const std::wstring& description, std::shared_ptr<UIElement> action=nullptr);
class Page  : public LayoutHost { DefaultPadding=10; ... };
void Page::SetScrollableContent(std::shared_ptr<UIElement> content);   // 一行套 ScrollViewer(fill)+8px 边距
```
- `LayoutHost` 是“单内容宿主”；`Card` 是带圆角/描边的静态卡片，默认不播放悬停动画；需要悬停效果时显式调用 `SetHoverAnimationEnabled(true)` 或设置悬停颜色/速度。`Page` 是 `TabView`/`PageHost` 的页面容器。
- `LayoutHost::SetLayout` / `SetContent` 以及 `PageHost`、`TabView`、`SplitView`、`Drawer`、`Expander` 等单内容/多内容替换接口都遵守同一归属规则：无效或循环子树不会替换现有内容，失败时旧子树仍有效。
- `SetClickEnabled(true)` 让整张卡片成为点击目标（手型、Hover、Pressed、`Clicked`）；默认颜色取主题 `ControlHover` / `ControlPressed`，按下与松开都有连续动画，适合导航卡与功能卡。
- `SetContentAlignment(Center, Center)` 可让 Page/Card 的内容整体居中；默认 `Stretch` 保持旧行为。
- 空内容时，`Card/Page` 的显式 `SetWidth/SetHeight` 仍然生效；`ScrollViewer` 无内容时也返回显式/有限视口尺寸。
- `Card::UseCache()` 默认 false，阴影不会隐式开启缓存；需要缓存时显式 `SetUseCache(true)`。`Page::UseCache()` = false。