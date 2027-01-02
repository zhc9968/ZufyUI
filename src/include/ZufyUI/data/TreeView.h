#pragma once
#include "ZufyUI/data/TableView.h"

namespace ZufyUI {

    // ==================== 树视图 TreeView（多列表格形式） ====================
    struct TreeNode {
        // 勾选状态（三态，参考 Qt::CheckState）
        enum class CheckState { Unchecked, PartiallyChecked, Checked };

        std::vector<std::shared_ptr<Label>> columns;        // Label 化：每列一个真 Label（文本/图标/内嵌控件由它自己画）
        std::weak_ptr<TreeNode> parent;                     // weak 断环（避免 shared_ptr 循环）；用时 .lock()
        std::vector<std::shared_ptr<TreeNode>> children;
        bool expanded = false;
        int depth = 0;
        void* userData = nullptr;

        // ---- 扩展字段 ----
        std::wstring icon;                                  // 第一列前置图标（一个字符或 emoji，可空）
        bool hasChildren = false;
        bool hasChildrenHinted = false;
        bool checkable = false;                             // 是否显示勾选框
        CheckState checkState = CheckState::Unchecked;      // 勾选状态（支持三态）
        bool selected = false;                              // 多选模式下的选中标记
        bool enabled = true;                                // 是否可用（置灰显示）
        std::wstring tooltip;                               // 悬停提示（可选，供上层使用）
        Color bgColor = Color(0, 0, 0, 0);                  // 行背景色（a=0 表示不填充；调试器用于新增/删除高亮）

        static std::vector<std::shared_ptr<Label>> MakeColumns(const std::vector<std::wstring>& cols) {
            std::vector<std::shared_ptr<Label>> v;
            v.reserve(cols.size());
            for (auto& s : cols) v.push_back(std::make_shared<Label>(s));
            return v;
        }
        TreeNode(const std::wstring& text) : columns(MakeColumns({ text })) {}
        TreeNode(const std::vector<std::wstring>& cols) : columns(MakeColumns(cols)) {}
    };

    struct AsyncTreeNodeData {
        std::vector<std::wstring> columns;
        void* userData = nullptr;
        bool hasChildren = false;
    };

    using AsyncTreeChildrenFetcher = std::function<std::vector<AsyncTreeNodeData>(
        void* parentUserData, AsyncCancelToken)>;

    class TreeView : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Tree; }
        std::wstring_view GetStyleControlType() const override { return L"TreeView"; }
        StyleState GetStyleState() const override {
            // Node hover is a row-local visual, not a whole-tree root state.
            return static_cast<StyleState>(
                static_cast<uint32_t>(UIElement::GetStyleState()) &
                ~static_cast<uint32_t>(StyleState::Hover));
        }
    private:
        struct RowPlacement {
            std::shared_ptr<TreeNode> node;
            float top = 0.0f;
            float height = 0.0f;
            float clipTop = -FLT_MAX;
            float clipBottom = FLT_MAX;
        };
        struct ExpandAnimEntry {
            std::weak_ptr<TreeNode> node;
            float progress = 0.0f;
        };
        enum class IndicatorMotion { Snap, Vertical, Horizontal };
    public:
        // 默认样式
        inline static float DefaultRowHeight = 24.0f;
        inline static float DefaultIndent = 16.0f;
        inline static float DefaultHeaderHeight = 24.0f;
        inline static float DefaultMinColumnWidth = 40.0f;
        inline static D2D1_COLOR_F DefaultBackgroundColor = D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultHeaderBackgroundColor = D2D1::ColorF(0.93f, 0.93f, 0.93f, 1.0f);
        inline static D2D1_COLOR_F DefaultTextColor = D2D1::ColorF(0.0f, 0.0f, 0.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultHeaderTextColor = D2D1::ColorF(0.0f, 0.0f, 0.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultSelectedColor = D2D1::ColorF(0.7f, 0.85f, 1.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultHoverColor = D2D1::ColorF(0.9f, 0.9f, 0.9f, 1.0f);
        inline static D2D1_COLOR_F DefaultIndicatorColor = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
        inline static D2D1_COLOR_F DefaultBorderColor = D2D1::ColorF(0.6f, 0.6f, 0.6f, 1.0f);
        inline static D2D1_COLOR_F DefaultGridLineColor = D2D1::ColorF(0.8f, 0.8f, 0.8f, 1.0f);
        inline static D2D1_COLOR_F DefaultScrollTrackColor = D2D1::ColorF(0.9f, 0.9f, 0.9f, 0.8f);
        inline static D2D1_COLOR_F DefaultScrollThumbColor = D2D1::ColorF(0.5f, 0.5f, 0.5f, 0.9f);
        inline static D2D1_COLOR_F DefaultScrollHoverThumbColor = D2D1::ColorF(0.3f, 0.3f, 0.3f, 1.0f);
        // 供主题钩子调用（TreeView 此前缺这三个静态 setter → 主题切换后"新建"的树仍是硬编码浅色）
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
        static void SetDefaultScrollBarColors(Color track, Color thumb, Color hoverThumb) {
            DefaultScrollTrackColor = track.ToD2D();
            DefaultScrollThumbColor = thumb.ToD2D();
            DefaultScrollHoverThumbColor = hoverThumb.ToD2D();
        }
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
        inline static float DefaultExpandAnimationDuration = 0.18f;
        static constexpr float kNodeCheckBoxSize = 15.0f;   // 单元格勾选框边长（Draw 与命中区共用）
        static constexpr float kNodeBaseIndent = 12.0f;     // 首列文字基准内缩

        ZSignal<std::shared_ptr<TreeNode>> SelectionChanged;   // 选中节点变化
        ZSignal<std::shared_ptr<TreeNode>> NodeClicked;        // 节点点击
        ZSignal<std::shared_ptr<TreeNode>, bool> ExpandChanged; // 展开/折叠变化
        ZSignal<std::shared_ptr<TreeNode>> NodeChildrenLoaded;
        ZSignal<std::shared_ptr<TreeNode>, std::exception_ptr> NodeChildrenFailed;
        ZSignal<std::exception_ptr> AsyncLoadFailed;
        // ---- 扩展信号 ----
        ZSignal<std::shared_ptr<TreeNode>> ItemDoubleClicked;  // 双击节点
        ZSignal<std::shared_ptr<TreeNode>, bool> ItemRightClicked; // 右键节点（bool 为在首列上）
        ZSignal<int> HeaderClicked;                            // 点击表头（列索引）
        ZSignal<std::vector<std::shared_ptr<TreeNode>>> SelectionChangedMulti; // 多选集合变化
        ZSignal<std::shared_ptr<TreeNode>, TreeNode::CheckState> ItemCheckStateChanged; // 勾选变化
        ZSignal<DataEditRequest> EditStarted;
        ZSignal<DataEditRequest, std::wstring> EditCommitted;
        ZSignal<DataEditRequest> EditCanceled;
        ZSignal<DataEditRequest, std::wstring> EditValidationFailed;

        // 坐标换算辅助（X，不含表头）
        float ContentToLocalX(float cx) const { return arrangedRect_.x - Snap(scrollOffsetX_) + cx; }
        float LocalToContentX(float lx) const { return lx - arrangedRect_.x + Snap(scrollOffsetX_); }

        // 选择模式（参考 Qt::SelectionMode）
        enum class SelectionMode { Single, Extended, Multi };

        TreeView()
            : showVerticalScrollBar_(false), showHorizontalScrollBar_(false),
            isDraggingVertical_(false), isDraggingHorizontal_(false),
            dragStartMouseX_(0.0f), dragStartMouseY_(0.0f),
            dragStartScrollX_(0.0f), dragStartScrollY_(0.0f),
            isResizingColumn_(false), resizeColumnIndex_(-1),
            resizeStartMouseX_(0.0f), resizeStartColumnWidth_(0.0f),
            selectedNode_(nullptr), hoveredNode_(nullptr),
            indicatorY_(0.0f), targetIndicatorY_(0.0f),
            indicatorX_(0.0f), targetIndicatorX_(0.0f),
            rowHeight_(DefaultRowHeight),
            autoRowHeight_(false),
            autoRowHeightRange_{ DefaultAutoRowHeightMin, DefaultAutoRowHeightMax },
            autoColumnWidth_(false),
            autoColumnWidthRange_{ DefaultMinColumnWidth, DefaultAutoColumnWidthMax },
            autoColumnPadding_{ 8.0f, 2.0f, 8.0f, 2.0f },
            autoColumnWidthSampleRows_(DefaultAutoColumnWidthSampleRows),
            indent_(DefaultIndent),
            headerHeight_(DefaultHeaderHeight),
            headerVisible_(true),
            columnCount_(1),
            indicatorWidth_(DefaultIndicatorWidth),
            indicatorHeightRatio_(DefaultIndicatorHeightRatio),
            indicatorColor_(DefaultIndicatorColor),
            indicatorAnimSpeed_(DefaultIndicatorAnimSpeed),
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
            verticalScrollHoverProgress_(0.0f),
            horizontalScrollHoverProgress_(0.0f),
            isVerticalHovered_(false),
            isHorizontalHovered_(false),
            edit_(std::make_shared<DataEditController>()) {
            width_ = DefaultWidth;
            height_ = DefaultHeight;
            columnWidths_.push_back(DefaultMinColumnWidth);
            headerLabels_.push_back(detail::DataEditText(L"Name", L"名称"));

            indicatorY_ = -1.0f;
            indicatorX_ = -1.0f;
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
        ~TreeView() override {
            if (edit_) edit_->Detach();
            if (asyncNodeAlive_) asyncNodeAlive_->store(false);
            CancelAsyncNodeChildLoads(true);
            DetachAllNodeContents();
            contentHoverConnection_.disconnect();
            asyncNodeLabelFlow_.Cancel();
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
        bool BeginEdit(std::shared_ptr<TreeNode> node, int col = 0) {
            if (!edit_->CanEdit() || !node || col < 0 || col >= columnCount_ || !node->enabled)
                return false;
            Rect bounds, clip;
            if (!ComputeEditAnchorRect(node, col, bounds, clip)) return false;
            std::wstring initial = node->columns.size() > (size_t)col && node->columns[(size_t)col]
                ? node->columns[(size_t)col]->GetText() : std::wstring();
            DataEditRequest request;
            request.kind = DataEditRequest::Kind::TreeNode;
            request.row = GetVisibleIndex(node);
            request.column = col;
            request.node = node;
            request.text = std::move(initial);
            request.columnTitle = col < (int)headerLabels_.size() ? headerLabels_[(size_t)col] : std::wstring();
            request.bounds = bounds;
            request.view = this;
            auto it = columnEditSpecs_.find(col);
            const DataEditorSpec& spec = it != columnEditSpecs_.end() ? it->second : editSpec_;
            return edit_->Begin(this, std::move(request), spec);
        }

        // 与绘制读取串行：输入/数据变更不得与 RefreshChildren/Draw 并发改节点状态
        std::unique_lock<std::recursive_mutex> RenderGuard() {
            Window* w = GetWindow();
            return w ? w->LockRender() : std::unique_lock<std::recursive_mutex>();
        }

        // ---------- 列设置 ----------
        void SetColumnCount(int count) {
            CancelEditForModelChange();
            count = max(1, count);
            columnCount_ = count;
            childrenView_.clear();
            childrenDirty_ = true;
            ++columnLayoutVersion_;
            asyncNodeLabelCache_.clear();
            if (asyncNodeLabelFlow_) asyncNodeLabelFlow_.Cancel();
            asyncNodeLoading_ = false;
            asyncNodeLabelFailed_ = false;
            asyncNodeLabelError_.clear();
            nodeLabelApplied_.clear();
            // Content maps are keyed by (node, column). Removing columns must
            // detach and discard cells that no longer exist, otherwise restoring
            // the column count would resurrect stale controls in the wrong slot.
            for (auto& entry : nodeContents_) {
                for (auto it = entry.second.begin(); it != entry.second.end(); ) {
                    if (it->first >= count) {
                        if (it->second) it->second->SetParent(nullptr);
                        it = entry.second.erase(it);
                    } else {
                        ++it;
                    }
                }
            }
            for (auto it = nodeContents_.begin(); it != nodeContents_.end(); )
                it = it->second.empty() ? nodeContents_.erase(it) : std::next(it);
            for (auto& entry : nodeContentCache_) {
                for (auto it = entry.second.begin(); it != entry.second.end(); ) {
                    if (it->first >= count) {
                        if (it->second) it->second->SetParent(nullptr);
                        it = entry.second.erase(it);
                    } else {
                        ++it;
                    }
                }
            }
            for (auto it = nodeContentCache_.begin(); it != nodeContentCache_.end(); )
                it = it->second.empty() ? nodeContentCache_.erase(it) : std::next(it);
            columnWidths_.assign(count, DefaultMinColumnWidth);
            columnWidthOverrides_.clear();
            autoColumnWidths_.clear();
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            autoNodeHeights_.clear();
            headerLabels_.resize(count);
            std::function<void(std::shared_ptr<TreeNode>)> updateNode = [&](std::shared_ptr<TreeNode> node) {
                if (!node) return;
                node->columns.resize(count);
                for (auto& child : node->children) updateNode(child);
                };
            for (auto& root : roots_) updateNode(root);
            rowMetricsDirty_ = true;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        int GetColumnCount() const { return columnCount_; }
        void SetHeaderLabels(const std::vector<std::wstring>& labels) {
            headerLabels_ = labels;
            if (headerLabels_.size() != columnCount_) headerLabels_.resize(columnCount_);
            if (autoColumnWidth_) {
                autoColumnDirty_ = true;
                UpdateScrollInfo();
            }
            InvalidateLayout();
            RequestRepaint();
        }
        void BeginBatch() { BeginUpdate(); }
        void EndBatch() { EndUpdate(); }
        void SetLazyLoader(std::function<void(std::shared_ptr<TreeNode>)> loader) {
            CancelAsyncNodeChildLoads(true);
            asyncLazyLoader_ = {};
            lazyLoader_ = std::move(loader);
            InvalidateAutoContentSize();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetAsyncLazyLoader(AsyncTreeChildrenFetcher fetcher) {
            CancelAsyncNodeChildLoads(true);
            lazyLoader_ = {};
            asyncLazyLoader_ = std::move(fetcher);
            if (asyncLazyLoader_) {
                for (const auto& root : roots_) StartExpandedAsyncNodeLoads(root);
            }
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsNodeLoading(const std::shared_ptr<TreeNode>& node) const {
            if (!node) return false;
            auto it = asyncNodeChildren_.find(node.get());
            return it != asyncNodeChildren_.end() && it->second && it->second->loading;
        }
        bool IsNodeLoadFailed(const std::shared_ptr<TreeNode>& node) const {
            if (!node) return false;
            auto it = asyncNodeChildren_.find(node.get());
            return it != asyncNodeChildren_.end() && it->second && it->second->failed;
        }
        bool RetryAsyncNodeLoad(const std::shared_ptr<TreeNode>& node) {
            if (!node || !asyncLazyLoader_ || !FindNode(node.get()) ||
                (node->hasChildrenHinted && !node->hasChildren))
                return false;
            auto it = asyncNodeChildren_.find(node.get());
            if (it == asyncNodeChildren_.end() || !it->second ||
                !it->second->failed || it->second->loaded)
                return false;
            it->second->failed = false;
            RequestAsyncNodeChildren(node);
            return IsNodeLoading(node);
        }
        using NodeLabelProvider = std::function<void(const std::shared_ptr<TreeNode>&, int, Label&)>;
        void SetRichTextClip(Label::RichTextClip mode) {
            richClip_ = mode;
            for (auto& r : roots_) {
                std::function<void(std::shared_ptr<TreeNode>)> apply = [&](std::shared_ptr<TreeNode> n) {
                    if (!n) return;
                    for (auto& label : n->columns) if (label) label->SetRichTextClip(mode);
                    for (auto& child : n->children) apply(child);
                };
                apply(r);
            }
            RequestRepaint();
        }
        void SetNodeLabelProvider(NodeLabelProvider provider) {
            CancelEditForModelChange();
            nodeLabelProvider_ = std::move(provider);
            asyncNodeLabelFetcher_ = nullptr;
            asyncNodeLabelCache_.clear();
            if (asyncNodeLabelFlow_) asyncNodeLabelFlow_.Cancel();
            asyncNodeLoading_ = false;
            asyncNodeLabelFailed_ = false;
            asyncNodeLabelError_.clear();
            ++nodeLabelVersion_;
            nodeLabelApplied_.clear();
            childrenDirty_ = true;
            InvalidateAutoContentSize();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetAsyncNodeLabelProvider(AsyncCellFetcher fetcher) {
            nodeLabelProvider_ = nullptr;
            asyncNodeLabelFetcher_ = std::move(fetcher);
            asyncNodeLabelCache_.clear();
            if (asyncNodeLabelFlow_) asyncNodeLabelFlow_.Cancel();
            asyncNodeLoading_ = false;
            asyncNodeLabelFailed_ = false;
            asyncNodeLabelError_.clear();
            ++nodeLabelVersion_;
            nodeLabelApplied_.clear();
            childrenDirty_ = true;
            InvalidateAutoContentSize();
            InvalidateLayout();
            RequestRepaint();
        }
        void RefreshNodeLabels() {
            if (asyncNodeLabelFlow_) asyncNodeLabelFlow_.Cancel();
            asyncNodeLabelCache_.clear();
            asyncNodeLoading_ = false;
            asyncNodeLabelFailed_ = false;
            asyncNodeLabelError_.clear();
            ++nodeLabelVersion_;
            childrenDirty_ = true;
            InvalidateAutoContentSize();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetAsyncPlaceholder(std::wstring loading, std::wstring failed) {
            asyncLoadingText_ = std::move(loading);
            asyncFailedText_ = std::move(failed);
            nodeLabelApplied_.clear();
            childrenDirty_ = true;
            lastVisibleCount_ = -1;
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsAsyncLoading() const { return asyncNodeLoading_; }
        bool HasAsyncLoadFailed() const { return asyncNodeLabelFailed_; }
        const std::wstring& GetAsyncLoadError() const { return asyncNodeLabelError_; }
        bool RetryAsyncLoad() {
            if (!asyncNodeLabelFailed_) return false;
            asyncNodeLabelFailed_ = false;
            asyncNodeLabelError_.clear();
            asyncNodeLoading_ = false;
            nodeLabelApplied_.clear();
            childrenDirty_ = true;
            lastVisibleCount_ = -1;
            InvalidateLayout();
            RequestRepaint();
            return true;
        }
        using NodeContentProvider = std::function<std::shared_ptr<UIElement>(
            const std::shared_ptr<TreeNode>& node, int column)>;
        bool SetNodeContent(const std::shared_ptr<TreeNode>& node, int column,
                            std::shared_ptr<UIElement> content) {
            if (!node || !content || column < 0 || column >= columnCount_) return false;
            if (content->GetParent() && content->GetParent() != this) return false;
            auto owner = NodeOfContent(content.get());
            if (owner.first && (owner.first != node.get() || owner.second != column)) return false;
            auto _rg = RenderGuard();
            childrenView_.clear();
            if (auto it = nodeContents_.find(node.get()); it != nodeContents_.end()) {
                if (auto old = it->second.find(column); old != it->second.end() && old->second != content)
                    old->second->SetParent(nullptr);
            }
            if (auto it = nodeContentCache_.find(node.get()); it != nodeContentCache_.end()) {
                if (auto old = it->second.find(column); old != it->second.end()) {
                    if (old->second != content) old->second->SetParent(nullptr);
                    it->second.erase(old);
                }
            }
            nodeContents_[node.get()][column] = content;
            content->SetParent(this);
            childrenDirty_ = true; lastVisibleCount_ = -1;
            autoColumnDirty_ = true;
            UpdateScrollInfo();
            InvalidateLayout(); RequestRepaint();
            return true;
        }
        bool ClearNodeContent(const std::shared_ptr<TreeNode>& node, int column) {
            if (!node) return false;
            auto _rg = RenderGuard();
            childrenView_.clear();
            bool changed = false;
            if (auto it = nodeContents_.find(node.get()); it != nodeContents_.end()) {
                if (auto old = it->second.find(column); old != it->second.end()) {
                    if (old->second) old->second->SetParent(nullptr);
                    it->second.erase(old); changed = true;
                }
                if (it->second.empty()) nodeContents_.erase(it);
            }
            if (auto it = nodeContentCache_.find(node.get()); it != nodeContentCache_.end()) {
                if (auto old = it->second.find(column); old != it->second.end()) {
                    if (old->second) old->second->SetParent(nullptr);
                    it->second.erase(old); changed = true;
                }
                if (it->second.empty()) nodeContentCache_.erase(it);
            }
            if (changed) {
                childrenDirty_ = true; lastVisibleCount_ = -1;
                autoColumnDirty_ = true;
                UpdateScrollInfo();
                InvalidateLayout(); RequestRepaint();
            }
            return changed;
        }
        std::shared_ptr<UIElement> GetNodeContent(const std::shared_ptr<TreeNode>& node, int column) const {
            if (!node) return nullptr;
            if (auto it = nodeContents_.find(node.get()); it != nodeContents_.end()) {
                if (auto c = it->second.find(column); c != it->second.end()) return c->second;
            }
            if (auto it = nodeContentCache_.find(node.get()); it != nodeContentCache_.end()) {
                if (auto c = it->second.find(column); c != it->second.end()) return c->second;
            }
            return nullptr;
        }
        void SetNodeContentProvider(NodeContentProvider provider) {
            auto _rg = RenderGuard();
            DetachProviderNodeContents();
            nodeContentProvider_ = std::move(provider);
            childrenDirty_ = true; lastVisibleCount_ = -1;
            autoColumnDirty_ = true;
            UpdateScrollInfo();
            InvalidateLayout(); RequestRepaint();
        }
        void SetNodeContentPadding(const Thickness& padding) {
            nodeContentPadding_ = padding;
            childrenDirty_ = true; lastVisibleCount_ = -1;
            autoColumnDirty_ = true;
            UpdateScrollInfo();
            InvalidateLayout(); RequestRepaint();
        }
        const Thickness& GetNodeContentPadding() const { return nodeContentPadding_; }
        size_t GetCachedNodeContentCount() const {
            size_t count = 0;
            for (const auto& n : nodeContentCache_) count += n.second.size();
            return count;
        }
        void SetColumnWidth(int col, float width) {
            if (col < 0 || col >= columnCount_) return;
            columnWidths_[col] = max(DefaultMinColumnWidth, width);
            columnWidthOverrides_.insert(col);
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            ++columnLayoutVersion_;
            InvalidateCache();   // 列布局变了（RefreshChildren 靠它判断是否需重排，免每帧算列签名）
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        float GetColumnWidth(int col) const {
            if (col < 0 || col >= (int)columnWidths_.size()) return DefaultMinColumnWidth;
            if (autoColumnWidth_ && columnWidthOverrides_.count(col) == 0 &&
                col < (int)autoColumnWidths_.size())
                return autoColumnWidths_[(size_t)col];
            return columnWidths_[col];
        }
        void ClearColumnWidth(int col) {
            if (col < 0 || col >= columnCount_) return;
            columnWidths_[(size_t)col] = DefaultMinColumnWidth;
            columnWidthOverrides_.erase(col);
            autoColumnWidths_.clear();
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            ++columnLayoutVersion_;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetAutoColumnWidth(bool enable) {
            if (autoColumnWidth_ == enable) return;
            autoColumnWidth_ = enable;
            autoColumnDirty_ = enable;
            autoColumnWidths_.clear();
            autoRowMeasureSignature_ = 0;
            ++columnLayoutVersion_;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsAutoColumnWidth() const { return autoColumnWidth_; }
        void SetAutoColumnWidthLimits(float minimum, float maximum) {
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
        void SetAutoColumnWidthSampleRows(int maximumRows) {
            const int next = maximumRows < 0 ? 0 : maximumRows;
            if (autoColumnWidthSampleRows_ == next) return;
            autoColumnWidthSampleRows_ = next;
            autoColumnDirty_ = true;
            ++columnLayoutVersion_;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        int GetAutoColumnWidthSampleRows() const { return autoColumnWidthSampleRows_; }
        void RecalculateColumnWidths() {
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        // 内容总宽 < 视口宽时，把多余宽度补给最后一列（默认开）。
        // 关掉后列宽严格按 SetColumnWidth / 默认 40 计算，内容会按列宽省略成 "...".
        void SetStretchLastColumn(bool enable) {
            auto _rg = RenderGuard();
            if (stretchLastColumn_ == enable) return;
            stretchLastColumn_ = enable;
            ++columnLayoutVersion_;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        bool GetStretchLastColumn() const { return stretchLastColumn_; }

        // ---------- 节点操作 ----------
        void ApplyDefaultExpand(const std::shared_ptr<TreeNode>& n) { if (n && defaultExpandDepth_ >= 0 && n->depth < defaultExpandDepth_) n->expanded = true; }
        std::shared_ptr<TreeNode> AddRoot(const std::wstring& text) {
            auto node = std::make_shared<TreeNode>(text);
            node->columns.resize(columnCount_);
            node->depth = 0;
            node->checkable = checkableMode_;
            ApplyDefaultExpand(node);
            roots_.push_back(node);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
            return node;
        }
        std::shared_ptr<TreeNode> AddRoot(const std::vector<std::wstring>& columns) {
            auto node = std::make_shared<TreeNode>(columns);
            node->columns.resize(columnCount_);
            node->depth = 0;
            node->checkable = checkableMode_;
            ApplyDefaultExpand(node);
            roots_.push_back(node);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
            return node;
        }
        std::shared_ptr<TreeNode> AddChild(std::shared_ptr<TreeNode> parent, const std::wstring& text) {
            if (!parent) return nullptr;
            auto child = std::make_shared<TreeNode>(text);
            child->columns.resize(columnCount_);
            child->parent = parent;
            child->depth = parent->depth + 1;
            child->checkable = checkableMode_ || parent->checkable;
            ApplyDefaultExpand(child);
            parent->children.push_back(child);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
            return child;
        }
        std::shared_ptr<TreeNode> AddChild(std::shared_ptr<TreeNode> parent, const std::vector<std::wstring>& columns) {
            if (!parent) return nullptr;
            auto child = std::make_shared<TreeNode>(columns);
            child->columns.resize(columnCount_);
            child->parent = parent;
            child->depth = parent->depth + 1;
            child->checkable = checkableMode_ || parent->checkable;
            ApplyDefaultExpand(child);
            parent->children.push_back(child);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
            return child;
        }

        void RemoveNode(std::shared_ptr<TreeNode> node) {
            CancelEditForModelChange();
            if (!node) return;
            CancelAsyncNodeChildLoadSubtree(node);
            DetachSubtreeNodeContents(node.get());
            EraseCheckAnim(node);
            EraseExpandAnim(node);
            if (auto p = node->parent.lock()) {
                auto& siblings = p->children;
                siblings.erase(std::remove(siblings.begin(), siblings.end(), node), siblings.end());
            }
            else {
                roots_.erase(std::remove(roots_.begin(), roots_.end(), node), roots_.end());
            }
            if (selectedNode_ == node) {
                selectedNode_ = nullptr;
                ResetIndicator();
            }
            if (hoveredNode_ == node) hoveredNode_ = nullptr;
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
        }

        void Clear() {
            CancelEditForModelChange();
            CancelAsyncNodeChildLoads(true);
            if (asyncNodeLabelFlow_) asyncNodeLabelFlow_.Cancel();
            asyncNodeLabelCache_.clear();
            asyncNodeLoading_ = false;
            asyncNodeLabelFailed_ = false;
            asyncNodeLabelError_.clear();
            childrenView_.clear(); childrenDirty_ = true;   // 立即清空（GetChildren 纯读化后防悬垂）
            DetachAllNodeContents();
            roots_.clear();
            visibleNodes_.clear();
            rowLayout_.clear();
            autoColumnSampleKeys_.clear();
            autoColumnDirty_ = true;
            rowMetricsDirty_ = true;
            ++rowMetricsVersion_;
            visibleIndex_.clear();
            visibleIndexDirty_ = true;   // 索引映射持有已释放 TreeNode* 的 key → 必须清空并置脏
            checkAnim_.clear();
            expandAnim_.clear();
            expandAnimationActive_ = false;
            selectedNode_ = nullptr;
            hoveredNode_ = nullptr;
            nodeRowHeights_.clear();
            autoNodeHeights_.clear();
            autoRowMeasureSignature_ = 0;
            ResetIndicator();
            scrollOffsetX_ = 0.0f;
            scrollOffsetY_ = 0.0f;
            targetScrollOffsetX_ = 0.0f;
            targetScrollOffsetY_ = 0.0f;
            maxScrollX_ = 0.0f;
            maxScrollY_ = 0.0f;
            InvalidateLayout();
            RequestRepaint();
        }

        // ---------- 展开/折叠 ----------
        void ExpandNode(std::shared_ptr<TreeNode> node, bool expand) {
            if (!node) return;
            if (node->expanded != expand) {
                const float from = ExpandProgressRaw(node.get());
                node->expanded = expand;
                if (expandAnimationDuration_ > 0.001f && !filter_ &&
                    fabs(from - (expand ? 1.0f : 0.0f)) > 0.001f) {
                    expandAnim_[node.get()] = ExpandAnimEntry{ node, from };
                    expandAnimationActive_ = true;
                }
                else {
                    expandAnim_.erase(node.get());
                }
                if (expand) {
                    if (lazyLoader_) lazyLoader_(node);
                    else if (asyncLazyLoader_) RequestAsyncNodeChildren(node);
                }
                BuildVisibleList();
                ExpandChanged(node, expand);
                InvalidateLayout();
                RequestRepaint();
            }
            else if (expand && asyncLazyLoader_) {
                RequestAsyncNodeChildren(node);
            }
        }
        void ToggleNode(std::shared_ptr<TreeNode> node) {
            if (!node) return;
            ExpandNode(node, !node->expanded);
        }
        void ExpandNodeRecursive(std::shared_ptr<TreeNode> node, bool expand) {
            if (!node) return;
            if (node->expanded != expand) node->expanded = expand;
            if (expand && asyncLazyLoader_) RequestAsyncNodeChildren(node, true);
            for (auto& child : node->children) {
                ExpandNodeRecursive(child, expand);
            }
            EraseExpandAnim(node);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsExpanded(std::shared_ptr<TreeNode> node) const {
            return node ? node->expanded : false;
        }

        // ---------- 选择 ----------
        std::unordered_set<TreeNode*> CurrentSelectedNodeSet() const {
            std::unordered_set<TreeNode*> out;
            std::function<void(const std::shared_ptr<TreeNode>&)> collect = [&](const std::shared_ptr<TreeNode>& n) {
                if (!n) return;
                if (n->selected) out.insert(n.get());
                for (auto& c : n->children) collect(c);
            };
            for (auto& r : roots_) collect(r);
            return out;
        }
        void SyncNodeChecksWithSelection(const std::unordered_set<TreeNode*>& previous) {
            if (!marqueeCheckSync_) return;
            std::unordered_set<TreeNode*> now = CurrentSelectedNodeSet();
            std::unordered_set<TreeNode*> affected = previous;
            affected.insert(now.begin(), now.end());
            for (TreeNode* raw : affected) {
                if (!raw || !raw->checkable) continue;
                bool want = now.count(raw) > 0;
                auto st = want ? TreeNode::CheckState::Checked : TreeNode::CheckState::Unchecked;
                if (raw->checkState == st) continue;
                raw->checkState = st;
                EnsureCheckAnim(FindNode(raw));
                if (auto sp = FindNode(raw)) ItemCheckStateChanged(sp, st);
                UpdateParentCheckState(FindNode(raw));
            }
        }
        void SetSelectedNode(std::shared_ptr<TreeNode> node) {
            auto previous = CurrentSelectedNodeSet();
            if (selectionMode_ == SelectionMode::Single) {
                if (selectedNode_ != node) {
                    for (auto& r : roots_) SetSelectedRecursive(r, false);
                    if (node) node->selected = true;
                    selectedNode_ = node;
                    SelectionChanged(selectedNode_);
                    EnsureVisible(node);
                    UpdateIndicatorTarget();
                    InvalidateLayout();
                    RequestRepaint();
                }
            }
            else {
                if (selectedNode_ == node) return;   // 相同节点不重复触发 SelectionChanged
                for (auto& r : roots_) SetSelectedRecursive(r, false);
                if (node) node->selected = true;
                selectedNode_ = node;
                SelectionChanged(selectedNode_);
                EmitMultiSelection();
                EnsureVisible(node);
                UpdateIndicatorTarget();
                InvalidateLayout();
                RequestRepaint();
            }
            SyncNodeChecksWithSelection(previous);
        }
        std::shared_ptr<TreeNode> GetSelectedNode() const { return selectedNode_; }

        // ==================== 扩展：选择模式与多选 ====================
        void SetSelectionMode(SelectionMode mode) {
            selectionMode_ = mode;
            ClearSelection();
        }
        SelectionMode GetSelectionMode() const { return selectionMode_; }

        void ClearSelection() {
            auto previous = CurrentSelectedNodeSet();
            for (auto& r : roots_) SetSelectedRecursive(r, false);
            selectedNode_ = nullptr;
            SelectionChanged(nullptr);
            EmitMultiSelection();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
            SyncNodeChecksWithSelection(previous);
        }
        bool IsNodeSelected(std::shared_ptr<TreeNode> node) const { return node && node->selected; }
        std::vector<std::shared_ptr<TreeNode>> GetSelectedNodes() const {
            std::vector<std::shared_ptr<TreeNode>> out;
            for (auto& r : roots_) CollectSelected(r, out);
            return out;
        }
        // 多选/勾选的数组形式：索引数组 + 每项状态数组（可见节点顺序）
        std::vector<int> GetSelectedIndices() const {
            std::vector<int> v;
            for (int i = 0; i < (int)visibleNodes_.size(); ++i)
                if (visibleNodes_[i] && visibleNodes_[i]->selected) v.push_back(i);
            return v;
        }
        std::vector<bool> GetSelectionStates() const {
            std::vector<bool> v;
            v.reserve(visibleNodes_.size());
            for (auto& n : visibleNodes_) v.push_back(n ? n->selected : false);
            return v;
        }
        std::vector<bool> GetCheckStates() const {
            std::vector<bool> v;
            v.reserve(visibleNodes_.size());
            for (auto& n : visibleNodes_) v.push_back(n ? (n->checkState != TreeNode::CheckState::Unchecked) : false);
            return v;
        }
        std::vector<std::shared_ptr<TreeNode>> GetCheckedNodes() const {
            std::vector<std::shared_ptr<TreeNode>> out;
            for (auto& r : roots_) CollectChecked(r, out);
            return out;
        }
        int GetSelectedCount() const { return (int)GetSelectedNodes().size(); }
        void SelectAll() {
            auto previous = CurrentSelectedNodeSet();
            if (selectionMode_ == SelectionMode::Single) return;
            for (auto& r : roots_) SetSelectedRecursive(r, true);
            EmitMultiSelection();
            SyncNodeChecksWithSelection(previous);
            InvalidateLayout();
            RequestRepaint();
        }
        void ToggleNodeSelection(std::shared_ptr<TreeNode> node) {
            auto previous = CurrentSelectedNodeSet();
            if (!node) return;
            node->selected = !node->selected;
            selectedNode_ = node;
            EmitMultiSelection();
            SyncNodeChecksWithSelection(previous);
            RequestRepaint();
        }

        // ==================== 扩展：三态勾选 ====================
        void SetNodeCheckable(std::shared_ptr<TreeNode> node, bool checkable) {
            if (!node) return;
            node->checkable = checkable;
            if (!checkable) node->checkState = TreeNode::CheckState::Unchecked;
            InvalidateAutoContentSize();
            RequestRepaint();
        }
        void SetNodeCheckableRecursive(std::shared_ptr<TreeNode> node, bool checkable) {
            if (!node) return;
            SetNodeCheckable(node, checkable);
            for (auto& c : node->children) SetNodeCheckableRecursive(c, checkable);
        }
        bool IsNodeCheckable(std::shared_ptr<TreeNode> node) const { return node && node->checkable; }
        TreeNode::CheckState GetNodeCheckState(std::shared_ptr<TreeNode> node) const {
            return node ? node->checkState : TreeNode::CheckState::Unchecked;
        }
        void SetNodeCheckStateFull(std::shared_ptr<TreeNode> node, TreeNode::CheckState state,
            bool updateChildren, bool updateParent) {
            if (!node) return;
            if (checkMode_ == CheckMode::Independent) { updateChildren = false; updateParent = false; state = (state == TreeNode::CheckState::Unchecked) ? TreeNode::CheckState::Unchecked : TreeNode::CheckState::Checked; }
            node->checkState = state;
            EnsureCheckAnim(node);
            if (updateChildren && state != TreeNode::CheckState::PartiallyChecked) {
                for (auto& c : node->children) SetNodeCheckStateFull(c, state, true, false);
            }
            if (updateParent) UpdateParentCheckState(node);
            ItemCheckStateChanged(node, node->checkState);
            RequestRepaint();
        }
        // 设某节点勾选态（默认向子/父传播）
        void SetNodeCheckState(std::shared_ptr<TreeNode> node, TreeNode::CheckState state) {
            SetNodeCheckStateFull(node, state, true, true);
        }
        bool IsNodeChecked(std::shared_ptr<TreeNode> node) const {
            return node && node->checkState == TreeNode::CheckState::Checked;
        }
        // 视图级开关：让所有节点（含之后新增的）都显示勾选框（默认**递归**设置现有节点）
        void SetCheckable(bool enable) {
            checkableMode_ = enable;
            std::function<void(std::shared_ptr<TreeNode>)> f = [&](std::shared_ptr<TreeNode> n) {
                if (!n) return;
                n->checkable = enable;
                if (!enable) n->checkState = TreeNode::CheckState::Unchecked;
                for (auto& c : n->children) f(c);
                };
            for (auto& r : roots_) f(r);
            InvalidateAutoContentSize();
            RequestRepaint();
        }
        // 只设“视图级开关”，不改动现有节点（对应旧签名 recursive=false）
        void SetCheckableShallow(bool enable) { checkableMode_ = enable; InvalidateAutoContentSize(); RequestRepaint(); }
        bool IsCheckable() const { return checkableMode_; }

        // 勾选关联模式：Linked=父子三态联动；Independent=每项独立（仅选中/未选，适合进程列表等）
        enum class CheckMode { Linked, Independent };
        void SetCheckMode(CheckMode m) {
            checkMode_ = m;
            if (m == CheckMode::Independent) {
                std::function<void(std::shared_ptr<TreeNode>)> f = [&](std::shared_ptr<TreeNode> n) {
                    if (!n) return;
                    if (n->checkState == TreeNode::CheckState::PartiallyChecked)
                        n->checkState = TreeNode::CheckState::Unchecked;
                    for (auto& c : n->children) f(c);
                    };
                for (auto& r : roots_) f(r);
            }
            RequestRepaint();
        }
        CheckMode GetCheckMode() const { return checkMode_; }
        void SetCheckBoxColor(Color c) { checkBoxColor_ = c.ToD2D(); RequestRepaint(); }
        void SetCheckMarkColor(Color c) { checkMarkColor_ = c.ToD2D(); RequestRepaint(); }
        void SetNodeEnabled(std::shared_ptr<TreeNode> node, bool enabled) {
            if (!node) return;
            node->enabled = enabled;
            RequestRepaint();
        }
        void SetNodeEnabledRecursive(std::shared_ptr<TreeNode> node, bool enabled) {
            if (!node) return;
            SetNodeEnabled(node, enabled);
            for (auto& c : node->children) SetNodeEnabledRecursive(c, enabled);
        }

        // ==================== 扩展：插入 / 移动 / 排序 / 删除 ====================
        std::shared_ptr<TreeNode> InsertChild(std::shared_ptr<TreeNode> parent, int index,
                                              const std::vector<std::wstring>& columns) {
            if (!parent) return nullptr;
            auto child = std::make_shared<TreeNode>(columns);
            child->columns.resize(columnCount_);
            child->parent = parent;
            child->depth = parent->depth + 1;
            child->checkable = checkableMode_ || parent->checkable;
            if (defaultExpandDepth_ >= 0 && child->depth < defaultExpandDepth_) child->expanded = true;
            if (index < 0 || index > (int)parent->children.size()) index = (int)parent->children.size();
            parent->children.insert(parent->children.begin() + index, child);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
            return child;
        }
        std::shared_ptr<TreeNode> InsertChild(std::shared_ptr<TreeNode> parent, int index, const std::wstring& text) {
            return InsertChild(parent, index, std::vector<std::wstring>{ text });
        }
        std::shared_ptr<TreeNode> InsertRoot(int index, const std::vector<std::wstring>& columns) {
            auto node = std::make_shared<TreeNode>(columns);
            node->columns.resize(columnCount_);
            node->depth = 0;
            node->checkable = checkableMode_;
            if (defaultExpandDepth_ >= 0 && node->depth < defaultExpandDepth_) node->expanded = true;
            if (index < 0 || index > (int)roots_.size()) index = (int)roots_.size();
            roots_.insert(roots_.begin() + index, node);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
            return node;
        }
        int IndexOfNode(std::shared_ptr<TreeNode> node) const {
            if (!node) return -1;
            auto pp = node->parent.lock();
            const auto& siblings = pp ? pp->children : roots_;
            for (int i = 0; i < (int)siblings.size(); ++i) if (siblings[i] == node) return i;
            return -1;
        }
        bool MoveNode(std::shared_ptr<TreeNode> node, std::shared_ptr<TreeNode> newParent, int index) {
            if (!node) return false;
            if (newParent && IsAncestorOf(node, newParent)) return false;   // 不能移到自己的后代里
            if (auto p = node->parent.lock()) {
                auto& s = p->children;
                s.erase(std::remove(s.begin(), s.end(), node), s.end());
            }
            else {
                roots_.erase(std::remove(roots_.begin(), roots_.end(), node), roots_.end());
            }
            node->parent = newParent;
            if (newParent) {
                if (index < 0 || index > (int)newParent->children.size()) index = (int)newParent->children.size();
                newParent->children.insert(newParent->children.begin() + index, node);
            }
            else {
                if (index < 0 || index > (int)roots_.size()) index = (int)roots_.size();
                roots_.insert(roots_.begin() + index, node);
            }
            UpdateDepthRecursive(node, newParent ? newParent->depth + 1 : 0);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
            return true;
        }
        void RemoveChildren(std::shared_ptr<TreeNode> node) {
            if (!node) return;
            for (auto& c : node->children) {
                CancelAsyncNodeChildLoadSubtree(c);
                DetachSubtreeNodeContents(c.get());
                EraseCheckAnim(c);   // 先清理勾选动画缓存，避免留下悬垂 TreeNode*
            }
            node->children.clear();
            ResetAsyncNodeChildLoad(node);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
        }
        // cmp 返回 true 表示 a 应排在 b 之前
        void SortChildren(std::shared_ptr<TreeNode> parent, bool recursive,
                          std::function<bool(const std::shared_ptr<TreeNode>&, const std::shared_ptr<TreeNode>&)> cmp) {
            std::function<void(std::vector<std::shared_ptr<TreeNode>>&)> doSort =
                [&](std::vector<std::shared_ptr<TreeNode>>& list) {
                std::stable_sort(list.begin(), list.end(), cmp);
                if (recursive) for (auto& n : list) { doSort(n->children); auto np = n->parent.lock(); UpdateDepthRecursive(n, np ? np->depth + 1 : 0); }
                };
            if (parent) doSort(parent->children);
            else doSort(roots_);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
        }

        // ==================== 扩展：展开辅助 ====================
        void ExpandAll() { for (auto& r : roots_) SetExpandedRecursive(r, true); BuildVisibleList(); InvalidateLayout(); RequestRepaint(); }
        void CollapseAll() { for (auto& r : roots_) SetExpandedRecursive(r, false); BuildVisibleList(); InvalidateLayout(); RequestRepaint(); }
        void ExpandToDepth(int depth) {
            std::function<void(std::shared_ptr<TreeNode>)> f = [&](std::shared_ptr<TreeNode> n) {
                if (!n) return;
                n->expanded = (n->depth < depth);
                for (auto& c : n->children) f(c);
                };
            for (auto& r : roots_) f(r);
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
        }

        // ==================== 扩展：过滤 / 搜索 / 路径 ====================
        // 谓词返回 true 的节点及其祖先链保留显示
        void SetFilter(std::function<bool(const std::shared_ptr<TreeNode>&)> filter) {
            CancelEditForModelChange();
            filter_ = std::move(filter);
            if (filter_) {
                expandAnim_.clear();
                expandAnimationActive_ = false;
            }
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
        }
        void ClearFilter() { filter_ = nullptr; BuildVisibleList(); InvalidateLayout(); RequestRepaint(); }
        bool HasFilter() const { return (bool)filter_; }
        // 文本搜索：任一列包含关键字即保留
        void Search(const std::wstring& keyword) {
            if (keyword.empty()) { ClearFilter(); return; }
            SetFilter([keyword](const std::shared_ptr<TreeNode>& n) {
                if (!n) return false;
                for (auto& c : n->columns) if (c && c->GetText().find(keyword) != std::wstring::npos) return true;
                return false;
                });
        }
        // 默认展开深度：小于该深度的节点在插入时自动展开
        void SetDefaultExpandDepth(int depth) { defaultExpandDepth_ = depth; }
        int GetDefaultExpandDepth() const { return defaultExpandDepth_; }
        // 节点路径（默认用第一列文本拼接）
        std::wstring GetNodePath(const std::shared_ptr<TreeNode>& node, const std::wstring& separator = L" / ") const {
            std::vector<std::wstring> parts;
            for (auto cur = node; cur; cur = cur->parent.lock())
                parts.push_back((cur->columns.empty() || !cur->columns[0]) ? L"" : cur->columns[0]->GetText());
            std::reverse(parts.begin(), parts.end());
            std::wstring out;
            for (size_t i = 0; i < parts.size(); ++i) { if (i) out += separator; out += parts[i]; }
            return out;
        }

        // ==================== 扩展：查询 ====================
        int GetRootCount() const { return (int)roots_.size(); }
        std::shared_ptr<TreeNode> GetRootAt(int i) const { return (i >= 0 && i < (int)roots_.size()) ? roots_[i] : nullptr; }
        int GetVisibleNodeCount() const { return (int)visibleNodes_.size(); }
        std::shared_ptr<TreeNode> GetVisibleNodeAt(int i) const { return (i >= 0 && i < (int)visibleNodes_.size()) ? visibleNodes_[i] : nullptr; }
        int GetTotalNodeCount() const { int c = 0; for (auto& r : roots_) c += CountRecursive(r); return c; }
        std::shared_ptr<TreeNode> GetNodeAtY(float y) const {
            float headerOffset = headerVisible_ ? headerHeight_ : 0;
            if (y < arrangedRect_.y + headerOffset) return nullptr;   // 表头区域不算行（否则负索引截断会误返回某行）
            int idx = FindRowAtContentY(
                y - arrangedRect_.y - headerOffset + Snap(scrollOffsetY_));
            if (idx >= 0 && idx < (int)visibleNodes_.size()) return visibleNodes_[idx];
            return nullptr;
        }
        std::vector<std::shared_ptr<TreeNode>> GetVisibleNodes() const { return visibleNodes_; }

        // ==================== 扩展：显示选项 ====================
        void SetAlternatingRowColors(bool enable) { alternatingRowColors_ = enable; RequestRepaint(); }
        bool GetAlternatingRowColors() const { return alternatingRowColors_; }
        void SetAlternatingRowColor(Color color) { MarkUserColor(); alternateRowColor_ = color.ToD2D(); alternateBrush_.Reset(); RequestRepaint(); }
        void SetButtonMode(bool enabled) {
            buttonMode_ = enabled;
            if (buttonMode_) {
                if (columnCount_ != 1) SetColumnCount(1);
                headerVisible_ = false;
                showGrid_ = false;
                rootDecorated_ = true;
                marqueeEnabled_ = false;
                marqueeActive_ = false;
                pressActive_ = false;
            }
            InvalidateAutoContentSize();
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsButtonMode() const { return buttonMode_; }
        void SetButtonSpacing(float spacing) {
            buttonSpacing_ = max(0.0f, spacing);
            InvalidateAutoContentSize();
            RequestRepaint();
        }
        float GetButtonSpacing() const { return buttonSpacing_; }
        void SetButtonCornerRadius(float radius) {
            buttonCornerRadius_ = max(0.0f, radius);
            RequestRepaint();
        }
        float GetButtonCornerRadius() const { return buttonCornerRadius_; }
        void SetGridVisible(bool visible) { showGrid_ = visible; RequestRepaint(); }
        bool IsGridVisible() const { return showGrid_; }
        void SetRootDecorated(bool decorated) { rootDecorated_ = decorated; InvalidateAutoContentSize(); InvalidateLayout(); RequestRepaint(); }
        bool IsRootDecorated() const { return rootDecorated_; }
        void SetSortingEnabled(bool enable) { sortingEnabled_ = enable; }
        bool IsSortingEnabled() const { return sortingEnabled_; }
        // 框选开关 / 框选与勾选同步
        void SetMarqueeEnabled(bool enable) { marqueeEnabled_ = enable; if (!enable) { marqueeActive_ = false; pressActive_ = false; } RequestRepaint(); }
        bool IsMarqueeEnabled() const { return marqueeEnabled_; }
        void SetMarqueeCheckSync(bool enable) { marqueeCheckSync_ = enable; }
        bool IsMarqueeCheckSync() const { return marqueeCheckSync_; }
        int GetSortColumn() const { return sortColumn_; }
        bool IsSortAscending() const { return sortAscending_; }
        // 手工设置排序指示（实际排序请用 SortChildren 或外部排序）
        void SetSortIndicator(int col, bool ascending) { sortColumn_ = col; sortAscending_ = ascending; RequestRepaint(); }
        void ClearSortIndicator() { sortColumn_ = -1; RequestRepaint(); }
        void SetNodeHasChildren(std::shared_ptr<TreeNode> node, bool hasChildren) {
            if (!node) return;
            node->hasChildren = hasChildren;
            node->hasChildrenHinted = true;
            InvalidateAutoContentSize();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetNodeIcon(std::shared_ptr<TreeNode> node, const std::wstring& icon) { if (node) { node->icon = icon; InvalidateAutoContentSize(); InvalidateLayout(); RequestRepaint(); } }
        // 便捷：按列写/读文本（列槽不存在或为空时自动创建 Label；列数不足自动补齐到 columnCount_）
        void SetNodeText(std::shared_ptr<TreeNode> node, int col, const std::wstring& text) {
            if (!node || col < 0) return;
            if (col >= (int)node->columns.size()) node->columns.resize((size_t)max(columnCount_, col + 1));
            if (!node->columns[col]) { node->columns[col] = std::make_shared<Label>(text); childrenDirty_ = true; }
            else node->columns[col]->SetText(text);
            InvalidateAutoContentSize();
            InvalidateLayout();
            RequestRepaint();
        }
        std::wstring GetNodeText(std::shared_ptr<TreeNode> node, int col) const {
            if (!node || col < 0 || col >= (int)node->columns.size() || !node->columns[col]) return std::wstring();
            return node->columns[col]->GetText();
        }
        // 便捷：悬停提示（框架经 TreeView::OnMouseMove → SetToolTip 渲染，无需额外绘制）
        void SetNodeTooltip(std::shared_ptr<TreeNode> node, const std::wstring& text) {
            if (!node) return;
            node->tooltip = text;
            RequestRepaint();
        }
        std::wstring GetNodeTooltip(std::shared_ptr<TreeNode> node) const { return node ? node->tooltip : std::wstring(); }
        bool IsNodeEnabled(std::shared_ptr<TreeNode> node) const { return node ? node->enabled : false; }

        void ScrollToNode(std::shared_ptr<TreeNode> node) {
            EnsureVisible(node);
            RequestRepaint();
        }

        // ---------- 滚动位置（刷新时保留滚动用）----------
        float GetScrollOffsetY() const { return Snap(scrollOffsetY_); }
        void SetScrollOffsetY(float v) {
            pendingEnsureNode_.reset();
            scrollOffsetY_ = targetScrollOffsetY_ = clamp(v, 0.0f, maxScrollY_);
            RequestRepaint();
        }

        // ---------- 表头设置 ----------
        void SetHeaderVisible(bool visible) { headerVisible_ = visible; autoRowMeasureSignature_ = 0; UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
        bool IsHeaderVisible() const { return headerVisible_; }

        // ---------- 样式设置 ----------
        void SetRowHeight(float height) {
            rowHeight_ = max(1.0f, height);
            autoRowMeasureSignature_ = 0;
            RebuildRowLayout();
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        float GetRowHeight() const { return rowHeight_; }
        void SetNodeRowHeight(const std::shared_ptr<TreeNode>& node, float height) {
            if (!node) return;
            nodeRowHeights_[node.get()] = max(1.0f, height);
            rowMetricsDirty_ = true;
            RebuildRowLayout();
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        bool ClearNodeRowHeight(const std::shared_ptr<TreeNode>& node) {
            if (!node || nodeRowHeights_.erase(node.get()) == 0) return false;
            rowMetricsDirty_ = true;
            RebuildRowLayout();
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
            return true;
        }
        float GetNodeRowHeight(const std::shared_ptr<TreeNode>& node) const {
            if (!node) return rowHeight_;
            auto manual = nodeRowHeights_.find(node.get());
            if (manual != nodeRowHeights_.end()) return manual->second;
            if (autoRowHeight_) {
                auto measured = autoNodeHeights_.find(node.get());
                if (measured != autoNodeHeights_.end()) return measured->second;
            }
            return rowHeight_;
        }
        void SetAutoRowHeight(bool enable) {
            if (autoRowHeight_ == enable) return;
            autoRowHeight_ = enable;
            autoNodeHeights_.clear();
            autoRowMeasureSignature_ = 0;
            rowMetricsDirty_ = true;
            RebuildRowLayout();
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsAutoRowHeight() const { return autoRowHeight_; }
        void SetAutoRowHeightLimits(float minimum, float maximum) {
            autoRowHeightRange_ = viewcore::MakeSizeRange(minimum, maximum);
            autoNodeHeights_.clear();
            autoRowMeasureSignature_ = 0;
            rowMetricsDirty_ = true;
            RebuildRowLayout();
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        float GetAutoRowHeightMin() const { return autoRowHeightRange_.minimum; }
        float GetAutoRowHeightMax() const { return autoRowHeightRange_.maximum; }
        void SetAutoRowHeightPadding(float verticalPadding) {
            autoRowHeightPadding_ = max(0.0f, verticalPadding);
            autoNodeHeights_.clear();
            autoRowMeasureSignature_ = 0;
            rowMetricsDirty_ = true;
            RebuildRowLayout();
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        float GetAutoRowHeightPadding() const { return autoRowHeightPadding_; }
        void RecalculateRowHeights() {
            autoNodeHeights_.clear();
            autoRowMeasureSignature_ = 0;
            rowMetricsDirty_ = true;
            RebuildRowLayout();
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetIndent(float indent) { indent_ = indent; InvalidateAutoContentSize(); InvalidateLayout(); RequestRepaint(); }
        void SetIndicatorWidth(float width) { indicatorWidth_ = width; RequestRepaint(); }
        void SetIndicatorHeightRatio(float ratio) { indicatorHeightRatio_ = clamp(ratio, 0.1f, 1.0f); RequestRepaint(); }
        void SetIndicatorColor(Color color) {
            MarkUserColor(); indicatorColor_ = color.ToD2D(); indicatorBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::IndicatorFill, color);
            RequestRepaint();
        }
        void SetIndicatorAnimationSpeed(float speed) { indicatorAnimSpeed_ = speed; }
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
        void SetTextColor(Color color) {
            MarkUserColor(); textColor_ = color.ToD2D(); textBrush_.Reset();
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
        void SetBorderColor(Color color) {
            MarkUserColor(); borderColor_ = color.ToD2D(); borderBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColor, color);
            RequestRepaint();
        }
        void SetGridLineColor(Color color) {
            gridLineColor_ = color.ToD2D(); gridLineBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::GridLineColor, color);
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
        void SetExpandAnimationDuration(float seconds) {
            expandAnimationDuration_ = clamp(seconds, 0.0f, 2.0f);
            if (expandAnimationDuration_ <= 0.001f) {
                expandAnim_.clear();
                expandAnimationActive_ = false;
                BuildVisibleList();
                RequestRepaint();
            }
        }
        float GetExpandAnimationDuration() const { return expandAnimationDuration_; }
        float GetNodeExpandProgress(std::shared_ptr<TreeNode> node) const {
            return ExpandVisualProgress(node.get());
        }
        bool HasActiveExpandAnimation() const { return expandAnimationActive_; }

        // ---------- UIElement 接口 ----------
        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }
        bool IsFocusable() const override { return true; }

        Size MeasureOverride(const Size& availableSize) override {
            // 同 ListView/TableView：认 fill，有有限可用空间就填满
            float w = (GetFillWidth()  && availableSize.width  != FLT_MAX && availableSize.width  > 0.0f) ? availableSize.width  : width_;
            float h = (GetFillHeight() && availableSize.height != FLT_MAX && availableSize.height > 0.0f) ? availableSize.height : height_;
            return Size(w, h);
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            if (autoColumnWidth_) autoColumnRefreshCached_ = true;
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            childrenDirty_ = true;              // 重排过 → 可见节点 Label 列表必须重建
        }

        // Label 化：节点单元格 Label 的统一初始化（字体 / 每节点文本色 / 内边距，关自身缓存）
        void PrepareNodeCellLabel(const std::shared_ptr<Label>& lb, const std::shared_ptr<TreeNode>& node) const {
            if (!lb) return;
            lb->SetUseCache(false);
            lb->SetTextOverflow(Label::TextOverflow::Ellipsis);   // 空间不足时省略号，而不是整条消失
            FontSpec spec = GetEffectiveFontSpec();
            if (!(lb->GetEffectiveFontSpec() == spec)) lb->SetFont(spec);
            if (lb->GetHorizontalAlignment() != Label::HAlign::Left ||
                lb->GetVerticalAlignment() != Label::VAlign::Center)
                lb->SetAlignment(Label::HAlign::Left, Label::VAlign::Center);
            lb->SetPadding(0.0f);
            lb->SetRichTextClip(richClip_);
            if (!lb->IsThemeManaged()) return;   // 用户对单元格 Label 显式设过色 → 不覆盖
            Color cur = lb->GetTextColor();
            Color want = Color(textColor_.r, textColor_.g, textColor_.b, textColor_.a);
            if (node && !node->enabled) {
                const Theme& th = GetWindow() ? GetWindow()->GetTheme() : ThemeManager::AppTheme();
                want = th.Get(ThemeRole::TextDisabled); want.a = textColor_.a;
            }
            if (cur.r != want.r || cur.g != want.g || cur.b != want.b || cur.a != want.a) { lb->SetTextColor(want); lb->SetThemeManaged(true); }   // 设完恢复“受主题管理”
        }
        void OnFontChanged() override {
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            autoNodeHeights_.clear();
            rowMetricsDirty_ = true;
            UIElement::OnFontChanged();
        }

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
        std::pair<TreeNode*, int> NodeOfContent(const UIElement* content) const {
            if (!content) return { nullptr, -1 };
            for (const auto& n : nodeContents_) {
                for (const auto& c : n.second) if (c.second.get() == content) return { n.first, c.first };
            }
            for (const auto& n : nodeContentCache_) {
                for (const auto& c : n.second) if (c.second.get() == content) return { n.first, c.first };
            }
            return { nullptr, -1 };
        }
        void DetachProviderNodeContents() {
            childrenView_.clear();
            childrenDirty_ = true;
            decltype(nodeContentCache_) detached;
            detached.swap(nodeContentCache_);
            for (auto& n : detached)
                for (auto& c : n.second) if (c.second) c.second->SetParent(nullptr);
        }
        void DetachAllNodeContents() {
            decltype(nodeContents_) detached;
            detached.swap(nodeContents_);
            DetachProviderNodeContents();
            for (auto& n : detached)
                for (auto& c : n.second) if (c.second) c.second->SetParent(nullptr);
        }
        void DetachSubtreeNodeContents(TreeNode* node) {
            childrenView_.clear();
            childrenDirty_ = true;
            if (!node) return;
            for (auto& child : node->children) DetachSubtreeNodeContents(child.get());
            auto detachRow = [this](TreeNode* key) {
                if (auto it = nodeContents_.find(key); it != nodeContents_.end()) {
                    for (auto& c : it->second) if (c.second) c.second->SetParent(nullptr);
                    nodeContents_.erase(it);
                }
                if (auto it = nodeContentCache_.find(key); it != nodeContentCache_.end()) {
                    for (auto& c : it->second) if (c.second) c.second->SetParent(nullptr);
                    nodeContentCache_.erase(it);
                }
                nodeRowHeights_.erase(key);
                autoNodeHeights_.erase(key);
            };
            detachRow(node);
        }
        std::shared_ptr<UIElement> ResolveNodeContent(const std::shared_ptr<TreeNode>& node, int column) {
            if (!node || column < 0 || column >= columnCount_) return nullptr;
            if (auto it = nodeContents_.find(node.get()); it != nodeContents_.end()) {
                if (auto c = it->second.find(column); c != it->second.end()) return c->second;
            }
            if (auto it = nodeContentCache_.find(node.get()); it != nodeContentCache_.end()) {
                if (auto c = it->second.find(column); c != it->second.end()) return c->second;
            }
            if (!nodeContentProvider_) return nullptr;
            std::shared_ptr<UIElement> content;
            try { content = nodeContentProvider_(node, column); } catch (...) { content.reset(); }
            if (!content) return nullptr;
            auto owner = NodeOfContent(content.get());
            if (owner.first && (owner.first != node.get() || owner.second != column)) return nullptr;
            if (content->GetParent() && content->GetParent() != this) return nullptr;
            content->SetParent(this);
            nodeContentCache_[node.get()][column] = content;
            return content;
        }
        UIElement* HitTestNodeContent(float x, float y) {
            if (!arrangedRect_.Contains(x, y)) return nullptr;
            float headerOffset = headerVisible_ ? headerHeight_ : 0.0f;
            if (headerVisible_ && y <= arrangedRect_.y + headerOffset) return nullptr;
            if (showVerticalScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_) return nullptr;
            if (showHorizontalScrollBar_ && y >= arrangedRect_.y + arrangedRect_.height - scrollBarWidth_) return nullptr;
            float relY = y - arrangedRect_.y - headerOffset + Snap(scrollOffsetY_);
            int vi = FindRowAtContentY(relY);
            int col = GetColumnIndexAtX(LocalToContentX(x));
            if (vi < 0 || vi >= (int)visibleNodes_.size() || col < 0 || col >= columnCount_) return nullptr;
            auto node = visibleNodes_[(size_t)vi];
            if (!node || !node->enabled) return nullptr;
            auto content = ResolveNodeContent(node, col);
            return content ? HitInteractiveDescendant(content.get(), x, y) : nullptr;
        }
        void SyncContentHover() {
            Window* w = GetWindow();
            UIElement* hovered = w ? w->GetHoveredElement() : nullptr;
            if (!hovered) return;
            for (UIElement* p = hovered; p; p = p->GetParent()) {
                if (p->GetParent() != this) continue;
                auto owner = NodeOfContent(p);
                if (owner.first) {
                    auto node = FindNode(owner.first);
                    if (node && hoveredNode_ != node) {
                        hoveredNode_ = node;
                        SetToolTip(node->tooltip);
                        RequestRepaint();
                    }
                }
                return;
            }
        }

        // Label 化：可见节点的单元格 Label 作为子元素进入 Window 合成/事件/裁剪流程（就地摆到滚动后的位置）
        void RequestAsyncNodeLabels(int first, int last) {
            if (asyncNodeLabelFailed_ || !asyncNodeLabelFetcher_ || first < 0 || last < first || visibleNodes_.empty()) return;
            int count = last - first + 1;
            if (count <= 0) return;
            const int preload = max(64, (count + 1) * 4);
            first = max(0, first - preload);
            last = min((int)visibleNodes_.size() - 1, last + preload);
            count = last - first + 1;
            if (asyncNodeLoading_ && !(last < asyncNodeFirst_ || first >= asyncNodeFirst_ + asyncNodeCount_)) return;
            bool allCached = true;
            for (int i = first; i <= last && allCached; ++i)
                if (asyncNodeLabelCache_.find(i) == asyncNodeLabelCache_.end()) allCached = false;
            if (allCached) return;
            asyncNodeFirst_ = first;
            asyncNodeCount_ = count;
            asyncNodeLoading_ = true;
            auto alive = asyncNodeAlive_;
            asyncNodeLabelFlow_.Start(AsyncOwner(alive),
                [fetch = asyncNodeLabelFetcher_, first = first, count = count, expectedCols = columnCount_](AsyncCancelToken token, AsyncProgress progress) {
                    auto batch = fetch(first, count, token, progress);
                    viewcore::ValidateAsyncCellBatch(batch, first, count, expectedCols);
                    return batch;
                },
                [this, alive](AsyncCellBatch batch) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    const int span = (int)batch.rows.size();
                    const int keepFirst = max(0, batch.first - span * 2);
                    const int keepLast = min((int)visibleNodes_.size() - 1, batch.first + span * 2);
                    for (auto it = asyncNodeLabelCache_.begin(); it != asyncNodeLabelCache_.end(); ) {
                        if (it->first < keepFirst || it->first > keepLast) it = asyncNodeLabelCache_.erase(it); else ++it;
                    }
                    for (size_t i = 0; i < batch.rows.size(); ++i)
                        asyncNodeLabelCache_[batch.first + (int)i] = std::move(batch.rows[i]);
                    asyncNodeLoading_ = false;
                    asyncNodeLabelFailed_ = false;
                    asyncNodeLabelError_.clear();
                    ++nodeLabelVersion_;
                    nodeLabelApplied_.clear();
                    childrenDirty_ = true;
                    lastVisibleCount_ = -1;
                    InvalidateLayout();
                    RequestRepaint();
                },
                [this, alive](std::exception_ptr error) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    asyncNodeLoading_ = false;
                    asyncNodeLabelFailed_ = true;
                    asyncNodeLabelError_ = viewcore::ExceptionMessage(error);
                    nodeLabelApplied_.clear();
                    ++nodeLabelVersion_;
                    childrenDirty_ = true;
                    lastVisibleCount_ = -1;
                    RequestRepaint();
                    AsyncLoadFailed(error);
                },
                {},
                [this, alive]() {
                    if (!alive->load()) return;
                    asyncNodeLoading_ = false;
                    RequestRepaint();
                });
        }

        void RefreshChildren() override {   // 只在 update/layout 阶段（UI 线程）调用；GetChildren 不再改树
            if (visibleDirty_ && updateSuspends_ == 0) BuildVisibleList();   // 防御：BeginUpdate 忘记配 EndUpdate 也能刷新
            EnsureRowMetrics();
            EnsureAutoMetrics();
            // 命中缓存：先用便宜字段筛（滚动/行高/缩进/列数/可见数/矩形），列布局用版本号判断，
            //   避免每帧重算列签名（列宽顺序敏感：交换两列宽度总和不变但每列 x 全变 → 用 version 覆盖）
            float sx = Snap(scrollOffsetX_), sy = Snap(scrollOffsetY_);
            if (!childrenDirty_ &&
                sx == lastScrollX_ && sy == lastScrollY_ &&
                rowHeight_ == lastRowHeight_ && columnCount_ == lastColCount_ && indent_ == lastIndent_ &&
                rowMetricsVersion_ == lastRowMetricsVersion_ &&
                (int)visibleNodes_.size() == lastVisibleCount_ &&
                arrangedRect_.x == lastArrX_ && arrangedRect_.y == lastArrY_ &&
                arrangedRect_.width == lastArrW_ && arrangedRect_.height == lastArrH_ &&
                columnLayoutVersion_ == lastColVersion_)
                return;
            childrenDirty_ = false;
            lastScrollX_ = sx; lastScrollY_ = sy; lastColVersion_ = columnLayoutVersion_;
            lastRowHeight_ = rowHeight_; lastColCount_ = columnCount_; lastIndent_ = indent_;
            lastRowMetricsVersion_ = rowMetricsVersion_;
            lastVisibleCount_ = (int)visibleNodes_.size();
            lastArrX_ = arrangedRect_.x; lastArrY_ = arrangedRect_.y;
            lastArrW_ = arrangedRect_.width; lastArrH_ = arrangedRect_.height;
            childrenView_.clear();
            if (visibleNodes_.empty() || columnCount_ <= 0) return;
            float headerOffset = headerVisible_ ? headerHeight_ : 0.0f;
            float viewportWidth = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0);
            float viewportHeight = arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);
            Rect contentClip(arrangedRect_.x, arrangedRect_.y + headerOffset, viewportWidth, viewportHeight - headerOffset);
            int firstVisible = FindFirstRowAtOrAfter(sy);
            int lastVisible = FindLastRowAtOrBefore(sy + viewportHeight - headerOffset);
            if (firstVisible < 0) firstVisible = 0;
            if (lastVisible > (int)visibleNodes_.size() - 1) lastVisible = (int)visibleNodes_.size() - 1;
            RequestAsyncNodeLabels(firstVisible, lastVisible);
            std::unordered_map<TreeNode*, std::unordered_set<int>> visibleProviderNodes;
            float colX = arrangedRect_.x - sx;
            for (int c = 0; c < columnCount_; ++c) {
                float colWidth = GetEffectiveColumnWidth(c);
                if (colWidth <= 0.0f) { colX += colWidth; continue; }
                bool colVisible = (colX + colWidth >= arrangedRect_.x) && (colX <= arrangedRect_.x + viewportWidth);
                if (colVisible) {
                    for (int i = firstVisible; i <= lastVisible; ++i) {
                        auto node = visibleNodes_[i];
                        if (!node) continue;
                        const float rowTop = GetRowTop(i);
                        const float rowHeight = VisibleRowHeight(i);
                        const float clipTop = ClipTopAt(i);
                        const float clipBottom = ClipBottomAt(i);
                        float itemY = arrangedRect_.y + headerOffset + rowTop - sy;
                        float rowClipTop = max(contentClip.y,
                            arrangedRect_.y + headerOffset + clipTop - sy);
                        float rowClipBottom = min(contentClip.y + contentClip.height,
                            arrangedRect_.y + headerOffset + clipBottom - sy);
                        if (rowClipBottom <= rowClipTop + 0.01f) continue;
                        float textLeft = colX + 8.0f;
                        if (c == 0) {
                            textLeft = GetFirstColDecor(node, colX + colWidth).textLeft;
                            float maxTextLeft = (colX + colWidth - 8.0f) - 20.0f;
                            if (textLeft > maxTextLeft) textLeft = maxTextLeft;
                            if (textLeft < colX + 2.0f) textLeft = colX + 2.0f;
                        }
                        float availW = (colX + colWidth - 8.0f) - textLeft;
                        if (availW < 20.0f) availW = 20.0f;
                        Rect rowClip(contentClip.x, rowClipTop, contentClip.width,
                            max(0.0f, rowClipBottom - rowClipTop));
                        if (auto content = ResolveNodeContent(node, c)) {
                            if (!nodeContents_.count(node.get()) ||
                                !nodeContents_[node.get()].count(c))
                                visibleProviderNodes[node.get()].insert(c);
                            float pl = nodeContentPadding_.left, pr = nodeContentPadding_.right;
                            float pt = nodeContentPadding_.top, pb = nodeContentPadding_.bottom;
                            Rect cr(textLeft + pl, itemY + pt,
                                max(0.0f, availW - pl - pr),
                                max(0.0f, rowHeight - pt - pb));
                            content->Measure(Size(cr.width, cr.height));
                            content->Arrange(cr);
                            content->SetClipRect(rowClip);
                            if (Window* w = GetWindow()) {
                                if (content->GetWindow() != w) {
                                    RefreshContentDescendants(content.get());
                                    content->AttachWindowRecursive(w);
                                }
                            }
                            childrenView_.push_back(content.get());
                            continue;
                        }
                        if (c >= (int)node->columns.size()) continue;
                        auto lb = node->columns[c];
                        if (!lb) continue;
                        if (asyncNodeLabelFetcher_) {
                            if (nodeLabelApplied_[lb.get()] != nodeLabelVersion_) {
                                PrepareNodeCellLabel(lb, node);
                                auto ait = asyncNodeLabelCache_.find(i);
                                ViewLabelData empty;
                                empty.text = asyncNodeLabelFailed_ ? asyncFailedText_ : asyncLoadingText_;
                                if (ait != asyncNodeLabelCache_.end() && c < (int)ait->second.size())
                                    ApplyViewLabel(*lb, ait->second[c]);
                                else
                                    ApplyViewLabel(*lb, empty);
                                nodeLabelApplied_[lb.get()] = nodeLabelVersion_;
                            }
                        }
                        else if (nodeLabelProvider_) {
                            if (nodeLabelApplied_[lb.get()] != nodeLabelVersion_) {
                                lb->ClearChildren();
                                lb->SetImage(nullptr);
                                lb->SetIcon(Icon::None);
                                PrepareNodeCellLabel(lb, node);
                                nodeLabelProvider_(node, c, *lb);
                                nodeLabelApplied_[lb.get()] = nodeLabelVersion_;
                            }
                        }
                        else {
                            PrepareNodeCellLabel(lb, node);
                        }
                        lb->Measure(Size(availW, rowHeight));
                        lb->Arrange(Rect(textLeft, itemY - max(3.0f, lb->GetBleed()), availW, rowHeight + max(3.0f, lb->GetBleed()) * 2.0f));
                        // 同时裁到视口与祖先展开揭示区：展开时逐行揭示，收起时不会先跳出来。
                        lb->SetClipRect(Rect(contentClip.x, rowClipTop, contentClip.width,
                            max(0.0f, rowClipBottom - rowClipTop)));
                        childrenView_.push_back(lb.get());
                    }
                }
                colX += colWidth;
            }
            // Provider content may own interactive descendants whose detach path
            // notifies the window. Collect evicted controls first and detach them
            // only after the cache itself is consistent again; mutating the parent
            // chain in the middle of an unordered_map erase loop can invalidate the
            // traversal when a descendant is currently focused or hovered.
            std::vector<std::shared_ptr<UIElement>> evictedContents;
            for (auto it = nodeContentCache_.begin(); it != nodeContentCache_.end(); ) {
                auto visible = visibleProviderNodes.find(it->first);
                if (visible == visibleProviderNodes.end()) {
                    for (auto& c : it->second) if (c.second) evictedContents.push_back(c.second);
                    it = nodeContentCache_.erase(it);
                    continue;
                }
                for (auto cit = it->second.begin(); cit != it->second.end(); ) {
                    if (!visible->second.count(cit->first)) {
                        if (cit->second) evictedContents.push_back(cit->second);
                        cit = it->second.erase(cit);
                    } else {
                        ++cit;
                    }
                }
                if (it->second.empty()) it = nodeContentCache_.erase(it);
                else ++it;
            }
            for (auto& content : evictedContents) if (content) content->SetParent(nullptr);
            AppendEditFlyoutAnchor();
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
        std::optional<D2D1_RECT_F> GetClipRect() const override {
            return D2D1::RectF(arrangedRect_.x - 2.0f, arrangedRect_.y - 2.0f,
                arrangedRect_.x + arrangedRect_.width + 2.0f, arrangedRect_.y + arrangedRect_.height + 2.0f);
        }
        mutable float lastScrollX_ = -1e30f, lastScrollY_ = -1e30f, lastRowHeight_ = -1e30f, lastIndent_ = -1e30f;
        unsigned long long columnLayoutVersion_ = 0;           // 列宽/列数变更时自增
        mutable unsigned long long lastColVersion_ = ~0ull;
        mutable float lastArrX_ = -1e30f, lastArrY_ = -1e30f, lastArrW_ = -1e30f, lastArrH_ = -1e30f;
        mutable int lastColCount_ = -1, lastVisibleCount_ = -1;
        mutable uint64_t lastRowMetricsVersion_ = ~0ull;

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;

            StyleSnapshot rootDefaults;
            rootDefaults.values[StyleTokens::BackgroundFill] =
                buttonMode_ ? StyleFill::None()
                            : StyleFill::Solid(Color::FromD2D(backgroundColor_));
            rootDefaults.values[StyleTokens::BorderColor] = Color::FromD2D(borderColor_);
            rootDefaults.values[StyleTokens::BorderWidth] = buttonMode_ ? 0.0f : 1.0f;
            rootDefaults.values[StyleTokens::CornerRadius] =
                StyleCorners(buttonMode_ ? 0.0f : 4.0f);
            rootDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot rootStyle = ResolveElementStyle(
                this, L"root", GetStyleState(), rootDefaults);
            const StyleCorners rootCorners = rootStyle.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(buttonMode_ ? 0.0f : 4.0f));
            PaintStyleFill(rt, arrangedRect_, rootCorners,
                rootStyle.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(Color::FromD2D(backgroundColor_))),
                rootStyle.GetFloat(StyleTokens::Opacity, 1.0f) *
                    GetEffectiveSurfaceOpacity(rootStyle));

            float viewportWidth = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0);
            float viewportHeight = arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);
            float headerOffset = headerVisible_ ? headerHeight_ : 0;

            D2D1_RECT_F clipRect = D2D1::RectF(arrangedRect_.x, arrangedRect_.y + headerOffset,
                arrangedRect_.x + viewportWidth, arrangedRect_.y + viewportHeight);
            ComPtr<ID2D1PathGeometry> _rgeo = CreateStyleRoundedGeometry(
                rt, arrangedRect_, rootCorners);
            bool _rl = false;
            if (_rgeo) {
                D2D1_LAYER_PARAMETERS _lp = D2D1::LayerParameters(D2D1::InfiniteRect(), _rgeo.Get(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                rt->PushLayer(&_lp, nullptr); _rl = true;
            }
            rt->PushAxisAlignedClip(clipRect, D2D1_ANTIALIAS_MODE_ALIASED);

            int firstVisible = FindFirstRowAtOrAfter(Snap(scrollOffsetY_));
            int lastVisible = FindLastRowAtOrBefore(
                Snap(scrollOffsetY_) + viewportHeight - headerOffset);
            lastVisible = min(lastVisible, (int)visibleNodes_.size() - 1);
            if (firstVisible < 0) firstVisible = 0;

            IDWriteTextFormat* fmt = GetFontFormat();
            FontSpec spec = GetEffectiveFontSpec();

            std::vector<float> colXPositions(columnCount_);
            float colX = ContentToLocalX(0.0f);
            for (int c = 0; c < columnCount_; ++c) {
                colXPositions[c] = colX;
                colX += GetEffectiveColumnWidth(c);
            }

            for (int i = firstVisible; i <= lastVisible && i < (int)visibleNodes_.size(); ++i) {
                auto node = visibleNodes_[i];
                if (!node) continue;

                const float rowTop = GetRowTop(i);
                const float rowHeight = VisibleRowHeight(i);
                const float clipTop = ClipTopAt(i);
                const float clipBottom = ClipBottomAt(i);
                float itemY = arrangedRect_.y + headerOffset + rowTop - Snap(scrollOffsetY_);
                float visibleTop = max(itemY,
                    arrangedRect_.y + headerOffset + clipTop - Snap(scrollOffsetY_));
                float visibleBottom = min(itemY + rowHeight,
                    arrangedRect_.y + headerOffset + clipBottom - Snap(scrollOffsetY_));
                if (visibleBottom <= visibleTop + 0.01f) continue;
                rt->PushAxisAlignedClip(D2D1::RectF(arrangedRect_.x, visibleTop,
                    arrangedRect_.x + viewportWidth, visibleBottom), D2D1_ANTIALIAS_MODE_ALIASED);
                D2D1_RECT_F rowRect = D2D1::RectF(arrangedRect_.x, itemY,
                    arrangedRect_.x + viewportWidth, itemY + rowHeight);

                bool isSel = node->selected || node == selectedNode_;

                bool hasCustomBg = (node->bgColor.a > 0.0f);
                const bool isHover = node == hoveredNode_;
                const bool isAlternate = alternatingRowColors_ && (i & 1);
                if (hasCustomBg || isSel || isHover || isAlternate) {
                    StyleState rowState = StyleState::Normal;
                    if (isSel) rowState |= StyleState::Selected;
                    if (isHover) rowState |= StyleState::Hover;
                    if (!node->enabled) rowState |= StyleState::Disabled;
                    if (node->expanded) rowState |= StyleState::Expanded;

                    StyleSnapshot rowDefaults;
                    rowDefaults.values[StyleTokens::RowBackgroundFill] =
                        hasCustomBg
                            ? StyleFill::Solid(Color::FromD2D(node->bgColor.ToD2D()))
                            : StyleFill::Inherit();
                    rowDefaults.values[StyleTokens::RowSelectedFill] =
                        StyleFill::Solid(Color::FromD2D(selectedColor_));
                    rowDefaults.values[StyleTokens::RowHoverFill] =
                        StyleFill::Solid(Color::FromD2D(hoverColor_));
                    rowDefaults.values[StyleTokens::RowAlternateFill] =
                        StyleFill::Solid(Color::FromD2D(alternateRowColor_));
                    rowDefaults.values[StyleTokens::TextColor] =
                        Color::FromD2D(textColor_);
                    rowDefaults.values[StyleTokens::CornerRadius] =
                        StyleCorners(buttonMode_ ? buttonCornerRadius_ : 0.0f);
                    rowDefaults.values[StyleTokens::Opacity] = 1.0f;
                    const wchar_t* rowPart = isAlternate && !isSel && !isHover
                        ? L"row.alternate" : L"row";
                    StyleSnapshot rowStyle = ResolveElementStyle(
                        this, rowPart, rowState, rowDefaults, i, -1);

                    StyleFill rowFill = hasCustomBg
                        ? rowStyle.GetFill(StyleTokens::RowBackgroundFill,
                            StyleFill::Solid(Color::FromD2D(node->bgColor.ToD2D())))
                        : StyleFill::Inherit();
                    if (isSel)
                        rowFill = rowStyle.GetFill(StyleTokens::RowSelectedFill,
                            StyleFill::Solid(Color::FromD2D(selectedColor_)));
                    else if (isHover)
                        rowFill = rowStyle.GetFill(StyleTokens::RowHoverFill,
                            StyleFill::Solid(Color::FromD2D(hoverColor_)));
                    else if (!hasCustomBg && isAlternate)
                        rowFill = rowStyle.GetFill(StyleTokens::RowAlternateFill,
                            StyleFill::Solid(Color::FromD2D(alternateRowColor_)));
                    const Rect paintedRow = buttonMode_
                        ? Rect(rowRect.left + 4.0f, rowRect.top + buttonSpacing_ * 0.5f,
                            max(0.0f, rowRect.right - rowRect.left - 8.0f),
                            max(1.0f, rowRect.bottom - rowRect.top - buttonSpacing_))
                        : Rect(rowRect.left, rowRect.top,
                            rowRect.right - rowRect.left, rowRect.bottom - rowRect.top);
                    PaintStyleFill(rt, paintedRow,
                        rowStyle.GetCorners(StyleTokens::CornerRadius,
                            StyleCorners(buttonMode_ ? buttonCornerRadius_ : 0.0f)),
                        rowFill, rowStyle.GetFloat(StyleTokens::Opacity, 1.0f));
                }

                D2D1_COLOR_F effTextColor = node->enabled ? textColor_ : D2D1::ColorF(0.6f, 0.6f, 0.6f, textColor_.a);

                for (int c = 0; c < columnCount_; ++c) {
                    float colWidth = GetEffectiveColumnWidth(c);
                    float cellX = colXPositions[c];
                    if (cellX + colWidth < arrangedRect_.x || cellX > arrangedRect_.x + viewportWidth) continue;

                    D2D1_RECT_F cellRect = D2D1::RectF(cellX, itemY, cellX + colWidth, itemY + rowHeight);
                    if (c == 0) {
                        float indentX = GetNodeTextStartX(node);
                        FirstColDecor dec = GetFirstColDecor(node, cellRect.right);

                        // 展开/折叠箭头
                        if (dec.triangle) {
                            if (!textBrush_) rt->CreateSolidColorBrush(effTextColor, textBrush_.GetAddressOf());
                            else textBrush_->SetColor(effTextColor);
                            if (textBrush_) {
                                const float progress = ExpandVisualProgress(node.get());
                                const float angle = progress * 1.57079632679f;
                                const float cs = cosf(angle), sn = sinf(angle);
                                auto rotated = [&](float x, float y) {
                                    return D2D1::Point2F(
                                        indentX - 6.0f + x * cs - y * sn,
                                        (cellRect.top + cellRect.bottom) * 0.5f + x * sn + y * cs);
                                };
                                const D2D1_POINT_2F a = rotated(-2.5f, -4.0f);
                                const D2D1_POINT_2F b = rotated(2.5f, 0.0f);
                                const D2D1_POINT_2F c = rotated(-2.5f, 4.0f);
                                rt->DrawLine(a, b, textBrush_.Get(), 1.5f);
                                rt->DrawLine(b, c, textBrush_.Get(), 1.5f);
                            }
                        }

                        float xCursor = indentX + 2.0f + indicatorWidth_ + 4.0f;

                        // 勾选框（复用 CheckBox 控件：蓝底渐显 + 对勾左→右绘制）
                        if (dec.check) {
                            float size = kNodeCheckBoxSize;
                            float cy = (cellRect.top + cellRect.bottom) / 2.0f;
                            D2D1_RECT_F cbRect = D2D1::RectF(xCursor, cy - size / 2.0f, xCursor + size, cy + size / 2.0f);
                            CheckBox::State cs = (node->checkState == TreeNode::CheckState::Checked) ? CheckBox::State::Checked
                                : (node->checkState == TreeNode::CheckState::PartiallyChecked) ? CheckBox::State::PartiallyChecked
                                : CheckBox::State::Unchecked;
                            CheckBox::DrawBox(rt, cbRect, GetCheckAnim(node), cs,
                                checkBoxColor_, checkMarkColor_, gridLineColor_, 4.0f, checkboxBrush_);
                            xCursor += size + 6.0f;
                        }

                        // 前置图标
                        if (dec.icon && fmt) {
                            if (!iconBrush_) rt->CreateSolidColorBrush(effTextColor, iconBrush_.GetAddressOf());
                            else iconBrush_->SetColor(effTextColor);
                            D2D1_RECT_F iconRect = D2D1::RectF(xCursor, cellRect.top, xCursor + 18.0f, cellRect.bottom);
                            rt->DrawText(node->icon.c_str(), (UINT32)node->icon.length(), fmt, iconRect, iconBrush_.Get());
                            xCursor += 20.0f;
                        }

                        // Label 化：第一列文本由 node->columns[0] 自己画（对齐/位置见 GetChildren）
                    }
                    else {
                        // Label 化：其它列文本由 node->columns[c] 自己画（对齐/位置见 GetChildren）
                    }
                }

                rt->PopAxisAlignedClip();
            }

            // 网格线最后统一绘制，避免被深浅行/选中背景覆盖
            if (showGrid_) {
                if (!gridLineBrush_) rt->CreateSolidColorBrush(gridLineColor_, gridLineBrush_.GetAddressOf());
                else gridLineBrush_->SetColor(gridLineColor_);
                if (gridLineBrush_) {
                    for (int c = 0; c < columnCount_; ++c) {
                        float gx = colXPositions[c];
                        if (gx >= arrangedRect_.x && gx <= arrangedRect_.x + viewportWidth)
                            rt->DrawLine(D2D1::Point2F(gx, arrangedRect_.y + headerOffset),
                                D2D1::Point2F(gx, arrangedRect_.y + viewportHeight), gridLineBrush_.Get(), 1.0f);
                    }
                    for (int i = firstVisible; i <= lastVisible && i < (int)visibleNodes_.size(); ++i) {
                        const float rowTop = GetRowTop(i);
                        const float rowHeight = VisibleRowHeight(i);
                        if (ClipBottomAt(i) + 0.01f < rowTop + rowHeight) continue;
                        float ly = arrangedRect_.y + headerOffset + rowTop + rowHeight - Snap(scrollOffsetY_);
                        rt->DrawLine(D2D1::Point2F(arrangedRect_.x, ly),
                            D2D1::Point2F(arrangedRect_.x + viewportWidth, ly), gridLineBrush_.Get(), 1.0f);
                    }
                }
            }

            if (marqueeActive_) {
                float vx0 = arrangedRect_.x + (min(pressStartCX_, marqueeCurCX_) - Snap(scrollOffsetX_));
                float vx1 = arrangedRect_.x + (max(pressStartCX_, marqueeCurCX_) - Snap(scrollOffsetX_));
                float vy0 = arrangedRect_.y + headerOffset + (min(pressStartCY_, marqueeCurCY_) - Snap(scrollOffsetY_));
                float vy1 = arrangedRect_.y + headerOffset + (max(pressStartCY_, marqueeCurCY_) - Snap(scrollOffsetY_));
                if (!marqueeFillBrush_) rt->CreateSolidColorBrush(D2D1::ColorF(0.20f, 0.55f, 0.90f, 0.18f), marqueeFillBrush_.GetAddressOf());
                if (!marqueeBorderBrush_) rt->CreateSolidColorBrush(D2D1::ColorF(0.0f, 0.47f, 0.84f, 0.95f), marqueeBorderBrush_.GetAddressOf());
                D2D1_RECT_F mr = D2D1::RectF(vx0, vy0, vx1, vy1);
                if (marqueeFillBrush_) rt->FillRectangle(mr, marqueeFillBrush_.Get());
                if (marqueeBorderBrush_) rt->DrawRectangle(mr, marqueeBorderBrush_.Get(), 2.0f);
            }

            rt->PopAxisAlignedClip();

            // 指示条独立于选中行绘制，才能跨行连续移动；放在选中行内部时坐标
            // 永远跟着新行，Y 轴动画实际不可见。
            if (selectedNode_ && indicatorInitialized_ && GetVisibleIndex(selectedNode_) >= 0) {
                const int selectedVisible = GetVisibleIndex(selectedNode_);
                const float selectedVisualHeight = max(1.0f,
                    VisibleRowHeight(selectedVisible) - (buttonMode_ ? buttonSpacing_ : 0.0f));
                const float h = selectedVisualHeight * indicatorHeightRatio_;
                const float top = arrangedRect_.y + headerOffset + indicatorY_ - Snap(scrollOffsetY_)
                    + (buttonMode_ ? buttonSpacing_ * 0.5f : 0.0f)
                    + (selectedVisualHeight - h) * 0.5f;
                StyleSnapshot indicatorDefaults;
                indicatorDefaults.values[StyleTokens::IndicatorFill] = Color::FromD2D(indicatorColor_);
                StyleSnapshot indicatorStyle = ResolveElementStyle(
                    this, L"indicator", StyleState::Selected, indicatorDefaults,
                    GetVisibleIndex(selectedNode_), -1);
                const Color color = indicatorStyle.GetColor(
                    StyleTokens::IndicatorFill, Color::FromD2D(indicatorColor_));
                if (!indicatorBrush_) rt->CreateSolidColorBrush(color.ToD2D(), indicatorBrush_.GetAddressOf());
                else indicatorBrush_->SetColor(color.ToD2D());
                if (indicatorBrush_) {
                    const D2D1_RECT_F indicatorRect =
                        D2D1::RectF(indicatorX_, top, indicatorX_ + indicatorWidth_, top + h);
                    rt->FillRoundedRectangle(
                        D2D1::RoundedRect(indicatorRect, indicatorWidth_ * 0.5f, indicatorWidth_ * 0.5f),
                        indicatorBrush_.Get());
                }
            }

            if (headerVisible_) DrawHeader(rt, viewportWidth);   // 表头在内容之后绘制，避免被行覆盖
            if (_rl) rt->PopLayer();

            if (showVerticalScrollBar_) DrawVerticalScrollBar(rt, viewportHeight, headerOffset);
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
                if (UIElement* content = HitTestNodeContent(x, y)) return content;
                return this;
            }
            return nullptr;
        }

        void OnMouseMove(float x, float y) override {
            auto _rg = RenderGuard();
            MouseMove.Fire(x, y);
            if (isResizingColumn_) {
                float dx = x - resizeStartMouseX_;
                float newWidth = max(DefaultMinColumnWidth, resizeStartColumnWidth_ + dx);
                SetColumnWidth(resizeColumnIndex_, newWidth);
                return;
            }
            if (isDraggingVertical_) {
                HandleVerticalScrollDrag(y);
                return;
            }
            if (isDraggingHorizontal_) {
                HandleHorizontalScrollDrag(x);
                return;
            }
            if (pressActive_ && marqueeEnabled_ && (GetKeyState(VK_LBUTTON) & 0x8000)) {
                float ho = headerVisible_ ? headerHeight_ : 0;
                float cx = LocalToContentX(x);
                float cy = y - arrangedRect_.y - ho + Snap(scrollOffsetY_);
                if (!marqueeActive_ && (fabs(cx - pressStartCX_) > 4.0f || fabs(cy - pressStartCY_) > 4.0f)) {
                    marqueeActive_ = true;
                    for (auto& r : roots_) SetSelectedRecursive(r, false);
                    selectedNode_ = nullptr;          // 框选出现后清除当前选中，避免歧义
                    UpdateIndicatorTarget();
                    EmitMultiSelection();
                }
                if (marqueeActive_) {
                    pendingEnsureNode_.reset();
                    marqueeCurCX_ = cx;
                    marqueeCurCY_ = cy;
                    float top = arrangedRect_.y + ho;
                    float bottom = arrangedRect_.y + arrangedRect_.height;
                    if (y < top + 10.0f) targetScrollOffsetY_ = clamp(targetScrollOffsetY_ - 14.0f, 0.0f, maxScrollY_);
                    else if (y > bottom - 10.0f) targetScrollOffsetY_ = clamp(targetScrollOffsetY_ + 14.0f, 0.0f, maxScrollY_);
                    ApplyMarqueeSelection();
                    RequestRepaint();
                    return;
                }
            }
            auto prevNode = hoveredNode_;
            bool prevVH = isVerticalHovered_, prevHH = isHorizontalHovered_;
            if (!arrangedRect_.Contains(x, y)) {
                hoveredNode_ = nullptr;
                isVerticalHovered_ = false;
                isHorizontalHovered_ = false;
                SetCursor(LoadCursor(nullptr, IDC_ARROW));
                RequestHoverDamage(prevNode);
                if (isVerticalHovered_ != prevVH) RequestVerticalScrollDamage();
                if (isHorizontalHovered_ != prevHH) RequestHorizontalScrollDamage();
                return;
            }

            isVerticalHovered_ = (showVerticalScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_);
            isHorizontalHovered_ = (showHorizontalScrollBar_ && y >= arrangedRect_.y + arrangedRect_.height - scrollBarWidth_);

            float headerOffset = headerVisible_ ? headerHeight_ : 0;
            if (headerVisible_ && y <= arrangedRect_.y + headerOffset) {
                float relX = LocalToContentX(x);
                float colX = 0;
                bool nearBoundary = false;
                for (int c = 0; c < columnCount_ - 1; ++c) {
                    float colWidth = GetEffectiveColumnWidth(c);
                    float boundaryX = colX + colWidth;
                    if (fabs(relX - boundaryX) <= DefaultColumnResizeHitWidth / 2.0f) {
                        nearBoundary = true;
                        break;
                    }
                    colX += colWidth;
                }
                if (nearBoundary) SetCursor(LoadCursor(nullptr, IDC_SIZEWE));
                else SetCursor(LoadCursor(nullptr, IDC_ARROW));
                hoveredNode_ = nullptr;
                SetToolTip(std::wstring());
                RequestHoverDamage(prevNode);
                if (isVerticalHovered_ != prevVH) RequestVerticalScrollDamage();
                if (isHorizontalHovered_ != prevHH) RequestHorizontalScrollDamage();
                return;
            }
            else {
                SetCursor(LoadCursor(nullptr, IDC_ARROW));
            }

            float relY = y - arrangedRect_.y - headerOffset + Snap(scrollOffsetY_);
            int idx = FindRowAtContentY(relY);
            if (idx >= 0 && idx < (int)visibleNodes_.size())
                hoveredNode_ = visibleNodes_[idx];
            else
                hoveredNode_ = nullptr;
            SetToolTip(hoveredNode_ ? hoveredNode_->tooltip : std::wstring());
            if (hoveredNode_ != prevNode) {
                RequestHoverDamage(prevNode);
                RequestHoverDamage(hoveredNode_);
            }
            if (isVerticalHovered_ != prevVH) RequestVerticalScrollDamage();
            if (isHorizontalHovered_ != prevHH) RequestHorizontalScrollDamage();
        }

        void OnMouseDown(float x, float y) override {
            auto _rg = RenderGuard();
            MouseDown.Fire(x, y);
            if (!arrangedRect_.Contains(x, y)) return;

            float headerOffset = headerVisible_ ? headerHeight_ : 0;

            if (headerVisible_ && y <= arrangedRect_.y + headerOffset) {
                float relX = LocalToContentX(x);
                float colX = 0;
                for (int c = 0; c < columnCount_ - 1; ++c) {
                    float colWidth = GetEffectiveColumnWidth(c);
                    float boundaryX = colX + colWidth;
                    if (fabs(relX - boundaryX) <= DefaultColumnResizeHitWidth / 2.0f) {
                        isResizingColumn_ = true;
                        resizeColumnIndex_ = c;
                        resizeStartMouseX_ = x;
                        resizeStartColumnWidth_ = colWidth;
                        return;
                    }
                    colX += colWidth;
                }
                int hdrCol = GetColumnIndexAtX(relX);
                if (hdrCol >= 0 && hdrCol < columnCount_) {
                    HeaderClicked(hdrCol);
                    if (sortingEnabled_) ToggleSort(hdrCol);
                }
                return;
            }

            if (showVerticalScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_) {
                float trackY = arrangedRect_.y + headerOffset;
                float trackHeight = arrangedRect_.height - headerOffset - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);
                float thumbLength = max(scrollBarMinLength_, trackHeight * (trackHeight / (maxScrollY_ + trackHeight)));
                float thumbY = trackY + (trackHeight - thumbLength) * (Snap(scrollOffsetY_) / maxScrollY_);
                D2D1_RECT_F thumbRect = D2D1::RectF(arrangedRect_.x + arrangedRect_.width - scrollBarWidth_, thumbY,
                    arrangedRect_.x + arrangedRect_.width, thumbY + thumbLength);
                if (y >= thumbRect.top && y <= thumbRect.bottom) {
                    pendingEnsureNode_.reset();
                    isDraggingVertical_ = true;
                    dragStartMouseY_ = y;
                    dragStartScrollY_ = scrollOffsetY_;
                    return;
                }
                else {
                    pendingEnsureNode_.reset();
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

            if (headerVisible_ && y <= arrangedRect_.y + headerOffset) return;

            float relY = y - arrangedRect_.y - headerOffset + Snap(scrollOffsetY_);
            int idx = FindRowAtContentY(relY);
            auto nodeAt = (idx >= 0 && idx < (int)visibleNodes_.size()) ? visibleNodes_[idx] : nullptr;
            const int columnAt = GetColumnIndexAtX(LocalToContentX(x));
            if (nodeAt) {
                lastClickCol_ = columnAt >= 0 ? columnAt : 0;
                // 命中区与 Draw 的箭头可见条件一致：根节点在 rootDecorated_=false 时不显示箭头，也不响应点击
                if (HasChildren(nodeAt) && (nodeAt->depth > 0 || rootDecorated_)) {
                    float indentX = GetNodeTextStartX(nodeAt);
                    if (x >= indentX - kNodeBaseIndent && x <= indentX) { ToggleNode(nodeAt); return; }
                }
                if (nodeAt->checkable) {
                    float indentX = GetNodeTextStartX(nodeAt);
                    float cbX = indentX + 2.0f + indicatorWidth_ + 4.0f;
                    float cy = arrangedRect_.y + headerOffset + GetRowTop(idx) - Snap(scrollOffsetY_) + VisibleRowHeight(idx) / 2.0f;
                    if (x >= cbX && x <= cbX + kNodeCheckBoxSize && y >= cy - kNodeCheckBoxSize / 2.0f && y <= cy + kNodeCheckBoxSize / 2.0f) {
                        auto st = (nodeAt->checkState == TreeNode::CheckState::Checked)
                            ? TreeNode::CheckState::Unchecked : TreeNode::CheckState::Checked;
                        SetNodeCheckState(nodeAt, st);
                        return;
                    }
                }
            }

            // 记录拖拽起点（内容坐标，用于框选）
            pressActive_ = true;
            marqueeActive_ = false;
            pressStartCX_ = LocalToContentX(x);
            pressStartCY_ = y - arrangedRect_.y - headerOffset + Snap(scrollOffsetY_);
            marqueeCurCX_ = pressStartCX_;
            marqueeCurCY_ = pressStartCY_;

            if (nodeAt) {
                DWORD now = GetTickCount();
                bool isDouble = (now - lastClickTick_ < GetDoubleClickTime() && lastClickIndex_ == idx);
                lastClickTick_ = now;
                lastClickIndex_ = idx;

                bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
                bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
                auto previousSelection = CurrentSelectedNodeSet();
                if (selectionMode_ == SelectionMode::Single) {
                    SetSelectedNode(nodeAt);
                }
                else if (selectionMode_ == SelectionMode::Multi) {
                    ToggleNodeSelection(nodeAt);
                }
                else {   // Extended
                    if (ctrl) {
                        ToggleNodeSelection(nodeAt);
                    }
                    else if (shift && selectedNode_) {
                        int a = GetVisibleIndex(selectedNode_);
                        int b = idx;
                        if (a >= 0) {
                            if (a > b) std::swap(a, b);
                            for (auto& r : roots_) SetSelectedRecursive(r, false);
                            for (int k = a; k <= b && k < (int)visibleNodes_.size(); ++k)
                                if (visibleNodes_[k]) visibleNodes_[k]->selected = true;
                            EmitMultiSelection();
                            RequestRepaint();
                        }
                    }
                    else {
                        for (auto& r : roots_) SetSelectedRecursive(r, false);
                        SetSelectedNode(nodeAt);
                    }
                }

                SyncNodeChecksWithSelection(previousSelection);
                NodeClicked(nodeAt);
                if (isDouble) {
                    ItemDoubleClicked(nodeAt);
                    if (HasDataEditTrigger(editTriggers_, DataEditTriggers::DoubleClick))
                        BeginEdit(nodeAt, lastClickCol_);
                }
            }
        }

        void OnMouseUp(float x, float y) override {
            auto _rg = RenderGuard();
            MouseUp.Fire(x, y);
            if (marqueeActive_) {
                marqueeActive_ = false;
                pressActive_ = false;
                RequestRepaint();
                return;
            }
            pressActive_ = false;
            if (isResizingColumn_) {
                isResizingColumn_ = false;
                RequestRepaint();
                return;
            }
            if (isDraggingVertical_) { isDraggingVertical_ = false; RequestRepaint(); return; }
            if (isDraggingHorizontal_) { isDraggingHorizontal_ = false; RequestRepaint(); return; }
        }

        void OnMouseEnter() override { MouseEnter.Fire(); }

        void OnMouseLeave() override {
            auto previousNode = hoveredNode_;
            const bool previousVH = isVerticalHovered_, previousHH = isHorizontalHovered_;
            hoveredNode_ = nullptr;
            isVerticalHovered_ = false;
            isHorizontalHovered_ = false;
            SetToolTip(std::wstring());
            SetCursor(LoadCursor(nullptr, IDC_ARROW));
            MouseLeave.Fire();
            RequestHoverDamage(previousNode);
            if (previousVH) RequestVerticalScrollDamage();
            if (previousHH) RequestHorizontalScrollDamage();
        }

        bool OnMouseWheel(float deltaX, float deltaY) override {
            CancelEditForModelChange();
            if (deltaY != 0) pendingEnsureNode_.reset();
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
                BeginEdit(selectedNode_, lastClickCol_)) return;
            if (!edit_->IsEditing() && key == VK_RETURN &&
                HasDataEditTrigger(editTriggers_, DataEditTriggers::Enter) &&
                BeginEdit(selectedNode_, lastClickCol_)) return;
            if (!IsFocusable() || visibleNodes_.empty()) return;
            int idx = GetVisibleIndex(selectedNode_);
            switch (key) {
            case VK_UP:
                // 从 -1/0 上移回绕到末行（与 ListView 行为一致）
                SetSelectedNode(visibleNodes_[idx <= 0 ? (int)visibleNodes_.size() - 1 : idx - 1]);
                break;
            case VK_DOWN:
                SetSelectedNode(visibleNodes_[idx >= (int)visibleNodes_.size() - 1 ? 0 : idx + 1]);
                break;
            case VK_RIGHT:
                if (selectedNode_ && HasChildren(selectedNode_) && !selectedNode_->expanded)
                    ExpandNode(selectedNode_, true);
                break;
            case VK_LEFT:
                if (selectedNode_ && selectedNode_->expanded)
                    ExpandNode(selectedNode_, false);
                else if (selectedNode_) {
                    if (auto parentShared = selectedNode_->parent.lock()) SetSelectedNode(parentShared);
                }
                break;
            case VK_HOME:
                if (!visibleNodes_.empty()) SetSelectedNode(visibleNodes_.front());
                break;
            case VK_END:
                if (!visibleNodes_.empty()) SetSelectedNode(visibleNodes_.back());
                break;
            default:
                break;
            }
            KeyDown.Fire(key, lParam);
        }

        void OnFocus() override { RequestRepaint(); Focused.Fire(); }
        void OnBlur() override { RequestRepaint(); Blurred.Fire(); }

        void UpdateAnimation(float deltaTime) override {
            if (fabs(targetScrollOffsetY_ - scrollOffsetY_) > 0.1f) {
                scrollOffsetY_ += (targetScrollOffsetY_ - scrollOffsetY_) * min(1.0f, scrollAnimationSpeed_ * deltaTime);
                if (fabs(targetScrollOffsetY_ - scrollOffsetY_) <= 0.1f) scrollOffsetY_ = targetScrollOffsetY_;
                RequestRepaint();
            }
            else scrollOffsetY_ = targetScrollOffsetY_;

            if (fabs(targetScrollOffsetX_ - scrollOffsetX_) > 0.1f) {
                scrollOffsetX_ += (targetScrollOffsetX_ - scrollOffsetX_) * min(1.0f, scrollAnimationSpeed_ * deltaTime);
                if (fabs(targetScrollOffsetX_ - scrollOffsetX_) <= 0.1f) scrollOffsetX_ = targetScrollOffsetX_;
                RequestRepaint();
            }
            else scrollOffsetX_ = targetScrollOffsetX_;

            if (indicatorInitialized_) {
                if (indicatorMotion_ == IndicatorMotion::Vertical) {
                    // 与 ListView 相同的 Y 轴指数缓动。
                    const float lerpFactor = 1.0f - exp(-deltaTime * indicatorAnimSpeed_);
                    indicatorY_ += (targetIndicatorY_ - indicatorY_) * lerpFactor;
                    if (fabs(indicatorY_ - targetIndicatorY_) < 0.01f)
                        indicatorY_ = targetIndicatorY_;
                    indicatorX_ = targetIndicatorX_;
                    RequestRepaint();
                }
                else if (indicatorMotion_ == IndicatorMotion::Horizontal) {
                    indicatorY_ = targetIndicatorY_;
                    const float speed = max(1.0f, indicatorAnimSpeed_);
                    const float hold = 0.85f / speed;
                    const float duration = 2.4f / speed;
                    indicatorHorizontalElapsed_ += max(0.0f, deltaTime);
                    const float t = clamp(
                        (indicatorHorizontalElapsed_ - hold) / max(0.001f, duration), 0.0f, 1.0f);
                    constexpr float kDecelStart = 0.72f;
                    float eased = t;
                    if (t > kDecelStart) {
                        const float u = (t - kDecelStart) / (1.0f - kDecelStart);
                        const float decel = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f + u);
                        eased = kDecelStart + (1.0f - kDecelStart) * decel;
                    }
                    indicatorHorizontalProgress_ = eased;
                    indicatorX_ = indicatorHorizontalStart_ +
                        (targetIndicatorX_ - indicatorHorizontalStart_) * eased;
                    if (t >= 1.0f) {
                        indicatorX_ = targetIndicatorX_;
                        indicatorHorizontalProgress_ = 1.0f;
                        indicatorMotion_ = IndicatorMotion::Snap;
                    }
                    RequestRepaint();
                }
                else {
                    indicatorX_ = targetIndicatorX_;
                    indicatorY_ = targetIndicatorY_;
                }
            }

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
            ConvergeValue(scrollOffsetX_, targetScrollOffsetX_, 0.1f);
            ConvergeValue(scrollOffsetY_, targetScrollOffsetY_, 0.1f);
            // 末尾添加强制收敛
            const float eps = 0.1f;
            if (fabs(scrollOffsetX_ - targetScrollOffsetX_) < eps) scrollOffsetX_ = targetScrollOffsetX_;
            if (fabs(scrollOffsetY_ - targetScrollOffsetY_) < eps) scrollOffsetY_ = targetScrollOffsetY_;

            // 展开/折叠：用独立进度驱动子树高度和裁剪揭示，允许反向时从当前位置接续。
            if (!expandAnim_.empty()) {
                bool layoutChanged = false;
                bool rebuildVisible = false;
                const float step = expandAnimationDuration_ > 0.001f
                    ? max(0.0f, deltaTime) / expandAnimationDuration_ : 1.0f;
                for (auto it = expandAnim_.begin(); it != expandAnim_.end();) {
                    auto node = it->second.node.lock();
                    if (!node) {
                        it = expandAnim_.erase(it);
                        layoutChanged = true;
                        continue;
                    }
                    const float target = node->expanded ? 1.0f : 0.0f;
                    float next = it->second.progress;
                    if (next < target) next = min(target, next + step);
                    else if (next > target) next = max(target, next - step);
                    if (fabs(next - target) <= 0.0001f) {
                        const bool collapsed = !node->expanded;
                        it = expandAnim_.erase(it);
                        layoutChanged = true;
                        if (collapsed) rebuildVisible = true;
                    }
                    else {
                        it->second.progress = next;
                        layoutChanged = true;
                        ++it;
                    }
                }
                expandAnimationActive_ = !expandAnim_.empty();
                if (rebuildVisible) BuildVisibleList();
                else if (layoutChanged) {
                    RebuildRowLayout();
                    UpdateScrollInfo();
                    UpdateIndicatorTarget();
                    childrenDirty_ = true;
                }
                if (layoutChanged) RequestRepaint();
            }

            // 勾选动画
            bool checkAnim = false;
            for (auto& kv : checkAnim_) {
                if (!kv.first) continue;
                float t = (kv.first->checkState == TreeNode::CheckState::Unchecked) ? 0.0f : 1.0f;
                if (fabs(t - kv.second) > 0.001f) {
                    kv.second += (t - kv.second) * min(1.0f, indicatorAnimSpeed_ * deltaTime);
                    if (fabs(t - kv.second) <= 0.001f) kv.second = t;
                    checkAnim = true;
                }
            }
            if (checkAnim) RequestRepaint();
            for (UIElement* child : childrenView_) if (child) child->TickAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            return fabs(targetScrollOffsetX_ - scrollOffsetX_) > 0.1f ||
                fabs(targetScrollOffsetY_ - scrollOffsetY_) > 0.1f ||
                (indicatorInitialized_ &&
                    (fabs(indicatorY_ - targetIndicatorY_) > 0.01f ||
                     fabs(indicatorX_ - targetIndicatorX_) > 0.01f)) ||
                AnyCheckAnimActive() ||
                (isVerticalHovered_ && verticalScrollHoverProgress_ < 1.0f) ||
                (!isVerticalHovered_ && verticalScrollHoverProgress_ > 0.0f) ||
                (isHorizontalHovered_ && horizontalScrollHoverProgress_ < 1.0f) ||
                (!isHorizontalHovered_ && horizontalScrollHoverProgress_ > 0.0f) ||
                expandAnimationActive_;
        }

        bool OnContextMenu(float x, float y) override {
            auto _rg = RenderGuard();
            auto node = GetNodeAtY(y);
            if (node) {
                lastContextNode_ = node;
                int col = GetColumnIndexAtX(LocalToContentX(x));
                ItemRightClicked(node, col == 0);
            }
            return false;   // 继续弹出默认右键菜单（若设置了 SetContextMenu）
        }
        std::shared_ptr<TreeNode> GetContextNode() const { return lastContextNode_; }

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
            checkboxBrush_.Reset();
            iconBrush_.Reset();
            marqueeFillBrush_.Reset();
            marqueeBorderBrush_.Reset();
            for (auto& n : nodeContents_)
                for (auto& c : n.second) if (c.second) c.second->ReleaseDeviceResourcesRecursive();
            for (auto& n : nodeContentCache_)
                for (auto& c : n.second) if (c.second) c.second->ReleaseDeviceResourcesRecursive();
            {   // 单元格文本是 TreeNode::columns 里的真实 Label，不在 GetChildren() 里 → 递归释放
                std::function<void(const std::shared_ptr<TreeNode>&)> rel = [&](const std::shared_ptr<TreeNode>& nd) {
                    if (!nd) return;
                    for (auto& c : nd->columns) if (c) c->ReleaseDeviceResourcesRecursive();
                    for (auto& ch : nd->children) rel(ch);
                };
                for (auto& r : roots_) rel(r);
            }
            UIElement::ReleaseDeviceResources();
        }

    private:
        struct AsyncNodeChildrenState {
            bool loading = false;
            bool loaded = false;
            bool failed = false;
            bool expandChildrenOnLoad = false;
            int expandToDepthOnLoad = -1;
            viewcore::FetchFlow<std::vector<AsyncTreeNodeData>> flow;
        };
        void CancelAsyncNodeChildLoads(bool clear) {
            for (auto& entry : asyncNodeChildren_) {
                auto& state = entry.second;
                if (!state) continue;
                state->flow.Cancel();
                state->loading = false;
                state->failed = false;
            }
            if (clear) asyncNodeChildren_.clear();
        }
        void CancelAsyncNodeChildLoadSubtree(const std::shared_ptr<TreeNode>& node) {
            if (!node) return;
            auto it = asyncNodeChildren_.find(node.get());
            if (it != asyncNodeChildren_.end()) {
                if (it->second) it->second->flow.Cancel();
                asyncNodeChildren_.erase(it);
            }
            for (const auto& child : node->children) CancelAsyncNodeChildLoadSubtree(child);
        }
        void ResetAsyncNodeChildLoad(const std::shared_ptr<TreeNode>& node) {
            if (!node) return;
            auto it = asyncNodeChildren_.find(node.get());
            if (it == asyncNodeChildren_.end() || !it->second) return;
            it->second->flow.Cancel();
            it->second->loading = false;
            it->second->loaded = false;
            it->second->failed = false;
            it->second->expandChildrenOnLoad = false;
            it->second->expandToDepthOnLoad = -1;
        }
        void StartExpandedAsyncNodeLoads(const std::shared_ptr<TreeNode>& node) {
            if (!node) return;
            if (node->expanded) RequestAsyncNodeChildren(node);
            for (const auto& child : node->children) StartExpandedAsyncNodeLoads(child);
        }
        void RequestAsyncNodeChildren(const std::shared_ptr<TreeNode>& node,
                                      bool expandChildrenOnLoad = false,
                                      int expandToDepthOnLoad = -1) {
            if (!node || !asyncLazyLoader_ || !FindNode(node.get()) ||
                (node->hasChildrenHinted && !node->hasChildren))
                return;
            auto& state = asyncNodeChildren_[node.get()];
            if (!state) state = std::make_shared<AsyncNodeChildrenState>();
            state->expandChildrenOnLoad = state->expandChildrenOnLoad || expandChildrenOnLoad;
            state->expandToDepthOnLoad = max(state->expandToDepthOnLoad, expandToDepthOnLoad);
            if (state->loading || state->loaded) return;

            state->loading = true;
            state->failed = false;
            TreeNode* key = node.get();
            void* parentUserData = node->userData;
            const auto fetcher = asyncLazyLoader_;
            const auto alive = asyncNodeAlive_;
            const std::weak_ptr<TreeNode> weakNode = node;
            const std::weak_ptr<AsyncNodeChildrenState> weakState = state;
            state->flow.Start(AsyncOwner(alive),
                [fetcher, parentUserData](AsyncCancelToken token, AsyncProgress) {
                    token.ThrowIfCancellationRequested();
                    auto children = fetcher(parentUserData, token);
                    token.ThrowIfCancellationRequested();
                    return children;
                },
                [this, alive, key, weakNode, weakState](std::vector<AsyncTreeNodeData> children) {
                    if (!alive->load(std::memory_order_acquire)) return;
                    auto currentState = weakState.lock();
                    if (!currentState) return;
                    auto parent = weakNode.lock();
                    auto _rg = RenderGuard();
                    auto mapIt = asyncNodeChildren_.find(key);
                    if (mapIt == asyncNodeChildren_.end() || mapIt->second != currentState) return;
                    currentState->loading = false;
                    currentState->failed = false;
                    if (!parent || !FindNode(parent.get())) {
                        currentState->loaded = false;
                        asyncNodeChildren_.erase(key);
                        return;
                    }
                    currentState->loaded = true;
                    const bool expandChildren = currentState->expandChildrenOnLoad;
                    const int expandToDepth = currentState->expandToDepthOnLoad;
                    currentState->expandChildrenOnLoad = false;
                    currentState->expandToDepthOnLoad = -1;
                    parent->hasChildrenHinted = true;
                    parent->hasChildren = !children.empty();
                    std::vector<std::shared_ptr<TreeNode>> added;
                    added.reserve(children.size());
                    BeginUpdate();
                    for (const auto& childData : children) {
                        auto child = AddChild(parent, childData.columns);
                        if (!child) continue;
                        if (expandChildren || (expandToDepth >= 0 && child->depth < expandToDepth))
                            child->expanded = true;
                        child->userData = childData.userData;
                        child->hasChildrenHinted = true;
                        child->hasChildren = childData.hasChildren;
                        added.push_back(child);
                    }
                    EndUpdate();
                    for (const auto& child : added)
                        if (child->expanded)
                            RequestAsyncNodeChildren(child, expandChildren, expandToDepth);
                    RequestRepaint();
                    NodeChildrenLoaded(parent);
                },
                [this, alive, key, weakNode, weakState](std::exception_ptr error) {
                    if (!alive->load(std::memory_order_acquire)) return;
                    auto currentState = weakState.lock();
                    if (!currentState) return;
                    auto parent = weakNode.lock();
                    auto _rg = RenderGuard();
                    auto mapIt = asyncNodeChildren_.find(key);
                    if (mapIt == asyncNodeChildren_.end() || mapIt->second != currentState) return;
                    currentState->loading = false;
                    currentState->failed = true;
                    if (!parent || !FindNode(parent.get())) {
                        asyncNodeChildren_.erase(key);
                        return;
                    }
                    RequestRepaint();
                    NodeChildrenFailed(parent, error);
                },
                {},
                [weakState]() {
                    if (auto currentState = weakState.lock()) currentState->loading = false;
                });
            RequestRepaint();
        }
        uint64_t AutoRowLayoutSignature() const {
            uint64_t s = 1469598103934665603ull;
            auto mix = [&](uint64_t v) { s = (s ^ v) * 1099511628211ull; };
            auto fb = [](float f) { uint32_t u; std::memcpy(&u, &f, sizeof(u)); return (uint64_t)u; };
            mix(fb(arrangedRect_.width));
            mix(fb(headerVisible_ ? headerHeight_ : 0.0f));
            mix((uint64_t)columnCount_);
            for (int c = 0; c < columnCount_; ++c) mix(fb(GetEffectiveColumnWidth(c)));
            return s;
        }
        std::shared_ptr<Label> ResolveNodeMeasureLabel(
            int visibleIndex, const std::shared_ptr<TreeNode>& node, int column) {
            if (!node || column < 0 || column >= columnCount_) return nullptr;
            const bool generated = asyncNodeLabelFetcher_ || nodeLabelProvider_;
            if (!generated) {
                if (column >= (int)node->columns.size()) return nullptr;
                auto label = node->columns[(size_t)column];
                if (label) PrepareNodeCellLabel(label, node);
                return label;
            }
            if (!autoSizeProbe_) autoSizeProbe_ = std::make_shared<Label>();
            auto& probe = *autoSizeProbe_;
            probe.ClearChildren();
            probe.SetImage(nullptr);
            probe.SetIcon(Icon::None);
            PrepareNodeCellLabel(autoSizeProbe_, node);
            if (asyncNodeLabelFetcher_) {
                auto it = asyncNodeLabelCache_.find(visibleIndex);
                ViewLabelData empty;
                empty.text = asyncNodeLabelFailed_ ? asyncFailedText_ : asyncLoadingText_;
                if (it != asyncNodeLabelCache_.end() && column < (int)it->second.size())
                    ApplyViewLabel(probe, it->second[(size_t)column]);
                else
                    ApplyViewLabel(probe, empty);
            }
            else {
                probe.SetTextFast(L"");
                nodeLabelProvider_(node, column, probe);
            }
            return autoSizeProbe_;
        }
        float MeasureNodeNaturalWidth(int visibleIndex, const std::shared_ptr<TreeNode>& node, int column) {
            if (!node) return 0.0f;
            const float baseX = ContentToLocalX(0.0f);
            float leading = 0.0f;
            if (column == 0) {
                FirstColDecor decor = GetFirstColDecor(node, FLT_MAX / 4.0f);
                leading = max(0.0f, decor.textLeft - baseX);
            }
            float wanted = 0.0f;
            if (auto content = ResolveNodeContent(node, column)) {
                content->Measure(Size(FLT_MAX, FLT_MAX));
                wanted = leading + content->GetDesiredSize().width +
                    nodeContentPadding_.left + nodeContentPadding_.right;
            }
            else if (auto label = ResolveNodeMeasureLabel(visibleIndex, node, column)) {
                label->Measure(Size(FLT_MAX, FLT_MAX));
                wanted = leading + label->GetDesiredSize().width;
            }
            return wanted + autoColumnPadding_.left + autoColumnPadding_.right;
        }
        float MeasureCachedNodeNaturalWidth(const std::shared_ptr<TreeNode>& node, int column, bool& found) {
            found = false;
            if (!node) return 0.0f;
            const float baseX = ContentToLocalX(0.0f);
            float leading = 0.0f;
            if (column == 0) {
                FirstColDecor decor = GetFirstColDecor(node, FLT_MAX / 4.0f);
                leading = max(0.0f, decor.textLeft - baseX);
            }
            std::shared_ptr<UIElement> content;
            if (auto it = nodeContents_.find(node.get()); it != nodeContents_.end()) {
                if (auto c = it->second.find(column); c != it->second.end()) content = c->second;
            }
            if (!content) {
                if (auto it = nodeContentCache_.find(node.get()); it != nodeContentCache_.end()) {
                    if (auto c = it->second.find(column); c != it->second.end()) content = c->second;
                }
            }
            if (content) {
                found = true;
                content->Measure(Size(FLT_MAX, FLT_MAX));
                return leading + content->GetDesiredSize().width +
                    nodeContentPadding_.left + nodeContentPadding_.right +
                    autoColumnPadding_.left + autoColumnPadding_.right;
            }
            if (column >= 0 && column < (int)node->columns.size() && node->columns[(size_t)column]) {
                found = true;
                auto label = node->columns[(size_t)column];
                PrepareNodeCellLabel(label, node);
                label->Measure(Size(FLT_MAX, FLT_MAX));
                return leading + label->GetDesiredSize().width +
                    autoColumnPadding_.left + autoColumnPadding_.right;
            }
            return 0.0f;
        }
        float MeasureAutoNodeHeight(int visibleIndex, const std::shared_ptr<TreeNode>& node) {
            if (!node) return autoRowHeightRange_.Clamp(rowHeight_);
            float wanted = 0.0f;
            const float baseX = ContentToLocalX(0.0f);
            float colX = baseX;
            for (int c = 0; c < columnCount_; ++c) {
                const float colWidth = GetEffectiveColumnWidth(c);
                if (colWidth <= 0.0f) { colX += colWidth; continue; }
                float textLeft = colX + 8.0f;
                if (c == 0) textLeft = GetFirstColDecor(node, colX + colWidth).textLeft;
                const float availW = max(1.0f, (colX + colWidth - 8.0f) - textLeft);
                if (auto content = ResolveNodeContent(node, c)) {
                    const float width = max(1.0f,
                        availW - nodeContentPadding_.left - nodeContentPadding_.right);
                    content->Measure(Size(width, FLT_MAX));
                    wanted = max(wanted, content->GetDesiredSize().height +
                        nodeContentPadding_.top + nodeContentPadding_.bottom);
                }
                else if (auto label = ResolveNodeMeasureLabel(visibleIndex, node, c)) {
                    label->Measure(Size(availW, FLT_MAX));
                    wanted = max(wanted, label->GetDesiredSize().height);
                }
                colX += colWidth;
            }
            if (wanted <= 0.25f) return autoRowHeightRange_.Clamp(rowHeight_);
            const float visualPadding = autoRowHeightPadding_ * 2.0f +
                (buttonMode_ ? buttonSpacing_ : 0.0f);
            return autoRowHeightRange_.Clamp(wanted + visualPadding);
        }
        void EnsureAutoMetrics() {
            if ((!autoRowHeight_ && !autoColumnWidth_) || autoMetricsRunning_) return;
            autoMetricsRunning_ = true;
            EnsureRowMetrics();
            const float headerOffset = headerVisible_ ? headerHeight_ : 0.0f;
            const float viewportWidth = max(0.0f, arrangedRect_.width -
                (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f));
            const float viewportHeight = max(0.0f, arrangedRect_.height -
                (showHorizontalScrollBar_ ? scrollBarWidth_ : 0.0f));
            int first = FindFirstRowAtOrAfter(Snap(scrollOffsetY_));
            int last = FindLastRowAtOrBefore(Snap(scrollOffsetY_) + max(0.0f, viewportHeight - headerOffset));
            if (first >= (int)visibleNodes_.size()) first = visibleNodes_.empty() ? -1 : (int)visibleNodes_.size() - 1;
            if (last < first) last = first;
            last = min(last, (int)visibleNodes_.size() - 1);

            const int sampleCount = visibleNodes_.empty() ? 0 :
                (autoColumnWidthSampleRows_ == 0
                    ? (int)visibleNodes_.size()
                    : min((int)visibleNodes_.size(), autoColumnWidthSampleRows_));
            bool sampleChanged = (int)autoColumnSampleKeys_.size() != sampleCount;
            if (!sampleChanged) {
                for (int i = 0; i < sampleCount; ++i) {
                    if (autoColumnSampleKeys_[(size_t)i] != visibleNodes_[(size_t)i].get()) {
                        sampleChanged = true;
                        break;
                    }
                }
            }
            if (autoColumnWidth_ && columnCount_ > 0 && viewportWidth > 0.0f &&
                (autoColumnDirty_ || sampleChanged)) {
                autoColumnSampleKeys_.resize((size_t)sampleCount);
                for (int i = 0; i < sampleCount; ++i)
                    autoColumnSampleKeys_[(size_t)i] = visibleNodes_[(size_t)i].get();
                std::vector<float> widths((size_t)columnCount_, DefaultMinColumnWidth);
                for (int col = 0; col < columnCount_; ++col) {
                    if (columnWidthOverrides_.count(col)) {
                        widths[(size_t)col] = columnWidths_[(size_t)col];
                        continue;
                    }
                    float wanted = 0.0f;
                    if (col < (int)headerLabels_.size() && !headerLabels_[(size_t)col].empty()) {
                        wanted = viewcore::MeasureTextBounds(
                            headerLabels_[(size_t)col], GetEffectiveFontSpec()).width +
                            autoColumnPadding_.left + autoColumnPadding_.right;
                    }
                    for (int vi = 0; vi < sampleCount; ++vi)
                        wanted = max(wanted, MeasureNodeNaturalWidth(vi, visibleNodes_[(size_t)vi], col));
                    widths[(size_t)col] = autoColumnWidthRange_.Clamp(
                        max(DefaultMinColumnWidth, wanted));
                }
                bool changed = autoColumnWidths_ != widths;
                autoColumnWidths_ = std::move(widths);
                if (changed) {
                    ++columnLayoutVersion_;
                    autoRowMeasureSignature_ = 0;
                    childrenDirty_ = true;
                    lastVisibleCount_ = -1;
                }
                if (nodeContentProvider_) {
                    // Width probes are measurement-only; schedule the normal
                    // ownership pass to detach non-visible sample controls.
                    childrenDirty_ = true;
                    lastVisibleCount_ = -1;
                }
                autoColumnDirty_ = false;
                autoColumnRefreshCached_ = false;
            }
            else if (autoColumnWidth_ && autoColumnRefreshCached_ && columnCount_ > 0 && viewportWidth > 0.0f) {
                std::vector<float> widths = autoColumnWidths_.empty()
                    ? std::vector<float>((size_t)columnCount_, DefaultMinColumnWidth)
                    : autoColumnWidths_;
                widths.resize((size_t)columnCount_, DefaultMinColumnWidth);
                bool changed = false;
                for (int col = 0; col < columnCount_; ++col) {
                    if (columnWidthOverrides_.count(col)) continue;
                    float wanted = GetColumnWidth(col);
                    for (int i = 0; i < sampleCount; ++i) {
                        if (i >= (int)visibleNodes_.size()) break;
                        bool found = false;
                        const float natural = MeasureCachedNodeNaturalWidth(visibleNodes_[(size_t)i], col, found);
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
                    ++columnLayoutVersion_;
                    autoRowMeasureSignature_ = 0;
                    childrenDirty_ = true;
                    lastVisibleCount_ = -1;
                }
                autoColumnRefreshCached_ = false;
            }

            if (autoRowHeight_) {
                const uint64_t signature = AutoRowLayoutSignature();
                if (signature != autoRowMeasureSignature_) {
                    autoRowMeasureSignature_ = signature;
                    first = FindFirstRowAtOrAfter(Snap(scrollOffsetY_));
                    last = FindLastRowAtOrBefore(Snap(scrollOffsetY_) + max(0.0f, viewportHeight - headerOffset));
                    if (first >= (int)visibleNodes_.size()) first = visibleNodes_.empty() ? -1 : (int)visibleNodes_.size() - 1;
                    if (last < first) last = first;
                    last = min(last, (int)visibleNodes_.size() - 1);
                }
                bool rowChanged = false;
                int anchorVi = -1;
                float anchorTop = 0.0f;
                if (!visibleNodes_.empty() && first >= 0 && first < (int)visibleNodes_.size()) {
                    anchorVi = first;
                    anchorTop = GetRowTop(anchorVi);
                }
                if (!visibleNodes_.empty() && first >= 0) {
                    for (int vi = first; vi <= last; ++vi) {
                        auto node = visibleNodes_[(size_t)vi];
                        if (!node || nodeRowHeights_.count(node.get())) continue;
                        const float measured = MeasureAutoNodeHeight(vi, node);
                        auto old = autoNodeHeights_.find(node.get());
                        if (old == autoNodeHeights_.end() || fabs(old->second - measured) > 0.01f) {
                            autoNodeHeights_[node.get()] = measured;
                            rowMetrics_.SetExtent(vi, measured);
                            ++rowMetricsVersion_;
                            rowChanged = true;
                        }
                    }
                }
                if (rowChanged) {
                    if (UsingAnimatedPlacements()) RebuildRowLayout();
                    if (anchorVi >= 0 && anchorVi < (int)visibleNodes_.size()) {
                        const float delta = GetRowTop(anchorVi) - anchorTop;
                        if (fabs(delta) > 0.001f) {
                            scrollOffsetY_ += delta;
                            targetScrollOffsetY_ += delta;
                        }
                    }
                }
            }
            autoMetricsRunning_ = false;
        }
        void InvalidateAutoContentSize() {
            if (!autoRowHeight_ && !autoColumnWidth_) return;
            autoColumnDirty_ = true;
            autoRowMeasureSignature_ = 0;
            UpdateScrollInfo();
            InvalidateLayout();
        }
        void CancelEditForModelChange() {
            if (edit_ && edit_->IsEditing() && !edit_->IsFinishing()) edit_->Cancel(false);
        }
        bool ComputeEditAnchorRect(const std::shared_ptr<TreeNode>& node, int col,
                                   Rect& bounds, Rect& clip) const {
            const int idx = GetVisibleIndex(node);
            if (idx < 0 || idx >= (int)visibleNodes_.size() || col < 0 || col >= columnCount_) return false;
            const float rowTop = GetRowTop(idx);
            const float rowHeight = VisibleRowHeight(idx);
            const float clipTop = ClipTopAt(idx);
            const float clipBottom = ClipBottomAt(idx);
            const float headerOffset = headerVisible_ ? headerHeight_ : 0.0f;
            const float sy = Snap(scrollOffsetY_);
            float colX = ContentToLocalX(0.0f);
            for (int c = 0; c < col; ++c) colX += GetEffectiveColumnWidth(c);
            const float colWidth = GetEffectiveColumnWidth(col);
            const float itemY = arrangedRect_.y + headerOffset + rowTop - sy;
            const float rowClipTop = max(arrangedRect_.y + headerOffset,
                arrangedRect_.y + headerOffset + clipTop - sy);
            const float viewportBottom = arrangedRect_.y + arrangedRect_.height -
                (showHorizontalScrollBar_ ? scrollBarWidth_ : 0.0f);
            const float rowClipBottom = min(viewportBottom,
                arrangedRect_.y + headerOffset + clipBottom - sy);
            const float viewportWidth = arrangedRect_.width -
                (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f);
            if (rowClipBottom <= rowClipTop + 0.5f || viewportWidth < 4.0f) return false;
            bounds = Rect(colX, itemY, max(0.0f, colWidth), max(0.0f, rowHeight));
            clip = Rect(arrangedRect_.x, rowClipTop,
                max(0.0f, viewportWidth), max(0.0f, rowClipBottom - rowClipTop));
            return bounds.width > 0.5f && bounds.height > 0.5f;
        }
        void AppendEditFlyoutAnchor() {
            if (!edit_ || !edit_->IsEditing()) return;
            Rect bounds, clip;
            const DataEditRequest& request = edit_->Request();
            if (!ComputeEditAnchorRect(request.node, request.column, bounds, clip)) return;
            if (edit_->ArrangeAnchor(bounds, clip))
                if (UIElement* anchor = edit_->Anchor()) childrenView_.push_back(anchor);
        }

        std::shared_ptr<DataEditController> edit_;
        DataEditorSpec editSpec_;
        std::unordered_map<int, DataEditorSpec> columnEditSpecs_;
        DataEditTriggers editTriggers_ = DataEditTriggers::Default;
        int lastClickCol_ = 0;
        void SetSelectedRecursive(std::shared_ptr<TreeNode> node, bool sel) {
            if (!node) return;
            node->selected = sel;
            for (auto& c : node->children) SetSelectedRecursive(c, sel);
        }
        void CollectSelected(std::shared_ptr<TreeNode> node, std::vector<std::shared_ptr<TreeNode>>& out) const {
            if (!node) return;
            if (node->selected) out.push_back(node);
            for (auto& c : node->children) CollectSelected(c, out);
        }
        void CollectChecked(std::shared_ptr<TreeNode> node, std::vector<std::shared_ptr<TreeNode>>& out) const {
            if (!node) return;
            if (node->checkState == TreeNode::CheckState::Checked) out.push_back(node);
            for (auto& c : node->children) CollectChecked(c, out);
        }
        void EmitMultiSelection() {
            if (selectionMode_ != SelectionMode::Single) SelectionChangedMulti(GetSelectedNodes());
        }
        bool IsAncestorOf(std::shared_ptr<TreeNode> ancestor, std::shared_ptr<TreeNode> node) const {
            std::shared_ptr<TreeNode> p = node ? node->parent.lock() : nullptr;
            while (p) { if (p == ancestor) return true; p = p->parent.lock(); }
            return false;
        }
        void UpdateDepthRecursive(std::shared_ptr<TreeNode> node, int depth) {
            if (!node) return;
            node->depth = depth;
            for (auto& c : node->children) { c->parent = node; UpdateDepthRecursive(c, depth + 1); }
        }
        int CountRecursive(std::shared_ptr<TreeNode> node) const {
            if (!node) return 0;
            int c = 1;
            for (auto& ch : node->children) c += CountRecursive(ch);
            return c;
        }
        void SetExpandedRecursive(std::shared_ptr<TreeNode> node, bool e) {
            if (!node) return;
            node->expanded = e;
            if (e && asyncLazyLoader_) RequestAsyncNodeChildren(node, true);
            for (auto& c : node->children) SetExpandedRecursive(c, e);
        }
        void UpdateParentCheckState(std::shared_ptr<TreeNode> node) {
            std::shared_ptr<TreeNode> parent = node ? node->parent.lock() : nullptr;
            if (!parent) return;
            if (parent->children.empty()) return;   // 空父节点不应被判为 Checked
            bool allChecked = true, allUnchecked = true;
            for (auto& c : parent->children) {
                if (c->checkState != TreeNode::CheckState::Checked) allChecked = false;
                if (c->checkState != TreeNode::CheckState::Unchecked) allUnchecked = false;
            }
            TreeNode::CheckState st = allChecked ? TreeNode::CheckState::Checked
                : (allUnchecked ? TreeNode::CheckState::Unchecked : TreeNode::CheckState::PartiallyChecked);
            if (parent->checkState != st) {
                parent->checkState = st;
                EnsureCheckAnim(parent);   // 父节点勾选动画也要生效
                ItemCheckStateChanged(parent, st);
                UpdateParentCheckState(parent);
            }
        }
        int GetColumnIndexAtX(float relX) const {
            float x = 0;
            for (int i = 0; i < columnCount_; ++i) {
                float w = GetEffectiveColumnWidth(i);
                if (relX >= x && relX < x + w) return i;
                x += w;
            }
            return -1;
        }
        void ToggleSort(int col) {
            if (sortColumn_ == col) sortAscending_ = !sortAscending_;
            else { sortColumn_ = col; sortAscending_ = true; }
        }
        float GetCheckAnim(std::shared_ptr<TreeNode> node) const {
            if (!node) return 0.0f;
            auto it = checkAnim_.find(node.get());
            if (it != checkAnim_.end()) return it->second;
            return (node->checkState == TreeNode::CheckState::Unchecked) ? 0.0f : 1.0f;
        }
        void EnsureCheckAnim(std::shared_ptr<TreeNode> node) {
            if (node && checkAnim_.find(node.get()) == checkAnim_.end())
                checkAnim_[node.get()] = (node->checkState == TreeNode::CheckState::Unchecked) ? 0.0f : 1.0f;
        }
        void EraseCheckAnim(std::shared_ptr<TreeNode> node) {
            if (!node) return;
            checkAnim_.erase(node.get());
            for (auto& c : node->children) EraseCheckAnim(c);
        }
        bool AnyCheckAnimActive() const {
            for (auto& kv : checkAnim_) {
                if (!kv.first) continue;
                float t = (kv.first->checkState == TreeNode::CheckState::Unchecked) ? 0.0f : 1.0f;
                if (fabs(t - kv.second) > 0.001f) return true;
            }
            return false;
        }
        float ExpandProgressRaw(TreeNode* node) const {
            if (!node) return 0.0f;
            auto it = expandAnim_.find(node);
            if (it != expandAnim_.end()) return it->second.progress;
            return node->expanded ? 1.0f : 0.0f;
        }
        float ExpandVisualProgress(TreeNode* node) const {
            const float p = clamp(ExpandProgressRaw(node), 0.0f, 1.0f);
            return p * p * (3.0f - 2.0f * p);
        }
        bool NodeChildrenParticipate(const std::shared_ptr<TreeNode>& node) const {
            if (!node || node->children.empty()) return false;
            return node->expanded || ExpandProgressRaw(node.get()) > 0.001f;
        }
        float AnimatedSubtreeHeight(const std::shared_ptr<TreeNode>& node) const {
            if (!node) return 0.0f;
            const float ownHeight = max(1.0f, GetNodeRowHeight(node));
            if (!NodeChildrenParticipate(node)) return ownHeight;
            float children = 0.0f;
            for (const auto& child : node->children) children += AnimatedSubtreeHeight(child);
            return ownHeight + children * ExpandVisualProgress(node.get());
        }
        void EnsureRowMetrics() const {
            if (!rowMetricsDirty_ && rowMetrics_.Count() == (int)visibleNodes_.size()) return;
            std::vector<float> extents;
            extents.reserve(visibleNodes_.size());
            for (const auto& node : visibleNodes_)
                extents.push_back(max(1.0f, GetNodeRowHeight(node)));
            rowMetrics_.ResetExtents(extents, max(1.0f, rowHeight_));
            rowMetricsDirty_ = false;
            ++rowMetricsVersion_;
        }
        bool UsingAnimatedPlacements() const {
            return !filter_ && !rowLayout_.empty();
        }
        float VisibleRowHeight(int index) const {
            if (index < 0 || index >= (int)visibleNodes_.size()) return max(1.0f, rowHeight_);
            return max(1.0f, GetNodeRowHeight(visibleNodes_[(size_t)index]));
        }
        float ClipTopAt(int index) const {
            if (UsingAnimatedPlacements() && index >= 0 && index < (int)rowLayout_.size())
                return rowLayout_[(size_t)index].clipTop;
            return -FLT_MAX;
        }
        float ClipBottomAt(int index) const {
            if (UsingAnimatedPlacements() && index >= 0 && index < (int)rowLayout_.size())
                return rowLayout_[(size_t)index].clipBottom;
            return FLT_MAX;
        }
        void EraseExpandAnim(const std::shared_ptr<TreeNode>& node) {
            if (!node) return;
            expandAnim_.erase(node.get());
            for (const auto& child : node->children) EraseExpandAnim(child);
        }
        void RebuildRowLayout() {
            rowMetricsDirty_ = true;
            EnsureRowMetrics();
            if (!expandAnim_.empty() && !visibleNodes_.empty()) ++rowMetricsVersion_;
            rowLayout_.clear();
            if (filter_ || expandAnim_.empty() || visibleNodes_.empty()) {
                expandAnimationActive_ = false;
                return;
            }
            rowLayout_.reserve(visibleNodes_.size());
            std::function<void(const std::shared_ptr<TreeNode>&, float, float, float)> place =
                [&](const std::shared_ptr<TreeNode>& node, float top, float clipTop, float clipBottom) {
                    if (!node) return;
                    const float height = max(1.0f, GetNodeRowHeight(node));
                    rowLayout_.push_back(RowPlacement{ node, top, height, clipTop, clipBottom });
                    if (!NodeChildrenParticipate(node)) return;
                    const float progress = ExpandVisualProgress(node.get());
                    float childrenHeight = 0.0f;
                    for (const auto& child : node->children) childrenHeight += AnimatedSubtreeHeight(child);
                    const float childStart = top + height;
                    const float revealBottom = childStart + childrenHeight * progress;
                    const float childClipTop = max(clipTop, childStart);
                    const float childClipBottom = min(clipBottom, revealBottom);
                    float cursor = childStart;
                    for (const auto& child : node->children) {
                        place(child, cursor, childClipTop, childClipBottom);
                        cursor += AnimatedSubtreeHeight(child);
                    }
                };
            float cursor = 0.0f;
            for (const auto& root : roots_) {
                place(root, cursor, -FLT_MAX, FLT_MAX);
                cursor += AnimatedSubtreeHeight(root);
            }
            expandAnimationActive_ = !expandAnim_.empty();
            ++rowMetricsVersion_;
        }
        float GetRowTop(int index) const {
            if (UsingAnimatedPlacements() && index >= 0 && index < (int)rowLayout_.size())
                return rowLayout_[(size_t)index].top;
            EnsureRowMetrics();
            return rowMetrics_.Top(index);
        }
        Rect HoverDamageBounds(const std::shared_ptr<TreeNode>& node) const {
            if (!node) return Rect();
            const int index = GetVisibleIndex(node);
            if (index < 0 || index >= (int)visibleNodes_.size()) return Rect();
            const float headerOffset = headerVisible_ ? headerHeight_ : 0.0f;
            const float viewportWidth =
                arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f);
            const float viewportHeight =
                arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0.0f);
            const float clipTop = arrangedRect_.y + headerOffset;
            const float clipBottom = arrangedRect_.y + max(0.0f, viewportHeight);
            const float rowTop = arrangedRect_.y + headerOffset +
                GetRowTop(index) - Snap(scrollOffsetY_);
            const float top = max(clipTop, rowTop);
            const float bottom = min(clipBottom, rowTop + VisibleRowHeight(index));
            const float width = max(0.0f, viewportWidth);
            if (width <= 0.0f || bottom <= top) return Rect();
            return Rect(arrangedRect_.x, top, width, bottom - top);
        }
        void RequestHoverDamage(const std::shared_ptr<TreeNode>& node) {
            const Rect r = HoverDamageBounds(node);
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
        int FindRowAtContentY(float contentY) const {
            if (UsingAnimatedPlacements()) {
                int low = 0, high = (int)rowLayout_.size();
                while (low < high) {
                    const int mid = low + (high - low) / 2;
                    if (rowLayout_[(size_t)mid].top <= contentY) low = mid + 1;
                    else high = mid;
                }
                for (int index = low - 1; index >= 0; --index) {
                    const RowPlacement& row = rowLayout_[(size_t)index];
                    if (contentY >= row.top + row.height) break;
                    if (contentY < row.top) continue;
                    if (contentY < row.clipTop || contentY >= row.clipBottom) continue;
                    return index;
                }
                return -1;
            }
            EnsureRowMetrics();
            return rowMetrics_.RowAt(contentY);
        }
        int FindFirstRowAtOrAfter(float contentY) const {
            if (UsingAnimatedPlacements()) {
                int low = 0, high = (int)rowLayout_.size();
                while (low < high) {
                    const int mid = low + (high - low) / 2;
                    if (rowLayout_[(size_t)mid].top + rowLayout_[(size_t)mid].height <= contentY) low = mid + 1;
                    else high = mid;
                }
                return low;
            }
            EnsureRowMetrics();
            return rowMetrics_.FirstBottomAfter(contentY);
        }
        int FindLastRowAtOrBefore(float contentY) const {
            if (UsingAnimatedPlacements()) {
                int low = 0, high = (int)rowLayout_.size();
                while (low < high) {
                    const int mid = low + (high - low) / 2;
                    if (rowLayout_[(size_t)mid].top < contentY) low = mid + 1;
                    else high = mid;
                }
                return low - 1;
            }
            EnsureRowMetrics();
            return rowMetrics_.LastTopBefore(contentY);
        }
        float AnimatedContentHeight() const {
            EnsureRowMetrics();
            if (!UsingAnimatedPlacements()) return rowMetrics_.Total();
            float total = 0.0f;
            for (const auto& root : roots_) total += AnimatedSubtreeHeight(root);
            return total;
        }
        void ApplyMarqueeSelection() {
            float y0 = min(pressStartCY_, marqueeCurCY_);
            float y1 = max(pressStartCY_, marqueeCurCY_);
            for (int i = 0; i < (int)visibleNodes_.size(); ++i) {
                auto node = visibleNodes_[i];
                if (!node) continue;
                float top = GetRowTop(i), bottom = top + VisibleRowHeight(i);
                bool hit = !(bottom < y0 || top > y1);
                node->selected = hit;
                if (marqueeCheckSync_ && node->checkable) {
                    auto st = hit ? TreeNode::CheckState::Checked : TreeNode::CheckState::Unchecked;
                    if (node->checkState != st) { node->checkState = st; EnsureCheckAnim(node); ItemCheckStateChanged(node, st); }
                }
            }
            EmitMultiSelection();
        }
        // 批量构建：BeginUpdate/EndUpdate 之间多次 Add/Remove/Expand 只重建一次可见列表，
        //   消除"逐个 Add 各重建一遍"的 O(N²)。典型用法：
        //     tv->BeginUpdate(); for (...) tv->AddRoot(...); tv->EndUpdate();
        void BeginUpdate() { ++updateSuspends_; }
        void EndUpdate() {
            if (updateSuspends_ > 0 && --updateSuspends_ == 0 && visibleDirty_) {
                BuildVisibleList();
                InvalidateLayout();
                RequestRepaint();
            }
        }

        void BuildVisibleList() {
            if (updateSuspends_ > 0) { visibleDirty_ = true; return; }   // 批量更新中：延迟到 EndUpdate
            visibleDirty_ = false;
            autoColumnSampleKeys_.clear();
            autoColumnDirty_ = true;
            visibleIndexDirty_ = true;   // P3：可见列表变了，索引映射必须重建
            childrenDirty_ = true;       // Label 化：可见节点集合可能变了，单元格 Label 列表必须重建
            asyncNodeLabelCache_.clear();
            if (asyncNodeLabelFlow_) asyncNodeLabelFlow_.Cancel();
            asyncNodeLoading_ = false;
            ++nodeLabelVersion_;
            nodeLabelApplied_.clear();
            float oldScrollX = scrollOffsetX_;
            float oldScrollY = scrollOffsetY_;
            visibleNodes_.clear();
            if (filter_) {
                std::unordered_set<TreeNode*> keep;
                std::function<bool(std::shared_ptr<TreeNode>)> mark = [&](std::shared_ptr<TreeNode> n) -> bool {
                    if (!n) return false;
                    bool m = filter_(n);
                    for (auto& c : n->children) { bool cm = mark(c); if (cm) m = true; }
                    if (m) keep.insert(n.get());
                    return m;
                    };
                for (auto& root : roots_) mark(root);
                std::function<void(std::shared_ptr<TreeNode>)> traverseFiltered = [&](std::shared_ptr<TreeNode> node) {
                    if (!node || keep.count(node.get()) == 0) return;
                    visibleNodes_.push_back(node);
                    for (auto& child : node->children) traverseFiltered(child);
                    };
                for (auto& root : roots_) traverseFiltered(root);
                RebuildRowLayout();
                UpdateScrollInfo();
                scrollOffsetX_ = clamp(oldScrollX, 0.0f, maxScrollX_);
                scrollOffsetY_ = clamp(oldScrollY, 0.0f, maxScrollY_);
                targetScrollOffsetX_ = scrollOffsetX_;
                targetScrollOffsetY_ = scrollOffsetY_;
                UpdateIndicatorTarget();
                return;
            }
            std::function<void(std::shared_ptr<TreeNode>)> traverse = [&](std::shared_ptr<TreeNode> node) {
                if (!node) return;
                visibleNodes_.push_back(node);
                if (NodeChildrenParticipate(node)) {
                    for (auto& child : node->children) {
                        traverse(child);
                    }
                }
                };
            for (auto& root : roots_) {
                traverse(root);
            }
            RebuildRowLayout();
            UpdateScrollInfo();
            scrollOffsetX_ = clamp(oldScrollX, 0.0f, maxScrollX_);
            scrollOffsetY_ = clamp(oldScrollY, 0.0f, maxScrollY_);
            targetScrollOffsetX_ = scrollOffsetX_;
            targetScrollOffsetY_ = scrollOffsetY_;
            UpdateIndicatorTarget();
        }

        int GetNodeDepth(std::shared_ptr<TreeNode> node) const {
            return node ? node->depth : 0;
        }

        float GetNodeTextStartX(std::shared_ptr<TreeNode> node) const {
            int depth = GetNodeDepth(node);
            // 按钮模式与 ListView 一样使用内缩 4px 的完整按钮作为悬停/选中区域。
            // 内容右移 10px，使展开箭头、指示条与文字全部落在按钮圆角内部。
            const float baseIndent = kNodeBaseIndent + (buttonMode_ ? 10.0f : 0.0f);
            float indentX = ContentToLocalX(0.0f) + baseIndent + depth * indent_;
            if (indentX < arrangedRect_.x + kNodeBaseIndent) {
                indentX = arrangedRect_.x + kNodeBaseIndent;
            }
            return indentX;
        }

        // 首列装饰（三角/勾选/图标）布局：空间不足时依次隐藏 图标 → 勾选 → 三角，保证文本有最小显示宽度。
        // Draw 与 RefreshChildren 共用，保证文字起点一致。
        struct FirstColDecor { bool triangle = false; bool check = false; bool icon = false; float textLeft = 0.0f; };
        bool HasChildren(const std::shared_ptr<TreeNode>& node) const {
            if (!node) return false;
            if (node->hasChildrenHinted) return node->hasChildren;
            if (lazyLoader_ || asyncLazyLoader_) return true;
            return !node->children.empty();
        }
        FirstColDecor GetFirstColDecor(std::shared_ptr<TreeNode> node, float cellRight) const {
            FirstColDecor d;
            if (!node) { d.textLeft = GetNodeTextStartX(node); return d; }
            bool tri = HasChildren(node) && (node->depth > 0 || rootDecorated_);
            bool chk = node->checkable;
            bool ico = !node->icon.empty();
            float indentX = GetNodeTextStartX(node);
            float base = indentX + 2.0f + indicatorWidth_ + 4.0f;   // 指示条区之后的起点
            const float kMinText = 20.0f;
            auto decoW = [&]() { return (chk ? (kNodeCheckBoxSize + 6.0f) : 0.0f) + (ico ? 20.0f : 0.0f); };
            while (cellRight - (base + decoW()) < kMinText) {   // 空间不足 → 依次隐藏
                if (ico) { ico = false; continue; }
                if (chk) { chk = false; continue; }
                if (tri) { tri = false; continue; }
                break;
            }
            d.triangle = tri; d.check = chk; d.icon = ico;
            d.textLeft = base + decoW();
            return d;
        }


        std::shared_ptr<TreeNode> FindNode(TreeNode* rawPtr) const {
            std::function<std::shared_ptr<TreeNode>(const std::vector<std::shared_ptr<TreeNode>>&)> search =
                [&](const std::vector<std::shared_ptr<TreeNode>>& nodes) -> std::shared_ptr<TreeNode> {
                for (auto& node : nodes) {
                    if (node.get() == rawPtr) return node;
                    auto found = search(node->children);
                    if (found) return found;
                }
                return nullptr;
                };
            return search(roots_);
        }

        int GetVisibleIndex(std::shared_ptr<TreeNode> node) const {
            if (visibleIndexDirty_) {   // P3：惰性建 node->index 映射，避免每次选中都 O(n) 遍历
                visibleIndex_.clear();
                for (int i = 0; i < (int)visibleNodes_.size(); ++i) visibleIndex_[visibleNodes_[i].get()] = i;
                visibleIndexDirty_ = false;
            }
            auto it = visibleIndex_.find(node.get());
            return it == visibleIndex_.end() ? -1 : it->second;
        }
        mutable std::unordered_map<TreeNode*, int> visibleIndex_;
        mutable bool visibleIndexDirty_ = true;
        int updateSuspends_ = 0;          // BeginUpdate/EndUpdate 嵌套深度
        bool visibleDirty_ = false;       // 有延迟的可见列表重建待收尾

        float GetEffectiveColumnWidth(int col) const {
            if (col < 0 || col >= (int)columnWidths_.size()) return DefaultMinColumnWidth;
            float w = GetColumnWidth(col);
            // 默认列宽只有 40：不补宽的话，单列树的中文标签会被整体省略成 "..."。
            if (stretchLastColumn_ && col == (int)columnWidths_.size() - 1 && arrangedRect_.width > 0.0f) {
                float total = 0.0f;
                for (int c = 0; c < (int)columnWidths_.size(); ++c) total += GetColumnWidth(c);
                const float avail = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f);
                if (avail > total) w += avail - total;
            }
            return w;
        }

        void UpdateScrollInfo() {
            EnsureRowMetrics();
            EnsureAutoMetrics();
            EnsureRowMetrics();
            float headerOffset = headerVisible_ ? headerHeight_ : 0;
            float availWidth = arrangedRect_.width;
            float availHeight = arrangedRect_.height - headerOffset;

            float totalWidth = 0;
            for (int c = 0; c < (int)columnWidths_.size(); ++c) totalWidth += GetColumnWidth(c);
            float contentHeight = AnimatedContentHeight();

            bool needV = contentHeight > availHeight;
            bool needH = totalWidth > availWidth;

            float viewportWidth = needV ? availWidth - scrollBarWidth_ : availWidth;
            float viewportHeight = needH ? availHeight - scrollBarWidth_ : availHeight;

            if (!needV && contentHeight > viewportHeight) {
                needV = true;
                viewportWidth = availWidth - scrollBarWidth_;
            }
            if (!needH && totalWidth > viewportWidth) {
                needH = true;
                viewportHeight = availHeight - scrollBarWidth_;
            }

            if (showVerticalScrollBar_ != needV || showHorizontalScrollBar_ != needH)
                childrenDirty_ = true;
            showVerticalScrollBar_ = needV;
            showHorizontalScrollBar_ = needH;

            scrollViewport_.x.SetMetrics(viewportWidth, totalWidth);
            scrollViewport_.y.SetMetrics(viewportHeight, contentHeight);
            if (pendingEnsureNode_) ApplyEnsureVisibleTarget(pendingEnsureNode_);
        }

        std::shared_ptr<TreeNode> pendingEnsureNode_;
        void ApplyEnsureVisibleTarget(const std::shared_ptr<TreeNode>& node) {
            int idx = GetVisibleIndex(node);
            if (idx < 0) return;
            float itemTop = GetRowTop(idx);
            float itemBottom = itemTop + VisibleRowHeight(idx);
            float headerOffset = headerVisible_ ? headerHeight_ : 0;
            float viewportHeight = arrangedRect_.height - headerOffset - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);
            if (itemTop < scrollOffsetY_) {
                targetScrollOffsetY_ = itemTop;
            }
            else if (itemBottom > scrollOffsetY_ + viewportHeight) {
                targetScrollOffsetY_ = itemBottom - viewportHeight;
            }
            targetScrollOffsetY_ = clamp(targetScrollOffsetY_, 0.0f, maxScrollY_);
        }
        void EnsureVisible(std::shared_ptr<TreeNode> node) {
            if (!node) return;
            pendingEnsureNode_ = node;
            ApplyEnsureVisibleTarget(node);
        }

        void UpdateIndicatorTarget() {
            if (!selectedNode_) {
                ResetIndicator();
                return;
            }
            int idx = GetVisibleIndex(selectedNode_);
            if (idx < 0) {
                ResetIndicator();
                return;
            }
            const float nextY = GetRowTop(idx);
            // 按钮模式与 ListView 一致：X 固定在内缩按钮左边界。
            const float nextX = buttonMode_
                ? arrangedRect_.x + 4.5f
                : GetNodeTextStartX(selectedNode_) + 2.0f;
            const int nextDepth = buttonMode_ ? -1 : selectedNode_->depth;

            if (!indicatorInitialized_) {
                indicatorY_ = targetIndicatorY_ = nextY;
                indicatorX_ = targetIndicatorX_ = nextX;
                indicatorDepth_ = nextDepth;
                indicatorHorizontalElapsed_ = 0.0f;
                indicatorHorizontalProgress_ = 1.0f;
                indicatorMotion_ = IndicatorMotion::Snap;
                indicatorInitialized_ = true;
                return;
            }

            const bool sameTarget = nextDepth == indicatorDepth_ &&
                fabs(nextY - targetIndicatorY_) < 0.01f &&
                fabs(nextX - targetIndicatorX_) < 0.01f;
            if (sameTarget) return;   // 重建布局/重复刷新不能打断正在进行的过渡

            if (buttonMode_ || nextDepth == indicatorDepth_) {
                // 方式 1（同层级 / ListView 按钮模式）：X 不变，只沿 Y 缓动。
                targetIndicatorY_ = nextY;
                targetIndicatorX_ = nextX;
                indicatorX_ = nextX;
                indicatorHorizontalProgress_ = 1.0f;
                indicatorMotion_ = IndicatorMotion::Vertical;
            }
            else {
                // 方式 2（跨层级）：Y 先到目标行，再从树最左侧横向缓入缓出到缩进位置。
                targetIndicatorY_ = nextY;
                indicatorY_ = nextY;
                targetIndicatorX_ = nextX;
                indicatorHorizontalStart_ = arrangedRect_.x;
                indicatorX_ = indicatorHorizontalStart_;
                indicatorHorizontalElapsed_ = 0.0f;
                indicatorHorizontalProgress_ = 0.0f;
                indicatorMotion_ = IndicatorMotion::Horizontal;
            }
            indicatorDepth_ = nextDepth;
        }

        void ResetIndicator() {
            indicatorInitialized_ = false;
            indicatorDepth_ = -1;
            indicatorMotion_ = IndicatorMotion::Snap;
            indicatorY_ = targetIndicatorY_ = 0.0f;
            indicatorX_ = targetIndicatorX_ = 0.0f;
            indicatorHorizontalStart_ = 0.0f;
            indicatorHorizontalElapsed_ = 0.0f;
            indicatorHorizontalProgress_ = 1.0f;
        }

        void HandleVerticalScrollDrag(float mouseY) {
            pendingEnsureNode_.reset();
            float headerOffset = headerVisible_ ? headerHeight_ : 0;
            float trackY = arrangedRect_.y + headerOffset;
            float trackHeight = arrangedRect_.height - headerOffset - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);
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
            D2D1_RECT_F headerRect = D2D1::RectF(arrangedRect_.x, arrangedRect_.y,
                arrangedRect_.x + viewportWidth, arrangedRect_.y + headerHeight_);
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
            PaintStyleFill(rt,
                Rect(headerRect.left, headerRect.top,
                    headerRect.right - headerRect.left,
                    headerRect.bottom - headerRect.top),
                headerStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(0.0f)),
                headerStyle.GetFill(StyleTokens::HeaderBackgroundFill,
                    StyleFill::Solid(Color::FromD2D(headerBackgroundColor_))),
                headerStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            const Color effectiveHeaderText = headerStyle.GetColor(
                StyleTokens::TextColor, Color::FromD2D(headerTextColor_));

            IDWriteTextFormat* fmt = GetFontFormat();
            FontSpec spec = GetEffectiveFontSpec();

            float colX = ContentToLocalX(0.0f);
            for (int c = 0; c < columnCount_; ++c) {
                float colWidth = GetEffectiveColumnWidth(c);
                if (colX + colWidth >= arrangedRect_.x && colX <= arrangedRect_.x + viewportWidth) {
                    if (c < (int)headerLabels_.size() && !headerLabels_[c].empty()) {
                        if (!headerTextBrush_) rt->CreateSolidColorBrush(headerTextColor_, headerTextBrush_.GetAddressOf());
                        else headerTextBrush_->SetColor(headerTextColor_);
                        D2D1_RECT_F textRect = D2D1::RectF(colX + 4, arrangedRect_.y,
                            colX + colWidth - 4, arrangedRect_.y + headerHeight_);
                        DrawTextWithEllipsis(rt, headerLabels_[c], textRect, effectiveHeaderText.ToD2D(), spec, headerTextBrush_, fmt);
                    }
                    if (!gridLineBrush_) rt->CreateSolidColorBrush(gridLineColor_, gridLineBrush_.GetAddressOf());
                    else gridLineBrush_->SetColor(gridLineColor_);
                    rt->DrawLine(D2D1::Point2F(colX, arrangedRect_.y),
                        D2D1::Point2F(colX, arrangedRect_.y + headerHeight_), gridLineBrush_.Get(), 1.0f);
                }
                colX += colWidth;
            }
            if (!gridLineBrush_) rt->CreateSolidColorBrush(gridLineColor_, gridLineBrush_.GetAddressOf());
            else gridLineBrush_->SetColor(gridLineColor_);
            rt->DrawLine(D2D1::Point2F(arrangedRect_.x + viewportWidth, arrangedRect_.y),
                D2D1::Point2F(arrangedRect_.x + viewportWidth, arrangedRect_.y + headerHeight_), gridLineBrush_.Get(), 1.0f);
            rt->DrawLine(D2D1::Point2F(arrangedRect_.x, arrangedRect_.y + headerHeight_),
                D2D1::Point2F(arrangedRect_.x + viewportWidth, arrangedRect_.y + headerHeight_), gridLineBrush_.Get(), 1.0f);
        }

        void DrawVerticalScrollBar(ID2D1RenderTarget* rt, float viewportHeight, float headerOffset) {
            if (maxScrollY_ <= 0.0f) return;   // 无滚动量，避免除零
            float trackX = arrangedRect_.x + arrangedRect_.width - scrollBarWidth_;
            float trackY = arrangedRect_.y + headerOffset;
            float trackHeight = viewportHeight - headerOffset;

            if (!scrollTrackBrush_) rt->CreateSolidColorBrush(scrollTrackColor_, scrollTrackBrush_.GetAddressOf());
            else scrollTrackBrush_->SetColor(scrollTrackColor_);
            rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(trackX, trackY, trackX + scrollBarWidth_, trackY + trackHeight),
                scrollBarWidth_ / 2, scrollBarWidth_ / 2), scrollTrackBrush_.Get());

            float thumbLength = max(scrollBarMinLength_, trackHeight * (trackHeight / (maxScrollY_ + trackHeight)));
            float thumbPos = trackY + (trackHeight - thumbLength) * (Snap(scrollOffsetY_) / maxScrollY_);
            float thumbWidth = scrollBarWidth_ - 2.0f;
            float thumbX = trackX + (scrollBarWidth_ - thumbWidth) / 2.0f;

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
            rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(thumbX, thumbPos, thumbX + thumbWidth, thumbPos + thumbLength),
                thumbWidth / 2, thumbWidth / 2), scrollThumbBrush_.Get());
        }

        void DrawHorizontalScrollBar(ID2D1RenderTarget* rt, float viewportWidth) {
            if (maxScrollX_ <= 0.0f) return;   // 无滚动量，避免除零
            float trackX = arrangedRect_.x;
            float trackY = arrangedRect_.y + arrangedRect_.height - scrollBarWidth_;
            float trackWidth = viewportWidth;

            if (!scrollTrackBrush_) rt->CreateSolidColorBrush(scrollTrackColor_, scrollTrackBrush_.GetAddressOf());
            else scrollTrackBrush_->SetColor(scrollTrackColor_);
            rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(trackX, trackY, trackX + trackWidth, trackY + scrollBarWidth_),
                scrollBarWidth_ / 2, scrollBarWidth_ / 2), scrollTrackBrush_.Get());

            float thumbLength = max(scrollBarMinLength_, trackWidth * (trackWidth / (maxScrollX_ + trackWidth)));
            float thumbPos = trackX + (trackWidth - thumbLength) * (Snap(scrollOffsetX_) / maxScrollX_);
            float thumbHeight = scrollBarWidth_ - 2.0f;
            float thumbY = trackY + (scrollBarWidth_ - thumbHeight) / 2.0f;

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
            rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(thumbPos, thumbY, thumbPos + thumbLength, thumbY + thumbHeight),
                thumbHeight / 2, thumbHeight / 2), scrollThumbBrush_.Get());
        }

        // 成员变量
        std::vector<std::shared_ptr<TreeNode>> roots_;
        std::vector<std::shared_ptr<TreeNode>> visibleNodes_;
        std::vector<RowPlacement> rowLayout_;
        mutable viewcore::RowMetrics rowMetrics_;
        mutable bool rowMetricsDirty_ = true;
        mutable uint64_t rowMetricsVersion_ = 0;
        std::unordered_map<TreeNode*, float> nodeRowHeights_;
        std::unordered_map<TreeNode*, float> autoNodeHeights_;
        uint64_t autoRowMeasureSignature_ = 0;
        bool autoMetricsRunning_ = false;
        std::unordered_map<TreeNode*, ExpandAnimEntry> expandAnim_;
        float expandAnimationDuration_ = DefaultExpandAnimationDuration;
        bool expandAnimationActive_ = false;
        NodeLabelProvider nodeLabelProvider_;
        std::unordered_map<TreeNode*, std::unordered_map<int, std::shared_ptr<UIElement>>> nodeContents_;
        std::unordered_map<TreeNode*, std::unordered_map<int, std::shared_ptr<UIElement>>> nodeContentCache_;
        NodeContentProvider nodeContentProvider_;
        Thickness nodeContentPadding_{ 4.0f };
        Connection contentHoverConnection_;
        Label::RichTextClip richClip_ = Label::RichTextClip::Clip;
        std::function<void(std::shared_ptr<TreeNode>)> lazyLoader_;
        AsyncTreeChildrenFetcher asyncLazyLoader_;
        std::unordered_map<TreeNode*, std::shared_ptr<AsyncNodeChildrenState>> asyncNodeChildren_;
        AsyncCellFetcher asyncNodeLabelFetcher_;
        std::unordered_map<int, std::vector<ViewLabelData>> asyncNodeLabelCache_;
        viewcore::FetchFlow<AsyncCellBatch> asyncNodeLabelFlow_;
        std::shared_ptr<std::atomic<bool>> asyncNodeAlive_ = std::make_shared<std::atomic<bool>>(true);
        bool asyncNodeLoading_ = false;
        bool asyncNodeLabelFailed_ = false;
        std::wstring asyncNodeLabelError_;
        std::wstring asyncLoadingText_ = L"...";
        std::wstring asyncFailedText_ = L"!";
        int asyncNodeFirst_ = 0, asyncNodeCount_ = 0;
        std::unordered_map<Label*, uint64_t> nodeLabelApplied_;
        uint64_t nodeLabelVersion_ = 1;
        std::function<bool(const std::shared_ptr<TreeNode>&)> filter_;
        int defaultExpandDepth_ = -1;
        std::shared_ptr<TreeNode> selectedNode_;
        std::shared_ptr<TreeNode> hoveredNode_;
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
        float rowHeight_, indent_, headerHeight_;
        bool autoRowHeight_;
        viewcore::SizeRange autoRowHeightRange_;
        float autoRowHeightPadding_ = 2.0f;
        bool headerVisible_;
        int columnCount_;
        std::vector<float> columnWidths_;
        bool autoColumnWidth_;
        viewcore::SizeRange autoColumnWidthRange_;
        Thickness autoColumnPadding_;
        int autoColumnWidthSampleRows_;
        std::vector<TreeNode*> autoColumnSampleKeys_;
        std::vector<float> autoColumnWidths_;
        std::unordered_set<int> columnWidthOverrides_;
        bool autoColumnDirty_ = true;
        bool autoColumnRefreshCached_ = false;
        std::shared_ptr<Label> autoSizeProbe_;
        bool stretchLastColumn_ = true;   // 内容窄于视口时，多余宽度补给最后一列
        std::vector<std::wstring> headerLabels_;
        float indicatorWidth_, indicatorHeightRatio_;
        D2D1_COLOR_F indicatorColor_;
        float indicatorAnimSpeed_;
        float indicatorY_, targetIndicatorY_;
        float indicatorX_, targetIndicatorX_;
        IndicatorMotion indicatorMotion_ = IndicatorMotion::Snap;
        int indicatorDepth_ = -1;
        float indicatorHorizontalStart_ = 0.0f;
        float indicatorHorizontalElapsed_ = 0.0f;
        float indicatorHorizontalProgress_ = 1.0f;
        bool indicatorInitialized_ = false;
        float scrollBarWidth_, scrollBarMinLength_;
        float scrollWheelStep_, scrollAnimationSpeed_, hoverAnimationSpeed_;
        D2D1_COLOR_F backgroundColor_, headerBackgroundColor_;
        D2D1_COLOR_F textColor_, headerTextColor_;
        D2D1_COLOR_F selectedColor_, hoverColor_, gridLineColor_, borderColor_;
        D2D1_COLOR_F scrollTrackColor_, scrollThumbColor_, scrollHoverThumbColor_;
        float verticalScrollHoverProgress_, horizontalScrollHoverProgress_;
        bool isVerticalHovered_, isHorizontalHovered_;
        // ---- 扩展状态 ----
        SelectionMode selectionMode_ = SelectionMode::Single;
        bool alternatingRowColors_ = false;
        D2D1_COLOR_F alternateRowColor_ = D2D1::ColorF(0.97f, 0.97f, 0.97f, 1.0f);
        bool showGrid_ = true;
        bool buttonMode_ = false;
        float buttonSpacing_ = 3.0f;
        float buttonCornerRadius_ = 6.0f;
        bool rootDecorated_ = true;
        bool sortingEnabled_ = false;
        int sortColumn_ = -1;
        bool sortAscending_ = true;
        bool checkableMode_ = false;
        CheckMode checkMode_ = CheckMode::Linked;
        std::unordered_map<TreeNode*, float> checkAnim_;
        D2D1_COLOR_F checkBoxColor_ = CheckBox::DefaultBoxColor;
        D2D1_COLOR_F checkMarkColor_ = CheckBox::DefaultCheckColor;
        DWORD lastClickTick_ = 0;
        int lastClickIndex_ = -1;
        std::shared_ptr<TreeNode> lastContextNode_;
        bool pressActive_ = false;
        bool marqueeActive_ = false;
        bool marqueeEnabled_ = true;
        bool marqueeCheckSync_ = false;
        float pressStartCX_ = 0, pressStartCY_ = 0, marqueeCurCX_ = 0, marqueeCurCY_ = 0;
        ComPtr<ID2D1SolidColorBrush> marqueeFillBrush_, marqueeBorderBrush_;
        // 移除 textFormat_，改用 FontManager
        ComPtr<ID2D1SolidColorBrush> bgBrush_, headerBgBrush_;
        ComPtr<ID2D1SolidColorBrush> textBrush_, headerTextBrush_;
        ComPtr<ID2D1SolidColorBrush> selectedBrush_, hoverBrush_, indicatorBrush_, gridLineBrush_, borderBrush_;
        ComPtr<ID2D1SolidColorBrush> nodeBgBrush_;
        ComPtr<ID2D1SolidColorBrush> scrollTrackBrush_, scrollThumbBrush_;
        ComPtr<ID2D1SolidColorBrush> alternateBrush_, checkboxBrush_, iconBrush_;
    };

} // namespace ZufyUI
