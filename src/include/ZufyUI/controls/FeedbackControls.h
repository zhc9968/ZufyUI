#pragma once
#include "ZufyUI/controls/FlyoutControls.h"

namespace ZufyUI {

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
        bool UseCache() const override { return false; }
        bool HasActiveAnimation() const override { return IsVisible() && IsAnimationTickEligible(); }
        void UpdateAnimation(float dt) override {
            if (!HasActiveAnimation()) return;
            phase_ = fmodf(phase_ + dt * 4.0f, 6.283185f);
            SetBackgroundColor(Color::FromArgb(
                (int)(round(48 + 18 * sinf(phase_))), 128, 140, 153));
        }
    };


} // namespace ZufyUI
