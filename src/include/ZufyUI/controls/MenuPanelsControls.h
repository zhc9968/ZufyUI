#pragma once
#include "ZufyUI/controls/DrawerTextSettingsControls.h"

namespace ZufyUI {

    // ===================== 顶部菜单栏（VS 风格：点击条目弹 Menu；打开时移到别的条目即切换）=====================
    class MenuBar : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"MenuBar"; }
        StyleState GetStyleState() const override {
            // Entry hover uses "header.item"; the root bar does not paint a
            // hover surface of its own.
            return static_cast<StyleState>(
                static_cast<uint32_t>(UIElement::GetStyleState()) &
                ~static_cast<uint32_t>(StyleState::Hover));
        }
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
        void CloseMenu() {
            if (openIndex_ != -1 || hoverIndex_ != -1) {
                RequestEntryDamage(openIndex_);
                RequestEntryDamage(hoverIndex_);
                openIndex_ = -1;
                hoverIndex_ = -1;
            }
        }
        int OpenIndex() const { return openIndex_; }

        Size MeasureOverride(const Size& avail) override {
            float natural = 0.0f;
            for (const auto& entry : entries_) natural += EntryWidth(entry.title);
            float offered = natural;
            if (avail.width != FLT_MAX && avail.width >= 0.0f)
                offered = min(natural, avail.width);
            float w = (width_ > 0.0f) ? width_ : offered;
            w = clamp(w, minWidth_, maxWidth_);
            float h = clamp(height_, minHeight_, maxHeight_);
            return Size(w, h);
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
                GetEffectiveSurfacePaintOpacity(style));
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
                RequestEntryDamage(openIndex_);
                RequestEntryDamage(hoverIndex_);
                openIndex_ = -1;
                if (hoverIndex_ >= 0) hoverIndex_ = -1;
            }
        }
        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;
            return (EntryAt(x) >= 0) ? this : nullptr;   // 只在条目上捕获；空白处放行 → 标题栏可拖动
        }
        void OnMouseMove(float x, float) override {
            int idx = EntryAt(x);
            if (idx != hoverIndex_) {
                RequestEntryDamage(hoverIndex_);
                RequestEntryDamage(idx);
                hoverIndex_ = idx;   // 仅悬停高亮，不自动展开
            }
        }
        void OnMouseLeave() override {
            if (hoverIndex_ != -1) {
                RequestEntryDamage(hoverIndex_);
                hoverIndex_ = -1;
            }
        }
        void OnMouseDown(float x, float) override {
            int idx = EntryAt(x); if (idx < 0) return;
            if (openIndex_ == idx) {
                RequestEntryDamage(openIndex_);
                openIndex_ = -1;
                detail::CloseAllOpenMenus();
            }   // 再点同一项 → 收起
            else {
                RequestEntryDamage(openIndex_);
                RequestEntryDamage(idx);
                OpenIndex(idx);
            }
        }
        void ReleaseDeviceResources() override { bgBrush_.Reset(); textBrush_.Reset(); UIElement::ReleaseDeviceResources(); }

    private:
        struct Entry { std::wstring title; std::shared_ptr<Menu> menu; float x = 0, w = 0; };
        Rect EntryDamageRect(int index) const {
            if (index < 0 || index >= (int)entries_.size()) return Rect();
            const Entry& e = entries_[(size_t)index];
            return Rect(arrangedRect_.x + e.x + 1.0f, arrangedRect_.y + 3.0f,
                max(0.0f, e.w - 2.0f), max(0.0f, arrangedRect_.height - 6.0f));
        }
        void RequestEntryDamage(int index) {
            const Rect r = EntryDamageRect(index);
            if (r.width > 0.0f && r.height > 0.0f) RequestRepaint(r);
        }
        int EntryAt(float x) {
            float lx = x - arrangedRect_.x;
            for (size_t i = 0; i < entries_.size(); ++i) if (lx >= entries_[i].x && lx < entries_[i].x + entries_[i].w) return (int)i;
            return -1;
        }
        float TextW(const std::wstring& s) const {
            IDWriteFactory* f = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(font_);
            if (f && fmt && !s.empty()) { ComPtr<IDWriteTextLayout> lay; if (SUCCEEDED(f->CreateTextLayout(s.c_str(), (UINT32)s.size(), fmt, 1e5f, 1e5f, &lay)) && lay) { DWRITE_TEXT_METRICS m{}; lay->GetMetrics(&m); return m.width; } }
            return 40.0f;
        }
        float EntryWidth(const std::wstring& title) const {
            return ceilf(TextW(title)) + 18.0f;
        }
        void UpdateEntryRects() {
            float cx = 0.0f;
            for (auto& e : entries_) { e.x = cx; e.w = EntryWidth(e.title); cx += e.w; }
        }
        void OpenIndex(int idx) {
            hoverIndex_ = idx;
            Window* w = GetWindow(); if (!w || !w->GetHwnd()) { openIndex_ = -1; RequestEntryDamage(idx); return; }
            auto& e = entries_[idx]; if (!e.menu) { openIndex_ = -1; RequestEntryDamage(idx); return; }
            e.menu->onClosed = [this, idx]() {
                if (openIndex_ == idx) {
                    openIndex_ = -1;
                    if (hoverIndex_ == idx) hoverIndex_ = -1;
                    RequestEntryDamage(idx);
                }
            };   // 关闭 → 复位“按下”
            POINT origin{ 0, 0 }; ::ClientToScreen(w->GetHwnd(), &origin);
            float scale = w->GetDpiScale() / 96.0f;   // DIP → 物理像素
            int sx = origin.x + (int)lround((arrangedRect_.x + e.x) * scale);
            int sy = origin.y + (int)lround((arrangedRect_.y + arrangedRect_.height) * scale);
            openIndex_ = idx;   // 打开成功后才标记“按下”
            e.menu->ShowAt(sx, sy);   // ShowAt 会先关掉上一个菜单 → 切换生效
            if (detail::g_activeMenu == nullptr) openIndex_ = -1;   // 打开失败 → 不留按下态
            RequestEntryDamage(idx);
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
                GetEffectiveSurfacePaintOpacity(style));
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
            if (header_) header_->TickAnimation(dt);
            if (content_) content_->TickAnimation(dt);
        }
        bool HasActiveAnimation() const override {
            return fabs(animT_ - (expanded_ ? 1.0f : 0.0f)) > 0.001f ||
                (content_ && content_->IsAnimationTickEligible() && content_->HasActiveAnimation());
        }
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


} // namespace ZufyUI
