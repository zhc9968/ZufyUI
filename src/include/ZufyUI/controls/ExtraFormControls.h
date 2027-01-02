#pragma once
#include "ZufyUI/controls/DateTimeControls.h"

namespace ZufyUI {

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
            // Keep submit and clear inside the composite's assigned bounds.
            SetFitToAvailable(true);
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
        void SetPlaceholder(const std::wstring& text) { editor_->SetPlaceholder(text); }
        const std::wstring& GetPlaceholder() const { return editor_->GetPlaceholder(); }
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
