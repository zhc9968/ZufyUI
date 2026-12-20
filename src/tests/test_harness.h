#pragma once
#include "test_pch.h"

namespace ztest {
inline int g_pass = 0;
inline int g_fail = 0;

struct TestSuite {
    const char* name;
    void (*run)();
};
} // namespace ztest

#define CHECK(expr)                                                              \
    do {                                                                         \
        if (expr) { ++ztest::g_pass; }                                           \
        else {                                                                   \
            ++ztest::g_fail;                                                     \
            std::printf("  [FAIL] %s:%d  %s\n", __FILE__, __LINE__, #expr);      \
            std::fflush(stdout);                                                 \
        }                                                                        \
    } while (0)

// Compile-time checks shared by every test module.
static_assert(d::HasAddChild1<ColumnBox>::value,     "ColumnBox should accept one AddChild argument");
static_assert(d::HasAddChild1<RowBox>::value,        "RowBox should accept one AddChild argument");
static_assert(!d::HasAddChild1<GridLayout>::value,   "GridLayout has no single-argument AddChild");
static_assert(d::HasGridAddChild<GridLayout>::value, "GridLayout should accept coordinate AddChild");
static_assert(!d::HasGridAddChild<ColumnBox>::value, "ColumnBox is not a grid container");
static_assert(d::HasAddPage<PageHost>::value,        "PageHost should provide AddPage");
static_assert(!d::HasAddChild1<PageHost>::value,     "PageHost has no single-argument AddChild");
static_assert(d::HasAddChild1<Label>::value,         "Label should accept inline AddChild");
static_assert(!d::HasAddChild1<TableView>::value,    "TableView has no single-argument AddChild");

template<class T> using RootRet = decltype(std::declval<d::WindowApp&>().root(std::declval<d::Ref<T>>()));
static_assert(std::is_same_v<RootRet<ColumnBox>,  d::WindowApp&>, "root(Col) should be available");
static_assert(std::is_same_v<RootRet<RowBox>,     d::WindowApp&>, "root(Row) should be available");
static_assert(std::is_same_v<RootRet<GridLayout>, d::WindowApp&>, "root(Grid) should be available");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().hidden()), d::WindowApp&>,
              "hidden() should be available");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().titleBar(std::declval<d::Ref<Label>>())), d::WindowApp&>,
              "titleBar(Ref<T>) should be available");
static_assert(!std::is_convertible_v<d::Ref<RowBox>, std::shared_ptr<Layout>>,
              "Ref<Derived> to shared_ptr<Base> must use a dedicated overload");
static_assert(std::is_move_constructible_v<d::WindowApp>,    "WindowApp must be move constructible");
static_assert(std::is_move_assignable_v<d::WindowApp>,       "WindowApp must be move assignable");
static_assert(!std::is_copy_constructible_v<d::WindowApp>,   "WindowApp must not be copy constructible");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().minSize(1, 1)), d::WindowApp&>,     "minSize");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().position(1, 1)), d::WindowApp&>,    "position");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().frameRateLimit(60)), d::WindowApp&>, "frameRateLimit");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().useAppTheme(true)), d::WindowApp&>, "useAppTheme");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().dropTarget(true)), d::WindowApp&>,  "dropTarget");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().titleBarVisible(true)), d::WindowApp&>, "titleBarVisible");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().showTitleText(true)), d::WindowApp&>, "showTitleText");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().menuBarInTitleBar(true)), d::WindowApp&>, "menuBarInTitleBar");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().icon(nullptr, nullptr)), d::WindowApp&>, "icon");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().theme(std::declval<const Theme&>())), d::WindowApp&>, "theme");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().on<&Window::Closed>([]{})), d::WindowApp&>, "on<&Window::Closed>");

template<class Pred>
static bool PumpUntil(Pred pred, int timeoutMs = 3000) {
    const DWORD start = GetTickCount();
    while ((int)(GetTickCount() - start) < timeoutMs) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (pred()) return true;
        const int elapsed = (int)(GetTickCount() - start);
        const DWORD wait = (DWORD)max(1, min(5, timeoutMs - elapsed));
        MsgWaitForMultipleObjects(0, nullptr, FALSE, wait, QS_ALLINPUT);
    }
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return pred();
}

static void PumpFor(int milliseconds) {
    const DWORD start = GetTickCount();
    for (;;) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            // A self-invalidating animation (notably the unlocked blocking present
            // path) can keep posting WM_PAINT forever. Time-bounded pumps must still
            // honor their deadline instead of draining into an infinite inner loop.
            if ((int)(GetTickCount() - start) >= milliseconds) return;
        }
        const int elapsed = (int)(GetTickCount() - start);
        if (elapsed >= milliseconds) break;
        const DWORD wait = (DWORD)max(1, min(5, milliseconds - elapsed));
        MsgWaitForMultipleObjects(0, nullptr, FALSE, wait, QS_ALLINPUT);
    }
}

namespace ztest {
inline int RunSuites(int argc, char** argv, const TestSuite* suites, size_t count,
    const char* moduleName) {
    SetConsoleOutputCP(CP_UTF8);
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    const char* selected = "all";
    bool listOnly = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--list") == 0) {
            listOnly = true;
            continue;
        }
        if (std::strcmp(argv[i], "--suite") == 0 && i + 1 < argc) {
            selected = argv[++i];
            continue;
        }
        std::printf("Unknown argument: %s\nUsage: %s [--list | --suite <name or substring>]\n",
            argv[i], moduleName);
        return 2;
    }
    if (listOnly) {
        for (size_t i = 0; i < count; ++i) std::printf("%s\n", suites[i].name);
        return 0;
    }

    detail::InitializeUIThread();
    std::printf("=== ZufyUI self-test [%s] ===\n", moduleName);
    if (std::strcmp(selected, "all") != 0) std::printf("filter: %s\n", selected);
    int matched = 0;
    for (size_t i = 0; i < count; ++i) {
        if (std::strcmp(selected, "all") != 0 && std::strstr(suites[i].name, selected) == nullptr) continue;
        suites[i].run();
        ++matched;
    }
    if (!matched) {
        std::printf("No suite matched \"%s\" in module %s; use --list to inspect names.\n",
            selected, moduleName);
        return 2;
    }
    std::printf("\nPassed %d, failed %d\n", g_pass, g_fail);
    if (g_fail) {
        std::printf("Result: FAILED\n");
        return 1;
    }
    std::printf("Result: OK\n");
    return 0;
}
} // namespace ztest
