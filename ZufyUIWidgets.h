#pragma once
#include "ZufyUI.h"
#include "ZufyUIImages.h"

namespace ZufyUI {

    enum class TextHAlign { Left, Center, Right };

    inline void DrawTextWithEllipsis(ID2D1RenderTarget* rt,
        const std::wstring& text,
        const D2D1_RECT_F& rect,
        const D2D1_COLOR_F& color,
        const FontSpec& spec,
        ComPtr<ID2D1SolidColorBrush>& textBrush,
        IDWriteTextFormat* textFormat = nullptr,
        bool forceNoWrap = false,
        TextHAlign align = TextHAlign::Left) {
        if (text.empty() || !rt) return;

        IDWriteTextFormat* fmt = textFormat;
        if (!fmt) fmt = FontManager::Instance().GetFormat(spec);
        if (!fmt) return;

        IDWriteFactory* dwriteFactory = FontManager::Instance().GetFactory();
        if (!dwriteFactory) return;

        float maxWidth = rect.right - rect.left;
        float maxHeight = rect.bottom - rect.top;
        if (maxWidth <= 0.0f || maxHeight <= 0.0f) return;

        FontManager& fm = FontManager::Instance();
        // 热路径：显示布局缓存命中（key=原文本+宽高+格式）→ 直接画，跳过整段"测量 + 二分截断"
        ComPtr<IDWriteTextLayout> finalLayout = fm.GetDisplayLayout(text, fmt, maxWidth, maxHeight, forceNoWrap);
        if (!finalLayout) {
            // 未命中：原始布局（也走缓存）测宽 → 超宽二分截断（中间 layout 不缓存）
            ComPtr<IDWriteTextLayout> measureLayout = fm.GetRawLayout(text, fmt, maxWidth, maxHeight, forceNoWrap);
            if (!measureLayout) return;
            DWRITE_TEXT_METRICS metrics;
            measureLayout->GetMetrics(&metrics);
            std::wstring displayText = text;
            if (metrics.width > maxWidth && displayText.length() > 3) {
                const std::wstring suffix = L"...";
                int len = (int)displayText.length();
                int lo = 0, hi = len - 1, best = -1;
                while (lo <= hi) {
                    int mid = (lo + hi) / 2;
                    std::wstring test;                       // reserve+assign 消掉 substr/+ 的临时分配
                    test.reserve((size_t)mid + suffix.size());
                    test.assign(displayText, 0, mid);
                    test += suffix;
                    ComPtr<IDWriteTextLayout> testLayout;
                    dwriteFactory->CreateTextLayout(test.c_str(), (UINT32)test.length(),
                        fmt, maxWidth, maxHeight, &testLayout);
                    if (!testLayout) break;
                    if (forceNoWrap) testLayout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                    DWRITE_TEXT_METRICS tm;
                    testLayout->GetMetrics(&tm);
                    if (tm.width <= maxWidth) { best = mid; lo = mid + 1; }
                    else hi = mid - 1;
                }
                displayText = (best >= 0) ? (displayText.substr(0, best) + suffix) : suffix;
                finalLayout = fm.GetRawLayout(displayText, fmt, maxWidth, maxHeight, forceNoWrap);
            }
            else {
                finalLayout = measureLayout;   // 未截断 → 复用原始布局
            }
            if (!finalLayout) return;
            fm.CacheDisplayLayout(text, fmt, maxWidth, maxHeight, forceNoWrap, finalLayout.Get());
        }

        if (!textBrush) rt->CreateSolidColorBrush(color, textBrush.GetAddressOf());
        else textBrush->SetColor(color);

        DWRITE_TEXT_METRICS fm2{};
        finalLayout->GetMetrics(&fm2);
        float drawX = rect.left;
        if (align == TextHAlign::Center) drawX = rect.left + (maxWidth - fm2.width) / 2.0f;
        else if (align == TextHAlign::Right) drawX = rect.left + (maxWidth - fm2.width);
        if (drawX < rect.left) drawX = rect.left;
        rt->DrawTextLayout(D2D1::Point2F(Snap(drawX), Snap(rect.top)), finalLayout.Get(), textBrush.Get());
    }

    // ============================================================================
    // 图标系统（字形图标）—— 下沉到核心，任何控件（尤其基于 Label 的）都能用
    // ----------------------------------------------------------------------------
    // 用系统图标字体的字形当图标：Win11 = "Segoe Fluent Icons"，Win10 = "Segoe MDL2 Assets"，
    // 两者码点基本一致。运行期探测可用性，缺前者自动回退后者。
    //   - Icon 枚举值**就是字体码点本身**（`Icon::Add = 0xE710`），不维护平行码点表 → 不会漂移。
    //   - FontIcon 只画一个字形；Label::SetIcon 给"带文本的标签"加前置字形图标。
    // ============================================================================

    // ---- 图标字体族（运行期探测一次）----
    inline const std::wstring& IconFontFamily() {
        static const std::wstring family = []() -> std::wstring {
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            if (factory) {
                ComPtr<IDWriteFontCollection> coll;
                if (SUCCEEDED(factory->GetSystemFontCollection(&coll)) && coll) {
                    UINT32 index = 0; BOOL exists = FALSE;
                    if (SUCCEEDED(coll->FindFamilyName(L"Segoe Fluent Icons", &index, &exists)) && exists)
                        return L"Segoe Fluent Icons";
                }
            }
            return L"Segoe MDL2 Assets";
        }();
        return family;
    }

    // ---- 图标枚举：枚举值 = 字体码点（括号内为 MDL2 Assets 名称，便于对照/查图）----
    enum class Icon : unsigned short {
        None = 0x0000,

        // 常规操作
        Add = 0xE710,          // Add
        Remove = 0xE738,       // Remove
        Delete = 0xE74D,       // Delete
        Edit = 0xE70F,         // Edit
        Save = 0xE74E,         // Save
        Open = 0xE8E5,         // OpenFile
        Copy = 0xE8C8,         // Copy
        Cut = 0xE8C6,          // Cut
        Paste = 0xE77F,        // Paste
        Undo = 0xE7A7,         // Undo
        Redo = 0xE7A6,         // Redo
        Refresh = 0xE72C,      // Refresh
        Search = 0xE721,       // Search
        Filter = 0xE71C,       // Filter
        Settings = 0xE713,     // Settings
        More = 0xE712,         // More
        Close = 0xE8BB,        // ChromeClose
        Cancel = 0xE711,       // Cancel
        Check = 0xE73E,        // CheckMark
        Share = 0xE72D,        // Share
        Download = 0xE896,     // Download
        Upload = 0xE898,       // Upload
        Link = 0xE71B,         // Link
        Attach = 0xE723,       // Attach
        Send = 0xE724,         // Send
        Pin = 0xE718,          // Pin
        Sort = 0xE8CB,         // Sort
        Sync = 0xE895,         // Sync

        // 导航
        Home = 0xE80F,         // Home
        Back = 0xE72B,         // Back
        Forward = 0xE72A,      // Forward
        ChevronDown = 0xE70D,  // ChevronDown
        ChevronUp = 0xE70E,    // ChevronUp
        ChevronLeft = 0xE76B,  // ChevronLeft
        ChevronRight = 0xE76C, // ChevronRight
        GlobalNav = 0xE700,    // GlobalNavButton（汉堡菜单）
        AllApps = 0xE71D,      // AllApps
        Zoom = 0xE71E,         // Zoom

        // 状态 / 提示
        Info = 0xE946,         // Info
        Warning = 0xE7BA,      // Warning
        Error = 0xE783,        // ErrorBadge
        Success = 0xE930,      // Completed
        Help = 0xE897,         // Help
        Lock = 0xE72E,         // Lock
        Unlock = 0xE785,       // Unlock
        View = 0xE890,         // View（眼睛）

        // 对象
        Person = 0xE77B,       // Contact
        Mail = 0xE715,         // Mail
        Phone = 0xE717,        // Phone
        Calendar = 0xE787,     // Calendar
        Clock = 0xE823,        // Clock
        Folder = 0xE8B7,       // Folder
        File = 0xE7C3,         // Page
        Image = 0xE8B9,        // Picture
        Favorite = 0xE734,     // FavoriteStar
        FavoriteFill = 0xE735, // FavoriteStarFill
        Play = 0xE768,         // Play
        Pause = 0xE769,        // Pause
        Stop = 0xE71A,         // Stop
        Volume = 0xE767,       // Volume
    };

    // 取字形字符串（单码点）
    inline std::wstring IconGlyph(Icon icon) {
        unsigned short code = (unsigned short)icon;
        if (code == 0) return std::wstring();
        return std::wstring(1, (wchar_t)code);
    }

    // ---------- 标签（支持对齐、换行/省略号，最终修正版） ----------
    struct LabelRun {
        std::wstring text;
        std::optional<FontSpec> font;
        Color color = Color(0.0f, 0.0f, 0.0f, 0.0f);
        bool underline = false;
    };

    class Label : public UIElement {
    public:
        enum class RichTextClip { None, Clip, Ellipsis };
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Text; }
        std::wstring DefaultAccessibleName() const override { return text_; }
        std::wstring_view GetStyleControlType() const override { return L"Label"; }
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
            for (auto& child : children_) if (child) child->UpdateAnimation(deltaTime);
        }
        bool HasActiveAnimation() const override {
            if (UIElement::HasActiveAnimation()) return true;
            for (const auto& child : children_)
                if (child && child->HasActiveAnimation()) return true;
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
            if (content_) content_->UpdateAnimation(deltaTime);
            else if (label_) label_->UpdateAnimation(deltaTime);
            if (autoRepeat_ && isPressed_ && autoRepeatInterval_ > 0.0f) {
                DWORD now = GetTickCount();
                if (now - lastRepeatTick_ >= (DWORD)autoRepeatInterval_) { lastRepeatTick_ = now; Clicked(); }
            }
        }

        bool HasActiveAnimation() const override {
            bool childAnim = content_ ? content_->HasActiveAnimation() : (label_ ? label_->HasActiveAnimation() : false);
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
            EnsureCursorVisible();
            RequestRepaint();
            Focused.Fire();
        }
        void OnBlur() override {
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
            const bool previousCursor = showCursor_;
            const float previousHover = hoverProgress_;
            if (focused_ && cursorBlinkInterval_ > 0.0f) {
                cursorBlinkTime_ += deltaTime;
                if (cursorBlinkTime_ >= cursorBlinkInterval_) {
                    cursorBlinkTime_ = fmodf(cursorBlinkTime_, cursorBlinkInterval_);
                    showCursor_ = !showCursor_;
                }
            }
            else { showCursor_ = focused_; cursorBlinkTime_ = 0.0f; }

            float target = hovered_ ? 1.0f : 0.0f;
            if (hoverProgress_ < target) { hoverProgress_ += hoverAnimSpeed_ * deltaTime; if (hoverProgress_ > target) hoverProgress_ = target; }
            else if (hoverProgress_ > target) { hoverProgress_ -= hoverAnimSpeed_ * deltaTime; if (hoverProgress_ < target) hoverProgress_ = target; }

            if (previousCursor != showCursor_ || previousHover != hoverProgress_) RequestRepaint();
        }
        bool HasActiveAnimation() const override {
            const float epsilon = 0.001f;
            bool cursorAnim = focused_ && cursorBlinkInterval_ > 0;
            bool hoverAnim = (hovered_ ? (hoverProgress_ < 1.0f - epsilon) : (hoverProgress_ > epsilon));
            return cursorAnim || hoverAnim;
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

        void ResetCursorBlink() { showCursor_ = true; cursorBlinkTime_ = 0.0f; }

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

    class ComboBox : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::ComboBox; }
        std::wstring DefaultAccessibleName() const override { return editable_ ? editText_ : GetSelectedText(); }
        std::wstring_view GetStyleControlType() const override { return L"ComboBox"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (hoverProgress_ > 0.001f) state |= StyleState::Hover;
            if (pressedOnSelf_) state |= StyleState::Pressed;
            if (expanded_ || expandProgress_ > 0.001f) state |= StyleState::Expanded;
            return state;
        }
        float DebugAnimationProgress() const override { return expandProgress_; }
        inline static float DefaultExpandAnimationSpeed = 7.0f;
        inline static float DefaultHoverAnimationSpeed = 10.0f;
        inline static float DefaultIndicatorAnimationSpeed = 12.0f;
        inline static D2D1_COLOR_F DefaultNormalBgColor = D2D1::ColorF(0.95f, 0.95f, 0.95f, 1.0f);
        inline static D2D1_COLOR_F DefaultHoverBgColor = D2D1::ColorF(0.88f, 0.88f, 0.88f, 1.0f);
        inline static D2D1_COLOR_F DefaultHoverItemColor = D2D1::ColorF(0.85f, 0.85f, 0.85f, 1.0f);
        inline static D2D1_COLOR_F DefaultBorderColor = D2D1::ColorF(0.6f, 0.6f, 0.6f, 1.0f);
        inline static D2D1_COLOR_F DefaultIndicatorColor = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
        inline static float DefaultIndicatorHeightRatio = 0.6f;
        inline static float DefaultListItemHeight = 24.0f;
        inline static float DefaultIndicatorWidth = 3.0f;
        inline static float DefaultMaxPopupWidth = 360.0f;
        inline static bool DefaultAutoSizeToContent = false;
        inline static float DefaultWidth = 160.0f;
        inline static float DefaultHeight = 30.0f;
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 0.0f;

        // 类型默认字体
        inline static FontSpec DefaultFontSpec = []() {
            FontSpec s;
            s.size = 14.0f;
            return s;
            }();

        ZSignal<int> SelectionChanged;

        ComboBox() : selectedIndex_(-1), expanded_(false), expandProgress_(0.0f),
            hoveredItemIndex_(-1),
            pressedItemIndex_(-1),
            pressedOnSelf_(false),
            justExpanded_(false),
            normalBgColor_(DefaultNormalBgColor),
            hoverItemColor_(DefaultHoverItemColor),
            hovered_(false), hoverProgress_(0.0f),
            hoverBgColor_(DefaultHoverBgColor),
            borderColor_(DefaultBorderColor),
            listScrollOffset_(0.0f),
            listMaxScroll_(0.0f),
            listViewHeight_(0.0f),
            listItemHeight_(DefaultListItemHeight),
            indicatorY_(0.0f),
            targetIndicatorY_(0.0f),
            indicatorWidth_(DefaultIndicatorWidth),
            indicatorHeightRatio_(DefaultIndicatorHeightRatio),
            maxPopupWidth_(DefaultMaxPopupWidth),
            autoSizeToContent_(DefaultAutoSizeToContent),
            indicatorColor_(DefaultIndicatorColor),
            expandSpeed_(DefaultExpandAnimationSpeed),
            hoverSpeed_(DefaultHoverAnimationSpeed),
            indicatorSpeed_(DefaultIndicatorAnimationSpeed),
            controlCaptureActive_(false),
            expandUp_(false) {
            width_ = DefaultWidth; height_ = DefaultHeight;
            UpdateIndicatorPosition();

            // 展开列表的叠加绘制改为“按需连接”（见 EnsureOverlayConnected）：未展开的 ComboBox 不挂全局 DrawOverlay，
            // 避免每个 ComboBox 每帧都跑一遍空 lambda。

            UIZSignals::GlobalMouseDown.connect(
                [this](Window* w, float x, float y) {
                    if (w && w != GetWindow()) return;   // 只处理本窗口的点击
                    auto _rg = RenderGuard();
                    if ((expanded_ || expandProgress_ > 0.01f) && !controlCaptureActive_) {
                        bool insideSelf = arrangedRect_.Contains(x, y) || IsPointInExpandedList(x, y);
                        if (!insideSelf) {
                            CollapseInternal();
                        }
                    }
                },
                ConnectionThread::CurrentThread,
                connectionGroup_
            );

            UIZSignals::WindowDeactivated.connect(
                [this](Window* w) {
                    if (w && w != GetWindow()) return;   // 只处理本窗口失活
                    auto _rg = RenderGuard();
                    if (expanded_ || expandProgress_ > 0.01f) CollapseInternal();
                },
                ConnectionThread::CurrentThread,
                connectionGroup_
            );
        }

        ~ComboBox() {
            ReleaseControlCapture();
        }

        void SetExpandAnimationSpeed(float speed) { expandSpeed_ = speed; }
        void SetHoverAnimationSpeed(float speed) { hoverSpeed_ = speed; }
        void SetIndicatorAnimationSpeed(float speed) { indicatorSpeed_ = speed; }
        void SetNormalBgColor(D2D1_COLOR_F color) {
            MarkUserColor(); normalBgColor_ = color;
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::BackgroundFill,
                    StyleFill::Solid(Color::FromD2D(color)));
            RequestRepaint();
        }
        void SetHoverBgColor(D2D1_COLOR_F color) {
            MarkUserColor(); hoverBgColor_ = color;
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::BackgroundFillHover,
                    StyleFill::Solid(Color::FromD2D(color)));
            RequestRepaint();
        }
        void SetHoverItemColor(D2D1_COLOR_F color) {
            MarkUserColor(); hoverItemColor_ = color;
            if (!ThemeManager::IsApplying())
                SetStyleValueForPart(L"dropdown.item", StyleTokens::BackgroundFillHover,
                    StyleFill::Solid(Color::FromD2D(color)));
            RequestRepaint();
        }
        void SetBorderColor(D2D1_COLOR_F color) {
            MarkUserColor(); borderColor_ = color;
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::BorderColor, Color::FromD2D(color));
            RequestRepaint();
        }
        void SetIndicatorColor(D2D1_COLOR_F color) {
            MarkUserColor(); indicatorColor_ = color;
            if (!ThemeManager::IsApplying())
                SetStyleValueForPart(L"indicator", StyleTokens::IndicatorFill,
                    Color::FromD2D(color));
            RequestRepaint();
        }
        void SetIndicatorHeightRatio(float ratio) { indicatorHeightRatio_ = clamp(ratio, 0.1f, 1.0f); RequestRepaint(); }
        void SetListItemHeight(float height) { listItemHeight_ = max(1.0f, height); UpdateListGeometry(); UpdateIndicatorPosition(); InvalidateLayout(); RequestRepaint(); }   // 夹到 >=1：0 会让 (int)(y/listItemHeight_) 得到 inf/nan → UB
        void SetIndicatorWidth(float width) { indicatorWidth_ = width; RequestRepaint(); }
        void SetMaxPopupWidth(float width) {
            maxPopupWidth_ = max(80.0f, width);
            UpdateListGeometry();
            RequestRepaint();
        }
        float GetMaxPopupWidth() const { return maxPopupWidth_; }
        void SetAutoSizeToContent(bool enabled) {
            autoSizeToContent_ = enabled;
            itemWidthsDirty_ = true;
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsAutoSizeToContent() const { return autoSizeToContent_; }

        static void SetDefaultExpandAnimationSpeed(float speed) { DefaultExpandAnimationSpeed = speed; }
        static void SetDefaultHoverAnimationSpeed(float speed) { DefaultHoverAnimationSpeed = speed; }
        static void SetDefaultIndicatorAnimationSpeed(float speed) { DefaultIndicatorAnimationSpeed = speed; }
        static void SetDefaultNormalBgColor(D2D1_COLOR_F color) { DefaultNormalBgColor = color; }
        static void SetDefaultHoverBgColor(D2D1_COLOR_F color) { DefaultHoverBgColor = color; }
        static void SetDefaultHoverItemColor(D2D1_COLOR_F color) { DefaultHoverItemColor = color; }
        static void SetDefaultBorderColor(D2D1_COLOR_F color) { DefaultBorderColor = color; }
        static void SetDefaultIndicatorColor(D2D1_COLOR_F color) { DefaultIndicatorColor = color; }
        static void SetDefaultIndicatorHeightRatio(float ratio) { DefaultIndicatorHeightRatio = clamp(ratio, 0.1f, 1.0f); }
        static void SetDefaultListItemHeight(float height) { DefaultListItemHeight = height; }
        static void SetDefaultIndicatorWidth(float width) { DefaultIndicatorWidth = width; }
        static void SetDefaultMaxPopupWidth(float width) { DefaultMaxPopupWidth = max(80.0f, width); }
        static void SetDefaultAutoSizeToContent(bool enabled) { DefaultAutoSizeToContent = enabled; }
        static void SetDefaultSize(float width, float height) { DefaultWidth = width; DefaultHeight = height; }
        static void SetDefaultFontSize(float size) { ComboBox::DefaultFontSpec.size = size; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        std::optional<FontSpec> GetTypeDefaultFont() const override {
            return ComboBox::DefaultFontSpec;
        }

        void AddItem(const std::wstring& item) {
            auto _rg = RenderGuard();
            allItems_.push_back(item);
            ApplyFilter();
        }
        std::unique_lock<std::recursive_mutex> RenderGuard() {   // 数据变更与 render 线程（DrawOverlay 读 items_）串行
            Window* w = GetWindow();
            return w ? w->LockRender() : std::unique_lock<std::recursive_mutex>();
        }
        void SetItems(const std::vector<std::wstring>& items) {
            auto _rg = RenderGuard();
            allItems_ = items;
            disabledItems_.clear();   // 新数据集：禁用状态一并重置
            ApplyFilter();            // 不清 editText_：不打断用户正在输入的内容（QComboBox 语义）
        }
        void SetSelectedIndex(int index) {
            SetSelectedIndexInternal(index, true, true);
        }
        void SetPreviewSelection(bool enabled) {
            previewSelection_ = enabled;
            if (enabled) {
                previewStart_ = selectedIndex_;
                previewActive_ = expanded_;
            }
        }
        bool IsPreviewSelection() const { return previewSelection_; }
        void SetSelectedIndexInternal(int index, bool fire, bool collapse) {
            auto _rg = RenderGuard();
            if (index < -1 || index >= (int)items_.size()) return;
            noAutoSelect_ = (index < 0);   // 显式清空选择 → 之后不再自动选中第一项
            const bool changed = selectedIndex_ != index;
            const std::wstring selectedText = index >= 0 ? items_[(size_t)index] : std::wstring();
            selectedIndex_ = index;
            if (changed) UpdateIndicatorPosition();
            if (editable_) {
                editText_ = selectedText;
                caretPos_ = (int)editText_.size();
            }
            else if (index < 0) {
                editText_.clear();
                caretPos_ = 0;
            }
            UpdateToolTip();
            if (collapse && expanded_) CollapseInternal();
            RequestRepaint();
            if (fire && changed) SelectionChanged(index);
        }
        int GetSelectedIndex() const { return selectedIndex_; }
        std::wstring GetSelectedText() const { return selectedIndex_ >= 0 ? items_[selectedIndex_] : L""; }
        // 源索引（allItems_）与可见索引（items_）互转：过滤开启时二者不同
        void SetSelectedSourceIndex(int srcIndex) {
            auto _rg = RenderGuard();
            if (srcIndex < 0 || srcIndex >= (int)allItems_.size()) return;
            for (int i = 0; i < (int)filteredToSource_.size(); ++i)
                if (filteredToSource_[i] == srcIndex) { SetSelectedIndex(i); return; }
        }
        int GetSelectedSourceIndex() const {
            return (selectedIndex_ >= 0 && selectedIndex_ < (int)filteredToSource_.size()) ? filteredToSource_[selectedIndex_] : -1;
        }
        int SourceIndexOf(int visibleIndex) const {
            return (visibleIndex >= 0 && visibleIndex < (int)filteredToSource_.size()) ? filteredToSource_[visibleIndex] : -1;
        }

        bool IsExpanded() const { return expanded_; }
        // 所属页面/元素被隐藏时自动收起下拉（避免隐藏页里的展开弹层继续通过全局 DrawOverlay 绘制）
        void OnVisibilityChanged(bool visible) override {
            auto _rg = RenderGuard();
            if (!visible && (expanded_ || expandProgress_ > 0.01f)) CollapseInternal();
        }
        float GetExpandProgress() const { return expandProgress_; }
        void Collapse() { auto _rg = RenderGuard(); CollapseInternal(); }

        // ---------- 可编辑 / 输入过滤 ----------
        void SetEditable(bool editable) { editable_ = editable; RequestRepaint(); }
        bool IsEditable() const { return editable_; }
        void SetFilterEnabled(bool enable) { filterEnabled_ = enable; ApplyFilter(); }
        bool IsFilterEnabled() const { return filterEnabled_; }
        void SetEditText(const std::wstring& text) {
            auto _rg = RenderGuard();
            editText_ = text;
            caretPos_ = (int)editText_.size();
            if (filterEnabled_) ApplyFilter(); else { UpdateToolTip(); RequestRepaint(); }
        }
        std::wstring GetEditText() const { return editText_; }
        bool IsFocusable() const override { return true; }
        // 拖入文本：可编辑则填入编辑框；否则精确匹配并选中（阶段3）
        bool IsDropTargetEnabled() const override { return true; }
        void OnDragOver(DragEventArgs& e) override { if (e.data.HasText()) e.effect = DROPEFFECT_COPY; }
        DWORD OnDrop(DragEventArgs& e) override {
            if (e.data.HasText()) {
                std::wstring t = e.data.GetText();
                if (editable_) SetEditText(t);
                else { for (int i = 0; i < (int)items_.size(); ++i) if (items_[i] == t) { SetSelectedIndex(i); break; } }
                e.effect = DROPEFFECT_COPY;
            }
            return e.effect;
        }
        static std::wstring ToLower(std::wstring s) { for (auto& c : s) if (c >= L'A' && c <= L'Z') c = (wchar_t)(c + 32); return s; }
        void ApplyFilter() {
            auto _rg = RenderGuard();
            // 保留原选中：优先按"源索引"（重复文本也稳），退回按文本
            int prevSrc = (selectedIndex_ >= 0 && selectedIndex_ < (int)filteredToSource_.size()) ? filteredToSource_[selectedIndex_] : -1;
            std::wstring prevSel = (selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size()) ? items_[selectedIndex_] : L"";
            items_.clear();
            filteredToSource_.clear();
            if (!filterEnabled_ || editText_.empty()) {
                items_ = allItems_;
                filteredToSource_.resize(allItems_.size());
                for (int i = 0; i < (int)allItems_.size(); ++i) filteredToSource_[i] = i;
            }
            else {
                std::wstring key = ToLower(editText_);
                for (int i = 0; i < (int)allItems_.size(); ++i)
                    if (ToLower(allItems_[i]).find(key) != std::wstring::npos) {
                        items_.push_back(allItems_[i]);
                        filteredToSource_.push_back(i);
                    }
            }
            if ((int)disabledItems_.size() < (int)allItems_.size()) disabledItems_.resize(allItems_.size(), false);   // 禁用状态按源索引保留，不再被过滤清空
            selectedIndex_ = -1;
            auto source = std::find(filteredToSource_.begin(), filteredToSource_.end(), prevSrc);
            if (source != filteredToSource_.end()) selectedIndex_ = (int)(source - filteredToSource_.begin());
            else if (!prevSel.empty()) {
                auto match = std::find(items_.begin(), items_.end(), prevSel);
                if (match != items_.end()) selectedIndex_ = (int)(match - items_.begin());
            }
            if (selectedIndex_ < 0 && !noAutoSelect_) {
                for (int i = 0; i < (int)items_.size(); ++i)
                    if (!IsItemDisabled(i)) { selectedIndex_ = i; break; }
            }
            hoveredItemIndex_ = pressedItemIndex_ = -1;
            itemWidthsDirty_ = true;
            itemHoverProgress_.assign(items_.size(), 0.0f);
            UpdateListGeometry();
            UpdateIndicatorPosition();
            UpdateToolTip();
            InvalidateLayout();
            RequestRepaint();
        }

        // ---------- 数据操作 / 占位符 / 每项禁用 / 开合信号 / 最大可见项 ----------
        void InsertItem(int index, const std::wstring& item) {
            auto _rg = RenderGuard();
            int oldSize = (int)allItems_.size();
            index = max(0, min(oldSize, index));
            const int selectedSource = GetSelectedSourceIndex();
            allItems_.insert(allItems_.begin() + index, item);
            if (selectedSource >= index && selectedIndex_ >= 0 &&
                selectedIndex_ < (int)filteredToSource_.size())
                ++filteredToSource_[(size_t)selectedIndex_];
            if ((int)disabledItems_.size() < oldSize) disabledItems_.resize(oldSize, false);
            disabledItems_.insert(disabledItems_.begin() + index, false);   // 禁用状态随源索引一起插入
            ApplyFilter();
        }
        void RemoveItemAt(int index) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= (int)allItems_.size()) return;
            const int selectedSource = GetSelectedSourceIndex();
            if (selectedSource == index && selectedIndex_ >= 0 &&
                selectedIndex_ < (int)filteredToSource_.size())
                filteredToSource_[(size_t)selectedIndex_] = -1;
            else if (selectedSource > index && selectedIndex_ >= 0 &&
                selectedIndex_ < (int)filteredToSource_.size())
                --filteredToSource_[(size_t)selectedIndex_];
            allItems_.erase(allItems_.begin() + index);
            if (index < (int)disabledItems_.size()) disabledItems_.erase(disabledItems_.begin() + index);
            ApplyFilter();
        }
        void RemoveItem(const std::wstring& item) {
            auto _rg = RenderGuard();
            for (int i = 0; i < (int)allItems_.size(); ++i) if (allItems_[i] == item) { RemoveItemAt(i); return; }
        }
        void ClearItems() { auto _rg = RenderGuard(); allItems_.clear(); items_.clear(); filteredToSource_.clear(); disabledItems_.clear(); itemHoverProgress_.clear(); selectedIndex_ = -1; itemWidthsDirty_ = true; CollapseInternal(); UpdateListGeometry(); UpdateIndicatorPosition(); InvalidateLayout(); RequestRepaint(); }
        int GetItemCount() const { return (int)items_.size(); }
        std::wstring GetItemAt(int index) const { return (index >= 0 && index < (int)items_.size()) ? items_[index] : L""; }
        const std::vector<std::wstring>& GetItems() const { return items_; }
        // index 为“可见索引”（items_）；内部按源索引（allItems_）存储，过滤后不丢禁用状态
        void SetItemDisabled(int index, bool disabled = true) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= (int)filteredToSource_.size()) return;
            int src = filteredToSource_[index];
            if (src < 0 || src >= (int)allItems_.size()) return;
            if ((int)disabledItems_.size() < (int)allItems_.size()) disabledItems_.resize(allItems_.size(), false);
            disabledItems_[src] = disabled;
            RequestRepaint();
        }
        bool IsItemDisabled(int index) const {
            if (index < 0 || index >= (int)filteredToSource_.size()) return false;
            int src = filteredToSource_[index];
            return src >= 0 && src < (int)disabledItems_.size() && disabledItems_[src];
        }
        void SetPlaceholder(const std::wstring& placeholder) { placeholder_ = placeholder; RequestRepaint(); }
        const std::wstring& GetPlaceholder() const { return placeholder_; }
        void SetMaxVisibleItems(int count) { maxVisibleItems_ = max(0, count); UpdateListGeometry(); InvalidateLayout(); RequestRepaint(); }
        int GetMaxVisibleItems() const { return maxVisibleItems_; }
        void Expand() { auto _rg = RenderGuard(); ExpandInternal(); }
        void SetOpen(bool open) { auto _rg = RenderGuard(); if (open) ExpandInternal(); else CollapseInternal(); }
        ZSignal<> DropDownOpened;
        ZSignal<> DropDownClosed;

        bool IsPointInExpandedList(float x, float y) const {
            if (!expanded_ || !visible_ || !IsEffectivelyEnabled()) return false;
            const Rect r = ExpandedListRect();
            return r.width > 0 && r.height > 0 && x >= r.x && x < r.x + r.width &&
                y >= r.y && y < r.y + r.height;
        }

        // 测量一段文本的像素宽度
        float MeasureStringWidth(const std::wstring& s) {
            if (s.empty()) return 0.0f;
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = GetFontFormat();
            if (!factory || !fmt) return 0.0f;
            ComPtr<IDWriteTextLayout> layout;
            factory->CreateTextLayout(s.c_str(), (UINT32)s.length(), fmt, 10000.0f, 1000.0f, &layout);
            if (!layout) return 0.0f;
            DWRITE_TEXT_METRICS m;
            layout->GetMetrics(&m);
            return m.width;
        }
        void RecalcItemWidths() {
            itemWidthsDirty_ = false;
            avgItemWidth_ = 0.0f; widestItemWidth_ = 0.0f;
            const std::vector<std::wstring>& src = (filterEnabled_ && !editText_.empty()) ? items_ : allItems_;
            if (src.empty()) return;
            float sum = 0.0f;
            for (auto& s : src) {
                float w = MeasureStringWidth(s);
                sum += w;
                if (w > widestItemWidth_) widestItemWidth_ = w;
            }
            avgItemWidth_ = sum / (float)src.size();
        }
        // ToolTip 依赖文本与目标宽度，数据/选中/文本变化时更新（不放在 Measure 里，避免测量副作用）
        void UpdateToolTip() {
            if (itemWidthsDirty_) RecalcItemWidths();
            const float w = PreferredCollapsedWidth();
            std::wstring disp = editable_
                ? editText_
                : (selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size() ? items_[selectedIndex_] : std::wstring());
            if (!disp.empty() && MeasureStringWidth(disp) > w - 36.0f) SetToolTip(disp);
            else SetToolTip(std::wstring());
        }
        // 下拉框宽度：至少能完整显示最宽的选项
        float ListWidth() const { return listWidth_; }

        float PreferredCollapsedWidth() const {
            float w = width_;
            if (autoSizeToContent_ && avgItemWidth_ > 0.0f)
                w = max(w, min(avgItemWidth_ + 36.0f, maxPopupWidth_));
            return w;
        }

        void ArrangeOverride(const Rect& rect) override {
            UIElement::ArrangeOverride(rect);
            UpdateListGeometry();
        }

        Size MeasureOverride(const Size& availableSize) override {
            if (itemWidthsDirty_) RecalcItemWidths();   // 仅数据变化时重算，避免每帧测量所有选项
            // 收起态只按内容适度增长，并受最大宽度约束；超长选中文本在控件内
            // 单行省略，完整内容仍可通过 Tooltip 查看。
            float w = PreferredCollapsedWidth();
            if (availableSize.width != FLT_MAX && availableSize.width > 0.0f)
                w = min(w, availableSize.width);
            return Size(w, height_);
        }

        UIElement* HitTest(float x, float y) override {
            if (!visible_) return nullptr;
            if (arrangedRect_.Contains(x, y)) return this;
            return HitTestOverlay(x, y);
        }

        UIElement* HitTestOverlay(float x, float y) override {
            return IsPointInExpandedList(x, y) ? this : nullptr;
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;
            IDWriteTextFormat* fmt = GetFontFormat();
            if (!fmt) return;

            const StyleState state = GetStyleState();
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(Color::FromD2D(normalBgColor_));
            defaults.values[StyleTokens::BackgroundFillHover] =
                StyleFill::Solid(Color::FromD2D(hoverBgColor_));
            defaults.values[StyleTokens::BackgroundFillPressed] =
                StyleFill::Solid(Color(hoverBgColor_.r * 0.9f, hoverBgColor_.g * 0.9f,
                    hoverBgColor_.b * 0.9f, hoverBgColor_.a));
            defaults.values[StyleTokens::BorderColor] = Color::FromD2D(borderColor_);
            defaults.values[StyleTokens::BorderColorHover] = Color::FromD2D(borderColor_);
            defaults.values[StyleTokens::BorderWidth] = 1.0f;
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
            defaults.values[StyleTokens::TextColor] = ThemeManager::AppTheme().Get(ThemeRole::Text);
            defaults.values[StyleTokens::CaretColor] =
                ThemeManager::AppTheme().Get(ThemeRole::Text);
            defaults.values[StyleTokens::TextColorSecondary] =
                ThemeManager::AppTheme().Get(ThemeRole::TextSecondary);
            defaults.values[StyleTokens::TextColorDisabled] =
                ThemeManager::AppTheme().Get(ThemeRole::TextDisabled);
            defaults.values[StyleTokens::IndicatorFill] = Color::FromD2D(indicatorColor_);
            defaults.values[StyleTokens::Opacity] = 1.0f;

            Window* window = GetWindow();
            StyleSnapshot style = window
                ? window->ResolveStyle(this, L"root", state, defaults)
                : defaults;

            StyleFill fill = BlendStyleFill(
                style.GetFill(StyleTokens::BackgroundFill, StyleFill::Solid(Color::FromD2D(normalBgColor_))),
                style.GetFill(StyleTokens::BackgroundFillHover, StyleFill::Solid(Color::FromD2D(hoverBgColor_))),
                hoverProgress_);
            if (HasStyleState(state, StyleState::Pressed)) {
                fill = style.GetFill(StyleTokens::BackgroundFillPressed, fill);
            }
            const StyleCorners corners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(4.0f));
            const float opacity = clamp(style.GetFloat(StyleTokens::Opacity, 1.0f), 0.0f, 1.0f);
            PaintStyleFill(rt, arrangedRect_, corners, fill, opacity);

            const Color border = BlendStyleColor(
                style.GetColor(StyleTokens::BorderColor, Color::FromD2D(borderColor_)),
                style.GetColor(StyleTokens::BorderColorHover, Color::FromD2D(borderColor_)),
                hoverProgress_);
            StrokeStyleBorder(rt, arrangedRect_, corners, border,
                style.GetFloat(StyleTokens::BorderWidth, 1.0f), opacity);

            if (fmt) {
                bool hasSel = selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size();
                Color textColor = style.GetColor(
                    StyleTokens::TextColor, ThemeManager::AppTheme().Get(ThemeRole::Text));
                if (!textBrush_) rt->CreateSolidColorBrush(textColor.ToD2D(), textBrush_.GetAddressOf());
                else textBrush_->SetColor(textColor.ToD2D());
                if (textBrush_) {
                    D2D1_RECT_F txtRect = D2D1::RectF(arrangedRect_.x + 8, arrangedRect_.y,
                        arrangedRect_.x + arrangedRect_.width - 28, arrangedRect_.y + arrangedRect_.height);
                    std::wstring disp = editable_ ? editText_ : (hasSel ? items_[selectedIndex_] : L"");
                    if (!disp.empty()) {
                        IDWriteFactory* factory = FontManager::Instance().GetFactory();
                        ComPtr<IDWriteTextLayout> layout;
                        if (factory) {
                            factory->CreateTextLayout(disp.c_str(), (UINT32)disp.length(), fmt,
                                txtRect.right - txtRect.left, txtRect.bottom - txtRect.top, &layout);
                        }
                        if (layout) {
                            layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                            layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                            layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                            ComPtr<IDWriteInlineObject> ellipsis;
                            if (factory && SUCCEEDED(factory->CreateEllipsisTrimmingSign(fmt, &ellipsis))) {
                                DWRITE_TRIMMING tr = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                                layout->SetTrimming(&tr, ellipsis.Get());
                            }
                            rt->DrawTextLayout(D2D1::Point2F(txtRect.left, txtRect.top), layout.Get(), textBrush_.Get());
                        }
                    }
                    else if (!placeholder_.empty()) {
                        textBrush_->SetColor(style.GetColor(
                            StyleTokens::TextColorDisabled,
                            ThemeManager::AppTheme().Get(ThemeRole::TextDisabled)).ToD2D());
                        rt->DrawText(placeholder_.c_str(), (UINT32)placeholder_.length(), fmt, txtRect, textBrush_.Get());
                    }
                    if (editable_ && focused_ && showCursor_) {
                        float cx = arrangedRect_.x + 8 + MeasureEditX(caretPos_);
                        float maxX = arrangedRect_.x + arrangedRect_.width - 30.0f;
                        if (cx > maxX) cx = maxX;
                        if (cx < arrangedRect_.x + 8) cx = arrangedRect_.x + 8;
                        const Color caretColor = style.GetColor(
                            StyleTokens::CaretColor, textColor);
                        if (!caretBrush_) rt->CreateSolidColorBrush(caretColor.ToD2D(), caretBrush_.GetAddressOf());
                        else caretBrush_->SetColor(caretColor.ToD2D());
                        if (caretBrush_)
                            rt->DrawLine(D2D1::Point2F(cx, arrangedRect_.y + 4),
                                D2D1::Point2F(cx, arrangedRect_.y + arrangedRect_.height - 4), caretBrush_.Get(), 1.5f);
                    }
                }
            }

            const Color arrowColor = style.GetColor(
                StyleTokens::TextColorSecondary,
                ThemeManager::AppTheme().Get(ThemeRole::TextSecondary));
            if (!arrowBrush_) rt->CreateSolidColorBrush(arrowColor.ToD2D(), arrowBrush_.GetAddressOf());
            else arrowBrush_->SetColor(arrowColor.ToD2D());
            if (arrowBrush_) {
                float acx = arrangedRect_.x + arrangedRect_.width - 12.0f, acy = arrangedRect_.y + arrangedRect_.height * 0.5f;
                float baseAng = expandUp_ ? 180.0f : 0.0f;   // 收起时方向（expandUp_ 决定）
                float pe = expandProgress_ * expandProgress_ * (3.0f - 2.0f * expandProgress_);   // smoothstep 缓动（同页面切换）
                FontSpec ai; ai.familyName = IconFontFamily(); ai.size = 12.0f;
                D2D1_MATRIX_3X2_F old; rt->GetTransform(&old);
                // 展开进度 → 箭头旋转（收起→展开转 180°，随展开动画缓动）
                rt->SetTransform(D2D1::Matrix3x2F::Rotation(baseAng + 180.0f * pe, D2D1::Point2F(acx, acy)) * old);
                DrawTextWithEllipsis(rt, IconGlyph(Icon::ChevronDown), D2D1::RectF(acx - 9.0f, acy - 9.0f, acx + 9.0f, acy + 9.0f), arrowColor.ToD2D(), ai, arrowBrush_, nullptr, true, TextHAlign::Center);
                rt->SetTransform(old);
            }
        }

        void DrawExpandedList(ID2D1RenderTarget* rt) {
            IDWriteTextFormat* fmt = GetFontFormat();
            if (expandProgress_ <= 0.01f || items_.empty() || !fmt) return;

            D2D1_SIZE_F rtSize = rt->GetSize();
            UpdateListGeometry(rtSize.width, rtSize.height);   // 目标几何：UI 命中与渲染共用（不再各算各的）
            const Rect geometry = ExpandedListRect();
            const float currentListHeight = geometry.height;
            if (currentListHeight <= 0.0f) return;
            const float listX = geometry.x;
            const float listY = geometry.y;

            D2D1_RECT_F listRect = D2D1::RectF(listX, listY, listX + geometry.width, listY + currentListHeight);
            const Rect listBounds(listX, listY, geometry.width, currentListHeight);
            Window* window = GetWindow();
            const Theme& effectiveTheme = window ? window->GetTheme() : ThemeManager::AppTheme();
            const StyleState listState = expanded_ ? StyleState::Expanded : StyleState::Normal;

            StyleSnapshot dropdownDefaults;
            dropdownDefaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(effectiveTheme.Get(ThemeRole::Surface));
            dropdownDefaults.values[StyleTokens::BorderColor] =
                effectiveTheme.Get(ThemeRole::Border);
            dropdownDefaults.values[StyleTokens::BorderWidth] = 1.0f;
            dropdownDefaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
            dropdownDefaults.values[StyleTokens::ShadowColor] =
                Color::FromD2D(GetShadowColor());
            dropdownDefaults.values[StyleTokens::ShadowBlur] = GetShadowBlur();
            dropdownDefaults.values[StyleTokens::ScrollTrackFill] =
                StyleFill::Solid(effectiveTheme.Get(ThemeRole::ScrollTrack));
            dropdownDefaults.values[StyleTokens::ScrollThumbFill] =
                effectiveTheme.Get(ThemeRole::ScrollThumb);
            dropdownDefaults.values[StyleTokens::ScrollThumbFillHover] =
                effectiveTheme.Get(ThemeRole::ScrollThumb);
            dropdownDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot listStyle = window
                ? window->ResolveStyle(this, L"dropdown", listState, dropdownDefaults)
                : dropdownDefaults;
            const StyleCorners listCorners = listStyle.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(4.0f));
            StyleSnapshot scrollStyle = window
                ? window->ResolveStyle(this, L"dropdown.scrollbar",
                    StyleState::Normal, dropdownDefaults)
                : dropdownDefaults;

            // 下拉列表柔和阴影：与元素阴影同一实现（detail::DrawSoftShadow），颜色取主题 Shadow 角色；
            //   随展开动画淡入（alphaScale = expandProgress_）。列表自身是不透明填充，画在其下即可。
            if (currentListHeight > 2.0f) {
                detail::DrawSoftShadow(rt, listRect, 4.0f, 0.0f, 3.0f,
                    min(listStyle.GetFloat(StyleTokens::ShadowBlur, GetShadowBlur()), 32.0f),
                    listStyle.GetColor(StyleTokens::ShadowColor,
                        Color::FromD2D(GetShadowColor())).ToD2D(),
                    24, expandProgress_);
            }

            ComPtr<ID2D1PathGeometry> clipGeometry;
            if (listCorners.Maximum() > 0.0f)
                clipGeometry = CreateStyleRoundedGeometry(rt, listBounds, listCorners);

            if (clipGeometry) {
                D2D1_LAYER_PARAMETERS layerParams = D2D1::LayerParameters(
                    D2D1::InfiniteRect(),
                    clipGeometry.Get(),
                    D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                    D2D1::IdentityMatrix(),
                    1.0f,
                    nullptr,
                    D2D1_LAYER_OPTIONS_NONE
                );
                rt->PushLayer(&layerParams, nullptr);
            }
            else {
                rt->PushAxisAlignedClip(listRect, D2D1_ANTIALIAS_MODE_ALIASED);
            }

            PaintStyleFill(rt, listBounds, listCorners,
                listStyle.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(effectiveTheme.Get(ThemeRole::Surface))),
                listStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            StrokeStyleBorder(rt, listBounds, listCorners,
                listStyle.GetColor(StyleTokens::BorderColor, effectiveTheme.Get(ThemeRole::Border)),
                listStyle.GetFloat(StyleTokens::BorderWidth, 1.0f),
                listStyle.GetFloat(StyleTokens::Opacity, 1.0f));

            int firstVisibleIndex = (int)(listScrollOffset_ / listItemHeight_);
            int lastVisibleIndex = min((int)items_.size() - 1, (int)((listScrollOffset_ + currentListHeight) / listItemHeight_));

            for (int i = firstVisibleIndex; i <= lastVisibleIndex; ++i) {
                float itemTop = listY + i * listItemHeight_ - listScrollOffset_;
                D2D1_RECT_F itemRect = D2D1::RectF(listX, itemTop, listX + ListWidth(), itemTop + listItemHeight_);
                bool isSelected = (i == selectedIndex_);
                bool isHovered = (i == hoveredItemIndex_);
                bool isPressed = (i == pressedItemIndex_);
                bool isDisabled = IsItemDisabled(i);
                const float itemHoverProgress =
                    (i >= 0 && i < (int)itemHoverProgress_.size())
                        ? itemHoverProgress_[(size_t)i] : 0.0f;
                StyleState itemState = StyleState::Normal;
                if (isSelected) itemState |= StyleState::Selected;
                if (isHovered || itemHoverProgress > 0.001f)
                    itemState |= StyleState::Hover;
                if (isPressed) itemState |= StyleState::Pressed;
                if (isDisabled) itemState |= StyleState::Disabled;

                StyleSnapshot itemDefaults;
                itemDefaults.values[StyleTokens::BackgroundFill] = StyleFill::None();
                itemDefaults.values[StyleTokens::BackgroundFillHover] =
                    StyleFill::Solid(Color::FromD2D(hoverItemColor_));
                itemDefaults.values[StyleTokens::BackgroundFillSelected] =
                    StyleFill::Solid(effectiveTheme.Get(ThemeRole::Selection));
                itemDefaults.values[StyleTokens::BackgroundFillPressed] =
                    StyleFill::Solid(effectiveTheme.Get(ThemeRole::ControlPressed));
                itemDefaults.values[StyleTokens::BackgroundFillDisabled] = StyleFill::None();
                itemDefaults.values[StyleTokens::TextColor] =
                    effectiveTheme.Get(ThemeRole::Text);
                itemDefaults.values[StyleTokens::TextColorHover] =
                    effectiveTheme.Get(ThemeRole::Text);
                itemDefaults.values[StyleTokens::TextColorSelected] =
                    effectiveTheme.Get(ThemeRole::Text);
                itemDefaults.values[StyleTokens::TextColorDisabled] =
                    effectiveTheme.Get(ThemeRole::TextDisabled);
                itemDefaults.values[StyleTokens::CornerRadius] = StyleCorners(0.0f);
                itemDefaults.values[StyleTokens::Opacity] = 1.0f;
                StyleSnapshot itemStyle = window
                    ? window->ResolveStyle(this, L"dropdown.item", itemState,
                        itemDefaults, i, -1)
                    : itemDefaults;
                std::shared_ptr<const ControlTemplate> itemTemplate = window
                    ? window->ResolveTemplate(this, L"dropdown.item", itemState,
                        DefaultComboBoxItemTemplate(), i, -1)
                    : DefaultComboBoxItemTemplate();

                StyleFill itemFill = itemStyle.GetFill(
                    StyleTokens::BackgroundFill, StyleFill::None());
                if (isDisabled) {
                    itemFill = itemStyle.GetFill(StyleTokens::BackgroundFillDisabled, itemFill);
                }
                else if (isSelected) {
                    itemFill = itemStyle.GetFill(StyleTokens::BackgroundFillSelected,
                        StyleFill::Solid(effectiveTheme.Get(ThemeRole::Selection)));
                }
                if (!isDisabled && isPressed) {
                    itemFill = itemStyle.GetFill(StyleTokens::BackgroundFillPressed,
                        StyleFill::Solid(effectiveTheme.Get(ThemeRole::ControlPressed)));
                }
                else if (!isDisabled && !isSelected && itemHoverProgress > 0.0f) {
                    itemFill = BlendStyleFill(itemFill,
                        itemStyle.GetFill(StyleTokens::BackgroundFillHover,
                            StyleFill::Solid(Color::FromD2D(hoverItemColor_))),
                        itemHoverProgress);
                }
                const Rect itemBounds(itemRect.left, itemRect.top,
                    itemRect.right - itemRect.left, itemRect.bottom - itemRect.top);
                PaintStyleFill(rt, itemBounds,
                    itemStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(0.0f)),
                    itemFill, itemStyle.GetFloat(StyleTokens::Opacity, 1.0f));

                Color itemTextColor = isDisabled
                    ? itemStyle.GetColor(StyleTokens::TextColorDisabled,
                        effectiveTheme.Get(ThemeRole::TextDisabled))
                    : (isSelected
                        ? itemStyle.GetColor(StyleTokens::TextColorSelected,
                            effectiveTheme.Get(ThemeRole::Text))
                        : itemStyle.GetColor(StyleTokens::TextColor,
                            effectiveTheme.Get(ThemeRole::Text)));
                if (!isDisabled && !isSelected && itemHoverProgress > 0.0f) {
                    itemTextColor = BlendStyleColor(itemTextColor,
                        itemStyle.GetColor(StyleTokens::TextColorHover,
                            effectiveTheme.Get(ThemeRole::Text)),
                        itemHoverProgress);
                }
                D2D1_COLOR_F itemTextCol = itemTextColor.ToD2D();
                if (!itemTextBrush_) rt->CreateSolidColorBrush(itemTextCol, &itemTextBrush_);
                else itemTextBrush_->SetColor(itemTextCol);
                Thickness textMargin(12, 0, 4, 0);
                if (itemTemplate) {
                    if (const TemplateNode* textNode = itemTemplate->root.Find(L"text"))
                        textMargin = textNode->margin;
                }
                D2D1_RECT_F textRect = D2D1::RectF(
                    itemRect.left + textMargin.left,
                    itemRect.top + textMargin.top,
                    itemRect.right - textMargin.right,
                    itemRect.bottom - textMargin.bottom);
                DrawTextWithEllipsis(rt, items_[i], textRect, itemTextCol,
                    GetEffectiveFontSpec(), itemTextBrush_, fmt, true, TextHAlign::Left);
            }

            if (selectedIndex_ >= 0) {
                std::shared_ptr<const ControlTemplate> indicatorTemplate = window
                    ? window->ResolveTemplate(this, L"dropdown.item", StyleState::Selected,
                        DefaultComboBoxItemTemplate(), selectedIndex_, -1)
                    : DefaultComboBoxItemTemplate();
                const TemplateNode* indicatorNode = indicatorTemplate
                    ? indicatorTemplate->root.Find(L"indicator")
                    : nullptr;
                const float indicatorLeft = indicatorNode ? indicatorNode->margin.left : 4.0f;
                const float indicatorWidth = indicatorNode && indicatorNode->width > 0.0f
                    ? indicatorNode->width
                    : indicatorWidth_;
                const float indicatorX = listX + indicatorLeft;
                float indicatorTop = listY + indicatorY_ - listScrollOffset_;
                float indicatorHeight = indicatorNode && indicatorNode->height > 0.0f
                    ? indicatorNode->height
                    : listItemHeight_ * indicatorHeightRatio_;
                float indicatorOffset = (listItemHeight_ - indicatorHeight) / 2.0f;
                float indicatorDrawTop = indicatorTop + indicatorOffset;
                float indicatorBottom = indicatorDrawTop + indicatorHeight;
                if (indicatorNode && indicatorBottom > listY && indicatorDrawTop < listY + currentListHeight) {
                    D2D1_RECT_F indicatorRect = D2D1::RectF(indicatorX, indicatorDrawTop, indicatorX + indicatorWidth, indicatorBottom);
                    StyleSnapshot indicatorDefaults;
                    indicatorDefaults.values[StyleTokens::IndicatorFill] =
                        Color::FromD2D(indicatorColor_);
                    StyleSnapshot indicatorStyle = window
                        ? window->ResolveStyle(this, L"indicator",
                            StyleState::Selected, indicatorDefaults, selectedIndex_, -1)
                        : indicatorDefaults;
                    const Color indicatorColor = indicatorStyle.GetColor(
                        StyleTokens::IndicatorFill, Color::FromD2D(indicatorColor_));
                    if (!indicatorBrush_) rt->CreateSolidColorBrush(indicatorColor.ToD2D(), &indicatorBrush_);
                    else indicatorBrush_->SetColor(indicatorColor.ToD2D());
                    rt->FillRoundedRectangle(D2D1::RoundedRect(indicatorRect, 1.5f, 1.5f), indicatorBrush_.Get());
                }
            }

            if (listMaxScroll_ > 0.0f) {
                float trackWidth = 6.0f;
                float trackX = listX + ListWidth() - trackWidth - 2.0f;
                float trackY = listY + 2.0f;
                float trackHeight = currentListHeight - 4.0f;
                PaintStyleFill(rt,
                    Rect(trackX, trackY, trackWidth, trackHeight),
                    StyleCorners(trackWidth * 0.5f),
                    scrollStyle.GetFill(StyleTokens::ScrollTrackFill,
                        StyleFill::Solid(effectiveTheme.Get(ThemeRole::ScrollTrack))),
                    scrollStyle.GetFloat(StyleTokens::Opacity, 1.0f));

                float thumbHeight = max(20.0f, trackHeight * (trackHeight / (trackHeight + listMaxScroll_)));
                float thumbY = trackY + (trackHeight - thumbHeight) * (listScrollOffset_ / listMaxScroll_);
                PaintStyleFill(rt,
                    Rect(trackX, thumbY, trackWidth, thumbHeight),
                    StyleCorners(trackWidth * 0.5f),
                    StyleFill::Solid(scrollStyle.GetColor(
                        StyleTokens::ScrollThumbFill,
                        effectiveTheme.Get(ThemeRole::ScrollThumb))),
                    scrollStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            }

            if (clipGeometry) rt->PopLayer();
            else rt->PopAxisAlignedClip();
        }

        void UpdateAnimation(float deltaTime) override {
            float targetExpand = expanded_ ? 1.0f : 0.0f;
            if (expandProgress_ < targetExpand) { expandProgress_ += expandSpeed_ * deltaTime; if (expandProgress_ > targetExpand) expandProgress_ = targetExpand; }
            else if (expandProgress_ > targetExpand) { expandProgress_ -= expandSpeed_ * deltaTime; if (expandProgress_ < targetExpand) expandProgress_ = targetExpand; }

            float targetHover = hovered_ ? 1.0f : 0.0f;
            if (hoverProgress_ < targetHover) { hoverProgress_ += hoverSpeed_ * deltaTime; if (hoverProgress_ > targetHover) hoverProgress_ = targetHover; }
            else if (hoverProgress_ > targetHover) { hoverProgress_ -= hoverSpeed_ * deltaTime; if (hoverProgress_ < targetHover) hoverProgress_ = targetHover; }

            const float epsilon = 0.001f;
            if (itemHoverProgress_.size() != items_.size())
                itemHoverProgress_.resize(items_.size(), 0.0f);
            bool itemHoverAnimating = false;
            for (int i = 0; i < (int)itemHoverProgress_.size(); ++i) {
                const float target = (i == hoveredItemIndex_) ? 1.0f : 0.0f;
                float& progress = itemHoverProgress_[(size_t)i];
                if (progress < target)
                    progress = min(target, progress + hoverSpeed_ * deltaTime);
                else if (progress > target)
                    progress = max(target, progress - hoverSpeed_ * deltaTime);
                if (progress > epsilon && progress < 1.0f - epsilon)
                    itemHoverAnimating = true;
            }

            const float lerpFactor = 1.0f - exp(-deltaTime * indicatorSpeed_);
            indicatorY_ += (targetIndicatorY_ - indicatorY_) * lerpFactor;
            if (fabs(indicatorY_ - targetIndicatorY_) < 0.01f) indicatorY_ = targetIndicatorY_;

            if (editable_ && focused_) {
                cursorBlinkTime_ += deltaTime;
                if (cursorBlinkTime_ >= cursorBlinkInterval_) { cursorBlinkTime_ = 0.0f; showCursor_ = !showCursor_; RequestRepaint(); }
            }

            if (itemHoverAnimating || HasActiveAnimation()) RequestRepaint();
            ConvergeValue(expandProgress_, expanded_ ? 1.0f : 0.0f, 0.001f);
            ConvergeValue(hoverProgress_, hovered_ ? 1.0f : 0.0f, 0.001f);
            ConvergeValue(indicatorY_, targetIndicatorY_, 0.1f);
            // 收起动画已收敛到 0：在 UI 线程断连 DrawOverlay（render 线程只负责画，不碰 Connection）
            if (!expanded_ && expandProgress_ <= 0.001f)
                overlayConn_.disconnect();
        }

        bool HasActiveAnimation() const override {
            const float epsilon = 0.001f;
            bool itemHoverAnimating = false;
            for (int i = 0; i < (int)itemHoverProgress_.size(); ++i) {
                const float target = (i == hoveredItemIndex_) ? 1.0f : 0.0f;
                const float progress = itemHoverProgress_[(size_t)i];
                if (fabs(progress - target) > epsilon) {
                    itemHoverAnimating = true;
                    break;
                }
            }
            return itemHoverAnimating ||
                (expanded_ ? (expandProgress_ < 1.0f - epsilon) : (expandProgress_ > epsilon)) ||
                (hovered_ ? (hoverProgress_ < 1.0f - epsilon) : (hoverProgress_ > epsilon)) ||
                (fabs(indicatorY_ - targetIndicatorY_) > 0.01f) ||
                (editable_ && focused_ && cursorBlinkInterval_ > 0.0f);
        }

        void OnMouseEnter() override { hovered_ = true; RequestRepaint(); MouseEnter.Fire(); }
        void OnMouseLeave() override { hovered_ = false; hoveredItemIndex_ = -1; RequestRepaint(); MouseLeave.Fire(); }
        void OnPointerCancel() override { CollapseInternal(); hovered_ = false; hoveredItemIndex_ = -1; pressedItemIndex_ = -1; }

        void OnMouseMove(float x, float y) override {
            auto _rg = RenderGuard();
            if (!expanded_) {
                hoveredItemIndex_ = -1;
                MouseMove.Fire(x, y);
                return;
            }
            int prevHover = hoveredItemIndex_;
            hoveredItemIndex_ = GetItemIndexFromPoint(x, y);
            if (hoveredItemIndex_ != prevHover) RequestRepaint();
            MouseMove.Fire(x, y);
        }

        void OnMouseDown(float x, float y) override {
            auto _rg = RenderGuard();
            if (expanded_) {
                bool insideList = IsPointInExpandedList(x, y);
                bool insideSelf = arrangedRect_.Contains(x, y);

                if (insideList) {
                    int idx = GetItemIndexFromPoint(x, y);
                    pressedItemIndex_ = idx;
                    pressedOnSelf_ = false;
                    RequestRepaint();
                }
                else if (insideSelf) {
                    pressedOnSelf_ = true;
                    pressedItemIndex_ = -1;
                    PlaceCaretFromX(x);
                    RequestRepaint();
                }
                else {
                    CollapseInternal();
                }
                MouseDown.Fire(x, y);
                return;
            }

            ExpandInternal();
            if (!justExpanded_) PlaceCaretFromX(x);   // 刚展开这一次点击不重定位光标（justExpanded_ 生效）
            MouseDown.Fire(x, y);
        }

        void OnMouseUp(float x, float y) override {
            auto _rg = RenderGuard();
            if (justExpanded_) {
                justExpanded_ = false;
                MouseUp.Fire(x, y);
                return;
            }

            if (expanded_) {
                if (pressedItemIndex_ >= 0) {
                    int idx = GetItemIndexFromPoint(x, y);
                    if (idx == pressedItemIndex_ && !IsItemDisabled(idx)) {
                        SetSelectedIndex(idx);
                    }
                }
                CollapseInternal();
            }
            RequestRepaint();
            MouseUp.Fire(x, y);
        }

        bool OnMouseWheel(float deltaX, float deltaY) override {
            auto _rg = RenderGuard();
            if (expanded_ && listMaxScroll_ > 0) {
                listScrollOffset_ = clamp(listScrollOffset_ - deltaY * 30.0f, 0.0f, listMaxScroll_);
                RequestRepaint();
                return true;
            }
            return false;
        }

        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            auto _rg = RenderGuard();
            if (!IsEffectivelyEnabled()) return;
            if (key == VK_F4 || (!editable_ && (key == VK_SPACE || key == VK_RETURN))) {
                if (expanded_ && key == VK_RETURN && previewActive_) {
                    const bool changed = selectedIndex_ != previewStart_;
                    previewActive_ = false;
                    CollapseInternal();
                    if (changed) SelectionChanged(selectedIndex_);
                }
                else if (expanded_) CollapseInternal();
                else { ExpandInternal(); justExpanded_ = false; }
                KeyDown.Fire(key, lParam);
                return;
            }
            if (!editable_ && !expanded_ && (key == VK_UP || key == VK_DOWN)) {
                int step = key == VK_UP ? -1 : 1;
                int next = selectedIndex_ < 0 ? (step > 0 ? 0 : (int)items_.size()-1) : selectedIndex_ + step;
                while (next >= 0 && next < (int)items_.size() && IsItemDisabled(next)) next += step;
                if (next >= 0 && next < (int)items_.size()) SetSelectedIndex(next);
                KeyDown.Fire(key, lParam);
                return;
            }
            if (editable_) {
                switch (key) {
                case VK_BACK:
                    if (caretPos_ > 0 && !editText_.empty()) {
                        editText_.erase(caretPos_ - 1, 1);
                        caretPos_--;
                        ResetCursorBlink();
                        if (filterEnabled_) ApplyFilter(); else { UpdateToolTip(); RequestRepaint(); }
                    }
                    KeyDown.Fire(key, lParam);
                    return;
                case VK_DELETE:
                    if (caretPos_ >= 0 && caretPos_ < (int)editText_.size()) {
                        editText_.erase(caretPos_, 1);
                        ResetCursorBlink();
                        if (filterEnabled_) ApplyFilter(); else { UpdateToolTip(); RequestRepaint(); }
                    }
                    return;
                case VK_LEFT: caretPos_ = max(0, caretPos_ - 1); ResetCursorBlink(); RequestRepaint(); return;
                case VK_RIGHT: caretPos_ = min((int)editText_.size(), caretPos_ + 1); ResetCursorBlink(); RequestRepaint(); return;
                case VK_HOME: caretPos_ = 0; ResetCursorBlink(); RequestRepaint(); return;
                case VK_END: caretPos_ = (int)editText_.size(); ResetCursorBlink(); RequestRepaint(); return;
                case VK_RETURN:
                    if (expanded_ && selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size()) {
                        editText_ = items_[selectedIndex_];
                        caretPos_ = (int)editText_.size();
                    }
                    if (expanded_ && previewActive_) {
                        const bool changed = selectedIndex_ != previewStart_;
                        previewActive_ = false;
                        CollapseInternal();
                        if (changed) SelectionChanged(selectedIndex_);
                        return;
                    }
                    CollapseInternal();
                    RequestRepaint();
                    return;
                case VK_ESCAPE:
                    if (previewActive_) {
                        SetSelectedIndexInternal(previewStart_, false, false);
                        previewActive_ = false;
                    }
                    CollapseInternal();
                    return;
                default: break;
                }
            }
            if (expanded_) {
                if (key == VK_ESCAPE) {
                    if (previewActive_) {
                        SetSelectedIndexInternal(previewStart_, false, false);
                        previewActive_ = false;
                    }
                    CollapseInternal();
                    return;
                }
                if (key == VK_UP || key == VK_DOWN) {
                    int step = (key == VK_UP) ? -1 : 1;
                    int newIdx = selectedIndex_ + step;
                    while (newIdx >= 0 && newIdx < (int)items_.size() && IsItemDisabled(newIdx)) newIdx += step;
                    if (newIdx >= 0 && newIdx < (int)items_.size()) {
                        if (previewActive_) SetSelectedIndexInternal(newIdx, false, false);
                        else SetSelectedIndex(newIdx);
                    }
                    return;
                }
                if (key == VK_RETURN) {
                    if (previewActive_) {
                        const bool changed = selectedIndex_ != previewStart_;
                        previewActive_ = false;
                        CollapseInternal();
                        if (changed) SelectionChanged(selectedIndex_);
                    }
                    else {
                        CollapseInternal();
                    }
                    return;
                }
            }
            KeyDown.Fire(key, lParam);
        }

        void OnFocus() override { focused_ = true; ResetCursorBlink(); RequestRepaint(); Focused.Fire(); }
        void OnBlur() override {
            focused_ = false;
            if (previewActive_) {
                SetSelectedIndexInternal(previewStart_, false, false);
                previewActive_ = false;
            }
            if (expanded_) CollapseInternal();
            RequestRepaint();
            Blurred.Fire();
        }
        void OnChar(wchar_t ch) override {
            auto _rg = RenderGuard();
            if (!editable_ || !focused_) return;
            if (ch < 32 || ch == L'\r' || ch == L'\n') return;
            if (caretPos_ < 0) caretPos_ = 0;
            if (caretPos_ > (int)editText_.size()) caretPos_ = (int)editText_.size();
            editText_.insert(caretPos_, 1, ch);
            caretPos_++;
            ResetCursorBlink();
            if (filterEnabled_) {
                ApplyFilter();
                if (!expanded_ && !items_.empty()) ExpandInternal();
            }
            else { UpdateToolTip(); RequestRepaint(); }
            Char.Fire(ch);
        }

        void CollectExpandedComboBoxes(std::vector<ComboBox*>& list) override {
            if (expanded_ || expandProgress_ > 0.01f) list.push_back(this);
        }

        void ReleaseDeviceResources() override {
            bgBrush_.Reset(); borderBrush_.Reset(); textBrush_.Reset(); arrowBrush_.Reset();
            listBgBrush_.Reset(); listBorderBrush_.Reset(); itemBgBrush_.Reset(); itemTextBrush_.Reset();
            scrollTrackBrush_.Reset(); scrollThumbBrush_.Reset(); indicatorBrush_.Reset(); caretBrush_.Reset();
            UIElement::ReleaseDeviceResources();
        }

    private:
        float MeasureEditX(int index) const {
            if (editText_.empty()) return 0.0f;
            if (index < 0) index = 0;
            if (index > (int)editText_.size()) index = (int)editText_.size();
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            IDWriteTextFormat* efmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
            if (!factory || !efmt) return index * 7.0f;
            ComPtr<IDWriteTextLayout> layout;
            factory->CreateTextLayout(editText_.c_str(), (UINT32)editText_.length(), efmt, 10000.0f, 100.0f, &layout);
            if (!layout) return index * 7.0f;
            DWRITE_HIT_TEST_METRICS m{};
            float x = 0.0f, y = 0.0f;
            layout->HitTestTextPosition((UINT32)index, false, &x, &y, &m);
            return x;
        }
        int EditIndexFromX(float localX) const {
            if (editText_.empty()) return 0;
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            IDWriteTextFormat* efmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
            if (!factory || !efmt) return (int)(localX / 7.0f);
            ComPtr<IDWriteTextLayout> layout;
            factory->CreateTextLayout(editText_.c_str(), (UINT32)editText_.length(), efmt, 10000.0f, 100.0f, &layout);
            if (!layout) return (int)(localX / 7.0f);
            BOOL trailing = FALSE, inside = FALSE;
            DWRITE_HIT_TEST_METRICS m{};
            layout->HitTestPoint(localX, 5.0f, &trailing, &inside, &m);
            int pos = (int)m.textPosition;
            if (trailing) pos += (int)m.length;
            if (pos < 0) pos = 0;
            if (pos > (int)editText_.size()) pos = (int)editText_.size();
            return pos;
        }
        void ResetCursorBlink() { showCursor_ = true; cursorBlinkTime_ = 0.0f; }
        void PlaceCaretFromX(float x) {
            if (!editable_) return;
            caretPos_ = EditIndexFromX(x - (arrangedRect_.x + 8));
            ResetCursorBlink();
        }

        void UpdateIndicatorPosition() {
            if (selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size()) {
                targetIndicatorY_ = selectedIndex_ * listItemHeight_;
            }
            else {
                targetIndicatorY_ = 0.0f;
            }
            if (indicatorY_ < 0.0f) indicatorY_ = targetIndicatorY_;
        }

        // Drawing, hover and click all use the same animated window-DIP rectangle.
        Rect ExpandedListRect() const {
            const float h = listViewHeight_ * clamp(expandProgress_, 0.0f, 1.0f);
            return Rect(listLeft_, expandUp_ ? arrangedRect_.y - h : arrangedRect_.y + arrangedRect_.height,
                        listWidth_, h);
        }
        int GetItemIndexFromPoint(float x, float y) const {
            if (!IsPointInExpandedList(x, y)) return -1;
            const Rect r = ExpandedListRect();
            const int index = (int)((y - r.y + listScrollOffset_) / listItemHeight_);
            return index >= 0 && index < (int)items_.size() ? index : -1;
        }

        void AcquireControlCapture() {
            if (!controlCaptureActive_) {
                if (GetWindow()) GetWindow()->RequestElementCapture(this);
                else UIZSignals::ElementCaptureRequest(GetWindow(), this);
                controlCaptureActive_ = true;
            }
        }

        void ReleaseControlCapture() {
            if (controlCaptureActive_) {
                if (GetWindow()) GetWindow()->ReleaseElementCapture(this);
                else UIZSignals::ElementCaptureRelease(GetWindow(), this);
                controlCaptureActive_ = false;
            }
        }

        // 展开时才挂全局 DrawOverlay；收起且动画结束即断连（懒连接，避免未展开的 ComboBox 每帧空跑）
        void EnsureOverlayConnected() {
            if (overlayConn_) return;
            overlayConn_ = UIZSignals::DrawOverlay.connect(
                [this](Window* w, ID2D1RenderTarget* rt) {
                    if (w != GetWindow()) return;                 // 只画在自己所属窗口上
                    if (expanded_ || expandProgress_ > 0.01f) DrawExpandedList(rt);
                    // 不再在 render 线程 disconnect（Connection 引用计数跨线程竞态）；
                    // 收起动画结束后的断连改由 UI 线程的 UpdateAnimation 完成。
                },
                ConnectionThread::CurrentThread,
                connectionGroup_);
        }

        // 下拉目标几何（动画结束态）：UI 命中/箭头方向与 render 共用同一份，避免"UI 命中用上一帧几何"
        void UpdateListGeometry() {
            UpdateListGeometry(GetWindow() ? GetWindow()->GetClientWidthDip() : 0.0f,
                               GetWindow() ? GetWindow()->GetClientHeightDip() : 0.0f);
        }
        void UpdateListGeometry(float windowW, float windowH) {
            if (itemWidthsDirty_) RecalcItemWidths();
            listWidth_ = max(arrangedRect_.width, widestItemWidth_ > 0 ? widestItemWidth_ + 24.0f : 0.0f);
            listWidth_ = min(listWidth_, maxPopupWidth_);
            if (windowW > 0) listWidth_ = min(listWidth_, windowW);
            listLeft_ = windowW > 0 ? clamp(arrangedRect_.x, 0.0f, max(0.0f, windowW - listWidth_)) : arrangedRect_.x;
            float fullListHeight = (float)items_.size() * listItemHeight_;
            float visibleListHeight = fullListHeight;
            if (maxVisibleItems_ > 0) visibleListHeight = min(fullListHeight, maxVisibleItems_ * listItemHeight_);
            if (windowH <= 0.0f) {   // 窗口未就绪：不做屏幕 clamp（保证命中区非空）
                listViewHeight_ = visibleListHeight;
                listMaxScroll_ = max(0.0f, fullListHeight - listViewHeight_);
                listScrollOffset_ = clamp(listScrollOffset_, 0.0f, listMaxScroll_);
                return;
            }
            float belowSpace = windowH - (arrangedRect_.y + arrangedRect_.height);
            float aboveSpace = arrangedRect_.y;
            expandUp_ = (belowSpace < visibleListHeight && aboveSpace > belowSpace);
            float avail = expandUp_ ? aboveSpace : belowSpace;
            if (avail < 0.0f) avail = 0.0f;
            if (avail < visibleListHeight) visibleListHeight = avail;
            listViewHeight_ = visibleListHeight;                 // 目标高度（不再被 render 的动画值覆盖）
            listMaxScroll_ = max(0.0f, fullListHeight - listViewHeight_);
            listScrollOffset_ = clamp(listScrollOffset_, 0.0f, listMaxScroll_);
        }

        void ExpandInternal() {
            if (expanded_ || items_.empty()) return;
            EnsureOverlayConnected();   // 按需连接全局 DrawOverlay
            expanded_ = true;
            justExpanded_ = true;
            previewStart_ = selectedIndex_;
            previewActive_ = previewSelection_;
            AcquireControlCapture();
            hoveredItemIndex_ = -1;
            pressedItemIndex_ = -1;
            pressedOnSelf_ = false;
            listScrollOffset_ = 0.0f;
            UpdateListGeometry();   // 立即算出目标几何（命中/箭头不再等于第一帧渲染后）
            InvalidateLayout();
            RequestRepaint();
            DropDownOpened();
        }

        void CollapseInternal() {
            bool wasExpanded = expanded_;
            expanded_ = false;
            if (controlCaptureActive_) {
                ReleaseControlCapture();
            }
            hoveredItemIndex_ = -1;
            pressedItemIndex_ = -1;
            pressedOnSelf_ = false;
            justExpanded_ = false;
            if (wasExpanded) {
                InvalidateLayout();
                RequestRepaint();
                DropDownClosed();
            }
        }

        std::vector<std::wstring> items_;
        std::vector<std::wstring> allItems_;
        std::vector<bool> disabledItems_;      // 按源索引（allItems_）存储
        std::vector<int> filteredToSource_;    // items_[i] 对应的 allItems_ 源索引
        std::wstring placeholder_;
        int maxVisibleItems_ = 0;
        bool editable_ = false;
        bool previewSelection_ = false;
        bool previewActive_ = false;
        int previewStart_ = -1;
        bool filterEnabled_ = false;
        std::wstring editText_;
        int caretPos_ = 0;
        bool focused_ = false;
        bool showCursor_ = true;
        float cursorBlinkTime_ = 0.0f;
        float cursorBlinkInterval_ = 0.5f;
        ComPtr<ID2D1SolidColorBrush> caretBrush_;
        int selectedIndex_;
        bool noAutoSelect_ = false;   // 显式 SetSelectedIndex(-1) 后不再自动选中第一项
        bool expanded_;
        float expandProgress_;
        Connection overlayConn_;   // 懒连接的 DrawOverlay 句柄
        int hoveredItemIndex_;
        int pressedItemIndex_;
        std::vector<float> itemHoverProgress_;
        bool pressedOnSelf_;
        bool justExpanded_;

        D2D1_COLOR_F normalBgColor_;
        D2D1_COLOR_F hoverItemColor_;
        D2D1_COLOR_F hoverBgColor_;
        D2D1_COLOR_F borderColor_;
        bool hovered_;
        float hoverProgress_;

        float listScrollOffset_;
        float listMaxScroll_;
        float listLeft_ = 0.0f, listWidth_ = 0.0f;
        float listViewHeight_;
        float listItemHeight_;

        float avgItemWidth_ = 0.0f;      // 选项文本平均宽度 → 折叠框据此定宽
        float widestItemWidth_ = 0.0f;   // 最宽选项文本 → 下拉框据此定宽（保证完整显示）
        bool itemWidthsDirty_ = true;    // 宽度缓存失效标志（数据变化才重算，避免每帧测量）

        float indicatorY_;
        float targetIndicatorY_;
        float indicatorWidth_;
        float indicatorHeightRatio_;
        float maxPopupWidth_;
        bool autoSizeToContent_;
        D2D1_COLOR_F indicatorColor_;

        float expandSpeed_;
        float hoverSpeed_;
        float indicatorSpeed_;

        bool controlCaptureActive_;
        bool expandUp_;

        ComPtr<ID2D1SolidColorBrush> bgBrush_;
        ComPtr<ID2D1SolidColorBrush> borderBrush_;
        ComPtr<ID2D1SolidColorBrush> textBrush_;
        ComPtr<ID2D1SolidColorBrush> arrowBrush_;
        ComPtr<ID2D1SolidColorBrush> listBgBrush_;
        ComPtr<ID2D1SolidColorBrush> listBorderBrush_;
        ComPtr<ID2D1SolidColorBrush> itemBgBrush_;
        ComPtr<ID2D1SolidColorBrush> itemTextBrush_;
        ComPtr<ID2D1SolidColorBrush> scrollTrackBrush_;
        ComPtr<ID2D1SolidColorBrush> scrollThumbBrush_;
        ComPtr<ID2D1SolidColorBrush> indicatorBrush_;
    };

    // ---------- 开关 ----------
    class ToggleSwitch : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"ToggleSwitch"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (isOn_) state |= StyleState::Checked | StyleState::Selected;
            if (hoverProgress_ > 0.001f) state |= StyleState::Hover;
            return state;
        }
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::CheckBox; }
        int  GetAccessibleToggleState() const override { return IsOn() ? 1 : 0; }   // UIA Toggle
        void AccessibilityToggle() override { SetOn(!IsOn()); }
        float DebugAnimationProgress() const override { return toggleProgress_; }
        inline static float DefaultAnimationSpeed = 9.6f;
        inline static float DefaultAnimationDuration = 0.18f;   // 一次完整开关动画时长（秒）
        inline static Color DefaultOnColor = Color::FromArgb(255, 0, 120, 212);
        inline static Color DefaultOffColor = Color::FromArgb(255, 200, 200, 200);
        inline static Color DefaultKnobColor = Color::FromArgb(255, 255, 255, 255);
        inline static float DefaultWidth = 50.0f;
        inline static float DefaultHeight = 24.0f;
        inline static float DefaultHorizontalStretchWeight = 0.0f;
        inline static float DefaultVerticalStretchWeight = 0.0f;
        inline static Color DefaultDisabledColor = Color::FromArgb(255, 224, 224, 224);

        ZSignal<bool> Toggled;

        ToggleSwitch(bool initialState = false) : isOn_(initialState), hovered_(false), hoverProgress_(0.0f), toggleProgress_(initialState ? 1.0f : 0.0f),
            onColor_(DefaultOnColor), offColor_(DefaultOffColor), knobColor_(DefaultKnobColor),
            animSpeed_(DefaultAnimationSpeed) {
            width_ = DefaultWidth; height_ = DefaultHeight;
        }

        void SetOn(bool on) {
            if (isOn_ != on) {
                isOn_ = on;
                auto life = lifetime_;
                animFrom_ = toggleProgress_; animT_ = 0.0f;
                Toggled(isOn_);
                if (!life->alive.load(std::memory_order_acquire)) return;
                RequestRepaint();
                AccessibilityNotifyPropertyChanged();   // UIA Toggle 变化
            }
        }
        bool IsOn() const { return isOn_; }
        void SetColors(Color on, Color off, Color knob) {
            MarkUserColor(); onColor_ = on; offColor_ = off; knobColor_ = knob;
            trackBrush_.Reset(); knobBrush_.Reset();
            if (!ThemeManager::IsApplying()) {
                SetStyleValue(StyleTokens::BackgroundFillSelected, StyleFill::Solid(on));
                SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(off));
                SetStyleValueForPart(L"knob", StyleTokens::ThumbFill, knob);
            }
            RequestRepaint();
        }
        void SetAnimationSpeed(float speed) { animSpeed_ = speed; }
        void SetSize(float w, float h) { width_ = w; height_ = h; InvalidateLayout(); RequestRepaint(); }
        void SetIndeterminate(bool ind) { indeterminate_ = ind; animFrom_ = toggleProgress_; animT_ = 0.0f; RequestRepaint(); }
        bool IsIndeterminate() const { return indeterminate_; }
        void SetLabel(const std::wstring& text) { label_ = text; InvalidateLayout(); RequestRepaint(); }
        std::wstring GetLabel() const { return label_; }
        void SetLabelColor(Color c) {
            MarkUserColor(); labelColor_ = c.ToD2D(); labelBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, c);
            RequestRepaint();
        }

        static void SetDefaultAnimationSpeed(float speed) { DefaultAnimationSpeed = speed; }
        static void SetDefaultColors(Color on, Color off, Color knob) { DefaultOnColor = on; DefaultOffColor = off; DefaultKnobColor = knob; }
        static void SetDefaultSize(float width, float height) { DefaultWidth = width; DefaultHeight = height; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        void ArrangeOverride(const Rect& finalRect) override {
            float tw = width_, th = height_;
            float w = label_.empty() ? tw : finalRect.width;
            float h = max(th, finalRect.height);
            UIElement::ArrangeOverride(Rect(finalRect.x, finalRect.y, w, h));
            float ty = finalRect.y + (h - th) / 2.0f;
            trackRect_ = Rect(finalRect.x, ty, tw, th);
        }

        Size MeasureOverride(const Size& availableSize) override {
            float tw = width_, th = height_;
            if (label_.empty()) return Size(tw, th);
            auto fmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
            ComPtr<IDWriteTextLayout> layout;
            if (fmt) FontManager::Instance().GetFactory()->CreateTextLayout(label_.c_str(), (UINT32)label_.length(), fmt, 10000.0f, 100.0f, &layout);
            DWRITE_TEXT_METRICS tm{};
            if (layout) layout->GetMetrics(&tm);
            return Size(tw + 6.0f + tm.width, max(th, tm.height));
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;
            bool en = IsEffectivelyEnabled();
            Rect& tr = trackRect_;
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(offColor_);
            defaults.values[StyleTokens::BackgroundFillSelected] = StyleFill::Solid(onColor_);
            defaults.values[StyleTokens::BackgroundFillDisabled] = StyleFill::Solid(DefaultDisabledColor);
            defaults.values[StyleTokens::ThumbFill] = knobColor_;
            defaults.values[StyleTokens::ThumbFillHover] = knobColor_;
            defaults.values[StyleTokens::TextColor] = Color::FromD2D(labelColor_);
            defaults.values[StyleTokens::CornerRadius] =
                StyleCorners(height_ * 0.5f);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"track", GetStyleState(), defaults);
            StyleFill track = BlendStyleFill(
                style.GetFill(StyleTokens::BackgroundFill, StyleFill::Solid(offColor_)),
                style.GetFill(StyleTokens::BackgroundFillSelected, StyleFill::Solid(onColor_)),
                toggleProgress_);
            if (!en)
                track = style.GetFill(StyleTokens::BackgroundFillDisabled,
                    StyleFill::Solid(DefaultDisabledColor));
            PaintStyleFill(rt, tr,
                style.GetCorners(StyleTokens::CornerRadius,
                    StyleCorners(tr.height / 2.0f)), track,
                style.GetFloat(StyleTokens::Opacity, 1.0f));

            float knobSize = tr.height - 4 + hoverProgress_ * 2.0f;
            // movable 夹到 >=0：窗口很窄（如 SetSize(20,24)）时 (tr.width-4-knobSize) 为负 → knob 会向反方向越界
            float movable = max(0.0f, tr.width - 4 - knobSize);
            float knobX = tr.x + 2 + movable * toggleProgress_;
            Rect knobRect(knobX, tr.y + (tr.height - knobSize) / 2, knobSize, knobSize);

            StyleSnapshot knobDefaults;
            knobDefaults.values[StyleTokens::ThumbFill] = knobColor_;
            knobDefaults.values[StyleTokens::ThumbFillHover] = knobColor_;
            knobDefaults.values[StyleTokens::CornerRadius] =
                StyleCorners(knobSize * 0.5f);
            knobDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot knobStyle = ResolveElementStyle(
                this, L"knob", GetStyleState(), knobDefaults);
            StyleFill knobFill = GetStyleFillOrSolid(
                knobStyle, StyleTokens::ThumbFill, knobColor_);
            if (hoverProgress_ > 0.001f) {
                StyleFill hoverKnob = GetStyleFillOrSolid(
                    knobStyle, StyleTokens::ThumbFillHover, knobColor_);
                knobFill = BlendStyleFill(knobFill, hoverKnob, hoverProgress_);
            }
            PaintStyleFill(rt, knobRect,
                knobStyle.GetCorners(StyleTokens::CornerRadius,
                    StyleCorners(knobSize * 0.5f)),
                knobFill,
                knobStyle.GetFloat(StyleTokens::Opacity, 1.0f));

            if (!label_.empty()) {
                auto fmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
                D2D1_COLOR_F lc = en
                    ? style.GetColor(StyleTokens::TextColor, Color::FromD2D(labelColor_)).ToD2D()
                    : D2D1::ColorF(0.55f, 0.55f, 0.55f, 1.0f);
                if (!labelBrush_) rt->CreateSolidColorBrush(lc, labelBrush_.GetAddressOf());
                else labelBrush_->SetColor(lc);
                D2D1_RECT_F lr = D2D1::RectF(tr.x + tr.width + 6.0f, arrangedRect_.y, arrangedRect_.x + arrangedRect_.width, arrangedRect_.y + arrangedRect_.height);
                if (fmt && labelBrush_) rt->DrawText(label_.c_str(), (UINT32)label_.length(), fmt, lr, labelBrush_.Get());
            }
        }

        void UpdateAnimation(float deltaTime) override {
            // 时长驱动 ease-out（约 0.16s）：**到点精确结束**，动画一停就不再重绘。
            //   之前用指数收敛，要爬到阈值以下约需 6.2τ ≈ 0.65s，期间每帧重绘 → 用户反馈"开关好卡"。
            const float dur = AnimDuration();
            const float target = indeterminate_ ? 0.5f : (isOn_ ? 1.0f : 0.0f);
            if (!pressed_) {
                if (animT_ < dur) {
                    animT_ = min(dur, animT_ + deltaTime);
                    toggleProgress_ = animFrom_ + (target - animFrom_) * detail::EaseInOutCubic(animT_ / dur);
                }
                else toggleProgress_ = target;
            }
            const float hoverTarget = hovered_ ? 1.0f : 0.0f;
            if (hoverT_ < dur) {
                hoverT_ = min(dur, hoverT_ + deltaTime);
                hoverProgress_ = hoverFrom_ + (hoverTarget - hoverFrom_) * detail::EaseOutCubic(hoverT_ / dur);
            }
            else hoverProgress_ = hoverTarget;
            if (HasActiveAnimation()) RequestRepaint();
        }

        // animSpeed_ 保持"越大越快"的语义：把它换算成时长倍率
        float AnimDuration() const { return max(0.02f, DefaultAnimationDuration * (DefaultAnimationSpeed / max(0.001f, animSpeed_))); }

        bool HasActiveAnimation() const override {
            const float dur = AnimDuration();
            return animT_ < dur || hoverT_ < dur;
        }

        void OnMouseEnter() override { if (!IsEffectivelyEnabled()) return; hovered_ = true; hoverFrom_ = hoverProgress_; hoverT_ = 0.0f; RequestRepaint(); MouseEnter.Fire(); }
        void OnMouseLeave() override { hovered_ = false; hoverFrom_ = hoverProgress_; hoverT_ = 0.0f; RequestRepaint(); MouseLeave.Fire(); }
        void OnMouseDown(float x, float y) override {
            if (!IsEffectivelyEnabled()) return;
            indeterminate_ = false;
            pressed_ = true;
            dragMoved_ = false;
            dragStartX_ = x;
            dragStartProgress_ = toggleProgress_;
            animT_ = AnimDuration();   // 按住时冻结当前视觉，松开后再决定切换/吸附
            if (Window* w = GetWindow()) w->RequestElementCapture(this);
            else UIZSignals::ElementCaptureRequest(GetWindow(), this);
            RequestRepaint();
            MouseDown.Fire(x, y);
        }
        void OnMouseMove(float x, float y) override {
            if (pressed_) {
                const float dx = x - dragStartX_;
                if (!dragMoved_ && fabs(dx) > 2.0f) dragMoved_ = true;
                if (dragMoved_) {
                    const float knob = max(1.0f, trackRect_.height - 4.0f);
                    const float movable = max(1.0f, trackRect_.width - 4.0f - knob);
                    toggleProgress_ = clamp(dragStartProgress_ + dx / movable, 0.0f, 1.0f);
                    RequestRepaint();
                }
            }
            MouseMove.Fire(x, y);
        }
        void OnMouseUp(float x, float y) override {
            if (!pressed_) return;
            auto life = lifetime_;
            pressed_ = false;
            if (Window* w = GetWindow()) w->ReleaseElementCapture(this);
            else UIZSignals::ElementCaptureRelease(GetWindow(), this);

            if (dragMoved_) {
                const bool wantOn = toggleProgress_ >= 0.5f;
                const bool changed = (wantOn != isOn_);
                isOn_ = wantOn;
                animFrom_ = toggleProgress_;
                animT_ = 0.0f;
                if (changed) {
                    Toggled(isOn_);
                    if (!life->alive.load(std::memory_order_acquire)) return;
                    AccessibilityNotifyPropertyChanged();
                }
            }
            else {
                SetOn(!isOn_);
            }
            if (!life->alive.load(std::memory_order_acquire)) return;
            dragMoved_ = false;
            RequestRepaint();
            MouseUp.Fire(x, y);
        }
        bool IsFocusable() const override { return true; }
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            if (!IsEffectivelyEnabled()) return;
            auto life = lifetime_;
            if (key == VK_SPACE || key == VK_RETURN) {
                indeterminate_ = false;
                SetOn(!isOn_);
            }
            if (!life->alive.load(std::memory_order_acquire)) return;
            KeyDown.Fire(key, lParam);
        }

        void ReleaseDeviceResources() override {
            trackBrush_.Reset();
            knobBrush_.Reset();
            labelBrush_.Reset();
            UIElement::ReleaseDeviceResources();
        }

    private:
        bool isOn_, hovered_;
        bool pressed_ = false, dragMoved_ = false;
        float dragStartX_ = 0.0f, dragStartProgress_ = 0.0f;
        float hoverProgress_, toggleProgress_;
        Color onColor_, offColor_, knobColor_;
        float animSpeed_;
        float animFrom_ = 0.0f, animT_ = 1e9f;     // 数值动画（起值/已用时长）
        float hoverFrom_ = 0.0f, hoverT_ = 1e9f;   // 悬停动画
        bool indeterminate_ = false;
        std::wstring label_;
        D2D1_COLOR_F labelColor_ = D2D1::ColorF(0.15f, 0.15f, 0.15f, 1.0f);
        D2D1_RECT_F trackRectD2D_ = D2D1::RectF(0, 0, 0, 0);
        Rect trackRect_;
        ComPtr<ID2D1SolidColorBrush> trackBrush_;
        ComPtr<ID2D1SolidColorBrush> knobBrush_;
        ComPtr<ID2D1SolidColorBrush> labelBrush_;
    };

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
        void SetBarWidth(float w) { barWidth_ = max(1.0f, w); }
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
        void OnMouseEnter() override { hovering_ = true; MarkActive(); RequestRepaint(); RepaintHost(); }
        void OnMouseLeave() override { hovering_ = false; MarkActive(); if (!dragging_) { RequestRepaint(); RepaintHost(); } }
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
                RequestRepaint(); RepaintHost();
            }
            float st = ShrinkTarget();
            if (fabs(st - shrinkProgress_) > 0.001f) {
                shrinkProgress_ += (st - shrinkProgress_) * min(1.0f, animSpeed_ * dt);
                if (fabs(st - shrinkProgress_) < 0.001f) shrinkProgress_ = st;
                RequestRepaint(); RepaintHost();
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
        void RepaintHost() { if (UIElement* p = GetParent()) p->RequestRepaint(); }   // 让宿主重画被滚动条扩张/收缩覆盖的区域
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

        void OnMouseMove(float x, float y) override {
            lastMouseX_ = x; lastMouseY_ = y;
            // 滚动条 hover 状态更新（同时也会在 ScrollBar::OnMouseEnter/Leave 中设置，这里确保一致）
            bool oldV = isVerticalHovered_, oldH = isHorizontalHovered_;
            isVerticalHovered_ = (vScrollBar_ && vScrollBar_->IsVisible() && vScrollBar_->HitTest(x, y));
            isHorizontalHovered_ = (hScrollBar_ && hScrollBar_->IsVisible() && hScrollBar_->HitTest(x, y));
            if (oldV != isVerticalHovered_ || oldH != isHorizontalHovered_)
                RequestRepaint();

            // 传递给内容
            if (content_ && !isVerticalHovered_ && !isHorizontalHovered_) {
                UIElement* hit = content_->HitTest(x, y);
                if (hit) hit->OnMouseMove(x, y);
            }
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
            if (content_) content_->OnMouseLeave();
            MouseLeave.Fire();
            RequestRepaint();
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
            if (vScrollBar_) vScrollBar_->UpdateAnimation(deltaTime);   // 滚动条自身动画（悬停/缩小）由父级转发
            if (hScrollBar_) hScrollBar_->UpdateAnimation(deltaTime);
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
            content_->UpdateAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            const float epsilon = 0.1f;
            bool scrollAnim = (fabs(targetScrollOffsetX_ - scrollOffsetX_) > epsilon) ||
                (fabs(targetScrollOffsetY_ - scrollOffsetY_) > epsilon);
            bool contentAnim = content_ ? content_->HasActiveAnimation() : false;
            bool barAnim = (vScrollBar_ && vScrollBar_->HasActiveAnimation()) ||
                           (hScrollBar_ && hScrollBar_->HasActiveAnimation());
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
        void SetSize(float size) { width_ = size; height_ = size; InvalidateLayout(); RequestRepaint(); }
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
            float box = (width_ > 0.0f ? width_ : DefaultSize);
            if (label_.empty()) return Size(box, box);
            auto fmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
            ComPtr<IDWriteTextLayout> layout;
            if (fmt) FontManager::Instance().GetFactory()->CreateTextLayout(label_.c_str(), (UINT32)label_.length(), fmt, 10000.0f, 100.0f, &layout);
            DWRITE_TEXT_METRICS tm{};
            if (layout) layout->GetMetrics(&tm);
            return Size(box + 6.0f + tm.width, max(box, tm.height));
        }
        void ArrangeOverride(const Rect& finalRect) override {
            float box = (width_ > 0.0f && height_ > 0.0f) ? (width_ < height_ ? width_ : height_) : DefaultSize;
            float w = label_.empty() ? box : finalRect.width;
            float h = max(box, finalRect.height);
            UIElement::ArrangeOverride(Rect(finalRect.x, finalRect.y, w, h));
            float by = finalRect.y + (h - box) / 2.0f;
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
        void UpdateAnimation(float dt) override { if (layout_) layout_->UpdateAnimation(dt); }
        bool HasActiveAnimation() const override { return layout_ ? layout_->HasActiveAnimation() : false; }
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
                hoverIndex_ = idx; closeHoverIndex_ = closeIdx; hoverOverflow_ = ov;
                RequestRepaint();
            }
        }
        void OnMouseLeave() override {
            pointerInStrip_ = false;
            if (hoverIndex_ != -1 || closeHoverIndex_ != -1 || hoverOverflow_ != 0 || hoverScrollThumb_) {
                hoverIndex_ = -1; closeHoverIndex_ = -1; hoverOverflow_ = 0; hoverScrollThumb_ = false; RequestRepaint();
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
                    RequestRepaint();
                }
            }
            else if (indicatorX_ != targetIndicatorX_ || indicatorW_ != targetIndicatorW_) {
                float t = clamp(indicatorSpeed_ * deltaTime, 0.0f, 1.0f);
                indicatorX_ += (targetIndicatorX_ - indicatorX_) * t;
                indicatorW_ += (targetIndicatorW_ - indicatorW_) * t;
                if (fabs(indicatorX_ - targetIndicatorX_) < 0.5f) indicatorX_ = targetIndicatorX_;
                if (fabs(indicatorW_ - targetIndicatorW_) < 0.5f) indicatorW_ = targetIndicatorW_;
                RequestRepaint();
            }
            float ht = (hoverIndex_ >= 0) ? 1.0f : 0.0f;
            if (hoverProgress_ != ht) {
                float s = clamp(hoverSpeed_ * deltaTime, 0.0f, 1.0f);
                hoverProgress_ += (ht - hoverProgress_) * s;
                if (fabs(hoverProgress_ - ht) < 0.01f) hoverProgress_ = ht;
                RequestRepaint();
            }
            // 页签条平滑滚动（点滚动条 / 按钮 / 滚轮）
            {
                float mx = max(0.0f, stripTotalWidth_ - arrangedRect_.width);
                stripScrollTarget_ = clamp(stripScrollTarget_, 0.0f, mx);
                if (fabs(stripScroll_ - stripScrollTarget_) > 0.5f) {
                    stripScroll_ += (stripScrollTarget_ - stripScroll_) * min(1.0f, scrollAnimSpeed_ * deltaTime);
                    if (fabs(stripScroll_ - stripScrollTarget_) < 0.5f) stripScroll_ = stripScrollTarget_;
                    stripDirty_ = true; InvalidateLayout(); RequestRepaint();
                }
            }
            // 页签平滑移动（关闭/增删时后续页签滑过来）
            for (int i = 0; i < (int)tabs_.size() && i < (int)tabTargetX_.size(); ++i) {
                float tx = tabTargetX_[i];
                if (tabs_[i].x != tx) {
                    tabs_[i].x += (tx - tabs_[i].x) * min(1.0f, tabMoveSpeed_ * deltaTime);
                    if (fabs(tabs_[i].x - tx) < 0.5f) tabs_[i].x = tx;
                    RequestRepaint();
                }
            }
            if (hBar_) hBar_->UpdateAnimation(deltaTime);
            ArrangeTabLabels();   // 页签位置在动画中变化；标签布局放更新阶段，不放在 Draw
            if (contentHost_) contentHost_->UpdateAnimation(deltaTime);
        }
        bool HasActiveAnimation() const override {
            if (fabs(indicatorX_ - targetIndicatorX_) > 0.1f || fabs(indicatorW_ - targetIndicatorW_) > 0.1f) return true;
            if (hoverProgress_ > 0.001f && hoverProgress_ < 0.999f) return true;
            if (fabs(stripScroll_ - stripScrollTarget_) > 0.5f) return true;
            for (int i = 0; i < (int)tabs_.size() && i < (int)tabTargetX_.size(); ++i)
                if (fabs(tabs_[i].x - tabTargetX_[i]) > 0.5f) return true;
            if (contentHost_) return contentHost_->HasActiveAnimation();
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
            if (indeterminate_) return true;
            return fabs(displayValue_ - value_) > 0.001f;
        }
        void ReleaseDeviceResources() override {
            brush_.Reset(); solidBrush_.Reset(); trackBrush_.Reset();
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
        static void DrawArc(ID2D1RenderTarget* rt, float cx, float cy, float r, float startDeg, float sweepDeg,
            float thickness, ID2D1Brush* brush, ID2D1StrokeStyle* ss) {
            sweepDeg = clamp(sweepDeg, -359.9f, 359.9f);
            if (fabs(sweepDeg) < 0.05f) return;
            const float kPi = 3.14159265358979f;
            float a0 = startDeg * kPi / 180.0f;
            float a1 = (startDeg + sweepDeg) * kPi / 180.0f;
            D2D1_POINT_2F p0 = D2D1::Point2F(cx + r * cosf(a0), cy + r * sinf(a0));
            D2D1_POINT_2F p1 = D2D1::Point2F(cx + r * cosf(a1), cy + r * sinf(a1));
            ComPtr<ID2D1Factory> f; rt->GetFactory(&f);
            if (!f) return;
            ComPtr<ID2D1PathGeometry> path;
            if (FAILED(f->CreatePathGeometry(&path)) || !path) return;
            ComPtr<ID2D1GeometrySink> sink;
            if (FAILED(path->Open(&sink)) || !sink) return;
            sink->BeginFigure(p0, D2D1_FIGURE_BEGIN_HOLLOW);
            D2D1_ARC_SEGMENT arc;
            arc.point = p1;
            arc.size = D2D1::SizeF(r, r);
            arc.rotationAngle = 0.0f;
            arc.sweepDirection = (sweepDeg >= 0.0f) ? D2D1_SWEEP_DIRECTION_CLOCKWISE : D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE;
            arc.arcSize = (fabs(sweepDeg) > 180.0f) ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL;
            sink->AddArc(arc);
            sink->EndFigure(D2D1_FIGURE_END_OPEN);
            sink->Close();
            rt->DrawGeometry(path.Get(), brush, thickness, ss);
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
            if (clearBtn_) clearBtn_->UpdateAnimation(dt);
            if (upBtn_) upBtn_->UpdateAnimation(dt);
            if (downBtn_) downBtn_->UpdateAnimation(dt);
            if (text_) text_->UpdateAnimation(dt);
        }
        bool HasActiveAnimation() const override {
            if ((clearBtn_ && clearBtn_->HasActiveAnimation()) || (upBtn_ && upBtn_->HasActiveAnimation()) ||
                (downBtn_ && downBtn_->HasActiveAnimation())) return true;
            return text_ ? text_->HasActiveAnimation() : false;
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
            StyleState state = UIElement::GetStyleState();
            if (hovered_ || collapseHint_ != 0) state |= StyleState::Hover;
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
                if (first_) first_->UpdateAnimation(dt);
                if (second_) second_->UpdateAnimation(dt);
                if (HasActiveAnimation()) RequestRepaint();
                return;
            }
            if (first_) first_->UpdateAnimation(dt);
            if (second_) second_->UpdateAnimation(dt);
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
            return (first_ && first_->HasActiveAnimation()) || (second_ && second_->HasActiveAnimation());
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
        void OnMouseMove(float x, float y) override {
            lastX_ = x; lastY_ = y;
            if (switching_) return;
            if (dragging_) { UpdateDrag(x, y); return; }
            if (collapseActive()) { hovered_ = false; return; }   // 折叠期间只有小按钮要悬停
            Rect hit(splitterRect_.x - 3.0f, splitterRect_.y - 3.0f, splitterRect_.width + 6.0f, splitterRect_.height + 6.0f);
            bool h = hit.Contains(x, y);
            if (h != hovered_) { hovered_ = h; RequestRepaint(); }
        }
        void OnMouseLeave() override { if (hovered_) { hovered_ = false; RequestRepaint(); } }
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
            if (h != hoverExpand_) { hoverExpand_ = h; RequestRepaint(); }
        }
        void OverlayMouseLeave() { if (hoverExpand_) { hoverExpand_ = false; RequestRepaint(); } }
        void OverlayMouseDown(float x, float y) {
            if (OverlayWantsMouse(x, y)) {
                hoverExpand_ = false;
                Expand();            // 该侧尺寸从 0 带缓动地回到最小极限值
            }
        }
        void StartCollapseAnim() { collapseFrom_ = collapseProg_; collapseT_ = 0.0f; InvalidateLayout(); RequestRepaint(); }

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
            void UpdateAnimation(float dt) override { if (content_) content_->UpdateAnimation(dt); }
            bool HasActiveAnimation() const override { return content_ && content_->HasActiveAnimation(); }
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
            if (content_) content_->UpdateAnimation(dt);
            if (panelHost_) panelHost_->UpdateAnimation(dt);
        }
        bool HasActiveAnimation() const override {
            return UIElement::HasActiveAnimation() ||
                (content_ && content_->HasActiveAnimation()) ||
                (panelHost_ && panelHost_->HasActiveAnimation());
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

        // ---------- 文本 ----------
        std::wstring ToPlainText() const { return text_; }
        std::wstring GetText() const { return text_; }
        void SetPlainText(const std::wstring& t) {
            text_ = Normalize(t);
            ClampCursor();
            RebuildLines(); InvalidateMetrics(); InvalidateLayout();
            ClearUndoHistory();
            TextChanged(text_); SelectionChanged(); NotifyCursor();
            RequestRepaint();
        }
        void SetText(const std::wstring& t) { SetPlainText(t); }
        void Clear() { SetPlainText(L""); }
        void AppendPlainText(const std::wstring& t) {
            if (t.empty()) return;
            int n = (int)text_.size();
            std::wstring add = Normalize(t);
            bool needNl = !text_.empty() && text_.back() != L'\n';
            InsertAt(n, (needNl ? L"\n" : L"") + add);
        }
        void InsertPlainText(const std::wstring& t) { if (!readOnly_) InsertAt(cursorPos_, Normalize(t)); }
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
        void SetTabSize(int spaces) { tabSize_ = (spaces < 1 ? 1 : (spaces > 16 ? 16 : spaces)); RequestRepaint(); }
        int GetTabSize() const { return tabSize_; }
        void SetInsertSpaces(bool on) { insertSpaces_ = on; }
        void SetBaseFont(const FontSpec& f) { baseFont_ = f; spaceW_ = 0; lineSpacingH_ = 0; InvalidateMetrics(); InvalidateLayout(); RequestRepaint(); }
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
        void SetCursorBlinkInterval(float s) { blinkInterval_ = s; }

        // ---------- 操作 ----------
        void Undo() {
            if (undoIndex_ <= 0) return;
            --undoIndex_;
            ApplySnapshot(undoStack_[undoIndex_]);
        }
        void Redo() {
            if (undoIndex_ + 1 >= (int)undoStack_.size()) return;
            ++undoIndex_;
            ApplySnapshot(undoStack_[undoIndex_]);
        }
        void ClearUndoHistory() { undoStack_.clear(); undoStack_.push_back(Snapshot()); undoIndex_ = 0; }
        void Copy() { std::wstring s = GetSelectedText(); if (s.empty()) return; SetClipboard(s); }
        void Cut() { if (readOnly_) return; std::wstring s = GetSelectedText(); if (s.empty()) return; SetClipboard(s); DeleteSelection(); }
        void Paste() {
            if (readOnly_) return;
            std::wstring s = GetClipboard();
            if (s.empty()) return;
            EraseSelectionNoCommit();
            InsertAt(cursorPos_, Normalize(s));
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
            // 估计滚动条可见性 → 据此算换行宽度并重建度量（吃满布局对 wrap 有影响）
            vBarVisible_ = (contentH_ > finalRect.height - 4.0f);
            hBarVisible_ = (wrapMode_ == WrapMode::NoWrap) && (contentW_ > finalRect.width - (vBarVisible_ ? barW_ : 0.0f) - GutterWidth() - 8.0f);
            float newWrapW = max(8.0f, finalRect.width - (vBarVisible_ ? barW_ : 0.0f) - GutterWidth() - 8.0f);
            if (fabs(newWrapW - wrapWidth_) > 0.01f) {   // 尺寸变化 → 换行宽度变了 → 每行布局必须重建，否则换行不更新
                wrapWidth_ = newWrapW;
                for (auto& e : lineCache_) { e.layout.Reset(); e.height = 0; e.width = 0; }
            }
            InvalidateMetrics();
            EnsureMetrics();
            SyncBars(finalRect);
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;
            EnsureMetrics();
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
                int l0 = LineOfPos(selStart_), l1 = LineOfPos(selEnd_);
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
            int first = 0; while (first < LineCount() && lineY_[first + 1] < scrollY_) ++first;
            for (int l = first; l < LineCount(); ++l) {
                float ly = originY + lineY_[l];
                if (ly > box.top + ViewH() + 2) break;
                IDWriteTextLayout* lay = BuildLine(l); if (!lay) continue;
                LineEntry& e = lineCache_[l];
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
                float lh = (l < (int)lineCache_.size() && lineCache_[l].rowH > 0 ? lineCache_[l].rowH : LineH());   // 单视觉行高，别用整段高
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
                float lh = (l < (int)lineCache_.size() && lineCache_[l].rowH > 0 ? lineCache_[l].rowH : LineH());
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
                    for (int l = first; l < LineCount(); ++l) {
                        float ly = originY + lineY_[l];
                        if (ly > box.top + ViewH() + 2) break;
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
                                    text_ = t;
                                    cursorPos_ = dst + (int)moved.size();
                                    selAnchor_ = dst; selStart_ = dst; selEnd_ = dst + (int)moved.size();
                                    CommitAndNotify();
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
        void OnFocus() override { focused_ = true; showCursor_ = true; blinkTime_ = 0; EnsureVisible_ = true; RequestRepaint(); }
        void OnBlur() override { focused_ = false; showCursor_ = false; pendingHighSurrogate_ = 0; if (hasComposition_) { hasComposition_ = false; compositionText_.clear(); } RequestRepaint(); }
        void UpdateAnimation(float dt) override {
            if (focused_ && blinkInterval_ > 0) {
                blinkTime_ += dt;
                if (blinkTime_ >= blinkInterval_) { blinkTime_ = 0; showCursor_ = !showCursor_; RequestRepaint(); }   // 切换后必须重绘
            }
            else if (!dropCaret_) { if (showCursor_) RequestRepaint(); showCursor_ = false; blinkTime_ = 0; }
            if (EnsureVisible_) { EnsureVisible_ = false; DoEnsureVisible(); }
            if (dragging_) ScrollForDrag();
            if (vBar_) vBar_->UpdateAnimation(dt);
            if (hBar_) hBar_->UpdateAnimation(dt);
            if (fabs(scrollY_ - targetScrollY_) > 0.3f) { scrollY_ += (targetScrollY_ - scrollY_) * min(1.0f, dt * 14.0f); RequestRepaint(); } else scrollY_ = targetScrollY_;
            if (fabs(scrollX_ - targetScrollX_) > 0.3f) { scrollX_ += (targetScrollX_ - scrollX_) * min(1.0f, dt * 14.0f); RequestRepaint(); } else scrollX_ = targetScrollX_;
        }
        bool HasActiveAnimation() const override {
            return (focused_ && blinkInterval_ > 0)
                || fabs(scrollY_ - targetScrollY_) > 0.3f || fabs(scrollX_ - targetScrollX_) > 0.3f
                || (vBar_ && vBar_->HasActiveAnimation()) || (hBar_ && hBar_->HasActiveAnimation());
        }
        void ReleaseDeviceResources() override {
            bgBrush_.Reset(); gutterBrush_.Reset(); selectionBrush_.Reset(); curLineBrush_.Reset();
            textBrush_.Reset(); gutterTextBrush_.Reset(); cursorBrush_.Reset(); borderBrush_.Reset(); newlineBrush_.Reset();
            brushCache_.clear();
            lineCache_.clear();
            metricsDirty_ = true;   // 布局已清 → 下次必须重建，否则 lineCache_[l] 越界/行高 0
            if (vBar_) vBar_->ReleaseDeviceResources();
            if (hBar_) hBar_->ReleaseDeviceResources();
            UIElement::ReleaseDeviceResources();
        }
        void OnFontChanged() override { spaceW_ = 0; lineSpacingH_ = 0; InvalidateMetrics(); InvalidateLayout(); }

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
            case VK_BACK: if (!readOnly_) { if (HasSelection()) DeleteSelection(); else if (cursorPos_ > 0) { int n = 1; if (cursorPos_ >= 2 && detail::IsLowSurrogate(text_[cursorPos_ - 1]) && detail::IsHighSurrogate(text_[cursorPos_ - 2])) n = 2; text_.erase(cursorPos_ - n, n); cursorPos_ -= n; AfterEdit(); } } return;
            case VK_DELETE: if (!readOnly_) { if (HasSelection()) DeleteSelection(); else if (cursorPos_ < (int)text_.size()) { int n = 1; if (cursorPos_ + 1 < (int)text_.size() && detail::IsHighSurrogate(text_[cursorPos_]) && detail::IsLowSurrogate(text_[cursorPos_ + 1])) n = 2; text_.erase(cursorPos_, n); AfterEdit(); } } return;
            case VK_RETURN: if (!readOnly_) { EraseSelectionNoCommit(); InsertAt(cursorPos_, L"\n"); } return;
            case VK_TAB: if (!readOnly_) { EraseSelectionNoCommit(); InsertAt(cursorPos_, TabString()); } return;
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
            EraseSelectionNoCommit();
            InsertAt(cursorPos_, add);
        }
        void SetCompositionText(const std::wstring& text, bool has, int cursorPos = -1) override {
            compositionText_ = text; hasComposition_ = has; if (cursorPos >= 0) compositionCursorPos_ = cursorPos;
            ResetBlink();   // IME 内左右移动也要强制显示并重置闪烁
            RequestRepaint();
        }

    private:
        // ---- 行索引 ----
        void RebuildLines() {
            lineOffsets_.clear(); lineOffsets_.push_back(0);
            for (size_t i = 0; i < text_.size(); ++i) if (text_[i] == L'\n') lineOffsets_.push_back((int)i + 1);
            lineCache_.clear(); lineCache_.resize(lineOffsets_.size());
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
        static std::wstring Normalize(const std::wstring& s) { std::wstring r; r.reserve(s.size()); for (wchar_t c : s) { if (c == L'\r') continue; r.push_back(c); } return r; }
        static int Clamp(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
        static bool IsWordChar(wchar_t c) { return (c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || c == L'_' || c >= 128; }
        static wchar_t LowerW(wchar_t c) { return (c >= L'A' && c <= L'Z') ? (wchar_t)(c - L'A' + L'a') : c; }
        void ClampCursor() {
            int n = (int)text_.size();
            cursorPos_ = Clamp(cursorPos_, 0, n); selStart_ = Clamp(selStart_, 0, n);
            selEnd_ = Clamp(selEnd_, 0, n); selAnchor_ = Clamp(selAnchor_, 0, n);
        }
        void ResetBlink() { showCursor_ = true; blinkTime_ = 0.0f; }
        std::wstring TabString() const { return insertSpaces_ ? std::wstring(tabSize_, L' ') : std::wstring(1, L'\t'); }

        // ---- 度量 / 布局 ----
        struct LineEntry { ComPtr<IDWriteTextLayout> layout; float height = 0, width = 0, rowH = 0; std::vector<int> runOff; std::vector<uint32_t> runColors; };
        float EmptyH() {
            if (emptyH_ > 0) return emptyH_;
            IDWriteFactory* f = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(baseFont_);
            if (f && fmt) { ComPtr<IDWriteTextLayout> lay; if (SUCCEEDED(f->CreateTextLayout(L"Ag", 2, fmt, 1e5f, 1e5f, &lay)) && lay) { DWRITE_TEXT_METRICS m{}; lay->GetMetrics(&m); emptyH_ = m.height; } }
            if (emptyH_ <= 0) emptyH_ = baseFont_.size * 1.35f;
            return emptyH_;
        }
        void InvalidateMetrics() { metricsDirty_ = true; }
        void ClearLineLayouts() { for (auto& e : lineCache_) { e.layout.Reset(); e.height = 0; e.width = 0; e.rowH = 0; } }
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
            LineEntry& e = lineCache_[l];
            if (e.layout) return e.layout.Get();
            IDWriteFactory* f = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(baseFont_);
            if (!f || !fmt) return nullptr;
            std::wstring t = LineText(l);
            float maxW = (wrapMode_ == WrapMode::WidgetWidth) ? max(8.0f, wrapWidth_) : 1.0e6f;
            ComPtr<IDWriteTextLayout> lay;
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
            float lh = LineH();
            int off = 0; e.runOff.clear(); e.runColors.clear(); e.runOff.push_back(0);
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
            return e.layout.Get();
        }
        void EnsureMetrics() {
            if (lineCache_.size() != lineOffsets_.size()) metricsDirty_ = true;   // 尺寸不同步 → 强制重建
            if (!metricsDirty_) return;
            metricsDirty_ = false;
            if (lineCache_.size() != lineOffsets_.size()) lineCache_.resize(lineOffsets_.size());
            int n = LineCount();
            lineY_.assign(n + 1, 0.0f); lineH_.assign(n, 0.0f);
            float y = 0, maxW = 0;
            for (int l = 0; l < n; ++l) { lineY_[l] = y; BuildLine(l); float h = lineCache_[l].height; lineH_[l] = h; y += h; if (lineCache_[l].width > maxW) maxW = lineCache_[l].width; }
            lineY_[n] = y; contentH_ = y; contentW_ = maxW;
            ClampScroll();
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
            float x = ContentLeft() - scrollX_, y = LineTop(l), h = (l < (int)lineCache_.size() && lineCache_[l].rowH > 0 ? lineCache_[l].rowH : LineH());
            if (lay) { float px = 0, py = 0; DWRITE_HIT_TEST_METRICS hm{}; if (SUCCEEDED(lay->HitTestTextPosition((UINT32)col, false, &px, &py, &hm))) { x += px; y += py; } }
            return Rect(x, y, 1.0f, h);   // 纯 pos 处
        }
        Rect CaretRect() { return CaretRectAt(cursorPos_); }
        // ---- 编辑 ----
        // 统一“提交”：入撤销栈（此时栈顶=当前态 → Undo 回上一态、Redo 可重做，含选区/光标）、发信号。
        void CommitAndNotify() {
            int n = (int)text_.size();
            cursorPos_ = Clamp(cursorPos_, 0, n);
            selStart_ = Clamp(selStart_, 0, n); selEnd_ = Clamp(selEnd_, 0, n); selAnchor_ = Clamp(selAnchor_, 0, n);
            RebuildLines(); InvalidateMetrics(); InvalidateLayout();
            if (undoIndex_ + 1 < (int)undoStack_.size()) undoStack_.resize(undoIndex_ + 1);   // 新编辑截断重做分支
            undoStack_.push_back(Snapshot());
            if (undoStack_.size() > 200) undoStack_.erase(undoStack_.begin());
            undoIndex_ = (int)undoStack_.size() - 1;
            ResetBlink(); TextChanged(text_); SelectionChanged(); NotifyCursor(); EnsureVisible_ = true; RequestRepaint();
        }
        // 删除当前选区但不提交（把“替换选区 + 输入”合并成一步撤销）
        void EraseSelectionNoCommit() {
            if (selStart_ == selEnd_) return;
            text_.erase(selStart_, selEnd_ - selStart_);
            cursorPos_ = selStart_; selEnd_ = selAnchor_ = selStart_;
        }
        void InsertAt(int pos, const std::wstring& s) {
            text_.insert(pos, s);
            cursorPos_ = pos + (int)s.size();
            selStart_ = selEnd_ = cursorPos_; selAnchor_ = cursorPos_;
            CommitAndNotify();
        }
        void DeleteSelection() {
            if (selStart_ == selEnd_) return;
            EraseSelectionNoCommit();
            CommitAndNotify();
        }
        void AfterEdit() { selStart_ = selEnd_ = cursorPos_; selAnchor_ = cursorPos_; CommitAndNotify(); }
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
        // ---- undo ----
        struct Snap { std::wstring text; int cursor, a, b, anchor; };
        Snap Snapshot() const { return { text_, cursorPos_, selStart_, selEnd_, selAnchor_ }; }
        void PushUndo() {
            if (undoIndex_ + 1 < (int)undoStack_.size()) undoStack_.resize(undoIndex_ + 1);
            undoStack_.push_back(Snapshot());
            if (undoStack_.size() > 200) { undoStack_.erase(undoStack_.begin()); }
            undoIndex_ = (int)undoStack_.size() - 1;
        }
        void ApplySnapshot(const Snap& s) {
            text_ = s.text; cursorPos_ = s.cursor; selStart_ = s.a; selEnd_ = s.b; selAnchor_ = s.anchor;
            RebuildLines(); InvalidateMetrics(); InvalidateLayout();
            ResetBlink(); TextChanged(text_); SelectionChanged(); NotifyCursor(); EnsureVisible_ = true; RequestRepaint();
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
        std::vector<LineEntry> lineCache_;
        std::vector<float> lineY_, lineH_;
        float contentH_ = 0, contentW_ = 0, wrapWidth_ = 0, emptyH_ = 0, spaceW_ = 0;
        bool metricsDirty_ = true, linesDirty_ = false;
        int cursorPos_ = 0, selStart_ = 0, selEnd_ = 0, selAnchor_ = 0;
        bool readOnly_ = false, focused_ = false, showCursor_ = false, hovered_ = false, dragging_ = false;
        wchar_t pendingHighSurrogate_ = 0;   // 代理对高代理暂存（等低代理凑成完整 emoji）
        bool showNewlines_ = false;
        float dragX_ = 0, dragY_ = 0;
        float blinkTime_ = 0, blinkInterval_ = 0.5f;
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
        std::vector<Snap> undoStack_; int undoIndex_ = -1;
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
        void OnMouseMove(float x, float y) override { int i = IndexAt(y); if (i != hover_) { hover_ = i; RequestRepaint(); } }
        void OnMouseLeave() override { if (hover_ != -1) { hover_ = -1; RequestRepaint(); } }
        void OnMouseDown(float x, float y) override { int i = IndexAt(y); if (i >= 0) { if (rows_[i].onClick) rows_[i].onClick(); RowClicked(i); } }
        void ReleaseDeviceResources() override { hoverB_.Reset(); dB_.Reset(); iB_.Reset(); tB_.Reset(); sB_.Reset(); UIElement::ReleaseDeviceResources(); }
    private:
        int IndexAt(float y) const {
            if (rows_.empty() || !arrangedRect_.Contains(arrangedRect_.x, y)) return -1;
            int i = (int)((y - arrangedRect_.y) / RowHeight);
            return (i >= 0 && i < (int)rows_.size()) ? i : -1;
        }
        std::vector<SettingsRowData> rows_;
        int hover_ = -1;
        ComPtr<ID2D1SolidColorBrush> hoverB_, dB_, iB_, tB_, sB_;
    };

    // ===================== 顶部菜单栏（VS 风格：点击条目弹 Menu；打开时移到别的条目即切换）=====================
    class MenuBar : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"MenuBar"; }
        inline static float DefaultHeight = 30.0f;
        inline static FontSpec DefaultFont = []() { FontSpec s; s.size = 13.0f; return s; }();
        inline static Color DefaultTextColor = Color::FromArgb(255, 32, 32, 32);
        inline static Color DefaultHoverBg = Color::FromArgb(28, 0, 0, 0);
        inline static Color DefaultOpenBg = Color::FromArgb(46, 0, 0, 0);
        static void SetDefaultColors(Color text, Color hoverBg, Color openBg) { DefaultTextColor = text; DefaultHoverBg = hoverBg; DefaultOpenBg = openBg; }
        MenuBar() { height_ = DefaultHeight; }
        ~MenuBar() { for (auto& e : entries_) if (e.menu) e.menu->onClosed = nullptr; }   // 防悬垂回调

        void SetFont(const FontSpec& f) { font_ = f; InvalidateLayout(); RequestRepaint(); }
        FontSpec GetFont() const { return font_; }
        void SetTextColor(Color c) {
            MarkUserColor(); textColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, c);
            RequestRepaint();
        }
        void SetHoverColor(Color c) {
            MarkUserColor(); hoverBg_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::RowHoverFill, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetOpenColor(Color c) {
            MarkUserColor(); openBg_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::RowSelectedFill, StyleFill::Solid(c));
            RequestRepaint();
        }
        void SetBackgroundColor(Color c) {
            MarkUserColor(); bgColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(c));
            RequestRepaint();
        }

        // 添加一个顶级菜单；menu 为空则自动建一个。返回索引。
        int AddMenu(const std::wstring& title, std::shared_ptr<Menu> menu = nullptr) {
            Entry e; e.title = title; e.menu = menu ? menu : std::make_shared<Menu>();
            entries_.push_back(e); InvalidateLayout(); RequestRepaint();
            return (int)entries_.size() - 1;
        }
        std::shared_ptr<Menu> GetMenu(int i) const { return (i >= 0 && i < (int)entries_.size()) ? entries_[i].menu : nullptr; }
        int MenuCount() const { return (int)entries_.size(); }
        void CloseMenu() { if (openIndex_ != -1 || hoverIndex_ != -1) { openIndex_ = -1; hoverIndex_ = -1; RequestRepaint(); } }
        int OpenIndex() const { return openIndex_; }

        Size MeasureOverride(const Size& avail) override {
            float w = (width_ > 0.0f) ? width_ : ((avail.width != FLT_MAX && avail.width > 0.0f) ? avail.width : 0.0f);
            return Size(w, height_);
        }
        void ArrangeOverride(const Rect& r) override { UIElement::ArrangeOverride(r); UpdateEntryRects(); }
        void Draw(ID2D1RenderTarget* rt) override {
            const Rect& r = arrangedRect_;
            if (r.width <= 0 || r.height <= 0) return;
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::None();
            defaults.values[StyleTokens::TextColor] = textColor_;
            defaults.values[StyleTokens::RowHoverFill] = StyleFill::Solid(hoverBg_);
            defaults.values[StyleTokens::RowSelectedFill] = StyleFill::Solid(openBg_);
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            PaintStyleFill(rt, r, StyleCorners(0.0f),
                style.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(bgColor_)),
                style.GetFloat(StyleTokens::Opacity, 1.0f));
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(font_);
            if (!fmt) return;
            const Color effectiveText = style.GetColor(StyleTokens::TextColor, textColor_);
            if (!textBrush_) rt->CreateSolidColorBrush(effectiveText.ToD2D(), textBrush_.GetAddressOf()); else textBrush_->SetColor(effectiveText.ToD2D());
            for (size_t i = 0; i < entries_.size(); ++i) {
                const Entry& e = entries_[i];
                float x = r.x + e.x;
                bool pressed = ((int)i == openIndex_);                 // 菜单打开期间保持“按下”
                bool hovered = ((int)i == hoverIndex_) && !pressed;    // 按下优先，避免叠加
                if (pressed || hovered) {
                    const StyleState entryState = pressed
                        ? (StyleState::Pressed | StyleState::Expanded)
                        : StyleState::Hover;
                    StyleSnapshot entryStyle = ResolveElementStyle(
                        this, L"header.item", entryState, defaults, (int)i, -1);
                    PaintStyleFill(rt,
                        Rect(x + 1, r.y + 3, max(0.0f, e.w - 2.0f), max(0.0f, r.height - 6.0f)),
                        entryStyle.GetCorners(StyleTokens::CornerRadius,
                            StyleCorners(4.0f)),
                        entryStyle.GetFill(pressed
                            ? StyleTokens::RowSelectedFill
                            : StyleTokens::RowHoverFill,
                            StyleFill::Solid(pressed ? openBg_ : hoverBg_)),
                        entryStyle.GetFloat(StyleTokens::Opacity, 1.0f));
                }
                DrawTextWithEllipsis(rt, e.title, D2D1::RectF(x + 8, r.y, x + e.w - 8, r.y + r.height), effectiveText.ToD2D(), font_, textBrush_, fmt, true, TextHAlign::Center);
            }
        }
        void UpdateAnimation(float) override {   // 菜单被关掉后（g_activeMenu 清空）复位“按下”
            if (openIndex_ >= 0 && detail::g_activeMenu == nullptr) {
                openIndex_ = -1;
                if (hoverIndex_ >= 0) hoverIndex_ = -1;
                RequestRepaint();
            }
        }
        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            return (EntryAt(x) >= 0) ? this : nullptr;   // 只在条目上捕获；空白处放行 → 标题栏可拖动
        }
        void OnMouseMove(float x, float) override {
            int idx = EntryAt(x);
            if (idx != hoverIndex_) { hoverIndex_ = idx; RequestRepaint(); }   // 仅悬停高亮，不自动展开
        }
        void OnMouseLeave() override { if (hoverIndex_ != -1) { hoverIndex_ = -1; RequestRepaint(); } }
        void OnMouseDown(float x, float) override {
            int idx = EntryAt(x); if (idx < 0) return;
            if (openIndex_ == idx) { openIndex_ = -1; RequestRepaint(); detail::CloseAllOpenMenus(); }   // 再点同一项 → 收起
            else OpenIndex(idx);
        }
        void ReleaseDeviceResources() override { bgBrush_.Reset(); textBrush_.Reset(); UIElement::ReleaseDeviceResources(); }

    private:
        struct Entry { std::wstring title; std::shared_ptr<Menu> menu; float x = 0, w = 0; };
        int EntryAt(float x) {
            float lx = x - arrangedRect_.x;
            for (size_t i = 0; i < entries_.size(); ++i) if (lx >= entries_[i].x && lx < entries_[i].x + entries_[i].w) return (int)i;
            return -1;
        }
        float TextW(const std::wstring& s) {
            IDWriteFactory* f = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(font_);
            if (f && fmt && !s.empty()) { ComPtr<IDWriteTextLayout> lay; if (SUCCEEDED(f->CreateTextLayout(s.c_str(), (UINT32)s.size(), fmt, 1e5f, 1e5f, &lay)) && lay) { DWRITE_TEXT_METRICS m{}; lay->GetMetrics(&m); return m.width; } }
            return 40.0f;
        }
        void UpdateEntryRects() {
            float cx = 0.0f;
            for (auto& e : entries_) { e.x = cx; e.w = ceilf(TextW(e.title)) + 18.0f; cx += e.w; }
        }
        void OpenIndex(int idx) {
            hoverIndex_ = idx;
            Window* w = GetWindow(); if (!w || !w->GetHwnd()) { openIndex_ = -1; RequestRepaint(); return; }
            auto& e = entries_[idx]; if (!e.menu) { openIndex_ = -1; RequestRepaint(); return; }
            e.menu->onClosed = [this, idx]() {
                if (openIndex_ == idx) {
                    openIndex_ = -1;
                    if (hoverIndex_ == idx) hoverIndex_ = -1;
                    RequestRepaint();
                }
            };   // 关闭 → 复位“按下”
            POINT origin{ 0, 0 }; ::ClientToScreen(w->GetHwnd(), &origin);
            float scale = w->GetDpiScale() / 96.0f;   // DIP → 物理像素
            int sx = origin.x + (int)lround((arrangedRect_.x + e.x) * scale);
            int sy = origin.y + (int)lround((arrangedRect_.y + arrangedRect_.height) * scale);
            openIndex_ = idx;   // 打开成功后才标记“按下”
            e.menu->ShowAt(sx, sy);   // ShowAt 会先关掉上一个菜单 → 切换生效
            if (detail::g_activeMenu == nullptr) openIndex_ = -1;   // 打开失败 → 不留按下态
            RequestRepaint();
        }
        std::vector<Entry> entries_;
        FontSpec font_ = DefaultFont;
        Color textColor_ = DefaultTextColor, hoverBg_ = DefaultHoverBg, openBg_ = DefaultOpenBg, bgColor_ = Color::FromArgb(0, 0, 0, 0);
        int hoverIndex_ = -1, openIndex_ = -1;
        ComPtr<ID2D1SolidColorBrush> bgBrush_, textBrush_;
    };

    // ===================== 底部状态栏（左右两侧面板：可选图标 + 文本）=====================
    class StatusBar : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"StatusBar"; }
        inline static float DefaultHeight = 26.0f;
        inline static FontSpec DefaultFont = []() { FontSpec s; s.size = 12.0f; return s; }();
        inline static Color DefaultBg = Color::FromArgb(255, 245, 245, 245);
        inline static Color DefaultBorder = Color::FromArgb(255, 222, 222, 222);
        inline static Color DefaultTextColor = Color::FromArgb(255, 70, 70, 70);
        static void SetDefaultColors(Color bg, Color border, Color text) { DefaultBg = bg; DefaultBorder = border; DefaultTextColor = text; }
        StatusBar() { height_ = DefaultHeight; }

        void SetFont(const FontSpec& f) { font_ = f; InvalidateLayout(); RequestRepaint(); }
        void SetColors(Color bg, Color border, Color text) {
            MarkUserColor(); bgColor_ = bg; borderColor_ = border; textColor_ = text;
            if (!ThemeManager::IsApplying()) {
                SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(bg));
                SetStyleValue(StyleTokens::GridLineColor, border);
                SetStyleValue(StyleTokens::TextColor, text);
            }
            RequestRepaint();
        }
        void SetBackgroundColor(Color c) {
            MarkUserColor(); bgColor_ = c;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(c));
            RequestRepaint();
        }
        int AddPanel(const std::wstring& text, bool rightAlign = false) { Panel p; p.text = text; p.right = rightAlign; panels_.push_back(p); RequestRepaint(); return (int)panels_.size() - 1; }
        int AddPanel(Icon icon, const std::wstring& text, bool rightAlign = false) { Panel p; p.icon = icon; p.text = text; p.right = rightAlign; panels_.push_back(p); RequestRepaint(); return (int)panels_.size() - 1; }
        int PanelCount() const { return (int)panels_.size(); }
        void SetPanelText(int i, const std::wstring& text) { if (i >= 0 && i < (int)panels_.size()) { panels_[i].text = text; RequestRepaint(); } }
        void SetPanelIcon(int i, Icon ic) { if (i >= 0 && i < (int)panels_.size()) { panels_[i].icon = ic; RequestRepaint(); } }

        Size MeasureOverride(const Size& avail) override {
            float w = (width_ > 0.0f) ? width_ : ((avail.width != FLT_MAX && avail.width > 0.0f) ? avail.width : 0.0f);
            return Size(w, height_);
        }
        void Draw(ID2D1RenderTarget* rt) override {
            const Rect& r = arrangedRect_;
            if (r.width <= 0 || r.height <= 0) return;
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(bgColor_);
            defaults.values[StyleTokens::GridLineColor] = borderColor_;
            defaults.values[StyleTokens::TextColor] = textColor_;
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            PaintStyleFill(rt, r, StyleCorners(0.0f),
                style.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(bgColor_)),
                style.GetFloat(StyleTokens::Opacity, 1.0f));
            const Color border = style.GetColor(StyleTokens::GridLineColor, borderColor_);
            if (border.a > 0.0f) {
                if (!borderBrush_) rt->CreateSolidColorBrush(border.ToD2D(), borderBrush_.GetAddressOf());
                else borderBrush_->SetColor(border.ToD2D());
                if (borderBrush_) rt->FillRectangle(D2D1::RectF(r.x, r.y, r.x + r.width, r.y + 1.0f), borderBrush_.Get());
            }
            const Color effectiveText = style.GetColor(StyleTokens::TextColor, textColor_);
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(font_);
            if (!textBrush_) rt->CreateSolidColorBrush(effectiveText.ToD2D(), textBrush_.GetAddressOf()); else textBrush_->SetColor(effectiveText.ToD2D());
            float leftX = r.x + 10.0f, rightX = r.x + r.width - 10.0f;
            FontSpec fi; fi.familyName = IconFontFamily(); fi.size = font_.size;
            for (auto& p : panels_) {
                float tw = PanelTextW(p.text);
                float iw = (p.icon != Icon::None) ? (font_.size + 6.0f) : 0.0f;
                if (!p.right) {
                    if (p.icon != Icon::None) { DrawTextWithEllipsis(rt, IconGlyph(p.icon), D2D1::RectF(leftX, r.y, leftX + iw, r.y + r.height), effectiveText.ToD2D(), fi, textBrush_, nullptr, true, TextHAlign::Left); leftX += iw; }
                    if (fmt) DrawTextWithEllipsis(rt, p.text, D2D1::RectF(leftX, r.y, leftX + tw + 2, r.y + r.height), effectiveText.ToD2D(), font_, textBrush_, fmt, true, TextHAlign::Left);
                    leftX += tw + 18.0f;
                } else {
                    rightX -= tw;
                    if (fmt) DrawTextWithEllipsis(rt, p.text, D2D1::RectF(rightX, r.y, rightX + tw + 2, r.y + r.height), effectiveText.ToD2D(), font_, textBrush_, fmt, true, TextHAlign::Left);
                    if (p.icon != Icon::None) { rightX -= (iw + 2); DrawTextWithEllipsis(rt, IconGlyph(p.icon), D2D1::RectF(rightX, r.y, rightX + iw, r.y + r.height), effectiveText.ToD2D(), fi, textBrush_, nullptr, true, TextHAlign::Left); }
                    rightX -= 18.0f;
                }
            }
        }
        void ReleaseDeviceResources() override { bgBrush_.Reset(); borderBrush_.Reset(); textBrush_.Reset(); UIElement::ReleaseDeviceResources(); }

    private:
        struct Panel { std::wstring text; Icon icon = Icon::None; bool right = false; };
        float PanelTextW(const std::wstring& s) {
            IDWriteFactory* f = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(font_);
            if (f && fmt && !s.empty()) { ComPtr<IDWriteTextLayout> lay; if (SUCCEEDED(f->CreateTextLayout(s.c_str(), (UINT32)s.size(), fmt, 1e5f, 1e5f, &lay)) && lay) { DWRITE_TEXT_METRICS m{}; lay->GetMetrics(&m); return m.width; } }
            return 50.0f;
        }
        std::vector<Panel> panels_;
        FontSpec font_ = DefaultFont;
        Color bgColor_ = DefaultBg, borderColor_ = DefaultBorder, textColor_ = DefaultTextColor;
        ComPtr<ID2D1SolidColorBrush> bgBrush_, borderBrush_, textBrush_;
    };

    // 折叠卡片标题（子元素：可带阴影 + 圆角）
    struct ExpanderHeader : public UIElement {
        std::wstring_view GetStyleControlType() const override { return L"ExpanderHeader"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (hovered_) state |= StyleState::Hover;
            if (expanded) state |= StyleState::Expanded;
            return state;
        }
        std::wstring title, subtitle;
        bool expanded = true;
        std::function<void()> onToggle;

        HCURSOR GetPointerCursorAt(float, float, bool pressed) const override {
            if (!IsEffectivelyEnabled() || !onToggle || normalPointer_ || (pressed && pressedPointer_)) return GetPointerCursor(pressed);
            return LoadCursor(nullptr, IDC_HAND);
        }        Color bg = Color::FromArgb(255, 252, 252, 252), titleCol = Color::FromArgb(255, 32, 32, 32), subCol = Color::FromArgb(255, 120, 120, 120);
        Color hoverBg = Color::FromArgb(255, 238, 238, 238);   // 悬停高亮（同列表头）
        float cornerRadius = 8.0f;
        float rotProg = 1.0f;   // 展开进度(缓动后) → 箭头旋转角
        Icon icon = Icon::None;  // 标题前图标（None = 无）
        float iconSize = 22.0f;
        bool hovered_ = false;
        ComPtr<ID2D1SolidColorBrush> bgB, tB, sB;
        Size MeasureOverride(const Size&) override { return Size(width_, height_); }
        void OnMouseEnter() override { hovered_ = true; RequestRepaint(); }
        void OnMouseLeave() override { hovered_ = false; RequestRepaint(); }
        void Draw(ID2D1RenderTarget* rt) override {
            const Rect& r = arrangedRect_;
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::None();
            defaults.values[StyleTokens::BackgroundFillHover] = StyleFill::Solid(hoverBg);
            defaults.values[StyleTokens::TextColor] = titleCol;
            defaults.values[StyleTokens::TextColorSecondary] = subCol;
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(cornerRadius);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            const Color effectiveTitle = style.GetColor(StyleTokens::TextColor, titleCol);
            const Color effectiveSub = style.GetColor(StyleTokens::TextColorSecondary, subCol);
            if (hovered_) {
                const float hp = 3.0f;
                PaintStyleFill(rt, Rect(r.x + hp, r.y + hp,
                    max(0.0f, r.width - hp * 2.0f), max(0.0f, r.height - hp * 2.0f)),
                    style.GetCorners(StyleTokens::CornerRadius, StyleCorners(cornerRadius)),
                    style.GetFill(StyleTokens::BackgroundFillHover, StyleFill::Solid(hoverBg)),
                    style.GetFloat(StyleTokens::Opacity, 1.0f));
            }
            float textLeft = r.x + 18.0f;
            if (icon != Icon::None) {   // 标题前图标（可选）
                FontSpec gi; gi.familyName = IconFontFamily(); gi.size = iconSize;
                float iy = r.y + 12.0f + (26.0f - iconSize) * 0.5f;
                DrawTextWithEllipsis(rt, IconGlyph(icon), D2D1::RectF(r.x + 18, iy, r.x + 18 + iconSize + 2.0f, iy + iconSize + 2.0f), effectiveTitle.ToD2D(), gi, sB, nullptr, true, TextHAlign::Left);
                textLeft = r.x + 18.0f + iconSize + 12.0f;
            }
            FontSpec ft = GetEffectiveFontSpec(); ft.size = 20.0f; ft.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
            DrawTextWithEllipsis(rt, title, D2D1::RectF(textLeft, r.y + 12, r.x + r.width - 18 - 28, r.y + 12 + 26), effectiveTitle.ToD2D(), ft, tB, nullptr, false, TextHAlign::Left);
            if (!subtitle.empty()) { FontSpec fs = GetEffectiveFontSpec(); fs.size = 13.0f; DrawTextWithEllipsis(rt, subtitle, D2D1::RectF(textLeft, r.y + 40, r.x + r.width - 18 - 28, r.y + 40 + 16), effectiveSub.ToD2D(), fs, sB, nullptr, false, TextHAlign::Left); }
            FontSpec fi; fi.familyName = IconFontFamily(); fi.size = 14.0f;
            float cx = r.x + r.width - 18 - 14.0f, cy = r.y + r.height * 0.5f;
            D2D1_MATRIX_3X2_F old; rt->GetTransform(&old);
            // 折叠(0)=向下；展开(1)=向上；动画期间从左顺时针转到目标位（与折叠同缓动）
            rt->SetTransform(D2D1::Matrix3x2F::Rotation(180.0f * rotProg, D2D1::Point2F(cx, cy)) * old);
            DrawTextWithEllipsis(rt, IconGlyph(Icon::ChevronDown), D2D1::RectF(cx - 10.0f, cy - 10.0f, cx + 10.0f, cy + 10.0f), effectiveSub.ToD2D(), fi, sB, nullptr, true, TextHAlign::Center);
            rt->SetTransform(old);
        }
        void OnMouseDown(float, float) override { if (onToggle) onToggle(); }
        void ReleaseDeviceResources() override { bgB.Reset(); tB.Reset(); sB.Reset(); UIElement::ReleaseDeviceResources(); }
    };

    // ===================== 可折叠卡片（标题 + 副标题 + 箭头；内容可为任意控件）=====================
    class Expander : public UIElement {
    public:
        ZSignal<bool> ExpandedChanged;
        std::wstring_view GetStyleControlType() const override { return L"Expander"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (expanded_) state |= StyleState::Expanded;
            return state;
        }
        inline static float HeaderHeight = 66.0f, Pad = 8.0f, CornerRadius = 8.0f;
        inline static Color Bg = Color::FromArgb(255, 252, 252, 252), Border = Color::FromArgb(255, 224, 224, 224),
                             TitleCol = Color::FromArgb(255, 32, 32, 32), SubCol = Color::FromArgb(255, 120, 120, 120);
        Expander(const std::wstring& title = L"", const std::wstring& subtitle = L"")
            : title_(title), subtitle_(subtitle),
              bgColor_(Bg), borderColor_(Border), titleColor_(TitleCol), subColor_(SubCol),
              hoverColor_(Color::FromArgb(255, 238, 238, 238)) {
            header_ = std::make_shared<ExpanderHeader>();
            header_->SetParent(this); header_->SetHeight(HeaderHeight);
            header_->title = title_; header_->subtitle = subtitle_;
            header_->bg = bgColor_; header_->titleCol = titleColor_; header_->subCol = subColor_; header_->hoverBg = hoverColor_; header_->cornerRadius = CornerRadius;
            header_->onToggle = [this] { Toggle(); };
            header_->expanded = expanded_;
            header_->rotProg = expandProg_;
        }
        ~Expander() override {
            if (content_ && content_->GetParent() == this) content_->SetParent(nullptr);
            if (header_ && header_->GetParent() == this) header_->SetParent(nullptr);
        }
        void SetTitle(const std::wstring& t) { title_ = t; if (header_) header_->title = t; RequestRepaint(); }
        void SetSubtitle(const std::wstring& t) { subtitle_ = t; if (header_) header_->subtitle = t; RequestRepaint(); }
        void SetIcon(Icon ic, float size = 22.0f) { if (header_) { header_->icon = ic; header_->iconSize = size; header_->RequestRepaint(); } }
        Icon GetIcon() const { return header_ ? header_->icon : Icon::None; }
        // 主题：卡片底/边框/标题/副标题/悬停
        void SetColors(Color bg, Color border, Color title, Color sub, Color hover) { MarkUserColor();
            bgColor_ = bg; borderColor_ = border; titleColor_ = title; subColor_ = sub; hoverColor_ = hover;
            if (header_) { header_->bg = bg; header_->titleCol = title; header_->subCol = sub; header_->hoverBg = hover; header_->RequestRepaint(); }
            if (!ThemeManager::IsApplying()) {
                SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(bg));
                SetStyleValue(StyleTokens::BorderColor, border);
                SetStyleValue(StyleTokens::TextColor, title);
                SetStyleValue(StyleTokens::TextColorSecondary, sub);
                SetStyleValueForPart(L"root", StyleTokens::BackgroundFillHover, StyleFill::Solid(hover));
            }
            RequestRepaint();
        }
        void SetContent(std::shared_ptr<UIElement> c) {
            if (c == content_) return;
            if (c && !CanAdoptChild(c.get())) return;
            auto previous = std::move(content_);
            content_.reset();
            childrenView_.clear();
            MarkChildrenDirty();
            if (previous && previous->GetParent() == this) previous->SetParent(nullptr);
            content_ = std::move(c);
            contentH_ = 0.0f;
            if (content_) { content_->SetParent(this); content_->SetVisible(expanded_); }
            MarkChildrenDirty();
            InvalidateLayout(); RequestRepaint();
        }
        std::shared_ptr<UIElement> GetContent() const { return content_; }
        bool IsExpanded() const { return expanded_; }
        void SetExpanded(bool on) {
            if (expanded_ == on) return;
            expanded_ = on;
            if (header_) { header_->expanded = on; header_->RequestRepaint(); }
            if (content_ && on) content_->SetVisible(true);
            MarkChildrenDirty();
            InvalidateLayout(); RequestRepaint(); ExpandedChanged(on);
        }
        void Toggle() { SetExpanded(!expanded_); }
        Size MeasureOverride(const Size& avail) override {
            float w = (width_ > 0.0f) ? width_
                    : ((avail.width != FLT_MAX && avail.width > 0.0f) ? avail.width : 0.0f);
            if (header_) header_->Measure(Size(w, HeaderHeight));
            // 折叠状态首次也要测量一次内容：否则内容子树从未测量，首次展开时 Label/Button
            // 可能先拿旧尺寸绘制，出现文字偏右/下拉框被裁，直到窗口 resize 才恢复。
            if (content_ && (content_->IsVisible() || contentH_ <= 0.0f)) {
                Size cs = content_->Measure(Size(max(1.0f, w - Pad * 2), FLT_MAX));
                contentH_ = cs.height;
            }
            float h = HeaderHeight + expandProg_ * (contentH_ > 0.0f ? contentH_ + Pad * 2 : 0.0f);
            if (height_ > 0.0f) h = height_;
            return Size(w, h);
        }
        void ArrangeOverride(const Rect& r) override {
            UIElement::ArrangeOverride(r);
            if (header_) header_->Arrange(Rect(r.x, r.y, r.width, HeaderHeight));
            if (!content_) return;
            // 内容始终按“完全展开高度”布置，只把可见区裁到 expandProg_（→ 高度动画是揭示，不是压扁）
            content_->Arrange(Rect(r.x + Pad, r.y + HeaderHeight + Pad, max(1.0f, r.width - Pad * 2), max(1.0f, contentH_)));
            const float bleed = max(4.0f, content_->GetBleed());
            const float visibleH = expandProg_ * contentH_;
            content_->SetClipRect(Rect(r.x + Pad - bleed, r.y + HeaderHeight + Pad - bleed,
                max(1.0f, r.width - Pad * 2) + bleed * 2,
                visibleH > 0.001f ? visibleH + bleed * 2 : 0.0f));
        }
        void RefreshChildren() override {
            if (!childrenDirty_) return; childrenDirty_ = false; childrenView_.clear();
            // 展开刚开始时 expandProg_ 还是 0，但内容必须立即回到 childrenView_，
            // 否则 SetExpanded(true) 后再也没有 childrenDirty_，内容会永久不显示。
            if (content_ && (expanded_ || expandProg_ > 0.001f)) childrenView_.push_back(content_.get());
            if (header_) childrenView_.push_back(header_.get());   // 标题最后 → 阴影盖在内容之上
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            if (header_ && y < arrangedRect_.y + HeaderHeight) return header_->HitTest(x, y);   // 顶部标题区 → 折叠/展开
            if (content_ && expandProg_ > 0.999f) { if (UIElement* h = content_->HitTest(x, y)) return h; }
            return this;
        }
        void OnMouseDown(float, float) override { Toggle(); }
        void AttachWindowRecursive(Window* w) override { windowId_ = WindowIdOf(w); if (header_) header_->AttachWindowRecursive(w); if (content_) content_->AttachWindowRecursive(w); }
        void UpdateAnimation(float dt) override {
            float target = expanded_ ? 1.0f : 0.0f;
            if (fabs(animT_ - target) > 0.001f) {
                animT_ += (target > animT_ ? 1.0f : -1.0f) * dt / max(0.05f, animSeconds_);
                if (animT_ < 0.0f) animT_ = 0.0f; if (animT_ > 1.0f) animT_ = 1.0f;
                expandProg_ = animT_ * animT_ * (3.0f - 2.0f * animT_);   // smoothstep 缓入缓出（与页面切换一致）
                if (header_) { header_->rotProg = expandProg_; header_->RequestRepaint(); }   // 箭头随折叠缓动旋转（子元素缓存在动画帧要主动失效）
                InvalidateLayout();
                RequestRepaint();
            } else if (!expanded_ && content_ && content_->IsVisible()) {
                content_->SetVisible(false);   // 收拢完成 → 隐藏内容
                MarkChildrenDirty();
            }
            if (header_) header_->UpdateAnimation(dt);
            if (content_) content_->UpdateAnimation(dt);
        }
        bool HasActiveAnimation() const override { return fabs(animT_ - (expanded_ ? 1.0f : 0.0f)) > 0.001f || (content_ ? content_->HasActiveAnimation() : false); }
        void Draw(ID2D1RenderTarget* rt) override {
            const Rect& r = arrangedRect_;
            if (r.width <= 0 || r.height <= 0) return;
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(bgColor_);
            defaults.values[StyleTokens::BorderColor] = borderColor_;
            defaults.values[StyleTokens::BorderWidth] = 1.0f;
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(CornerRadius);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            const StyleCorners corners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(CornerRadius));
            PaintStyleFill(rt, r, corners,
                style.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(bgColor_)),
                style.GetFloat(StyleTokens::Opacity, 1.0f) *
                    GetEffectiveSurfaceOpacity(style));
            StrokeStyleBorder(rt, r, corners,
                style.GetColor(StyleTokens::BorderColor, borderColor_),
                style.GetFloat(StyleTokens::BorderWidth, 1.0f),
                style.GetFloat(StyleTokens::Opacity, 1.0f));
        }
        void ReleaseDeviceResources() override { bgB_.Reset(); bdB_.Reset(); tB_.Reset(); sB_.Reset(); if (header_) header_->ReleaseDeviceResources(); UIElement::ReleaseDeviceResources(); }
    private:
        std::wstring title_, subtitle_;
        std::shared_ptr<ExpanderHeader> header_;
        std::shared_ptr<UIElement> content_;
        bool expanded_ = true;
        float animT_ = 1.0f, expandProg_ = 1.0f, contentH_ = 0.0f, animSeconds_ = 0.18f;
        Color bgColor_, borderColor_, titleColor_, subColor_, hoverColor_;
        ComPtr<ID2D1SolidColorBrush> bgB_, bdB_, tB_, sB_;
    };

    // ============================ 主题桥接（控件默认值 + 已存在实例） ============================
    // 1) 推给各控件静态默认值（影响此后新建的控件）
    inline void ApplyThemeToWidgets(const Theme& t) {
        auto C = [&](ThemeRole r) { return t.Get(r); };
        auto D = [&](ThemeRole r) { return t.Get(r).ToD2D(); };
        Label::SetDefaultTextColor(C(ThemeRole::Text));
        Button::SetDefaultColors(C(ThemeRole::Accent), C(ThemeRole::AccentHover), C(ThemeRole::AccentPressed));
        Button::SetDefaultTextColor(C(ThemeRole::TextOnAccent));
        TextBox::SetDefaultColors(D(ThemeRole::SurfaceAlt), D(ThemeRole::Border), D(ThemeRole::Text), D(ThemeRole::Selection));
        TextBox::SetDefaultHoverColors(D(ThemeRole::Surface), D(ThemeRole::Accent));
        ComboBox::SetDefaultNormalBgColor(D(ThemeRole::Control));
        ComboBox::SetDefaultHoverBgColor(D(ThemeRole::ControlHover));
        ComboBox::SetDefaultBorderColor(D(ThemeRole::Border));
        ComboBox::SetDefaultIndicatorColor(D(ThemeRole::Accent));
        ComboBox::SetDefaultHoverItemColor(D(ThemeRole::ControlHover));
        ToggleSwitch::SetDefaultColors(C(ThemeRole::Accent), C(ThemeRole::ControlHover), C(ThemeRole::Surface));
        ScrollViewer::SetDefaultColors(D(ThemeRole::ScrollTrack), D(ThemeRole::ScrollThumb), D(ThemeRole::ScrollThumbHover));
        ProgressBar::SetDefaultColors(D(ThemeRole::SurfaceAlt), D(ThemeRole::Accent), D(ThemeRole::Border));
        Slider::SetDefaultColors(D(ThemeRole::SurfaceAlt), D(ThemeRole::Accent));
        Slider::SetDefaultThumbColors(D(ThemeRole::Surface), D(ThemeRole::ControlHover));
        Slider::SetDefaultThumbBorderColors(D(ThemeRole::Border), D(ThemeRole::Accent));
        MenuBar::SetDefaultColors(C(ThemeRole::Text), C(ThemeRole::ControlHover), C(ThemeRole::ControlPressed));
        StatusBar::SetDefaultColors(C(ThemeRole::SurfaceAlt), C(ThemeRole::Divider), C(ThemeRole::TextSecondary));
        Card::SetDefaultBgColor(C(ThemeRole::SurfaceRaised));
        Card::SetDefaultBorderColor(C(ThemeRole::Border));
        // —— 此前遗漏的三项（新建实例拿不到主题色）——
        ScrollBar::SetDefaultColors(D(ThemeRole::ScrollThumb), D(ThemeRole::ScrollThumbHover), D(ThemeRole::ScrollTrack));
        RadioButton::SetDefaultRowHighlightColor(C(ThemeRole::Selection));
        UIElement::SetDefaultShadowColor(C(ThemeRole::Shadow));
        {   // SplitView 的默认色（分隔条/悬停/展开按钮）此前没被主题覆盖过
            Color hov = C(ThemeRole::Accent); hov.a = 0.35f;
            SplitView::SetDefaultColors(C(ThemeRole::Divider), hov);
            SplitView::SetDefaultExpandButtonColors(C(ThemeRole::Control), C(ThemeRole::ControlHover), C(ThemeRole::Text));
        }
        CheckBox::SetDefaultColors(C(ThemeRole::Accent), C(ThemeRole::Border), C(ThemeRole::TextOnAccent));
        Expander::Bg = C(ThemeRole::SurfaceRaised);
        Expander::Border = C(ThemeRole::Border);
        Expander::TitleCol = C(ThemeRole::Text);
        Expander::SubCol = C(ThemeRole::TextSecondary);
        SettingsList::SetDefaultColors(C(ThemeRole::Text), C(ThemeRole::TextSecondary), C(ThemeRole::ControlHover), C(ThemeRole::Divider));
    }
    // 2) 递归套用到已存在的控件实例（切换主题立即生效）
    inline void ApplyThemeToWidgetTree(UIElement* e, const Theme& t) {
        if (!e) return;
        if (e->IsThemeManaged()) {   // 应用显式设过色的实例不动（实例优先）
        e->SetShadowColor(t.Get(ThemeRole::Shadow));   // 阴影是元素级属性，所有元素都要套
        if (auto* l = dynamic_cast<Label*>(e)) { l->SetTextColor(t.Get(ThemeRole::Text)); }
        else if (auto* b = dynamic_cast<Button*>(e)) { b->SetColors(t.Get(ThemeRole::Accent), t.Get(ThemeRole::AccentHover), t.Get(ThemeRole::AccentPressed)); b->SetTextColor(t.Get(ThemeRole::TextOnAccent)); }
        else if (auto* tb = dynamic_cast<TextBox*>(e)) { tb->SetBackgroundColor(t.Get(ThemeRole::SurfaceAlt)); tb->SetBorderColor(t.Get(ThemeRole::Border)); tb->SetTextColor(t.Get(ThemeRole::Text)); tb->SetSelectionColor(t.Get(ThemeRole::Selection)); tb->SetIndicatorColor(t.Get(ThemeRole::Accent)); tb->SetHoverBackgroundColor(t.Get(ThemeRole::Surface)); tb->SetHoverBorderColor(t.Get(ThemeRole::Accent)); }
        else if (auto* cb = dynamic_cast<ComboBox*>(e)) { cb->SetNormalBgColor(t.Get(ThemeRole::Control).ToD2D()); cb->SetHoverBgColor(t.Get(ThemeRole::ControlHover).ToD2D()); cb->SetBorderColor(t.Get(ThemeRole::Border).ToD2D()); cb->SetIndicatorColor(t.Get(ThemeRole::Accent).ToD2D()); cb->SetHoverItemColor(t.Get(ThemeRole::ControlHover).ToD2D()); }
        else if (auto* sw = dynamic_cast<ToggleSwitch*>(e)) { sw->SetColors(t.Get(ThemeRole::Accent), t.Get(ThemeRole::ControlHover), t.Get(ThemeRole::Surface)); sw->SetLabelColor(t.Get(ThemeRole::TextSecondary)); }
        else if (auto* sb = dynamic_cast<ScrollBar*>(e)) { sb->SetColors(t.Get(ThemeRole::ScrollThumb).ToD2D(), t.Get(ThemeRole::ScrollThumbHover).ToD2D(), t.Get(ThemeRole::ScrollTrack).ToD2D()); }
        else if (auto* te = dynamic_cast<TextEdit*>(e)) {
            te->SetTextColor(t.Get(ThemeRole::Text));
            te->SetBackgroundColor(t.Get(ThemeRole::Surface));
            Color selection = t.Get(ThemeRole::Accent); selection.a = 0.30f;
            Color currentLine = t.Get(ThemeRole::Accent); currentLine.a = 0.10f;
            te->SetSelectionColor(selection);
            te->SetBorderColor(t.Get(ThemeRole::Border));
            te->SetGutterTextColor(t.Get(ThemeRole::TextSecondary));
            te->SetGutterBackgroundColor(t.Get(ThemeRole::SurfaceAlt));
            te->SetCurrentLineColor(currentLine);
            te->SetCursorColor(t.Get(ThemeRole::Text));
        }
        else if (auto* sl = dynamic_cast<Slider*>(e)) { sl->SetTrackColor(t.Get(ThemeRole::SurfaceAlt)); sl->SetFillColor(t.Get(ThemeRole::Accent)); }
        else if (auto* pb = dynamic_cast<ProgressBar*>(e)) { pb->SetTrackColor(t.Get(ThemeRole::SurfaceAlt)); pb->SetFillColor(t.Get(ThemeRole::Accent)); pb->SetTextColor(t.Get(ThemeRole::TextSecondary)); }
        else if (auto* pr = dynamic_cast<ProgressRing*>(e)) { pr->SetColor(t.Get(ThemeRole::Accent)); pr->SetTrackColor(t.Get(ThemeRole::Control)); }
        else if (auto* chk = dynamic_cast<CheckBox*>(e)) { chk->SetBoxColor(t.Get(ThemeRole::Accent)); chk->SetLabelColor(t.Get(ThemeRole::Text)); { Color hv = t.Get(ThemeRole::Accent); hv.a = 0.15f; chk->SetHoverBoxColor(hv); } }
        else if (auto* rb = dynamic_cast<RadioButton*>(e)) { rb->SetAccentColor(t.Get(ThemeRole::Accent)); rb->SetBorderColor(t.Get(ThemeRole::Border)); rb->SetLabelColor(t.Get(ThemeRole::Text)); rb->SetRowHighlightColor(t.Get(ThemeRole::Selection)); }
        else if (auto* nb = dynamic_cast<NumberBox*>(e)) { nb->SetColors(t.Get(ThemeRole::SurfaceAlt), t.Get(ThemeRole::TextSecondary), t.Get(ThemeRole::Accent)); { Color hv = t.Get(ThemeRole::Text); hv.a = 0.12f; nb->SetHoverColors(hv, t.Get(ThemeRole::Danger)); } }
        else if (auto* tv = dynamic_cast<TabView*>(e)) { tv->SetBackgroundColor(t.Get(ThemeRole::Surface)); tv->SetContentColor(t.Get(ThemeRole::Surface)); tv->SetIndicatorColor(t.Get(ThemeRole::Accent)); tv->SetTextColor(t.Get(ThemeRole::TextSecondary), t.Get(ThemeRole::Text)); tv->SetSelectedTabColor(t.Get(ThemeRole::Control)); { Color hv = t.Get(ThemeRole::Text); hv.a = 0.08f; tv->SetHoverColor(hv); } }
        else if (auto* card = dynamic_cast<Card*>(e)) { card->SetBackgroundColor(t.Get(ThemeRole::SurfaceRaised)); card->SetBorderColor(t.Get(ThemeRole::Border)); }
        else if (auto* dr = dynamic_cast<Drawer*>(e)) { dr->ApplyTheme(t); }
        else if (auto* sv = dynamic_cast<SplitView*>(e)) { Color hv = t.Get(ThemeRole::Accent); hv.a = 0.35f; sv->SetSplitterColor(t.Get(ThemeRole::Divider)); sv->SetHoverColor(hv); sv->SetExpandButtonColors(t.Get(ThemeRole::Control), t.Get(ThemeRole::ControlHover), t.Get(ThemeRole::Text)); }
        else if (auto* mb = dynamic_cast<MenuBar*>(e)) { mb->SetTextColor(t.Get(ThemeRole::Text)); mb->SetHoverColor(t.Get(ThemeRole::ControlHover)); mb->SetOpenColor(t.Get(ThemeRole::ControlPressed)); }
        else if (auto* stb = dynamic_cast<StatusBar*>(e)) { stb->SetColors(t.Get(ThemeRole::SurfaceAlt), t.Get(ThemeRole::Divider), t.Get(ThemeRole::TextSecondary)); }
        else if (auto* ex = dynamic_cast<Expander*>(e)) { ex->SetColors(t.Get(ThemeRole::SurfaceRaised), t.Get(ThemeRole::Border), t.Get(ThemeRole::Text), t.Get(ThemeRole::TextSecondary), t.Get(ThemeRole::ControlHover)); }
        }
        const auto& kids = e->GetChildren();
        for (UIElement* c : kids) ApplyThemeToWidgetTree(c, t);
    }
    inline bool _themeWidgetHooks = []() {
        ThemeManager::RegisterHookPermanent(ApplyThemeToWidgets);
        ThemeManager::RegisterSubtreeApplierPermanent(ApplyThemeToWidgetTree);
        return true;
    }();

    // Page::SetScrollableContent —— 一行把整页内容套进可滚动容器（外框 GridLayout + ScrollViewer(fill)）
    inline void Page::SetScrollableContent(std::shared_ptr<UIElement> content) {
        if (!content) return;
        auto outer = std::make_shared<GridLayout>();
        auto sv = std::make_shared<ScrollViewer>();
        sv->SetFillWidth(true); sv->SetFillHeight(true);
        sv->SetContentMargin(Thickness(8, 8, 8, 8));
        sv->SetContent(content);
        outer->AddChild(sv, 0, 0);
        SetLayout(outer);
    }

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
            static thread_local std::vector<Ptr> list;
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

    // ===================== 指令式通用控件（第 6 层） =====================
    enum class InfoLevel { Info, Success, Warning, Error };

    class InfoBar : public Label {
        class CloseButton : public Button {
            Color hoverTint_{ 0.0f, 0.0f, 0.0f, 0.0f };
            float hoverVisual_ = 0.0f;
            float hoverTarget_ = 0.0f;
            void SetHoverTarget(bool hovered) {
                const float target = hovered ? 1.0f : 0.0f;
                if (hoverTarget_ == target) return;
                hoverTarget_ = target;
                RequestRepaint();
            }
        public:
            ZSignal<> PressedDown;
            void SetParentHover(bool hovered) { SetHoverTarget(hovered); }
            void SetHoverTint(Color color) {
                hoverTint_ = color;
                RequestRepaint();
            }
            float DebugAnimationProgress() const override { return hoverVisual_; }
            void OnMouseEnter() override {
                SetHoverTarget(true);
                Button::OnMouseEnter();
            }
            void OnMouseLeave() override {
                SetHoverTarget(false);
                Button::OnMouseLeave();
            }
            void UpdateAnimation(float deltaTime) override {
                Button::UpdateAnimation(deltaTime);
                if (fabs(hoverVisual_ - hoverTarget_) <= 0.001f) {
                    hoverVisual_ = hoverTarget_;
                    return;
                }
                const float step = min(1.0f, max(0.0f, deltaTime) * 10.0f);
                hoverVisual_ += (hoverTarget_ - hoverVisual_) * step;
                if (fabs(hoverVisual_ - hoverTarget_) <= 0.001f) hoverVisual_ = hoverTarget_;
                RequestRepaint();
            }
            bool HasActiveAnimation() const override {
                return Button::HasActiveAnimation() || fabs(hoverVisual_ - hoverTarget_) > 0.001f;
            }
            void OnMouseDown(float x, float y) override {
                if (IsEffectivelyEnabled() && HitTestAccepts(x, y)) PressedDown.Fire();
            }
            void Draw(ID2D1RenderTarget* rt) override {
                Button::Draw(rt);
                if (!rt) return;
                const Rect r = GetArrangedRect();
                if (hoverVisual_ > 0.001f && hoverTint_.a > 0.001f) {
                    Color tinted = hoverTint_;
                    tinted.a *= hoverVisual_;
                    PaintStyleFill(rt, r, StyleCorners(GetCornerRadius()),
                        StyleFill::Solid(tinted), 1.0f);
                }
                // 字体“×”在不同 DPI/字体回退下有基线偏差；图标按钮用两条居中线段，
                // 保证视觉中心严格等于按钮矩形中心。
                const Color ink = ThemeManager::AppTheme().Get(ThemeRole::Text);
                ComPtr<ID2D1SolidColorBrush> brush;
                if (SUCCEEDED(rt->CreateSolidColorBrush(ink.ToD2D(), &brush)) && brush) {
                    const float cx = r.x + r.width * 0.5f;
                    const float cy = r.y + r.height * 0.5f;
                    const float arm = 3.8f;
                    rt->DrawLine(D2D1::Point2F(cx - arm, cy - arm),
                        D2D1::Point2F(cx + arm, cy + arm), brush.Get(), 1.6f);
                    rt->DrawLine(D2D1::Point2F(cx + arm, cy - arm),
                        D2D1::Point2F(cx - arm, cy + arm), brush.Get(), 1.6f);
                }
            }
        };
        InfoLevel level_ = InfoLevel::Info;
        std::shared_ptr<CloseButton> close_ = std::make_shared<CloseButton>();
        Color background_{ Color::FromArgb(46, 26, 110, 224) };
        bool closable_ = true;
        static Color Darker(Color color) {
            color.r *= 0.82f;
            color.g *= 0.82f;
            color.b *= 0.82f;
            return color;
        }
        void RefreshCloseColors() {
            const Color clear(0.0f, 0.0f, 0.0f, 0.0f);
            Color hover = Darker(background_);
            hover.a = min(1.0f, max(0.30f, background_.a + 0.18f));
            // 关闭发生在松开时，按下态用户看不到；只允许悬停渐变到加深提示色。
            close_->SetHoverTint(hover);
            close_->SetColors(clear, clear, clear);
            close_->SetTextColor(ThemeManager::AppTheme().Get(ThemeRole::Text));
        }
    public:
        InfoBar() {
            SetPadding(Thickness(10.0f, 10.0f, 36.0f, 10.0f));
            SetTextOverflow(TextOverflow::Wrap);
            SetBackgroundCornerRadius(6.0f);
            close_->SetText(L"");
            close_->SetAutoSizeToText(false);
            close_->SetWidth(26.0f);
            close_->SetHeight(26.0f);
            close_->SetCornerRadius(7.0f);
            close_->SetUseCache(false);   // 悬停渐变逐帧变化，不能复用上一帧关闭叉位图。
            close_->SetHoverAnimationSpeed(10.0f);
            close_->SetToolTip(L"关闭");
            close_->SetAccessibleName(L"关闭提示");
            Connect(close_->PressedDown, [this] { Dismiss(); });
            Connect(close_->Clicked, [this] { Dismiss(); });
            AddChild(close_);
            RefreshCloseColors();
            Dismiss();
        }
        void ShowMessage(const std::wstring& text, InfoLevel level = InfoLevel::Info) {
            level_ = level;
            SetText(text);
            static const Color colors[] = {
                Color::FromArgb(46, 26, 110, 224),
                Color::FromArgb(51, 20, 156, 92),
                Color::FromArgb(64, 247, 153, 20),
                Color::FromArgb(51, 242, 56, 38)
            };
            background_ = colors[(int)level];
            SetBackgroundColor(background_);
            close_->SetVisible(closable_);
            RefreshCloseColors();
            SetVisible(true);
        }
        void SetClosable(bool closable) {
            closable_ = closable;
            close_->SetVisible(closable_ && IsVisible());
            RequestRepaint();
        }
        bool IsClosable() const { return closable_; }
        InfoLevel Level() const { return level_; }
        std::shared_ptr<Button> GetCloseButton() const { return close_; }
        void Dismiss() {
            close_->SetVisible(false);
            SetVisible(false);
        }
        UIElement* HitTest(float x, float y) override {
            if (!visible_) return nullptr;
            const bool overClose = close_->IsVisible() && close_->HitTest(x, y);
            close_->SetParentHover(overClose);
            if (overClose) return close_.get();
            return Label::HitTest(x, y);
        }
        void ArrangeOverride(const Rect& finalRect) override {
            Label::ArrangeOverride(finalRect);
            const float size = 26.0f;
            close_->Arrange(Rect(finalRect.x + finalRect.width - size - 6.0f,
                finalRect.y + max(0.0f, (finalRect.height - size) * 0.5f),
                size, size));
        }
    };

    class Notification : public InfoBar {
    public:
        struct Message {
            std::wstring text;
            InfoLevel level = InfoLevel::Info;
            DWORD duration = 3000;
            std::wstring key;
            size_t repeats = 1;
        };
        Notification() { Dismiss(); }
        void Enqueue(std::wstring text, InfoLevel level = InfoLevel::Info, int ms = 3000) {
            EnqueueKey({}, std::move(text), level, ms);
        }
        void EnqueueKey(std::wstring key, std::wstring text,
                        InfoLevel level = InfoLevel::Info, int ms = 3000) {
            Message next{ std::move(text), level, (DWORD)max(0, ms), std::move(key), 1 };
            if (quiet_) {
                Archive(std::move(next));
                return;
            }
            if (!next.key.empty()) {
                for (auto& item : queue_) {
                    if (item.key != next.key) continue;
                    next.repeats = item.repeats + 1;
                    item = std::move(next);
                    if (&item == &queue_.front()) Present();
                    return;
                }
            }
            queue_.push_back(std::move(next));
            if (queue_.size() == 1) Present();
        }
        void SetPaused(bool paused) {
            if (paused_ == paused) return;
            if (paused) elapsed_ += GetTickCount64() - start_;
            else start_ = GetTickCount64();
            paused_ = paused;
            RequestRepaint();
        }
        void SetDoNotDisturb(bool on) {
            if (quiet_ == on) return;
            quiet_ = on;
            if (!on) return;
            for (auto& item : queue_) Archive(std::move(item));
            queue_.clear();
            Dismiss();
        }
        void SetHistoryLimit(size_t limit) {
            historyLimit_ = limit;
            if (history_.size() > limit)
                history_.erase(history_.begin(), history_.end() - limit);
        }
        const std::vector<Message>& History() const { return history_; }
        void ClearHistory() { history_.clear(); }
        void Next() {
            if (!queue_.empty()) {
                Archive(std::move(queue_.front()));
                queue_.erase(queue_.begin());
            }
            Present();
        }
        size_t Count() const { return queue_.size(); }
        bool HasActiveAnimation() const override {
            return !paused_ && !queue_.empty() && queue_.front().duration > 0;
        }
        void UpdateAnimation(float dt) override {
            Label::UpdateAnimation(dt);
            if (HasActiveAnimation() &&
                elapsed_ + GetTickCount64() - start_ >= queue_.front().duration)
                Next();
        }
    private:
        std::vector<Message> queue_, history_;
        size_t historyLimit_ = 0;
        bool quiet_ = false, paused_ = false;
        ULONGLONG start_ = 0, elapsed_ = 0;
        void Archive(Message item) {
            if (!historyLimit_) return;
            if (history_.size() >= historyLimit_) history_.erase(history_.begin());
            history_.push_back(std::move(item));
        }
        void Present() {
            if (queue_.empty()) {
                Dismiss();
                return;
            }
            start_ = GetTickCount64();
            elapsed_ = 0;
            ShowMessage(queue_.front().text, queue_.front().level);
        }
    };

    class Breadcrumb : public GridLayout {
    public:
        using PathParser = std::function<std::vector<std::wstring>(const std::wstring&)>;
        using PathFormatter = std::function<std::wstring(const std::vector<std::wstring>&)>;
    private:
        class EditorBox : public TextBox {
            bool paint_ = false;
        public:
            void SetEditVisible(bool visible) {
                paint_ = visible;
                SetHitTestVisible(visible);
                RequestRepaint();
            }
            void Draw(ID2D1RenderTarget* rt) override {
                if (paint_) TextBox::Draw(rt);
            }
        };
        std::shared_ptr<Card> crumbCard_ = std::make_shared<Card>();
        std::shared_ptr<RowBox> crumbRow_ = std::make_shared<RowBox>();
        std::shared_ptr<EditorBox> editor_ = std::make_shared<EditorBox>();
        std::vector<std::wstring> parts_;
        std::vector<std::wstring> targets_;
        std::wstring path_;
        std::function<bool(const std::wstring&)> validator_;
        PathParser pathParser_;
        PathFormatter pathFormatter_;
        Icon leadingIcon_ = Icon::Home;
        float leadingIconSize_ = 14.0f;
        std::wstring leadingText_;
        bool leadingTextMode_ = false;
        float leadingWidth_ = 26.0f;
        bool editable_ = false;
        bool editing_ = false;
        float arrangedWidth_ = -1.0f;
        static std::wstring Trim(std::wstring value) {
            const size_t first = value.find_first_not_of(L" \t\r\n\"");
            if (first == std::wstring::npos) return L"";
            const size_t last = value.find_last_not_of(L" \t\r\n\"");
            return value.substr(first, last - first + 1);
        }
        bool PathAccepted(const std::wstring& value) const {
            return !value.empty() && (!validator_ || validator_(value));
        }
        static float MeasureTextWidth(const std::wstring& text, const FontSpec& spec) {
            if (text.empty()) return 0.0f;
            FontManager& fm = FontManager::Instance();
            IDWriteTextFormat* fmt = fm.GetFormat(spec);
            if (!fmt) return 0.0f;
            auto layout = fm.GetRawLayout(text, fmt, 8192.0f, 128.0f, true);
            if (!layout) return 0.0f;
            DWRITE_TEXT_METRICS metrics{};
            if (FAILED(layout->GetMetrics(&metrics))) return 0.0f;
            return metrics.widthIncludingTrailingWhitespace > 0.0f
                ? metrics.widthIncludingTrailingWhitespace : metrics.width;
        }
        static std::wstring ElideMiddle(const std::wstring& text,
                                        const FontSpec& spec, float maxWidth) {
            if (text.empty() || MeasureTextWidth(text, spec) <= maxWidth) return text;
            const std::wstring ellipsis = L"...";
            for (size_t keep = text.size(); keep >= 1; --keep) {
                const size_t head = (keep + 1) / 2;
                const size_t tail = keep / 2;
                std::wstring candidate = text.substr(0, head) + ellipsis;
                if (tail) candidate += text.substr(text.size() - tail);
                if (MeasureTextWidth(candidate, spec) <= maxWidth) return candidate;
            }
            return ellipsis;
        }
        void BuildSegments(float arrangedWidth) {
            crumbRow_->ClearChildren();
            if (parts_.empty()) return;
            const Theme& theme = ThemeManager::AppTheme();
            const Color hover = theme.Get(ThemeRole::ControlHover);
            const Color pressed = theme.Get(ThemeRole::ControlPressed);
            const Color textColor = theme.Get(ThemeRole::Text);
            const Color secondary = theme.Get(ThemeRole::TextSecondary);
            constexpr float kCrumbSegMaxWidth = 180.0f;
            const float kHomeWidth = leadingWidth_;
            constexpr float kSeparatorWidth = 12.0f;
            constexpr float kSpacing = 2.0f;
            constexpr float kEllipsisWidth = 30.0f;

            auto makeSeparator = [&]() {
                auto separator = std::make_shared<Label>(L"\u203A");
                separator->SetTextColor(secondary);
                separator->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
                separator->SetWidth(kSeparatorWidth);
                separator->SetHeight(24.0f);
                return separator;
            };
            auto makeSegment = [&](size_t index, float widthBudget) {
                constexpr float kPadX = 8.0f;
                constexpr float kSlack = 4.0f;
                const std::wstring& text = parts_[index];
                auto button = std::make_shared<Button>(text);
                const FontSpec spec = button->GetLabel()->GetEffectiveFontSpec();
                const float maxButtonWidth =
                    max(32.0f, min(widthBudget, kCrumbSegMaxWidth + kPadX * 2.0f + kSlack));
                const float textCap = max(4.0f, maxButtonWidth - kPadX * 2.0f - kSlack);
                const std::wstring shown = ElideMiddle(text, spec, textCap);
                button->SetText(shown);
                const float measuredWidth = button->GetLabel()->Measure(Size(FLT_MAX, FLT_MAX)).width;
                const float textWidth = min(max(MeasureTextWidth(shown, spec),
                    max(measuredWidth, shown.size() * max(4.0f, spec.size * 0.4f))), textCap);
                button->SetPadding(kPadX);
                button->SetWidth(min(maxButtonWidth, textWidth + kPadX * 2.0f + kSlack));
                button->SetHeight(26.0f);
                button->SetCornerRadius(4.0f);
                button->SetColors(Color(0.0f, 0.0f, 0.0f, 0.0f), hover, pressed);
                button->SetTextColor(textColor);
                const int targetIndex = (int)index;
                Connect(button->Clicked, [this, targetIndex] {
                    // 地址段只负责导航；当前段也不直接编辑，编辑入口固定为右侧空白。
                    Navigate.Fire(targetIndex);
                });
                return button;
            };

            auto leading = std::make_shared<Label>();
            if (leadingTextMode_) leading->SetText(leadingText_);
            else leading->SetIcon(leadingIcon_, leadingIconSize_);
            leading->SetWidth(kHomeWidth);
            leading->SetHeight(24.0f);
            leading->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            crumbRow_->AddChild(leading);

            float available = arrangedWidth > 10.0f ? arrangedWidth - 6.0f : 320.0f;
            available = max(0.0f, available - kSpacing);
            std::vector<std::shared_ptr<Button>> fullSegments;
            std::vector<float> fullWidths{ kHomeWidth, kSeparatorWidth };
            for (size_t i = 0; i < parts_.size(); ++i) {
                auto segment = makeSegment(i, kCrumbSegMaxWidth + 20.0f);
                fullWidths.push_back(segment->GetWidth());
                if (i + 1 < parts_.size()) fullWidths.push_back(kSeparatorWidth);
                fullSegments.push_back(std::move(segment));
            }
            float fullWidth = kSpacing * (float)(fullWidths.size() - 1);
            for (float width : fullWidths) fullWidth += width;
            crumbRow_->AddChild(makeSeparator());
            if (fullWidth <= available || parts_.size() == 1) {
                for (size_t i = 0; i < fullSegments.size(); ++i) {
                    crumbRow_->AddChild(fullSegments[i]);
                    if (i + 1 < fullSegments.size()) crumbRow_->AddChild(makeSeparator());
                }
            }
            else {
                const float rootBudget = max(40.0f, min(kCrumbSegMaxWidth + 20.0f,
                    available - kHomeWidth - kSeparatorWidth * 2.0f -
                        kEllipsisWidth - kSpacing * 6.0f - 28.0f));
                auto root = makeSegment(0, rootBudget);
                crumbRow_->AddChild(root);
                crumbRow_->AddChild(makeSeparator());
                auto ellipsis = std::make_shared<Button>(L"...");
                ellipsis->SetWidth(kEllipsisWidth);
                ellipsis->SetHeight(26.0f);
                ellipsis->SetCornerRadius(4.0f);
                ellipsis->SetColors(Color(0.0f, 0.0f, 0.0f, 0.0f), hover, pressed);
                ellipsis->SetTextColor(textColor);
                ellipsis->SetToolTip(L"显示完整路径");
                Connect(ellipsis->Clicked, [this] {
                    auto menu = std::make_shared<Menu>();
                    for (size_t i = 0; i < parts_.size(); ++i) {
                        auto item = Menu::MakeItem(parts_[i], [this, i] { NavigateTo((int)i); });
                        item->SetGlyphIcon(i == 0 ? Icon::Home : Icon::Folder, 16.0f);
                        item->isDefault = i + 1 == parts_.size();
                        menu->items.push_back(std::move(item));
                    }
                    menu->ShowAtCursor();
                });
                crumbRow_->AddChild(ellipsis);
                float used = kHomeWidth + kSeparatorWidth + root->GetWidth() +
                    kSeparatorWidth + kEllipsisWidth + kSpacing * 4.0f;
                std::vector<size_t> tailIndices;
                for (size_t i = parts_.size(); i-- > 1;) {
                    auto candidate = makeSegment(i, kCrumbSegMaxWidth + 20.0f);
                    const float needed = kSeparatorWidth + candidate->GetWidth() + kSpacing * 2.0f;
                    if (used + needed <= available) {
                        used += needed;
                        tailIndices.push_back(i);
                        continue;
                    }
                    if (tailIndices.empty()) {
                        const float budget = available - used - kSeparatorWidth - kSpacing * 2.0f;
                        if (budget >= 28.0f) {
                            crumbRow_->AddChild(makeSeparator());
                            crumbRow_->AddChild(makeSegment(i, budget));
                        }
                    }
                    break;
                }
                std::reverse(tailIndices.begin(), tailIndices.end());
                for (size_t index : tailIndices) {
                    crumbRow_->AddChild(makeSeparator());
                    crumbRow_->AddChild(makeSegment(index, kCrumbSegMaxWidth + 20.0f));
                }
            }
            auto blank = std::make_shared<Button>(L"");
            blank->SetHeight(24.0f);
            blank->SetFillWidth(true);
            blank->SetAutoSizeToText(false);
            const Color clear(0.0f, 0.0f, 0.0f, 0.0f);
            blank->SetColors(clear, clear, clear);
            blank->SetEnabled(editable_);
            Connect(blank->Clicked, [this] { BeginEdit(); });
            crumbRow_->AddChild(blank);
        }
        void FinishEdit(bool commit) {
            if (!editing_) return;
            if (commit) {
                const std::wstring value = Trim(editor_->GetText());
                if (!PathAccepted(value)) {
                    editor_->SetError(true);
                    ValidationFailed.Fire(value);
                    return;
                }
                SetPathText(value);
                EditCommitted.Fire(path_);
            }
            editing_ = false;
            editor_->SetError(false);
            editor_->SetEditVisible(false);
            crumbCard_->SetVisible(true);
            InvalidateLayout();
            RequestRepaint();
        }
    public:
        ZSignal<int> Navigate;
        ZSignal<std::wstring> PathChanged;
        ZSignal<std::wstring> EditCommitted;
        ZSignal<std::wstring> ValidationFailed;
        Breadcrumb() {
            pathParser_ = [](const std::wstring& text) {
                std::vector<std::wstring> out;
                std::wstring current;
                for (wchar_t ch : text) {
                    if (ch == L'\\' || ch == L'/') {
                        if (!current.empty()) { out.push_back(current); current.clear(); }
                    }
                    else current.push_back(ch);
                }
                if (!current.empty()) out.push_back(current);
                if (out.empty() && !text.empty()) out.push_back(text);
                return out;
            };
            pathFormatter_ = [](const std::vector<std::wstring>& parts) {
                std::wstring out;
                for (size_t i = 0; i < parts.size(); ++i) {
                    if (i && !out.empty() && out.back() != L'\\') out += L'\\';
                    out += parts[i];
                }
                return out;
            };
            SetColumnCount(1);
            SetRowCount(1);
            SetFillWidth(true);
            SetHeight(32.0f);
            SetColumnStretch(0, 1.0f);
            const Theme& theme = ThemeManager::AppTheme();
            editor_->SetPlaceholder(L"输入路径后回车");
            editor_->SetWidth(0.0f);
            editor_->SetMinWidth(0.0f);
            editor_->SetHeight(32.0f);
            editor_->SetFillWidth(true);
            editor_->SetEditVisible(false);
            editor_->SetAccessibleName(L"编辑路径");
            crumbCard_->SetHeight(32.0f);
            crumbCard_->SetPadding(3.0f);
            crumbCard_->SetCornerRadius(6.0f);
            crumbCard_->SetBackgroundColor(theme.Get(ThemeRole::Surface));
            crumbCard_->SetBorderColor(theme.Get(ThemeRole::Border));
            crumbCard_->SetFillWidth(true);
            crumbCard_->SetBleed(4.0f);
            crumbRow_->SetSpacing(2.0f);
            crumbRow_->SetCrossAlign(LayoutAlignment::Center);
            crumbCard_->SetContent(crumbRow_);
            AddChild(editor_, 0, 0, 1, 1);
            AddChild(crumbCard_, 0, 0, 1, 1);
            Connect(editor_->ReturnPressed, [this] { FinishEdit(true); });
            Connect(editor_->Blurred, [this] { if (editing_) FinishEdit(true); });
            Connect(editor_->KeyDown, [this](WPARAM key, LPARAM) {
                if (key == VK_ESCAPE) FinishEdit(false);
            });
            editor_->TextChanged.connect([this](const std::wstring&) { editor_->SetError(false); });
        }
        void SetPath(const std::vector<std::wstring>& parts) {
            parts_ = parts;
            targets_.clear();
            path_.clear();
            for (size_t i = 0; i < parts_.size(); ++i) {
                const std::vector<std::wstring> prefix(parts_.begin(), parts_.begin() + (ptrdiff_t)i + 1);
                const std::wstring target = pathFormatter_ ? pathFormatter_(prefix) : std::wstring{};
                targets_.push_back(target.empty() ? parts_[i] : target);
            }
            path_ = targets_.empty() ? std::wstring{} : targets_.back();
            BuildSegments(arrangedWidth_);
            PathChanged.Fire(path_);
            InvalidateLayout();
            RequestRepaint();
        }
        void SetPathText(const std::wstring& text) {
            SetPath(pathParser_ ? pathParser_(text) : std::vector<std::wstring>{ text });
        }
        void SetPathString(const std::wstring& path, wchar_t separator = L'\\') {
            if (separator == L'\\') {
                SetPathText(path);
                return;
            }
            std::vector<std::wstring> parts;
            std::wstring current;
            for (wchar_t c : path) {
                if (c == separator || c == L'/') {
                    if (!current.empty()) { parts.push_back(current); current.clear(); }
                }
                else current.push_back(c);
            }
            if (!current.empty()) parts.push_back(current);
            if (parts.empty()) parts.push_back(path);
            SetPath(parts);
        }
        void ArrangeOverride(const Rect& finalRect) override {
            if (fabs(finalRect.width - arrangedWidth_) > 1.0f) {
                arrangedWidth_ = finalRect.width;
                BuildSegments(arrangedWidth_);
            }
            GridLayout::ArrangeOverride(finalRect);
        }
        const std::wstring& GetPath() const { return path_; }
        const std::wstring& GetPathText() const { return path_; }
        void SetPathCodec(PathParser parser, PathFormatter formatter) {
            pathParser_ = std::move(parser);
            pathFormatter_ = std::move(formatter);
        }
        void SetLeadingIcon(Icon icon, float size = 14.0f) {
            leadingTextMode_ = false;
            leadingIcon_ = icon;
            leadingIconSize_ = max(1.0f, size);
            leadingWidth_ = 26.0f;
            BuildSegments(arrangedWidth_);
            InvalidateLayout();
            RequestRepaint();
        }
        void SetLeadingText(std::wstring text) {
            leadingTextMode_ = true;
            leadingText_ = std::move(text);
            auto probe = std::make_shared<Label>(leadingText_);
            leadingWidth_ = max(26.0f, MeasureTextWidth(leadingText_, probe->GetEffectiveFontSpec()) + 12.0f);
            BuildSegments(arrangedWidth_);
            InvalidateLayout();
            RequestRepaint();
        }
        void SetPathValidator(std::function<bool(const std::wstring&)> validator) {
            validator_ = std::move(validator);
        }
        bool IsError() const { return editor_->IsError(); }
        bool ValidatePath(const std::wstring& value) const { return PathAccepted(Trim(value)); }
        void SetEditable(bool editable) {
            editable_ = editable;
            if (!editable_) CancelEdit();
            BuildSegments(arrangedWidth_);
            RequestRepaint();
        }
        bool IsEditable() const { return editable_; }
        bool IsEditing() const { return editing_; }
        void BeginEdit() {
            if (!editable_ || editing_) return;
            editing_ = true;
            editor_->SetText(path_);
            editor_->SetSelection(0, (int)editor_->GetText().size());
            crumbCard_->SetVisible(false);
            editor_->SetEditVisible(true);
            editor_->SetError(false);
            if (Window* window = GetWindow()) window->FocusElement(editor_.get());
            else editor_->Focus();
            InvalidateLayout();
            RequestRepaint();
        }
        void CommitEdit() { FinishEdit(true); }
        void CancelEdit() { FinishEdit(false); }
        std::shared_ptr<TextBox> GetEditor() const { return editor_; }
        void NavigateTo(int index) {
            if (index < 0 || index >= (int)targets_.size()) return;
            const std::vector<std::wstring> prefix(parts_.begin(), parts_.begin() + (ptrdiff_t)index + 1);
            SetPath(prefix);
            Navigate.Fire(index);
        }
    };

    class Badge : public Label {
    public:
        Badge() {
            SetPadding(6.0f);
            SetBackgroundCornerRadius(14.0f);
            SetAlignment(HAlign::Center, VAlign::Center);
        }
        void SetCount(int count) {
            SetVisible(count > 0);
            SetText(count > 99 ? L"99+" : std::to_wstring(count));
            SetBackgroundColor(Color::FromArgb(255, 217, 41, 31));
            SetTextColor(Color::FromArgb(255, 255, 255, 255));
        }
        void SetStatus(const std::wstring& text, Color color) {
            SetText(text);
            SetBackgroundColor(color);
            SetVisible(true);
        }
    };

    class Tag : public RowBox {
        std::shared_ptr<Button> label_;
    public:
        ZSignal<> Removed;
        ZSignal<bool> SelectionChanged;
        explicit Tag(std::wstring text) {
            label_ = std::make_shared<Button>(text);
            label_->SetAutoSizeToText(false);
            label_->SetWidth(0.0f);
            label_->SetFillWidth(true);
            label_->SetCheckable(true);
            Connect(label_->Toggled, [this](bool on) { SelectionChanged.Fire(on); });
            auto remove = std::make_shared<Button>(L"×");
            remove->SetWidth(32.0f);
            remove->SetAccessibleName(L"删除 " + text);
            Connect(remove->Clicked, [this] {
                SetVisible(false);
                Removed.Fire();
            });
            SetSpacing(2.0f);
            AddChild(label_);
            AddChild(remove);
        }
        void SetSelected(bool on) { label_->SetChecked(on); }
        bool IsSelected() const { return label_->IsChecked(); }
    };

    namespace detail {
        inline std::shared_ptr<NumberBox> IntegerField(
            const wchar_t* name, int low, int high, float width = 80.0f) {
            auto field = std::make_shared<NumberBox>();
            field->SetDecimals(0);
            field->SetStep(1.0);
            field->SetRange(low, high);
            field->SetWidth(width);
            field->SetHeight(34.0f);
            field->SetAccessibleName(name);
            return field;
        }
    }

    class Pagination : public RowBox {
        std::shared_ptr<Button> prev_ = std::make_shared<Button>(L"<");
        std::shared_ptr<Button> next_ = std::make_shared<Button>(L">");
        std::shared_ptr<NumberBox> number_ = detail::IntegerField(L"Page", 1, 1, 96.0f);
        std::shared_ptr<Label> total_ = std::make_shared<Label>();
        int page_ = 1, count_ = 1;
    public:
        ZSignal<int> PageChanged;
        explicit Pagination(int total = 1) {
            SetSpacing(6.0f);
            SetHeight(36.0f);
            SetCrossAlign(LayoutAlignment::Center);
            prev_->SetWidth(40.0f);
            next_->SetWidth(40.0f);
            AddChild(prev_);
            AddChild(number_);
            AddChild(total_);
            AddChild(next_);
            Connect(prev_->Clicked, [this] { GoTo(page_ - 1); });
            Connect(next_->Clicked, [this] { GoTo(page_ + 1); });
            Connect(number_->ValueChanged, [this](double value) { GoTo((int)lround(value)); });
            SetPageCount(total);
        }
        void SetPageCount(int count) {
            count_ = max(1, count);
            number_->SetRange(1, count_);
            total_->SetText(L"/ " + std::to_wstring(count_));
            GoTo(page_);
        }
        void GoTo(int page) {
            const int last = page_;
            page_ = clamp(page, 1, count_);
            number_->SetValue(page_, false);
            prev_->SetEnabled(page_ > 1);
            next_->SetEnabled(page_ < count_);
            if (last != page_) PageChanged.Fire(page_);
        }
        int CurrentPage() const { return page_; }
    };

    class SegmentedControl : public RowBox {
        std::vector<std::shared_ptr<Button>> buttons_;
        int selected_ = -1;
    public:
        ZSignal<int> SelectionChanged;
        void SetItems(const std::vector<std::wstring>& names) {
            ClearChildren();
            buttons_.clear();
            selected_ = -1;
            SetSpacing(3.0f);
            for (int i = 0; i < (int)names.size(); ++i) {
                auto button = std::make_shared<Button>(names[(size_t)i]);
                button->SetCheckable(true);
                Connect(button->Clicked, [this, i] { Select(i); });
                buttons_.push_back(button);
                AddChild(button);
            }
            if (!names.empty()) Select(0);
        }
        int Selected() const { return selected_; }
        void Select(int index) {
            if (index < 0 || index >= (int)buttons_.size()) return;
            const int old = selected_;
            selected_ = index;
            for (int i = 0; i < (int)buttons_.size(); ++i)
                buttons_[(size_t)i]->SetChecked(index == i);
            if (old != index) SelectionChanged.Fire(index);
        }
    };

    class Rating : public RowBox {
        int value_ = 0;
        std::vector<std::shared_ptr<Button>> buttons_;
    public:
        ZSignal<int> ValueChanged;
        explicit Rating(int count = 5) {
            SetHeight(34.0f);
            SetSpacing(3.0f);
            for (int i = 1; i <= clamp(count, 1, 20); ++i) {
                auto button = std::make_shared<Button>(L"");
                button->SetWidth(36.0f);
                button->SetIcon(Icon::Favorite, 16.0f);
                button->SetCheckable(true);
                button->SetAccessibleName(std::to_wstring(i));
                Connect(button->Clicked, [this, i] { SetValue(i); });
                AddChild(button);
                buttons_.push_back(button);
            }
        }
        void SetValue(int value) {
            const int old = value_;
            value_ = clamp(value, 0, (int)buttons_.size());
            for (int i = 0; i < (int)buttons_.size(); ++i)
                buttons_[(size_t)i]->SetChecked(i < value_);
            if (old != value_) ValueChanged.Fire(value_);
        }
        int GetValue() const { return value_; }
    };

    class Skeleton : public Label {
        float phase_ = 0.0f;
    public:
        Skeleton() {
            SetHeight(24.0f);
            SetBackgroundCornerRadius(6.0f);
            SetBackgroundColor(Color::FromArgb(50, 128, 140, 153));
        }
        bool HasActiveAnimation() const override { return IsVisible(); }
        void UpdateAnimation(float dt) override {
            if (!HasActiveAnimation()) return;
            phase_ = fmodf(phase_ + dt * 4.0f, 6.283185f);
            SetBackgroundColor(Color::FromArgb(
                (int)(round(48 + 18 * sinf(phase_))), 128, 140, 153));
        }
    };

    class DatePicker : public RowBox {
    public:
        enum class ViewMode { Days, Months, Years };
        enum class SelectionPrecision { Year, Month, Day };
        inline static float DefaultViewAnimationDuration = 0.22f;
    private:
        class DateBody final : public ColumnBox {
        public:
            Size MeasureOverride(const Size& available) override {
                const auto& children = GetChildren();
                const float width = width_ > 0.0f ? width_ : available.width;
                float toolbarHeight = 32.0f;
                if (!children.empty() && children[0])
                    toolbarHeight = children[0]->Measure(Size(width, FLT_MAX)).height;
                for (size_t index = 1; index < children.size(); ++index)
                    if (children[index]) children[index]->Measure(Size(width, 232.0f));
                return Size(width, toolbarHeight + 8.0f + 232.0f);
            }
            void ArrangeOverride(const Rect& finalRect) override {
                UIElement::ArrangeOverride(finalRect);
                const auto& children = GetChildren();
                if (children.empty() || !children[0]) return;
                const float toolbarHeight = children[0]->Measure(
                    Size(finalRect.width, FLT_MAX)).height;
                children[0]->Arrange(Rect(finalRect.x, finalRect.y,
                    finalRect.width, toolbarHeight));
                const Rect layer(finalRect.x, finalRect.y + toolbarHeight + 8.0f,
                    finalRect.width, 232.0f);
                for (size_t index = 1; index < children.size(); ++index)
                    if (children[index] && children[index]->IsVisible())
                        children[index]->Arrange(layer);
            }
        };
        class AnimatedGrid final : public GridLayout {
        public:
            float transitionOffsetX = 0.0f;
            float transitionOffsetY = 0.0f;
            float transitionScale = 1.0f;
            std::function<void(float)> onUpdate;
            std::function<bool()> onActive;
            D2D1::Matrix3x2F GetChildRenderTransform(UIElement*) const override {
                D2D1::Matrix3x2F transform =
                    D2D1::Matrix3x2F::Translation(transitionOffsetX, transitionOffsetY);
                if (fabs(transitionScale - 1.0f) > 0.0001f) {
                    const Rect bounds = GetArrangedRect();
                    transform = D2D1::Matrix3x2F::Scale(transitionScale, transitionScale,
                        D2D1::Point2F(bounds.x + bounds.width * 0.5f,
                            bounds.y + bounds.height * 0.5f)) * transform;
                }
                return transform;
            }
            void UpdateAnimation(float dt) override {
                GridLayout::UpdateAnimation(dt);
                if (IsVisible() && onUpdate) onUpdate(dt);
            }
            bool HasActiveAnimation() const override {
                return GridLayout::HasActiveAnimation() ||
                    (IsVisible() && onActive && onActive());
            }
            std::optional<D2D1_RECT_F> GetClipRect() const override {
                return arrangedRect_.ToD2D();
            }
        };
        std::shared_ptr<Button> display_ = std::make_shared<Button>();
        std::shared_ptr<Flyout> popup_ = std::make_shared<Flyout>();
        std::shared_ptr<Button> previous_ = std::make_shared<Button>(L"<");
        std::shared_ptr<Button> header_ = std::make_shared<Button>();
        std::shared_ptr<Button> next_ = std::make_shared<Button>(L">");
        std::shared_ptr<DateBody> body_ = std::make_shared<DateBody>();
        std::shared_ptr<AnimatedGrid> daysGrid_ = std::make_shared<AnimatedGrid>();
        std::shared_ptr<AnimatedGrid> monthsGrid_ = std::make_shared<AnimatedGrid>();
        std::shared_ptr<AnimatedGrid> yearsGrid_ = std::make_shared<AnimatedGrid>();
        std::shared_ptr<AnimatedGrid> snapshotGrid_ = std::make_shared<AnimatedGrid>();
        std::shared_ptr<AnimatedGrid> yearInputGrid_ = std::make_shared<AnimatedGrid>();
        std::shared_ptr<NumberBox> yearInput_ = std::make_shared<NumberBox>();
        std::shared_ptr<Button> yearInputCancel_ = std::make_shared<Button>(L"取消");
        std::shared_ptr<Button> yearInputApply_ = std::make_shared<Button>(L"应用");
        std::vector<std::shared_ptr<Label>> weekdayLabels_;
        std::vector<std::shared_ptr<Button>> dayButtons_;
        std::vector<std::shared_ptr<Button>> monthButtons_;
        std::vector<std::shared_ptr<Button>> yearButtons_;
        SYSTEMTIME date_{};
        SYSTEMTIME minDate_{};
        SYSTEMTIME maxDate_{};
        bool limitsEnabled_ = false;
        SelectionPrecision precision_ = SelectionPrecision::Day;
        uint64_t revision_ = 0;
        int viewYear_ = 0, viewMonth_ = 1, yearPageStart_ = 2000, dayOffset_ = 0;
        ViewMode mode_ = ViewMode::Days;
        float viewAnimationDuration_ = DefaultViewAnimationDuration;
        float viewAnimationProgress_ = 1.0f;
        float viewAnimationStartX_ = 0.0f;
        float viewAnimationStartY_ = 0.0f;
        float viewAnimationStartScale_ = 1.0f;
        int viewAnimationDirection_ = 1;
        bool viewAnimationActive_ = false;
        ViewMode displayedMode_ = ViewMode::Days;
        ViewMode transitionFromMode_ = ViewMode::Days;
        bool slideFromSnapshot_ = false;
        bool yearInputVisible_ = false;

        static int DateKey(int year, int month, int day) {
            return year * 10000 + month * 100 + day;
        }
        int EffectivePrecisionValue(SelectionPrecision precision) const {
            return precision == SelectionPrecision::Year ? 0
                : precision == SelectionPrecision::Month ? 1 : 2;
        }
        void NormalizePrecision(int& year, int& month, int& day) const {
            if (precision_ == SelectionPrecision::Year) {
                month = 1;
                day = 1;
            }
            else if (precision_ == SelectionPrecision::Month) {
                day = 1;
            }
            if (limitsEnabled_) {
                const int key = DateKey(year, month, day);
                if (key < DateKey(minDate_.wYear, minDate_.wMonth, minDate_.wDay)) {
                    year = minDate_.wYear;
                    month = minDate_.wMonth;
                    day = minDate_.wDay;
                }
                else if (key > DateKey(maxDate_.wYear, maxDate_.wMonth, maxDate_.wDay)) {
                    year = maxDate_.wYear;
                    month = maxDate_.wMonth;
                    day = maxDate_.wDay;
                }
            }
        }
        std::wstring DisplayText(const SYSTEMTIME& date) const {
            wchar_t text[32]{};
            if (precision_ == SelectionPrecision::Year)
                swprintf_s(text, L"%04d年", date.wYear);
            else if (precision_ == SelectionPrecision::Month)
                swprintf_s(text, L"%04d年%02d月", date.wYear, date.wMonth);
            else
                swprintf_s(text, L"%04d年%02d月%02d日",
                    date.wYear, date.wMonth, date.wDay);
            return text;
        }
        bool InLimits(int year, int month, int day) const {
            if (!limitsEnabled_) return true;
            const int key = DateKey(year, month, day);
            return key >= DateKey(minDate_.wYear, minDate_.wMonth, minDate_.wDay) &&
                key <= DateKey(maxDate_.wYear, maxDate_.wMonth, maxDate_.wDay);
        }
        bool MonthAllowed(int year, int month) const {
            if (!limitsEnabled_) return true;
            return DateKey(year, month, Days(year, month)) >=
                    DateKey(minDate_.wYear, minDate_.wMonth, minDate_.wDay) &&
                DateKey(year, month, 1) <=
                    DateKey(maxDate_.wYear, maxDate_.wMonth, maxDate_.wDay);
        }
        bool YearAllowed(int year) const {
            return !limitsEnabled_ ||
                (year >= minDate_.wYear && year <= maxDate_.wYear);
        }
        static Color Alpha(Color color, float alpha) {
            color.a = alpha;
            return color;
        }
        static void StyleCell(Button& button, bool selected) {
            const Theme& theme = ThemeManager::AppTheme();
            if (selected) {
                button.SetColors(theme.Get(ThemeRole::Accent),
                    theme.Get(ThemeRole::AccentHover),
                    theme.Get(ThemeRole::AccentPressed));
                button.SetTextColor(theme.Get(ThemeRole::TextOnAccent));
            }
            else {
                button.SetColors(Color(0.0f, 0.0f, 0.0f, 0.0f),
                    Alpha(theme.Get(ThemeRole::Accent), 0.13f),
                    Alpha(theme.Get(ThemeRole::Accent), 0.24f));
                button.SetTextColor(theme.Get(ThemeRole::Text));
            }
        }
        static void StyleBlank(Button& button) {
            const Color clear(0.0f, 0.0f, 0.0f, 0.0f);
            button.SetColors(clear, clear, clear);
            button.SetTextColor(clear);
        }
        void ApplyViewAlpha(float progress) {
            progress = clamp(progress, 0.0f, 1.0f);
            const float eased = progress * progress * (3.0f - 2.0f * progress);
            auto applyElement = [&](const std::shared_ptr<UIElement>& element, float alpha) {
                if (!element) return;
                element->SetStyleValue(StyleTokens::Opacity, alpha);
                element->RequestRepaint();
            };
            const float remaining = 1.0f - eased;
            const float offsetX = viewAnimationStartX_ * remaining;
            const float offsetY = viewAnimationStartY_ * remaining;
            const float scale = viewAnimationStartScale_ +
                (1.0f - viewAnimationStartScale_) * eased;
            auto gridFor = [&](ViewMode mode) -> std::shared_ptr<AnimatedGrid> {
                return mode == ViewMode::Days ? daysGrid_
                    : mode == ViewMode::Months ? monthsGrid_ : yearsGrid_;
            };
            for (auto& grid : { daysGrid_, monthsGrid_, yearsGrid_ }) {
                grid->transitionOffsetX = 0.0f;
                grid->transitionOffsetY = 0.0f;
                grid->transitionScale = 1.0f;
            }
            snapshotGrid_->transitionOffsetX = 0.0f;
            snapshotGrid_->transitionOffsetY = 0.0f;
            snapshotGrid_->transitionScale = 1.0f;
            yearInputGrid_->transitionOffsetX = 0.0f;
            yearInputGrid_->transitionOffsetY = 0.0f;
            yearInputGrid_->transitionScale = 1.0f;
            auto incomingGrid = gridFor(mode_);
            if (yearInputVisible_) {
                yearInputGrid_->transitionOffsetX = offsetX;
                yearInputGrid_->transitionOffsetY = offsetY;
                yearInputGrid_->transitionScale = scale;
                return;
            }
            incomingGrid->transitionOffsetX = offsetX;
            incomingGrid->transitionOffsetY = offsetY;
            incomingGrid->transitionScale = scale;

            auto applyMode = [&](ViewMode mode, bool outgoing, float uniformAlpha = -1.0f) {
                auto apply = [&](const std::shared_ptr<UIElement>& element, float order) {
                    if (!element) return;
                    const float alpha = uniformAlpha >= 0.0f
                        ? uniformAlpha
                        : (outgoing
                            ? clamp(1.0f - eased, 0.0f, 1.0f)
                            : clamp((eased - order * 0.18f) / 0.82f, 0.0f, 1.0f));
                    applyElement(element, alpha);
                    element->SetHitTestVisible(!outgoing);
                    if (auto button = dynamic_cast<Button*>(element.get()))
                        applyElement(button->GetLabel(), alpha);
                };
                if (mode == ViewMode::Days) {
                    for (int index = 0; index < (int)weekdayLabels_.size(); ++index)
                        apply(weekdayLabels_[(size_t)index],
                            viewAnimationDirection_ >= 0 ? index / 7.0f : 1.0f - index / 7.0f);
                    for (int index = 0; index < (int)dayButtons_.size(); ++index) {
                        const float order = viewAnimationDirection_ >= 0
                            ? index / 42.0f : 1.0f - index / 42.0f;
                        apply(dayButtons_[(size_t)index], order);
                    }
                }
                else {
                    auto& buttons = mode == ViewMode::Months ? monthButtons_ : yearButtons_;
                    for (int index = 0; index < (int)buttons.size(); ++index) {
                        const float order = viewAnimationDirection_ >= 0
                            ? index / 12.0f : 1.0f - index / 12.0f;
                        apply(buttons[(size_t)index], order);
                    }
                }
            };
            if (slideFromSnapshot_) {
                incomingGrid->transitionOffsetX = offsetX;
                applyMode(mode_, false, 1.0f);
                snapshotGrid_->transitionOffsetX = -viewAnimationStartX_ * eased;
                for (UIElement* child : snapshotGrid_->GetChildren()) {
                    if (!child) continue;
                    child->SetStyleValue(StyleTokens::Opacity, 1.0f);
                    child->SetHitTestVisible(false);
                    child->RequestRepaint();
                }
                return;
            }
            applyMode(mode_, false);
            if (viewAnimationActive_ && transitionFromMode_ != mode_) {
                auto outgoingGrid = gridFor(transitionFromMode_);
                outgoingGrid->transitionOffsetX = -viewAnimationStartX_ * eased;
                outgoingGrid->transitionOffsetY = -viewAnimationStartY_ * eased;
                if (viewAnimationStartScale_ > 1.0f)
                    outgoingGrid->transitionScale =
                        1.0f - (viewAnimationStartScale_ - 1.0f) * 0.65f * eased;
                else if (viewAnimationStartScale_ < 1.0f)
                    outgoingGrid->transitionScale =
                        1.0f + (1.0f - viewAnimationStartScale_) * 0.35f * eased;
                applyMode(transitionFromMode_, true);
            }
        }
        void SetYearInputHitTest(bool enabled) {
            std::function<void(UIElement*)> apply = [&](UIElement* element) {
                if (!element) return;
                element->SetHitTestVisible(enabled);
                for (UIElement* child : element->GetChildren()) apply(child);
            };
            apply(yearInputGrid_.get());
        }
        void Render(bool animate = false, int direction = 1,
                    float startOffsetX = 0.0f, float startOffsetY = 0.0f,
                    float startScale = 1.0f) {
            yearInputVisible_ = false;
            yearInputGrid_->SetVisible(false);
            SetYearInputHitTest(false);
            const Theme& theme = ThemeManager::AppTheme();
            header_->SetText(mode_ == ViewMode::Days
                ? std::to_wstring(viewYear_) + L"年" + std::to_wstring(viewMonth_) + L"月 ▾"
                : mode_ == ViewMode::Months
                    ? std::to_wstring(viewYear_) + L"年 ▾"
                    : std::to_wstring(yearPageStart_) + L" - " +
                        std::to_wstring(yearPageStart_ + 11));
            header_->SetAccessibleName(mode_ == ViewMode::Years
                ? L"输入年份" : L"切换月或年视图");
            StyleCell(*header_, false);
            StyleCell(*previous_, false);
            StyleCell(*next_, false);
            previous_->SetEnabled(CanStep(-1));
            next_->SetEnabled(CanStep(1));
            for (auto& label : weekdayLabels_)
                label->SetTextColor(theme.Get(ThemeRole::TextSecondary));
            const bool runAnimation = animate && viewAnimationDuration_ > 0.001f;
            if (runAnimation) {
                if (!viewAnimationActive_) transitionFromMode_ = displayedMode_;
            }
            else {
                transitionFromMode_ = mode_;
            }
            const bool keepOutgoing = runAnimation && transitionFromMode_ != mode_;
            daysGrid_->SetVisible(mode_ == ViewMode::Days ||
                (keepOutgoing && transitionFromMode_ == ViewMode::Days));
            monthsGrid_->SetVisible(mode_ == ViewMode::Months ||
                (keepOutgoing && transitionFromMode_ == ViewMode::Months));
            yearsGrid_->SetVisible(mode_ == ViewMode::Years ||
                (keepOutgoing && transitionFromMode_ == ViewMode::Years));
            if (mode_ == ViewMode::Days) {
                const int priorYear = viewYear_ - 1;
                int firstOrdinal = priorYear + priorYear / 4 - priorYear / 100 +
                    priorYear / 400 + 1;
                for (int priorMonth = 1; priorMonth < viewMonth_; ++priorMonth)
                    firstOrdinal += Days(viewYear_, priorMonth);
                dayOffset_ = firstOrdinal % 7;
                const int days = Days(viewYear_, viewMonth_);
                for (int index = 0; index < (int)dayButtons_.size(); ++index) {
                    const int day = index - dayOffset_ + 1;
                    auto& button = dayButtons_[(size_t)index];
                    const bool valid = day >= 1 && day <= days &&
                        InLimits(viewYear_, viewMonth_, day);
                    button->SetText(valid ? std::to_wstring(day) : L"");
                    button->SetEnabled(true);
                    const bool selected = valid &&
                        (precision_ == SelectionPrecision::Year
                            ? viewYear_ == date_.wYear
                            : precision_ == SelectionPrecision::Month
                                ? viewYear_ == date_.wYear && viewMonth_ == date_.wMonth
                                : viewYear_ == date_.wYear && viewMonth_ == date_.wMonth &&
                                    day == date_.wDay);
                    if (valid) StyleCell(*button, selected);
                    else StyleBlank(*button);
                    button->SetAccessibleName(valid
                        ? std::to_wstring(viewYear_) + L"年" +
                            std::to_wstring(viewMonth_) + L"月" +
                            std::to_wstring(day) + L"日"
                        : L"");
                }
            }
            else if (mode_ == ViewMode::Months) {
                for (int index = 0; index < 12; ++index) {
                    auto& button = monthButtons_[(size_t)index];
                    const bool allowed = MonthAllowed(viewYear_, index + 1);
                    button->SetEnabled(true);
                    if (allowed) StyleCell(*button,
                        (precision_ == SelectionPrecision::Year
                            ? false
                            : viewYear_ == date_.wYear && index + 1 == date_.wMonth));
                    else StyleBlank(*button);
                }
            }
            else {
                for (int index = 0; index < 12; ++index) {
                    const int year = yearPageStart_ + index;
                    auto& button = yearButtons_[(size_t)index];
                    const bool allowed = year <= 9999 && YearAllowed(year);
                    button->SetEnabled(true);
                    button->SetText(allowed ? std::to_wstring(year) : L"");
                    if (allowed) StyleCell(*button, year == date_.wYear);
                    else StyleBlank(*button);
                    button->SetAccessibleName(std::to_wstring(year) + L"年");
                }
            }
            body_->InvalidateLayout();
            if (runAnimation) {
                viewAnimationDirection_ = direction >= 0 ? 1 : -1;
                viewAnimationStartX_ = startOffsetX;
                viewAnimationStartY_ = startOffsetY;
                viewAnimationStartScale_ = startScale;
                viewAnimationProgress_ = 0.0f;
                viewAnimationActive_ = true;
                ApplyViewAlpha(viewAnimationProgress_);
            }
            else {
                viewAnimationActive_ = false;
                viewAnimationProgress_ = 1.0f;
                viewAnimationStartX_ = 0.0f;
                viewAnimationStartY_ = 0.0f;
                viewAnimationStartScale_ = 1.0f;
                transitionFromMode_ = mode_;
                displayedMode_ = mode_;
                ApplyViewAlpha(viewAnimationProgress_);
            }
            RequestRepaint();
        }
        bool AdvanceViewAnimation(float dt) {
            if (!viewAnimationActive_) return false;
            if (viewAnimationDuration_ <= 0.001f) {
                FinishViewTransition();
                return false;
            }
            viewAnimationProgress_ = min(1.0f,
                viewAnimationProgress_ + max(0.0f, dt) / viewAnimationDuration_);
            ApplyViewAlpha(viewAnimationProgress_);
            if (viewAnimationProgress_ >= 1.0f) {
                viewAnimationActive_ = false;
                transitionFromMode_ = mode_;
                displayedMode_ = mode_;
                daysGrid_->SetVisible(!yearInputVisible_ && mode_ == ViewMode::Days);
                monthsGrid_->SetVisible(!yearInputVisible_ && mode_ == ViewMode::Months);
                yearsGrid_->SetVisible(!yearInputVisible_ && mode_ == ViewMode::Years);
                yearInputGrid_->SetVisible(yearInputVisible_);
                SetYearInputHitTest(yearInputVisible_);
                if (snapshotGrid_->GetParent() == body_.get())
                    body_->RemoveChild(snapshotGrid_);
                slideFromSnapshot_ = false;
                ApplyViewAlpha(1.0f);
            }
            return viewAnimationActive_;
        }
        void SyncView(bool animate = false) {
            viewYear_ = date_.wYear;
            viewMonth_ = date_.wMonth;
            yearPageStart_ = min((viewYear_ / 12) * 12, 9988);
            mode_ = precision_ == SelectionPrecision::Year ? ViewMode::Years
                : precision_ == SelectionPrecision::Month ? ViewMode::Months
                : ViewMode::Days;
            Render(animate, 1, 0.0f, 0.0f, 0.92f);
        }
        void FinishViewTransition() {
            slideFromSnapshot_ = false;
            viewAnimationActive_ = false;
            viewAnimationProgress_ = 1.0f;
            transitionFromMode_ = mode_;
            displayedMode_ = mode_;
            yearInputVisible_ = false;
            daysGrid_->SetVisible(mode_ == ViewMode::Days);
            monthsGrid_->SetVisible(mode_ == ViewMode::Months);
            yearsGrid_->SetVisible(mode_ == ViewMode::Years);
            yearInputGrid_->SetVisible(false);
            SetYearInputHitTest(false);
            if (snapshotGrid_->GetParent() == body_.get())
                body_->RemoveChild(snapshotGrid_);
            ApplyViewAlpha(1.0f);
        }
        void ClosePopup() {
            FinishViewTransition();
            popup_->Hide();
        }
        bool CanStep(int direction) const {
            if (mode_ == ViewMode::Days) {
                int year = viewYear_, month = viewMonth_ + direction;
                if (month > 12) { month = 1; ++year; }
                if (month < 1) { month = 12; --year; }
                return year >= 1 && year <= 9999 && MonthAllowed(year, month);
            }
            if (mode_ == ViewMode::Months) {
                const int year = viewYear_ + direction;
                return year >= 1 && year <= 9999 && YearAllowed(year);
            }
            int page = clamp(yearPageStart_ + direction * 12, 0, 9988);
            if (limitsEnabled_) {
                const int lowPage = min((minDate_.wYear / 12) * 12, 9988);
                const int highPage = min((maxDate_.wYear / 12) * 12, 9988);
                if (page < lowPage || page > highPage) return false;
            }
            return page != yearPageStart_;
        }
        void ApplyStepModel(int direction) {
            if (mode_ == ViewMode::Days) {
                int year = viewYear_, month = viewMonth_ + direction;
                if (month > 12) { month = 1; ++year; }
                if (month < 1) { month = 12; --year; }
                year = clamp(year, 1, 9999);
                if (MonthAllowed(year, month)) {
                    viewYear_ = year;
                    viewMonth_ = month;
                }
            }
            else if (mode_ == ViewMode::Months) {
                const int year = clamp(viewYear_ + direction, 1, 9999);
                if (YearAllowed(year)) viewYear_ = year;
            }
            else {
                int page = clamp(yearPageStart_ + direction * 12, 0, 9988);
                if (limitsEnabled_) {
                    const int lowPage = min((minDate_.wYear / 12) * 12, 9988);
                    const int highPage = min((maxDate_.wYear / 12) * 12, 9988);
                    page = clamp(page, lowPage, highPage);
                }
                yearPageStart_ = page;
            }
        }
        bool ParseYearInput(int& year) const {
            const std::wstring text = yearInput_->GetTextBox()->GetText();
            size_t i = (!text.empty() && text[0] == L'+') ? 1 : 0;
            if (i == text.size()) return false;
            for (size_t index = i; index < text.size(); ++index)
                if (text[index] < L'0' || text[index] > L'9') return false;
            wchar_t* end = nullptr;
            const long parsed = wcstol(text.c_str(), &end, 10);
            if (!end || end != text.c_str() + text.size()) return false;
            const int low = limitsEnabled_ ? minDate_.wYear : 1;
            const int high = limitsEnabled_ ? maxDate_.wYear : 9999;
            if (parsed < low || parsed > high) return false;
            year = (int)parsed;
            return true;
        }
        void ValidateYearInput() {
            int year = 0;
            const bool valid = ParseYearInput(year);
            yearInput_->SetError(!valid);
            yearInputApply_->SetEnabled(valid);
        }
        void ShowYearInput() {
            if (mode_ != ViewMode::Years) return;
            if (viewAnimationActive_) FinishViewTransition();
            const int low = limitsEnabled_ ? minDate_.wYear : 1;
            const int high = limitsEnabled_ ? maxDate_.wYear : 9999;
            yearInput_->SetRange(low, high);
            yearInput_->SetValue(clamp(viewYear_, low, high), false);
            yearInput_->SetError(false);
            yearInputApply_->SetEnabled(true);
            yearInputVisible_ = true;
            daysGrid_->SetVisible(false);
            monthsGrid_->SetVisible(false);
            yearsGrid_->SetVisible(false);
            yearInputGrid_->SetVisible(true);
            SetYearInputHitTest(true);
            body_->InvalidateLayout();
            body_->MarkChildrenDirty();
            viewAnimationDirection_ = 1;
            viewAnimationStartX_ = 0.0f;
            viewAnimationStartY_ = 0.0f;
            viewAnimationStartScale_ = 0.94f;
            viewAnimationActive_ = viewAnimationDuration_ > 0.001f;
            viewAnimationProgress_ = viewAnimationActive_ ? 0.0f : 1.0f;
            ApplyViewAlpha(viewAnimationProgress_);
            RequestRepaint();
        }
        void ApplyYearInput() {
            int year = 0;
            if (!ParseYearInput(year)) {
                ValidateYearInput();
                return;
            }
            viewYear_ = year;
            yearPageStart_ = min((viewYear_ / 12) * 12, 9988);
            yearInputVisible_ = false;
            yearInputGrid_->SetVisible(false);
            SetYearInputHitTest(false);
            if (precision_ == SelectionPrecision::Year) {
                SetDate(year, date_.wMonth, date_.wDay);
                ClosePopup();
                return;
            }
            mode_ = ViewMode::Months;
            Render(true, 1, 0.0f, 0.0f, 0.82f);
        }
        void BuildSlideSnapshot() {
            snapshotGrid_->ClearChildren();
            snapshotGrid_->transitionOffsetX = 0.0f;
            snapshotGrid_->transitionOffsetY = 0.0f;
            snapshotGrid_->transitionScale = 1.0f;
            snapshotGrid_->SetSpacing(
                mode_ == ViewMode::Days ? 2.0f : 6.0f,
                mode_ == ViewMode::Days ? 2.0f : 6.0f);
            const int columns = mode_ == ViewMode::Days ? 7 : 4;
            const int rows = mode_ == ViewMode::Days ? 7 : 3;
            snapshotGrid_->SetColumnCount(columns);
            snapshotGrid_->SetRowCount(rows);
            snapshotGrid_->SetHeight(232.0f);
            for (int col = 0; col < columns; ++col) snapshotGrid_->SetColumnStretch(col, 1.0f);
            for (int row = 0; row < rows; ++row) snapshotGrid_->SetRowStretch(row, 1.0f);
            auto copyButton = [&](const std::shared_ptr<Button>& source,
                                  int row, int col, float height) {
                auto button = std::make_shared<Button>(source->GetText());
                button->SetWidth(0.0f);
                button->SetFillWidth(true);
                button->SetHeight(height);
                button->SetAutoSizeToText(false);
                button->SetColors(source->GetNormalColor(), source->GetHoverColor(),
                    source->GetPressedColor());
                button->SetTextColor(source->GetTextColor());
                button->SetEnabled(source->IsEnabled());
                button->SetHitTestVisible(false);
                snapshotGrid_->AddChild(button, row, col, 1, 1);
            };
            if (mode_ == ViewMode::Days) {
                for (int col = 0; col < 7; ++col) {
                    auto source = weekdayLabels_[(size_t)col];
                    auto label = std::make_shared<Label>(source->GetText());
                    label->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
                    label->SetHeight(28.0f);
                    label->SetFontSize(12.0f);
                    label->SetTextColor(source->GetTextColor());
                    label->SetHitTestVisible(false);
                    snapshotGrid_->AddChild(label, 0, col, 1, 1);
                }
                for (int index = 0; index < (int)dayButtons_.size(); ++index)
                    copyButton(dayButtons_[(size_t)index], index / 7 + 1, index % 7, 32.0f);
            }
            else {
                auto& buttons = mode_ == ViewMode::Months ? monthButtons_ : yearButtons_;
                for (int index = 0; index < (int)buttons.size(); ++index)
                    copyButton(buttons[(size_t)index], index / 4, index % 4, 40.0f);
            }
            snapshotGrid_->SetVisible(true);
            body_->AddChild(snapshotGrid_);
            // 紧随其后的 ApplyViewAlpha 会立即遍历快照子项设置透明度与命中；
            // AddChild 只标脏 childrenView_，必须同步刷新，不能等下一帧。
            snapshotGrid_->RefreshChildren();
            body_->MarkChildrenDirty();
        }
        void Step(int direction) {
            if (viewAnimationActive_) return;
            if (viewAnimationDuration_ <= 0.001f) {
                ApplyStepModel(direction);
                Render();
                return;
            }
            if (mode_ != ViewMode::Years) {
                ApplyStepModel(direction);
                Render(true, direction,
                    direction >= 0 ? 36.0f : -36.0f, 0.0f, 1.0f);
                return;
            }
            BuildSlideSnapshot();
            ApplyStepModel(direction);
            slideFromSnapshot_ = true;
            transitionFromMode_ = mode_;
            viewAnimationActive_ = true;
            Render(true, direction, direction >= 0 ? 280.0f : -280.0f, 0.0f, 1.0f);
        }
    public:
        ZSignal<SYSTEMTIME> DateChanged;
        static int Days(int year, int month) {
            constexpr int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
            if (month < 1 || month > 12) return 0;
            return days[month - 1] +
                (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
        }
        DatePicker() {
            minDate_.wYear = 1; minDate_.wMonth = 1; minDate_.wDay = 1;
            maxDate_.wYear = 9999; maxDate_.wMonth = 12; maxDate_.wDay = 31;
            auto bind = [this](const std::shared_ptr<AnimatedGrid>& grid, ViewMode mode) {
                grid->onUpdate = [this, mode](float dt) {
                    if (mode_ == mode) AdvanceViewAnimation(dt);
                };
                grid->onActive = [this, mode]() {
                    return mode_ == mode && viewAnimationActive_;
                };
            };
            bind(daysGrid_, ViewMode::Days);
            bind(monthsGrid_, ViewMode::Months);
            bind(yearsGrid_, ViewMode::Years);
            SetSpacing(6.0f);
            SetHeight(38.0f);
            SetWidth(158.0f);
            display_->SetWidth(158.0f);
            display_->SetHeight(36.0f);
            display_->SetAutoSizeToText(false);
            display_->SetIcon(Icon::Calendar, 16.0f);
            display_->SetAccessibleName(L"选择日期");
            display_->SetToolTip(L"打开日期选择器");
            AddChild(display_);

            body_->SetWidth(280.0f);
            body_->SetSpacing(8.0f);
            auto toolbar = std::make_shared<GridLayout>();
            toolbar->SetColumnCount(3);
            toolbar->SetRowCount(1);
            toolbar->SetColumnStretch(1, 1.0f);
            toolbar->SetSpacing(4.0f, 0.0f);
            previous_->SetWidth(34.0f);
            previous_->SetHeight(32.0f);
            previous_->SetAutoSizeToText(false);
            previous_->SetAccessibleName(L"上个月或上一年");
            header_->SetHeight(32.0f);
            header_->SetFillWidth(true);
            header_->SetAutoSizeToText(false);
            header_->SetAccessibleName(L"切换月或年视图");
            next_->SetWidth(34.0f);
            next_->SetHeight(32.0f);
            next_->SetAutoSizeToText(false);
            next_->SetAccessibleName(L"下个月或下一年");
            toolbar->AddChild(previous_, 0, 0);
            toolbar->AddChild(header_, 0, 1);
            toolbar->AddChild(next_, 0, 2);
            body_->AddChild(toolbar);

            const wchar_t* weekdays[] = { L"日", L"一", L"二", L"三", L"四", L"五", L"六" };
            daysGrid_->SetColumnCount(7);
            daysGrid_->SetRowCount(7);
            daysGrid_->SetSpacing(2.0f, 2.0f);
            daysGrid_->SetHeight(232.0f);
            for (int col = 0; col < 7; ++col) {
                daysGrid_->SetColumnStretch(col, 1.0f);
                auto label = std::make_shared<Label>(weekdays[col]);
                label->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
                label->SetHeight(28.0f);
                label->SetFontSize(12.0f);
                label->SetTextColor(ThemeManager::AppTheme().Get(ThemeRole::TextSecondary));
                weekdayLabels_.push_back(label);
                daysGrid_->AddChild(label, 0, col, 1, 1);
            }
            for (int row = 0; row < 7; ++row) daysGrid_->SetRowStretch(row, 1.0f);
            for (int index = 0; index < 42; ++index) {
                auto button = std::make_shared<Button>();
                button->SetWidth(0.0f);
                button->SetFillWidth(true);
                button->SetAutoSizeToText(false);
                button->SetHeight(32.0f);
                dayButtons_.push_back(button);
                daysGrid_->AddChild(button, index / 7 + 1, index % 7, 1, 1);
                Connect(button->Clicked, [this, index] {
                    if (mode_ != ViewMode::Days) return;
                    const int day = index - dayOffset_ + 1;
                    if (day < 1 || day > Days(viewYear_, viewMonth_) ||
                        !InLimits(viewYear_, viewMonth_, day)) return;
                    SetDate(viewYear_, viewMonth_, day);
                    ClosePopup();
                });
            }

            for (auto* grid : { monthsGrid_.get(), yearsGrid_.get() }) {
                grid->SetColumnCount(4);
                grid->SetRowCount(3);
                grid->SetSpacing(6.0f, 6.0f);
                grid->SetHeight(232.0f);
                for (int col = 0; col < 4; ++col) grid->SetColumnStretch(col, 1.0f);
                for (int row = 0; row < 3; ++row) grid->SetRowStretch(row, 1.0f);
            }
            for (int index = 0; index < 12; ++index) {
                auto month = std::make_shared<Button>(std::to_wstring(index + 1) + L"月");
                month->SetWidth(0.0f);
                month->SetFillWidth(true);
                month->SetAutoSizeToText(false);
                month->SetHeight(40.0f);
                month->SetAccessibleName(std::to_wstring(index + 1) + L"月");
                monthButtons_.push_back(month);
                monthsGrid_->AddChild(month, index / 4, index % 4, 1, 1);
                Connect(month->Clicked, [this, index] {
                    if (!MonthAllowed(viewYear_, index + 1)) return;
                    if (precision_ == SelectionPrecision::Month) {
                        SetDate(viewYear_, index + 1, 1);
                        ClosePopup();
                        return;
                    }
                    viewMonth_ = index + 1;
                    mode_ = ViewMode::Days;
                    Render(true, 1, 0.0f, 0.0f, 0.82f);
                });

                auto year = std::make_shared<Button>();
                year->SetWidth(0.0f);
                year->SetFillWidth(true);
                year->SetAutoSizeToText(false);
                year->SetHeight(40.0f);
                yearButtons_.push_back(year);
                yearsGrid_->AddChild(year, index / 4, index % 4, 1, 1);
                Connect(year->Clicked, [this, index] {
                    const int selectedYear = yearPageStart_ + index;
                    if (selectedYear > 9999 || !YearAllowed(selectedYear)) return;
                    if (precision_ == SelectionPrecision::Year) {
                        SetDate(selectedYear, date_.wMonth, date_.wDay);
                        ClosePopup();
                        return;
                    }
                    viewYear_ = selectedYear;
                    mode_ = ViewMode::Months;
                    Render(true, 1, 0.0f, 0.0f, 0.82f);
                });
            }
            monthsGrid_->SetVisible(false);
            yearsGrid_->SetVisible(false);
            body_->AddChild(daysGrid_);
            body_->AddChild(monthsGrid_);
            body_->AddChild(yearsGrid_);

            yearInputGrid_->SetColumnCount(1);
            yearInputGrid_->SetRowCount(3);
            yearInputGrid_->SetHeight(232.0f);
            yearInputGrid_->SetColumnStretch(0, 1.0f);
            yearInputGrid_->SetRowStretch(1, 1.0f);
            auto inputTitle = std::make_shared<Label>(L"输入年份");
            inputTitle->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            inputTitle->SetFontSize(16.0f);
            inputTitle->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            yearInputGrid_->AddChild(inputTitle, 0, 0, 1, 1);
            yearInput_->SetDecimals(0);
            yearInput_->SetStep(1.0);
            yearInput_->SetWidth(0.0f);
            yearInput_->SetFillWidth(true);
            yearInput_->SetHeight(38.0f);
            yearInput_->SetAccessibleName(L"年份");
            yearInputGrid_->AddChild(yearInput_, 1, 0, 1, 1,
                GridLayout::Alignment::Stretch, GridLayout::Alignment::Center);
            auto inputActions = std::make_shared<GridLayout>();
            inputActions->SetColumnCount(3);
            inputActions->SetRowCount(1);
            inputActions->SetSpacing(8.0f, 0.0f);
            inputActions->SetColumnStretch(0, 1.0f);
            const Theme& inputTheme = ThemeManager::AppTheme();
            const Color cancelColor = inputTheme.Get(ThemeRole::Control);
            yearInputCancel_->SetColors(cancelColor,
                inputTheme.Get(ThemeRole::ControlHover),
                inputTheme.Get(ThemeRole::ControlPressed));
            yearInputCancel_->SetTextColor(inputTheme.Get(ThemeRole::Text));
            yearInputCancel_->SetAutoSizeToText(false);
            yearInputCancel_->SetWidth(84.0f);
            yearInputCancel_->SetHeight(34.0f);
            yearInputApply_->SetColors(inputTheme.Get(ThemeRole::Accent),
                inputTheme.Get(ThemeRole::AccentHover),
                inputTheme.Get(ThemeRole::AccentPressed));
            yearInputApply_->SetTextColor(inputTheme.Get(ThemeRole::TextOnAccent));
            yearInputApply_->SetAutoSizeToText(false);
            yearInputApply_->SetWidth(84.0f);
            yearInputApply_->SetHeight(34.0f);
            inputActions->AddChild(yearInputCancel_, 0, 1, 1, 1);
            inputActions->AddChild(yearInputApply_, 0, 2, 1, 1);
            yearInputGrid_->AddChild(inputActions, 2, 0, 1, 1);
            Connect(yearInputCancel_->Clicked, [this] {
                yearInputVisible_ = false;
                yearInputGrid_->SetVisible(false);
                SetYearInputHitTest(false);
                Render();
            });
            Connect(yearInputApply_->Clicked, [this] { ApplyYearInput(); });
            Connect(yearInput_->GetTextBox()->ReturnPressed, [this] { ApplyYearInput(); });
            Connect(yearInput_->TextChanged, [this](const std::wstring&) {
                ValidateYearInput();
            });
            yearInputGrid_->onUpdate = [this](float dt) {
                if (mode_ == ViewMode::Years && yearInputVisible_)
                    AdvanceViewAnimation(dt);
            };
            yearInputGrid_->onActive = [this]() {
                return mode_ == ViewMode::Years && yearInputVisible_ &&
                    viewAnimationActive_;
            };
            yearInputGrid_->SetVisible(false);
            SetYearInputHitTest(false);
            body_->AddChild(yearInputGrid_);

            popup_->SetContent(body_);
            popup_->SetTrigger(FlyoutTrigger::Click);
            popup_->SetPlacement(FlyoutPlacement::Bottom);
            popup_->SetAlignment(FlyoutAlignment::Start);
            popup_->SetPadding(14.0f, 14.0f, 14.0f, 14.0f);
            popup_->SetMinSize(300.0f, 286.0f);
            popup_->SetMaxSize(350.0f, 360.0f);
            popup_->SetCornerRadius(12.0f);
            popup_->SetShadow(true);
            display_->SetFlyout(popup_);
            popup_->Closed.connect([this] { FinishViewTransition(); });
            Connect(display_->Clicked, [this] { SyncView(true); });
            Connect(previous_->Clicked, [this] { Step(-1); });
            Connect(next_->Clicked, [this] { Step(1); });
            Connect(header_->Clicked, [this] {
                if (mode_ == ViewMode::Years) {
                    ShowYearInput();
                    return;
                }
                if (mode_ == ViewMode::Days) {
                    mode_ = ViewMode::Months;
                }
                else if (mode_ == ViewMode::Months) {
                    yearPageStart_ = min((viewYear_ / 12) * 12, 9988);
                    mode_ = ViewMode::Years;
                }
                Render(true, 1, 0.0f, 0.0f, 1.16f);
            });

            SYSTEMTIME now{};
            GetLocalTime(&now);
            SetDate(now.wYear, now.wMonth, now.wDay, false);
        }
        SYSTEMTIME GetDate() const { return date_; }
        bool SetDateLimits(int minYear, int minMonth, int minDay,
                           int maxYear, int maxMonth, int maxDay) {
            minYear = clamp(minYear, 1, 9999); minMonth = clamp(minMonth, 1, 12);
            minDay = clamp(minDay, 1, Days(minYear, minMonth));
            maxYear = clamp(maxYear, 1, 9999); maxMonth = clamp(maxMonth, 1, 12);
            maxDay = clamp(maxDay, 1, Days(maxYear, maxMonth));
            if (DateKey(minYear, minMonth, minDay) >
                DateKey(maxYear, maxMonth, maxDay)) return false;
            minDate_.wYear = (WORD)minYear;
            minDate_.wMonth = (WORD)minMonth;
            minDate_.wDay = (WORD)minDay;
            maxDate_.wYear = (WORD)maxYear;
            maxDate_.wMonth = (WORD)maxMonth;
            maxDate_.wDay = (WORD)maxDay;
            limitsEnabled_ = true;
            int year = date_.wYear, month = date_.wMonth, day = date_.wDay;
            NormalizePrecision(year, month, day);
            SetDate(year, month, day);
            return true;
        }
        bool SetMinDate(int year, int month = 1, int day = 1) {
            return SetDateLimits(year, month, day,
                limitsEnabled_ ? maxDate_.wYear : 9999,
                limitsEnabled_ ? maxDate_.wMonth : 12,
                limitsEnabled_ ? maxDate_.wDay : 31);
        }
        bool SetMaxDate(int year, int month = 12, int day = 31) {
            return SetDateLimits(limitsEnabled_ ? minDate_.wYear : 1,
                limitsEnabled_ ? minDate_.wMonth : 1,
                limitsEnabled_ ? minDate_.wDay : 1,
                year, month, day);
        }
        void ClearDateLimits() {
            limitsEnabled_ = false;
            if (popup_->IsOpen()) SyncView(false);
        }
        bool HasDateLimits() const { return limitsEnabled_; }
        SYSTEMTIME GetMinDate() const { return minDate_; }
        SYSTEMTIME GetMaxDate() const { return maxDate_; }
        void SetSelectionPrecision(SelectionPrecision precision) {
            if (precision_ == precision) return;
            precision_ = precision;
            int year = date_.wYear, month = date_.wMonth, day = date_.wDay;
            NormalizePrecision(year, month, day);
            SetDate(year, month, day);
            if (!popup_->IsOpen() || !yearInputVisible_) SyncView(false);
        }
        SelectionPrecision GetSelectionPrecision() const { return precision_; }
        void SetDate(int year, int month, int day, bool notify = true) {
            year = clamp(year, 1, 9999);
            month = clamp(month, 1, 12);
            day = clamp(day, 1, Days(year, month));
            NormalizePrecision(year, month, day);
            auto life = lifetime_;
            const uint64_t revision = ++revision_;
            if (!life->alive.load() || revision != revision_) return;
            display_->SetText(DisplayText({ (WORD)year, (WORD)month, 0, (WORD)day }));
            display_->SetAccessibleName(L"选择日期 " + DisplayText(
                { (WORD)year, (WORD)month, 0, (WORD)day }));
            if (date_.wYear == year && date_.wMonth == month && date_.wDay == day) {
                if (popup_->IsOpen()) Render();
                return;
            }
            date_.wYear = (WORD)year;
            date_.wMonth = (WORD)month;
            date_.wDay = (WORD)day;
            const int prev = year - 1;
            int ordinal = prev + prev / 4 - prev / 100 + prev / 400 + day;
            for (int m = 1; m < month; ++m) ordinal += Days(year, m);
            date_.wDayOfWeek = (WORD)(ordinal % 7);
            if (popup_->IsOpen()) SyncView();
            if (notify) DateChanged.Fire(date_);
        }
        ViewMode GetViewMode() const { return mode_; }
        std::wstring GetHeaderText() const { return header_->GetText(); }
        void ShowMonthView() {
            if (!popup_->IsOpen()) {
                viewYear_ = date_.wYear;
                viewMonth_ = date_.wMonth;
            }
            mode_ = ViewMode::Months;
            Render(true, 1, 0.0f, 0.0f, 1.16f);
        }
        void ShowYearView() {
            if (!popup_->IsOpen()) {
                viewYear_ = date_.wYear;
                viewMonth_ = date_.wMonth;
            }
            yearPageStart_ = min((viewYear_ / 12) * 12, 9988);
            mode_ = ViewMode::Years;
            Render(true, 1, 0.0f, 0.0f, 1.16f);
        }
        void SetViewAnimationDuration(float seconds) {
            viewAnimationDuration_ = clamp(seconds, 0.0f, 2.0f);
            if (viewAnimationDuration_ <= 0.001f) {
                slideFromSnapshot_ = false;
                viewAnimationActive_ = false;
                viewAnimationProgress_ = 1.0f;
                transitionFromMode_ = mode_;
                displayedMode_ = mode_;
                yearInputVisible_ = false;
                daysGrid_->SetVisible(mode_ == ViewMode::Days);
                monthsGrid_->SetVisible(mode_ == ViewMode::Months);
                yearsGrid_->SetVisible(mode_ == ViewMode::Years);
                yearInputGrid_->SetVisible(false);
                SetYearInputHitTest(false);
                if (snapshotGrid_->GetParent() == body_.get())
                    body_->RemoveChild(snapshotGrid_);
                ApplyViewAlpha(1.0f);
            }
        }
        float GetViewAnimationDuration() const { return viewAnimationDuration_; }
        bool IsViewAnimating() const { return viewAnimationActive_; }
        bool ShowPopup() { SyncView(true); return popup_->ShowInteractive(); }
        void HidePopup() {
            FinishViewTransition();
            popup_->Hide();
        }
        bool IsPopupOpen() const { return popup_->IsOpen(); }
        std::shared_ptr<Flyout> GetPopup() const { return popup_; }
    };

    class TimePicker : public RowBox {
    public:
        enum class SelectionPrecision { Hour, Minute, Second };
    private:
        std::shared_ptr<Button> display_ = std::make_shared<Button>();
        std::shared_ptr<Flyout> popup_ = std::make_shared<Flyout>();
        std::shared_ptr<NumberBox> hours_ = detail::IntegerField(L"Hour", 0, 23, 62.0f);
        std::shared_ptr<NumberBox> minutes_ = detail::IntegerField(L"Minute", 0, 59, 62.0f);
        std::shared_ptr<NumberBox> seconds_ = detail::IntegerField(L"Second", 0, 59, 62.0f);
        std::shared_ptr<Label> preview_ = std::make_shared<Label>();
        std::shared_ptr<Button> apply_ = std::make_shared<Button>(L"应用");
        std::shared_ptr<GridLayout> fields_ = std::make_shared<GridLayout>();
        std::shared_ptr<ColumnBox> fieldColumns_[3];
        SYSTEMTIME time_{};
        SYSTEMTIME minTime_{};
        SYSTEMTIME maxTime_{};
        bool limitsEnabled_ = false;
        SelectionPrecision precision_ = SelectionPrecision::Second;
        uint64_t revision_ = 0;
        bool syncing_ = false;

        std::wstring Format(int hour, int minute, int second) const {
            wchar_t text[16]{};
            if (precision_ == SelectionPrecision::Hour)
                swprintf_s(text, L"%02d时", hour);
            else if (precision_ == SelectionPrecision::Minute)
                swprintf_s(text, L"%02d:%02d", hour, minute);
            else
                swprintf_s(text, L"%02d:%02d:%02d", hour, minute, second);
            return text;
        }
        static int TimeKey(int hour, int minute, int second) {
            return hour * 3600 + minute * 60 + second;
        }
        void NormalizePrecision(int& hour, int& minute, int& second) const {
            if (precision_ == SelectionPrecision::Hour) {
                minute = 0;
                second = 0;
            }
            else if (precision_ == SelectionPrecision::Minute) {
                second = 0;
            }
            if (limitsEnabled_) {
                const int key = TimeKey(hour, minute, second);
                if (key < TimeKey(minTime_.wHour, minTime_.wMinute, minTime_.wSecond)) {
                    hour = minTime_.wHour;
                    minute = minTime_.wMinute;
                    second = minTime_.wSecond;
                }
                else if (key > TimeKey(maxTime_.wHour, maxTime_.wMinute, maxTime_.wSecond)) {
                    hour = maxTime_.wHour;
                    minute = maxTime_.wMinute;
                    second = maxTime_.wSecond;
                }
            }
        }
        bool InTimeLimits(int hour, int minute, int second) const {
            if (!limitsEnabled_) return true;
            const int key = TimeKey(hour, minute, second);
            return key >= TimeKey(minTime_.wHour, minTime_.wMinute, minTime_.wSecond) &&
                key <= TimeKey(maxTime_.wHour, maxTime_.wMinute, maxTime_.wSecond);
        }
        bool InTimeLimitsAtPrecision(int hour, int minute, int second) const {
            if (!limitsEnabled_) return true;
            if (precision_ == SelectionPrecision::Hour)
                return hour >= minTime_.wHour && hour <= maxTime_.wHour;
            if (precision_ == SelectionPrecision::Minute) {
                const int value = hour * 60 + minute;
                return value >= minTime_.wHour * 60 + minTime_.wMinute &&
                    value <= maxTime_.wHour * 60 + maxTime_.wMinute;
            }
            return InTimeLimits(hour, minute, second);
        }
        void UpdateFieldVisibility() {
            const int count = precision_ == SelectionPrecision::Hour ? 1
                : precision_ == SelectionPrecision::Minute ? 2 : 3;
            for (int index = 0; index < 3; ++index) {
                if (fieldColumns_[index]) fieldColumns_[index]->SetVisible(index < count);
                fields_->SetColumnStretch(index, index < count ? 1.0f : 0.0f);
            }
            fields_->InvalidateLayout();
        }
        static bool ReadInteger(const std::shared_ptr<NumberBox>& field,
                                int low, int high, int& result) {
            const std::wstring text = field->GetTextBox()->GetText();
            size_t i = (!text.empty() && (text[0] == L'+' || text[0] == L'-')) ? 1 : 0;
            if (i == text.size()) return false;
            for (size_t index = i; index < text.size(); ++index)
                if (text[index] < L'0' || text[index] > L'9') return false;
            wchar_t* end = nullptr;
            const long value = wcstol(text.c_str(), &end, 10);
            if (!end || end != text.c_str() + text.size() || value < low || value > high)
                return false;
            result = (int)value;
            return true;
        }
        void UpdateDraftState() {
            UpdateFieldVisibility();
            int hour = 0, minute = 0, second = 0;
            const bool hourValid = ReadInteger(hours_, 0, 23, hour);
            const bool minuteValid = precision_ == SelectionPrecision::Hour ||
                ReadInteger(minutes_, 0, 59, minute);
            const bool secondValid = precision_ != SelectionPrecision::Second ||
                ReadInteger(seconds_, 0, 59, second);
            if (precision_ == SelectionPrecision::Hour) { minute = 0; second = 0; }
            else if (precision_ == SelectionPrecision::Minute) second = 0;
            const bool syntaxValid = hourValid && minuteValid && secondValid;
            bool limitValid = syntaxValid &&
                InTimeLimitsAtPrecision(hour, minute, second);
            bool hourError = !hourValid;
            bool minuteError = !minuteValid;
            bool secondError = !secondValid;
            if (syntaxValid && !limitValid) {
                if (precision_ == SelectionPrecision::Hour) {
                    hourError = true;
                }
                else if (precision_ == SelectionPrecision::Minute) {
                    if (hour == minTime_.wHour && minute < minTime_.wMinute) minuteError = true;
                    else if (hour == maxTime_.wHour && minute > maxTime_.wMinute) minuteError = true;
                    else hourError = true;
                }
                else if (hour == minTime_.wHour && minute == minTime_.wMinute &&
                         second < minTime_.wSecond) secondError = true;
                else if (hour == maxTime_.wHour && minute == maxTime_.wMinute &&
                         second > maxTime_.wSecond) secondError = true;
                else if (hour == minTime_.wHour && minute < minTime_.wMinute) minuteError = true;
                else if (hour == maxTime_.wHour && minute > maxTime_.wMinute) minuteError = true;
                else hourError = true;
            }
            hours_->SetError(hourError);
            minutes_->SetError(minuteError);
            seconds_->SetError(secondError);
            const bool valid = syntaxValid && limitValid;
            const Theme& theme = ThemeManager::AppTheme();
            if (valid) {
                const std::wstring text = Format(hour, minute, second);
                preview_->SetText(text);
                preview_->SetAccessibleName(L"时间预览 " + text);
                preview_->SetTextColor(theme.Get(ThemeRole::Text));
            }
            else {
                preview_->SetText(L"无效时间");
                preview_->SetAccessibleName(L"时间无效");
                preview_->SetTextColor(theme.Get(ThemeRole::Danger));
            }
            apply_->SetEnabled(valid);
        }
        void SyncDraft() {
            syncing_ = true;
            hours_->SetValue(time_.wHour, false);
            minutes_->SetValue(time_.wMinute, false);
            seconds_->SetValue(time_.wSecond, false);
            syncing_ = false;
            UpdateDraftState();
        }
        void ClosePopup() { popup_->Hide(); }
        bool CommitDraft() {
            int hour = 0, minute = 0, second = 0;
            if (!ReadInteger(hours_, 0, 23, hour) ||
                (precision_ != SelectionPrecision::Hour &&
                    !ReadInteger(minutes_, 0, 59, minute)) ||
                (precision_ == SelectionPrecision::Second &&
                    !ReadInteger(seconds_, 0, 59, second))) {
                UpdateDraftState();
                return false;
            }
            if (precision_ == SelectionPrecision::Hour) { minute = 0; second = 0; }
            else if (precision_ == SelectionPrecision::Minute) second = 0;
            if (!InTimeLimitsAtPrecision(hour, minute, second)) {
                UpdateDraftState();
                return false;
            }
            SetTime(hour, minute, second, true);
            ClosePopup();
            return true;
        }
    public:
        ZSignal<SYSTEMTIME> TimeChanged;
        TimePicker() {
            minTime_.wHour = 0; minTime_.wMinute = 0; minTime_.wSecond = 0;
            maxTime_.wHour = 23; maxTime_.wMinute = 59; maxTime_.wSecond = 59;
            SetSpacing(6.0f);
            SetHeight(38.0f);
            display_->SetWidth(132.0f);
            display_->SetHeight(36.0f);
            display_->SetAutoSizeToText(false);
            display_->SetIcon(Icon::Clock, 16.0f);
            display_->SetAccessibleName(L"选择时间");
            display_->SetToolTip(L"打开时间预览");
            AddChild(display_);

            auto body = std::make_shared<ColumnBox>();
            body->SetFillWidth(true);
            body->SetSpacing(10.0f);
            preview_->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            preview_->SetHeight(38.0f);
            preview_->SetFontSize(24.0f);
            preview_->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            preview_->SetAutomationId(L"TimePicker.Preview");
            body->AddChild(preview_);
            fields_->SetColumnCount(3);
            fields_->SetRowCount(1);
            fields_->SetSpacing(8.0f, 0.0f);
            for (int col = 0; col < 3; ++col) fields_->SetColumnStretch(col, 1.0f);
            const wchar_t* captions[] = { L"时", L"分", L"秒" };
            const std::shared_ptr<NumberBox> boxes[] = { hours_, minutes_, seconds_ };
            for (int i = 0; i < 3; ++i) {
                auto column = std::make_shared<ColumnBox>();
                fieldColumns_[i] = column;
                column->SetSpacing(3.0f);
                column->SetFillWidth(true);
                auto caption = std::make_shared<Label>(captions[i]);
                caption->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
                caption->SetHeight(18.0f);
                column->AddChild(caption);
                boxes[i]->SetWidth(0.0f);
                boxes[i]->SetFillWidth(true);
                boxes[i]->SetHeight(36.0f);
                column->AddChild(boxes[i]);
                fields_->AddChild(column, 0, i, 1, 1);
                Connect(boxes[i]->ValueChanged, [this](double) {
                    if (!syncing_) UpdateDraftState();
                });
                boxes[i]->TextChanged.connect([this](const std::wstring&) {
                    if (!syncing_) UpdateDraftState();
                });
            }
            body->AddChild(fields_);
            auto actions = std::make_shared<GridLayout>();
            actions->SetColumnCount(3);
            actions->SetRowCount(1);
            actions->SetSpacing(8.0f, 0.0f);
            for (int col = 0; col < 3; ++col) actions->SetColumnStretch(col, 1.0f);
            auto now = std::make_shared<Button>(L"现在");
            auto cancel = std::make_shared<Button>(L"取消");
            const Theme& theme = ThemeManager::AppTheme();
            Color neutral = theme.Get(ThemeRole::Control);
            neutral.a = 0.55f;
            Color neutralHover = theme.Get(ThemeRole::ControlHover);
            neutralHover.a = 0.72f;
            Color neutralPressed = theme.Get(ThemeRole::ControlPressed);
            neutralPressed.a = 0.88f;
            for (auto button : { now, cancel }) {
                button->SetColors(neutral, neutralHover, neutralPressed);
                button->SetTextColor(theme.Get(ThemeRole::Text));
            }
            apply_->SetColors(theme.Get(ThemeRole::Accent),
                theme.Get(ThemeRole::AccentHover),
                theme.Get(ThemeRole::AccentPressed));
            apply_->SetTextColor(theme.Get(ThemeRole::TextOnAccent));
            int actionColumn = 0;
            for (auto button : { now, cancel, apply_ }) {
                button->SetWidth(0.0f);
                button->SetFillWidth(true);
                button->SetHeight(34.0f);
                button->SetAutoSizeToText(false);
                actions->AddChild(button, 0, actionColumn++, 1, 1);
            }
            body->AddChild(actions);

            popup_->SetContent(body);
            popup_->SetTrigger(FlyoutTrigger::Click);
            popup_->SetPlacement(FlyoutPlacement::Bottom);
            popup_->SetAlignment(FlyoutAlignment::Start);
            popup_->SetPadding(14.0f, 14.0f, 14.0f, 14.0f);
            popup_->SetMinSize(320.0f, 210.0f);
            popup_->SetMaxSize(380.0f, 270.0f);
            popup_->SetCornerRadius(10.0f);
            popup_->SetShadow(true);
            display_->SetFlyout(popup_);
            Connect(display_->Clicked, [this] { SyncDraft(); });
            Connect(now->Clicked, [this] {
                SYSTEMTIME current{};
                GetLocalTime(&current);
                SetTime(current.wHour, current.wMinute, current.wSecond, true);
                ClosePopup();
            });
            Connect(cancel->Clicked, [this] { ClosePopup(); });
            Connect(apply_->Clicked, [this] { CommitDraft(); });

            SYSTEMTIME current{};
            GetLocalTime(&current);
            SetTime(current.wHour, current.wMinute, current.wSecond, false);
        }
        void SetTime(int hour, int minute, int second = 0, bool notify = true) {
            hour = clamp(hour, 0, 23);
            minute = clamp(minute, 0, 59);
            second = clamp(second, 0, 59);
            NormalizePrecision(hour, minute, second);
            auto life = lifetime_;
            const uint64_t revision = ++revision_;
            hours_->SetValue(hour, false);
            if (!life->alive.load() || revision != revision_) return;
            minutes_->SetValue(minute, false);
            if (!life->alive.load() || revision != revision_) return;
            seconds_->SetValue(second, false);
            if (!life->alive.load() || revision != revision_) return;
            display_->SetText(Format(hour, minute, second));
            display_->SetAccessibleName(L"选择时间 " + Format(hour, minute, second));
            UpdateDraftState();
            if (time_.wHour == hour && time_.wMinute == minute && time_.wSecond == second) return;
            time_.wHour = (WORD)hour;
            time_.wMinute = (WORD)minute;
            time_.wSecond = (WORD)second;
            if (notify) TimeChanged.Fire(time_);
        }
        SYSTEMTIME GetTime() const { return time_; }
        bool SetTimeLimits(int minHour, int minMinute, int minSecond,
                           int maxHour, int maxMinute, int maxSecond) {
            minHour = clamp(minHour, 0, 23); minMinute = clamp(minMinute, 0, 59);
            minSecond = clamp(minSecond, 0, 59);
            maxHour = clamp(maxHour, 0, 23); maxMinute = clamp(maxMinute, 0, 59);
            maxSecond = clamp(maxSecond, 0, 59);
            if (TimeKey(minHour, minMinute, minSecond) >
                TimeKey(maxHour, maxMinute, maxSecond)) return false;
            minTime_.wHour = (WORD)minHour; minTime_.wMinute = (WORD)minMinute;
            minTime_.wSecond = (WORD)minSecond;
            maxTime_.wHour = (WORD)maxHour; maxTime_.wMinute = (WORD)maxMinute;
            maxTime_.wSecond = (WORD)maxSecond;
            limitsEnabled_ = true;
            int hour = time_.wHour, minute = time_.wMinute, second = time_.wSecond;
            NormalizePrecision(hour, minute, second);
            SetTime(hour, minute, second);
            UpdateDraftState();
            return true;
        }
        bool SetMinTime(int hour, int minute = 0, int second = 0) {
            return SetTimeLimits(hour, minute, second,
                limitsEnabled_ ? maxTime_.wHour : 23,
                limitsEnabled_ ? maxTime_.wMinute : 59,
                limitsEnabled_ ? maxTime_.wSecond : 59);
        }
        bool SetMaxTime(int hour, int minute = 59, int second = 59) {
            return SetTimeLimits(limitsEnabled_ ? minTime_.wHour : 0,
                limitsEnabled_ ? minTime_.wMinute : 0,
                limitsEnabled_ ? minTime_.wSecond : 0,
                hour, minute, second);
        }
        void ClearTimeLimits() {
            limitsEnabled_ = false;
            UpdateDraftState();
        }
        bool HasTimeLimits() const { return limitsEnabled_; }
        SYSTEMTIME GetMinTime() const { return minTime_; }
        SYSTEMTIME GetMaxTime() const { return maxTime_; }
        void SetSelectionPrecision(SelectionPrecision precision) {
            if (precision_ == precision) return;
            precision_ = precision;
            int hour = time_.wHour, minute = time_.wMinute, second = time_.wSecond;
            NormalizePrecision(hour, minute, second);
            SetTime(hour, minute, second);
            UpdateDraftState();
        }
        SelectionPrecision GetSelectionPrecision() const { return precision_; }
        std::wstring GetPreviewText() const { return preview_->GetText(); }
        bool IsDraftValid() const { return apply_ && apply_->IsEnabled(); }
        bool ShowPopup() { SyncDraft(); return popup_->ShowInteractive(); }
        void HidePopup() { popup_->Hide(); }
        bool IsPopupOpen() const { return popup_->IsOpen(); }
        std::shared_ptr<Flyout> GetPopup() const { return popup_; }
    };

    class DateTimePicker : public RowBox {
        std::shared_ptr<DatePicker> date_ = std::make_shared<DatePicker>();
        std::shared_ptr<TimePicker> time_ = std::make_shared<TimePicker>();
        SYSTEMTIME value_{};
        uint64_t revision_ = 0;
        void CommitValue() {
            auto date = date_->GetDate();
            const auto time = time_->GetTime();
            if (date.wYear == value_.wYear && date.wMonth == value_.wMonth &&
                date.wDay == value_.wDay && time.wHour == value_.wHour &&
                time.wMinute == value_.wMinute && time.wSecond == value_.wSecond)
                return;
            date.wHour = time.wHour;
            date.wMinute = time.wMinute;
            date.wSecond = time.wSecond;
            value_ = date;
            ValueChanged.Fire(value_);
        }
    public:
        ZSignal<SYSTEMTIME> ValueChanged;
        DateTimePicker() {
            SetSpacing(12.0f);
            AddChild(date_);
            AddChild(time_);
            SYSTEMTIME now{};
            GetLocalTime(&now);
            SetValue(now);
            auto changed = [this](SYSTEMTIME) {
                ++revision_;
                CommitValue();
            };
            Connect(date_->DateChanged, changed);
            Connect(time_->TimeChanged, changed);
        }
        void SetValue(SYSTEMTIME value) {
            auto life = lifetime_;
            const uint64_t revision = ++revision_;
            date_->SetDate(value.wYear, value.wMonth, value.wDay, false);
            if (!life->alive.load() || revision != revision_) return;
            time_->SetTime(value.wHour, value.wMinute, value.wSecond, false);
            if (life->alive.load() && revision == revision_) CommitValue();
        }
        SYSTEMTIME GetValue() const { return value_; }
    };

    class DateRangePicker : public ColumnBox {
        std::shared_ptr<DatePicker> from_ = std::make_shared<DatePicker>();
        std::shared_ptr<DatePicker> to_ = std::make_shared<DatePicker>();
        SYSTEMTIME first_{}, last_{};
        uint64_t revision_ = 0;
        bool notifying_ = false, reportingInvalid_ = false;
        static bool Valid(SYSTEMTIME t) {
            return t.wYear > 0 && t.wYear <= 9999 && t.wDay > 0 &&
                t.wDay <= DatePicker::Days(t.wYear, t.wMonth);
        }
        static int Key(SYSTEMTIME t) {
            return t.wYear * 10000 + t.wMonth * 100 + t.wDay;
        }
    public:
        ZSignal<SYSTEMTIME, SYSTEMTIME> RangeChanged;
        ZSignal<> InvalidRange;
        DateRangePicker() {
            AddChild(from_);
            AddChild(to_);
            first_ = from_->GetDate();
            last_ = to_->GetDate();
            auto changed = [this](SYSTEMTIME) { SetRange(from_->GetDate(), to_->GetDate()); };
            Connect(from_->DateChanged, changed);
            Connect(to_->DateChanged, changed);
        }
        std::pair<SYSTEMTIME, SYSTEMTIME> GetRange() const { return { first_, last_ }; }
        bool SetRange(SYSTEMTIME start, SYSTEMTIME end) {
            const bool ok = Valid(start) && Valid(end) && Key(start) <= Key(end);
            if (!ok) {
                start = first_;
                end = last_;
            }
            auto life = lifetime_;
            const uint64_t revision = ++revision_;
            from_->SetDate(start.wYear, start.wMonth, start.wDay, false);
            if (!life->alive.load() || revision != revision_) return ok;
            to_->SetDate(end.wYear, end.wMonth, end.wDay, false);
            if (!life->alive.load() || revision != revision_) return ok;
            if (ok) {
                if (notifying_ && Key(first_) == Key(start) && Key(last_) == Key(end)) return true;
                first_ = from_->GetDate();
                last_ = to_->GetDate();
            }
            else if (reportingInvalid_) return false;
            bool& active = ok ? notifying_ : reportingInvalid_;
            struct Guard {
                bool& flag;
                bool previous;
                std::shared_ptr<UIElement::LifetimeState> state;
                ~Guard() { if (state->alive.load()) flag = previous; }
            } guard{ active, std::exchange(active, true), life };
            if (ok) RangeChanged.Fire(first_, last_);
            else InvalidRange.Fire();
            return ok;
        }
    };

    class Calendar : public ColumnBox {
        std::shared_ptr<DatePicker> date_ = std::make_shared<DatePicker>();
        std::vector<std::shared_ptr<Button>> cells_;
        int offset_ = 0;
        void Refresh() {
            const auto t = date_->GetDate();
            offset_ = (t.wDayOfWeek + 7 - ((t.wDay - 1) % 7)) % 7;
            for (int i = 0; i < 42; ++i) {
                const int day = i - offset_ + 1;
                const bool valid = day > 0 && day <= DatePicker::Days(t.wYear, t.wMonth);
                cells_[(size_t)i]->SetEnabled(valid);
                cells_[(size_t)i]->SetText(valid ? std::to_wstring(day) : L"");
                cells_[(size_t)i]->SetChecked(day == t.wDay);
            }
        }
    public:
        ZSignal<SYSTEMTIME> DateChanged;
        Calendar() {
            AddChild(date_);
            auto grid = std::make_shared<GridLayout>();
            grid->SetColumnCount(7);
            grid->SetRowCount(6);
            for (int i = 0; i < 42; ++i) {
                auto button = std::make_shared<Button>();
                button->SetWidth(0.0f);
                button->SetFillWidth(true);
                button->SetCheckable(true);
                button->SetHeight(32.0f);
                Connect(button->Clicked, [this, i] {
                    const auto t = GetDate();
                    const int day = i - offset_ + 1;
                    if (day == t.wDay) cells_[(size_t)i]->SetChecked(true);
                    else if (day >= 1 && day <= DatePicker::Days(t.wYear, t.wMonth))
                        SetDate(t.wYear, t.wMonth, day);
                });
                cells_.push_back(button);
                grid->AddChild(button, i / 7, i % 7, 1, 1);
            }
            AddChild(grid);
            Connect(date_->DateChanged, [this](SYSTEMTIME t) {
                Refresh();
                DateChanged.Fire(t);
            });
            Refresh();
        }
        SYSTEMTIME GetDate() const { return date_->GetDate(); }
        void SetDate(int year, int month, int day) { date_->SetDate(year, month, day); }
    };

    class ColorPicker : public ColumnBox {
        Color color_;
        std::shared_ptr<Label> preview_ = std::make_shared<Label>();
        std::shared_ptr<TextBox> hex_ = std::make_shared<TextBox>();
        std::shared_ptr<NumberBox> channels_[7];
        bool syncing_ = false;
    public:
        ZSignal<Color> ColorChanged;
        ColorPicker() {
            SetSpacing(8.0f);
            SetWidth(0.0f);
            SetFillWidth(true);
            auto palette = std::make_shared<GridLayout>();
            palette->SetColumnCount(7);
            palette->SetRowCount(1);
            palette->SetSpacing(5.0f, 0.0f);
            int swatchColumn = 0;
            for (unsigned rgb : { 0x157f83u, 0x3970c8u, 0x7652b5u,
                                  0xd04f46u, 0xe79627u, 0x303030u, 0xffffffu }) {
                palette->SetColumnStretch(swatchColumn, 1.0f);
                auto swatch = std::make_shared<Button>();
                swatch->SetText(L"");
                swatch->SetAutoSizeToText(false);
                swatch->SetWidth(0.0f);
                swatch->SetFillWidth(true);
                swatch->SetHeight(28.0f);
                Color c = Color::FromArgb(255, (BYTE)(rgb >> 16), (BYTE)(rgb >> 8), (BYTE)rgb);
                swatch->SetColors(c, c, c);
                Connect(swatch->Clicked, [this, c] { SetColor(c); });
                palette->AddChild(swatch, 0, swatchColumn++, 1, 1);
            }
            AddChild(palette);
            auto identity = std::make_shared<GridLayout>();
            identity->SetColumnCount(2);
            identity->SetRowCount(1);
            identity->SetColumnStretch(0, 1.0f);
            identity->SetColumnStretch(1, 2.0f);
            identity->SetSpacing(8.0f, 0.0f);
            preview_->SetWidth(0.0f);
            preview_->SetFillWidth(true);
            preview_->SetHeight(34.0f);
            hex_->SetWidth(0.0f);
            hex_->SetFillWidth(true);
            hex_->SetHeight(34.0f);
            hex_->SetAccessibleName(L"HEX RGBA");
            identity->AddChild(preview_, 0, 0, 1, 1);
            identity->AddChild(hex_, 0, 1, 1, 1);
            Connect(hex_->ReturnPressed, [this] { if (!SetHex(hex_->GetText())) hex_->SetText(GetHex()); });
            Connect(hex_->Blurred, [this] { if (!SetHex(hex_->GetText())) hex_->SetText(GetHex()); });
            AddChild(identity);
            auto channels = std::make_shared<GridLayout>();
            channels->SetColumnCount(4);
            channels->SetRowCount(2);
            channels->SetSpacing(6.0f, 6.0f);
            for (int col = 0; col < 4; ++col) channels->SetColumnStretch(col, 1.0f);
            const wchar_t* names[] = { L"R", L"G", L"B", L"A", L"H", L"S", L"V" };
            for (int i = 0; i < 7; ++i) {
                auto column = std::make_shared<ColumnBox>();
                column->SetWidth(0.0f);
                column->SetFillWidth(true);
                column->AddChild(std::make_shared<Label>(names[i]));
                channels_[i] = detail::IntegerField(names[i], 0,
                    i < 4 ? 255 : i == 4 ? 360 : 100, 0.0f);
                channels_[i]->SetFillWidth(true);
                column->AddChild(channels_[i]);
                channels->AddChild(column, i / 4, i % 4, 1, 1);
                Connect(channels_[i]->ValueChanged, [this, i](double) {
                    if (syncing_) return;
                    auto value = [this](int k) { return (float)channels_[k]->GetValue(); };
                    if (i < 4) SetColor(Color(value(0) / 255.0f, value(1) / 255.0f,
                        value(2) / 255.0f, value(3) / 255.0f));
                    else SetHSV(value(4), value(5) / 100.0f, value(6) / 100.0f);
                });
            }
            AddChild(channels);
            SetColor(Color(0.08f, 0.5f, 0.52f, 1.0f));
        }
        Color GetColor() const { return color_; }
        std::wstring GetHex() const {
            wchar_t text[12]{};
            swprintf_s(text, L"#%02X%02X%02X%02X",
                (unsigned)lround(color_.r * 255.0f), (unsigned)lround(color_.g * 255.0f),
                (unsigned)lround(color_.b * 255.0f), (unsigned)lround(color_.a * 255.0f));
            return text;
        }
        bool SetHex(std::wstring text) {
            if (!text.empty() && text[0] == L'#') text.erase(0, 1);
            if (text.size() != 6 && text.size() != 8) return false;
            if (text.find_first_not_of(L"0123456789abcdefABCDEF") != std::wstring::npos) return false;
            if (text.size() == 6) text += L"FF";
            const unsigned value = wcstoul(text.c_str(), nullptr, 16);
            SetColor(Color::FromArgb((BYTE)value, (BYTE)(value >> 24),
                (BYTE)(value >> 16), (BYTE)(value >> 8)));
            return true;
        }
        void SetColor(Color c) {
            color_ = c = Color(clamp(c.r, 0.0f, 1.0f), clamp(c.g, 0.0f, 1.0f),
                clamp(c.b, 0.0f, 1.0f), clamp(c.a, 0.0f, 1.0f));
            const float hi = max(c.r, max(c.g, c.b));
            const float lo = min(c.r, min(c.g, c.b));
            const float d = hi - lo;
            float h = d == 0.0f ? (float)channels_[4]->GetValue()
                : 60.0f * (hi == c.r ? (c.g - c.b) / d
                    : hi == c.g ? 2.0f + (c.b - c.r) / d
                    : 4.0f + (c.r - c.g) / d);
            if (h < 0.0f) h += 360.0f;
            const float values[] = { 255.0f * c.r, 255.0f * c.g, 255.0f * c.b,
                255.0f * c.a, h, hi ? 100.0f * d / hi : 0.0f, hi * 100.0f };
            syncing_ = true;
            for (int i = 0; i < 7; ++i)
                channels_[i]->SetValue(round(values[i]), false);
            preview_->SetBackgroundColor(c);
            hex_->SetText(GetHex());
            syncing_ = false;
            ColorChanged.Fire(c);
        }
        void SetHSV(float h, float s, float v) {
            h = fmodf(h, 360.0f);
            if (h < 0.0f) h += 360.0f;
            s = clamp(s, 0.0f, 1.0f);
            v = clamp(v, 0.0f, 1.0f);
            auto channel = [=](float n) {
                const float k = fmodf(n + h / 60.0f, 6.0f);
                return v - v * s * clamp(min(k, 4.0f - k), 0.0f, 1.0f);
            };
            SetColor(Color(channel(5.0f), channel(3.0f), channel(1.0f), color_.a));
        }
    };

    class HotKeyBox : public Button {
    protected:
        KeyChord chord_{};
        KeyChord previous_{};
        bool capturing_ = false;
        virtual bool RejectCapture(KeyChord) { return false; }
    public:
        ZSignal<KeyChord> ChordChanged;
        HotKeyBox() : Button(L"输入快捷键") {
            SetAccessibleName(L"快捷键");
            SetWidth(200.0f);
            SetHeight(34.0f);
            SetCornerRadius(6.0f);
            Connect(Clicked, [this] { BeginRecording(); });
        }
        KeyChord GetChord() const { return chord_; }
        bool Recording() const { return capturing_; }
        void BeginRecording() {
            if (capturing_) return;
            previous_ = chord_;
            capturing_ = true;
            SetText(L"...");
            SetToolTip(L"请按下快捷键，Esc 取消");
        }
        void CancelRecording() {
            if (!capturing_) return;
            capturing_ = false;
            chord_ = previous_;
            SetChord(chord_);
        }
        void SetChord(KeyChord chord) {
            chord_ = chord;
            if (!chord.key) SetText(L"输入快捷键");
            else {
                std::wstring text;
                if (chord.ctrl) text += L"Ctrl + ";
                if (chord.alt) text += L"Alt + ";
                if (chord.shift) text += L"Shift + ";
                wchar_t name[64]{};
                const LONG scan = (LONG)MapVirtualKeyW((UINT)chord.key, MAPVK_VK_TO_VSC_EX);
                if (GetKeyNameTextW(((scan & 255) << 16) | ((scan & 0xff00) ? 1 << 24 : 0), name, 64))
                    text += name;
                else text += std::to_wstring(chord.key);
                SetText(text);
            }
            ChordChanged.Fire(chord_);
        }
        void OnBlur() override {
            if (capturing_) CancelRecording();
            Button::OnBlur();
        }
        void OnKeyDown(WPARAM key, LPARAM flags) override {
            if (!capturing_) return;
            if (key == VK_ESCAPE) {
                CancelRecording();
                return;
            }
            if (key == VK_CONTROL || key == VK_MENU || key == VK_SHIFT ||
                (flags & ((LPARAM)1 << 30))) return;
            KeyChord next;
            if (key != VK_BACK && key != VK_DELETE)
                next = { (int)key, GetKeyState(VK_CONTROL) < 0,
                    GetKeyState(VK_MENU) < 0, GetKeyState(VK_SHIFT) < 0 };
            if (RejectCapture(next)) return;
            capturing_ = false;
            SetChord(next);
        }
    };

    class ShortcutRecorder : public HotKeyBox {
    protected:
        bool RejectCapture(KeyChord chord) override {
            if (chord.key && Accept && !Accept(chord)) {
                Rejected.Fire(chord);
                return true;
            }
            return false;
        }
    public:
        std::function<bool(KeyChord)> Accept;
        ZSignal<KeyChord> Rejected;
        ShortcutRecorder() = default;
    };

    class AutoCompleteBox : public ComboBox {
    public:
        ZSignal<std::wstring> Submitted;
        AutoCompleteBox() {
            SetEditable(true);
            SetFilterEnabled(true);
            SetHeight(36.0f);
        }
        void SetSuggestions(const std::vector<std::wstring>& values) {
            const auto keep = GetEditText();
            SetItems(values);
            SetEditText(keep);
        }
        void OnKeyDown(WPARAM key, LPARAM args) override {
            ComboBox::OnKeyDown(key, args);
            if (key == VK_RETURN) Submitted.Fire(GetEditText());
        }
    };

    class SearchBox : public RowBox {
        std::shared_ptr<AutoCompleteBox> editor_ = std::make_shared<AutoCompleteBox>();
        std::vector<std::wstring> history_;
    public:
        ZSignal<std::wstring> Search;
        ZSignal<> Cleared;
        SearchBox() {
            SetHeight(36.0f);
            SetSpacing(6.0f);
            editor_->SetPlaceholder(L"搜索");
            editor_->SetAccessibleName(L"搜索");
            editor_->SetFillWidth(true);
            auto submit = std::make_shared<Button>(L"搜索");
            auto clear = std::make_shared<Button>(L"×");
            submit->SetAutoSizeToText(false);
            clear->SetAutoSizeToText(false);
            submit->SetWidth(72.0f);
            clear->SetWidth(36.0f);
            clear->SetAccessibleName(L"清空");
            AddChild(editor_);
            AddChild(submit);
            AddChild(clear);
            Connect(editor_->Submitted, [this](const std::wstring&) { Submit(); });
            Connect(submit->Clicked, [this] { Submit(); });
            Connect(clear->Clicked, [this] { Clear(); });
        }
        Size MeasureOverride(const Size& available) override {
            Size desired = RowBox::MeasureOverride(available);
            if (available.width != FLT_MAX)
                desired.width = min(desired.width, available.width);
            return desired;
        }
        void SetQuery(const std::wstring& text) { editor_->SetEditText(text); }
        std::wstring GetQuery() const { return editor_->GetEditText(); }
        const std::vector<std::wstring>& History() const { return history_; }
        void Clear() {
            SetQuery(L"");
            Cleared.Fire();
        }
        void ClearHistory() {
            history_.clear();
            editor_->SetSuggestions(history_);
        }
        void Submit() {
            const auto text = GetQuery();
            if (text.empty()) return;
            std::erase(history_, text);
            history_.insert(history_.begin(), text);
            if (history_.size() > 20) history_.resize(20);
            editor_->SetSuggestions(history_);
            Search.Fire(text);
        }
    };

    class ColorPalette : public RowBox {
        std::vector<Color> colors_;
        std::vector<std::shared_ptr<Button>> swatches_;
        int selected_ = -1;
    public:
        ZSignal<Color> ColorChanged;
        void SetColors(std::vector<Color> colors,
                       const std::vector<std::wstring>& names = {}) {
            ClearChildren();
            swatches_.clear();
            colors_ = std::move(colors);
            selected_ = -1;
            SetSpacing(4.0f);
            for (size_t i = 0; i < colors_.size(); ++i) {
                const Color c = colors_[i];
                auto swatch = std::make_shared<Button>();
                swatch->SetText(L"");
                swatch->SetWidth(32.0f);
                swatch->SetHeight(32.0f);
                swatch->SetAutoSizeToText(false);
                const std::wstring name = i < names.size() ? names[i] : std::to_wstring(i + 1);
                swatch->SetToolTip(name);
                swatch->SetAccessibleName(name);
                swatch->SetColors(c, c, c);
                swatch->SetTextColor(c.r * 0.299f + c.g * 0.587f + c.b * 0.114f > 0.5f
                    ? Color(0.0f, 0.0f, 0.0f, 1.0f) : Color(1.0f, 1.0f, 1.0f, 1.0f));
                Connect(swatch->Clicked, [this, i] { Select((int)i); });
                swatches_.push_back(swatch);
                AddChild(swatch);
            }
        }
        int Selected() const { return selected_; }
        void Select(int index) {
            if (index < 0 || index >= (int)colors_.size() || index == selected_) return;
            if (selected_ >= 0) swatches_[(size_t)selected_]->SetText(L"");
            selected_ = index;
            swatches_[(size_t)index]->SetText(L"\u2713");
            ColorChanged.Fire(colors_[(size_t)index]);
        }
    };

    class TagInput : public ColumnBox {
        class Entry : public TextBox {
        public:
            ZSignal<> RemoveLast;
            void OnKeyDown(WPARAM key, LPARAM flags) override {
                if (!IsFocused() || !IsEffectivelyEnabled()) return;
                if ((key == VK_RETURN || key == VK_BACK) && IsComposing()) return;
                if (key == VK_BACK && !IsReadOnly() && GetText().empty() &&
                    !(GetKeyState(VK_CONTROL) & 0x8000)) {
                    RemoveLast.Fire();
                    return;
                }
                TextBox::OnKeyDown(key, flags);
            }
        };
        std::shared_ptr<Entry> entry_ = std::make_shared<Entry>();
        std::shared_ptr<GridLayout> tags_ = std::make_shared<GridLayout>();
        std::vector<std::wstring> values_;
        size_t limit_ = 0;
        size_t revision_ = 0;
        static std::wstring Trim(const std::wstring& value) {
            constexpr const wchar_t* space = L" \r\n\t\u3000";
            const size_t start = value.find_first_not_of(space);
            return start == std::wstring::npos ? L"" :
                value.substr(start, value.find_last_not_of(space) - start + 1);
        }
        void Rebuild() {
            ClearChildren();
            tags_->ClearChildren();
            tags_->SetColumnCount(2);
            tags_->SetRowCount(max(1, ((int)values_.size() + 1) / 2));
            tags_->SetSpacing(6.0f, 6.0f);
            tags_->SetColumnStretch(0, 1.0f);
            tags_->SetColumnStretch(1, 1.0f);
            for (size_t index = 0; index < values_.size(); ++index) {
                const auto& value = values_[index];
                auto tag = std::make_shared<Tag>(value);
                tag->SetWidth(0.0f);
                tag->SetFillWidth(true);
                tag->SetAccessibleName(value);
                tag->SetEnabled(!entry_->IsReadOnly());
                Connect(tag->Removed, [this, value] {
                    if (!entry_->IsReadOnly() && entry_->IsEffectivelyEnabled())
                        RemoveTag(value);
                });
                tags_->AddChild(tag, (int)index / 2, (int)index % 2, 1, 1);
            }
            tags_->SetVisible(!values_.empty());
            if (!values_.empty()) AddChild(tags_);
            AddChild(entry_);
        }
        bool Accept(const std::wstring& value) const {
            return !value.empty() && (!limit_ || values_.size() < limit_) &&
                std::find(values_.begin(), values_.end(), value) == values_.end();
        }
        void Notify() {
            ++revision_;
            TagsChanged.Fire(values_);
        }
    public:
        ZSignal<std::vector<std::wstring>> TagsChanged;
        TagInput() {
            SetSpacing(6.0f);
            SetWidth(0.0f);
            SetFillWidth(true);
            tags_->SetColumnCount(2);
            tags_->SetRowCount(1);
            tags_->SetSpacing(6.0f, 6.0f);
            tags_->SetColumnStretch(0, 1.0f);
            tags_->SetColumnStretch(1, 1.0f);
            tags_->SetVisible(false);
            entry_->SetWidth(0.0f);
            entry_->SetFillWidth(true);
            entry_->SetAccessibleName(L"标签");
            AddChild(tags_);
            AddChild(entry_);
            Connect(entry_->ReturnPressed, [this] { Commit(); });
            Connect(entry_->RemoveLast, [this] {
                if (!values_.empty()) RemoveTag(values_.back());
            });
            Connect(entry_->TextChanged, [this](const std::wstring&) {
                for (auto* child : GetChildren()) {
                    if (dynamic_cast<Tag*>(child)) child->SetEnabled(!entry_->IsReadOnly());
                }
            });
        }
        std::shared_ptr<TextBox> GetEditor() const { return entry_; }
        const std::vector<std::wstring>& GetTags() const { return values_; }
        bool SetMaxTags(size_t count) {
            if (count && count < values_.size()) return false;
            limit_ = count;
            return true;
        }
        bool SetTags(std::vector<std::wstring> values) {
            if (limit_ && values.size() > limit_) return false;
            std::unordered_set<std::wstring> seen;
            for (auto& value : values) {
                value = Trim(value);
                if (value.empty() || !seen.insert(value).second) return false;
            }
            if (values == values_) return true;
            values_ = std::move(values);
            Rebuild();
            Notify();
            return true;
        }
        bool AddTag(const std::wstring& text) {
            const auto value = Trim(text);
            if (!Accept(value)) return false;
            values_.push_back(value);
            Rebuild();
            Notify();
            return true;
        }
        bool RemoveTag(const std::wstring& text) {
            auto it = std::find(values_.begin(), values_.end(), Trim(text));
            if (it == values_.end()) return false;
            values_.erase(it);
            Rebuild();
            Notify();
            return true;
        }
        bool Commit() {
            if (entry_->IsComposing() || entry_->IsReadOnly() || !entry_->IsEffectivelyEnabled())
                return false;
            const auto value = Trim(entry_->GetText());
            if (!Accept(value)) return false;
            values_.push_back(value);
            Rebuild();
            auto life = lifetime_;
            auto editor = entry_;
            const size_t revision = revision_;
            editor->SetText(L"");
            if (life->alive.load() && revision_ == revision) Notify();
            return true;
        }
    };

    class EmptyState : public ColumnBox {
    public:
        EmptyState(std::wstring title, std::wstring message,
                   std::wstring action = {}, std::function<void()> retry = {}) {
            SetSpacing(10.0f);
            auto heading = std::make_shared<Label>(title);
            auto font = heading->GetEffectiveFontSpec();
            font.size += 3.0f;
            font.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
            heading->SetFont(font);
            AddChild(heading);
            auto description = std::make_shared<Label>(message);
            description->SetTextOverflow(Label::TextOverflow::Wrap);
            AddChild(description);
            if (retry && !action.empty()) {
                auto button = std::make_shared<Button>(action);
                Connect(button->Clicked, std::move(retry));
                AddChild(button);
            }
        }
    };

    class Stepper : public RowBox {
        std::vector<std::shared_ptr<Button>> steps_;
        int current_ = 0;
        void Refresh() {
            const auto& theme = ThemeManager::AppTheme();
            for (int i = 0; i < (int)steps_.size(); ++i) {
                auto& button = steps_[(size_t)i];
                const bool selected = i == current_;
                Color normal = selected ? theme.Get(ThemeRole::Accent)
                    : theme.Get(ThemeRole::Control);
                if (!selected) normal.a = min(normal.a, 0.58f);
                Color hover = selected ? theme.Get(ThemeRole::AccentHover)
                    : theme.Get(ThemeRole::Accent);
                if (!selected) hover.a = 0.16f;
                Color pressed = selected ? theme.Get(ThemeRole::AccentPressed)
                    : theme.Get(ThemeRole::Accent);
                if (!selected) pressed.a = 0.26f;
                button->SetCornerRadius(6.0f);
                button->SetColors(normal, hover, pressed);
                button->SetTextColor(selected ? theme.Get(ThemeRole::TextOnAccent)
                    : theme.Get(ThemeRole::Text));
            }
        }
    public:
        ZSignal<int> Changed;
        explicit Stepper(const std::vector<std::wstring>& names) {
            SetSpacing(6.0f);
            for (const auto& name : names) {
                const int index = (int)steps_.size();
                auto button = std::make_shared<Button>(
                    std::to_wstring(index + 1) + L". " + name);
                button->SetHeight(32.0f);
                Connect(button->Clicked, [this, index] { Select(index); });
                steps_.push_back(button);
                AddChild(button);
            }
            Refresh();
        }
        int Current() const { return steps_.empty() ? -1 : current_; }
        bool Select(int index) {
            if (index < 0 || index >= (int)steps_.size() || current_ == index) return false;
            current_ = index;
            Refresh();
            Changed.Fire(index);
            return true;
        }
        bool Next() { return Select(current_ + 1); }
        bool Back() { return Select(current_ - 1); }
    };

    class ToastStack : public ColumnBox {
        struct Entry {
            std::shared_ptr<RowBox> row;
            ULONGLONG deadline = 0;
            std::wstring group;
            std::shared_ptr<InfoBar> text;
            std::shared_ptr<ProgressBar> progress;
        };
        std::vector<Entry> entries_;
        void DismissRow(RowBox* key) {
            auto it = std::find_if(entries_.begin(), entries_.end(),
                [key](const Entry& entry) { return entry.row.get() == key; });
            if (it == entries_.end()) return;
            auto row = it->row;
            entries_.erase(it);
            RemoveChild(row);
        }
    public:
        ToastStack() { SetSpacing(6.0f); }
        size_t Count() const { return entries_.size(); }
        void Push(std::wstring message, InfoLevel level = InfoLevel::Info, int ms = 3500,
                  std::wstring action = {}, std::function<void()> callback = {},
                  std::wstring group = {}) {
            auto row = std::make_shared<RowBox>();
            row->SetSpacing(6.0f);
            auto text = std::make_shared<InfoBar>();
            text->ShowMessage(message, level);
            text->SetFillWidth(true);
            row->AddChild(text);
            auto addButton = [&](const std::wstring& name, std::function<void()> fn) {
                if (name.empty() && !fn) return;
                auto button = std::make_shared<Button>(name);
                Connect(button->Clicked,
                    [this, key = row.get(), fn = std::move(fn)] {
                        DismissRow(key);
                        if (fn) fn();
                    });
                row->AddChild(button);
            };
            if (callback) addButton(action, std::move(callback));
            AddChild(row);
            entries_.push_back({ row, ms > 0 ? GetTickCount64() + (ULONGLONG)ms : 0,
                std::move(group), text, {} });
        }
        void ReportProgress(const std::wstring& group, const std::wstring& message,
                            float value, std::wstring action = {},
                            std::function<void()> callback = {}) {
            if (group.empty() || !std::isfinite(value)) return;
            auto it = std::find_if(entries_.begin(), entries_.end(),
                [&](const Entry& entry) { return entry.group == group; });
            if (it == entries_.end()) {
                Push(message, InfoLevel::Info, 0, std::move(action), std::move(callback), group);
                it = entries_.end() - 1;
            }
            if (!it->progress) {
                it->progress = std::make_shared<ProgressBar>();
                it->progress->SetWidth(96.0f);
                it->progress->SetHeight(6.0f);
                it->row->AddChild(it->progress);
            }
            it->progress->SetValue(clamp(value, 0.0f, 1.0f));
            it->text->ShowMessage(message, value >= 1.0f ? InfoLevel::Success : InfoLevel::Info);
            it->deadline = value >= 1.0f ? GetTickCount64() + 3500 : 0;
            RequestRepaint();
        }
        bool HasActiveAnimation() const override {
            for (const auto& entry : entries_)
                if (entry.deadline) return true;
            return ColumnBox::HasActiveAnimation();
        }
        void UpdateAnimation(float dt) override {
            ColumnBox::UpdateAnimation(dt);
            const ULONGLONG now = GetTickCount64();
            for (size_t i = entries_.size(); i-- > 0;) {
                if (!entries_[i].deadline || now < entries_[i].deadline) continue;
                auto row = entries_[i].row;
                entries_.erase(entries_.begin() + (ptrdiff_t)i);
                RemoveChild(row);
            }
        }
    };

    inline std::shared_ptr<Flyout> TeachingTip(UIElement& anchor,
        std::wstring title, std::wstring message, std::wstring dismiss = L"知道了") {
        auto tip = std::make_shared<Flyout>();
        tip->SetTrigger(FlyoutTrigger::Manual);
        tip->SetMinSize(240.0f, 100.0f);
        tip->SetMaxSize(360.0f, 360.0f);
        tip->SetArrowVisible(true);
        tip->SetContent(std::make_shared<EmptyState>(
            std::move(title), std::move(message), std::move(dismiss),
            [weak = std::weak_ptr<Flyout>(tip)] {
                if (auto popup = weak.lock()) popup->Hide();
            }));
        anchor.SetFlyout(tip);
        return tip;
    }

    class NavigationView : public RowBox {
        struct Entry {
            std::wstring name;
            std::shared_ptr<Page> page;
            int parent = -1;
            bool expanded = false;
        };
        std::vector<Entry> entries_;
        std::vector<size_t> visible_;
        std::shared_ptr<TreeView> rail_;
        std::vector<std::shared_ptr<TreeNode>> nodes_;
        std::shared_ptr<PageHost> host_ = std::make_shared<PageHost>();
        size_t current_ = 0;
        bool IsVisibleEntry(size_t index) const {
            for (int parent = entries_[index].parent; parent >= 0; parent = entries_[(size_t)parent].parent)
                if (!entries_[(size_t)parent].expanded) return false;
            return true;
        }
        void RefreshVisibility();
    public:
        ZSignal<int> Changed;
        NavigationView();
        size_t Selected() const { return current_; }
        size_t PageCount() const { return entries_.size(); }
        bool IsPageVisible(size_t index) const {
            return index < entries_.size() && IsVisibleEntry(index);
        }
        void SetExpanded(size_t index, bool expanded);
        void Select(size_t index);
        void AddPage(std::wstring name, std::shared_ptr<UIElement> content);
        bool AddChildPage(size_t parent, std::wstring name,
                          std::shared_ptr<UIElement> content) {
            if (parent >= entries_.size() || !content || content->GetParent()) return false;
            AddPage(std::move(name), std::move(content));
            entries_.back().parent = (int)parent;
            RefreshVisibility();
            InvalidateLayout();
            return true;
        }
        void RemovePage(size_t index);
    };

} // namespace ZufyUI
