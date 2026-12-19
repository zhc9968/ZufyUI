#pragma once
#include "ZufyUI/core/WindowMenu.h"

namespace ZufyUI {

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
