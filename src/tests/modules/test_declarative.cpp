#include "test_pch.h"
#include "test_harness.h"
#include "ZufyUIDeclarative.h"

#include <cmath>
#include <string>

namespace zd = ZufyUI::decl;

template<class Fn>
static bool Throws(Fn&& fn) {
    try {
        fn();
        return false;
    } catch (const std::exception&) {
        return true;
    }
}

static bool HasDiagnostic(const zd::Node& node, const std::string& code) {
    for (const auto& diagnostic : zd::validateNode(node)) {
        if (diagnostic.code == code) return true;
    }
    return false;
}

static bool NodeJsonRejected(const char* json, const std::string& code) {
    const auto result = zd::parseNode(json);
    if (result.ok) return false;
    for (const auto& diagnostic : result.diagnostics) {
        if (diagnostic.code == code) return true;
    }
    return result.error.message.find(code) != std::string::npos;
}

static void test_declarative_json_model() {
    zd::Node model = zd::Column("root")
        .spacing(12.0)
        .margin(8.0, 6.0, 8.0, 6.0)
        .fillWidth()
        .add(zd::Label("title")
            .text(L"Quote \"雪\" 😀\n")
            .tooltip(L"a\tb"))
        .add(zd::Card("panel")
            .padding(10.0)
            .cornerRadius(12.0)
            .add(zd::TextBox("draft")
                .text(L"initial")
                .placeholder(L"Type here")
                .readOnly(false)))
        .add(zd::Row("actions")
            .spacing(8.0)
            .add(zd::Button("save")
                .text(L"Save")
                .padding(6.0)
                .cornerRadius(9.0)
                .minWidth(80.0)
                .maxWidth(240.0)
                .action("save"))
            .add(zd::CheckBox("agree").label(L"Agree").checked(true))
            .add(zd::ToggleSwitch("bell").label(L"Notify").checked(false))
            .add(zd::Slider("level")
                .minValue(0.0).maxValue(100.0).step(1.0).snap(true).value(25.0))
            .add(zd::ComboBox("choice")
                .items({ L"One", L"二" })
                .selectedIndex(1))
            .add(zd::ProgressBar("progress").value(0.5)));

    CHECK(zd::validateNode(model).empty());
    const std::string pretty = zd::toJson(model, true);
    const std::string compact = zd::toJson(model, false);
    CHECK(pretty.find("\"schema\": \"zufyui.decl.v1\"") != std::string::npos);
    CHECK(pretty.find("雪") != std::string::npos); // JSON stringify emits validated UTF-8 bytes.
    CHECK(pretty.find("\\n") != std::string::npos);
    CHECK(compact.find('\n') == std::string::npos);

    auto parsed = zd::parseNode(pretty);
    CHECK(parsed.ok);
    CHECK(parsed.error.message.empty());
    CHECK(parsed.node == model);
    CHECK(zd::toJson(parsed.node, true) == pretty);
    CHECK(zd::toJson(parsed.node, true) == zd::toJson(model, true));

    const auto generic = zd::parseJson(R"({"text":"雪 😀","array":[true,null,-12.5e1],"nested":{"n":0}})");
    CHECK(generic.ok);
    CHECK(generic.value.IsObject());
    CHECK(generic.value.AsObject().at("text").AsString() == L"雪 😀");
    CHECK(generic.value.AsObject().at("array").AsArray()[2].AsNumber() == -125.0);
    const std::string roundTrip = zd::stringify(generic.value, false);
    const auto reparsed = zd::parseJson(roundTrip);
    CHECK(reparsed.ok);
    CHECK(reparsed.value == generic.value);

    CHECK(!zd::parseJson("{").ok);
    CHECK(!zd::parseJson("{\"a\":1,\"a\":2}").ok);
    CHECK(!zd::parseJson("true false").ok);
    CHECK(!zd::parseJson("01").ok);
    CHECK(!zd::parseJson("NaN").ok);
    CHECK(!zd::parseJson("\"\\uD800\"").ok);
    CHECK(!zd::parseJson(std::string("{\"x\":\"\xFF\"}")).ok);

    CHECK(NodeJsonRejected(R"({"schema":"wrong","root":{"id":"a","type":"Column"}})", "schema"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Alien"}})", "E_TYPE"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","x":1}})", "unknown field"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","props":{"wat":1}}})", "E_UNKNOWN_PROP"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","props":{"spacing":true}}})", "E_PROP_RANGE"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","props":{"width":-1}}})", "E_PROP_RANGE"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","children":[{"id":"a","type":"Label"}]}})", "E_DUPLICATE_ID"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Label","children":[{"id":"b","type":"Label"}]}})", "E_ROOT"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","children":[{"id":"b","type":"Label","children":[{"id":"c","type":"Label"}]}]}})", "E_CHILDREN"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","children":[{"id":"b","type":"Card","children":[{"id":"c","type":"Label"},{"id":"d","type":"Label"}]}]}})", "E_CHILDREN"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","children":[{"id":"b","type":"Slider","props":{"min":10,"max":5}}]}})", "E_RANGE_ORDER"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","children":[{"id":"b","type":"ComboBox","props":{"selectedIndex":1}}]}})", "E_SELECTION"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","children":[{"id":"b","type":"ComboBox","props":{"items":["x"],"selectedIndex":0.5}}]}})", "E_PROP_RANGE"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","children":[{"id":"b","type":"Label","props":{"text":"x"},"bindings":[{"property":"text","source":"draft","sourceType":"var","valueType":"string","mode":"oneWay"}]}]}})", "E_BINDING_CONFLICT"));
    CHECK(NodeJsonRejected(R"({"schema":"zufyui.decl.v1","root":{"id":"a","type":"Column","children":[{"id":"b","type":"TextBox","bindings":[{"property":"text","source":"draft","sourceType":"derived","valueType":"string","mode":"twoWay"}]}]}})", "E_BINDING_MODE"));

    zd::Node bad = zd::Column("bad").add(zd::Button("save").text(L"x").action("not valid"));
    CHECK(HasDiagnostic(bad, "E_ACTION_NAME"));
    CHECK(Throws([&] { (void)zd::toJson(bad); }));
}

static void test_declarative_mount_bindings_actions() {
    zd::Var<std::wstring> draft("draft", L"");
    zd::Var<bool> accepted("accepted", false);
    zd::Var<bool> notify("notify", false);
    zd::Var<float> level("level", 20.0f);
    auto canSave = zd::derived(accepted, draft, [](bool ok, const std::wstring& text) {
        return ok && !text.empty();
    });
    auto tipVisible = zd::derived(draft, [](const std::wstring& text) { return !text.empty(); });
    auto half = zd::derived(level, [](float value) { return value / 100.0f; });

    int draftChanges = 0;
    int notifyChanges = 0;
    int levelChanges = 0;
    auto draftSub = draft.Subscribe([&](const std::wstring&) { ++draftChanges; });
    auto notifySub = notify.Subscribe([&](bool) { ++notifyChanges; });
    auto levelSub = level.Subscribe([&](float) { ++levelChanges; });
    int saved = 0;

    zd::Node view = zd::Column("root")
        .spacing(8.0)
        .add(zd::Label("echo").bindText(draft))
        .add(zd::TextBox("draftBox").placeholder(L"Draft").bindText(draft, zd::BindingMode::TwoWay))
        .add(zd::CheckBox("agree").label(L"Agree").bindChecked(accepted, zd::BindingMode::TwoWay))
        .add(zd::ToggleSwitch("bell").label(L"Notify").bindChecked(notify, zd::BindingMode::TwoWay))
        .add(zd::Slider("level").minValue(0.0).maxValue(100.0).step(1.0).snap(true)
            .bindNumber(level, zd::BindingMode::TwoWay))
        .add(zd::ProgressBar("progress").bindNumber(half))
        .add(zd::Button("save").text(L"Save").bindEnabled(canSave).action("save"))
        .add(zd::Label("tip").text(L"Ready").bindVisible(tipVisible));

    CHECK(zd::validateNode(view).empty());
    Window window;
    CheckBox* agreeRaw = nullptr;
    ToggleSwitch* bellRaw = nullptr;
    Slider* sliderRaw = nullptr;
    TextBox* boxRaw = nullptr;
    Label* echoRaw = nullptr;
    Button* saveRaw = nullptr;

    {
        auto session = zd::mount(window, view, zd::ActionMap{ { "save", [&] { ++saved; } } });
        CHECK(session.valid());
        auto root = session.native<ColumnBox>("root");
        auto box = session.native<TextBox>("draftBox");
        auto echo = session.native<Label>("echo");
        auto agree = session.native<CheckBox>("agree");
        auto bell = session.native<ToggleSwitch>("bell");
        auto slider = session.native<Slider>("level");
        auto progress = session.native<ProgressBar>("progress");
        auto save = session.native<Button>("save");
        auto tip = session.native<Label>("tip");
        CHECK(root && box && echo && agree && bell && slider && progress && save && tip);
        CHECK(session.native<Button>("draftBox") == nullptr);
        CHECK(session.native<UIElement>("missing") == nullptr);
        CHECK(window.GetRootLayout() == session.rootLayout());
        CHECK(root->GetAutomationIdOrAuto() == L"root");
        CHECK(box->GetAutomationIdOrAuto() == L"draftBox");
        root->RefreshChildren();
        CHECK(root->GetChildren().size() == 8);

        agreeRaw = agree.get(); bellRaw = bell.get(); sliderRaw = slider.get();
        boxRaw = box.get(); echoRaw = echo.get(); saveRaw = save.get();

        CHECK(box->GetText().empty());
        CHECK(echo->GetText().empty());
        CHECK(!agree->IsChecked());
        CHECK(!bell->IsOn());
        CHECK(slider->GetValue() == 20.0f);
        CHECK(std::fabs(progress->GetValue() - 0.2f) < 0.0001f);
        CHECK(!save->IsEffectivelyEnabled());
        CHECK(!tip->IsVisible());

        save->AccessibilityInvoke();
        CHECK(saved == 0);

        CHECK(draft.Set(L"hello"));
        CHECK(draftChanges == 1);
        CHECK(box->GetText() == L"hello");
        CHECK(echo->GetText() == L"hello");
        CHECK(tip->IsVisible());
        CHECK(!save->IsEffectivelyEnabled());
        CHECK(draftChanges == 1); // Display writeback does not loop.

        box->SetText(L"typed");
        CHECK(draft.Get() == L"typed");
        CHECK(draftChanges == 2);
        CHECK(echo->GetText() == L"typed");
        CHECK(draftChanges == 2);
        box->SetText(L"typed");
        CHECK(draftChanges == 2);

        agree->SetChecked(true);
        CHECK(accepted.Get());
        CHECK(save->IsEffectivelyEnabled());
        save->AccessibilityInvoke();
        CHECK(saved == 1);

        agree->SetChecked(false);
        CHECK(!accepted.Get());
        CHECK(!save->IsEffectivelyEnabled());
        save->AccessibilityInvoke();
        CHECK(saved == 1);
        agree->SetChecked(true);

        bell->SetOn(true);
        CHECK(notify.Get());
        CHECK(notifyChanges == 1);
        CHECK(notify.Set(false));
        CHECK(!bell->IsOn());
        CHECK(notifyChanges == 2);
        CHECK(bell->IsOn() == false);

        slider->SetValue(73.0f);
        CHECK(level.Get() == 73.0f);
        CHECK(levelChanges == 1);
        CHECK(std::fabs(progress->GetValue() - 0.73f) < 0.0001f);
        CHECK(level.Set(41.0f));
        CHECK(slider->GetValue() == 41.0f);
        CHECK(levelChanges == 2);
        CHECK(std::fabs(progress->GetValue() - 0.41f) < 0.0001f);
        CHECK(levelChanges == 2);
    }

    // Session destruction disconnects both Var->control displays and control->Var inputs.
    CHECK(accepted.Get());
    CHECK(window.GetRootLayout() != nullptr);
    CHECK(agreeRaw && bellRaw && sliderRaw && boxRaw && echoRaw && saveRaw);
    agreeRaw->SetChecked(false);
    CHECK(accepted.Get());
    bellRaw->SetOn(true);
    CHECK(!notify.Get());
    sliderRaw->SetValue(99.0f);
    CHECK(level.Get() == 41.0f);
    const std::wstring boxBefore = boxRaw->GetText();
    draft.Set(L"after-close");
    CHECK(boxRaw->GetText() == boxBefore);
    saveRaw->AccessibilityInvoke();
    CHECK(saved == 1);

    draftSub(); notifySub(); levelSub();

    Window missingWindow;
    zd::Node missing = zd::Column("root").add(zd::Button("run").action("run"));
    CHECK(Throws([&] { auto s = zd::mount(missingWindow, missing); (void)s; }));

    zd::Node wrong = zd::Column("root").add(zd::Slider("bad").bindText(draft));
    CHECK(HasDiagnostic(wrong, "E_BINDING_TARGET"));
    CHECK(Throws([&] { auto s = zd::mount(missingWindow, wrong); (void)s; }));
}

static void test_declarative_export_and_roundtrip() {
    zd::Var<std::wstring> draft("draft", L"");
    zd::Var<bool> accepted("accepted", false);
    auto canSave = zd::derived(accepted, draft, [](bool ok, const std::wstring& text) {
        return ok && !text.empty();
    });
    zd::Node view = zd::Column("root")
        .spacing(12.0)
        .fillWidth()
        .add(zd::Label("title").text(L"Quote \"雪\"\n😀"))
        .add(zd::TextBox("draftBox").placeholder(L"Type \"here\"")
            .bindText(draft, zd::BindingMode::TwoWay))
        .add(zd::Button("save").text(L"Save").bindEnabled(canSave).action("save"));

    const std::string code = zd::exportCpp(view);
    std::string expected;
    expected += "#pragma once\n";
    expected += "// Generated by ZufyUI::decl::exportCpp. Do not edit.\n";
    expected += "#include \"ZufyUIDeclarative.h\"\n\n";
    expected += "namespace ZufyUI::decl::generated {\n";
    expected += "inline Node GeneratedView(Var<std::wstring>& draft, Derived<bool>& save_enabled_value) {\n";
    expected += "    return Column(\"root\")\n";
    expected += "        .fillWidth(true)\n";
    expected += "        .spacing(12.0f)\n";
    expected += "        .add(Label(\"title\")\n";
    expected += "            .text(L\"Quote \\\"\\u96EA\\\"\\n\\U0001F600\"))\n";
    expected += "        .add(TextBox(\"draftBox\")\n";
    expected += "            .placeholder(L\"Type \\\"here\\\"\")\n";
    expected += "            .bindText(draft, BindingMode::TwoWay))\n";
    expected += "        .add(Button(\"save\")\n";
    expected += "            .text(L\"Save\")\n";
    expected += "            .bindEnabled(save_enabled_value)\n";
    expected += "            .action(\"save\"));\n";
    expected += "}\n";
    expected += "} // namespace ZufyUI::decl::generated\n";

    CHECK(code == expected);
    CHECK(zd::exportCpp(view) == code);
    CHECK(code.find("ZufyUIDsl.h") == std::string::npos);
    CHECK(code.find("ZufyUIWindowTool.h") == std::string::npos);
    CHECK(code.find("json") == std::string::npos || code.find("Generated") != std::string::npos);

    const std::string json = zd::toJson(view, true);
    auto parsed = zd::parseNode(json);
    CHECK(parsed.ok);
    CHECK(parsed.node == view);
    CHECK(zd::exportCpp(parsed.node) == code);

    CHECK(Throws([&] { (void)zd::exportCpp(view, "not-valid"); }));
    CHECK(Throws([&] { (void)zd::exportCpp(view, "return"); }));
    zd::Node invalid = zd::Column("root").add(zd::Label("x").width(-3.0));
    CHECK(Throws([&] { (void)zd::exportCpp(invalid); }));

    // A parsed binding is a portable export descriptor. Runtime mounting needs C++ Var/Derived hooks.
    zd::Node parsedBound = zd::Column("root")
        .add(zd::Label("label").bindText(draft));
    auto descriptor = zd::parseNode(zd::toJson(parsedBound));
    CHECK(descriptor.ok);
    Window window;
    CHECK(Throws([&] { auto s = zd::mount(window, descriptor.node); (void)s; }));
}

static void declarative() {
    test_declarative_json_model();
    test_declarative_mount_bindings_actions();
    test_declarative_export_and_roundtrip();
}

static const ztest::TestSuite kSuites[] = {
    { "declarative", &declarative },
};

int main(int argc, char** argv) {
    return ztest::RunSuites(argc, argv, kSuites, sizeof(kSuites) / sizeof(kSuites[0]), "declarative");
}
