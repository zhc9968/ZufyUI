#pragma once
#include "ZufyUI/core/Typography.h"

namespace ZufyUI {

    class UIElement;  // 前向声明
    class TabView;

    // Overlay 在正式绘制前会先走一次“只报范围、不绘制”的 Planning 调用
    // （renderTarget == nullptr）。回调必须保持无副作用，并在同一次调用中
    // 调用 DeclareDamage / DeclareNoDamage / DeclareFullWindow 三者之一。
    // 若遗漏声明，窗口按整窗处理；旧的两参数订阅也自动按整窗处理。
    struct OverlayDrawScope {
        void DeclareDamage(const Rect& rect) {
            declaredThisCallback_ = true;
            if (!(std::isfinite(rect.x) && std::isfinite(rect.y) &&
                  std::isfinite(rect.width) && std::isfinite(rect.height)) ||
                rect.width <= 0.0f || rect.height <= 0.0f)
                return;
            const float l = rect.x, t = rect.y;
            const float r = rect.x + rect.width, b = rect.y + rect.height;
            // Keep every declared range. The final non-overlapping subset is
            // planned by Window together with element, focus, tooltip and
            // external damage; collapsing here would discard the gaps between
            // separate overlay updates.
            damageRects_.push_back(D2D1::RectF(l, t, r, b));
            if (!hasDamage_) {
                damage_ = D2D1::RectF(l, t, r, b);
                hasDamage_ = true;
            }
            else {
                damage_.left = min(damage_.left, l);
                damage_.top = min(damage_.top, t);
                damage_.right = max(damage_.right, r);
                damage_.bottom = max(damage_.bottom, b);
            }
        }
        void DeclareNoDamage() { declaredThisCallback_ = true; }
        void DeclareFullWindow() {
            declaredThisCallback_ = true;
            fullWindow_ = true;
        }
        bool HasDamage() const { return hasDamage_; }
        bool RequiresFullWindow() const { return fullWindow_; }
        Rect GetDamage() const {
            return hasDamage_
                ? Rect(damage_.left, damage_.top,
                    damage_.right - damage_.left, damage_.bottom - damage_.top)
                : Rect();
        }
        const std::vector<D2D1_RECT_F>& GetDamageRects() const { return damageRects_; }

    private:
        friend class OverlaySignal;
        void BeginCallback() { declaredThisCallback_ = false; }
        void EndCallback() {
            if (!declaredThisCallback_) fullWindow_ = true;
        }
        D2D1_RECT_F damage_{};
        std::vector<D2D1_RECT_F> damageRects_;
        bool hasDamage_ = false;
        bool fullWindow_ = false;
        bool declaredThisCallback_ = false;
    };

    class OverlaySignal {
    public:
        struct DamagePlan {
            bool hasSubscribers = false;
            bool requiresFullWindow = false;
            bool hasDamage = false;
            Rect damage;
            std::vector<Rect> damageRects;
        };

        template<class Slot,
            class = std::enable_if_t<std::is_invocable_v<Slot&, Window*, ID2D1RenderTarget*, OverlayDrawScope&>>>
        Connection connect(Slot&& slot,
            ConnectionThread = ConnectionThread::CurrentThread,
            std::shared_ptr<ConnectionGroup> group = nullptr) {
            using Fn = std::function<void(Window*, ID2D1RenderTarget*, OverlayDrawScope&)>;
            Fn fn(std::forward<Slot>(slot));
            return signal_.connect(
                [fn = std::move(fn)](Window* w, ID2D1RenderTarget* rt,
                                     OverlayDrawScope& scope) mutable {
                    scope.BeginCallback();
                    struct EndGuard {
                        OverlayDrawScope& scope;
                        ~EndGuard() { scope.EndCallback(); }
                    } guard{ scope };
                    fn(w, rt, scope);
                },
                ConnectionThread::CurrentThread, std::move(group));
        }

        // Backward-compatible two-argument subscription: it has no way to
        // declare a bounded range, so it deliberately keeps full-frame safety.
        template<class Slot,
            class = std::enable_if_t<
                !std::is_invocable_v<Slot&, Window*, ID2D1RenderTarget*, OverlayDrawScope&> &&
                std::is_invocable_v<Slot&, Window*, ID2D1RenderTarget*>>,
            class = void>
        Connection connect(Slot&& slot,
            ConnectionThread = ConnectionThread::CurrentThread,
            std::shared_ptr<ConnectionGroup> group = nullptr) {
            using Fn = std::function<void(Window*, ID2D1RenderTarget*)>;
            Fn fn(std::forward<Slot>(slot));
            return signal_.connect(
                [fn = std::move(fn)](Window* w, ID2D1RenderTarget* rt,
                                     OverlayDrawScope& scope) mutable {
                    scope.BeginCallback();
                    scope.DeclareFullWindow();
                    scope.EndCallback();
                    if (rt) fn(w, rt);
                },
                ConnectionThread::CurrentThread, std::move(group));
        }

        size_t size() const { return signal_.size(); }

        DamagePlan CollectDamage(Window* window) const {
            DamagePlan plan;
            plan.hasSubscribers = signal_.size() != 0;
            if (!plan.hasSubscribers) return plan;
            OverlayDrawScope scope;
            signal_.Fire(window, nullptr, scope);
            plan.requiresFullWindow = scope.RequiresFullWindow();
            plan.hasDamage = scope.HasDamage();
            if (plan.hasDamage) {
                plan.damage = scope.GetDamage();
                plan.damageRects.reserve(scope.GetDamageRects().size());
                for (const D2D1_RECT_F& r : scope.GetDamageRects()) {
                    plan.damageRects.emplace_back(r.left, r.top,
                        r.right - r.left, r.bottom - r.top);
                }
            }
            return plan;
        }

        void Fire(Window* window, ID2D1RenderTarget* rt) const {
            if (!rt || signal_.size() == 0) return;
            OverlayDrawScope scope;
            signal_.Fire(window, rt, scope);
        }

        void operator()(Window* window, ID2D1RenderTarget* rt) const {
            Fire(window, rt);
        }

    private:
        ZSignal<Window*, ID2D1RenderTarget*, OverlayDrawScope&> signal_;
    };

    template<class Receiver, class Slot>
    Connection Connect(Receiver* receiver, OverlaySignal& signal, Slot&& slot,
        ConnectionThread thread = ConnectionThread::CurrentThread) {
        if (!receiver) return Connection();
        if constexpr (std::is_member_function_pointer_v<std::decay_t<Slot>>) {
            using Owner = typename detail::MemberFunctionOwner<std::decay_t<Slot>>::type;
            static_assert(std::is_base_of_v<Owner, Receiver>,
                "Connect(receiver, DrawOverlay, &Class::Method): Class must be a base of Receiver");
            if constexpr (std::is_invocable_v<std::decay_t<Slot>&, Owner*,
                Window*, ID2D1RenderTarget*, OverlayDrawScope&>) {
                return receiver->Connect(signal,
                    [receiver, fn = std::forward<Slot>(slot)](
                        Window* w, ID2D1RenderTarget* rt, OverlayDrawScope& scope) mutable {
                        std::invoke(fn, receiver, w, rt, scope);
                    }, thread);
            }
            else {
                static_assert(std::is_invocable_v<std::decay_t<Slot>&, Owner*,
                    Window*, ID2D1RenderTarget*>,
                    "DrawOverlay member slot must accept (Window*, RT*) or (Window*, RT*, OverlayDrawScope&)");
                return receiver->Connect(signal,
                    [receiver, fn = std::forward<Slot>(slot)](
                        Window* w, ID2D1RenderTarget* rt) mutable {
                        std::invoke(fn, receiver, w, rt);
                    }, thread);
            }
        }
        else {
            return receiver->Connect(signal, std::forward<Slot>(slot), thread);
        }
    }

    template<class T, class Slot>
    Connection ConnectWeak(const std::shared_ptr<T>& self, OverlaySignal& signal,
        Slot&& slot, ConnectionThread thread = ConnectionThread::CurrentThread) {
        if (!self) return Connection();
        static_assert(
            std::is_invocable_v<Slot&, T*, Window*, ID2D1RenderTarget*, OverlayDrawScope&> ||
            std::is_invocable_v<Slot&, T&, Window*, ID2D1RenderTarget*, OverlayDrawScope&> ||
            std::is_invocable_v<Slot&, T*, Window*, ID2D1RenderTarget*> ||
            std::is_invocable_v<Slot&, T&, Window*, ID2D1RenderTarget*>,
            "ConnectWeak(DrawOverlay): slot must accept T*/T& followed by (Window*, RT*[, OverlayDrawScope&])");
        if constexpr (std::is_member_function_pointer_v<std::decay_t<Slot>>) {
            using Owner = typename detail::MemberFunctionOwner<std::decay_t<Slot>>::type;
            static_assert(std::is_base_of_v<Owner, T>,
                "ConnectWeak(DrawOverlay): member function class must be a base of T");
        }
        std::weak_ptr<T> weak = self;
        if constexpr (std::is_invocable_v<Slot&, T*, Window*, ID2D1RenderTarget*, OverlayDrawScope&> ||
                      std::is_invocable_v<Slot&, T&, Window*, ID2D1RenderTarget*, OverlayDrawScope&>) {
            auto forwarder = [weak, fn = std::forward<Slot>(slot)](
                Window* w, ID2D1RenderTarget* rt, OverlayDrawScope& scope) mutable {
                if (auto sp = weak.lock()) {
                    if constexpr (std::is_invocable_v<Slot&, T*, Window*, ID2D1RenderTarget*, OverlayDrawScope&>)
                        std::invoke(fn, sp.get(), w, rt, scope);
                    else
                        std::invoke(fn, *sp, w, rt, scope);
                }
            };
            return self->Connect(signal, std::move(forwarder), thread);
        }
        else {
            auto forwarder = [weak, fn = std::forward<Slot>(slot)](
                Window* w, ID2D1RenderTarget* rt) mutable {
                if (auto sp = weak.lock()) {
                    if constexpr (std::is_invocable_v<Slot&, T*, Window*, ID2D1RenderTarget*>)
                        std::invoke(fn, sp.get(), w, rt);
                    else
                        std::invoke(fn, *sp, w, rt);
                }
            };
            return self->Connect(signal, std::move(forwarder), thread);
        }
    }

    namespace UIZSignals {
        // 叠加绘制（参数：所属窗口, 渲染目标, 范围声明）。
        // rt == nullptr 时仅声明范围，不应执行绘制；正式绘制时 rt 非空。
        // 订阅者必须按窗口过滤：无关窗口调用 DeclareNoDamage()，遗漏按整窗兜底。
        inline OverlaySignal DrawOverlay;

        // 全局鼠标按下（参数：所在窗口, x, y，单位 dip）
        inline ZSignal<Window*, float, float> GlobalMouseDown;

        // 窗口失去激活（失活或最小化），参数为失活的窗口
        inline ZSignal<Window*> WindowDeactivated;
    inline ZSignal<Window*> WindowActivated;   // 任一窗口被激活（弹窗据此在 owner 激活时改挂为子窗口）

        // 控件请求/释放鼠标捕获（参数：所属窗口, 控件）。已挂载控件走 Window 直接路由，这里是无窗口时的兜底。
        inline ZSignal<Window*, UIElement*> ElementCaptureRequest;
        inline ZSignal<Window*, UIElement*> ElementCaptureRelease;

        // 重绘请求（参数：所属窗口, 控件）。已挂载控件走 Window 直接路由，这里是无窗口时的兜底。
        inline ZSignal<Window*, UIElement*> RepaintRequest;

        // 布局失效（参数：所属窗口）。已挂载控件走 Window 直接路由，这里是无窗口时的兜底。
        inline ZSignal<Window*> LayoutInvalidated;

        // 渲染设备资源被丢弃/重建（设备丢失、DPI 变化、窗口销毁等）。
        // 订阅者应清掉自己按渲染目标/设备缓存的东西（如 ImageManager 的图像位图缓存）。
        inline ZSignal<> DeviceReset;

        // 亚克力/材质参数发生变化时触发：所有窗口重新应用背景（重建 DComp 效果图 / 重绘）。
        // 应用改完 Window::Acrylic* 参数后，调用 Window::SetBackgroundParams(Backdrop::Acrylic, Window::AcrylicParams) 或直接 Fire 本信号。
        inline ZSignal<> ReloadAcrylic;

        // 库内部错误（窗口/菜单/合成后端/设备创建失败等）——应用可订阅以提示或兜底。
        // 参数为可读错误描述。库仍按原语义返回失败（不抛异常、不改变控制流）。
        inline ZSignal<const std::wstring&> Error;

        // 主题变化（参数：nullptr = 应用级主题变了；否则为某个窗口的主题变了）。
        // 订阅者应让离屏缓存失效并重绘（颜色被烤进了缓存位图）。
        inline ZSignal<Window*> ThemeChanged;
        // 请求“把当前主题重新套用到可见子树”（页面/标签切换后，新出现的控件需要套用主题）
        inline ZSignal<Window*> ThemeReapply;
        // StyleProvider 热切换或失效（参数为窗口；nullptr 表示应用级变化）。
        inline ZSignal<Window*> StyleChanged;
    }


} // namespace ZufyUI
