###block_green_start
**Recommended**

- Build a short-lived Menu with AddItem/AddCheckItem/AddSubmenu, then hand it to a Button, context menu or `ShowAt`.
- A `StatusBar`'s default `SurfaceAlt` fill is multiplied by the active large-surface `SurfaceOpacity` (Fluent default 0.40), so the Acrylic / Mica backdrop remains visible. A custom Provider should not make the status bar fully transparent with `None`; override `Surface.Opacity` when a lighter or stronger tint is required.
###block_green_end

###block_orange_start
**Warning**

- Menus are temporary top-level objects; do not synchronously walk a closed menu from its own callback.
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
std::function<void()> onClosed;   // fired after the popup closes
void ShowAt(int screenX, int screenY);   void ShowAtCursor();   // standalone popup (tray / right-click)
```
- `AddRow` creates a horizontal row (`Type::Row`); children keep independent icon/text/enabled/danger/shortcut/submenu state. Each cell has its own hover area; the Row itself is not a clickable command.
- `MenuRowLayout::IconTop` puts the icon above centered text; `ContentFit` measures content before distributing width, while `Equal` divides the row evenly. Insert a vertical divider inside a Row with `Menu::MakeSeparator()`.
- `MenuItem::icon` is an independent `UIElement`; `SetGlyphIcon` / `SetImageIcon` create their own `Label`. Do not reuse one visual element across menu items.
- Menu callbacks are still deferred to the UI frame; a Row child callback fires exactly once.
- `AddCheckItemCb` / `AddCheckItemRadio` observe the menu item through a weak reference; if the item is deleted before the callback runs, the old callback expires and never accesses the destroyed object.

###block_red_start
**Pitfall**

- item callbacks are deferred via `PostToUIThread` (they often open modal dialogs; closing the menu on the current WndProc stack would cause UAF).
###block_red_end