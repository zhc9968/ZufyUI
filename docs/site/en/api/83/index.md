###block_green_start
**Recommended**

- Build a short-lived Menu with AddItem/AddCheckItem/AddSubmenu, then hand it to a Button, context menu or `ShowAt`.
###block_green_end

###block_orange_start
**Warning**

- Menus are temporary top-level objects; do not synchronously walk a closed menu from its own callback.
###block_orange_end

```cpp
class MenuBar : public UIElement {
    int AddMenu(const std::wstring& title, std::shared_ptr<Menu> menu = nullptr);   // auto-created if omitted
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
- `MenuBar` opens the entry's `Menu` on click (reusing the menu popup); hovering only highlights, it does **not** auto-expand; the open entry stays "pressed" until the menu closes.
- Attach to a window with `Window::SetMenuBar` / `SetStatusBar` (see "Custom title bar").
- **`Version`**: `v2.5.0` puts Fluent `SurfaceAlt × Opacity × SurfaceOpacity` into the actual `StatusBar::Draw()` paint multiplier, verified by an offscreen WIC pixel regression as neither opaque white nor fully transparent.

###block_orange_start