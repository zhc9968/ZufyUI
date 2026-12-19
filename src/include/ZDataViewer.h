#pragma once
#include "ZufyUI.h"
#include <cstring>
#include "ZufyUIWidgets.h"

namespace ZufyUI {
    struct ViewLabelData {
        std::wstring text;
        std::vector<LabelRun> runs;
        Icon icon = Icon::None;
        float iconSize = 0.0f;
        Color iconColor = Color(0.0f, 0.0f, 0.0f, 0.0f);
        Color textColor = Color(0.0f, 0.0f, 0.0f, 0.0f);
    };
    inline std::wstring ViewLabelText(const ViewLabelData& d) {
        if (d.runs.empty()) return d.text;
        std::wstring s;
        for (auto& r : d.runs) s += r.text;
        return s;
    }
    inline void ApplyViewLabel(Label& lb, const ViewLabelData& d) {
        lb.ClearChildren();
        lb.SetImage(nullptr);
        lb.SetIcon(d.icon == Icon::None ? Icon::None : d.icon, d.iconSize);
        lb.SetIconColor(d.iconColor);
        if (!d.runs.empty()) lb.SetRichText(d.runs);
        else lb.SetTextFast(d.text);
        if (d.textColor.a > 0.0f) lb.SetTextColor(d.textColor);
    }
    struct AsyncLabelBatch {
        int first = 0;
        std::vector<ViewLabelData> rows;
    };
    using AsyncLabelFetcher = std::function<AsyncLabelBatch(int first, int count, AsyncCancelToken, AsyncProgress)>;
    struct AsyncCellBatch {
        int first = 0;
        int cols = 0;
        std::vector<std::vector<ViewLabelData>> rows;
    };
    using AsyncCellFetcher = std::function<AsyncCellBatch(int first, int count, AsyncCancelToken, AsyncProgress)>;
    // ==================== 列表视图 ListView ====================
    class ListView : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::List; }
        std::wstring_view GetStyleControlType() const override { return L"ListView"; }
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
            buttonSpacing_(4.0f) {
            width_ = DefaultWidth;
            height_ = DefaultHeight;
            // 使用字体管理器，不再创建本地 textFormat_
        }

        // 数据操作
        // Label 化：项 Label 的统一初始化（套用 ListView 字体/对齐/内边距，关闭自身缓存）
        ~ListView() override {
            if (asyncAlive_) asyncAlive_->store(false);
            asyncFlow_.Cancel();
            asyncLabelFlow_.Cancel();
            ReleaseRowPool();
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
            } else {
                items_.push_back(label);
                label->SetParent(this);
            }
            if (batchUpdate_ == 0) { UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
        }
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
            label->SetParent(this);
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
            if (virtual_) {
                if (virtualProvider_ || asyncFetcher_) return;
                if (index < 0 || index >= GetItemCount()) return;
                virtualOverrides_.erase(index);
                std::unordered_map<int, std::wstring> moved;
                for (auto& kv : virtualOverrides_) if (kv.first > index) moved[kv.first - 1] = std::move(kv.second); else moved[kv.first] = std::move(kv.second);
                virtualOverrides_ = std::move(moved);
                --virtualCount_; viewDirty_ = true; childrenDirty_ = true; RequestRepaint(); return;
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
            items_.erase(items_.begin() + index);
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
            batchUpdate_ = 0;
            ReleaseRowPool();
            auto _rg = RenderGuard();
            childrenView_.clear(); childrenDirty_ = true;   // 立即清空（GetChildren 纯读化后防悬垂）
            viewDirty_ = true;
            virtual_ = false; virtualProvider_ = nullptr; asyncFetcher_ = nullptr; asyncCache_.clear(); asyncLoading_ = false; virtualCount_ = 0; virtualOverrides_.clear();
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
            auto _rg = RenderGuard();
            viewDirty_ = true;
            if (!label) return;
            if (virtual_) {   // 虚拟模式：替换该源行为富项整行
                if (index < 0 || index >= GetItemCount()) return;
                PrepareItemLabel(label); label->SetParent(this);
                richRows_[index] = label; virtualOverrides_[index] = label->GetText();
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
            childrenView_.clear(); childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            PrepareItemLabel(label);
            label->SetParent(this);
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
                childrenDirty_ = true; RequestRepaint();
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
                label->SetParent(this);
            }
            ShiftMultiSelForInsert(index, (int)texts.size());
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        bool MoveItem(int from, int to) {
            auto _rg = RenderGuard();
            viewDirty_ = true;
            if (from < 0 || from >= (int)items_.size()) return false;
            if (to < 0 || to >= (int)items_.size()) return false;
            auto item = items_[from];
            items_.erase(items_.begin() + from);
            items_.insert(items_.begin() + to, item);
            SetSelectedIndex(to);   // 选中跟随被移动项，并触发 SelectionChanged / EnsureVisible
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
            return true;
        }
        void SwapItems(int a, int b) {
            auto _rg = RenderGuard();
            viewDirty_ = true;
            if (a < 0 || a >= (int)items_.size() || b < 0 || b >= (int)items_.size()) return;
            std::swap(items_[a], items_[b]);
            RequestRepaint();
        }
        // cmp 返回 true 表示 a 应排在 b 之前
        void SortItems(std::function<bool(const std::wstring&, const std::wstring&)> cmp) {
            if (virtual_) {   // 虚拟模式数据在 vtext_，items_ 为空：显式忽略，而不是"静默排了个空表"
                detail::LogWarning(L"ListView", L"SortItems ignored: virtual mode (data lives in vtext_)");
                return;
            }
            std::stable_sort(items_.begin(), items_.end(), [&](const std::shared_ptr<Label>& a, const std::shared_ptr<Label>& b) {
                return cmp(a ? a->GetText() : L"", b ? b->GetText() : L"");
                });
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
        void SetCheckable(bool enable) { itemsCheckable_ = enable; if (!enable) checked_.clear(); RequestRepaint(); }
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
        void SetButtonMode(bool enable) { buttonMode_ = enable; UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
        bool IsButtonMode() const { return buttonMode_; }
        void SetButtonSpacing(float spacing) { buttonSpacing_ = max(0.0f, spacing); UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }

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
            auto _rg = RenderGuard();
            viewDirty_ = true;
            sortAscending_ = ascending;
            std::shared_ptr<Label> selLabel = (selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size()) ? items_[selectedIndex_] : nullptr;
            auto cmp = sortComparator_;
            std::stable_sort(items_.begin(), items_.end(), [&](const std::shared_ptr<Label>& a, const std::shared_ptr<Label>& b) {
                std::wstring ta = a ? a->GetText() : L"";
                std::wstring tb = b ? b->GetText() : L"";
                if (ascending) return cmp ? cmp(ta, tb) : (ta < tb);
                return cmp ? cmp(tb, ta) : (ta > tb);
                });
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
            UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint();
        }
        float GetItemHeight() const { return itemHeight_; }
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
            float eff = buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_;
            first = 0; last = -1;
            if (eff <= 0.0f) return;
            EnsureView();
            int vc = (int)view_.size();
            float snapped = Snap(scrollOffsetY_);
            first = (int)(snapped / eff); if (first < 0) first = 0;
            last = (int)((snapped + arrangedRect_.height) / eff);
            if (last > vc - 1) last = vc - 1;
        }
        // 影响“可见子元素布局”的全部判据集中到一处 → 单一签名；以后新增状态只需改这里（防“加了状态忘了加判据”）
        uint64_t ChildrenSig() const {
            const_cast<ListView*>(this)->EnsureView();   // 保证 view_ 已更新（避免隐式契约）
            uint64_t s = 1469598103934665603ull;
            auto mix = [&](uint64_t v) { s = (s ^ v) * 1099511628211ull; };
            auto fb = [](float f) { uint32_t u; std::memcpy(&u, &f, sizeof(u)); return (uint64_t)u; };
            mix(fb(Snap(scrollOffsetY_)));
            mix(fb(buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_));
            mix((uint64_t)view_.size());
            mix((uint64_t)(viewVersion_ + 1));
            mix(itemsCheckable_ ? 1ull : 0ull);
            mix(fb(arrangedRect_.x)); mix(fb(arrangedRect_.y));
            mix(fb(arrangedRect_.width)); mix(fb(arrangedRect_.height));
            return s;
        }
        void RefreshChildren() override {   // 只在 update/layout 阶段（UI 线程）调用；GetChildren 不再改树
            float eff = buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_;
            float snapped = Snap(scrollOffsetY_);
            EnsureView();
            // 命中缓存要覆盖所有影响子元素布局的输入：滚动量、可见数、视图版本、行高、勾选框、容器矩形。
            uint64_t sig = ChildrenSig();
            if (!childrenDirty_ && sig == lastChildrenSig_)
                return;
            childrenDirty_ = false;
            lastChildrenSig_ = sig;
            childrenView_.clear();
            if (eff <= 0.0f) return;
            float left = arrangedRect_.x + (buttonMode_ ? 4.0f : 0.0f) + 8.0f;   // 按钮模式 itemRect 左移 4（与原绘制一致）
            if (itemsCheckable_) left += 15.0f + 6.0f;
            float right = arrangedRect_.x + arrangedRect_.width - (showScrollBar_ ? scrollBarWidth_ : 0) - 8.0f;
            float w = right - left; if (w < 0.0f) w = 0.0f;
            int first, last; VisibleRange(first, last);
            RequestAsyncRows(first, last);
            int need = last - first + 1; if (need < 0) need = 0;
            if (virtual_ && (int)pool_.size() < need) {
                int old = (int)pool_.size();
                pool_.resize(need); poolSrc_.resize(need, -1); poolW_.resize(need, -1e30f);
                for (int k = old; k < need; ++k) {
                pool_[k] = labelPool_.Acquire();
                if (!pool_[k]) pool_[k] = std::make_shared<Label>();
                PreparePoolLabel(pool_[k]); pool_[k]->SetParent(const_cast<ListView*>(this)); pool_[k]->SetTextFast(L"");
                }
            }
            for (int vi = first; vi <= last; ++vi) {
                int src = (vi >= 0 && vi < (int)view_.size()) ? view_[vi] : -1;
                if (src < 0) continue;
                float y = arrangedRect_.y + vi * eff - snapped;      // 就地摆到滚动后的位置
                auto rowRect = [&](UIElement* el) {
                    float b = max(3.0f, el ? el->GetBleed() : 3.0f);   // 读元素自身 bleed（阴影/出血不被固定 3px 切掉）
                    return Rect(left, y - b, w, itemHeight_ + b * 2.0f);
                    };
                        std::shared_ptr<Label> rich = nullptr;
                if (virtual_) { auto it = richRows_.find(src); if (it != richRows_.end()) rich = it->second; }
                else if (src < (int)items_.size()) rich = items_[src];
                Rect rowClip(arrangedRect_.x, arrangedRect_.y,
                    arrangedRect_.width - (showScrollBar_ ? scrollBarWidth_ : 0.0f), arrangedRect_.height);
                if (rich) { rich->Measure(Size(w, itemHeight_)); rich->Arrange(rowRect(rich.get())); rich->SetClipRect(rowClip); childrenView_.push_back(rich.get()); continue; }
                int k = vi - first;
                auto& lb = pool_[k];
                if (!lb) continue;
                bool srcChanged = (poolSrc_[k] != src);
                if (srcChanged) {
                    poolSrc_[k] = src;
                    PreparePoolLabel(lb);
                    lb->ClearChildren();
                    lb->SetImage(nullptr);
                    lb->SetIcon(Icon::None);
                    if (asyncLabelFetcher_) {
                        auto ait = asyncLabelCache_.find(src);
                        if (ait != asyncLabelCache_.end()) ApplyViewLabel(*lb, ait->second);
                        else { ViewLabelData empty; ApplyViewLabel(*lb, empty); }
                    }
                    else if (itemLabelProvider_) {
                        lb->SetTextFast(L"");
                        itemLabelProvider_(src, *lb);
                        virtualLabelText_[src] = lb->GetText();
                    }
                    else {
                        lb->SetTextFast(SourceText(src));
                    }
                }   // 自身脏、不冒泡、不重绘
                if (srcChanged || poolW_[k] != w) { poolW_[k] = w; lb->Measure(Size(w, itemHeight_)); }   // 宽度变也要重测（否则盒宽陈旧 → 省略号错位）
                {   // 颜色每帧设（Label::SetTextColor 颜色没变会短路）——修"颜色改了看不到"
                    auto cIt = rowTextColors_.find(src);
                    D2D1_COLOR_F tc = (cIt != rowTextColors_.end()) ? cIt->second : textColor_;
                    lb->SetTextColor(Color(tc.r, tc.g, tc.b, tc.a));
                }
                lb->Arrange(rowRect(lb.get()));
                lb->SetClipRect(rowClip);              // 裁到内容视口（不压滚动条）
                childrenView_.push_back(lb.get());
            }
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
            float effectiveRowHeight = buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_;
            if (effectiveRowHeight <= 0.0f) return;   // 防御：行高为 0 时不能做浮点除法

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
            EnsureView();
            int vc = (int)view_.size();
            int firstVisible = (int)(snapped / effectiveRowHeight);
            int lastVisible = (int)((snapped + arrangedRect_.height) / effectiveRowHeight);
            lastVisible = min(lastVisible, vc - 1);
            if (firstVisible < 0) firstVisible = 0;

            IDWriteTextFormat* fmt = GetFontFormat();

            for (int vi = firstVisible; vi <= lastVisible && vi < vc; ++vi) {
                int i = view_[vi];   // 源行号（选择/悬停/勾选/交替色都按它）
                float itemY = arrangedRect_.y + vi * effectiveRowHeight - snapped;
                D2D1_RECT_F itemRect = D2D1::RectF(arrangedRect_.x, itemY,
                    arrangedRect_.x + viewportWidth, itemY + itemHeight_);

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
                float indicatorTop = arrangedRect_.y + indicatorY_ - Snap(scrollOffsetY_);
                float indicatorHeight = itemHeight_ * indicatorHeightRatio_;
                float indicatorOffset = (itemHeight_ - indicatorHeight) / 2.0f;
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
            if (arrangedRect_.Contains(x, y)) {
                if (showScrollBar_) {
                    float trackX = arrangedRect_.x + arrangedRect_.width - scrollBarWidth_;
                    if (x >= trackX) return this;
                }
                return this;
            }
            return nullptr;
        }

        void OnMouseEnter() override { isHovered_ = true; RequestRepaint(); MouseEnter.Fire(); }
        void OnMouseLeave() override {
            isHovered_ = false;
            hoveredIndex_ = -1;
            isScrollBarHovered_ = false;
            RequestRepaint();
            MouseLeave.Fire();
        }
        void OnMouseMove(float x, float y) override {
            auto _rg = RenderGuard();   // 与 render 线程的 GetChildren/EnsureView 串行（避免惰性重建 view_ 的竞态）
            int prevHover = hoveredIndex_;
            bool prevScrollHover = isScrollBarHovered_;
            if (isDraggingScroll_) {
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
                if (hoveredIndex_ != prevHover || isScrollBarHovered_ != prevScrollHover) RequestRepaint();
                return;
            }
            isScrollBarHovered_ = (showScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_);
            if (showScrollBar_ && x >= arrangedRect_.x + arrangedRect_.width - scrollBarWidth_) {
                hoveredIndex_ = -1;
                if (hoveredIndex_ != prevHover || isScrollBarHovered_ != prevScrollHover) RequestRepaint();
                return;
            }
            float effectiveRowHeight = buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_;
            if (effectiveRowHeight <= 0.0f) { hoveredIndex_ = -1; return; }
            float relY = LocalToContentY(y);
            int vi = (int)(relY / effectiveRowHeight);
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
            if (hoveredIndex_ != prevHover || isScrollBarHovered_ != prevScrollHover) RequestRepaint();
            MouseMove.Fire(x, y);
        }
        bool OnContextMenu(float x, float y) override {
            auto _rg = RenderGuard();
            lastContextRow_ = -1;
            if (arrangedRect_.Contains(x, y)) {
                float effectiveRowHeight = buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_;
                if (effectiveRowHeight <= 0.0f) return false;
                float relY = LocalToContentY(y);
                int vi = (int)(relY / effectiveRowHeight);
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
                        isDraggingScroll_ = true;
                        dragStartMouseY_ = y;
                        dragStartScrollY_ = scrollOffsetY_;
                        return;
                    }
                    else {
                        float ratio = (y - trackY - thumbLength / 2) / (trackHeight - thumbLength);
                        targetScrollOffsetY_ = clamp(ratio * maxScrollY_, 0.0f, maxScrollY_);
                        RequestRepaint();
                        return;
                    }
                }
            }
            float effectiveRowHeight = buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_;
            if (effectiveRowHeight <= 0.0f) return;
            float relY = LocalToContentY(y);
            int vi = (int)(relY / effectiveRowHeight);
            int idx = (vi >= 0 && vi < VisibleCount()) ? SourceOfVisible(vi) : -1;

            pressActive_ = true;
            marqueeActive_ = false;
            pressStartCX_ = x - arrangedRect_.x;
            pressStartCY_ = LocalToContentY(y);
            marqueeCurCX_ = pressStartCX_;
            marqueeCurCY_ = pressStartCY_;

            if (idx >= 0 && !IsItemDisabled(idx)) {
                if (itemsCheckable_) {
                    float eff = buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_;
                    float itemTop = arrangedRect_.y + vi * eff - Snap(scrollOffsetY_);
                    float cy = itemTop + itemHeight_ / 2.0f;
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
                if (isDouble) ItemDoubleClicked(idx);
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
            if (maxScrollY_ > 0) {
                targetScrollOffsetY_ = clamp(targetScrollOffsetY_ - deltaY * scrollWheelStep_, 0.0f, maxScrollY_);
                RequestRepaint();
                return true;
            }
            return false;
        }
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            auto _rg = RenderGuard();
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
            case VK_PRIOR: { int page = max(1, (int)(arrangedRect_.height / itemHeight_)); pick(max(0, (cur < 0 ? 0 : cur) - page)); break; }
            case VK_NEXT: { int page = max(1, (int)(arrangedRect_.height / itemHeight_)); pick(min(vc - 1, (cur < 0 ? 0 : cur) + page)); break; }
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
            UIElement::ReleaseDeviceResources();
        }

    private:
        int lastContextRow_ = -1;   // 最近一次右键所在行（OnContextMenu 记录）
        void EmitMultiSelection() {
            if (selectionMode_ != SelectionMode::Single) SelectionChangedMulti(GetSelectedIndices());
        }
        void RequestAsyncLabels(int first, int last) {
            if (!asyncLabelFetcher_ || first < 0 || last < first || view_.empty()) return;
            int srcFirst = view_[min(first, (int)view_.size() - 1)];
            int srcLast = view_[min(last, (int)view_.size() - 1)];
            int count = srcLast - srcFirst + 1;
            if (count <= 0) return;
            const int preload = max(64, (count + 1) * 4);
            srcFirst = max(0, srcFirst - preload);
            srcLast = min(GetItemCount() - 1, srcLast + preload);
            count = max(0, srcLast - srcFirst + 1);
            if (asyncLoading_ && !(srcLast < asyncFirst_ || srcFirst >= asyncFirst_ + asyncCount_)) return;
            bool allCached = true;
            for (int i = srcFirst; i <= srcLast; ++i) if (asyncLabelCache_.find(i) == asyncLabelCache_.end()) { allCached = false; break; }
            if (allCached) return;
            asyncFirst_ = srcFirst;
            asyncCount_ = count;
            asyncLoading_ = true;
            auto alive = asyncAlive_;
            asyncLabelFlow_.Start(AsyncOwner(alive),
                [fetch = asyncLabelFetcher_, first = srcFirst, count = count](AsyncCancelToken token, AsyncProgress progress) {
                    return fetch(first, count, token, progress);
                },
                [this, alive](AsyncLabelBatch batch) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    const int span = (int)batch.rows.size();
                    const int keepFirst = max(0, batch.first - span * 2);
                    const int keepLast = min(GetItemCount() - 1, batch.first + span * 2);
                    for (auto it = asyncLabelCache_.begin(); it != asyncLabelCache_.end(); ) {
                        if (it->first < keepFirst || it->first > keepLast) it = asyncLabelCache_.erase(it); else ++it;
                    }
                    for (size_t i = 0; i < batch.rows.size(); ++i)
                        asyncLabelCache_[batch.first + (int)i] = std::move(batch.rows[i]);
                    asyncLoading_ = false;
                    for (auto& source : poolSrc_) source = -1;
                    childrenDirty_ = true;
                    lastChildrenSig_ = ~0ull;
                    RequestRepaint();
                },
                [this, alive](std::exception_ptr) {
                    if (!alive->load()) return;
                    asyncLoading_ = false;
                    RequestRepaint();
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
            if (!asyncFetcher_ || first < 0 || last < first || view_.empty()) return;
            int srcFirst = view_[min(first, (int)view_.size() - 1)];
            int srcLast = view_[min(last, (int)view_.size() - 1)];
            int count = srcLast - srcFirst + 1;
            if (count <= 0) return;
            const int preload = max(64, (count + 1) * 4);
            srcFirst = max(0, srcFirst - preload);
            srcLast = min(GetItemCount() - 1, srcLast + preload);
            count = max(0, srcLast - srcFirst + 1);
            if (asyncLoading_ && !(srcLast < asyncFirst_ || srcFirst >= asyncFirst_ + asyncCount_)) return;
            bool allCached = true;
            for (int i = srcFirst; i <= srcLast; ++i) if (asyncCache_.find(i) == asyncCache_.end()) { allCached = false; break; }
            if (allCached) return;
            asyncFirst_ = srcFirst;
            asyncCount_ = count;
            asyncLoading_ = true;
            auto alive = asyncAlive_;
            asyncFlow_.Start(AsyncOwner(alive),
                [fetch = asyncFetcher_, first = srcFirst, count = count](AsyncCancelToken token, AsyncProgress progress) {
                    return fetch(first, count, token, progress);
                },
                [this, alive](AsyncRowBatch batch) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    const int span = (int)batch.rows.size();
                    const int keepFirst = max(0, batch.first - span * 2);
                    const int keepLast = min(GetItemCount() - 1, batch.first + span * 2);
                    for (auto it = asyncCache_.begin(); it != asyncCache_.end(); ) {
                        if (it->first < keepFirst || it->first > keepLast) it = asyncCache_.erase(it); else ++it;
                    }
                    for (size_t i = 0; i < batch.rows.size(); ++i)
                        asyncCache_[batch.first + (int)i] = std::move(batch.rows[i]);
                    asyncLoading_ = false;
                    for (auto& source : poolSrc_) source = -1;
                    childrenDirty_ = true;
                    lastChildrenSig_ = ~0ull;
                    RequestRepaint();
                },
                [this, alive](std::exception_ptr) {
                    if (!alive->load()) return;
                    asyncLoading_ = false;
                    RequestRepaint();
                },
                {},
                [this, alive]() {
                    if (!alive->load()) return;
                    asyncLoading_ = false;
                    RequestRepaint();
                });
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
            float eff = buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_;
            if (selectedIndex_ != -1) {
                selectedIndex_ = -1;
                SelectionChanged(-1);
            }
            EnsureView();
            std::unordered_set<int> prev = multiSel_;
            multiSel_.clear();
            // 框选按"屏幕位置"选：位置 = 可见序 × 行高，只在命中窗口内遍历（O(命中数) 而非 O(N)）
            int vc = (int)view_.size();
            int first = (eff > 0.0f) ? (int)(y0 / eff) : 0;
            int last = (eff > 0.0f) ? (int)(y1 / eff) + 1 : vc - 1;
            if (first < 0) first = 0;
            if (last > vc - 1) last = vc - 1;
            for (int vi = first; vi <= last; ++vi) {
                float top = vi * eff, bottom = top + eff;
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
            float contentHeight = view_.size() * (buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_);
            showScrollBar_ = contentHeight > arrangedRect_.height;
            scrollY_.SetMetrics(arrangedRect_.height, contentHeight);
            scrollOffsetY_ = clamp(scrollOffsetY_, 0.0f, maxScrollY_);
            targetScrollOffsetY_ = clamp(targetScrollOffsetY_, 0.0f, maxScrollY_);
        }

        int pendingEnsureVisible_ = -1;
        void EnsureVisible(int index) {
            if (index < 0) return;
            // Before the first arrangement there is no viewport. Computing a
            // scroll offset against height=0 hides even the first selected row.
            if (arrangedRect_.height <= 0) { pendingEnsureVisible_ = index; return; }
            int vi = VisibleOfSource(index);
            if (vi < 0) return;
            float effectiveRowHeight = buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_;
            float itemTop = vi * effectiveRowHeight;
            float itemBottom = itemTop + itemHeight_;
            if (itemTop < scrollOffsetY_) {
                targetScrollOffsetY_ = itemTop;
            }
            else if (itemBottom > scrollOffsetY_ + arrangedRect_.height) {
                targetScrollOffsetY_ = itemBottom - arrangedRect_.height;
            }
            targetScrollOffsetY_ = clamp(targetScrollOffsetY_, 0.0f, maxScrollY_);
        }

        void UpdateIndicatorTarget() {
            EnsureView();
            int vi = (selectedIndex_ >= 0) ? VisibleOfSource(selectedIndex_) : -1;
            if (vi >= 0) {
                targetIndicatorY_ = vi * (buttonMode_ ? (itemHeight_ + buttonSpacing_) : itemHeight_);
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
                return it != asyncCache_.end() ? it->second : std::wstring(L"\u2026");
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
            ReleaseRowPool();
            auto _rg = RenderGuard();
            virtual_ = true;
            virtualProvider_ = nullptr;
            itemLabelProvider_ = nullptr;
            asyncFetcher_ = nullptr;
            asyncLabelFetcher_ = nullptr;
            asyncCache_.clear();
            asyncLabelCache_.clear();
            if (asyncLabelFlow_) asyncLabelFlow_.Cancel();
            asyncLoading_ = false;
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
            asyncFirst_ = 0;
            asyncCount_ = 0;
            viewDirty_ = true; childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void SetAsyncLabelProvider(int n, AsyncLabelFetcher fetcher) {
            SetItemCount(n);
            asyncLabelFetcher_ = std::move(fetcher);
            virtualCount_ = max(0, n);
            asyncLabelCache_.clear();
            asyncLoading_ = false;
            asyncFirst_ = 0;
            asyncCount_ = 0;
            viewDirty_ = true; childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void NotifyReset(int n = -1) {
            for (auto& source : poolSrc_) source = -1;
            if (n >= 0) virtualCount_ = max(0, n);
            asyncCache_.clear();
            asyncLabelCache_.clear();
            virtualLabelText_.clear();
            asyncLoading_ = false;
            if (asyncFlow_) asyncFlow_.Cancel();
            if (asyncLabelFlow_) asyncLabelFlow_.Cancel();
            viewDirty_ = true; childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
        void NotifyChanged(int first, int count) {
            for (auto& source : poolSrc_) source = -1;
            if (count <= 0) return;
            for (int i = first; i < first + count; ++i) { asyncCache_.erase(i); asyncLabelCache_.erase(i); virtualLabelText_.erase(i); }
            asyncLoading_ = false;
            if (asyncFlow_) asyncFlow_.Cancel();
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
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
        void SetFilter(std::function<bool(int)> pred) { auto _rg = RenderGuard(); filter_ = std::move(pred); viewDirty_ = true; childrenDirty_ = true; InvalidateLayout(); RequestRepaint(); }
        void ClearFilter() { auto _rg = RenderGuard(); if (!filter_) return; filter_ = nullptr; viewDirty_ = true; childrenDirty_ = true; InvalidateLayout(); RequestRepaint(); }

        // 排序（自定义比较器：源行号；稳定）
        void SetViewComparator(std::function<bool(int,int)> cmp) { auto _rg = RenderGuard(); viewCmp_ = std::move(cmp); }
        void SortView(bool ascending = true) { auto _rg = RenderGuard(); viewSortAsc_ = ascending; viewSortActive_ = (viewCmp_ != nullptr); viewDirty_ = true; childrenDirty_ = true; InvalidateLayout(); RequestRepaint(); }
        void ClearViewSort() { auto _rg = RenderGuard(); viewCmp_ = nullptr; viewSortActive_ = false; viewDirty_ = true; childrenDirty_ = true; InvalidateLayout(); RequestRepaint(); }

        // 选择：SetSelectedIndex/GetSelectedIndex 即源行号；下面是"可见序"便捷入口
        void SetSelectedVisible(int vi) { SetSelectedIndex(SourceOfVisible(vi)); }
        int  GetSelectedVisible() const { return VisibleOfSource(selectedIndex_); }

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
        int asyncFirst_ = 0;
        int asyncCount_ = 0;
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

    // ==================== 表格视图 TableView ====================
    class TableView : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::DataGrid; }
        std::wstring_view GetStyleControlType() const override { return L"TableView"; }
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
        int GetContextRow() const { return lastContextRow_; }      // 最近一次右键所在行（-1=无）
        int GetContextColumn() const { return lastContextCol_; }   // 最近一次右键所在列（-1=无）
        // 坐标换算辅助（X，不含表头）
        float ContentToLocalX(float cx) const { return arrangedRect_.x - Snap(scrollOffsetX_) + cx; }
        float LocalToContentX(float lx) const { return lx - arrangedRect_.x + Snap(scrollOffsetX_); }
        float GetScrollOffsetY() const { return Snap(scrollOffsetY_); }
        void SetScrollOffsetY(float v) {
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
            isHorizontalHovered_(false) {
            width_ = DefaultWidth;
            height_ = DefaultHeight;
        }
        ~TableView() override {
            if (asyncCellAlive_) asyncCellAlive_->store(false);
            asyncCellFlow_.Cancel();
        }

        // 数据变更与 render 线程串行（架构 B：GetChildren 在 render 线程读 data_）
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
                UpdateScrollInfo();
                InvalidateLayout();
                RequestRepaint();
            }
        }
        void SetRowCount(int rows) {
            auto _rg = RenderGuard();
            rows = max(0, rows);
            rowCount_ = rows;
            cellText_.assign((size_t)rows, std::vector<std::wstring>((size_t)colCount_));
            childrenView_.clear();   // 即将释放富项 Label，先清裸指针
            richCells_.clear();
            virtualCellText_.clear();
            asyncCellCache_.clear();
            if (asyncCellFlow_) asyncCellFlow_.Cancel();
            InvalidateCellPool();
            hiddenRows_.clear();
            if (selectedRow_ >= rows) selectedRow_ = -1;
            if (hoveredRow_ >= rows) hoveredRow_ = -1;
            disabledRows_.clear();
            rowHeights_.clear();
            cellTextColors_.clear();
            cellTips_.clear();
            viewDirty_ = true;
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetColumnCount(int cols) {
            auto _rg = RenderGuard();
            cols = max(0, cols);
            colCount_ = cols;
            headers_.resize(cols);
            columnWidths_.assign(cols, DefaultMinColumnWidth);
            for (auto& row : cellText_) row.resize((size_t)cols);
            virtualCellText_.clear();
            asyncCellCache_.clear();
            if (asyncCellFlow_) asyncCellFlow_.Cancel();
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
        void SetFilter(std::function<bool(int)> pred) { auto _rg = RenderGuard(); rowFilter_ = std::move(pred); viewDirty_ = true; childrenDirty_ = true; UpdateScrollInfo(); RequestRepaint(); }
        void ClearFilter() { auto _rg = RenderGuard(); if (!rowFilter_) return; rowFilter_ = nullptr; viewDirty_ = true; childrenDirty_ = true; UpdateScrollInfo(); RequestRepaint(); }
        void SetViewComparator(std::function<bool(int,int)> cmp) { auto _rg = RenderGuard(); rowViewCmp_ = std::move(cmp); }
        void SortView(bool ascending = true) { auto _rg = RenderGuard(); rowSortAsc_ = ascending; rowSortActive_ = (rowViewCmp_ != nullptr); viewDirty_ = true; childrenDirty_ = true; UpdateScrollInfo(); RequestRepaint(); }
        void ClearViewSort() { auto _rg = RenderGuard(); rowViewCmp_ = nullptr; rowSortActive_ = false; viewDirty_ = true; childrenDirty_ = true; UpdateScrollInfo(); RequestRepaint(); }
        int VisibleCount() const { EnsureView(); return (int)view_.size(); }
        int SourceOfVisible(int vi) const { EnsureView(); return (vi >= 0 && vi < (int)view_.size()) ? view_[vi] : -1; }
        int VisibleOfSource(int src) const { EnsureView(); return (src >= 0 && src < (int)srcToView_.size()) ? srcToView_[src] : -1; }

        void SetItem(int row, int col, std::shared_ptr<Label> label) {
            auto _rg = RenderGuard();
            if (row < 0 || row >= rowCount_ || col < 0 || col >= colCount_ || !label) return;
            richCells_[CellKey(row, col)] = label;                       // 富项格整格用它
            if (row < (int)cellText_.size() && col < (int)cellText_[row].size())
                cellText_[row][(size_t)col] = label->GetText();
            PrepareCellLabel(label, col); label->SetParent(this);
            childrenDirty_ = true; InvalidateCellPool(); InvalidateLayout(); RequestRepaint();
        }
        void SetItem(int row, int col, const std::wstring& text) {
            auto _rg = RenderGuard();
            if (row < 0 || row >= rowCount_ || col < 0 || col >= colCount_) return;
            if (row < (int)cellText_.size() && col < (int)cellText_[row].size())
                cellText_[row][(size_t)col] = text;
            richCells_.erase(CellKey(row, col));                          // 纯文本覆盖富项
            virtualCellText_.erase(CellKey(row, col));
            childrenDirty_ = true; InvalidateCellPool(); RequestRepaint();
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
            richCells_.clear();
            virtualCellText_.clear();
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
            asyncCellCache_.clear();
            if (asyncCellFlow_) asyncCellFlow_.Cancel();
            InvalidateCellPool();
            childrenDirty_ = true; lastChildrenSig_ = ~0ull;
            UpdateScrollInfo(); InvalidateLayout(); RequestRepaint();
        }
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
            auto _rg = RenderGuard();
            if (index < 0 || index >= colCount_) return;
            headers_.erase(headers_.begin() + index);
            if (index < (int)columnWidths_.size()) columnWidths_.erase(columnWidths_.begin() + index);
            for (auto& row : cellText_) if (index < (int)row.size()) row.erase(row.begin() + index);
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
            RequestRepaint();
        }
        std::wstring GetHeaderLabel(int col) const {
            return (col >= 0 && col < (int)headers_.size()) ? headers_[col] : L"";
        }

        // ---------- 显示选项 ----------
        void SetHeaderVisible(bool visible) { headerVisible_ = visible; InvalidateLayout(); RequestRepaint(); }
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
            InvalidateLayout();
            RequestRepaint();
        }
        void SetColumnWidth(int col, float width) {
            auto _rg = RenderGuard();
            if (col < 0 || col >= colCount_) return;
            columnWidths_[col] = max(DefaultMinColumnWidth, width);
            UpdateScrollInfo();
            InvalidateCache();
            InvalidateLayout();
            RequestRepaint();
        }
        float GetColumnWidth(int col) const {
            if (col < 0 || col >= colCount_) return 0;
            return columnWidths_[col];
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
            for (int newPos = 0; newPos < rowCount_; ++newPos) {
                int oldRow = perm[newPos];
                oldToNew[oldRow] = newPos;
                newText[newPos] = cellText_[oldRow];
            }
            for (auto& kv : richCells_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (r >= 0 && r < rowCount_) newRich[CellKey(oldToNew[r], c)] = kv.second; }
            cellText_ = std::move(newText);
            richCells_ = std::move(newRich);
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
        void SetRowHeight(float height) { auto _rg = RenderGuard(); rowHeight_ = height; metricsDirty_ = true; UpdateScrollInfo(); UpdateIndicatorTarget(); InvalidateLayout(); RequestRepaint(); }
        void SetRowHeightAt(int row, float height) {
            auto _rg = RenderGuard();
            if (row < 0 || row >= rowCount_) return;
            rowHeights_[row] = max(8.0f, height);
            metricsDirty_ = true;
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        float GetRowHeightAt(int row) const {   // row = 源行号（不经过视图）
            auto it = rowHeights_.find(row);
            return it != rowHeights_.end() ? it->second : rowHeight_;
        }
        void ClearRowHeightAt(int row) { auto _rg = RenderGuard(); rowHeights_.erase(row); metricsDirty_ = true; UpdateScrollInfo(); InvalidateLayout(); RequestRepaint(); }
        void SetHeaderHeight(float height) { auto _rg = RenderGuard(); headerHeight_ = height; InvalidateLayout(); RequestRepaint(); }
        void SetIndicatorWidth(float width) { auto _rg = RenderGuard(); indicatorWidth_ = width; RequestRepaint(); }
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
            InvalidateCellPool();
            childrenDirty_ = true;
            lastChildrenSig_ = ~0ull;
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
        void SetCheckable(bool enable) { auto _rg = RenderGuard(); itemsCheckable_ = enable; if (!enable) checkedRows_.clear(); childrenDirty_ = true; RequestRepaint(); }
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
        void RequestAsyncCells(int firstVi, int lastVi) {
            if (!asyncCellFetcher_ || firstVi < 0 || lastVi < firstVi || view_.empty()) return;
            int srcFirst = view_[min(firstVi, (int)view_.size() - 1)];
            int srcLast = view_[min(lastVi, (int)view_.size() - 1)];
            int count = srcLast - srcFirst + 1;
            if (count <= 0) return;
            const int preload = max(64, (count + 1) * 4);
            srcFirst = max(0, srcFirst - preload);
            srcLast = min(rowCount_ - 1, srcLast + preload);
            count = max(0, srcLast - srcFirst + 1);
            if (asyncCellLoading_ && !(srcLast < asyncCellFirst_ || srcFirst >= asyncCellFirst_ + asyncCellCount_)) return;
            bool allCached = true;
            for (int r = srcFirst; r <= srcLast && allCached; ++r)
                for (int c = 0; c < colCount_; ++c)
                    if (asyncCellCache_.find(CellKey(r, c)) == asyncCellCache_.end()) { allCached = false; break; }
            if (allCached) return;
            asyncCellFirst_ = srcFirst;
            asyncCellCount_ = count;
            asyncCellLoading_ = true;
            auto alive = asyncCellAlive_;
            asyncCellFlow_.Start(AsyncOwner(alive),
                [fetch = asyncCellFetcher_, first = srcFirst, count = count](AsyncCancelToken token, AsyncProgress progress) {
                    return fetch(first, count, token, progress);
                },
                [this, alive](AsyncCellBatch batch) {
                    if (!alive->load()) return;
                    auto _rg = RenderGuard();
                    const int span = (int)batch.rows.size();
                    const int keepFirst = max(0, batch.first - span * 2);
                    const int keepLast = min(rowCount_ - 1, batch.first + span * 2);
                    for (auto it = asyncCellCache_.begin(); it != asyncCellCache_.end(); ) {
                        int r = CellKeyRow(it->first);
                        if (r < keepFirst || r > keepLast) it = asyncCellCache_.erase(it); else ++it;
                    }
                    for (size_t r = 0; r < batch.rows.size(); ++r) {
                        for (size_t c = 0; c < batch.rows[r].size(); ++c)
                            asyncCellCache_[CellKey(batch.first + (int)r, (int)c)] = std::move(batch.rows[r][c]);
                    }
                    asyncCellLoading_ = false;
                    InvalidateCellPool();
                    childrenDirty_ = true; lastChildrenSig_ = ~0ull;
                    RequestRepaint();
                },
                [this, alive](std::exception_ptr) {
                    if (!alive->load()) return;
                    asyncCellLoading_ = false;
                    RequestRepaint();
                },
                {},
                [this, alive]() {
                    if (!alive->load()) return;
                    asyncCellLoading_ = false;
                    RequestRepaint();
                });
        }

        void RefreshChildren() override {   // 只在 update/layout 阶段（UI 线程）调用；GetChildren 不再改树
            EnsureView();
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
                                else { ViewLabelData empty; ApplyViewLabel(*lb, empty); }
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
                return this;
            }
            return nullptr;
        }

        void OnMouseEnter() override { RequestRepaint(); MouseEnter.Fire(); }
        void OnMouseLeave() override {
            hoveredRow_ = -1;
            hoveredCol_ = -1;
            isVerticalHovered_ = false;
            isHorizontalHovered_ = false;
            SetCursor(LoadCursor(nullptr, IDC_ARROW));
            RequestRepaint();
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
                for (int col = 0; col < colCount_ - 1; ++col) {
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
                if (hoveredRow_ != prevRow || hoveredCol_ != prevCol || isVerticalHovered_ != prevVH || isHorizontalHovered_ != prevHH) RequestRepaint();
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
            if (hoveredRow_ != prevRow || hoveredCol_ != prevCol || isVerticalHovered_ != prevVH || isHorizontalHovered_ != prevHH) RequestRepaint();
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
                for (int col = 0; col < colCount_ - 1; ++col) {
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
                    isDraggingVertical_ = true;
                    dragStartMouseY_ = y;
                    dragStartScrollY_ = scrollOffsetY_;
                    return;
                }
                else {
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
                if (isDouble) CellDoubleClicked(row, col);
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
                    RequestRepaint();
                }
            }
            else {
                if (verticalScrollHoverProgress_ > 0.0f) {
                    verticalScrollHoverProgress_ -= hoverAnimationSpeed_ * deltaTime;
                    if (verticalScrollHoverProgress_ < 0.0f) verticalScrollHoverProgress_ = 0.0f;
                    RequestRepaint();
                }
            }
            if (isHorizontalHovered_ || isDraggingHorizontal_) {
                if (horizontalScrollHoverProgress_ < 1.0f) {
                    horizontalScrollHoverProgress_ += hoverAnimationSpeed_ * deltaTime;
                    if (horizontalScrollHoverProgress_ > 1.0f) horizontalScrollHoverProgress_ = 1.0f;
                    RequestRepaint();
                }
            }
            else {
                if (horizontalScrollHoverProgress_ > 0.0f) {
                    horizontalScrollHoverProgress_ -= hoverAnimationSpeed_ * deltaTime;
                    if (horizontalScrollHoverProgress_ < 0.0f) horizontalScrollHoverProgress_ = 0.0f;
                    RequestRepaint();
                }
            }
            ConvergeValue(indicatorY_, targetIndicatorY_, 0.1f);
            ConvergeValue(scrollOffsetX_, targetScrollOffsetX_, 0.1f);
            ConvergeValue(scrollOffsetY_, targetScrollOffsetY_, 0.1f);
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
            for (auto& kv : richCells_) if (kv.second) kv.second->ReleaseDeviceResources();
            for (auto& l : pool_) if (l) l->ReleaseDeviceResources();
            UIElement::ReleaseDeviceResources();
        }

    private:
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
        float GetEffectiveColumnWidth(int col) const {
            if (col < 0 || col >= (int)columnWidths_.size()) return DefaultMinColumnWidth;
            if (hiddenColumns_.count(col)) return 0.0f;
            float w = columnWidths_[col];
            // 第一列左侧要容纳“选中指示条 + 勾选框”（即单元格文字右移的那段），不补回来会把文字挤窄
            if (col == 0) { w += indicatorWidth_; if (itemsCheckable_) w += 21.0f; }
            return w;
        }

        bool IsCellSelected(int row, int col) const { return cellSel_.count(CellKey(row, col)) > 0; }

        // ---------- 每行高度 ----------
        // ---------- 可见行视图 + 可见序行度量 ----------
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
            rowTops_.assign(view_.size() + 1, 0.0f);
            for (int vi = 0; vi < (int)view_.size(); ++vi) {
                float h = rowHeight_;
                auto it = rowHeights_.find(view_[vi]);
                if (it != rowHeights_.end()) h = it->second;
                rowTops_[(size_t)vi + 1] = rowTops_[(size_t)vi] + h;
            }
            viewVersion_++;
        }
        void RebuildRowMetrics() { metricsDirty_ = true; EnsureView(); }
        float RowTop(int vi) const {
            EnsureView();
            if (rowTops_.empty() || vi < 0) return 0.0f;
            if (vi >= (int)rowTops_.size()) return rowTops_.back();
            return rowTops_[vi];
        }
        float RowHeightAt(int vi) const {
            EnsureView();
            if (rowTops_.empty()) return rowHeight_;
            if (vi < 0 || vi + 1 >= (int)rowTops_.size()) return rowHeight_;
            return rowTops_[vi + 1] - rowTops_[vi];
        }
        float TotalRowsHeight() const { EnsureView(); return rowTops_.empty() ? 0.0f : rowTops_.back(); }
        int RowAtY(float relY) const {
            EnsureView();
            int n = (int)view_.size();
            if (n <= 0 || rowTops_.size() < 2) return -1;
            int lo = 0, hi = n - 1, res = -1;
            while (lo <= hi) {
                int m = (lo + hi) / 2;
                if (rowTops_[m] <= relY) { res = m; lo = m + 1; }
                else hi = m - 1;
            }
            if (res < 0) return -1;
            if (relY >= rowTops_[res + 1]) return -1;
            return res;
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
                if (!(colX + w < x0 || colX > x1)) hitCols.push_back(col);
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
            std::unordered_map<long long, D2D1_COLOR_F> nc;
            for (auto& kv : cellTextColors_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (r >= index) r++; nc[CellKey(r, c)] = kv.second; }
            cellTextColors_ = std::move(nc);
            std::unordered_map<long long, std::wstring> nt;
            for (auto& kv : cellTips_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (r >= index) r++; nt[CellKey(r, c)] = kv.second; }
            cellTips_ = std::move(nt);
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
            std::unordered_map<long long, D2D1_COLOR_F> nc;
            for (auto& kv : cellTextColors_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (r == index) continue; if (r > index) r--; nc[CellKey(r, c)] = kv.second; }
            cellTextColors_ = std::move(nc);
            std::unordered_map<long long, std::wstring> nt;
            for (auto& kv : cellTips_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (r == index) continue; if (r > index) r--; nt[CellKey(r, c)] = kv.second; }
            cellTips_ = std::move(nt);
        }
        void OnColumnInserted(int index) {
            { std::unordered_set<int> nhc; for (int c : hiddenColumns_) nhc.insert(c >= index ? c + 1 : c); hiddenColumns_ = std::move(nhc); }
            { std::unordered_map<int, TextHAlign> na; for (auto& kv : columnAlign_) na[kv.first >= index ? kv.first + 1 : kv.first] = kv.second; columnAlign_ = std::move(na); }
            { std::unordered_map<int, std::function<bool(const std::wstring&, const std::wstring&)>> ncmp; for (auto& kv : columnComparators_) ncmp[kv.first >= index ? kv.first + 1 : kv.first] = kv.second; columnComparators_ = std::move(ncmp); }
            std::unordered_map<long long, D2D1_COLOR_F> nc;
            for (auto& kv : cellTextColors_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (c >= index) c++; nc[CellKey(r, c)] = kv.second; }
            cellTextColors_ = std::move(nc);
            std::unordered_map<long long, std::wstring> nt;
            for (auto& kv : cellTips_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (c >= index) c++; nt[CellKey(r, c)] = kv.second; }
            cellTips_ = std::move(nt);
        }
        void OnColumnRemoved(int index) {
            { std::unordered_set<int> nhc; for (int c : hiddenColumns_) { if (c == index) continue; nhc.insert(c > index ? c - 1 : c); } hiddenColumns_ = std::move(nhc); }
            { std::unordered_map<int, TextHAlign> na; for (auto& kv : columnAlign_) { if (kv.first == index) continue; na[kv.first > index ? kv.first - 1 : kv.first] = kv.second; } columnAlign_ = std::move(na); }
            { std::unordered_map<int, std::function<bool(const std::wstring&, const std::wstring&)>> ncmp; for (auto& kv : columnComparators_) { if (kv.first == index) continue; ncmp[kv.first > index ? kv.first - 1 : kv.first] = kv.second; } columnComparators_ = std::move(ncmp); }
            std::unordered_map<long long, D2D1_COLOR_F> nc;
            for (auto& kv : cellTextColors_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (c == index) continue; if (c > index) c--; nc[CellKey(r, c)] = kv.second; }
            cellTextColors_ = std::move(nc);
            std::unordered_map<long long, std::wstring> nt;
            for (auto& kv : cellTips_) { int r = CellKeyRow(kv.first), c = CellKeyCol(kv.first); if (c == index) continue; if (c > index) c--; nt[CellKey(r, c)] = kv.second; }
            cellTips_ = std::move(nt);
        }

        void UpdateScrollInfo() {
            RebuildRowMetrics();
            float totalContentWidth = 0;
            for (int i = 0; i < colCount_; ++i) totalContentWidth += GetEffectiveColumnWidth(i);
            float totalContentHeight = headerHeight_ + TotalRowsHeight();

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
        }

        void EnsureVisible(int row, int col) {
            if (row < 0 || col < 0) return;
            int vi = VisibleOfSource(row);
            if (vi < 0) return;
            float rowTop = headerHeight_ + RowTop(vi);
            float rowBottom = headerHeight_ + RowTop(vi + 1);
            if (rowTop < scrollOffsetY_) {
                targetScrollOffsetY_ = rowTop;
            }
            else if (rowBottom > scrollOffsetY_ + arrangedRect_.height) {
                targetScrollOffsetY_ = rowBottom - arrangedRect_.height;
            }
            targetScrollOffsetY_ = clamp(targetScrollOffsetY_, 0.0f, maxScrollY_);

            float colX = 0;
            for (int i = 0; i < col; ++i) colX += GetEffectiveColumnWidth(i);
            float colWidth = GetEffectiveColumnWidth(col);
            if (colX < scrollOffsetX_) {
                targetScrollOffsetX_ = colX;
            }
            else if (colX + colWidth > scrollOffsetX_ + arrangedRect_.width) {
                targetScrollOffsetX_ = colX + colWidth - arrangedRect_.width;
            }
            targetScrollOffsetX_ = clamp(targetScrollOffsetX_, 0.0f, maxScrollX_);
        }

        void HandleVerticalScrollDrag(float mouseY) {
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
        mutable std::vector<float> rowTops_;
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
        CellLabelProvider cellLabelProvider_;
        Label::RichTextClip richClip_ = Label::RichTextClip::Clip;
        std::unordered_map<long long, std::wstring> virtualCellText_;
        AsyncCellFetcher asyncCellFetcher_;
        std::unordered_map<long long, ViewLabelData> asyncCellCache_;
        viewcore::FetchFlow<AsyncCellBatch> asyncCellFlow_;
        std::shared_ptr<std::atomic<bool>> asyncCellAlive_ = std::make_shared<std::atomic<bool>>(true);
        bool asyncCellLoading_ = false;
        int asyncCellFirst_ = 0, asyncCellCount_ = 0;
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

    class TreeView : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::Tree; }
        std::wstring_view GetStyleControlType() const override { return L"TreeView"; }
    private:
        struct RowPlacement {
            std::shared_ptr<TreeNode> node;
            float top = 0.0f;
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
        // ---- 扩展信号 ----
        ZSignal<std::shared_ptr<TreeNode>> ItemDoubleClicked;  // 双击节点
        ZSignal<std::shared_ptr<TreeNode>, bool> ItemRightClicked; // 右键节点（bool 为在首列上）
        ZSignal<int> HeaderClicked;                            // 点击表头（列索引）
        ZSignal<std::vector<std::shared_ptr<TreeNode>>> SelectionChangedMulti; // 多选集合变化
        ZSignal<std::shared_ptr<TreeNode>, TreeNode::CheckState> ItemCheckStateChanged; // 勾选变化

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
            indicatorY_(-1.0f), targetIndicatorY_(0.0f),
            indicatorX_(0.0f), targetIndicatorX_(0.0f),
            rowHeight_(DefaultRowHeight),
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
            isHorizontalHovered_(false) {
            width_ = DefaultWidth;
            height_ = DefaultHeight;
            columnWidths_.push_back(DefaultMinColumnWidth);
            headerLabels_.push_back(L"名称");

            indicatorY_ = -1.0f;
            indicatorX_ = -1.0f;
        }
        ~TreeView() override {
            if (asyncNodeAlive_) asyncNodeAlive_->store(false);
            asyncNodeLabelFlow_.Cancel();
        }

        // 与 render 线程串行（架构 B）：输入/数据变更不得与 render 的 RefreshChildren/Draw 并发改节点状态
        std::unique_lock<std::recursive_mutex> RenderGuard() {
            Window* w = GetWindow();
            return w ? w->LockRender() : std::unique_lock<std::recursive_mutex>();
        }

        // ---------- 列设置 ----------
        void SetColumnCount(int count) {
            count = max(1, count);
            columnCount_ = count;
            ++columnLayoutVersion_;
            asyncNodeLabelCache_.clear();
            if (asyncNodeLabelFlow_) asyncNodeLabelFlow_.Cancel();
            nodeLabelApplied_.clear();
            columnWidths_.assign(count, DefaultMinColumnWidth);
            headerLabels_.resize(count);
            std::function<void(std::shared_ptr<TreeNode>)> updateNode = [&](std::shared_ptr<TreeNode> node) {
                if (!node) return;
                node->columns.resize(count);
                for (auto& child : node->children) updateNode(child);
                };
            for (auto& root : roots_) updateNode(root);
            InvalidateLayout();
            RequestRepaint();
        }
        int GetColumnCount() const { return columnCount_; }
        void SetHeaderLabels(const std::vector<std::wstring>& labels) {
            headerLabels_ = labels;
            if (headerLabels_.size() != columnCount_) headerLabels_.resize(columnCount_);
            InvalidateLayout();
            RequestRepaint();
        }
        void BeginBatch() { BeginUpdate(); }
        void EndBatch() { EndUpdate(); }
        void SetLazyLoader(std::function<void(std::shared_ptr<TreeNode>)> loader) {
            lazyLoader_ = std::move(loader);
            InvalidateLayout();
            RequestRepaint();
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
            nodeLabelProvider_ = std::move(provider);
            asyncNodeLabelFetcher_ = nullptr;
            asyncNodeLabelCache_.clear();
            if (asyncNodeLabelFlow_) asyncNodeLabelFlow_.Cancel();
            ++nodeLabelVersion_;
            nodeLabelApplied_.clear();
            childrenDirty_ = true;
            InvalidateLayout();
            RequestRepaint();
        }
        void SetAsyncNodeLabelProvider(AsyncCellFetcher fetcher) {
            nodeLabelProvider_ = nullptr;
            asyncNodeLabelFetcher_ = std::move(fetcher);
            asyncNodeLabelCache_.clear();
            if (asyncNodeLabelFlow_) asyncNodeLabelFlow_.Cancel();
            ++nodeLabelVersion_;
            nodeLabelApplied_.clear();
            childrenDirty_ = true;
            InvalidateLayout();
            RequestRepaint();
        }
        void RefreshNodeLabels() {
            ++nodeLabelVersion_;
            childrenDirty_ = true;
            InvalidateLayout();
            RequestRepaint();
        }
        void SetColumnWidth(int col, float width) {
            if (col < 0 || col >= columnCount_) return;
            columnWidths_[col] = max(DefaultMinColumnWidth, width);
            ++columnLayoutVersion_;
            InvalidateCache();   // 列布局变了（RefreshChildren 靠它判断是否需重排，免每帧算列签名）
            UpdateScrollInfo();
            InvalidateLayout();
            RequestRepaint();
        }
        float GetColumnWidth(int col) const {
            if (col < 0 || col >= (int)columnWidths_.size()) return DefaultMinColumnWidth;
            return columnWidths_[col];
        }
        // 内容总宽 < 视口宽时，把多余宽度补给最后一列（默认开）。
        // 关掉后列宽严格按 SetColumnWidth / 默认 40 计算，内容会按列宽省略成 "...".
        void SetStretchLastColumn(bool enable) { stretchLastColumn_ = enable; InvalidateLayout(); RequestRepaint(); }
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
            if (!node) return;
            EraseCheckAnim(node);
            EraseExpandAnim(node);
            if (auto p = node->parent.lock()) {
                auto& siblings = p->children;
                siblings.erase(std::remove(siblings.begin(), siblings.end(), node), siblings.end());
            }
            else {
                roots_.erase(std::remove(roots_.begin(), roots_.end(), node), roots_.end());
            }
            if (selectedNode_ == node) selectedNode_ = nullptr;
            if (hoveredNode_ == node) hoveredNode_ = nullptr;
            BuildVisibleList();
            InvalidateLayout();
            RequestRepaint();
        }

        void Clear() {
            childrenView_.clear(); childrenDirty_ = true;   // 立即清空（GetChildren 纯读化后防悬垂）
            roots_.clear();
            visibleNodes_.clear();
            rowLayout_.clear();
            visibleIndex_.clear();
            visibleIndexDirty_ = true;   // 索引映射持有已释放 TreeNode* 的 key → 必须清空并置脏
            checkAnim_.clear();
            expandAnim_.clear();
            expandAnimationActive_ = false;
            selectedNode_ = nullptr;
            hoveredNode_ = nullptr;
            indicatorInitialized_ = false;
            indicatorDepth_ = -1;
            indicatorMotion_ = IndicatorMotion::Snap;
            indicatorHorizontalElapsed_ = 0.0f;
            indicatorHorizontalProgress_ = 1.0f;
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
                if (expand && lazyLoader_) lazyLoader_(node);
                BuildVisibleList();
                ExpandChanged(node, expand);
                InvalidateLayout();
                RequestRepaint();
            }
        }
        void ToggleNode(std::shared_ptr<TreeNode> node) {
            if (!node) return;
            ExpandNode(node, !node->expanded);
        }
        void ExpandNodeRecursive(std::shared_ptr<TreeNode> node, bool expand) {
            if (!node) return;
            if (node->expanded != expand) node->expanded = expand;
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
            RequestRepaint();
        }
        // 只设“视图级开关”，不改动现有节点（对应旧签名 recursive=false）
        void SetCheckableShallow(bool enable) { checkableMode_ = enable; RequestRepaint(); }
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
            for (auto& c : node->children) EraseCheckAnim(c);   // 先清理勾选动画缓存，避免留下悬垂 TreeNode*
            node->children.clear();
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
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsButtonMode() const { return buttonMode_; }
        void SetButtonSpacing(float spacing) {
            buttonSpacing_ = max(0.0f, spacing);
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
        void SetRootDecorated(bool decorated) { rootDecorated_ = decorated; InvalidateLayout(); RequestRepaint(); }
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
            InvalidateLayout();
            RequestRepaint();
        }
        void SetNodeIcon(std::shared_ptr<TreeNode> node, const std::wstring& icon) { if (node) { node->icon = icon; RequestRepaint(); } }
        // 便捷：按列写/读文本（列槽不存在或为空时自动创建 Label；列数不足自动补齐到 columnCount_）
        void SetNodeText(std::shared_ptr<TreeNode> node, int col, const std::wstring& text) {
            if (!node || col < 0) return;
            if (col >= (int)node->columns.size()) node->columns.resize((size_t)max(columnCount_, col + 1));
            if (!node->columns[col]) { node->columns[col] = std::make_shared<Label>(text); childrenDirty_ = true; }
            else node->columns[col]->SetText(text);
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
            int idx = GetVisibleIndex(node);
            if (idx < 0) return;
            float itemTop = GetRowTop(idx);
            float itemBottom = itemTop + rowHeight_;
            float headerOffset = headerVisible_ ? headerHeight_ : 0;
            float viewportHeight = arrangedRect_.height - headerOffset - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);
            if (itemTop < scrollOffsetY_) {
                targetScrollOffsetY_ = itemTop;
            }
            else if (itemBottom > scrollOffsetY_ + viewportHeight) {
                targetScrollOffsetY_ = itemBottom - viewportHeight;
            }
            targetScrollOffsetY_ = clamp(targetScrollOffsetY_, 0.0f, maxScrollY_);
            RequestRepaint();
        }

        // ---------- 滚动位置（刷新时保留滚动用）----------
        float GetScrollOffsetY() const { return Snap(scrollOffsetY_); }
        void SetScrollOffsetY(float v) { scrollOffsetY_ = targetScrollOffsetY_ = clamp(v, 0.0f, maxScrollY_); RequestRepaint(); }

        // ---------- 表头设置 ----------
        void SetHeaderVisible(bool visible) { headerVisible_ = visible; InvalidateLayout(); RequestRepaint(); }
        bool IsHeaderVisible() const { return headerVisible_; }

        // ---------- 样式设置 ----------
        void SetRowHeight(float height) {
            rowHeight_ = height;
            RebuildRowLayout();
            UpdateScrollInfo();
            UpdateIndicatorTarget();
            InvalidateLayout();
            RequestRepaint();
        }
        void SetIndent(float indent) { indent_ = indent; InvalidateLayout(); RequestRepaint(); }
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

        // Label 化：可见节点的单元格 Label 作为子元素进入 Window 合成/事件/裁剪流程（就地摆到滚动后的位置）
        void RequestAsyncNodeLabels(int first, int last) {
            if (!asyncNodeLabelFetcher_ || first < 0 || last < first || visibleNodes_.empty()) return;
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
                [fetch = asyncNodeLabelFetcher_, first = first, count = count](AsyncCancelToken token, AsyncProgress progress) {
                    return fetch(first, count, token, progress);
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
                    ++nodeLabelVersion_;
                    nodeLabelApplied_.clear();
                    childrenDirty_ = true;
                    lastVisibleCount_ = -1;
                    RequestRepaint();
                },
                [this, alive](std::exception_ptr) {
                    if (!alive->load()) return;
                    asyncNodeLoading_ = false;
                    RequestRepaint();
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
            // 命中缓存：先用便宜字段筛（滚动/行高/缩进/列数/可见数/矩形），列布局用版本号判断，
            //   避免每帧重算列签名（列宽顺序敏感：交换两列宽度总和不变但每列 x 全变 → 用 version 覆盖）
            float sx = Snap(scrollOffsetX_), sy = Snap(scrollOffsetY_);
            if (!childrenDirty_ &&
                sx == lastScrollX_ && sy == lastScrollY_ &&
                rowHeight_ == lastRowHeight_ && columnCount_ == lastColCount_ && indent_ == lastIndent_ &&
                (int)visibleNodes_.size() == lastVisibleCount_ &&
                arrangedRect_.x == lastArrX_ && arrangedRect_.y == lastArrY_ &&
                arrangedRect_.width == lastArrW_ && arrangedRect_.height == lastArrH_ &&
                columnLayoutVersion_ == lastColVersion_)
                return;
            childrenDirty_ = false;
            lastScrollX_ = sx; lastScrollY_ = sy; lastColVersion_ = columnLayoutVersion_;
            lastRowHeight_ = rowHeight_; lastColCount_ = columnCount_; lastIndent_ = indent_;
            lastVisibleCount_ = (int)visibleNodes_.size();
            lastArrX_ = arrangedRect_.x; lastArrY_ = arrangedRect_.y;
            lastArrW_ = arrangedRect_.width; lastArrH_ = arrangedRect_.height;
            childrenView_.clear();
            if (visibleNodes_.empty() || columnCount_ <= 0 || rowHeight_ <= 0.0f) return;
            float headerOffset = headerVisible_ ? headerHeight_ : 0.0f;
            float viewportWidth = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0);
            float viewportHeight = arrangedRect_.height - (showHorizontalScrollBar_ ? scrollBarWidth_ : 0);
            Rect contentClip(arrangedRect_.x, arrangedRect_.y + headerOffset, viewportWidth, viewportHeight - headerOffset);
            int firstVisible = FindFirstRowAtOrAfter(sy);
            int lastVisible = FindLastRowAtOrBefore(sy + viewportHeight - headerOffset);
            if (firstVisible < 0) firstVisible = 0;
            if (lastVisible > (int)visibleNodes_.size() - 1) lastVisible = (int)visibleNodes_.size() - 1;
            RequestAsyncNodeLabels(firstVisible, lastVisible);
            float colX = arrangedRect_.x - sx;
            for (int c = 0; c < columnCount_; ++c) {
                float colWidth = GetEffectiveColumnWidth(c);
                if (colWidth <= 0.0f) { colX += colWidth; continue; }
                bool colVisible = (colX + colWidth >= arrangedRect_.x) && (colX <= arrangedRect_.x + viewportWidth);
                if (colVisible) {
                    for (int i = firstVisible; i <= lastVisible; ++i) {
                        auto node = visibleNodes_[i];
                        if (!node || c >= (int)node->columns.size()) continue;
                        auto lb = node->columns[c];
                        if (!lb) continue;
                        if (asyncNodeLabelFetcher_) {
                            if (nodeLabelApplied_[lb.get()] != nodeLabelVersion_) {
                                PrepareNodeCellLabel(lb, node);
                                auto ait = asyncNodeLabelCache_.find(i);
                                ViewLabelData empty;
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
                        const RowPlacement& placement = rowLayout_[(size_t)i];
                        float itemY = arrangedRect_.y + headerOffset + placement.top - sy;
                        float rowClipTop = max(contentClip.y,
                            arrangedRect_.y + headerOffset + placement.clipTop - sy);
                        float rowClipBottom = min(contentClip.y + contentClip.height,
                            arrangedRect_.y + headerOffset + placement.clipBottom - sy);
                        if (rowClipBottom <= rowClipTop + 0.01f) continue;
                        // 第一列文字左起点必须与 Draw 里 xCursor 完全一致：缩进 + 指示条 + 勾选框 + 图标
                        float textLeft = colX + 8.0f;
                        if (c == 0) {
                            textLeft = GetFirstColDecor(node, colX + colWidth).textLeft;   // 与 Draw 一致（含装饰隐藏）
                            // 深缩进/窄列时文字起点会落到列右边界外 → 压回列内，保证至少 20px 显示（配合省略号，不整条消失）
                            float maxTextLeft = (colX + colWidth - 8.0f) - 20.0f;
                            if (textLeft > maxTextLeft) textLeft = maxTextLeft;
                            if (textLeft < colX + 2.0f) textLeft = colX + 2.0f;
                        }
                        float availW = (colX + colWidth - 8.0f) - textLeft;
                        if (availW < 20.0f) availW = 20.0f;
                        lb->Measure(Size(availW, rowHeight_));
                        lb->Arrange(Rect(textLeft, itemY - max(3.0f, lb->GetBleed()), availW, rowHeight_ + max(3.0f, lb->GetBleed()) * 2.0f));
                        // 同时裁到视口与祖先展开揭示区：展开时逐行揭示，收起时不会先跳出来。
                        lb->SetClipRect(Rect(contentClip.x, rowClipTop, contentClip.width,
                            max(0.0f, rowClipBottom - rowClipTop)));
                        childrenView_.push_back(lb.get());
                    }
                }
                colX += colWidth;
            }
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

                const RowPlacement& placement = rowLayout_[(size_t)i];
                float itemY = arrangedRect_.y + headerOffset + placement.top - Snap(scrollOffsetY_);
                float visibleTop = max(itemY,
                    arrangedRect_.y + headerOffset + placement.clipTop - Snap(scrollOffsetY_));
                float visibleBottom = min(itemY + rowHeight_,
                    arrangedRect_.y + headerOffset + placement.clipBottom - Snap(scrollOffsetY_));
                if (visibleBottom <= visibleTop + 0.01f) continue;
                rt->PushAxisAlignedClip(D2D1::RectF(arrangedRect_.x, visibleTop,
                    arrangedRect_.x + viewportWidth, visibleBottom), D2D1_ANTIALIAS_MODE_ALIASED);
                D2D1_RECT_F rowRect = D2D1::RectF(arrangedRect_.x, itemY,
                    arrangedRect_.x + viewportWidth, itemY + rowHeight_);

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

                    D2D1_RECT_F cellRect = D2D1::RectF(cellX, itemY, cellX + colWidth, itemY + rowHeight_);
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
                        const RowPlacement& placement = rowLayout_[(size_t)i];
                        if (placement.clipBottom + 0.01f < placement.top + rowHeight_) continue;
                        float ly = arrangedRect_.y + headerOffset + placement.top + rowHeight_ - Snap(scrollOffsetY_);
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
                const float h = rowHeight_ * indicatorHeightRatio_;
                const float top = arrangedRect_.y + headerOffset + indicatorY_ - Snap(scrollOffsetY_)
                    + (rowHeight_ - h) * 0.5f;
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
                if (hoveredNode_ != prevNode || isVerticalHovered_ != prevVH || isHorizontalHovered_ != prevHH) RequestRepaint();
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
                if (hoveredNode_ != prevNode || isVerticalHovered_ != prevVH || isHorizontalHovered_ != prevHH) RequestRepaint();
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
            if (hoveredNode_ != prevNode || isVerticalHovered_ != prevVH || isHorizontalHovered_ != prevHH) RequestRepaint();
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
                    isDraggingVertical_ = true;
                    dragStartMouseY_ = y;
                    dragStartScrollY_ = scrollOffsetY_;
                    return;
                }
                else {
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
            if (nodeAt) {
                // 命中区与 Draw 的箭头可见条件一致：根节点在 rootDecorated_=false 时不显示箭头，也不响应点击
                if (HasChildren(nodeAt) && (nodeAt->depth > 0 || rootDecorated_)) {
                    float indentX = GetNodeTextStartX(nodeAt);
                    if (x >= indentX - kNodeBaseIndent && x <= indentX) { ToggleNode(nodeAt); return; }
                }
                if (nodeAt->checkable) {
                    float indentX = GetNodeTextStartX(nodeAt);
                    float cbX = indentX + 2.0f + indicatorWidth_ + 4.0f;
                    float cy = arrangedRect_.y + headerOffset + GetRowTop(idx) - Snap(scrollOffsetY_) + rowHeight_ / 2.0f;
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
                if (isDouble) ItemDoubleClicked(nodeAt);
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
            hoveredNode_ = nullptr;
            isVerticalHovered_ = false;
            isHorizontalHovered_ = false;
            SetToolTip(std::wstring());
            SetCursor(LoadCursor(nullptr, IDC_ARROW));
            MouseLeave.Fire();
            RequestRepaint();
        }

        bool OnMouseWheel(float deltaX, float deltaY) override {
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
                    RequestRepaint();
                }
            }
            else {
                if (verticalScrollHoverProgress_ > 0.0f) {
                    verticalScrollHoverProgress_ -= hoverAnimationSpeed_ * deltaTime;
                    if (verticalScrollHoverProgress_ < 0.0f) verticalScrollHoverProgress_ = 0.0f;
                    RequestRepaint();
                }
            }
            if (isHorizontalHovered_ || isDraggingHorizontal_) {
                if (horizontalScrollHoverProgress_ < 1.0f) {
                    horizontalScrollHoverProgress_ += hoverAnimationSpeed_ * deltaTime;
                    if (horizontalScrollHoverProgress_ > 1.0f) horizontalScrollHoverProgress_ = 1.0f;
                    RequestRepaint();
                }
            }
            else {
                if (horizontalScrollHoverProgress_ > 0.0f) {
                    horizontalScrollHoverProgress_ -= hoverAnimationSpeed_ * deltaTime;
                    if (horizontalScrollHoverProgress_ < 0.0f) horizontalScrollHoverProgress_ = 0.0f;
                    RequestRepaint();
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
        }

        bool HasActiveAnimation() const override {
            return fabs(targetScrollOffsetX_ - scrollOffsetX_) > 0.1f ||
                fabs(targetScrollOffsetY_ - scrollOffsetY_) > 0.1f ||
                fabs(indicatorY_ - targetIndicatorY_) > 0.01f ||
                fabs(indicatorX_ - targetIndicatorX_) > 0.01f ||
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
            {   // 单元格文本是 TreeNode::columns 里的真实 Label，不在 GetChildren() 里 → 递归释放
                std::function<void(const std::shared_ptr<TreeNode>&)> rel = [&](const std::shared_ptr<TreeNode>& nd) {
                    if (!nd) return;
                    for (auto& c : nd->columns) if (c) c->ReleaseDeviceResources();
                    for (auto& ch : nd->children) rel(ch);
                };
                for (auto& r : roots_) rel(r);
            }
            UIElement::ReleaseDeviceResources();
        }

    private:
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
            if (!NodeChildrenParticipate(node)) return rowHeight_;
            float children = 0.0f;
            for (const auto& child : node->children) children += AnimatedSubtreeHeight(child);
            return rowHeight_ + children * ExpandVisualProgress(node.get());
        }
        void EraseExpandAnim(const std::shared_ptr<TreeNode>& node) {
            if (!node) return;
            expandAnim_.erase(node.get());
            for (const auto& child : node->children) EraseExpandAnim(child);
        }
        void RebuildRowLayout() {
            rowLayout_.clear();
            if (visibleNodes_.empty()) {
                expandAnimationActive_ = !expandAnim_.empty();
                return;
            }
            if (filter_) {
                rowLayout_.reserve(visibleNodes_.size());
                for (int i = 0; i < (int)visibleNodes_.size(); ++i)
                    rowLayout_.push_back(RowPlacement{ visibleNodes_[i], i * rowHeight_, -FLT_MAX, FLT_MAX });
                expandAnimationActive_ = false;
                return;
            }
            rowLayout_.reserve(visibleNodes_.size());
            std::function<void(const std::shared_ptr<TreeNode>&, float, float, float)> place =
                [&](const std::shared_ptr<TreeNode>& node, float top, float clipTop, float clipBottom) {
                    if (!node) return;
                    rowLayout_.push_back(RowPlacement{ node, top, clipTop, clipBottom });
                    if (!NodeChildrenParticipate(node)) return;
                    const float progress = ExpandVisualProgress(node.get());
                    float childrenHeight = 0.0f;
                    for (const auto& child : node->children) childrenHeight += AnimatedSubtreeHeight(child);
                    const float childStart = top + rowHeight_;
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
        }
        float GetRowTop(int index) const {
            if (index >= 0 && index < (int)rowLayout_.size()) return rowLayout_[index].top;
            return index >= 0 ? index * rowHeight_ : 0.0f;
        }
        int FindRowAtContentY(float contentY) const {
            if (rowLayout_.empty()) return -1;
            int low = 0, high = (int)rowLayout_.size();
            while (low < high) {
                const int mid = low + (high - low) / 2;
                if (rowLayout_[(size_t)mid].top <= contentY) low = mid + 1;
                else high = mid;
            }
            for (int index = low - 1; index >= 0; --index) {
                const RowPlacement& row = rowLayout_[(size_t)index];
                if (contentY >= row.top + rowHeight_) break;
                if (contentY < row.top) continue;
                if (contentY < row.clipTop || contentY >= row.clipBottom) continue;
                return index;
            }
            return -1;
        }
        int FindFirstRowAtOrAfter(float contentY) const {
            int low = 0, high = (int)rowLayout_.size();
            while (low < high) {
                const int mid = low + (high - low) / 2;
                if (rowLayout_[(size_t)mid].top + rowHeight_ <= contentY) low = mid + 1;
                else high = mid;
            }
            return low;
        }
        int FindLastRowAtOrBefore(float contentY) const {
            int low = 0, high = (int)rowLayout_.size();
            while (low < high) {
                const int mid = low + (high - low) / 2;
                if (rowLayout_[(size_t)mid].top < contentY) low = mid + 1;
                else high = mid;
            }
            return low - 1;
        }
        float AnimatedContentHeight() const {
            if (rowLayout_.empty()) return visibleNodes_.size() * rowHeight_;
            if (filter_) return visibleNodes_.size() * rowHeight_;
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
                float top = GetRowTop(i), bottom = top + rowHeight_;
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
            if (lazyLoader_) return true;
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
            float w = columnWidths_[col];
            // 默认列宽只有 40：不补宽的话，单列树的中文标签会被整体省略成 "..."。
            if (stretchLastColumn_ && col == (int)columnWidths_.size() - 1 && arrangedRect_.width > 0.0f) {
                float total = 0.0f;
                for (float cw : columnWidths_) total += cw;
                const float avail = arrangedRect_.width - (showVerticalScrollBar_ ? scrollBarWidth_ : 0.0f);
                if (avail > total) w += avail - total;
            }
            return w;
        }

        void UpdateScrollInfo() {
            float headerOffset = headerVisible_ ? headerHeight_ : 0;
            float availWidth = arrangedRect_.width;
            float availHeight = arrangedRect_.height - headerOffset;

            float totalWidth = 0;
            for (float w : columnWidths_) totalWidth += w;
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

            showVerticalScrollBar_ = needV;
            showHorizontalScrollBar_ = needH;

            scrollViewport_.x.SetMetrics(viewportWidth, totalWidth);
            scrollViewport_.y.SetMetrics(viewportHeight, contentHeight);
        }

        void EnsureVisible(std::shared_ptr<TreeNode> node) {
            int idx = GetVisibleIndex(node);
            if (idx < 0) return;
            float itemTop = GetRowTop(idx);
            float itemBottom = itemTop + rowHeight_;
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

        void UpdateIndicatorTarget() {
            if (!selectedNode_) {
                indicatorInitialized_ = false;
                indicatorDepth_ = -1;
                indicatorMotion_ = IndicatorMotion::Snap;
                indicatorHorizontalElapsed_ = 0.0f;
                indicatorHorizontalProgress_ = 1.0f;
                return;
            }
            int idx = GetVisibleIndex(selectedNode_);
            if (idx < 0) return;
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

        void HandleVerticalScrollDrag(float mouseY) {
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
        std::unordered_map<TreeNode*, ExpandAnimEntry> expandAnim_;
        float expandAnimationDuration_ = DefaultExpandAnimationDuration;
        bool expandAnimationActive_ = false;
        NodeLabelProvider nodeLabelProvider_;
        Label::RichTextClip richClip_ = Label::RichTextClip::Clip;
        std::function<void(std::shared_ptr<TreeNode>)> lazyLoader_;
        AsyncCellFetcher asyncNodeLabelFetcher_;
        std::unordered_map<int, std::vector<ViewLabelData>> asyncNodeLabelCache_;
        viewcore::FetchFlow<AsyncCellBatch> asyncNodeLabelFlow_;
        std::shared_ptr<std::atomic<bool>> asyncNodeAlive_ = std::make_shared<std::atomic<bool>>(true);
        bool asyncNodeLoading_ = false;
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
        bool headerVisible_;
        int columnCount_;
        std::vector<float> columnWidths_;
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
            Connect(CellDoubleClicked, [this](int row, int col) { BeginEdit(row, col); });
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
        void InstallSource(std::shared_ptr<ViewDataSource> source) {
            source_ = std::move(source);
            order_.clear();
            history_ = {};
            editors_.clear();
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
            const int column = order_[from];
            order_.erase(order_.begin() + from);
            order_.insert(order_.begin() + to, column);
            InstallHeaders();
            RefreshCells();
        }

        void SetEditor(int sourceColumn, GridEditor kind,
                       std::vector<std::wstring> choices = {}) {
            editors_[sourceColumn] = { kind, std::move(choices) };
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
            const int sourceCol = SourceColumn(column);
            if (!source_ || !source_->write || row < 0 || row >= source_->rows || sourceCol < 0)
                return false;
            const std::wstring initial = source_->Text(row, sourceCol);
            const Editor editor = editors_[sourceCol];
            auto panel = std::make_shared<ColumnBox>();
            panel->SetSpacing(8.0f);
            panel->SetWidth(228.0f);
            panel->AddChild(std::make_shared<Label>(GetHeaderLabel(column)));
            std::function<std::wstring()> read;
            if (editor.kind == GridEditor::Number) {
                auto box = std::make_shared<NumberBox>();
                box->SetRange(-1e12, 1e12);
                box->SetDecimals(4);
                box->SetValue(wcstod(initial.c_str(), nullptr));
                panel->AddChild(box);
                read = [box] { return std::to_wstring(box->GetValue()); };
            }
            else if (editor.kind == GridEditor::Boolean) {
                auto box = std::make_shared<CheckBox>();
                box->SetChecked(initial == L"true" || initial == L"1");
                panel->AddChild(box);
                read = [box] { return std::wstring(box->IsChecked() ? L"true" : L"false"); };
            }
            else if (editor.kind == GridEditor::Choice) {
                auto box = std::make_shared<ComboBox>();
                box->SetItems(editor.choices);
                auto it = std::find(editor.choices.begin(), editor.choices.end(), initial);
                if (it != editor.choices.end())
                    box->SetSelectedIndex((int)(it - editor.choices.begin()));
                panel->AddChild(box);
                read = [box] { return box->GetSelectedText(); };
            }
            else {
                auto box = std::make_shared<TextBox>();
                box->SetText(initial);
                panel->AddChild(box);
                read = [box] { return box->GetText(); };
            }
            auto popup = std::make_shared<Flyout>();
            auto apply = std::make_shared<Button>(L"应用");
            Connect(apply->Clicked, [this, row, column, read, weak = std::weak_ptr<Flyout>(popup)] {
                if (EditCell(row, column, read()))
                    if (auto flyout = weak.lock()) flyout->Hide();
            });
            panel->AddChild(apply);
            popup->SetContent(panel);
            popup->SetTrigger(FlyoutTrigger::Manual);
            SetFlyout(popup);
            return popup->Show();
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
            if (key == VK_F2 && BeginEdit(GetCurrentRow(), GetCurrentColumn())) return;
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
