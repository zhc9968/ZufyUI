// ============================================================================
// src/tests/modules/test_signals.cpp -- signal lifetime, reentrancy and threading
// Shares test_pch.h and test_harness.h with the other module test executables.
// ============================================================================
#include "test_pch.h"
#include "test_harness.h"

struct SignalProbe : Label {
    int total = 0;
    SignalProbe() : Label(L"signal-probe") {}
    void Add(int v) { total += v; }
};

static bool ErrorLogContains(const wchar_t* needle) {
    return detail::DumpErrors().find(needle) != std::wstring::npos;
}

static void test_signal_lifetime() {
    std::printf("信号生命周期 / ConnectWeak\n");

    static_assert(!std::is_copy_constructible_v<ZSignal<>>, "ZSignal must not be copyable");
    static_assert(!std::is_move_constructible_v<ZSignal<>>, "ZSignal must not be movable");
    static_assert(std::is_base_of_v<ConnectionOwner, Button>, "Button must be a ConnectionOwner");
    static_assert(std::is_base_of_v<ConnectionOwner, Window>, "Window must be a ConnectionOwner");

    {
        ZSignal<> sig;
        int calls = 0;
        auto b = std::make_shared<Button>();
        b->Connect(sig, [&calls]() { ++calls; });
        sig.Fire();
        CHECK(calls == 1);
        b.reset();
        sig.Fire();
        CHECK(calls == 1);
    }

    {
        ZSignal<int> sig;
        auto p = std::make_shared<SignalProbe>();
        auto weakConn = ConnectWeak(p, sig, &SignalProbe::Add);
        sig.Fire(2);
        CHECK(p->total == 2);

        auto freeConn = Connect(p.get(), sig, &SignalProbe::Add);
        sig.Fire(3);
        CHECK(p->total == 8);
        freeConn.disconnect();
        CHECK(!freeConn.isConnected());
        sig.Fire(4);
        CHECK(p->total == 12);

        weakConn.disconnect();
        CHECK(!weakConn.isConnected());
        sig.Fire(5);
        CHECK(p->total == 12);

        auto weakRef = ConnectWeak(p, sig, [](SignalProbe& self, int v) { self.total += v; });
        sig.Fire(6);
        CHECK(p->total == 18);
        auto moved = std::move(weakRef);
        CHECK(!weakRef.isConnected());
        CHECK(moved.isConnected());
        moved.disconnect();
        sig.Fire(7);
        CHECK(p->total == 18);

        p.reset();
        sig.Fire(8);
        CHECK(!p);
    }

    {
        ZSignal<int> sig;
        auto p = std::make_shared<SignalProbe>();
        int observed = 0;
        auto conn = Connect(p.get(), sig, [&observed](int v) { observed += v; });
        sig.Fire(2);
        CHECK(observed == 2);
        auto copy = conn;
        conn.disconnect();
        CHECK(!copy.isConnected());
        sig.Fire(3);
        CHECK(observed == 2);
        p.reset();
    }

    {
        Connection dangling;
        {
            ZSignal<int> sig;
            dangling = sig.connect([](int) {});
            CHECK(dangling.isConnected());
        }
        CHECK(!dangling.isConnected());
        dangling.disconnect();
    }

    {
        Window w;
        ZSignal<> sig;
        int calls = 0;
        w.Connect(sig, [&calls]() { ++calls; });
        sig.Fire();
        CHECK(calls == 1);
    }

    {
        auto btn = d::ZBtn(L"dsl-signal");
        int calls = 0;
        btn.on(btn->Clicked, [&calls]() { ++calls; });
        btn->Clicked.Fire();
        CHECK(calls == 1);
    }

    {
        auto app = d::ZApp();
        int closed = 0;
        app.on<&Window::Closed>([&closed]() { ++closed; });
        app.window().Closed.Fire();
        CHECK(closed == 1);
    }
}

static void test_signal_reentrancy_and_exception() {
    std::printf("信号重入 / 槽异常\n");

    {
        ZSignal<int> sig;
        std::vector<int> order;
        sig.connect([&](int v) {
            order.push_back(v);
            if (v == 1) sig.Fire(2);
        });
        sig.connect([&](int v) {
            order.push_back(v * 10);
        });
        sig.Fire(1);
        CHECK(order.size() == 4);
        CHECK(order[0] == 1);
        CHECK(order[1] == 2);
        CHECK(order[2] == 20);
        CHECK(order[3] == 10);
    }

    {
        ZSignal<> sig;
        int after = 0;
        bool caught = false;
        auto throwing = sig.connect([]() { throw std::runtime_error("slot"); });
        sig.connect([&]() { ++after; });
        try {
            sig.Fire();
        } catch (const std::runtime_error&) {
            caught = true;
        }
        CHECK(caught);
        CHECK(after == 0);                 // exception stops later slots
        throwing.disconnect();
        sig.Fire();                        // depth guard restored
        CHECK(after == 1);
    }
}

static void test_signal_threading() {
    std::printf("信号线程 / 取消 / 弱引用保活\n");

    {
        ZSignal<int> sig;
        auto p = std::make_shared<SignalProbe>();
        std::promise<int> got;
        auto future = got.get_future();
        ConnectWeak(p, sig, [&](SignalProbe*, int v) {
            got.set_value(v);
        }, ConnectionThread::NewThread);
        sig.Fire(5);
        CHECK(future.wait_for(std::chrono::seconds(2)) == std::future_status::ready);
        CHECK(future.get() == 5);

        p.reset();
        sig.Fire(6);   // weak receiver gone; detached task must no-op
    }

    {
        ZSignal<int> sig;
        auto p = std::make_shared<SignalProbe>();
        std::latch started(1);
        std::latch release(1);
        std::promise<void> finished;
        auto done = finished.get_future();
        ConnectWeak(p, sig, [&](SignalProbe*, int) {
            started.count_down();
            release.wait();
            finished.set_value();
        }, ConnectionThread::NewThread);
        sig.Fire(1);
        started.wait();

        std::weak_ptr<SignalProbe> weak = p;
        p.reset();
        CHECK(!weak.expired());            // slot holds a shared_ptr while running
        release.count_down();
        CHECK(done.wait_for(std::chrono::seconds(2)) == std::future_status::ready);
        for (int i = 0; i < 200 && !weak.expired(); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        CHECK(weak.expired());
    }

    {
        detail::InitializeUIThread();
        if (!detail::g_uiDispatcherWindow) {
            std::printf("  [skip] UI dispatcher unavailable\n");
            return;
        }

        ZSignal<> sig;
        auto p = std::make_shared<Button>();
        int calls = 0;
        auto conn = p->Connect(sig, [&]() { ++calls; }, ConnectionThread::UIThread);

        std::promise<void> posted;
        auto postedFuture = posted.get_future();
        std::thread worker([&]() {
            sig.Fire();
            posted.set_value();
        });
        postedFuture.wait();
        worker.join();

        conn.disconnect();
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        CHECK(calls == 0);                 // queued task sees alive == false
    }
}

static void test_signal_cross_thread_exception_boundaries() {
    std::printf("信号跨线程异常边界\n");
    detail::InitializeUIThread();

    {
        detail::ClearErrors();
        ZSignal<> sig;
        std::atomic<bool> entered{ false };
        auto conn = sig.connect([&]() {
            entered.store(true);
            throw std::runtime_error("new thread slot");
        }, ConnectionThread::NewThread);

        bool escaped = false;
        try { sig.Fire(); }
        catch (...) { escaped = true; }
        CHECK(!escaped);
        CHECK(PumpUntil([&]() {
            return entered.load() && ErrorLogContains(L"NewThread slot threw");
        }, 3000));
        conn.disconnect();
    }

    {
        detail::ClearErrors();
        ZSignal<> sig;
        int after = 0;
        auto throwing = sig.connect([]() {
            throw std::runtime_error("ui thread slot");
        }, ConnectionThread::UIThread);
        auto following = sig.connect([&]() { ++after; }, ConnectionThread::UIThread);

        bool escaped = false;
        try { sig.Fire(); }
        catch (...) { escaped = true; }
        CHECK(!escaped);
        CHECK(after == 1);   // each guarded UI task is isolated; later slots still run
        CHECK(ErrorLogContains(L"[E] UIThread"));
        throwing.disconnect();
        following.disconnect();
    }

    {
        detail::ClearErrors();
        ZSignal<> sig;
        std::atomic<bool> entered{ false };
        auto conn = sig.connect([&]() {
            entered.store(true);
            throw std::runtime_error("queued UI slot");
        }, ConnectionThread::UIThread);

        std::thread worker([&]() { sig.Fire(); });
        worker.join();
        CHECK(PumpUntil([&]() {
            return entered.load() && ErrorLogContains(L"[E] UIThread");
        }, 3000));
        conn.disconnect();
    }

    {
        detail::ClearErrors();
        CHECK(detail::QueueToUIThread([]() {
            throw std::runtime_error("generic dispatcher task");
        }));
        CHECK(PumpUntil([&]() {
            return ErrorLogContains(L"UI task threw");
        }, 3000));
    }
}

static void test_message_loop_error_boundaries() {
    std::printf("消息循环 GetMessage 错误 / WM_QUIT\n");
    detail::InitializeUIThread();
    const auto savedProbe = detail::GetMessageLoopTestProbe();
    auto& probe = detail::GetMessageLoopTestProbe();

    {
        Window modal;
        CHECK(modal.Create(180, 110, L"message-loop-quit-probe"));
        CHECK(PostThreadMessageW(GetCurrentThreadId(), WM_QUIT, 37, 0));
        CHECK(modal.RunModal(&modal) == 0);
        bool sawQuit = false;
        WPARAM quitCode = 0;
        MSG queued{};
        while (PeekMessageW(&queued, nullptr, 0, 0, PM_REMOVE)) {
            if (queued.message == WM_QUIT) {
                sawQuit = true;
                quitCode = queued.wParam;
                break;
            }
            TranslateMessage(&queued);
            DispatchMessageW(&queued);
        }
        CHECK(sawQuit);
        CHECK(quitCode == 37);
    }

    {
        detail::ClearErrors();
        probe = { true, ERROR_ACCESS_DENIED, 0 };
        const int result = detail::AppCore::Instance().Run();
        CHECK(result == -1);
        CHECK(probe.calls == 1);
        CHECK(ErrorLogContains(L"GetMessage failed in AppCore::Run"));
    }
    probe = savedProbe;

    {
        Window modal;
        CHECK(modal.Create(180, 110, L"message-loop-error-probe"));
        detail::ClearErrors();
        probe = { true, ERROR_INVALID_WINDOW_HANDLE, 0 };
        const int result = modal.RunModal(&modal);
        CHECK(result == -1);
        CHECK(probe.calls == 1);
        CHECK(ErrorLogContains(L"GetMessage failed in RunModal"));
    }
    probe = savedProbe;
    detail::InitializeUIThread();
}

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "signals-lifetime", test_signal_lifetime },
        { "signals-reentrancy", test_signal_reentrancy_and_exception },
        { "signals-threading", test_signal_threading },
        { "signals-cross-thread-exceptions", test_signal_cross_thread_exception_boundaries },
        { "message-loop-errors", test_message_loop_error_boundaries },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "signals");
}
