#pragma once
#include "ZufyUI/core/Window.h"

namespace ZufyUI {

    // ============================================================================
    // MenuWindowBase —— 弹出层基类（继承 Window，走 DComp 共享设备）
    //   只负责弹出层的“系统/底层交互”：无系统边框/阴影/圆角、不抢焦点、不占任务栏、置顶；
    //   按屏幕坐标弹出、渐显、点外/Esc 关闭、整棵弹出层树关闭。不含任何“菜单项”概念，
    //   因此用户可继承它做自定义浮层（flyout / 自定义面板）。
    // ============================================================================
    class MenuWindowBase : public Window {
    public:
        // Escape hatches for menu-specific presentation policy.
        inline static bool UseNonBlockingPresent = true;
        inline static bool UseFramePacing = true;
        MenuWindowBase() = default;
        ~MenuWindowBase() {
            if (!parent_ && detail::g_activeMenu == this) detail::g_activeMenu = nullptr;   // 析构清全局登记，防悬垂
        }

        // 以弹出层创建：width/height 为 DIP 的“内容尺寸”（窗口另加阴影边距）
        bool CreatePopup(int widthDip, int heightDip, int screenX, int screenY) {
            contentWidthDip_ = widthDip; contentHeightDip_ = heightDip;
            AdjustToWorkArea(screenX, screenY);
            screenX_ = screenX; screenY_ = screenY;
            SetBackdrop(Backdrop::None, 0x00000000);
            SetContentOpacity(1.0f);
            bool ok = Window::Create(widthDip + shadowDip_ * 2, heightDip + shadowDip_ * 2, L"");
            if (ok) {
                // Menus are short-lived but input-critical. Do not block the UI
                // thread in Present; pace hover animation by the monitor clock.
                if (UseNonBlockingPresent) SetNonBlockingPresent(true);
                if (UseFramePacing) SetDisplayFramePacing(true);
            }
            return ok;
        }

        // 在屏幕 (screenX,screenY)（内容左上角）处弹出
        void ShowAtPoint(int screenX, int screenY) {
            AdjustToWorkArea(screenX, screenY);            // 按工作区避让
            screenX_ = screenX; screenY_ = screenY;
            HWND h = GetHwnd();
            if (h) SetWindowPos(h, HWND_TOPMOST, screenX - shadowDip_, screenY - shadowDip_, 0, 0,
                                SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            ShowNoActivate();
            if (!parent_) detail::g_activeMenu = this;   // 根弹出层登记，供窗口转发键盘
            // 淡入：由菜单窗口的 WM_TIMER(animTimerId_) 每 10ms 推进透明度。
            // 注意：菜单窗口自身的 WM_PAINT 在"主窗口有持续动画"时可能被压后，所以这里先同步画一帧把内容渲染好；
            // 之后淡入只改 DComp 透明度，不需要重绘。（WM_TIMER 已不再被 present 循环饿死。）
            SetContentOpacity(0.0f);
            if (h) RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
            StartFade();
            openedTick_ = GetTickCount();
            prevLButtonDown_ = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;   // 记录开菜单瞬间左键的真实状态（右键弹菜单时通常为松开）
            if (standalone_ && h) SetTimer(h, kPollTimerId, 30, nullptr);
        }
        void Hide() {
            StopFade();
            HWND h = GetHwnd();
            if (h) { KillTimer(h, kPollTimerId); ShowWindow(h, SW_HIDE); }
            if (childPopup_) childPopup_->Hide();
        }
        void CloseAll() {
            if (!parent_ && detail::g_activeMenu == this) detail::g_activeMenu = nullptr;
            OnPopupClosed();
            StopFade();
            HWND h = GetHwnd();
            if (h) { KillTimer(h, kPollTimerId); DestroyWindow(h); }   // 只销毁 HWND
            if (childPopup_) childPopup_->CloseAll();                  // 递归关闭子窗口 HWND（不在此析构对象）
            // 对象本身由持有者(shared_ptr / unique_ptr)在本消息处理之外析构，
            // 避免“在窗口自身消息处理中把 this 析构掉”导致卡死/崩溃。
        }
        void SetStandalone(bool on) { standalone_ = on; }
        MenuWindowBase* ParentPopup() const { return parent_; }
        MenuWindowBase* ChildPopup() const { return childPopup_.get(); }
        bool WasCreated() const { return created_; }   // CreatePopup 是否成功（供 Menu::ShowAt 判断，不静默失败）

        // 键盘转发（Base 默认不处理；MenuWindow 覆盖）
        virtual bool OnMenuKeyDown(int vk) { (void)vk; return false; }
        virtual void OnPopupClosed() {}   // 弹出层关闭（派生类覆盖，用于回调持有者）

        // 屏幕点是否在“本弹出层 + 其子弹出层”的窗口矩形内（供主窗口判断“只有点菜单外才关菜单”）
        bool IsPointInPopupTree(POINT ptScreen) {
            HWND h = GetHwnd();
            if (h) {
                RECT rc; GetWindowRect(h, &rc);
                int s = MulDiv(shadowDip_, (int)GetDpiScale(), 96);   // 用"内容"矩形（去掉阴影外扩），避免把阴影带当成菜单内
                RECT content = { rc.left + s, rc.top + s, rc.right - s, rc.bottom - s };
                if (PtInRect(&content, ptScreen)) return true;
            }
            if (childPopup_ && childPopup_->IsPointInPopupTree(ptScreen)) return true;
            return false;
        }

    protected:
        // ---- Window 底层配置：弹出层 ----
        DWORD GetCreateStyle()   const override { return WS_POPUP; }
        DWORD GetCreateExStyle() const override {
            return WS_EX_NOREDIRECTIONBITMAP | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST;
        }
        void GetCreatePos(int& x, int& y) const override { x = screenX_ - shadowDip_; y = screenY_ - shadowDip_; }
        bool WantDwmChrome() const override { return false; }
        bool WantBackdrop()  const override { return false; }

        bool OnWindowTimer(int id) override {
            if (id == (int)animTimerId_) {
                if (!animating_) { HWND h = GetHwnd(); if (h) KillTimer(h, animTimerId_); return true; }
                fade_ += 0.18f;
                if (fade_ >= 1.0f) { fade_ = 1.0f; animating_ = false; HWND h = GetHwnd(); if (h) KillTimer(h, animTimerId_); }
                SetContentOpacity(fade_);
                return true;
            }
            if (id == (int)kPollTimerId) {
                if (!standalone_) return true;
                if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) { CloseAll(); return true; }
                bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
                if (GetTickCount() - openedTick_ < 250) { prevLButtonDown_ = down; return true; }
                if (down && !prevLButtonDown_) {
                    POINT pt; GetCursorPos(&pt);
                    if (!IsPointInPopupTree(pt)) { CloseAll(); return true; }
                }
                prevLButtonDown_ = down;
                return true;
            }
            return OnPopupTimer(id);
        }
        virtual bool OnPopupTimer(int id) { (void)id; return false; }

        void StartFade() { animating_ = true; fade_ = 0.0f; HWND h = GetHwnd(); if (h) SetTimer(h, animTimerId_, 10, nullptr); }
        void StopFade() { animating_ = false; HWND h = GetHwnd(); if (h) KillTimer(h, animTimerId_); }
        void SetChildPopup(std::unique_ptr<MenuWindowBase> c) {
            if (childPopup_) { childPopup_->CloseAll(); childPopup_.reset(); }
            childPopup_ = std::move(c);
            if (childPopup_) childPopup_->parent_ = this;
        }
        // 按“内容”尺寸把 (x,y) 夹到当前显示器工作区内（避免弹出到屏幕外）
        void AdjustToWorkArea(int& x, int& y) const {
            int dpi = (int)GetDpiScale();
            int cw = MulDiv(contentWidthDip_, dpi, 96);
            int ch = MulDiv(contentHeightDip_, dpi, 96);
            POINT pt = { x, y };
            HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi = { sizeof(MONITORINFO) };
            RECT wa;
            if (GetMonitorInfoW(mon, &mi)) wa = mi.rcWork;
            else SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
            if (x + cw > wa.right) x = wa.right - cw;
            if (y + ch > wa.bottom) y = wa.bottom - ch;
            if (x < wa.left) x = wa.left;
            if (y < wa.top) y = wa.top;
        }
        int  ShadowDip() const { return shadowDip_; }
        int  ContentWidthDip()  const { return contentWidthDip_; }
        int  ContentHeightDip() const { return contentHeightDip_; }
        int  PopupDpi() const { return (int)GetDpiScale(); }
        static constexpr UINT_PTR kAnimTimerId = 4;
        static constexpr UINT_PTR kPollTimerId = 6;

        int contentWidthDip_ = 0, contentHeightDip_ = 0;
        bool created_ = false;   // CreatePopup 是否成功
        int screenX_ = 0, screenY_ = 0;
        int shadowDip_ = 10;
        bool standalone_ = false;
        bool animating_ = false;
        float fade_ = 1.0f;
        DWORD openedTick_ = 0;
        bool prevLButtonDown_ = true;

        std::unique_ptr<MenuWindowBase> childPopup_;
        MenuWindowBase* parent_ = nullptr;

    private:
        static constexpr UINT_PTR animTimerId_ = 4;
    };

    // ============================================================================
    // MenuWindow —— 菜单弹出层（继承 MenuWindowBase）：绘制菜单项 + 提供菜单相关接口
    // ============================================================================
    class MenuWindow : public MenuWindowBase {
    public:
        void OnPopupClosed() override { if (menu_ && menu_->onClosed) menu_->onClosed(); }   // 关闭时通知持有者（如 MenuBar）
        MenuWindow(std::shared_ptr<Menu> menu, HWND ownerHwnd, int x, int y) : menu_(menu) {
            ownerHwnd_ = ownerHwnd;
            EnsureTextFormats();          // 先建文本格式，量宽才准确（否则窗口过窄、文字被裁）
            CalculateWindowSizeDip();
            bool ok = CreatePopup(windowWidthDip_, windowHeightDip_, x, y);
            created_ = ok && (GetHwnd() != nullptr);   // 记录创建结果，供 Menu::ShowAt 判断，不静默失败
#ifdef ZufyUI_DEBUG
            {
                wchar_t b[160];
                swprintf(b, 160, L"[ZufyUI] MenuWindow ctor: CreatePopup=%d hwnd=%p lastErr=%lu\n",
                         ok ? 1 : 0, (void*)GetHwnd(), (unsigned long)GetLastError());
                ZufyUI_DEBUG_LOG_W(b);
            }
#endif
        }

        // 注意：函数内 static 的析构顺序取决于首次进入点；若在 AppCore 析构之后才清空最后一个 standalone 菜单会有顺序风险。
        static std::shared_ptr<MenuWindow>& StandaloneHolder() {
            static auto* s = new std::shared_ptr<MenuWindow>();
            return *s;
        }

        bool OnMenuKeyDown(int vk) override {
            if (!GetHwnd() || !menu_) return false;
            if (vk == VK_ESCAPE) { MenuWindow* r = this; while (r->parentMenu_) r = r->parentMenu_; r->CloseAll(); return true; }
            auto firstChildOf = [&](int top) {
                if (top < 0 || top >= (int)menu_->items.size()) return -1;
                auto& it = menu_->items[(size_t)top];
                if (it->type != MenuItem::Type::Row) return -1;
                for (int c = 0; c < (int)it->children.size(); ++c)
                    if (it->children[(size_t)c] && it->children[(size_t)c]->type != MenuItem::Type::Separator &&
                        it->children[(size_t)c]->enabled) return c;
                return -1;
            };
            auto activateDefault = [&]() {
                for (int i = 0; i < (int)menu_->items.size(); ++i) {
                    auto& it = menu_->items[(size_t)i];
                    if (!it || it->type == MenuItem::Type::Separator) continue;
                    if (it->type == MenuItem::Type::Row) {
                        for (int c = 0; c < (int)it->children.size(); ++c)
                            if (it->children[(size_t)c] && it->children[(size_t)c]->isDefault && it->children[(size_t)c]->enabled) {
                                ActivateItem(i, c); return true;
                            }
                    }
                    else if (it->isDefault && it->enabled) { ActivateItem(i); return true; }
                }
                return false;
            };
            if (vk == VK_RETURN) {
                if (hoveredIndex_ >= 0) ActivateItem(hoveredIndex_, hoveredChild_);
                else activateDefault();
                return true;
            }
            if (vk == VK_UP || vk == VK_DOWN || vk == VK_HOME || vk == VK_END) {
                const int n = (int)menu_->items.size();
                if (n == 0) return true;
                auto focus = [&](int i) {
                    auto& it = menu_->items[(size_t)i];
                    if (!it || it->type == MenuItem::Type::Separator) return false;
                    if (it->type == MenuItem::Type::Row) {
                        int c = firstChildOf(i);
                        if (c < 0) return false;
                        hoveredIndex_ = i;
                        hoveredChild_ = (hoveredChild_ >= 0 && hoveredChild_ < (int)it->children.size()
                            && it->children[(size_t)hoveredChild_] &&
                            it->children[(size_t)hoveredChild_]->type != MenuItem::Type::Separator &&
                            it->children[(size_t)hoveredChild_]->enabled)
                            ? hoveredChild_ : c;
                    }
                    else if (it->enabled) { hoveredIndex_ = i; hoveredChild_ = -1; }
                    else return false;
                    return true;
                };
                if (vk == VK_HOME || vk == VK_END) {
                    const int step = (vk == VK_HOME) ? 1 : -1;
                    for (int i = (vk == VK_HOME) ? 0 : n - 1; i >= 0 && i < n; i += step) {
                        if (focus(i)) break;
                    }
                }
                else {
                    int i = hoveredIndex_;
                    const int step = (vk == VK_UP) ? -1 : 1;
                    for (int k = 0; k < n; ++k) {
                        i += step;
                        if (i < 0) i = n - 1; else if (i >= n) i = 0;
                        if (focus(i)) break;
                    }
                }
                InvalidateRect(GetHwnd(), nullptr, FALSE);
                return true;
            }
            if (vk == VK_LEFT || vk == VK_RIGHT) {
                const bool right = (vk == VK_RIGHT);
                if (hoveredIndex_ >= 0 && hoveredIndex_ < (int)menu_->items.size()) {
                    auto& top = menu_->items[(size_t)hoveredIndex_];
                    if (top->type == MenuItem::Type::Row && hoveredChild_ >= 0) {
                        const int step = right ? 1 : -1;
                        int next = hoveredChild_;
                        for (int k = 0; k < (int)top->children.size(); ++k) {
                            next += step;
                            if (next < 0 || next >= (int)top->children.size()) break;
                            auto& child = top->children[(size_t)next];
                            if (!child || child->type == MenuItem::Type::Separator || !child->enabled) continue;
                            hoveredChild_ = next;
                            InvalidateRect(GetHwnd(), nullptr, FALSE);
                            return true;
                        }
                        if (right) { OpenSubmenu(hoveredIndex_, hoveredChild_); return true; }
                    }
                    else if (right && top->type == MenuItem::Type::Submenu) {
                        OpenSubmenu(hoveredIndex_);
                        return true;
                    }
                }
                if (!right) { if (MenuWindow* p = ParentMenu()) { p->CloseChildMenu(); return true; } }
                return false;
            }
            int child = -1;
            int idx = MatchShortcut(vk, &child);
            if (idx >= 0) { ActivateItem(idx, child); return true; }
            return false;
        }

    protected:
        void RenderContent(ID2D1DeviceContext* rt) override { DrawMenuBody(rt); }

        bool OnWindowMessage(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* result) override {
            (void)result;
            switch (msg) {
            case WM_MOUSEMOVE:   OnMenuMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)); return true;
            case WM_MOUSELEAVE:  OnMenuMouseLeave(); return true;
            case WM_LBUTTONDOWN: OnMenuMouseDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)); return true;
            case WM_LBUTTONUP:   OnMenuMouseUp(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)); return true;
            case WM_CAPTURECHANGED: pressedIndex_ = pressedChild_ = -1; return true;
            default: break;
            }
            return false;
        }
        bool OnPopupTimer(int id) override {
            if (id == (int)kSubmenuTimerId) {
                KillTimer(GetHwnd(), kSubmenuTimerId);
                if (submenuPendingIndex_ >= 0) {
                    OpenSubmenu(submenuPendingIndex_, submenuPendingChild_);
                    submenuPendingIndex_ = submenuPendingChild_ = -1;
                }
                return true;
            }
            if (id == (int)kSubmenuHideTimerId) {   // 鼠标离开子菜单项后：不在弹出层树内则收起子菜单
                if (GetHwnd()) KillTimer(GetHwnd(), kSubmenuHideTimerId);
                POINT pt; GetCursorPos(&pt);
                if (!IsPointInPopupTree(pt)) CloseChildMenu();
                else if (GetHwnd()) SetTimer(GetHwnd(), kSubmenuHideTimerId, kSubmenuHideDelayMs, nullptr);
                return true;
            }
            return false;
        }

    private:
        static constexpr UINT_PTR kSubmenuTimerId = 1;
        static constexpr UINT_PTR kSubmenuHideTimerId = 3;
        static constexpr int kSubmenuDelayMs = 300;
        static constexpr int kSubmenuHideDelayMs = 300;

        MenuWindow* ParentMenu() const { return static_cast<MenuWindow*>(ParentPopup()); }
        void CloseChildMenu() {
            if (MenuWindowBase* c = ChildPopup()) c->CloseAll();
            SetChildPopup(nullptr);
        }
        int  Dpi() const { return PopupDpi(); }
        int  ShadowPx() const { return MulDiv(ShadowDip(), Dpi(), 96); }
        HWND H() const { return GetHwnd(); }

        struct CellLayout { int top = -1; int child = -1; D2D1_RECT_F rect{}; };
        struct RowLayout { int top = -1; float y = 0.0f, h = 0.0f; std::vector<D2D1_RECT_F> cells; };
        std::vector<RowLayout> rows_;

        float TextWidthFor(const std::wstring& text, IDWriteTextFormat* fmt) const {
            if (text.empty()) return 0.0f;
            const float fontSize = (menu_ && menu_->font.size > 0.0f) ? menu_->font.size : 14.0f;
            auto fallback = [&]() {
                float units = 0.0f;
                for (wchar_t ch : text) {
                    // Measurement failure must bias toward extra room rather than
                    // under-estimating: an unconstrained menu must never collapse
                    // every label to an ellipsis.
                    units += (ch == L' ') ? 0.5f : 1.0f;
                }
                return max(fontSize, units * fontSize + 4.0f);
            };
            if (!fmt || !sharedDWriteFactory_) return fallback();
            ComPtr<IDWriteTextLayout> layout;
            if (FAILED(sharedDWriteFactory_->CreateTextLayout(text.c_str(), (UINT32)text.length(),
                    fmt, 10000.0f, 10000.0f, &layout)) || !layout) return fallback();
            DWRITE_TEXT_METRICS m{};
            layout->GetMetrics(&m);
            return m.width > 0.0f ? m.width : fallback();
        }

        float ShortcutWidth(const MenuItem& item) const {
            if (item.shortcut.empty()) return 0.0f;
            return TextWidthFor(item.shortcut, shortcutFormat_ ? shortcutFormat_ : textFormat_);
        }
        float ShortcutReserve(const MenuItem& item) const {
            return item.shortcut.empty() ? 0.0f : ShortcutWidth(item) + 12.0f;
        }

        float RowHeightFor(const MenuItem& row) const {
            const auto& o = row.rowOptions;
            float h = (o.layout == MenuRowLayout::IconTop ? o.iconTopHeight : o.inlineHeight);
            return max(24.0f, h);
        }

        static float RowDividerWidth() { return 10.0f; }
        float CellContentWidth(const MenuItem& child) const {
            if (child.type == MenuItem::Type::Separator) return RowDividerWidth();
            float tw = TextWidthFor(child.text, textFormat_);
            return tw + (child.icon ? 26.0f : 0.0f)
                + (child.type == MenuItem::Type::Submenu ? arrowWidthDip_ : 0.0f);
        }

        float RowDesiredWidth(const MenuItem& row) const {
            if (row.children.empty()) return 0.0f;
            const auto& o = row.rowOptions;
            float total = 0.0f;
            float maxNormal = 0.0f;
            int normalCount = 0;
            for (const auto& c : row.children) {
                if (!c) continue;
                if (c->type == MenuItem::Type::Separator) total += RowDividerWidth();
                else {
                    const float cell = clamp(CellContentWidth(*c), o.minItemWidth, o.maxItemWidth);
                    total += cell;
                    maxNormal = max(maxNormal, cell);
                    ++normalCount;
                }
            }
            if (o.width == MenuRowWidth::Equal && normalCount > 0)
                total = max(total, maxNormal * (float)normalCount);
            total += max(0.0f, o.gap) * max(0.0f, (float)row.children.size() - 1.0f);
            return total;
        }

        void BuildLayout() {
            rows_.clear();
            float y = (float)paddingDip_;
            const float itemLeft = (float)paddingDip_ + 2.0f;
            const float itemWidth = max(1.0f, (float)windowWidthDip_ - itemLeft - (float)paddingDip_ - 2.0f);
            const float rowInner = max(1.0f, (float)windowWidthDip_ - itemLeft - (float)paddingDip_ - 2.0f);
            for (int i = 0; i < (int)menu_->items.size(); ++i) {
                auto& item = menu_->items[i];
                if (!item) continue;
                if (item->type == MenuItem::Type::Separator) { y += separatorHeightDip_; continue; }
                RowLayout row;
                row.top = i;
                row.y = y;
                if (item->type == MenuItem::Type::Row && !item->children.empty()) {
                    row.h = RowHeightFor(*item);
                    const int n = (int)item->children.size();
                    const float gap = max(0.0f, item->rowOptions.gap);
                    const float dividerWidth = RowDividerWidth();
                    std::vector<float> widths((size_t)n, 0.0f);
                    int sepCount = 0, normalCount = 0;
                    float normalSum = 0.0f;
                    for (int c = 0; c < n; ++c) {
                        auto& child = item->children[(size_t)c];
                        if (!child) continue;
                        if (child->type == MenuItem::Type::Separator) {
                            widths[(size_t)c] = dividerWidth;
                            ++sepCount;
                        }
                        else {
                            widths[(size_t)c] = clamp(CellContentWidth(*child),
                                                      item->rowOptions.minItemWidth, item->rowOptions.maxItemWidth);
                            normalSum += widths[(size_t)c];
                            ++normalCount;
                        }
                    }
                    const float gaps = gap * (float)max(0, n - 1);
                    const float sepTotal = dividerWidth * (float)sepCount;
                    const float normalRoom = max(0.0f, rowInner - gaps - sepTotal);
                    if (item->rowOptions.width == MenuRowWidth::Equal && normalCount > 0) {
                        float each = normalRoom / (float)normalCount;
                        for (int c = 0; c < n; ++c)
                            if (item->children[(size_t)c] && item->children[(size_t)c]->type != MenuItem::Type::Separator)
                                widths[(size_t)c] = each;
                        normalSum = each * (float)normalCount;
                    }
                    else if (normalCount > 0 && normalSum < normalRoom) {
                        float extra = (normalRoom - normalSum) / (float)normalCount;
                        for (int c = 0; c < n; ++c)
                            if (item->children[(size_t)c] && item->children[(size_t)c]->type != MenuItem::Type::Separator)
                                widths[(size_t)c] += extra;
                        normalSum = normalRoom;
                    }
                    else if (normalCount > 0 && normalSum > normalRoom && normalSum > 0.0f) {
                        float scale = normalRoom / normalSum;
                        for (int c = 0; c < n; ++c)
                            if (item->children[(size_t)c] && item->children[(size_t)c]->type != MenuItem::Type::Separator)
                                widths[(size_t)c] *= scale;
                    }
                    float x = itemLeft;
                    row.cells.resize((size_t)n);
                    for (int c = 0; c < n; ++c) {
                        float w = widths[(size_t)c];
                        row.cells[(size_t)c] = D2D1::RectF(x, y, x + w, y + row.h);
                        x += w + gap;
                    }
                }
                else {
                    row.h = (float)itemHeightDip_;
                    row.cells.push_back(D2D1::RectF(itemLeft, y, itemLeft + itemWidth, y + row.h));
                }
                rows_.push_back(std::move(row));
                y += rows_.back().h;
            }
            windowHeightDip_ = max(34, (int)ceil(y + paddingDip_));
        }

        void CalculateWindowSizeDip() {
            EnsureTextFormats();
            float maxTextWidth = 0.0f, maxShortcutReserve = 0.0f, maxRowWidth = 0.0f;
            bool hasCheck = false;
            for (auto& item : menu_->items) {
                if (!item || item->type == MenuItem::Type::Separator) continue;
                if (item->type == MenuItem::Type::Row) {
                    maxRowWidth = max(maxRowWidth, RowDesiredWidth(*item));
                    continue;
                }
                if (item->checkable) hasCheck = true;
                IDWriteTextFormat* measureFormat =
                    (item->isDefault && boldFormat_) ? boldFormat_ : textFormat_;
                float w = TextWidthFor(item->text, measureFormat);
                if (item->icon) w += 26.0f;
                if (item->type == MenuItem::Type::Submenu) w += arrowWidthDip_;
                maxTextWidth = max(maxTextWidth, w);
                if (!item->shortcut.empty())
                    maxShortcutReserve = max(maxShortcutReserve, ShortcutReserve(*item));
            }
            checkWidthDip_ = hasCheck ? 33 : 0;
            // Leave a real 10 DIP safety margin beyond the measured text. The old
            // 2 DIP margin made DirectWrite trimming trigger on some DPI/font
            // combinations even though the menu had no caller width constraint.
            float normalWidth = (float)paddingDip_ * 2 + checkWidthDip_ + maxTextWidth
                + maxShortcutReserve + 32;
            windowWidthDip_ = max(60, (int)ceil(max(normalWidth, maxRowWidth + paddingDip_ * 2 + 4)));
            BuildLayout();
        }

        void EnsureBrushes(ID2D1RenderTarget* rt) {
            const Theme& th = ThemeManager::AppTheme();   // 菜单主题跟随应用主题
            if (!bgBrush_) rt->CreateSolidColorBrush(th.Get(ThemeRole::Surface).ToD2D(), &bgBrush_);
            if (!hoverBrush_) rt->CreateSolidColorBrush(th.Get(ThemeRole::ControlHover).ToD2D(), &hoverBrush_);
            if (!textBrush_) rt->CreateSolidColorBrush(th.Get(ThemeRole::Text).ToD2D(), &textBrush_);
            if (!separatorBrush_) rt->CreateSolidColorBrush(th.Get(ThemeRole::Divider).ToD2D(), &separatorBrush_);
            if (!shadowBrush_) rt->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0.03f), &shadowBrush_);
            if (!roundStroke_) {
                ID2D1Factory* f = nullptr; rt->GetFactory(&f);   // GetFactory 会 AddRef
                if (f) {
                    D2D1_STROKE_STYLE_PROPERTIES sp = D2D1::StrokeStyleProperties(
                        D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                        D2D1_LINE_JOIN_ROUND, 1.0f, D2D1_DASH_STYLE_SOLID, 0.0f);
                    f->CreateStrokeStyle(sp, nullptr, 0, &roundStroke_);
                    f->Release();   // 与 GetFactory 的 AddRef 配对（原来漏了 → 每次菜单漏一个 factory 引用）
                }
            }
        }

        void DrawMenuBody(ID2D1RenderTarget* rt) {
            if (!rt) return;
            EnsureTextFormats();
            EnsureBrushes(rt);
            // 柔阴影（内容外扩）
            if (shadowBrush_) {
                float sd = (float)ShadowDip();
                D2D1_RECT_F body = D2D1::RectF(sd, sd, sd + (float)windowWidthDip_, sd + (float)windowHeightDip_);
                int steps = 6; float maxE = sd - 3.0f; if (maxE < 1.0f) maxE = 1.0f;
                for (int i = steps; i >= 1; --i) {
                    float e = (float)i * (maxE / (float)steps);
                    shadowBrush_->SetColor(D2D1::ColorF(0, 0, 0, 0.03f));
                    rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(body.left - e, body.top - e, body.right + e, body.bottom + e),
                        cornerRadiusDip_ + e, cornerRadiusDip_ + e), shadowBrush_);
                }
            }
            D2D1::Matrix3x2F old; rt->GetTransform(&old);
            rt->SetTransform(D2D1::Matrix3x2F::Translation((FLOAT)ShadowDip(), (FLOAT)ShadowDip()) * old);
            DrawMenu(rt);
            rt->SetTransform(old);
        }

        void DrawCellIcon(ID2D1RenderTarget* rt, MenuItem& item, const D2D1_RECT_F& slot) {
            if (!item.icon) return;
            float w = max(1.0f, slot.right - slot.left);
            float h = max(1.0f, slot.bottom - slot.top);
            item.icon->DrawAsIcon(rt, Rect(slot.left, slot.top, w, h));
        }

        void DrawMenuText(ID2D1RenderTarget* rt, const std::wstring& text, IDWriteTextFormat* fmt,
                          const D2D1_RECT_F& rect, Color color, bool center, bool trim) {
            if (!rt || text.empty() || !fmt || rect.right <= rect.left || rect.bottom <= rect.top) return;
            if (!textBrush_) rt->CreateSolidColorBrush(color.ToD2D(), &textBrush_);
            else textBrush_->SetColor(color.ToD2D());
            if (!textBrush_) return;
            if (!sharedDWriteFactory_) { rt->DrawText(text.c_str(), (UINT32)text.length(), fmt, rect, textBrush_); return; }
            ComPtr<IDWriteTextLayout> layout;
            if (FAILED(sharedDWriteFactory_->CreateTextLayout(text.c_str(), (UINT32)text.length(), fmt,
                    max(1.0f, rect.right - rect.left), max(1.0f, rect.bottom - rect.top), &layout)) || !layout) {
                rt->DrawText(text.c_str(), (UINT32)text.length(), fmt, rect, textBrush_);
                return;
            }
            layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            layout->SetTextAlignment(center ? DWRITE_TEXT_ALIGNMENT_CENTER : DWRITE_TEXT_ALIGNMENT_LEADING);
            layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            if (trim) {
                ComPtr<IDWriteInlineObject> ellipsis;
                if (SUCCEEDED(sharedDWriteFactory_->CreateEllipsisTrimmingSign(fmt, &ellipsis))) {
                    DWRITE_TRIMMING tm = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                    layout->SetTrimming(&tm, ellipsis.Get());
                }
            }
            rt->DrawTextLayout(D2D1::Point2F(Snap(rect.left), Snap(rect.top)), layout.Get(), textBrush_);
        }

        void DrawCell(ID2D1RenderTarget* rt, MenuItem& item, int top, int child,
                      const D2D1_RECT_F& cell, bool rowCell, bool iconTop, bool showShortcut = true) {
            if (!item.enabled) {
                // keep layout; colors below use disabled role
            }
            rt->PushAxisAlignedClip(cell, D2D1_ANTIALIAS_MODE_ALIASED);
            const Theme& th = GetTheme();
            StyleSnapshot cellDefaults;
            cellDefaults.values[StyleTokens::RowHoverFill] =
                StyleFill::Solid(th.Get(ThemeRole::ControlHover));
            cellDefaults.values[StyleTokens::BackgroundFillPressed] =
                StyleFill::Solid(th.Get(ThemeRole::ControlPressed));
            cellDefaults.values[StyleTokens::RowSelectedFill] =
                StyleFill::Solid(th.Get(ThemeRole::Selection));
            cellDefaults.values[StyleTokens::TextColor] = th.Get(ThemeRole::Text);
            cellDefaults.values[StyleTokens::TextColorSelected] =
                th.Get(ThemeRole::Text);
            cellDefaults.values[StyleTokens::TextColorSecondary] =
                th.Get(ThemeRole::TextSecondary);
            cellDefaults.values[StyleTokens::TextColorDisabled] = th.Get(ThemeRole::TextDisabled);
            cellDefaults.values[StyleTokens::IndicatorFill] =
                th.Get(ThemeRole::Accent);
            cellDefaults.values[StyleTokens::CheckFill] =
                th.Get(ThemeRole::Accent);
            cellDefaults.values[StyleTokens::CheckMarkColor] =
                th.Get(ThemeRole::TextOnAccent);
            cellDefaults.values[StyleTokens::GridLineColor] =
                th.Get(ThemeRole::Divider);
            cellDefaults.values[StyleTokens::CornerRadius] =
                StyleCorners(cornerRadiusDip_ * 0.6f);
            if (item.checked) cellDefaults.values[StyleTokens::RowSelectedFill] =
                StyleFill::Solid(th.Get(ThemeRole::Selection));
            if (item.bgColor && item.bgColor->a > 0.0f) {
                if (!itemBgBrush_) rt->CreateSolidColorBrush(item.bgColor->ToD2D(), &itemBgBrush_);
                else itemBgBrush_->SetColor(item.bgColor->ToD2D());
                if (itemBgBrush_) rt->FillRoundedRectangle(
                    D2D1::RoundedRect(cell, cornerRadiusDip_ * 0.6f, cornerRadiusDip_ * 0.6f), itemBgBrush_);
            }
            const bool hover = item.enabled && (top == hoveredIndex_ && child == hoveredChild_);
            const bool pressed = item.enabled && (top == pressedIndex_ && child == pressedChild_);
            StyleState itemState = StyleState::Normal;
            if (item.checked) itemState |= StyleState::Selected | StyleState::Checked;
            if (hover) itemState |= StyleState::Hover;
            if (pressed) itemState |= StyleState::Pressed;
            if (!item.enabled) itemState |= StyleState::Disabled;
            StyleSnapshot cellStyle = ResolveStyle(
                nullptr, L"item", itemState, cellDefaults, top, child, L"Menu");
            if (hover || pressed || item.checked) {
                StyleFill fill = StyleFill::None();
                if (pressed) {
                    fill = cellStyle.GetFill(StyleTokens::BackgroundFillPressed,
                        StyleFill::Solid(th.Get(ThemeRole::ControlPressed)));
                }
                else if (hover) {
                    fill = cellStyle.GetFill(StyleTokens::RowHoverFill,
                        StyleFill::Solid(th.Get(ThemeRole::ControlHover)));
                }
                else if (item.checked) {
                    fill = cellStyle.GetFill(StyleTokens::RowSelectedFill,
                        StyleFill::Solid(th.Get(ThemeRole::Selection)));
                }
                if (fill.kind != StyleFill::Kind::None) {
                    PaintStyleFill(rt,
                        Rect(cell.left, cell.top, cell.right - cell.left, cell.bottom - cell.top),
                        cellStyle.GetCorners(StyleTokens::CornerRadius,
                            StyleCorners(cornerRadiusDip_ * 0.6f)),
                        fill);
                }
            }

            float textRight = cell.right - 4.0f;
            float iconSize = rowCell ? rowIconSize_ : 18.0f;
            const bool check = !rowCell && item.checkable;
            if (item.icon) {
                Color tint = cellStyle.GetColor(
                    StyleTokens::TextColor, th.Get(ThemeRole::Text));
                if (item.textColor) tint = *item.textColor;
                else if (!item.enabled) tint = cellStyle.GetColor(
                    StyleTokens::TextColorDisabled, th.Get(ThemeRole::TextDisabled));
                else if (item.danger) tint = th.Get(ThemeRole::Danger);
                item.icon->SetIconTint(tint);
                item.icon->SetIconOpacity(item.enabled ? 1.0f : 0.45f);
            }
            if (check) {
                float cb = 15.0f, bx = (float)paddingDip_ + 10.0f;
                float by = (cell.top + cell.bottom - cb) * 0.5f;
                const Color accent = cellStyle.GetColor(
                    StyleTokens::IndicatorFill, th.Get(ThemeRole::Accent));
                if (item.radio) {
                    textBrush_->SetColor(accent.ToD2D());
                    rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(bx + cb * 0.5f, by + cb * 0.5f), cb * 0.46f, cb * 0.46f), textBrush_, 1.6f);
                    if (item.checked) rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(bx + cb * 0.5f, by + cb * 0.5f), cb * 0.22f, cb * 0.22f), textBrush_);
                }
                else if (item.checked) {
                    const Color checkFill = cellStyle.GetColor(
                        StyleTokens::CheckFill, accent);
                    textBrush_->SetColor(checkFill.ToD2D());
                    rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(bx, by, bx + cb, by + cb), cb * 0.28f, cb * 0.28f), textBrush_);
                    textBrush_->SetColor(cellStyle.GetColor(
                        StyleTokens::CheckMarkColor,
                        th.Get(ThemeRole::TextOnAccent)).ToD2D());
                    if (roundStroke_) {
                        float lw = max(1.6f, cb * 0.16f);
                        rt->DrawLine(D2D1::Point2F(bx + cb * 0.24f, by + cb * 0.52f), D2D1::Point2F(bx + cb * 0.43f, by + cb * 0.70f), textBrush_, lw, roundStroke_);
                        rt->DrawLine(D2D1::Point2F(bx + cb * 0.43f, by + cb * 0.70f), D2D1::Point2F(bx + cb * 0.76f, by + cb * 0.30f), textBrush_, lw, roundStroke_);
                    }
                }
            }
            float textX = cell.left + (rowCell ? 8.0f : (checkWidthDip_ > 0 ? (float)checkWidthDip_ : 14.0f));
            float textY = cell.top;
            float textH = cell.bottom - cell.top;
            if (item.icon) {
                float iw = iconSize, ih = iconSize;
                float ix = textX, iy = (cell.top + cell.bottom - ih) * 0.5f;
                if (rowCell && iconTop) {
                    iy = cell.top + 4.0f;
                    ix = (cell.left + cell.right - iw) * 0.5f;
                    textX = cell.left + 4.0f;
                    textY = iy + ih + 1.0f;
                    textH = max(8.0f, cell.bottom - textY - 2.0f);
                    textRight = cell.right - 4.0f;
                }
                else {
                    textX += iw + 6.0f;
                }
                DrawCellIcon(rt, item, D2D1::RectF(ix, iy, ix + iw, iy + ih));
            }
            else if (!rowCell) {
                textX += 4.0f;
            }
            if (item.type == MenuItem::Type::Submenu) textRight -= (rowCell ? 24.0f : arrowWidthDip_);
            const float shortcutReserve = (showShortcut ? ShortcutReserve(item) : 0.0f);
            if (!rowCell && shortcutReserve > 0.0f) textRight -= shortcutReserve;
            if (rowCell && showShortcut && !item.shortcut.empty()) textH = max(8.0f, textH - 12.0f);
            Color tcol = item.checked
                ? cellStyle.GetColor(StyleTokens::TextColorSelected,
                    cellStyle.GetColor(StyleTokens::TextColor,
                        th.Get(ThemeRole::Text)))
                : cellStyle.GetColor(StyleTokens::TextColor,
                    th.Get(ThemeRole::Text));
            if (item.textColor) tcol = *item.textColor;
            else if (!item.enabled) tcol = cellStyle.GetColor(
                StyleTokens::TextColorDisabled, th.Get(ThemeRole::TextDisabled));
            else if (item.danger) tcol = th.Get(ThemeRole::Danger);
            if (!item.text.empty()) {
                IDWriteTextFormat* tf = (item.isDefault && boldFormat_) ? boldFormat_ : textFormat_;
                DrawMenuText(rt, item.text, tf, D2D1::RectF(textX, textY, textRight, textY + textH),
                             tcol, rowCell && iconTop, true);
            }
            if (showShortcut && !item.shortcut.empty() && shortcutFormat_) {
                textBrush_->SetColor(cellStyle.GetColor(
                    StyleTokens::TextColorSecondary,
                    th.Get(ThemeRole::TextSecondary)).ToD2D());
                const float shortcutLeft = cell.right - max(20.0f, ShortcutWidth(item) + 8.0f);
                if (rowCell) {
                    rt->DrawText(item.shortcut.c_str(), (UINT32)item.shortcut.length(), shortcutFormat_,
                                 D2D1::RectF(shortcutLeft, cell.bottom - 12.0f, cell.right - 4.0f, cell.bottom - 1.0f),
                                 textBrush_);
                }
                else {
                    rt->DrawText(item.shortcut.c_str(), (UINT32)item.shortcut.length(), shortcutFormat_,
                                 D2D1::RectF(shortcutLeft, cell.top, cell.right - 6.0f, cell.bottom), textBrush_);
                }
            }
            if (!rowCell && item.type == MenuItem::Type::Submenu) {
                float ar = cell.right - 8;
                float acx = ar - arrowWidthDip_ / 2 + 2, acy = (cell.top + cell.bottom) * 0.5f;
                rt->DrawLine(D2D1::Point2F(acx - 3, acy - 5), D2D1::Point2F(acx - 3, acy + 5), textBrush_, 1.0f);
                rt->DrawLine(D2D1::Point2F(acx - 3, acy + 5), D2D1::Point2F(acx + 2, acy), textBrush_, 1.0f);
                rt->DrawLine(D2D1::Point2F(acx + 2, acy), D2D1::Point2F(acx - 3, acy - 5), textBrush_, 1.0f);
            }
            if (rowCell && item.type == MenuItem::Type::Submenu) {
                float ax = cell.right - 8.0f, ay = (cell.top + cell.bottom) * 0.5f;
                rt->DrawLine(D2D1::Point2F(ax - 5, ay), D2D1::Point2F(ax, ay - 4), textBrush_, 1.0f);
                rt->DrawLine(D2D1::Point2F(ax, ay - 4), D2D1::Point2F(ax, ay + 4), textBrush_, 1.0f);
                rt->DrawLine(D2D1::Point2F(ax, ay + 4), D2D1::Point2F(ax - 5, ay), textBrush_, 1.0f);
            }
            rt->PopAxisAlignedClip();
        }

        void DrawMenu(ID2D1RenderTarget* rt) {
            if (!rt || !bgBrush_ || !textFormat_) return;
            BuildLayout();
            const Theme& th = GetTheme();
            StyleSnapshot menuDefaults;
            menuDefaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(th.Get(ThemeRole::Surface));
            menuDefaults.values[StyleTokens::BorderColor] = th.Get(ThemeRole::Border);
            // Popup/context menus use elevation and surface contrast without a
            // hard outline. A StyleProvider may still opt into a border.
            menuDefaults.values[StyleTokens::BorderWidth] = 0.0f;
            menuDefaults.values[StyleTokens::CornerRadius] = StyleCorners(cornerRadiusDip_);
            menuDefaults.values[StyleTokens::TextColor] = th.Get(ThemeRole::Text);
            menuDefaults.values[StyleTokens::TextColorSecondary] =
                th.Get(ThemeRole::TextSecondary);
            menuDefaults.values[StyleTokens::GridLineColor] =
                th.Get(ThemeRole::Divider);
            menuDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot menuStyle = ResolveStyle(
                nullptr, L"root", StyleState::Normal, menuDefaults,
                -1, -1, L"Menu");
            const Rect menuBounds(0, 0, (float)windowWidthDip_, (float)windowHeightDip_);
            const StyleCorners menuCorners = menuStyle.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(cornerRadiusDip_));
            PaintStyleFill(rt, menuBounds, menuCorners,
                menuStyle.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(th.Get(ThemeRole::Surface))),
                menuStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            StrokeStyleBorder(rt, menuBounds, menuCorners,
                menuStyle.GetColor(StyleTokens::BorderColor, th.Get(ThemeRole::Border)),
                menuStyle.GetFloat(StyleTokens::BorderWidth, 0.0f),
                menuStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            float y = (float)paddingDip_;
            for (int i = 0; i < (int)menu_->items.size(); ++i) {
                auto& item = menu_->items[i];
                if (!item) continue;
                if (item->type == MenuItem::Type::Separator) {
                    StyleSnapshot separatorDefaults;
                    separatorDefaults.values[StyleTokens::GridLineColor] =
                        menuStyle.GetColor(StyleTokens::GridLineColor,
                            th.Get(ThemeRole::Divider));
                    StyleSnapshot separatorStyle = ResolveStyle(
                        nullptr, L"separator", StyleState::Normal,
                        separatorDefaults, i, -1, L"Menu");
                    const Color separatorColor = separatorStyle.GetColor(
                        StyleTokens::GridLineColor, th.Get(ThemeRole::Divider));
                    if (!separatorBrush_)
                        rt->CreateSolidColorBrush(separatorColor.ToD2D(), &separatorBrush_);
                    else
                        separatorBrush_->SetColor(separatorColor.ToD2D());
                    rt->DrawLine(D2D1::Point2F((float)(paddingDip_ + 10), y + separatorHeightDip_ * 0.5f),
                                 D2D1::Point2F((float)(windowWidthDip_ - paddingDip_ - 10), y + separatorHeightDip_ * 0.5f),
                                 separatorBrush_, 1.0f);
                    y += separatorHeightDip_; continue;
                }
                auto rowIt = std::find_if(rows_.begin(), rows_.end(), [i](const RowLayout& r) { return r.top == i; });
                if (rowIt == rows_.end()) continue;
                if (item->type == MenuItem::Type::Row && !item->children.empty()) {
                    rowIconSize_ = (item->rowOptions.layout == MenuRowLayout::IconTop)
                        ? item->rowOptions.iconTopSize : item->rowOptions.iconSize;
                    for (int c = 0; c < (int)rowIt->cells.size() && c < (int)item->children.size(); ++c) {
                        auto& child = item->children[(size_t)c];
                        if (!child) continue;
                        if (child->type == MenuItem::Type::Separator) {
                            const auto& r = rowIt->cells[(size_t)c];
                            StyleSnapshot separatorDefaults;
                            separatorDefaults.values[StyleTokens::GridLineColor] =
                                menuStyle.GetColor(StyleTokens::GridLineColor,
                                    th.Get(ThemeRole::Divider));
                            StyleSnapshot separatorStyle = ResolveStyle(
                                nullptr, L"separator", StyleState::Normal,
                                separatorDefaults, i, c, L"Menu");
                            const Color separatorColor = separatorStyle.GetColor(
                                StyleTokens::GridLineColor, th.Get(ThemeRole::Divider));
                            if (!separatorBrush_)
                                rt->CreateSolidColorBrush(separatorColor.ToD2D(), &separatorBrush_);
                            else
                                separatorBrush_->SetColor(separatorColor.ToD2D());
                            float cx = (r.left + r.right) * 0.5f;
                            rt->DrawLine(D2D1::Point2F(cx, r.top + 6.0f), D2D1::Point2F(cx, r.bottom - 6.0f),
                                         separatorBrush_, 1.0f);
                            continue;
                        }
                        DrawCell(rt, *child, i, c, rowIt->cells[(size_t)c], true,
                                 item->rowOptions.layout == MenuRowLayout::IconTop,
                                 item->rowOptions.showShortcuts);
                    }
                }
                else if (!rowIt->cells.empty()) {
                    DrawCell(rt, *item, i, -1, rowIt->cells[0], false, false, true);
                }
                y += rowIt->h;
            }
        }

        void EnsureTextFormats() {
            if (!sharedDWriteFactory_) DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), &sharedDWriteFactory_);
            if (!sharedDWriteFactory_ || textFormat_) return;
            const FontSpec& fs = menu_->font;
            const wchar_t* fam = fs.familyName.empty() ? L"Segoe UI" : fs.familyName.c_str();
            const wchar_t* loc = fs.locale.empty() ? L"en-us" : fs.locale.c_str();
            float fsz = fs.size > 0 ? fs.size : 14.0f;
            sharedDWriteFactory_->CreateTextFormat(fam, nullptr, fs.weight, fs.style, fs.stretch, fsz, loc, &textFormat_);
            if (textFormat_) { textFormat_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); textFormat_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); textFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); }
            sharedDWriteFactory_->CreateTextFormat(fam, nullptr, DWRITE_FONT_WEIGHT_BOLD, fs.style, fs.stretch, fsz, loc, &boldFormat_);
            if (boldFormat_) { boldFormat_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); boldFormat_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); boldFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); }
            sharedDWriteFactory_->CreateTextFormat(fam, nullptr, DWRITE_FONT_WEIGHT_NORMAL, fs.style, fs.stretch, fsz * 0.8f, loc, &shortcutFormat_);
            if (shortcutFormat_) { shortcutFormat_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING); shortcutFormat_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); shortcutFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); }
        }

        struct HitPos {
            int top = -1;
            int child = -1;
            bool valid() const { return top >= 0; }
        };
        HitPos HitTestCell(int x, int y) {
            if (x < 0 || x >= windowWidthDip_ || y < 0 || y >= windowHeightDip_) return {};
            BuildLayout();
            for (const auto& row : rows_) {
                for (int c = 0; c < (int)row.cells.size(); ++c) {
                    const auto& r = row.cells[(size_t)c];
                    if ((float)x >= r.left && (float)x < r.right && (float)y >= r.top && (float)y < r.bottom) {
                        return { row.top, (row.cells.size() == 1 && menu_->items[(size_t)row.top]->type != MenuItem::Type::Row) ? -1 : c };
                    }
                }
            }
            return {};
        }
        int HitTestDip(int x, int y) { return HitTestCell(x, y).top; }
        bool IsSubmenuAt(const HitPos& p) const {
            if (!p.valid()) return false;
            auto& top = menu_->items[(size_t)p.top];
            auto* target = (top->type == MenuItem::Type::Row && p.child >= 0 && p.child < (int)top->children.size())
                ? top->children[(size_t)p.child].get() : top.get();
            return target && target->type == MenuItem::Type::Submenu && target->submenu;
        }
        D2D1_RECT_F CellRect(int top, int child) const {
            if (top < 0 || top >= (int)menu_->items.size()) return D2D1::RectF();
            for (const auto& row : rows_) {
                if (row.top != top) continue;
                int idx = (child >= 0) ? child : 0;
                if (idx >= 0 && idx < (int)row.cells.size()) return row.cells[(size_t)idx];
            }
            return D2D1::RectF();
        }

        void EnsureMenuTooltip() {
            if (tooltipHwnd_) return;
            INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_WIN95_CLASSES };
            InitCommonControlsEx(&icc);
            tooltipHwnd_ = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, TOOLTIPS_CLASSW, nullptr,
                WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP, 0, 0, 0, 0, GetHwnd(), nullptr,
                GetModuleHandleW(nullptr), nullptr);
            if (!tooltipHwnd_) return;
            TOOLINFOW ti{};
            ti.cbSize = sizeof(ti);
            ti.uFlags = TTF_TRACK | TTF_ABSOLUTE | TTF_TRANSPARENT;
            ti.hwnd = GetHwnd();
            ti.uId = 1;
            ti.lpszText = const_cast<wchar_t*>(L"");
            SendMessageW(tooltipHwnd_, TTM_ADDTOOLW, 0, (LPARAM)&ti);
        }
        void HideMenuTooltip() {
            if (!tooltipHwnd_) return;
            TOOLINFOW ti{};
            ti.cbSize = sizeof(ti);
            ti.hwnd = GetHwnd();
            ti.uId = 1;
            SendMessageW(tooltipHwnd_, TTM_TRACKACTIVATE, FALSE, (LPARAM)&ti);
        }
        void UpdateMenuTooltip(const HitPos& p, int clientX, int clientY) {
            if (!p.valid()) { HideMenuTooltip(); return; }
            auto& top = menu_->items[(size_t)p.top];
            MenuItem* item = (top->type == MenuItem::Type::Row && p.child >= 0 && p.child < (int)top->children.size())
                ? top->children[(size_t)p.child].get() : top.get();
            if (!item || item->text.empty()) { HideMenuTooltip(); return; }
            const D2D1_RECT_F cell = CellRect(p.top, p.child);
            const bool rowCell = top->type == MenuItem::Type::Row;
            const bool iconTop = rowCell && top->rowOptions.layout == MenuRowLayout::IconTop;
            float iconW = item->icon ? (rowCell ? top->rowOptions.iconSize : 18.0f) + 6.0f : 0.0f;
            float reserved = 16.0f + iconW;
            if (item->type == MenuItem::Type::Submenu) reserved += (rowCell ? 24.0f : arrowWidthDip_);
            if (!rowCell && !item->shortcut.empty()) reserved += 104.0f;
            float avail = (cell.right - cell.left) - reserved;
            if (iconTop) avail = (cell.right - cell.left) - 8.0f;
            if (avail < 1.0f || TextWidthFor(item->text, textFormat_) <= avail) { HideMenuTooltip(); return; }
            EnsureMenuTooltip();
            if (!tooltipHwnd_) return;
            TOOLINFOW ti{};
            ti.cbSize = sizeof(ti);
            ti.uFlags = TTF_TRACK | TTF_ABSOLUTE | TTF_TRANSPARENT;
            ti.hwnd = GetHwnd();
            ti.uId = 1;
            ti.lpszText = const_cast<wchar_t*>(item->text.c_str());
            SendMessageW(tooltipHwnd_, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
            POINT pt{ clientX, clientY };
            ClientToScreen(GetHwnd(), &pt);
            SendMessageW(tooltipHwnd_, TTM_TRACKPOSITION, 0, MAKELPARAM(pt.x + 16, pt.y + 20));
            SendMessageW(tooltipHwnd_, TTM_TRACKACTIVATE, TRUE, (LPARAM)&ti);
        }

        void ActivateItem(int idx, int child = -1) {
            if (idx < 0 || idx >= (int)menu_->items.size()) return;
            auto& top = menu_->items[(size_t)idx];
            std::shared_ptr<MenuItem> item = top;
            if (top->type == MenuItem::Type::Row) {
                if (child < 0 || child >= (int)top->children.size()) return;
                item = top->children[(size_t)child];
            }
            if (!item || !item->enabled) return;
            if (item->type == MenuItem::Type::Normal) {
                if (item->checkable) {
                    bool ns = !item->checked;
                    if (item->radio && ns) {
                        if (top->type == MenuItem::Type::Row) {
                            for (auto& o : top->children) if (o.get() != item.get() && o->radio) o->checked = false;
                        }
                        else {
                            for (auto& o : menu_->items) if (o.get() != item.get() && o->radio) o->checked = false;
                        }
                    }
                    item->checked = ns;
                }
                int selId = item->id;
                auto clicked = item;
                MenuWindow* root = this; while (root->parentMenu_) root = root->parentMenu_;
                std::shared_ptr<Menu> rootMenu = root ? root->menu_ : nullptr;
                root->CloseAll();
                // 两条结果通道都排到本帧消息处理“之后”再触发：菜单项回调常会弹模态框（MessageBox 等），
                // 会在嵌套消息循环触发 WM_KILLFOCUS → CloseAllOpenMenus → 析构菜单对象；若此时仍在
                // WndProc/HandleMessage 栈上就会 use-after-free。延迟一拍（shared_ptr 保活）彻底避开。
                detail::QueueToUIThread([rootMenu, selId]() { if (rootMenu) rootMenu->ItemSelected.Fire(selId); });
                detail::QueueToUIThread([clicked]() { clicked->Clicked.Fire(); });
            }
            else if (item->type == MenuItem::Type::Submenu) {
                OpenSubmenu(idx, child);
            }
        }

        static int ShortcutKeyToVk(const std::wstring& t) {
            if (t.empty()) return 0;
            if (t.size() == 1) {
                wchar_t c = t[0];
                if (c >= L'A' && c <= L'Z') return (int)c;
                if (c >= L'a' && c <= L'z') return (int)(c - L'a' + L'A');
                if (c >= L'0' && c <= L'9') return (int)c;
            }
            if (t[0] == L'F' || t[0] == L'f') { int n = 0; bool ok = t.size() > 1; for (size_t i = 1; i < t.size(); ++i) { if (t[i] < L'0' || t[i] > L'9') { ok = false; break; } n = n * 10 + (t[i] - L'0'); } if (ok && n >= 1 && n <= 24) return VK_F1 + n - 1; }
            if (t == L"Enter" || t == L"Return") return VK_RETURN;
            if (t == L"Esc" || t == L"Escape") return VK_ESCAPE;
            if (t == L"Space") return VK_SPACE;
            if (t == L"Tab") return VK_TAB;
            if (t == L"Del" || t == L"Delete") return VK_DELETE;
            if (t == L"Ins" || t == L"Insert") return VK_INSERT;
            if (t == L"Home") return VK_HOME;
            if (t == L"End") return VK_END;
            if (t == L"PgUp" || t == L"PageUp") return VK_PRIOR;
            if (t == L"PgDn" || t == L"PageDown") return VK_NEXT;
            if (t == L"Left") return VK_LEFT;
            if (t == L"Right") return VK_RIGHT;
            if (t == L"Up") return VK_UP;
            if (t == L"Down") return VK_DOWN;
            return 0;
        }
        static bool ShortcutMatches(const std::wstring& sc, int vk, bool ctrl, bool alt, bool shift) {
            bool wc = false, wa = false, ws = false; int wv = 0; size_t start = 0;
            for (;;) {
                size_t p = sc.find(L'+', start);
                std::wstring tok = sc.substr(start, p == std::wstring::npos ? std::wstring::npos : p - start);
                while (!tok.empty() && tok.front() == L' ') tok.erase(tok.begin());
                while (!tok.empty() && tok.back() == L' ') tok.pop_back();
                if (tok == L"Ctrl" || tok == L"Control") wc = true;
                else if (tok == L"Shift") ws = true;
                else if (tok == L"Alt") wa = true;
                else { int k = ShortcutKeyToVk(tok); if (k) wv = k; }
                if (p == std::wstring::npos) break;
                start = p + 1;
            }
            if (!wv) return false;
            return wv == vk && wc == ctrl && wa == alt && ws == shift;
        }
        int MatchShortcut(int vk, int* childOut = nullptr) {
            if (childOut) *childOut = -1;
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0, alt = (GetKeyState(VK_MENU) & 0x8000) != 0, shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            for (int i = 0; i < (int)menu_->items.size(); ++i) {
                auto& it = menu_->items[(size_t)i];
                if (!it || it->type == MenuItem::Type::Separator) continue;
                if (it->type == MenuItem::Type::Row) {
                    for (int c = 0; c < (int)it->children.size(); ++c) {
                        auto& ch = it->children[(size_t)c];
                        if (ch && ch->type == MenuItem::Type::Normal && ch->enabled && !ch->shortcut.empty()
                            && ShortcutMatches(ch->shortcut, vk, ctrl, alt, shift)) {
                            if (childOut) *childOut = c;
                            return i;
                        }
                    }
                }
                else if (it->type == MenuItem::Type::Normal && it->enabled && !it->shortcut.empty()
                    && ShortcutMatches(it->shortcut, vk, ctrl, alt, shift)) {
                    return i;
                }
            }
            return -1;
        }

        void OnMenuMouseMove(int x, int y) {
            if (!GetHwnd()) return;
            int dipX = MulDiv(x, 96, Dpi()) - ShadowDip();
            int dipY = MulDiv(y, 96, Dpi()) - ShadowDip();
            HitPos p = HitTestCell(dipX, dipY);
            UpdateMenuTooltip(p, x, y);
            if (p.top == hoveredIndex_ && p.child == hoveredChild_) return;
            hoveredIndex_ = p.top;
            hoveredChild_ = p.child;
            if (submenuPendingIndex_ >= 0) {
                KillTimer(GetHwnd(), kSubmenuTimerId);
                submenuPendingIndex_ = -1;
                submenuPendingChild_ = -1;
            }
            if (ChildPopup()) {
                bool onSub = IsSubmenuAt(p);
                KillTimer(GetHwnd(), kSubmenuHideTimerId);
                if (!onSub) SetTimer(GetHwnd(), kSubmenuHideTimerId, kSubmenuHideDelayMs, nullptr);
            }
            if (IsSubmenuAt(p)) {
                submenuPendingIndex_ = p.top;
                submenuPendingChild_ = p.child;
                SetTimer(GetHwnd(), kSubmenuTimerId, kSubmenuDelayMs, nullptr);
            }
            InvalidateRect(GetHwnd(), nullptr, FALSE);
            TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, GetHwnd(), 0 };
            TrackMouseEvent(&tme);
        }
        void OnMenuMouseLeave() {
            if (!GetHwnd()) return;
            hoveredIndex_ = hoveredChild_ = -1;
            pressedIndex_ = pressedChild_ = -1;
            submenuPendingIndex_ = submenuPendingChild_ = -1;
            HideMenuTooltip();
            InvalidateRect(GetHwnd(), nullptr, FALSE);
        }
        void OnMenuMouseDown(int x, int y) {
            if (!GetHwnd()) return;
            HideMenuTooltip();
            int dipX = MulDiv(x, 96, Dpi()) - ShadowDip();
            int dipY = MulDiv(y, 96, Dpi()) - ShadowDip();
            HitPos p = HitTestCell(dipX, dipY);
            pressedIndex_ = p.top;
            pressedChild_ = p.child;
            if (dipX >= 0 && dipX < windowWidthDip_ && dipY >= 0 && dipY < windowHeightDip_)
                SetCapture(GetHwnd());
            InvalidateRect(GetHwnd(), nullptr, FALSE);
        }
        void OnMenuMouseUp(int x, int y) {
            if (!GetHwnd()) return;
            int dipX = MulDiv(x, 96, Dpi()) - ShadowDip();
            int dipY = MulDiv(y, 96, Dpi()) - ShadowDip();
            HitPos p = HitTestCell(dipX, dipY);
            int top = pressedIndex_, child = pressedChild_;
            pressedIndex_ = pressedChild_ = -1;
            ReleaseCapture();
            if (p.top >= 0 && p.top == top && p.child == child) { ActivateItem(top, child); return; }
            InvalidateRect(GetHwnd(), nullptr, FALSE);
        }

        void OpenSubmenu(int index, int childIndex = -1) {
            if (index < 0 || index >= (int)menu_->items.size()) return;
            auto& top = menu_->items[(size_t)index];
            std::shared_ptr<MenuItem> item = top;
            if (top->type == MenuItem::Type::Row) {
                if (childIndex < 0 || childIndex >= (int)top->children.size()) return;
                item = top->children[(size_t)childIndex];
            }
            if (!item || item->type != MenuItem::Type::Submenu || !item->submenu) return;
            HWND h = GetHwnd();
            if (!h) return;
            RECT rc; GetWindowRect(h, &rc);
            D2D1_RECT_F cell = CellRect(index, childIndex);
            if (cell.right <= cell.left) return;
            int px = rc.left + ShadowPx() + MulDiv((int)ceil(cell.right + 2.0f), Dpi(), 96);
            int py = rc.top + ShadowPx() + MulDiv((int)floor(cell.top), Dpi(), 96);
            if (MenuWindow* c = static_cast<MenuWindow*>(ChildPopup())) {
                if (c->menu_ == item->submenu) return;
            }
            auto child = std::make_unique<MenuWindow>(item->submenu, ownerHwnd_, px, py);
            child->parentMenu_ = this;
            child->standalone_ = false;
            SetChildPopup(std::move(child));
            static_cast<MenuWindow*>(ChildPopup())->ShowAtPoint(px, py);
        }

    public:
        // 本类的画笔/文本格式是裸指针成员，不挂在 rootElement_ 链上，
        // 必须在析构里显式 Release，否则每打开一次菜单就泄漏一套 D2D/DWrite 资源。
        ~MenuWindow() override {
            if (tooltipHwnd_) { DestroyWindow(tooltipHwnd_); tooltipHwnd_ = nullptr; }
            auto rel = [](auto*& p) { if (p) { p->Release(); p = nullptr; } };
            rel(shadowBrush_); rel(bgBrush_); rel(itemBgBrush_); rel(hoverBrush_);
            rel(textBrush_); rel(separatorBrush_);
            rel(textFormat_); rel(boldFormat_); rel(shortcutFormat_); rel(roundStroke_);
        }

    private:
        std::shared_ptr<Menu> menu_;
        HWND ownerHwnd_ = nullptr;
        MenuWindow* parentMenu_ = nullptr;
        int windowWidthDip_ = 0, windowHeightDip_ = 0;
        int itemHeightDip_ = 30, separatorHeightDip_ = 9, paddingDip_ = 6, arrowWidthDip_ = 20, checkWidthDip_ = 0;
        float cornerRadiusDip_ = 12.0f;
        int hoveredIndex_ = -1, hoveredChild_ = -1;
        int pressedIndex_ = -1, pressedChild_ = -1;
        int submenuPendingIndex_ = -1, submenuPendingChild_ = -1;
        float rowIconSize_ = 18.0f;
        HWND tooltipHwnd_ = nullptr;
        ID2D1SolidColorBrush* shadowBrush_ = nullptr;
        ID2D1SolidColorBrush* bgBrush_ = nullptr;
        ID2D1SolidColorBrush* itemBgBrush_ = nullptr;
        ID2D1SolidColorBrush* hoverBrush_ = nullptr;
        ID2D1SolidColorBrush* textBrush_ = nullptr;
        ID2D1SolidColorBrush* separatorBrush_ = nullptr;
        IDWriteTextFormat* textFormat_ = nullptr;
        IDWriteTextFormat* boldFormat_ = nullptr;
        IDWriteTextFormat* shortcutFormat_ = nullptr;
        ID2D1StrokeStyle* roundStroke_ = nullptr;
        static ComPtr<IDWriteFactory> sharedDWriteFactory_;

        friend class MenuWindowBase;
    };

    inline ComPtr<IDWriteFactory> MenuWindow::sharedDWriteFactory_ = nullptr;

    inline bool detail::ForwardKeyToActiveMenu(int vk) {
        return g_activeMenu && g_activeMenu->OnMenuKeyDown(vk);
    }
    inline bool detail::IsPointInActiveMenuPopup(POINT ptScreen) {
        return g_activeMenu && g_activeMenu->IsPointInPopupTree(ptScreen);
    }

    // 独立弹出：owner 用进程级隐藏消息窗口（不绑定任何用户窗口），典型用于托盘右键菜单。
    inline void Menu::ShowAt(int screenX, int screenY) {
        detail::InitializeUIThread();
        detail::CloseAllOpenMenus();
        std::shared_ptr<Menu> self = weak_from_this().lock();   // 栈上/unique 创建的 Menu 会拿不到 shared_ptr
        if (!self) { detail::ReportError(L"Menu::ShowAt: Menu must be owned by a shared_ptr"); return; }
        auto& holder = MenuWindow::StandaloneHolder();
        holder = std::make_shared<MenuWindow>(self, nullptr, screenX, screenY);
        if (!holder || !holder->WasCreated()) {   // 创建失败（Compositor/D2D/窗口类）→ 不静默：发错误信号并清空持有
            detail::ReportError(L"Menu::ShowAt: menu window creation FAILED (hwnd=null)");
            holder.reset();
            return;
        }
        holder->SetStandalone(true);
        holder->ShowAtPoint(screenX, screenY);
    }

    inline void Menu::ShowAtCursor() {
        POINT pt{};
        GetCursorPos(&pt);
        ShowAt(pt.x, pt.y);
    }

    // Window::OnContextMenu / CloseActiveMenuWindow（定义在 MenuWindow 之后）
    inline void Window::OnContextMenu(float x, float y) {
        if (customFrame_ && y <= customTitleBarHeight_) { ShowSystemMenu(); return; }
        if (!rootElement_ && !customTitleBar_) return;
        UIElement* hit = HitTestElement(x, y);
        bool consumed = hit ? hit->OnContextMenu(x, y) : false;
        if (consumed) return;
        std::shared_ptr<Menu> menu;
        if (hit && hit->IsContextMenuEnabled()) menu = hit->BuildContextMenu();
        if (!menu && windowContextMenu_) menu = windowContextMenu_;
        if (menu) {
            POINT pt;
            pt.x = static_cast<LONG>(MulDiv(static_cast<int>(x), static_cast<int>(dpi_), 96));
            pt.y = static_cast<LONG>(MulDiv(static_cast<int>(y), static_cast<int>(dpi_), 96));
            ClientToScreen(hwnd_, &pt);
            CloseActiveMenuWindow();
            detail::CloseAllOpenMenus();
            activeMenuRoot_ = std::make_shared<MenuWindow>(menu, hwnd_, pt.x, pt.y);
            if (!activeMenuRoot_ || !activeMenuRoot_->WasCreated()) {   // 创建失败（Compositor/D2D/窗口类）→ 不静默（与 Menu::ShowAt 一致）
                detail::ReportError(L"Window::OnContextMenu: menu window creation FAILED (hwnd=null)");
                activeMenuRoot_.reset();
                return;
            }
            activeMenuRoot_->ShowAtPoint(pt.x, pt.y);
        }
    }
    inline void Window::CloseActiveMenuWindow() {
        if (activeMenuRoot_) {
            activeMenuRoot_->CloseAll();
            activeMenuRoot_.reset();
        }
    }

    inline Size ApplyStyleTemplateMeasure(
        const Window* window, const UIElement* element,
        const Size& available, const Size& proposed) {
        if (!window || !element) return proposed;
        auto tmpl = window->ResolveTemplate(
            element, L"root", element->GetStyleState());
        if (!tmpl || !tmpl->root.measure) return proposed;
        const TemplateMeasureContext context{
            window, element, &tmpl->root, available, proposed
        };
        return tmpl->root.measure(context);
    }

    inline Rect ApplyStyleTemplateArrange(
        const Window* window, const UIElement* element,
        const Size& desired, const Rect& proposed) {
        if (!window || !element) return proposed;
        auto tmpl = window->ResolveTemplate(
            element, L"root", element->GetStyleState());
        if (!tmpl || !tmpl->root.arrange) return proposed;
        const TemplateArrangeContext context{
            window, element, &tmpl->root, desired, proposed
        };
        return tmpl->root.arrange(context);
    }

} // namespace ZufyUI
