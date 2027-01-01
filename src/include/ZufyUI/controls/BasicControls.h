#pragma once
#include "ZufyUI/controls/WidgetBase.h"
#include "ZufyUI/platform/DragDrop.h"

namespace ZufyUI {

    class Label : public UIElement {
    public:
        enum class RichTextClip { None, Clip, Ellipsis };
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Text; }
        std::wstring DefaultAccessibleName() const override { return text_; }
        std::wstring_view GetStyleControlType() const override { return L"Label"; }
        bool HoverPaintRequiresProvider() const override { return true; }
        enum class TextOverflow {
            Wrap,      // 自动换行
            Ellipsis   // 单行，超出显示省略号
        };

        enum class HAlign { Left, Center, Right };
        enum class VAlign { Top, Center, Bottom };

        inline static Color DefaultTextColor = Color::FromArgb(255, 0, 0, 0);
        inline static TextOverflow DefaultOverflow = TextOverflow::Ellipsis;
        inline static HAlign DefaultHAlign = HAlign::Left;
        inline static VAlign DefaultVAlign = VAlign::Center;   // 默认垂直居中
        inline static float DefaultHorizontalStretchWeight = 0.0f;
        inline static float DefaultVerticalStretchWeight = 0.0f;
        inline static Color DefaultDisabledColor = Color::FromArgb(255, 150, 150, 150);
        inline static FontSpec DefaultFontSpec = []() {
            FontSpec s;
            s.size = 16.0f;
            return s;
            }();

        Label(const std::wstring& text = L"") : text_(text), textColor_(DefaultTextColor),
            overflow_(DefaultOverflow), hAlign_(DefaultHAlign), vAlign_(DefaultVAlign) {}
        ~Label() override {
            for (auto& child : children_)
                if (child && child->GetParent() == this) child->SetParent(nullptr);
        }

        ZSignal<const std::wstring&> TextChanged;   // SetText / SetTextFast 内容变化时触发
        void SetText(const std::wstring& text) {
            bool changed = (text_ != text);
            text_ = text;
            if (!richRuns_.empty()) richRuns_.clear();
            if (changed) InvalidateCache();
            InvalidateLayout();
            RequestRepaint();
            if (changed) TextChanged(text_);
        }
        // 虚拟列表 / 元素池"重绑"专用：只置自身布局脏（不冒泡到根），且不 RequestRepaint（重绘由容器驱动）。
        void SetTextFast(const std::wstring& text) {
            bool changed = (text_ != text);
            text_ = text;
            if (!richRuns_.empty()) richRuns_.clear();
            InvalidateLayoutSelf();
            if (changed) TextChanged(text_);
        }
        std::wstring GetText() const { return text_; }
        void SetRichText(const std::vector<LabelRun>& runs) {
            richRuns_ = runs;
            std::wstring text;
            for (auto& r : richRuns_) text += r.text;
            bool changed = (text_ != text);
            text_ = std::move(text);
            InvalidateLayout();
            RequestRepaint();
            if (changed) TextChanged(text_);
        }
        void ClearRichText() {
            if (richRuns_.empty()) return;
            richRuns_.clear();
            InvalidateLayout();
            RequestRepaint();
        }
        bool HasRichText() const { return !richRuns_.empty(); }
        const std::vector<LabelRun>& GetRichText() const { return richRuns_; }
        void SetRichTextClip(RichTextClip mode) {
            if (richClip_ == mode) return;
            richClip_ = mode;
            RequestRepaint();
        }
        RichTextClip GetRichTextClip() const { return richClip_; }
        // 拖源模式：按住并拖动 → 发起 OLE 拖出（用于把图片标签 / 任意标签拖出去）
        void SetDragSource(std::function<void(DragDataBuilder&)> fn, DWORD allowed = DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK) { dragSource_ = std::move(fn); dragAllowed_ = allowed; }
        void OnMouseDown(float x, float y) override { if (dragSource_) { dragArm_ = true; dragMoved_ = false; dragStartX_ = x; dragStartY_ = y; } }
        void OnMouseMove(float x, float y) override {
            if (dragArm_ && !dragMoved_ && (fabs(x - dragStartX_) + fabs(y - dragStartY_) > 4.0f)) {
                auto life = lifetime_;
                auto build = dragSource_;
                Window* w = GetWindow();
                dragArm_ = false;
                dragMoved_ = true;
                RequestRepaint();
                if (!build) return;
                DragDataBuilder b;
                build(b);
                if (life->alive.load(std::memory_order_acquire) && w && GetWindow() == w)
                    w->BeginDrag(b, dragAllowed_, this);
            }
        }
        void OnMouseUp(float, float) override { dragArm_ = false; }
        void OnPointerCancel() override { dragArm_ = false; dragMoved_ = false; OnMouseLeave(); }
        std::function<void(DragDataBuilder&)> dragSource_;
        DWORD dragAllowed_ = DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK;
        bool dragArm_ = false, dragMoved_ = false;
        float dragStartX_ = 0, dragStartY_ = 0;
        void SetTextColor(Color color) { MarkUserColor();
            if (textColor_.r == color.r && textColor_.g == color.g &&
                textColor_.b == color.b && textColor_.a == color.a) return;   // 颜色未变短路（池化每帧调用不重建刷子）
            textColor_ = color; textBrush_.Reset(); RequestRepaint();
        }
        Color GetTextColor() const { return textColor_; }
        void SetTextOverflow(TextOverflow mode) { overflow_ = mode; InvalidateLayout(); RequestRepaint(); }
        TextOverflow GetTextOverflow() const { return overflow_; }
        // 悬停时：若文本被省略（Ellipsis 且放不下），自动用完整文本当 tooltip；用户设过的 tooltip 优先
        std::wstring GetToolTip() const override {
            std::wstring custom = UIElement::GetToolTip();
            if (!custom.empty()) return custom;
            return truncated_ ? text_ : std::wstring();
        }
        void SetAlignment(HAlign hAlign, VAlign vAlign) {
            if (hAlign_ == hAlign && vAlign_ == vAlign) return;   // 未变短路（表格/树每帧调用不再触发布局）
            hAlign_ = hAlign;
            vAlign_ = vAlign;
            InvalidateLayout();
            RequestRepaint();
        }
        HAlign GetHorizontalAlignment() const { return hAlign_; }
        VAlign GetVerticalAlignment() const { return vAlign_; }
        void SetPadding(const Thickness& p) {
            if (padding_.left == p.left && padding_.top == p.top &&
                padding_.right == p.right && padding_.bottom == p.bottom) return;   // 未变短路
            padding_ = p; InvalidateLayout(); RequestRepaint();
        }
        // 背景色（a=0 表示不画）+ 圆角半径
        void SetBackgroundColor(Color c) { MarkUserColor(); bgColor_ = c; bgBrush_.Reset(); RequestRepaint(); }
        Color GetBackgroundColor() const { return bgColor_; }
        void SetBackgroundCornerRadius(float r) { bgCornerRadius_ = r; RequestRepaint(); }
        float GetBackgroundCornerRadius() const { return bgCornerRadius_; }
        void SetPadding(float all) { padding_ = Thickness(all, all, all, all); InvalidateLayout(); RequestRepaint(); }
        Thickness GetPadding() const { return padding_; }
        void SetLineSpacing(float spacing) { lineSpacing_ = spacing; InvalidateLayout(); RequestRepaint(); }
        float GetLineSpacing() const { return lineSpacing_; }
        void SetMaxLines(int n) { maxLines_ = n; InvalidateLayout(); RequestRepaint(); }
        int GetMaxLines() const { return maxLines_; }
        Size GetDesiredSize() { return Measure(Size(FLT_MAX, FLT_MAX)); }

        // ---------------- 图标 / 图片 ----------------
        void SetImage(std::shared_ptr<Image> image) { image_ = std::move(image); InvalidateLayout(); RequestRepaint(); }
        std::shared_ptr<Image> GetImage() const { return image_; }
        // 图片自适应标签可见区：等比缩放至完整可见、居中；不参与固有尺寸（需给标签尺寸/填充）
        void SetImageFit(bool on) { if (imageFit_ != on) { imageFit_ = on; InvalidateLayout(); RequestRepaint(); } }
        bool IsImageFit() const { return imageFit_; }
        void SetIconSize(float w, float h) { iconSize_ = Size(w, h); InvalidateLayout(); RequestRepaint(); }
        Size GetIconSize() const { return iconSize_; }
        void SetIconSpacing(float s) { iconSpacing_ = max(0.0f, s); InvalidateLayout(); RequestRepaint(); }
        float GetIconSpacing() const { return iconSpacing_; }

        // 字体字形图标（前置）：与图片图标共用同一槽位（若同时设了图片则图片优先）。
        // size<=0 表示跟随本标签字号。图标颜色默认取文字色。
        void SetIcon(Icon icon, float size = 0.0f) {
            if (glyphIcon_ != icon || glyphIconSize_ != size) {
                glyphIcon_ = icon; glyphIconSize_ = size;
                InvalidateLayout(); RequestRepaint();
            }
        }
        Icon GetIcon() const { return glyphIcon_; }
        void SetIconColor(Color c) {
            if (glyphIconColor_.r == c.r && glyphIconColor_.g == c.g &&
                glyphIconColor_.b == c.b && glyphIconColor_.a == c.a) return;
            glyphIconColor_ = c; RequestRepaint();
        }
        Color GetIconColor() const { return glyphIconColor_; }

        // ---------------- 嵌套子控件（内联横排：图标 + 文本 + 子控件） ----------------
        void AddChild(std::shared_ptr<UIElement> child) {
            if (!CanAdoptChild(child.get())) return;
            child->SetParent(this);
            children_.push_back(std::move(child));
            InvalidateLayout(); RequestRepaint();
        }
        void ClearChildren() {
            for (auto& c : children_) if (c) { c->SetParent(nullptr); }
            children_.clear();
            childrenView_.clear();   // 立即清视图缓冲（同 ColumnBox/RowBox），避免 GetChildren() 返回已释放指针
            MarkChildrenDirty();   // 移除子元素：本地标记（SetParent(nullptr) 不会标到旧父）
            InvalidateLayout(); RequestRepaint();
        }
        size_t GetChildCount() const { return children_.size(); }

        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            for (auto& c : children_) if (c) childrenView_.push_back(c.get());
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
        void UpdateAnimation(float deltaTime) override {
            UIElement::UpdateAnimation(deltaTime);
            for (auto& child : children_) if (child) child->TickAnimation(deltaTime);
        }
        bool HasActiveAnimation() const override {
            if (UIElement::HasActiveAnimation()) return true;
            for (const auto& child : children_)
                if (child && child->IsAnimationTickEligible() && child->HasActiveAnimation()) return true;
            return false;
        }
        void AttachWindowRecursive(Window* w) override {
            windowId_ = WindowIdOf(w);
            for (auto& c : children_) if (c) c->AttachWindowRecursive(w);
        }

        static void SetDefaultTextColor(Color color) { DefaultTextColor = color; }
        static void SetDefaultFontSize(float size) { Label::DefaultFontSpec.size = size; }
        static void SetDefaultOverflow(TextOverflow mode) { DefaultOverflow = mode; }
        static void SetDefaultAlignment(HAlign hAlign, VAlign vAlign) { DefaultHAlign = hAlign; DefaultVAlign = vAlign; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        std::optional<FontSpec> GetTypeDefaultFont() const override {
            return Label::DefaultFontSpec;
        }

        FontSpec GetEffectiveFontSpec() const override {
            if (HasFontOverride()) return UIElement::GetEffectiveFontSpec();
            if (parent_ && (parent_->HasFontOverride() || parent_->GetTypeDefaultFont().has_value()))
                return parent_->GetEffectiveFontSpec();
            return UIElement::GetEffectiveFontSpec();
        }

        Size MeasureOverride(const Size& availableSize) override {
            float padW = padding_.left + padding_.right;
            float padH = padding_.top + padding_.bottom;
            // 显式宽度就是文本的换行宽度。不能只看 availableSize：Row/Column 的交叉轴
            // 可能传 FLT_MAX，而 Label 自己 SetWidth(300) 时仍必须按 300 折行。
            const float layoutW = width_ > 0.0f ? width_ : availableSize.width;

            // 图标尺寸（图片优先；否则用字体字形图标）
            float iw = 0, ih = 0;
            if (image_ && !image_->IsNull()) {
                if (!imageFit_) {
                    iw = iconSize_.width > 0 ? iconSize_.width : (float)image_->Width();
                    ih = iconSize_.height > 0 ? iconSize_.height : (float)image_->Height();
                }
            }
            else if (glyphIcon_ != Icon::None) {
                float fsz = GlyphSize();
                std::wstring glyph = IconGlyph(glyphIcon_);
                IDWriteTextFormat* ifmt = GetGlyphFormat(fsz);
                if (!glyph.empty() && ifmt) {
                    auto gl = FontManager::Instance().GetStyledLayout(glyph, ifmt, 10000.0f, 10000.0f, true, 0, 0, 0.0f, 0);
                    if (gl) { DWRITE_TEXT_METRICS m{}; gl->GetMetrics(&m); iw = m.width; ih = m.height; }
                }
                if (iw <= 0.0f) { iw = fsz; ih = fsz; }
            }

            // 文本尺寸
            float textW = 0, textH = 0;
            if (!richRuns_.empty()) {
                for (auto& run : richRuns_) {
                    if (run.text.empty()) continue;
                    FontSpec spec = run.font ? *run.font : GetEffectiveFontSpec();
                    IDWriteTextFormat* rfmt = FontManager::Instance().GetFormat(spec);
                    if (!rfmt) continue;
                    auto layout = FontManager::Instance().GetStyledLayout(
                        run.text, rfmt, 10000.0f, 10000.0f, true, (int)hAlign_, (int)vAlign_, 0.0f, 0);
                    if (!layout) continue;
                    DWRITE_TEXT_METRICS metrics{};
                    layout->GetMetrics(&metrics);
                    textW += metrics.width;
                    textH = max(textH, metrics.height);
                }
            }
            else if (!text_.empty()) {
                IDWriteFactory* factory = FontManager::Instance().GetFactory();
                IDWriteTextFormat* fmt = GetFontFormat();
                if (factory && fmt) {
                    if (overflow_ == TextOverflow::Wrap && layoutW != FLT_MAX && layoutW > 0) {
                        float childrenW = 0.0f;   // 换行宽度也要扣掉内联子控件（否则文本挤到子控件下面/溢出）
                        for (auto& c : children_) { if (c) childrenW += c->Measure(Size(FLT_MAX, FLT_MAX)).width; }
                        if (!children_.empty()) childrenW += iconSpacing_ * (float)children_.size();
                        float availW = max(0.0f, layoutW - padW - (iw > 0 ? iw + iconSpacing_ : 0.0f) - childrenW);
                        // 走全局布局缓存（wrap）；测量只取 metrics，装饰保持旧行为（不加行距/多行）
                        ComPtr<IDWriteTextLayout> tempLayout = FontManager::Instance().GetStyledLayout(
                            text_, fmt, availW, 10000.0f, false, (int)hAlign_, (int)vAlign_, 0.0f, 0);
                        if (tempLayout) {
                            DWRITE_TEXT_METRICS metrics;
                            tempLayout->GetMetrics(&metrics);
                            textW = min(availW, metrics.width);
                            textH = metrics.height;
                        }
                    }
                    else {
                        // 走全局布局缓存（no-wrap）
                        ComPtr<IDWriteTextLayout> layout = FontManager::Instance().GetStyledLayout(
                            text_, fmt, 10000.0f, 10000.0f, true, (int)hAlign_, (int)vAlign_, 0.0f, 0);
                        if (layout) {
                            DWRITE_TEXT_METRICS metrics;
                            layout->GetMetrics(&metrics);
                            textW = metrics.width;
                            textH = metrics.height;
                        }
                    }
                }
            }

            // 子控件尺寸
            float cw = 0, ch = 0;
            childSizes_.clear();
            for (auto& c : children_) {
                if (!c) { childSizes_.push_back(Size(0, 0)); continue; }
                Size s = c->Measure(Size(FLT_MAX, FLT_MAX));
                childSizes_.push_back(s);
                cw += s.width;
                ch = max(ch, s.height);
            }
            if (!children_.empty()) cw += iconSpacing_ * (float)children_.size();

            float gapIconText = (iw > 0 && textW > 0) ? iconSpacing_ : 0.0f;
            float gapTextChild = (textW <= 0 && iw > 0 && cw > 0) ? iconSpacing_ : 0.0f;   // 文本+子控件时，text→首个子的间距已含在 cw 的“每子前间距”里，勿再算一次

            measuredIconW_ = iw; measuredIconH_ = ih;
            measuredTextW_ = textW; measuredTextH_ = textH;

            Size out(padW + iw + gapIconText + textW + gapTextChild + cw,
                     padH + max(max(ih, textH), ch));
            if (width_ > 0.0f) out.width = width_;
            if (height_ > 0.0f) out.height = height_;
            return out;
        }

        float MeasureHeightForWidth(float width) override {
            if (text_.empty() || !richRuns_.empty() || overflow_ != TextOverflow::Wrap)
                return UIElement::MeasureHeightForWidth(width);
            const float layoutW = width_ > 0.0f ? width_ : width;
            const float padW = padding_.left + padding_.right;
            const float padH = padding_.top + padding_.bottom;
            float childrenW = 0.0f, childrenH = 0.0f;
            for (const auto& c : children_) {
                if (!c) continue;
                childrenW += c->GetDesiredSize().width;
                childrenH = max(childrenH, c->GetDesiredSize().height);
            }
            if (!children_.empty()) childrenW += iconSpacing_ * (float)children_.size();
            const float iconW = measuredIconW_;
            const float iconH = measuredIconH_;
            const float otherW = iconW + ((iconW > 0.0f) ? iconSpacing_ : 0.0f) + childrenW;
            const float availW = max(0.0f, layoutW - padW - otherW);
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = GetFontFormat();
            if (!factory || !fmt || availW <= 0.0f) return padH + max(iconH, childrenH);
            auto layout = FontManager::Instance().GetStyledLayout(
                text_, fmt, availW, 10000.0f, false, (int)hAlign_, (int)vAlign_, 0.0f, maxLines_);
            if (!layout) return UIElement::MeasureHeightForWidth(width);
            DWRITE_TEXT_METRICS metrics{};
            layout->GetMetrics(&metrics);
            return padH + max(max(iconH, metrics.height), childrenH);
        }

        void DrawAsIcon(ID2D1RenderTarget* rt, const Rect& r) override {
            if (!rt || !visible_) return;
            Measure(Size(max(1.0f, r.width), max(1.0f, r.height)));
            Arrange(r);
            Draw(rt);
        }
        void SetIconTint(Color c) override {
            SetTextColor(c);
            SetIconColor(c);
        }
        void SetIconOpacity(float opacity) override {
            float v = clamp(opacity, 0.0f, 1.0f);
            if (iconOpacity_ == v) return;
            iconOpacity_ = v;
            RequestRepaint();
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            const float padW = padding_.left + padding_.right;
            const float availW = max(0.0f, finalRect.width - padW);
            const float iconW = measuredIconW_;
            const bool hasChildren = !children_.empty();

            float childrenW = 0.0f;
            for (auto& s : childSizes_) childrenW += s.width;
            if (hasChildren) childrenW += iconSpacing_ * (float)children_.size();

            // 非文本内容宽度（图标 + 子控件 + 它们与文本之间的间隔）
            const float otherW = iconW
                + ((iconW > 0.0f && (measuredTextW_ > 0.0f || hasChildren)) ? iconSpacing_ : 0.0f)
                + childrenW;
            const float textAvail = max(0.0f, availW - otherW);

            // 文本实际宽度 / 交给文本布局的盒宽
            float textW = 0.0f, textBoxW = 0.0f;
            if (measuredTextW_ > 0.0f) {
                textW = min(measuredTextW_, textAvail);
                textBoxW = (overflow_ == TextOverflow::Wrap) ? textAvail : textW;
            }
            truncated_ = (overflow_ == TextOverflow::Ellipsis) && (measuredTextW_ > textAvail + 0.5f);

            // 把「图标 + 文本 + 子控件」当作一个整体做水平对齐（这样按钮里图标会和居中文字贴在一起）
            const float contentW = otherW + textW;
            float startX = finalRect.x + padding_.left;
            if (hAlign_ == HAlign::Center) startX += max(0.0f, (availW - contentW) * 0.5f);
            else if (hAlign_ == HAlign::Right) startX += max(0.0f, availW - contentW);

            float x = startX;
            const float cy = finalRect.y + finalRect.height * 0.5f;
            iconRect_ = D2D1::RectF(0, 0, 0, 0);
            if (imageFit_ && image_ && !image_->IsNull()) {
                // 图片自适应：占满标签内容区（等比缩放居中，见 Draw）
                iconRect_ = D2D1::RectF(finalRect.x + padding_.left, finalRect.y + padding_.top,
                    finalRect.x + finalRect.width - padding_.right, finalRect.y + finalRect.height - padding_.bottom);
                if (iconRect_.right < iconRect_.left + 1.0f) iconRect_.right = iconRect_.left + 1.0f;
                if (iconRect_.bottom < iconRect_.top + 1.0f) iconRect_.bottom = iconRect_.top + 1.0f;
            }
            else if (iconW > 0.0f) {
                float iy = cy - measuredIconH_ * 0.5f;
                iconRect_ = D2D1::RectF(x, iy, x + iconW, iy + measuredIconH_);
                x += iconW;
                if (measuredTextW_ > 0.0f || hasChildren) x += iconSpacing_;
            }
            textLeft_ = x;
            textBoxW_ = textBoxW;
            x += textW;
            for (size_t i = 0; i < children_.size(); ++i) {
                auto& c = children_[i];
                if (!c) continue;
                x += iconSpacing_;
                Size s = (i < childSizes_.size()) ? childSizes_[i] : Size(0, 0);
                c->Arrange(Rect(x, cy - s.height * 0.5f, s.width, s.height));
                x += s.width;
            }
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;

            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(bgColor_);
            defaults.values[StyleTokens::BorderColor] = Color(0, 0, 0, 0);
            defaults.values[StyleTokens::BorderWidth] = 0.0f;
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(bgCornerRadius_);
            defaults.values[StyleTokens::TextColor] = textColor_;
            defaults.values[StyleTokens::TextColorDisabled] = DefaultDisabledColor;
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            const StyleCorners corners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(bgCornerRadius_));
            const float opacity = clamp(style.GetFloat(StyleTokens::Opacity, 1.0f), 0.0f, 1.0f);
            PaintStyleFill(rt, arrangedRect_, corners,
                style.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(bgColor_)), opacity);
            StrokeStyleBorder(rt, arrangedRect_, corners,
                style.GetColor(StyleTokens::BorderColor, Color(0, 0, 0, 0)),
                style.GetFloat(StyleTokens::BorderWidth, 0.0f), opacity);
            const Color effectiveText = IsEffectivelyEnabled()
                ? style.GetColor(StyleTokens::TextColor, textColor_)
                : style.GetColor(StyleTokens::TextColorDisabled,
                    DefaultDisabledColor);

            // 图标（可与文字/子控件共存；即使没有文字也绘制）
            if (image_ && !image_->IsNull() && iconRect_.right > iconRect_.left) {
                Image::DrawOptions o;
                o.opacity = iconOpacity_ * opacity;
                if (imageFit_) {
                    // 等比缩放到完整可见、居中（contain）
                    float cw = iconRect_.right - iconRect_.left, ch = iconRect_.bottom - iconRect_.top;
                    float iw = (float)image_->Width(), ih = (float)image_->Height();
                    if (iw > 0 && ih > 0) {
                        float s = min(cw / iw, ch / ih);
                        float dw = iw * s, dh = ih * s;
                        float dx = iconRect_.left + (cw - dw) * 0.5f, dy = iconRect_.top + (ch - dh) * 0.5f;
                        image_->Draw(rt, D2D1::RectF(dx, dy, dx + dw, dy + dh), o);
                    }
                }
                else image_->Draw(rt, iconRect_, o);
            }
            else if (rt && glyphIcon_ != Icon::None && iconRect_.right > iconRect_.left) {
                // 字体字形图标：居中画进图标槽（颜色默认取文字色）
                float fsz = GlyphSize();
                std::wstring glyph = IconGlyph(glyphIcon_);
                IDWriteTextFormat* ifmt = GetGlyphFormat(fsz);
                if (!glyph.empty() && ifmt) {
                    float gw = iconRect_.right - iconRect_.left;
                    float gh = iconRect_.bottom - iconRect_.top;
                    auto gl = FontManager::Instance().GetStyledLayout(glyph, ifmt, gw, gh, true, 1, 1, 0.0f, 0);
                    if (gl) {
                        Color ic = (glyphIconColor_.a > 0.0f) ? glyphIconColor_ : effectiveText;
                        ic.a *= iconOpacity_ * opacity;
                        if (!glyphBrush_) rt->CreateSolidColorBrush(ic.ToD2D(), glyphBrush_.GetAddressOf());
                        else glyphBrush_->SetColor(ic.ToD2D());
                        if (glyphBrush_) rt->DrawTextLayout(D2D1::Point2F(Snap(iconRect_.left), Snap(iconRect_.top)), gl.Get(), glyphBrush_.Get());
                    }
                }
            }
            if (!richRuns_.empty()) {
                const float left = (textLeft_ > 0.0f) ? textLeft_ : (arrangedRect_.x + padding_.left);
                const float top = arrangedRect_.y + padding_.top;
                const float boxH = arrangedRect_.height - padding_.top - padding_.bottom;
                float maxH = 0.0f;
                for (auto& run : richRuns_) {
                    if (run.text.empty()) continue;
                    FontSpec spec = run.font ? *run.font : GetEffectiveFontSpec();
                    IDWriteTextFormat* rfmt = FontManager::Instance().GetFormat(spec);
                    if (!rfmt) continue;
                    auto rl = FontManager::Instance().GetStyledLayout(
                        run.text, rfmt, 10000.0f, 10000.0f, true, (int)hAlign_, (int)vAlign_, 0.0f, 0);
                    if (!rl) continue;
                    DWRITE_TEXT_METRICS m{};
                    rl->GetMetrics(&m);
                    maxH = max(maxH, m.height);
                }
                float x = left;
                const float richH = max(1.0f, boxH);
                const float right = arrangedRect_.x + arrangedRect_.width - padding_.right;
                const bool clipRich = richClip_ != RichTextClip::None;
                D2D1_RECT_F richClip = arrangedRect_.ToD2D();
                if (clipRich) rt->PushAxisAlignedClip(richClip, D2D1_ANTIALIAS_MODE_ALIASED);
                for (auto& run : richRuns_) {
                    if (run.text.empty()) continue;
                    FontSpec spec = run.font ? *run.font : GetEffectiveFontSpec();
                    IDWriteTextFormat* rfmt = FontManager::Instance().GetFormat(spec);
                    if (!rfmt) continue;
                    auto rl = FontManager::Instance().GetStyledLayout(
                        run.text, rfmt, 10000.0f, richH, true, (int)HAlign::Left, (int)VAlign::Top, 0.0f, 0);
                    if (!rl) continue;
                    DWRITE_TEXT_METRICS m{};
                    rl->GetMetrics(&m);
                    float y = top;
                    if (vAlign_ == VAlign::Center) y += max(0.0f, (boxH - m.height) * 0.5f);
                    else if (vAlign_ == VAlign::Bottom) y += max(0.0f, boxH - m.height);
                    if (richClip_ == RichTextClip::Ellipsis && m.width > 0.0f && x + m.width > right) {
                        auto ell = FontManager::Instance().GetStyledLayout(
                            L"...", rfmt, 10000.0f, richH, true, (int)HAlign::Left, (int)VAlign::Top, 0.0f, 0);
                        DWRITE_TEXT_METRICS em{};
                        if (ell) ell->GetMetrics(&em);
                        Color c = IsEffectivelyEnabled()
                            ? (run.color.a > 0.0f ? run.color : effectiveText)
                            : effectiveText;
                        c.a *= opacity;
                        if (!textBrush_) rt->CreateSolidColorBrush(c.ToD2D(), textBrush_.GetAddressOf());
                        else textBrush_->SetColor(c.ToD2D());
                        if (ell && textBrush_)
                            rt->DrawTextLayout(D2D1::Point2F(Snap(max(left, right - em.width)), Snap(y)), ell.Get(), textBrush_.Get());
                        break;
                    }
                    Color c = IsEffectivelyEnabled()
                        ? (run.color.a > 0.0f ? run.color : effectiveText)
                        : effectiveText;
                    c.a *= opacity;
                    if (!textBrush_) rt->CreateSolidColorBrush(c.ToD2D(), textBrush_.GetAddressOf());
                    else textBrush_->SetColor(c.ToD2D());
                    if (textBrush_) {
                        rt->DrawTextLayout(D2D1::Point2F(Snap(x), Snap(y)), rl.Get(), textBrush_.Get());
                        if (run.underline) {
                            float uy = y + m.height - 1.0f;
                            rt->DrawLine(D2D1::Point2F(Snap(x), Snap(uy)), D2D1::Point2F(Snap(x + m.width), Snap(uy)), textBrush_.Get(), 1.0f);
                        }
                    }
                    x += m.width;
                }
                if (clipRich) rt->PopAxisAlignedClip();
                return;
            }
            if (text_.empty()) return;

            IDWriteTextFormat* fmt = GetFontFormat();
            if (!fmt) return;
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            if (!factory) return;

            D2D1_RECT_F rect = arrangedRect_.ToD2D();
            rect.top = arrangedRect_.y + padding_.top;
            rect.bottom = arrangedRect_.y + arrangedRect_.height - padding_.bottom;
            rect.left = (textLeft_ > 0.0f) ? textLeft_ : (arrangedRect_.x + padding_.left);
            rect.right = arrangedRect_.x + arrangedRect_.width - padding_.right;
            // 有图标/子控件时，文本盒按"实际文本宽度"收窄，让文字紧贴图标（整体对齐已在 Arrange 里算好）
            if (textBoxW_ > 0.0f && rect.left + textBoxW_ < rect.right) rect.right = rect.left + textBoxW_;
            if (rect.right < rect.left) rect.right = rect.left;
            if (rect.bottom < rect.top) rect.bottom = rect.top;
            FontManager& fm = FontManager::Instance();
            const float boxW = rect.right - rect.left;
            const float boxH = rect.bottom - rect.top;
            const int ha = (int)hAlign_, va = (int)vAlign_;
            ComPtr<IDWriteTextLayout> layout = nullptr;

            if (overflow_ == TextOverflow::Ellipsis) {
                // ① 命中“显示布局”缓存 → 跳过整段截断计算（key 含文本/尺寸/对齐/行距/多行）
                layout = fm.GetStyledDisplayLayout(text_, fmt, boxW, boxH, true, ha, va, lineSpacing_, maxLines_);
                if (!layout) {
                    // ② 未命中：先量自然宽度判断是否需要截断，再二分找最长可显示前缀
                    std::wstring displayText = text_;
                    ComPtr<IDWriteTextLayout> measureLayout = fm.GetStyledLayout(
                        text_, fmt, boxW, boxH, true, ha, va, 0.0f, 0);   // 只判宽：不加行距/多行装饰
                    if (measureLayout) {
                        DWRITE_TEXT_METRICS metrics;
                        measureLayout->GetMetrics(&metrics);
                        if (metrics.width > boxW + 0.5f && displayText.length() > 3) {
                            const std::wstring suffix = L"...";
                            int len = (int)displayText.length();
                            int lo = 0, hi = len - 1, best = -1;
                            while (lo <= hi) {                       // 二分（与 DrawTextWithEllipsis 对齐）
                                int mid = (lo + hi) / 2;
                                std::wstring test;
                                test.reserve((size_t)mid + suffix.size());
                                test.assign(displayText, 0, mid);
                                test += suffix;
                                ComPtr<IDWriteTextLayout> testLayout;   // 中间结果不入全局缓存，避免污染
                                factory->CreateTextLayout(test.c_str(), (UINT32)test.length(), fmt, boxW, boxH, &testLayout);
                                if (!testLayout) break;
                                testLayout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                                DWRITE_TEXT_METRICS tm;
                                testLayout->GetMetrics(&tm);
                                if (tm.width <= boxW + 0.5f) { best = mid; lo = mid + 1; }
                                else hi = mid - 1;
                            }
                            displayText = (best >= 0) ? (displayText.substr(0, best) + suffix) : suffix;
                        }
                    }
                    layout = fm.GetStyledLayout(displayText, fmt, boxW, boxH, true, ha, va, lineSpacing_, maxLines_);
                    if (layout) fm.CacheStyledDisplayLayout(text_, fmt, boxW, boxH, true, ha, va, lineSpacing_, maxLines_, layout.Get());
                }
            }
            else {
                layout = fm.GetStyledLayout(text_, fmt, boxW, boxH, overflow_ != TextOverflow::Wrap,
                                            ha, va, lineSpacing_, maxLines_);
            }
            if (!layout) return;

            Color plainText = effectiveText;
            plainText.a *= opacity;
            if (!textBrush_) rt->CreateSolidColorBrush(plainText.ToD2D(), textBrush_.GetAddressOf());
            else textBrush_->SetColor(plainText.ToD2D());
            rt->DrawTextLayout(D2D1::Point2F(Snap(rect.left), Snap(rect.top)), layout.Get(), textBrush_.Get());
        }

        void ReleaseDeviceResources() override {
            textBrush_.Reset();
            bgBrush_.Reset();
            glyphBrush_.Reset();
            UIElement::ReleaseDeviceResources();
        }

    private:
        // 字形图标：字号（<=0 跟随本标签字体）与取格式
        float GlyphSize() {
            if (glyphIconSize_ > 0.0f) return glyphIconSize_;
            IDWriteTextFormat* fmt = GetFontFormat();
            if (fmt) { float s = fmt->GetFontSize(); if (s > 0.0f) return s; }
            return 16.0f;
        }
        IDWriteTextFormat* GetGlyphFormat(float size) {
            FontSpec spec; spec.familyName = IconFontFamily(); spec.size = size;
            return FontManager::Instance().GetFormat(spec);
        }

        std::wstring text_;
        std::vector<LabelRun> richRuns_;
        RichTextClip richClip_ = RichTextClip::Clip;
        Color textColor_;
        TextOverflow overflow_;
        HAlign hAlign_;
        VAlign vAlign_;
        Thickness padding_;
        Color bgColor_ = Color(0.0f, 0.0f, 0.0f, 0.0f);
        float bgCornerRadius_ = 0.0f;
        ComPtr<ID2D1SolidColorBrush> bgBrush_;
        float lineSpacing_ = 0.0f;
        int maxLines_ = 0;
        ComPtr<ID2D1SolidColorBrush> textBrush_;
        // 图标 / 子控件
        std::shared_ptr<Image> image_;
        bool imageFit_ = false;                        // 图片等比缩放至标签可见区
        float iconOpacity_ = 1.0f;
        Icon  glyphIcon_ = Icon::None;                 // 字体字形图标（图片优先）
        float glyphIconSize_ = 0.0f;                   // <=0 跟随字号
        Color glyphIconColor_ = Color(0.0f, 0.0f, 0.0f, 0.0f);   // a==0 用文字色
        ComPtr<ID2D1SolidColorBrush> glyphBrush_;
        Size iconSize_{ 0, 0 };
        float iconSpacing_ = 6.0f;
        std::vector<std::shared_ptr<UIElement>> children_;
        std::vector<Size> childSizes_;
        float measuredIconW_ = 0, measuredIconH_ = 0;
        float measuredTextW_ = 0, measuredTextH_ = 0;
        float textLeft_ = 0;
        float textBoxW_ = 0;
        bool truncated_ = false;                        // Arrange 时记录：Ellipsis 且放不下 → 供 tooltip
        D2D1_RECT_F iconRect_ = D2D1::RectF(0, 0, 0, 0);
    };

    // ---------- 按钮（内部使用 Label 渲染文本） ----------
    inline void Card::SetContent(const std::wstring& title, const std::wstring& description, std::shared_ptr<UIElement> action) {
        auto col = std::make_shared<ColumnBox>();
        col->SetSpacing(6.0f);
        if (!title.empty()) {
            auto titleLabel = std::make_shared<Label>(title);
            titleLabel->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            col->AddChild(titleLabel);
        }
        if (!description.empty()) {
            auto desc = std::make_shared<Label>(description);
            desc->SetTextOverflow(Label::TextOverflow::Wrap);
            desc->SetTextColor(ThemeManager::AppTheme().Get(ThemeRole::TextSecondary));
            col->AddChild(desc);
        }
        if (action) col->AddChild(action);
        SetLayout(col);
    }

    inline void MenuItem::SetGlyphIcon(Icon icon, float size) {
        auto label = std::make_shared<Label>();
        label->SetPadding(0.0f);
        label->SetIcon(icon, size > 0.0f ? size : 18.0f);
        this->icon = std::move(label);
    }

    inline void MenuItem::SetImageIcon(std::shared_ptr<Image> image, float width, float height) {
        auto label = std::make_shared<Label>();
        label->SetPadding(0.0f);
        label->SetImage(std::move(image));
        label->SetImageFit(true);
        if (width > 0.0f || height > 0.0f)
            label->SetIconSize(width > 0.0f ? width : height, height > 0.0f ? height : width);
        this->icon = std::move(label);
    }

    class Button : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Button; }
        std::wstring DefaultAccessibleName() const override { return text_; }
        std::wstring_view GetStyleControlType() const override { return L"Button"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (isPressed_ || dropPressed_) state |= StyleState::Pressed;
            if (hover_.Value() > 0.001f) state |= StyleState::Hover;
            if (checkable_ && checked_) state |= StyleState::Checked | StyleState::Selected;
            if (dropMenu_) state |= StyleState::Expanded;
            return state;
        }
        void AccessibilityInvoke() override { if (CanActivate()) ActivateButton(); }
        float DebugAnimationProgress() const override { return hover_.Value(); }
        inline static float DefaultHoverAnimationSpeed = 10.0f;
        inline static Color DefaultNormalColor = Color::FromArgb(255, 0, 120, 212);
        inline static Color DefaultHoverColor = Color::FromArgb(255, 0, 105, 190);
        inline static Color DefaultPressedColor = Color::FromArgb(255, 0, 90, 170);
        inline static Color DefaultTextColor = Color::FromArgb(255, 255, 255, 255);
        inline static float DefaultCornerRadius = 4.0f;
        inline static float DefaultWidth = 120.0f;
        inline static float DefaultHeight = 36.0f;
        inline static float DefaultDropArrowWidth = 24.0f;
        // 文案比当前宽度长时自动撑开（否则固定 120 宽会把长文案裁成省略号，即使右侧还有空间）
        inline static bool AutoSizeToText = true;
        inline static float DefaultFontSize = 16.0f;
        inline static float DefaultHorizontalStretchWeight = 0.2f;
        inline static float DefaultVerticalStretchWeight = 0.0f;
        inline static Color DefaultDisabledColor = Color::FromArgb(255, 210, 210, 210);

        // 类型默认字体
        inline static FontSpec DefaultFontSpec = []() {
            FontSpec s;
            s.size = 16.0f;
            return s;
            }();

        ZSignal<> Clicked;        // 按钮点击（始终触发）
        ZSignal<bool> Toggled;    // 开关式按钮
        ZSignal<int> DropSelected; // 下拉项被选中（索引）
        ZSignal<> DropMenuOpened;  // 即将打开下拉菜单

        Button(const std::wstring& text = L"Button") : text_(text), hovered_(false), isPressed_(false),
            normalColor_(DefaultNormalColor), hoverColor_(DefaultHoverColor), pressedColor_(DefaultPressedColor),
            textColor_(DefaultTextColor), cornerRadius_(DefaultCornerRadius) {
            hoverDuration_ = (DefaultHoverAnimationSpeed > 0.0f) ? (1.0f / DefaultHoverAnimationSpeed)
                                                                : AnimationDefaults::Hover;
            Animations().Add(&hover_);
            width_ = DefaultWidth; height_ = DefaultHeight;
            label_ = std::make_shared<Label>(text_);
            label_->SetParent(this);   // 成为真正的子元素：富文本子元素由合成通道绘制
            label_->SetTextColor(textColor_);
            label_->SetTextOverflow(Label::TextOverflow::Ellipsis);
            label_->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            // Button 的字体跟随自己，标签作为子元素继承显示
            SetFont(Button::DefaultFontSpec);
        }
        ~Button() override {
            if (content_ && content_->GetParent() == this) content_->SetParent(nullptr);
            if (label_ && label_->GetParent() == this) {
                label_->SetParent(nullptr);
                if (content_) label_->SetVisibleNoInvalidate(true);
            }
        }

        void SetText(const std::wstring& text) {
            auto life = lifetime_;
            auto label = label_;
            text_ = text;
            if (label) label->SetText(text_);
            if (!life->alive.load(std::memory_order_acquire)) return;
            InvalidateLayout();
            if (life->alive.load(std::memory_order_acquire)) RequestRepaint();
        }
        std::wstring GetText() const { return text_; }

        // ---- 富文本 / 自定义内容 ----
        // 内部 Label 已是 Button 的子元素，可直接 GetLabel()->AddChild(...) 做富文本。
        // 也可以整体替换为任意 UIElement。
        std::shared_ptr<Label> GetLabel() const { return label_; }
        std::shared_ptr<UIElement> GetContent() const { return content_; }
        bool HasContent() const { return content_ != nullptr; }
        void SetContent(std::shared_ptr<UIElement> content) {
            if (content == content_ || content == label_) return;
            if (content && !CanAdoptChild(content.get())) return;
            auto previous = std::move(content_);
            content_.reset();
            childrenView_.clear();
            MarkChildrenDirty();
            if (previous && previous->GetParent() == this) previous->SetParent(nullptr);
            content_ = std::move(content);
            if (content_) { content_->SetParent(this); content_->SetVisible(true); }
            if (label_) label_->SetVisible(content_ == nullptr);
            InvalidateLayout();
            RequestRepaint();
        }
        void ClearContent() { SetContent(nullptr); }

        // ---- 下拉菜单：两个独立开关（2×2 组合）----
        //   dropWriteBack_  : 菜单项选中后是否把文字写回按钮
        //   dropOpenOnClick_: 按钮 Clicked 之后是否打开菜单
        void SetDropMenu(std::shared_ptr<Menu> menu) {
            if (menu != dropMenu_) selectedDropItem_.reset();
            dropMenu_ = std::move(menu);
            InvalidateLayout(); RequestRepaint();
        }
        std::shared_ptr<Menu> GetDropMenu() const { return dropMenu_; }
        void SetDropWriteBack(bool on) {
            dropWriteBack_ = on;
            if (on) ApplyDropText();
            RequestRepaint();
        }
        bool GetDropWriteBack() const { return dropWriteBack_; }
        void SetDropOpenOnClick(bool on) { dropOpenOnClick_ = on; RequestRepaint(); }
        bool GetDropOpenOnClick() const { return dropOpenOnClick_; }
        void SetDropArrowWidth(float width) {
            if (width > 0.0f) { dropArrowWidth_ = max(12.0f, width); InvalidateLayout(); RequestRepaint(); }
        }
        float GetDropArrowWidth() const { return dropArrowWidth_; }
        // 文字列表：单选菜单；选中后更新 selectedDropIndex_、可选回写、触发 DropSelected。
        void SetDropItems(const std::vector<std::wstring>& items, int selected = -1) {
            auto menu = std::make_shared<Menu>();
            auto life = lifetime_;
            std::weak_ptr<Menu> menuOwner = menu;
            for (size_t i = 0; i < items.size(); ++i) {
                menu->AddCheckItemRadio(items[i], (int)i == selected, nullptr);
                std::weak_ptr<MenuItem> entry = menu->items.back();
                menu->items.back()->Clicked.connect([this, life, menuOwner, entry]() {
                    auto current = menuOwner.lock();
                    auto item = entry.lock();
                    if (!life->alive.load(std::memory_order_acquire) || !current ||
                        dropMenu_ != current || !item || !item->enabled) return;
                    if (std::find(current->items.begin(), current->items.end(), item) == current->items.end()) return;
                    selectedDropItem_ = item;
                    SyncDropChecks(*current);
                    if (dropWriteBack_) ApplyDropText();
                    if (!life->alive.load(std::memory_order_acquire) ||
                        dropMenu_ != current || selectedDropItem_.lock() != item) return;
                    const int index = GetDropSelectedIndex();
                    if (index >= 0) DropSelected(index);
                });
            }
            menu->onOpening = [this, life, menuOwner](Menu& m) {
                if (life->alive.load(std::memory_order_acquire) && dropMenu_.get() == &m &&
                    menuOwner.lock() == dropMenu_)
                    SyncDropChecks(m);
            };
            dropMenu_ = std::move(menu);
            selectedDropItem_.reset();
            if (selected >= 0 && selected < (int)items.size())
                selectedDropItem_ = dropMenu_->items[(size_t)selected];
            InvalidateLayout();
            if (!life->alive.load(std::memory_order_acquire)) return;
            RequestRepaint();
            if (dropWriteBack_) ApplyDropText();
        }
        int GetDropSelectedIndex() const {
            auto item = selectedDropItem_.lock();
            if (!dropMenu_ || !item) return -1;
            auto it = std::find(dropMenu_->items.begin(), dropMenu_->items.end(), item);
            return it == dropMenu_->items.end() ? -1 : (int)(it - dropMenu_->items.begin());
        }
        std::wstring GetDropSelectedText() const {
            const int index = GetDropSelectedIndex();
            return index < 0 ? L"" : dropMenu_->items[(size_t)index]->text;
        }
        void ShowDropMenu() { OpenDropMenuInternal(); }

        // 图标（转发给内部 Label）：Button 等基于 Label 的控件因此也支持字体字形图标。
        // 只设图标、不设文本时即为「图标按钮」。
        void SetIcon(Icon icon, float size = 0.0f) { if (label_) label_->SetIcon(icon, size); }
        Icon GetIcon() const { return label_ ? label_->GetIcon() : Icon::None; }
        void SetIconColor(Color c) { if (label_) label_->SetIconColor(c); }
        // 悬停时：若内部 Label 的文本被省略，自动带上完整文本当 tooltip；用户设过的优先
        std::wstring GetToolTip() const override {
            std::wstring custom = UIElement::GetToolTip();
            if (!custom.empty()) return custom;
            return label_ ? label_->GetToolTip() : std::wstring();
        }
        void SetColors(Color normal, Color hover, Color pressed) { MarkUserColor();
            normalColor_ = normal; hoverColor_ = hover; pressedColor_ = pressed; bgBrush_.Reset();
            if (!ThemeManager::IsApplying()) {
                SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(normal));
                SetStyleValue(StyleTokens::BackgroundFillHover, StyleFill::Solid(hover));
                SetStyleValue(StyleTokens::BackgroundFillPressed, StyleFill::Solid(pressed));
                SetStyleValue(StyleTokens::BackgroundFillSelected, StyleFill::Solid(pressed));
            }
            RequestRepaint();
        }
        void SetTextColor(Color color) { MarkUserColor();
            textColor_ = color;
            if (label_) label_->SetTextColor(textColor_);
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, color);
            RequestRepaint();
        }
        Color GetTextColor() const { return textColor_; }
        Color GetNormalColor() const { return normalColor_; }
        Color GetHoverColor() const { return hoverColor_; }
        Color GetPressedColor() const { return pressedColor_; }
        float GetCornerRadius() const { return cornerRadius_; }
        void SetCornerRadius(float radius) {
            cornerRadius_ = radius;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::CornerRadius, StyleCorners(radius));
            RequestRepaint();
        }
        void SetAutoSizeToText(bool on) { autoSizeToText_ = on; InvalidateLayout(); RequestRepaint(); }
        void SetHoverAnimationSpeed(float speed) {
            hoverDuration_ = (speed > 0.0f) ? (1.0f / speed) : AnimationDefaults::Hover;
            hover_.SetDuration(hoverDuration_);
        }
        void SetCheckable(bool checkable) { checkable_ = checkable; if (!checkable) checked_ = false; RequestRepaint(); }
        bool IsCheckable() const { return checkable_; }
        void SetChecked(bool checked) {
            if (!checkable_ || checked_ == checked) return;
            checked_ = checked;
            RequestRepaint();
            Toggled(checked);
        }
        bool IsChecked() const { return checked_; }
        void SetTextAlignment(Label::HAlign align) { hAlign_ = align; if (label_) label_->SetAlignment(align, Label::VAlign::Center); RequestRepaint(); }
        void SetPadding(float p) { padding_ = max(0.0f, p); InvalidateLayout(); RequestRepaint(); }
        void SetAutoRepeat(bool enable, float intervalMs = 400.0f) { autoRepeat_ = enable; autoRepeatInterval_ = intervalMs; }

        static void SetDefaultHoverAnimationSpeed(float speed) { DefaultHoverAnimationSpeed = speed; }
        static void SetDefaultColors(Color normal, Color hover, Color pressed) { DefaultNormalColor = normal; DefaultHoverColor = hover; DefaultPressedColor = pressed; }
        static void SetDefaultTextColor(Color color) { DefaultTextColor = color; }
        static void SetDefaultCornerRadius(float radius) { DefaultCornerRadius = radius; }
        static void SetDefaultSize(float width, float height) { DefaultWidth = width; DefaultHeight = height; }
        static void SetDefaultFontSize(float size) { Button::DefaultFontSpec.size = size; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        std::optional<FontSpec> GetTypeDefaultFont() const override {
            return Button::DefaultFontSpec;
        }

        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            if (content_) childrenView_.push_back(content_.get());
            else if (label_) childrenView_.push_back(label_.get());
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
        void AttachWindowRecursive(Window* w) override {
            if (!w) CancelPress();
            windowId_.store(WindowIdOf(w));
            if (content_) content_->AttachWindowRecursive(w);
            if (label_) label_->AttachWindowRecursive(w);
        }

        Size MeasureOverride(const Size& availableSize) override {
            float w = width_, h = height_;
            if (GetFillWidth() && availableSize.width != FLT_MAX && availableSize.width > 0)
                w = availableSize.width;
            float reserve = dropMenu_ ? dropArrowWidth_ : 0.0f;
            UIElement* c = content_ ? content_.get() : label_.get();
            if (c) {
                // 内容无论是否自动加宽都必须先测量；否则 SetAutoSizeToText(false) + SetContent(...)
                // 的富内容按钮从未被测量，Arrange 时子元素全按 0 尺寸摆 → 按钮只剩蓝底。
                const float childW = autoSizeToText_ ? FLT_MAX
                    : max(0.0f, w - padding_ * 2.0f - reserve);
                Size ls = c->Measure(Size(childW, h > 0.0f ? h : DefaultHeight));
                if (autoSizeToText_) {
                    float need = ls.width + padding_ * 2.0f + reserve;
                    if (need > w) w = need;               // 放得下就不省略
                }
            }
            return Size(w, h);
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            float reserve = dropMenu_ ? min(dropArrowWidth_, finalRect.width) : 0.0f;
            float innerW = max(0.0f, finalRect.width - padding_ * 2.0f - reserve);
            Rect inner(finalRect.x + padding_, finalRect.y, innerW, finalRect.height);
            if (content_) content_->Arrange(inner);
            else if (label_) label_->Arrange(inner);
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;

            bool enabled = IsEffectivelyEnabled();
            const StyleState state = GetStyleState();
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(normalColor_);
            defaults.values[StyleTokens::BackgroundFillHover] = StyleFill::Solid(hoverColor_);
            defaults.values[StyleTokens::BackgroundFillPressed] = StyleFill::Solid(pressedColor_);
            defaults.values[StyleTokens::BackgroundFillSelected] = StyleFill::Solid(pressedColor_);
            defaults.values[StyleTokens::BackgroundFillDisabled] = StyleFill::Solid(DefaultDisabledColor);
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(cornerRadius_);
            defaults.values[StyleTokens::TextColor] = textColor_;
            defaults.values[StyleTokens::TextColorDisabled] = Color::FromArgb(255, 120, 120, 120);
            defaults.values[StyleTokens::BorderColor] = Color(0, 0, 0, 0);
            defaults.values[StyleTokens::BorderWidth] = 0.0f;
            defaults.values[StyleTokens::Opacity] = 1.0f;

            Window* window = GetWindow();
            StyleSnapshot style = window
                ? window->ResolveStyle(this, L"root", state, defaults)
                : defaults;

            StyleFill normalFill = style.GetFill(
                StyleTokens::BackgroundFill, StyleFill::Solid(normalColor_));
            StyleFill hoverFill = style.GetFill(
                StyleTokens::BackgroundFillHover, StyleFill::Solid(hoverColor_));
            StyleFill pressedFill = style.GetFill(
                StyleTokens::BackgroundFillPressed, StyleFill::Solid(pressedColor_));
            StyleFill selectedFill = style.GetFill(
                StyleTokens::BackgroundFillSelected, pressedFill);
            StyleFill disabledFill = style.GetFill(
                StyleTokens::BackgroundFillDisabled, StyleFill::Solid(DefaultDisabledColor));

            StyleFill fill;
            if (!enabled) fill = disabledFill;
            else if (checkable_ && checked_) fill = selectedFill;
            else if (isPressed_ || dropPressed_) fill = pressedFill;
            else fill = BlendStyleFill(normalFill, hoverFill, hover_.Value());

            const StyleCorners corners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(cornerRadius_));
            const float opacity = clamp(
                style.GetFloat(StyleTokens::Opacity, 1.0f), 0.0f, 1.0f);
            PaintStyleFill(rt, arrangedRect_, corners, fill, opacity);

            const float borderWidth = style.GetFloat(StyleTokens::BorderWidth, 0.0f);
            const Color borderColor = style.GetColor(
                StyleTokens::BorderColor, Color(0, 0, 0, 0));
            StrokeStyleBorder(rt, arrangedRect_, corners, borderColor, borderWidth, opacity);

            Color effectiveText = enabled
                ? style.GetColor(StyleTokens::TextColor, textColor_)
                : style.GetColor(StyleTokens::TextColorDisabled, Color::FromArgb(255, 120, 120, 120));
            if (label_ && !content_) {
                // Label 是独立子元素，会再次经过 Provider 解析。把 Button 最终
                // 解析出的前景色同步成该 Label 的元素级覆盖，避免深色文字落在
                // 强调填充上；只在值变化时写入，防止每帧 InvalidateStyle。
                const auto& values = label_->GetStyleValues();
                auto it = values.find(StyleTokens::TextColor);
                const Color* current = it == values.end()
                    ? nullptr : std::get_if<Color>(&it->second);
                if (!current || current->r != effectiveText.r || current->g != effectiveText.g ||
                    current->b != effectiveText.b || current->a != effectiveText.a)
                    label_->SetStyleValue(StyleTokens::TextColor, effectiveText);
            }

            if (dropMenu_) {
                const D2D1_RECT_F rr = arrangedRect_.ToD2D();
                float ax = max(arrangedRect_.x, arrangedRect_.x + arrangedRect_.width - dropArrowWidth_);
                // ???/???????????????????????
                Color dc = ThemeManager::AppTheme().Get(ThemeRole::Divider);
                if (dc.a <= 0.01f) { dc = textColor_; dc.a = 0.25f; }
                if (!fgBrush_) rt->CreateSolidColorBrush(dc.ToD2D(), fgBrush_.GetAddressOf());
                else fgBrush_->SetColor(dc.ToD2D());
                if (fgBrush_)
                    rt->DrawLine(D2D1::Point2F(ax, rr.top + 7.0f), D2D1::Point2F(ax, rr.bottom - 7.0f), fgBrush_.Get(), 1.0f);
                FontSpec fi; fi.familyName = IconFontFamily(); fi.size = 12.0f;
                Color cc = effectiveText;
                DrawTextWithEllipsis(rt, IconGlyph(Icon::ChevronDown),
                    D2D1::RectF(ax, rr.top, rr.right, rr.bottom), cc.ToD2D(), fi, fgBrush_, nullptr, true, TextHAlign::Center);
            }
        }

        void UpdateAnimation(float deltaTime) override {
            UIElement::UpdateAnimation(deltaTime);   // ?? hover ???????? RequestRepaint
            if (content_) content_->TickAnimation(deltaTime);
            else if (label_) label_->TickAnimation(deltaTime);
            if (autoRepeat_ && isPressed_ && autoRepeatInterval_ > 0.0f) {
                DWORD now = GetTickCount();
                if (now - lastRepeatTick_ >= (DWORD)autoRepeatInterval_) { lastRepeatTick_ = now; Clicked(); }
            }
        }

        bool HasActiveAnimation() const override {
            bool childAnim = content_
                ? (content_->IsAnimationTickEligible() && content_->HasActiveAnimation())
                : (label_ && label_->IsAnimationTickEligible() && label_->HasActiveAnimation());
            return UIElement::HasActiveAnimation() || childAnim ||
                (autoRepeat_ && isPressed_ && autoRepeatInterval_ > 0.0f);
        }

        void OnMouseEnter() override {
            if (!IsEffectivelyEnabled()) return;
            hovered_ = true; hover_.To(1.0f, hoverDuration_, Easing::EaseOut);
            RequestRepaint(); MouseEnter.Fire();
        }
        void OnMouseLeave() override {
            if (!pressedKey_) {
                isPressed_ = false;
                dropPressed_ = false;
            }
            hovered_ = false;
            hover_.To(0.0f, hoverDuration_, Easing::EaseOut);
            RequestRepaint(); MouseLeave.Fire();
        }
        void OnMouseDown(float x, float y) override {
            if (!IsEffectivelyEnabled() || pressedKey_ || isPressed_ || dropPressed_) return;
            dragArm_ = dragMoved_ = false;
            if (InDropArrowZone(x, y)) {
                dropPressed_ = true; isPressed_ = false;
                RequestRepaint(); MouseDown.Fire(x, y);
                return;
            }
            isPressed_ = true; lastRepeatTick_ = GetTickCount();
            if (dragSource_) { dragArm_ = true; dragMoved_ = false; dragStartX_ = x; dragStartY_ = y; }
            RequestRepaint(); MouseDown.Fire(x, y);
        }
        void OnMouseMove(float x, float y) override {
            if (dragArm_ && !dragMoved_ && (fabs(x - dragStartX_) + fabs(y - dragStartY_) > 4.0f)) {
                auto life = lifetime_;
                auto build = dragSource_;
                const DWORD allowed = dragAllowed_;
                Window* w = GetWindow();
                isPressed_ = hovered_ = dragArm_ = false;
                dragMoved_ = true;
                RequestRepaint();
                if (!CanActivate() || !build) return;
                DragDataBuilder b;
                build(b);
                if (life->alive.load(std::memory_order_acquire) && w && GetWindow() == w && CanActivate())
                    w->BeginDrag(b, allowed, this);
            }
        }
        void OnMouseUp(float x, float y) override {
            if (pressedKey_) { MouseUp.Fire(x, y); return; }
            const bool arrow = dropPressed_ && InDropArrowZone(x, y);
            const bool click = isPressed_ && !dragMoved_;
            isPressed_ = dropPressed_ = dragArm_ = dragMoved_ = false;
            RequestRepaint();
            if (!CanActivate()) return;
            auto life = lifetime_;
            if (arrow) ShowDropMenu();
            else if (click) ActivateButton();
            if (life->alive.load(std::memory_order_acquire)) MouseUp.Fire(x, y);
        }
        void OnPointerCancel() override { pressedKey_ = 0; isPressed_ = false; dropPressed_ = false; dragArm_ = false; dragMoved_ = false; OnMouseLeave(); }
        // 拖源模式：按住并拖动 → 用 builder 组装数据发起 OLE 拖出（替代点击）
        void SetDragSource(std::function<void(DragDataBuilder&)> fn, DWORD allowed = DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK) { dragSource_ = std::move(fn); dragAllowed_ = allowed; }
        std::function<void(DragDataBuilder&)> dragSource_;
        DWORD dragAllowed_ = DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK;
        bool dragArm_ = false, dragMoved_ = false;
        float dragStartX_ = 0, dragStartY_ = 0;
        bool IsFocusable() const override { return true; }
        void OnVisibilityChanged(bool visible) override { if (!visible) CancelPress(); }
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            if (!IsEffectivelyEnabled()) return;
            if ((key == VK_SPACE || key == VK_RETURN) && !isPressed_ && !dropPressed_) {
                pressedKey_ = key;
                isPressed_ = true;
                lastRepeatTick_ = GetTickCount();
                RequestRepaint();
            }
            KeyDown.Fire(key, lParam);
        }
        void OnKeyUp(WPARAM key, LPARAM lParam) override {
            const bool click = pressedKey_ && key == pressedKey_;
            if (click) CancelKeyPress();
            if (click && CanActivate()) {
                auto life = lifetime_;
                ActivateButton();
                if (!life->alive.load(std::memory_order_acquire)) return;
            }
            KeyUp.Fire(key, lParam);
        }
        void OnBlur() override { CancelKeyPress(); }

        // 字体变化时，label 也要跟着变
        void OnFontChanged() override {
            if (label_) label_->OnFontChanged();
            UIElement::OnFontChanged();
        }
        void SetFont(const FontSpec& spec) override {
            UIElement::SetFont(spec);
            if (label_) label_->OnFontChanged();
        }
        void ClearFont() override {
            UIElement::ClearFont();
            if (label_) label_->OnFontChanged();
        }

        void ReleaseDeviceResources() override {
            bgBrush_.Reset();
            fgBrush_.Reset();
            if (label_) label_->ReleaseDeviceResources();
            if (content_) content_->ReleaseDeviceResources();
            UIElement::ReleaseDeviceResources();
        }

    private:
        WPARAM pressedKey_ = 0;
        bool CanActivate() const {
            if (!IsEffectivelyEnabled()) return false;
            for (const UIElement* p = this; p; p = p->GetParent())
                if (!p->IsVisible()) return false;
            return true;
        }
        void CancelKeyPress() {
            if (!pressedKey_) return;
            pressedKey_ = 0;
            isPressed_ = false;
            RequestRepaint();
        }
        void CancelPress() {
            pressedKey_ = 0;
            isPressed_ = dropPressed_ = dragArm_ = dragMoved_ = false;
            RequestRepaint();
        }
        void ActivateButton() {
            auto life = lifetime_;
            if (checkable_) SetChecked(!checked_);
            if (!life->alive.load(std::memory_order_acquire)) return;
            Clicked();
            if (life->alive.load(std::memory_order_acquire) && CanActivate() &&
                dropOpenOnClick_ && dropMenu_) ShowDropMenu();
        }
        bool InDropArrowZone(float x, float y) const {
            if (!dropMenu_ || !IsEffectivelyEnabled()) return false;
            const Rect& r = arrangedRect_;
            return x >= r.x + r.width - dropArrowWidth_ && x <= r.x + r.width &&
                   y >= r.y && y <= r.y + r.height;
        }
        void OpenDropMenuInternal() {
            if (!dropMenu_) return;
            Window* w = GetWindow();
            if (!w) return;
            auto life = lifetime_;
            auto menu = dropMenu_;
            float s = w->GetDpiScale() / 96.0f;   // GetDpiScale 返回 96/144…，不是 1.0/1.5
            float anchorDip = arrangedRect_.x + arrangedRect_.width - dropArrowWidth_;
            POINT pt{ (LONG)(anchorDip * s + 0.5f),
                      (LONG)((arrangedRect_.y + arrangedRect_.height) * s + 0.5f) };
            if (HWND h = w->GetHwnd()) ClientToScreen(h, &pt);
            DropMenuOpened();
            if (life->alive.load(std::memory_order_acquire) && GetWindow() == w && dropMenu_ == menu)
                menu->ShowAt((int)pt.x, (int)pt.y);
        }
        void SyncDropChecks(Menu& menu) const {
            const auto selected = selectedDropItem_.lock();
            for (const auto& item : menu.items)
                if (item && item->radio) item->checked = (item == selected);
        }
        void ApplyDropText() {
            const int index = GetDropSelectedIndex();
            if (index >= 0) SetText(dropMenu_->items[(size_t)index]->text);
        }

        std::wstring text_;
        bool hovered_, isPressed_;
        FloatAnimation hover_;
        float hoverDuration_ = 0.1f;
        Color normalColor_, hoverColor_, pressedColor_, textColor_;
        float cornerRadius_;
        std::shared_ptr<Label> label_;
        std::shared_ptr<UIElement> content_;
        std::shared_ptr<Menu> dropMenu_;
        bool dropWriteBack_ = true;
        bool dropOpenOnClick_ = true;
        float dropArrowWidth_ = DefaultDropArrowWidth;
        bool dropPressed_ = false;
        std::weak_ptr<MenuItem> selectedDropItem_;
        ComPtr<ID2D1SolidColorBrush> bgBrush_;
        ComPtr<ID2D1SolidColorBrush> fgBrush_;
        bool checkable_ = false;
        bool checked_ = false;
        float padding_ = 5.0f;
        bool autoSizeToText_ = AutoSizeToText;
        Label::HAlign hAlign_ = Label::HAlign::Center;
        bool autoRepeat_ = false;
        float autoRepeatInterval_ = 400.0f;
        DWORD lastRepeatTick_ = 0;
    };

    // 分割按钮：主区域触发 Clicked，右侧箭头只打开菜单。
    // 等价于关闭 DropOpenOnClick 的 Button，但把常用组合固化成一个明确类型。
    class SplitButton : public Button {
    public:
        explicit SplitButton(const std::wstring& text = L"")
            : Button(text) {
            SetDropOpenOnClick(false);
            SetDropWriteBack(false);
        }
        void SetMenu(std::shared_ptr<Menu> menu) { SetDropMenu(std::move(menu)); }
        std::shared_ptr<Menu> GetMenu() const { return GetDropMenu(); }
    };

    // ---------- 文本框（支持自动滚动、边框正常、文本裁剪） ----------
    class TextBox : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"TextBox"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (hoverProgress_ > 0.001f) state |= StyleState::Hover;
            if (focused_) state |= StyleState::Focused;
            if (error_) state |= StyleState::Invalid;
            return state;
        }
        float DebugAnimationProgress() const override { return hoverProgress_; }
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Edit; }
        std::wstring DefaultAccessibleName() const override { return text_.empty() ? placeholder_ : text_; }
        std::wstring GetAccessibleValue() const override { return text_; }                 // UIA Value
        void SetAccessibleValue(const std::wstring& s) override { if (!readOnly_) SetText(s); }
        bool IsAccessibleReadOnly() const override { return readOnly_; }
        inline static float DefaultWidth = 160.0f;
        inline static float DefaultHeight = 30.0f;
        inline static D2D1_COLOR_F DefaultBgColor = D2D1::ColorF(0.98f, 0.98f, 0.98f, 1.0f);
        inline static D2D1_COLOR_F DefaultBorderColor = D2D1::ColorF(0.80f, 0.80f, 0.80f, 1.0f);
        inline static D2D1_COLOR_F DefaultTextColor = D2D1::ColorF(0, 0, 0, 1);
        inline static D2D1_COLOR_F DefaultSelectionColor = D2D1::ColorF(0.7f, 0.85f, 1.0f, 0.5f);
        inline static D2D1_COLOR_F DefaultHoverBgColor = D2D1::ColorF(0.93f, 0.93f, 0.93f, 1.0f);
        inline static D2D1_COLOR_F DefaultHoverBorderColor = D2D1::ColorF(0.4f, 0.4f, 0.4f, 1.0f);
        inline static float DefaultCursorBlinkInterval = 0.5f;
        inline static float DefaultPasswordRevealButtonWidth = 28.0f;
        inline static float DefaultHoverAnimationSpeed = 10.0f;
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 0.0f;

        // 类型默认字体
        inline static FontSpec DefaultFontSpec = []() {
            FontSpec s;
            s.size = 14.0f;
            return s;
            }();

        ZSignal<const std::wstring&> TextChanged;

        TextBox() : text_(), placeholder_(), cursorPos_(0), selectionStart_(0), selectionEnd_(0), selectionAnchor_(0),
            focused_(false), showCursor_(true), cursorBlinkTime_(0.0f),
            hovered_(false), hoverProgress_(0.0f),
            bgColor_(DefaultBgColor), borderColor_(DefaultBorderColor), textColor_(DefaultTextColor),
            selectionColor_(DefaultSelectionColor), hoverBgColor_(DefaultHoverBgColor), hoverBorderColor_(DefaultHoverBorderColor),
            cursorBlinkInterval_(DefaultCursorBlinkInterval), hoverAnimSpeed_(DefaultHoverAnimationSpeed),
            undoStack_(), undoIndex_(-1),
            passwordMode_(false),
            maxLength_(-1),
            scrollX_(0.0f),
            compositionCursorPos_(0),
            hasComposition_(false) {
            width_ = DefaultWidth; height_ = DefaultHeight;
            UpdateDisplayLayout();
            UpdateFullDisplayLayout();
            PushUndoState();
        }
        ~TextBox() override { CancelCursorBlink(); }

        std::wstring GetText() const { return text_; }
        void SetText(const std::wstring& text) {
            text_ = text;
            text_.erase(std::remove_if(text_.begin(), text_.end(),
                [](wchar_t c) { return c == L'\r' || c == L'\n'; }), text_.end());
            LimitText(text_, maxLength_);
            pendingHighSurrogate_ = 0;
            cursorPos_ = TextBoundary(cursorPos_);
            selectionStart_ = selectionEnd_ = cursorPos_; selectionAnchor_ = cursorPos_;
            UpdateDisplayLayout();
            UpdateFullDisplayLayout();
            ClearUndoHistory();   // 编程式 SetText 不产生撤销点（对齐 QTextEdit）
            TextChanged(text_);
            EnsureCursorVisible();
            InvalidateLayout();
            RequestRepaint();
            AccessibilityNotifyPropertyChanged();   // UIA Value 变化
        }
        void SetPlaceholder(const std::wstring& placeholder) { placeholder_ = placeholder; RequestRepaint(); }
        void SetTextColor(Color color) {
            MarkUserColor(); textColor_ = color.ToD2D(); textBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, color);
            RequestRepaint();
        }
        void SetBackgroundColor(Color color) {
            MarkUserColor(); bgColor_ = color.ToD2D(); bgBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetBorderColor(Color color) {
            MarkUserColor(); borderColor_ = color.ToD2D(); borderBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColor, color);
            RequestRepaint();
        }
        void SetSelectionColor(Color color) {
            MarkUserColor(); selectionColor_ = color.ToD2D(); selectionBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFillSelected, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetHoverBackgroundColor(Color color) {
            MarkUserColor(); hoverBgColor_ = color.ToD2D();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFillHover, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetHoverBorderColor(Color color) {
            MarkUserColor(); hoverBorderColor_ = color.ToD2D();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColorHover, color);
            RequestRepaint();
        }
        void SetPasswordMode(bool mode) {
            passwordMode_ = mode;
            if (!mode) { passwordToggleHovered_ = false; passwordTogglePressed_ = false; }
            UpdateDisplayLayout();
            UpdateFullDisplayLayout();
            EnsureCursorVisible();
            RequestRepaint();
        }
        bool IsPasswordMode() const { return passwordMode_; }
        HCURSOR GetPointerCursorAt(float x, float y, bool pressed) const override {
            if (!IsEffectivelyEnabled()) return GetPointerCursor(pressed);
            // Keep the originating gesture: selecting text across the eye stays text.
            if ((pressed && (passwordTogglePressed_ || clearButtonPressed_)) ||
                (!pressed && (PasswordRevealButtonHit(x,y) || ClearButtonHit(x,y))))
                return LoadCursor(nullptr, IDC_HAND);
            if (normalPointer_ || (pressed && pressedPointer_)) return GetPointerCursor(pressed);
            return LoadCursor(nullptr, IDC_IBEAM);
        }
        void SetPasswordRevealButtonVisible(bool visible) {
            if (passwordRevealButtonVisible_ == visible) return;
            passwordRevealButtonVisible_ = visible;
            passwordToggleHovered_ = false;
            passwordTogglePressed_ = false;
            EnsureCursorVisible();
            RequestRepaint();
        }
        bool IsPasswordRevealButtonVisible() const { return passwordRevealButtonVisible_; }
        void TogglePasswordReveal() { SetRevealPassword(!revealPassword_); }
        void SetClearButtonEnabled(bool enabled) {
            clearButtonEnabled_ = enabled;
            clearButtonHovered_ = clearButtonPressed_ = false;
            RequestRepaint();
        }
        bool IsClearButtonEnabled() const { return clearButtonEnabled_; }
        void SetMaxLength(int maxLength) {
            maxLength_ = maxLength;
            if (maxLength_ >= 0 && text_.size() > (size_t)maxLength_) {
                LimitText(text_, maxLength_);
                cursorPos_ = TextBoundary(cursorPos_);
                selectionStart_ = TextBoundary(selectionStart_);
                selectionEnd_ = TextBoundary(selectionEnd_);
                selectionAnchor_ = TextBoundary(selectionAnchor_);
                ClearUndoHistory();
                UpdateDisplayLayout();
                UpdateFullDisplayLayout();
                EnsureCursorVisible();
                TextChanged(text_);
                InvalidateLayout();
                RequestRepaint();
            }
        }
        int GetMaxLength() const { return maxLength_; }
        bool IsFocused() const { return focused_; }
        void Focus() { focused_ = true; OnFocus(); }
        void Blur() { focused_ = false; OnBlur(); }
        // Zero disables blinking and keeps the focused caret visible.
        void SetCursorBlinkInterval(float interval) { cursorBlinkInterval_ = max(0.0f, interval); ResetCursorBlink(); RequestRepaint(); }
        void SetCursorColor(Color color) {
            MarkUserColor(); cursorColor_ = color.ToD2D();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::CaretColor, color);
            RequestRepaint();
        }
        void SetCursorThickness(float width) { cursorThickness_ = max(1.0f, width); RequestRepaint(); }
        void SetFocusedBackgroundColor(Color color) { MarkUserColor(); focusedBgColor_ = color.ToD2D(); RequestRepaint(); }
        void ClearFocusedBackgroundColor() { focusedBgColor_.reset(); RequestRepaint(); }
        void SetFocusedBorderColor(Color color) { MarkUserColor(); focusedBorderColor_ = color.ToD2D(); RequestRepaint(); }
        void ClearFocusedBorderColor() { focusedBorderColor_.reset(); RequestRepaint(); }
        void SetIndicatorAlwaysVisible(bool visible) { indicatorAlwaysVisible_ = visible; RequestRepaint(); }
        void SetHoverAnimationSpeed(float speed) { hoverAnimSpeed_ = speed; }

        // ---------- 只读 / 输入过滤 / 回车 / 占位色 / 密码显隐 / 选区编辑 ----------
        virtual void OnReadOnlyChanged(bool) {}
        void SetReadOnly(bool readOnly) {
            if (readOnly_ == readOnly) return;
            readOnly_ = readOnly;
            OnReadOnlyChanged(readOnly);
            RequestRepaint();
        }
        bool IsComposing() const { return hasComposition_; }
        // 错误态：整体（含边框、底部指示器）变红
        void SetError(bool on) { if (on != error_) { error_ = on; RequestRepaint(); } }
        bool IsError() const { return error_; }
        // 关掉 IME 关联（数字框等不希望弹出输入法）
        void SetImeEnabled(bool on) {
            imeEnabled_ = on;
            if (!on) {
                // 关键：关 IME 时清掉可能残留的组合态（否则切到本框后旧的未上屏组合串/下划线还在）
                hasComposition_ = false;
                compositionText_.clear();
                pendingHighSurrogate_ = 0;
                UpdateDisplayLayout();
                UpdateFullDisplayLayout();
                RequestRepaint();
            }
        }
        bool IsImeEnabled() const { return imeEnabled_; }
        void SetAccentColor(Color c) { MarkUserColor(); accentColor_ = c.ToD2D(); RequestRepaint(); }
        void SetErrorColor(Color c) {
            errorColor_ = c.ToD2D();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::ErrorColor, c);
            RequestRepaint();
        }
        void SetIndicatorColor(Color c) { MarkUserColor(); accentColor_ = c.ToD2D(); RequestRepaint(); }
        void SetIndicatorThickness(float t) { indicatorThickness_ = max(1.0f, t); RequestRepaint(); }
        bool IsReadOnly() const { return readOnly_; }
        void SetInputFilter(std::function<bool(wchar_t)> filter) { inputFilter_ = std::move(filter); }
        void ClearInputFilter() { inputFilter_ = nullptr; }
        ZSignal<> ReturnPressed;
        void SetPlaceholderColor(Color color) { placeholderColor_ = color.ToD2D(); placeholderBrush_.Reset(); RequestRepaint(); }
        void SetRevealPassword(bool reveal) {
            if (revealPassword_ == reveal) return;
            revealPassword_ = reveal;
            UpdateDisplayLayout();
            UpdateFullDisplayLayout();
            EnsureCursorVisible();
            RequestRepaint();
        }
        bool IsPasswordRevealed() const { return revealPassword_; }
        int GetSelectionStart() const { return selectionStart_; }
        int GetSelectionEnd() const { return selectionEnd_; }
        int GetCursorPosition() const { return cursorPos_; }
        void SetSelection(int start, int end) {
            int n = (int)text_.size();
            selectionStart_ = max(0, min(n, start));
            selectionEnd_ = max(0, min(n, end));
            if (selectionStart_ > selectionEnd_) std::swap(selectionStart_, selectionEnd_);
            selectionEnd_ = TextBoundary(selectionEnd_, selectionStart_ != selectionEnd_);
            selectionStart_ = TextBoundary(selectionStart_);
            cursorPos_ = selectionEnd_;
            selectionAnchor_ = selectionStart_;
            EnsureCursorVisible(); RequestRepaint();
        }

        static void SetDefaultSize(float width, float height) { DefaultWidth = width; DefaultHeight = height; }
        static void SetDefaultColors(D2D1_COLOR_F bg, D2D1_COLOR_F border, D2D1_COLOR_F text, D2D1_COLOR_F selection) { DefaultBgColor = bg; DefaultBorderColor = border; DefaultTextColor = text; DefaultSelectionColor = selection; }
        static void SetDefaultHoverColors(D2D1_COLOR_F bg, D2D1_COLOR_F border) { DefaultHoverBgColor = bg; DefaultHoverBorderColor = border; }
        static void SetDefaultCursorBlinkInterval(float interval) { DefaultCursorBlinkInterval = interval; }
        static void SetDefaultHoverAnimationSpeed(float speed) { DefaultHoverAnimationSpeed = speed; }
        static void SetDefaultFontSize(float size) { TextBox::DefaultFontSpec.size = size; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        std::optional<FontSpec> GetTypeDefaultFont() const override {
            return TextBox::DefaultFontSpec;
        }

        Size MeasureOverride(const Size& availableSize) override { return Size(width_, height_); }
        UIElement* HitTest(float x, float y) override {
            if (visible_ && arrangedRect_.Contains(x, y)) return this;
            return nullptr;
        }
        bool IsFocusable() const override { return true; }
        bool IsTextInput() const override { return imeEnabled_; }
        // 拖入文本：插入到光标处（阶段3）
        bool IsDropTargetEnabled() const override { return !readOnly_ && IsEffectivelyEnabled(); }
        void OnDragOver(DragEventArgs& e) override {
            if (!e.data.HasText()) return;
            UIElement* src = nullptr; std::vector<BYTE> raw;
            bool fromSelf = e.data.GetFormatData(L"ZufyUI.TextSource", raw) && raw.size() >= sizeof(src) && (memcpy(&src, raw.data(), sizeof(src)), src == this);
            int pos = GetCharIndexFromX(e.x - 5.0f + scrollX_);   // e.x 为元素相对 DIP
            e.effect = (e.allowed & DROPEFFECT_MOVE) ? DROPEFFECT_MOVE : DROPEFFECT_COPY;   // 应用内默认移动
            if (fromSelf || dragMoved_) {
                selfDrag_ = true; dropPos_ = pos;   // 自己发起的拖动：保留原选区，只记录落点
            } else {
                cursorPos_ = pos; selectionAnchor_ = pos; selectionStart_ = selectionEnd_ = pos;
                showCursor_ = true; dropCaret_ = true; ResetCursorBlink(); EnsureCursorVisible(); RequestRepaint();
            }
        }
        void OnDragLeave(DragEventArgs&) override { if (dropCaret_) { dropCaret_ = false; RequestRepaint(); } }
        DWORD OnDrop(DragEventArgs& e) override {
            dropCaret_ = false;
            if (!e.data.HasText()) return DROPEFFECT_NONE;
            UIElement* src = nullptr; std::vector<BYTE> raw;
            bool fromSelf = e.data.GetFormatData(L"ZufyUI.TextSource", raw) && raw.size() >= sizeof(src) && (memcpy(&src, raw.data(), sizeof(src)), src == this);
            e.effect = (e.allowed & DROPEFFECT_MOVE) ? DROPEFFECT_MOVE : DROPEFFECT_COPY;
            if (!fromSelf) {   // 同控件由源端"剪切+粘贴"，这里不重复插
                const int pos = dropPos_ >= 0 ? dropPos_ : cursorPos_;
                if (!InsertUserText(e.data.GetText(), pos)) return DROPEFFECT_NONE;
                if (Window* w = GetWindow()) w->FocusElement(this);   // 聚焦，随后可直接 Ctrl+Z
            }
            return e.effect;
        }
        int dragSrcA_ = 0, dragSrcB_ = 0, dropPos_ = -1;
        bool selfDrag_ = false, dropCaret_ = false;

        Rect GetImeCandidateRect() const override {
            float cursorX = GetTextPositionX(cursorPos_ + (hasComposition_ ? max(0, min(compositionCursorPos_, (int)compositionText_.size())) : 0));
            return Rect(arrangedRect_.x + 5 + cursorX - scrollX_,
                arrangedRect_.y,
                1, arrangedRect_.height);
        }

        void SetCompositionText(const std::wstring& text, bool has, int cursorPos = -1) override {
            compositionText_ = text;
            hasComposition_ = has;
            if (cursorPos >= 0) compositionCursorPos_ = cursorPos;
            UpdateFullDisplayLayout();
            EnsureCursorVisible();
            RequestRepaint();
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;

            IDWriteTextFormat* fmt = GetFontFormat();
            if (!fmt) return;

            // 1. 背景和边框：控件保留旧 Fluent 动画，Provider 只覆盖视觉值。
            const StyleState styleState = GetStyleState();
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(Color::FromD2D(bgColor_));
            defaults.values[StyleTokens::BackgroundFillHover] =
                StyleFill::Solid(Color::FromD2D(hoverBgColor_));
            defaults.values[StyleTokens::BorderColor] = Color::FromD2D(borderColor_);
            defaults.values[StyleTokens::BorderColorHover] = Color::FromD2D(hoverBorderColor_);
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
            defaults.values[StyleTokens::BorderWidth] = 1.0f;
            defaults.values[StyleTokens::TextColor] = Color::FromD2D(textColor_);
            defaults.values[StyleTokens::TextColorSecondary] = Color::FromD2D(placeholderColor_);
            defaults.values[StyleTokens::BackgroundFillSelected] = Color::FromD2D(selectionColor_);
            defaults.values[StyleTokens::IndicatorFill] = Color::FromD2D(accentColor_);
            defaults.values[StyleTokens::CaretColor] = Color::FromD2D(cursorColor_);
            defaults.values[StyleTokens::ErrorColor] = Color::FromD2D(errorColor_);
            defaults.values[StyleTokens::BackgroundFillInvalid] =
                StyleFill::Solid(Color(1.0f, 0.97f, 0.97f, 1.0f));
            defaults.values[StyleTokens::Opacity] = 1.0f;

            Window* window = GetWindow();
            StyleSnapshot style = window
                ? window->ResolveStyle(this, L"root", styleState, defaults)
                : defaults;
            const Color effectiveTextColor = style.GetColor(
                StyleTokens::TextColor, Color::FromD2D(textColor_));
            const Color effectivePlaceholderColor = style.GetColor(
                StyleTokens::TextColorSecondary, Color::FromD2D(placeholderColor_));

            StyleFill fill;
            if (error_) {
                fill = style.GetFill(StyleTokens::BackgroundFillInvalid,
                    StyleFill::Solid(Color(1.0f, 0.97f, 0.97f, 1.0f)));
            }
            else if (focused_ && style.Find<StyleFill>(StyleTokens::BackgroundFillFocus)) {
                fill = style.GetFill(StyleTokens::BackgroundFillFocus, StyleFill::Solid(Color::FromD2D(bgColor_)));
            }
            else if (focused_ && focusedBgColor_) {
                fill = StyleFill::Solid(Color::FromD2D(*focusedBgColor_));
            }
            else {
                fill = BlendStyleFill(
                    style.GetFill(StyleTokens::BackgroundFill, StyleFill::Solid(Color::FromD2D(bgColor_))),
                    style.GetFill(StyleTokens::BackgroundFillHover, StyleFill::Solid(Color::FromD2D(hoverBgColor_))),
                    hoverProgress_);
            }
            const StyleCorners corners = style.GetCorners(StyleTokens::CornerRadius, StyleCorners(4.0f));
            const float opacity = clamp(style.GetFloat(StyleTokens::Opacity, 1.0f), 0.0f, 1.0f);
            PaintStyleFill(rt, arrangedRect_, corners, fill, opacity);

            Color effectiveBorder;
            if (error_) {
                effectiveBorder = style.GetColor(
                    StyleTokens::ErrorColor, Color::FromD2D(errorColor_));
            }
            else if (focused_ && focusedBorderColor_) {
                effectiveBorder = Color::FromD2D(*focusedBorderColor_);
            }
            else if (focused_ && style.Find<Color>(StyleTokens::BorderColorFocus)) {
                effectiveBorder = style.GetColor(StyleTokens::BorderColorFocus, Color::FromD2D(borderColor_));
            }
            else {
                effectiveBorder = BlendStyleColor(
                    style.GetColor(StyleTokens::BorderColor, Color::FromD2D(borderColor_)),
                    style.GetColor(StyleTokens::BorderColorHover, Color::FromD2D(hoverBorderColor_)),
                    hoverProgress_);
            }
            const float borderWidth = style.GetFloat(StyleTokens::BorderWidth, 1.0f);
            StrokeStyleBorder(rt, arrangedRect_, corners, effectiveBorder, borderWidth, opacity);

            // 底部指示器：与边框同圆角的"加粗描边"，裁到框底部 → 替换下边框并与圆角融合
            if (indicatorAlwaysVisible_ || focused_ || error_) {
                D2D1_COLOR_F ind = error_
                    ? style.GetColor(StyleTokens::ErrorColor,
                        Color::FromD2D(errorColor_)).ToD2D()
                    : style.GetColor(StyleTokens::IndicatorFill, Color::FromD2D(accentColor_)).ToD2D();
                if (!indicatorBrush_) rt->CreateSolidColorBrush(ind, indicatorBrush_.GetAddressOf());
                else indicatorBrush_->SetColor(ind);
                if (indicatorBrush_) {
                    float th2 = indicatorThickness_;
                    float ins = th2 * 0.5f;
                    D2D1_RECT_F box = arrangedRect_.ToD2D();
                    D2D1_RECT_F ip = D2D1::RectF(box.left + ins, box.top + ins, box.right - ins, box.bottom - ins);
                    float irad = max(0.0f, 4.0f - ins);
                    rt->PushAxisAlignedClip(D2D1::RectF(box.left - 1.0f, box.bottom - th2, box.right + 1.0f, box.bottom + 1.0f),
                        D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                    rt->DrawRoundedRectangle(D2D1::RoundedRect(ip, irad, irad), indicatorBrush_.Get(), th2);
                    rt->PopAxisAlignedClip();
                }
            }

            // 2. 文本内容裁剪（内部区域）
            D2D1_RECT_F clipRect = D2D1::RectF(
                arrangedRect_.x + 5.0f,
                arrangedRect_.y + 2.0f,
                arrangedRect_.x + arrangedRect_.width - RightTextPadding(),
                arrangedRect_.y + arrangedRect_.height - 2.0f);
            rt->PushAxisAlignedClip(clipRect, D2D1_ANTIALIAS_MODE_ALIASED);

            // 3. 绘制选择高亮（使用原始文本布局，不包含组合文本）
            if (selectionStart_ != selectionEnd_) {
                float selLeft = GetTextPositionX(selectionStart_) - scrollX_;
                float selRight = GetTextPositionX(selectionEnd_) - scrollX_;
                D2D1_RECT_F selRect = D2D1::RectF(
                    arrangedRect_.x + 5 + selLeft,
                    arrangedRect_.y + 2,
                    arrangedRect_.x + 5 + selRight,
                    arrangedRect_.y + arrangedRect_.height - 2);
                const Rect selectionBounds(selRect.left, selRect.top,
                    selRect.right - selRect.left, selRect.bottom - selRect.top);
                PaintStyleFill(rt, selectionBounds, StyleCorners(0.0f),
                    style.GetFill(StyleTokens::BackgroundFillSelected,
                        StyleFill::Solid(Color::FromD2D(selectionColor_))));
            }

            // 4. 绘制文本（包括组合文本）或占位符
            if (text_.empty() && !hasComposition_ && !placeholder_.empty() && !focused_) {
                // 占位符
                if (!placeholderBrush_) rt->CreateSolidColorBrush(effectivePlaceholderColor.ToD2D(), placeholderBrush_.GetAddressOf());
                else placeholderBrush_->SetColor(effectivePlaceholderColor.ToD2D());
                if (placeholderBrush_) {
                    D2D1_RECT_F textRect = D2D1::RectF(
                        arrangedRect_.x + 5,
                        arrangedRect_.y,
                        arrangedRect_.x + arrangedRect_.width - RightTextPadding(),
                        arrangedRect_.y + arrangedRect_.height);
                    rt->DrawText(placeholder_.c_str(), (UINT32)placeholder_.length(), fmt, textRect, placeholderBrush_.Get());
                }
            }
            else if (!text_.empty() || hasComposition_) {
                // 使用完整布局绘制（包括组合文本，以及下划线）
                if (!textBrush_) rt->CreateSolidColorBrush(effectiveTextColor.ToD2D(), textBrush_.GetAddressOf());
                else textBrush_->SetColor(effectiveTextColor.ToD2D());
                if (textBrush_ && fullDisplayLayout_) {
                    DWRITE_TEXT_METRICS metrics;
                    fullDisplayLayout_->GetMetrics(&metrics);
                    float textHeight = metrics.height;
                    float yOffset = (arrangedRect_.height - textHeight) / 2.0f; // 垂直居中
                    D2D1_POINT_2F origin = D2D1::Point2F(
                        Snap(arrangedRect_.x + 5 - scrollX_),
                        Snap(arrangedRect_.y + yOffset));
                    rt->DrawTextLayout(origin, fullDisplayLayout_.Get(), textBrush_.Get());
                }
            }

            // 5. 绘制光标
            if ((focused_ || dropCaret_) && showCursor_ && !readOnly_ && selectionStart_ == selectionEnd_) {
                int globalCursorPos = cursorPos_;
                if (hasComposition_) {
                    globalCursorPos += max(0, min(compositionCursorPos_, (int)compositionText_.size()));
                }
                float cursorX = GetTextPositionX(globalCursorPos) - scrollX_;
                D2D1_POINT_2F pt1 = D2D1::Point2F(arrangedRect_.x + 5 + cursorX, arrangedRect_.y + 4);
                D2D1_POINT_2F pt2 = D2D1::Point2F(arrangedRect_.x + 5 + cursorX, arrangedRect_.y + arrangedRect_.height - 4);
                const D2D1_COLOR_F cursorColor = style.GetColor(
                    StyleTokens::CaretColor, Color::FromD2D(cursorColor_)).ToD2D();
                if (!cursorBrush_) rt->CreateSolidColorBrush(cursorColor, cursorBrush_.GetAddressOf());
                else cursorBrush_->SetColor(cursorColor);
                if (cursorBrush_) rt->DrawLine(pt1, pt2, cursorBrush_.Get(), cursorThickness_);
            }

            rt->PopAxisAlignedClip();
            DrawPasswordRevealButton(rt);
            DrawClearButton(rt);
        }

        void OnMouseDown(float x, float y) override {
            if (ClearButtonHit(x, y)) {
                clearButtonPressed_ = true;
                clearButtonHovered_ = true;
                RequestRepaint();
                return;
            }
            if (PasswordRevealButtonHit(x, y)) {
                passwordTogglePressed_ = true;
                passwordToggleHovered_ = true;
                RequestRepaint();
                return;
            }
            int pos = GetCharIndexFromX(x - arrangedRect_.x - 5 + scrollX_);
            bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            // 点在已有选区内 + 非 shift → 可能是"拖出选中文本"的手势（先不折叠选区）
            dragArm_ = (!shift && selectionStart_ != selectionEnd_ && pos >= selectionStart_ && pos < selectionEnd_);
            dragMoved_ = false; dragStartX_ = x; dragStartY_ = y; dragClickPos_ = pos;
            if (!dragArm_) {
                cursorPos_ = pos;
                if (shift) {   // shift 点击一律从锚点扩展到新位置，与 Windows 一致
                    selectionStart_ = min(selectionAnchor_, pos);
                    selectionEnd_ = max(selectionAnchor_, pos);
                }
                else { selectionAnchor_ = pos; selectionStart_ = selectionEnd_ = pos; }
            }
            ResetCursorBlink();
            EnsureCursorVisible();
            RequestRepaint();
            MouseDown.Fire(x, y);
        }
        void OnMouseMove(float x, float y) override {
            const bool overClear = ClearButtonHit(x, y);
            if (overClear != clearButtonHovered_) {
                clearButtonHovered_ = overClear;
                RequestRepaint();
            }
            const bool overPasswordToggle = PasswordRevealButtonHit(x, y);
            if (overPasswordToggle != passwordToggleHovered_) {
                passwordToggleHovered_ = overPasswordToggle;
                RequestRepaint();
            }
            if (passwordTogglePressed_) {
                MouseMove.Fire(x, y);
                return;
            }
            if (clearButtonPressed_ || overPasswordToggle || overClear) {
                MouseMove.Fire(x, y);
                return;
            }
            if (dragArm_) {   // 已装备"拖出选中文本"：按住期间不改变选区
                if (!dragMoved_ && (fabs(x - dragStartX_) + fabs(y - dragStartY_) > 4.0f)) {
                    dragMoved_ = true;
                    int srcA = selectionStart_, srcB = selectionEnd_;
                    dragSrcA_ = srcA; dragSrcB_ = srcB; selfDrag_ = false; dropPos_ = -1;
                    std::wstring s = GetText();
                    std::wstring sel = (srcA < srcB) ? s.substr(srcA, srcB - srcA) : std::wstring();
                    Window* w = GetWindow();
                    if (w && !sel.empty()) {
                        DragDataBuilder b; b.AddText(sel);
                        UIElement* self = this; b.AddCustom(L"ZufyUI.TextSource", &self, sizeof(self));
                        DWORD eff = w->BeginDrag(b, DROPEFFECT_COPY | DROPEFFECT_MOVE);
                        if ((eff & DROPEFFECT_MOVE) && !readOnly_) {
                            if (selfDrag_ && dropPos_ >= 0) {   // 同控件：先删原选区，再把内容插到落点
                                std::wstring t = s;
                                std::wstring moved = t.substr(srcA, srcB - srcA);
                                t.erase(srcA, srcB - srcA);
                                int dst = dropPos_; if (dst > srcB) dst -= (srcB - srcA);
                                if (dst < 0) dst = 0; if (dst > (int)t.size()) dst = (int)t.size();
                                t.insert(dst, moved);
                                SetText(t);
                                SetSelection(dst, dst + (int)moved.size());
                            } else {   // 拖到别的控件：只删原选中
                                SetText(s.substr(0, srcA) + s.substr(srcB));
                                cursorPos_ = srcA; selectionAnchor_ = srcA;
                                selectionStart_ = selectionEnd_ = srcA;
                            }
                        }
                    }
                    dragArm_ = false;
                    RequestRepaint();
                }
                MouseMove.Fire(x, y);
                return;
            }
            if (focused_ && (GetKeyState(VK_LBUTTON) & 0x8000)) {
                int pos = GetCharIndexFromX(x - arrangedRect_.x - 5 + scrollX_);
                cursorPos_ = pos;
                selectionStart_ = min(selectionAnchor_, pos);
                selectionEnd_ = max(selectionAnchor_, pos);
                ResetCursorBlink();
                EnsureCursorVisible();
                RequestRepaint();
            }
            MouseMove.Fire(x, y);
        }
        void OnMouseUp(float x, float y) override {
            if (clearButtonPressed_) {
                const bool fire = ClearButtonHit(x, y);
                clearButtonPressed_ = false;
                if (fire && !readOnly_) SetText(L"");
                RequestRepaint();
                return;
            }
            if (passwordTogglePressed_) {
                const bool fire = PasswordRevealButtonHit(x, y);
                passwordTogglePressed_ = false;
                if (fire) TogglePasswordReveal();
                RequestRepaint();
                return;
            }
            if (dragArm_ && !dragMoved_) {   // 点了选区内但没拖动 → 折叠到点击处（与 Windows 一致）
                cursorPos_ = dragClickPos_; selectionAnchor_ = dragClickPos_;
                selectionStart_ = selectionEnd_ = dragClickPos_;
                RequestRepaint();
            }
            dragArm_ = false;
        }
        void OnPointerCancel() override {
            passwordTogglePressed_ = clearButtonPressed_ = false;
            dragArm_ = dragMoved_ = false;
            OnMouseLeave();
        }
        bool dragArm_ = false, dragMoved_ = false;
        float dragStartX_ = 0, dragStartY_ = 0;
        int dragClickPos_ = 0;
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            if (!focused_) return;
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;

            if (ctrl) {
                switch (key) {
                case 'C': Copy(); return;
                case 'X': if (!readOnly_) Cut(); return;
                case 'V': if (!readOnly_) Paste(); return;
                case 'A': SelectAll(); return;
                case 'Z': if (!readOnly_) Undo(); return;
                case 'Y': if (!readOnly_) Redo(); return;
                default: return;
                }
            }

            if (readOnly_ && (key == VK_BACK || key == VK_DELETE)) {
                KeyDown.Fire(key, lParam);
                return;
            }

            switch (key) {
            case VK_LEFT: {
                int np = max(0, cursorPos_ - 1);
                if (np > 0 && detail::IsLowSurrogate(text_[np])) np--;   // 落在低代理上 → 跳过整对
                if (shift) {
                    if (selectionStart_ == selectionEnd_) selectionAnchor_ = cursorPos_;
                    cursorPos_ = np;
                    selectionStart_ = min(selectionAnchor_, cursorPos_);
                    selectionEnd_ = max(selectionAnchor_, cursorPos_);
                }
                else { cursorPos_ = np; selectionStart_ = selectionEnd_ = cursorPos_; }
                ResetCursorBlink(); EnsureCursorVisible(); RequestRepaint(); break;
            }
            case VK_RIGHT: {
                int np = min((int)text_.size(), cursorPos_ + 1);
                if (np < (int)text_.size() && detail::IsLowSurrogate(text_[np])) np++;   // 落在低代理上 → 跳过整对
                if (shift) {
                    if (selectionStart_ == selectionEnd_) selectionAnchor_ = cursorPos_;
                    cursorPos_ = np;
                    selectionStart_ = min(selectionAnchor_, cursorPos_);
                    selectionEnd_ = max(selectionAnchor_, cursorPos_);
                }
                else { cursorPos_ = np; selectionStart_ = selectionEnd_ = cursorPos_; }
                ResetCursorBlink(); EnsureCursorVisible(); RequestRepaint(); break;
            }
            case VK_HOME:
                if (shift) {
                    if (selectionStart_ == selectionEnd_) selectionAnchor_ = cursorPos_;
                    cursorPos_ = 0;
                    selectionStart_ = min(selectionAnchor_, cursorPos_);
                    selectionEnd_ = max(selectionAnchor_, cursorPos_);
                }
                else { cursorPos_ = 0; selectionStart_ = selectionEnd_ = 0; }
                ResetCursorBlink(); EnsureCursorVisible(); RequestRepaint(); break;
            case VK_END:
                if (shift) {
                    if (selectionStart_ == selectionEnd_) selectionAnchor_ = cursorPos_;
                    cursorPos_ = (int)text_.size();
                    selectionStart_ = min(selectionAnchor_, cursorPos_);
                    selectionEnd_ = max(selectionAnchor_, cursorPos_);
                }
                else { cursorPos_ = (int)text_.size(); selectionStart_ = selectionEnd_ = cursorPos_; }
                ResetCursorBlink(); EnsureCursorVisible(); RequestRepaint(); break;
            case VK_BACK:
                if (selectionStart_ != selectionEnd_) DeleteSelection();
                else if (cursorPos_ > 0) {
                    int n = 1;
                    if (cursorPos_ >= 2 && detail::IsLowSurrogate(text_[cursorPos_ - 1]) && detail::IsHighSurrogate(text_[cursorPos_ - 2])) n = 2;   // 退掉整个代理对
                    text_.erase(cursorPos_ - n, n);
                    cursorPos_ -= n; selectionStart_ = selectionEnd_ = cursorPos_; selectionAnchor_ = cursorPos_;
                }
                UpdateDisplayLayout();
                UpdateFullDisplayLayout();
                PushUndoState();
                TextChanged(text_);
                ResetCursorBlink(); EnsureCursorVisible(); InvalidateLayout(); RequestRepaint(); break;
            case VK_DELETE:
                if (selectionStart_ != selectionEnd_) DeleteSelection();
                else if (cursorPos_ < (int)text_.size()) {
                    int n = 1;
                    if (cursorPos_ + 1 < (int)text_.size() && detail::IsHighSurrogate(text_[cursorPos_]) && detail::IsLowSurrogate(text_[cursorPos_ + 1])) n = 2;   // 删掉整个代理对
                    text_.erase(cursorPos_, n);
                    selectionStart_ = selectionEnd_ = cursorPos_; selectionAnchor_ = cursorPos_;
                }
                UpdateDisplayLayout();
                UpdateFullDisplayLayout();
                PushUndoState();
                TextChanged(text_);
                ResetCursorBlink(); EnsureCursorVisible(); InvalidateLayout(); RequestRepaint(); break;
            case VK_RETURN: ReturnPressed(); break;
            default: break;
            }
            KeyDown.Fire(key, lParam);
        }
        void OnChar(wchar_t ch) override {
            if (!focused_ || readOnly_) return;
            std::wstring add;
            if (detail::IsHighSurrogate(ch)) { pendingHighSurrogate_ = ch; return; }
            const wchar_t hi = std::exchange(pendingHighSurrogate_, wchar_t{});
            if (detail::IsLowSurrogate(ch)) {
                if (!hi) return;
                add.push_back(hi);
            }
            add.push_back(ch);
            for (wchar_t c : add) if (c < 32 || c == L'\r' || c == L'\n') return;
            if (!InsertUserText(std::move(add))) return;
            for (wchar_t c : add) Char.Fire(c);
        }
        void OnFocus() override {
            focused_ = true; showCursor_ = true; cursorBlinkTime_ = 0.0f;
            ScheduleCursorBlink();
            EnsureCursorVisible();
            RequestRepaint();
            Focused.Fire();
        }
        void OnBlur() override {
            CancelCursorBlink();
            focused_ = false; showCursor_ = false; cursorBlinkTime_ = 0.0f;
            pendingHighSurrogate_ = 0;
            // 失去焦点：重置自身输入法状态（组合串/下划线）——程序侧由 Window 统一取消 IME 组合
            if (hasComposition_) { hasComposition_ = false; compositionText_.clear(); UpdateDisplayLayout(); UpdateFullDisplayLayout(); }
            selectionStart_ = selectionEnd_ = cursorPos_; selectionAnchor_ = cursorPos_;
            RequestRepaint();
            Blurred.Fire();
        }
        void AttachWindowRecursive(Window* w) override {
            if (!w) {
                CancelCursorBlink();
                focused_ = showCursor_ = hovered_ = dropCaret_ = false;
                passwordToggleHovered_ = passwordTogglePressed_ = false;
                clearButtonHovered_ = clearButtonPressed_ = false;
                cursorBlinkTime_ = hoverProgress_ = 0.0f;
                pendingHighSurrogate_ = 0;
                compositionCursorPos_ = 0;
                if (hasComposition_) {
                    hasComposition_ = false;
                    compositionText_.clear();
                    UpdateDisplayLayout();
                    UpdateFullDisplayLayout();
                }
            }
            UIElement::AttachWindowRecursive(w);
        }
        void OnMouseEnter() override { hovered_ = true; RequestRepaint(); MouseEnter.Fire(); }
        void OnMouseLeave() override {
            hovered_ = false;
            passwordToggleHovered_ = false;
            passwordTogglePressed_ = false;
            clearButtonHovered_ = false;
            clearButtonPressed_ = false;
            RequestRepaint();
            MouseLeave.Fire();
        }
        void UpdateAnimation(float deltaTime) override {
            const float previousHover = hoverProgress_;
            float target = hovered_ ? 1.0f : 0.0f;
            if (hoverProgress_ < target) { hoverProgress_ += hoverAnimSpeed_ * deltaTime; if (hoverProgress_ > target) hoverProgress_ = target; }
            else if (hoverProgress_ > target) { hoverProgress_ -= hoverAnimSpeed_ * deltaTime; if (hoverProgress_ < target) hoverProgress_ = target; }

            if (previousHover != hoverProgress_) RequestRepaint();
        }
        bool HasActiveAnimation() const override {
            const float epsilon = 0.001f;
            bool hoverAnim = (hovered_ ? (hoverProgress_ < 1.0f - epsilon) : (hoverProgress_ > epsilon));
            return hoverAnim;
        }
        void ReleaseDeviceResources() override {
            bgBrush_.Reset(); borderBrush_.Reset(); textBrush_.Reset();
            placeholderBrush_.Reset(); selectionBrush_.Reset(); cursorBrush_.Reset();
            compositionBrush_.Reset();
            passwordToggleBrush_.Reset();
            passwordToggleHoverBrush_.Reset();
            passwordEyeGeometry_.Reset();
            UIElement::ReleaseDeviceResources();
        }

        // 字体变化时重建文本布局
        void OnFontChanged() override {
            UpdateDisplayLayout();
            UpdateFullDisplayLayout();
            EnsureCursorVisible();
            UIElement::OnFontChanged();
        }

    private:
        bool ShowPasswordRevealButton() const {
            return passwordMode_ && passwordRevealButtonVisible_ && arrangedRect_.width > 40.0f;
        }
        float PasswordRevealButtonWidth() const {
            if (!ShowPasswordRevealButton()) return 0.0f;
            return min(DefaultPasswordRevealButtonWidth, arrangedRect_.width * 0.3f);
        }
        Rect PasswordRevealButtonRect() const {
            const float w = PasswordRevealButtonWidth();
            return Rect(arrangedRect_.x + arrangedRect_.width - w - 3.0f,
                arrangedRect_.y + 3.0f, w, max(0.0f, arrangedRect_.height - 6.0f));
        }
        bool ShowClearButton() const {
            return clearButtonEnabled_ && !readOnly_ && !text_.empty() && arrangedRect_.width > 40.0f;
        }
        float ClearButtonWidth() const {
            if (!ShowClearButton()) return 0.0f;
            return min(DefaultPasswordRevealButtonWidth, arrangedRect_.width * 0.3f);
        }
        Rect ClearButtonRect() const {
            const float w = ClearButtonWidth();
            const float rightReserve = PasswordRevealButtonWidth();
            return Rect(arrangedRect_.x + arrangedRect_.width - rightReserve - w - 3.0f,
                arrangedRect_.y + 3.0f, w, max(0.0f, arrangedRect_.height - 6.0f));
        }
        float RightTextPadding() const {
            const float buttonW = PasswordRevealButtonWidth() + ClearButtonWidth();
            return 5.0f + (buttonW > 0.0f ? buttonW + 2.0f : 0.0f);
        }
        bool PasswordRevealButtonHit(float x, float y) const {
            return ShowPasswordRevealButton() && PasswordRevealButtonRect().Contains(x, y);
        }
        bool ClearButtonHit(float x, float y) const {
            return ShowClearButton() && ClearButtonRect().Contains(x, y);
        }
        void DrawClearButton(ID2D1RenderTarget* rt) {
            if (!rt || !ShowClearButton()) return;
            const Rect r = ClearButtonRect();
            if (r.width <= 1.0f || r.height <= 1.0f) return;
            if (clearButtonHovered_ || clearButtonPressed_) {
                D2D1_COLOR_F hover = textColor_;
                hover.a = clearButtonPressed_ ? 0.16f : 0.09f;
                if (!passwordToggleHoverBrush_) rt->CreateSolidColorBrush(hover, passwordToggleHoverBrush_.GetAddressOf());
                else passwordToggleHoverBrush_->SetColor(hover);
                if (passwordToggleHoverBrush_)
                    rt->FillRoundedRectangle(
                        D2D1::RoundedRect(r.ToD2D(), 4.0f, 4.0f),
                        passwordToggleHoverBrush_.Get());
            }
            D2D1_COLOR_F color = textColor_;
            color.a *= clearButtonHovered_ ? 0.90f : 0.64f;
            if (!passwordToggleBrush_) rt->CreateSolidColorBrush(color, passwordToggleBrush_.GetAddressOf());
            else passwordToggleBrush_->SetColor(color);
            if (!passwordToggleBrush_) return;
            const float cx = r.x + r.width * 0.5f;
            const float cy = r.y + r.height * 0.5f;
            const float half = min(r.width, r.height) * 0.17f;
            rt->DrawLine(D2D1::Point2F(cx - half, cy - half),
                D2D1::Point2F(cx + half, cy + half), passwordToggleBrush_.Get(), 1.4f);
            rt->DrawLine(D2D1::Point2F(cx + half, cy - half),
                D2D1::Point2F(cx - half, cy + half), passwordToggleBrush_.Get(), 1.4f);
        }
        void DrawPasswordRevealButton(ID2D1RenderTarget* rt) {
            if (!rt || !ShowPasswordRevealButton()) return;
            const Rect r = PasswordRevealButtonRect();
            if (r.width <= 1.0f || r.height <= 1.0f) return;
            if (passwordToggleHovered_ || passwordTogglePressed_) {
                D2D1_COLOR_F hc = (revealPassword_ ? accentColor_ : textColor_);
                hc.a = (passwordTogglePressed_ ? 0.16f : 0.09f);
                if (!passwordToggleHoverBrush_) rt->CreateSolidColorBrush(hc, passwordToggleHoverBrush_.GetAddressOf());
                else passwordToggleHoverBrush_->SetColor(hc);
                if (passwordToggleHoverBrush_)
                    rt->FillRoundedRectangle(D2D1::RoundedRect(r.ToD2D(), 4.0f, 4.0f), passwordToggleHoverBrush_.Get());
            }
            const D2D1_COLOR_F c = revealPassword_ ? accentColor_ : textColor_;
            if (!passwordToggleBrush_) rt->CreateSolidColorBrush(c, passwordToggleBrush_.GetAddressOf());
            else passwordToggleBrush_->SetColor(c);
            if (!passwordToggleBrush_) return;

            const float cx = r.x + r.width * 0.5f;
            const float cy = r.y + r.height * 0.5f;
            // A square design box preserves the eye's optical proportions at
            // every input height. Cache the curved outline instead of squeezing
            // an ellipse to the available rectangular button dimensions.
            const float size = min(20.0f, max(0.0f, min(r.width, r.height) - 4.0f));
            if (size <= 1.0f) return;
            if (!passwordEyeGeometry_) {
                ComPtr<ID2D1Factory> factory; rt->GetFactory(&factory);
                if (!factory) return;
                ComPtr<ID2D1PathGeometry> geometry; ComPtr<ID2D1GeometrySink> sink;
                if (FAILED(factory->CreatePathGeometry(&geometry)) || FAILED(geometry->Open(&sink))) return;
                sink->BeginFigure(D2D1::Point2F(1.5f,10), D2D1_FIGURE_BEGIN_HOLLOW);
                sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(3.7f,5.2f),D2D1::Point2F(6.5f,3.5f),D2D1::Point2F(10,3.5f)));
                sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(13.5f,3.5f),D2D1::Point2F(16.3f,5.2f),D2D1::Point2F(18.5f,10)));
                sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(16.3f,14.8f),D2D1::Point2F(13.5f,16.5f),D2D1::Point2F(10,16.5f)));
                sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(6.5f,16.5f),D2D1::Point2F(3.7f,14.8f),D2D1::Point2F(1.5f,10)));
                sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                if (FAILED(sink->Close())) return;
                passwordEyeGeometry_ = geometry;
            }
            D2D1_MATRIX_3X2_F old; rt->GetTransform(&old);
            rt->SetTransform(D2D1::Matrix3x2F::Scale(size/20,size/20) *
                D2D1::Matrix3x2F::Translation(cx-size/2,cy-size/2) * old);
            rt->DrawGeometry(passwordEyeGeometry_.Get(), passwordToggleBrush_.Get(), 1.5f);
            if (revealPassword_) {
                rt->DrawLine(D2D1::Point2F(3,3),D2D1::Point2F(17,17),passwordToggleBrush_.Get(),1.5f);
            }
            else rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(10,10),3,3),passwordToggleBrush_.Get(),1.5f);
            rt->SetTransform(old);
        }

        float GetCompositionTextWidth() const {
            if (hasComposition_ && !compositionText_.empty()) {
                IDWriteFactory* dwriteFactory = FontManager::Instance().GetFactory();
                IDWriteTextFormat* fmt = GetFontFormat();
                if (dwriteFactory && fmt) {
                    ComPtr<IDWriteTextLayout> layout;
                    dwriteFactory->CreateTextLayout(
                        compositionText_.c_str(), (UINT32)compositionText_.length(),
                        fmt, 10000.0f, 10000.0f, &layout);
                    if (layout) {
                        DWRITE_TEXT_METRICS metrics;
                        layout->GetMetrics(&metrics);
                        return metrics.width;
                    }
                }
            }
            return 0.0f;
        }

        void UpdateDisplayLayout() {
            displayTextLayout_.Reset();
            if (text_.empty()) return;
            IDWriteFactory* dwriteFactory = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = GetFontFormat();
            if (!dwriteFactory || !fmt) return;
            std::wstring displayText = (passwordMode_ && !revealPassword_) ? std::wstring(text_.size(), L'\u2022') : text_;
            dwriteFactory->CreateTextLayout(displayText.c_str(), (UINT32)displayText.length(),
                fmt, 10000.0f, 10000.0f, &displayTextLayout_);
        }

        void UpdateFullDisplayLayout() {
            fullDisplayLayout_.Reset();
            IDWriteFactory* dwriteFactory = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = GetFontFormat();
            if (!dwriteFactory || !fmt) return;
            std::wstring fullText = text_;
            if (hasComposition_ && !compositionText_.empty()) {
                int insertPos = min(cursorPos_, (int)fullText.size());
                fullText.insert(insertPos, compositionText_);
            }
            if (passwordMode_ && !revealPassword_) {
                fullText = std::wstring(fullText.size(), L'\u2022');
            }
            if (fullText.empty()) return;
            dwriteFactory->CreateTextLayout(fullText.c_str(), (UINT32)fullText.length(),
                fmt, 10000.0f, 10000.0f, &fullDisplayLayout_);
            if (fullDisplayLayout_) {
                fullDisplayLayout_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
                if (hasComposition_ && !compositionText_.empty()) {
                    int start = min(cursorPos_, (int)text_.size());
                    int length = (int)compositionText_.size();
                    fullDisplayLayout_->SetUnderline(TRUE, DWRITE_TEXT_RANGE{ (UINT32)start, (UINT32)length });
                }
            }
        }

        void CancelCursorBlink() {
            if (cursorBlinkToken_) {
                detail::CancelWindowDeadline(GetWindow(), cursorBlinkToken_);
                cursorBlinkToken_ = 0;
            }
        }
        // Cursor blink is a discrete timed event, not continuous animation.
        // A Window deadline wakes only when the caret must toggle; keeping
        // HasActiveAnimation() true while merely waiting forced a 60 Hz empty
        // present loop and, on the old fallback path, full-window frames.
        void ScheduleCursorBlink() {
            CancelCursorBlink();
            if (!focused_ || cursorBlinkInterval_ <= 0.0f) return;
            Window* w = GetWindow();
            if (!w) return;
            auto life = lifetime_;
            const uint64_t delayMs = (uint64_t)max(
                1.0, ceil((double)cursorBlinkInterval_ * 1000.0));
            cursorBlinkToken_ = detail::RegisterWindowDeadline(
                w, GetTickCount64() + delayMs, [this, life] {
                    if (!life->alive.load(std::memory_order_acquire)) return;
                    cursorBlinkToken_ = 0;
                    if (!focused_) return;
                    showCursor_ = !showCursor_;
                    cursorBlinkTime_ = 0.0f;
                    RequestRepaint();
                    ScheduleCursorBlink();
                });
        }
        void ResetCursorBlink() {
            showCursor_ = true;
            cursorBlinkTime_ = 0.0f;
            ScheduleCursorBlink();
        }

        float GetTextPositionX(int charIndex) const {
            if (fullDisplayLayout_) {
                DWRITE_HIT_TEST_METRICS metrics; float x, y;
                fullDisplayLayout_->HitTestTextPosition(charIndex, false, &x, &y, &metrics);
                return x;
            }
            if (displayTextLayout_) {
                DWRITE_HIT_TEST_METRICS metrics; float x, y;
                displayTextLayout_->HitTestTextPosition(charIndex, false, &x, &y, &metrics);
                return x;
            }
            if (text_.empty()) return 0.0f;
            return charIndex * 7.0f;
        }
        int GetCharIndexFromX(float x) const {
            if (fullDisplayLayout_) {
                BOOL isTrailingHit = FALSE; BOOL isInside = FALSE;
                DWRITE_HIT_TEST_METRICS metrics;
                fullDisplayLayout_->HitTestPoint(x, 0.0f, &isTrailingHit, &isInside, &metrics);
                int pos = metrics.textPosition;
                if (isTrailingHit) pos += metrics.length;
                return TextBoundary(pos, isTrailingHit != FALSE);
            }
            if (displayTextLayout_) {
                BOOL isTrailingHit = FALSE; BOOL isInside = FALSE;
                DWRITE_HIT_TEST_METRICS metrics;
                displayTextLayout_->HitTestPoint(x, 0.0f, &isTrailingHit, &isInside, &metrics);
                int pos = metrics.textPosition;
                if (isTrailingHit) pos += metrics.length;
                return TextBoundary(pos, isTrailingHit != FALSE);
            }
            if (text_.empty()) return 0;
            int pos = (int)(x / 7.0f);
            return TextBoundary(pos);
        }
        void DeleteSelection() {
            if (selectionStart_ == selectionEnd_) return;
            text_.erase(selectionStart_, selectionEnd_ - selectionStart_);
            cursorPos_ = selectionStart_; selectionEnd_ = selectionStart_; selectionAnchor_ = cursorPos_;
            UpdateDisplayLayout();
            UpdateFullDisplayLayout();
            EnsureCursorVisible(); InvalidateLayout(); RequestRepaint();
        }
        void PushUndoState() {
            if (undoIndex_ >= 0 && undoIndex_ < (int)undoStack_.size() - 1)
                undoStack_.erase(undoStack_.begin() + undoIndex_ + 1, undoStack_.end());
            undoStack_.push_back(text_);
            undoIndex_ = (int)undoStack_.size() - 1;
        }
        public:
        void Undo() {
            if (undoIndex_ > 0) {
                undoIndex_--;
                SetTextWithoutHistory(undoStack_[undoIndex_]);
                TextChanged(text_);
                EnsureCursorVisible();
                InvalidateLayout();
                RequestRepaint();
            }
        }
        void Redo() {
            if (undoIndex_ >= 0 && undoIndex_ < (int)undoStack_.size() - 1) {
                undoIndex_++;
                SetTextWithoutHistory(undoStack_[undoIndex_]);
                TextChanged(text_);
                EnsureCursorVisible();
                InvalidateLayout();
                RequestRepaint();
            }
        }
        void SetTextWithoutHistory(const std::wstring& text) {
            text_ = text;
            LimitText(text_, maxLength_);
            pendingHighSurrogate_ = 0;
            cursorPos_ = (int)text_.size(); selectionStart_ = selectionEnd_ = cursorPos_; selectionAnchor_ = cursorPos_;
            UpdateDisplayLayout();
            UpdateFullDisplayLayout();
            EnsureCursorVisible();
        }
        void ClearUndoHistory() { undoStack_.clear(); undoIndex_ = -1; }
        void Copy() {
            if (selectionStart_ == selectionEnd_) return;
            std::wstring sel = text_.substr(selectionStart_, selectionEnd_ - selectionStart_);
            HWND owner = GetWindow() ? GetWindow()->GetHwnd() : GetActiveWindow();
            if (OpenClipboard(owner)) {
                EmptyClipboard();
                size_t size = (sel.size() + 1) * sizeof(wchar_t);
                HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, size);
                if (hMem) {
                    memcpy(GlobalLock(hMem), sel.c_str(), size);
                    GlobalUnlock(hMem);
                    SetClipboardData(CF_UNICODETEXT, hMem);
                }
                CloseClipboard();
            }
        }
        void Paste() {
            if (readOnly_) return;
            HWND owner = GetWindow() ? GetWindow()->GetHwnd() : GetActiveWindow();
            if (!OpenClipboard(owner)) return;
            HANDLE hData = GetClipboardData(CF_UNICODETEXT);
            if (hData) {
                wchar_t* pData = (wchar_t*)GlobalLock(hData);
                if (pData) {
                    std::wstring pasteText(pData);
                    GlobalUnlock(hData);
                    CloseClipboard();
                    InsertUserText(std::move(pasteText));
                    return;
                }
            }
            CloseClipboard();
        }
        void Cut() {
            Copy();
            if (selectionStart_ != selectionEnd_) {
                DeleteSelection();
                UpdateDisplayLayout();
                UpdateFullDisplayLayout();
                PushUndoState();
                TextChanged(text_);
                ResetCursorBlink(); EnsureCursorVisible(); InvalidateLayout(); RequestRepaint();
            }
        }
        void SelectAll() {
            selectionStart_ = 0; selectionEnd_ = (int)text_.size(); cursorPos_ = selectionEnd_; selectionAnchor_ = 0;
            EnsureCursorVisible();
            InvalidateLayout();
            RequestRepaint();
        }

        private:
        static void LimitText(std::wstring& text, int limit) {
            if (limit < 0 || text.size() <= (size_t)limit) return;
            if (limit > 0 && detail::IsSurrogatePair(text[(size_t)limit - 1], text[(size_t)limit]))
                --limit;
            text.resize((size_t)max(0, limit));
        }
        int TextBoundary(int pos, bool forward = false) const {
            pos = max(0, min((int)text_.size(), pos));
            if (pos > 0 && pos < (int)text_.size() &&
                detail::IsSurrogatePair(text_[(size_t)pos - 1], text_[(size_t)pos]))
                return pos + (forward ? 1 : -1);
            return pos;
        }
        bool InsertUserText(std::wstring s, int dropPosition = -1) {
            if (readOnly_) return false;
            const bool dropping = dropPosition >= 0;
            const int start = dropping ? TextBoundary(dropPosition) : selectionStart_;
            const int selected = dropping ? 0 : selectionEnd_ - selectionStart_;
            s.erase(std::remove_if(s.begin(), s.end(),
                [](wchar_t c) { return c == L'\r' || c == L'\n'; }), s.end());
            if (maxLength_ >= 0) {
                const int remain = maxLength_ - (int)text_.size() + selected;
                if (remain <= 0 || (dropping && s.size() > (size_t)remain)) return false;
                LimitText(s, remain);
            }
            if (s.empty()) return false;
            for (size_t i = 0; i < s.size(); ++i) {
                if (detail::IsHighSurrogate(s[i])) {
                    if (i + 1 == s.size() || !detail::IsLowSurrogate(s[i + 1])) return false;
                    ++i;
                }
                else if (detail::IsLowSurrogate(s[i])) return false;
            }
            if (inputFilter_)
                for (wchar_t c : s) if (!inputFilter_(c)) return false;
            text_.replace((size_t)start, (size_t)selected, s);
            cursorPos_ = start + (int)s.size();
            selectionStart_ = selectionEnd_ = selectionAnchor_ = cursorPos_;
            UpdateDisplayLayout();
            UpdateFullDisplayLayout();
            PushUndoState();
            TextChanged(text_);
            AccessibilityNotifyPropertyChanged();
            ResetCursorBlink();
            EnsureCursorVisible();
            InvalidateLayout();
            RequestRepaint();
            return true;
        }
        void EnsureCursorVisible() {
            int globalCursorPos = cursorPos_;
            if (hasComposition_ && !compositionText_.empty()) {
                globalCursorPos += max(0, min(compositionCursorPos_, (int)compositionText_.size()));
            }
            float cursorX = GetTextPositionX(globalCursorPos);
            float leftPadding = 5.0f;
            float rightPadding = RightTextPadding();
            float viewWidth = arrangedRect_.width - leftPadding - rightPadding;

            if (cursorX < scrollX_ + leftPadding) {
                scrollX_ = cursorX - leftPadding;
                if (scrollX_ < 0) scrollX_ = 0;
            }
            else if (cursorX > scrollX_ + viewWidth) {
                scrollX_ = cursorX - viewWidth;
            }
            float maxScroll = max(0.0f, GetTextWidth() - viewWidth);
            if (scrollX_ > maxScroll) scrollX_ = maxScroll;
            if (scrollX_ < 0) scrollX_ = 0;
        }

        float GetTextWidth() const {
            if (fullDisplayLayout_) {
                DWRITE_TEXT_METRICS metrics;
                fullDisplayLayout_->GetMetrics(&metrics);
                return metrics.width;
            }
            if (displayTextLayout_) {
                DWRITE_TEXT_METRICS metrics;
                displayTextLayout_->GetMetrics(&metrics);
                return metrics.width;
            }
            return 0.0f;
        }

        std::wstring text_;
        std::wstring placeholder_;
        bool readOnly_ = false;
        bool revealPassword_ = false;
        bool passwordRevealButtonVisible_ = true;
        bool passwordToggleHovered_ = false;
        bool passwordTogglePressed_ = false;
        bool clearButtonEnabled_ = false;
        bool clearButtonHovered_ = false;
        bool clearButtonPressed_ = false;
        std::function<bool(wchar_t)> inputFilter_;
        D2D1_COLOR_F placeholderColor_ = D2D1::ColorF(0.6f, 0.6f, 0.6f, 1.0f);
        int cursorPos_;
        int selectionStart_, selectionEnd_;
        int selectionAnchor_;
        bool focused_;
        bool showCursor_;
        float cursorBlinkTime_;
        uint64_t cursorBlinkToken_ = 0;
        bool hovered_;
        float hoverProgress_;
        ComPtr<IDWriteTextLayout> displayTextLayout_;
        ComPtr<IDWriteTextLayout> fullDisplayLayout_;
        D2D1_COLOR_F bgColor_, borderColor_, textColor_, selectionColor_;
        std::optional<D2D1_COLOR_F> focusedBgColor_, focusedBorderColor_;
        D2D1_COLOR_F cursorColor_ = D2D1::ColorF(0, 0, 0, 1);
        float cursorThickness_ = 1.0f;
        bool indicatorAlwaysVisible_ = true;
        bool error_ = false;
        bool imeEnabled_ = true;                                            // 关掉后不关联 IME（输入法）
        wchar_t pendingHighSurrogate_ = 0;                                  // 代理对高代理暂存（等低代理凑成完整 emoji）
        D2D1_COLOR_F accentColor_ = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
        D2D1_COLOR_F errorColor_ = D2D1::ColorF(0.80f, 0.13f, 0.13f, 1.0f);
        float indicatorThickness_ = 2.5f;
        ComPtr<ID2D1SolidColorBrush> indicatorBrush_;
        D2D1_COLOR_F hoverBgColor_, hoverBorderColor_;
        std::vector<std::wstring> undoStack_;
        int undoIndex_;
        bool passwordMode_;
        int maxLength_;
        float cursorBlinkInterval_;
        float hoverAnimSpeed_;
        float scrollX_;
        std::wstring compositionText_;
        bool hasComposition_;
        int compositionCursorPos_;

        ComPtr<ID2D1SolidColorBrush> bgBrush_;
        ComPtr<ID2D1SolidColorBrush> borderBrush_;
        ComPtr<ID2D1SolidColorBrush> textBrush_;
        ComPtr<ID2D1SolidColorBrush> placeholderBrush_;
        ComPtr<ID2D1SolidColorBrush> selectionBrush_;
        ComPtr<ID2D1SolidColorBrush> cursorBrush_;
        ComPtr<ID2D1SolidColorBrush> compositionBrush_;
        ComPtr<ID2D1SolidColorBrush> passwordToggleBrush_;
        ComPtr<ID2D1SolidColorBrush> passwordToggleHoverBrush_;
        ComPtr<ID2D1PathGeometry> passwordEyeGeometry_;
    };

    // ---------- 下拉框（最终增强版） ----------
    inline std::shared_ptr<const ControlTemplate> DefaultComboBoxItemTemplate() {
        static const auto value = [] {
            auto result = std::make_shared<ControlTemplate>();
            result->name = L"Fluent.ComboBox.Item";
            result->root.id = L"row";
            result->root.stylePart = L"dropdown.item";
            result->root.layout = TemplateLayoutKind::Overlay;

            TemplateNode text;
            text.id = L"text";
            text.stylePart = L"dropdown.item.text";
            text.kind = TemplateNodeKind::Text;
            text.margin = Thickness(12, 0, 4, 0);
            result->root.children.push_back(std::move(text));

            TemplateNode indicator;
            indicator.id = L"indicator";
            indicator.stylePart = L"indicator";
            indicator.kind = TemplateNodeKind::Indicator;
            indicator.margin = Thickness(4, 0, 0, 0);
            result->root.children.push_back(std::move(indicator));
            return result;
        }();
        return value;
    }


} // namespace ZufyUI
