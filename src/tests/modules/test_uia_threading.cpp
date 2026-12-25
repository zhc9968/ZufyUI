#include "test_pch.h"
#include "test_harness.h"

#include <thread>
#pragma comment(lib, "UIAutomationCore.lib")

class UiaThreadReadProbe final : public Label {
public:
    UiaThreadReadProbe() : Label(L"probe") {}

    std::wstring DefaultAccessibleName() const override {
        const DWORD tid = GetCurrentThreadId();
        lastThread.store(tid, std::memory_order_relaxed);
        readCount.fetch_add(1, std::memory_order_relaxed);
        const DWORD expected = expectedUiThread.load(std::memory_order_relaxed);
        if (expected && tid != expected) offThreadReads.fetch_add(1, std::memory_order_relaxed);
        return L"UIA read probe";
    }

    std::atomic<DWORD> expectedUiThread{ 0 };
    mutable std::atomic<DWORD> lastThread{ 0 };
    mutable std::atomic<int> readCount{ 0 };
    mutable std::atomic<int> offThreadReads{ 0 };
};

class UiaThreadFocusProbe final : public Label {
public:
    UiaThreadFocusProbe() : Label(L"focus probe") {}

    bool IsFocusable() const override { return true; }
    void OnFocus() override {
        const DWORD tid = GetCurrentThreadId();
        lastThread.store(tid, std::memory_order_relaxed);
        focusCount.fetch_add(1, std::memory_order_relaxed);
        const DWORD expected = expectedUiThread.load(std::memory_order_relaxed);
        if (expected && tid != expected) offThreadFocus.fetch_add(1, std::memory_order_relaxed);
    }

    std::atomic<DWORD> expectedUiThread{ 0 };
    mutable std::atomic<DWORD> lastThread{ 0 };
    mutable std::atomic<int> focusCount{ 0 };
    mutable std::atomic<int> offThreadFocus{ 0 };
};

static HRESULT UiaFindByAutomationId(IUIAutomation* automation, IUIAutomationElement* root,
                                     const wchar_t* id, IUIAutomationElement** out) {
    if (!automation || !root || !id || !out) return E_INVALIDARG;
    *out = nullptr;
    VARIANT value;
    VariantInit(&value);
    value.vt = VT_BSTR;
    value.bstrVal = SysAllocString(id);
    if (!value.bstrVal) return E_OUTOFMEMORY;
    ComPtr<IUIAutomationCondition> condition;
    HRESULT hr = automation->CreatePropertyCondition(
        UIA_AutomationIdPropertyId, value, condition.GetAddressOf());
    VariantClear(&value);
    if (FAILED(hr) || !condition) return FAILED(hr) ? hr : E_FAIL;
    return root->FindFirst(TreeScope_Descendants, condition.Get(), out);
}

static void PumpClientMessages() {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

static int RunUiaClientChild(const char* mode, HWND hwnd) {
    const bool mta = std::strcmp(mode, "mta") == 0;
    const bool tolerateShutdown = std::strcmp(mode, "sta-close") == 0;
    HRESULT hr = CoInitializeEx(nullptr, mta ? COINIT_MULTITHREADED : COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) return 10;

    ComPtr<IUIAutomation> automation;
    hr = CoCreateInstance(CLSID_CUIAutomation8, nullptr, CLSCTX_INPROC_SERVER,
                          IID_PPV_ARGS(automation.GetAddressOf()));
    if (FAILED(hr) || !automation) { CoUninitialize(); return 11; }
    ComPtr<IUIAutomation2> automation2;
    if (SUCCEEDED(automation.As(&automation2)) && automation2) {
        // Focus stealing is unrelated to provider dispatch and can block this hidden test
        // harness in HwndSetFocus when the terminal owns the foreground.
        if (FAILED(automation2->put_AutoSetFocus(FALSE))) {
            CoUninitialize();
            return 16;
        }
    }
    else { CoUninitialize(); return 17; }

    ComPtr<IUIAutomationElement> root;
    hr = automation->ElementFromHandle(hwnd, root.GetAddressOf());
    if (FAILED(hr) || !root) { CoUninitialize(); return 12; }

    ComPtr<IUIAutomationElement> button;
    hr = UiaFindByAutomationId(automation.Get(), root.Get(), L"uia.invoke", button.GetAddressOf());
    if (FAILED(hr) || !button) { CoUninitialize(); return 13; }

    ComPtr<IUIAutomationElement> probe;
    hr = UiaFindByAutomationId(automation.Get(), root.Get(), L"uia.probe", probe.GetAddressOf());
    if (FAILED(hr) || !probe) { CoUninitialize(); return 14; }

    ComPtr<IUIAutomationElement> toggleElement;
    hr = UiaFindByAutomationId(automation.Get(), root.Get(), L"uia.toggle", toggleElement.GetAddressOf());
    if (FAILED(hr) || !toggleElement) { CoUninitialize(); return 18; }

    ComPtr<IUIAutomationElement> valueElement;
    hr = UiaFindByAutomationId(automation.Get(), root.Get(), L"uia.value", valueElement.GetAddressOf());
    if (FAILED(hr) || !valueElement) { CoUninitialize(); return 19; }

    ComPtr<IUIAutomationElement> focusElement;
    hr = UiaFindByAutomationId(automation.Get(), root.Get(), L"uia.focus", focusElement.GetAddressOf());
    if (FAILED(hr) || !focusElement) { CoUninitialize(); return 31; }

    ComPtr<IUIAutomationElement> rangeElement;
    hr = UiaFindByAutomationId(automation.Get(), root.Get(), L"uia.range", rangeElement.GetAddressOf());
    if (FAILED(hr) || !rangeElement) { CoUninitialize(); return 32; }

    ComPtr<IUIAutomationInvokePattern> invoke;
    hr = button->GetCurrentPatternAs(UIA_InvokePatternId, IID_PPV_ARGS(invoke.GetAddressOf()));
    if (FAILED(hr) || !invoke) { CoUninitialize(); return 15; }
    ComPtr<IUIAutomationTogglePattern> toggle;
    hr = toggleElement->GetCurrentPatternAs(UIA_TogglePatternId, IID_PPV_ARGS(toggle.GetAddressOf()));
    if (FAILED(hr) || !toggle) { CoUninitialize(); return 22; }
    ComPtr<IUIAutomationValuePattern> value;
    hr = valueElement->GetCurrentPatternAs(UIA_ValuePatternId, IID_PPV_ARGS(value.GetAddressOf()));
    if (FAILED(hr) || !value) { CoUninitialize(); return 23; }
    ComPtr<IUIAutomationRangeValuePattern> range;
    hr = rangeElement->GetCurrentPatternAs(UIA_RangeValuePatternId, IID_PPV_ARGS(range.GetAddressOf()));
    if (FAILED(hr) || !range) { CoUninitialize(); return 25; }
    hr = focusElement->SetFocus();
    if (FAILED(hr)) { CoUninitialize(); return 26; }

    auto readOnce = [&]() -> bool {
        VARIANT v;
        VariantInit(&v);
        HRESULT readHr = probe->GetCurrentPropertyValue(UIA_NamePropertyId, &v);
        VariantClear(&v);
        if (FAILED(readHr)) return false;
        VariantInit(&v);
        readHr = button->GetCurrentPropertyValue(UIA_BoundingRectanglePropertyId, &v);
        VariantClear(&v);
        return SUCCEEDED(readHr);
    };
    auto toggleAndValue = [&](int i) -> bool {
        HRESULT toggleHr = toggle->Toggle();
        BSTR text = SysAllocString((i & 1) ? L"UIA value B" : L"UIA value A");
        if (!text) return false;
        HRESULT valueHr = value->SetValue(text);
        SysFreeString(text);
        HRESULT rangeHr = range->SetValue((i & 1) ? 75.0 : 25.0);
        return SUCCEEDED(toggleHr) && SUCCEEDED(valueHr) && SUCCEEDED(rangeHr);
    };

    if (!mta) {
        for (int i = 0; i < 30; ++i) {
            if (!readOnce()) {
                if (tolerateShutdown) break;
                CoUninitialize(); return 20;
            }
            if (!toggleAndValue(i)) {
                if (tolerateShutdown) break;
                CoUninitialize(); return 24;
            }
            PumpClientMessages();
            hr = invoke->Invoke();
            if (FAILED(hr)) {
                if (tolerateShutdown) break;
                CoUninitialize(); return 21 + (i & 3);
            }
            PumpClientMessages();
        }
        CoUninitialize();
        return 0;
    }

    std::atomic<int> failures{ 0 };
    std::thread worker([&]() {
        HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        for (int i = 0; i < 12; ++i) {
            if (!readOnce()) failures.fetch_add(1, std::memory_order_relaxed);
            if (!toggleAndValue(i)) failures.fetch_add(1, std::memory_order_relaxed);
            HRESULT inv = invoke->Invoke();
            if (FAILED(inv)) failures.fetch_add(1, std::memory_order_relaxed);
        }
        if (SUCCEEDED(co)) CoUninitialize();
    });
    for (int i = 0; i < 30; ++i) {
        if (!readOnce()) failures.fetch_add(1, std::memory_order_relaxed);
        if ((i % 3) == 0 && !toggleAndValue(i)) failures.fetch_add(1, std::memory_order_relaxed);
        if ((i % 2) == 0) {
            HRESULT inv = invoke->Invoke();
            if (FAILED(inv)) failures.fetch_add(1, std::memory_order_relaxed);
        }
    }
    worker.join();
    CoUninitialize();
    return failures.load(std::memory_order_relaxed) == 0 ? 0 : 30;
}

static DWORD RunChildAndPump(Window& w, UiaThreadReadProbe* probe, Button* button,
                             const char* mode, int timeoutMs) {
    HWND hwnd = w.GetHwnd();
    wchar_t exePath[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr, exePath, MAX_PATH)) return ERROR_FILE_NOT_FOUND;
    wchar_t hwndText[32]{};
    swprintf(hwndText, 32, L"%llu", (unsigned long long)(uintptr_t)hwnd);
    std::wstring command = L"\"";
    command += exePath;
    command += L"\" --uia-child ";
    const size_t asciiLen = std::strlen(mode);
    std::wstring wideMode(asciiLen, L'\0');
    for (size_t i = 0; i < asciiLen; ++i) wideMode[i] = (wchar_t)(unsigned char)mode[i];
    command += wideMode;
    command += L" ";
    command += hwndText;

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    std::vector<wchar_t> mutableCommand(command.begin(), command.end());
    mutableCommand.push_back(L'\0');
    if (!CreateProcessW(nullptr, mutableCommand.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        return GetLastError();
    }
    CloseHandle(pi.hThread);

    const ULONGLONG start = GetTickCount64();
    int pumpCount = 0;
    bool exited = false;
    while ((int)(GetTickCount64() - start) < timeoutMs) {
        PumpFor(4);
        ++pumpCount;
        if (button && (pumpCount % 8) == 0) {
            button->SetText((pumpCount & 8) ? L"UIA invoke A" : L"UIA invoke B");
        }
        if (probe && (pumpCount % 11) == 0) {
            probe->SetHeight((pumpCount & 11) ? 24.0f : 26.0f);
        }
        if (WaitForSingleObject(pi.hProcess, 0) == WAIT_OBJECT_0) {
            exited = true;
            break;
        }
    }
    DWORD error = ERROR_TIMEOUT;
    if (exited) {
        DWORD exitCode = 1;
        GetExitCodeProcess(pi.hProcess, &exitCode);
        error = exitCode;
    }
    else {
        TerminateProcess(pi.hProcess, ERROR_TIMEOUT);
        WaitForSingleObject(pi.hProcess, 1000);
    }
    CloseHandle(pi.hProcess);
    return error;
}

static void RunUiaProcessCase(const char* mode, bool reentrant) {
    std::printf("UIA process client: %s%s\n", mode, reentrant ? " + nested message reuse" : "");
    Window w;
    if (!w.Create(420, 260, L"ZufyUI UIA threading probe")) {
        CHECK(false);
        return;
    }
    auto root = std::make_shared<ColumnBox>();
    auto probe = std::make_shared<UiaThreadReadProbe>();
    auto button = std::make_shared<Button>(L"UIA invoke");
    auto toggle = std::make_shared<ToggleSwitch>();
    auto value = std::make_shared<TextBox>();
    auto focus = std::make_shared<UiaThreadFocusProbe>();
    auto range = std::make_shared<Slider>();
    probe->SetAutomationId(L"uia.probe");
    button->SetAutomationId(L"uia.invoke");
    toggle->SetAutomationId(L"uia.toggle");
    value->SetAutomationId(L"uia.value");
    focus->SetAutomationId(L"uia.focus");
    range->SetAutomationId(L"uia.range");
    root->AddChild(probe);
    root->AddChild(button);
    root->AddChild(toggle);
    root->AddChild(value);
    root->AddChild(focus);
    root->AddChild(range);
    w.SetRootLayout(root);

    const DWORD uiThread = GetCurrentThreadId();
    probe->expectedUiThread.store(uiThread, std::memory_order_relaxed);
    focus->expectedUiThread.store(uiThread, std::memory_order_relaxed);
    std::atomic<int> clicks{ 0 };
    std::atomic<int> offThreadClicks{ 0 };
    std::atomic<int> nestedEntries{ 0 };
    std::atomic<int> toggles{ 0 };
    std::atomic<int> values{ 0 };
    std::atomic<int> ranges{ 0 };
    std::atomic<int> offThreadActions{ 0 };
    button->Clicked.connect([&]() {
        const DWORD tid = GetCurrentThreadId();
        if (tid != uiThread) offThreadClicks.fetch_add(1, std::memory_order_relaxed);
        const int n = clicks.fetch_add(1, std::memory_order_relaxed);
        if (reentrant && n == 0) {
            nestedEntries.fetch_add(1, std::memory_order_relaxed);
            PumpFor(120);
        }
    });
    toggle->Toggled.connect([&](bool) {
        if (GetCurrentThreadId() != uiThread) offThreadActions.fetch_add(1, std::memory_order_relaxed);
        toggles.fetch_add(1, std::memory_order_relaxed);
    });
    value->TextChanged.connect([&](const std::wstring&) {
        if (GetCurrentThreadId() != uiThread) offThreadActions.fetch_add(1, std::memory_order_relaxed);
        values.fetch_add(1, std::memory_order_relaxed);
    });
    range->ValueChanged.connect([&](float) {
        if (GetCurrentThreadId() != uiThread) offThreadActions.fetch_add(1, std::memory_order_relaxed);
        ranges.fetch_add(1, std::memory_order_relaxed);
    });

    w.Show();
    w.RenderNowSync();
    const DWORD result = RunChildAndPump(w, probe.get(), button.get(), mode, 15000);
    std::printf("  result=%lu clicks=%d toggles=%d values=%d ranges=%d focus=%d offThread=%d reads=%d\n",
        (unsigned long)result, clicks.load(), toggles.load(), values.load(), ranges.load(),
        focus->focusCount.load(), offThreadClicks.load() + offThreadActions.load() +
        focus->offThreadFocus.load(), probe->readCount.load());
    CHECK(result == 0);
    CHECK(clicks.load() >= (reentrant ? 27 : 30));
    CHECK(toggles.load() >= (reentrant ? 22 : 30));
    CHECK(values.load() >= (reentrant ? 22 : 30));
    CHECK(ranges.load() > 0);
    CHECK(focus->focusCount.load() >= 1);
    CHECK(offThreadClicks.load() == 0);
    CHECK(offThreadActions.load() == 0);
    CHECK(focus->offThreadFocus.load() == 0);
    CHECK(focus->lastThread.load() == uiThread);
    CHECK(probe->readCount.load() > 0);
    CHECK(probe->lastThread.load() == uiThread);
    CHECK(probe->offThreadReads.load() == 0);
    if (reentrant) CHECK(nestedEntries.load() == 1);
    w.RenderNowSync();
}

static void TestUiaProcessStaClient() {
    RunUiaProcessCase("sta", false);
}

static void TestUiaProcessMtaClientReentrant() {
    RunUiaProcessCase("mta", true);
}

static void TestUiaWindowRequiresSta() {
    std::atomic<bool> rejected{ false };
    std::thread mtaThread([&]() {
        const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        Window w;
        rejected.store(!w.Create(320, 200, L"must reject MTA"), std::memory_order_relaxed);
        if (SUCCEEDED(co)) CoUninitialize();
    });
    mtaThread.join();
    CHECK(rejected.load(std::memory_order_relaxed));
}

static void TestUiaCloseDuringInvoke() {
    Window w;
    CHECK(w.Create(420, 260, L"ZufyUI UIA close during invoke"));
    auto root = std::make_shared<ColumnBox>();
    auto probe = std::make_shared<UiaThreadReadProbe>();
    auto button = std::make_shared<Button>(L"close during invoke");
    auto toggle = std::make_shared<ToggleSwitch>();
    auto value = std::make_shared<TextBox>();
    auto focus = std::make_shared<UiaThreadFocusProbe>();
    auto range = std::make_shared<Slider>();
    probe->SetAutomationId(L"uia.probe");
    button->SetAutomationId(L"uia.invoke");
    toggle->SetAutomationId(L"uia.toggle");
    value->SetAutomationId(L"uia.value");
    focus->SetAutomationId(L"uia.focus");
    range->SetAutomationId(L"uia.range");
    root->AddChild(probe);
    root->AddChild(button);
    root->AddChild(toggle);
    root->AddChild(value);
    root->AddChild(focus);
    root->AddChild(range);
    w.SetRootLayout(root);
    auto replacement = std::make_shared<ColumnBox>();
    std::atomic<int> clicks{ 0 };
    std::atomic<bool> closed{ false };
    button->Clicked.connect([&, replacement]() {
        const int n = clicks.fetch_add(1, std::memory_order_relaxed);
        if (n == 0 && !closed.exchange(true)) {
            w.SetRootLayout(replacement);   // detach every provider while Invoke is still on the stack
            w.Close();
        }
    });
    w.Show();
    w.RenderNowSync();
    const DWORD result = RunChildAndPump(w, nullptr, button.get(), "sta-close", 15000);
    CHECK(result == 0);
    CHECK(clicks.load(std::memory_order_relaxed) >= 1);
    CHECK(closed.load(std::memory_order_relaxed));
}

int main(int argc, char** argv) {
    if (argc == 4 && std::strcmp(argv[1], "--uia-child") == 0) {
        HWND hwnd = (HWND)(uintptr_t)_wcstoui64(
            std::wstring(argv[3], argv[3] + std::strlen(argv[3])).c_str(), nullptr, 10);
        return RunUiaClientChild(argv[2], hwnd);
    }
    static const ztest::TestSuite suites[] = {
        { "uia-process-sta", TestUiaProcessStaClient },
        { "uia-process-mta-reentrant", TestUiaProcessMtaClientReentrant },
        { "uia-process-close-during-invoke", TestUiaCloseDuringInvoke },
        { "uia-window-sta-contract", TestUiaWindowRequiresSta },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "uia-threading");
}
