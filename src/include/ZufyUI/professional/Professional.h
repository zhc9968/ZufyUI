#pragma once
#include "ZufyUI/data/DataGrid.h"
#include "ZufyUI/platform/HwndView.h"
#include <filesystem>
#include <regex>
#include <sstream>

namespace ZufyUI {
// Pure imperative command object. No binding expression or declarative node.
class Command {
    std::wstring text_;
    std::function<bool()> canExecute_;
public:
    ZSignal<> Changed;
    std::function<void()> Execute;
    explicit Command(std::wstring text, std::function<void()> execute = {},
                     std::function<bool()> canExecute = {})
        : text_(std::move(text)), canExecute_(std::move(canExecute)),
          Execute(std::move(execute)) {}
    const std::wstring& Text() const { return text_; }
    void SetText(std::wstring text) {
        if (text_ == text) return;
        text_ = std::move(text);
        Changed.Fire();
    }
    bool CanExecute() const { return !canExecute_ || canExecute_(); }
    bool Run() {
        if (!CanExecute() || !Execute) return false;
        Execute();
        return true;
    }
    void NotifyChanged() { Changed.Fire(); }
};

class LogViewer : public ListView {
public:
    struct Entry {
        std::wstring text;
        InfoLevel level = InfoLevel::Info;
    };
private:
    std::deque<Entry> rows_;
    size_t limit_ = 0;
    std::wstring query_;
    std::optional<InfoLevel> level_;
    bool follow_ = true;
    bool Trim() {
        if (!limit_ || rows_.size() <= limit_) return false;
        while (rows_.size() > limit_) rows_.pop_front();
        return true;
    }
    void ApplyFilter() {
        if (query_.empty() && !level_) {
            SetFilter({});
            return;
        }
        SetFilter([this](int index) {
            if (index < 0 || index >= (int)rows_.size()) return false;
            const auto& row = rows_[(size_t)index];
            return (!level_ || row.level == *level_) &&
                row.text.find(query_) != std::wstring::npos;
        });
    }
    void RefreshRows() {
        SetItemProvider((int)rows_.size(), [this](int index) {
            return index >= 0 && index < (int)rows_.size()
                ? rows_[(size_t)index].text : std::wstring{};
        });
        for (int i = 0; i < (int)rows_.size(); ++i) {
            switch (rows_[(size_t)i].level) {
            case InfoLevel::Error:
                SetItemTextColor(i, Color(0.98f, 0.25f, 0.18f, 1.0f)); break;
            case InfoLevel::Warning:
                SetItemTextColor(i, Color(0.93f, 0.56f, 0.10f, 1.0f)); break;
            case InfoLevel::Success:
                SetItemTextColor(i, Color(0.12f, 0.66f, 0.36f, 1.0f)); break;
            default: break;
            }
        }
        ApplyFilter();
        if (follow_ && VisibleCount())
            ScrollToItem(SourceOfVisible(VisibleCount() - 1));
    }
public:
    LogViewer() { SetItemProvider(0, {}); }
    void SetRetention(size_t count) {
        limit_ = count;
        Trim();
        RefreshRows();
    }
    void Append(std::wstring text, InfoLevel level = InfoLevel::Info) {
        rows_.push_back({ std::move(text), level });
        Trim();
        RefreshRows();
    }
    void AppendBatch(std::vector<Entry> entries) {
        for (auto& entry : entries) rows_.push_back(std::move(entry));
        Trim();
        RefreshRows();
    }
    void SetFollowTail(bool follow) { follow_ = follow; }
    void Filter(std::wstring query, std::optional<InfoLevel> level = {}) {
        query_ = std::move(query);
        level_ = level;
        ApplyFilter();
    }
    void Clear() {
        rows_.clear();
        SetItemProvider(0, {});
        SetFilter({});
    }
    size_t Count() const { return rows_.size(); }
};

class CodeEditor : public TextEdit {
    std::wstring original_;
    bool preview_ = false;
    size_t scans_ = 0;
    void RefreshSyntax() {
        static const std::wregex pattern(
            LR"rx(//.*|"(\\.|[^"\\])*"|\b(if|else|for|while|class|struct|auto|return|const|void|int|bool|true|false|namespace|using|public|private|new|delete|switch|case)\b|\b[0-9]+\b)rx");
        const std::wstring& text = GetText();
        const Theme& theme = GetWindow() ? GetWindow()->GetTheme() : ThemeManager::AppTheme();
        const bool dark = theme.isDark;
        const Color comment = dark ? Color(0.42f, 0.72f, 0.48f, 1.0f)
                                   : Color(0.16f, 0.50f, 0.27f, 1.0f);
        const Color keyword = dark ? Color(0.35f, 0.67f, 0.96f, 1.0f)
                                   : Color(0.04f, 0.34f, 0.78f, 1.0f);
        const Color stringColor = dark ? Color(0.82f, 0.58f, 0.40f, 1.0f)
                                       : Color(0.66f, 0.20f, 0.12f, 1.0f);
        const Color numberColor = dark ? Color(0.65f, 0.82f, 0.57f, 1.0f)
                                       : Color(0.04f, 0.47f, 0.29f, 1.0f);
        std::vector<SyntaxSpan> spans;
        for (std::wsregex_iterator it(text.begin(), text.end(), pattern), end;
             it != end; ++it) {
            const wchar_t first = text[(size_t)it->position()];
            const Color color = first == L'/' ? comment
                : (first == L'"' || first == L'\'') ? stringColor
                : iswdigit(first) ? numberColor : keyword;
            spans.push_back({ (int)it->position(), (int)it->length(),
                color });
        }
        ++scans_;
        SetSyntaxSpans(std::move(spans));
    }
public:
    CodeEditor() {
        SetFontFamily(L"Consolas");
        SetShowLineNumbers(true);
        SetShowCurrentLine(true);
        const Theme& theme = ThemeManager::AppTheme();
        Color line = theme.Get(ThemeRole::Accent);
        line.a = 0.10f;
        SetCurrentLineColor(line);
        Color selection = theme.Get(ThemeRole::Accent);
        selection.a = 0.30f;
        SetSelectionColor(selection);
        Connect(TextChanged, [this](const std::wstring&) {
            if (!preview_) RefreshSyntax();
        });
        Connect(UIZSignals::ThemeChanged, [this](Window*) { RefreshSyntax(); });
    }
    size_t LinesScanned() const { return scans_; }
    void Preview(int foldStart = -1, int foldEnd = -1) {
        if (!preview_) original_ = GetText();
        preview_ = true;
        if (foldStart < 0 || foldEnd <= foldStart) {
            RefreshSyntax();
            return;
        }
        std::wistringstream input(original_);
        std::wstring line, output;
        int number = 0;
        while (std::getline(input, line)) {
            const int current = number++;
            if (current > foldStart && current <= foldEnd) continue;
            if (!output.empty()) output += L"\n";
            output += line;
            if (current == foldStart) output += L"  ...";
        }
        SetPlainText(output);
        RefreshSyntax();
    }
    void ResumeEditing() {
        if (!preview_) return;
        preview_ = false;
        SetPlainText(original_);
        RefreshSyntax();
    }
    std::wstring Source() const { return preview_ ? original_ : GetText(); }
    bool IsPreviewing() const { return preview_; }
};

class TerminalView : public TextEdit {
public:
    TerminalView() {
        SetReadOnly(true);
        SetFontFamily(L"Consolas");
        SetBackgroundColor(Color(0.04f, 0.05f, 0.06f, 1.0f));
        SetTextColor(Color(0.82f, 0.87f, 0.89f, 1.0f));
    }
    void Write(const std::wstring& text) {
        AppendPlainText(text);
        SetCursorPosition((int)GetText().size());
    }
    void WriteLine(const std::wstring& text) { Write(text + L"\n"); }
};

class HexView : public ListView {
public:
    HexView() {
        SetFontFamily(L"Consolas");
        SetItemProvider(0, {});
    }
    void SetBytes(std::vector<unsigned char> bytes) {
        const int rows = (int)((bytes.size() + 15) / 16);
        SetItemProvider(rows, [data = std::move(bytes)](int index) {
            wchar_t cell[32]{};
            const size_t start = (size_t)index * 16;
            swprintf_s(cell, L"%08zX   ", start);
            std::wstring text = cell, ascii;
            for (size_t j = 0; j < 16; ++j) {
                if (start + j >= data.size()) {
                    text += L"   ";
                    continue;
                }
                const unsigned value = data[start + j];
                swprintf_s(cell, L"%02X ", value);
                text += cell;
                ascii += value >= 32 && value <= 126 ? (wchar_t)value : L'.';
            }
            return text + L"  " + ascii;
        });
    }
};

class JsonViewer : public TreeView {
    struct Parser {
        const std::wstring& text;
        size_t pos = 0;
        std::vector<std::pair<int, std::wstring>> rows;
        wchar_t Peek() const { return pos < text.size() ? text[pos] : 0; }
        bool Take(wchar_t ch) {
            if (Peek() != ch) return false;
            ++pos;
            return true;
        }
        void Space() { while (Take(L' ') || Take(L'\r') || Take(L'\n') || Take(L'\t')) {} }
        bool Digits() {
            const size_t start = pos;
            while (Peek() >= L'0' && Peek() <= L'9') ++pos;
            return start != pos;
        }
        bool String() {
            if (!Take(L'"')) return false;
            while (!Take(L'"')) {
                if (Peek() < 32) return false;
                if (Take(L'\\')) {
                    if (Take(L'u')) {
                        for (int n = 0; n < 4; ++n)
                            if (!iswxdigit(Peek())) return false;
                            else ++pos;
                        continue;
                    }
                    if (!Peek() || !wcschr(L"\"\\/bfnrt", Peek())) return false;
                }
                ++pos;
            }
            return true;
        }
        bool Value(int parent, int depth, std::wstring prefix) {
            Space();
            if (depth > 128 || rows.size() >= 100000) return false;
            const size_t start = pos;
            const bool object = Take(L'{');
            if (object || Take(L'[')) {
                const wchar_t end = object ? L'}' : L']';
                const int node = (int)rows.size();
                rows.emplace_back(parent, prefix + (object ? L"{}" : L"[]"));
                Space();
                if (Take(end)) return true;
                int index = 0;
                do {
                    Space();
                    std::wstring name;
                    if (object) {
                        const size_t key = pos;
                        if (!String()) return false;
                        name = text.substr(key, pos - key);
                        Space();
                        if (!Take(L':')) return false;
                    }
                    else name = std::to_wstring(index++);
                    if (!Value(node, depth + 1, name + L": ")) return false;
                    Space();
                } while (Take(L','));
                return Take(end);
            }
            if (Peek() == L'"') {
                if (!String()) return false;
            }
            else if (text.compare(pos, 4, L"true") == 0 ||
                     text.compare(pos, 4, L"null") == 0) pos += 4;
            else if (text.compare(pos, 5, L"false") == 0) pos += 5;
            else {
                Take(L'-');
                if (!Take(L'0') && !Digits()) return false;
                if (Take(L'.') && !Digits()) return false;
                if (Take(L'e') || Take(L'E')) {
                    if (!Take(L'+')) Take(L'-');
                    if (!Digits()) return false;
                }
            }
            rows.emplace_back(parent, prefix + text.substr(start, pos - start));
            return true;
        }
    };
public:
    bool SetJson(const std::wstring& json) {
        Parser parser{ json };
        if (!parser.Value(-1, 0, {})) return false;
        parser.Space();
        if (parser.pos != json.size()) return false;
        std::vector<std::shared_ptr<TreeNode>> nodes;
        BeginBatch();
        Clear();
        for (const auto& [parent, text] : parser.rows)
            nodes.push_back(parent < 0 ? AddRoot(text) : AddChild(nodes[(size_t)parent], text));
        if (!nodes.empty()) ExpandNode(nodes.front(), true);
        EndBatch();
        return true;
    }
};

class MarkdownView : public TextEdit {
    static void AppendRun(std::vector<TextRun>& row, std::wstring text,
                          const FontSpec& font, Color color, bool underline = false) {
        if (text.empty()) return;
        if (!row.empty()) {
            auto& previous = row.back();
            const bool same = previous.color.r == color.r && previous.color.g == color.g &&
                previous.color.b == color.b && previous.color.a == color.a &&
                previous.underline == underline && previous.font.familyName == font.familyName &&
                previous.font.size == font.size && previous.font.weight == font.weight &&
                previous.font.style == font.style;
            if (same) {
                previous.text += text;
                return;
            }
        }
        row.push_back({ std::move(text), font, color, underline });
    }

    static std::vector<TextRun> InlineRuns(std::wstring text, FontSpec font,
                                           Color normal, Color accent) {
        std::vector<TextRun> row;
        auto append = [&](std::wstring value, FontSpec f, Color color, bool underline = false) {
            AppendRun(row, std::move(value), f, color, underline);
        };
        for (size_t i = 0; i < text.size();) {
            if (text[i] == L'\\' && i + 1 < text.size()) {
                append(text.substr(i + 1, 1), font, normal);
                i += 2;
                continue;
            }
            if (text[i] == L'`') {
                size_t count = 1;
                while (i + count < text.size() && text[i + count] == L'`') ++count;
                const std::wstring fence(count, L'`');
                const size_t end = text.find(fence, i + count);
                if (end != std::wstring::npos) {
                    FontSpec code = font;
                    code.familyName = L"Consolas";
                    append(text.substr(i + count, end - i - count), code, accent);
                    i = end + count;
                    continue;
                }
            }
            if (text.compare(i, 2, L"**") == 0) {
                const size_t end = text.find(L"**", i + 2);
                if (end != std::wstring::npos) {
                    FontSpec bold = font;
                    bold.weight = DWRITE_FONT_WEIGHT_BOLD;
                    append(text.substr(i + 2, end - i - 2), bold, normal);
                    i = end + 2;
                    continue;
                }
            }
            if (text.compare(i, 2, L"~~") == 0) {
                const size_t end = text.find(L"~~", i + 2);
                if (end != std::wstring::npos) {
                    append(text.substr(i + 2, end - i - 2), font, normal);
                    i = end + 2;
                    continue;
                }
            }
            if (text[i] == L'*' || text[i] == L'_') {
                const wchar_t marker = text[i];
                const size_t end = text.find(marker, i + 1);
                if (end != std::wstring::npos && end > i + 1) {
                    FontSpec italic = font;
                    italic.style = DWRITE_FONT_STYLE_ITALIC;
                    append(text.substr(i + 1, end - i - 1), italic, normal);
                    i = end + 1;
                    continue;
                }
            }
            if (text[i] == L'[') {
                const size_t labelEnd = text.find(L"](", i + 1);
                const size_t targetEnd = labelEnd == std::wstring::npos
                    ? std::wstring::npos : text.find(L')', labelEnd + 2);
                if (labelEnd != std::wstring::npos && targetEnd != std::wstring::npos) {
                    append(text.substr(i + 1, labelEnd - i - 1), font, accent, true);
                    i = targetEnd + 1;
                    continue;
                }
            }
            append(text.substr(i, 1), font, normal);
            ++i;
        }
        return row;
    }
public:
    void SetMarkdown(const std::wstring& markdown) {
        const Theme& theme = GetWindow() ? GetWindow()->GetTheme() : ThemeManager::AppTheme();
        std::vector<std::vector<TextRun>> lines;
        std::wistringstream input(markdown);
        std::wstring line;
        bool code = false;
        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == L'\r') line.pop_back();
            if (!line.empty() && line.front() == L'\uFEFF') line.erase(0, 1);
            if (line.starts_with(L"```")) {
                code = !code;
                continue;
            }
            FontSpec font = GetEffectiveFontSpec();
            const Color normal = theme.Get(ThemeRole::Text);
            const Color accent = theme.Get(ThemeRole::Accent);
            if (code) {
                font.familyName = L"Consolas";
                lines.push_back({ TextRun{ line, font, accent, false } });
                continue;
            }
            size_t inlineStart = 0;
            if (line.starts_with(L"- ") || line.starts_with(L"* ")) {
                AppendRun(lines.emplace_back(), L"  \u2022 ", font, accent);
                inlineStart = 2;
            }
            else {
                const size_t level = line.find_first_not_of(L'#');
                if (level >= 1 && level <= 6 && line.size() > level && line[level] == L' ') {
                    line.erase(0, level + 1);
                    font.size += (float)(7 - level) * 2.0f;
                    font.weight = DWRITE_FONT_WEIGHT_BOLD;
                }
                else if (line.starts_with(L"> ")) {
                    line.erase(0, 2);
                    font.style = DWRITE_FONT_STYLE_ITALIC;
                }
            }
            auto runs = InlineRuns(line.substr(inlineStart), font, normal, accent);
            if (inlineStart != 0)
                for (auto& run : runs) lines.back().push_back(std::move(run));
            else {
                lines.emplace_back();
                lines.back() = std::move(runs);
            }
        }
        SetRichText(lines);
    }
};

class MarkdownEditor : public SplitView {
    std::shared_ptr<TextEdit> source_ = std::make_shared<TextEdit>();
    std::shared_ptr<MarkdownView> preview_ = std::make_shared<MarkdownView>();
public:
    MarkdownEditor() {
        SetFirst(source_);
        SetSecond(preview_);
        SetMinFirst(120.0f);
        SetMinSecond(120.0f);
        Connect(source_->TextChanged, [this](const std::wstring& text) {
            preview_->SetMarkdown(text);
        });
    }
    std::shared_ptr<TextEdit> Editor() const { return source_; }
    std::shared_ptr<MarkdownView> Preview() const { return preview_; }
    void SetMarkdown(const std::wstring& text) { source_->SetPlainText(text); }
    std::wstring GetMarkdown() const { return source_->GetText(); }
};

class ImageViewer : public UIElement {
    std::shared_ptr<Image> image_;
    float zoom_ = 1.0f, angle_ = 0.0f, panX_ = 0.0f, panY_ = 0.0f;
    float lastX_ = 0.0f, lastY_ = 0.0f;
    bool dragging_ = false;
public:
    void SetImage(std::shared_ptr<Image> image) {
        image_ = std::move(image);
        ResetView();
    }
    std::shared_ptr<Image> GetImage() const { return image_; }
    void ResetView() {
        zoom_ = 1.0f;
        angle_ = panX_ = panY_ = 0.0f;
        RequestRepaint();
    }
    void SetZoom(float factor) {
        zoom_ = clamp(factor, 0.05f, 32.0f);
        RequestRepaint();
    }
    float Zoom() const { return zoom_; }
    void Rotate(float degrees) {
        angle_ = fmodf(angle_ + degrees, 360.0f);
        RequestRepaint();
    }
    bool OnMouseWheel(float, float dy) override {
        SetZoom(zoom_ * powf(1.12f, dy));
        return true;
    }
    void OnMouseDown(float x, float y) override {
        dragging_ = true;
        lastX_ = x;
        lastY_ = y;
    }
    void OnMouseMove(float x, float y) override {
        if (!dragging_) return;
        panX_ += x - lastX_;
        panY_ += y - lastY_;
        lastX_ = x;
        lastY_ = y;
        RequestRepaint();
    }
    void OnMouseUp(float, float) override { dragging_ = false; }
    void OnPointerCancel() override { dragging_ = false; }
    Size MeasureOverride(const Size& available) override {
        const float width = width_ > 0.0f ? width_
            : (available.width != FLT_MAX ? available.width : 640.0f);
        const float height = height_ > 0.0f ? height_
            : (available.height != FLT_MAX ? available.height : 400.0f);
        return Size(min(width, 640.0f), min(height, 400.0f));
    }
    void Draw(ID2D1RenderTarget* rt) override {
        if (!rt || !image_ || image_->IsNull() || arrangedRect_.width <= 0.0f ||
            arrangedRect_.height <= 0.0f)
            return;
        const float w = (float)image_->Width(), h = (float)image_->Height();
        if (w <= 0.0f || h <= 0.0f) return;
        const float scale = min(arrangedRect_.width / w, arrangedRect_.height / h) * zoom_;
        D2D1_POINT_2F center{
            arrangedRect_.x + arrangedRect_.width * 0.5f + panX_,
            arrangedRect_.y + arrangedRect_.height * 0.5f + panY_ };
        D2D1::Matrix3x2F old;
        rt->GetTransform(&old);
        rt->PushAxisAlignedClip(arrangedRect_.ToD2D(), D2D1_ANTIALIAS_MODE_ALIASED);
        rt->SetTransform(D2D1::Matrix3x2F::Rotation(angle_, center) * old);
        image_->Draw(rt, Rect(center.x - w * scale * 0.5f,
            center.y - h * scale * 0.5f, w * scale, h * scale));
        rt->SetTransform(old);
        rt->PopAxisAlignedClip();
    }
};

enum class DockSide { Left, Top, Right, Bottom, Fill };

class DockingManager : public SplitView {
    std::shared_ptr<UIElement> work_;
    struct Panel {
        std::wstring id;
        DockSide edge = DockSide::Left;
        float fraction = 0.25f;
        bool visible = true;
        std::shared_ptr<UIElement> element;
        std::shared_ptr<SplitView> split;
    };
    std::vector<Panel> panels_;
    void Rebuild() {
        SetFirst(nullptr);
        SetSecond(nullptr);
        for (auto& panel : panels_) panel.split.reset();
        auto inner = work_;
        for (auto& panel : panels_) {
            if (!panel.visible || !panel.element) continue;
            auto split = std::make_shared<SplitView>();
            const bool leading = panel.edge == DockSide::Left || panel.edge == DockSide::Top;
            split->SetOrientation(panel.edge == DockSide::Top || panel.edge == DockSide::Bottom
                ? SplitView::Orientation::Horizontal
                : SplitView::Orientation::Vertical);
            split->SetFirst(leading ? panel.element : inner);
            split->SetSecond(leading ? inner : panel.element);
            split->SetSplitRatio(leading ? panel.fraction : 1.0f - panel.fraction);
            panel.split = split;
            inner = split;
        }
        SetFirst(inner);
        InvalidateLayout();
        RequestRepaint();
    }
public:
    void SetWorkspace(std::shared_ptr<UIElement> content) {
        if (!content || content.get() == this || content->GetParent()) return;
        work_ = std::move(content);
        Rebuild();
    }
    bool AddPane(const std::wstring& id, DockSide edge, float fraction,
                 std::shared_ptr<UIElement> element) {
        if (!work_ || id.empty() || !element || element->GetParent() ||
            edge < DockSide::Left || edge >= DockSide::Fill ||
            fraction <= 0.0f || fraction >= 1.0f)
            return false;
        if (std::any_of(panels_.begin(), panels_.end(),
            [&](const Panel& panel) { return panel.id == id; }))
            return false;
        panels_.push_back({ id, edge, fraction, true, std::move(element), {} });
        Rebuild();
        return true;
    }
    bool DockPane(const std::wstring& id, DockSide edge) {
        for (auto& panel : panels_) {
            if (panel.id != id) continue;
            if (edge < DockSide::Left || edge >= DockSide::Fill) return false;
            panel.edge = edge;
            panel.visible = true;
            Rebuild();
            return true;
        }
        return false;
    }
    std::shared_ptr<UIElement> RemovePane(const std::wstring& id) {
        auto it = std::find_if(panels_.begin(), panels_.end(),
            [&](const Panel& panel) { return panel.id == id; });
        if (it == panels_.end()) return {};
        auto element = it->element;
        panels_.erase(it);
        Rebuild();
        return element;
    }
    size_t PaneCount() const { return panels_.size(); }
    bool SetPaneVisible(const std::wstring& id, bool visible) {
        for (auto& panel : panels_) {
            if (panel.id != id) continue;
            panel.visible = visible;
            Rebuild();
            return true;
        }
        return false;
    }
};

class RibbonBar : public TabView {
public:
    int AddGroup(std::wstring title, const std::vector<std::shared_ptr<Command>>& commands) {
        auto row = std::make_shared<RowBox>();
        row->SetSpacing(6.0f);
        for (const auto& command : commands) {
            if (!command) continue;
            auto button = std::make_shared<Button>();
            button->SetText(command->Text());
            button->SetEnabled(command->CanExecute());
            Connect(button->Clicked, [weakCommand = std::weak_ptr<Command>(command)] {
                if (auto live = weakCommand.lock()) live->Run();
            });
            Connect(command->Changed, [weak = std::weak_ptr<Button>(button),
                                       weakCommand = std::weak_ptr<Command>(command)] {
                if (auto live = weak.lock()) {
                    if (auto cmd = weakCommand.lock()) {
                        live->SetText(cmd->Text());
                        live->SetEnabled(cmd->CanExecute());
                    }
                }
            });
            row->AddChild(button);
        }
        return AddTab(std::move(title), row);
    }
};

class WebView : public HwndView {
public:
    enum class Status { Pending, MissingLoader, MissingRuntime, Failed, Ready };
    explicit WebView(HWND parent) : HwndView(parent, true) { SetObscured(true); }
    ~WebView() override { Close(); }
    Status State() const { return status_; }
    bool IsAttached() const { return navigate_ != nullptr && status_ == Status::Ready; }
    void SetFallback(std::wstring text) {
        fallback_ = std::move(text);
        RequestRepaint();
    }
    Status Probe(HMODULE loader) {
        if (!navigate_) {
            status_ = !loader ? Status::MissingLoader
                : RuntimeAvailable(loader) ? Status::Pending : Status::MissingRuntime;
            SetObscured(true);
        }
        return status_;
    }
    static bool RuntimeAvailable(HMODULE loader) {
        if (!loader) return false;
        using Query = HRESULT(STDAPICALLTYPE*)(PCWSTR, LPWSTR*);
        auto fn = reinterpret_cast<Query>(
            GetProcAddress(loader, "GetAvailableCoreWebView2BrowserVersionString"));
        if (!fn) return false;
        LPWSTR version = nullptr;
        const bool found = SUCCEEDED(fn(nullptr, &version)) && version && *version;
        CoTaskMemFree(version);
        return found;
    }
    template<class Controller, class Core>
    void Attach(Controller* controller, Core* core) {
        Close();
        if (!controller || !core || !GetHostHwnd()) {
            status_ = Status::Failed;
            return;
        }
        ComPtr<Controller> handle = controller;
        ComPtr<Core> browser = core;
        navigate_ = [browser](const wchar_t* url) { return browser->Navigate(url); };
        resize_ = [handle](HWND hwnd) {
            RECT rect{};
            if (GetClientRect(hwnd, &rect)) handle->put_Bounds(rect);
        };
        close_ = [handle]() { handle->Close(); };
        resize_(GetHostHwnd());
        status_ = Status::Ready;
        SetObscured(false);
        RequestRepaint();
    }
    void Close() {
        if (close_) {
            close_();
            close_ = nullptr;
        }
        navigate_ = nullptr;
        resize_ = nullptr;
        status_ = Status::Pending;
        SetObscured(true);
        RequestRepaint();
    }
    HRESULT Navigate(const std::wstring& url) {
        return navigate_ ? navigate_(url.c_str()) : E_PENDING;
    }
    void Draw(ID2D1RenderTarget* rt) override {
        if (navigate_ || !rt || !GetFontFormat()) return;
        ComPtr<ID2D1SolidColorBrush> brush;
        const Theme& theme = GetWindow() ? GetWindow()->GetTheme() : ThemeManager::AppTheme();
        if (FAILED(rt->CreateSolidColorBrush(theme.Get(ThemeRole::Text).ToD2D(), &brush)))
            return;
        const std::wstring message = fallback_.empty()
            ? (status_ == Status::Pending ? L"Loading WebView2..." : L"WebView2 unavailable")
            : fallback_;
        rt->DrawText(message.c_str(), (UINT32)message.size(), GetFontFormat(),
            arrangedRect_.ToD2D(), brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void ArrangeOverride(const Rect& rect) override {
        HwndView::ArrangeOverride(rect);
        if (resize_) resize_(GetHostHwnd());
    }
private:
    std::function<HRESULT(const wchar_t*)> navigate_;
    std::function<void(HWND)> resize_;
    std::function<void()> close_;
    Status status_ = Status::Pending;
    std::wstring fallback_;
};

class DiagramCanvas : public UIElement {
public:
    struct Node {
        std::wstring title;
        float x = 0.0f, y = 0.0f, width = 120.0f, height = 36.0f;
    };
private:
    std::vector<Node> nodes_;
    std::vector<std::pair<int, int>> edges_;
    std::vector<int> selection_;
    int dragging_ = -1;
    float lastX_ = 0.0f, lastY_ = 0.0f;
    float textPadding_ = 10.0f;
    Label::HAlign textAlign_ = Label::HAlign::Center;
    int NodeAt(float x, float y) const {
        for (int i = (int)nodes_.size(); i-- > 0;) {
            const auto& node = nodes_[(size_t)i];
            if (x >= arrangedRect_.x + node.x && x <= arrangedRect_.x + node.x + node.width &&
                y >= arrangedRect_.y + node.y && y <= arrangedRect_.y + node.y + node.height)
                return i;
        }
        return -1;
    }
public:
    bool PreventCycles = false;
    std::function<bool(int, int)> ValidateLink;
    ZSignal<int> SelectionChanged;
    int AddNode(std::wstring title, float x, float y) {
        nodes_.push_back({ std::move(title), x, y, 120.0f, 36.0f });
        RequestRepaint();
        return (int)nodes_.size() - 1;
    }
    bool Link(int from, int to) {
        if (from < 0 || to < 0 || from == to ||
            max(from, to) >= (int)nodes_.size())
            return false;
        if (std::find(edges_.begin(), edges_.end(), std::pair{ from, to }) != edges_.end())
            return false;
        if (ValidateLink && !ValidateLink(from, to)) return false;
        if (PreventCycles) {
            std::vector<bool> visited(nodes_.size());
            std::vector<int> pending{ to };
            while (!pending.empty()) {
                const int next = pending.back();
                pending.pop_back();
                if (next == from) return false;
                if (visited[(size_t)next]) continue;
                visited[(size_t)next] = true;
                for (const auto& edge : edges_)
                    if (edge.first == next) pending.push_back(edge.second);
            }
        }
        edges_.push_back({ from, to });
        RequestRepaint();
        return true;
    }
    bool Selected(int index) const {
        return std::find(selection_.begin(), selection_.end(), index) != selection_.end();
    }
    void Select(int index, bool toggle = false) {
        if (index < 0 || index >= (int)nodes_.size()) return;
        if (!toggle) selection_.clear();
        auto it = std::find(selection_.begin(), selection_.end(), index);
        if (it != selection_.end()) selection_.erase(it);
        else selection_.push_back(index);
        SelectionChanged.Fire(index);
        RequestRepaint();
    }
    size_t NodeCount() const { return nodes_.size(); }
    size_t EdgeCount() const { return edges_.size(); }
    void SetNodeTextPadding(float padding) {
        textPadding_ = max(0.0f, padding);
        RequestRepaint();
    }
    float GetNodeTextPadding() const { return textPadding_; }
    void SetNodeTextAlignment(Label::HAlign alignment) {
        textAlign_ = alignment;
        RequestRepaint();
    }
    Label::HAlign GetNodeTextAlignment() const { return textAlign_; }
    Size MeasureOverride(const Size& available) override {
        return Size(min(available.width, 720.0f), min(available.height, 420.0f));
    }
    void OnMouseDown(float x, float y) override {
        dragging_ = NodeAt(x, y);
        lastX_ = x;
        lastY_ = y;
        if (dragging_ >= 0) Select(dragging_, GetKeyState(VK_CONTROL) < 0);
    }
    void OnMouseMove(float x, float y) override {
        if (dragging_ < 0) return;
        auto& node = nodes_[(size_t)dragging_];
        node.x += x - lastX_;
        node.y += y - lastY_;
        lastX_ = x;
        lastY_ = y;
        RequestRepaint();
    }
    void OnMouseUp(float, float) override { dragging_ = -1; }
    void OnPointerCancel() override { dragging_ = -1; }
    void Draw(ID2D1RenderTarget* rt) override {
        if (!rt) return;
        const Theme& theme = GetWindow() ? GetWindow()->GetTheme() : ThemeManager::AppTheme();
        ComPtr<ID2D1SolidColorBrush> brush;
        if (FAILED(rt->CreateSolidColorBrush(theme.Get(ThemeRole::Border).ToD2D(), &brush)))
            return;
        for (const auto& [from, to] : edges_) {
            const auto& a = nodes_[(size_t)from];
            const auto& b = nodes_[(size_t)to];
            rt->DrawLine(
                D2D1::Point2F(arrangedRect_.x + a.x + a.width,
                    arrangedRect_.y + a.y + a.height * 0.5f),
                D2D1::Point2F(arrangedRect_.x + b.x,
                    arrangedRect_.y + b.y + b.height * 0.5f),
                brush.Get(), 1.5f);
        }
        FontSpec font = GetEffectiveFontSpec();
        IDWriteTextFormat* format = FontManager::Instance().GetFormat(font);
        for (int i = 0; i < (int)nodes_.size(); ++i) {
            const auto& node = nodes_[(size_t)i];
            const D2D1_RECT_F box = D2D1::RectF(
                arrangedRect_.x + node.x, arrangedRect_.y + node.y,
                arrangedRect_.x + node.x + node.width,
                arrangedRect_.y + node.y + node.height);
            brush->SetColor((Selected(i) ? theme.Get(ThemeRole::Accent)
                : theme.Get(ThemeRole::SurfaceRaised)).ToD2D());
            rt->FillRoundedRectangle(D2D1::RoundedRect(box, 6.0f, 6.0f), brush.Get());
            brush->SetColor(theme.Get(ThemeRole::Border).ToD2D());
            rt->DrawRoundedRectangle(D2D1::RoundedRect(box, 6.0f, 6.0f), brush.Get(), 1.0f);
            brush->SetColor((Selected(i) ? theme.Get(ThemeRole::TextOnAccent)
                : theme.Get(ThemeRole::Text)).ToD2D());
            if (format) {
                const Rect inner(box.left + textPadding_, box.top + 3.0f,
                    max(1.0f, box.right - box.left - textPadding_ * 2.0f),
                    max(1.0f, box.bottom - box.top - 6.0f));
                auto layout = FontManager::Instance().GetStyledLayout(node.title, format,
                    inner.width, inner.height, true, (int)textAlign_, 1, 0.0f, 1);
                if (layout)
                    rt->DrawTextLayout(D2D1::Point2F(inner.x, inner.y), layout.Get(), brush.Get());
            }
        }
    }
};
}
