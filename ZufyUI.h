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
#include "ZufyUIFrameClock.h"
#include "ZufyUIAcrylic.h"   // 手写 DComp 效果类 + 官方亚克力/云母配方（需放在 namespace ZufyUI 之前）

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
#define ZufyUI_VERSION_MINOR 1
#define ZufyUI_VERSION_PATCH 0
#define ZufyUI_VERSION_STRING L"2.1.0"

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
namespace detail { LRESULT HandleDebugCopyData(HWND, WPARAM, LPARAM); }   // 调试/自动化通道（定义在 ZufyUIWindowTool.h）
namespace detail { inline bool DebugEnabled(); }                          // 前向声明（定义在本文件后部，供调度窗口使用）
    class Timer;   // 基于信号的框架定时器

    // ========== 信号槽机制 ==========
    enum class ConnectionThread {
        CurrentThread,
        NewThread,
        UIThread
    };

    class ConnectionGroup;

    namespace detail {
        inline std::thread::id g_uiThreadId;
        inline HWND g_uiDispatcherWindow = nullptr;
        inline constexpr UINT WM_UI_TASK = WM_APP + 1;
        inline constexpr UINT WM_RENDER_TICK = WM_APP + 2;   // A1：render 线程 → UI 的动画推进 tick
        inline void CloseAllOpenMenus();   // 定义在文件后部（需要 Window 完整类型）
        inline MenuWindowBase* g_activeMenu = nullptr;   // 当前打开的菜单（根）；窗口把键盘转发给它
        inline bool ForwardKeyToActiveMenu(int vk);      // 定义在 MenuWindow 之后（需要完整类型）
        inline bool IsPointInActiveMenuPopup(POINT ptScreen);   // 同上
        // 内部输入探针：生产路径始终调用 Win32；自检可注入稳定光标/按键状态，
        // 避免桌面锁屏、前台抢焦点或其它程序占用鼠标导致行为测试失真。
        struct InputTestProbe {
            bool enabled = false;
            POINT cursor{};
            HWND window = nullptr;
            bool leftDown = false;
        };
        inline InputTestProbe& GetInputTestProbe() {
            static InputTestProbe probe;
            return probe;
        }
        inline bool QueryCursorPosition(POINT& pt) {
            const auto& probe = GetInputTestProbe();
            if (!probe.enabled) return GetCursorPos(&pt) != FALSE;
            pt = probe.cursor;
            return true;
        }
        inline HWND QueryWindowAtPoint(POINT pt) {
            const auto& probe = GetInputTestProbe();
            return probe.enabled ? probe.window : WindowFromPoint(pt);
        }
        inline bool QueryPointerButtonDown() {
            const auto& probe = GetInputTestProbe();
            if (probe.enabled) return probe.leftDown;
            return ((GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON)) & 0x8000) != 0;
        }

        inline void InitializeUIThread() {
            g_uiThreadId = std::this_thread::get_id();
            if (!g_uiDispatcherWindow) {
                static bool classRegistered = false;
                if (!classRegistered) {
                    WNDCLASSEXW wc = {};
                    wc.cbSize = sizeof(WNDCLASSEXW);
                    wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT {
                        if (msg == WM_UI_TASK) {
                            auto* task = reinterpret_cast<std::function<void()>*>(lParam);
                            if (task) {
                                (*task)();
                                delete task;
                            }
                            return 0;
                        }
                        if (msg == WM_COPYDATA && detail::DebugEnabled()) return detail::HandleDebugCopyData(hwnd, wParam, lParam);
                        return DefWindowProc(hwnd, msg, wParam, lParam);
                        };
                    wc.hInstance = GetModuleHandle(nullptr);
                    wc.lpszClassName = L"ZufyUI_DispatcherWindow";
                    RegisterClassExW(&wc);
                    classRegistered = true;
                }
                g_uiDispatcherWindow = CreateWindowExW(0, L"ZufyUI_DispatcherWindow", L"",
                    WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
            }
        }

        // Always queue, including calls from the UI thread. Use this when the
        // current window/message handler must unwind before invoking user code.
        inline bool QueueToUIThread(std::function<void()> fn) {
            if (g_uiDispatcherWindow) {
                auto* task = new std::function<void()>(std::move(fn));
                if (PostMessage(g_uiDispatcherWindow, WM_UI_TASK, 0, (LPARAM)task)) return true;
                delete task;
            }
            return false;
        }

        inline bool PostToUIThread(std::function<void()> fn) {
            if (std::this_thread::get_id() == g_uiThreadId) {
                fn();
                return true;
            }
            return QueueToUIThread(std::move(fn));
        }

        // UTF-16 代理对判定（emoji / 超 BMP 字符；文本控件用它把一对码元当“一个字符”处理）
        inline bool IsHighSurrogate(wchar_t c) { return c >= 0xD800 && c <= 0xDBFF; }
        inline bool IsLowSurrogate(wchar_t c)  { return c >= 0xDC00 && c <= 0xDFFF; }
        inline bool IsSurrogatePair(wchar_t hi, wchar_t lo) { return IsHighSurrogate(hi) && IsLowSurrogate(lo); }

        // A3：单调高精度时刻（毫秒，QPC）。帧率上限用它做时基，避免 GetTickCount64 的 ~15.6ms 粗粒度。
        inline double NowMs() {
            static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }();
            LARGE_INTEGER c; QueryPerformanceCounter(&c);
            return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
        }

        // A3：高精度短睡（帧率上限用）。thread_local 一个高精度 waitable timer；不可用时退化为 Sleep。
        inline void PreciseSleepMs(double ms) {
            if (ms <= 0.0) return;
            static thread_local HANDLE t = CreateWaitableTimerExW(nullptr, nullptr,
                CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
            if (t) {
                LARGE_INTEGER due; due.QuadPart = -(LONGLONG)(ms * 10000.0);   // 负 = 相对时间（100ns）
                if (SetWaitableTimer(t, &due, 0, nullptr, nullptr, FALSE)) {
                    WaitForSingleObject(t, (DWORD)ms + 2);
                    return;
                }
            }
            Sleep((DWORD)ms);
        }

        struct ConnectionState {
            std::mutex mutex;
            std::function<void()> disconnect;
            std::atomic<bool> alive{ true };

            // 内置断开回调只允许做 ZSignal::removeConnection；
            // 不得在这里写日志、调用户代码或拿其它库锁。
            void disconnectNow() {
                std::lock_guard<std::mutex> lock(mutex);
                if (!alive.load(std::memory_order_acquire)) return;
                alive.store(false, std::memory_order_release);
                auto fn = std::move(disconnect);
                disconnect = nullptr;
                if (fn) fn();
            }

            // 信号析构：只标记死亡并清空回调，不回调已析构的信号。
            void kill() {
                std::lock_guard<std::mutex> lock(mutex);
                alive.store(false, std::memory_order_release);
                disconnect = nullptr;
            }
        };
    }

    class ConnectionGroup : public std::enable_shared_from_this<ConnectionGroup> {
    public:
        ConnectionGroup() = default;
        ~ConnectionGroup() { disconnectAll(); }

        ConnectionGroup(const ConnectionGroup&) = delete;
        ConnectionGroup& operator=(const ConnectionGroup&) = delete;

        void disconnectAll() {
            std::vector<std::weak_ptr<detail::ConnectionState>> doomed;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                doomed.swap(connections_);
            }
            for (auto& weak : doomed) {
                if (auto state = weak.lock()) state->disconnectNow();
            }
        }

        size_t size() const {
            std::lock_guard<std::mutex> lock(mutex_);
            size_t count = 0;
            for (auto& weak : connections_) {
                if (auto state = weak.lock()) {
                    if (state->alive.load(std::memory_order_acquire)) ++count;
                }
            }
            return count;
        }

        void addState(const std::shared_ptr<detail::ConnectionState>& state) {
            std::lock_guard<std::mutex> lock(mutex_);
            if (connections_.size() > 32) {
                connections_.erase(
                    std::remove_if(connections_.begin(), connections_.end(),
                        [](const auto& weak) {
                            auto s = weak.lock();
                            return !s || !s->alive.load(std::memory_order_acquire);
                        }),
                    connections_.end());
            }
            connections_.push_back(state);
        }

    private:
        mutable std::mutex mutex_;
        std::vector<std::weak_ptr<detail::ConnectionState>> connections_;
    };

    // Qt 风格的“被动连接句柄”：析构不自动断连。
    // - 自动断连由 ConnectionGroup（元素析构时）负责；
    // - 需要单独断连时显式调用 conn.disconnect()；
    // - 因此 Connect(...) 可以安全地返回它，忽略返回值也没问题。
    class Connection {
    public:
        Connection() = default;
        Connection(std::shared_ptr<detail::ConnectionState> state) : state_(std::move(state)) {}
        ~Connection() = default;                 // 关键：不在这里自动 disconnect

        Connection(const Connection&) = default;
        Connection& operator=(const Connection&) = default;
        Connection(Connection&&) noexcept = default;
        Connection& operator=(Connection&&) noexcept = default;

        void disconnect() {
            if (state_) {
                state_->disconnectNow();
                state_.reset();
            }
        }

        bool isConnected() const {
            return state_ && state_->alive.load(std::memory_order_acquire);
        }
        explicit operator bool() const { return isConnected(); }

    private:
        std::shared_ptr<detail::ConnectionState> state_;
    };

    // 信号类：使用 Fire 避免宏冲突
    template <typename... TArgs>
    class ZSignal {
    public:
        using SlotType = std::function<void(TArgs...)>;

        ZSignal() = default;
        ~ZSignal() {
            std::vector<std::shared_ptr<ConnectionData>> doomed;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                doomed.swap(connections_);
            }
            for (auto& data : doomed) {
                if (data && data->state) data->state->kill();
            }
        }

        ZSignal(const ZSignal&) = delete;
        ZSignal& operator=(const ZSignal&) = delete;
        ZSignal(ZSignal&&) = delete;
        ZSignal& operator=(ZSignal&&) = delete;

        Connection connect(SlotType slot,
            ConnectionThread thread = ConnectionThread::CurrentThread,
            std::shared_ptr<ConnectionGroup> group = nullptr) {
            auto state = std::make_shared<detail::ConnectionState>();
            auto data = std::make_shared<ConnectionData>(std::move(slot), thread, state);

            state->disconnect = [this, weak = std::weak_ptr<ConnectionData>(data)]() {
                if (auto shared = weak.lock()) {
                    this->removeConnection(shared);
                }
                };

            {
                std::lock_guard<std::mutex> lock(mutex_);
                connections_.push_back(data);
            }

            if (group) {
                group->addState(state);
            }

            return Connection(state);
        }

        template<class Receiver, class Slot>
        Connection connect(Receiver* receiver, Slot&& slot,
            ConnectionThread thread = ConnectionThread::CurrentThread) {
            if (!receiver) return Connection();
            return receiver->Connect(*this, std::forward<Slot>(slot), thread);
        }

        void Fire(TArgs... targs) const {
            // 复用线程本地缓冲，避免每次触发都堆分配；
            // 重入（slot 内再次触发同一信号）时退回局部拷贝，保证正确性。
            static thread_local std::vector<std::shared_ptr<ConnectionData>> tlSnapshot;
            static thread_local int tlDepth = 0;
            std::vector<std::shared_ptr<ConnectionData>> reentrant;
            std::vector<std::shared_ptr<ConnectionData>>* snapshot = nullptr;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                if (tlDepth == 0) {
                    tlSnapshot.assign(connections_.begin(), connections_.end());
                    snapshot = &tlSnapshot;
                }
                else {
                    reentrant = connections_;
                    snapshot = &reentrant;
                }
                tlDepth++;
            }
            // RAII：slot 抛异常时也必须把 tlDepth 还原（否则本线程后续 Fire 永久走重入分支、tlSnapshot 残留旧连接）
            struct DepthGuard {
                int* depth; std::vector<std::shared_ptr<ConnectionData>>* snap;
                ~DepthGuard() {
                    (*depth)--;
                    if (*depth == 0) snap->clear();
                }
            } depthGuard{ &tlDepth, &tlSnapshot };

            for (auto& data : *snapshot) {
                if (!data || !data->state) continue;
                auto state = data->state;
                if (!state->alive.load(std::memory_order_acquire)) continue;
                switch (data->thread) {
                case ConnectionThread::CurrentThread:
                    data->slot(targs...);
                    break;
                case ConnectionThread::NewThread: {
                    auto tupleArgs = std::make_tuple(targs...);
                    std::thread([state, slot = data->slot, tupleArgs = std::move(tupleArgs)]() mutable {
                        if (!state->alive.load(std::memory_order_acquire)) return;
                        std::apply(slot, tupleArgs);
                        }).detach();
                    break;
                }
                case ConnectionThread::UIThread: {
                    auto tupleArgs = std::make_tuple(targs...);
                    detail::PostToUIThread([state, slot = data->slot, tupleArgs = std::move(tupleArgs)]() mutable {
                        if (!state->alive.load(std::memory_order_acquire)) return;
                        std::apply(slot, tupleArgs);
                        });
                    break;
                }
                }
            }
        }

        void operator()(TArgs... targs) const {
            Fire(std::forward<TArgs>(targs)...);
        }

    private:
        struct ConnectionData {
            SlotType slot;
            ConnectionThread thread;
            std::shared_ptr<detail::ConnectionState> state;

            ConnectionData(SlotType s, ConnectionThread t,
                std::shared_ptr<detail::ConnectionState> st)
                : slot(std::move(s)), thread(t), state(std::move(st)) {}
        };

        void removeConnection(const std::shared_ptr<ConnectionData>& data) {
            std::lock_guard<std::mutex> lock(mutex_);
            connections_.erase(
                std::remove(connections_.begin(), connections_.end(), data),
                connections_.end());
        }

        mutable std::mutex mutex_;
        std::vector<std::shared_ptr<ConnectionData>> connections_;
    };

    namespace detail {
        template<class> struct MemberFunctionOwner;
        template<class R, class C, class... A>
        struct MemberFunctionOwner<R(C::*)(A...)> { using type = C; };
        template<class R, class C, class... A>
        struct MemberFunctionOwner<R(C::*)(A...) const> { using type = C; };
        template<class R, class C, class... A>
        struct MemberFunctionOwner<R(C::*)(A...) noexcept> { using type = C; };
        template<class R, class C, class... A>
        struct MemberFunctionOwner<R(C::*)(A...) const noexcept> { using type = C; };
    }

    namespace detail { inline void RecordError(const wchar_t*, const std::wstring&); }

    enum class AsyncTaskStatus { Pending, Running, Completed, Canceled, Failed };

    struct AsyncCanceled : std::exception {
        const char* what() const noexcept override { return "ZufyUI async operation canceled"; }
    };

    class AsyncOwner {
    public:
        AsyncOwner() = default;
        template<class T>
        explicit AsyncOwner(const std::shared_ptr<T>& owner) : hasOwner_(true), owner_(owner) {}
        template<class T>
        explicit AsyncOwner(const std::weak_ptr<T>& owner) : hasOwner_(true), owner_(owner) {}
        bool IsAlive() const { return !hasOwner_ || !owner_.expired(); }
        bool HasOwner() const { return hasOwner_; }
        std::shared_ptr<void> Lock() const { return hasOwner_ ? owner_.lock() : std::shared_ptr<void>(); }
    private:
        bool hasOwner_ = false;
        std::weak_ptr<void> owner_;
    };

    namespace detail {
        struct AsyncProgressState {
            std::mutex mutex;
            std::atomic<bool> pending{false};
            float value = 0.0f;
            std::wstring message;
            std::function<void(float, const std::wstring&)> callback;
            AsyncOwner owner;
        };

        template<class T>
        struct AsyncTaskState {
            std::atomic<AsyncTaskStatus> status{AsyncTaskStatus::Pending};
            std::shared_ptr<std::atomic<bool>> cancel = std::make_shared<std::atomic<bool>>(false);
            std::mutex mutex;
            std::condition_variable cv;
            bool finished = false;
            std::optional<T> result;
            std::exception_ptr error;
            AsyncOwner owner;
            std::function<void(T)> onCompleted;
            std::function<void(std::exception_ptr)> onFailed;
            std::function<void()> onCanceled;
            std::shared_ptr<AsyncProgressState> progress;
        };
    }

    class AsyncCancelToken {
    public:
        AsyncCancelToken() = default;
        explicit AsyncCancelToken(std::shared_ptr<std::atomic<bool>> state) : state_(std::move(state)) {}
        bool IsCancellationRequested() const { return state_ && state_->load(std::memory_order_acquire); }
        void ThrowIfCancellationRequested() const { if (IsCancellationRequested()) throw AsyncCanceled(); }
    private:
        std::shared_ptr<std::atomic<bool>> state_;
    };

    class AsyncProgress {
    public:
        AsyncProgress() = default;
        explicit AsyncProgress(std::shared_ptr<detail::AsyncProgressState> state) : state_(std::move(state)) {}
        void Report(float value, const std::wstring& message = {});
    private:
        std::shared_ptr<detail::AsyncProgressState> state_;
    };

    inline void AsyncProgress::Report(float value, const std::wstring& message) {
        if (!state_) return;
        {
            std::lock_guard<std::mutex> lock(state_->mutex);
            state_->value = value;
            state_->message = message;
        }
        if (state_->pending.exchange(true)) return;
        auto state = state_;
        if (!detail::PostToUIThread([state]() {
            state->pending.store(false);
            float value = 0.0f;
            std::wstring message;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                value = state->value;
                message = state->message;
            }
            auto keepAlive = state->owner.Lock();
            if (state->owner.HasOwner() && !keepAlive) return;
            auto callback = state->callback;
            try {
                if (callback) callback(value, message);
            }
            catch (...) {
                detail::RecordError(L"Async", L"progress callback threw");
            }
            })) state_->pending.store(false);
    }

    template<class T>
    class AsyncTask {
    public:
        explicit AsyncTask(std::shared_ptr<detail::AsyncTaskState<T>> state) : state_(std::move(state)) {}
        bool Cancel() {
            if (!state_) return false;
            std::lock_guard<std::mutex> lock(state_->mutex);
            const AsyncTaskStatus s = state_->status.load(std::memory_order_acquire);
            if (s != AsyncTaskStatus::Running && s != AsyncTaskStatus::Pending) return false;
            state_->cancel->store(true, std::memory_order_release);
            return true;
        }
        bool IsCancellationRequested() const {
            return state_ && state_->cancel->load(std::memory_order_acquire);
        }
        AsyncTaskStatus GetStatus() const {
            return state_ ? state_->status.load(std::memory_order_acquire) : AsyncTaskStatus::Canceled;
        }
        AsyncCancelToken GetCancelToken() const {
            return state_ ? AsyncCancelToken(state_->cancel) : AsyncCancelToken();
        }
        bool Wait() {
            if (!state_) return false;
            std::unique_lock<std::mutex> lock(state_->mutex);
            state_->cv.wait(lock, [this]() { return state_->finished; });
            return true;
        }
    private:
        std::shared_ptr<detail::AsyncTaskState<T>> state_;
    };

    template<class T, class Work>
    std::shared_ptr<AsyncTask<T>> RunAsync(
        AsyncOwner owner,
        Work&& work,
        std::function<void(T)> onCompleted,
        std::function<void(std::exception_ptr)> onFailed = {},
        std::function<void(float, const std::wstring&)> onProgress = {},
        std::function<void()> onCanceled = {})
    {
        static_assert(!std::is_void_v<T>, "RunAsync<T> requires a non-void result type");
        static_assert(!std::is_reference_v<T>, "RunAsync<T> requires a non-reference result type");
        auto state = std::make_shared<detail::AsyncTaskState<T>>();
        state->owner = std::move(owner);
        state->onCompleted = std::move(onCompleted);
        state->onFailed = std::move(onFailed);
        state->onCanceled = std::move(onCanceled);
        state->progress = std::make_shared<detail::AsyncProgressState>();
        state->progress->owner = state->owner;
        state->progress->callback = std::move(onProgress);

        auto task = std::shared_ptr<AsyncTask<T>>(new AsyncTask<T>(state));
        state->status.store(AsyncTaskStatus::Running, std::memory_order_release);

        auto finish = [state](AsyncTaskStatus resultStatus, std::optional<T> result, std::exception_ptr error) {
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                if (state->status.load(std::memory_order_acquire) != AsyncTaskStatus::Running) return;
                if (state->cancel->load(std::memory_order_acquire)) resultStatus = AsyncTaskStatus::Canceled;
                state->status.store(resultStatus, std::memory_order_release);
                state->result = std::move(result);
                state->error = std::move(error);
                state->finished = true;
            }
            state->cv.notify_all();
            detail::PostToUIThread([state, resultStatus]() {
                auto keepAlive = state->owner.Lock();
                if (state->owner.HasOwner() && !keepAlive) return;
                std::optional<T> result;
                std::exception_ptr error;
                {
                    std::lock_guard<std::mutex> lock(state->mutex);
                    result = std::move(state->result);
                    error = state->error;
                }
                try {
                    if (resultStatus == AsyncTaskStatus::Completed) {
                        if (state->onCompleted && result) state->onCompleted(std::move(*result));
                    }
                    else if (resultStatus == AsyncTaskStatus::Canceled) {
                        if (state->onCanceled) state->onCanceled();
                    }
                    else if (resultStatus == AsyncTaskStatus::Failed) {
                        if (state->onFailed) state->onFailed(error);
                    }
                }
                catch (...) {
                    detail::RecordError(L"Async", L"completion callback threw");
                }
                });
        };

        try {
            std::thread([state, finish, work = std::forward<Work>(work)]() mutable {
                AsyncCancelToken token(state->cancel);
                AsyncProgress progress(state->progress);
                try {
                    T result = std::invoke(work, token, progress);
                    if (state->cancel->load(std::memory_order_acquire))
                        finish(AsyncTaskStatus::Canceled, std::nullopt, nullptr);
                    else
                        finish(AsyncTaskStatus::Completed, std::move(result), nullptr);
                }
                catch (...) {
                    if (state->cancel->load(std::memory_order_acquire))
                        finish(AsyncTaskStatus::Canceled, std::nullopt, nullptr);
                    else
                        finish(AsyncTaskStatus::Failed, std::nullopt, std::current_exception());
                }
                }).detach();
        }
        catch (...) {
            finish(AsyncTaskStatus::Failed, std::nullopt, std::current_exception());
        }
        return task;
    }

    template<class T, class Work>
    std::shared_ptr<AsyncTask<T>> RunAsync(
        Work&& work,
        std::function<void(T)> onCompleted,
        std::function<void(std::exception_ptr)> onFailed = {},
        std::function<void(float, const std::wstring&)> onProgress = {},
        std::function<void()> onCanceled = {})
    {
        return RunAsync<T>(AsyncOwner{}, std::forward<Work>(work),
            std::move(onCompleted), std::move(onFailed), std::move(onProgress), std::move(onCanceled));
    }

    namespace viewcore {
        struct Range {
            int first = 0;
            int last = -1;
            bool empty() const { return last < first; }
            int count() const { return empty() ? 0 : last - first + 1; }
        };

        struct ScrollAxis {
            float offset = 0.0f;
            float target = 0.0f;
            float viewport = 0.0f;
            float content = 0.0f;
            float maxOffset = 0.0f;

            void SetMetrics(float viewportSize, float contentSize) {
                viewport = max(0.0f, viewportSize);
                content = max(0.0f, contentSize);
                maxOffset = max(0.0f, content - viewport);
                offset = clamp(offset, 0.0f, maxOffset);
                target = clamp(target, 0.0f, maxOffset);
            }
            void Clamp() {
                offset = clamp(offset, 0.0f, maxOffset);
                target = clamp(target, 0.0f, maxOffset);
            }
            void ScrollTo(float value) { target = clamp(value, 0.0f, maxOffset); }
            void ScrollBy(float delta) { ScrollTo(target + delta); }
            void EnsureVisible(float start, float size) {
                const float end = start + max(0.0f, size);
                if (start < offset) ScrollTo(start);
                else if (end > offset + viewport) ScrollTo(end - viewport);
            }
            bool Update(float dt, float speed) {
                if (fabs(target - offset) <= 0.01f) { offset = target; return false; }
                offset += (target - offset) * min(1.0f, max(0.0f, speed) * dt);
                if (fabs(target - offset) <= 0.01f) offset = target;
                return true;
            }
            Range VisibleRange(float itemExtent, float overscan = 0.0f, int itemCount = -1) const {
                if (itemExtent <= 0.0f) return {};
                const float lo = max(0.0f, offset - max(0.0f, overscan));
                const float hi = offset + viewport + max(0.0f, overscan);
                int first = (int)floor(lo / itemExtent);
                int last = (int)floor(hi / itemExtent);
                if (first < 0) first = 0;
                if (itemCount >= 0 && last >= itemCount) last = itemCount - 1;
                if (last < first) return {};
                return { first, last };
            }
        };

        struct ScrollViewport {
            ScrollAxis x, y;
        };

        template<class T>
        class RecyclePool {
        public:
            using Factory = std::function<std::shared_ptr<T>()>;
            using ReleaseFn = std::function<void(T*)>;

            explicit RecyclePool(Factory factory = {}, ReleaseFn release = {}, size_t maxIdle = 64)
                : factory_(std::move(factory)), release_(std::move(release)), maxIdle_(maxIdle) {}

            std::shared_ptr<T> Acquire() {
                if (!idle_.empty()) {
                    auto item = std::move(idle_.back());
                    idle_.pop_back();
                    return item;
                }
                return factory_ ? factory_() : nullptr;
            }
            void Release(std::shared_ptr<T> item) {
                if (!item) return;
                if (release_) release_(item.get());
                if (idle_.size() < maxIdle_) idle_.push_back(std::move(item));
            }
            void Trim(size_t maxIdle) {
                maxIdle_ = maxIdle;
                while (idle_.size() > maxIdle_) idle_.pop_back();
            }
            void Clear() { idle_.clear(); }
            size_t IdleCount() const { return idle_.size(); }
            size_t MaxIdle() const { return maxIdle_; }
        private:
            Factory factory_;
            ReleaseFn release_;
            size_t maxIdle_ = 64;
            std::vector<std::shared_ptr<T>> idle_;
        };

        enum class FetchState { Idle, Loading, Ready, Failed, Canceled };

        template<class Result>
        class FetchFlow {
        public:
            using Work = std::function<Result(AsyncCancelToken, AsyncProgress)>;
            using Ready = std::function<void(Result)>;
            using Error = std::function<void(std::exception_ptr)>;
            using Progress = std::function<void(float, const std::wstring&)>;
            using Canceled = std::function<void()>;

            void Start(AsyncOwner owner, Work work, Ready ready, Error error = {}, Progress progress = {}, Canceled canceled = {}) {
                EnsureState();
                const uint64_t generation = ++state_->generation;
                if (task_) task_->Cancel();
                state_->state.store(FetchState::Loading, std::memory_order_release);
                auto state = state_;
                task_ = RunAsync<Result>(std::move(owner), std::move(work),
                    [state, generation, ready = std::move(ready)](Result result) {
                        if (generation != state->generation.load(std::memory_order_acquire)) return;
                        state->state.store(FetchState::Ready, std::memory_order_release);
                        if (ready) ready(std::move(result));
                    },
                    [state, generation, error = std::move(error)](std::exception_ptr e) {
                        if (generation != state->generation.load(std::memory_order_acquire)) return;
                        state->state.store(FetchState::Failed, std::memory_order_release);
                        if (error) error(e);
                    },
                    [state, generation, progress = std::move(progress)](float value, const std::wstring& message) {
                        if (generation != state->generation.load(std::memory_order_acquire)) return;
                        if (progress) progress(value, message);
                    },
                    [state, generation, canceled = std::move(canceled)]() {
                        if (generation != state->generation.load(std::memory_order_acquire)) return;
                        state->state.store(FetchState::Canceled, std::memory_order_release);
                        if (canceled) canceled();
                    });
            }
            void Cancel() {
                if (!state_) return;
                ++state_->generation;
                state_->state.store(FetchState::Canceled, std::memory_order_release);
                if (task_) task_->Cancel();
            }
            FetchState GetState() const {
                return state_ ? state_->state.load(std::memory_order_acquire) : FetchState::Idle;
            }
            bool Wait() { return task_ ? task_->Wait() : false; }
            explicit operator bool() const { return state_ != nullptr; }

        private:
            struct State {
                std::atomic<uint64_t> generation{ 0 };
                std::atomic<FetchState> state{ FetchState::Idle };
            };
            void EnsureState() { if (!state_) state_ = std::make_shared<State>(); }
            std::shared_ptr<State> state_;
            std::shared_ptr<AsyncTask<Result>> task_;
        };
    }

    class ConnectionOwner {
    protected:
        ConnectionOwner() : connectionGroup_(std::make_shared<ConnectionGroup>()) {}
        ~ConnectionOwner() = default;

        std::shared_ptr<ConnectionGroup> connectionGroup_;

    public:
        ConnectionOwner(const ConnectionOwner&) = delete;
        ConnectionOwner& operator=(const ConnectionOwner&) = delete;
        ConnectionOwner(ConnectionOwner&&) = delete;
        ConnectionOwner& operator=(ConnectionOwner&&) = delete;

        template<class... Args, class Slot>
        Connection Connect(ZSignal<Args...>& signal, Slot&& slot,
            ConnectionThread thread = ConnectionThread::CurrentThread) {
            static_assert(!std::is_member_function_pointer_v<std::decay_t<Slot>>,
                "Use Connect(receiver, signal, &Class::Method) or ConnectWeak for member functions");
            return signal.connect(std::forward<Slot>(slot), thread, connectionGroup_);
        }
    };

    template<class Receiver, class... Args, class Slot>
    Connection Connect(Receiver* receiver, ZSignal<Args...>& signal, Slot&& slot,
        ConnectionThread thread = ConnectionThread::CurrentThread) {
        if (!receiver) return Connection();
        if constexpr (std::is_member_function_pointer_v<std::decay_t<Slot>>) {
            using Owner = typename detail::MemberFunctionOwner<std::decay_t<Slot>>::type;
            static_assert(std::is_base_of_v<Owner, Receiver>,
                "Connect(receiver, signal, &Class::Method): Class must be a base of Receiver");
            return receiver->Connect(signal,
                [receiver, fn = std::forward<Slot>(slot)](Args... args) mutable {
                    std::invoke(fn, receiver, args...);
                }, thread);
        } else {
            return receiver->Connect(signal, std::forward<Slot>(slot), thread);
        }
    }

    template<class T, class... Args, class Slot>
    Connection ConnectWeak(const std::shared_ptr<T>& self, ZSignal<Args...>& signal, Slot&& slot,
        ConnectionThread thread = ConnectionThread::CurrentThread) {
        if (!self) return Connection();
        static_assert(
            std::is_invocable_v<Slot&, T*, Args...> ||
            std::is_invocable_v<Slot&, T&, Args...>,
            "ConnectWeak: slot must accept T* or T& as its first parameter");
        if constexpr (std::is_member_function_pointer_v<std::decay_t<Slot>>) {
            using Owner = typename detail::MemberFunctionOwner<std::decay_t<Slot>>::type;
            static_assert(std::is_base_of_v<Owner, T>,
                "ConnectWeak: member function class must be a base of T");
        }
        std::weak_ptr<T> weak = self;
        auto forwarder = [weak, fn = std::forward<Slot>(slot)](Args... args) mutable {
            if (auto sp = weak.lock()) {
                if constexpr (std::is_invocable_v<Slot&, T*, Args...>) {
                    std::invoke(fn, sp.get(), args...);
                } else {
                    std::invoke(fn, *sp, args...);
                }
            }
        };
        return self->Connect(signal, std::move(forwarder), thread);
    }

    // ========== 字体管理 ==========
    struct FontSpec {
        std::wstring familyName = L"Segoe UI";
        float size = 14.0f;
        DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL;
        DWRITE_FONT_STYLE style = DWRITE_FONT_STYLE_NORMAL;
        DWRITE_FONT_STRETCH stretch = DWRITE_FONT_STRETCH_NORMAL;
        std::wstring locale = L"en-us";

        bool operator==(const FontSpec& other) const {
            return familyName == other.familyName &&
                size == other.size &&
                weight == other.weight &&
                style == other.style &&
                stretch == other.stretch &&
                locale == other.locale;
        }
        bool operator!=(const FontSpec& other) const { return !(*this == other); }
    };

    // ============================ 主题（语义色板 + 字体） ============================
    // 按“角色”而非控件命名：换肤/深色/高对比度只需换一套 Theme，控件取色走 Role。
    enum class ThemeRole : int {
        Text, TextSecondary, TextDisabled, TextOnAccent,
        Surface, SurfaceAlt, SurfaceRaised, Backdrop, Overlay,
        Control, ControlHover, ControlPressed, ControlDisabled,
        Accent, AccentHover, AccentPressed,
        Border, Divider, FocusRing, Selection,
        ScrollTrack, ScrollThumb, ScrollThumbHover,
        Danger, Warning, Success, Info,
        Shadow,
        Count
    };

    struct Theme {
        Color colors[(int)ThemeRole::Count];
        FontSpec font, fontCaption, fontMono;
        float cornerRadius = 8.0f;
        float surfaceOpacity = 0.40f;
        bool  isDark = false;
        std::wstring name;

        Theme() { for (int i = 0; i < (int)ThemeRole::Count; ++i) colors[i] = Color(0, 0, 0, 1); }
        Color Get(ThemeRole r) const { return colors[(int)r]; }
        void  Set(ThemeRole r, Color c) { colors[(int)r] = c; }

        static Theme Light();
        static Theme Dark();
        static Theme HighContrast();
    };

    inline Theme Theme::Light() {
        Theme t; t.isDark = false; t.name = L"Light";
        // 基准 = ListView 调色（调得最好的一套）；相近同义色已合并
        t.Set(ThemeRole::Text,           Color::FromArgb(255, 0, 0, 0));        // list text #000000
        t.Set(ThemeRole::TextSecondary,  Color::FromArgb(255, 90, 90, 90));     // #5A5A5A（合并 #5C5C5C/#737373）
        t.Set(ThemeRole::TextDisabled,   Color::FromArgb(255, 150, 150, 150));  // #969696（合并 #999999 文字/#A0A0A0）
        t.Set(ThemeRole::TextOnAccent,   Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::Surface,        Color::FromArgb(255, 255, 255, 255));  // list bg #FFFFFF
        t.Set(ThemeRole::SurfaceAlt,     Color::FromArgb(255, 243, 243, 243));  // 控件底（合并 #F5F5F5/#F3F3F3）
        t.Set(ThemeRole::SurfaceRaised,  Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::Backdrop,       Color::FromArgb(255, 255, 255, 255));  // 窗口/背景基色：浅色=纯白
        t.Set(ThemeRole::Overlay,        Color::FromArgb(60, 0, 0, 0));
        t.Set(ThemeRole::Control,        Color::FromArgb(255, 243, 243, 243));  // #F3F3F3（合并 #F2F2F2）
        t.Set(ThemeRole::ControlHover,   Color::FromArgb(255, 230, 230, 230));  // list hover #E6E6E6
        t.Set(ThemeRole::ControlPressed, Color::FromArgb(255, 214, 214, 214));  // #D6D6D6（合并 #D2D2D2/#D9D9D9）
        t.Set(ThemeRole::ControlDisabled,Color::FromArgb(255, 237, 237, 237));  // #EDEDED（合并 #E0E0E0/#EEEEEE）
        t.Set(ThemeRole::Accent,         Color::FromArgb(255, 0, 120, 214));    // list indicator #0078D6（合并 #0078D4/#0078D7）
        t.Set(ThemeRole::AccentHover,    Color::FromArgb(255, 26, 140, 228));   // #1A8CE4
        t.Set(ThemeRole::AccentPressed,  Color::FromArgb(255, 0, 90, 170));     // #005AAA（合并 #0064B4）
        t.Set(ThemeRole::Border,         Color::FromArgb(255, 153, 153, 153));  // list border #999999（合并 #9E9E9E/#8C8C8C）
        t.Set(ThemeRole::Divider,        Color::FromArgb(255, 204, 204, 204));  // #CCCCCC（网格/分隔，合并 #C8C8C8/#D1D1D1）
        t.Set(ThemeRole::FocusRing,      Color::FromArgb(255, 0, 120, 214));
        t.Set(ThemeRole::Selection,      Color::FromArgb(255, 178, 217, 255));  // list selected #B2D9FF
        t.Set(ThemeRole::ScrollTrack,    Color::FromArgb(204, 230, 230, 230));  // list scroll track #E6E6E6 a204
        t.Set(ThemeRole::ScrollThumb,    Color::FromArgb(230, 128, 128, 128));  // list thumb #808080 a230
        t.Set(ThemeRole::ScrollThumbHover, Color::FromArgb(255, 76, 76, 76));   // #4C4C4C
        t.Set(ThemeRole::Danger,         Color::FromArgb(255, 196, 43, 28));    // #C42B1C（合并 #CC2121/#DB3333/#DC2828）
        t.Set(ThemeRole::Warning,        Color::FromArgb(255, 224, 152, 20));   // #E09814
        t.Set(ThemeRole::Success,        Color::FromArgb(255, 16, 124, 16));    // #107C10
        t.Set(ThemeRole::Info,           Color::FromArgb(255, 0, 120, 214));
        t.Set(ThemeRole::Shadow,         Color::FromArgb(56, 0, 0, 0));       // 浅色：淡黑影
        return t;
    }

    inline Theme Theme::Dark() {
        Theme t; t.isDark = true; t.name = L"Dark";
        t.Set(ThemeRole::Text, Color::FromArgb(255, 235, 235, 235));
        t.Set(ThemeRole::TextSecondary, Color::FromArgb(255, 178, 178, 178));
        t.Set(ThemeRole::TextDisabled, Color::FromArgb(255, 120, 120, 120));
        t.Set(ThemeRole::TextOnAccent, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::Surface, Color::FromArgb(255, 32, 32, 32));
        t.Set(ThemeRole::SurfaceAlt, Color::FromArgb(255, 43, 43, 43));
        t.Set(ThemeRole::SurfaceRaised, Color::FromArgb(255, 50, 50, 50));
        t.Set(ThemeRole::Backdrop, Color::FromArgb(255, 0, 0, 0));   // 深色=纯黑
        t.Set(ThemeRole::Overlay, Color::FromArgb(120, 0, 0, 0));
        t.Set(ThemeRole::Control, Color::FromArgb(255, 58, 58, 58));
        t.Set(ThemeRole::ControlHover, Color::FromArgb(255, 74, 74, 74));
        t.Set(ThemeRole::ControlPressed, Color::FromArgb(255, 90, 90, 90));
        t.Set(ThemeRole::ControlDisabled, Color::FromArgb(255, 48, 48, 48));
        t.Set(ThemeRole::Accent, Color::FromArgb(255, 76, 194, 255));
        t.Set(ThemeRole::AccentHover, Color::FromArgb(255, 110, 205, 255));
        t.Set(ThemeRole::AccentPressed, Color::FromArgb(255, 40, 160, 220));
        t.Set(ThemeRole::Border, Color::FromArgb(255, 90, 90, 90));
        t.Set(ThemeRole::Divider, Color::FromArgb(255, 70, 70, 70));
        t.Set(ThemeRole::FocusRing, Color::FromArgb(255, 76, 194, 255));
        t.Set(ThemeRole::Selection, Color::FromArgb(255, 38, 79, 120));
        t.Set(ThemeRole::ScrollTrack, Color::FromArgb(200, 60, 60, 60));
        t.Set(ThemeRole::ScrollThumb, Color::FromArgb(230, 130, 130, 130));
        t.Set(ThemeRole::ScrollThumbHover, Color::FromArgb(255, 180, 180, 180));
        t.Set(ThemeRole::Danger, Color::FromArgb(255, 255, 99, 71));
        t.Set(ThemeRole::Warning, Color::FromArgb(255, 255, 185, 0));
        t.Set(ThemeRole::Success, Color::FromArgb(255, 108, 203, 95));
        t.Set(ThemeRole::Info, Color::FromArgb(255, 76, 194, 255));
        t.Set(ThemeRole::Shadow, Color::FromArgb(150, 0, 0, 0));   // 深色：黑影更重才有层次
        return t;
    }

    inline Theme Theme::HighContrast() {
        Theme t; t.isDark = true; t.name = L"HighContrast"; t.cornerRadius = 0.0f; t.surfaceOpacity = 1.0f;   // 扁平、不透明
        t.Set(ThemeRole::Text, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::TextSecondary, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::TextDisabled, Color::FromArgb(255, 160, 160, 160));
        t.Set(ThemeRole::TextOnAccent, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::Surface, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::SurfaceAlt, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::SurfaceRaised, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::Backdrop, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::Overlay, Color::FromArgb(160, 0, 0, 0));
        t.Set(ThemeRole::Control, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::ControlHover, Color::FromArgb(255, 40, 40, 40));
        t.Set(ThemeRole::ControlPressed, Color::FromArgb(255, 60, 60, 60));
        t.Set(ThemeRole::ControlDisabled, Color::FromArgb(255, 20, 20, 20));
        t.Set(ThemeRole::Accent, Color::FromArgb(255, 255, 255, 0));
        t.Set(ThemeRole::AccentHover, Color::FromArgb(255, 255, 255, 0));
        t.Set(ThemeRole::AccentPressed, Color::FromArgb(255, 220, 220, 0));
        t.Set(ThemeRole::Border, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::Divider, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::FocusRing, Color::FromArgb(255, 255, 255, 0));
        t.Set(ThemeRole::Selection, Color::FromArgb(255, 255, 255, 0));
        t.Set(ThemeRole::ScrollTrack, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::ScrollThumb, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::ScrollThumbHover, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::Danger, Color::FromArgb(255, 255, 120, 120));   // 亮红（黑底可读）
        t.Set(ThemeRole::Warning, Color::FromArgb(255, 255, 255, 0));    // 黄
        t.Set(ThemeRole::Success, Color::FromArgb(255, 128, 255, 128));  // 亮绿
        t.Set(ThemeRole::Info, Color::FromArgb(255, 128, 192, 255));     // 亮蓝
        t.Set(ThemeRole::Shadow, Color::FromArgb(255, 0, 0, 0));         // 高对比：纯黑实影
        return t;
    }

    struct FontSpecHash {
        size_t operator()(const FontSpec& spec) const {
            size_t h = std::hash<std::wstring>()(spec.familyName);
            h ^= std::hash<float>()(spec.size) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<int>()((int)spec.weight) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<int>()((int)spec.style) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<int>()((int)spec.stretch) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<std::wstring>()(spec.locale) + 0x9e3779b9 + (h << 6) + (h >> 2);
            return h;
        }
    };

    // 全局字体管理器：单例，持有唯一的 DWriteFactory 和 IDWriteTextFormat 缓存
    // 全局文本布局缓存 key：文本 + 格式 + 量化后的宽高（0.5 DIP）+ noWrap + mode(0=原始,1=显示)
    struct TextLayoutKey {
        std::wstring text; const void* fmt; int w2, h2; bool noWrap; int mode;
        int hAlign = 0, vAlign = 0, ls2 = 0, maxLines = 0;   // mode=2（带对齐/行距/多行装饰）用
        bool operator==(const TextLayoutKey& o) const {
            return fmt == o.fmt && w2 == o.w2 && h2 == o.h2 && noWrap == o.noWrap && mode == o.mode &&
                hAlign == o.hAlign && vAlign == o.vAlign && ls2 == o.ls2 && maxLines == o.maxLines && text == o.text;
        }
    };
    struct TextLayoutKeyHash {
        size_t operator()(const TextLayoutKey& k) const {
            size_t h = std::hash<std::wstring>{}(k.text);
            h ^= std::hash<const void*>{}(k.fmt) + 0x9e3779b9u + (h << 6) + (h >> 2);
            h ^= (size_t)(k.w2 * 73856093) ^ (size_t)(k.h2 * 19349663) ^ (size_t)(k.noWrap ? 1 : 0) ^ (size_t)(k.mode * 83492791);
            h ^= (size_t)(k.hAlign * 2654435761u) ^ (size_t)(k.vAlign * 40503)
               ^ (size_t)(k.ls2 * 2246822519u) ^ (size_t)(k.maxLines * 3266489917u);
            return h;
        }
    };

    class FontManager {
    public:
        static FontManager& Instance() {
            static FontManager instance;
            return instance;
        }

        IDWriteFactory* GetFactory() {
            std::call_once(factoryOnce_, [this]() {
                DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), &dwriteFactory_);
            });
            return dwriteFactory_.Get();
        }

        // 按 spec 获取共享的 IDWriteTextFormat（带缓存）
        // Install an application-owned DirectWrite collection once, before any
        // format/layout is created. The collection is AddRef'ed internally.
        // Returns false if a cache already exists or a collection is installed.
        bool SetAppFontCollection(IDWriteFontCollection* collection) {
            if (!collection) return false;
            std::lock_guard<std::mutex> lock(mtx_);
            if (appFontCollection_ || !formatCache_.empty() || !layoutCache_.empty()) return false;
            appFontCollection_ = collection;
            return true;
        }

        IDWriteTextFormat* GetFormat(const FontSpec& spec) {
            ComPtr<IDWriteFontCollection> appCollection;
            {
                std::lock_guard<std::mutex> lock(mtx_);
                auto it = formatCache_.find(spec);
                if (it != formatCache_.end()) return it->second.Get();
                if (appFontCollection_) {
                    UINT32 index = 0; BOOL exists = FALSE;
                    if (SUCCEEDED(appFontCollection_->FindFamilyName(spec.familyName.c_str(), &index, &exists)) && exists)
                        appCollection = appFontCollection_;
                }
            }
            IDWriteFactory* factory = GetFactory();
            if (!factory) return nullptr;

            ComPtr<IDWriteTextFormat> fmt;
            HRESULT hr = factory->CreateTextFormat(
                spec.familyName.c_str(), appCollection.Get(),
                spec.weight, spec.style, spec.stretch,
                spec.size, spec.locale.c_str(), &fmt);
            if (FAILED(hr) || !fmt) return nullptr;

            fmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

            std::lock_guard<std::mutex> lock(mtx_);
            auto ins = formatCache_.emplace(spec, std::move(fmt));   // 并发下保留先到的
            return ins.first->second.Get();
        }

        // ---- 全局文本布局缓存（跨所有控件共享，避免每帧每单元格 CreateTextLayout）----
        // 返回值是**强引用 ComPtr**：调用方持有期间，即使该条目随后被 FIFO 淘汰，layout 对象也不会失效
        //（裸借用 + 有界淘汰 = 悬垂；这是之前崩溃的根因，返回值类型已从裸指针改为 ComPtr）。
        // 缓存对象**只读**：调用方不得再对返回的 layout 做 SetTextAlignment/SetLineSpacing/SetTrimming。
        // formatCache_ 永不淘汰 → 同一 FontSpec 永远返回同一 IDWriteTextFormat*。
        ComPtr<IDWriteTextLayout> GetRawLayout(const std::wstring& text, IDWriteTextFormat* fmt,
            float maxWidth, float maxHeight, bool noWrap) {
            return GetOrCreate(text, fmt, maxWidth, maxHeight, noWrap, 0);
        }
        // 显示布局：按【原文本】缓存截断后的最终 layout（命中即跳过整段截断计算）
        ComPtr<IDWriteTextLayout> GetDisplayLayout(const std::wstring& origText, IDWriteTextFormat* fmt,
            float maxWidth, float maxHeight, bool noWrap) {
            if (!fmt || origText.empty() || maxWidth <= 0.0f || maxHeight <= 0.0f) return nullptr;
            std::lock_guard<std::mutex> lock(mtx_);
            auto it = layoutCache_.find(Key(origText, fmt, maxWidth, maxHeight, noWrap, 1));
            return (it != layoutCache_.end()) ? it->second : nullptr;
        }
        void CacheDisplayLayout(const std::wstring& origText, IDWriteTextFormat* fmt,
            float maxWidth, float maxHeight, bool noWrap, IDWriteTextLayout* layout) {
            if (!fmt || origText.empty() || !layout) return;
            Store(Key(origText, fmt, maxWidth, maxHeight, noWrap, 1), layout);
        }

        // ---- 带装饰参数的布局缓存（对齐/行距/最大行数都进 key；Label 等走这条）----
        // 返回**共享** layout，调用方不得再 SetTextAlignment/SetLineSpacing/SetTrimming 修改它。
        // 装饰参数用 int 传（调用方枚举值直接转 int：HAlign/VAlign 0=起始、1=中、2=末）。
        ComPtr<IDWriteTextLayout> GetStyledLayout(const std::wstring& text, IDWriteTextFormat* fmt,
            float w, float h, bool noWrap, int hAlign, int vAlign, float lineSpacing, int maxLines) {
            if (!fmt || text.empty() || w <= 0.0f || h <= 0.0f) return nullptr;
            TextLayoutKey key = StyledKey(text, fmt, w, h, noWrap, 2, hAlign, vAlign, lineSpacing, maxLines);
            {
                std::lock_guard<std::mutex> lock(mtx_);
                auto it = layoutCache_.find(key);
                if (it != layoutCache_.end() && it->second) return it->second;
            }
            IDWriteFactory* factory = GetFactory();
            if (!factory) return nullptr;
            ComPtr<IDWriteTextLayout> layout;
            if (FAILED(factory->CreateTextLayout(text.c_str(), (UINT32)text.length(), fmt, w, h, &layout)) || !layout) return nullptr;
            ApplyDecorations(layout.Get(), factory, fmt, noWrap, hAlign, vAlign, lineSpacing, maxLines);
            Store(std::move(key), layout.Get());
            return layout;
        }
        // 显示布局（按【原文本】缓存截断后的结果，含装饰）：命中即跳过整段截断计算
        ComPtr<IDWriteTextLayout> GetStyledDisplayLayout(const std::wstring& origText, IDWriteTextFormat* fmt,
            float w, float h, bool noWrap, int hAlign, int vAlign, float lineSpacing, int maxLines) {
            if (!fmt || origText.empty() || w <= 0.0f || h <= 0.0f) return nullptr;
            std::lock_guard<std::mutex> lock(mtx_);
            auto it = layoutCache_.find(StyledKey(origText, fmt, w, h, noWrap, 3, hAlign, vAlign, lineSpacing, maxLines));
            return (it != layoutCache_.end()) ? it->second : nullptr;
        }
        void CacheStyledDisplayLayout(const std::wstring& origText, IDWriteTextFormat* fmt,
            float w, float h, bool noWrap, int hAlign, int vAlign, float lineSpacing, int maxLines,
            IDWriteTextLayout* layout) {
            if (!fmt || origText.empty() || !layout) return;
            Store(StyledKey(origText, fmt, w, h, noWrap, 3, hAlign, vAlign, lineSpacing, maxLines), layout);
        }

        // 设置全局默认字体，触发 GlobalFontChanged 让所有未覆盖的控件重建
        void SetGlobalFont(const FontSpec& spec) {
            globalFont_ = spec;
            GlobalFontChanged();
        }

        const FontSpec& GetGlobalFont() const { return globalFont_; }

        ZSignal<> GlobalFontChanged;

    private:
        FontManager() = default;
        FontManager(const FontManager&) = delete;
        FontManager& operator=(const FontManager&) = delete;

        TextLayoutKey Key(const std::wstring& text, IDWriteTextFormat* fmt, float w, float h, bool noWrap, int mode) {
            return TextLayoutKey{ text, fmt, (int)std::lround(w * 2.0f), (int)std::lround(h * 2.0f), noWrap, mode };
        }
        TextLayoutKey StyledKey(const std::wstring& text, IDWriteTextFormat* fmt, float w, float h,
            bool noWrap, int mode, int hAlign, int vAlign, float lineSpacing, int maxLines) {
            return TextLayoutKey{ text, fmt, (int)std::lround(w * 2.0f), (int)std::lround(h * 2.0f), noWrap, mode,
                                  hAlign, vAlign, (int)std::lround(lineSpacing * 100.0f), maxLines };
        }
        static void ApplyDecorations(IDWriteTextLayout* layout, IDWriteFactory* factory, IDWriteTextFormat* fmt,
            bool noWrap, int hAlign, int vAlign, float lineSpacing, int maxLines) {
            if (!layout) return;
            layout->SetWordWrapping(noWrap ? DWRITE_WORD_WRAPPING_NO_WRAP : DWRITE_WORD_WRAPPING_WRAP);
            if (lineSpacing > 0.0f)
                layout->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, lineSpacing, lineSpacing * 0.8f);
            if (maxLines > 0) {
                DWRITE_LINE_METRICS lm{};
                UINT32 lc = 0;
                layout->GetLineMetrics(&lm, 1, &lc);
                float lh = lm.height > 0 ? lm.height : layout->GetFontSize() * 1.4f;
                layout->SetMaxHeight(maxLines * lh);
                ComPtr<IDWriteInlineObject> trimmingSign;
                if (SUCCEEDED(factory->CreateEllipsisTrimmingSign(fmt, &trimmingSign))) {
                    DWRITE_TRIMMING trimming{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                    layout->SetTrimming(&trimming, trimmingSign.Get());
                }
            }
            switch (hAlign) {
            case 1:  layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);   break;
            case 2:  layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING); break;
            default: layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);  break;
            }
            switch (vAlign) {
            case 1:  layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); break;
            case 2:  layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);    break;
            default: layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);   break;
            }
        }
        void Store(TextLayoutKey key, IDWriteTextLayout* layout) {
            if (!layout) return;
            std::lock_guard<std::mutex> lock(mtx_);
            auto exist = layoutCache_.find(key);
            if (exist != layoutCache_.end()) { exist->second = layout; return; }   // 已存在：覆盖，不 push fifo（防 map/fifo 不同步）
            if (layoutCache_.size() >= kLayoutCacheMax) {   // 有界：一次淘汰最旧的 1/4
                size_t toDrop = layoutCache_.size() / 4 + 1;
                for (size_t i = 0; i < toDrop && !layoutFifo_.empty(); ++i) {
                    layoutCache_.erase(layoutFifo_.front());
                    layoutFifo_.pop_front();
                }
            }
            layoutCache_[key] = layout;              // ComPtr 赋值会 AddRef
            layoutFifo_.push_back(std::move(key));
        }
        ComPtr<IDWriteTextLayout> GetOrCreate(const std::wstring& text, IDWriteTextFormat* fmt,
            float w, float h, bool noWrap, int mode) {
            if (!fmt || text.empty() || w <= 0.0f || h <= 0.0f) return nullptr;
            TextLayoutKey key = Key(text, fmt, w, h, noWrap, mode);
            {
                std::lock_guard<std::mutex> lock(mtx_);
                auto it = layoutCache_.find(key);
                if (it != layoutCache_.end() && it->second) return it->second;
            }
            IDWriteFactory* factory = GetFactory();
            if (!factory) return nullptr;
            ComPtr<IDWriteTextLayout> layout;
            if (FAILED(factory->CreateTextLayout(text.c_str(), (UINT32)text.length(), fmt, w, h, &layout)) || !layout) return nullptr;
            if (noWrap) layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            Store(std::move(key), layout.Get());
            return layout;
        }

        ComPtr<IDWriteFactory> dwriteFactory_;
        ComPtr<IDWriteFontCollection> appFontCollection_;
        std::once_flag factoryOnce_;
        mutable std::mutex mtx_;   // 保护 formatCache_ / layoutCache_ / layoutFifo_（防未来跨线程调用）
        std::unordered_map<FontSpec, ComPtr<IDWriteTextFormat>, FontSpecHash> formatCache_;   // 契约：永不淘汰
        // 全局文本布局缓存（跨控件共享；有界 FIFO）
        static constexpr size_t kLayoutCacheMax = 400;
        std::unordered_map<TextLayoutKey, ComPtr<IDWriteTextLayout>, TextLayoutKeyHash> layoutCache_;
        std::deque<TextLayoutKey> layoutFifo_;
        FontSpec globalFont_;
    };

    class UIElement;  // 前向声明
    class TabView;

    namespace UIZSignals {
        // 叠加绘制（参数：所属窗口, 渲染目标）。订阅者必须按窗口过滤，避免把 A 窗口的弹层画到 B 窗口。
        inline ZSignal<Window*, ID2D1RenderTarget*> DrawOverlay;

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

} // namespace ZufyUI (temporarily closed for a namespace-clean include)
#include "ZufyUIStyle.h"
namespace ZufyUI {

StyleSnapshot ResolveElementStyle(
    const UIElement* element, std::wstring_view part,
    StyleState state, const StyleSnapshot& fluentDefaults,
    int itemIndex = -1, int subItemIndex = -1,
    std::wstring_view controlType = {});

Size ApplyStyleTemplateMeasure(const Window* window, const UIElement* element,
    const Size& available, const Size& proposed);
Rect ApplyStyleTemplateArrange(const Window* window, const UIElement* element,
    const Size& desired, const Rect& proposed);

    // 主题管理器：应用级主题 + 硬编码色的“色差重映射” + 变更广播/钩子
    class ThemeManager {
    public:
        static Theme& AppTheme() { static Theme t = Theme::Light(); return t; }

        static void SetAppTheme(const Theme& t) {
            AppTheme() = t;
            bool prev = applyingTheme_; applyingTheme_ = true;   // Hook 里若碰实例颜色，不误标“用户设色”
            for (auto& h : HookList()) if (h.second) h.second(AppTheme());   // 把主题推给各控件的默认值
            applyingTheme_ = prev;
            UIZSignals::ThemeChanged.Fire(nullptr);              // 应用级：所有窗口刷新
        }
        static void SetLightAppTheme() { SetAppTheme(Theme::Light()); }
        static void SetDarkAppTheme()  { SetAppTheme(Theme::Dark()); }
        static bool IsDark() { return AppTheme().isDark; }
        static void SetSurfaceOpacity(float opacity) {
            Theme t = AppTheme();
            t.surfaceOpacity = clamp(opacity, 0.0f, 1.0f);
            SetAppTheme(t);
        }
        static float GetSurfaceOpacity() { return AppTheme().surfaceOpacity; }

        // 各控件头文件自查注册“把主题应用到自己的默认值”的钩子。
        //   返回 HookHandle：**析构时自动断开**（RAII）。想让它一直有效就持有这个句柄；
        //   库内部的固定钩子用 RegisterHookPermanent（句柄存库内，不随局部变量销毁）。
        class HookHandle {
        public:
            HookHandle() = default;
            ~HookHandle() { Reset(); }
            HookHandle(HookHandle&& o) noexcept : fn_(std::move(o.fn_)) {}
            HookHandle& operator=(HookHandle&& o) noexcept { Reset(); fn_ = std::move(o.fn_); return *this; }
            HookHandle(const HookHandle&) = delete;
            HookHandle& operator=(const HookHandle&) = delete;
            void Disconnect() { Reset(); }
            bool Valid() const { return (bool)fn_; }
        private:
            friend class ThemeManager;
            explicit HookHandle(std::function<void()> fn) : fn_(std::move(fn)) {}
            void Reset() { if (fn_) { auto f = std::move(fn_); fn_ = nullptr; f(); } }
            std::function<void()> fn_;
        };
        static std::vector<std::pair<uint64_t, std::function<void(const Theme&)>>>& HookList() { static std::vector<std::pair<uint64_t, std::function<void(const Theme&)>>> v; return v; }
        static uint64_t& NextHookId() { static uint64_t n = 0; return n; }
        static std::vector<HookHandle>& PermanentHooks() { static std::vector<HookHandle> v; return v; }
        static HookHandle RegisterHook(std::function<void(const Theme&)> fn) {
            if (!fn) return HookHandle();
            uint64_t id = ++NextHookId();
            HookList().push_back({ id, std::move(fn) });
            return HookHandle([id]() {
                auto& v = HookList();
                for (auto it = v.begin(); it != v.end(); ++it) if (it->first == id) { v.erase(it); return; }
                });
        }
        static void RegisterHookPermanent(std::function<void(const Theme&)> fn) { HookHandle h = RegisterHook(std::move(fn)); if (h.Valid()) PermanentHooks().push_back(std::move(h)); }

        // 子树应用器：切换主题时对“已存在的控件实例”逐个套用颜色（递归子树）。同样返回可断开的 HookHandle。
        static std::vector<std::pair<uint64_t, std::function<void(UIElement*, const Theme&)>>>& SubtreeApplierList() { static std::vector<std::pair<uint64_t, std::function<void(UIElement*, const Theme&)>>> v; return v; }
        static std::vector<HookHandle>& PermanentAppliers() { static std::vector<HookHandle> v; return v; }
        static HookHandle RegisterSubtreeApplier(std::function<void(UIElement*, const Theme&)> fn) {
            if (!fn) return HookHandle();
            uint64_t id = ++NextHookId();
            SubtreeApplierList().push_back({ id, std::move(fn) });
            return HookHandle([id]() {
                auto& v = SubtreeApplierList();
                for (auto it = v.begin(); it != v.end(); ++it) if (it->first == id) { v.erase(it); return; }
                });
        }
        static void RegisterSubtreeApplierPermanent(std::function<void(UIElement*, const Theme&)> fn) { HookHandle h = RegisterSubtreeApplier(std::move(fn)); if (h.Valid()) PermanentAppliers().push_back(std::move(h)); }
        static bool IsApplying() { return applyingTheme_; }   // 主题套用中（控件设色接口据此区分“用户设色”）
        static void ApplyToSubtree(UIElement* root, const Theme& t) {
            struct Guard { bool& flag; bool prev; ~Guard() { flag = prev; } } g{ applyingTheme_, applyingTheme_ };
            applyingTheme_ = true;
            for (auto& applier : SubtreeApplierList()) if (applier.second) applier.second(root, t);
        }

        // 色差重映射：任意硬编码色 → 主题色（精确表；未命中原样返回，保留原 alpha）
        static void SetColorMap(std::unordered_map<uint32_t, Color> m) { MapTable() = std::move(m); }
        static std::unordered_map<uint32_t, Color>& MapTable() { static std::unordered_map<uint32_t, Color> m; return m; }
        static Color Map(const Color& c) {
            auto& m = MapTable();
            if (m.empty()) return c;
            auto it = m.find(PackRgb(c));
            if (it == m.end()) return c;
            return Color(it->second.r, it->second.g, it->second.b, c.a);
        }
        // ---- 跟随系统 / 测试钩子 ----
        static void SetFollowSystem(bool on) { followSystem_ = on; ApplyResolved(); }
        static bool IsFollowingSystem() { return followSystem_; }
        // 测试：模拟系统主题（绕过注册表/SPI）。enable=false 恢复手设主题。
        static void DebugForceSystemTheme(bool enable, bool dark, bool highContrast) {
            forceEnabled_ = enable; forceDark_ = dark; forceHC_ = highContrast; ApplyResolved();
        }
        static bool IsForceEnabled() { return forceEnabled_; }
        // ---- 系统主题（窗口周边/系统外观用它，而不是当前窗口主题） ----
        static bool SystemPrefersDark() {
            DWORD v = 1, sz = sizeof(v), type = 0; HKEY k;
            if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &k) == ERROR_SUCCESS) {
                if (RegQueryValueExW(k, L"AppsUseLightTheme", nullptr, &type, (LPBYTE)&v, &sz) != ERROR_SUCCESS) v = 1;
                RegCloseKey(k);
            }
            return v == 0;   // 0 = 深色
        }
        static Color SystemAccent() {
            DWORD v = 0, sz = sizeof(v), type = 0; HKEY k;
            if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\DWM", 0, KEY_READ, &k) == ERROR_SUCCESS) {
                RegQueryValueExW(k, L"AccentColor", nullptr, &type, (LPBYTE)&v, &sz);   // 0xAABBGGRR
                RegCloseKey(k);
            }
            if (v == 0 || (v & 0xFFFFFF) == 0) v = 0xFF0078D4;   // 缺失/全黑 → 默认强调色
            return Color::FromArgb((v >> 24) & 0xFF, v & 0xFF, (v >> 8) & 0xFF, (v >> 16) & 0xFF);
        }
        static Theme SystemTheme() {
            Theme t = SystemPrefersDark() ? Theme::Dark() : Theme::Light();
            t.Set(ThemeRole::Accent, SystemAccent());
            t.name = t.isDark ? L"SystemDark" : L"SystemLight";
            cachedSystem_ = t; systemValid_ = true;
            return t;
        }
        static const Theme& SystemThemeCached() { if (!systemValid_) SystemTheme(); return cachedSystem_; }
        static void InvalidateSystemTheme() { systemValid_ = false; }

        static void ApplyResolved() {
            if (forceEnabled_) { SetAppTheme(forceHC_ ? Theme::HighContrast() : (forceDark_ ? Theme::Dark() : Theme::Light())); return; }
            if (followSystem_) { SetAppTheme(SystemTheme()); return; }
        }
        // 调试通道用：当前应用主题名 + 各 Role 的 0xAARRGGBB
        static std::wstring Dump() {
            const Theme& t = AppTheme();
            wchar_t b[512];
            swprintf(b, 512, L"theme=%s dark=%d follow=%d force=%d radius=%.1f surfaceOpacity=%.2f\n", t.name.c_str(), t.isDark ? 1 : 0, followSystem_ ? 1 : 0, forceEnabled_ ? 1 : 0, t.cornerRadius, t.surfaceOpacity);
            std::wstring s = b;
            static const wchar_t* names[] = { L"Text",L"TextSecondary",L"TextDisabled",L"TextOnAccent",L"Surface",L"SurfaceAlt",L"SurfaceRaised",L"Backdrop",L"Overlay",L"Control",L"ControlHover",L"ControlPressed",L"ControlDisabled",L"Accent",L"AccentHover",L"AccentPressed",L"Border",L"Divider",L"FocusRing",L"Selection",L"ScrollTrack",L"ScrollThumb",L"ScrollThumbHover",L"Danger",L"Warning",L"Success",L"Info",L"Shadow" };
            for (int i = 0; i < (int)ThemeRole::Count; ++i) {
                Color c = t.Get((ThemeRole)i);
                auto q = [](float v) { int x = (int)(v * 255.0f + 0.5f); return (unsigned)(x < 0 ? 0 : (x > 255 ? 255 : x)); };
                swprintf(b, 512, L"%s=%08X\n", names[i], (q(c.a) << 24) | (q(c.r) << 16) | (q(c.g) << 8) | q(c.b));
                s += b;
            }
            return s;
        }
    private:
        inline static bool followSystem_ = false, forceEnabled_ = false, forceDark_ = false, forceHC_ = false;
        inline static bool applyingTheme_ = false;
        inline static bool systemValid_ = false;
        inline static Theme cachedSystem_;
        static uint32_t PackRgb(const Color& c) {
            auto q = [](float v) { int i = (int)(v * 255.0f + 0.5f); return (uint32_t)(i < 0 ? 0 : (i > 255 ? 255 : i)); };
            return (q(c.r) << 16) | (q(c.g) << 8) | q(c.b);
        }
    };

    inline float GetEffectiveSurfaceOpacity(const StyleSnapshot& style) {
        return clamp(style.GetFloat(StyleTokens::SurfaceOpacity,
            ThemeManager::AppTheme().surfaceOpacity), 0.0f, 1.0f);
    }

    namespace detail {
        // 统一库日志缓冲（供调试通道 cmd 13 查询；≤500 条）：
        //   级别 E=错误 / W=警告 / I=重要信息 / D=调试（仅 ZufyUI_DEBUG 下由调试宏写入）
        inline std::vector<std::wstring>& ErrorLogStore() { static std::vector<std::wstring> v; return v; }
        inline std::mutex& ErrorLogMutex() { static std::mutex m; return m; }
        inline void Log(char level, const wchar_t* tag, const std::wstring& msg) {
            SYSTEMTIME st; GetLocalTime(&st);
            wchar_t ts[64];
            swprintf(ts, 64, L"%02d:%02d:%02d.%03d [%c] %s: ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, level, tag);
            std::lock_guard<std::mutex> lk(ErrorLogMutex());
            auto& v = ErrorLogStore();
            v.push_back(std::wstring(ts) + msg);
            if (v.size() > 500) v.erase(v.begin());
        }
        inline void RecordError(const wchar_t* tag, const std::wstring& msg) { Log('E', tag, msg); }
        inline void LogWarning(const wchar_t* tag, const std::wstring& msg) { Log('W', tag, msg); }
        inline void LogInfo(const wchar_t* tag, const std::wstring& msg) { Log('I', tag, msg); }
        inline void DebugLog(const wchar_t* msg) { if (msg && *msg) Log('D', L"Debug", msg); }
        inline std::wstring DumpErrors() {
            std::lock_guard<std::mutex> lk(ErrorLogMutex());
            auto& v = ErrorLogStore();
            if (v.empty()) return L"(无日志)\n";
            std::wstring s;
            for (auto& e : v) { s += e; s += L'\n'; }
            return s;
        }
        inline void ClearErrors() { std::lock_guard<std::mutex> lk(ErrorLogMutex()); ErrorLogStore().clear(); }
        inline void ReportError(const std::wstring& msg) {
            ZufyUI_DEBUG_LOG_W(msg.c_str());
            Log('E', L"Error", msg);
            UIZSignals::Error.Fire(msg);
        }
        // UIA：处理 WM_GETOBJECT（定义在 ZufyUIWindowTool.h，需完整 Window/UIElement 类型）
        LRESULT HandleGetObject(Window* w, HWND hwnd, WPARAM wParam, LPARAM lParam);
        // UIA：窗口销毁时释放根 provider / 缓存（定义在 ZufyUIWindowTool.h）
        void ReleaseAccessibility(Window* w);
        void NotifyUiaWindowDestroyed(HWND hwnd);

        // ---------- 调试 / 自动化（默认关；只返回"当前这一帧"；库不做文件读写）----------
        struct FrameStats {
            unsigned long long frame = 0;
            double deltaTimeMs = 0.0, advanceMs = 0.0, renderMs = 0.0, composeMs = 0.0, presentMs = 0.0;
            int elementCount = 0, visibleCount = 0, pendingRepaint = 0, activeAnims = 0;
        };
        inline std::atomic<bool>& DebugEnabledFlag() { static std::atomic<bool> flag{ false }; return flag; }
        inline bool DebugEnabled() { return DebugEnabledFlag().load(std::memory_order_relaxed); }
        inline std::atomic<UIElement*> g_debugHighlight{ nullptr };   // 调试：目标内高亮的元素（render 帧画框）
        inline std::atomic<unsigned int> g_highlightColorArgb{ 0xFF2ECC71u };   // 高亮框颜色（ARGB，默认绿）
        // 以下定义在 ZufyUIWindowTool.h
        LRESULT HandleDebugCopyData(HWND hwnd, WPARAM wParam, LPARAM lParam);
        int  CountElements(UIElement* e, int* visibleOut);
        std::wstring DumpWindowTree(Window* w);
        std::wstring DumpFrameStats(Window* w);
        bool DebugSetElementText(const std::wstring& automationId, const std::wstring& text);
        bool DebugInvokeElement(const std::wstring& automationId);
        bool DebugFocusElement(const std::wstring& automationId);
    }
    // 进程级：开启"调试/自动化"通道（默认关；WM_COPYDATA 打到调度窗口）
    inline void SetDebugEnabled(bool on) { detail::DebugEnabledFlag().store(on, std::memory_order_relaxed); }
    inline bool IsDebugEnabled() { return detail::DebugEnabled(); }

    // ---------- 无障碍角色（映射到 UIA ControlType；此处不依赖 uiautomation 头）----------
    enum class AccessibleRole {
        None = 0, Button, Text, Edit, CheckBox, RadioButton, ComboBox, Slider, ProgressBar,
        List, ListItem, Tree, TreeItem, Tab, TabItem, Menu, MenuItem, ScrollBar, Window,
        Group, Document, DataGrid, ToolTip
    };

    // ---------- 拖放（阶段 1：接收拖入）----------
    // 拖入数据包装（只读）。在 OnDrag*/OnDrop 里用它读取内容。
    class DragData {
    public:
        DragData() = default;
        explicit DragData(IDataObject* obj) : obj_(obj) {}
        bool Valid() const { return obj_ != nullptr; }
        IDataObject* Object() const { return obj_.Get(); }
        bool HasText() const;
        std::wstring GetText() const;
        bool HasFiles() const;
        std::vector<std::wstring> GetFiles() const;
        bool HasFormat(const wchar_t* formatName) const;                        // 注册的自定义格式名
        bool GetFormatData(const wchar_t* formatName, std::vector<BYTE>& out) const;
    private:
        ComPtr<IDataObject> obj_;
    };

    // 拖放事件参数（x,y 为相对该元素的 DIP 坐标；目标可改 effect 做反馈）
    struct DragEventArgs {
        const DragData& data;
        float x = 0.0f, y = 0.0f;
        DWORD allowed  = DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK;   // 源允许的落点效果
        DWORD effect   = DROPEFFECT_NONE;                                        // 目标可改
        DWORD keyState = 0;                                                      // MK_*
    };

    // 命中形状谓词统一使用元素局部 DIP 坐标。可把透明空洞交还给下层，
    // 也可让圆角、椭圆、多边形、Direct2D 几何或透明位图蒙版成为真实点击区域。
    struct HitShape {
        using Test = std::function<bool(float, float, float, float)>;
        static Test Rounded(float radius) {
            return [radius](float x, float y, float w, float h) {
                const float r = clamp(radius, 0.0f, min(w, h) * 0.5f);
                const float dx = x - clamp(x, r, w - r);
                const float dy = y - clamp(y, r, h - r);
                return dx * dx + dy * dy <= r * r;
            };
        }
        static Test Ellipse(bool circle = false) {
            return [circle](float x, float y, float w, float h) {
                const float dx = (2.0f * x - w) / max(1.0f, circle ? min(w, h) : w);
                const float dy = (2.0f * y - h) / max(1.0f, circle ? min(w, h) : h);
                return dx * dx + dy * dy <= 1.0f;
            };
        }
        static Test Polygon(std::vector<D2D1_POINT_2F> points) {
            return [p = std::move(points)](float x, float y, float, float) {
                if (p.size() < 3) return false;
                bool inside = false;
                for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
                    const auto& a = p[i];
                    const auto& b = p[j];
                    if ((a.y > y) != (b.y > y) &&
                        x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x)
                        inside = !inside;
                }
                return inside;
            };
        }
        static Test Geometry(ComPtr<ID2D1Geometry> path) {
            return [path = std::move(path)](float x, float y, float, float) {
                BOOL hit = FALSE;
                return path && SUCCEEDED(path->FillContainsPoint(
                    D2D1::Point2F(x, y), nullptr, 0.25f, &hit)) && hit;
            };
        }
        static Test AlphaMask(UINT width, UINT height, std::vector<BYTE> alpha,
                              BYTE threshold = 1) {
            return [=, pixels = std::move(alpha)](float x, float y, float w, float h) {
                if (!width || !height ||
                    (uint64_t)width * height != pixels.size() ||
                    !(x >= 0.0f && y >= 0.0f && x < w && y < h))
                    return false;
                const size_t ix = min((size_t)(width - 1),
                    (size_t)((double)x * width / max(1.0f, w)));
                const size_t iy = min((size_t)(height - 1),
                    (size_t)((double)y * height / max(1.0f, h)));
                return pixels[iy * width + ix] >= threshold;
            };
        }
    };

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

        // 缓存有效性标记（由 Window 管理，但为了方便检查放在这里）
        bool cacheValid_ = false;
        std::optional<Rect> clipRect_;   // 该元素子树的裁剪矩形（可选）
        ComPtr<ID2D1Bitmap1> cacheBitmap_;   // 元素缓存：device-scoped（可被另一 DC 读，跨线程渲染前提）
        // 缓存尺寸记录
        Size cacheSize_;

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

        virtual void OnMouseEnter() {}
        virtual void OnMouseLeave() {}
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

        // ---------- 无障碍（UIA，默认开启；映射见 ZufyUIWindowTool.h）----------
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

        void AccessibilityNotifyFocus();             // 定义在 ZufyUIWindowTool.h（需 UIA）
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
        // 定义在 Window 之后：写 fontOverride_（含 std::wstring）需与 render 线程（经 GetEffectiveFontSpec 读取）串行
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
        // 定义在 Window 之后：拿到本元素所属窗口的 renderLock_（未挂载时返回空锁）。容器改自身数据(树/过渡态)时用它串行 render 线程。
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

    // ---------- 布局通用对齐 ----------
    enum class LayoutAlignment { Start, Center, End, Stretch };
    enum class Justify { Start, Center, End, SpaceBetween, SpaceAround };

    // ---------- 布局基类 ----------
    class Layout : public UIElement {
    public:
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
            for (auto& child : children_) child->UpdateAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            for (const auto& child : children_) {
                if (child->HasActiveAnimation()) return true;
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
            for (auto& child : children_) child->UpdateAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            for (const auto& child : children_) {
                if (child->HasActiveAnimation()) return true;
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
            for (auto& item : items_) item.element->UpdateAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            for (const auto& item : items_) {
                if (item.element->HasActiveAnimation()) return true;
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
        void UpdateAnimation(float deltaTime) override { if (layout_) layout_->UpdateAnimation(deltaTime); }
        bool HasActiveAnimation() const override { return layout_ ? layout_->HasActiveAnimation() : false; }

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
            if (layout_) layout_->UpdateAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            bool hoverAnim = hoverAnimationEnabled_ &&
                (hovered_ ? (hoverProgress_ < 0.999f) : (hoverProgress_ > 0.001f));
            bool pressAnim = clickEnabled_ &&
                (pressed_ ? (pressProgress_ < 0.999f) : (pressProgress_ > 0.001f));
            return hoverAnim || pressAnim || (layout_ ? layout_->HasActiveAnimation() : false);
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
            if (layout_) layout_->UpdateAnimation(deltaTime);
        }

        bool HasActiveAnimation() const override {
            return layout_ ? layout_->HasActiveAnimation() : false;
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

    // ---------- 页面宿主（PageHost） ----------
    class PageHost : public UIElement {
    public:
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
            for (auto& page : pages_)
                if (page && page->GetParent() == this) page->SetParent(nullptr);
        }

        void AddPage(std::shared_ptr<Page> page) {
            auto _rg = GuardRender();
            if (!CanAdoptChild(page.get())) return;
            pages_.push_back(page);
            hiddenAt_.push_back(0.0);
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
            pages_.erase(pages_.begin() + index);
            if (index < (int)hiddenAt_.size()) hiddenAt_.erase(hiddenAt_.begin() + index);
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
            InvalidateLayout();
            RequestRepaint();
        }
        void ClearPages() {
            auto _rg = GuardRender();
            for (auto& page : pages_)
                if (page && page->GetParent() == this) page->SetParent(nullptr);
            pages_.clear(); hiddenAt_.clear(); currentIndex_ = -1;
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
            windowId_.store(WindowIdOf(w));
            for (auto& p : pages_) if (p) p->AttachWindowRecursive(w);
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
                    pages_[fromIndex_]->UpdateAnimation(deltaTime);
                if (toIndex_ >= 0 && toIndex_ < (int)pages_.size())
                    pages_[toIndex_]->UpdateAnimation(deltaTime);
            }
            else if (currentIndex_ >= 0 && currentIndex_ < (int)pages_.size()) {
                pages_[currentIndex_]->UpdateAnimation(deltaTime);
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
                }
                else if (hiddenAt_[i] == 0.0) {
                    hiddenAt_[i] = (double)GetTickCount64();
                }
                else if (hiddenAt_[i] > 0.0 && (double)GetTickCount64() - hiddenAt_[i] > 1200.0) {
                    pages_[i]->ReleaseDeviceResourcesRecursive();
                    hiddenAt_[i] = -1.0;   // 标记已释放；下次可见时重置为 0 重建
                }
            }
        }

        bool HasActiveAnimation() const override {
            if (animating_) return true;  // 自身过渡动画

            // 检查当前页面
            if (currentIndex_ >= 0 && currentIndex_ < (int)pages_.size()) {
                if (pages_[currentIndex_]->HasActiveAnimation()) return true;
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
            std::unordered_set<Page*> retained;
            for (const auto& page : pages) retained.insert(page.get());
            childrenView_.clear();
            for (const auto& page : pages_)
                if (!retained.contains(page.get()) && page->GetParent() == this)
                    page->SetParent(nullptr);
            pages_ = std::move(pages);
            hiddenAt_.assign(pages_.size(), 0.0);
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

    // ========== 右键菜单 ==========
    enum class MenuRowLayout { Inline, IconTop };
    enum class MenuRowWidth { Equal, ContentFit };
    struct MenuRowOptions {
        int columns = 0;
        float gap = 4.0f;
        float minItemWidth = 72.0f;
        float maxItemWidth = 180.0f;
        float inlineHeight = 34.0f;
        float iconTopHeight = 56.0f;
        float iconSize = 18.0f;
        float iconTopSize = 22.0f;
        MenuRowLayout layout = MenuRowLayout::Inline;
        MenuRowWidth width = MenuRowWidth::Equal;
        bool showShortcuts = false;
    };

    class MenuItem {
    public:
        enum class Type { Normal, Separator, Submenu, Row };
        std::wstring text;
        ZSignal<> Clicked;        // 菜单项被点击（可用 Connect 连接）
        std::shared_ptr<Menu> submenu;
        Type type = Type::Normal;
        bool enabled = true;
        std::shared_ptr<UIElement> icon; // 前向声明即可

        // ---- 增强字段 ----
        int id = 0;                   // 命令 id（配合 Menu::ItemSelected）
        bool checkable = false;       // 显示勾选列
        bool checked = false;         // 勾选状态
        bool radio = false;           // 单选（同菜单内互斥）
        bool isDefault = false;       // 默认项：加粗 + 回车触发
        bool danger = false;          // 危险项：红字
        std::wstring shortcut;        // 右侧快捷键提示（仅展示）
        std::optional<Color> bgColor;   // 该项自定义背景色（带圆角）
        std::optional<Color> textColor; // 该项自定义文字色
        std::optional<FontSpec> font;   // 该项自定义字体（缺省用 Menu::font）

        // 横向菜单行：Type::Row 时使用，子项只能是 Normal / Submenu。
        std::vector<std::shared_ptr<MenuItem>> children;
        MenuRowOptions rowOptions;

        void SetGlyphIcon(Icon icon, float size = 0.0f);
        void SetImageIcon(std::shared_ptr<Image> image, float width = 0.0f, float height = 0.0f);
    };

    class Menu : public std::enable_shared_from_this<Menu> {
    public:
        inline static FontSpec DefaultFont{};   // 全局默认菜单字体（应用可统一设置）
        void AddItem(const std::wstring& text, std::function<void()> callback = nullptr, int id = 0) {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Normal;
            item->text = text;
            item->id = id;
            if (callback) item->Clicked.connect(callback);
            items.push_back(item);
        }
        // 勾选/单选项；onToggle 收到切换后的状态
        void AddCheckItem(const std::wstring& text, bool checked) { AddCheckItemImpl(text, checked, nullptr, 0, false); }
        void AddCheckItemCb(const std::wstring& text, bool checked, std::function<void(bool)> onToggle) { AddCheckItemImpl(text, checked, std::move(onToggle), 0, false); }
        void AddCheckItemRadio(const std::wstring& text, bool checked, std::function<void(bool)> onToggle) { AddCheckItemImpl(text, checked, std::move(onToggle), 0, true); }
        void AddCheckItemImpl(const std::wstring& text, bool checked,
                          std::function<void(bool)> onToggle, int id, bool radio) {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Normal;
            item->text = text;
            item->id = id;
            item->checkable = true;
            item->checked = checked;
            item->radio = radio;
            if (onToggle) {
                std::weak_ptr<MenuItem> weak = item;
                item->Clicked.connect([weak, onToggle = std::move(onToggle)]() {
                    if (auto current = weak.lock()) onToggle(current->checked);
                });
            }
            items.push_back(item);
        }
        void AddSeparator() {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Separator;
            items.push_back(item);
        }
        void AddSubmenu(const std::wstring& text, std::shared_ptr<Menu> submenu, int id = 0) {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Submenu;
            item->text = text;
            item->submenu = submenu;
            item->id = id;
            items.push_back(item);
        }
        static std::shared_ptr<MenuItem> MakeItem(const std::wstring& text,
                                                  std::function<void()> callback = nullptr,
                                                  int id = 0) {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Normal;
            item->text = text;
            item->id = id;
            if (callback) item->Clicked.connect(std::move(callback));
            return item;
        }
        static std::shared_ptr<MenuItem> MakeSeparator() {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Separator;
            return item;
        }
        void AddRow(std::vector<std::shared_ptr<MenuItem>> children,
                    MenuRowOptions options = {}) {
            if (children.empty()) return;
            auto row = std::make_shared<MenuItem>();
            row->type = MenuItem::Type::Row;
            row->children = std::move(children);
            row->rowOptions = options;
            items.push_back(std::move(row));
        }
        std::vector<std::shared_ptr<MenuItem>> items;
        std::function<void(Menu&)> onOpening;   // 弹出前回调：可现场改勾选/启用/文字
        std::function<void()> onClosed;         // 弹出层关闭后回调（如 MenuBar 复位“展开”态）
        ZSignal<int> ItemSelected;              // 任一普通项被点（带 id；回调之外的另一条路）
        FontSpec font = DefaultFont;            // 菜单字体（默认与框架一致，可设）
        static void SetDefaultFont(const FontSpec& f) { DefaultFont = f; }

        // 独立弹出：不绑定任何窗口（典型用途：托盘图标右键菜单）。
        // 坐标为屏幕像素；会先关掉上一个独立菜单。
        void ShowAt(int screenX, int screenY);
        void ShowAtCursor();
    };

    // ============================================================================
    // 渲染驱动选择（进程级）
    //   Auto     : 默认，HARDWARE 优先，失败回退 WARP
    //   Hardware : 强制硬件，失败即不可用
    //   WARP     : 强制软件光栅化；必须在第一次设备创建（Window::Create）之前设置
    //   Unknown  : 仅用于“当前尚未创建/无法确定”的查询结果，不能作为 Set 的输入
    //
    // 注意：WARP 只影响 ZufyUI 自己创建的 D3D11/D2D 内容渲染；窗口最终仍由
    // WinRT Compositor/DWM 合成，有显卡的机器上仍可能看到 GPU 合成开销。
    // ============================================================================
    enum class RenderDriver { Auto, Hardware, WARP, Unknown };

    namespace detail {
        inline std::atomic<int>& RequestedRenderDriverSlot() {
            static std::atomic<int> v{ (int)RenderDriver::Auto };
            return v;
        }
        inline std::atomic<int>& ActiveRenderDriverSlot() {
            static std::atomic<int> v{ (int)RenderDriver::Unknown };
            return v;
        }
        inline std::mutex& RenderDriverInfoMutex() {
            static std::mutex m;
            return m;
        }
        inline std::wstring& RenderDeviceNameSlot() {
            static std::wstring v;
            return v;
        }
    }

    // 必须在任何 Window::Create / GetD2DDevice 之前调用；设备创建后再调用只记录错误。
    inline void SetRenderDriver(RenderDriver d) {
        if (d == RenderDriver::Unknown) return;
        if (detail::ActiveRenderDriverSlot().load() != (int)RenderDriver::Unknown) {
            detail::ReportError(L"SetRenderDriver 无效：D3D 设备已创建，请在 Window::Create 之前调用");
            return;
        }
        detail::RequestedRenderDriverSlot().store((int)d);
    }
    inline RenderDriver GetRequestedRenderDriver() {
        return (RenderDriver)detail::RequestedRenderDriverSlot().load();
    }
    inline RenderDriver GetActiveRenderDriver() {
        int v = detail::ActiveRenderDriverSlot().load();
        return (v < 0) ? RenderDriver::Unknown : (RenderDriver)v;
    }
    inline bool IsRenderDriverReady() {
        return detail::ActiveRenderDriverSlot().load() != (int)RenderDriver::Unknown;
    }
    inline std::wstring GetRenderDeviceName() {
        std::lock_guard<std::mutex> lk(detail::RenderDriverInfoMutex());
        return detail::RenderDeviceNameSlot();
    }

    // ---------- 应用核心（进程 / UI 线程级单例） ----------
    namespace detail {
        class AppCore {
        public:
            static AppCore& Instance() { static AppCore s; return s; }

            ID2D1Factory* GetFactory() {
                if (!d2dFactory_) D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2dFactory_.GetAddressOf());
                return d2dFactory_.Get();
            }

            // 共享 D2D 1.1 设备（由 D3D11 设备创建），多窗口共用；失败返回 nullptr
            ID2D1Device* GetD2DDevice() {
                if (!d2dDevice_) {
                    D3D_FEATURE_LEVEL fl[]{ D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0 };
                    UINT cf = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
                    RenderDriver requested = GetRequestedRenderDriver();
                    if (requested == RenderDriver::Auto) {
                        wchar_t env[8]{};
                        if (GetEnvironmentVariableW(L"ZUFYUI_FORCE_WARP", env, 8) > 0 &&
                            (env[0] == L'1' || env[0] == L't' || env[0] == L'T'))
                            requested = RenderDriver::WARP;
                    }

                    auto create = [&](D3D_DRIVER_TYPE type) -> HRESULT {
                        d3dDevice_.Reset();
                        return D3D11CreateDevice(nullptr, type, nullptr, cf, fl, ARRAYSIZE(fl),
                            D3D11_SDK_VERSION, d3dDevice_.GetAddressOf(), nullptr, nullptr);
                    };

                    HRESULT hr = E_FAIL;
                    RenderDriver active = RenderDriver::Unknown;
                    if (requested == RenderDriver::WARP) {
                        hr = create(D3D_DRIVER_TYPE_WARP);
                        if (SUCCEEDED(hr)) active = RenderDriver::WARP;
                    }
                    else if (requested == RenderDriver::Hardware) {
                        hr = create(D3D_DRIVER_TYPE_HARDWARE);
                        if (SUCCEEDED(hr)) active = RenderDriver::Hardware;
                    }
                    else {
                        hr = create(D3D_DRIVER_TYPE_HARDWARE);
                        if (SUCCEEDED(hr)) active = RenderDriver::Hardware;
                        else {
                            wchar_t b[160];
                            swprintf(b, 160, L"GetD2DDevice: HARDWARE 失败 (0x%08X)，自动回退 WARP", (unsigned)hr);
                            ReportError(b);
                            hr = create(D3D_DRIVER_TYPE_WARP);
                            if (SUCCEEDED(hr)) active = RenderDriver::WARP;
                        }
                    }
                    if (FAILED(hr) || !d3dDevice_) {
                        ReportError(L"GetD2DDevice: 无法创建 D3D11 设备");
                        return nullptr;
                    }
                    if (FAILED(d3dDevice_.As(&dxgiDevice_))) return nullptr;

                    // 检测 DXGI 实际适配器，避免“请求 Hardware 但拿到软件适配器”时状态栏说谎。
                    ComPtr<IDXGIAdapter> adapter;
                    ComPtr<IDXGIAdapter1> adapter1;
                    DXGI_ADAPTER_DESC1 desc{};
                    if (SUCCEEDED(dxgiDevice_->GetAdapter(&adapter)) &&
                        SUCCEEDED(adapter.As(&adapter1)) && SUCCEEDED(adapter1->GetDesc1(&desc))) {
                        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) active = RenderDriver::WARP;
                        std::lock_guard<std::mutex> lk(RenderDriverInfoMutex());
                        RenderDeviceNameSlot() = desc.Description;
                    }

                    ComPtr<ID2D1Factory1> f1;
                    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1),
                        nullptr, reinterpret_cast<void**>(f1.GetAddressOf())))) return nullptr;
                    if (FAILED(f1->CreateDevice(dxgiDevice_.Get(), d2dDevice_.GetAddressOf()))) return nullptr;
                    ActiveRenderDriverSlot().store((int)active);
                }
                return d2dDevice_.Get();
            }
            IDXGIDevice* GetDXGIDevice() { if (!dxgiDevice_) GetD2DDevice(); return dxgiDevice_.Get(); }

            // ---- 独立渲染线程（架构 B）：由 Run() 启停；Window 用它标脏/唤醒（定义在 RenderHost 之后）----
            void StartRenderHost();
            void StopRenderHost();
            void RequestRender(Window* w);
            void SetRenderHostPaused(bool paused);   // device lost 期间暂停/恢复 render 线程
            bool RenderHostActive() const { return renderHost_ != nullptr; }

            // 共享 WinRT Compositor（每 UI 线程一个），失败返回 nullptr
            ICompositor* GetCompositor() {
                if (!compositor_) {
                    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);   // Compositor 需要 STA
                    DispatcherQueueOptions opts{ sizeof(DispatcherQueueOptions), DQTYPE_THREAD_CURRENT, DQTAT_COM_STA };
                    if (FAILED(CreateDispatcherQueueController(opts, reinterpret_cast<PDISPATCHERQUEUECONTROLLER*>(dqController_.GetAddressOf())))) return nullptr;
                    Microsoft::WRL::ComPtr<IInspectable> insp;
                    if (FAILED(RoActivateInstance(
                        Microsoft::WRL::Wrappers::HStringReference(
                            RuntimeClass_Windows_UI_Composition_Compositor).Get(),
                        insp.GetAddressOf()))) return nullptr;
                    if (FAILED(insp->QueryInterface(IID_PPV_ARGS(&compositor_)))) return nullptr;
                }
                return compositor_.Get();
            }

            // 共享 CompositionGraphicsDevice（噪点绘制表面用）
            ICompositionGraphicsDevice* GetCompositionGraphicsDevice() {
                if (!compositionGfx_) {
                    ICompositor* comp = GetCompositor();
                    ID2D1Device* d2d = GetD2DDevice();
                    if (!comp || !d2d) return nullptr;
                    ComPtr<ICompositorInterop> interop;
                    if (FAILED(comp->QueryInterface(IID_PPV_ARGS(&interop)))) return nullptr;
                    interop->CreateGraphicsDevice(d2d, &compositionGfx_);
                }
                return compositionGfx_.Get();
            }
            IWICImagingFactory* GetWICFactory() {
                if (!wicFactory_)
                    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wicFactory_));
                return wicFactory_.Get();
            }
            // 系统噪点刷（懒建，官方的 2% 噪点源）。内部按系统 DPI 缩放，保证颗粒 1 物理像素一颗。
            ICompositionBrush* GetNoiseBrush() {
                if (!noiseBrush_) {
                    auto sb = detail_fx::CreateSystemNoiseBrush(GetCompositor(), GetCompositionGraphicsDevice(), GetWICFactory());
                    if (sb) sb.As(&noiseBrush_);
                }
                return noiseBrush_.Get();
            }

            // 窗口注册表：UI 线程写、render 线程经 GetWindowById 读 → shared_mutex 保护。
            void AddWindow(Window* w) {
                std::unique_lock<std::shared_mutex> lk(windowsMtx_);
                if (w && std::find(windows_.begin(), windows_.end(), w) == windows_.end())
                    windows_.push_back(w);
            }
            void RemoveWindow(Window* w) {
                bool empty;
                {
                    std::unique_lock<std::shared_mutex> lk(windowsMtx_);
                    windows_.erase(std::remove(windows_.begin(), windows_.end(), w), windows_.end());
                    for (auto it = windowsById_.begin(); it != windowsById_.end(); ) {
                        if (it->second == w) it = windowsById_.erase(it); else ++it;
                    }
                    empty = windows_.empty();
                }
                if (empty) Quit(0);   // 最后一个窗口关闭才退出
            }
            // 分配窗口 id 并登记（元素只保存 id，窗口销毁后查找返回 nullptr，杜绝悬垂）
            int RegisterWindow(Window* w) {
                std::unique_lock<std::shared_mutex> lk(windowsMtx_);
                int id = nextWindowId_++;
                windowsById_[id] = w;
                if (w && std::find(windows_.begin(), windows_.end(), w) == windows_.end())
                    windows_.push_back(w);
                return id;
            }
            void UnregisterWindow(int id, Window* w) {
                bool empty;
                {
                    std::unique_lock<std::shared_mutex> lk(windowsMtx_);
                    windowsById_.erase(id);
                    windows_.erase(std::remove(windows_.begin(), windows_.end(), w), windows_.end());
                    empty = windows_.empty();
                }
                if (empty) Quit(0);
            }
            Window* GetWindowById(int id) const {
                if (id == 0) return nullptr;
                std::shared_lock<std::shared_mutex> lk(windowsMtx_);
                auto it = windowsById_.find(id);
                return it == windowsById_.end() ? nullptr : it->second;
            }
            int WindowCount() const { std::shared_lock<std::shared_mutex> lk(windowsMtx_); return (int)windows_.size(); }
            std::vector<Window*> Windows() const { std::shared_lock<std::shared_mutex> lk(windowsMtx_); return windows_; }   // 返回快照：可安全地从任意线程读

            int Run() {
                InitializeUIThread();
                if (running_) return exitCode_;   // 防止嵌套消息循环
                running_ = true;
                MSG msg;
                while (GetMessage(&msg, nullptr, 0, 0)) {
                    TranslateMessage(&msg);
                    DispatchMessage(&msg);
                }
                running_ = false;
                return exitCode_;
            }
            bool IsRunning() const { return running_; }
            void Quit(int code = 0) {
                exitCode_ = code;
                if (running_) PostQuitMessage(code);
            }

        private:
            AppCore() { timeBeginPeriod(1); }
            ~AppCore() { timeEndPeriod(1); }
            ComPtr<ID2D1Factory> d2dFactory_;
            ComPtr<ID3D11Device> d3dDevice_;
            ComPtr<IDXGIDevice> dxgiDevice_;
            ComPtr<ID2D1Device> d2dDevice_;
            ComPtr<ICompositor> compositor_;
            ComPtr<ICompositionGraphicsDevice> compositionGfx_;
            ComPtr<IWICImagingFactory> wicFactory_;
            ComPtr<ICompositionBrush> noiseBrush_;
            ComPtr<IUnknown> dqController_;   // 持有并释放，避免泄漏
            RenderHost* renderHost_ = nullptr;   // 独立渲染线程  --已弃用
            mutable std::shared_mutex windowsMtx_;   // 保护 windows_/windowsById_（render 线程读、UI 线程写）
            std::vector<Window*> windows_;
            std::unordered_map<int, Window*> windowsById_;
            int nextWindowId_ = 1;
            bool running_ = false;
            int exitCode_ = 0;
        };
    }


    // ---------- 进程级 DPI 感知 ----------
    namespace detail {
        // 必须在进程内创建任何窗口之前调用：一旦建过窗口，系统就锁定 DPI 感知，之后调用必然失败（静默）。
        // 因此放到静态初始化阶段执行（见下方 guard），而不是 Window::Create 里。
        inline void EnsureProcessDpiAwareness() {
            static bool s_done = false;
            if (s_done) return;
            s_done = true;
            HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
            if (!hUser32) return;
            typedef BOOL(WINAPI* pSetProcessDpiAwarenessContext)(HANDLE);
            if (auto spdac = (pSetProcessDpiAwarenessContext)GetProcAddress(hUser32, "SetProcessDpiAwarenessContext"))
                spdac((HANDLE)-4);   // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
            else {
                typedef BOOL(WINAPI* pSetProcessDPIAware)(void);
                if (auto spda = (pSetProcessDPIAware)GetProcAddress(hUser32, "SetProcessDPIAware")) spda();
            }
        }
        struct DpiAwarenessGuard { DpiAwarenessGuard() { EnsureProcessDpiAwareness(); } };
        namespace { DpiAwarenessGuard g_dpiAwarenessGuard; }   // 静态初始化：早于 main、早于任何窗口
    }

    // ========== DComp 亚克力效果封装（移植自 ALTaleX531/Win32Acrylic，MIT） ==========
    // detail_fx（手写 IGraphicsEffect 效果类 + 官方亚克力/云母配方）已移至 ZufyUIAcrylic.h

    // 高斯 CDF 分层的软阴影：让累积 alpha 逼近 targetA*(1-Φ(d/σ))，接近 DWM 质感。
    //   提取为自由函数：Window（元素/工具提示阴影）与控件（如 ComboBox 下拉列表）共用同一套视觉语言。
    namespace detail {
        // 时长驱动的 ease-out（cubic）：u=0→0、u=1→1，且**到点精确结束**。
        //   比指数收敛好在这里：指数收敛要"爬"好几个时间常数才低于阈值，期间每帧重绘 → 卡。
        inline float EaseOutCubic(float u) {
            u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
            float v = 1.0f - u;
            return 1.0f - v * v * v;
        }
        // 时长驱动的 ease-in-out（cubic）：两端都慢 —— 开关/折叠这类位移用它更自然
        inline float EaseInOutCubic(float u) {
            u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
            return u < 0.5f ? (4.0f * u * u * u) : (1.0f - powf(-2.0f * u + 2.0f, 3.0f) * 0.5f);
        }
        inline void DrawSoftShadow(ID2D1RenderTarget* rt, const D2D1_RECT_F& rect, float radius,
                                   float ox, float oy, float blur, D2D1_COLOR_F col, int steps, float alphaScale = 1.0f) {
            if (steps < 2) steps = 2;
            if (steps > 63) steps = 63;
            if (blur <= 0.0f) blur = 0.001f;
            col.a *= alphaScale;
            ComPtr<ID2D1SolidColorBrush> brush;
            rt->CreateSolidColorBrush(col, brush.GetAddressOf());
            if (!brush) return;

            float targetA = min(col.a * 2.0f, 0.98f);   // col.a 视为“边缘可见 alpha”
            float sigma = blur * 0.5f;                  // blur 约等于 2σ
            float extent = sigma * 3.0f;                // 3σ 覆盖约 99.7%

            auto Phi = [](float x) { return 0.5f * (1.0f + erff(x * 0.70710678f)); };
            std::array<float, 64> S{};
            std::array<float, 64> alphas{};
            for (int k = steps - 1; k >= 0; --k) {
                float t = (float)k / (float)(steps - 1);
                float phi = Phi(3.0f * t);
                S[k] = -logf(max(1e-6f, 1.0f - targetA * (1.0f - phi)));
            }
            for (int k = 0; k < steps; ++k) alphas[k] = 1.0f - expf(-(S[k] - S[k + 1]));

            for (int k = steps - 1; k >= 0; --k) {
                float t = (float)k / (float)(steps - 1);
                float grow = extent * t;
                D2D1_COLOR_F c = col; c.a = alphas[k];
                brush->SetColor(c);
                D2D1_RECT_F rr = D2D1::RectF(rect.left + ox - grow, rect.top + oy - grow,
                    rect.right + ox + grow, rect.bottom + oy + grow);
                rt->FillRoundedRectangle(D2D1::RoundedRect(rr, radius + grow, radius + grow), brush.Get());
            }
        }

        inline void AddRoundedFigure(ID2D1GeometrySink* sink, D2D1_RECT_F r, float radius) {
            if (!sink || r.right <= r.left || r.bottom <= r.top) return;
            const float maxR = min(r.right - r.left, r.bottom - r.top) * 0.5f;
            const float rr = clamp(radius, 0.0f, maxR);
            sink->BeginFigure(D2D1::Point2F(r.left + rr, r.top), D2D1_FIGURE_BEGIN_FILLED);
            sink->AddLine(D2D1::Point2F(r.right - rr, r.top));
            if (rr > 0.0f) sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(r.right, r.top + rr),
                D2D1::SizeF(rr, rr), 0.0f, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
            sink->AddLine(D2D1::Point2F(r.right, r.bottom - rr));
            if (rr > 0.0f) sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(r.right - rr, r.bottom),
                D2D1::SizeF(rr, rr), 0.0f, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
            sink->AddLine(D2D1::Point2F(r.left + rr, r.bottom));
            if (rr > 0.0f) sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(r.left, r.bottom - rr),
                D2D1::SizeF(rr, rr), 0.0f, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
            sink->AddLine(D2D1::Point2F(r.left, r.top + rr));
            if (rr > 0.0f) sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(r.left + rr, r.top),
                D2D1::SizeF(rr, rr), 0.0f, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        }

        inline ComPtr<ID2D1PathGeometry> CreateRoundedRingGeometry(
            ID2D1RenderTarget* rt, D2D1_RECT_F outer, float outerRadius,
            D2D1_RECT_F inner, float innerRadius) {
            if (!rt || outer.right <= outer.left || outer.bottom <= outer.top ||
                inner.right <= inner.left || inner.bottom <= inner.top) return nullptr;
            ComPtr<ID2D1Factory> factory;
            ComPtr<ID2D1PathGeometry> geometry;
            ComPtr<ID2D1GeometrySink> sink;
            rt->GetFactory(&factory);
            if (!factory || FAILED(factory->CreatePathGeometry(&geometry)) || !geometry ||
                FAILED(geometry->Open(&sink)) || !sink) return nullptr;
            sink->SetFillMode(D2D1_FILL_MODE_ALTERNATE);
            AddRoundedFigure(sink.Get(), outer, outerRadius);
            AddRoundedFigure(sink.Get(), inner, innerRadius);
            if (FAILED(sink->Close())) return nullptr;
            return geometry;
        }

        // Outer-only shadow: same cumulative soft-shadow distribution as the legacy
        // mode, but the object's shadow silhouette is cut out so a transparent
        // surface never exposes a gray block in its center.
        inline void DrawSoftShadowOuter(ID2D1RenderTarget* rt, const D2D1_RECT_F& rect,
                                        float radius, float ox, float oy, float blur,
                                        D2D1_COLOR_F col, int steps, float alphaScale = 1.0f) {
            if (!rt || alphaScale <= 0.0f || col.a <= 0.0f) return;
            const float sigma = max(0.001f, blur * 0.5f);
            const float extent = sigma * 3.0f;
            // 挖空区域必须严格对应 Card 本体，不能跟随阴影 offset 移动。
            // 否则半透明 Card 会在 offset 的反方向露出一条灰色阴影。
            const D2D1_RECT_F hole = rect;
            const D2D1_RECT_F shadowRect = D2D1::RectF(
                rect.left + ox - extent - 1.0f, rect.top + oy - extent - 1.0f,
                rect.right + ox + extent + 1.0f, rect.bottom + oy + extent + 1.0f);
            // 外边界取“Card 本体”与“偏移后的外阴影范围”的并集；矩形容器
            // 只负责提供足够的绘制空间，真正的圆角孔仍由 hole 决定。
            D2D1_RECT_F outer = D2D1::RectF(
                min(hole.left, shadowRect.left), min(hole.top, shadowRect.top),
                max(hole.right, shadowRect.right), max(hole.bottom, shadowRect.bottom));
            auto clip = CreateRoundedRingGeometry(rt, outer, 0.0f, hole, radius);
            if (!clip) return;
            D2D1_LAYER_PARAMETERS lp = D2D1::LayerParameters(
                D2D1::InfiniteRect(), clip.Get(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            rt->PushLayer(&lp, nullptr);
            DrawSoftShadow(rt, rect, radius, ox, oy, blur, col, steps, alphaScale);
            rt->PopLayer();
        }

        inline void DrawSoftShadowInner(ID2D1RenderTarget* rt, const D2D1_RECT_F& rect,
                                        float radius, float ox, float oy, float blur,
                                        D2D1_COLOR_F col, int steps, float alphaScale = 1.0f) {
            if (!rt || alphaScale <= 0.0f || col.a <= 0.0f) return;
            const float sigma = max(0.001f, blur * 0.5f);
            const float extent = min(sigma * 3.0f, min(rect.right - rect.left, rect.bottom - rect.top) * 0.45f);
            if (extent <= 0.01f) return;
            auto clip = CreateStyleRoundedGeometry(rt,
                Rect(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top),
                StyleCorners(radius));
            if (!clip) return;
            D2D1_LAYER_PARAMETERS lp = D2D1::LayerParameters(
                D2D1::InfiniteRect(), clip.Get(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            rt->PushLayer(&lp, nullptr);
            steps = max(4, min(40, steps));
            for (int i = 0; i < steps; ++i) {
                const float t0 = (float)i / (float)steps;
                const float t1 = (float)(i + 1) / (float)steps;
                const float a0 = extent * t0, a1 = extent * t1;
                D2D1_RECT_F outerRect = D2D1::RectF(rect.left + a0, rect.top + a0,
                    rect.right - a0, rect.bottom - a0);
                D2D1_RECT_F innerRect = D2D1::RectF(rect.left + a1, rect.top + a1,
                    rect.right - a1, rect.bottom - a1);
                if (innerRect.right <= innerRect.left || innerRect.bottom <= innerRect.top) break;
                auto ring = CreateRoundedRingGeometry(rt, outerRect,
                    max(0.0f, radius - a0), innerRect, max(0.0f, radius - a1));
                if (!ring) continue;
                D2D1_COLOR_F c = col;
                c.a = min(0.98f, col.a * 2.0f * alphaScale) * powf(1.0f - t0, 2.0f);
                ComPtr<ID2D1SolidColorBrush> brush;
                rt->CreateSolidColorBrush(c, brush.GetAddressOf());
                if (brush) rt->FillGeometry(ring.Get(), brush.Get());
            }
            rt->PopLayer();
        }

        inline void DrawElementShadow(ID2D1RenderTarget* rt, const UIElement* elem,
                                      const Rect& bounds, float radius) {
            if (!rt || !elem || !elem->HasShadow()) return;
            const D2D1_RECT_F rect = bounds.ToD2D();
            const float ox = elem->GetShadowOffsetX();
            const float oy = elem->GetShadowOffsetY();
            const float blur = elem->GetShadowBlur();
            const D2D1_COLOR_F color = elem->GetShadowColor();
            constexpr int kShadowSteps = 40;
            switch (elem->GetShadowMode()) {
            case ShadowMode::Filled:
                DrawSoftShadow(rt, rect, radius, ox, oy, blur, color, kShadowSteps);
                break;
            case ShadowMode::Outer:
                DrawSoftShadowOuter(rt, rect, radius, ox, oy, blur, color, kShadowSteps);
                break;
            case ShadowMode::OuterInner:
                DrawSoftShadowOuter(rt, rect, radius, ox, oy, blur, color, kShadowSteps);
                DrawSoftShadowInner(rt, rect, radius, ox, oy, blur, color, kShadowSteps);
                break;
            }
        }

        // Windows 11 (build 22000+) 才支持 DWMWA_WINDOW_CORNER_PREFERENCE / host backdrop attribute。
        // 用 RtlGetVersion 绕过 manifest 兼容性 shim；局部结构避免把 winternl.h 拉进 pch。
        inline bool IsWindows11OrGreater() {
            static const bool s = []() -> bool {
                struct OsVersionInfo {
                    ULONG size;
                    ULONG major;
                    ULONG minor;
                    ULONG build;
                    ULONG platform;
                    WCHAR csd[128];
                } vi{};
                vi.size = sizeof(vi);
                if (HMODULE ntdll = GetModuleHandleW(L"ntdll.dll")) {
                    using Fn = LONG(WINAPI*)(void*);
                    if (auto fn = reinterpret_cast<Fn>(GetProcAddress(ntdll, "RtlGetVersion"))) {
                        if (fn(&vi) == 0)
                            return vi.major >= 10 && vi.build >= 22000;
                    }
                }
                return false;
            }();
            return s;
        }
    }

    // ---------- 窗口 ----------
    class Window : public ConnectionOwner, public std::enable_shared_from_this<Window> {
    public:
        // Popup behavior adapted from whrct22's ZufyUI fork (MIT):
        // https://gitee.com/whrct22/ZufyUI  commit 33c9d7e8c1608f850b6bb31da1692084a71a5721
        enum class Placement { SystemDefault, CenterOwner, CenterScreen };
        enum class MoveBounds { Unrestricted, OwnerClient, MonitorWorkArea };
        enum class CloseReason { Programmatic, Caption, Escape, System, Forced };
        enum class PresentationState { Hidden, Opening, Open, Closing, Closed };
        enum class DisplayAffinity { Allow, ExcludeFromCapture, MonitorOnly };
        inline static std::function<void(Window&)> DefaultWindowSetup;
        inline static DisplayAffinity DefaultDisplayAffinity = DisplayAffinity::Allow;
        inline static Backdrop DefaultBackdrop = Backdrop::None;
        inline static DWORD DefaultBackdropColor = 0xFFFFFFFF;   // 默认纯白背景（Backdrop::None + 不透明白）
        inline static bool DefaultBackdropTintSet = false;      // 是否通过 SetDefaultBackdrop 显式设过 tint
        // ---------- 手动背景 4 层参数（全部可通过 API 调整）----------
        //   Blur 层       : blurAmount（高斯模糊 σ）
        //   Luminosity 层 : brightness / contrast / saturation（亮度 / 对比度 / 饱和度）
        //   Tint 层       : tint（颜色，含 alpha → 叠色/白纱）
        //   Noise 层      : noiseOpacity（噪点不透明度）
        struct BackgroundParams {
            float blurAmount = 30.0f;                                        // Blur 层
            float saturation = 1.0f;                                         // Legacy 配方：饱和度（Luminosity 配方无此步）
            D2D1_COLOR_F tint = D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.0f);        // Tint 层：颜色（含 alpha）
            D2D1_COLOR_F luminosity = D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f);  // Luminosity 层：亮度色
            float noiseOpacity = 0.02f;                                      // Noise 层
        };
        // 亚克力（源 = 宿主背景 = 后面窗口的内容）
        inline static BackgroundParams AcrylicParams{};
        // 云母（源 = 缓存桌面壁纸）；默认 = 调好的比例（模糊 50% / 饱和 75% / 色调 alpha 87.5% / 噪点 5%）
        inline static BackgroundParams MicaParams{ 200.0f, 2.25f,
            D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.875f), D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f), 0.005f };
        // 云母纱层不透明度（主题深浅自动取；可覆盖）。深色用 1-0.875 才不会被白纱糊住。
        inline static float MicaVeilAlphaLight = 0.875f;
        inline static float MicaVeilAlphaDark = 0.125f;
        // ---------- 官方亚克力配方预设 ----------
        enum class AcrylicPreset {
            Legacy,      // Legacy / RS2：无 Luminosity 层（兼容 RS5 及更低）
            Luminosity,  // Luminosity（19H1+）：默认现代配方（含 Luminosity 层）
            Base,        // DesktopAcrylic Base：厚，颜色重、模糊强
            Thin         // DesktopAcrylic Thin：薄，颜色浅、通透
        };
        // 用一个函数设置某背景层的全部参数，并立即生效
        static void SetBackgroundParams(Backdrop which, const BackgroundParams& p) {
            detail::PostToUIThread([which, p]() {   // 从非 UI 线程调用也安全（PostToUIThread 在 UI 线程上同步执行）
                if (which == Backdrop::Mica) MicaParams = p; else AcrylicParams = p;
                UIZSignals::ReloadAcrylic.Fire();
            });
        }
        // 预设重载
        static void SetBackgroundParams(Backdrop which, AcrylicPreset preset) {
            BackgroundParams p{};
            switch (preset) {
            case AcrylicPreset::Legacy:
                p = { 30.0f, 1.0f, D2D1::ColorF(0.125f, 0.125f, 0.125f, 0.40f),
                      D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f), 0.02f };
                break;
            case AcrylicPreset::Luminosity:
                p = { 30.0f, 1.0f, D2D1::ColorF(0.125f, 0.125f, 0.125f, 0.40f),
                      D2D1::ColorF(0.125f, 0.125f, 0.125f, 0.80f), 0.02f };
                break;
            case AcrylicPreset::Base:
                p = { 40.0f, 1.0f, D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.55f),
                      D2D1::ColorF(0.15f, 0.15f, 0.15f, 0.85f), 0.03f };
                break;
            case AcrylicPreset::Thin:
                p = { 20.0f, 1.0f, D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.20f),
                      D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.30f), 0.01f };
                break;
            }
            detail::PostToUIThread([which, p]() {
                if (which == Backdrop::Mica) MicaParams = p; else AcrylicParams = p;
                UIZSignals::ReloadAcrylic.Fire();
            });
        }
        // 改完参数后调用：所有窗口重新加载背景
        inline static Color DefaultBackgroundColor = Color(0, 0, 0, 0);

        Window() : core_(&detail::AppCore::Instance()), hwnd_(nullptr), d2dFactory_(nullptr), renderTarget_(nullptr),
            rootElement_(nullptr), currentHovered_(nullptr), pressedElement_(nullptr),
            focusedElement_(nullptr), mouseInside_(false), dpi_(96),
            captionColor_(RGB(240, 240, 240)), textColor_(RGB(0, 0, 0)), borderColor_(0xFFFFFFFF),
            hasCustomMinSize_(false), customMinWidth_(0), customMinHeight_(0),
            lastTime_(std::chrono::steady_clock::now()), layoutNeeded_(true),
            backdrop_(DefaultBackdrop), backdropColor_(DefaultBackdropColor), backgroundColor_(DefaultBackgroundColor),
            animationTimerActive_(false),
            layoutInvalidated_(false) {
            backdropAlphaExplicit_ = DefaultBackdropTintSet;
            if (!backdropAlphaExplicit_ && backdrop_ != Backdrop::None)
                backdropColor_ &= 0x00FFFFFFu;   // 默认白色是 None 的底色，不能盖住系统材质
        }

        virtual ~Window() {
            // 先退出窗口登记表，再执行任何可能回调用户代码的析构步骤。
            // 销毁窗口会同步投递 WM_DESTROY，而用户可能在 Closed 槽里重入
            // CloseAllOpenMenus()/ShowAt()；若此时登记表仍保留半析构的 this，
            // 遍历窗口表就会解引用已释放（甚至已被字符串复用）的 Window。
            // id_ 清零后 WM_DESTROY 不会重复注销。
            if (core_ && id_) {
                const int id = id_;
                id_ = 0;
                core_->UnregisterWindow(id, this);
            }
            StopPresentationTimer();
            displayClock_.Stop();
            if (connectionGroup_) connectionGroup_->disconnectAll();
            // 析构必须在 UI 线程执行。
            // 1) 置生存令牌死亡：render 线程此后不再 pin 本窗口（含队列里已存在的裸 Window* 项）；
            // 2) 等所有已 pin 的 render 帧跑完（inFlight 归零）。这一步必须在拿 renderLock_ 之前，
            //    否则 render 线程可能正阻塞在 renderLock_ 上，与"等 inFlight"互锁。
            if (live_) {
                live_->alive.store(false, std::memory_order_seq_cst);
                std::unique_lock<std::mutex> lk(live_->m);
                live_->cv.wait(lk, [this] {
                    return live_->inFlight.load(std::memory_order_seq_cst) == 0;
                });
            }
            dying_.store(true);   // 先置"将亡"：render 线程此后不再处理本窗口（避免用已释放的 this）
            detail::ReleaseAccessibility(this);   // 释放 UIA 根 provider / 元素缓存（定义在 ZufyUIWindowTool.h）
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // 与"正在出的一帧"串行
            ClearFrameworkTimers();   // 通知框架定时器：窗口将亡（让 Timer 与窗口解绑）
            if (rootElement_) rootElement_->AttachWindowRecursive(nullptr);
            if (customTitleBar_) customTitleBar_->AttachWindowRecursive(nullptr); if (menuBar_) menuBar_->AttachWindowRecursive(nullptr); if (statusBar_) statusBar_->AttachWindowRecursive(nullptr);   // 析构路径同样清归属
            UnregisterDropTarget();
            if (hwnd_) { DestroyWindow(hwnd_); hwnd_ = nullptr; }
            DiscardDeviceResources();
            // d2dFactory_ 由 AppCore 共享，不在此释放
        }

        // 供容器把"数据变更"与 render 线程串行：架构 B 下 GetChildren()/Draw() 在 render 线程读元素树，
        //   容器若在 UI 线程改自己的数据（如 vector push_back 重分配）会与 render 读并发 → 悬垂/堆损坏。
        std::unique_lock<std::recursive_mutex> LockRender() { return std::unique_lock<std::recursive_mutex>(renderLock_); }

        // 在 UI 线程同步出一帧到本窗口（持 renderLock_，与 render 线程串行）。
        //   render 线程模式下 WM_PAINT 不同步出帧（OnPaint 只 AdvanceFrame+RequestRender），
        //   弹出层首次显示（如菜单淡入前）必须靠这个同步把内容画好，否则淡入的是空内容 → "窗口在但不显示"。
        void RenderNowSync() {
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
            if (dying_.load()) return;
            if (!renderTarget_) { if (FAILED(CreateDeviceResources())) return; }
            AdvanceFrame();
            HRESULT hr = RenderFrame();
            if (FAILED(hr)) {
                RenderingError.Fire(hr);
                if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
            }
        }

        // A3：帧率上限 —— 不限时跟随显示器 vblank；>0 限制动画平均出帧率（降 GPU/CPU）。
        //   每窗口覆盖进程默认；SetFrameRateLimit(0) 显式取消上限（不再走默认）。
        void SetFrameRateLimit(int fps) { frameRateLimit_.store((fps < 0) ? 0 : fps, std::memory_order_relaxed); }
        // Opt in to Present1(0, DXGI_PRESENT_DO_NOT_WAIT). A busy queue is retried
        // by the existing timer / display clock; the UI thread never waits in Present.
        void SetNonBlockingPresent(bool enabled) {
            nonBlockingPresent_ = enabled;
            if (!enabled) displayClock_.Stop();
            UpdateTimerState();
        }
        bool GetNonBlockingPresent() const { return nonBlockingPresent_; }
        // Opt in to high-resolution pacing for the nonblocking path. Without this,
        // the normal 16ms timer drives retries (about 60 Hz on every monitor).
        void SetDisplayFramePacing(bool enabled) {
            displayFramePacing_ = enabled;
            if (!enabled) displayClock_.Stop();
            UpdateTimerState();
        }
        bool GetDisplayFramePacing() const { return displayFramePacing_; }
        double GetDisplayRefreshHz() const { return displayClock_.RefreshHz(); }
        int  GetFrameRateLimit() const { int v = frameRateLimit_.load(std::memory_order_relaxed); return v >= 0 ? v : s_defaultFrameRateLimit.load(std::memory_order_relaxed); }
        static void SetDefaultFrameRateLimit(int fps) { s_defaultFrameRateLimit.store((fps < 0) ? 0 : fps, std::memory_order_relaxed); }
        static int  GetDefaultFrameRateLimit() { return s_defaultFrameRateLimit.load(std::memory_order_relaxed); }

        void SetMouseCapture(UIElement* elem) { mouseCaptureElement_ = elem; }
        void ReleaseMouseCapture(UIElement* elem) {
            if (mouseCaptureElement_ == elem) mouseCaptureElement_ = nullptr;
        }

        // 窗口级按键钩子（在派发给焦点元素之前调用；返回 true 表示已处理）。供弹窗 ESC/Enter 等使用。
        virtual bool OnWindowKeyDown(int vk) { (void)vk; return false; }

        // 可注册的临时键处理器（抽屉/浮层用）。在 OnWindowKeyDown 之后、焦点元素之前调用。
        using KeyHandler = std::function<bool(int)>;
        int AddKeyHandler(KeyHandler handler) {
            if (!handler) return 0;
            int id = nextKeyHandlerId_++;
            keyHandlers_.push_back({ id, std::move(handler) });
            return id;
        }
        void RemoveKeyHandler(int id) {
            keyHandlers_.erase(
                std::remove_if(keyHandlers_.begin(), keyHandlers_.end(),
                    [id](const auto& entry) { return entry.first == id; }),
                keyHandlers_.end());
        }

        // 窗口级定时器钩子（WM_TIMER；返回 true 表示已处理）。id 为 SetTimer 传入的 id。
        virtual bool OnWindowTimer(int id) { (void)id; return false; }

        // ---- 框架定时器 ----
        // 创建一个基于信号的循环定时器：intervalMs>0 时立即启动，到点触发 Timer::Tick（UI 线程）。
        // 用法：auto t = CreateTimer(500); t->Tick.connect([this]{ ... });
        std::shared_ptr<Timer> CreateTimer(int intervalMs = 1000);

    private:
        friend class Timer;
        friend class detail::RenderHost;   // 独立渲染线程可调 RenderOnThread/NeedsRenderFrame
        bool ApplyDisplayAffinity() {
            displayAffinityApplied_ = false;
            if (!hwnd_) return true;
            DWORD value = WDA_NONE;
            if (displayAffinity_ == DisplayAffinity::ExcludeFromCapture) value = WDA_EXCLUDEFROMCAPTURE;
            else if (displayAffinity_ == DisplayAffinity::MonitorOnly) value = WDA_MONITOR;
            displayAffinityApplied_ = SetWindowDisplayAffinity(hwnd_, value) != FALSE;
            if (!displayAffinityApplied_)
                detail::ReportError(L"Window::SetDisplayAffinity failed (system or capture backend unsupported)");
            DisplayAffinityChanged.Fire(displayAffinity_, displayAffinityApplied_);
            return displayAffinityApplied_;
        }
        void FitFullscreenToMonitor() {
            if (!hwnd_ || !fullscreen_) return;
            HMONITOR mon = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi = { sizeof(mi) };
            if (!mon || !GetMonitorInfoW(mon, &mi)) return;
            SetWindowPos(hwnd_, HWND_TOP,
                mi.rcMonitor.left, mi.rcMonitor.top,
                mi.rcMonitor.right - mi.rcMonitor.left,
                mi.rcMonitor.bottom - mi.rcMonitor.top,
                SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_NOACTIVATE |
                (fullscreenWasVisible_ ? SWP_SHOWWINDOW : 0));
        }
        UINT_PTR AllocFrameworkTimerId() { return nextFrameworkTimerId_++; }
        void RegisterFrameworkTimer(UINT_PTR id, Timer* t) { frameworkTimers_[id] = t; }
        void UnregisterFrameworkTimer(UINT_PTR id, Timer* t) {
            auto it = frameworkTimers_.find(id);
            if (it != frameworkTimers_.end() && it->second == t) frameworkTimers_.erase(it);
        }
        void FireFrameworkTimer(UINT_PTR id);
        void ClearFrameworkTimers();
        std::unordered_map<UINT_PTR, Timer*> frameworkTimers_;
        UINT_PTR nextFrameworkTimerId_ = 0x7F00;   // 框架定时器 id 段（避开库内部 1/应用自定义）
        std::vector<std::pair<int, std::function<void()>>> overlaySync_;   // 外部浮窗同步回调（HwndView）
        int nextOverlaySyncId_ = 0;
        std::vector<std::pair<int, KeyHandler>> keyHandlers_;
        int nextKeyHandlerId_ = 1;
        inline static constexpr UINT_PTR kOverlaySyncTimer = 0x7E01;
    public:

        // 窗口尺寸变化钩子（WM_SIZE）；用于依赖客户区宽度的收尾布局（如弹窗按钮靠右）
        virtual void OnWindowSize() {}

        // ---- 内容绘制（可重写）----
        // 默认绘制背景之上的元素树；子类可重写以完全自绘（弹出层 / 自定义窗口）。
        virtual void RenderContent(ID2D1DeviceContext* rt) {
            D2D1_SIZE_F rsz = rt->GetSize();
            if (rsz.width <= 0.0f || rsz.height <= 0.0f)
                rsz = D2D1::SizeF(clientWidthDip_, clientHeightDip_);
            if (rootElement_ || customTitleBar_ || menuBar_ || statusBar_) {
                D2D1_RECT_F full = D2D1::RectF(0, 0, rsz.width, rsz.height);
                for (auto* e : npBefore_) ComposeImpl(e, rt, full, true);
                if (rootElement_) ComposeImpl(rootElement_.get(), rt, full, true);
                for (auto* e : npAfter_) ComposeImpl(e, rt, full, true);
            }
        }
        float GetClientWidthDip()  const { return clientWidthDip_; }
        float GetClientHeightDip() const { return clientHeightDip_; }
        float GetDpiScale() const { return (float)dpi_; }
        // 屏幕物理像素 → DIP（供拖放坐标转换；dpi_ 为窗口 DPI）
        float ScreenPxToDipX(int px) const { return px * 96.0f / (dpi_ ? (float)dpi_ : 96.0f); }
        float ScreenPxToDipY(int py) const { return py * 96.0f / (dpi_ ? (float)dpi_ : 96.0f); }
        // 拖放：命中并向上冒泡到“启用落点”的元素（定义在 ZufyUIDragDrop.h）
        UIElement* DropTargetAt(float dipX, float dipY);
        // 整窗拖放：启用后，光标未命中任何“启用落点”的元素时，由窗口本身接收
        // （x/y 为窗口客户区 DIP；在 DragEnter/Over/Drop 里设置 e.effect）
        void SetDropTargetEnabled(bool on) { windowDropEnabled_ = on; }
        bool IsDropTargetEnabled() const { return windowDropEnabled_; }
        ZSignal<DragEventArgs&> DragEnter, DragOver, DragLeave, Drop;   // 窗口级拖放信号
        bool windowDropEnabled_ = false;
        void RegisterDropTarget();     // OLE RegisterDragDrop（阶段1）
        void UnregisterDropTarget();
        // 发起 OLE 拖出（阶段2，定义在 ZufyUIDragDrop.h）；返回最终落点效果
        DWORD BeginDrag(DragDataBuilder& data,
                        DWORD allowed = DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK,
                        UIElement* source = nullptr);

        // ---- 消息拦截（万能入口）----
        // 在框架默认处理之前调用；返回 true = 已处理/拦截，框架不再处理（result 作为返回值）
        virtual bool OnWindowMessage(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* result) {
            (void)msg; (void)wParam; (void)lParam; (void)result; return false;
        }
        // 框架处理之后的旁路观察（不改变结果）；调试/联动用
        virtual void OnWindowMessageHandled(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT result) {
            (void)msg; (void)wParam; (void)lParam; (void)result;
        }
        // WM_CLOSE：返回 true 取消关闭（与 Closing 信号等效的虚函数形式）
        virtual bool OnWindowClosing() { return false; }

        // ---- 窗口创建参数（可重写；默认 = 普通顶层窗口）----
        virtual DWORD GetCreateStyle()   const { return WS_OVERLAPPEDWINDOW; }
        virtual DWORD GetCreateExStyle() const { return WS_EX_NOREDIRECTIONBITMAP; }
        virtual void  GetCreatePos(int& x, int& y) const { (void)x; (void)y; }   // 默认不调整：用 Create 传入的 x/y
        virtual bool  WantDwmChrome()    const { return true; }   // 系统边框/阴影/圆角/非客户区
        virtual bool  WantBackdrop()     const { return true; }   // 是否应用 Backdrop

        // 屏蔽本窗口输入（模态弹窗作为本窗口子窗口时用；不 disable HWND，避免连带影响子弹窗）
        void SetInputBlocked(bool on) { inputBlocked_ = on; }
        void SetAccessibilityEnabled(bool on) {
            accessibilityEnabled_ = on;
            if (!on) {
                detail::ReleaseAccessibility(this);
                detail::NotifyUiaWindowDestroyed(hwnd_);
            }
        }
        bool IsAccessibilityEnabled() const { return accessibilityEnabled_; }
        // 每窗口一个自动化 ID 计数器（未显式设 AutomationId 的元素自动编号 e1/e2…）；避免多窗口/多根全局撞号
        unsigned NextAccessibleAutoId() { return ++accessibleAutoIdCounter_; }

        void SyncOverlays() { for (auto& e : overlaySync_) if (e.second) e.second(); }
        // 外部浮窗同步注册（HwndView 用）：由 WM_MOVE/WM_SIZE/WM_DPICHANGED 及兜底定时器统一驱动
        int AddOverlaySync(std::function<void()> fn) {
            if (!fn) return 0;
            int id = ++nextOverlaySyncId_;
            overlaySync_.push_back({ id, std::move(fn) });
            if (hwnd_ && overlaySync_.size() == 1) SetTimer(hwnd_, kOverlaySyncTimer, 16, nullptr);
            return id;
        }
        void RemoveOverlaySync(int id) {
            overlaySync_.erase(std::remove_if(overlaySync_.begin(), overlaySync_.end(),
                [id](const std::pair<int, std::function<void()>>& e) { return e.first == id; }), overlaySync_.end());
            if (hwnd_ && overlaySync_.empty()) KillTimer(hwnd_, kOverlaySyncTimer);
        }

        // ---- 外部视觉挂载（给 WebView2 CompositionController / 视频等“渲染进 DComp 树”的内容）----
        //   返回一个 WinRT ContainerVisual（IUnknown*，已作为根视觉的子级插在最上层），
        //   交给外部（如 ICoreWebView2CompositionController::put_RootVisualTarget）即可。
        //   注意：①坐标按**物理像素**处理（DIP * dpi/96 由 SetExternalVisualBounds 完成）；
        //        ②设备丢失/重建后视觉树会被重建，需要重新创建并重新挂载（监听 Window::DeviceLost）；
        //        ③它属于 DComp 视觉，会盖在 ZufyUI 自绘内容之上（菜单/下拉是独立窗口，不受影响）。
        IUnknown* CreateExternalVisual() {
            if (!compositor_ || !rootVisual_) return nullptr;
            Microsoft::WRL::ComPtr<IContainerVisual> cv;
            if (FAILED(compositor_->CreateContainerVisual(&cv)) || !cv) return nullptr;
            Microsoft::WRL::ComPtr<IVisual> v;
            if (FAILED(cv.As(&v))) return nullptr;
            Microsoft::WRL::ComPtr<IContainerVisual> rootc;
            if (FAILED(rootVisual_->QueryInterface(IID_PPV_ARGS(&rootc)))) return nullptr;
            Microsoft::WRL::ComPtr<IVisualCollection> children;
            if (FAILED(rootc->get_Children(&children))) return nullptr;
            children->InsertAtTop(v.Get());
            IUnknown* out = nullptr;
            v->QueryInterface(IID_PPV_ARGS(&out));
            return out;   // 调用方负责 Release
        }
        // 用元素矩形（客户区 DIP）设置外部视觉的位置/尺寸（内部换算物理像素）
        void SetExternalVisualBounds(IUnknown* visual, float xDip, float yDip, float wDip, float hDip) {
            if (!visual) return;
            Microsoft::WRL::ComPtr<IVisual> v;
            if (FAILED(visual->QueryInterface(IID_PPV_ARGS(&v)))) return;
            float s = (dpi_ > 0) ? (dpi_ / 96.0f) : 1.0f;
            v->put_Offset({ xDip * s, yDip * s, 0.0f });
            v->put_Size({ max(1.0f, wDip * s), max(1.0f, hDip * s) });
        }
        void RemoveExternalVisual(IUnknown* visual) {
            if (!visual || !rootVisual_) return;
            Microsoft::WRL::ComPtr<IVisual> v;
            if (FAILED(visual->QueryInterface(IID_PPV_ARGS(&v)))) return;
            Microsoft::WRL::ComPtr<IContainerVisual> rootc;
            if (FAILED(rootVisual_->QueryInterface(IID_PPV_ARGS(&rootc)))) return;
            Microsoft::WRL::ComPtr<IVisualCollection> children;
            if (FAILED(rootc->get_Children(&children))) return;
            children->Remove(v.Get());
        }
        UIElement* GetFocusedElement() const { return focusedElement_; }
        UIElement* GetHoveredElement() const { return currentHovered_; }
        UIElement* GetPressedElement() const { return pressedElement_; }
        void FocusElement(UIElement* e) { SetFocusElement(e, false); }   // 供无障碍 SetFocus
        const detail::FrameStats& DebugStats() const { return debugStats_; }   // 调试：当前帧统计
        UIElement* HitTestElementDIP(float x, float y) { return HitTestElement(x, y); }   // 供无障碍按点命中（DIP）
        void ForgetAccessibleElement(UIElement* e);   // 定义在 ZufyUIWindowTool.h：元素析构时清 provider 缓存
        bool IsInputBlocked() const { return inputBlocked_; }

        // 背景效果：Backdrop=要什么（亚克力/云母/普通/毛玻璃…），tint=ARGB 着色（不需要就调这个单参重载）
        // 只选背景模式：叠加底色跟随主题（ThemeRole::Backdrop：浅色白 / 深色黑）。
        //   alpha 用 backdropFollowAlpha_（= 应用设定的"跟随时的不透明度"），**不能用当前 backdropColor_ 的 alpha**：
        //   否则一旦显式设过不透明色（如 0xFF202020），再切回跟随就会得到"主题色 + 完全不透明"，把亚克力/云母整个盖住。
        void SetBackdrop(Backdrop backdrop) {
            backdrop_ = backdrop;
            backdropUserTinted_ = false;
            // 没显式设过 tint 时，None 用默认不透明白；Acrylic/Mica 必须透明，
            // 否则会把系统材质整个盖住（旧默认的 0xFF 就是这个问题）。
            DWORD alpha = (backdrop == Backdrop::None || backdropAlphaExplicit_) ? backdropFollowAlpha_ : 0;
            backdropColor_ = (alpha << 24) | (backdropColor_ & 0x00FFFFFFu);
            SyncThemeBackdrop();   // 颜色变化时它内部会 ApplyBackdrop()
            ApplyBackdrop();       // 模式本身变化也要应用
        }
        // 显式指定叠加底色 → 锁定，之后不再被主题覆盖（tint 含 0x00000000 = 明确要求全透明，同样算显式）
        void SetBackdrop(Backdrop backdrop, DWORD tint) {
            backdrop_ = backdrop;
            backdropColor_ = tint;
            backdropUserTinted_ = true;
            backdropAlphaExplicit_ = true;
            backdropFollowAlpha_ = (tint >> 24) & 0xFF;   // 记住这个不透明度，供将来切回"跟随主题"复用
            ApplyBackdrop();
        }
        Backdrop GetBackdrop() const { return backdrop_; }
        DWORD GetBackdropColor() const { return backdropColor_; }   // 供测试/诊断：AARRGGBB
        // 背景实现方式：用什么 API（Auto / System / Accent）
        // 当前是否在用系统材质（Win11 Mica/Acrylic）；false 表示走了 AccentState 路径
        bool IsSystemBackdropActive() const { return systemBackdropActive_; }

        // 信号：所选方案在当前系统运行时不受支持（例如 Win10 上强制 System 云母）
        ZSignal<> BackdropUnsupported;
        // 信号：设备丢失（GPU 移除/重置/交换链失效）；槽内可重建自有 GPU 资源
        ZSignal<> DeviceLost;
        // 信号：渲染致命错误（非设备丢失类）
        ZSignal<HRESULT> RenderingError;

        // 背景色（等价于 SetBackdrop 的 argb 参数）：A=透出多少背景，RGB=叠加色
        void SetBackgroundColor(Color color) {
            auto to8 = [](float f) -> DWORD { f = clamp(f, 0.0f, 1.0f); return (DWORD)(f * 255.0f + 0.5f); };
            backdropColor_ = (to8(color.a) << 24) | (to8(color.r) << 16) | (to8(color.g) << 8) | to8(color.b);
            backdropUserTinted_ = true;
            if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
        }
        static void SetDefaultBackdrop(Backdrop backdrop, DWORD tint = 0x00000000) {
            DefaultBackdrop = backdrop;
            DefaultBackdropColor = tint;
            DefaultBackdropTintSet = true;
        }

        // x/y 为屏幕像素位置；默认 CW_USEDEFAULT（系统决定）。传入具体位置即以此为准；
        // 未传时可由 GetCreatePos 覆盖（弹出层用）。
        bool Create(int width, int height, const std::wstring& title,
                    int x = CW_USEDEFAULT, int y = CW_USEDEFAULT) {
            // 兜底：正常情况下 DPI 感知已在静态初始化阶段设置（早于任何窗口）；此处重复调用是幂等的。
            detail::EnsureProcessDpiAwareness();
            OleInitialize(nullptr);   // OLE 拖放（阶段1：接收拖入）；同线程幂等（已在 Compositor 处同栈 STA）

            UINT sysDpi = GetDpiForSystem();
            if (sysDpi == 0) sysDpi = 96;
            int physicalWidth = MulDiv(width, sysDpi, 96);
            int physicalHeight = MulDiv(height, sysDpi, 96);

            WNDCLASSEXW wc = {};
            wc.cbSize = sizeof(WNDCLASSEXW);
            wc.lpfnWndProc = Window::WndProc;
            wc.hInstance = GetModuleHandle(nullptr);
            wc.lpszClassName = L"ZufyUIWindowClass";
            wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
            wc.hbrBackground = nullptr;
            RegisterClassExW(&wc);

            // 关键：owner 必须在“创建时”通过 CreateWindowEx 的父窗口参数建立。
            // 若先以 nullptr 创建、事后再 SetWindowLongPtr(GWLP_HWNDPARENT)，窗口在创建时
            // 已作为独立顶层窗口登记，会拿到自己的任务栏按钮，且最小化不会随所有者隐藏。
            HWND hwndOwner = owner_ ? owner_->hwnd_ : nullptr;
            DWORD style = GetCreateStyle();
            if (owner_ && ownedMinimizePolicy_ == OwnedMinimizePolicy::DisableMinimize)
                style &= ~WS_MINIMIZEBOX;   // 方案4：创建时就置灰最小化按钮
            int cposX = x, cposY = y;
            explicitPosition_ = x != CW_USEDEFAULT || y != CW_USEDEFAULT;
            GetCreatePos(cposX, cposY);   // 可重写：覆盖成绝对位置
            hwnd_ = CreateWindowExW(GetCreateExStyle(), L"ZufyUIWindowClass", title.c_str(), style,
                cposX, cposY, physicalWidth, physicalHeight,
                hwndOwner, nullptr, GetModuleHandle(nullptr), this);
            if (!hwnd_) { detail::ReportError(L"Window::Create: CreateWindowExW failed"); return false; }
            if (!closeEnabled_) {
                if (HMENU menu = GetSystemMenu(hwnd_, FALSE))
                    EnableMenuItem(menu, SC_CLOSE, MF_BYCOMMAND | MF_GRAYED);
            }
            ApplyDisplayAffinity();   // 应用级默认策略在 HWND 已存在后落到真实窗口

            dpi_ = GetDpiForWindow(hwnd_);
            if (dpi_ == 0) dpi_ = 96;
            RegisterDropTarget();   // OLE 接收拖入（阶段1）
            SetGlobalDpiScale(dpi_ / 96.0f);   // UI 线程也用同一 DPI 上下文：否则 UI 侧 Snap 命中测试与渲染吸附不一致
            { RECT rc0; GetClientRect(hwnd_, &rc0);   // WM_SIZE 守卫的初始尺寸（必须在窗口创建后取）
              lastClientW_ = (UINT)(rc0.right - rc0.left); lastClientH_ = (UINT)(rc0.bottom - rc0.top); }

            d2dFactory_ = core_->GetFactory();   // 共享工厂（进程级）
            if (!d2dFactory_) { detail::ReportError(L"Window::Create: D2D factory unavailable"); return false; }

            if (FAILED(CreateDeviceResources())) return false;
            if (FAILED(CreateCompositionBackend())) return false;

            id_ = core_->RegisterWindow(this);
            detail::LogInfo(L"Window", L"created hwnd=0x" + std::to_wstring((unsigned long long)(uintptr_t)hwnd_) + L"  \"" + title + L"\"");

            if (WantDwmChrome()) {
                ApplyBackdrop();
                ApplyTitleBarColors();
                ApplyWindowCorner();
            }
            else {
                // 无系统边框/阴影/圆角/非客户区（弹出层 / 无边框窗口）
                DWMNCRENDERINGPOLICY pol = DWMNCRP_DISABLED;
                DwmSetWindowAttribute(hwnd_, DWMWA_NCRENDERING_POLICY, &pol, sizeof(pol));
                int corner = DWMWCP_DONOTROUND;
                DwmSetWindowAttribute(hwnd_, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));
                DWORD borderNone = 0xFFFFFFFE;
                DwmSetWindowAttribute(hwnd_, DWMWA_BORDER_COLOR, &borderNone, sizeof(borderNone));
                MARGINS mg = { 0, 0, 0, 0 };
                DwmExtendFrameIntoClientArea(hwnd_, &mg);
                ApplyAccentState(ACCENT_DISABLED);
            }

            if (s_defaultAppIconBig_) SetAppIcon(s_defaultAppIconBig_, s_defaultAppIconSmall_);   // 应用全局默认图标（RegisterApp 设置）

            // 亚克力参数变化 → 重新加载亚克力（重建 DComp 效果图 + 重绘）
            Connect(UIZSignals::ReloadAcrylic, [this]() {
                noiseBrush_.Reset();   // 噪点参数可能变了，重建
                DestroyWallpaperLayer();   // 手动背景参数可能变了，强制重建图层
                ApplyBackdrop();
                if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
                });

            // 主题变化（应用级 nullptr 或本窗口）→ 失效缓存 + 背景跟随 + 重绘
            Connect(UIZSignals::ThemeChanged, [this](Window* w) {
                if (w == this || (!w && useAppTheme_)) OnThemeChanged();   // 应用主题变化：不用应用主题的窗口忽略
                });
            Connect(UIZSignals::ThemeReapply, [this](Window* w) {
                if (!w || w == this) RequestThemeReapply();
                });
            Connect(UIZSignals::StyleChanged, [this](Window* w) {
                if (!w || w == this) OnStyleChanged();
                });
            themeReapply_ = true;   // 首帧把当前主题套到可见子树

            auto defaultRoot = std::make_shared<ColumnBox>();
            defaultRoot->SetMargin(Thickness(20, 20, 20, 20));
            defaultRoot->SetSpacing(10);
            rootElement_ = defaultRoot;
            rootElement_->AttachWindowRecursive(this);
            layoutNeeded_ = true;

            defaultIMC_ = ImmAssociateContext(hwnd_, NULL);   // 取默认 HIMC：分离再恢复（ImmGetContext 后 ReleaseContext 会让句柄失效）
            if (defaultIMC_) ImmAssociateContext(hwnd_, defaultIMC_);

            // 不在这里显示窗口：何时显示由应用决定（可先配置好背景/标题栏再 Show()）。

            // 启动常驻定时器
            UpdateTimerState();
            animationTimerActive_ = true; // 常驻定时器标志

            if (WantDwmChrome() && DefaultWindowSetup) DefaultWindowSetup(*this);
            return true;
        }

        void SetRootLayout(std::shared_ptr<Layout> layout) {
            if (!layout) return;
            if (rootElement_ && rootElement_ != layout) {
                detail::ReleaseAccessibility(this);
                detail::NotifyUiaWindowDestroyed(hwnd_);
                rootElement_->AttachWindowRecursive(nullptr);
            }
            rootElement_ = layout;
            rootElement_->AttachWindowRecursive(this);
            layoutNeeded_ = true;
            layoutInvalidated_ = true;
            InvalidateRect(hwnd_, nullptr, FALSE);
        }

        std::shared_ptr<Layout> GetRootLayout() const { return rootElement_; }

        void SetContextMenu(std::shared_ptr<Menu> menu) { windowContextMenu_ = menu; }
        void CloseContextMenu() { CloseActiveMenuWindow(); }

        std::shared_ptr<ColumnBox> GetRootColumnBox() const {
            return std::dynamic_pointer_cast<ColumnBox>(rootElement_);
        }

        void SetTitleBarColors(COLORREF caption, COLORREF text, COLORREF border) {
            captionColor_ = caption; textColor_ = text; borderColor_ = border;
            if (hwnd_) ApplyTitleBarColors();
        }
        void SetCaptionColor(COLORREF color) { captionColor_ = color; if (hwnd_) ApplyTitleBarColors(); }
        void SetTitleTextColor(COLORREF color) { textColor_ = color; if (hwnd_) ApplyTitleBarColors(); }
        void SetBorderColor(COLORREF color) { borderColor_ = color; if (hwnd_) ApplyTitleBarColors(); }

        void SetMinSize(int width, int height) {
            hasCustomMinSize_ = true;
            customMinWidth_ = width;
            customMinHeight_ = height;
        }

        // 多窗口常用：把窗口移动到指定位置 / 设置尺寸（单位 DIP）
        void SetPosition(int x, int y) {
            if (!hwnd_) return;
            explicitPosition_ = true;
            SetWindowPos(hwnd_, nullptr, MulDiv(x, dpi_, 96), MulDiv(y, dpi_, 96), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        }
        void SetSize(int width, int height) {
            if (!hwnd_) return;
            SetWindowPos(hwnd_, nullptr, 0, 0, MulDiv(width, dpi_, 96), MulDiv(height, dpi_, 96), SWP_NOMOVE | SWP_NOZORDER);
        }
        bool IsValid() const { return hwnd_ != nullptr; }
        int GetId() const { return id_; }
        HWND GetHwnd() const { return hwnd_; }

        // 便捷：显示 / 隐藏 / 置顶（z 序最上）
        void Show() {
            if (!hwnd_ || presentationState_ == PresentationState::Closing) return;
            PrepareWindowShow();
            if (!hwnd_) return;
            ShowWindow(hwnd_, SW_SHOW);
        }
        void ShowNoActivate() {
            if (!hwnd_ || presentationState_ == PresentationState::Closing) return;
            PrepareWindowShow();
            if (!hwnd_) return;
            // 首显时 ShowWindow 可能服从 STARTUPINFO 的激活策略；显式 SWP 更稳定，
            // 并由 WM_WINDOWPOSCHANGED 补启动无激活弹出层的刷新定时器。
            if (IsIconic(hwnd_))
                ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
            else
                SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                    SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_NOZORDER |
                    SWP_NOSIZE | SWP_NOMOVE);
        }
        void Hide() { if (hwnd_) ShowWindow(hwnd_, SW_HIDE); }
        void Raise() { if (hwnd_) SetWindowPos(hwnd_, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }

        // ---- 系统隐私 / 全屏 ----
        // ExcludeFromCapture = WDA_EXCLUDEFROMCAPTURE（Windows 10 2004+；截图中完全不可见）。
        // MonitorOnly       = WDA_MONITOR（旧系统兼容的受保护内容语义）。
        bool SetDisplayAffinity(DisplayAffinity affinity) {
            displayAffinity_ = affinity;
            return ApplyDisplayAffinity();
        }
        DisplayAffinity GetDisplayAffinity() const { return displayAffinity_; }
        bool IsDisplayAffinityApplied() const { return displayAffinityApplied_; }
        // 应用级策略会同时覆盖当前所有窗口，并成为后续新窗口的默认值。
        static bool SetApplicationDisplayAffinity(DisplayAffinity affinity) {
            DefaultDisplayAffinity = affinity;
            bool allApplied = true;
            for (Window* w : detail::AppCore::Instance().Windows()) {
                if (!w) continue;
                allApplied = w->SetDisplayAffinity(affinity) && allApplied;
            }
            return allApplied;
        }

        // 无边框覆盖当前显示器；进入时隐藏自定义标题栏，退出时恢复原样式、位置和标题栏状态。
        // 这是窗口级全屏，不改变显示器分辨率、不独占显示设备。
        bool SetFullscreen(bool enabled) {
            return enabled ? EnterFullscreen() : ExitFullscreen();
        }
        bool EnterFullscreen() {
            if (!hwnd_) return false;
            if (fullscreen_) return true;
            fullscreenPlacement_ = {};
            fullscreenPlacement_.length = sizeof(fullscreenPlacement_);
            if (!GetWindowPlacement(hwnd_, &fullscreenPlacement_)) return false;
            fullscreenStyleSaved_ = GetWindowLongPtr(hwnd_, GWL_STYLE);
            fullscreenExStyleSaved_ = GetWindowLongPtr(hwnd_, GWL_EXSTYLE);
            fullscreenTitleBarVisibleSaved_ = titleBarVisible_;
            fullscreenWasVisible_ = IsWindowVisible(hwnd_) != FALSE;
            fullscreen_ = true;
            SetTitleBarVisible(false);
            LONG_PTR style = (fullscreenStyleSaved_ & ~(LONG_PTR)WS_OVERLAPPEDWINDOW) | WS_POPUP;
            SetWindowLongPtr(hwnd_, GWL_STYLE, style);
            SetWindowLongPtr(hwnd_, GWL_EXSTYLE, fullscreenExStyleSaved_);
            FitFullscreenToMonitor();
            FullscreenChanged.Fire(true);
            return true;
        }
        bool ExitFullscreen() {
            if (!hwnd_ || !fullscreen_) return false;
            fullscreen_ = false;
            SetWindowLongPtr(hwnd_, GWL_STYLE, fullscreenStyleSaved_);
            SetWindowLongPtr(hwnd_, GWL_EXSTYLE, fullscreenExStyleSaved_);
            SetWindowPlacement(hwnd_, &fullscreenPlacement_);
            if (!fullscreenWasVisible_) ShowWindow(hwnd_, SW_HIDE);
            SetTitleBarVisible(fullscreenTitleBarVisibleSaved_);
            SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER |
                SWP_NOACTIVATE | SWP_FRAMECHANGED);
            RefreshWindowFrameState();
            layoutNeeded_ = true;
            layoutInvalidated_ = true;
            SyncOverlays();
            InvalidateRect(hwnd_, nullptr, TRUE);
            FullscreenChanged.Fire(false);
            return true;
        }
        bool ToggleFullscreen() { return SetFullscreen(!fullscreen_); }
        bool IsFullscreen() const { return fullscreen_; }

        // 整窗内容不透明度（0..1）；弹出层渐显/淡出用（改 DComp 内容视觉的 opacity，立即生效）
        void SetContentOpacity(float opacity) {
            if (opacity < 0.0f) opacity = 0.0f;
            if (opacity > 1.0f) opacity = 1.0f;
            if (!contentVisual_) return;
            IVisual* v = nullptr;   // put_Opacity 在 IVisual 上，ISpriteVisual 未直接暴露
            if (SUCCEEDED(contentVisual_->QueryInterface(IID_PPV_ARGS(&v))) && v) {
                v->put_Opacity(opacity);
                v->Release();
            }
        }



        // 父子（owned）窗口：设置所有者后，本窗口会始终位于所有者之上，并随所有者最小化。
        void SetOwner(Window* owner) {
            for (Window* ancestor = owner; ancestor; ancestor = ancestor->owner_)
                if (ancestor == this) return;
            owner_ = owner;
            if (hwnd_) SetWindowLongPtr(hwnd_, GWLP_HWNDPARENT, (LONG_PTR)(owner ? owner->hwnd_ : nullptr));
        }
        Window* GetOwner() const { return owner_; }

        // ---- 便捷：取得本窗口拥有的全部子窗口（owner == this）----
        std::vector<Window*> GetOwnedWindows() const {
            std::vector<Window*> out;
            if (!core_) return out;
            for (Window* w : core_->Windows())
                if (w && w != this && w->GetOwner() == this) out.push_back(w);
            return out;
        }

        void SetPlacement(Placement value) { placement_ = value; placementApplied_ = false; }
        Placement GetPlacement() const { return placement_; }
        void CenterOnOwner() { CenterWindow(true); }
        void CenterOnScreen() { CenterWindow(false); }
        void SetMovable(bool value) { movable_ = value; BehaviorChanged.Fire(); }
        bool IsMovable() const { return movable_; }
        void SetCloseEnabled(bool value) {
            closeEnabled_ = value;
            if (hwnd_) {
                if (HMENU menu = GetSystemMenu(hwnd_, FALSE))
                    EnableMenuItem(menu, SC_CLOSE, MF_BYCOMMAND | (value ? MF_ENABLED : MF_GRAYED));
            }
            BehaviorChanged.Fire();
        }
        bool IsCloseEnabled() const { return closeEnabled_; }
        void SetCloseOnEscape(bool value) { closeOnEscape_ = value; }
        bool GetCloseOnEscape() const { return closeOnEscape_; }
        void SetFollowOwner(bool value) { followOwner_ = value; }
        bool GetFollowOwner() const { return followOwner_; }
        void SetMoveBounds(MoveBounds value) {
            moveBounds_ = value;
            if (hwnd_ && value == MoveBounds::OwnerClient && IsZoomed(hwnd_)) ShowWindow(hwnd_, SW_RESTORE);
            ConstrainToMoveBounds();
            BehaviorChanged.Fire();
        }
        MoveBounds GetMoveBounds() const { return moveBounds_; }
        void SetTransitionDurations(int enterMs, int exitMs) {
            enterDuration_ = max(0, min(enterMs, 2000));
            exitDuration_ = max(0, min(exitMs, 2000));
        }
        PresentationState GetPresentationState() const { return presentationState_; }
        float GetPresentationProgress() const { return presentationOpacity_; }
        bool IsTransitionActive() const { return transitionActive_; }
        void RequestClose(CloseReason reason = CloseReason::Programmatic) {
            if (hwnd_) PostMessageW(hwnd_, WM_CLOSE, kCloseRequestTag, static_cast<LPARAM>(reason));
        }
        void ForceClose() { RequestClose(CloseReason::Forced); }
        CloseReason GetCloseReason() const { return closeReason_; }

        // ================= 自定义标题栏 / 窗口外观 =================
        // 安装自定义标题栏（参数一般是 ZufyUIWindowTool.h 里的 TitleBar；基类 UIElement 即可）。
        // 传 nullptr 取消，恢复原生标题栏。该控件“不参与布局”，由 Window 放到 (0,0)，
        // 并把根布局整体下移其高度；绘制时机由控件自身声明（默认 DrawAfterLayout）。
        void SetCustomTitleBar(std::shared_ptr<UIElement> bar) {
            if (customTitleBar_ && customTitleBar_ != bar) {
                customTitleBar_->SetParent(nullptr);   // 内部已 AttachWindowRecursive(nullptr)，无需再调
            }
            customTitleBar_ = std::move(bar);
            if (customTitleBar_) {
                customTitleBar_->SetParent(nullptr);   // 不进入根布局的父子链
                customTitleBar_->AttachWindowRecursive(this);
                themeReapply_ = true;                  // 新装的 chrome 也必须套当前主题（否则"先设主题、再装标题栏"拿不到主题色）
                // 默认绘制在“正常布局之后、覆盖层之前”（可由控件自行改成 DrawBeforeLayout）
                if (customTitleBar_->GetLayoutParticipation() == UIElement::LayoutParticipation::Normal)
                    customTitleBar_->SetLayoutParticipation(UIElement::LayoutParticipation::DrawAfterLayout);
                // 套用当前标题栏可见性，避免“先 SetTitleBarVisible(false) 再装栏”时状态不一致
                customTitleBar_->SetVisible(titleBarVisible_);
                // 把当前窗口标题灌进标题栏（否则自定义标题栏标题为空）
                {
                    wchar_t buf[512] = {};
                    if (hwnd_) GetWindowTextW(hwnd_, buf, 512);
                    lastWindowTitle_ = buf;
                    customTitleBar_->SetWindowTitle(lastWindowTitle_);
                    HICON icon = hwnd_ ? (HICON)SendMessageW(hwnd_, WM_GETICON, ICON_BIG, 0) : nullptr;
                    if (!icon && hwnd_) icon = (HICON)GetClassLongPtrW(hwnd_, GCLP_HICON);
                    if (icon) customTitleBar_->SetWindowIconFromHICON(icon);
                }
            }
            bool wasCustom = customFrame_;
            customFrame_ = (customTitleBar_ != nullptr);
            if (!customTitleBar_) customTitleBarHeight_ = 0.0f;
            // 保留 WS_CAPTION：靠 WM_NCCALCSIZE 把客户区扩展到整窗（不改窗口样式）。
            ApplyWindowCorner();
            if (hwnd_ && customFrame_ != wasCustom) {
                SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                    SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
                // 恢复原生标题栏时，强制重绘非客户区，否则 DWM 可能不重画系统标题栏（表现为透明/看不见）
                RedrawWindow(hwnd_, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
                // 重新应用背景/材质，避免取消后边框/材质状态没恢复
                ApplyBackdrop();
                layoutNeeded_ = true;
                layoutInvalidated_ = true;
                InvalidateRect(hwnd_, nullptr, TRUE);
            }
        }
        std::shared_ptr<UIElement> GetCustomTitleBar() const { return customTitleBar_; }
        bool HasCustomTitleBar() const { return customTitleBar_ != nullptr; }
        float GetCustomTitleBarHeight() const { return customTitleBarHeight_; }

        // ---- 顶部菜单栏 / 底部状态栏（窗口级 chrome，不参与根布局）----
        void SetMenuBar(std::shared_ptr<UIElement> mb) {
            if (menuBar_ && menuBar_ != mb) menuBar_->SetParent(nullptr);
            menuBar_ = std::move(mb);
            if (menuBar_) {
                menuBar_->SetParent(nullptr);
                menuBar_->AttachWindowRecursive(this);
                themeReapply_ = true;   // 同 SetCustomTitleBar：新装 chrome 要套当前主题
                if (menuBar_->GetLayoutParticipation() == UIElement::LayoutParticipation::Normal)
                    menuBar_->SetLayoutParticipation(UIElement::LayoutParticipation::DrawAfterLayout);
            }
            layoutNeeded_ = true; layoutInvalidated_ = true;
            if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
        }
        std::shared_ptr<UIElement> GetMenuBar() const { return menuBar_; }
        // 有自定义标题栏时，菜单栏是否叠在标题栏上。默认 false：标题文字可见，菜单栏在下方；
        // 仅当 SetShowTitleText(false) 隐藏标题后，叠放才有意义。
        void SetMenuBarInTitleBar(bool on) { if (menuBarInTitleBar_ != on) { menuBarInTitleBar_ = on; layoutNeeded_ = true; layoutInvalidated_ = true; if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE); } }
        bool IsMenuBarInTitleBar() const { return menuBarInTitleBar_; }
        // 自定义标题栏是否显示标题文字。默认开：标题栏显示图标和标题，菜单栏位于下方。
        // 关闭后标题隐藏，菜单栏可选择叠在标题栏上（与标题文字互斥，避免重叠）。
        void SetShowTitleText(bool on) { if (showTitleText_ != on) { showTitleText_ = on; layoutNeeded_ = true; layoutInvalidated_ = true; if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE); } }
        bool IsShowTitleText() const { return showTitleText_; }

        void SetStatusBar(std::shared_ptr<UIElement> sb) {
            if (statusBar_ && statusBar_ != sb) statusBar_->SetParent(nullptr);
            statusBar_ = std::move(sb);
            if (statusBar_) {
                statusBar_->SetParent(nullptr);
                statusBar_->AttachWindowRecursive(this);
                themeReapply_ = true;   // 同 SetCustomTitleBar：新装 chrome 要套当前主题
                if (statusBar_->GetLayoutParticipation() == UIElement::LayoutParticipation::Normal)
                    statusBar_->SetLayoutParticipation(UIElement::LayoutParticipation::DrawAfterLayout);
            }
            layoutNeeded_ = true; layoutInvalidated_ = true;
            if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
        }
        std::shared_ptr<UIElement> GetStatusBar() const { return statusBar_; }

        // ---- 主题 ----
        void SetTheme(const Theme& t) { theme_ = t; useAppTheme_ = false; OnThemeChanged(); }
        const Theme& GetTheme() const { return useAppTheme_ ? ThemeManager::AppTheme() : theme_; }
        const Theme& GetEffectiveTheme() const { return GetTheme(); }
        void SetUseAppTheme(bool on = true) { if (useAppTheme_ != on) { useAppTheme_ = on; OnThemeChanged(); } }
        bool IsUsingAppTheme() const { return useAppTheme_; }
        void RefreshTheme() { OnThemeChanged(); }
        void RequestThemeReapply() { themeReapply_ = true; layoutNeeded_ = true; layoutInvalidated_ = true; if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE); }

        // ---- StyleProvider ----
        void SetStyleProvider(std::shared_ptr<const StyleProvider> provider) {
            {
                std::lock_guard<std::mutex> lock(styleProviderMutex_);
                styleProvider_ = std::move(provider);
                ++styleRevision_;
            }
            OnStyleChanged();
        }
        void ClearStyleProvider() { SetStyleProvider(nullptr); }
        std::shared_ptr<const StyleProvider> GetStyleProvider() const {
            std::lock_guard<std::mutex> lock(styleProviderMutex_);
            return styleProvider_;
        }
        void SetUseAppStyleProvider(bool on) {
            if (useAppStyleProvider_.exchange(on, std::memory_order_acq_rel) == on) return;
            {
                std::lock_guard<std::mutex> lock(styleProviderMutex_);
                ++styleRevision_;
            }
            OnStyleChanged();
        }
        bool IsUsingAppStyleProvider() const {
            return useAppStyleProvider_.load(std::memory_order_acquire);
        }
        void RefreshStyle() {
            {
                std::lock_guard<std::mutex> lock(styleProviderMutex_);
                ++styleRevision_;
            }
            OnStyleChanged();
        }

        StyleSnapshot ResolveStyle(
            const UIElement* element, std::wstring_view part,
            StyleState state, const StyleSnapshot& fluentDefaults,
            int itemIndex = -1, int subItemIndex = -1,
            std::wstring_view controlType = {}) const {
            auto providerState = [&]() {
                std::shared_ptr<const StyleProvider> local;
                uint64_t localRevision = 0;
                {
                    std::lock_guard<std::mutex> lock(styleProviderMutex_);
                    local = styleProvider_;
                    localRevision = styleRevision_;
                }
                return std::pair{ std::move(local), localRevision };
            }();
            const auto appProvider = IsUsingAppStyleProvider()
                ? StyleManager::AppProvider() : nullptr;
            const auto* partOverrides =
                element ? element->GetStyleValuesForPart(std::wstring(part)) : nullptr;
            // 默认 Fluent 是绝大多数窗口的热路径：没有 Provider 时只合入
            // 元素级覆盖，不构造查询、不复制 class 列表、不运行规则匹配。
            if (!appProvider && !providerState.first) {
                StyleSnapshot result = fluentDefaults;
                result.name = L"ZufyUI.Fluent";
                result.origins.clear();
                for (const auto& [key, value] : fluentDefaults.values)
                    result.origins[key] = StyleValueOrigin::Default;
                result.revision = StyleManager::Revision() ^
                    (providerState.second * 0x9E3779B97F4A7C15ull);
                if (element) {
                    for (const auto& [key, value] : element->GetStyleValues())
                        result.Set(key, value, StyleValueOrigin::Element);
                    if (partOverrides) {
                        for (const auto& [key, value] : *partOverrides)
                            result.Set(key, value, StyleValueOrigin::Part);
                    }
                }
                return result;
            }

            StyleQuery query;
            query.window = this;
            query.element = element;
            query.controlType = !controlType.empty()
                ? controlType
                : (element ? element->GetStyleControlType() : std::wstring_view(L"Window"));
            query.part = part;
            if (element) {
                const auto& source = element->GetStyleClasses();
                query.classes.reserve(source.size());
                for (const auto& cls : source) query.classes.emplace_back(cls);
            }
            query.state = state;
            query.stateProgress = element ? element->DebugAnimationProgress() : 0.0f;
            query.itemIndex = itemIndex;
            query.subItemIndex = subItemIndex;
            query.dark = GetTheme().isDark;
            query.backdrop = backdrop_;
            query.dpi = static_cast<float>(dpi_);

            StyleCacheKey cacheKey;
            cacheKey.elementId = element ? element->GetStyleIdentity() : 0;
            cacheKey.appRevision = StyleManager::Revision();
            cacheKey.windowRevision = providerState.second;
            cacheKey.elementRevision = element ? element->GetStyleRevision() : 0;
            cacheKey.epoch = styleEpoch_.load(std::memory_order_acquire);
            cacheKey.defaultsHash = HashStyleSnapshot(fluentDefaults);
            cacheKey.controlType.assign(query.controlType);
            cacheKey.part.assign(part);
            cacheKey.state = static_cast<uint32_t>(state);
            cacheKey.itemIndex = itemIndex;
            cacheKey.subItemIndex = subItemIndex;
            cacheKey.dark = query.dark;
            {
                std::lock_guard<std::mutex> lock(styleCacheMutex_);
                auto cached = styleCache_.find(cacheKey);
                if (cached != styleCache_.end()) return cached->second;
            }

            StyleSnapshot result = BuiltinFluentStyleProvider()->ResolveBase(query, fluentDefaults);
            result.name = L"ZufyUI.Fluent";
            result.revision = StyleManager::Revision() ^
                (providerState.second * 0x9E3779B97F4A7C15ull);
            result.origins.clear();
            for (const auto& [key, value] : result.values)
                result.origins[key] = StyleValueOrigin::Default;

            const auto applyProvider = [&](const std::shared_ptr<const StyleProvider>& provider) {
                if (!provider) return;
                query.parent = &result;
                StyleSnapshot resources = provider->ResolveResources(query);
                result.Merge(resources, StyleValueOrigin::Provider);
                query.parent = &result;
                StyleSnapshot stateValues = provider->ResolveState(query);
                result.Merge(stateValues, StyleValueOrigin::Provider);
            };

            applyProvider(appProvider);
            applyProvider(providerState.first);

            if (element) {
                for (const auto& [key, value] : element->GetStyleValues())
                    result.Set(key, value, StyleValueOrigin::Element);
                if (partOverrides) {
                    for (const auto& [key, value] : *partOverrides)
                        result.Set(key, value, StyleValueOrigin::Part);
                }
            }
            {
                std::lock_guard<std::mutex> lock(styleCacheMutex_);
                if (styleCache_.size() >= 512) styleCache_.clear();
                styleCache_[std::move(cacheKey)] = result;
            }
            return result;
        }

        std::shared_ptr<const ControlTemplate> ResolveTemplate(
            const UIElement* element, std::wstring_view region,
            StyleState state,
            std::shared_ptr<const ControlTemplate> fluentDefault = nullptr,
            int itemIndex = -1, int subItemIndex = -1,
            std::wstring_view controlType = {}) const {
            std::shared_ptr<const StyleProvider> local = GetStyleProvider();
            auto app = IsUsingAppStyleProvider() ? StyleManager::AppProvider() : nullptr;
            if (!local && !app) return fluentDefault;

            TemplateQuery query;
            query.window = this;
            query.element = element;
            query.controlType = !controlType.empty()
                ? controlType
                : (element ? element->GetStyleControlType() : std::wstring_view(L"Window"));
            query.region = region;
            if (element) {
                const auto& source = element->GetStyleClasses();
                query.classes.reserve(source.size());
                for (const auto& cls : source) query.classes.emplace_back(cls);
            }
            query.state = state;
            query.itemIndex = itemIndex;
            query.subItemIndex = subItemIndex;

            auto result = std::move(fluentDefault);
            if (app) {
                if (auto candidate = app->ResolveTemplate(query)) result = std::move(candidate);
            }
            if (local) {
                if (auto candidate = local->ResolveTemplate(query)) result = std::move(candidate);
            }
            return result;
        }

        // 窗口/背景基色跟随主题（浅色=白、深色=黑），保留原 alpha（None 不透明；Acrylic/Mica 半透）
        void SyncThemeBackdrop() {
            // 只有"应用显式设过底色"才锁定；窗口级主题（SetTheme）也算主题，故不再看 useAppTheme_
            if (backdropUserTinted_) return;
            Color b = GetTheme().Get(ThemeRole::Backdrop);
            auto q = [](float v) { int i = (int)(v * 255.0f + 0.5f); return (DWORD)(i < 0 ? 0 : (i > 255 ? 255 : i)); };
            DWORD a = (backdropColor_ >> 24) & 0xFF;
            DWORD nc = (a << 24) | (q(b.r) << 16) | (q(b.g) << 8) | q(b.b);
            if (nc != backdropColor_) { backdropColor_ = nc; ApplyBackdrop(); }
        }
        // 主题变化：失效缓存 + 背景跟随 + 标记“下一帧布局后重套主题” + 重绘
        void OnThemeChanged() {
            styleEpoch_.fetch_add(1, std::memory_order_acq_rel);
            {
                std::lock_guard<std::mutex> lock(styleCacheMutex_);
                styleCache_.clear();
            }
            if (rootElement_) rootElement_->ReleaseDeviceResourcesRecursive();
            if (customTitleBar_) customTitleBar_->ReleaseDeviceResourcesRecursive();
            if (menuBar_) menuBar_->ReleaseDeviceResourcesRecursive();
            if (statusBar_) statusBar_->ReleaseDeviceResourcesRecursive();
            themeReapply_ = true;   // 真正套用放到布局刷新之后（隐藏页/页面切换也能覆盖到）
            SyncThemeBackdrop();
            layoutNeeded_ = true; layoutInvalidated_ = true;
            if (hwnd_) { InvalidateRect(hwnd_, nullptr, FALSE); RedrawWindow(hwnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN); }
        }
        void OnStyleChanged() {
            styleEpoch_.fetch_add(1, std::memory_order_acq_rel);
            {
                std::lock_guard<std::mutex> lock(styleCacheMutex_);
                styleCache_.clear();
            }
            ClearAllCaches();
            if (rootElement_) rootElement_->ReleaseDeviceResourcesRecursive();
            if (customTitleBar_) customTitleBar_->ReleaseDeviceResourcesRecursive();
            if (menuBar_) menuBar_->ReleaseDeviceResourcesRecursive();
            if (statusBar_) statusBar_->ReleaseDeviceResourcesRecursive();
            layoutNeeded_ = true;
            layoutInvalidated_ = true;
            RequestRender();
            if (hwnd_) {
                InvalidateRect(hwnd_, nullptr, FALSE);
                RedrawWindow(hwnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
            }
        }

        // 查询系统标题栏按钮的度量（DWM）。只把“右边距”当可靠锚点，
        // 按钮宽/高/垂直位置作为默认参考（用户可覆盖）。返回 valid=false 表示查询失败。
        struct CaptionMetrics { bool valid = false; float rightMargin = 0.0f; float top = 0.0f; float height = 0.0f; float width = 0.0f; };
        CaptionMetrics QueryCaptionMetrics() const {
            CaptionMetrics m;
            if (!hwnd_ || IsIconic(hwnd_)) return m;
            RECT rc;
            if (FAILED(DwmGetWindowAttribute(hwnd_, DWMWA_CAPTION_BUTTON_BOUNDS, &rc, sizeof(rc)))) return m;
            if (rc.right <= rc.left || rc.bottom <= rc.top) return m;
            RECT wr; GetWindowRect(hwnd_, &wr);
            int winW = wr.right - wr.left;
            int relRight = rc.right, relTop = rc.top;
            if (rc.left > winW) { relRight = rc.right - wr.left; relTop = rc.top - wr.top; }  // 屏幕坐标 → 窗口坐标
            float s = 96.0f / dpi_;
            m.valid = true;
            m.rightMargin = (winW - relRight) * s;
            m.top = relTop * s;
            m.height = (rc.bottom - rc.top) * s;
            m.width = (rc.right - rc.left) * s;
            return m;
        }

        // 隐藏/显示自定义标题栏（保留自定义边框；隐藏后根布局占满整窗）
        void SetTitleBarVisible(bool on) {
            titleBarVisible_ = on;
            if (customTitleBar_) customTitleBar_->SetVisible(on);
            if (!on) customTitleBarHeight_ = 0.0f;
            if (hwnd_) {
                layoutNeeded_ = true;
                layoutInvalidated_ = true;
                InvalidateRect(hwnd_, nullptr, TRUE);
            }
        }
        bool IsTitleBarVisible() const { return titleBarVisible_ && customTitleBar_ != nullptr; }

        // 原生标题栏文字 / 图标（装了自定义标题栏时，标题请用 TitleBar::SetTitle）
        void SetTitle(const std::wstring& title) { if (hwnd_) SetWindowTextW(hwnd_, title.c_str()); }
        std::wstring GetTitle() const { wchar_t b[512] = {}; if (hwnd_) GetWindowTextW(hwnd_, b, 512); return b; }
        // Set this window's icon: native window + current custom title bar.
        // Does not touch the window-class icon; use SetAppIcon for app/class-wide icons.
        void SetIcon(HICON bigIcon, HICON smallIcon) {
            if (!hwnd_) return;
            HICON big = bigIcon ? bigIcon : smallIcon;
            HICON smallIconUse = smallIcon ? smallIcon : bigIcon;
            if (big) SendMessageW(hwnd_, WM_SETICON, ICON_BIG, (LPARAM)big);
            if (smallIconUse) SendMessageW(hwnd_, WM_SETICON, ICON_SMALL, (LPARAM)smallIconUse);
            if (customTitleBar_ && big) customTitleBar_->SetWindowIconFromHICON(big);
        }

        // 统一设置应用图标：一次同时设「原生标题栏 / 任务栏 / Alt-Tab」+「自定义标题栏上的图标」
        void SetAppIcon(HICON bigIcon, HICON smallIcon) {
            if (!hwnd_) return;
            HICON big = bigIcon ? bigIcon : smallIcon;
            HICON smallIconUse = smallIcon ? smallIcon : bigIcon;
            SetIcon(big, smallIconUse);
            // Also update the window-class icon so native title bars / taskbar get it too.
            if (big) SetClassLongPtrW(hwnd_, GCLP_HICON, (LONG_PTR)big);
            if (smallIconUse) SetClassLongPtrW(hwnd_, GCLP_HICONSM, (LONG_PTR)smallIconUse);
            // Force a non-client refresh so the system re-lays out taskbar/title buttons.
            SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }

        // 默认应用图标：由 RegisterApp 设置一次，之后创建的窗口自动应用（不再需要每个窗口手动 SetAppIcon）
        inline static HICON s_defaultAppIconBig_ = nullptr;
        inline static HICON s_defaultAppIconSmall_ = nullptr;
        static void SetDefaultAppIcon(HICON bigIcon, HICON smallIcon = nullptr) {
            s_defaultAppIconBig_ = bigIcon;
            s_defaultAppIconSmall_ = smallIcon ? smallIcon : bigIcon;
        }

        // 从当前模块资源加载（smallId <= 0 时用 bigId）
        void SetAppIconFromResource(int bigId, int smallId = 0) {
            HINSTANCE h = GetModuleHandleW(nullptr);
            HICON big = (HICON)LoadImageW(h, MAKEINTRESOURCEW(bigId), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED);
            HICON smallIcon = big;
            if (smallId > 0) smallIcon = (HICON)LoadImageW(h, MAKEINTRESOURCEW(smallId), IMAGE_ICON, 16, 16, LR_SHARED);
            SetAppIcon(big, smallIcon);
        }
        // 直接吃库自带 Image（或任何带 ToHICON() 的图片类型），自动转成系统图标
        template <class TImage>
        void SetAppIcon(std::shared_ptr<TImage> big, std::shared_ptr<TImage> smallIcon = nullptr) {
            if (!big && !smallIcon) return;
            HICON hb = big ? big->ToHICON() : nullptr;
            HICON hs = smallIcon ? smallIcon->ToHICON() : (hb ? CopyIcon(hb) : nullptr);
            SetAppIcon(hb, hs);
        }

        // ---- 任务栏状态（进度 / 覆盖徽章 / 闪烁）----
        enum class TaskbarProgress { None = 0, Indeterminate = 1, Normal = 2, Error = 4, Paused = 8 };
        void SetTaskbarProgress(TaskbarProgress state, ULONGLONG completed = 0, ULONGLONG total = 0) {
            EnsureTaskbarList();
            if (!taskbarList_) return;
            taskbarList_->SetProgressState(hwnd_, (TBPFLAG)(int)state);
            if (total > 0) taskbarList_->SetProgressValue(hwnd_, completed, total);
        }
        void SetTaskbarOverlayIcon(HICON icon, const std::wstring& description = L"") {
            EnsureTaskbarList();
            if (!taskbarList_) return;
            taskbarList_->SetOverlayIcon(hwnd_, icon, description.c_str());
        }
        void ClearTaskbarProgress() {
            EnsureTaskbarList();
            if (taskbarList_) taskbarList_->SetProgressState(hwnd_, TBPF_NOPROGRESS);
        }
        void ClearTaskbarOverlayIcon() {
            EnsureTaskbarList();
            if (taskbarList_) taskbarList_->SetOverlayIcon(hwnd_, nullptr, L"");
        }
        void SetTaskbarProgressValue(ULONGLONG completed, ULONGLONG total) {
            EnsureTaskbarList();
            if (taskbarList_ && total > 0) taskbarList_->SetProgressValue(hwnd_, completed, total);
        }
        // 直接吃库自带 Image（带 ToHICON() 的类型）作为任务栏覆盖徽章
        template <class TImage>
        void SetTaskbarOverlayIcon(std::shared_ptr<TImage> img, const std::wstring& description = L"") {
            if (!img) { ClearTaskbarOverlayIcon(); return; }
            SetTaskbarOverlayIcon(img->ToHICON(), description);
        }

        // ---- 缩略图工具栏（悬停任务栏按钮时出现的按钮）----
        enum class ThumbButtonId : UINT { Play = 0, Pause = 1, Prev = 2, Next = 3, MaxId = 4 };
        ZSignal<ThumbButtonId> ThumbButtonClicked;
        void SetThumbButtons(const std::vector<std::pair<ThumbButtonId, std::wstring>>& buttons,
                             HIMAGELIST imageList = nullptr) {
            EnsureTaskbarList();
            if (!taskbarList_ || !hwnd_) return;
            if (imageList) taskbarList_->ThumbBarSetImageList(hwnd_, imageList);
            std::vector<THUMBBUTTON> tb(buttons.size());
            for (size_t i = 0; i < buttons.size(); ++i) {
                tb[i].dwMask = THB_BITMAP | THB_TOOLTIP | THB_FLAGS;
                tb[i].iId = (UINT)buttons[i].first;
                tb[i].iBitmap = (UINT)i;
                wcsncpy_s(tb[i].szTip, buttons[i].second.c_str(), _TRUNCATE);
                tb[i].dwFlags = THBF_ENABLED;
            }
            taskbarList_->ThumbBarAddButtons(hwnd_, (UINT)tb.size(), tb.data());
        }
        void UpdateThumbButton(ThumbButtonId id, bool enabled) {
            EnsureTaskbarList();
            if (!taskbarList_ || !hwnd_) return;
            THUMBBUTTON tb = {};
            tb.dwMask = THB_FLAGS;
            tb.iId = (UINT)id;
            tb.dwFlags = enabled ? THBF_ENABLED : THBF_DISABLED;
            taskbarList_->ThumbBarUpdateButtons(hwnd_, 1, &tb);
        }
        // 便捷：直接用库自带 Image 生成 HIMAGELIST（Image → HICON → HIMAGELIST），无需用户自己准备 HIMAGELIST
        template <class TImage>
        void SetThumbButtons(const std::vector<std::pair<ThumbButtonId, std::wstring>>& buttons,
                             const std::vector<std::shared_ptr<TImage>>& images) {
            EnsureTaskbarList();
            if (!taskbarList_ || !hwnd_) return;
            int cx = GetSystemMetrics(SM_CXSMICON), cy = GetSystemMetrics(SM_CYSMICON);
            if (cx <= 0) cx = 16;
            if (cy <= 0) cy = 16;
            if (thumbImageList_) { ImageList_Destroy(thumbImageList_); thumbImageList_ = nullptr; }
            HIMAGELIST il = ImageList_Create(cx, cy, ILC_COLOR32 | ILC_MASK, (int)images.size(), 1);
            if (!il) { SetThumbButtons(buttons, (HIMAGELIST)nullptr); return; }
            for (auto& im : images) {
                HICON h = im ? im->ToHICON() : nullptr;
                if (h) { ImageList_ReplaceIcon(il, -1, h); DestroyIcon(h); }
                else {   // 占位空白图，保持索引对齐
                    HBITMAP bmp = CreateBitmap(cx, cy, 1, 32, nullptr);
                    if (bmp) { ImageList_AddMasked(il, bmp, 0); DeleteObject(bmp); }
                }
            }
            thumbImageList_ = il;   // 由本窗口持有，WM_DESTROY 时销毁
            SetThumbButtons(buttons, il);
        }

        // ---- 跳转列表（任务栏按钮右键）----
        // Tasks = 自定义动作（不可钉选）；categories = 自定义分类（可钉选）；另可选带出系统“最近使用”
        struct JumpListItem {
            std::wstring title;        // 显示文字
            std::wstring arguments;    // 传给 target 的参数（点它时以这些参数启动）
            std::wstring target;       // 可空：默认当前进程 exe；也可给文件/网址
            std::wstring iconPath;     // 可空：默认用 target
            int iconIndex = 0;
        };
        // 进程级 AppUserModelID（跳转列表归属；建议在创建窗口前设置一次）
        static void SetProcessAppUserModelID(const std::wstring& id) {
            SetCurrentProcessExplicitAppUserModelID(id.c_str());
        }
        void SetAppUserModelID(const std::wstring& id) { appUserModelId_ = id; }

        void SetJumpList(const std::vector<JumpListItem>& tasks = {},
                         const std::vector<std::pair<std::wstring, std::vector<JumpListItem>>>& categories = {},
                         bool includeRecent = false) {
            ComPtr<ICustomDestinationList> dl;
            if (FAILED(CoCreateInstance(CLSID_DestinationList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dl)))) return;
            if (!appUserModelId_.empty()) dl->SetAppID(appUserModelId_.c_str());
            UINT maxSlots = 0;
            ComPtr<IObjectArray> removed;
            if (FAILED(dl->BeginList(&maxSlots, IID_PPV_ARGS(&removed)))) return;
            if (includeRecent) dl->AppendKnownCategory(KDC_RECENT);
            if (!tasks.empty()) {
                ComPtr<IObjectCollection> tc;
                if (SUCCEEDED(CoCreateInstance(CLSID_EnumerableObjectCollection, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&tc)))) {
                    for (auto& it : tasks) { auto l = MakeJumpLink(it); if (l) tc->AddObject(l.Get()); }
                    ComPtr<IObjectArray> arr;
                    if (SUCCEEDED(tc.As(&arr))) dl->AddUserTasks(arr.Get());
                }
            }
            for (auto& cat : categories) {
                ComPtr<IObjectCollection> cc;
                if (FAILED(CoCreateInstance(CLSID_EnumerableObjectCollection, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&cc)))) continue;
                for (auto& it : cat.second) { auto l = MakeJumpLink(it); if (l) cc->AddObject(l.Get()); }
                ComPtr<IObjectArray> arr;
                if (SUCCEEDED(cc.As(&arr))) dl->AppendCategory(cat.first.c_str(), arr.Get());
            }
            dl->CommitList();
        }

        // 是否允许拖动边框调整大小
        void SetResizable(bool on) {
            resizable_ = on;
            if (hwnd_) {
                SetWindowStyleFlag(WS_THICKFRAME, on);
                SetWindowStyleFlag(WS_MAXIMIZEBOX, on);   // 不可缩放时同时禁用最大化
                layoutNeeded_ = true;
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
        }
        bool IsResizable() const { return resizable_; }

        // Keep UI animations running while the user drags or resizes the window.
        // Default true preserves the historical behavior (animations pause during size/move).
        void SetSuspendAnimationsWhileResizing(bool on) { suspendAnimationsWhileResizing_ = on; }
        bool GetSuspendAnimationsWhileResizing() const { return suspendAnimationsWhileResizing_; }

        // 圆角偏好（内部只调一次 DwmSetWindowAttribute；不支持的系统会被忽略）
        // 圆角不再作为公开可选 API：Win10 上设置圆角会破坏 DWM 边框/阴影，
        // Win11 Snap 下也可能出现 frame 状态问题。库内部只在 Win11 使用系统默认圆角，
        // 需要自定义圆角的用户请自行调用 Win32 DWM API，并自行承担风险。

        // 窗口动作（供自定义标题栏的按钮调用）
        void Minimize() { if (hwnd_) ShowWindow(hwnd_, SW_MINIMIZE); }
        void Maximize() { if (hwnd_ && !fullscreen_ && moveBounds_ != MoveBounds::OwnerClient) ShowWindow(hwnd_, SW_MAXIMIZE); }
        void Restore() { if (hwnd_) { if (fullscreen_) { if (IsIconic(hwnd_)) ShowWindow(hwnd_, SW_RESTORE); } else ShowWindow(hwnd_, SW_RESTORE); } }
        void MaximizeRestore() { if (hwnd_) { if (IsZoomed(hwnd_)) Restore(); else Maximize(); } }
        bool IsMaximizedWindow() const { return hwnd_ && IsZoomed(hwnd_) != FALSE; }
        // 发起系统级拖动：拖动 / Aero Snap / 双击最大化全部交给系统
        void BeginSystemDrag() { if (hwnd_ && movable_) { ReleaseMouseCapture(); SendMessageW(hwnd_, WM_NCLBUTTONDOWN, HTCAPTION, 0); } }

        // ---- 闪烁提示 ----
        // 注意：FLASHW_CAPTION 对“自定义标题栏”无效；要任务栏也闪必须用 FLASHW_ALL。
        // FLASHW_TIMERNOFG 会忽略 uCount（一直闪到前台），默认不用它。
        void Flash(int times = 5, bool alsoTaskbar = true) {
            if (!hwnd_) return;
            FLASHWINFO fi = {};
            fi.cbSize = sizeof(fi);
            fi.hwnd = hwnd_;
            fi.dwFlags = alsoTaskbar ? FLASHW_ALL : FLASHW_CAPTION;
            fi.uCount = (times > 0) ? (UINT)times : 1;
            fi.dwTimeout = 0;
            FlashWindowEx(&fi);
        }
        void FlashUntilForeground() {   // 一直闪到窗口被激活
            if (!hwnd_) return;
            FLASHWINFO fi = {};
            fi.cbSize = sizeof(fi);
            fi.hwnd = hwnd_;
            fi.dwFlags = FLASHW_ALL | FLASHW_TIMERNOFG;
            fi.uCount = 0;
            fi.dwTimeout = 0;
            FlashWindowEx(&fi);
        }
        void StopFlash() {
            if (!hwnd_) return;
            FLASHWINFO fi = {}; fi.cbSize = sizeof(fi); fi.hwnd = hwnd_; fi.dwFlags = FLASHW_STOP;
            FlashWindowEx(&fi);
        }

        // ---- 显示/激活：按需要的强度分四种 ----
        enum class ActivateMode {
            Raise,        // 1：提升 Z 序，强制到最前（临时置顶，比普通 topmost 更前）
            Activate,     // 2：只激活（SetActiveWindow）
            Foreground,   // 3：SetForegroundWindow
            All           // 4：2 → 3 → 1 依次执行
        };
        void RaiseTopmost() {
            if (!hwnd_) return;
            // 先置顶（排到所有非置顶窗口之前），再取消置顶（保持最前但不 always-on-top）
            SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            SetWindowPos(hwnd_, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
        void ShowActivate(ActivateMode mode = ActivateMode::All) {
            if (!hwnd_) return;
            if (IsIconic(hwnd_)) ShowWindow(hwnd_, SW_RESTORE);
            else Show();
            bool doActivate = (mode == ActivateMode::Activate || mode == ActivateMode::All);
            bool doForeground = (mode == ActivateMode::Foreground || mode == ActivateMode::All);
            bool doRaise = (mode == ActivateMode::Raise || mode == ActivateMode::All);

            if (doForeground) {
                HWND fg = GetForegroundWindow();
                DWORD fgThread = fg ? GetWindowThreadProcessId(fg, nullptr) : 0;
                DWORD myThread = GetCurrentThreadId();
                bool attached = false;
                if (fgThread && fgThread != myThread)
                    attached = AttachThreadInput(fgThread, myThread, TRUE) != FALSE;
                if (doActivate) SetActiveWindow(hwnd_);
                SetForegroundWindow(hwnd_);
                BringWindowToTop(hwnd_);
                if (attached) AttachThreadInput(fgThread, myThread, FALSE);
            }
            else if (doActivate) {
                SetActiveWindow(hwnd_);
            }
            if (doRaise) RaiseTopmost();
        }

        // ---- 便捷：窗口样式 / 扩展样式（如 WS_EX_TOOLWINDOW、WS_MINIMIZEBOX 等）----
        DWORD GetStyle() const { return hwnd_ ? (DWORD)GetWindowLongPtr(hwnd_, GWL_STYLE) : 0; }
        DWORD GetExStyle() const { return hwnd_ ? (DWORD)GetWindowLongPtr(hwnd_, GWL_EXSTYLE) : 0; }
        void SetWindowStyleFlag(DWORD flag, bool on) {
            if (!hwnd_) return;
            LONG_PTR s = GetWindowLongPtr(hwnd_, GWL_STYLE);
            s = on ? (s | (LONG_PTR)flag) : (s & ~(LONG_PTR)flag);
            SetWindowLongPtr(hwnd_, GWL_STYLE, s);
            SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }
        void SetWindowExStyleFlag(DWORD flag, bool on) {
            if (!hwnd_) return;
            LONG_PTR s = GetWindowLongPtr(hwnd_, GWL_EXSTYLE);
            s = on ? (s | (LONG_PTR)flag) : (s & ~(LONG_PTR)flag);
            SetWindowLongPtr(hwnd_, GWL_EXSTYLE, s);
            SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }

        // ---- owned 子窗口“被单独最小化”的处理方案 ----
        enum class OwnedMinimizePolicy {
            None,             // 方案1：不处理（保持现状，会出现小瓷砖等）
            Hide,             // 方案2：拦截最小化 → 隐藏；父窗口还原/激活时恢复显示
            DisableMinimize   // 方案3：禁用最小化按钮(WS_MINIMIZEBOX)，并在消息处理里忽略最小化相关消息
        };
        void SetOwnedMinimizePolicy(OwnedMinimizePolicy p) {
            ownedMinimizePolicy_ = p;
            if (hwnd_) {
                // 方案4 需要把最小化按钮置灰；切换到其它方案时恢复
                SetWindowStyleFlag(WS_MINIMIZEBOX, p != OwnedMinimizePolicy::DisableMinimize);
            }
        }
        OwnedMinimizePolicy GetOwnedMinimizePolicy() const { return ownedMinimizePolicy_; }

        // ---- owned 窗口跟随：父窗口最小化/还原时，无条件隐藏/恢复其所有 owned 窗口 ----
        // 不能依赖系统的“最小化分组”自动行为：那是外壳按“前台窗口组”触发的，
        // 父窗口在后台（焦点不在子窗口）被最小化时不会连带（实测已确认）。
        void HideOwnedWindows() {
            hiddenOwnedIds_.clear();
            if (!core_) return;
            for (Window* w : core_->Windows()) {
                if (!w || w == this || w->GetOwner() != this || !w->hwnd_) continue;
                if (IsWindowVisible(w->hwnd_)) {
                    ShowWindow(w->hwnd_, SW_HIDE);
                    hiddenOwnedIds_.push_back(w->id_);
                }
            }
        }
        void ShowOwnedWindows() {
            if (!core_) { hiddenOwnedIds_.clear(); return; }
            for (int id : hiddenOwnedIds_) {
                if (Window* w = core_->GetWindowById(id)) {
                    if (w->hwnd_) ShowWindow(w->hwnd_, SW_SHOW);
                }
            }
            hiddenOwnedIds_.clear();
        }

        void Run() { core_->Run(); }

        // 以“模态”方式运行本窗口：官方做法 —— 用 EnableWindow(FALSE) 禁用所有者，
        // 把本窗口设为活动窗口，再跑一个嵌套消息循环；结束时恢复所有者。
        // 点击被禁用的所有者时，系统会自行给出提示（蜂鸣/闪烁），不需要任何钩子。
        int RunModal(Window* owner = nullptr) {
            if (!hwnd_) return 0;
            Window* ow = owner ? owner : owner_;
            HWND ownerHwnd = ow ? ow->hwnd_ : nullptr;
            if (!ownerHwnd) ownerHwnd = GetActiveWindow();
            if (ownerHwnd == hwnd_) ownerHwnd = nullptr;   // 不要禁用自己

            // 关键：按钮在 OnMouseUp 槽里打开模态框时，父窗口仍持有 Win32 鼠标捕获，
            // 外层 OnMouseUp 又被模态循环挡住，无法走到末尾的 ReleaseCapture。
            // 若不在这里释放，鼠标会持续路由给父窗口：表现为首次点击穿透，且弹窗
            // 在第一次点击前收不到 hover。注意 ReleaseMouseCapture() 是实例方法，
            // 必须对真正持有捕获的 owner 调用，不能对刚创建的弹窗调用。
            if (ow && GetCapture() == ow->hwnd_) {
                ow->ReleaseMouseCapture();
            }
            else if (GetCapture()) {
                ReleaseCapture();
            }

            // 记录原使能状态：支持模态嵌套（内层不要再“恢复”外层禁用的 owner，否则鼠标会在外层模态期间复活/卡死）
            bool ownerWasEnabled = ownerHwnd && IsWindowEnabled(ownerHwnd) != FALSE;
            if (ownerWasEnabled) EnableWindow(ownerHwnd, FALSE);
            // EnableWindow(FALSE) 会挡住正常 Win32 输入，但不能假设所有输入都经过
            // 正常的焦点/捕获路由（触摸、UIA、自动化或直接投递都可能绕到 WndProc）。
            // owner 在本线程内时再上应用层闸门，确保模态期间底层控件绝不二次触发。
            const bool ownerHadInputBlock = ow && ow->inputBlocked_;
            if (ow) ow->inputBlocked_ = true;

            SetActiveWindow(hwnd_);
            SetForegroundWindow(hwnd_);

            int modalExit = 0;
            MSG msg;
            while (IsWindow(hwnd_) && GetMessage(&msg, nullptr, 0, 0)) {
                if (msg.message == WM_QUIT) { PostQuitMessage((int)msg.wParam); break; }
                // 不用 IsDialogMessage：它会把键盘消息当对话框导航吞掉（不派发），导致弹窗里
                // 英文/数字/Tab 全按不动（只有 IME 的 WM_IME_* 能穿透）。ZufyUI 自己处理 Tab 焦点导航。
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }

            if (ownerHwnd && ownerWasEnabled && IsWindow(ownerHwnd)) {
                EnableWindow(ownerHwnd, TRUE);
                SetForegroundWindow(ownerHwnd);
            }
            if (ow) ow->inputBlocked_ = ownerHadInputBlock;
            return modalExit;
        }

        // 关闭本窗口（其余窗口不受影响；全部关闭后消息循环才会退出）
        void Close() { RequestClose(CloseReason::Programmatic); }

        // ---------- 自定义标题栏 / 窗口外观：实现 ----------
        // Win10 没有 DWMWA_WINDOW_CORNER_PREFERENCE（Win11 22000+ 才有）。
        // Win10 上不要设置该属性，也不要用 SetWindowRgn 自己裁圆角：
        //   - DWM 属性在 Win10 无效，设置它反而可能丢 DWM 边框/阴影；
        //   - SetWindowRgn 的圆角是硬裁剪，会产生明显锯齿，且和系统圆角不一致。
        // ZufyUI 的窗口内容已经按自己的圆角形状绘制，Win10 保留系统直角即可；
        // 圆角裁剪交给 Win11 DWM。
        void ApplyLegacyDwmFrame() {
            if (!hwnd_ || !WantDwmChrome()) return;
            // 自定义边框覆盖了 WM_NCCALCSIZE；Win10 需要保留 1px 的 DWM frame margin，
            // 否则 DWM 会把它当成完全无边框窗口，边框和投影都可能消失。
            // Win11 的 Snap 也有同类现象，所以两边都保留同一个 1px frame margin；
            // 圆角仍由 Win11 DWM 负责，不用 SetWindowRgn。
            if (!customFrame_) {
                MARGINS none = { 0, 0, 0, 0 };
                DwmExtendFrameIntoClientArea(hwnd_, &none);
                return;
            }
            MARGINS m = { 1, 1, 1, 1 };
            DwmExtendFrameIntoClientArea(hwnd_, &m);
        }

        void ApplyWindowCorner() {
            if (!hwnd_ || !WantDwmChrome()) return;
            if (!detail::IsWindows11OrGreater()) {
                ApplyLegacyDwmFrame();
                return;
            }
            // 注意：对逐像素透明(NRB+DComp)窗口，DWMWCP_DEFAULT / ROUNDSMALL / DONOTROUND 可能让
            // DWM 丢掉圆角阴影（实测只有显式 ROUND 稳定）。这里统一用 ROUND，并在设置后强制重算
            // 非客户区，确保边框/阴影/圆角不被丢。
            int pref = DWMWCP_ROUND;
            DwmSetWindowAttribute(hwnd_, DWMWA_WINDOW_CORNER_PREFERENCE, &pref, sizeof(pref));
            SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            ApplyLegacyDwmFrame();
        }

        // Snap 改变的是窗口位置/工作区尺寸，不经过 Create/DPI/SetCustomTitleBar；
        // DWM 在 Snap 后可能重新计算 frame，导致自定义边框刚设置的 frame margin 丢失。
        // 这里只重挂 frame 状态，不改变客户区布局，也不碰 Win10 圆角。
        void RefreshWindowFrameState() {
            if (!hwnd_ || !WantDwmChrome()) return;
            if (!detail::IsWindows11OrGreater()) {
                ApplyLegacyDwmFrame();
                return;
            }
            int pref = DWMWCP_ROUND;
            DwmSetWindowAttribute(hwnd_, DWMWA_WINDOW_CORNER_PREFERENCE, &pref, sizeof(pref));
            ApplyLegacyDwmFrame();
        }

        // 系统最大化/还原（双击标题栏、Win+Up、Snap、全屏恢复等）不一定会让标题栏重画。
        // 这里在 WM_SIZE（以及窗口位置变化）里同步一次，并且主动让“最大化/还原”按钮失效重绘。
        void SyncMaximizeState(int sizeType = -1) {
            if (!hwnd_) return;
            // WM_SIZE 的 wParam 是最可靠的“刚进入哪种尺寸状态”提示；位置变化消息没有，
            // 才回退到 IsZoomed。这样最大化/还原切换时不会先画一帧旧字形。
            bool maxed = (sizeType >= 0) ? (sizeType == SIZE_MAXIMIZED) : (IsZoomed(hwnd_) != FALSE);
            if (!maximizeStateInitialized_ || maxed != lastMaximizedState_) {
                maximizeStateInitialized_ = true;
                lastMaximizedState_ = maxed;
                if (customTitleBar_) customTitleBar_->OnWindowMaximizeChanged(maxed);
            }
        }

        void CollectDragRegions() {
            dragRegions_.clear();
            if (customTitleBar_) CollectDragRegionsRec(customTitleBar_.get());
            if (rootElement_) CollectDragRegionsRec(rootElement_.get());
        }
        void CollectDragRegionsRec(UIElement* elem) {
            if (!elem || !elem->IsVisible()) return;
            elem->CollectDragRegions(dragRegions_);
            for (auto* c : elem->GetChildren()) CollectDragRegionsRec(c);
        }
        bool PointInDragRegion(float x, float y) const {
            for (auto& r : dragRegions_) if (r.Contains(x, y)) return true;
            return false;
        }
        // 统一的命中测试：先自定义标题栏，再根布局树（标题栏不参与布局、不在根树下，
        // 必须单独纳入，否则它收不到任何鼠标事件）。
        UIElement* HitTestOverlayElement(UIElement* elem, float x, float y) {
            if (!elem) return nullptr;
            UIElement* hit = elem->HitTestOverlay(x, y);
            for (UIElement* child : elem->GetChildren()) {
                if (UIElement* childHit = HitTestOverlayElement(child, x, y)) hit = childHit;
            }
            return hit;
        }
        UIElement* AcceptHitShape(UIElement* hit, float x, float y) const {
            if (!hit || !hit->IsHitTestVisible()) return nullptr;
            for (UIElement* e = hit; e; e = e->GetParent())
                if (e->HasHitShape()) return e->HitShapeAccepts(x, y) ? e : nullptr;
            return hit;
        }
        UIElement* HitTestElement(float x, float y) {
            if (menuBar_) { if (UIElement* h = AcceptHitShape(menuBar_->HitTest(x, y), x, y)) return h; }
            if (statusBar_) { if (UIElement* h = AcceptHitShape(statusBar_->HitTest(x, y), x, y)) return h; }
            if (customTitleBar_) { if (UIElement* h = AcceptHitShape(customTitleBar_->HitTest(x, y), x, y)) return h; }
            if (!rootElement_) return nullptr;
            if (UIElement* overlay = AcceptHitShape(
                    HitTestOverlayElement(rootElement_.get(), x, y), x, y)) return overlay;
            return AcceptHitShape(rootElement_->HitTest(x, y), x, y);
        }
        // 自定义边框下的非客户区命中测试（缩放边 + 拖动区）
        LRESULT HitTestNonClient(POINT clientPtPx) {
            if (fullscreen_) return HTCLIENT;   // 全屏不暴露缩放边/标题栏热区
            float x = clientPtPx.x * 96.0f / dpi_;
            float y = clientPtPx.y * 96.0f / dpi_;
            RECT rc; GetClientRect(hwnd_, &rc);
            float w = (rc.right - rc.left) * 96.0f / dpi_;
            float h = (rc.bottom - rc.top) * 96.0f / dpi_;
            // 1) 自定义标题栏按钮**优先**：否则顶部 8px 缩放边框会把“最大化按钮所在角落”抢成 HTTOPRIGHT
            //    → Win11 Snap Layouts 不弹。按钮命中报告 HTMIN/HTMAX/HTCLOSE，交给系统做原生行为。
            if (customTitleBar_) {
                int nc = customTitleBar_->NonClientHitTest(x, y);
                if (nc) return nc;
            }
            // 2) 缩放边框（最大化时禁用）
            if (resizable_ && !IsZoomed(hwnd_)) {
                const float b = 8.0f;   // 缩放热区（DIP）
                bool L = x < b, R = x >= w - b, T = y < b, B = y >= h - b;
                if (T && L) return HTTOPLEFT;
                if (T && R) return HTTOPRIGHT;
                if (B && L) return HTBOTTOMLEFT;
                if (B && R) return HTBOTTOMRIGHT;
                if (L) return HTLEFT;
                if (R) return HTRIGHT;
                if (T) return HTTOP;
                if (B) return HTBOTTOM;
            }
            UIElement* hit = HitTestElement(x, y);
            int ht;
            if (hit && hit->IsPointInDragRegion(x, y)) ht = HTCAPTION;
            else if (hit) ht = HTCLIENT;
            else if (PointInDragRegion(x, y)) ht = HTCAPTION;
            else ht = HTCLIENT;
            return ht;
        }
        // 收集“不参与布局”的元素（按绘制时机分类），递归整棵子树
        void CollectNonParticipating(UIElement* elem, UIElement::LayoutParticipation phase, std::vector<UIElement*>& out) {
            if (!elem || !elem->IsVisible()) return;
            if (elem->GetLayoutParticipation() == phase) out.push_back(elem);
            for (auto* c : elem->GetChildren()) CollectNonParticipating(c, phase, out);
        }

        // 由 UIElement 直接路由，多窗口互不干扰
        void MarkRepaint(UIElement* elem) {
            if (!elem) return;
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // 与 render 线程的 clear/erase 串行（跨线程竞态）
            pendingRepaint_.insert(elem);
            if (displayClock_.Running() && hwnd_ && IsWindowVisible(hwnd_) && !IsIconic(hwnd_))
                displayClock_.Request();
        }
        // UIElement 析构时反向注销：pendingRepaint_ 里的裸指针不得指向已销毁元素（防将来有人解引用）
        void ForgetPendingRepaint(UIElement* elem) {
            if (!elem) return;
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
            pendingRepaint_.erase(elem);
            lastActiveAnimElements_.erase(elem);   // 否则下一帧会把这个已销毁元素当“刚停止动画”塞回 pendingRepaint_ → 悬垂
            activeAnimScratch_.erase(elem);
        }
        // UIElement 析构时反向注销"窗口侧持有的裸元素指针"：
        //   焦点 / 按下 / 元素级捕获 / 悬停 / tooltip 目标。以前只清 pendingRepaint_，
        //   列表重建（ClearChildren）销毁被聚焦的按钮后，下一次鼠标按下会对已释放对象调 OnBlur() → AV。
        void ForgetElement(UIElement* elem) {
            if (!elem) return;
            ForgetPendingRepaint(elem);
            ForgetAccessibleElement(elem);
            if (focusedElement_ == elem) {
                focusedElement_ = nullptr;
                focusDirty_ = true;
                if (hasComposition_) ResetImeState();
                UpdateIMEAssociation();
            }
            if (pressedElement_ == elem) pressedElement_ = nullptr;
            if (mouseCaptureElement_ == elem) mouseCaptureElement_ = nullptr;
            if (currentHovered_ == elem) currentHovered_ = nullptr;
            if (tooltipTarget_ == elem) { tooltipTarget_ = nullptr; tooltipProgress_ = 0.0f; }
        }
        void MarkLayoutInvalidated() {
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
            layoutInvalidated_ = true;
        }

        // 控件鼠标捕获（按窗口路由）
        void RequestElementCapture(UIElement* elem) { if (elem) mouseCaptureElement_ = elem; }
        void ReleaseElementCapture(UIElement* elem) { if (mouseCaptureElement_ == elem) mouseCaptureElement_ = nullptr; }
        void ReleaseMouseCapture() {
            if (!hwnd_ || GetCapture() != hwnd_) return;
            suppressCaptureCancel_ = true;
            ReleaseCapture();
            suppressCaptureCancel_ = false;
        }

    public:
        // 窗口实例信号：按窗口区分激活/失活/关闭
        ZSignal<> Activated;
        ZSignal<> Deactivated;
        ZSignal<> Opening;
        ZSignal<> Opened;
        ZSignal<CloseReason, bool*> CloseRequested;
        ZSignal<CloseReason> CloseAccepted;
        ZSignal<CloseReason> CloseCancelled;
        ZSignal<> BehaviorChanged;
        ZSignal<DisplayAffinity, bool> DisplayAffinityChanged;
        ZSignal<bool> FullscreenChanged;
        // 请求关闭时触发（点关闭按钮 / Close() / 系统关闭菜单）。槽把 *cancel 置 true 可阻止关闭，
        // 用于“关闭前询问保存”等。
        ZSignal<bool*> Closing;
        ZSignal<> Closed;
        ZSignal<> HoverTick;
        ZSignal<float, float> SizeChanged;   // client size in DIP
        ZSignal<float> DpiChanged;           // 1.0 / 1.25 / 1.5 ... (96 DPI = 1.0)

    private:
        // 移除 kAnimationIdleFramesToStop 相关逻辑，定时器常驻

        static LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
            Window* self = nullptr;
            if (message == WM_NCCREATE) {
                CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
                self = reinterpret_cast<Window*>(cs->lpCreateParams);
                self->hwnd_ = hwnd;
                SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            }
            else {
                self = reinterpret_cast<Window*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
            }
            if (self) {
                // 一个消息处理栈执行期间必须保活 Window：按钮回调可能打开
                // Shell/MessageBox 等嵌套模态循环，并在此期间关闭所属临时窗口。
                // 若最后一个 shared_ptr 在嵌套循环里释放，返回后 OnMouseUp
                // 仍会继续使用 this（此前表现为 HitTestElement 访问已复用的堆）。
                // 持有到本帧 WndProc 返回后再允许析构；HWND 仍按原顺序销毁。
                std::shared_ptr<Window> messageKeepAlive = self->weak_from_this().lock();
                LRESULT r = self->HandleMessage(message, wParam, lParam);
                // 自毁保护：HandleMessage 期间 self 可能已被析构（如菜单在嵌套消息循环里被销毁）。
                // 判据完全不碰 self：窗口已销毁（IsWindow 假），或 GWLP_USERDATA 已不再等于 self
                //（WM_NCDESTROY 会清空；HWND 号被复用时也会指向新对象）——两种情况都不能再访问 self。
                if (IsWindow(hwnd) && GetWindowLongPtr(hwnd, GWLP_USERDATA) == reinterpret_cast<LONG_PTR>(self))
                    self->OnWindowMessageHandled(message, wParam, lParam, r);
                if (message == WM_NCDESTROY) SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
                return r;
            }
            return DefWindowProc(hwnd, message, wParam, lParam);
        }

        void UpdateIMEAssociation() {
            if (!hwnd_) return;
            bool needIME = (focusedElement_ && focusedElement_->IsTextInput());
            if (needIME) {
                ImmAssociateContext(hwnd_, defaultIMC_);
            }
            else {
                ImmAssociateContext(hwnd_, NULL);
            }
        }
        // 焦点离开文本控件时调用：取消当前 IME 组合（“程序输入法状态”复位）+ 清窗口侧组合缓存。
        //   约定：需要输入法的控件在**失去焦点**时，自己清组合态（见 TextBox/TextEdit::OnBlur），
        //   由窗口统一取消 IME 组合，避免残留未上屏串/下划线。
        void ResetImeState() {
            if (hwnd_) {
                HIMC imc = ImmGetContext(hwnd_);
                if (imc) { ImmNotifyIME(imc, NI_COMPOSITIONSTR, CPS_CANCEL, 0); ImmReleaseContext(hwnd_, imc); }
            }
            hasComposition_ = false; compositionText_.clear(); compositionCursorPos_ = 0;
        }

#ifdef ZufyUI_DEBUG
        void PrintActiveAnimations(UIElement* elem, int depth) {
            if (!elem) return;
            if (elem->HasActiveAnimation()) {
                std::wstring indent(depth * 2, L' ');
                const char* typeName = typeid(*elem).name();
                wchar_t wtype[128];
                MultiByteToWideChar(CP_ACP, 0, typeName, -1, wtype, 128);
                wchar_t buf[512];
                swprintf(buf, 512, L"%s%s (0x%p)\n", indent.c_str(), wtype, (void*)elem);
                ZufyUI_DEBUG_LOG_W(buf);
            }
            for (auto* child : elem->GetChildren()) {
                PrintActiveAnimations(child, depth + 1);
            }
        }
#endif

        LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
            // 万能消息钩子：返回 true = 已处理/拦截（不再走默认逻辑）
            {
                LRESULT hookResult = 0;
                if (OnWindowMessage(message, wParam, lParam, &hookResult)) return hookResult;
            }
            // 模态弹窗（子窗口形态）时屏蔽本窗口鼠标/键盘输入
            if (inputBlocked_) {
                switch (message) {
                case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
                case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
                case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
                case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
                case WM_NCMOUSEMOVE: case WM_NCLBUTTONDOWN: case WM_NCLBUTTONUP: case WM_NCLBUTTONDBLCLK:
                case WM_KEYDOWN: case WM_KEYUP: case WM_CHAR:
                    return 0;
                default: break;
                }
            }
            switch (message) {
            case WM_MOUSEACTIVATE:
                // 弹出层(非 DWM chrome 窗口)一律不激活：显式告知系统点击不改焦点，
                // 避免原前台窗口收到伪 WM_KILLFOCUS 而把菜单误关。
                if (!WantDwmChrome()) return MA_NOACTIVATE;
                break;
            case WM_IME_SETCONTEXT:
            {
                if (focusedElement_ && focusedElement_->IsTextInput()) {
                    lParam &= ~ISC_SHOWUICOMPOSITIONWINDOW;
                }
                else {
                    lParam &= ~(ISC_SHOWUICOMPOSITIONWINDOW | ISC_SHOWUICANDIDATEWINDOW);
                }
                LRESULT lResult = DefWindowProc(hwnd_, message, wParam, lParam);
                if (focusedElement_ && focusedElement_->IsTextInput()) {
                    SetImePosition();
                }
                return lResult;
            }
            case WM_IME_STARTCOMPOSITION:
            {
                if (focusedElement_ && focusedElement_->IsTextInput()) {
                    UpdateCompositionText();
                    focusedElement_->SetCompositionText(compositionText_, hasComposition_, compositionCursorPos_);
                    SetImePosition();
                    return 0;
                }
                return DefWindowProc(hwnd_, message, wParam, lParam);
            }
            case WM_IME_COMPOSITION:
            {
                if (focusedElement_ && focusedElement_->IsTextInput()) {
                    if (lParam & GCS_RESULTSTR) {
                        hasComposition_ = false;
                        compositionText_.clear();
                        focusedElement_->SetCompositionText(L"", false);
                    }
                    else if (lParam == 0) {
                        hasComposition_ = false;
                        compositionText_.clear();
                        focusedElement_->SetCompositionText(L"", false);
                    }
                    else {
                        UpdateCompositionText();
                        focusedElement_->SetCompositionText(compositionText_, hasComposition_, compositionCursorPos_);
                    }
                    SetImePosition();
                }
                return DefWindowProc(hwnd_, message, wParam, lParam);
            }
            case WM_IME_ENDCOMPOSITION:
            {
                if (focusedElement_ && focusedElement_->IsTextInput()) {
                    hasComposition_ = false;
                    compositionText_.clear();
                    focusedElement_->SetCompositionText(L"", false);
                }
                return DefWindowProc(hwnd_, message, wParam, lParam);
            }
            case WM_IME_CHAR:
            {
                if (focusedElement_ && focusedElement_->IsTextInput()) {
                    focusedElement_->OnChar(static_cast<wchar_t>(wParam));
                }
                return 0;
            }
            case WM_IME_NOTIFY:
            {
                if (wParam == IMN_OPENCANDIDATE || wParam == IMN_SETCANDIDATEPOS ||
                    wParam == IMN_CHANGECANDIDATE || wParam == IMN_CLOSECANDIDATE) {
                    if (focusedElement_ && focusedElement_->IsTextInput()) {
                        SetImePosition();
                    }
                }
                return DefWindowProc(hwnd_, message, wParam, lParam);
            }
            case WM_IME_REQUEST:
            {
                if (wParam == IMR_QUERYCHARPOSITION && focusedElement_ && focusedElement_->IsTextInput()) {
                    Rect caretRect = focusedElement_->GetImeCandidateRect();
                    float scale = dpi_ / 96.0f;
                    POINT pt;
                    pt.x = static_cast<LONG>(caretRect.x * scale);
                    pt.y = static_cast<LONG>(caretRect.y * scale);
                    ClientToScreen(hwnd_, &pt);

                    IMECHARPOSITION* pCharPos = reinterpret_cast<IMECHARPOSITION*>(lParam);
                    pCharPos->pt = pt;
                    pCharPos->cLineHeight = static_cast<DWORD>(caretRect.height * scale);   // 光标所在「行高」（TextBox=整框高；多行控件=该行高），别用整块控件高度
                    pCharPos->rcDocument = { 0, 0, 0, 0 };
                    return 1;
                }
                return DefWindowProc(hwnd_, message, wParam, lParam);
            }
            case detail::DisplayFrameClock::Message:
                if (!displayClock_.Consume(wParam, lParam)) return 0;
                if (!IsWindowVisible(hwnd_) || IsIconic(hwnd_)) return 0;
                if (HasRenderWork()) {
                    InvalidateRect(hwnd_, nullptr, FALSE);
                    UpdateWindow(hwnd_);
                }
                return 0;
            case WM_PAINT: OnPaint(); return 0;
            case WM_ERASEBKGND: return 1;
            case WM_NCCALCSIZE:
                // 自定义边框：客户区覆盖整个窗口 → 去掉系统标题栏。
                if (customFrame_ && wParam == TRUE) {
                    NCCALCSIZE_PARAMS* p = reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam);
                    // 最大化：客户区 = 工作区（窗口矩形比工作区大一圈，直接用会把内容推出屏幕）。
                    if (IsZoomed(hwnd_)) {
                        HMONITOR mon = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST);
                        MONITORINFO mi = { sizeof(MONITORINFO) };
                        if (GetMonitorInfoW(mon, &mi)) p->rgrc[0] = mi.rcWork;
                        return 0;
                    }
                    // 非最大化：客户区 = 窗口矩形。
                    return 0;
                }
                break;
            case WM_NCHITTEST:
                if (customFrame_) {
                    if (inSizeMove_) return HTCAPTION;   // 拖动/缩放中直接返回，避免每次 NCHITTEST 都整树命中检测（拖动高 CPU 主因）
                    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                    ScreenToClient(hwnd_, &pt);
                    LRESULT hit = HitTestNonClient(pt);
                    return !movable_ && hit == HTCAPTION ? HTCLIENT : hit;
                }
                break;
            case WM_NCMOUSEMOVE:
                if (customFrame_) {
                    if (inSizeMove_) return 0;   // 拖动/缩放中不做 hover 命中（否则每帧整树 HitTest + 触发按钮 hover 动画 → 每帧重绘）
                    // 按钮在非客户区（HTMINBUTTON/HTMAXBUTTON/HTCLOSE），用 NC 移动驱动自定义 hover
                    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                    ScreenToClient(hwnd_, &pt);
                    UpdateHover(PixelToDipX(pt.x), PixelToDipY(pt.y));
                    TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE | TME_NONCLIENT, hwnd_, 0 };
                    TrackMouseEvent(&tme);
                    return 0;
                }
                break;
            case WM_NCMOUSELEAVE:
                if (customFrame_) { OnMouseLeave(); return 0; }
                break;
            case WM_NCLBUTTONDOWN:
                if (customFrame_ && (wParam == HTMINBUTTON || wParam == HTMAXBUTTON || wParam == HTCLOSE)) {
                    if (customTitleBar_) customTitleBar_->SetNonClientButtonPressed((int)wParam, true);
                    return 0;
                }
                break;
            case WM_NCLBUTTONUP:
                if (customFrame_) {
                    if (customTitleBar_) customTitleBar_->SetNonClientButtonPressed((int)wParam, false);
                    if (wParam == HTMINBUTTON) { Minimize(); return 0; }
                    if (wParam == HTMAXBUTTON) { MaximizeRestore(); return 0; }
                    if (wParam == HTCLOSE) { RequestClose(CloseReason::Caption); return 0; }
                }
                break;
            case WM_NCRBUTTONUP:
                if (customFrame_ && wParam == HTCAPTION) { ShowSystemMenu(); return 0; }
                break;
            case WM_NCACTIVATE:
                if (!WantDwmChrome()) return FALSE;   // 弹出层：拒绝激活，避免点击/弹出时触发主窗口伪 WM_KILLFOCUS
                // 自定义边框不要再吞掉 NC 激活/绘制：客户区已经由 WM_NCCALCSIZE 覆盖，
                // 让 DWM 继续处理非客户区状态，否则 Win10 上阴影/边框会被一起抑制。
                break;
            case WM_NCPAINT:
                break;
            case 0x00AE:   // WM_NCUAHDRAWCAPTION
            case 0x00AF:   // WM_NCUAHDRAWFRAME
                break;
            case WM_ENTERSIZEMOVE:
                inSizeMove_ = true;       // 拖动/缩放循环：期间跳过整树命中检测、暂停动画（见 AdvanceFrame）
                uiAnimating_.store(false);
                return 0;
            case WM_EXITSIZEMOVE:
                inSizeMove_ = false;
                SyncMaximizeState();
                RequestRender();
                if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            case WM_SETTEXT:
                // 系统/应用改动窗口标题（SetWindowText/SetTitle）时，同步给自定义标题栏
                if (customTitleBar_) {
                    lastWindowTitle_ = lParam ? std::wstring((const wchar_t*)lParam) : std::wstring();
                    customTitleBar_->SetWindowTitle(lastWindowTitle_);
                }
                break;   // 交给 DefWindowProc 真正设置窗口标题
            case WM_WINDOWPOSCHANGING:
                ConstrainWindowPosition(reinterpret_cast<WINDOWPOS*>(lParam));
                break;
            case WM_WINDOWPOSCHANGED:
                SyncFollowingWindows();
                // SetWindowPos(SWP_SHOWWINDOW/SWP_HIDEWINDOW) 在无激活弹出层上可能
                // 不投递 WM_SHOWWINDOW；这里补同步显示状态与 16ms 窗口定时器。
                // Flyout 的悬停复核、淡入和失焦收尾都依赖该定时器。
                if (lParam) {
                    const auto* pos = reinterpret_cast<const WINDOWPOS*>(lParam);
                    if (pos->flags & (SWP_SHOWWINDOW | SWP_HIDEWINDOW)) {
                        OnPresentationShown(IsWindowVisible(hwnd_) != FALSE);
                        if (!hwnd_) return 0;
                        UpdateTimerState();
                    }
                }
                // 最大化/还原/全屏切换有时先于 WM_SIZE 改变状态；这里补一次，保证按钮字形不滞后。
                SyncMaximizeState();
                // Snap 完成后 DWM 可能在此消息之后重算 frame；再补一次 margin/圆角。
                RefreshWindowFrameState();
                break;
            case WM_MOVE:
                if (displayClock_.Running()) displayClock_.UpdateMonitor(false);
                UpdateWallpaperLayer();   // 手动背景：只挪图层 Offset，不重画 -> 实时跟手
                SyncOverlays();           // 外部浮窗立即跟随窗口移动（不再等 16ms 定时器）
                return 0;
            case WM_SIZE:
                UpdateTimerState();
                OnWindowSize();
                SyncMaximizeState((int)wParam);
                // Snap/普通缩放都会重新计算 DWM frame；重新挂一次，避免阴影/边框在 Snap 后消失。
                RefreshWindowFrameState();
                if (wParam == SIZE_MINIMIZED) {
                    // 方案4：禁用最小化的 owned 子窗口，最小化相关消息一律不处理
                    if (owner_ && ownedMinimizePolicy_ == OwnedMinimizePolicy::DisableMinimize) return 0;
                    Deactivated(); UIZSignals::WindowDeactivated(this);
                    wasMinimized_ = true;
                    HideOwnedWindows();          // 父窗口最小化 → 无条件隐藏 owned 子窗口
                }
                else if (wParam == SIZE_RESTORED || wParam == SIZE_MAXIMIZED) {
                    // 只在“从最小化还原”时恢复 owned 子窗口。
                    // 注意：拖拽改变窗口大小时也会收到 SIZE_RESTORED，若每次都恢复，
                    // 之前被隐藏的 owned 子窗口会莫名其妙又冒出来（之前的 bug）。
                    if (wasMinimized_) {
                        wasMinimized_ = false;
                        ShowOwnedWindows();      // 还原/最大化 → 恢复 owned 子窗口
                    }
                }
                if (IsIconic(hwnd_)) {
                    if (currentHovered_) { currentHovered_->OnMouseLeave(); currentHovered_ = nullptr; }
                    SyncOverlays();               // 最小化时让浮窗自行隐藏
                    return 0;
                }
                SyncOverlays();                   // 尺寸变化 → 浮窗立即跟随
                {
                    RECT rc; GetClientRect(hwnd_, &rc);
                    UINT nw = (UINT)(rc.right - rc.left), nh = (UINT)(rc.bottom - rc.top);
                    if (nw == lastClientW_ && nh == lastClientH_) return 0;   // 尺寸没变，跳过（拖动/SetWindowPos 会空触发 WM_SIZE）
                    lastClientW_ = nw; lastClientH_ = nh;
                    clientWidthDip_ = (rc.right - rc.left) * 96.0f / dpi_;
                    clientHeightDip_ = (rc.bottom - rc.top) * 96.0f / dpi_;
                    SizeChanged.Fire(clientWidthDip_, clientHeightDip_);
                    HRESULT resizeHr = S_OK;
                    if (swapChain_) resizeHr = ResizeSwapChain(nw, nh);
                    layoutNeeded_ = true;
                    layoutInvalidated_ = true;
                    InvalidateRect(hwnd_, nullptr, FALSE);
                    // 窗口放大时 DWM 先拉伸旧内容；若只排队 WM_PAINT，布局已按新尺寸而画面还是空后缓冲，
                    // 会短暂出现“布局跟上了、画面透明”。这里同步出一帧，尺寸和画面在同一轮更新。
                    if (swapChain_ && SUCCEEDED(resizeHr)) UpdateWindow(hwnd_);
                }
                return 0;
            case WM_ACTIVATE:
                UpdateTimerState();
                SyncMaximizeState();
                if (LOWORD(wParam) == WA_INACTIVE) {
                    Deactivated(); UIZSignals::WindowDeactivated(this);
                }
                else {
                    Activated();
                    UIZSignals::WindowActivated(this);
                    ShowOwnedWindows();   // 本窗口重新获得焦点/置顶 → 恢复被隐藏的 owned 子窗口
                    // 激活时（窗口已就绪）再应用一次背景，确保 Mica/Acrylic 稳定生效
                    if (backdrop_ != Backdrop::None) ApplyBackdrop();
                }
                return 0;
            case WM_COMMAND:
                if (HIWORD(wParam) == THBN_CLICKED) {   // 缩略图工具栏按钮
                    ThumbButtonClicked((ThumbButtonId)LOWORD(wParam));
                    return 0;
                }
                break;
            case WM_SETTINGCHANGE:
                ThemeManager::InvalidateSystemTheme();                 // 个性化设置变更（含 ImmersiveColorSet）
                if (ThemeManager::IsFollowingSystem()) ThemeManager::ApplyResolved();
                break;
            case WM_THEMECHANGED:
            case WM_DWMCOLORIZATIONCOLORCHANGED:                       // 强调色（DWM 取色）变化
            case WM_SYSCOLORCHANGE:                                    // 系统颜色变化
                ThemeManager::InvalidateSystemTheme();
                if (ThemeManager::IsFollowingSystem()) ThemeManager::ApplyResolved();
                break;
            case WM_DPICHANGED: {
                UpdateTimerState();
                dpi_ = HIWORD(wParam); if (dpi_ == 0) dpi_ = 96;                // DPI 变了必须整条渲染链重建：D2D 上下文 + DComp 目标/visual 树 + 交换链。
                SetGlobalDpiScale(dpi_ / 96.0f);
                {
                    RECT rc; GetClientRect(hwnd_, &rc);
                    const float nw = (rc.right - rc.left) * 96.0f / dpi_;
                    const float nh = (rc.bottom - rc.top) * 96.0f / dpi_;
                    const bool sizeChanged = nw != clientWidthDip_ || nh != clientHeightDip_;
                    clientWidthDip_ = nw;
                    clientHeightDip_ = nh;
                    DpiChanged.Fire(dpi_ / 96.0f);
                    if (sizeChanged) SizeChanged.Fire(clientWidthDip_, clientHeightDip_);
                }
                // 只重建 renderTarget_ 的话，swapChain_/contentVisual_ 等仍是 nullptr，
                // OnPaint 会在 EnsureSwapBackBuffer() 直接失败 → 一帧都不画，客户区变全透明
                //（命中测试/DWM 边框与渲染链无关，所以看起来"窗口还活着"）。
                DiscardDeviceResources();
                if (FAILED(CreateDeviceResources()) || FAILED(CreateCompositionBackend())) {
                    RenderingError.Fire(E_FAIL);
                    detail::RecordError(L"RenderingError", L"CreateDeviceResources/CompositionBackend failed");
                    return 0;
                }
                DestroyWallpaperLayer();   // 手动背景图层也挂在被继承重建的资源上
                ApplyBackdrop();           // 亚克力/云母效果链要重新挂到新的 visual
                ApplyWindowCorner();
                ClearAllCaches();
                pendingRepaint_.clear();
                if (rootElement_) CollectVisibleCachedElements(rootElement_.get(), pendingRepaint_);
                layoutNeeded_ = true;
                layoutInvalidated_ = true;
                InvalidateRect(hwnd_, nullptr, FALSE);
                if (fullscreen_) FitFullscreenToMonitor();
                SyncOverlays();           // DPI 变化 → 浮窗按新 DPI 重新定位
                return 0;
            }
            case WM_DISPLAYCHANGE:
                if (displayClock_.Running()) displayClock_.UpdateMonitor(true);
                if (fullscreen_) FitFullscreenToMonitor();
                InvalidateRect(hwnd_, nullptr, FALSE); UpdateTimerState(); return 0;
#if ZUFYUI_VBLANK_CLOCK
            case detail::WM_RENDER_TICK: {   // A1：render 线程驱动的动画推进（替代 WM_PAINT 续帧）
                frameTickPending_.store(false);
                if (IsIconic(hwnd_)) return 0;
                if (uiAnimating_.load()) {
                    { std::lock_guard<std::recursive_mutex> lk(renderLock_); AdvanceFrame(); }
                    RequestRender();
                }
                return 0;
            }
#endif
            case WM_TIMER:
                if (wParam == kPresentationTimer) { TickPresentation(); return 0; }
                if (wParam == kOverlaySyncTimer) { SyncOverlays(); return 0; }   // 浮窗兜底同步（16ms）
                if (OnWindowTimer((int)wParam)) return 0;
                if (frameworkTimers_.count((UINT_PTR)wParam)) { FireFrameworkTimer((UINT_PTR)wParam); return 0; }
                if (wParam == 1) {
#ifdef ZufyUI_DEBUG
                    // ---- 调试输出开始 ----
                    bool hasLayout = layoutInvalidated_;
                    size_t pendingCount = pendingRepaint_.size();
                    bool hasAnim = rootElement_ ? rootElement_->HasActiveAnimation() : false;
                    if (!(hasLayout == 0 && pendingCount == 0 && hasAnim == 0)) {
                        wchar_t buf[256];
                        swprintf(buf, 256, L"[Timer] layout=%d, pending=%zu, anim=%d\n",
                            hasLayout, pendingCount, hasAnim ? 1 : 0);
                        ZufyUI_DEBUG_LOG_W(buf);

                        // 如果动画存在，打印详细元素树
                        if (hasAnim && rootElement_) {
                            ZufyUI_DEBUG_LOG_W(L"--- Active Animation Elements ---\n");
                            PrintActiveAnimations(rootElement_.get(), 0);
                            ZufyUI_DEBUG_LOG_W(L"--- End ---\n");
                        }
                    }
                    // ---- 调试输出结束 ----
#endif
                    UpdateTooltip();
                    if (!IsIconic(hwnd_)) HoverTick.Fire();
                    // 兜底：轮询真实窗口标题，变化就同步给自定义标题栏并重绘
                    // （不依赖 WM_SETTEXT 是否到达——外部 SetWindowText/系统改标题都能覆盖）
                    if (customTitleBar_) {
                        wchar_t tbuf[512] = {};
                        GetWindowTextW(hwnd_, tbuf, 512);
                        if (lastWindowTitle_ != tbuf) {
                            lastWindowTitle_ = tbuf;
                            customTitleBar_->SetWindowTitle(lastWindowTitle_);
                        }
                    }
                    if (displayClock_.Running()) {
                        if (HasRenderWork()) displayClock_.Request(); else displayClock_.Cancel();
                    }
                    if (!displayClock_.Running() && HasRenderWork()) {
                        // 只保留"排队"这一种驱动：真正的动画由 present 驱动（vblank 节拍）。
                        // 这里不要再 RDW_UPDATENOW 同步画 —— 会和 present 驱动叠成"每帧画两遍"，更耗 GPU 还堵消息泵（右键/淡入被拖）。
                        // 同样加让位闸门：本线程若有别的窗口（弹窗/对话框）等着画，先别插本窗的 WM_PAINT。
#if ZUFYUI_VBLANK_CLOCK
                        // A1：动画期间由 render 线程的 vblank tick 驱动续帧。若这里再 InvalidateRect，会与 tick
                        //   形成"每帧两条驱动"（各触发一次 AdvanceFrame+RequestRender → 每 vblank 两帧 → 占用翻倍）。
                        //   故动画期间让位给 tick；非动画期（tooltip / 标题轮询 / 一次性重绘）仍走 WM_PAINT。
                        if (!uiAnimating_.load() && !HasSiblingWindowNeedingPaint())
                            InvalidateRect(hwnd_, nullptr, FALSE);
#else
                        if (!HasSiblingWindowNeedingPaint()) InvalidateRect(hwnd_, nullptr, FALSE);
#endif
                    }
                    // 若无工作，则什么都不做，定时器继续运行
                }
                return 0;
            case WM_MOUSEMOVE:
                OnMouseMove(PixelToDipX(GET_X_LPARAM(lParam)), PixelToDipY(GET_Y_LPARAM(lParam)));
                return 0;
            case WM_MOUSELEAVE: OnMouseLeave(); return 0;
            case WM_LBUTTONDOWN: {
                POINT spt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                ClientToScreen(hwnd_, &spt);
                // 点在已打开的菜单（独立菜单 / 右键菜单 / 子菜单）里 → 交给菜单自己处理，主窗口不插手、也不关菜单
                if (detail::IsPointInActiveMenuPopup(spt)) return 0;
                if (activeMenuRoot_) { CloseActiveMenuWindow(); }
                OnMouseDown(PixelToDipX(GET_X_LPARAM(lParam)), PixelToDipY(GET_Y_LPARAM(lParam)));
                return 0;
            }
            case WM_LBUTTONUP:
                OnMouseUp(PixelToDipX(GET_X_LPARAM(lParam)), PixelToDipY(GET_Y_LPARAM(lParam)));
                return 0;
            case WM_RBUTTONUP:
                if (TriggerFlyout(HitTestElement(
                        PixelToDipX(GET_X_LPARAM(lParam)),
                        PixelToDipY(GET_Y_LPARAM(lParam))), FlyoutTrigger::RightClick))
                    return 0;
                OnContextMenu(PixelToDipX(GET_X_LPARAM(lParam)), PixelToDipY(GET_Y_LPARAM(lParam)));
                return 0;
            case WM_SETFOCUS:
                if (focusedElement_) focusedElement_->OnFocus();
                UpdateIMEAssociation();
                return 0;
            case WM_KILLFOCUS:
                UpdateTimerState();
                detail::CloseAllOpenMenus();
                if (focusedElement_) focusedElement_->OnBlur();
                ResetImeState();                         // 清组合 + 取消 IME 组合
                ImmAssociateContext(hwnd_, NULL);
                return 0;
            case WM_KEYDOWN:
                // 菜单打开时：菜单是"临时顶层交互"，键盘优先级高于窗口
                if (detail::ForwardKeyToActiveMenu((int)wParam)) return 0;
                if (OnWindowKeyDown((int)wParam)) return 0;
                if (wParam == VK_ESCAPE && closeOnEscape_) { RequestClose(CloseReason::Escape); return 0; }
                if (!keyHandlers_.empty()) {
                    auto handlers = keyHandlers_;
                    for (auto& entry : handlers) {
                        if (entry.second && entry.second((int)wParam)) return 0;
                    }
                }
                // 键盘弹出右键菜单：菜单键 / Shift+F10
                if (wParam == VK_APPS || (wParam == VK_F10 && (GetKeyState(VK_SHIFT) & 0x8000))) {
                    UIElement* t = focusedElement_ ? focusedElement_ : currentHovered_;
                    if (t) {
                        Rect r = t->GetArrangedRect();
                        OnContextMenu(r.x + r.width * 0.5f, r.y + r.height * 0.5f);
                        return 0;
                    }
                }
                    if (wParam == VK_TAB) {
                        // 多行编辑器等：Tab 交给控件自己（缩进），不切换焦点
                        if (focusedElement_ && focusedElement_->AcceptsTab() && focusedElement_->IsEffectivelyEnabled()) { focusedElement_->OnKeyDown(wParam, lParam); return 0; }
                        detail::CloseAllOpenMenus(); MoveFocusByTab((GetKeyState(VK_SHIFT) & 0x8000) != 0); return 0;
                    }
                if (focusedElement_ && focusedElement_->IsEffectivelyEnabled()) focusedElement_->OnKeyDown(wParam, lParam);
                return 0;
            case WM_KEYUP: if (focusedElement_) focusedElement_->OnKeyUp(wParam, lParam); return 0;
            case WM_CHAR: if (focusedElement_) focusedElement_->OnChar(static_cast<wchar_t>(wParam)); return 0;
            case WM_MOUSEWHEEL: {
                POINT pt; pt.x = GET_X_LPARAM(lParam); pt.y = GET_Y_LPARAM(lParam);
                ScreenToClient(hwnd_, &pt);
                RECT client{}; GetClientRect(hwnd_, &client);
                const bool inside = PtInRect(&client, pt) != FALSE;
                const float x = PixelToDipX(pt.x), y = PixelToDipY(pt.y);
                const float delta = (float)GET_WHEEL_DELTA_WPARAM(wParam) / (float)WHEEL_DELTA;
                std::lock_guard<std::recursive_mutex> lk(renderLock_);
                mouseInside_ = inside;
                mouseX_ = x; mouseY_ = y;
                OnMouseWheel(x, y, 0.0f, delta);
                if (inside && !mouseCaptureElement_ && !pressedElement_) {
                    UpdateHover(x, y);
                    RefreshPointerCursor();
                }
                return 0;
            }
            case WM_MOUSEHWHEEL: {
                POINT pt; pt.x = GET_X_LPARAM(lParam); pt.y = GET_Y_LPARAM(lParam);
                ScreenToClient(hwnd_, &pt);
                RECT client{}; GetClientRect(hwnd_, &client);
                const bool inside = PtInRect(&client, pt) != FALSE;
                const float x = PixelToDipX(pt.x), y = PixelToDipY(pt.y);
                const float delta = (float)GET_WHEEL_DELTA_WPARAM(wParam) / (float)WHEEL_DELTA;
                std::lock_guard<std::recursive_mutex> lk(renderLock_);
                mouseInside_ = inside;
                mouseX_ = x; mouseY_ = y;
                OnMouseWheel(x, y, delta, 0.0f);
                if (inside && !mouseCaptureElement_ && !pressedElement_) {
                    UpdateHover(x, y);
                    RefreshPointerCursor();
                }
                return 0;
            }
            case WM_GETMINMAXINFO: {
                MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
                if (hasCustomMinSize_) {
                    mmi->ptMinTrackSize.x = MulDiv(customMinWidth_, dpi_, 96);
                    mmi->ptMinTrackSize.y = MulDiv(customMinHeight_, dpi_, 96);
                }
                else {
                    if (rootElement_) {
                        Size minSize = rootElement_->Measure(Size(600.0f, 0.0f));   // 给可用宽度一个下限，避免换行内容测出异常宽的最小尺寸
                        int minWidthPx = MulDiv((int)ceil(minSize.width), dpi_, 96);
                        int minHeightPx = MulDiv((int)ceil(minSize.height), dpi_, 96);
                        if (minWidthPx < 200) minWidthPx = 200;
                        if (minHeightPx < 150) minHeightPx = 150;
                        RECT rect = { 0, 0, minWidthPx, minHeightPx };
                        AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, FALSE, 0);
                        mmi->ptMinTrackSize.x = rect.right - rect.left;
                        mmi->ptMinTrackSize.y = rect.bottom - rect.top;
                    }
                }
                if (!resizable_) {   // 不可缩放：禁止最大化（双击标题栏 / SW_MAXIMIZE 也不生效）
                    RECT rc{}; GetWindowRect(hwnd_, &rc);
                    LONG w = rc.right - rc.left, h = rc.bottom - rc.top;
                    if (w > 0) mmi->ptMaxTrackSize.x = w;
                    if (h > 0) mmi->ptMaxTrackSize.y = h;
                    mmi->ptMaxSize.x = mmi->ptMaxTrackSize.x;
                    mmi->ptMaxSize.y = mmi->ptMaxTrackSize.y;
                }
                // 自定义边框：最大化时用显示器工作区，避免盖住任务栏
                if (customFrame_) {
                    HMONITOR mon = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST);
                    MONITORINFO mi = { sizeof(mi) };
                    if (GetMonitorInfoW(mon, &mi)) {
                        mmi->ptMaxPosition.x = mi.rcWork.left - mi.rcMonitor.left;
                        mmi->ptMaxPosition.y = mi.rcWork.top - mi.rcMonitor.top;
                        mmi->ptMaxSize.x = mi.rcWork.right - mi.rcWork.left;
                        mmi->ptMaxSize.y = mi.rcWork.bottom - mi.rcWork.top;
                        mmi->ptMaxTrackSize.x = mmi->ptMaxSize.x;
                        mmi->ptMaxTrackSize.y = mmi->ptMaxSize.y;
                    }
                }
                return 0;
            }
            case WM_COPYDATA:
                if (detail::DebugEnabled()) return detail::HandleDebugCopyData(hwnd_, wParam, lParam);
                break;
            case WM_GETOBJECT: {
                if (accessibilityEnabled_) {
                    LRESULT lr = detail::HandleGetObject(this, hwnd_, wParam, lParam);
                    if (lr) return lr;
                }
                break;
            }
            case WM_SETCURSOR:
                // Never let a stale client hover override resize/titlebar cursors.
                if (LOWORD(lParam) == HTCLIENT && RefreshPointerCursor()) return TRUE;
                break;
            case WM_SHOWWINDOW:
                OnPresentationShown(wParam != 0);
                UpdateTimerState();
                // 窗口显示后再应用一次背景（创建时 DWM 可能尚未就绪 → Mica/Acrylic 偶尔不生效）
                if (wParam) ApplyBackdrop();
                if (wParam && displayAffinity_ != DisplayAffinity::Allow) ApplyDisplayAffinity();
                return 0;
            case WM_CANCELMODE:
            case WM_CAPTURECHANGED: {
                std::lock_guard<std::recursive_mutex> lk(renderLock_);
                UIElement* pressed = pressedElement_;
                UIElement* captured = mouseCaptureElement_;
                pressedElement_ = nullptr;
                // OLE drag-out temporarily takes capture from the source HWND.
                // That is not a pointer cancellation and must not disturb DoDragDrop.
                if (!oleDragActive_ && !suppressCaptureCancel_) {
                    mouseCaptureElement_ = nullptr;
                    if (pressed) pressed->OnPointerCancel();
                    if (captured && captured != pressed) captured->OnPointerCancel();
                    if (message == WM_CANCELMODE && GetCapture() == hwnd_) ReleaseCapture();
                    RefreshPointerCursor();
                }
                return 0;
            }
            case WM_SYSCOMMAND:
                if (fullscreen_ && ((wParam & 0xFFF0) == SC_MOVE || (wParam & 0xFFF0) == SC_SIZE || (wParam & 0xFFF0) == SC_MAXIMIZE)) return 0;
                if ((wParam & 0xFFF0) == SC_MAXIMIZE && moveBounds_ == MoveBounds::OwnerClient) return 0;
                if ((wParam & 0xFFF0) == SC_MOVE && !movable_) return 0;
                if ((wParam & 0xFFF0) == SC_CLOSE) { RequestClose(CloseReason::System); return 0; }
                // owned 子窗口被“单独最小化”的处理（见 OwnedMinimizePolicy）
                if (owner_ && (wParam & 0xFFF0) == SC_MINIMIZE) {
                    if (ownedMinimizePolicy_ == OwnedMinimizePolicy::Hide) {
                        // 不真正最小化，改为隐藏；登记到父窗口，等其还原/激活时恢复
                        ShowWindow(hwnd_, SW_HIDE);
                        owner_->hiddenOwnedIds_.push_back(id_);
                        return 0;
                    }
                    // DisableMinimize 策略在创建/切换时已去掉 WS_MINIMIZEBOX，系统不会再发该命令
                }
                break;
            case WM_CLOSE: {
                CloseReason reason = (wParam == kCloseRequestTag && lParam >= 0 && lParam <= (LPARAM)CloseReason::Forced)
                    ? static_cast<CloseReason>(lParam) : CloseReason::System;
                HandleCloseRequest(reason);
                return 0;
            }
            case WM_DESTROY:
                StopPresentationTimer();
                presentationState_ = PresentationState::Closed;
                displayClock_.Stop();
                // 回调 Closed 前注销：Closed 槽可能释放最后一个 shared_ptr，
                // 也可能重入全局菜单清理。窗口登记表绝不能暴露半销毁对象。
                if (core_ && id_) {
                    const int id = id_;
                    id_ = 0;
                    core_->UnregisterWindow(id, this);
                }
                if (taskbarList_) {   // 清理任务栏进度/覆盖徽章，避免窗口关闭后残留
                    taskbarList_->SetProgressState(hwnd_, TBPF_NOPROGRESS);
                    taskbarList_->SetOverlayIcon(hwnd_, nullptr, L"");
                }
                if (thumbImageList_) { ImageList_Destroy(thumbImageList_); thumbImageList_ = nullptr; }
                if (timerRunning_) {
                    KillTimer(hwnd_, 1);
                    timerRunning_ = false;
                }
                // 关键：本窗口销毁前，清除其它窗口对它的所有裸引用，
                // 否则地址被复用后会牵连到“不相干”的窗口（最小化/显示错窗口）。
                if (core_) {
                    int myId = id_;
                    for (Window* w : core_->Windows()) {
                        if (!w || w == this) continue;
                        if (w->owner_ == this) w->owner_ = nullptr;
                        auto& ids = w->hiddenOwnedIds_;
                        ids.erase(std::remove(ids.begin(), ids.end(), myId), ids.end());
                    }
                }
                detail::ReleaseAccessibility(this);   // detach providers before clearing window ids
                detail::NotifyUiaWindowDestroyed(hwnd_);   // UIA event map still holds provider refs
                if (rootElement_) rootElement_->AttachWindowRecursive(nullptr);  // 清除整棵树的窗口指针，避免外部持有元素时悬垂
                if (customTitleBar_) customTitleBar_->AttachWindowRecursive(nullptr); if (menuBar_) menuBar_->AttachWindowRecursive(nullptr); if (statusBar_) statusBar_->AttachWindowRecursive(nullptr);  // 标题栏同样清归属
                hwnd_ = nullptr;
                Closed();
                return 0;
            }
            return DefWindowProc(hwnd_, message, wParam, lParam);
        }

        // 沿父链找第一个带 tooltip 的元素（子控件没设时用父控件的，如 Button 里的 Label）
        UIElement* ResolveTooltipOwner() const {
            for (UIElement* e = currentHovered_; e; e = e->GetParent()) {
                if (e->HasRichToolTip()) return nullptr;
                if (e->IsEffectivelyEnabled() && e->IsVisible() && !e->GetToolTip().empty()) return e;
            }
            return nullptr;
        }

        void ClearTooltipTarget() {
            if (tooltipTarget_) MarkRepaint(tooltipTarget_);
            tooltipTarget_ = nullptr;
            tooltipProgress_ = 0.0f;
        }

        void UpdateTooltip() {
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // tooltip 状态跨线程（render 读）
            UIElement* owner = (detail::g_activeMenu || inputBlocked_ ||
                pressedElement_ || mouseCaptureElement_) ? nullptr : ResolveTooltipOwner();
            bool candidate = (owner != nullptr);
            if (!candidate) {
                if (tooltipTarget_ || tooltipProgress_ > 0.0f) ClearTooltipTarget();
                return;
            }
            if (!tooltipTarget_) {
                if (GetTickCount() - hoverStartTick_ >= 500) {
                    tooltipTarget_ = owner;
                    tooltipAnchorPt_ = D2D1::Point2F(mouseX_, mouseY_);
                    tooltipProgress_ = 0.0f;
                }
                return;
            }
            if (tooltipTarget_ != owner) {
                ClearTooltipTarget();
                return;
            }
            if (tooltipProgress_ < 1.0f) {
                tooltipProgress_ += 0.12f;
                if (tooltipProgress_ > 1.0f) tooltipProgress_ = 1.0f;
                MarkRepaint(tooltipTarget_);
            }
        }
        bool HasRenderWork() const {
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // 与 UI 线程的 MarkRepaint 串行
            if (presentRetry_) return true;
            if (layoutInvalidated_ || focusDirty_ || !pendingRepaint_.empty()) return true;
            // 用上次合成收集到的活跃动画集合判断，避免每个 timer tick 都全树递归 HasActiveAnimation()
            if (!activeAnimScratch_.empty()) return true;
            // tooltip 的推进（500ms 延迟、渐显）由每次 timer tick 里的 UpdateTooltip() 完成，
            // 不需要"重绘"来驱动；真正要重绘只在它已经出现/正在渐显时。
            if (tooltipTarget_ || tooltipProgress_ > 0.0f) return true;
            // 注意：不要加"鼠标停在任何带 tooltip 的元素上就恒为 true" —— 会让定时器每 16ms 全窗重绘一次，白烧 CPU。
            return false;
        }

        // 本线程里（除本窗口外）是否还有"可见且有待处理更新区"的窗口（弹窗 / 对话框 / MessageBox）在等着出画。
        // 用 GetUpdateRect(...,FALSE) 只查询不验证（无副作用），用 EnumThreadWindows 只遍历本线程、不误伤其它进程。
        // present 自续循环靠它"让位"：否则本窗口持续合成的 WM_PAINT 会把同线程其它窗口的重绘无限期推迟
        // （表现：窗口在、客户区空白 / 像"没弹出来"；动画一停才画出来）。
        bool HasSiblingWindowNeedingPaint() const {
            struct Ctx { HWND self; bool found; };
            Ctx ctx{ hwnd_, false };
            EnumThreadWindows(GetCurrentThreadId(), [](HWND h, LPARAM lp) -> BOOL {
                Ctx* c = reinterpret_cast<Ctx*>(lp);
                if (h == c->self || !IsWindowVisible(h)) return TRUE;
                if (GetUpdateRect(h, nullptr, FALSE)) { c->found = true; return FALSE; }   // 有未处理的更新区
                return TRUE;
            }, reinterpret_cast<LPARAM>(&ctx));
            return ctx.found;
        }

        void Compose(UIElement* elem, ID2D1RenderTarget* rt) {
            ComposeImpl(elem, rt);
        }
        // 带裁剪剔除的合成：clip 为累计裁剪矩形（DIP 绝对坐标），完全在裁剪外的子树直接跳过
        bool PaintStyleOverrides(UIElement* elem, ID2D1RenderTarget* rt,
                                 StylePaintLayer layer) {
            if (!elem || !rt) return false;
            const StyleState state = elem->GetStyleState();
            StyleQuery query;
            query.window = this;
            query.element = elem;
            query.controlType = elem->GetStyleControlType();
            query.part = L"root";
            for (const auto& cls : elem->GetStyleClasses()) query.classes.emplace_back(cls);
            query.state = state;
            query.stateProgress = elem->DebugAnimationProgress();
            query.dark = GetTheme().isDark;
            query.backdrop = backdrop_;
            query.dpi = static_cast<float>(dpi_);

            StylePaintContext context{
                query, rt, elem->GetArrangedRect(), StyleCorners{}
            };
            bool handled = false;
            if (IsUsingAppStyleProvider()) {
                if (auto provider = StyleManager::AppProvider()) {
                    if (provider->PaintOverride(context, layer)) handled = true;
                }
            }
            if (auto provider = GetStyleProvider()) {
                if (provider->PaintOverride(context, layer)) handled = true;
            }
            if (auto tmpl = ResolveTemplate(elem, L"root", state)) {
                if (tmpl->root.paint && tmpl->root.paint(context)) handled = true;
            }
            return handled;
        }

        void ComposeImpl(UIElement* elem, ID2D1RenderTarget* rt,
                         const D2D1_RECT_F& clip = D2D1::RectF(-FLT_MAX, -FLT_MAX, FLT_MAX, FLT_MAX),
                         bool hasClip = false) {
            if (!elem || !elem->IsVisible()) return;

            if (hasClip) {
                Rect er = elem->GetArrangedRect();
                if (er.x >= clip.right || er.x + er.width <= clip.left ||
                    er.y >= clip.bottom || er.y + er.height <= clip.top)
                    return;   // 完全在裁剪区外，跳过整棵子树
            }

            // 应用裁剪（如果有）
            bool clipPushed = false;
            D2D1_RECT_F effClip = clip;
            bool effHasClip = hasClip;
            if (auto c = elem->GetClipRect()) {
                rt->PushAxisAlignedClip(*c, D2D1_ANTIALIAS_MODE_ALIASED);
                clipPushed = true;
                if (effHasClip) {
                    effClip = D2D1::RectF(max(effClip.left, c->left), max(effClip.top, c->top),
                        min(effClip.right, c->right), min(effClip.bottom, c->bottom));
                }
                else {
                    effClip = *c;
                    effHasClip = true;
                }
            }

            // 判断是否使用缓存
            if (elem->UseCache()) {
                // 确保缓存存在且尺寸匹配
                EnsureCache(elem);

                // 如果待重绘或缓存无效，则绘制到缓存
                // 缓存已在预通道(DrawDirtyCaches)画好 —— 这里只 blit 到主 RT

                // 将缓存位图（ID2D1Bitmap1）绘制到主 RT
                if (elem->cacheBitmap_) {
                    Rect r = elem->GetArrangedRect();
                    float scaleX = (float)dpi_ / 96.0f;   // DPI 一帧内恒定
                    float scaleY = (float)dpi_ / 96.0f;
                    // 目标像素尺寸必须与缓存位图像素数“完全一致”，否则 NEAREST 会把缓存轻微缩放 → 糊。
                    D2D1_SIZE_U bpx = elem->cacheBitmap_->GetPixelSize();
                    float dstX = std::round((r.x - elem->cacheOriginX_) * scaleX) / scaleX;
                    float dstY = std::round((r.y - elem->cacheOriginY_) * scaleY) / scaleY;
                    float dstW = (float)bpx.width / scaleX;
                    float dstH = (float)bpx.height / scaleY;
                    rt->DrawBitmap(
                        elem->cacheBitmap_.Get(),
                        D2D1::RectF(dstX, dstY, dstX + dstW, dstY + dstH),
                        1.0f,
                        D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR
                    );
                }
            }
            else {
                // 无缓存元素，直接绘制
                if (elem->HasShadow() && !elem->DrawsOwnShadow()) DrawShadow(rt, elem);
                const bool backgroundHandled = PaintStyleOverrides(
                    elem, rt, StylePaintLayer::Background);
                if (!backgroundHandled) {
                    const double _d0 = detail::DebugEnabled() ? detail::NowMs() : 0.0;
                    elem->Draw(rt);
                    if (_d0 > 0.0) elem->DebugRecordDrawTime(detail::NowMs() - _d0);
                }
                PaintStyleOverrides(elem, rt, StylePaintLayer::Content);
                // 从待重绘集合中移除
                pendingRepaint_.erase(elem);
            }

            // 递归处理子元素
            for (auto* child : elem->GetChildren()) {
                // 不参与布局的元素由 Window 的 before/after 通道单独绘制，这里必须跳过，
                // 否则若它被用户塞进了 root 树，会被画两次。
                if (!child->ParticipatesInLayout()) continue;
                D2D1::Matrix3x2F childTransform = elem->GetChildRenderTransform(child);
                bool hasTransform = !childTransform.IsIdentity();

                if (hasTransform) {
                    D2D1::Matrix3x2F oldTransform;
                    rt->GetTransform(&oldTransform);
                    rt->SetTransform(oldTransform * childTransform);
                    ComposeImpl(child, rt, effClip, effHasClip);
                    rt->SetTransform(oldTransform);
                }
                else {
                    ComposeImpl(child, rt, effClip, effHasClip);
                }
            }

            PaintStyleOverrides(elem, rt, StylePaintLayer::Overlay);

            if (clipPushed) {
                rt->PopAxisAlignedClip();
            }
        }

        // 高斯 CDF 分层的软阴影：让累积 alpha 逼近 targetA*(1-Φ(d/σ))，接近 DWM 质感
        void DrawSoftShadow(ID2D1RenderTarget* rt, const D2D1_RECT_F& rect, float radius,
                            float ox, float oy, float blur, D2D1_COLOR_F col, int steps, float alphaScale = 1.0f) {
            detail::DrawSoftShadow(rt, rect, radius, ox, oy, blur, col, steps, alphaScale);   // 实现见 detail（控件也复用）
        }

        void DrawShadow(ID2D1RenderTarget* rt, UIElement* elem, int steps = 40) {
            float radius = elem->GetShadowCornerRadius();
            if (radius < 0.0f) radius = 8.0f;
            detail::DrawElementShadow(rt, elem, elem->GetArrangedRect(), radius);
        }

        void DrawFocusAndTooltip(ID2D1RenderTarget* rt) {
            if (showFocusRing_ && focusedElement_ && focusedElement_->IsVisible() && focusedElement_->IsEffectivelyEnabled()) {
                Rect fr = focusedElement_->GetArrangedRect();
                ComPtr<ID2D1SolidColorBrush> fb;
                Color fc = GetTheme().Get(ThemeRole::FocusRing); fc.a = min(fc.a, 0.9f);   // 焦点框色走主题角色（原来硬编码蓝）
                rt->CreateSolidColorBrush(fc.ToD2D(), fb.GetAddressOf());
                float rad = (GetTheme().cornerRadius > 0.0f) ? GetTheme().cornerRadius : 4.0f;   // 圆角跟随主题
                if (fb) rt->DrawRoundedRectangle(D2D1::RoundedRect(fr.ToD2D(), rad, rad), fb.Get(), 2.0f);
            }
            if (tooltipTarget_ && tooltipProgress_ > 0.001f) {
                std::wstring tip = tooltipTarget_->GetToolTip();
                if (!tip.empty())
                    DrawToolTip(rt, tooltipTarget_, tip,
                        tooltipTarget_->GetToolTipDescription(), tooltipAnchorPt_,
                        tooltipProgress_);
            }
        }
        void DrawToolTip(ID2D1RenderTarget* rt, const UIElement* styleTarget,
                         const std::wstring& text,
                         const std::wstring& description,
                         const D2D1_POINT_2F& anchorPt, float alpha) {
            FontSpec tooltipFont = FontManager::Instance().GetGlobalFont();
            tooltipFont.size = clamp(tooltipFont.size, 11.0f, 13.0f);
            auto fmt = FontManager::Instance().GetFormat(tooltipFont);
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            if (!fmt || !factory) return;
            alpha = clamp(alpha, 0.0f, 1.0f);

            const Theme& tooltipTheme = ThemeManager::AppTheme();
            StyleSnapshot tooltipDefaults;
            Color tooltipBackground = tooltipTheme.Get(ThemeRole::Surface);
            tooltipBackground.a *= 0.96f;
            Color tooltipBorder = tooltipTheme.Get(ThemeRole::Border);
            tooltipBorder.a *= 0.55f;
            tooltipDefaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(tooltipBackground);
            tooltipDefaults.values[StyleTokens::BorderColor] = tooltipBorder;
            tooltipDefaults.values[StyleTokens::BorderWidth] = 1.0f;
            tooltipDefaults.values[StyleTokens::CornerRadius] = StyleCorners(8.0f);
            tooltipDefaults.values[StyleTokens::Padding] =
                Thickness(10.0f, 6.0f, 10.0f, 6.0f);
            tooltipDefaults.values[StyleTokens::Font] = tooltipFont;
            tooltipDefaults.values[StyleTokens::TextColor] =
                tooltipTheme.Get(ThemeRole::Text);
            tooltipDefaults.values[StyleTokens::ShadowColor] =
                Color::FromArgb(46, 0, 0, 0);
            tooltipDefaults.values[StyleTokens::ShadowBlur] = 7.0f;
            tooltipDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot tooltipStyle = ResolveElementStyle(
                styleTarget, L"root", StyleState::Hover, tooltipDefaults,
                -1, -1, L"Tooltip");
            const FontSpec effectiveFont = tooltipStyle.GetFont(
                StyleTokens::Font, tooltipFont);
            fmt = FontManager::Instance().GetFormat(effectiveFont);
            if (!fmt) return;
            const Thickness padding = tooltipStyle.GetThickness(
                StyleTokens::Padding, Thickness(10.0f, 6.0f, 10.0f, 6.0f));
            const float padLeft = max(0.0f, padding.left);
            const float padTop = max(0.0f, padding.top);
            const float padRight = max(0.0f, padding.right);
            const float padBottom = max(0.0f, padding.bottom);

            D2D1_SIZE_F sz = rt->GetSize();
            const float margin = 4.0f;
            // 文本布局的宽/高都夹到“当前渲染目标可容纳的范围”，避免文字超出 tooltip 框 / 窗口
            float maxTextWidth = min(320.0f,
                sz.width - margin * 2.0f - padLeft - padRight);
            if (maxTextWidth < 40.0f) maxTextWidth = 40.0f;
            float maxTextHeight = sz.height - margin * 2.0f - padTop - padBottom;
            if (maxTextHeight < 20.0f) maxTextHeight = 20.0f;

            const std::wstring composed = description.empty()
                ? text : (text + L"\n" + description);
            ComPtr<IDWriteTextLayout> layout;
            factory->CreateTextLayout(composed.c_str(), (UINT32)composed.length(), fmt,
                                      maxTextWidth, maxTextHeight, &layout);
            if (layout) {
                // 布局高度先按整窗上限创建用于测量；这里必须用 NEAR。
                // 若用 CENTER，文字会居中到“整窗高度”而非随后计算出的 Tooltip 高度，
                // 最终落到裁剪框之外，表现就是只有白色圆角背景、没有文字。
                layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
                layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                layout->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
                // 放不下就省略号，绝不溢出
                DWRITE_TRIMMING trimming{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                ComPtr<IDWriteInlineObject> ellipsis;
                if (SUCCEEDED(factory->CreateEllipsisTrimmingSign(fmt, &ellipsis))) {
                    layout->SetTrimming(&trimming, ellipsis.Get());
                }
                layout->SetMaxWidth(maxTextWidth);
                layout->SetMaxHeight(maxTextHeight);
            }

            DWRITE_TEXT_METRICS tm{};
            if (layout) layout->GetMetrics(&tm);
            float tw = (tm.width > 0.0f ? tm.width : 20.0f);
            float th = (tm.height > 0.0f ? tm.height : 16.0f);
            if (tw > maxTextWidth) tw = maxTextWidth;      // 度量也可能略超，兜一下
            if (th > maxTextHeight) th = maxTextHeight;
            float w = tw + padLeft + padRight, h = th + padTop + padBottom;

            // 固定在“显示时的鼠标位置”上方，带固定偏移（不跟随鼠标移动）
            float x = anchorPt.x - w / 2.0f;
            float y = anchorPt.y - h - 14.0f;
            if (x < margin) x = margin;
            if (x + w > sz.width - margin) x = sz.width - w - margin;
            if (x < margin) x = margin;
            if (y < margin) y = anchorPt.y + 18.0f;      // 上方空间不足则放到鼠标下方
            if (y + h > sz.height - margin) y = sz.height - h - margin;
            if (y < margin) y = margin;                  // 兜底

            D2D1_RECT_F rr = D2D1::RectF(x, y, x + w, y + h);
            // 柔和阴影（与元素阴影同一套高斯 CDF 分层，ToolTip 每帧绘制用较少层数）
            const StyleCorners tooltipCorners = tooltipStyle.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(6.0f));
            const Color shadow = tooltipStyle.GetColor(
                StyleTokens::ShadowColor, Color::FromArgb(77, 0, 0, 0));
            const float shadowBlur = tooltipStyle.GetFloat(
                StyleTokens::ShadowBlur, 5.0f);
            DrawSoftShadow(rt, rr, tooltipCorners.Maximum(), 0.5f, 2.0f,
                shadowBlur, shadow.ToD2D(), 20, alpha);
            const float tooltipOpacity = clamp(tooltipStyle.GetFloat(
                StyleTokens::Opacity, 0.98f), 0.0f, 1.0f);
            const Rect tooltipBounds(x, y, w, h);
            PaintStyleFill(rt, tooltipBounds, tooltipCorners,
                tooltipStyle.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(tooltipTheme.Get(ThemeRole::Surface))),
                tooltipOpacity * alpha);
            StrokeStyleBorder(rt, tooltipBounds, tooltipCorners,
                tooltipStyle.GetColor(StyleTokens::BorderColor,
                    Color(0, 0, 0, 0)),
                tooltipStyle.GetFloat(StyleTokens::BorderWidth, 0.0f),
                tooltipOpacity * alpha);
            ComPtr<ID2D1SolidColorBrush> fg;
            D2D1_COLOR_F fgc = tooltipStyle.GetColor(
                StyleTokens::TextColor,
                tooltipTheme.Get(ThemeRole::Text)).ToD2D();
            fgc.a *= alpha;
            rt->CreateSolidColorBrush(fgc, fg.GetAddressOf());
            if (layout && fg) {
                // 裁剪到 tooltip 框内 —— 彻底保证文字不会画到外面
                rt->PushAxisAlignedClip(D2D1::RectF(x + padLeft, y + padTop,
                    x + w - padRight, y + h - padBottom),
                                        D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                rt->DrawTextLayout(D2D1::Point2F(x + padLeft, y + padTop),
                    layout.Get(), fg.Get());
                rt->PopAxisAlignedClip();
            }
        }
        static bool IsVisibleInTree(const UIElement* elem) {
            if (!elem || !elem->IsEffectivelyEnabled()) return false;
            for (const UIElement* e = elem; e; e = e->GetParent())
                if (!e->IsVisible()) return false;
            return true;
        }
        void CollectFocusable(UIElement* elem, std::vector<UIElement*>& out) {
            if (!elem || !elem->IsVisible() || !elem->IsEffectivelyEnabled()) return;
            if (elem->IsFocusable() && elem->IsTabStop()) out.push_back(elem);
            elem->RefreshChildren();
            for (auto* c : elem->GetChildren()) CollectFocusable(c, out);
        }
    public:
        bool RefreshPointerCursor() {
            if (!hwnd_ || inputBlocked_ || detail::g_activeMenu) return false;
            POINT pt{}; if (!GetCursorPos(&pt) || WindowFromPoint(pt) != hwnd_) return false;
            if (SendMessageW(hwnd_, WM_NCHITTEST, 0, MAKELPARAM(pt.x, pt.y)) != HTCLIENT) return false;
            ScreenToClient(hwnd_, &pt);
            UIElement* e = mouseCaptureElement_ ? mouseCaptureElement_ : pressedElement_;
            if (!e) e = HitTestElement(PixelToDipX(pt.x), PixelToDipY(pt.y));
            ::SetCursor(e ? e->GetPointerCursorAt(PixelToDipX(pt.x), PixelToDipY(pt.y), e == pressedElement_)
                          : LoadCursor(nullptr, IDC_ARROW));
            return true;
        }
    private:

        void SetFocusElement(UIElement* e, bool showRing = false) {
            if (e && (e->GetWindow() != this || !IsVisibleInTree(e))) e = nullptr;
            showFocusRing_ = showRing;
            if (focusedElement_ == e) { focusDirty_ = true; return; }
            bool leftText = (focusedElement_ && focusedElement_->IsTextInput());
            if (focusedElement_) focusedElement_->OnBlur();
            if (leftText) ResetImeState();   // 离开文本控件：取消 IME 组合（程序侧输入法状态复位）
            if (e && !IsVisibleInTree(e)) e = nullptr;
            focusedElement_ = e;
            if (focusedElement_) { focusedElement_->OnFocus(); focusedElement_->AccessibilityNotifyFocus(); }
            UpdateIMEAssociation();
            RefreshPointerCursor();
            focusDirty_ = true;
        }
        void MoveFocusByTab(bool backward) {
            std::vector<UIElement*> list;
            CollectFocusable(rootElement_.get(), list);
            if (list.empty()) return;
            std::stable_sort(list.begin(), list.end(), [](const UIElement* a, const UIElement* b) {
                if (a->GetFocusScope() != b->GetFocusScope())
                    return a->GetFocusScope() < b->GetFocusScope();
                return a->GetTabIndex() < b->GetTabIndex();
            });
            int cur = -1;
            for (int i = 0; i < (int)list.size(); ++i) if (list[i] == focusedElement_) { cur = i; break; }
            int n = (int)list.size();
            int next;
            if (cur < 0) next = backward ? n - 1 : 0;
            else next = ((cur + (backward ? -1 : 1)) % n + n) % n;
            SetFocusElement(list[next], true);
        }

        // 预通道：把"脏的"元素缓存画进各自的 ID2D1Bitmap1（用独立 cacheContext_ 的 BeginDraw/EndDraw）。
        // **必须在主帧 renderTarget_->BeginDraw() 之前**完成 —— ID2D1Bitmap1 当 target 时不能在主帧内嵌套绘制。
        void DrawDirtyCaches(UIElement* elem) {
            if (!elem || !elem->IsVisible()) return;
            if (elem->UseCache()) {
                EnsureCache(elem);
                if (elem->cacheBitmap_ && cacheContext_ &&
                    (pendingRepaint_.count(elem) || !elem->cacheValid_)) {
                    cacheContext_->SetTarget(elem->cacheBitmap_.Get());
                    cacheContext_->BeginDraw();
                    cacheContext_->Clear(D2D1::ColorF(0, 0, 0, 0));
                    cacheContext_->SetTransform(D2D1::Matrix3x2F::Translation(
                        Snap(elem->cacheOriginX_ - elem->GetArrangedRect().x),
                        Snap(elem->cacheOriginY_ - elem->GetArrangedRect().y)));
                    if (elem->HasShadow() && !elem->DrawsOwnShadow()) DrawShadow(cacheContext_, elem);
                    const bool backgroundHandled = PaintStyleOverrides(
                        elem, cacheContext_, StylePaintLayer::Background);
                    if (!backgroundHandled) {
                        const double _d1 = detail::DebugEnabled() ? detail::NowMs() : 0.0;
                        elem->Draw(cacheContext_);
                        if (_d1 > 0.0) elem->DebugRecordDrawTime(detail::NowMs() - _d1);
                    }
                    PaintStyleOverrides(elem, cacheContext_, StylePaintLayer::Content);
                    cacheContext_->SetTransform(D2D1::Matrix3x2F::Identity());
                    // EndDraw 失败（设备丢失 / 显存不足 / 驱动重置）时**不能**标记缓存有效，
                    //   否则后续帧会直接 blit 一张未完成/损坏的位图；失败就保持 cacheValid_=false 让下帧重试。
                    HRESULT hrCache = cacheContext_->EndDraw();
                    cacheContext_->SetTarget(nullptr);
                    if (SUCCEEDED(hrCache)) {
                        elem->cacheValid_ = true;
                        pendingRepaint_.erase(elem);
                    }
                }
            }
            for (auto* child : elem->GetChildren()) {
                if (!child->ParticipatesInLayout()) continue;   // 不参与布局的由 before/after 通道单独处理
                DrawDirtyCaches(child);
            }
        }

        void EnsureCache(UIElement* elem) {
            Rect r = elem->GetArrangedRect();
            if (r.width <= 0 || r.height <= 0) {
                elem->cacheBitmap_.Reset();
                elem->cacheValid_ = false;
                return;
            }

            float bleed = elem->GetBleed() + elem->GetShadowExtent();
            float w = r.width + bleed * 2;
            float h = r.height + bleed * 2;

            bool needCreate = !elem->cacheBitmap_;
            if (elem->cacheBitmap_) {
                if (elem->cacheSize_.width != w || elem->cacheSize_.height != h) {
                    needCreate = true;
                }
            }

            if (needCreate) {
                elem->cacheBitmap_.Reset();
                if (cacheContext_) {
                    // 元素缓存 = ID2D1Bitmap1(TARGET)（device-scoped）：能被 render 线程的另一个 DC 读。
                    // 尺寸按物理像素（位图以 px 计），DPI 由 bitmap 属性给出。
                    float scale = (float)dpi_ / 96.0f;
                    UINT pw = (UINT)max(1.0f, (float)std::ceil(w * scale));
                    UINT ph = (UINT)max(1.0f, (float)std::ceil(h * scale));
                    D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
                        D2D1_BITMAP_OPTIONS_TARGET,
                        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
                        (FLOAT)dpi_, (FLOAT)dpi_);
                    if (SUCCEEDED(cacheContext_->CreateBitmap(D2D1::SizeU(pw, ph), nullptr, 0, &bp, &elem->cacheBitmap_))) {
                        elem->cacheSize_ = Size(w, h);
                        elem->cacheValid_ = false;
                    }
                }
            }

            elem->cacheOriginX_ = bleed;
            elem->cacheOriginY_ = bleed;
        }

        void ClearAllCaches() {
            std::function<void(UIElement*)> clearRecursive = [&](UIElement* elem) {
                if (!elem) return;
                if (elem->UseCache()) {
                    elem->cacheBitmap_.Reset();
                    elem->cacheValid_ = false;
                }
                for (auto* child : elem->GetChildren()) {
                    clearRecursive(child);
                }
                };
            clearRecursive(rootElement_.get());
            clearRecursive(customTitleBar_.get());
            clearRecursive(menuBar_.get());
            clearRecursive(statusBar_.get());
        }

        void CollectVisibleCachedElements(UIElement* elem, std::unordered_set<UIElement*>& set) {
            if (!elem || !elem->IsVisible()) return;
            if (elem->UseCache()) {
                set.insert(elem);
            }
            for (auto* child : elem->GetChildren()) {
                CollectVisibleCachedElements(child, set);
            }
        }

        // ---- 独立渲染线程（架构 B）----
        // UI 线程标脏：置 atomic + 唤醒 render 线程（去抖：已在请求中不重复唤醒，避免批量标脏 → 唤醒风暴）
        void RequestRender() {
            if (!core_ || !core_->RenderHostActive()) return;
            if (renderRequested_.exchange(true)) return;
            core_->RequestRender(this);
        }
        bool NeedsRenderFrame() const { return HasRenderWork(); }
        // render 线程入口：**只**把 DC 操作段放进锁；节拍(DwmFlush)必须在锁外（否则 UI 会被卡一帧）
        bool RenderOnThread() {
            if (dying_.load()) return false;     // 窗口正在析构：绝不再用它出帧
            if (!hwnd_) return false;
            if (IsIconic(hwnd_)) return false;   // 最小化：不出帧（Present 会 DXGI_STATUS_OCCLUDED / 后备缓冲可能失效）
            // A3：帧率上限 —— 距上一帧不足 1/fps 就在锁外精确补齐间隔（限平均出帧率，降 GPU/CPU）。
            int frl = frameRateLimit_.load(std::memory_order_relaxed);
            if (frl != 0) {
                int lim = (frl > 0) ? frl : s_defaultFrameRateLimit.load(std::memory_order_relaxed);
                if (lim > 0) {
                    double now = detail::NowMs();
                    double interval = 1000.0 / lim;
                    double lp = lastPresentMs_.load(std::memory_order_relaxed);
                    if (lp > 0.0 && now - lp < interval)
                        detail::PreciseSleepMs(interval - (now - lp));
                }
            }
            HRESULT hr = E_FAIL;
            {
                std::lock_guard<std::recursive_mutex> lk(renderLock_);
                if (!renderTarget_) { if (FAILED(CreateDeviceResources())) return false; }   // render 线程自建自己的 DC
                unsigned long long packed = pendingResize_.exchange(0, std::memory_order_acquire);
                if (packed) {
                    UINT nw = (UINT)(packed >> 32), nh = (UINT)(packed & 0xFFFFFFFFull);
                    if (swapChain_ && nw && nh) ResizeSwapChain(nw, nh);
                }
                if (dying_.load()) return false;   // 锁内二次确认：析构可能在等锁期间已开始
                hr = RenderFrame(false);   // 只录/画，不 Present（Present 移出 renderLock_）
            }
            if (SUCCEEDED(hr)) hr = PresentFrame();   // 锁外 Present：只持 gpuLock_，不再让 UI 在 renderLock_ 上等一整帧
            if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) {
                DeviceLost.Fire();
                detail::RecordError(L"DeviceLost", L"device removed/reset");
                if (core_) core_->SetRenderHostPaused(true);                    // 1) 暂停 render 线程
                detail::PostToUIThread([this] { RebuildAfterDeviceLost(); });   // 2) 回 UI 线程重建
            }
            return true;
        }
        // 一帧处理完（render 线程、仍在 live pin 内）后调用：清"已请求"位；若这期间 UI 又标了脏（被去抖挡掉、没入队），
        //   且本帧确实出过画 → 补一次唤醒，消除"丢失唤醒 → 多等一帧到 WM_TIMER"的窗口。
        void EndRenderRequest(bool rendered) {
            renderRequested_.store(false, std::memory_order_release);
            if (rendered && HasRenderWork() && core_) core_->RequestRender(this);
        }

        // device lost 恢复（UI 线程、持 renderLock_）：重建共享设备 + DComp 目标/交换链 + 清缓存；完成后恢复 render 线程。
        void RebuildAfterDeviceLost() {
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
            DiscardDeviceResources();
            if (FAILED(CreateDeviceResources()) || FAILED(CreateCompositionBackend())) {
                RenderingError.Fire(E_FAIL);
                detail::RecordError(L"RenderingError", L"重建后 CreateDeviceResources/CompositionBackend 失败");
                if (core_) core_->SetRenderHostPaused(false);
                return;
            }
            DestroyWallpaperLayer();
            ApplyBackdrop();
            ApplyWindowCorner();
            ClearAllCaches();
            pendingRepaint_.clear();
            if (rootElement_) CollectVisibleCachedElements(rootElement_.get(), pendingRepaint_);
            layoutNeeded_ = true; layoutInvalidated_ = true;
            if (core_) core_->SetRenderHostPaused(false);   // 恢复 render 线程
            RequestRender();
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
        // render 线程出一帧后：若仍需出帧（有动画），重触发 UI 线程 OnPaint（更新动画）→ 再 RequestRender，
        // 使帧节拍由 render 线程的 DwmFlush(vblank) 主导（恢复顺滑）；动画停了就不再触发 → 空闲。
        void ContinueFrame() {
#if ZUFYUI_VBLANK_CLOCK
            // A1：续帧不经 WM_PAINT 队列 —— 直接 PostMessage 让 UI 线程跑 AdvanceFrame。
            //   WM_PAINT 只在队列无更高优先级消息时才合成，会被输入消息推迟（帧开始时刻方差大）；
            //   普通 posted 消息按 FIFO 处理，latency 方差更小 → 消抖动。frameTickPending_ 去抖防积压。
            if (uiAnimating_.load() && !frameTickPending_.exchange(true))
                PostMessage(hwnd_, detail::WM_RENDER_TICK, 0, 0);
#else
            if (uiAnimating_.load()) InvalidateRect(hwnd_, nullptr, FALSE);
#endif
        }

        // 单帧渲染：合成 → 交换链后备缓冲 → Present；返回 EndDraw/Present 的 HRESULT。
        // 由 render 线程调用（见 RenderOnThread）或单线程路径（OnPaint）调用。
        HRESULT RenderFrame(bool present = true) {
            // OLE DoDragDrop 会分发本线程的 WM_PAINT。此时继续在嵌套消息循环里
            // EndDraw 会让部分显卡驱动的资源回收路径触发堆损坏；拖拽影像由系统负责，
            // 源窗口保持上一帧，松开后下一帧统一补绘即可。
            const bool _dbg = detail::DebugEnabled(); const double _t0 = _dbg ? detail::NowMs() : 0.0;
            SetGlobalDpiScale(dpi_ / 96.0f);
            // 预通道：先把脏的元素缓存画好（独立 DC，独立 BeginDraw/EndDraw）——必须在主帧 BeginDraw 之前
            DrawDirtyCaches(rootElement_.get());
            for (auto* e : npBefore_) DrawDirtyCaches(e);
            for (auto* e : npAfter_) DrawDirtyCaches(e);
            HRESULT hr = E_FAIL;
            if (SUCCEEDED(EnsureSwapBackBuffer())) {
                renderTarget_->SetTarget(swapBackBuffer_);
                renderTarget_->SetDpi((FLOAT)dpi_, (FLOAT)dpi_);
                renderTarget_->BeginDraw();
                {
                    // 背景色 = 叠加在“背景（空 / 亚克力 / 云母）之上”的颜色。
                    // RGB = 颜色，A = 透出多少背景（0 = 全透、255 = 完全盖住）。对所有模式统一生效。
                    DWORD bg = backdropColor_;
                    float a = ((bg >> 24) & 0xFF) / 255.0f;
                    float r = ((bg >> 16) & 0xFF) / 255.0f;
                    float g = ((bg >> 8) & 0xFF) / 255.0f;
                    float b = (bg & 0xFF) / 255.0f;
                    renderTarget_->Clear(D2D1::ColorF(r, g, b, a));
                }
                RenderContent(renderTarget_);
                UIZSignals::DrawOverlay(this, renderTarget_);
                DrawFocusAndTooltip(renderTarget_);
                focusDirty_ = false;
                {   // 调试：给"被高亮"的元素画框（颜色可配，跨进程拾取定位用）
                    UIElement* hl = detail::g_debugHighlight.load(std::memory_order_relaxed);
                    if (hl && hl->GetWindow() == this) {
                        unsigned int argb = detail::g_highlightColorArgb.load(std::memory_order_relaxed);
                        D2D1_COLOR_F col = D2D1::ColorF(
                            ((argb >> 16) & 0xFFu) / 255.0f, ((argb >> 8) & 0xFFu) / 255.0f,
                            (argb & 0xFFu) / 255.0f, ((argb >> 24) & 0xFFu) / 255.0f);
                        if (!debugHighlightBrush_) renderTarget_->CreateSolidColorBrush(col, debugHighlightBrush_.GetAddressOf());
                        else debugHighlightBrush_->SetColor(col);
                        if (debugHighlightBrush_) {
                            Rect hr = hl->GetArrangedRect();
                            renderTarget_->DrawRectangle(hr.ToD2D(), debugHighlightBrush_.Get(), 2.0f);
                        }
                    }
                }
                hr = renderTarget_->EndDraw();
                renderTarget_->SetTarget(nullptr);
                // 说明：Present 默认在这里发生（单线程路径 / RenderNowSync 的同步出帧）。
                // render 线程路径传 present=false，把 Present 放到 renderLock_ 之外（PresentFrame），
                // 避免 UI 输入/定时处理在 renderLock_ 上等一整帧 → 托盘/菜单/悬停延迟。
                if (SUCCEEDED(hr) && present) hr = PresentFrame();
            }
            pendingRepaint_.clear();
            if (_dbg) debugStats_.renderMs = detail::NowMs() - _t0;
            return hr;
        }
        // 只做 Present（持 gpuLock_，与建/弃设备串行）。可被 render 线程（锁外）或 UI 线程（RenderNowSync）调用。
        HRESULT PresentFrame() {
            std::lock_guard<std::mutex> g(gpuLock_);
            if (!swapChain_) return S_OK;
            DXGI_PRESENT_PARAMETERS pp{};
            UINT syncInterval = (nonBlockingPresent_ || inSizeMove_) ? 0 : 1;
            HRESULT hr = swapChain_->Present1(syncInterval,
                nonBlockingPresent_ ? DXGI_PRESENT_DO_NOT_WAIT : 0, &pp);
            presentRetry_ = nonBlockingPresent_ && hr == DXGI_ERROR_WAS_STILL_DRAWING;
            if (presentRetry_) return S_FALSE;   // retry latest state via timer/clock; no busy spin
            lastPresentMs_.store(detail::NowMs(), std::memory_order_relaxed);   // A3：帧率上限的时基
            return hr;
        }

        // 递归让容器重建"可见子元素列表"（更新阶段、渲染之前；render 线程的 GetChildren 只读）
        void RefreshChildrenRecursive(UIElement* e) {
            if (!e) return;
            e->RefreshChildren();
            for (auto* c : e->GetChildren()) RefreshChildrenRecursive(c);
        }

        // A1：推进一帧的"UI 侧"工作（布局 + 动画 + 收集活跃动画 + 发布 uiAnimating_）。
        // 调用者必须已持有 renderLock_（已弃用）；WM_PAINT 与 WM_RENDER_TICK 共用。
        void AdvanceFrame() {
            const bool _dbg = detail::DebugEnabled(); const double _t0 = _dbg ? detail::NowMs() : 0.0;
            RECT rc; GetClientRect(hwnd_, &rc);
            float clientWidthDip = (rc.right - rc.left) * 96.0f / dpi_;
            float clientHeightDip = (rc.bottom - rc.top) * 96.0f / dpi_;

            Thickness rootMargin = rootElement_ ? rootElement_->GetMargin() : Thickness();
            float left = rootMargin.left, top = rootMargin.top;
            float availWidth = clientWidthDip - left - rootMargin.right;
            float availHeight = clientHeightDip - top - rootMargin.bottom;

            // 自定义标题栏：不参与布局，放在 (0,0)；根布局整体下移其高度
            const bool customTitleBarVisible = customTitleBar_ && titleBarVisible_ && customTitleBar_->IsVisible();
            if (customTitleBarVisible) {
                Size tbSize = customTitleBar_->Measure(Size(clientWidthDip, FLT_MAX));
                customTitleBarHeight_ = max(0.0f, tbSize.height);
                customTitleBar_->Arrange(Rect(0.0f, 0.0f, clientWidthDip, customTitleBarHeight_));
                top += customTitleBarHeight_;
                availHeight -= customTitleBarHeight_;
                if (availHeight < 0.0f) availHeight = 0.0f;
            }
            else {
                customTitleBarHeight_ = 0.0f;
            }

            // 状态栏（底部）：占满宽度，压缩内容高度
            statusBarHeight_ = 0.0f;
            if (statusBar_) {
                Size s = statusBar_->Measure(Size(clientWidthDip, FLT_MAX));
                statusBarHeight_ = max(0.0f, s.height);
                statusBar_->Arrange(Rect(0.0f, clientHeightDip - statusBarHeight_, clientWidthDip, statusBarHeight_));
                availHeight -= statusBarHeight_;
                if (availHeight < 0.0f) availHeight = 0.0f;
            }
            // 菜单栏：有自定义标题栏且“隐藏标题文字”时叠在标题栏上；否则放客户区顶部、根内容下移
            menuBarHeight_ = 0.0f;
            bool menuOnTitleBar = menuBar_ && customTitleBarVisible && menuBarInTitleBar_ && !showTitleText_;
            if (menuBar_) {
                Size m = menuBar_->Measure(Size(clientWidthDip, FLT_MAX));
                menuBarHeight_ = max(0.0f, m.height);
                if (menuOnTitleBar) {
                    float mh = (customTitleBarHeight_ > 0.0f) ? min(menuBarHeight_, customTitleBarHeight_) : menuBarHeight_;
                    menuBar_->Arrange(Rect(36.0f, max(0.0f, (customTitleBarHeight_ - mh) * 0.5f), max(1.0f, clientWidthDip - 36.0f - 150.0f), mh));   // 让开图标 + 右侧系统按钮
                } else {
                    // The menu bar belongs to window chrome: keep it flush to the client
                    // edges below the title bar, not inset by the content root margin.
                    menuBar_->Arrange(Rect(left, top - rootMargin.top, availWidth, menuBarHeight_));
                    top += menuBarHeight_;
                    availHeight -= menuBarHeight_;
                    if (availHeight < 0.0f) availHeight = 0.0f;
                }
            }
            // 自定义标题栏标题文字：由设置控制（菜单叠在标题栏上时它必须隐藏，二者互斥）
            if (customTitleBar_) customTitleBar_->SetTitleTextVisible(showTitleText_);

            // 1. 帧开始，计算时间差
            auto now = std::chrono::steady_clock::now();
            float deltaTime = std::chrono::duration<float>(now - lastTime_).count();
            lastTime_ = now;
            // 钳制 deltaTime：空闲/最小化/断点恢复后首帧可能得到很大的 dt，
            // 会让线性累加型动画（Button hover、PageHost 切页、CheckBox 等）一帧跳到终点。
            // 上限取 ~2 帧（0.033s），最坏也只表现为一次轻微卡顿。
            if (deltaTime > 0.033f) deltaTime = 0.033f;
            if (deltaTime < 0.0f) deltaTime = 0.0f;

            // 2. 布局检查
            bool layoutWasUpdated = false;
            if (layoutInvalidated_ || layoutNeeded_ || (rootElement_ && rootElement_->NeedsLayout())) {
                layoutWasUpdated = true;
                if (rootElement_) {
                    rootElement_->Measure(Size(availWidth, availHeight));
                    rootElement_->Arrange(Rect(left, top, availWidth, availHeight));
                }
                layoutNeeded_ = false;
                layoutInvalidated_ = false;
                // 先重建 childrenView_：GetChildren() 已纯读化（返回 childrenView_），
                //   若数据视图刚 Clear/改树，childrenView_ 可能仍指向已释放元素 —— 必须在下面的
                //   CollectDragRegions/CollectNonParticipating 全树遍历之前刷新，否则会遍历悬垂指针（崩溃）。
                RefreshChildrenRecursive(rootElement_.get());
                if (customTitleBar_) RefreshChildrenRecursive(customTitleBar_.get());
                if (menuBar_) RefreshChildrenRecursive(menuBar_.get());
                if (statusBar_) RefreshChildrenRecursive(statusBar_.get());
                // 第 2 期：不再 ClearAllCaches()——Arrange 包装器已把真正重排元素的 cacheValid_ 置 false，
                // 未变化的子树缓存保持有效（这正是省内存的关键）。
                CollectDragRegions();   // 拖动区依赖布局：只在重排后重建（原来每帧全树收集）
                npBefore_.clear(); npAfter_.clear();
                if (rootElement_) {
                    CollectNonParticipating(rootElement_.get(), UIElement::LayoutParticipation::DrawBeforeLayout, npBefore_);
                    CollectNonParticipating(rootElement_.get(), UIElement::LayoutParticipation::DrawAfterLayout, npAfter_);
                }
                if (customTitleBar_) {
                    if (customTitleBar_->GetLayoutParticipation() == UIElement::LayoutParticipation::DrawBeforeLayout) npBefore_.push_back(customTitleBar_.get());
                    else npAfter_.push_back(customTitleBar_.get());
                }
                if (menuBar_) npAfter_.push_back(menuBar_.get());
                if (statusBar_) npAfter_.push_back(statusBar_.get());
            }

            // 主题套用（放在布局刷新之后 → 当前可见子树的控件都能覆盖到；页面/标签切换后也会重套）
            if (themeReapply_) {
                themeReapply_ = false;
                SyncThemeBackdrop();   // 启动即深色时也把窗口背景读一次
                const Theme& th = GetTheme();
                if (rootElement_) ThemeManager::ApplyToSubtree(rootElement_.get(), th);
                if (customTitleBar_) ThemeManager::ApplyToSubtree(customTitleBar_.get(), th);
                if (menuBar_) ThemeManager::ApplyToSubtree(menuBar_.get(), th);
                if (statusBar_) ThemeManager::ApplyToSubtree(statusBar_.get(), th);
            }

            // 3. 动画更新
            // 拖动/缩放窗口时暂停动画：Windows 的 modal move/size 循环本身会持续发
            // WM_MOVE/WM_SIZE，虚拟机上 DWM 已经很吃力；再按 vblank 重绘整窗会让拖动明显卡顿。
            // 松开标题栏（WM_EXITSIZEMOVE）后下一帧继续，动画不会跳变。
            const bool updateAnimations = !(inSizeMove_ && suspendAnimationsWhileResizing_);
            if (updateAnimations) {
                if (rootElement_) {
                    rootElement_->UpdateAnimation(deltaTime);
                }
                if (customTitleBar_) {
                    customTitleBar_->UpdateAnimation(deltaTime);
                }
                if (menuBar_) menuBar_->UpdateAnimation(deltaTime);
                if (statusBar_) statusBar_->UpdateAnimation(deltaTime);
            }

            // 3.5 更新阶段重建容器"可见子元素列表"（把池化/rebind 从 render 的 Compose 热路径挪到这里）
            RefreshChildrenRecursive(rootElement_.get());
            if (customTitleBar_) RefreshChildrenRecursive(customTitleBar_.get());

            if (updateAnimations) {
                // 自动收集活跃动画元素（只用于"是否要继续跑帧"的判断）
                std::swap(activeAnimScratch_, lastActiveAnimElements_);   // 交换缓冲代替每帧 hashset 深拷贝；last 保留上一帧活跃集
                activeAnimScratch_.clear();
                CollectActiveAnimations(rootElement_.get(), activeAnimScratch_);
                if (customTitleBar_) CollectActiveAnimations(customTitleBar_.get(), activeAnimScratch_);
                if (menuBar_) CollectActiveAnimations(menuBar_.get(), activeAnimScratch_);
                if (statusBar_) CollectActiveAnimations(statusBar_.get(), activeAnimScratch_);
                if (mouseInside_ && !mouseCaptureElement_ && !pressedElement_ &&
                    (layoutWasUpdated || !activeAnimScratch_.empty())) {
                    UpdateHover(mouseX_, mouseY_);
                }
                // 注意：**不要**把整个 activeAnimScratch_ 塞进 pendingRepaint_。
                // 那样做会让"含了正在动画子元素的祖先容器"每帧都重绘/重建缓存（一个转圈圈能带出十几个祖先），
                // 造成整窗每帧重合成（实测 10% GPU）。真正需要重绘的元素自己在 UpdateAnimation 里调了 RequestRepaint();
                // 靠遮罩/变换动的（如 PageHost 过渡）在每次合成时读变换，本来也不需要进 pendingRepaint_。
                // 上一帧活跃但当前不活跃的元素补一次，确保动画结束状态正确
                for (auto* elem : lastActiveAnimElements_) {
                    if (activeAnimScratch_.find(elem) == activeAnimScratch_.end()) {
                        pendingRepaint_.insert(elem);
                    }
                }
            }
            else {
                // 暂停期间不参与"续帧"判断；否则单线程 present 自驱循环仍会在拖动中每帧重绘。
                activeAnimScratch_.clear();
                lastActiveAnimElements_.clear();
            }
            if (_dbg) {
                auto& s = debugStats_;
                s.advanceMs = detail::NowMs() - _t0;
                s.deltaTimeMs = deltaTime * 1000.0;
                s.pendingRepaint = (int)pendingRepaint_.size();
                s.activeAnims = (int)activeAnimScratch_.size();
                s.elementCount = detail::CountElements(rootElement_.get(), &s.visibleCount);
                s.frame++;
            }
        }

        void OnPaint() {
            PAINTSTRUCT ps;
            BeginPaint(hwnd_, &ps);
            if (IsIconic(hwnd_)) { EndPaint(hwnd_, &ps); return; }
            // 4. 合成绘制 —— 已抽成 RenderFrame()。
            if (!renderTarget_) {
                if (FAILED(CreateDeviceResources())) { EndPaint(hwnd_, &ps); return; }
            }
            AdvanceFrame();
            HRESULT hr = RenderFrame();

            // 实验 2：present 驱动下一帧。Present1(1) 返回时≈刚过一个 vblank，
            // 立刻排队下一帧，让节拍由 vblank 决定（而不是定时器 ~15.6ms vs vblank 16.67ms 的错位）。
            // 注意：只在"确实有动画在跑"时这样做 —— 用 HasRenderWork() 会因"悬停在带 tooltip 的元素"
            // 恒为 true 而变成自持死循环，把 WM_TIMER（UpdateTooltip/标题轮询）饿死。
            if (!nonBlockingPresent_ && SUCCEEDED(hr) && !activeAnimScratch_.empty()) {
                // present 驱动下一帧。前提：Present1(1) 已同步到 vblank，所以"立刻再排一帧"能贴住 vblank ——
                // 这正是它比纯 WM_TIMER 驱动流畅的原因，不能退化成定时器驱动。
                // 但"排下一帧"= 让本窗无效 = 合成一个本窗的 WM_PAINT；而合成消息里 WM_PAINT 是"谁有未处理区域就先给谁"。
                // 若本窗的 WM_PAINT 一直排在同线程其它窗口（MessageBox / 模态 / RunModal）前面，它们会永远拿不到，
                // 表现为窗口在、客户区空白 / 像"没弹出来"，动画停下（切页 / 最小化）后才画出来。
                // 所以：先派发到期的 WM_TIMER 与"其它窗口"的 WM_PAINT；再经"让位闸门"——本线程若有别的窗口等着画，
                // 本轮就不给自己排帧（让位一帧），下一 tick 的 WM_TIMER 会重新进来续上，动画不中断、节拍也保住。
                MSG tmsg;
                int guard = 0;
                while (guard++ < 64 && PeekMessageW(&tmsg, nullptr, WM_TIMER, WM_TIMER, PM_REMOVE)) {
                    TranslateMessage(&tmsg);
                    DispatchMessageW(&tmsg);
                }
                guard = 0;
                while (guard++ < 64 && PeekMessageW(&tmsg, nullptr, WM_PAINT, WM_PAINT, PM_REMOVE)) {
                    if (tmsg.hwnd == hwnd_) {
                        // 本窗的（理论上不该有：BeginPaint 已清空区域）→ 放回队列，别吞掉。
                        PostMessageW(tmsg.hwnd, WM_PAINT, 0, 0);
                        break;
                    }
                    TranslateMessage(&tmsg);
                    DispatchMessageW(&tmsg);
                }
                if (!HasSiblingWindowNeedingPaint()) {
                    InvalidateRect(hwnd_, nullptr, FALSE);
                }
            }

                if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) {
                    DiscardDeviceResources();
                    DeviceLost.Fire();
                    detail::RecordError(L"DeviceLost", L"device removed/reset");
                    if (FAILED(CreateDeviceResources()) || FAILED(CreateCompositionBackend())) {
                        // 库不替应用决定如何善后：只发信号，由应用决定提示/关闭/重建
                        RenderingError.Fire(hr);
                        detail::RecordError(L"RenderingError", L"EndDraw hr=0x" + std::to_wstring((unsigned)hr));
                        EndPaint(hwnd_, &ps);

                        return;
                    }
                    // 设备重建后，清空缓存，但布局不需要重做
                    ClearAllCaches();
                    pendingRepaint_.clear();
                    if (rootElement_) {
                        CollectVisibleCachedElements(rootElement_.get(), pendingRepaint_);
                    }
                }
            else {
                // 本帧所有可见元素都已重新绘制，清空待重绘集合，避免空闲时残留 pending
                pendingRepaint_.clear();
            }

            EndPaint(hwnd_, &ps);

            if (displayClock_.Running()) {
                displayClock_.SetLimit(GetFrameRateLimit());
                if (IsWindowVisible(hwnd_) && !IsIconic(hwnd_) && HasRenderWork()) displayClock_.Request();
                else displayClock_.Cancel();
            }
        }

        // 以下为原有事件处理函数，保留不变
        static bool TriggerFlyout(UIElement* hit, FlyoutTrigger event) {
            for (UIElement* e = hit; e; e = e->GetParent()) {
                if (!e->IsEffectivelyEnabled()) continue;
                if (e->flyoutInput_ && e->flyoutInput_(event)) return true;
                if (e->richTipInput_ && e->richTipInput_(event)) return true;
            }
            return false;
        }

        void OnMouseMove(float x, float y) {
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // mouse/tooltip 状态跨线程（render 读）
            // 只有真实位移才重置悬停计时并关闭提示；重复的 WM_MOUSEMOVE（坐标未变）忽略
            bool realMove = fabs(x - mouseX_) > 0.5f || fabs(y - mouseY_) > 0.5f;
            mouseX_ = x; mouseY_ = y;
            mouseInside_ = true;
            if (realMove) {
                hoverStartTick_ = GetTickCount();
                if (tooltipTarget_ || tooltipProgress_ > 0.0f) ClearTooltipTarget();
            }
            if (!rootElement_ && !customTitleBar_ && !menuBar_ && !statusBar_) return;
            if (mouseCaptureElement_) {
                mouseCaptureElement_->OnMouseMove(x, y);
                return;
            }
            if (pressedElement_) {
                pressedElement_->OnMouseMove(x, y);
                return;
            }
            UpdateHover(x, y);
            TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, hwnd_, 0 };
            TrackMouseEvent(&tme);
            RefreshPointerCursor();
        }

        void OnMouseLeave() {
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // 与 render 线程读 mouse/tooltip 状态串行
            if (currentHovered_) { currentHovered_->OnMouseLeave(); currentHovered_ = nullptr; }
            mouseInside_ = false;
            ClearTooltipTarget();
        }

        void OnMouseDown(float x, float y) {
            ClearTooltipTarget();
            if (mouseCaptureElement_) {
                if (pressedElement_) {
                    pressedElement_ = nullptr;
                    ReleaseMouseCapture();
                }
                mouseCaptureElement_->OnMouseDown(x, y);
                return;
            }

            UIZSignals::GlobalMouseDown(this, x, y);

            UIElement* hit = HitTestElement(x, y);
            if (hit && !hit->IsEffectivelyEnabled()) hit = nullptr;   // disabled 不接收鼠标按下（与 hover 一致）
            if (hit) {
                hit->OnMouseDown(x, y);
                SetCapture(hwnd_);
                pressedElement_ = hit;

                if (hit->IsFocusable()) {
                    SetFocusElement(hit, false);
                }
                else {
                    if (focusedElement_) { focusedElement_->OnBlur(); focusedElement_ = nullptr; }
                }
            }
            else {
                if (focusedElement_) { focusedElement_->OnBlur(); focusedElement_ = nullptr; }
            }
            UpdateIMEAssociation();
        }

        void OnMouseUp(float x, float y) {
            // 与 render 线程串行：下面 UpdateHover 会经 OnMouseEnter/OnMouseLeave 改控件的 hover 动画字段，
            // 而 render 线程在 Draw 里读它们（与 OnMouseMove 同一把锁）。
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
            // 注意：Win32 捕获(SetCapture)只在“按住鼠标”期间需要；
            // 元素级捕获(mouseCaptureElement_，如 ComboBox 展开、拖拽)与它无关，松开鼠标必须释放 Win32 捕获，
            // 否则整个线程的鼠标都会被本窗口截走，其他窗口无法交互。
            UIElement* a = pressedElement_;
            UIElement* b = mouseCaptureElement_;
            if (a && HitTestElement(x, y) == a) TriggerFlyout(a, FlyoutTrigger::Click);
            if (a) a->OnMouseUp(x, y);
            if (b && b != a) b->OnMouseUp(x, y);
            pressedElement_ = nullptr;
            ReleaseMouseCapture();
            UpdateHover(x, y);
            RefreshPointerCursor();
        }

        // 在标题栏区域右键时弹系统菜单（与原生一致；显式 TrackPopupMenu 更可靠）
        void ShowSystemMenu() {
            if (!hwnd_) return;
            HMENU hMenu = GetSystemMenu(hwnd_, FALSE);
            if (!hMenu) return;
            EnableMenuItem(hMenu, SC_RESTORE, IsZoomed(hwnd_) ? MF_ENABLED : MF_GRAYED);
            EnableMenuItem(hMenu, SC_SIZE, resizable_ ? MF_ENABLED : MF_GRAYED);
            EnableMenuItem(hMenu, SC_MINIMIZE, MF_ENABLED);
            EnableMenuItem(hMenu, SC_MAXIMIZE, IsZoomed(hwnd_) ? MF_GRAYED : MF_ENABLED);
            EnableMenuItem(hMenu, SC_CLOSE, MF_ENABLED);
            POINT pt; GetCursorPos(&pt);
            SetForegroundWindow(hwnd_);
            int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_LEFTBUTTON,
                pt.x, pt.y, 0, hwnd_, nullptr);
            if (cmd) PostMessageW(hwnd_, WM_SYSCOMMAND, (WPARAM)cmd, 0);
        }

        void OnContextMenu(float x, float y);   // 定义在文件后部（需要 MenuWindow 完整类型）

        void UpdateHover(float x, float y) {
            if (!rootElement_ && !customTitleBar_ && !menuBar_ && !statusBar_) return;
            // 有菜单打开 / 输入被模态屏蔽时：本窗口元素不再悬停（防"悬停穿透"到菜单/模态之下）
            if (detail::g_activeMenu || inputBlocked_) {
                if (currentHovered_) { currentHovered_->OnMouseLeave(); currentHovered_ = nullptr; }
                ClearTooltipTarget();
                return;
            }
            UIElement* hit = HitTestElement(x, y);
            if (hit && !hit->IsEffectivelyEnabled()) hit = nullptr;
            if (hit != currentHovered_) {
                if (currentHovered_) currentHovered_->OnMouseLeave();
                if (hit) hit->OnMouseEnter();
                currentHovered_ = hit;
                hoverStartTick_ = GetTickCount();
            }
            if (hit) {
                TriggerFlyout(hit, FlyoutTrigger::Hover);
                hit->OnMouseMove(x, y);
            }
        }

        void CloseActiveMenuWindow();   // 定义在文件后部（需要 MenuWindow 完整类型）

        void OnMouseWheel(float x, float y, float deltaX, float deltaY) {
            ClearTooltipTarget();
            if (!rootElement_ && !customTitleBar_ && !menuBar_ && !statusBar_) return;
            UIElement* elem = currentHovered_;
            if (!elem) elem = HitTestElement(x, y);
            while (elem) {
                if (elem->OnMouseWheelAt(x, y, deltaX, deltaY)) break;
                elem = elem->GetParent();
            }
        }

        HRESULT CreateDeviceResources() {
            if (renderTarget_) return S_OK;
            ID2D1Device* dev = core_ ? core_->GetD2DDevice() : nullptr;
            if (!dev) return E_FAIL;
            if (FAILED(dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &renderTarget_))) return E_FAIL;
            renderTarget_->SetDpi((FLOAT)dpi_, (FLOAT)dpi_);
            renderTarget_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            renderTarget_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
            // 第二个 DC：专画"元素缓存"到 ID2D1Bitmap1(TARGET)（device-scoped，可被另一 DC 读）
            if (FAILED(dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &cacheContext_))) { if (renderTarget_) { renderTarget_->Release(); renderTarget_ = nullptr; } return E_FAIL; }
            cacheContext_->SetDpi((FLOAT)dpi_, (FLOAT)dpi_);
            cacheContext_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            cacheContext_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
            return S_OK;
        }

        HRESULT CreateSwapChain(UINT w, UINT h) {
            if (swapChain_) return ResizeSwapChain(w, h);
            IDXGIDevice* dxgi = core_ ? core_->GetDXGIDevice() : nullptr;
            if (!dxgi) return E_FAIL;
            ComPtr<IDXGIAdapter> adapter;
            if (FAILED(dxgi->GetAdapter(&adapter))) return E_FAIL;
            ComPtr<IDXGIFactory2> factory;
            if (FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) return E_FAIL;
            DXGI_SWAP_CHAIN_DESC1 desc{};
            desc.Width = w; desc.Height = h;
            desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            desc.SampleDesc.Count = 1;
            desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            desc.BufferCount = 2;
            desc.Scaling = DXGI_SCALING_STRETCH;
            desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
            desc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
            return factory->CreateSwapChainForComposition(dxgi, &desc, nullptr, &swapChain_);
        }

        HRESULT ResizeSwapChain(UINT w, UINT h) {
            if (!swapChain_) return E_FAIL;
            if (renderTarget_) { renderTarget_->SetTarget(nullptr); renderTarget_->Flush(); }
            if (swapBackBuffer_) { swapBackBuffer_->Release(); swapBackBuffer_ = nullptr; }
            return swapChain_->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0);
        }

        HRESULT EnsureSwapBackBuffer() {
            if (swapBackBuffer_) return S_OK;
            if (!swapChain_ || !renderTarget_) return E_FAIL;
            ComPtr<IDXGISurface> bb;
            if (FAILED(swapChain_->GetBuffer(0, IID_PPV_ARGS(&bb)))) return E_FAIL;
            D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
                D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
                (FLOAT)dpi_, (FLOAT)dpi_);
            return renderTarget_->CreateBitmapFromDxgiSurface(bb.Get(), &props, &swapBackBuffer_);
        }

        HRESULT CreateCompositionBackend() {
            if (contentVisual_) return S_OK;
            std::lock_guard<std::mutex> g(gpuLock_);   // 与锁外的 PresentFrame 串行（重建交换链期间不能 Present）
            compositor_ = core_ ? core_->GetCompositor() : nullptr;
            if (!compositor_) { detail::ReportError(L"CreateCompositionBackend: compositor null (COM apartment MTA?)"); return E_FAIL; }
            ComPtr<ICompositorDesktopInterop> interop;
            if (FAILED(compositor_->QueryInterface(IID_PPV_ARGS(&interop)))) { detail::ReportError(L"CreateCompositionBackend: no ICompositorDesktopInterop"); return E_FAIL; }
            if (FAILED(interop->CreateDesktopWindowTarget(hwnd_, TRUE, &dcompTarget_))) { detail::ReportError(L"CreateCompositionBackend: CreateDesktopWindowTarget failed"); return E_FAIL; }
            if (FAILED(compositor_->CreateSpriteVisual(&rootVisual_))) return E_FAIL;
            ComPtr<IVisual2> r2;
            if (SUCCEEDED(rootVisual_->QueryInterface(IID_PPV_ARGS(&r2)))) r2->put_RelativeSizeAdjustment({ 1.f, 1.f });

            RECT rc; GetClientRect(hwnd_, &rc);
            clientWidthDip_ = (rc.right - rc.left) * 96.0f / dpi_;
            clientHeightDip_ = (rc.bottom - rc.top) * 96.0f / dpi_;
            if (FAILED(CreateSwapChain((UINT)(rc.right - rc.left), (UINT)(rc.bottom - rc.top)))) { detail::ReportError(L"CreateCompositionBackend: CreateSwapChain failed"); return E_FAIL; }

            ComPtr<ICompositionSurface> surf;
            ComPtr<ICompositorInterop> cinterop;
            if (FAILED(compositor_->QueryInterface(IID_PPV_ARGS(&cinterop)))) return E_FAIL;
            if (FAILED(cinterop->CreateCompositionSurfaceForSwapChain(swapChain_, &surf))) return E_FAIL;
            ComPtr<ICompositionSurfaceBrush> brush;
            if (FAILED(compositor_->CreateSurfaceBrushWithSurface(surf.Get(), &brush))) return E_FAIL;
            brush->put_HorizontalAlignmentRatio(0.f);
            brush->put_VerticalAlignmentRatio(0.f);
            brush->put_Stretch(static_cast<ABI::Windows::UI::Composition::CompositionStretch>(1));   // Fill，避免旧帧按宽高比缩放后底部留白
            if (FAILED(compositor_->CreateSpriteVisual(&contentVisual_))) return E_FAIL;
            ComPtr<IVisual2> c2;
            if (SUCCEEDED(contentVisual_->QueryInterface(IID_PPV_ARGS(&c2)))) c2->put_RelativeSizeAdjustment({ 1.f, 1.f });
            contentVisual_->put_Brush(reinterpret_cast<ICompositionBrush*>(brush.Get()));

            ComPtr<ICompositionTarget> ct;
            if (FAILED(dcompTarget_->QueryInterface(IID_PPV_ARGS(&ct)))) return E_FAIL;
            ct->put_Root(reinterpret_cast<IVisual*>(rootVisual_));
            ComPtr<IContainerVisual> container;
            if (FAILED(rootVisual_->QueryInterface(IID_PPV_ARGS(&container)))) return E_FAIL;
            ComPtr<IVisualCollection> children;
            container->get_Children(&children);
            children->InsertAtTop(reinterpret_cast<IVisual*>(contentVisual_));
            // 依据当前 Backdrop 建立/更新根视觉背景（亚克力时挂 HostBackdropBrush+模糊）
            UpdateDCompBackdrop();
            return S_OK;
        }

        // 背景是否用手动实现（Mica 用缓存壁纸图层；Acrylic 用我们自己的配方）
        bool IsManualBackdrop() const {
            return backdrop_ == Backdrop::Mica;
        }

        // 读取桌面壁纸 -> 缩放到虚拟屏幕 -> 高斯模糊 + 白纱，烘焙成一张位图
        bool BuildWallpaperBitmap() {
            if (wallpaperBitmap_) return true;
            IWICImagingFactory* wic = core_ ? core_->GetWICFactory() : nullptr;
            ID2D1Device* dev = core_ ? core_->GetD2DDevice() : nullptr;
            if (!wic || !dev) return false;
            WCHAR path[MAX_PATH] = {};
            if (!SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, path, 0) || !path[0]) return false;
            ComPtr<IWICBitmapDecoder> dec;
            if (FAILED(wic->CreateDecoderFromFilename(path, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec))) return false;
            ComPtr<IWICBitmapFrameDecode> frame;
            if (FAILED(dec->GetFrame(0, &frame))) return false;
            ComPtr<IWICFormatConverter> conv;
            if (FAILED(wic->CreateFormatConverter(&conv))) return false;
            if (FAILED(conv->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) return false;

            wallpaperVirtX_ = GetSystemMetrics(SM_XVIRTUALSCREEN);
            wallpaperVirtY_ = GetSystemMetrics(SM_YVIRTUALSCREEN);
            wallpaperVirtW_ = GetSystemMetrics(SM_CXVIRTUALSCREEN);
            wallpaperVirtH_ = GetSystemMetrics(SM_CYVIRTUALSCREEN);
            if (wallpaperVirtW_ <= 0 || wallpaperVirtH_ <= 0) return false;

            ComPtr<ID2D1DeviceContext> dc;
            if (FAILED(dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc))) return false;
            dc->SetDpi(96.0f, 96.0f);

            ComPtr<ID2D1Bitmap1> src;
            ComPtr<IWICBitmapScaler> scaler;
            if (SUCCEEDED(wic->CreateBitmapScaler(&scaler)) &&
                SUCCEEDED(scaler->Initialize(conv.Get(), (UINT)wallpaperVirtW_, (UINT)wallpaperVirtH_, WICBitmapInterpolationModeFant))) {
                if (FAILED(dc->CreateBitmapFromWicBitmap(scaler.Get(), nullptr, &src))) return false;
            }
            else {
                if (FAILED(dc->CreateBitmapFromWicBitmap(conv.Get(), nullptr, &src))) return false;
            }

            D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
                D2D1_BITMAP_OPTIONS_TARGET,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
            ComPtr<ID2D1Bitmap1> out;
            if (FAILED(dc->CreateBitmap(D2D1::SizeU((UINT32)wallpaperVirtW_, (UINT32)wallpaperVirtH_), nullptr, 0, &bp, &out))) return false;
            const bool isMica = (backdrop_ == Backdrop::Mica);
            const float sigma = isMica ? MicaParams.blurAmount : AcrylicParams.blurAmount;
            const float saturation = isMica ? MicaParams.saturation : AcrylicParams.saturation;
            const float noiseOpacity = isMica ? MicaParams.noiseOpacity : AcrylicParams.noiseOpacity;
            const D2D1_COLOR_F veil = isMica ? MicaParams.tint : AcrylicParams.tint;
            const D2D1_RECT_F full = D2D1::RectF(0, 0, (float)wallpaperVirtW_, (float)wallpaperVirtH_);

            dc->SetTarget(out.Get());
            dc->BeginDraw();
            dc->Clear(D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f));   // 先铺一层白色底，再在上面算

            // 官方配方的步骤：
            //   Luminosity(19H1+) : Blur -> Blend(Color, luminosity色) -> Blend(Luminosity, tint色) -> Noise
            //   Legacy(RS2)       : Blur -> Saturation -> Blend(Exclusion) -> CompositeStep(tint) -> Noise
            // 这里：Blur +（Legacy 的）Saturation + Tint 叠色 + Noise；不加官方没有的步骤。
            ID2D1Effect* result = nullptr;
            ComPtr<ID2D1Effect> blur, sat;
            if (SUCCEEDED(dc->CreateEffect(CLSID_D2D1GaussianBlur, &blur)) && blur) {
                blur->SetInput(0, src.Get());
                blur->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, sigma);
                blur->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_HARD);
                result = blur.Get();
                // Saturation 是 Legacy(RS2) 配方的步骤；Luminosity 配方没有（saturation==1 时不加）
                if (saturation != 1.0f && SUCCEEDED(dc->CreateEffect(CLSID_D2D1Saturation, &sat)) && sat) {
                    sat->SetInputEffect(0, blur.Get());
                    sat->SetValue(D2D1_SATURATION_PROP_SATURATION, saturation);
                    result = sat.Get();
                }
            }
            if (result) dc->DrawImage(result);
            else dc->DrawBitmap(src.Get(), full);

            // 2) 叠白（云母）
            if (veil.a > 0.0f) {
                ComPtr<ID2D1SolidColorBrush> tint;
                dc->CreateSolidColorBrush(veil, &tint);
                if (tint) dc->FillRectangle(full, tint.Get());
            }

            // 3) 噪点：复用官方系统噪点贴图（云母 1% / 亚克力 2%），1:1 NEAREST 平铺
            if (noiseOpacity > 0.0f && core_) {
                IWICImagingFactory* wic = core_->GetWICFactory();
                ComPtr<IWICBitmap> noiseWic = wic ? detail_fx::LoadSystemNoiseWIC(wic) : nullptr;
                if (noiseWic) {
                    D2D1_BITMAP_PROPERTIES1 nbp = D2D1::BitmapProperties1(
                        D2D1_BITMAP_OPTIONS_NONE,
                        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
                    ComPtr<ID2D1Bitmap1> noiseBmp;
                    if (SUCCEEDED(dc->CreateBitmapFromWicBitmap(noiseWic.Get(), &nbp, &noiseBmp)) && noiseBmp) {
                        ComPtr<ID2D1BitmapBrush> nb;
                        if (SUCCEEDED(dc->CreateBitmapBrush(noiseBmp.Get(), &nb)) && nb) {
                            nb->SetExtendModeX(D2D1_EXTEND_MODE_WRAP);
                            nb->SetExtendModeY(D2D1_EXTEND_MODE_WRAP);
                            nb->SetInterpolationMode(D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
                            nb->SetOpacity(noiseOpacity);
                            dc->FillRectangle(full, nb.Get());
                        }
                    }
                }
            }

            dc->EndDraw();
            wallpaperBitmap_ = out;
            return true;
        }

        // 把烘焙好的壁纸放进一个独立的合成器图层（在内容层下方），移动时只改 Offset
        bool BuildWallpaperLayer() {
            if (wallpaperVisual_) return true;
            if (!compositor_ || !rootVisual_ || !renderTarget_ || !core_) return false;
            if (!BuildWallpaperBitmap() || !wallpaperBitmap_) return false;
            IDXGIDevice* dxgi = core_->GetDXGIDevice();
            if (!dxgi) return false;
            ComPtr<IDXGIAdapter> adapter;
            if (FAILED(dxgi->GetAdapter(&adapter))) return false;
            ComPtr<IDXGIFactory2> factory;
            if (FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) return false;
            DXGI_SWAP_CHAIN_DESC1 d{};
            d.Width = (UINT)wallpaperVirtW_; d.Height = (UINT)wallpaperVirtH_;
            d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            d.SampleDesc.Count = 1;
            d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            d.BufferCount = 2;   // FLIP_SEQUENTIAL 需要 >= 2
            d.Scaling = DXGI_SCALING_STRETCH;
            d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
            d.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
            if (FAILED(factory->CreateSwapChainForComposition(dxgi, &d, nullptr, &wallpaperSwap_))) return false;
            {
                ComPtr<IDXGISurface> bb;
                if (FAILED(wallpaperSwap_->GetBuffer(0, IID_PPV_ARGS(&bb)))) return false;
                D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
                    D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
                    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
                ComPtr<ID2D1Bitmap1> tgt;
                if (FAILED(renderTarget_->CreateBitmapFromDxgiSurface(bb.Get(), &bp, &tgt))) return false;
                renderTarget_->SetTarget(tgt.Get());
                FLOAT oldDpiX = 96.0f, oldDpiY = 96.0f;
                renderTarget_->GetDpi(&oldDpiX, &oldDpiY);
                renderTarget_->SetDpi(96.0f, 96.0f);   // 1 DIP = 1 物理像素，否则位图被 2 倍放大 / 裁掉一半
                renderTarget_->BeginDraw();
                renderTarget_->Clear();
                renderTarget_->DrawBitmap(wallpaperBitmap_.Get(),
                    D2D1::RectF(0, 0, (float)wallpaperVirtW_, (float)wallpaperVirtH_),
                    1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                    D2D1::RectF(0, 0, (float)wallpaperVirtW_, (float)wallpaperVirtH_));
                renderTarget_->EndDraw();
                renderTarget_->SetDpi(oldDpiX, oldDpiY);
                renderTarget_->SetTarget(swapBackBuffer_);
                renderTarget_->Flush();
                wallpaperSwap_->Present(0, 0);
            }
            ComPtr<ICompositorInterop> cinterop;
            if (FAILED(compositor_->QueryInterface(IID_PPV_ARGS(&cinterop)))) return false;
            ComPtr<ICompositionSurface> surf;
            if (FAILED(cinterop->CreateCompositionSurfaceForSwapChain(wallpaperSwap_.Get(), &surf))) return false;
            ComPtr<ICompositionSurfaceBrush> brush;
            if (FAILED(compositor_->CreateSurfaceBrushWithSurface(surf.Get(), &brush))) return false;
            brush->put_HorizontalAlignmentRatio(0.f);
            brush->put_VerticalAlignmentRatio(0.f);
            brush->put_Stretch(CompositionStretch_Fill);
            if (FAILED(compositor_->CreateSpriteVisual(&wallpaperVisual_))) return false;
            ComPtr<ICompositionBrush> cb; brush.As(&cb);
            wallpaperVisual_->put_Brush(cb.Get());
            ComPtr<IVisual> v; wallpaperVisual_.As(&v);
            v->put_Size({ (float)wallpaperVirtW_, (float)wallpaperVirtH_ });   // 物理像素
            ComPtr<IContainerVisual> container;
            if (FAILED(rootVisual_->QueryInterface(IID_PPV_ARGS(&container)))) return false;
            ComPtr<IVisualCollection> children;
            if (FAILED(container->get_Children(&children))) return false;
            children->InsertAtBottom(v.Get());   // 放到内容层下方
            UpdateWallpaperLayer();
            return true;
        }

        void UpdateWallpaperLayer() {
            if (!wallpaperVisual_ || !hwnd_) return;
            POINT p = { 0, 0 }; ClientToScreen(hwnd_, &p);
            ComPtr<IVisual> v; wallpaperVisual_.As(&v);
            v->put_Offset({ (float)(-p.x), (float)(-p.y), 0.0f });   // 物理像素
        }

        void DestroyWallpaperLayer() {
            if (wallpaperVisual_) wallpaperVisual_->put_Brush(nullptr);
            wallpaperVisual_.Reset();
            wallpaperSwap_.Reset();
            wallpaperBitmap_.Reset();
        }

        // 依据当前 backdrop_ 重建根视觉的 DComp 背景层。
        // 只有 Acrylic 需要（HostBackdropBrush + 高斯模糊）；其它效果清掉背景层。
        // 可在 Create 时、设备重建时、以及运行时 SetBackdrop/SetBackdropMode 时调用。
        void UpdateDCompBackdrop() {
            if (!rootVisual_ || !compositor_) return;
            rootVisual_->put_Brush(nullptr);              // 先清掉旧背景
            // 云母：ZufyUI 自绘缓存壁纸图层
            if (backdrop_ == Backdrop::Mica) {
                if (!wallpaperVisual_) { DestroyWallpaperLayer(); BuildWallpaperLayer(); }
                return;
            }
            DestroyWallpaperLayer();
            // 亚克力：用我们自己的配方（源 = 宿主背景 = 后面窗口的内容）
            if (backdrop_ != Backdrop::Acrylic) return;

            ComPtr<ICompositionBackdropBrush> backdropBrush;
            HRESULT hrBackdrop = E_FAIL;
            ComPtr<ICompositor3> c3;
            if (SUCCEEDED(compositor_->QueryInterface(IID_PPV_ARGS(&c3))))
                hrBackdrop = c3->CreateHostBackdropBrush(&backdropBrush);
            if (FAILED(hrBackdrop)) {
                ComPtr<ICompositor2> c2;
                if (SUCCEEDED(compositor_->QueryInterface(IID_PPV_ARGS(&c2))))
                    hrBackdrop = c2->CreateBackdropBrush(&backdropBrush);
            }
            if (FAILED(hrBackdrop) || !backdropBrush) return;

            // 官方亚克力配方：模糊 + 亮度/颜色混合 + 噪点。参数走 ManualAcrylic*（滑块可调）。
            D2D1_COLOR_F tint = AcrylicParams.tint;
            ComPtr<ICompositionBrush> noise = core_ ? core_->GetNoiseBrush() : nullptr;
            ComPtr<ICompositionBrush> brush = detail_fx::BuildAcrylicBrush(
                compositor_, reinterpret_cast<ICompositionBrush*>(backdropBrush.Get()),
                noise.Get(),
                tint, AcrylicParams.luminosity, AcrylicParams.saturation,
                AcrylicParams.noiseOpacity, AcrylicParams.blurAmount);
            if (!brush) {
                // 兜底：完整配方失败时退回“宿主背景 + 高斯模糊”，至少能看到模糊背景
                auto blur = Microsoft::WRL::Make<detail_fx::GaussianBlurEffect>(AcrylicParams.blurAmount);
                blur->SetInput(static_cast<ABI::Windows::Graphics::Effects::IGraphicsEffectSource*>(
                    detail_fx::CompositionEffectSource(Microsoft::WRL::Wrappers::HStringReference(L"Backdrop").Get())));
                ComPtr<ICompositionEffectFactory> factory;
                if (SUCCEEDED(compositor_->CreateEffectFactory(blur.Get(), &factory))) {
                    ComPtr<ICompositionEffectBrush> eb;
                    if (SUCCEEDED(factory->CreateBrush(&eb))) {
                        eb->SetSourceParameter(Microsoft::WRL::Wrappers::HStringReference(L"Backdrop").Get(),
                            reinterpret_cast<ICompositionBrush*>(backdropBrush.Get()));
                        eb.As(&brush);
                    }
                }
            }
            if (brush) rootVisual_->put_Brush(brush.Get());
        }

        // 动态生成一张 64x64 的随机灰度噪点（Alpha=255），并用 wrap 平铺铺满整个窗口。
        // 不内置资源位图；AcrylicNoiseOpacity 变化时重建。
        void EnsureNoiseBrush() {
            if (noiseBrush_ || !renderTarget_) return;
            ID2D1RenderTarget* rt = renderTarget_;   // 用 D2D 1.0 基接口
            const int N = 64;
            std::vector<DWORD> px((size_t)N * N);
            for (int i = 0; i < N * N; ++i) {
                DWORD v = (DWORD)(rand() & 0xFF);
                px[i] = 0xFF000000u | (v << 16) | (v << 8) | v;   // A=255, premultiplied 灰度
            }
            D2D1_BITMAP_PROPERTIES props = D2D1::BitmapProperties(
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
            if (FAILED(rt->CreateBitmap(D2D1::SizeU(N, N), px.data(), N * 4, &props, noiseBitmap_.GetAddressOf()))) return;
            if (FAILED(rt->CreateBitmapBrush(noiseBitmap_.Get(), noiseBrush_.GetAddressOf()))) return;
            if (noiseBrush_) {
                noiseBrush_->SetExtendModeX(D2D1_EXTEND_MODE_WRAP);
                noiseBrush_->SetExtendModeY(D2D1_EXTEND_MODE_WRAP);
            }
        }

        void DiscardDeviceResources() {
            std::lock_guard<std::mutex> g(gpuLock_);   // 与锁外的 PresentFrame 串行（建/弃交换链期间不能 Present）
            // 手动背景图层持有 swapchain/visual，设备重建时必须先拆掉
            if (wallpaperVisual_) wallpaperVisual_->put_Brush(nullptr);
            wallpaperVisual_.Reset(); wallpaperSwap_.Reset(); wallpaperBitmap_.Reset();
            noiseBitmap_.Reset();
            noiseBrush_.Reset();
            if (cacheContext_) { cacheContext_->SetTarget(nullptr); cacheContext_->Flush(); cacheContext_->Release(); cacheContext_ = nullptr; }
            if (renderTarget_) { renderTarget_->SetTarget(nullptr); renderTarget_->Flush(); renderTarget_->Release(); renderTarget_ = nullptr; }
            if (swapBackBuffer_) { swapBackBuffer_->Release(); swapBackBuffer_ = nullptr; }
            if (contentVisual_) { contentVisual_->Release(); contentVisual_ = nullptr; }
            if (rootVisual_) { rootVisual_->Release(); rootVisual_ = nullptr; }
            if (dcompTarget_) { dcompTarget_->Release(); dcompTarget_ = nullptr; }
            if (swapChain_) { swapChain_->Release(); swapChain_ = nullptr; }
            compositor_ = nullptr;   // 共享对象，不 Release
            if (rootElement_) {
                // 释放所有元素的缓存和设备资源
                std::function<void(UIElement*)> releaseRecursive = [&](UIElement* elem) {
                    if (!elem) return;
                    elem->ReleaseDeviceResources();
                    for (auto* child : elem->GetChildren()) {
                        releaseRecursive(child);
                    }
                    };
                releaseRecursive(rootElement_.get());
            }
            // 告知订阅者（如图像缓存）清掉按渲染目标/设备缓存的位图，
            // 避免旧渲染目标指针被新对象复用后命中错误缓存、旧位图泄漏。
            UIZSignals::DeviceReset.Fire();
        }

        // 应用 AccentState（Win10 / Win11 无系统材质时的实现方式）
        // 返回 API 是否真的调用了（不代表 DWM 一定改变了视觉，Win10 上 DWM 可能 no-op）。
        bool ApplyAccentState(ACCENT_STATE state) {
            HMODULE hUser = GetModuleHandleW(L"user32.dll");
            if (!hUser) return false;
            auto pSetWindowCompositionAttribute = (BOOL(WINAPI*)(HWND, void*))GetProcAddress(hUser, "SetWindowCompositionAttribute");
            if (!pSetWindowCompositionAttribute) return false;

            // GradientColor 的字节序是 ABGR（不是 ARGB），必须转换；否则红色会显示成蓝色。
            DWORD argb = backdropColor_;
            DWORD aa = (argb >> 24) & 0xFF, rr = (argb >> 16) & 0xFF, gg = (argb >> 8) & 0xFF, bb = argb & 0xFF;
            ACCENT_POLICY accent = {};
            accent.AccentState = state;
            // ACCENT_ENABLE_HOSTBACKDROP 只负责让 DWM 提供宿主背景；tint 由 DComp 效果链负责。
            // 这里若再传 backdropColor_ 会变成系统级的第二层着色（尤其 Win10 会叠成灰）。
            if (state != ACCENT_ENABLE_HOSTBACKDROP)
                accent.GradientColor = (aa << 24) | (bb << 16) | (gg << 8) | rr;   // AABBGGRR
            accent.AccentFlags = 0;
            accent.AnimationId = 0;

            WINDOWCOMPOSITIONATTRIBDATA data = {};
            data.Attrib = WCA_ACCENT_POLICY;
            data.pvData = &accent;
            data.cbData = sizeof(accent);
            return pSetWindowCompositionAttribute(hwnd_, &data) != FALSE;
        }

        void ApplyBackdrop() {
            if (!hwnd_) return;

            // 实现方式（不互相近似）：
            //   Acrylic : HostBackdropBrush（让宿主背景可用=后面窗口内容）+ 我们自己的配方
            //   Mica    : ZufyUI 自绘的缓存壁纸图层
            //   None    : 关闭
            //
            // 关键顺序：先让 DWM 提供 host backdrop，再建 HostBackdropBrush。
            //   Win11 用 DWMWA_USE_HOSTBACKDROPBRUSH（文档值，22000+）。
            //   Win10 该属性不存在，但 SetWindowCompositionAttribute 的
            //   ACCENT_ENABLE_HOSTBACKDROP(5) 仍会打开宿主背景采样；否则
            //   CreateHostBackdropBrush 虽然返回非空，采样输入却是空的 → 只剩 tint 的灰色。
            // Win10 上不要碰 Win11 专属的 DWM 属性（SYSTEMBACKDROP_TYPE / USE_HOSTBACKDROPBRUSH /
            // WINDOW_CORNER_PREFERENCE），它们不是 Win10 的语义，可能让 DWM 丢边框/阴影。
            if (detail::IsWindows11OrGreater()) {
                int noneType = DWMSBT_NONE;
                DwmSetWindowAttribute(hwnd_, DWMWA_SYSTEMBACKDROP_TYPE, &noneType, sizeof(noneType));
            }

            if (backdrop_ == Backdrop::Acrylic) {
                systemBackdropActive_ = ApplyAccentState(ACCENT_ENABLE_HOSTBACKDROP);
                accentHostActive_ = systemBackdropActive_;
                if (detail::IsWindows11OrGreater()) {
                    BOOL on = TRUE;
                    if (SUCCEEDED(DwmSetWindowAttribute(hwnd_, DWMWA_USE_HOSTBACKDROPBRUSH, &on, sizeof(on))))
                        systemBackdropActive_ = true;
                }
                // 此时再接效果链，输入才是真正的窗口背后内容。
                UpdateDCompBackdrop();
                RefreshWindowFrameState();   // Accent/DWM 状态变化后补回 frame margin/圆角
                return;
            }

            // Mica/None：只有之前真正开过 host backdrop 才需要关闭；否则不要无谓调用
            // SetWindowCompositionAttribute，避免在 Win10 自定义边框窗口上重置 DWM frame。
            if (accentHostActive_) {
                ApplyAccentState(ACCENT_DISABLED);
                accentHostActive_ = false;
            }
            systemBackdropActive_ = false;
            UpdateDCompBackdrop();
            RefreshWindowFrameState();

            switch (backdrop_) {
            case Backdrop::Mica:
                return;   // 画面由 UpdateDCompBackdrop 里的缓存壁纸图层提供
            case Backdrop::None:
                return;
            }
            BackdropUnsupported.Fire();
        }

        void ApplyTitleBarColors() {
            if (!hwnd_) return;
            // 这三个属性同样是 Win11 22000+；Win10 设置会让 DWM 的默认边框/阴影语义变得不可控。
            if (!detail::IsWindows11OrGreater()) return;
            DwmSetWindowAttribute(hwnd_, DWMWA_CAPTION_COLOR, &captionColor_, sizeof(captionColor_));
            DwmSetWindowAttribute(hwnd_, DWMWA_TEXT_COLOR, &textColor_, sizeof(textColor_));
            DwmSetWindowAttribute(hwnd_, DWMWA_BORDER_COLOR, &borderColor_, sizeof(borderColor_));
        }

        void UpdateCompositionText() {
            HIMC hIMC = ImmGetContext(hwnd_);
            if (!hIMC) return;

            LONG strLen = ImmGetCompositionString(hIMC, GCS_COMPSTR, nullptr, 0);
            if (strLen > 0) {
                std::vector<wchar_t> buffer(strLen / sizeof(wchar_t) + 1);
                ImmGetCompositionString(hIMC, GCS_COMPSTR, buffer.data(), strLen);
                buffer[strLen / sizeof(wchar_t)] = L'\0';
                compositionText_ = buffer.data();
                hasComposition_ = true;

                LONG cursorPos = ImmGetCompositionString(hIMC, GCS_CURSORPOS, nullptr, 0);
                if (cursorPos >= 0) compositionCursorPos_ = cursorPos;
                else compositionCursorPos_ = static_cast<int>(compositionText_.size());
            }
            else {
                hasComposition_ = false;
                compositionText_.clear();
                compositionCursorPos_ = 0;
            }
            ImmReleaseContext(hwnd_, hIMC);
            InvalidateRect(hwnd_, nullptr, FALSE);
        }

        void SetImePosition() {
            if (imePosUpdating_) return;
            imePosUpdating_ = true;

            if (!focusedElement_ || !focusedElement_->IsTextInput()) {
                imePosUpdating_ = false;
                return;
            }

            if (layoutNeeded_ || rootElement_->NeedsLayout()) {
                RECT rc;
                GetClientRect(hwnd_, &rc);
                float clientWidthDip = (rc.right - rc.left) * 96.0f / dpi_;
                float clientHeightDip = (rc.bottom - rc.top) * 96.0f / dpi_;
                Thickness rootMargin = rootElement_->GetMargin();
                float left = rootMargin.left, top = rootMargin.top;
                if (customTitleBar_ && titleBarVisible_) top += customTitleBarHeight_;   // 与 AdvanceFrame 一致，别让 IME 触发的重排漏掉标题栏高度
                float availWidth = clientWidthDip - left - rootMargin.right;
                float availHeight = clientHeightDip - top - rootMargin.bottom;
                rootElement_->Measure(Size(availWidth, availHeight));
                rootElement_->Arrange(Rect(left, top, availWidth, availHeight));
                layoutNeeded_ = false;
            }

            HIMC hIMC = ImmGetContext(hwnd_);
            if (!hIMC) { imePosUpdating_ = false; return; }

            float scale = dpi_ / 96.0f;
            Rect caretRect = focusedElement_->GetImeCandidateRect();
            float elemHeight = focusedElement_->GetArrangedRect().height * scale;

            COMPOSITIONFORM compForm = {};
            compForm.dwStyle = CFS_FORCE_POSITION;
            compForm.ptCurrentPos.x = static_cast<LONG>(caretRect.x * scale);
            compForm.ptCurrentPos.y = static_cast<LONG>(caretRect.y * scale + 2 * scale);
            compForm.rcArea = { 0, 0, 0, 0 };
            ImmSetCompositionWindow(hIMC, &compForm);

            CANDIDATEFORM candForm = {};
            candForm.dwIndex = 0;
            candForm.dwStyle = CFS_CANDIDATEPOS;
            candForm.ptCurrentPos.x = static_cast<LONG>(caretRect.x * scale);
            candForm.ptCurrentPos.y = static_cast<LONG>((caretRect.y + caretRect.height - 2) * scale);
            candForm.rcArea = { 0, 0, 0, 0 };
            ImmSetCandidateWindow(hIMC, &candForm);

            ImmReleaseContext(hwnd_, hIMC);
            imePosUpdating_ = false;
        }
        void CollectActiveAnimations(UIElement* elem, std::unordered_set<UIElement*>& activeSet) {
            if (!elem || !elem->IsVisible()) return;

            if (elem->HasActiveAnimation()) {
                activeSet.insert(elem);
            }
            for (auto* child : elem->GetChildren()) {
                CollectActiveAnimations(child, activeSet);
            }
        }

        void UpdateTimerState() {
            bool shouldRun = false;
            if (hwnd_ && IsWindow(hwnd_)) {
                shouldRun = IsWindowVisible(hwnd_) && !IsIconic(hwnd_);
            }
            if (shouldRun && displayFramePacing_ && nonBlockingPresent_) {
                displayClock_.Start(hwnd_);
                displayClock_.SetLimit(GetFrameRateLimit());
            }
            else displayClock_.Cancel();
            if (shouldRun && !timerRunning_) {
                SetTimer(hwnd_, 1, 16, nullptr);
                timerRunning_ = true;
            }
            else if (!shouldRun && timerRunning_) {
                KillTimer(hwnd_, 1);
                timerRunning_ = false;
            }
        }

        float PixelToDipX(int pixelX) const { return pixelX * 96.0f / dpi_; }
        float PixelToDipY(int pixelY) const { return pixelY * 96.0f / dpi_; }

        static constexpr WPARAM kCloseRequestTag = 0x5A554659;
        static constexpr UINT_PTR kPresentationTimer = 0x7E02;

        HWND EffectiveOwnerHwnd() const {
            return hwnd_ ? GetWindow(hwnd_, GW_OWNER) : (owner_ ? owner_->hwnd_ : nullptr);
        }
        static RECT WorkAreaFor(HWND window) {
            MONITORINFO info{ sizeof(MONITORINFO) };
            if (GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &info)) return info.rcWork;
            RECT result{}; SystemParametersInfoW(SPI_GETWORKAREA, 0, &result, 0); return result;
        }
        bool ReadMoveBounds(RECT& result) const {
            if (moveBounds_ == MoveBounds::OwnerClient) {
                HWND parent = EffectiveOwnerHwnd();
                if (!parent || !IsWindow(parent) || IsIconic(parent)) return false;
                GetClientRect(parent, &result);
                MapWindowPoints(parent, nullptr, reinterpret_cast<POINT*>(&result), 2);
                return result.right > result.left && result.bottom > result.top;
            }
            if (moveBounds_ == MoveBounds::MonitorWorkArea) { result = WorkAreaFor(hwnd_); return true; }
            return false;
        }
        static void FitWindowRect(RECT& rect, const RECT& bounds) {
            LONG width = min(rect.right - rect.left, bounds.right - bounds.left);
            LONG height = min(rect.bottom - rect.top, bounds.bottom - bounds.top);
            rect.left = max(bounds.left, min(rect.left, bounds.right - width));
            rect.top = max(bounds.top, min(rect.top, bounds.bottom - height));
            rect.right = rect.left + max(1L, width);
            rect.bottom = rect.top + max(1L, height);
        }
        void CenterWindow(bool useOwner) {
            if (!hwnd_) return;
            HWND parent = useOwner ? EffectiveOwnerHwnd() : nullptr;
            RECT bounds = WorkAreaFor(parent ? parent : hwnd_), anchor = bounds, rect{};
            if (parent && IsWindow(parent) && !IsIconic(parent)) GetWindowRect(parent, &anchor);
            GetWindowRect(hwnd_, &rect);
            LONG width = rect.right - rect.left, height = rect.bottom - rect.top;
            rect.left = anchor.left + (anchor.right - anchor.left - width) / 2;
            rect.top = anchor.top + (anchor.bottom - anchor.top - height) / 2;
            rect.right = rect.left + width; rect.bottom = rect.top + height;
            FitWindowRect(rect, bounds);
            SetWindowPos(hwnd_, nullptr, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
                SWP_NOZORDER | SWP_NOACTIVATE);
        }
        void ConstrainToMoveBounds() {
            if (!hwnd_ || IsIconic(hwnd_)) return;
            RECT bounds{}, rect{}, original{};
            if (!ReadMoveBounds(bounds)) return;
            GetWindowRect(hwnd_, &rect); original = rect; FitWindowRect(rect, bounds);
            if (!EqualRect(&rect, &original))
                SetWindowPos(hwnd_, nullptr, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
                    SWP_NOZORDER | SWP_NOACTIVATE);
        }
        void ConstrainWindowPosition(WINDOWPOS* position) {
            if (!hwnd_ || IsIconic(hwnd_) || !position) return;
            RECT bounds{}, rect{};
            if (!ReadMoveBounds(bounds)) return;
            GetWindowRect(hwnd_, &rect);
            LONG width = position->flags & SWP_NOSIZE ? rect.right - rect.left : position->cx;
            LONG height = position->flags & SWP_NOSIZE ? rect.bottom - rect.top : position->cy;
            if (!(position->flags & SWP_NOMOVE)) { rect.left = position->x; rect.top = position->y; }
            rect.right = rect.left + width; rect.bottom = rect.top + height;
            FitWindowRect(rect, bounds);
            position->x = rect.left; position->y = rect.top;
            position->cx = rect.right - rect.left; position->cy = rect.bottom - rect.top;
            position->flags &= ~(SWP_NOMOVE | SWP_NOSIZE);
        }
        void SyncFollowingWindows() {
            if (!hwnd_ || IsIconic(hwnd_)) return;
            RECT now{}; GetWindowRect(hwnd_, &now);
            LONG dx = haveBehaviorRect_ ? now.left - lastBehaviorRect_.left : 0;
            LONG dy = haveBehaviorRect_ ? now.top - lastBehaviorRect_.top : 0;
            lastBehaviorRect_ = now; haveBehaviorRect_ = true;
            for (Window* child : GetOwnedWindows()) {
                if (!child->hwnd_ || IsIconic(child->hwnd_)) continue;
                if (child->followOwner_ && (dx || dy)) {
                    RECT rect{}; GetWindowRect(child->hwnd_, &rect);
                    SetWindowPos(child->hwnd_, nullptr, rect.left + dx, rect.top + dy, 0, 0,
                        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                }
                child->ConstrainToMoveBounds();
            }
        }
        void OnPresentationShown(bool visible) {
            if (!visible) {
                if (presentationState_ != PresentationState::Closing) {
                    StopPresentationTimer(); presentationState_ = PresentationState::Hidden;
                }
                return;
            }
            if (presentationState_ == PresentationState::Closing ||
                presentationState_ == PresentationState::Open ||
                presentationState_ == PresentationState::Opening)
                return;
            presentationState_ = PresentationState::Opening; Opening.Fire();
            if (!hwnd_ || presentationState_ != PresentationState::Opening) return;
            if (!WantDwmChrome()) {
                presentationState_ = PresentationState::Open;
                Opened.Fire();
                return;
            }
            if (presentationState_ == PresentationState::Opening)
                StartPresentation(1, enterDuration_);
        }

        void StopPresentationTimer() {
            if (hwnd_) KillTimer(hwnd_, kPresentationTimer);
            transitionActive_ = false;
        }
        void StartPresentation(float target, int duration) {
            StopPresentationTimer();
            transitionFrom_ = presentationOpacity_; transitionTo_ = target;
            transitionDuration_ = duration; transitionStart_ = GetTickCount64();
            if (duration <= 0 || !SetTimer(hwnd_, kPresentationTimer, 15, nullptr)) {
                presentationOpacity_ = target; SetContentOpacity(target); FinishPresentation(); return;
            }
            transitionActive_ = true;
        }
        void FinishPresentation() {
            StopPresentationTimer();
            if (presentationState_ == PresentationState::Closing) {
                // Keep opacity zero through destruction: no restored bright final frame.
                if (hwnd_) DestroyWindow(hwnd_);
            } else if (presentationState_ == PresentationState::Opening) {
                presentationState_ = PresentationState::Open; Opened.Fire();
            }
        }
        void TickPresentation() {
            if (!transitionActive_) return;
            float t = min(1.0f, float(GetTickCount64() - transitionStart_) / max(1, transitionDuration_));
            float eased = 1 - (1 - t) * (1 - t) * (1 - t);
            presentationOpacity_ = transitionFrom_ + (transitionTo_ - transitionFrom_) * eased;
            SetContentOpacity(presentationOpacity_);
            if (t >= 1) FinishPresentation();
        }

        void PrepareWindowShow() {
            if (!hwnd_ || IsWindowVisible(hwnd_) || presentationState_ == PresentationState::Closing) return;
            if (!placementApplied_) {
                placementApplied_ = true;
                if (!explicitPosition_) {
                    if (placement_ == Placement::CenterOwner) CenterOnOwner();
                    else if (placement_ == Placement::CenterScreen) CenterOnScreen();
                }
            }
            ConstrainToMoveBounds();
            if (WantDwmChrome()) {
                RenderNowSync();
                presentationOpacity_ = enterDuration_ > 0 ? 0.0f : 1.0f;
                SetContentOpacity(presentationOpacity_);
            } else {
                RenderNowSync();
            }
        }
        void HandleCloseRequest(CloseReason reason) {
            if (!hwnd_ || evaluatingClose_) return;
            const bool forced = reason == CloseReason::Forced;
            if (presentationState_ == PresentationState::Closing && !forced) return;
            if (!forced) {
                if (!closeEnabled_) { CloseCancelled.Fire(reason); return; }
                evaluatingClose_ = true;
                bool cancel = OnWindowClosing();
                if (!cancel) Closing.Fire(&cancel);
                if (!cancel) CloseRequested.Fire(reason, &cancel);
                evaluatingClose_ = false;
                if (cancel || !hwnd_) { CloseCancelled.Fire(reason); return; }
            }
            const bool wasClosing = presentationState_ == PresentationState::Closing;
            closeReason_ = reason;
            presentationState_ = PresentationState::Closing;
            inputBlocked_ = true;
            ReleaseMouseCapture();
            if (!wasClosing) CloseAccepted.Fire(reason);
            if (!hwnd_) return;
            StartPresentation(0, forced || !IsWindowVisible(hwnd_) ? 0 : exitDuration_);
        }

        HWND hwnd_;
        detail::AppCore* core_ = nullptr;
        int id_ = 0;
        std::atomic<unsigned> accessibleAutoIdCounter_{ 0 };   // 每窗口自动化 ID 计数（GetAutomationIdOrAuto 用）
        ID2D1Factory* d2dFactory_;
        ID2D1DeviceContext* renderTarget_;      // D2D 1.1 设备上下文（替代 HwndRenderTarget）
        ID2D1DeviceContext* cacheContext_ = nullptr;   // 第二个 DC：专画元素缓存到 ID2D1Bitmap1(TARGET)
        IDXGISwapChain1* swapChain_ = nullptr;
        ID2D1Bitmap1* swapBackBuffer_ = nullptr;
        ICompositor* compositor_ = nullptr;     // 共享（AppCore 生命周期）
        IDesktopWindowTarget* dcompTarget_ = nullptr;
        ISpriteVisual* rootVisual_ = nullptr;
        ISpriteVisual* contentVisual_ = nullptr;
        float clientWidthDip_ = 0.0f, clientHeightDip_ = 0.0f;
        UINT lastClientW_ = 0, lastClientH_ = 0;   // WM_SIZE 尺寸守卫：拖动/SetWindowPos 空触发时跳过重排
        std::wstring lastWindowTitle_;             // 上次同步到自定义标题栏的窗口标题（定时器轮询比对）
        std::shared_ptr<Layout> rootElement_;
        UIElement* currentHovered_;
        UIElement* pressedElement_;
        UIElement* focusedElement_;
        float mouseX_ = 0.0f, mouseY_ = 0.0f;
        bool mouseInside_ = false;
        DWORD hoverStartTick_ = 0;
        UIElement* tooltipTarget_ = nullptr;
        float tooltipProgress_ = 0.0f;
        D2D1_POINT_2F tooltipAnchorPt_ = {};
        bool focusDirty_ = false;
        bool showFocusRing_ = false;
        UINT dpi_;
        IDropTarget* dropTarget_ = nullptr;   // OLE 接收拖入（阶段1）
        COLORREF captionColor_, textColor_, borderColor_;
        bool hasCustomMinSize_;
        int customMinWidth_, customMinHeight_;
        std::chrono::steady_clock::time_point lastTime_;
        bool layoutNeeded_;
        Backdrop backdrop_;
        bool systemBackdropActive_ = false;
        bool accentHostActive_ = false;   // 是否曾经真正启用过 ACCENT_ENABLE_HOSTBACKDROP
        DWORD backdropColor_;
        Color backgroundColor_;
        // 手动背景（BackdropMode::Manual）：缓存桌面壁纸的独立合成器图层，位于内容层下方
        ComPtr<ISpriteVisual> wallpaperVisual_;
        ComPtr<IDXGISwapChain1> wallpaperSwap_;
        ComPtr<ID2D1Bitmap1> wallpaperBitmap_;
        int wallpaperVirtX_ = 0, wallpaperVirtY_ = 0, wallpaperVirtW_ = 0, wallpaperVirtH_ = 0;
        // 亚克力噪点：动态生成的小位图，用 wrap 平铺铺满（受 AcrylicNoiseOpacity 控制）
        ComPtr<ID2D1Bitmap> noiseBitmap_;
        ComPtr<ID2D1BitmapBrush> noiseBrush_;
        ComPtr<ID2D1SolidColorBrush> debugHighlightBrush_;   // 调试高亮框刷
        bool animationTimerActive_;   // 常驻定时器，始终 true
        std::shared_ptr<Menu> windowContextMenu_;
        std::shared_ptr<MenuWindow> activeMenuRoot_;   // 右键菜单（MenuWindow 定义在 Window 之后，用前向声明 + shared_ptr）
        ComPtr<ITaskbarList3> taskbarList_;
        std::mutex taskbarMtx_;
        HIMAGELIST thumbImageList_ = nullptr;
        void EnsureTaskbarList() {
            std::lock_guard<std::mutex> lock(taskbarMtx_);
            if (taskbarList_ || !hwnd_) return;
            if (FAILED(CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&taskbarList_)))) {
                taskbarList_.Reset();
                return;
            }
            taskbarList_->HrInit();
        }
        ComPtr<IShellLinkW> MakeJumpLink(const JumpListItem& it) {
            ComPtr<IShellLinkW> link;
            if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link)))) return nullptr;
            std::wstring target = it.target;
            if (target.empty()) { wchar_t exe[MAX_PATH] = {}; GetModuleFileNameW(nullptr, exe, MAX_PATH); target = exe; }
            link->SetPath(target.c_str());
            link->SetArguments(it.arguments.c_str());
            std::wstring icon = it.iconPath.empty() ? target : it.iconPath;
            link->SetIconLocation(icon.c_str(), it.iconIndex);
            ComPtr<IPropertyStore> ps;
            if (SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&ps)))) {
                PROPVARIANT pv; PropVariantInit(&pv);
                pv.vt = VT_LPWSTR;
                pv.pwszVal = const_cast<wchar_t*>(it.title.c_str());   // SetValue 会拷贝
                ps->SetValue(PKEY_Title, pv);
                ps->Commit();
            }
            return link;
        }
        std::wstring appUserModelId_;
        UIElement* mouseCaptureElement_ = nullptr;
        Window* owner_ = nullptr;
        std::vector<int> hiddenOwnedIds_;   // 父窗口最小化时被隐藏的 owned 窗口 id（还原时恢复）
        // 自定义标题栏 / 窗口外观
        std::shared_ptr<UIElement> customTitleBar_;
        std::shared_ptr<UIElement> menuBar_, statusBar_;
        bool  menuBarInTitleBar_ = false;   // title text is visible by default, so the menu bar starts below it
        bool  showTitleText_ = true;   // 默认显示标题文字；菜单栏默认位于标题栏下方
        float menuBarHeight_ = 0.0f, statusBarHeight_ = 0.0f;
        Theme theme_;                   // 窗口级主题（useAppTheme_ == false 时生效）
        bool  useAppTheme_ = true;
        bool  themeReapply_ = false;    // 下一帧布局后把主题套到可见子树
        mutable std::mutex styleProviderMutex_;
        std::shared_ptr<const StyleProvider> styleProvider_;
        std::atomic<bool> useAppStyleProvider_{ true };
        uint64_t styleRevision_ = 0;
        std::atomic<uint64_t> styleEpoch_{ 1 };
        mutable std::mutex styleCacheMutex_;
        mutable std::unordered_map<StyleCacheKey, StyleSnapshot, StyleCacheKeyHash> styleCache_;
        bool  backdropUserTinted_ = false;   // 应用显式设过背景 tint → 主题不覆盖
        bool  backdropAlphaExplicit_ = false; // 是否显式设过叠加色 alpha（SetBackdrop 两参数 / SetDefaultBackdrop）
        DWORD backdropFollowAlpha_ = (DefaultBackdropColor >> 24) & 0xFF;   // "跟随主题"时使用的 alpha
        float customTitleBarHeight_ = 0.0f;
        bool titleBarVisible_ = true;
        bool resizable_ = true;
        bool suspendAnimationsWhileResizing_ = true;
        DisplayAffinity displayAffinity_ = DefaultDisplayAffinity;
        bool displayAffinityApplied_ = false;
        bool fullscreen_ = false;
        bool fullscreenWasVisible_ = false;
        bool fullscreenTitleBarVisibleSaved_ = true;
        LONG_PTR fullscreenStyleSaved_ = 0;
        LONG_PTR fullscreenExStyleSaved_ = 0;
        WINDOWPLACEMENT fullscreenPlacement_{};
        bool maximizeStateInitialized_ = false;
        bool lastMaximizedState_ = false;
        bool customFrame_ = false;          // 是否处于自定义边框模式
        std::vector<Rect> dragRegions_;     // 收集到的可拖动区域（客户坐标 DIP）
        std::vector<UIElement*> npBefore_, npAfter_;   // 不参与布局的元素（仅重排后重建，避免每帧全树收集）
        OwnedMinimizePolicy ownedMinimizePolicy_ = OwnedMinimizePolicy::Hide;   // 见 OwnedMinimizePolicy
        Placement placement_ = Placement::SystemDefault;
        MoveBounds moveBounds_ = MoveBounds::Unrestricted;
        CloseReason closeReason_ = CloseReason::Programmatic;
        PresentationState presentationState_ = PresentationState::Hidden;
        bool transitionActive_ = false;
        int enterDuration_ = 0, exitDuration_ = 0, transitionDuration_ = 0;
        ULONGLONG transitionStart_ = 0;
        float presentationOpacity_ = 1, transitionFrom_ = 1, transitionTo_ = 1;
        bool movable_ = true, closeEnabled_ = true, closeOnEscape_ = false, followOwner_ = false;
        bool placementApplied_ = false, explicitPosition_ = false, evaluatingClose_ = false;
        RECT lastBehaviorRect_{};
        bool haveBehaviorRect_ = false;
        bool inputBlocked_ = false;   // 模态弹窗（子窗口形态）时屏蔽本窗口输入
        bool oleDragActive_ = false;
        bool suppressCaptureCancel_ = false;
        bool accessibilityEnabled_ = true;   // 无障碍（UIA）：默认开启
        bool nonBlockingPresent_ = false;
        bool displayFramePacing_ = false;
        detail::DisplayFrameClock displayClock_;
        bool presentRetry_ = false;
        detail::FrameStats debugStats_;      // 调试：当前帧统计（仅调试开启时更新）
        bool wasMinimized_ = false;         // 上一状态是否最小化（只有“最小化→还原”才恢复 owned 子窗口）
        bool inSizeMove_ = false;           // 正在拖动/缩放循环：WM_NCHITTEST 直接返回 HTCAPTION，避免每次全树命中检测
        bool imePosUpdating_ = false;
        HIMC defaultIMC_ = nullptr;

        std::wstring compositionText_;
        bool hasComposition_ = false;
        int compositionCursorPos_ = 0;

        // 新增成员
        mutable std::recursive_mutex renderLock_;     // render 线程：保护 DC 操作段（不覆盖 DwmFlush）；recursive；mutable 供 const 读取方加锁
        mutable std::mutex gpuLock_;                  // 只护「交换链/设备资源」跨线程：Present 与 建/弃 设备串行（不与 renderLock_ 内其它 DC 操作混用）
        std::atomic<bool> renderRequested_{ false };  // UI→render 帧请求去抖
        std::atomic<bool> dying_{ false };            // 窗口析构中：render 线程跳过（防 UAF）
        // 生存令牌：脱离 this 内存。render 线程批处理前先 pin（inFlight++），析构先置 alive=false
        //   再等 inFlight 归零，之后才拆卸 → 根除 render 线程对已析构 this 的解引用（含队列里的裸 Window*）。
        struct RenderLiveness {
            std::atomic<bool> alive{ true };
            std::atomic<int> inFlight{ 0 };
            std::mutex m;                      // 保护 inFlight 归零等待（condition_variable）
            std::condition_variable cv;        // inFlight==0 时通知析构线程（替代自旋烧 CPU）
        };
        std::shared_ptr<RenderLiveness> live_ = std::make_shared<RenderLiveness>();
        std::atomic<int> frameRateLimit_{ -1 };        // A3：-1=未设(用进程默认) / 0=显式不限 / >0=fps 上限（SetFrameRateLimit(负值) 会归一为 0，即“显式不限”）
        std::atomic<double> lastPresentMs_{ 0.0 };    // A3：上次 Present 时刻（QPC ms）；Present 可在 render 线程或 UI 线程(RenderNowSync)发生
        static inline std::atomic<int> s_defaultFrameRateLimit{ 0 }; // A3：进程默认帧率上限（0=不限）
        std::atomic<bool> uiAnimating_{ false };      // UI 线程发布：本帧是否有活跃动画（render 据此决定续帧）
        std::atomic<bool> frameTickPending_{ false }; // A1：render→UI 的动画推进 tick 去抖（防 PostMessage 积压）
        // resize 打包成单个 64-bit 原子 (W<<32)|H：避免两次 WM_SIZE 交错被读到 {W_new,H_old} 半新值
        std::atomic<unsigned long long> pendingResize_{ 0 };
        std::unordered_set<UIElement*> pendingRepaint_;
        bool layoutInvalidated_;
        // 用于记录上一帧活跃动画元素
        std::unordered_set<UIElement*> lastActiveAnimElements_;
        std::unordered_set<UIElement*> activeAnimScratch_;

        bool timerRunning_ = false;
    };

    // ---------- UIElement 路由实现（需 Window 完整类型） ----------
    inline StyleSnapshot ResolveElementStyle(
        const UIElement* element, std::wstring_view part,
        StyleState state, const StyleSnapshot& fluentDefaults,
        int itemIndex, int subItemIndex, std::wstring_view controlType) {
        Window* window = element ? element->GetWindow() : nullptr;
        return window
            ? window->ResolveStyle(element, part, state, fluentDefaults,
                itemIndex, subItemIndex, controlType)
            : fluentDefaults;
    }

    inline int UIElement::WindowIdOf(Window* w) { return w ? w->GetId() : 0; }
    inline Window* UIElement::GetWindow() const {
        return detail::AppCore::Instance().GetWindowById(windowId_.load());
    }
    inline std::wstring UIElement::GetAutomationIdOrAuto() const {
        if (!automationId_.empty()) return automationId_;
        if (!accessibleAutoId_) {
            if (Window* w = GetWindow()) accessibleAutoId_ = w->NextAccessibleAutoId();   // 每窗口一个计数器（多窗口/多根不撞号）
            else { static std::atomic<unsigned> c{ 0 }; accessibleAutoId_ = ++c; }         // 未挂窗口的兜底
        }
        wchar_t b[32]; swprintf(b, 32, L"e%u", accessibleAutoId_);
        return b;
    }
    inline void UIElement::RequestRepaint() {
        if (detail::DebugEnabled()) dbgRepaintCount_.fetch_add(1, std::memory_order_relaxed);
        if (Window* w = GetWindow()) w->MarkRepaint(this);
        else UIZSignals::RepaintRequest(nullptr, this);
    }
    inline bool UIElement::DebugFocused() const { Window* w = GetWindow(); return w && w->GetFocusedElement() == this; }
    inline void UIElement::RefreshPointerCursor() { if (Window* w = GetWindow()) w->RefreshPointerCursor(); }
    inline bool UIElement::DebugHovered() const { Window* w = GetWindow(); return w && w->GetHoveredElement() == this; }
    inline bool UIElement::DebugPressed() const { Window* w = GetWindow(); return w && w->GetPressedElement() == this; }
    inline FontSpec UIElement::GetEffectiveFontSpec() const {
        if (fontOverride_) return *fontOverride_;
        FontSpec base = GetTypeDefaultFont().value_or(
            FontManager::Instance().GetGlobalFont());
        Window* window = GetWindow();
        if (!window) return base;
        StyleSnapshot defaults;
        defaults.values[StyleTokens::Font] = base;
        StyleSnapshot style = window->ResolveStyle(
            this, L"root", GetStyleState(), defaults);
        return style.GetFont(StyleTokens::Font, base);
    }
    inline StyleState UIElement::GetStyleState() const {
        StyleState state = StyleState::Normal;
        if (!IsEffectivelyEnabled()) state |= StyleState::Disabled;
        if (DebugHovered()) state |= StyleState::Hover;
        if (DebugPressed()) state |= StyleState::Pressed;
        if (DebugFocused()) state |= StyleState::Focused;
        return state;
    }
    inline void UIElement::StoreFontOverride(const std::optional<FontSpec>& spec) {
        // fontOverride_ 含 std::wstring：render 线程经 GetEffectiveFontSpec() 读它 → 写侧必须与渲染串行。
        // 失效缓存必须与写 fontOverride_ 在**同一临界区**，否则 render 可能用旧 format 多画一帧。
        if (Window* w = GetWindow()) {
            auto lk = w->LockRender();
            fontOverride_ = spec;
            cachedFontValid_.store(false, std::memory_order_release);
        }
        else {
            fontOverride_ = spec;
            cachedFontValid_.store(false, std::memory_order_release);
        }
    }
    inline void UIElement::InvalidateFontCache() {
        if (Window* w = GetWindow()) { auto lk = w->LockRender(); cachedFontValid_.store(false, std::memory_order_release); }
        else cachedFontValid_.store(false, std::memory_order_release);
    }
    inline IDWriteTextFormat* UIElement::GetFontFormatCached() const {
        if (Window* w = GetWindow()) { auto lk = w->LockRender(); return EnsureFontCache(); }
        return EnsureFontCache();
    }
    inline UIElement::~UIElement() {
        if (lifetime_) lifetime_->alive.store(false, std::memory_order_release);
        if (connectionGroup_) connectionGroup_->disconnectAll();
        // 从所属窗口的待重绘集合里移除自己（防悬垂裸指针）
        if (detail::g_debugHighlight.load() == this) detail::g_debugHighlight.store(nullptr);
        if (Window* w = GetWindow()) w->ForgetElement(this);   // 窗口侧所有裸指针缓存统一注销
    }
    inline void UIElement::SetParent(UIElement* parent) {
        if (parent_) parent_->childrenDirty_ = true;   // 旧父：我的槽位没了（解绑到 nullptr 时旧父同样要失效）
        if (parent)  parent->childrenDirty_ = true;    // 新父：多了我
        // 脱离旧父（或换到另一个窗口）之前，先让旧窗口放掉它持有的裸指针：
        //   容器 ClearChildren() 是 `SetParent(nullptr)` **然后**才释放 shared_ptr，
        //   等析构时 windowId_ 已被清成 0 → GetWindow() 返回 null → ForgetElement 根本不会执行，
        //   于是 focusedElement_/pressedElement_ 指向已释放内存，下一次鼠标按下就 AV
        //   （dump: Window::SetFocusElement → focusedElement_->IsTextInput()）。
        if (Window* current = GetWindow()) {
            if (!parent || parent->GetWindow() != current) {
                current->ForgetElement(this);
            }
        }
        parent_ = parent;
        // 挂到已属于某窗口的父级时，立即把自己的子树也归属到该窗口；
        // 若父级尚未挂载，则等父级挂载时由 AttachWindowRecursive 统一传播。
        AttachWindowRecursive(parent ? parent->GetWindow() : nullptr);
    }
    inline void UIElement::ReleaseFocusInSubtree() {
        if (Window* w = GetWindow()) {
            for (UIElement* f = w->GetFocusedElement(); f; f = f->GetParent()) {
                if (f == this) {
                    w->FocusElement(nullptr);
                    return;
                }
            }
        }
    }
    inline void PageHost::SyncPages() {
        MarkChildrenDirty();
        const int inputIndex = animating_ ? toIndex_ : currentIndex_;
        Page* inputPage = inputIndex >= 0 && inputIndex < (int)pages_.size()
            ? pages_[(size_t)inputIndex].get() : nullptr;
        for (size_t i = 0; i < pages_.size(); ++i) {
            if (!pages_[i]) continue;
            const bool shown = (int)i == inputIndex ||
                (animating_ && (int)i == fromIndex_);
            pages_[i]->SetVisibleNoInvalidate(shown);
        }
        if (Window* w = GetWindow()) {
            for (UIElement* e = w->GetFocusedElement(); e; e = e->GetParent()) {
                if (e->GetParent() != this) continue;
                if (e != inputPage) w->FocusElement(nullptr);
                break;
            }
        }
    }
    inline std::unique_lock<std::recursive_mutex> UIElement::GuardRender() const {
        if (Window* w = GetWindow()) return w->LockRender();
        return std::unique_lock<std::recursive_mutex>();
    }
    inline void UIElement::InvalidateLayout() {
        // measureDirty_ 冒泡到根（父需读子新 desiredSize，C1 正确）；
        // selfArrangeDirty_ 只置自身；祖先只标 subtreeDirty_（"子树有脏"），不再把自身重排语义污染给祖先。
        measureDirty_ = true; selfArrangeDirty_ = true;
        for (UIElement* p = parent_; p; p = p->parent_) { p->measureDirty_ = true; p->subtreeDirty_ = true; }
        if (Window* w = GetWindow()) w->MarkLayoutInvalidated();
        else UIZSignals::LayoutInvalidated(nullptr);
    }

    namespace detail {
        // ============================================================================
        // RenderHost —— 独立渲染线程（架构 B）
        //   UI 线程标脏 → RequestFrame(SetEvent)；render 线程被唤醒后对本批"需要帧"的窗口调
        //   Window::RenderOnThread()（DC 操作在 renderLock_ 内、DwmFlush 节拍在锁外）。
        //   空闲时 WaitForSingleObject(wakeEvent) 阻塞，不烧 CPU。
        //   实验已验证：跨 DC 的 ID2D1Bitmap 共享成立；classic DComp 的 Present1(1) 不阻塞 → 需显式节拍。
        // ============================================================================
        class RenderHost {
        public:
            enum class DeviceState { Ok, Lost, Rebuilding };

            void Start() {
                if (thread_.joinable()) return;
                wake_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
                quit_.store(false);
                state_.store(DeviceState::Ok);
                thread_ = std::thread([this] { ThreadMain(); });
            }
            void Stop() {
                if (!thread_.joinable()) return;
                quit_.store(true);
                if (wake_) SetEvent(wake_);
                thread_.join();
                if (wake_) { CloseHandle(wake_); wake_ = nullptr; }
            }
            void RequestFrame(Window* w) {
                if (!w || !w->live_) return;
                { std::lock_guard<std::mutex> lk(mutex_); dirty_.push_back({ w, w->live_ }); }
                if (wake_) SetEvent(wake_);
            }
            DeviceState State() const { return state_.load(); }
            void SetState(DeviceState s) { state_.store(s); }

        private:
            void ThreadMain() {
                while (!quit_.load()) {
                    WaitForSingleObject(wake_, INFINITE);   // 无帧请求就真睡（不空转、不轮询）
                    std::vector<Job> batch;
                    { std::lock_guard<std::mutex> lk(mutex_); batch.swap(dirty_); }
                    if (quit_.load()) break;
                    if (state_.load() != DeviceState::Ok) continue;   // Lost/Rebuilding 期间不出帧
                    for (auto& job : batch) {
                        auto live = job.live;   // job.live 独立于 Window 内存：窗口销毁后这里仍可安全读
                        if (!live || !live->alive.load(std::memory_order_seq_cst)) continue;
                        live->inFlight.fetch_add(1, std::memory_order_seq_cst);   // pin 住：析构会等它归零
                        // pin 后二次确认：若期间析构已置 alive=false，则跳过（析构正等这把 inFlight 归零）
                        if (live->alive.load(std::memory_order_seq_cst)) {
                            bool rendered = job.w->RenderOnThread();
                            job.w->ContinueFrame();
                            job.w->EndRenderRequest(rendered);
                        }
                        {
                            std::lock_guard<std::mutex> lk(live->m);
                            live->inFlight.fetch_sub(1, std::memory_order_seq_cst);
                        }
                        live->cv.notify_all();
                    }
                }
            }
            // 批处理项：持裸 Window* + 独立的生存令牌 shared_ptr（不随窗口内存释放而失效）
            struct Job { Window* w; std::shared_ptr<Window::RenderLiveness> live; };
            HANDLE wake_ = nullptr;
            std::thread thread_;
            std::atomic<bool> quit_{ false };
            std::atomic<DeviceState> state_{ DeviceState::Ok };
            std::mutex mutex_;
            std::vector<Job> dirty_;
        };

        // AppCore 的 render host 钩子（定义在 RenderHost 之后）
        inline void AppCore::StartRenderHost() {
            if (!renderHost_) renderHost_ = new RenderHost();
            renderHost_->Start();
        }
        inline void AppCore::StopRenderHost() {
            if (renderHost_) { renderHost_->Stop(); delete renderHost_; renderHost_ = nullptr; }
        }
        inline void AppCore::RequestRender(Window* w) {
            if (renderHost_) renderHost_->RequestFrame(w);
        }
        inline void AppCore::SetRenderHostPaused(bool paused) {
            if (renderHost_) renderHost_->SetState(paused ? RenderHost::DeviceState::Rebuilding : RenderHost::DeviceState::Ok);
        }
    }

    // ============================================================================
    // MenuWindowBase —— 弹出层基类（继承 Window，走 DComp 共享设备）
    //   只负责弹出层的“系统/底层交互”：无系统边框/阴影/圆角、不抢焦点、不占任务栏、置顶；
    //   按屏幕坐标弹出、渐显、点外/Esc 关闭、整棵弹出层树关闭。不含任何“菜单项”概念，
    //   因此用户可继承它做自定义浮层（flyout / 自定义面板）。
    // ============================================================================
    class MenuWindowBase : public Window {
    public:
        // Escape hatches for menu-specific presentation policy.
        inline static bool UseNonBlockingPresent = true;
        inline static bool UseFramePacing = true;
        MenuWindowBase() = default;
        ~MenuWindowBase() {
            if (!parent_ && detail::g_activeMenu == this) detail::g_activeMenu = nullptr;   // 析构清全局登记，防悬垂
        }

        // 以弹出层创建：width/height 为 DIP 的“内容尺寸”（窗口另加阴影边距）
        bool CreatePopup(int widthDip, int heightDip, int screenX, int screenY) {
            contentWidthDip_ = widthDip; contentHeightDip_ = heightDip;
            AdjustToWorkArea(screenX, screenY);
            screenX_ = screenX; screenY_ = screenY;
            SetBackdrop(Backdrop::None, 0x00000000);
            SetContentOpacity(1.0f);
            bool ok = Window::Create(widthDip + shadowDip_ * 2, heightDip + shadowDip_ * 2, L"");
            if (ok) {
                // Menus are short-lived but input-critical. Do not block the UI
                // thread in Present; pace hover animation by the monitor clock.
                if (UseNonBlockingPresent) SetNonBlockingPresent(true);
                if (UseFramePacing) SetDisplayFramePacing(true);
            }
            return ok;
        }

        // 在屏幕 (screenX,screenY)（内容左上角）处弹出
        void ShowAtPoint(int screenX, int screenY) {
            AdjustToWorkArea(screenX, screenY);            // 按工作区避让
            screenX_ = screenX; screenY_ = screenY;
            HWND h = GetHwnd();
            if (h) SetWindowPos(h, HWND_TOPMOST, screenX - shadowDip_, screenY - shadowDip_, 0, 0,
                                SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            ShowNoActivate();
            if (!parent_) detail::g_activeMenu = this;   // 根弹出层登记，供窗口转发键盘
            // 淡入：由菜单窗口的 WM_TIMER(animTimerId_) 每 10ms 推进透明度。
            // 注意：菜单窗口自身的 WM_PAINT 在"主窗口有持续动画"时可能被压后，所以这里先同步画一帧把内容渲染好；
            // 之后淡入只改 DComp 透明度，不需要重绘。（WM_TIMER 已不再被 present 循环饿死。）
            SetContentOpacity(0.0f);
            if (h) RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
            StartFade();
            openedTick_ = GetTickCount();
            prevLButtonDown_ = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;   // 记录开菜单瞬间左键的真实状态（右键弹菜单时通常为松开）
            if (standalone_ && h) SetTimer(h, kPollTimerId, 30, nullptr);
        }
        void Hide() {
            StopFade();
            HWND h = GetHwnd();
            if (h) { KillTimer(h, kPollTimerId); ShowWindow(h, SW_HIDE); }
            if (childPopup_) childPopup_->Hide();
        }
        void CloseAll() {
            if (!parent_ && detail::g_activeMenu == this) detail::g_activeMenu = nullptr;
            OnPopupClosed();
            StopFade();
            HWND h = GetHwnd();
            if (h) { KillTimer(h, kPollTimerId); DestroyWindow(h); }   // 只销毁 HWND
            if (childPopup_) childPopup_->CloseAll();                  // 递归关闭子窗口 HWND（不在此析构对象）
            // 对象本身由持有者(shared_ptr / unique_ptr)在本消息处理之外析构，
            // 避免“在窗口自身消息处理中把 this 析构掉”导致卡死/崩溃。
        }
        void SetStandalone(bool on) { standalone_ = on; }
        MenuWindowBase* ParentPopup() const { return parent_; }
        MenuWindowBase* ChildPopup() const { return childPopup_.get(); }
        bool WasCreated() const { return created_; }   // CreatePopup 是否成功（供 Menu::ShowAt 判断，不静默失败）

        // 键盘转发（Base 默认不处理；MenuWindow 覆盖）
        virtual bool OnMenuKeyDown(int vk) { (void)vk; return false; }
        virtual void OnPopupClosed() {}   // 弹出层关闭（派生类覆盖，用于回调持有者）

        // 屏幕点是否在“本弹出层 + 其子弹出层”的窗口矩形内（供主窗口判断“只有点菜单外才关菜单”）
        bool IsPointInPopupTree(POINT ptScreen) {
            HWND h = GetHwnd();
            if (h) {
                RECT rc; GetWindowRect(h, &rc);
                int s = MulDiv(shadowDip_, (int)GetDpiScale(), 96);   // 用"内容"矩形（去掉阴影外扩），避免把阴影带当成菜单内
                RECT content = { rc.left + s, rc.top + s, rc.right - s, rc.bottom - s };
                if (PtInRect(&content, ptScreen)) return true;
            }
            if (childPopup_ && childPopup_->IsPointInPopupTree(ptScreen)) return true;
            return false;
        }

    protected:
        // ---- Window 底层配置：弹出层 ----
        DWORD GetCreateStyle()   const override { return WS_POPUP; }
        DWORD GetCreateExStyle() const override {
            return WS_EX_NOREDIRECTIONBITMAP | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST;
        }
        void GetCreatePos(int& x, int& y) const override { x = screenX_ - shadowDip_; y = screenY_ - shadowDip_; }
        bool WantDwmChrome() const override { return false; }
        bool WantBackdrop()  const override { return false; }

        bool OnWindowTimer(int id) override {
            if (id == (int)animTimerId_) {
                if (!animating_) { HWND h = GetHwnd(); if (h) KillTimer(h, animTimerId_); return true; }
                fade_ += 0.18f;
                if (fade_ >= 1.0f) { fade_ = 1.0f; animating_ = false; HWND h = GetHwnd(); if (h) KillTimer(h, animTimerId_); }
                SetContentOpacity(fade_);
                return true;
            }
            if (id == (int)kPollTimerId) {
                if (!standalone_) return true;
                if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) { CloseAll(); return true; }
                bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
                if (GetTickCount() - openedTick_ < 250) { prevLButtonDown_ = down; return true; }
                if (down && !prevLButtonDown_) {
                    POINT pt; GetCursorPos(&pt);
                    if (!IsPointInPopupTree(pt)) { CloseAll(); return true; }
                }
                prevLButtonDown_ = down;
                return true;
            }
            return OnPopupTimer(id);
        }
        virtual bool OnPopupTimer(int id) { (void)id; return false; }

        void StartFade() { animating_ = true; fade_ = 0.0f; HWND h = GetHwnd(); if (h) SetTimer(h, animTimerId_, 10, nullptr); }
        void StopFade() { animating_ = false; HWND h = GetHwnd(); if (h) KillTimer(h, animTimerId_); }
        void SetChildPopup(std::unique_ptr<MenuWindowBase> c) {
            if (childPopup_) { childPopup_->CloseAll(); childPopup_.reset(); }
            childPopup_ = std::move(c);
            if (childPopup_) childPopup_->parent_ = this;
        }
        // 按“内容”尺寸把 (x,y) 夹到当前显示器工作区内（避免弹出到屏幕外）
        void AdjustToWorkArea(int& x, int& y) const {
            int dpi = (int)GetDpiScale();
            int cw = MulDiv(contentWidthDip_, dpi, 96);
            int ch = MulDiv(contentHeightDip_, dpi, 96);
            POINT pt = { x, y };
            HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi = { sizeof(MONITORINFO) };
            RECT wa;
            if (GetMonitorInfoW(mon, &mi)) wa = mi.rcWork;
            else SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
            if (x + cw > wa.right) x = wa.right - cw;
            if (y + ch > wa.bottom) y = wa.bottom - ch;
            if (x < wa.left) x = wa.left;
            if (y < wa.top) y = wa.top;
        }
        int  ShadowDip() const { return shadowDip_; }
        int  ContentWidthDip()  const { return contentWidthDip_; }
        int  ContentHeightDip() const { return contentHeightDip_; }
        int  PopupDpi() const { return (int)GetDpiScale(); }
        static constexpr UINT_PTR kAnimTimerId = 4;
        static constexpr UINT_PTR kPollTimerId = 6;

        int contentWidthDip_ = 0, contentHeightDip_ = 0;
        bool created_ = false;   // CreatePopup 是否成功
        int screenX_ = 0, screenY_ = 0;
        int shadowDip_ = 10;
        bool standalone_ = false;
        bool animating_ = false;
        float fade_ = 1.0f;
        DWORD openedTick_ = 0;
        bool prevLButtonDown_ = true;

        std::unique_ptr<MenuWindowBase> childPopup_;
        MenuWindowBase* parent_ = nullptr;

    private:
        static constexpr UINT_PTR animTimerId_ = 4;
    };

    // ============================================================================
    // MenuWindow —— 菜单弹出层（继承 MenuWindowBase）：绘制菜单项 + 提供菜单相关接口
    // ============================================================================
    class MenuWindow : public MenuWindowBase {
    public:
        void OnPopupClosed() override { if (menu_ && menu_->onClosed) menu_->onClosed(); }   // 关闭时通知持有者（如 MenuBar）
        MenuWindow(std::shared_ptr<Menu> menu, HWND ownerHwnd, int x, int y) : menu_(menu) {
            ownerHwnd_ = ownerHwnd;
            EnsureTextFormats();          // 先建文本格式，量宽才准确（否则窗口过窄、文字被裁）
            CalculateWindowSizeDip();
            bool ok = CreatePopup(windowWidthDip_, windowHeightDip_, x, y);
            created_ = ok && (GetHwnd() != nullptr);   // 记录创建结果，供 Menu::ShowAt 判断，不静默失败
#ifdef ZufyUI_DEBUG
            {
                wchar_t b[160];
                swprintf(b, 160, L"[ZufyUI] MenuWindow ctor: CreatePopup=%d hwnd=%p lastErr=%lu\n",
                         ok ? 1 : 0, (void*)GetHwnd(), (unsigned long)GetLastError());
                ZufyUI_DEBUG_LOG_W(b);
            }
#endif
        }

        // 注意：函数内 static 的析构顺序取决于首次进入点；若在 AppCore 析构之后才清空最后一个 standalone 菜单会有顺序风险。
        static std::shared_ptr<MenuWindow>& StandaloneHolder() {
            static auto* s = new std::shared_ptr<MenuWindow>();
            return *s;
        }

        bool OnMenuKeyDown(int vk) override {
            if (!GetHwnd() || !menu_) return false;
            if (vk == VK_ESCAPE) { MenuWindow* r = this; while (r->parentMenu_) r = r->parentMenu_; r->CloseAll(); return true; }
            auto firstChildOf = [&](int top) {
                if (top < 0 || top >= (int)menu_->items.size()) return -1;
                auto& it = menu_->items[(size_t)top];
                if (it->type != MenuItem::Type::Row) return -1;
                for (int c = 0; c < (int)it->children.size(); ++c)
                    if (it->children[(size_t)c] && it->children[(size_t)c]->type != MenuItem::Type::Separator &&
                        it->children[(size_t)c]->enabled) return c;
                return -1;
            };
            auto activateDefault = [&]() {
                for (int i = 0; i < (int)menu_->items.size(); ++i) {
                    auto& it = menu_->items[(size_t)i];
                    if (!it || it->type == MenuItem::Type::Separator) continue;
                    if (it->type == MenuItem::Type::Row) {
                        for (int c = 0; c < (int)it->children.size(); ++c)
                            if (it->children[(size_t)c] && it->children[(size_t)c]->isDefault && it->children[(size_t)c]->enabled) {
                                ActivateItem(i, c); return true;
                            }
                    }
                    else if (it->isDefault && it->enabled) { ActivateItem(i); return true; }
                }
                return false;
            };
            if (vk == VK_RETURN) {
                if (hoveredIndex_ >= 0) ActivateItem(hoveredIndex_, hoveredChild_);
                else activateDefault();
                return true;
            }
            if (vk == VK_UP || vk == VK_DOWN || vk == VK_HOME || vk == VK_END) {
                const int n = (int)menu_->items.size();
                if (n == 0) return true;
                auto focus = [&](int i) {
                    auto& it = menu_->items[(size_t)i];
                    if (!it || it->type == MenuItem::Type::Separator) return false;
                    if (it->type == MenuItem::Type::Row) {
                        int c = firstChildOf(i);
                        if (c < 0) return false;
                        hoveredIndex_ = i;
                        hoveredChild_ = (hoveredChild_ >= 0 && hoveredChild_ < (int)it->children.size()
                            && it->children[(size_t)hoveredChild_] &&
                            it->children[(size_t)hoveredChild_]->type != MenuItem::Type::Separator &&
                            it->children[(size_t)hoveredChild_]->enabled)
                            ? hoveredChild_ : c;
                    }
                    else if (it->enabled) { hoveredIndex_ = i; hoveredChild_ = -1; }
                    else return false;
                    return true;
                };
                if (vk == VK_HOME || vk == VK_END) {
                    const int step = (vk == VK_HOME) ? 1 : -1;
                    for (int i = (vk == VK_HOME) ? 0 : n - 1; i >= 0 && i < n; i += step) {
                        if (focus(i)) break;
                    }
                }
                else {
                    int i = hoveredIndex_;
                    const int step = (vk == VK_UP) ? -1 : 1;
                    for (int k = 0; k < n; ++k) {
                        i += step;
                        if (i < 0) i = n - 1; else if (i >= n) i = 0;
                        if (focus(i)) break;
                    }
                }
                InvalidateRect(GetHwnd(), nullptr, FALSE);
                return true;
            }
            if (vk == VK_LEFT || vk == VK_RIGHT) {
                const bool right = (vk == VK_RIGHT);
                if (hoveredIndex_ >= 0 && hoveredIndex_ < (int)menu_->items.size()) {
                    auto& top = menu_->items[(size_t)hoveredIndex_];
                    if (top->type == MenuItem::Type::Row && hoveredChild_ >= 0) {
                        const int step = right ? 1 : -1;
                        int next = hoveredChild_;
                        for (int k = 0; k < (int)top->children.size(); ++k) {
                            next += step;
                            if (next < 0 || next >= (int)top->children.size()) break;
                            auto& child = top->children[(size_t)next];
                            if (!child || child->type == MenuItem::Type::Separator || !child->enabled) continue;
                            hoveredChild_ = next;
                            InvalidateRect(GetHwnd(), nullptr, FALSE);
                            return true;
                        }
                        if (right) { OpenSubmenu(hoveredIndex_, hoveredChild_); return true; }
                    }
                    else if (right && top->type == MenuItem::Type::Submenu) {
                        OpenSubmenu(hoveredIndex_);
                        return true;
                    }
                }
                if (!right) { if (MenuWindow* p = ParentMenu()) { p->CloseChildMenu(); return true; } }
                return false;
            }
            int child = -1;
            int idx = MatchShortcut(vk, &child);
            if (idx >= 0) { ActivateItem(idx, child); return true; }
            return false;
        }

    protected:
        void RenderContent(ID2D1DeviceContext* rt) override { DrawMenuBody(rt); }

        bool OnWindowMessage(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* result) override {
            (void)result;
            switch (msg) {
            case WM_MOUSEMOVE:   OnMenuMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)); return true;
            case WM_MOUSELEAVE:  OnMenuMouseLeave(); return true;
            case WM_LBUTTONDOWN: OnMenuMouseDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)); return true;
            case WM_LBUTTONUP:   OnMenuMouseUp(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)); return true;
            case WM_CAPTURECHANGED: pressedIndex_ = pressedChild_ = -1; return true;
            default: break;
            }
            return false;
        }
        bool OnPopupTimer(int id) override {
            if (id == (int)kSubmenuTimerId) {
                KillTimer(GetHwnd(), kSubmenuTimerId);
                if (submenuPendingIndex_ >= 0) {
                    OpenSubmenu(submenuPendingIndex_, submenuPendingChild_);
                    submenuPendingIndex_ = submenuPendingChild_ = -1;
                }
                return true;
            }
            if (id == (int)kSubmenuHideTimerId) {   // 鼠标离开子菜单项后：不在弹出层树内则收起子菜单
                if (GetHwnd()) KillTimer(GetHwnd(), kSubmenuHideTimerId);
                POINT pt; GetCursorPos(&pt);
                if (!IsPointInPopupTree(pt)) CloseChildMenu();
                else if (GetHwnd()) SetTimer(GetHwnd(), kSubmenuHideTimerId, kSubmenuHideDelayMs, nullptr);
                return true;
            }
            return false;
        }

    private:
        static constexpr UINT_PTR kSubmenuTimerId = 1;
        static constexpr UINT_PTR kSubmenuHideTimerId = 3;
        static constexpr int kSubmenuDelayMs = 300;
        static constexpr int kSubmenuHideDelayMs = 300;

        MenuWindow* ParentMenu() const { return static_cast<MenuWindow*>(ParentPopup()); }
        void CloseChildMenu() {
            if (MenuWindowBase* c = ChildPopup()) c->CloseAll();
            SetChildPopup(nullptr);
        }
        int  Dpi() const { return PopupDpi(); }
        int  ShadowPx() const { return MulDiv(ShadowDip(), Dpi(), 96); }
        HWND H() const { return GetHwnd(); }

        struct CellLayout { int top = -1; int child = -1; D2D1_RECT_F rect{}; };
        struct RowLayout { int top = -1; float y = 0.0f, h = 0.0f; std::vector<D2D1_RECT_F> cells; };
        std::vector<RowLayout> rows_;

        float TextWidthFor(const std::wstring& text, IDWriteTextFormat* fmt) const {
            if (!fmt || text.empty() || !sharedDWriteFactory_) return text.empty() ? 0.0f : 8.0f;
            ComPtr<IDWriteTextLayout> layout;
            if (FAILED(sharedDWriteFactory_->CreateTextLayout(text.c_str(), (UINT32)text.length(),
                    fmt, 10000.0f, 10000.0f, &layout)) || !layout) return 8.0f;
            DWRITE_TEXT_METRICS m{};
            layout->GetMetrics(&m);
            return m.width;
        }

        float RowHeightFor(const MenuItem& row) const {
            const auto& o = row.rowOptions;
            float h = (o.layout == MenuRowLayout::IconTop ? o.iconTopHeight : o.inlineHeight);
            return max(24.0f, h);
        }

        static float RowDividerWidth() { return 10.0f; }
        float CellContentWidth(const MenuItem& child) const {
            if (child.type == MenuItem::Type::Separator) return RowDividerWidth();
            float tw = TextWidthFor(child.text, textFormat_);
            return tw + (child.icon ? 26.0f : 0.0f)
                + (child.type == MenuItem::Type::Submenu ? arrowWidthDip_ : 0.0f);
        }

        float RowDesiredWidth(const MenuItem& row) const {
            if (row.children.empty()) return 0.0f;
            const auto& o = row.rowOptions;
            float total = 0.0f;
            for (const auto& c : row.children) {
                if (!c) continue;
                if (c->type == MenuItem::Type::Separator) total += RowDividerWidth();
                else total += clamp(CellContentWidth(*c), o.minItemWidth, o.maxItemWidth);
            }
            total += max(0.0f, o.gap) * max(0.0f, (float)row.children.size() - 1.0f);
            return total;
        }

        void BuildLayout() {
            rows_.clear();
            float y = (float)paddingDip_;
            const float itemLeft = (float)paddingDip_ + 2.0f;
            const float itemWidth = max(1.0f, (float)windowWidthDip_ - itemLeft - (float)paddingDip_ - 2.0f);
            const float rowInner = max(1.0f, (float)windowWidthDip_ - itemLeft - (float)paddingDip_ - 2.0f);
            for (int i = 0; i < (int)menu_->items.size(); ++i) {
                auto& item = menu_->items[i];
                if (!item) continue;
                if (item->type == MenuItem::Type::Separator) { y += separatorHeightDip_; continue; }
                RowLayout row;
                row.top = i;
                row.y = y;
                if (item->type == MenuItem::Type::Row && !item->children.empty()) {
                    row.h = RowHeightFor(*item);
                    const int n = (int)item->children.size();
                    const float gap = max(0.0f, item->rowOptions.gap);
                    const float dividerWidth = RowDividerWidth();
                    std::vector<float> widths((size_t)n, 0.0f);
                    int sepCount = 0, normalCount = 0;
                    float normalSum = 0.0f;
                    for (int c = 0; c < n; ++c) {
                        auto& child = item->children[(size_t)c];
                        if (!child) continue;
                        if (child->type == MenuItem::Type::Separator) {
                            widths[(size_t)c] = dividerWidth;
                            ++sepCount;
                        }
                        else {
                            widths[(size_t)c] = clamp(CellContentWidth(*child),
                                                      item->rowOptions.minItemWidth, item->rowOptions.maxItemWidth);
                            normalSum += widths[(size_t)c];
                            ++normalCount;
                        }
                    }
                    const float gaps = gap * (float)max(0, n - 1);
                    const float sepTotal = dividerWidth * (float)sepCount;
                    const float normalRoom = max(0.0f, rowInner - gaps - sepTotal);
                    if (item->rowOptions.width == MenuRowWidth::Equal && normalCount > 0) {
                        float each = normalRoom / (float)normalCount;
                        for (int c = 0; c < n; ++c)
                            if (item->children[(size_t)c] && item->children[(size_t)c]->type != MenuItem::Type::Separator)
                                widths[(size_t)c] = each;
                        normalSum = each * (float)normalCount;
                    }
                    else if (normalCount > 0 && normalSum < normalRoom) {
                        float extra = (normalRoom - normalSum) / (float)normalCount;
                        for (int c = 0; c < n; ++c)
                            if (item->children[(size_t)c] && item->children[(size_t)c]->type != MenuItem::Type::Separator)
                                widths[(size_t)c] += extra;
                        normalSum = normalRoom;
                    }
                    else if (normalCount > 0 && normalSum > normalRoom && normalSum > 0.0f) {
                        float scale = normalRoom / normalSum;
                        for (int c = 0; c < n; ++c)
                            if (item->children[(size_t)c] && item->children[(size_t)c]->type != MenuItem::Type::Separator)
                                widths[(size_t)c] *= scale;
                    }
                    float x = itemLeft;
                    row.cells.resize((size_t)n);
                    for (int c = 0; c < n; ++c) {
                        float w = widths[(size_t)c];
                        row.cells[(size_t)c] = D2D1::RectF(x, y, x + w, y + row.h);
                        x += w + gap;
                    }
                }
                else {
                    row.h = (float)itemHeightDip_;
                    row.cells.push_back(D2D1::RectF(itemLeft, y, itemLeft + itemWidth, y + row.h));
                }
                rows_.push_back(std::move(row));
                y += rows_.back().h;
            }
            windowHeightDip_ = max(34, (int)ceil(y + paddingDip_));
        }

        void CalculateWindowSizeDip() {
            EnsureTextFormats();
            float maxTextWidth = 0.0f, maxShortcutWidth = 0.0f, maxRowWidth = 0.0f;
            bool hasCheck = false;
            for (auto& item : menu_->items) {
                if (!item || item->type == MenuItem::Type::Separator) continue;
                if (item->type == MenuItem::Type::Row) {
                    maxRowWidth = max(maxRowWidth, RowDesiredWidth(*item));
                    continue;
                }
                if (item->checkable) hasCheck = true;
                float w = TextWidthFor(item->text, textFormat_);
                if (item->icon) w += 26.0f;
                if (item->type == MenuItem::Type::Submenu) w += arrowWidthDip_;
                maxTextWidth = max(maxTextWidth, w);
                if (!item->shortcut.empty())
                    maxShortcutWidth = max(maxShortcutWidth, TextWidthFor(item->shortcut, shortcutFormat_));
            }
            checkWidthDip_ = hasCheck ? 33 : 0;
            float normalWidth = (float)paddingDip_ * 2 + checkWidthDip_ + maxTextWidth
                + (maxShortcutWidth > 0 ? maxShortcutWidth + 28 : 0) + 24;
            windowWidthDip_ = max(60, (int)ceil(max(normalWidth, maxRowWidth + paddingDip_ * 2 + 4)));
            BuildLayout();
        }

        void EnsureBrushes(ID2D1RenderTarget* rt) {
            const Theme& th = ThemeManager::AppTheme();   // 菜单主题跟随应用主题
            if (!bgBrush_) rt->CreateSolidColorBrush(th.Get(ThemeRole::Surface).ToD2D(), &bgBrush_);
            if (!hoverBrush_) rt->CreateSolidColorBrush(th.Get(ThemeRole::ControlHover).ToD2D(), &hoverBrush_);
            if (!textBrush_) rt->CreateSolidColorBrush(th.Get(ThemeRole::Text).ToD2D(), &textBrush_);
            if (!separatorBrush_) rt->CreateSolidColorBrush(th.Get(ThemeRole::Divider).ToD2D(), &separatorBrush_);
            if (!shadowBrush_) rt->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0.03f), &shadowBrush_);
            if (!roundStroke_) {
                ID2D1Factory* f = nullptr; rt->GetFactory(&f);   // GetFactory 会 AddRef
                if (f) {
                    D2D1_STROKE_STYLE_PROPERTIES sp = D2D1::StrokeStyleProperties(
                        D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                        D2D1_LINE_JOIN_ROUND, 1.0f, D2D1_DASH_STYLE_SOLID, 0.0f);
                    f->CreateStrokeStyle(sp, nullptr, 0, &roundStroke_);
                    f->Release();   // 与 GetFactory 的 AddRef 配对（原来漏了 → 每次菜单漏一个 factory 引用）
                }
            }
        }

        void DrawMenuBody(ID2D1RenderTarget* rt) {
            if (!rt) return;
            EnsureTextFormats();
            EnsureBrushes(rt);
            // 柔阴影（内容外扩）
            if (shadowBrush_) {
                float sd = (float)ShadowDip();
                D2D1_RECT_F body = D2D1::RectF(sd, sd, sd + (float)windowWidthDip_, sd + (float)windowHeightDip_);
                int steps = 6; float maxE = sd - 3.0f; if (maxE < 1.0f) maxE = 1.0f;
                for (int i = steps; i >= 1; --i) {
                    float e = (float)i * (maxE / (float)steps);
                    shadowBrush_->SetColor(D2D1::ColorF(0, 0, 0, 0.03f));
                    rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(body.left - e, body.top - e, body.right + e, body.bottom + e),
                        cornerRadiusDip_ + e, cornerRadiusDip_ + e), shadowBrush_);
                }
            }
            D2D1::Matrix3x2F old; rt->GetTransform(&old);
            rt->SetTransform(D2D1::Matrix3x2F::Translation((FLOAT)ShadowDip(), (FLOAT)ShadowDip()) * old);
            DrawMenu(rt);
            rt->SetTransform(old);
        }

        void DrawCellIcon(ID2D1RenderTarget* rt, MenuItem& item, const D2D1_RECT_F& slot) {
            if (!item.icon) return;
            float w = max(1.0f, slot.right - slot.left);
            float h = max(1.0f, slot.bottom - slot.top);
            item.icon->DrawAsIcon(rt, Rect(slot.left, slot.top, w, h));
        }

        void DrawMenuText(ID2D1RenderTarget* rt, const std::wstring& text, IDWriteTextFormat* fmt,
                          const D2D1_RECT_F& rect, Color color, bool center, bool trim) {
            if (!rt || text.empty() || !fmt || rect.right <= rect.left || rect.bottom <= rect.top) return;
            if (!textBrush_) rt->CreateSolidColorBrush(color.ToD2D(), &textBrush_);
            else textBrush_->SetColor(color.ToD2D());
            if (!textBrush_) return;
            if (!sharedDWriteFactory_) { rt->DrawText(text.c_str(), (UINT32)text.length(), fmt, rect, textBrush_); return; }
            ComPtr<IDWriteTextLayout> layout;
            if (FAILED(sharedDWriteFactory_->CreateTextLayout(text.c_str(), (UINT32)text.length(), fmt,
                    max(1.0f, rect.right - rect.left), max(1.0f, rect.bottom - rect.top), &layout)) || !layout) {
                rt->DrawText(text.c_str(), (UINT32)text.length(), fmt, rect, textBrush_);
                return;
            }
            layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            layout->SetTextAlignment(center ? DWRITE_TEXT_ALIGNMENT_CENTER : DWRITE_TEXT_ALIGNMENT_LEADING);
            layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            if (trim) {
                ComPtr<IDWriteInlineObject> ellipsis;
                if (SUCCEEDED(sharedDWriteFactory_->CreateEllipsisTrimmingSign(fmt, &ellipsis))) {
                    DWRITE_TRIMMING tm = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                    layout->SetTrimming(&tm, ellipsis.Get());
                }
            }
            rt->DrawTextLayout(D2D1::Point2F(Snap(rect.left), Snap(rect.top)), layout.Get(), textBrush_);
        }

        void DrawCell(ID2D1RenderTarget* rt, MenuItem& item, int top, int child,
                      const D2D1_RECT_F& cell, bool rowCell, bool iconTop, bool showShortcut = true) {
            if (!item.enabled) {
                // keep layout; colors below use disabled role
            }
            rt->PushAxisAlignedClip(cell, D2D1_ANTIALIAS_MODE_ALIASED);
            const Theme& th = GetTheme();
            StyleSnapshot cellDefaults;
            cellDefaults.values[StyleTokens::RowHoverFill] =
                StyleFill::Solid(th.Get(ThemeRole::ControlHover));
            cellDefaults.values[StyleTokens::BackgroundFillPressed] =
                StyleFill::Solid(th.Get(ThemeRole::ControlPressed));
            cellDefaults.values[StyleTokens::RowSelectedFill] =
                StyleFill::Solid(th.Get(ThemeRole::Selection));
            cellDefaults.values[StyleTokens::TextColor] = th.Get(ThemeRole::Text);
            cellDefaults.values[StyleTokens::TextColorSelected] =
                th.Get(ThemeRole::Text);
            cellDefaults.values[StyleTokens::TextColorSecondary] =
                th.Get(ThemeRole::TextSecondary);
            cellDefaults.values[StyleTokens::TextColorDisabled] = th.Get(ThemeRole::TextDisabled);
            cellDefaults.values[StyleTokens::IndicatorFill] =
                th.Get(ThemeRole::Accent);
            cellDefaults.values[StyleTokens::CheckFill] =
                th.Get(ThemeRole::Accent);
            cellDefaults.values[StyleTokens::CheckMarkColor] =
                th.Get(ThemeRole::TextOnAccent);
            cellDefaults.values[StyleTokens::GridLineColor] =
                th.Get(ThemeRole::Divider);
            cellDefaults.values[StyleTokens::CornerRadius] =
                StyleCorners(cornerRadiusDip_ * 0.6f);
            if (item.checked) cellDefaults.values[StyleTokens::RowSelectedFill] =
                StyleFill::Solid(th.Get(ThemeRole::Selection));
            if (item.bgColor && item.bgColor->a > 0.0f) {
                if (!itemBgBrush_) rt->CreateSolidColorBrush(item.bgColor->ToD2D(), &itemBgBrush_);
                else itemBgBrush_->SetColor(item.bgColor->ToD2D());
                if (itemBgBrush_) rt->FillRoundedRectangle(
                    D2D1::RoundedRect(cell, cornerRadiusDip_ * 0.6f, cornerRadiusDip_ * 0.6f), itemBgBrush_);
            }
            const bool hover = item.enabled && (top == hoveredIndex_ && child == hoveredChild_);
            const bool pressed = item.enabled && (top == pressedIndex_ && child == pressedChild_);
            StyleState itemState = StyleState::Normal;
            if (item.checked) itemState |= StyleState::Selected | StyleState::Checked;
            if (hover) itemState |= StyleState::Hover;
            if (pressed) itemState |= StyleState::Pressed;
            if (!item.enabled) itemState |= StyleState::Disabled;
            StyleSnapshot cellStyle = ResolveStyle(
                nullptr, L"item", itemState, cellDefaults, top, child, L"Menu");
            if (hover || pressed || item.checked) {
                StyleFill fill = StyleFill::None();
                if (pressed) {
                    fill = cellStyle.GetFill(StyleTokens::BackgroundFillPressed,
                        StyleFill::Solid(th.Get(ThemeRole::ControlPressed)));
                }
                else if (hover) {
                    fill = cellStyle.GetFill(StyleTokens::RowHoverFill,
                        StyleFill::Solid(th.Get(ThemeRole::ControlHover)));
                }
                else if (item.checked) {
                    fill = cellStyle.GetFill(StyleTokens::RowSelectedFill,
                        StyleFill::Solid(th.Get(ThemeRole::Selection)));
                }
                if (fill.kind != StyleFill::Kind::None) {
                    PaintStyleFill(rt,
                        Rect(cell.left, cell.top, cell.right - cell.left, cell.bottom - cell.top),
                        cellStyle.GetCorners(StyleTokens::CornerRadius,
                            StyleCorners(cornerRadiusDip_ * 0.6f)),
                        fill);
                }
            }

            float textRight = cell.right - 4.0f;
            float iconSize = rowCell ? rowIconSize_ : 18.0f;
            const bool check = !rowCell && item.checkable;
            if (item.icon) {
                Color tint = cellStyle.GetColor(
                    StyleTokens::TextColor, th.Get(ThemeRole::Text));
                if (item.textColor) tint = *item.textColor;
                else if (!item.enabled) tint = cellStyle.GetColor(
                    StyleTokens::TextColorDisabled, th.Get(ThemeRole::TextDisabled));
                else if (item.danger) tint = th.Get(ThemeRole::Danger);
                item.icon->SetIconTint(tint);
                item.icon->SetIconOpacity(item.enabled ? 1.0f : 0.45f);
            }
            if (check) {
                float cb = 15.0f, bx = (float)paddingDip_ + 10.0f;
                float by = (cell.top + cell.bottom - cb) * 0.5f;
                const Color accent = cellStyle.GetColor(
                    StyleTokens::IndicatorFill, th.Get(ThemeRole::Accent));
                if (item.radio) {
                    textBrush_->SetColor(accent.ToD2D());
                    rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(bx + cb * 0.5f, by + cb * 0.5f), cb * 0.46f, cb * 0.46f), textBrush_, 1.6f);
                    if (item.checked) rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(bx + cb * 0.5f, by + cb * 0.5f), cb * 0.22f, cb * 0.22f), textBrush_);
                }
                else if (item.checked) {
                    const Color checkFill = cellStyle.GetColor(
                        StyleTokens::CheckFill, accent);
                    textBrush_->SetColor(checkFill.ToD2D());
                    rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(bx, by, bx + cb, by + cb), cb * 0.28f, cb * 0.28f), textBrush_);
                    textBrush_->SetColor(cellStyle.GetColor(
                        StyleTokens::CheckMarkColor,
                        th.Get(ThemeRole::TextOnAccent)).ToD2D());
                    if (roundStroke_) {
                        float lw = max(1.6f, cb * 0.16f);
                        rt->DrawLine(D2D1::Point2F(bx + cb * 0.24f, by + cb * 0.52f), D2D1::Point2F(bx + cb * 0.43f, by + cb * 0.70f), textBrush_, lw, roundStroke_);
                        rt->DrawLine(D2D1::Point2F(bx + cb * 0.43f, by + cb * 0.70f), D2D1::Point2F(bx + cb * 0.76f, by + cb * 0.30f), textBrush_, lw, roundStroke_);
                    }
                }
            }
            float textX = cell.left + (rowCell ? 8.0f : (checkWidthDip_ > 0 ? (float)checkWidthDip_ : 14.0f));
            float textY = cell.top;
            float textH = cell.bottom - cell.top;
            if (item.icon) {
                float iw = iconSize, ih = iconSize;
                float ix = textX, iy = (cell.top + cell.bottom - ih) * 0.5f;
                if (rowCell && iconTop) {
                    iy = cell.top + 4.0f;
                    ix = (cell.left + cell.right - iw) * 0.5f;
                    textX = cell.left + 4.0f;
                    textY = iy + ih + 1.0f;
                    textH = max(8.0f, cell.bottom - textY - 2.0f);
                    textRight = cell.right - 4.0f;
                }
                else {
                    textX += iw + 6.0f;
                }
                DrawCellIcon(rt, item, D2D1::RectF(ix, iy, ix + iw, iy + ih));
            }
            else if (!rowCell) {
                textX += 4.0f;
            }
            if (item.type == MenuItem::Type::Submenu) textRight -= (rowCell ? 24.0f : arrowWidthDip_);
            if (!rowCell && showShortcut && !item.shortcut.empty()) textRight -= 104.0f;
            if (rowCell && showShortcut && !item.shortcut.empty()) textH = max(8.0f, textH - 12.0f);
            Color tcol = item.checked
                ? cellStyle.GetColor(StyleTokens::TextColorSelected,
                    cellStyle.GetColor(StyleTokens::TextColor,
                        th.Get(ThemeRole::Text)))
                : cellStyle.GetColor(StyleTokens::TextColor,
                    th.Get(ThemeRole::Text));
            if (item.textColor) tcol = *item.textColor;
            else if (!item.enabled) tcol = cellStyle.GetColor(
                StyleTokens::TextColorDisabled, th.Get(ThemeRole::TextDisabled));
            else if (item.danger) tcol = th.Get(ThemeRole::Danger);
            if (!item.text.empty()) {
                IDWriteTextFormat* tf = (item.isDefault && boldFormat_) ? boldFormat_ : textFormat_;
                DrawMenuText(rt, item.text, tf, D2D1::RectF(textX, textY, textRight, textY + textH),
                             tcol, rowCell && iconTop, true);
            }
            if (showShortcut && !item.shortcut.empty() && shortcutFormat_) {
                textBrush_->SetColor(cellStyle.GetColor(
                    StyleTokens::TextColorSecondary,
                    th.Get(ThemeRole::TextSecondary)).ToD2D());
                if (rowCell) {
                    rt->DrawText(item.shortcut.c_str(), (UINT32)item.shortcut.length(), shortcutFormat_,
                                 D2D1::RectF(cell.left + 8.0f, cell.bottom - 12.0f, cell.right - 4.0f, cell.bottom - 1.0f),
                                 textBrush_);
                }
                else {
                    rt->DrawText(item.shortcut.c_str(), (UINT32)item.shortcut.length(), shortcutFormat_,
                                 D2D1::RectF(cell.right - 108.0f, cell.top, cell.right - 8.0f, cell.bottom), textBrush_);
                }
            }
            if (!rowCell && item.type == MenuItem::Type::Submenu) {
                float ar = cell.right - 8;
                float acx = ar - arrowWidthDip_ / 2 + 2, acy = (cell.top + cell.bottom) * 0.5f;
                rt->DrawLine(D2D1::Point2F(acx - 3, acy - 5), D2D1::Point2F(acx - 3, acy + 5), textBrush_, 1.0f);
                rt->DrawLine(D2D1::Point2F(acx - 3, acy + 5), D2D1::Point2F(acx + 2, acy), textBrush_, 1.0f);
                rt->DrawLine(D2D1::Point2F(acx + 2, acy), D2D1::Point2F(acx - 3, acy - 5), textBrush_, 1.0f);
            }
            if (rowCell && item.type == MenuItem::Type::Submenu) {
                float ax = cell.right - 8.0f, ay = (cell.top + cell.bottom) * 0.5f;
                rt->DrawLine(D2D1::Point2F(ax - 5, ay), D2D1::Point2F(ax, ay - 4), textBrush_, 1.0f);
                rt->DrawLine(D2D1::Point2F(ax, ay - 4), D2D1::Point2F(ax, ay + 4), textBrush_, 1.0f);
                rt->DrawLine(D2D1::Point2F(ax, ay + 4), D2D1::Point2F(ax - 5, ay), textBrush_, 1.0f);
            }
            rt->PopAxisAlignedClip();
        }

        void DrawMenu(ID2D1RenderTarget* rt) {
            if (!rt || !bgBrush_ || !textFormat_) return;
            BuildLayout();
            const Theme& th = GetTheme();
            StyleSnapshot menuDefaults;
            menuDefaults.values[StyleTokens::BackgroundFill] =
                StyleFill::Solid(th.Get(ThemeRole::Surface));
            menuDefaults.values[StyleTokens::BorderColor] = th.Get(ThemeRole::Border);
            menuDefaults.values[StyleTokens::BorderWidth] = 1.0f;
            menuDefaults.values[StyleTokens::CornerRadius] = StyleCorners(cornerRadiusDip_);
            menuDefaults.values[StyleTokens::TextColor] = th.Get(ThemeRole::Text);
            menuDefaults.values[StyleTokens::TextColorSecondary] =
                th.Get(ThemeRole::TextSecondary);
            menuDefaults.values[StyleTokens::GridLineColor] =
                th.Get(ThemeRole::Divider);
            menuDefaults.values[StyleTokens::Opacity] = 1.0f;
            StyleSnapshot menuStyle = ResolveStyle(
                nullptr, L"root", StyleState::Normal, menuDefaults,
                -1, -1, L"Menu");
            const Rect menuBounds(0, 0, (float)windowWidthDip_, (float)windowHeightDip_);
            const StyleCorners menuCorners = menuStyle.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(cornerRadiusDip_));
            PaintStyleFill(rt, menuBounds, menuCorners,
                menuStyle.GetFill(StyleTokens::BackgroundFill,
                    StyleFill::Solid(th.Get(ThemeRole::Surface))),
                menuStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            StrokeStyleBorder(rt, menuBounds, menuCorners,
                menuStyle.GetColor(StyleTokens::BorderColor, th.Get(ThemeRole::Border)),
                menuStyle.GetFloat(StyleTokens::BorderWidth, 1.0f),
                menuStyle.GetFloat(StyleTokens::Opacity, 1.0f));
            float y = (float)paddingDip_;
            for (int i = 0; i < (int)menu_->items.size(); ++i) {
                auto& item = menu_->items[i];
                if (!item) continue;
                if (item->type == MenuItem::Type::Separator) {
                    StyleSnapshot separatorDefaults;
                    separatorDefaults.values[StyleTokens::GridLineColor] =
                        menuStyle.GetColor(StyleTokens::GridLineColor,
                            th.Get(ThemeRole::Divider));
                    StyleSnapshot separatorStyle = ResolveStyle(
                        nullptr, L"separator", StyleState::Normal,
                        separatorDefaults, i, -1, L"Menu");
                    const Color separatorColor = separatorStyle.GetColor(
                        StyleTokens::GridLineColor, th.Get(ThemeRole::Divider));
                    if (!separatorBrush_)
                        rt->CreateSolidColorBrush(separatorColor.ToD2D(), &separatorBrush_);
                    else
                        separatorBrush_->SetColor(separatorColor.ToD2D());
                    rt->DrawLine(D2D1::Point2F((float)(paddingDip_ + 10), y + separatorHeightDip_ * 0.5f),
                                 D2D1::Point2F((float)(windowWidthDip_ - paddingDip_ - 10), y + separatorHeightDip_ * 0.5f),
                                 separatorBrush_, 1.0f);
                    y += separatorHeightDip_; continue;
                }
                auto rowIt = std::find_if(rows_.begin(), rows_.end(), [i](const RowLayout& r) { return r.top == i; });
                if (rowIt == rows_.end()) continue;
                if (item->type == MenuItem::Type::Row && !item->children.empty()) {
                    rowIconSize_ = (item->rowOptions.layout == MenuRowLayout::IconTop)
                        ? item->rowOptions.iconTopSize : item->rowOptions.iconSize;
                    for (int c = 0; c < (int)rowIt->cells.size() && c < (int)item->children.size(); ++c) {
                        auto& child = item->children[(size_t)c];
                        if (!child) continue;
                        if (child->type == MenuItem::Type::Separator) {
                            const auto& r = rowIt->cells[(size_t)c];
                            StyleSnapshot separatorDefaults;
                            separatorDefaults.values[StyleTokens::GridLineColor] =
                                menuStyle.GetColor(StyleTokens::GridLineColor,
                                    th.Get(ThemeRole::Divider));
                            StyleSnapshot separatorStyle = ResolveStyle(
                                nullptr, L"separator", StyleState::Normal,
                                separatorDefaults, i, c, L"Menu");
                            const Color separatorColor = separatorStyle.GetColor(
                                StyleTokens::GridLineColor, th.Get(ThemeRole::Divider));
                            if (!separatorBrush_)
                                rt->CreateSolidColorBrush(separatorColor.ToD2D(), &separatorBrush_);
                            else
                                separatorBrush_->SetColor(separatorColor.ToD2D());
                            float cx = (r.left + r.right) * 0.5f;
                            rt->DrawLine(D2D1::Point2F(cx, r.top + 6.0f), D2D1::Point2F(cx, r.bottom - 6.0f),
                                         separatorBrush_, 1.0f);
                            continue;
                        }
                        DrawCell(rt, *child, i, c, rowIt->cells[(size_t)c], true,
                                 item->rowOptions.layout == MenuRowLayout::IconTop,
                                 item->rowOptions.showShortcuts);
                    }
                }
                else if (!rowIt->cells.empty()) {
                    DrawCell(rt, *item, i, -1, rowIt->cells[0], false, false, true);
                }
                y += rowIt->h;
            }
        }

        void EnsureTextFormats() {
            if (!sharedDWriteFactory_) DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), &sharedDWriteFactory_);
            if (!sharedDWriteFactory_ || textFormat_) return;
            const FontSpec& fs = menu_->font;
            const wchar_t* fam = fs.familyName.empty() ? L"Segoe UI" : fs.familyName.c_str();
            const wchar_t* loc = fs.locale.empty() ? L"en-us" : fs.locale.c_str();
            float fsz = fs.size > 0 ? fs.size : 14.0f;
            sharedDWriteFactory_->CreateTextFormat(fam, nullptr, fs.weight, fs.style, fs.stretch, fsz, loc, &textFormat_);
            if (textFormat_) { textFormat_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); textFormat_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); textFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); }
            sharedDWriteFactory_->CreateTextFormat(fam, nullptr, DWRITE_FONT_WEIGHT_BOLD, fs.style, fs.stretch, fsz, loc, &boldFormat_);
            if (boldFormat_) { boldFormat_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); boldFormat_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); boldFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); }
            sharedDWriteFactory_->CreateTextFormat(fam, nullptr, DWRITE_FONT_WEIGHT_NORMAL, fs.style, fs.stretch, fsz * 0.8f, loc, &shortcutFormat_);
            if (shortcutFormat_) { shortcutFormat_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING); shortcutFormat_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); shortcutFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); }
        }

        struct HitPos {
            int top = -1;
            int child = -1;
            bool valid() const { return top >= 0; }
        };
        HitPos HitTestCell(int x, int y) {
            if (x < 0 || x >= windowWidthDip_ || y < 0 || y >= windowHeightDip_) return {};
            BuildLayout();
            for (const auto& row : rows_) {
                for (int c = 0; c < (int)row.cells.size(); ++c) {
                    const auto& r = row.cells[(size_t)c];
                    if ((float)x >= r.left && (float)x < r.right && (float)y >= r.top && (float)y < r.bottom) {
                        return { row.top, (row.cells.size() == 1 && menu_->items[(size_t)row.top]->type != MenuItem::Type::Row) ? -1 : c };
                    }
                }
            }
            return {};
        }
        int HitTestDip(int x, int y) { return HitTestCell(x, y).top; }
        bool IsSubmenuAt(const HitPos& p) const {
            if (!p.valid()) return false;
            auto& top = menu_->items[(size_t)p.top];
            auto* target = (top->type == MenuItem::Type::Row && p.child >= 0 && p.child < (int)top->children.size())
                ? top->children[(size_t)p.child].get() : top.get();
            return target && target->type == MenuItem::Type::Submenu && target->submenu;
        }
        D2D1_RECT_F CellRect(int top, int child) const {
            if (top < 0 || top >= (int)menu_->items.size()) return D2D1::RectF();
            for (const auto& row : rows_) {
                if (row.top != top) continue;
                int idx = (child >= 0) ? child : 0;
                if (idx >= 0 && idx < (int)row.cells.size()) return row.cells[(size_t)idx];
            }
            return D2D1::RectF();
        }

        void EnsureMenuTooltip() {
            if (tooltipHwnd_) return;
            INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_WIN95_CLASSES };
            InitCommonControlsEx(&icc);
            tooltipHwnd_ = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, TOOLTIPS_CLASSW, nullptr,
                WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP, 0, 0, 0, 0, GetHwnd(), nullptr,
                GetModuleHandleW(nullptr), nullptr);
            if (!tooltipHwnd_) return;
            TOOLINFOW ti{};
            ti.cbSize = sizeof(ti);
            ti.uFlags = TTF_TRACK | TTF_ABSOLUTE | TTF_TRANSPARENT;
            ti.hwnd = GetHwnd();
            ti.uId = 1;
            ti.lpszText = const_cast<wchar_t*>(L"");
            SendMessageW(tooltipHwnd_, TTM_ADDTOOLW, 0, (LPARAM)&ti);
        }
        void HideMenuTooltip() {
            if (!tooltipHwnd_) return;
            TOOLINFOW ti{};
            ti.cbSize = sizeof(ti);
            ti.hwnd = GetHwnd();
            ti.uId = 1;
            SendMessageW(tooltipHwnd_, TTM_TRACKACTIVATE, FALSE, (LPARAM)&ti);
        }
        void UpdateMenuTooltip(const HitPos& p, int clientX, int clientY) {
            if (!p.valid()) { HideMenuTooltip(); return; }
            auto& top = menu_->items[(size_t)p.top];
            MenuItem* item = (top->type == MenuItem::Type::Row && p.child >= 0 && p.child < (int)top->children.size())
                ? top->children[(size_t)p.child].get() : top.get();
            if (!item || item->text.empty()) { HideMenuTooltip(); return; }
            const D2D1_RECT_F cell = CellRect(p.top, p.child);
            const bool rowCell = top->type == MenuItem::Type::Row;
            const bool iconTop = rowCell && top->rowOptions.layout == MenuRowLayout::IconTop;
            float iconW = item->icon ? (rowCell ? top->rowOptions.iconSize : 18.0f) + 6.0f : 0.0f;
            float reserved = 16.0f + iconW;
            if (item->type == MenuItem::Type::Submenu) reserved += (rowCell ? 24.0f : arrowWidthDip_);
            if (!rowCell && !item->shortcut.empty()) reserved += 104.0f;
            float avail = (cell.right - cell.left) - reserved;
            if (iconTop) avail = (cell.right - cell.left) - 8.0f;
            if (avail < 1.0f || TextWidthFor(item->text, textFormat_) <= avail) { HideMenuTooltip(); return; }
            EnsureMenuTooltip();
            if (!tooltipHwnd_) return;
            TOOLINFOW ti{};
            ti.cbSize = sizeof(ti);
            ti.uFlags = TTF_TRACK | TTF_ABSOLUTE | TTF_TRANSPARENT;
            ti.hwnd = GetHwnd();
            ti.uId = 1;
            ti.lpszText = const_cast<wchar_t*>(item->text.c_str());
            SendMessageW(tooltipHwnd_, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
            POINT pt{ clientX, clientY };
            ClientToScreen(GetHwnd(), &pt);
            SendMessageW(tooltipHwnd_, TTM_TRACKPOSITION, 0, MAKELPARAM(pt.x + 16, pt.y + 20));
            SendMessageW(tooltipHwnd_, TTM_TRACKACTIVATE, TRUE, (LPARAM)&ti);
        }

        void ActivateItem(int idx, int child = -1) {
            if (idx < 0 || idx >= (int)menu_->items.size()) return;
            auto& top = menu_->items[(size_t)idx];
            std::shared_ptr<MenuItem> item = top;
            if (top->type == MenuItem::Type::Row) {
                if (child < 0 || child >= (int)top->children.size()) return;
                item = top->children[(size_t)child];
            }
            if (!item || !item->enabled) return;
            if (item->type == MenuItem::Type::Normal) {
                if (item->checkable) {
                    bool ns = !item->checked;
                    if (item->radio && ns) {
                        if (top->type == MenuItem::Type::Row) {
                            for (auto& o : top->children) if (o.get() != item.get() && o->radio) o->checked = false;
                        }
                        else {
                            for (auto& o : menu_->items) if (o.get() != item.get() && o->radio) o->checked = false;
                        }
                    }
                    item->checked = ns;
                }
                int selId = item->id;
                auto clicked = item;
                MenuWindow* root = this; while (root->parentMenu_) root = root->parentMenu_;
                std::shared_ptr<Menu> rootMenu = root ? root->menu_ : nullptr;
                root->CloseAll();
                // 两条结果通道都排到本帧消息处理“之后”再触发：菜单项回调常会弹模态框（MessageBox 等），
                // 会在嵌套消息循环触发 WM_KILLFOCUS → CloseAllOpenMenus → 析构菜单对象；若此时仍在
                // WndProc/HandleMessage 栈上就会 use-after-free。延迟一拍（shared_ptr 保活）彻底避开。
                detail::QueueToUIThread([rootMenu, selId]() { if (rootMenu) rootMenu->ItemSelected.Fire(selId); });
                detail::QueueToUIThread([clicked]() { clicked->Clicked.Fire(); });
            }
            else if (item->type == MenuItem::Type::Submenu) {
                OpenSubmenu(idx, child);
            }
        }

        static int ShortcutKeyToVk(const std::wstring& t) {
            if (t.empty()) return 0;
            if (t.size() == 1) {
                wchar_t c = t[0];
                if (c >= L'A' && c <= L'Z') return (int)c;
                if (c >= L'a' && c <= L'z') return (int)(c - L'a' + L'A');
                if (c >= L'0' && c <= L'9') return (int)c;
            }
            if (t[0] == L'F' || t[0] == L'f') { int n = 0; bool ok = t.size() > 1; for (size_t i = 1; i < t.size(); ++i) { if (t[i] < L'0' || t[i] > L'9') { ok = false; break; } n = n * 10 + (t[i] - L'0'); } if (ok && n >= 1 && n <= 24) return VK_F1 + n - 1; }
            if (t == L"Enter" || t == L"Return") return VK_RETURN;
            if (t == L"Esc" || t == L"Escape") return VK_ESCAPE;
            if (t == L"Space") return VK_SPACE;
            if (t == L"Tab") return VK_TAB;
            if (t == L"Del" || t == L"Delete") return VK_DELETE;
            if (t == L"Ins" || t == L"Insert") return VK_INSERT;
            if (t == L"Home") return VK_HOME;
            if (t == L"End") return VK_END;
            if (t == L"PgUp" || t == L"PageUp") return VK_PRIOR;
            if (t == L"PgDn" || t == L"PageDown") return VK_NEXT;
            if (t == L"Left") return VK_LEFT;
            if (t == L"Right") return VK_RIGHT;
            if (t == L"Up") return VK_UP;
            if (t == L"Down") return VK_DOWN;
            return 0;
        }
        static bool ShortcutMatches(const std::wstring& sc, int vk, bool ctrl, bool alt, bool shift) {
            bool wc = false, wa = false, ws = false; int wv = 0; size_t start = 0;
            for (;;) {
                size_t p = sc.find(L'+', start);
                std::wstring tok = sc.substr(start, p == std::wstring::npos ? std::wstring::npos : p - start);
                while (!tok.empty() && tok.front() == L' ') tok.erase(tok.begin());
                while (!tok.empty() && tok.back() == L' ') tok.pop_back();
                if (tok == L"Ctrl" || tok == L"Control") wc = true;
                else if (tok == L"Shift") ws = true;
                else if (tok == L"Alt") wa = true;
                else { int k = ShortcutKeyToVk(tok); if (k) wv = k; }
                if (p == std::wstring::npos) break;
                start = p + 1;
            }
            if (!wv) return false;
            return wv == vk && wc == ctrl && wa == alt && ws == shift;
        }
        int MatchShortcut(int vk, int* childOut = nullptr) {
            if (childOut) *childOut = -1;
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0, alt = (GetKeyState(VK_MENU) & 0x8000) != 0, shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            for (int i = 0; i < (int)menu_->items.size(); ++i) {
                auto& it = menu_->items[(size_t)i];
                if (!it || it->type == MenuItem::Type::Separator) continue;
                if (it->type == MenuItem::Type::Row) {
                    for (int c = 0; c < (int)it->children.size(); ++c) {
                        auto& ch = it->children[(size_t)c];
                        if (ch && ch->type == MenuItem::Type::Normal && ch->enabled && !ch->shortcut.empty()
                            && ShortcutMatches(ch->shortcut, vk, ctrl, alt, shift)) {
                            if (childOut) *childOut = c;
                            return i;
                        }
                    }
                }
                else if (it->type == MenuItem::Type::Normal && it->enabled && !it->shortcut.empty()
                    && ShortcutMatches(it->shortcut, vk, ctrl, alt, shift)) {
                    return i;
                }
            }
            return -1;
        }

        void OnMenuMouseMove(int x, int y) {
            if (!GetHwnd()) return;
            int dipX = MulDiv(x, 96, Dpi()) - ShadowDip();
            int dipY = MulDiv(y, 96, Dpi()) - ShadowDip();
            HitPos p = HitTestCell(dipX, dipY);
            UpdateMenuTooltip(p, x, y);
            if (p.top == hoveredIndex_ && p.child == hoveredChild_) return;
            hoveredIndex_ = p.top;
            hoveredChild_ = p.child;
            if (submenuPendingIndex_ >= 0) {
                KillTimer(GetHwnd(), kSubmenuTimerId);
                submenuPendingIndex_ = -1;
                submenuPendingChild_ = -1;
            }
            if (ChildPopup()) {
                bool onSub = IsSubmenuAt(p);
                KillTimer(GetHwnd(), kSubmenuHideTimerId);
                if (!onSub) SetTimer(GetHwnd(), kSubmenuHideTimerId, kSubmenuHideDelayMs, nullptr);
            }
            if (IsSubmenuAt(p)) {
                submenuPendingIndex_ = p.top;
                submenuPendingChild_ = p.child;
                SetTimer(GetHwnd(), kSubmenuTimerId, kSubmenuDelayMs, nullptr);
            }
            InvalidateRect(GetHwnd(), nullptr, FALSE);
            TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, GetHwnd(), 0 };
            TrackMouseEvent(&tme);
        }
        void OnMenuMouseLeave() {
            if (!GetHwnd()) return;
            hoveredIndex_ = hoveredChild_ = -1;
            pressedIndex_ = pressedChild_ = -1;
            submenuPendingIndex_ = submenuPendingChild_ = -1;
            HideMenuTooltip();
            InvalidateRect(GetHwnd(), nullptr, FALSE);
        }
        void OnMenuMouseDown(int x, int y) {
            if (!GetHwnd()) return;
            HideMenuTooltip();
            int dipX = MulDiv(x, 96, Dpi()) - ShadowDip();
            int dipY = MulDiv(y, 96, Dpi()) - ShadowDip();
            HitPos p = HitTestCell(dipX, dipY);
            pressedIndex_ = p.top;
            pressedChild_ = p.child;
            if (dipX >= 0 && dipX < windowWidthDip_ && dipY >= 0 && dipY < windowHeightDip_)
                SetCapture(GetHwnd());
            InvalidateRect(GetHwnd(), nullptr, FALSE);
        }
        void OnMenuMouseUp(int x, int y) {
            if (!GetHwnd()) return;
            int dipX = MulDiv(x, 96, Dpi()) - ShadowDip();
            int dipY = MulDiv(y, 96, Dpi()) - ShadowDip();
            HitPos p = HitTestCell(dipX, dipY);
            int top = pressedIndex_, child = pressedChild_;
            pressedIndex_ = pressedChild_ = -1;
            ReleaseCapture();
            if (p.top >= 0 && p.top == top && p.child == child) { ActivateItem(top, child); return; }
            InvalidateRect(GetHwnd(), nullptr, FALSE);
        }

        void OpenSubmenu(int index, int childIndex = -1) {
            if (index < 0 || index >= (int)menu_->items.size()) return;
            auto& top = menu_->items[(size_t)index];
            std::shared_ptr<MenuItem> item = top;
            if (top->type == MenuItem::Type::Row) {
                if (childIndex < 0 || childIndex >= (int)top->children.size()) return;
                item = top->children[(size_t)childIndex];
            }
            if (!item || item->type != MenuItem::Type::Submenu || !item->submenu) return;
            HWND h = GetHwnd();
            if (!h) return;
            RECT rc; GetWindowRect(h, &rc);
            D2D1_RECT_F cell = CellRect(index, childIndex);
            if (cell.right <= cell.left) return;
            int px = rc.left + ShadowPx() + MulDiv((int)ceil(cell.right + 2.0f), Dpi(), 96);
            int py = rc.top + ShadowPx() + MulDiv((int)floor(cell.top), Dpi(), 96);
            if (MenuWindow* c = static_cast<MenuWindow*>(ChildPopup())) {
                if (c->menu_ == item->submenu) return;
            }
            auto child = std::make_unique<MenuWindow>(item->submenu, ownerHwnd_, px, py);
            child->parentMenu_ = this;
            child->standalone_ = false;
            SetChildPopup(std::move(child));
            static_cast<MenuWindow*>(ChildPopup())->ShowAtPoint(px, py);
        }

    public:
        // 本类的画笔/文本格式是裸指针成员，不挂在 rootElement_ 链上，
        // 必须在析构里显式 Release，否则每打开一次菜单就泄漏一套 D2D/DWrite 资源。
        ~MenuWindow() override {
            if (tooltipHwnd_) { DestroyWindow(tooltipHwnd_); tooltipHwnd_ = nullptr; }
            auto rel = [](auto*& p) { if (p) { p->Release(); p = nullptr; } };
            rel(shadowBrush_); rel(bgBrush_); rel(itemBgBrush_); rel(hoverBrush_);
            rel(textBrush_); rel(separatorBrush_);
            rel(textFormat_); rel(boldFormat_); rel(shortcutFormat_); rel(roundStroke_);
        }

    private:
        std::shared_ptr<Menu> menu_;
        HWND ownerHwnd_ = nullptr;
        MenuWindow* parentMenu_ = nullptr;
        int windowWidthDip_ = 0, windowHeightDip_ = 0;
        int itemHeightDip_ = 30, separatorHeightDip_ = 9, paddingDip_ = 6, arrowWidthDip_ = 20, checkWidthDip_ = 0;
        float cornerRadiusDip_ = 12.0f;
        int hoveredIndex_ = -1, hoveredChild_ = -1;
        int pressedIndex_ = -1, pressedChild_ = -1;
        int submenuPendingIndex_ = -1, submenuPendingChild_ = -1;
        float rowIconSize_ = 18.0f;
        HWND tooltipHwnd_ = nullptr;
        ID2D1SolidColorBrush* shadowBrush_ = nullptr;
        ID2D1SolidColorBrush* bgBrush_ = nullptr;
        ID2D1SolidColorBrush* itemBgBrush_ = nullptr;
        ID2D1SolidColorBrush* hoverBrush_ = nullptr;
        ID2D1SolidColorBrush* textBrush_ = nullptr;
        ID2D1SolidColorBrush* separatorBrush_ = nullptr;
        IDWriteTextFormat* textFormat_ = nullptr;
        IDWriteTextFormat* boldFormat_ = nullptr;
        IDWriteTextFormat* shortcutFormat_ = nullptr;
        ID2D1StrokeStyle* roundStroke_ = nullptr;
        static ComPtr<IDWriteFactory> sharedDWriteFactory_;

        friend class MenuWindowBase;
    };

    inline ComPtr<IDWriteFactory> MenuWindow::sharedDWriteFactory_ = nullptr;

    inline bool detail::ForwardKeyToActiveMenu(int vk) {
        return g_activeMenu && g_activeMenu->OnMenuKeyDown(vk);
    }
    inline bool detail::IsPointInActiveMenuPopup(POINT ptScreen) {
        return g_activeMenu && g_activeMenu->IsPointInPopupTree(ptScreen);
    }

    // 独立弹出：owner 用进程级隐藏消息窗口（不绑定任何用户窗口），典型用于托盘右键菜单。
    inline void Menu::ShowAt(int screenX, int screenY) {
        detail::InitializeUIThread();
        detail::CloseAllOpenMenus();
        std::shared_ptr<Menu> self = weak_from_this().lock();   // 栈上/unique 创建的 Menu 会拿不到 shared_ptr
        if (!self) { detail::ReportError(L"Menu::ShowAt: Menu must be owned by a shared_ptr"); return; }
        auto& holder = MenuWindow::StandaloneHolder();
        holder = std::make_shared<MenuWindow>(self, nullptr, screenX, screenY);
        if (!holder || !holder->WasCreated()) {   // 创建失败（Compositor/D2D/窗口类）→ 不静默：发错误信号并清空持有
            detail::ReportError(L"Menu::ShowAt: menu window creation FAILED (hwnd=null)");
            holder.reset();
            return;
        }
        holder->SetStandalone(true);
        holder->ShowAtPoint(screenX, screenY);
    }

    inline void Menu::ShowAtCursor() {
        POINT pt{};
        GetCursorPos(&pt);
        ShowAt(pt.x, pt.y);
    }

    // Window::OnContextMenu / CloseActiveMenuWindow（定义在 MenuWindow 之后）
    inline void Window::OnContextMenu(float x, float y) {
        if (customFrame_ && y <= customTitleBarHeight_) { ShowSystemMenu(); return; }
        if (!rootElement_ && !customTitleBar_) return;
        UIElement* hit = HitTestElement(x, y);
        bool consumed = hit ? hit->OnContextMenu(x, y) : false;
        if (consumed) return;
        std::shared_ptr<Menu> menu;
        if (hit && hit->IsContextMenuEnabled()) menu = hit->BuildContextMenu();
        if (!menu && windowContextMenu_) menu = windowContextMenu_;
        if (menu) {
            POINT pt;
            pt.x = static_cast<LONG>(MulDiv(static_cast<int>(x), static_cast<int>(dpi_), 96));
            pt.y = static_cast<LONG>(MulDiv(static_cast<int>(y), static_cast<int>(dpi_), 96));
            ClientToScreen(hwnd_, &pt);
            CloseActiveMenuWindow();
            detail::CloseAllOpenMenus();
            activeMenuRoot_ = std::make_shared<MenuWindow>(menu, hwnd_, pt.x, pt.y);
            if (!activeMenuRoot_ || !activeMenuRoot_->WasCreated()) {   // 创建失败（Compositor/D2D/窗口类）→ 不静默（与 Menu::ShowAt 一致）
                detail::ReportError(L"Window::OnContextMenu: menu window creation FAILED (hwnd=null)");
                activeMenuRoot_.reset();
                return;
            }
            activeMenuRoot_->ShowAtPoint(pt.x, pt.y);
        }
    }
    inline void Window::CloseActiveMenuWindow() {
        if (activeMenuRoot_) {
            activeMenuRoot_->CloseAll();
            activeMenuRoot_.reset();
        }
    }

    inline Size ApplyStyleTemplateMeasure(
        const Window* window, const UIElement* element,
        const Size& available, const Size& proposed) {
        if (!window || !element) return proposed;
        auto tmpl = window->ResolveTemplate(
            element, L"root", element->GetStyleState());
        if (!tmpl || !tmpl->root.measure) return proposed;
        const TemplateMeasureContext context{
            window, element, &tmpl->root, available, proposed
        };
        return tmpl->root.measure(context);
    }

    inline Rect ApplyStyleTemplateArrange(
        const Window* window, const UIElement* element,
        const Size& desired, const Rect& proposed) {
        if (!window || !element) return proposed;
        auto tmpl = window->ResolveTemplate(
            element, L"root", element->GetStyleState());
        if (!tmpl || !tmpl->root.arrange) return proposed;
        const TemplateArrangeContext context{
            window, element, &tmpl->root, desired, proposed
        };
        return tmpl->root.arrange(context);
    }

    // ---------- 应用（Qt 风格：app.CreateWindow(...) -> app.Run()） ----------
    struct AppInfo;   // 应用身份信息（定义在 ZufyUIWindowTool.h）
    class Application {
    public:
        Application() = default;

        // 创建并注册一个窗口；返回的 shared_ptr 需要被持有以维持窗口存活
        std::shared_ptr<Window> CreateWindow(int width, int height, const std::wstring& title) {
            auto w = std::make_shared<Window>();
            if (!w->Create(width, height, title)) return nullptr;
            return w;
        }
        // 带所有者的窗口（父子/owned）
        std::shared_ptr<Window> CreateWindow(int width, int height, const std::wstring& title, Window* owner) {
            auto w = std::make_shared<Window>();
            if (owner) w->SetOwner(owner);   // 必须在 Create 之前设置，使其以正确的所有者创建
            if (!w->Create(width, height, title)) return nullptr;
            return w;
        }
        // 把已有窗口登记进应用（一般由 Create 自动完成）
        void AddWindow(const std::shared_ptr<Window>& w) {
            if (w) detail::AppCore::Instance().AddWindow(w.get());
        }
        int Run() { return detail::AppCore::Instance().Run(); }
        void Quit(int code = 0) { detail::AppCore::Instance().Quit(code); }
        void CloseAllWindows() {
            auto wins = detail::AppCore::Instance().Windows();
            for (auto* w : wins) if (w) w->Close();
        }
        size_t WindowCount() const { return (size_t)detail::AppCore::Instance().WindowCount(); }

        // 应用身份自注册：转发到自由函数 ZufyUI::RegisterApp(...)（定义见 ZufyUIWindowTool.h）
        bool RegisterApp(const AppInfo& info);

        static Application& Instance() { static Application a; return a; }
    };

    // 关闭当前所有已打开的菜单（独立菜单 + 各窗口的右键菜单）——打开新菜单前先调用，保证互斥
    inline void detail::CloseAllOpenMenus() {
        if (auto& h = MenuWindow::StandaloneHolder()) {
            if (h) { h->CloseAll(); h.reset(); }
        }
        for (Window* w : detail::AppCore::Instance().Windows()) {
            if (w) w->CloseContextMenu();
        }
    }

    // ============================================================================
    // Timer —— 基于信号的循环定时器（UI 线程；到点触发 Tick）
    // ----------------------------------------------------------------------------
    // 用法：
    //     auto t = window->CreateTimer(500);          // 每 500ms 触发
    //     t->Tick.connect([this]{ Refresh(); });
    //     t->Stop(); t->Start(); t->SetInterval(1000);
    // 说明：底层就是 WM_TIMER；id 用框架保留段（0x7F00+），不干扰库内部定时器(1)与应用自定义 id。
    //       持有 shared_ptr 即保活；析构自动 Stop/解绑；窗口先亡则自动与窗口解绑（Start 变空操作）。
    // ============================================================================
    class Timer {
    public:
        ZSignal<> Tick;                                   // 到点触发（窗口线程）
        inline static int DefaultInterval = 1000;

        Timer() = default;
        explicit Timer(Window* owner) { Attach(owner); }
        ~Timer() {
            Stop();
            if (owner_) owner_->UnregisterFrameworkTimer(id_, this);
        }
        Timer(const Timer&) = delete;
        Timer& operator=(const Timer&) = delete;

        void Attach(Window* owner) {
            if (owner_ == owner) return;
            Stop();
            if (owner_) owner_->UnregisterFrameworkTimer(id_, this);
            owner_ = owner;
            if (owner_) { id_ = owner_->AllocFrameworkTimerId(); owner_->RegisterFrameworkTimer(id_, this); }
        }
        Window* GetWindow() const { return owner_; }

        void Start(int intervalMs) { interval_ = intervalMs > 0 ? intervalMs : 1; Start(); }
        void Start() {
            if (!owner_ || running_) return;
            HWND h = owner_->GetHwnd();
            if (!h) return;
            SetTimer(h, id_, (UINT)interval_, nullptr);
            running_ = true;
        }
        void Stop() {
            if (running_ && owner_) { HWND h = owner_->GetHwnd(); if (h) KillTimer(h, id_); }
            running_ = false;
        }
        void SetInterval(int ms) { interval_ = ms > 0 ? ms : 1; if (running_) { Stop(); Start(); } }
        int  GetInterval() const { return interval_; }
        bool IsRunning()  const { return running_; }

    private:
        friend class Window;
        void DetachFromWindow() { running_ = false; owner_ = nullptr; }
        Window*  owner_ = nullptr;
        UINT_PTR id_ = 0;
        int      interval_ = DefaultInterval;
        bool     running_ = false;
    };

    inline void Window::FireFrameworkTimer(UINT_PTR id) {
        auto it = frameworkTimers_.find(id);
        if (it != frameworkTimers_.end() && it->second) it->second->Tick.Fire();
    }
    inline void Window::ClearFrameworkTimers() {
        for (auto& kv : frameworkTimers_) if (kv.second) kv.second->DetachFromWindow();
        frameworkTimers_.clear();
    }
    inline std::shared_ptr<Timer> Window::CreateTimer(int intervalMs) {
        auto t = std::make_shared<Timer>(this);
        if (intervalMs > 0) t->Start(intervalMs);
        return t;
    }

    // ---------- 亚克力 / 云母的「纱层」跟随主题 ----------
    //   BackgroundParams::tint 是叠在模糊背景**之上**的一层纱（Mica 默认就是"白色 alpha 0.875"，
    //   并被 BuildWallpaperBitmap 烘进壁纸图层）。它此前完全不受主题影响 → 深色主题下云母照旧糊一层白纱。
    //   这里让 RGB 跟随 ThemeRole::Backdrop（浅色白 / 深色黑）：
    //     · 云母：alpha 也按主题取（浅色 0.875 / 深色 1-0.875=0.125），否则深色下白纱依旧糊住壁纸
    //     · 亚克力：只改 RGB，alpha 保留配方值（默认 0 = 无纱，由预设/应用决定）
    inline void ApplyThemeToBackdropParams(const Theme& t) {
        Color b = t.Get(ThemeRole::Backdrop);
        Window::AcrylicParams.tint.r = b.r; Window::AcrylicParams.tint.g = b.g; Window::AcrylicParams.tint.b = b.b;
        Window::MicaParams.tint.r = b.r; Window::MicaParams.tint.g = b.g; Window::MicaParams.tint.b = b.b;
        Window::MicaParams.tint.a = t.isDark ? Window::MicaVeilAlphaDark : Window::MicaVeilAlphaLight;
        UIZSignals::ReloadAcrylic.Fire();   // 已存在的窗口需要重建背景层才能用上新纱色
    }
    inline bool _themeBackdropParamsHook = []() { ThemeManager::RegisterHookPermanent(ApplyThemeToBackdropParams); return true; }();

} // namespace ZufyUI

#include "ZufyUIDragDrop.h"

