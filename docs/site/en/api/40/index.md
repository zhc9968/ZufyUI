###block_green_start
**Recommended**

- Use `Page::SetScrollableContent` for page scrolling; Card caching is off and shadow mode is explicitly selected.
###block_green_end

###block_orange_start
**Warning**

- Caches are per control, never a flattened page bitmap; mark content/state changes with `RequestRepaint`.
###block_orange_end

```cpp
class LayoutHost : public UIElement {
    std::shared_ptr<UIElement> GetLayout() const;  void SetLayout(...);
    std::shared_ptr<UIElement> GetContent() const; void SetContent(...);   // single-content alias
    void SetContentAlignment(LayoutAlignment h, LayoutAlignment v);        // default Stretch
};
class Card : public LayoutHost { DefaultPadding=12; DefaultCornerRadius=8; ... };
void SetHoverAnimationEnabled(bool);   bool IsHoverAnimationEnabled() const;   // default false
void SetClickEnabled(bool);   bool IsClickEnabled() const;   ZSignal<> Clicked;   // whole-card click
void SetPressedBackgroundColor(Color);
void SetPressAnimationSpeed(float);
void SetContent(const std::wstring& title, const std::wstring& description, std::shared_ptr<UIElement> action=nullptr);
class Page : public LayoutHost { DefaultPadding=10; ... };
void Page::SetScrollableContent(std::shared_ptr<UIElement> content);   // one line: wrap in ScrollViewer(fill)+8px
```
- `LayoutHost` is a single-content host; `Card` is a rounded/bordered static card with no hover animation by default; opt in with `SetHoverAnimationEnabled(true)` or by setting hover colors/speed. `Page` is the page container for `TabView`/`PageHost`.
- `LayoutHost::SetLayout` / `SetContent` and the single/multi-content replacement APIs of `PageHost`, `TabView`, `SplitView`, `Drawer`, `Expander`, etc. follow the same ownership rule: an invalid or cyclic subtree never replaces the current content, so the old subtree remains valid on failure.
- `SetClickEnabled(true)` makes the whole card a click target (hand cursor, Hover, Pressed, `Clicked`); defaults use theme `ControlHover` / `ControlPressed`, with continuous press/release animation. Suitable for navigation and feature cards.
- `SetContentAlignment(Center, Center)` centers Page/Card content; default `Stretch` keeps old behaviour.
- With no content, explicit `SetWidth/SetHeight` on `Card/Page` still applies; a `ScrollViewer` without content also returns its explicit/finite viewport size.
- `Card::UseCache()` defaults to false; setting a shadow does not implicitly enable caching. Opt in with `SetUseCache(true)`. `Page::UseCache()` = false.