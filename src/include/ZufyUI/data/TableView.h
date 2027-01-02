#pragma once
#include "ZufyUI/data/ListView.h"

namespace ZufyUI {

    // ==================== 表格视图 TableView ====================
    class TableView : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::DataGrid; }
        std::wstring_view GetStyleControlType() const override { return L"TableView"; }
        StyleState GetStyleState() const override {
            // Cell/row/column hover is reported explicitly; do not promote
            // the whole table root into Hover.
            return static_cast<StyleState>(
                static_cast<uint32_t>(UIElement::GetStyleState()) &
                ~static_cast<uint32_t>(StyleState::Hover));
        }
    public:
        enum class SelectionMode { Cell, Row, Column, None };

        // 单元格键：高 32 位存行、低 32 位存列，避免用 row*10000+col 在列数很大时冲突
        static inline long long CellKey(int r, int c) {
            return ((long long)(unsigned)r << 32) | (unsigned)c;
        }
        static inline int CellKeyRow(long long k) { return (int)((unsigned long long)k >> 32); }
        static inline int CellKeyCol(long long k) { return (int)((unsigned long long)k & 0xFFFFFFFFu); }

        inline static float DefaultHeaderHeight = 26.0f;
        inline static float DefaultRowHeight = 24.0f;
        inline static float DefaultMinColumnWidth = 40.0f;
        inline static D2D1_COLOR_F DefaultBackgroundColor = D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultHeaderBackgroundColor = D2D1::ColorF(0.93f, 0.93f, 0.93f, 1.0f);
        inline static D2D1_COLOR_F DefaultTextColor = D2D1::ColorF(0.0f, 0.0f, 0.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultHeaderTextColor = D2D1::ColorF(0.0f, 0.0f, 0.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultSelectedColor = D2D1::ColorF(0.7f, 0.85f, 1.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultHoverColor = D2D1::ColorF(0.9f, 0.9f, 0.9f, 1.0f);
        inline static D2D1_COLOR_F DefaultIndicatorColor = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
        inline static D2D1_COLOR_F DefaultGridLineColor = D2D1::ColorF(0.8f, 0.8f, 0.8f, 1.0f);
        inline static D2D1_COLOR_F DefaultBorderColor = D2D1::ColorF(0.6f, 0.6f, 0.6f, 1.0f);
        inline static D2D1_COLOR_F DefaultScrollTrackColor = D2D1::ColorF(0.9f, 0.9f, 0.9f, 0.8f);
        inline static D2D1_COLOR_F DefaultScrollThumbColor = D2D1::ColorF(0.5f, 0.5f, 0.5f, 0.9f);
        inline static D2D1_COLOR_F DefaultScrollHoverThumbColor = D2D1::ColorF(0.3f, 0.3f, 0.3f, 1.0f);
        inline static float DefaultIndicatorWidth = 3.0f;
        inline static float DefaultIndicatorHeightRatio = 0.6f;
        inline static float DefaultIndicatorAnimSpeed = 12.0f;
        inline static float DefaultScrollBarWidth = 8.0f;
        inline static float DefaultScrollBarMinLength = 20.0f;
        inline static float DefaultScrollWheelStep = 30.0f;
        inline static float DefaultScrollAnimationSpeed = 10.0f;
        inline static float DefaultHoverAnimationSpeed = 10.0f;
        inline static float DefaultAutoRowHeightMin = 8.0f;
        inline static float DefaultAutoRowHeightMax = 4096.0f;
        inline static float DefaultAutoColumnWidthMax = 4096.0f;
        inline static int DefaultAutoColumnWidthSampleRows = 128;
        inline static float DefaultWidth = 400.0f;
        inline static float DefaultHeight = 300.0f;
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 1.0f;
        inline static float DefaultColumnResizeHitWidth = 8.0f;

        ZSignal<int, int> CellClicked;          // 单元格点击
        ZSignal<int, int> SelectionChanged;     // 选中变化（参数 row, col）
        ZSignal<int, int> CellDoubleClicked;    // 单元格双击
        ZSignal<int, int> CurrentCellChanged;   // 当前单元格变化
        ZSignal<int> HeaderClicked;             // 点击表头（列索引）
        ZSignal<std::vector<std::pair<int, int>>> SelectionChangedCells; // 框选/多选变化（单元格列表）
        ZSignal<int, bool> ItemCheckStateChanged; // 行勾选变化
        ZSignal<int, int> CellRightClicked;       // 右键点击单元格（传行、列；可配合 SetContextMenuFactory + GetContextRow/GetContextColumn）
        ZSignal<DataEditRequest> EditStarted;
        ZSignal<DataEditRequest, std::wstring> EditCommitted;
        ZSignal<DataEditRequest> EditCanceled;
        ZSignal<DataEditRequest, std::wstring> EditValidationFailed;
        ZSignal<std::exception_ptr> AsyncLoadFailed;
        int GetContextRow() const { return lastContextRow_; }      // 最近一次右键所在行（-1=无）
        int GetContextColumn() const { return lastContextCol_; }   // 最近一次右键所在列（-1=无）
        // 坐标换算辅助（X，不含表头）
        float ContentToLocalX(float cx) const { return arrangedRect_.x - Snap(scrollOffsetX_) + cx; }
        float LocalToContentX(float lx) const { return lx - arrangedRect_.x + Snap(scrollOffsetX_); }
        float GetScrollOffsetY() const { return Snap(scrollOffsetY_); }
        void SetScrollOffsetY(float v) {
            pendingEnsureVisibleRow_ = -1;
            pendingEnsureVisibleColumn_ = -1;
            scrollOffsetY_ = targetScrollOffsetY_ = clamp(v, 0.0f, maxScrollY_);
            RequestRepaint();
        }

        TableView()
            : rowCount_(0), colCount_(0),
            selectedRow_(-1), selectedCol_(-1),
            hoveredRow_(-1), hoveredCol_(-1),
            showVerticalScrollBar_(false), showHorizontalScrollBar_(false),
            isDraggingVertical_(false), isDraggingHorizontal_(false),
            dragStartMouseX_(0.0f), dragStartMouseY_(0.0f),
            dragStartScrollX_(0.0f), dragStartScrollY_(0.0f),
            isResizingColumn_(false), resizeColumnIndex_(-1),
            resizeStartMouseX_(0.0f), resizeStartColumnWidth_(0.0f),
            headerHeight_(DefaultHeaderHeight),
            rowHeight_(DefaultRowHeight),
            autoRowHeight_(false),
            autoRowHeightRange_{ DefaultAutoRowHeightMin, DefaultAutoRowHeightMax },
            autoColumnWidth_(false),
            autoColumnWidthRange_{ DefaultMinColumnWidth, DefaultAutoColumnWidthMax },
            autoColumnPadding_{ 8.0f, 2.0f, 8.0f, 2.0f },
            autoColumnWidthSampleRows_(DefaultAutoColumnWidthSampleRows),
            indicatorWidth_(DefaultIndicatorWidth),
            indicatorHeightRatio_(DefaultIndicatorHeightRatio),
            indicatorColor_(DefaultIndicatorColor),
            indicatorAnimSpeed_(DefaultIndicatorAnimSpeed),
            indicatorY_(-1.0f), targetIndicatorY_(0.0f),
            scrollBarWidth_(DefaultScrollBarWidth),
            scrollBarMinLength_(DefaultScrollBarMinLength),
            scrollWheelStep_(DefaultScrollWheelStep),
            scrollAnimationSpeed_(DefaultScrollAnimationSpeed),
            hoverAnimationSpeed_(DefaultHoverAnimationSpeed),
            backgroundColor_(DefaultBackgroundColor),
            headerBackgroundColor_(DefaultHeaderBackgroundColor),
            textColor_(DefaultTextColor),
            headerTextColor_(DefaultHeaderTextColor),
            selectedColor_(DefaultSelectedColor),
            hoverColor_(DefaultHoverColor),
            gridLineColor_(DefaultGridLineColor),
            borderColor_(DefaultBorderColor),
            scrollTrackColor_(DefaultScrollTrackColor),
            scrollThumbColor_(DefaultScrollThumbColor),
            scrollHoverThumbColor_(DefaultScrollHoverThumbColor),
            selectionMode_(SelectionMode::Cell),
            verticalScrollHoverProgress_(0.0f),
            horizontalScrollHoverProgress_(0.0f),
            isVerticalHovered_(false),
            isHorizontalHovered_(false),
            edit_(std::make_shared<DataEditController>()) {
            width_ = DefaultWidth;
            height_ = DefaultHeight;
            edit_->onStarted = [this](const DataEditRequest& request) { EditStarted.Fire(request); };
            edit_->onCommitted = [this](const DataEditRequest& request, const std::wstring& value) {
                EditCommitted.Fire(request, value);
                childrenDirty_ = true;
                RequestRepaint();
            };
            edit_->onCanceled = [this](const DataEditRequest& request) {
                EditCanceled.Fire(request);
                childrenDirty_ = true;
                RequestRepaint();
            };
            edit_->onValidationFailed = [this](const DataEditRequest& request, const std::wstring& message) {
                EditValidationFailed.Fire(request, message);
            };
        }
        ~TableView() override {
            if (edit_) edit_->Detach();
            DetachAllCellContents();
            contentHoverConnection_.disconnect();
            if (asyncCellAlive_) asyncCellAlive_->store(false);
            asyncCellFlow_.Cancel();
        }
        void AttachWindowRecursive(Window* w) override {
            UIElement::AttachWindowRecursive(w);
            contentHoverConnection_.disconnect();
            if (w) contentHoverConnection_ = w->HoverTick.connect([this] { SyncContentHover(); });
        }

        void SetEditor(DataEditKind kind, std::vector<std::wstring> choices = {}) {
            DataEditorSpec spec;
            spec.kind = kind;
            spec.choices = std::move(choices);
            editSpec_ = std::move(spec);
            columnEditSpecs_.clear();
        }
        void SetEditorFactory(DataEditorFactory factory) {
            editSpec_ = DataEditorSpec::Custom(std::move(factory));
            columnEditSpecs_.clear();
        }
        void SetColumnEditor(int column, DataEditKind kind, std::vector<std::wstring> choices = {}) {
            if (column < 0) return;
            DataEditorSpec spec;
            spec.kind = kind;
            spec.choices = std::move(choices);
            columnEditSpecs_[column] = std::move(spec);
        }
        void SetColumnEditorFactory(int column, DataEditorFactory factory) {
            if (column < 0) return;
            columnEditSpecs_[column] = DataEditorSpec::Custom(std::move(factory));
        }
        void SetColumnEditorSpec(int column, DataEditorSpec spec) {
            if (column >= 0) columnEditSpecs_[column] = std::move(spec);
        }
        void ClearEditorOverrides() { columnEditSpecs_.clear(); }
        void SetEditorFlyout(DataEditFlyoutFactory factory) {
            edit_->SetFlyoutFactory(std::move(factory));
        }
        void SetEditValidator(DataEditValidator validator) { edit_->SetValidator(std::move(validator)); }
        void SetEditCommitter(DataEditCommitter committer) { edit_->SetCommitter(std::move(committer)); }
        void SetEditTriggers(DataEditTriggers triggers) { editTriggers_ = triggers; }
        bool CanEdit() const { return edit_->CanEdit(); }
        bool IsEditing() const { return edit_->IsEditing(); }
        bool CommitEdit() { return edit_->Commit(true); }
        void CancelEdit() { edit_->Cancel(true); }
        const std::wstring& GetEditError() const { return edit_->Error(); }
        std::optional<DataEditRequest> CurrentEdit() const {
            return edit_->IsEditing() ? std::optional<DataEditRequest>(edit_->Request()) : std::nullopt;
        }
        bool BeginEdit(int row, int col) {
            const int vi = VisibleOfSource(row);
            if (!edit_->CanEdit() || row < 0 || row >= rowCount_ ||
                col < 0 || col >= colCount_ || vi < 0 || IsRowDisabled(row))
                return false;
            Rect bounds, clip;
            if (!ComputeEditAnchorRect(row, col, bounds, clip)) return false;
            DataEditRequest request;
            request.kind = DataEditRequest::Kind::TableCell;
            request.row = row;
            request.column = col;
            request.text = GetItemText(row, col);
            request.columnTitle = GetHeaderLabel(col);
            request.bounds = bounds;
            request.view = this;
            auto it = columnEditSpecs_.find(col);
            const DataEditorSpec& spec = it != columnEditSpecs_.end() ? it->second : editSpec_;
            return edit_->Begin(this, std::move(request), spec);
        }

        // 数据变更与绘制读取串行（GetChildren/Draw 会读取 data_）
        std::unique_lock<std::recursive_mutex> RenderGuard() {
            Window* w = GetWindow();
            return w ? w->LockRender() : std::unique_lock<std::recursive_mutex>();
        }

        // 数据模型
        void BeginUpdate() { ++updateDepth_; }
        void EndUpdate() {
            if (updateDepth_ > 0 && --updateDepth_ == 0) {
                childrenDirty_ = true;
                lastChildrenSig_ = ~0ull;
                InvalidateCellPool();
                UpdateScrollInfo();
                InvalidateLayout();
                RequestRepaint();
            }
        }
        void SetRowCount(int rows) {
            CancelEditForModelChange();
            auto _rg = RenderGuard();
            rows = max(0, rows);
            rowCount_ = rows;
            cellText_.assign((size_t)rows, std::vector<std::wstring>((size_t)colCount_));
            childrenView_.clear();   // 即将释放富项 Label，先清裸指针
            DetachAllCellContents();
            richCells_.clear();
            virtualCellText_.clear();
            asyncCellCache_.clear();
            if (asyncCellFlow_) asyncCellFlow_.Cancel();
            asyncCellWanted_.clear(); asyncCellPending_.clear(); asyncCellRangeIndex_ = 0;
            asyncCellLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            InvalidateCellPool();
            hiddenRows_.clear();
            if (selectedRow_ >= rows) selectedRow_ = -1;
            if (hoveredRow_ >= rows) hoveredRow_ = -1;
            disabledRows_.clear();
            rowHeights_.clear();
            autoRowHeights_.clear();
            autoRowMeasureSignature_ = 0;
            cellTextColors_.clear();
            cellTips_.clear();
            viewDirty_ = true;
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetColumnCount(int cols) {
            CancelEditForModelChange();
            auto _rg = RenderGuard();
            cols = max(0, cols);
            colCount_ = cols;
            headers_.resize(cols);
            columnWidths_.assign(cols, DefaultMinColumnWidth);
            columnWidthOverrides_.clear();
            autoColumnWidths_.clear();
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            for (auto& row : cellText_) row.resize((size_t)cols);
            virtualCellText_.clear();
            childrenView_.clear();
            DetachAllCellContents();
            asyncCellCache_.clear();
            if (asyncCellFlow_) asyncCellFlow_.Cancel();
            asyncCellWanted_.clear(); asyncCellPending_.clear(); asyncCellRangeIndex_ = 0;
            asyncCellLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            InvalidateCellPool();
            if (selectedCol_ >= cols) selectedCol_ = -1;
            if (hoveredCol_ >= cols) hoveredCol_ = -1;
            cellTextColors_.clear();
            cellTips_.clear();
            hiddenColumns_.clear();
            columnAlign_.clear();
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        // ===== 行隐藏 / 筛选 / 排序 + 可见序（源行号 = 唯一行标识；内部自动池化）=====
        void SetItemHidden(int src, bool hidden = true) { auto _rg = RenderGuard(); if (src < 0 || src >= rowCount_) return; if (hidden) hiddenRows_.insert(src); else hiddenRows_.erase(src); viewDirty_ = true; childrenDirty_ = true; UpdateScrollInfo(); RequestRepaint(); }
        bool IsItemHidden(int src) const { return hiddenRows_.count(src) > 0; }
        void ClearHidden() { auto _rg = RenderGuard(); if (hiddenRows_.empty()) return; hiddenRows_.clear(); viewDirty_ = true; childrenDirty_ = true; UpdateScrollInfo(); RequestRepaint(); }
        void SetFilter(std::function<bool(int)> pred) { CancelEditForModelChange(); auto _rg = RenderGuard(); rowFilter_ = std::move(pred); viewDirty_ = true; childrenDirty_ = true; UpdateScrollInfo(); RequestRepaint(); }
        void ClearFilter() { auto _rg = RenderGuard(); if (!rowFilter_) return; rowFilter_ = nullptr; viewDirty_ = true; childrenDirty_ = true; UpdateScrollInfo(); RequestRepaint(); }
        void SetViewComparator(std::function<bool(int,int)> cmp) { auto _rg = RenderGuard(); rowViewCmp_ = std::move(cmp); }
        void SortView(bool ascending = true) { CancelEditForModelChange(); auto _rg = RenderGuard(); rowSortAsc_ = ascending; rowSortActive_ = (rowViewCmp_ != nullptr); viewDirty_ = true; childrenDirty_ = true; UpdateScrollInfo(); RequestRepaint(); }
        void ClearViewSort() { auto _rg = RenderGuard(); rowViewCmp_ = nullptr; rowSortActive_ = false; viewDirty_ = true; childrenDirty_ = true; UpdateScrollInfo(); RequestRepaint(); }
        int VisibleCount() const { EnsureView(); return (int)view_.size(); }
        int SourceOfVisible(int vi) const { EnsureView(); return (vi >= 0 && vi < (int)view_.size()) ? view_[vi] : -1; }
        int VisibleOfSource(int src) const { EnsureView(); return (src >= 0 && src < (int)srcToView_.size()) ? srcToView_[src] : -1; }

        void SetItem(int row, int col, std::shared_ptr<Label> label) {
            auto _rg = RenderGuard();
            if (row < 0 || row >= rowCount_ || col < 0 || col >= colCount_ || !label) return;
            if (auto it = richCells_.find(CellKey(row, col)); it != richCells_.end() && it->second != label) {
                childrenView_.clear();
                it->second->SetParent(nullptr);
            }
            richCells_[CellKey(row, col)] = label;                       // 富项格整格用它
            if (row < (int)cellText_.size() && col < (int)cellText_[row].size())
                cellText_[row][(size_t)col] = label->GetText();
            PrepareCellLabel(label, col); label->SetParent(this);
            childrenDirty_ = true;
            if (autoColumnWidth_) autoColumnDirty_ = true;
            if (rowFilter_ || rowSortActive_) viewDirty_ = true;
            if (updateDepth_ > 0) return;
            InvalidateCellPool();
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void SetItem(int row, int col, const std::wstring& text) {
            auto _rg = RenderGuard();
            if (row < 0 || row >= rowCount_ || col < 0 || col >= colCount_) return;
            if (row < (int)cellText_.size() && col < (int)cellText_[row].size())
                cellText_[row][(size_t)col] = text;
            if (auto it = richCells_.find(CellKey(row, col)); it != richCells_.end()) {
                childrenView_.clear();
                it->second->SetParent(nullptr);
                richCells_.erase(it);
            }
            virtualCellText_.erase(CellKey(row, col));
            childrenDirty_ = true;
            if (autoColumnWidth_) autoColumnDirty_ = true;
            // EndUpdate refreshes the view once after a matrix import. Rebuilding
            // all row extents here for every cell makes a tall table quadratic.
            if (rowFilter_ || rowSortActive_) viewDirty_ = true;
            if (updateDepth_ > 0) return;
            InvalidateCellPool();
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        using CellLabelProvider = std::function<void(int, int, Label&)>;
        void SetRichTextClip(Label::RichTextClip mode) {
            richClip_ = mode;
            for (auto& label : pool_) if (label) label->SetRichTextClip(mode);
            for (auto& kv : richCells_) if (kv.second) kv.second->SetRichTextClip(mode);
            RequestRepaint();
        }
        void SetCellLabelProvider(int rows, int cols, CellLabelProvider provider) {
            cols = max(1, cols);
            if (cols != colCount_) SetColumnCount(cols);
            SetRowCount(rows);
            cellLabelProvider_ = std::move(provider);
            asyncCellFetcher_ = nullptr;
            asyncCellCache_.clear();
            if (asyncCellFlow_) asyncCellFlow_.Cancel();
            asyncCellWanted_.clear(); asyncCellPending_.clear(); asyncCellRangeIndex_ = 0;
            asyncCellLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            richCells_.clear();
            virtualCellText_.clear();
            if (autoColumnWidth_) autoColumnDirty_ = true;
            InvalidateCellPool();
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void SetAsyncCellLabelProvider(int rows, int cols, AsyncCellFetcher fetcher) {
            cols = max(1, cols);
            if (cols != colCount_) SetColumnCount(cols);
            SetRowCount(rows);
            cellLabelProvider_ = nullptr;
            asyncCellFetcher_ = std::move(fetcher);
            if (autoColumnWidth_) autoColumnDirty_ = true;
            asyncCellCache_.clear();
            if (asyncCellFlow_) asyncCellFlow_.Cancel();
            asyncCellWanted_.clear(); asyncCellPending_.clear(); asyncCellRangeIndex_ = 0;
            asyncCellLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            InvalidateCellPool();
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void SetAsyncPlaceholder(std::wstring loading, std::wstring failed) {
            asyncLoadingText_ = std::move(loading);
            asyncFailedText_ = std::move(failed);
            InvalidateCellPool();
            childrenDirty_ = true;
            lastChildrenSig_ = ~0ull;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetCellPlaceholder(std::wstring loading, std::wstring failed) {
            SetAsyncPlaceholder(std::move(loading), std::move(failed));
        }
        bool IsAsyncLoading() const { return asyncCellLoading_; }
        bool HasAsyncLoadFailed() const { return asyncFailed_; }
        bool AsyncCellsFailed() const { return HasAsyncLoadFailed(); }
        const std::wstring& GetAsyncLoadError() const { return asyncLoadError_; }
        bool RetryAsyncLoad() {
            if (!asyncFailed_) return false;
            auto _rg = RenderGuard();
            asyncFailed_ = false;
            asyncLoadError_.clear();
            asyncCellPending_.clear();
            asyncCellRangeIndex_ = 0;
            InvalidateCellPool();
            childrenDirty_ = true;
            lastChildrenSig_ = ~0ull;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
            return true;
        }
        bool RetryCells() { return RetryAsyncLoad(); }
        using CellContentProvider = std::function<std::shared_ptr<UIElement>(int row, int col)>;
        bool SetCellContent(int row, int col, std::shared_ptr<UIElement> content) {
            if (!content || row < 0 || row >= rowCount_ || col < 0 || col >= colCount_) return false;
            const long long key = CellKey(row, col);
            if (content->GetParent() && content->GetParent() != this) return false;
            if (CellOfContent(content.get()) >= 0 && CellOfContent(content.get()) != key) return false;
            auto _rg = RenderGuard();
            childrenView_.clear();
            if (auto it = cellContents_.find(key); it != cellContents_.end() && it->second != content)
                it->second->SetParent(nullptr);
            if (auto it = cellContentCache_.find(key); it != cellContentCache_.end()) {
                if (it->second != content) it->second->SetParent(nullptr);
                cellContentCache_.erase(it);
            }
            cellContents_[key] = content;
            content->SetParent(this);
            if (autoColumnWidth_) autoColumnDirty_ = true;
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo();
            InvalidateLayout(); RequestRepaint();
            return true;
        }
        bool ClearCellContent(int row, int col) {
            const long long key = CellKey(row, col);
            auto _rg = RenderGuard();
            childrenView_.clear();
            bool changed = false;
            if (auto it = cellContents_.find(key); it != cellContents_.end()) {
                if (it->second) it->second->SetParent(nullptr);
                cellContents_.erase(it); changed = true;
            }
            if (auto it = cellContentCache_.find(key); it != cellContentCache_.end()) {
                if (it->second) it->second->SetParent(nullptr);
                cellContentCache_.erase(it); changed = true;
            }
            if (changed) {
                childrenDirty_ = true; lastChildrenSig_ = ~0ull;
                if (autoColumnWidth_) autoColumnDirty_ = true;
                UpdateScrollInfo();
                InvalidateLayout(); RequestRepaint();
            }
            return changed;
        }
        std::shared_ptr<UIElement> GetCellContent(int row, int col) const {
            const long long key = CellKey(row, col);
            if (auto it = cellContents_.find(key); it != cellContents_.end()) return it->second;
            if (auto it = cellContentCache_.find(key); it != cellContentCache_.end()) return it->second;
            return nullptr;
        }
        bool SetCellContentProvider(int rows, int cols, CellContentProvider provider) {
            if (rows < 0 || cols < 0) return false;
            auto _rg = RenderGuard();
            DetachProviderCellContents();
            cellContentProvider_ = std::move(provider);
            if (autoColumnWidth_) autoColumnDirty_ = true;
            if (cols != colCount_) SetColumnCount(cols);
            if (rows != rowCount_) SetRowCount(rows);
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
            return true;
        }
        void SetCellContentPadding(const Thickness& padding) {
            cellContentPadding_ = padding;
            if (autoColumnWidth_) autoColumnDirty_ = true;
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateLayout(); RequestRepaint();
        }
        const Thickness& GetCellContentPadding() const { return cellContentPadding_; }
        size_t GetCachedCellContentCount() const { return cellContentCache_.size(); }
        std::shared_ptr<Label> GetItemLabel(int row, int col) const {
            auto it = richCells_.find(CellKey(row, col));
            return it != richCells_.end() ? it->second : nullptr;
        }
        std::wstring GetItemText(int row, int col) const {
            auto it = richCells_.find(CellKey(row, col));
            if (it != richCells_.end() && it->second) return it->second->GetText();
            auto vt = virtualCellText_.find(CellKey(row, col));
            if (vt != virtualCellText_.end()) return vt->second;
            auto at = asyncCellCache_.find(CellKey(row, col));
            if (at != asyncCellCache_.end()) return ViewLabelText(at->second);
            if (row >= 0 && row < (int)cellText_.size() && col >= 0 && col < (int)cellText_[row].size())
                return cellText_[row][(size_t)col];
            return L"";
        }

        // ---------- 行列数量与增删 ----------
        int GetRowCount() const { return rowCount_; }
        int GetColumnCount() const { return colCount_; }
        void AppendRow() { InsertRow(rowCount_); }
        void RemapRichRowInsert(int at) { std::unordered_map<long long,std::shared_ptr<Label>> m; for (auto& kv : richCells_){ int r=CellKeyRow(kv.first), c=CellKeyCol(kv.first); m[CellKey(r>=at?r+1:r,c)]=kv.second; } richCells_=std::move(m); }
        void RemapRichRowRemove(int at) { std::unordered_map<long long,std::shared_ptr<Label>> m; for (auto& kv : richCells_){ int r=CellKeyRow(kv.first), c=CellKeyCol(kv.first); if(r==at) continue; m[CellKey(r>at?r-1:r,c)]=kv.second; } richCells_=std::move(m); }
        void RemapRichColInsert(int at) { std::unordered_map<long long,std::shared_ptr<Label>> m; for (auto& kv : richCells_){ int r=CellKeyRow(kv.first), c=CellKeyCol(kv.first); m[CellKey(r,c>=at?c+1:c)]=kv.second; } richCells_=std::move(m); }
        void RemapRichColRemove(int at) { std::unordered_map<long long,std::shared_ptr<Label>> m; for (auto& kv : richCells_){ int r=CellKeyRow(kv.first), c=CellKeyCol(kv.first); if(c==at) continue; m[CellKey(r,c>at?c-1:c)]=kv.second; } richCells_=std::move(m); }
        void InsertRow(int index) {
            auto _rg = RenderGuard();
            if (index < 0 || index > rowCount_) index = rowCount_;
            cellText_.insert(cellText_.begin() + index, std::vector<std::wstring>((size_t)colCount_));
            RemapRichRowInsert(index);
            rowCount_++;
            viewDirty_ = true;
            OnRowInserted(index);
            if (selectedRow_ >= index) selectedRow_++;
            {
                std::unordered_set<int> nc;
                for (int s : checkedRows_) nc.insert(s >= index ? s + 1 : s);
                checkedRows_ = std::move(nc);
            }
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        void RemoveRow(int index) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= rowCount_) return;
            cellText_.erase(cellText_.begin() + index);
            childrenView_.clear(); childrenDirty_ = true;
            RemapRichRowRemove(index);
            rowCount_--;
            viewDirty_ = true;
            OnRowRemoved(index);
            if (selectedRow_ == index) selectedRow_ = -1;
            else if (selectedRow_ > index) selectedRow_--;
            {
                std::unordered_set<int> nc;
                for (int s : checkedRows_) { if (s == index) continue; nc.insert(s > index ? s - 1 : s); }
                checkedRows_ = std::move(nc);
            }
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        void AppendColumn() { InsertColumn(colCount_); }
        void InsertColumn(int index) {
            auto _rg = RenderGuard();
            if (index < 0 || index > colCount_) index = colCount_;
            headers_.insert(headers_.begin() + index, L"");
            columnWidths_.insert(columnWidths_.begin() + index, DefaultMinColumnWidth);
            for (auto& row : cellText_) row.insert(row.begin() + index, std::wstring());
            RemapRichColInsert(index);
            colCount_++;
            OnColumnInserted(index);
            if (selectedCol_ >= index) selectedCol_++;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        void RemoveColumn(int index) {
            CancelEditForModelChange();
            auto _rg = RenderGuard();
            if (index < 0 || index >= colCount_) return;
            headers_.erase(headers_.begin() + index);
            if (index < (int)columnWidths_.size()) columnWidths_.erase(columnWidths_.begin() + index);
            for (auto& row : cellText_) if (index < (int)row.size()) row.erase(row.begin() + index);
            childrenView_.clear(); childrenDirty_ = true;
            RemapRichColRemove(index);
            colCount_--;
            OnColumnRemoved(index);
            if (selectedCol_ == index) selectedCol_ = -1;
            else if (selectedCol_ > index) selectedCol_--;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        void SetHeaderLabel(int col, const std::wstring& text) {
            if (col < 0 || col >= colCount_) return;
            if ((int)headers_.size() != colCount_) headers_.resize(colCount_);
            headers_[col] = text;
            if (autoColumnWidth_) {
                autoColumnDirty_ = true;
                UpdateScrollInfo();
            }
            InvalidateLayout();
            RequestRepaint();
        }
        std::wstring GetHeaderLabel(int col) const {
            return (col >= 0 && col < (int)headers_.size()) ? headers_[col] : L"";
        }

        // ---------- 显示选项 ----------
        void SetHeaderVisible(bool visible) {
            headerVisible_ = visible;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateLayout(); RequestRepaint();
        }
        bool IsHeaderVisible() const { return headerVisible_; }
        void SetGridVisible(bool visible) { showGrid_ = visible; RequestRepaint(); }
        bool IsGridVisible() const { return showGrid_; }
        void SetAlternatingRowColors(bool enable) { alternatingRowColors_ = enable; RequestRepaint(); }
        bool GetAlternatingRowColors() const { return alternatingRowColors_; }
        void SetAlternatingRowColor(Color color) { MarkUserColor(); alternateRowColor_ = color.ToD2D(); alternateBrush_.Reset(); RequestRepaint(); }

        // ---------- 行禁用 ----------
        void SetRowDisabled(int row, bool disabled = true) {
            auto _rg = RenderGuard();
            if (row < 0 || row >= rowCount_) return;
            if (disabled) disabledRows_.insert(row); else disabledRows_.erase(row);
            childrenDirty_ = true; InvalidateCellPool(); RequestRepaint();   // 禁用态在池绑定时应用
        }
        bool IsRowDisabled(int row) const { return disabledRows_.count(row) > 0; }

        // ---------- 选择辅助 ----------
        void SelectRow(int row) { SetSelectionMode(SelectionMode::Row); SetCurrentCell(row, 0); }
        // 程序化恢复选择时使用：只更新选择状态，不把目标行滚回视口。
        void SelectRowNoScroll(int row) {
            SetSelectionMode(SelectionMode::Row);
            SetCurrentCellNoScroll(row, 0);
        }
        void SelectColumn(int col) { SetSelectionMode(SelectionMode::Column); SetCurrentCell(0, col); }
        void SelectAll() {
            auto previousRows = CurrentSelectedRows();
            if (selectionMode_ == SelectionMode::None || rowCount_ <= 0 || colCount_ <= 0) return;
            cellSel_.clear();
            for (int r = 0; r < rowCount_; ++r)
                for (int c = 0; c < colCount_; ++c) cellSel_.insert(CellKey(r, c));
            selectedRow_ = selectedCol_ = -1;
            SelectionChanged(-1, -1);
            CurrentCellChanged(-1, -1);
            SelectionChangedCells(GetSelectedCells());
            SyncCheckedRowsWithSelection(previousRows);
            UpdateIndicatorTarget();
            RequestRepaint();
        }
        void ClearSelection() {
            auto previousRows = CurrentSelectedRows();
            const bool changed = selectedRow_ >= 0 || selectedCol_ >= 0 || !cellSel_.empty();
            selectedRow_ = -1; selectedCol_ = -1; cellSel_.clear();
            if (changed) {
                SelectionChanged(-1, -1);
                CurrentCellChanged(-1, -1);
                SelectionChangedCells({});
                UpdateIndicatorTarget();
                RequestRepaint();
                SyncCheckedRowsWithSelection(previousRows);
            }
        }
        void ScrollToCell(int row, int col) { EnsureVisible(row, col); RequestRepaint(); }

        void SetHorizontalHeaderLabels(const std::vector<std::wstring>& labels) {
            auto _rg = RenderGuard();
            headers_ = labels;
            if (headers_.size() != colCount_) headers_.resize(colCount_);
            autoColumnDirty_ = true;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetColumnWidth(int col, float width) {
            auto _rg = RenderGuard();
            if (col < 0 || col >= colCount_) return;
            columnWidths_[col] = max(DefaultMinColumnWidth, width);
            columnWidthOverrides_.insert(col);
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateCache();
            InvalidateLayout();
            RequestRepaint();
        }
        float GetColumnWidth(int col) const {
            if (col < 0 || col >= colCount_) return 0;
            if (autoColumnWidth_ && columnWidthOverrides_.count(col) == 0 &&
                col < (int)autoColumnWidths_.size())
                return autoColumnWidths_[(size_t)col];
            return columnWidths_[col];
        }
        // Stretch changes the displayed width only. Dragging and GetColumnWidth
        // always use the configured or measured width, even after a resize.
        void SetStretchLastColumn(bool enable) {
            auto _rg = RenderGuard();
            if (stretchLastColumn_ == enable) return;
            stretchLastColumn_ = enable;
            childrenDirty_ = true;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        bool GetStretchLastColumn() const { return stretchLastColumn_; }
        void ClearColumnWidth(int col) {
            auto _rg = RenderGuard();
            if (col < 0 || col >= colCount_) return;
            columnWidths_[(size_t)col] = DefaultMinColumnWidth;
            columnWidthOverrides_.erase(col);
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateCellPool();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetAutoColumnWidth(bool enable) {
            auto _rg = RenderGuard();
            if (autoColumnWidth_ == enable) return;
            autoColumnWidth_ = enable;
            autoColumnDirty_ = enable;
            autoColumnWidths_.clear();
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateCellPool();
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsAutoColumnWidth() const { return autoColumnWidth_; }
        void SetAutoColumnWidthLimits(float minimum, float maximum) {
            auto _rg = RenderGuard();
            autoColumnWidthRange_ = viewcore::MakeSizeRange(
                max(DefaultMinColumnWidth, minimum), maximum);
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        float GetAutoColumnWidthMin() const { return autoColumnWidthRange_.minimum; }
        float GetAutoColumnWidthMax() const { return autoColumnWidthRange_.maximum; }
        void SetAutoColumnWidthPadding(const Thickness& padding) {
            autoColumnPadding_ = padding;
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        Thickness GetAutoColumnWidthPadding() const { return autoColumnPadding_; }
        // Stable sampling: auto width is computed from the first N rows in
        // current view order, never from the rows that happen to be visible.
        // 0 means scan every row; a bounded default keeps huge virtual tables
        // predictable while remaining independent of scrolling.
        void SetAutoColumnWidthSampleRows(int maximumRows) {
            auto _rg = RenderGuard();
            const int next = maximumRows < 0 ? 0 : maximumRows;
            if (autoColumnWidthSampleRows_ == next) return;
            autoColumnWidthSampleRows_ = next;
            autoColumnDirty_ = true;
            UpdateScrollInfo();
            InvalidateCellPool();
            InvalidateLayout();
            RequestRepaint();
        }
        int GetAutoColumnWidthSampleRows() const { return autoColumnWidthSampleRows_; }
        void RecalculateColumnWidths() {
            auto _rg = RenderGuard();
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        // ---------- 列可见性 / 列对齐 ----------
        void SetColumnVisible(int col, bool visible) {
            if (col < 0 || col >= colCount_) return;
            if (visible) hiddenColumns_.erase(col); else hiddenColumns_.insert(col);
            childrenDirty_ = true; InvalidateCellPool();
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsColumnVisible(int col) const { return col >= 0 && col < colCount_ && hiddenColumns_.count(col) == 0; }
        void SetColumnAlignment(int col, TextHAlign align) { auto _rg = RenderGuard(); columnAlign_[col] = align; childrenDirty_ = true; InvalidateCellPool(); RequestRepaint(); }
        TextHAlign GetColumnAlignment(int col) const {
            auto it = columnAlign_.find(col);
            return it == columnAlign_.end() ? TextHAlign::Left : it->second;
        }

        // ---------- 单元格颜色 / ToolTip / 排序 ----------
        void SetCellTextColor(int row, int col, Color color) {
            auto _rg = RenderGuard();
            if (row < 0 || row >= rowCount_ || col < 0 || col >= colCount_) return;
            cellTextColors_[CellKey(row, col)] = color.ToD2D();
            childrenDirty_ = true; InvalidateCellPool(); RequestRepaint();   // 颜色在池绑定时应用
        }
        void ClearCellTextColor(int row, int col) { auto _rg = RenderGuard(); cellTextColors_.erase(CellKey(row, col)); childrenDirty_ = true; InvalidateCellPool(); RequestRepaint(); }
        void SetCellToolTip(int row, int col, const std::wstring& tip) {
            auto _rg = RenderGuard();
            if (row < 0 || row >= rowCount_ || col < 0 || col >= colCount_) return;
            if (tip.empty()) cellTips_.erase(CellKey(row, col));
            else cellTips_[CellKey(row, col)] = tip;
        }
        void SetColumnComparator(int col, std::function<bool(const std::wstring&, const std::wstring&)> cmp) {
            if (col < 0) return;
            columnComparators_[col] = std::move(cmp);
        }
        void SortByColumn(int col, bool ascending = true) {
            auto _rg = RenderGuard();
            if (col < 0 || col >= colCount_ || rowCount_ <= 0) return;
            auto it = columnComparators_.find(col);
            auto cmp = (it != columnComparators_.end()) ? it->second
                : std::function<bool(const std::wstring&, const std::wstring&)>();
            std::vector<int> perm(rowCount_);
            for (int i = 0; i < rowCount_; ++i) perm[i] = i;
            std::stable_sort(perm.begin(), perm.end(), [&](int ia, int ib) {
                std::wstring ta = GetItemText(ia, col), tb = GetItemText(ib, col);
                if (ascending) return cmp ? cmp(ta, tb) : (ta < tb);
                return cmp ? cmp(tb, ta) : (ta > tb);
                });
            std::vector<int> oldToNew(rowCount_, 0);
            std::vector<std::vector<std::wstring>> newText(rowCount_);
            std::unordered_map<long long, std::shared_ptr<Label>> newRich;
            std::unordered_map<long long, std::shared_ptr<UIElement>> newContents;
            for (int newPos = 0; newPos < rowCount_; ++newPos) {
                int oldRow = perm[newPos];
                oldToNew[oldRow] = newPos;
                newText[newPos] = cellText_[oldRow];
            }
            for (auto& kv : richCells_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (r >= 0 && r < rowCount_) newRich[CellKey(oldToNew[r], c)] = kv.second; }
            for (auto& kv : cellContents_) {
                int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                if (r >= 0 && r < rowCount_) newContents[CellKey(oldToNew[r], c)] = kv.second;
            }
            {
                std::unordered_map<long long, ViewLabelData> newAsync;
                for (auto& kv : asyncCellCache_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    if (r >= 0 && r < rowCount_) newAsync[CellKey(oldToNew[r], c)] = std::move(kv.second);
                }
                asyncCellCache_ = std::move(newAsync);
            }
            childrenView_.clear();
            DetachProviderCellContents();
            cellText_ = std::move(newText);
            richCells_ = std::move(newRich);
            cellContents_ = std::move(newContents);
            viewDirty_ = true;
            // 元数据随行重映射，排序后仍跟随原项目
            std::unordered_set<int> nd;
            for (int r : disabledRows_) if (r >= 0 && r < rowCount_) nd.insert(oldToNew[r]);
            disabledRows_ = std::move(nd);
            std::unordered_set<int> nhr;
            for (int r : hiddenRows_) if (r >= 0 && r < rowCount_) nhr.insert(oldToNew[r]);
            hiddenRows_ = std::move(nhr);
            std::unordered_set<int> nck;
            for (int r : checkedRows_) if (r >= 0 && r < rowCount_) nck.insert(oldToNew[r]);
            checkedRows_ = std::move(nck);
            std::unordered_map<long long, D2D1_COLOR_F> nc;
            for (auto& kv : cellTextColors_) {
                int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                if (r >= 0 && r < rowCount_) nc[CellKey(oldToNew[r], c)] = kv.second;
            }
            cellTextColors_ = std::move(nc);
            std::unordered_map<long long, std::wstring> nt;
            for (auto& kv : cellTips_) {
                int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                if (r >= 0 && r < rowCount_) nt[CellKey(oldToNew[r], c)] = kv.second;
            }
            cellTips_ = std::move(nt);
            std::unordered_map<int, float> nh;
            for (auto& kv : rowHeights_) if (kv.first >= 0 && kv.first < rowCount_) nh[oldToNew[kv.first]] = kv.second;
            rowHeights_ = std::move(nh);
            autoRowHeights_.clear();
            autoRowMeasureSignature_ = 0;
            sortColumn_ = col; sortAscending_ = ascending;
            cellSel_.clear(); selectedRow_ = -1; selectedCol_ = -1;
            SelectionChanged(selectedRow_, selectedCol_);   // 排序复位选中 → 通知外部同步
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            RequestRepaint();
        }
        int GetSortColumn() const { return sortColumn_; }
        bool IsSortAscending() const { return sortAscending_; }
        void SetShowSortIndicator(bool show) { showSortIndicator_ = show; RequestRepaint(); }
        void SetSortIndicatorColor(Color color) { sortIndicatorColor_ = color.ToD2D(); sortIndicatorBrush_.Reset(); RequestRepaint(); }
        void SetRowHeight(float height) {
            auto _rg = RenderGuard();
            rowHeight_ = max(1.0f, height);
            autoRowHeights_.clear();
            metricsDirty_ = true;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        void SetRowHeightAt(int row, float height) {
            auto _rg = RenderGuard();
            if (row < 0 || row >= rowCount_) return;
            rowHeights_[row] = max(1.0f, height);
            metricsDirty_ = true;
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        float GetRowHeightAt(int row) const {   // row = 源行号（不经过视图）
            auto it = rowHeights_.find(row);
            if (it != rowHeights_.end()) return it->second;
            if (autoRowHeight_) {
                auto measured = autoRowHeights_.find(row);
                if (measured != autoRowHeights_.end()) return measured->second;
            }
            return rowHeight_;
        }
        bool ClearRowHeightAt(int row) {
            auto _rg = RenderGuard();
            if (rowHeights_.erase(row) == 0) return false;
            metricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
            return true;
        }
        void SetAutoRowHeight(bool enable) {
            auto _rg = RenderGuard();
            if (autoRowHeight_ == enable) return;
            autoRowHeight_ = enable;
            autoRowHeights_.clear();
            autoRowMeasureSignature_ = 0;
            metricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        bool IsAutoRowHeight() const { return autoRowHeight_; }
        void SetAutoRowHeightLimits(float minimum, float maximum) {
            auto _rg = RenderGuard();
            autoRowHeightRange_ = viewcore::MakeSizeRange(minimum, maximum);
            autoRowHeights_.clear();
            autoRowMeasureSignature_ = 0;
            metricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        float GetAutoRowHeightMin() const { return autoRowHeightRange_.minimum; }
        float GetAutoRowHeightMax() const { return autoRowHeightRange_.maximum; }
        void SetAutoRowHeightPadding(float verticalPadding) {
            autoRowHeightPadding_ = max(0.0f, verticalPadding);
            autoRowHeights_.clear();
            autoRowMeasureSignature_ = 0;
            metricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        float GetAutoRowHeightPadding() const { return autoRowHeightPadding_; }
        void RecalculateRowHeights() {
            auto _rg = RenderGuard();
            autoRowHeights_.clear();
            autoRowMeasureSignature_ = 0;
            metricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        void SetHeaderHeight(float height) { auto _rg = RenderGuard(); headerHeight_ = max(1.0f, height); UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
        void SetIndicatorWidth(float width) { auto _rg = RenderGuard(); indicatorWidth_ = max(0.0f, width); UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
        void SetIndicatorHeightRatio(float ratio) { auto _rg = RenderGuard(); indicatorHeightRatio_ = clamp(ratio, 0.1f, 1.0f); RequestRepaint(); }
        void SetIndicatorColor(Color color) { MarkUserColor(); auto _rg = RenderGuard(); indicatorColor_ = color.ToD2D(); indicatorBrush_.Reset(); RequestRepaint(); }
        void SetIndicatorAnimationSpeed(float speed) { auto _rg = RenderGuard(); indicatorAnimSpeed_ = speed; }

        // 选择
        void SetSelectionMode(SelectionMode mode) { auto _rg = RenderGuard(); selectionMode_ = mode; InvalidateLayout(); RequestRepaint(); }
        SelectionMode GetSelectionMode() const { return selectionMode_; }
        // 框选开关 / 框选与勾选同步 / 多选结果查询
        void SetMarqueeEnabled(bool e) { marqueeEnabled_ = e; if (!e) { marqueeActive_ = false; pressActive_ = false; } RequestRepaint(); }
        bool IsMarqueeEnabled() const { return marqueeEnabled_; }
        void SetMarqueeCheckSync(bool e) { marqueeCheckSync_ = e; }
        bool IsMarqueeCheckSync() const { return marqueeCheckSync_; }
        int GetHoveredRow() const { return hoveredRow_; }
        int GetHoveredColumn() const { return hoveredCol_; }
        void RefreshCells() {
            auto _rg = RenderGuard();
            if (asyncCellFlow_) asyncCellFlow_.Cancel();
            asyncCellCache_.clear();
            asyncCellWanted_.clear();
            asyncCellPending_.clear();
            asyncCellRangeIndex_ = 0;
            asyncCellLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            InvalidateCellPool();
            childrenDirty_ = true;
            lastChildrenSig_ = ~0ull;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        std::vector<std::pair<int, int>> GetSelectedCells() const {
            std::unordered_set<long long> selected = cellSel_;
            if (selectedRow_ >= 0 && selectedCol_ >= 0) selected.insert(CellKey(selectedRow_, selectedCol_));
            std::vector<std::pair<int, int>> v;
            for (long long k : selected) v.push_back({ CellKeyRow(k), CellKeyCol(k) });
            std::sort(v.begin(), v.end());
            return v;
        }
        std::vector<int> GetSelectedRows() const {
            std::vector<int> rows;
            for (auto& cell : GetSelectedCells()) {
                int r = cell.first;
                if (std::find(rows.begin(), rows.end(), r) == rows.end()) rows.push_back(r);
            }
            std::sort(rows.begin(), rows.end());
            return rows;
        }
        std::vector<int> GetSelectedColumns() const {
            std::vector<int> cols;
            for (auto& cell : GetSelectedCells()) {
                int c = cell.second;
                if (std::find(cols.begin(), cols.end(), c) == cols.end()) cols.push_back(c);
            }
            std::sort(cols.begin(), cols.end());
            return cols;
        }
        // 框选状态（每行 bool）与行勾选
        std::vector<bool> GetSelectionStates() const {
            std::vector<bool> v(rowCount_, false);
            if (selectedRow_ >= 0 && selectedRow_ < rowCount_) v[selectedRow_] = true;
            for (int r = 0; r < rowCount_; ++r) {
                for (int c = 0; c < colCount_; ++c) if (cellSel_.count(CellKey(r, c))) { v[r] = true; break; }
            }
            return v;
        }
        void SetCheckable(bool enable) {
            auto _rg = RenderGuard();
            itemsCheckable_ = enable;
            if (!enable) checkedRows_.clear();
            childrenDirty_ = true;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsCheckable() const { return itemsCheckable_; }
        void SetRowChecked(int row, bool checked) {
            auto _rg = RenderGuard();
            if (row < 0 || row >= rowCount_) return;
            bool cur = checkedRows_.count(row) > 0;
            if (cur == checked) return;
            if (checked) checkedRows_.insert(row); else checkedRows_.erase(row);
            ItemCheckStateChanged(row, checked);
            RequestRepaint();
        }
        bool IsRowChecked(int row) const { return checkedRows_.count(row) > 0; }
        std::vector<bool> GetRowCheckStates() const {
            std::vector<bool> v(rowCount_, false);
            for (int r = 0; r < rowCount_; ++r) v[r] = checkedRows_.count(r) > 0;
            return v;
        }
        std::vector<int> GetCheckedRows() const {
            std::vector<int> v(checkedRows_.begin(), checkedRows_.end());
            std::sort(v.begin(), v.end());
            return v;
        }
        void SetCheckBoxColor(Color c) { checkBoxColor_ = c.ToD2D(); RequestRepaint(); }
        void SetCheckMarkColor(Color c) { checkMarkColor_ = c.ToD2D(); RequestRepaint(); }

        std::unordered_set<int> CurrentSelectedRows() const {
            std::unordered_set<int> rows;
            if (!cellSel_.empty()) {
                for (long long key : cellSel_) rows.insert(CellKeyRow(key));
            }
            else if (selectedRow_ >= 0) rows.insert(selectedRow_);
            return rows;
        }
        void SyncCheckedRowsWithSelection(const std::unordered_set<int>& previous) {
            if (!marqueeCheckSync_ || !itemsCheckable_) return;
            std::unordered_set<int> now = CurrentSelectedRows();
            std::unordered_set<int> affected = previous;
            affected.insert(now.begin(), now.end());
            for (int row : affected) {
                bool want = now.count(row) > 0;
                bool has = checkedRows_.count(row) > 0;
                if (want == has) continue;
                if (want) checkedRows_.insert(row); else checkedRows_.erase(row);
                ItemCheckStateChanged(row, want);
            }
        }
        void SetCurrentCell(int row, int col) {
            SetCurrentCellInternal(row, col, true);
        }
        void SetCurrentCellNoScroll(int row, int col) {
            SetCurrentCellInternal(row, col, false);
        }
        int GetCurrentRow() const { return selectedRow_; }
        int GetCurrentColumn() const { return selectedCol_; }

        struct CellHit {
            int row = -1;
            int col = -1;
            explicit operator bool() const { return row >= 0 && col >= 0; }
        };

        // Real hit-test for pointer routing. Unlike a coordinate estimate, this
        // uses the same header/scrollbar/row metrics as mouse handling.
        CellHit HitTestCellAt(float x, float y) {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return {};
            const float header = headerVisible_ ? headerHeight_ : 0.0f;
            if (y <= arrangedRect_.y + header) return {};
            if (showVerticalScrollBar_ &&
                x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_) {
                return {};
            }
            if (showHorizontalScrollBar_ &&
                y >= arrangedRect_.y + arrangedRect_.height - scrollBarWidth_) {
                return {};
            }

            const float relX = LocalToContentX(x);
            const float relY =
                y - arrangedRect_.y - header + Snap(scrollOffsetY_);
            const int vi = RowAtY(relY);
            const int col = GetColumnIndexAtX(relX);
            if (vi < 0 || vi >= static_cast<int>(view_.size()) ||
                col < 0 || col >= colCount_) {
                return {};
            }
            return { view_[static_cast<size_t>(vi)], col };
        }

        // 样式
        void SetBackgroundColor(Color color) {
            MarkUserColor(); backgroundColor_ = color.ToD2D(); bgBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetHeaderBackgroundColor(Color color) {
            MarkUserColor(); headerBackgroundColor_ = color.ToD2D(); headerBgBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"header", StyleTokens::HeaderBackgroundFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetTextColor(Color color) { MarkUserColor();
            textColor_ = color.ToD2D();
            // Visible pooled labels may keep the same cell key across theme changes.
            childrenDirty_ = true;
            InvalidateCellPool();
            for (auto& kv : richCells_) if (kv.second && cellTextColors_.find(kv.first) == cellTextColors_.end()) kv.second->SetTextColor(color);   // 单元格已显式设色 → 不覆盖
            textBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, color);
            RequestRepaint();
        }
        void SetHeaderTextColor(Color color) {
            MarkUserColor(); headerTextColor_ = color.ToD2D(); headerTextBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValueForPart(L"header", StyleTokens::TextColor, color);
            RequestRepaint();
        }
        void SetSelectedColor(Color color) {
            MarkUserColor(); selectedColor_ = color.ToD2D(); selectedBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::RowSelectedFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetHoverColor(Color color) {
            MarkUserColor(); hoverColor_ = color.ToD2D(); hoverBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::RowHoverFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetGridLineColor(Color color) {
            gridLineColor_ = color.ToD2D(); gridLineBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::GridLineColor, color);
            RequestRepaint();
        }
        void SetBorderColor(Color color) {
            MarkUserColor(); borderColor_ = color.ToD2D(); borderBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColor, color);
            RequestRepaint();
        }
        void SetScrollBarColors(Color track, Color thumb, Color hoverThumb) { MarkUserColor();
            scrollTrackColor_ = track.ToD2D();
            scrollThumbColor_ = thumb.ToD2D();
            scrollHoverThumbColor_ = hoverThumb.ToD2D();
            scrollTrackBrush_.Reset();
            scrollThumbBrush_.Reset();
            if (!ThemeManager::IsApplying()) {
                SetStyleValue(StyleTokens::ScrollTrackFill, StyleFill::Solid(track));
                SetStyleValue(StyleTokens::ScrollThumbFill, StyleFill::Solid(thumb));
                SetStyleValue(StyleTokens::ScrollThumbFillHover, StyleFill::Solid(hoverThumb));
            }
            RequestRepaint();
        }
        void SetScrollBarWidth(float width) { scrollBarWidth_ = width; InvalidateLayout(); RequestRepaint(); }
        void SetScrollWheelStep(float step) { scrollWheelStep_ = step; }
        void SetScrollAnimationSpeed(float speed) { scrollAnimationSpeed_ = speed; }
        void SetHoverAnimationSpeed(float speed) { hoverAnimationSpeed_ = speed; }

        // 全局默认样式
        static void SetDefaultHeaderHeight(float height) { DefaultHeaderHeight = height; }
        static void SetDefaultRowHeight(float height) { DefaultRowHeight = height; }
        static void SetDefaultMinColumnWidth(float width) { DefaultMinColumnWidth = width; }
        static void SetDefaultColors(Color bg, Color headerBg, Color text, Color headerText, Color selected, Color hover, Color gridLine, Color border) {
            DefaultBackgroundColor = bg.ToD2D();
            DefaultHeaderBackgroundColor = headerBg.ToD2D();
            DefaultTextColor = text.ToD2D();
            DefaultHeaderTextColor = headerText.ToD2D();
            DefaultSelectedColor = selected.ToD2D();
            DefaultHoverColor = hover.ToD2D();
            DefaultGridLineColor = gridLine.ToD2D();
            DefaultBorderColor = border.ToD2D();
        }
        static void SetDefaultIndicatorColor(Color color) { DefaultIndicatorColor = color.ToD2D(); }
        static void SetDefaultIndicatorWidth(float width) { DefaultIndicatorWidth = width; }
        static void SetDefaultIndicatorHeightRatio(float ratio) { DefaultIndicatorHeightRatio = clamp(ratio, 0.1f, 1.0f); }
        static void SetDefaultIndicatorAnimationSpeed(float speed) { DefaultIndicatorAnimSpeed = speed; }
        static void SetDefaultScrollBarColors(Color track, Color thumb, Color hoverThumb) {
            DefaultScrollTrackColor = track.ToD2D();
            DefaultScrollThumbColor = thumb.ToD2D();
            DefaultScrollHoverThumbColor = hoverThumb.ToD2D();
        }
        static void SetDefaultScrollBarWidth(float width) { DefaultScrollBarWidth = width; }
        static void SetDefaultScrollBarMinLength(float length) { DefaultScrollBarMinLength = length; }
        static void SetDefaultScrollWheelStep(float step) { DefaultScrollWheelStep = step; }
        static void SetDefaultScrollAnimationSpeed(float speed) { DefaultScrollAnimationSpeed = speed; }
        static void SetDefaultHoverAnimationSpeed(float speed) { DefaultHoverAnimationSpeed = speed; }
        static void SetDefaultSize(float width, float height) { DefaultWidth = width; DefaultHeight = height; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }
        static void SetDefaultColumnResizeHitWidth(float width) { DefaultColumnResizeHitWidth = width; }

        // UIElement 接口
        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }
        bool IsFocusable() const override { return true; }

        Size MeasureOverride(const Size& availableSize) override {
            // 与图表一致：认 SetFillWidth/Height，有有限可用空间就填满；否则用显式/默认尺寸。
            // （原来直接 return Size(width_,height_) → 自身不填充，只能靠父容器拉伸权值撑大）
            float w = (GetFillWidth()  && availableSize.width  != FLT_MAX && availableSize.width  > 0.0f) ? availableSize.width  : width_;
            float h = (GetFillHeight() && availableSize.height != FLT_MAX && availableSize.height > 0.0f) ? availableSize.height : height_;
            return Size(w, h);
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            if (autoColumnWidth_) autoColumnRefreshCached_ = true;
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            childrenDirty_ = true;              // 重排过 → 可见单元格列表必须重建
        }

        // 作废所有池槽绑定（下次 GetChildren 重绑）——视觉相关 API 改了内容/颜色/禁用/对齐后调用
        void InvalidateCellPool() { for (auto& kk : poolCell_) kk = -1; }

        // Label 化：单元格 Label 的统一初始化（套 TableView 字体 / 列对齐 / 内边距，关自身缓存）
        void PrepareCellLabel(const std::shared_ptr<Label>& lb, int col) const {
            if (!lb) return;
            lb->SetUseCache(false);
            FontSpec spec = GetEffectiveFontSpec();
            if (!(lb->GetEffectiveFontSpec() == spec)) lb->SetFont(spec);
            Label::HAlign ha = Label::HAlign::Left;
            TextHAlign a = GetColumnAlignment(col);
            if (a == TextHAlign::Center) ha = Label::HAlign::Center;
            else if (a == TextHAlign::Right) ha = Label::HAlign::Right;
            if (lb->GetHorizontalAlignment() != ha) lb->SetAlignment(ha, Label::VAlign::Center);
            lb->SetPadding(0.0f);
            lb->SetRichTextClip(richClip_);
        }
        void OnFontChanged() override {
            for (size_t i = 0; i < pool_.size(); ++i) {
                if (pool_[i] && i < poolCell_.size() && poolCell_[i] >= 0)
                    PrepareCellLabel(pool_[i], CellKeyCol(poolCell_[i]));
            }
            for (auto& kv : richCells_) if (kv.second) PrepareCellLabel(kv.second, CellKeyCol(kv.first));
            autoRowHeights_.clear();
            autoRowMeasureSignature_ = 0;
            autoColumnDirty_ = true;
            UIElement::OnFontChanged();
        }

        // 影响“可见单元格布局”的全部判据集中到一处 → 单一签名
        uint64_t ChildrenSig() const {
            EnsureView();   // 保证 view_ 已更新
            uint64_t s = 1469598103934665603ull;
            auto mix = [&](uint64_t v) { s = (s ^ v) * 1099511628211ull; };
            auto fb = [](float f) { uint32_t u; std::memcpy(&u, &f, sizeof(u)); return (uint64_t)u; };
            for (int c = 0; c < colCount_; ++c) mix(fb(GetEffectiveColumnWidth(c)));   // 列宽（顺序敏感）
            mix(fb(Snap(scrollOffsetX_))); mix(fb(Snap(scrollOffsetY_)));
            mix(fb(TotalRowsHeight()));
            mix((uint64_t)view_.size());
            mix((uint64_t)(viewVersion_ + 1));
            mix((uint64_t)colCount_);
            mix(fb(arrangedRect_.x)); mix(fb(arrangedRect_.y));
            mix(fb(arrangedRect_.width)); mix(fb(arrangedRect_.height));
            return s;
        }
        // Label 化：可见单元格 Label 作为子元素进入 Window 合成流程（就地摆到滚动后的位置）
        std::vector<int> AsyncRequiredSourceRows(int firstVi, int lastVi) const {
            std::vector<int> keys;
            if (firstVi < 0 || lastVi < firstVi || view_.empty()) return keys;
            firstVi = min(firstVi, (int)view_.size() - 1);
            lastVi = min(lastVi, (int)view_.size() - 1);
            if (lastVi < firstVi) return keys;
            keys.reserve((size_t)(lastVi - firstVi + 1));
            for (int vi = firstVi; vi <= lastVi; ++vi) {
                if (vi >= 0 && vi < (int)view_.size()) keys.push_back(view_[(size_t)vi]);
            }
            return keys;
        }
        std::vector<viewcore::SourceRange> MissingAsyncCellRanges(
            const std::vector<viewcore::SourceRange>& wanted) const {
            std::vector<viewcore::SourceRange> missing;
            for (const auto& range : wanted) {
                bool need = false;
                for (int row = range.first; row <= range.last && !need; ++row) {
                    for (int col = 0; col < colCount_; ++col) {
                        if (asyncCellCache_.find(CellKey(row, col)) == asyncCellCache_.end()) {
                            need = true;
                            break;
                        }
                    }
                }
                if (need) missing.push_back(range);
            }
            return missing;
        }
        void FinishAsyncCellPlan() {
            for (auto it = asyncCellCache_.begin(); it != asyncCellCache_.end(); ) {
                if (!viewcore::SourceRangesContain(asyncCellWanted_, CellKeyRow(it->first)))
                    it = asyncCellCache_.erase(it);
                else
                    ++it;
            }
        }
        void StartNextAsyncCellRange() {
            if (asyncCellRangeIndex_ >= asyncCellPending_.size()) {
                asyncCellLoading_ = false;
                FinishAsyncCellPlan();
                InvalidateCellPool();
                childrenDirty_ = true;
                lastChildrenSig_ = ~0ull;
                InvalidateLayout();
                RequestRepaint();
                return;
            }
            const auto range = asyncCellPending_[asyncCellRangeIndex_++];
            auto alive = asyncCellAlive_;
            asyncCellFlow_.Start(AsyncOwner(alive),
                [fetch = asyncCellFetcher_, range, expectedCols = colCount_](AsyncCancelToken token, AsyncProgress progress) {
                    auto batch = fetch(range.first, range.count(), token, progress);
                    viewcore::ValidateAsyncCellBatch(batch, range.first, range.count(), expectedCols);
                    return batch;
                },
                [this, alive](AsyncCellBatch batch) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    for (size_t row = 0; row < batch.rows.size(); ++row) {
                        for (size_t col = 0; col < batch.rows[row].size(); ++col) {
                            asyncCellCache_[CellKey(batch.first + (int)row, (int)col)] =
                                std::move(batch.rows[row][col]);
                        }
                    }
                    StartNextAsyncCellRange();
                },
                [this, alive](std::exception_ptr error) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    asyncCellLoading_ = false;
                    asyncFailed_ = true;
                    asyncLoadError_ = viewcore::ExceptionMessage(error);
                    asyncCellPending_.clear();
                    asyncCellRangeIndex_ = 0;
                    InvalidateCellPool();
                    childrenDirty_ = true;
                    lastChildrenSig_ = ~0ull;
                    UpdateScrollInfo();
                    InvalidateLayout();
                    RequestRepaint();
                    AsyncLoadFailed(error);
                },
                {},
                [this, alive]() {
                    if (!alive->load()) return;
                    asyncCellLoading_ = false;
                    RequestRepaint();
                });
        }
        void RequestAsyncCells(int firstVi, int lastVi) {
            if (asyncFailed_ || !asyncCellFetcher_ || firstVi < 0 || lastVi < firstVi || view_.empty()) return;
            const auto wanted = viewcore::PlanSourceRanges(
                AsyncRequiredSourceRows(firstVi, lastVi), rowCount_);
            if (wanted.empty()) return;
            if (asyncCellLoading_ && viewcore::SameSourceRanges(wanted, asyncCellWanted_)) return;
            auto missing = MissingAsyncCellRanges(wanted);
            if (missing.empty()) {
                asyncCellWanted_ = wanted;
                FinishAsyncCellPlan();
                return;
            }
            if (asyncCellLoading_) asyncCellFlow_.Cancel();
            asyncCellWanted_ = wanted;
            asyncCellPending_ = std::move(missing);
            asyncCellRangeIndex_ = 0;
            asyncCellLoading_ = true;
            StartNextAsyncCellRange();
        }

        void RefreshChildren() override {   // 只在 update/layout 阶段（UI 线程）调用；GetChildren 不再改树
            EnsureView();
            EnsureAutoMetrics();
            uint64_t sig = ChildrenSig();
            if (!childrenDirty_ && sig == lastChildrenSig_) return;
            childrenDirty_ = false;
            lastChildrenSig_ = sig;
            childrenView_.clear();
            if (view_.empty() || colCount_ <= 0) return;
            float headerOffset = headerVisible_ ? headerHeight_ : 0.0f;
            float viewportWidth = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0);
            float viewportHeight = arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);
            Rect contentClip(arrangedRect_.x, arrangedRect_.y + headerOffset, viewportWidth, viewportHeight - headerOffset);
            int firstRow = RowAtY(scrollOffsetY_); if (firstRow < 0) firstRow = 0;
            int lastRow = RowAtY(scrollOffsetY_ + viewportHeight - headerOffset);
            if (lastRow < 0) lastRow = (int)view_.size() - 1;
            if (lastRow > (int)view_.size() - 1) lastRow = (int)view_.size() - 1;
            RequestAsyncCells(firstRow, lastRow);
            std::unordered_set<long long> visibleProviderCells;
            int maxSlots = (lastRow - firstRow + 1) * colCount_; if (maxSlots < 0) maxSlots = 0;
            if ((int)pool_.size() < maxSlots) {
                int old = (int)pool_.size();
                pool_.resize(maxSlots); poolCell_.resize(maxSlots, -1);
                for (int kk = old; kk < maxSlots; ++kk) { pool_[kk] = std::make_shared<Label>(); pool_[kk]->SetParent(const_cast<TableView*>(this)); }
            }
            int k = 0;
            float colX = ContentToLocalX(0.0f);
            for (int col = 0; col < colCount_; ++col) {
                float colWidth = GetEffectiveColumnWidth(col);
                if (colWidth <= 0.0f) { colX += colWidth; continue; }
                bool colVisible = (colX + colWidth >= arrangedRect_.x) && (colX <= arrangedRect_.x + viewportWidth);
                if (colVisible) {
                    for (int vi = firstRow; vi <= lastRow; ++vi) {
                        int row = view_[vi];
                        float rowY = arrangedRect_.y + headerOffset + RowTop(vi) - Snap(scrollOffsetY_);
                        float textLeft = colX + 8.0f;
                        if (col == 0) textLeft += indicatorWidth_ + (itemsCheckable_ ? 21.0f : 0.0f);
                        float availW = (colX + colWidth - 8.0f) - textLeft;
                        if (availW < 0.0f) availW = 0.0f;
                        auto cellRect = [&](UIElement* el) {
                            float b = max(3.0f, el ? el->GetBleed() : 3.0f);   // 读元素自身 bleed
                            return Rect(textLeft, rowY - b, availW, RowHeightAt(vi) + b * 2.0f);
                            };
                        long long key = CellKey(row, col);
                        if (auto content = ResolveCellContent(row, col)) {
                            if (!cellContents_.count(key)) visibleProviderCells.insert(key);
                            float padLeft = cellContentPadding_.left;
                            float padRight = cellContentPadding_.right;
                            float padTop = cellContentPadding_.top;
                            float padBottom = cellContentPadding_.bottom;
                            Rect cr(textLeft + padLeft, rowY + padTop,
                                max(0.0f, availW - padLeft - padRight),
                                max(0.0f, RowHeightAt(vi) - padTop - padBottom));
                            content->Measure(Size(cr.width, cr.height));
                            content->Arrange(cr);
                            content->SetClipRect(contentClip);
                            if (Window* w = GetWindow()) {
                                if (content->GetWindow() != w) {
                                    RefreshContentDescendants(content.get());
                                    content->AttachWindowRecursive(w);
                                }
                            }
                            childrenView_.push_back(content.get());
                            continue;
                        }
                        auto rc = richCells_.find(key);
                        if (rc != richCells_.end() && rc->second) {
                            auto& rb = rc->second;
                            PrepareCellLabel(rb, col);
                            rb->Arrange(cellRect(rb.get())); rb->SetClipRect(contentClip);
                            childrenView_.push_back(rb.get());
                            continue;
                        }
                        if (k >= (int)pool_.size()) break;
                        auto& lb = pool_[k];
                        if (poolCell_[k] != key) {
                            poolCell_[k] = key;
                            PrepareCellLabel(lb, col);
                            auto cit = cellTextColors_.find(key);
                            if (asyncCellFetcher_) {
                                auto ait = asyncCellCache_.find(key);
                                if (ait != asyncCellCache_.end()) ApplyViewLabel(*lb, ait->second);
                                else {
                                    ViewLabelData empty;
                                    empty.text = asyncFailed_ ? asyncFailedText_ : asyncLoadingText_;
                                    ApplyViewLabel(*lb, empty);
                                }
                                if (cit != cellTextColors_.end())
                                    lb->SetTextColor(Color(cit->second.r, cit->second.g, cit->second.b, cit->second.a));
                            }
                            else if (cellLabelProvider_) {
                                lb->ClearChildren();
                                lb->SetImage(nullptr);
                                lb->SetIcon(Icon::None);
                                lb->SetTextFast(L"");
                                cellLabelProvider_(row, col, *lb);
                                virtualCellText_[key] = lb->GetText();
                                if (cit != cellTextColors_.end())
                                    lb->SetTextColor(Color(cit->second.r, cit->second.g, cit->second.b, cit->second.a));
                            }
                            else {
                                lb->SetTextFast(GetItemText(row, col));
                                D2D1_COLOR_F tc = (cit != cellTextColors_.end()) ? cit->second : textColor_;
                                lb->SetTextColor(Color(tc.r, tc.g, tc.b, tc.a));
                            }
                            lb->Measure(Size(availW, RowHeightAt(vi)));
                            lb->SetEnabled(!disabledRows_.count(row));
                        }
                        lb->Arrange(cellRect(lb.get())); lb->SetClipRect(contentClip);
                        childrenView_.push_back(lb.get());
                        k++;
                    }
                }
                colX += colWidth;
            }
            // Detaching a focused descendant can synchronously call back into the view.
            std::vector<std::shared_ptr<UIElement>> evicted;
            for (auto it = cellContentCache_.begin(); it != cellContentCache_.end(); ) {
                if (!visibleProviderCells.count(it->first)) {
                    if (it->second) evicted.push_back(std::move(it->second));
                    it = cellContentCache_.erase(it);
                } else {
                    ++it;
                }
            }
            for (auto& child : evicted) child->SetParent(nullptr);
            AppendEditFlyoutAnchor();
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
        std::optional<D2D1_RECT_F> GetClipRect() const override {
            return D2D1::RectF(arrangedRect_.x - 2.0f, arrangedRect_.y - 2.0f,
                arrangedRect_.x + arrangedRect_.width + 2.0f, arrangedRect_.y + arrangedRect_.height + 2.0f);
        }
        mutable uint64_t lastChildrenSig_ = ~0ull;   // TableView::RefreshChildren 的单一版本签名

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;

            StyleSnapshot rootDefaults;
            rootDefaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(Color::FromD2D(backgroundColor_));
            rootDefaults.values[StyleTokens::BorderColor] = Color::FromD2D(borderColor_);
            rootDefaults.values[StyleTokens::BorderWidth] = 1.0f;
            rootDefaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
            rootDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot rootStyle = ResolveElementStyle(
                this, L"root", GetStyleState(), rootDefaults);
            const StyleCorners rootCorners = rootStyle.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(4.0f));
            PaintStyleFill(rt, arrangedRect_, rootCorners,
                rootStyle.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(Color::FromD2D(backgroundColor_))),
                rootStyle.GetFloat(StyleTokens::Opacity, 1.0f) *
                    GetEffectiveSurfaceOpacity(rootStyle));

            float viewportWidth = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0);
            float viewportHeight = arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);
            float headerOffset = headerVisible_ ? headerHeight_ : 0;

            D2D1_RECT_F contentClipRect = D2D1::RectF(arrangedRect_.x, arrangedRect_.y + headerOffset,
                arrangedRect_.x + viewportWidth, arrangedRect_.y + viewportHeight);
            ComPtr<ID2D1PathGeometry> _rgeo = CreateStyleRoundedGeometry(
                rt, arrangedRect_, rootCorners);
            bool _rl = false;
            if (_rgeo) {
                D2D1_LAYER_PARAMETERS _lp = D2D1::LayerParameters(D2D1::InfiniteRect(), _rgeo.Get(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                rt->PushLayer(&_lp, nullptr); _rl = true;
            }
            rt->PushAxisAlignedClip(contentClipRect, D2D1_ANTIALIAS_MODE_ALIASED);

            int firstRow = RowAtY(scrollOffsetY_);
            if (firstRow < 0) firstRow = 0;
            int lastRow = RowAtY(scrollOffsetY_ + viewportHeight - headerOffset);
            if (lastRow < 0) lastRow = (int)view_.size() - 1;
            lastRow = min(lastRow, (int)view_.size() - 1);

            IDWriteTextFormat* fmt = GetFontFormat();
            FontSpec spec = GetEffectiveFontSpec();

            float colX = ContentToLocalX(0.0f);
            for (int col = 0; col < colCount_; ++col) {
                float colWidth = GetEffectiveColumnWidth(col);
                if (colWidth <= 0.0f) { colX += colWidth; continue; }
                if (colX + colWidth >= arrangedRect_.x && colX <= arrangedRect_.x + viewportWidth) {
                    for (int row = firstRow; row <= lastRow && row < (int)view_.size(); ++row) {
                        int src = view_[row];
                        float rowY = arrangedRect_.y + headerOffset + RowTop(row) - Snap(scrollOffsetY_);
                        D2D1_RECT_F cellRect = D2D1::RectF(colX, rowY, colX + colWidth, rowY + RowHeightAt(row));

                        bool isSelected = cellSel_.count(CellKey(src, col)) > 0;
                        if (!isSelected) {
                            if (selectionMode_ == SelectionMode::Cell && src == selectedRow_ && col == selectedCol_)
                                isSelected = true;
                            else if (selectionMode_ == SelectionMode::Row && src == selectedRow_)
                                isSelected = true;
                            else if (selectionMode_ == SelectionMode::Column && col == selectedCol_)
                                isSelected = true;
                        }

                        bool isHovered = false;
                        if (selectionMode_ == SelectionMode::Cell)
                            isHovered = (src == hoveredRow_ && col == hoveredCol_);
                        else if (selectionMode_ == SelectionMode::Row)
                            isHovered = (src == hoveredRow_);
                        else if (selectionMode_ == SelectionMode::Column)
                            isHovered = (col == hoveredCol_);

                        if (isSelected || isHovered || (alternatingRowColors_ && (src & 1))) {
                            StyleState cellState = StyleState::Normal;
                            if (isSelected) cellState |= StyleState::Selected;
                            if (isHovered) cellState |= StyleState::Hover;
                            if (disabledRows_.count(src)) cellState |= StyleState::Disabled;
                            StyleSnapshot cellDefaults;
                            cellDefaults.values[StyleTokens::RowSelectedFill] =
                                StyleFill::Solid(Color::FromD2D(selectedColor_));
                            cellDefaults.values[StyleTokens::RowHoverFill] =
                                StyleFill::Solid(Color::FromD2D(hoverColor_));
                            cellDefaults.values[StyleTokens::RowAlternateFill] =
                                StyleFill::Solid(Color::FromD2D(alternateRowColor_));
                            cellDefaults.values[StyleTokens::CornerRadius] = StyleCorners(0.0f);
                            cellDefaults.values[StyleTokens::Opacity] = 1.0f;
                            const wchar_t* cellPart = alternatingRowColors_ && (src & 1) &&
                                !isSelected && !isHovered ? L"row.alternate" : L"row";
                            StyleSnapshot cellStyle = ResolveElementStyle(
                                this, cellPart, cellState, cellDefaults, src, col);
                            StyleFill cellFill = isSelected
                                ? cellStyle.GetFill(StyleTokens::RowSelectedFill,
                                    StyleFill::Solid(Color::FromD2D(selectedColor_)))
                                : (isHovered
                                    ? cellStyle.GetFill(StyleTokens::RowHoverFill,
                                        StyleFill::Solid(Color::FromD2D(hoverColor_)))
                                    : cellStyle.GetFill(StyleTokens::RowAlternateFill,
                                        StyleFill::Solid(Color::FromD2D(alternateRowColor_))));
                            PaintStyleFill(rt,
                                Rect(cellRect.left, cellRect.top,
                                    cellRect.right - cellRect.left,
                                    cellRect.bottom - cellRect.top),
                                cellStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(0.0f)),
                                cellFill, cellStyle.GetFloat(StyleTokens::Opacity, 1.0f));
                        }

                        float cellTextLeft = cellRect.left + 4.0f;
                        if (col == 0) {
                            cellTextLeft += indicatorWidth_ + 4.0f;
                            if (itemsCheckable_) {
                                float size = 15.0f;
                                float ccy = (cellRect.top + cellRect.bottom) / 2.0f;
                                D2D1_RECT_F cbRect = D2D1::RectF(cellTextLeft, ccy - size / 2.0f, cellTextLeft + size, ccy + size / 2.0f);
                                bool on = checkedRows_.count(src) > 0;
                                CheckBox::DrawBox(rt, cbRect, on ? 1.0f : 0.0f,
                                    on ? CheckBox::State::Checked : CheckBox::State::Unchecked,
                                    checkBoxColor_, checkMarkColor_, gridLineColor_, 4.0f, rowCheckBrush_);
                                cellTextLeft = cbRect.right + 6.0f;
                            }
                        }
                        // Label 化：单元格文本由该格 Label 自己画（走 Window 合成递归，见 GetChildren）
                    }
                    if (showGrid_) {
                        if (!gridLineBrush_) rt->CreateSolidColorBrush(gridLineColor_, gridLineBrush_.GetAddressOf());
                        else gridLineBrush_->SetColor(gridLineColor_);
                        if (gridLineBrush_) {
                            rt->DrawLine(D2D1::Point2F(colX, arrangedRect_.y + headerOffset),
                                D2D1::Point2F(colX, arrangedRect_.y + viewportHeight), gridLineBrush_.Get(), 1.0f);
                        }
                    }
                }
                colX += colWidth;
            }

            if (showGrid_) {
                if (!gridLineBrush_) rt->CreateSolidColorBrush(gridLineColor_, gridLineBrush_.GetAddressOf());
                else gridLineBrush_->SetColor(gridLineColor_);
                if (gridLineBrush_) {
                    for (int row = firstRow; row <= lastRow && row < (int)view_.size(); ++row) {
                        float lineY = arrangedRect_.y + headerOffset + RowTop(row + 1) - Snap(scrollOffsetY_);
                        rt->DrawLine(D2D1::Point2F(arrangedRect_.x, lineY),
                            D2D1::Point2F(arrangedRect_.x + viewportWidth, lineY), gridLineBrush_.Get(), 1.0f);
                    }
                }
            }

            if (selectedRow_ >= 0) {
                int selVi = VisibleOfSource(selectedRow_);
                if (selVi >= 0) {
                    float rh = RowHeightAt(selVi);
                    float indicatorTop = arrangedRect_.y + headerOffset + indicatorY_ - Snap(scrollOffsetY_);
                    float indicatorHeight = rh * indicatorHeightRatio_;
                    float indicatorOffset = (rh - indicatorHeight) / 2.0f;
                    float drawTop = indicatorTop + indicatorOffset;
                    float drawBottom = drawTop + indicatorHeight;
                    if (drawBottom > arrangedRect_.y + headerOffset && drawTop < arrangedRect_.y + viewportHeight) {
                        if (!indicatorBrush_) rt->CreateSolidColorBrush(indicatorColor_, indicatorBrush_.GetAddressOf());
                        else indicatorBrush_->SetColor(indicatorColor_);
                        D2D1_RECT_F indicatorRect = D2D1::RectF(arrangedRect_.x, drawTop,
                            arrangedRect_.x + indicatorWidth_, drawBottom);
                        rt->FillRoundedRectangle(D2D1::RoundedRect(indicatorRect, indicatorWidth_ / 2, indicatorWidth_ / 2), indicatorBrush_.Get());
                    }
                }
            }

            if (marqueeActive_) {
                float vx0 = arrangedRect_.x + min(pressStartCX_, marqueeCurCX_) - Snap(scrollOffsetX_);
                float vx1 = arrangedRect_.x + max(pressStartCX_, marqueeCurCX_) - Snap(scrollOffsetX_);
                float vy0 = arrangedRect_.y + headerOffset + min(pressStartCY_, marqueeCurCY_) - Snap(scrollOffsetY_);
                float vy1 = arrangedRect_.y + headerOffset + max(pressStartCY_, marqueeCurCY_) - Snap(scrollOffsetY_);
                if (!marqueeFillBrush_) rt->CreateSolidColorBrush(D2D1::ColorF(0.20f, 0.55f, 0.90f, 0.18f), marqueeFillBrush_.GetAddressOf());
                if (!marqueeBorderBrush_) rt->CreateSolidColorBrush(D2D1::ColorF(0.0f, 0.47f, 0.84f, 0.95f), marqueeBorderBrush_.GetAddressOf());
                D2D1_RECT_F mr = D2D1::RectF(vx0, vy0, vx1, vy1);
                if (marqueeFillBrush_) rt->FillRectangle(mr, marqueeFillBrush_.Get());
                if (marqueeBorderBrush_) rt->DrawRectangle(mr, marqueeBorderBrush_.Get(), 2.0f);
            }

            rt->PopAxisAlignedClip();

            if (headerVisible_) DrawHeader(rt, viewportWidth);
            if (_rl) rt->PopLayer();

            if (showVerticalScrollBar_) DrawVerticalScrollBar(rt, viewportHeight);
            if (showHorizontalScrollBar_) DrawHorizontalScrollBar(rt, viewportWidth);

            StrokeStyleBorder(rt, arrangedRect_, rootCorners,
                rootStyle.GetColor(StyleTokens::BorderColor, Color::FromD2D(borderColor_)),
                rootStyle.GetFloat(StyleTokens::BorderWidth, 1.0f),
                rootStyle.GetFloat(StyleTokens::Opacity, 1.0f));

            // 表头分隔线最后重画，确保不被行/选中背景覆盖
            if (headerVisible_) {
                float sepY = Snap(arrangedRect_.y + headerOffset) + 0.5f;
                if (!gridLineBrush_) rt->CreateSolidColorBrush(gridLineColor_, gridLineBrush_.GetAddressOf());
                else gridLineBrush_->SetColor(gridLineColor_);
                if (gridLineBrush_)
                    rt->DrawLine(D2D1::Point2F(arrangedRect_.x, sepY),
                        D2D1::Point2F(arrangedRect_.x + viewportWidth, sepY), gridLineBrush_.Get(), 1.0f);
            }
        }

        HCURSOR GetPointerCursorAt(float x, float y, bool pressed) const override {
            if (!IsEffectivelyEnabled()) return GetPointerCursor(pressed);
            if (isResizingColumn_ || isDraggingHorizontal_) return LoadCursor(nullptr, IDC_SIZEWE);
            if (isDraggingVertical_) return LoadCursor(nullptr, IDC_SIZENS);
            if (!pressed && arrangedRect_.Contains(x,y) &&
                ((showVerticalScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_) ||
                 (showHorizontalScrollBar_ && y >= arrangedRect_.y + arrangedRect_.height - scrollBarWidth_)))
                return LoadCursor(nullptr, IDC_HAND);
            return GetPointerCursor(pressed);
        }
        void OnPointerCancel() override {
            isDraggingVertical_ = false; isDraggingHorizontal_ = false;
            isResizingColumn_ = false; resizeColumnIndex_ = -1;
            pressActive_ = false; marqueeActive_ = false; OnMouseLeave();
        }

        UIElement* HitTest(float x, float y) override {
            if (!visible_) return nullptr;
            if (arrangedRect_.Contains(x, y)) {
                if (showVerticalScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_) return this;
                if (showHorizontalScrollBar_ && y >= arrangedRect_.y + arrangedRect_.height - scrollBarWidth_) return this;
                if (UIElement* content = HitTestCellContent(x, y)) return content;
                return this;
            }
            return nullptr;
        }

        void OnMouseEnter() override { MouseEnter.Fire(); }
        void OnMouseLeave() override {
            const int previousRow = hoveredRow_, previousCol = hoveredCol_;
            const bool previousVH = isVerticalHovered_, previousHH = isHorizontalHovered_;
            hoveredRow_ = -1;
            hoveredCol_ = -1;
            isVerticalHovered_ = false;
            isHorizontalHovered_ = false;
            SetCursor(LoadCursor(nullptr, IDC_ARROW));
            RequestHoverDamage(previousRow, previousCol);
            if (previousVH) RequestVerticalScrollDamage();
            if (previousHH) RequestHorizontalScrollDamage();
            MouseLeave.Fire();
        }
        void OnMouseMove(float x, float y) override {
            auto _rg = RenderGuard();
            if (isResizingColumn_) {
                float dx = x - resizeStartMouseX_;
                float newWidth = max(DefaultMinColumnWidth, resizeStartColumnWidth_ + dx);
                SetColumnWidth(resizeColumnIndex_, newWidth);
                return;
            }
            if (isDraggingVertical_) { HandleVerticalScrollDrag(y); return; }
            if (isDraggingHorizontal_) { HandleHorizontalScrollDrag(x); return; }
            if (pressActive_ && marqueeEnabled_ && selectionMode_ != SelectionMode::None && (GetKeyState(VK_LBUTTON) & 0x8000)) {
                float ho = headerVisible_ ? headerHeight_ : 0;
                float cx = LocalToContentX(x);
                float cy = y - arrangedRect_.y - ho + Snap(scrollOffsetY_);
                if (!marqueeActive_ && (fabs(cx - pressStartCX_) > 4.0f || fabs(cy - pressStartCY_) > 4.0f)) {
                    marqueeActive_ = true;
                    cellSel_.clear();
                    selectedRow_ = -1;
                    selectedCol_ = -1;
                    UpdateIndicatorTarget();
                }
                if (marqueeActive_) {
                    pendingEnsureVisibleRow_ = -1;
                    pendingEnsureVisibleColumn_ = -1;
                    marqueeCurCX_ = cx;
                    marqueeCurCY_ = cy;
                    if (y < arrangedRect_.y + ho + 10.0f) targetScrollOffsetY_ = clamp(targetScrollOffsetY_ - 14.0f, 0.0f, maxScrollY_);
                    else if (y > arrangedRect_.y + arrangedRect_.height - 10.0f) targetScrollOffsetY_ = clamp(targetScrollOffsetY_ + 14.0f, 0.0f, maxScrollY_);
                    ApplyMarqueeSelection();
                    RequestRepaint();
                    return;
                }
            }
            if (!arrangedRect_.Contains(x, y)) return;

            int prevRow = hoveredRow_, prevCol = hoveredCol_;
            bool prevVH = isVerticalHovered_, prevHH = isHorizontalHovered_;
            isVerticalHovered_ = (showVerticalScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_);
            isHorizontalHovered_ = (showHorizontalScrollBar_ && y >= arrangedRect_.y + arrangedRect_.height - scrollBarWidth_);

            if (headerVisible_ && y <= arrangedRect_.y + headerHeight_) {
                float relX = LocalToContentX(x);
                float colX = 0;
                bool nearBoundary = false;
                for (int col = 0; col < lastVisibleColumn_; ++col) {
                    float colWidth = GetEffectiveColumnWidth(col);
                    if (colWidth <= 0.0f) { colX += colWidth; continue; }
                    float boundaryX = colX + colWidth;
                    if (fabs(relX - boundaryX) <= DefaultColumnResizeHitWidth / 2.0f) {
                        nearBoundary = true;
                        break;
                    }
                    colX += colWidth;
                }
                if (nearBoundary) SetCursor(LoadCursor(nullptr, IDC_SIZEWE));
                else SetCursor(LoadCursor(nullptr, IDC_ARROW));
                hoveredRow_ = -1;
                hoveredCol_ = -1;
                RequestHoverDamage(prevRow, prevCol);
                if (isVerticalHovered_ != prevVH) RequestVerticalScrollDamage();
                if (isHorizontalHovered_ != prevHH) RequestHorizontalScrollDamage();
                return;
            }
            else {
                SetCursor(LoadCursor(nullptr, IDC_ARROW));
            }

            float relX = LocalToContentX(x);
            float relY = y - arrangedRect_.y - (headerVisible_ ? headerHeight_ : 0) + Snap(scrollOffsetY_);
            int vi = RowAtY(relY);
            int col = GetColumnIndexAtX(relX);
            if (vi >= 0 && vi < (int)view_.size() && col >= 0 && col < colCount_) {
                hoveredRow_ = view_[vi];   // 源行号
                hoveredCol_ = col;
            }
            else {
                hoveredRow_ = -1;
                hoveredCol_ = -1;
            }
            {
                auto it = cellTips_.find(CellKey(hoveredRow_, hoveredCol_));
                SetToolTip((hoveredRow_ >= 0 && it != cellTips_.end()) ? it->second : std::wstring());
            }
            if (hoveredRow_ != prevRow || hoveredCol_ != prevCol) {
                RequestHoverDamage(prevRow, prevCol);
                RequestHoverDamage(hoveredRow_, hoveredCol_);
            }
            if (isVerticalHovered_ != prevVH) RequestVerticalScrollDamage();
            if (isHorizontalHovered_ != prevHH) RequestHorizontalScrollDamage();
            MouseMove.Fire(x, y);
        }
        bool OnContextMenu(float x, float y) override {
            auto _rg = RenderGuard();
            lastContextRow_ = -1;
            lastContextCol_ = -1;
            if (arrangedRect_.Contains(x, y) && !(headerVisible_ && y <= arrangedRect_.y + headerHeight_)) {
                float relX = LocalToContentX(x);
                float relY = y - arrangedRect_.y - (headerVisible_ ? headerHeight_ : 0) + Snap(scrollOffsetY_);
                int vi = RowAtY(relY);
                int col = GetColumnIndexAtX(relX);
                if (vi >= 0 && vi < (int)view_.size() && col >= 0 && col < colCount_) {
                    lastContextRow_ = view_[vi];
                    lastContextCol_ = col;
                    CellRightClicked(lastContextRow_, col);
                }
            }
            return false;   // 继续弹默认右键菜单（若设了 SetContextMenu / 工厂）
        }

        void OnMouseDown(float x, float y) override {
            auto _rg = RenderGuard();
            if (!arrangedRect_.Contains(x, y)) return;

            if (headerVisible_ && y <= arrangedRect_.y + headerHeight_) {
                float relX = LocalToContentX(x);
                float colX = 0;
                for (int col = 0; col < lastVisibleColumn_; ++col) {
                    float colWidth = GetEffectiveColumnWidth(col);
                    if (colWidth <= 0.0f) { colX += colWidth; continue; }
                    float boundaryX = colX + colWidth;
                    if (fabs(relX - boundaryX) <= DefaultColumnResizeHitWidth / 2.0f) {
                        isResizingColumn_ = true;
                        resizeColumnIndex_ = col;
                        resizeStartMouseX_ = x;
                        resizeStartColumnWidth_ = GetColumnWidth(col);   // 用基准宽度：SetColumnWidth 存的也是基准值，否则首帧会跳掉第一列的“指示条+勾选框”预留
                        return;
                    }
                    colX += colWidth;
                }
                int hdrCol = GetColumnIndexAtX(relX);
                if (hdrCol >= 0 && hdrCol < colCount_) HeaderClicked(hdrCol);
                return;
            }

            if (showVerticalScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_) {
                float trackY = arrangedRect_.y + (headerVisible_ ? headerHeight_ : 0.0f);
                float trackHeight = arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0) - (headerVisible_ ? headerHeight_ : 0.0f);
                float thumbLength = max(scrollBarMinLength_, trackHeight * (trackHeight / (maxScrollY_ + trackHeight)));
                float thumbY = trackY + (trackHeight - thumbLength) * (Snap(scrollOffsetY_) / maxScrollY_);
                D2D1_RECT_F thumbRect = D2D1::RectF(arrangedRect_.x + arrangedRect_.width - scrollBarWidth_, thumbY,
                    arrangedRect_.x + arrangedRect_.width, thumbY + thumbLength);
                if (y >= thumbRect.top && y <= thumbRect.bottom) {
                    pendingEnsureVisibleRow_ = -1;
                    pendingEnsureVisibleColumn_ = -1;
                    isDraggingVertical_ = true;
                    dragStartMouseY_ = y;
                    dragStartScrollY_ = scrollOffsetY_;
                    return;
                }
                else {
                    pendingEnsureVisibleRow_ = -1;
                    pendingEnsureVisibleColumn_ = -1;
                    float ratio = (y - trackY - thumbLength / 2) / (trackHeight - thumbLength);
                    targetScrollOffsetY_ = clamp(ratio * maxScrollY_, 0.0f, maxScrollY_);
                    RequestRepaint();
                    return;
                }
            }

            if (showHorizontalScrollBar_ && y >= arrangedRect_.y + arrangedRect_.height - scrollBarWidth_) {
                float trackX = arrangedRect_.x;
                float trackWidth = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0);
                float thumbLength = max(scrollBarMinLength_, trackWidth * (trackWidth / (maxScrollX_ + trackWidth)));
                float thumbX = trackX + (trackWidth - thumbLength) * (Snap(scrollOffsetX_) / maxScrollX_);
                D2D1_RECT_F thumbRect = D2D1::RectF(thumbX, arrangedRect_.y + arrangedRect_.height - scrollBarWidth_,
                    thumbX + thumbLength, arrangedRect_.y + arrangedRect_.height);
                if (x >= thumbRect.left && x <= thumbRect.right) {
                    isDraggingHorizontal_ = true;
                    dragStartMouseX_ = x;
                    dragStartScrollX_ = scrollOffsetX_;
                    return;
                }
                else {
                    float ratio = (x - trackX - thumbLength / 2) / (trackWidth - thumbLength);
                    targetScrollOffsetX_ = clamp(ratio * maxScrollX_, 0.0f, maxScrollX_);
                    RequestRepaint();
                    return;
                }
            }

            float relX = LocalToContentX(x);
            float relY = y - arrangedRect_.y - (headerVisible_ ? headerHeight_ : 0) + Snap(scrollOffsetY_);
            int vi = RowAtY(relY);
            int col = GetColumnIndexAtX(relX);
            int row = (vi >= 0 && vi < (int)view_.size()) ? view_[vi] : -1;   // 源行号

            pressActive_ = true;
            marqueeActive_ = false;
            pressStartCX_ = relX;
            pressStartCY_ = relY;
            marqueeCurCX_ = relX;
            marqueeCurCY_ = relY;

            if (row >= 0 && col >= 0 && col < colCount_) {
                if (itemsCheckable_ && col == 0) {
                    float cbRelX = indicatorWidth_ + 8.0f;
                    if (relX >= cbRelX && relX <= cbRelX + 15.0f) {
                        pressActive_ = false;
                        SetRowChecked(row, !IsRowChecked(row));
                        return;
                    }
                }
                if (IsRowDisabled(row)) { pressActive_ = false; return; }
                DWORD now = GetTickCount();
                bool isDouble = (now - lastClickTick_ < GetDoubleClickTime() && lastClickRow_ == row && lastClickCol_ == col);
                lastClickTick_ = now;
                lastClickRow_ = row;
                lastClickCol_ = col;
                SetCurrentCell(row, col);
                CellClicked(row, col);
                if (isDouble) {
                    CellDoubleClicked(row, col);
                    if (HasDataEditTrigger(editTriggers_, DataEditTriggers::DoubleClick))
                        BeginEdit(row, col);
                }
            }
            MouseDown.Fire(x, y);
        }
        void OnMouseUp(float x, float y) override {
            if (marqueeActive_) { marqueeActive_ = false; pressActive_ = false; RequestRepaint(); return; }
            pressActive_ = false;
            if (isResizingColumn_) { isResizingColumn_ = false; resizeColumnIndex_ = -1; RequestRepaint(); return; }
            if (isDraggingVertical_) { isDraggingVertical_ = false; RequestRepaint(); return; }
            if (isDraggingHorizontal_) { isDraggingHorizontal_ = false; RequestRepaint(); return; }
            MouseUp.Fire(x, y);
        }
        bool OnMouseWheel(float deltaX, float deltaY) override {
            CancelEditForModelChange();
            if (deltaY != 0) {
                pendingEnsureVisibleRow_ = -1;
                pendingEnsureVisibleColumn_ = -1;
            }
            bool handled = false;
            if (deltaY != 0 && maxScrollY_ > 0) {
                targetScrollOffsetY_ = clamp(targetScrollOffsetY_ - deltaY * scrollWheelStep_, 0.0f, maxScrollY_);
                handled = true;
                RequestRepaint();
            }
            if (deltaX != 0 && maxScrollX_ > 0) {
                targetScrollOffsetX_ = clamp(targetScrollOffsetX_ - deltaX * scrollWheelStep_, 0.0f, maxScrollX_);
                handled = true;
                RequestRepaint();
            }
            return handled;
        }
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            auto _rg = RenderGuard();
            if (!edit_->IsEditing() && key == VK_F2 &&
                HasDataEditTrigger(editTriggers_, DataEditTriggers::F2) &&
                BeginEdit(GetCurrentRow(), GetCurrentColumn())) return;
            if (!edit_->IsEditing() && key == VK_RETURN &&
                HasDataEditTrigger(editTriggers_, DataEditTriggers::Enter) &&
                BeginEdit(GetCurrentRow(), GetCurrentColumn())) return;
            EnsureView();
            if (!IsFocusable() || view_.empty() || colCount_ == 0) return;
            int row = selectedRow_;
            int col = selectedCol_;
            if (selectionMode_ == SelectionMode::Row) col = 0;
            else if (selectionMode_ == SelectionMode::Column) row = 0;
            auto moveRow = [&](int dir) {   // 按可见序移动，跳过隐藏 + 禁用
                int vi = VisibleOfSource(row);
                if (vi < 0) vi = (dir > 0) ? -1 : (int)view_.size();
                for (int k = vi + dir; k >= 0 && k < (int)view_.size(); k += dir) {
                    int src = view_[k];
                    if (!IsRowDisabled(src)) { row = src; return; }
                }
                row = (dir > 0) ? view_.back() : view_.front();
            };
            switch (key) {
            case VK_UP: moveRow(-1); break;
            case VK_DOWN: moveRow(1); break;
            case VK_LEFT: col = max(0, col - 1); break;
            case VK_RIGHT: col = min(colCount_ - 1, col + 1); break;
            case VK_HOME: row = view_.front(); col = 0; break;
            case VK_END: row = view_.back(); col = colCount_ - 1; break;
            default: return;
            }
            SetCurrentCell(row, col);
            KeyDown.Fire(key, lParam);
        }
        void OnFocus() override { RequestRepaint(); Focused.Fire(); }
        void OnBlur() override { RequestRepaint(); Blurred.Fire(); }

        void UpdateAnimation(float deltaTime) override {
            if (fabs(targetScrollOffsetX_ - scrollOffsetX_) > 0.1f) {
                scrollOffsetX_ += (targetScrollOffsetX_ - scrollOffsetX_) * min(1.0f, scrollAnimationSpeed_ * deltaTime);
                if (fabs(targetScrollOffsetX_ - scrollOffsetX_) <= 0.1f) scrollOffsetX_ = targetScrollOffsetX_;
                RequestRepaint();
            }
            else scrollOffsetX_ = targetScrollOffsetX_;

            if (fabs(targetScrollOffsetY_ - scrollOffsetY_) > 0.1f) {
                scrollOffsetY_ += (targetScrollOffsetY_ - scrollOffsetY_) * min(1.0f, scrollAnimationSpeed_ * deltaTime);
                if (fabs(targetScrollOffsetY_ - scrollOffsetY_) <= 0.1f) scrollOffsetY_ = targetScrollOffsetY_;
                RequestRepaint();
            }
            else scrollOffsetY_ = targetScrollOffsetY_;

            const float lerpFactor = 1.0f - exp(-deltaTime * indicatorAnimSpeed_);
            indicatorY_ += (targetIndicatorY_ - indicatorY_) * lerpFactor;
            if (fabs(indicatorY_ - targetIndicatorY_) < 0.01f) indicatorY_ = targetIndicatorY_;
            if (fabs(indicatorY_ - targetIndicatorY_) > 0.01f) RequestRepaint();

            if (isVerticalHovered_ || isDraggingVertical_) {
                if (verticalScrollHoverProgress_ < 1.0f) {
                    verticalScrollHoverProgress_ += hoverAnimationSpeed_ * deltaTime;
                    if (verticalScrollHoverProgress_ > 1.0f) verticalScrollHoverProgress_ = 1.0f;
                    RequestVerticalScrollDamage();
                }
            }
            else {
                if (verticalScrollHoverProgress_ > 0.0f) {
                    verticalScrollHoverProgress_ -= hoverAnimationSpeed_ * deltaTime;
                    if (verticalScrollHoverProgress_ < 0.0f) verticalScrollHoverProgress_ = 0.0f;
                    RequestVerticalScrollDamage();
                }
            }
            if (isHorizontalHovered_ || isDraggingHorizontal_) {
                if (horizontalScrollHoverProgress_ < 1.0f) {
                    horizontalScrollHoverProgress_ += hoverAnimationSpeed_ * deltaTime;
                    if (horizontalScrollHoverProgress_ > 1.0f) horizontalScrollHoverProgress_ = 1.0f;
                    RequestHorizontalScrollDamage();
                }
            }
            else {
                if (horizontalScrollHoverProgress_ > 0.0f) {
                    horizontalScrollHoverProgress_ -= hoverAnimationSpeed_ * deltaTime;
                    if (horizontalScrollHoverProgress_ < 0.0f) horizontalScrollHoverProgress_ = 0.0f;
                    RequestHorizontalScrollDamage();
                }
            }
            ConvergeValue(indicatorY_, targetIndicatorY_, 0.1f);
            ConvergeValue(scrollOffsetX_, targetScrollOffsetX_, 0.1f);
            ConvergeValue(scrollOffsetY_, targetScrollOffsetY_, 0.1f);
            for (UIElement* child : childrenView_) if (child) child->TickAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            return fabs(targetScrollOffsetX_ - scrollOffsetX_) > 0.1f ||
                fabs(targetScrollOffsetY_ - scrollOffsetY_) > 0.1f ||
                fabs(indicatorY_ - targetIndicatorY_) > 0.01f ||
                (isVerticalHovered_ && verticalScrollHoverProgress_ < 1.0f) ||
                (!isVerticalHovered_ && verticalScrollHoverProgress_ > 0.0f) ||
                (isHorizontalHovered_ && horizontalScrollHoverProgress_ < 1.0f) ||
                (!isHorizontalHovered_ && horizontalScrollHoverProgress_ > 0.0f);
        }

        void ReleaseDeviceResources() override {
            bgBrush_.Reset();
            headerBgBrush_.Reset();
            textBrush_.Reset();
            headerTextBrush_.Reset();
            selectedBrush_.Reset();
            hoverBrush_.Reset();
            indicatorBrush_.Reset();
            gridLineBrush_.Reset();
            borderBrush_.Reset();
            scrollTrackBrush_.Reset();
            scrollThumbBrush_.Reset();
            alternateBrush_.Reset();
            marqueeFillBrush_.Reset();
            marqueeBorderBrush_.Reset();
            rowCheckBrush_.Reset();
            for (auto& kv : richCells_) if (kv.second) kv.second->ReleaseDeviceResourcesRecursive();
            for (auto& kv : cellContents_) if (kv.second) kv.second->ReleaseDeviceResourcesRecursive();
            for (auto& kv : cellContentCache_) if (kv.second) kv.second->ReleaseDeviceResourcesRecursive();
            for (auto& l : pool_) if (l) l->ReleaseDeviceResources();
            UIElement::ReleaseDeviceResources();
        }

    private:
        uint64_t AutoRowLayoutSignature() const {
            uint64_t s = 1469598103934665603ull;
            auto mix = [&](uint64_t v) { s = (s ^ v) * 1099511628211ull; };
            auto fb = [](float f) { uint32_t u; std::memcpy(&u, &f, sizeof(u)); return (uint64_t)u; };
            mix(fb(arrangedRect_.width));
            mix(fb(headerVisible_ ? headerHeight_ : 0.0f));
            mix((uint64_t)colCount_);
            for (int c = 0; c < colCount_; ++c) mix(fb(GetEffectiveColumnWidth(c)));
            return s;
        }
        void PrepareAutoProbeCell(int row, int col) {
            if (!autoSizeProbe_) autoSizeProbe_ = std::make_shared<Label>();
            Label& probe = *autoSizeProbe_;
            PrepareCellLabel(autoSizeProbe_, col);
            probe.ClearChildren();
            probe.SetImage(nullptr);
            probe.SetIcon(Icon::None);
            const long long key = CellKey(row, col);
            if (asyncCellFetcher_) {
                auto it = asyncCellCache_.find(key);
                if (it != asyncCellCache_.end()) ApplyViewLabel(probe, it->second);
                else {
                    ViewLabelData empty;
                    empty.text = asyncFailed_ ? asyncFailedText_ : asyncLoadingText_;
                    ApplyViewLabel(probe, empty);
                }
            }
            else if (cellLabelProvider_) {
                probe.SetTextFast(L"");
                cellLabelProvider_(row, col, probe);
            }
            else {
                probe.SetTextFast(GetItemText(row, col));
            }
        }
        float MeasureCellNaturalWidth(int row, int col) {
            const long long key = CellKey(row, col);
            float width = 0.0f;
            if (auto content = ResolveCellContent(row, col)) {
                content->Measure(Size(FLT_MAX, FLT_MAX));
                width = content->GetDesiredSize().width +
                    cellContentPadding_.left + cellContentPadding_.right;
            }
            else {
                auto rich = richCells_.find(key);
                if (rich != richCells_.end() && rich->second) {
                    PrepareCellLabel(rich->second, col);
                    rich->second->Measure(Size(FLT_MAX, FLT_MAX));
                    width = rich->second->GetDesiredSize().width;
                }
                else {
                    PrepareAutoProbeCell(row, col);
                    autoSizeProbe_->Measure(Size(FLT_MAX, FLT_MAX));
                    width = autoSizeProbe_->GetDesiredSize().width;
                }
            }
            return width + autoColumnPadding_.left + autoColumnPadding_.right;
        }
        float MeasureCachedCellNaturalWidth(int row, int col, bool& found) {
            found = false;
            const long long key = CellKey(row, col);
            std::shared_ptr<UIElement> content;
            if (auto it = cellContents_.find(key); it != cellContents_.end()) content = it->second;
            else if (auto it = cellContentCache_.find(key); it != cellContentCache_.end()) content = it->second;
            if (content) {
                found = true;
                content->Measure(Size(FLT_MAX, FLT_MAX));
                return content->GetDesiredSize().width +
                    cellContentPadding_.left + cellContentPadding_.right +
                    autoColumnPadding_.left + autoColumnPadding_.right;
            }
            if (auto rich = richCells_.find(key); rich != richCells_.end() && rich->second) {
                found = true;
                PrepareCellLabel(rich->second, col);
                rich->second->Measure(Size(FLT_MAX, FLT_MAX));
                return rich->second->GetDesiredSize().width +
                    autoColumnPadding_.left + autoColumnPadding_.right;
            }
            if (asyncCellFetcher_) {
                if (asyncCellCache_.find(key) == asyncCellCache_.end()) return 0.0f;
                found = true;
                PrepareAutoProbeCell(row, col);
                autoSizeProbe_->Measure(Size(FLT_MAX, FLT_MAX));
                return autoSizeProbe_->GetDesiredSize().width +
                    autoColumnPadding_.left + autoColumnPadding_.right;
            }
            if (!cellLabelProvider_) {
                found = true;
                PrepareAutoProbeCell(row, col);
                autoSizeProbe_->Measure(Size(FLT_MAX, FLT_MAX));
                return autoSizeProbe_->GetDesiredSize().width +
                    autoColumnPadding_.left + autoColumnPadding_.right;
            }
            return 0.0f;
        }
        float MeasureAutoRowHeight(int sourceRow) {
            float wanted = 0.0f;
            for (int col = 0; col < colCount_; ++col) {
                if (hiddenColumns_.count(col)) continue;
                const float colWidth = GetEffectiveColumnWidth(col);
                const float chrome = col == 0 ? indicatorWidth_ + (itemsCheckable_ ? 21.0f : 0.0f) : 0.0f;
                const long long key = CellKey(sourceRow, col);
                if (auto content = ResolveCellContent(sourceRow, col)) {
                    const float width = max(1.0f,
                        colWidth - 16.0f - chrome - cellContentPadding_.left - cellContentPadding_.right);
                    content->Measure(Size(width, FLT_MAX));
                    wanted = max(wanted, content->GetDesiredSize().height +
                        cellContentPadding_.top + cellContentPadding_.bottom);
                }
                else {
                    auto rich = richCells_.find(key);
                    if (rich != richCells_.end() && rich->second) {
                        const float width = max(1.0f, colWidth - 16.0f - chrome);
                        PrepareCellLabel(rich->second, col);
                        rich->second->Measure(Size(width, FLT_MAX));
                        wanted = max(wanted, rich->second->GetDesiredSize().height);
                    }
                    else {
                        PrepareAutoProbeCell(sourceRow, col);
                        const float width = max(1.0f, colWidth - 16.0f - chrome);
                        autoSizeProbe_->Measure(Size(width, FLT_MAX));
                        wanted = max(wanted, autoSizeProbe_->GetDesiredSize().height);
                    }
                }
            }
            if (wanted <= 0.25f) return autoRowHeightRange_.Clamp(rowHeight_);
            return autoRowHeightRange_.Clamp(wanted + autoRowHeightPadding_ * 2.0f);
        }
        void EnsureAutoMetrics() {
            if ((!autoRowHeight_ && !autoColumnWidth_) || autoMetricsRunning_) return;
            autoMetricsRunning_ = true;
            EnsureView();
            const float headerOffset = headerVisible_ ? headerHeight_ : 0.0f;
            const float viewportWidth = max(0.0f, arrangedRect_.width -
                (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f));
            const float viewportHeight = max(0.0f, arrangedRect_.height -
                (showHorizontalScrollBar_ ? scrollBarWidth_ : 0.0f));
            int firstRow = RowAtY(Snap(scrollOffsetY_));
            const float bottomY = Snap(scrollOffsetY_) + max(0.0f, viewportHeight - headerOffset);
            int lastRow = RowAtY(bottomY);
            if (firstRow < 0 && !view_.empty() && Snap(scrollOffsetY_) <= 0.01f) firstRow = 0;
            if (lastRow < 0 && firstRow >= 0) {
                lastRow = (!view_.empty() && bottomY >= TotalRowsHeight() - 0.01f)
                    ? (int)view_.size() - 1 : firstRow;
            }
            firstRow = clamp(firstRow, 0, max(0, (int)view_.size() - 1));
            lastRow = clamp(lastRow, firstRow, max(0, (int)view_.size() - 1));

            const int sampleCount = view_.empty() ? 0 :
                (autoColumnWidthSampleRows_ == 0
                    ? (int)view_.size()
                    : min((int)view_.size(), autoColumnWidthSampleRows_));
            bool sampleChanged = (int)autoColumnSampleKeys_.size() != sampleCount;
            if (!sampleChanged) {
                for (int i = 0; i < sampleCount; ++i) {
                    if (autoColumnSampleKeys_[(size_t)i] != view_[(size_t)i]) {
                        sampleChanged = true;
                        break;
                    }
                }
            }
            if (autoColumnWidth_ && colCount_ > 0 && viewportWidth > 0.0f &&
                (autoColumnDirty_ || sampleChanged)) {
                autoColumnSampleKeys_.resize((size_t)sampleCount);
                for (int i = 0; i < sampleCount; ++i)
                    autoColumnSampleKeys_[(size_t)i] = view_[(size_t)i];
                std::vector<float> widths((size_t)colCount_, DefaultMinColumnWidth);
                for (int col = 0; col < colCount_; ++col) {
                    if (columnWidthOverrides_.count(col)) {
                        widths[(size_t)col] = columnWidths_[(size_t)col];
                        continue;
                    }
                    float wanted = 0.0f;
                    if (col < (int)headers_.size() && !headers_[(size_t)col].empty()) {
                        wanted = viewcore::MeasureTextBounds(
                            headers_[(size_t)col], GetEffectiveFontSpec()).width +
                            autoColumnPadding_.left + autoColumnPadding_.right;
                    }
                    for (int i = 0; i < sampleCount; ++i)
                        wanted = max(wanted, MeasureCellNaturalWidth(view_[(size_t)i], col));
                    widths[(size_t)col] = autoColumnWidthRange_.Clamp(
                        max(DefaultMinColumnWidth, wanted));
                }
                bool changed = autoColumnWidths_ != widths;
                autoColumnWidths_ = std::move(widths);
                if (changed) {
                    autoRowMeasureSignature_ = 0;
                    InvalidateCellPool();
                    childrenDirty_ = true;
                    lastChildrenSig_ = ~0ull;
                }
                if (cellContentProvider_) {
                    // Width probes may create provider content for offscreen
                    // sample rows. Force the ownership pass to run so only the
                    // visible projection survives this frame.
                    childrenDirty_ = true;
                    lastChildrenSig_ = ~0ull;
                }
                autoColumnDirty_ = false;
                autoColumnRefreshCached_ = false;
            }
            else if (autoColumnWidth_ && autoColumnRefreshCached_ && colCount_ > 0 && viewportWidth > 0.0f) {
                // Live content resizing: re-measure only already-owned visible
                // sample controls. Never invoke a provider just because a
                // selection/layout pass happened.
                std::vector<float> widths = autoColumnWidths_.empty()
                    ? std::vector<float>((size_t)colCount_, DefaultMinColumnWidth)
                    : autoColumnWidths_;
                widths.resize((size_t)colCount_, DefaultMinColumnWidth);
                bool changed = false;
                for (int col = 0; col < colCount_; ++col) {
                    if (columnWidthOverrides_.count(col)) continue;
                    float wanted = GetColumnWidth(col);
                    for (int source : autoColumnSampleKeys_) {
                        bool found = false;
                        const float natural = MeasureCachedCellNaturalWidth(source, col, found);
                        if (found) wanted = max(wanted, natural);
                    }
                    const float clamped = autoColumnWidthRange_.Clamp(
                        max(DefaultMinColumnWidth, wanted));
                    if (fabs(clamped - widths[(size_t)col]) > 0.01f) {
                        widths[(size_t)col] = clamped;
                        changed = true;
                    }
                }
                if (changed) {
                    autoColumnWidths_ = std::move(widths);
                    autoRowMeasureSignature_ = 0;
                    InvalidateCellPool();
                    childrenDirty_ = true;
                    lastChildrenSig_ = ~0ull;
                }
                autoColumnRefreshCached_ = false;
            }

            if (autoRowHeight_ || autoColumnWidth_) MeasureColumns();
            if (autoRowHeight_) {
                const uint64_t signature = AutoRowLayoutSignature();
                if (signature != autoRowMeasureSignature_) {
                    autoRowMeasureSignature_ = signature;
                    firstRow = RowAtY(Snap(scrollOffsetY_));
                    lastRow = RowAtY(bottomY);
                    if (firstRow < 0 && !view_.empty() && Snap(scrollOffsetY_) <= 0.01f) firstRow = 0;
                    if (lastRow < 0 && firstRow >= 0) {
                        lastRow = (!view_.empty() && bottomY >= TotalRowsHeight() - 0.01f)
                            ? (int)view_.size() - 1 : firstRow;
                    }
                    firstRow = clamp(firstRow, 0, max(0, (int)view_.size() - 1));
                    lastRow = clamp(lastRow, firstRow, max(0, (int)view_.size() - 1));
                }
                if (!view_.empty() && firstRow <= lastRow) {
                    EnsureView();
                    const int anchorVi = RowAtY(Snap(scrollOffsetY_));
                    const int anchorSource = (anchorVi >= 0 && anchorVi < (int)view_.size())
                        ? view_[(size_t)anchorVi] : -1;
                    const float anchorTop = anchorVi >= 0 ? RowTop(anchorVi) : 0.0f;
                    bool rowChanged = false;
                    for (int vi = firstRow; vi <= lastRow; ++vi) {
                        const int source = view_[(size_t)vi];
                        if (rowHeights_.count(source)) continue;
                        const float measured = MeasureAutoRowHeight(source);
                        auto old = autoRowHeights_.find(source);
                        if (old == autoRowHeights_.end() || fabs(old->second - measured) > 0.01f) {
                            autoRowHeights_[source] = measured;
                            rowMetrics_.SetExtent(vi, measured);
                            rowChanged = true;
                        }
                    }
                    if (rowChanged && anchorSource >= 0) {
                        const int avi = VisibleOfSource(anchorSource);
                        if (avi >= 0) {
                            const float delta = RowTop(avi) - anchorTop;
                            if (fabs(delta) > 0.001f) {
                                scrollOffsetY_ += delta;
                                targetScrollOffsetY_ += delta;
                            }
                        }
                    }
                }
            }
            autoMetricsRunning_ = false;
        }
        void CancelEditForModelChange() {
            if (edit_ && edit_->IsEditing() && !edit_->IsFinishing()) edit_->Cancel(false);
        }
        bool ComputeEditAnchorRect(int row, int col, Rect& bounds, Rect& clip) const {
            const int vi = VisibleOfSource(row);
            if (vi < 0 || col < 0 || col >= colCount_) return false;
            const float headerOffset = headerVisible_ ? headerHeight_ : 0.0f;
            float colX = ContentToLocalX(0.0f);
            for (int c = 0; c < col; ++c) colX += GetEffectiveColumnWidth(c);
            const float colWidth = GetEffectiveColumnWidth(col);
            const float rowY = arrangedRect_.y + headerOffset + RowTop(vi) - Snap(scrollOffsetY_);
            const float viewportWidth = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f);
            const float viewportHeight = arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0.0f);
            bounds = Rect(colX, rowY, max(0.0f, colWidth), max(0.0f, RowHeightAt(vi)));
            clip = Rect(arrangedRect_.x, arrangedRect_.y + headerOffset,
                max(0.0f, viewportWidth), max(0.0f, viewportHeight - headerOffset));
            return bounds.width > 0.5f && bounds.height > 0.5f;
        }
        void AppendEditFlyoutAnchor() {
            if (!edit_ || !edit_->IsEditing()) return;
            Rect bounds, clip;
            const DataEditRequest& request = edit_->Request();
            if (!ComputeEditAnchorRect(request.row, request.column, bounds, clip)) return;
            if (edit_->ArrangeAnchor(bounds, clip))
                if (UIElement* anchor = edit_->Anchor()) childrenView_.push_back(anchor);
        }

        std::shared_ptr<DataEditController> edit_;
        DataEditorSpec editSpec_;
        std::unordered_map<int, DataEditorSpec> columnEditSpecs_;
        DataEditTriggers editTriggers_ = DataEditTriggers::Default;
        int lastContextRow_ = -1, lastContextCol_ = -1;   // 最近一次右键所在行/列（OnContextMenu 记录）
        void SetCurrentCellInternal(int row, int col, bool reveal) {
            auto previousRows = CurrentSelectedRows();
            if (row < -1 || row >= rowCount_ || col < -1 || col >= colCount_) return;
            if (selectionMode_ == SelectionMode::None) return;
            if (row == -1 || col == -1) {
                row = -1;
                col = -1;
            } else if (selectionMode_ == SelectionMode::Row) {
                col = 0;
            } else if (selectionMode_ == SelectionMode::Column) {
                row = 0;
            }
            if (selectedRow_ != row || selectedCol_ != col) {
                selectedRow_ = row;
                const bool hadCells = !cellSel_.empty();
                selectedCol_ = col;
                cellSel_.clear();
                SelectionChanged(row, col);
                CurrentCellChanged(row, col);
                if (hadCells) SelectionChangedCells({});
                if (reveal) EnsureVisible(row, col);
                UpdateIndicatorTarget();
                InvalidateLayout();
                RequestRepaint();
            }
            SyncCheckedRowsWithSelection(previousRows);
        }
        float BaseColumnWidth(int col) const {
            if (col < 0 || col >= (int)columnWidths_.size()) return DefaultMinColumnWidth;
            if (hiddenColumns_.count(col)) return 0.0f;
            float w = GetColumnWidth(col);
            // 第一列左侧要容纳“选中指示条 + 勾选框”（即单元格文字右移的那段），不补回来会把文字挤窄
            if (col == 0) { w += indicatorWidth_; if (itemsCheckable_) w += 21.0f; }
            return w;
        }

        // Keep hit testing, cell layout, edit anchors and painting on one metric.
        // Scrollbars must be calculated from the unstretched width.
        float MeasureColumns() {
            lastVisibleColumn_ = -1;
            float width = 0.0f;
            for (int c = 0; c < colCount_; ++c) {
                const float w = BaseColumnWidth(c);
                if (w > 0.0f) {
                    lastVisibleColumn_ = c;
                    lastColumnLeft_ = width;
                }
                width += w;
            }
            return width;
        }
        float GetEffectiveColumnWidth(int col) const {
            const float width = BaseColumnWidth(col);
            if (!stretchLastColumn_ || col != lastVisibleColumn_ || width <= 0.0f) return width;
            const float viewport = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f);
            return max(width, viewport - lastColumnLeft_);
        }
        bool stretchLastColumn_ = true;
        int lastVisibleColumn_ = -1;
        float lastColumnLeft_ = 0.0f;

        bool IsCellSelected(int row, int col) const { return cellSel_.count(CellKey(row, col)) > 0; }

        // ---------- 每行高度 ----------
        // ---------- 可见行视图 + 可见序行度量 ----------
        static void RefreshContentDescendants(UIElement* root) {
            if (!root) return;
            root->RefreshChildren();
            for (UIElement* child : root->GetChildren()) RefreshContentDescendants(child);
        }
        static UIElement* HitInteractiveDescendant(UIElement* root, float x, float y) {
            if (!root || !root->IsVisible() || !root->IsEffectivelyEnabled()) return nullptr;
            root->RefreshChildren();
            const auto& children = root->GetChildren();
            for (auto it = children.rbegin(); it != children.rend(); ++it) {
                if (UIElement* hit = HitInteractiveDescendant(*it, x, y)) return hit;
            }
            UIElement* self = root->HitTest(x, y);
            return self && root->IsPointerInteractive() ? self : nullptr;
        }
        long long CellOfContent(const UIElement* content) const {
            if (!content) return -1;
            for (const auto& kv : cellContents_) if (kv.second.get() == content) return kv.first;
            for (const auto& kv : cellContentCache_) if (kv.second.get() == content) return kv.first;
            return -1;
        }
        void DetachProviderCellContents() {
            childrenView_.clear();
            childrenDirty_ = true;
            decltype(cellContentCache_) detached;
            detached.swap(cellContentCache_);
            for (auto& kv : detached) if (kv.second) kv.second->SetParent(nullptr);
        }
        void DetachAllCellContents() {
            decltype(cellContents_) detached;
            detached.swap(cellContents_);
            DetachProviderCellContents();
            for (auto& kv : detached) if (kv.second) kv.second->SetParent(nullptr);
        }
        std::shared_ptr<UIElement> ResolveCellContent(int row, int col) {
            if (row < 0 || row >= rowCount_ || col < 0 || col >= colCount_) return nullptr;
            const long long key = CellKey(row, col);
            if (auto it = cellContents_.find(key); it != cellContents_.end()) return it->second;
            if (auto it = cellContentCache_.find(key); it != cellContentCache_.end()) return it->second;
            if (!cellContentProvider_) return nullptr;
            std::shared_ptr<UIElement> content;
            try { content = cellContentProvider_(row, col); } catch (...) { content.reset(); }
            if (!content) return nullptr;
            const long long owner = CellOfContent(content.get());
            if (owner >= 0 && owner != key) return nullptr;
            if (content->GetParent() && content->GetParent() != this) return nullptr;
            content->SetParent(this);
            cellContentCache_[key] = content;
            return content;
        }
        UIElement* HitTestCellContent(float x, float y) {
            if (!arrangedRect_.Contains(x, y)) return nullptr;
            if (headerVisible_ && y <= arrangedRect_.y + headerHeight_) return nullptr;
            if (showVerticalScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_) return nullptr;
            if (showHorizontalScrollBar_ && y >= arrangedRect_.y + arrangedRect_.height - scrollBarWidth_) return nullptr;
            float relX = LocalToContentX(x);
            float relY = y - arrangedRect_.y - (headerVisible_ ? headerHeight_ : 0.0f) + Snap(scrollOffsetY_);
            int vi = RowAtY(relY);
            int col = GetColumnIndexAtX(relX);
            if (vi < 0 || vi >= (int)view_.size() || col < 0 || col >= colCount_) return nullptr;
            int row = view_[(size_t)vi];
            if (disabledRows_.count(row)) return nullptr;
            auto content = ResolveCellContent(row, col);
            return content ? HitInteractiveDescendant(content.get(), x, y) : nullptr;
        }
        void SyncContentHover() {
            Window* w = GetWindow();
            UIElement* hovered = w ? w->GetHoveredElement() : nullptr;
            if (!hovered) return;
            for (UIElement* p = hovered; p; p = p->GetParent()) {
                if (p->GetParent() != this) continue;
                long long key = CellOfContent(p);
                if (key >= 0) {
                    int row = CellKeyRow(key), col = CellKeyCol(key);
                    if (hoveredRow_ != row || hoveredCol_ != col) {
                        hoveredRow_ = row; hoveredCol_ = col;
                        RequestRepaint();
                    }
                }
                return;
            }
        }

        void EnsureView() const {
            if (!viewDirty_ && !metricsDirty_) return;
            if (viewDirty_) {
                viewDirty_ = false;
                int n = rowCount_;
                view_.clear(); view_.reserve((size_t)n);
                for (int i = 0; i < n; ++i) {
                    if (hiddenRows_.count(i)) continue;
                    if (rowFilter_ && !rowFilter_(i)) continue;
                    view_.push_back(i);
                }
                if (rowSortActive_ && rowViewCmp_) {
                    bool asc = rowSortAsc_;
                    std::stable_sort(view_.begin(), view_.end(), [&](int a, int b) { return asc ? rowViewCmp_(a, b) : rowViewCmp_(b, a); });
                }
                srcToView_.assign((size_t)n, -1);
                for (int vi = 0; vi < (int)view_.size(); ++vi) srcToView_[(size_t)view_[vi]] = vi;
            }
            metricsDirty_ = false;
            std::vector<float> extents;
            extents.reserve(view_.size());
            for (int vi = 0; vi < (int)view_.size(); ++vi) {
                extents.push_back(max(1.0f, GetRowHeightAt(view_[(size_t)vi])));
            }
            rowMetrics_.ResetExtents(extents, max(1.0f, rowHeight_));
            viewVersion_++;
        }
        void RebuildRowMetrics() { metricsDirty_ = true; EnsureView(); }
        Rect HoverDamageBounds(int sourceRow, int column) const {
            if (sourceRow < 0 || column < 0 || selectionMode_ == SelectionMode::None)
                return Rect();
            const int visibleIndex = VisibleOfSource(sourceRow);
            if (visibleIndex < 0 || column >= colCount_) return Rect();
            const float headerOffset = headerVisible_ ? headerHeight_ : 0.0f;
            const float viewportWidth =
                arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f);
            const float viewportHeight =
                arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0.0f);
            const float clipLeft = arrangedRect_.x;
            const float clipTop = arrangedRect_.y + headerOffset;
            const float clipRight = arrangedRect_.x + max(0.0f, viewportWidth);
            const float clipBottom = arrangedRect_.y + max(0.0f, viewportHeight);
            if (clipRight <= clipLeft || clipBottom <= clipTop) return Rect();

            float x0 = clipLeft, x1 = clipRight, y0 = clipTop, y1 = clipBottom;
            if (selectionMode_ != SelectionMode::Column) {
                const float rowTop = arrangedRect_.y + headerOffset +
                    RowTop(visibleIndex) - Snap(scrollOffsetY_);
                y0 = max(clipTop, rowTop);
                y1 = min(clipBottom, rowTop + RowHeightAt(visibleIndex));
            }
            if (selectionMode_ != SelectionMode::Row) {
                float colX = ContentToLocalX(0.0f);
                for (int c = 0; c < column; ++c) colX += GetEffectiveColumnWidth(c);
                x0 = max(clipLeft, colX);
                x1 = min(clipRight, colX + GetEffectiveColumnWidth(column));
            }
            if (x1 <= x0 || y1 <= y0) return Rect();
            return Rect(x0, y0, x1 - x0, y1 - y0);
        }
        void RequestHoverDamage(int sourceRow, int column) {
            const Rect r = HoverDamageBounds(sourceRow, column);
            if (r.width > 0.0f && r.height > 0.0f) RequestRepaint(r);
        }
        void RequestVerticalScrollDamage() {
            if (!showVerticalScrollBar_ || scrollBarWidth_ <= 0.0f) return;
            RequestRepaint(Rect(arrangedRect_.x + arrangedRect_.width - scrollBarWidth_ - 4.0f,
                arrangedRect_.y, scrollBarWidth_ + 4.0f, arrangedRect_.height));
        }
        void RequestHorizontalScrollDamage() {
            if (!showHorizontalScrollBar_ || scrollBarWidth_ <= 0.0f) return;
            RequestRepaint(Rect(arrangedRect_.x,
                arrangedRect_.y + arrangedRect_.height - scrollBarWidth_ - 4.0f,
                arrangedRect_.width, scrollBarWidth_ + 4.0f));
        }
        float RowTop(int vi) const {
            EnsureView();
            return rowMetrics_.Top(vi);
        }
        float RowHeightAt(int vi) const {
            EnsureView();
            return vi >= 0 && vi < (int)view_.size()
                ? rowMetrics_.ExtentAt(vi) : rowHeight_;
        }
        float TotalRowsHeight() const { EnsureView(); return rowMetrics_.Total(); }
        int RowAtY(float relY) const {
            EnsureView();
            return rowMetrics_.RowAt(relY);
        }
        void ApplyMarqueeSelection() {
            float x0 = min(pressStartCX_, marqueeCurCX_), x1 = max(pressStartCX_, marqueeCurCX_);
            float y0 = min(pressStartCY_, marqueeCurCY_), y1 = max(pressStartCY_, marqueeCurCY_);
            const bool hadCurrent = selectedRow_ >= 0 || selectedCol_ >= 0;
            selectedRow_ = selectedCol_ = -1;
            EnsureView();
            cellSel_.clear();
            std::vector<int> hitRows, hitCols;   // hitRows = 源行号
            for (int vi = 0; vi < (int)view_.size(); ++vi) {
                float top = RowTop(vi), bottom = RowTop(vi + 1);
                if (!(bottom < y0 || top > y1)) hitRows.push_back(view_[vi]);
            }
            float colX = 0;
            for (int col = 0; col < colCount_; ++col) {
                float w = GetEffectiveColumnWidth(col);
                if (w > 0.0f && !(colX + w < x0 || colX > x1)) hitCols.push_back(col);
                colX += w;
            }
            if (selectionMode_ == SelectionMode::Row) {
                for (int r : hitRows) for (int c = 0; c < colCount_; ++c) cellSel_.insert(CellKey(r, c));
            }
            else if (selectionMode_ == SelectionMode::Column) {
                for (int c : hitCols) for (int r = 0; r < rowCount_; ++r) cellSel_.insert(CellKey(r, c));
            }
            else {
                for (int r : hitRows) for (int c : hitCols) cellSel_.insert(CellKey(r, c));
            }
            if (marqueeCheckSync_ && itemsCheckable_) {
                for (int r = 0; r < rowCount_; ++r) {
                    bool now = false;
                    for (int c = 0; c < colCount_; ++c) if (cellSel_.count(CellKey(r, c))) { now = true; break; }
                    bool was = checkedRows_.count(r) > 0;
                    if (now != was) { if (now) checkedRows_.insert(r); else checkedRows_.erase(r); ItemCheckStateChanged(r, now); }
                }
            }
            SelectionChangedCells(GetSelectedCells());
            if (hadCurrent) SelectionChanged(-1, -1);
        }

        int GetColumnIndexAtX(float relX) const {
            float x = 0;
            for (int i = 0; i < colCount_; ++i) {
                float w = GetEffectiveColumnWidth(i);
                if (relX >= x && relX < x + w) return i;
                x += w;
            }
            return -1;
        }

        void OnRowInserted(int index) {
            std::unordered_set<int> nd;
            for (int r : disabledRows_) nd.insert(r >= index ? r + 1 : r);
            disabledRows_ = std::move(nd);
            std::unordered_set<int> nhr;
            for (int r : hiddenRows_) nhr.insert(r >= index ? r + 1 : r);
            hiddenRows_ = std::move(nhr);
            std::unordered_map<int, float> nh;
            for (auto& kv : rowHeights_) nh[kv.first >= index ? kv.first + 1 : kv.first] = kv.second;
            rowHeights_ = std::move(nh);
            std::unordered_map<int, float> nah;
            for (auto& kv : autoRowHeights_) nah[kv.first >= index ? kv.first + 1 : kv.first] = kv.second;
            autoRowHeights_ = std::move(nah);
            std::unordered_map<long long, D2D1_COLOR_F> nc;
            for (auto& kv : cellTextColors_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (r >= index) r++; nc[CellKey(r, c)] = kv.second; }
            cellTextColors_ = std::move(nc);
            std::unordered_map<long long, std::wstring> nt;
            for (auto& kv : cellTips_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (r >= index) r++; nt[CellKey(r, c)] = kv.second; }
            cellTips_ = std::move(nt);
            // Fixed and provider-created cell content, plus async cell data, are
            // keyed by (source row, column). They must follow the same source-row
            // mapping as text and metadata or an inserted/removed row would show
            // another row's control.
            {
                std::unordered_map<long long, std::shared_ptr<UIElement>> moved;
                moved.reserve(cellContents_.size());
                for (auto& kv : cellContents_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    moved[CellKey(r >= index ? r + 1 : r, c)] = kv.second;
                }
                cellContents_ = std::move(moved);
            }
            {
                std::unordered_map<long long, std::shared_ptr<UIElement>> moved;
                moved.reserve(cellContentCache_.size());
                for (auto& kv : cellContentCache_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    moved[CellKey(r >= index ? r + 1 : r, c)] = kv.second;
                }
                cellContentCache_ = std::move(moved);
            }
            {
                std::unordered_map<long long, ViewLabelData> moved;
                moved.reserve(asyncCellCache_.size());
                for (auto& kv : asyncCellCache_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    moved[CellKey(r >= index ? r + 1 : r, c)] = std::move(kv.second);
                }
                asyncCellCache_ = std::move(moved);
            }
        }
        void OnRowRemoved(int index) {
            std::unordered_set<int> nd;
            for (int r : disabledRows_) { if (r == index) continue; nd.insert(r > index ? r - 1 : r); }
            disabledRows_ = std::move(nd);
            std::unordered_set<int> nhr;
            for (int r : hiddenRows_) { if (r == index) continue; nhr.insert(r > index ? r - 1 : r); }
            hiddenRows_ = std::move(nhr);
            std::unordered_map<int, float> nh;
            for (auto& kv : rowHeights_) { if (kv.first == index) continue; nh[kv.first > index ? kv.first - 1 : kv.first] = kv.second; }
            rowHeights_ = std::move(nh);
            std::unordered_map<int, float> nah;
            for (auto& kv : autoRowHeights_) { if (kv.first == index) continue; nah[kv.first > index ? kv.first - 1 : kv.first] = kv.second; }
            autoRowHeights_ = std::move(nah);
            std::unordered_map<long long, D2D1_COLOR_F> nc;
            for (auto& kv : cellTextColors_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (r == index) continue; if (r > index) r--; nc[CellKey(r, c)] = kv.second; }
            cellTextColors_ = std::move(nc);
            std::unordered_map<long long, std::wstring> nt;
            for (auto& kv : cellTips_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (r == index) continue; if (r > index) r--; nt[CellKey(r, c)] = kv.second; }
            cellTips_ = std::move(nt);
            {
                std::unordered_map<long long, std::shared_ptr<UIElement>> moved;
                moved.reserve(cellContents_.size());
                for (auto& kv : cellContents_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    if (r == index) { if (kv.second) kv.second->SetParent(nullptr); continue; }
                    moved[CellKey(r > index ? r - 1 : r, c)] = kv.second;
                }
                cellContents_ = std::move(moved);
            }
            {
                std::unordered_map<long long, std::shared_ptr<UIElement>> moved;
                moved.reserve(cellContentCache_.size());
                for (auto& kv : cellContentCache_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    if (r == index) { if (kv.second) kv.second->SetParent(nullptr); continue; }
                    moved[CellKey(r > index ? r - 1 : r, c)] = kv.second;
                }
                cellContentCache_ = std::move(moved);
            }
            {
                std::unordered_map<long long, ViewLabelData> moved;
                moved.reserve(asyncCellCache_.size());
                for (auto& kv : asyncCellCache_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    if (r == index) continue;
                    moved[CellKey(r > index ? r - 1 : r, c)] = std::move(kv.second);
                }
                asyncCellCache_ = std::move(moved);
            }
        }
        void OnColumnInserted(int index) {
            { std::unordered_set<int> nhc; for (int c : hiddenColumns_) nhc.insert(c >= index ? c + 1 : c); hiddenColumns_ = std::move(nhc); }
            { std::unordered_map<int, TextHAlign> na; for (auto& kv : columnAlign_) na[kv.first >= index ? kv.first + 1 : kv.first] = kv.second; columnAlign_ = std::move(na); }
            { std::unordered_set<int> no; for (int c : columnWidthOverrides_) no.insert(c >= index ? c + 1 : c); columnWidthOverrides_ = std::move(no); }
            { std::unordered_map<int, std::function<bool(const std::wstring&, const std::wstring&)>> ncmp; for (auto& kv : columnComparators_) ncmp[kv.first >= index ? kv.first + 1 : kv.first] = kv.second; columnComparators_ = std::move(ncmp); }
            std::unordered_map<long long, D2D1_COLOR_F> nc;
            for (auto& kv : cellTextColors_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (c >= index) c++; nc[CellKey(r, c)] = kv.second; }
            cellTextColors_ = std::move(nc);
            std::unordered_map<long long, std::wstring> nt;
            for (auto& kv : cellTips_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (c >= index) c++; nt[CellKey(r, c)] = kv.second; }
            cellTips_ = std::move(nt);
            {
                std::unordered_map<long long, std::shared_ptr<UIElement>> moved;
                moved.reserve(cellContents_.size());
                for (auto& kv : cellContents_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    moved[CellKey(r, c >= index ? c + 1 : c)] = kv.second;
                }
                cellContents_ = std::move(moved);
            }
            {
                std::unordered_map<long long, std::shared_ptr<UIElement>> moved;
                moved.reserve(cellContentCache_.size());
                for (auto& kv : cellContentCache_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    moved[CellKey(r, c >= index ? c + 1 : c)] = kv.second;
                }
                cellContentCache_ = std::move(moved);
            }
            {
                std::unordered_map<long long, ViewLabelData> moved;
                moved.reserve(asyncCellCache_.size());
                for (auto& kv : asyncCellCache_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    moved[CellKey(r, c >= index ? c + 1 : c)] = std::move(kv.second);
                }
                asyncCellCache_ = std::move(moved);
            }
            autoColumnWidths_.clear();
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
        }
        void OnColumnRemoved(int index) {
            { std::unordered_set<int> nhc; for (int c : hiddenColumns_) { if (c == index) continue; nhc.insert(c > index ? c - 1 : c); } hiddenColumns_ = std::move(nhc); }
            { std::unordered_map<int, TextHAlign> na; for (auto& kv : columnAlign_) { if (kv.first == index) continue; na[kv.first > index ? kv.first - 1 : kv.first] = kv.second; } columnAlign_ = std::move(na); }
            { std::unordered_set<int> no; for (int c : columnWidthOverrides_) { if (c == index) continue; no.insert(c > index ? c - 1 : c); } columnWidthOverrides_ = std::move(no); }
            { std::unordered_map<int, std::function<bool(const std::wstring&, const std::wstring&)>> ncmp; for (auto& kv : columnComparators_) { if (kv.first == index) continue; ncmp[kv.first > index ? kv.first - 1 : kv.first] = kv.second; } columnComparators_ = std::move(ncmp); }
            std::unordered_map<long long, D2D1_COLOR_F> nc;
            for (auto& kv : cellTextColors_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (c == index) continue; if (c > index) c--; nc[CellKey(r, c)] = kv.second; }
            cellTextColors_ = std::move(nc);
            std::unordered_map<long long, std::wstring> nt;
            for (auto& kv : cellTips_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (c == index) continue; if (c > index) c--; nt[CellKey(r, c)] = kv.second; }
            cellTips_ = std::move(nt);
            {
                std::unordered_map<long long, std::shared_ptr<UIElement>> moved;
                moved.reserve(cellContents_.size());
                for (auto& kv : cellContents_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    if (c == index) { if (kv.second) kv.second->SetParent(nullptr); continue; }
                    moved[CellKey(r, c > index ? c - 1 : c)] = kv.second;
                }
                cellContents_ = std::move(moved);
            }
            {
                std::unordered_map<long long, std::shared_ptr<UIElement>> moved;
                moved.reserve(cellContentCache_.size());
                for (auto& kv : cellContentCache_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    if (c == index) { if (kv.second) kv.second->SetParent(nullptr); continue; }
                    moved[CellKey(r, c > index ? c - 1 : c)] = kv.second;
                }
                cellContentCache_ = std::move(moved);
            }
            {
                std::unordered_map<long long, ViewLabelData> moved;
                moved.reserve(asyncCellCache_.size());
                for (auto& kv : asyncCellCache_) {
                    int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first);
                    if (c == index) continue;
                    moved[CellKey(r, c > index ? c - 1 : c)] = std::move(kv.second);
                }
                asyncCellCache_ = std::move(moved);
            }
            autoColumnWidths_.clear();
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
        }

        void UpdateScrollInfo() {
            EnsureAutoMetrics();
            RebuildRowMetrics();
            const float totalContentWidth = MeasureColumns();
            const float totalContentHeight = (headerVisible_ ? headerHeight_ : 0.0f) + TotalRowsHeight();

            float availWidth = arrangedRect_.width;
            float availHeight = arrangedRect_.height;

            showVerticalScrollBar_ = totalContentHeight > availHeight;
            showHorizontalScrollBar_ = totalContentWidth > availWidth;

            float viewportWidth = availWidth - (showVerticalScrollBar_ ? scrollBarWidth_ : 0);
            float viewportHeight = availHeight - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);

            if (!showHorizontalScrollBar_ && totalContentWidth > viewportWidth) {
                showHorizontalScrollBar_ = true;
                viewportHeight = availHeight - scrollBarWidth_;
            }
            if (!showVerticalScrollBar_ && totalContentHeight > viewportHeight) {
                showVerticalScrollBar_ = true;
                viewportWidth = availWidth - scrollBarWidth_;
            }

            scrollViewport_.x.SetMetrics(viewportWidth, totalContentWidth);
            scrollViewport_.y.SetMetrics(viewportHeight, totalContentHeight);
            if (pendingEnsureVisibleRow_ >= 0 && pendingEnsureVisibleColumn_ >= 0)
                ApplyEnsureVisibleTarget(pendingEnsureVisibleRow_, pendingEnsureVisibleColumn_);
        }

        int pendingEnsureVisibleRow_ = -1;
        int pendingEnsureVisibleColumn_ = -1;
        void ApplyEnsureVisibleTarget(int row, int col) {
            int vi = VisibleOfSource(row);
            if (vi < 0) return;
            const float header = headerVisible_ ? headerHeight_ : 0.0f;
            const float viewportWidth = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f);
            const float viewportHeight = arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0.0f);
            float rowTop = RowTop(vi);
            float rowBottom = header + RowTop(vi + 1);
            if (rowTop < scrollOffsetY_) {
                targetScrollOffsetY_ = rowTop;
            }
            else if (rowBottom > scrollOffsetY_ + viewportHeight) {
                targetScrollOffsetY_ = rowBottom - viewportHeight;
            }
            targetScrollOffsetY_ = clamp(targetScrollOffsetY_, 0.0f, maxScrollY_);

            float colX = 0;
            for (int i = 0; i < col; ++i) colX += GetEffectiveColumnWidth(i);
            float colWidth = GetEffectiveColumnWidth(col);
            if (colX < scrollOffsetX_) {
                targetScrollOffsetX_ = colX;
            }
            else if (colX + colWidth > scrollOffsetX_ + viewportWidth) {
                targetScrollOffsetX_ = colX + colWidth - viewportWidth;
            }
            targetScrollOffsetX_ = clamp(targetScrollOffsetX_, 0.0f, maxScrollX_);
        }
        void EnsureVisible(int row, int col) {
            if (row < 0 || col < 0) return;
            pendingEnsureVisibleRow_ = row;
            pendingEnsureVisibleColumn_ = col;
            ApplyEnsureVisibleTarget(row, col);
        }

        void HandleVerticalScrollDrag(float mouseY) {
            pendingEnsureVisibleRow_ = -1;
            pendingEnsureVisibleColumn_ = -1;
            float trackY = arrangedRect_.y + (headerVisible_ ? headerHeight_ : 0.0f);
            float trackHeight = arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0) - (headerVisible_ ? headerHeight_ : 0.0f);
            float thumbLength = max(scrollBarMinLength_, trackHeight * (trackHeight / (maxScrollY_ + trackHeight)));
            if (trackHeight > thumbLength) {
                float ratio = (mouseY - dragStartMouseY_) / (trackHeight - thumbLength);
                targetScrollOffsetY_ = clamp(dragStartScrollY_ + ratio * maxScrollY_, 0.0f, maxScrollY_);
                RequestRepaint();
            }
        }

        void HandleHorizontalScrollDrag(float mouseX) {
            float trackX = arrangedRect_.x;
            float trackWidth = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0);
            float thumbLength = max(scrollBarMinLength_, trackWidth * (trackWidth / (maxScrollX_ + trackWidth)));
            if (trackWidth > thumbLength) {
                float ratio = (mouseX - dragStartMouseX_) / (trackWidth - thumbLength);
                targetScrollOffsetX_ = clamp(dragStartScrollX_ + ratio * maxScrollX_, 0.0f, maxScrollX_);
                RequestRepaint();
            }
        }

        void DrawHeader(ID2D1RenderTarget* rt, float viewportWidth) {
            StyleSnapshot headerDefaults;
            headerDefaults.values[StyleTokens::HeaderBackgroundFill] =
                StyleFill::Solid(Color::FromD2D(headerBackgroundColor_));
            headerDefaults.values[StyleTokens::TextColor] =
                Color::FromD2D(headerTextColor_);
            headerDefaults.values[StyleTokens::GridLineColor] =
                Color::FromD2D(gridLineColor_);
            headerDefaults.values[StyleTokens::CornerRadius] = StyleCorners(0.0f);
            headerDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot headerStyle = ResolveElementStyle(
                this, L"header", GetStyleState(), headerDefaults);
            const Rect headerBounds(
                arrangedRect_.x, arrangedRect_.y,
                arrangedRect_.width, headerHeight_);
            PaintStyleFill(rt, headerBounds,
                headerStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(0.0f)),
                headerStyle.GetFill(StyleTokens::HeaderBackgroundFill,
                    StyleFill::Solid(Color::FromD2D(headerBackgroundColor_))),
                headerStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            const Color effectiveHeaderText = headerStyle.GetColor(
                StyleTokens::TextColor, Color::FromD2D(headerTextColor_));

            IDWriteTextFormat* fmt = GetFontFormat();
            FontSpec spec = GetEffectiveFontSpec();

            float colX = ContentToLocalX(0.0f);
            for (int col = 0; col < colCount_; ++col) {
                float colWidth = GetEffectiveColumnWidth(col);
                if (colWidth <= 0.0f) { colX += colWidth; continue; }
                if (colX + colWidth >= arrangedRect_.x && colX <= arrangedRect_.x + viewportWidth) {
                    std::wstring headerText = (col < (int)headers_.size()) ? headers_[col] : L"";
                    if (!headerText.empty()) {
                        D2D1_RECT_F textRect = D2D1::RectF(colX + 8, arrangedRect_.y,
                            colX + colWidth - 8, arrangedRect_.y + headerHeight_);
                        DrawTextWithEllipsis(rt, headerText, textRect, effectiveHeaderText.ToD2D(), spec, headerTextBrush_, fmt);
                    }
                    if (!gridLineBrush_) rt->CreateSolidColorBrush(gridLineColor_, gridLineBrush_.GetAddressOf());
                    else gridLineBrush_->SetColor(gridLineColor_);
                    if (gridLineBrush_) {
                        rt->DrawLine(D2D1::Point2F(colX, arrangedRect_.y),
                            D2D1::Point2F(colX, arrangedRect_.y + headerHeight_), gridLineBrush_.Get(), 1.0f);
                    }
                    if (showSortIndicator_ && col == sortColumn_) {
                        if (!sortIndicatorBrush_) rt->CreateSolidColorBrush(sortIndicatorColor_, sortIndicatorBrush_.GetAddressOf());
                        else sortIndicatorBrush_->SetColor(sortIndicatorColor_);
                        if (sortIndicatorBrush_ && fmt) {
                            std::wstring arrow = sortAscending_ ? L"\u25B2" : L"\u25BC";
                            D2D1_RECT_F ar = D2D1::RectF(colX + colWidth - 16, arrangedRect_.y,
                                colX + colWidth - 2, arrangedRect_.y + headerHeight_);
                            rt->DrawText(arrow.c_str(), (UINT32)arrow.length(), fmt, ar, sortIndicatorBrush_.Get());
                        }
                    }
                }
                colX += colWidth;
            }
            if (!gridLineBrush_) rt->CreateSolidColorBrush(gridLineColor_, gridLineBrush_.GetAddressOf());
            else gridLineBrush_->SetColor(gridLineColor_);
            if (gridLineBrush_) {
                rt->DrawLine(D2D1::Point2F(arrangedRect_.x, arrangedRect_.y + headerHeight_),
                    D2D1::Point2F(arrangedRect_.x + arrangedRect_.width, arrangedRect_.y + headerHeight_),
                    gridLineBrush_.Get(), 1.0f);
            }
        }

        void DrawVerticalScrollBar(ID2D1RenderTarget* rt, float viewportHeight) {
            if (maxScrollY_ <= 0.0f) return;   // 无滚动量，避免除零
            float baseTrackWidth = scrollBarWidth_;
            float trackWidth = baseTrackWidth * (1.0f + 0.25f * verticalScrollHoverProgress_);
            float trackX = arrangedRect_.x + arrangedRect_.width - trackWidth;
            float headerOff = headerVisible_ ? headerHeight_ : 0.0f;
            float trackY = arrangedRect_.y + headerOff;   // 从表头下方开始，不与表头重叠
            float trackHeight = viewportHeight - headerOff;

            if (!scrollTrackBrush_) rt->CreateSolidColorBrush(scrollTrackColor_, scrollTrackBrush_.GetAddressOf());
            else scrollTrackBrush_->SetColor(scrollTrackColor_);
            if (scrollTrackBrush_)
                rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(trackX, trackY, trackX + trackWidth, trackY + trackHeight),
                    trackWidth / 2, trackWidth / 2), scrollTrackBrush_.Get());

            float thumbLength = max(scrollBarMinLength_, trackHeight * (trackHeight / (maxScrollY_ + trackHeight)));
            float thumbPos = trackY + (trackHeight - thumbLength) * (Snap(scrollOffsetY_) / maxScrollY_);
            float thumbWidth = trackWidth - 2.0f;
            if (thumbWidth < 2.0f) thumbWidth = 2.0f;
            float thumbX = trackX + (trackWidth - thumbWidth) / 2.0f;

            D2D1_COLOR_F thumbCol = scrollThumbColor_;
            if (verticalScrollHoverProgress_ > 0.01f) {
                thumbCol = D2D1::ColorF(
                    scrollThumbColor_.r + (scrollHoverThumbColor_.r - scrollThumbColor_.r) * verticalScrollHoverProgress_,
                    scrollThumbColor_.g + (scrollHoverThumbColor_.g - scrollThumbColor_.g) * verticalScrollHoverProgress_,
                    scrollThumbColor_.b + (scrollHoverThumbColor_.b - scrollThumbColor_.b) * verticalScrollHoverProgress_,
                    scrollThumbColor_.a + (scrollHoverThumbColor_.a - scrollThumbColor_.a) * verticalScrollHoverProgress_);
            }
            if (!scrollThumbBrush_) rt->CreateSolidColorBrush(thumbCol, scrollThumbBrush_.GetAddressOf());
            else scrollThumbBrush_->SetColor(thumbCol);
            if (scrollThumbBrush_)
                rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(thumbX, thumbPos, thumbX + thumbWidth, thumbPos + thumbLength),
                    thumbWidth / 2, thumbWidth / 2), scrollThumbBrush_.Get());
        }

        void DrawHorizontalScrollBar(ID2D1RenderTarget* rt, float viewportWidth) {
            if (maxScrollX_ <= 0.0f) return;   // 无滚动量，避免除零
            float baseTrackHeight = scrollBarWidth_;
            float trackHeight = baseTrackHeight * (1.0f + 0.25f * horizontalScrollHoverProgress_);
            float trackY = arrangedRect_.y + arrangedRect_.height - trackHeight;
            float trackX = arrangedRect_.x;
            float trackWidth = viewportWidth;

            if (!scrollTrackBrush_) rt->CreateSolidColorBrush(scrollTrackColor_, scrollTrackBrush_.GetAddressOf());
            else scrollTrackBrush_->SetColor(scrollTrackColor_);
            if (scrollTrackBrush_)
                rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(trackX, trackY, trackX + trackWidth, trackY + trackHeight),
                    trackHeight / 2, trackHeight / 2), scrollTrackBrush_.Get());

            float thumbLength = max(scrollBarMinLength_, trackWidth * (trackWidth / (maxScrollX_ + trackWidth)));
            float thumbPos = trackX + (trackWidth - thumbLength) * (Snap(scrollOffsetX_) / maxScrollX_);
            float thumbHeight = trackHeight - 2.0f;
            if (thumbHeight < 2.0f) thumbHeight = 2.0f;
            float thumbY = trackY + (trackHeight - thumbHeight) / 2.0f;

            D2D1_COLOR_F thumbCol = scrollThumbColor_;
            if (horizontalScrollHoverProgress_ > 0.01f) {
                thumbCol = D2D1::ColorF(
                    scrollThumbColor_.r + (scrollHoverThumbColor_.r - scrollThumbColor_.r) * horizontalScrollHoverProgress_,
                    scrollThumbColor_.g + (scrollHoverThumbColor_.g - scrollThumbColor_.g) * horizontalScrollHoverProgress_,
                    scrollThumbColor_.b + (scrollHoverThumbColor_.b - scrollThumbColor_.b) * horizontalScrollHoverProgress_,
                    scrollThumbColor_.a + (scrollHoverThumbColor_.a - scrollThumbColor_.a) * horizontalScrollHoverProgress_);
            }
            if (!scrollThumbBrush_) rt->CreateSolidColorBrush(thumbCol, scrollThumbBrush_.GetAddressOf());
            else scrollThumbBrush_->SetColor(thumbCol);
            if (scrollThumbBrush_)
                rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(thumbPos, thumbY, thumbPos + thumbLength, thumbY + thumbHeight),
                    thumbHeight / 2, thumbHeight / 2), scrollThumbBrush_.Get());
        }

        void UpdateIndicatorTarget() {
            int vi = (selectedRow_ >= 0) ? VisibleOfSource(selectedRow_) : -1;
            if (vi >= 0) targetIndicatorY_ = RowTop(vi);
            if (indicatorY_ < 0.0f) indicatorY_ = targetIndicatorY_;
        }

        int rowCount_, colCount_;
        int updateDepth_ = 0;
        std::unordered_set<int> disabledRows_;
        std::unordered_set<int> hiddenColumns_;
        std::unordered_map<int, TextHAlign> columnAlign_;
        std::unordered_map<int, float> rowHeights_;
        std::unordered_map<int, float> autoRowHeights_;
        mutable viewcore::RowMetrics rowMetrics_;
        bool autoRowHeight_;
        viewcore::SizeRange autoRowHeightRange_;
        float autoRowHeightPadding_ = 2.0f;
        uint64_t autoRowMeasureSignature_ = 0;
        bool autoMetricsRunning_ = false;
        mutable bool metricsDirty_ = true;
        std::unordered_map<long long, D2D1_COLOR_F> cellTextColors_;
        std::unordered_map<long long, std::wstring> cellTips_;
        std::unordered_map<int, std::function<bool(const std::wstring&, const std::wstring&)>> columnComparators_;
        int sortColumn_ = -1;
        bool sortAscending_ = true;
        bool showSortIndicator_ = false;
        D2D1_COLOR_F sortIndicatorColor_ = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
        ComPtr<ID2D1SolidColorBrush> sortIndicatorBrush_;
        // ---- 池化/视图（源行号 = 唯一行标识；列即列号）----
        std::vector<std::vector<std::wstring>> cellText_;                 // 源：每格文本
        std::unordered_map<long long, std::shared_ptr<Label>> richCells_; // 富项格（稀疏）：key=CellKey(row,col)
        std::unordered_map<long long, std::shared_ptr<UIElement>> cellContents_;
        std::unordered_map<long long, std::shared_ptr<UIElement>> cellContentCache_;
        CellContentProvider cellContentProvider_;
        Thickness cellContentPadding_{ 4.0f };
        Connection contentHoverConnection_;
        CellLabelProvider cellLabelProvider_;
        Label::RichTextClip richClip_ = Label::RichTextClip::Clip;
        std::unordered_map<long long, std::wstring> virtualCellText_;
        AsyncCellFetcher asyncCellFetcher_;
        std::unordered_map<long long, ViewLabelData> asyncCellCache_;
        viewcore::FetchFlow<AsyncCellBatch> asyncCellFlow_;
        std::shared_ptr<std::atomic<bool>> asyncCellAlive_ = std::make_shared<std::atomic<bool>>(true);
        bool asyncCellLoading_ = false;
        bool asyncFailed_ = false;
        std::wstring asyncLoadError_;
        std::wstring asyncLoadingText_ = L"...";
        std::wstring asyncFailedText_ = L"!";
        std::vector<viewcore::SourceRange> asyncCellWanted_;
        std::vector<viewcore::SourceRange> asyncCellPending_;
        size_t asyncCellRangeIndex_ = 0;
        mutable std::vector<int> view_;               // 可见行序：view_[vi]=源行号
        mutable std::vector<int> srcToView_;
        mutable bool viewDirty_ = true;
        mutable int viewVersion_ = 0;
        std::unordered_set<int> hiddenRows_;
        std::function<bool(int)> rowFilter_;
        std::function<bool(int,int)> rowViewCmp_;
        bool rowSortActive_ = false, rowSortAsc_ = true;
        mutable std::vector<std::shared_ptr<Label>> pool_;   // 可见(行×列) 单元格池
        mutable std::vector<long long> poolCell_;            // 槽 → CellKey(源行,列)
        std::vector<std::wstring> headers_;
        std::vector<float> columnWidths_;
        bool autoColumnWidth_;
        viewcore::SizeRange autoColumnWidthRange_;
        Thickness autoColumnPadding_;
        int autoColumnWidthSampleRows_;
        std::vector<int> autoColumnSampleKeys_;
        std::vector<float> autoColumnWidths_;
        std::unordered_set<int> columnWidthOverrides_;
        bool autoColumnDirty_ = true;
        bool autoColumnRefreshCached_ = false;
        std::shared_ptr<Label> autoSizeProbe_;
        int selectedRow_, selectedCol_;
        int hoveredRow_, hoveredCol_;
        viewcore::ScrollViewport scrollViewport_;
        float& scrollOffsetX_ = scrollViewport_.x.offset;
        float& targetScrollOffsetX_ = scrollViewport_.x.target;
        float& maxScrollX_ = scrollViewport_.x.maxOffset;
        float& scrollOffsetY_ = scrollViewport_.y.offset;
        float& targetScrollOffsetY_ = scrollViewport_.y.target;
        float& maxScrollY_ = scrollViewport_.y.maxOffset;
        bool showVerticalScrollBar_, showHorizontalScrollBar_;
        bool isDraggingVertical_, isDraggingHorizontal_;
        float dragStartMouseX_, dragStartMouseY_;
        float dragStartScrollX_, dragStartScrollY_;
        bool isResizingColumn_;
        int resizeColumnIndex_;
        float resizeStartMouseX_, resizeStartColumnWidth_;
        float headerHeight_, rowHeight_;
        float indicatorWidth_;
        float indicatorHeightRatio_;
        D2D1_COLOR_F indicatorColor_;
        float indicatorAnimSpeed_;
        float indicatorY_, targetIndicatorY_;
        float scrollBarWidth_, scrollBarMinLength_;
        float scrollWheelStep_, scrollAnimationSpeed_, hoverAnimationSpeed_;
        D2D1_COLOR_F backgroundColor_, headerBackgroundColor_;
        D2D1_COLOR_F textColor_, headerTextColor_;
        D2D1_COLOR_F selectedColor_, hoverColor_, gridLineColor_, borderColor_;
        D2D1_COLOR_F scrollTrackColor_, scrollThumbColor_, scrollHoverThumbColor_;
        SelectionMode selectionMode_;
        float verticalScrollHoverProgress_, horizontalScrollHoverProgress_;
        bool isVerticalHovered_, isHorizontalHovered_;
        // ---- 扩展状态 ----
        bool headerVisible_ = true;
        bool showGrid_ = true;
        bool alternatingRowColors_ = false;
        D2D1_COLOR_F alternateRowColor_ = D2D1::ColorF(0.97f, 0.97f, 0.97f, 1.0f);
        DWORD lastClickTick_ = 0;
        int lastClickRow_ = -1;
        int lastClickCol_ = -1;
        ComPtr<ID2D1SolidColorBrush> alternateBrush_;
        std::unordered_set<long long> cellSel_;
        bool itemsCheckable_ = false;
        std::unordered_set<int> checkedRows_;
        D2D1_COLOR_F checkBoxColor_ = CheckBox::DefaultBoxColor;
        D2D1_COLOR_F checkMarkColor_ = CheckBox::DefaultCheckColor;
        ComPtr<ID2D1SolidColorBrush> rowCheckBrush_;
        bool pressActive_ = false;
        bool marqueeActive_ = false;
        bool marqueeEnabled_ = true;
        bool marqueeCheckSync_ = false;
        float pressStartCX_ = 0, pressStartCY_ = 0, marqueeCurCX_ = 0, marqueeCurCY_ = 0;
        ComPtr<ID2D1SolidColorBrush> marqueeFillBrush_, marqueeBorderBrush_;
        // 移除 textFormat_，改用 FontManager
        ComPtr<ID2D1SolidColorBrush> bgBrush_;
        ComPtr<ID2D1SolidColorBrush> headerBgBrush_;
        ComPtr<ID2D1SolidColorBrush> textBrush_;
        ComPtr<ID2D1SolidColorBrush> headerTextBrush_;
        ComPtr<ID2D1SolidColorBrush> selectedBrush_;
        ComPtr<ID2D1SolidColorBrush> hoverBrush_;
        ComPtr<ID2D1SolidColorBrush> indicatorBrush_;
        ComPtr<ID2D1SolidColorBrush> gridLineBrush_;
        ComPtr<ID2D1SolidColorBrush> borderBrush_;
        ComPtr<ID2D1SolidColorBrush> scrollTrackBrush_;
        ComPtr<ID2D1SolidColorBrush> scrollThumbBrush_;
    };

} // namespace ZufyUI
