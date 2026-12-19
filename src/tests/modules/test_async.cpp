// ============================================================================
// src/tests/modules/test_async.cpp -- async runtime, ViewCore and virtualized data stress
// Shares test_pch.h and test_harness.h with the other module test executables.
// ============================================================================
#include "test_pch.h"
#include "test_harness.h"

static void test_async_edge_cases() {
    std::printf("Async edge cases: no dispatcher / throwing callbacks\n");
    const HWND savedWindow = detail::g_uiDispatcherWindow;
    const std::thread::id savedThread = detail::g_uiThreadId;
    detail::g_uiDispatcherWindow = nullptr;
    detail::g_uiThreadId = std::thread::id();

    {
        std::atomic<int> progressCalls{ 0 };
        std::atomic<bool> completed{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress progress) {
                for (int i = 0; i < 100; ++i) progress.Report((float)i / 100.0f);
                return 1;
            },
            [&](int) { completed = true; },
            {},
            [&](float, const std::wstring&) { progressCalls.fetch_add(1); });
        CHECK(task->Wait());
        CHECK(!completed.load());
        CHECK(progressCalls.load() == 0);
    }

    detail::g_uiDispatcherWindow = savedWindow;
    detail::g_uiThreadId = savedThread;
    detail::InitializeUIThread();

    {
        std::atomic<bool> callbackEntered{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress) { return 2; },
            [&](int) {
                callbackEntered = true;
                throw std::runtime_error("callback");
            });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return callbackEntered.load(); }));
        CHECK(task->GetStatus() == AsyncTaskStatus::Completed);
    }

    {
        std::atomic<bool> progressEntered{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress progress) { progress.Report(0.5f); return 3; },
            [](int) {},
            {},
            [&](float, const std::wstring&) {
                progressEntered = true;
                throw std::runtime_error("progress");
            });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return progressEntered.load(); }));
        CHECK(task->GetStatus() == AsyncTaskStatus::Completed);
    }
}

static void test_viewcore_list_example() {
    std::printf("ViewCore: scroll axis / recycle pool / fetch flow\n");

    {
        viewcore::ScrollAxis axis;
        axis.SetMetrics(400.0f, 1000.0f * 20.0f);
        axis.ScrollTo(2000.0f);
        axis.offset = axis.target;
        auto range = axis.VisibleRange(20.0f, 20.0f, 1000);
        CHECK(!range.empty());
        CHECK(range.first == 99);
        CHECK(range.last == 121);
        axis.EnsureVisible(0.0f, 20.0f);
        CHECK(axis.target == 0.0f);
        axis.SetMetrics(400.0f, 100.0f);
        CHECK(axis.maxOffset == 0.0f);
        CHECK(axis.offset == 0.0f);
    }

    {
        int created = 0, released = 0;
        viewcore::RecyclePool<Label> pool(
            [&]() { ++created; return std::make_shared<Label>(L"row"); },
            [&](Label* label) { ++released; label->SetParent(nullptr); },
            2);
        auto a = pool.Acquire();
        auto b = pool.Acquire();
        CHECK(created == 2);
        pool.Release(a);
        pool.Release(b);
        CHECK(released == 2);
        auto c = pool.Acquire();
        CHECK(created == 2);
        pool.Release(c);
        pool.Trim(0);
        CHECK(pool.IdleCount() == 0);
        CHECK(released == 3);
    }

    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }
    {
        viewcore::FetchFlow<std::vector<int>> flow;
        std::atomic<bool> ready{ false };
        flow.Start(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress) {
                return std::vector<int>{ 10, 20, 30 };
            },
            [&](std::vector<int> rows) {
                CHECK(rows.size() == 3);
                CHECK(rows[1] == 20);
                ready = true;
            });
        CHECK(flow.Wait());
        CHECK(PumpUntil([&]() { return ready.load(); }));
        CHECK(flow.GetState() == viewcore::FetchState::Ready);
    }

    {
        ListView lv;
        lv.SetItemCount(10);
        lv.AddItem(L"virtual-add");
        CHECK(lv.GetItemCount() == 11);
        CHECK(lv.GetItemText(10) == L"virtual-add");
        lv.RemoveItem(10);
        CHECK(lv.GetItemCount() == 10);

        lv.SetItemProvider(200000, [](int i) { return L"??? " + std::to_wstring(i); });
        CHECK(lv.GetItemCount() == 200000);
        CHECK(lv.GetItemText(1234) == L"??? 1234");
        detail::InitializeUIThread();
        ListView asyncList;
        asyncList.SetWidth(300.0f); asyncList.SetHeight(200.0f);
        asyncList.Arrange(Rect(0, 0, 300.0f, 200.0f));
        asyncList.SetAsyncItemProvider(1000, [](int first, int count, AsyncCancelToken, AsyncProgress) {
            ListView::AsyncRowBatch batch;
            batch.first = first;
            for (int i = first; i < first + count; ++i) {
                wchar_t buf[64]; swprintf(buf, 64, L"async %d", i); batch.rows.push_back(buf);
            }
            return batch;
        });
        asyncList.RefreshChildren();
        CHECK(PumpUntil([&]() { return asyncList.GetItemText(0) == L"async 0"; }));

        ListView asyncRich;
        asyncRich.SetWidth(300.0f); asyncRich.SetHeight(200.0f);
        asyncRich.Arrange(Rect(0, 0, 300.0f, 200.0f));
        asyncRich.SetAsyncLabelProvider(1000, [](int first, int count, AsyncCancelToken, AsyncProgress) {
            AsyncLabelBatch batch;
            batch.first = first;
            for (int i = first; i < first + count; ++i) {
                ViewLabelData d;
                LabelRun r; r.text = L"rich " + std::to_wstring(i);
                r.color = Color::FromArgb(255, 255, 0, 0);
                d.runs.push_back(r);
                d.icon = Icon::Close;
                batch.rows.push_back(std::move(d));
            }
            return batch;
        });
        asyncRich.RefreshChildren();
        CHECK(PumpUntil([&]() { return asyncRich.GetItemText(0) == L"rich 0"; }));
        asyncRich.RefreshChildren();
        bool asyncRichFound = false;
        for (UIElement* e : asyncRich.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"rich 0" && lb->HasRichText() && lb->GetIcon() == Icon::Close)
                asyncRichFound = lb->GetDesiredSize().width > 0.0f && lb->GetDesiredSize().height > 0.0f;
        }
        CHECK(asyncRichFound);

        TableView asyncTable;
        asyncTable.SetWidth(400.0f); asyncTable.SetHeight(200.0f);
        asyncTable.SetAsyncCellLabelProvider(1000, 2, [](int first, int count, AsyncCancelToken, AsyncProgress) {
            AsyncCellBatch batch;
            batch.first = first; batch.cols = 2;
            for (int r = first; r < first + count; ++r) {
                std::vector<ViewLabelData> row;
                for (int c = 0; c < 2; ++c) {
                    ViewLabelData d;
                    LabelRun run; run.text = L"cell " + std::to_wstring(r) + L"," + std::to_wstring(c);
                    d.runs.push_back(run);
                    d.icon = Icon::Close;
                    row.push_back(std::move(d));
                }
                batch.rows.push_back(std::move(row));
            }
            return batch;
        });
        asyncTable.Arrange(Rect(0, 0, 400.0f, 200.0f));
        asyncTable.RefreshChildren();
        CHECK(PumpUntil([&]() { return asyncTable.GetItemText(0, 0) == L"cell 0,0"; }));
        asyncTable.RefreshChildren();
        bool asyncCellFound = false;
        for (UIElement* e : asyncTable.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"cell 0,0" && lb->HasRichText() && lb->GetIcon() == Icon::Close)
                asyncCellFound = lb->GetDesiredSize().width > 0.0f && lb->GetDesiredSize().height > 0.0f;
        }
        CHECK(asyncCellFound);

        TreeView asyncTree;
        asyncTree.SetColumnCount(1);
        asyncTree.AddRoot(L"raw");
        asyncTree.SetAsyncNodeLabelProvider([](int first, int count, AsyncCancelToken, AsyncProgress) {
            AsyncCellBatch batch;
            batch.first = first; batch.cols = 1;
            for (int i = first; i < first + count; ++i) {
                ViewLabelData d;
                LabelRun run; run.text = L"node " + std::to_wstring(i);
                d.runs.push_back(run);
                d.icon = Icon::Close;
                batch.rows.push_back({ std::move(d) });
            }
            return batch;
        });
        asyncTree.Arrange(Rect(0, 0, 300.0f, 200.0f));
        asyncTree.RefreshChildren();
        bool asyncNodeFound = false;
        CHECK(PumpUntil([&]() {
            asyncTree.RefreshChildren();
            for (UIElement* e : asyncTree.GetChildren()) {
                auto* lb = dynamic_cast<Label*>(e);
                if (lb && lb->GetText() == L"node 0" && lb->HasRichText() && lb->GetIcon() == Icon::Close) {
                    asyncNodeFound = lb->GetDesiredSize().width > 0.0f && lb->GetDesiredSize().height > 0.0f;
                    return true;
                }
            }
            return false;
        }));
        CHECK(asyncNodeFound);

        lv.SetItemCount(1000);
        CHECK(lv.GetItemCount() == 1000);
        CHECK(lv.GetItemCount() == 1000);
    }
}

static void test_virtual_label_stress() {
    std::printf("Virtual label providers: sync / async stress\n");
    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }
    const int rounds = 24;

    {
        ListView lv;
        lv.SetWidth(360.0f); lv.SetHeight(240.0f);
        lv.Arrange(Rect(0, 0, 360.0f, 240.0f));
        lv.SetItemLabelProvider(200000, [](int i, Label& lb) {
            LabelRun a; a.text = L"row "; a.color = Color::FromArgb(255, 0, 120, 212);
            LabelRun b; b.text = std::to_wstring(i); b.color = Color::FromArgb(255, 220, 40, 40);
            lb.SetRichText({ a, b });
            lb.SetIcon((i & 1) ? Icon::Folder : Icon::Save);
        });
        for (int i = 0; i < rounds; ++i) {
            lv.ScrollToItem((i * 7919) % 200000);
            lv.UpdateAnimation(1.0f);
            lv.RefreshChildren();
            CHECK(!lv.GetChildren().empty());
        }
    }

    {
        ListView lv;
        lv.SetWidth(360.0f); lv.SetHeight(240.0f);
        lv.Arrange(Rect(0, 0, 360.0f, 240.0f));
        lv.SetAsyncLabelProvider(50000, [](int first, int count, AsyncCancelToken token, AsyncProgress) {
            AsyncLabelBatch batch;
            batch.first = first;
            for (int i = first; i < first + count; ++i) {
                if (token.IsCancellationRequested()) break;
                ViewLabelData d;
                LabelRun a; a.text = L"async "; a.color = Color::FromArgb(255, 0, 120, 212);
                LabelRun b; b.text = std::to_wstring(i);
                d.runs = { a, b };
                d.icon = (i & 1) ? Icon::Folder : Icon::Save;
                batch.rows.push_back(std::move(d));
            }
            return batch;
        });
        for (int i = 0; i < rounds; ++i) {
            const int target = (i * 997) % 50000;
            lv.ScrollToItem(target);
            lv.UpdateAnimation(1.0f);
            lv.RefreshChildren();
            CHECK(PumpUntil([&]() {
                lv.RefreshChildren();
                return lv.GetItemText(target).rfind(L"async ", 0) == 0;
            }));
        }
    }

    {
        TableView tv;
        tv.SetWidth(420.0f); tv.SetHeight(220.0f);
        tv.SetCellLabelProvider(100000, 4, [](int r, int c, Label& lb) {
            LabelRun a; a.text = L"c" + std::to_wstring(c) + L" ";
            a.color = Color::FromArgb(255, 0, 120, 212);
            LabelRun b; b.text = std::to_wstring(r);
            b.color = Color::FromArgb(255, 220, 40, 40);
            lb.SetRichText({ a, b });
            lb.SetIcon((c & 1) ? Icon::Folder : Icon::Save);
        });
        tv.Arrange(Rect(0, 0, 420.0f, 220.0f));
        for (int i = 0; i < rounds; ++i) {
            tv.ScrollToCell((i * 7919) % 100000, i & 3);
            tv.UpdateAnimation(1.0f);
            tv.RefreshChildren();
            CHECK(!tv.GetChildren().empty());
        }
    }

    {
        TableView tv;
        tv.SetWidth(420.0f); tv.SetHeight(220.0f);
        tv.SetAsyncCellLabelProvider(50000, 4, [](int first, int count, AsyncCancelToken token, AsyncProgress) {
            AsyncCellBatch batch;
            batch.first = first; batch.cols = 4;
            for (int r = first; r < first + count; ++r) {
                if (token.IsCancellationRequested()) break;
                std::vector<ViewLabelData> row;
                for (int c = 0; c < 4; ++c) {
                    ViewLabelData d;
                    LabelRun a; a.text = L"a" + std::to_wstring(c) + L" ";
                    LabelRun b; b.text = std::to_wstring(r);
                    d.runs = { a, b };
                    d.icon = (c & 1) ? Icon::Folder : Icon::Save;
                    row.push_back(std::move(d));
                }
                batch.rows.push_back(std::move(row));
            }
            return batch;
        });
        tv.Arrange(Rect(0, 0, 420.0f, 220.0f));
        for (int i = 0; i < rounds; ++i) {
            const int target = (i * 997) % 50000;
            tv.ScrollToCell(target, 0);
            tv.UpdateAnimation(1.0f);
            tv.RefreshChildren();
            CHECK(PumpUntil([&]() {
                tv.RefreshChildren();
                return tv.GetItemText(target, 0).rfind(L"a0 ", 0) == 0;
            }));
        }
    }

    {
        TreeView tv;
        tv.SetColumnCount(2);
        for (int i = 0; i < 400; ++i) tv.AddRoot(L"root " + std::to_wstring(i));
        tv.SetNodeLabelProvider([](const std::shared_ptr<TreeNode>& node, int c, Label& lb) {
            if (c == 0 && node && !node->children.empty()) lb.SetIcon(Icon::Folder);
            else lb.SetIcon(Icon::Save);
        });
        tv.SetWidth(420.0f); tv.SetHeight(220.0f);
        tv.Arrange(Rect(0, 0, 420.0f, 220.0f));
        for (int i = 0; i < rounds; ++i) {
            tv.ScrollToNode(tv.GetRootAt(i % 400));
            tv.UpdateAnimation(1.0f);
            tv.RefreshNodeLabels();
            tv.RefreshChildren();
            CHECK(!tv.GetChildren().empty());
        }
    }

    {
        TreeView tv;
        tv.SetColumnCount(1);
        for (int i = 0; i < 400; ++i) tv.AddRoot(L"root " + std::to_wstring(i));
        tv.SetAsyncNodeLabelProvider([](int first, int count, AsyncCancelToken token, AsyncProgress) {
            AsyncCellBatch batch;
            batch.first = first; batch.cols = 1;
            for (int i = first; i < first + count; ++i) {
                if (token.IsCancellationRequested()) break;
                ViewLabelData d;
                LabelRun a; a.text = L"n"; a.color = Color::FromArgb(255, 0, 120, 212);
                LabelRun b; b.text = std::to_wstring(i);
                d.runs = { a, b };
                d.icon = Icon::Save;
                batch.rows.push_back({ std::move(d) });
            }
            return batch;
        });
        tv.SetWidth(420.0f); tv.SetHeight(220.0f);
        tv.Arrange(Rect(0, 0, 420.0f, 220.0f));
        for (int i = 0; i < rounds; ++i) {
            tv.RefreshChildren();
            CHECK(PumpUntil([&]() {
                tv.RefreshChildren();
                for (UIElement* e : tv.GetChildren()) {
                    auto* lb = dynamic_cast<Label*>(e);
                    if (lb && lb->HasRichText()) return true;
                }
                return false;
            }));
        }
    }
}

static void test_async_runtime() {
    std::printf("Async runtime / cancel / progress / lifetime\n");
    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }
    const auto uiThread = std::this_thread::get_id();

    {
        std::promise<int> result;
        auto done = result.get_future();
        std::mutex orderMutex;
        std::vector<int> order;
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress progress) {
                progress.Report(0.25f, L"quarter");
                progress.Report(0.75f, L"three quarters");
                return 42;
            },
            [&](int value) {
                std::lock_guard<std::mutex> lock(orderMutex);
                order.push_back(2);
                CHECK(std::this_thread::get_id() == uiThread);
                result.set_value(value);
            },
            [](std::exception_ptr) { CHECK(false); },
            [&](float, const std::wstring&) {
                std::lock_guard<std::mutex> lock(orderMutex);
                order.push_back(1);
                CHECK(std::this_thread::get_id() == uiThread);
            });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return done.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready; }));
        CHECK(done.get() == 42);
        CHECK(task->GetStatus() == AsyncTaskStatus::Completed);
        std::lock_guard<std::mutex> lock(orderMutex);
        CHECK(!order.empty() && order.back() == 2);
        CHECK(std::is_sorted(order.begin(), order.end()));
    }

    {
        std::shared_ptr<int> owner = std::make_shared<int>(1);
        std::atomic<bool> progressSeen{ false };
        std::atomic<bool> completed{ false };
        auto task = RunAsync<int>(AsyncOwner(owner),
            [](AsyncCancelToken, AsyncProgress progress) {
                progress.Report(0.5f, L"owner-drop");
                return 5;
            },
            [&](int) { completed = true; },
            {},
            [&](float, const std::wstring&) {
                progressSeen = true;
                owner.reset();
            });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return progressSeen.load(); }));
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        CHECK(progressSeen.load());
        CHECK(!completed.load());
    }

    {
        std::atomic<bool> called{ false };
        auto task = RunAsync<int>(
            [](AsyncCancelToken, AsyncProgress) { return 3; },
            [&](int value) { called = (value == 3); });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return called.load(); }));
        CHECK(task->GetStatus() == AsyncTaskStatus::Completed);
    }

    {
        std::latch started(1);
        std::atomic<bool> success{ false }, failed{ false }, canceled{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [&](AsyncCancelToken token, AsyncProgress) {
                started.count_down();
                const DWORD begin = GetTickCount();
                while ((GetTickCount() - begin) < 2000) {
                    if (token.IsCancellationRequested()) return 0;
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                return 7;
            },
            [&](int) { success = true; },
            [&](std::exception_ptr) { failed = true; },
            {},
            [&]() { canceled = true; });
        started.wait();
        CHECK(task->Cancel());
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return canceled.load() || failed.load() || success.load(); }));
        CHECK(canceled.load());
        CHECK(!success.load());
        CHECK(!failed.load());
        CHECK(task->GetStatus() == AsyncTaskStatus::Canceled);
    }

    {
        std::atomic<bool> failed{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress) -> int { throw std::runtime_error("boom"); },
            [](int) { CHECK(false); },
            [&](std::exception_ptr error) {
                CHECK(error != nullptr);
                failed = true;
            });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return failed.load(); }));
        CHECK(task->GetStatus() == AsyncTaskStatus::Failed);
    }

    {
        std::latch started(1);
        std::latch release(1);
        std::atomic<bool> completed{ false };
        auto owner = std::make_shared<int>(1);
        auto task = RunAsync<int>(AsyncOwner(owner),
            [&](AsyncCancelToken, AsyncProgress) {
                started.count_down();
                release.wait();
                return 99;
            },
            [&](int) { completed = true; });
        started.wait();
        owner.reset();
        release.count_down();
        CHECK(task->Wait());
        PumpUntil([&]() { return task->GetStatus() != AsyncTaskStatus::Running; });
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        CHECK(!completed.load());
        CHECK(task->GetStatus() == AsyncTaskStatus::Completed);
    }

    {
        std::latch gate(1);
        std::mt19937 rng(0xA11CEu);   // 固定种子：可复现且断言数稳定
        std::vector<std::shared_ptr<AsyncTask<int>>> tasks;
        std::array<std::atomic<int>, 20> calls{};
        std::vector<bool> canceled(20);
        for (int i = 0; i < 20; ++i) {
            calls[i].store(0);
            canceled[i] = (rng() & 1u) != 0;
            tasks.push_back(RunAsync<int>(AsyncOwner{},
                [&, i](AsyncCancelToken token, AsyncProgress progress) {
                    gate.wait();
                    for (int step = 0; step < 20; ++step) {
                        if (token.IsCancellationRequested()) return i;
                        progress.Report((float)step / 20.0f);
                        std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    }
                    return i;
                },
                [&, i](int value) { CHECK(value == i); calls[i].fetch_add(1); },
                [&](std::exception_ptr) { CHECK(false); },
                {},
                [&, i]() { calls[i].fetch_add(100); }));
        }
        for (int i = 0; i < 20; ++i) if (canceled[i]) tasks[i]->Cancel();
        gate.count_down();
        for (auto& task : tasks) CHECK(task->Wait());
        CHECK(PumpUntil([&]() {
            for (int i = 0; i < 20; ++i) {
                const int expected = canceled[i] ? 100 : 1;
                if (calls[i].load() != expected) return false;
            }
            return true;
        }));
        for (int i = 0; i < 20; ++i) {
            CHECK(tasks[i]->GetStatus() == (canceled[i] ? AsyncTaskStatus::Canceled : AsyncTaskStatus::Completed));
            CHECK(calls[i].load() == (canceled[i] ? 100 : 1));
        }
    }
}

static void test_async_randomized() {
    std::printf("Async randomized callbacks / cancellation / owners\n");
    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }

    constexpr int kTasks = 40;
    std::latch gate(1);
    std::mt19937 rng(0xA5A5F00Du);   // 固定种子：可复现且断言数稳定
    std::array<std::shared_ptr<AsyncTask<int>>, kTasks> tasks;
    std::array<std::shared_ptr<int>, kTasks> owners;
    std::array<std::atomic<int>, kTasks> success{};
    std::array<std::atomic<int>, kTasks> canceled{};
    std::array<std::atomic<int>, kTasks> failed{};
    std::array<bool, kTasks> wasCanceled{};
    std::array<bool, kTasks> ownerAlive{};

    for (int i = 0; i < kTasks; ++i) {
        success[i].store(0);
        canceled[i].store(0);
        failed[i].store(0);
        wasCanceled[i] = (rng() & 1u) != 0;
        ownerAlive[i] = (rng() % 4u) != 0;
        owners[i] = std::make_shared<int>(i);
        tasks[i] = RunAsync<int>(AsyncOwner(owners[i]),
            [&, i](AsyncCancelToken token, AsyncProgress progress) {
                gate.wait();
                for (int step = 0; step < 8; ++step) {
                    if (token.IsCancellationRequested()) return i;
                    progress.Report((float)step / 8.0f, std::to_wstring(i));
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                return i;
            },
            [&, i](int value) { CHECK(value == i); success[i].fetch_add(1); },
            [&, i](std::exception_ptr) { failed[i].fetch_add(1); CHECK(false); },
            {},
            [&, i]() { canceled[i].fetch_add(1); });
        if (wasCanceled[i]) tasks[i]->Cancel();
        if (!ownerAlive[i]) owners[i].reset();
    }
    gate.count_down();
    for (auto& task : tasks) CHECK(task->Wait());

    CHECK(PumpUntil([&]() {
        for (int i = 0; i < kTasks; ++i) {
            const int expectedSuccess = (!wasCanceled[i] && ownerAlive[i]) ? 1 : 0;
            const int expectedCanceled = (wasCanceled[i] && ownerAlive[i]) ? 1 : 0;
            if (success[i].load() != expectedSuccess) return false;
            if (canceled[i].load() != expectedCanceled) return false;
            if (failed[i].load() != 0) return false;
        }
        return true;
    }));
    for (int i = 0; i < kTasks; ++i) {
        CHECK(tasks[i]->GetStatus() == (wasCanceled[i] ? AsyncTaskStatus::Canceled : AsyncTaskStatus::Completed));
        CHECK(success[i].load() == ((!wasCanceled[i] && ownerAlive[i]) ? 1 : 0));
        CHECK(canceled[i].load() == ((wasCanceled[i] && ownerAlive[i]) ? 1 : 0));
        CHECK(failed[i].load() == 0);
    }
}

static void test_async_stress() {
    std::printf("Async stress: 1000 randomized tasks / 20 waves\n");
    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }

    constexpr int kBatch = 50;
    constexpr int kWaves = 20;
    std::mt19937 rng(0xC0FFEEu);   // 固定种子：可复现且断言数稳定
    for (int wave = 0; wave < kWaves; ++wave) {
        std::latch gate(1);
        std::array<std::shared_ptr<AsyncTask<int>>, kBatch> tasks;
        std::array<std::shared_ptr<int>, kBatch> owners;
        std::array<std::atomic<int>, kBatch> success{};
        std::array<std::atomic<int>, kBatch> canceled{};
        std::array<std::atomic<int>, kBatch> failed{};
        std::array<bool, kBatch> cancelIt{};
        std::array<bool, kBatch> throwIt{};
        std::array<bool, kBatch> ownerAlive{};
        std::array<int, kBatch> steps{};

        for (int i = 0; i < kBatch; ++i) {
            success[i].store(0);
            canceled[i].store(0);
            failed[i].store(0);
            cancelIt[i] = (rng() % 4u) == 0;
            throwIt[i] = (rng() % 7u) == 0;
            ownerAlive[i] = (rng() % 5u) != 0;
            steps[i] = 1 + (int)(rng() % 8u);
            owners[i] = std::make_shared<int>(wave * kBatch + i);
            tasks[i] = RunAsync<int>(AsyncOwner(owners[i]),
                [&, i](AsyncCancelToken token, AsyncProgress progress) {
                    gate.wait();
                    if (throwIt[i]) throw std::runtime_error("stress");
                    for (int step = 0; step < steps[i]; ++step) {
                        if (token.IsCancellationRequested()) return i;
                        progress.Report((float)step / (float)steps[i], std::to_wstring(i));
                        std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    }
                    return i;
                },
                [&, i](int value) { CHECK(value == i); success[i].fetch_add(1); },
                [&, i](std::exception_ptr) { failed[i].fetch_add(1); },
                {},
                [&, i]() { canceled[i].fetch_add(1); });
            if (cancelIt[i]) tasks[i]->Cancel();
            if (!ownerAlive[i]) owners[i].reset();
        }
        gate.count_down();
        for (auto& task : tasks) CHECK(task->Wait());
        CHECK(PumpUntil([&]() {
            for (int i = 0; i < kBatch; ++i) {
                const int expectedSuccess = (!cancelIt[i] && !throwIt[i] && ownerAlive[i]) ? 1 : 0;
                const int expectedCanceled = (cancelIt[i] && ownerAlive[i]) ? 1 : 0;
                const int expectedFailed = (!cancelIt[i] && throwIt[i] && ownerAlive[i]) ? 1 : 0;
                if (success[i].load() != expectedSuccess) return false;
                if (canceled[i].load() != expectedCanceled) return false;
                if (failed[i].load() != expectedFailed) return false;
            }
            return true;
        }));
        for (int i = 0; i < kBatch; ++i) {
            const AsyncTaskStatus expected = cancelIt[i] ? AsyncTaskStatus::Canceled
                : (throwIt[i] ? AsyncTaskStatus::Failed : AsyncTaskStatus::Completed);
            CHECK(tasks[i]->GetStatus() == expected);
        }
    }
}

static void test_async_cancel_race() {
    std::printf("Async cancel/completion race (1000)\n");
    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }
    int races = 0;
    for (int i = 0; i < 1000; ++i) {
        std::atomic<bool> success{ false };
        std::atomic<bool> canceled{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress) { return 1; },
            [&](int) { success = true; },
            [](std::exception_ptr) { CHECK(false); },
            {},
            [&]() { canceled = true; });
        const bool requested = task->Cancel();
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return success.load() || canceled.load(); }));
        if (requested && success.load()) ++races;
        CHECK(!(requested && success.load()));
        CHECK(success.load() != canceled.load());
    }
    CHECK(races == 0);
}

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "async-edge", test_async_edge_cases },
        { "viewcore", test_viewcore_list_example },
        { "virtual-label", test_virtual_label_stress },
        { "async-runtime", test_async_runtime },
        { "async-random", test_async_randomized },
        { "async-race", test_async_cancel_race },
        { "async-stress", test_async_stress },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "async");
}
