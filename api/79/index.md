###block_green_start
**推荐**

- 用 AddItem/AddCheckItem/AddSubmenu 声明一个短生命周期菜单，再交给按钮、上下文菜单或 `ShowAt`。
###block_green_end

###block_orange_start
**警告**

- 菜单是临时顶层；回调里不要再同步遍历已经关闭的菜单对象，持有 shared_ptr 或依赖框架保活。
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
- 弹出窗口用 `WS_EX_NOACTIVATE|TOOLWINDOW|TOPMOST`、无 DWM 边框，`WM_MOUSEACTIVATE` 返回 `MA_NOACTIVATE` 不抢焦点。
- 菜单未限宽时按全部项目文字、粗体默认项与快捷键列完整测量宽度，不把可读标签压缩为省略号。

###block_red_start
**易错**

- `CloseAll()` 只销毁 HWND；对象的 `shared_ptr`/`unique_ptr` 在消息处理器**之外**析构。
###block_red_end