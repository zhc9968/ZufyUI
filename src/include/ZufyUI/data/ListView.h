#pragma once
#include "ZufyUI/data/ViewCore.h"
#include "ZufyUI/controls/InputScrollingControls.h"
#include "ZufyUI/data/DataEditing.h"

namespace ZufyUI {

    // ==================== 列表视图 ListView ====================
    class ListView : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::List; }
        std::wstring_view GetStyleControlType() const override { return L"ListView"; }
        StyleState GetStyleState() const override {
            // Item hover is painted through each row's explicit StyleState;
            // the full-viewport root must stay out of Hover.
            return static_cast<StyleState>(
                static_cast<uint32_t>(UIElement::GetStyleState()) &
                ~static_cast<uint32_t>(StyleState::Hover));
        }
    public:
        // 默认样式
        inline static float DefaultItemHeight = 28.0f;
        inline static D2D1_COLOR_F DefaultBackgroundColor = D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultTextColor = D2D1::ColorF(0.0f, 0.0f, 0.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultSelectedColor = D2D1::ColorF(0.7f, 0.85f, 1.0f, 1.0f);
        inline static D2D1_COLOR_F DefaultHoverColor = D2D1::ColorF(0.9f, 0.9f, 0.9f, 1.0f);
        inline static D2D1_COLOR_F DefaultIndicatorColor = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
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
        inline static float DefaultAutoItemHeightMin = 8.0f;
        inline static float DefaultAutoItemHeightMax = 4096.0f;
        inline static float DefaultWidth = 200.0f;
        inline static float DefaultHeight = 200.0f;
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 1.0f;

        // 信号
        ZSignal<int> SelectionChanged;   // 选中项变化
        ZSignal<int> ItemClicked;        // 项目被点击
        ZSignal<int> ItemDoubleClicked;  // 项目双击
        ZSignal<std::vector<int>> SelectionChangedMulti;  // 多选集合变化
        ZSignal<int, bool> ItemCheckStateChanged;         // 项勾选变化
        ZSignal<int> ItemRightClicked;                    // 右键点击项（传行号；可配合 SetContextMenuFactory + GetContextRow）
        ZSignal<DataEditRequest> EditStarted;
        ZSignal<DataEditRequest, std::wstring> EditCommitted;
        ZSignal<DataEditRequest> EditCanceled;
        ZSignal<DataEditRequest, std::wstring> EditValidationFailed;
        ZSignal<std::exception_ptr> AsyncLoadFailed;
        int GetContextRow() const { return lastContextRow_; }   // 最近一次右键所在行（-1=无）
        // 坐标换算辅助：内容坐标 <-> 控件本地坐标（含滚动偏移），避免散落各处 `arrangedRect_... - Snap(scrollOffset...)`
        // ListView 只有纵向滚动，X 无滚动偏移。
        float ContentToLocalX(float cx) const { return arrangedRect_.x + cx; }
        float ContentToLocalY(float cy) const { return arrangedRect_.y - Snap(scrollOffsetY_) + cy; }
        float LocalToContentX(float lx) const { return lx - arrangedRect_.x; }
        float LocalToContentY(float ly) const { return ly - arrangedRect_.y + Snap(scrollOffsetY_); }

        // 选择模式
        enum class SelectionMode { Single, Extended, Multi, None };

        ListView()
            : selectedIndex_(-1), hoveredIndex_(-1),
            scrollY_(), scrollOffsetY_(scrollY_.offset), targetScrollOffsetY_(scrollY_.target), maxScrollY_(scrollY_.maxOffset),
            showScrollBar_(false), isDraggingScroll_(false),
            dragStartMouseY_(0.0f), dragStartScrollY_(0.0f),
            itemHeight_(DefaultItemHeight),
            autoItemHeight_(false),
            autoItemHeightRange_{ DefaultAutoItemHeightMin, DefaultAutoItemHeightMax },
            autoItemHeightPadding_(0.0f),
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
            textColor_(DefaultTextColor),
            selectedColor_(DefaultSelectedColor),
            hoverColor_(DefaultHoverColor),
            borderColor_(DefaultBorderColor),
            scrollTrackColor_(DefaultScrollTrackColor),
            scrollThumbColor_(DefaultScrollThumbColor),
            scrollHoverThumbColor_(DefaultScrollHoverThumbColor),
            scrollHoverProgress_(0.0f),
            isHovered_(false),
            isScrollBarHovered_(false),
            buttonMode_(false),
            buttonSpacing_(4.0f),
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
            // 使用字体管理器，不再创建本地 textFormat_
        }

        // 数据操作
        // Label 化：项 Label 的统一初始化（套用 ListView 字体/对齐/内边距，关闭自身缓存）
        ~ListView() override {
            if (edit_) edit_->Detach();
            DetachAllCustomContents();
            contentHoverConnection_.disconnect();
            if (asyncAlive_) asyncAlive_->store(false);
            asyncFlow_.Cancel();
            asyncLabelFlow_.Cancel();
            ReleaseRowPool();
        }
        void AttachWindowRecursive(Window* w) override {
            UIElement::AttachWindowRecursive(w);
            contentHoverConnection_.disconnect();
            if (w) {
                contentHoverConnection_ = w->HoverTick.connect([this] { SyncContentHover(); });
            }
        }

        void SetEditor(DataEditKind kind, std::vector<std::wstring> choices = {}) {
            DataEditorSpec spec;
            spec.kind = kind;
            spec.choices = std::move(choices);
            editSpec_ = std::move(spec);
        }
        void SetEditorFactory(DataEditorFactory factory) {
            editSpec_ = DataEditorSpec::Custom(std::move(factory));
        }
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
        bool BeginEdit(int row) {
            if (!edit_->CanEdit() || row < 0 || row >= GetItemCount() || IsItemDisabled(row)) return false;
            Rect bounds, clip;
            if (!ComputeEditAnchorRect(row, bounds, clip)) return false;
            DataEditRequest request;
            request.kind = DataEditRequest::Kind::ListItem;
            request.row = row;
            request.text = GetItemText(row);
            request.columnTitle = detail::DataEditText(L"Edit item", L"编辑条目");
            request.bounds = bounds;
            request.view = this;
            return edit_->Begin(this, std::move(request), editSpec_);
        }
        void PrepareItemLabel(std::shared_ptr<Label>& lb) {
            if (!lb) return;
            lb->SetUseCache(false);
            lb->SetFont(GetEffectiveFontSpec());
            lb->SetAlignment(Label::HAlign::Left, Label::VAlign::Center);
            lb->SetPadding(0.0f);
            lb->SetRichTextClip(richClip_);
        }
        void SetRichTextClip(Label::RichTextClip mode) {
            richClip_ = mode;
            for (auto& item : items_) if (item) item->SetRichTextClip(mode);
            for (auto& item : pool_) if (item) item->SetRichTextClip(mode);
            for (auto& kv : richRows_) if (kv.second) kv.second->SetRichTextClip(mode);
            RequestRepaint();
        }
        void OnFontChanged() override {
            for (auto& item : items_) if (item) PrepareItemLabel(item);
            for (auto& item : pool_) if (item) PreparePoolLabel(item);
            for (auto& kv : richRows_) if (kv.second) PrepareItemLabel(kv.second);
            UIElement::OnFontChanged();
        }
        void AddItemWidget(std::shared_ptr<Label> label) {
            if (!label) return;
            auto _rg = RenderGuard();
            viewDirty_ = true;
            PrepareItemLabel(label);
            if (virtual_) {
                if (virtualProvider_ || asyncFetcher_) return;
                int src = GetItemCount();
                ++virtualCount_;
                virtualOverrides_[src] = label->GetText();
                label->SetParent(this);
                richRows_[src] = label;
                autoItemHeights_.erase(src);
            } else {
                items_.push_back(label);
                customContents_.push_back(nullptr);
                label->SetParent(this);
                autoItemHeights_.erase(GetItemCount() - 1);
            }
            itemMetricsDirty_ = true;
            if (batchUpdate_ == 0) { UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
        }
        using ItemContentProvider = std::function<std::shared_ptr<UIElement>(int)>;
        bool AddItemContent(std::shared_ptr<UIElement> content, const std::wstring& text = {}) {
            if (!content || ContentRowOf(content.get()) >= 0) return false;
            if (content->GetParent() && content->GetParent() != this) return false;
            auto _rg = RenderGuard();
            if (virtual_) {
                if (virtualProvider_ || asyncFetcher_) return false;
                const int src = GetItemCount();
                ++virtualCount_;
                virtualOverrides_[src] = text;
                virtualContents_[src] = content;
                content->SetParent(this);
                viewDirty_ = true;
            }
            else {
                auto label = std::make_shared<Label>(text);
                label->SetTextColor(Color(textColor_.r, textColor_.g, textColor_.b, textColor_.a));
                AddItemWidget(label);
                customContents_.back() = content;
                content->SetParent(this);
            }
            const int added = GetItemCount() - 1;
            autoItemHeights_.erase(added);
            itemMetricsDirty_ = true;
            childrenView_.clear(); childrenDirty_ = true;
            if (batchUpdate_ == 0) { UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
            return true;
        }
        bool SetItemContent(int row, std::shared_ptr<UIElement> content) {
            if (!content || row < 0 || row >= GetItemCount()) return false;
            const int owner = ContentRowOf(content.get());
            if (owner >= 0 && owner != row) return false;
            if (content->GetParent() && content->GetParent() != this) return false;
            CancelEditForModelChange();
            auto _rg = RenderGuard();
            childrenView_.clear();
            if (virtual_) {
                if (auto it = virtualContents_.find(row); it != virtualContents_.end() && it->second != content)
                    it->second->SetParent(nullptr);
                if (auto it = contentProviderCache_.find(row); it != contentProviderCache_.end()) {
                    it->second->SetParent(nullptr);
                    contentProviderCache_.erase(it);
                }
                virtualContents_[row] = content;
                content->SetParent(this);
            }
            else {
                if (row >= (int)customContents_.size()) customContents_.resize((size_t)row + 1);
                if (customContents_[(size_t)row] && customContents_[(size_t)row] != content)
                    customContents_[(size_t)row]->SetParent(nullptr);
                customContents_[(size_t)row] = content;
                content->SetParent(this);
            }
            autoItemHeights_.erase(row);
            itemMetricsDirty_ = true;
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            InvalidateLayout(); RequestRepaint();
            return true;
        }
        bool ClearItemContent(int row) {
            if (row < 0 || row >= GetItemCount()) return false;
            CancelEditForModelChange();
            auto _rg = RenderGuard();
            std::shared_ptr<UIElement> old;
            childrenView_.clear();
            if (virtual_) {
                if (auto it = virtualContents_.find(row); it != virtualContents_.end()) {
                    old = it->second; virtualContents_.erase(it);
                }
                if (auto it = contentProviderCache_.find(row); it != contentProviderCache_.end()) {
                    if (!old) old = it->second;
                    else it->second->SetParent(nullptr);
                    contentProviderCache_.erase(it);
                }
            }
            else if (row < (int)customContents_.size()) {
                old = customContents_[(size_t)row];
                customContents_[(size_t)row].reset();
            }
            if (old) old->SetParent(nullptr);
            autoItemHeights_.erase(row);
            itemMetricsDirty_ = true;
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            InvalidateLayout(); RequestRepaint();
            return true;
        }
        bool SetItemContentProvider(int count, ItemContentProvider provider) {
            if (count < 0) return false;
            auto _rg = RenderGuard();
            CancelEditForModelChange();
            SetItemCount(count);
            itemContentProvider_ = std::move(provider);
            viewDirty_ = true; childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            InvalidateLayout(); RequestRepaint();
            return true;
        }
        void SetItemContentPadding(const Thickness& padding) {
            itemContentPadding_ = padding;
            autoItemHeights_.clear();
            autoItemMeasureWidth_ = -1e30f;
            itemMetricsDirty_ = true;
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            InvalidateLayout(); RequestRepaint();
        }
        const Thickness& GetItemContentPadding() const { return itemContentPadding_; }
        std::shared_ptr<UIElement> GetItemContent(int row) const {
            if (row < 0 || row >= GetItemCount()) return nullptr;
            if (virtual_) {
                if (auto it = virtualContents_.find(row); it != virtualContents_.end()) return it->second;
                if (auto it = contentProviderCache_.find(row); it != contentProviderCache_.end()) return it->second;
                return nullptr;
            }
            return row < (int)customContents_.size() ? customContents_[(size_t)row] : nullptr;
        }
        size_t GetCachedItemContentCount() const { return contentProviderCache_.size(); }
        void AddItem(const std::wstring& text) {
            if (virtual_) {
                auto _rg = RenderGuard();
                if (virtualProvider_ || asyncFetcher_) return;
                int src = GetItemCount();
                ++virtualCount_;
                virtualOverrides_[src] = text;
                viewDirty_ = true;
                if (batchUpdate_ == 0) { UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
                return;
            }
            auto label = std::make_shared<Label>(text);
            label->SetTextColor(Color(textColor_.r, textColor_.g, textColor_.b, textColor_.a));
            AddItemWidget(label);
        }
        void InsertItem(int index, std::shared_ptr<Label> label) {
            auto _rg = RenderGuard();
            viewDirty_ = true;
            if (index < 0 || index >(int)items_.size() || !label) return;
            PrepareItemLabel(label);
            items_.insert(items_.begin() + index, label);
            customContents_.insert(customContents_.begin() + index, nullptr);
            label->SetParent(this);
            ShiftHeightMapForInsert(itemHeightOverrides_, index, 1);
            ShiftHeightMapForInsert(autoItemHeights_, index, 1);
            itemMetricsDirty_ = true;
            if (selectedIndex_ >= index) selectedIndex_++;
            ShiftMultiSelForInsert(index, 1);
            if (batchUpdate_ == 0) { UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
        }
        void InsertItem(int index, const std::wstring& text) {
            auto label = std::make_shared<Label>(text);
            label->SetTextColor(Color(textColor_.r, textColor_.g, textColor_.b, textColor_.a));
            InsertItem(index, label);
        }
        // P1：批量增删。BeginUpdate 期间挂起刷新，EndUpdate 统一刷新一次（批量添加 N 项只刷新一次）
        void BeginUpdate() { ++batchUpdate_; }
        void EndUpdate() {
            if (batchUpdate_ > 0 && --batchUpdate_ == 0) { UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
        }
        int batchUpdate_ = 0;
        void RemoveItem(int index) {
            CancelEditForModelChange();
            if (virtual_) {
                if (virtualProvider_ || asyncFetcher_ || asyncLabelFetcher_) return;
                if (index < 0 || index >= GetItemCount()) return;
                auto _rg = RenderGuard();
                auto shiftKey = [index](int key) { return key > index ? key - 1 : key; };
                virtualOverrides_.erase(index);
                std::unordered_map<int, std::wstring> moved;
                for (auto& kv : virtualOverrides_) if (kv.first != index) moved[shiftKey(kv.first)] = std::move(kv.second);
                virtualOverrides_ = std::move(moved);
                auto remapMap = [&](auto& map) {
                    using Mapped = typename std::decay_t<decltype(map)>::mapped_type;
                    std::unordered_map<int, Mapped> next;
                    next.reserve(map.size());
                    for (auto& kv : map) {
                        if (kv.first == index) {
                            if constexpr (std::is_same_v<Mapped, std::shared_ptr<UIElement>>)
                                if (kv.second) kv.second->SetParent(nullptr);
                            if constexpr (std::is_same_v<Mapped, std::shared_ptr<Label>>)
                                if (kv.second) kv.second->SetParent(nullptr);
                            continue;
                        }
                        next[shiftKey(kv.first)] = std::move(kv.second);
                    }
                    map = std::move(next);
                };
                remapMap(virtualContents_);
                remapMap(contentProviderCache_);
                remapMap(richRows_);
                remapMap(virtualLabelText_);
                remapMap(rowTextColors_);
                remapMap(rowTips_);
                {
                    std::unordered_set<int> next;
                    for (int r : disabledRows_) if (r != index) next.insert(shiftKey(r));
                    disabledRows_ = std::move(next);
                }
                ShiftHeightMapForRemove(itemHeightOverrides_, index);
                ShiftHeightMapForRemove(autoItemHeights_, index);
                itemMetricsDirty_ = true;
                --virtualCount_;
                selectedIndex_ = selectedIndex_ == index ? -1 : (selectedIndex_ > index ? selectedIndex_ - 1 : selectedIndex_);
                viewDirty_ = true; childrenDirty_ = true; lastChildrenSig_ = ~0ull;
                UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); return;
            }
            auto _rg = RenderGuard();
            viewDirty_ = true;
            if (index < 0 || index >= (int)items_.size()) return;
            {
                Label* p = items_[index].get();
                disabledItems_.erase(p);
                itemTextColors_.erase(p);
                itemTips_.erase(p);
            }
            childrenView_.clear();   // 即将释放该 Label，先清裸指针
            if (index < (int)customContents_.size() && customContents_[(size_t)index]) {
                customContents_[(size_t)index]->SetParent(nullptr);
                customContents_.erase(customContents_.begin() + index);
            } else if (index < (int)customContents_.size()) {
                customContents_.erase(customContents_.begin() + index);
            }
            items_.erase(items_.begin() + index);
            ShiftHeightMapForRemove(itemHeightOverrides_, index);
            ShiftHeightMapForRemove(autoItemHeights_, index);
            itemMetricsDirty_ = true;
            if (selectedIndex_ == index) selectedIndex_ = -1;
            else if (selectedIndex_ > index) selectedIndex_--;
            {
                std::unordered_set<int> ns;
                for (int s : multiSel_) { if (s == index) continue; ns.insert(s > index ? s - 1 : s); }
                multiSel_ = std::move(ns);
            }
            {
                std::unordered_set<int> nc;
                for (int s : checked_) { if (s == index) continue; nc.insert(s > index ? s - 1 : s); }
                checked_ = std::move(nc);
            }
            if (batchUpdate_ == 0) { UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
        }
        void Clear() {
            CancelEditForModelChange();
            batchUpdate_ = 0;
            ReleaseRowPool();
            auto _rg = RenderGuard();
            childrenView_.clear(); childrenDirty_ = true;   // 立即清空（GetChildren 纯读化后防悬垂）
            viewDirty_ = true;
            if (asyncFlow_) asyncFlow_.Cancel();
            if (asyncLabelFlow_) asyncLabelFlow_.Cancel();
            virtual_ = false; virtualProvider_ = nullptr;
            asyncFetcher_ = nullptr; asyncLabelFetcher_ = nullptr;
            asyncCache_.clear(); asyncLabelCache_.clear();
            asyncLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            asyncWanted_.clear(); asyncPending_.clear(); asyncRangeIndex_ = 0;
            asyncLabelWanted_.clear(); asyncLabelPending_.clear(); asyncLabelRangeIndex_ = 0;
            virtualCount_ = 0; virtualOverrides_.clear();
            DetachAllCustomContents();
            items_.clear();
            vtext_.clear();
            richRows_.clear();
            hiddenRows_.clear();
            disabledRows_.clear();
            filter_ = nullptr;
            viewCmp_ = nullptr;
            viewSortActive_ = false;
            multiSel_.clear();
            checked_.clear();
            disabledItems_.clear();
            itemTextColors_.clear();
            itemTips_.clear();
            rowTextColors_.clear();
            itemHeightOverrides_.clear();
            autoItemHeights_.clear();
            autoItemMeasureWidth_ = -1e30f;
            itemMetricsDirty_ = true;
            selectedIndex_ = -1;
            hoveredIndex_ = -1;
            scrollOffsetY_ = 0.0f;
            targetScrollOffsetY_ = 0.0f;
            maxScrollY_ = 0.0f;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetItem(int index, std::shared_ptr<Label> label) {
            CancelEditForModelChange();
            auto _rg = RenderGuard();
            viewDirty_ = true;
            if (!label) return;
            if (virtual_) {   // 虚拟模式：替换该源行为富项整行
                if (index < 0 || index >= GetItemCount()) return;
                if (auto it = virtualContents_.find(index); it != virtualContents_.end()) {
                    if (it->second) it->second->SetParent(nullptr);
                    virtualContents_.erase(it);
                }
                if (auto it = contentProviderCache_.find(index); it != contentProviderCache_.end()) {
                    if (it->second) it->second->SetParent(nullptr);
                    contentProviderCache_.erase(it);
                }
                PrepareItemLabel(label); label->SetParent(this);
                richRows_[index] = label; virtualOverrides_[index] = label->GetText();
                autoItemHeights_.erase(index);
                itemMetricsDirty_ = true;
                childrenDirty_ = true; InvalidateLayout(); RequestRepaint();
                return;
            }
            if (index < 0 || index >= (int)items_.size()) return;
            Label* oldP = items_[index].get();
            Label* newP = label.get();
            if (oldP && oldP != newP) {
                if (disabledItems_.count(oldP)) { disabledItems_.erase(oldP); disabledItems_.insert(newP); }
                auto itc = itemTextColors_.find(oldP);
                if (itc != itemTextColors_.end()) { itemTextColors_[newP] = itc->second; itemTextColors_.erase(itc); }
                auto itt = itemTips_.find(oldP);
                if (itt != itemTips_.end()) { itemTips_[newP] = itt->second; itemTips_.erase(itt); }
            }
            items_[index] = label;
            if (index < (int)customContents_.size() && customContents_[(size_t)index])
                customContents_[(size_t)index]->SetParent(nullptr);
            if (index < (int)customContents_.size()) customContents_[(size_t)index].reset();
            childrenView_.clear(); childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            PrepareItemLabel(label);
            label->SetParent(this);
            autoItemHeights_.erase(index);
            itemMetricsDirty_ = true;
            InvalidateLayout();
            RequestRepaint();
        }
        void SetItem(int index, const std::wstring& text) {
            auto _rg = RenderGuard();
            if (virtual_) {
                if (index < 0 || index >= GetItemCount()) return;
                virtualOverrides_[index] = text;
                auto it = richRows_.find(index);
                if (it != richRows_.end() && it->second) it->second->SetTextFast(text);
                autoItemHeights_.erase(index);
                itemMetricsDirty_ = true;
                childrenDirty_ = true;
                UpdateScrollInfo();
                InvalidateLayout();
                RequestRepaint();
                return;
            }
            auto label = std::make_shared<Label>(text);
            label->SetTextColor(Color(textColor_.r, textColor_.g, textColor_.b, textColor_.a));
            SetItem(index, label);
        }
        std::shared_ptr<Label> GetItemLabel(int index) const {
            if (virtual_) { auto it = richRows_.find(index); return it != richRows_.end() ? it->second : nullptr; }
            if (index < 0 || index >= (int)items_.size()) return nullptr;
            return items_[index];
        }
        std::wstring GetItemText(int index) const { return SourceText(index); }


        // ---------- 扩展：插入 / 移动 / 排序 ----------
        void InsertItems(int index, const std::vector<std::wstring>& texts) {
            auto _rg = RenderGuard();
            viewDirty_ = true;
            if (index < 0 || index > (int)items_.size()) index = (int)items_.size();
            for (int k = 0; k < (int)texts.size(); ++k) {
                auto label = std::make_shared<Label>(texts[k]);
                label->SetTextColor(Color(textColor_.r, textColor_.g, textColor_.b, textColor_.a));
                PrepareItemLabel(label);
                items_.insert(items_.begin() + index + k, label);
                customContents_.insert(customContents_.begin() + index + k, nullptr);
                label->SetParent(this);
            }
            ShiftHeightMapForInsert(itemHeightOverrides_, index, (int)texts.size());
            ShiftHeightMapForInsert(autoItemHeights_, index, (int)texts.size());
            itemMetricsDirty_ = true;
            ShiftMultiSelForInsert(index, (int)texts.size());
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        bool MoveItem(int from, int to) {
            CancelEditForModelChange();
            auto _rg = RenderGuard();
            viewDirty_ = true;
            if (from < 0 || from >= (int)items_.size()) return false;
            if (to < 0 || to >= (int)items_.size()) return false;
            auto item = items_[from];
            auto content = (from < (int)customContents_.size()) ? customContents_[(size_t)from] : nullptr;
            items_.erase(items_.begin() + from);
            if (from < (int)customContents_.size()) customContents_.erase(customContents_.begin() + from);
            items_.insert(items_.begin() + to, item);
            customContents_.insert(customContents_.begin() + to, content);
            std::vector<int> order(items_.size());
            for (int i = 0; i < (int)order.size(); ++i) order[(size_t)i] = i;
            // Height metadata follows the moved source row.
            if (from < to) {
                for (int i = from; i < to; ++i) order[(size_t)i] = i + 1;
                order[(size_t)to] = from;
            } else if (to < from) {
                order[(size_t)to] = from;
                for (int i = to + 1; i <= from; ++i) order[(size_t)i] = i - 1;
            }
            auto remapHeights = [&](std::unordered_map<int, float>& map) {
                std::unordered_map<int, float> moved;
                moved.reserve(map.size());
                for (int ni = 0; ni < (int)order.size(); ++ni) {
                    auto it = map.find(order[(size_t)ni]);
                    if (it != map.end()) moved[ni] = it->second;
                }
                map = std::move(moved);
            };
            remapHeights(itemHeightOverrides_);
            remapHeights(autoItemHeights_);
            itemMetricsDirty_ = true;
            SetSelectedIndex(to);   // 选中跟随被移动项，并触发 SelectionChanged / EnsureVisible
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
            return true;
        }
        void SwapItems(int a, int b) {
            CancelEditForModelChange();
            auto _rg = RenderGuard();
            viewDirty_ = true;
            if (a < 0 || a >= (int)items_.size() || b < 0 || b >= (int)items_.size()) return;
            std::swap(items_[a], items_[b]);
            if (a < (int)customContents_.size() && b < (int)customContents_.size())
                std::swap(customContents_[(size_t)a], customContents_[(size_t)b]);
            SwapHeightMapEntries(itemHeightOverrides_, a, b);
            SwapHeightMapEntries(autoItemHeights_, a, b);
            itemMetricsDirty_ = true;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        // cmp 返回 true 表示 a 应排在 b 之前
        void SortItems(std::function<bool(const std::wstring&, const std::wstring&)> cmp) {
            CancelEditForModelChange();
            if (virtual_) {   // 虚拟模式数据在 vtext_，items_ 为空：显式忽略，而不是"静默排了个空表"
                detail::LogWarning(L"ListView", L"SortItems ignored: virtual mode (data lives in vtext_)");
                return;
            }
            const int n = (int)items_.size();
            std::vector<int> order((size_t)n);
            for (int i = 0; i < n; ++i) order[(size_t)i] = i;
            std::stable_sort(order.begin(), order.end(), [&](int ia, int ib) {
                const auto& a = items_[(size_t)ia];
                const auto& b = items_[(size_t)ib];
                return cmp(a ? a->GetText() : L"", b ? b->GetText() : L"");
            });
            ReorderItems(order);
            multiSel_.clear(); selectedIndex_ = -1;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void ScrollToItem(int index) { EnsureVisible(index); RequestRepaint(); }

        // ---------- 扩展：多选 ----------
        void SetSelectionMode(SelectionMode mode) { selectionMode_ = mode; ClearMultiSelection(); RequestRepaint(); }
        SelectionMode GetSelectionMode() const { return selectionMode_; }
        bool IsIndexSelected(int index) const {
            return index == selectedIndex_ || multiSel_.count(index) > 0;
        }
        std::vector<int> GetSelectedIndices() const {
            if (selectionMode_ == SelectionMode::Single) return selectedIndex_ >= 0 ? std::vector<int>{ selectedIndex_ } : std::vector<int>{};
            std::unordered_set<int> selected = multiSel_;
            if (selectedIndex_ >= 0) selected.insert(selectedIndex_);
            std::vector<int> v(selected.begin(), selected.end());
            std::sort(v.begin(), v.end());
            return v;
        }
        void ClearMultiSelection() { ClearSelection(); }
        void ClearSelection() {
            auto previous = CurrentSelectionSourceSet();
            const bool changed = selectedIndex_ >= 0 || !multiSel_.empty();
            multiSel_.clear();
            selectedIndex_ = -1;
            if (changed) {
                SelectionChanged(-1);
                EmitMultiSelection();
                UpdateIndicatorTarget();
                RequestRepaint();
            }
            SyncChecksWithSelection(previous);
        }
        void SelectAll() {
            if (selectionMode_ == SelectionMode::Single) return;
            auto previous = CurrentSelectionSourceSet();
            for (int i = 0; i < GetItemCount(); ++i) multiSel_.insert(i);
            EmitMultiSelection();
            SyncChecksWithSelection(previous);
            RequestRepaint();
        }
        void ToggleIndexSelection(int index) {
            if (index < 0 || index >= GetItemCount()) return;
            auto previous = CurrentSelectionSourceSet();
            if (multiSel_.count(index)) {
                multiSel_.erase(index);
                if (selectedIndex_ == index) selectedIndex_ = -1;
            }
            else {
                multiSel_.insert(index);
                selectedIndex_ = index;
            }
            SelectionChanged(selectedIndex_);
            EmitMultiSelection();
            RequestRepaint();
            SyncChecksWithSelection(previous);
        }

        void SetEmptyText(const std::wstring& text) { emptyText_ = text; RequestRepaint(); }
        std::wstring GetEmptyText() const { return emptyText_; }
        void SetAlternatingRowColors(bool enable) { alternatingRowColors_ = enable; RequestRepaint(); }
        bool GetAlternatingRowColors() const { return alternatingRowColors_; }
        void SetAlternatingRowColor(Color color) { MarkUserColor(); alternateRowColor_ = color.ToD2D(); alternateBrush_.Reset(); RequestRepaint(); }

        // 框选开关 / 框选与勾选同步
        void SetMarqueeEnabled(bool e) { marqueeEnabled_ = e; if (!e) { marqueeActive_ = false; pressActive_ = false; } RequestRepaint(); }
        bool IsMarqueeEnabled() const { return marqueeEnabled_; }
        void SetMarqueeCheckSync(bool e) { marqueeCheckSync_ = e; }
        bool IsMarqueeCheckSync() const { return marqueeCheckSync_; }
        std::vector<std::wstring> GetSelectedTexts() const {
            std::vector<std::wstring> out;
            for (int i : GetSelectedIndices()) out.push_back(GetItemText(i));
            return out;
        }
        // 每项状态数组（长度 = 项目数）：框选/选中 与 勾选 分开
        std::vector<bool> GetSelectionStates() const {
            std::vector<bool> v((size_t)GetItemCount(), false);
            for (int i = 0; i < GetItemCount(); ++i) v[i] = IsIndexSelected(i);
            return v;
        }
        std::vector<bool> GetCheckStates() const {
            std::vector<bool> v((size_t)GetItemCount(), false);
            for (int i = 0; i < GetItemCount(); ++i) v[i] = checked_.count(i) > 0;
            return v;
        }
        std::vector<int> GetCheckedIndices() const {
            std::vector<int> v(checked_.begin(), checked_.end());
            std::sort(v.begin(), v.end());
            return v;
        }
        // 勾选
        void SetCheckable(bool enable) {
            if (itemsCheckable_ == enable) return;
            itemsCheckable_ = enable;
            if (!enable) checked_.clear();
            autoItemHeights_.clear();
            itemMetricsDirty_ = true;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsCheckable() const { return itemsCheckable_; }
        void SetItemChecked(int index, bool checked) {
            if (index < 0 || index >= GetItemCount()) return;
            bool cur = checked_.count(index) > 0;
            if (cur == checked) return;
            if (checked) checked_.insert(index); else checked_.erase(index);
            ItemCheckStateChanged(index, checked);
            RequestRepaint();
        }
        bool IsItemChecked(int index) const { return checked_.count(index) > 0; }
        void SetCheckBoxColor(Color c) { checkBoxColor_ = c.ToD2D(); RequestRepaint(); }
        void SetCheckMarkColor(Color c) { checkMarkColor_ = c.ToD2D(); RequestRepaint(); }

        // 选择
        std::unordered_set<int> CurrentSelectionSourceSet() const {
            std::unordered_set<int> selected = multiSel_;
            if (selectedIndex_ >= 0) selected.insert(selectedIndex_);
            return selected;
        }
        void SyncChecksWithSelection(const std::unordered_set<int>& previous) {
            if (!marqueeCheckSync_ || !itemsCheckable_) return;
            std::unordered_set<int> now = CurrentSelectionSourceSet();
            std::unordered_set<int> affected = previous;
            affected.insert(now.begin(), now.end());
            for (int src : affected) {
                bool want = now.count(src) > 0;
                bool has = checked_.count(src) > 0;
                if (want == has) continue;
                if (want) checked_.insert(src); else checked_.erase(src);
                ItemCheckStateChanged(src, want);
            }
        }
        void SetSelectedIndex(int index) {
            if (index < -1 || index >= GetItemCount()) return;
            auto previous = CurrentSelectionSourceSet();
            multiSel_.clear();
            if (selectedIndex_ != index) {
                selectedIndex_ = index;
                SelectionChanged(selectedIndex_);
                EmitMultiSelection();
                EnsureVisible(selectedIndex_);
                UpdateIndicatorTarget();
                InvalidateLayout();
                RequestRepaint();
            }
            else {
                EmitMultiSelection();
            }
            SyncChecksWithSelection(previous);
        }
        int GetSelectedIndex() const { return selectedIndex_; }
        std::wstring GetSelectedText() const { return GetItemText(selectedIndex_); }

        // 按钮模式设置
        void SetButtonMode(bool enable) {
            if (buttonMode_ == enable) return;
            buttonMode_ = enable;
            itemMetricsDirty_ = true;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        bool IsButtonMode() const { return buttonMode_; }
        void SetButtonSpacing(float spacing) {
            spacing = max(0.0f, spacing);
            if (buttonSpacing_ == spacing) return;
            buttonSpacing_ = spacing;
            itemMetricsDirty_ = true;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }

        // ---------- 单项禁用 / 文字颜色 / ToolTip / 排序 ----------
        void SetItemDisabled(int index, bool disabled = true) {
            if (index < 0 || index >= GetItemCount()) return;
            if (virtual_) { if (disabled) disabledRows_.insert(index); else disabledRows_.erase(index); RequestRepaint(); return; }
            Label* p = items_[index].get();
            if (disabled) disabledItems_.insert(p); else disabledItems_.erase(p);
            if (items_[index]) items_[index]->SetEnabled(!disabled);   // Label 化：禁用态由 Label 画
            RequestRepaint();
        }
        bool IsItemDisabled(int index) const {
            if (virtual_) return disabledRows_.count(index) > 0;
            return index >= 0 && index < (int)items_.size() && disabledItems_.count(items_[index].get()) > 0;
        }

        void SetItemTextColor(int index, Color color) {
            if (index < 0 || index >= GetItemCount()) return;
            if (virtual_) { rowTextColors_[index] = color.ToD2D(); childrenDirty_ = true; RequestRepaint(); return; }
            itemTextColors_[items_[index].get()] = color.ToD2D();
            if (items_[index]) items_[index]->SetTextColor(color);   // Label 化：颜色由 Label 画
            RequestRepaint();
        }
        void ClearItemTextColor(int index) {
            if (index < 0 || index >= GetItemCount()) return;
            if (virtual_) { rowTextColors_.erase(index); childrenDirty_ = true; RequestRepaint(); return; }
            itemTextColors_.erase(items_[index].get());
            if (items_[index]) items_[index]->SetTextColor(Color(textColor_.r, textColor_.g, textColor_.b, textColor_.a));
            RequestRepaint();
        }

        void SetItemToolTip(int index, const std::wstring& tip) {
            if (index < 0 || index >= GetItemCount()) return;
            if (virtual_) { if (tip.empty()) rowTips_.erase(index); else rowTips_[index] = tip; return; }
            Label* p = items_[index].get();
            if (tip.empty()) itemTips_.erase(p); else itemTips_[p] = tip;
        }
        std::wstring GetItemToolTip(int index) const {
            if (index < 0 || index >= GetItemCount()) return L"";
            if (virtual_) { auto it = rowTips_.find(index); return it == rowTips_.end() ? std::wstring() : it->second; }
            auto it = itemTips_.find(items_[index].get());
            return it == itemTips_.end() ? std::wstring() : it->second;
        }

        void SetSortComparator(std::function<bool(const std::wstring&, const std::wstring&)> cmp) { sortComparator_ = std::move(cmp); }
        void Sort(bool ascending = true) {
            CancelEditForModelChange();
            auto _rg = RenderGuard();
            viewDirty_ = true;
            sortAscending_ = ascending;
            std::shared_ptr<Label> selLabel = (selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size()) ? items_[selectedIndex_] : nullptr;
            auto cmp = sortComparator_;
            const int n = (int)items_.size();
            std::vector<int> order((size_t)n);
            for (int i = 0; i < n; ++i) order[(size_t)i] = i;
            std::stable_sort(order.begin(), order.end(), [&](int ia, int ib) {
                const auto& a = items_[(size_t)ia];
                const auto& b = items_[(size_t)ib];
                std::wstring ta = a ? a->GetText() : L"";
                std::wstring tb = b ? b->GetText() : L"";
                if (ascending) return cmp ? cmp(ta, tb) : (ta < tb);
                return cmp ? cmp(tb, ta) : (ta > tb);
                });
            ReorderItems(order);
            selectedIndex_ = -1;
            if (selLabel) for (int i = 0; i < (int)items_.size(); ++i) if (items_[i] == selLabel) { selectedIndex_ = i; break; }
            multiSel_.clear(); checked_.clear();
            SelectionChanged(selectedIndex_);   // 排序使选中项复位/移动 → 通知外部同步
            UpdateScrollInfo(); UpdateIndicatorTarget(); RequestRepaint();
        }
        bool IsSortAscending() const { return sortAscending_; }
        void SetShowSortIndicator(bool show) { showSortIndicator_ = show; RequestRepaint(); }
        void SetSortIndicatorColor(Color color) { sortIndicatorColor_ = color.ToD2D(); sortIndicatorBrush_.Reset(); RequestRepaint(); }

        // 样式设置
        void SetItemHeight(float height) {
            // 行高必须为正：Draw/命中/VisibleRange 都要除以它，0 会触发浮点除零并转 int UB。
            itemHeight_ = max(1.0f, height);
            itemMetricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        float GetItemHeight() const { return itemHeight_; }
        void SetItemHeightAt(int sourceRow, float height) {
            if (sourceRow < 0 || sourceRow >= GetItemCount()) return;
            itemHeightOverrides_[sourceRow] = max(1.0f, height);
            itemMetricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        bool ClearItemHeightAt(int sourceRow) {
            if (itemHeightOverrides_.erase(sourceRow) == 0) return false;
            itemMetricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
            return true;
        }
        float GetItemHeightAt(int sourceRow) const {
            auto manual = itemHeightOverrides_.find(sourceRow);
            if (manual != itemHeightOverrides_.end()) return manual->second;
            if (autoItemHeight_) {
                auto measured = autoItemHeights_.find(sourceRow);
                if (measured != autoItemHeights_.end()) return measured->second;
            }
            return itemHeight_;
        }
        void SetAutoItemHeight(bool enable) {
            if (autoItemHeight_ == enable) return;
            autoItemHeight_ = enable;
            autoItemHeights_.clear();
            autoItemMeasureWidth_ = -1e30f;
            itemMetricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        bool IsAutoItemHeight() const { return autoItemHeight_; }
        void SetAutoItemHeightLimits(float minimum, float maximum) {
            autoItemHeightRange_ = viewcore::MakeSizeRange(minimum, maximum);
            autoItemHeights_.clear();
            itemMetricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        float GetAutoItemHeightMin() const { return autoItemHeightRange_.minimum; }
        float GetAutoItemHeightMax() const { return autoItemHeightRange_.maximum; }
        void SetAutoItemHeightPadding(float verticalPadding) {
            autoItemHeightPadding_ = max(0.0f, verticalPadding);
            autoItemHeights_.clear();
            itemMetricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        float GetAutoItemHeightPadding() const { return autoItemHeightPadding_; }
        void RecalculateItemHeights() {
            autoItemHeights_.clear();
            autoItemMeasureWidth_ = -1e30f;
            itemMetricsDirty_ = true;
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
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
        void SetTextColor(Color color) { MarkUserColor();
            textColor_ = color.ToD2D();
            for (auto& label : items_) {
                if (label && itemTextColors_.find(label.get()) == itemTextColors_.end()) label->SetTextColor(color);   // 单项已显式设色 → 不覆盖
            }
            textBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, color);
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
        static void SetDefaultItemHeight(float height) { DefaultItemHeight = height; }
        static void SetDefaultColors(Color bg, Color text, Color selected, Color hover, Color border) {
            DefaultBackgroundColor = bg.ToD2D();
            DefaultTextColor = text.ToD2D();
            DefaultSelectedColor = selected.ToD2D();
            DefaultHoverColor = hover.ToD2D();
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
            UpdateScrollInfo();
            if (pendingEnsureVisible_ >= 0 && finalRect.height > 0) {
                const int pending = pendingEnsureVisible_;
                pendingEnsureVisible_ = -1;
                EnsureVisible(pending);
            }
            UpdateIndicatorTarget();
            childrenDirty_ = true;
        }


        // Label 化：可见项 Label 作为子元素进入 Window 合成/事件/动画流程
        // 注意：必须在"滚动后"的坐标上 Arrange —— 因为 ComposeImpl 的裁剪剔除读 arrangedRect_，
        // 若只放变换、arrangedRect_ 停在原位，屏幕外的项会被误判为"裁剪区外"而整棵跳过（新项不出现）。
        void VisibleRange(int& first, int& last) const {
            first = 0; last = -1;
            EnsureView();
            EnsureItemMetrics();
            int vc = (int)view_.size();
            if (vc == 0) return;
            float snapped = Snap(scrollOffsetY_);
            first = itemMetrics_.FirstBottomAfter(snapped);
            last = itemMetrics_.LastTopBefore(snapped + max(0.0f, arrangedRect_.height));
            if (first >= vc) { first = vc; last = vc - 1; return; }
            if (last < first) last = first;
            if (first < 0) first = 0;
            last = min(last, vc - 1);
        }
        // 影响“可见子元素布局”的全部判据集中到一处 → 单一签名；以后新增状态只需改这里（防“加了状态忘了加判据”）
        uint64_t ChildrenSig() const {
            const_cast<ListView*>(this)->EnsureView();   // 保证 view_ 已更新（避免隐式契约）
            uint64_t s = 1469598103934665603ull;
            auto mix = [&](uint64_t v) { s = (s ^ v) * 1099511628211ull; };
            auto fb = [](float f) { uint32_t u; std::memcpy(&u, &f, sizeof(u)); return (uint64_t)u; };
            EnsureItemMetrics();
            mix(fb(Snap(scrollOffsetY_)));
            mix(fb(itemMetrics_.Total()));
            mix(autoItemHeight_ ? 1ull : 0ull);
            mix((uint64_t)view_.size());
            mix((uint64_t)(viewVersion_ + 1));
            mix(itemsCheckable_ ? 1ull : 0ull);
            mix(fb(arrangedRect_.x)); mix(fb(arrangedRect_.y));
            mix(fb(arrangedRect_.width)); mix(fb(arrangedRect_.height));
            return s;
        }
        void RefreshChildren() override {   // 只在 update/layout 阶段（UI 线程）调用；GetChildren 不再改树
            float snapped = Snap(scrollOffsetY_);
            EnsureView();
            EnsureItemMetrics();
            if (autoItemHeight_) {
                for (int pass = 0; pass < 4; ++pass) {
                    if (!MeasureAutoVisibleItems()) break;
                    EnsureItemMetrics();
                }
            }
            // 命中缓存要覆盖所有影响子元素布局的输入：滚动量、可见数、视图版本、行高、勾选框、容器矩形。
            uint64_t sig = ChildrenSig();
            if (!childrenDirty_ && sig == lastChildrenSig_)
                return;
            childrenDirty_ = false;
            lastChildrenSig_ = sig;
            childrenView_.clear();
            std::unordered_set<int> visibleProviderRows;
            float left = arrangedRect_.x + (buttonMode_ ? 4.0f : 0.0f) + 8.0f;   // 按钮模式 itemRect 左移 4（与原绘制一致）
            if (itemsCheckable_) left += 15.0f + 6.0f;
            float right = arrangedRect_.x + arrangedRect_.width - (showScrollBar_ ? scrollBarWidth_ : 0) - 8.0f;
            float w = right - left; if (w < 0.0f) w = 0.0f;
            int first, last; VisibleRange(first, last);
            RequestAsyncRows(first, last);
            int need = last - first + 1; if (need < 0) need = 0;
            EnsureRowPool(need);
            for (int vi = first; vi <= last; ++vi) {
                int src = (vi >= 0 && vi < (int)view_.size()) ? view_[vi] : -1;
                if (src < 0) continue;
                const float rowHeight = RowHeightAtVisible(vi);
                float y = arrangedRect_.y + RowTopAt(vi) - snapped;      // 就地摆到滚动后的位置
                auto rowRect = [&](UIElement* el) {
                    float b = max(3.0f, el ? el->GetBleed() : 3.0f);   // 读元素自身 bleed（阴影/出血不被固定 3px 切掉）
                    return Rect(left, y - b, w, rowHeight + b * 2.0f);
                    };
                Rect rowClip(arrangedRect_.x, arrangedRect_.y,
                    arrangedRect_.width - (showScrollBar_ ? scrollBarWidth_ : 0.0f), arrangedRect_.height);
                if (auto content = ResolveItemContent(src)) {
                    if (!virtualContents_.count(src)) visibleProviderRows.insert(src);
                    const Rect contentRect = ComputeItemContentRect(vi);
                    content->Measure(Size(contentRect.width, contentRect.height));
                    content->Arrange(contentRect);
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
                std::shared_ptr<Label> rich = nullptr;
                if (virtual_) { auto it = richRows_.find(src); if (it != richRows_.end()) rich = it->second; }
                else if (src < (int)items_.size()) rich = items_[src];
                if (rich) { rich->Measure(Size(w, rowHeight)); rich->Arrange(rowRect(rich.get())); rich->SetClipRect(rowClip); childrenView_.push_back(rich.get()); continue; }
                int k = vi - first;
                auto& lb = pool_[k];
                if (!lb) continue;
                BindPoolLabelForWidth(k, src, w);
                lb->Measure(Size(w, rowHeight));
                {   // 颜色每帧设（Label::SetTextColor 颜色没变会短路）——修"颜色改了看不到"
                    auto cIt = rowTextColors_.find(src);
                    D2D1_COLOR_F tc = (cIt != rowTextColors_.end()) ? cIt->second : textColor_;
                    lb->SetTextColor(Color(tc.r, tc.g, tc.b, tc.a));
                }
                lb->Arrange(rowRect(lb.get()));
                lb->SetClipRect(rowClip);              // 裁到内容视口（不压滚动条）
                childrenView_.push_back(lb.get());
            }
            // Provider-created controls are viewport-owned. Pinned content set
            // through Add/SetItemContent stays alive, while provider cache only
            // keeps currently visible rows (plus provider-owned external refs).
            // Detaching through SetParent recursively clears hover/focus/capture.
            for (auto it = contentProviderCache_.begin(); it != contentProviderCache_.end(); ) {
                if (!visibleProviderRows.count(it->first)) {
                    if (it->second) it->second->SetParent(nullptr);
                    it = contentProviderCache_.erase(it);
                } else {
                    ++it;
                }
            }
            AppendEditFlyoutAnchor();
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }
        // 裁剪只给子元素用；向外扩 2px，避免 ListView 自己的描边/阴影被切
        std::optional<D2D1_RECT_F> GetClipRect() const override {
            return D2D1::RectF(arrangedRect_.x - 2.0f, arrangedRect_.y - 2.0f,
                arrangedRect_.x + arrangedRect_.width + 2.0f, arrangedRect_.y + arrangedRect_.height + 2.0f);
        }
        mutable uint64_t lastChildrenSig_ = ~0ull;   // ListView::RefreshChildren 的单一版本签名（判据集中在 ChildrenSig）

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;

            float viewportWidth = arrangedRect_.width - (showScrollBar_ ? scrollBarWidth_ : 0);
            EnsureView();
            EnsureItemMetrics();

            const StyleState rootState = GetStyleState();
            StyleSnapshot rootDefaults;
            rootDefaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(Color::FromD2D(backgroundColor_));
            rootDefaults.values[StyleTokens::BorderColor] = Color::FromD2D(borderColor_);
            rootDefaults.values[StyleTokens::BorderWidth] = 1.0f;
            rootDefaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
            rootDefaults.values[StyleTokens::Opacity] = 1.0f;
            Window* window = GetWindow();
            StyleSnapshot rootStyle = window
                ? window->ResolveStyle(this, L"root", rootState, rootDefaults)
                : rootDefaults;
            const StyleCorners rootCorners = rootStyle.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(4.0f));

            if (!buttonMode_) {
                PaintStyleFill(rt, arrangedRect_, rootCorners,
                    rootStyle.GetFill(StyleTokens::BackgroundFill,
                        StyleFill::Solid(Color::FromD2D(backgroundColor_))),
                    rootStyle.GetFloat(StyleTokens::Opacity, 1.0f) *
                        GetEffectiveSurfaceOpacity(rootStyle));
            }

            D2D1_RECT_F clipRect = D2D1::RectF(arrangedRect_.x, arrangedRect_.y,
                arrangedRect_.x + viewportWidth, arrangedRect_.y + arrangedRect_.height);
            ComPtr<ID2D1PathGeometry> _rgeo = CreateStyleRoundedGeometry(
                rt, arrangedRect_, rootCorners);
            bool _rl = false;
            if (_rgeo) {
                D2D1_LAYER_PARAMETERS _lp = D2D1::LayerParameters(D2D1::InfiniteRect(), _rgeo.Get(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                rt->PushLayer(&_lp, nullptr); _rl = true;
            }
            rt->PushAxisAlignedClip(clipRect, D2D1_ANTIALIAS_MODE_ALIASED);

            float snapped = Snap(scrollOffsetY_);
            int vc = (int)view_.size();
            int firstVisible = 0, lastVisible = -1;
            VisibleRange(firstVisible, lastVisible);

            IDWriteTextFormat* fmt = GetFontFormat();

            for (int vi = firstVisible; vi <= lastVisible && vi < vc; ++vi) {
                int i = view_[vi];   // 源行号（选择/悬停/勾选/交替色都按它）
                const float rowHeight = RowHeightAtVisible(vi);
                float itemY = arrangedRect_.y + RowTopAt(vi) - snapped;
                D2D1_RECT_F itemRect = D2D1::RectF(arrangedRect_.x, itemY,
                    arrangedRect_.x + viewportWidth, itemY + rowHeight);

                if (buttonMode_) {
                    itemRect.left += 4.0f;
                    itemRect.right -= 4.0f;
                    itemRect.top += buttonSpacing_ / 2.0f;
                    itemRect.bottom -= buttonSpacing_ / 2.0f;
                }

                bool isSel = IsIndexSelected(i);
                bool isHover = (i == hoveredIndex_);
                bool isAlternate = alternatingRowColors_ && (i & 1);
                if (isSel || isHover || isAlternate) {
                    StyleState rowState = StyleState::Normal;
                    if (isSel) rowState |= StyleState::Selected;
                    if (isHover) rowState |= StyleState::Hover;
                    if (!IsEffectivelyEnabled()) rowState |= StyleState::Disabled;

                    StyleSnapshot rowDefaults;
                    rowDefaults.values[StyleTokens::RowSelectedFill] =
                        StyleFill::Solid(Color::FromD2D(selectedColor_));
                    rowDefaults.values[StyleTokens::RowHoverFill] =
                        StyleFill::Solid(Color::FromD2D(hoverColor_));
                    rowDefaults.values[StyleTokens::RowAlternateFill] =
                        StyleFill::Solid(Color::FromD2D(alternateRowColor_));
                    rowDefaults.values[StyleTokens::TextColor] =
                        Color::FromD2D(textColor_);
                    rowDefaults.values[StyleTokens::CornerRadius] =
                        StyleCorners(buttonMode_ ? 4.0f : 0.0f);
                    rowDefaults.values[StyleTokens::Opacity] = 1.0f;

                    const wchar_t* rowPart = isAlternate && !isSel && !isHover
                        ? L"row.alternate" : L"row";
                    StyleSnapshot rowStyle = window
                        ? window->ResolveStyle(this, rowPart, rowState,
                            rowDefaults, i, -1)
                        : rowDefaults;
                    StyleFill rowFill = isSel
                        ? rowStyle.GetFill(StyleTokens::RowSelectedFill,
                            StyleFill::Solid(Color::FromD2D(selectedColor_)))
                        : (isHover
                            ? rowStyle.GetFill(StyleTokens::RowHoverFill,
                                StyleFill::Solid(Color::FromD2D(hoverColor_)))
                            : rowStyle.GetFill(StyleTokens::RowAlternateFill,
                                StyleFill::Solid(Color::FromD2D(alternateRowColor_))));
                    StyleCorners rowCorners = rowStyle.GetCorners(
                        StyleTokens::CornerRadius,
                        StyleCorners(buttonMode_ ? 4.0f : 0.0f));
                    PaintStyleFill(rt, Rect(itemRect.left, itemRect.top,
                        itemRect.right - itemRect.left, itemRect.bottom - itemRect.top),
                        rowCorners, rowFill,
                        rowStyle.GetFloat(StyleTokens::Opacity, 1.0f));
                }

                // Label 化：复选框仍由 ListView 画；文本由该行 Label 自己画（走 Window 合成递归，见 GetChildren）
                if (itemsCheckable_) {
                    float size = 15.0f;
                    float cy = (itemRect.top + itemRect.bottom) / 2.0f;
                    D2D1_RECT_F cbRect = D2D1::RectF(itemRect.left + 8.0f, cy - size / 2.0f, itemRect.left + 8.0f + size, cy + size / 2.0f);
                    bool on = checked_.count(i) > 0;
                    CheckBox::DrawBox(rt, cbRect, on ? 1.0f : 0.0f,
                        on ? CheckBox::State::Checked : CheckBox::State::Unchecked,
                        checkBoxColor_, checkMarkColor_, borderColor_, 4.0f, listCheckBrush_);
                }
            }

            if (showSortIndicator_ && GetItemCount() > 0 && fmt) {
                if (!sortIndicatorBrush_) rt->CreateSolidColorBrush(sortIndicatorColor_, sortIndicatorBrush_.GetAddressOf());
                else sortIndicatorBrush_->SetColor(sortIndicatorColor_);
                if (sortIndicatorBrush_) {
                    std::wstring arrow = sortAscending_ ? L"\u25B2" : L"\u25BC";
                    D2D1_RECT_F ar = D2D1::RectF(arrangedRect_.x + viewportWidth - 18.0f, arrangedRect_.y,
                        arrangedRect_.x + viewportWidth - 2.0f, arrangedRect_.y + itemHeight_);
                    rt->DrawText(arrow.c_str(), (UINT32)arrow.length(), fmt, ar, sortIndicatorBrush_.Get());
                }
            }

            if (marqueeActive_) {
                float vx0 = arrangedRect_.x + min(pressStartCX_, marqueeCurCX_);
                float vx1 = arrangedRect_.x + max(pressStartCX_, marqueeCurCX_);
                float vy0 = arrangedRect_.y + min(pressStartCY_, marqueeCurCY_) - Snap(scrollOffsetY_);
                float vy1 = arrangedRect_.y + max(pressStartCY_, marqueeCurCY_) - Snap(scrollOffsetY_);
                if (!marqueeFillBrush_) rt->CreateSolidColorBrush(D2D1::ColorF(0.20f, 0.55f, 0.90f, 0.18f), marqueeFillBrush_.GetAddressOf());
                if (!marqueeBorderBrush_) rt->CreateSolidColorBrush(D2D1::ColorF(0.0f, 0.47f, 0.84f, 0.95f), marqueeBorderBrush_.GetAddressOf());
                D2D1_RECT_F mr = D2D1::RectF(vx0, vy0, vx1, vy1);
                if (marqueeFillBrush_) rt->FillRectangle(mr, marqueeFillBrush_.Get());
                if (marqueeBorderBrush_) rt->DrawRectangle(mr, marqueeBorderBrush_.Get(), 2.0f);
            }

            if (GetItemCount() == 0 && !emptyText_.empty()) {
                D2D1_RECT_F er = D2D1::RectF(arrangedRect_.x + 8.0f, arrangedRect_.y,
                    arrangedRect_.x + viewportWidth - 8.0f, arrangedRect_.y + arrangedRect_.height);
                if (!textBrush_) rt->CreateSolidColorBrush(textColor_, textBrush_.GetAddressOf());
                else textBrush_->SetColor(textColor_);
                if (fmt) rt->DrawText(emptyText_.c_str(), (UINT32)emptyText_.length(), fmt, er, textBrush_.Get());
            }

            // 指示条（位置由 UpdateIndicatorTarget 按可见序算好）
            if (VisibleOfSource(selectedIndex_) >= 0) {
                const int selectedVisible = VisibleOfSource(selectedIndex_);
                const float selectedRowHeight = RowHeightAtVisible(selectedVisible);
                const float selectedVisualHeight = max(1.0f, selectedRowHeight - RowSpacing());
                float indicatorTop = arrangedRect_.y + indicatorY_ - Snap(scrollOffsetY_);
                float indicatorHeight = selectedVisualHeight * indicatorHeightRatio_;
                float indicatorOffset = RowSpacing() * 0.5f +
                    (selectedVisualHeight - indicatorHeight) / 2.0f;
                float drawTop = indicatorTop + indicatorOffset;
                float drawBottom = drawTop + indicatorHeight;

                if (drawBottom > arrangedRect_.y && drawTop < arrangedRect_.y + arrangedRect_.height) {
                    StyleSnapshot indicatorDefaults;
                    indicatorDefaults.values[StyleTokens::IndicatorFill] =
                        Color::FromD2D(indicatorColor_);
                    StyleSnapshot indicatorStyle = window
                        ? window->ResolveStyle(this, L"indicator",
                            StyleState::Selected, indicatorDefaults,
                            selectedIndex_, -1)
                        : indicatorDefaults;
                    const Color color = indicatorStyle.GetColor(
                        StyleTokens::IndicatorFill, Color::FromD2D(indicatorColor_));
                    if (!indicatorBrush_) rt->CreateSolidColorBrush(color.ToD2D(), indicatorBrush_.GetAddressOf());
                    else indicatorBrush_->SetColor(color.ToD2D());
                    // 按钮模式的视觉行由 PaintStyleFill 四周内收 0.5px；
                    // 指示条与这个可见左边界对齐，避免相差半像素。
                    float indicatorLeft = buttonMode_ ? arrangedRect_.x + 4.5f : arrangedRect_.x;
                    D2D1_RECT_F indicatorRect = D2D1::RectF(indicatorLeft, drawTop,
                        indicatorLeft + indicatorWidth_, drawBottom);
                    rt->FillRoundedRectangle(D2D1::RoundedRect(indicatorRect, indicatorWidth_ / 2, indicatorWidth_ / 2), indicatorBrush_.Get());
                }
            }

            rt->PopAxisAlignedClip();
            if (_rl) rt->PopLayer();

            if (showScrollBar_) DrawScrollBar(rt, viewportWidth);

            if (!buttonMode_) {
                StrokeStyleBorder(rt, arrangedRect_, rootCorners,
                    rootStyle.GetColor(StyleTokens::BorderColor,
                        Color::FromD2D(borderColor_)),
                    rootStyle.GetFloat(StyleTokens::BorderWidth, 1.0f),
                    rootStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            }
        }

        HCURSOR GetPointerCursorAt(float x, float y, bool pressed) const override {
            if (!IsEffectivelyEnabled()) return GetPointerCursor(pressed);
            if (isDraggingScroll_) return LoadCursor(nullptr, IDC_SIZENS);
            if (!pressed && arrangedRect_.Contains(x,y) && showScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_)
                return LoadCursor(nullptr, IDC_HAND);
            return GetPointerCursor(pressed);
        }
        void OnPointerCancel() override {
            isDraggingScroll_ = false; pressActive_ = false; marqueeActive_ = false; OnMouseLeave();
        }

        UIElement* HitTest(float x, float y) override {
            if (!visible_) return nullptr;
            if (UIElement* content = HitTestItemContent(x, y)) return content;
            if (arrangedRect_.Contains(x, y)) {
                if (showScrollBar_) {
                    float trackX = arrangedRect_.x + arrangedRect_.width - scrollBarWidth_;
                    if (x >= trackX) return this;
                }
                return this;
            }
            return nullptr;
        }

        void OnMouseEnter() override { isHovered_ = true; MouseEnter.Fire(); }
        void OnMouseLeave() override {
            const int previousHover = hoveredIndex_;
            isHovered_ = false;
            hoveredIndex_ = -1;
            if (previousHover >= 0) RequestRowHoverDamage(previousHover);
            if (isScrollBarHovered_ && showScrollBar_) RequestScrollBarDamage();
            isScrollBarHovered_ = false;
            MouseLeave.Fire();
        }
        void OnMouseMove(float x, float y) override {
            auto _rg = RenderGuard();   // 与 GetChildren/EnsureView 的绘制读取串行（避免惰性重建 view_ 的竞态）
            int prevHover = hoveredIndex_;
            bool prevScrollHover = isScrollBarHovered_;
            if (isDraggingScroll_) {
                pendingEnsureVisible_ = -1;
                float trackY = arrangedRect_.y;
                float trackHeight = arrangedRect_.height;
                float thumbLength = max(scrollBarMinLength_, trackHeight * (trackHeight / (maxScrollY_ + trackHeight)));
                if (trackHeight > thumbLength) {
                    float ratio = (y - dragStartMouseY_) / (trackHeight - thumbLength);
                    targetScrollOffsetY_ = clamp(dragStartScrollY_ + ratio * maxScrollY_, 0.0f, maxScrollY_);
                    RequestRepaint();
                }
                return;
            }
            if (pressActive_ && marqueeEnabled_ && (GetKeyState(VK_LBUTTON) & 0x8000)) {
                float cx = x - arrangedRect_.x;
                float cy = LocalToContentY(y);
                if (!marqueeActive_ && (fabs(cx - pressStartCX_) > 4.0f || fabs(cy - pressStartCY_) > 4.0f)) {
                    marqueeActive_ = true;
                    multiSel_.clear();
                    selectedIndex_ = -1;
                    UpdateIndicatorTarget();
                }
                if (marqueeActive_) {
                    pendingEnsureVisible_ = -1;
                    marqueeCurCX_ = cx;
                    marqueeCurCY_ = cy;
                    if (y < arrangedRect_.y + 10.0f) targetScrollOffsetY_ = clamp(targetScrollOffsetY_ - 14.0f, 0.0f, maxScrollY_);
                    else if (y > arrangedRect_.y + arrangedRect_.height - 10.0f) targetScrollOffsetY_ = clamp(targetScrollOffsetY_ + 14.0f, 0.0f, maxScrollY_);
                    ApplyMarqueeSelection();
                    return;
                }
            }
            if (!arrangedRect_.Contains(x, y)) {
                hoveredIndex_ = -1;
                isScrollBarHovered_ = false;
                if (prevHover >= 0) RequestRowHoverDamage(prevHover);
                if (prevScrollHover && showScrollBar_) RequestScrollBarDamage();
                return;
            }
            isScrollBarHovered_ = (showScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_);
            if (showScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_) {
                hoveredIndex_ = -1;
                if (prevHover >= 0) RequestRowHoverDamage(prevHover);
                if (isScrollBarHovered_ != prevScrollHover && showScrollBar_) RequestScrollBarDamage();
                return;
            }
            float relY = LocalToContentY(y);
            int vi = RowAtContentY(relY);
            int src = (vi >= 0 && vi < VisibleCount()) ? SourceOfVisible(vi) : -1;
            hoveredIndex_ = src;
            if (virtual_) {
                auto it = (src >= 0) ? rowTips_.find(src) : rowTips_.end();
                SetToolTip((src >= 0 && it != rowTips_.end()) ? it->second : std::wstring());
            }
            else {
                Label* hp = (src >= 0 && src < (int)items_.size()) ? items_[src].get() : nullptr;
                auto it = hp ? itemTips_.find(hp) : itemTips_.end();
                SetToolTip((hp && it != itemTips_.end()) ? it->second : std::wstring());
            }
            if (hoveredIndex_ != prevHover) {
                if (prevHover >= 0) RequestRowHoverDamage(prevHover);
                if (hoveredIndex_ >= 0) RequestRowHoverDamage(hoveredIndex_);
            }
            if (isScrollBarHovered_ != prevScrollHover && showScrollBar_)
                RequestScrollBarDamage();
            MouseMove.Fire(x, y);
        }
        bool OnContextMenu(float x, float y) override {
            auto _rg = RenderGuard();
            lastContextRow_ = -1;
            if (arrangedRect_.Contains(x, y)) {
                float relY = LocalToContentY(y);
                int vi = RowAtContentY(relY);
                if (vi >= 0 && vi < VisibleCount()) {
                    lastContextRow_ = SourceOfVisible(vi);
                    ItemRightClicked(lastContextRow_);
                }
            }
            return false;   // 继续弹默认右键菜单（若设了 SetContextMenu / 工厂）
        }

        void OnMouseDown(float x, float y) override {
            auto _rg = RenderGuard();
            if (!arrangedRect_.Contains(x, y)) return;
            if (showScrollBar_) {
                float trackX = arrangedRect_.x + arrangedRect_.width - scrollBarWidth_;
                if (x >= trackX) {
                    float trackY = arrangedRect_.y;
                    float trackHeight = arrangedRect_.height;
                    float thumbLength = max(scrollBarMinLength_, trackHeight * (trackHeight / (maxScrollY_ + trackHeight)));
                    float thumbY = trackY + (trackHeight - thumbLength) * (Snap(scrollOffsetY_) / maxScrollY_);
                    D2D1_RECT_F thumbRect = D2D1::RectF(trackX, thumbY, trackX + scrollBarWidth_, thumbY + thumbLength);
                    if (y >= thumbRect.top && y <= thumbRect.bottom) {
                        pendingEnsureVisible_ = -1;
                        isDraggingScroll_ = true;
                        dragStartMouseY_ = y;
                        dragStartScrollY_ = scrollOffsetY_;
                        return;
                    }
                    else {
                        pendingEnsureVisible_ = -1;
                        float ratio = (y - trackY - thumbLength / 2) / (trackHeight - thumbLength);
                        targetScrollOffsetY_ = clamp(ratio * maxScrollY_, 0.0f, maxScrollY_);
                        RequestRepaint();
                        return;
                    }
                }
            }
            float relY = LocalToContentY(y);
            int vi = RowAtContentY(relY);
            int idx = (vi >= 0 && vi < VisibleCount()) ? SourceOfVisible(vi) : -1;

            pressActive_ = true;
            marqueeActive_ = false;
            pressStartCX_ = x - arrangedRect_.x;
            pressStartCY_ = LocalToContentY(y);
            marqueeCurCX_ = pressStartCX_;
            marqueeCurCY_ = pressStartCY_;

            if (idx >= 0 && !IsItemDisabled(idx)) {
                if (itemsCheckable_) {
                    float itemTop = arrangedRect_.y + RowTopAt(vi) - Snap(scrollOffsetY_);
                    float cy = itemTop + RowHeightAtVisible(vi) / 2.0f;
                    float cbX = arrangedRect_.x + (buttonMode_ ? 4.0f : 0.0f) + 8.0f;   // 与 Draw/RefreshChildren 的按钮模式内缩 4px 对齐
                    if (x >= cbX && x <= cbX + 15.0f && y >= cy - 7.5f && y <= cy + 7.5f) {
                        SetItemChecked(idx, !IsItemChecked(idx));
                        return;
                    }
                }
                if (selectionMode_ == SelectionMode::None) {
                    ItemClicked(idx);
                    MouseDown.Fire(x, y);
                    return;
                }
                DWORD now = GetTickCount();
                bool isDouble = (now - lastClickTick_ < GetDoubleClickTime() && lastClickIndex_ == idx);
                lastClickTick_ = now;
                lastClickIndex_ = idx;
                bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
                bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
                auto previousSelection = CurrentSelectionSourceSet();
                if (selectionMode_ == SelectionMode::Single) {
                    SetSelectedIndex(idx);
                }
                else if (selectionMode_ == SelectionMode::Multi) {
                    ToggleIndexSelection(idx);
                }
                else {   // Extended
                    if (ctrl) {
                        ToggleIndexSelection(idx);
                    }
                    else if (shift && selectedIndex_ >= 0) {
                        multiSel_.clear();
                        int va = VisibleOfSource(selectedIndex_), vb = VisibleOfSource(idx);
                        if (va >= 0 && vb >= 0) {
                            int a = min(va, vb), b = max(va, vb);
                            for (int k = a; k <= b; ++k) multiSel_.insert(SourceOfVisible(k));
                        }
                        selectedIndex_ = idx;
                        SelectionChanged(selectedIndex_);
                        EmitMultiSelection();
                        EnsureVisible(idx);
                        UpdateIndicatorTarget();
                        RequestRepaint();
                    }
                    else {
                        SetSelectedIndex(idx);
                    }
                }
                SyncChecksWithSelection(previousSelection);
                ItemClicked(idx);
                if (isDouble) {
                    ItemDoubleClicked(idx);
                    if (HasDataEditTrigger(editTriggers_, DataEditTriggers::DoubleClick)) BeginEdit(idx);
                }
            }
            MouseDown.Fire(x, y);
        }
        void OnMouseUp(float x, float y) override {
            if (marqueeActive_) {
                marqueeActive_ = false;
                pressActive_ = false;
                RequestRepaint();
                return;
            }
            pressActive_ = false;
            if (isDraggingScroll_) {
                isDraggingScroll_ = false;
                RequestRepaint();
                return;
            }
            MouseUp.Fire(x, y);
        }
        bool OnMouseWheel(float deltaX, float deltaY) override {
            CancelEditForModelChange();
            if (maxScrollY_ > 0) {
                pendingEnsureVisible_ = -1;
                targetScrollOffsetY_ = clamp(targetScrollOffsetY_ - deltaY * scrollWheelStep_, 0.0f, maxScrollY_);
                RequestRepaint();
                return true;
            }
            return false;
        }
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            auto _rg = RenderGuard();
            if (!edit_->IsEditing() && key == VK_F2 &&
                HasDataEditTrigger(editTriggers_, DataEditTriggers::F2) &&
                BeginEdit(GetSelectedIndex())) return;
            if (!edit_->IsEditing() && key == VK_RETURN &&
                HasDataEditTrigger(editTriggers_, DataEditTriggers::Enter) &&
                BeginEdit(GetSelectedIndex())) return;
            int vc = VisibleCount();
            if (!IsFocusable() || vc == 0) return;
            int cur = GetSelectedVisible();
            auto pick = [&](int v) { if (v >= 0 && v < vc) SetSelectedIndex(SourceOfVisible(v)); };
            auto nextEnabled = [&](int from, int step) -> int {
                for (int k = from; k >= 0 && k < vc; k += step) if (!IsItemDisabled(SourceOfVisible(k))) return k;
                return -1;
            };
            switch (key) {
            case VK_UP: { int v = nextEnabled((cur < 0 ? vc : cur) - 1, -1); if (v >= 0) pick(v); break; }
            case VK_DOWN: { int v = nextEnabled(cur + 1, 1); if (v >= 0) pick(v); break; }
            case VK_HOME: { int v = nextEnabled(0, 1); if (v >= 0) pick(v); break; }
            case VK_END: { int v = nextEnabled(vc - 1, -1); if (v >= 0) pick(v); break; }
            case VK_PRIOR: {
                int first = 0, last = -1; VisibleRange(first, last);
                int page = max(1, last - first);
                pick(max(0, (cur < 0 ? 0 : cur) - page));
                break;
            }
            case VK_NEXT: {
                int first = 0, last = -1; VisibleRange(first, last);
                int page = max(1, last - first);
                pick(min(vc - 1, (cur < 0 ? 0 : cur) + page));
                break;
            }
            default: break;
            }
            KeyDown.Fire(key, lParam);
        }
        // 首字母定位（type-ahead）
        void OnChar(wchar_t ch) override {
            if (ch < 32 || GetItemCount() == 0) return;
            wchar_t lower = (ch >= L'A' && ch <= L'Z') ? (wchar_t)(ch + 32) : ch;
            DWORD now = GetTickCount();
            if (now - typeAheadTime_ > 900) typeAheadChars_.clear();
            typeAheadTime_ = now;
            typeAheadChars_.push_back(lower);
            int n = GetItemCount();
            int start = (selectedIndex_ >= 0 && selectedIndex_ < n) ? selectedIndex_ : -1;
            for (int off = 0; off < n; ++off) {
                int i = (start + 1 + off) % n;
                std::wstring t = GetItemText(i);
                for (auto& c : t) if (c >= L'A' && c <= L'Z') c = (wchar_t)(c + 32);
                if (t.rfind(typeAheadChars_, 0) == 0 && !IsItemDisabled(i)) { SetSelectedIndex(i); break; }
            }
            Char.Fire(ch);
        }
        void OnFocus() override { RequestRepaint(); Focused.Fire(); }
        void OnBlur() override { RequestRepaint(); Blurred.Fire(); }

        void UpdateAnimation(float deltaTime) override {
            if (fabs(targetScrollOffsetY_ - scrollOffsetY_) > 0.1f) {
                scrollOffsetY_ += (targetScrollOffsetY_ - scrollOffsetY_) * min(1.0f, scrollAnimationSpeed_ * deltaTime);
                if (fabs(targetScrollOffsetY_ - scrollOffsetY_) <= 0.1f) scrollOffsetY_ = targetScrollOffsetY_;
                RequestRepaint();
            }
            else {
                scrollOffsetY_ = targetScrollOffsetY_;
            }
            const float lerpFactor = 1.0f - exp(-deltaTime * indicatorAnimSpeed_);
            indicatorY_ += (targetIndicatorY_ - indicatorY_) * lerpFactor;
            if (fabs(indicatorY_ - targetIndicatorY_) < 0.01f) indicatorY_ = targetIndicatorY_;
            if (fabs(indicatorY_ - targetIndicatorY_) > 0.01f) RequestRepaint();

            if (isScrollBarHovered_ || isDraggingScroll_) {
                if (scrollHoverProgress_ < 1.0f) {
                    scrollHoverProgress_ += hoverAnimationSpeed_ * deltaTime;
                    if (scrollHoverProgress_ > 1.0f) scrollHoverProgress_ = 1.0f;
                    RequestRepaint();
                }
            }
            else {
                if (scrollHoverProgress_ > 0.0f) {
                    scrollHoverProgress_ -= hoverAnimationSpeed_ * deltaTime;
                    if (scrollHoverProgress_ < 0.0f) scrollHoverProgress_ = 0.0f;
                    RequestRepaint();
                }
            }
            // 在末尾强制收敛
            ConvergeValue(scrollHoverProgress_, isScrollBarHovered_ ? 1.0f : 0.0f, 0.001f);
            ConvergeValue(indicatorY_, targetIndicatorY_, 0.001f);
            ConvergeValue(scrollOffsetY_, targetScrollOffsetY_, 0.001f);
            // Data-view children are owned through the visible projection rather
            // than a normal Layout container. Forward the production animation
            // tick so nested controls (ToggleSwitch, Button, ProgressBar, ...)
            // animate even though they are reparented directly to this view.
            for (UIElement* child : childrenView_) if (child) child->TickAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            const float eps = 0.001f;
            return fabs(targetScrollOffsetY_ - scrollOffsetY_) > eps ||
                fabs(indicatorY_ - targetIndicatorY_) > eps ||
                (isScrollBarHovered_ && scrollHoverProgress_ < 1.0f - eps) ||
                (!isScrollBarHovered_ && scrollHoverProgress_ > eps);
        }

        void ReleaseDeviceResources() override {
            bgBrush_.Reset();
            textBrush_.Reset();
            selectedBrush_.Reset();
            hoverBrush_.Reset();
            borderBrush_.Reset();
            indicatorBrush_.Reset();
            scrollTrackBrush_.Reset();
            scrollThumbBrush_.Reset();
            alternateBrush_.Reset();
            marqueeFillBrush_.Reset();
            marqueeBorderBrush_.Reset();
            listCheckBrush_.Reset();
            for (auto& label : items_) if (label) label->ReleaseDeviceResources();
            for (auto& label : pool_) if (label) label->ReleaseDeviceResources();           // 池化可见行 Label
            for (auto& kv : richRows_) if (kv.second) kv.second->ReleaseDeviceResources();   // 虚拟模式富项整行 Label
            for (auto& content : customContents_) if (content) content->ReleaseDeviceResourcesRecursive();
            for (auto& kv : virtualContents_) if (kv.second) kv.second->ReleaseDeviceResourcesRecursive();
            for (auto& kv : contentProviderCache_) if (kv.second) kv.second->ReleaseDeviceResourcesRecursive();
            UIElement::ReleaseDeviceResources();
        }

    private:
        int lastContextRow_ = -1;   // 最近一次右键所在行（OnContextMenu 记录）
        void EmitMultiSelection() {
            if (selectionMode_ != SelectionMode::Single) SelectionChangedMulti(GetSelectedIndices());
        }
        std::vector<int> AsyncRequiredSourceKeys(int first, int last) const {
            std::vector<int> keys;
            if (first < 0 || last < first || view_.empty()) return keys;
            first = min(first, (int)view_.size() - 1);
            last = min(last, (int)view_.size() - 1);
            if (last < first) return keys;
            keys.reserve((size_t)(last - first + 1));
            for (int vi = first; vi <= last; ++vi) {
                if (vi >= 0 && vi < (int)view_.size()) keys.push_back(view_[(size_t)vi]);
            }
            return keys;
        }
        void InvalidateAsyncPool() {
            for (auto& source : poolSrc_) source = -1;
            childrenDirty_ = true;
            lastChildrenSig_ = ~0ull;
            RequestRepaint();
        }
        void FinishAsyncPlan(std::unordered_map<int, ViewLabelData>& cache,
                             const std::vector<viewcore::SourceRange>& wanted) {
            for (auto it = cache.begin(); it != cache.end(); ) {
                if (!viewcore::SourceRangesContain(wanted, it->first)) it = cache.erase(it);
                else ++it;
            }
        }
        void FinishAsyncPlan(std::unordered_map<int, std::wstring>& cache,
                             const std::vector<viewcore::SourceRange>& wanted) {
            for (auto it = cache.begin(); it != cache.end(); ) {
                if (!viewcore::SourceRangesContain(wanted, it->first)) it = cache.erase(it);
                else ++it;
            }
        }
        template<class Batch, class Cache>
        std::vector<viewcore::SourceRange> MissingAsyncRanges(
            const std::vector<viewcore::SourceRange>& wanted, const Cache& cache) const {
            std::vector<viewcore::SourceRange> missing;
            for (const auto& range : wanted) {
                bool need = false;
                for (int source = range.first; source <= range.last; ++source) {
                    if (cache.find(source) == cache.end()) { need = true; break; }
                }
                if (need) missing.push_back(range);
            }
            return missing;
        }
        void StartNextAsyncLabelRange() {
            if (asyncLabelRangeIndex_ >= asyncLabelPending_.size()) {
                asyncLoading_ = false;
                FinishAsyncPlan(asyncLabelCache_, asyncLabelWanted_);
                InvalidateAsyncPool();
                InvalidateLayout();
                return;
            }
            const auto range = asyncLabelPending_[asyncLabelRangeIndex_++];
            auto alive = asyncAlive_;
            asyncLabelFlow_.Start(AsyncOwner(alive),
                [fetch = asyncLabelFetcher_, range](AsyncCancelToken token, AsyncProgress progress) {
                    auto batch = fetch(range.first, range.count(), token, progress);
                    viewcore::ValidateAsyncRowBatch(batch, range.first, range.count(), "Async label batch");
                    return batch;
                },
                [this, alive](AsyncLabelBatch batch) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    for (size_t i = 0; i < batch.rows.size(); ++i)
                        asyncLabelCache_[batch.first + (int)i] = std::move(batch.rows[i]);
                    StartNextAsyncLabelRange();
                },
                [this, alive](std::exception_ptr error) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    asyncLoading_ = false;
                    asyncFailed_ = true;
                    asyncLoadError_ = viewcore::ExceptionMessage(error);
                    asyncLabelPending_.clear();
                    asyncLabelRangeIndex_ = 0;
                    InvalidateAsyncPool();
                    InvalidateLayout();
                    RequestRepaint();
                    AsyncLoadFailed(error);
                },
                {},
                [this, alive]() {
                    if (!alive->load()) return;
                    asyncLoading_ = false;
                    RequestRepaint();
                });
        }
        void RequestAsyncLabels(int first, int last) {
            if (asyncFailed_ || !asyncLabelFetcher_ || first < 0 || last < first || view_.empty()) return;
            const auto wanted = viewcore::PlanSourceRanges(
                AsyncRequiredSourceKeys(first, last), GetItemCount());
            if (wanted.empty()) return;
            if (asyncLoading_ && viewcore::SameSourceRanges(wanted, asyncLabelWanted_)) return;
            auto missing = MissingAsyncRanges<AsyncLabelBatch>(wanted, asyncLabelCache_);
            if (missing.empty()) {
                FinishAsyncPlan(asyncLabelCache_, wanted);
                return;
            }
            if (asyncLoading_) asyncLabelFlow_.Cancel();
            asyncLabelWanted_ = wanted;
            asyncLabelPending_ = std::move(missing);
            asyncLabelRangeIndex_ = 0;
            asyncLoading_ = true;
            StartNextAsyncLabelRange();
        }
        void StartNextAsyncRowRange() {
            if (asyncRangeIndex_ >= asyncPending_.size()) {
                asyncLoading_ = false;
                FinishAsyncPlan(asyncCache_, asyncWanted_);
                InvalidateAsyncPool();
                InvalidateLayout();
                return;
            }
            const auto range = asyncPending_[asyncRangeIndex_++];
            auto alive = asyncAlive_;
            asyncFlow_.Start(AsyncOwner(alive),
                [fetch = asyncFetcher_, range](AsyncCancelToken token, AsyncProgress progress) {
                    auto batch = fetch(range.first, range.count(), token, progress);
                    viewcore::ValidateAsyncRowBatch(batch, range.first, range.count(), "Async row batch");
                    return batch;
                },
                [this, alive](AsyncRowBatch batch) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    for (size_t i = 0; i < batch.rows.size(); ++i)
                        asyncCache_[batch.first + (int)i] = std::move(batch.rows[i]);
                    StartNextAsyncRowRange();
                },
                [this, alive](std::exception_ptr error) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    asyncLoading_ = false;
                    asyncFailed_ = true;
                    asyncLoadError_ = viewcore::ExceptionMessage(error);
                    asyncPending_.clear();
                    asyncRangeIndex_ = 0;
                    InvalidateAsyncPool();
                    InvalidateLayout();
                    RequestRepaint();
                    AsyncLoadFailed(error);
                },
                {},
                [this, alive]() {
                    if (!alive->load()) return;
                    asyncLoading_ = false;
                    RequestRepaint();
                });
        }
        void RequestAsyncRows(int first, int last) {
            if (asyncLabelFetcher_) { RequestAsyncLabels(first, last); return; }
            if (asyncFailed_ || !asyncFetcher_ || first < 0 || last < first || view_.empty()) return;
            const auto wanted = viewcore::PlanSourceRanges(
                AsyncRequiredSourceKeys(first, last), GetItemCount());
            if (wanted.empty()) return;
            if (asyncLoading_ && viewcore::SameSourceRanges(wanted, asyncWanted_)) return;
            auto missing = MissingAsyncRanges<AsyncRowBatch>(wanted, asyncCache_);
            if (missing.empty()) {
                FinishAsyncPlan(asyncCache_, wanted);
                return;
            }
            if (asyncLoading_) asyncFlow_.Cancel();
            asyncWanted_ = wanted;
            asyncPending_ = std::move(missing);
            asyncRangeIndex_ = 0;
            asyncLoading_ = true;
            StartNextAsyncRowRange();
        }
        void ReleaseRowPool() {
            for (auto& label : pool_) labelPool_.Release(label);
            pool_.clear(); poolSrc_.clear(); poolW_.clear();
        }
        void ShiftMultiSelForInsert(int index, int count) {
            if (count <= 0) return;
            if (!multiSel_.empty()) {
                std::unordered_set<int> ns;
                for (int s : multiSel_) ns.insert(s >= index ? s + count : s);
                multiSel_ = std::move(ns);
            }
            if (!checked_.empty()) {
                std::unordered_set<int> nc;
                for (int s : checked_) nc.insert(s >= index ? s + count : s);
                checked_ = std::move(nc);
            }
        }
        void ApplyMarqueeSelection() {
            float y0 = min(pressStartCY_, marqueeCurCY_);
            float y1 = max(pressStartCY_, marqueeCurCY_);
            if (selectedIndex_ != -1) {
                selectedIndex_ = -1;
                SelectionChanged(-1);
            }
            EnsureView();
            std::unordered_set<int> prev = multiSel_;
            multiSel_.clear();
            EnsureItemMetrics();
            int vc = (int)view_.size();
            int first = itemMetrics_.FirstBottomAfter(y0);
            int last = itemMetrics_.LastTopBefore(y1);
            if (last < first) last = first;
            if (first < 0) first = 0;
            if (last > vc - 1) last = vc - 1;
            for (int vi = first; vi <= last; ++vi) {
                float top = RowTopAt(vi), bottom = top + RowPitchAt(vi);
                if (!(bottom < y0 || top > y1)) multiSel_.insert(view_[vi]);
            }
            if (marqueeCheckSync_ && itemsCheckable_) {
                std::unordered_set<int> affected = multiSel_;   // 新旧并集（只遍历变动过的行）
                for (int s : prev) affected.insert(s);
                for (int src : affected) {   // 双向同步：框选结果 = 勾选状态
                    bool now = multiSel_.count(src) > 0;
                    bool was = checked_.count(src) > 0;
                    if (now != was) {
                        if (now) checked_.insert(src); else checked_.erase(src);
                        ItemCheckStateChanged(src, now);
                    }
                }
            }
            SelectionChangedMulti(GetSelectedIndices());
            RequestRepaint();
        }

        void UpdateScrollInfo() {
            EnsureView();
            if (autoItemHeight_ && arrangedRect_.width > 0.0f && arrangedRect_.height > 0.0f &&
                fabs(ItemLabelWidth() - autoItemMeasureWidth_) > 0.01f) {
                autoItemMeasureWidth_ = ItemLabelWidth();
                autoItemHeights_.clear();
                itemMetricsDirty_ = true;
            }
            EnsureItemMetrics();
            float contentHeight = itemMetrics_.Total();
            showScrollBar_ = contentHeight > arrangedRect_.height;
            scrollY_.SetMetrics(arrangedRect_.height, contentHeight);
            scrollOffsetY_ = clamp(scrollOffsetY_, 0.0f, maxScrollY_);
            targetScrollOffsetY_ = clamp(targetScrollOffsetY_, 0.0f, maxScrollY_);
        }

        int pendingEnsureVisible_ = -1;
        void ApplyEnsureVisibleTarget(int index) {
            int vi = VisibleOfSource(index);
            if (vi < 0) return;
            float itemTop = RowTopAt(vi);
            float itemBottom = itemTop + RowHeightAtVisible(vi);
            if (itemTop < scrollOffsetY_) {
                targetScrollOffsetY_ = itemTop;
            }
            else if (itemBottom > scrollOffsetY_ + arrangedRect_.height) {
                targetScrollOffsetY_ = itemBottom - arrangedRect_.height;
            }
            targetScrollOffsetY_ = clamp(targetScrollOffsetY_, 0.0f, maxScrollY_);
        }
        void EnsureVisible(int index) {
            if (index < 0) return;
            pendingEnsureVisible_ = index;
            // Before the first arrangement there is no viewport. Computing a
            // scroll offset against height=0 hides even the first selected row.
            if (arrangedRect_.height <= 0) return;
            ApplyEnsureVisibleTarget(index);
        }

        void UpdateIndicatorTarget() {
            EnsureView();
            int vi = (selectedIndex_ >= 0) ? VisibleOfSource(selectedIndex_) : -1;
            if (vi >= 0) {
                targetIndicatorY_ = RowTopAt(vi);
            }
            // 选中项当前不可见：保持原 targetIndicatorY_（Draw 会按可见性跳过画），避免硬闪到 0
            if (indicatorY_ < 0.0f) indicatorY_ = targetIndicatorY_;
        }

        void DrawScrollBar(ID2D1RenderTarget* rt, float viewportWidth) {
            if (maxScrollY_ <= 0.0f) return;   // 无滚动量，避免除零
            float baseTrackWidth = scrollBarWidth_;
            float trackWidth = baseTrackWidth * (1.0f + 0.25f * scrollHoverProgress_);
            float trackX = arrangedRect_.x + arrangedRect_.width - trackWidth;
            float trackY = arrangedRect_.y;
            float trackHeight = arrangedRect_.height;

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
            if (scrollHoverProgress_ > 0.01f) {
                thumbCol = D2D1::ColorF(
                    scrollThumbColor_.r + (scrollHoverThumbColor_.r - scrollThumbColor_.r) * scrollHoverProgress_,
                    scrollThumbColor_.g + (scrollHoverThumbColor_.g - scrollThumbColor_.g) * scrollHoverProgress_,
                    scrollThumbColor_.b + (scrollHoverThumbColor_.b - scrollThumbColor_.b) * scrollHoverProgress_,
                    scrollThumbColor_.a + (scrollHoverThumbColor_.a - scrollThumbColor_.a) * scrollHoverProgress_);
            }
            if (!scrollThumbBrush_) rt->CreateSolidColorBrush(thumbCol, scrollThumbBrush_.GetAddressOf());
            else scrollThumbBrush_->SetColor(thumbCol);
            if (scrollThumbBrush_)
                rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(thumbX, thumbPos, thumbX + thumbWidth, thumbPos + thumbLength),
                    thumbWidth / 2, thumbWidth / 2), scrollThumbBrush_.Get());
        }

    public:
        // ========== 隐藏 / 筛选 / 排序 + 可见序（统一 API；源行号 = 唯一行标识）==========
        //   单一 API：行数据用 *Item* 系列（AddItem/InsertItem/RemoveItem/SetItem/GetItemText/GetItemLabel/SetItemToolTip/…），
        //             **内部自动池化**，无需区分"普通/虚拟"；批量设置行数用 SetItemCount(n)。
        //   隐藏/筛选/排序：SetItemHidden / SetFilter / SetViewComparator+SortView（都作用于源行号；排序只改可见序）。
        //   可见序（屏幕第几个）：VisibleCount / SourceOfVisible / VisibleOfSource / SetSelectedVisible / GetSelectedVisible。
        //   勾选/禁用/富项都按**源行号**保持，不随可见序漂移（同 Qt model/view）。
        //   src = 源行号（稳定）；vi = 可见序（随隐藏/筛选/排序变化）。
        int GetItemCount() const { return virtualProvider_ ? virtualCount_ : (virtual_ ? max((int)vtext_.size(), virtualCount_) : (int)items_.size()); }
        int VisibleCount() const { EnsureView(); return (int)view_.size(); }
        int SourceOfVisible(int vi) const { EnsureView(); return (vi >= 0 && vi < (int)view_.size()) ? view_[vi] : -1; }
        int VisibleOfSource(int src) const { EnsureView(); return (src >= 0 && src < (int)srcToView_.size()) ? srcToView_[src] : -1; }
        std::wstring SourceText(int src) const {
            if (src < 0 || src >= GetItemCount()) return L"";
            auto ov = virtualOverrides_.find(src);
            if (ov != virtualOverrides_.end()) return ov->second;
            if (asyncFetcher_) {
                auto it = asyncCache_.find(src);
                return it != asyncCache_.end() ? it->second :
                    (asyncFailed_ ? asyncFailedText_ : asyncLoadingText_);
            }
            if (virtualProvider_) return virtualProvider_(src);
            if (asyncLabelFetcher_) {
                auto lit = asyncLabelCache_.find(src);
                return lit != asyncLabelCache_.end() ? ViewLabelText(lit->second) : std::wstring();
            }
            if (itemLabelProvider_) {
                auto lit = virtualLabelText_.find(src);
                return lit != virtualLabelText_.end() ? lit->second : std::wstring();
            }
            if (virtual_) {
                auto it = richRows_.find(src);
                if (it != richRows_.end() && it->second) return it->second->GetText();
                return (src < (int)vtext_.size()) ? vtext_[src] : std::wstring();
            }
            return (src < (int)items_.size() && items_[src]) ? items_[src]->GetText() : std::wstring();
        }
        std::wstring TextAtVisible(int vi) const { return SourceText(SourceOfVisible(vi)); }

        // 虚拟源（纯文本行；不再"一源行一个 Label"）。富项仍可用 AddItemWidget(shared_ptr<Label>)。
        void SetItemCount(int n) {
            CancelEditForModelChange();
            DetachAllCustomContents();
            ReleaseRowPool();
            auto _rg = RenderGuard();
            virtual_ = true;
            virtualProvider_ = nullptr;
            itemLabelProvider_ = nullptr;
            asyncFetcher_ = nullptr;
            asyncLabelFetcher_ = nullptr;
            asyncCache_.clear();
            asyncLabelCache_.clear();
            if (asyncFlow_) asyncFlow_.Cancel();
            if (asyncLabelFlow_) asyncLabelFlow_.Cancel();
            asyncLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            asyncWanted_.clear(); asyncPending_.clear(); asyncRangeIndex_ = 0;
            asyncLabelWanted_.clear(); asyncLabelPending_.clear(); asyncLabelRangeIndex_ = 0;
            virtualCount_ = max(0, n);
            virtualOverrides_.clear();
            virtualLabelText_.clear();
            vtext_.clear();
            childrenView_.clear();
            items_.clear();
            richRows_.clear();
            hiddenRows_.clear();
            disabledRows_.clear();
            checked_.clear();
            multiSel_.clear();
            rowTips_.clear();
            rowTextColors_.clear();
            itemHeightOverrides_.clear();
            autoItemHeights_.clear();
            autoItemMeasureWidth_ = -1e30f;
            itemMetricsDirty_ = true;
            filter_ = nullptr; viewCmp_ = nullptr; viewSortActive_ = false;
            selectedIndex_ = -1; hoveredIndex_ = -1;
            scrollOffsetY_ = 0.0f; targetScrollOffsetY_ = 0.0f;
            viewDirty_ = true; childrenDirty_ = true;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void SetItemProvider(int n, std::function<std::wstring(int)> provider) {
            SetItemCount(n);
            virtualProvider_ = std::move(provider);
            viewDirty_ = true; childrenDirty_ = true;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        using ItemLabelProvider = std::function<void(int, Label&)>;
        void SetItemLabelProvider(int n, ItemLabelProvider provider) {
            SetItemCount(n);
            itemLabelProvider_ = std::move(provider);
            viewDirty_ = true; childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        struct AsyncRowBatch {
            int first = 0;
            std::vector<std::wstring> rows;
        };
        using AsyncRowFetcher = std::function<AsyncRowBatch(int first, int count, AsyncCancelToken, AsyncProgress)>;
        void SetAsyncItemProvider(int n, AsyncRowFetcher fetcher) {
            SetItemCount(n);
            virtualProvider_ = nullptr;
            asyncFetcher_ = std::move(fetcher);
            virtualCount_ = max(0, n);
            asyncCache_.clear();
            asyncLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            asyncWanted_.clear(); asyncPending_.clear(); asyncRangeIndex_ = 0;
            viewDirty_ = true; childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void SetAsyncLabelProvider(int n, AsyncLabelFetcher fetcher) {
            SetItemCount(n);
            asyncLabelFetcher_ = std::move(fetcher);
            virtualCount_ = max(0, n);
            asyncLabelCache_.clear();
            asyncLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            asyncLabelWanted_.clear(); asyncLabelPending_.clear(); asyncLabelRangeIndex_ = 0;
            viewDirty_ = true; childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void SetAsyncPlaceholder(std::wstring loading, std::wstring failed) {
            asyncLoadingText_ = std::move(loading);
            asyncFailedText_ = std::move(failed);
            InvalidateAsyncPool();
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsAsyncLoading() const { return asyncLoading_; }
        bool HasAsyncLoadFailed() const { return asyncFailed_; }
        const std::wstring& GetAsyncLoadError() const { return asyncLoadError_; }
        bool RetryAsyncLoad() {
            if (!asyncFailed_) return false;
            auto _rg = RenderGuard();
            asyncFailed_ = false;
            asyncLoadError_.clear();
            asyncPending_.clear();
            asyncLabelPending_.clear();
            asyncRangeIndex_ = 0;
            asyncLabelRangeIndex_ = 0;
            InvalidateAsyncPool();
            InvalidateLayout();
            RequestRepaint();
            return true;
        }
        void NotifyReset(int n = -1) {
            CancelEditForModelChange();
            for (auto& source : poolSrc_) source = -1;
            if (n >= 0) virtualCount_ = max(0, n);
            childrenView_.clear();
            asyncCache_.clear();
            asyncLabelCache_.clear();
            virtualLabelText_.clear();
            itemHeightOverrides_.clear();
            autoItemHeights_.clear();
            autoItemMeasureWidth_ = -1e30f;
            itemMetricsDirty_ = true;
            for (auto& kv : contentProviderCache_) if (kv.second) kv.second->SetParent(nullptr);
            contentProviderCache_.clear();
            asyncLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            if (asyncFlow_) asyncFlow_.Cancel();
            if (asyncLabelFlow_) asyncLabelFlow_.Cancel();
            asyncWanted_.clear(); asyncPending_.clear(); asyncRangeIndex_ = 0;
            asyncLabelWanted_.clear(); asyncLabelPending_.clear(); asyncLabelRangeIndex_ = 0;
            viewDirty_ = true; childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void NotifyChanged(int first, int count) {
            CancelEditForModelChange();
            for (auto& source : poolSrc_) source = -1;
            if (count <= 0) return;
            childrenView_.clear();
            for (int i = first; i < first + count; ++i) {
                asyncCache_.erase(i); asyncLabelCache_.erase(i); virtualLabelText_.erase(i);
                autoItemHeights_.erase(i);
                if (auto it = contentProviderCache_.find(i); it != contentProviderCache_.end()) {
                    if (it->second) it->second->SetParent(nullptr);
                    contentProviderCache_.erase(it);
                }
            }
            itemMetricsDirty_ = true;
            asyncLoading_ = false;
            asyncFailed_ = false;
            asyncLoadError_.clear();
            if (asyncFlow_) asyncFlow_.Cancel();
            if (asyncLabelFlow_) asyncLabelFlow_.Cancel();
            asyncWanted_.clear(); asyncPending_.clear(); asyncRangeIndex_ = 0;
            asyncLabelWanted_.clear(); asyncLabelPending_.clear(); asyncLabelRangeIndex_ = 0;
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        // 隐藏（只标记，不删数据）
        void SetItemHidden(int src, bool hidden = true) {
            auto _rg = RenderGuard();
            if (src < 0 || src >= GetItemCount()) return;
            if (hidden) hiddenRows_.insert(src); else hiddenRows_.erase(src);
            viewDirty_ = true; childrenDirty_ = true; InvalidateLayout(); RequestRepaint();
        }
        bool IsItemHidden(int src) const { return hiddenRows_.count(src) > 0; }
        void ClearHidden() {
            auto _rg = RenderGuard();
            if (hiddenRows_.empty()) return;
            hiddenRows_.clear(); viewDirty_ = true; childrenDirty_ = true; InvalidateLayout(); RequestRepaint();
        }

        // 筛选（谓词：源行号）
        void SetFilter(std::function<bool(int)> pred) { CancelEditForModelChange(); auto _rg = RenderGuard(); filter_ = std::move(pred); viewDirty_ = true; childrenDirty_ = true; InvalidateLayout(); RequestRepaint(); }
        void ClearFilter() { CancelEditForModelChange(); auto _rg = RenderGuard(); if (!filter_) return; filter_ = nullptr; viewDirty_ = true; childrenDirty_ = true; InvalidateLayout(); RequestRepaint(); }

        // 排序（自定义比较器：源行号；稳定）
        void SetViewComparator(std::function<bool(int,int)> cmp) { auto _rg = RenderGuard(); viewCmp_ = std::move(cmp); }
        void SortView(bool ascending = true) { CancelEditForModelChange(); auto _rg = RenderGuard(); viewSortAsc_ = ascending; viewSortActive_ = (viewCmp_ != nullptr); viewDirty_ = true; childrenDirty_ = true; InvalidateLayout(); RequestRepaint(); }
        void ClearViewSort() { CancelEditForModelChange(); auto _rg = RenderGuard(); viewCmp_ = nullptr; viewSortActive_ = false; viewDirty_ = true; childrenDirty_ = true; InvalidateLayout(); RequestRepaint(); }

        // 选择：SetSelectedIndex/GetSelectedIndex 即源行号；下面是"可见序"便捷入口
        void SetSelectedVisible(int vi) { SetSelectedIndex(SourceOfVisible(vi)); }
        int  GetSelectedVisible() const { return VisibleOfSource(selectedIndex_); }
        int  GetHoveredIndex() const { return hoveredIndex_; }

        // ---- 内部：视图 + 池 ----
        void EnsureView() const {
            if (!viewDirty_) return;
            viewDirty_ = false;
            int n = GetItemCount();
            view_.clear(); view_.reserve((size_t)n);
            for (int i = 0; i < n; ++i) {
                if (hiddenRows_.count(i)) continue;
                if (filter_ && !filter_(i)) continue;
                view_.push_back(i);
            }
            if (viewSortActive_ && viewCmp_) {
                bool asc = viewSortAsc_;
                std::stable_sort(view_.begin(), view_.end(), [&](int a, int b) { return asc ? viewCmp_(a, b) : viewCmp_(b, a); });
            }
            srcToView_.assign((size_t)n, -1);
            for (int vi = 0; vi < (int)view_.size(); ++vi) srcToView_[(size_t)view_[vi]] = vi;
            viewVersion_++;
            itemMetricsDirty_ = true;
        }
        std::unique_lock<std::recursive_mutex> RenderGuard() {
            Window* w = GetWindow();
            return w ? w->LockRender() : std::unique_lock<std::recursive_mutex>();
        }
        void PreparePoolLabel(std::shared_ptr<Label>& lb) const {
            if (!lb) return;
            lb->SetUseCache(false);
            lb->SetFont(GetEffectiveFontSpec());
            lb->SetAlignment(Label::HAlign::Left, Label::VAlign::Center);
            lb->SetPadding(0.0f);
            lb->SetRichTextClip(richClip_);
        }

    private:
        float RowSpacing() const { return buttonMode_ ? buttonSpacing_ : 0.0f; }
        float BaseRowPitch() const { return max(1.0f, itemHeight_) + RowSpacing(); }
        float ItemLabelWidth() const {
            float viewportWidth = arrangedRect_.width - (showScrollBar_ ? scrollBarWidth_ : 0.0f);
            const float leftInset = (buttonMode_ ? 4.0f : 0.0f) + 8.0f +
                (itemsCheckable_ ? 21.0f : 0.0f);
            return max(1.0f, viewportWidth - leftInset - 8.0f);
        }
        float ItemContentWidth() const {
            const float viewportWidth = arrangedRect_.width - (showScrollBar_ ? scrollBarWidth_ : 0.0f);
            const float outer = viewportWidth - (buttonMode_ ? 8.0f : 0.0f) -
                (itemsCheckable_ ? 21.0f : 0.0f);
            return max(1.0f, outer - itemContentPadding_.left - itemContentPadding_.right);
        }
        float SourceItemHeight(int source) const {
            auto manual = itemHeightOverrides_.find(source);
            if (manual != itemHeightOverrides_.end()) return max(1.0f, manual->second);
            if (autoItemHeight_) {
                auto measured = autoItemHeights_.find(source);
                if (measured != autoItemHeights_.end()) return max(1.0f, measured->second);
            }
            return max(1.0f, itemHeight_);
        }
        void EnsureItemMetrics() const {
            EnsureView();
            if (!itemMetricsDirty_ && itemMetrics_.Count() == (int)view_.size()) return;
            itemMetricsDirty_ = false;
            std::vector<float> extents;
            extents.reserve(view_.size());
            const float spacing = RowSpacing();
            for (int source : view_)
                extents.push_back(SourceItemHeight(source) + spacing);
            itemMetrics_.ResetExtents(extents, BaseRowPitch());
        }
        float RowTopAt(int visibleIndex) const {
            EnsureItemMetrics();
            return itemMetrics_.Top(visibleIndex);
        }
        float RowHeightAtVisible(int visibleIndex) const {
            EnsureItemMetrics();
            return max(1.0f, itemMetrics_.ExtentAt(visibleIndex) - RowSpacing());
        }
        float RowPitchAt(int visibleIndex) const {
            EnsureItemMetrics();
            return max(1.0f, itemMetrics_.ExtentAt(visibleIndex));
        }
        int RowAtContentY(float contentY) const {
            EnsureItemMetrics();
            return itemMetrics_.RowAt(contentY);
        }
        void EnsureRowPool(int need) {
            if (!virtual_ || (int)pool_.size() >= need) return;
            int old = (int)pool_.size();
            pool_.resize(need);
            poolSrc_.resize(need, -1);
            poolW_.resize(need, -1e30f);
            for (int k = old; k < need; ++k) {
                pool_[k] = labelPool_.Acquire();
                if (!pool_[k]) pool_[k] = std::make_shared<Label>();
                PreparePoolLabel(pool_[k]);
                pool_[k]->SetParent(const_cast<ListView*>(this));
                pool_[k]->SetTextFast(L"");
            }
        }
        void BindPoolLabelForWidth(int slot, int source, float width) {
            if (slot < 0 || slot >= (int)pool_.size() || !pool_[slot]) return;
            auto& label = pool_[slot];
            if (poolSrc_[slot] != source) {
                poolSrc_[slot] = source;
                PreparePoolLabel(label);
                label->ClearChildren();
                label->SetImage(nullptr);
                label->SetIcon(Icon::None);
                if (asyncLabelFetcher_) {
                    auto ait = asyncLabelCache_.find(source);
                    if (ait != asyncLabelCache_.end()) ApplyViewLabel(*label, ait->second);
                    else {
                        ViewLabelData empty;
                        empty.text = asyncFailed_ ? asyncFailedText_ : asyncLoadingText_;
                        ApplyViewLabel(*label, empty);
                    }
                }
                else if (itemLabelProvider_) {
                    label->SetTextFast(L"");
                    itemLabelProvider_(source, *label);
                    virtualLabelText_[source] = label->GetText();
                }
                else {
                    label->SetTextFast(SourceText(source));
                }
            }
            if (poolW_[slot] != width || label->NeedsLayout()) {
                poolW_[slot] = width;
                label->Measure(Size(width, FLT_MAX));
            }
        }
        float MeasureAutoItemHeight(int firstVisible, int visibleIndex, int source, float width) {
            float desiredHeight = 0.0f;
            if (auto content = ResolveItemContent(source)) {
                const float contentWidth = ItemContentWidth();
                content->Measure(Size(contentWidth, FLT_MAX));
                desiredHeight = content->GetDesiredSize().height +
                    itemContentPadding_.top + itemContentPadding_.bottom;
            }
            else {
                std::shared_ptr<Label> label;
                if (virtual_) {
                    if (auto it = richRows_.find(source); it != richRows_.end()) label = it->second;
                    if (!label) {
                        const int slot = visibleIndex - firstVisible;
                        EnsureRowPool(max(1, slot + 1));
                        if (slot >= 0 && slot < (int)pool_.size()) {
                            BindPoolLabelForWidth(slot, source, width);
                            label = pool_[(size_t)slot];
                        }
                    }
                }
                else if (source >= 0 && source < (int)items_.size()) {
                    label = items_[(size_t)source];
                }
                if (label) {
                    label->Measure(Size(width, FLT_MAX));
                    desiredHeight = label->GetDesiredSize().height;
                }
            }
            if (desiredHeight <= 0.25f) return autoItemHeightRange_.Clamp(itemHeight_);
            return autoItemHeightRange_.Clamp(
                desiredHeight + RowSpacing() + autoItemHeightPadding_ * 2.0f);
        }
        bool MeasureAutoVisibleItems() {
            if (!autoItemHeight_) return false;
            bool anyChanged = false;
            int anchorSource = -1;
            float anchorTop = 0.0f;
            if (!view_.empty()) {
                const int avi = RowAtContentY(Snap(scrollOffsetY_));
                if (avi >= 0 && avi < (int)view_.size()) {
                    anchorSource = view_[(size_t)avi];
                    anchorTop = RowTopAt(avi);
                }
            }
            for (int pass = 0; pass < 8; ++pass) {
                const float width = ItemLabelWidth();
                if (fabs(width - autoItemMeasureWidth_) > 0.01f) {
                    autoItemMeasureWidth_ = width;
                    autoItemHeights_.clear();
                    itemMetricsDirty_ = true;
                    EnsureItemMetrics();
                    if (anchorSource >= 0) {
                        const int avi = VisibleOfSource(anchorSource);
                        if (avi >= 0) {
                            const float delta = RowTopAt(avi) - anchorTop;
                            if (fabs(delta) > 0.001f) {
                                scrollOffsetY_ += delta;
                                targetScrollOffsetY_ += delta;
                            }
                            anchorTop = RowTopAt(avi);
                        }
                    }
                    anyChanged = true;
                }
                const float snapped = Snap(scrollOffsetY_);
                const float viewportBottom = snapped + max(1.0f, arrangedRect_.height);
                int first = RowAtContentY(snapped);
                if (first < 0) first = view_.empty() ? -1 : 0;
                const float bottomY = max(snapped, viewportBottom - 0.01f);
                int last = RowAtContentY(bottomY);
                if (last < 0 && first >= 0) {
                    last = (!view_.empty() && bottomY >= itemMetrics_.Total() - 0.01f)
                        ? (int)view_.size() - 1 : first;
                }
                if (first < 0 || last < first) break;
                last = min(last, (int)view_.size() - 1);
                const float passAnchorTop = RowTopAt(first);
                bool passChanged = false;
                for (int vi = first; vi <= last; ++vi) {
                    const int source = view_[(size_t)vi];
                    if (itemHeightOverrides_.count(source)) continue;
                    const float measured = MeasureAutoItemHeight(first, vi, source, width);
                    auto old = autoItemHeights_.find(source);
                    if (old == autoItemHeights_.end() || fabs(old->second - measured) > 0.01f) {
                        autoItemHeights_[source] = measured;
                        itemMetrics_.SetExtent(vi, measured + RowSpacing());
                        passChanged = true;
                        anyChanged = true;
                    }
                }
                if (!passChanged) break;
                const float delta = RowTopAt(first) - passAnchorTop;
                if (fabs(delta) > 0.001f) {
                    scrollOffsetY_ += delta;
                    targetScrollOffsetY_ += delta;
                }
            }
            if (anyChanged) {
                UpdateScrollInfo();
                const float afterWidth = ItemLabelWidth();
                if (fabs(afterWidth - autoItemMeasureWidth_) > 0.01f) {
                    autoItemMeasureWidth_ = afterWidth;
                    autoItemHeights_.clear();
                    itemMetricsDirty_ = true;
                    EnsureItemMetrics();
                }
                if (pendingEnsureVisible_ >= 0) ApplyEnsureVisibleTarget(pendingEnsureVisible_);
            }
            return anyChanged;
        }
        void CancelEditForModelChange() {
            if (edit_ && edit_->IsEditing() && !edit_->IsFinishing()) edit_->Cancel(false);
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
        UIElement* HitTestItemContent(float x, float y) {
            if (!arrangedRect_.Contains(x, y)) return nullptr;
            const int vi = RowAtContentY(LocalToContentY(y));
            if (vi < 0 || vi >= VisibleCount()) return nullptr;
            const int src = SourceOfVisible(vi);
            if (src < 0 || IsItemDisabled(src)) return nullptr;
            std::shared_ptr<UIElement> content = ResolveItemContent(src);
            return content ? HitInteractiveDescendant(content.get(), x, y) : nullptr;
        }
        void SyncContentHover() {
            Window* w = GetWindow();
            UIElement* hovered = w ? w->GetHoveredElement() : nullptr;
            if (!hovered) {
                if (hoveredIndex_ >= 0 && hoveredIndex_ < GetItemCount() &&
                    ResolveItemContent(hoveredIndex_)) {
                    hoveredIndex_ = -1;
                    RequestRepaint();
                }
                return;
            }
            for (UIElement* p = hovered; p; p = p->GetParent()) {
                if (p->GetParent() != this) continue;
                const int row = ContentRowOf(p);
                if (row >= 0 && row != hoveredIndex_) {
                    hoveredIndex_ = row;
                    RequestRepaint();
                }
                return;
            }
        }
        Rect ComputeItemContentRect(int vi) const {
            EnsureItemMetrics();
            const float viewportWidth = arrangedRect_.width - (showScrollBar_ ? scrollBarWidth_ : 0.0f);
            float left = arrangedRect_.x + (buttonMode_ ? 4.0f : 0.0f) +
                (itemsCheckable_ ? 21.0f : 0.0f) + itemContentPadding_.left;
            float right = arrangedRect_.x + viewportWidth - (buttonMode_ ? 4.0f : 0.0f) -
                itemContentPadding_.right;
            const float rowHeight = RowHeightAtVisible(vi);
            float top = arrangedRect_.y + RowTopAt(vi) - Snap(scrollOffsetY_) +
                (buttonMode_ ? buttonSpacing_ * 0.5f : 0.0f) + itemContentPadding_.top;
            float bottom = arrangedRect_.y + RowTopAt(vi) - Snap(scrollOffsetY_) + rowHeight -
                (buttonMode_ ? buttonSpacing_ * 0.5f : 0.0f) - itemContentPadding_.bottom;
            return Rect(left, top, max(0.0f, right - left), max(0.0f, bottom - top));
        }
        int ContentRowOf(const UIElement* content) const {
            if (!content) return -1;
            for (int i = 0; i < (int)customContents_.size(); ++i)
                if (customContents_[(size_t)i].get() == content) return i;
            for (const auto& kv : virtualContents_)
                if (kv.second.get() == content) return kv.first;
            for (const auto& kv : contentProviderCache_)
                if (kv.second.get() == content) return kv.first;
            return -1;
        }
        std::shared_ptr<UIElement> ResolveItemContent(int row) {
            if (row < 0 || row >= GetItemCount()) return nullptr;
            if (virtual_) {
                if (auto it = virtualContents_.find(row); it != virtualContents_.end()) return it->second;
                if (auto it = contentProviderCache_.find(row); it != contentProviderCache_.end()) return it->second;
                if (itemContentProvider_) {
                    std::shared_ptr<UIElement> content;
                    try { content = itemContentProvider_(row); } catch (...) { content.reset(); }
                    if (content) {
                        const int owner = ContentRowOf(content.get());
                        if (owner >= 0 && owner != row) return nullptr;
                        if (content->GetParent() && content->GetParent() != this) return nullptr;
                        content->SetParent(this);
                        contentProviderCache_[row] = content;
                    }
                    return content;
                }
                return nullptr;
            }
            return row < (int)customContents_.size() ? customContents_[(size_t)row] : nullptr;
        }
        void DetachAllCustomContents() {
            for (auto& content : customContents_) if (content) content->SetParent(nullptr);
            for (auto& kv : virtualContents_) if (kv.second) kv.second->SetParent(nullptr);
            for (auto& kv : contentProviderCache_) if (kv.second) kv.second->SetParent(nullptr);
            customContents_.clear();
            virtualContents_.clear();
            contentProviderCache_.clear();
            itemContentProvider_ = nullptr;
        }
        static void ShiftHeightMapForInsert(std::unordered_map<int, float>& map, int index, int count) {
            if (count <= 0 || map.empty()) return;
            std::unordered_map<int, float> moved;
            moved.reserve(map.size());
            for (const auto& kv : map) moved[kv.first >= index ? kv.first + count : kv.first] = kv.second;
            map = std::move(moved);
        }
        static void ShiftHeightMapForRemove(std::unordered_map<int, float>& map, int index) {
            if (map.empty()) return;
            std::unordered_map<int, float> moved;
            moved.reserve(map.size());
            for (const auto& kv : map) {
                if (kv.first == index) continue;
                moved[kv.first > index ? kv.first - 1 : kv.first] = kv.second;
            }
            map = std::move(moved);
        }
        static void SwapHeightMapEntries(std::unordered_map<int, float>& map, int a, int b) {
            auto ia = map.find(a), ib = map.find(b);
            const bool ha = ia != map.end(), hb = ib != map.end();
            const float va = ha ? ia->second : 0.0f, vb = hb ? ib->second : 0.0f;
            if (ha && hb) { ia->second = vb; ib->second = va; }
            else if (ha) { map.erase(ia); map[b] = va; }
            else if (hb) { map.erase(ib); map[a] = vb; }
        }
        void ReorderItems(const std::vector<int>& order) {
            std::vector<std::shared_ptr<Label>> newItems;
            std::vector<std::shared_ptr<UIElement>> newContents;
            newItems.reserve(order.size());
            newContents.reserve(order.size());
            for (int index : order) {
                newItems.push_back(items_[(size_t)index]);
                newContents.push_back(index < (int)customContents_.size()
                    ? customContents_[(size_t)index] : nullptr);
            }
            items_ = std::move(newItems);
            customContents_ = std::move(newContents);
            auto remapHeights = [&](std::unordered_map<int, float>& map) {
                if (map.empty()) return;
                std::unordered_map<int, float> moved;
                moved.reserve(map.size());
                for (int newIndex = 0; newIndex < (int)order.size(); ++newIndex) {
                    auto it = map.find(order[(size_t)newIndex]);
                    if (it != map.end()) moved[newIndex] = it->second;
                }
                map = std::move(moved);
            };
            remapHeights(itemHeightOverrides_);
            remapHeights(autoItemHeights_);
            itemMetricsDirty_ = true;
        }

        bool ComputeEditAnchorRect(int row, Rect& bounds, Rect& clip) const {
            const int vi = VisibleOfSource(row);
            if (vi < 0) return false;
            EnsureItemMetrics();
            const float viewportWidth = arrangedRect_.width - (showScrollBar_ ? scrollBarWidth_ : 0.0f);
            float left = arrangedRect_.x;
            float right = arrangedRect_.x + viewportWidth;
            float top = arrangedRect_.y + RowTopAt(vi) - Snap(scrollOffsetY_);
            float bottom = top + RowHeightAtVisible(vi);
            if (buttonMode_) {
                left += 4.0f; right -= 4.0f;
                top += buttonSpacing_ * 0.5f; bottom -= buttonSpacing_ * 0.5f;
            }
            bounds = Rect(left, top, max(0.0f, right - left), max(0.0f, bottom - top));
            clip = Rect(arrangedRect_.x, arrangedRect_.y, max(0.0f, viewportWidth), arrangedRect_.height);
            return bounds.width > 0.5f && bounds.height > 0.5f;
        }
        Rect RowDamageBounds(int sourceIndex) const {
            const int visibleIndex = VisibleOfSource(sourceIndex);
            if (visibleIndex < 0) return Rect();
            EnsureItemMetrics();
            const float viewportWidth =
                arrangedRect_.width - (showScrollBar_ ? scrollBarWidth_ : 0.0f);
            float top = arrangedRect_.y + RowTopAt(visibleIndex) - Snap(scrollOffsetY_);
            float bottom = top + RowHeightAtVisible(visibleIndex);
            top = max(top, arrangedRect_.y);
            bottom = min(bottom, arrangedRect_.y + arrangedRect_.height);
            if (viewportWidth <= 0.0f || bottom <= top) return Rect();
            return Rect(arrangedRect_.x, top, viewportWidth, bottom - top);
        }
        void RequestRowHoverDamage(int sourceIndex) {
            const Rect r = RowDamageBounds(sourceIndex);
            if (r.width > 0.0f && r.height > 0.0f) RequestRepaint(r);
        }
        void RequestScrollBarDamage() {
            if (showScrollBar_ && scrollBarWidth_ > 0.0f)
                RequestRepaint(Rect(arrangedRect_.x + arrangedRect_.width - scrollBarWidth_,
                    arrangedRect_.y, scrollBarWidth_, arrangedRect_.height));
        }
        void AppendEditFlyoutAnchor() {
            if (!edit_ || !edit_->IsEditing()) return;
            Rect bounds, clip;
            if (!ComputeEditAnchorRect(edit_->Request().row, bounds, clip)) return;
            if (edit_->ArrangeAnchor(bounds, clip))
                if (UIElement* anchor = edit_->Anchor()) childrenView_.push_back(anchor);
        }

        std::shared_ptr<DataEditController> edit_;
        DataEditorSpec editSpec_;
        DataEditTriggers editTriggers_ = DataEditTriggers::Default;
        Connection contentHoverConnection_;
        std::vector<std::shared_ptr<UIElement>> customContents_;
        std::unordered_map<int, std::shared_ptr<UIElement>> virtualContents_;
        std::unordered_map<int, std::shared_ptr<UIElement>> contentProviderCache_;
        ItemContentProvider itemContentProvider_;
        Thickness itemContentPadding_{ 8.0f, 4.0f, 8.0f, 4.0f };
        std::vector<std::shared_ptr<Label>> items_;   // 源：简单模式/富项整行（虚拟模式为空）
        bool virtual_ = false;                        // true = 源文本在 vtext_
        std::vector<std::wstring> vtext_;
        std::function<std::wstring(int)> virtualProvider_;
        ItemLabelProvider itemLabelProvider_;
        Label::RichTextClip richClip_ = Label::RichTextClip::Clip;
        std::unordered_map<int, std::wstring> virtualLabelText_;
        int virtualCount_ = 0;
        std::unordered_map<int, std::wstring> virtualOverrides_;
        AsyncRowFetcher asyncFetcher_;
        AsyncLabelFetcher asyncLabelFetcher_;
        std::unordered_map<int, std::wstring> asyncCache_;
        std::unordered_map<int, ViewLabelData> asyncLabelCache_;
        viewcore::FetchFlow<AsyncLabelBatch> asyncLabelFlow_;
        bool asyncLoading_ = false;
        bool asyncFailed_ = false;
        std::wstring asyncLoadError_;
        std::wstring asyncLoadingText_ = L"...";
        std::wstring asyncFailedText_ = L"!";
        std::vector<viewcore::SourceRange> asyncLabelWanted_;
        std::vector<viewcore::SourceRange> asyncLabelPending_;
        size_t asyncLabelRangeIndex_ = 0;
        std::vector<viewcore::SourceRange> asyncWanted_;
        std::vector<viewcore::SourceRange> asyncPending_;
        size_t asyncRangeIndex_ = 0;
        std::shared_ptr<std::atomic<bool>> asyncAlive_ = std::make_shared<std::atomic<bool>>(true);
        viewcore::FetchFlow<AsyncRowBatch> asyncFlow_;
        mutable std::vector<int> view_;               // 可见序：view_[vi] = 源行号
        mutable std::vector<int> srcToView_;          // 源行号 → 可见序（-1 = 不可见）
        mutable bool viewDirty_ = true;
        mutable int viewVersion_ = 0;
        std::unordered_set<int> hiddenRows_;
        std::unordered_map<int, std::shared_ptr<Label>> richRows_;   // 虚拟模式：富项整行
        std::unordered_set<int> disabledRows_;                        // 虚拟模式：逐行禁用
        std::unordered_map<int, std::wstring> rowTips_;               // 虚拟模式：逐行 tooltip
        std::unordered_map<int, D2D1_COLOR_F> rowTextColors_;         // 虚拟模式：逐行文字色
        std::function<bool(int)> filter_;
        std::function<bool(int,int)> viewCmp_;
        bool viewSortActive_ = false, viewSortAsc_ = true;
        mutable std::vector<std::shared_ptr<Label>> pool_;
        mutable std::vector<int> poolSrc_;            // 池槽 → 源行号
        mutable std::vector<float> poolW_;            // 池槽 → 上次测量宽度（宽度变化时需重测）
        viewcore::RecyclePool<Label> labelPool_{
            []() { return std::make_shared<Label>(); },
            [](Label* label) { if (label) label->SetParent(nullptr); },
            64 };
        int selectedIndex_;
        int hoveredIndex_;
        viewcore::ScrollAxis scrollY_;
        float& scrollOffsetY_ = scrollY_.offset;
        float& targetScrollOffsetY_ = scrollY_.target;
        float& maxScrollY_ = scrollY_.maxOffset;
        bool showScrollBar_;
        bool isDraggingScroll_;
        float dragStartMouseY_;
        float dragStartScrollY_;
        float itemHeight_;
        bool autoItemHeight_;
        viewcore::SizeRange autoItemHeightRange_;
        float autoItemHeightPadding_;
        std::unordered_map<int, float> itemHeightOverrides_;
        std::unordered_map<int, float> autoItemHeights_;
        mutable viewcore::RowMetrics itemMetrics_;
        mutable bool itemMetricsDirty_ = true;
        float autoItemMeasureWidth_ = -1e30f;
        std::unordered_set<Label*> disabledItems_;
        std::unordered_map<Label*, D2D1_COLOR_F> itemTextColors_;
        std::unordered_map<Label*, std::wstring> itemTips_;
        std::wstring typeAheadChars_;
        DWORD typeAheadTime_ = 0;
        std::function<bool(const std::wstring&, const std::wstring&)> sortComparator_;
        bool sortAscending_ = true;
        bool showSortIndicator_ = false;
        D2D1_COLOR_F sortIndicatorColor_ = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
        ComPtr<ID2D1SolidColorBrush> sortIndicatorBrush_;
        float indicatorWidth_;
        float indicatorHeightRatio_;
        D2D1_COLOR_F indicatorColor_;
        float indicatorAnimSpeed_;
        float indicatorY_;
        float targetIndicatorY_;
        float scrollBarWidth_;
        float scrollBarMinLength_;
        float scrollWheelStep_;
        float scrollAnimationSpeed_;
        float hoverAnimationSpeed_;
        D2D1_COLOR_F backgroundColor_;
        D2D1_COLOR_F textColor_;
        D2D1_COLOR_F selectedColor_;
        D2D1_COLOR_F hoverColor_;
        D2D1_COLOR_F borderColor_;
        D2D1_COLOR_F scrollTrackColor_;
        D2D1_COLOR_F scrollThumbColor_;
        D2D1_COLOR_F scrollHoverThumbColor_;
        float scrollHoverProgress_;
        bool isHovered_;
        bool isScrollBarHovered_;
        bool buttonMode_;
        float buttonSpacing_;
        SelectionMode selectionMode_ = SelectionMode::Single;
        std::unordered_set<int> multiSel_;
        std::wstring emptyText_;
        bool alternatingRowColors_ = false;
        D2D1_COLOR_F alternateRowColor_ = D2D1::ColorF(0.97f, 0.97f, 0.97f, 1.0f);
        DWORD lastClickTick_ = 0;
        int lastClickIndex_ = -1;
        ComPtr<ID2D1SolidColorBrush> alternateBrush_;
        bool pressActive_ = false;
        bool marqueeActive_ = false;
        bool marqueeEnabled_ = true;
        bool marqueeCheckSync_ = false;
        float pressStartCX_ = 0, pressStartCY_ = 0, marqueeCurCX_ = 0, marqueeCurCY_ = 0;
        ComPtr<ID2D1SolidColorBrush> marqueeFillBrush_, marqueeBorderBrush_;
        bool itemsCheckable_ = false;
        std::unordered_set<int> checked_;
        D2D1_COLOR_F checkBoxColor_ = CheckBox::DefaultBoxColor;
        D2D1_COLOR_F checkMarkColor_ = CheckBox::DefaultCheckColor;
        ComPtr<ID2D1SolidColorBrush> listCheckBrush_;
        // 移除 textFormat_，改用 FontManager
        ComPtr<ID2D1SolidColorBrush> bgBrush_;
        ComPtr<ID2D1SolidColorBrush> textBrush_;
        ComPtr<ID2D1SolidColorBrush> selectedBrush_;
        ComPtr<ID2D1SolidColorBrush> hoverBrush_;
        ComPtr<ID2D1SolidColorBrush> indicatorBrush_;
        ComPtr<ID2D1SolidColorBrush> borderBrush_;
        ComPtr<ID2D1SolidColorBrush> scrollTrackBrush_;
        ComPtr<ID2D1SolidColorBrush> scrollThumbBrush_;
    };

} // namespace ZufyUI
