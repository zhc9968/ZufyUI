###block_green_start
**Recommended**

- Use `SetContent` plus Trigger/Placement for a normal Flyout, Pin for persistent panels, and the RichToolTip struct for rich hints.
###block_green_end

###block_orange_start
**Warning**

- Flyout windows and anchor elements can be destroyed in different message loops; manage them with shared_ptr/weak lifetime.
###block_orange_end

###block_red_start
**Error**

- Do not assume an old Flyout message stack has finished when its button callback returns; Window message keep-alive must unwind it safely.
###block_red_end

- `Flyout` is a small application popup ported from the community ordinary-window path. It supports `Hover / Click / RightClick / Manual`, edge flipping, nesting, dragging, Pin, outside clicks, layered Esc close and focus restoration.
- `FlyoutFrame` paints a complete opaque surface from `ThemeRole::Backdrop`; `SetBackgroundColor` is an explicit override. `RichToolTip` is itself a passive, click-through Flyout, defaulting to a 450 ms open delay and 6 s duration.
- `HoverTick` is the window-level 16 ms lifecycle beat. Inactive popups synchronize their timer from `WM_WINDOWPOSCHANGED`, because `WM_SHOWWINDOW` cannot be assumed to arrive.

```cpp
enum class FlyoutTrigger { Hover, Click, RightClick, Manual };
enum class FlyoutPlacement { Bottom, Top, Left, Right };
enum class FlyoutAlignment { Start, Center, End };
struct RichToolTip {
    std::wstring title, description, shortcut;
    std::shared_ptr<Image> image;
    float maxWidth = 320.0f, imageSize = 32.0f;
    int openDelay = 450, closeDelay = 120, duration = 6000, fadeDuration = 100;
    FlyoutPlacement placement = FlyoutPlacement::Top;
};
class Flyout {
public:
    void SetContent(std::shared_ptr<UIElement>);
    std::shared_ptr<UIElement> GetContent() const;
    void SetTrigger(FlyoutTrigger);
    void SetOpenOnClick(bool);
    void SetPlacement(FlyoutPlacement);
    void SetAlignment(FlyoutAlignment);
    void SetOpenDelay(int); void SetCloseDelay(int);
    void SetMinSize(float, float); void SetMaxSize(float, float);
    void SetPadding(float, float, float, float);
    void SetCornerRadius(float);
    void SetPinnable(bool); void SetDraggable(bool); void SetSnapDistance(int);
    void SetArrowVisible(bool); void SetShadow(bool);
    void SetBackgroundColor(Color); void SetOpacity(float);
    bool Show(); bool ShowInteractive(); void Hide(); bool IsOpen() const;
    void SetPinned(bool); bool IsPinned() const; HWND GetHwnd() const;
    ZSignal<> Opened, Closed; ZSignal<bool> PinnedChanged;
};
void UIElement::SetFlyout(std::shared_ptr<Flyout>);
void UIElement::SetRichToolTip(const RichToolTip&);
void UIElement::ClearRichToolTip();
```