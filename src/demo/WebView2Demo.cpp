#include "pch.h"
#include "WebView2.h"
#include "WebView2Demo.h"
#include "ZufyUIProfessional.h"
#ifdef ZUFYUI_GALLERY
#include "GalleryLoader.h"
#endif

namespace ZufyUIDemo {
namespace {

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

using QueryRuntimeFn = HRESULT(STDAPICALLTYPE*)(PCWSTR, LPWSTR*);
using CreateEnvironmentFn = HRESULT(STDAPICALLTYPE*)(
    PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions*,
    ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*);

struct LoaderApi {
    HMODULE module = nullptr;
    QueryRuntimeFn query = nullptr;
    CreateEnvironmentFn createEnvironment = nullptr;
};

std::wstring ExecutableDirectory() {
    std::wstring buffer(MAX_PATH, L'\0');
    for (;;) {
        const DWORD written = GetModuleFileNameW(
            nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (written == 0) return {};
        if (written < buffer.size() - 1) {
            buffer.resize(written);
            const size_t slash = buffer.find_last_of(L"\\/");
            if (slash == std::wstring::npos) return {};
            buffer.resize(slash + 1);
            return buffer;
        }
        buffer.resize(buffer.size() * 2);
    }
}

const LoaderApi& GetLoaderApi() {
    static const LoaderApi api = [] {
        LoaderApi result;
#ifdef ZUFYUI_GALLERY
        static GalleryLoader embedded;
        result.module = embedded.Open();
        if (!result.module) embedded.Reset();
#else
        const std::wstring directory = ExecutableDirectory();
        if (directory.empty()) return result;
        const std::wstring path = directory + L"WebView2Loader.dll";
        result.module = LoadLibraryW(path.c_str());
#endif
        if (!result.module) return result;
        result.query = reinterpret_cast<QueryRuntimeFn>(
            GetProcAddress(result.module, "GetAvailableCoreWebView2BrowserVersionString"));
        result.createEnvironment = reinterpret_cast<CreateEnvironmentFn>(
            GetProcAddress(result.module, "CreateCoreWebView2EnvironmentWithOptions"));
        if (!result.query || !result.createEnvironment) {
#ifdef ZUFYUI_GALLERY
            embedded.Reset();
#else
            FreeLibrary(result.module);
#endif
            result = {};
        }
        return result;
    }();
    return api;
}

std::wstring HexHResult(HRESULT hr) {
    wchar_t buffer[24]{};
    swprintf_s(buffer, L"0x%08X", static_cast<unsigned>(hr));
    return buffer;
}

std::wstring TrimCopy(std::wstring value) {
    const size_t first = value.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos) return {};
    const size_t last = value.find_last_not_of(L" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::wstring NormalizeUrl(std::wstring value) {
    value = TrimCopy(std::move(value));
    if (value.empty()) return {};
    if (value.find(L"://") == std::wstring::npos &&
        value.rfind(L"about:", 0) != 0) {
        value = L"https://" + value;
    }
    return value;
}

std::wstring EnvironmentValue(const wchar_t* name) {
    const DWORD required = GetEnvironmentVariableW(name, nullptr, 0);
    if (required == 0) return {};
    std::wstring value(required, L'\0');
    const DWORD copied = GetEnvironmentVariableW(
        name, value.data(), static_cast<DWORD>(value.size()));
    if (copied == 0 || copied >= value.size()) return {};
    value.resize(copied);
    return value;
}

std::wstring JoinPath(std::wstring base, const std::wstring& child) {
    if (!base.empty() && base.back() != L'\\' && base.back() != L'/')
        base.push_back(L'\\');
    base += child;
    return base;
}

bool IsWritableDirectory(const std::wstring& folder) {
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (error) return false;
    wchar_t leaf[80]{};
    swprintf_s(leaf, L".zufyui-write-%lu-%llu.tmp",
        GetCurrentProcessId(), static_cast<unsigned long long>(GetTickCount64()));
    const std::wstring probe = JoinPath(folder, leaf);
    HANDLE file = CreateFileW(probe.c_str(), GENERIC_WRITE | DELETE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    const char byte = 'x';
    DWORD written = 0;
    const BOOL ok = WriteFile(file, &byte, 1, &written, nullptr);
    CloseHandle(file);
    return ok && written == 1;
}

bool BuildUserDataFolder(std::wstring& folder) {
    std::vector<std::wstring> candidates;
    if (const std::wstring overrideFolder =
            EnvironmentValue(L"ZUFYUI_WEBVIEW2_USER_DATA_FOLDER");
        !overrideFolder.empty()) {
        candidates.push_back(overrideFolder);
    }
    if (const std::wstring local = EnvironmentValue(L"LOCALAPPDATA");
        !local.empty()) {
        candidates.push_back(JoinPath(local, L"ZufyUI\\WebView2Data"));
    }
    wchar_t temp[MAX_PATH]{};
    const DWORD tempLength = GetTempPathW(MAX_PATH, temp);
    if (tempLength > 0 && tempLength < MAX_PATH) {
        candidates.push_back(JoinPath(
            std::wstring(temp, tempLength), L"ZufyUI\\WebView2Data"));
    }
    if (const std::wstring exeDir = ExecutableDirectory(); !exeDir.empty())
        candidates.push_back(JoinPath(exeDir, L"WebView2Data"));

    for (const std::wstring& candidate : candidates) {
        if (IsWritableDirectory(candidate)) {
            folder = candidate;
            return true;
        }
    }
    return false;
}

std::string Utf8FromWide(std::wstring_view text) {
    if (text.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(),
        static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string result(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
        result.data(), size, nullptr, nullptr);
    return result;
}

void WriteSmokeLog(const std::wstring& text) {
    const std::wstring path = ExecutableDirectory() + L"webview2-smoke.txt";
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ,
        nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    const std::string bytes = Utf8FromWide(text);
    DWORD written = 0;
    WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
    CloseHandle(file);
}

BOOL CALLBACK VisibleChildProc(HWND child, LPARAM context) {
    if (IsWindowVisible(child)) {
        *reinterpret_cast<bool*>(context) = true;
        return FALSE;
    }
    return TRUE;
}

bool HasVisibleChildWindow(HWND parent) {
    bool found = false;
    if (parent && IsWindow(parent))
        EnumChildWindows(parent, VisibleChildProc, reinterpret_cast<LPARAM>(&found));
    return found;
}

} // namespace

struct WebView2Host::Impl final : std::enable_shared_from_this<WebView2Host::Impl> {
    explicit Impl(std::shared_ptr<ZufyUI::WebView> owner) : view(std::move(owner)) {}
    ~Impl() { Close(); }

    void SetStatusCallback(StatusCallback callback) {
        std::wstring current;
        bool isError = false;
        StatusCallback selected;
        {
            std::lock_guard<std::mutex> lock(mutex);
            callback_ = std::move(callback);
            selected = callback_;
            current = status;
            isError = statusError;
        }
        if (selected && !current.empty()) selected(current, isError);
    }

    void Initialize(std::wstring initialUrl) {
        auto weak = weak_from_this();
        ZufyUI::detail::PostToUIThread([weak, url = std::move(initialUrl)]() mutable {
            if (auto live = weak.lock()) live->StartInitialize(std::move(url));
        });
    }

    bool Navigate(std::wstring url) {
        const std::wstring normalized = NormalizeUrl(std::move(url));
        if (normalized.empty()) {
            Publish(L"请输入要加载的网址。", true);
            return false;
        }
        auto weak = weak_from_this();
        ZufyUI::detail::PostToUIThread([weak, url = normalized]() mutable {
            if (auto live = weak.lock()) live->RequestNavigate(std::move(url));
        });
        return true;
    }

    void Close() {
        if (closed.exchange(true)) return;
        if (web) {
            if (hasNavigationToken)
                web->remove_NavigationCompleted(navigationToken);
            hasNavigationToken = false;
        }
        if (auto owner = view.lock()) {
            owner->Close();
        } else if (controller) {
            controller->Close();
        }
        web.Reset();
        controller.Reset();
        environment.Reset();
        ready.store(false);
        navigationCompleted.store(false);
        navigationSucceeded.store(false);
    }

    bool IsReady() const { return ready.load(); }
    bool IsNavigationCompleted() const { return navigationCompleted.load(); }
    bool NavigationSucceeded() const { return navigationSucceeded.load(); }
    std::wstring NavigationSource() const {
        std::lock_guard<std::mutex> lock(mutex);
        return navigationSource;
    }
    std::wstring GetStatus() const {
        std::lock_guard<std::mutex> lock(mutex);
        return status;
    }

private:
    void Publish(std::wstring text, bool error) {
        auto weak = weak_from_this();
        ZufyUI::detail::PostToUIThread(
            [weak, text = std::move(text), error]() mutable {
                if (auto live = weak.lock()) live->PublishOnUI(std::move(text), error);
            });
    }

    void PublishOnUI(std::wstring text, bool error) {
        if (closed.load()) return;
        StatusCallback callback;
        std::wstring current;
        {
            std::lock_guard<std::mutex> lock(mutex);
            status = std::move(text);
            statusError = error;
            current = status;
            callback = callback_;
        }
        if (callback) callback(current, error);
    }

    void Fail(std::wstring text) {
        initializing = false;
        Publish(std::move(text), true);
    }

    void StartInitialize(std::wstring initialUrl) {
        if (closed.load() || initializing || ready.load()) return;
        initializing = true;
        {
            std::lock_guard<std::mutex> lock(mutex);
            pendingUrl = std::move(initialUrl);
        }

        const LoaderApi& api = GetLoaderApi();
        auto owner = view.lock();
        if (!owner || !owner->GetHostHwnd() || !IsWindow(owner->GetHostHwnd())) {
            Fail(L"WebView2 初始化失败：HwndView 宿主窗口不可用。");
            return;
        }
        if (!api.module || !api.query || !api.createEnvironment) {
#ifdef ZUFYUI_GALLERY
            const std::wstring fallback = L"无法释放或加载内嵌的 WebView2Loader.dll，请检查本地应用数据目录权限。";
#else
            owner->Probe(nullptr);
            const std::wstring fallback =
                L"未找到 WebView2Loader.dll；请确认它与当前程序位于同一目录。";
#endif
            owner->SetFallback(fallback);
            Fail(fallback);
            return;
        }

        const ZufyUI::WebView::Status probed = owner->Probe(api.module);
        if (probed != ZufyUI::WebView::Status::Pending) {
            const std::wstring fallback = probed ==
                    ZufyUI::WebView::Status::MissingRuntime
                ? L"未检测到 Microsoft Edge WebView2 Runtime；已显示自绘回退内容。"
                : L"WebView2 适配器不可用；已显示自绘回退内容。";
            owner->SetFallback(fallback);
            Fail(fallback);
            return;
        }

        runtimeVersion = L"未知版本";
        LPWSTR version = nullptr;
        if (SUCCEEDED(api.query(nullptr, &version)) && version && *version)
            runtimeVersion = version;
        if (version) CoTaskMemFree(version);

        std::wstring userDataFolder;
        if (!BuildUserDataFolder(userDataFolder)) {
            const std::wstring fallback =
                L"WebView2 初始化失败：无法创建用户数据目录。";
            owner->SetFallback(fallback);
            Fail(fallback);
            return;
        }

        Publish(L"正在创建 WebView2 环境（Runtime " + runtimeVersion + L"）…", false);
        auto weak = weak_from_this();
        auto handler = Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [weak](HRESULT result, ICoreWebView2Environment* created) -> HRESULT {
                auto live = weak.lock();
                if (!live) return S_OK;
                live->OnEnvironmentCreated(result, created);
                return S_OK;
            });
        if (!handler) {
            Fail(L"WebView2 初始化失败：无法创建环境回调。");
            return;
        }
        const HRESULT hr = api.createEnvironment(
            nullptr, userDataFolder.c_str(), nullptr, handler.Get());
        if (FAILED(hr)) {
            Fail(L"创建 WebView2 环境失败（" + HexHResult(hr) + L"）。");
        }
    }

    void OnEnvironmentCreated(HRESULT result, ICoreWebView2Environment* created) {
        ComPtr<ICoreWebView2Environment> environmentRef(created);
        auto weak = weak_from_this();
        ZufyUI::detail::PostToUIThread(
            [weak, result, environmentRef = std::move(environmentRef)]() mutable {
                if (auto live = weak.lock())
                    live->CreateController(result, std::move(environmentRef));
            });
    }

    void CreateController(HRESULT result, ComPtr<ICoreWebView2Environment> created) {
        if (closed.load()) return;
        if (FAILED(result) || !created) {
            Fail(L"创建 WebView2 环境失败（" + HexHResult(result) + L"）。");
            return;
        }
        auto owner = view.lock();
        if (!owner || !owner->GetHostHwnd() || !IsWindow(owner->GetHostHwnd())) {
            Fail(L"WebView2 初始化失败：HwndView 宿主窗口已销毁。");
            return;
        }
        environment = created;
        auto weak = weak_from_this();
        auto handler = Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
            [weak](HRESULT controllerResult, ICoreWebView2Controller* controller) -> HRESULT {
                if (auto live = weak.lock())
                    live->OnControllerCreated(controllerResult, controller);
                return S_OK;
            });
        if (!handler) {
            Fail(L"WebView2 初始化失败：无法创建控制器回调。");
            return;
        }
        const HRESULT hr = environment->CreateCoreWebView2Controller(
            owner->GetHostHwnd(), handler.Get());
        if (FAILED(hr))
            Fail(L"创建 WebView2 控制器失败（" + HexHResult(hr) + L"）。");
    }

    void OnControllerCreated(HRESULT result, ICoreWebView2Controller* created) {
        ComPtr<ICoreWebView2Controller> controllerRef(created);
        auto weak = weak_from_this();
        ZufyUI::detail::PostToUIThread(
            [weak, result, controllerRef = std::move(controllerRef)]() mutable {
                if (auto live = weak.lock())
                    live->FinishController(result, std::move(controllerRef));
            });
    }

    void FinishController(HRESULT result, ComPtr<ICoreWebView2Controller> created) {
        if (closed.load()) {
            if (created) created->Close();
            return;
        }
        if (FAILED(result) || !created) {
            Fail(L"创建 WebView2 控制器失败（" + HexHResult(result) + L"）。");
            return;
        }
        auto owner = view.lock();
        if (!owner || !owner->GetHostHwnd() || !IsWindow(owner->GetHostHwnd())) {
            created->Close();
            Fail(L"WebView2 初始化失败：HwndView 宿主窗口已销毁。");
            return;
        }
        ComPtr<ICoreWebView2> core;
        const HRESULT coreResult = created->get_CoreWebView2(&core);
        if (FAILED(coreResult) || !core) {
            created->Close();
            Fail(L"获取 WebView2 核心对象失败（" + HexHResult(coreResult) + L"）。");
            return;
        }

        controller = created;
        web = core;
        owner->Attach(created.Get(), core.Get());
        // WebView2 creates its Chrome child windows hidden when the parent host
        // is hidden (WebView starts obscured until Attach). Showing the host is
        // not enough to reveal those children; toggle IsVisible after Attach.
        created->put_IsVisible(FALSE);
        created->put_IsVisible(TRUE);

        auto weak = weak_from_this();
        auto navigationHandler = Callback<ICoreWebView2NavigationCompletedEventHandler>(
            [weak](ICoreWebView2* sender,
                   ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                BOOL success = FALSE;
                COREWEBVIEW2_WEB_ERROR_STATUS errorStatus =
                    COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN;
                if (args) {
                    args->get_IsSuccess(&success);
                    args->get_WebErrorStatus(&errorStatus);
                }
                std::wstring source;
                if (sender) {
                    LPWSTR value = nullptr;
                    if (SUCCEEDED(sender->get_Source(&value)) && value)
                        source = value;
                    if (value) CoTaskMemFree(value);
                }
                auto live = weak.lock();
                if (live) {
                    ZufyUI::detail::PostToUIThread(
                        [live, success, errorStatus, source = std::move(source)]() {
                            live->OnNavigationCompleted(
                                success != FALSE, errorStatus, source);
                        });
                }
                return S_OK;
            });
        if (navigationHandler) {
            const HRESULT tokenResult = core->add_NavigationCompleted(
                navigationHandler.Get(), &navigationToken);
            hasNavigationToken = SUCCEEDED(tokenResult);
        }

        initializing = false;
        ready.store(true);
        Publish(L"WebView2 已就绪 · Runtime " + runtimeVersion, false);

        std::wstring initial;
        {
            std::lock_guard<std::mutex> lock(mutex);
            initial = pendingUrl;
        }
        if (!initial.empty()) NavigateCore(std::move(initial));
    }

    void RequestNavigate(std::wstring url) {
        if (closed.load()) return;
        {
            std::lock_guard<std::mutex> lock(mutex);
            pendingUrl = url;
        }
        if (ready.load() && web) {
            NavigateCore(std::move(url));
        } else {
            Publish(L"WebView2 尚未就绪，网址已排队等待初始化完成。", false);
        }
    }

    void NavigateCore(std::wstring url) {
        if (closed.load() || !web) return;
        {
            std::lock_guard<std::mutex> lock(mutex);
            pendingUrl = url;
            awaitingNavigation = true;
            navigationSource.clear();
        }
        navigationCompleted.store(false);
        navigationSucceeded.store(false);
        Publish(L"正在加载：" + url, false);
        const HRESULT hr = web->Navigate(url.c_str());
        if (FAILED(hr)) {
            {
                std::lock_guard<std::mutex> lock(mutex);
                awaitingNavigation = false;
            }
            Fail(L"发起导航失败（" + HexHResult(hr) + L"）：" + url);
        }
    }

    void OnNavigationCompleted(bool success, COREWEBVIEW2_WEB_ERROR_STATUS errorStatus,
                               const std::wstring& source) {
        if (closed.load()) return;
        bool expected = false;
        std::wstring target;
        {
            std::lock_guard<std::mutex> lock(mutex);
            expected = awaitingNavigation;
            target = pendingUrl;
            if (expected && (source.empty() || source == L"about:blank") &&
                target != L"about:blank") {
                return;
            }
            if (expected) awaitingNavigation = false;
            if (expected) navigationSource = source;
        }
        if (expected) {
            navigationCompleted.store(true);
            navigationSucceeded.store(success);
        }
        if (success) {
            Publish(L"导航完成：" + (source.empty() ? target : source), false);
        } else {
            Publish(L"导航失败（WebView2 错误码 " +
                    std::to_wstring(static_cast<int>(errorStatus)) + L"）：" +
                    (source.empty() ? target : source), true);
        }
    }

    std::weak_ptr<ZufyUI::WebView> view;
    std::function<void(std::wstring_view, bool)> callback_;
    std::wstring status;
    bool statusError = false;
    bool initializing = false;
    bool hasNavigationToken = false;
    EventRegistrationToken navigationToken{};
    bool awaitingNavigation = false;
    std::wstring pendingUrl;
    std::wstring navigationSource;
    std::wstring runtimeVersion;
    mutable std::mutex mutex;
    std::atomic<bool> closed{ false };
    std::atomic<bool> ready{ false };
    std::atomic<bool> navigationCompleted{ false };
    std::atomic<bool> navigationSucceeded{ false };
    ComPtr<ICoreWebView2Environment> environment;
    ComPtr<ICoreWebView2Controller> controller;
    ComPtr<ICoreWebView2> web;
};

WebView2Host::WebView2Host(std::shared_ptr<ZufyUI::WebView> view)
    : impl_(std::make_shared<Impl>(std::move(view))) {}

WebView2Host::~WebView2Host() {
    if (impl_) impl_->Close();
}

void WebView2Host::SetStatusCallback(StatusCallback callback) {
    if (impl_) impl_->SetStatusCallback(std::move(callback));
}

void WebView2Host::Initialize(std::wstring initialUrl) {
    if (impl_) impl_->Initialize(std::move(initialUrl));
}

bool WebView2Host::Navigate(std::wstring url) {
    return impl_ && impl_->Navigate(std::move(url));
}

void WebView2Host::Close() {
    if (impl_) impl_->Close();
}

bool WebView2Host::IsReady() const { return impl_ && impl_->IsReady(); }
bool WebView2Host::IsNavigationCompleted() const {
    return impl_ && impl_->IsNavigationCompleted();
}
bool WebView2Host::NavigationSucceeded() const {
    return impl_ && impl_->NavigationSucceeded();
}
std::wstring WebView2Host::NavigationSource() const {
    return impl_ ? impl_->NavigationSource() : std::wstring{};
}
std::wstring WebView2Host::GetStatus() const {
    return impl_ ? impl_->GetStatus() : std::wstring{};
}

int RunWebView2Smoke(int timeoutMs) {
    ZufyUI::detail::InitializeUIThread();
    ZufyUI::Window window;
    if (!window.Create(640, 480, L"ZufyUI WebView2 smoke", -30000, -30000)) {
        WriteSmokeLog(L"result=window-create-failed\n");
        return 10;
    }

    auto root = std::make_shared<ZufyUI::GridLayout>();
    auto web = std::make_shared<ZufyUI::WebView>(window.GetHwnd());
    web->SetFillWidth(true);
    web->SetFillHeight(true);
    root->AddChild(web, 0, 0);
    window.SetRootLayout(root);
    window.ShowNoActivate();
    window.RenderNowSync();

    auto host = std::make_shared<WebView2Host>(web);
    auto closedByWindow = std::make_shared<bool>(false);
    window.Closed.connect([host, closedByWindow]() {
        host->Close();
        *closedByWindow = true;
    });
    host->SetStatusCallback([](std::wstring_view, bool) {});
    host->Initialize(DefaultWebView2Url);

    const ULONGLONG start = GetTickCount64();
    const ULONGLONG budget = timeoutMs > 0 ? static_cast<ULONGLONG>(timeoutMs) : 30000ull;
    while (GetTickCount64() - start < budget &&
           !host->IsNavigationCompleted()) {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) break;
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 20, QS_ALLINPUT);
    }

    const bool ready = host->IsReady();
    const bool completed = host->IsNavigationCompleted();
    const bool succeeded = host->NavigationSucceeded();
    const std::wstring source = host->NavigationSource();
    const std::wstring status = host->GetStatus();
    const bool sourceOk = source.find(L"example.com") != std::wstring::npos;
    const bool visibleChild = HasVisibleChildWindow(web->GetHostHwnd());
    const bool navigationOk =
        ready && completed && succeeded && sourceOk && visibleChild;

    window.Close();
    const ULONGLONG closeStart = GetTickCount64();
    while (window.IsValid() && GetTickCount64() - closeStart < 3000) {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT);
    }
    const bool lifecycleOk =
        !window.IsValid() && *closedByWindow && !host->IsReady();
    const bool passed = navigationOk && lifecycleOk;

    std::wstring report = L"result=";
    report += passed ? L"ok" : L"failed";
    report += L"\nready=" + std::wstring(ready ? L"1" : L"0");
    report += L"\ncompleted=" + std::wstring(completed ? L"1" : L"0");
    report += L"\nsucceeded=" + std::wstring(succeeded ? L"1" : L"0");
    report += L"\nvisibleChild=" + std::wstring(visibleChild ? L"1" : L"0");
    report += L"\nlifecycle=" + std::wstring(lifecycleOk ? L"1" : L"0");
    report += L"\nsource=" + source;
    report += L"\nstatus=" + status + L"\n";
    WriteSmokeLog(report);
    OutputDebugStringW((L"ZufyUI WebView2 smoke: " + report).c_str());

    host->Close();
    if (passed) return 0;
    if (!ready) return 11;
    if (!completed) return 12;
    if (!succeeded || !sourceOk || !visibleChild) return 13;
    return 14;
}

} // namespace ZufyUIDemo
