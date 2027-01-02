#pragma once
#include "ZufyUI/core/Menu.h"

namespace ZufyUI {

    class Window;
    namespace detail {
        // 仅在 UI 线程同步动画推进期间有效；遵循单一 UI 线程契约，不引入可析构 thread_local。
        inline std::atomic<Window*> g_animationTickWindow{ nullptr };
    }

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

    namespace detail {
        enum class PresentTransactionState : uint8_t {
            Idle,
            RetryPending,
            Occluded,
            DeviceLost,
            FullRequired
        };
        struct PresentTransactionTransition {
            PresentTransactionState state = PresentTransactionState::Idle;
            bool retryPending = false;
            bool fullRedrawRequired = false;
            bool presented = false;
        };
        inline PresentTransactionTransition ClassifyPresentResult(
            HRESULT hr, bool nonBlockingPresent) {
            if (nonBlockingPresent && hr == DXGI_ERROR_WAS_STILL_DRAWING)
                return { PresentTransactionState::RetryPending, true, false, false };
            if (hr == DXGI_STATUS_OCCLUDED)
                return { PresentTransactionState::Occluded, false, true, false };
            if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
                return { PresentTransactionState::DeviceLost, false, true, false };
            if (SUCCEEDED(hr))
                return { PresentTransactionState::Idle, false, false, hr != S_FALSE };
            return { PresentTransactionState::FullRequired, false, true, false };
        }
        inline PresentTransactionTransition ClassifyRenderCommitResult(HRESULT hr) {
            if (SUCCEEDED(hr))
                return { PresentTransactionState::Idle, false, false, false };
            return { PresentTransactionState::FullRequired, false, true, false };
        }
        inline bool FailureRequiresDeviceRecreate(HRESULT hr) {
            return hr == DXGI_ERROR_DEVICE_REMOVED ||
                hr == DXGI_ERROR_DEVICE_RESET ||
                hr == D2DERR_RECREATE_TARGET;
        }
        inline float NormalizeFullRepaintAreaRatio(float ratio) {
            if (!std::isfinite(ratio) || ratio <= 0.0f) return 0.0f;
            return ratio > 1.0f ? 1.0f : ratio;
        }
        inline bool DirtyAreaRequiresFullRepaint(
            float ratio, uint64_t dirtyPixels, uint64_t clientPixels) {
            if (clientPixels == 0 || dirtyPixels == 0) return false;
            const float normalized = NormalizeFullRepaintAreaRatio(ratio);
            if (normalized <= 0.0f) return false;
            const float actual = (float)((double)dirtyPixels / (double)clientPixels);
            return actual >= normalized;
        }
        inline uint64_t PhysicalDirtyRectArea(const RECT& r) {
            if (r.right <= r.left || r.bottom <= r.top) return 0;
            return (uint64_t)(r.right - r.left) * (uint64_t)(r.bottom - r.top);
        }
        inline RECT UnionPhysicalDirtyRect(const RECT& a, const RECT& b) {
            return RECT{ min(a.left, b.left), min(a.top, b.top),
                         max(a.right, b.right), max(a.bottom, b.bottom) };
        }
        inline bool PhysicalDirtyRectsOverlap(const RECT& a, const RECT& b) {
            return a.left < b.right && b.left < a.right &&
                a.top < b.bottom && b.top < a.bottom;
        }
        // Normalize physical damage into at most maxRects pairwise-disjoint
        // rectangles. Overlapping seeds are coalesced first; if more disjoint
        // islands remain than the policy allows, combine pairs by their final
        // padding cost including any rectangles absorbed by the expanded box.
        // Every input pixel is covered by the result; extra area is explicit
        // overdraw and is therefore included in the area-ratio decision. The
        // detailed search is bounded; one huge or very fragmented request
        // collapses conservatively to its bounding rectangle instead of
        // spending cubic time on the UI thread.
        inline std::vector<RECT> PlanPhysicalDirtyRects(
            std::vector<RECT> seeds, LONG width, LONG height, uint32_t maxRects) {
            std::vector<RECT> planned;
            if (width <= 0 || height <= 0) return planned;
            const uint32_t limit = max(1u, maxRects);
            std::vector<RECT> normalized;
            normalized.reserve(seeds.size());
            for (RECT r : seeds) {
                r.left = max(0L, min(width, r.left));
                r.top = max(0L, min(height, r.top));
                r.right = max(0L, min(width, r.right));
                r.bottom = max(0L, min(height, r.bottom));
                if (r.right > r.left && r.bottom > r.top) normalized.push_back(r);
            }
            if (normalized.empty()) return planned;
            constexpr size_t kDetailedSeedLimit = 64;
            if (limit == 1 || normalized.size() > kDetailedSeedLimit) {
                RECT bounds = normalized.front();
                for (size_t i = 1; i < normalized.size(); ++i)
                    bounds = UnionPhysicalDirtyRect(bounds, normalized[i]);
                planned.push_back(bounds);
                return planned;
            }
            planned.reserve(normalized.size());
            auto absorbOverlaps = [](RECT& r, std::vector<RECT>& others) {
                bool absorbed;
                do {
                    absorbed = false;
                    for (size_t i = 0; i < others.size();) {
                        if (!PhysicalDirtyRectsOverlap(r, others[i])) { ++i; continue; }
                        r = UnionPhysicalDirtyRect(r, others[i]);
                        others[i] = others.back();
                        others.pop_back();
                        absorbed = true;
                    }
                } while (absorbed);
            };
            for (RECT r : normalized) {
                absorbOverlaps(r, planned);
                planned.push_back(r);
            }
            while (planned.size() > limit) {
                const size_t count = planned.size();
                uint64_t areaBefore = 0;
                for (const RECT& r : planned) areaBefore += PhysicalDirtyRectArea(r);
                uint64_t bestAdded = ULLONG_MAX;
                uint64_t bestAfter = ULLONG_MAX;
                RECT bestRect{};
                std::array<unsigned char, kDetailedSeedLimit> bestAbsorbed{};
                for (size_t i = 0; i < count; ++i) {
                    for (size_t j = i + 1; j < count; ++j) {
                        RECT candidate = UnionPhysicalDirtyRect(planned[i], planned[j]);
                        std::array<unsigned char, kDetailedSeedLimit> absorbed{};
                        absorbed[i] = absorbed[j] = 1;
                        bool grew;
                        do {
                            grew = false;
                            for (size_t k = 0; k < count; ++k) {
                                if (absorbed[k] || !PhysicalDirtyRectsOverlap(candidate, planned[k]))
                                    continue;
                                candidate = UnionPhysicalDirtyRect(candidate, planned[k]);
                                absorbed[k] = 1;
                                grew = true;
                            }
                        } while (grew);
                        uint64_t after = PhysicalDirtyRectArea(candidate);
                        for (size_t k = 0; k < count; ++k)
                            if (!absorbed[k]) after += PhysicalDirtyRectArea(planned[k]);
                        const uint64_t added = after >= areaBefore ? after - areaBefore : 0;
                        if (added < bestAdded ||
                            (added == bestAdded && after < bestAfter)) {
                            bestAdded = added;
                            bestAfter = after;
                            bestRect = candidate;
                            bestAbsorbed = absorbed;
                        }
                    }
                }
                std::vector<RECT> next;
                next.reserve(count - 1);
                for (size_t k = 0; k < count; ++k)
                    if (!bestAbsorbed[k]) next.push_back(planned[k]);
                next.push_back(bestRect);
                planned.swap(next);
            }
            std::sort(planned.begin(), planned.end(), [](const RECT& a, const RECT& b) {
                if (a.top != b.top) return a.top < b.top;
                if (a.left != b.left) return a.left < b.left;
                if (a.bottom != b.bottom) return a.bottom < b.bottom;
                return a.right < b.right;
            });
            return planned;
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

            // 窗口注册表：UI 线程写，快照读取可来自其它线程 → shared_mutex 保护。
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
                MSG msg{};
                BOOL result = FALSE;
                while ((result = detail::GetMessageForLoop(msg, nullptr, 0, 0)) > 0) {
                    TranslateMessage(&msg);
                    DispatchMessage(&msg);
                }
                if (result == -1) {
                    const DWORD error = GetLastError();
                    detail::RecordError(L"MessageLoop",
                        L"GetMessage failed in AppCore::Run (Windows error " +
                        std::to_wstring(error) + L")");
                    exitCode_ = -1;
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
            mutable std::shared_mutex windowsMtx_;   // 保护 windows_/windowsById_（多线程快照读取、UI 线程写）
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

    namespace detail {
        // Read-only diagnostics copied from the frame that was just planned. These
        // records never feed back into PaintPlan, damage planning or Present.
        struct InspectionPaintOp {
            uint64_t elementId = 0;
            uint64_t generation = 0;
            uint64_t revision = 0;
            D2D1::Matrix3x2F transform = D2D1::Matrix3x2F::Identity();
            D2D1_RECT_F localBounds{};
            D2D1_RECT_F worldBounds{};
            D2D1_RECT_F effectiveClip{};
            bool hasClip = false;
        };
        struct LastFrameInspection {
            bool valid = false;
            uint64_t renderSerial = 0;
            unsigned long long advanceFrame = 0;
            int outcome = 0;                 // 1 skipped, 2 partial accepted, 3 full accepted, 4 retry, 5 failed
            long long presentHr = 0;
            int policyMode = 0;
            int policySource = 0;            // 0 default, 1 window override
            uint32_t policyMaxDirtyRects = 0;
            uint32_t fallbackFinalCount = 0;
            int recentDamageDiagCount = 0;
            float policyFullAreaRatio = 0.0f;
            bool policyAcrylicPartial = false;
            bool hasBaseline = false;
            bool usedPartial = false;
            bool presented = false;
            bool skippedNoDamage = false;
            bool fullRequired = false;
            bool fullRedrawRequested = false;
            bool fullRedrawInFlight = false;
            bool themeChanged = false;
            bool customRenderContent = false;
            bool overlayRequiresFull = false;
            bool previousOverlayRequiresFull = false;
            bool overlayHasSubscribers = false;
            bool overlayHasDamage = false;
            uint64_t clientPixels = 0;
            uint64_t predictedDamagePixels = 0;
            std::vector<D2D1_RECT_F> trackedDiffDip;
            std::vector<D2D1_RECT_F> externalDip;
            std::vector<D2D1_RECT_F> hintOrPendingDip;
            std::vector<D2D1_RECT_F> focusCurrentDip;
            std::vector<D2D1_RECT_F> tooltipCurrentDip;
            std::vector<D2D1_RECT_F> overlayCurrentDip;
            std::vector<D2D1_RECT_F> overlayPreviousDip;
            std::vector<D2D1_RECT_F> damageSeedsDip;
            std::vector<RECT> rawPhysicalRects;
            std::vector<RECT> plannedPhysicalRects;
            std::vector<RECT> composePhysicalRects;
            uint64_t beforeDirtyRectsPredicted = 0;
            uint64_t beforePixelsComposed = 0;
        };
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
    private:
        struct StyleCacheEntry {
            StyleSnapshot snapshot;
            std::list<StyleCacheKey>::iterator orderIt;
        };
    public:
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
        struct BackdropCacheStats {
            unsigned long long micaBuilds = 0;
            unsigned long long micaReuses = 0;
            unsigned long long micaInvalidations = 0;
        };
        static BackdropCacheStats GetBackdropCacheStats();
    private:
        struct SharedMicaCache {
            ComPtr<ICompositionBrush> brush;
            ComPtr<IDXGISwapChain1> swapChain;   // composition surface 的源；与 brush 同寿命
            std::wstring wallpaperPath;
            uint64_t wallpaperWriteStamp = 0;
            uint64_t wallpaperFileSize = 0;
            BackgroundParams params{};
            ID2D1Device* d2dDevice = nullptr;
            ICompositor* compositor = nullptr;
            int virtX = 0, virtY = 0, width = 0, height = 0;
            unsigned long long builds = 0;
            unsigned long long reuses = 0;
            unsigned long long invalidations = 0;
        };
        static SharedMicaCache& SharedMicaWallpaper() {
            // 与 AppCore 同进程；故意不析构，避免进程退出阶段 COM/设备销毁顺序问题。
            static SharedMicaCache* cache = new SharedMicaCache();
            return *cache;
        }
    public:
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
            detail::ReleaseAccessibility(this);   // 释放 UIA 根 provider / 元素缓存（定义在 core/WindowAccessibility.inl）
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // 与显式 LockRender 临界区串行
            ClearFrameworkTimers();   // 通知框架定时器：窗口将亡（让 Timer 与窗口解绑）
            deadlines_.clear();
            if (rootElement_) rootElement_->AttachWindowRecursive(nullptr);
            if (customTitleBar_) customTitleBar_->AttachWindowRecursive(nullptr); if (menuBar_) menuBar_->AttachWindowRecursive(nullptr); if (statusBar_) statusBar_->AttachWindowRecursive(nullptr);   // 析构路径同样清归属
            UnregisterDropTarget();
            if (hwnd_) { DestroyWindow(hwnd_); hwnd_ = nullptr; }
            DiscardDeviceResources();
            // d2dFactory_ 由 AppCore 共享，不在此释放
        }

        // 可重入绘制/数据串行锁。所有布局、绘制和 Present 都在 UI 线程完成；
        // 该锁为显式 LockRender() 与帧绘制提供同一临界区。
        std::unique_lock<std::recursive_mutex> LockRender() { return std::unique_lock<std::recursive_mutex>(renderLock_); }

        // 在 UI 线程同步出一帧到本窗口（持 renderLock_，与显式 LockRender 临界区串行）。
        // 弹出层首次显示（如菜单淡入前）必须靠这个同步把内容画好，否则淡入的是空内容。
        void RenderNowSync() {
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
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
        void SetFrameRateLimit(int fps) {
            const int next = (fps < 0) ? 0 : fps;
            if (frameRateLimit_.exchange(next, std::memory_order_relaxed) == next) return;
            if (displayClock_.Running()) {
                displayClock_.SetLimit(GetFrameRateLimit());
                displayClock_.Cancel();
            }
            UpdateTimerState();
            RequestNextFrameWakeIfNeeded();
        }
        // 进程内演示/诊断用：暂停时所有 UI 动画保持当前相位并停止续帧；输入与静态重绘仍正常。
        void SetAnimationsPaused(bool paused) {
            if (animationsPaused_ == paused) return;
            animationsPaused_ = paused;
            if (paused) {
                activeAnimScratch_.clear();
                lastActiveAnimElements_.clear();
                uiAnimating_.store(false, std::memory_order_relaxed);
                if (displayClock_.Running()) displayClock_.Cancel();
            }
            else {
                lastTime_ = std::chrono::steady_clock::now();   // 恢复时首帧不按暂停时长跳相位
            }
            if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
        }
        bool AreAnimationsPaused() const { return animationsPaused_; }
        // Opt in to Present1(0, DXGI_PRESENT_DO_NOT_WAIT). A busy queue is retried
        // by the existing timer / display clock; the UI thread never waits in Present.
        void SetNonBlockingPresent(bool enabled) {
            nonBlockingPresent_ = enabled;
            if (!enabled) displayClock_.Stop();
            UpdateTimerState();
            RequestNextFrameWakeIfNeeded();
        }
        bool GetNonBlockingPresent() const { return nonBlockingPresent_; }
        // Opt in to high-resolution pacing for the nonblocking path. Without this,
        // the normal 16ms timer drives retries (about 60 Hz on every monitor).
        void SetDisplayFramePacing(bool enabled) {
            displayFramePacing_ = enabled;
            if (!enabled) displayClock_.Stop();
            UpdateTimerState();
            RequestNextFrameWakeIfNeeded();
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

        // One-shot UI-thread deadline without starting a frame/animation loop.
        // The existing WM_TIMER(1) tick checks the small deadline map and fires
        // due callbacks once; no rendering or Present is requested by this API.
        uint64_t RegisterDeadline(uint64_t dueTickMs, std::function<void()> callback) {
            if (!callback) return 0;
            const uint64_t token = nextDeadlineToken_++;
            deadlines_[token] = DeadlineEntry{ dueTickMs, std::move(callback) };
            return token;
        }
        void CancelDeadline(uint64_t token) {
            if (token) deadlines_.erase(token);
        }

    private:
        struct DeadlineEntry {
            uint64_t dueTickMs = 0;
            std::function<void()> callback;
        };
        friend class Timer;
        friend class UIElement;
        struct AnimationTickScope {
            Window* previous = nullptr;
            bool active = false;
            AnimationTickScope(Window* self, bool enable) : active(enable) {
                if (active)
                    previous = detail::g_animationTickWindow.exchange(self, std::memory_order_relaxed);
            }
            ~AnimationTickScope() { Reset(); }
            void Reset() {
                if (!active) return;
                detail::g_animationTickWindow.store(previous, std::memory_order_relaxed);
                active = false;
            }
        };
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
        std::unordered_map<uint64_t, DeadlineEntry> deadlines_;
        uint64_t nextDeadlineToken_ = 1;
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
            renderContentBaseCalled_ = true;
            D2D1_SIZE_F rsz = rt->GetSize();
            if (rsz.width <= 0.0f || rsz.height <= 0.0f)
                rsz = D2D1::SizeF(clientWidthDip_, clientHeightDip_);
            if (rootElement_ || customTitleBar_ || menuBar_ || statusBar_) {
                D2D1_RECT_F full = D2D1::RectF(0, 0, rsz.width, rsz.height);
                const PaintTraversal rootPaint{ full, true, D2D1::Matrix3x2F::Identity() };
                for (auto* e : npBefore_) ComposeImpl(e, rt, rootPaint);
                if (rootElement_) ComposeImpl(rootElement_.get(), rt, rootPaint);
                for (auto* e : npAfter_) ComposeImpl(e, rt, rootPaint);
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
        // vNext read-only inspection (WM_COPYDATA cmd 24..30). Never schedules a
        // frame, assigns AutomationIds, changes policies or mutates debug counters.
        std::wstring QueryInspection(int command, const std::wstring& arg = std::wstring()) const;
        UIElement* HitTestElementDIP(float x, float y) { return HitTestElement(x, y); }   // 供无障碍按点命中（DIP）
        void ForgetAccessibleElement(UIElement* e);   // 定义在 core/WindowAccessibility.inl：元素析构时清 provider 缓存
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
            // Window 的布局、绘制、输入、UIA provider 与 OLE 拖放共同依赖单一 STA UI 线程。
            // 若调用方已把该线程初始化成 MTA，后续 Compositor 会失败，且 UIA COM 封送前提也会被破坏；
            // 在创建 HWND 前明确拒绝，避免留下半创建窗口和竞态。
            const HRESULT oleHr = OleInitialize(nullptr);
            if (FAILED(oleHr)) {
                detail::ReportError(L"Window::Create requires a Single-Threaded Apartment (STA) UI thread");
                return false;
            }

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
                // SetParent(nullptr) 会先递归注销旧根子树在窗口侧的全部裸指针，
                // 再清除 windowId_；直接 AttachWindowRecursive(nullptr) 会跳过注销，
                // 让悬停/焦点/捕获指针在旧根被释放后悬空。
                rootElement_->SetParent(nullptr);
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
        // 0 表示禁用通用 StyleProvider 缓存；默认 512。超限时按最近最少使用逐项淘汰。
        void SetStyleCacheCapacity(size_t capacity) {
            std::lock_guard<std::mutex> lock(styleCacheMutex_);
            styleCacheCapacity_ = capacity;
            while (styleCache_.size() > styleCacheCapacity_ && !styleCacheOrder_.empty()) {
                styleCache_.erase(styleCacheOrder_.back());
                styleCacheOrder_.pop_back();
            }
        }
        size_t GetStyleCacheCapacity() const {
            std::lock_guard<std::mutex> lock(styleCacheMutex_);
            return styleCacheCapacity_;
        }
        size_t GetStyleCacheSize() const {
            std::lock_guard<std::mutex> lock(styleCacheMutex_);
            return styleCache_.size();
        }

        // Window-level policy for per-element offscreen bitmap caches. This is
        // a soft budget: caches needed by the current visible frame are never
        // evicted. Only offscreen entries are trimmed, so Card's default cache
        // choice and all shadow rendering quality remain unchanged.
        struct RenderCachePolicy {
            bool enabled = true;
            uint64_t byteBudget = 64ull * 1024ull * 1024ull;
            uint32_t offscreenGraceMs = 1200;
        };
        struct RenderCacheStats {
            uint64_t bytes = 0;
            uint64_t visibleBytes = 0;
            uint64_t offscreenBytes = 0;
            uint64_t peakBytes = 0;
            uint64_t evictedBytes = 0;
            size_t entries = 0;
            size_t visibleEntries = 0;
            size_t offscreenEntries = 0;
            size_t evictions = 0;
            size_t bypasses = 0;
        };
        // Application-level default used by windows that have not set a
        // per-window override. It is process-wide (not per AppCore) so it can
        // be configured once before creating windows.
        static void SetDefaultRenderCachePolicy(const RenderCachePolicy& policy) {
            std::lock_guard<std::mutex> lock(renderCachePolicyMutex_);
            defaultRenderCachePolicy_ = policy;
        }
        static RenderCachePolicy GetDefaultRenderCachePolicy() {
            std::lock_guard<std::mutex> lock(renderCachePolicyMutex_);
            return defaultRenderCachePolicy_;
        }
        void SetRenderCachePolicy(const RenderCachePolicy& policy) {
            renderCachePolicyOverride_ = policy;
            TrimRenderCacheInternal(false, GetTickCount64());
        }
        void ResetRenderCachePolicy() {
            renderCachePolicyOverride_.reset();
            TrimRenderCacheInternal(false, GetTickCount64());
        }
        bool IsRenderCachePolicyOverridden() const { return renderCachePolicyOverride_.has_value(); }
        RenderCachePolicy GetRenderCachePolicy() const {
            return renderCachePolicyOverride_.has_value()
                ? *renderCachePolicyOverride_
                : GetDefaultRenderCachePolicy();
        }
        RenderCacheStats GetRenderCacheStats() const {
            return CollectRenderCacheStats(renderFrameSerial_);
        }
        // Force-evict every cache entry that is not used by the current visible
        // frame. Returns the number of backing-store bytes released.
        uint64_t TrimRenderCache() {
            return TrimRenderCacheInternal(true, GetTickCount64());
        }

        enum class PresentDamageMode : uint8_t {
            FullFrame = 0,
            TrackOnly,
            SkipUnchanged,
            PartialWhenSafe
        };
        struct PresentDamagePolicy {
            PresentDamageMode mode = PresentDamageMode::FullFrame;
            uint32_t maxDirtyRects = 4;
            float fullRepaintAreaRatio = 0.60f;
            bool allowAcrylicContentPartial = false;
        };
        struct PresentDamageStats {
            uint64_t framesScheduled = 0;
            uint64_t framesSkippedNoDamage = 0;
            uint64_t framesFull = 0;
            uint64_t framesPartialAccepted = 0;
            uint64_t fullFallbacks = 0;
            uint64_t dirtyRectsPredicted = 0;
            uint64_t dirtyRectsSubmitted = 0;
            uint64_t pixelsComposed = 0;
            uint64_t pixelsDeclaredDirty = 0;
            uint64_t presentRetries = 0;
            uint64_t fallbackLayout = 0;
            uint64_t fallbackTheme = 0;
            uint64_t fallbackAnimation = 0;
            uint64_t fallbackFullRequest = 0;
            uint64_t fallbackRetry = 0;
            uint64_t fallbackFocus = 0;
            uint64_t fallbackMode = 0;
            uint64_t fallbackAreaRatio = 0;
            uint64_t fallbackCustomRender = 0;
            uint64_t fallbackNoDamage = 0;
            uint64_t fallbackOverlay = 0;
        };
        static void SetDefaultPresentDamagePolicy(const PresentDamagePolicy& policy) {
            std::lock_guard<std::mutex> lock(presentDamagePolicyMutex_);
            defaultPresentDamagePolicy_ = policy;
        }
        static PresentDamagePolicy GetDefaultPresentDamagePolicy() {
            std::lock_guard<std::mutex> lock(presentDamagePolicyMutex_);
            return defaultPresentDamagePolicy_;
        }
        void SetPresentDamagePolicy(const PresentDamagePolicy& policy) {
            presentDamagePolicyOverride_ = policy;
        }
        void ResetPresentDamagePolicy() { presentDamagePolicyOverride_.reset(); }
        bool IsPresentDamagePolicyOverridden() const { return presentDamagePolicyOverride_.has_value(); }
        PresentDamagePolicy GetPresentDamagePolicy() const {
            return presentDamagePolicyOverride_.has_value()
                ? *presentDamagePolicyOverride_
                : GetDefaultPresentDamagePolicy();
        }
        PresentDamageStats GetPresentDamageStats() const { return presentDamageStats_; }
        void ResetPresentDamageStats() { presentDamageStats_ = PresentDamageStats{}; }
        // Force the next successful presentation to be a complete window frame.
        void RequestFullRedraw() {
            fullRedrawRequested_.store(true, std::memory_order_release);
            if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
        }
        // Direct RenderContent() drawing outside the element PaintPlan reports
        // its changed client-area rectangle (DIPs) through this API. Rects are
        // accumulated into the next damage plan; an unprovable direct draw must
        // use RequestFullRedraw() instead.
        void RequestPresentDamage(const Rect& rect) {
            if (!(std::isfinite(rect.x) && std::isfinite(rect.y) &&
                  std::isfinite(rect.width) && std::isfinite(rect.height)) ||
                rect.width <= 0.0f || rect.height <= 0.0f) return;
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
            pendingExternalDamage_.push_back(rect.ToD2D());
            if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
        }
 #ifdef ZUFYUI_EXPERIMENTAL_DIRTY_RECT_OVERLAY
        void SetPresentDamageDebugOverlay(bool enabled) {
            if (presentDamageDebugOverlay_ == enabled) return;
            presentDamageDebugOverlay_ = enabled;
            fullRedrawRequested_.store(true, std::memory_order_release);
            if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
        }
        bool GetPresentDamageDebugOverlay() const { return presentDamageDebugOverlay_; }
        void SetPresentDamageDebugOverlayColor(Color color) {
            presentDamageOverlayColor_ = color.ToD2D();
            damageDebugBrush_.Reset();
            fullRedrawRequested_.store(true, std::memory_order_release);
            if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
        }
        Color GetPresentDamageDebugOverlayColor() const {
            return Color(presentDamageOverlayColor_.r, presentDamageOverlayColor_.g,
                presentDamageOverlayColor_.b, presentDamageOverlayColor_.a);
        }
#endif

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
            const float stateProgress = element ? element->DebugAnimationProgress() : 0.0f;
            query.stateProgress = stateProgress;
            query.itemIndex = itemIndex;
            query.subItemIndex = subItemIndex;
            query.dark = GetTheme().isDark;
            query.backdrop = backdrop_;
            query.dpi = static_cast<float>(dpi_);

            // 连续动画进度可能是任意浮点值。逐值缓存会让每一项只命中一次并膨胀 map；
            // 不缓存动态区间，静止态（0/1）仍进入 LRU 缓存。
            const bool dynamicProgress = !std::isfinite(stateProgress) ||
                (stateProgress > 0.0f && stateProgress < 1.0f);
            const bool cacheable = !dynamicProgress;
            uint32_t progressBits = 0;
            std::memcpy(&progressBits, &stateProgress, sizeof(progressBits));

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
            cacheKey.stateProgressBits = progressBits;
            cacheKey.backdrop = static_cast<uint32_t>(query.backdrop);
            cacheKey.dpi = static_cast<uint32_t>(dpi_);
            if (cacheable) {
                std::lock_guard<std::mutex> lock(styleCacheMutex_);
                auto cached = styleCache_.find(cacheKey);
                if (cached != styleCache_.end()) {
                    styleCacheOrder_.splice(styleCacheOrder_.begin(), styleCacheOrder_, cached->second.orderIt);
                    return cached->second.snapshot;
                }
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
            if (cacheable) {
                std::lock_guard<std::mutex> lock(styleCacheMutex_);
                auto existing = styleCache_.find(cacheKey);
                if (existing != styleCache_.end()) {
                    styleCacheOrder_.splice(styleCacheOrder_.begin(), styleCacheOrder_, existing->second.orderIt);
                    return existing->second.snapshot;
                }
                if (styleCacheCapacity_ > 0) {
                    while (styleCache_.size() >= styleCacheCapacity_ && !styleCacheOrder_.empty()) {
                        styleCache_.erase(styleCacheOrder_.back());
                        styleCacheOrder_.pop_back();
                    }
                    styleCacheOrder_.push_front(cacheKey);
                    auto orderIt = styleCacheOrder_.begin();
                    styleCache_.emplace(std::move(cacheKey), StyleCacheEntry{ result, orderIt });
                }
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
                styleCacheOrder_.clear();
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
                styleCacheOrder_.clear();
            }
            ClearAllCaches();
            if (rootElement_) rootElement_->ReleaseDeviceResourcesRecursive();
            if (customTitleBar_) customTitleBar_->ReleaseDeviceResourcesRecursive();
            if (menuBar_) menuBar_->ReleaseDeviceResourcesRecursive();
            if (statusBar_) statusBar_->ReleaseDeviceResourcesRecursive();
            layoutNeeded_ = true;
            layoutInvalidated_ = true;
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
            MSG msg{};
            BOOL result = FALSE;
            while (IsWindow(hwnd_) &&
                (result = detail::GetMessageForLoop(msg, nullptr, 0, 0)) > 0) {
                // 不用 IsDialogMessage：它会把键盘消息当对话框导航吞掉（不派发），导致弹窗里
                // 英文/数字/Tab 全按不动（只有 IME 的 WM_IME_* 能穿透）。ZufyUI 自己处理 Tab 焦点导航。
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
            if (result == 0 && msg.message == WM_QUIT) {
                // GetMessage returns 0 after consuming WM_QUIT; repost it for
                // the outer application loop, matching a normal modal dialog.
                PostQuitMessage((int)msg.wParam);
            }
            else if (result == -1) {
                const DWORD error = GetLastError();
                detail::RecordError(L"MessageLoop",
                    L"GetMessage failed in RunModal (Windows error " +
                    std::to_wstring(error) + L")");
                modalExit = -1;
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

        bool IsRenderVisible() const {
            if (!hwnd_ || !IsWindow(hwnd_) || !IsWindowVisible(hwnd_) || IsIconic(hwnd_)) return false;
            DWORD cloaked = 0;
            if (SUCCEEDED(DwmGetWindowAttribute(hwnd_, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0)
                return false;
            return true;
        }

        // 由 UIElement 直接路由，多窗口互不干扰
        void MarkRepaint(UIElement* elem) {
            if (!elem) return;
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // 与帧绘制/显式 LockRender 临界区串行
            // 未限定范围的重绘必须覆盖元素自身，不能沿用此前更小的局部提示。
            pendingLocalDamage_.erase(elem->GetElementId());
            deferredRepaints_.erase(elem);
            pendingRepaint_.insert(elem);
            if (displayClock_.Running() && IsRenderVisible())
                displayClock_.Request();
        }
        void MarkRepaint(UIElement* elem, const Rect& localDamage) {
            if (!elem) return;
            const bool valid =
                std::isfinite(localDamage.x) && std::isfinite(localDamage.y) &&
                std::isfinite(localDamage.width) && std::isfinite(localDamage.height) &&
                localDamage.width > 0.0f && localDamage.height > 0.0f;
            if (!valid) {
                MarkRepaint(elem);
                return;
            }
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
            const uint64_t id = elem->GetElementId();
            // A whole-element request is already the wider assertion. A later
            // bounded hint must never shrink it back to a local rectangle in
            // the same transaction (otherwise child draw code outside that
            // hint keeps stale pixels). A deferred repaint has already lost
            // its local hints at the previous frame boundary, so it is whole
            // as well.
            const bool wholeAlreadyPending =
                deferredRepaints_.count(elem) != 0 ||
                (pendingRepaint_.count(elem) != 0 &&
                 pendingLocalDamage_.find(id) == pendingLocalDamage_.end());
            deferredRepaints_.erase(elem);
            pendingRepaint_.insert(elem);
            if (!wholeAlreadyPending)
                pendingLocalDamage_[id].push_back(localDamage.ToD2D());
            if (displayClock_.Running() && IsRenderVisible())
                displayClock_.Request();
        }
        // UIElement 析构时反向注销：pendingRepaint_ 里的裸指针不得指向已销毁元素（防将来有人解引用）
        void ForgetPendingRepaint(UIElement* elem) {
            if (!elem) return;
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
            pendingRepaint_.erase(elem);
            deferredRepaints_.erase(elem);
            pendingLocalDamage_.erase(elem->GetElementId());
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
            if (tooltipTarget_ == elem) {
                tooltipTarget_ = nullptr;
                tooltipProgress_ = 0.0f;
                tooltipRepaintPending_ = true;
            }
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
                        fullRedrawRequested_.store(true, std::memory_order_release);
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
                if (backdrop_ == Backdrop::Mica) {
                    DestroyWallpaperLayer();   // 壁纸文件/显示参数可能变化；下一帧按新 key 走进程级共享缓存
                    UpdateDCompBackdrop();
                }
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
                if (backdrop_ == Backdrop::Mica) {
                    DestroyWallpaperLayer();
                    UpdateDCompBackdrop();
                }
                InvalidateRect(hwnd_, nullptr, FALSE); UpdateTimerState(); return 0;
            case WM_TIMER:
                if (wParam == kPresentationTimer) { TickPresentation(); return 0; }
                if (wParam == kOverlaySyncTimer) { SyncOverlays(); return 0; }   // 浮窗兜底同步（16ms）
                if (OnWindowTimer((int)wParam)) return 0;
                if (frameworkTimers_.count((UINT_PTR)wParam)) { FireFrameworkTimer((UINT_PTR)wParam); return 0; }
                if (wParam == 1) {
                    FireDueDeadlines();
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
                        // A1：动画期间由 OnPaint 的 present 驱动下一帧；这里只在非动画期提交重绘，
                        // 避免 timer 与 present 自驱形成两条渲染驱动。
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
                if (wParam) fullRedrawRequested_.store(true, std::memory_order_release);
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
            if (tooltipTarget_ || tooltipProgress_ > 0.0f || lastTooltipDamageValid_)
                tooltipRepaintPending_ = true;
            tooltipTarget_ = nullptr;
            tooltipProgress_ = 0.0f;
        }

        void UpdateTooltip() {
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // 与绘制读取 tooltip 状态串行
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
                tooltipRepaintPending_ = true;
            }
        }
        bool HasRenderWork() const {
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // 与 MarkRepaint 共享临界区
            if (presentRetry_) return true;
            if (layoutInvalidated_ || focusDirty_ || !pendingRepaint_.empty()) return true;
            // 用上次合成收集到的活跃动画集合判断，避免每个 timer tick 都全树递归 HasActiveAnimation()
            if (!activeAnimScratch_.empty()) return true;
            // tooltip 的推进（500ms 延迟、渐显）由每次 timer tick 里的 UpdateTooltip() 完成，
            // 不需要"重绘"来驱动；真正要重绘只在它已经出现/正在渐显时。
            if (tooltipTarget_ || tooltipProgress_ > 0.0f || tooltipRepaintPending_) return true;
            // 注意：不要加"鼠标停在任何带 tooltip 的元素上就恒为 true" —— 会让定时器每 16ms 全窗重绘一次，白烧 CPU。
            return false;
        }
        void FireDueDeadlines() {
            if (deadlines_.empty()) return;
            const uint64_t now = GetTickCount64();
            std::vector<std::function<void()>> due;
            for (auto it = deadlines_.begin(); it != deadlines_.end();) {
                if (it->second.dueTickMs <= now) {
                    due.push_back(std::move(it->second.callback));
                    it = deadlines_.erase(it);
                }
                else ++it;
            }
            for (auto& callback : due)
                detail::InvokeGuarded(L"Deadline", L"window deadline callback threw", callback);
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
            ComposeImpl(elem, rt, PaintTraversal{});
        }
        // ComposeImpl / DrawDirtyCaches 共用的绘制遍历状态。clip 始终在窗口根坐标系中累计；
        // transform 是该元素收到的累计子元素变换。这样缓存预通道和正式合成使用同一套可见性判定。
        struct PaintTraversal {
            D2D1_RECT_F clip = D2D1::RectF(-FLT_MAX, -FLT_MAX, FLT_MAX, FLT_MAX);
            bool hasClip = false;
            D2D1::Matrix3x2F transform = D2D1::Matrix3x2F::Identity();
        };
        struct PaintOpMeta {
            uint64_t elementId = 0;
            uint64_t generation = 0;
            uint64_t revision = 0;
            D2D1::Matrix3x2F transform = D2D1::Matrix3x2F::Identity();
            D2D1_RECT_F localBounds{};
            D2D1_RECT_F worldBounds{};
            D2D1_RECT_F effectiveClip{};
            bool hasClip = false;
        };
        std::vector<PaintOpMeta> currentPaintOps_;
        std::vector<PaintOpMeta> previousPaintOps_;
        bool collectPaintOps_ = false;
        std::vector<D2D1_RECT_F> pendingExternalDamage_;

        static D2D1_RECT_F TransformPaintRect(const D2D1_RECT_F& r, const D2D1::Matrix3x2F& m) {
            auto tx = [&](float x, float y, float* ox, float* oy) {
                *ox = x * m._11 + y * m._21 + m._31;
                *oy = x * m._12 + y * m._22 + m._32;
            };
            float xs[4], ys[4];
            tx(r.left, r.top, &xs[0], &ys[0]);
            tx(r.right, r.top, &xs[1], &ys[1]);
            tx(r.right, r.bottom, &xs[2], &ys[2]);
            tx(r.left, r.bottom, &xs[3], &ys[3]);
            return D2D1::RectF(min(min(xs[0], xs[1]), min(xs[2], xs[3])),
                min(min(ys[0], ys[1]), min(ys[2], ys[3])),
                max(max(xs[0], xs[1]), max(xs[2], xs[3])),
                max(max(ys[0], ys[1]), max(ys[2], ys[3])));
        }
        static bool PaintRectOutside(const D2D1_RECT_F& r, const D2D1_RECT_F& clip) {
            return r.right <= clip.left || r.left >= clip.right ||
                r.bottom <= clip.top || r.top >= clip.bottom;
        }
        static D2D1_RECT_F IntersectPaintRects(const D2D1_RECT_F& a, const D2D1_RECT_F& b) {
            return D2D1::RectF(max(a.left, b.left), max(a.top, b.top),
                min(a.right, b.right), min(a.bottom, b.bottom));
        }
        static D2D1_RECT_F IntersectPaintRects(const D2D1_RECT_F& a, const D2D1_RECT_F& b,
                                               bool* empty) {
            D2D1_RECT_F result = IntersectPaintRects(a, b);
            if (empty) *empty = result.right <= result.left || result.bottom <= result.top;
            return result;
        }

        // 元素自己的实际绘制范围（含显式 bleed 与阴影外沿），
        // 与是否启用离屏缓存无关；不代表子元素边界。
        D2D1_RECT_F ElementPaintBounds(UIElement* elem) const {
            D2D1_RECT_F r = elem->GetArrangedRect().ToD2D();
            const float bleed = elem->GetBleed() + elem->GetShadowExtent();
            r.left -= bleed; r.top -= bleed; r.right += bleed; r.bottom += bleed;
            return r;
        }

        bool ResolvePaintTraversal(UIElement* elem, const PaintTraversal& parent,
                                   PaintTraversal& resolved) const {
            if (!elem || !elem->IsVisible()) return false;
            const D2D1_RECT_F bounds = TransformPaintRect(ElementPaintBounds(elem), parent.transform);
            if (parent.hasClip && PaintRectOutside(bounds, parent.clip)) return false;

            resolved = parent;
            if (auto c = elem->GetClipRect()) {
                const D2D1_RECT_F localClip = TransformPaintRect(*c, parent.transform);
                if (parent.hasClip) {
                    bool empty = false;
                    resolved.clip = IntersectPaintRects(parent.clip, localClip, &empty);
                    if (empty) return false;
                }
                else {
                    resolved.clip = localClip;
                }
                resolved.hasClip = true;
            }
            return true;
        }

        // Provider / 模板的分层绘制覆盖；裁剪和变换由控件逻辑统一管理，Provider 不参与。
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

        void CollectPaintOpsRecursive(UIElement* elem, const PaintTraversal& parentState) {
            PaintTraversal state;
            if (!ResolvePaintTraversal(elem, parentState, state)) return;
            PaintOpMeta op;
            op.elementId = elem->GetElementId();
            op.generation = elem->GetElementGeneration();
            op.revision = elem->GetVisualRevision();
            op.transform = state.transform;
            op.localBounds = ElementPaintBounds(elem);
            op.worldBounds = TransformPaintRect(op.localBounds, state.transform);
            op.hasClip = state.hasClip;
            op.effectiveClip = state.hasClip
                ? IntersectPaintRects(op.worldBounds, state.clip)
                : op.worldBounds;
            currentPaintOps_.push_back(op);
            for (UIElement* child : elem->GetChildren()) {
                if (!child || !child->ParticipatesInLayout()) continue;
                PaintTraversal childState = state;
                childState.transform = state.transform * elem->GetChildRenderTransform(child);
                CollectPaintOpsRecursive(child, childState);
            }
        }

        void CollectPaintPlanPrepass() {
            D2D1_RECT_F full = D2D1::RectF(0.0f, 0.0f, clientWidthDip_, clientHeightDip_);
            const PaintTraversal rootPaint{ full, true, D2D1::Matrix3x2F::Identity() };
            for (UIElement* e : npBefore_) CollectPaintOpsRecursive(e, rootPaint);
            if (rootElement_) CollectPaintOpsRecursive(rootElement_.get(), rootPaint);
            for (UIElement* e : npAfter_) CollectPaintOpsRecursive(e, rootPaint);
        }

        // Damage oracle from the current/previous PaintPlan. Unlike pending
        // element bounds, it also covers visual-only changes: stale pixels of
        // a shrinking element (old bounds), element additions/removals, paint
        // order, clip changes, and child transform matrices (old + new world
        // bounds). The result is in DIPs and does not mutate statistics.
        std::vector<D2D1_RECT_F> ComputeTrackedDamageRects() {
            std::unordered_map<uint64_t, const PaintOpMeta*> oldById;
            std::unordered_map<uint64_t, size_t> oldOrder;
            oldById.reserve(previousPaintOps_.size() * 2 + 1);
            oldOrder.reserve(previousPaintOps_.size() * 2 + 1);
            std::unordered_set<uint64_t> currentIds;
            currentIds.reserve(currentPaintOps_.size() * 2 + 1);
            for (const PaintOpMeta& cur : currentPaintOps_) currentIds.insert(cur.elementId);
            size_t oldCommonIndex = 0;
            for (size_t i = 0; i < previousPaintOps_.size(); ++i) {
                const PaintOpMeta& op = previousPaintOps_[i];
                oldById[op.elementId] = &op;
                if (currentIds.count(op.elementId)) oldOrder[op.elementId] = oldCommonIndex++;
            }
            std::vector<D2D1_RECT_F> diff;
            auto paintBounds = [](const PaintOpMeta& op) {
                if (!op.hasClip) return op.worldBounds;
                return IntersectPaintRects(op.worldBounds, op.effectiveClip);
            };
            auto hintedBounds = [](const D2D1_RECT_F& localHint, const PaintOpMeta& op) {
                D2D1_RECT_F mapped = TransformPaintRect(localHint, op.transform);
                if (op.hasClip) mapped = IntersectPaintRects(mapped, op.effectiveClip);
                return mapped;
            };
            auto sameRect = [](const D2D1_RECT_F& a, const D2D1_RECT_F& b) {
                return a.left == b.left && a.top == b.top &&
                    a.right == b.right && a.bottom == b.bottom;
            };
            auto include = [&](const D2D1_RECT_F& r) {
                if (r.right <= r.left || r.bottom <= r.top) return;
                if (!std::isfinite(r.left) || !std::isfinite(r.top) ||
                    !std::isfinite(r.right) || !std::isfinite(r.bottom)) return;
                diff.push_back(r);
            };
            size_t currentCommonIndex = 0;
            for (const PaintOpMeta& cur : currentPaintOps_) {
                auto it = oldById.find(cur.elementId);
                if (it == oldById.end()) {
                    include(paintBounds(cur));
                    continue;
                }
                const PaintOpMeta& old = *it->second;
                const bool sameMatrix =
                    old.transform._11 == cur.transform._11 && old.transform._12 == cur.transform._12 &&
                    old.transform._21 == cur.transform._21 && old.transform._22 == cur.transform._22 &&
                    old.transform._31 == cur.transform._31 && old.transform._32 == cur.transform._32;
                const bool sameClip = old.hasClip == cur.hasClip &&
                    (!cur.hasClip || (old.effectiveClip.left == cur.effectiveClip.left &&
                        old.effectiveClip.top == cur.effectiveClip.top &&
                        old.effectiveClip.right == cur.effectiveClip.right &&
                        old.effectiveClip.bottom == cur.effectiveClip.bottom));
                auto oi = oldOrder.find(cur.elementId);
                bool orderChanged = false;
                if (oi != oldOrder.end()) {
                    orderChanged = oi->second != currentCommonIndex;
                    ++currentCommonIndex;
                }
                if (old.revision != cur.revision || !sameMatrix || !sameClip || orderChanged) {
                    const bool geometryChanged =
                        old.generation != cur.generation ||
                        !sameMatrix || !sameClip || orderChanged ||
                        !sameRect(old.localBounds, cur.localBounds);
                    auto hint = pendingLocalDamage_.find(cur.elementId);
                    if (!geometryChanged && hint != pendingLocalDamage_.end() &&
                        !hint->second.empty()) {
                        // RequestRepaint(localRect) is an explicit assertion that
                        // this element only changed within that known range.
                        // Map it through both plans so transforms/clips changing
                        // independently still fall back to whole-element bounds.
                        for (const D2D1_RECT_F& localHint : hint->second) {
                            include(hintedBounds(localHint, old));
                            include(hintedBounds(localHint, cur));
                        }
                    }
                    else {
                        include(paintBounds(old));
                        include(paintBounds(cur));
                    }
                }
            }
            for (const PaintOpMeta& old : previousPaintOps_)
                if (!currentIds.count(old.elementId)) include(paintBounds(old));
            return diff;
        }

        void ComposeImpl(UIElement* elem, ID2D1RenderTarget* rt, const PaintTraversal& parentState) {
            PaintTraversal state;
            if (!ResolvePaintTraversal(elem, parentState, state)) return;
            if (collectPaintOps_) {
                PaintOpMeta op;
                op.elementId = elem->GetElementId();
                op.generation = elem->GetElementGeneration();
                op.revision = elem->GetVisualRevision();
                op.transform = state.transform;
                op.localBounds = ElementPaintBounds(elem);
                op.worldBounds = TransformPaintRect(op.localBounds, state.transform);
                op.hasClip = state.hasClip;
                op.effectiveClip = state.hasClip
                    ? IntersectPaintRects(op.worldBounds, state.clip)
                    : op.worldBounds;
                currentPaintOps_.push_back(op);
            }

            // 应用本元素裁剪（D2D 会随当前变换应用它；累计状态中用同一变换得到根坐标 clip）。
            bool clipPushed = false;
            if (auto c = elem->GetClipRect()) {
                rt->PushAxisAlignedClip(*c, D2D1_ANTIALIAS_MODE_ALIASED);
                clipPushed = true;
            }

            // A cache bitmap is usable only after its offscreen EndDraw
            // succeeded. If creation or rebuild failed, paint this element
            // directly through the normal path instead of blitting a stale or
            // partially written bitmap.
            bool drewFromCache = false;
            if (elem->UseCache()) {
                EnsureCache(elem);
                if (elem->cacheBitmap_ && elem->cacheValid_) {
                    elem->cacheLastVisibleFrame_ = renderFrameSerial_;
                    elem->cacheLastVisibleTick_ = cacheFrameTick_;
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
                    drewFromCache = true;
                }
            }
            if (!drewFromCache) {
                // Uncached elements and failed cache rebuilds both take this
                // direct path so content remains visible while recovery retries.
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
                deferredRepaints_.erase(elem);
            }

            // 递归处理子元素
            for (auto* child : elem->GetChildren()) {
                // 不参与布局的元素由 Window 的 before/after 通道单独绘制，这里必须跳过，
                // 否则若它被用户塞进了 root 树，会被画两次。
                if (!child->ParticipatesInLayout()) continue;
                D2D1::Matrix3x2F childTransform = elem->GetChildRenderTransform(child);
                bool hasTransform = !childTransform.IsIdentity();
                PaintTraversal childState = state;
                childState.transform = state.transform * childTransform;

                if (hasTransform) {
                    D2D1::Matrix3x2F oldTransform;
                    rt->GetTransform(&oldTransform);
                    rt->SetTransform(oldTransform * childTransform);
                    ComposeImpl(child, rt, childState);
                    rt->SetTransform(oldTransform);
                }
                else {
                    ComposeImpl(child, rt, childState);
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
        struct TooltipVisual {
            ComPtr<IDWriteTextLayout> layout;
            StyleSnapshot style;
            StyleCorners corners{};
            Thickness padding{};
            D2D1_RECT_F rect{};
            D2D1_RECT_F damage{};
            float padLeft = 0.0f, padTop = 0.0f, padRight = 0.0f, padBottom = 0.0f;
            bool valid = false;
        };

        // Geometry used by both DamagePlan and the actual draw. Keeping one
        // implementation prevents the reported Tooltip range from drifting
        // from the pixels the renderer later paints.
        bool BuildTooltipVisual(const UIElement* styleTarget,
                                const std::wstring& text,
                                const std::wstring& description,
                                const D2D1_POINT_2F& anchorPt,
                                float canvasWidth, float canvasHeight,
                                TooltipVisual& out) {
            out = TooltipVisual{};
            FontSpec tooltipFont = FontManager::Instance().GetGlobalFont();
            tooltipFont.size = clamp(tooltipFont.size, 11.0f, 13.0f);
            auto fmt = FontManager::Instance().GetFormat(tooltipFont);
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            if (!fmt || !factory) return false;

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
            out.style = tooltipStyle;
            const FontSpec effectiveFont = tooltipStyle.GetFont(
                StyleTokens::Font, tooltipFont);
            fmt = FontManager::Instance().GetFormat(effectiveFont);
            if (!fmt) return false;
            FormatTooltipStyle(tooltipStyle, out);

            D2D1_SIZE_F sz = D2D1::SizeF(canvasWidth, canvasHeight);
            const float margin = 4.0f;
            float maxTextWidth = min(320.0f,
                sz.width - margin * 2.0f - out.padLeft - out.padRight);
            if (maxTextWidth < 40.0f) maxTextWidth = 40.0f;
            float maxTextHeight = sz.height - margin * 2.0f - out.padTop - out.padBottom;
            if (maxTextHeight < 20.0f) maxTextHeight = 20.0f;

            const std::wstring composed = description.empty()
                ? text : (text + L"\n" + description);
            factory->CreateTextLayout(composed.c_str(), (UINT32)composed.length(), fmt,
                                      maxTextWidth, maxTextHeight, &out.layout);
            if (out.layout) {
                // 布局高度先按整窗上限创建用于测量；这里必须用 NEAR。
                // 若用 CENTER，文字会居中到“整窗高度”而非随后计算出的 Tooltip 高度，
                // 最终落到裁剪框之外，表现就是只有白色圆角背景、没有文字。
                out.layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
                out.layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                out.layout->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
                DWRITE_TRIMMING trimming{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                ComPtr<IDWriteInlineObject> ellipsis;
                if (SUCCEEDED(factory->CreateEllipsisTrimmingSign(fmt, &ellipsis)))
                    out.layout->SetTrimming(&trimming, ellipsis.Get());
                out.layout->SetMaxWidth(maxTextWidth);
                out.layout->SetMaxHeight(maxTextHeight);
            }

            DWRITE_TEXT_METRICS tm{};
            if (out.layout) out.layout->GetMetrics(&tm);
            float tw = (tm.width > 0.0f ? tm.width : 20.0f);
            float th = (tm.height > 0.0f ? tm.height : 16.0f);
            if (tw > maxTextWidth) tw = maxTextWidth;
            if (th > maxTextHeight) th = maxTextHeight;
            float w = tw + out.padLeft + out.padRight;
            float h = th + out.padTop + out.padBottom;

            float x = anchorPt.x - w / 2.0f;
            float y = anchorPt.y - h - 14.0f;
            if (x < margin) x = margin;
            if (x + w > sz.width - margin) x = sz.width - w - margin;
            if (x < margin) x = margin;
            if (y < margin) y = anchorPt.y + 18.0f;
            if (y + h > sz.height - margin) y = sz.height - h - margin;
            if (y < margin) y = margin;

            out.rect = D2D1::RectF(x, y, x + w, y + h);
            const float shadowBlur = tooltipStyle.GetFloat(
                StyleTokens::ShadowBlur, 5.0f);
            const float shadowPad = max(4.0f, shadowBlur + 6.0f);
            out.damage = D2D1::RectF(
                max(0.0f, x - shadowPad),
                max(0.0f, y - shadowPad),
                min(canvasWidth, x + w + shadowPad),
                min(canvasHeight, y + h + shadowPad));
            out.valid = out.damage.right > out.damage.left &&
                out.damage.bottom > out.damage.top;
            return out.valid;
        }

        static void FormatTooltipStyle(const StyleSnapshot& tooltipStyle,
                                       TooltipVisual& out) {
            const Thickness padding = tooltipStyle.GetThickness(
                StyleTokens::Padding, Thickness(10.0f, 6.0f, 10.0f, 6.0f));
            out.padding = padding;
            out.padLeft = max(0.0f, padding.left);
            out.padTop = max(0.0f, padding.top);
            out.padRight = max(0.0f, padding.right);
            out.padBottom = max(0.0f, padding.bottom);
            out.corners = tooltipStyle.GetCorners(
                StyleTokens::CornerRadius, StyleCorners(6.0f));
        }

        void DrawToolTip(ID2D1RenderTarget* rt, const UIElement* styleTarget,
                         const std::wstring& text,
                         const std::wstring& description,
                         const D2D1_POINT_2F& anchorPt, float alpha) {
            if (!rt) return;
            const D2D1_SIZE_F sz = rt->GetSize();
            TooltipVisual visual;
            if (!BuildTooltipVisual(styleTarget, text, description, anchorPt,
                                    sz.width, sz.height, visual))
                return;
            alpha = clamp(alpha, 0.0f, 1.0f);
            const Theme& tooltipTheme = ThemeManager::AppTheme();
            const StyleSnapshot& tooltipStyle = visual.style;
            const D2D1_RECT_F& rr = visual.rect;
            const float x = rr.left, y = rr.top;
            const float w = rr.right - rr.left, h = rr.bottom - rr.top;
            const float padLeft = visual.padLeft, padTop = visual.padTop;
            const float padRight = visual.padRight, padBottom = visual.padBottom;
            const StyleCorners& tooltipCorners = visual.corners;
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
            if (visual.layout && fg) {
                // 裁剪到 tooltip 框内 —— 彻底保证文字不会画到外面
                rt->PushAxisAlignedClip(D2D1::RectF(x + padLeft, y + padTop,
                    x + w - padRight, y + h - padBottom),
                                        D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                rt->DrawTextLayout(D2D1::Point2F(x + padLeft, y + padTop),
                    visual.layout.Get(), fg.Get());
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
        void DrawDirtyCaches(UIElement* elem, const PaintTraversal& parentState = PaintTraversal{}) {
            PaintTraversal state;
            if (!ResolvePaintTraversal(elem, parentState, state)) return;
            if (elem->UseCache()) {
                EnsureCache(elem);
                if (elem->cacheBitmap_ && cacheContext_ &&
                    (pendingRepaint_.count(elem) || deferredRepaints_.count(elem) || !elem->cacheValid_)) {
                    // Invalidate before touching the target. If BeginDraw or
                    // EndDraw fails, the old bitmap contents are not trusted;
                    // ComposeImpl will fall back to direct painting.
                    elem->cacheValid_ = false;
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
                        deferredRepaints_.erase(elem);
                    }
                }
            }
            for (auto* child : elem->GetChildren()) {
                if (!child->ParticipatesInLayout()) continue;   // 不参与布局的由 before/after 通道单独处理
                PaintTraversal childState = state;
                childState.transform = state.transform * elem->GetChildRenderTransform(child);
                DrawDirtyCaches(child, childState);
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
                    // 元素缓存 = ID2D1Bitmap1(TARGET)（device-scoped）：可被共享同一 D2D device 的其它 DC 读取。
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
            deferredRepaints_.clear();
        }

        RenderCacheStats CollectRenderCacheStats(uint64_t frameSerial) const {
            RenderCacheStats stats;
            const auto visit = [&](UIElement* elem, const auto& self) -> void {
                if (!elem) return;
                if (elem->cacheBitmap_) {
                    const D2D1_SIZE_U px = elem->cacheBitmap_->GetPixelSize();
                    const uint64_t bytes = (uint64_t)px.width * (uint64_t)px.height * 4ull;
                    stats.bytes += bytes;
                    ++stats.entries;
                    if (elem->cacheLastVisibleFrame_ == frameSerial) {
                        stats.visibleBytes += bytes;
                        ++stats.visibleEntries;
                    } else {
                        stats.offscreenBytes += bytes;
                        ++stats.offscreenEntries;
                    }
                }
                for (UIElement* child : elem->GetChildren()) self(child, self);
            };
            visit(rootElement_.get(), visit);
            visit(customTitleBar_.get(), visit);
            visit(menuBar_.get(), visit);
            visit(statusBar_.get(), visit);
            stats.peakBytes = renderCacheStats_.peakBytes;
            stats.evictedBytes = renderCacheStats_.evictedBytes;
            stats.evictions = renderCacheStats_.evictions;
            stats.bypasses = renderCacheStats_.bypasses;
            if (stats.bytes > stats.peakBytes) stats.peakBytes = stats.bytes;
            return stats;
        }

        uint64_t TrimRenderCacheInternal(bool force, unsigned long long nowTick) {
            struct Entry { UIElement* element; uint64_t bytes; unsigned long long lastTick; };
            std::vector<Entry> offscreen;
            const auto collect = [&](UIElement* elem, const auto& self) -> void {
                if (!elem) return;
                if (elem->cacheBitmap_) {
                    const D2D1_SIZE_U px = elem->cacheBitmap_->GetPixelSize();
                    const uint64_t bytes = (uint64_t)px.width * (uint64_t)px.height * 4ull;
                    if (elem->cacheLastVisibleFrame_ != renderFrameSerial_)
                        offscreen.push_back({ elem, bytes, elem->cacheLastVisibleTick_ });
                }
                for (UIElement* child : elem->GetChildren()) self(child, self);
            };
            collect(rootElement_.get(), collect);
            collect(customTitleBar_.get(), collect);
            collect(menuBar_.get(), collect);
            collect(statusBar_.get(), collect);
            auto evict = [&](const Entry& entry) -> uint64_t {
                if (!entry.element || !entry.element->cacheBitmap_) return 0;
                const D2D1_SIZE_U px = entry.element->cacheBitmap_->GetPixelSize();
                const uint64_t bytes = (uint64_t)px.width * (uint64_t)px.height * 4ull;
                entry.element->cacheBitmap_.Reset();
                entry.element->cacheValid_ = false;
                entry.element->cacheLastVisibleFrame_ = 0;
                entry.element->cacheLastVisibleTick_ = 0;
                return bytes;
            };
            uint64_t released = 0;
            const RenderCachePolicy policy = GetRenderCachePolicy();
            if (force) {
                for (const Entry& entry : offscreen) released += evict(entry);
            } else if (policy.enabled) {
                // Expire entries that have been offscreen past the grace first.
                for (const Entry& entry : offscreen) {
                    const bool stale = policy.byteBudget == 0 ||
                        (nowTick >= entry.lastTick &&
                         nowTick - entry.lastTick >= policy.offscreenGraceMs);
                    if (stale) released += evict(entry);
                }
                RenderCacheStats current = CollectRenderCacheStats(renderFrameSerial_);
                if (current.bytes > policy.byteBudget) {
                    uint64_t excess = current.bytes - policy.byteBudget;
                    std::vector<Entry> lru;
                    lru.reserve(offscreen.size());
                    for (const Entry& entry : offscreen)
                        if (entry.element && entry.element->cacheBitmap_) lru.push_back(entry);
                    std::sort(lru.begin(), lru.end(), [](const Entry& a, const Entry& b) {
                        return a.lastTick < b.lastTick;
                    });
                    for (const Entry& entry : lru) {
                        if (excess == 0) break;
                        const uint64_t bytes = evict(entry);
                        released += bytes;
                        excess = bytes >= excess ? 0 : excess - bytes;
                    }
                }
            }
            RenderCacheStats stats = CollectRenderCacheStats(renderFrameSerial_);
            stats.evictedBytes += released;
            if (released) ++stats.evictions;
            if (stats.bytes > stats.peakBytes) stats.peakBytes = stats.bytes;
            renderCacheStats_ = stats;
            return released;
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

        // Build one aliased vector mask for the disjoint physical dirty rects.
        // The scene and overlays are still rendered once per frame under this
        // layer; only pixels inside the planned damage region are touched.
        ComPtr<ID2D1PathGeometry> CreateDamageRegionGeometry(
            const std::vector<RECT>& rects, float pixelScale) {
            if (rects.empty() || pixelScale <= 0.0f || !renderTarget_) return nullptr;
            ComPtr<ID2D1Factory> factory;
            renderTarget_->GetFactory(&factory);
            ComPtr<ID2D1PathGeometry> geometry;
            ComPtr<ID2D1GeometrySink> sink;
            if (!factory || FAILED(factory->CreatePathGeometry(&geometry)) || !geometry ||
                FAILED(geometry->Open(&sink)) || !sink) return nullptr;
            sink->SetFillMode(D2D1_FILL_MODE_WINDING);
            for (const RECT& r : rects) {
                if (r.right <= r.left || r.bottom <= r.top) continue;
                const float l = (float)r.left / pixelScale;
                const float t = (float)r.top / pixelScale;
                const float rr = (float)r.right / pixelScale;
                const float b = (float)r.bottom / pixelScale;
                sink->BeginFigure(D2D1::Point2F(l, t), D2D1_FIGURE_BEGIN_FILLED);
                sink->AddLine(D2D1::Point2F(rr, t));
                sink->AddLine(D2D1::Point2F(rr, b));
                sink->AddLine(D2D1::Point2F(l, b));
                sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            }
            if (FAILED(sink->Close())) return nullptr;
            return geometry;
        }

        // 单帧渲染：合成 → 交换链后备缓冲 → Present；返回 EndDraw/Present 的 HRESULT。
        // 只在 UI 线程调用（单线程渲染）。
        HRESULT RenderFrame() {
            // OLE DoDragDrop 会分发本线程的 WM_PAINT。此时继续在嵌套消息循环里
            // EndDraw 会让部分显卡驱动的资源回收路径触发堆损坏；拖拽影像由系统负责，
            // 源窗口保持上一帧，松开后下一帧统一补绘即可。
            const bool _dbg = detail::DebugEnabled();
            const double _t0 = _dbg ? detail::NowMs() : 0.0;
            const PresentDamagePolicy damagePolicy = GetPresentDamagePolicy();
            PresentDamageStats frameDamageStats = presentDamageStats_;
            detail::LastFrameInspection inspection;
            if (_dbg) {
                inspection.policyMode = (int)damagePolicy.mode;
                inspection.policySource = presentDamagePolicyOverride_.has_value() ? 1 : 0;
                inspection.policyMaxDirtyRects = damagePolicy.maxDirtyRects;
                inspection.policyFullAreaRatio = damagePolicy.fullRepaintAreaRatio;
                inspection.policyAcrylicPartial = damagePolicy.allowAcrylicContentPartial;
                inspection.beforeDirtyRectsPredicted = frameDamageStats.dirtyRectsPredicted;
                inspection.beforePixelsComposed = frameDamageStats.pixelsComposed;
            }
            ++frameDamageStats.framesScheduled;
            const bool inspectionFullRequested = _dbg &&
                (fullRedrawRequested_.load(std::memory_order_acquire) || fullRedrawInFlight_);
            if (fullRedrawRequested_.exchange(false, std::memory_order_acq_rel))
                fullRedrawInFlight_ = true;
            RECT clientRc{};
            GetClientRect(hwnd_, &clientRc);
            const uint64_t clientPixels =
                (uint64_t)max(0L, clientRc.right - clientRc.left) *
                (uint64_t)max(0L, clientRc.bottom - clientRc.top);
            bool swapBackBufferMatchesClient = false;
            if (swapBackBuffer_) {
                const D2D1_SIZE_U px = swapBackBuffer_->GetPixelSize();
                swapBackBufferMatchesClient =
                    px.width == (UINT)max(0L, clientRc.right - clientRc.left) &&
                    px.height == (UINT)max(0L, clientRc.bottom - clientRc.top);
            }
            const bool hasReusableBaseline = hasPresentedBaseline_ &&
                swapBackBufferMatchesClient;
            std::vector<UIElement*> repaintSnapshot;
            repaintSnapshot.reserve(pendingRepaint_.size());
            for (UIElement* elem : pendingRepaint_)
                if (elem && elem->GetWindow() == this && elem->IsVisible())
                    repaintSnapshot.push_back(elem);
            ++renderFrameSerial_;
            if (_dbg) inspection.renderSerial = renderFrameSerial_;
            cacheFrameTick_ = GetTickCount64();
            currentPaintOps_.clear();
            CollectPaintPlanPrepass();
            collectPaintOps_ = false;
            // Collect every damage seed in client DIPs. Nothing is collapsed to
            // a frame-wide union here: separate old/new/overlay/tooltip regions
            // stay separate until the physical-pixel planner below.
            std::vector<D2D1_RECT_F> damageSeeds;
            auto includeDamageRect = [&](const D2D1_RECT_F& raw) {
                const D2D1_RECT_F r = IntersectPaintRects(
                    raw, D2D1::RectF(0.0f, 0.0f, clientWidthDip_, clientHeightDip_));
                if (r.right <= r.left || r.bottom <= r.top) return;
                if (!std::isfinite(r.left) || !std::isfinite(r.top) ||
                    !std::isfinite(r.right) || !std::isfinite(r.bottom)) return;
                damageSeeds.push_back(r);
            };
            const std::vector<D2D1_RECT_F> trackedDamageRects = ComputeTrackedDamageRects();
            if (_dbg) inspection.trackedDiffDip = trackedDamageRects;
            for (const D2D1_RECT_F& r : trackedDamageRects) includeDamageRect(r);
            if (_dbg) inspection.externalDip = pendingExternalDamage_;
            for (const D2D1_RECT_F& r : pendingExternalDamage_) includeDamageRect(r);
            pendingExternalDamage_.clear();
            // PendingRepaint is only a dirty *hint*. The actual damage bounds
            // must come from this frame's PaintPlan because they need all
            // ancestor transforms and clips applied. In particular, an
            // off-viewport element (for example a live status label above the
            // scroll viewport) may request repaint without changing a pixel;
            // its raw local rect must never turn into a full-window fallback.
            std::unordered_set<uint64_t> pendingVisibleIds;
            pendingVisibleIds.reserve(repaintSnapshot.size() * 2 + 1);
            for (UIElement* elem : repaintSnapshot) {
                pendingVisibleIds.insert(elem->GetElementId());
            }
            for (const PaintOpMeta& op : currentPaintOps_) {
                if (!pendingVisibleIds.count(op.elementId)) continue;
                D2D1_RECT_F b{};
                auto hint = pendingLocalDamage_.find(op.elementId);
                if (hint != pendingLocalDamage_.end() && !hint->second.empty()) {
                    for (const D2D1_RECT_F& localHint : hint->second) {
                        b = TransformPaintRect(localHint, op.transform);
                        if (op.hasClip) b = IntersectPaintRects(b, op.effectiveClip);
                        if (_dbg) inspection.hintOrPendingDip.push_back(b);
                        includeDamageRect(b);
                    }
                }
                else {
                    b = op.hasClip
                        ? IntersectPaintRects(op.worldBounds, op.effectiveClip)
                        : op.worldBounds;
                    if (_dbg) inspection.hintOrPendingDip.push_back(b);
                    includeDamageRect(b);
                }
            }
            // Focus is a bounded visual state, not a reason to repaint the whole
            // window. The old target is needed to clear its focus style/ring;
            // the new target uses the real clipped PaintOp bounds expanded by
            // the ring stroke.
            D2D1_RECT_F currentFocusDamage = D2D1::RectF(0.0f, 0.0f, 0.0f, 0.0f);
            bool currentFocusDamageValid = false;
            if (focusedElement_) {
                const uint64_t focusId = focusedElement_->GetElementId();
                for (const PaintOpMeta& op : currentPaintOps_) {
                    if (op.elementId != focusId) continue;
                    D2D1_RECT_F fr = op.hasClip
                        ? IntersectPaintRects(op.worldBounds, op.effectiveClip)
                        : op.worldBounds;
                    if (fr.right <= fr.left || fr.bottom <= fr.top) break;
                    fr.left -= 2.0f; fr.top -= 2.0f;
                    fr.right += 2.0f; fr.bottom += 2.0f;
                    fr = IntersectPaintRects(
                        fr, D2D1::RectF(0.0f, 0.0f, clientWidthDip_, clientHeightDip_));
                    currentFocusDamage = fr;
                    currentFocusDamageValid = fr.right > fr.left && fr.bottom > fr.top;
                    break;
                }
            }
            if (focusDirty_) {
                auto includeFocus = [&](const D2D1_RECT_F& fr, bool valid) {
                    if (valid) includeDamageRect(fr);
                };
                includeFocus(lastFocusDamageDip_, lastFocusDamageValid_);
                includeFocus(currentFocusDamage, currentFocusDamageValid);
            }
            lastFocusDamageDip_ = currentFocusDamage;
            lastFocusDamageValid_ = currentFocusDamageValid;
            if (_dbg && currentFocusDamageValid) inspection.focusCurrentDip.push_back(currentFocusDamage);

            // Tooltip is drawn after overlays, but its geometry is deterministic.
            // Add old ∪ new so fade-out/shrink never leaves stale pixels and no
            // active tooltip needs to disable partial presentation globally.
            D2D1_RECT_F currentTooltipDamage{};
            bool currentTooltipDamageValid = false;
            if (tooltipTarget_ && tooltipProgress_ > 0.001f) {
                const std::wstring tip = tooltipTarget_->GetToolTip();
                if (!tip.empty()) {
                    TooltipVisual tooltipVisual;
                    if (BuildTooltipVisual(tooltipTarget_, tip,
                            tooltipTarget_->GetToolTipDescription(),
                            tooltipAnchorPt_, clientWidthDip_, clientHeightDip_,
                            tooltipVisual)) {
                        currentTooltipDamage = tooltipVisual.damage;
                        currentTooltipDamageValid = currentTooltipDamage.right > currentTooltipDamage.left &&
                            currentTooltipDamage.bottom > currentTooltipDamage.top;
                    }
                }
            }
            if (currentTooltipDamageValid || lastTooltipDamageValid_) {
                if (lastTooltipDamageValid_) includeDamageRect(lastTooltipDamageDip_);
                if (currentTooltipDamageValid) includeDamageRect(currentTooltipDamage);
            }
            lastTooltipDamageDip_ = currentTooltipDamage;
            lastTooltipDamageValid_ = currentTooltipDamageValid;
            tooltipRepaintPending_ = false;
            if (_dbg && currentTooltipDamageValid) inspection.tooltipCurrentDip.push_back(currentTooltipDamage);

            // Range-aware overlays are measured before Compose. A callback that
            // declares nothing (or a legacy two-argument subscriber) keeps the
            // conservative full-window fallback. The previous union is included
            // so a shrinking/vanishing overlay is erased correctly.
            const OverlaySignal::DamagePlan overlayPlan =
                UIZSignals::DrawOverlay.CollectDamage(this);
            if (_dbg) {
                inspection.previousOverlayRequiresFull = lastOverlayRequiresFull_;
                inspection.overlayPreviousDip = lastOverlayDamageDip_;
                inspection.overlayHasSubscribers = overlayPlan.hasSubscribers;
                inspection.overlayHasDamage = overlayPlan.hasDamage;
                inspection.overlayRequiresFull = overlayPlan.hasSubscribers && overlayPlan.requiresFullWindow;
                for (const Rect& r : overlayPlan.damageRects)
                    inspection.overlayCurrentDip.push_back(r.ToD2D());
            }
            const bool overlayCurrentUnknown = overlayPlan.hasSubscribers &&
                overlayPlan.requiresFullWindow;
            // An unknown (legacy/undeclared) painter may have written anywhere.
            // Once it disappears or becomes bounded, erase its previous pixels
            // with one full frame even if another bounded overlay remains.
            const bool overlayRequiresFull = overlayCurrentUnknown ||
                (lastOverlayRequiresFull_ && !overlayCurrentUnknown);
            const bool overlayHasBoundedDamage = overlayPlan.hasSubscribers &&
                !overlayPlan.requiresFullWindow && overlayPlan.hasDamage;
            if (overlayHasBoundedDamage) {
                for (const Rect& r : overlayPlan.damageRects) includeDamageRect(r.ToD2D());
            }
            for (const D2D1_RECT_F& r : lastOverlayDamageDip_) includeDamageRect(r);
            lastOverlayDamageDip_.clear();
            if (overlayHasBoundedDamage) {
                lastOverlayDamageDip_.reserve(overlayPlan.damageRects.size());
                for (const Rect& r : overlayPlan.damageRects) lastOverlayDamageDip_.push_back(r.ToD2D());
            }
            lastOverlayRequiresFull_ = overlayPlan.hasSubscribers &&
                overlayPlan.requiresFullWindow;

            // Convert each seed independently. The +/-1 physical pixel guard
            // preserves the existing anti-aliasing fringe contract; the planner
            // then removes overlap and enforces maxDirtyRects without ever
            // dropping a seed.
            const float pixelScale = (float)dpi_ / 96.0f;
            std::vector<RECT> rawDamagePixels;
            rawDamagePixels.reserve(damageSeeds.size());
            for (const D2D1_RECT_F& seed : damageSeeds) {
                const double l = floor((double)seed.left * pixelScale) - 1.0;
                const double t = floor((double)seed.top * pixelScale) - 1.0;
                const double r = ceil((double)seed.right * pixelScale) + 1.0;
                const double b = ceil((double)seed.bottom * pixelScale) + 1.0;
                RECT px{
                    (LONG)max(0.0, min((double)max(0L, clientRc.right), l)),
                    (LONG)max(0.0, min((double)max(0L, clientRc.bottom), t)),
                    (LONG)max(0.0, min((double)max(0L, clientRc.right), r)),
                    (LONG)max(0.0, min((double)max(0L, clientRc.bottom), b))
                };
                if (px.right > px.left && px.bottom > px.top) rawDamagePixels.push_back(px);
            }
            const uint32_t dirtyRectLimit = max(1u, damagePolicy.maxDirtyRects);
            if (_dbg) {
                inspection.damageSeedsDip = damageSeeds;
                inspection.rawPhysicalRects = rawDamagePixels;
            }
            const std::vector<RECT> realDamageRects = detail::PlanPhysicalDirtyRects(
                std::move(rawDamagePixels), max(0L, clientRc.right), max(0L, clientRc.bottom),
                dirtyRectLimit);
            const bool hasPredictedRect = !realDamageRects.empty();
            uint64_t predictedDamagePixels = 0;
            for (const RECT& r : realDamageRects)
                predictedDamagePixels += detail::PhysicalDirtyRectArea(r);
            if (_dbg) inspection.plannedPhysicalRects = realDamageRects;
            if (hasPredictedRect) {
                frameDamageStats.dirtyRectsPredicted += realDamageRects.size();
            }
            // Active animations are state machines, not proof that this
            // particular frame produced pixels (cursor blink waiting between
            // toggles is the common example). Real visual changes must enter
            // the PaintPlan diff or RequestRepaint. A frame with neither can
            // skip unchanged work; it must not escalate to a full present.
            const bool firstPaintPlan = previousPaintOps_.empty();
            bool fullRequired =
                firstPaintPlan || !hasReusableBaseline || lastFrameThemeChanged_ ||
                fullRedrawRequested_.load(std::memory_order_acquire) ||
                fullRedrawInFlight_ || presentRetry_ ||
                overlayRequiresFull ||
                customRenderContentRequiresFull_ ||
                damagePolicy.mode == PresentDamageMode::FullFrame;
            bool usePartial = false;
            std::vector<RECT> composeDamageRects;
            ComPtr<ID2D1PathGeometry> partialMaskGeometry;
            const bool partialBackdropAllowed =
                backdrop_ == Backdrop::None ||
                (backdrop_ == Backdrop::Acrylic &&
                 damagePolicy.allowAcrylicContentPartial);
            if (damagePolicy.mode == PresentDamageMode::PartialWhenSafe &&
                partialBackdropAllowed &&
                hasReusableBaseline &&
                !fullRequired && !nonBlockingPresent_ && !inSizeMove_ &&
                hasPredictedRect &&
                detail::g_debugHighlight.load(std::memory_order_relaxed) == nullptr) {
                if (detail::DirtyAreaRequiresFullRepaint(
                    damagePolicy.fullRepaintAreaRatio, predictedDamagePixels, clientPixels)) {
                    fullRequired = true;
                    ++frameDamageStats.fallbackAreaRatio;
                }
                else {
                    composeDamageRects = realDamageRects;
                    usePartial = !composeDamageRects.empty();
                }
            }
#ifdef ZUFYUI_EXPERIMENTAL_DIRTY_RECT_OVERLAY
            if (presentDamageDebugOverlay_ && usePartial && !lastDamageOverlayPixels_.empty()) {
                // Repaint the previous purple markers with the real scene. This
                // cleanup is part of composition/Present but deliberately does
                // not feed the real-damage area-ratio decision.
                std::vector<RECT> withCleanup = composeDamageRects;
                withCleanup.insert(withCleanup.end(), lastDamageOverlayPixels_.begin(),
                    lastDamageOverlayPixels_.end());
                composeDamageRects = detail::PlanPhysicalDirtyRects(
                    std::move(withCleanup), max(0L, clientRc.right),
                    max(0L, clientRc.bottom), dirtyRectLimit);
            }
#endif
            if (usePartial && composeDamageRects.size() > 1) {
                partialMaskGeometry = CreateDamageRegionGeometry(
                    composeDamageRects, pixelScale);
                if (!partialMaskGeometry) {
                    // Geometry allocation failure is a conservative full-frame
                    // fallback; never clip to a partial mask that does not exist.
                    usePartial = false;
                    fullRequired = true;
                    composeDamageRects.clear();
                }
            }
            const bool skipUnchanged =
                (damagePolicy.mode == PresentDamageMode::SkipUnchanged ||
                 damagePolicy.mode == PresentDamageMode::PartialWhenSafe) &&
                (backdrop_ == Backdrop::None ||
                 (damagePolicy.mode == PresentDamageMode::PartialWhenSafe &&
                  backdrop_ == Backdrop::Acrylic && damagePolicy.allowAcrylicContentPartial)) &&
                !fullRequired && !nonBlockingPresent_ && !inSizeMove_ &&
                !hasPredictedRect &&
                detail::g_debugHighlight.load(std::memory_order_relaxed) == nullptr;
            if (skipUnchanged) {
                ++frameDamageStats.framesSkippedNoDamage;
                presentDamageStats_ = frameDamageStats;
                previousPaintOps_.swap(currentPaintOps_);
                if (!pendingRepaint_.empty()) {
                    deferredRepaints_.insert(pendingRepaint_.begin(), pendingRepaint_.end());
                    pendingRepaint_.clear();
                }
                pendingLocalDamage_.clear();
                if (_dbg) {
                    inspection.valid = true;
                    inspection.outcome = 1;
                    inspection.presentHr = (long long)S_OK;
                    inspection.advanceFrame = debugStats_.frame;
                    inspection.hasBaseline = hasPresentedBaseline_;
                    inspection.skippedNoDamage = true;
                    inspection.fullRequired = fullRequired;
                    inspection.fullRedrawRequested = inspectionFullRequested;
                    inspection.fullRedrawInFlight = fullRedrawInFlight_;
                    inspection.themeChanged = lastFrameThemeChanged_;
                    inspection.customRenderContent = customRenderContentRequiresFull_;
                    inspection.overlayRequiresFull = overlayRequiresFull;
                    inspection.clientPixels = clientPixels;
                    inspection.predictedDamagePixels = predictedDamagePixels;
                    inspection.fallbackFinalCount = (uint32_t)composeDamageRects.size();
                    lastFrameInspection_ = std::move(inspection);
                }
                return S_OK;
            }
            if (lastFrameThemeChanged_) ++frameDamageStats.fallbackTheme;
            if (fullRedrawRequested_.load(std::memory_order_acquire) || fullRedrawInFlight_)
                ++frameDamageStats.fallbackFullRequest;
            if (presentRetry_) ++frameDamageStats.fallbackRetry;
            if (damagePolicy.mode == PresentDamageMode::FullFrame) ++frameDamageStats.fallbackMode;
            if (customRenderContentRequiresFull_) ++frameDamageStats.fallbackCustomRender;
            if (!hasPredictedRect) ++frameDamageStats.fallbackNoDamage;
            if (overlayRequiresFull) ++frameDamageStats.fallbackOverlay;
            const bool rendersFullFrame = !usePartial;
            if (damagePolicy.mode != PresentDamageMode::FullFrame && rendersFullFrame)
                ++frameDamageStats.fullFallbacks;
            double cacheMs = 0.0, composeMs = 0.0, presentMs = 0.0;
            SetGlobalDpiScale(dpi_ / 96.0f);
            // 预通道：先把脏的元素缓存画好（独立 DC，独立 BeginDraw/EndDraw）——必须在主帧 BeginDraw 之前
            const double _cacheStart = _dbg ? detail::NowMs() : 0.0;
            DrawDirtyCaches(rootElement_.get());
            for (auto* e : npBefore_) DrawDirtyCaches(e);
            for (auto* e : npAfter_) DrawDirtyCaches(e);
            if (_dbg) cacheMs = detail::NowMs() - _cacheStart;
            HRESULT hr = E_FAIL;
            bool presented = false;
            hr = EnsureSwapBackBuffer();
            if (SUCCEEDED(hr)) {
                renderTarget_->SetTarget(swapBackBuffer_);
                renderTarget_->SetDpi((FLOAT)dpi_, (FLOAT)dpi_);
                const double _composeStart = _dbg ? detail::NowMs() : 0.0;
                renderTarget_->BeginDraw();
                // Present1 coordinates, Clear clips and the damage geometry all
                // share this frame's DIP coordinate space. Re-establish the
                // contract even if a custom painter forgot to restore state.
                renderTarget_->SetTransform(D2D1::Matrix3x2F::Identity());
                renderTarget_->SetUnitMode(D2D1_UNIT_MODE_DIPS);
                renderTarget_->SetPrimitiveBlend(D2D1_PRIMITIVE_BLEND_SOURCE_OVER);
                auto clearSurface = [&]() {
                    // 背景色 = 叠加在“背景（空 / 亚克力 / 云母）之上”的颜色。
                    // RGB = 颜色，A = 透出多少背景（0 = 全透、255 = 完全盖住）。对所有模式统一生效。
                    DWORD bg = backdropColor_;
                    float a = ((bg >> 24) & 0xFF) / 255.0f;
                    float r = ((bg >> 16) & 0xFF) / 255.0f;
                    float g = ((bg >> 8) & 0xFF) / 255.0f;
                    float b = (bg & 0xFF) / 255.0f;
                    renderTarget_->Clear(D2D1::ColorF(r, g, b, a));
                };
                bool partialClipPushed = false;
                bool partialLayerPushed = false;
                const float scale = (float)dpi_ / 96.0f;
                if (!usePartial) {
                    clearSurface();
                }
                else if (composeDamageRects.size() == 1) {
                    const RECT& r = composeDamageRects.front();
                    renderTarget_->PushAxisAlignedClip(D2D1::RectF(
                        (float)r.left / scale, (float)r.top / scale,
                        (float)r.right / scale, (float)r.bottom / scale),
                        D2D1_ANTIALIAS_MODE_ALIASED);
                    partialClipPushed = true;
                    clearSurface();
                }
                else {
                    // Clear each disjoint rectangle through a cheap axis clip.
                    // Clear is then followed by one masked replay, keeping
                    // RenderContent/DrawOverlay at once-per-frame semantics.
                    for (const RECT& r : composeDamageRects) {
                        renderTarget_->PushAxisAlignedClip(D2D1::RectF(
                            (float)r.left / scale, (float)r.top / scale,
                            (float)r.right / scale, (float)r.bottom / scale),
                            D2D1_ANTIALIAS_MODE_ALIASED);
                        clearSurface();
                        renderTarget_->PopAxisAlignedClip();
                    }
                    D2D1_LAYER_PARAMETERS layer = D2D1::LayerParameters(
                        D2D1::InfiniteRect(), partialMaskGeometry.Get(),
                        D2D1_ANTIALIAS_MODE_ALIASED);
                    renderTarget_->PushLayer(&layer, nullptr);
                    partialLayerPushed = true;
                }
                renderContentBaseCalled_ = false;
                RenderContent(renderTarget_);
                if (!renderContentBaseCalled_)
                    customRenderContentRequiresFull_ = true;
                UIZSignals::DrawOverlay(this, renderTarget_);
                DrawFocusAndTooltip(renderTarget_);
#ifdef ZUFYUI_EXPERIMENTAL_DIRTY_RECT_OVERLAY
                if (presentDamageDebugOverlay_) {
                    if (!damageDebugBrush_) {
                        renderTarget_->CreateSolidColorBrush(
                            presentDamageOverlayColor_,
                            damageDebugBrush_.GetAddressOf());
                    }
                    // A full presentation genuinely updates the whole surface.
                    // Partial presentations store exactly the real rectangles,
                    // never the planner's extra overdraw or cleanup range.
                    lastDamageOverlayPixels_.clear();
                    if (usePartial) {
                        lastDamageOverlayPixels_ = realDamageRects;
                    }
                    else {
                        lastDamageOverlayPixels_.push_back(RECT{
                            0, 0, max(0L, clientRc.right), max(0L, clientRc.bottom) });
                    }
                    if (damageDebugBrush_) {
                        if (!usePartial) {
                            renderTarget_->FillRectangle(
                                D2D1::RectF(0.0f, 0.0f, clientWidthDip_, clientHeightDip_),
                                damageDebugBrush_.Get());
                        }
                        else {
                            for (const RECT& r : realDamageRects) {
                                renderTarget_->FillRectangle(D2D1::RectF(
                                    (float)r.left / scale, (float)r.top / scale,
                                    (float)r.right / scale, (float)r.bottom / scale),
                                    damageDebugBrush_.Get());
                            }
                        }
                    }
                }
                else {
                    lastDamageOverlayPixels_.clear();
                }
#endif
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
                if (partialLayerPushed) renderTarget_->PopLayer();
                else if (partialClipPushed) renderTarget_->PopAxisAlignedClip();
                hr = renderTarget_->EndDraw();
                if (_dbg) composeMs = detail::NowMs() - _composeStart;
                renderTarget_->SetTarget(nullptr);
                if (SUCCEEDED(hr)) {
                    const double _presentStart = _dbg ? detail::NowMs() : 0.0;
                    presentDirtyRects_.clear();
                    if (usePartial) presentDirtyRects_ = composeDamageRects;
                    hr = PresentFrame();
                    presented = detail::ClassifyPresentResult(hr, nonBlockingPresent_).presented;
                    if (_dbg) presentMs = detail::NowMs() - _presentStart;
                }
                else {
                    ApplyPresentTransactionTransition(
                        detail::ClassifyRenderCommitResult(hr));
                }
            }
            else {
                ApplyPresentTransactionTransition(
                    detail::ClassifyRenderCommitResult(hr));
            }
            collectPaintOps_ = false;
            previousPaintOps_.swap(currentPaintOps_);
            // Keep only a bounded set of reusable offscreen entry bitmaps.
            // Visible entries were stamped by ComposeImpl above and are never
            // evicted by this pass.
            TrimRenderCacheInternal(false, cacheFrameTick_);
            // 正式合成不会访问离屏/不可见元素。把本帧未消费的脏标记转入延迟队列：
            //   - 不算作当前帧活动工作，不会让静态窗口永久续帧；
            //   - 不丢失 pending，元素滚回/重新可见时 DrawDirtyCaches 会在同一帧先重建缓存再 blit。
            if (!pendingRepaint_.empty()) {
                deferredRepaints_.insert(pendingRepaint_.begin(), pendingRepaint_.end());
                pendingRepaint_.clear();
            }
            pendingLocalDamage_.clear();
            if (_dbg) {
                debugStats_.cacheMs = cacheMs;
                debugStats_.composeMs = composeMs;
                debugStats_.presentMs = presentMs;
                debugStats_.renderMs = cacheMs + composeMs;
                debugStats_.frameMs = detail::NowMs() - _t0;
            }
            if (presented && usePartial) {
                uint64_t partialPixels = 0;
                for (const RECT& r : composeDamageRects)
                    partialPixels += detail::PhysicalDirtyRectArea(r);
                ++frameDamageStats.framesPartialAccepted;
                frameDamageStats.dirtyRectsSubmitted += composeDamageRects.size();
                frameDamageStats.pixelsDeclaredDirty += partialPixels;
                frameDamageStats.pixelsComposed += partialPixels;
            }
            else if (presented) {
                ++frameDamageStats.framesFull;
                frameDamageStats.pixelsComposed += clientPixels;
                hasPresentedBaseline_ = true;
            }
            else {
                // A retry/occlusion/failure did not establish a confirmed
                // displayed frame. The next attempt must rebuild the baseline.
                hasPresentedBaseline_ = false;
            }
            if (presentRetry_) ++frameDamageStats.presentRetries;
            if (presented && fullRedrawInFlight_)
                fullRedrawInFlight_ = false;
            presentDamageStats_ = frameDamageStats;
            if (_dbg) {
                inspection.valid = true;
                inspection.outcome = presented ? (usePartial ? 2 : 3) : (presentRetry_ ? 4 : 5);
                inspection.presentHr = (long long)hr;
                inspection.advanceFrame = debugStats_.frame;
                inspection.hasBaseline = hasPresentedBaseline_;
                inspection.usedPartial = usePartial;
                inspection.presented = presented;
                inspection.fullRequired = fullRequired;
                inspection.fullRedrawRequested = inspectionFullRequested;
                inspection.fullRedrawInFlight = fullRedrawInFlight_;
                inspection.themeChanged = lastFrameThemeChanged_;
                inspection.customRenderContent = customRenderContentRequiresFull_;
                inspection.overlayRequiresFull = overlayRequiresFull;
                inspection.clientPixels = clientPixels;
                inspection.predictedDamagePixels = predictedDamagePixels;
                inspection.composePhysicalRects = composeDamageRects;
                inspection.fallbackFinalCount = (uint32_t)composeDamageRects.size();
                lastFrameInspection_ = std::move(inspection);
            }
            return hr;
        }
        void ApplyPresentTransactionTransition(
            const detail::PresentTransactionTransition& transition) {
            presentTxState_ = transition.state;
            presentRetry_ = transition.retryPending;
            if (transition.fullRedrawRequired) {
                hasPresentedBaseline_ = false;
                fullRedrawRequested_.store(true, std::memory_order_release);
            }
            // Occluded windows must not self-invalidate in a tight loop; they
            // resume on the next WM_PAINT when DWM makes them visible again.
            if (hwnd_ && transition.fullRedrawRequired &&
                transition.state != detail::PresentTransactionState::Occluded) {
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
        }
        // 只做 Present（持 gpuLock_，与建/弃设备串行），由 UI 线程的 RenderFrame 调用。
        HRESULT PresentFrame() {
            std::lock_guard<std::mutex> g(gpuLock_);
            if (!swapChain_) {
                ApplyPresentTransactionTransition(
                    detail::ClassifyPresentResult(E_FAIL, nonBlockingPresent_));
                return E_FAIL;
            }
            DXGI_PRESENT_PARAMETERS pp{};
            if (!presentDirtyRects_.empty()) {
                pp.DirtyRectsCount = (UINT)presentDirtyRects_.size();
                pp.pDirtyRects = presentDirtyRects_.data();
            }
            UINT syncInterval = (nonBlockingPresent_ || inSizeMove_) ? 0 : 1;
            HRESULT hr = swapChain_->Present1(syncInterval,
                nonBlockingPresent_ ? DXGI_PRESENT_DO_NOT_WAIT : 0, &pp);
            const detail::PresentTransactionTransition transition =
                detail::ClassifyPresentResult(hr, nonBlockingPresent_);
            if (transition.retryPending) {
                ApplyPresentTransactionTransition(transition);
                return S_FALSE;   // retry latest state via timer/clock; no busy spin
            }
            presentDirtyRects_.clear();
            ApplyPresentTransactionTransition(transition);
            return hr;
        }

        // 递归让容器重建"可见子元素列表"（更新阶段、渲染之前；GetChildren 只读）
        void RefreshChildrenRecursive(UIElement* e) {
            if (!e) return;
            e->RefreshChildren();
            for (auto* c : e->GetChildren()) RefreshChildrenRecursive(c);
        }

        // A1：推进一帧的"UI 侧"工作（布局 + 动画 + 收集活跃动画 + 发布 uiAnimating_）。
        // 只在 UI 线程调用；OnPaint 与 RenderNowSync 都会先持有 renderLock_。
        void AdvanceFrame() {
            const bool _dbg = detail::DebugEnabled(); const double _t0 = _dbg ? detail::NowMs() : 0.0;
            lastFrameThemeChanged_ = false;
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
            const float frameInterval = deltaTime;
            // 钳制 deltaTime：空闲/最小化/断点恢复后首帧可能得到很大的 dt，
            // 会让线性累加型动画（Button hover、PageHost 切页、CheckBox 等）一帧跳到终点。
            // 上限取 ~2 帧（0.033s），最坏也只表现为一次轻微卡顿。
            float maxDelta = 0.033f;
            const int frameLimit = GetFrameRateLimit();
            if (frameLimit > 0)
                maxDelta = max(maxDelta, 2.0f / static_cast<float>(max(1, frameLimit)));
            if (deltaTime > maxDelta) deltaTime = maxDelta;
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
                lastFrameThemeChanged_ = true;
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
            const bool updateAnimations = !animationsPaused_ &&
                !(inSizeMove_ && suspendAnimationsWhileResizing_);
            AnimationTickScope tickScope(this, updateAnimations);
            if (updateAnimations) {
                animationCulledScratch_.clear();
                const PaintTraversal rootPaint{
                    D2D1::RectF(0.0f, 0.0f, clientWidthDip, clientHeightDip), true,
                    D2D1::Matrix3x2F::Identity()
                };
                CollectAnimationCulled(rootElement_.get(), rootPaint, animationCulledScratch_);
                CollectAnimationCulled(customTitleBar_.get(), rootPaint, animationCulledScratch_);
                CollectAnimationCulled(menuBar_.get(), rootPaint, animationCulledScratch_);
                CollectAnimationCulled(statusBar_.get(), rootPaint, animationCulledScratch_);
                for (auto* e : npBefore_) CollectAnimationCulled(e, rootPaint, animationCulledScratch_);
                for (auto* e : npAfter_) CollectAnimationCulled(e, rootPaint, animationCulledScratch_);
                if (rootElement_) {
                    rootElement_->TickAnimation(deltaTime);
                }
                if (customTitleBar_) {
                    customTitleBar_->TickAnimation(deltaTime);
                }
                if (menuBar_) menuBar_->TickAnimation(deltaTime);
                if (statusBar_) statusBar_->TickAnimation(deltaTime);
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
                tickScope.Reset();   // 后续悬停/外部查询恢复完整 HasActiveAnimation 语义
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
                uiAnimating_.store(!activeAnimScratch_.empty(), std::memory_order_relaxed);
            }
            else {
                // 暂停期间不参与"续帧"判断；否则单线程 present 自驱循环仍会在拖动中每帧重绘。
                activeAnimScratch_.clear();
                lastActiveAnimElements_.clear();
                uiAnimating_.store(false, std::memory_order_relaxed);
            }
            if (_dbg) {
                auto& s = debugStats_;
                s.advanceMs = detail::NowMs() - _t0;
                s.frameIntervalMs = frameInterval * 1000.0;
                s.deltaTimeMs = deltaTime * 1000.0;
                s.pendingRepaint = (int)pendingRepaint_.size();
                s.activeAnims = (int)activeAnimScratch_.size();
                int visibleCount = 0;
                s.elementCount = detail::CountElements(rootElement_.get(), &visibleCount);
                s.visibleCount = visibleCount;
                s.frame++;
            }
        }

        void OnPaint() {
            PAINTSTRUCT ps;
            BeginPaint(hwnd_, &ps);
            if (IsIconic(hwnd_)) { EndPaint(hwnd_, &ps); return; }
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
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
            if (!nonBlockingPresent_ && !displayClock_.Running() &&
                SUCCEEDED(hr) && !activeAnimScratch_.empty()) {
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

                if (detail::FailureRequiresDeviceRecreate(hr)) {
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
                if (IsRenderVisible() && HasRenderWork()) displayClock_.Request();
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
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // 与绘制读取 mouse/tooltip 状态串行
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
            std::lock_guard<std::recursive_mutex> lk(renderLock_);   // 与帧绘制读取 mouse/tooltip 状态串行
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
            // 与帧绘制串行：UpdateHover 会经 OnMouseEnter/OnMouseLeave 改控件的 hover 动画字段，
            // 而 Draw 会读取它们（与 OnMouseMove 使用同一把锁）。
            std::lock_guard<std::recursive_mutex> lk(renderLock_);
            // 注意：Win32 捕获(SetCapture)只在“按住鼠标”期间需要；
            // 元素级捕获(mouseCaptureElement_，如 ComboBox 展开、拖拽)与它无关，松开鼠标必须释放 Win32 捕获，
            // 否则整个线程的鼠标都会被本窗口截走，其他窗口无法交互。
            UIElement* a = pressedElement_;
            UIElement* b = mouseCaptureElement_;
            if (a && HitTestElement(x, y) == a) TriggerFlyout(a, FlyoutTrigger::Click);
            if (a) a->OnMouseUp(x, y);
            // a 的 Clicked/OnMouseUp 槽可能同步销毁同子树里的捕获元素（b 此时已是裸指针）。
            // ForgetElement 已把已销毁元素的 mouseCaptureElement_ 清空，只有仍被登记为
            // 捕获元素的 b 才能继续派发。
            if (b && b != a && mouseCaptureElement_ == b) b->OnMouseUp(x, y);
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
                if (currentHovered_) {
                    currentHovered_->OnMouseLeave();
                    currentHovered_ = nullptr;
                }
                ClearTooltipTarget();
                return;
            }
            UIElement* hit = HitTestElement(x, y);
            if (hit && !hit->IsEffectivelyEnabled()) hit = nullptr;
            if (hit != currentHovered_) {
                if (currentHovered_) {
                    currentHovered_->OnMouseLeave();
                }
                if (hit) {
                    hit->OnMouseEnter();
                }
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
            HRESULT hr = factory->CreateSwapChainForComposition(dxgi, &desc, nullptr, &swapChain_);
            if (SUCCEEDED(hr)) {
                hasPresentedBaseline_ = false;
                swapChainWidth_ = w;
                swapChainHeight_ = h;
            }
            return hr;
        }

        HRESULT ResizeSwapChain(UINT w, UINT h) {
            if (!swapChain_) return E_FAIL;
            hasPresentedBaseline_ = false;
            if (renderTarget_) { renderTarget_->SetTarget(nullptr); renderTarget_->Flush(); }
            if (swapBackBuffer_) { swapBackBuffer_->Release(); swapBackBuffer_ = nullptr; }
            swapBackBufferIndex_ = UINT_MAX;
            swapChainFrameIndex_ = 0;
            HRESULT hr = swapChain_->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0);
            if (SUCCEEDED(hr)) {
                swapChainWidth_ = w;
                swapChainHeight_ = h;
            }
            return hr;
        }

        HRESULT EnsureSwapBackBuffer() {
            if (!swapChain_ || !renderTarget_) return E_FAIL;
            RECT rc{};
            GetClientRect(hwnd_, &rc);
            const UINT expectedW = (UINT)max(0L, rc.right - rc.left);
            const UINT expectedH = (UINT)max(0L, rc.bottom - rc.top);
            // WM_SIZE records the new client size before ResizeBuffers runs.
            // If that resize failed, retry from this safe pre-draw point and
            // never hand out a first old-sized back buffer as if it matched.
            if (swapChainWidth_ != expectedW || swapChainHeight_ != expectedH) {
                HRESULT resizeHr = ResizeSwapChain(expectedW, expectedH);
                if (FAILED(resizeHr)) return resizeHr;
            }
            // IDXGISwapChain::GetBuffer(0) through the D2D interop path is the
            // current back buffer for this composition swap chain; D3D11 flip
            // ownership does not require manually alternating buffer indices.
            const UINT currentIndex = 0;
            if (swapBackBuffer_ && swapBackBufferIndex_ == currentIndex) {
                const D2D1_SIZE_U px = swapBackBuffer_->GetPixelSize();
                if (px.width == expectedW && px.height == expectedH) return S_OK;
                return E_FAIL;
            }
            renderTarget_->SetTarget(nullptr);
            if (swapBackBuffer_) { swapBackBuffer_->Release(); swapBackBuffer_ = nullptr; }
            ComPtr<IDXGISurface> bb;
            if (FAILED(swapChain_->GetBuffer(currentIndex, IID_PPV_ARGS(&bb)))) return E_FAIL;
            D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
                D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
                (FLOAT)dpi_, (FLOAT)dpi_);
            HRESULT hr = renderTarget_->CreateBitmapFromDxgiSurface(bb.Get(), &props, &swapBackBuffer_);
            if (SUCCEEDED(hr)) {
                const D2D1_SIZE_U px = swapBackBuffer_->GetPixelSize();
                if (px.width != expectedW || px.height != expectedH) {
                    swapChainWidth_ = px.width;
                    swapChainHeight_ = px.height;
                    swapBackBuffer_->Release();
                    swapBackBuffer_ = nullptr;
                    return E_FAIL;
                }
                swapBackBufferIndex_ = currentIndex;
            }
            return hr;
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

        // 读取桌面壁纸 -> 缩放虚拟屏幕 -> 高斯模糊/饱和/纱层/噪点，烘焙成共享位图。
        static bool BuildMicaWallpaperBitmap(ID2D1Device* dev, IWICImagingFactory* wic,
                                             const BackgroundParams& params,
                                             const std::wstring& wallpaperPath,
                                             int virtW, int virtH,
                                             ComPtr<ID2D1Bitmap1>& outBitmap) {
            if (!dev || !wic || wallpaperPath.empty() || virtW <= 0 || virtH <= 0) return false;
            ComPtr<IWICBitmapDecoder> dec;
            if (FAILED(wic->CreateDecoderFromFilename(wallpaperPath.c_str(), nullptr, GENERIC_READ,
                WICDecodeMetadataCacheOnDemand, &dec))) return false;
            ComPtr<IWICBitmapFrameDecode> frame;
            if (FAILED(dec->GetFrame(0, &frame))) return false;
            ComPtr<IWICFormatConverter> conv;
            if (FAILED(wic->CreateFormatConverter(&conv))) return false;
            if (FAILED(conv->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone,
                nullptr, 0, WICBitmapPaletteTypeCustom))) return false;

            ComPtr<ID2D1DeviceContext> dc;
            if (FAILED(dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc))) return false;
            dc->SetDpi(96.0f, 96.0f);
            ComPtr<ID2D1Bitmap1> src;
            ComPtr<IWICBitmapScaler> scaler;
            if (SUCCEEDED(wic->CreateBitmapScaler(&scaler)) &&
                SUCCEEDED(scaler->Initialize(conv.Get(), (UINT)virtW, (UINT)virtH,
                    WICBitmapInterpolationModeFant))) {
                if (FAILED(dc->CreateBitmapFromWicBitmap(scaler.Get(), nullptr, &src))) return false;
            }
            else if (FAILED(dc->CreateBitmapFromWicBitmap(conv.Get(), nullptr, &src))) {
                return false;
            }

            D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
                D2D1_BITMAP_OPTIONS_TARGET,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
            ComPtr<ID2D1Bitmap1> out;
            if (FAILED(dc->CreateBitmap(D2D1::SizeU((UINT32)virtW, (UINT32)virtH), nullptr, 0, &bp, &out))) return false;
            const D2D1_RECT_F full = D2D1::RectF(0, 0, (float)virtW, (float)virtH);
            dc->SetTarget(out.Get());
            dc->BeginDraw();
            dc->Clear(D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f));

            ID2D1Effect* result = nullptr;
            ComPtr<ID2D1Effect> blur, sat;
            if (SUCCEEDED(dc->CreateEffect(CLSID_D2D1GaussianBlur, &blur)) && blur) {
                blur->SetInput(0, src.Get());
                blur->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, params.blurAmount);
                blur->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_HARD);
                result = blur.Get();
                if (params.saturation != 1.0f &&
                    SUCCEEDED(dc->CreateEffect(CLSID_D2D1Saturation, &sat)) && sat) {
                    sat->SetInputEffect(0, blur.Get());
                    sat->SetValue(D2D1_SATURATION_PROP_SATURATION, params.saturation);
                    result = sat.Get();
                }
            }
            if (result) dc->DrawImage(result);
            else dc->DrawBitmap(src.Get(), full);

            if (params.tint.a > 0.0f) {
                ComPtr<ID2D1SolidColorBrush> tint;
                dc->CreateSolidColorBrush(params.tint, &tint);
                if (tint) dc->FillRectangle(full, tint.Get());
            }
            if (params.noiseOpacity > 0.0f) {
                ComPtr<IWICBitmap> noiseWic = detail_fx::LoadSystemNoiseWIC(wic);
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
                            nb->SetOpacity(params.noiseOpacity);
                            dc->FillRectangle(full, nb.Get());
                        }
                    }
                }
            }
            HRESULT endHr = dc->EndDraw();
            dc->SetTarget(nullptr);
            if (FAILED(endHr)) return false;
            outBitmap = out;
            return outBitmap != nullptr;
        }

        static bool BuildSharedMicaWallpaper(SharedMicaCache& cache, ID2D1Device* dev,
                                             IWICImagingFactory* wic, ICompositor* compositor,
                                             IDXGIDevice* dxgi, const std::wstring& wallpaperPath,
                                             uint64_t writeStamp, uint64_t fileSize,
                                             const BackgroundParams& params,
                                             int virtX, int virtY, int virtW, int virtH) {
            if (!dev || !wic || !compositor || !dxgi || virtW <= 0 || virtH <= 0) return false;
            ComPtr<ID2D1Bitmap1> bitmap;
            if (!BuildMicaWallpaperBitmap(dev, wic, params, wallpaperPath, virtW, virtH, bitmap)) return false;

            ComPtr<IDXGIAdapter> adapter;
            if (FAILED(dxgi->GetAdapter(&adapter))) return false;
            ComPtr<IDXGIFactory2> factory;
            if (FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) return false;
            DXGI_SWAP_CHAIN_DESC1 d{};
            d.Width = (UINT)virtW; d.Height = (UINT)virtH;
            d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            d.SampleDesc.Count = 1;
            d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            d.BufferCount = 2;   // FLIP_SEQUENTIAL 需要 >= 2
            d.Scaling = DXGI_SCALING_STRETCH;
            d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
            d.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
            ComPtr<IDXGISwapChain1> swap;
            if (FAILED(factory->CreateSwapChainForComposition(dxgi, &d, nullptr, &swap))) return false;

            ComPtr<ID2D1DeviceContext> dc;
            if (FAILED(dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc))) return false;
            dc->SetDpi(96.0f, 96.0f);
            {
                ComPtr<IDXGISurface> bb;
                if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&bb)))) return false;
                D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
                    D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
                    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
                ComPtr<ID2D1Bitmap1> target;
                if (FAILED(dc->CreateBitmapFromDxgiSurface(bb.Get(), &bp, &target))) return false;
                dc->SetTarget(target.Get());
                dc->BeginDraw();
                dc->Clear();
                dc->DrawBitmap(bitmap.Get(),
                    D2D1::RectF(0, 0, (float)virtW, (float)virtH), 1.0f,
                    D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                    D2D1::RectF(0, 0, (float)virtW, (float)virtH));
                HRESULT endHr = dc->EndDraw();
                dc->Flush();
                dc->SetTarget(nullptr);
                if (FAILED(endHr) || FAILED(swap->Present(0, 0))) return false;
            }
            ComPtr<ICompositorInterop> cinterop;
            if (FAILED(compositor->QueryInterface(IID_PPV_ARGS(&cinterop)))) return false;
            ComPtr<ICompositionSurface> surf;
            if (FAILED(cinterop->CreateCompositionSurfaceForSwapChain(swap.Get(), &surf))) return false;
            ComPtr<ICompositionSurfaceBrush> surfaceBrush;
            if (FAILED(compositor->CreateSurfaceBrushWithSurface(surf.Get(), &surfaceBrush))) return false;
            surfaceBrush->put_HorizontalAlignmentRatio(0.f);
            surfaceBrush->put_VerticalAlignmentRatio(0.f);
            surfaceBrush->put_Stretch(CompositionStretch_Fill);
            ComPtr<ICompositionBrush> brush;
            if (FAILED(surfaceBrush.As(&brush)) || !brush) return false;

            cache.brush = brush;
            cache.swapChain = swap;
            cache.wallpaperPath = wallpaperPath;
            cache.wallpaperWriteStamp = writeStamp;
            cache.wallpaperFileSize = fileSize;
            cache.params = params;
            cache.d2dDevice = dev;
            cache.compositor = compositor;
            cache.virtX = virtX; cache.virtY = virtY; cache.width = virtW; cache.height = virtH;
            ++cache.builds;
            return true;
        }

        static bool SameBackgroundParams(const BackgroundParams& a, const BackgroundParams& b) {
            return a.blurAmount == b.blurAmount && a.saturation == b.saturation &&
                a.noiseOpacity == b.noiseOpacity &&
                a.tint.r == b.tint.r && a.tint.g == b.tint.g && a.tint.b == b.tint.b && a.tint.a == b.tint.a &&
                a.luminosity.r == b.luminosity.r && a.luminosity.g == b.luminosity.g &&
                a.luminosity.b == b.luminosity.b && a.luminosity.a == b.luminosity.a;
        }

        // 进程级共享：同一进程/Compositor 上，同壁纸文件、虚拟屏范围与 Mica 参数的窗口共用一份
        // 烘焙表面；每个窗口只创建自己的 SpriteVisual 并设置屏幕偏移。
        bool AcquireSharedMicaWallpaper() {
            if (!core_ || !compositor_) return false;
            ID2D1Device* dev = core_->GetD2DDevice();
            IWICImagingFactory* wic = core_->GetWICFactory();
            IDXGIDevice* dxgi = core_->GetDXGIDevice();
            if (!dev || !wic || !dxgi) return false;
            WCHAR path[MAX_PATH] = {};
            if (!SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, path, 0) || !path[0]) return false;
            WIN32_FILE_ATTRIBUTE_DATA fad{};
            uint64_t writeStamp = 0, fileSize = 0;
            if (GetFileAttributesExW(path, GetFileExInfoStandard, &fad)) {
                writeStamp = ((uint64_t)fad.ftLastWriteTime.dwHighDateTime << 32) | fad.ftLastWriteTime.dwLowDateTime;
                fileSize = ((uint64_t)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
            }
            const int virtX = GetSystemMetrics(SM_XVIRTUALSCREEN);
            const int virtY = GetSystemMetrics(SM_YVIRTUALSCREEN);
            const int virtW = GetSystemMetrics(SM_CXVIRTUALSCREEN);
            const int virtH = GetSystemMetrics(SM_CYVIRTUALSCREEN);
            if (virtW <= 0 || virtH <= 0) return false;

            SharedMicaCache& cache = SharedMicaWallpaper();
            const bool same = cache.brush && cache.d2dDevice == dev && cache.compositor == compositor_ &&
                cache.virtX == virtX && cache.virtY == virtY && cache.width == virtW && cache.height == virtH &&
                cache.wallpaperWriteStamp == writeStamp && cache.wallpaperFileSize == fileSize &&
                cache.wallpaperPath == path && SameBackgroundParams(cache.params, MicaParams);
            if (same) {
                ++cache.reuses;
            }
            else {
                if (cache.brush) ++cache.invalidations;
                if (!BuildSharedMicaWallpaper(cache, dev, wic, compositor_, dxgi, path,
                    writeStamp, fileSize, MicaParams, virtX, virtY, virtW, virtH)) {
                    return false;
                }
            }
            wallpaperBrush_ = cache.brush;
            wallpaperVirtX_ = cache.virtX; wallpaperVirtY_ = cache.virtY;
            wallpaperVirtW_ = cache.width; wallpaperVirtH_ = cache.height;
            return wallpaperBrush_ != nullptr;
        }

        // 每窗口只创建引用共享材质的 SpriteVisual；移动窗口时仅修改 Offset。
        bool BuildWallpaperLayer() {
            if (wallpaperVisual_) return true;
            if (!compositor_ || !rootVisual_ || !core_) return false;
            if (!AcquireSharedMicaWallpaper() || !wallpaperBrush_) return false;
            ComPtr<ISpriteVisual> visual;
            if (FAILED(compositor_->CreateSpriteVisual(&visual)) || !visual) return false;
            visual->put_Brush(wallpaperBrush_.Get());
            ComPtr<IVisual> v; visual.As(&v);
            v->put_Size({ (float)wallpaperVirtW_, (float)wallpaperVirtH_ });   // 物理像素
            ComPtr<IContainerVisual> container;
            if (FAILED(rootVisual_->QueryInterface(IID_PPV_ARGS(&container)))) return false;
            ComPtr<IVisualCollection> children;
            if (FAILED(container->get_Children(&children))) return false;
            children->InsertAtBottom(v.Get());   // 放到内容层下方
            wallpaperVisual_ = visual;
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
            wallpaperBrush_.Reset();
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
            hasPresentedBaseline_ = false;
            // 手动背景图层持有 swapchain/visual，设备重建时必须先拆掉
            if (wallpaperVisual_) wallpaperVisual_->put_Brush(nullptr);
            wallpaperVisual_.Reset(); wallpaperBrush_.Reset();
            noiseBitmap_.Reset();
            noiseBrush_.Reset();
            if (cacheContext_) { cacheContext_->SetTarget(nullptr); cacheContext_->Flush(); cacheContext_->Release(); cacheContext_ = nullptr; }
            if (renderTarget_) { renderTarget_->SetTarget(nullptr); renderTarget_->Flush(); renderTarget_->Release(); renderTarget_ = nullptr; }
            if (swapBackBuffer_) { swapBackBuffer_->Release(); swapBackBuffer_ = nullptr; }
            swapChainWidth_ = 0;
            swapChainHeight_ = 0;
            swapBackBufferIndex_ = UINT_MAX;
            swapChainFrameIndex_ = 0;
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
            // Callers immediately forward the composition state to the focused
            // element (RequestRepaint). Invalidating the entire HWND here made
            // every IME update ask for a full-window WM_PAINT even though the
            // actual visual damage belongs only to that text input.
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
        bool AnimationTickAllows(const UIElement* elem) const {
            return elem && animationCulledScratch_.find(const_cast<UIElement*>(elem)) == animationCulledScratch_.end();
        }
        // 只记录“被裁剪掉的子树根”而不是构建整棵可见白名单：不参与布局的独立浮层与
        // 容器内部转发但不暴露在 GetChildren() 的辅助元素仍可安全推进，不会被误暂停。
        void CollectAnimationCulled(UIElement* elem, const PaintTraversal& parentState,
                                    std::unordered_set<UIElement*>& culledSet) {
            PaintTraversal state;
            if (!ResolvePaintTraversal(elem, parentState, state)) {
                if (elem) culledSet.insert(elem);
                return;
            }
            for (auto* child : elem->GetChildren()) {
                if (!child || !child->ParticipatesInLayout()) continue;
                PaintTraversal childState = state;
                childState.transform = state.transform * elem->GetChildRenderTransform(child);
                CollectAnimationCulled(child, childState, culledSet);
            }
        }

        bool CollectActiveAnimations(UIElement* elem, std::unordered_set<UIElement*>& activeSet) {
            if (!elem || !elem->IsVisible() || !elem->IsAnimationTickEligible()) return false;
            bool childActive = false;
            for (auto* child : elem->GetChildren())
                childActive = CollectActiveAnimations(child, activeSet) || childActive;
            // Containers aggregate HasActiveAnimation() from descendants. Record
            // only leaf-most active elements so a finished child animation does
            // not put the root/full-window container into the final pending set.
            const bool active = elem->HasActiveAnimation();
            if (active && !childActive) activeSet.insert(elem);
            return active || childActive;
        }

        void UpdateTimerState() {
            bool shouldRun = false;
            if (hwnd_ && IsWindow(hwnd_)) {
                shouldRun = IsRenderVisible();
            }
            if (shouldRun) displayClock_.UpdateMonitor(false);
            const int limit = GetFrameRateLimit();
            const bool limitNeedsPacing = limit > 0 &&
                static_cast<double>(limit) + 0.5 < displayClock_.RefreshHz();
            const bool clockNeeded = shouldRun &&
                ((displayFramePacing_ && nonBlockingPresent_) || limitNeedsPacing);
            if (clockNeeded) {
                displayClock_.Start(hwnd_);
                displayClock_.SetLimit(limit);
            }
            else {
                // Cancel() 只撤销当前 deadline，timer_ 仍存在，Running() 会继续为 true。
                // 若从限速切回 0 后仍保留 clock 对象，OnPaint 会把它当节拍驱动并立即
                // Request，形成 WM_APP/Present 紧循环并饿死 WM_TIMER。这里必须真正
                // 停止等待线程；后续重新限速时 Start() 会重新创建。
                displayClock_.Stop();
            }
            if (shouldRun && !timerRunning_) {
                SetTimer(hwnd_, 1, 16, nullptr);
                timerRunning_ = true;
            }
            else if (!shouldRun && timerRunning_) {
                KillTimer(hwnd_, 1);
                timerRunning_ = false;
            }
        }
        // A clock stop cancels the pending pacing wake. If an animation was running,
        // the previous OnPaint skipped its present-driven self-invalidation because
        // the clock owned the next frame. Seed exactly one repaint so the blocking
        // present/vblank path can take ownership again without a WM_APP spin loop.
        void RequestNextFrameWakeIfNeeded() {
            if (!hwnd_ || !IsWindow(hwnd_) || !IsWindowVisible(hwnd_) || IsIconic(hwnd_)) return;
            if (!HasRenderWork()) return;
            if (displayClock_.Running()) {
                displayClock_.Request();
                return;
            }
            if (!HasSiblingWindowNeedingPaint())
                InvalidateRect(hwnd_, nullptr, FALSE);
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
        bool hasPresentedBaseline_ = false;
        UINT swapChainWidth_ = 0, swapChainHeight_ = 0;
        UINT swapBackBufferIndex_ = UINT_MAX;
        UINT swapChainFrameIndex_ = 0;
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
        bool tooltipRepaintPending_ = false;
        D2D1_RECT_F lastTooltipDamageDip_{};
        bool lastTooltipDamageValid_ = false;
        bool focusDirty_ = false;
        bool showFocusRing_ = false;
        D2D1_RECT_F lastFocusDamageDip_{};
        bool lastFocusDamageValid_ = false;
        std::vector<D2D1_RECT_F> lastOverlayDamageDip_;
        bool lastOverlayRequiresFull_ = false;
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
        ComPtr<ICompositionBrush> wallpaperBrush_;   // 进程级共享 Mica 表面的窗口引用
        static inline std::mutex renderCachePolicyMutex_;
        static inline RenderCachePolicy defaultRenderCachePolicy_{};
        std::optional<RenderCachePolicy> renderCachePolicyOverride_;
        static inline std::mutex presentDamagePolicyMutex_;
        static inline PresentDamagePolicy defaultPresentDamagePolicy_{};
        std::optional<PresentDamagePolicy> presentDamagePolicyOverride_;
        PresentDamageStats presentDamageStats_{};
        std::atomic<bool> fullRedrawRequested_{ false };
        bool fullRedrawInFlight_ = false;
        bool renderContentBaseCalled_ = false;
        bool customRenderContentRequiresFull_ = false;
        bool lastFrameThemeChanged_ = true;
        RenderCacheStats renderCacheStats_{};
        detail::LastFrameInspection lastFrameInspection_{};
        uint64_t renderFrameSerial_ = 0;
        unsigned long long cacheFrameTick_ = 0;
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
        mutable std::unordered_map<StyleCacheKey, StyleCacheEntry, StyleCacheKeyHash> styleCache_;
        mutable std::list<StyleCacheKey> styleCacheOrder_;   // front = MRU, back = LRU
        size_t styleCacheCapacity_ = 512;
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
        bool animationsPaused_ = false;
        bool displayFramePacing_ = false;
        detail::DisplayFrameClock displayClock_;
        bool presentRetry_ = false;
        std::vector<RECT> presentDirtyRects_;
 #ifdef ZUFYUI_EXPERIMENTAL_DIRTY_RECT_OVERLAY
        bool presentDamageDebugOverlay_ = false;
        D2D1_COLOR_F presentDamageOverlayColor_ = D2D1::ColorF(0.68f, 0.22f, 0.95f, 0.28f);
        ComPtr<ID2D1SolidColorBrush> damageDebugBrush_;
        std::vector<RECT> lastDamageOverlayPixels_;
#endif
        using PresentTxState = detail::PresentTransactionState;
        PresentTxState presentTxState_ = PresentTxState::Idle;
        detail::FrameStats debugStats_;      // 调试：当前帧统计（仅调试开启时更新）
        bool wasMinimized_ = false;         // 上一状态是否最小化（只有“最小化→还原”才恢复 owned 子窗口）
        bool inSizeMove_ = false;           // 正在拖动/缩放循环：WM_NCHITTEST 直接返回 HTCAPTION，避免每次全树命中检测
        bool imePosUpdating_ = false;
        HIMC defaultIMC_ = nullptr;

        std::wstring compositionText_;
        bool hasComposition_ = false;
        int compositionCursorPos_ = 0;

        // 单线程渲染保留可重入临界区，供 LockRender() 与帧绘制共享。
        mutable std::recursive_mutex renderLock_;     // 保护布局/绘制/Present 临界区；recursive；mutable 供 const 读取方加锁
        mutable std::mutex gpuLock_;                  // 交换链/设备资源串行锁（Present 与建/弃设备）
        std::atomic<int> frameRateLimit_{ -1 };        // A3：-1=未设(用进程默认) / 0=显式不限 / >0=fps 上限（SetFrameRateLimit(负值) 会归一为 0，即“显式不限”）
        static inline std::atomic<int> s_defaultFrameRateLimit{ 0 }; // A3：进程默认帧率上限（0=不限）
        std::atomic<bool> uiAnimating_{ false };      // UI 线程发布：本帧是否有活跃动画（供计时器与 present 续帧协调）
        std::unordered_set<UIElement*> pendingRepaint_;
        std::unordered_set<UIElement*> deferredRepaints_;   // 离屏/不可见元素的未消费重绘，不驱动续帧
        // id -> element-coordinate dirty rect; consumed and cleared by RenderFrame.
        std::unordered_map<uint64_t, std::vector<D2D1_RECT_F>> pendingLocalDamage_;
        std::unordered_set<UIElement*> animationCulledScratch_;   // 本帧被裁剪的动画子树根
        bool layoutInvalidated_;
        // 用于记录上一帧活跃动画元素
        std::unordered_set<UIElement*> lastActiveAnimElements_;
        std::unordered_set<UIElement*> activeAnimScratch_;

        bool timerRunning_ = false;
    };

    inline Window::BackdropCacheStats Window::GetBackdropCacheStats() {
        SharedMicaCache& cache = SharedMicaWallpaper();
        return BackdropCacheStats{ cache.builds, cache.reuses, cache.invalidations };
    }

    // ---------- UIElement 路由实现（需 Window 完整类型） ----------
    namespace detail {
        inline uint64_t RegisterWindowDeadline(
            Window* window, uint64_t dueTickMs, std::function<void()> callback) {
            return window ? window->RegisterDeadline(dueTickMs, std::move(callback)) : 0;
        }
        inline void CancelWindowDeadline(Window* window, uint64_t token) {
            if (window && token) window->CancelDeadline(token);
        }
    }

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
    inline void UIElement::TickAnimation(float deltaTime) {
        Window* active = detail::g_animationTickWindow.load(std::memory_order_relaxed);
        if (active && !active->AnimationTickAllows(this)) return;
        UpdateAnimation(deltaTime);
    }
    inline bool UIElement::IsAnimationTickEligible() const {
        Window* active = detail::g_animationTickWindow.load(std::memory_order_relaxed);
        return !active || active->AnimationTickAllows(this);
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
    inline bool UIElement::ProviderStyleMayAffectHover() const {
        const Window* w = GetWindow();
        if (!w) return false;
        if (w->GetStyleProvider()) return true;
        return w->IsUsingAppStyleProvider() && StyleManager::AppProvider() != nullptr;
    }
    inline void UIElement::RequestRepaint() {
        // Theme application is a single full-frame transaction. Letting every
        // themed setter enqueue a follow-up repaint after that frame used to
        // turn one theme switch into several consecutive full submissions.
        if (ThemeManager::IsApplying()) return;
        if (detail::DebugEnabled()) dbgRepaintCount_.fetch_add(1, std::memory_order_relaxed);
        visualRevision_.fetch_add(1, std::memory_order_acq_rel);
        if (Window* w = GetWindow()) w->MarkRepaint(this);
        else UIZSignals::RepaintRequest(nullptr, this);
    }
    inline void UIElement::RequestRepaint(const Rect& dirtyRect) {
        if (ThemeManager::IsApplying()) return;
        if (detail::DebugEnabled()) dbgRepaintCount_.fetch_add(1, std::memory_order_relaxed);
        visualRevision_.fetch_add(1, std::memory_order_acq_rel);
        if (Window* w = GetWindow()) w->MarkRepaint(this, dirtyRect);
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
        // fontOverride_ 含 std::wstring：GetEffectiveFontSpec() 在绘制时读它 → 写侧必须与渲染串行。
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
        // 必须遍历整棵子树：仅注销根节点会让嵌套按钮/文本框留下悬停、焦点或捕获裸指针，
        // 随后父级释放子树时子元素已失去 windowId_，析构函数再也无法反向注销。
        if (Window* current = GetWindow()) {
            if (!parent || parent->GetWindow() != current) {
                auto forgetSubtree = [](auto&& self, UIElement* element, Window* window) -> void {
                    if (!element || !window) return;
                    window->ForgetElement(element);
                    for (UIElement* child : element->GetChildren())
                        self(self, child, window);
                };
                forgetSubtree(forgetSubtree, this, current);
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
        visualRevision_.fetch_add(1, std::memory_order_acq_rel);
        for (UIElement* p = parent_; p; p = p->parent_) { p->measureDirty_ = true; p->subtreeDirty_ = true; }
        if (Window* w = GetWindow()) w->MarkLayoutInvalidated();
        else UIZSignals::LayoutInvalidated(nullptr);
    }

} // namespace ZufyUI

// Core-owned accessibility/debug implementations referenced by inline Window paths.
#include "ZufyUI/core/WindowAccessibility.inl"
