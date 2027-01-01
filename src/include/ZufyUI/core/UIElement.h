#pragma once
#include "ZufyUI/core/CoreTypes.h"

namespace ZufyUI {

    // ---------- 基础元素 ----------
    class UIElement : public ConnectionOwner {
    public:
        UIElement() : parent_(nullptr), visible_(true), width_(0), height_(0), arrangedRect_(),
            minWidth_(0), minHeight_(0), maxWidth_(FLT_MAX), maxHeight_(FLT_MAX),
            fillWidth_(false), fillHeight_(false),
            cacheValid_(false), useCache_(true) {
            // 订阅全局字体变更：未覆盖字体的控件自动重建（随本元素的 ConnectionGroup 自动断开）
            FontManager::Instance().GlobalFontChanged.connect(
                [this]() {
                    if (!fontOverride_) OnFontChanged();
                },
                ConnectionThread::CurrentThread,
                connectionGroup_
            );
        }

        virtual ~UIElement();
        uint64_t GetElementId() const { return elementId_; }
        uint64_t GetElementGeneration() const { return elementGeneration_; }
        uint64_t GetVisualRevision() const { return visualRevision_.load(std::memory_order_acquire); }

        // ---------- 布局相关 ----------
        void InvalidateLayout();   // 定义见文件末尾（需要 Window 完整类型才能路由到所属窗口）
        // 只置"自身"布局脏（不冒泡到根、不整树路由）：元素池 / 虚拟列表"重绑"专用，
        // 避免 O(深度) 冒泡 × 可见槽位；重绘由容器负责。
        void InvalidateLayoutSelf() { measureDirty_ = true; selfArrangeDirty_ = true; }
        // 布局是否需要重算（第 2 期：两级脏位）
        bool NeedsLayout() const { return measureDirty_ || selfArrangeDirty_ || subtreeDirty_; }

        void SetMinWidth(float w) { minWidth_ = w; InvalidateLayout(); }
        void SetMinHeight(float h) { minHeight_ = h; InvalidateLayout(); }
        void SetMaxWidth(float w) { maxWidth_ = w; InvalidateLayout(); }
        void SetMaxHeight(float h) { maxHeight_ = h; InvalidateLayout(); }
        void SetMinSize(float w, float h) { minWidth_ = w; minHeight_ = h; InvalidateLayout(); }
        void SetMaxSize(float w, float h) { maxWidth_ = w; maxHeight_ = h; InvalidateLayout(); }
        float GetMinWidth() const { return minWidth_; }
        float GetMinHeight() const { return minHeight_; }
        float GetMaxWidth() const { return maxWidth_; }
        float GetMaxHeight() const { return maxHeight_; }

        void SetFillWidth(bool fill) { fillWidth_ = fill; InvalidateLayout(); }
        void SetFillHeight(bool fill) { fillHeight_ = fill; InvalidateLayout(); }
        bool GetFillWidth() const { return fillWidth_; }
        bool GetFillHeight() const { return fillHeight_; }

        void SetMargin(const Thickness& margin) { margin_ = margin; InvalidateLayout(); }
        Thickness GetMargin() const { return margin_; }
        void SetWidth(float width) { width_ = width; InvalidateLayout(); }
        void SetHeight(float height) { height_ = height; InvalidateLayout(); }
        float GetWidth() const { return width_; }
        float GetHeight() const { return height_; }

        void SetStretchWeights(float horizontal, float vertical) {
            horizontalStretchWeight_ = horizontal;
            verticalStretchWeight_ = vertical;
        }
        void SetHorizontalStretchWeight(float weight) { horizontalStretchWeight_ = weight; }
        void SetVerticalStretchWeight(float weight) { verticalStretchWeight_ = weight; }
        float GetHorizontalStretchWeight() const {
            return horizontalStretchWeight_.has_value() ? horizontalStretchWeight_.value() : GetDefaultHorizontalStretchWeight();
        }
        float GetVerticalStretchWeight() const {
            return verticalStretchWeight_.has_value() ? verticalStretchWeight_.value() : GetDefaultVerticalStretchWeight();
        }
        bool HasHorizontalStretchWeight() const { return horizontalStretchWeight_.has_value(); }   // 是否显式设置（布局分配剩余用）
        bool HasVerticalStretchWeight()   const { return verticalStretchWeight_.has_value(); }
        float GetHorizontalStretchWeightRaw() const { return horizontalStretchWeight_.has_value() ? *horizontalStretchWeight_ : 0.0f; }
        float GetVerticalStretchWeightRaw()   const { return verticalStretchWeight_.has_value()   ? *verticalStretchWeight_   : 0.0f; }

        virtual float GetDefaultHorizontalStretchWeight() const { return 0.0f; }
        virtual float GetDefaultVerticalStretchWeight() const { return 0.0f; }

        // Measure：基类统一做 DesiredSize 缓存（子类实现 MeasureOverride）
        Size Measure(const Size& avail) {
            if (!measureDirty_ && avail.width == previousAvailableSize_.width
                && avail.height == previousAvailableSize_.height) return desiredSize_;
            const double _t0 = detail::DebugEnabled() ? detail::NowMs() : 0.0;
            Size newSize = ApplyStyleTemplateMeasure(GetWindow(), this, avail, MeasureOverride(avail));
            // Min/Max 是所有元素一致的测量约束。子类若在 Arrange 阶段才夹取，
            // 父容器会先按未夹取的 desiredSize 汇总，最终出现 Card 高度算短、
            // 子项排到边框外等问题。这里统一落到 DesiredSize，父布局和 Arrange
            // 才能使用同一个尺寸契约。
            newSize.width = clamp(newSize.width, minWidth_, maxWidth_);
            newSize.height = clamp(newSize.height, minHeight_, maxHeight_);
            if (_t0 > 0.0) { dbgMeasureMs_ = detail::NowMs() - _t0; dbgMeasureCount_.fetch_add(1, std::memory_order_relaxed); }
            // 自身自然尺寸真的变了才作废缓存（祖先虽因冒泡也重测，但尺寸没变→不动缓存，避免"子变脏拖累祖先"）
            if (newSize.width != desiredSize_.width || newSize.height != desiredSize_.height)
                cacheValid_ = false;
            desiredSize_ = newSize;
            previousAvailableSize_ = avail;
            measureDirty_ = false;
            return desiredSize_;
        }
        virtual Size MeasureOverride(const Size& availableSize) = 0;
        Size GetDesiredSize() const { return desiredSize_; }
        // Non-mutating height lookup for parents that already know the final cross width.
        // Labels override this so wrapped text can be allocated correctly during Arrange
        // without clearing the child's layout-dirty state.
        virtual float MeasureHeightForWidth(float /*width*/) { return desiredSize_.height; }

        // Arrange：基类包装。
        //   selfArrangeDirty_ : 我自己要重跑 ArrangeOverride
        //   subtreeDirty_     : 我的子树里有脏节点（要跑 ArrangeOverride 才能到达）
        // 二者都不为真且矩形没变 → 整棵子树跳过；缓存只由"尺寸变化/重测"驱动，位置变化不清缓存。
        void Arrange(const Rect& finalRect) {
            const Rect styledRect = ApplyStyleTemplateArrange(
                GetWindow(), this, desiredSize_, finalRect);
            bool rectChanged = !(styledRect.x == arrangedRect_.x && styledRect.y == arrangedRect_.y
                && styledRect.width == arrangedRect_.width && styledRect.height == arrangedRect_.height);
            bool sizeChanged = (styledRect.width != arrangedRect_.width || styledRect.height != arrangedRect_.height);
            if (!selfArrangeDirty_ && !subtreeDirty_ && !rectChanged) return;
            if (rectChanged) visualRevision_.fetch_add(1, std::memory_order_acq_rel);
            // 只有父级把最终矩形压到比 desiredSize 更小时才重测（换行/压缩）。
            // 对齐产生的“小于可用空间但等于 desiredSize”的矩形不应触发重测，
            // 否则 Center/End/CrossAlign 会冲掉 Measure 缓存并导致每帧重复测量子树。
            if (styledRect.width < desiredSize_.width || styledRect.height < desiredSize_.height)
                Measure(Size(styledRect.width, styledRect.height));
            const double _a0 = detail::DebugEnabled() ? detail::NowMs() : 0.0;
            ArrangeOverride(styledRect);   // arrangedRect_ 由 ArrangeOverride（或其基类默认实现）设置，包装器不再覆盖
            if (_a0 > 0.0) { dbgArrangeMs_ = detail::NowMs() - _a0; dbgArrangeCount_.fetch_add(1, std::memory_order_relaxed); }
            selfArrangeDirty_ = false;
            subtreeDirty_ = false;
            if (sizeChanged) cacheValid_ = false;   // 只有尺寸变化才需要重建缓存（位置变化位图照 blit）
        }
        virtual void ArrangeOverride(const Rect& finalRect) { arrangedRect_ = finalRect; }
        Rect GetArrangedRect() const { return arrangedRect_; }

        // 获取 IME 候选框定位矩形（DIP 坐标）
        virtual Rect GetImeCandidateRect() const {
            return arrangedRect_;
        }
        virtual void SetCompositionText(const std::wstring& text, bool hasComposition, int cursorPos = -1) {}

        // ---------- 绘图 ----------
        virtual void Draw(ID2D1RenderTarget* rt) = 0;
        // Draw this element as a small standalone icon (used by MenuItem::icon).
        virtual void DrawAsIcon(ID2D1RenderTarget*, const Rect&) {}
        virtual void SetIconTint(Color) {}
        virtual void SetIconOpacity(float) {}

        // ---------- 子元素列表（新增） ----------
        // 更新阶段（UI 线程）预先重建"可见子元素列表"；GetChildren 在渲染阶段只做纯读取（不改树）。
        virtual void RefreshChildren() {}
        virtual const std::vector<UIElement*>& GetChildren() const { return childrenView_; }

        // ---------- 缓存相关（新增） ----------
        // 控件可重写此方法声明不使用离屏缓存（如动画频繁的控件）
        virtual bool UseCache() const { return useCache_; }
        void SetUseCache(bool use) { if (useCache_ && !use) { cacheBitmap_.Reset(); cacheValid_ = false; } useCache_ = use; }
        void InvalidateCache() { cacheBitmap_.Reset(); cacheValid_ = false; }

        // 获取元素需要应用于其子元素的裁剪矩形，返回 std::nullopt 表示不裁剪
        virtual std::optional<D2D1_RECT_F> GetClipRect() const {
            return clipRect_ ? std::optional<D2D1_RECT_F>(clipRect_->ToD2D()) : std::nullopt;
        }
        // 设置该元素子树的裁剪矩形（用于 ScrollViewer 把内容裁到视口，避免画到滚动条下）
        void SetClipRect(const std::optional<Rect>& r) { clipRect_ = r; }

        // 请求重绘（仅视觉变化）；定义见文件末尾
        void RequestRepaint();
        // 请求重绘元素内的一块已知范围。坐标与 GetArrangedRect() 相同，
        // 由窗口在 PaintPlan 中应用祖先变换/裁剪；调用方必须把该元素的
        // 全部变化（含旧范围与新范围）交给这里的并集。
        void RequestRepaint(const Rect& dirtyRect);

        // 缓存有效性标记（由 Window 管理，但为了方便检查放在这里）
        bool cacheValid_ = false;
        std::optional<Rect> clipRect_;   // 该元素子树的裁剪矩形（可选）
        ComPtr<ID2D1Bitmap1> cacheBitmap_;   // 元素缓存：device-scoped（可被另一 DC 读，跨线程渲染前提）
        // 缓存尺寸记录
        Size cacheSize_;
        // Process-wide monotonic identity; never reused after destruction.
        // PaintPlan/damage diff uses (id, generation, phase) as stable keys.
        inline static std::atomic<uint64_t> nextElementId_{ 1 };
        uint64_t elementId_ = nextElementId_.fetch_add(1, std::memory_order_relaxed);
        uint64_t elementGeneration_ = 1;
        std::atomic<uint64_t> visualRevision_{ 1 };
        // Window-managed recency for the per-element bitmap cache. These
        // fields live on the element so eviction never keeps raw pointers in
        // a separate registry that could outlive a destroyed element.
        uint64_t cacheLastVisibleFrame_ = 0;
        unsigned long long cacheLastVisibleTick_ = 0;

        // ---------- 事件 ----------
        void SetHitTestVisible(bool visible) {
            if (hitTestVisible_ == visible) return;
            hitTestVisible_ = visible;
            RequestRepaint();
        }
        bool IsHitTestVisible() const { return hitTestVisible_; }
        void SetHitShape(HitShape::Test test) {
            hitShape_ = test ? std::make_unique<HitShape::Test>(std::move(test)) : nullptr;
            RequestRepaint();
        }
        bool HasHitShape() const { return hitShape_ != nullptr; }
        bool HitShapeAccepts(float x, float y) const {
            if (!hitShape_) return true;
            const Rect& r = arrangedRect_;
            return r.width > 0.0f && r.height > 0.0f && r.Contains(x, y) &&
                (*hitShape_)(x - r.x, y - r.y, r.width, r.height);
        }
        bool HitTestAccepts(float x, float y) const {
            if (!visible_ || !hitTestVisible_ || !arrangedRect_.Contains(x, y)) return false;
            return HitShapeAccepts(x, y);
        }
        virtual UIElement* HitTest(float x, float y) {
            if (HitTestAccepts(x, y)) return this;
            return nullptr;
        }
        virtual UIElement* HitTestOverlay(float, float) { return nullptr; }

        // Passive surfaces (labels/layout containers) have no default hover
        // paint. Their root hover can still be customized by an explicit
        // StyleProvider, in which case the base implementation repaints.
        virtual bool HoverPaintRequiresProvider() const { return false; }
        bool ProviderStyleMayAffectHover() const;
        virtual void OnMouseEnter() {
            if (!HoverPaintRequiresProvider() || ProviderStyleMayAffectHover())
                RequestRepaint();
        }
        virtual void OnMouseLeave() {
            if (!HoverPaintRequiresProvider() || ProviderStyleMayAffectHover())
                RequestRepaint();
        }
        virtual void OnPointerCancel() { OnMouseLeave(); }
        virtual void OnMouseMove(float x, float y) {}
        virtual void OnMouseDown(float x, float y) {}
        virtual void OnMouseUp(float x, float y) {}
        // 右键菜单：返回 true 表示控件已自行处理（框架不再弹默认菜单）
        virtual bool OnContextMenu(float x, float y) { return false; }
        virtual void OnKeyDown(WPARAM key, LPARAM lParam) {}
        virtual void OnKeyUp(WPARAM key, LPARAM lParam) {}
        virtual void OnChar(wchar_t ch) {}
        virtual void OnFocus() {}
        virtual void OnBlur() {}
        // 统一动画：基类只推进本元素持有的原语组，值真变时才重绘；
        // 容器自行遍历子元素，不把“子树活跃”转成祖先重绘。
        virtual void UpdateAnimation(float deltaTime) {
            const bool moved = animations_.Update(deltaTime);
            OnAnimationUpdate(deltaTime);
            if (moved) RequestRepaint();
        }
        // 容器转发动画时必须走该入口：窗口会把被祖先裁剪/滚出视口的子树排除本帧动画推进。
        // 没有窗口动画帧上下文（单元测试或独立控件）时等价于直接调用 UpdateAnimation。
        void TickAnimation(float deltaTime);
        bool IsAnimationTickEligible() const;
        virtual void OnAnimationUpdate(float /*deltaTime*/) {}
        virtual bool OnMouseWheel(float deltaX, float deltaY) { return false; }
        // 滚轮路由携带窗口 DIP 坐标。默认保持旧 API；滚动容器可据此判断
        // 当前指针是否落在自己的滚动条上。
        virtual bool OnMouseWheelAt(float x, float y, float deltaX, float deltaY) {
            (void)x; (void)y;
            return OnMouseWheel(deltaX, deltaY);
        }
        virtual bool HasActiveAnimation() const { return animations_.Active(); }
        virtual void CollectExpandedComboBoxes(std::vector<ComboBox*>& list) {}

        virtual void ReleaseDeviceResources() {
            // 释放缓存资源
            cacheBitmap_.Reset();
            cacheValid_ = false;
            cachedFontValid_.store(false, std::memory_order_release);
        }
        // 递归释放自身及整棵子树的设备资源（隐藏页/设备丢失时用；基类 ReleaseDeviceResources 只释放自身）
        void ReleaseDeviceResourcesRecursive() {
            ReleaseDeviceResources();
            for (UIElement* c : GetChildren()) if (c) c->ReleaseDeviceResourcesRecursive();
        }

        // 类型判断辅助
        virtual bool IsTextInput() const { return false; }
        // 是否要自己消费 Tab 键（多行编辑器：Tab 缩进而非切换焦点）
        virtual bool AcceptsTab() const { return false; }

        // ---------- 拖放（阶段 1：接收拖入）----------
        void SetDropTargetEnabled(bool on) { dropTargetEnabled_ = on; }
        virtual bool IsDropTargetEnabled() const { return dropTargetEnabled_; }
        virtual DWORD GetAllowedDropEffects() const { return DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK; }
        // 拖放虚函数：不重写则触发同名信号（也可直接连 DragEnter/DragOver/DragLeave/Drop）
        virtual void  OnDragEnter(DragEventArgs& e) { DragEnter(e); }
        virtual void  OnDragOver (DragEventArgs& e) { DragOver(e); }
        virtual void  OnDragLeave(DragEventArgs& e) { DragLeave(e); }
        virtual DWORD OnDrop     (DragEventArgs& e) { Drop(e); return e.effect; }
        ZSignal<DragEventArgs&> DragEnter, DragOver, DragLeave, Drop;
        bool dropTargetEnabled_ = false;

        virtual D2D1::Matrix3x2F GetChildRenderTransform(UIElement* child) const {
            return D2D1::Matrix3x2F::Identity();
        }

        // 在 UIElement 类内（public 或 protected）
        template<typename T>
        static void ConvergeValue(T& value, const T& target, float epsilon = 0.001f) {
            if (fabs(value - target) < epsilon) {
                value = target;
            }
        }

        // 控件持有 FloatAnimation/ColorAnimation 后，构造时把它加入本组。
        AnimationGroup& Animations() { return animations_; }
        const AnimationGroup& Animations() const { return animations_; }

        // ---------- 事件信号 ----------
        ZSignal<> MouseEnter;
        ZSignal<> MouseLeave;
        ZSignal<float, float> MouseMove;
        ZSignal<float, float> MouseDown;
        ZSignal<float, float> MouseUp;
        ZSignal<WPARAM, LPARAM> KeyDown;
        ZSignal<WPARAM, LPARAM> KeyUp;
        ZSignal<wchar_t> Char;
        ZSignal<> Focused;
        ZSignal<> Blurred;

        virtual bool IsFocusable() const { return false; }
        // Optional escape hatch for pointer-only custom controls hosted by data views.
        // Defaults to focusability, which covers Button/TextBox/CheckBox/ComboBox/etc.
        virtual bool IsPointerInteractive() const { return IsFocusable(); }
        void SetTabStop(bool stop) { tabStop_ = stop; }
        bool IsTabStop() const { return tabStop_; }
        void SetTabIndex(int index) { tabIndex_ = index; }
        int GetTabIndex() const { return tabIndex_; }
        void SetFocusScope(uint64_t scope) { focusScope_ = scope; }
        uint64_t GetFocusScope() const { return focusScope_; }

        // 窗口标题变化时通知（自定义标题栏元素可重写以同步显示；默认无操作）
        virtual void SetWindowTitle(const std::wstring&) {}
        // 最大化/还原状态变化时通知（自定义标题栏用它刷新“最大化/还原”字形；
        // 不能只在绘制时读 IsZoomed：标题栏/按钮有缓存，系统最大化后不一定自动重画）。
        virtual void OnWindowMaximizeChanged(bool) {}
        // 窗口图标下发给“非参与布局”的窗口级控件（如 TitleBar 显示的应用图标）
        virtual void SetWindowIconFromHICON(HICON) {}
        virtual void SetTitleTextVisible(bool) {}   // 自定义标题栏是否显示标题文字（默认无操作；TitleBar 覆盖）

        // ---------- 父子关系 ----------
        // 定义见文件末尾（需要 Window 完整类型：脱离父级时要清掉窗口侧持有的裸指针）
        void SetParent(UIElement* parent);
        UIElement* GetParent() const { return parent_; }
        void MarkChildrenDirty() { childrenDirty_ = true; }   // 子元素列表变化时手动置脏（如 PageHost 的动画状态）

        // 所属窗口（挂载到窗口的树后由框架设置；未挂载或窗口已销毁时返回 nullptr）
        // 说明：内部用“窗口 id”而非裸指针保存归属，窗口销毁后查找返回 nullptr，
        //       从根本上避免“元素持有已销毁窗口指针”导致的悬垂崩溃。
        Window* GetWindow() const;
        static int WindowIdOf(Window* w);
        // 把“所属窗口”沿子树传播：默认递归自己的子元素（重写者请自行递归，或调用基类）
        virtual void AttachWindowRecursive(Window* w) {
            windowId_.store(WindowIdOf(w));
            for (auto* c : GetChildren()) if (c) c->AttachWindowRecursive(w);
        }
        void SetVisible(bool visible) {
            if (visible_ != visible) {
                visible_ = visible;
                if (!visible_) {
                    cacheBitmap_.Reset();
                    cacheValid_ = false;
                    ReleaseFocusInSubtree();
                }
                OnVisibilityChanged(visible);
                InvalidateLayout();
            }
        }
        // 设置可见性但不触发布局失效：仅供 Arrange 内部使用，避免布局过程中再次标脏导致布局循环
        void SetVisibleNoInvalidate(bool visible) {
            if (visible_ != visible) {
                visible_ = visible;
                if (!visible_) {
                    cacheBitmap_.Reset();
                    cacheValid_ = false;
                    ReleaseFocusInSubtree();
                }
                OnVisibilityChanged(visible);
            }
        }
        // 可见性变化钩子：展开类控件（如 ComboBox）应在隐藏时收起自身弹层
        virtual void OnVisibilityChanged(bool /*visible*/) {}
        bool IsVisible() const { return visible_; }
        void SetContextMenu(std::shared_ptr<Menu> menu) { contextMenu_ = menu; }
        std::shared_ptr<Menu> GetContextMenu() const { return contextMenu_; }
        // 动态菜单工厂：每次弹出时现搭（可依据当前状态）；优先于固定菜单
        void SetContextMenuFactory(std::function<std::shared_ptr<Menu>()> f) { contextMenuFactory_ = std::move(f); }
        std::shared_ptr<Menu> BuildContextMenu() const {
            if (contextMenuFactory_) return contextMenuFactory_();
            return contextMenu_;
        }
        void SetContextMenuEnabled(bool on) { contextMenuEnabled_ = on; }
        bool IsContextMenuEnabled() const { return contextMenuEnabled_; }
        // 设置出血尺寸（单位：DIP），影响缓存大小和贴图偏移
        void SetBleed(float bleed) { bleed_ = max(0.0f, bleed); }
        float GetBleed() const { return bleed_; }

        // ---------- 布局参与 / 绘制时机 ----------
        // Normal：参与布局（默认，现有行为）。
        // DrawBeforeLayout：不参与布局；在正常布局树绘制之前单独绘制（位置由设置者直接给）。
        // DrawAfterLayout：不参与布局；在正常布局树绘制之后、覆盖层之前单独绘制。
        enum class LayoutParticipation { Normal, DrawBeforeLayout, DrawAfterLayout };
        void SetLayoutParticipation(LayoutParticipation p) {
            if (layoutParticipation_ != p) { layoutParticipation_ = p; InvalidateLayout(); RequestRepaint(); }
        }
        LayoutParticipation GetLayoutParticipation() const { return layoutParticipation_; }
        bool ParticipatesInLayout() const { return layoutParticipation_ == LayoutParticipation::Normal; }

        // ---------- 拖动区域（供 Window 收集 → WM_NCHITTEST 返回 HTCAPTION）----------
        void SetDraggable(bool on) { draggableWhole_ = on; if (on) dragRegion_ = Rect(); }
        void SetDragRegion(const Rect& localRect) { dragRegion_ = localRect; draggableWhole_ = false; }
        void ClearDragRegion() { draggableWhole_ = false; dragRegion_ = Rect(); }
        bool HasDragRegion() const { return draggableWhole_ || dragRegion_.width > 0.0f; }
        Rect GetDragRegion() const {
            if (draggableWhole_) return arrangedRect_;
            return Rect(arrangedRect_.x + dragRegion_.x, arrangedRect_.y + dragRegion_.y,
                dragRegion_.width, dragRegion_.height);
        }
        bool IsPointInDragRegion(float x, float y) const {
            if (!visible_ || !HasDragRegion()) return false;
            return GetDragRegion().Contains(x, y);
        }
        // 收集自身拖动区域到 out（客户坐标，DIP）；Window 递归调用（用 GetChildren 遍历）
        virtual void CollectDragRegions(std::vector<Rect>& out) const {
            if (visible_ && HasDragRegion()) out.push_back(GetDragRegion());
        }

        // 非客户区命中覆盖：自定义标题栏把按钮报告为 HTMINBUTTON/HTMAXBUTTON/HTCLOSE，
        // 从而启用系统行为（核心是“最大化按钮悬浮出现 Snap Layouts”由资源管理器渲染）。返回 0 表示不用。
        virtual int NonClientHitTest(float /*x*/, float /*y*/) const { return 0; }
        // 非客户区按钮的按下视觉（由 Window 在 WM_NCLBUTTON* 时调用）
        virtual void SetNonClientButtonPressed(int /*hit*/, bool /*pressed*/) {}

        // ---------- 禁用态 ----------
        void SetEnabled(bool enabled) {
            if (enabled_ != enabled) {
                enabled_ = enabled;
                cacheValid_ = false;
                if (!enabled_) ReleaseFocusInSubtree();
                RequestRepaint();
                RefreshPointerCursor();
            }
        }
        bool IsEnabled() const { return enabled_; }
        // 考虑父链的实际可用性
        bool IsEffectivelyEnabled() const {
            const UIElement* p = this;
            while (p) { if (!p->enabled_) return false; p = p->parent_; }
            return true;
        }

        // ---------- 悬停提示 ----------
        void SetToolTip(const std::wstring& text) { tooltip_ = text; }
        virtual std::wstring GetToolTip() const { return tooltip_; }
        void SetRichToolTip(const std::wstring& title, const std::wstring& description) {
            tooltip_ = title;
            tooltipDescription_ = description;
        }
        void SetToolTipDescription(const std::wstring& description) {
            tooltipDescription_ = description;
        }
        const std::wstring& GetToolTipDescription() const { return tooltipDescription_; }
        void SetFlyout(std::shared_ptr<Flyout> value);
        std::shared_ptr<Flyout> GetFlyout() const { return flyout_; }
        void SetRichToolTip(const RichToolTip& options);
        void ClearRichToolTip();
        bool HasRichToolTip() const { return richTip_ != nullptr; }

        // ---------- 光标 ----------
        // 控件在 OnMouseMove 里调 SetCursor 时记录"期望光标"（成员函数吞掉 Win32 ::SetCursor），
        // 由 Window::WM_SETCURSOR 按当前悬停元素回设 —— 避免 DefWindowProc 每次鼠标移动都重置成类箭头导致闪烁。
        void SetCursor(HCURSOR c) { desiredCursor_ = c; ::SetCursor(c); }
        HCURSOR GetDesiredCursor() const { return desiredCursor_; }
        void SetPointerCursors(HCURSOR normal, HCURSOR pressed, HCURSOR disabled) {
            normalPointer_ = normal; pressedPointer_ = pressed; disabledPointer_ = disabled;
            RefreshPointerCursor();
        }
        HCURSOR GetPointerCursor(bool pressed) const {
            if (!IsEffectivelyEnabled()) return disabledPointer_ ? disabledPointer_ : LoadCursor(nullptr, IDC_ARROW);
            if (pressed && pressedPointer_) return pressedPointer_;
            if (normalPointer_) return normalPointer_;
            if (IsTextInput()) return LoadCursor(nullptr, IDC_IBEAM);
            return desiredCursor_ ? desiredCursor_ : LoadCursor(nullptr, IDC_ARROW);
        }
        virtual HCURSOR GetPointerCursorAt(float x, float y, bool pressed) const {
            (void)x; (void)y;
            return GetPointerCursor(pressed);
        }
        void RefreshPointerCursor();

        // ---------- 无障碍（UIA，默认开启；映射见 core/WindowAccessibility.inl）----------
        void SetAccessibleName(const std::wstring& n) { accessibleName_ = n; AccessibilityNotifyPropertyChanged(); }
        std::wstring GetAccessibleName() const { return accessibleName_.empty() ? DefaultAccessibleName() : accessibleName_; }
        void SetAccessibleDescription(const std::wstring& d) { accessibleDesc_ = d; }
        const std::wstring& GetAccessibleDescription() const { return accessibleDesc_; }
        void SetAutomationId(const std::wstring& id) { automationId_ = id; }
        const std::wstring& GetAutomationId() const { return automationId_; }
        // 每个元素都有可区分的 AutomationId：应用设置优先，否则自动分配（如 "e123"），便于自动化/调试定位
        // 每个元素都有可读的 AutomationId；未显式设置则按所属窗口自动编号（"e123"）。
        // 定义在文件后部（需要 Window 完整类型，才能取每窗口计数器）。
        std::wstring GetAutomationIdOrAuto() const;
        void SetAccessibleRole(AccessibleRole r) { accessRole_ = r; }
        virtual AccessibleRole GetAccessibleRole() const { return accessRole_ != AccessibleRole::None ? accessRole_ : DefaultAccessibleRole(); }
        virtual std::wstring DefaultAccessibleName() const { return std::wstring(); }     // 子类覆写：默认名称
        virtual AccessibleRole DefaultAccessibleRole() const { return AccessibleRole::None; }
        virtual bool IsAccessibilityIgnored() const { return !visible_; }                 // 隐藏/纯装饰节点不进无障碍树
        std::vector<UIElement*> GetAccessibleChildren() const {
            std::vector<UIElement*> out;
            for (UIElement* c : GetChildren()) if (c && !c->IsAccessibilityIgnored()) out.push_back(c);
            return out;
        }
        // 无障碍 Pattern（子类按需覆写；返回 -1 / 空 表示不支持）
        virtual void AccessibilityInvoke() {}                              // IInvokeProvider
        virtual std::wstring GetAccessibleValue() const { return std::wstring(); }   // IValueProvider
        virtual void SetAccessibleValue(const std::wstring&) {}
        virtual bool IsAccessibleReadOnly() const { return true; }
        virtual int  GetAccessibleToggleState() const { return -1; }       // IToggleProvider：0=off 1=on 2=indeterminate
        virtual void AccessibilityToggle() {}
        virtual int  GetAccessibleExpandState() const { return -1; }       // IExpandCollapseProvider：0=collapsed 1=expanded 2=leaf
        virtual void AccessibilityExpand() {}
        virtual void AccessibilityCollapse() {}
        virtual double GetAccessibleRangeValue() const { return 0.0; }     // IRangeValueProvider
        virtual void   SetAccessibleRangeValue(double) {}
        virtual double GetAccessibleRangeMin() const { return 0.0; }
        virtual double GetAccessibleRangeMax() const { return 0.0; }
        virtual double GetAccessibleRangeStep() const { return 0.0; }

        void AccessibilityNotifyFocus();             // 定义在 core/WindowAccessibility.inl（需 UIA）
        void AccessibilityNotifyPropertyChanged();
        void AccessibilityNotifyStructureChanged();

        // ---------- 调试计数 / 缓存信息 ----------
        unsigned long long DebugMeasureCount() const { return dbgMeasureCount_.load(std::memory_order_relaxed); }
        unsigned long long DebugArrangeCount() const { return dbgArrangeCount_.load(std::memory_order_relaxed); }
        unsigned long long DebugRepaintCount() const { return dbgRepaintCount_.load(std::memory_order_relaxed); }
        bool DebugCacheValid() const { return cacheValid_; }
        size_t DebugCacheBytes() const {
            if (!cacheValid_ || !cacheBitmap_) return 0;
            D2D1_SIZE_U s = cacheBitmap_->GetPixelSize();
            return (size_t)s.width * (size_t)s.height * 4u;
        }
        // 脏标志
        bool DebugMeasureDirty() const { return measureDirty_; }
        bool DebugSelfArrangeDirty() const { return selfArrangeDirty_; }
        bool DebugSubtreeDirty() const { return subtreeDirty_; }
        bool DebugChildrenDirty() const { return childrenDirty_; }
        // 上帧耗时（仅 DebugEnabled 时更新）
        double DebugMeasureMs() const { return dbgMeasureMs_; }
        double DebugArrangeMs() const { return dbgArrangeMs_; }
        double DebugDrawMs() const { return dbgDrawMs_; }
        unsigned long long DebugDrawCount() const { return dbgDrawCount_.load(std::memory_order_relaxed); }
        void DebugResetCounters() {
            dbgMeasureCount_.store(0, std::memory_order_relaxed);
            dbgArrangeCount_.store(0, std::memory_order_relaxed);
            dbgRepaintCount_.store(0, std::memory_order_relaxed);
            dbgDrawCount_.store(0, std::memory_order_relaxed);
        }
        void DebugRecordDrawTime(double ms) { if (detail::DebugEnabled()) { dbgDrawMs_ = ms; dbgDrawCount_.fetch_add(1, std::memory_order_relaxed); } }
        virtual float DebugAnimationProgress() const { return 0.0f; }   // 动画进度 [0,1]（控件覆写）
        bool DebugFocused() const;
        bool DebugHovered() const;
        bool DebugPressed() const;

        // ---------- 阴影（默认关闭；元素设置，Window 合成进缓存）----------
        void SetShadow(bool enable) { shadowEnabled_ = enable; cacheValid_ = false; RequestRepaint(); }
        void SetShadowMode(ShadowMode mode) { shadowMode_ = mode; cacheValid_ = false; RequestRepaint(); }
        ShadowMode GetShadowMode() const { return shadowMode_; }
        virtual bool DrawsOwnShadow() const { return false; }
        // 主题：该元素颜色是否由主题管理。应用调用任何“设颜色”接口后置 false → 主题套用会跳过它（实例显式色优先）。
        bool IsThemeManaged() const { return themeManaged_; }
        void SetThemeManaged(bool on) { themeManaged_ = on; }
        // “用户显式设色”统一入口：在各 Set*Color 里调用。主题正在套用时不视为用户设色（否则会被自己的套用误标）。
        void MarkUserColor() { if (!ThemeManager::IsApplying()) themeManaged_ = false; }

        // ---------- StyleProvider：资源 / 模板 / 状态 ----------
        virtual std::wstring_view GetStyleControlType() const { return L"Element"; }
        virtual StyleState GetStyleState() const;

        void AddStyleClass(std::wstring name) {
            if (name.empty()) return;
            if (std::find(styleClasses_.begin(), styleClasses_.end(), name) == styleClasses_.end()) {
                styleClasses_.push_back(std::move(name));
                InvalidateStyle();
            }
        }
        void RemoveStyleClass(const std::wstring& name) {
            auto it = std::find(styleClasses_.begin(), styleClasses_.end(), name);
            if (it != styleClasses_.end()) {
                styleClasses_.erase(it);
                InvalidateStyle();
            }
        }
        void ClearStyleClasses() {
            if (!styleClasses_.empty()) {
                styleClasses_.clear();
                InvalidateStyle();
            }
        }
        bool HasStyleClass(const std::wstring& name) const {
            return std::find(styleClasses_.begin(), styleClasses_.end(), name) != styleClasses_.end();
        }
        const std::vector<std::wstring>& GetStyleClasses() const { return styleClasses_; }

        void SetStyleValue(uint64_t key, StyleValue value) {
            styleValues_[key] = std::move(value);
            InvalidateStyle();
        }
        void SetStyleValueForPart(const std::wstring& part, uint64_t key, StyleValue value) {
            stylePartValues_[part][key] = std::move(value);
            InvalidateStyle();
        }
        void SetSurfaceOpacity(float opacity) {
            SetStyleValue(StyleTokens::SurfaceOpacity, clamp(opacity, 0.0f, 1.0f));
        }
        void ClearSurfaceOpacity() { ClearStyleValue(StyleTokens::SurfaceOpacity); }
        void ClearStyleValue(uint64_t key) {
            if (styleValues_.erase(key)) InvalidateStyle();
        }
        void ClearStyleValuesForPart(const std::wstring& part) {
            if (stylePartValues_.erase(part)) InvalidateStyle();
        }
        void ClearStyleValues() {
            if (!styleValues_.empty() || !stylePartValues_.empty()) {
                styleValues_.clear();
                stylePartValues_.clear();
                InvalidateStyle();
            }
        }
        void ResetStyle() { ClearStyleValues(); ClearStyleClasses(); }
        StyleValueOrigin GetStyleValueOrigin(uint64_t key) const {
            return styleValues_.find(key) == styleValues_.end()
                ? StyleValueOrigin::Default : StyleValueOrigin::Element;
        }
        StyleValueOrigin GetStyleValueOriginForPart(const std::wstring& part, uint64_t key) const {
            auto it = stylePartValues_.find(part);
            return it != stylePartValues_.end() && it->second.find(key) != it->second.end()
                ? StyleValueOrigin::Part : StyleValueOrigin::Default;
        }
        const std::unordered_map<uint64_t, StyleValue>& GetStyleValues() const { return styleValues_; }
        const std::unordered_map<uint64_t, StyleValue>* GetStyleValuesForPart(
            const std::wstring& part) const {
            auto it = stylePartValues_.find(part);
            return it == stylePartValues_.end() ? nullptr : &it->second;
        }
        void InvalidateStyle() {
            styleElementRevision_.fetch_add(1, std::memory_order_acq_rel);
            cacheValid_ = false;
            InvalidateLayout();
            RequestRepaint();
        }
        uint64_t GetStyleRevision() const {
            return styleElementRevision_.load(std::memory_order_acquire);
        }
        uint64_t GetStyleIdentity() const { return styleIdentity_; }

        bool HasShadow() const { return shadowEnabled_; }
        // 阴影色同样由主题管理（ThemeRole::Shadow）；应用显式设过色则不再被主题覆盖
        inline static D2D1_COLOR_F DefaultShadowColor = D2D1::ColorF(0.0f, 0.0f, 0.02f, 0.42f);
        static void SetDefaultShadowColor(Color c) { DefaultShadowColor = c.ToD2D(); }
        void SetShadowColor(Color c) { MarkUserColor(); shadowColor_ = c.ToD2D(); cacheValid_ = false; RequestRepaint(); }
        void SetShadowBlur(float blur) { shadowBlur_ = max(0.0f, blur); cacheValid_ = false; RequestRepaint(); }
        void SetShadowOffset(float x, float y) { shadowOffsetX_ = x; shadowOffsetY_ = y; cacheValid_ = false; RequestRepaint(); }
        void SetShadowCornerRadius(float r) { shadowCornerRadius_ = r; cacheValid_ = false; RequestRepaint(); }
        D2D1_COLOR_F GetShadowColor() const { return shadowColor_; }
        float GetShadowBlur() const { return shadowBlur_; }
        float GetShadowOffsetX() const { return shadowOffsetX_; }
        float GetShadowOffsetY() const { return shadowOffsetY_; }
        float GetShadowCornerRadius() const { return shadowCornerRadius_; }
        float GetShadowExtent() const {
            return shadowEnabled_ ? (shadowBlur_ * 2.0f + max(fabs(shadowOffsetX_), fabs(shadowOffsetY_))) : 0.0f;
        }
        bool enabled_ = true;
        bool hitTestVisible_ = true;
        std::unique_ptr<HitShape::Test> hitShape_;
        std::wstring tooltip_;
        std::wstring tooltipDescription_;
        std::shared_ptr<Flyout> flyout_;
        std::shared_ptr<Flyout> richTip_;
        std::function<bool(FlyoutTrigger)> flyoutInput_;
        std::function<bool(FlyoutTrigger)> richTipInput_;
        friend class Flyout;
        friend class Window;
        HCURSOR desiredCursor_ = nullptr;   // 控件最近一次请求的光标（见 SetCursor / WM_SETCURSOR）
        HCURSOR normalPointer_ = nullptr, pressedPointer_ = nullptr, disabledPointer_ = nullptr;
        std::wstring accessibleName_, accessibleDesc_, automationId_;   // 无障碍属性
        AccessibleRole accessRole_ = AccessibleRole::None;
        mutable unsigned accessibleAutoId_ = 0;   // 自动区分的 AutomationId 编号
        // ---------- 调试计数（仅 DebugEnabled 时累加；开销可忽略）----------
        mutable std::atomic<unsigned long long> dbgMeasureCount_{ 0 }, dbgArrangeCount_{ 0 }, dbgRepaintCount_{ 0 }, dbgDrawCount_{ 0 };
        mutable double dbgMeasureMs_ = 0.0, dbgArrangeMs_ = 0.0, dbgDrawMs_ = 0.0;
        bool shadowEnabled_ = false;
        ShadowMode shadowMode_ = ShadowMode::Outer;
        bool themeManaged_ = true;   // 主题是否管理该元素颜色（应用设过色 → false）
        D2D1_COLOR_F shadowColor_ = DefaultShadowColor;
        float shadowBlur_ = 10.0f;
        float shadowOffsetX_ = 0.0f;
        float shadowOffsetY_ = 3.0f;
        float shadowCornerRadius_ = -1.0f;

        // 缓存内容实际绘制的原点（相对于缓存位图左上角）
        float cacheOriginX_ = 0.0f;
        float cacheOriginY_ = 0.0f;

        // ---------- 字体接口 ----------
        // 全局字体控制（转发到 FontManager）
        static void SetGlobalFont(const FontSpec& spec) { FontManager::Instance().SetGlobalFont(spec); }
        static void SetGlobalFontFamily(const std::wstring& family) {
            FontSpec s = FontManager::Instance().GetGlobalFont();
            s.familyName = family;
            FontManager::Instance().SetGlobalFont(s);
        }
        static void SetGlobalFontSize(float size) {
            FontSpec s = FontManager::Instance().GetGlobalFont();
            s.size = size;
            FontManager::Instance().SetGlobalFont(s);
        }
        static FontSpec GetGlobalFont() { return FontManager::Instance().GetGlobalFont(); }

        // 实例级字体覆盖
        virtual void SetFont(const FontSpec& spec) {
            StoreFontOverride(std::optional<FontSpec>(spec));   // ͬ����д fontOverride_ + ʧЧ���棨������ Window ֮��
            InvalidateLayout();
            RequestRepaint();
        }
        void SetFontFamily(const std::wstring& family) {
            FontSpec spec = GetEffectiveFontSpec();
            spec.familyName = family;
            SetFont(spec);
        }
        void SetFontSize(float size) {
            FontSpec spec = GetEffectiveFontSpec();
            spec.size = size;
            SetFont(spec);
        }
        void SetFontWeight(DWRITE_FONT_WEIGHT weight) {
            FontSpec spec = GetEffectiveFontSpec();
            spec.weight = weight;
            SetFont(spec);
        }
        virtual void ClearFont() {
            StoreFontOverride(std::nullopt);
            InvalidateLayout();
            RequestRepaint();
        }
        bool HasFontOverride() const { return fontOverride_.has_value(); }
        // 定义在 Window 之后：写 fontOverride_（含 std::wstring）需与绘制读取（GetEffectiveFontSpec）串行
        void StoreFontOverride(const std::optional<FontSpec>& spec);

        // 子类可重写：返回该类型的默认字体（例如 Label 用 16，TextBox 用 14）
        virtual std::optional<FontSpec> GetTypeDefaultFont() const { return std::nullopt; }

        // 字体解析链：实例覆盖 → 类型默认 → Provider 字体 → 全局默认
        virtual FontSpec GetEffectiveFontSpec() const;

        // 获取共享的 IDWriteTextFormat：缓存命中走无锁快路径；未命中才在锁内解析一次（FontManager 返回的 Format 永不淘汰）。
        IDWriteTextFormat* GetFontFormat() const {
            if (cachedFontValid_.load(std::memory_order_acquire)) return cachedFontFormat_;
            return GetFontFormatCached();   // 未命中：定义在 Window 之后（需 LockRender）
        }
        // 需持 renderLock_（未挂载时无需）：写指针 + release 发布有效位
        IDWriteTextFormat* EnsureFontCache() const {
            cachedFontFormat_ = FontManager::Instance().GetFormat(GetEffectiveFontSpec());
            cachedFontValid_.store(true, std::memory_order_release);
            return cachedFontFormat_;
        }
        // 定义在 Window 之后：未命中时需持 renderLock_ 再解析
        IDWriteTextFormat* GetFontFormatCached() const;
        void InvalidateFontCache();   // 加锁失效缓存（定义在 Window 之后）
        // 定义在 Window 之后：拿到本元素所属窗口的 renderLock_（未挂载时返回空锁）。容器改自身数据(树/过渡态)时用它串行绘制读取。
        std::unique_lock<std::recursive_mutex> GuardRender() const;

        // 字体变化时的回调（默认：失效缓存 + 重新布局）
        virtual void OnFontChanged() {
            InvalidateFontCache();
            InvalidateLayout();
            RequestRepaint();
        }

    protected:
        friend class detail::WindowDropTarget;
        struct LifetimeState { std::atomic<bool> alive{ true }; };
        // A UI element has exactly one owner. Detached, unparented elements may be
        // adopted only when doing so cannot create a parent/descendant cycle.
        bool CanAdoptChild(const UIElement* child) const {
            if (!child || child->parent_ || child->GetWindow()) return false;
            for (const UIElement* ancestor = this; ancestor; ancestor = ancestor->parent_)
                if (ancestor == child) return false;
            return true;
        }
        void ReleaseFocusInSubtree();
        std::shared_ptr<LifetimeState> lifetime_ = std::make_shared<LifetimeState>();
        float bleed_ = 4.0f;  // 离屏缓存出血尺寸（四周额外空间）
        UIElement* parent_;
        bool visible_;
        bool tabStop_ = true;
        int tabIndex_ = 0;
        uint64_t focusScope_ = 0;
        Thickness margin_;
        float width_;
        float height_;
        Rect arrangedRect_;
        float minWidth_, minHeight_, maxWidth_, maxHeight_;
        bool fillWidth_, fillHeight_;
        Size desiredSize_{};                                  // Measure 输出（DesiredSize 缓存）
        Size previousAvailableSize_{ -1.0f, -1.0f };          // 上轮测量可用的尺寸
        bool measureDirty_ = true;
        bool selfArrangeDirty_ = true;    // 自身需要重跑 ArrangeOverride
        bool subtreeDirty_ = false;       // 子树里有脏节点（需跑 ArrangeOverride 到达）
        std::shared_ptr<Menu> contextMenu_;
        std::function<std::shared_ptr<Menu>()> contextMenuFactory_;
        bool contextMenuEnabled_ = true;
        std::optional<float> horizontalStretchWeight_;
        std::optional<float> verticalStretchWeight_;

        LayoutParticipation layoutParticipation_ = LayoutParticipation::Normal;
        bool draggableWhole_ = false;
        Rect dragRegion_{ 0, 0, 0, 0 };

        AnimationGroup animations_;

        bool useCache_; // 默认 true，可被重写
        std::atomic<int> windowId_{ 0 };  // 所属窗口 id（0 表示未挂载）；用 id 而非裸指针，避免窗口销毁后悬垂
        mutable std::vector<UIElement*> childrenView_; // GetChildren 复用的视图缓冲，避免每帧分配
        mutable bool childrenDirty_ = true;            // 子元素列表变了才重建 childrenView_（由 SetParent 置脏）

        // ---------- 字体相关成员 ----------
        // 事件驱动缓存：cachedFontFormat_ 只在持 renderLock_（或未挂载）时写一次；
        // cachedFontValid_ 用 release/acquire 发布。Draw/Measure 走无锁快路径 → 不再每次拷贝 wstring + 哈希。
        std::optional<FontSpec> fontOverride_;
        mutable IDWriteTextFormat* cachedFontFormat_ = nullptr;
        mutable std::atomic<bool> cachedFontValid_{ false };
        std::vector<std::wstring> styleClasses_;
        std::unordered_map<uint64_t, StyleValue> styleValues_;
        std::unordered_map<std::wstring, std::unordered_map<uint64_t, StyleValue>> stylePartValues_;
        std::atomic<uint64_t> styleElementRevision_{ 1 };
        static uint64_t NextStyleIdentity() {
            static std::atomic<uint64_t> next{ 1 };
            return next.fetch_add(1, std::memory_order_relaxed);
        }
        uint64_t styleIdentity_ = NextStyleIdentity();
    };


} // namespace ZufyUI
