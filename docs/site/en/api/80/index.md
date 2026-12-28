###block_green_start
**Recommended**

- Build a short-lived Menu with AddItem/AddCheckItem/AddSubmenu, then hand it to a Button, context menu or `ShowAt`.
###block_green_end

###block_orange_start
**Warning**

- Menus are temporary top-level objects; do not synchronously walk a closed menu from its own callback.
###block_orange_end

```cpp
class MenuWindowBase : public Window {
    bool CreatePopup(int widthDip, int heightDip, int screenX, int screenY);
    void ShowAtPoint(int x, int y);  void Hide();  void CloseAll();
    void SetStandalone(bool);  bool IsPointInPopupTree(POINT ptScreen);
    virtual bool OnMenuKeyDown(int vk);
};
class MenuWindow : public MenuWindowBase {
    MenuWindow(std::shared_ptr<Menu> menu, HWND ownerHwnd, int x, int y);
};
```
- Popups use `WS_EX_NOACTIVATE|TOOLWINDOW|TOPMOST`, no DWM frame, return `MA_NOACTIVATE` so they never steal focus.
- An unconstrained menu measures every label, bold default item and shortcut column at full width instead of collapsing readable text to ellipses.

###block_red_start
**Pitfall**

- `CloseAll()` destroys HWNDs only; the object `shared_ptr`/`unique_ptr` destructs outside the message handler.
###block_red_end