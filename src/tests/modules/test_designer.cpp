#include "test_pch.h"
#include "test_harness.h"

#include "../../ZufyUIDesigner/DesignerCodegen.h"
#include "../../ZufyUIDesigner/DesignerSerialization.h"
#include "../../ZufyUIDesigner/DesignerPreviewHost.h"
#include "ZufyUI/declarative/runtime/Runtime.h"

#include <filesystem>
#include <fstream>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

namespace zd = ZufyUI::Designer;

namespace {

bool HasProperty(const std::vector<const zd::PropertyInfo*>& props, std::wstring_view key) {
    for (const auto* prop : props) if (prop->key == key) return true;
    return false;
}

bool NearF(float a, float b, float tolerance = 0.75f) {
    return std::fabs(a - b) <= tolerance;
}

void test_catalog_and_responsive_sample() {
    zd::DesignerDocument doc;
    CHECK(doc.RootId() == L"app");
    CHECK(doc.Root().At(L"type").StringValue() == L"Responsive");
    CHECK(doc.NodeCount() >= 18);
    std::wstring error;
    CHECK(doc.Validate(&error));
    CHECK(error.empty());
    CHECK(doc.Raw().At(L"schema").StringValue() == L"zufyui.ui.v1");
    CHECK(doc.Raw().At(L"root").At(L"layout").At(L"breakpoints").items.size() == 1);
    CHECK(doc.Find(L"formCard") != nullptr);
    CHECK(doc.Find(L"layoutChoice") && doc.Find(L"layoutChoice")->At(L"items").items.size() == 3);
    CHECK(zd::ComponentCatalog().size() == ZufyUI::decl::runtime_detail::Components().size());
    CHECK(zd::ComponentCatalog().size() >= 80);
    for (const auto& info : zd::ComponentCatalog()) CHECK(zd::FindComponent(info.type) == &info);
    CHECK(zd::IsContainerType(L"Responsive"));
    CHECK(zd::IsContainerType(L"PageHost"));
    CHECK(zd::IsContainerType(L"LayoutHost"));
    CHECK(zd::IsContainerType(L"Card"));
    CHECK(!zd::IsContainerType(L"Button"));
    CHECK(!zd::IsContainerType(L"DataGrid"));
    // Every type exposed by the runtime manifest must be present in the
    // designer palette with the same container semantics and a labelled group.
    for (const auto& def : ZufyUI::decl::runtime_detail::Components()) {
        const zd::ComponentInfo* info = zd::FindComponent(def.type);
        CHECK(info != nullptr);
        if (!info) continue;
        CHECK(info->acceptsChildren == def.acceptsChildren);
        CHECK(info->singleChild == def.singleChild);
        CHECK(info->layoutRoot == def.root);
        CHECK(!info->label.empty());
        CHECK(!info->group.empty());
    }
    CHECK(zd::FindComponent(L"Calendar") && zd::FindComponent(L"Calendar")->group == L"日期时间");
    CHECK(zd::FindComponent(L"DataGrid") && zd::FindComponent(L"DataGrid")->group == L"数据视图");

    const auto labelProps = zd::PropertiesFor(L"Label");
    CHECK(HasProperty(labelProps, L"fontSize"));
    CHECK(HasProperty(labelProps, L"text"));
    CHECK(!HasProperty(labelProps, L"spacing"));
    const auto scrollProps = zd::PropertiesFor(L"ScrollViewer");
    CHECK(HasProperty(scrollProps, L"wheelStep"));
    CHECK(HasProperty(scrollProps, L"scrollHorizontal"));
    CHECK(!HasProperty(scrollProps, L"padding"));
}

void test_parse_format_and_roundtrip() {
    zd::DesignerDocument doc;
    const std::wstring first = zd::SerializeDocument(doc);
    CHECK(first.find(L"\"schema\": \"zufyui.ui.v1\"") != std::wstring::npos);
    CHECK(first.find(L"zufyui.designer.v1") == std::wstring::npos);
    CHECK(first.ends_with(L"}\n"));

    zd::DesignerDocument loaded;
    std::wstring error;
    CHECK(loaded.LoadJson(first, &error));
    CHECK(zd::SerializeDocument(loaded) == first);
    CHECK(zd::JsonEqual(loaded.Raw(), doc.Raw()));

    // Unknown future fields fail closed in the runtime validator.
    std::wstring badSchema = first;
    const std::wstring from = L"\"schema\": \"zufyui.ui.v1\"";
    const std::size_t at = badSchema.find(from);
    CHECK(at != std::wstring::npos);
    badSchema.replace(at, from.size(), L"\"schema\": \"zufyui.ui.v2\"");
    CHECK(!loaded.LoadJson(badSchema, &error));
    CHECK(!error.empty());
    CHECK(zd::JsonEqual(loaded.Raw(), doc.Raw()));
    CHECK(!loaded.LoadJson(L"{ not json", &error));

    // Strings with quotes, controls and Unicode survive canonical formatting.
    auto result = doc.SetProperty(L"title", L"text", zd::StringValue(L"\"引号\"\n第二行"));
    CHECK(result.ok);
    const std::wstring formatted = zd::SerializeDocument(doc);
    CHECK(formatted.find(L"\\\"引号\\\"\\n第二行") != std::wstring::npos);
    zd::DesignerDocument reread;
    CHECK(reread.LoadJson(formatted, &error));
    CHECK(reread.Property(L"title", L"text")->text == L"\"引号\"\n第二行");
}

void test_properties_styles_commands_bindings() {
    zd::DesignerDocument doc;
    auto result = doc.SetPropertyText(L"title", L"fontSize", L"29");
    CHECK(result.ok);
    CHECK(doc.Property(L"title", L"fontSize")->number == 29.0f);
    result = doc.SetPropertyText(L"title", L"fontSize", L"31");
    CHECK(result.ok);
    CHECK(doc.UndoDepth() == 1); // same edit key coalesces
    doc.EndEdit();
    CHECK(doc.Undo());
    CHECK(doc.Property(L"title", L"fontSize") == nullptr); // restored style inheritance
    CHECK(doc.StyleOf(L"title") == L"title");
    CHECK(doc.Redo());
    CHECK(doc.Property(L"title", L"fontSize")->number == 31.0f);

    result = doc.SetPropertyText(L"formTitle", L"text", L"项目参数");
    CHECK(result.ok);
    CHECK(doc.Property(L"formTitle", L"text")->text == L"项目参数");
    result = doc.SetPropertyText(L"formTitle", L"foreground", L"#112233");
    CHECK(result.ok);
    CHECK(doc.Property(L"formTitle", L"foreground")->text == L"#112233");
    result = doc.SetPropertyText(L"formTitle", L"foreground", L"#xyz");
    CHECK(!result.ok);
    CHECK(doc.Property(L"formTitle", L"foreground")->text == L"#112233");
    result = doc.SetPropertyText(L"formTitle", L"margin", L"[1, 2, 3, 4]");
    CHECK(result.ok);
    CHECK(doc.Property(L"formTitle", L"margin")->items.size() == 4);
    CHECK(doc.Property(L"formTitle", L"margin")->items[2].number == 3.0f);
    result = doc.SetPropertyText(L"formTitle", L"fontWeight", L"601.5");
    CHECK(!result.ok);
    result = doc.SetPropertyText(L"formTitle", L"width", L"-1");
    CHECK(!result.ok);
    result = doc.SetPropertyText(L"formTitle", L"spacing", L"12"); // wrong component type
    CHECK(!result.ok);

    result = doc.RemoveProperty(L"formTitle", L"margin");
    CHECK(result.ok);
    CHECK(doc.Property(L"formTitle", L"margin") == nullptr);

    result = doc.SetStyle(L"apply", L"title");
    CHECK(result.ok);
    CHECK(doc.StyleOf(L"apply") == L"title");
    result = doc.SetStyle(L"apply", L"missing-style");
    CHECK(!result.ok);
    CHECK(doc.StyleOf(L"apply") == L"title");
    result = doc.SetStyle(L"apply", L"");
    CHECK(result.ok);
    CHECK(doc.StyleOf(L"apply").empty());

    result = doc.SetCommand(L"reset", L"doReset");
    CHECK(result.ok);
    CHECK(doc.CommandOf(L"reset") == L"doReset");
    result = doc.SetCommand(L"title", L"notAllowed");
    CHECK(!result.ok);

    result = doc.SetBinding(L"name", L"text", L"draft");
    CHECK(result.ok);
    CHECK(doc.BindingOf(L"name", L"text") == L"draft");
    result = doc.SetBinding(L"name", L"placeholder", L"prompt"); // direct value exists
    CHECK(!result.ok);
    result = doc.SetBinding(L"name", L"text", L"");
    CHECK(result.ok);
    CHECK(doc.BindingOf(L"name", L"text").empty());
    CHECK(doc.Validate());
}

void test_structure_reparent_undo_and_constraints() {
    zd::DesignerDocument doc;
    CHECK(!doc.RemoveNode(doc.RootId()));

    const std::wstring column = doc.AddNode(L"actions", L"ColumnBox");
    CHECK(!column.empty());
    CHECK(doc.TypeOf(column) == L"ColumnBox");
    std::wstring parent;
    CHECK(doc.ParentIdOf(column, parent) && parent == L"actions");
    const std::wstring label = doc.AddNode(column, L"Label");
    CHECK(!label.empty());
    CHECK(doc.TypeOf(label) == L"Label");
    CHECK(doc.ParentIdOf(label, parent) && parent == column);
    CHECK(doc.MoveOutdent(label));
    CHECK(doc.ParentIdOf(label, parent) && parent == L"actions");
    const int labelIndex = doc.IndexOf(label);
    CHECK(labelIndex == doc.IndexOf(column) + 1);
    CHECK(doc.MoveBy(label, -1));
    CHECK(doc.IndexOf(label) < labelIndex);
    CHECK(doc.MoveTo(label, column, 0));
    CHECK(doc.ParentIdOf(label, parent) && parent == column);
    CHECK(!doc.MoveTo(column, label, 0)); // label is a leaf
    CHECK(!doc.MoveTo(column, column, 0));
    CHECK(doc.RemoveNode(label));
    CHECK(doc.Find(label) == nullptr);
    CHECK(doc.Undo());
    CHECK(doc.Find(label) != nullptr);
    CHECK(doc.Redo());
    CHECK(doc.Find(label) == nullptr);

    std::wstring error;
    CHECK(doc.AddNode(L"app", L"Page", &error).empty());
    const std::wstring pages = doc.AddNode(L"app", L"PageHost", &error);
    CHECK(!pages.empty());
    const std::wstring page = doc.AddNode(pages, L"Page", &error);
    CHECK(!page.empty());
    CHECK(doc.TypeOf(page) == L"Page");
    CHECK(doc.ChildIds(page).size() == 1); // Page auto-created its single content child
    CHECK(doc.AddNode(page, L"Label", &error).empty()); // single-child container full
    CHECK(!error.empty());
    CHECK(doc.Validate());

    const std::wstring before = zd::SerializeDocument(doc);
    zd::DesignerDocument invalidCopy = doc;
    CHECK(invalidCopy.RemoveNode(page));
    // Removing a single child is valid; PageHost may be empty. Now test a
    // rejected add preserves the previous document.
    error.clear();
    CHECK(doc.AddNode(L"title", L"Button", &error).empty());
    CHECK(zd::SerializeDocument(doc) == before);
}

void test_live_json_editor_path() {
    zd::DesignerDocument doc;
    std::wstring source = zd::SerializeDocument(doc);
    const std::wstring needle = L"\"text\": \"ZufyUI vNext\"";
    const std::size_t at = source.find(needle);
    CHECK(at != std::wstring::npos);
    source.replace(at, needle.size(), L"\"text\": \"ZufyUI Next\"");
    auto result = doc.ReplaceJson(source);
    CHECK(result.ok);
    CHECK(doc.Property(L"title", L"text")->text == L"ZufyUI Next");
    CHECK(doc.UndoDepth() == 1);
    // Second valid replacement in the same live-edit session coalesces.
    const std::size_t next = source.find(L"ZufyUI Next");
    source.replace(next, 11, L"ZufyUI Live");
    result = doc.ReplaceJson(source);
    CHECK(result.ok);
    CHECK(doc.UndoDepth() == 1);
    const std::wstring good = zd::SerializeDocument(doc);
    const std::size_t broken = source.find(L"ZufyUI Live");
    source.replace(broken, 11, L"ZufyUI Bad\"");
    result = doc.ReplaceJson(source);
    CHECK(!result.ok);
    CHECK(zd::SerializeDocument(doc) == good);
    CHECK(doc.Undo());
    CHECK(doc.Property(L"title", L"text")->text == L"ZufyUI vNext");
}

void test_files_and_runtime_export() {
    zd::DesignerDocument doc;
    auto edited = doc.SetProperty(L"title", L"text", zd::StringValue(L"\"引号\" 与 )ZUFYUI\" 边界"));
    CHECK(edited.ok);
    const std::filesystem::path temp = std::filesystem::path(L"temp") /
        (L"zufyui-designer2-" + std::to_wstring(GetCurrentProcessId()));
    std::error_code ec;
    std::filesystem::remove_all(temp, ec);
    std::filesystem::create_directories(temp, ec);
    const std::filesystem::path jsonPath = temp / L"ui.json";
    const std::filesystem::path headerPath = temp / L"UiDocument.h";

    std::wstring error;
    CHECK(zd::SaveDocumentFile(jsonPath, doc, &error));
    zd::DesignerDocument loaded;
    CHECK(zd::LoadDocumentFile(jsonPath, loaded, &error));
    CHECK(zd::SerializeDocument(loaded) == zd::SerializeDocument(doc));

    const std::wstring header = zd::GenerateRuntimeHeader(doc);
    CHECK(header.find(L"#include \"ZufyUIDeclarative.h\"") != std::wstring::npos);
    CHECK(header.find(L"ZufyUI::decl::Runtime") != std::wstring::npos);
    CHECK(header.find(L"runtime.Load(std::wstring_view(kUiDocument))") != std::wstring::npos);
    CHECK(header.find(L"runtime.Watch(path)") != std::wstring::npos);
    CHECK(header.find(L"LR\"ZUFYUI(") != std::wstring::npos);
    CHECK(header.find(L")ZUFYUI\";") != std::wstring::npos);
    CHECK(zd::GenerateRuntimeHeader(doc) == header);
    CHECK(zd::WriteUtf8FileAtomic(headerPath, header, &error));
    CHECK(std::filesystem::exists(headerPath));
    CHECK(std::filesystem::exists(jsonPath));
    std::filesystem::remove_all(temp, ec);
}

void test_every_registry_component_is_addable() {
    using namespace ZufyUI::decl::runtime_detail;
    for (const auto& def : Components()) {
        zd::DesignerDocument doc;
        std::wstring parent = doc.RootId();
        std::wstring error;
        if (std::wstring_view(def.type) == L"Page") {
            parent = doc.AddNode(doc.RootId(), L"PageHost", &error);
            if (parent.empty()) {
                std::printf("  [designer catalog] cannot prepare PageHost for %ls: %ls\n", def.type, error.c_str());
            }
            CHECK(!parent.empty());
            if (parent.empty()) continue;
        }
        const std::wstring id = doc.AddNode(parent, def.type, &error);
        if (id.empty()) {
            std::printf("  [designer catalog] cannot add %ls: %ls\n", def.type, error.c_str());
        }
        CHECK(!id.empty());
        if (id.empty()) continue;
        CHECK(doc.TypeOf(id) == def.type);
        std::wstring why;
        CHECK(doc.Validate(&why));
    }
}

std::wstring ReadDesignerSource() {
    const char* candidates[] = {
        "src/ZufyUIDesigner/ZufyUIDesigner.cpp",
        "../../src/ZufyUIDesigner/ZufyUIDesigner.cpp",
        "../../../src/ZufyUIDesigner/ZufyUIDesigner.cpp"
    };
    for (const char* candidate : candidates) {
        std::ifstream input(candidate, std::ios::binary);
        if (!input) continue;
        std::ostringstream buffer;
        buffer << input.rdbuf();
        std::string bytes = buffer.str();
        // Source is UTF-8. Widen ASCII tokens and any UTF-8 BOM bytes verbatim;
        // the assertions below only search ASCII identifiers.
        std::wstring wide;
        wide.reserve(bytes.size());
        for (unsigned char ch : bytes) wide.push_back(static_cast<wchar_t>(ch));
        return wide;
    }
    return {};
}

void test_preview_dock_is_same_window_layout_host() {
    const std::wstring source = ReadDesignerSource();
    CHECK(!source.empty());
    CHECK(source.find(L"ShowNoActivate") == std::wstring::npos);
    CHECK(source.find(L"previewWindow_") == std::wstring::npos);
    CHECK(source.find(L"DockPreview") == std::wstring::npos);
    CHECK(source.find(L"std::make_unique<ZufyUI::decl::Runtime>(window_, *previewDock_)") != std::wstring::npos);
    CHECK(source.find(L"SetEmbeddedViewport") != std::wstring::npos);
    CHECK(source.find(L"previewHint_->SetVisible(false)") != std::wstring::npos);

    Window window;
    auto shell = std::make_shared<ColumnBox>();
    shell->SetSpacing(0.0f);
    shell->SetFillWidth(true);
    shell->SetFillHeight(true);
    auto chrome = std::make_shared<Label>(L"Designer chrome");
    chrome->SetHeight(44.0f);
    shell->AddChild(chrome);
    auto dock = std::make_shared<zd::PreviewDock>();
    dock->SetWidth(0.0f);
    dock->SetFillWidth(true);
    dock->SetFillHeight(true);
    dock->SetVerticalStretchWeight(1.0f);
    shell->AddChild(dock);
    window.SetRootLayout(shell);

    ZufyUI::decl::Runtime runtime(window, *dock);
    CHECK(runtime.IsEmbedded());
    CHECK(dock->GetContent() == nullptr);

    zd::DesignerDocument doc;
    std::wstring why;
    CHECK(doc.Validate(&why));
    const std::wstring document = zd::SerializeDocument(doc) + L"\n";
    CHECK(runtime.Load(std::wstring_view(document)));
    auto root = runtime.Root();
    CHECK(root != nullptr);
    CHECK(dock->GetContent() == root);
    CHECK(root && root->GetParent() == dock.get());
    CHECK(window.GetRootLayout() == shell);
    CHECK(runtime.Native<ColumnBox>(L"app") != nullptr);
    auto intro = runtime.Native<ColumnBox>(L"intro");
    auto formCard = runtime.Native<Card>(L"formCard");
    auto titleLabel = runtime.Native<Label>(L"title");
    auto apply = runtime.Native<Button>(L"apply");
    CHECK(intro && formCard && titleLabel && apply);
    if (!root || !intro || !formCard || !titleLabel || !apply) return;

    // Desktop preset: the paper is centered in the dock and the actual runtime
    // controls are arranged inside that paper in the designer's main window.
    runtime.SetEmbeddedViewport(960.0f, 680.0f);
    dock->RefreshChildren();
    shell->InvalidateLayout();
    shell->Measure(Size(1000.0f, 800.0f));
    shell->Arrange(Rect(0.0f, 0.0f, 1000.0f, 800.0f));
    root->RefreshChildren();
    const Rect dockRect = dock->GetArrangedRect();
    CHECK(NearF(dockRect.x, 0.0f));
    CHECK(NearF(dockRect.y, 44.0f));
    CHECK(NearF(dockRect.width, 1000.0f));
    CHECK(NearF(dockRect.height, 756.0f));
    Rect rootRect = root->GetArrangedRect();
    CHECK(NearF(rootRect.width, 960.0f));
    CHECK(NearF(rootRect.height, 680.0f));
    CHECK(NearF(rootRect.x, 20.0f));
    CHECK(NearF(rootRect.y, 82.0f));
    CHECK(titleLabel->IsVisible());
    const Rect titleRect = titleLabel->GetArrangedRect();
    CHECK(titleRect.width > 0.0f && titleRect.height > 0.0f);
    CHECK(titleRect.x >= rootRect.x - 0.75f && titleRect.y >= rootRect.y - 0.75f);
    CHECK(titleRect.x + titleRect.width <= rootRect.x + rootRect.width + 0.75f);
    CHECK(titleRect.y + titleRect.height <= rootRect.y + rootRect.height + 0.75f);
    const float desktopIntroWidth = intro->GetArrangedRect().width;
    CHECK(NearF(desktopIntroWidth, 472.0f, 1.0f));
    const float desktopFormWidth = formCard->GetArrangedRect().width;
    CHECK(NearF(desktopFormWidth, 472.0f, 1.0f));

    // Hit testing on the host reaches the real child button, while empty dock
    // canvas belongs to the dock itself. No separate HWND participates.
    const Rect buttonRect = apply->GetArrangedRect();
    CHECK(buttonRect.width > 0.0f && buttonRect.height > 0.0f);
    CHECK(dock->HitTest(buttonRect.x + buttonRect.width * 0.5f,
                        buttonRect.y + buttonRect.height * 0.5f) == apply.get());
    CHECK(dock->HitTest(dockRect.x + 4.0f, dockRect.y + 4.0f) == dock.get());

    // Phone preset: only the embedded root viewport changes; the surrounding
    // designer window and dock keep their size while responsive rules reflow.
    runtime.SetEmbeddedViewport(390.0f, 720.0f);
    dock->InvalidateLayout();
    shell->InvalidateLayout();
    shell->Measure(Size(1000.0f, 800.0f));
    shell->Arrange(Rect(0.0f, 0.0f, 1000.0f, 800.0f));
    root->RefreshChildren();
    rootRect = root->GetArrangedRect();
    CHECK(NearF(rootRect.width, 390.0f));
    CHECK(NearF(rootRect.height, 720.0f));
    CHECK(NearF(rootRect.x, 305.0f));
    CHECK(NearF(rootRect.y, 62.0f));
    const float phoneIntroWidth = intro->GetArrangedRect().width;
    CHECK(NearF(phoneIntroWidth, 390.0f, 1.0f));
    CHECK(phoneIntroWidth < desktopIntroWidth);
    const Rect phoneButtonRect = apply->GetArrangedRect();
    CHECK(phoneButtonRect.width > 0.0f && phoneButtonRect.height > 0.0f);
    CHECK(phoneButtonRect.x >= rootRect.x - 0.75f);
    CHECK(phoneButtonRect.x + phoneButtonRect.width <= rootRect.x + rootRect.width + 0.75f);
    CHECK(dock->HitTest(phoneButtonRect.x + phoneButtonRect.width * 0.5f,
                        phoneButtonRect.y + phoneButtonRect.height * 0.5f) == apply.get());

    // Invalid JSON reports the error but never replaces the last good tree.
    const std::wstring invalid = L"{\"schema\":\"zufyui.ui.v1\",\"root\":{\"id\":\"bad\",\"type\":\"NotAControl\"}}";
    CHECK(!runtime.Load(std::wstring_view(invalid)));
    CHECK(runtime.Root() == root);
    CHECK(dock->GetContent() == root);
    CHECK(!runtime.Status().lastError.empty());

    // A valid keyed reload reuses the mounted root and controls, then restores
    // the selected embedded viewport size.
    zd::DesignerDocument edited = doc;
    const auto edit = edited.SetProperty(L"title", L"text", zd::StringValue(L"同窗实时更新"));
    CHECK(edit.ok);
    const std::wstring reload = zd::SerializeDocument(edited) + L"\n";
    CHECK(runtime.Load(std::wstring_view(reload)));
    CHECK(runtime.Root() == root);
    CHECK(dock->GetContent() == root);
    CHECK(runtime.Native<Label>(L"title") == titleLabel);
    CHECK(titleLabel->GetText() == L"同窗实时更新");
    runtime.SetEmbeddedViewport(960.0f, 680.0f);
    dock->RefreshChildren();
    shell->InvalidateLayout();
    shell->Measure(Size(1000.0f, 800.0f));
    shell->Arrange(Rect(0.0f, 0.0f, 1000.0f, 800.0f));
    root->RefreshChildren();
    CHECK(NearF(intro->GetArrangedRect().width, desktopIntroWidth, 1.0f));
}

} // namespace

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "designer2-catalog-responsive-sample", test_catalog_and_responsive_sample },
        { "designer2-parse-format-roundtrip", test_parse_format_and_roundtrip },
        { "designer2-properties-styles-bindings", test_properties_styles_commands_bindings },
        { "designer2-structure-reparent-undo", test_structure_reparent_undo_and_constraints },
        { "designer2-live-json-path", test_live_json_editor_path },
        { "designer2-files-runtime-export", test_files_and_runtime_export },
        { "designer2-registry-palette-coverage", test_every_registry_component_is_addable },
        { "designer2-preview-embedded-same-window", test_preview_dock_is_same_window_layout_host },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "designer2");
}
