###block_green_start
**推荐**

- 普通浮层用 `SetContent` + Trigger/Placement；需要常驻就 Pin，RichToolTip 用结构体配置。
###block_green_end

###block_orange_start
**警告**

- Flyout 的窗口和宿主元素可能在不同消息循环中被销毁；调用方用 shared_ptr/weak 管理生命周期。
###block_orange_end

###block_red_start
**错误**

- 不要在按钮回调里假设旧 Flyout 消息栈已经结束；Windows 消息处理场景必须由 Window 消息保活收尾。
###block_red_end

- `Flyout` 是从社区普通窗口路径移植的小型应用浮层，支持 `Hover / Click / RightClick / Manual`、自动翻转、嵌套、拖动、Pin、外部点击、Esc 逐层关闭和焦点恢复。
- `FlyoutFrame` 以 `ThemeRole::Backdrop` 绘制完整不透明表面；`SetBackgroundColor` 可显式覆盖。`RichToolTip` 本身就是被动、点击透明的 Flyout，默认 450 ms 打开、6 s 持续。
- `HoverTick` 是窗口级 16 ms 生命周期节拍；无激活弹出层通过 `WM_WINDOWPOSCHANGED` 补同步定时器，不能依赖 `WM_SHOWWINDOW` 必然送达。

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