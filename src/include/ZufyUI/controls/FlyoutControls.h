#pragma once
#include "ZufyUI/controls/MenuPanelsControls.h"

namespace ZufyUI {

    // ============================================================================
    // Flyout / RichToolTip —— 从社区版普通窗口路径人工移植
    // 不引入 EmbeddedSurface、声明式 UI、绑定或第二套样式系统。
    // ============================================================================
    struct RichToolTip {
        std::wstring title;
        std::wstring description;
        std::wstring shortcut;
        std::shared_ptr<Image> image;
        float imageSize = 32.0f;
        float maxWidth = 320.0f;
        FlyoutPlacement placement = FlyoutPlacement::Top;
        int openDelay = 450;
        int closeDelay = 120;
        int duration = 6000;
        int fadeDuration = 100;
    };

    namespace detail {
        inline RECT PlaceFlyout(RECT anchor, SIZE size, RECT work,
                                FlyoutPlacement& side, FlyoutAlignment align,
                                int gap, POINT offset = {}) {
            const LONG w = max(1L, min(size.cx, work.right - work.left));
            const LONG h = max(1L, min(size.cy, work.bottom - work.top));
            bool horizontal = side == FlyoutPlacement::Left || side == FlyoutPlacement::Right;
            LONG before = horizontal ? anchor.left - work.left : anchor.top - work.top;
            LONG after = horizontal ? work.right - anchor.right : work.bottom - anchor.bottom;
            bool prior = side == FlyoutPlacement::Left || side == FlyoutPlacement::Top;
            if (max(before, after) < (horizontal ? w : h) + gap) {
                const LONG otherBefore = horizontal ? anchor.top - work.top : anchor.left - work.left;
                const LONG otherAfter = horizontal ? work.bottom - anchor.bottom : work.right - anchor.right;
                if (max(otherBefore, otherAfter) >= (horizontal ? h : w) + gap) {
                    horizontal = !horizontal;
                    before = otherBefore;
                    after = otherAfter;
                    prior = before > after;
                }
            }
            if ((prior ? before : after) < (horizontal ? w : h) + gap &&
                (prior ? after > before : before > after))
                prior = !prior;
            side = horizontal
                ? (prior ? FlyoutPlacement::Left : FlyoutPlacement::Right)
                : (prior ? FlyoutPlacement::Top : FlyoutPlacement::Bottom);
            auto start = [align](LONG a, LONG b, LONG extent) {
                if (align == FlyoutAlignment::Center) return (a + b - extent) / 2;
                return align == FlyoutAlignment::End ? b - extent : a;
            };
            LONG x = horizontal
                ? (prior ? anchor.left - w - gap : anchor.right + gap)
                : start(anchor.left, anchor.right, w);
            LONG y = horizontal
                ? start(anchor.top, anchor.bottom, h)
                : (prior ? anchor.top - h - gap : anchor.bottom + gap);
            x = max(work.left, min(x + offset.x, work.right - w));
            y = max(work.top, min(y + offset.y, work.bottom - h));
            return { x, y, x + w, y + h };
        }

        class FlyoutWindow final : public Window {
        public:
            bool passive = false;
            std::function<bool(POINT)> dragMove;
            std::function<void()> dragEnd;
            DWORD GetCreateStyle() const override { return WS_POPUP; }
            DWORD GetCreateExStyle() const override {
                return WS_EX_TOOLWINDOW | WS_EX_NOREDIRECTIONBITMAP |
                    (passive ? WS_EX_NOACTIVATE | WS_EX_TRANSPARENT : 0);
            }
            bool WantDwmChrome() const override { return false; }
            bool WantBackdrop() const override { return false; }
            bool OnWindowMessage(UINT msg, WPARAM, LPARAM lParam, LRESULT* result) override {
                if (msg == WM_MOUSEMOVE && dragMove) {
                    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                    if (ClientToScreen(GetHwnd(), &pt) && dragMove(pt)) {
                        *result = 0;
                        return true;
                    }
                }
                if (msg == WM_LBUTTONUP && dragEnd) dragEnd();
                if (passive && msg == WM_NCHITTEST) {
                    *result = HTTRANSPARENT;
                    return true;
                }
                if (passive && msg == WM_MOUSEACTIVATE) {
                    *result = MA_NOACTIVATE;
                    return true;
                }
                if (msg == WM_MOUSEACTIVATE) {
                    *result = MA_ACTIVATE;
                    return true;
                }
                return false;
            }
        };

        class FlyoutFrame final : public ColumnBox {
        public:
            float radius = 8.0f;
            float border = 9.0f;
            bool shadow = true;
            bool arrow = true;
            FlyoutPlacement side = FlyoutPlacement::Bottom;
            std::optional<Color> background;
            Thickness padding{ 12, 12, 12, 12 };
            bool passive = false;

            AccessibleRole DefaultAccessibleRole() const override {
                return passive ? AccessibleRole::ToolTip : ColumnBox::DefaultAccessibleRole();
            }
            UIElement* HitTest(float x, float y) override {
                return passive ? nullptr : ColumnBox::HitTest(x, y);
            }
            FlyoutFrame() { SetUseCache(false); }
            void ArrangeOverride(const Rect& r) override {
                ColumnBox::ArrangeOverride(Rect(
                    r.x + border + padding.left,
                    r.y + border + padding.top,
                    max(1.0f, r.width - 2.0f * border - padding.left - padding.right),
                    max(1.0f, r.height - 2.0f * border - padding.top - padding.bottom)));
                arrangedRect_ = r;
            }
            void Draw(ID2D1RenderTarget* rt) override {
                if (!rt || !visible_) return;
                const Rect r = arrangedRect_;
                const D2D1_RECT_F box = D2D1::RectF(
                    r.x + border, r.y + border,
                    r.x + r.width - border, r.y + r.height - border);
                if (box.right <= box.left || box.bottom <= box.top) return;
                Window* window = GetWindow();
                const Theme& theme = window ? window->GetTheme() : ThemeManager::AppTheme();
                // 与社区版默认外观一致：Flyout 的实心表面取主题 Backdrop，
                // 而不是可能带透明度的大表面填充。显式背景仍可按调用方设置透出。
                Color bgColor = background.value_or(theme.Get(ThemeRole::Backdrop));
                ComPtr<ID2D1SolidColorBrush> surfaceBrush;
                if (FAILED(rt->CreateSolidColorBrush(bgColor.ToD2D(), &surfaceBrush)) || !surfaceBrush)
                    return;
                if (shadow && theme.name != L"HighContrast") {
                    ComPtr<ID2D1SolidColorBrush> shadowBrush;
                    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0.035f), &shadowBrush)) &&
                        shadowBrush) {
                        for (int i = 8; i >= 1; --i)
                            rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(
                                box.left - i, box.top - i + 1,
                                box.right + i, box.bottom + i + 1),
                                radius + i, radius + i), shadowBrush.Get());
                    }
                }
                const float drawRadius = theme.name == L"HighContrast" ? 0.0f : radius;
                rt->FillRoundedRectangle(
                    D2D1::RoundedRect(box, drawRadius, drawRadius), surfaceBrush.Get());
                if (theme.name == L"HighContrast") {
                    ComPtr<ID2D1SolidColorBrush> borderBrush;
                    const Color borderColor = theme.Get(ThemeRole::Border);
                    if (SUCCEEDED(rt->CreateSolidColorBrush(borderColor.ToD2D(), &borderBrush)) && borderBrush)
                        rt->DrawRectangle(box, borderBrush.Get(), 2.0f);
                    return;
                }
                if (arrow) {
                    float x = min(box.left + 24.0f, (box.left + box.right) * 0.5f);
                    float y = min(box.top + 20.0f, (box.top + box.bottom) * 0.5f);
                    if (side == FlyoutPlacement::Bottom) y = box.top;
                    if (side == FlyoutPlacement::Top) y = box.bottom;
                    if (side == FlyoutPlacement::Left) x = box.right;
                    if (side == FlyoutPlacement::Right) x = box.left;
                    if (surfaceBrush) {
                        D2D1_MATRIX_3X2_F saved{};
                        rt->GetTransform(&saved);
                        rt->SetTransform(D2D1::Matrix3x2F::Rotation(45.0f, D2D1::Point2F(x, y)) * saved);
                        rt->FillRectangle(D2D1::RectF(x - 5, y - 5, x + 5, y + 5), surfaceBrush.Get());
                        rt->SetTransform(saved);
                    }
                }
            }
        };
    }

    class Flyout : public std::enable_shared_from_this<Flyout> {
        friend class UIElement;
        using Ptr = std::shared_ptr<Flyout>;
        UIElement* anchor_ = nullptr;
        std::weak_ptr<UIElement::LifetimeState> lifetime_;
        std::shared_ptr<UIElement> content_;
        std::shared_ptr<detail::FlyoutFrame> frame_;
        std::shared_ptr<detail::FlyoutWindow> popup_;
        std::weak_ptr<Flyout> parent_;
        std::weak_ptr<Flyout> previousParent_;
        Window* root_ = nullptr;
        Connection tick_, closed_, deactivated_, popupClosed_, theme_, mouseDown_;
        FlyoutTrigger trigger_ = FlyoutTrigger::Click;
        bool alsoClick_ = false;
        static constexpr float openingOpacity_ = 0.65f;
        FlyoutPlacement side_ = FlyoutPlacement::Bottom;
        FlyoutAlignment align_ = FlyoutAlignment::Start;
        Thickness padding_{ 12, 12, 12, 12 };
        Size min_{ 96, 32 }, max_{ 400, 600 };
        POINT offset_{};
        DWORD openDelay_ = 300, closeDelay_ = 400, start_ = 0, shown_ = 0;
        std::optional<DWORD> outside_;
        bool pending_ = false, interacted_ = false, wasDown_ = false;
        bool pinAllowed_ = false, dragAllowed_ = false, pinned_ = false, dragging_ = false;
        bool headerVisible_ = true;
        bool arrow_ = true, shadow_ = true;
        bool windowDropTarget_ = false;
        float radius_ = 8.0f, opacity_ = 1.0f;
        int fadeMs_ = 120, snap_ = 10;
        std::optional<Color> background_;
        std::weak_ptr<Button> pinButton_;
        POINT dragStart_{};
        RECT bounds_{}, dragRect_{};
        bool closing_ = false, passive_ = false, fadingIn_ = false;
        DWORD duration_ = 0;
        std::optional<DWORD> fadeOut_;
        int escapeId_ = 0;
        std::weak_ptr<UIElement::LifetimeState> previousFocusLife_;
        UIElement* previousFocus_ = nullptr;

        static std::vector<Ptr>& Active() {
            // The library owns a single UI thread (AppCore::InitializeUIThread);
            // a process-wide active stack avoids MSVC 14.52 header-unit import
            // consumers cloning destructible thread_local state into their module
            // TU, which emits a C++-mangled __tlregdtor reference unmatched by the
            // C runtime symbol.
            static std::vector<Ptr> list;
            return list;
        }
        bool ValidAnchor() const {
            auto life = lifetime_.lock();
            if (!life || !life->alive.load(std::memory_order_acquire)) return false;
            Window* w = anchor_ ? anchor_->GetWindow() : nullptr;
            return anchor_ && w && w->GetHwnd() && anchor_->IsEffectivelyEnabled() &&
                [this] {
                    for (const UIElement* e = anchor_; e; e = e->GetParent())
                        if (!e->IsVisible()) return false;
                    return true;
                }();
        }
        bool ChildOf(const Flyout* target) const {
            for (auto p = parent_.lock(); p; p = p->parent_.lock())
                if (p.get() == target) return true;
            return false;
        }
        bool UnderPinnedPanel() const {
            for (auto p = parent_.lock(); p; p = p->parent_.lock())
                if (p->pinned_) return true;
            return false;
        }
        bool IsInside(POINT pt) const {
            if (PtInRect(&bounds_, pt)) return true;
            for (const auto& child : Active())
                if (child->ChildOf(this) && PtInRect(&child->bounds_, pt)) return true;
            return false;
        }
        RECT AnchorRect() const {
            Window* w = anchor_ ? anchor_->GetWindow() : nullptr;
            if (!w) return {};
            D2D1_RECT_F rc = anchor_->GetArrangedRect().ToD2D();
            for (const UIElement* e = anchor_; e; e = e->GetParent()) {
                if (auto clip = e->GetClipRect()) {
                    rc.left = max(rc.left, clip->left);
                    rc.top = max(rc.top, clip->top);
                    rc.right = min(rc.right, clip->right);
                    rc.bottom = min(rc.bottom, clip->bottom);
                }
            }
            const float scale = w->GetDpiScale() / 96.0f;
            RECT a{ lround(rc.left * scale), lround(rc.top * scale),
                    lround(rc.right * scale), lround(rc.bottom * scale) };
            RECT client{}, clipped{};
            GetClientRect(w->GetHwnd(), &client);
            if (!IntersectRect(&clipped, &client, &a)) return {};
            MapWindowPoints(w->GetHwnd(), nullptr, (POINT*)&clipped, 2);
            return clipped;
        }
        RECT Work(RECT a) const {
            MONITORINFO m{ sizeof(m) };
            if (!GetMonitorInfoW(MonitorFromRect(&a, MONITOR_DEFAULTTONEAREST), &m) &&
                !SystemParametersInfoW(SPI_GETWORKAREA, 0, &m.rcWork, 0))
                m.rcWork = { 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) };
            return m.rcWork;
        }
        RECT Calculate(RECT a) {
            const float scale = anchor_->GetWindow()->GetDpiScale() / 96.0f;
            const RECT work = Work(a);
            auto lock = (popup_ ? popup_.get() : anchor_->GetWindow())->LockRender();
            const float extraX = padding_.left + padding_.right + 2.0f * frame_->border;
            const float extraY = padding_.top + padding_.bottom + 2.0f * frame_->border;
            const float availableW = min(max_.width, (work.right - work.left) / scale);
            const float availableH = min(max_.height, (work.bottom - work.top) / scale);
            Size desired = frame_->Measure(Size(max(1.0f, availableW - extraX),
                max(1.0f, availableH - extraY)));
            auto dim = [scale](float value, float lo, float hi) {
                return LONG(ceilf(min(hi, max(lo, value)) * scale));
            };
            SIZE size{ dim(desired.width + extraX, min_.width, max_.width),
                       dim(desired.height + extraY, min_.height, max_.height) };
            FlyoutPlacement side = side_;
            RECT bounds = detail::PlaceFlyout(a, size, work, side, align_, 0,
                { lround(offset_.x * scale), lround(offset_.y * scale) });
            frame_->side = side;
            return bounds;
        }
        void MoveTo(RECT rect) {
            bounds_ = rect;
            if (popup_ && popup_->GetHwnd())
                SetWindowPos(popup_->GetHwnd(), nullptr, rect.left, rect.top,
                    rect.right - rect.left, rect.bottom - rect.top,
                    SWP_NOZORDER | SWP_NOACTIVATE);
        }
        void CancelPending() {
            if (pending_) {
                pending_ = false;
                tick_.disconnect();
            }
        }
        bool Request(FlyoutTrigger event) {
            if (event != trigger_ && event != FlyoutTrigger::Manual &&
                !(alsoClick_ && event == FlyoutTrigger::Click))
                return false;
            if (!passive_ && anchor_ && anchor_->richTip_) anchor_->richTip_->Hide();
            if (!ValidAnchor()) return false;
            if (event == FlyoutTrigger::Hover) {
                if (pending_ || IsOpen()) return true;
                start_ = GetTickCount();
                pending_ = true;
                Window* w = anchor_->GetWindow();
                tick_.disconnect();
                tick_ = w->HoverTick.connect([weak = weak_from_this()] {
                    auto p = weak.lock();
                    if (!p || !p->pending_) return;
                    POINT pt{};
                    if (!p->ValidAnchor() || !detail::QueryCursorPosition(pt)) {
                        p->CancelPending();
                        return;
                    }
                    Window* owner = p->anchor_->GetWindow();
                    const RECT anchor = p->AnchorRect();
                    if (!PtInRect(&anchor, pt) || !owner ||
                        detail::QueryWindowAtPoint(pt) != owner->GetHwnd() ||
                        owner->IsInputBlocked() || detail::g_activeMenu || GetCapture()) {
                        p->CancelPending();
                        return;
                    }
                    ScreenToClient(owner->GetHwnd(), &pt);
                    UIElement* hit = owner->HitTestElementDIP(
                        owner->ScreenPxToDipX(pt.x), owner->ScreenPxToDipY(pt.y));
                    while (hit && hit != p->anchor_) hit = hit->GetParent();
                    if (!hit) {
                        p->CancelPending();
                        return;
                    }
                    if (GetTickCount() - p->start_ >= p->openDelay_) p->Show();
                });
                return true;
            }
            CancelPending();
            Window* owner = anchor_->GetWindow();
            if (!owner) return false;
            detail::QueueToUIThread([weak = weak_from_this(), event] {
                auto p = weak.lock();
                if (!p) return;
                if (event == FlyoutTrigger::Click && p->trigger_ == FlyoutTrigger::Hover &&
                    p->alsoClick_) {
                    p->ShowInteractive();
                    return;
                }
                if (p->IsOpen()) p->Hide();
                else if (p->Show() && p->IsOpen() && event == FlyoutTrigger::Manual) {
                    Window* target = p->popup_ ? p->popup_.get() : p->root_;
                    if (p->popup_) SetActiveWindow(target->GetHwnd());
                    p->FocusFirst(p->frame_.get());
                    p->interacted_ = true;
                    p->outside_.reset();
                }
            });
            return true;
        }
        bool FocusFirst(UIElement* elem) {
            if (!elem || !elem->IsVisible() || !elem->IsEffectivelyEnabled()) return false;
            if (elem->IsFocusable() && elem->IsTabStop()) {
                if (Window* w = elem->GetWindow()) {
                    w->FocusElement(elem);
                    return true;
                }
            }
            elem->RefreshChildren();
            for (UIElement* child : elem->GetChildren()) {
                if (FocusFirst(child)) return true;
            }
            return false;
        }
        void AddHeader() {
            if (!headerVisible_ || (!pinAllowed_ && !dragAllowed_)) return;
            auto row = std::make_shared<RowBox>();
            row->SetHeight(28.0f);
            row->SetFillWidth(true);
            row->SetSpacing(4.0f);
            auto grip = std::make_shared<Label>(L"···");
            grip->SetAccessibleName(L"拖动面板");
            grip->SetFillWidth(true);
            grip->SetHeight(28.0f);
            row->AddChild(grip);
            if (pinAllowed_) {
                auto pin = std::make_shared<Button>(L"固定");
                pin->SetWidth(64.0f);
                pin->SetHeight(28.0f);
                std::weak_ptr<Flyout> weak = weak_from_this();
                pin->Clicked.connect([weak] {
                    if (auto p = weak.lock()) p->SetPinned(!p->IsPinned());
                });
                pinButton_ = pin;
                row->AddChild(pin);
            }
            auto close = std::make_shared<Button>(L"×");
            close->SetAccessibleName(L"关闭面板");
            close->SetWidth(32.0f);
            close->SetHeight(28.0f);
            std::weak_ptr<Flyout> weak = weak_from_this();
            close->Clicked.connect([weak] {
                if (auto p = weak.lock()) p->RequestHide(true);
            });
            row->AddChild(close);
            frame_->AddChild(row);
        }
        void Drag(POINT pt) {
            const LONG dx = pt.x - dragStart_.x;
            const LONG dy = pt.y - dragStart_.y;
            RECT r = dragRect_;
            OffsetRect(&r, dx, dy);
            const RECT work = Work(r);
            const int dpi = (int)(popup_ ? popup_.get() : root_)->GetDpiScale();
            const int snap = MulDiv(snap_, max(1, dpi), 96);
            auto adjust = [snap](LONG a, LONG b, LONG low, LONG high) {
                if (a <= low + snap) return low - a;
                if (b >= high - snap) return high - b;
                return 0L;
            };
            OffsetRect(&r, adjust(r.left, r.right, work.left, work.right),
                adjust(r.top, r.bottom, work.top, work.bottom));
            MoveTo(r);
        }
        void OnPress(Window* window, float x, float y) {
            if (!IsOpen() || closing_) return;
            if (passive_) {
                RequestHide();
                return;
            }
            POINT pt{ lround(x * window->GetDpiScale() / 96.0f),
                      lround(y * window->GetDpiScale() / 96.0f) };
            ClientToScreen(window->GetHwnd(), &pt);
            if (window == popup_.get() && PtInRect(&bounds_, pt)) {
                interacted_ = true;
                wasDown_ = true;
                const float scale = window->GetDpiScale() / 96.0f;
                bool canDrag = false;
                if (headerVisible_) {
                    const float headerY =
                        (pt.y - bounds_.top) / scale - frame_->border - padding_.top;
                    const float reservedX =
                        (frame_->border + padding_.right + (pinAllowed_ ? 104.0f : 36.0f)) * scale;
                    canDrag = headerY >= 0.0f && headerY < 28.0f &&
                        bounds_.right - pt.x > reservedX;
                }
                else {
                    // 无标题栏模式：只把非交互空白区域当拖动把手，输入框/按钮照常工作。
                    UIElement* hit = frame_ ? frame_->HitTest(x, y) : nullptr;
                    bool interactive = false;
                    for (UIElement* e = hit; e; e = e->GetParent())
                        if (e->IsFocusable() && e->IsEffectivelyEnabled()) { interactive = true; break; }
                    canDrag = !interactive;
                }
                if (dragAllowed_ && canDrag) {
                    dragStart_ = pt;
                    dragRect_ = bounds_;
                    dragging_ = true;
                    if (window->GetHwnd()) SetCapture(window->GetHwnd());
                }
                return;
            }
            if (!pinned_ && !IsInside(pt) && !detail::IsPointInActiveMenuPopup(pt)) {
                RECT anchor = ValidAnchor() ? AnchorRect() : RECT{};
                if (!PtInRect(&anchor, pt)) RequestHide();
            }
        }
        void RequestHide(bool includePinned = false) {
            if (!root_) return;
            detail::QueueToUIThread(
                [weak = weak_from_this(), frame = std::weak_ptr<detail::FlyoutFrame>(frame_),
                 includePinned] {
                    auto p = weak.lock();
                    if (p && p->frame_ && p->frame_ == frame.lock() &&
                        (includePinned || !p->pinned_))
                        p->Hide();
                });
        }
        void ApplyOpacity(float value) {
            if (popup_) popup_->SetContentOpacity(clamp(value, 0.0f, 1.0f));
        }
        void Poll() {
            if (!IsOpen()) return;
            if (!root_ || !root_->GetHwnd()) {
                Hide();
                return;
            }
            if (popup_) {
                if (!popup_->GetHwnd()) {
                    Hide();
                    return;
                }
                GetWindowRect(popup_->GetHwnd(), &bounds_);
            }
            const DWORD elapsed = GetTickCount() - shown_;
            if (fadeOut_) {
                const float k = float(GetTickCount() - *fadeOut_) / max(1, fadeMs_);
                if (k >= 1.0f) {
                    Hide();
                    return;
                }
                ApplyOpacity(opacity_ * (1.0f - k));
                return;
            }
            if (fadingIn_ && fadeMs_ > 0) {
                const float k = min(1.0f, float(elapsed) / fadeMs_);
                ApplyOpacity(opacity_ * (openingOpacity_ + (1.0f - openingOpacity_) * k));
                fadingIn_ = k < 1.0f;
            }
            POINT pt{};
            if (!detail::QueryCursorPosition(pt)) return;
            const bool down = detail::QueryPointerButtonDown();
            const bool clicked = down && !wasDown_;
            wasDown_ = down;
            if (!pinned_ && (!ValidAnchor() ||
                (!UnderPinnedPanel() &&
                    (IsIconic(root_->GetHwnd()) || !IsWindowVisible(root_->GetHwnd()))))) {
                Hide();
                return;
            }
            const RECT anchor = ValidAnchor() ? AnchorRect() : RECT{};
            if (!pinned_ && IsRectEmpty(&anchor)) {
                Hide();
                return;
            }
            if (dragging_) {
                if (!detail::QueryPointerButtonDown()) {
                    dragging_ = false;
                }
                else {
                    if (abs(pt.x - dragStart_.x) < GetSystemMetrics(SM_CXDRAG) &&
                        abs(pt.y - dragStart_.y) < GetSystemMetrics(SM_CYDRAG) &&
                        EqualRect(&dragRect_, &bounds_))
                        return;
                    if (!pinned_) SetPinned(true);
                    if (IsOpen() && pinned_) Drag(pt);
                    return;
                }
            }
            if (pinned_) {
                RECT r = bounds_;
                const RECT work = Work(r);
                const LONG width = min(r.right - r.left, work.right - work.left);
                const LONG height = min(r.bottom - r.top, work.bottom - work.top);
                r.left = max(work.left, min(r.left, work.right - width));
                r.top = max(work.top, min(r.top, work.bottom - height));
                r.right = r.left + width;
                r.bottom = r.top + height;
                if (!EqualRect(&bounds_, &r)) MoveTo(r);
                return;
            }
            const RECT next = Calculate(anchor);
            if (!EqualRect(&bounds_, &next)) MoveTo(next);
            if (passive_) {
                const bool expired = duration_ && GetTickCount() - shown_ >= duration_;
                const bool over = PtInRect(&anchor, pt) &&
                    detail::QueryWindowAtPoint(pt) == anchor_->GetWindow()->GetHwnd();
                if (over) outside_.reset();
                else if (!outside_) outside_ = GetTickCount();
                if (down || expired ||
                    (outside_ && GetTickCount() - *outside_ >= closeDelay_)) {
                    if (fadeMs_ > 0) fadeOut_ = GetTickCount();
                    else Hide();
                }
                return;
            }
            if (PtInRect(&anchor, pt) || IsInside(pt) ||
                detail::IsPointInActiveMenuPopup(pt)) {
                outside_.reset();
                return;
            }
            if (clicked) {
                Hide();
                return;
            }
            if (trigger_ == FlyoutTrigger::Hover && !interacted_) {
                if (!outside_) outside_ = GetTickCount();
                if (GetTickCount() - *outside_ >= closeDelay_) Hide();
            }
        }
        static bool Escape(Window* root, int key) {
            if (key != VK_ESCAPE) return false;
            auto snapshot = Active();
            for (auto i = snapshot.rbegin(); i != snapshot.rend(); ++i) {
                if ((*i)->root_ == root && !(*i)->pinned_) {
                    auto p = *i;
                    p->RequestHide();
                    return true;
                }
            }
            return false;
        }
    public:
        ZSignal<> Opened, Closed;
        ZSignal<bool> PinnedChanged;
        ~Flyout() {
            tick_.disconnect();
        }
        void SetContent(std::shared_ptr<UIElement> value) {
            if (!IsOpen()) content_ = std::move(value);
        }
        std::shared_ptr<UIElement> GetContent() const { return content_; }
        void SetTrigger(FlyoutTrigger value) { trigger_ = value; }
        void SetOpenOnClick(bool enabled) { alsoClick_ = enabled; }
        void SetPlacement(FlyoutPlacement value) { side_ = value; }
        void SetAlignment(FlyoutAlignment value) { align_ = value; }
        void SetOffset(int x, int y) { offset_ = { x, y }; }
        void SetOpenDelay(int ms) { openDelay_ = max(0, ms); }
        void SetCloseDelay(int ms) { closeDelay_ = max(0, ms); }
        void SetMinSize(float w, float h) { min_ = { max(1.0f, w), max(1.0f, h) }; }
        void SetMaxSize(float w, float h) { max_ = { max(1.0f, w), max(1.0f, h) }; }
        void SetPadding(float l, float t, float r, float b) {
            padding_ = { max(0.0f, l), max(0.0f, t), max(0.0f, r), max(0.0f, b) };
        }
        void SetCornerRadius(float radius) { radius_ = max(0.0f, radius); }
        void SetPinnable(bool value) { pinAllowed_ = value; }
        void SetDraggable(bool value) { dragAllowed_ = value; }
        void SetSnapDistance(int dip) { snap_ = max(0, dip); }
        void SetArrowVisible(bool value) { arrow_ = value; }
        void SetShadow(bool value) { shadow_ = value; }
        void SetHeaderVisible(bool value) { headerVisible_ = value; }
        void SetWindowDropTargetEnabled(bool enabled) { windowDropTarget_ = enabled; }
        void SetBackgroundColor(Color value) { background_ = value; }
        void SetOpacity(float value) { opacity_ = clamp(value, 0.0f, 1.0f); }
        void SetAnimationDuration(int ms) { fadeMs_ = max(0, ms); }
        bool IsOpen() const { return frame_ != nullptr; }
        bool IsPinned() const { return pinned_; }
        HWND GetHwnd() const { return popup_ ? popup_->GetHwnd() : nullptr; }
        void SetPinned(bool value) {
            if (!IsOpen() || pinned_ == value) return;
            if (!value && !ValidAnchor()) {
                Hide();
                return;
            }
            pinned_ = value;
            if (pinned_) {
                previousParent_ = parent_;
                parent_.reset();
            }
            else {
                parent_ = previousParent_;
                previousParent_.reset();
                outside_.reset();
                interacted_ = false;
            }
            frame_->arrow = arrow_ && !pinned_;
            frame_->RequestRepaint();
            if (auto button = pinButton_.lock()) button->SetText(pinned_ ? L"取消" : L"固定");
            if (popup_ && popup_->GetHwnd()) {
                Window* anchorWindow = anchor_ ? anchor_->GetWindow() : nullptr;
                popup_->SetOwner(pinned_ ? nullptr : (anchorWindow ? anchorWindow : root_));
                SetWindowPos(popup_->GetHwnd(), pinned_ ? HWND_TOPMOST : HWND_NOTOPMOST,
                    0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
            }
            PinnedChanged.Fire(value);
        }
        bool ShowInteractive() {
            if (!Show() || !IsOpen()) return false;
            interacted_ = true;
            outside_.reset();
            return true;
        }
        bool Show() {
            CancelPending();
            if (closing_) return false;
            if (IsOpen()) return true;
            if (!ValidAnchor() || !content_ || content_->GetWindow() || content_->GetParent() ||
                content_.get() == anchor_)
                return false;
            const RECT anchor = AnchorRect();
            if (IsRectEmpty(&anchor)) return false;
            Window* w = anchor_->GetWindow();
            if (!w) return false;
            root_ = w;
            previousFocus_ = w->GetFocusedElement();
            previousFocusLife_ = previousFocus_ ? previousFocus_->lifetime_ : nullptr;
            for (const auto& candidate : Active()) {
                if (candidate->popup_.get() == w) {
                    parent_ = candidate;
                    root_ = candidate->root_;
                    break;
                }
            }
            frame_ = std::make_shared<detail::FlyoutFrame>();
            frame_->padding = padding_;
            frame_->passive = passive_;
            frame_->SetFocusScope(!passive_ ? 1 : 0);
            frame_->radius = root_->GetTheme().name == L"HighContrast" ? 0.0f : radius_;
            frame_->arrow = arrow_;
            frame_->shadow = shadow_;
            frame_->background = background_;
            frame_->SetAccessibleName(anchor_->GetAccessibleName());
            AddHeader();
            frame_->AddChild(content_);
            frame_->SetSpacing(headerVisible_ ? 6.0f : 0.0f);
            bounds_ = Calculate(anchor);
            popup_ = std::make_shared<detail::FlyoutWindow>();
            popup_->passive = passive_;
            popup_->SetBackdrop(Backdrop::None, 0x00000000);
            popup_->SetOwner(w);
            {
                std::weak_ptr<Flyout> weak = weak_from_this();
                popup_->dragMove = [weak](POINT pt) {
                    auto p = weak.lock();
                    if (!p || !p->dragging_ || !detail::QueryPointerButtonDown()) return false;
                    if (!p->pinned_) p->SetPinned(true);
                    if (p->IsOpen() && p->pinned_) p->Drag(pt);
                    return true;
                };
                popup_->dragEnd = [weak] {
                    auto p = weak.lock();
                    if (p && p->dragging_) p->dragging_ = false;
                };
            }
            const int dpi = (int)w->GetDpiScale();
            if (!popup_->Create(
                    max(1, MulDiv(bounds_.right - bounds_.left, 96, dpi)),
                    max(1, MulDiv(bounds_.bottom - bounds_.top, 96, dpi)),
                    L"", bounds_.left, bounds_.top)) {
                frame_->ClearChildren();
                frame_.reset();
                popup_.reset();
                root_ = nullptr;
                parent_.reset();
                return false;
            }
            popup_->SetRootLayout(frame_);
            popup_->SetTheme(w->GetTheme());
            if (windowDropTarget_) {
                std::weak_ptr<Flyout> weakDrop = weak_from_this();
                popup_->SetDropTargetEnabled(true);
                popup_->DragEnter.connect([weakDrop](DragEventArgs& e) {
                    if (auto p = weakDrop.lock(); p && p->content_) p->content_->OnDragEnter(e);
                });
                popup_->DragOver.connect([weakDrop](DragEventArgs& e) {
                    if (auto p = weakDrop.lock(); p && p->content_) p->content_->OnDragOver(e);
                });
                popup_->DragLeave.connect([weakDrop](DragEventArgs& e) {
                    if (auto p = weakDrop.lock(); p && p->content_) p->content_->OnDragLeave(e);
                });
                popup_->Drop.connect([weakDrop](DragEventArgs& e) {
                    if (auto p = weakDrop.lock(); p && p->content_)
                        e.effect = p->content_->OnDrop(e);
                });
            }
            popup_->AddKeyHandler([root = root_](int key) { return Escape(root, key); });
            fadeOut_.reset();
            shown_ = GetTickCount64() & 0xFFFFFFFFu;
            fadingIn_ = fadeMs_ > 0;
            ApplyOpacity(fadingIn_ ? opacity_ * 0.65f : opacity_);
            MoveTo(bounds_);
            // 定时器要在首显前接通：第二次创建窗口时 WM_WINDOWPOSCHANGED
            // 可能立刻启动 16ms 定时器，先等首帧再连接会把淡入停在 65%。
            tick_.disconnect();
            tick_ = popup_->HoverTick.connect([weak = weak_from_this()] {
                if (auto p = weak.lock()) p->Poll();
            });
            popup_->ShowNoActivate();
            popup_->RenderNowSync();
            std::weak_ptr<Flyout> weak = weak_from_this();
            popupClosed_ = popup_->Closed.connect([weak] {
                if (auto p = weak.lock()) p->RequestHide(true);
            });
            theme_ = UIZSignals::ThemeChanged.connect([weak](Window* target) {
                auto p = weak.lock();
                if (p && p->popup_ && (!target || target == p->root_))
                    p->popup_->SetTheme(p->root_->GetTheme());
            });
            mouseDown_ = UIZSignals::GlobalMouseDown.connect(
                [weak](Window* window, float x, float y) {
                    if (auto p = weak.lock()) p->OnPress(window, x, y);
                });
            closed_ = root_->Closed.connect([weak] {
                if (auto p = weak.lock()) p->Hide();
            });
            deactivated_ = root_->Deactivated.connect([weak] {
                auto p = weak.lock();
                if (p && p->root_ && IsIconic(p->root_->GetHwnd()) &&
                    !p->pinned_ && !p->UnderPinnedPanel())
                    p->RequestHide();
            });
            escapeId_ = root_->AddKeyHandler([root = root_](int key) { return Escape(root, key); });
            interacted_ = false;
            wasDown_ = true;
            outside_.reset();
            Active().push_back(shared_from_this());
            Opened.Fire();
            return true;
        }
        void Hide() {
            CancelPending();
            if (!IsOpen() || closing_) return;
            closing_ = true;
            auto self = shared_from_this();
            auto snapshot = Active();
            for (auto i = snapshot.rbegin(); i != snapshot.rend(); ++i)
                if ((*i)->ChildOf(this)) (*i)->Hide();
            tick_.disconnect();
            closed_.disconnect();
            deactivated_.disconnect();
            popupClosed_.disconnect();
            theme_.disconnect();
            mouseDown_.disconnect();
            if (root_) root_->RemoveKeyHandler(escapeId_);
            auto frame = std::move(frame_);
            auto popup = std::move(popup_);
            if (popup) {
                popup->Hide();
                auto lock = popup->LockRender();
                frame->ClearChildren();
                frame->AttachWindowRecursive(nullptr);
                popup->ForceClose();
                detail::QueueToUIThread([keepAlive = popup] {});
            }
            auto& active = Active();
            active.erase(std::remove(active.begin(), active.end(), self), active.end());
            pinned_ = dragging_ = false;
            root_ = nullptr;
            parent_.reset();
            previousParent_.reset();
            if (!passive_ && ValidAnchor()) {
                Window* w = anchor_->GetWindow();
                auto life = previousFocusLife_.lock();
                if (life && life->alive.load(std::memory_order_acquire) &&
                    previousFocus_ && previousFocus_->GetWindow() == w &&
                    previousFocus_->IsFocusable() && previousFocus_->IsEffectivelyEnabled())
                    w->FocusElement(previousFocus_);
                else if (anchor_->IsFocusable() && anchor_->IsEffectivelyEnabled())
                    w->FocusElement(anchor_);
            }
            closing_ = false;
            Closed.Fire();
        }
    };

    inline void UIElement::SetFlyout(std::shared_ptr<Flyout> value) {
        if (flyout_ == value) return;
        if (value && value->anchor_ && value->anchor_ != this) {
            auto life = value->lifetime_.lock();
            if (life && life->alive.load()) value->anchor_->SetFlyout(nullptr);
        }
        if (flyout_) {
            flyout_->Hide();
            flyout_->anchor_ = nullptr;
            flyout_->lifetime_.reset();
        }
        flyout_ = std::move(value);
        flyoutInput_ = {};
        if (flyout_) {
            flyout_->anchor_ = this;
            flyout_->lifetime_ = lifetime_;
            flyoutInput_ = [this](FlyoutTrigger trigger) {
                return flyout_ && flyout_->Request(trigger);
            };
        }
    }

    inline void UIElement::ClearRichToolTip() {
        richTipInput_ = {};
        if (auto tip = std::move(richTip_)) tip->Hide();
    }

    inline void UIElement::SetRichToolTip(const RichToolTip& options) {
        ClearRichToolTip();
        if (options.title.empty() && options.description.empty() &&
            options.shortcut.empty() && !options.image)
            return;
        auto body = std::make_shared<ColumnBox>();
        body->SetSpacing(6.0f);
        auto line = [&](const std::wstring& text, float size) {
            auto label = std::make_shared<Label>(text);
            label->SetFontSize(size);
            label->SetTextOverflow(Label::TextOverflow::Wrap);
            body->AddChild(label);
            return label;
        };
        if (!options.title.empty() || options.image) {
            auto title = line(options.title, 15.0f);
            title->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            if (options.image) {
                const float size = clamp(options.imageSize, 1.0f, max(1.0f, options.maxWidth - 42.0f));
                title->SetImage(options.image);
                title->SetIconSize(size, size);
                title->SetIconSpacing(8.0f);
            }
        }
        if (!options.description.empty()) line(options.description, 13.0f);
        if (!options.shortcut.empty())
            line(options.shortcut, 12.0f)->SetAlignment(Label::HAlign::Right, Label::VAlign::Center);
        auto tip = std::make_shared<Flyout>();
        tip->passive_ = true;
        tip->anchor_ = this;
        tip->lifetime_ = lifetime_;
        tip->duration_ = max(0, options.duration);
        tip->SetContent(body);
        tip->SetTrigger(FlyoutTrigger::Hover);
        tip->SetAlignment(FlyoutAlignment::Center);
        tip->SetPlacement(options.placement);
        tip->SetOpenDelay(options.openDelay);
        tip->SetCloseDelay(options.closeDelay);
        tip->SetMaxSize(max(60.0f, options.maxWidth), 800.0f);
        tip->SetAnimationDuration(options.fadeDuration);
        richTip_ = std::move(tip);
        richTipInput_ = [this](FlyoutTrigger event) {
            return event == FlyoutTrigger::Hover &&
                (!flyout_ || !flyout_->IsOpen()) && richTip_->Request(event);
        };
    }


} // namespace ZufyUI
