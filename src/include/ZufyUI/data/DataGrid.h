#pragma once
#include "ZufyUI/data/TreeView.h"
#include "ZufyUI/controls/ExtraFormControls.h"

namespace ZufyUI {

    // ============================ ViewDataSource / DataGrid ============================
    // Pure imperative data contracts. There is no MVVM, binding expression, or JSON UI.
    struct ViewDataSource {
        int rows = 0, columns = 1;
        std::function<std::wstring(int, int)> read;
        std::function<void(int, int, const std::wstring&)> write;
        std::function<int(int)> parent;
        std::function<std::wstring(int)> header;
        std::wstring Text(int row, int col) const {
            return read && row >= 0 && row < rows && col >= 0 && col < columns
                ? read(row, col) : std::wstring{};
        }
    };

    inline void BindSource(ListView& view, std::shared_ptr<ViewDataSource> source, int column = 0) {
        view.SetItemProvider(source ? max(0, source->rows) : 0,
            [source, column](int row) { return source->Text(row, column); });
    }

    inline void BindSource(TableView& view, std::shared_ptr<ViewDataSource> source) {
        view.SetCellLabelProvider(
            source ? max(0, source->rows) : 0,
            source ? max(1, source->columns) : 1,
            [source](int row, int col, Label& label) {
                label.SetTextFast(source->Text(row, col));
            });
        if (source && source->header)
            for (int col = 0; col < source->columns; ++col)
                view.SetHeaderLabel(col, source->header(col));
    }

    inline void BindSource(TreeView& view, std::shared_ptr<ViewDataSource> source) {
        view.Clear();
        if (!source) return;
        view.SetColumnCount(max(1, source->columns));
        std::vector<std::shared_ptr<TreeNode>> nodes;
        view.BeginBatch();
        struct End { TreeView& tree; ~End() { tree.EndBatch(); } } end{ view };
        for (int row = 0; row < source->rows; ++row) {
            const int parent = source->parent ? source->parent(row) : -1;
            std::vector<std::wstring> cells;
            for (int col = 0; col < max(1, source->columns); ++col)
                cells.push_back(source->Text(row, col));
            nodes.push_back(parent >= 0 && parent < row && parent < (int)nodes.size()
                ? view.AddChild(nodes[parent], cells) : view.AddRoot(cells));
        }
    }

    inline void NavigationView::RefreshVisibility() {
        rail_->BeginBatch();
        rail_->Clear();
        nodes_.clear();
        nodes_.reserve(entries_.size());
        for (size_t i = 0; i < entries_.size(); ++i) {
            auto node = entries_[i].parent < 0
                ? rail_->AddRoot(entries_[i].name)
                : rail_->AddChild(nodes_[(size_t)entries_[i].parent], entries_[i].name);
            node->userData = (void*)(intptr_t)(i + 1);
            node->expanded = entries_[i].expanded;
            nodes_.push_back(node);
        }
        rail_->EndBatch();
        if (current_ < nodes_.size()) rail_->SetSelectedNode(nodes_[current_]);
    }

    inline NavigationView::NavigationView() {
        SetSpacing(8.0f);
        rail_ = std::make_shared<TreeView>();
        rail_->SetButtonMode(true);
        rail_->SetColumnCount(1);
        rail_->SetHeaderVisible(false);
        rail_->SetGridVisible(false);
        rail_->SetRootDecorated(true);
        rail_->SetRowHeight(34.0f);
        rail_->SetIndent(16.0f);
        rail_->SetButtonSpacing(3.0f);
        rail_->SetButtonCornerRadius(6.0f);
        rail_->SetWidth(192.0f);
        rail_->SetFillHeight(true);
        Connect(rail_->NodeClicked, [this](std::shared_ptr<TreeNode> node) {
            const intptr_t value = (intptr_t)node->userData;
            if (value > 0 && value <= (intptr_t)entries_.size())
                Select((size_t)(value - 1));
        });
        Connect(rail_->ExpandChanged, [this](std::shared_ptr<TreeNode> node, bool expanded) {
            const intptr_t value = node ? (intptr_t)node->userData : 0;
            if (value > 0 && value <= (intptr_t)entries_.size())
                entries_[(size_t)(value - 1)].expanded = expanded;
        });
        host_->SetFillWidth(true);
        host_->SetFillHeight(true);
        AddChild(rail_);
        AddChild(host_);
    }

    inline void NavigationView::SetExpanded(size_t index, bool expanded) {
        if (index >= entries_.size()) return;
        entries_[index].expanded = expanded;
        if (!IsPageVisible(current_)) Select(index);
        RefreshVisibility();
        InvalidateLayout();
    }

    inline void NavigationView::Select(size_t index) {
        if (index >= entries_.size()) return;
        bool hierarchyChanged = false;
        for (int parent = entries_[index].parent; parent >= 0;
             parent = entries_[(size_t)parent].parent) {
            if (!entries_[(size_t)parent].expanded) {
                entries_[(size_t)parent].expanded = true;
                hierarchyChanged = true;
            }
        }
        if (index == current_ && !hierarchyChanged) return;
        current_ = index;
        host_->NavigateTo((int)index);
        if (hierarchyChanged || index >= nodes_.size()) RefreshVisibility();
        else rail_->SetSelectedNode(nodes_[index]);
        Changed.Fire((int)index);
    }

    inline void NavigationView::AddPage(std::wstring name, std::shared_ptr<UIElement> content) {
        if (!content || content->GetParent()) return;
        auto page = std::make_shared<Page>();
        page->SetFillWidth(true);
        page->SetFillHeight(true);
        page->SetContent(std::move(content));
        host_->AddPage(page);
        entries_.push_back({ name, page, -1, false });
        RefreshVisibility();
    }

    inline void NavigationView::RemovePage(size_t index) {
        if (index >= entries_.size()) return;
        entries_.erase(entries_.begin() + (ptrdiff_t)index);
        for (auto& entry : entries_)
            if (entry.parent == (int)index) entry.parent = -1;
            else if (entry.parent > (int)index) --entry.parent;
        host_->RemovePage((int)index);
        current_ = entries_.empty() ? 0 : min(current_, entries_.size() - 1);
        RefreshVisibility();
        Changed.Fire(entries_.empty() ? -1 : (int)current_);
    }

    enum class GridEditor { Text, Number, Choice, Boolean };
    struct GridQuery {
        int offset = 0, limit = 100, sortColumn = -1;
        bool ascending = true;
        std::wstring filter;
    };
    struct GridPage {
        int total = 0;
        std::vector<std::wstring> headers;
        std::vector<std::vector<std::wstring>> rows;
    };
    using GridFetcher = std::function<GridPage(const GridQuery&, AsyncCancelToken)>;

    namespace detail {
        class CommandHistory {
            struct Operation { std::function<void()> apply, undo; };
            using Group = std::vector<Operation>;
            std::vector<Group> past_, future_;
            Group current_;
            unsigned depth_ = 0;
            bool running_ = false;
            struct Guard {
                bool& flag;
                explicit Guard(bool& value) : flag(value) { flag = true; }
                ~Guard() { flag = false; }
            };
        public:
            void BeginGroup() { if (!running_) ++depth_; }
            void EndGroup() {
                if (!running_ && depth_ && !--depth_ && !current_.empty()) {
                    past_.push_back(std::move(current_));
                    current_.clear();
                }
            }
            bool Execute(std::function<void()> apply, std::function<void()> undo) {
                if (running_ || !apply || !undo) return false;
                Guard guard(running_);
                apply();
                future_.clear();
                current_.push_back({ std::move(apply), std::move(undo) });
                if (!depth_) {
                    past_.push_back(std::move(current_));
                    current_.clear();
                }
                return true;
            }
            bool CanUndo() const { return !running_ && !depth_ && !past_.empty(); }
            bool CanRedo() const { return !running_ && !depth_ && !future_.empty(); }
            bool Undo() {
                if (!CanUndo()) return false;
                Guard guard(running_);
                auto& group = past_.back();
                for (auto it = group.rbegin(); it != group.rend(); ++it) it->undo();
                future_.push_back(std::move(group));
                past_.pop_back();
                return true;
            }
            bool Redo() {
                if (!CanRedo()) return false;
                Guard guard(running_);
                for (auto& operation : future_.back()) operation.apply();
                past_.push_back(std::move(future_.back()));
                future_.pop_back();
                return true;
            }
        };
    }

    class DataGrid : public TableView {
        GridFetcher fetch_;
        GridQuery query_;
        int total_ = 0;
        std::shared_ptr<AsyncTask<GridPage>> request_;
        std::shared_ptr<int> generation_;
        std::shared_ptr<ViewDataSource> source_;
        std::vector<int> order_;
        struct Editor { GridEditor kind = GridEditor::Text; std::vector<std::wstring> choices; };
        std::unordered_map<int, Editor> editors_;
        std::unordered_map<int, std::function<bool(const std::wstring&)>> filters_;
        detail::CommandHistory history_;
        bool preview_ = false;

        int SourceColumn(int column) const {
            return column >= 0 && column < (int)order_.size() ? order_[column] : -1;
        }
        void InstallHeaders() {
            for (int col = 0; col < (int)order_.size(); ++col) {
                const int sourceCol = order_[col];
                SetHeaderLabel(col, source_ && source_->header
                    ? source_->header(sourceCol) : std::to_wstring(sourceCol + 1));
            }
        }
    public:
        ZSignal<int, int> PageLoaded;
        ZSignal<std::exception_ptr> PageFailed;
        std::function<void(int, int, Label&)> FormatCell;
        std::function<bool(int, int, const std::wstring&)> ValidateCell;

        DataGrid() {
            SetMarqueeEnabled(true);
        }
        ~DataGrid() override { CancelPage(); }

        void CancelPage() {
            generation_.reset();
            if (auto task = std::exchange(request_, {})) task->Cancel();
        }
        bool Loading() const { return request_ != nullptr; }
        int TotalRows() const { return fetch_ ? total_ : GetRowCount(); }
        const GridQuery& CurrentPage() const { return query_; }

        bool LoadPage(GridQuery query) {
            if (!fetch_ || !detail::g_uiDispatcherWindow || query.offset < 0 ||
                query.limit < 1 || query.sortColumn < -1)
                return false;
            CancelPage();
            generation_ = std::make_shared<int>(0);
            const std::weak_ptr<int> active = generation_;
            request_ = RunAsync<GridPage>(AsyncOwner(lifetime_),
                [fetch = fetch_, query](AsyncCancelToken token, AsyncProgress) {
                    token.ThrowIfCancellationRequested();
                    auto page = fetch(query, token);
                    token.ThrowIfCancellationRequested();
                    if (page.total < 0 || page.headers.empty() ||
                        page.rows.size() > (size_t)query.limit ||
                        page.rows.size() > (size_t)max(0, page.total - query.offset) ||
                        std::any_of(page.rows.begin(), page.rows.end(),
                            [&](const auto& row) { return row.size() != page.headers.size(); }))
                        throw std::invalid_argument("Invalid server grid page");
                    return page;
                },
                [this, active, query](GridPage page) {
                    if (active.expired()) return;
                    auto data = std::make_shared<GridPage>(std::move(page));
                    auto view = std::make_shared<ViewDataSource>();
                    view->rows = (int)data->rows.size();
                    view->columns = (int)data->headers.size();
                    view->header = [data](int col) { return data->headers.at(col); };
                    view->read = [data](int row, int col) { return data->rows.at(row).at(col); };
                    request_.reset();
                    query_ = query;
                    total_ = data->total;
                    InstallSource(view);
                    if (!active.expired()) PageLoaded.Fire(query.offset, total_);
                },
                [this, active](std::exception_ptr error) {
                    if (active.expired()) return;
                    request_.reset();
                    PageFailed.Fire(error);
                },
                {},
                [this, active] { if (!active.expired()) request_.reset(); });
            return request_ != nullptr;
        }

        bool SetServerSource(GridFetcher fetch, GridQuery initial = {}) {
            if (!fetch || !detail::g_uiDispatcherWindow || initial.offset < 0 ||
                initial.limit < 1 || initial.sortColumn < -1)
                return false;
            fetch_ = std::move(fetch);
            return LoadPage(initial);
        }

        void SetSource(std::shared_ptr<ViewDataSource> source) {
            CancelPage();
            fetch_ = {};
            query_ = {};
            total_ = 0;
            InstallSource(std::move(source));
        }

    private:
        void SyncEditorsToColumns() {
            TableView::ClearEditorOverrides();
            for (int display = 0; display < (int)order_.size(); ++display) {
                const auto it = editors_.find(order_[(size_t)display]);
                if (it == editors_.end()) continue;
                const Editor& editor = it->second;
                const DataEditKind mapped =
                    editor.kind == GridEditor::Number ? DataEditKind::Number :
                    editor.kind == GridEditor::Choice ? DataEditKind::Choice :
                    editor.kind == GridEditor::Boolean ? DataEditKind::Boolean : DataEditKind::Text;
                TableView::SetColumnEditor(display, mapped, editor.choices);
            }
        }
        void InstallSource(std::shared_ptr<ViewDataSource> source) {
            if (IsEditing()) CancelEdit();
            source_ = std::move(source);
            order_.clear();
            history_ = {};
            editors_.clear();
            TableView::ClearEditorOverrides();
            filters_.clear();
            ClearFilter();
            ClearViewSort();
            if (!source_) {
                SetCellLabelProvider(0, 1, {});
                return;
            }
            for (int col = 0; col < source_->columns; ++col) order_.push_back(col);
            SetCellLabelProvider(source_->rows, source_->columns,
                [this](int row, int col, Label& label) {
                    const int sourceCol = SourceColumn(col);
                    label.SetTextFast(source_->Text(row, sourceCol));
                    if (FormatCell) FormatCell(row, sourceCol, label);
                });
            SetEditValidator([this](const DataEditRequest& request, const std::wstring& value) {
                if (!source_) return DataEditResult::Reject(detail::DataEditText(
                    L"Data source is no longer available", L"数据源已不可用"));
                const int sourceCol = SourceColumn(request.column);
                if (sourceCol < 0) return DataEditResult::Reject(detail::DataEditText(
                    L"Column is no longer available", L"列已不可用"));
                if (ValidateCell && !ValidateCell(request.row, sourceCol, value))
                    return DataEditResult::Reject(detail::DataEditText(
                        L"Input did not pass validation", L"输入未通过校验"));
                return DataEditResult::Accept();
            });
            SetEditCommitter([this](const DataEditRequest& request, const std::wstring& value) {
                if (!source_ || !source_->write)
                    return DataEditResult::Reject(detail::DataEditText(
                        L"Data source is read-only", L"数据源为只读"));
                const int sourceCol = SourceColumn(request.column);
                if (sourceCol < 0) return DataEditResult::Reject(detail::DataEditText(
                    L"Column is no longer available", L"列已不可用"));
                return ApplyCell(request.row, sourceCol, value)
                    ? DataEditResult::Accept() : DataEditResult::Reject(detail::DataEditText(
                        L"Commit failed", L"提交失败"));
            });
            // TableView's base minimum is intentionally 40 DIP for raw grids.
            // DataGrid is a ready-to-use view, so start with readable equal
            // columns; callers can still resize/reorder them afterwards.
            const float width = width_ > 0.0f ? width_ : TableView::DefaultWidth;
            for (int col = 0; col < source_->columns; ++col)
                SetColumnWidth(col, max(120.0f, width / max(1, source_->columns)));
            InstallHeaders();
            RefreshCells();
        }

    public:
        void SetHoverPreview(bool on) {
            preview_ = on;
            if (!on) SetToolTip(L"");
        }
        std::shared_ptr<ViewDataSource> GetSource() const { return source_; }
        std::wstring GetCellText(int row, int displayColumn) const {
            const int sourceCol = SourceColumn(displayColumn);
            return row >= 0 && row < GetRowCount() && sourceCol >= 0 && source_
                ? source_->Text(row, sourceCol) : std::wstring{};
        }

        bool SetColumnFilter(int column, std::function<bool(const std::wstring&)> predicate) {
            const int sourceCol = SourceColumn(column);
            if (sourceCol < 0 || !source_) return false;
            if (predicate) filters_[sourceCol] = std::move(predicate);
            else filters_.erase(sourceCol);
            if (filters_.empty()) ClearFilter();
            else SetFilter([this](int row) {
                for (const auto& [col, accept] : filters_)
                    if (!accept(source_->Text(row, col))) return false;
                return true;
            });
            return true;
        }

        void SortColumn(int column, bool ascending = true) {
            const int sourceCol = SourceColumn(column);
            if (!source_ || sourceCol < 0) return;
            if (fetch_) {
                GridQuery query = query_;
                query.offset = 0;
                query.sortColumn = sourceCol;
                query.ascending = ascending;
                LoadPage(query);
                return;
            }
            SetViewComparator([source = source_, sourceCol](int a, int b) {
                return source->Text(a, sourceCol) < source->Text(b, sourceCol);
            });
            SortView(ascending);
        }

        void MoveColumn(int from, int to) {
            if (from == to || SourceColumn(from) < 0 || SourceColumn(to) < 0) return;
            if (IsEditing()) CancelEdit();
            const int column = order_[from];
            order_.erase(order_.begin() + from);
            order_.insert(order_.begin() + to, column);
            InstallHeaders();
            SyncEditorsToColumns();
            RefreshCells();
        }

        void SetEditor(int sourceColumn, GridEditor kind,
                       std::vector<std::wstring> choices = {}) {
            editors_[sourceColumn] = { kind, std::move(choices) };
            for (int display = 0; display < (int)order_.size(); ++display) {
                if (order_[(size_t)display] != sourceColumn) continue;
                const DataEditKind mapped =
                    kind == GridEditor::Number ? DataEditKind::Number :
                    kind == GridEditor::Choice ? DataEditKind::Choice :
                    kind == GridEditor::Boolean ? DataEditKind::Boolean : DataEditKind::Text;
                TableView::SetColumnEditor(display, mapped, editors_[sourceColumn].choices);
                break;
            }
        }

        bool EditCell(int row, int column, const std::wstring& value) {
            const int sourceCol = SourceColumn(column);
            if (!source_ || !source_->write || row < 0 || row >= source_->rows || sourceCol < 0)
                return false;
            if (ValidateCell && !ValidateCell(row, sourceCol, value)) return false;
            return ApplyCell(row, sourceCol, value);
        }

    private:
        bool ApplyCell(int row, int sourceCol, const std::wstring& value) {
            const std::wstring old = source_->Text(row, sourceCol);
            if (old == value) return true;
            auto assign = [this, source = source_, row, sourceCol](const std::wstring& text) {
                source->write(row, sourceCol, text);
                if (filters_.count(sourceCol)) {
                    auto it = std::find(order_.begin(), order_.end(), sourceCol);
                    if (it != order_.end())
                        SetColumnFilter((int)(it - order_.begin()), filters_.at(sourceCol));
                }
                RefreshCells();
            };
            return history_.Execute([assign, value] { assign(value); },
                [assign, old] { assign(old); });
        }

    public:
        bool BeginEdit(int row, int column) {
            return TableView::BeginEdit(row, column);
        }

        bool Undo() { return history_.Undo(); }
        bool Redo() { return history_.Redo(); }

        std::wstring Export(wchar_t separator = L',', bool selectedOnly = false) const {
            if (!source_) return {};
            auto cells = GetSelectedCells();
            if (selectedOnly && cells.empty() && GetCurrentRow() >= 0)
                cells.emplace_back(GetCurrentRow(), GetCurrentColumn());
            std::wstring text;
            for (int row = 0; row < source_->rows; ++row) {
                bool any = false;
                for (int col = 0; col < (int)order_.size(); ++col) {
                    if (!IsColumnVisible(col) || (selectedOnly &&
                        std::find(cells.begin(), cells.end(), std::pair<int, int>{ row, col }) == cells.end()))
                        continue;
                    if (any) text += separator;
                    any = true;
                    std::wstring field = source_->Text(row, SourceColumn(col));
                    const bool quote = field.find(separator) != std::wstring::npos ||
                        field.find_first_of(L"\"\r\n") != std::wstring::npos;
                    if (quote) text += L'"';
                    for (wchar_t ch : field) {
                        text += ch;
                        if (ch == L'"') text += ch;
                    }
                    if (quote) text += L'"';
                }
                if (any) text += L"\r\n";
            }
            return text;
        }

        bool Import(const std::wstring& text, int row = 0, int column = 0,
                    wchar_t separator = L',') {
            if (!source_ || !source_->write || text.empty() ||
                row < 0 || row >= source_->rows ||
                column < 0 || column >= (int)order_.size())
                return false;
            std::vector<std::vector<std::wstring>> records(1);
            std::wstring value;
            bool quoted = false;
            for (size_t i = 0; i < text.size(); ++i) {
                const wchar_t ch = text[i];
                if (ch == L'"') {
                    if (quoted && i + 1 < text.size() && text[i + 1] == L'"') {
                        value += ch;
                        ++i;
                    }
                    else quoted = !quoted;
                }
                else if (!quoted && (ch == L'\n' || ch == L'\r' || ch == separator)) {
                    records.back().push_back(value);
                    value.clear();
                    if (ch != separator) {
                        if (ch == L'\r' && i + 1 < text.size() && text[i + 1] == L'\n') ++i;
                        records.emplace_back();
                    }
                }
                else value += ch;
            }
            if (quoted) return false;
            if (!value.empty() || !records.back().empty()) records.back().push_back(value);
            struct Change { int row, sourceCol; std::wstring value; };
            std::vector<Change> changes;
            int destRow = row;
            for (auto& record : records) {
                if (destRow >= source_->rows) break;
                int displayCol = column;
                for (auto& cell : record) {
                    while (displayCol < (int)order_.size() && !IsColumnVisible(displayCol))
                        ++displayCol;
                    if (displayCol >= (int)order_.size()) break;
                    const int sourceCol = SourceColumn(displayCol++);
                    if (sourceCol < 0 || (ValidateCell && !ValidateCell(destRow, sourceCol, cell)))
                        return false;
                    changes.push_back({ destRow, sourceCol, std::move(cell) });
                }
                ++destRow;
            }
            history_.BeginGroup();
            struct End { detail::CommandHistory& history; ~End() { history.EndGroup(); } }
                end{ history_ };
            for (auto& change : changes)
                if (!ApplyCell(change.row, change.sourceCol, change.value)) return false;
            return true;
        }

        void OnKeyDown(WPARAM key, LPARAM args) override {
            if (GetKeyState(VK_CONTROL) < 0) {
                if (key == 'Z') { Undo(); return; }
                if (key == 'Y') { Redo(); return; }
            }
            TableView::OnKeyDown(key, args);
        }
        void OnMouseMove(float x, float y) override {
            TableView::OnMouseMove(x, y);
            if (!preview_) return;
            const int row = GetHoveredRow();
            const int col = SourceColumn(GetHoveredColumn());
            SetToolTip(row >= 0 && col >= 0 ? source_ ? source_->Text(row, col) : L"" : L"");
        }
        void OnMouseLeave() override {
            TableView::OnMouseLeave();
            if (preview_) SetToolTip(L"");
        }
    };

    // ============================ 主题桥接（数据视图实例） ============================
    inline void ApplyThemeToDataViewTree(UIElement* e, const Theme& t) {
        if (!e) return;
        if (e->IsThemeManaged()) {   // 应用显式设过色的实例不动
        auto base = [&](auto* v) {
            v->SetBackgroundColor(t.Get(ThemeRole::Surface));
            v->SetTextColor(t.Get(ThemeRole::Text));
            v->SetSelectedColor(t.Get(ThemeRole::Selection));
            v->SetHoverColor(t.Get(ThemeRole::ControlHover));
            v->SetIndicatorColor(t.Get(ThemeRole::Accent));
            v->SetBorderColor(t.Get(ThemeRole::Border));
            v->SetScrollBarColors(t.Get(ThemeRole::ScrollTrack), t.Get(ThemeRole::ScrollThumb), t.Get(ThemeRole::ScrollThumbHover));
            v->SetAlternatingRowColor(t.Get(ThemeRole::SurfaceAlt));
        };
        if (auto* lv = dynamic_cast<ListView*>(e)) base(lv);
        else if (auto* tv = dynamic_cast<TableView*>(e)) { base(tv); tv->SetHeaderBackgroundColor(t.Get(ThemeRole::SurfaceAlt)); tv->SetHeaderTextColor(t.Get(ThemeRole::Text)); }
        else if (auto* tr = dynamic_cast<TreeView*>(e)) { base(tr); tr->SetHeaderBackgroundColor(t.Get(ThemeRole::SurfaceAlt)); tr->SetHeaderTextColor(t.Get(ThemeRole::Text)); }
        }
        const auto& kids = e->GetChildren();
        for (UIElement* c : kids) ApplyThemeToDataViewTree(c, t);
    }
    // 主题钩子（默认值）：SubtreeApplier 只作用于"已存在实例"，主题切换后**新建**的
    //   ListView/TableView/TreeView 仍会拿到硬编码浅色 → 这里把静态默认值也推一遍。
    inline void ApplyThemeToDataViewDefaults(const Theme& t) {
        auto C = [&](ThemeRole r) { return t.Get(r); };
        ListView::SetDefaultColors(C(ThemeRole::Surface), C(ThemeRole::Text), C(ThemeRole::Selection), C(ThemeRole::ControlHover), C(ThemeRole::Border));
        ListView::SetDefaultIndicatorColor(C(ThemeRole::Accent));
        ListView::SetDefaultScrollBarColors(C(ThemeRole::ScrollTrack), C(ThemeRole::ScrollThumb), C(ThemeRole::ScrollThumbHover));
        TableView::SetDefaultColors(C(ThemeRole::Surface), C(ThemeRole::SurfaceAlt), C(ThemeRole::Text), C(ThemeRole::Text), C(ThemeRole::Selection), C(ThemeRole::ControlHover), C(ThemeRole::Divider), C(ThemeRole::Border));
        TableView::SetDefaultIndicatorColor(C(ThemeRole::Accent));
        TableView::SetDefaultScrollBarColors(C(ThemeRole::ScrollTrack), C(ThemeRole::ScrollThumb), C(ThemeRole::ScrollThumbHover));
        TreeView::SetDefaultColors(C(ThemeRole::Surface), C(ThemeRole::SurfaceAlt), C(ThemeRole::Text), C(ThemeRole::Text), C(ThemeRole::Selection), C(ThemeRole::ControlHover), C(ThemeRole::Divider), C(ThemeRole::Border));
        TreeView::SetDefaultIndicatorColor(C(ThemeRole::Accent));
        TreeView::SetDefaultScrollBarColors(C(ThemeRole::ScrollTrack), C(ThemeRole::ScrollThumb), C(ThemeRole::ScrollThumbHover));
    }
    inline bool _themeDataViewHook = []() { ThemeManager::RegisterSubtreeApplierPermanent(ApplyThemeToDataViewTree); return true; }();
    inline bool _themeDataViewDefaultsHook = []() { ThemeManager::RegisterHookPermanent(ApplyThemeToDataViewDefaults); return true; }();


} // namespace ZufyUI
