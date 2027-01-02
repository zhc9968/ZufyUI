#include "test_pch.h"
#include "test_harness.h"
#include "ZufyUIDeclarative.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

namespace zd = ZufyUI::decl;

static std::wstring Rw(const char* text) {
    return std::wstring(text, text + std::strlen(text));
}

static void WriteNarrow(const std::filesystem::path& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    out.close();
}

static bool Near(float a, float b, float tolerance = 0.01f) {
    return std::fabs(a - b) <= tolerance;
}

static bool HasDiagnostic(const zd::Runtime& runtime, const std::wstring& code) {
    for (const auto& diagnostic : runtime.Diagnostics()) {
        if (diagnostic.code == code) return true;
    }
    return false;
}

static void test_declarative_runtime_load_bind_actions() {
    Window window;
    zd::Runtime runtime(window);
    auto& model = runtime.Model();
    model.Text(L"title")->Set(L"Title");
    model.Text(L"draft")->Set(L"Hello");
    model.Flag(L"accepted")->Set(true);
    model.Flag(L"notify")->Set(true);
    model.Number(L"level")->Set(30.0f);
    model.Number(L"progress")->Set(0.25f);
    model.Number(L"amount")->Set(3.5f);
    model.Number(L"choiceIndex")->Set(1.0f);
    model.Flag(L"canSave")->Set(true);
    model.Flag(L"tipVisible")->Set(true);
    int saves = 0;
    runtime.Action(L"save", [&]() { ++saves; });

    const std::string document = R"json({
      "schema":"zufyui.ui.v1",
      "styles":{"primary":{"radius":8,"padding":6}},
      "root":{"id":"root","type":"ColumnBox","props":{"spacing":8,"margin":[4,5,6,7]},"children":[
        {"id":"title","type":"Label","bind":{"text":"title","visible":"tipVisible"}},
        {"id":"draft","type":"TextBox","props":{"placeholder":"Type here"},"bind":{"text":"draft"}},
        {"id":"agree","type":"CheckBox","props":{"label":"Agree"},"bind":{"checked":"accepted"}},
        {"id":"notify","type":"ToggleSwitch","props":{"label":"Notify"},"bind":{"checked":"notify"}},
        {"id":"level","type":"Slider","range":[-10,110],"props":{"step":1,"snap":true},"bind":{"value":"level"}},
        {"id":"progress","type":"ProgressBar","bind":{"value":"progress"}},
        {"id":"amount","type":"NumberBox","range":[0,10],"props":{"step":0.5,"decimals":2,"spinButtons":true},"bind":{"value":"amount"}},
        {"id":"choice","type":"ComboBox","items":["One","Two","Three"],"bind":{"selectedIndex":"choiceIndex"}},
        {"id":"save","type":"Button","style":"primary","props":{"text":"Save"},"bind":{"enabled":"canSave"},"command":"save"}
      ]}
    })json";

    const bool loaded = runtime.Load(Rw(document.c_str()));
    CHECK(loaded);
    CHECK(runtime.LastError().empty());
    CHECK(runtime.Revision() == 1);
    CHECK(runtime.Applied() == 1);
    CHECK(runtime.Status().nodes == 10);
    CHECK(runtime.ContentHash().size() == 64);
    CHECK(!runtime.IsDegraded());

    auto root = runtime.Native<ColumnBox>(L"root");
    auto title = runtime.Native<Label>(L"title");
    auto draft = runtime.Native<TextBox>(L"draft");
    auto agree = runtime.Native<CheckBox>(L"agree");
    auto notify = runtime.Native<ToggleSwitch>(L"notify");
    auto level = runtime.Native<Slider>(L"level");
    auto progress = runtime.Native<ProgressBar>(L"progress");
    auto amount = runtime.Native<NumberBox>(L"amount");
    auto choice = runtime.Native<ComboBox>(L"choice");
    auto save = runtime.Native<Button>(L"save");
    CHECK(root && title && draft && agree && notify && level && progress && amount && choice && save);
    CHECK(window.GetRootLayout() == root);
    CHECK(root->GetSpacing() == 8.0f);
    CHECK(root->GetMargin().left == 4.0f && root->GetMargin().bottom == 7.0f);
    CHECK(title->GetText() == L"Title");
    CHECK(title->IsVisible());
    CHECK(draft->GetText() == L"Hello");
    CHECK(agree->IsChecked());
    CHECK(agree->GetLabel() == L"Agree");
    CHECK(notify->IsOn());
    CHECK(notify->GetLabel() == L"Notify");
    CHECK(level->GetValue() == 30.0f);
    CHECK(level->IsSnapToStep());
    level->SetValue(200.0f);
    CHECK(level->GetValue() == 110.0f);
    model.Number(L"level")->Set(30.0f);
    CHECK(level->GetValue() == 30.0f);
    CHECK(Near(progress->GetValue(), 0.25f));
    CHECK(Near(static_cast<float>(amount->GetValue()), 3.5f));
    CHECK(choice->GetSelectedIndex() == 1);
    CHECK(save->GetText() == L"Save");
    CHECK(save->IsEffectivelyEnabled());
    CHECK(Near(save->GetCornerRadius(), 8.0f));

    CHECK(model.Text(L"title")->Set(L"Changed"));
    CHECK(title->GetText() == L"Changed");
    CHECK(model.Text(L"draft")->Set(L"Model text"));
    CHECK(draft->GetText() == L"Model text");
    draft->SetText(L"Typed");
    CHECK(model.Text(L"draft")->Get() == L"Typed");
    agree->SetChecked(false);
    CHECK(!model.Flag(L"accepted")->Get());
    CHECK(model.Flag(L"accepted")->Set(true));
    CHECK(agree->IsChecked());
    notify->SetOn(false);
    CHECK(!model.Flag(L"notify")->Get());
    level->SetValue(75.0f);
    CHECK(model.Number(L"level")->Get() == 75.0f);
    model.Number(L"progress")->Set(0.8f);
    CHECK(Near(progress->GetValue(), 0.8f));
    model.Number(L"progress")->Set(1.4f);
    CHECK(Near(progress->GetValue(), 1.0f));
    choice->SetSelectedIndex(2);
    CHECK(model.Number(L"choiceIndex")->Get() == 2.0f);
    model.Number(L"choiceIndex")->Set(-1.0f);
    CHECK(choice->GetSelectedIndex() == -1);
    amount->SetValue(6.5);
    CHECK(Near(model.Number(L"amount")->Get(), 6.5f));
    model.Number(L"amount")->Set(2.25f);
    CHECK(Near(static_cast<float>(amount->GetValue()), 2.25f));
    model.Flag(L"tipVisible")->Set(false);
    CHECK(!title->IsVisible());
    model.Flag(L"canSave")->Set(false);
    CHECK(!save->IsEffectivelyEnabled());

    model.Flag(L"canSave")->Set(true);
    save->AccessibilityInvoke();
    CHECK(saves == 1);
    runtime.Action(L"save")();
    CHECK(saves == 2);
    CHECK(model.Number(L"progress")->ListenerCount() == 1);

    const std::string second = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"only","type":"Label","props":{"text":"Second"}}]}})json";
    CHECK(runtime.Apply(Rw(second.c_str())));
    CHECK(runtime.Revision() == 2);
    CHECK(runtime.Find(L"draft") == nullptr);
    CHECK(runtime.Native<Label>(L"only") && runtime.Native<Label>(L"only")->GetText() == L"Second");
    CHECK(model.Number(L"progress")->ListenerCount() == 0);
}

static void test_declarative_runtime_keyed_update() {
    Window window;
    zd::Runtime runtime(window);
    runtime.Model().Text(L"draft")->Set(L"Keep");
    const std::string first = R"json({
      "schema":"zufyui.ui.v1",
      "root":{"id":"root","type":"ColumnBox","children":[
        {"id":"left","type":"RowBox","props":{"spacing":4},"children":[
          {"id":"moved","type":"Button","props":{"text":"Move","visible":false},"command":"one"}
        ]},
        {"id":"card","type":"Card","children":[
          {"id":"inner","type":"Label","props":{"text":"Inner","width":123}}
        ]},
        {"id":"box","type":"TextBox","bind":{"text":"draft"}}
      ]}
    })json";
    CHECK(runtime.Load(Rw(first.c_str())));
    auto root = runtime.Native<ColumnBox>(L"root");
    auto left = runtime.Native<RowBox>(L"left");
    auto moved = runtime.Native<Button>(L"moved");
    auto card = runtime.Native<Card>(L"card");
    auto inner = runtime.Native<Label>(L"inner");
    auto box = runtime.Native<TextBox>(L"box");
    CHECK(root && left && moved && card && inner && box);
    CHECK(!moved->IsVisible());
    CHECK(box->GetText() == L"Keep");
    CHECK(runtime.Model().Text(L"draft")->ListenerCount() == 1);
    int one = 0;
    int two = 0;
    runtime.Action(L"one", [&]() { ++one; });
    runtime.Action(L"two", [&]() { ++two; });
    CHECK(one == 0 && two == 0);

    runtime.Model().Text(L"draft")->Set(L"User input");
    const std::string second = R"json({
      "schema":"zufyui.ui.v1",
      "root":{"id":"root","type":"ColumnBox","children":[
        {"id":"left","type":"RowBox","props":{"spacing":4}},
        {"id":"card","type":"Card","props":{"padding":20},"children":[
          {"id":"moved","type":"Button","props":{"text":"Moved!","visible":true},"command":"two"}
        ]},
        {"id":"inner","type":"Label","props":{"text":"Inner2"}},
        {"id":"box","type":"TextBox","bind":{"text":"draft"}},
        {"id":"footer","type":"Label","props":{"text":"Footer"}}
      ]}
    })json";
    CHECK(runtime.Load(Rw(second.c_str())));
    CHECK(runtime.Revision() == 2);
    CHECK(runtime.Find(L"root") == root);
    CHECK(runtime.Find(L"left") == left);
    CHECK(runtime.Find(L"moved") == moved);
    CHECK(runtime.Find(L"card") == card);
    CHECK(runtime.Find(L"inner") == inner);
    CHECK(runtime.Find(L"box") == box);
    auto footer = runtime.Native<Label>(L"footer");
    CHECK(footer && footer->GetText() == L"Footer");
    CHECK(moved->GetParent() == card.get());
    CHECK(inner->GetParent() == root.get());
    CHECK(moved->IsVisible() && moved->GetText() == L"Moved!");
    CHECK(inner->GetText() == L"Inner2");
    CHECK(inner->GetWidth() == 0.0f); // removed width restored to native default
    CHECK(box->GetText() == L"User input");
    CHECK(runtime.Model().Text(L"draft")->ListenerCount() == 1);
    left->RefreshChildren();
    card->RefreshChildren();
    root->RefreshChildren();
    CHECK(left->GetChildren().empty());
    CHECK(card->GetChildren().size() == 1 && card->GetChildren()[0] == moved.get());
    CHECK(root->GetChildren().size() == 5);
    CHECK(root->GetChildren()[0] == left.get() && root->GetChildren()[1] == card.get() &&
        root->GetChildren()[2] == inner.get() && root->GetChildren()[3] == box.get() &&
        root->GetChildren()[4] == footer.get());
    moved->AccessibilityInvoke();
    CHECK(one == 0 && two == 1);
    runtime.Model().Text(L"draft")->Set(L"After reload");
    CHECK(box->GetText() == L"After reload");
}

static void test_declarative_runtime_responsive() {
    Window window;
    zd::Runtime runtime(window);
    const std::string document = R"json({
      "schema":"zufyui.ui.v1",
      "root":{"id":"root","type":"ColumnBox","children":[
        {"id":"flow","type":"Responsive","props":{"height":100,"fillWidth":true},
         "layout":{"base":{"mode":"flex","gap":0},"breakpoints":[{"maxWidth":650,"set":{"gap":10}}]},
         "children":[
           {"id":"a","type":"Label","props":{"text":"A"},"responsive":{"base":{"width":"25%","height":20,"fontSize":12},"breakpoints":[{"maxWidth":650,"set":{"fontSize":18}}]}},
           {"id":"b","type":"Label","props":{"text":"B"},"responsive":{"base":{"width":"calc((w - 100) * 0.5)","height":20}}}
         ]},
        {"id":"grid","type":"Responsive","props":{"height":100,"fillWidth":true},
         "layout":{"base":{"mode":"grid","columns":2,"columnGap":10,"rowGap":12}},
         "children":[
           {"id":"g1","type":"Label","responsive":{"base":{"height":20}}},
           {"id":"g2","type":"Label","responsive":{"base":{"height":20}}},
           {"id":"g3","type":"Label","responsive":{"base":{"height":20}}}
         ]},
        {"id":"anchors","type":"Responsive","props":{"height":100,"fillWidth":true},
         "layout":{"base":{"mode":"column"}},
         "children":[
           {"id":"anchor","type":"Label","responsive":{"base":{"width":50,"height":30,"position":"absolute","anchor":"bottomRight","x":-5,"y":-6}}},
           {"id":"badge","type":"Label","responsive":{"base":{"width":20,"height":10,"relativeTo":"anchor","side":"left"}}}
         ]}
      ]}
    })json";
    CHECK(runtime.Load(Rw(document.c_str())));
    auto root = runtime.Native<ColumnBox>(L"root");
    auto flow = runtime.Native<ColumnBox>(L"flow");
    auto grid = runtime.Native<ColumnBox>(L"grid");
    auto anchors = runtime.Native<ColumnBox>(L"anchors");
    auto a = runtime.Native<Label>(L"a");
    auto b = runtime.Native<Label>(L"b");
    auto g1 = runtime.Native<Label>(L"g1");
    auto g2 = runtime.Native<Label>(L"g2");
    auto g3 = runtime.Native<Label>(L"g3");
    auto anchor = runtime.Native<Label>(L"anchor");
    auto badge = runtime.Native<Label>(L"badge");
    CHECK(root && flow && grid && anchors && a && b && g1 && g2 && g3 && anchor && badge);

    auto layout = [&](float width) {
        root->InvalidateLayout();
        root->Measure(Size(width, 600));
        root->Arrange(Rect(0, 0, width, 600));
        root->RefreshChildren();
    };
    auto localX = [](UIElement& child) {
        return child.GetArrangedRect().x - (child.GetParent() ? child.GetParent()->GetArrangedRect().x : 0.0f);
    };
    auto localY = [](UIElement& child) {
        return child.GetArrangedRect().y - (child.GetParent() ? child.GetParent()->GetArrangedRect().y : 0.0f);
    };

    layout(800.0f);
    CHECK(flow->GetArrangedRect().width == 800.0f && flow->GetArrangedRect().height == 100.0f);
    CHECK(Near(a->GetArrangedRect().width, 200.0f));
    CHECK(Near(a->GetArrangedRect().height, 20.0f));
    CHECK(Near(b->GetArrangedRect().width, 350.0f));
    CHECK(Near(localX(*a), 0.0f));
    CHECK(Near(localX(*b), 200.0f));
    CHECK(Near(a->GetEffectiveFontSpec().size, 12.0f));
    CHECK(Near(g1->GetArrangedRect().width, 395.0f));
    CHECK(Near(localX(*g1), 0.0f) && Near(localY(*g1), 0.0f));
    CHECK(Near(localX(*g2), 405.0f));
    CHECK(Near(localX(*g3), 0.0f) && Near(localY(*g3), 32.0f));
    CHECK(Near(localX(*anchor), 745.0f) && Near(localY(*anchor), 64.0f));
    CHECK(Near(localX(*badge), 725.0f) && Near(localY(*badge), 64.0f));

    layout(400.0f);
    CHECK(flow->GetArrangedRect().width == 400.0f);
    CHECK(Near(a->GetArrangedRect().width, 100.0f));
    CHECK(Near(a->GetEffectiveFontSpec().size, 18.0f));
    CHECK(Near(b->GetArrangedRect().width, 150.0f));
    CHECK(Near(localX(*a), 0.0f));
    CHECK(Near(localX(*b), 110.0f));
    CHECK(Near(g1->GetArrangedRect().width, 195.0f));
    CHECK(Near(localX(*g2), 205.0f));
    CHECK(Near(localX(*anchor), 345.0f));
    CHECK(Near(localX(*badge), 325.0f));

    layout(800.0f);
    CHECK(Near(a->GetEffectiveFontSpec().size, 12.0f));
    CHECK(Near(b->GetArrangedRect().width, 350.0f));
}

static void test_declarative_runtime_modules_and_hot_reload() {
    const std::filesystem::path root = std::filesystem::current_path() / L"temp" /
        (L"zufyui-runtime-" + std::to_wstring(GetCurrentProcessId()));
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root, ec);
    CHECK(!ec);
    const auto main = root / L"ui.json";
    const auto extra = root / L"extra.json";
    const auto component = root / L"component.json";
    const auto tokens = root / L"tokens.json";
    WriteNarrow(extra, R"json({"id":"extra","type":"Label","props":{"text":"One"}})json");
    WriteNarrow(tokens, R"json({"accent":"#112233","pad":12})json");
    WriteNarrow(component,
        R"json({"type":"Card","props":{"padding":{"$token":"pad"}},"children":[{"id":"title","type":"Label","props":{"text":"Badge","foreground":{"$token":"accent"}}}]})json");
    WriteNarrow(main, R"json({
      "schema":"zufyui.ui.v1",
      "window":{"title":"Runtime Watch","width":640,"height":480},
      "tokens":"tokens.json",
      "root":{"id":"root","type":"ColumnBox","children":[
        {"include":"extra.json"},
        {"component":"component.json","id":"badge","args":{"accent":"#445566"}}
      ]}
    })json");

    Window window;
    CHECK(window.Create(640, 480, L"runtime-watch"));
    zd::Runtime runtime(window);
    int reloaded = 0;
    runtime.Reloaded.connect([&]() { ++reloaded; });
    CHECK(runtime.Watch(main, 25));
    CHECK(runtime.IsWatching());
    CHECK(runtime.Revision() == 1);
    CHECK(!runtime.IsDegraded());
    CHECK(runtime.ContentHash().size() == 64);
    auto extraLabel = runtime.Native<Label>(L"extra");
    auto badgeCard = runtime.Native<Card>(L"badge");
    auto badgeTitle = runtime.Native<Label>(L"badge.title");
    CHECK(extraLabel && extraLabel->GetText() == L"One");
    CHECK(badgeCard && badgeTitle && badgeTitle->GetText() == L"Badge");
    const Color accent = badgeTitle->GetTextColor();
    CHECK(Near(accent.r, 0x44 / 255.0f, 0.005f));
    CHECK(Near(accent.g, 0x55 / 255.0f, 0.005f));
    CHECK(Near(accent.b, 0x66 / 255.0f, 0.005f));
    CHECK(window.GetTitle() == L"Runtime Watch");
    const std::wstring hashBefore = runtime.ContentHash();

    WIN32_FILE_ATTRIBUTE_DATA original{};
    CHECK(GetFileAttributesExW(extra.c_str(), GetFileExInfoStandard, &original));
    WriteNarrow(extra, R"json({"id":"extra","type":"Label","props":{"text":"Two"}})json");
    {
        HANDLE handle = CreateFileW(extra.c_str(), FILE_WRITE_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL, nullptr);
        CHECK(handle != INVALID_HANDLE_VALUE);
        if (handle != INVALID_HANDLE_VALUE) {
            CHECK(SetFileTime(handle, nullptr, nullptr, &original.ftLastWriteTime));
            CloseHandle(handle);
        }
    }
    CHECK(PumpUntil([&]() { return runtime.Revision() >= 2; }, 4000));
    CHECK(reloaded == 1);
    CHECK(runtime.Native<Label>(L"extra") == extraLabel);
    CHECK(extraLabel->GetText() == L"Two");
    CHECK(runtime.ContentHash() != hashBefore);
    CHECK(runtime.LastError().empty());

    // A malformed reload must keep the last good tree and identity.
    WriteNarrow(extra, "{ broken json");
    CHECK(PumpUntil([&]() { return !runtime.LastError().empty(); }, 4000));
    CHECK(runtime.Revision() == 2);
    CHECK(runtime.Native<Label>(L"extra") == extraLabel);
    CHECK(extraLabel->GetText() == L"Two");
    CHECK(runtime.LastError().find(L"Invalid JSON") != std::wstring::npos ||
        runtime.LastError().find(L"UI changed") != std::wstring::npos);

    WriteNarrow(extra, R"json({"id":"extra","type":"Label","props":{"text":"Three"}})json");
    CHECK(PumpUntil([&]() { return runtime.Revision() >= 3; }, 6000));
    CHECK(reloaded == 2);
    CHECK(runtime.LastError().empty());
    CHECK(runtime.Native<Label>(L"extra") == extraLabel);
    CHECK(extraLabel->GetText() == L"Three");
    CHECK(runtime.ContentHash() != hashBefore);

    // Manual in-memory loading owns the document and stops a file watcher so
    // a later disk save cannot overwrite the injected tree.
    const std::uint64_t injectedRevision = runtime.Revision();
    const std::string injected = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"extra","type":"Label","props":{"text":"Injected"}}]}})json";
    CHECK(runtime.Load(Rw(injected.c_str())));
    CHECK(!runtime.IsWatching());
    CHECK(runtime.Revision() == injectedRevision + 1);
    CHECK(extraLabel->GetText() == L"Injected");
    WriteNarrow(extra, R"json({"id":"extra","type":"Label","props":{"text":"DiskAfterInject"}})json");
    PumpFor(160);
    CHECK(runtime.Revision() == injectedRevision + 1);
    CHECK(extraLabel->GetText() == L"Injected");

    // Explicitly loading another entry while watching also releases the A
    // watch instead of leaving A as the hidden reload target.
    CHECK(runtime.Watch(main, 25));
    CHECK(runtime.IsWatching());
    const std::uint64_t watchedAgain = runtime.Revision();
    const auto other = root / L"other.json";
    WriteNarrow(other, R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"other","type":"Label","props":{"text":"Entry B"}}]}})json");
    CHECK(runtime.LoadFile(other));
    CHECK(!runtime.IsWatching());
    CHECK(runtime.Revision() == watchedAgain + 1);
    auto otherLabel = runtime.Native<Label>(L"other");
    CHECK(otherLabel && otherLabel->GetText() == L"Entry B");

    std::filesystem::remove_all(root, ec);
}

static void test_declarative_runtime_diagnostics_and_errors() {
    Window window;
    zd::Runtime runtime(window);
    const std::string degraded = R"json({
      "schema":"zufyui.ui.v1",
      "window":{"title":"Degraded","titleBar":true},
      "root":{"id":"root","type":"ColumnBox","children":[
        {"id":"progress","type":"ProgressBar","props":{"value":0.5,"animationSeconds":0.2},"effects":{"shadow":1}},
        {"id":"scroll","type":"ScrollViewer","props":{"edgeBounce":10,"barMinLength":30,"barTrack":"#112233"},"children":[
          {"id":"inside","type":"Label","props":{"text":"x"}}
        ]}
      ]}
    })json";
    CHECK(runtime.Load(Rw(degraded.c_str())));
    CHECK(runtime.IsDegraded());
    CHECK(HasDiagnostic(runtime, L"D_DEGRADED_VISUAL"));
    CHECK(HasDiagnostic(runtime, L"D_DEGRADED_PROPERTY"));
    CHECK(HasDiagnostic(runtime, L"D_DEGRADED_WINDOW"));
    auto scroll = runtime.Native<ScrollViewer>(L"scroll");
    CHECK(scroll != nullptr);
    CHECK(Near(scroll->GetScrollBarStyle().minLength, 30.0f));
    const Color track = scroll->GetScrollBarStyle().track;
    CHECK(Near(track.r, 0x11 / 255.0f, 0.005f));
    CHECK(runtime.Revision() == 1);

    const std::string draw = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"art","type":"Draw","layers":[]}]}})json";
    CHECK(!runtime.Load(Rw(draw.c_str())));
    CHECK(runtime.LastError().find(L"Unsupported community visual component Draw") != std::wstring::npos);
    CHECK(runtime.Revision() == 1);
    CHECK(runtime.Find(L"progress") != nullptr);

    const std::string unknown = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","bogus":1}})json";
    CHECK(!runtime.Load(Rw(unknown.c_str())));
    CHECK(runtime.LastError().find(L"Unknown field bogus") != std::wstring::npos);
    CHECK(runtime.Find(L"progress") != nullptr);

    const std::string duplicate = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"x","type":"Label"},{"id":"x","type":"Label"}]}})json";
    CHECK(!runtime.Load(Rw(duplicate.c_str())));
    CHECK(runtime.LastError().find(L"duplicate ID") != std::wstring::npos);
    CHECK(runtime.Revision() == 1);
    CHECK(runtime.Status().attempts >= 4);
}

namespace {
class EmbeddedTestHost final : public LayoutHost {
public:
    Size MeasureOverride(const Size& available) override {
        if (!layout_) return Size(0.0f, 0.0f);
        return layout_->Measure(available);
    }

    void ArrangeOverride(const Rect& finalRect) override {
        UIElement::ArrangeOverride(finalRect);
        if (!layout_) return;
        const Size desired = layout_->GetDesiredSize();
        const float w = contentHAlign_ == LayoutAlignment::Stretch ? finalRect.width : (std::min)(finalRect.width, desired.width);
        const float h = contentVAlign_ == LayoutAlignment::Stretch ? finalRect.height : (std::min)(finalRect.height, desired.height);
        float x = finalRect.x;
        float y = finalRect.y;
        if (contentHAlign_ == LayoutAlignment::Center) x += (finalRect.width - w) * 0.5f;
        else if (contentHAlign_ == LayoutAlignment::End) x += finalRect.width - w;
        if (contentVAlign_ == LayoutAlignment::Center) y += (finalRect.height - h) * 0.5f;
        else if (contentVAlign_ == LayoutAlignment::End) y += finalRect.height - h;
        layout_->Arrange(Rect(x, y, w, h));
    }
};
}

static void test_declarative_runtime_embedded_same_window_host() {
    Window window;
    CHECK(window.Create(1000, 720, L"Embedded shell"));
    auto shell = std::make_shared<ColumnBox>();
    auto host = std::make_shared<EmbeddedTestHost>();
    host->SetFillWidth(true);
    host->SetFillHeight(true);
    host->SetWidth(900.0f);
    host->SetHeight(640.0f);
    shell->AddChild(host);
    window.SetRootLayout(shell);
    const float shellWidthBefore = window.GetClientWidthDip();

    zd::Runtime runtime(window, *host);
    CHECK(runtime.IsEmbedded());
    const std::string document = R"json({
      "schema":"zufyui.ui.v1",
      "window":{"title":"Must not rename shell","width":300,"height":200,"resizable":false},
      "root":{"id":"root","type":"ColumnBox","props":{"spacing":6},"children":[
        {"id":"title","type":"Label","props":{"text":"Inside host"}},
        {"id":"action","type":"Button","props":{"text":"Run"},"command":"run"}
      ]}
    })json";
    CHECK(runtime.Load(Rw(document.c_str())));
    auto mounted = runtime.Native<ColumnBox>(L"root");
    CHECK(mounted != nullptr);
    CHECK(runtime.Root() == mounted);
    CHECK(host->GetContent() == mounted);
    CHECK(mounted->GetParent() == host.get());
    CHECK(window.GetRootLayout() == shell); // the designer shell stays the only window root
    CHECK(window.GetTitle() == L"Embedded shell"); // embedded docs do not resize/rename host window
    CHECK(Near(window.GetClientWidthDip(), shellWidthBefore));
    CHECK(runtime.Find(L"action")->GetWindow() == &window);

    runtime.SetEmbeddedViewport(390.0f, 320.0f);
    CHECK(Near(mounted->GetWidth(), 390.0f));
    CHECK(Near(mounted->GetHeight(), 320.0f));
    CHECK(!mounted->GetFillWidth() && !mounted->GetFillHeight());
    host->Measure(Size(900.0f, 640.0f));
    host->Arrange(Rect(0.0f, 0.0f, 900.0f, 640.0f));
    mounted->RefreshChildren();
    const Rect arranged = mounted->GetArrangedRect();
    CHECK(Near(arranged.x, 255.0f));
    CHECK(Near(arranged.y, 160.0f));
    CHECK(Near(arranged.width, 390.0f));
    CHECK(Near(arranged.height, 320.0f));

    // A keyed reload stays mounted in the exact same host and composition tree.
    const std::string second = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","props":{"spacing":8},"children":[{"id":"title","type":"Label","props":{"text":"Updated"}}]}})json";
    CHECK(runtime.Apply(Rw(second.c_str())));
    CHECK(runtime.Native<ColumnBox>(L"root") == mounted);
    CHECK(host->GetContent() == mounted);
    CHECK(runtime.Native<Label>(L"title")->GetText() == L"Updated");
    CHECK(runtime.Find(L"action") == nullptr);
}

static void test_declarative_runtime_composite_children_and_hot_update() {
    Window window;
    zd::Runtime runtime(window);
    const std::string first = R"json({
      "schema":"zufyui.ui.v1",
      "root":{"id":"root","type":"ColumnBox","props":{"spacing":8,"fillWidth":true},"children":[
        {"id":"grid","type":"GridLayout","props":{"rows":2,"columns":3,"spacing":6,"width":600,"height":120},"children":[
          {"id":"g1","type":"Label","props":{"text":"A","gridRow":0,"gridColumn":0,"gridColumnSpan":2}},
          {"id":"g2","type":"Label","props":{"text":"B","gridRow":0,"gridColumn":2,"gridColumnSpan":1}}
        ]},
        {"id":"expand","type":"Expander","props":{"title":"More","subtitle":"Details","expanded":true,"fillWidth":true},"children":[
          {"id":"expandBody","type":"ColumnBox","props":{"spacing":4},"children":[
            {"id":"expandLabel","type":"Label","props":{"text":"Inside expander"}}
          ]}
        ]},
        {"id":"split","type":"SplitView","props":{"orientation":1,"splitRatio":0.35,"height":120,"fillWidth":true},"children":[
          {"id":"splitFirst","type":"ColumnBox","children":[{"id":"splitLeft","type":"Label","props":{"text":"Left"}}]},
          {"id":"splitSecond","type":"ColumnBox","children":[{"id":"splitRight","type":"Label","props":{"text":"Right"}}]}
        ]},
        {"id":"drawer","type":"Drawer","props":{"open":true,"side":1,"drawerMode":2,"panelSize":180,"modal":false,"height":150,"fillWidth":true},"children":[
          {"id":"drawerMain","type":"ColumnBox","children":[{"id":"drawerMainLabel","type":"Label","props":{"text":"Main"}}]},
          {"id":"drawerPanel","type":"ColumnBox","children":[{"id":"drawerPanelLabel","type":"Label","props":{"text":"Panel"}}]}
        ]},
        {"id":"tabs","type":"TabView","props":{"items":["Overview","Controls"],"selectedIndex":1,"height":160,"fillWidth":true},"children":[
          {"id":"tabOverview","type":"ColumnBox","props":{"tabTitle":"Overview"},"children":[{"id":"tabOverviewLabel","type":"Label","props":{"text":"Overview body"}}]},
          {"id":"tabControls","type":"ColumnBox","props":{"tabTitle":"Controls","tabClosable":true},"children":[{"id":"tabControlButton","type":"Button","props":{"text":"Action"}}]}
        ]},
        {"id":"nav","type":"NavigationView","props":{"items":["Home","Tools"],"selectedIndex":1,"height":160,"fillWidth":true},"children":[
          {"id":"navHome","type":"ColumnBox","children":[{"id":"navHomeLabel","type":"Label","props":{"text":"Welcome"}}]},
          {"id":"navTools","type":"ColumnBox","children":[{"id":"navToolsLabel","type":"Label","props":{"text":"Toolbox"}}]}
        ]}
      ]}
    })json";
    CHECK(runtime.Load(Rw(first.c_str())));
    CHECK(runtime.LastError().empty());
    auto root = runtime.Native<ColumnBox>(L"root");
    auto grid = runtime.Native<GridLayout>(L"grid");
    auto g1 = runtime.Native<Label>(L"g1");
    auto g2 = runtime.Native<Label>(L"g2");
    auto expander = runtime.Native<Expander>(L"expand");
    auto expandBody = runtime.Native<ColumnBox>(L"expandBody");
    auto expandLabel = runtime.Native<Label>(L"expandLabel");
    auto split = runtime.Native<SplitView>(L"split");
    auto splitFirst = runtime.Native<ColumnBox>(L"splitFirst");
    auto splitSecond = runtime.Native<ColumnBox>(L"splitSecond");
    auto drawer = runtime.Native<Drawer>(L"drawer");
    auto drawerMain = runtime.Native<ColumnBox>(L"drawerMain");
    auto drawerPanel = runtime.Native<ColumnBox>(L"drawerPanel");
    auto tabs = runtime.Native<TabView>(L"tabs");
    auto tabOverview = runtime.Native<ColumnBox>(L"tabOverview");
    auto tabControls = runtime.Native<ColumnBox>(L"tabControls");
    auto tabControlButton = runtime.Native<Button>(L"tabControlButton");
    auto nav = runtime.Native<NavigationView>(L"nav");
    auto navHome = runtime.Native<ColumnBox>(L"navHome");
    auto navTools = runtime.Native<ColumnBox>(L"navTools");
    CHECK(root && grid && g1 && g2 && expander && expandBody && expandLabel && split &&
        splitFirst && splitSecond && drawer && drawerMain && drawerPanel && tabs &&
        tabOverview && tabControls && tabControlButton && nav && navHome && navTools);
    if (!root || !grid || !g1 || !g2 || !expander || !expandBody || !split || !drawer ||
        !tabs || !nav) return;

    CHECK(g1->GetParent() == grid.get() && g2->GetParent() == grid.get());
    CHECK(grid->GetRowCount() == 2 && grid->GetColumnCount() == 3);
    CHECK(expander->GetContent() == expandBody && expandBody->GetParent() == expander.get());
    CHECK(expandBody->GetChildren().size() == 1 && expandLabel->GetParent() == expandBody.get());
    CHECK(split->GetFirst() == splitFirst && split->GetSecond() == splitSecond);
    CHECK(splitFirst->GetParent() == split.get() && splitSecond->GetParent() == split.get());
    CHECK(drawer->GetContent() == drawerMain && drawer->GetPanel() == drawerPanel);
    CHECK(drawerMain->GetParent() == drawer.get() && drawerPanel->GetParent() != nullptr);
    CHECK(tabs->GetTabCount() == 2);
    CHECK(tabs->GetTabTitle(0) == L"Overview" && tabs->GetTabTitle(1) == L"Controls");
    CHECK(tabs->GetSelectedIndex() == 1);
    CHECK(tabOverview && tabControls);
    CHECK(tabControlButton->GetParent() == tabControls.get());
    CHECK(tabOverview->GetParent() != nullptr && tabControls->GetParent() != nullptr);
    CHECK(nav->PageCount() == 2 && nav->Selected() == 1);
    CHECK(navHome->GetParent() != nullptr && navTools->GetParent() != nullptr);

    root->InvalidateLayout();
    root->Measure(Size(900.0f, 1200.0f));
    root->Arrange(Rect(0.0f, 0.0f, 900.0f, 1200.0f));
    root->RefreshChildren();
    CHECK(g1->GetArrangedRect().width > g2->GetArrangedRect().width);
    CHECK(g2->GetArrangedRect().x > g1->GetArrangedRect().x);

    // Placement/items edits preserve keyed child controls while rebuilding
    // only the affected container edges.
    const std::string second = R"json({
      "schema":"zufyui.ui.v1",
      "root":{"id":"root","type":"ColumnBox","props":{"spacing":8,"fillWidth":true},"children":[
        {"id":"grid","type":"GridLayout","props":{"rows":2,"columns":3,"spacing":6,"width":600,"height":120},"children":[
          {"id":"g1","type":"Label","props":{"text":"A2","gridRow":1,"gridColumn":0}},
          {"id":"g2","type":"Label","props":{"text":"B2","gridRow":1,"gridColumn":2}}
        ]},
        {"id":"expand","type":"Expander","props":{"title":"More","subtitle":"Details","expanded":false,"fillWidth":true},"children":[
          {"id":"expandBody","type":"ColumnBox","props":{"spacing":4},"children":[
            {"id":"expandLabel","type":"Label","props":{"text":"Inside expander 2"}}
          ]}
        ]},
        {"id":"split","type":"SplitView","props":{"orientation":1,"splitRatio":0.5,"height":120,"fillWidth":true},"children":[
          {"id":"splitFirst","type":"ColumnBox","children":[{"id":"splitLeft","type":"Label","props":{"text":"Left"}}]},
          {"id":"splitSecond","type":"ColumnBox","children":[{"id":"splitRight","type":"Label","props":{"text":"Right"}}]}
        ]},
        {"id":"drawer","type":"Drawer","props":{"open":true,"side":1,"drawerMode":2,"panelSize":180,"modal":false,"height":150,"fillWidth":true},"children":[
          {"id":"drawerMain","type":"ColumnBox","children":[{"id":"drawerMainLabel","type":"Label","props":{"text":"Main"}}]},
          {"id":"drawerPanel","type":"ColumnBox","children":[{"id":"drawerPanelLabel","type":"Label","props":{"text":"Panel"}}]}
        ]},
        {"id":"tabs","type":"TabView","props":{"items":["Uno","Dos"],"selectedIndex":0,"height":160,"fillWidth":true},"children":[
          {"id":"tabOverview","type":"ColumnBox","props":{"tabTitle":"Uno"},"children":[{"id":"tabOverviewLabel","type":"Label","props":{"text":"Overview body"}}]},
          {"id":"tabControls","type":"ColumnBox","props":{"tabTitle":"Dos","tabClosable":false},"children":[{"id":"tabControlButton","type":"Button","props":{"text":"Action"}}]}
        ]},
        {"id":"nav","type":"NavigationView","props":{"items":["Start","Tools"],"selectedIndex":1,"height":160,"fillWidth":true},"children":[
          {"id":"navHome","type":"ColumnBox","children":[{"id":"navHomeLabel","type":"Label","props":{"text":"Welcome"}}]},
          {"id":"navTools","type":"ColumnBox","children":[{"id":"navToolsLabel","type":"Label","props":{"text":"Toolbox"}}]}
        ]}
      ]}
    })json";
    CHECK(runtime.Apply(Rw(second.c_str())));
    CHECK(runtime.LastError().empty());
    CHECK(runtime.Native<GridLayout>(L"grid") == grid);
    CHECK(runtime.Native<Label>(L"g1") == g1 && runtime.Native<Label>(L"g2") == g2);
    CHECK(g1->GetText() == L"A2" && g2->GetText() == L"B2");
    CHECK(g1->GetParent() == grid.get() && g2->GetParent() == grid.get());
    CHECK(grid->GetChildren().size() == 2);
    CHECK(runtime.Native<Expander>(L"expand") == expander && !expander->IsExpanded());
    CHECK(runtime.Native<ColumnBox>(L"expandBody") == expandBody);
    CHECK(expandBody->GetParent() == expander.get() && runtime.Native<Label>(L"expandLabel") == expandLabel);
    CHECK(runtime.Native<SplitView>(L"split") == split && split->GetFirst() == splitFirst && split->GetSecond() == splitSecond);
    CHECK(runtime.Native<Drawer>(L"drawer") == drawer && drawer->GetContent() == drawerMain && drawer->GetPanel() == drawerPanel);
    CHECK(drawerMain->GetParent() == drawer.get() && drawerPanel->GetParent() != nullptr);
    CHECK(runtime.Native<TabView>(L"tabs") == tabs);
    CHECK(tabs->GetTabCount() == 2 && tabs->GetTabTitle(0) == L"Uno" && tabs->GetTabTitle(1) == L"Dos");
    CHECK(tabs->GetSelectedIndex() == 0);
    CHECK(runtime.Native<ColumnBox>(L"tabOverview") == tabOverview && tabOverview->GetParent() != nullptr);
    CHECK(runtime.Native<ColumnBox>(L"tabControls") == tabControls && tabControls->GetParent() != nullptr);
    CHECK(runtime.Native<Button>(L"tabControlButton") == tabControlButton && tabControlButton->GetParent() == tabControls.get());
    CHECK(runtime.Native<NavigationView>(L"nav") == nav && nav->PageCount() == 2 && nav->Selected() == 1);
    CHECK(runtime.Native<ColumnBox>(L"navHome") == navHome && navHome->GetParent() != nullptr);
    CHECK(runtime.Native<ColumnBox>(L"navTools") == navTools && navTools->GetParent() != nullptr);

    const std::string tooMany = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"s","type":"SplitView","children":[{"id":"a","type":"Label"},{"id":"b","type":"Label"},{"id":"c","type":"Label"}]}]}})json";
    CHECK(!runtime.Apply(Rw(tooMany.c_str())));
    CHECK(!runtime.LastError().empty());
    CHECK(runtime.Native<TabView>(L"tabs") == tabs);
}

static void test_declarative_runtime_extended_bindings_events_resources() {
    Window window;
    CHECK(window.Create(960, 720, L"runtime-bind-events"));
    zd::Runtime runtime(window);
    auto& model = runtime.Model();
    model.Text(L"draft")->Set(L"initial");
    model.Text(L"queryText")->Set(L"hot");
    model.Text(L"tip")->Set(L"tip");
    model.Text(L"prompt")->Set(L"prompt");
    model.Flag(L"accepted")->Set(false);
    model.Flag(L"detailsOpen")->Set(true);
    model.Flag(L"drawerOpen")->Set(true);
    model.Number(L"level")->Set(10.0f);
    model.Number(L"rangeLow")->Set(20.0f);
    model.Number(L"rangeHigh")->Set(80.0f);
    model.Number(L"selected")->Set(2.0f);
    model.Number(L"tabIndex")->Set(1.0f);

    std::map<std::wstring, int> fired;
    for (const wchar_t* name : { L"click", L"onText", L"onToggle", L"onLevel", L"onRange",
            L"onSelect", L"onTab", L"onExpand", L"onDrawer", L"onSearch", L"onClear",
            L"onDropSelected", L"onDropOpened", L"onCardClick" }) {
        const std::wstring command = name;
        runtime.Action(command, [&fired, command]() { ++fired[command]; });
    }

    const std::string document = R"json({
      "schema":"zufyui.ui.v1",
      "window":{"title":"Bind Events","width":900,"height":680,"theme":"dark","backdrop":"mica"},
      "root":{"id":"root","type":"ColumnBox","props":{"spacing":8,"fillWidth":true},"children":[
        {"id":"box","type":"TextBox","bind":{"text":"draft","placeholder":"prompt","tooltip":"tip"},"events":{"textChanged":"onText"}},
        {"id":"edit","type":"TextEdit","props":{"height":90,"fillWidth":true},"bind":{"text":"draft"}},
        {"id":"accept","type":"CheckBox","bind":{"checked":"accepted","label":"draft"},"events":{"toggled":"onToggle"}},
        {"id":"level","type":"Slider","range":[0,100],"bind":{"value":"level"},"events":{"valueChanged":"onLevel"}},
        {"id":"range","type":"RangeSlider","range":[0,100],"bind":{"low":"rangeLow","high":"rangeHigh"},"events":{"rangeChanged":"onRange"}},
        {"id":"list","type":"ListView","items":["Group","Home","Data","Charts"],"props":{"height":130,"fillWidth":true,"buttonMode":true,"buttonSpacing":3,"itemIcons":[0,1,2,3],"itemDisabled":[1,0,0,0],"itemHeights":[27,34,34,34],"itemValues":[-1,0,1,2]},"bind":{"selectedIndex":"selected"},"events":{"selectionChanged":"onSelect"}},
        {"id":"pages","type":"PageHost","props":{"height":110,"fillWidth":true},"bind":{"selectedIndex":"selected"},"children":[
          {"id":"p0","type":"Page","children":[{"id":"p0c","type":"ColumnBox","children":[{"id":"p0l","type":"Label","props":{"text":"Home page"}}]}]},
          {"id":"p1","type":"Page","children":[{"id":"p1c","type":"ColumnBox","children":[{"id":"p1l","type":"Label","props":{"text":"Data page"}}]}]},
          {"id":"p2","type":"Page","children":[{"id":"p2c","type":"ColumnBox","children":[{"id":"p2l","type":"Label","props":{"text":"Charts page"}}]}]}
        ]},
        {"id":"tabs","type":"TabView","props":{"items":["One","Two","Three"],"height":100,"fillWidth":true},"bind":{"selectedIndex":"tabIndex"},"events":{"selectionChanged":"onTab"},"children":[
          {"id":"t0","type":"ColumnBox","children":[{"id":"t0l","type":"Label","props":{"text":"First tab"}}]},
          {"id":"t1","type":"ColumnBox","children":[{"id":"t1l","type":"Label","props":{"text":"Second tab"}}]},
          {"id":"t2","type":"ColumnBox","children":[{"id":"t2l","type":"Label","props":{"text":"Third tab"}}]}
        ]},
        {"id":"exp","type":"Expander","props":{"title":"Details","fillWidth":true},"bind":{"expanded":"detailsOpen"},"events":{"expandedChanged":"onExpand"},"children":[
          {"id":"expBody","type":"ColumnBox","children":[{"id":"expLabel","type":"Label","props":{"text":"Expandable body"}}]}
        ]},
        {"id":"drawer","type":"Drawer","props":{"side":1,"drawerMode":1,"panelSize":160,"modal":false,"height":100,"fillWidth":true},"bind":{"open":"drawerOpen"},"events":{"openChanged":"onDrawer"},"children":[
          {"id":"drawerBody","type":"ColumnBox","children":[{"id":"drawerLabel","type":"Label","props":{"text":"Drawer body"}}]},
          {"id":"drawerPanel","type":"ColumnBox","children":[{"id":"drawerPanelLabel","type":"Label","props":{"text":"Drawer panel"}}]}
        ]},
        {"id":"search","type":"SearchBox","props":{"width":320,"height":38},"bind":{"query":"queryText","placeholder":"prompt"},"events":{"search":"onSearch","cleared":"onClear"}},
        {"id":"save","type":"Button","props":{"text":"Save"},"events":{"click":"click"}},
        {"id":"drop","type":"Button","props":{"text":"Drop","dropItems":["Alpha","Beta"],"dropWriteBack":true,"dropOpenOnClick":false,"dropSelectedIndex":0},"events":{"dropSelected":"onDropSelected","dropMenuOpened":"onDropOpened"}},
        {"id":"clickCard","type":"Card","props":{"clickEnabled":true,"padding":12},"events":{"clicked":"onCardClick"},"children":[{"id":"clickCardLabel","type":"Label","props":{"text":"Clickable card"}}]},
        {"id":"image","type":"Label","props":{"text":"","src":"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAusB9Y9ZQmcAAAAASUVORK5CYII=","imageFit":true,"width":32,"height":32}}
      ]}
    })json";
    CHECK(runtime.Load(Rw(document.c_str())));
    if (!runtime.LastError().empty()) std::printf("events/resources error: %ls\n", runtime.LastError().c_str());
    CHECK(runtime.LastError().empty());
    CHECK(window.GetBackdrop() == Backdrop::Mica);
    auto box = runtime.Native<TextBox>(L"box");
    auto edit = runtime.Native<TextEdit>(L"edit");
    auto accept = runtime.Native<CheckBox>(L"accept");
    auto level = runtime.Native<Slider>(L"level");
    auto range = runtime.Native<RangeSlider>(L"range");
    auto list = runtime.Native<ListView>(L"list");
    auto pages = runtime.Native<PageHost>(L"pages");
    auto tabs = runtime.Native<TabView>(L"tabs");
    auto expander = runtime.Native<Expander>(L"exp");
    auto drawer = runtime.Native<Drawer>(L"drawer");
    auto search = runtime.Native<SearchBox>(L"search");
    auto save = runtime.Native<Button>(L"save");
    auto drop = runtime.Native<Button>(L"drop");
    auto clickCard = runtime.Native<Card>(L"clickCard");
    auto image = runtime.Native<Label>(L"image");
    CHECK(box && edit && accept && level && range && list && pages && tabs && expander && drawer && search && save && drop && clickCard && image);
    if (!box || !edit || !accept || !level || !range || !list || !pages || !tabs || !expander || !drawer || !search || !save || !image) return;
    CHECK(box->GetText() == L"initial" && edit->GetText() == L"initial");
    CHECK(accept->GetLabel() == L"initial" && !accept->IsChecked());
    CHECK(Near(level->GetValue(), 10.0f));
    CHECK(Near(range->GetLowValue(), 20.0f) && Near(range->GetHighValue(), 80.0f));
    CHECK(list->GetSelectedIndex() == 3 && pages->GetCurrentIndex() == 2);
    CHECK(tabs->GetSelectedIndex() == 1);
    CHECK(expander->IsExpanded() && drawer->IsOpen());
    CHECK(search->GetQuery() == L"hot" && box->GetToolTip() == L"tip");
    CHECK(image->GetImage() != nullptr && image->GetImage()->Width() == 1 && image->GetImage()->Height() == 1);

    model.Text(L"draft")->Set(L"from model");
    CHECK(box->GetText() == L"from model" && edit->GetText() == L"from model" && accept->GetLabel() == L"from model");
    box->SetText(L"typed");
    CHECK(model.Text(L"draft")->Get() == L"typed" && edit->GetText() == L"typed");
    CHECK(fired[L"onText"] == 2); // model initial update plus the user-side box edit both raise TextChanged
    edit->SetText(L"multiline");
    CHECK(model.Text(L"draft")->Get() == L"multiline" && box->GetText() == L"multiline");
    CHECK(fired[L"onText"] == 3); // only box has the event command; edit-driven model sync still updates box

    save->AccessibilityInvoke();
    CHECK(fired[L"click"] == 1);
    CHECK(drop->GetDropMenu() != nullptr && drop->GetDropMenu()->items.size() == 2);
    CHECK(drop->GetDropSelectedIndex() == 0 && drop->GetText() == L"Alpha");
    drop->GetDropMenu()->items[1]->Clicked.Fire();
    CHECK(drop->GetDropSelectedIndex() == 1 && drop->GetText() == L"Beta" && fired[L"onDropSelected"] == 1);
    clickCard->Clicked.Fire();
    CHECK(fired[L"onCardClick"] == 1);
    accept->SetChecked(true);
    CHECK(model.Flag(L"accepted")->Get() && fired[L"onToggle"] == 1);
    level->SetValue(73.0f);
    CHECK(Near(model.Number(L"level")->Get(), 73.0f) && fired[L"onLevel"] == 1);
    range->SetValue(25.0f, 70.0f);
    CHECK(Near(model.Number(L"rangeLow")->Get(), 25.0f) && Near(model.Number(L"rangeHigh")->Get(), 70.0f));
    CHECK(fired[L"onRange"] == 1);
    list->SetSelectedIndex(1);
    CHECK(Near(model.Number(L"selected")->Get(), 0.0f) && fired[L"onSelect"] == 1);
    // User/page-index driven navigation must use PageHost's real transition,
    // not SetCurrentIndexInstant: currentIndex commits after frames advance.
    CHECK(pages->GetCurrentIndex() == 2 && pages->HasActiveAnimation());
    pages->UpdateAnimation(1.0f);
    CHECK(pages->GetCurrentIndex() == 0 && !pages->HasActiveAnimation());
    tabs->SetSelectedIndex(2);
    CHECK(Near(model.Number(L"tabIndex")->Get(), 2.0f) && fired[L"onTab"] == 1);
    expander->SetExpanded(false);
    CHECK(!model.Flag(L"detailsOpen")->Get() && fired[L"onExpand"] == 1);
    drawer->SetOpen(false, false);
    CHECK(!model.Flag(L"drawerOpen")->Get() && fired[L"onDrawer"] == 1);
    search->SetQuery(L"runtime");
    search->Submit();
    CHECK(model.Text(L"queryText")->Get() == L"runtime" && fired[L"onSearch"] == 1);
    search->Clear();
    CHECK(model.Text(L"queryText")->Get().empty() && fired[L"onClear"] == 1);
    CHECK(box->IsEffectivelyEnabled());

    const std::string denied = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"badImage","type":"Label","props":{"src":"../outside.png"}}]}})json";
    CHECK(!runtime.Apply(Rw(denied.c_str())));
    CHECK(runtime.LastError().find(L"Invalid image src") != std::wstring::npos ||
        runtime.LastError().find(L"LoadFile") != std::wstring::npos);
    CHECK(runtime.Native<Button>(L"save") == save);

    const std::string badEvent = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"x","type":"Label","events":{"clicked":"bad"}}]}})json";
    CHECK(!runtime.Apply(Rw(badEvent.c_str())));
    CHECK(runtime.LastError().find(L"Unsupported event") != std::wstring::npos);
}

static void test_declarative_runtime_patch_and_binding_invariants() {
    // Observable: a listener removed by an earlier listener during the same
    // notification must not run from the already captured snapshot.
    {
        zd::Observable<int> cell(1);
        int first = 0;
        int second = 0;
        int third = 0;
        std::function<void()> releaseSecond;
        std::function<void()> releaseSelf;
        releaseSelf = cell.Subscribe([&](const int&) {
            ++first;
            if (releaseSecond) releaseSecond();
            if (releaseSelf) releaseSelf();
        });
        releaseSecond = cell.Subscribe([&](const int&) { ++second; });
        // Registered after releaseSecond, so it stays active and proves the
        // notification continues with remaining live listeners.
        auto releaseThird = cell.Subscribe([&](const int&) { ++third; });
        CHECK(cell.Set(2));
        CHECK(first == 1 && second == 0 && third == 1);
        CHECK(cell.ListenerCount() == 1);
        CHECK(cell.Set(3));
        CHECK(first == 1 && second == 0 && third == 2);
        releaseThird();
        CHECK(cell.ListenerCount() == 0);
    }

    // RangeSlider: low/high cells initialize as one atomic interval. The old
    // per-property observers applied high first and native swapping turned
    // [10, 80] into [10, 75].
    {
        Window window;
        zd::Runtime runtime(window);
        auto& model = runtime.Model();
        model.Number(L"low")->Set(10.0f);
        model.Number(L"high")->Set(80.0f);
        const std::string doc = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"range","type":"RangeSlider","range":[0,100],"bind":{"low":"low","high":"high"}}]}})json";
        CHECK(runtime.Load(Rw(doc.c_str())));
        auto range = runtime.Native<RangeSlider>(L"range");
        CHECK(range != nullptr);
        if (range) {
            CHECK(Near(range->GetLowValue(), 10.0f) && Near(range->GetHighValue(), 80.0f));
            model.Number(L"low")->Set(5.0f);
            CHECK(Near(range->GetLowValue(), 5.0f) && Near(range->GetHighValue(), 80.0f));
            model.Number(L"high")->Set(95.0f);
            CHECK(Near(range->GetLowValue(), 5.0f) && Near(range->GetHighValue(), 95.0f));
            range->SetValue(20.0f, 60.0f, true);
            CHECK(Near(model.Number(L"low")->Get(), 20.0f) && Near(model.Number(L"high")->Get(), 60.0f));
        }
    }

    // Selection-only edits on composite controls must not replace real child
    // pages with generated placeholders, and placeholder-backed items must
    // only rebuild when their list really changes.
    {
        Window window;
        zd::Runtime runtime(window);
        const auto document = [](int selected) {
            std::string doc = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
              {"id":"tabs","type":"TabView","props":{"items":["A","B"],"selectedIndex":__SEL__},"children":[
              {"id":"pageA","type":"ColumnBox","props":{"tabTitle":"A"},"children":[{"id":"labelA","type":"Label","props":{"text":"Real A"}}]},
              {"id":"pageB","type":"ColumnBox","props":{"tabTitle":"B"},"children":[{"id":"labelB","type":"Label","props":{"text":"Real B"}}]}]},
              {"id":"nav","type":"NavigationView","props":{"items":["Home","Tools"],"selectedIndex":__SEL__},"children":[
              {"id":"navHome","type":"ColumnBox","children":[{"id":"navHomeLabel","type":"Label","props":{"text":"Welcome home"}}]},
              {"id":"navTools","type":"ColumnBox","children":[{"id":"navToolsLabel","type":"Label","props":{"text":"Toolbox body"}}]}]},
              {"id":"simple","type":"TabView","props":{"items":["One","Two"],"selectedIndex":__SEL__,"height":120}}]}})json";
            const std::string replacement = std::to_string(selected);
            for (auto at = doc.find("__SEL__"); at != std::string::npos; at = doc.find("__SEL__", at + replacement.size()))
                doc.replace(at, 7, replacement);
            return doc;
        };
        CHECK(runtime.Load(Rw(document(0).c_str())));
        auto tabs = runtime.Native<TabView>(L"tabs");
        auto pageA = runtime.Native<ColumnBox>(L"pageA");
        auto pageB = runtime.Native<ColumnBox>(L"pageB");
        auto labelA = runtime.Native<Label>(L"labelA");
        auto labelB = runtime.Native<Label>(L"labelB");
        auto nav = runtime.Native<NavigationView>(L"nav");
        auto navHome = runtime.Native<ColumnBox>(L"navHome");
        auto navTools = runtime.Native<ColumnBox>(L"navTools");
        auto navToolsLabel = runtime.Native<Label>(L"navToolsLabel");
        auto simple = runtime.Native<TabView>(L"simple");
        CHECK(tabs && pageA && pageB && labelA && labelB && nav && navHome && navTools && navToolsLabel && simple);
        if (!tabs || !pageA || !pageB || !labelA || !labelB || !nav || !navHome || !navTools || !navToolsLabel || !simple) return;
        CHECK(tabs->GetTabCount() == 2);
        CHECK(pageA->GetParent() != nullptr && pageB->GetParent() != nullptr);
        CHECK(pageA->GetParent() != tabs.get() && pageB->GetParent() != tabs.get());
        CHECK(nav->PageCount() == 2);
        CHECK(navHome->GetParent() != nullptr && navTools->GetParent() != nullptr);
        CHECK(navHome->GetParent() != nav.get() && navTools->GetParent() != nav.get());
        CHECK(simple->GetTabCount() == 2 && simple->GetSelectedIndex() == 0);

        CHECK(runtime.Apply(Rw(document(1).c_str())));
        CHECK(runtime.LastError().empty());
        CHECK(runtime.Native<TabView>(L"tabs") == tabs && runtime.Native<NavigationView>(L"nav") == nav);
        CHECK(tabs->GetTabCount() == 2 && tabs->GetSelectedIndex() == 1);
        CHECK(pageA->GetParent() != nullptr && pageB->GetParent() != nullptr);
        CHECK(pageA->GetParent() != nullptr && pageB->GetParent() != nullptr);
        CHECK(labelA->GetText() == L"Real A" && labelB->GetText() == L"Real B");
        CHECK(labelA->GetParent() == pageA.get() && labelB->GetParent() == pageB.get());
        CHECK(nav->PageCount() == 2 && nav->Selected() == 1);
        CHECK(navHome->GetParent() != nullptr && navTools->GetParent() != nullptr);
        CHECK(navToolsLabel->GetParent() == navTools.get());
        CHECK(simple->GetTabCount() == 2 && simple->GetSelectedIndex() == 1);
    }

    // GridLayout auto-flow depends on column count. Changing only columns must
    // reattach cells even though child order and child props are unchanged.
    {
        Window window;
        zd::Runtime runtime(window);
        const auto document = [](int columns) {
            std::string doc = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"grid","type":"GridLayout","props":{"rows":2,"columns":__COLUMNS__,"spacing":0,"width":300,"height":200},"children":[
                {"id":"c1","type":"Label","props":{"text":"One"}},{"id":"c2","type":"Label","props":{"text":"Two"}},{"id":"c3","type":"Label","props":{"text":"Three"}}]}]}})json";
            doc.replace(doc.find("__COLUMNS__"), 11, std::to_string(columns));
            return doc;
        };
        const bool gridLoaded = runtime.Load(Rw(document(2).c_str()));
        if (!gridLoaded) std::printf("grid load error: %ls\n", runtime.LastError().c_str());
        CHECK(gridLoaded);
        auto root = runtime.Native<ColumnBox>(L"root");
        auto grid = runtime.Native<GridLayout>(L"grid");
        auto c1 = runtime.Native<Label>(L"c1");
        auto c2 = runtime.Native<Label>(L"c2");
        auto c3 = runtime.Native<Label>(L"c3");
        CHECK(root && grid && c1 && c2 && c3 && c3->GetParent() == grid.get());
        if (!root || !grid || !c1 || !c2 || !c3) return;
        auto arrangeRoot = [&]() {
            root->InvalidateLayout();
            root->Measure(Size(500.0f, 400.0f));
            root->Arrange(Rect(0.0f, 0.0f, 500.0f, 400.0f));
            root->RefreshChildren();
            grid->RefreshChildren();
        };
        arrangeRoot();
        CHECK(c3->GetArrangedRect().y > c1->GetArrangedRect().y);
        CHECK(runtime.Apply(Rw(document(3).c_str())));
        CHECK(runtime.LastError().empty());
        CHECK(runtime.Native<GridLayout>(L"grid") == grid && runtime.Native<Label>(L"c3") == c3);
        CHECK(grid->GetColumnCount() == 3 && c3->GetParent() == grid.get());
        arrangeRoot();
        CHECK(Near(c3->GetArrangedRect().y, c1->GetArrangedRect().y, 0.5f));
        CHECK(c3->GetArrangedRect().x > c2->GetArrangedRect().x);
    }

    // A semantic failure discovered while hydrating a later property must be
    // rejected before the live tree is patched or its bindings disconnected.
    {
        Window window;
        zd::Runtime runtime(window);
        runtime.Model().Text(L"caption")->Set(L"Before");
        const std::string good = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"caption","type":"Label","props":{"tooltip":"old tip"},"bind":{"text":"caption"}},
          {"id":"pie","type":"PieChart","props":{"labels":["A","B"],"values":[30,70]}}
        ]}})json";
        CHECK(runtime.Load(Rw(good.c_str())));
        auto caption = runtime.Native<Label>(L"caption");
        auto pie = runtime.Native<PieChart>(L"pie");
        CHECK(caption && caption->GetText() == L"Before" && caption->GetToolTip() == L"old tip");
        CHECK(pie && pie->SliceCount() == 2);
        if (!caption || !pie) return;
        const std::string bad = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"caption","type":"Label","props":{"tooltip":"new tip"},"bind":{"text":"caption"}},
          {"id":"pie","type":"PieChart","props":{"labels":["A","B","C"],"values":[30,70]}}
        ]}})json";
        CHECK(!runtime.Apply(Rw(bad.c_str())));
        CHECK(runtime.LastError().find(L"PieChart labels and values") != std::wstring::npos);
        CHECK(runtime.Revision() == 1);
        CHECK(runtime.Native<Label>(L"caption") == caption && runtime.Native<PieChart>(L"pie") == pie);
        CHECK(caption->GetToolTip() == L"old tip");
        CHECK(pie->SliceCount() == 2);
        CHECK(runtime.Model().Text(L"caption")->ListenerCount() == 1);
        runtime.Model().Text(L"caption")->Set(L"After");
        CHECK(caption->GetText() == L"After");
        CHECK(runtime.Status().nodes == 3);

        const std::string badDate = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"date","type":"DatePicker","props":{"date":"2026-02-31"}}]}})json";
        CHECK(!runtime.Apply(Rw(badDate.c_str())));
        CHECK(runtime.LastError().find(L"Invalid DatePicker property date") != std::wstring::npos);
        CHECK(runtime.Native<PieChart>(L"pie") == pie);

        // Date/time precision and limits are declarative properties, not host-only setup.
        const std::string dates = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"date","type":"DatePicker","props":{"date":"2025-08-01","precision":"month","minDate":"2024-01-01","maxDate":"2026-12-31"}},
          {"id":"time","type":"TimePicker","props":{"time":"11:25:00","precision":"minute","minTime":"09:15:00","maxTime":"17:40:59"}}
        ]}})json";
        CHECK(runtime.Apply(Rw(dates.c_str())));
        auto date = runtime.Native<DatePicker>(L"date");
        auto time = runtime.Native<TimePicker>(L"time");
        CHECK(date && time);
        if (date && time) {
            CHECK(date->GetSelectionPrecision() == DatePicker::SelectionPrecision::Month);
            CHECK(date->HasDateLimits() && date->GetMinDate().wYear == 2024 && date->GetMaxDate().wMonth == 12);
            CHECK(time->GetSelectionPrecision() == TimePicker::SelectionPrecision::Minute);
            CHECK(time->HasTimeLimits() && time->GetMinTime().wHour == 9 && time->GetMaxTime().wMinute == 40);
        }

        // props.items is validated and hydrated through the same source for list controls.
        const std::string combos = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"combo","type":"ComboBox","props":{"items":["Zero","One","Two"],"selectedIndex":2}},
          {"id":"ac","type":"AutoCompleteBox","props":{"items":["Alpha","Beta"],"placeholder":"type"}}
        ]}})json";
        CHECK(runtime.Apply(Rw(combos.c_str())));
        auto combo = runtime.Native<ComboBox>(L"combo");
        auto complete = runtime.Native<AutoCompleteBox>(L"ac");
        CHECK(combo && complete);
        if (combo && complete) {
            CHECK(combo->GetItemCount() == 3 && combo->GetSelectedIndex() == 2 && combo->GetSelectedText() == L"Two");
            CHECK(complete->GetItemCount() == 2);
        }

        // HotKeyBox text is display-only; chord sets the real KeyChord and rejected updates roll back.
        const std::string keys = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"hotkey","type":"HotKeyBox","props":{"chord":"Ctrl + Shift + P"}}
        ]}})json";
        CHECK(runtime.Apply(Rw(keys.c_str())));
        auto hotkey = runtime.Native<HotKeyBox>(L"hotkey");
        CHECK(hotkey != nullptr);
        if (hotkey) {
            const KeyChord chord = hotkey->GetChord();
            CHECK(chord.key == 'P' && chord.ctrl && chord.shift && !chord.alt);
            CHECK(hotkey->GetText() != L"" && hotkey->GetText().find(L"Ctrl") != std::wstring::npos);
            const std::string badChord = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
              {"id":"hotkey","type":"HotKeyBox","props":{"chord":"Ctrl + Shift"}}
            ]}})json";
            CHECK(!runtime.Apply(Rw(badChord.c_str())));
            CHECK(runtime.LastError().find(L"Key chord requires a key") != std::wstring::npos);
            CHECK(hotkey->GetChord() == chord);
        }

        // FileDropZone extension tokens must use the official dotted form.
        const std::string badDrop = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"drop","type":"FileDropZone","props":{"extensions":["png"]}}
        ]}})json";
        CHECK(!runtime.Apply(Rw(badDrop.c_str())));
        CHECK(runtime.LastError().find(L"extensions must start with a dot") != std::wstring::npos);
    }
}

static void test_declarative_runtime_asset_watch_and_payloads() {
    const std::filesystem::path root = std::filesystem::current_path() / L"temp" /
        (L"zufyui-assets-" + std::to_wstring(GetCurrentProcessId()));
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root, ec);
    const auto icon = std::filesystem::current_path() / L"src" / L"ZufyUIDeclarativeDemo" / L"ui" / L"assets" / L"app-icon.png";
    const auto banner = std::filesystem::current_path() / L"src" / L"ZufyUIDeclarativeDemo" / L"ui" / L"assets" / L"zufyui-demo.png";
    CHECK(std::filesystem::exists(icon) && std::filesystem::exists(banner));
    const auto picture = root / L"pic.png";
    std::filesystem::copy_file(icon, picture, std::filesystem::copy_options::overwrite_existing, ec);
    CHECK(!ec);
    const auto entry = root / L"asset.json";
    WriteNarrow(entry, R"json({"schema":"zufyui.ui.v1","window":{"title":"Asset Watch","width":420,"height":320},"root":{"id":"root","type":"ColumnBox","children":[{"id":"picture","type":"Label","props":{"src":"pic.png","width":220,"height":140}}]}})json");
    {
        Window window;
        CHECK(window.Create(420, 320, L"asset-watch"));
        zd::Runtime runtime(window);
        int reloaded = 0;
        runtime.Reloaded.connect([&]() { ++reloaded; });
        CHECK(runtime.Watch(entry, 25));
        auto label = runtime.Native<Label>(L"picture");
        CHECK(label && label->GetImage() != nullptr && !label->GetImage()->IsNull());
        if (!label || !label->GetImage()) return;
        const int firstWidth = label->GetImage()->Width();
        const int firstHeight = label->GetImage()->Height();
        std::filesystem::copy_file(banner, picture, std::filesystem::copy_options::overwrite_existing, ec);
        CHECK(!ec);
        CHECK(PumpUntil([&]() { return runtime.Revision() >= 2; }, 6000));
        CHECK(reloaded == 1);
        CHECK(runtime.LastError().empty());
        CHECK(runtime.Native<Label>(L"picture") == label);
        CHECK(label->GetImage() && !label->GetImage()->IsNull());
        CHECK(label->GetImage()->Width() != firstWidth || label->GetImage()->Height() != firstHeight);
        runtime.StopWatching();
    }
    std::filesystem::remove_all(root, ec);

    // Structured event payloads: date/time, KeyChord, tags and diagram index.
    {
        Window window;
        zd::Runtime runtime(window);
        zd::EventContext dateSeen, timeSeen, chordSeen, tagsSeen, diagramSeen;
        int counts[5]{};
        runtime.Action(L"dateSeen", [&](const zd::EventContext& c) { dateSeen = c; ++counts[0]; });
        runtime.Action(L"timeSeen", [&](const zd::EventContext& c) { timeSeen = c; ++counts[1]; });
        runtime.Action(L"chordSeen", [&](const zd::EventContext& c) { chordSeen = c; ++counts[2]; });
        runtime.Action(L"tagsSeen", [&](const zd::EventContext& c) { tagsSeen = c; ++counts[3]; });
        runtime.Action(L"diagramSeen", [&](const zd::EventContext& c) { diagramSeen = c; ++counts[4]; });
        const std::string doc = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"date","type":"DatePicker","events":{"dateChanged":"dateSeen"}},
          {"id":"time","type":"TimePicker","events":{"timeChanged":"timeSeen"}},
          {"id":"shortcut","type":"ShortcutRecorder","events":{"chordChanged":"chordSeen"}},
          {"id":"tags","type":"TagInput","events":{"tagsChanged":"tagsSeen"}},
          {"id":"diagram","type":"DiagramCanvas","props":{"nodes":[{"title":"A","x":20,"y":20},{"title":"B","x":180,"y":40}],"links":[[0,1]]},"events":{"selectionChanged":"diagramSeen"}}
        ]}})json";
        CHECK(runtime.Load(Rw(doc.c_str())));
        CHECK(runtime.LastError().empty());
        if (auto date = runtime.Native<DatePicker>(L"date")) date->SetDate(2026, 5, 6);
        if (auto time = runtime.Native<TimePicker>(L"time")) time->SetTime(7, 8, 9);
        if (auto shortcut = runtime.Native<ShortcutRecorder>(L"shortcut")) shortcut->SetChord(KeyChord{ 'K', true, false, true });
        if (auto tags = runtime.Native<TagInput>(L"tags")) CHECK(tags->AddTag(L"新标签"));
        if (auto diagram = runtime.Native<DiagramCanvas>(L"diagram")) diagram->Select(1);
        CHECK(counts[0] == 1 && dateSeen.dateTime.has_value() && dateSeen.dateTime->wYear == 2026 && dateSeen.dateTime->wDay == 6);
        CHECK(counts[1] == 1 && timeSeen.dateTime.has_value() && timeSeen.dateTime->wHour == 7 && timeSeen.dateTime->wSecond == 9);
        CHECK(counts[2] == 1 && chordSeen.chord.has_value() && chordSeen.chord->key == 'K' && chordSeen.chord->ctrl && chordSeen.chord->shift);
        CHECK(counts[3] == 1 && tagsSeen.tags.size() == 1 && tagsSeen.tags.front() == L"新标签");
        CHECK(counts[4] == 1 && diagramSeen.index.has_value() && *diagramSeen.index == 1);
    }
}

static void test_declarative_runtime_window_reload_and_state_contracts() {
    // Window size/title/theme are user state unless the reloaded window block
    // explicitly changes that field; two runtimes keep independent themes.
    {
        Window first, second;
        CHECK(first.Create(640, 480, L"first-window"));
        CHECK(second.Create(640, 480, L"second-window"));
        zd::Runtime r1(first), r2(second);
        const bool globalBefore = ThemeManager::IsDark();
        const auto doc = [](const wchar_t* title, const wchar_t* theme, const wchar_t* caption) {
            const std::wstring wide(title), palette(theme), labelText(caption);
            auto utf8 = [](const std::wstring& text) {
                const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
                std::string out(static_cast<std::size_t>((std::max)(0, size)), '\0');
                if (size > 0) WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), size, nullptr, nullptr);
                return out;
            };
            return std::string("{\"schema\":\"zufyui.ui.v1\",\"window\":{\"title\":\"") + utf8(wide) +
                "\",\"theme\":\"" + utf8(palette) +
                "\",\"width\":640,\"height\":480,\"resizable\":true},\"root\":{\"id\":\"root\",\"type\":\"ColumnBox\",\"children\":[{\"id\":\"caption\",\"type\":\"Label\",\"props\":{\"text\":\"" +
                utf8(labelText) + "\"}}]}}";
        };
        CHECK(r1.Load(Rw(doc(L"Runtime One", L"dark", L"One").c_str())));
        CHECK(r2.Load(Rw(doc(L"Runtime Two", L"light", L"Two").c_str())));
        CHECK(first.GetTheme().isDark && !second.GetTheme().isDark);
        CHECK(ThemeManager::IsDark() == globalBefore);

        first.SetSize(820, 610);
        PumpFor(40);
        const float widened = first.GetClientWidthDip();
        CHECK(widened > 700.0f);
        first.SetTitle(L"User Title");
        CHECK(r1.Apply(Rw(doc(L"Runtime One", L"dark", L"One-B").c_str())));
        CHECK(first.GetTitle() == L"User Title");
        CHECK(Near(first.GetClientWidthDip(), widened, 1.0f));
        CHECK(r1.Native<Label>(L"caption") && r1.Native<Label>(L"caption")->GetText() == L"One-B");
        CHECK(r1.Apply(Rw(doc(L"Runtime Renamed", L"dark", L"One-C").c_str())));
        CHECK(first.GetTitle() == L"Runtime Renamed");
        CHECK(Near(first.GetClientWidthDip(), widened, 1.0f));
        CHECK(first.GetTheme().isDark && !second.GetTheme().isDark);
    }

    // Structural tab/item edits preserve the selected page when no explicit
    // selectedIndex overrides it.
    {
        Window window;
        zd::Runtime runtime(window);
        const auto doc = [](bool renamed) {
            std::string text = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
              {"id":"tabs","type":"TabView","props":{"items":__TAB_ITEMS__},"children":[{"id":"ta","type":"ColumnBox","props":{"tabTitle":"A"},"children":[{"id":"taText","type":"Label","props":{"text":"A body"}}]},{"id":"tb","type":"ColumnBox","props":{"tabTitle":"B"},"children":[{"id":"tbText","type":"Label","props":{"text":"B body"}}]}]},
              {"id":"nav","type":"NavigationView","props":{"items":__NAV_ITEMS__},"children":[{"id":"nh","type":"ColumnBox","children":[{"id":"nhText","type":"Label","props":{"text":"Home body"}}]},{"id":"nt","type":"ColumnBox","children":[{"id":"ntText","type":"Label","props":{"text":"Tools body"}}]}]}
            ]}})json";
            text.replace(text.find("__TAB_ITEMS__"), 13, renamed ? "[\"A2\",\"B2\"]" : "[\"A\",\"B\"]");
            text.replace(text.find("__NAV_ITEMS__"), 13, renamed ? "[\"Start\",\"Tools\"]" : "[\"Home\",\"Tools\"]");
            return text;
        };
        CHECK(runtime.Load(Rw(doc(false).c_str())));
        auto tabs = runtime.Native<TabView>(L"tabs");
        auto nav = runtime.Native<NavigationView>(L"nav");
        auto tb = runtime.Native<Label>(L"tbText");
        CHECK(tabs && nav && tb);
        if (!tabs || !nav || !tb) return;
        tabs->SetSelectedIndex(1);
        nav->Select(1);
        CHECK(runtime.Apply(Rw(doc(true).c_str())));
        CHECK(runtime.Native<TabView>(L"tabs") == tabs && runtime.Native<NavigationView>(L"nav") == nav);
        CHECK(tabs->GetTabCount() == 2 && tabs->GetSelectedIndex() == 1);
        CHECK(nav->PageCount() == 2 && nav->Selected() == 1);
        CHECK(runtime.Native<Label>(L"tbText") == tb && tb->GetText() == L"B body");
    }

    // Late command registration clears the load-time diagnostic and becomes invokable.
    {
        Window window;
        zd::Runtime runtime(window);
        const std::string doc = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"lateButton","type":"Button","props":{"text":"Late"},"command":"lateCommand"}]}})json";
        CHECK(runtime.Load(Rw(doc.c_str())));
        CHECK(HasDiagnostic(runtime, L"D_UNBOUND_COMMAND"));
        CHECK(runtime.IsDegraded());
        int calls = 0;
        runtime.Action(L"lateCommand", [&]() { ++calls; });
        CHECK(!HasDiagnostic(runtime, L"D_UNBOUND_COMMAND"));
        CHECK(!runtime.IsDegraded());
        CHECK(runtime.Diagnostics().empty());
        if (auto button = runtime.Native<Button>(L"lateButton")) button->AccessibilityInvoke();
        CHECK(calls == 1);
    }

    // Embedded preview viewport survives reloads and root replacement.
    {
        Window window;
        EmbeddedTestHost host;
        zd::Runtime runtime(window, host);
        const std::string first = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","props":{"width":700,"height":500},"children":[{"id":"label","type":"Label","props":{"text":"One"}}]}})json";
        CHECK(runtime.Load(Rw(first.c_str())));
        runtime.SetEmbeddedViewport(360.0f, 240.0f);
        CHECK(runtime.Root() && Near(runtime.Root()->GetWidth(), 360.0f) && Near(runtime.Root()->GetHeight(), 240.0f));
        const std::string second = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","props":{"width":900,"height":600},"children":[{"id":"label","type":"Label","props":{"text":"Two"}}]}})json";
        CHECK(runtime.Apply(Rw(second.c_str())));
        CHECK(runtime.Root() && Near(runtime.Root()->GetWidth(), 360.0f) && Near(runtime.Root()->GetHeight(), 240.0f));
        const std::string replaced = R"json({"schema":"zufyui.ui.v1","root":{"id":"newRoot","type":"ColumnBox","props":{"width":900,"height":600},"children":[{"id":"other","type":"Label","props":{"text":"Three"}}]}})json";
        CHECK(runtime.Apply(Rw(replaced.c_str())));
        CHECK(runtime.Root() && Near(runtime.Root()->GetWidth(), 360.0f) && Near(runtime.Root()->GetHeight(), 240.0f));
    }
}

static void declarative_runtime() {
    test_declarative_runtime_load_bind_actions();
    test_declarative_runtime_keyed_update();
    test_declarative_runtime_responsive();
    test_declarative_runtime_modules_and_hot_reload();
    test_declarative_runtime_diagnostics_and_errors();
    test_declarative_runtime_embedded_same_window_host();
    test_declarative_runtime_composite_children_and_hot_update();
    test_declarative_runtime_extended_bindings_events_resources();
    test_declarative_runtime_patch_and_binding_invariants();
    test_declarative_runtime_asset_watch_and_payloads();
    test_declarative_runtime_window_reload_and_state_contracts();
}

static const ztest::TestSuite kSuites[] = {
    { "declarative_runtime", &declarative_runtime },
};

int main(int argc, char** argv) {
    return ztest::RunSuites(argc, argv, kSuites, sizeof(kSuites) / sizeof(kSuites[0]), "declarative_runtime");
}
