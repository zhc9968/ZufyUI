#include "test_pch.h"
#include "test_harness.h"
#include "../../ZufyUIDebugger/InspectorProtocol.h"

namespace {

constexpr ULONG_PTR kTestReplyMagic = 0x5A554631;
std::wstring g_testReply;
bool g_testReplySeen = false;

LRESULT CALLBACK InspectionTestSink(HWND h, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_COPYDATA) {
        auto* cds = reinterpret_cast<COPYDATASTRUCT*>(l);
        if (cds && cds->dwData == kTestReplyMagic && cds->lpData &&
            cds->cbData >= sizeof(wchar_t) && (cds->cbData % sizeof(wchar_t)) == 0) {
            g_testReply.assign((const wchar_t*)cds->lpData, cds->cbData / sizeof(wchar_t));
            while (!g_testReply.empty() && g_testReply.back() == L'\0') g_testReply.pop_back();
            g_testReplySeen = true;
        }
        return TRUE;
    }
    return DefWindowProcW(h, message, w, l);
}

struct ChannelReply {
    bool seen = false;
    std::wstring text;
};

ChannelReply SendChannel(HWND target, HWND sink, int command, const std::wstring& arg = L"") {
    g_testReply.clear();
    g_testReplySeen = false;
    COPYDATASTRUCT cds{};
    cds.dwData = (ULONG_PTR)command;
    cds.cbData = (DWORD)((arg.size() + 1) * sizeof(wchar_t));
    cds.lpData = (PVOID)arg.c_str();
    SendMessageTimeoutW(target, WM_COPYDATA, (WPARAM)sink, (LPARAM)&cds, SMTO_ABORTIFHUNG, 1500, nullptr);
    return { g_testReplySeen, g_testReply };
}

std::wstring Value(const std::wstring& text, const std::wstring& key) {
    const std::wstring prefix = key + L"=";
    size_t pos = text.find(prefix);
    if (pos == std::wstring::npos) return L"";
    pos += prefix.size();
    size_t end = text.find(L'\n', pos);
    if (end == std::wstring::npos) end = text.size();
    while (end > pos && text[end - 1] == L'\r') --end;
    return text.substr(pos, end - pos);
}

unsigned long long UnsignedValue(const std::wstring& text, const std::wstring& key) {
    const std::wstring v = Value(text, key);
    return v.empty() ? 0ull : _wcstoui64(v.c_str(), nullptr, 10);
}

struct SinkWindow {
    HWND hwnd = nullptr;
    SinkWindow() {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = InspectionTestSink;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"ZufyUIInspectionTestSink";
        RegisterClassExW(&wc);
        hwnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0,
            nullptr, nullptr, wc.hInstance, nullptr);
    }
    ~SinkWindow() {
        if (hwnd) DestroyWindow(hwnd);
        UnregisterClassW(L"ZufyUIInspectionTestSink", GetModuleHandleW(nullptr));
    }
};

static void test_protocol_parser() {
    std::printf("Inspector protocol parser: OK/ERR/empty\n");
    using namespace ZufyUIDebuggerProtocol;
    InspectionReply ok = ParseInspectionReply(L"OK\nwindow.id=7\nframe.clockIntervalMs=16.250\n");
    CHECK(ok.transportOk && ok.ok && ok.error.empty());
    CHECK(ok.fields[L"window.id"] == L"7");
    CHECK(ok.fields[L"frame.clockIntervalMs"] == L"16.250");

    InspectionReply rejected = ParseInspectionReply(L"ERR unknown cmd\n");
    CHECK(rejected.transportOk && !rejected.ok);
    CHECK(rejected.error.find(L"unknown cmd") != std::wstring::npos);

    InspectionReply empty = ParseInspectionReply(L"");
    CHECK(empty.transportOk && !empty.ok && !empty.error.empty());

    InspectionReply malformed = ParseInspectionReply(L"ZufyUI 2.0\n");
    CHECK(malformed.transportOk && !malformed.ok && !malformed.error.empty());
}

static void test_inspection_channel_scope() {
    std::printf("Inspection channel: new commands are window-scoped; legacy stays compatible\n");
    const bool oldDebug = IsDebugEnabled();
    SetDebugEnabled(true);
    SinkWindow sink;
    CHECK(sink.hwnd != nullptr);

    Window a, b;
    CHECK(a.Create(360, 220, L"inspection target A"));
    CHECK(b.Create(360, 220, L"inspection target B"));
    auto rootA = std::make_shared<ColumnBox>();
    auto buttonA = std::make_shared<Button>(L"Alpha");
    buttonA->SetAutoSizeToText(false);
    buttonA->SetWidth(100.0f); buttonA->SetHeight(32.0f);
    rootA->AddChild(buttonA);
    a.SetRootLayout(rootA);
    auto rootB = std::make_shared<ColumnBox>();
    rootB->AddChild(std::make_shared<Label>(L"Beta"));
    b.SetRootLayout(rootB);
    a.RenderNowSync();
    b.RenderNowSync();

    ChannelReply ra = SendChannel(a.GetHwnd(), sink.hwnd, 24);
    CHECK(ra.seen);
    CHECK(ra.text.rfind(L"OK\n", 0) == 0);
    CHECK(UnsignedValue(ra.text, L"window.id") == (unsigned long long)(unsigned)a.GetId());
    CHECK(UnsignedValue(ra.text, L"window.hwnd") == (unsigned long long)(uintptr_t)a.GetHwnd());
    CHECK(ra.text.find(L"schema=zufyui-inspection/1") != std::wstring::npos);
    CHECK(ra.text.find(L"present.policy.mode=") != std::wstring::npos);

    ChannelReply rb = SendChannel(b.GetHwnd(), sink.hwnd, 24);
    CHECK(rb.seen && rb.text.rfind(L"OK\n", 0) == 0);
    CHECK(UnsignedValue(rb.text, L"window.id") == (unsigned long long)(unsigned)b.GetId());
    CHECK(UnsignedValue(rb.text, L"window.id") != UnsignedValue(ra.text, L"window.id"));

    ChannelReply all = SendChannel(a.GetHwnd(), sink.hwnd, 29);
    CHECK(all.seen && all.text.rfind(L"OK\n", 0) == 0);
    CHECK(UnsignedValue(all.text, L"window.count") >= 2);
    CHECK(all.text.find(std::to_wstring((unsigned long long)(uintptr_t)b.GetHwnd())) != std::wstring::npos);

    for (int command = 25; command <= 28; ++command) {
        ChannelReply reply = SendChannel(a.GetHwnd(), sink.hwnd, command);
        CHECK(reply.seen && reply.text.rfind(L"OK\n", 0) == 0);
        CHECK(reply.text.find(L"schema=zufyui-inspection/1") != std::wstring::npos);
    }

    // Legacy command output is intentionally not rewritten: old multi-window
    // callers still receive the aggregate frame-stat lines.
    ChannelReply legacy = SendChannel(a.GetHwnd(), sink.hwnd, 3);
    CHECK(legacy.seen);
    const size_t first = legacy.text.find(L"hwnd=");
    CHECK(first != std::wstring::npos);
    CHECK(first != std::wstring::npos && legacy.text.find(L"hwnd=", first + 5) != std::wstring::npos);

    // cmd 10 declining to hit an element is a valid empty reply, not timeout.
    ChannelReply miss = SendChannel(a.GetHwnd(), sink.hwnd, 10, L"-100000,-100000");
    CHECK(miss.seen && miss.text.empty());

    SetDebugEnabled(false);
    ChannelReply disabled = SendChannel(a.GetHwnd(), sink.hwnd, 24);
    CHECK(!disabled.seen);

    SetDebugEnabled(true);
    const UIElement* noHighlight = detail::g_debugHighlight.load(std::memory_order_relaxed);
    const auto statsBefore = a.GetPresentDamageStats();
    const unsigned long long repaintBefore = buttonA->DebugRepaintCount();
    for (int command = 24; command <= 29; ++command) (void)a.QueryInspection(command);
    const auto statsAfter = a.GetPresentDamageStats();
    CHECK(statsBefore.framesScheduled == statsAfter.framesScheduled);
    CHECK(statsBefore.framesFull == statsAfter.framesFull);
    CHECK(statsBefore.framesPartialAccepted == statsAfter.framesPartialAccepted);
    CHECK(statsBefore.dirtyRectsPredicted == statsAfter.dirtyRectsPredicted);
    CHECK(buttonA->DebugRepaintCount() == repaintBefore);
    CHECK(detail::g_debugHighlight.load(std::memory_order_relaxed) == noHighlight);
    SetDebugEnabled(oldDebug);
}

static void test_last_frame_and_domains() {
    std::printf("Inspection domains: multi-rect plan, cache, theme, overlay, focus\n");
    const bool oldDebug = IsDebugEnabled();
    SetDebugEnabled(true);
    Window w;
    CHECK(w.Create(640, 360, L"inspection last frame"));
    w.SetBackdrop(Backdrop::None);
    Window::PresentDamagePolicy policy;
    policy.mode = Window::PresentDamageMode::PartialWhenSafe;
    policy.maxDirtyRects = 4;
    policy.fullRepaintAreaRatio = 0.60f;
    w.SetPresentDamagePolicy(policy);

    auto root = std::make_shared<ColumnBox>();
    auto button = std::make_shared<Button>(L"Cached focus target");
    button->SetAutoSizeToText(false);
    button->SetWidth(180.0f); button->SetHeight(36.0f);
    button->SetUseCache(true);
    button->SetToolTip(L"inspection tooltip");
    root->AddChild(button);
    w.SetRootLayout(root);
    w.RenderNowSync();
    w.ResetPresentDamageStats();

    Connection overlay = UIZSignals::DrawOverlay.connect(
        [&w](Window* window, ID2D1RenderTarget*, OverlayDrawScope& scope) {
            if (window != &w) { scope.DeclareNoDamage(); return; }
            scope.DeclareDamage(Rect(40.0f, 140.0f, 24.0f, 24.0f));
        });

    w.FocusElement(button.get());
    w.RequestPresentDamage(Rect(20.0f, 20.0f, 8.0f, 8.0f));
    w.RequestPresentDamage(Rect(300.0f, 80.0f, 8.0f, 8.0f));
    w.RenderNowSync();

    const std::wstring frame = w.QueryInspection(25);
    std::printf("  frame trace counts: raw=%llu planned=%llu compose=%llu tracked=%llu hints=%llu focus=%llu overlay=%llu\n",
        UnsignedValue(frame, L"damage.rawPhysical.count"), UnsignedValue(frame, L"damage.plannedPhysical.count"),
        UnsignedValue(frame, L"damage.composePhysical.count"), UnsignedValue(frame, L"damage.trackedDiffDip.count"),
        UnsignedValue(frame, L"damage.hintOrPendingDip.count"), UnsignedValue(frame, L"damage.focusCurrentDip.count"),
        UnsignedValue(frame, L"damage.overlayCurrentDip.count"));
    CHECK(frame.rfind(L"OK\n", 0) == 0);
    CHECK(Value(frame, L"trace.valid") == L"1");
    CHECK(Value(frame, L"trace.outcome") == L"partialAccepted");
    CHECK(UnsignedValue(frame, L"damage.externalDip.count") == 2);
    CHECK(UnsignedValue(frame, L"damage.rawPhysical.count") >= 2);
    CHECK(UnsignedValue(frame, L"damage.plannedPhysical.count") >= 2);
    CHECK(UnsignedValue(frame, L"damage.plannedPhysical.count") <= 4);   // policy maxDirtyRects
    CHECK(UnsignedValue(frame, L"damage.composePhysical.count") == UnsignedValue(frame, L"damage.plannedPhysical.count"));
    CHECK(UnsignedValue(frame, L"paint.ops") >= 2);
    CHECK(frame.find(L"paint.op.0=") != std::wstring::npos);
    CHECK(UnsignedValue(frame, L"damage.statsBefore.dirtyRectsPredicted") == 0);
    const auto stats = w.GetPresentDamageStats();
    CHECK(stats.framesPartialAccepted >= 1);
    CHECK(stats.dirtyRectsPredicted >= 2);
    CHECK(stats.dirtyRectsSubmitted >= 2);

    const std::wstring cache = w.QueryInspection(26);
    CHECK(cache.rfind(L"OK\n", 0) == 0);
    CHECK(Value(cache, L"cache.policy.enabled") == L"1");
    CHECK(UnsignedValue(cache, L"cache.elements.eligible") >= 1);
    CHECK(UnsignedValue(cache, L"cache.elements.allocated") >= 1);
    CHECK(cache.find(L"styleCache.entries=") != std::wstring::npos);
    CHECK(cache.find(L"backdrop.mica.builds=") != std::wstring::npos);

    Theme local = Theme::Dark();
    local.name = L"InspectionLocal";
    w.SetTheme(local);
    const std::wstring theme = w.QueryInspection(27);
    CHECK(theme.rfind(L"OK\n", 0) == 0);
    CHECK(Value(theme, L"theme.effective.name") == L"InspectionLocal");
    CHECK(Value(theme, L"window.theme.usesApp") == L"0");
    CHECK(Value(theme, L"theme.tooltip.source") == L"ThemeManager::AppTheme");
    CHECK(theme.find(L"theme.effective.role.FocusRing=") != std::wstring::npos);

    const std::wstring interaction = w.QueryInspection(28);
    CHECK(interaction.rfind(L"OK\n", 0) == 0);
    CHECK(interaction.find(L"focus.element=#" + std::to_wstring(button->GetElementId()) + L":") != std::wstring::npos);
    CHECK(Value(interaction, L"focus.ringVisible") == L"0");   // programmatic focus, no keyboard ring
    CHECK(Value(interaction, L"focus.textInput") == L"0");
    CHECK(Value(interaction, L"overlay.hasDamage") == L"1");
    CHECK(UnsignedValue(interaction, L"overlay.currentDip.count") >= 1);
    CHECK(Value(interaction, L"overlay.attribution") == L"aggregate-only");
    CHECK(interaction.find(L"tooltip.themeSource=ThemeManager::AppTheme") != std::wstring::npos);

    overlay.disconnect();
    SetDebugEnabled(oldDebug);
}

} // namespace

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "debugger_protocol_parser", test_protocol_parser },
        { "debugger_inspection_channel", test_inspection_channel_scope },
        { "debugger_last_frame_domains", test_last_frame_and_domains },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "debugger_inspection");
}
