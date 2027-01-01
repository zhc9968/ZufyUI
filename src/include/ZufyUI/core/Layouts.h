#pragma once
#include "ZufyUI/core/UIElement.h"

namespace ZufyUI {

    // ---------- 布局通用对齐 ----------
    enum class LayoutAlignment { Start, Center, End, Stretch };
    enum class Justify { Start, Center, End, SpaceBetween, SpaceAround };

    // ---------- 布局基类 ----------
    class Layout : public UIElement {
    public:
        bool HoverPaintRequiresProvider() const override { return true; }
        virtual ~Layout() = default;
        // 布局容器默认不使用缓存
        bool UseCache() const override { return false; }
    };

    // ---------- 垂直布局容器 ----------
    class ColumnBox : public Layout {
    public:
        ColumnBox() : spacing_(0) {}
        ~ColumnBox() override {
            for (auto& child : children_)
                if (child && child->GetParent() == this) child->SetParent(nullptr);
        }
        void AddChild(std::shared_ptr<UIElement> child) {
            if (!CanAdoptChild(child.get())) return;
            children_.push_back(child);
            child->SetParent(this);
            InvalidateLayout();
        }
        void ClearChildren() {
            for (auto& c : children_) if (c) c->SetParent(nullptr);
            children_.clear();
            childrenView_.clear();   // 立即清视图缓冲：否则在下次 RefreshChildren() 前 GetChildren() 会返回已释放的裸指针
            InvalidateLayout();
        }

        void RemoveChild(const std::shared_ptr<UIElement>& child) {
            auto it = std::find(children_.begin(), children_.end(), child);
            if (it == children_.end()) return;
            if (*it) (*it)->SetParent(nullptr);
            children_.erase(it);
            childrenView_.clear();
            InvalidateLayout();
        }
        void RemoveChildAt(int index) {
            if (index < 0 || index >= (int)children_.size()) return;
            auto child = children_[(size_t)index];
            if (child) child->SetParent(nullptr);
            children_.erase(children_.begin() + index);
            childrenView_.clear();
            InvalidateLayout();
        }
        void InsertChild(int index, std::shared_ptr<UIElement> child) {
            if (!CanAdoptChild(child.get())) return;
            index = max(0, min(index, (int)children_.size()));
            children_.insert(children_.begin() + index, child);
            child->SetParent(this);
            childrenView_.clear();
            InvalidateLayout();
        }
        void SetSpacing(float spacing) { spacing_ = spacing; InvalidateLayout(); }
        float GetSpacing() const { return spacing_; }
        void SetJustify(Justify j) { justify_ = j; InvalidateLayout(); }
        Justify GetJustify() const { return justify_; }
        void SetCrossAlign(LayoutAlignment a) { crossAlign_ = a; InvalidateLayout(); }
        LayoutAlignment GetCrossAlign() const { return crossAlign_; }

        float GetDefaultHorizontalStretchWeight() const override { return 1.0f; }
        float GetDefaultVerticalStretchWeight() const override { return 0.0f; }

        Size MeasureOverride(const Size& availableSize) override {
            struct Item { UIElement* c; Thickness m; bool flex; float weight; float crossW; };
            std::vector<Item> items;
            items.reserve(children_.size());
            float fixedHeight = 0.0f;
            float totalWeight = 0.0f;
            float maxWidth = 0.0f;
            int count = 0;
            for (auto& child : children_) {
                if (!child->IsVisible() || !child->ParticipatesInLayout()) continue;
                Thickness m = child->GetMargin();
                const float parentW = width_ > 0.0f ? width_ : availableSize.width;
                float availW = parentW - m.left - m.right;
                // 易错：没有显式宽度(width_<=0)的子元素按**可用宽**测量/摆放 → 会被“隐式拉满”。
                //   想按内容收窄：放进 Row，或显式 SetWidth；想拉满：可继续依赖此行为或显式 SetFillWidth(true)。
                float childW = child->GetWidth() > 0 ? child->GetWidth() : availW;
                if (child->GetFillWidth() || child->GetHorizontalStretchWeightRaw() > 0.0f) childW = availW;   // 交叉轴也认拉伸权值
                childW = clamp(childW, child->GetMinWidth(), child->GetMaxWidth());
                const bool flex = child->GetFillHeight() || child->GetVerticalStretchWeightRaw() > 0.0f;
                const float weight = flex ? max(child->GetVerticalStretchWeightRaw(), 1.0f) : 0.0f;
                items.push_back({ child.get(), m, flex, weight, childW });
                if (flex) totalWeight += weight;
                else {
                    Size childSize = child->Measure(Size(childW, FLT_MAX));
                    fixedHeight += childSize.height + m.top + m.bottom;
                    maxWidth = max(maxWidth, childSize.width + m.left + m.right);
                }
                ++count;
            }
            if (count > 1) fixedHeight += spacing_ * (count - 1);
            // 有限高度下，FillHeight/纵向拉伸子元素要拿“剩余高度”测量；传 FLT_MAX 会让 PageHost 等容器
            // 先按最小宽度/高度量内容，之后只被拉大却不重测，最终出现整页空白或巨行距。
            const float remaining = (availableSize.height != FLT_MAX && totalWeight > 0.0f)
                ? max(0.0f, availableSize.height - fixedHeight) : FLT_MAX;
            float totalHeight = fixedHeight;
            for (auto& it : items) {
                if (!it.flex) continue;
                float childH = FLT_MAX;
                if (remaining != FLT_MAX)
                    childH = clamp(remaining * (it.weight / totalWeight), it.c->GetMinHeight(), it.c->GetMaxHeight());
                Size childSize = it.c->Measure(Size(it.crossW, childH));
                totalHeight += childSize.height + it.m.top + it.m.bottom;
                maxWidth = max(maxWidth, childSize.width + it.m.left + it.m.right);
            }
            return Size(width_ > 0 ? width_ : maxWidth, height_ > 0 ? height_ : totalHeight);
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            // 主轴：先量 base 高度；交叉轴：默认拉伸，显式非 Stretch 时按 desired/显式宽。
            struct It { UIElement* c; float base, weight, mt, mb, ml, xoff, w; };
            std::vector<It> its; its.reserve(children_.size());
            float totalBase = 0.0f;
            for (auto& child : children_) {
                if (!child->IsVisible() || !child->ParticipatesInLayout()) continue;
                Thickness m = child->GetMargin();
                float availW = finalRect.width - m.left - m.right;
                float childW = child->GetWidth() > 0 ? child->GetWidth() : availW;
                const bool stretchCross = child->GetFillWidth() || child->GetHorizontalStretchWeightRaw() > 0.0f
                    || crossAlign_ == LayoutAlignment::Stretch;
                if (stretchCross) childW = availW;
                else if (child->GetWidth() <= 0.0f) childW = child->GetDesiredSize().width;
                childW = clamp(childW, child->GetMinWidth(), child->GetMaxWidth());
                float xoff = 0.0f;
                if (crossAlign_ == LayoutAlignment::Center) xoff = max(0.0f, (availW - childW) * 0.5f);
                else if (crossAlign_ == LayoutAlignment::End) xoff = max(0.0f, availW - childW);
                float raw = child->GetVerticalStretchWeightRaw();
                // FillHeight/weight children already measured at their allocated height. Using
                // GetHeight() here would re-apply the control's default height (e.g. ListView 200)
                // and let a shrunken dialog push the list over its sibling labels.
                float weight = (child->GetFillHeight() || raw > 0.0f) ? (raw > 0.0f ? raw : 1.0f) : 0.0f;
                float base = (weight > 0.0f)
                    ? child->GetDesiredSize().height
                    : (child->GetHeight() > 0.0f ? child->GetHeight() : child->MeasureHeightForWidth(childW));
                base = clamp(base, child->GetMinHeight(), child->GetMaxHeight());   // 先夹到 min/max；剩余空间再按权重分配 minHeight+设置高度的元素不会抢走整行
                its.push_back({ child.get(), base, weight, m.top, m.bottom, m.left, xoff, childW });
                totalBase += m.top + base + m.bottom;
            }
            if (!its.empty()) totalBase += spacing_ * ((float)its.size() - 1.0f);
            float leftover = finalRect.height - totalBase;
            float totalWeight = 0.0f;
            for (auto& it : its) totalWeight += it.weight;
            // 主轴 justify：只有没有任何 flex 子元素时才把 leftover 当作外部空白分配。
            float start = finalRect.y;
            float extraGap = 0.0f;
            if (leftover > 0.0f && totalWeight <= 0.0f) {
                const int n = (int)its.size();
                switch (justify_) {
                case Justify::Center: start += leftover * 0.5f; break;
                case Justify::End: start += leftover; break;
                case Justify::SpaceBetween: if (n > 1) extraGap = leftover / (float)(n - 1); break;
                case Justify::SpaceAround: extraGap = leftover / (float)max(1, n); start += extraGap * 0.5f; break;
                default: break;
                }
            }
            // 桌面 UI 不“缩小”内容：空间不足即溢出（由外层 ScrollViewer 滚动）；这里只把多余空间分给拉伸子元素
            float y = start;
            for (size_t i = 0; i < its.size(); ++i) {
                auto& it = its[i];
                float h = it.base;
                if (leftover > 0.0f && totalWeight > 0.0f) h += leftover * (it.weight / totalWeight);
                h = clamp(h, it.c->GetMinHeight(), it.c->GetMaxHeight());
                it.c->Arrange(Rect(finalRect.x + it.ml + it.xoff, y + it.mt, it.w, h));
                y += it.mt + h + it.mb;
                if (i + 1 < its.size()) y += spacing_ + extraGap;
            }
        }

        void Draw(ID2D1RenderTarget* rt) override {
            // 布局容器自身无视觉内容，不绘制子元素（由 Window 合成）
        }

        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            for (auto& child : children_) childrenView_.push_back(child.get());
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }

        void AttachWindowRecursive(Window* w) override {
            windowId_.store(WindowIdOf(w));
            for (auto& child : children_) child->AttachWindowRecursive(w);
        }

        UIElement* HitTest(float x, float y) override {
            for (auto it = children_.rbegin(); it != children_.rend(); ++it) {
                if (UIElement* hit = (*it)->HitTest(x, y)) return hit;
            }
            return UIElement::HitTest(x, y);
        }

        void UpdateAnimation(float deltaTime) override {
            for (auto& child : children_) child->TickAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            for (const auto& child : children_) {
                if (child->IsAnimationTickEligible() && child->HasActiveAnimation()) return true;
            }
            return false;
        }

        void ReleaseDeviceResources() override {
            UIElement::ReleaseDeviceResources();
            for (auto& child : children_) child->ReleaseDeviceResources();
        }

    private:
        std::vector<std::shared_ptr<UIElement>> children_;
        float spacing_ = 0.0f;
        Justify justify_ = Justify::Start;
        LayoutAlignment crossAlign_ = LayoutAlignment::Stretch;
    };

    // ---------- 水平布局容器 ----------
    class RowBox : public Layout {
    public:
        inline static bool DefaultFitToAvailable = false;
        RowBox() : spacing_(0), fitToAvailable_(DefaultFitToAvailable) {}
        ~RowBox() override {
            for (auto& child : children_)
                if (child && child->GetParent() == this) child->SetParent(nullptr);
        }
        void SetFitToAvailable(bool fit) { fitToAvailable_ = fit; InvalidateLayout(); }
        bool IsFitToAvailable() const { return fitToAvailable_; }
        static void SetDefaultFitToAvailable(bool fit) { DefaultFitToAvailable = fit; }
        void AddChild(std::shared_ptr<UIElement> child) {
            if (!CanAdoptChild(child.get())) return;
            children_.push_back(child);
            child->SetParent(this);
            InvalidateLayout();
        }
        void ClearChildren() {
            for (auto& c : children_) if (c) c->SetParent(nullptr);
            children_.clear();
            childrenView_.clear();   // 立即清视图缓冲（同 ColumnBox）
            InvalidateLayout();
        }

        void RemoveChild(const std::shared_ptr<UIElement>& child) {
            auto it = std::find(children_.begin(), children_.end(), child);
            if (it == children_.end()) return;
            if (*it) (*it)->SetParent(nullptr);
            children_.erase(it);
            childrenView_.clear();
            InvalidateLayout();
        }
        void RemoveChildAt(int index) {
            if (index < 0 || index >= (int)children_.size()) return;
            auto child = children_[(size_t)index];
            if (child) child->SetParent(nullptr);
            children_.erase(children_.begin() + index);
            childrenView_.clear();
            InvalidateLayout();
        }
        void InsertChild(int index, std::shared_ptr<UIElement> child) {
            if (!CanAdoptChild(child.get())) return;
            index = max(0, min(index, (int)children_.size()));
            children_.insert(children_.begin() + index, child);
            child->SetParent(this);
            childrenView_.clear();
            InvalidateLayout();
        }
        void SetSpacing(float spacing) { spacing_ = spacing; InvalidateLayout(); }
        float GetSpacing() const { return spacing_; }
        void SetJustify(Justify j) { justify_ = j; InvalidateLayout(); }
        Justify GetJustify() const { return justify_; }
        void SetCrossAlign(LayoutAlignment a) { crossAlign_ = a; InvalidateLayout(); }
        LayoutAlignment GetCrossAlign() const { return crossAlign_; }

        float GetDefaultHorizontalStretchWeight() const override { return 0.0f; }
        float GetDefaultVerticalStretchWeight() const override { return 1.0f; }

        Size MeasureOverride(const Size& availableSize) override {
            struct Item { UIElement* c; Thickness m; bool flex; float weight; float crossH; };
            std::vector<Item> items;
            items.reserve(children_.size());
            float fixedWidth = 0.0f;
            float totalWeight = 0.0f;
            float maxHeight = 0.0f;
            int count = 0;
            for (auto& child : children_) {
                if (!child->IsVisible() || !child->ParticipatesInLayout()) continue;
                Thickness m = child->GetMargin();
                const float parentH = height_ > 0.0f ? height_ : availableSize.height;
                float availH = parentH - m.top - m.bottom;
                float childH = child->GetHeight() > 0 ? child->GetHeight() : availH;
                if (child->GetFillHeight() || child->GetVerticalStretchWeightRaw() > 0.0f) childH = availH;   // 交叉轴也认拉伸权值
                childH = clamp(childH, child->GetMinHeight(), child->GetMaxHeight());
                const bool flex = child->GetFillWidth() || child->GetHorizontalStretchWeightRaw() > 0.0f;
                const float weight = flex ? max(child->GetHorizontalStretchWeightRaw(), 1.0f) : 0.0f;
                items.push_back({ child.get(), m, flex, weight, childH });
                if (flex) totalWeight += weight;
                else {
                    Size childSize = child->Measure(Size(FLT_MAX, childH));
                    fixedWidth += childSize.width + m.left + m.right;
                    maxHeight = max(maxHeight, childSize.height + m.top + m.bottom);
                }
                ++count;
            }
            if (count > 1) fixedWidth += spacing_ * (count - 1);
            // 有限宽度下，FillWidth/横向拉伸子元素要拿“剩余宽度”测量；否则 PageHost 会先按最小宽度量页面，
            // 再由外层拉大但不重测，页面里的 Wrap 文本会按极窄宽度折行，表现为整页巨大行距/空白。
            const float remaining = (availableSize.width != FLT_MAX && totalWeight > 0.0f)
                ? max(0.0f, availableSize.width - fixedWidth) : FLT_MAX;
            float totalWidth = fixedWidth;
            for (auto& it : items) {
                if (!it.flex) continue;
                float childW = FLT_MAX;
                if (remaining != FLT_MAX)
                    childW = clamp(remaining * (it.weight / totalWeight), it.c->GetMinWidth(), it.c->GetMaxWidth());
                Size childSize = it.c->Measure(Size(childW, it.crossH));
                totalWidth += childSize.width + it.m.left + it.m.right;
                maxHeight = max(maxHeight, childSize.height + it.m.top + it.m.bottom);
            }
            float resultWidth = totalWidth;
            if (fitToAvailable_ && availableSize.width != FLT_MAX)
                resultWidth = min(resultWidth, max(0.0f, availableSize.width));
            return Size(width_ > 0 ? width_ : resultWidth, height_ > 0 ? height_ : maxHeight);
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            // 主轴：先量 base 宽度；交叉轴：默认拉伸，显式非 Stretch 时按 desired/显式高。
            struct It { UIElement* c; float base, weight, ml, mr, mt, yoff, h; };
            std::vector<It> its; its.reserve(children_.size());
            float totalBase = 0.0f;
            for (auto& child : children_) {
                if (!child->IsVisible() || !child->ParticipatesInLayout()) continue;
                Thickness m = child->GetMargin();
                float availH = finalRect.height - m.top - m.bottom;
                float childH = child->GetHeight() > 0 ? child->GetHeight() : availH;
                const bool stretchCross = child->GetFillHeight() || child->GetVerticalStretchWeightRaw() > 0.0f
                    || crossAlign_ == LayoutAlignment::Stretch;
                if (stretchCross) childH = availH;
                else if (child->GetHeight() <= 0.0f) childH = child->GetDesiredSize().height;
                childH = clamp(childH, child->GetMinHeight(), child->GetMaxHeight());
                float yoff = 0.0f;
                if (crossAlign_ == LayoutAlignment::Center) yoff = max(0.0f, (availH - childH) * 0.5f);
                else if (crossAlign_ == LayoutAlignment::End) yoff = max(0.0f, availH - childH);
                float base = child->GetWidth() > 0 ? child->GetWidth() : child->GetDesiredSize().width;
                base = clamp(base, child->GetMinWidth(), child->GetMaxWidth());   // 先夹到 min/max 再算 leftover（否则 minWidth+拉伸子元素会溢出）
                float raw = child->GetHorizontalStretchWeightRaw();
                float weight = (child->GetFillWidth() || raw > 0.0f) ? (raw > 0.0f ? raw : 1.0f) : 0.0f;
                its.push_back({ child.get(), base, weight, m.left, m.right, m.top, yoff, childH });
                totalBase += m.left + base + m.right;
            }
            if (!its.empty()) totalBase += spacing_ * ((float)its.size() - 1.0f);
            if (fitToAvailable_ && totalBase > finalRect.width && !its.empty()) {
                float reserved = spacing_ * ((float)its.size() - 1.0f);
                float natural = 0.0f;
                for (auto& it : its) {
                    reserved += it.ml + it.mr;
                    natural += it.base;
                }
                const float budget = max(0.0f, finalRect.width - reserved);
                const float scale = natural > 0.0f ? min(1.0f, budget / natural) : 0.0f;
                totalBase = reserved;
                for (auto& it : its) {
                    it.base = max(it.c->GetMinWidth(), it.base * scale);
                    totalBase += it.base;
                }
            }
            float leftover = finalRect.width - totalBase;
            float totalWeight = 0.0f;
            for (auto& it : its) totalWeight += it.weight;
            float start = finalRect.x;
            float extraGap = 0.0f;
            if (leftover > 0.0f && totalWeight <= 0.0f) {
                const int n = (int)its.size();
                switch (justify_) {
                case Justify::Center: start += leftover * 0.5f; break;
                case Justify::End: start += leftover; break;
                case Justify::SpaceBetween: if (n > 1) extraGap = leftover / (float)(n - 1); break;
                case Justify::SpaceAround: extraGap = leftover / (float)max(1, n); start += extraGap * 0.5f; break;
                default: break;
                }
            }
            // 桌面 UI 不“缩小”内容：空间不足即溢出（由外层 ScrollViewer 滚动）
            float x = start;
            for (size_t i = 0; i < its.size(); ++i) {
                auto& it = its[i];
                float w = it.base;
                if (leftover > 0.0f && totalWeight > 0.0f) w += leftover * (it.weight / totalWeight);
                w = clamp(w, it.c->GetMinWidth(), it.c->GetMaxWidth());
                it.c->Arrange(Rect(x + it.ml, finalRect.y + it.mt + it.yoff, w, it.h));
                x += it.ml + w + it.mr;
                if (i + 1 < its.size()) x += spacing_ + extraGap;
            }
        }

        void Draw(ID2D1RenderTarget* rt) override {
            // 无自身视觉内容
        }

        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            for (auto& child : children_) childrenView_.push_back(child.get());
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }

        void AttachWindowRecursive(Window* w) override {
            windowId_.store(WindowIdOf(w));
            for (auto& child : children_) child->AttachWindowRecursive(w);
        }

        UIElement* HitTest(float x, float y) override {
            for (auto it = children_.rbegin(); it != children_.rend(); ++it) {
                if (UIElement* hit = (*it)->HitTest(x, y)) return hit;
            }
            return UIElement::HitTest(x, y);
        }

        void UpdateAnimation(float deltaTime) override {
            for (auto& child : children_) child->TickAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            for (const auto& child : children_) {
                if (child->IsAnimationTickEligible() && child->HasActiveAnimation()) return true;
            }
            return false;
        }

        void ReleaseDeviceResources() override {
            UIElement::ReleaseDeviceResources();
            for (auto& child : children_) child->ReleaseDeviceResources();
        }

    private:
        std::vector<std::shared_ptr<UIElement>> children_;
        float spacing_ = 0.0f;
        Justify justify_ = Justify::Start;
        LayoutAlignment crossAlign_ = LayoutAlignment::Stretch;
        bool fitToAvailable_ = false;
    };

    // ---------- 网格布局 ----------
    class GridLayout : public Layout {
    public:
        using Alignment = LayoutAlignment;

        struct GridItem {
            std::shared_ptr<UIElement> element;
            int row, col;
            int rowSpan, colSpan;
            Alignment hAlign = Alignment::Stretch;
            Alignment vAlign = Alignment::Stretch;
        };

        GridLayout() : horizontalSpacing_(0), verticalSpacing_(0),
            horizontalAlignment_(Alignment::Start), verticalAlignment_(Alignment::Start) {}
        ~GridLayout() override {
            for (auto& item : items_)
                if (item.element && item.element->GetParent() == this) item.element->SetParent(nullptr);
        }

        void AddChild(std::shared_ptr<UIElement> child, int row, int col, int rowSpan = 1, int colSpan = 1,
                      Alignment hAlign = Alignment::Stretch, Alignment vAlign = Alignment::Stretch) {
            if (!CanAdoptChild(child.get())) return;
            GridItem item;
            item.element = child;
            item.row = max(0, row);
            item.col = max(0, col);
            item.rowSpan = max(1, rowSpan);
            item.colSpan = max(1, colSpan);
            item.hAlign = hAlign;
            item.vAlign = vAlign;
            items_.push_back(item);
            rowCount_ = max(rowCount_, item.row + item.rowSpan);
            columnCount_ = max(columnCount_, item.col + item.colSpan);
            child->SetParent(this);
            InvalidateLayout();
        }

        void ClearChildren() {
            for (auto& item : items_)
                if (item.element && item.element->GetParent() == this) item.element->SetParent(nullptr);
            items_.clear();
            childrenView_.clear();
            MarkChildrenDirty();
            InvalidateLayout();
        }

        void SetSpacing(float horizontal, float vertical) {
            horizontalSpacing_ = horizontal;
            verticalSpacing_ = vertical;
            InvalidateLayout();
        }

        void SetColumnCount(int count) { columnCount_ = max(0, count); InvalidateLayout(); }
        void SetRowCount(int count) { rowCount_ = max(0, count); InvalidateLayout(); }
        int GetColumnCount() const { return columnCount_; }
        int GetRowCount() const { return rowCount_; }

        void SetColumnStretch(int col, float weight) {
            if (col >= 0) {
                if ((int)colStretch_.size() <= col) colStretch_.resize((size_t)col + 1, 0.0f);
                colStretch_[col] = weight;
                columnCount_ = max(columnCount_, col + 1);
                InvalidateLayout();
            }
        }
        void SetRowStretch(int row, float weight) {
            if (row >= 0) {
                if ((int)rowStretch_.size() <= row) rowStretch_.resize((size_t)row + 1, 0.0f);
                rowStretch_[row] = weight;
                rowCount_ = max(rowCount_, row + 1);
                InvalidateLayout();
            }
        }

        void SetCellAlignment(int row, int col, Alignment h, Alignment v) {
            for (auto& item : items_) {
                if (item.row == row && item.col == col) { item.hAlign = h; item.vAlign = v; }
            }
            InvalidateLayout();
        }

        void SetHorizontalAlignment(Alignment align) { horizontalAlignment_ = align; InvalidateLayout(); }
        void SetVerticalAlignment(Alignment align) { verticalAlignment_ = align; InvalidateLayout(); }

        float GetDefaultHorizontalStretchWeight() const override { return 1.0f; }
        float GetDefaultVerticalStretchWeight() const override { return 1.0f; }

        Size MeasureOverride(const Size& availableSize) override {
            int maxRow = rowCount_, maxCol = columnCount_;
            for (auto& item : items_) {
                if (!item.element || !item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;   // 不可见元素不撑大行列数
                maxRow = max(maxRow, item.row + item.rowSpan);
                maxCol = max(maxCol, item.col + item.colSpan);
            }
            if (maxRow == 0 || maxCol == 0)
                return Size(width_ > 0.0f ? width_ : 0.0f, height_ > 0.0f ? height_ : 0.0f);

            std::vector<float> rowMin(maxRow, 0.0f), colMin(maxCol, 0.0f);

            // 自身显式 width_/height_ 必须成为测量范围，否则会出现“返回 260、内部按 274+ 排”
            // 的契约破坏：父级按 260 分配，Grid 子项却排到 260 之外。
            const float scopeW = width_ > 0.0f ? width_ : availableSize.width;
            const float scopeH = height_ > 0.0f ? height_ : availableSize.height;

            // 第一遍不能用“整张 Grid 的可用宽”去测每个子元素：FillWidth 的 TableView/ListView
            // 会直接返回整张 Grid 宽，导致列宽被撑到整页、横向滚动条爆掉。先按轨道数给一个
            // 平均 cell 上限，第二遍再用真实轨道尺寸测。
            const float baseCellW = (std::isfinite(scopeW) && maxCol > 0)
                ? max(0.0f, scopeW - (maxCol - 1) * horizontalSpacing_) / (float)maxCol
                : FLT_MAX;
            const float baseCellH = (std::isfinite(scopeH) && maxRow > 0)
                ? max(0.0f, scopeH - (maxRow - 1) * verticalSpacing_) / (float)maxRow
                : FLT_MAX;
            std::vector<float> rowCaps(maxRow, baseCellH), colCaps(maxCol, baseCellW);

            auto measureNatural = [&]() {
                rowMin.assign(maxRow, 0.0f);
                colMin.assign(maxCol, 0.0f);
                for (auto& item : items_) {
                    if (!item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;
                    float cellW = 0.0f, cellH = 0.0f;
                    for (int c = item.col; c < item.col + item.colSpan; ++c) {
                        cellW += colCaps[c];
                        if (c < item.col + item.colSpan - 1) cellW += horizontalSpacing_;
                    }
                    for (int r = item.row; r < item.row + item.rowSpan; ++r) {
                        cellH += rowCaps[r];
                        if (r < item.row + item.rowSpan - 1) cellH += verticalSpacing_;
                    }
                    const Size childSize = item.element->Measure(Size(
                        cellW > 0.0f ? cellW : scopeW,
                        cellH > 0.0f ? cellH : scopeH));
                    const float hPerRow = childSize.height / item.rowSpan;
                    const float wPerCol = childSize.width / item.colSpan;
                    for (int r = item.row; r < item.row + item.rowSpan; ++r) rowMin[r] = max(rowMin[r], hPerRow);
                    for (int c = item.col; c < item.col + item.colSpan; ++c) colMin[c] = max(colMin[c], wPerCol);
                }
            };

            auto gridSizes = [&](float availW, float availH,
                                 std::vector<float>& rowSizes, std::vector<float>& colSizes) {
                rowSizes = rowMin;
                colSizes = colMin;
                std::vector<float> rowWeights(maxRow, 0.0f), colWeights(maxCol, 0.0f);
                if (!rowStretch_.empty()) {
                    for (int r = 0; r < maxRow; ++r) if (r < (int)rowStretch_.size()) rowWeights[r] = rowStretch_[r];
                }
                else {
                    for (auto& item : items_) {
                        if (!item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;
                        const float w = item.element->GetVerticalStretchWeight();
                        for (int r = item.row; r < item.row + item.rowSpan; ++r) rowWeights[r] = max(rowWeights[r], w);
                    }
                }
                if (!colStretch_.empty()) {
                    for (int c = 0; c < maxCol; ++c) if (c < (int)colStretch_.size()) colWeights[c] = colStretch_[c];
                }
                else {
                    for (auto& item : items_) {
                        if (!item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;
                        const float w = item.element->GetHorizontalStretchWeight();
                        for (int c = item.col; c < item.col + item.colSpan; ++c) colWeights[c] = max(colWeights[c], w);
                    }
                }
                float totalW = (maxCol > 1) ? (maxCol - 1) * horizontalSpacing_ : 0.0f;
                for (float w : colSizes) totalW += w;
                float totalH = (maxRow > 1) ? (maxRow - 1) * verticalSpacing_ : 0.0f;
                for (float h : rowSizes) totalH += h;
                const float extraW = (std::isfinite(availW) && availW > totalW) ? (availW - totalW) : 0.0f;
                const float extraH = (std::isfinite(availH) && availH > totalH) ? (availH - totalH) : 0.0f;
                float sumW = 0.0f, sumH = 0.0f;
                for (float w : colWeights) sumW += w;
                for (float h : rowWeights) sumH += h;
                if (extraW > 0.0f && sumW > 0.0f)
                    for (int c = 0; c < maxCol; ++c) colSizes[c] += extraW * (colWeights[c] / sumW);
                if (extraH > 0.0f && sumH > 0.0f)
                    for (int r = 0; r < maxRow; ++r) rowSizes[r] += extraH * (rowWeights[r] / sumH);
            };

            // 第一遍：自然尺寸 + 轨道；第二遍：用 cell 约束测量（wrap 文本必须按 cell 宽换行），
            // 然后重新汇总轨道。只为拿到可信的 desiredSize，不在 Arrange 里重测。
            measureNatural();
            std::vector<float> rowSizes, colSizes;
            gridSizes(scopeW, scopeH, rowSizes, colSizes);
            for (auto& item : items_) {
                if (!item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;
                float cellW = 0.0f, cellH = 0.0f;
                for (int c = item.col; c < item.col + item.colSpan; ++c) {
                    cellW += colSizes[c];
                    if (c < item.col + item.colSpan - 1) cellW += horizontalSpacing_;
                }
                for (int r = item.row; r < item.row + item.rowSpan; ++r) {
                    cellH += rowSizes[r];
                    if (r < item.row + item.rowSpan - 1) cellH += verticalSpacing_;
                }
                if (cellW > 0.0f || cellH > 0.0f)
                    item.element->Measure(Size(cellW > 0.0f ? cellW : scopeW,
                                               cellH > 0.0f ? cellH : scopeH));
            }
            // 第二遍的 desiredSize 已写入子元素，直接用它更新轨道；
            // 这里不能再调用 Measure(FLT_MAX, FLT_MAX)，否则 wrap/缓存全部失效。
            rowMin.assign(maxRow, 0.0f);
            colMin.assign(maxCol, 0.0f);
            for (auto& item : items_) {
                if (!item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;
                const Size s = item.element->GetDesiredSize();
                const float hPerRow = s.height / item.rowSpan;
                const float wPerCol = s.width / item.colSpan;
                for (int r = item.row; r < item.row + item.rowSpan; ++r) rowMin[r] = max(rowMin[r], hPerRow);
                for (int c = item.col; c < item.col + item.colSpan; ++c) colMin[c] = max(colMin[c], wPerCol);
            }
            float totalWidth = (maxCol > 1) ? (maxCol - 1) * horizontalSpacing_ : 0.0f;
            for (float w : colMin) totalWidth += w;
            float totalHeight = (maxRow > 1) ? (maxRow - 1) * verticalSpacing_ : 0.0f;
            for (float h : rowMin) totalHeight += h;
            if (width_ > 0.0f) totalWidth = width_;
            if (height_ > 0.0f) totalHeight = height_;
            return Size(totalWidth, totalHeight);
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            int maxRow = rowCount_, maxCol = columnCount_;
            for (auto& item : items_) {
                if (!item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;
                maxRow = max(maxRow, item.row + item.rowSpan);
                maxCol = max(maxCol, item.col + item.colSpan);
            }
            if (maxRow == 0 || maxCol == 0) return;

            std::vector<float> rowMinHeights(maxRow, 0.0f);
            std::vector<float> colMinWidths(maxCol, 0.0f);
            for (auto& item : items_) {
                if (!item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;
                const Size childSize = item.element->GetDesiredSize();   // 使用 Measure 阶段结果，禁止在 Arrange 里重测
                float hPerRow = childSize.height / item.rowSpan;
                float wPerCol = childSize.width / item.colSpan;
                for (int r = item.row; r < item.row + item.rowSpan; ++r)
                    rowMinHeights[r] = max(rowMinHeights[r], hPerRow);
                for (int c = item.col; c < item.col + item.colSpan; ++c)
                    colMinWidths[c] = max(colMinWidths[c], wPerCol);
            }

            float minTotalHeight = (maxRow > 1) ? (maxRow - 1) * verticalSpacing_ : 0;
            for (float h : rowMinHeights) minTotalHeight += h;
            float minTotalWidth = (maxCol > 1) ? (maxCol - 1) * horizontalSpacing_ : 0;
            for (float w : colMinWidths) minTotalWidth += w;

            float extraHeight = max(0.0f, finalRect.height - minTotalHeight);
            float extraWidth = max(0.0f, finalRect.width - minTotalWidth);

            std::vector<float> rowHeights = rowMinHeights;
            std::vector<float> colWidths = colMinWidths;

            std::vector<float> rowStretchWeights(maxRow, 0.0f);
            std::vector<float> colStretchWeights(maxCol, 0.0f);

            if (!rowStretch_.empty()) {
                for (int r = 0; r < maxRow; ++r)
                    if (r < (int)rowStretch_.size()) rowStretchWeights[r] = rowStretch_[r];
            }
            else {
                for (auto& item : items_) {
                    if (!item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;
                    float weight = item.element->GetVerticalStretchWeight();
                    for (int r = item.row; r < item.row + item.rowSpan; ++r)
                        rowStretchWeights[r] = max(rowStretchWeights[r], weight);
                }
            }

            if (!colStretch_.empty()) {
                for (int c = 0; c < maxCol; ++c)
                    if (c < (int)colStretch_.size()) colStretchWeights[c] = colStretch_[c];
            }
            else {
                for (auto& item : items_) {
                    if (!item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;
                    float weight = item.element->GetHorizontalStretchWeight();
                    for (int c = item.col; c < item.col + item.colSpan; ++c)
                        colStretchWeights[c] = max(colStretchWeights[c], weight);
                }
            }

            if (extraHeight > 0) {
                float totalWeight = 0.0f;
                for (float w : rowStretchWeights) totalWeight += w;
                if (totalWeight > 0) {
                    for (int r = 0; r < maxRow; ++r) {
                        if (rowStretchWeights[r] > 0)
                            rowHeights[r] += extraHeight * (rowStretchWeights[r] / totalWeight);
                    }
                }
            }
            // 桌面 UI 不“缩小”：行高不足即溢出（交给外层 ScrollViewer），不再等比压缩

            if (extraWidth > 0 && std::isfinite(extraWidth)) {
                float totalWeight = 0.0f;
                for (float w : colStretchWeights) if (std::isfinite(w)) totalWeight += w;
                if (totalWeight > 0) {
                    for (int c = 0; c < maxCol; ++c) {
                        if (colStretchWeights[c] > 0)
                            colWidths[c] += extraWidth * (colStretchWeights[c] / totalWeight);
                    }
                }
            }
            // 同上：列宽不足即溢出，不压缩

            float offsetX = 0.0f, offsetY = 0.0f;
            // 只有“没有任何列/行带拉伸权值”时才用 Alignment 分配多余空间（原先写成 .empty() → 恒 false，对齐永不生效）
            auto allZero = [](const std::vector<float>& v) { for (float x : v) if (x != 0.0f) return false; return true; };
            const bool anyColStretch = !allZero(colStretchWeights);
            const bool anyRowStretch = !allZero(rowStretchWeights);
            // 显式轨道下，1×1 也应该能用 Center/End；Stretch 等价于 Start（空间已被轨道吃掉）。
            if (extraWidth > 0 && !anyColStretch) {
                switch (horizontalAlignment_) {
                case Alignment::Center: offsetX = extraWidth / 2.0f; break;
                case Alignment::End: offsetX = extraWidth; break;
                default: offsetX = 0.0f; break;
                }
            }
            if (extraHeight > 0 && !anyRowStretch) {
                switch (verticalAlignment_) {
                case Alignment::Center: offsetY = extraHeight / 2.0f; break;
                case Alignment::End: offsetY = extraHeight; break;
                default: offsetY = 0.0f; break;
                }
            }

            std::vector<float> rowY(maxRow);
            std::vector<float> colX(maxCol);
            float y = finalRect.y + offsetY;
            for (int r = 0; r < maxRow; ++r) {
                rowY[r] = y;
                y += rowHeights[r];
                if (r < maxRow - 1) y += verticalSpacing_;
            }
            float x = finalRect.x + offsetX;
            for (int c = 0; c < maxCol; ++c) {
                colX[c] = x;
                x += colWidths[c];
                if (c < maxCol - 1) x += horizontalSpacing_;
            }

            for (auto& item : items_) {
                if (!item.element->IsVisible() || !item.element->ParticipatesInLayout()) continue;
                float itemX = colX[item.col];
                float itemY = rowY[item.row];
                float itemW = 0;
                for (int c = item.col; c < item.col + item.colSpan; ++c) {
                    itemW += colWidths[c];
                    if (c < item.col + item.colSpan - 1) itemW += horizontalSpacing_;
                }
                float itemH = 0;
                for (int r = item.row; r < item.row + item.rowSpan; ++r) {
                    itemH += rowHeights[r];
                    if (r < item.row + item.rowSpan - 1) itemH += verticalSpacing_;
                }
                float childW = itemW;
                float childH = itemH;
                if (item.hAlign != Alignment::Stretch && !item.element->GetFillWidth())
                    childW = min(itemW, item.element->GetDesiredSize().width);
                if (item.vAlign != Alignment::Stretch && !item.element->GetFillHeight())
                    childH = min(itemH, item.element->GetDesiredSize().height);
                float childX = itemX;
                float childY = itemY;
                if (item.hAlign == Alignment::Center) childX += max(0.0f, (itemW - childW) * 0.5f);
                else if (item.hAlign == Alignment::End) childX += max(0.0f, itemW - childW);
                if (item.vAlign == Alignment::Center) childY += max(0.0f, (itemH - childH) * 0.5f);
                else if (item.vAlign == Alignment::End) childY += max(0.0f, itemH - childH);
                item.element->Arrange(Rect(childX, childY, childW, childH));
            }
        }

        void Draw(ID2D1RenderTarget* rt) override {
            // 无自身视觉内容
        }

        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            for (auto& item : items_) childrenView_.push_back(item.element.get());
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }

        void AttachWindowRecursive(Window* w) override {
            windowId_.store(WindowIdOf(w));
            for (auto& item : items_) if (item.element) item.element->AttachWindowRecursive(w);
        }

        UIElement* HitTest(float x, float y) override {
            for (auto it = items_.rbegin(); it != items_.rend(); ++it) {
                if (UIElement* hit = it->element->HitTest(x, y)) return hit;
            }
            return UIElement::HitTest(x, y);
        }

        void UpdateAnimation(float deltaTime) override {
            for (auto& item : items_) item.element->TickAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            for (const auto& item : items_) {
                if (item.element->IsAnimationTickEligible() && item.element->HasActiveAnimation()) return true;
            }
            return false;
        }

        void ReleaseDeviceResources() override {
            UIElement::ReleaseDeviceResources();
            for (auto& item : items_) item.element->ReleaseDeviceResources();
        }

    private:
        std::vector<GridItem> items_;
        float horizontalSpacing_;
        float verticalSpacing_;
        std::vector<float> colStretch_;
        std::vector<float> rowStretch_;
        int columnCount_ = 0;
        int rowCount_ = 0;
        Alignment horizontalAlignment_;
        Alignment verticalAlignment_;
    };

    // ---------- 可替换布局容器基类 ----------
    class LayoutHost : public UIElement {
    public:
        bool HoverPaintRequiresProvider() const override { return true; }
        LayoutHost() = default;
        ~LayoutHost() override {
            if (layout_ && layout_->GetParent() == this) layout_->SetParent(nullptr);
        }
        std::wstring_view GetStyleControlType() const override { return L"Container"; }

        std::shared_ptr<UIElement> GetLayout() const { return layout_; }

        void SetLayout(std::shared_ptr<UIElement> layout) {
            if (layout == layout_) return;
            if (layout && !CanAdoptChild(layout.get())) return;
            auto previous = std::move(layout_);
            layout_.reset();
            childrenView_.clear();
            MarkChildrenDirty();
            if (previous && previous->GetParent() == this) previous->SetParent(nullptr);
            layout_ = std::move(layout);
            if (layout_) layout_->SetParent(this);
            InvalidateLayout();
        }

        // 单内容语义别名：新代码优先用 SetContent/GetContent。
        void SetContent(std::shared_ptr<UIElement> content) { SetLayout(std::move(content)); }
        std::shared_ptr<UIElement> GetContent() const { return layout_; }

        void SetContentAlignment(LayoutAlignment h, LayoutAlignment v) {
            contentHAlign_ = h;
            contentVAlign_ = v;
            InvalidateLayout();
        }
        LayoutAlignment GetContentHorizontalAlignment() const { return contentHAlign_; }
        LayoutAlignment GetContentVerticalAlignment() const { return contentVAlign_; }

        template<typename T>
        std::shared_ptr<T> GetLayoutAs() const {
            return std::dynamic_pointer_cast<T>(layout_);
        }

        // 兼容旧代码：未设置内容时首次请求 GridLayout 会惰性创建；新代码请用 SetContent。
        template<typename T>
        std::shared_ptr<T> GetLayoutAs() {
            if (!layout_ && std::is_same_v<T, GridLayout>) {
                auto grid = std::make_shared<GridLayout>();
                SetLayout(grid);
                return grid;
            }
            return std::dynamic_pointer_cast<T>(layout_);
        }

        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            if (layout_) childrenView_.push_back(layout_.get());
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }

        void AttachWindowRecursive(Window* w) override {
            windowId_.store(WindowIdOf(w));
            if (layout_) layout_->AttachWindowRecursive(w);
        }

        // 容器基类：把动画递归下发给自己的布局子元素（否则子控件动画不跑）
        void UpdateAnimation(float deltaTime) override { if (layout_) layout_->TickAnimation(deltaTime); }
        bool HasActiveAnimation() const override {
            return layout_ && layout_->IsAnimationTickEligible() && layout_->HasActiveAnimation();
        }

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
        }

        bool UseCache() const override { return false; }

    protected:
        std::shared_ptr<UIElement> layout_;
        LayoutAlignment contentHAlign_ = LayoutAlignment::Stretch;
        LayoutAlignment contentVAlign_ = LayoutAlignment::Stretch;
    };

    // ---------- 卡片控件 ----------
    namespace detail {
        inline void DrawElementShadow(ID2D1RenderTarget* rt, const UIElement* elem,
                                      const Rect& bounds, float radius);
    }

    class Card : public LayoutHost {
    public:
        using LayoutHost::SetContent;
        inline static float DefaultPadding = 12.0f;
        inline static float DefaultCornerRadius = 8.0f;
        inline static Color DefaultBgColor = Color::FromArgb(255, 255, 255, 255);
        inline static Color DefaultBorderColor = Color::FromArgb(255, 200, 200, 200);
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 1.0f;

        Card() : padding_(DefaultPadding), cornerRadius_(DefaultCornerRadius),
            bgColor_(DefaultBgColor), borderColor_(DefaultBorderColor),
            hoverBgColor_(DefaultBgColor), pressedBgColor_(DefaultBgColor),
            hoverBorderColor_(DefaultBorderColor) {
            // Card 常包含动态内容、Hover/Pressed 动画和主题切换。默认离屏缓存
            // 会为每张卡片分配一张大位图并频繁失效；需要时再显式 SetUseCache(true)。
            useCache_ = false;
            shadowMode_ = ShadowMode::Outer;
        }

        std::wstring_view GetStyleControlType() const override { return L"Card"; }
        bool DrawsOwnShadow() const override { return true; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (hovered_ || hoverProgress_ > 0.001f) state |= StyleState::Hover;
            if (pressed_ || pressProgress_ > 0.001f) state |= StyleState::Pressed;
            return state;
        }
        float DebugAnimationProgress() const override { return hoverProgress_; }
        float DebugPressAnimationProgress() const { return pressProgress_; }

        ZSignal<> Clicked;

        void SetPadding(float padding) { padding_ = padding; InvalidateLayout(); }
        void SetCornerRadius(float radius) {
            cornerRadius_ = radius;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::CornerRadius, StyleCorners(radius));
            RequestRepaint();
        }
        void SetBackgroundColor(Color color) {
            bgColor_ = color; bgBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetBorderColor(Color color) {
            borderColor_ = color; borderBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColor, color);
            RequestRepaint();
        }
        void SetHoverBackgroundColor(Color color) {
            hoverBgColor_ = color; hoverAnimationEnabled_ = true;
            if (!ThemeManager::IsApplying()) customHoverColor_ = true;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BackgroundFillHover, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetPressedBackgroundColor(Color color) {
            pressedBgColor_ = color; hoverAnimationEnabled_ = true;
            if (!ThemeManager::IsApplying()) customPressedColor_ = true;
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::BackgroundFillPressed, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetHoverBorderColor(Color color) {
            hoverBorderColor_ = color; hoverAnimationEnabled_ = true;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColorHover, color);
            RequestRepaint();
        }
        void SetHoverAnimationSpeed(float speed) { hoverSpeed_ = speed; hoverAnimationEnabled_ = true; }
        void SetPressAnimationSpeed(float speed) { pressSpeed_ = max(0.1f, speed); }
        void SetHoverAnimationEnabled(bool enable) {
            hoverAnimationEnabled_ = enable;
            if (!enable) hoverProgress_ = 0.0f;
            RequestRepaint();
        }
        bool IsHoverAnimationEnabled() const { return hoverAnimationEnabled_; }
        void SetClickEnabled(bool enabled) {
            clickEnabled_ = enabled;
            if (enabled) hoverAnimationEnabled_ = true;
            if (!enabled) { pressed_ = false; pressProgress_ = 0.0f; }
            RequestRepaint();
        }
        bool IsClickEnabled() const { return clickEnabled_; }

        static void SetDefaultPadding(float padding) { DefaultPadding = padding; }
        static void SetDefaultCornerRadius(float radius) { DefaultCornerRadius = radius; }
        static void SetDefaultBgColor(Color color) { DefaultBgColor = color; }
        static void SetDefaultBorderColor(Color color) { DefaultBorderColor = color; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        void SetContent(const std::wstring& title, const std::wstring& description, std::shared_ptr<UIElement> action = nullptr);

        Size MeasureOverride(const Size& availableSize) override {
            if (!layout_) return Size(width_ > 0.0f ? width_ : 0.0f, height_ > 0.0f ? height_ : 0.0f);
            const Thickness margin = layout_->GetMargin();
            const float innerW = max(0.0f, (width_ > 0.0f ? width_ : availableSize.width)
                - padding_ * 2 - margin.left - margin.right);
            const float innerH = max(0.0f, (height_ > 0.0f ? height_ : availableSize.height)
                - padding_ * 2 - margin.top - margin.bottom);
            Size childSize = layout_->Measure(Size(innerW, innerH));
            Size out(childSize.width + padding_ * 2 + margin.left + margin.right,
                childSize.height + padding_ * 2 + margin.top + margin.bottom);
            if (width_ > 0.0f) out.width = width_;    // fixed size wins over content measurement
            if (height_ > 0.0f) out.height = height_;
            return out;
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            if (!layout_) return;
            const Thickness margin = layout_->GetMargin();
            const Rect area(finalRect.x + padding_, finalRect.y + padding_,
                max(0.0f, finalRect.width - padding_ * 2), max(0.0f, finalRect.height - padding_ * 2));
            const float contentAreaW = max(0.0f, area.width - margin.left - margin.right);
            const float contentAreaH = max(0.0f, area.height - margin.top - margin.bottom);
            const Size desired = layout_->GetDesiredSize();
            const float w = contentHAlign_ == LayoutAlignment::Stretch ? contentAreaW : min(contentAreaW, desired.width);
            const float h = contentVAlign_ == LayoutAlignment::Stretch ? contentAreaH : min(contentAreaH, desired.height);
            float x = area.x + margin.left;
            float y = area.y + margin.top;
            if (contentHAlign_ == LayoutAlignment::Center) x += (contentAreaW - w) * 0.5f;
            else if (contentHAlign_ == LayoutAlignment::End) x += contentAreaW - w;
            if (contentVAlign_ == LayoutAlignment::Center) y += (contentAreaH - h) * 0.5f;
            else if (contentVAlign_ == LayoutAlignment::End) y += contentAreaH - h;
            layout_->Arrange(Rect(x, y, w, h));
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;
            bool en = IsEffectivelyEnabled();
            const StyleState state = GetStyleState();
            const auto sameColor = [](Color a, Color b) {
                return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
            };
            Color effectiveHoverBg = hoverBgColor_;
            Color effectivePressedBg = pressedBgColor_;
            Color effectiveHoverBorder = hoverBorderColor_;
            if (clickEnabled_ && !customHoverColor_)
                effectiveHoverBg = ThemeManager::AppTheme().Get(ThemeRole::ControlHover);
            if (clickEnabled_ && !customPressedColor_)
                effectivePressedBg = ThemeManager::AppTheme().Get(ThemeRole::ControlPressed);
            if (clickEnabled_ && sameColor(effectiveHoverBorder, borderColor_)) {
                effectiveHoverBorder = ThemeManager::AppTheme().Get(ThemeRole::Accent);
                effectiveHoverBorder.a = 0.55f;
            }
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(bgColor_);
            defaults.values[StyleTokens::BackgroundFillHover] = StyleFill::Solid(effectiveHoverBg);
            defaults.values[StyleTokens::BackgroundFillPressed] = StyleFill::Solid(effectivePressedBg);
            defaults.values[StyleTokens::BackgroundFillDisabled] =
                StyleFill::Solid(Color(0.95f, 0.95f, 0.95f, 1.0f));
            defaults.values[StyleTokens::BorderColor] = borderColor_;
            defaults.values[StyleTokens::BorderColorHover] = effectiveHoverBorder;
            defaults.values[StyleTokens::BorderWidth] = 1.0f;
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(cornerRadius_);
            defaults.values[StyleTokens::Opacity] = 1.0f;

            StyleSnapshot style = ResolveElementStyle(this, L"root", state, defaults);

            StyleFill fill = BlendStyleFill(
                style.GetFill(StyleTokens::BackgroundFill, StyleFill::Solid(bgColor_)),
                style.GetFill(StyleTokens::BackgroundFillHover, StyleFill::Solid(effectiveHoverBg)),
                hoverProgress_);
            if (en && pressProgress_ > 0.001f) {
                const StyleFill pressedFill = style.GetFill(
                    StyleTokens::BackgroundFillPressed,
                    StyleFill::Solid(effectivePressedBg));
                fill = BlendStyleFill(fill, pressedFill, pressProgress_);
            }
            if (!en) {
                fill = style.GetFill(StyleTokens::BackgroundFillDisabled,
                    StyleFill::Solid(Color(0.95f, 0.95f, 0.95f, 1.0f)));
            }
            const StyleCorners corners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(cornerRadius_));
            if (HasShadow()) {
                const Rect shadowBounds = InsetRoundedStyleBounds(arrangedRect_, corners);
                detail::DrawElementShadow(rt, this, shadowBounds, corners.Maximum());
            }
            const float opacity = clamp(style.GetFloat(StyleTokens::Opacity, 1.0f), 0.0f, 1.0f);
            const float surfaceOpacity = GetEffectiveSurfaceOpacity(style);
            PaintStyleFill(rt, arrangedRect_, corners, fill, opacity * surfaceOpacity);

            Color border = BlendStyleColor(
                style.GetColor(StyleTokens::BorderColor, borderColor_),
                style.GetColor(StyleTokens::BorderColorHover, effectiveHoverBorder),
                hoverProgress_);
            if (!en) border = Color(0.8f, 0.8f, 0.8f, 1.0f);
            StrokeStyleBorder(rt, arrangedRect_, corners, border,
                style.GetFloat(StyleTokens::BorderWidth, 1.0f), opacity);

            // 不再绘制 layout_，子元素由 Window 合成
        }

        void OnMouseEnter() override {
            hovered_ = true;
            if (hoverAnimationEnabled_) RequestRepaint();
            MouseEnter.Fire();
        }
        void OnMouseLeave() override {
            hovered_ = false;
            pressed_ = false;
            if (hoverAnimationEnabled_) RequestRepaint();
            MouseLeave.Fire();
        }
        void OnMouseDown(float, float) override {
            if (!clickEnabled_ || !IsEffectivelyEnabled()) return;
            pressed_ = true;
            UIZSignals::ElementCaptureRequest(GetWindow(), this);
            RequestRepaint();
        }
        void OnMouseUp(float x, float y) override {
            if (!clickEnabled_) return;
            const bool invoke = pressed_ && IsEffectivelyEnabled() &&
                arrangedRect_.Contains(x, y);
            pressed_ = false;
            UIZSignals::ElementCaptureRelease(GetWindow(), this);
            RequestRepaint();
            if (invoke) Clicked.Fire();
        }
        void OnPointerCancel() override {
            pressed_ = false;
            RequestRepaint();
        }
        HCURSOR GetPointerCursorAt(float, float, bool pressed) const override {
            if (!clickEnabled_ || !IsEffectivelyEnabled()) return GetPointerCursor(pressed);
            if (normalPointer_ || (pressed && pressedPointer_)) return GetPointerCursor(pressed);
            return LoadCursor(nullptr, IDC_HAND);
        }

        UIElement* HitTest(float x, float y) override {
            if (visible_ && arrangedRect_.Contains(x, y)) {
                if (clickEnabled_) return this;
                if (layout_) if (UIElement* hit = layout_->HitTest(x, y)) return hit;
                return this;
            }
            return nullptr;
        }

        void UpdateAnimation(float deltaTime) override {
            if (hoverAnimationEnabled_) {
                float target = hovered_ ? 1.0f : 0.0f;
                if (hoverProgress_ < target) { hoverProgress_ += hoverSpeed_ * deltaTime; if (hoverProgress_ > target) hoverProgress_ = target; RequestRepaint(); }
                else if (hoverProgress_ > target) { hoverProgress_ -= hoverSpeed_ * deltaTime; if (hoverProgress_ < target) hoverProgress_ = target; RequestRepaint(); }
            }
            else {
                hoverProgress_ = 0.0f;
            }
            if (clickEnabled_) {
                const float target = pressed_ ? 1.0f : 0.0f;
                if (pressProgress_ < target) {
                    pressProgress_ = min(target, pressProgress_ + pressSpeed_ * deltaTime);
                    RequestRepaint();
                }
                else if (pressProgress_ > target) {
                    pressProgress_ = max(target, pressProgress_ - pressSpeed_ * deltaTime);
                    RequestRepaint();
                }
            }
            else {
                pressProgress_ = 0.0f;
            }
            if (layout_) layout_->TickAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            bool hoverAnim = hoverAnimationEnabled_ &&
                (hovered_ ? (hoverProgress_ < 0.999f) : (hoverProgress_ > 0.001f));
            bool pressAnim = clickEnabled_ &&
                (pressed_ ? (pressProgress_ < 0.999f) : (pressProgress_ > 0.001f));
            return hoverAnim || pressAnim ||
                (layout_ && layout_->IsAnimationTickEligible() && layout_->HasActiveAnimation());
        }

        void ReleaseDeviceResources() override {
            bgBrush_.Reset();
            borderBrush_.Reset();
            UIElement::ReleaseDeviceResources();
            if (layout_) layout_->ReleaseDeviceResources();
        }

        bool UseCache() const override { return useCache_; }

    private:
        float padding_;
        float cornerRadius_;
        Color bgColor_;
        Color borderColor_;
        Color hoverBgColor_;
        Color pressedBgColor_;
        Color hoverBorderColor_;
        float hoverProgress_ = 0.0f;
        bool hovered_ = false;
        bool pressed_ = false;
        bool clickEnabled_ = false;
        bool customHoverColor_ = false;
        bool customPressedColor_ = false;
        bool hoverAnimationEnabled_ = false;
        float hoverSpeed_ = 8.0f;
        float pressProgress_ = 0.0f;
        float pressSpeed_ = 14.0f;
        ComPtr<ID2D1SolidColorBrush> bgBrush_;
        ComPtr<ID2D1SolidColorBrush> borderBrush_;
    };

    // ---------- 页面（Page） ----------
    class Page : public LayoutHost {
    public:
        inline static float DefaultPadding = 10.0f;
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 1.0f;

        Page() : padding_(DefaultPadding), backgroundColor_(Color(0, 0, 0, 0)),
            borderColor_(Color(0, 0, 0, 0)), cornerRadius_(0.0f) {}

        std::wstring_view GetStyleControlType() const override { return L"Page"; }
        void SetPadding(float padding) { padding_ = padding; InvalidateLayout(); }
        void SetBackgroundColor(Color color) {
            backgroundColor_ = color; bgBrush_.Reset();
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(color));
            RequestRepaint();
        }
        void SetBorderColor(Color color) {
            borderColor_ = color;
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::BorderColor, color);
            RequestRepaint();
        }
        void SetCornerRadius(float radius) {
            cornerRadius_ = max(0.0f, radius);
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::CornerRadius, StyleCorners(cornerRadius_));
            RequestRepaint();
        }
        // 一行让整页可滚动：内容套进 ScrollViewer（fill）+ 8px 内容边距，作为本页布局。
        //   定义在 ZufyUIWidgets.h（需要 ScrollViewer 完整类型）。
        void SetScrollableContent(std::shared_ptr<UIElement> content);

        static void SetDefaultPadding(float padding) { DefaultPadding = padding; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        Size MeasureOverride(const Size& availableSize) override {
            if (!layout_) return Size(width_ > 0.0f ? width_ : 0.0f, height_ > 0.0f ? height_ : 0.0f);
            const float innerW = (width_ > 0.0f ? width_ : availableSize.width) - padding_ * 2;
            const float innerH = (height_ > 0.0f ? height_ : availableSize.height) - padding_ * 2;
            Size childSize = layout_->Measure(Size(innerW, innerH));
            Size out(childSize.width + padding_ * 2, childSize.height + padding_ * 2);
            if (width_ > 0.0f) out.width = width_;    // 显式尺寸必须参与 Measure，否则父布局按内容高度排、Arrange 又按固定高排 → 卡片互相覆盖
            if (height_ > 0.0f) out.height = height_;
            return out;
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            if (!layout_) return;
            const Rect area(finalRect.x + padding_, finalRect.y + padding_,
                max(0.0f, finalRect.width - padding_ * 2), max(0.0f, finalRect.height - padding_ * 2));
            const Size desired = layout_->GetDesiredSize();
            const float w = contentHAlign_ == LayoutAlignment::Stretch ? area.width : min(area.width, desired.width);
            const float h = contentVAlign_ == LayoutAlignment::Stretch ? area.height : min(area.height, desired.height);
            float x = area.x;
            float y = area.y;
            if (contentHAlign_ == LayoutAlignment::Center) x += (area.width - w) * 0.5f;
            else if (contentHAlign_ == LayoutAlignment::End) x += area.width - w;
            if (contentVAlign_ == LayoutAlignment::Center) y += (area.height - h) * 0.5f;
            else if (contentVAlign_ == LayoutAlignment::End) y += area.height - h;
            layout_->Arrange(Rect(x, y, w, h));
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(backgroundColor_);
            defaults.values[StyleTokens::BorderColor] = borderColor_;
            defaults.values[StyleTokens::BorderWidth] = 0.0f;
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(cornerRadius_);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"root", GetStyleState(), defaults);
            const StyleCorners corners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(cornerRadius_));
            const float opacity = style.GetFloat(StyleTokens::Opacity, 1.0f);
            PaintStyleFill(rt, arrangedRect_, corners,
                style.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(backgroundColor_)), opacity);
            StrokeStyleBorder(rt, arrangedRect_, corners,
                style.GetColor(StyleTokens::BorderColor, borderColor_),
                style.GetFloat(StyleTokens::BorderWidth, 0.0f), opacity);
            // 不绘制 layout_
        }

        UIElement* HitTest(float x, float y) override {
            if (visible_ && arrangedRect_.Contains(x, y)) {
                if (layout_) if (UIElement* hit = layout_->HitTest(x, y)) return hit;
                return this;
            }
            return nullptr;
        }

        void UpdateAnimation(float deltaTime) override {
            if (layout_) layout_->TickAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            return layout_ && layout_->IsAnimationTickEligible() && layout_->HasActiveAnimation();
        }

        void ReleaseDeviceResources() override {
            bgBrush_.Reset();
            UIElement::ReleaseDeviceResources();
            if (layout_) layout_->ReleaseDeviceResources();
        }

        bool UseCache() const override { return false; }

    private:
        float padding_;
        Color backgroundColor_;
        Color borderColor_;
        float cornerRadius_;
        ComPtr<ID2D1SolidColorBrush> bgBrush_;
    };

} // namespace ZufyUI
