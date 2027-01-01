#pragma once
#include "ZufyUI/controls/ComboToggleControls.h"

namespace ZufyUI {

    // ============================================================================
    // ScrollBar：可复用的滚动条控件（纵向/横向）。
    //   - 自带 hover 扩张动画 + 空闲缩小动画（不依赖宿主）
    //   - 数值变化通过 ValueChanged 回调交给宿主（ScrollViewer / TabView ...）
    //   - 宿主每帧用 SetRange(value, maxValue, viewportSize) 推入最新范围
    // ============================================================================
    struct ScrollBarStyle {
        float width = 8.0f;
        float minLength = 20.0f;
        float hitExtra = 6.0f;
        float idleDelay = 2.0f;
        float animationSpeed = 14.0f;
        float shrinkRatio = 0.30f;
        float thumbInset = 1.0f;
        float cornerRadius = -1.0f;   // < 0: half width / height
        bool autoShrink = true;
        Color track = Color(0.0f, 0.0f, 0.0f, 0.06f);
        Color thumb = Color(0.50f, 0.50f, 0.50f, 0.90f);
        Color hoverThumb = Color(0.30f, 0.30f, 0.30f, 1.0f);
    };

    class ScrollBar : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"ScrollBar"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (hovering_ || hoverProgress_ > 0.001f) state |= StyleState::Hover;
            if (dragging_) state |= StyleState::Pressed | StyleState::Dragging;
            return state;
        }
        float DebugAnimationProgress() const override { return hoverProgress_; }
        inline static float DefaultWidth = 8.0f;
        inline static float DefaultMinLength = 20.0f;
        inline static float DefaultHitExtra = 6.0f;
        inline static float DefaultIdleDelay = 2.0f;
        inline static float DefaultAnimationSpeed = 14.0f;
        inline static float ShrunkWidthRatio = 0.30f;   // 完全收缩时的粗细比例（Draw 用；宿主可据此留边）
        inline static D2D1_COLOR_F DefaultThumbColor = D2D1::ColorF(0.5f, 0.5f, 0.5f, 0.9f);
        inline static D2D1_COLOR_F DefaultHoverThumbColor = D2D1::ColorF(0.3f, 0.3f, 0.3f, 1.0f);
        inline static D2D1_COLOR_F DefaultTrackColor = D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.06f);
        // 供主题钩子调用：让"主题切换之后新建"的滚动条也拿到当前主题色
        //   （否则它们仍是上面这套浅色默认值——深色主题下轨道几乎不可见）
        static void SetDefaultColors(D2D1_COLOR_F thumb, D2D1_COLOR_F hoverThumb, D2D1_COLOR_F track) {
            DefaultThumbColor = thumb; DefaultHoverThumbColor = hoverThumb; DefaultTrackColor = track;
        }

        std::function<void(float, bool animate)> ValueChanged;   // 用户拖动/点轨道 → (新值, 是否平滑)

        explicit ScrollBar(bool vertical) : vertical_(vertical) {
            visible_ = false;
            SetPointerCursors(LoadCursor(nullptr, IDC_HAND), LoadCursor(nullptr, vertical ? IDC_SIZENS : IDC_SIZEWE), nullptr);
            bleed_ = 4.0f;
            width_ = 0; height_ = 0;
            trackColor_ = DefaultTrackColor;
            thumbColor_ = DefaultThumbColor;
            hoverThumbColor_ = DefaultHoverThumbColor;
            lastActive_ = (double)GetTickCount64();   // 初始视为刚活跃（不缩小）
        }

        bool UseCache() const override { return false; }
        HCURSOR GetPointerCursorAt(float, float, bool pressed) const override {
            return GetPointerCursor(pressed && dragging_);
        }

        // ---- 宿主每帧推入范围 ----
        void SetRange(float value, float maxValue, float viewportSize) {
            if (value != value_) MarkActive();        // 值变了（滚动/动画）→ 保持不缩小
            value_ = value; maxValue_ = maxValue; viewportSize_ = viewportSize;
        }
        void SetValue(float v) { value_ = v; }
        float GetValue() const { return value_; }
        bool IsVertical() const { return vertical_; }

        // ---- 样式 ----
        void SetBarWidth(float w) {
            barWidth_ = max(1.0f, w);
            SetBleed(max(4.0f, barWidth_ * 0.25f + 2.0f));
        }
        float GetBarWidth() const { return barWidth_; }
        void SetMinLength(float l) { minLength_ = max(4.0f, l); }
        void SetHitExtra(float e) { hitExtra_ = max(0.0f, e); }
        void SetColors(D2D1_COLOR_F thumb, D2D1_COLOR_F hoverThumb, D2D1_COLOR_F track) { MarkUserColor();
            thumbColor_ = thumb; hoverThumbColor_ = hoverThumb; trackColor_ = track; RequestRepaint();
            if (!ThemeManager::IsApplying()) {
                SetStyleValue(StyleTokens::ScrollThumbFill, Color::FromD2D(thumb));
                SetStyleValue(StyleTokens::ScrollThumbFillHover, Color::FromD2D(hoverThumb));
                SetStyleValue(StyleTokens::ScrollTrackFill, StyleFill::Solid(Color::FromD2D(track)));
            }
        }
        void SetIdleDelay(float s) { idleDelay_ = max(0.0f, s); }
        void SetAutoShrink(bool on) { autoShrink_ = on; RequestRepaint(); }
        void SetStyle(const ScrollBarStyle& style) {
            MarkUserColor();
            barWidth_ = max(1.0f, style.width);
            SetBleed(max(4.0f, barWidth_ * 0.25f + 2.0f));
            minLength_ = max(4.0f, style.minLength);
            hitExtra_ = max(0.0f, style.hitExtra);
            idleDelay_ = max(0.0f, style.idleDelay);
            animSpeed_ = max(0.1f, style.animationSpeed);
            widthShrinkRatio_ = clamp(style.shrinkRatio, 0.0f, 1.0f);
            thumbInset_ = max(0.0f, style.thumbInset);
            cornerRadius_ = style.cornerRadius;
            autoShrink_ = style.autoShrink;
            trackColor_ = style.track.ToD2D();
            thumbColor_ = style.thumb.ToD2D();
            hoverThumbColor_ = style.hoverThumb.ToD2D();
            if (!ThemeManager::IsApplying()) {
                SetStyleValue(StyleTokens::ScrollTrackFill, StyleFill::Solid(style.track));
                SetStyleValue(StyleTokens::ScrollThumbFill, style.thumb);
                SetStyleValue(StyleTokens::ScrollThumbFillHover, style.hoverThumb);
            }
            RequestRepaint();
        }
        ScrollBarStyle GetStyle() const {
            ScrollBarStyle style;
            style.width = barWidth_;
            style.minLength = minLength_;
            style.hitExtra = hitExtra_;
            style.idleDelay = idleDelay_;
            style.animationSpeed = animSpeed_;
            style.shrinkRatio = widthShrinkRatio_;
            style.thumbInset = thumbInset_;
            style.cornerRadius = cornerRadius_;
            style.autoShrink = autoShrink_;
            style.track = Color::FromD2D(trackColor_);
            style.thumb = Color::FromD2D(thumbColor_);
            style.hoverThumb = Color::FromD2D(hoverThumbColor_);
            return style;
        }
        void MarkActive() { lastActive_ = (double)GetTickCount64(); }

        // ---- UIElement ----
        Size MeasureOverride(const Size&) override {
            return vertical_ ? Size(barWidth_, 100.0f) : Size(100.0f, barWidth_);
        }
        UIElement* HitTest(float x, float y) override {
            if (!visible_) return nullptr;
            Rect r = GetArrangedRect();
            Rect hot(r.x - hitExtra_, r.y - hitExtra_, r.width + hitExtra_ * 2, r.height + hitExtra_ * 2);
            return hot.Contains(x, y) ? this : nullptr;
        }
        void OnMouseEnter() override { hovering_ = true; MarkActive(); RequestRepaint(); }
        void OnMouseLeave() override { hovering_ = false; MarkActive(); if (!dragging_) RequestRepaint(); }
        void OnMouseDown(float x, float y) override {
            MarkActive();
            Rect r = GetArrangedRect();
            float pos, len; GetThumbInfo(r, pos, len);
            if (vertical_) {
                float start = r.y + pos, end = start + len;
                if (y >= start && y <= end) { dragging_ = true; dragStartMouse_ = y; dragStartValue_ = value_; }
                else { float ratio = (r.height > len) ? (y - r.y - len * 0.5f) / (r.height - len) : 0.0f; Fire(clamp(ratio * maxValue_, 0.0f, maxValue_), true); }
            }
            else {
                float start = r.x + pos, end = start + len;
                if (x >= start && x <= end) { dragging_ = true; dragStartMouse_ = x; dragStartValue_ = value_; }
                else { float ratio = (r.width > len) ? (x - r.x - len * 0.5f) / (r.width - len) : 0.0f; Fire(clamp(ratio * maxValue_, 0.0f, maxValue_), true); }
            }
        }
        void OnMouseMove(float x, float y) override {
            if (!dragging_) return;
            MarkActive();
            Rect r = GetArrangedRect();
            if (vertical_) {
                float len = ThumbLength(r.height);
                if (r.height > len) { float ratio = (y - dragStartMouse_) / (r.height - len); Fire(clamp(dragStartValue_ + ratio * maxValue_, 0.0f, maxValue_), false); }
            }
            else {
                float len = ThumbLength(r.width);
                if (r.width > len) { float ratio = (x - dragStartMouse_) / (r.width - len); Fire(clamp(dragStartValue_ + ratio * maxValue_, 0.0f, maxValue_), false); }
            }
        }
        void OnMouseUp(float, float) override { if (dragging_) { dragging_ = false; RequestRepaint(); } }
        void OnPointerCancel() override { dragging_ = false; OnMouseLeave(); }

        void UpdateAnimation(float dt) override {
            float ht = hovering_ ? 1.0f : 0.0f;
            if (fabs(ht - hoverProgress_) > 0.001f) {
                hoverProgress_ += (ht - hoverProgress_) * min(1.0f, animSpeed_ * dt);
                if (fabs(ht - hoverProgress_) < 0.001f) hoverProgress_ = ht;
                RequestRepaint();
            }
            float st = ShrinkTarget();
            if (fabs(st - shrinkProgress_) > 0.001f) {
                shrinkProgress_ += (st - shrinkProgress_) * min(1.0f, animSpeed_ * dt);
                if (fabs(st - shrinkProgress_) < 0.001f) shrinkProgress_ = st;
                RequestRepaint();
            }
        }
        bool HasActiveAnimation() const override {
            if (hovering_ ? hoverProgress_ < 0.999f : hoverProgress_ > 0.001f) return true;
            if (fabs(ShrinkTarget() - shrinkProgress_) > 0.001f) return true;
            // 注意：**不要**把"空闲等待缩小"的倒计时也算作活跃动画。否则整个窗口会被顶进"动画模式"
            // 长达 idleDelay 秒，期间数据重绘不落屏（折线图等会卡住）。空闲缩小改为惰性：到点后由下一帧触发。
            return false;
        }
        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_ || !rt) return;
            Rect r = GetArrangedRect();
            float shrink = 1.0f - shrinkProgress_;
            float trackWidth = barWidth_ * (widthShrinkRatio_ + (1.0f - widthShrinkRatio_) * shrink) * (1.0f + 0.25f * hoverProgress_);

            StyleSnapshot defaults;
            defaults.values[StyleTokens::ScrollTrackFill] =
                StyleFill::Solid(Color::FromD2D(trackColor_));
            defaults.values[StyleTokens::ScrollThumbFill] =
                Color::FromD2D(thumbColor_);
            defaults.values[StyleTokens::ScrollThumbFillHover] =
                Color::FromD2D(hoverThumbColor_);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            StyleFill trackFill = style.GetFill(
                StyleTokens::ScrollTrackFill, StyleFill::Solid(Color::FromD2D(trackColor_)));
            const Color thumbColor = style.GetColor(
                StyleTokens::ScrollThumbFill, Color::FromD2D(thumbColor_));
            const Color hoverThumb = style.GetColor(
                StyleTokens::ScrollThumbFillHover, Color::FromD2D(hoverThumbColor_));
            const Color thumbCol = BlendStyleColor(thumbColor, hoverThumb, hoverProgress_);

            D2D1_ROUNDED_RECT trackRect;
            if (vertical_) {
                float tx = r.x + r.width - trackWidth;
                trackRect = D2D1::RoundedRect(D2D1::RectF(tx, r.y, tx + trackWidth, r.y + r.height), trackWidth * 0.5f, trackWidth * 0.5f);
            }
            else {
                float ty = r.y + r.height - trackWidth;
                trackRect = D2D1::RoundedRect(D2D1::RectF(r.x, ty, r.x + r.width, ty + trackWidth), trackWidth * 0.5f, trackWidth * 0.5f);
            }
            PaintStyleFill(rt,
                Rect(trackRect.rect.left, trackRect.rect.top,
                    trackRect.rect.right - trackRect.rect.left,
                    trackRect.rect.bottom - trackRect.rect.top),
                StyleCorners(trackWidth * 0.5f), trackFill,
                style.GetFloat(StyleTokens::Opacity, 1.0f) *
                    (shrink < 0.999f ? shrink : 1.0f));

            float pos, len; GetThumbInfo(r, pos, len);
            D2D1_ROUNDED_RECT thumbRect;
            if (vertical_) {
                float tw = max(1.5f, trackWidth - 2.0f);
                tw = max(1.0f, tw - thumbInset_ * 2.0f);
                float tx = trackRect.rect.left + (trackWidth - tw) * 0.5f;
                const float radius = cornerRadius_ >= 0.0f ? min(cornerRadius_, tw * 0.5f) : tw * 0.5f;
                thumbRect = D2D1::RoundedRect(D2D1::RectF(tx, r.y + pos, tx + tw, r.y + pos + len), radius, radius);
            }
            else {
                float th = max(1.5f, trackWidth - 2.0f);
                th = max(1.0f, th - thumbInset_ * 2.0f);
                float ty = trackRect.rect.top + (trackWidth - th) * 0.5f;
                const float radius = cornerRadius_ >= 0.0f ? min(cornerRadius_, th * 0.5f) : th * 0.5f;
                thumbRect = D2D1::RoundedRect(D2D1::RectF(r.x + pos, ty, r.x + pos + len, ty + th), radius, radius);
            }
            if (!thumbBrush_) rt->CreateSolidColorBrush(thumbCol.ToD2D(), thumbBrush_.GetAddressOf());
            else thumbBrush_->SetColor(thumbCol.ToD2D());
            if (thumbBrush_) rt->FillRoundedRectangle(thumbRect, thumbBrush_.Get());
        }
        void ReleaseDeviceResources() override { trackBrush_.Reset(); thumbBrush_.Reset(); UIElement::ReleaseDeviceResources(); }

    private:
        void Fire(float v, bool animate) { value_ = v; if (ValueChanged) ValueChanged(v, animate); RequestRepaint(); }
        float ThumbLength(float total) const {
            if (maxValue_ <= 0.0f) return total;
            return max(minLength_, total * (total / (maxValue_ + total)));
        }
        void GetThumbInfo(const Rect& r, float& pos, float& len) const {
            float total = vertical_ ? r.height : r.width;
            len = ThumbLength(total);
            float ratio = (maxValue_ > 0.0f) ? clamp(value_ / maxValue_, 0.0f, 1.0f) : 0.0f;
            pos = (total - len) * ratio;
        }
        float ShrinkTarget() const {
            if (!autoShrink_ || hovering_) return 0.0f;
            double now = (double)GetTickCount64();
            return (now - lastActive_ >= (double)idleDelay_ * 1000.0) ? 1.0f : 0.0f;
        }

        bool vertical_ = true;
        float value_ = 0.0f, maxValue_ = 0.0f, viewportSize_ = 0.0f;
        float barWidth_ = DefaultWidth, minLength_ = DefaultMinLength, hitExtra_ = DefaultHitExtra;
        bool dragging_ = false, hovering_ = false;
        float dragStartMouse_ = 0.0f, dragStartValue_ = 0.0f;
        float hoverProgress_ = 0.0f, shrinkProgress_ = 0.0f;
        float animSpeed_ = DefaultAnimationSpeed, idleDelay_ = DefaultIdleDelay;
        float widthShrinkRatio_ = ShrunkWidthRatio;
        float thumbInset_ = 1.0f;
        float cornerRadius_ = -1.0f;
        bool autoShrink_ = true;
        double lastActive_ = 0.0;
        D2D1_COLOR_F trackColor_, thumbColor_, hoverThumbColor_;
        ComPtr<ID2D1SolidColorBrush> trackBrush_, thumbBrush_;
    };

    // ==================== 滚动容器（ScrollViewer） ====================
    class ScrollViewer : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"ScrollViewer"; }
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Group; }
        bool UseCache() const override { return false; }   // 内容常变/可滚动：不做离屏缓存，避免大位图常驻与失效重画
        // 默认样式（与稳定版一致）
        inline static float DefaultScrollBarWidth = 8.0f;
        inline static float DefaultScrollBarMinLength = 20.0f;
        inline static float DefaultScrollWheelStep = 42.0f;
        inline static float DefaultAnimationSpeed = 14.0f;
        inline static float DefaultHoverAnimationSpeed = 12.0f;  // 滚动条悬停扩张动画速度
        inline static D2D1_COLOR_F DefaultTrackColor = D2D1::ColorF(0.9f, 0.9f, 0.9f, 0.8f);
        inline static D2D1_COLOR_F DefaultThumbColor = D2D1::ColorF(0.5f, 0.5f, 0.5f, 0.9f);
        inline static D2D1_COLOR_F DefaultHoverThumbColor = D2D1::ColorF(0.3f, 0.3f, 0.3f, 1.0f);
        inline static float DefaultScrollBarHitExtra = 6.0f;
        inline static float DefaultScrollBarIdleDelay = 2.0f;   // 鼠标离开后多久开始缩小（秒）

        // 空闲缩小：鼠标离开 idleDelay 秒后滚动条缩成细线；悬停/滚动时恢复正常并播放悬停动画
        void SetScrollBarIdleDelay(float s) {
            scrollBarIdleDelay_ = max(0.0f, s);
            if (vScrollBar_) vScrollBar_->SetIdleDelay(scrollBarIdleDelay_);
            if (hScrollBar_) hScrollBar_->SetIdleDelay(scrollBarIdleDelay_);
            RequestRepaint();
        }
        float GetScrollBarIdleDelay() const { return scrollBarIdleDelay_; }
        void SetScrollBarAutoShrink(bool on) {
            autoShrinkScrollBar_ = on;
            if (vScrollBar_) vScrollBar_->SetAutoShrink(on);
            if (hScrollBar_) hScrollBar_->SetAutoShrink(on);
            RequestRepaint();
        }
        static void SetDefaultScrollBarIdleDelay(float s) { DefaultScrollBarIdleDelay = max(0.0f, s); }
        void MarkScrollBarActive(bool vertical) {
            if (vertical) { if (vScrollBar_) vScrollBar_->MarkActive(); }
            else { if (hScrollBar_) hScrollBar_->MarkActive(); }
        }
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 1.0f;


        // ---------- ScrollViewer 构造函数 ----------
        ScrollViewer()
            : content_(nullptr),
            scrollOffsetX_(0.0f), scrollOffsetY_(0.0f),
            targetScrollOffsetX_(0.0f), targetScrollOffsetY_(0.0f),
            maxScrollX_(0.0f), maxScrollY_(0.0f),
            isDraggingVertical_(false), isDraggingHorizontal_(false),
            isTrackScrolling_(false),
            dragStartMouseX_(0), dragStartMouseY_(0),
            dragStartScrollX_(0), dragStartScrollY_(0),
            showVerticalScrollBar_(false), showHorizontalScrollBar_(false),
            allowVerticalScroll_(true), allowHorizontalScroll_(true),
            scrollBarWidth_(DefaultScrollBarWidth), scrollBarMinLength_(DefaultScrollBarMinLength),
            scrollWheelStep_(DefaultScrollWheelStep), animationSpeed_(DefaultAnimationSpeed),
            hoverAnimationSpeed_(DefaultHoverAnimationSpeed),
            trackColor_(DefaultTrackColor), thumbColor_(DefaultThumbColor), hoverThumbColor_(DefaultHoverThumbColor),
            lastMouseX_(0.0f), lastMouseY_(0.0f),
            isVerticalHovered_(false), isHorizontalHovered_(false),
            verticalHoverProgress_(0.0f), horizontalHoverProgress_(0.0f),
            scrollBarHitExtra_(DefaultScrollBarHitExtra),
            lastArrangeRect_(0, 0, 0, 0) {
            width_ = 0; height_ = 0;

            // 创建垂直滚动条子元素
            vScrollBar_ = std::make_shared<ScrollBar>(true);
            vScrollBar_->SetParent(this);
            vScrollBar_->SetBarWidth(scrollBarWidth_);
            vScrollBar_->SetMinLength(scrollBarMinLength_);
            vScrollBar_->SetHitExtra(scrollBarHitExtra_);
            vScrollBar_->SetColors(thumbColor_, hoverThumbColor_, trackColor_);
            vScrollBar_->SetIdleDelay(scrollBarIdleDelay_);
            vScrollBar_->ValueChanged = [this](float v, bool animate) {
                if (animate) { ScrollTo(scrollOffsetX_, v, true); }
                else {
                    scrollOffsetY_ = v; targetScrollOffsetY_ = v;
                    ArrangeContent(); RequestRepaint();
                }
                if (vScrollBar_) vScrollBar_->RequestRepaint();
            };

            // 创建水平滚动条子元素
            hScrollBar_ = std::make_shared<ScrollBar>(false);
            hScrollBar_->SetParent(this);
            hScrollBar_->SetBarWidth(scrollBarWidth_);
            hScrollBar_->SetMinLength(scrollBarMinLength_);
            hScrollBar_->SetHitExtra(scrollBarHitExtra_);
            hScrollBar_->SetColors(thumbColor_, hoverThumbColor_, trackColor_);
            hScrollBar_->SetIdleDelay(scrollBarIdleDelay_);
            hScrollBar_->ValueChanged = [this](float v, bool animate) {
                if (animate) { ScrollTo(v, scrollOffsetY_, true); }
                else {
                    scrollOffsetX_ = v; targetScrollOffsetX_ = v;
                    ArrangeContent(); RequestRepaint();
                }
                if (hScrollBar_) hScrollBar_->RequestRepaint();
            };
        }
        ~ScrollViewer() override {
            if (content_ && content_->GetParent() == this) content_->SetParent(nullptr);
            if (vScrollBar_ && vScrollBar_->GetParent() == this) vScrollBar_->SetParent(nullptr);
            if (hScrollBar_ && hScrollBar_->GetParent() == this) hScrollBar_->SetParent(nullptr);
        }

        // ---------- 公共接口 ----------
        void SetContent(std::shared_ptr<UIElement> content) {
            if (content == content_) return;
            if (content && !CanAdoptChild(content.get())) return;
            auto previous = std::move(content_);
            content_.reset();
            childrenView_.clear();
            MarkChildrenDirty();
            if (previous && previous->GetParent() == this) previous->SetParent(nullptr);
            content_ = content;
            if (content_) content_->SetParent(this);
            MarkChildrenDirty();
            InvalidateLayout();
            RequestRepaint();
        }
        std::shared_ptr<UIElement> GetContent() const { return content_; }
        void SetVerticalScrollEnabled(bool enabled) { allowVerticalScroll_ = enabled; InvalidateLayout(); RequestRepaint(); }
        void SetHorizontalScrollEnabled(bool enabled) { allowHorizontalScroll_ = enabled; InvalidateLayout(); RequestRepaint(); }
        bool IsVerticalScrollEnabled() const { return allowVerticalScroll_; }
        bool IsHorizontalScrollEnabled() const { return allowHorizontalScroll_; }
        void SetScrollBarWidth(float width) { scrollBarWidth_ = width; InvalidateLayout(); RequestRepaint(); }
        void SetScrollWheelStep(float step) { scrollWheelStep_ = step; }
        void SetAnimationSpeed(float speed) { animationSpeed_ = speed; }
        void SetHoverAnimationSpeed(float speed) { hoverAnimationSpeed_ = max(0.1f, speed); }

        void SetScrollBarStyle(const ScrollBarStyle& style) {
            scrollBarStyle_ = style;
            scrollBarWidth_ = max(1.0f, style.width);
            if (vScrollBar_) vScrollBar_->SetStyle(style);
            if (hScrollBar_) hScrollBar_->SetStyle(style);
            InvalidateLayout();
            RequestRepaint();
        }
        ScrollBarStyle GetScrollBarStyle() const { return scrollBarStyle_; }
        void SetScrollBarHitExtra(float extra) { scrollBarHitExtra_ = extra; }
        float GetScrollBarHitExtra() const { return scrollBarHitExtra_; }

        // ---------- 可见性策略 / 事件 / 偏移 / 实例颜色 / 内边距 ----------
        enum class ScrollBarVisibility { Auto, Always, Hidden };
        void SetVerticalScrollBarVisibility(ScrollBarVisibility v) { vVisibility_ = v; allowVerticalScroll_ = (v != ScrollBarVisibility::Hidden); InvalidateLayout(); RequestRepaint(); }
        void SetHorizontalScrollBarVisibility(ScrollBarVisibility v) { hVisibility_ = v; allowHorizontalScroll_ = (v != ScrollBarVisibility::Hidden); InvalidateLayout(); RequestRepaint(); }
        ScrollBarVisibility GetVerticalScrollBarVisibility() const { return vVisibility_; }
        ScrollBarVisibility GetHorizontalScrollBarVisibility() const { return hVisibility_; }
        bool IsVerticalScrollBarVisible() const { return showVerticalScrollBar_; }
        bool IsHorizontalScrollBarVisible() const { return showHorizontalScrollBar_; }
        float GetScrollOffsetX() const { return scrollOffsetX_; }
        float GetScrollOffsetY() const { return scrollOffsetY_; }
        void SetScrollBarColors(Color track, Color thumb, Color hoverThumb) { MarkUserColor();
            trackColor_ = track.ToD2D(); thumbColor_ = thumb.ToD2D(); hoverThumbColor_ = hoverThumb.ToD2D();
            trackBrush_.Reset(); thumbBrush_.Reset(); RequestRepaint();
            if (vScrollBar_) vScrollBar_->RequestRepaint();
            if (hScrollBar_) hScrollBar_->RequestRepaint();
        }
        void SetContentMargin(const Thickness& m) { contentMargin_ = m; InvalidateLayout(); RequestRepaint(); }
        Thickness GetContentMargin() const { return contentMargin_; }
        void SetBackgroundColor(Color c) {
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetBorderColor(Color c) {
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColor, c);
            RequestRepaint();
        }
        void SetCornerRadius(float radius) {
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::CornerRadius, StyleCorners(max(0.0f, radius)));
            RequestRepaint();
        }
        ZSignal<float, float> ScrollChanged;   // 偏移变化 (x, y)

        static void SetDefaultScrollBarWidth(float width) { DefaultScrollBarWidth = width; }
        static void SetDefaultScrollBarMinLength(float length) { DefaultScrollBarMinLength = length; }
        static void SetDefaultScrollWheelStep(float step) { DefaultScrollWheelStep = step; }
        static void SetDefaultAnimationSpeed(float speed) { DefaultAnimationSpeed = speed; }
        static void SetDefaultHoverAnimationSpeed(float speed) { DefaultHoverAnimationSpeed = speed; }
        static void SetDefaultColors(D2D1_COLOR_F track, D2D1_COLOR_F thumb, D2D1_COLOR_F hoverThumb) {
            DefaultTrackColor = track; DefaultThumbColor = thumb; DefaultHoverThumbColor = hoverThumb;
        }
        static void SetDefaultScrollBarHitExtra(float extra) { DefaultScrollBarHitExtra = extra; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        void ScrollTo(float offsetX, float offsetY, bool animated = true) {
            if (!allowHorizontalScroll_) offsetX = 0;
            if (!allowVerticalScroll_) offsetY = 0;
            targetScrollOffsetX_ = clamp(offsetX, 0.0f, maxScrollX_);
            targetScrollOffsetY_ = clamp(offsetY, 0.0f, maxScrollY_);
            if (!animated) {
                scrollOffsetX_ = targetScrollOffsetX_;
                scrollOffsetY_ = targetScrollOffsetY_;
                ArrangeContent();
                RequestRepaint();
                // 显式请求滚动条重绘，确保滑块立即更新
                if (vScrollBar_) vScrollBar_->RequestRepaint();
                if (hScrollBar_) hScrollBar_->RequestRepaint();
            }
            else {
                // 即使动画，也提前触发重绘，让动画驱动
                RequestRepaint();
                if (vScrollBar_) vScrollBar_->RequestRepaint();
                if (hScrollBar_) hScrollBar_->RequestRepaint();
            }
        }
        void ScrollBy(float deltaX, float deltaY, bool animated = true) {
            ScrollTo(targetScrollOffsetX_ + deltaX, targetScrollOffsetY_ + deltaY, animated);
        }

        // ---------- UIElement 重写 ----------
        Size MeasureOverride(const Size& availableSize) override {
            float hostW = (width_ > 0) ? width_ : ((availableSize.width != FLT_MAX) ? availableSize.width : max(minWidth_, 0.0f));
            float hostH = (height_ > 0) ? height_ : ((availableSize.height != FLT_MAX) ? availableSize.height : max(minHeight_, 0.0f));
            if (!content_) {
                showVerticalScrollBar_ = false;
                showHorizontalScrollBar_ = false;
                return Size(hostW, hostH);
            }
            // 内容按“视口宽度”测量（不是 FLT_MAX）：FillWidth / 自动换行内容才能得到正确宽高。
            // 行内容（RowBox 等）不理会可用宽度 → 仍返回自然宽度 → 横向滚动照常出现。
            Thickness cm = EffectiveContentMargin();
            float availW = max(0.0f, hostW - cm.left - cm.right);
            float availH = max(0.0f, hostH - cm.top - cm.bottom);
            const Thickness contentMargin = content_->GetMargin();
            const float contentMarginW = contentMargin.left + contentMargin.right;
            const float contentMarginH = contentMargin.top + contentMargin.bottom;
            const float ownAvailW = max(0.0f, availW - contentMarginW);
            Size measured = content_->Measure(Size(ownAvailW, FLT_MAX));
            contentDesiredSize_ = Size(measured.width + contentMarginW,
                measured.height + contentMarginH);
            UpdateScrollBarVisibility(availW, availH);
            // 竖直滚动条出现后内容宽度变窄，换行内容必须按新宽度重新测量；
            // 这是 Measure 阶段的工作，Arrange 只使用这里缓存的结果。
            if (showVerticalScrollBar_) {
                float narrowedW = max(0.0f, availW - scrollBarWidth_);
                if (narrowedW != availW) {
                    measured = content_->Measure(Size(
                        max(0.0f, narrowedW - contentMarginW), FLT_MAX));
                    contentDesiredSize_ = Size(measured.width + contentMarginW,
                        measured.height + contentMarginH);
                }
            }
            UpdateScrollBarVisibility(availW, availH);
            return Size(hostW, hostH);
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            lastArrangeRect_ = finalRect;
            if (!content_) return;

            Thickness cm = EffectiveContentMargin();
            const Thickness contentMargin = content_->GetMargin();
            const float contentMarginW = contentMargin.left + contentMargin.right;
            const float contentMarginH = contentMargin.top + contentMargin.bottom;
            float availW = max(0.0f, finalRect.width - cm.left - cm.right);
            float availH = max(0.0f, finalRect.height - cm.top - cm.bottom);
            // 不在 Arrange 里重测子树：滚动条可见性由 Measure 缓存的内容尺寸推导。
            UpdateScrollBarVisibility(availW, availH);

            float viewportWidth = finalRect.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f);
            float viewportHeight = finalRect.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0.0f);
            float layoutW = max(0.0f, viewportWidth - cm.left - cm.right - contentMarginW);
            float layoutH = max(0.0f, viewportHeight - cm.top - cm.bottom - contentMarginH);
            float contentWidth = max(contentDesiredSize_.width, layoutW + contentMarginW);
            float contentHeight = max(contentDesiredSize_.height, layoutH + contentMarginH);

            maxScrollX_ = max(0.0f, contentWidth + cm.left + cm.right - viewportWidth);
            maxScrollY_ = max(0.0f, contentHeight + cm.top + cm.bottom - viewportHeight);

            scrollOffsetX_ = clamp(scrollOffsetX_, 0.0f, maxScrollX_);
            scrollOffsetY_ = clamp(scrollOffsetY_, 0.0f, maxScrollY_);
            targetScrollOffsetX_ = clamp(targetScrollOffsetX_, 0.0f, maxScrollX_);
            targetScrollOffsetY_ = clamp(targetScrollOffsetY_, 0.0f, maxScrollY_);

            ArrangeContent();

            if (vScrollBar_) vScrollBar_->SetRange(scrollOffsetY_, maxScrollY_, viewportHeight);
            if (hScrollBar_) hScrollBar_->SetRange(scrollOffsetX_, maxScrollX_, viewportWidth);
            // 裁到视口；出血量跟随内容自身 bleed（默认 4px），避免卡片边框/阴影被裁掉。
            const float bleed = max(1.0f, content_->GetBleed());
            content_->SetClipRect(Rect(finalRect.x - bleed, finalRect.y - bleed,
                viewportWidth + bleed * 2.0f, viewportHeight + bleed * 2.0f));

            // 更新滚动条子元素布局和可见性
            if (showVerticalScrollBar_) {
                Rect vRect(finalRect.x + finalRect.width - scrollBarWidth_, finalRect.y,
                    scrollBarWidth_, viewportHeight);
                vScrollBar_->Arrange(vRect);
                vScrollBar_->SetVisibleNoInvalidate(true);
            }
            else {
                vScrollBar_->SetVisibleNoInvalidate(false);
                isVerticalHovered_ = false; // 不可见时确保无悬停
            }
            if (showHorizontalScrollBar_) {
                Rect hRect(finalRect.x, finalRect.y + finalRect.height - scrollBarWidth_,
                    viewportWidth, scrollBarWidth_);
                hScrollBar_->Arrange(hRect);
                hScrollBar_->SetVisibleNoInvalidate(true);
            }
            else {
                hScrollBar_->SetVisibleNoInvalidate(false);
                isHorizontalHovered_ = false;
            }

            RequestRepaint();
            // 显式请求滚动条重绘，确保布局改变后滚动条显示正确
            if (vScrollBar_) vScrollBar_->RequestRepaint();
            if (hScrollBar_) hScrollBar_->RequestRepaint();
        }

        // 注意：ScrollViewer 自身不绘制滚动条，滚动条是子元素，会被 Window 自动合成
        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_ || !rt) return;
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::None();
            defaults.values[StyleTokens::BorderColor] = Color(0, 0, 0, 0);
            defaults.values[StyleTokens::BorderWidth] = 0.0f;
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(0.0f);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            const StyleCorners corners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(0.0f));
            const float opacity = style.GetFloat(StyleTokens::Opacity, 1.0f);
            PaintStyleFill(rt, arrangedRect_, corners,
                style.GetFill(StyleTokens::BackgroundFill, StyleFill::None()), opacity);
            StrokeStyleBorder(rt, arrangedRect_, corners,
                style.GetColor(StyleTokens::BorderColor, Color(0, 0, 0, 0)),
                style.GetFloat(StyleTokens::BorderWidth, 0.0f), opacity);
            // 子元素（内容、滚动条）由 Window 自动合成
        }

        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            if (content_)
                childrenView_.push_back(content_.get());
            if (vScrollBar_)
                childrenView_.push_back(vScrollBar_.get());
            if (hScrollBar_)
                childrenView_.push_back(hScrollBar_.get());
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }

        void AttachWindowRecursive(Window* w) override {
            windowId_ = WindowIdOf(w);
            if (content_) content_->AttachWindowRecursive(w);
            if (vScrollBar_) vScrollBar_->AttachWindowRecursive(w);
            if (hScrollBar_) hScrollBar_->AttachWindowRecursive(w);
        }

        // 修改：裁剪区域返回整个控件区域，避免滚动条被裁剪
        std::optional<D2D1_RECT_F> GetClipRect() const override {
            return arrangedRect_.ToD2D();
        }

        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            lastMouseX_ = x; lastMouseY_ = y;

            // 先检测滚动条
            if (vScrollBar_ && vScrollBar_->IsVisible() && vScrollBar_->HitTest(x, y))
                return vScrollBar_.get();
            if (hScrollBar_ && hScrollBar_->IsVisible() && hScrollBar_->HitTest(x, y))
                return hScrollBar_.get();

            // 再检测内容
            if (content_) {
                UIElement* hit = content_->HitTest(x, y);
                if (hit) return hit;
            }
            return this;
        }

        // ScrollViewer 本身是透明滚动视口。默认 Fluent 下根元素的 hover 视觉
        // 不变化；若仍沿袭 UIElement::OnMouseEnter 的无条件 RequestRepaint，
        // 指针进入内容左侧的空白边距就会把整个大视口标脏，并在约 60% 面积
        // 阈值处升级为整窗。只有显式安装 StyleProvider 时才保守保留
        // Provider 可能自定义的根 hover 绘制；滚动条和内容仍由各自元素负责。
        bool HoverPaintRequiresProvider() const override { return true; }
        void OnMouseEnter() override {
            if (ProviderStyleMayAffectHover()) RequestRepaint();
        }
        void OnMouseMove(float x, float y) override {
            lastMouseX_ = x; lastMouseY_ = y;
            // Window already dispatches Move to the deepest hit element. Only
            // when the ScrollViewer itself is hovered do we get here; forwarding
            // again could send Move without a matching Enter/Leave (for example
            // while a drag started in the blank viewport crosses the content).
            MouseMove.Fire(x, y);
        }

        void OnMouseDown(float x, float y) override {
            lastMouseX_ = x; lastMouseY_ = y;
            MouseDown.Fire(x, y);
            if (vScrollBar_ && vScrollBar_->IsVisible() && vScrollBar_->HitTest(x, y)) {
                vScrollBar_->OnMouseDown(x, y);
                return;
            }
            if (hScrollBar_ && hScrollBar_->IsVisible() && hScrollBar_->HitTest(x, y)) {
                hScrollBar_->OnMouseDown(x, y);
                return;
            }
            if (content_) {
                UIElement* hit = content_->HitTest(x, y);
                if (hit) hit->OnMouseDown(x, y);
            }
        }

        void OnMouseUp(float x, float y) override {
            MouseUp.Fire(x, y);
            if (isDraggingVertical_ || isDraggingHorizontal_ || isTrackScrolling_) {
                isDraggingVertical_ = false;
                isDraggingHorizontal_ = false;
                isTrackScrolling_ = false;
                RequestRepaint();
                return;
            }
            if (content_) {
                UIElement* hit = content_->HitTest(x, y);
                if (hit) hit->OnMouseUp(x, y);
            }
        }

        void OnMouseLeave() override {
            isVerticalHovered_ = false;
            isHorizontalHovered_ = false;
            MouseLeave.Fire();
            // Window 只会在 currentHovered_ == this 时调用这里；此时没有任何
            // 内容子元素处于 hover。禁止向 content_ 伪造 OnMouseLeave，也禁止
            // 默认样式下把整个视口重新标脏。
            if (ProviderStyleMayAffectHover()) RequestRepaint();
        }

        bool OnMouseWheelAt(float x, float y, float deltaX, float deltaY) override {
            lastMouseX_ = x; lastMouseY_ = y;
            const bool overVertical =
                vScrollBar_ && vScrollBar_->IsVisible() && vScrollBar_->HitTest(x, y);
            const bool overHorizontal =
                hScrollBar_ && hScrollBar_->IsVisible() && hScrollBar_->HitTest(x, y);
            bool handled = false;
            float nextX = targetScrollOffsetX_;
            float nextY = targetScrollOffsetY_;

            // 指针在某个滚动条上时，强制作用于该滚动条对应的轴。
            // 到达极限仍返回 false，让窗口沿 parent 链继续向外层 ScrollViewer 冒泡。
            if (overVertical) {
                if (deltaY != 0.0f && allowVerticalScroll_ && maxScrollY_ > 0.0f) {
                    const float before = targetScrollOffsetY_;
                    nextY = clamp(before - deltaY * scrollWheelStep_, 0.0f, maxScrollY_);
                    handled = nextY != before;
                }
            }
            else if (overHorizontal) {
                const float movement = deltaX != 0.0f ? deltaX : deltaY;
                if (movement != 0.0f && allowHorizontalScroll_ && maxScrollX_ > 0.0f) {
                    const float before = targetScrollOffsetX_;
                    nextX = clamp(before - movement * scrollWheelStep_, 0.0f, maxScrollX_);
                    handled = nextX != before;
                }
            }
            // 滚轮归属：内容还能滚就自己消费；**已经到该方向的边界**时返回 false，
            //   让消息沿父链冒泡给外层滚动容器（标准“滚动链”行为）。
            //   否则内层一滚到顶/底仍吞掉滚轮 → 外层页面永远滚不动。
            else if (deltaY != 0 && allowVerticalScroll_ && maxScrollY_ > 0) {
                float before = targetScrollOffsetY_;
                nextY = clamp(before - deltaY * scrollWheelStep_, 0.0f, maxScrollY_);
                if (nextY != before) handled = true;
            }
            if (!overVertical && !overHorizontal &&
                deltaX != 0 && allowHorizontalScroll_ && maxScrollX_ > 0) {
                float before = targetScrollOffsetX_;
                nextX = clamp(before - deltaX * scrollWheelStep_, 0.0f, maxScrollX_);
                if (nextX != before) handled = true;
            }
            if (handled) {
                ScrollTo(nextX, nextY, true);
                RequestRepaint();
                if (vScrollBar_) vScrollBar_->RequestRepaint();
                if (hScrollBar_) hScrollBar_->RequestRepaint();
            }
            return handled;
        }

        bool OnMouseWheel(float deltaX, float deltaY) override {
            return OnMouseWheelAt(lastMouseX_, lastMouseY_, deltaX, deltaY);
        }

        void UpdateAnimation(float deltaTime) override {
            if (vScrollBar_) vScrollBar_->TickAnimation(deltaTime);   // 滚动条自身动画（悬停/缩小）由父级转发
            if (hScrollBar_) hScrollBar_->TickAnimation(deltaTime);
            if (!content_) return;
            bool moved = false;
            const float factor = min(1.0f, animationSpeed_ * max(0.0f, deltaTime));
            if (fabs(targetScrollOffsetX_ - scrollOffsetX_) > 0.1f) {
                scrollOffsetX_ += (targetScrollOffsetX_ - scrollOffsetX_) * factor;
                if (fabs(targetScrollOffsetX_ - scrollOffsetX_) <= 0.1f)
                    scrollOffsetX_ = targetScrollOffsetX_;
                moved = true;
            }
            else {
                scrollOffsetX_ = targetScrollOffsetX_;
            }
            if (fabs(targetScrollOffsetY_ - scrollOffsetY_) > 0.1f) {
                scrollOffsetY_ += (targetScrollOffsetY_ - scrollOffsetY_) * factor;
                if (fabs(targetScrollOffsetY_ - scrollOffsetY_) <= 0.1f)
                    scrollOffsetY_ = targetScrollOffsetY_;
                moved = true;
            }
            else {
                scrollOffsetY_ = targetScrollOffsetY_;
            }

            if (moved) {
                ArrangeContent();
                RequestRepaint(); // 关键：让滚动条子元素也重绘
                // 显式请求滚动条重绘，确保滑块同步
                if (vScrollBar_) vScrollBar_->RequestRepaint();
                if (hScrollBar_) hScrollBar_->RequestRepaint();
                lastScrollX_ = scrollOffsetX_; lastScrollY_ = scrollOffsetY_;
                ScrollChanged(scrollOffsetX_, scrollOffsetY_);
            }

            // 把最新范围推给滚动条（滚动条自身负责 hover / 空闲缩小的动画）
            if (vScrollBar_) vScrollBar_->SetRange(scrollOffsetY_, maxScrollY_,
                arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0.0f));
            if (hScrollBar_) hScrollBar_->SetRange(scrollOffsetX_, maxScrollX_,
                arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f));

            // 更新子元素动画
            content_->TickAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            const float epsilon = 0.1f;
            bool scrollAnim = (fabs(targetScrollOffsetX_ - scrollOffsetX_) > epsilon) ||
                (fabs(targetScrollOffsetY_ - scrollOffsetY_) > epsilon);
            bool contentAnim = content_ && content_->IsAnimationTickEligible() && content_->HasActiveAnimation();
            bool barAnim = (vScrollBar_ && vScrollBar_->IsAnimationTickEligible() && vScrollBar_->HasActiveAnimation()) ||
                           (hScrollBar_ && hScrollBar_->IsAnimationTickEligible() && hScrollBar_->HasActiveAnimation());
            return scrollAnim || contentAnim || barAnim;
        }

        void ReleaseDeviceResources() override {
            trackBrush_.Reset(); thumbBrush_.Reset();
            if (vScrollBar_) vScrollBar_->ReleaseDeviceResources();
            if (hScrollBar_) hScrollBar_->ReleaseDeviceResources();
            if (content_) content_->ReleaseDeviceResources();
            UIElement::ReleaseDeviceResources();
        }

    private:
        // 内容边距 = ScrollViewer 的 contentMargin_ + 内容元素自身的 margin（这样 content->SetMargin 也生效）
        Thickness EffectiveContentMargin() const {
            Thickness m = contentMargin_;
            if (content_) {
                Thickness c = content_->GetMargin();
                m.left += c.left; m.top += c.top; m.right += c.right; m.bottom += c.bottom;
            }
            return m;
        }
        // 内部辅助函数
        void ArrangeContent() {
            if (!content_ || lastArrangeRect_.width <= 0 || lastArrangeRect_.height <= 0) return;
            Thickness cm = EffectiveContentMargin();
            const Thickness contentMargin = content_->GetMargin();
            const float contentMarginW = contentMargin.left + contentMargin.right;
            const float contentMarginH = contentMargin.top + contentMargin.bottom;
            float viewportWidth = lastArrangeRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0);
            float viewportHeight = lastArrangeRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);
            float availW = max(0.0f, viewportWidth - cm.left - cm.right);
            float availH = max(0.0f, viewportHeight - cm.top - cm.bottom);
            float contentWidth = max(contentDesiredSize_.width, availW);
            float contentHeight = max(contentDesiredSize_.height, availH);
            Rect contentRect(
                lastArrangeRect_.x - Snap(scrollOffsetX_) + cm.left + contentMargin.left,
                lastArrangeRect_.y - Snap(scrollOffsetY_) + cm.top + contentMargin.top,
                max(0.0f, contentWidth - contentMarginW),
                max(0.0f, contentHeight - contentMarginH));
            content_->Arrange(contentRect);
        }

        void UpdateScrollBarVisibility(float availWidth, float availHeight) {
            constexpr float kOverflowEpsilon = 0.5f;
            showVerticalScrollBar_ = (vVisibility_ == ScrollBarVisibility::Always) ||
                (allowVerticalScroll_ && contentDesiredSize_.height > availHeight + kOverflowEpsilon);
            const float widthAfterV = max(0.0f, availWidth - (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f));
            showHorizontalScrollBar_ = (hVisibility_ == ScrollBarVisibility::Always) ||
                (allowHorizontalScroll_ && contentDesiredSize_.width > widthAfterV + kOverflowEpsilon);
            // 横向滚动条也会吃掉高度；两者同时出现时要再确认竖直条仍需要。
            if (showHorizontalScrollBar_ && !showVerticalScrollBar_) {
                const float heightAfterH = max(0.0f, availHeight - scrollBarWidth_);
                showVerticalScrollBar_ = (vVisibility_ == ScrollBarVisibility::Always) ||
                    (allowVerticalScroll_ && contentDesiredSize_.height > heightAfterH + kOverflowEpsilon);
            }
        }

        // 成员变量
        std::shared_ptr<UIElement> content_;
        std::shared_ptr<ScrollBar> vScrollBar_;
        std::shared_ptr<ScrollBar> hScrollBar_;
        Size contentDesiredSize_;
        float scrollOffsetX_, scrollOffsetY_;
        float targetScrollOffsetX_, targetScrollOffsetY_;
        float maxScrollX_, maxScrollY_;
        bool isDraggingVertical_, isDraggingHorizontal_;
        bool isTrackScrolling_;
        float dragStartMouseX_, dragStartMouseY_;
        float dragStartScrollX_, dragStartScrollY_;
        bool showVerticalScrollBar_, showHorizontalScrollBar_;
        bool allowVerticalScroll_, allowHorizontalScroll_;
        float scrollBarWidth_;
        ScrollBarStyle scrollBarStyle_;
        float scrollBarMinLength_;
        float scrollWheelStep_;
        float animationSpeed_;
        float hoverAnimationSpeed_;
        D2D1_COLOR_F trackColor_, thumbColor_, hoverThumbColor_;
        float lastMouseX_, lastMouseY_;
        bool isVerticalHovered_, isHorizontalHovered_;
        float verticalHoverProgress_, horizontalHoverProgress_;
        // 空闲缩小
        float scrollBarIdleDelay_ = DefaultScrollBarIdleDelay;
        bool  autoShrinkScrollBar_ = true;
        float verticalShrinkProgress_ = 0.0f, horizontalShrinkProgress_ = 0.0f;   // 0=正常, 1=缩成细线
        double verticalLastActive_ = 0.0, horizontalLastActive_ = 0.0;
        float scrollBarHitExtra_;
        ScrollBarVisibility vVisibility_ = ScrollBarVisibility::Auto;
        ScrollBarVisibility hVisibility_ = ScrollBarVisibility::Auto;
        Thickness contentMargin_;
        float lastScrollX_ = -1.0f, lastScrollY_ = -1.0f;
        Rect lastArrangeRect_;
        ComPtr<ID2D1SolidColorBrush> trackBrush_;
        ComPtr<ID2D1SolidColorBrush> thumbBrush_;

        // 友元声明，允许 ScrollBar 访问私有成员
        friend class ScrollBar;
    };

    // ---------- 进度条 ----------
    class ProgressBar : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::ProgressBar; }
        std::wstring_view GetStyleControlType() const override { return L"ProgressBar"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (indeterminate_) state |= StyleState::Indeterminate;
            return state;
        }
        double GetAccessibleRangeValue() const override { return GetRangeValue(); }     // UIA RangeValue
        void   SetAccessibleRangeValue(double v) override { SetRangeValue((float)v); }
        double GetAccessibleRangeMin() const override { return min_; }
        double GetAccessibleRangeMax() const override { return max_; }
        inline static float DefaultWidth = 200.0f;
        inline static float DefaultHeight = 20.0f;
        inline static D2D1_COLOR_F DefaultTrackColor = D2D1::ColorF(0.85f, 0.85f, 0.85f, 1.0f);
        inline static D2D1_COLOR_F DefaultFillColor = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
        inline static D2D1_COLOR_F DefaultBorderColor = D2D1::ColorF(0.6f, 0.6f, 0.6f, 1.0f);
        inline static float DefaultIndeterminateSpeed = 100.0f;
        inline static float DefaultValueAnimDuration = 0.22f;   // 数值缓动时长（秒）；到点即停，不持续重绘
        inline static float DefaultIndeterminateBlockWidth = 40.0f;
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 0.0f;

        ZSignal<float> ValueChanged;

        ProgressBar() : value_(0.0f), displayValue_(0.0f), indeterminate_(false),
            indeterminatePos_(-40.0f),
            indeterminateSpeed_(DefaultIndeterminateSpeed),
            trackColor_(DefaultTrackColor), fillColor_(DefaultFillColor), borderColor_(DefaultBorderColor),
            indeterminateBlockWidth_(DefaultIndeterminateBlockWidth) {
            width_ = DefaultWidth; height_ = DefaultHeight;
        }

        void SetValue(float value) {
            float v = clamp(value, 0.0f, 1.0f);
            if (v == value_ && !indeterminate_) return;   // 值未变且非 indeterminate，不重复触发（也就不会重启动画）
            auto life = lifetime_;
            value_ = v; indeterminate_ = false;
            valueAnimFrom_ = displayValue_; valueAnimT_ = 0.0f;   // 时长驱动缓动：从当前显示值出发
            ValueChanged(GetRangeValue());
            if (life->alive.load(std::memory_order_acquire)) RequestRepaint();
        }
        float GetValue() const { return value_; }
        void SetRange(float min, float max) { if (max > min) { min_ = min; max_ = max; } else { min_ = min; max_ = min + 1.0f; } RequestRepaint(); }
        float GetMin() const { return min_; }
        float GetMax() const { return max_; }
        void SetRangeValue(float v) {
            auto life = lifetime_;
            value_ = clamp((v - min_) / (max_ - min_), 0.0f, 1.0f);
            indeterminate_ = false;
            valueAnimFrom_ = displayValue_;
            valueAnimT_ = 0.0f;
            ValueChanged(GetRangeValue());
            if (life->alive.load(std::memory_order_acquire)) RequestRepaint();
        }
        float GetRangeValue() const { return min_ + value_ * (max_ - min_); }
        void SetShowText(bool show) { showText_ = show; RequestRepaint(); }
        bool IsShowText() const { return showText_; }
        void SetTextColor(Color c) {
            MarkUserColor(); textColor_ = c.ToD2D(); textBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, c);
            RequestRepaint();
        }
        void SetIndeterminate(bool indeterminate) {
            indeterminate_ = indeterminate;
            valueAnimFrom_ = displayValue_; valueAnimT_ = 0.0f;
            if (indeterminate_) { value_ = 0.0f; indeterminatePos_ = -indeterminateBlockWidth_; }
            RequestRepaint();
        }
        bool IsIndeterminate() const { return indeterminate_; }
        void SetTrackColor(Color color) {
            MarkUserColor(); trackColor_ = color.ToD2D(); trackBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TrackFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetFillColor(Color color) {
            MarkUserColor(); fillColor_ = color.ToD2D(); fillBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::FillFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetBorderColor(Color color) {
            MarkUserColor(); borderColor_ = color.ToD2D(); borderBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColor, color);
            RequestRepaint();
        }
        void SetIndeterminateBlockWidth(float width) { indeterminateBlockWidth_ = width; RequestRepaint(); }
        void SetIndeterminateSpeed(float speed) { indeterminateSpeed_ = speed; }

        static void SetDefaultSize(float width, float height) { DefaultWidth = width; DefaultHeight = height; }
        static void SetDefaultColors(D2D1_COLOR_F track, D2D1_COLOR_F fill, D2D1_COLOR_F border) { DefaultTrackColor = track; DefaultFillColor = fill; DefaultBorderColor = border; }
        static void SetDefaultIndeterminate(float speed, float blockWidth) { DefaultIndeterminateSpeed = speed; DefaultIndeterminateBlockWidth = blockWidth; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        Size MeasureOverride(const Size& availableSize) override { return Size(width_, height_); }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            if (indeterminate_ && arrangedRect_.width > 0) {
                if (indeterminatePos_ > arrangedRect_.width) {
                    indeterminatePos_ = -indeterminateBlockWidth_;
                }
            }
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;
            if (!valueInit_) { displayValue_ = value_; valueInit_ = true; }   // 首帧直接就位：避免启动时从 0 涨上来

            StyleSnapshot defaults;
            defaults.values[StyleTokens::TrackFill] =
                StyleFill::Solid(Color::FromD2D(trackColor_));
            defaults.values[StyleTokens::FillFill] =
                StyleFill::Solid(Color::FromD2D(fillColor_));
            defaults.values[StyleTokens::BackgroundFillDisabled] =
                StyleFill::Solid(Color(0.90f, 0.90f, 0.90f, 1.0f));
            defaults.values[StyleTokens::BorderColor] =
                Color::FromD2D(borderColor_);
            defaults.values[StyleTokens::BorderWidth] = 1.0f;
            defaults.values[StyleTokens::CornerRadius] =
                StyleCorners(arrangedRect_.height / 2.0f);
            defaults.values[StyleTokens::TextColor] =
                Color::FromD2D(textColor_);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"track", GetStyleState(), defaults);
            const StyleCorners corners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(arrangedRect_.height / 2.0f));
            PaintStyleFill(rt, arrangedRect_, corners,
                style.GetFill(StyleTokens::TrackFill,
                    StyleFill::Solid(Color::FromD2D(trackColor_))),
                style.GetFloat(StyleTokens::Opacity, 1.0f));

            StyleFill fill = GetStyleFillOrSolid(
                style, StyleTokens::FillFill, Color::FromD2D(fillColor_));
            if (!IsEffectivelyEnabled()) {
                fill = style.GetFill(StyleTokens::BackgroundFillDisabled, fill);
            }
            const Color borderColor = style.GetColor(
                StyleTokens::BorderColor,
                Color::FromD2D(borderColor_));
            const float borderWidth = style.GetFloat(StyleTokens::BorderWidth, 1.0f);
            const Color textColor = style.GetColor(
                StyleTokens::TextColor,
                Color::FromD2D(textColor_));

            ID2D1Factory* factory = nullptr;
            rt->GetFactory(&factory);
            if (!factory) {
                DrawFillContent(rt, fill, corners);
                DrawBorder(rt, borderColor, corners, borderWidth);
                return;
            }

            factory->Release();
            ComPtr<ID2D1PathGeometry> clipGeometry =
                CreateStyleRoundedGeometry(rt, arrangedRect_, corners);

            if (!clipGeometry) {
                DrawFillContent(rt, fill, corners);
                DrawBorder(rt, borderColor, corners, borderWidth);
                return;
            }

            D2D1_LAYER_PARAMETERS layerParams = D2D1::LayerParameters(D2D1::InfiniteRect(), clipGeometry.Get(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::IdentityMatrix(), 1.0f, nullptr, D2D1_LAYER_OPTIONS_NONE);
            rt->PushLayer(&layerParams, nullptr);
            DrawFillContent(rt, fill, corners);
            rt->PopLayer();
            DrawBorder(rt, borderColor, corners, borderWidth);

            if (showText_ && !indeterminate_) {
                auto fmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
                if (fmt) {
                    wchar_t buf[32];
                    int pct = (int)std::round(displayValue_ * 100.0f);
                    swprintf(buf, 32, L"%d%%", pct);
                    if (!textBrush_) rt->CreateSolidColorBrush(textColor.ToD2D(), textBrush_.GetAddressOf());
                    else textBrush_->SetColor(textColor.ToD2D());
                    float tw = 40.0f;
                    D2D1_RECT_F tr = D2D1::RectF(arrangedRect_.x + arrangedRect_.width / 2 - tw, arrangedRect_.y,
                        arrangedRect_.x + arrangedRect_.width / 2 + tw, arrangedRect_.y + arrangedRect_.height);
                    if (textBrush_) rt->DrawText(buf, (UINT32)wcslen(buf), fmt, tr, textBrush_.Get());
                }
            }
        }

        void UpdateAnimation(float deltaTime) override {
            if (indeterminate_) {
                float trackWidth = arrangedRect_.width;
                if (trackWidth <= 0) return;
                indeterminatePos_ += indeterminateSpeed_ * deltaTime;
                if (indeterminatePos_ > trackWidth) {
                    indeterminatePos_ = -indeterminateBlockWidth_;
                }
                RequestRepaint();
            }
            // 数值缓动：填充条与百分比文字一起平滑过渡（时长驱动，到点即停）
            const float dur = DefaultValueAnimDuration;
            if (valueAnimT_ < dur) {
                valueAnimT_ = min(dur, valueAnimT_ + deltaTime);
                displayValue_ = valueAnimFrom_ + (value_ - valueAnimFrom_) * detail::EaseOutCubic(valueAnimT_ / dur);
            }
            else displayValue_ = value_;
            if (HasActiveAnimation()) RequestRepaint();
        }

        bool HasActiveAnimation() const override {
            return indeterminate_ || valueAnimT_ < DefaultValueAnimDuration;
        }

        void ReleaseDeviceResources() override {
            trackBrush_.Reset(); fillBrush_.Reset(); borderBrush_.Reset(); textBrush_.Reset();
            UIElement::ReleaseDeviceResources();
        }

    private:
        void DrawFillContent(ID2D1RenderTarget* rt, const StyleFill& fill,
                             const StyleCorners& trackCorners) {
            if (indeterminate_) {
                float blockX = arrangedRect_.x + indeterminatePos_;
                float blockWidth = indeterminateBlockWidth_;
                float blockY = arrangedRect_.y + 1.0f;
                float blockHeight = arrangedRect_.height - 2.0f;
                float radius = blockHeight / 2.0f;
                Rect blockRect(blockX, blockY, blockWidth, blockHeight);
                PaintStyleFill(rt, blockRect, StyleCorners(radius), fill);
            }
            else {
                float fillWidth = arrangedRect_.width * displayValue_;
                if (fillWidth > 0.0f) {
                    const float maxRadius = fillWidth * 0.5f;
                    StyleCorners fillCorners = trackCorners;
                    fillCorners.topLeft = min(fillCorners.topLeft, maxRadius);
                    fillCorners.topRight = min(fillCorners.topRight, maxRadius);
                    fillCorners.bottomRight = min(fillCorners.bottomRight, maxRadius);
                    fillCorners.bottomLeft = min(fillCorners.bottomLeft, maxRadius);
                    PaintStyleFill(rt,
                        Rect(arrangedRect_.x, arrangedRect_.y,
                            fillWidth, arrangedRect_.height),
                        fillCorners, fill);
                }
            }
        }
        void DrawBorder(ID2D1RenderTarget* rt, Color borderColor,
                        const StyleCorners& corners, float borderWidth) {
            StrokeStyleBorder(rt, arrangedRect_, corners, borderColor, borderWidth);
        }

        float value_;                       // 逻辑值（0..1）
        float displayValue_ = 0.0f;         // 缓动后的显示值
        bool  valueInit_ = false;           // 首帧直接就位（不缓动）
        float valueAnimFrom_ = 0.0f, valueAnimT_ = 1e9f;   // 时长驱动动画（起值 / 已用时长）
        bool indeterminate_;
        float min_ = 0.0f, max_ = 1.0f;
        bool showText_ = false;
        D2D1_COLOR_F textColor_ = D2D1::ColorF(0.15f, 0.15f, 0.15f, 1.0f);
        float indeterminatePos_;
        float indeterminateSpeed_;
        D2D1_COLOR_F trackColor_, fillColor_, borderColor_;
        float indeterminateBlockWidth_;
        ComPtr<ID2D1SolidColorBrush> trackBrush_;
        ComPtr<ID2D1SolidColorBrush> fillBrush_;
        ComPtr<ID2D1SolidColorBrush> borderBrush_;
        ComPtr<ID2D1SolidColorBrush> textBrush_;
    };

    // ---------- 滑块 ----------
    class Slider : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Slider; }
        std::wstring_view GetStyleControlType() const override { return L"Slider"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (hoverProgress_ > 0.001f) state |= StyleState::Hover;
            if (isDragging_) state |= StyleState::Pressed | StyleState::Dragging;
            return state;
        }
        float DebugAnimationProgress() const override { return hoverProgress_; }
        double GetAccessibleRangeValue() const override { return value_; }              // UIA RangeValue
        void   SetAccessibleRangeValue(double v) override { SetValue((float)v); }
        bool   IsAccessibleReadOnly() const override { return false; }
        double GetAccessibleRangeMin() const override { return min_; }
        double GetAccessibleRangeMax() const override { return max_; }
        double GetAccessibleRangeStep() const override { return step_; }
        inline static float DefaultWidth = 160.0f;
        inline static float DefaultHeight = 24.0f;
        inline static float DefaultTrackHeight = 4.0f;
        inline static float DefaultThumbSize = 14.0f;
        inline static D2D1_COLOR_F DefaultTrackColor = D2D1::ColorF(0.85f, 0.85f, 0.85f, 1.0f);
        inline static D2D1_COLOR_F DefaultFillColor = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
        inline static D2D1_COLOR_F DefaultThumbColor = D2D1::ColorF(0.95f, 0.95f, 0.95f, 1.0f);
        inline static D2D1_COLOR_F DefaultHoverThumbColor = D2D1::ColorF(0.5f, 0.5f, 0.5f, 1.0f);
        inline static D2D1_COLOR_F DefaultThumbBorderColor = D2D1::ColorF(0.3f, 0.3f, 0.3f, 1.0f);
        inline static D2D1_COLOR_F DefaultHoverThumbBorderColor = D2D1::ColorF(0.1f, 0.1f, 0.1f, 1.0f);
        inline static float DefaultAnimationSpeed = 10.0f;
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 0.0f;

        ZSignal<float> ValueChanged;
        ZSignal<float> SliderReleased;   // 拖动结束

        Slider() : min_(0.0f), max_(100.0f), value_(0.0f), displayValue_(0.0f),
            isDragging_(false), hovered_(false), hoverProgress_(0.0f),
            trackHeight_(DefaultTrackHeight), thumbSize_(DefaultThumbSize),
            trackColor_(DefaultTrackColor), fillColor_(DefaultFillColor),
            thumbColor_(DefaultThumbColor), hoverThumbColor_(DefaultHoverThumbColor),
            thumbBorderColor_(DefaultThumbBorderColor), hoverThumbBorderColor_(DefaultHoverThumbBorderColor),
            animSpeed_(DefaultAnimationSpeed) {
            width_ = DefaultWidth; height_ = DefaultHeight;
            bleed_ = 15.0f;
            SetPointerCursors(LoadCursor(nullptr, IDC_HAND), LoadCursor(nullptr, IDC_SIZEWE), nullptr);
        }

        void SetRange(float min, float max) { if (max > min) { min_ = min; max_ = max; } value_ = clamp(value_, min_, max_); displayValue_ = clamp(displayValue_, min_, max_); RequestRepaint(); }
        void SetValue(float value) {
            float snapped = SnapValue(clamp(value, min_, max_));
            if (snapped == value_) return;   // 值未变不触发 ValueChanged
            auto life = lifetime_;
            value_ = snapped;
            ValueChanged(value_);
            if (!life->alive.load(std::memory_order_acquire)) return;
            RequestRepaint();
        }
        void SetStep(float step) { step_ = max(0.0f, step); }
        float GetStep() const { return step_; }
        void SetSnapToStep(bool snap) { snapToStep_ = snap; }
        bool IsSnapToStep() const { return snapToStep_; }
        float GetValue() const { return value_; }
        float GetDisplayValue() const { return displayValue_; }
        void SetTrackColor(Color color) {
            MarkUserColor(); trackColor_ = color.ToD2D(); trackBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TrackFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetFillColor(Color color) {
            MarkUserColor(); fillColor_ = color.ToD2D(); fillBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::FillFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetThumbColor(Color color) {
            thumbColor_ = color.ToD2D(); thumbBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"thumb", StyleTokens::ThumbFill, color);
            RequestRepaint();
        }
        void SetHoverThumbColor(Color color) { hoverThumbColor_ = color.ToD2D(); RequestRepaint(); }
        void SetThumbBorderColor(Color color) {
            thumbBorderColor_ = color.ToD2D(); thumbBorderBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"thumb", StyleTokens::BorderColor, color);
            RequestRepaint();
        }
        void SetHoverThumbBorderColor(Color color) { hoverThumbBorderColor_ = color.ToD2D(); RequestRepaint(); }
        void SetThumbSize(float size) { thumbSize_ = size; RequestRepaint(); }
        void SetTrackHeight(float height) { trackHeight_ = height; RequestRepaint(); }
        void SetAnimationSpeed(float speed) { animSpeed_ = speed; }

        static void SetDefaultSize(float width, float height) { DefaultWidth = width; DefaultHeight = height; }
        static void SetDefaultColors(D2D1_COLOR_F track, D2D1_COLOR_F fill) { DefaultTrackColor = track; DefaultFillColor = fill; }
        static void SetDefaultThumbColors(D2D1_COLOR_F normal, D2D1_COLOR_F hover) { DefaultThumbColor = normal; DefaultHoverThumbColor = hover; }
        static void SetDefaultThumbBorderColors(D2D1_COLOR_F normal, D2D1_COLOR_F hover) { DefaultThumbBorderColor = normal; DefaultHoverThumbBorderColor = hover; }
        static void SetDefaultAnimationSpeed(float speed) { DefaultAnimationSpeed = speed; }
        static void SetDefaultTrackHeight(float height) { DefaultTrackHeight = height; }
        static void SetDefaultThumbSize(float size) { DefaultThumbSize = size; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        Size MeasureOverride(const Size& availableSize) override { return Size(width_, height_); }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;

            float trackY = arrangedRect_.y + (arrangedRect_.height - trackHeight_) / 2;
            float trackWidth = arrangedRect_.width;
            bool en = IsEffectivelyEnabled();

            StyleSnapshot defaults;
            defaults.values[StyleTokens::TrackFill] =
                StyleFill::Solid(Color::FromD2D(trackColor_));
            defaults.values[StyleTokens::FillFill] =
                StyleFill::Solid(Color::FromD2D(fillColor_));
            defaults.values[StyleTokens::CornerRadius] =
                StyleCorners(trackHeight_ / 2.0f);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"track", GetStyleState(), defaults);
            StyleFill trackFill = style.GetFill(
                StyleTokens::TrackFill,
                StyleFill::Solid(Color::FromD2D(trackColor_)));
            const StyleCorners trackCorners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(trackHeight_ / 2.0f));
            if (!en)
                trackFill = style.GetFill(StyleTokens::BackgroundFillDisabled, trackFill);
            PaintStyleFill(rt,
                Rect(arrangedRect_.x, trackY, trackWidth, trackHeight_),
                trackCorners, trackFill,
                style.GetFloat(StyleTokens::Opacity, 1.0f));

            if (!valueInit_) { displayValue_ = value_; valueInit_ = true; }   // 首帧直接就位：避免启动时从 0 滑过去
            float fillRatio = (displayValue_ - min_) / (max_ - min_);
            float fillWidth = trackWidth * fillRatio;
            if (fillWidth > 0) {
                StyleFill fill = style.GetFill(StyleTokens::FillFill,
                    StyleFill::Solid(Color::FromD2D(fillColor_)));
                if (!en)
                    fill = style.GetFill(StyleTokens::BackgroundFillDisabled,
                        StyleFill::Solid(Color(0.74f, 0.74f, 0.74f, 1.0f)));
                StyleCorners fillCorners = trackCorners;
                const float maxRadius = fillWidth * 0.5f;
                fillCorners.topLeft = min(fillCorners.topLeft, maxRadius);
                fillCorners.topRight = min(fillCorners.topRight, maxRadius);
                fillCorners.bottomRight = min(fillCorners.bottomRight, maxRadius);
                fillCorners.bottomLeft = min(fillCorners.bottomLeft, maxRadius);
                PaintStyleFill(rt,
                    Rect(arrangedRect_.x, trackY, fillWidth, trackHeight_),
                    fillCorners, fill,
                    style.GetFloat(StyleTokens::Opacity, 1.0f));
            }

            float thumbSize = thumbSize_ + hoverProgress_ * 2.0f;
            float thumbX = arrangedRect_.x + fillWidth - thumbSize / 2;
            float thumbY = arrangedRect_.y + (arrangedRect_.height - thumbSize) / 2;
            D2D1_ELLIPSE thumbEllipse = D2D1::Ellipse(D2D1::Point2F(thumbX + thumbSize / 2, thumbY + thumbSize / 2), thumbSize / 2, thumbSize / 2);

            StyleSnapshot thumbDefaults;
            thumbDefaults.values[StyleTokens::ThumbFill] =
                Color::FromD2D(thumbColor_);
            thumbDefaults.values[StyleTokens::ThumbFillHover] =
                Color::FromD2D(hoverThumbColor_);
            thumbDefaults.values[StyleTokens::BorderColor] =
                Color::FromD2D(thumbBorderColor_);
            thumbDefaults.values[StyleTokens::BorderColorHover] =
                Color::FromD2D(hoverThumbBorderColor_);
            thumbDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot thumbStyle = ResolveElementStyle(
                this, L"thumb", GetStyleState(), thumbDefaults);
            const StyleFill thumbBase = GetStyleFillOrSolid(
                thumbStyle, StyleTokens::ThumbFill, Color::FromD2D(thumbColor_));
            const StyleFill thumbHover = GetStyleFillOrSolid(
                thumbStyle, StyleTokens::ThumbFillHover, Color::FromD2D(hoverThumbColor_));
            const StyleFill fillCol = BlendStyleFill(thumbBase, thumbHover, hoverProgress_);
            PaintStyleFill(rt,
                Rect(thumbX, thumbY, thumbSize, thumbSize),
                StyleCorners(thumbSize * 0.5f), fillCol,
                thumbStyle.GetFloat(StyleTokens::Opacity, 1.0f));

            const Color borderBase = thumbStyle.GetColor(
                StyleTokens::BorderColor, Color::FromD2D(thumbBorderColor_));
            const Color borderHover = thumbStyle.GetColor(
                StyleTokens::BorderColorHover, Color::FromD2D(hoverThumbBorderColor_));
            const Color borderCol = BlendStyleColor(borderBase, borderHover, hoverProgress_);
            if (!thumbBorderBrush_) rt->CreateSolidColorBrush(borderCol.ToD2D(), thumbBorderBrush_.GetAddressOf());
            else thumbBorderBrush_->SetColor(borderCol.ToD2D());
            if (thumbBorderBrush_) rt->DrawEllipse(thumbEllipse, thumbBorderBrush_.Get(), 1.0f);
        }

        // 值缓动的终止容差：按量程缩放（0~100 与 0~1 都合适）
        float valueEpsilon() const { return max(1e-4f, fabs(max_ - min_) * 1e-4f); }

        void UpdateAnimation(float deltaTime) override {
            float target = (hovered_ || isDragging_) ? 1.0f : 0.0f;
            if (hoverProgress_ < target) { hoverProgress_ += animSpeed_ * deltaTime; if (hoverProgress_ > target) hoverProgress_ = target; }
            else if (hoverProgress_ > target) { hoverProgress_ -= animSpeed_ * deltaTime; if (hoverProgress_ < target) hoverProgress_ = target; }
            // 值缓动：显示值追赶逻辑值（拖动跨步进同样缓动）。按比例收敛 → 与数值量程无关。
            if (displayValue_ != value_) {
                float k = clamp(animSpeed_ * deltaTime, 0.0f, 1.0f);
                displayValue_ += (value_ - displayValue_) * k;
                if (fabs(value_ - displayValue_) < valueEpsilon()) displayValue_ = value_;
            }
            if (HasActiveAnimation()) RequestRepaint();
            ConvergeValue(hoverProgress_, (hovered_ || isDragging_) ? 1.0f : 0.0f, 0.001f);
        }

        bool HasActiveAnimation() const override {
            const float epsilon = 0.001f;
            if (fabs(displayValue_ - value_) > valueEpsilon()) return true;
            return (hovered_ ? (hoverProgress_ < 1.0f - epsilon) : (hoverProgress_ > epsilon));
        }

        void OnMouseEnter() override { if (!IsEffectivelyEnabled()) return; hovered_ = true; RequestRepaint(); MouseEnter.Fire(); }
        void OnMouseLeave() override { hovered_ = false; if (!isDragging_) { RequestRepaint(); MouseLeave.Fire(); } }
        void OnMouseDown(float x, float y) override {
            if (!IsEffectivelyEnabled()) return;
            isDragging_ = true;
            if (!UpdateValueFromMouse(x, false)) return;   // 点击轨道：缓动到目标值
            RequestRepaint();
            MouseDown.Fire(x, y);
        }
        void OnMouseMove(float x, float y) override {
            if (isDragging_) {
                // 正常拖动必须跟手；只有开启吸附时才让显示值缓动到吸附点。
                if (!UpdateValueFromMouse(x, !snapToStep_)) return;
                RequestRepaint();
            }
            MouseMove.Fire(x, y);
        }
        void OnMouseUp(float x, float y) override {
            if (isDragging_) {
                // WM_MOUSEMOVE may be coalesced behind WM_LBUTTONUP. Commit the
                // release coordinate before notifying listeners of the final value.
                if (!UpdateValueFromMouse(x, !snapToStep_)) return;
                auto life = lifetime_;
                isDragging_ = false;
                SliderReleased(value_);
                if (!life->alive.load(std::memory_order_acquire)) return;
                RequestRepaint();
                MouseUp.Fire(x, y);
            }
        }
        bool IsFocusable() const override { return true; }
        void OnPointerCancel() override { isDragging_ = false; OnMouseLeave(); }
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            if (!IsEffectivelyEnabled()) return;
            float d = (step_ > 0.0f ? step_ : (max_ - min_) / 100.0f);
            if (key == VK_LEFT || key == VK_DOWN) SetValue(value_ - d);
            else if (key == VK_RIGHT || key == VK_UP) SetValue(value_ + d);
            else if (key == VK_HOME) SetValue(min_);
            else if (key == VK_END) SetValue(max_);
            KeyDown.Fire(key, lParam);
        }

        void ReleaseDeviceResources() override {
            trackBrush_.Reset(); fillBrush_.Reset(); thumbBrush_.Reset(); thumbBorderBrush_.Reset();
            UIElement::ReleaseDeviceResources();
        }

    private:
        bool UpdateValueFromMouse(float mouseX, bool immediate) {
            if (arrangedRect_.width <= 0.0f) return true;   // 防 0/0 → NaN → 静默把值设成 min/max
            float ratio = clamp((mouseX - arrangedRect_.x) / arrangedRect_.width, 0.0f, 1.0f);
            float newValue = SnapValue(min_ + (max_ - min_) * ratio);
            if (newValue != value_) {
                auto life = lifetime_;
                value_ = newValue;
                ValueChanged(value_);
                if (!life->alive.load(std::memory_order_acquire)) return false;
            }
            if (immediate) displayValue_ = value_;   // 非吸附拖动直接跟手，不经过 UpdateAnimation 追赶
            return true;
        }
        float SnapValue(float v) const {
            if (!snapToStep_ || step_ <= 0.0f) return clamp(v, min_, max_);
            return clamp(min_ + std::round((v - min_) / step_) * step_, min_, max_);
        }

        float min_, max_, value_;   // value_ = 逻辑值（GetValue/信号）；displayValue_ = 缓动后的显示值
        float displayValue_ = 0.0f;
        bool  valueInit_ = false;   // 首帧直接就位（不缓动）
        float step_ = 0.0f;
        bool snapToStep_ = false;
        bool isDragging_;
        bool hovered_;
        float hoverProgress_;
        float trackHeight_;
        float thumbSize_;
        D2D1_COLOR_F trackColor_, fillColor_;
        D2D1_COLOR_F thumbColor_, hoverThumbColor_;
        D2D1_COLOR_F thumbBorderColor_, hoverThumbBorderColor_;
        float animSpeed_;
        ComPtr<ID2D1SolidColorBrush> trackBrush_;
        ComPtr<ID2D1SolidColorBrush> fillBrush_;
        ComPtr<ID2D1SolidColorBrush> thumbBrush_;
        ComPtr<ID2D1SolidColorBrush> thumbBorderBrush_;
    };

    // ==================== RangeSlider：双端范围滑块 ====================
    class RangeSlider : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"RangeSlider"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (hoverProgress_ > 0.001f) state |= StyleState::Hover;
            if (draggingThumb_ >= 0) state |= StyleState::Pressed | StyleState::Dragging;
            return state;
        }
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Slider; }
        double GetAccessibleRangeValue() const override { return low_; }
        void SetAccessibleRangeValue(double value) override {
            SetValue((float)value, high_, true);
        }
        bool IsAccessibleReadOnly() const override { return false; }
        double GetAccessibleRangeMin() const override { return min_; }
        double GetAccessibleRangeMax() const override { return max_; }
        double GetAccessibleRangeStep() const override { return step_; }

        inline static float DefaultWidth = 180.0f;
        inline static float DefaultHeight = 24.0f;
        inline static float DefaultTrackHeight = 4.0f;
        inline static float DefaultThumbSize = 14.0f;
        inline static Color DefaultTrackColor = Color(0.85f, 0.85f, 0.85f, 1.0f);
        inline static Color DefaultFillColor = Color(0.0f, 0.47f, 0.84f, 1.0f);
        inline static Color DefaultThumbColor = Color(0.96f, 0.96f, 0.96f, 1.0f);
        inline static Color DefaultActiveThumbColor = Color(0.88f, 0.94f, 1.0f, 1.0f);
        inline static Color DefaultThumbBorderColor = Color(0.30f, 0.30f, 0.30f, 1.0f);
        inline static float DefaultAnimationSpeed = 12.0f;

        ZSignal<float, float> RangeChanged;
        ZSignal<float, float> RangeReleased;

        RangeSlider(float low = 25.0f, float high = 75.0f)
            : low_(clamp(low, 0.0f, 100.0f)), high_(clamp(high, 0.0f, 100.0f)) {
            if (low_ > high_) std::swap(low_, high_);
            width_ = DefaultWidth;
            height_ = DefaultHeight;
            bleed_ = 6.0f;
            SetPointerCursors(LoadCursor(nullptr, IDC_HAND),
                LoadCursor(nullptr, IDC_SIZEWE), nullptr);
        }

        void SetRange(float minimum, float maximum) {
            if (!std::isfinite(minimum) || !std::isfinite(maximum) || maximum <= minimum) return;
            min_ = minimum;
            max_ = maximum;
            SetValue(clamp(low_, min_, max_), clamp(high_, min_, max_), false);
            RequestRepaint();
        }
        void SetValue(float low, float high, bool fire = true) {
            if (!std::isfinite(low) || !std::isfinite(high)) return;
            low = clamp(low, min_, max_);
            high = clamp(high, min_, max_);
            if (snapToStep_) {
                low = Snap(low);
                high = Snap(high);
            }
            if (low > high) std::swap(low, high);
            if (low == low_ && high == high_) return;
            low_ = low;
            high_ = high;
            RequestRepaint();
            AccessibilityNotifyPropertyChanged();
            if (fire) RangeChanged(low_, high_);
        }
        float GetLowValue() const { return low_; }
        float GetHighValue() const { return high_; }
        void SetLowValue(float value) { SetValue(value, high_, true); }
        void SetHighValue(float value) { SetValue(low_, value, true); }
        void SetStep(float step) { step_ = (std::isfinite(step) && step > 0.0f) ? step : 1.0f; }
        float GetStep() const { return step_; }
        void SetSnapToStep(bool snap) { snapToStep_ = snap; }
        bool IsSnapToStep() const { return snapToStep_; }
        void SetReadOnly(bool readOnly) { readOnly_ = readOnly; RequestRepaint(); }
        bool IsReadOnly() const { return readOnly_; }
        void SetTrackColor(Color color) {
            MarkUserColor();
            trackColor_ = color;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TrackFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetFillColor(Color color) {
            MarkUserColor();
            fillColor_ = color;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::FillFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetThumbColor(Color normal, Color active) {
            MarkUserColor();
            thumbColor_ = normal;
            activeThumbColor_ = active;
            RequestRepaint();
        }
        void SetThumbBorderColor(Color color) { thumbBorderColor_ = color; RequestRepaint(); }
        void SetThumbSize(float size) { thumbSize_ = max(8.0f, size); RequestRepaint(); }
        void SetTrackHeight(float height) { trackHeight_ = max(1.0f, height); RequestRepaint(); }
        void SetAnimationSpeed(float speed) { animSpeed_ = max(0.1f, speed); }

        Size MeasureOverride(const Size&) override { return Size(width_, height_); }
        bool IsFocusable() const override { return true; }
        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            const float pad = max(4.0f, thumbSize_ * 0.5f);
            if (y < arrangedRect_.y - pad || y > arrangedRect_.y + arrangedRect_.height + pad) return nullptr;
            return this;
        }
        void OnMouseEnter() override {
            if (!IsEffectivelyEnabled()) return;
            hovered_ = true;
            RequestRepaint();
            MouseEnter.Fire();
        }
        void OnMouseLeave() override {
            hovered_ = false;
            if (draggingThumb_ < 0) RequestRepaint();
            MouseLeave.Fire();
        }
        void OnMouseDown(float x, float) override {
            if (!CanEdit()) return;
            const float lowX = ValueToX(low_);
            const float highX = ValueToX(high_);
            if (fabs(x - lowX) <= fabs(x - highX)) draggingThumb_ = 0;
            else draggingThumb_ = 1;
            lastThumb_ = draggingThumb_;
            UpdateFromPointer(x);
            if (Window* w = GetWindow()) w->RequestElementCapture(this);
            RequestRepaint();
            MouseDown.Fire(x, arrangedRect_.y + arrangedRect_.height * 0.5f);
        }
        void OnMouseMove(float x, float y) override {
            if (draggingThumb_ >= 0) UpdateFromPointer(x);
            MouseMove.Fire(x, y);
        }
        void OnMouseUp(float x, float y) override {
            if (draggingThumb_ < 0) return;
            UpdateFromPointer(x);
            const int thumb = draggingThumb_;
            draggingThumb_ = -1;
            if (Window* w = GetWindow()) w->ReleaseElementCapture(this);
            RequestRepaint();
            if (thumb >= 0) RangeReleased(low_, high_);
            MouseUp.Fire(x, y);
        }
        void OnPointerCancel() override {
            draggingThumb_ = -1;
            OnMouseLeave();
        }
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            if (!CanEdit()) return;
            const float direction = key == VK_LEFT || key == VK_DOWN ? -1.0f
                : key == VK_RIGHT || key == VK_UP ? 1.0f : 0.0f;
            if (direction != 0.0f) {
                if (lastThumb_ == 0) SetLowValue(low_ + direction * step_);
                else SetHighValue(high_ + direction * step_);
            }
            KeyDown.Fire(key, lParam);
        }
        void UpdateAnimation(float dt) override {
            const float target = hovered_ || draggingThumb_ >= 0 ? 1.0f : 0.0f;
            if (fabs(target - hoverProgress_) > 0.001f) {
                hoverProgress_ += (target - hoverProgress_) * min(1.0f, animSpeed_ * dt);
                if (fabs(target - hoverProgress_) <= 0.001f) hoverProgress_ = target;
                RequestRepaint();
            }
        }
        bool HasActiveAnimation() const override {
            return fabs((hovered_ || draggingThumb_ >= 0 ? 1.0f : 0.0f) - hoverProgress_) > 0.001f;
        }
        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_ || !rt) return;
            StyleSnapshot defaults;
            defaults.values[StyleTokens::TrackFill] = StyleFill::Solid(trackColor_);
            defaults.values[StyleTokens::FillFill] = StyleFill::Solid(fillColor_);
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(trackHeight_ * 0.5f);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(this, L"root", GetStyleState(), defaults);
            const float centerY = arrangedRect_.y + arrangedRect_.height * 0.5f;
            const Rect track(arrangedRect_.x + thumbSize_ * 0.5f, centerY - trackHeight_ * 0.5f,
                max(0.0f, arrangedRect_.width - thumbSize_), trackHeight_);
            PaintStyleFill(rt, track,
                style.GetCorners(StyleTokens::CornerRadius, StyleCorners(trackHeight_ * 0.5f)),
                style.GetFill(StyleTokens::TrackFill, StyleFill::Solid(trackColor_)),
                style.GetFloat(StyleTokens::Opacity, 1.0f));
            const float lowX = ValueToX(low_);
            const float highX = ValueToX(high_);
            const Rect selected(min(lowX, highX), track.y, fabs(highX - lowX), track.height);
            if (selected.width > 0.0f) {
                PaintStyleFill(rt, selected,
                    style.GetCorners(StyleTokens::CornerRadius, StyleCorners(trackHeight_ * 0.5f)),
                    style.GetFill(StyleTokens::FillFill, StyleFill::Solid(fillColor_)),
                    style.GetFloat(StyleTokens::Opacity, 1.0f));
            }
            DrawThumb(rt, lowX, 0, style);
            DrawThumb(rt, highX, 1, style);
        }
        void ReleaseDeviceResources() override {
            thumbBrush_.Reset();
            thumbBorderBrush_.Reset();
            UIElement::ReleaseDeviceResources();
        }

    private:
        bool CanEdit() const { return IsEffectivelyEnabled() && !readOnly_; }
        float Snap(float value) const {
            if (!snapToStep_ || step_ <= 0.0f) return clamp(value, min_, max_);
            return clamp(min_ + std::round((value - min_) / step_) * step_, min_, max_);
        }
        float TrackLeft() const { return arrangedRect_.x + thumbSize_ * 0.5f; }
        float TrackWidth() const { return max(1.0f, arrangedRect_.width - thumbSize_); }
        float ValueToX(float value) const {
            const float ratio = max_ > min_ ? clamp((value - min_) / (max_ - min_), 0.0f, 1.0f) : 0.0f;
            return TrackLeft() + TrackWidth() * ratio;
        }
        float XToValue(float x) const {
            const float ratio = clamp((x - TrackLeft()) / TrackWidth(), 0.0f, 1.0f);
            return Snap(min_ + (max_ - min_) * ratio);
        }
        void UpdateFromPointer(float x) {
            const float value = XToValue(x);
            if (draggingThumb_ == 0) SetValue(value, max(value, high_), true);
            else SetValue(min(value, low_), value, true);
        }
        void DrawThumb(ID2D1RenderTarget* rt, float x, int thumb, const StyleSnapshot& style) {
            const float size = thumbSize_;
            const Rect bounds(x - size * 0.5f, arrangedRect_.y + (arrangedRect_.height - size) * 0.5f,
                size, size);
            const bool active = draggingThumb_ == thumb || lastThumb_ == thumb && hovered_;
            const Color fill = active ? activeThumbColor_ : thumbColor_;
            const Color border = style.GetColor(StyleTokens::BorderColor, thumbBorderColor_);
            const float opacity = style.GetFloat(StyleTokens::Opacity, 1.0f);
            PaintStyleFill(rt, bounds, StyleCorners(size * 0.5f), StyleFill::Solid(fill), opacity);
            StrokeStyleBorder(rt, bounds, StyleCorners(size * 0.5f), border, 1.2f, opacity);
        }

        float min_ = 0.0f, max_ = 100.0f;
        float low_ = 25.0f, high_ = 75.0f;
        float step_ = 1.0f;
        float trackHeight_ = DefaultTrackHeight;
        float thumbSize_ = DefaultThumbSize;
        float animSpeed_ = DefaultAnimationSpeed;
        float hoverProgress_ = 0.0f;
        bool hovered_ = false;
        bool snapToStep_ = true;
        bool readOnly_ = false;
        int draggingThumb_ = -1;
        int lastThumb_ = 1;
        Color trackColor_ = DefaultTrackColor;
        Color fillColor_ = DefaultFillColor;
        Color thumbColor_ = DefaultThumbColor;
        Color activeThumbColor_ = DefaultActiveThumbColor;
        Color thumbBorderColor_ = DefaultThumbBorderColor;
        ComPtr<ID2D1SolidColorBrush> thumbBrush_, thumbBorderBrush_;
    };

    // ==================== 勾选框 CheckBox ====================
    // 独立控件：圆角蓝底 + 白色对勾。勾选时蓝底渐显，蓝底过半后对勾从左到右绘制。
    // 同时提供静态 DrawBox()，供列表/表格/树等控件复用同一套视觉与动画。
    class CheckBox : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::CheckBox; }
        std::wstring_view GetStyleControlType() const override { return L"CheckBox"; }
        StyleState GetStyleState() const override {
            StyleState value = UIElement::GetStyleState();
            if (state_ == State::Checked) value |= StyleState::Checked | StyleState::Selected;
            if (state_ == State::PartiallyChecked) value |= StyleState::Indeterminate;
            if (hoverProgress_ > 0.001f) value |= StyleState::Hover;
            return value;
        }
        float DebugAnimationProgress() const override { return progress_; }
        int  GetAccessibleToggleState() const override { return IsChecked() ? 1 : 0; }   // UIA Toggle
        void AccessibilityToggle() override { SetChecked(!IsChecked()); }
        enum class State { Unchecked, PartiallyChecked, Checked };

        inline static float DefaultSize = 16.0f;
        inline static float DefaultCornerRadius = 4.0f;
        inline static D2D1_COLOR_F DefaultBoxColor = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);      // 蓝
        inline static D2D1_COLOR_F DefaultBorderColor = D2D1::ColorF(0.62f, 0.62f, 0.62f, 1.0f);
        inline static D2D1_COLOR_F DefaultCheckColor = D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f);
        // 供主题钩子调用（此前只有静态量、没有 setter → 主题切换后"新建"的 CheckBox 仍是硬编码浅色）
        static void SetDefaultColors(Color box, Color border, Color check) {
            DefaultBoxColor = box.ToD2D(); DefaultBorderColor = border.ToD2D(); DefaultCheckColor = check.ToD2D();
        }
        inline static float DefaultAnimationSpeed = 9.0f;

        ZSignal<bool> Toggled;            // 选中/取消（Checked 为 true）
        ZSignal<State> StateChanged;

        CheckBox(bool checked = false)
            : state_(checked ? State::Checked : State::Unchecked),
            progress_(checked ? 1.0f : 0.0f), target_(checked ? 1.0f : 0.0f),
            animSpeed_(DefaultAnimationSpeed),
            cornerRadius_(DefaultCornerRadius),
            boxColor_(DefaultBoxColor), borderColor_(DefaultBorderColor), checkColor_(DefaultCheckColor) {
            bleed_ = 4.0f;   // 不写死 width_/height_：带标签时由 MeasureOverride 量出（否则在 RowBox 里被当固定宽度、标签被裁）
        }

        void SetChecked(bool checked) {
            auto life = lifetime_;
            SetState(checked ? State::Checked : State::Unchecked);
            if (life->alive.load(std::memory_order_acquire)) AccessibilityNotifyPropertyChanged();
        }
        bool IsChecked() const { return state_ == State::Checked; }
        State GetState() const { return state_; }
        void SetState(State s) {
            if (state_ == s) return;
            auto life = lifetime_;
            bool wasChecked = (state_ == State::Checked);
            state_ = s;
            target_ = (s == State::Unchecked) ? 0.0f : 1.0f;
            if ((s == State::Checked) != wasChecked) Toggled(s == State::Checked);
            if (!life->alive.load(std::memory_order_acquire)) return;
            StateChanged(s);
            if (!life->alive.load(std::memory_order_acquire)) return;
            RequestRepaint();
        }
        void Toggle() {
            if (triState_) {
                if (state_ == State::Unchecked) SetState(State::PartiallyChecked);
                else if (state_ == State::PartiallyChecked) SetState(State::Checked);
                else SetState(State::Unchecked);
            }
            else {
                SetChecked(!IsChecked());
            }
        }

        void SetTriState(bool tri) { triState_ = tri; }
        bool IsTriState() const { return triState_; }
        // SetSize 只定义勾选框本体，不能占用 UIElement 的显式外框宽度；
        // 带标签时外框按“勾选框 + 间距 + 文本”自然测量，需要限制整块宽度时使用 SetWidth/SetHeight。
        void SetSize(float size) {
            boxSize_ = max(1.0f, size);
            InvalidateLayout();
            RequestRepaint();
        }
        float GetBoxSize() const { return boxSize_; }
        Rect GetBoxRect() const {
            return Rect(boxRect_.left, boxRect_.top,
                boxRect_.right - boxRect_.left, boxRect_.bottom - boxRect_.top);
        }
        void SetCornerRadius(float r) {
            cornerRadius_ = r;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::CornerRadius, StyleCorners(r));
            RequestRepaint();
        }
        void SetBoxColor(Color c) {
            MarkUserColor(); boxColor_ = c.ToD2D();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::CheckFill, c);
            RequestRepaint();
        }
        void SetBorderColor(Color c) {
            MarkUserColor(); borderColor_ = c.ToD2D();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColor, c);
            RequestRepaint();
        }
        void SetCheckColor(Color c) {
            checkColor_ = c.ToD2D();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::CheckMarkColor, c);
            RequestRepaint();
        }
        void SetAnimationSpeed(float s) { animSpeed_ = s; }
        void SetHoverBoxColor(Color c) {
            hoverBoxColor_ = c.ToD2D();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFillHover, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetLabel(const std::wstring& text) { label_ = text; InvalidateLayout(); RequestRepaint(); }
        std::wstring GetLabel() const { return label_; }
        void SetLabelColor(Color c) {
            MarkUserColor(); labelColor_ = c.ToD2D(); labelBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, c);
            RequestRepaint();
        }

        // ---- 静态绘制：fillProgress 0..1（蓝底渐显）；对勾在 fill>0.5 后从左到右出现 ----
        static void DrawBox(ID2D1RenderTarget* rt, const D2D1_RECT_F& rect, float fill,
                            State state, D2D1_COLOR_F boxColor, D2D1_COLOR_F checkColor,
                            D2D1_COLOR_F borderColor, float cornerRadius,
                            ComPtr<ID2D1SolidColorBrush>& brush, bool enabled = true) {
            float w = rect.right - rect.left, h = rect.bottom - rect.top;
            if (w <= 1.0f || h <= 1.0f) return;
            fill = clamp(fill, 0.0f, 1.0f);
            if (!enabled) {
                boxColor = D2D1::ColorF(0.80f, 0.80f, 0.80f, 1.0f);
                borderColor = D2D1::ColorF(0.82f, 0.82f, 0.82f, 1.0f);
                checkColor = D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f);
            }

            if (fill < 0.999f) {
                D2D1_COLOR_F bc = borderColor;
                bc.a = borderColor.a * (1.0f - fill);
                if (!brush) rt->CreateSolidColorBrush(bc, brush.GetAddressOf());
                else brush->SetColor(bc);
                if (brush) rt->DrawRoundedRectangle(D2D1::RoundedRect(rect, cornerRadius, cornerRadius), brush.Get(), 1.4f);
            }
            if (fill > 0.001f) {
                D2D1_COLOR_F fc = boxColor;
                fc.a = boxColor.a * fill;
                if (!brush) rt->CreateSolidColorBrush(fc, brush.GetAddressOf());
                else brush->SetColor(fc);
                if (brush) rt->FillRoundedRectangle(D2D1::RoundedRect(rect, cornerRadius, cornerRadius), brush.Get());
            }

            float reveal = clamp((fill - 0.5f) * 2.0f, 0.0f, 1.0f);
            if (reveal <= 0.001f) return;
            if (!brush) rt->CreateSolidColorBrush(checkColor, brush.GetAddressOf());
            else brush->SetColor(checkColor);
            if (!brush) return;

            ID2D1StrokeStyle* ss = GetRoundStroke(rt);
            float lw = max(1.6f, h * 0.15f);
            if (state == State::Checked) {
                D2D1_POINT_2F p0 = D2D1::Point2F(rect.left + w * 0.26f, rect.top + h * 0.52f);
                D2D1_POINT_2F p1 = D2D1::Point2F(rect.left + w * 0.43f, rect.top + h * 0.72f);
                D2D1_POINT_2F p2 = D2D1::Point2F(rect.left + w * 0.76f, rect.top + h * 0.30f);
                DrawPartialPolyline(rt, p0, p1, p2, lw, reveal, brush.Get(), ss);
            }
            else if (state == State::PartiallyChecked) {
                float y = (rect.top + rect.bottom) / 2.0f;
                D2D1_POINT_2F a = D2D1::Point2F(rect.left + w * 0.26f, y);
                D2D1_POINT_2F b = D2D1::Point2F(rect.left + w * 0.74f, y);
                D2D1_POINT_2F m = D2D1::Point2F(a.x + (b.x - a.x) * reveal, y);
                rt->DrawLine(a, m, brush.Get(), lw, ss);
            }
        }

        Size MeasureOverride(const Size&) override {
            const float box = boxSize_;
            float labelW = 0.0f, labelH = 0.0f;
            if (!label_.empty()) {
                auto fmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
                ComPtr<IDWriteTextLayout> layout;
                if (fmt) FontManager::Instance().GetFactory()->CreateTextLayout(
                    label_.c_str(), (UINT32)label_.length(), fmt, 10000.0f, 100.0f, &layout);
                DWRITE_TEXT_METRICS tm{};
                if (layout) layout->GetMetrics(&tm);
                labelW = tm.width;
                labelH = tm.height;
            }
            const float naturalW = label_.empty() ? box : box + 6.0f + labelW;
            const float naturalH = label_.empty() ? box : max(box, labelH);
            return Size(width_ > 0.0f ? width_ : naturalW,
                        height_ > 0.0f ? height_ : naturalH);
        }
        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            const float box = min(boxSize_, min(max(0.0f, finalRect.width),
                max(0.0f, finalRect.height)));
            const float by = finalRect.y + (finalRect.height - box) * 0.5f;
            boxRect_ = D2D1::RectF(finalRect.x, by, finalRect.x + box, by + box);
        }
        void Draw(ID2D1RenderTarget* rt) override {
            bool en = IsEffectivelyEnabled();
            StyleSnapshot defaults;
            defaults.values[StyleTokens::CheckFill] = Color::FromD2D(boxColor_);
            defaults.values[StyleTokens::CheckMarkColor] = Color::FromD2D(checkColor_);
            defaults.values[StyleTokens::BorderColor] = Color::FromD2D(borderColor_);
            defaults.values[StyleTokens::BackgroundFillHover] =
                StyleFill::Solid(Color::FromD2D(hoverBoxColor_));
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(cornerRadius_);
            defaults.values[StyleTokens::TextColor] = Color::FromD2D(labelColor_);
            defaults.values[StyleTokens::TextColorDisabled] =
                Color(0.55f, 0.55f, 0.55f, 1.0f);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            if (en && hoverProgress_ > 0.001f) {
                const Rect hoverBounds(boxRect_.left, boxRect_.top,
                    boxRect_.right - boxRect_.left,
                    boxRect_.bottom - boxRect_.top);
                PaintStyleFill(rt, hoverBounds,
                    style.GetCorners(StyleTokens::CornerRadius,
                        StyleCorners(cornerRadius_)),
                    style.GetFill(StyleTokens::BackgroundFillHover,
                        StyleFill::Solid(Color::FromD2D(hoverBoxColor_))),
                    hoverProgress_ * style.GetFloat(StyleTokens::Opacity, 1.0f));
            }
            DrawBox(rt, boxRect_, progress_, state_,
                style.GetColor(StyleTokens::CheckFill, Color::FromD2D(boxColor_)).ToD2D(),
                style.GetColor(StyleTokens::CheckMarkColor, Color::FromD2D(checkColor_)).ToD2D(),
                style.GetColor(StyleTokens::BorderColor, Color::FromD2D(borderColor_)).ToD2D(),
                style.GetCorners(StyleTokens::CornerRadius, StyleCorners(cornerRadius_)).topLeft,
                brush_, en);
            if (!label_.empty()) {
                auto fmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
                D2D1_COLOR_F lc = en
                    ? style.GetColor(StyleTokens::TextColor, Color::FromD2D(labelColor_)).ToD2D()
                    : style.GetColor(StyleTokens::TextColorDisabled,
                        Color(0.55f, 0.55f, 0.55f, 1.0f)).ToD2D();
                if (!labelBrush_) rt->CreateSolidColorBrush(lc, labelBrush_.GetAddressOf());
                else labelBrush_->SetColor(lc);
                D2D1_RECT_F tr = D2D1::RectF(boxRect_.right + 6.0f, arrangedRect_.y, arrangedRect_.x + arrangedRect_.width, arrangedRect_.y + arrangedRect_.height);
                if (fmt && labelBrush_) rt->DrawText(label_.c_str(), (UINT32)label_.length(), fmt, tr, labelBrush_.Get());
            }
        }
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            if (!IsEffectivelyEnabled()) return;
            if (key == VK_SPACE || key == VK_RETURN) Toggle();
            KeyDown.Fire(key, lParam);
        }
        bool IsFocusable() const override { return true; }
        void OnMouseDown(float x, float y) override {
            auto life = lifetime_;
            Toggle();
            if (life->alive.load(std::memory_order_acquire)) MouseDown.Fire(x, y);
        }
        void OnMouseEnter() override { hovered_ = true; RequestRepaint(); MouseEnter.Fire(); }
        void OnMouseLeave() override { hovered_ = false; RequestRepaint(); MouseLeave.Fire(); }

        void UpdateAnimation(float dt) override {
            if (fabs(target_ - progress_) > 0.001f) {
                progress_ += (target_ - progress_) * min(1.0f, animSpeed_ * dt);
                if (fabs(target_ - progress_) <= 0.001f) progress_ = target_;
                RequestRepaint();
            }
            float ht = hovered_ ? 1.0f : 0.0f;
            if (fabs(ht - hoverProgress_) > 0.001f) {
                hoverProgress_ += (ht - hoverProgress_) * min(1.0f, hoverSpeed_ * dt);
                if (fabs(ht - hoverProgress_) <= 0.001f) hoverProgress_ = ht;
                RequestRepaint();
            }
        }
        bool HasActiveAnimation() const override {
            return fabs(target_ - progress_) > 0.001f ||
                (hovered_ ? hoverProgress_ < 0.999f : hoverProgress_ > 0.001f);
        }
        void ReleaseDeviceResources() override { brush_.Reset(); labelBrush_.Reset(); hoverBrush_.Reset(); UIElement::ReleaseDeviceResources(); }

    private:
        static ID2D1StrokeStyle* GetRoundStroke(ID2D1RenderTarget* rt) {
            static ComPtr<ID2D1StrokeStyle> ss;
            if (!ss && rt) {
                ComPtr<ID2D1Factory> factory;
                rt->GetFactory(&factory);
                if (factory)
                    factory->CreateStrokeStyle(
                        D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                            D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND), nullptr, 0, &ss);
            }
            return ss.Get();
        }
        static void DrawPartialPolyline(ID2D1RenderTarget* rt, D2D1_POINT_2F p0, D2D1_POINT_2F p1, D2D1_POINT_2F p2,
                                        float width, float reveal, ID2D1Brush* brush, ID2D1StrokeStyle* ss) {
            auto len = [](D2D1_POINT_2F a, D2D1_POINT_2F b) { float dx = b.x - a.x, dy = b.y - a.y; return sqrtf(dx * dx + dy * dy); };
            auto lerp = [](D2D1_POINT_2F a, D2D1_POINT_2F b, float t) { return D2D1::Point2F(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t); };
            float l1 = len(p0, p1), l2 = len(p1, p2), total = l1 + l2;
            float d = clamp(reveal, 0.0f, 1.0f) * total;
            if (d <= 0.01f) return;
            if (d <= l1) {
                rt->DrawLine(p0, lerp(p0, p1, d / l1), brush, width, ss);
            }
            else {
                rt->DrawLine(p0, p1, brush, width, ss);
                float d2 = d - l1;
                rt->DrawLine(p1, lerp(p1, p2, clamp(d2 / l2, 0.0f, 1.0f)), brush, width, ss);
            }
        }

        State state_;
        float progress_, target_;
        float animSpeed_;
        float cornerRadius_;
        D2D1_COLOR_F boxColor_, borderColor_, checkColor_;
        bool hovered_ = false;
        bool triState_ = false;
        float boxSize_ = DefaultSize;
        ComPtr<ID2D1SolidColorBrush> brush_;
        D2D1_RECT_F boxRect_ = D2D1::RectF(0, 0, 0, 0);
        std::wstring label_;
        D2D1_COLOR_F labelColor_ = D2D1::ColorF(0.15f, 0.15f, 0.15f, 1.0f);
        D2D1_COLOR_F hoverBoxColor_ = D2D1::ColorF(0.0f, 0.47f, 0.84f, 0.15f);
        float hoverProgress_ = 0.0f;
        float hoverSpeed_ = 10.0f;
        ComPtr<ID2D1SolidColorBrush> hoverBrush_;
        ComPtr<ID2D1SolidColorBrush> labelBrush_;
    };

    class RadioGroup;   // 前置声明（RadioButton 内部回调它）

    // ============================================================================
    // RadioButton：圆形单选按钮（圆点 + 文字）。自身只负责勾选自己的状态；
    //   **组内互斥由 RadioGroup 负责**（不靠遍历父容器推断）。
    // ============================================================================
    class RadioButton : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::RadioButton; }
        std::wstring_view GetStyleControlType() const override { return L"RadioButton"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (checked_) state |= StyleState::Checked | StyleState::Selected;
            if (hoverProgress_ > 0.001f) state |= StyleState::Hover;
            return state;
        }
        float DebugAnimationProgress() const override { return progress_; }
        inline static float DefaultSize = 16.0f;
        inline static float DefaultAnimationSpeed = 9.0f;
        inline static float DefaultHoverSpeed = 10.0f;
        inline static D2D1_COLOR_F DefaultAccentColor = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
        inline static D2D1_COLOR_F DefaultBorderColor = D2D1::ColorF(0.62f, 0.62f, 0.62f, 1.0f);
        inline static D2D1_COLOR_F DefaultLabelColor = D2D1::ColorF(0.15f, 0.15f, 0.15f, 1.0f);
        // "选中整行"高亮底色（原先硬编码 #D6E8FB，深色主题下依旧是浅蓝 → 现纳入主题）
        inline static D2D1_COLOR_F DefaultRowHighlightColor = D2D1::ColorF(0.839f, 0.910f, 0.984f, 1.0f);
        static void SetDefaultRowHighlightColor(Color c) { DefaultRowHighlightColor = c.ToD2D(); }

        ZSignal<bool> CheckedChanged;   // 自身勾选态变化
        ZSignal<> Clicked;              // 被点击（无论是否已是选中）

        RadioButton(bool checked = false)
            : checked_(checked), progress_(checked ? 1.0f : 0.0f), target_(checked ? 1.0f : 0.0f),
            animSpeed_(DefaultAnimationSpeed), hoverSpeed_(DefaultHoverSpeed),
            accentColor_(DefaultAccentColor), borderColor_(DefaultBorderColor), labelColor_(DefaultLabelColor) {
            size_ = DefaultSize; bleed_ = 4.0f;
            hoverColor_ = D2D1::ColorF(accentColor_.r, accentColor_.g, accentColor_.b, 0.15f);
            highlightColor_ = DefaultRowHighlightColor;   // 选中整行底色（主题可覆盖）
        }
        explicit RadioButton(const std::wstring& text, bool checked = false) : RadioButton(checked) { label_ = text; }

        void SetChecked(bool checked) {
            if (checked_ == checked) return;
            auto life = lifetime_;
            checked_ = checked;
            target_ = checked ? 1.0f : 0.0f;
            CheckedChanged(checked_);
            if (!life->alive.load(std::memory_order_acquire)) return;
            RequestRepaint();
        }
        bool IsChecked() const { return checked_; }

        void SetLabel(const std::wstring& text) { label_ = text; InvalidateLayout(); RequestRepaint(); }
        std::wstring GetLabel() const { return label_; }
        void SetLabelColor(Color c) {
            MarkUserColor(); labelColor_ = c.ToD2D(); labelBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, c);
            RequestRepaint();
        }
        void SetAccentColor(Color c) {
            MarkUserColor(); accentColor_ = c.ToD2D();
            hoverColor_ = D2D1::ColorF(accentColor_.r, accentColor_.g, accentColor_.b, 0.15f);
            if (!ThemeManager::IsApplying()) {
                SetStyleValue(StyleTokens::IndicatorFill, c);
                SetStyleValue(StyleTokens::BackgroundFillHover,
                    StyleFill::Solid(Color(accentColor_.r, accentColor_.g, accentColor_.b, 0.15f)));
            }
            RequestRepaint();
        }
        void SetBorderColor(Color c) {
            MarkUserColor(); borderColor_ = c.ToD2D();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColor, c);
            RequestRepaint();
        }
        void SetSize(float size) { size_ = max(8.0f, size); InvalidateLayout(); RequestRepaint(); }
        void SetAnimationSpeed(float s) { animSpeed_ = s; }
        void SetHoverSpeed(float s) { hoverSpeed_ = s; }
        // 选中整行高亮（浅蓝底 + 可选左侧竖条）；由 RadioGroup 自动开启
        void SetRowHighlight(bool on) { rowHighlight_ = on; RequestRepaint(); }
        bool GetRowHighlight() const { return rowHighlight_; }
        void SetRowHighlightColor(Color c) {
            MarkUserColor(); highlightColor_ = c.ToD2D();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFillSelected, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetAccentBar(bool on) { accentBar_ = on; RequestRepaint(); }

        // 由 RadioGroup 注入（组内互斥）
        void SetGroup(RadioGroup* g) { group_ = g; }
        RadioGroup* GetGroup() const { return group_; }
        void NotifyGroup();              // 定义在 RadioGroup 之后
        void NotifyGroupKey(WPARAM key); // 定义在 RadioGroup 之后

        bool IsFocusable() const override { return true; }
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            if (!IsEffectivelyEnabled()) return;
            auto life = lifetime_;
            if (key == VK_SPACE || key == VK_RETURN) { if (!checked_) Activate(); }
            else if (key == VK_UP || key == VK_DOWN || key == VK_LEFT || key == VK_RIGHT) {
                if (group_) NotifyGroupKey(key);   // 组整体键盘导航（定义在 RadioGroup 之后）
            }
            if (!life->alive.load(std::memory_order_acquire)) return;
            KeyDown.Fire(key, lParam);
        }
        void OnMouseDown(float x, float y) override {
            if (!IsEffectivelyEnabled()) return;
            auto life = lifetime_;
            if (!checked_) Activate();
            if (!life->alive.load(std::memory_order_acquire)) return;
            Clicked.Fire();
            if (!life->alive.load(std::memory_order_acquire)) return;
            MouseDown.Fire(x, y);
        }
        void OnMouseEnter() override { hovered_ = true; RequestRepaint(); MouseEnter.Fire(); }
        void OnMouseLeave() override { hovered_ = false; RequestRepaint(); MouseLeave.Fire(); }

        Size MeasureOverride(const Size&) override {
            float circle = size_;
            if (label_.empty()) return Size(circle, circle);
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
            ComPtr<IDWriteTextLayout> layout;
            if (fmt) FontManager::Instance().GetFactory()->CreateTextLayout(label_.c_str(), (UINT32)label_.length(), fmt, 10000.0f, 100.0f, &layout);
            DWRITE_TEXT_METRICS tm{};
            if (layout) layout->GetMetrics(&tm);
            return Size(circle + 6.0f + tm.width, max(circle, tm.height));
        }
        void ArrangeOverride(const Rect& finalRect) override {
            float circle = size_;
            float w = label_.empty() ? circle : finalRect.width;
            float h = max(circle, finalRect.height);
            UIElement::ArrangeOverride(Rect(finalRect.x, finalRect.y, w, h));
            float by = finalRect.y + (h - circle) * 0.5f;
            circleRect_ = D2D1::RectF(finalRect.x, by, finalRect.x + circle, by + circle);
        }
        void Draw(ID2D1RenderTarget* rt) override {
            bool en = IsEffectivelyEnabled();
            StyleSnapshot defaults;
            defaults.values[StyleTokens::IndicatorFill] = Color::FromD2D(accentColor_);
            defaults.values[StyleTokens::BorderColor] = Color::FromD2D(borderColor_);
            defaults.values[StyleTokens::TextColor] = Color::FromD2D(labelColor_);
            defaults.values[StyleTokens::TextColorDisabled] =
                Color(0.55f, 0.55f, 0.55f, 1.0f);
            defaults.values[StyleTokens::BackgroundFillHover] =
                StyleFill::Solid(Color::FromD2D(hoverColor_));
            defaults.values[StyleTokens::BackgroundFillSelected] =
                StyleFill::Solid(Color::FromD2D(highlightColor_));
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(6.0f);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            // 选中整行高亮（浅蓝底 + 可选左侧竖条），在最底层
            if (rowHighlight_ && progress_ > 0.01f) {
                const float a = clamp(progress_, 0.0f, 1.0f);
                Rect rr = arrangedRect_;
                PaintStyleFill(rt, rr,
                    style.GetCorners(StyleTokens::CornerRadius, StyleCorners(6.0f)),
                    style.GetFill(StyleTokens::BackgroundFillSelected,
                        StyleFill::Solid(Color::FromD2D(highlightColor_))),
                    a * style.GetFloat(StyleTokens::Opacity, 1.0f));
                if (accentBar_) {
                    D2D1_COLOR_F ac = style.GetColor(
                        StyleTokens::IndicatorFill,
                        Color::FromD2D(accentColor_)).ToD2D();
                    ac.a *= a;
                    if (highlightBrush_) highlightBrush_->SetColor(ac);
                    if (highlightBrush_) {
                        D2D1_RECT_F bar = D2D1::RectF(arrangedRect_.x, arrangedRect_.y + 2.0f,
                            arrangedRect_.x + 2.5f, arrangedRect_.y + arrangedRect_.height - 2.0f);
                        rt->FillRoundedRectangle(D2D1::RoundedRect(bar, 1.5f, 1.5f), highlightBrush_.Get());
                    }
                }
            }
            float cx = (circleRect_.left + circleRect_.right) * 0.5f;
            float cy = (circleRect_.top + circleRect_.bottom) * 0.5f;
            float r = (circleRect_.right - circleRect_.left) * 0.5f;
            if (r <= 0.5f) return;

            // hover 光晕
            if (en && hoverProgress_ > 0.001f) {
                const Color hc = style.GetColor(
                    StyleTokens::TextColor, Color::FromD2D(labelColor_));
                (void)hc;
                StyleFill hover = style.GetFill(
                    StyleTokens::BackgroundFillHover,
                    StyleFill::Solid(Color::FromD2D(hoverColor_)));
                PaintStyleFill(rt,
                    Rect(cx - r - 3.0f, cy - r - 3.0f, (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f),
                    StyleCorners(r + 3.0f), hover, hoverProgress_);
            }

            D2D1_COLOR_F accent = en
                ? style.GetColor(StyleTokens::IndicatorFill, Color::FromD2D(accentColor_)).ToD2D()
                : D2D1::ColorF(0.80f, 0.80f, 0.80f, 1.0f);
            D2D1_COLOR_F border = en
                ? style.GetColor(StyleTokens::BorderColor, Color::FromD2D(borderColor_)).ToD2D()
                : D2D1::ColorF(0.82f, 0.82f, 0.82f, 1.0f);
            float p = clamp(progress_, 0.0f, 1.0f);

            // 外圈：未选=灰描边 → 选中=主题色（颜色/粗细随进度）
            D2D1_COLOR_F ring = D2D1::ColorF(
                border.r + (accent.r - border.r) * p,
                border.g + (accent.g - border.g) * p,
                border.b + (accent.b - border.b) * p, 1.0f);
            if (!brush_) rt->CreateSolidColorBrush(ring, brush_.GetAddressOf());
            else brush_->SetColor(ring);
            if (brush_) rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r - 0.7f, r - 0.7f), brush_.Get(), 1.4f + p * 0.6f);

            // 内点
            float dr = (r - 4.0f) * p;
            if (dr > 0.4f) {
                if (brush_) brush_->SetColor(accent); else rt->CreateSolidColorBrush(accent, brush_.GetAddressOf());
                if (brush_) rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), dr, dr), brush_.Get());
            }

            // 文字
            if (!label_.empty()) {
                IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
                D2D1_COLOR_F lc = en
                    ? style.GetColor(StyleTokens::TextColor, Color::FromD2D(labelColor_)).ToD2D()
                    : style.GetColor(StyleTokens::TextColorDisabled,
                        Color(0.55f, 0.55f, 0.55f, 1.0f)).ToD2D();
                if (!labelBrush_) rt->CreateSolidColorBrush(lc, labelBrush_.GetAddressOf());
                else labelBrush_->SetColor(lc);
                D2D1_RECT_F tr = D2D1::RectF(circleRect_.right + 6.0f, arrangedRect_.y,
                    arrangedRect_.x + arrangedRect_.width, arrangedRect_.y + arrangedRect_.height);
                if (fmt && labelBrush_) rt->DrawText(label_.c_str(), (UINT32)label_.length(), fmt, tr, labelBrush_.Get());
            }
        }
        void UpdateAnimation(float dt) override {
            if (fabs(target_ - progress_) > 0.001f) {
                progress_ += (target_ - progress_) * min(1.0f, animSpeed_ * dt);
                if (fabs(target_ - progress_) <= 0.001f) progress_ = target_;
                RequestRepaint();
            }
            float ht = hovered_ ? 1.0f : 0.0f;
            if (fabs(ht - hoverProgress_) > 0.001f) {
                hoverProgress_ += (ht - hoverProgress_) * min(1.0f, hoverSpeed_ * dt);
                if (fabs(ht - hoverProgress_) <= 0.001f) hoverProgress_ = ht;
                RequestRepaint();
            }
        }
        bool HasActiveAnimation() const override {
            return fabs(target_ - progress_) > 0.001f ||
                (hovered_ ? hoverProgress_ < 0.999f : hoverProgress_ > 0.001f);
        }
        void ReleaseDeviceResources() override { brush_.Reset(); labelBrush_.Reset(); hoverBrush_.Reset(); highlightBrush_.Reset(); UIElement::ReleaseDeviceResources(); }

    private:
        void Activate() {
            if (group_) NotifyGroup();   // 交给组做互斥（会 SetChecked(true)）
            else SetChecked(true);
        }

        bool checked_ = false;
        float progress_ = 0.0f, target_ = 0.0f;
        float animSpeed_, hoverSpeed_;
        bool hovered_ = false;
        float hoverProgress_ = 0.0f;
        std::wstring label_;
        float size_ = DefaultSize;
        bool rowHighlight_ = false;
        bool accentBar_ = true;
        D2D1_COLOR_F accentColor_, borderColor_, labelColor_, hoverColor_, highlightColor_;
        D2D1_RECT_F circleRect_ = D2D1::RectF(0, 0, 0, 0);
        RadioGroup* group_ = nullptr;
        ComPtr<ID2D1SolidColorBrush> brush_, labelBrush_, hoverBrush_, highlightBrush_;
    };

    // ============================================================================
    // RadioGroup：单选组的"组"容器。纵向/横向堆叠；默认组内互斥；
    //   可 SetMutualExclusion(false) 并用 SelectionChanging/SelectionChanged 处理特殊互斥关系。
    //   组整体键盘导航：纵向 ↑/↓，横向 ←/→。
    // ============================================================================
    class RadioGroup : public LayoutHost {
    public:
        enum class Orientation { Vertical, Horizontal };
        inline static float DefaultItemSpacing = 6.0f;
        inline static bool  DefaultMutualExclusion = true;

        ZSignal<int> SelectionChanged;                                  // 选中项索引变化
        std::function<bool(int newIndex, int oldIndex)> SelectionChanging;   // 返回 false 取消本次选择

        RadioGroup() { BuildStack(Orientation::Vertical); }

        void SetOrientation(Orientation o) { if (o == orientation_) return; RebuildStack(o); }
        Orientation GetOrientation() const { return orientation_; }
        void SetItemSpacing(float s) { spacing_ = max(0.0f, s); RebuildStack(orientation_); }

        void SetMutualExclusion(bool on) { mutualExclusion_ = on; }
        bool GetMutualExclusion() const { return mutualExclusion_; }

        int AddItem(const std::wstring& text) {
            return AddButtonSelected(std::make_shared<RadioButton>(text), false);
        }
        int AddItemSelected(const std::wstring& text, bool selected) {
            return AddButtonSelected(std::make_shared<RadioButton>(text), selected);
        }
        int AddButton(std::shared_ptr<RadioButton> rb) { return AddButtonSelected(std::move(rb), false); }
        int AddButtonSelected(std::shared_ptr<RadioButton> rb, bool selected) {
            if (!rb) return -1;
            rb->SetGroup(this);
            rb->SetRowHighlight(true);   // 选中整行浅蓝
            buttons_.push_back(rb);
            StackAddChild(rb);
            int idx = (int)buttons_.size() - 1;
            if (selected || selectedIndex_ < 0) SelectOnly(rb.get());
            return idx;
        }
        int GetItemCount() const { return (int)buttons_.size(); }
        std::shared_ptr<RadioButton> GetButton(int index) const {
            return (index >= 0 && index < (int)buttons_.size()) ? buttons_[index] : nullptr;
        }
        void SetSelectedIndex(int index) { if (index >= 0 && index < (int)buttons_.size()) SelectOnly(buttons_[index].get()); }
        int GetSelectedIndex() const { return selectedIndex_; }

        // 组整体键盘导航（由 RadioButton 的 OnKeyDown 转发过来）；自动跳过禁用项
        void NavigateKey(WPARAM key) {
            int n = (int)buttons_.size();
            if (n == 0) return;
            int dir = 0;
            if (orientation_ == Orientation::Vertical) { if (key == VK_UP) dir = -1; else if (key == VK_DOWN) dir = +1; }
            else { if (key == VK_LEFT) dir = -1; else if (key == VK_RIGHT) dir = +1; }
            if (dir == 0) return;
            int cur = (selectedIndex_ < 0) ? 0 : selectedIndex_;
            for (int step = 1; step <= n; ++step) {
                int idx = (((cur + dir * step) % n) + n) % n;
                if (buttons_[idx]->IsEffectivelyEnabled()) { SelectOnly(buttons_[idx].get()); return; }
            }
        }

        // 只选中 b（RadioButton 勾选时回调这里）
        void SelectOnly(RadioButton* b) {
            int idx = -1;
            for (int i = 0; i < (int)buttons_.size(); ++i) if (buttons_[i].get() == b) { idx = i; break; }
            if (idx < 0) return;
            if (SelectionChanging && !SelectionChanging(idx, selectedIndex_)) return;   // 用户否决
            if (mutualExclusion_) for (int i = 0; i < (int)buttons_.size(); ++i) buttons_[i]->SetChecked(i == idx);
            else buttons_[idx]->SetChecked(true);
            bool changed = (idx != selectedIndex_);
            selectedIndex_ = idx;
            if (changed) SelectionChanged(idx);
        }

        // ---- UIElement / 容器 ----
        Size MeasureOverride(const Size& availableSize) override {
            if (!layout_) return Size(width_ > 0.0f ? width_ : 0.0f, height_ > 0.0f ? height_ : 0.0f);
            const Size child = layout_->Measure(Size(
                width_ > 0.0f ? width_ : availableSize.width,
                height_ > 0.0f ? height_ : availableSize.height));
            return Size(width_ > 0.0f ? width_ : child.width,
                        height_ > 0.0f ? height_ : child.height);
        }
        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            if (layout_) layout_->Arrange(finalRect);
        }
        void Draw(ID2D1RenderTarget*) override {}   // 自身无视觉内容，子元素由合成通道递归绘制
        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            if (layout_) { if (UIElement* h = layout_->HitTest(x, y)) return h; }
            return this;
        }
        void UpdateAnimation(float dt) override { if (layout_) layout_->TickAnimation(dt); }
        bool HasActiveAnimation() const override {
            return layout_ && layout_->IsAnimationTickEligible() && layout_->HasActiveAnimation();
        }
        bool UseCache() const override { return false; }

    private:
        void BuildStack(Orientation o) {
            orientation_ = o;
            std::shared_ptr<UIElement> stack;
            if (o == Orientation::Vertical) { auto c = std::make_shared<ColumnBox>(); c->SetSpacing(spacing_); stack = c; }
            else { auto r = std::make_shared<RowBox>(); r->SetSpacing(spacing_); stack = r; }
            layout_ = stack;   // LayoutHost::layout_
            layout_->SetParent(this);
            MarkChildrenDirty();
            InvalidateLayout();
            RequestRepaint();
        }
        void RebuildStack(Orientation o) {
            BuildStack(o);
            for (auto& b : buttons_) StackAddChild(b);
        }
        void StackAddChild(std::shared_ptr<UIElement> child) {
            if (!layout_ || !child) return;
            if (auto c = std::dynamic_pointer_cast<ColumnBox>(layout_)) c->AddChild(child);
            else if (auto r = std::dynamic_pointer_cast<RowBox>(layout_)) r->AddChild(child);
        }

        Orientation orientation_ = Orientation::Vertical;
        float spacing_ = DefaultItemSpacing;
        bool mutualExclusion_ = DefaultMutualExclusion;
        std::vector<std::shared_ptr<RadioButton>> buttons_;
        int selectedIndex_ = -1;
    };

    inline void RadioButton::NotifyGroup() { if (group_) group_->SelectOnly(this); }
    inline void RadioButton::NotifyGroupKey(WPARAM key) { if (group_) group_->NavigateKey(key); }


} // namespace ZufyUI
