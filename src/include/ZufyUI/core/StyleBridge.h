#pragma once
#include "ZufyUI/core/GlobalSignals.h"
#include "ZufyUI/style/Style.h"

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

    inline float GetEffectiveSurfacePaintOpacity(const StyleSnapshot& style) {
        return clamp(style.GetFloat(StyleTokens::Opacity, 1.0f), 0.0f, 1.0f) *
            GetEffectiveSurfaceOpacity(style);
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
        // UIA：处理 WM_GETOBJECT（定义在 core/WindowAccessibility.inl，需完整 Window/UIElement 类型）
        LRESULT HandleGetObject(Window* w, HWND hwnd, WPARAM wParam, LPARAM lParam);
        // UIA：窗口销毁时释放根 provider / 缓存（定义在 core/WindowAccessibility.inl）
        void ReleaseAccessibility(Window* w);
        void NotifyUiaWindowDestroyed(HWND hwnd);

        // ---------- 调试 / 自动化（默认关；只返回"当前这一帧"；库不做文件读写）----------
        struct FrameStats {
            unsigned long long frame = 0;
            // deltaTimeMs：本帧 AdvanceFrame 实际喂给动画的钳制后时间差。
            // frameIntervalMs：相邻两次 AdvanceFrame 的未钳制墙钟间隔。
            // advanceMs：布局、动画推进与活跃动画收集耗时。
            // cacheMs：逐元素缓存预通道耗时。
            // renderMs：兼容字段；现在表示纯 UI 线程绘制提交耗时（cacheMs + composeMs），不含 Present 等待。
            // composeMs：交换链目标 BeginDraw → 内容/覆盖层绘制 → EndDraw。
            // presentMs：PresentFrame 调用墙钟，包含阻塞等待 vblank 的时间。
            // frameMs：RenderFrame 整帧墙钟，包含缓存、合成与 Present。
            double deltaTimeMs = 0.0, frameIntervalMs = 0.0, advanceMs = 0.0;
            double renderMs = 0.0, cacheMs = 0.0, composeMs = 0.0, presentMs = 0.0, frameMs = 0.0;
            int elementCount = 0, visibleCount = 0, pendingRepaint = 0, activeAnims = 0;
        };
        inline std::atomic<bool>& DebugEnabledFlag() { static std::atomic<bool> flag{ false }; return flag; }
        inline bool DebugEnabled() { return DebugEnabledFlag().load(std::memory_order_relaxed); }
        inline std::atomic<UIElement*> g_debugHighlight{ nullptr };   // 调试：目标内高亮的元素（render 帧画框）
        inline std::atomic<unsigned int> g_highlightColorArgb{ 0xFF2ECC71u };   // 高亮框颜色（ARGB，默认绿）
        // 以下定义在 core/WindowAccessibility.inl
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


} // namespace ZufyUI
