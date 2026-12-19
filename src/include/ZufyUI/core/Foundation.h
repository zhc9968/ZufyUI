#pragma once
#include <windows.h>
#include <windowsx.h>
#include <d2d1helper.h>
#include <d2d1_1.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <roapi.h>
#include <dispatcherqueue.h>
#include <wrl.h>
#include <wrl/wrappers/corewrappers.h>
#include <windows.ui.composition.h>
#include <windows.ui.composition.desktop.h>
#include <windows.ui.composition.interop.h>
#include <windows.ui.composition.effects.h>
#include <windows.foundation.h>
#include <windows.graphics.effects.h>
#include <windows.graphics.effects.interop.h>
#include <d2d1effects_2.h>
#include <d2d1effects.h>
#include <wincodec.h>
#include <wrl/implements.h>
#include <dwrite.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <ole2.h>
#include <oleidl.h>
#include <commctrl.h>
#include <propkey.h>
#include <propvarutil.h>
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "comctl32.lib")
#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <functional>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <optional>
#include <mutex>
#include <shared_mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <type_traits>
#include <utility>
#include <exception>
#include <tuple>
#include <wrl/client.h>
#include <imm.h>
#include <mmsystem.h>
#include <unordered_set>
#include <unordered_map>
#include <deque>
#include <array>
#include <variant>
#include <cstdio>
#include "ZufyUI/platform/FrameClock.h"
#include "ZufyUI/platform/Acrylic.h"   // 手写 DComp 效果类 + 官方亚克力/云母配方（需放在 namespace ZufyUI 之前）

// 调试输出宏：默认关闭，定义 ZufyUI_DEBUG 后启用（不删除调试代码）
//   启用后除 OutputDebugStringW 外，还会把调试日志并入「库日志缓冲」，可从调试通道（cmd 13）取回。
namespace ZufyUI { namespace detail { void DebugLog(const wchar_t* msg); } }   // 定义见下方 detail
#ifdef ZufyUI_DEBUG
#define ZufyUI_DEBUG_LOG_W(msg) do { OutputDebugStringW(msg); ZufyUI::detail::DebugLog(msg); } while (0)
#define ZufyUI_DEBUG_LOG_A(msg) OutputDebugStringA(msg)
#else
#define ZufyUI_DEBUG_LOG_W(msg) ((void)0)
#define ZufyUI_DEBUG_LOG_A(msg) ((void)0)
#endif

#pragma comment(lib, "imm32.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dcomp.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "windowsapp.lib")

// Windows 头把 CreateWindow 定义为宏，这里取消，避免与 Application::CreateWindow 冲突
#ifdef CreateWindow
#undef CreateWindow
#endif

// ---------- ZufyUI 版本 ----------
#define ZufyUI_VERSION_MAJOR 2
#define ZufyUI_VERSION_MINOR 2
#define ZufyUI_VERSION_PATCH 0
#define ZufyUI_VERSION_STRING L"2.2.0"

// ---------- 可选：启用 Common Controls v6（主题化）----------
// 在包含本库头之前 #define ZUFYUI_ENABLE_COMCTL_V6 即可：本库会向链接器注入
//   Common Controls v6 的 manifest 依赖 → 系统公共控件/对话框（颜色对话框 ChooseColor、
//   MessageBox 等）以 v6 主题样式呈现，而不是 v5"老样式"。
// 为什么默认不开：manifest 是**整个应用程序**级别的，可能与其它清单/依赖冲突或
//   改变全局外观，库不替应用做这个全局决定；需要时由应用自行 #define。
#ifdef ZUFYUI_ENABLE_COMCTL_V6
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

// 注：此分支已完全放弃，代码库中无相关代码。
//// ---------- 独立渲染线程（架构 B）——实验特性，默认关闭、不建议开启 ----------
//// 0 = 关闭（默认；单线程绘制，行为稳定、推荐）。
//// 1 = 开启：渲染放到专用 render 线程，UI 线程只标脏。
////   ⚠️ 该机制目前不稳定、bug 较多：弹窗空白、悬停/tooltip 与按钮 hover 更新延迟、
////      嵌套页面切换延迟、大数据量（虚拟列表）偶发崩溃等。不建议在正式项目开启；
////      仅在确需 vblank 级顺滑且能承担调试成本时谨慎试用。
//#ifndef ZUFYUI_RENDER_THREAD
//#define ZUFYUI_RENDER_THREAD 0
//#endif

// ---------- A1 帧节拍：vblank 主导续帧（替代 WM_PAINT 往返） ----------
// 1 = 动画续帧由 render 线程 PostMessage(WM_RENDER_TICK) 直接驱动 UI AdvanceFrame（去掉 InvalidateRect→WM_PAINT
//     队列往返，降低帧开始时刻的方差 → 消 120/60 抖动）；
// 0 = 回退 v1.14.0 行为：ContinueFrame→InvalidateRect 续帧。
#ifndef ZUFYUI_VBLANK_CLOCK
#define ZUFYUI_VBLANK_CLOCK 1
#endif

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_TEXT_COLOR
#define DWMWA_TEXT_COLOR 36
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWA_CAPTION_BUTTON_BOUNDS
#define DWMWA_CAPTION_BUTTON_BOUNDS 5
#endif
#ifndef DWMWA_VISIBLE_FRAME_BORDER_THICKNESS
#define DWMWA_VISIBLE_FRAME_BORDER_THICKNESS 37
#endif
#ifndef DWMWA_SYSTEMBACKDROP_TYPE
#define DWMWA_SYSTEMBACKDROP_TYPE 38
#endif
#ifndef DWMWA_USE_HOSTBACKDROPBRUSH
#define DWMWA_USE_HOSTBACKDROPBRUSH 17
#endif
#ifndef DWMSBT_MAINWINDOW
#define DWMSBT_MAINWINDOW 2
#endif
#ifndef DWMSBT_TRANSIENTWINDOW
#define DWMSBT_TRANSIENTWINDOW 3
#endif
#ifndef DWMSBT_TABBEDWINDOW
#define DWMSBT_TABBEDWINDOW 4
#endif
#ifndef DWMSBT_AUTO
#define DWMSBT_AUTO 0
#endif
#ifndef DWMSBT_NONE
#define DWMSBT_NONE 1
#endif
#ifndef DWMWCP_DEFAULT
#define DWMWCP_DEFAULT 0
#endif
#ifndef DWMWCP_DONOTROUND
#define DWMWCP_DONOTROUND 1
#endif
#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif
#ifndef DWMWCP_ROUNDSMALL
#define DWMWCP_ROUNDSMALL 3
#endif
#ifndef WDA_NONE
#define WDA_NONE 0x00000000
#endif
#ifndef WDA_MONITOR
#define WDA_MONITOR 0x00000001
#endif
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif



namespace ZufyUI {


    using Microsoft::WRL::ComPtr;
    using namespace ABI::Windows::UI::Composition;
    using namespace ABI::Windows::UI::Composition::Desktop;

    template<typename T>
    T clamp(T value, T low, T high) {
        if (std::isnan(value)) return low;   // NaN 安全：NaN 参与比较恒假，会漏出非法值
        return value < low ? low : (value > high ? high : value);
    }

    // ---------- DPI 物理像素吸附 ----------
    // 动画/滚动进度保持 float 平滑；一旦落到 Arrange 或 Draw，就用 Snap() 吸附到物理像素
    inline float& GlobalDpiScaleRef() {
        static thread_local float scale = 1.0f;
        return scale;
    }

    inline void SetGlobalDpiScale(float scale) {
        GlobalDpiScaleRef() = (scale > 0.0f) ? scale : 1.0f;
    }

    inline float GetGlobalDpiScale() {
        return GlobalDpiScaleRef();
    }

    // 把 DIP 坐标吸附到最近的物理像素（返回值仍以 DIP 表示）
    inline float Snap(float dip) {
        float s = GlobalDpiScaleRef();
        return (s > 0.0f) ? std::round(dip * s) / s : dip;
    }

    // ---------- 未文档化亚克力相关结构 ----------
    enum ACCENT_STATE {
        ACCENT_DISABLED = 0,
        ACCENT_ENABLE_GRADIENT = 1,
        ACCENT_ENABLE_TRANSPARENTGRADIENT = 2,
        ACCENT_ENABLE_BLURBEHIND = 3,
        ACCENT_ENABLE_ACRYLICBLURBEHIND = 4,
        ACCENT_ENABLE_HOSTBACKDROP = 5
    };

    struct ACCENT_POLICY {
        ACCENT_STATE AccentState;
        int AccentFlags;
        int GradientColor;
        int AnimationId;
    };

    enum WINDOWCOMPOSITIONATTRIB {
        WCA_ACCENT_POLICY = 19
    };

    struct WINDOWCOMPOSITIONATTRIBDATA {
        WINDOWCOMPOSITIONATTRIB Attrib;
        PVOID pvData;
        SIZE_T cbData;
    };

    // ---------- 背景层（只有三个选项） ----------
    enum class Backdrop {
        None,     // 无：背景完全透明
        Acrylic,  // 亚克力
        Mica      // 云母
    };
    enum class ShadowMode { Filled, Outer, OuterInner };

    // ---------- 基础类型 ----------
    struct Color {
        float r, g, b, a;
        Color(float r = 0, float g = 0, float b = 0, float a = 1.0f) : r(r), g(g), b(b), a(a) {}
        static Color FromArgb(uint8_t a, uint8_t r, uint8_t g, uint8_t b) {
            return Color(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
        }
        static Color FromD2D(const D2D1_COLOR_F& value) {
            return Color(value.r, value.g, value.b, value.a);
        }
        D2D1_COLOR_F ToD2D() const { return D2D1::ColorF(r, g, b, a); }
        static Color Lerp(const Color& c1, const Color& c2, float t) {
            return Color(c1.r + (c2.r - c1.r) * t,
                c1.g + (c2.g - c1.g) * t,
                c1.b + (c2.b - c1.b) * t,
                c1.a + (c2.a - c1.a) * t);
        }
    };

    struct Rect {
        float x, y, width, height;
        Rect(float x = 0, float y = 0, float w = 0, float h = 0) : x(x), y(y), width(w), height(h) {}
        bool Contains(float px, float py) const {
            return px >= x && px < x + width && py >= y && py < y + height;
        }
        D2D1_RECT_F ToD2D() const { return D2D1::RectF(x, y, x + width, y + height); }
    };

    struct Thickness {
        float left, top, right, bottom;
        Thickness(float l = 0, float t = 0, float r = 0, float b = 0) : left(l), top(t), right(r), bottom(b) {}
    };

    struct Size {
        float width, height;
        Size(float w = 0, float h = 0) : width(w), height(h) {}
    };

    // ==================== 统一动画原语 ====================
    enum class Easing { Linear, EaseOut, EaseInOut };

    inline float EaseValue(Easing easing, float t) {
        if (t <= 0.0f) return 0.0f;
        if (t >= 1.0f) return 1.0f;
        switch (easing) {
        case Easing::Linear:
            return t;
        case Easing::EaseInOut:
            return t < 0.5f ? (4.0f * t * t * t)
                            : (1.0f - powf(-2.0f * t + 2.0f, 3.0f) * 0.5f);
        case Easing::EaseOut:
        default: {
            float u = 1.0f - t;
            return 1.0f - u * u * u;
        }
        }
    }

    namespace AnimationDefaults {
        inline constexpr float Hover = 0.12f;
        inline constexpr float Press = 0.08f;
        inline constexpr float Expand = 0.18f;
        inline constexpr float Page = 0.28f;
        inline constexpr float ScrollSpringSpeed = 12.0f;
        inline constexpr float IndicatorSpringSpeed = 14.0f;
    }

    class IAnimation {
    public:
        virtual ~IAnimation() = default;
        virtual bool Update(float deltaTime) = 0;   // 本帧 value 是否真的变化
        virtual bool Active() const = 0;           // 之后是否还需要推进
    };

    // To：目标固定，时长驱动，到点精确赋值；Spring：目标可变，一阶低通，无过冲。
    class FloatAnimation : public IAnimation {
    public:
        enum class State { Idle, Running, Finished };

        float Value() const { return value_; }
        float Target() const { return target_; }
        bool Active() const override { return active_; }
        State GetState() const { return state_; }
        float Duration() const { return duration_; }

        void Snap(float value) {
            value_ = from_ = target_ = value;
            elapsed_ = 0.0f;
            active_ = false;
            spring_ = false;
            state_ = State::Finished;
            onComplete_ = nullptr;
        }
        void SetOnComplete(std::function<void()> cb) { onComplete_ = std::move(cb); }
        void SetDuration(float seconds) { duration_ = max(0.0001f, seconds); }

        bool To(float target, float duration = AnimationDefaults::Hover,
                Easing easing = Easing::EaseOut) {
            if (duration <= 0.0f) {
                bool changed = value_ != target;
                value_ = from_ = target_;
                elapsed_ = 0.0f;
                active_ = false;
                spring_ = false;
                state_ = State::Finished;
                return changed;
            }
            if (active_ && !spring_ && target_ == target) return false;   // 同目标不重启动
            from_ = value_;
            target_ = target;
            elapsed_ = 0.0f;
            duration_ = duration;
            easing_ = easing;
            spring_ = false;
            if (value_ == target_) {
                active_ = false;
                state_ = State::Finished;
                return false;
            }
            active_ = true;
            state_ = State::Running;
            return true;
        }

        bool Spring(float target, float speed = AnimationDefaults::ScrollSpringSpeed,
                    float epsilon = 0.001f) {
            speed_ = max(0.0001f, speed);
            epsilon_ = max(1e-6f, epsilon);
            target_ = target;
            spring_ = true;
            if (fabs(value_ - target_) <= epsilon_) {
                bool changed = value_ != target_;
                value_ = target_;
                active_ = false;
                state_ = State::Finished;
                return changed;
            }
            active_ = true;
            state_ = State::Running;
            return true;
        }

        bool Update(float deltaTime) override {
            if (!active_) return false;
            if (deltaTime < 0.0f) deltaTime = 0.0f;
            const float old = value_;

            if (spring_) {
                const float a = 1.0f - expf(-speed_ * deltaTime);
                value_ += (target_ - value_) * a;
            }
            else {
                elapsed_ += deltaTime;
                const float t = (duration_ > 0.0f) ? (elapsed_ / duration_) : 1.0f;
                value_ = (t >= 1.0f) ? target_
                                     : (from_ + (target_ - from_) * EaseValue(easing_, t));
            }

            const bool finished = spring_
                ? (fabs(target_ - value_) <= epsilon_)
                : (elapsed_ >= duration_);
            if (finished) {
                value_ = target_;
                active_ = false;
                state_ = State::Finished;
                auto cb = std::move(onComplete_);
                onComplete_ = nullptr;
                if (cb) cb();   // 回调里可以启动新的 To/Spring
            }
            return value_ != old;
        }

    private:
        float value_ = 0.0f, from_ = 0.0f, target_ = 0.0f;
        float elapsed_ = 0.0f, duration_ = AnimationDefaults::Hover;
        float speed_ = AnimationDefaults::ScrollSpringSpeed;
        float epsilon_ = 0.001f;
        Easing easing_ = Easing::EaseOut;
        bool active_ = false, spring_ = false;
        State state_ = State::Idle;
        std::function<void()> onComplete_;
    };

    class ColorAnimation : public IAnimation {
    public:
        Color Value() const { return value_; }
        bool Active() const override { return active_; }

        void Snap(Color value) {
            value_ = from_ = target_ = value;
            elapsed_ = 0.0f;
            active_ = false;
            onComplete_ = nullptr;
        }
        void SetOnComplete(std::function<void()> cb) { onComplete_ = std::move(cb); }

        bool To(Color target, float duration = AnimationDefaults::Hover,
                Easing easing = Easing::EaseOut) {
            if (duration <= 0.0f) {
                bool changed = !Same(value_, target);
                value_ = from_ = target_;
                active_ = false;
                return changed;
            }
            if (active_ && Same(target_, target)) return false;
            from_ = value_;
            target_ = target;
            elapsed_ = 0.0f;
            duration_ = duration;
            easing_ = easing;
            active_ = true;
            return true;
        }

        bool Update(float deltaTime) override {
            if (!active_) return false;
            if (deltaTime < 0.0f) deltaTime = 0.0f;
            const Color old = value_;
            elapsed_ += deltaTime;
            const float t = (duration_ > 0.0f) ? (elapsed_ / duration_) : 1.0f;
            value_ = (t >= 1.0f) ? target_ : Color::Lerp(from_, target_, EaseValue(easing_, t));
            if (t >= 1.0f) {
                value_ = target_;
                active_ = false;
                auto cb = std::move(onComplete_);
                onComplete_ = nullptr;
                if (cb) cb();
            }
            return !Same(value_, old);
        }

    private:
        static bool Same(const Color& a, const Color& b) {
            return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
        }
        Color value_{}, from_{}, target_{};
        float elapsed_ = 0.0f, duration_ = AnimationDefaults::Hover;
        Easing easing_ = Easing::EaseOut;
        bool active_ = false;
        std::function<void()> onComplete_;
    };

    class AnimationGroup {
    public:
        AnimationGroup() = default;
        AnimationGroup(const AnimationGroup&) = delete;
        AnimationGroup& operator=(const AnimationGroup&) = delete;

        void Add(IAnimation* animation) {
            if (!animation) return;
            for (auto* a : items_) if (a == animation) return;
            items_.push_back(animation);
        }
        bool Update(float deltaTime) {
            bool moved = false;
            const size_t count = items_.size();   // 回调里 Add 不影响本帧遍历
            for (size_t i = 0; i < count; ++i)
                if (items_[i] && items_[i]->Update(deltaTime)) moved = true;
            return moved;
        }
        bool Active() const {
            for (auto* a : items_) if (a && a->Active()) return true;
            return false;
        }
        size_t Size() const { return items_.size(); }

    private:
        std::vector<IAnimation*> items_;
    };

    // 前向声明
    class Label;
    class Image;
    enum class Icon : unsigned short;
    class Menu;
    class ListView;
    class TreeView;
    struct TreeNode;
    class MenuWindow;
class MenuWindowBase;
    class Flyout;
    struct RichToolTip;
    enum class FlyoutTrigger { Hover, Click, RightClick, Manual };
    enum class FlyoutPlacement { Bottom, Top, Left, Right };
    enum class FlyoutAlignment { Start, Center, End };
    struct KeyChord {
        int key = 0;
        bool ctrl = false, alt = false, shift = false;
        bool operator==(const KeyChord&) const = default;
    };
    class ComboBox;
class Window;
class DragDataBuilder;
    namespace detail { class RenderHost; }   // 独立渲染线程（架构 B）
    namespace detail { class WindowDropTarget; }
namespace detail { LRESULT HandleDebugCopyData(HWND, WPARAM, LPARAM); }   // 调试/自动化通道（定义在 core/WindowAccessibility.inl）
namespace detail { inline bool DebugEnabled(); }                          // 前向声明（定义在本文件后部，供调度窗口使用）
    class Timer;   // 基于信号的框架定时器


} // namespace ZufyUI
