###block_green_start
**推荐**

- 用 AddItem/AddCheckItem/AddSubmenu 声明一个短生命周期菜单，再交给按钮、上下文菜单或 `ShowAt`。
- `StatusBar` 的默认 `SurfaceAlt` 背景会乘以当前大表面的 `SurfaceOpacity`（Fluent 默认 0.40），因此始终能透出 Acrylic / Mica；自定义 Provider 不应把状态栏默认设成全透明 `None`，需要更弱或更强时覆盖 `Surface.Opacity`。
###block_green_end

###block_orange_start
**警告**

- 菜单是临时顶层；回调里不要再同步遍历已经关闭的菜单对象，持有 shared_ptr 或依赖框架保活。
###block_orange_end

```cpp
void AddItem(const std::wstring& text, std::function<void()> cb = nullptr, int id = 0);
void AddCheckItem(const std::wstring& text, bool checked);
void AddCheckItemCb(const std::wstring& text, bool checked, std::function<void(bool)> onToggle);
void AddCheckItemRadio(const std::wstring& text, bool checked, std::function<void(bool)> onToggle);
void AddSeparator();   void AddSubmenu(const std::wstring& text, std::shared_ptr<Menu> submenu, int id=0);
static std::shared_ptr<MenuItem> MakeItem(const std::wstring& text, std::function<void()> cb = nullptr, int id = 0);
static std::shared_ptr<MenuItem> MakeSeparator();
void AddRow(std::vector<std::shared_ptr<MenuItem>> children, MenuRowOptions options = {});
std::vector<std::shared_ptr<MenuItem>> items;
std::function<void(Menu&)> onOpening;   ZSignal<int> ItemSelected;
std::function<void()> onClosed;   // 弹出层关闭后回调
void ShowAt(int screenX, int screenY);   void ShowAtCursor();   // 独立弹出（托盘/右键）
```
- `AddRow` 创建一个横向行（`Type::Row`）；子项使用独立图标/文字/禁用/danger/快捷键/子菜单。行内每项拥有独立 hover 区域，Row 本身不是可点击命令。
- `MenuRowLayout::IconTop` 使用图标在上、文字在下；`ContentFit` 按内容测宽后分配，`Equal` 均分；Row 内可用 `Menu::MakeSeparator()` 插入竖向分割线。
- `MenuItem::icon` 是独立 `UIElement`；`SetGlyphIcon` / `SetImageIcon` 会创建自己的 `Label`，不要跨菜单项复用同一可视元素。
- 菜单回调仍然推迟到 UI 帧执行；Row 子项回调只触发一次。
- `AddCheckItemCb` / `AddCheckItemRadio` 用弱引用观察菜单项；菜单项在回调执行前被删除时，旧回调会自动失效，不会访问已销毁对象。

###block_red_start
**易错**

- 菜单项回调会 `PostToUIThread` **推迟到当前消息之后**执行（因为回调常开模态框，若在当前 WndProc 栈上关菜单会触发 UAF）。
###block_red_end