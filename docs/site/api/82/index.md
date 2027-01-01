###block_green_start
**推荐**

- 用 AddItem/AddCheckItem/AddSubmenu 声明一个短生命周期菜单，再交给按钮、上下文菜单或 `ShowAt`。
###block_green_end

###block_orange_start
**警告**

- 菜单是临时顶层；回调里不要再同步遍历已经关闭的菜单对象，持有 shared_ptr 或依赖框架保活。
###block_orange_end

```cpp
class MenuBar : public UIElement {
    int AddMenu(const std::wstring& title, std::shared_ptr<Menu> menu = nullptr);   // menu 省略自动建
    std::shared_ptr<Menu> GetMenu(int i) const;   int MenuCount() const;   void CloseMenu();
    void SetFont(const FontSpec&);   void SetTextColor(Color);   void SetHoverColor(Color);   void SetOpenColor(Color);
};
class StatusBar : public UIElement {
    int AddPanel(const std::wstring& text, bool rightAlign = false);
    int AddPanel(Icon, const std::wstring& text, bool rightAlign = false);
    void SetPanelText(int i, const std::wstring&);   void SetPanelIcon(int i, Icon);   int PanelCount() const;
    void SetFont(const FontSpec&);   void SetColors(Color bg, Color border, Color text);
};
```
- `MenuBar` 点击条目弹出该 `Menu`（复用菜单弹层）；**悬停只高亮、不自动展开**；菜单打开期间条目保持“按下”，关闭后复原。
- 用 `Window::SetMenuBar` / `SetStatusBar` 挂到窗口（见「自定义标题栏」）。
- **`版本`**：`v2.4.2` 修复 Fluent 状态栏不透明与自定义 Provider 全透明两条偏差，统一使用 `SurfaceAlt × SurfaceOpacity`。

###block_orange_start