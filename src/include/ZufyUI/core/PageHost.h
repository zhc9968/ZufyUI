#pragma once
#include "ZufyUI/core/Layouts.h"

namespace ZufyUI {


    // ---------- 页面宿主（PageHost） ----------
    class PageHost : public UIElement {
    public:
        bool HoverPaintRequiresProvider() const override { return true; }
        enum class TransitionDirection { Left, Right, Up, Down };
        // 过渡缓动曲线：Linear=匀速；EaseInOut=缓入缓出（默认，像指示器那种平滑）；EaseOut=缓出
        enum class TransitionEasing { Linear, EaseInOut, EaseOut };
        inline static float DefaultHorizontalStretchWeight = 1.0f;
        inline static float DefaultVerticalStretchWeight = 1.0f;

        PageHost() : currentIndex_(-1), animating_(false), animProgress_(0.0f),
            fromIndex_(-1), toIndex_(-1), direction_(TransitionDirection::Left),
            animDuration_(0.3f) {
            width_ = 0; height_ = 0;
            minWidth_ = 100.0f;
            minHeight_ = 100.0f;
            fillWidth_ = true;
            fillHeight_ = true;
        }
        ~PageHost() override {
            CancelHiddenReleaseTimers();
            for (auto& page : pages_)
                if (page && page->GetParent() == this) page->SetParent(nullptr);
        }

        void AddPage(std::shared_ptr<Page> page) {
            auto _rg = GuardRender();
            if (!CanAdoptChild(page.get())) return;
            pages_.push_back(page);
            hiddenAt_.push_back(0.0);
            hiddenReleaseTokens_.push_back(0);
            page->SetParent(this);
            if (currentIndex_ == -1) currentIndex_ = 0;
            SyncPages();
            InvalidateLayout();
        }
        void RemovePage(int index) {
            auto _rg = GuardRender();
            if (index < 0 || index >= (int)pages_.size()) return;
            if (pages_[(size_t)index] && pages_[(size_t)index]->GetParent() == this)
                pages_[(size_t)index]->SetParent(nullptr);
            const bool wasAnimating = animating_;
            int oldFrom = fromIndex_, oldTo = toIndex_;
            CancelHiddenReleaseTimers();
            pages_.erase(pages_.begin() + index);
            if (index < (int)hiddenAt_.size()) hiddenAt_.erase(hiddenAt_.begin() + index);
            hiddenReleaseTokens_.assign(pages_.size(), 0);
            if (pages_.empty()) {
                currentIndex_ = -1;
                animating_ = false; fromIndex_ = toIndex_ = -1; animProgress_ = 0.0f;
            } else {
                if (currentIndex_ > index) currentIndex_--;
                else if (currentIndex_ == index) currentIndex_ = min(index, (int)pages_.size() - 1);
                if (wasAnimating) {
                    auto adjust = [index](int& i) { if (i > index) --i; else if (i == index) i = -1; };
                    adjust(oldFrom); adjust(oldTo);
                    if (oldFrom < 0 || oldTo < 0 || oldFrom == oldTo || oldFrom >= (int)pages_.size() || oldTo >= (int)pages_.size()) {
                        animating_ = false; fromIndex_ = toIndex_ = -1; animProgress_ = 0.0f;
                    } else {
                        fromIndex_ = oldFrom; toIndex_ = oldTo;
                    }
                }
            }
            SyncPages();
            RescheduleHiddenReleaseTimers();
            InvalidateLayout();
            RequestRepaint();
        }
        void ClearPages() {
            auto _rg = GuardRender();
            CancelHiddenReleaseTimers();
            for (auto& page : pages_)
                if (page && page->GetParent() == this) page->SetParent(nullptr);
            pages_.clear(); hiddenAt_.clear(); hiddenReleaseTokens_.clear(); currentIndex_ = -1;
            animating_ = false; fromIndex_ = -1; toIndex_ = -1;
            SyncPages();
            InvalidateLayout();
            RequestRepaint();
        }
        int GetPageCount() const { return (int)pages_.size(); }
        std::shared_ptr<Page> GetPage(int index) const {
            return (index >= 0 && index < (int)pages_.size()) ? pages_[index] : nullptr;
        }
        // 直接切到某页（无过渡）：用于整表重建后恢复选中
        void SetCurrentIndexInstant(int index) {
            auto _rg = GuardRender();
            if (index < 0 || index >= (int)pages_.size()) return;
            animating_ = false; currentIndex_ = index; fromIndex_ = -1; toIndex_ = -1;
            SyncPages();
            UIZSignals::ThemeReapply.Fire(GetWindow());   // 新页出现 → 重新套用主题
            RequestRepaint();
        }

        void NavigateTo(int index) {
            auto _rg = GuardRender();
            if (index < 0 || index >= (int)pages_.size()) return;
            if (animating_) {
                if (index == toIndex_) return;
                if (index == fromIndex_) {
                    std::swap(fromIndex_, toIndex_);
                    animProgress_ = easing_ == TransitionEasing::EaseOut
                        ? 1.0f - cbrtf(EasedProgress()) : 1.0f - animProgress_;
                    switch (activeDirection_) {
                    case TransitionDirection::Left: activeDirection_ = TransitionDirection::Right; break;
                    case TransitionDirection::Right: activeDirection_ = TransitionDirection::Left; break;
                    case TransitionDirection::Up: activeDirection_ = TransitionDirection::Down; break;
                    case TransitionDirection::Down: activeDirection_ = TransitionDirection::Up; break;
                    }
                    SyncPages();
                    UIZSignals::ThemeReapply.Fire(GetWindow()); RequestRepaint();
                    return;
                }
            } else if (index == currentIndex_) return;
            fromIndex_ = currentIndex_;
            toIndex_ = index;
            activeDirection_ = direction_;
            animating_ = true;
            animProgress_ = 0.0f;
            SyncPages();
            UIZSignals::ThemeReapply.Fire(GetWindow());
            RequestRepaint();
        }

        void SetTransitionDirection(TransitionDirection dir) { direction_ = dir; }
        void SetTransitionEasing(TransitionEasing e) { easing_ = e; }
        TransitionEasing GetTransitionEasing() const { return easing_; }
        void SetAnimationDuration(float seconds) { animDuration_ = max(0.01f, seconds); }

        int GetCurrentIndex() const { return currentIndex_; }
        std::shared_ptr<Page> GetCurrentPage() const {
            if (currentIndex_ >= 0 && currentIndex_ < (int)pages_.size())
                return pages_[currentIndex_];
            return nullptr;
        }

        static void SetDefaultStretchWeights(float horizontal, float vertical) {
            DefaultHorizontalStretchWeight = horizontal;
            DefaultVerticalStretchWeight = vertical;
        }

        float GetDefaultHorizontalStretchWeight() const override { return DefaultHorizontalStretchWeight; }
        float GetDefaultVerticalStretchWeight() const override { return DefaultVerticalStretchWeight; }

        // PageHost 不使用缓存，因为动画期间内容变化频繁
        bool UseCache() const override { return false; }

        Size MeasureOverride(const Size& availableSize) override {
            Size result;
            if (width_ > 0) result.width = width_;
            else if (availableSize.width != FLT_MAX) result.width = availableSize.width;
            else result.width = max(minWidth_, 0.0f);

            if (height_ > 0) result.height = height_;
            else if (availableSize.height != FLT_MAX) result.height = availableSize.height;
            else result.height = max(minHeight_, 0.0f);
            // 页面由本宿主摆放，必须在这里测量：Page::Arrange 仅在“尺寸变化”时补测，
            // 内容变化（如卡片由隐藏变可见）若不走 Measure，会留下 0/陈旧的 desiredSize，
            // 新显示的子元素拿不到 arrangedRect（无边框、点不到），直到窗口尺寸变化才恢复。
            for (auto& page : pages_) if (page) page->Measure(Size(result.width, result.height));
            return result;
        }

        void ArrangeOverride(const Rect& finalRect) override {
            UIElement::ArrangeOverride(finalRect);
            for (auto& page : pages_) page->Arrange(finalRect);
        }

        void Draw(ID2D1RenderTarget* rt) override {
            // M5：不在这里画页面——页面（背景+子树）由合成通道通过 GetChildren + GetChildRenderTransform 递归绘制，
            // 原来的 pages_[i]->Draw 是同一帧的重复背景绘制 + 与递归变换双通道。这里留空。
        }

        void RefreshChildren() override {
            if (!childrenDirty_) return;
            childrenDirty_ = false;
            childrenView_.clear();
            if (animating_) {
                if (fromIndex_ >= 0 && fromIndex_ < (int)pages_.size())
                    childrenView_.push_back(pages_[fromIndex_].get());
                if (toIndex_ >= 0 && toIndex_ < (int)pages_.size())
                    childrenView_.push_back(pages_[toIndex_].get());
            }
            else if (currentIndex_ >= 0 && currentIndex_ < (int)pages_.size()) {
                childrenView_.push_back(pages_[currentIndex_].get());
            }
        }
        const std::vector<UIElement*>& GetChildren() const override { return childrenView_; }

        void AttachWindowRecursive(Window* w) override {
            if (Window* old = GetWindow(); old && old != w) CancelHiddenReleaseTimers(old);
            windowId_.store(WindowIdOf(w));
            for (auto& p : pages_) if (p) p->AttachWindowRecursive(w);
            if (w) RescheduleHiddenReleaseTimers();
        }

        std::optional<D2D1_RECT_F> GetClipRect() const override {
            // 裁剪到自身区域
            return arrangedRect_.ToD2D();
        }

        UIElement* HitTest(float x, float y) override {
            if (!visible_ || !arrangedRect_.Contains(x, y)) return nullptr;

            if (animating_) {
                auto hitTransformed = [&](int index) -> UIElement* {
                    if (index < 0 || index >= (int)pages_.size() || !pages_[index]) return nullptr;
                    const D2D1::Matrix3x2F transform = GetChildRenderTransform(pages_[index].get());
                    return pages_[index]->HitTest(x - transform._31, y - transform._32);
                };
                if (UIElement* hit = hitTransformed(toIndex_)) return hit;
                if (UIElement* hit = hitTransformed(fromIndex_)) return hit;
                return this;
            }

            if (currentIndex_ >= 0 && currentIndex_ < (int)pages_.size()) {
                UIElement* hit = pages_[currentIndex_]->HitTest(x, y);
                if (hit) return hit;
            }
            return this;
        }

        void UpdateAnimation(float deltaTime) override {
#ifdef ZufyUI_DEBUG
            // 如果动画已结束但仍有子元素在动画，打印子元素状态
            if (!animating_ && animProgress_ >= 1.0f) {
                for (auto& page : pages_) {
                    if (page && page->HasActiveAnimation()) {
                        // 递归打印子元素动画状态（简化版，只打印一层）
                        wchar_t msg[256];
                        swprintf(msg, 256, L"  Sub-page has animation: %hs\n", typeid(*page).name());
                        ZufyUI_DEBUG_LOG_W(msg);
                        // 如果有 layout，继续检查
                        if (auto* layout = dynamic_cast<LayoutHost*>(page.get())) {
                            if (auto* inner = layout->GetLayout().get()) {
                                if (inner->HasActiveAnimation()) {
                                    swprintf(msg, 256, L"    Layout has animation: %hs\n", typeid(*inner).name());
                                    ZufyUI_DEBUG_LOG_W(msg);
                                }
                            }
                        }
                    }
                }
            }
#endif

            if (animating_) {
                animProgress_ += deltaTime / animDuration_;
                // 强制收敛：若进度接近 1.0（浮点误差），立即完成动画
                const float epsilon = 0.0001f;
                if (animProgress_ >= 1.0f - epsilon) {
                    animProgress_ = 1.0f;
                    animating_ = false;
                    currentIndex_ = toIndex_;
                    fromIndex_ = -1;
                    toIndex_ = -1;
                }
                // A6：过渡只改变换（GetChildRenderTransform），页面内容不变 —— 不再每帧 RequestRepaint 两个
                // 页面（那会每帧重建两页的离屏缓存）。窗口重合成由 PageHost 的活跃动画 + lastActiveAnimElements_ 驱动。
            }
            // 更新页面动画：动画中只更新源/目标页，否则只更新当前页。
            // 注意：动画期间 currentIndex_ == fromIndex_，若三条路径都走会导致同一页每帧被更新两次、速度翻倍。
            if (animating_) {
                if (fromIndex_ >= 0 && fromIndex_ < (int)pages_.size())
                    pages_[fromIndex_]->TickAnimation(deltaTime);
                if (toIndex_ >= 0 && toIndex_ < (int)pages_.size())
                    pages_[toIndex_]->TickAnimation(deltaTime);
            }
            else if (currentIndex_ >= 0 && currentIndex_ < (int)pages_.size()) {
                pages_[currentIndex_]->TickAnimation(deltaTime);
            }

            // 同步页面可见性：非当前、非过渡页设为不可见（可让其中的展开控件自动收起，且不参与绘制）
            SyncPages();
            for (size_t i = 0; i < pages_.size(); ++i) {
                if (!pages_[i]) continue;
                bool shouldBeVisible = ((int)i == currentIndex_) ||
                    (animating_ && ((int)i == fromIndex_ || (int)i == toIndex_));
                // 隐藏页的离屏缓存**延迟释放**：短时间内又被切回来则直接复用，避免高频切换不停
                // "建位图→删位图"造成的内存增长（D2D/DXGI 释放本身有延迟）。隐藏超过 grace 后一次性释放。
                if (hiddenAt_.size() != pages_.size()) hiddenAt_.resize(pages_.size(), 0.0);
                if (shouldBeVisible) {
                    hiddenAt_[i] = 0.0;
                    CancelHiddenReleaseTimer(i);
                }
                else if (hiddenAt_[i] == 0.0) {
                    hiddenAt_[i] = (double)GetTickCount64();
                    ScheduleHiddenRelease(i);
                }
                else if (hiddenAt_[i] > 0.0 && (double)GetTickCount64() - hiddenAt_[i] > 1200.0) {
                    pages_[i]->ReleaseDeviceResourcesRecursive();
                    CancelHiddenReleaseTimer(i);
                    hiddenAt_[i] = -1.0;   // 标记已释放；下次可见时重置为 0 重建
                }
            }
        }

        bool HasActiveAnimation() const override {
            if (animating_) return true;  // 自身过渡动画

            // 检查当前页面
            if (currentIndex_ >= 0 && currentIndex_ < (int)pages_.size()) {
                if (pages_[currentIndex_]->IsAnimationTickEligible() &&
                    pages_[currentIndex_]->HasActiveAnimation()) return true;
            }

            return false;
        }

        void ReleaseDeviceResources() override {
            UIElement::ReleaseDeviceResources();
            for (auto& page : pages_) page->ReleaseDeviceResourcesRecursive();
        }

        D2D1::Matrix3x2F GetChildRenderTransform(UIElement* child) const override {
            // 非动画状态，所有子元素无额外变换
            if (!animating_) return D2D1::Matrix3x2F::Identity();

            float t = EasedProgress();
            float w = arrangedRect_.width;
            float h = arrangedRect_.height;
            float offsetX = 0.0f, offsetY = 0.0f;

            // 判断子元素是源页面还是目标页面，并计算对应偏移
            if (fromIndex_ >= 0 && fromIndex_ < (int)pages_.size() && child == pages_[fromIndex_].get()) {
                // 源页面逐渐移出
                switch (activeDirection_) {
                case TransitionDirection::Left:  offsetX = -w * t; break;
                case TransitionDirection::Right: offsetX = w * t; break;
                case TransitionDirection::Up:    offsetY = -h * t; break;
                case TransitionDirection::Down:  offsetY = h * t; break;
                }
            }
            else if (toIndex_ >= 0 && toIndex_ < (int)pages_.size() && child == pages_[toIndex_].get()) {
                // 目标页面逐渐移入
                switch (activeDirection_) {
                case TransitionDirection::Left:  offsetX = w * (1.0f - t); break;
                case TransitionDirection::Right: offsetX = -w * (1.0f - t); break;
                case TransitionDirection::Up:    offsetY = h * (1.0f - t); break;
                case TransitionDirection::Down:  offsetY = -h * (1.0f - t); break;
                }
            }
            // 其他子元素（理论上动画期间不会出现）返回单位矩阵
            return D2D1::Matrix3x2F::Translation(offsetX, offsetY);
        }

    private:
        // 把 animProgress_ 按当前缓动曲线映射为 [0,1]（默认 smoothstep 缓入缓出）
        friend class TabView;
        void ReplacePages(std::vector<std::shared_ptr<Page>> pages, int selected) {
            auto guard = GuardRender();
            CancelHiddenReleaseTimers();
            std::unordered_set<Page*> retained;
            for (const auto& page : pages) retained.insert(page.get());
            childrenView_.clear();
            for (const auto& page : pages_)
                if (!retained.contains(page.get()) && page->GetParent() == this)
                    page->SetParent(nullptr);
            pages_ = std::move(pages);
            hiddenAt_.assign(pages_.size(), 0.0);
            hiddenReleaseTokens_.assign(pages_.size(), 0);
            for (const auto& page : pages_)
                if (page && page->GetParent() != this) page->SetParent(this);
            if (pages_.empty()) {
                ClearPages();
            }
            else {
                selected = clamp(selected, 0, (int)pages_.size() - 1);
                SetCurrentIndexInstant(selected);
            }
        }
        void SyncPages();
        void CancelHiddenReleaseTimer(size_t i, Window* window = nullptr) {
            if (i >= hiddenReleaseTokens_.size() || hiddenReleaseTokens_[i] == 0) return;
            Window* w = window ? window : GetWindow();
            detail::CancelWindowDeadline(w, hiddenReleaseTokens_[i]);
            hiddenReleaseTokens_[i] = 0;
        }
        void CancelHiddenReleaseTimers(Window* window = nullptr) {
            Window* w = window ? window : GetWindow();
            for (size_t i = 0; i < hiddenReleaseTokens_.size(); ++i)
                if (hiddenReleaseTokens_[i]) detail::CancelWindowDeadline(w, hiddenReleaseTokens_[i]);
            hiddenReleaseTokens_.assign(pages_.size(), 0);
        }
        void ScheduleHiddenRelease(size_t i) {
            if (i >= pages_.size() || i >= hiddenAt_.size() || hiddenAt_[i] <= 0.0) return;
            if (hiddenReleaseTokens_.size() < pages_.size()) hiddenReleaseTokens_.resize(pages_.size(), 0);
            if (hiddenReleaseTokens_[i] != 0) return;
            Window* w = GetWindow();
            if (!w) return;
            const uint64_t due = static_cast<uint64_t>(hiddenAt_[i]) + 1200ull;
            hiddenReleaseTokens_[i] = detail::RegisterWindowDeadline(w, due, [this, i] {
                if (i >= hiddenAt_.size() || i >= pages_.size()) return;
                if (i < hiddenReleaseTokens_.size()) hiddenReleaseTokens_[i] = 0;
                if (!pages_[i] || hiddenAt_[i] <= 0.0) return;
                if ((double)GetTickCount64() - hiddenAt_[i] < 1200.0) return;
                pages_[i]->ReleaseDeviceResourcesRecursive();
                hiddenAt_[i] = -1.0;
            });
        }
        void RescheduleHiddenReleaseTimers() {
            if (hiddenReleaseTokens_.size() != pages_.size())
                hiddenReleaseTokens_.assign(pages_.size(), 0);
            for (size_t i = 0; i < pages_.size(); ++i)
                if (i < hiddenAt_.size() && hiddenAt_[i] > 0.0) ScheduleHiddenRelease(i);
        }
        float EasedProgress() const {
            float t = clamp(animProgress_, 0.0f, 1.0f);
            switch (easing_) {
            case TransitionEasing::Linear: return t;
            case TransitionEasing::EaseOut: { float u = 1.0f - t; return 1.0f - u * u * u; }
            case TransitionEasing::EaseInOut:
            default: return t * t * (3.0f - 2.0f * t);
            }
        }
        std::vector<std::shared_ptr<Page>> pages_;
        std::vector<double> hiddenAt_;   // 每页隐藏时刻(ms)：0=可见，>0=隐藏计时中，-1=已释放
        std::vector<uint64_t> hiddenReleaseTokens_;
        int currentIndex_;
        bool animating_;
        float animProgress_;
        int fromIndex_;
        int toIndex_;
        TransitionDirection direction_;
        TransitionDirection activeDirection_ = TransitionDirection::Left;
        TransitionEasing easing_ = TransitionEasing::EaseInOut;
        float animDuration_;
    };

} // namespace ZufyUI
