#pragma once
#include "ZufyUI/controls/InputScrollingControls.h"

namespace ZufyUI {

    // ============================================================================
    // TabView / TabControl：顶部横向紧凑页签 + 内容区
    //   - 页签条自绘：文字 + 选中下划线指示器（带过渡）+ hover + 可选关闭 ×
    //   - 键盘：←/→/Home/End 切换，Delete 关闭当前；点击页签即聚焦
    //   - 选中页的内容作为子元素，由合成通道递归绘制（同 PageHost 的托管模式）
    //   - 页签溢出：裁剪 + 滚轮横向滚动
    // ============================================================================
    class TabView : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Tab; }
        std::wstring_view GetStyleControlType() const override { return L"TabView"; }
        StyleState GetStyleState() const override {
            // Tab hover is resolved per tab rect; the host root stays normal.
            return static_cast<StyleState>(
                static_cast<uint32_t>(UIElement::GetStyleState()) &
                ~static_cast<uint32_t>(StyleState::Hover));
        }
        struct Tab {
            std::shared_ptr<Label> label; // 页签标题就是一个 Label（自带图标、整体对齐等）
            std::shared_ptr<Page> page;   // 内容用 Page 承载（复用 PageHost 的过渡动画）
            bool closable = false;
            int id = -1;
            float x = 0.0f;               // 动画中的当前左坐标（关闭/增删时平滑移动）
            bool  xInit = false;
        };

        // ---- 默认样式（可实例覆盖）----
        inline static float DefaultTabHeight = 34.0f;
        inline static float DefaultTabMinWidth = 64.0f;
        inline static float DefaultTabTextPad = 14.0f;
        inline static float DefaultIndicatorHeight = 2.5f;
        inline static float DefaultCloseBox = 16.0f;
        inline static float DefaultScrollWheelStep = 80.0f;    // 滚轮一格滚动的 DIP（deltaY 是"格数"）
        inline static float DefaultScrollBarThickness = 6.0f;  // 页签条底部横向滚动条厚度
        inline static Color DefaultSelectedTabColor = Color::FromArgb(255, 0xD6, 0xE8, 0xFB);   // 选中页签浅蓝 #D6E8FB
        inline static Color DefaultBackgroundColor = Color(1, 1, 1, 1);
        inline static Color DefaultContentColor = Color(1, 1, 1, 1);
        inline static Color DefaultTextColor = Color(0.36f, 0.36f, 0.36f, 1);
        inline static Color DefaultSelectedTextColor = Color(0.13f, 0.13f, 0.13f, 1);
        inline static Color DefaultHoverColor = Color(0, 0, 0, 0.05f);
        inline static Color DefaultIndicatorColor = Color(0.0f, 0.47f, 0.84f, 1);
        inline static Color DefaultBorderColor = Color(0, 0, 0, 0.10f);

        ZSignal<int> SelectionChanged;    // 选中页签索引
        ZSignal<int> TabCloseRequested;   // 用户点了某页签的 ×（由应用决定是否 RemoveTab）

        TabView() {
            width_ = 0; height_ = 0;
            minWidth_ = 120.0f; minHeight_ = 80.0f;
            fillWidth_ = true;
            bleed_ = 8.0f;   // 出血：给整体边框/圆角留余量，避免被裁
            // 内容区用内建 PageHost 托管（复用它的过渡动画）
            contentHost_ = std::make_shared<PageHost>();
            contentHost_->SetParent(this);
            // 页签条底部横向滚动条：复用库自身的 ScrollBar 子类
            hBar_ = std::make_shared<ScrollBar>(false);
            hBar_->SetParent(this);
            hBar_->SetVisibleNoInvalidate(false);
            hBar_->SetBarWidth(scrollBarThickness_);
            hBar_->SetMinLength(24.0f);
            hBar_->SetHitExtra(4.0f);
            hBar_->SetColors(scrollThumbColor_.ToD2D(), scrollThumbHoverColor_.ToD2D(), D2D1::ColorF(0, 0, 0, 0.0f));
            hBar_->ValueChanged = [this](float v, bool animate) {
                stripScrollTarget_ = v;
                if (!animate) stripScroll_ = v;
                stripDirty_ = true; InvalidateLayout(); RequestRepaint();
            };
        }
        ~TabView() override {
            if (contentHost_) contentHost_->ClearPages();
            for (auto& tab : tabs_) {
                if (tab.label && tab.label->GetParent() == this) tab.label->SetParent(nullptr);
                if (tab.page && tab.page->GetParent() == this) tab.page->SetParent(nullptr);
            }
            if (contentHost_ && contentHost_->GetParent() == this) contentHost_->SetParent(nullptr);
            if (hBar_ && hBar_->GetParent() == this) hBar_->SetParent(nullptr);
        }

        // 过渡动画参数（内容切换）
        void SetTransitionDirection(PageHost::TransitionDirection dir) { if (contentHost_) contentHost_->SetTransitionDirection(dir); }
        void SetTransitionEasing(PageHost::TransitionEasing e) { if (contentHost_) contentHost_->SetTransitionEasing(e); }
        void SetAnimationDuration(float seconds) { if (contentHost_) contentHost_->SetAnimationDuration(seconds); }

        // 把任意内容包成一个 Page（若本身就是 Page 直接用）
        static std::shared_ptr<Page> MakePage(std::shared_ptr<UIElement> content) {
            if (auto p = std::dynamic_pointer_cast<Page>(content)) return p;
            auto page = std::make_shared<Page>();
            page->SetPadding(0.0f);
            if (content) page->SetLayout(content);
            return page;
        }

        // ---------- 页签增删改 ----------
        std::unique_lock<std::recursive_mutex> RenderGuard() {
            Window* w = GetWindow();
            return w ? w->LockRender() : std::unique_lock<std::recursive_mutex>();
        }
        // 页签标题就是一个 Label（所以可直接 SetIcon 等）；Title 重载是便捷写法（内部包一个 Label）
        static std::shared_ptr<Label> MakeTabLabel(const std::wstring& title) {
            auto l = std::make_shared<Label>(title);
            l->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            return l;
        }
        int AddTab(const std::wstring& title, std::shared_ptr<UIElement> content = nullptr, bool closable = false, int id = -1) {
            return AddTab(MakeTabLabel(title), content, closable, id);
        }
        int AddTab(std::shared_ptr<Label> label, std::shared_ptr<UIElement> content = nullptr, bool closable = false, int id = -1) {
            auto _rg = RenderGuard();
            if (!label) label = MakeTabLabel(L"");
            else if (!CanAdoptChild(label.get())) return -1;
            if (content && content->GetParent()) return -1;
            label->SetParent(this);
            Tab t; t.label = label; t.page = MakePage(content); t.closable = closable; t.id = id;
            tabs_.push_back(std::move(t));
            int idx = (int)tabs_.size() - 1;
            if (contentHost_) contentHost_->AddPage(tabs_[idx].page);
            int oldSel = selectedIndex_;
            if (selectedIndex_ < 0) selectedIndex_ = 0;
            stripDirty_ = true; InvalidateLayout(); RequestRepaint();
            if (selectedIndex_ != oldSel) SelectionChanged(selectedIndex_);   // 首个页签自动选中也要通知
            return idx;
        }
        void InsertTab(int index, const std::wstring& title, std::shared_ptr<UIElement> content = nullptr, bool closable = false, int id = -1) {
            InsertTab(index, MakeTabLabel(title), content, closable, id);
        }
        void InsertTab(int index, std::shared_ptr<Label> label, std::shared_ptr<UIElement> content = nullptr, bool closable = false, int id = -1) {
            auto _rg = RenderGuard();
            if (index < 0) index = 0;
            if (index > (int)tabs_.size()) index = (int)tabs_.size();
            if (!label) label = MakeTabLabel(L"");
            else if (!CanAdoptChild(label.get())) return;
            if (content && content->GetParent()) return;
            label->SetParent(this);
            Tab t; t.label = label; t.page = MakePage(content); t.closable = closable; t.id = id;
            tabs_.insert(tabs_.begin() + index, std::move(t));
            int oldSel = selectedIndex_;
            if (selectedIndex_ < 0) selectedIndex_ = 0;
            else if (index <= selectedIndex_) selectedIndex_++;
            RebuildHost();
            stripDirty_ = true; InvalidateLayout(); RequestRepaint();
            if (selectedIndex_ != oldSel) SelectionChanged(selectedIndex_);
        }
        void RebuildHost() {
            if (!contentHost_) return;
            std::vector<std::shared_ptr<Page>> pages;
            pages.reserve(tabs_.size());
            for (auto& tab : tabs_) pages.push_back(tab.page);
            contentHost_->ReplacePages(std::move(pages), selectedIndex_);
        }
        void RemoveTab(int index) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= (int)tabs_.size()) return;
            if (contentHost_) contentHost_->RemovePage(index);
            if (tabs_[index].label && tabs_[index].label->GetParent() == this)
                tabs_[index].label->SetParent(nullptr);
            tabs_.erase(tabs_.begin() + index);
            int oldSel = selectedIndex_;
            if (tabs_.empty()) selectedIndex_ = -1;
            else if (selectedIndex_ > index) selectedIndex_--;
            else if (selectedIndex_ == index) selectedIndex_ = min(index, (int)tabs_.size() - 1);
            // 与内容页同步：RemovePage 内部会自行调整 currentIndex_，这里强制对齐到新选中的页签
            if (contentHost_ && selectedIndex_ >= 0) contentHost_->SetCurrentIndexInstant(selectedIndex_);
            stripDirty_ = true; InvalidateLayout(); RequestRepaint();
            // 选定页被删或索引变化 → 通知（索引值相同但指向了不同页签也要通知）
            if (selectedIndex_ != oldSel || oldSel == index) SelectionChanged(selectedIndex_);
        }
        void ClearTabs() {
            auto _rg = RenderGuard();
            int oldSel = selectedIndex_;
            for (auto& tab : tabs_)
                if (tab.label && tab.label->GetParent() == this) tab.label->SetParent(nullptr);
            tabs_.clear(); selectedIndex_ = -1;
            if (contentHost_) contentHost_->ClearPages();
            stripDirty_ = true; InvalidateLayout(); RequestRepaint();
            if (selectedIndex_ != oldSel) SelectionChanged(selectedIndex_);
        }
        int GetTabCount() const { return (int)tabs_.size(); }
        int FindTabById(int id) const {
            for (int i = 0; i < (int)tabs_.size(); ++i) if (tabs_[i].id == id) return i;
            return -1;
        }
        int GetTabId(int index) const {
            return (index >= 0 && index < (int)tabs_.size()) ? tabs_[index].id : -1;
        }
        void SetTabId(int index, int id) {
            if (index >= 0 && index < (int)tabs_.size()) tabs_[index].id = id;
        }
        bool RemoveTabById(int id) {
            int index = FindTabById(id);
            if (index < 0) return false;
            RemoveTab(index);
            return true;
        }
        void SetTabTitle(int index, const std::wstring& title) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= (int)tabs_.size()) return;
            if (!tabs_[index].label) { tabs_[index].label = MakeTabLabel(title); tabs_[index].label->SetParent(this); }
            else tabs_[index].label->SetText(title);
            stripDirty_ = true; InvalidateLayout(); RequestRepaint();
        }
        std::wstring GetTabTitle(int index) const {
            if (index < 0 || index >= (int)tabs_.size() || !tabs_[index].label) return std::wstring();
            return tabs_[index].label->GetText();
        }
        // 直接替换/取回页签的 Label（可设图标、颜色、子控件等）
        void SetTabLabel(int index, std::shared_ptr<Label> label) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= (int)tabs_.size()) return;
            if (!label) label = MakeTabLabel(L"");
            else if (!CanAdoptChild(label.get())) return;
            if (tabs_[index].label && tabs_[index].label->GetParent() == this)
                tabs_[index].label->SetParent(nullptr);
            label->SetParent(this);
            tabs_[index].label = label;
            stripDirty_ = true; InvalidateLayout(); RequestRepaint();
        }
        std::shared_ptr<Label> GetTabLabel(int index) const {
            return (index >= 0 && index < (int)tabs_.size()) ? tabs_[index].label : nullptr;
        }
        void SetTabContent(int index, std::shared_ptr<UIElement> content) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= (int)tabs_.size()) return;
            if (content && content->GetParent()) return;
            if (tabs_[index].page && tabs_[index].page->GetParent() == contentHost_.get())
                tabs_[index].page->SetParent(nullptr);
            tabs_[index].page = MakePage(content);
            RebuildHost();
            InvalidateLayout(); RequestRepaint();
        }
        std::shared_ptr<UIElement> GetTabContent(int index) const {
            return (index >= 0 && index < (int)tabs_.size()) ? tabs_[index].page : nullptr;
        }
        void SetTabClosable(int index, bool closable) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= (int)tabs_.size()) return;
            tabs_[index].closable = closable; stripDirty_ = true; InvalidateLayout(); RequestRepaint();
        }

        // ---------- 选中 ----------
        void SetSelectedIndex(int index) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= (int)tabs_.size() || index == selectedIndex_) return;
            int oldIndex = selectedIndex_;
            selectedIndex_ = index;
            stripDirty_ = true;
            if (contentHost_) {
                if (autoTransition_)
                    contentHost_->SetTransitionDirection(index > oldIndex ? PageHost::TransitionDirection::Left
                                                                         : PageHost::TransitionDirection::Right);
                contentHost_->NavigateTo(index);   // 复用 PageHost 的过渡动画
            }
            InvalidateLayout();
            RequestRepaint();
            SelectionChanged(index);
        }
        int GetSelectedIndex() const { return selectedIndex_; }
        std::shared_ptr<UIElement> GetSelectedContent() const {
            if (selectedIndex_ >= 0 && selectedIndex_ < (int)tabs_.size()) return tabs_[selectedIndex_].page;
            return nullptr;
        }

        // ---------- 样式 ----------
        void SetTabHeight(float h) { tabHeight_ = max(20.0f, h); stripDirty_ = true; InvalidateLayout(); RequestRepaint(); }
        void SetTabMinWidth(float w) { tabMinWidth_ = max(20.0f, w); stripDirty_ = true; InvalidateLayout(); RequestRepaint(); }
        void SetTabPadding(float p) { tabTextPad_ = max(4.0f, p); stripDirty_ = true; InvalidateLayout(); RequestRepaint(); }
        void SetIndicatorHeight(float h) { indicatorHeight_ = max(0.0f, h); RequestRepaint(); }
        void SetCornerRadius(float r) {
            cornerRadius_ = max(0.0f, r);
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::CornerRadius, StyleCorners(cornerRadius_));
            RequestRepaint();
        }
        float GetCornerRadius() const { return cornerRadius_; }
        void SetBorder(bool visible, Color color = Color(0, 0, 0, 0.10f), float width = 1.0f) {
            borderVisible_ = visible;
            if (visible) {
                borderColor_ = color;
                borderWidth_ = max(0.0f, width);
                if (!ThemeManager::IsApplying()) {
                    SetStyleValue(StyleTokens::BorderColor, color);
                    SetStyleValue(StyleTokens::BorderWidth, borderWidth_);
                }
            }
            RequestRepaint();
        }
        // 切换页签时按"目标在左/右"自动选择过渡方向（更自然）；设 false 则用 SetTransitionDirection 指定
        void SetAutoTransitionDirection(bool on) { autoTransition_ = on; }
        void SetIndicatorColor(Color c) {
            MarkUserColor(); indicatorColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"indicator", StyleTokens::IndicatorFill, c);
            RequestRepaint();
        }
        void SetBackgroundColor(Color c) {
            MarkUserColor(); backgroundColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"header", StyleTokens::HeaderBackgroundFill, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetContentColor(Color c) {
            MarkUserColor(); contentColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"content", StyleTokens::BackgroundFill, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetTextColor(Color normal, Color selected) {
            MarkUserColor(); textColor_ = normal; selectedTextColor_ = selected;
            if (!ThemeManager::IsApplying()) {
                SetStyleValueForPart(L"tab", StyleTokens::TextColor, normal);
                SetStyleValueForPart(L"tab", StyleTokens::TextColorSelected, selected);
            }
            RequestRepaint();
        }
        void SetAnimationSpeeds(float indicator, float hover) { indicatorSpeed_ = max(0.1f, indicator); hoverSpeed_ = max(0.1f, hover); }
        void SetSelectedTabColor(Color c) {
            MarkUserColor(); selectedTabColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"tab", StyleTokens::BackgroundFillSelected, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetHoverColor(Color c) {
            MarkUserColor(); hoverColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"tab", StyleTokens::BackgroundFillHover, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetScrollWheelStep(float px) { scrollWheelStep_ = max(1.0f, px); }
        void SetScrollBarThickness(float px) { scrollBarThickness_ = max(0.0f, px); RequestRepaint(); }
        void SetShowScrollBar(bool on) { showScrollBar_ = on; RequestRepaint(); }
        void SetTabMoveSpeed(float s) { tabMoveSpeed_ = max(0.1f, s); }

        // ---------- UIElement 接口 ----------
        bool IsFocusable() const override { return true; }
        bool UseCache() const override { return false; }
        std::optional<D2D1_RECT_F> GetClipRect() const override {
            // 裁剪矩形会同时裁到"本元素自身的绘制"（描边/圆角）→ 按出血外扩，避免边框被裁
            float b = bleed_;
            return D2D1::RectF(arrangedRect_.x - b, arrangedRect_.y - b,
                arrangedRect_.x + arrangedRect_.width + b, arrangedRect_.y + arrangedRect_.height + b);
        }

        Size MeasureOverride(const Size& availableSize) override {
            float w = width_ > 0 ? width_ : (availableSize.width != FLT_MAX ? availableSize.width : max(minWidth_, 0.0f));
            float h = height_ > 0 ? height_ : (availableSize.height != FLT_MAX ? availableSize.height : max(minHeight_, 0.0f));
            MeasureTabWidths();
            if (contentHost_) contentHost_->Measure(Size(max(0.0f, w), max(0.0f, h - tabHeight_)));
            return Size(w, h);
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            LayoutStrip();   // 先算页签条（含 overflow_ 与滚动条位置）
            // 标签条与内容之间的间距 = 滚动条「完全收缩」时的粗细（视觉上正好容下那条细线）
            float band = overflow_ ? max(1.5f, scrollBarThickness_ * ScrollBar::ShrunkWidthRatio) : 0.0f;
            contentRect_ = Rect(finalRect.x, finalRect.y + tabHeight_ + band, finalRect.width,
                max(0.0f, finalRect.height - tabHeight_ - band));
            if (contentHost_) contentHost_->Arrange(contentRect_);
            ArrangeTabLabels();
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_ || !rt) return;
            if (!(std::isfinite(arrangedRect_.x) && std::isfinite(arrangedRect_.y) &&
                  std::isfinite(arrangedRect_.width) && std::isfinite(arrangedRect_.height))) return;   // NaN/Inf 守卫

            const float cr = cornerRadius_;
            // 内容区背景（圆角）
            StyleSnapshot contentDefaults;
            contentDefaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(contentColor_);
            contentDefaults.values[StyleTokens::CornerRadius] = StyleCorners(cr);
            contentDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot contentStyle = ResolveElementStyle(
                this, L"content", GetStyleState(), contentDefaults);
            PaintStyleFill(rt, contentRect_,
                contentStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(cr)),
                contentStyle.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(contentColor_)),
                contentStyle.GetFloat(StyleTokens::Opacity, 1.0f) *
                    GetEffectiveSurfaceOpacity(contentStyle));

            // 页签条背景（顶部圆角）
            D2D1_RECT_F strip = D2D1::RectF(arrangedRect_.x, arrangedRect_.y,
                arrangedRect_.x + arrangedRect_.width, arrangedRect_.y + tabHeight_);
            StyleSnapshot stripDefaults;
            stripDefaults.values[StyleTokens::HeaderBackgroundFill] =
                StyleFill::Solid(backgroundColor_);
            stripDefaults.values[StyleTokens::CornerRadius] = StyleCorners(cr);
            stripDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot stripStyle = ResolveElementStyle(
                this, L"header", GetStyleState(), stripDefaults);
            PaintStyleFill(rt,
                Rect(strip.left, strip.top, strip.right - strip.left, strip.bottom - strip.top),
                stripStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(cr)),
                stripStyle.GetFill(StyleTokens::HeaderBackgroundFill,
                    StyleFill::Solid(backgroundColor_)),
                stripStyle.GetFloat(StyleTokens::Opacity, 1.0f));

            rt->PushAxisAlignedClip(strip, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            IDWriteTextFormat* fmt = GetFontFormat();
            for (int i = 0; i < (int)tabs_.size(); ++i) {
                D2D1_RECT_F r = TabRect(i);
                bool sel = (i == selectedIndex_);
                const bool hot = (i == hoverIndex_);
                StyleSnapshot tabDefaults;
                tabDefaults.values[StyleTokens::BackgroundFillSelected] =
                    StyleFill::Solid(selectedTabColor_);
                tabDefaults.values[StyleTokens::BackgroundFillHover] =
                    StyleFill::Solid(hoverColor_);
                tabDefaults.values[StyleTokens::TextColor] = textColor_;
                tabDefaults.values[StyleTokens::TextColorSelected] = selectedTextColor_;
                tabDefaults.values[StyleTokens::CornerRadius] =
                    StyleCorners(min(6.0f, tabHeight_ * 0.4f));
                tabDefaults.values[StyleTokens::Opacity] = 1.0f;
                StyleState tabState = StyleState::Normal;
                if (sel) tabState |= StyleState::Selected;
                if (hot) tabState |= StyleState::Hover;
                StyleSnapshot tabStyle = ResolveElementStyle(
                    this, L"tab", tabState, tabDefaults, i, -1);

                // 选中页签：浅蓝底
                if (sel) {
                    float fr = min(6.0f, tabHeight_ * 0.4f);
                    PaintStyleFill(rt,
                        Rect(r.left, r.top, r.right - r.left, r.bottom - r.top),
                        tabStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(fr)),
                        tabStyle.GetFill(StyleTokens::BackgroundFillSelected,
                            StyleFill::Solid(selectedTabColor_)),
                        tabStyle.GetFloat(StyleTokens::Opacity, 1.0f));
                }

                // hover 底（圆角；选中项也响应悬停）
                if (hot && hoverProgress_ > 0.01f) {
                    float fr = min(6.0f, tabHeight_ * 0.4f);
                    PaintStyleFill(rt,
                        Rect(r.left, r.top, r.right - r.left, r.bottom - r.top),
                        tabStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(fr)),
                        tabStyle.GetFill(StyleTokens::BackgroundFillHover,
                            StyleFill::Solid(hoverColor_)),
                        hoverProgress_ * tabStyle.GetFloat(StyleTokens::Opacity, 1.0f));
                }

                // 标题：直接摆一个 Label（可自带图标、整体对齐），选中/未选中切换文字色
                if (tabs_[i].label) {
                    float innerW = (r.right - r.left) - tabTextPad_ * 2.0f;
                    if (tabs_[i].closable) innerW -= (closeBox_ + 6.0f);
                    if (innerW > 0.0f) {
                        Color want = sel
                            ? tabStyle.GetColor(StyleTokens::TextColorSelected,
                                tabStyle.GetColor(StyleTokens::TextColor, textColor_))
                            : tabStyle.GetColor(StyleTokens::TextColor, textColor_);
                        D2D1_COLOR_F wc = want.ToD2D(), hc = tabs_[i].label->GetTextColor().ToD2D();
                        if (wc.r != hc.r || wc.g != hc.g || wc.b != hc.b || wc.a != hc.a)
                            tabs_[i].label->SetTextColor(want);
                        tabs_[i].label->Draw(rt);
                    }
                }

                // 关闭 ×（带背景：常态浅色，悬停背景变深色、图标转白）
                if (tabs_[i].closable) {
                    bool hot = (i == closeHoverIndex_);
                    D2D1_RECT_F cb = CloseBoxRect(i);
                    StyleSnapshot closeDefaults;
                    closeDefaults.values[StyleTokens::BackgroundFill] =
                        StyleFill::Solid(closeBgColor_);
                    closeDefaults.values[StyleTokens::BackgroundFillHover] =
                        StyleFill::Solid(closeHoverColor_);
                    closeDefaults.values[StyleTokens::TextColor] = textColor_;
                    closeDefaults.values[StyleTokens::TextColorSelected] =
                        closeHoverGlyphColor_;
                    closeDefaults.values[StyleTokens::CornerRadius] =
                        StyleCorners(3.0f);
                    closeDefaults.values[StyleTokens::Opacity] = 1.0f;
                    StyleSnapshot closeStyle = ResolveElementStyle(
                        this, L"tab.close", hot ? StyleState::Hover : StyleState::Normal,
                        closeDefaults, i, -1);
                    PaintStyleFill(rt,
                        Rect(cb.left, cb.top, cb.right - cb.left, cb.bottom - cb.top),
                        StyleCorners(3.0f),
                        closeStyle.GetFill(hot ? StyleTokens::BackgroundFillHover
                                              : StyleTokens::BackgroundFill,
                            StyleFill::Solid(hot ? closeHoverColor_ : closeBgColor_)),
                        closeStyle.GetFloat(StyleTokens::Opacity, 1.0f));
                    D2D1_COLOR_F gc = closeStyle.GetColor(
                        hot ? StyleTokens::TextColorSelected : StyleTokens::TextColor,
                        hot ? closeHoverGlyphColor_ : textColor_).ToD2D();
                    if (!closeBrush_) rt->CreateSolidColorBrush(gc, closeBrush_.GetAddressOf());
                    else closeBrush_->SetColor(gc);
                    float cx = (cb.left + cb.right) * 0.5f, cy = (cb.top + cb.bottom) * 0.5f;
                    float e = closeBox_ * 0.26f;
                    if (closeBrush_) {
                        rt->DrawLine(D2D1::Point2F(cx - e, cy - e), D2D1::Point2F(cx + e, cy + e), closeBrush_.Get(), 1.3f);
                        rt->DrawLine(D2D1::Point2F(cx + e, cy - e), D2D1::Point2F(cx - e, cy + e), closeBrush_.Get(), 1.3f);
                    }
                }
            }

            // 溢出滚动按钮（仅在溢出时）
            if (overflow_) {
                auto drawBtn = [&](const D2D1_RECT_F& r, bool left, bool hot) {
                    D2D1_RECT_F rr = D2D1::RectF(r.left + 2.0f, r.top + 3.0f, r.right - 2.0f, r.bottom - 3.0f);
                    float rad = min(rr.right - rr.left, rr.bottom - rr.top) * 0.4f;
                    StyleSnapshot overflowDefaults;
                    overflowDefaults.values[StyleTokens::BackgroundFillHover] =
                        StyleFill::Solid(Color(hoverColor_.r, hoverColor_.g, hoverColor_.b,
                            hot ? 0.16f : 0.06f));
                    overflowDefaults.values[StyleTokens::TextColor] = selectedTextColor_;
                    overflowDefaults.values[StyleTokens::CornerRadius] =
                        StyleCorners(rad);
                    overflowDefaults.values[StyleTokens::Opacity] = 1.0f;
                    StyleSnapshot overflowStyle = ResolveElementStyle(
                        this, L"overflow", hot ? StyleState::Hover : StyleState::Normal,
                        overflowDefaults);
                    PaintStyleFill(rt,
                        Rect(rr.left, rr.top, rr.right - rr.left, rr.bottom - rr.top),
                        StyleCorners(rad),
                        overflowStyle.GetFill(StyleTokens::BackgroundFillHover,
                            StyleFill::Solid(Color(hoverColor_.r, hoverColor_.g,
                                hoverColor_.b, hot ? 0.16f : 0.06f))),
                        overflowStyle.GetFloat(StyleTokens::Opacity, 1.0f));
                    D2D1_COLOR_F lc = overflowStyle.GetColor(
                        StyleTokens::TextColor, selectedTextColor_).ToD2D();
                    if (!textBrush_) rt->CreateSolidColorBrush(lc, textBrush_.GetAddressOf());
                    else textBrush_->SetColor(lc);
                    float cx = (r.left + r.right) * 0.5f, cy = (r.top + r.bottom) * 0.5f, e = 4.0f;
                    if (textBrush_) {
                        if (left) {
                            rt->DrawLine(D2D1::Point2F(cx + e * 0.5f, cy - e), D2D1::Point2F(cx - e * 0.5f, cy), textBrush_.Get(), 1.6f);
                            rt->DrawLine(D2D1::Point2F(cx - e * 0.5f, cy), D2D1::Point2F(cx + e * 0.5f, cy + e), textBrush_.Get(), 1.6f);
                        }
                        else {
                            rt->DrawLine(D2D1::Point2F(cx - e * 0.5f, cy - e), D2D1::Point2F(cx + e * 0.5f, cy), textBrush_.Get(), 1.6f);
                            rt->DrawLine(D2D1::Point2F(cx + e * 0.5f, cy), D2D1::Point2F(cx - e * 0.5f, cy + e), textBrush_.Get(), 1.6f);
                        }
                    }
                };
                if (showLeftBtn_) drawBtn(overflowLeftRect_, true, hoverOverflow_ == -1);
                if (showRightBtn_) drawBtn(overflowRightRect_, false, hoverOverflow_ == 1);
            }

            // 页签条底部横向滚动条由 hBar_（ScrollBar 子类）自绘，这里不再手绘

            // 底部边框线
            const Color separatorColor = stripStyle.GetColor(
                StyleTokens::BorderColor, borderColor_);
            if (!borderBrush_) rt->CreateSolidColorBrush(separatorColor.ToD2D(), borderBrush_.GetAddressOf());
            else borderBrush_->SetColor(separatorColor.ToD2D());
            if (borderBrush_)
                rt->DrawLine(D2D1::Point2F(arrangedRect_.x, arrangedRect_.y + tabHeight_ - 0.5f),
                    D2D1::Point2F(arrangedRect_.x + arrangedRect_.width, arrangedRect_.y + tabHeight_ - 0.5f), borderBrush_.Get(), 1.0f);

            // 选中指示器（贴底、圆角）
            if (indicatorW_ > 0.5f && indicatorHeight_ > 0.0f) {
                StyleSnapshot indicatorDefaults;
                indicatorDefaults.values[StyleTokens::IndicatorFill] = indicatorColor_;
                StyleSnapshot indicatorStyle = ResolveElementStyle(
                    this, L"indicator", StyleState::Selected,
                    indicatorDefaults, selectedIndex_, -1);
                const Color color = indicatorStyle.GetColor(
                    StyleTokens::IndicatorFill, indicatorColor_);
                if (!indicatorBrush_) rt->CreateSolidColorBrush(color.ToD2D(), indicatorBrush_.GetAddressOf());
                else indicatorBrush_->SetColor(color.ToD2D());
                D2D1_RECT_F ir = D2D1::RectF(indicatorX_, arrangedRect_.y + tabHeight_ - indicatorHeight_,
                    indicatorX_ + indicatorW_, arrangedRect_.y + tabHeight_);
                if (indicatorBrush_)
                    rt->FillRoundedRectangle(D2D1::RoundedRect(ir, indicatorHeight_ * 0.5f, indicatorHeight_ * 0.5f), indicatorBrush_.Get());
            }
            rt->PopAxisAlignedClip();

            // 整体边框（可关；圆角跟 cornerRadius_）
            if (borderVisible_ && borderWidth_ > 0.0f) {
                StyleSnapshot rootDefaults;
                rootDefaults.values[StyleTokens::BorderColor] = borderColor_;
                rootDefaults.values[StyleTokens::BorderWidth] = borderWidth_;
                rootDefaults.values[StyleTokens::CornerRadius] = StyleCorners(cr);
                StyleSnapshot rootStyle = ResolveElementStyle(
                    this, L"root", GetStyleState(), rootDefaults);
                StrokeStyleBorder(rt, arrangedRect_,
                    rootStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(cr)),
                    rootStyle.GetColor(StyleTokens::BorderColor, borderColor_),
                    rootStyle.GetFloat(StyleTokens::BorderWidth, borderWidth_));
            }
        }

        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            if (contentHost_) childrenView_.push_back(contentHost_.get());
            if (hBar_) childrenView_.push_back(hBar_.get());
            // 注意：页签 Label 在 Draw 里内联绘制（`tabs_[i].label->Draw`），不走合成通道，
            // 因此给页签 Label 用 Label::AddChild 挂的子元素不会被合成/递归绘制（页签 Label 只画它自己）。
            // 需要复杂页签内容时：用 SetTabLabel 传入自定义 Label，在其 Draw/OnPaint 里自绘。
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }

        void AttachWindowRecursive(Window* w) override {
            windowId_ = WindowIdOf(w);
            if (contentHost_) contentHost_->AttachWindowRecursive(w);
            if (hBar_) hBar_->AttachWindowRecursive(w);
            for (auto& t : tabs_) if (t.label) t.label->AttachWindowRecursive(w);
        }

        void ReleaseDeviceResources() override {
            for (auto& t : tabs_) if (t.label) t.label->ReleaseDeviceResources();
            UIElement::ReleaseDeviceResources();
        }

        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            if (hBar_ && hBar_->IsVisible()) { if (UIElement* h = hBar_->HitTest(x, y)) return h; }   // 底部滚动条优先（否则点不到）
            if (contentRect_.Contains(x, y) && contentHost_) {
                if (UIElement* h = contentHost_->HitTest(x, y)) return h;
            }
            return this;
        }

        // ---------- 输入 ----------
        void OnMouseEnter() override { pointerInStrip_ = true; }

        void OnMouseMove(float x, float y) override {
            pointerInStrip_ = true;
            int ov = 0;
            if (overflow_) {
                if (showLeftBtn_ && x >= overflowLeftRect_.left && x < overflowLeftRect_.right && y >= overflowLeftRect_.top && y < overflowLeftRect_.bottom) ov = -1;
                else if (showRightBtn_ && x >= overflowRightRect_.left && x < overflowRightRect_.right && y >= overflowRightRect_.top && y < overflowRightRect_.bottom) ov = +1;
            }
            int idx = (ov != 0) ? -1 : TabIndexAt(x, y);
            int closeIdx = -1;
            if (idx >= 0 && tabs_[idx].closable && PointInCloseBox(idx, x, y)) closeIdx = idx;
            if (idx != hoverIndex_ || closeIdx != closeHoverIndex_ || ov != hoverOverflow_) {
                RequestTabDamage(hoverIndex_);
                RequestTabDamage(idx);
                RequestOverflowDamage(hoverOverflow_);
                RequestOverflowDamage(ov);
                hoverIndex_ = idx; closeHoverIndex_ = closeIdx; hoverOverflow_ = ov;
            }
        }
        void OnMouseLeave() override {
            pointerInStrip_ = false;
            if (hoverIndex_ != -1 || closeHoverIndex_ != -1 || hoverOverflow_ != 0 || hoverScrollThumb_) {
                RequestTabDamage(hoverIndex_);
                RequestOverflowDamage(hoverOverflow_);
                if (hoverScrollThumb_) RequestStripDamage();
                hoverIndex_ = -1; closeHoverIndex_ = -1; hoverOverflow_ = 0; hoverScrollThumb_ = false;
            }
        }
        void OnMouseDown(float x, float y) override {
            if (!arrangedRect_.Contains(x, y)) return;
            // 底部横向滚动条由 hBar_ 自己处理（它是子元素，会先命中）
            if (showLeftBtn_ && x >= overflowLeftRect_.left && x < overflowLeftRect_.right && y >= overflowLeftRect_.top && y < overflowLeftRect_.bottom) { ScrollStripBy(-arrangedRect_.width * 0.6f); return; }
            if (showRightBtn_ && x >= overflowRightRect_.left && x < overflowRightRect_.right && y >= overflowRightRect_.top && y < overflowRightRect_.bottom) { ScrollStripBy(+arrangedRect_.width * 0.6f); return; }
            int idx = TabIndexAt(x, y);
            if (idx < 0) return;
            if (tabs_[idx].closable && PointInCloseBox(idx, x, y)) { TabCloseRequested(idx); return; }
            SetSelectedIndex(idx);
        }
        bool OnMouseWheel(float deltaX, float deltaY) override {
            (void)deltaX;
            // 只在"页签条"上滚动页签；在内容区滚动应交给外层滚动容器。
            // 注意 deltaY 是"格数"(±1)，要乘每格像素数，否则一格格挪动几乎不动。
            if (!overflow_ || !pointerInStrip_) return false;
            float before = stripScrollTarget_;
            ScrollStripBy(-deltaY * scrollWheelStep_);
            return stripScrollTarget_ != before;   // ScrollStripBy 改的是"目标值"，要和它比才判断得出"是否消费"
        }
        void OnKeyDown(WPARAM key, LPARAM) override {
            int n = (int)tabs_.size();
            if (n == 0) return;
            switch (key) {
            case VK_LEFT:   SetSelectedIndex((selectedIndex_ - 1 + n) % n); break;
            case VK_RIGHT:  SetSelectedIndex((selectedIndex_ + 1) % n); break;
            case VK_HOME:   SetSelectedIndex(0); break;
            case VK_END:    SetSelectedIndex(n - 1); break;
            case VK_DELETE: if (selectedIndex_ >= 0 && tabs_[selectedIndex_].closable) TabCloseRequested(selectedIndex_); break;
            default: break;
            }
        }

        // ---------- 动画 ----------
        void UpdateAnimation(float deltaTime) override {
            // 页签条滚动 / 页签移动中：指示器直接贴住目标（避免滞后、停下后对不齐）
            bool moving = fabs(stripScroll_ - stripScrollTarget_) > 0.5f;
            for (int i = 0; !moving && i < (int)tabs_.size() && i < (int)tabTargetX_.size(); ++i)
                if (fabs(tabs_[i].x - tabTargetX_[i]) > 0.5f) moving = true;
            if (moving) {
                if (indicatorX_ != targetIndicatorX_ || indicatorW_ != targetIndicatorW_) {
                    indicatorX_ = targetIndicatorX_; indicatorW_ = targetIndicatorW_;
                    RequestStripDamage();
                }
            }
            else if (indicatorX_ != targetIndicatorX_ || indicatorW_ != targetIndicatorW_) {
                float t = clamp(indicatorSpeed_ * deltaTime, 0.0f, 1.0f);
                indicatorX_ += (targetIndicatorX_ - indicatorX_) * t;
                indicatorW_ += (targetIndicatorW_ - indicatorW_) * t;
                if (fabs(indicatorX_ - targetIndicatorX_) < 0.5f) indicatorX_ = targetIndicatorX_;
                if (fabs(indicatorW_ - targetIndicatorW_) < 0.5f) indicatorW_ = targetIndicatorW_;
                RequestStripDamage();
            }
            float ht = (hoverIndex_ >= 0) ? 1.0f : 0.0f;
            if (hoverProgress_ != ht) {
                float s = clamp(hoverSpeed_ * deltaTime, 0.0f, 1.0f);
                hoverProgress_ += (ht - hoverProgress_) * s;
                if (fabs(hoverProgress_ - ht) < 0.01f) hoverProgress_ = ht;
                RequestTabDamage(hoverIndex_);
            }
            // 页签条平滑滚动（点滚动条 / 按钮 / 滚轮）
            {
                float mx = max(0.0f, stripTotalWidth_ - arrangedRect_.width);
                stripScrollTarget_ = clamp(stripScrollTarget_, 0.0f, mx);
                if (fabs(stripScroll_ - stripScrollTarget_) > 0.5f) {
                    stripScroll_ += (stripScrollTarget_ - stripScroll_) * min(1.0f, scrollAnimSpeed_ * deltaTime);
                    if (fabs(stripScroll_ - stripScrollTarget_) < 0.5f) stripScroll_ = stripScrollTarget_;
                    stripDirty_ = true; InvalidateLayout(); RequestStripDamage();
                }
            }
            // 页签平滑移动（关闭/增删时后续页签滑过来）
            for (int i = 0; i < (int)tabs_.size() && i < (int)tabTargetX_.size(); ++i) {
                float tx = tabTargetX_[i];
                if (tabs_[i].x != tx) {
                    tabs_[i].x += (tx - tabs_[i].x) * min(1.0f, tabMoveSpeed_ * deltaTime);
                    if (fabs(tabs_[i].x - tx) < 0.5f) tabs_[i].x = tx;
                    RequestStripDamage();
                }
            }
            if (hBar_) hBar_->TickAnimation(deltaTime);
            ArrangeTabLabels();   // 页签位置在动画中变化；标签布局放更新阶段，不放在 Draw
            if (contentHost_) contentHost_->TickAnimation(deltaTime);
        }
        bool HasActiveAnimation() const override {
            if (fabs(indicatorX_ - targetIndicatorX_) > 0.1f || fabs(indicatorW_ - targetIndicatorW_) > 0.1f) return true;
            if (hoverProgress_ > 0.001f && hoverProgress_ < 0.999f) return true;
            if (fabs(stripScroll_ - stripScrollTarget_) > 0.5f) return true;
            for (int i = 0; i < (int)tabs_.size() && i < (int)tabTargetX_.size(); ++i)
                if (fabs(tabs_[i].x - tabTargetX_[i]) > 0.5f) return true;
            if (contentHost_ && contentHost_->IsAnimationTickEligible() && contentHost_->HasActiveAnimation()) return true;
            return false;
        }

    private:
        void MeasureTabWidths() {
            tabTextWidths_.assign(tabs_.size(), 0.0f);
            for (int i = 0; i < (int)tabs_.size(); ++i) {
                if (tabs_[i].label)
                    tabTextWidths_[i] = tabs_[i].label->Measure(Size(FLT_MAX, 10000.0f)).width;
            }
        }
        float TabWidth(int i) const {
            float textW = (i >= 0 && i < (int)tabTextWidths_.size()) ? tabTextWidths_[i] : 0.0f;
            float w = textW + tabTextPad_ * 2.0f;
            if (i >= 0 && i < (int)tabs_.size() && tabs_[i].closable) w += closeBox_ + 6.0f;
            return max(w, tabMinWidth_);
        }
        void ArrangeTabLabels() {
            for (int i = 0; i < (int)tabs_.size(); ++i) {
                if (!tabs_[i].label) continue;
                D2D1_RECT_F r = TabRect(i);
                float innerW = (r.right - r.left) - tabTextPad_ * 2.0f;
                if (tabs_[i].closable) innerW -= (closeBox_ + 6.0f);
                if (innerW > 0.0f)
                    tabs_[i].label->Arrange(Rect((float)r.left + tabTextPad_, (float)r.top, innerW, tabHeight_));
            }
        }
        void LayoutStrip() {
            if (arrangedRect_.width <= 0.0f || arrangedRect_.height <= 0.0f) { tabWidths_.clear(); tabTargetX_.clear(); return; }
            int n = (int)tabs_.size();
            tabWidths_.resize(n);
            tabTargetX_.resize(n);
            float x = arrangedRect_.x - stripScroll_;
            for (int i = 0; i < n; ++i) {
                float w = TabWidth(i);
                tabWidths_[i] = w;
                tabTargetX_[i] = x;
                if (!tabs_[i].xInit) { tabs_[i].x = x; tabs_[i].xInit = true; }
                x += w;
            }
            stripTotalWidth_ = x - (arrangedRect_.x - stripScroll_);
            if (stopAtCap_) stripScroll_ = clamp(stripScroll_, 0.0f, max(0.0f, stripTotalWidth_ - arrangedRect_.width));

            if (selectedIndex_ >= 0 && selectedIndex_ < n) {
                targetIndicatorX_ = tabs_[selectedIndex_].x;
                targetIndicatorW_ = tabWidths_[selectedIndex_];
            }
            else { targetIndicatorX_ = 0.0f; targetIndicatorW_ = 0.0f; }
            if (indicatorInit_) { indicatorX_ = targetIndicatorX_; indicatorW_ = targetIndicatorW_; indicatorInit_ = false; }

            // 溢出 + 只在"还能往该方向滚"时才显示对应按钮
            overflow_ = (stripTotalWidth_ > arrangedRect_.width + 0.5f);
            float maxScroll = max(0.0f, stripTotalWidth_ - arrangedRect_.width);
            showLeftBtn_ = overflow_ && stripScroll_ > 0.5f;
            showRightBtn_ = overflow_ && stripScroll_ < maxScroll - 0.5f;
            overflowLeftRect_ = D2D1::RectF(arrangedRect_.x, arrangedRect_.y, arrangedRect_.x + overflowBtnW_, arrangedRect_.y + tabHeight_);
            overflowRightRect_ = D2D1::RectF(arrangedRect_.x + arrangedRect_.width - overflowBtnW_, arrangedRect_.y,
                arrangedRect_.x + arrangedRect_.width, arrangedRect_.y + tabHeight_);
            UpdateScrollBar(maxScroll);
        }
        void UpdateScrollBar(float maxScroll) {
            if (!hBar_) return;
            float th = max(2.0f, scrollBarThickness_);
            float trackX = arrangedRect_.x + (showLeftBtn_ ? overflowBtnW_ : 0.0f);
            float trackW = arrangedRect_.width - (showLeftBtn_ ? overflowBtnW_ : 0.0f) - (showRightBtn_ ? overflowBtnW_ : 0.0f);
            bool show = showScrollBar_ && overflow_ && maxScroll > 0.5f && trackW > 8.0f;
            hBar_->SetVisibleNoInvalidate(show);
            if (!show) return;
            hBar_->SetBarWidth(th);
            hBar_->SetRange(stripScroll_, maxScroll, arrangedRect_.width);
            // 收缩态细线底对齐落在 band 内；展开时向上盖过标签条下缘（不挤占内容）
            float band = max(1.5f, th * ScrollBar::ShrunkWidthRatio);
            hBar_->Arrange(Rect(trackX, arrangedRect_.y + tabHeight_ + band - th, trackW, th));
        }
        void ScrollStripBy(float d) {
            float maxScroll = max(0.0f, stripTotalWidth_ - arrangedRect_.width);
            float before = stripScrollTarget_;
            stripScrollTarget_ = clamp(stripScrollTarget_ + d, 0.0f, maxScroll);
            if (stripScrollTarget_ != before) { stripDirty_ = true; InvalidateLayout(); RequestRepaint(); }
        }
        // 由动画后的 x 现算矩形（关闭/增删时页签平滑移动）
        D2D1_RECT_F TabRect(int i) const {
            float xx = (i >= 0 && i < (int)tabs_.size()) ? tabs_[i].x : 0.0f;
            float w = (i >= 0 && i < (int)tabWidths_.size()) ? tabWidths_[i] : 0.0f;
            return D2D1::RectF(xx, arrangedRect_.y, xx + w, arrangedRect_.y + tabHeight_);
        }
        void RequestTabDamage(int index) {
            if (index < 0 || index >= (int)tabs_.size()) return;
            const D2D1_RECT_F r = TabRect(index);
            if (r.right > r.left)
                RequestRepaint(Rect(r.left - 1.0f, r.top - 1.0f,
                    r.right - r.left + 2.0f, r.bottom - r.top + 2.0f));
        }
        void RequestOverflowDamage(int which) {
            if (which == 0) return;
            const D2D1_RECT_F& r = which < 0 ? overflowLeftRect_ : overflowRightRect_;
            if (r.right > r.left && r.bottom > r.top)
                RequestRepaint(Rect(r.left, r.top, r.right - r.left, r.bottom - r.top));
        }
        void RequestStripDamage() {
            if (arrangedRect_.width <= 0.0f || tabHeight_ <= 0.0f) return;
            RequestRepaint(Rect(arrangedRect_.x, arrangedRect_.y,
                arrangedRect_.width, tabHeight_ + 2.0f));
        }
        int TabIndexAt(float x, float y) const {
            if (y < arrangedRect_.y || y >= arrangedRect_.y + tabHeight_) return -1;
            for (int i = 0; i < (int)tabs_.size(); ++i) {
                D2D1_RECT_F r = TabRect(i);
                if (x >= r.left && x < r.right) return i;
            }
            return -1;
        }
        D2D1_RECT_F CloseBoxRect(int i) const {
            D2D1_RECT_F tr = TabRect(i);
            float right = tr.right - tabTextPad_;
            float cy = (tr.top + tr.bottom) * 0.5f;
            return D2D1::RectF(right - closeBox_, cy - closeBox_ * 0.5f, right, cy + closeBox_ * 0.5f);
        }
        bool PointInCloseBox(int i, float x, float y) const {
            if (i < 0 || i >= (int)tabs_.size()) return false;
            D2D1_RECT_F cb = CloseBoxRect(i);
            return x >= cb.left && x < cb.right && y >= cb.top && y < cb.bottom;
        }

        std::vector<Tab> tabs_;
        std::shared_ptr<PageHost> contentHost_;   // 内容托管（复用 PageHost 过渡动画）
        std::shared_ptr<ScrollBar> hBar_;         // 底部横向滚动条（复用 ScrollBar 子类）
        int selectedIndex_ = -1;
        Rect contentRect_{};
        std::vector<float> tabTextWidths_;
        std::vector<float> tabWidths_;
        std::vector<float> tabTargetX_;
        float stripTotalWidth_ = 0.0f, stripScroll_ = 0.0f, stripScrollTarget_ = 0.0f;
        bool stopAtCap_ = true;
        float scrollAnimSpeed_ = 16.0f;

        // 样式值
        float tabHeight_ = DefaultTabHeight;
        float tabMinWidth_ = DefaultTabMinWidth;
        float tabTextPad_ = DefaultTabTextPad;
        float indicatorHeight_ = DefaultIndicatorHeight;
        float closeBox_ = DefaultCloseBox;
        Color backgroundColor_ = DefaultBackgroundColor;
        Color contentColor_ = DefaultContentColor;
        Color textColor_ = DefaultTextColor;
        Color selectedTextColor_ = DefaultSelectedTextColor;
        Color hoverColor_ = DefaultHoverColor;
        Color indicatorColor_ = DefaultIndicatorColor;
        Color borderColor_ = DefaultBorderColor;
        Color selectedTabColor_ = DefaultSelectedTabColor;   // 选中页签浅蓝底
        float tabMoveSpeed_ = 12.0f;                          // 页签移动动画速度
        // 关闭按钮配色：常态浅底，悬停变深底 + 图标转白
        Color closeBgColor_ = Color(0, 0, 0, 0.06f);
        Color closeHoverColor_ = Color(0, 0, 0, 0.30f);
        Color closeHoverGlyphColor_ = Color(1, 1, 1, 1);
        float cornerRadius_ = 8.0f;      // 整体圆角
        bool  borderVisible_ = true;     // 整体边框（可 SetBorder(false) 取消）
        float borderWidth_ = 1.0f;
        bool  autoTransition_ = true;    // 切换方向自动跟索引左右

        // 交互 / 动画
        int hoverIndex_ = -1, closeHoverIndex_ = -1;
        bool stripDirty_ = true;
        float hoverProgress_ = 0.0f, hoverSpeed_ = 14.0f;
        float indicatorX_ = 0.0f, indicatorW_ = 0.0f;
        float targetIndicatorX_ = 0.0f, targetIndicatorW_ = 0.0f;
        float indicatorSpeed_ = 16.0f;
        bool indicatorInit_ = true;
        // 溢出滚动按钮
        float overflowBtnW_ = 22.0f;
        bool overflow_ = false;
        bool showLeftBtn_ = false, showRightBtn_ = false;
        int hoverOverflow_ = 0;   // 0=无, -1=左, +1=右
        D2D1_RECT_F overflowLeftRect_ = D2D1::RectF(0, 0, 0, 0);
        D2D1_RECT_F overflowRightRect_ = D2D1::RectF(0, 0, 0, 0);
        // 页签条底部横向滚动条
        float scrollBarThickness_ = DefaultScrollBarThickness;
        float scrollWheelStep_ = DefaultScrollWheelStep;
        bool  showScrollBar_ = true;
        Color scrollThumbColor_ = Color(0, 0, 0, 0.35f);
        Color scrollThumbHoverColor_ = Color(0, 0, 0, 0.55f);
        D2D1_RECT_F scrollTrackRect_ = D2D1::RectF(0, 0, 0, 0);
        D2D1_RECT_F scrollThumbRect_ = D2D1::RectF(0, 0, 0, 0);
        bool  scrollDragging_ = false, hoverScrollThumb_ = false;
        float scrollDragGrab_ = 0.0f;
        bool  pointerInStrip_ = false;   // 鼠标是否在页签条上（决定滚轮是否归 tab）

        ComPtr<ID2D1SolidColorBrush> bgBrush_, contentBrush_, textBrush_, hoverBrush_, indicatorBrush_, borderBrush_, closeBrush_, closeBtnBrush_, selBrush_, scroll2Brush_;
    };

    // ============================================================================
    // ProgressRing：环形进度（确定值弧 / 不确定值旋转）
    // ============================================================================
    class ProgressRing : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"ProgressRing"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (indeterminate_) state |= StyleState::Indeterminate;
            return state;
        }
        inline static float DefaultSize = 40.0f;
        inline static float DefaultThickness = 4.0f;
        inline static float DefaultAnimationSpeed = 1.0f;
        inline static Color DefaultColor = Color(0.0f, 0.47f, 0.84f, 1.0f);
        inline static Color DefaultTrackColor = Color(0, 0, 0, 0.10f);

        ProgressRing() { size_ = DefaultSize; thickness_ = DefaultThickness; color_ = DefaultColor; trackColor_ = DefaultTrackColor; }
        explicit ProgressRing(float size) : ProgressRing() { size_ = size; }

        void SetValue(float v) { v = clamp(v, 0.0f, 1.0f); if (v != value_) { value_ = v; RequestRepaint(); } }
        float GetValue() const { return value_; }
        void SetIndeterminate(bool on) { if (on != indeterminate_) { indeterminate_ = on; RequestRepaint(); } }
        bool IsIndeterminate() const { return indeterminate_; }
        float DebugIndeterminateT() const { return indT_; }
        unsigned long long DebugArcGeometryCreations() const { return arcGeometryCreations_; }
        void SetColor(Color c) {
            color_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::IndicatorFill, c);
            RequestRepaint();
        }
        void SetTrackColor(Color c) {
            MarkUserColor(); trackColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TrackFill, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetThickness(float t) { thickness_ = max(1.0f, t); InvalidateLayout(); RequestRepaint(); }
        void SetSize(float s) { size_ = max(8.0f, s); InvalidateLayout(); RequestRepaint(); }
        void SetAnimationSpeed(float s) { animSpeed_ = max(0.1f, s); }

        bool UseCache() const override { return false; }   // 每帧都变 → 缓存只会白重建一遍，反而更耗

        Size MeasureOverride(const Size&) override { return Size(size_, size_); }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_ || !rt) return;
            if (!(std::isfinite(arrangedRect_.x) && std::isfinite(arrangedRect_.y) &&
                  std::isfinite(arrangedRect_.width) && std::isfinite(arrangedRect_.height))) return;   // NaN/Inf 守卫
            float s = min(arrangedRect_.width, arrangedRect_.height);
            if (s <= 1.0f) s = size_;
            float th = min(thickness_, s * 0.5f);
            float cx = arrangedRect_.x + arrangedRect_.width * 0.5f;
            float cy = arrangedRect_.y + arrangedRect_.height * 0.5f;
            float r = (s - th) * 0.5f;
            if (r <= 0.5f) return;
            ID2D1StrokeStyle* ss = RoundStroke(rt);
            StyleSnapshot defaults;
            defaults.values[StyleTokens::IndicatorFill] = color_;
            defaults.values[StyleTokens::TrackFill] = StyleFill::Solid(trackColor_);
            StyleSnapshot style = ResolveElementStyle(
                this, L"indicator", GetStyleState(), defaults);
            const StyleFill indicatorFill = GetStyleFillOrSolid(
                style, StyleTokens::IndicatorFill, color_);
            StyleFill trackFill = style.GetFill(
                StyleTokens::TrackFill, StyleFill::Solid(trackColor_));
            const Color trackColor = trackFill.kind == StyleFill::Kind::Solid
                ? trackFill.color
                : trackColor_;
            if (indicatorFill.kind == StyleFill::Kind::Solid) {
                if (!solidBrush_) rt->CreateSolidColorBrush(
                    indicatorFill.color.ToD2D(), solidBrush_.GetAddressOf());
                else solidBrush_->SetColor(indicatorFill.color.ToD2D());
                brush_ = solidBrush_;
            }
            else {
                brush_ = CreateFillBrush(rt,
                    Rect(cx - r, cy - r, r * 2.0f, r * 2.0f), indicatorFill);
            }
            if (!indeterminate_) {
                if (displayValue_ < 0.999f && trackColor.a > 0.0f) {
                    if (!trackBrush_) rt->CreateSolidColorBrush(trackColor.ToD2D(), trackBrush_.GetAddressOf());
                    else trackBrush_->SetColor(trackColor.ToD2D());
                    if (trackBrush_) DrawArc(rt, cx, cy, r, 0.0f, 359.9f, th, trackBrush_.Get(), ss);
                }
                if (displayValue_ > 0.001f && brush_) DrawArc(rt, cx, cy, r, -90.0f, 360.0f * displayValue_, th, brush_.Get(), ss);
            }
            else if (brush_) {
                // 头部每周期整整 2 圈（720°=360°×2）：indT_ 回绕时 head 720°→0° 视觉连续，不跳（540° 会跳 180°）。
                // 扫角 20°↔240° 呼吸：最大变化速率 ≈110·2π≈691°/周期 < 720°/周期 → 尾端 (head-sweep) 始终向前，不倒走。
                float head = indT_ * 720.0f;
                float sweep = 130.0f - 70.0f * cosf(2.0f * 3.14159265f * indT_);   // 60°↔200°；速率峰值≈440°/周期 → 尾端最低速≈280°/周期（不再明显卡顿）
                DrawArc(rt, cx, cy, r, head - sweep, sweep, th, brush_.Get(), ss);
            }
        }
        void UpdateAnimation(float dt) override {
            if (!IsAnimationTickEligible()) return;
            if (indeterminate_) {
                indT_ += dt * animSpeed_ / indPeriod_;
                while (indT_ >= 1.0f) indT_ -= 1.0f;
                RequestRepaint();
                return;
            }
            if (fabs(displayValue_ - value_) > 0.001f) {   // 值变化走缓动
                displayValue_ += (value_ - displayValue_) * min(1.0f, animSpeed_ * 8.0f * dt);
                if (fabs(displayValue_ - value_) < 0.001f) displayValue_ = value_;
                RequestRepaint();
            }
        }
        bool HasActiveAnimation() const override {
            if (!IsAnimationTickEligible()) return false;
            if (indeterminate_) return true;
            return fabs(displayValue_ - value_) > 0.001f;
        }
        void ReleaseDeviceResources() override {
            brush_.Reset(); solidBrush_.Reset(); trackBrush_.Reset();
            arcGeometryCache_.clear(); arcGeometryRadius_ = -1.0f;
            UIElement::ReleaseDeviceResources();
        }

    private:
        static ID2D1StrokeStyle* RoundStroke(ID2D1RenderTarget* rt) {
            static ComPtr<ID2D1StrokeStyle> ss;
            if (!ss && rt) {
                ComPtr<ID2D1Factory> f; rt->GetFactory(&f);
                if (f) f->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                    D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND), nullptr, 0, &ss);
            }
            return ss.Get();
        }
        void DrawArc(ID2D1RenderTarget* rt, float cx, float cy, float r, float startDeg, float sweepDeg,
            float thickness, ID2D1Brush* brush, ID2D1StrokeStyle* ss) {
            // ID2D1PathGeometry 是不可变的，不能重复 Open；按 1° 弧长桶缓存并用旋转矩阵
            // 复用几何，避免永动进度环每帧分配 PathGeometry/Sink，同时端点误差 < 0.2 DIP@r=18。
            sweepDeg = clamp(sweepDeg, -359.0f, 359.0f);
            const int sweepBucket = (int)std::lround(sweepDeg);
            if (sweepBucket == 0) return;
            if (fabs(r - arcGeometryRadius_) > 0.01f) {
                arcGeometryCache_.clear();
                arcGeometryRadius_ = r;
            }
            const float kPi = 3.14159265358979f;
            auto it = arcGeometryCache_.find(sweepBucket);
            if (it == arcGeometryCache_.end()) {
                const float sweep = (float)sweepBucket;
                const float a1 = sweep * kPi / 180.0f;
                const D2D1_POINT_2F p0 = D2D1::Point2F(r, 0.0f);
                const D2D1_POINT_2F p1 = D2D1::Point2F(r * cosf(a1), r * sinf(a1));
                ComPtr<ID2D1Factory> f; rt->GetFactory(&f);
                ComPtr<ID2D1PathGeometry> path;
                ComPtr<ID2D1GeometrySink> sink;
                if (!f || FAILED(f->CreatePathGeometry(&path)) || !path ||
                    FAILED(path->Open(&sink)) || !sink) {
                    return;
                }
                sink->BeginFigure(p0, D2D1_FIGURE_BEGIN_HOLLOW);
                D2D1_ARC_SEGMENT arc;
                arc.point = p1;
                arc.size = D2D1::SizeF(r, r);
                arc.rotationAngle = 0.0f;
                arc.sweepDirection = (sweep >= 0.0f)
                    ? D2D1_SWEEP_DIRECTION_CLOCKWISE
                    : D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE;
                arc.arcSize = (fabs(sweep) > 180.0f) ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL;
                sink->AddArc(arc);
                sink->EndFigure(D2D1_FIGURE_END_OPEN);
                sink->Close();
                sink.Reset();
                it = arcGeometryCache_.emplace(sweepBucket, std::move(path)).first;
                ++arcGeometryCreations_;
            }
            D2D1::Matrix3x2F oldTransform;
            rt->GetTransform(&oldTransform);
            const D2D1::Matrix3x2F localTransform =
                D2D1::Matrix3x2F::Rotation(startDeg) * D2D1::Matrix3x2F::Translation(cx, cy);
            rt->SetTransform(oldTransform * localTransform);
            rt->DrawGeometry(it->second.Get(), brush, thickness, ss);
            rt->SetTransform(oldTransform);
        }
        static ComPtr<ID2D1Brush> CreateFillBrush(
            ID2D1RenderTarget* rt, const Rect& bounds, const StyleFill& fill) {
            ComPtr<ID2D1Brush> result;
            if (!rt || fill.kind == StyleFill::Kind::None ||
                fill.kind == StyleFill::Kind::Inherit) return result;
            if (fill.kind == StyleFill::Kind::Solid) {
                ComPtr<ID2D1SolidColorBrush> solid;
                rt->CreateSolidColorBrush(fill.color.ToD2D(), &solid);
                result = solid;
                return result;
            }
            if (fill.stops.size() < 2) return result;
            std::vector<D2D1_GRADIENT_STOP> stops;
            stops.reserve(fill.stops.size());
            for (const auto& stop : fill.stops)
                stops.push_back({ stop.offset, stop.color.ToD2D() });
            ComPtr<ID2D1GradientStopCollection> collection;
            if (FAILED(rt->CreateGradientStopCollection(
                stops.data(), (UINT32)stops.size(), &collection)) || !collection)
                return result;
            D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES properties{};
            properties.startPoint = D2D1::Point2F(
                bounds.x + bounds.width * fill.startX,
                bounds.y + bounds.height * fill.startY);
            properties.endPoint = D2D1::Point2F(
                bounds.x + bounds.width * fill.endX,
                bounds.y + bounds.height * fill.endY);
            ComPtr<ID2D1LinearGradientBrush> gradient;
            if (SUCCEEDED(rt->CreateLinearGradientBrush(
                properties, collection.Get(), &gradient)) && gradient)
                result = gradient;
            return result;
        }

        float size_ = DefaultSize, thickness_ = DefaultThickness;
        float value_ = 0.0f, displayValue_ = 0.0f, indT_ = 0.0f, indPeriod_ = 1.8f, animSpeed_ = DefaultAnimationSpeed;
        bool indeterminate_ = false;
        Color color_, trackColor_;
        ComPtr<ID2D1Brush> brush_;
        ComPtr<ID2D1SolidColorBrush> solidBrush_;
        ComPtr<ID2D1SolidColorBrush> trackBrush_;
        std::unordered_map<int, ComPtr<ID2D1PathGeometry>> arcGeometryCache_;
        float arcGeometryRadius_ = -1.0f;
        unsigned long long arcGeometryCreations_ = 0;
    };

    // ============================================================================
    // NumberBox / Spinner：数字输入（只接受数字；范围 / 步进 / 滚轮 / 上下按钮）
    // ============================================================================
    class NumberBox : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Edit; }
        std::wstring_view GetStyleControlType() const override { return L"NumberBox"; }
        inline static float DefaultSpinWidth = 22.0f;
        inline static float DefaultHeight = 32.0f;
        inline static Color DefaultSpinBgColor = Color(0, 0, 0, 0.04f);
        inline static Color DefaultArrowColor = Color(0.30f, 0.30f, 0.30f, 1.0f);
        inline static Color DefaultAccentColor = Color(0.0f, 0.47f, 0.84f, 1.0f);

        ZSignal<double> ValueChanged;
        ZSignal<const std::wstring&> TextChanged;   // 每次文本变化（可做实时校验/错误态）

        NumberBox(double value = 0.0) {
            value_ = std::isfinite(value) ? Clamp(value) : 0.0;
            height_ = DefaultHeight;
            spinBgColor_ = DefaultSpinBgColor; arrowColor_ = DefaultArrowColor; accentColor_ = DefaultAccentColor;
            default_ = value_;
            text_ = std::make_shared<TextBox>();
            text_->SetParent(this);
            text_->SetImeEnabled(false);   // 数字框不弹输入法
            text_->SetInputFilter([](wchar_t c) {
                return (c >= L'0' && c <= L'9') || c == L'.' || c == L'-' || c == L'+';
            });
            Connect(text_->TextChanged, [this](const std::wstring& s) {
                if (updating_) return;                        // 程序性同步不触发校验
                edited_ = true;
                text_->SetError(!ValidInput(s));
                InvalidateLayout();   // 重置按钮显隐会改变按钮区宽度 → 叠加层需重排
                RequestRepaint();
                TextChanged(s);
            });
            Connect(text_->ReturnPressed, [this]() { CommitText(); });
            Connect(text_->Blurred, [this]() { CommitText(); });
            Connect(text_->KeyDown, [this](WPARAM key, LPARAM) {
                if (!CanEditValue()) return;
                if (key == VK_UP) StepUp();
                else if (key == VK_DOWN) StepDown();
                else if (key == VK_ESCAPE && edited_) SyncText();
            });
            SyncText();
            upBtn_ = std::make_shared<SpinButton>(); upBtn_->owner = this; upBtn_->kind = SpinButton::Kind::Up; upBtn_->SetParent(this);
            downBtn_ = std::make_shared<SpinButton>(); downBtn_->owner = this; downBtn_->kind = SpinButton::Kind::Down; downBtn_->SetParent(this);
            clearBtn_ = std::make_shared<SpinButton>(); clearBtn_->owner = this; clearBtn_->kind = SpinButton::Kind::Clear; clearBtn_->SetParent(this);
            clearBtn_->SetVisibleNoInvalidate(false);
        }
        ~NumberBox() override {
            if (text_ && text_->GetParent() == this) text_->SetParent(nullptr);
            if (clearBtn_ && clearBtn_->GetParent() == this) clearBtn_->SetParent(nullptr);
            if (upBtn_ && upBtn_->GetParent() == this) upBtn_->SetParent(nullptr);
            if (downBtn_ && downBtn_->GetParent() == this) downBtn_->SetParent(nullptr);
        }

        std::shared_ptr<TextBox> GetTextBox() const { return text_; }
        void SetReadOnly(bool readOnly) { if (text_) text_->SetReadOnly(readOnly); }
        bool IsReadOnly() const { return text_ && text_->IsReadOnly(); }

        // 三个独立的小按钮（清除 / 上 / 下）：各自用框架的 OnMouseEnter/Leave 管悬停，最稳
        struct SpinButton : public UIElement {
            SpinButton() { SetPointerCursors(LoadCursor(nullptr, IDC_HAND), LoadCursor(nullptr, IDC_HAND), nullptr); }
            enum class Kind { Clear, Up, Down };
            NumberBox* owner = nullptr;
            Kind kind = Kind::Up;
            StyleState GetStyleState() const override {
                StyleState state = UIElement::GetStyleState();
                if (hover_ || hoverProg_ > 0.001f) state |= StyleState::Hover;
                if (pressed_) state |= StyleState::Pressed;
                return state;
            }
            float DebugAnimationProgress() const override { return hoverProg_; }
            Size MeasureOverride(const Size&) override { return Size(0, 0); }
            void Draw(ID2D1RenderTarget* rt) override {
                if (owner) owner->DrawSpinButton(rt, arrangedRect_, kind, hoverProg_, GetStyleState());
            }
            UIElement* HitTest(float x, float y) override { return (visible_ && arrangedRect_.Contains(x, y)) ? this : nullptr; }
            void OnMouseEnter() override { hover_ = true; RequestRepaint(); }
            void OnMouseLeave() override { hover_ = false; pressed_ = false; RequestRepaint(); }
            void OnMouseDown(float, float) override { pressed_ = true; }
            // 松手即触发（只要按下过）。**不再**用 arrangedRect_.Contains 二次判定 ——
            //   点“清除×”时按下会使输入框失焦并 CommitText，可能让 × 立刻隐藏、矩形归零，
            //   导致这里判定失败、ResetToDefault 不执行（错误态清不掉）。拖离取消由 OnMouseLeave 负责。
            void OnMouseUp(float, float) override { bool fire = pressed_; pressed_ = false; if (fire && owner) owner->OnSpinButton(kind); }
            void UpdateAnimation(float dt) override {
                float t = hover_ ? 1.0f : 0.0f;
                if (fabs(t - hoverProg_) > 0.001f) {
                    hoverProg_ += (t - hoverProg_) * min(1.0f, 14.0f * dt);
                    if (fabs(t - hoverProg_) < 0.001f) hoverProg_ = t;
                    RequestRepaint();
                }
            }
            bool HasActiveAnimation() const override { return hover_ ? hoverProg_ < 0.999f : hoverProg_ > 0.001f; }
        private:
            bool hover_ = false;
            bool pressed_ = false;
            float hoverProg_ = 0.0f;
        };

        void OnSpinButton(SpinButton::Kind kind) {
            if (!CanEditValue()) return;
            if (kind == SpinButton::Kind::Clear) ResetToDefault();
            else if (kind == SpinButton::Kind::Up) StepUp();
            else StepDown();
        }
        void DrawSpinButton(ID2D1RenderTarget* rt, const Rect& r, SpinButton::Kind kind,
                            float prog, StyleState state = StyleState::Normal) {
            if (!visible_ || !rt || r.width <= 0.5f) return;
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(spinBgColor_);
            defaults.values[StyleTokens::BackgroundFillHover] = StyleFill::Solid(hoverBgColor_);
            defaults.values[StyleTokens::TextColor] = arrowColor_;
            defaults.values[StyleTokens::TextColorSecondary] = clearHoverColor_;
            defaults.values[StyleTokens::IndicatorFill] = accentColor_;
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
            StyleSnapshot style = ResolveElementStyle(
                this, L"spin", state, defaults);
            if (prog > 0.01f) {
                PaintStyleFill(rt, r,
                    style.GetCorners(StyleTokens::CornerRadius, StyleCorners(4.0f)),
                    style.GetFill(StyleTokens::BackgroundFillHover,
                        StyleFill::Solid(hoverBgColor_)), prog);
            }
            // 用系统图标字体的字形（比手画线整齐、居中）
            unsigned short code; D2D1_COLOR_F c;
            const Color arrow = style.GetColor(StyleTokens::TextColor, arrowColor_);
            const Color accent = style.GetColor(StyleTokens::IndicatorFill, accentColor_);
            const Color clearHover = style.GetColor(StyleTokens::TextColorSecondary, clearHoverColor_);
            if (kind == SpinButton::Kind::Clear) {
                code = 0xE711;
                c = (prog > 0.5f ? clearHover : arrow).ToD2D();
            }
            else if (kind == SpinButton::Kind::Up) {
                code = 0xE70E;
                c = (prog > 0.5f ? accent : arrow).ToD2D();
            }
            else {
                code = 0xE70D;
                c = (prog > 0.5f ? accent : arrow).ToD2D();
            }
            DrawGlyph(rt, code, r, c, min(r.width, r.height) * 0.62f);
        }
        static const std::wstring& IconFontFamily() {
            static const std::wstring f = []() -> std::wstring {
                IDWriteFactory* fac = FontManager::Instance().GetFactory();
                if (fac) {
                    ComPtr<IDWriteFontCollection> c;
                    if (SUCCEEDED(fac->GetSystemFontCollection(&c)) && c) {
                        UINT32 i = 0; BOOL e = FALSE;
                        if (SUCCEEDED(c->FindFamilyName(L"Segoe Fluent Icons", &i, &e)) && e) return L"Segoe Fluent Icons";
                    }
                }
                return L"Segoe MDL2 Assets";
            }();
            return f;
        }
        void DrawGlyph(ID2D1RenderTarget* rt, unsigned short code, const Rect& r, const D2D1_COLOR_F& color, float size) {
            FontSpec spec; spec.familyName = IconFontFamily(); spec.size = size;
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(spec);
            if (!fmt) return;
            std::wstring g(1, (wchar_t)code);
            ComPtr<IDWriteTextLayout> layout = FontManager::Instance().GetStyledLayout(g, fmt, r.width, r.height, true, 1, 1, 0.0f, 0);
            if (!layout) return;
            if (!arrowBrush_) rt->CreateSolidColorBrush(color, arrowBrush_.GetAddressOf());
            else arrowBrush_->SetColor(color);
            if (arrowBrush_) rt->DrawTextLayout(D2D1::Point2F(Snap(r.x), Snap(r.y)), layout.Get(), arrowBrush_.Get());
        }

        void SetValue(double v, bool fire = true) {
            if (!std::isfinite(v)) return;
            v = Clamp(v);
            if (v == value_) { SyncText(); return; }
            auto life = lifetime_;
            const uint64_t revision = ++valueRevision_;
            value_ = v;
            SyncText();
            if (!life->alive.load(std::memory_order_acquire) || revision != valueRevision_) return;
            RequestRepaint();
            if (fire) ValueChanged(value_);
        }
        double GetValue() const { return value_; }
        void SetRange(double lo, double hi) {
            if (!std::isfinite(lo) || !std::isfinite(hi) || lo > hi) return;
            min_ = lo; max_ = hi; SetValue(value_);
        }
        void SetMin(double v) { SetRange(v, max_); }
        void SetMax(double v) { SetRange(min_, v); }
        double GetMin() const { return min_; } double GetMax() const { return max_; }
        void SetStep(double s) { step_ = (std::isfinite(s) && s > 0.0 ? s : 1.0); }
        double GetStep() const { return step_; }
        void SetDecimals(int d) { decimals_ = clamp(d, 0, 12); SyncText(); }
        void SetWrap(bool on) { wrap_ = on; }
        void SetSpinButtons(bool on) { showSpin_ = on; InvalidateLayout(); RequestRepaint(); }
        void SetSpinWidth(float w) { spinWidth_ = max(0.0f, w); InvalidateLayout(); RequestRepaint(); }
        void SetColors(Color spinBg, Color arrow, Color accent) {
            MarkUserColor(); spinBgColor_ = spinBg; arrowColor_ = arrow; accentColor_ = accent;
            if (!ThemeManager::IsApplying()) {
                SetStyleValueForPart(L"spin", StyleTokens::BackgroundFill, StyleFill::Solid(spinBg));
                SetStyleValueForPart(L"spin", StyleTokens::TextColor, arrow);
                SetStyleValueForPart(L"spin", StyleTokens::IndicatorFill, accent);
            }
            RequestRepaint();
        }
        void SetHoverColors(Color spinHover, Color clearHover) {
            MarkUserColor(); hoverBgColor_ = spinHover; clearHoverColor_ = clearHover;
            if (!ThemeManager::IsApplying()) {
                SetStyleValueForPart(L"spin", StyleTokens::BackgroundFillHover, StyleFill::Solid(spinHover));
                SetStyleValueForPart(L"spin", StyleTokens::TextColorSecondary, clearHover);
            }
            RequestRepaint();
        }
        // 转发到内部输入框
        void SetPlaceholder(const std::wstring& t) { if (text_) text_->SetPlaceholder(t); }
        void SetEnabled(bool e) {
            auto life = lifetime_;
            UIElement::SetEnabled(e);
            if (life->alive.load(std::memory_order_acquire) && IsEnabled() == e && text_)
                text_->SetEnabled(e);
        }

        void StepUp() { ApplyStep(+1); }
        void StepDown() { ApplyStep(-1); }

        // 默认值：值 != 默认值时，按钮区左侧会显示一个「清除 ×」恢复到默认值
        void SetDefaultValue(double v) { if (!std::isfinite(v)) return; default_ = v; InvalidateLayout(); RequestRepaint(); }
        double GetDefaultValue() const { return default_; }
        void ResetToDefault() {
            auto life = lifetime_;
            SetValue(default_);
            if (!life->alive.load(std::memory_order_acquire)) return;
            std::wstring t = text_ ? text_->GetText() : std::wstring();
            TextChanged(t);                      // 先通知应用重新校验
            if (life->alive.load(std::memory_order_acquire) && text_)
                text_->SetError(false);
        }
        bool IsDefaultValue() const { return fabs(value_ - Clamp(default_)) < 1e-9; }
        // 重置按钮是否显示：按"当前输入框文本"实时判断（不是已提交的缓存值），所以输入过程中就会显示
        bool ShowClear() const {
            if (!text_) return false;
            wchar_t buf[64]; swprintf(buf, 64, L"%.*f", decimals_, Clamp(default_));
            return text_->GetText() != buf;
        }
        // 错误态（转发给内部输入框）
        void SetError(bool on) { if (text_) text_->SetError(on); }
        bool IsError() const { return text_ ? text_->IsError() : false; }

        bool IsFocusable() const override { return true; }

        Size MeasureOverride(const Size& availableSize) override {
            float w = width_ > 0 ? width_ : (availableSize.width != FLT_MAX ? availableSize.width : 120.0f);
            float h = height_ > 0 ? height_ : DefaultHeight;
            if (text_) text_->Measure(Size(max(0.0f, w - (showSpin_ ? spinWidth_ : 0.0f)), h));
            return Size(w, h);
        }
        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            if (text_) text_->Arrange(finalRect);   // 输入框占满；按钮叠在其右侧之上
            float sw = showSpin_ ? min(spinWidth_, finalRect.width * 0.4f) : 0.0f;
            float cw = (showSpin_ && ShowClear()) ? min(clearWidth_, max(0.0f, finalRect.width - sw)) : 0.0f;
            float x0 = finalRect.x + finalRect.width - sw - cw;
            float hh = finalRect.height * 0.5f;
            if (upBtn_) { upBtn_->SetVisibleNoInvalidate(showSpin_ && sw > 1.0f); upBtn_->Arrange(Rect(finalRect.x + finalRect.width - sw, finalRect.y, sw, hh)); }
            if (downBtn_) { downBtn_->SetVisibleNoInvalidate(showSpin_ && sw > 1.0f); downBtn_->Arrange(Rect(finalRect.x + finalRect.width - sw, finalRect.y + hh, sw, hh)); }
            if (clearBtn_) { clearBtn_->SetVisibleNoInvalidate(showSpin_ && cw > 1.0f); clearBtn_->Arrange(Rect(x0, finalRect.y + finalRect.height * 0.25f, cw, finalRect.height * 0.5f)); }
        }
        void Draw(ID2D1RenderTarget* rt) override {
            // 上下按钮的浅色底（画在按钮之下）
            if (!visible_ || !rt || !showSpin_) return;
            float sw = min(spinWidth_, arrangedRect_.width * 0.4f);
            if (sw <= 1.0f) return;
            Rect col(arrangedRect_.x + arrangedRect_.width - sw, arrangedRect_.y, sw, arrangedRect_.height);
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(spinBgColor_);
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"spin", GetStyleState(), defaults);
            PaintStyleFill(rt, col,
                style.GetCorners(StyleTokens::CornerRadius, StyleCorners(4.0f)),
                style.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(spinBgColor_)),
                style.GetFloat(StyleTokens::Opacity, 1.0f));
        }
        void DrawButtons(ID2D1RenderTarget* rt, const Rect& r) {
            if (!visible_ || !rt || !showSpin_ || r.width <= 1.0f) return;
            float sw = min(spinWidth_, r.width);
            Rect spin(r.x + r.width - sw, r.y, sw, r.height);
            if (!spinBrush_) rt->CreateSolidColorBrush(spinBgColor_.ToD2D(), spinBrush_.GetAddressOf());
            else spinBrush_->SetColor(spinBgColor_.ToD2D());
            if (spinBrush_) rt->FillRoundedRectangle(D2D1::RoundedRect(spin.ToD2D(), 4.0f, 4.0f), spinBrush_.Get());
            // 悬停按钮的圆角背景（带渐入动画）
            if (btnHover_ > 0.01f) {
                Rect hr = hoverClear_ ? ClearRect(r) : (hoverUp_ ? UpRect(r) : (hoverDown_ ? DownRect(r) : Rect(0, 0, 0, 0)));
                if (hr.width > 0.5f) {
                    D2D1_COLOR_F hc = hoverBgColor_.ToD2D(); hc.a *= btnHover_;
                    if (!hoverBtnBrush_) rt->CreateSolidColorBrush(hc, hoverBtnBrush_.GetAddressOf());
                    else hoverBtnBrush_->SetColor(hc);
                    if (hoverBtnBrush_) rt->FillRoundedRectangle(D2D1::RoundedRect(hr.ToD2D(), 4.0f, 4.0f), hoverBtnBrush_.Get());
                }
            }
            float half = spin.height * 0.5f;
            DrawArrow(rt, spin.x, spin.y, sw, half, true, hoverUp_);
            DrawArrow(rt, spin.x, spin.y + half, sw, half, false, hoverDown_);
            if (ShowClear()) {
                float cw = min(clearWidth_, max(0.0f, r.width - sw));
                DrawClear(rt, Rect(r.x + r.width - sw - cw, r.y, cw, r.height));
            }
        }
        void DrawClear(ID2D1RenderTarget* rt, const Rect& r) {
            D2D1_COLOR_F c = (hoverClear_ ? accentColor_ : arrowColor_).ToD2D();
            if (!arrowBrush_) rt->CreateSolidColorBrush(c, arrowBrush_.GetAddressOf());
            else arrowBrush_->SetColor(c);
            if (!arrowBrush_) return;
            float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.5f;
            float e = min(r.width, r.height) * 0.24f * (1.0f + 0.12f * btnHover_);   // 本体随 hover 微放大
            rt->DrawLine(D2D1::Point2F(cx - e, cy - e), D2D1::Point2F(cx + e, cy + e), arrowBrush_.Get(), 1.4f);
            rt->DrawLine(D2D1::Point2F(cx + e, cy - e), D2D1::Point2F(cx - e, cy + e), arrowBrush_.Get(), 1.4f);
        }
        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            if (text_) childrenView_.push_back(text_.get());
            if (clearBtn_) childrenView_.push_back(clearBtn_.get());
            if (upBtn_) childrenView_.push_back(upBtn_.get());
            if (downBtn_) childrenView_.push_back(downBtn_.get());
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
        void AttachWindowRecursive(Window* w) override {
            windowId_ = WindowIdOf(w);
            if (text_) text_->AttachWindowRecursive(w);
            if (clearBtn_) clearBtn_->AttachWindowRecursive(w);
            if (upBtn_) upBtn_->AttachWindowRecursive(w);
            if (downBtn_) downBtn_->AttachWindowRecursive(w);
        }
        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            if (clearBtn_) { if (UIElement* h = clearBtn_->HitTest(x, y)) return h; }
            if (upBtn_) { if (UIElement* h = upBtn_->HitTest(x, y)) return h; }
            if (downBtn_) { if (UIElement* h = downBtn_->HitTest(x, y)) return h; }
            if (text_) { if (UIElement* h = text_->HitTest(x, y)) return h; }
            return this;
        }
        void ButtonsHover(float x, float y, const Rect& r) {
            bool cu = ShowClear() && ClearRect(r).Contains(x, y);
            bool uu = UpRect(r).Contains(x, y), dd = DownRect(r).Contains(x, y);
            if (cu != hoverClear_ || uu != hoverUp_ || dd != hoverDown_) { hoverClear_ = cu; hoverUp_ = uu; hoverDown_ = dd; RequestRepaint(); }
        }
        void ButtonsLeave() { if (hoverClear_ || hoverUp_ || hoverDown_) { hoverClear_ = hoverUp_ = hoverDown_ = false; RequestRepaint(); } }
        void ButtonsDown(float x, float y, const Rect& r) {
            if (!CanEditValue()) return;
            if (ShowClear() && ClearRect(r).Contains(x, y)) { ResetToDefault(); return; }
            if (DownRect(r).Contains(x, y)) { StepDown(); return; }
            if (UpRect(r).Contains(x, y)) { StepUp(); return; }
        }
        bool OnMouseWheel(float deltaX, float deltaY) override {
            (void)deltaX;
            if (!CanEditValue()) return false;
            Window* w = GetWindow();
            UIElement* f = w ? w->GetFocusedElement() : nullptr;
            if (f != this && f != text_.get()) return false;   // 焦点通常落在内部 TextBox 上；未聚焦不消费滚轮（让外层 ScrollViewer 能滚）
            if (deltaY > 0.0f) { StepUp(); return true; }
            if (deltaY < 0.0f) { StepDown(); return true; }
            return false;
        }
        void UpdateAnimation(float dt) override {
            float ht = (hoverUp_ || hoverDown_ || hoverClear_) ? 1.0f : 0.0f;
            if (fabs(ht - btnHover_) > 0.001f) {
                btnHover_ += (ht - btnHover_) * min(1.0f, 14.0f * dt);
                if (fabs(ht - btnHover_) < 0.001f) btnHover_ = ht;
                RequestRepaint();
            }
            if (clearBtn_) clearBtn_->TickAnimation(dt);
            if (upBtn_) upBtn_->TickAnimation(dt);
            if (downBtn_) downBtn_->TickAnimation(dt);
            if (text_) text_->TickAnimation(dt);
        }
        bool HasActiveAnimation() const override {
            if ((clearBtn_ && clearBtn_->IsAnimationTickEligible() && clearBtn_->HasActiveAnimation()) ||
                (upBtn_ && upBtn_->IsAnimationTickEligible() && upBtn_->HasActiveAnimation()) ||
                (downBtn_ && downBtn_->IsAnimationTickEligible() && downBtn_->HasActiveAnimation())) return true;
            return text_ && text_->IsAnimationTickEligible() && text_->HasActiveAnimation();
        }
        void ReleaseDeviceResources() override { spinBrush_.Reset(); arrowBrush_.Reset(); hoverBtnBrush_.Reset(); if (text_) text_->ReleaseDeviceResources(); UIElement::ReleaseDeviceResources(); }

    private:
        bool CanEditValue() const {
            return text_ && text_->IsEffectivelyEnabled() && !text_->IsReadOnly();
        }
        static std::optional<double> ParseNumber(const std::wstring& text) {
            if (text.empty()) return std::nullopt;
            size_t i = 0;
            if (text[0] == L'+' || text[0] == L'-') ++i;
            bool digits = false, dot = false;
            for (; i < text.size(); ++i) {
                const wchar_t c = text[i];
                if (c >= L'0' && c <= L'9') digits = true;
                else if (c == L'.' && !dot) dot = true;
                else return std::nullopt;
            }
            if (!digits) return std::nullopt;
            wchar_t* end = nullptr;
            const double value = wcstod(text.c_str(), &end);
            if (!end || end != text.c_str() + text.size() || !std::isfinite(value))
                return std::nullopt;
            return value;
        }
        bool ValidInput(const std::wstring& text) const {
            const auto value = ParseNumber(text);
            return value && *value >= min_ && *value <= max_;
        }
        double Clamp(double v) const { if (v < min_) return min_; if (v > max_) return max_; return v; }
        Rect UpRect(const Rect& r) const { float sw = min(spinWidth_, r.width); return Rect(r.x + r.width - sw, r.y, sw, r.height * 0.5f); }
        Rect DownRect(const Rect& r) const { float sw = min(spinWidth_, r.width); return Rect(r.x + r.width - sw, r.y + r.height * 0.5f, sw, r.height * 0.5f); }
        Rect ClearRect(const Rect& r) const {
            if (!ShowClear()) return Rect(0, 0, 0, 0);
            float sw = min(spinWidth_, r.width);
            float cw = min(clearWidth_, max(0.0f, r.width - sw));
            return Rect(r.x + r.width - sw - cw, r.y, cw, r.height);
        }
        void ApplyStep(int dir) {
            CommitText();   // 关键：先读输入框里的"当前"值（用户可能已改但没失焦），否则会用旧缓存值把改动顶掉
            double v = value_ + (dir > 0 ? step_ : -step_);
            if (!wrap_) v = Clamp(v);
            else { if (v > max_) v = min_; else if (v < min_) v = max_; }
            SetValue(v);
        }
        void SyncText() {
            auto field = text_;
            if (!field) return;
            auto life = lifetime_;
            const bool wasUpdating = std::exchange(updating_, true);
            if (edited_) field->SetError(false);
            edited_ = false;
            wchar_t buf[64];
            swprintf(buf, 64, L"%.*f", decimals_, value_);
            if (field->GetText() != buf) field->SetText(buf);
            if (life->alive.load(std::memory_order_acquire)) updating_ = wasUpdating;
        }
        void CommitText() {
            if (!text_ || !edited_) return;
            auto value = ParseNumber(text_->GetText());
            if (!value || *value < min_ || *value > max_) return;
            SetValue(*value);
        }
        void DrawArrow(ID2D1RenderTarget* rt, float x, float y, float w, float h, bool up, bool hot) {
            D2D1_COLOR_F c = (hot ? accentColor_ : arrowColor_).ToD2D();
            if (!arrowBrush_) rt->CreateSolidColorBrush(c, arrowBrush_.GetAddressOf());
            else arrowBrush_->SetColor(c);
            if (!arrowBrush_) return;
            float cx = x + w * 0.5f, cy = y + h * 0.5f, e = min(w, h) * 0.22f;
            if (up) {
                rt->DrawLine(D2D1::Point2F(cx - e, cy + e * 0.7f), D2D1::Point2F(cx, cy - e * 0.7f), arrowBrush_.Get(), 1.4f);
                rt->DrawLine(D2D1::Point2F(cx, cy - e * 0.7f), D2D1::Point2F(cx + e, cy + e * 0.7f), arrowBrush_.Get(), 1.4f);
            }
            else {
                rt->DrawLine(D2D1::Point2F(cx - e, cy - e * 0.7f), D2D1::Point2F(cx, cy + e * 0.7f), arrowBrush_.Get(), 1.4f);
                rt->DrawLine(D2D1::Point2F(cx, cy + e * 0.7f), D2D1::Point2F(cx + e, cy - e * 0.7f), arrowBrush_.Get(), 1.4f);
            }
        }

        std::shared_ptr<TextBox> text_;
        std::shared_ptr<SpinButton> clearBtn_, upBtn_, downBtn_;
        uint64_t valueRevision_ = 0;
        double value_ = 0.0, min_ = -1e15, max_ = 1e15, step_ = 1.0, default_ = 0.0;
        int decimals_ = 0;
        bool wrap_ = false, showSpin_ = true, hoverUp_ = false, hoverDown_ = false, hoverClear_ = false, edited_ = false, updating_ = false;
        float spinWidth_ = DefaultSpinWidth, clearWidth_ = 28.0f;
        float btnHover_ = 0.0f;
        Rect spinRect_{};
        Color spinBgColor_, arrowColor_, accentColor_, hoverBgColor_ = Color(0, 0, 0, 0.18f);
        Color clearHoverColor_ = Color(0.80f, 0.13f, 0.13f, 1.0f);   // 清除键悬停→红
        ComPtr<ID2D1SolidColorBrush> spinBrush_, arrowBrush_, hoverBtnBrush_;
    };

    // ============================================================================
    // SplitView：两栏 + 可拖动分隔条（左右 / 上下）
    //   * 拖动时指针进入距边缘 CollapseThreshold 内 → 在该侧内容**之上**叠一层半透明强调色 +
    //     指向折叠方向的箭头（alpha 渐入渐出，见 Overlay）。
    //   * 松手后：覆盖层出场，该侧尺寸带缓动地从当前值变为 0。
    //   * 折叠后：该侧边缘显示小按钮（画在子内容**之上**），点击后该侧尺寸带缓动地从 0 变为最小极限值。
    //   * 整个折叠功能可用 SetCollapseEnabled(false) 关闭。
    //
    //   实现要点：覆盖层（Overlay）是 SplitView 的**最后一个子元素** —— 框架按子元素顺序绘制，
    //   所以它天然画在两栏内容之上，不需要任何"预留条"或层级 API。
    // ============================================================================
    class SplitView : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"SplitView"; }
        StyleState GetStyleState() const override {
            StyleState state = static_cast<StyleState>(
                static_cast<uint32_t>(UIElement::GetStyleState()) &
                ~static_cast<uint32_t>(StyleState::Hover));
            if (dragging_) state |= StyleState::Pressed | StyleState::Dragging;
            return state;
        }
        enum class Orientation { Vertical, Horizontal };   // Vertical = 左右两栏（竖分隔条）
        inline static float DefaultSplitterWidth = 6.0f;
        inline static Color DefaultSplitterColor = Color(0, 0, 0, 0.06f);
        inline static Color DefaultHoverColor = Color(0.0f, 0.47f, 0.84f, 0.35f);
        inline static float DefaultCollapseThreshold = 28.0f;
        inline static float DefaultHintDuration = 0.16f;
        inline static float DefaultCollapseDuration = 0.22f;
        inline static float DefaultSwitchDuration = 0.30f;
        inline static float DefaultExpandBtnHoverDuration = 0.12f;
        inline static float DefaultExpandBtnWidth = 14.0f;
        inline static float DefaultExpandBtnHeight = 44.0f;
        inline static Color DefaultExpandBtnColor = Color(0.93f, 0.93f, 0.93f, 1.0f);
        inline static Color DefaultExpandBtnHoverColor = Color(0.84f, 0.84f, 0.84f, 1.0f);
        inline static Color DefaultExpandArrowColor = Color(0.33f, 0.33f, 0.33f, 1.0f);

        ZSignal<float> SplitChanged;      // 新比例 0..1
        ZSignal<int>   CollapsedChanged;  // 0=未折叠，1=第一栏折叠，2=第二栏折叠
        ZSignal<int>   ActivePaneChanged; // 1=first fully active, 2=second fully active

        // ---- 覆盖层：作为最后一个子元素参与绘制/命中，因此画在两栏内容之上 ----
        class Overlay : public UIElement {
        public:
            explicit Overlay(SplitView* o) : owner_(o) { visible_ = true; }
            bool UseCache() const override { return false; }
            Size MeasureOverride(const Size& avail) override { return Size(avail.width, avail.height); }
            void Draw(ID2D1RenderTarget* rt) override { if (owner_) owner_->DrawOverlay(rt); }
            UIElement* HitTest(float x, float y) override {
                if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
                return (owner_ && owner_->OverlayWantsMouse(x, y)) ? this : nullptr;
            }
            void OnMouseMove(float x, float y) override { if (owner_) owner_->OverlayMouseMove(x, y); }
            void OnMouseLeave() override { if (owner_) owner_->OverlayMouseLeave(); }
            void OnMouseDown(float x, float y) override { if (owner_) owner_->OverlayMouseDown(x, y); }
            void OnMouseUp(float, float) override {}
        private:
            SplitView* owner_ = nullptr;
        };

        SplitView() {
            width_ = 0; height_ = 0; fillWidth_ = true; fillHeight_ = true;
            splitterColor_ = DefaultSplitterColor; hoverColor_ = DefaultHoverColor;
            expandBtnColor_ = DefaultExpandBtnColor; expandBtnHoverColor_ = DefaultExpandBtnHoverColor;
            expandArrowColor_ = DefaultExpandArrowColor;
            overlay_ = std::make_shared<Overlay>(this);
            overlay_->SetParent(this);
            MarkChildrenDirty();
        }
        ~SplitView() override {
            if (first_ && first_->GetParent() == this) first_->SetParent(nullptr);
            if (second_ && second_->GetParent() == this) second_->SetParent(nullptr);
            if (overlay_ && overlay_->GetParent() == this) overlay_->SetParent(nullptr);
        }

        void SetOrientation(Orientation o) { if (o != orientation_) { orientation_ = o; InvalidateLayout(); RequestRepaint(); } }
        Orientation GetOrientation() const { return orientation_; }
        void SetFirst(std::shared_ptr<UIElement> e) {
            if (e == first_) return;
            if (e && !CanAdoptChild(e.get())) return;
            auto previous = std::move(first_);
            first_.reset();
            childrenView_.clear();
            MarkChildrenDirty();
            if (previous && previous->GetParent() == this) previous->SetParent(nullptr);
            first_ = std::move(e); if (first_) first_->SetParent(this);
            MarkChildrenDirty(); InvalidateLayout(); RequestRepaint();
        }
        void SetSecond(std::shared_ptr<UIElement> e) {
            if (e == second_) return;
            if (e && !CanAdoptChild(e.get())) return;
            auto previous = std::move(second_);
            second_.reset();
            childrenView_.clear();
            MarkChildrenDirty();
            if (previous && previous->GetParent() == this) previous->SetParent(nullptr);
            second_ = std::move(e); if (second_) second_->SetParent(this);
            MarkChildrenDirty(); InvalidateLayout(); RequestRepaint();
        }
        std::shared_ptr<UIElement> GetFirst() const { return first_; }
        std::shared_ptr<UIElement> GetSecond() const { return second_; }
        void SetSplitRatio(float r) { r = clamp(r, 0.0f, 1.0f); if (r != ratio_) { ratio_ = r; InvalidateLayout(); RequestRepaint(); } }
        float GetSplitRatio() const { return ratio_; }
        void SetSplitterWidth(float w) { splitterW_ = max(1.0f, w); InvalidateLayout(); RequestRepaint(); }
        float GetSplitterWidth() const { return splitterW_; }
        void SetMinFirst(float px) { minFirst_ = max(0.0f, px); InvalidateLayout(); }
        void SetMinSecond(float px) { minSecond_ = max(0.0f, px); InvalidateLayout(); }

        // When both minimums cannot fit, keep this pane and collapse the other one.
        // side: 1 = first/left, 2 = second/right (default 1).
        void SetInsufficientSpaceDefaultSide(int side) {
            int s = (side == 2) ? 2 : 1;
            if (defaultSide_ != s) { defaultSide_ = s; InvalidateLayout(); RequestRepaint(); }
        }
        int GetInsufficientSpaceDefaultSide() const { return defaultSide_; }
        void SetAutoCollapseOnInsufficientSpace(bool on) {
            if (autoCollapseOnInsufficientSpace_ != on) {
                autoCollapseOnInsufficientSpace_ = on;
                InvalidateLayout(); RequestRepaint();
            }
        }
        bool GetAutoCollapseOnInsufficientSpace() const { return autoCollapseOnInsufficientSpace_; }
        void SetSwitchAnimationDuration(float seconds) { switchDuration_ = max(0.01f, seconds); }
        float GetSwitchAnimationDuration() const { return switchDuration_; }
        void SetSwitchAnimationEasing(Easing easing) { switchEasing_ = easing; }
        Easing GetSwitchAnimationEasing() const { return switchEasing_; }
        bool IsSwitching() const { return switching_; }
        float GetSwitchProgress() const { return switchProgress_; }
        int GetActivePane() const {
            if (switching_) return switchToSide_;
            if (collapsedFirst_ && !collapsedSecond_) return 2;
            if (collapsedSecond_ && !collapsedFirst_) return 1;
            return 0;
        }
        void SwitchToFirst(bool animate = true) { SwitchToPane(1, animate); }
        void SwitchToSecond(bool animate = true) { SwitchToPane(2, animate); }
        void SwitchToPane(int side, bool animate = true) {
            if (side != 1 && side != 2) return;
            if (switching_ || side == GetActivePane()) return;
            if (!animate || switchDuration_ <= 0.0f) { ApplyPaneState(side); return; }
            switchFromSide_ = (collapsedFirst_ ? 2 : collapsedSecond_ ? 1 : (ratio_ >= 0.5f ? 1 : 2));
            if (switchFromSide_ == side) { ApplyPaneState(side); return; }
            switchToSide_ = side;
            switching_ = true;
            switchProgress_ = 0.0f;
            switchT_ = 0.0f;
            MarkChildrenDirty();
            InvalidateLayout();
            if (first_) first_->InvalidateLayout();
            if (second_) second_->InvalidateLayout();
            ApplyArrange(arrangedRect_);
            RequestRepaint();
        }
        void SetSplitterColor(Color c) {
            splitterColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"splitter", StyleTokens::BackgroundFill, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetHoverColor(Color c) {
            MarkUserColor(); hoverColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"splitter", StyleTokens::BackgroundFillHover, StyleFill::Solid(c));
            RequestRepaint();
        }

        // ---- 折叠开关 / 阈值 ----
        void SetCollapseEnabled(bool on) {
            collapseEnabled_ = on;
            if (!on) { collapseHint_ = 0; hintT_ = DefaultHintDuration; hintProgress_ = 0.0f; }
            RequestRepaint();
        }
        bool IsCollapseEnabled() const { return collapseEnabled_; }
        void SetCollapseThreshold(float px) { collapseThreshold_ = max(1.0f, px); }
        float GetCollapseThreshold() const { return collapseThreshold_; }

        // ---- 折叠 / 展开 ----
        bool IsFirstCollapsed() const { return collapsedFirst_; }
        bool IsSecondCollapsed() const { return collapsedSecond_; }
        int  GetCollapsedSide() const { return collapsedFirst_ ? 1 : (collapsedSecond_ ? 2 : 0); }
        bool IsCollapsing() const { return collapseT_ < DefaultCollapseDuration; }
        float GetCollapseProgress() const { return collapseProg_; }

        void CollapseFirst()  { if (!collapsedFirst_)  { savedRatio_ = ratio_; collapsedFirst_ = true;  collapsedSecond_ = false; collapseSide_ = 1; collapseHint_ = 0; hintProgress_ = 0.0f; hintT_ = DefaultHintDuration; StartCollapseAnim(); CollapsedChanged(1); } }
        void CollapseSecond() { if (!collapsedSecond_) { savedRatio_ = ratio_; collapsedSecond_ = true; collapsedFirst_ = false; collapseSide_ = 2; collapseHint_ = 0; hintProgress_ = 0.0f; hintT_ = DefaultHintDuration; StartCollapseAnim(); CollapsedChanged(2); } }
        // 展开：该侧尺寸从 0 带缓动地回到"最小极限值"（min；没设 min 则回到折叠前比例）
        //   注意：**只有到动画收尾才清 collapseSide_** —— 它驱动 PaneLengths 的折叠插值，
        //   若提前清掉（旧实现直接在开头清 collapsedFirst_），展开会瞬间跳到最小值、没有缓动。
        void Expand() {
            if (switching_ || (!collapsedFirst_ && !collapsedSecond_)) return;
            const int side = collapsedFirst_ ? 1 : 2;
            bool vert = (orientation_ == Orientation::Vertical);
            float total = vert ? arrangedRect_.width : arrangedRect_.height;
            float usable = max(1.0f, total - splitterW_);
            if (minFirst_ + minSecond_ > usable) return;   // not enough room: do not expand
            float target = usable * savedRatio_;
            if (side == 1 && minFirst_ > 0.0f) target = minFirst_;
            if (side == 2 && minSecond_ > 0.0f) target = usable - minSecond_;
            const float firstLen = ClampFirstLen(target, usable);
            ratio_ = (usable > 0.0f) ? clamp(firstLen / usable, 0.0f, 1.0f) : 0.0f;
            collapseSide_ = side;              // 保持该侧参与 PaneLengths，直到动画收尾
            collapsedFirst_ = collapsedSecond_ = false;
            StartCollapseAnim();
            CollapsedChanged(0);
        }
        void SetExpandButtonColors(Color normal, Color hover, Color arrow) {
            expandBtnColor_ = normal; expandBtnHoverColor_ = hover; expandArrowColor_ = arrow;
            expandBtnBrush_.Reset(); expandArrowBrush_.Reset(); RequestRepaint();
        }
        void SetExpandButtonSize(float w, float h) { expandBtnW_ = max(6.0f, w); expandBtnH_ = max(6.0f, h); RequestRepaint(); }
        static void SetDefaultColors(Color splitter, Color hover) { DefaultSplitterColor = splitter; DefaultHoverColor = hover; }
        static void SetDefaultExpandButtonColors(Color normal, Color hover, Color arrow) {
            DefaultExpandBtnColor = normal; DefaultExpandBtnHoverColor = hover; DefaultExpandArrowColor = arrow;
        }

        bool UseCache() const override { return false; }

        Size MeasureOverride(const Size& availableSize) override {
            float w = width_ > 0 ? width_ : (availableSize.width != FLT_MAX ? availableSize.width : 200.0f);
            float h = height_ > 0 ? height_ : (availableSize.height != FLT_MAX ? availableSize.height : 200.0f);
            bool vert = (orientation_ == Orientation::Vertical);
            float measuredW = w, measuredH = h;
            const float minTotal = minFirst_ + minSecond_;
            const float preferred = max(minFirst_, minSecond_) + min(minFirst_, minSecond_) * 0.5f + splitterW_;
            if (width_ <= 0.0f && availableSize.width != FLT_MAX && w < minTotal + splitterW_) measuredW = max(w, preferred);
            if (height_ <= 0.0f && availableSize.height != FLT_MAX && h < minTotal + splitterW_) measuredH = max(h, preferred);
            float firstLen = 0.0f, secondLen = 0.0f;
            PaneLengths(vert ? w : h, firstLen, secondLen);
            if (vert) {
                if (first_) first_->Measure(Size(firstLen, h));
                if (second_) second_->Measure(Size(secondLen, h));
            }
            else {
                if (first_) first_->Measure(Size(w, firstLen));
                if (second_) second_->Measure(Size(w, secondLen));
            }
            if (overlay_) overlay_->Measure(Size(measuredW, measuredH));
            return Size(measuredW, measuredH);
        }
        void ArrangeOverride(const Rect& finalRect) override {
            const bool vert = (orientation_ == Orientation::Vertical);
            const float total = vert ? finalRect.width : finalRect.height;
            const float usable = max(0.0f, total - splitterW_);
            if (!switching_ && autoCollapseOnInsufficientSpace_ && first_ && second_ &&
                !collapseActive() && minFirst_ + minSecond_ > usable) {
                if (defaultSide_ == 2) CollapseFirst();
                else CollapseSecond();
            }
            UIElement::ArrangeOverride(finalRect);
            ApplyArrange(finalRect);
        }
        // 分隔条由 SplitView 自己画（两栏内容之上由 Overlay 负责）
        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_ || !rt) return;
            if (!(std::isfinite(arrangedRect_.x) && std::isfinite(arrangedRect_.y) &&
                  std::isfinite(arrangedRect_.width) && std::isfinite(arrangedRect_.height))) return;
            if (collapseProg_ > 0.98f) return;   // 完全折叠：分隔条也收起来
            bool vert = (orientation_ == Orientation::Vertical);
            bool hot = hovered_ || dragging_ || (collapseEnabled_ && collapseHint_ != 0);
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(splitterColor_);
            defaults.values[StyleTokens::BackgroundFillHover] = StyleFill::Solid(hoverColor_);
            StyleSnapshot style = ResolveElementStyle(
                this, L"splitter", hot ? StyleState::Hover : StyleState::Normal, defaults);
            StyleFill splitterFill = style.GetFill(
                StyleTokens::BackgroundFill, StyleFill::Solid(splitterColor_));
            if (hot) splitterFill = style.GetFill(
                StyleTokens::BackgroundFillHover, splitterFill);
            {
                float ins = 2.0f;
                D2D1_RECT_F sr = D2D1::RectF(splitterRect_.x + (vert ? ins : 0.0f), splitterRect_.y + (vert ? 0.0f : ins),
                    splitterRect_.x + splitterRect_.width - (vert ? ins : 0.0f), splitterRect_.y + splitterRect_.height - (vert ? 0.0f : ins));
                float rad = min(sr.right - sr.left, sr.bottom - sr.top) * 0.5f;
                if (rad > 0.0f)
                    PaintStyleFill(rt,
                        Rect(sr.left, sr.top, sr.right - sr.left, sr.bottom - sr.top),
                        StyleCorners(rad), splitterFill,
                        style.GetFloat(StyleTokens::Opacity, 1.0f));
            }
            if (!gripBrush_) rt->CreateSolidColorBrush(Color(1, 1, 1, 0.9f).ToD2D(), gripBrush_.GetAddressOf());
            if (gripBrush_) {
                float cx = splitterRect_.x + splitterRect_.width * 0.5f;
                float cy = splitterRect_.y + splitterRect_.height * 0.5f;
                if (vert) rt->DrawLine(D2D1::Point2F(cx, cy - 10.0f), D2D1::Point2F(cx, cy + 10.0f), gripBrush_.Get(), 1.0f);
                else      rt->DrawLine(D2D1::Point2F(cx - 10.0f, cy), D2D1::Point2F(cx + 10.0f, cy), gripBrush_.Get(), 1.0f);
            }
        }
        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            if (first_) childrenView_.push_back(first_.get());
            if (second_) childrenView_.push_back(second_.get());
            if (overlay_) childrenView_.push_back(overlay_.get());   // 最后 → 画在内容之上
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
        std::optional<D2D1_RECT_F> GetClipRect() const override {
            if (switching_) return arrangedRect_.ToD2D();
            return std::nullopt;
        }
        D2D1::Matrix3x2F GetChildRenderTransform(UIElement* child) const override {
            if (!switching_) return D2D1::Matrix3x2F::Identity();
            const float t = EasedSwitchProgress();
            const bool vert = (orientation_ == Orientation::Vertical);
            const float w = arrangedRect_.width;
            const float h = arrangedRect_.height;
            float dx = 0.0f, dy = 0.0f;
            if (child == first_.get()) {
                if (switchToSide_ == 1) {
                    if (vert) dx = -w * (1.0f - t); else dy = -h * (1.0f - t);
                }
                else {
                    if (vert) dx = -w * t; else dy = -h * t;
                }
            }
            else if (child == second_.get()) {
                if (switchToSide_ == 2) {
                    if (vert) dx = w * (1.0f - t); else dy = h * (1.0f - t);
                }
                else {
                    if (vert) dx = w * t; else dy = h * t;
                }
            }
            return D2D1::Matrix3x2F::Translation(dx, dy);
        }
        void AttachWindowRecursive(Window* w) override {
            windowId_ = WindowIdOf(w);
            if (first_) first_->AttachWindowRecursive(w);
            if (second_) second_->AttachWindowRecursive(w);
            if (overlay_) overlay_->AttachWindowRecursive(w);
        }
        void UpdateAnimation(float dt) override {
            if (switching_) {
                switchT_ += dt;
                switchProgress_ = min(1.0f, switchT_ / switchDuration_);
                if (switchProgress_ >= 1.0f) ApplyPaneState(switchToSide_);
                if (first_) first_->TickAnimation(dt);
                if (second_) second_->TickAnimation(dt);
                if (HasActiveAnimation()) RequestRepaint();
                return;
            }
            if (first_) first_->TickAnimation(dt);
            if (second_) second_->TickAnimation(dt);
            // 提示覆盖层：alpha 渐入渐出
            const float hintTarget = (collapseEnabled_ && collapseHint_ != 0) ? 1.0f : 0.0f;
            if (hintTarget != hintTarget_) { hintTarget_ = hintTarget; hintFrom_ = hintProgress_; hintT_ = 0.0f; }
            if (hintT_ < DefaultHintDuration) {
                hintT_ = min(DefaultHintDuration, hintT_ + dt);
                hintProgress_ = hintFrom_ + (hintTarget_ - hintFrom_) * detail::EaseOutCubic(hintT_ / DefaultHintDuration);
            }
            else hintProgress_ = hintTarget_;
            // 折叠/展开：该侧尺寸带缓动地从当前值到 0 / 从 0 到最小极限值
            const float colTarget = (collapsedFirst_ || collapsedSecond_) ? 1.0f : 0.0f;
            if (collapseT_ < DefaultCollapseDuration) {
                collapseT_ = min(DefaultCollapseDuration, collapseT_ + dt);
                collapseProg_ = collapseFrom_ + (colTarget - collapseFrom_) * detail::EaseInOutCubic(collapseT_ / DefaultCollapseDuration);
                ApplyArrange(arrangedRect_);
                if (first_) first_->InvalidateLayout();
                if (second_) second_->InvalidateLayout();
            }
            else collapseProg_ = colTarget;
            if (colTarget <= 0.0f && collapseT_ >= DefaultCollapseDuration) collapseSide_ = 0;   // 展开收尾：恢复正常分栏
            // 小按钮悬停
            const float btnTarget = hoverExpand_ ? 1.0f : 0.0f;
            if (btnTarget != btnTarget_) { btnTarget_ = btnTarget; btnFrom_ = expandBtnHover_; btnT_ = 0.0f; }
            if (btnT_ < DefaultExpandBtnHoverDuration) {
                btnT_ = min(DefaultExpandBtnHoverDuration, btnT_ + dt);
                expandBtnHover_ = btnFrom_ + (btnTarget_ - btnFrom_) * detail::EaseOutCubic(btnT_ / DefaultExpandBtnHoverDuration);
            }
            else expandBtnHover_ = btnTarget_;
            if (HasActiveAnimation()) RequestRepaint();
        }
        bool HasActiveAnimation() const override {
            if (switching_) return true;
            if (hintT_ < DefaultHintDuration) return true;
            if (collapseT_ < DefaultCollapseDuration) return true;
            if (btnT_ < DefaultExpandBtnHoverDuration) return true;
            return (first_ && first_->IsAnimationTickEligible() && first_->HasActiveAnimation()) ||
                (second_ && second_->IsAnimationTickEligible() && second_->HasActiveAnimation());
        }
        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            // 覆盖层优先（折叠后的小按钮必须能点到，哪怕它压着内容）
            if (overlay_) { if (UIElement* h = overlay_->HitTest(x, y)) return h; }
            Rect hit(splitterRect_.x - 3.0f, splitterRect_.y - 3.0f, splitterRect_.width + 6.0f, splitterRect_.height + 6.0f);
            if (!collapseActive() && hit.Contains(x, y)) return this;
            if (first_) { if (UIElement* h = first_->HitTest(x, y)) return h; }
            if (second_) { if (UIElement* h = second_->HitTest(x, y)) return h; }
            return this;
        }
        void OnMouseEnter() override {}
        void OnMouseMove(float x, float y) override {
            lastX_ = x; lastY_ = y;
            if (switching_) return;
            if (dragging_) { UpdateDrag(x, y); return; }
            if (collapseActive()) { hovered_ = false; return; }   // 折叠期间只有小按钮要悬停
            Rect hit(splitterRect_.x - 3.0f, splitterRect_.y - 3.0f, splitterRect_.width + 6.0f, splitterRect_.height + 6.0f);
            bool h = hit.Contains(x, y);
            if (h != hovered_) { hovered_ = h; RequestSplitterDamage(); }
        }
        void OnMouseLeave() override { if (hovered_) { hovered_ = false; RequestSplitterDamage(); } }
        void OnMouseDown(float x, float y) override {
            if (switching_) return;
            Rect hit(splitterRect_.x - 3.0f, splitterRect_.y - 3.0f, splitterRect_.width + 6.0f, splitterRect_.height + 6.0f);
            if (!collapseActive() && hit.Contains(x, y)) { dragging_ = true; pressX_ = x; pressY_ = y; RequestRepaint(); }
        }
        void OnMouseUp(float, float) override {
            if (switching_) return;
            if (!dragging_) return;
            dragging_ = false;
            // 松手这一刻才真正折叠：该侧尺寸随后带缓动地从当前值变为 0
            if (collapseEnabled_ && collapseHint_ == 1) { CollapseFirst(); return; }
            if (collapseEnabled_ && collapseHint_ == 2) { CollapseSecond(); return; }
            collapseHint_ = 0;
            RequestRepaint();
        }

    private:
        bool collapseActive() const { return collapseProg_ > 0.02f || collapsedFirst_ || collapsedSecond_; }

        // 覆盖层要接管鼠标：折叠（或正在折叠）时，光标在小按钮上
        bool OverlayWantsMouse(float x, float y) const {
            if (collapseProg_ <= 0.05f) return false;
            return expandBtnEnabled_ && expandBtnRect_.width > 1.0f && expandBtnRect_.Contains(x, y);
        }
        void OverlayMouseMove(float x, float y) {
            bool h = OverlayWantsMouse(x, y);
            if (h != hoverExpand_) { hoverExpand_ = h; RequestExpandButtonDamage(); }
        }
        void OverlayMouseLeave() { if (hoverExpand_) { hoverExpand_ = false; RequestExpandButtonDamage(); } }
        void OverlayMouseDown(float x, float y) {
            if (OverlayWantsMouse(x, y)) {
                hoverExpand_ = false;
                Expand();            // 该侧尺寸从 0 带缓动地回到最小极限值
            }
        }
        void StartCollapseAnim() { collapseFrom_ = collapseProg_; collapseT_ = 0.0f; InvalidateLayout(); RequestRepaint(); }

        void RequestSplitterDamage() {
            RequestRepaint(Rect(splitterRect_.x - 5.0f, splitterRect_.y - 5.0f,
                splitterRect_.width + 10.0f, splitterRect_.height + 10.0f));
        }
        void RequestExpandButtonDamage() {
            if (expandBtnRect_.width <= 0.0f || expandBtnRect_.height <= 0.0f) return;
            RequestRepaint(Rect(expandBtnRect_.x - 4.0f, expandBtnRect_.y - 4.0f,
                expandBtnRect_.width + 8.0f, expandBtnRect_.height + 8.0f));
        }

        void DrawOverlay(ID2D1RenderTarget* rt) {
            if (!rt) return;
            const Rect& fr = arrangedRect_;
            bool vert = (orientation_ == Orientation::Vertical);

            // (1)(2) 拖动到边缘附近的"即将折叠"覆盖层：半透明强调色 + 指向折叠方向的箭头，画在内容之上
            if (collapseEnabled_ && collapseHint_ != 0 && hintProgress_ > 0.01f) {
                Rect pane = (collapseHint_ == 1)
                    ? (vert ? Rect(fr.x, fr.y, max(0.0f, splitterRect_.x - fr.x), fr.height)
                            : Rect(fr.x, fr.y, fr.width, max(0.0f, splitterRect_.y - fr.y)))
                    : (vert ? Rect(splitterRect_.x + splitterRect_.width, fr.y, max(0.0f, fr.x + fr.width - (splitterRect_.x + splitterRect_.width)), fr.height)
                            : Rect(fr.x, splitterRect_.y + splitterRect_.height, fr.width, max(0.0f, fr.y + fr.height - (splitterRect_.y + splitterRect_.height))));
                if (pane.width > 0.5f && pane.height > 0.5f) {
                    D2D1_COLOR_F oc = hoverColor_.ToD2D();
                    oc.a = min(0.65f, oc.a * 2.4f) * hintProgress_;
                    if (!hintBrush_) rt->CreateSolidColorBrush(oc, hintBrush_.GetAddressOf());
                    else hintBrush_->SetColor(oc);
                    if (hintBrush_) rt->FillRoundedRectangle(D2D1::RoundedRect(pane.ToD2D(), 4.0f, 4.0f), hintBrush_.Get());
                    if (!expandArrowBrush_) rt->CreateSolidColorBrush(expandArrowColor_.ToD2D(), expandArrowBrush_.GetAddressOf());
                    else expandArrowBrush_->SetColor(expandArrowColor_.ToD2D());
                    if (expandArrowBrush_) {
                        float arm = max(7.0f, min(pane.width, pane.height) * 0.10f);
                        DrawChevron(rt, expandArrowBrush_.Get(), pane.x + pane.width * 0.5f, pane.y + pane.height * 0.5f, arm,
                                    collapseHint_ == 1 ? (vert ? -1 : -2) : (vert ? 1 : 2), hintProgress_);
                    }
                }
            }

            // (4)(5) 折叠后的小按钮：圆角浅灰 + 箭头指展开方向 + 悬停缓动，同样画在内容之上
            float fade = clamp(collapseProg_, 0.0f, 1.0f);
            if (collapseActive() && fade > 0.02f && expandBtnRect_.width > 1.0f) {
                const float hover = expandBtnEnabled_ ? expandBtnHover_ : 0.0f;
                D2D1_COLOR_F bc = expandBtnEnabled_
                    ? D2D1::ColorF(
                        expandBtnColor_.r + (expandBtnHoverColor_.r - expandBtnColor_.r) * hover,
                        expandBtnColor_.g + (expandBtnHoverColor_.g - expandBtnColor_.g) * hover,
                        expandBtnColor_.b + (expandBtnHoverColor_.b - expandBtnColor_.b) * hover,
                        (expandBtnColor_.a + (expandBtnHoverColor_.a - expandBtnColor_.a) * hover) * fade)
                    : D2D1::ColorF(0.86f, 0.86f, 0.86f, 0.95f * fade);
                if (!expandBtnBrush_) rt->CreateSolidColorBrush(bc, expandBtnBrush_.GetAddressOf());
                else expandBtnBrush_->SetColor(bc);
                float rad = min(expandBtnRect_.width, expandBtnRect_.height) * 0.5f;
                if (expandBtnBrush_) rt->FillRoundedRectangle(D2D1::RoundedRect(expandBtnRect_.ToD2D(), rad, rad), expandBtnBrush_.Get());
                D2D1_COLOR_F bd = splitterColor_.ToD2D(); bd.a *= fade;
                if (!expandBtnEnabled_) bd = D2D1::ColorF(0.70f, 0.70f, 0.70f, 0.75f * fade);
                if (!btnBorderBrush_) rt->CreateSolidColorBrush(bd, btnBorderBrush_.GetAddressOf());
                else btnBorderBrush_->SetColor(bd);
                if (btnBorderBrush_) rt->DrawRoundedRectangle(D2D1::RoundedRect(expandBtnRect_.ToD2D(), rad, rad), btnBorderBrush_.Get(), 1.0f);
                D2D1_COLOR_F ac = expandBtnEnabled_ ? expandArrowColor_.ToD2D() : D2D1::ColorF(0.55f, 0.55f, 0.55f, 0.85f);
                ac.a *= fade;
                if (!expandArrowBrush_) rt->CreateSolidColorBrush(ac, expandArrowBrush_.GetAddressOf());
                else expandArrowBrush_->SetColor(ac);
                if (expandArrowBrush_) {
                    DrawChevron(rt, expandArrowBrush_.Get(),
                                expandBtnRect_.x + expandBtnRect_.width * 0.5f,
                                expandBtnRect_.y + expandBtnRect_.height * 0.5f, 4.5f,
                                (collapseSide_ == 1) ? (vert ? 1 : 2) : (vert ? -1 : -2), fade);
                }
            }
        }
        // dir: -2=上 -1=左 1=右 2=下；alphaScale 用于淡入淡出
        void DrawChevron(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, float cx, float cy, float e, int dir, float alphaScale) {
            if (!br) return;
            D2D1_COLOR_F c = br->GetColor();
            c.a *= clamp(alphaScale, 0.0f, 1.0f);
            br->SetColor(c);
            const float k = 0.72f;
            if (dir == -1)      { rt->DrawLine(D2D1::Point2F(cx + e * k, cy - e), D2D1::Point2F(cx - e * k, cy), br, 2.0f);
                                  rt->DrawLine(D2D1::Point2F(cx - e * k, cy), D2D1::Point2F(cx + e * k, cy + e), br, 2.0f); }
            else if (dir == 1)  { rt->DrawLine(D2D1::Point2F(cx - e * k, cy - e), D2D1::Point2F(cx + e * k, cy), br, 2.0f);
                                  rt->DrawLine(D2D1::Point2F(cx + e * k, cy), D2D1::Point2F(cx - e * k, cy + e), br, 2.0f); }
            else if (dir == -2) { rt->DrawLine(D2D1::Point2F(cx - e, cy + e * k), D2D1::Point2F(cx, cy - e * k), br, 2.0f);
                                  rt->DrawLine(D2D1::Point2F(cx, cy - e * k), D2D1::Point2F(cx + e, cy + e * k), br, 2.0f); }
            else                { rt->DrawLine(D2D1::Point2F(cx - e, cy - e * k), D2D1::Point2F(cx, cy + e * k), br, 2.0f);
                                  rt->DrawLine(D2D1::Point2F(cx, cy + e * k), D2D1::Point2F(cx + e, cy - e * k), br, 2.0f); }
        }
        // 两栏像素长度：折叠进度 p 让对应那一侧从当前值线性收敛到 0（折叠 p:0→1 / 展开 p:1→0）
        //   collapseSide_ 在折叠与展开两个方向都保持有效，这样展开才有缓动。
        float ClampFirstLen(float desired, float usable) const {
            if (usable <= 0.0f) return 0.0f;
            const float minTotal = minFirst_ + minSecond_;
            if (minTotal > usable && minTotal > 0.0f)
                return usable * (minFirst_ / minTotal);
            const float lo = minFirst_;
            const float hi = max(lo, usable - minSecond_);
            return clamp(desired, lo, hi);
        }

        void PaneLengths(float total, float& firstLen, float& secondLen) const {
            float usable = max(0.0f, total - splitterW_);
            const float nf = ClampFirstLen(ratio_ * usable, usable);
            const float ns = max(0.0f, usable - nf);
            const float p = clamp(collapseProg_, 0.0f, 1.0f);
            if (collapseSide_ == 1) { firstLen = max(0.0f, nf * (1.0f - p)); secondLen = max(0.0f, usable - firstLen); return; }
            if (collapseSide_ == 2) { secondLen = max(0.0f, ns * (1.0f - p)); firstLen  = max(0.0f, usable - secondLen); return; }
            firstLen = nf; secondLen = ns;
        }
        float EasedSwitchProgress() const {
            return EaseValue(switchEasing_, clamp(switchProgress_, 0.0f, 1.0f));
        }
        void ApplyPaneState(int side) {
            switching_ = false;
            switchProgress_ = 1.0f;
            if (side == 1) {
                collapsedFirst_ = false;
                collapsedSecond_ = true;
                collapseSide_ = 2;
            }
            else {
                collapsedFirst_ = true;
                collapsedSecond_ = false;
                collapseSide_ = 1;
            }
            collapseProg_ = 1.0f;
            collapseT_ = DefaultCollapseDuration;
            if (first_) first_->InvalidateLayout();
            if (second_) second_->InvalidateLayout();
            InvalidateLayout();
            MarkChildrenDirty();
            ApplyArrange(arrangedRect_);
            CollapsedChanged(GetCollapsedSide());
            ActivePaneChanged(side);
            RequestRepaint();
        }

        void ApplyArrange(const Rect& fr) {
            bool vert = (orientation_ == Orientation::Vertical);
            float total = (vert ? fr.width : fr.height);
            expandBtnEnabled_ = (minFirst_ + minSecond_ <= max(1.0f, total - splitterW_));
            float firstLen = 0.0f, secondLen = 0.0f;
            PaneLengths(total, firstLen, secondLen);
            auto clipTo = [](UIElement* e, const Rect& r) {
                float b = e->GetBleed();
                e->SetClipRect(Rect(r.x - b, r.y - b, r.width + b * 2, r.height + b * 2));
            };
            if (switching_) {
                if (first_) {
                    first_->SetVisibleNoInvalidate(true);
                    first_->Measure(Size(fr.width, fr.height));
                    first_->Arrange(fr);
                    clipTo(first_.get(), fr);
                }
                if (second_) {
                    second_->SetVisibleNoInvalidate(true);
                    second_->Measure(Size(fr.width, fr.height));
                    second_->Arrange(fr);
                    clipTo(second_.get(), fr);
                }
                if (overlay_) overlay_->SetVisibleNoInvalidate(false);
                expandBtnRect_ = Rect(0, 0, 0, 0);
                expandBtnEnabled_ = false;
                return;
            }
            if (overlay_) overlay_->SetVisibleNoInvalidate(true);
            if (vert) {
                if (first_) { Rect r(fr.x, fr.y, firstLen, fr.height); first_->Arrange(r); clipTo(first_.get(), r); }
                splitterRect_ = Rect(fr.x + firstLen, fr.y, splitterW_, fr.height);
                if (second_) { Rect r(fr.x + firstLen + splitterW_, fr.y, secondLen, fr.height); second_->Arrange(r); clipTo(second_.get(), r); }
            }
            else {
                if (first_) { Rect r(fr.x, fr.y, fr.width, firstLen); first_->Arrange(r); clipTo(first_.get(), r); }
                splitterRect_ = Rect(fr.x, fr.y + firstLen, fr.width, splitterW_);
                if (second_) { Rect r(fr.x, fr.y + firstLen + splitterW_, fr.width, secondLen); second_->Arrange(r); clipTo(second_.get(), r); }
            }
            if (overlay_) overlay_->Arrange(fr);   // 覆盖整块 → 画在两栏之上
            // 小按钮位置：贴着被折叠那一侧的外边缘，沿另一轴居中（按 collapseSide_，折叠/展开都停在同一侧）
            if (collapseActive()) {
                const float bw = vert ? expandBtnW_ : expandBtnH_;
                const float bh = vert ? expandBtnH_ : expandBtnW_;
                if (vert) {
                    float by = fr.y + (fr.height - bh) * 0.5f;
                    expandBtnRect_ = (collapseSide_ == 1) ? Rect(fr.x + 3.0f, by, bw, bh)
                                                          : Rect(fr.x + fr.width - bw - 3.0f, by, bw, bh);
                }
                else {
                    float bx = fr.x + (fr.width - bw) * 0.5f;
                    expandBtnRect_ = (collapseSide_ == 1) ? Rect(bx, fr.y + 3.0f, bw, bh)
                                                          : Rect(bx, fr.y + fr.height - bh - 3.0f, bw, bh);
                }
            }
            else expandBtnRect_ = Rect(0, 0, 0, 0);
        }
        void UpdateDrag(float x, float y) {
            bool vert = (orientation_ == Orientation::Vertical);
            float total = (vert ? arrangedRect_.width : arrangedRect_.height);
            float usable = max(1.0f, total - splitterW_);
            float pos = (vert ? x : y) - (vert ? arrangedRect_.x : arrangedRect_.y) - splitterW_ * 0.5f;
            const float firstLen = ClampFirstLen(pos, usable);
            const float r = clamp(firstLen / usable, 0.0f, 1.0f);
            if (fabs(r - ratio_) > 0.0001f) {
                ratio_ = r;
                ApplyArrange(arrangedRect_);
                if (first_) first_->InvalidateLayout();
                if (second_) second_->InvalidateLayout();
                SplitChanged(ratio_);
                RequestRepaint();
            }
            // (1)(2) 提示判据：**指针离该侧边缘的距离**进入阈值 → 该侧"即将折叠"（此时不改内容）
            int hint = 0;
            if (collapseEnabled_) {
                float along = (vert ? x : y) - (vert ? arrangedRect_.x : arrangedRect_.y);
                float span = vert ? arrangedRect_.width : arrangedRect_.height;
                if (along <= collapseThreshold_) hint = 1;
                else if (span - along <= collapseThreshold_) hint = 2;
            }
            if (hint != collapseHint_) { collapseHint_ = hint; RequestRepaint(); }
        }

        Orientation orientation_ = Orientation::Vertical;
        std::shared_ptr<UIElement> first_, second_;
        std::shared_ptr<Overlay> overlay_;
        float ratio_ = 0.35f, splitterW_ = DefaultSplitterWidth;
        float minFirst_ = 0.0f, minSecond_ = 0.0f;
        int defaultSide_ = 1;                         // pane kept when both minimums cannot fit
        bool autoCollapseOnInsufficientSpace_ = true; // collapse the non-default pane automatically
        bool dragging_ = false, hovered_ = false;
        float lastX_ = 0.0f, lastY_ = 0.0f, pressX_ = 0.0f, pressY_ = 0.0f;
        bool collapseEnabled_ = true;
        bool expandBtnEnabled_ = false;
        bool switching_ = false;
        int switchFromSide_ = 0;
        int switchToSide_ = 0;
        float switchProgress_ = 0.0f;
        float switchT_ = 0.0f;
        float switchDuration_ = DefaultSwitchDuration;
        Easing switchEasing_ = Easing::EaseInOut;
        float collapseThreshold_ = DefaultCollapseThreshold;
        int   collapseHint_ = 0;
        bool  collapsedFirst_ = false, collapsedSecond_ = false;
        int   collapseSide_ = 0;    // 正在折叠/展开动画的那一侧（1/2），驱动 PaneLengths；0=无
        float savedRatio_ = 0.35f;
        float collapseProg_ = 0.0f, collapseFrom_ = 0.0f, collapseT_ = 1e9f;
        float hintProgress_ = 0.0f, hintFrom_ = 0.0f, hintT_ = 1e9f, hintTarget_ = 0.0f;
        float expandBtnHover_ = 0.0f, btnFrom_ = 0.0f, btnT_ = 1e9f, btnTarget_ = 0.0f;
        bool  hoverExpand_ = false;
        float expandBtnW_ = DefaultExpandBtnWidth, expandBtnH_ = DefaultExpandBtnHeight;
        Rect  expandBtnRect_{};
        Rect  splitterRect_{};
        Color splitterColor_, hoverColor_;
        Color expandBtnColor_, expandBtnHoverColor_, expandArrowColor_;
        ComPtr<ID2D1SolidColorBrush> splitterBrush_, gripBrush_, hintBrush_, expandBtnBrush_, btnBorderBrush_, expandArrowBrush_;
    };


} // namespace ZufyUI
