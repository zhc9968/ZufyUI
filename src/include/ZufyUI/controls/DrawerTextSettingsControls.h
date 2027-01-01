#pragma once
#include "ZufyUI/controls/NavigationSplitControls.h"

namespace ZufyUI {

    // ============================================================================
    // Drawer —— 侧边抽屉（Overlay / Push / Permanent）
    // ============================================================================
    enum class DrawerSide { Left, Right, Top, Bottom };
    enum class DrawerMode { Overlay, Push, Permanent };

    class Drawer : public Layout {
    private:
        class Scrim : public UIElement {
        public:
            explicit Scrim(Drawer* owner) : owner_(owner) {}
            bool UseCache() const override { return false; }
            Size MeasureOverride(const Size& availableSize) override { return availableSize; }
            void ArrangeOverride(const Rect& finalRect) override { UIElement::ArrangeOverride(finalRect); }
            void Draw(ID2D1RenderTarget* rt) override { if (owner_) owner_->DrawScrim(rt, arrangedRect_); }
            UIElement* HitTest(float x, float y) override {
                if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
                return (owner_ && owner_->ScrimInteractive()) ? this : nullptr;
            }
            void OnMouseDown(float, float) override { if (owner_) owner_->OnScrimPressed(); }
            void RefreshChildren() override { childrenDirty_ = false; childrenView_.clear(); }
            const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
            void AttachWindowRecursive(Window* w) override { windowId_ = WindowIdOf(w); }
            void ReleaseDeviceResources() override {}
        private:
            Drawer* owner_ = nullptr;
        };

        class PanelHost : public UIElement {
        public:
            explicit PanelHost(Drawer* owner) : owner_(owner) {}
            ~PanelHost() override {
                if (content_ && content_->GetParent() == this) content_->SetParent(nullptr);
            }
            bool UseCache() const override { return false; }
            void SetContent(std::shared_ptr<UIElement> content) {
                if (content_ == content) return;
                if (content && !CanAdoptChild(content.get())) return;
                auto previous = std::move(content_);
                content_.reset();
                childrenView_.clear();
                MarkChildrenDirty();
                if (previous && previous->GetParent() == this) previous->SetParent(nullptr);
                content_ = std::move(content);
                if (content_) content_->SetParent(this);
                MarkChildrenDirty();
                InvalidateLayout();
                RequestRepaint();
            }
            Size MeasureOverride(const Size& availableSize) override {
                float w = availableSize.width == FLT_MAX ? 0.0f : availableSize.width;
                float h = availableSize.height == FLT_MAX ? 0.0f : availableSize.height;
                if (owner_ && content_) {
                    Thickness p = owner_->PanelPadding();
                    content_->Measure(Size(max(0.0f, w - p.left - p.right),
                                          max(0.0f, h - p.top - p.bottom)));
                }
                return Size(w, h);
            }
            void ArrangeOverride(const Rect& finalRect) override {
                UIElement::ArrangeOverride(finalRect);
                if (!content_) return;
                Thickness p = owner_ ? owner_->PanelPadding() : Thickness();
                content_->Arrange(Rect(finalRect.x + p.left, finalRect.y + p.top,
                    max(0.0f, finalRect.width - p.left - p.right),
                    max(0.0f, finalRect.height - p.top - p.bottom)));
            }
            void Draw(ID2D1RenderTarget* rt) override { if (owner_) owner_->DrawPanelSurface(rt, arrangedRect_); }
            UIElement* HitTest(float x, float y) override {
                if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
                if (content_) { if (UIElement* hit = content_->HitTest(x, y)) return hit; }
                return this;
            }
            void RefreshChildren() override {
                if (!childrenDirty_) return;
                childrenDirty_ = false;
                childrenView_.clear();
                if (content_) childrenView_.push_back(content_.get());
            }
            const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
            void AttachWindowRecursive(Window* w) override {
                windowId_ = WindowIdOf(w);
                if (content_) content_->AttachWindowRecursive(w);
            }
            void UpdateAnimation(float dt) override { if (content_) content_->TickAnimation(dt); }
            bool HasActiveAnimation() const override {
                return content_ && content_->IsAnimationTickEligible() && content_->HasActiveAnimation();
            }
        private:
            Drawer* owner_ = nullptr;
            std::shared_ptr<UIElement> content_;
        };

        class ContentFrame : public UIElement {
        public:
            explicit ContentFrame(Drawer* owner) : owner_(owner) {}
            bool UseCache() const override { return false; }
            Size MeasureOverride(const Size& availableSize) override { return availableSize; }
            void ArrangeOverride(const Rect& finalRect) override { UIElement::ArrangeOverride(finalRect); }
            void Draw(ID2D1RenderTarget* rt) override { if (owner_) owner_->DrawContentBorder(rt, arrangedRect_); }
            UIElement* HitTest(float, float) override { return nullptr; }
            void RefreshChildren() override { childrenDirty_ = false; childrenView_.clear(); }
            const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
            void AttachWindowRecursive(Window* w) override { windowId_ = WindowIdOf(w); }
            void ReleaseDeviceResources() override {}
        private:
            Drawer* owner_ = nullptr;
        };

        std::shared_ptr<UIElement> content_;
        std::shared_ptr<UIElement> panel_;
        std::shared_ptr<Scrim> scrim_;
        std::shared_ptr<PanelHost> panelHost_;
        std::shared_ptr<ContentFrame> contentFrame_;
        FloatAnimation progress_;
        DrawerSide side_ = DrawerSide::Left;
        DrawerMode mode_ = DrawerMode::Overlay;
        bool openRequested_ = false;
        float panelSize_ = DefaultPanelSize;
        float panelMin_ = 0.0f;
        float panelMax_ = FLT_MAX;
        Thickness panelPadding_{ 16.0f, 16.0f, 16.0f, 16.0f };
        float panelCorner_ = 8.0f;
        Color panelBgColor_;
        Color panelBorderColor_;
        Color scrimColor_;
        bool contentBorder_ = true;
        Color contentBorderColor_;
        float contentBorderCorner_ = 8.0f;
        Rect contentRect_{};
        bool panelShadow_ = true;
        Color panelShadowColor_;
        float scrimOpacity_ = 1.0f;
        bool modal_ = true;
        bool dismissOnScrim_ = true;
        bool dismissOnEscape_ = true;
        float animDuration_ = DefaultAnimationDuration;
        Easing easing_ = Easing::EaseOut;
        std::shared_ptr<UIElement> focusOnOpen_;
        int escapeHandlerId_ = 0;
        ComPtr<ID2D1SolidColorBrush> panelBgBrush_, panelBorderBrush_, scrimBrush_, contentBorderBrush_;

        float PanelLength(float totalW, float totalH) const {
            float total = (side_ == DrawerSide::Left || side_ == DrawerSide::Right) ? totalW : totalH;
            float len = panelSize_;
            if (panelMin_ > 0.0f) len = max(len, panelMin_);
            if (panelMax_ < FLT_MAX) len = min(len, panelMax_);
            if (total > 0.0f) len = min(len, total);
            return max(0.0f, len);
        }
        Size PanelSizeFor(float w, float h) const {
            float len = PanelLength(w, h);
            return (side_ == DrawerSide::Left || side_ == DrawerSide::Right)
                ? Size(len, h) : Size(w, len);
        }
        bool IsOpenTarget() const { return mode_ == DrawerMode::Permanent || openRequested_; }
        bool ScrimInteractive() const {
            return mode_ == DrawerMode::Overlay && modal_ && progress_.Value() > 0.001f;
        }
        void RemoveEscapeHandler() {
            if (escapeHandlerId_) {
                if (Window* w = GetWindow()) w->RemoveKeyHandler(escapeHandlerId_);
                escapeHandlerId_ = 0;
            }
        }
        void UpdateEscapeHandler() {
            bool want = dismissOnEscape_ && mode_ != DrawerMode::Permanent && openRequested_;
            Window* w = GetWindow();
            if (want && w && !escapeHandlerId_) {
                escapeHandlerId_ = w->AddKeyHandler([this](int vk) {
                    if (vk == VK_ESCAPE && openRequested_ && mode_ != DrawerMode::Permanent) {
                        Close();
                        return true;
                    }
                    return false;
                    });
            }
            else if (!want) {
                RemoveEscapeHandler();
            }
        }
        void FocusOnOpen() {
            if (auto w = GetWindow()) {
                if (focusOnOpen_) w->FocusElement(focusOnOpen_.get());
            }
        }
        static void InvalidateLayoutTree(UIElement* element) {
            if (!element) return;
            element->RefreshChildren();
            for (UIElement* child : element->GetChildren()) {
                if (child) InvalidateLayoutTree(child);
            }
            element->InvalidateLayout();
        }
        void InvalidateContentLayout() {
            InvalidateLayoutTree(content_.get());
            InvalidateLayoutTree(panelHost_.get());
            InvalidateLayoutTree(contentFrame_.get());
            InvalidateLayout();
            RequestRepaint();
        }
        void FinishTransition() {
            if (openRequested_) {
                FocusOnOpen();
                Opened();
            }
            else {
                Closed();
            }
            UpdateEscapeHandler();
            InvalidateContentLayout();
            ApplyArrange(arrangedRect_);
            RequestRepaint();
        }
        void ApplyArrange(const Rect& r) {
            if (!(r.width > 0.0f && r.height > 0.0f)) return;
            const float t = clamp(progress_.Value(), 0.0f, 1.0f);
            const float plen = PanelLength(r.width, r.height);
            float cx = r.x, cy = r.y, cw = r.width, ch = r.height;
            if (mode_ != DrawerMode::Overlay) {
                if (side_ == DrawerSide::Left) {
                    cx = r.x + plen * t;
                    cw = max(0.0f, r.width - plen * t);
                }
                else if (side_ == DrawerSide::Right) {
                    cw = max(0.0f, r.width - plen * t);
                }
                else if (side_ == DrawerSide::Top) {
                    cy = r.y + plen * t;
                    ch = max(0.0f, r.height - plen * t);
                }
                else {
                    ch = max(0.0f, r.height - plen * t);
                }
            }
            const Rect contentRect(cx, cy, cw, ch);
            contentRect_ = contentRect;
            if (content_) content_->Arrange(contentRect);
            if (scrim_) scrim_->Arrange(r);
            if (contentFrame_) contentFrame_->Arrange(contentRect);
            Rect pr = r;
            switch (side_) {
            case DrawerSide::Left:   pr = Rect(r.x - plen * (1.0f - t), r.y, plen, r.height); break;
            case DrawerSide::Right:  pr = Rect(r.x + r.width - plen * t, r.y, plen, r.height); break;
            case DrawerSide::Top:    pr = Rect(r.x, r.y - plen * (1.0f - t), r.width, plen); break;
            case DrawerSide::Bottom: pr = Rect(r.x, r.y + r.height - plen * t, r.width, plen); break;
            }
            if (panelHost_) panelHost_->Arrange(pr);
            if (scrim_) {
                bool show = mode_ == DrawerMode::Overlay && t > 0.001f &&
                    (modal_ || scrimColor_.a * scrimOpacity_ > 0.001f);
                scrim_->SetVisibleNoInvalidate(show);
            }
            if (contentFrame_) {
                bool show = contentBorder_ && content_ && mode_ == DrawerMode::Overlay && t > 0.001f;
                contentFrame_->SetVisibleNoInvalidate(show);
            }
            if (panelHost_) {
                panelHost_->SetVisibleNoInvalidate(t > 0.001f || mode_ == DrawerMode::Permanent);
            }
        }
        void DrawScrim(ID2D1RenderTarget* rt, const Rect& r);
        void DrawPanelSurface(ID2D1RenderTarget* rt, const Rect& r);
        void DrawContentBorder(ID2D1RenderTarget* rt, const Rect& r);

    public:
        std::wstring_view GetStyleControlType() const override { return L"Drawer"; }
        inline static float DefaultPanelSize = 320.0f;
        inline static float DefaultAnimationDuration = 0.22f;

        ZSignal<bool> OpenChanged;
        ZSignal<> Opened;
        ZSignal<> Closed;
        ZSignal<> ScrimClicked;

        Drawer() {
            fillWidth_ = true;
            fillHeight_ = true;
            panelBgColor_ = ThemeManager::AppTheme().Get(ThemeRole::SurfaceRaised);
            panelBorderColor_ = ThemeManager::AppTheme().Get(ThemeRole::Border);
            scrimColor_ = ThemeManager::AppTheme().Get(ThemeRole::Overlay);
            contentBorderColor_ = ThemeManager::AppTheme().Get(ThemeRole::Border);
            panelShadowColor_ = ThemeManager::AppTheme().Get(ThemeRole::Shadow);
            panelCorner_ = ThemeManager::AppTheme().cornerRadius;
            contentBorderCorner_ = ThemeManager::AppTheme().cornerRadius;
            progress_.Snap(0.0f);
            Animations().Add(&progress_);
            scrim_ = std::make_shared<Scrim>(this);
            scrim_->SetParent(this);
            scrim_->SetVisibleNoInvalidate(false);
            contentFrame_ = std::make_shared<ContentFrame>(this);
            contentFrame_->SetParent(this);
            contentFrame_->SetVisibleNoInvalidate(false);
            panelHost_ = std::make_shared<PanelHost>(this);
            panelHost_->SetParent(this);
            panelHost_->SetVisibleNoInvalidate(false);
            MarkChildrenDirty();
        }
        ~Drawer() override {
            RemoveEscapeHandler();
            if (content_ && content_->GetParent() == this) content_->SetParent(nullptr);
            if (panel_ && panel_->GetParent() == this) panel_->SetParent(nullptr);
            if (scrim_ && scrim_->GetParent() == this) scrim_->SetParent(nullptr);
            if (contentFrame_ && contentFrame_->GetParent() == this) contentFrame_->SetParent(nullptr);
            if (panelHost_ && panelHost_->GetParent() == this) panelHost_->SetParent(nullptr);
        }

        void SetContent(std::shared_ptr<UIElement> content) {
            if (content_ == content) return;
            if (content && !CanAdoptChild(content.get())) return;
            auto previous = std::move(content_);
            content_.reset();
            childrenView_.clear();
            MarkChildrenDirty();
            if (previous && previous->GetParent() == this) previous->SetParent(nullptr);
            content_ = std::move(content);
            if (content_) content_->SetParent(this);
            MarkChildrenDirty();
            InvalidateLayout();
            RequestRepaint();
        }
        std::shared_ptr<UIElement> GetContent() const { return content_; }

        void SetPanel(std::shared_ptr<UIElement> panel) {
            if (panel_ == panel) return;
            if (panel && !CanAdoptChild(panel.get())) return;
            auto previous = std::move(panel_);
            panel_.reset();
            if (previous && previous->GetParent() == this) previous->SetParent(nullptr);
            panel_ = std::move(panel);
            if (panelHost_) panelHost_->SetContent(panel_);
            MarkChildrenDirty();
            InvalidateLayout();
            RequestRepaint();
        }
        std::shared_ptr<UIElement> GetPanel() const { return panel_; }

        void SetSide(DrawerSide side) {
            if (side_ == side) return;
            side_ = side;
            InvalidateLayout();
            ApplyArrange(arrangedRect_);
            RequestRepaint();
        }
        DrawerSide GetSide() const { return side_; }

        void SetMode(DrawerMode mode) {
            if (mode_ == mode) return;
            mode_ = mode;
            if (mode_ == DrawerMode::Permanent) {
                const bool changed = !openRequested_;
                openRequested_ = true;
                progress_.Snap(1.0f);
                UpdateEscapeHandler();
                if (changed) OpenChanged(true);
                InvalidateLayout();
                FinishTransition();
            }
            else {
                UpdateEscapeHandler();
                InvalidateLayout();
                ApplyArrange(arrangedRect_);
                RequestRepaint();
            }
        }
        DrawerMode GetMode() const { return mode_; }

        void SetPanelSize(float px) {
            px = max(0.0f, px);
            if (panelSize_ == px) return;
            panelSize_ = px;
            InvalidateLayout();
            ApplyArrange(arrangedRect_);
            RequestRepaint();
        }
        float GetPanelSize() const { return panelSize_; }
        void SetPanelMinSize(float px) { panelMin_ = max(0.0f, px); InvalidateLayout(); }
        void SetPanelMaxSize(float px) { panelMax_ = max(0.0f, px); InvalidateLayout(); }

        void SetPanelPadding(const Thickness& t) {
            panelPadding_ = t;
            if (panelHost_) panelHost_->InvalidateLayout();
            InvalidateLayout();
            RequestRepaint();
        }
        Thickness PanelPadding() const { return panelPadding_; }
        void SetPanelCornerRadius(float r) { panelCorner_ = max(0.0f, r); RequestRepaint(); }
        void SetPanelBackgroundColor(Color c) { MarkUserColor(); panelBgColor_ = c; RequestRepaint(); }
        void SetPanelBorderColor(Color c) { MarkUserColor(); panelBorderColor_ = c; RequestRepaint(); }
        void SetPanelShadow(bool on) { panelShadow_ = on; RequestRepaint(); }
        void SetPanelShadowColor(Color c) { MarkUserColor(); panelShadowColor_ = c; RequestRepaint(); }
        void SetContentBorder(bool on) { contentBorder_ = on; ApplyArrange(arrangedRect_); RequestRepaint(); }
        void SetContentBorderColor(Color c) { MarkUserColor(); contentBorderColor_ = c; RequestRepaint(); }
        void SetContentBorderCornerRadius(float r) { contentBorderCorner_ = max(0.0f, r); RequestRepaint(); }

        void SetScrimColor(Color c) {
            MarkUserColor();
            scrimColor_ = c;
            ApplyArrange(arrangedRect_);
            RequestRepaint();
        }
        void SetScrimOpacity(float a) {
            scrimOpacity_ = clamp(a, 0.0f, 1.0f);
            ApplyArrange(arrangedRect_);
            RequestRepaint();
        }
        void SetModal(bool on) { modal_ = on; ApplyArrange(arrangedRect_); RequestRepaint(); }
        bool IsModal() const { return modal_; }
        void SetDismissOnScrimClick(bool on) { dismissOnScrim_ = on; }
        void SetDismissOnEscape(bool on) { dismissOnEscape_ = on; UpdateEscapeHandler(); }
        void SetFocusOnOpen(std::shared_ptr<UIElement> focusTarget) { focusOnOpen_ = std::move(focusTarget); }

        void SetAnimationDuration(float seconds) { animDuration_ = max(0.0f, seconds); }
        void SetAnimationEasing(Easing easing) { easing_ = easing; }

        void SetOpen(bool open, bool animate = true) {
            if (mode_ == DrawerMode::Permanent) {
                if (!openRequested_) {
                    openRequested_ = true;
                    progress_.Snap(1.0f);
                    OpenChanged(true);
                    FinishTransition();
                }
                return;
            }
            if (openRequested_ == open) return;
            openRequested_ = open;
            OpenChanged(open);
            UpdateEscapeHandler();
            InvalidateContentLayout();
            ApplyArrange(arrangedRect_);
            if (!animate || animDuration_ <= 0.0f) {
                progress_.Snap(open ? 1.0f : 0.0f);
                FinishTransition();
                return;
            }
            progress_.SetOnComplete([this]() { FinishTransition(); });
            if (!progress_.To(open ? 1.0f : 0.0f, animDuration_, easing_)) {
                FinishTransition();
            }
        }
        void Open() { SetOpen(true); }
        void Close() { SetOpen(false); }
        void Toggle() { SetOpen(!openRequested_); }

        bool IsOpen() const { return IsOpenTarget(); }
        bool IsAnimating() const { return progress_.Active(); }
        float GetOpenProgress() const { return progress_.Value(); }

        void ApplyTheme(const Theme& t) {
            if (!IsThemeManaged()) return;
            SetPanelBackgroundColor(t.Get(ThemeRole::SurfaceRaised));
            SetPanelBorderColor(t.Get(ThemeRole::Border));
            SetPanelShadowColor(t.Get(ThemeRole::Shadow));
            SetContentBorderColor(t.Get(ThemeRole::Border));
            SetScrimColor(t.Get(ThemeRole::Overlay));
            SetPanelCornerRadius(t.cornerRadius);
            SetContentBorderCornerRadius(t.cornerRadius);
        }

        bool UseCache() const override { return false; }
        Size MeasureOverride(const Size& availableSize) override {
            float w = width_ > 0.0f ? width_ : (availableSize.width != FLT_MAX ? availableSize.width : 800.0f);
            float h = height_ > 0.0f ? height_ : (availableSize.height != FLT_MAX ? availableSize.height : 600.0f);
            float plen = PanelLength(w, h);
            float cw = w, ch = h;
            if (mode_ != DrawerMode::Overlay && IsOpenTarget()) {
                if (side_ == DrawerSide::Left || side_ == DrawerSide::Right) cw = max(0.0f, w - plen);
                else ch = max(0.0f, h - plen);
            }
            if (content_) content_->Measure(Size(cw, ch));
            if (scrim_) scrim_->Measure(Size(w, h));
            if (contentFrame_) contentFrame_->Measure(Size(w, h));
            if (panelHost_) panelHost_->Measure(PanelSizeFor(w, h));
            return Size(w, h);
        }
        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            ApplyArrange(arrangedRect_);
        }
        void Draw(ID2D1RenderTarget*) override {}
        void OnAnimationUpdate(float) override { ApplyArrange(arrangedRect_); }
        void UpdateAnimation(float dt) override {
            UIElement::UpdateAnimation(dt);
            if (content_) content_->TickAnimation(dt);
            if (panelHost_) panelHost_->TickAnimation(dt);
        }
        bool HasActiveAnimation() const override {
            return UIElement::HasActiveAnimation() ||
                (content_ && content_->IsAnimationTickEligible() && content_->HasActiveAnimation()) ||
                (panelHost_ && panelHost_->IsAnimationTickEligible() && panelHost_->HasActiveAnimation());
        }
        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            if (panelHost_ && panelHost_->IsVisible()) {
                if (UIElement* hit = panelHost_->HitTest(x, y)) return hit;
            }
            if (scrim_ && scrim_->IsVisible()) {
                if (UIElement* hit = scrim_->HitTest(x, y)) return hit;
            }
            if (content_) {
                if (UIElement* hit = content_->HitTest(x, y)) return hit;
                return this;
            }
            return nullptr;
        }
        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            if (content_) childrenView_.push_back(content_.get());
            if (scrim_) childrenView_.push_back(scrim_.get());
            if (contentFrame_) childrenView_.push_back(contentFrame_.get());
            if (panelHost_) childrenView_.push_back(panelHost_.get());
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
        void AttachWindowRecursive(Window* w) override {
            if (w != GetWindow()) RemoveEscapeHandler();
            windowId_ = WindowIdOf(w);
            if (content_) content_->AttachWindowRecursive(w);
            if (scrim_) scrim_->AttachWindowRecursive(w);
            if (contentFrame_) contentFrame_->AttachWindowRecursive(w);
            if (panelHost_) panelHost_->AttachWindowRecursive(w);
            UpdateEscapeHandler();
        }
        void ReleaseDeviceResources() override {
            panelBgBrush_.Reset();
            panelBorderBrush_.Reset();
            scrimBrush_.Reset();
            contentBorderBrush_.Reset();
        }
        void OnScrimPressed() {
            ScrimClicked();
            if (dismissOnScrim_) Close();
        }
    };

    inline void Drawer::DrawScrim(ID2D1RenderTarget* rt, const Rect& r) {
        if (!rt || mode_ != DrawerMode::Overlay) return;
        StyleSnapshot defaults;
        defaults.values[StyleTokens::BackgroundFill] =
            StyleFill::Solid(scrimColor_);
        defaults.values[StyleTokens::Opacity] = 1.0f;
        StyleSnapshot style = ResolveElementStyle(
            this, L"scrim", StyleState::Normal, defaults);
        const float radius = min(contentBorderCorner_, min(r.width, r.height) * 0.5f);
        PaintStyleFill(rt, r, StyleCorners(radius),
            style.GetFill(StyleTokens::BackgroundFill,
                StyleFill::Solid(scrimColor_)),
            scrimOpacity_ * progress_.Value() *
                style.GetFloat(StyleTokens::Opacity, 1.0f));
    }

    inline void Drawer::DrawPanelSurface(ID2D1RenderTarget* rt, const Rect& r) {
        if (!rt || r.width <= 0.0f || r.height <= 0.0f) return;
        float t = progress_.Value();
        if (t <= 0.001f && mode_ != DrawerMode::Permanent) return;
        StyleSnapshot defaults;
        defaults.values[StyleTokens::BackgroundFill] =
            StyleFill::Solid(panelBgColor_);
        defaults.values[StyleTokens::BorderColor] = panelBorderColor_;
        defaults.values[StyleTokens::BorderWidth] = 1.0f;
        defaults.values[StyleTokens::CornerRadius] =
            StyleCorners(min(panelCorner_, min(r.width, r.height) * 0.5f));
        defaults.values[StyleTokens::Opacity] = 1.0f;
        StyleSnapshot style = ResolveElementStyle(
            this, L"panel", StyleState::Normal, defaults);
        float radius = style.GetCorners(
            StyleTokens::CornerRadius,
            StyleCorners(min(panelCorner_, min(r.width, r.height) * 0.5f))).Maximum();
        if (panelShadow_ && t > 0.001f) {
            detail::DrawSoftShadow(rt, r.ToD2D(), radius, 0.0f, 0.0f, 10.0f,
                panelShadowColor_.ToD2D(), 24, t);
        }
        PaintStyleFill(rt, r,
            style.GetCorners(StyleTokens::CornerRadius, StyleCorners(radius)),
            style.GetFill(StyleTokens::BackgroundFill,
                StyleFill::Solid(panelBgColor_)),
            style.GetFloat(StyleTokens::Opacity, 1.0f) * t *
                GetEffectiveSurfaceOpacity(style));
        StrokeStyleBorder(rt, r,
            style.GetCorners(StyleTokens::CornerRadius, StyleCorners(radius)),
            style.GetColor(StyleTokens::BorderColor, panelBorderColor_),
            style.GetFloat(StyleTokens::BorderWidth, 1.0f),
            style.GetFloat(StyleTokens::Opacity, 1.0f) * t);
    }

    inline void Drawer::DrawContentBorder(ID2D1RenderTarget* rt, const Rect& r) {
        if (!rt || !contentBorder_ || mode_ != DrawerMode::Overlay || r.width <= 0.0f || r.height <= 0.0f) return;
        StyleSnapshot defaults;
        defaults.values[StyleTokens::BorderColor] = contentBorderColor_;
        defaults.values[StyleTokens::BorderWidth] = 1.0f;
        defaults.values[StyleTokens::CornerRadius] =
            StyleCorners(min(contentBorderCorner_, min(r.width, r.height) * 0.5f));
        StyleSnapshot style = ResolveElementStyle(
            this, L"content-border", StyleState::Normal, defaults);
        StrokeStyleBorder(rt, r,
            style.GetCorners(StyleTokens::CornerRadius,
                StyleCorners(min(contentBorderCorner_, min(r.width, r.height) * 0.5f))),
            style.GetColor(StyleTokens::BorderColor, contentBorderColor_),
            style.GetFloat(StyleTokens::BorderWidth, 1.0f));
    }

    // ============================================================================
    // TextEdit —— 多行文本编辑器 / 查看器（对标 Qt 的 QPlainTextEdit / QTextEdit）
    //   * 多行、可选行号、可选换行、Tab 缩进（空格数）、只读模式
    //   * 跨行选择、光标（按 行/列 或 字符索引）、剪贴板、撤销/重做、查找
    //   * 字体 / 颜色（正文 / 背景 / 选择 / 行号 / 当前行 / 光标）
    //   * 只读富文本：SetRichText（每行若干 Run，可各自字体/颜色/下划线）
    // ============================================================================
    struct TextRun {
        std::wstring text;
        FontSpec font;                                     // 空 familyName 用基字体
        Color color = Color::FromArgb(255, 30, 30, 30);
        bool underline = false;
    };

    class TextEdit : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"TextEdit"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (focused_) state |= StyleState::Focused;
            if (hovered_) state |= StyleState::Hover;
            return state;
        }
        AccessibleRole DefaultAccessibleRole() const override { return readOnly_ ? AccessibleRole::Document : AccessibleRole::Edit; }
        std::wstring DefaultAccessibleName() const override { return placeholder_.empty() ? L"TextEdit" : placeholder_; }
        std::wstring GetAccessibleValue() const override { return ToPlainText(); }
        void SetAccessibleValue(const std::wstring& s) override { if (!readOnly_) SetPlainText(s); }
        bool IsAccessibleReadOnly() const override { return readOnly_; }

        enum class WrapMode { NoWrap, WidgetWidth };
        struct SyntaxSpan {
            int start = 0;
            int length = 0;
            Color color;
        };

        inline static FontSpec DefaultFont = [] { FontSpec s; s.familyName = L"Consolas"; s.size = 14.0f; return s; }();
        inline static float DefaultWidth = 320.0f;
        inline static float DefaultHeight = 160.0f;
        inline static Color DefaultTextColor = Color::FromArgb(255, 30, 30, 30);
        inline static Color DefaultBgColor = Color::FromArgb(255, 255, 255, 255);
        inline static Color DefaultSelectionColor = Color::FromArgb(120, 0, 120, 215);
        inline static Color DefaultGutterTextColor = Color::FromArgb(255, 130, 130, 130);
        inline static Color DefaultGutterBgColor = Color::FromArgb(255, 245, 245, 245);
        inline static Color DefaultCurrentLineColor = Color::FromArgb(30, 0, 120, 215);
        inline static Color DefaultCursorColor = Color::FromArgb(255, 20, 20, 20);
        inline static Color DefaultBorderColor = Color::FromArgb(255, 210, 210, 210);
        inline static float DefaultTabSize = 4.0f;

        ZSignal<const std::wstring&> TextChanged;
        ZSignal<int, int> CursorPositionChanged;   // (line, column)
        ZSignal<> SelectionChanged;

        TextEdit() {
            width_ = DefaultWidth; height_ = DefaultHeight;
            baseFont_ = DefaultFont;
            RebuildLines();
            // 复用库里的 ScrollBar（不自己造滚动条）
            vBar_ = std::make_shared<ScrollBar>(true);
            vBar_->SetParent(this); vBar_->SetBarWidth(barW_); vBar_->SetMinLength(20.0f); vBar_->SetHitExtra(4.0f);
            vBar_->SetColors(D2D1::ColorF(0.55f, 0.55f, 0.55f, 0.9f), D2D1::ColorF(0.35f, 0.35f, 0.35f, 1.0f), D2D1::ColorF(0, 0, 0, 0));
            vBar_->ValueChanged = [this](float v, bool animate) { if (animate) targetScrollY_ = v; else { scrollY_ = targetScrollY_ = v; } RequestRepaint(); };
            hBar_ = std::make_shared<ScrollBar>(false);
            hBar_->SetParent(this); hBar_->SetBarWidth(barW_); hBar_->SetMinLength(20.0f); hBar_->SetHitExtra(4.0f);
            hBar_->SetColors(D2D1::ColorF(0.55f, 0.55f, 0.55f, 0.9f), D2D1::ColorF(0.35f, 0.35f, 0.35f, 1.0f), D2D1::ColorF(0, 0, 0, 0));
            hBar_->ValueChanged = [this](float v, bool animate) { if (animate) targetScrollX_ = v; else { scrollX_ = targetScrollX_ = v; } RequestRepaint(); };
        }
        ~TextEdit() override { CancelCursorBlink(); }

        // ---------- 文本 ----------
        std::wstring ToPlainText() const { return text_; }
        std::wstring GetText() const { return text_; }
        // 只读零拷贝视图；在文本下一次修改前有效。用于范围检查/前缀匹配，避免反复复制整篇文档。
        std::wstring_view GetTextView() const { return text_; }
        void SetPlainText(const std::wstring& t) {
            std::wstring next = NormalizeCopy(t);
            SetPlainTextNormalized(std::move(next));
        }
        void SetPlainText(std::wstring&& t) {
            NormalizeInPlace(t);
            SetPlainTextNormalized(std::move(t));
        }
        void SetText(const std::wstring& t) { SetPlainText(t); }
        void SetText(std::wstring&& t) { SetPlainText(std::move(t)); }
        void Clear() { SetPlainText(L""); }
        void AppendPlainText(const std::wstring& t) {
            if (t.empty()) return;
            const int n = (int)text_.size();
            bool needNl = !text_.empty() && text_.back() != L'\n';
            if (t.find(L'\r') == std::wstring::npos) {
                if (!needNl) {
                    SelectionState after = SelectionState::Caret(n + (int)t.size());
                    ReplaceRangeInternal(n, 0, std::wstring_view(t), after, true, true);
                    return;
                }
                std::wstring add;
                add.reserve(t.size() + 1);
                add.push_back(L'\n');
                add += t;
                SelectionState after = SelectionState::Caret(n + (int)add.size());
                ReplaceRangeInternal(n, 0, std::wstring_view(add), after, true, true);
                return;
            }
            std::wstring add = NormalizeCopy(t);
            if (needNl) add.insert(add.begin(), L'\n');
            SelectionState after = SelectionState::Caret(n + (int)add.size());
            ReplaceRangeInternal(n, 0, std::wstring_view(add), after, true, true);
        }
        void InsertPlainText(const std::wstring& t) {
            if (readOnly_ || t.empty()) return;
            std::wstring normalized = NormalizeCopy(t);
            SelectionState after = SelectionState::Caret(cursorPos_ + (int)normalized.size());
            ReplaceRangeInternal(cursorPos_, 0, std::wstring_view(normalized),
                after, true, true);
        }
        // 编辑一个连续区间并产生一个撤销步骤。成功返回 true；只读/空操作返回 false。
        bool ReplaceRange(int start, int length, const std::wstring& replacement) {
            if (readOnly_) return false;
            std::wstring normalized = NormalizeCopy(replacement);
            const int oldN = (int)text_.size();
            start = Clamp(start, 0, oldN);
            length = Clamp(length, 0, oldN - start);
            if (length == 0 && normalized.empty()) return false;
            SelectionState after = SelectionState::Caret(start + (int)normalized.size());
            return ReplaceRangeInternal(start, length, std::wstring_view(normalized),
                after, true, true);
        }
        void SetPlaceholder(const std::wstring& p) { placeholder_ = p; RequestRepaint(); }

        // ---------- 只读富文本 ----------
        void SetRichText(const std::vector<std::vector<TextRun>>& lines) {
            rich_ = lines;
            std::wstring t;
            for (size_t i = 0; i < rich_.size(); ++i) { for (auto& r : rich_[i]) t += r.text; if (i + 1 < rich_.size()) t += L'\n'; }
            text_ = t;
            readOnly_ = true;                          // 富文本按只读处理
            cursorPos_ = selStart_ = selEnd_ = selAnchor_ = 0;
            RebuildLines(); InvalidateMetrics(); InvalidateLayout();
            ClearUndoHistory(); NotifyCursor(); RequestRepaint();
        }
        void ClearRichText() { if (!rich_.empty()) { rich_.clear(); RebuildLines(); InvalidateMetrics(); RequestRepaint(); } }
        bool IsRich() const { return !rich_.empty(); }

        // 可编辑语法着色：按字符偏移覆盖颜色，文本继续正常编辑、选区、撤销与复制。
        // 调用方通常在 TextChanged 后重新计算 span；越界或空 span 会被安全忽略。
        void SetSyntaxSpans(std::vector<SyntaxSpan> spans) {
            const int n = (int)text_.size();
            syntaxSpans_.clear();
            syntaxSpans_.reserve(spans.size());
            for (auto& span : spans) {
                if (span.length <= 0 || span.start >= n) continue;
                span.start = max(0, span.start);
                span.length = min(span.length, n - span.start);
                if (span.length > 0) syntaxSpans_.push_back(span);
            }
            RequestRepaint();
        }
        void ClearSyntaxSpans() {
            if (syntaxSpans_.empty()) return;
            syntaxSpans_.clear();
            RequestRepaint();
        }
        const std::vector<SyntaxSpan>& GetSyntaxSpans() const { return syntaxSpans_; }

        // ---------- 光标 / 选择（字符索引）----------
        int GetCursorPosition() const { return cursorPos_; }
        void SetCursorPosition(int pos) { SetCursorImpl(Clamp(pos, 0, (int)text_.size()), false); }
        int GetSelectionStart() const { return selStart_; }
        int GetSelectionEnd() const { return selEnd_; }
        bool HasSelection() const { return selStart_ != selEnd_; }
        void SetSelection(int a, int b) {
            int n = (int)text_.size(); a = Clamp(a, 0, n); b = Clamp(b, 0, n);
            selStart_ = min(a, b); selEnd_ = max(a, b); cursorPos_ = b; selAnchor_ = a;
            SelectionChanged(); NotifyCursor(); EnsureCursorVisible(); RequestRepaint();
        }
        std::wstring GetSelectedText() const { if (selStart_ == selEnd_) return L""; return text_.substr(selStart_, selEnd_ - selStart_); }
        // 行/列 API
        int LineCount() const { return (int)lineOffsets_.size(); }
        unsigned long long DebugLineLayoutCreations() const { return lineLayoutCreations_; }
        int DebugMetricsDirtyFrom() const { return metricsDirtyFrom_; }
        int DebugCachedLineLayouts() const {
            int count = 0;
            for (const auto& kv : layoutCache_) if (kv.second.entry.layout) ++count;
            return count;
        }
        int GetCursorLine() const { return LineOfPos(cursorPos_); }
        int GetCursorColumn() const { return cursorPos_ - LineStart(LineOfPos(cursorPos_)); }
        void SetCursorLineColumn(int line, int col) { line = Clamp(line, 0, LineCount() - 1); SetCursorPosition(PosFromLineCol(line, col)); }
        void SelectAll() { if (text_.empty()) return; selAnchor_ = 0; selStart_ = 0; selEnd_ = (int)text_.size(); cursorPos_ = selEnd_; SelectionChanged(); NotifyCursor(); EnsureCursorVisible(); RequestRepaint(); }
        void SelectLine(int line) { if (line < 0 || line >= LineCount()) return; SetSelection(LineStart(line), PosFromLineCol(line, LineLen(line))); }
        void SelectWordAt(int pos) { int a, b; WordBounds(pos, a, b); SetSelection(a, b); }
        void Deselect() { selStart_ = selEnd_ = cursorPos_; selAnchor_ = cursorPos_; SelectionChanged(); RequestRepaint(); }

        // ---------- 配置 ----------
        void SetReadOnly(bool ro) { if (readOnly_ != ro) { readOnly_ = ro; RequestRepaint(); } }
        bool IsReadOnly() const { return readOnly_; }
        void SetShowLineNumbers(bool on) { showLineNumbers_ = on; InvalidateLayout(); RequestRepaint(); }
        bool IsShowLineNumbers() const { return showLineNumbers_; }
        void SetShowNewlines(bool on) { showNewlines_ = on; RequestRepaint(); }   // 显示行尾换行符（¶/↵）
        bool IsShowNewlines() const { return showNewlines_; }
        void SetWrapMode(WrapMode m) { if (wrapMode_ != m) { wrapMode_ = m; ClearLineLayouts(); InvalidateMetrics(); InvalidateLayout(); RequestRepaint(); } }
        WrapMode GetWrapMode() const { return wrapMode_; }
        void SetTabSize(int spaces) {
            int next = (spaces < 1 ? 1 : (spaces > 16 ? 16 : spaces));
            if (tabSize_ == next) return;
            tabSize_ = next;
            ClearLineLayouts();
            InvalidateMetrics();
            InvalidateLayout();
            RequestRepaint();
        }
        int GetTabSize() const { return tabSize_; }
        void SetInsertSpaces(bool on) { insertSpaces_ = on; }
        void SetBaseFont(const FontSpec& f) {
            baseFont_ = f;
            spaceW_ = 0;
            lineSpacingH_ = 0;
            ClearLineLayouts();
            InvalidateMetrics();
            InvalidateLayout();
            RequestRepaint();
        }
        FontSpec GetBaseFont() const { return baseFont_; }
        void SetTextColor(Color c) {
            MarkUserColor(); textColor_ = c; InvalidateMetrics();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, c);
            RequestRepaint();
        }
        void SetBackgroundColor(Color c) {
            MarkUserColor(); bgColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetSelectionColor(Color c) {
            MarkUserColor(); selectionColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"selection", StyleTokens::BackgroundFillSelected, StyleFill::Solid(c));
            RequestRepaint();
        }
        Color GetSelectionColor() const { return selectionColor_; }
        void SetGutterTextColor(Color c) {
            MarkUserColor(); gutterTextColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"gutter", StyleTokens::TextColor, c);
            RequestRepaint();
        }
        void SetGutterBackgroundColor(Color c) {
            MarkUserColor(); gutterBgColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"gutter", StyleTokens::BackgroundFill, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetCurrentLineColor(Color c) {
            MarkUserColor(); currentLineColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"current-line", StyleTokens::BackgroundFillHover, StyleFill::Solid(c));
            RequestRepaint();
        }
        Color GetCurrentLineColor() const { return currentLineColor_; }
        void SetShowCurrentLine(bool on) { showCurrentLine_ = on; RequestRepaint(); }
        void SetCursorColor(Color c) {
            MarkUserColor(); cursorColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::CaretColor, c);
            RequestRepaint();
        }
        void SetBorderColor(Color c) {
            MarkUserColor(); borderColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColor, c);
            RequestRepaint();
        }
        void SetCornerRadius(float r) {
            cornerRadius_ = max(0.0f, r);
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::CornerRadius, StyleCorners(cornerRadius_));
            RequestRepaint();
        }
        void SetCursorBlinkInterval(float s) {
            blinkInterval_ = max(0.0f, s);
            ResetBlink();
            RequestRepaint();
        }

        // ---------- 操作 ----------
        void Undo() {
            if (undoIndex_ <= 0) return;
            const UndoEdit& op = undoStack_[(size_t)(undoIndex_ - 1)];
            --undoIndex_;
            ReplaceRangeInternal(op.start, (int)op.inserted.size(),
                std::wstring_view(op.removed), op.before, false, true);
        }
        void Redo() {
            if (undoIndex_ >= (int)undoStack_.size()) return;
            const UndoEdit& op = undoStack_[(size_t)undoIndex_];
            ++undoIndex_;
            ReplaceRangeInternal(op.start, (int)op.removed.size(),
                std::wstring_view(op.inserted), op.after, false, true);
        }
        void ClearUndoHistory() { undoStack_.clear(); undoIndex_ = 0; }
        void Copy() { std::wstring s = GetSelectedText(); if (s.empty()) return; SetClipboard(s); }
        void Cut() { if (readOnly_) return; std::wstring s = GetSelectedText(); if (s.empty()) return; SetClipboard(s); DeleteSelection(); }
        void Paste() {
            if (readOnly_) return;
            std::wstring s = GetClipboard();
            if (s.empty()) return;
            std::wstring normalized = NormalizeCopy(s);
            const int start = selStart_;
            const int length = selEnd_ - selStart_;
            SelectionState after = SelectionState::Caret(start + (int)normalized.size());
            ReplaceRangeInternal(start, length, std::wstring_view(normalized),
                after, true, true);
        }
        bool Find(const std::wstring& what, bool forward = true, bool matchCase = false) {
            if (what.empty()) return false;
            std::wstring hay = text_, needle = what;
            if (!matchCase) { for (auto& c : hay) c = LowerW(c); for (auto& c : needle) c = LowerW(c); }
            int from = forward ? (HasSelection() ? selEnd_ : cursorPos_) : (HasSelection() ? selStart_ - 1 : cursorPos_ - 1);
            size_t pos;
            if (forward) pos = hay.find(needle, (size_t)clamp(from, 0, (int)hay.size()));
            else { pos = hay.rfind(needle, from < 0 ? std::wstring::npos : (size_t)from); }
            if (pos == std::wstring::npos) return false;
            SetSelection((int)pos, (int)pos + (int)what.size());
            return true;
        }
        void EnsureCursorVisible() { EnsureVisible_ = true; }
        float GetScrollOffsetY() const { return scrollY_; }
        void SetScrollOffsetY(float v) { scrollY_ = v; ClampScroll(); RequestRepaint(); }

        // ---------- UIElement ----------
        float GetDefaultHorizontalStretchWeight() const override { return 1.0f; }
        float GetDefaultVerticalStretchWeight() const override { return 1.0f; }
        std::optional<FontSpec> GetTypeDefaultFont() const override { return baseFont_; }
        bool IsFocusable() const override { return true; }
        bool IsTextInput() const override { return !readOnly_; }
        // 拖入文本：插入到光标处（阶段3）
        bool IsDropTargetEnabled() const override { return !readOnly_ && IsEffectivelyEnabled(); }
        void OnDragOver(DragEventArgs& e) override {
            if (readOnly_ || !e.data.HasText()) return;
            UIElement* src = nullptr; std::vector<BYTE> raw;
            bool fromSelf = e.data.GetFormatData(L"ZufyUI.TextSource", raw) && raw.size() >= sizeof(src) && (memcpy(&src, raw.data(), sizeof(src)), src == this);
            int pos = PosFromPoint(arrangedRect_.x + e.x, arrangedRect_.y + e.y);
            e.effect = (e.allowed & DROPEFFECT_MOVE) ? DROPEFFECT_MOVE : DROPEFFECT_COPY;
            if (fromSelf || dragMoved_) {
                // 自己发起的拖动：保留原选区（看清在拖什么），并在落点显示预览光标
                selfDrag_ = true; dropPos_ = pos;
                showCursor_ = true; dropCaret_ = true; ResetBlink(); RequestRepaint();
            } else {
                // 作为放置目标：把插入点移到落点；未聚焦也要显示落点光标
                cursorPos_ = pos; selAnchor_ = pos; selStart_ = selEnd_ = pos;
                showCursor_ = true; dropCaret_ = true; ResetBlink(); RequestRepaint();
            }
        }
        void OnDragLeave(DragEventArgs&) override { if (dropCaret_) { dropCaret_ = false; RequestRepaint(); } }
        DWORD OnDrop(DragEventArgs& e) override {
            dropCaret_ = false;
            if (readOnly_ || !e.data.HasText()) return DROPEFFECT_NONE;
            UIElement* src = nullptr; std::vector<BYTE> raw;
            bool fromSelf = e.data.GetFormatData(L"ZufyUI.TextSource", raw) && raw.size() >= sizeof(src) && (memcpy(&src, raw.data(), sizeof(src)), src == this);
            e.effect = (e.allowed & DROPEFFECT_MOVE) ? DROPEFFECT_MOVE : DROPEFFECT_COPY;
            if (!fromSelf) {
                // 不同控件：插入（可撤销）并聚焦，随后可直接 Ctrl+Z
                if (Window* w = GetWindow()) w->FocusElement(this);
                InsertPlainText(e.data.GetText());
            }
            // 同控件：由源端在拖动结束后做“剪切+粘贴”（一步撤销），这里不重复插
            return e.effect;
        }
        bool dropCaret_ = false;
        int dragSrcA_ = 0, dragSrcB_ = 0, dropPos_ = -1;
        bool selfDrag_ = false;
        bool AcceptsTab() const override { return !readOnly_; }   // Tab 用来缩进，不切换焦点
        bool UseCache() const override { return false; }   // 内容随时变 + 要读 DWrite layout：不走元素缓存（同 Label/ScrollViewer）
        float CompositionPrefixW() {
            if (compositionText_.empty()) return 0.0f;
            IDWriteFactory* f = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(baseFont_);
            if (!f || !fmt) return 0.0f;
            ComPtr<IDWriteTextLayout> cl;
            if (FAILED(f->CreateTextLayout(compositionText_.c_str(), (UINT32)compositionText_.size(), fmt, 1.0e6f, 1.0e4f, &cl)) || !cl) return 0.0f;
            float cx = 0, cy = 0; DWRITE_HIT_TEST_METRICS hm{};
            cl->HitTestTextPosition((UINT32)Clamp(compositionCursorPos_, 0, (int)compositionText_.size()), false, &cx, &cy, &hm);
            return cx;
        }
        Rect GetImeCandidateRect() const override {   // 口径与 TextBox 一致（DIP、元素坐标原点）
            TextEdit* self = const_cast<TextEdit*>(this);
            self->EnsureMetrics();
            int l = LineOfPos(cursorPos_), col = cursorPos_ - LineStart(l);
            float x = arrangedRect_.x + GutterWidth() + 4.0f - scrollX_;
            float y = arrangedRect_.y + 2.0f - scrollY_ + (l < (int)self->lineY_.size() ? self->lineY_[l] : 0.0f);
            float h = (l < (int)self->lineH_.size() ? self->lineH_[l] : baseFont_.size * 1.4f);
            if (IDWriteTextLayout* lay = self->BuildLine(l)) {
                float px = 0, py = 0; DWRITE_HIT_TEST_METRICS hm{};
                if (SUCCEEDED(lay->HitTestTextPosition((UINT32)col, false, &px, &py, &hm))) { x += px; y += py; }
            }
            x += self->CompositionPrefixW();
            return Rect(x, y, 1.0f, h);
        }
        Size MeasureOverride(const Size& availableSize) override { return Size(width_, height_); }

        float ViewW() const { return max(0.0f, arrangedRect_.width - (vBarVisible_ ? barW_ : 0.0f)); }
        float ViewH() const { return max(0.0f, arrangedRect_.height - (hBarVisible_ ? barW_ : 0.0f)); }
        float ContentViewW() const { return max(0.0f, ViewW() - GutterWidth() - 8.0f); }

        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            if (vBar_ && vBar_->IsVisible() && vBar_->HitTest(x, y)) return vBar_.get();
            if (hBar_ && hBar_->IsVisible() && hBar_->HitTest(x, y)) return hBar_.get();
            return this;
        }
        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            if (vBar_) childrenView_.push_back(vBar_.get());
            if (hBar_) childrenView_.push_back(hBar_.get());
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
        void AttachWindowRecursive(Window* w) override {
            if (!w) {
                CancelCursorBlink();
                focused_ = showCursor_ = hovered_ = dragging_ = dropCaret_ = false;
                blinkTime_ = 0.0;
                pendingHighSurrogate_ = 0;
                hasComposition_ = false;
                compositionText_.clear();
                compositionCursorPos_ = 0;
            }
            windowId_ = WindowIdOf(w);
            if (vBar_) vBar_->AttachWindowRecursive(w);
            if (hBar_) hBar_->AttachWindowRecursive(w);
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            // 滚动条出现会改变 WidgetWidth 的真实换行宽度。先在同一次 Arrange 内
            // 收敛可见性，避免首次显示滚动条后在下一轮编辑时突然全量失效。
            for (int pass = 0; pass < 3; ++pass) {
                if (wrapMode_ == WrapMode::WidgetWidth) {
                    const float newWrapW = max(8.0f, finalRect.width
                        - (vBarVisible_ ? barW_ : 0.0f) - GutterWidth() - 8.0f);
                    if (fabs(newWrapW - wrapWidth_) > 0.01f) {
                        wrapWidth_ = newWrapW;
                        ClearLineLayouts();
                    }
                }
                EnsureMetrics();
                const float viewportH = max(0.0f, finalRect.height
                    - (hBarVisible_ ? barW_ : 0.0f) - 4.0f);
                const bool actualV = contentH_ > viewportH;
                const float viewportW = max(0.0f, finalRect.width
                    - (actualV ? barW_ : 0.0f) - GutterWidth() - 8.0f);
                const bool actualH = wrapMode_ == WrapMode::NoWrap &&
                    contentW_ > viewportW;
                if (actualV == vBarVisible_ && actualH == hBarVisible_) break;
                vBarVisible_ = actualV;
                hBarVisible_ = actualH;
            }
            SyncBars(finalRect);
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;
            const VisibleRange visibleRange = RefreshViewportLayouts();
            SyncBars(arrangedRect_);   // 内容变了（不改尺寸）时也更新滚动条
            D2D1_RECT_F box = arrangedRect_.ToD2D();
            float gutter = GutterWidth();
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(bgColor_);
            defaults.values[StyleTokens::BorderColor] = borderColor_;
            defaults.values[StyleTokens::BorderWidth] = 1.0f;
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(cornerRadius_);
            defaults.values[StyleTokens::TextColor] = textColor_;
            defaults.values[StyleTokens::CaretColor] = cursorColor_;
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            const StyleCorners corners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(cornerRadius_));

            // 圆角裁剪层：把背景 / 行号栏 / 正文统一裁成圆角
            ComPtr<ID2D1PathGeometry> geo;
            if (corners.Maximum() > 0.0f)
                geo = CreateStyleRoundedGeometry(rt, arrangedRect_, corners);
            bool layered = false;
            if (geo) {
                D2D1_LAYER_PARAMETERS lp = D2D1::LayerParameters(D2D1::InfiniteRect(), geo.Get(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                rt->PushLayer(&lp, nullptr); layered = true;
            }

            // 背景 + 行号栏
            PaintStyleFill(rt, arrangedRect_, corners,
                style.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(bgColor_)),
                style.GetFloat(StyleTokens::Opacity, 1.0f));
            if (showLineNumbers_ && gutter > 0) {
                StyleSnapshot gutterDefaults;
                gutterDefaults.values[StyleTokens::BackgroundFill] =
                    StyleFill::Solid(gutterBgColor_);
                gutterDefaults.values[StyleTokens::TextColor] = gutterTextColor_;
                StyleSnapshot gutterStyle = ResolveElementStyle(
                    this, L"gutter", GetStyleState(), gutterDefaults);
                PaintStyleFill(rt,
                    Rect(box.left, box.top, gutter, box.bottom - box.top),
                    StyleCorners(0.0f),
                    gutterStyle.GetFill(StyleTokens::BackgroundFill,
                        StyleFill::Solid(gutterBgColor_)),
                    gutterStyle.GetFloat(StyleTokens::Opacity, 1.0f));
                if (!gutterBrush_) rt->CreateSolidColorBrush(
                    gutterStyle.GetColor(StyleTokens::TextColor, gutterTextColor_).ToD2D(),
                    gutterBrush_.GetAddressOf());
                else gutterBrush_->SetColor(
                    gutterStyle.GetColor(StyleTokens::TextColor, gutterTextColor_).ToD2D());
            }

            D2D1_RECT_F clip = D2D1::RectF(box.left + gutter, box.top, box.left + ViewW(), box.top + ViewH());
            rt->PushAxisAlignedClip(clip, D2D1_ANTIALIAS_MODE_ALIASED);
            float originX = box.left + gutter + 4.0f - scrollX_;
            float originY = box.top + 2.0f - scrollY_;

            // 当前行高亮（默认关；按需 SetShowCurrentLine(true)）
            if (showCurrentLine_ && focused_) {
                int cl = LineOfPos(cursorPos_);
                float y = originY + lineY_[cl];
                StyleSnapshot currentDefaults;
                currentDefaults.values[StyleTokens::BackgroundFillHover] =
                    StyleFill::Solid(currentLineColor_);
                StyleSnapshot currentStyle = ResolveElementStyle(
                    this, L"current-line", StyleState::Focused, currentDefaults);
                PaintStyleFill(rt,
                    Rect(box.left + gutter, y, box.right - box.left - gutter, lineH_[cl]),
                    StyleCorners(0.0f),
                    currentStyle.GetFill(StyleTokens::BackgroundFillHover,
                        StyleFill::Solid(currentLineColor_)),
                    currentStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            }
            // 选择
            if (selStart_ != selEnd_) {
                StyleSnapshot selectionDefaults;
                selectionDefaults.values[StyleTokens::BackgroundFillSelected] =
                    StyleFill::Solid(selectionColor_);
                StyleSnapshot selectionStyle = ResolveElementStyle(
                    this, L"selection", StyleState::Selected, selectionDefaults);
                const StyleFill selectionFill = selectionStyle.GetFill(
                    StyleTokens::BackgroundFillSelected,
                    StyleFill::Solid(selectionColor_));
                const float selectionOpacity = selectionStyle.GetFloat(
                    StyleTokens::Opacity, 1.0f);
                int l0 = max(LineOfPos(selStart_), visibleRange.first);
                int l1 = min(LineOfPos(selEnd_), visibleRange.last);
                std::vector<DWRITE_HIT_TEST_METRICS> hm(256);
                for (int l = l0; l <= l1; ++l) {
                    IDWriteTextLayout* lay = BuildLine(l); if (!lay) continue;
                    int ls = LineStart(l), le = LineEnd(l);
                    float ly = originY + lineY_[l];
                    // 先画正文选区，并记住该行的顶边/行高，供行尾换行单元对齐（避免大小不一）
                    bool hasRow = false; float rowTop = ly, rowH = LineH();
                    int a = max(selStart_, ls), b = min(selEnd_, le);
                    if (b > a) {
                        UINT32 cnt = 0;
                        if (SUCCEEDED(lay->HitTestTextRange((UINT32)(a - ls), (UINT32)(b - a), originX, ly, hm.data(), (UINT32)hm.size(), &cnt))) {
                            for (UINT32 i = 0; i < cnt && i < hm.size(); ++i) {
                                PaintStyleFill(rt,
                                    Rect(hm[i].left, hm[i].top, hm[i].width, hm[i].height),
                                    StyleCorners(0.0f), selectionFill, selectionOpacity);
                                rowTop = hm[i].top; rowH = hm[i].height; hasRow = true;
                            }
                        }
                    }
                    if (l + 1 < LineCount() && selStart_ <= le && selEnd_ > le) {   // 行尾换行符被选中 → 与正文同一个顶边/行高，宽度=一格
                        float ex = 0, ey = 0; DWRITE_HIT_TEST_METRICS ehm{};
                        if (SUCCEEDED(lay->HitTestTextPosition((UINT32)(le - ls), false, &ex, &ey, &ehm))) {
                            float top = hasRow ? rowTop : (ly + ey);
                            float h = hasRow ? rowH : (ehm.height > 0 ? ehm.height : LineH());
                            PaintStyleFill(rt, Rect(originX + ex, top, SpaceW(), h),
                                StyleCorners(0.0f), selectionFill, selectionOpacity);
                        }
                    }
                }
            }

            // 正文
            const Color effectiveText = style.GetColor(StyleTokens::TextColor, textColor_);
            if (!textBrush_) rt->CreateSolidColorBrush(effectiveText.ToD2D(), textBrush_.GetAddressOf());
            else textBrush_->SetColor(effectiveText.ToD2D());
            const int first = visibleRange.first;
            const int last = visibleRange.last;
            for (int l = first; l <= last; ++l) {
                float ly = originY + lineY_[l];
                IDWriteTextLayout* lay = BuildLine(l); if (!lay) continue;
                LineEntry* cachedEntry = FindCachedLine(l);
                if (!cachedEntry) continue;
                const LineEntry& e = *cachedEntry;
                if (rich_.empty() && !syntaxSpans_.empty()) {
                    const int ls = LineStart(l), le = LineEnd(l);
                    int pos = ls;
                    while (pos < le) {
                        Color col = effectiveText;
                        int next = le;
                        for (const auto& span : syntaxSpans_) {
                            const int spanEnd = span.start + span.length;
                            if (span.start <= pos && pos < spanEnd) {
                                col = span.color;
                                next = min(next, spanEnd);
                            }
                            else if (span.start > pos) {
                                next = min(next, span.start);
                            }
                        }
                        next = max(pos + 1, min(next, le));
                        float rx = 0, ry = 0;
                        DWRITE_HIT_TEST_METRICS hm{};
                        lay->HitTestTextPosition((UINT32)(pos - ls), false, &rx, &ry, &hm);
                        IDWriteTextFormat* rf = FontManager::Instance().GetFormat(baseFont_);
                        ID2D1SolidColorBrush* br = BrushFor(rt, Argba(col));
                        if (rf && br)
                            rt->DrawText(text_.c_str() + pos, (UINT32)(next - pos), rf,
                                D2D1::RectF(originX + rx, ly + ry, box.right,
                                    ly + ry + (hm.height > 0 ? hm.height : lineH_[l])), br);
                        pos = next;
                    }
                }
                else if (rich_.empty() ||
                         (e.runColors.size() == 1 && e.runColors[0] == Argba(effectiveText))) {
                    // 单色：整行一次画
                    if (textBrush_) rt->DrawTextLayout(D2D1::Point2F(originX, ly), lay, textBrush_.Get());
                } else {
                    // 富文本多 Run：逐个 Run 用其颜色/字体画（避开 drawing effect）
                    const auto& runs = rich_[l];
                    int off = 0;
                    for (size_t k = 0; k < runs.size(); ++k) {
                        const std::wstring& rt_text = runs[k].text;
                        if (rt_text.empty()) continue;
                        float rx = 0, ry = 0; DWRITE_HIT_TEST_METRICS hm{}; lay->HitTestTextPosition((UINT32)off, false, &rx, &ry, &hm);
                        FontSpec fs = runs[k].font; if (fs.familyName.empty()) fs = baseFont_;
                        IDWriteTextFormat* rf = FontManager::Instance().GetFormat(fs);
                        ID2D1SolidColorBrush* br = BrushFor(rt, Argba(runs[k].color));
                        if (rf && br) {
                            float rh = (hm.height > 0 ? hm.height : lineH_[l]);
                            rt->DrawText(rt_text.c_str(), (UINT32)rt_text.size(), rf,
                                D2D1::RectF(originX + rx, ly + ry, box.right, ly + ry + rh), br);
                        }
                        off += (int)rt_text.size();
                    }
                }
                if (showNewlines_ && l + 1 < LineCount()) {   // 行尾换行符可视化（与正文同字号，用同一 layout 路径）
                    float ex = 0, ey = 0; DWRITE_HIT_TEST_METRICS ehm{};
                    if (SUCCEEDED(lay->HitTestTextPosition((UINT32)LineLen(l), false, &ex, &ey, &ehm))) {
                        IDWriteFactory* dw = FontManager::Instance().GetFactory();
                        IDWriteTextFormat* nf = FontManager::Instance().GetFormat(baseFont_);
                        if (!newlineBrush_) { const Theme& _t = GetWindow() ? GetWindow()->GetTheme() : ThemeManager::AppTheme(); Color _nc = _t.Get(ThemeRole::TextSecondary); _nc.a *= 0.6f; rt->CreateSolidColorBrush(_nc.ToD2D(), newlineBrush_.GetAddressOf()); }
                        ComPtr<IDWriteTextLayout> nl;
                        if (dw && nf && SUCCEEDED(dw->CreateTextLayout(L"\u21B5", 1, nf, SpaceW() * 4.0f, lineH_[l], &nl)) && nl && newlineBrush_) {
                            nl->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
                            nl->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, lineH_[l], lineH_[l] * 0.8f);
                            rt->DrawTextLayout(D2D1::Point2F(originX + ex, ly + ey), nl.Get(), newlineBrush_.Get());   // 换行后落在最后视觉行
                        }
                    }
                }
            }

            // 光标
            if ((focused_ || dropCaret_) && showCursor_ && !readOnly_ && selStart_ == selEnd_) {   // 拖动落点/聚焦时都显示光标（选区时右边界）   // 一律用主光标；组合中也一样
                Rect c = CaretRect();
                int l = LineOfPos(cursorPos_);
                float lh = ((int)lineMetrics_.size() > l && lineMetrics_[(size_t)l].rowH > 0
                    ? lineMetrics_[(size_t)l].rowH : LineH());   // 单视觉行高，别用整段高
                float cx = floorf(c.x + (hasComposition_ ? CompositionPrefixW() : 0.0f)) + 0.5f;   // 组合时光标落在组合串内
                float cy = floorf(c.y);
                // 复用 brush（与 TextBox/Label 同款）：每帧 Reset+Create 会持续分配/回收 D2D 资源
                const Color caretColor = style.GetColor(
                    StyleTokens::CaretColor, cursorColor_);
                if (!cursorBrush_) rt->CreateSolidColorBrush(caretColor.ToD2D(), cursorBrush_.GetAddressOf());
                else cursorBrush_->SetColor(caretColor.ToD2D());
                if (cursorBrush_) rt->DrawLine(D2D1::Point2F(cx, cy), D2D1::Point2F(cx, cy + lh), cursorBrush_.Get(), 1.0f);
            }
            // 源端拖动：在保留原选区的同时，于落点显示预览光标
            if (dropCaret_ && selfDrag_ && selStart_ != selEnd_ && dropPos_ >= 0) {
                Rect c = CaretRectAt(dropPos_);
                int l = LineOfPos(dropPos_);
                float lh = ((int)lineMetrics_.size() > l && lineMetrics_[(size_t)l].rowH > 0
                    ? lineMetrics_[(size_t)l].rowH : LineH());
                float cx = floorf(c.x) + 0.5f, cy = floorf(c.y);
                // 复用 brush（与 TextBox/Label 同款）：每帧 Reset+Create 会持续分配/回收 D2D 资源
                const Color caretColor = style.GetColor(
                    StyleTokens::CaretColor, cursorColor_);
                if (!cursorBrush_) rt->CreateSolidColorBrush(caretColor.ToD2D(), cursorBrush_.GetAddressOf());
                else cursorBrush_->SetColor(caretColor.ToD2D());
                if (cursorBrush_) rt->DrawLine(D2D1::Point2F(cx, cy), D2D1::Point2F(cx, cy + lh), cursorBrush_.Get(), 1.0f);
            }
            // 组合文本（IME）：下划线 + 组合内光标（可在组合串中间移动）
            if (hasComposition_ && !compositionText_.empty()) {
                IDWriteFactory* dw = FontManager::Instance().GetFactory();
                IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(baseFont_);
                if (dw && fmt && textBrush_) {
                    ComPtr<IDWriteTextLayout> cl;
                    if (SUCCEEDED(dw->CreateTextLayout(compositionText_.c_str(), (UINT32)compositionText_.size(), fmt, 1.0e5f, 1.0e4f, &cl)) && cl) {
                        cl->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
                        cl->SetUnderline(TRUE, DWRITE_TEXT_RANGE{ 0, (UINT32)compositionText_.size() });
                        Rect c = CaretRect();
                        rt->DrawTextLayout(D2D1::Point2F(c.x, c.y), cl.Get(), textBrush_.Get());
                    }
                }
            }
            rt->PopAxisAlignedClip();

            // 行号（水平居中）
            if (showLineNumbers_ && gutter > 0) {
                IDWriteFactory* dw = FontManager::Instance().GetFactory();
                IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(baseFont_);
                const Color effectiveGutterText = gutterBrush_
                    ? Color::FromD2D(gutterBrush_->GetColor())
                    : gutterTextColor_;
                if (!gutterTextBrush_) rt->CreateSolidColorBrush(effectiveGutterText.ToD2D(), gutterTextBrush_.GetAddressOf());
                else gutterTextBrush_->SetColor(effectiveGutterText.ToD2D());
                if (dw && fmt && gutterTextBrush_) {
                    for (int l = first; l <= last; ++l) {
                        float ly = originY + lineY_[l];
                        wchar_t buf[16]; swprintf(buf, 16, L"%d", l + 1);
                        ComPtr<IDWriteTextLayout> nl;
                        if (SUCCEEDED(dw->CreateTextLayout(buf, (UINT32)wcslen(buf), fmt, gutter - 2.0f, LineH(), &nl)) && nl) {   // 行号高度=单视觉行 → 落在换行第一行，不居中于整段
                            nl->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                            nl->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                            rt->DrawTextLayout(D2D1::Point2F(box.left + 1.0f, ly), nl.Get(), gutterTextBrush_.Get());
                        }
                    }
                }
            }

            if (layered) rt->PopLayer();
            // 边框（圆角）
            StrokeStyleBorder(rt, arrangedRect_, corners,
                style.GetColor(StyleTokens::BorderColor, borderColor_),
                style.GetFloat(StyleTokens::BorderWidth, 1.0f),
                style.GetFloat(StyleTokens::Opacity, 1.0f));
        }

        void OnMouseDown(float x, float y) override {
            if (GetWindow()) GetWindow()->FocusElement(this);
            int pos = PosFromPoint(x, y);
            bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            dragArm_ = (!shift && selStart_ != selEnd_ && pos >= selStart_ && pos < selEnd_);
            dragMoved_ = false; dragStartX_ = x; dragStartY_ = y; dragClickPos_ = pos;
            if (!dragArm_) {
                if (shift) { selStart_ = min(selAnchor_, pos); selEnd_ = max(selAnchor_, pos); cursorPos_ = pos; }
                else { selAnchor_ = pos; selStart_ = selEnd_ = pos; cursorPos_ = pos; }
            }
            dragging_ = true; dragX_ = x; dragY_ = y;
            ResetBlink(); SelectionChanged(); NotifyCursor(); RequestRepaint();
        }
        void OnMouseMove(float x, float y) override {
            if (GetWindow()) SetCursor(LoadCursor(nullptr, IDC_IBEAM));   // 只读也显示文本光标
            if (dragArm_) {   // 已装备"拖出选中文本"：按住期间不改变选区，仅越过阈值时发起拖出
                if (!dragMoved_ && (fabs(x - dragStartX_) + fabs(y - dragStartY_) > 4.0f)) {
                    dragMoved_ = true;
                    int srcA = selStart_, srcB = selEnd_;
                    dragSrcA_ = srcA; dragSrcB_ = srcB; selfDrag_ = false; dropPos_ = -1;
                    std::wstring sel = GetSelectedText();
                    Window* w = GetWindow();
                    if (w && !sel.empty()) {
                        DragDataBuilder b; b.AddText(sel);
                        UIElement* self = this; b.AddCustom(L"ZufyUI.TextSource", &self, sizeof(self));
                        DWORD eff = w->BeginDrag(b, DROPEFFECT_COPY | DROPEFFECT_MOVE);   // 默认 MOVE（应用内）/ 跨应用 COPY
                        if ((eff & DROPEFFECT_MOVE) && !readOnly_) {
                            if (selfDrag_) {
                                int a = min(srcA, srcB), b = max(srcA, srcB);
                                if (dropPos_ >= 0 && (dropPos_ < a || dropPos_ > b)) {
                                    // 同一控件：一次撤销步完成“剪切+粘贴”（落点按删除左移修正）
                                    std::wstring moved = text_.substr(a, b - a);
                                    std::wstring t = text_;
                                    t.erase(a, b - a);
                                    int dst = dropPos_; if (dst > b) dst -= (b - a);
                                    if (dst < 0) dst = 0; if (dst > (int)t.size()) dst = (int)t.size();
                                    t.insert(dst, moved);
                                    SelectionState after{
                                        dst + (int)moved.size(),
                                        dst,
                                        dst + (int)moved.size(),
                                        dst };
                                    ReplaceWholeTextWithUndo(std::move(t), after);
                                }
                                // 落点在原选区内部 / 无有效落点 → 不更改（绝不误删）
                            } else {   // 拖到别的控件：只删原选区（对方已插入）
                                selStart_ = srcA; selEnd_ = srcB; DeleteSelection();
                            }
                        }
                    }
                    dragArm_ = false; dragging_ = false; RequestRepaint();
                }
                return;
            }
            if (!dragging_) return;
            dragX_ = x; dragY_ = y;
            float top = arrangedRect_.y, bot = arrangedRect_.y + ViewH();
            float left = arrangedRect_.x, right = arrangedRect_.x + ViewW();
            int pos = PosFromPoint(clamp(x, left, right), clamp(y, top, bot));
            selStart_ = min(selAnchor_, pos); selEnd_ = max(selAnchor_, pos); cursorPos_ = pos;
            ResetBlink(); NotifyCursor(); RequestRepaint();
        }
        // 拖动超界：即使鼠标不动，也在每帧持续滚动 + 扩展选区
        void ScrollForDrag() {
            float top = arrangedRect_.y, bot = arrangedRect_.y + ViewH();
            float left = arrangedRect_.x, right = arrangedRect_.x + ViewW();
            bool moved = false;
            if (dragY_ < top) { targetScrollY_ = max(0.0f, targetScrollY_ - (top - dragY_) * 0.6f); moved = true; }
            else if (dragY_ > bot) { targetScrollY_ = min(maxScrollY_, targetScrollY_ + (dragY_ - bot) * 0.6f); moved = true; }
            if (dragX_ < left) { targetScrollX_ = max(0.0f, targetScrollX_ - (left - dragX_) * 0.6f); moved = true; }
            else             if (dragX_ > right) { targetScrollX_ = min(maxScrollX_, targetScrollX_ + (dragX_ - right) * 0.6f); moved = true; }
            if (!moved) return;
            ClampScroll();   // 同步滚动条（之前漏了 → 拖动自动滚时滑块不动）
            int pos = PosFromPoint(clamp(dragX_, left, right), clamp(dragY_, top, bot));
            selStart_ = min(selAnchor_, pos); selEnd_ = max(selAnchor_, pos); cursorPos_ = pos;
            NotifyCursor(); RequestRepaint();
        }
        void OnMouseUp(float, float) override {
            if (dragArm_ && !dragMoved_) {   // 点选区内没拖 → 折叠到点击处
                cursorPos_ = dragClickPos_; selAnchor_ = dragClickPos_; selStart_ = selEnd_ = dragClickPos_;
                SelectionChanged(); NotifyCursor(); RequestRepaint();
            }
            dragArm_ = false; dragging_ = false;
        }
        bool dragArm_ = false, dragMoved_ = false;
        float dragStartX_ = 0, dragStartY_ = 0;
        int dragClickPos_ = 0;
        void OnMouseEnter() override { hovered_ = true; if (GetWindow()) SetCursor(LoadCursor(nullptr, IDC_IBEAM)); }
        void OnMouseLeave() override { hovered_ = false; }
        bool OnMouseWheel(float deltaX, float deltaY) override {
            if (LineCount() == 0 ||
                (maxScrollY_ <= 0.0f && maxScrollX_ <= 0.0f)) return false;
            float step = baseFont_.size * 3.0f;
            const bool horizontal = maxScrollX_ > 0.0f &&
                ((GetKeyState(VK_SHIFT) & 0x8000) || fabs(deltaX) > fabs(deltaY));
            const float beforeX = targetScrollX_, beforeY = targetScrollY_;
            if (horizontal)
                targetScrollX_ = clamp(targetScrollX_ - (fabs(deltaY) > 0.0f ? deltaY : deltaX) * step,
                    0.0f, maxScrollX_);
            else
                targetScrollY_ = clamp(targetScrollY_ - deltaY * step, 0.0f, maxScrollY_);
            const bool changed = fabs(targetScrollX_ - beforeX) > 0.001f ||
                fabs(targetScrollY_ - beforeY) > 0.001f;
            if (changed) RequestRepaint();
            return changed;
        }
        void OnFocus() override {
            focused_ = true; showCursor_ = true; blinkTime_ = 0; EnsureVisible_ = true;
            ScheduleCursorBlink();
            RequestRepaint();
        }
        void OnBlur() override {
            CancelCursorBlink();
            focused_ = false; showCursor_ = false; pendingHighSurrogate_ = 0;
            if (hasComposition_) { hasComposition_ = false; compositionText_.clear(); }
            RequestRepaint();
        }
        void UpdateAnimation(float dt) override {
            if (EnsureVisible_) { EnsureVisible_ = false; DoEnsureVisible(); }
            if (dragging_) ScrollForDrag();
            if (vBar_) vBar_->TickAnimation(dt);
            if (hBar_) hBar_->TickAnimation(dt);
            if (fabs(scrollY_ - targetScrollY_) > 0.3f) { scrollY_ += (targetScrollY_ - scrollY_) * min(1.0f, dt * 14.0f); RequestRepaint(); } else scrollY_ = targetScrollY_;
            if (fabs(scrollX_ - targetScrollX_) > 0.3f) { scrollX_ += (targetScrollX_ - scrollX_) * min(1.0f, dt * 14.0f); RequestRepaint(); } else scrollX_ = targetScrollX_;
        }
        bool HasActiveAnimation() const override {
            return fabs(scrollY_ - targetScrollY_) > 0.3f || fabs(scrollX_ - targetScrollX_) > 0.3f
                || (vBar_ && vBar_->IsAnimationTickEligible() && vBar_->HasActiveAnimation())
                || (hBar_ && hBar_->IsAnimationTickEligible() && hBar_->HasActiveAnimation());
        }
        void ReleaseDeviceResources() override {
            bgBrush_.Reset(); gutterBrush_.Reset(); selectionBrush_.Reset(); curLineBrush_.Reset();
            textBrush_.Reset(); gutterTextBrush_.Reset(); cursorBrush_.Reset(); borderBrush_.Reset(); newlineBrush_.Reset();
            brushCache_.clear();
            layoutCache_.clear();   // 轻量度量仍有效；可见行下次按需重建布局
            if (vBar_) vBar_->ReleaseDeviceResources();
            if (hBar_) hBar_->ReleaseDeviceResources();
            UIElement::ReleaseDeviceResources();
        }
        void OnFontChanged() override {
            spaceW_ = 0;
            lineSpacingH_ = 0;
            ClearLineLayouts();
            InvalidateMetrics();
            InvalidateLayout();
        }

        void OnKeyDown(WPARAM key, LPARAM) override {
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            if (key == VK_ESCAPE) { if (Window* w = GetWindow()) w->FocusElement(nullptr); return; }   // Esc 退出焦点
            if (ctrl) {
                switch (key) {
                case 'A': SelectAll(); return;
                case 'C': Copy(); return;
                case 'X': Cut(); return;
                case 'V': Paste(); return;
                case 'Z': Undo(); return;
                case 'Y': Redo(); return;
                case VK_HOME: SetCursorPosition(0); Deselect(); return;
                case VK_END: SetCursorPosition((int)text_.size()); Deselect(); return;
                }
                return;
            }
            switch (key) {
            case VK_LEFT: MoveCursor(-1, shift, ctrl); return;
            case VK_RIGHT: MoveCursor(1, shift, ctrl); return;
            case VK_UP: MoveCursorV(-1, shift); return;
            case VK_DOWN: MoveCursorV(1, shift); return;
            case VK_HOME: { int l = LineOfPos(cursorPos_); SetSel(ctrl ? 0 : LineStart(l), shift); return; }
            case VK_END: { int l = LineOfPos(cursorPos_); SetSel(ctrl ? (int)text_.size() : PosFromLineCol(l, LineLen(l)), shift); return; }
            case VK_PRIOR: MoveCursorV(-VisibleLines(), shift); return;
            case VK_NEXT: MoveCursorV(VisibleLines(), shift); return;
            case VK_BACK:
                if (!readOnly_) {
                    if (HasSelection()) DeleteSelection();
                    else if (cursorPos_ > 0) {
                        int n = 1;
                        if (cursorPos_ >= 2 && detail::IsLowSurrogate(text_[cursorPos_ - 1]) &&
                            detail::IsHighSurrogate(text_[cursorPos_ - 2])) n = 2;
                        int start = cursorPos_ - n;
                        ReplaceRangeInternal(start, n, std::wstring_view(),
                            SelectionState::Caret(start), true, true);
                    }
                }
                return;
            case VK_DELETE:
                if (!readOnly_) {
                    if (HasSelection()) DeleteSelection();
                    else if (cursorPos_ < (int)text_.size()) {
                        int n = 1;
                        if (cursorPos_ + 1 < (int)text_.size() &&
                            detail::IsHighSurrogate(text_[cursorPos_]) &&
                            detail::IsLowSurrogate(text_[cursorPos_ + 1])) n = 2;
                        ReplaceRangeInternal(cursorPos_, n, std::wstring_view(),
                            SelectionState::Caret(cursorPos_), true, true);
                    }
                }
                return;
            case VK_RETURN:
                if (!readOnly_) ReplaceSelectionWith(L"\n");
                return;
            case VK_TAB:
                if (!readOnly_) {
                    std::wstring tab = TabString();
                    ReplaceSelectionWith(std::wstring_view(tab));
                }
                return;
            }
        }
        void OnChar(wchar_t ch) override {
            if (readOnly_) return;
            // 合并 UTF-16 代理对（emoji / 超 BMP）后再整段插入
            std::wstring add;
            if (pendingHighSurrogate_ != 0) {
                wchar_t hi = pendingHighSurrogate_; pendingHighSurrogate_ = 0;
                if (detail::IsLowSurrogate(ch)) { add.push_back(hi); add.push_back(ch); }
                else {
                    add.push_back(hi);
                    if (detail::IsHighSurrogate(ch)) { pendingHighSurrogate_ = ch; }
                    else add.push_back(ch);
                }
            }
            else if (detail::IsHighSurrogate(ch)) { pendingHighSurrogate_ = ch; return; }
            else add.push_back(ch);
            if (add.empty()) return;
            for (wchar_t c : add) if (c < 32 || c == 127) return;   // 控制字符走 OnKeyDown
            ReplaceSelectionWith(std::wstring_view(add));
        }
        void SetCompositionText(const std::wstring& text, bool has, int cursorPos = -1) override {
            compositionText_ = text; hasComposition_ = has; if (cursorPos >= 0) compositionCursorPos_ = cursorPos;
            ResetBlink();   // IME 内左右移动也要强制显示并重置闪烁
            RequestRepaint();
        }

    private:
        struct SelectionState {
            int cursor = 0;
            int start = 0;
            int end = 0;
            int anchor = 0;
            static SelectionState Caret(int pos) {
                return { pos, pos, pos, pos };
            }
        };

        struct UndoEdit {
            int start = 0;
            std::wstring removed;
            std::wstring inserted;
            SelectionState before;
            SelectionState after;
        };

        struct LineMetrics {
            float height = 0.0f;
            float width = 0.0f;
            float rowH = 0.0f;
            bool measured = false;
        };
        struct LineEntry {
            ComPtr<IDWriteTextLayout> layout;
            float height = 0.0f;
            float width = 0.0f;
            float rowH = 0.0f;
            std::vector<int> runOff;
            std::vector<uint32_t> runColors;
        };
        struct CachedLine {
            LineEntry entry;
            uint64_t stamp = 0;
        };
        struct VisibleRange {
            int first = 0;
            int last = -1;
        };

        // ---- 行索引 ----
        void RebuildLines() {
            lineOffsets_.clear(); lineOffsets_.push_back(0);
            for (size_t i = 0; i < text_.size(); ++i) if (text_[i] == L'\n') lineOffsets_.push_back((int)i + 1);
            layoutCache_.clear();
            lineMetrics_.assign(lineOffsets_.size(), LineMetrics{});
        }
        int LineStart(int l) const { return lineOffsets_[l]; }
        int LineEnd(int l) const { return (l + 1 < (int)lineOffsets_.size()) ? lineOffsets_[l + 1] - 1 : (int)text_.size(); }
        int LineLen(int l) const { return LineEnd(l) - LineStart(l); }
        std::wstring LineText(int l) const { return text_.substr(LineStart(l), LineLen(l)); }
        int LineOfPos(int pos) const {
            int lo = 0, hi = (int)lineOffsets_.size() - 1;
            while (lo < hi) { int mid = (lo + hi + 1) / 2; if (LineStart(mid) <= pos) lo = mid; else hi = mid - 1; }
            return lo;
        }
        int PosFromLineCol(int l, int col) const { return LineStart(l) + Clamp(col, 0, LineLen(l)); }
        static std::wstring NormalizeCopy(const std::wstring& s) {
            if (s.find(L'\r') == std::wstring::npos) return s;
            std::wstring r;
            r.reserve(s.size());
            for (wchar_t c : s) if (c != L'\r') r.push_back(c);
            return r;
        }
        static void NormalizeInPlace(std::wstring& s) {
            if (s.find(L'\r') == std::wstring::npos) return;
            size_t out = 0;
            for (wchar_t c : s) if (c != L'\r') s[out++] = c;
            s.resize(out);
        }
        static int Clamp(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
        static bool IsWordChar(wchar_t c) { return (c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || c == L'_' || c >= 128; }
        static wchar_t LowerW(wchar_t c) { return (c >= L'A' && c <= L'Z') ? (wchar_t)(c - L'A' + L'a') : c; }
        void ClampCursor() {
            int n = (int)text_.size();
            cursorPos_ = Clamp(cursorPos_, 0, n); selStart_ = Clamp(selStart_, 0, n);
            selEnd_ = Clamp(selEnd_, 0, n); selAnchor_ = Clamp(selAnchor_, 0, n);
        }
        void CancelCursorBlink() {
            if (cursorBlinkToken_) {
                detail::CancelWindowDeadline(GetWindow(), cursorBlinkToken_);
                cursorBlinkToken_ = 0;
            }
        }
        // Discrete caret blink: schedule only the next toggle instead of
        // keeping the window in a 60 Hz animation loop while the caret waits.
        void ScheduleCursorBlink() {
            CancelCursorBlink();
            if (!focused_ || blinkInterval_ <= 0.0f) return;
            Window* w = GetWindow();
            if (!w) return;
            auto life = lifetime_;
            const uint64_t delayMs = (uint64_t)max(
                1.0, ceil((double)blinkInterval_ * 1000.0));
            cursorBlinkToken_ = detail::RegisterWindowDeadline(
                w, GetTickCount64() + delayMs, [this, life] {
                    if (!life->alive.load(std::memory_order_acquire)) return;
                    cursorBlinkToken_ = 0;
                    if (!focused_) return;
                    showCursor_ = !showCursor_;
                    blinkTime_ = 0.0f;
                    RequestRepaint();
                    ScheduleCursorBlink();
                });
        }
        void ResetBlink() {
            showCursor_ = true;
            blinkTime_ = 0.0f;
            ScheduleCursorBlink();
        }
        std::wstring TabString() const { return insertSpaces_ ? std::wstring(tabSize_, L' ') : std::wstring(1, L'\t'); }

        // ---- 度量 / 布局 ----
        float EmptyH() {
            if (emptyH_ > 0) return emptyH_;
            IDWriteFactory* f = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(baseFont_);
            if (f && fmt) { ComPtr<IDWriteTextLayout> lay; if (SUCCEEDED(f->CreateTextLayout(L"Ag", 2, fmt, 1e5f, 1e5f, &lay)) && lay) { DWRITE_TEXT_METRICS m{}; lay->GetMetrics(&m); emptyH_ = m.height; } }
            if (emptyH_ <= 0) emptyH_ = baseFont_.size * 1.35f;
            return emptyH_;
        }
        void InvalidateMetrics() { metricsDirtyFrom_ = 0; }
        void InvalidateMetricsFrom(int line) {
            line = max(0, line);
            metricsDirtyFrom_ = (metricsDirtyFrom_ < 0)
                ? line : min(metricsDirtyFrom_, line);
        }
        void ClearLineLayouts() {
            layoutCache_.clear();
            for (auto& m : lineMetrics_) m = LineMetrics{};
            metricsDirtyFrom_ = 0;
        }
        LineMetrics EstimateLineMetrics(int l) {
            const int start = LineStart(l), end = LineEnd(l);
            const float advance = max(1.0f, SpaceW());
            float em = max(1.0f, baseFont_.size);
            if ((int)rich_.size() > l) {
                for (const auto& run : rich_[(size_t)l])
                    em = max(em, run.font.size > 0.0f ? run.font.size : baseFont_.size);
            }
            float estimatedWidth = 0.0f;
            for (int i = start; i < end; ++i) {
                const wchar_t ch = text_[(size_t)i];
                if (ch == L'\t') {
                    const float tabW = advance * (float)tabSize_;
                    estimatedWidth = (floorf(estimatedWidth / max(1.0f, tabW)) + 1.0f) * tabW;
                }
                else if (ch >= 128) estimatedWidth += em;
                else estimatedWidth += advance * (em / max(1.0f, baseFont_.size));
                if (estimatedWidth > 1.0e9f) { estimatedWidth = 1.0e9f; break; }
            }
            LineMetrics m;
            // 普通文本的 DWrite 行高与 LineH() 完全一致；只有富文本显式放大字号时
            // 才使用近似放大值，避免未测量行的高度估计无故偏离可视测量结果。
            m.rowH = LineH();
            if ((int)rich_.size() > l) {
                for (const auto& run : rich_[(size_t)l]) {
                    const float size = run.font.size > 0.0f ? run.font.size : baseFont_.size;
                    if (size > baseFont_.size + 0.01f)
                        m.rowH = max(m.rowH, size * 1.35f);
                }
            }
            if (wrapMode_ == WrapMode::WidgetWidth && wrapWidth_ > 0.0f) {
                const float wrapped = estimatedWidth <= wrapWidth_
                    ? estimatedWidth : wrapWidth_;
                const int rows = max(1, (int)ceilf(estimatedWidth / max(1.0f, wrapWidth_)));
                m.height = (float)rows * m.rowH;
                m.width = wrapped;
            }
            else {
                m.height = m.rowH;
                m.width = estimatedWidth;
            }
            m.measured = false;
            return m;
        }
        size_t LayoutCacheCapacity() const {
            const float rowH = max(8.0f, lineSpacingH_ > 0.0f
                ? lineSpacingH_ : baseFont_.size * 1.35f);
            const int rows = max(1, (int)ceilf(max(1.0f, ViewH()) / rowH));
            return (size_t)Clamp(rows * 4 + 16, 64, 1024);
        }
        void TrimLayoutCache() {
            const size_t cap = LayoutCacheCapacity();
            while (layoutCache_.size() > cap) {
                auto victim = layoutCache_.end();
                for (auto it = layoutCache_.begin(); it != layoutCache_.end(); ++it)
                    if (victim == layoutCache_.end() ||
                        it->second.stamp < victim->second.stamp) victim = it;
                if (victim == layoutCache_.end()) break;
                layoutCache_.erase(victim);
            }
        }
        LineEntry* FindCachedLine(int l) {
            auto it = layoutCache_.find(l);
            if (it == layoutCache_.end()) return nullptr;
            it->second.stamp = ++layoutStamp_;
            return &it->second.entry;
        }
        // 依据当前内容尺寸更新滚动条（可见性 + 范围）。Arrange 与 Draw 都要调，否则内容变了但不改尺寸时滚动条不更新。
        void SyncBars(const Rect& r) {
            vBarVisible_ = (contentH_ > max(0.0f, r.height - (hBarVisible_ ? barW_ : 0.0f) - 4.0f));
            // 横向条：只要内容实际宽度超视口就显示 —— 换行模式下超长不可断的单词也会溢出
            hBarVisible_ = (contentW_ > max(0.0f, r.width - (vBarVisible_ ? barW_ : 0.0f) - GutterWidth() - 8.0f));
            ClampScroll();
            float vh = ViewH(), vw = ViewW();
            if (vBar_) { vBar_->Arrange(Rect(r.x + r.width - barW_, r.y, barW_, vh)); vBar_->SetVisibleNoInvalidate(vBarVisible_); vBar_->SetRange(scrollY_, maxScrollY_, max(0.0f, vh - 4.0f)); }
            if (hBar_) { hBar_->Arrange(Rect(r.x, r.y + r.height - barW_, vw, barW_)); hBar_->SetVisibleNoInvalidate(hBarVisible_); hBar_->SetRange(scrollX_, maxScrollX_, ContentViewW()); }
        }
        float LineH() {
            if (lineSpacingH_ > 0) return lineSpacingH_;
            // 统一行高只用拉丁度量：之前拿"中文国"取 max 会把行高撑到约 2 倍（CJK 回退字体行高大），
            // 导致 lineY_ 每行多累一倍 → 第 l 行 IME 候选 y ≈ 2 倍、换行符格子也被撑大。DPI 无关的 ×2 就是它。
            lineSpacingH_ = EmptyH();
            return lineSpacingH_;
        }
        float FontLineH(const FontSpec& spec) {
            IDWriteFactory* f = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(spec);
            if (!f || !fmt) return spec.size * 1.3f;
            ComPtr<IDWriteTextLayout> l;
            if (FAILED(f->CreateTextLayout(L"Ag", 2, fmt, 1e5f, 1e5f, &l)) || !l) return spec.size * 1.3f;
            DWRITE_TEXT_METRICS m{}; l->GetMetrics(&m);
            return m.height > 0 ? m.height : spec.size * 1.3f;
        }
        float SpaceW() {
            if (spaceW_ > 0) return spaceW_;
            IDWriteFactory* f = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(baseFont_);
            if (f && fmt) { ComPtr<IDWriteTextLayout> l; if (SUCCEEDED(f->CreateTextLayout(L" ", 1, fmt, 1e5f, 1e5f, &l)) && l) { DWRITE_TEXT_METRICS m{}; l->GetMetrics(&m); spaceW_ = m.width; } }
            if (spaceW_ <= 0) spaceW_ = baseFont_.size * 0.5f;
            return spaceW_;
        }
        IDWriteTextLayout* BuildLine(int l) {
            if (l < 0 || l >= LineCount()) return nullptr;
            if (LineEntry* cached = FindCachedLine(l)) return cached->layout.Get();
            IDWriteFactory* f = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(baseFont_);
            if (!f || !fmt) return nullptr;
            std::wstring t = LineText(l);
            float maxW = (wrapMode_ == WrapMode::WidgetWidth) ? max(8.0f, wrapWidth_) : 1.0e6f;
            ComPtr<IDWriteTextLayout> lay;
            ++lineLayoutCreations_;
            if (FAILED(f->CreateTextLayout(t.c_str(), (UINT32)t.size(), fmt, maxW, 1.0e6f, &lay)) || !lay) return nullptr;
            // 关键：FontManager 的 format 是 PARAGRAPH_ALIGNMENT_CENTER（为单行控件垂直居中而设）。
            // 多行布局必须改回 NEAR，否则整行被垂直居中到 1e6 高盒子的正中 → 画到视野外（文本/光标全不见）。
            lay->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            lay->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            lay->SetIncrementalTabStop(max(4.0f, tabSize_ * SpaceW()));   // 制表位 = tabSize 个空格宽（默认 DWrite 制表位偏宽）
            lay->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, LineH(), LineH() * 0.8f);   // 统一行高（否则含中日韩的那行会更高）
            lay->SetWordWrapping((wrapMode_ == WrapMode::WidgetWidth) ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
            DWRITE_TRIMMING tr = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
            lay->SetTrimming(&tr, nullptr);
            std::vector<TextRun> runs;
            if ((int)rich_.size() > l && !rich_[l].empty()) runs = rich_[l];
            else { TextRun r; r.text = t; r.font = baseFont_; r.color = textColor_; runs.push_back(r); }
            LineEntry e;
            float lh = LineH();
            int off = 0; e.runOff.push_back(0);
            for (auto& r : runs) {
                DWRITE_TEXT_RANGE range{ (UINT32)off, (UINT32)r.text.size() };
                FontSpec fs = r.font; if (fs.familyName.empty()) fs = baseFont_;
                lay->SetFontSize(fs.size, range);
                lay->SetFontWeight(fs.weight, range);
                lay->SetFontStyle(fs.style, range);
                lay->SetUnderline(r.underline, range);
                if (!fs.familyName.empty() && fs.familyName != baseFont_.familyName) lay->SetFontFamilyName(fs.familyName.c_str(), range);
                e.runColors.push_back(Argba(r.color));
                lh = max(lh, FontLineH(fs));   // 行高按该行最大字号取
                off += (int)r.text.size(); e.runOff.push_back(off);
            }
            lay->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, lh, lh * 0.8f);   // 行高按该行最大 Run 字号（大字号不再画到行外）
            DWRITE_TEXT_METRICS m{}; lay->GetMetrics(&m);
            // 行高 = 视觉行数 × lh：不能用 m.height（某些 DWrite 构建下 UNIFORM 会返回 ≈2×），
            // 也不能只记 1×lh（换行后一行有多视觉行 → 下一行会叠上来）。
            e.height = (m.lineCount > 0 ? (float)m.lineCount : 1.0f) * lh;
            e.rowH = lh;   // 单视觉行高（光标/行号用）
            e.width = m.width;
            e.layout = lay;

            const LineMetrics old = lineMetrics_[(size_t)l];
            LineMetrics measured;
            measured.height = e.height;
            measured.width = e.width;
            measured.rowH = e.rowH;
            measured.measured = true;
            if (!old.measured ||
                fabs(old.height - measured.height) > 0.01f ||
                fabs(old.width - measured.width) > 0.01f ||
                fabs(old.rowH - measured.rowH) > 0.01f) {
                lineMetrics_[(size_t)l] = measured;
                InvalidateMetricsFrom(l);
            }

            CachedLine cached;
            cached.entry = std::move(e);
            cached.stamp = ++layoutStamp_;
            auto inserted = layoutCache_.emplace(l, std::move(cached));
            TrimLayoutCache();
            return inserted.first->second.entry.layout.Get();
        }
        void EnsureMetrics() {
            if (lineMetrics_.size() != lineOffsets_.size()) {
                lineMetrics_.resize(lineOffsets_.size());
                metricsDirtyFrom_ = 0;   // 缓存已释放/不同步 → 必须全量重建
            }
            if (metricsDirtyFrom_ < 0) return;
            const int n = LineCount();
            int first = Clamp(metricsDirtyFrom_, 0, max(0, n - 1));
            if ((int)lineY_.size() <= first) first = 0;
            lineY_.resize(n + 1);
            lineH_.resize(n);
            float maxW = 0.0f;
            for (int l = 0; l < first; ++l)
                maxW = max(maxW, lineMetrics_[(size_t)l].width);
            float y = (first == 0) ? 0.0f : lineY_[(size_t)first];
            for (int l = first; l < n; ++l) {
                LineMetrics& m = lineMetrics_[(size_t)l];
                if (!m.measured) m = EstimateLineMetrics(l);
                lineY_[(size_t)l] = y;
                const float h = m.height;
                lineH_[(size_t)l] = h;
                y += h;
                maxW = max(maxW, m.width);
            }
            lineY_[(size_t)n] = y;
            contentH_ = y;
            contentW_ = maxW;
            metricsDirtyFrom_ = -1;
            ClampScroll();
        }
        VisibleRange ComputeVisibleRange() const {
            const int n = LineCount();
            if (n <= 0 || (int)lineY_.size() < n + 1) return { 0, -1 };
            const float top = scrollY_;
            const float bottom = top + max(1.0f, ViewH()) + 2.0f;
            int first = (int)(std::upper_bound(lineY_.begin(), lineY_.begin() + n, top)
                - lineY_.begin()) - 1;
            first = Clamp(first, 0, n - 1);
            int last = (int)(std::lower_bound(lineY_.begin() + first, lineY_.begin() + n, bottom)
                - lineY_.begin()) - 1;
            last = Clamp(last, first, n - 1);
            return { first, last };
        }
        VisibleRange RefreshViewportLayouts() {
            EnsureMetrics();
            VisibleRange range = ComputeVisibleRange();
            for (int pass = 0; pass < 4 && range.last >= range.first; ++pass) {
                bool metricsChanged = false;
                for (int l = range.first; l <= range.last; ++l) {
                    const LineMetrics before = lineMetrics_[(size_t)l];
                    BuildLine(l);
                    const LineMetrics& after = lineMetrics_[(size_t)l];
                    if (!before.measured ||
                        fabs(before.height - after.height) > 0.01f ||
                        fabs(before.width - after.width) > 0.01f ||
                        fabs(before.rowH - after.rowH) > 0.01f) {
                        metricsChanged = true;
                    }
                }
                if (metricsChanged) EnsureMetrics();
                const VisibleRange next = ComputeVisibleRange();
                const bool rangeChanged =
                    next.first != range.first || next.last != range.last;
                range = next;
                if (!metricsChanged && !rangeChanged) break;
            }
            TrimLayoutCache();
            return ComputeVisibleRange();
        }
        float GutterWidth() const {
            if (!showLineNumbers_) return 0.0f;
            int digits = 1, n = LineCount(); while (n >= 10) { n /= 10; ++digits; }
            return 8.0f + digits * (baseFont_.size * 0.62f);
        }
        void ClampScroll() {
            float vh = max(0.0f, ViewH() - 4.0f);
            maxScrollY_ = max(0.0f, contentH_ - vh);
            maxScrollX_ = max(0.0f, contentW_ - ContentViewW());   // 换行模式下长单词溢出也允许横向滚动
            scrollY_ = clamp(scrollY_, 0.0f, maxScrollY_);
            scrollX_ = clamp(scrollX_, 0.0f, maxScrollX_);
            targetScrollY_ = clamp(targetScrollY_, 0.0f, maxScrollY_);
            targetScrollX_ = clamp(targetScrollX_, 0.0f, maxScrollX_);
            if (vBar_) vBar_->SetValue(targetScrollY_);
            if (hBar_) hBar_->SetValue(targetScrollX_);
        }
        // ---- 坐标 ----
        float ContentLeft() const { return arrangedRect_.x + GutterWidth() + 4.0f; }
        float LineTop(int l) const { return arrangedRect_.y + 2.0f - scrollY_ + lineY_[l]; }
        int PosFromPoint(float x, float y) {
            EnsureMetrics();
            int n = LineCount(); if (n == 0) return 0;
            float ly = y - arrangedRect_.y - 2.0f + scrollY_;
            // 二分定位行：原为线性扫描，行数大时每次点击/拖选都要遍历全部行 → 拖动卡顿
            int l = (int)(std::upper_bound(lineY_.begin(), lineY_.end(), ly) - lineY_.begin()) - 1;
            if (l < 0) l = 0; else if (l > n - 1) l = n - 1;
            IDWriteTextLayout* lay = BuildLine(l); if (!lay) return LineStart(l);
            float lx = x - ContentLeft() + scrollX_;
            BOOL trail = FALSE, inside = FALSE; DWRITE_HIT_TEST_METRICS hm{};
            lay->HitTestPoint(lx, ly - lineY_[l], &trail, &inside, &hm);
            int inLine = hm.textPosition + (trail ? hm.length : 0);
            return PosFromLineCol(l, inLine);
        }
        Rect CaretRectAt(int pos) {
            EnsureMetrics();
            int l = LineOfPos(pos), col = pos - LineStart(l);
            IDWriteTextLayout* lay = BuildLine(l);
            float x = ContentLeft() - scrollX_, y = LineTop(l),
                h = ((int)lineMetrics_.size() > l && lineMetrics_[(size_t)l].rowH > 0
                    ? lineMetrics_[(size_t)l].rowH : LineH());
            if (lay) { float px = 0, py = 0; DWRITE_HIT_TEST_METRICS hm{}; if (SUCCEEDED(lay->HitTestTextPosition((UINT32)col, false, &px, &py, &hm))) { x += px; y += py; } }
            return Rect(x, y, 1.0f, h);   // 纯 pos 处
        }
        Rect CaretRect() { return CaretRectAt(cursorPos_); }
        // ---- 增量编辑：行索引与未修改行的布局缓存一起迁移 ----
        SelectionState CurrentSelection() const {
            return { cursorPos_, selStart_, selEnd_, selAnchor_ };
        }
        void ApplySelectionState(const SelectionState& s) {
            const int n = (int)text_.size();
            cursorPos_ = Clamp(s.cursor, 0, n);
            selStart_ = Clamp(s.start, 0, n);
            selEnd_ = Clamp(s.end, 0, n);
            selAnchor_ = Clamp(s.anchor, 0, n);
        }
        void PushUndoRecord(int start, std::wstring removed, std::wstring inserted,
                            const SelectionState& before, const SelectionState& after) {
            if (undoIndex_ < (int)undoStack_.size())
                undoStack_.resize((size_t)undoIndex_);   // 新编辑截断重做分支
            UndoEdit op;
            op.start = start;
            op.removed = std::move(removed);
            op.inserted = std::move(inserted);
            op.before = before;
            op.after = after;
            undoStack_.push_back(std::move(op));
            if (undoStack_.size() > 200)
                undoStack_.erase(undoStack_.begin());
            undoIndex_ = (int)undoStack_.size();
        }
        // 仅修改行索引/缓存索引，不修改 text_。调用者随后 replace/assign text_。
        int PrepareLineRangeEdit(int start, int oldLength, std::wstring_view inserted) {
            const int oldN = (int)lineOffsets_.size();
            const int oldSize = (int)text_.size();
            const int oldEnd = start + oldLength;
            const int firstLine = LineOfPos(start);
            int lastLine = (oldLength > 0) ? LineOfPos(oldEnd) : firstLine;
            lastLine = Clamp(lastLine, firstLine, oldN - 1);
            const int oldSuffixFirst = lastLine + 1;
            const int oldSegmentStart = lineOffsets_[(size_t)firstLine];
            const int oldSegmentEnd = (oldSuffixFirst < oldN)
                ? lineOffsets_[(size_t)oldSuffixFirst] : oldSize;
            const int delta = (int)inserted.size() - oldLength;

            std::vector<int> newOffsets;
            newOffsets.reserve((size_t)oldN + (size_t)max(0, delta) + 1);
            newOffsets.insert(newOffsets.end(), lineOffsets_.begin(),
                              lineOffsets_.begin() + firstLine + 1);
            int scanPos = oldSegmentStart;
            auto scan = [&](const wchar_t* p, size_t count) {
                for (size_t i = 0; i < count; ++i) {
                    if (p[i] == L'\n') newOffsets.push_back(scanPos + 1);
                    ++scanPos;
                }
            };
            if (start > oldSegmentStart)
                scan(text_.data() + oldSegmentStart, (size_t)(start - oldSegmentStart));
            if (!inserted.empty())
                scan(inserted.data(), inserted.size());
            if (oldSegmentEnd > oldEnd)
                scan(text_.data() + oldEnd, (size_t)(oldSegmentEnd - oldEnd));

            const int boundaryCount =
                (int)newOffsets.size() - (firstLine + 1);
            const int newSuffixFirst = (oldSuffixFirst < oldN)
                ? firstLine + boundaryCount : (int)newOffsets.size();
            for (int i = oldSuffixFirst + 1; i < oldN; ++i)
                newOffsets.push_back(lineOffsets_[(size_t)i] + delta);

            // 完整历史只迁移轻量 LineMetrics；DWrite 布局缓存仅重映射少量可见项，
            // 受影响行淘汰，未修改的可见行继续复用。
            if ((int)lineMetrics_.size() != oldN) lineMetrics_.resize((size_t)oldN);
            const int oldAffected = oldSuffixFirst - firstLine;
            const int newAffected = newSuffixFirst - firstLine;
            if (newAffected > oldAffected) {
                lineMetrics_.insert(lineMetrics_.begin() + oldSuffixFirst,
                    (size_t)(newAffected - oldAffected), LineMetrics{});
            }
            else if (newAffected < oldAffected) {
                lineMetrics_.erase(lineMetrics_.begin() + firstLine + newAffected,
                    lineMetrics_.begin() + firstLine + oldAffected);
            }
            for (int i = 0; i < newAffected; ++i)
                lineMetrics_[(size_t)(firstLine + i)] = LineMetrics{};
            if (!layoutCache_.empty()) {
                const int shift = newAffected - oldAffected;
                std::unordered_map<int, CachedLine> remapped;
                remapped.reserve(layoutCache_.size());
                for (auto& kv : layoutCache_) {
                    const int oldIndex = kv.first;
                    int newIndex = oldIndex;
                    if (oldIndex >= firstLine && oldIndex < oldSuffixFirst) continue;
                    if (oldIndex >= oldSuffixFirst) newIndex = oldIndex + shift;
                    remapped.emplace(newIndex, std::move(kv.second));
                }
                layoutCache_ = std::move(remapped);
            }
            lineOffsets_ = std::move(newOffsets);
            return firstLine;
        }

        bool ReplaceRangeInternal(int start, int oldLength, std::wstring_view inserted,
                                  const SelectionState& after, bool recordUndo,
                                  bool notify) {
            const int n = (int)text_.size();
            start = Clamp(start, 0, n);
            oldLength = Clamp(oldLength, 0, n - start);
            if (oldLength == 0 && inserted.empty()) return false;
            const SelectionState before = CurrentSelection();
            std::wstring removed = oldLength > 0
                ? text_.substr((size_t)start, (size_t)oldLength) : std::wstring();
            const int dirtyFrom = PrepareLineRangeEdit(start, oldLength, inserted);
            if (inserted.empty()) {
                text_.erase((size_t)start, (size_t)oldLength);
            }
            else {
                text_.replace((size_t)start, (size_t)oldLength,
                              inserted.data(), inserted.size());
            }
            ApplySelectionState(after);
            InvalidateMetricsFrom(dirtyFrom);
            InvalidateLayout();
            if (recordUndo) {
                PushUndoRecord(start, std::move(removed),
                    std::wstring(inserted), before, after);
            }
            if (notify) {
                ResetBlink();
                TextChanged(text_);
                SelectionChanged();
                NotifyCursor();
                EnsureVisible_ = true;
                RequestRepaint();
            }
            return true;
        }

        bool ReplaceSelectionWith(std::wstring_view inserted) {
            const int start = selStart_;
            const int oldLength = selEnd_ - selStart_;
            SelectionState after = SelectionState::Caret(start + (int)inserted.size());
            return ReplaceRangeInternal(start, oldLength, inserted, after, true, true);
        }

        bool ReplaceWholeTextWithUndo(std::wstring&& next, const SelectionState& after) {
            const int oldN = (int)text_.size();
            const int newN = (int)next.size();
            const int limit = min(oldN, newN);
            int prefix = 0;
            while (prefix < limit && text_[(size_t)prefix] == next[(size_t)prefix]) ++prefix;
            int suffix = 0;
            while (suffix < limit - prefix &&
                   text_[(size_t)(oldN - 1 - suffix)] ==
                       next[(size_t)(newN - 1 - suffix)]) ++suffix;
            const int oldLength = oldN - prefix - suffix;
            const int newLength = newN - prefix - suffix;
            std::wstring inserted = next.substr((size_t)prefix, (size_t)newLength);
            return ReplaceRangeInternal(prefix, oldLength,
                std::wstring_view(inserted), after, true, true);
        }

        void SetPlainTextNormalized(std::wstring&& next) {
            if (!rich_.empty()) {
                text_ = std::move(next);
                ClampCursor();
                RebuildLines();
                InvalidateMetrics();
                InvalidateLayout();
                ClearUndoHistory();
                TextChanged(text_);
                SelectionChanged();
                NotifyCursor();
                RequestRepaint();
                return;
            }
            const int oldN = (int)text_.size();
            const int newN = (int)next.size();
            const int limit = min(oldN, newN);
            int prefix = 0;
            while (prefix < limit && text_[(size_t)prefix] == next[(size_t)prefix]) ++prefix;
            int suffix = 0;
            while (suffix < limit - prefix &&
                   text_[(size_t)(oldN - 1 - suffix)] ==
                       next[(size_t)(newN - 1 - suffix)]) ++suffix;
            const bool identical = prefix == oldN && prefix == newN;
            if (!identical) {
                const int oldLength = oldN - prefix - suffix;
                const int newLength = newN - prefix - suffix;
                std::wstring_view inserted(next.data() + prefix, (size_t)newLength);
                const int dirtyFrom = PrepareLineRangeEdit(prefix, oldLength, inserted);
                text_ = std::move(next);
                ClampCursor();
                InvalidateMetricsFrom(dirtyFrom);
                InvalidateLayout();
            }
            else {
                ClampCursor();
            }
            ClearUndoHistory();
            TextChanged(text_);
            SelectionChanged();
            NotifyCursor();
            RequestRepaint();
        }

        void DeleteSelection() {
            if (selStart_ == selEnd_) return;
            const int start = selStart_;
            const int oldLength = selEnd_ - selStart_;
            ReplaceRangeInternal(start, oldLength, std::wstring_view(),
                SelectionState::Caret(start), true, true);
        }
        void MoveCursor(int d, bool shift, bool word) {
            int pos = cursorPos_;
            if (word) { if (d > 0) { int n = (int)text_.size(); while (pos < n && IsWordChar(text_[pos])) pos++; while (pos < n && !IsWordChar(text_[pos])) pos++; } else { while (pos > 0 && !IsWordChar(text_[pos - 1])) pos--; while (pos > 0 && IsWordChar(text_[pos - 1])) pos--; } }
            else {
                pos = Clamp(pos + d, 0, (int)text_.size());
                // 代理对按“一个字符”移动（不落在高低代理之间）
                if (d > 0 && pos < (int)text_.size() && detail::IsLowSurrogate(text_[pos])) pos++;
                else if (d < 0 && pos > 0 && detail::IsLowSurrogate(text_[pos])) pos--;
            }
            SetSel(pos, shift);
        }
        void MoveCursorV(int dlines, bool shift) {
            int l = LineOfPos(cursorPos_), col = cursorPos_ - LineStart(l);
            int nl = Clamp(l + dlines, 0, LineCount() - 1);
            SetSel(PosFromLineCol(nl, col), shift);
        }
        void SetSel(int pos, bool shift) {
            pos = Clamp(pos, 0, (int)text_.size());
            if (shift) { selStart_ = min(selAnchor_, pos); selEnd_ = max(selAnchor_, pos); }
            else { selAnchor_ = pos; selStart_ = selEnd_ = pos; }
            cursorPos_ = pos;
            ResetBlink(); SelectionChanged(); NotifyCursor(); EnsureVisible_ = true; RequestRepaint();
        }
        void SetCursorImpl(int pos, bool keepSel) {
            bool _hadSel = (selStart_ != selEnd_);
            if (!keepSel) { selAnchor_ = pos; selStart_ = selEnd_ = pos; }
            cursorPos_ = pos; ResetBlink(); NotifyCursor(); EnsureVisible_ = true;
            if (!keepSel && _hadSel) SelectionChanged();   // 清除选区也要通知（与其它改选区路径一致）
            RequestRepaint();
        }
        int VisibleLines() { float lh = EmptyH(); return lh > 0 ? max(1, (int)((arrangedRect_.height - 4.0f) / lh)) : 1; }
        void WordBounds(int pos, int& a, int& b) const {
            int n = (int)text_.size(); a = b = Clamp(pos, 0, n);
            if (a < n && !IsWordChar(text_[a])) { while (a > 0 && !IsWordChar(text_[a - 1])) a--; while (b < n && !IsWordChar(text_[b])) b++; return; }
            while (a > 0 && IsWordChar(text_[a - 1])) a--; while (b < n && IsWordChar(text_[b])) b++;
        }
        void DoEnsureVisible() {
            EnsureMetrics();
            int l = LineOfPos(cursorPos_);
            float top = lineY_[l], bot = lineY_[l] + (l < (int)lineH_.size() ? lineH_[l] : EmptyH());
            float vh = max(0.0f, ViewH() - 4.0f);
            if (top < scrollY_) scrollY_ = top;
            else if (bot > scrollY_ + vh) scrollY_ = bot - vh;
            // 水平：光标在视口外才滚
            Rect c = CaretRect();
            float vw = ContentViewW();
            float lx = c.x - (arrangedRect_.x + GutterWidth() + 4.0f) + scrollX_;   // 光标的内容坐标 x
            if (lx < scrollX_) scrollX_ = lx;
            else if (lx > scrollX_ + vw) scrollX_ = lx - vw;
            targetScrollX_ = scrollX_; targetScrollY_ = scrollY_;   // 直接吸附，避免与缓动互拉 → 连续键入时抖动
            ClampScroll(); RequestRepaint();
        }
        // ---- 剪贴板 ----
        static void SetClipboard(const std::wstring& s) {
            if (!OpenClipboard(nullptr)) return;
            EmptyClipboard();
            size_t bytes = (s.size() + 1) * sizeof(wchar_t);
            HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, bytes);
            if (h) { void* p = GlobalLock(h); if (p) { memcpy(p, s.c_str(), bytes); GlobalUnlock(h); SetClipboardData(CF_UNICODETEXT, h); } }
            CloseClipboard();
        }
        static std::wstring GetClipboard() {
            std::wstring r;
            if (!OpenClipboard(nullptr)) return r;
            if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) { if (const wchar_t* p = (const wchar_t*)GlobalLock(h)) { r = p; GlobalUnlock(h); } }
            CloseClipboard();
            return r;
        }
        // ---- 杂项 ----
        static uint32_t Argba(Color c) {
            int a = (int)(c.a * 255 + 0.5f), rr = (int)(c.r * 255 + 0.5f), g = (int)(c.g * 255 + 0.5f), b = (int)(c.b * 255 + 0.5f);
            return ((uint32_t)a << 24) | ((uint32_t)rr << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        }
        ID2D1SolidColorBrush* BrushFor(ID2D1RenderTarget* rt, uint32_t argb) {
            auto it = brushCache_.find(argb); if (it != brushCache_.end()) return it->second.Get();
            if (!rt) return nullptr;
            ComPtr<ID2D1SolidColorBrush> b;
            D2D1_COLOR_F c = D2D1::ColorF(((argb >> 16) & 0xFF) / 255.0f, ((argb >> 8) & 0xFF) / 255.0f, (argb & 0xFF) / 255.0f, ((argb >> 24) & 0xFF) / 255.0f);
            if (SUCCEEDED(rt->CreateSolidColorBrush(c, b.GetAddressOf())) && b) { brushCache_[argb] = b; return b.Get(); }
            return nullptr;
        }
        void Fill(ID2D1RenderTarget* rt, const D2D1_RECT_F& r, Color c, ComPtr<ID2D1SolidColorBrush>& brush) {
            if (c.a <= 0.0f) return;
            if (!brush) { brush.Reset(); rt->CreateSolidColorBrush(c.ToD2D(), brush.GetAddressOf()); }
            else brush->SetColor(c.ToD2D());
            if (brush && r.right > r.left && r.bottom > r.top) rt->FillRectangle(r, brush.Get());
        }
        void NotifyCursor() { int l = LineOfPos(cursorPos_); CursorPositionChanged(l, cursorPos_ - LineStart(l)); }

        // ---- 成员 ----
        std::wstring text_, placeholder_;
        std::vector<int> lineOffsets_;
        std::vector<std::vector<TextRun>> rich_;
        std::vector<SyntaxSpan> syntaxSpans_;
        std::vector<LineMetrics> lineMetrics_;
        std::unordered_map<int, CachedLine> layoutCache_;
        uint64_t layoutStamp_ = 0;
        std::vector<float> lineY_, lineH_;
        float contentH_ = 0, contentW_ = 0, wrapWidth_ = 0, emptyH_ = 0, spaceW_ = 0;
        int metricsDirtyFrom_ = 0;   // -1 干净；0 全量；>0 从该行起重新度量
        unsigned long long lineLayoutCreations_ = 0;
        int cursorPos_ = 0, selStart_ = 0, selEnd_ = 0, selAnchor_ = 0;
        bool readOnly_ = false, focused_ = false, showCursor_ = false, hovered_ = false, dragging_ = false;
        wchar_t pendingHighSurrogate_ = 0;   // 代理对高代理暂存（等低代理凑成完整 emoji）
        bool showNewlines_ = false;
        float dragX_ = 0, dragY_ = 0;
        float blinkTime_ = 0, blinkInterval_ = 0.5f;
        uint64_t cursorBlinkToken_ = 0;
        bool showLineNumbers_ = false, showCurrentLine_ = false, insertSpaces_ = true;
        int tabSize_ = 4;
        float cornerRadius_ = 6.0f;
        WrapMode wrapMode_ = WrapMode::NoWrap;
        FontSpec baseFont_;
        Color textColor_ = DefaultTextColor, bgColor_ = DefaultBgColor, selectionColor_ = DefaultSelectionColor;
        Color gutterTextColor_ = DefaultGutterTextColor, gutterBgColor_ = DefaultGutterBgColor;
        Color currentLineColor_ = DefaultCurrentLineColor, cursorColor_ = DefaultCursorColor, borderColor_ = DefaultBorderColor;
        float scrollX_ = 0, scrollY_ = 0, targetScrollX_ = 0, targetScrollY_ = 0, maxScrollX_ = 0, maxScrollY_ = 0;
        float lineSpacingH_ = 0;
        float barW_ = 10.0f;
        bool vBarVisible_ = false, hBarVisible_ = false;
        std::shared_ptr<ScrollBar> vBar_, hBar_;
        bool EnsureVisible_ = false;
        std::wstring compositionText_; bool hasComposition_ = false; int compositionCursorPos_ = 0;
        std::vector<UndoEdit> undoStack_; int undoIndex_ = 0;
        std::unordered_map<uint32_t, ComPtr<ID2D1SolidColorBrush>> brushCache_;
        ComPtr<ID2D1SolidColorBrush> bgBrush_, gutterBrush_, selectionBrush_, curLineBrush_, textBrush_, gutterTextBrush_, cursorBrush_, borderBrush_, newlineBrush_;
    };

    // ===================== 设置列表（自绘行：图标 / 文本 / 副标题 / 箭头 / 分隔线，可点）=====================
    struct SettingsRowData {
        Icon icon = Icon::None;
        std::wstring text, subtitle, id;
        std::function<void()> onClick;
    };
    class SettingsList : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"SettingsList"; }
        StyleState GetStyleState() const override {
            // Row hover is resolved with "row" + item index; keep the whole
            // settings surface out of the generic root Hover state.
            return static_cast<StyleState>(
                static_cast<uint32_t>(UIElement::GetStyleState()) &
                ~static_cast<uint32_t>(StyleState::Hover));
        }
        ZSignal<int> RowClicked;
        inline static float RowHeight = 56.0f;
        inline static float DefaultWidth = 240.0f;   // ?????????????? Card/Grid ???? 0 ????
        inline static Color TextCol = Color::FromArgb(255, 40, 40, 40), SubCol = Color::FromArgb(255, 140, 140, 140),
                             HoverCol = Color::FromArgb(255, 246, 246, 246), DivCol = Color::FromArgb(255, 236, 236, 236);
        static void SetDefaultColors(Color text, Color sub, Color hover, Color div) { TextCol = text; SubCol = sub; HoverCol = hover; DivCol = div; }
        int AddRow(Icon icon, const std::wstring& text, const std::wstring& subtitle = L"", std::function<void()> onClick = nullptr, const std::wstring& id = L"") {
            rows_.push_back({ icon, text, subtitle, id, std::move(onClick) });
            InvalidateLayout(); RequestRepaint(); return (int)rows_.size() - 1;
        }
        void ClearRows() { rows_.clear(); hover_ = -1; InvalidateLayout(); RequestRepaint(); }
        int RowCount() const { return (int)rows_.size(); }
        HCURSOR GetPointerCursorAt(float x, float y, bool pressed) const override {
            if (!IsEffectivelyEnabled() || normalPointer_ || (pressed && pressedPointer_)) return GetPointerCursor(pressed);
            return LoadCursor(nullptr, arrangedRect_.Contains(x,y) && IndexAt(y)>=0 ? IDC_HAND : IDC_ARROW);
        }
        Size MeasureOverride(const Size& avail) override {
            float w = (width_ > 0.0f) ? width_
                    : ((avail.width != FLT_MAX && avail.width > 0.0f) ? avail.width : DefaultWidth);
            float h = (height_ > 0.0f) ? height_ : (float)rows_.size() * RowHeight;
            return Size(w, h);
        }
        void Draw(ID2D1RenderTarget* rt) override {
            const Rect& r = arrangedRect_;
            StyleSnapshot rootDefaults;
            rootDefaults.values[StyleTokens::BackgroundFill] = StyleFill::None();
            StyleSnapshot rootStyle = ResolveElementStyle(
                this, L"root", GetStyleState(), rootDefaults);
            if (rootStyle.GetFill(StyleTokens::BackgroundFill, StyleFill::None()).kind != StyleFill::Kind::None) {
                PaintStyleFill(rt, r,
                    rootStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(0.0f)),
                    rootStyle.GetFill(StyleTokens::BackgroundFill, StyleFill::None()),
                    rootStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            }
            for (int i = 0; i < (int)rows_.size(); ++i) {
                float y = r.y + i * RowHeight;
                StyleSnapshot rowDefaults;
                rowDefaults.values[StyleTokens::TextColor] = TextCol;
                rowDefaults.values[StyleTokens::TextColorSecondary] = SubCol;
                rowDefaults.values[StyleTokens::RowHoverFill] = StyleFill::Solid(HoverCol);
                rowDefaults.values[StyleTokens::GridLineColor] = DivCol;
                rowDefaults.values[StyleTokens::CornerRadius] = StyleCorners(5.0f);
                const StyleState rowState = i == hover_ ? StyleState::Hover : StyleState::Normal;
                StyleSnapshot rowStyle = ResolveElementStyle(
                    this, L"row", rowState, rowDefaults, i, -1);
                const Color rowText = rowStyle.GetColor(StyleTokens::TextColor, TextCol);
                const Color rowSub = rowStyle.GetColor(StyleTokens::TextColorSecondary, SubCol);
                if (i == hover_) {
                    PaintStyleFill(rt,
                        Rect(r.x + 4, y + 2, r.width - 8, RowHeight - 4),
                        rowStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(5.0f)),
                        rowStyle.GetFill(StyleTokens::RowHoverFill,
                            StyleFill::Solid(HoverCol)),
                        rowStyle.GetFloat(StyleTokens::Opacity, 1.0f));
                }
                if (i > 0) {
                    const Color divider = rowStyle.GetColor(StyleTokens::GridLineColor, DivCol);
                    if (!dB_) rt->CreateSolidColorBrush(divider.ToD2D(), dB_.GetAddressOf());
                    else dB_->SetColor(divider.ToD2D());
                    if (dB_) rt->DrawLine(D2D1::Point2F(r.x + 52, y), D2D1::Point2F(r.x + r.width - 18, y), dB_.Get(), 1.0f);
                }
                FontSpec fi; fi.familyName = IconFontFamily(); fi.size = 20.0f;
                if (rows_[i].icon != Icon::None) { float iy = y + RowHeight * 0.5f - 12.0f; DrawTextWithEllipsis(rt, IconGlyph(rows_[i].icon), D2D1::RectF(r.x + 16, iy, r.x + 16 + 24, iy + 24), rowText.ToD2D(), fi, iB_, nullptr, true, TextHAlign::Center); }
                FontSpec ft = GetEffectiveFontSpec(); ft.size = 15.0f;
                bool hasSub = !rows_[i].subtitle.empty();
                { float ty = y + (hasSub ? 10.0f : RowHeight * 0.5f - 11.0f); DrawTextWithEllipsis(rt, rows_[i].text, D2D1::RectF(r.x + 52, ty, r.x + r.width - 18 - 24, ty + 22), rowText.ToD2D(), ft, tB_, nullptr, false, TextHAlign::Left); }
                if (hasSub) { FontSpec fs = GetEffectiveFontSpec(); fs.size = 12.0f; DrawTextWithEllipsis(rt, rows_[i].subtitle, D2D1::RectF(r.x + 52, y + 32, r.x + r.width - 18 - 24, y + 32 + 16), rowSub.ToD2D(), fs, sB_, nullptr, false, TextHAlign::Left); }
                FontSpec fc; fc.familyName = IconFontFamily(); fc.size = 12.0f;
                { float cy = y + RowHeight * 0.5f - 9.0f; DrawTextWithEllipsis(rt, IconGlyph(Icon::ChevronRight), D2D1::RectF(r.x + r.width - 18 - 20, cy, r.x + r.width - 18, cy + 18), rowSub.ToD2D(), fc, sB_, nullptr, true, TextHAlign::Center); }
            }
        }
        UIElement* HitTest(float x, float y) override { return (visible_ && arrangedRect_.Contains(x, y)) ? this : nullptr; }
        void OnMouseMove(float x, float y) override {
            int i = IndexAt(y);
            if (i != hover_) {
                RequestRowDamage(hover_);
                hover_ = i;
                RequestRowDamage(hover_);
            }
        }
        void OnMouseLeave() override {
            if (hover_ != -1) {
                RequestRowDamage(hover_);
                hover_ = -1;
            }
        }
        void OnMouseDown(float x, float y) override { int i = IndexAt(y); if (i >= 0) { if (rows_[i].onClick) rows_[i].onClick(); RowClicked(i); } }
        void ReleaseDeviceResources() override { hoverB_.Reset(); dB_.Reset(); iB_.Reset(); tB_.Reset(); sB_.Reset(); UIElement::ReleaseDeviceResources(); }
    private:
        void RequestRowDamage(int index) {
            if (index < 0 || index >= (int)rows_.size()) return;
            const Rect& r = arrangedRect_;
            RequestRepaint(Rect(r.x + 4.0f, r.y + index * RowHeight + 2.0f,
                max(0.0f, r.width - 8.0f), max(0.0f, RowHeight - 4.0f)));
        }
        int IndexAt(float y) const {
            if (rows_.empty() || !arrangedRect_.Contains(arrangedRect_.x, y)) return -1;
            int i = (int)((y - arrangedRect_.y) / RowHeight);
            return (i >= 0 && i < (int)rows_.size()) ? i : -1;
        }
        std::vector<SettingsRowData> rows_;
        int hover_ = -1;
        ComPtr<ID2D1SolidColorBrush> hoverB_, dB_, iB_, tB_, sB_;
    };


} // namespace ZufyUI
