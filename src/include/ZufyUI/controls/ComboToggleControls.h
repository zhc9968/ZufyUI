#pragma once
#include "ZufyUI/controls/BasicControls.h"

namespace ZufyUI {

    class ComboBox : public UIElement {
    public:
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::ComboBox; }
        std::wstring DefaultAccessibleName() const override { return editable_ ? editText_ : GetSelectedText(); }
        std::wstring_view GetStyleControlType() const override { return L"ComboBox"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (hoverProgress_ > 0.001f) state |= StyleState::Hover;
            if (pressedOnSelf_) state |= StyleState::Pressed;
            if (expanded_ || expandProgress_ > 0.001f) state |= StyleState::Expanded;
            return state;
        }
        float DebugAnimationProgress() const override { return expandProgress_; }
        inline static float DefaultExpandAnimationSpeed = 7.0f;
        inline static float DefaultHoverAnimationSpeed = 10.0f;
        inline static float DefaultIndicatorAnimationSpeed = 12.0f;
        inline static D2D1_COLOR_F DefaultNormalBgColor = D2D1::ColorF(0.95f, 0.95f, 0.95f, 1.0f);
        inline static D2D1_COLOR_F DefaultHoverBgColor = D2D1::ColorF(0.88f, 0.88f, 0.88f, 1.0f);
        inline static D2D1_COLOR_F DefaultHoverItemColor = D2D1::ColorF(0.85f, 0.85f, 0.85f, 1.0f);
        inline static D2D1_COLOR_F DefaultBorderColor = D2D1::ColorF(0.6f, 0.6f, 0.6f, 1.0f);
        inline static D2D1_COLOR_F DefaultIndicatorColor = D2D1::ColorF(0.0f, 0.47f, 0.84f, 1.0f);
        inline static float DefaultIndicatorHeightRatio = 0.6f;
        inline static float DefaultListItemHeight = 24.0f;
        inline static float DefaultIndicatorWidth = 3.0f;
        inline static float DefaultMaxPopupWidth = 360.0f;
        inline static bool DefaultAutoSizeToContent = false;
        inline static float DefaultWidth = 160.0f;
        inline static float DefaultHeight = 30.0f;
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 0.0f;

        // 类型默认字体
        inline static FontSpec DefaultFontSpec = []() {
            FontSpec s;
            s.size = 14.0f;
            return s;
            }();

        ZSignal<int> SelectionChanged;

        ComboBox() : selectedIndex_(-1), expanded_(false), expandProgress_(0.0f),
            hoveredItemIndex_(-1),
            pressedItemIndex_(-1),
            pressedOnSelf_(false),
            justExpanded_(false),
            normalBgColor_(DefaultNormalBgColor),
            hoverItemColor_(DefaultHoverItemColor),
            hovered_(false), hoverProgress_(0.0f),
            hoverBgColor_(DefaultHoverBgColor),
            borderColor_(DefaultBorderColor),
            listScrollOffset_(0.0f),
            listMaxScroll_(0.0f),
            listViewHeight_(0.0f),
            listItemHeight_(DefaultListItemHeight),
            indicatorY_(0.0f),
            targetIndicatorY_(0.0f),
            indicatorWidth_(DefaultIndicatorWidth),
            indicatorHeightRatio_(DefaultIndicatorHeightRatio),
            maxPopupWidth_(DefaultMaxPopupWidth),
            autoSizeToContent_(DefaultAutoSizeToContent),
            indicatorColor_(DefaultIndicatorColor),
            expandSpeed_(DefaultExpandAnimationSpeed),
            hoverSpeed_(DefaultHoverAnimationSpeed),
            indicatorSpeed_(DefaultIndicatorAnimationSpeed),
            controlCaptureActive_(false),
            expandUp_(false) {
            width_ = DefaultWidth; height_ = DefaultHeight;
            UpdateIndicatorPosition();

            // 展开列表的叠加绘制改为“按需连接”（见 EnsureOverlayConnected）：未展开的 ComboBox 不挂全局 DrawOverlay，
            // 避免每个 ComboBox 每帧都跑一遍空 lambda。

            UIZSignals::GlobalMouseDown.connect(
                [this](Window* w, float x, float y) {
                    if (w && w != GetWindow()) return;   // 只处理本窗口的点击
                    auto _rg = RenderGuard();
                    if ((expanded_ || expandProgress_ > 0.01f) && !controlCaptureActive_) {
                        bool insideSelf = arrangedRect_.Contains(x, y) || IsPointInExpandedList(x, y);
                        if (!insideSelf) {
                            CollapseInternal();
                        }
                    }
                },
                ConnectionThread::CurrentThread,
                connectionGroup_
            );

            UIZSignals::WindowDeactivated.connect(
                [this](Window* w) {
                    if (w && w != GetWindow()) return;   // 只处理本窗口失活
                    auto _rg = RenderGuard();
                    if (expanded_ || expandProgress_ > 0.01f) CollapseInternal();
                },
                ConnectionThread::CurrentThread,
                connectionGroup_
            );
        }

        ~ComboBox() {
            ReleaseControlCapture();
        }

        void SetExpandAnimationSpeed(float speed) { expandSpeed_ = speed; }
        void SetHoverAnimationSpeed(float speed) { hoverSpeed_ = speed; }
        void SetIndicatorAnimationSpeed(float speed) { indicatorSpeed_ = speed; }
        void SetNormalBgColor(D2D1_COLOR_F color) {
            MarkUserColor(); normalBgColor_ = color;
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::BackgroundFill,
                    StyleFill::Solid(Color::FromD2D(color)));
            RequestRepaint();
        }
        void SetHoverBgColor(D2D1_COLOR_F color) {
            MarkUserColor(); hoverBgColor_ = color;
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::BackgroundFillHover,
                    StyleFill::Solid(Color::FromD2D(color)));
            RequestRepaint();
        }
        void SetHoverItemColor(D2D1_COLOR_F color) {
            MarkUserColor(); hoverItemColor_ = color;
            if (!ThemeManager::IsApplying())
                SetStyleValueForPart(L"dropdown.item", StyleTokens::BackgroundFillHover,
                    StyleFill::Solid(Color::FromD2D(color)));
            RequestRepaint();
        }
        void SetBorderColor(D2D1_COLOR_F color) {
            MarkUserColor(); borderColor_ = color;
            if (!ThemeManager::IsApplying())
                SetStyleValue(StyleTokens::BorderColor, Color::FromD2D(color));
            RequestRepaint();
        }
        void SetIndicatorColor(D2D1_COLOR_F color) {
            MarkUserColor(); indicatorColor_ = color;
            if (!ThemeManager::IsApplying())
                SetStyleValueForPart(L"indicator", StyleTokens::IndicatorFill,
                    Color::FromD2D(color));
            RequestRepaint();
        }
        void SetIndicatorHeightRatio(float ratio) { indicatorHeightRatio_ = clamp(ratio, 0.1f, 1.0f); RequestRepaint(); }
        void SetListItemHeight(float height) { listItemHeight_ = max(1.0f, height); UpdateListGeometry(); UpdateIndicatorPosition(); InvalidateLayout(); RequestRepaint(); }   // 夹到 >=1：0 会让 (int)(y/listItemHeight_) 得到 inf/nan → UB
        void SetIndicatorWidth(float width) { indicatorWidth_ = width; RequestRepaint(); }
        void SetMaxPopupWidth(float width) {
            maxPopupWidth_ = max(80.0f, width);
            UpdateListGeometry();
            RequestRepaint();
        }
        float GetMaxPopupWidth() const { return maxPopupWidth_; }
        void SetAutoSizeToContent(bool enabled) {
            autoSizeToContent_ = enabled;
            itemWidthsDirty_ = true;
            InvalidateLayout();
            RequestRepaint();
        }
        bool IsAutoSizeToContent() const { return autoSizeToContent_; }

        static void SetDefaultExpandAnimationSpeed(float speed) { DefaultExpandAnimationSpeed = speed; }
        static void SetDefaultHoverAnimationSpeed(float speed) { DefaultHoverAnimationSpeed = speed; }
        static void SetDefaultIndicatorAnimationSpeed(float speed) { DefaultIndicatorAnimationSpeed = speed; }
        static void SetDefaultNormalBgColor(D2D1_COLOR_F color) { DefaultNormalBgColor = color; }
        static void SetDefaultHoverBgColor(D2D1_COLOR_F color) { DefaultHoverBgColor = color; }
        static void SetDefaultHoverItemColor(D2D1_COLOR_F color) { DefaultHoverItemColor = color; }
        static void SetDefaultBorderColor(D2D1_COLOR_F color) { DefaultBorderColor = color; }
        static void SetDefaultIndicatorColor(D2D1_COLOR_F color) { DefaultIndicatorColor = color; }
        static void SetDefaultIndicatorHeightRatio(float ratio) { DefaultIndicatorHeightRatio = clamp(ratio, 0.1f, 1.0f); }
        static void SetDefaultListItemHeight(float height) { DefaultListItemHeight = height; }
        static void SetDefaultIndicatorWidth(float width) { DefaultIndicatorWidth = width; }
        static void SetDefaultMaxPopupWidth(float width) { DefaultMaxPopupWidth = max(80.0f, width); }
        static void SetDefaultAutoSizeToContent(bool enabled) { DefaultAutoSizeToContent = enabled; }
        static void SetDefaultSize(float width, float height) { DefaultWidth = width; DefaultHeight = height; }
        static void SetDefaultFontSize(float size) { ComboBox::DefaultFontSpec.size = size; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        std::optional<FontSpec> GetTypeDefaultFont() const override {
            return ComboBox::DefaultFontSpec;
        }

        void AddItem(const std::wstring& item) {
            auto _rg = RenderGuard();
            allItems_.push_back(item);
            ApplyFilter();
        }
        std::unique_lock<std::recursive_mutex> RenderGuard() {   // 数据变更与 DrawOverlay 读取 items_ 串行
            Window* w = GetWindow();
            return w ? w->LockRender() : std::unique_lock<std::recursive_mutex>();
        }
        void SetItems(const std::vector<std::wstring>& items) {
            auto _rg = RenderGuard();
            allItems_ = items;
            disabledItems_.clear();   // 新数据集：禁用状态一并重置
            ApplyFilter();            // 不清 editText_：不打断用户正在输入的内容（QComboBox 语义）
        }
        void SetSelectedIndex(int index) {
            SetSelectedIndexInternal(index, true, true);
        }
        void SetPreviewSelection(bool enabled) {
            previewSelection_ = enabled;
            if (enabled) {
                previewStart_ = selectedIndex_;
                previewActive_ = expanded_;
            }
        }
        bool IsPreviewSelection() const { return previewSelection_; }
        void SetSelectedIndexInternal(int index, bool fire, bool collapse) {
            auto _rg = RenderGuard();
            if (index < -1 || index >= (int)items_.size()) return;
            noAutoSelect_ = (index < 0);   // 显式清空选择 → 之后不再自动选中第一项
            const bool changed = selectedIndex_ != index;
            const std::wstring selectedText = index >= 0 ? items_[(size_t)index] : std::wstring();
            selectedIndex_ = index;
            if (changed) UpdateIndicatorPosition();
            if (editable_) {
                editText_ = selectedText;
                caretPos_ = (int)editText_.size();
            }
            else if (index < 0) {
                editText_.clear();
                caretPos_ = 0;
            }
            UpdateToolTip();
            if (collapse && expanded_) CollapseInternal();
            RequestRepaint();
            if (fire && changed) SelectionChanged(index);
        }
        int GetSelectedIndex() const { return selectedIndex_; }
        std::wstring GetSelectedText() const { return selectedIndex_ >= 0 ? items_[selectedIndex_] : L""; }
        // 源索引（allItems_）与可见索引（items_）互转：过滤开启时二者不同
        void SetSelectedSourceIndex(int srcIndex) {
            auto _rg = RenderGuard();
            if (srcIndex < 0 || srcIndex >= (int)allItems_.size()) return;
            for (int i = 0; i < (int)filteredToSource_.size(); ++i)
                if (filteredToSource_[i] == srcIndex) { SetSelectedIndex(i); return; }
        }
        int GetSelectedSourceIndex() const {
            return (selectedIndex_ >= 0 && selectedIndex_ < (int)filteredToSource_.size()) ? filteredToSource_[selectedIndex_] : -1;
        }
        int SourceIndexOf(int visibleIndex) const {
            return (visibleIndex >= 0 && visibleIndex < (int)filteredToSource_.size()) ? filteredToSource_[visibleIndex] : -1;
        }

        bool IsExpanded() const { return expanded_; }
        // 所属页面/元素被隐藏时自动收起下拉（避免隐藏页里的展开弹层继续通过全局 DrawOverlay 绘制）
        void OnVisibilityChanged(bool visible) override {
            auto _rg = RenderGuard();
            if (!visible && (expanded_ || expandProgress_ > 0.01f)) CollapseInternal();
        }
        float GetExpandProgress() const { return expandProgress_; }
        void Collapse() { auto _rg = RenderGuard(); CollapseInternal(); }

        // ---------- 可编辑 / 输入过滤 ----------
        void SetEditable(bool editable) { editable_ = editable; RequestRepaint(); }
        bool IsEditable() const { return editable_; }
        void SetFilterEnabled(bool enable) { filterEnabled_ = enable; ApplyFilter(); }
        bool IsFilterEnabled() const { return filterEnabled_; }
        void SetEditText(const std::wstring& text) {
            auto _rg = RenderGuard();
            editText_ = text;
            caretPos_ = (int)editText_.size();
            if (filterEnabled_) ApplyFilter(); else { UpdateToolTip(); RequestRepaint(); }
        }
        std::wstring GetEditText() const { return editText_; }
        bool IsFocusable() const override { return true; }
        // 拖入文本：可编辑则填入编辑框；否则精确匹配并选中（阶段3）
        bool IsDropTargetEnabled() const override { return true; }
        void OnDragOver(DragEventArgs& e) override { if (e.data.HasText()) e.effect = DROPEFFECT_COPY; }
        DWORD OnDrop(DragEventArgs& e) override {
            if (e.data.HasText()) {
                std::wstring t = e.data.GetText();
                if (editable_) SetEditText(t);
                else { for (int i = 0; i < (int)items_.size(); ++i) if (items_[i] == t) { SetSelectedIndex(i); break; } }
                e.effect = DROPEFFECT_COPY;
            }
            return e.effect;
        }
        static std::wstring ToLower(std::wstring s) { for (auto& c : s) if (c >= L'A' && c <= L'Z') c = (wchar_t)(c + 32); return s; }
        void ApplyFilter() {
            auto _rg = RenderGuard();
            // 保留原选中：优先按"源索引"（重复文本也稳），退回按文本
            int prevSrc = (selectedIndex_ >= 0 && selectedIndex_ < (int)filteredToSource_.size()) ? filteredToSource_[selectedIndex_] : -1;
            std::wstring prevSel = (selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size()) ? items_[selectedIndex_] : L"";
            items_.clear();
            filteredToSource_.clear();
            if (!filterEnabled_ || editText_.empty()) {
                items_ = allItems_;
                filteredToSource_.resize(allItems_.size());
                for (int i = 0; i < (int)allItems_.size(); ++i) filteredToSource_[i] = i;
            }
            else {
                std::wstring key = ToLower(editText_);
                for (int i = 0; i < (int)allItems_.size(); ++i)
                    if (ToLower(allItems_[i]).find(key) != std::wstring::npos) {
                        items_.push_back(allItems_[i]);
                        filteredToSource_.push_back(i);
                    }
            }
            if ((int)disabledItems_.size() < (int)allItems_.size()) disabledItems_.resize(allItems_.size(), false);   // 禁用状态按源索引保留，不再被过滤清空
            selectedIndex_ = -1;
            auto source = std::find(filteredToSource_.begin(), filteredToSource_.end(), prevSrc);
            if (source != filteredToSource_.end()) selectedIndex_ = (int)(source - filteredToSource_.begin());
            else if (!prevSel.empty()) {
                auto match = std::find(items_.begin(), items_.end(), prevSel);
                if (match != items_.end()) selectedIndex_ = (int)(match - items_.begin());
            }
            if (selectedIndex_ < 0 && !noAutoSelect_) {
                for (int i = 0; i < (int)items_.size(); ++i)
                    if (!IsItemDisabled(i)) { selectedIndex_ = i; break; }
            }
            hoveredItemIndex_ = pressedItemIndex_ = -1;
            itemWidthsDirty_ = true;
            itemHoverProgress_.assign(items_.size(), 0.0f);
            UpdateListGeometry();
            UpdateIndicatorPosition();
            UpdateToolTip();
            InvalidateLayout();
            RequestRepaint();
        }

        // ---------- 数据操作 / 占位符 / 每项禁用 / 开合信号 / 最大可见项 ----------
        void InsertItem(int index, const std::wstring& item) {
            auto _rg = RenderGuard();
            int oldSize = (int)allItems_.size();
            index = max(0, min(oldSize, index));
            const int selectedSource = GetSelectedSourceIndex();
            allItems_.insert(allItems_.begin() + index, item);
            if (selectedSource >= index && selectedIndex_ >= 0 &&
                selectedIndex_ < (int)filteredToSource_.size())
                ++filteredToSource_[(size_t)selectedIndex_];
            if ((int)disabledItems_.size() < oldSize) disabledItems_.resize(oldSize, false);
            disabledItems_.insert(disabledItems_.begin() + index, false);   // 禁用状态随源索引一起插入
            ApplyFilter();
        }
        void RemoveItemAt(int index) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= (int)allItems_.size()) return;
            const int selectedSource = GetSelectedSourceIndex();
            if (selectedSource == index && selectedIndex_ >= 0 &&
                selectedIndex_ < (int)filteredToSource_.size())
                filteredToSource_[(size_t)selectedIndex_] = -1;
            else if (selectedSource > index && selectedIndex_ >= 0 &&
                selectedIndex_ < (int)filteredToSource_.size())
                --filteredToSource_[(size_t)selectedIndex_];
            allItems_.erase(allItems_.begin() + index);
            if (index < (int)disabledItems_.size()) disabledItems_.erase(disabledItems_.begin() + index);
            ApplyFilter();
        }
        void RemoveItem(const std::wstring& item) {
            auto _rg = RenderGuard();
            for (int i = 0; i < (int)allItems_.size(); ++i) if (allItems_[i] == item) { RemoveItemAt(i); return; }
        }
        void ClearItems() { auto _rg = RenderGuard(); allItems_.clear(); items_.clear(); filteredToSource_.clear(); disabledItems_.clear(); itemHoverProgress_.clear(); selectedIndex_ = -1; itemWidthsDirty_ = true; CollapseInternal(); UpdateListGeometry(); UpdateIndicatorPosition(); InvalidateLayout(); RequestRepaint(); }
        int GetItemCount() const { return (int)items_.size(); }
        std::wstring GetItemAt(int index) const { return (index >= 0 && index < (int)items_.size()) ? items_[index] : L""; }
        const std::vector<std::wstring>& GetItems() const { return items_; }
        // index 为“可见索引”（items_）；内部按源索引（allItems_）存储，过滤后不丢禁用状态
        void SetItemDisabled(int index, bool disabled = true) {
            auto _rg = RenderGuard();
            if (index < 0 || index >= (int)filteredToSource_.size()) return;
            int src = filteredToSource_[index];
            if (src < 0 || src >= (int)allItems_.size()) return;
            if ((int)disabledItems_.size() < (int)allItems_.size()) disabledItems_.resize(allItems_.size(), false);
            disabledItems_[src] = disabled;
            RequestRepaint();
        }
        bool IsItemDisabled(int index) const {
            if (index < 0 || index >= (int)filteredToSource_.size()) return false;
            int src = filteredToSource_[index];
            return src >= 0 && src < (int)disabledItems_.size() && disabledItems_[src];
        }
        void SetPlaceholder(const std::wstring& placeholder) { placeholder_ = placeholder; RequestRepaint(); }
        const std::wstring& GetPlaceholder() const { return placeholder_; }
        void SetMaxVisibleItems(int count) { maxVisibleItems_ = max(0, count); UpdateListGeometry(); InvalidateLayout(); RequestRepaint(); }
        int GetMaxVisibleItems() const { return maxVisibleItems_; }
        void Expand() { auto _rg = RenderGuard(); ExpandInternal(); }
        void SetOpen(bool open) { auto _rg = RenderGuard(); if (open) ExpandInternal(); else CollapseInternal(); }
        ZSignal<> DropDownOpened;
        ZSignal<> DropDownClosed;

        bool IsPointInExpandedList(float x, float y) const {
            if (!expanded_ || !visible_ || !IsEffectivelyEnabled()) return false;
            const Rect r = ExpandedListRect();
            return r.width > 0 && r.height > 0 && x >= r.x && x < r.x + r.width &&
                y >= r.y && y < r.y + r.height;
        }

        // 测量一段文本的像素宽度
        float MeasureStringWidth(const std::wstring& s) {
            if (s.empty()) return 0.0f;
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            IDWriteTextFormat* fmt = GetFontFormat();
            if (!factory || !fmt) return 0.0f;
            ComPtr<IDWriteTextLayout> layout;
            factory->CreateTextLayout(s.c_str(), (UINT32)s.length(), fmt, 10000.0f, 1000.0f, &layout);
            if (!layout) return 0.0f;
            DWRITE_TEXT_METRICS m;
            layout->GetMetrics(&m);
            return m.width;
        }
        void RecalcItemWidths() {
            itemWidthsDirty_ = false;
            avgItemWidth_ = 0.0f; widestItemWidth_ = 0.0f;
            const std::vector<std::wstring>& src = (filterEnabled_ && !editText_.empty()) ? items_ : allItems_;
            if (src.empty()) return;
            float sum = 0.0f;
            for (auto& s : src) {
                float w = MeasureStringWidth(s);
                sum += w;
                if (w > widestItemWidth_) widestItemWidth_ = w;
            }
            avgItemWidth_ = sum / (float)src.size();
        }
        // ToolTip 依赖文本与目标宽度，数据/选中/文本变化时更新（不放在 Measure 里，避免测量副作用）
        void UpdateToolTip() {
            if (itemWidthsDirty_) RecalcItemWidths();
            const float w = PreferredCollapsedWidth();
            std::wstring disp = editable_
                ? editText_
                : (selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size() ? items_[selectedIndex_] : std::wstring());
            if (!disp.empty() && MeasureStringWidth(disp) > w - 36.0f) SetToolTip(disp);
            else SetToolTip(std::wstring());
        }
        // 下拉框宽度：至少能完整显示最宽的选项
        float ListWidth() const { return listWidth_; }

        float PreferredCollapsedWidth() const {
            float w = width_;
            if (autoSizeToContent_ && avgItemWidth_ > 0.0f)
                w = max(w, min(avgItemWidth_ + 36.0f, maxPopupWidth_));
            return w;
        }

        void ArrangeOverride(const Rect& rect) override {
            UIElement::ArrangeOverride(rect);
            UpdateListGeometry();
        }

        Size MeasureOverride(const Size& availableSize) override {
            if (itemWidthsDirty_) RecalcItemWidths();   // 仅数据变化时重算，避免每帧测量所有选项
            // 收起态只按内容适度增长，并受最大宽度约束；超长选中文本在控件内
            // 单行省略，完整内容仍可通过 Tooltip 查看。
            float w = PreferredCollapsedWidth();
            if (availableSize.width != FLT_MAX && availableSize.width > 0.0f)
                w = min(w, availableSize.width);
            return Size(w, height_);
        }

        UIElement* HitTest(float x, float y) override {
            if (!visible_) return nullptr;
            if (arrangedRect_.Contains(x, y)) return this;
            return HitTestOverlay(x, y);
        }

        UIElement* HitTestOverlay(float x, float y) override {
            return IsPointInExpandedList(x, y) ? this : nullptr;
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;
            IDWriteTextFormat* fmt = GetFontFormat();
            if (!fmt) return;

            const StyleState state = GetStyleState();
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(Color::FromD2D(normalBgColor_));
            defaults.values[StyleTokens::BackgroundFillHover] =
                StyleFill::Solid(Color::FromD2D(hoverBgColor_));
            defaults.values[StyleTokens::BackgroundFillPressed] =
                StyleFill::Solid(Color(hoverBgColor_.r * 0.9f, hoverBgColor_.g * 0.9f,
                    hoverBgColor_.b * 0.9f, hoverBgColor_.a));
            defaults.values[StyleTokens::BorderColor] = Color::FromD2D(borderColor_);
            defaults.values[StyleTokens::BorderColorHover] = Color::FromD2D(borderColor_);
            defaults.values[StyleTokens::BorderWidth] = 1.0f;
            defaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
            defaults.values[StyleTokens::TextColor] = ThemeManager::AppTheme().Get(ThemeRole::Text);
            defaults.values[StyleTokens::CaretColor] =
                ThemeManager::AppTheme().Get(ThemeRole::Text);
            defaults.values[StyleTokens::TextColorSecondary] =
                ThemeManager::AppTheme().Get(ThemeRole::TextSecondary);
            defaults.values[StyleTokens::TextColorDisabled] =
                ThemeManager::AppTheme().Get(ThemeRole::TextDisabled);
            defaults.values[StyleTokens::IndicatorFill] = Color::FromD2D(indicatorColor_);
            defaults.values[StyleTokens::Opacity] = 1.0f;

            Window* window = GetWindow();
            StyleSnapshot style = window
                ? window->ResolveStyle(this, L"root", state, defaults)
                : defaults;

            StyleFill fill = BlendStyleFill(
                style.GetFill(StyleTokens::BackgroundFill, StyleFill::Solid(Color::FromD2D(normalBgColor_))),
                style.GetFill(StyleTokens::BackgroundFillHover, StyleFill::Solid(Color::FromD2D(hoverBgColor_))),
                hoverProgress_);
            if (HasStyleState(state, StyleState::Pressed)) {
                fill = style.GetFill(StyleTokens::BackgroundFillPressed, fill);
            }
            const StyleCorners corners = style.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(4.0f));
            const float opacity = clamp(style.GetFloat(StyleTokens::Opacity, 1.0f), 0.0f, 1.0f);
            PaintStyleFill(rt, arrangedRect_, corners, fill, opacity);

            const Color border = BlendStyleColor(
                style.GetColor(StyleTokens::BorderColor, Color::FromD2D(borderColor_)),
                style.GetColor(StyleTokens::BorderColorHover, Color::FromD2D(borderColor_)),
                hoverProgress_);
            StrokeStyleBorder(rt, arrangedRect_, corners, border,
                style.GetFloat(StyleTokens::BorderWidth, 1.0f), opacity);

            if (fmt) {
                bool hasSel = selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size();
                Color textColor = style.GetColor(
                    StyleTokens::TextColor, ThemeManager::AppTheme().Get(ThemeRole::Text));
                if (!textBrush_) rt->CreateSolidColorBrush(textColor.ToD2D(), textBrush_.GetAddressOf());
                else textBrush_->SetColor(textColor.ToD2D());
                if (textBrush_) {
                    D2D1_RECT_F txtRect = D2D1::RectF(arrangedRect_.x + 8, arrangedRect_.y,
                        arrangedRect_.x + arrangedRect_.width - 28, arrangedRect_.y + arrangedRect_.height);
                    std::wstring disp = editable_ ? editText_ : (hasSel ? items_[selectedIndex_] : L"");
                    if (!disp.empty()) {
                        IDWriteFactory* factory = FontManager::Instance().GetFactory();
                        ComPtr<IDWriteTextLayout> layout;
                        if (factory) {
                            factory->CreateTextLayout(disp.c_str(), (UINT32)disp.length(), fmt,
                                txtRect.right - txtRect.left, txtRect.bottom - txtRect.top, &layout);
                        }
                        if (layout) {
                            layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                            layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                            layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                            ComPtr<IDWriteInlineObject> ellipsis;
                            if (factory && SUCCEEDED(factory->CreateEllipsisTrimmingSign(fmt, &ellipsis))) {
                                DWRITE_TRIMMING tr = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                                layout->SetTrimming(&tr, ellipsis.Get());
                            }
                            rt->DrawTextLayout(D2D1::Point2F(txtRect.left, txtRect.top), layout.Get(), textBrush_.Get());
                        }
                    }
                    else if (!placeholder_.empty()) {
                        textBrush_->SetColor(style.GetColor(
                            StyleTokens::TextColorDisabled,
                            ThemeManager::AppTheme().Get(ThemeRole::TextDisabled)).ToD2D());
                        rt->DrawText(placeholder_.c_str(), (UINT32)placeholder_.length(), fmt, txtRect, textBrush_.Get());
                    }
                    if (editable_ && focused_ && showCursor_) {
                        float cx = arrangedRect_.x + 8 + MeasureEditX(caretPos_);
                        float maxX = arrangedRect_.x + arrangedRect_.width - 30.0f;
                        if (cx > maxX) cx = maxX;
                        if (cx < arrangedRect_.x + 8) cx = arrangedRect_.x + 8;
                        const Color caretColor = style.GetColor(
                            StyleTokens::CaretColor, textColor);
                        if (!caretBrush_) rt->CreateSolidColorBrush(caretColor.ToD2D(), caretBrush_.GetAddressOf());
                        else caretBrush_->SetColor(caretColor.ToD2D());
                        if (caretBrush_)
                            rt->DrawLine(D2D1::Point2F(cx, arrangedRect_.y + 4),
                                D2D1::Point2F(cx, arrangedRect_.y + arrangedRect_.height - 4), caretBrush_.Get(), 1.5f);
                    }
                }
            }

            const Color arrowColor = style.GetColor(
                StyleTokens::TextColorSecondary,
                ThemeManager::AppTheme().Get(ThemeRole::TextSecondary));
            if (!arrowBrush_) rt->CreateSolidColorBrush(arrowColor.ToD2D(), arrowBrush_.GetAddressOf());
            else arrowBrush_->SetColor(arrowColor.ToD2D());
            if (arrowBrush_) {
                float acx = arrangedRect_.x + arrangedRect_.width - 12.0f, acy = arrangedRect_.y + arrangedRect_.height * 0.5f;
                float baseAng = expandUp_ ? 180.0f : 0.0f;   // 收起时方向（expandUp_ 决定）
                float pe = expandProgress_ * expandProgress_ * (3.0f - 2.0f * expandProgress_);   // smoothstep 缓动（同页面切换）
                FontSpec ai; ai.familyName = IconFontFamily(); ai.size = 12.0f;
                D2D1_MATRIX_3X2_F old; rt->GetTransform(&old);
                // 展开进度 → 箭头旋转（收起→展开转 180°，随展开动画缓动）
                rt->SetTransform(D2D1::Matrix3x2F::Rotation(baseAng + 180.0f * pe, D2D1::Point2F(acx, acy)) * old);
                DrawTextWithEllipsis(rt, IconGlyph(Icon::ChevronDown), D2D1::RectF(acx - 9.0f, acy - 9.0f, acx + 9.0f, acy + 9.0f), arrowColor.ToD2D(), ai, arrowBrush_, nullptr, true, TextHAlign::Center);
                rt->SetTransform(old);
            }
        }

        void DrawExpandedList(ID2D1RenderTarget* rt) {
            IDWriteTextFormat* fmt = GetFontFormat();
            if (expandProgress_ <= 0.01f || items_.empty() || !fmt) return;

            D2D1_SIZE_F rtSize = rt->GetSize();
            UpdateListGeometry(rtSize.width, rtSize.height);   // 目标几何：UI 命中与渲染共用（不再各算各的）
            const Rect geometry = ExpandedListRect();
            const float currentListHeight = geometry.height;
            if (currentListHeight <= 0.0f) return;
            const float listX = geometry.x;
            const float listY = geometry.y;

            D2D1_RECT_F listRect = D2D1::RectF(listX, listY, listX + geometry.width, listY + currentListHeight);
            const Rect listBounds(listX, listY, geometry.width, currentListHeight);
            Window* window = GetWindow();
            const Theme& effectiveTheme = window ? window->GetTheme() : ThemeManager::AppTheme();
            const StyleState listState = expanded_ ? StyleState::Expanded : StyleState::Normal;

            StyleSnapshot dropdownDefaults;
            dropdownDefaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(effectiveTheme.Get(ThemeRole::Surface));
            dropdownDefaults.values[StyleTokens::BorderColor] =
                effectiveTheme.Get(ThemeRole::Border);
            dropdownDefaults.values[StyleTokens::BorderWidth] = 1.0f;
            dropdownDefaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
            dropdownDefaults.values[StyleTokens::ShadowColor] =
                Color::FromD2D(GetShadowColor());
            dropdownDefaults.values[StyleTokens::ShadowBlur] = GetShadowBlur();
            dropdownDefaults.values[StyleTokens::ScrollTrackFill] =
                StyleFill::Solid(effectiveTheme.Get(ThemeRole::ScrollTrack));
            dropdownDefaults.values[StyleTokens::ScrollThumbFill] =
                effectiveTheme.Get(ThemeRole::ScrollThumb);
            dropdownDefaults.values[StyleTokens::ScrollThumbFillHover] =
                effectiveTheme.Get(ThemeRole::ScrollThumb);
            dropdownDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot listStyle = window
                ? window->ResolveStyle(this, L"dropdown", listState, dropdownDefaults)
                : dropdownDefaults;
            const StyleCorners listCorners = listStyle.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(4.0f));
            StyleSnapshot scrollStyle = window
                ? window->ResolveStyle(this, L"dropdown.scrollbar",
                    StyleState::Normal, dropdownDefaults)
                : dropdownDefaults;

            // 下拉列表柔和阴影：与元素阴影同一实现（detail::DrawSoftShadow），颜色取主题 Shadow 角色；
            //   随展开动画淡入（alphaScale = expandProgress_）。列表自身是不透明填充，画在其下即可。
            if (currentListHeight > 2.0f) {
                detail::DrawSoftShadow(rt, listRect, 4.0f, 0.0f, 3.0f,
                    min(listStyle.GetFloat(StyleTokens::ShadowBlur, GetShadowBlur()), 32.0f),
                    listStyle.GetColor(StyleTokens::ShadowColor,
                        Color::FromD2D(GetShadowColor())).ToD2D(),
                    24, expandProgress_);
            }

            ComPtr<ID2D1PathGeometry> clipGeometry;
            if (listCorners.Maximum() > 0.0f)
                clipGeometry = CreateStyleRoundedGeometry(rt, listBounds, listCorners);

            if (clipGeometry) {
                D2D1_LAYER_PARAMETERS layerParams = D2D1::LayerParameters(
                    D2D1::InfiniteRect(),
                    clipGeometry.Get(),
                    D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                    D2D1::IdentityMatrix(),
                    1.0f,
                    nullptr,
                    D2D1_LAYER_OPTIONS_NONE
                );
                rt->PushLayer(&layerParams, nullptr);
            }
            else {
                rt->PushAxisAlignedClip(listRect, D2D1_ANTIALIAS_MODE_ALIASED);
            }

            PaintStyleFill(rt, listBounds, listCorners,
                listStyle.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(effectiveTheme.Get(ThemeRole::Surface))),
                listStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            StrokeStyleBorder(rt, listBounds, listCorners,
                listStyle.GetColor(StyleTokens::BorderColor, effectiveTheme.Get(ThemeRole::Border)),
                listStyle.GetFloat(StyleTokens::BorderWidth, 1.0f),
                listStyle.GetFloat(StyleTokens::Opacity, 1.0f));

            int firstVisibleIndex = (int)(listScrollOffset_ / listItemHeight_);
            int lastVisibleIndex = min((int)items_.size() - 1, (int)((listScrollOffset_ + currentListHeight) / listItemHeight_));

            for (int i = firstVisibleIndex; i <= lastVisibleIndex; ++i) {
                float itemTop = listY + i * listItemHeight_ - listScrollOffset_;
                D2D1_RECT_F itemRect = D2D1::RectF(listX, itemTop, listX + ListWidth(), itemTop + listItemHeight_);
                bool isSelected = (i == selectedIndex_);
                bool isHovered = (i == hoveredItemIndex_);
                bool isPressed = (i == pressedItemIndex_);
                bool isDisabled = IsItemDisabled(i);
                const float itemHoverProgress =
                    (i >= 0 && i < (int)itemHoverProgress_.size())
                        ? itemHoverProgress_[(size_t)i] : 0.0f;
                StyleState itemState = StyleState::Normal;
                if (isSelected) itemState |= StyleState::Selected;
                if (isHovered || itemHoverProgress > 0.001f)
                    itemState |= StyleState::Hover;
                if (isPressed) itemState |= StyleState::Pressed;
                if (isDisabled) itemState |= StyleState::Disabled;

                StyleSnapshot itemDefaults;
                itemDefaults.values[StyleTokens::BackgroundFill] = StyleFill::None();
                itemDefaults.values[StyleTokens::BackgroundFillHover] =
                    StyleFill::Solid(Color::FromD2D(hoverItemColor_));
                itemDefaults.values[StyleTokens::BackgroundFillSelected] =
                    StyleFill::Solid(effectiveTheme.Get(ThemeRole::Selection));
                itemDefaults.values[StyleTokens::BackgroundFillPressed] =
                    StyleFill::Solid(effectiveTheme.Get(ThemeRole::ControlPressed));
                itemDefaults.values[StyleTokens::BackgroundFillDisabled] = StyleFill::None();
                itemDefaults.values[StyleTokens::TextColor] =
                    effectiveTheme.Get(ThemeRole::Text);
                itemDefaults.values[StyleTokens::TextColorHover] =
                    effectiveTheme.Get(ThemeRole::Text);
                itemDefaults.values[StyleTokens::TextColorSelected] =
                    effectiveTheme.Get(ThemeRole::Text);
                itemDefaults.values[StyleTokens::TextColorDisabled] =
                    effectiveTheme.Get(ThemeRole::TextDisabled);
                itemDefaults.values[StyleTokens::CornerRadius] = StyleCorners(0.0f);
                itemDefaults.values[StyleTokens::Opacity] = 1.0f;
                StyleSnapshot itemStyle = window
                    ? window->ResolveStyle(this, L"dropdown.item", itemState,
                        itemDefaults, i, -1)
                    : itemDefaults;
                std::shared_ptr<const ControlTemplate> itemTemplate = window
                    ? window->ResolveTemplate(this, L"dropdown.item", itemState,
                        DefaultComboBoxItemTemplate(), i, -1)
                    : DefaultComboBoxItemTemplate();

                StyleFill itemFill = itemStyle.GetFill(
                    StyleTokens::BackgroundFill, StyleFill::None());
                if (isDisabled) {
                    itemFill = itemStyle.GetFill(StyleTokens::BackgroundFillDisabled, itemFill);
                }
                else if (isSelected) {
                    itemFill = itemStyle.GetFill(StyleTokens::BackgroundFillSelected,
                        StyleFill::Solid(effectiveTheme.Get(ThemeRole::Selection)));
                }
                if (!isDisabled && isPressed) {
                    itemFill = itemStyle.GetFill(StyleTokens::BackgroundFillPressed,
                        StyleFill::Solid(effectiveTheme.Get(ThemeRole::ControlPressed)));
                }
                else if (!isDisabled && !isSelected && itemHoverProgress > 0.0f) {
                    itemFill = BlendStyleFill(itemFill,
                        itemStyle.GetFill(StyleTokens::BackgroundFillHover,
                            StyleFill::Solid(Color::FromD2D(hoverItemColor_))),
                        itemHoverProgress);
                }
                const Rect itemBounds(itemRect.left, itemRect.top,
                    itemRect.right - itemRect.left, itemRect.bottom - itemRect.top);
                PaintStyleFill(rt, itemBounds,
                    itemStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(0.0f)),
                    itemFill, itemStyle.GetFloat(StyleTokens::Opacity, 1.0f));

                Color itemTextColor = isDisabled
                    ? itemStyle.GetColor(StyleTokens::TextColorDisabled,
                        effectiveTheme.Get(ThemeRole::TextDisabled))
                    : (isSelected
                        ? itemStyle.GetColor(StyleTokens::TextColorSelected,
                            effectiveTheme.Get(ThemeRole::Text))
                        : itemStyle.GetColor(StyleTokens::TextColor,
                            effectiveTheme.Get(ThemeRole::Text)));
                if (!isDisabled && !isSelected && itemHoverProgress > 0.0f) {
                    itemTextColor = BlendStyleColor(itemTextColor,
                        itemStyle.GetColor(StyleTokens::TextColorHover,
                            effectiveTheme.Get(ThemeRole::Text)),
                        itemHoverProgress);
                }
                D2D1_COLOR_F itemTextCol = itemTextColor.ToD2D();
                if (!itemTextBrush_) rt->CreateSolidColorBrush(itemTextCol, &itemTextBrush_);
                else itemTextBrush_->SetColor(itemTextCol);
                Thickness textMargin(12, 0, 4, 0);
                if (itemTemplate) {
                    if (const TemplateNode* textNode = itemTemplate->root.Find(L"text"))
                        textMargin = textNode->margin;
                }
                D2D1_RECT_F textRect = D2D1::RectF(
                    itemRect.left + textMargin.left,
                    itemRect.top + textMargin.top,
                    itemRect.right - textMargin.right,
                    itemRect.bottom - textMargin.bottom);
                DrawTextWithEllipsis(rt, items_[i], textRect, itemTextCol,
                    GetEffectiveFontSpec(), itemTextBrush_, fmt, true, TextHAlign::Left);
            }

            if (selectedIndex_ >= 0) {
                std::shared_ptr<const ControlTemplate> indicatorTemplate = window
                    ? window->ResolveTemplate(this, L"dropdown.item", StyleState::Selected,
                        DefaultComboBoxItemTemplate(), selectedIndex_, -1)
                    : DefaultComboBoxItemTemplate();
                const TemplateNode* indicatorNode = indicatorTemplate
                    ? indicatorTemplate->root.Find(L"indicator")
                    : nullptr;
                const float indicatorLeft = indicatorNode ? indicatorNode->margin.left : 4.0f;
                const float indicatorWidth = indicatorNode && indicatorNode->width > 0.0f
                    ? indicatorNode->width
                    : indicatorWidth_;
                const float indicatorX = listX + indicatorLeft;
                float indicatorTop = listY + indicatorY_ - listScrollOffset_;
                float indicatorHeight = indicatorNode && indicatorNode->height > 0.0f
                    ? indicatorNode->height
                    : listItemHeight_ * indicatorHeightRatio_;
                float indicatorOffset = (listItemHeight_ - indicatorHeight) / 2.0f;
                float indicatorDrawTop = indicatorTop + indicatorOffset;
                float indicatorBottom = indicatorDrawTop + indicatorHeight;
                if (indicatorNode && indicatorBottom > listY && indicatorDrawTop < listY + currentListHeight) {
                    D2D1_RECT_F indicatorRect = D2D1::RectF(indicatorX, indicatorDrawTop, indicatorX + indicatorWidth, indicatorBottom);
                    StyleSnapshot indicatorDefaults;
                    indicatorDefaults.values[StyleTokens::IndicatorFill] =
                        Color::FromD2D(indicatorColor_);
                    StyleSnapshot indicatorStyle = window
                        ? window->ResolveStyle(this, L"indicator",
                            StyleState::Selected, indicatorDefaults, selectedIndex_, -1)
                        : indicatorDefaults;
                    const Color indicatorColor = indicatorStyle.GetColor(
                        StyleTokens::IndicatorFill, Color::FromD2D(indicatorColor_));
                    if (!indicatorBrush_) rt->CreateSolidColorBrush(indicatorColor.ToD2D(), &indicatorBrush_);
                    else indicatorBrush_->SetColor(indicatorColor.ToD2D());
                    rt->FillRoundedRectangle(D2D1::RoundedRect(indicatorRect, 1.5f, 1.5f), indicatorBrush_.Get());
                }
            }

            if (listMaxScroll_ > 0.0f) {
                float trackWidth = 6.0f;
                float trackX = listX + ListWidth() - trackWidth - 2.0f;
                float trackY = listY + 2.0f;
                float trackHeight = currentListHeight - 4.0f;
                PaintStyleFill(rt,
                    Rect(trackX, trackY, trackWidth, trackHeight),
                    StyleCorners(trackWidth * 0.5f),
                    scrollStyle.GetFill(StyleTokens::ScrollTrackFill,
                        StyleFill::Solid(effectiveTheme.Get(ThemeRole::ScrollTrack))),
                    scrollStyle.GetFloat(StyleTokens::Opacity, 1.0f));

                float thumbHeight = max(20.0f, trackHeight * (trackHeight / (trackHeight + listMaxScroll_)));
                float thumbY = trackY + (trackHeight - thumbHeight) * (listScrollOffset_ / listMaxScroll_);
                PaintStyleFill(rt,
                    Rect(trackX, thumbY, trackWidth, thumbHeight),
                    StyleCorners(trackWidth * 0.5f),
                    StyleFill::Solid(scrollStyle.GetColor(
                        StyleTokens::ScrollThumbFill,
                        effectiveTheme.Get(ThemeRole::ScrollThumb))),
                    scrollStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            }

            if (clipGeometry) rt->PopLayer();
            else rt->PopAxisAlignedClip();
        }

        void UpdateAnimation(float deltaTime) override {
            float targetExpand = expanded_ ? 1.0f : 0.0f;
            if (expandProgress_ < targetExpand) { expandProgress_ += expandSpeed_ * deltaTime; if (expandProgress_ > targetExpand) expandProgress_ = targetExpand; }
            else if (expandProgress_ > targetExpand) { expandProgress_ -= expandSpeed_ * deltaTime; if (expandProgress_ < targetExpand) expandProgress_ = targetExpand; }

            float targetHover = hovered_ ? 1.0f : 0.0f;
            if (hoverProgress_ < targetHover) { hoverProgress_ += hoverSpeed_ * deltaTime; if (hoverProgress_ > targetHover) hoverProgress_ = targetHover; }
            else if (hoverProgress_ > targetHover) { hoverProgress_ -= hoverSpeed_ * deltaTime; if (hoverProgress_ < targetHover) hoverProgress_ = targetHover; }

            const float epsilon = 0.001f;
            if (itemHoverProgress_.size() != items_.size())
                itemHoverProgress_.resize(items_.size(), 0.0f);
            bool itemHoverAnimating = false;
            for (int i = 0; i < (int)itemHoverProgress_.size(); ++i) {
                const float target = (i == hoveredItemIndex_) ? 1.0f : 0.0f;
                float& progress = itemHoverProgress_[(size_t)i];
                if (progress < target)
                    progress = min(target, progress + hoverSpeed_ * deltaTime);
                else if (progress > target)
                    progress = max(target, progress - hoverSpeed_ * deltaTime);
                if (progress > epsilon && progress < 1.0f - epsilon)
                    itemHoverAnimating = true;
            }

            const float lerpFactor = 1.0f - exp(-deltaTime * indicatorSpeed_);
            indicatorY_ += (targetIndicatorY_ - indicatorY_) * lerpFactor;
            if (fabs(indicatorY_ - targetIndicatorY_) < 0.01f) indicatorY_ = targetIndicatorY_;

            if (editable_ && focused_) {
                cursorBlinkTime_ += deltaTime;
                if (cursorBlinkTime_ >= cursorBlinkInterval_) { cursorBlinkTime_ = 0.0f; showCursor_ = !showCursor_; RequestRepaint(); }
            }

            if (itemHoverAnimating || HasActiveAnimation()) RequestRepaint();
            ConvergeValue(expandProgress_, expanded_ ? 1.0f : 0.0f, 0.001f);
            ConvergeValue(hoverProgress_, hovered_ ? 1.0f : 0.0f, 0.001f);
            ConvergeValue(indicatorY_, targetIndicatorY_, 0.1f);
            // 收起动画已收敛到 0：在 UI 线程断连 DrawOverlay（绘制不碰 Connection）
            if (!expanded_ && expandProgress_ <= 0.001f)
                overlayConn_.disconnect();
        }

        bool HasActiveAnimation() const override {
            const float epsilon = 0.001f;
            bool itemHoverAnimating = false;
            for (int i = 0; i < (int)itemHoverProgress_.size(); ++i) {
                const float target = (i == hoveredItemIndex_) ? 1.0f : 0.0f;
                const float progress = itemHoverProgress_[(size_t)i];
                if (fabs(progress - target) > epsilon) {
                    itemHoverAnimating = true;
                    break;
                }
            }
            return itemHoverAnimating ||
                (expanded_ ? (expandProgress_ < 1.0f - epsilon) : (expandProgress_ > epsilon)) ||
                (hovered_ ? (hoverProgress_ < 1.0f - epsilon) : (hoverProgress_ > epsilon)) ||
                (fabs(indicatorY_ - targetIndicatorY_) > 0.01f) ||
                (editable_ && focused_ && cursorBlinkInterval_ > 0.0f);
        }

        void OnMouseEnter() override { hovered_ = true; RequestRepaint(); MouseEnter.Fire(); }
        void OnMouseLeave() override { hovered_ = false; hoveredItemIndex_ = -1; RequestRepaint(); MouseLeave.Fire(); }
        void OnPointerCancel() override { CollapseInternal(); hovered_ = false; hoveredItemIndex_ = -1; pressedItemIndex_ = -1; }

        void OnMouseMove(float x, float y) override {
            auto _rg = RenderGuard();
            if (!expanded_) {
                hoveredItemIndex_ = -1;
                MouseMove.Fire(x, y);
                return;
            }
            int prevHover = hoveredItemIndex_;
            hoveredItemIndex_ = GetItemIndexFromPoint(x, y);
            if (hoveredItemIndex_ != prevHover) RequestRepaint();
            MouseMove.Fire(x, y);
        }

        void OnMouseDown(float x, float y) override {
            auto _rg = RenderGuard();
            if (expanded_) {
                bool insideList = IsPointInExpandedList(x, y);
                bool insideSelf = arrangedRect_.Contains(x, y);

                if (insideList) {
                    int idx = GetItemIndexFromPoint(x, y);
                    pressedItemIndex_ = idx;
                    pressedOnSelf_ = false;
                    RequestRepaint();
                }
                else if (insideSelf) {
                    pressedOnSelf_ = true;
                    pressedItemIndex_ = -1;
                    PlaceCaretFromX(x);
                    RequestRepaint();
                }
                else {
                    CollapseInternal();
                }
                MouseDown.Fire(x, y);
                return;
            }

            ExpandInternal();
            if (!justExpanded_) PlaceCaretFromX(x);   // 刚展开这一次点击不重定位光标（justExpanded_ 生效）
            MouseDown.Fire(x, y);
        }

        void OnMouseUp(float x, float y) override {
            auto _rg = RenderGuard();
            if (justExpanded_) {
                justExpanded_ = false;
                MouseUp.Fire(x, y);
                return;
            }

            if (expanded_) {
                if (pressedItemIndex_ >= 0) {
                    int idx = GetItemIndexFromPoint(x, y);
                    if (idx == pressedItemIndex_ && !IsItemDisabled(idx)) {
                        SetSelectedIndex(idx);
                    }
                }
                CollapseInternal();
            }
            RequestRepaint();
            MouseUp.Fire(x, y);
        }

        bool OnMouseWheel(float deltaX, float deltaY) override {
            auto _rg = RenderGuard();
            if (expanded_ && listMaxScroll_ > 0) {
                listScrollOffset_ = clamp(listScrollOffset_ - deltaY * 30.0f, 0.0f, listMaxScroll_);
                RequestRepaint();
                return true;
            }
            return false;
        }

        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            auto _rg = RenderGuard();
            if (!IsEffectivelyEnabled()) return;
            if (key == VK_F4 || (!editable_ && (key == VK_SPACE || key == VK_RETURN))) {
                if (expanded_ && key == VK_RETURN && previewActive_) {
                    const bool changed = selectedIndex_ != previewStart_;
                    previewActive_ = false;
                    CollapseInternal();
                    if (changed) SelectionChanged(selectedIndex_);
                }
                else if (expanded_) CollapseInternal();
                else { ExpandInternal(); justExpanded_ = false; }
                KeyDown.Fire(key, lParam);
                return;
            }
            if (!editable_ && !expanded_ && (key == VK_UP || key == VK_DOWN)) {
                int step = key == VK_UP ? -1 : 1;
                int next = selectedIndex_ < 0 ? (step > 0 ? 0 : (int)items_.size()-1) : selectedIndex_ + step;
                while (next >= 0 && next < (int)items_.size() && IsItemDisabled(next)) next += step;
                if (next >= 0 && next < (int)items_.size()) SetSelectedIndex(next);
                KeyDown.Fire(key, lParam);
                return;
            }
            if (editable_) {
                switch (key) {
                case VK_BACK:
                    if (caretPos_ > 0 && !editText_.empty()) {
                        editText_.erase(caretPos_ - 1, 1);
                        caretPos_--;
                        ResetCursorBlink();
                        if (filterEnabled_) ApplyFilter(); else { UpdateToolTip(); RequestRepaint(); }
                    }
                    KeyDown.Fire(key, lParam);
                    return;
                case VK_DELETE:
                    if (caretPos_ >= 0 && caretPos_ < (int)editText_.size()) {
                        editText_.erase(caretPos_, 1);
                        ResetCursorBlink();
                        if (filterEnabled_) ApplyFilter(); else { UpdateToolTip(); RequestRepaint(); }
                    }
                    return;
                case VK_LEFT: caretPos_ = max(0, caretPos_ - 1); ResetCursorBlink(); RequestRepaint(); return;
                case VK_RIGHT: caretPos_ = min((int)editText_.size(), caretPos_ + 1); ResetCursorBlink(); RequestRepaint(); return;
                case VK_HOME: caretPos_ = 0; ResetCursorBlink(); RequestRepaint(); return;
                case VK_END: caretPos_ = (int)editText_.size(); ResetCursorBlink(); RequestRepaint(); return;
                case VK_RETURN:
                    if (expanded_ && selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size()) {
                        editText_ = items_[selectedIndex_];
                        caretPos_ = (int)editText_.size();
                    }
                    if (expanded_ && previewActive_) {
                        const bool changed = selectedIndex_ != previewStart_;
                        previewActive_ = false;
                        CollapseInternal();
                        if (changed) SelectionChanged(selectedIndex_);
                        return;
                    }
                    CollapseInternal();
                    RequestRepaint();
                    return;
                case VK_ESCAPE:
                    if (previewActive_) {
                        SetSelectedIndexInternal(previewStart_, false, false);
                        previewActive_ = false;
                    }
                    CollapseInternal();
                    return;
                default: break;
                }
            }
            if (expanded_) {
                if (key == VK_ESCAPE) {
                    if (previewActive_) {
                        SetSelectedIndexInternal(previewStart_, false, false);
                        previewActive_ = false;
                    }
                    CollapseInternal();
                    return;
                }
                if (key == VK_UP || key == VK_DOWN) {
                    int step = (key == VK_UP) ? -1 : 1;
                    int newIdx = selectedIndex_ + step;
                    while (newIdx >= 0 && newIdx < (int)items_.size() && IsItemDisabled(newIdx)) newIdx += step;
                    if (newIdx >= 0 && newIdx < (int)items_.size()) {
                        if (previewActive_) SetSelectedIndexInternal(newIdx, false, false);
                        else SetSelectedIndex(newIdx);
                    }
                    return;
                }
                if (key == VK_RETURN) {
                    if (previewActive_) {
                        const bool changed = selectedIndex_ != previewStart_;
                        previewActive_ = false;
                        CollapseInternal();
                        if (changed) SelectionChanged(selectedIndex_);
                    }
                    else {
                        CollapseInternal();
                    }
                    return;
                }
            }
            KeyDown.Fire(key, lParam);
        }

        void OnFocus() override { focused_ = true; ResetCursorBlink(); RequestRepaint(); Focused.Fire(); }
        void OnBlur() override {
            focused_ = false;
            if (previewActive_) {
                SetSelectedIndexInternal(previewStart_, false, false);
                previewActive_ = false;
            }
            if (expanded_) CollapseInternal();
            RequestRepaint();
            Blurred.Fire();
        }
        void OnChar(wchar_t ch) override {
            auto _rg = RenderGuard();
            if (!editable_ || !focused_) return;
            if (ch < 32 || ch == L'\r' || ch == L'\n') return;
            if (caretPos_ < 0) caretPos_ = 0;
            if (caretPos_ > (int)editText_.size()) caretPos_ = (int)editText_.size();
            editText_.insert(caretPos_, 1, ch);
            caretPos_++;
            ResetCursorBlink();
            if (filterEnabled_) {
                ApplyFilter();
                if (!expanded_ && !items_.empty()) ExpandInternal();
            }
            else { UpdateToolTip(); RequestRepaint(); }
            Char.Fire(ch);
        }

        void CollectExpandedComboBoxes(std::vector<ComboBox*>& list) override {
            if (expanded_ || expandProgress_ > 0.01f) list.push_back(this);
        }

        void ReleaseDeviceResources() override {
            bgBrush_.Reset(); borderBrush_.Reset(); textBrush_.Reset(); arrowBrush_.Reset();
            listBgBrush_.Reset(); listBorderBrush_.Reset(); itemBgBrush_.Reset(); itemTextBrush_.Reset();
            scrollTrackBrush_.Reset(); scrollThumbBrush_.Reset(); indicatorBrush_.Reset(); caretBrush_.Reset();
            UIElement::ReleaseDeviceResources();
        }

    private:
        float MeasureEditX(int index) const {
            if (editText_.empty()) return 0.0f;
            if (index < 0) index = 0;
            if (index > (int)editText_.size()) index = (int)editText_.size();
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            IDWriteTextFormat* efmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
            if (!factory || !efmt) return index * 7.0f;
            ComPtr<IDWriteTextLayout> layout;
            factory->CreateTextLayout(editText_.c_str(), (UINT32)editText_.length(), efmt, 10000.0f, 100.0f, &layout);
            if (!layout) return index * 7.0f;
            DWRITE_HIT_TEST_METRICS m{};
            float x = 0.0f, y = 0.0f;
            layout->HitTestTextPosition((UINT32)index, false, &x, &y, &m);
            return x;
        }
        int EditIndexFromX(float localX) const {
            if (editText_.empty()) return 0;
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            IDWriteTextFormat* efmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
            if (!factory || !efmt) return (int)(localX / 7.0f);
            ComPtr<IDWriteTextLayout> layout;
            factory->CreateTextLayout(editText_.c_str(), (UINT32)editText_.length(), efmt, 10000.0f, 100.0f, &layout);
            if (!layout) return (int)(localX / 7.0f);
            BOOL trailing = FALSE, inside = FALSE;
            DWRITE_HIT_TEST_METRICS m{};
            layout->HitTestPoint(localX, 5.0f, &trailing, &inside, &m);
            int pos = (int)m.textPosition;
            if (trailing) pos += (int)m.length;
            if (pos < 0) pos = 0;
            if (pos > (int)editText_.size()) pos = (int)editText_.size();
            return pos;
        }
        void ResetCursorBlink() { showCursor_ = true; cursorBlinkTime_ = 0.0f; }
        void PlaceCaretFromX(float x) {
            if (!editable_) return;
            caretPos_ = EditIndexFromX(x - (arrangedRect_.x + 8));
            ResetCursorBlink();
        }

        void UpdateIndicatorPosition() {
            if (selectedIndex_ >= 0 && selectedIndex_ < (int)items_.size()) {
                targetIndicatorY_ = selectedIndex_ * listItemHeight_;
            }
            else {
                targetIndicatorY_ = 0.0f;
            }
            if (indicatorY_ < 0.0f) indicatorY_ = targetIndicatorY_;
        }

        // Drawing, hover and click all use the same animated window-DIP rectangle.
        Rect ExpandedListRect() const {
            const float h = listViewHeight_ * clamp(expandProgress_, 0.0f, 1.0f);
            return Rect(listLeft_, expandUp_ ? arrangedRect_.y - h : arrangedRect_.y + arrangedRect_.height,
                        listWidth_, h);
        }
        int GetItemIndexFromPoint(float x, float y) const {
            if (!IsPointInExpandedList(x, y)) return -1;
            const Rect r = ExpandedListRect();
            const int index = (int)((y - r.y + listScrollOffset_) / listItemHeight_);
            return index >= 0 && index < (int)items_.size() ? index : -1;
        }

        void AcquireControlCapture() {
            if (!controlCaptureActive_) {
                if (GetWindow()) GetWindow()->RequestElementCapture(this);
                else UIZSignals::ElementCaptureRequest(GetWindow(), this);
                controlCaptureActive_ = true;
            }
        }

        void ReleaseControlCapture() {
            if (controlCaptureActive_) {
                if (GetWindow()) GetWindow()->ReleaseElementCapture(this);
                else UIZSignals::ElementCaptureRelease(GetWindow(), this);
                controlCaptureActive_ = false;
            }
        }

        // 展开时才挂全局 DrawOverlay；收起且动画结束即断连（懒连接，避免未展开的 ComboBox 每帧空跑）
        void EnsureOverlayConnected() {
            if (overlayConn_) return;
            overlayConn_ = UIZSignals::DrawOverlay.connect(
                [this](Window* w, ID2D1RenderTarget* rt, OverlayDrawScope& scope) {
                    if (w != GetWindow()) { scope.DeclareNoDamage(); return; }
                    if (!(expanded_ || expandProgress_ > 0.01f)) {
                        scope.DeclareNoDamage();
                        return;
                    }
                    // Planning runs with rt == nullptr; drawing repeats the
                    // same geometry and only then touches Direct2D.
                    if (rt) {
                        const D2D1_SIZE_F size = rt->GetSize();
                        UpdateListGeometry(size.width, size.height);
                    }
                    else {
                        UpdateListGeometry(w->GetClientWidthDip(), w->GetClientHeightDip());
                    }
                    Rect damage = ExpandedListRect();
                    if (damage.height > 0.0f && damage.width > 0.0f) {
                        // DrawExpandedList paints a soft drop shadow below the
                        // panel; include its extent so shrinking never leaks a
                        // shadow fringe outside the declared dirty range.
                        // DrawExpandedList caps provider shadow blur at 32
                        // DIPs; use the same fixed outer envelope regardless
                        // of whether the Provider or element color supplies it.
                        const float shadowPad = 40.0f;
                        damage = Rect(damage.x - shadowPad, damage.y - shadowPad,
                            damage.width + shadowPad * 2.0f,
                            damage.height + shadowPad * 2.0f);
                        scope.DeclareDamage(damage);
                    }
                    else {
                        scope.DeclareNoDamage();
                    }
                    if (rt) DrawExpandedList(rt);
                    // 不在 DrawOverlay 内 disconnect（避免在绘制期间修改连接计数）；
                    // 收起动画结束后的断连改由 UI 线程的 UpdateAnimation 完成。
                },
                ConnectionThread::CurrentThread,
                connectionGroup_);
        }

        // 下拉目标几何（动画结束态）：UI 命中/箭头方向与 render 共用同一份，避免"UI 命中用上一帧几何"
        void UpdateListGeometry() {
            UpdateListGeometry(GetWindow() ? GetWindow()->GetClientWidthDip() : 0.0f,
                               GetWindow() ? GetWindow()->GetClientHeightDip() : 0.0f);
        }
        void UpdateListGeometry(float windowW, float windowH) {
            if (itemWidthsDirty_) RecalcItemWidths();
            listWidth_ = max(arrangedRect_.width, widestItemWidth_ > 0 ? widestItemWidth_ + 24.0f : 0.0f);
            listWidth_ = min(listWidth_, maxPopupWidth_);
            if (windowW > 0) listWidth_ = min(listWidth_, windowW);
            listLeft_ = windowW > 0 ? clamp(arrangedRect_.x, 0.0f, max(0.0f, windowW - listWidth_)) : arrangedRect_.x;
            float fullListHeight = (float)items_.size() * listItemHeight_;
            float visibleListHeight = fullListHeight;
            if (maxVisibleItems_ > 0) visibleListHeight = min(fullListHeight, maxVisibleItems_ * listItemHeight_);
            if (windowH <= 0.0f) {   // 窗口未就绪：不做屏幕 clamp（保证命中区非空）
                listViewHeight_ = visibleListHeight;
                listMaxScroll_ = max(0.0f, fullListHeight - listViewHeight_);
                listScrollOffset_ = clamp(listScrollOffset_, 0.0f, listMaxScroll_);
                return;
            }
            float belowSpace = windowH - (arrangedRect_.y + arrangedRect_.height);
            float aboveSpace = arrangedRect_.y;
            expandUp_ = (belowSpace < visibleListHeight && aboveSpace > belowSpace);
            float avail = expandUp_ ? aboveSpace : belowSpace;
            if (avail < 0.0f) avail = 0.0f;
            if (avail < visibleListHeight) visibleListHeight = avail;
            listViewHeight_ = visibleListHeight;                 // 目标高度（不再被 render 的动画值覆盖）
            listMaxScroll_ = max(0.0f, fullListHeight - listViewHeight_);
            listScrollOffset_ = clamp(listScrollOffset_, 0.0f, listMaxScroll_);
        }

        void ExpandInternal() {
            if (expanded_ || items_.empty()) return;
            EnsureOverlayConnected();   // 按需连接全局 DrawOverlay
            expanded_ = true;
            justExpanded_ = true;
            previewStart_ = selectedIndex_;
            previewActive_ = previewSelection_;
            AcquireControlCapture();
            hoveredItemIndex_ = -1;
            pressedItemIndex_ = -1;
            pressedOnSelf_ = false;
            listScrollOffset_ = 0.0f;
            UpdateListGeometry();   // 立即算出目标几何（命中/箭头不再等于第一帧渲染后）
            InvalidateLayout();
            RequestRepaint();
            DropDownOpened();
        }

        void CollapseInternal() {
            bool wasExpanded = expanded_;
            expanded_ = false;
            if (controlCaptureActive_) {
                ReleaseControlCapture();
            }
            hoveredItemIndex_ = -1;
            pressedItemIndex_ = -1;
            pressedOnSelf_ = false;
            justExpanded_ = false;
            if (wasExpanded) {
                InvalidateLayout();
                RequestRepaint();
                DropDownClosed();
            }
        }

        std::vector<std::wstring> items_;
        std::vector<std::wstring> allItems_;
        std::vector<bool> disabledItems_;      // 按源索引（allItems_）存储
        std::vector<int> filteredToSource_;    // items_[i] 对应的 allItems_ 源索引
        std::wstring placeholder_;
        int maxVisibleItems_ = 0;
        bool editable_ = false;
        bool previewSelection_ = false;
        bool previewActive_ = false;
        int previewStart_ = -1;
        bool filterEnabled_ = false;
        std::wstring editText_;
        int caretPos_ = 0;
        bool focused_ = false;
        bool showCursor_ = true;
        float cursorBlinkTime_ = 0.0f;
        float cursorBlinkInterval_ = 0.5f;
        ComPtr<ID2D1SolidColorBrush> caretBrush_;
        int selectedIndex_;
        bool noAutoSelect_ = false;   // 显式 SetSelectedIndex(-1) 后不再自动选中第一项
        bool expanded_;
        float expandProgress_;
        Connection overlayConn_;   // 懒连接的 DrawOverlay 句柄
        int hoveredItemIndex_;
        int pressedItemIndex_;
        std::vector<float> itemHoverProgress_;
        bool pressedOnSelf_;
        bool justExpanded_;

        D2D1_COLOR_F normalBgColor_;
        D2D1_COLOR_F hoverItemColor_;
        D2D1_COLOR_F hoverBgColor_;
        D2D1_COLOR_F borderColor_;
        bool hovered_;
        float hoverProgress_;

        float listScrollOffset_;
        float listMaxScroll_;
        float listLeft_ = 0.0f, listWidth_ = 0.0f;
        float listViewHeight_;
        float listItemHeight_;

        float avgItemWidth_ = 0.0f;      // 选项文本平均宽度 → 折叠框据此定宽
        float widestItemWidth_ = 0.0f;   // 最宽选项文本 → 下拉框据此定宽（保证完整显示）
        bool itemWidthsDirty_ = true;    // 宽度缓存失效标志（数据变化才重算，避免每帧测量）

        float indicatorY_;
        float targetIndicatorY_;
        float indicatorWidth_;
        float indicatorHeightRatio_;
        float maxPopupWidth_;
        bool autoSizeToContent_;
        D2D1_COLOR_F indicatorColor_;

        float expandSpeed_;
        float hoverSpeed_;
        float indicatorSpeed_;

        bool controlCaptureActive_;
        bool expandUp_;

        ComPtr<ID2D1SolidColorBrush> bgBrush_;
        ComPtr<ID2D1SolidColorBrush> borderBrush_;
        ComPtr<ID2D1SolidColorBrush> textBrush_;
        ComPtr<ID2D1SolidColorBrush> arrowBrush_;
        ComPtr<ID2D1SolidColorBrush> listBgBrush_;
        ComPtr<ID2D1SolidColorBrush> listBorderBrush_;
        ComPtr<ID2D1SolidColorBrush> itemBgBrush_;
        ComPtr<ID2D1SolidColorBrush> itemTextBrush_;
        ComPtr<ID2D1SolidColorBrush> scrollTrackBrush_;
        ComPtr<ID2D1SolidColorBrush> scrollThumbBrush_;
        ComPtr<ID2D1SolidColorBrush> indicatorBrush_;
    };

    // ---------- 开关 ----------
    class ToggleSwitch : public UIElement {
    public:
        std::wstring_view GetStyleControlType() const override { return L"ToggleSwitch"; }
        StyleState GetStyleState() const override {
            StyleState state = UIElement::GetStyleState();
            if (isOn_) state |= StyleState::Checked | StyleState::Selected;
            if (hoverProgress_ > 0.001f) state |= StyleState::Hover;
            return state;
        }
        AccessibleRole DefaultAccessibleRole() const override { return AccessibleRole::CheckBox; }
        int  GetAccessibleToggleState() const override { return IsOn() ? 1 : 0; }   // UIA Toggle
        void AccessibilityToggle() override { SetOn(!IsOn()); }
        float DebugAnimationProgress() const override { return toggleProgress_; }
        inline static float DefaultAnimationSpeed = 9.6f;
        inline static float DefaultAnimationDuration = 0.18f;   // 一次完整开关动画时长（秒）
        inline static Color DefaultOnColor = Color::FromArgb(255, 0, 120, 212);
        inline static Color DefaultOffColor = Color::FromArgb(255, 200, 200, 200);
        inline static Color DefaultKnobColor = Color::FromArgb(255, 255, 255, 255);
        inline static float DefaultWidth = 50.0f;
        inline static float DefaultHeight = 24.0f;
        inline static float DefaultHorizontalStretchWeight = 0.0f;
        inline static float DefaultVerticalStretchWeight = 0.0f;
        inline static Color DefaultDisabledColor = Color::FromArgb(255, 224, 224, 224);

        ZSignal<bool> Toggled;

        ToggleSwitch(bool initialState = false) : isOn_(initialState), hovered_(false), hoverProgress_(0.0f), toggleProgress_(initialState ? 1.0f : 0.0f),
            onColor_(DefaultOnColor), offColor_(DefaultOffColor), knobColor_(DefaultKnobColor),
            animSpeed_(DefaultAnimationSpeed), trackWidth_(DefaultWidth), trackHeight_(DefaultHeight) {}

        void SetOn(bool on) {
            if (isOn_ != on) {
                isOn_ = on;
                auto life = lifetime_;
                animFrom_ = toggleProgress_; animT_ = 0.0f;
                Toggled(isOn_);
                if (!life->alive.load(std::memory_order_acquire)) return;
                RequestRepaint();
                AccessibilityNotifyPropertyChanged();   // UIA Toggle 变化
            }
        }
        bool IsOn() const { return isOn_; }
        void SetColors(Color on, Color off, Color knob) {
            MarkUserColor(); onColor_ = on; offColor_ = off; knobColor_ = knob;
            trackBrush_.Reset(); knobBrush_.Reset();
            if (!ThemeManager::IsApplying()) {
                SetStyleValue(StyleTokens::BackgroundFillSelected, StyleFill::Solid(on));
                SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(off));
                SetStyleValueForPart(L"knob", StyleTokens::ThumbFill, knob);
            }
            RequestRepaint();
        }
        void SetAnimationSpeed(float speed) { animSpeed_ = speed; }
        // SetSize/SetWidth/SetHeight 定义的是整个控件参与布局后的外框；
        // 无标签时外框就是轨道，带标签时文字使用轨道右侧剩余空间。
        // 需要单独调整带标签开关的轨道大小时使用 SetTrackSize。
        void SetSize(float w, float h) { width_ = w; height_ = h; InvalidateLayout(); RequestRepaint(); }
        void SetTrackSize(float w, float h) {
            trackWidth_ = max(1.0f, w);
            trackHeight_ = max(1.0f, h);
            InvalidateLayout();
            RequestRepaint();
        }
        Rect GetTrackRect() const { return trackRect_; }
        void SetIndeterminate(bool ind) { indeterminate_ = ind; animFrom_ = toggleProgress_; animT_ = 0.0f; RequestRepaint(); }
        bool IsIndeterminate() const { return indeterminate_; }
        void SetLabel(const std::wstring& text) { label_ = text; InvalidateLayout(); RequestRepaint(); }
        std::wstring GetLabel() const { return label_; }
        void SetLabelColor(Color c) {
            MarkUserColor(); labelColor_ = c.ToD2D(); labelBrush_.Reset();
            if (!ThemeManager::IsApplying()) SetStyleValue(StyleTokens::TextColor, c);
            RequestRepaint();
        }

        static void SetDefaultAnimationSpeed(float speed) { DefaultAnimationSpeed = speed; }
        static void SetDefaultColors(Color on, Color off, Color knob) { DefaultOnColor = on; DefaultOffColor = off; DefaultKnobColor = knob; }
        static void SetDefaultSize(float width, float height) { DefaultWidth = width; DefaultHeight = height; }
        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            // 轨道保持自然尺寸并垂直居中；外框由父布局按显式尺寸或自然宽度分配。
            // 不能把外框宽度直接当轨道宽度，否则带标签时会再次得到“大空胶囊”。
            const float tw = min(trackWidth_, max(0.0f, finalRect.width));
            const float th = min(trackHeight_, max(0.0f, finalRect.height));
            const float ty = finalRect.y + (finalRect.height - th) / 2.0f;
            trackRect_ = Rect(finalRect.x, ty, tw, th);
        }

        Size MeasureOverride(const Size&) override {
            float tw = trackWidth_;
            float th = trackHeight_;
            float labelW = 0.0f, labelH = 0.0f;
            if (!label_.empty()) {
                auto fmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
                ComPtr<IDWriteTextLayout> layout;
                if (fmt) FontManager::Instance().GetFactory()->CreateTextLayout(
                    label_.c_str(), (UINT32)label_.length(), fmt, 10000.0f, 100.0f, &layout);
                DWRITE_TEXT_METRICS tm{};
                if (layout) layout->GetMetrics(&tm);
                labelW = tm.width;
                labelH = tm.height;
            }
            const float naturalW = label_.empty() ? tw : tw + 6.0f + labelW;
            const float naturalH = max(th, labelH);
            return Size(width_ > 0.0f ? width_ : naturalW,
                        height_ > 0.0f ? height_ : naturalH);
        }

        void Draw(ID2D1RenderTarget* rt) override {
            if (!visible_) return;
            bool en = IsEffectivelyEnabled();
            Rect& tr = trackRect_;
            StyleSnapshot defaults;
            defaults.values[StyleTokens::BackgroundFill] = StyleFill::Solid(offColor_);
            defaults.values[StyleTokens::BackgroundFillSelected] = StyleFill::Solid(onColor_);
            defaults.values[StyleTokens::BackgroundFillDisabled] = StyleFill::Solid(DefaultDisabledColor);
            defaults.values[StyleTokens::ThumbFill] = knobColor_;
            defaults.values[StyleTokens::ThumbFillHover] = knobColor_;
            defaults.values[StyleTokens::TextColor] = Color::FromD2D(labelColor_);
            defaults.values[StyleTokens::CornerRadius] =
                StyleCorners(tr.height * 0.5f);
            defaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot style = ResolveElementStyle(
                this, L"track", GetStyleState(), defaults);
            StyleFill track = BlendStyleFill(
                style.GetFill(StyleTokens::BackgroundFill, StyleFill::Solid(offColor_)),
                style.GetFill(StyleTokens::BackgroundFillSelected, StyleFill::Solid(onColor_)),
                toggleProgress_);
            if (!en)
                track = style.GetFill(StyleTokens::BackgroundFillDisabled,
                    StyleFill::Solid(DefaultDisabledColor));
            PaintStyleFill(rt, tr,
                style.GetCorners(StyleTokens::CornerRadius,
                    StyleCorners(tr.height / 2.0f)), track,
                style.GetFloat(StyleTokens::Opacity, 1.0f));

            float knobSize = tr.height - 4 + hoverProgress_ * 2.0f;
            // movable 夹到 >=0：窗口很窄（如 SetSize(20,24)）时 (tr.width-4-knobSize) 为负 → knob 会向反方向越界
            float movable = max(0.0f, tr.width - 4 - knobSize);
            float knobX = tr.x + 2 + movable * toggleProgress_;
            Rect knobRect(knobX, tr.y + (tr.height - knobSize) / 2, knobSize, knobSize);

            StyleSnapshot knobDefaults;
            knobDefaults.values[StyleTokens::ThumbFill] = knobColor_;
            knobDefaults.values[StyleTokens::ThumbFillHover] = knobColor_;
            knobDefaults.values[StyleTokens::CornerRadius] =
                StyleCorners(knobSize * 0.5f);
            knobDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot knobStyle = ResolveElementStyle(
                this, L"knob", GetStyleState(), knobDefaults);
            StyleFill knobFill = GetStyleFillOrSolid(
                knobStyle, StyleTokens::ThumbFill, knobColor_);
            if (hoverProgress_ > 0.001f) {
                StyleFill hoverKnob = GetStyleFillOrSolid(
                    knobStyle, StyleTokens::ThumbFillHover, knobColor_);
                knobFill = BlendStyleFill(knobFill, hoverKnob, hoverProgress_);
            }
            PaintStyleFill(rt, knobRect,
                knobStyle.GetCorners(StyleTokens::CornerRadius,
                    StyleCorners(knobSize * 0.5f)),
                knobFill,
                knobStyle.GetFloat(StyleTokens::Opacity, 1.0f));

            if (!label_.empty()) {
                auto fmt = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
                D2D1_COLOR_F lc = en
                    ? style.GetColor(StyleTokens::TextColor, Color::FromD2D(labelColor_)).ToD2D()
                    : D2D1::ColorF(0.55f, 0.55f, 0.55f, 1.0f);
                if (!labelBrush_) rt->CreateSolidColorBrush(lc, labelBrush_.GetAddressOf());
                else labelBrush_->SetColor(lc);
                D2D1_RECT_F lr = D2D1::RectF(tr.x + tr.width + 6.0f, arrangedRect_.y, arrangedRect_.x + arrangedRect_.width, arrangedRect_.y + arrangedRect_.height);
                if (fmt && labelBrush_) rt->DrawText(label_.c_str(), (UINT32)label_.length(), fmt, lr, labelBrush_.Get());
            }
        }

        void UpdateAnimation(float deltaTime) override {
            // 时长驱动 ease-out（约 0.16s）：**到点精确结束**，动画一停就不再重绘。
            //   之前用指数收敛，要爬到阈值以下约需 6.2τ ≈ 0.65s，期间每帧重绘 → 用户反馈"开关好卡"。
            const float dur = AnimDuration();
            const float target = indeterminate_ ? 0.5f : (isOn_ ? 1.0f : 0.0f);
            if (!pressed_) {
                if (animT_ < dur) {
                    animT_ = min(dur, animT_ + deltaTime);
                    toggleProgress_ = animFrom_ + (target - animFrom_) * detail::EaseInOutCubic(animT_ / dur);
                }
                else toggleProgress_ = target;
            }
            const float hoverTarget = hovered_ ? 1.0f : 0.0f;
            if (hoverT_ < dur) {
                hoverT_ = min(dur, hoverT_ + deltaTime);
                hoverProgress_ = hoverFrom_ + (hoverTarget - hoverFrom_) * detail::EaseOutCubic(hoverT_ / dur);
            }
            else hoverProgress_ = hoverTarget;
            if (HasActiveAnimation()) RequestRepaint();
        }

        // animSpeed_ 保持"越大越快"的语义：把它换算成时长倍率
        float AnimDuration() const { return max(0.02f, DefaultAnimationDuration * (DefaultAnimationSpeed / max(0.001f, animSpeed_))); }

        bool HasActiveAnimation() const override {
            const float dur = AnimDuration();
            return animT_ < dur || hoverT_ < dur;
        }

        void OnMouseEnter() override { if (!IsEffectivelyEnabled()) return; hovered_ = true; hoverFrom_ = hoverProgress_; hoverT_ = 0.0f; RequestRepaint(); MouseEnter.Fire(); }
        void OnMouseLeave() override { hovered_ = false; hoverFrom_ = hoverProgress_; hoverT_ = 0.0f; RequestRepaint(); MouseLeave.Fire(); }
        void OnMouseDown(float x, float y) override {
            if (!IsEffectivelyEnabled()) return;
            indeterminate_ = false;
            pressed_ = true;
            dragMoved_ = false;
            dragStartX_ = x;
            dragStartProgress_ = toggleProgress_;
            animT_ = AnimDuration();   // 按住时冻结当前视觉，松开后再决定切换/吸附
            if (Window* w = GetWindow()) w->RequestElementCapture(this);
            else UIZSignals::ElementCaptureRequest(GetWindow(), this);
            RequestRepaint();
            MouseDown.Fire(x, y);
        }
        void OnMouseMove(float x, float y) override {
            if (pressed_) {
                const float dx = x - dragStartX_;
                if (!dragMoved_ && fabs(dx) > 2.0f) dragMoved_ = true;
                if (dragMoved_) {
                    const float knob = max(1.0f, trackRect_.height - 4.0f);
                    const float movable = max(1.0f, trackRect_.width - 4.0f - knob);
                    toggleProgress_ = clamp(dragStartProgress_ + dx / movable, 0.0f, 1.0f);
                    RequestRepaint();
                }
            }
            MouseMove.Fire(x, y);
        }
        void OnMouseUp(float x, float y) override {
            if (!pressed_) return;
            auto life = lifetime_;
            pressed_ = false;
            if (Window* w = GetWindow()) w->ReleaseElementCapture(this);
            else UIZSignals::ElementCaptureRelease(GetWindow(), this);

            if (dragMoved_) {
                const bool wantOn = toggleProgress_ >= 0.5f;
                const bool changed = (wantOn != isOn_);
                isOn_ = wantOn;
                animFrom_ = toggleProgress_;
                animT_ = 0.0f;
                if (changed) {
                    Toggled(isOn_);
                    if (!life->alive.load(std::memory_order_acquire)) return;
                    AccessibilityNotifyPropertyChanged();
                }
            }
            else {
                SetOn(!isOn_);
            }
            if (!life->alive.load(std::memory_order_acquire)) return;
            dragMoved_ = false;
            RequestRepaint();
            MouseUp.Fire(x, y);
        }
        bool IsFocusable() const override { return true; }
        void OnKeyDown(WPARAM key, LPARAM lParam) override {
            if (!IsEffectivelyEnabled()) return;
            auto life = lifetime_;
            if (key == VK_SPACE || key == VK_RETURN) {
                indeterminate_ = false;
                SetOn(!isOn_);
            }
            if (!life->alive.load(std::memory_order_acquire)) return;
            KeyDown.Fire(key, lParam);
        }

        void ReleaseDeviceResources() override {
            trackBrush_.Reset();
            knobBrush_.Reset();
            labelBrush_.Reset();
            UIElement::ReleaseDeviceResources();
        }

    private:
        bool isOn_, hovered_;
        bool pressed_ = false, dragMoved_ = false;
        float dragStartX_ = 0.0f, dragStartProgress_ = 0.0f;
        float hoverProgress_, toggleProgress_;
        Color onColor_, offColor_, knobColor_;
        float animSpeed_;
        float animFrom_ = 0.0f, animT_ = 1e9f;     // 数值动画（起值/已用时长）
        float hoverFrom_ = 0.0f, hoverT_ = 1e9f;   // 悬停动画
        bool indeterminate_ = false;
        std::wstring label_;
        D2D1_COLOR_F labelColor_ = D2D1::ColorF(0.15f, 0.15f, 0.15f, 1.0f);
        D2D1_RECT_F trackRectD2D_ = D2D1::RectF(0, 0, 0, 0);
        float trackWidth_ = DefaultWidth;
        float trackHeight_ = DefaultHeight;
        Rect trackRect_;
        ComPtr<ID2D1SolidColorBrush> trackBrush_;
        ComPtr<ID2D1SolidColorBrush> knobBrush_;
        ComPtr<ID2D1SolidColorBrush> labelBrush_;
    };


} // namespace ZufyUI
