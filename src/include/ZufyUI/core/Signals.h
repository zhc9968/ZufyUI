#pragma once
#include "ZufyUI/core/Foundation.h"

namespace ZufyUI {

    // ========== 信号槽机制 ==========
    enum class ConnectionThread {
        CurrentThread,
        NewThread,
        UIThread
    };

    class ConnectionGroup;

    namespace detail {
        inline void RecordError(const wchar_t*, const std::wstring&);

        // Cross-thread callback boundary: C++ exceptions must never escape a
        // detached worker or a Win32 window procedure. Record the failure and
        // keep the UI/process alive.
        template<class Fn>
        inline bool InvokeGuarded(const wchar_t* tag, const wchar_t* message, Fn&& fn) noexcept {
            try {
                std::forward<Fn>(fn)();
                return true;
            }
            catch (...) {
                try { RecordError(tag, message); }
                catch (...) {}
                return false;
            }
        }

        inline std::thread::id g_uiThreadId;
        inline HWND g_uiDispatcherWindow = nullptr;
        inline constexpr UINT WM_UI_TASK = WM_APP + 1;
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
        // Internal message-loop fault injection for deterministic tests.
        struct MessageLoopTestProbe {
            bool enabled = false;
            DWORD error = 0;
            int calls = 0;
        };
        inline MessageLoopTestProbe& GetMessageLoopTestProbe() {
            static MessageLoopTestProbe probe;
            return probe;
        }
        inline BOOL GetMessageForLoop(MSG& msg, HWND filter, UINT minMsg, UINT maxMsg) {
            auto& probe = GetMessageLoopTestProbe();
            if (probe.enabled) {
                ++probe.calls;
                SetLastError(probe.error);
                return -1;
            }
            return GetMessageW(&msg, filter, minMsg, maxMsg);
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
                                InvokeGuarded(L"UIThread", L"UI task threw", *task);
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
                return InvokeGuarded(L"UIThread", L"UI callback threw", fn);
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
        size_t size() const {
            std::lock_guard<std::mutex> lock(mutex_);
            size_t count = 0;
            for (const auto& s : connections_) if (s && s->state &&
                s->state->alive.load(std::memory_order_acquire)) ++count;
            return count;
        }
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
                    try {
                        std::thread([state, slot = data->slot, tupleArgs = std::move(tupleArgs)]() mutable {
                            if (!state->alive.load(std::memory_order_acquire)) return;
                            detail::InvokeGuarded(L"Signal", L"NewThread slot threw", [&]() mutable {
                                std::apply(slot, tupleArgs);
                            });
                            }).detach();
                    }
                    catch (...) {
                        try { detail::RecordError(L"Signal", L"NewThread launch failed"); }
                        catch (...) {}
                    }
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

} // namespace ZufyUI
