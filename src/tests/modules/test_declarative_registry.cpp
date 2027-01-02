#include "test_pch.h"
#include "test_harness.h"
#include "ZufyUIDeclarative.h"
#include "ZufyUI/declarative/runtime/Registry.h"

#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <atomic>
#include <set>
#include <thread>
#include <string>

namespace zd = ZufyUI::decl;
namespace rt = ZufyUI::decl::runtime_detail;

static std::wstring Rw(const std::string& text) {
    return std::wstring(text.begin(), text.end());
}

static std::string Narrow(const wchar_t* text) {
    std::string out;
    for (; text && *text; ++text) out.push_back(static_cast<char>(*text));
    return out;
}

static bool Near(float a, float b, float tolerance = 0.01f) {
    return std::fabs(a - b) <= tolerance;
}

static std::wstring ExpectedNativeClass(const std::wstring& type) {
    if (type == L"Responsive") return L"ResponsiveBox";
    if (type == L"LayoutHost") return L"RuntimeLayoutHost";
    return type;
}

static void test_registry_manifest_integrity() {
    const auto& defs = rt::Components();
    CHECK(defs.size() == 86);

    const wchar_t* expected[] = {
        L"Responsive", L"ColumnBox", L"RowBox", L"GridLayout", L"LayoutHost", L"Card", L"PageHost", L"Page",
        L"ScrollViewer", L"Expander", L"SplitView", L"Drawer", L"ExpanderHeader", L"ScrollBar", L"Label",
        L"Button", L"SplitButton", L"TextBox", L"TextEdit", L"CheckBox", L"ToggleSwitch", L"Slider",
        L"RangeSlider", L"NumberBox", L"ProgressBar", L"ProgressRing", L"ComboBox", L"AutoCompleteBox",
        L"RadioButton", L"RadioGroup", L"DatePicker", L"TimePicker", L"DateTimePicker", L"DateRangePicker",
        L"Calendar", L"MenuBar", L"StatusBar", L"TabView", L"SettingsList", L"NavigationView", L"InfoBar",
        L"Notification", L"Breadcrumb", L"Badge", L"Tag", L"Pagination", L"SegmentedControl", L"Rating",
        L"Skeleton", L"FontIcon", L"SearchBox", L"ColorPicker", L"ColorPalette", L"HotKeyBox",
        L"ShortcutRecorder", L"TagInput", L"EmptyState", L"Stepper", L"ToastStack", L"ListView", L"TableView",
        L"TreeView", L"DataGrid", L"BarChart", L"LineChart", L"PieChart", L"LogViewer", L"CodeEditor",
        L"TerminalView", L"HexView", L"JsonViewer", L"MarkdownView", L"MarkdownEditor", L"ImageViewer",
        L"DockingManager", L"RibbonBar", L"DiagramCanvas", L"DrawSurface", L"HwndView", L"WebView",
        L"CaptionButton", L"TitleBar", L"DefaultTitleBar", L"FormField", L"PathPicker", L"FileDropZone"
    };
    CHECK(sizeof(expected) / sizeof(expected[0]) == defs.size());

    std::set<std::wstring> seen;
    std::set<std::wstring> expectedSet;
    for (const wchar_t* name : expected) expectedSet.emplace(name);
    int roots = 0;
    for (const auto& def : defs) {
        CHECK(def.type != nullptr && def.type[0] != 0);
        CHECK(def.group != nullptr && def.group[0] != 0);
        CHECK(def.create != nullptr);
        CHECK(seen.emplace(def.type).second);
        CHECK(expectedSet.contains(def.type));
        CHECK(rt::FindComponent(def.type) == &def);
        CHECK(rt::KnownComponent(def.type));
        if (def.root) ++roots;
        if (def.singleChild) CHECK(def.acceptsChildren);

        // Factories, CreateElement and RTTI must agree on the concrete native type.
        auto native = def.create();
        CHECK(native != nullptr);
        const char* raw = typeid(*native).name();
        const std::wstring decorated(raw, raw + std::strlen(raw));
        CHECK(decorated.ends_with(L"::" + ExpectedNativeClass(def.type)));

        auto created = rt::CreateElement(def.type);
        CHECK(created != nullptr);
        CHECK(typeid(*created) == typeid(*native));
    }
    CHECK(seen == expectedSet);
    CHECK(roots == 3);
    CHECK(rt::FindComponent(L"NoSuchControl") == nullptr);
    CHECK(!rt::KnownComponent(L"NoSuchControl"));
    bool threw = false;
    try { (void)rt::CreateElement(L"NoSuchControl"); } catch (const rt::RuntimeFailure&) { threw = true; }
    CHECK(threw);
    CHECK(rt::ComponentNames().size() == defs.size());
}

static void test_every_registered_type_through_json() {
    const auto& defs = rt::Components();
    Window window;
    zd::Runtime runtime(window);
    std::string document = "{\"schema\":\"zufyui.ui.v1\",\"root\":{\"id\":\"root\",\"type\":\"ColumnBox\",\"children\":[";
    bool first = true;
    for (const auto& def : defs) {
        if (def.root) continue;
        if (!first) document += ",";
        first = false;
        const std::string type = Narrow(def.type);
        document += "{\"id\":\"ui_" + type + "\",\"type\":\"" + type + "\"";
        if (def.singleChild) {
            document += ",\"children\":[{\"id\":\"ui_" + type + "_child\",\"type\":\"Label\",\"props\":{\"text\":\"Child\"}}]";
        }
        document += "}";
    }
    document += "]}}";
    CHECK(runtime.Load(Rw(document)));
    CHECK(runtime.LastError().empty());
    for (const auto& def : defs) {
        if (def.root) continue;
        const std::wstring id = std::wstring(L"ui_") + def.type;
        auto element = runtime.Find(id);
        CHECK(element != nullptr);
        if (element) {
            const char* raw = typeid(*element).name();
            const std::wstring decorated(raw, raw + std::strlen(raw));
            CHECK(decorated.ends_with(L"::" + ExpectedNativeClass(def.type)));
        }
    }

    // The three root-capable declarations must also load through their own documents.
    for (const wchar_t* rootType : { L"Responsive", L"ColumnBox", L"RowBox" }) {
        Window rootWindow;
        zd::Runtime roots(rootWindow);
        const std::string type = Narrow(rootType);
        const std::string single = "{\"schema\":\"zufyui.ui.v1\",\"root\":{\"id\":\"root\",\"type\":\"" + type + "\"}}";
        CHECK(roots.Load(Rw(single)));
        CHECK(roots.Find(L"root") != nullptr);
    }
}

static void test_all_types_are_composable_children() {
    using namespace ZufyUI;
    for (const auto& def : rt::Components()) {
        auto column = std::make_shared<ColumnBox>();
        auto columnChild = rt::CreateElement(def.type);
        column->AddChild(columnChild);
        column->RefreshChildren();
        CHECK(columnChild != nullptr);
        CHECK(column->GetChildren().size() == 1 && column->GetChildren()[0] == columnChild.get());

        auto row = std::make_shared<RowBox>();
        auto rowChild = rt::CreateElement(def.type);
        row->AddChild(rowChild);
        row->RefreshChildren();
        CHECK(rowChild != nullptr);
        CHECK(row->GetChildren().size() == 1 && row->GetChildren()[0] == rowChild.get());

        auto host = std::make_shared<rt::RuntimeLayoutHost>();
        auto hosted = rt::CreateElement(def.type);
        host->SetContent(hosted);
        CHECK(hosted != nullptr);
        CHECK(host.get() != hosted.get());
        CHECK(host->GetContent() == hosted);
        host->Measure(Size(640.0f, 480.0f));
        host->Arrange(Rect(0.0f, 0.0f, 640.0f, 480.0f));
    }
}

static void test_representative_properties_and_structured_data() {
    using namespace ZufyUI;
    Window window;
    zd::Runtime runtime(window);
    const std::string json = R"json({
      "schema":"zufyui.ui.v1",
      "root":{"id":"root","type":"ColumnBox","children":[
        {"id":"grid","type":"GridLayout","props":{"rows":2,"columns":3,"spacing":4,"columnGap":12,"rowGap":8}},
        {"id":"range","type":"RangeSlider","range":[0,200],"props":{"low":25,"high":75,"step":5,"snap":true}},
        {"id":"ring","type":"ProgressRing","props":{"value":0.6,"indeterminate":false,"accent":"#FF336699"}},
        {"id":"edit","type":"TextEdit","props":{"text":"line1\nline2","readOnly":true,"multiline":true,"showLineNumbers":true,"wrapMode":1,"tabSize":2,"placeholder":"type"}},
        {"id":"expander","type":"Expander","props":{"title":"Details","subtitle":"More","expanded":false}},
        {"id":"info","type":"InfoBar","props":{"message":"Careful","level":2,"closable":false}},
        {"id":"notice","type":"Notification","props":{"message":"Saved","level":1,"durationMs":60000}},
        {"id":"badge","type":"Badge","props":{"count":42}},
        {"id":"pages","type":"Pagination","props":{"pageCount":8,"page":3}},
        {"id":"rating","type":"Rating","props":{"value":4}},
        {"id":"segments","type":"SegmentedControl","props":{"items":["Day","Week"],"selectedIndex":1}},
        {"id":"radios","type":"RadioGroup","props":{"items":["One","Two"],"selectedIndex":1,"orientation":1}},
        {"id":"menubar","type":"MenuBar","props":{"items":["File","Edit","View"]}},
        {"id":"statusbar","type":"StatusBar","props":{"items":["Ready","Ln 1"]}},
        {"id":"tabs","type":"TabView","props":{"items":["One","Two"],"selectedIndex":1}},
        {"id":"list","type":"ListView","props":{"items":["Alpha","Beta"],"selectedIndex":1,"emptyText":"None"}},
        {"id":"table","type":"TableView","props":{"columns":["Name","Age"],"rows":[["Ada",36],["Lin",28]]}},
        {"id":"tree","type":"TreeView","props":{"headers":["Name","Kind"],"nodes":[
          {"title":"src","expanded":true,"children":[{"title":"main.cpp","expanded":false},{"title":"ui.h"}]},
          {"title":"README.md"}
        ]}},
        {"id":"datagrid","type":"DataGrid","props":{"columns":["Key","Value"],"rows":[["a",1],["b",2],["c",3]]}},
        {"id":"bars","type":"BarChart","props":{"categories":["A","B","C"],"values":[3,5,2],"valueMin":0,"valueMax":10,"showLegend":true}},
        {"id":"lines","type":"LineChart","props":{"categories":["A","B"],"series":[{"name":"Now","values":[1,4]},{"name":"Prev","values":[2,3]}],"smooth":true,"areaFill":true}},
        {"id":"pie","type":"PieChart","props":{"labels":["Red","Green","Blue"],"values":[2,3,5],"donut":0.5}},
        {"id":"log","type":"LogViewer","props":{"items":["boot","ready"]}},
        {"id":"code","type":"CodeEditor","props":{"text":"int main() { return 0; }","showLineNumbers":true}},
        {"id":"terminal","type":"TerminalView","props":{"text":"$ status\nok"}},
        {"id":"hex","type":"HexView","props":{"bytes":[65,66,67]}},
        {"id":"json","type":"JsonViewer","props":{"text":"{\"a\":[1,2]}"}},
        {"id":"markdown","type":"MarkdownEditor","props":{"text":"# Title\n\nBody"}},
        {"id":"diagram","type":"DiagramCanvas","props":{"nodes":[{"title":"A","x":8,"y":8},{"title":"B","x":180,"y":8}],"links":[[0,1]]}},
        {"id":"draw","type":"DrawSurface","props":{"shapes":[
          {"kind":"rect","x":4,"y":4,"width":120,"height":32,"color":"#FF336699"},
          {"kind":"ellipse","x":12,"y":44,"width":24,"height":24,"color":"#FFFFAA00"},
          {"kind":"text","x":44,"y":44,"width":100,"height":24,"text":"Hello","fontSize":14,"color":"#FF222222"}
        ]}},
        {"id":"split","type":"SplitView","props":{"orientation":1,"splitRatio":0.4,"firstText":"Left","secondText":"Right"}},
        {"id":"drawer","type":"Drawer","props":{"open":true,"side":1,"drawerMode":1,"panelSize":180,"modal":false}},
        {"id":"pickdate","type":"DatePicker","props":{"date":"2026-03-14"}},
        {"id":"picktime","type":"TimePicker","props":{"time":"09:30:15"}},
        {"id":"pickdatetime","type":"DateTimePicker","props":{"dateTime":"2026-03-14T09:30:15"}},
        {"id":"rangeDate","type":"DateRangePicker","props":{"startDate":"2026-03-01","endDate":"2026-03-14"}},
        {"id":"calendar","type":"Calendar","props":{"date":"2026-03-14"}},
        {"id":"palette","type":"ColorPalette","props":{"colors":["#FFFF0000","#FF00FF00","#FF0000FF"],"selectedIndex":1}},
        {"id":"picker","type":"ColorPicker","props":{"color":"#FF112233"}},
        {"id":"tags","type":"TagInput","props":{"items":["alpha","beta"]}},
        {"id":"settings","type":"SettingsList","props":{"items":["General","Privacy"],"subtitles":["Theme","Permissions"]}},
        {"id":"nav","type":"NavigationView","props":{"items":["Home","Settings"],"selectedIndex":1}},
        {"id":"toasts","type":"ToastStack","props":{"items":["Saved","Synced"]}},
        {"id":"empty","type":"EmptyState","props":{"title":"Nothing here","message":"Add an item","action":"Create"}},
        {"id":"form","type":"FormField","props":{"caption":"Email","helpText":"Required","placeholder":"name@example.com","text":"ada@example.com"}},
        {"id":"path","type":"PathPicker","props":{"path":"C:\\temp\\file.txt"}},
        {"id":"drop","type":"FileDropZone","props":{"text":"Drop","extensions":[".txt",".json"]}},
        {"id":"caption","type":"CaptionButton","props":{"kind":2}},
        {"id":"web","type":"WebView","props":{"fallback":"WebView2 pending"}}
      ]}
    })json";
    CHECK(runtime.Load(Rw(json)));
    if (!runtime.LastError().empty()) std::printf("registry props error: %ls\n", runtime.LastError().c_str());

    auto grid = runtime.Native<GridLayout>(L"grid");
    CHECK(grid && grid->GetRowCount() == 2 && grid->GetColumnCount() == 3);
    auto range = runtime.Native<RangeSlider>(L"range");
    CHECK(range && Near(range->GetLowValue(), 25.0f) && Near(range->GetHighValue(), 75.0f));
    CHECK(range && Near(range->GetStep(), 5.0f) && range->IsSnapToStep());
    auto ring = runtime.Native<ProgressRing>(L"ring");
    CHECK(ring && Near(ring->GetValue(), 0.6f) && !ring->IsIndeterminate());
    auto edit = runtime.Native<TextEdit>(L"edit");
    CHECK(edit && edit->GetText() == L"line1\nline2");
    CHECK(edit && edit->IsReadOnly() && edit->GetWrapMode() == TextEdit::WrapMode::WidgetWidth);
    auto expander = runtime.Native<Expander>(L"expander");
    CHECK(expander && !expander->IsExpanded());
    auto info = runtime.Native<InfoBar>(L"info");
    CHECK(info && info->GetText() == L"Careful" && info->Level() == InfoLevel::Warning && !info->IsClosable());
    auto notice = runtime.Native<Notification>(L"notice");
    CHECK(notice && notice->Count() == 1 && notice->Level() == InfoLevel::Success && notice->GetText() == L"Saved");
    auto badge = runtime.Native<Badge>(L"badge");
    CHECK(badge && badge->GetText() == L"42" && badge->IsVisible());
    auto pages = runtime.Native<Pagination>(L"pages");
    CHECK(pages && pages->CurrentPage() == 3);
    auto rating = runtime.Native<Rating>(L"rating");
    CHECK(rating && rating->GetValue() == 4);
    auto segments = runtime.Native<SegmentedControl>(L"segments");
    CHECK(segments && segments->Selected() == 1);
    auto radios = runtime.Native<RadioGroup>(L"radios");
    CHECK(radios && radios->GetItemCount() == 2 && radios->GetSelectedIndex() == 1);
    CHECK(radios && radios->GetOrientation() == RadioGroup::Orientation::Horizontal);
    auto menubar = runtime.Native<MenuBar>(L"menubar");
    CHECK(menubar && menubar->MenuCount() == 3);
    auto statusbar = runtime.Native<StatusBar>(L"statusbar");
    CHECK(statusbar && statusbar->PanelCount() == 2);
    auto tabs = runtime.Native<TabView>(L"tabs");
    CHECK(tabs && tabs->GetTabCount() == 2 && tabs->GetSelectedIndex() == 1 && tabs->GetTabTitle(0) == L"One");
    auto list = runtime.Native<ListView>(L"list");
    CHECK(list && list->GetItemCount() == 2 && list->GetSelectedIndex() == 1 && list->GetEmptyText() == L"None");
    auto table = runtime.Native<TableView>(L"table");
    CHECK(table && table->GetRowCount() == 2 && table->GetColumnCount() == 2);
    CHECK(table && table->GetItemText(0, 0) == L"Ada" && table->GetItemText(0, 1) == L"36");
    auto tree = runtime.Native<TreeView>(L"tree");
    CHECK(tree && tree->GetRootCount() == 2 && tree->GetTotalNodeCount() == 4);
    CHECK(tree && tree->GetNodeText(tree->GetRootAt(0), 0) == L"src" && tree->IsExpanded(tree->GetRootAt(0)));
    auto datagrid = runtime.Native<DataGrid>(L"datagrid");
    CHECK(datagrid && datagrid->GetRowCount() == 3 && datagrid->GetColumnCount() == 2 && datagrid->GetItemText(2, 0) == L"c");
    auto bars = runtime.Native<BarChart>(L"bars");
    CHECK(bars && bars->CategoryCount() == 3 && bars->SeriesCount() == 1 && bars->SeriesData()[0].values[1] == 5.0);
    auto lines = runtime.Native<LineChart>(L"lines");
    CHECK(lines && lines->CategoryCount() == 2 && lines->SeriesCount() == 2 && lines->SeriesData()[1].name == L"Prev");
    auto pie = runtime.Native<PieChart>(L"pie");
    CHECK(pie && pie->SliceCount() == 3 && Near(pie->GetZoom(), 1.0f));
    auto log = runtime.Native<LogViewer>(L"log");
    CHECK(log && log->Count() == 2 && log->GetItemText(0) == L"boot");
    auto code = runtime.Native<CodeEditor>(L"code");
    CHECK(code && code->GetText() == L"int main() { return 0; }");
    auto terminal = runtime.Native<TerminalView>(L"terminal");
    CHECK(terminal && terminal->GetText() == L"$ status\nok" && terminal->IsReadOnly());
    auto hex = runtime.Native<HexView>(L"hex");
    CHECK(hex && hex->GetItemCount() == 1);
    auto jsonView = runtime.Native<JsonViewer>(L"json");
    CHECK(jsonView && jsonView->GetRootCount() >= 1);
    auto markdown = runtime.Native<MarkdownEditor>(L"markdown");
    CHECK(markdown && markdown->GetMarkdown() == L"# Title\nBody" || markdown && markdown->GetMarkdown() == L"# Title\n\nBody");
    auto diagram = runtime.Native<DiagramCanvas>(L"diagram");
    CHECK(diagram && diagram->NodeCount() == 2 && diagram->EdgeCount() == 1);
    auto draw = runtime.Native<DrawSurface>(L"draw");
    CHECK(draw && draw->LayerCount() == 3);
    auto split = runtime.Native<SplitView>(L"split");
    CHECK(split && Near(split->GetSplitRatio(), 0.4f) && split->GetFirst() && split->GetSecond());
    auto drawer = runtime.Native<Drawer>(L"drawer");
    CHECK(drawer && drawer->IsOpen() && drawer->GetSide() == DrawerSide::Right && Near(drawer->GetPanelSize(), 180.0f));
    auto pickDate = runtime.Native<DatePicker>(L"pickdate");
    CHECK(pickDate && pickDate->GetDate().wYear == 2026 && pickDate->GetDate().wMonth == 3 && pickDate->GetDate().wDay == 14);
    auto pickTime = runtime.Native<TimePicker>(L"picktime");
    CHECK(pickTime && pickTime->GetTime().wHour == 9 && pickTime->GetTime().wMinute == 30 && pickTime->GetTime().wSecond == 15);
    auto pickDateTime = runtime.Native<DateTimePicker>(L"pickdatetime");
    CHECK(pickDateTime && pickDateTime->GetValue().wYear == 2026 && pickDateTime->GetValue().wHour == 9 && pickDateTime->GetValue().wSecond == 15);
    auto dateRange = runtime.Native<DateRangePicker>(L"rangeDate");
    CHECK(dateRange && dateRange->GetRange().first.wDay == 1 && dateRange->GetRange().second.wDay == 14);
    auto calendar = runtime.Native<Calendar>(L"calendar");
    CHECK(calendar && calendar->GetDate().wMonth == 3 && calendar->GetDate().wDay == 14);
    auto palette = runtime.Native<ColorPalette>(L"palette");
    CHECK(palette && palette->Selected() == 1);
    auto picker = runtime.Native<ColorPicker>(L"picker");
    CHECK(picker && picker->GetHex() == L"#112233FF");
    auto tags = runtime.Native<TagInput>(L"tags");
    CHECK(tags && tags->GetTags().size() == 2 && tags->GetTags()[1] == L"beta");
    auto settings = runtime.Native<SettingsList>(L"settings");
    CHECK(settings && settings->RowCount() == 2);
    auto nav = runtime.Native<NavigationView>(L"nav");
    CHECK(nav && nav->PageCount() == 2 && nav->Selected() == 1);
    auto toasts = runtime.Native<ToastStack>(L"toasts");
    CHECK(toasts && toasts->Count() == 2);
    auto empty = runtime.Native<EmptyState>(L"empty");
    CHECK(empty && empty->GetChildren().size() == 3);
    auto form = runtime.Native<FormField>(L"form");
    CHECK(form && form->GetEditor()->GetText() == L"ada@example.com");
    auto path = runtime.Native<PathPicker>(L"path");
    CHECK(path && path->GetPath() == L"C:\\temp\\file.txt");
    auto drop = runtime.Native<FileDropZone>(L"drop");
    CHECK(drop && drop->GetText() == L"Drop");
    auto caption = runtime.Native<CaptionButton>(L"caption");
    CHECK(caption && caption->GetKind() == CaptionButton::Kind::Close);

    // Append-only composite controls must be recreated when their item list is
    // edited; a stale reused object would keep showing the old entries.
    const std::string edited = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
      {"id":"radios","type":"RadioGroup","props":{"items":["Uno","Dos","Tres"],"selectedIndex":2}},
      {"id":"menubar","type":"MenuBar","props":{"items":["File","Help"]}},
      {"id":"statusbar","type":"StatusBar","props":{"items":["Busy"]}}
    ]}})json";
    CHECK(runtime.Apply(Rw(edited)));
    auto editedRadios = runtime.Native<RadioGroup>(L"radios");
    auto editedMenu = runtime.Native<MenuBar>(L"menubar");
    auto editedStatus = runtime.Native<StatusBar>(L"statusbar");
    CHECK(editedRadios && editedRadios != radios && editedRadios->GetItemCount() == 3 && editedRadios->GetSelectedIndex() == 2);
    CHECK(editedMenu && editedMenu != menubar && editedMenu->MenuCount() == 2);
    CHECK(editedStatus && editedStatus != statusbar && editedStatus->PanelCount() == 1);
}

static void test_in_place_property_reset_for_new_controls() {
    Window window;
    zd::Runtime runtime(window);
    const std::string first = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
      {"id":"ring","type":"ProgressRing","props":{"value":0.75,"indeterminate":true}},
      {"id":"expander","type":"Expander","props":{"title":"Details","subtitle":"More","expanded":false}},
      {"id":"stats","type":"TableView","props":{"columns":["A"],"rows":[["one"]]}}
    ]}})json";
    CHECK(runtime.Load(Rw(first)));
    auto ring = runtime.Native<ProgressRing>(L"ring");
    auto expander = runtime.Native<Expander>(L"expander");
    auto table = runtime.Native<TableView>(L"stats");
    CHECK(ring && expander && table);
    CHECK(ring && Near(ring->GetValue(), 0.75f) && ring->IsIndeterminate());
    CHECK(expander && !expander->IsExpanded());
    CHECK(table && table->GetRowCount() == 1);

    const std::string second = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
      {"id":"ring","type":"ProgressRing","props":{}},
      {"id":"expander","type":"Expander","props":{}},
      {"id":"stats","type":"TableView","props":{}}
    ]}})json";
    CHECK(runtime.Apply(Rw(second)));
    CHECK(runtime.Native<ProgressRing>(L"ring") == ring);
    CHECK(ring && Near(ring->GetValue(), 0.0f) && !ring->IsIndeterminate());
    CHECK(expander && expander->IsExpanded());
    CHECK(table && table->GetRowCount() == 0 && table->GetColumnCount() == 0);
}

static void test_strict_schema_and_structured_bounds() {
    auto rejects = [](const std::string& json) {
        Window window;
        zd::Runtime runtime(window);
        return !runtime.Load(Rw(json)) && !runtime.LastError().empty();
    };
    CHECK(rejects(R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"x","type":"Label","props":{"selectedIndex":1}}]}})json"));
    CHECK(rejects(R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"x","type":"SegmentedControl","props":{"items":[1,2,3]}}]}})json"));
    CHECK(rejects(R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"x","type":"Calendar","props":{"date":"2026-13-40"}}]}})json"));
    CHECK(rejects(R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"x","type":"RangeSlider","props":{"low":80,"high":20}}]}})json"));
    CHECK(rejects(R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"x","type":"TableView","props":{"rows":{"not":"an array"}}}]}})json"));
    CHECK(rejects(R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"x","type":"DrawSurface","props":{"shapes":[{"kind":"unknown"}]}}]}})json"));
    CHECK(rejects(R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"x","type":"PieChart","props":{"labels":["a","b"],"values":[1]}}]}})json"));
}


class StudioGauge final : public ZufyUI::UIElement {
public:
    inline static std::atomic<int> mounted{ 0 };
    inline static std::atomic<int> unmounted{ 0 };
    ZufyUI::ZSignal<float> ValueChanged;
    void SetValue(float value) { value_ = value; ValueChanged(value); }
    void SetLevel(float value) { value_ = value; ValueChanged(value); }
    void SetStrictLevel(float value) {
        if (value == 999.0f) throw zd::runtime_detail::RuntimeFailure(L"StudioGauge rejected strictLevel 999");
        value_ = value; ValueChanged(value);
    }
    void SetCaption(std::wstring value) { caption_ = std::move(value); }
    float GetValue() const { return value_; }
    const std::wstring& GetCaption() const { return caption_; }
    std::wstring_view GetStyleControlType() const override { return L"StudioGauge"; }
    ZufyUI::Size MeasureOverride(const ZufyUI::Size&) override { return { 140.0f, 24.0f }; }
    void Draw(ID2D1RenderTarget*) override {}
private:
    float value_ = 0.0f;
    std::wstring caption_ = L"Gauge";
};

class StudioPanel final : public ZufyUI::ColumnBox {
public:
    std::wstring_view GetStyleControlType() const override { return L"StudioPanel"; }
};

static bool HasRuntimeDiagnostic(const zd::Runtime& runtime, const std::wstring& code) {
    for (const auto& diagnostic : runtime.Diagnostics()) {
        if (diagnostic.code == code) return true;
    }
    return false;
}

static void test_public_component_registration_end_to_end() {
    using namespace ZufyUI::decl;
    StudioGauge::mounted.store(0);
    StudioGauge::unmounted.store(0);
    {
        auto gaugeBuilder = RegisterComponent<StudioGauge>(L"StudioGauge", [] { return std::make_shared<StudioGauge>(); })
            .Group(L"thirdparty")
            .Property<float>(L"value", &StudioGauge::SetValue, { L"number", 0.0f, 100.0f }, &StudioGauge::GetValue)
            .Property<float>(L"strictLevel", &StudioGauge::SetStrictLevel, { L"number", 0.0f, 1000.0f }, &StudioGauge::GetValue)
            .Property<std::wstring>(L"caption", &StudioGauge::SetCaption, { L"string", 0, 512 }, &StudioGauge::GetCaption)
            .Event(L"valueChanged", &StudioGauge::ValueChanged)
            .Lifecycle([](StudioGauge&) { StudioGauge::mounted.fetch_add(1); },
                       [](StudioGauge&) { StudioGauge::unmounted.fetch_add(1); })
            .Commit();
        auto panelToken = RegisterComponent<StudioPanel>(L"StudioPanel", [] { return std::make_shared<StudioPanel>(); })
            .Group(L"thirdparty")
            .Property<float>(L"spacing", &StudioPanel::SetSpacing, { L"number", 0.0f, 64.0f })
            .Children(ChildPolicy::Many,
                [](StudioPanel& target, const ComponentElement& child, std::size_t) { target.AddChild(child); },
                [](StudioPanel& target) { target.ClearChildren(); })
            .Commit();
        auto gaugeToken = std::move(gaugeBuilder);

        CHECK(rt::KnownComponent(L"StudioGauge"));
        CHECK(rt::KnownComponent(L"StudioPanel"));
        CHECK(rt::FindComponent(L"StudioGauge") != nullptr && rt::FindComponent(L"StudioGauge")->builtin == false);

        bool duplicateRejected = false;
        try {
            auto duplicate = RegisterComponent<StudioGauge>(L"StudioGauge").Group(L"thirdparty").Commit();
            (void)duplicate;
        } catch (const rt::RuntimeFailure&) {
            duplicateRejected = true;
        }
        CHECK(duplicateRejected);

        const std::string first = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"panel","type":"StudioPanel","props":{"spacing":7},"children":[
            {"id":"gauge","type":"StudioGauge","props":{"value":12.5,"caption":"RPM"},"events":{"valueChanged":"gaugeChanged"}}
          ]}
        ]}})json";
        const std::string second = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"panel","type":"StudioPanel","props":{"spacing":7},"children":[
            {"id":"gauge","type":"StudioGauge","props":{"value":42,"caption":"Speed"},"events":{"valueChanged":"gaugeChanged"}}
          ]}
        ]}})json";
        const std::string removed = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"panel","type":"StudioPanel","props":{"spacing":7},"children":[
            {"id":"gauge","type":"StudioGauge","props":{"caption":"No value"},"events":{"valueChanged":"gaugeChanged"}}
          ]}
        ]}})json";
        const std::string overridden = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
          {"id":"panel","type":"StudioPanel","props":{"spacing":7},"children":[
            {"id":"gauge","type":"StudioGauge","props":{"level":65},"events":{"valueChanged":"gaugeChanged"}}
          ]}
        ]}})json";
        {
            Window window;
            zd::Runtime runtime(window);
            int calls = 0;
            double observed = -1.0;
            std::wstring eventId, eventType, eventName, commandName;
            runtime.Action(L"gaugeChanged", [&](const zd::EventContext& event) {
                ++calls;
                observed = event.number.value_or(-1.0);
                eventId = event.id;
                eventType = event.type;
                eventName = event.event;
                commandName = event.command;
                runtime.Model().Text(L"lastGauge")->Set(eventId + L":" + std::to_wstring(static_cast<int>(observed)));
            });
            runtime.Model().Text(L"lastGauge")->Set(L"none");
            CHECK(runtime.Load(Rw(first)));
            CHECK(runtime.LastError().empty());
            if (!runtime.LastError().empty()) {
            }
            CHECK(runtime.Diagnostics().empty());
            auto panel = runtime.Native<StudioPanel>(L"panel");
            auto gauge = runtime.Native<StudioGauge>(L"gauge");
            if (!panel || !gauge) return;
            CHECK(panel != nullptr && gauge != nullptr);
            CHECK(panel && panel->GetChildren().size() == 1 && panel->GetChildren().front() == gauge.get());
            CHECK(gauge && Near(gauge->GetValue(), 12.5f) && gauge->GetCaption() == L"RPM");
            CHECK(StudioGauge::mounted.load() == 1 && StudioGauge::unmounted.load() == 0);
            CHECK(calls == 0);

            gauge->SetValue(77.5f);
            CHECK(calls == 1 && std::fabs(observed - 77.5) < 0.001);
            CHECK(eventId == L"gauge" && eventType == L"StudioGauge" &&
                  eventName == L"valueChanged" && commandName == L"gaugeChanged");
            CHECK(runtime.Model().Text(L"lastGauge")->Get() == L"gauge:77");

            CHECK(runtime.Apply(Rw(second)));
            CHECK(runtime.Native<StudioGauge>(L"gauge") == gauge);
            CHECK(gauge && Near(gauge->GetValue(), 42.0f) && gauge->GetCaption() == L"Speed");
            CHECK(StudioGauge::mounted.load() == 1 && StudioGauge::unmounted.load() == 0);
            CHECK(calls == 1);

            // Commit-phase failures on reused custom controls roll back to a
            // fresh instance of the last good document with bindings restored.
            const std::string failing = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
              {"id":"panel","type":"StudioPanel","props":{"spacing":7},"children":[
                {"id":"gauge","type":"StudioGauge","props":{"value":43,"caption":"Should Roll Back","strictLevel":999},"events":{"valueChanged":"gaugeChanged"}}
              ]}
            ]}})json";
            CHECK(!runtime.Apply(Rw(failing.c_str())));
            CHECK(runtime.LastError().find(L"rejected strictLevel 999") != std::wstring::npos);
            auto rolledBack = runtime.Native<StudioGauge>(L"gauge");
            CHECK(rolledBack && rolledBack != gauge);
            if (rolledBack) {
                CHECK(Near(rolledBack->GetValue(), 42.0f) && rolledBack->GetCaption() == L"Speed");
                rolledBack->SetValue(55.0f);
                CHECK(calls == 2 && std::fabs(observed - 55.0) < 0.001);
            }
            gauge = rolledBack;

            CHECK(runtime.Apply(Rw(removed)));
            auto rebuilt = runtime.Native<StudioGauge>(L"gauge");
            CHECK(rebuilt != nullptr && rebuilt != gauge);
            CHECK(rebuilt && Near(rebuilt->GetValue(), 0.0f) && rebuilt->GetCaption() == L"No value");
            CHECK(StudioGauge::unmounted.load() == 2 && StudioGauge::mounted.load() == 3);
            gauge = rebuilt;

            // A scoped registration can replace a third-party generation; definition identity forces rebind.
            auto overrideToken = RegisterComponent<StudioGauge>(L"StudioGauge", [] { return std::make_shared<StudioGauge>(); })
                .Group(L"thirdparty-v2")
                .Property<float>(L"level", &StudioGauge::SetLevel, { L"number", 0.0f, 100.0f }, &StudioGauge::GetValue)
                .Event(L"valueChanged", &StudioGauge::ValueChanged)
                .Lifecycle([](StudioGauge&) { StudioGauge::mounted.fetch_add(1); },
                           [](StudioGauge&) { StudioGauge::unmounted.fetch_add(1); })
                .Commit(RegistrationMode::ScopedOverride);
            CHECK(rt::FindComponent(L"StudioGauge")->group != nullptr);
            CHECK(runtime.Apply(Rw(overridden)));
            auto over = runtime.Native<StudioGauge>(L"gauge");
            CHECK(over != nullptr && over != gauge && Near(over->GetValue(), 65.0f));
            over->SetValue(80.0f);
            CHECK(calls == 3 && std::fabs(observed - 80.0) < 0.001);
            overrideToken.Reset();
            CHECK(rt::FindComponent(L"StudioGauge") != nullptr);

            // Returning to the original definition intentionally creates a fresh instance and reattaches events.
            CHECK(runtime.Apply(Rw(first)));
            auto restored = runtime.Native<StudioGauge>(L"gauge");
            CHECK(restored != nullptr && restored != over && Near(restored->GetValue(), 12.5f));
            restored->SetValue(3.0f);
            CHECK(calls == 4 && std::fabs(observed - 3.0) < 0.001);

            // Registered Property adapters participate in generic one-way
            // ViewModel bindings without hard-coded builtin branches.
            runtime.Model().Number(L"boundLevel")->Set(66.0f);
            const std::string bound = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
              {"id":"panel","type":"StudioPanel","props":{"spacing":7},"children":[
                {"id":"gauge","type":"StudioGauge","bind":{"strictLevel":"boundLevel"},"events":{"valueChanged":"gaugeChanged"}}
              ]}
            ]}})json";
            CHECK(runtime.Apply(Rw(bound.c_str())));
            auto boundGauge = runtime.Native<StudioGauge>(L"gauge");
            CHECK(boundGauge && Near(boundGauge->GetValue(), 66.0f));
            runtime.Model().Number(L"boundLevel")->Set(67.0f);
            CHECK(boundGauge && Near(boundGauge->GetValue(), 67.0f));
            CHECK(calls == 5 && std::fabs(observed - 67.0) < 0.001);
        }
        CHECK(StudioGauge::mounted.load() == StudioGauge::unmounted.load());

        // Unknown commands are reported instead of silently looking wired.
        {
            Window window;
            zd::Runtime probe(window);
            const std::string dangling = R"json({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[
              {"id":"g","type":"StudioGauge","events":{"valueChanged":"notRegistered"}}
            ]}})json";
            CHECK(probe.Load(Rw(dangling)));
            CHECK(HasRuntimeDiagnostic(probe, L"D_UNBOUND_COMMAND"));
        }
        CHECK(StudioGauge::mounted.load() == StudioGauge::unmounted.load());

        gaugeToken.Reset();
        panelToken.Reset();
        CHECK(!rt::KnownComponent(L"StudioGauge"));
        CHECK(!rt::KnownComponent(L"StudioPanel"));
    }

    // Concurrent registration and snapshot readers exercise the registry synchronization.
    constexpr int threadCount = 6;
    std::vector<zd::RegistrationToken> tokens(static_cast<std::size_t>(threadCount));
    std::atomic<bool> finished{ false };
    std::thread reader([&]() {
        while (!finished.load(std::memory_order_acquire)) (void)rt::ComponentNames();
    });
    std::vector<std::thread> writers;
    for (int i = 0; i < threadCount; ++i) {
        writers.emplace_back([&, i]() {
            tokens[static_cast<std::size_t>(i)] = RegisterComponent<StudioGauge>(
                L"StudioThreadGauge" + std::to_wstring(i), [] { return std::make_shared<StudioGauge>(); })
                .Group(L"thread-test").Commit();
        });
    }
    for (auto& writer : writers) writer.join();
    finished.store(true, std::memory_order_release);
    reader.join();
    for (int i = 0; i < threadCount; ++i) CHECK(rt::KnownComponent(L"StudioThreadGauge" + std::to_wstring(i)));
    tokens.clear();
    for (int i = 0; i < threadCount; ++i) CHECK(!rt::KnownComponent(L"StudioThreadGauge" + std::to_wstring(i)));
    CHECK(rt::Components().size() == 86);
}

static void test_randomized_runtime_properties_reload_and_actions() {
    using namespace ZufyUI::decl;
    std::mt19937 rng(0x5A17u);
    Window window;
    Runtime runtime(window);
    int clicks = 0;
    double lastNumber = 0.0;
    std::wstring lastCommand;
    runtime.Action(L"randomClick", [&](const EventContext& e) { ++clicks; lastCommand = e.command; });
    runtime.Action(L"randomSlide", [&](const EventContext& e) {
        lastNumber = e.number.value_or(-1.0); lastCommand = e.command;
    });
    auto document = [&](int seed, float slide) {
        std::string s = "{\"schema\":\"zufyui.ui.v1\",\"root\":{\"id\":\"root\",\"type\":\"ColumnBox\",\"props\":{\"spacing\":8},\"children\":[";
        for (int i = 0; i < 16; ++i) {
            if (i) s += ',';
            const std::string id = "n" + std::to_string(i);
            const std::string text = "Node " + std::to_string((i + seed) % 7);
            if (i % 4 == 0) s += "{\"id\":\"" + id + "\",\"type\":\"Slider\",\"range\":[0,100],\"props\":{\"value\":" + std::to_string(slide) + ",\"step\":1},\"events\":{\"valueChanged\":\"randomSlide\"}}";
            else if (i % 4 == 1) s += "{\"id\":\"" + id + "\",\"type\":\"Button\",\"props\":{\"text\":\"" + text + "\"},\"command\":\"randomClick\"}";
            else if (i % 4 == 2) s += "{\"id\":\"" + id + "\",\"type\":\"Label\",\"props\":{\"text\":\"" + text + "\"}}";
            else s += "{\"id\":\"" + id + "\",\"type\":\"CheckBox\",\"props\":{\"label\":\"" + text + "\"}}";
        }
        s += "]}}";
        return s;
    };
    const std::string valid = document(3, 25.0f);
    CHECK(runtime.Load(Rw(valid)));
    auto slider = runtime.Native<ZufyUI::Slider>(L"n0");
    auto button = runtime.Native<ZufyUI::Button>(L"n1");
    CHECK(slider && button);
    for (int iteration = 0; iteration < 60; ++iteration) {
        const float value = static_cast<float>(rng() % 101u);
        CHECK(runtime.Apply(Rw(document(iteration, value))));
        CHECK(runtime.Native<ZufyUI::Slider>(L"n0") == slider);
        CHECK(slider && Near(slider->GetValue(), value));
        CHECK(runtime.Diagnostics().empty());
    }
    for (int iteration = 0; iteration < 80; ++iteration) {
        const float value = static_cast<float>(rng() % 101u);
        slider->SetValue(value);
        CHECK(std::fabs(lastNumber - slider->GetValue()) <= 0.001);
        CHECK(lastCommand == L"randomSlide");
        button->AccessibilityInvoke();
        CHECK(lastCommand == L"randomClick");
    }
    const int deterministicClicks = clicks;
    CHECK(deterministicClicks >= 80);
    // Byte-level mutation fuzzing: malformed snapshots must be rejected cleanly
    // without destroying the previously committed tree.
    uint64_t committedRevision = runtime.Revision();
    auto committedButton = runtime.Native<ZufyUI::Button>(L"n1");
    std::string alphabet = "{}[]\":,0123456789abcdefghijklmnopqrstuvwxyz-_.";
    int accepted = 0, rejected = 0;
    for (int iteration = 0; iteration < 400; ++iteration) {
        std::string mutated = valid;
        const int edits = 1 + static_cast<int>(rng() % 4);
        for (int e = 0; e < edits && !mutated.empty(); ++e) {
            const size_t pos = static_cast<size_t>(rng()) % mutated.size();
            switch (rng() % 3) {
            case 0: mutated.erase(pos, 1); break;
            case 1: mutated[pos] = alphabet[static_cast<size_t>(rng()) % alphabet.size()]; break;
            default: mutated.insert(mutated.begin() + static_cast<ptrdiff_t>(pos), alphabet[static_cast<size_t>(rng()) % alphabet.size()]); break;
            }
        }
        if (runtime.Load(Rw(mutated))) {
            ++accepted;
            if (auto live = runtime.Native<ZufyUI::Button>(L"n1")) {
                committedRevision = runtime.Revision();
                committedButton = live;
            } else {
                CHECK(runtime.Load(Rw(valid)));
                committedRevision = runtime.Revision();
                committedButton = runtime.Native<ZufyUI::Button>(L"n1");
            }
        } else {
            ++rejected;
            CHECK(!runtime.LastError().empty());
            CHECK(runtime.Revision() == committedRevision);
            CHECK(runtime.Native<ZufyUI::Button>(L"n1") == committedButton);
        }
    }
    CHECK(rejected > 0);
    // Performance smoke: hot-path property indexing + repeated keyed Apply must
    // stay comfortably below a generous CI ceiling.
    const auto started = std::chrono::steady_clock::now();
    for (int iteration = 0; iteration < 250; ++iteration)
        CHECK(runtime.Apply(Rw(document(iteration, static_cast<float>(iteration % 101)))));
    for (int iteration = 0; iteration < 20000; ++iteration)
        runtime.Model().Number(L"bench")->Set(static_cast<float>(iteration));
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - started).count();
    CHECK(elapsed < 10000);
}

static void test_declarative_view_columns() {
    Window window;
    zd::Runtime runtime(window);
    CHECK(runtime.Load(LR"json({"schema":"zufyui.ui.v1","root":{"type":"ColumnBox","id":"root","children":[
        {"id":"t","type":"TreeView","props":{"stretchLastColumn":false,"headers":["File","Type"],"nodes":[
            {"text":"src","expanded":true,"children":[{"columns":["a.cpp","C++","12 KB"]}]}]}},
        {"id":"v","type":"TableView","props":{"stretchLastColumn":false}},
        {"id":"q","type":"SearchBox","props":{"placeholder":"Search nodes"}},
        {"id":"g","type":"DataGrid","props":{"stretchLastColumn":false}}
    ]}})json"));
    auto q = runtime.Native<SearchBox>(L"q");
    CHECK(q && q->GetPlaceholder() == L"Search nodes");
    auto t = runtime.Native<TreeView>(L"t");
    auto v = runtime.Native<TableView>(L"v");
    auto g = runtime.Native<DataGrid>(L"g");
    CHECK(t && !t->GetStretchLastColumn() && t->GetColumnCount() == 3);
    CHECK(t && t->GetRootAt(0) && !t->GetRootAt(0)->children.empty() &&
        t->GetNodeText(t->GetRootAt(0)->children.front(), 2) == L"12 KB");
    CHECK(v && !v->GetStretchLastColumn() && g && !g->GetStretchLastColumn());
    CHECK(runtime.Apply(LR"json({"schema":"zufyui.ui.v1","root":{"type":"ColumnBox","id":"root","children":[
        {"id":"t","type":"TreeView","props":{"nodes":["plain"]}},
        {"id":"v","type":"TableView"},{"id":"q","type":"SearchBox"},{"id":"g","type":"DataGrid"}
    ]}})json"));
    t = runtime.Native<TreeView>(L"t");
    CHECK(t && t->GetColumnCount() == 1 && t->GetStretchLastColumn());
    CHECK(q && runtime.Native<SearchBox>(L"q") == q && q->GetPlaceholder() == SearchBox().GetPlaceholder());
    CHECK(v && runtime.Native<TableView>(L"v") == v && v->GetStretchLastColumn());
    CHECK(g && runtime.Native<DataGrid>(L"g") == g && g->GetStretchLastColumn());
}

static void test_declarative_reload_boundaries() {
    Window window;
    CHECK(window.Create(480, 320, L"reload-boundaries"));
    zd::Runtime runtime(window);
    const auto tableDoc = [](std::wstring props) {
        return LR"({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"v","type":"TableView","props":{)"
            + props + L"}}]}}";
    };
    std::wstring tall = LR"("headers":["old"],"gridVisible":false,"headerVisible":false,"alternatingRows":true,"rows":[[0])";
    for (int i = 1; i < 1024; ++i) tall += L",[1]";
    CHECK(runtime.Load(tableDoc(tall + L"]")));
    auto table = runtime.Native<TableView>(L"v");
    CHECK(table && table->GetRowCount() == 1024 && !table->IsHeaderVisible() &&
        !table->IsGridVisible() && table->GetAlternatingRowColors());
    if (!table) return;

    // Observe the live matrix during replacement. The previous row count must
    // never be expanded to the new column count, even temporarily.
    bool oversized = false;
    table->SetFilter([&](int) {
        oversized |= table->GetRowCount() > 1 && table->GetColumnCount() > 1;
        return true;
    });
    std::wstring wide = LR"("rows":[[0)";
    for (int i = 1; i < 512; ++i) wide += L",1";
    CHECK(runtime.Apply(tableDoc(wide + L"]]")));
    table->ClearFilter();
    CHECK(!oversized && runtime.Native<TableView>(L"v") == table);
    CHECK(table->GetColumnCount() == 512 && table->GetRowCount() == 1);
    CHECK(table->GetHeaderLabel(0).empty() && table->GetItemText(0, 511) == L"1");
    CHECK(table->IsHeaderVisible() && table->IsGridVisible() && !table->GetAlternatingRowColors());

    table->SetFilter([raw = table.get()](int i) { return raw->GetItemText(i, 0) == L"show"; });
    CHECK(table->VisibleCount() == 0);
    table->BeginUpdate();
    table->SetItem(0, 0, L"show");
    table->EndUpdate();
    CHECK(table->VisibleCount() == 1);
    table->SetItem(0, 0, L"hide");
    CHECK(table->VisibleCount() == 0);
    table->ClearFilter();

    table->SetAutoColumnWidth(true);
    table->Arrange(Rect(0, 0, 480, 320));
    const float narrow = table->GetColumnWidth(0);
    table->SetHeaderLabel(0, L"Service response time in milliseconds");
    CHECK(table->GetColumnWidth(0) > narrow);
    table->SetHorizontalHeaderLabels({});
    CHECK(Near(table->GetColumnWidth(0), narrow));

    namespace fs = std::filesystem;
    const auto cwd = fs::current_path();
    const auto dir = cwd / L"temp" / (L"zufyui-reload-" + std::to_wstring(GetCurrentProcessId()));
    fs::create_directories(dir);
    const auto icon = cwd / L"src" / L"ZufyUIDeclarativeDemo" / L"ui" / L"assets" / L"app-icon.png";
    fs::copy_file(icon, dir / L"icon.png", fs::copy_options::overwrite_existing);
    std::ofstream(dir / L"entry.json") << R"({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"icon","type":"Label","props":{"src":"icon.png"}}]}})";
    {
        struct RestoreCwd {
            fs::path old;
            ~RestoreCwd() { std::error_code ec; fs::current_path(old, ec); }
        } restore{cwd};
        fs::current_path(dir);
        CHECK(runtime.Watch(L"entry.json"));
        CHECK(runtime.EntryPath() == dir / L"entry.json");
        auto label = runtime.Native<Label>(L"icon");
        CHECK(label && label->GetImage() && !label->GetImage()->IsNull());
        CHECK(runtime.LoadFile(dir / L"." / L"entry.json"));
        CHECK(label && runtime.Native<Label>(L"icon") == label);
        CHECK(runtime.IsWatching());
        CHECK(runtime.Apply(tableDoc(LR"("rows":[[1]])")));
        CHECK(!runtime.IsWatching() && runtime.EntryPath().empty());
    }
    fs::remove(dir / L"entry.json");
    fs::remove(dir / L"icon.png");
    fs::remove(dir);
}

static void declarative_registry() {
    test_registry_manifest_integrity();
    test_every_registered_type_through_json();
    test_all_types_are_composable_children();
    test_representative_properties_and_structured_data();
    test_in_place_property_reset_for_new_controls();
    test_strict_schema_and_structured_bounds();
    test_public_component_registration_end_to_end();
    test_randomized_runtime_properties_reload_and_actions();
}

static const ztest::TestSuite kSuites[] = {
    { "declarative-reload-boundaries", &test_declarative_reload_boundaries },
    { "declarative-view-columns", &test_declarative_view_columns },
    { "declarative_registry", &declarative_registry },
};

int main(int argc, char** argv) {
    return ztest::RunSuites(argc, argv, kSuites, sizeof(kSuites) / sizeof(kSuites[0]), "declarative_registry");
}
