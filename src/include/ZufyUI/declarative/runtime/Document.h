#pragma once
// Strict zufyui.ui.v1 parser/validator. The accepted schema follows the
// community declarative runtime; official-only gaps are recorded as explicit
// degradation diagnostics or rejected with a concrete unsupported-feature
// error rather than silently ignored.

#include "ZufyUI/declarative/runtime/Json.h"
#include "ZufyUI/declarative/runtime/Responsive.h"
#include "ZufyUI/declarative/runtime/Registry.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cwchar>
#include <functional>
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ZufyUI::decl::runtime_detail {

struct PropertyDef {
    const wchar_t* key;
    const wchar_t* types;
    const wchar_t* kind;
    float low;
    float high;
};

inline const PropertyDef* FindProperty(const Str& type, const Str& key) {
    static const PropertyDef fields[] = {
        { L"width", L"*", L"number", 0, 16384 },
        { L"height", L"*", L"number", 0, 16384 },
        { L"minWidth", L"*", L"number", 0, 16384 },
        { L"minHeight", L"*", L"number", 0, 16384 },
        { L"maxWidth", L"*", L"number", 0, 16384 },
        { L"maxHeight", L"*", L"number", 0, 16384 },
        { L"weightX", L"*", L"number", 0, 1024 },
        { L"weightY", L"*", L"number", 0, 1024 },
        { L"fillWidth", L"*", L"boolean", 0, 1 },
        { L"fillHeight", L"*", L"boolean", 0, 1 },
        { L"visible", L"*", L"boolean", 0, 1 },
        { L"enabled", L"*", L"boolean", 0, 1 },
        { L"margin", L"*", L"edges", -4096, 4096 },
        { L"tooltip", L"*", L"string", 0, 4096 },
        { L"fontSize", L"*", L"number", 1, 512 },
        { L"fontWeight", L"*", L"integer", 1, 999 },
        { L"fontFamily", L"*", L"string", 1, 128 },
        { L"spacing", L"ColumnBox|RowBox|GridLayout", L"number", 0, 2048 },
        { L"crossAlign", L"ColumnBox|RowBox", L"integer", 0, 3 },
        { L"justify", L"ColumnBox|RowBox", L"integer", 0, 4 },
        { L"padding", L"Card|Page|Button", L"number", 0, 2048 },
        // GridLayout uses numeric counts while TableView/DataGrid use a header
        // label list. Component-aware lookup keeps both contracts strict.
        { L"rows", L"GridLayout", L"integer", 1, 1024 },
        { L"columns", L"GridLayout", L"integer", 1, 1024 },
        { L"rows", L"TableView|DataGrid", L"json", 0, 0 },
        { L"columns", L"TableView|DataGrid", L"stringList", 0, 4096 },
        { L"rowGap", L"GridLayout", L"number", 0, 2048 },
        { L"columnGap", L"GridLayout", L"number", 0, 2048 },
        // Child placement metadata consumed when Runtime attaches children to
        // GridLayout, TabView/NavigationView and tabs. It is deliberately valid
        // on any node; the parent container decides whether it has meaning.
        { L"gridRow", L"*", L"integer", 0, 65535 },
        { L"gridColumn", L"*", L"integer", 0, 65535 },
        { L"gridRowSpan", L"*", L"integer", 1, 65535 },
        { L"gridColumnSpan", L"*", L"integer", 1, 65535 },
        { L"gridHAlign", L"*", L"integer", 0, 3 },
        { L"gridVAlign", L"*", L"integer", 0, 3 },
        { L"tabTitle", L"*", L"string", 0, 4096 },
        { L"tabClosable", L"*", L"boolean", 0, 1 },
        { L"radius", L"*", L"number", 0, 512 },
        { L"text", L"Label|Badge|InfoBar|Notification|Skeleton|Button|SplitButton|HotKeyBox|ShortcutRecorder|FileDropZone|TextBox|TextEdit|CodeEditor|TerminalView|MarkdownView|MarkdownEditor|ComboBox|AutoCompleteBox|FormField|PathPicker|Tag|JsonViewer|LogViewer|ToastStack", L"string", 0, 65536 },
        { L"label", L"CheckBox|ToggleSwitch|RadioButton", L"string", 0, 4096 },
        { L"placeholder", L"TextBox|NumberBox|TextEdit|CodeEditor|TerminalView|MarkdownView|ComboBox|AutoCompleteBox|FormField|SearchBox|TagInput", L"string", 0, 4096 },
        { L"foreground", L"*", L"color", 0, 0 },
        { L"background", L"*", L"color", 0, 0 },
        { L"hoverBackground", L"*", L"color", 0, 0 },
        { L"pressedBackground", L"*", L"color", 0, 0 },
        { L"borderColor", L"*", L"color", 0, 0 },
        { L"focusBorder", L"TextBox", L"color", 0, 0 },
        { L"focusBackground", L"TextBox", L"color", 0, 0 },
        { L"hoverSeconds", L"Button", L"number", 0, 10 },
        { L"animationSeconds", L"ProgressBar|ProgressRing|Chart|BarChart|LineChart|PieChart", L"number", 0, 10 },
        { L"transitionSeconds", L"PageHost", L"number", 0.01f, 10 },
        { L"value", L"ProgressBar|ProgressRing|Slider|NumberBox|Pagination", L"number", -1000000, 1000000 },
        { L"value", L"Rating", L"integer", 0, 20 },
        { L"low", L"RangeSlider", L"number", -1000000, 1000000 },
        { L"high", L"RangeSlider", L"number", -1000000, 1000000 },
        { L"indeterminate", L"ProgressBar|ProgressRing", L"boolean", 0, 1 },
        { L"showText", L"ProgressBar", L"boolean", 0, 1 },
        { L"wheelStep", L"ScrollViewer", L"number", 1, 4096 },
        { L"barWidth", L"ScrollViewer", L"number", 1, 512 },
        { L"barHitExtra", L"ScrollViewer", L"number", 0, 512 },
        { L"barMinLength", L"ScrollViewer", L"number", 4, 4096 },
        { L"barAutoShrink", L"ScrollViewer", L"boolean", 0, 1 },
        { L"barIdleSeconds", L"ScrollViewer", L"number", 0, 3600 },
        { L"barShrunkRatio", L"ScrollViewer", L"number", 0, 1 },
        { L"barHoverSpeed", L"ScrollViewer", L"number", 0.1f, 1000 },
        { L"barThumbInset", L"ScrollViewer", L"number", 0, 256 },
        { L"barThumbRadius", L"ScrollViewer", L"number", -1, 512 },
        { L"barTrackRadius", L"ScrollViewer", L"number", -1, 512 },
        { L"barHoverScale", L"ScrollViewer", L"number", 0, 8 },
        { L"barTrack", L"ScrollViewer", L"color", 0, 0 },
        { L"barHoverTrack", L"ScrollViewer", L"color", 0, 0 },
        { L"barDragTrack", L"ScrollViewer", L"color", 0, 0 },
        { L"barThumb", L"ScrollViewer", L"color", 0, 0 },
        { L"barHoverThumb", L"ScrollViewer", L"color", 0, 0 },
        { L"barDragThumb", L"ScrollViewer", L"color", 0, 0 },
        { L"edgeBounce", L"ScrollViewer", L"number", 0, 512 },
        { L"scrollHorizontal", L"ScrollViewer", L"boolean", 0, 1 },
        { L"scrollVertical", L"ScrollViewer", L"boolean", 0, 1 },
        { L"step", L"Slider|NumberBox|RangeSlider", L"number", 0.0001f, 1000000 },
        { L"snap", L"Slider|RangeSlider", L"boolean", 0, 1 },
        { L"thumbSize", L"Slider|RangeSlider", L"number", 1, 512 },
        { L"trackHeight", L"Slider|RangeSlider", L"number", 1, 512 },
        { L"decimals", L"NumberBox", L"integer", 0, 12 },
        { L"spinButtons", L"NumberBox", L"boolean", 0, 1 },
        { L"spinWidth", L"NumberBox", L"number", 0, 512 },
        { L"wrap", L"NumberBox", L"boolean", 0, 1 },
        { L"itemHeight", L"ComboBox|AutoCompleteBox|ListView|TreeView|TableView|DataGrid", L"number", 1, 1024 },
        { L"buttonMode", L"ListView", L"boolean", 0, 1 },
        { L"buttonSpacing", L"ListView", L"number", 0, 256 },
        { L"itemIcons", L"ListView", L"numberList", 0, 65535 },
        { L"itemDisabled", L"ListView", L"numberList", 0, 1 },
        { L"itemHeights", L"ListView", L"numberList", 1, 512 },
        { L"itemValues", L"ListView", L"numberList", -1, 65535 },
        { L"indicatorWidth", L"ComboBox|AutoCompleteBox|ListView|TreeView|TableView|DataGrid", L"number", 0, 512 },
        { L"selectedIndex", L"ComboBox|AutoCompleteBox|TabView|RibbonBar|ListView|RadioGroup|ColorPalette|SegmentedControl|PageHost|NavigationView", L"integer", -1, 65535 },

        // Shared input / text and colour controls.
        { L"readOnly", L"TextBox|TextEdit|CodeEditor|TerminalView|MarkdownView|NumberBox", L"boolean", 0, 1 },
        { L"multiline", L"TextEdit|CodeEditor|TerminalView|MarkdownView", L"boolean", 0, 1 },
        { L"showLineNumbers", L"TextEdit|CodeEditor|TerminalView|MarkdownView", L"boolean", 0, 1 },
        { L"showCurrentLine", L"TextEdit|CodeEditor|TerminalView|MarkdownView", L"boolean", 0, 1 },
        { L"wrapMode", L"TextEdit|CodeEditor|TerminalView|MarkdownView", L"integer", 0, 1 },
        { L"tabSize", L"TextEdit|CodeEditor|TerminalView|MarkdownView", L"integer", 1, 16 },
        { L"maxLength", L"TextBox", L"integer", -1, 1048576 },
        { L"password", L"TextBox|FormField", L"boolean", 0, 1 },
        { L"clearButton", L"TextBox|FormField", L"boolean", 0, 1 },
        { L"triState", L"CheckBox", L"boolean", 0, 1 },
        { L"editable", L"ComboBox|AutoCompleteBox|Breadcrumb", L"boolean", 0, 1 },
        { L"filterEnabled", L"ComboBox|AutoCompleteBox", L"boolean", 0, 1 },
        { L"open", L"ComboBox|AutoCompleteBox|Drawer", L"boolean", 0, 1 },
        { L"maxVisibleItems", L"ComboBox|AutoCompleteBox", L"integer", 0, 256 },
        { L"editText", L"ComboBox|AutoCompleteBox", L"string", 0, 65536 },
        { L"dropItems", L"Button|SplitButton|HotKeyBox|ShortcutRecorder|FileDropZone", L"stringList", 0, 4096 },
        { L"dropSelectedIndex", L"Button|SplitButton|HotKeyBox|ShortcutRecorder|FileDropZone", L"integer", -1, 65535 },
        { L"dropWriteBack", L"Button|SplitButton|HotKeyBox|ShortcutRecorder|FileDropZone", L"boolean", 0, 1 },
        { L"dropOpenOnClick", L"Button|SplitButton|HotKeyBox|ShortcutRecorder|FileDropZone", L"boolean", 0, 1 },
        { L"dropArrowWidth", L"Button|SplitButton|HotKeyBox|ShortcutRecorder|FileDropZone", L"number", 12, 512 },
        { L"clickEnabled", L"Card", L"boolean", 0, 1 },
        { L"query", L"SearchBox", L"string", 0, 4096 },
        { L"caption", L"FormField", L"string", 0, 4096 },
        { L"helpText", L"FormField", L"string", 0, 4096 },
        { L"accent", L"*", L"color", 0, 0 },
        { L"fillColor", L"ProgressBar|Slider|RangeSlider", L"color", 0, 0 },
        { L"trackColor", L"ProgressBar|ProgressRing|Slider|RangeSlider", L"color", 0, 0 },
        { L"thumbColor", L"Slider|RangeSlider", L"color", 0, 0 },
        { L"icon", L"Label|Button|SplitButton|HotKeyBox|ShortcutRecorder|FontIcon|Expander|ExpanderHeader", L"integer", 0, 65535 },
        { L"iconSize", L"Label|Button|SplitButton|FontIcon|Expander|TitleBar|ExpanderHeader", L"number", 1, 256 },
        { L"iconColor", L"Label|Button|SplitButton|FontIcon", L"color", 0, 0 },
        { L"src", L"Label|ImageViewer", L"string", 0, 1572864 },
        { L"imageFit", L"Label", L"boolean", 0, 1 },

        // Composite widgets and structured data hydration.
        { L"title", L"Expander|ExpanderHeader|InfoBar|Notification|TitleBar|DefaultTitleBar|EmptyState|PathPicker", L"string", 0, 65536 },
        { L"subtitle", L"Expander|ExpanderHeader", L"string", 0, 4096 },
        { L"expanded", L"Expander|ExpanderHeader", L"boolean", 0, 1 },
        { L"message", L"InfoBar|Notification|EmptyState", L"string", 0, 65536 },
        { L"action", L"EmptyState", L"string", 0, 4096 },
        { L"level", L"InfoBar|Notification", L"integer", 0, 3 },
        { L"closable", L"InfoBar|Notification", L"boolean", 0, 1 },
        { L"durationMs", L"Notification", L"integer", 0, 600000 },
        { L"count", L"Badge", L"integer", 0, 1000000 },
        { L"page", L"Pagination", L"integer", 1, 1000000 },
        { L"pageCount", L"Pagination", L"integer", 1, 1000000 },
        { L"path", L"Breadcrumb|PathPicker", L"string", 0, 32768 },
        { L"mode", L"PathPicker", L"string", 0, 16 },
        { L"selected", L"Tag", L"boolean", 0, 1 },
        { L"items", L"ComboBox|AutoCompleteBox|SegmentedControl|TabView|RibbonBar|ListView|LogViewer|SettingsList|TagInput|ToastStack|NavigationView|RadioGroup|MenuBar|StatusBar", L"stringList", 0, 4096 },
        { L"subtitles", L"SettingsList", L"stringList", 0, 4096 },
        { L"colors", L"ColorPalette", L"stringList", 0, 4096 },
        { L"color", L"ColorPicker", L"color", 0, 0 },
        { L"orientation", L"RadioGroup|SplitView|BarChart", L"integer", 0, 1 },
        { L"itemSpacing", L"RadioGroup", L"number", 0, 512 },
        { L"splitRatio", L"SplitView", L"number", 0, 1 },
        { L"splitterWidth", L"SplitView", L"number", 1, 128 },
        { L"firstText", L"SplitView", L"string", 0, 4096 },
        { L"secondText", L"SplitView", L"string", 0, 4096 },
        { L"side", L"Drawer", L"integer", 0, 3 },
        { L"drawerMode", L"Drawer", L"integer", 0, 2 },
        { L"panelSize", L"Drawer", L"number", 0, 16384 },
        { L"modal", L"Drawer", L"boolean", 0, 1 },
        { L"date", L"DatePicker|Calendar", L"date", 0, 0 },
        { L"time", L"TimePicker", L"time", 0, 0 },
        { L"dateTime", L"DateTimePicker", L"dateTime", 0, 0 },
        { L"minDate", L"DatePicker", L"date", 0, 0 },
        { L"maxDate", L"DatePicker", L"date", 0, 0 },
        { L"minTime", L"TimePicker", L"time", 0, 0 },
        { L"maxTime", L"TimePicker", L"time", 0, 0 },
        { L"precision", L"DatePicker|TimePicker", L"string", 0, 16 },
        { L"startDate", L"DateRangePicker", L"date", 0, 0 },
        { L"endDate", L"DateRangePicker", L"date", 0, 0 },
        { L"emptyText", L"ListView", L"string", 0, 4096 },
        { L"checkable", L"Button|ListView|TableView|TreeView", L"boolean", 0, 1 },
        { L"gridVisible", L"TableView|DataGrid|TreeView", L"boolean", 0, 1 },
        { L"stretchLastColumn", L"TableView|DataGrid|TreeView", L"boolean", 0, 1 },
        { L"headerVisible", L"TableView|DataGrid|TreeView", L"boolean", 0, 1 },
        { L"alternatingRows", L"ListView|TableView|DataGrid|TreeView", L"boolean", 0, 1 },
        { L"headers", L"TableView|DataGrid|TreeView", L"stringList", 0, 4096 },
        { L"nodes", L"TreeView|DiagramCanvas", L"json", 0, 0 },
        { L"links", L"DiagramCanvas", L"json", 0, 0 },
        { L"categories", L"BarChart|LineChart", L"stringList", 0, 4096 },
        { L"values", L"BarChart|LineChart|PieChart", L"numberList", -1000000000, 1000000000 },
        { L"series", L"BarChart|LineChart", L"json", 0, 0 },
        { L"labels", L"PieChart", L"stringList", 0, 4096 },
        { L"bytes", L"HexView", L"numberList", 0, 255 },
        { L"shapes", L"DrawSurface", L"json", 0, 0 },
        { L"donut", L"PieChart", L"number", 0, 0.9f },
        { L"lineWidth", L"LineChart", L"number", 0.5f, 64 },
        { L"smooth", L"LineChart", L"boolean", 0, 1 },
        { L"dashed", L"LineChart", L"boolean", 0, 1 },
        { L"showMarkers", L"LineChart", L"boolean", 0, 1 },
        { L"areaFill", L"LineChart", L"boolean", 0, 1 },
        { L"showLegend", L"BarChart|LineChart|PieChart", L"boolean", 0, 1 },
        { L"showValues", L"BarChart|LineChart", L"boolean", 0, 1 },
        { L"showGrid", L"BarChart|LineChart", L"boolean", 0, 1 },
        { L"animate", L"BarChart|LineChart|PieChart", L"boolean", 0, 1 },
        { L"valueMin", L"BarChart|LineChart", L"number", -1000000000, 1000000000 },
        { L"valueMax", L"BarChart|LineChart", L"number", -1000000000, 1000000000 },
        { L"zoom", L"ImageViewer|PieChart", L"number", 0.05f, 32 },
        { L"fallback", L"WebView", L"string", 0, 4096 },
        { L"extensions", L"FileDropZone", L"stringList", 0, 4096 },
        { L"kind", L"CaptionButton", L"integer", 0, 3 },
        { L"chord", L"HotKeyBox|ShortcutRecorder", L"string", 0, 128 },
    };
    // Property lookup is on every validation/reload hot path. Index by key once
    // instead of scanning the full schema and allocating type strings per node.
    static const auto index = [] {
        std::unordered_map<std::wstring_view, std::vector<const PropertyDef*>> map;
        for (const auto& field : fields) map[field.key].push_back(&field);
        return map;
    }();
    const auto found = index.find(key);
    if (found == index.end()) return nullptr;
    const PropertyDef* untyped = nullptr;
    int typedMatches = 0;
    for (const PropertyDef* field : found->second) {
        const std::wstring_view types = field->types;
        const bool universal = types == L"*";
        if (!type.empty()) {
            bool matches = universal;
            if (!matches) {
                std::size_t start = 0;
                while (start <= types.size()) {
                    const std::size_t end = types.find(L'|', start);
                    const std::size_t length = (end == std::wstring_view::npos ? types.size() : end) - start;
                    if (length == type.size() && types.substr(start, length) == type) { matches = true; break; }
                    if (end == std::wstring_view::npos) break;
                    start = end + 1;
                }
            }
            if (matches) return field;
            continue;
        }
        if (universal) return field;
        untyped = field;
        ++typedMatches;
    }
    return typedMatches == 1 ? untyped : nullptr;
}

inline const PropertyDef& ValidateProperty(const Str& type, const Str& key, const Json& value,
    const PropertyDef* supplied = nullptr) {
    const PropertyDef* field = supplied ? supplied : FindProperty(type, key);
    Require(field != nullptr, L"Unknown property " + key);
    bool valid = true;
    const std::wstring_view kind = field->kind;
    auto number = [&](const Json& item) {
        return item.kind == Json::Number && item.number >= field->low && item.number <= field->high;
    };
    if (kind == L"boolean") {
        valid = valid && value.kind == Json::Boolean;
    } else if (kind == L"color") {
        (void)DecodeColor(value.StringValue());
    } else if (kind == L"string") {
        valid = valid && value.kind == Json::String &&
            value.text.size() >= static_cast<std::size_t>(field->low) &&
            value.text.size() <= static_cast<std::size_t>(field->high);
    } else if (kind == L"edges") {
        valid = valid && value.kind == Json::Array && value.items.size() == 4 &&
            std::all_of(value.items.begin(), value.items.end(), number);
    } else if (kind == L"stringList") {
        valid = value.kind == Json::Array && value.items.size() <= 4096;
        if (valid) {
            for (const auto& item : value.items) {
                if (item.kind != Json::String || item.text.size() > 4096) { valid = false; break; }
            }
        }
    } else if (kind == L"numberList") {
        valid = value.kind == Json::Array && value.items.size() <= 65536 &&
            std::all_of(value.items.begin(), value.items.end(), [&](const Json& item) {
                return item.kind == Json::Number && item.number >= field->low && item.number <= field->high;
            });
    } else if (kind == L"json") {
        valid = value.kind == Json::Array || value.kind == Json::Object;
    } else if (kind == L"date") {
        valid = value.kind == Json::String && value.text.size() == 10 && value.text[4] == L'-' && value.text[7] == L'-';
        if (valid) {
            auto digits = [&](std::size_t start, std::size_t count, int low, int high) {
                int result = 0;
                for (std::size_t i = 0; i < count; ++i) {
                    const wchar_t c = value.text[start + i];
                    if (c < L'0' || c > L'9') return -1;
                    result = result * 10 + static_cast<int>(c - L'0');
                }
                return result >= low && result <= high ? result : -1;
            };
            const int y = digits(0, 4, 1, 9999);
            const int m = digits(5, 2, 1, 12);
            static constexpr int monthDays[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
            const bool leap = y > 0 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0);
            const int dayLimit = m > 0 ? (m == 2 && leap ? 29 : monthDays[m - 1]) : 0;
            const int d = digits(8, 2, 1, dayLimit);
            valid = y > 0 && m > 0 && d > 0;
        }
    } else if (kind == L"time") {
        valid = value.kind == Json::String && (value.text.size() == 5 || value.text.size() == 8) && value.text[2] == L':';
        if (valid) {
            auto digits = [&](std::size_t start, int low, int high) {
                if (start + 1 >= value.text.size()) return -1;
                const wchar_t a = value.text[start], b = value.text[start + 1];
                if (a < L'0' || a > L'9' || b < L'0' || b > L'9') return -1;
                const int result = (a - L'0') * 10 + (b - L'0');
                return result >= low && result <= high ? result : -1;
            };
            valid = digits(0, 0, 23) >= 0 && digits(3, 0, 59) >= 0;
            if (valid && value.text.size() == 8) valid = value.text[5] == L':' && digits(6, 0, 59) >= 0;
        }
    } else if (kind == L"dateTime") {
        valid = value.kind == Json::String && value.text.size() == 19 && value.text[10] == L'T';
        if (valid) {
            Json date; date.kind = Json::String; date.text = value.text.substr(0, 10);
            Json time; time.kind = Json::String; time.text = value.text.substr(11, 8);
            (void)ValidateProperty(L"DatePicker", L"date", date);
            (void)ValidateProperty(L"TimePicker", L"time", time);
        }
    } else {
        valid = valid && number(value) && (kind != L"integer" || value.number == std::floor(value.number));
    }
    Require(valid, L"Invalid " + type + L" property " + key);
    return *field;
}

inline void Warn(std::vector<RuntimeDiagnostic>& diagnostics, const wchar_t* code,
    const Str& path, const Str& message) {
    diagnostics.push_back(RuntimeDiagnostic{
        RuntimeDiagnosticSeverity::Warning, code, path, message });
}

inline float EffectNumber(const Json& settings, const Str& key, float low, float high, float fallback) {
    auto it = settings.members.find(key);
    if (it == settings.members.end()) return fallback;
    const auto& value = it->second;
    Require(value.kind == Json::Number && value.number >= low && value.number <= high,
        L"Invalid " + key);
    return value.number;
}

inline ResponsiveBox::Rules ReadResponsive(const Json& data, bool container,
    std::vector<RuntimeDiagnostic>& diagnostics, const Str& path) {
    ResponsiveBox::Rules rules;
    auto formula = [](const std::wstring& source) {
        using Term = ResponsiveBox::Length;
        Require(source.size() <= 128 && source.ends_with(L")"), L"Invalid calc");
        std::size_t index = 0;
        while (index < source.size() && source[index] != L'(') ++index;
        Require(index < source.size() && source.substr(0, index) == L"calc", L"Invalid calc");
        ++index;
        auto peek = [&]() {
            while (index < source.size() && source[index] == L' ') ++index;
            return index < source.size() ? source[index] : wchar_t(0);
        };
        auto parse = [&](auto&& self, int depth, int priority) -> Term {
            Require(depth <= 16, L"Nested calc");
            Term left;
            const wchar_t token = peek();
            if (token == L'(') {
                ++index;
                left = self(self, depth + 1, 0);
                Require(peek() == L')', L"Missing )");
                ++index;
            } else if (token == L'w' || token == L'h') {
                ++index;
                if (token == L'w') left.w = 1.0;
                else left.h = 1.0;
            } else {
                const std::size_t start = index;
                while (index < source.size() && ((source[index] >= L'0' && source[index] <= L'9') || source[index] == L'.')) {
                    ++index;
                }
                const auto part = source.substr(start, index - start);
                wchar_t* end = nullptr;
                left.n = std::wcstod(part.c_str(), &end);
                Require(!part.empty() && end == part.c_str() + part.size() && left.n <= 65535.0,
                    L"Invalid calc number");
            }
            for (;;) {
                const wchar_t op = peek();
                const int prec = (op == L'+' || op == L'-') ? 1 : (op == L'*' || op == L'/') ? 2 : 0;
                if (prec <= priority) return left;
                ++index;
                Term right = self(self, depth + 1, prec);
                if (prec == 1) {
                    const double sign = op == L'+' ? 1.0 : -1.0;
                    left = { left.w + sign * right.w, left.h + sign * right.h, left.n + sign * right.n };
                } else {
                    if (op == L'*' && (right.w || right.h)) std::swap(left, right);
                    Require(!right.w && !right.h && (op != L'/' || right.n != 0.0),
                        L"Expected constant factor or nonzero divisor");
                    const double factor = op == L'*' ? right.n : 1.0 / right.n;
                    left = { left.w * factor, left.h * factor, left.n * factor };
                }
                Require(std::fabs(left.w) <= 65535.0 && std::fabs(left.h) <= 65535.0 &&
                    std::fabs(left.n) <= 65535.0, L"calc out of range");
            }
        };
        const auto result = parse(parse, 0, 0);
        Require(peek() == L')' && index + 1 == source.size(), L"Unexpected calc token");
        return result;
    };
    auto choice = [](const Json& value, std::initializer_list<const wchar_t*> options) {
        float index = 0.0f;
        for (auto option : options) {
            if (value.StringValue() == option) return index;
            ++index;
        }
        Require(false, L"Invalid layout option " + value.text);
        return 0.0f;
    };
    auto add = [&](const Json& settings, ResponsiveBox::Rule rule) {
        for (const auto& [key, value] : settings.ObjectValue()) {
            if (!container && (key == L"width" || key == L"height" || key == L"x" || key == L"y") &&
                value.kind == Json::String && value.text.starts_with(L"calc(")) {
                rule.formulas[key] = formula(value.text);
                continue;
            }
            if (!container && (key == L"width" || key == L"height") && value.kind == Json::String) {
                const auto& text = value.text;
                Require(text.size() > 1 && text.size() < 20 && text.back() == L'%' &&
                    text.find_first_not_of(L"0123456789.") == text.size() - 1, L"Expected percentage");
                wchar_t* end = nullptr;
                const double number = std::wcstod(text.c_str(), &end);
                Require(end == text.c_str() + text.size() - 1 && number <= 100.0, L"Invalid percentage");
                rule.percent[key] = static_cast<float>(number);
                continue;
            }
            bool valid = false;
            if (key == L"gap" && container) {
                rule.values[key] = EffectNumber(settings, key, 0, 16384, 0);
                valid = true;
            } else if (key == L"width" || key == L"height" || key == L"minWidth" || key == L"maxWidth" ||
                key == L"minHeight" || key == L"maxHeight") {
                rule.values[key] = EffectNumber(settings, key, 0, 16384, 0);
                valid = true;
            } else if (!container && key == L"position") {
                rule.values[key] = choice(value, { L"flow", L"absolute" });
                valid = true;
            } else if (!container && (key == L"x" || key == L"y")) {
                rule.values[key] = EffectNumber(settings, key, -16384, 16384, 0);
                valid = true;
            } else if (!container && key == L"anchor") {
                rule.values[key] = choice(value, { L"topLeft", L"top", L"topRight", L"left", L"center",
                    L"right", L"bottomLeft", L"bottom", L"bottomRight" });
                valid = true;
            } else if (!container && key == L"side") {
                rule.values[key] = choice(value, { L"below", L"right", L"above", L"left", L"overlap" });
                valid = true;
            } else if (!container && key == L"relativeTo") {
                rule.relativeTo = value.StringValue();
                Require(!rule.relativeTo.empty(), L"Empty relativeTo");
                valid = true;
            } else if (container && key == L"mode") {
                rule.values[key] = choice(value, { L"column", L"grid", L"flex" });
                valid = true;
            } else if (container && key == L"columns") {
                const float count = EffectNumber(settings, key, 1, 256, 1);
                Require(count == static_cast<int>(count), L"Expected whole columns");
                rule.values[key] = count;
                valid = true;
            } else if (container && (key == L"rowHeight" || key == L"rowGap" || key == L"columnGap")) {
                rule.values[key] = EffectNumber(settings, key, 0, 16384, 0);
                valid = true;
            } else if (container && key == L"justify") {
                rule.values[key] = choice(value, { L"start", L"center", L"end", L"spaceBetween" });
                valid = true;
            } else if (container && key == L"align") {
                rule.values[key] = choice(value, { L"start", L"center", L"end", L"stretch" });
                valid = true;
            } else if (container && key == L"wrap") {
                Require(value.kind == Json::Boolean, L"Expected boolean wrap");
                rule.values[key] = value.number;
                valid = true;
            } else if (!container && (key == L"grow" || key == L"shrink")) {
                rule.values[key] = EffectNumber(settings, key, 0, 16384, 0);
                valid = true;
            } else if (!container && (key == L"fontSize" || key == L"minFontSize" || key == L"maxFontSize")) {
                rule.values[key] = EffectNumber(settings, key, 1, 512, 1);
                valid = true;
            } else if (!container && key == L"fitText") {
                Require(value.kind == Json::Boolean, L"Expected boolean fitText");
                rule.values[key] = value.number;
                if (value.number != 0.0f) {
                    Warn(diagnostics, L"D_DEGRADED_LAYOUT", path,
                        L"responsive fitText is ignored by the official layout adapter");
                }
                valid = true;
            } else if (!container && (key == L"scale" || key == L"textScale")) {
                rule.values[key] = EffectNumber(settings, key, 0.05f, 16, 1);
                valid = true;
            } else if (container && key == L"animateReflow") {
                Require(value.kind == Json::Boolean, L"Expected boolean animateReflow");
                rule.values[key] = value.number;
                if (value.number != 0.0f) {
                    Warn(diagnostics, L"D_DEGRADED_LAYOUT", path,
                        L"responsive animateReflow is ignored because official reflow animation is presentation-owned");
                }
                valid = true;
            }
            Require(valid, L"Unknown layout field " + key);
        }
        auto check = [&](const wchar_t* low, const wchar_t* high) {
            if (rule.values.contains(low) && rule.values.contains(high)) {
                Require(rule.values[low] <= rule.values[high], L"Inverted range");
            }
        };
        check(L"minFontSize", L"maxFontSize");
        check(L"minWidth", L"maxWidth");
        check(L"minHeight", L"maxHeight");
        rules.push_back(std::move(rule));
    };
    data.Keys({ L"base", L"breakpoints", L"portrait", L"landscape" });
    if (data.members.contains(L"base")) add(data.At(L"base"), {});
    if (data.members.contains(L"breakpoints")) {
        const auto& list = data.At(L"breakpoints");
        Require(list.kind == Json::Array && list.items.size() <= 64, L"Expected at most 64 breakpoints");
        for (const auto& item : list.items) {
            item.Keys({ L"minWidth", L"maxWidth", L"minHeight", L"maxHeight", L"set" });
            ResponsiveBox::Rule rule;
            rule.minWidth = EffectNumber(item, L"minWidth", 0, 65535, 0);
            rule.maxWidth = EffectNumber(item, L"maxWidth", 0, 65535, FLT_MAX);
            rule.minHeight = EffectNumber(item, L"minHeight", 0, 65535, 0);
            rule.maxHeight = EffectNumber(item, L"maxHeight", 0, 65535, FLT_MAX);
            Require(rule.minWidth <= rule.maxWidth && rule.minHeight <= rule.maxHeight, L"Invalid breakpoint");
            add(item.At(L"set"), std::move(rule));
        }
    }
    for (const auto* name : { L"landscape", L"portrait" }) {
        if (!data.members.contains(name)) continue;
        ResponsiveBox::Rule rule;
        rule.orientation = name[0] == L'l' ? 1 : 2;
        add(data.At(name), std::move(rule));
    }
    return rules;
}

struct NodeSpec {
    Str type;
    ComponentHandle definition;
    bool builtin = false;

    const PropertyAdapter* Adapter(const Str& key) const {
        if (!definition) return nullptr;
        const auto it = definition->properties.find(key);
        return it == definition->properties.end() ? nullptr : &it->second;
    }
    float low = 0.0f;
    float high = 100.0f;
    std::vector<Str> items;
    std::map<Str, Json> props;
    ResponsiveBox::Rules layout;
    ResponsiveBox::Rules responsive;
    std::map<Str, Str> bind;
    std::map<Str, Str> events;
    Str command;
    std::vector<Str> children;
};

struct Document {
    ComponentRegistry::Snapshot registry = ComponentRegistry::Default().Capture();
    Str root;
    std::map<Str, NodeSpec> nodes;
    std::map<Str, std::map<Str, Json>> styles;
    std::map<Str, Json> materials;
    std::optional<Json> window;
    std::vector<RuntimeDiagnostic>* diagnostics_ = nullptr;
    std::size_t textBudget = 4u * 1024u * 1024u;

    static bool KnownComponent(const Str& type) {
        return runtime_detail::KnownComponent(type);
    }

    static Str CanonicalEvent(Str event) {
        if (event == L"click") return L"clicked";
        if (event == L"change" || event == L"changed") return L"valueChanged";
        return event;
    }

    static bool EventSupported(const Str& type, const Str& event) {
        auto oneOf = [&](std::initializer_list<const wchar_t*> names) {
            return std::any_of(names.begin(), names.end(), [&](const wchar_t* name) { return type == name; });
        };
        if (event == L"clicked") {
            return oneOf({ L"Button", L"SplitButton", L"HotKeyBox", L"ShortcutRecorder",
                L"FileDropZone", L"CaptionButton", L"Card" });
        }
        if (event == L"toggled") {
            return oneOf({ L"Button", L"SplitButton", L"CheckBox", L"ToggleSwitch", L"RadioButton" });
        }
        if (event == L"dropSelected" || event == L"dropMenuOpened" || event == L"dropDownOpened") {
            return oneOf({ L"Button", L"SplitButton", L"HotKeyBox", L"ShortcutRecorder", L"FileDropZone",
                L"ComboBox", L"AutoCompleteBox" });
        }
        if (event == L"textChanged") {
            return oneOf({ L"TextBox", L"NumberBox", L"TextEdit", L"CodeEditor", L"TerminalView",
                L"MarkdownView" });
        }
        if (event == L"returnPressed") return type == L"TextBox";
        if (event == L"valueChanged") {
            return oneOf({ L"Slider", L"NumberBox", L"ProgressBar", L"DateTimePicker", L"Rating" });
        }
        if (event == L"released") return oneOf({ L"Slider", L"RangeSlider" });
        if (event == L"rangeChanged") return oneOf({ L"RangeSlider", L"DateRangePicker" });
        if (event == L"selectionChanged") {
            return oneOf({ L"ComboBox", L"AutoCompleteBox", L"TabView", L"RibbonBar", L"ListView",
                L"TableView", L"DataGrid", L"TreeView", L"RadioGroup", L"SegmentedControl", L"DiagramCanvas" });
        }
        if (event == L"itemClicked" || event == L"itemDoubleClicked") return type == L"ListView";
        if (event == L"cellClicked" || event == L"cellDoubleClicked") return type == L"TableView" || type == L"DataGrid";
        if (event == L"nodeClicked") return type == L"TreeView";
        if (event == L"expandChanged") return type == L"TreeView";
        if (event == L"expandedChanged") return type == L"Expander";
        if (event == L"rowClicked") return type == L"SettingsList";
        if (event == L"openChanged" || event == L"opened" || event == L"closed") return type == L"Drawer";
        if (event == L"splitChanged" || event == L"collapsedChanged" || event == L"activePaneChanged")
            return type == L"SplitView";
        if (event == L"dropDownOpened" || event == L"dropDownClosed") {
            return oneOf({ L"ComboBox", L"AutoCompleteBox" });
        }
        if (event == L"submitted") return type == L"AutoCompleteBox";
        if (event == L"search" || event == L"cleared") return type == L"SearchBox";
        if (event == L"colorChanged") return oneOf({ L"ColorPicker", L"ColorPalette" });
        if (event == L"chordChanged") return oneOf({ L"HotKeyBox", L"ShortcutRecorder" });
        if (event == L"rejected") return type == L"ShortcutRecorder";
        if (event == L"tagsChanged") return type == L"TagInput";
        if (event == L"pageChanged") return oneOf({ L"Pagination", L"NavigationView" });
        if (event == L"dateChanged") return oneOf({ L"DatePicker", L"Calendar" });
        if (event == L"timeChanged") return type == L"TimePicker";
        if (event == L"scrollChanged") return type == L"ScrollViewer";
        return false;
    }

    static bool BindingSupported(const Str& type, const Str& prop) {
        if (prop == L"enabled" || prop == L"visible" || prop == L"tooltip") return true;
        if (prop == L"text") {
            return type == L"Label" || type == L"Button" || type == L"TextBox" ||
                type == L"TextEdit" || type == L"CodeEditor" || type == L"TerminalView" ||
                type == L"MarkdownView" || type == L"MarkdownEditor";
        }
        if (prop == L"placeholder") {
            return type == L"TextBox" || type == L"TextEdit" || type == L"CodeEditor" ||
                type == L"TerminalView" || type == L"MarkdownView" || type == L"NumberBox" ||
                type == L"ComboBox" || type == L"AutoCompleteBox" || type == L"FormField" ||
                type == L"SearchBox" || type == L"TagInput";
        }
        if (prop == L"label") return type == L"CheckBox" || type == L"ToggleSwitch" || type == L"RadioButton";
        if (prop == L"checked") return type == L"CheckBox" || type == L"ToggleSwitch" || type == L"RadioButton";
        if (prop == L"value") {
            return type == L"Slider" || type == L"NumberBox" || type == L"ProgressBar" ||
                type == L"ProgressRing" || type == L"Rating";
        }
        if (prop == L"low" || prop == L"high") return type == L"RangeSlider";
        if (prop == L"selectedIndex") {
            return type == L"ComboBox" || type == L"AutoCompleteBox" || type == L"ListView" ||
                type == L"TabView" || type == L"RibbonBar" || type == L"RadioGroup" ||
                type == L"SegmentedControl" || type == L"PageHost";
        }
        if (prop == L"expanded") return type == L"Expander";
        if (prop == L"open") return type == L"Drawer";
        if (prop == L"query") return type == L"SearchBox";
        if (prop == L"path") return type == L"Breadcrumb" || type == L"PathPicker";
        return false;
    }

    static void ValidateWindowField(const Str& key, const Json& value) {
        struct Field { const wchar_t* name; const wchar_t* kind; float low; float high; };
        static const Field fields[] = {
            { L"title", L"string", 0, 4096 }, { L"width", L"integer", 1, 32768 },
            { L"height", L"integer", 1, 32768 }, { L"minWidth", L"integer", 0, 32768 },
            { L"minHeight", L"integer", 0, 32768 }, { L"background", L"color", 0, 0 },
            { L"resizable", L"boolean", 0, 0 }, { L"titleBar", L"boolean", 0, 0 },
            { L"titleHeight", L"integer", 16, 256 }, { L"buttonWidth", L"integer", 16, 256 },
            { L"showIcon", L"boolean", 0, 0 }, { L"showTitle", L"boolean", 0, 0 },
            { L"minimize", L"boolean", 0, 0 }, { L"maximize", L"boolean", 0, 0 },
            { L"close", L"boolean", 0, 0 }, { L"titleColor", L"color", 0, 0 },
            { L"titleBackground", L"color", 0, 0 }, { L"glyphColor", L"color", 0, 0 },
            { L"buttonHover", L"color", 0, 0 }, { L"buttonPressed", L"color", 0, 0 },
            { L"closeHover", L"color", 0, 0 }, { L"closePressed", L"color", 0, 0 },
            { L"immersive", L"boolean", 0, 0 }, { L"radius", L"scalar", 0, 1024 },
            { L"borderWidth", L"scalar", 0, 1024 }, { L"borderColor", L"color", 0, 0 },
            { L"shadowColor", L"color", 0, 0 }, { L"shadowBlur", L"scalar", 0, 128 },
            { L"shadowSpread", L"scalar", -128, 128 }, { L"shadowX", L"scalar", -128, 128 },
            { L"shadowY", L"scalar", -128, 128 }, { L"frameTransitionMs", L"integer", 0, 2000 },
            { L"backdrop", L"string", 0, 32 }, { L"theme", L"string", 0, 16 },
        };
        const Field* found = nullptr;
        for (const auto& field : fields) if (key == field.name) { found = &field; break; }
        Require(found != nullptr, L"Unknown window." + key);
        const std::wstring_view kind = found->kind;
        if (kind == L"string") {
            Require(value.kind == Json::String && value.text.size() <= static_cast<std::size_t>(found->high), L"Invalid window." + key);
            if (key == L"backdrop") {
                Require(value.text == L"none" || value.text == L"acrylic" || value.text == L"mica",
                    L"Invalid window.backdrop");
            } else if (key == L"theme") {
                Require(value.text == L"light" || value.text == L"dark", L"Invalid window.theme");
            }
        } else if (kind == L"boolean") {
            Require(value.kind == Json::Boolean, L"Invalid window." + key);
        } else if (kind == L"color") {
            (void)DecodeColor(value.StringValue());
        } else {
            Require(value.kind == Json::Number && value.number >= found->low && value.number <= found->high &&
                (kind != L"integer" || value.number == std::floor(value.number)), L"Invalid window." + key);
        }
    }

    static void WarnDegradedProperty(const Str& type, const Str& key,
        std::vector<RuntimeDiagnostic>& diagnostics, const Str& path) {
        if ((type == L"ProgressBar" && key == L"animationSeconds") ||
            (type == L"ScrollViewer" && (key == L"edgeBounce" || key == L"barHoverScale" ||
                key == L"barHoverTrack" || key == L"barDragTrack" || key == L"barDragThumb"))) {
            Warn(diagnostics, L"D_DEGRADED_PROPERTY", path,
                L"property " + key + L" on " + type + L" is accepted by zufyui.ui.v1 but has no counterpart in the official widget; ignored");
        }
    }

    Str Add(const Json& raw, bool responsiveParent, int depth) {
        Require(depth < 64, L"UI tree too deep");
        Require(raw.kind == Json::Object, L"Expected node object");
        Json local;
        const bool useMaterial = raw.members.contains(L"material");
        if (useMaterial) {
            const auto key = raw.At(L"material").StringValue();
            Require(materials.contains(key), L"Unknown material " + key);
            local = materials.at(key);
            for (const auto& [group, value] : raw.members) {
                if (group == L"material" || group == L"children") continue;
                if (!local.members.contains(group)) {
                    local.members[group] = value;
                } else if (group == L"props" || group == L"bind") {
                    value.ObjectValue();
                    for (const auto& [prop, item] : value.members) local.members[group].members[prop] = item;
                } else {
                    local.members[group] = value;
                }
            }
        }
        const Json& j = useMaterial ? local : raw;
        j.Keys({ L"id", L"type", L"style", L"props", L"children", L"bind", L"events", L"command", L"layers",
            L"machine", L"effects", L"motion", L"glass", L"responsive", L"layout", L"range", L"items",
            L"native", L"material" });
        const auto id = j.At(L"id").StringValue();
        Require(Name(id) && nodes.size() < 2048 && !nodes.contains(id), L"Invalid or duplicate ID " + id);
        NodeSpec& node = nodes[id];
        node.type = j.At(L"type").StringValue();
        if (node.type == L"Draw" || node.type == L"Native" || j.members.contains(L"native")) {
            throw RuntimeFailure(L"Unsupported community visual component " + node.type +
                L" on " + id + L" (Draw/Native/layers are outside the official companion runtime)");
        }
        for (const auto& entry : *registry) {
            if (node.type != entry.type) continue;
            node.definition = entry.definition;
            node.builtin = entry.builtin;
            break;
        }
        Require(node.definition != nullptr, L"Unknown component " + node.type);
        if (j.members.contains(L"layers") || j.members.contains(L"machine")) {
            throw RuntimeFailure(L"Unsupported Draw layers/machine on " + id +
                L" (official companion runtime has no Draw layer interpreter)");
        }
        if (j.members.contains(L"effects")) {
            Require(j.At(L"effects").kind == Json::Object, L"Expected effects object");
            Warn(*diagnostics_, L"D_DEGRADED_VISUAL", id, L"effects are ignored by the official companion runtime");
        }
        if (j.members.contains(L"motion")) {
            Require(j.At(L"motion").kind == Json::Object, L"Expected motion object");
            Warn(*diagnostics_, L"D_DEGRADED_VISUAL", id, L"motion options are ignored by the official companion runtime");
        }
        if (j.members.contains(L"glass")) {
            Require(j.At(L"glass").kind == Json::Object, L"Expected glass object");
            Warn(*diagnostics_, L"D_DEGRADED_VISUAL", id, L"optical glass is ignored by the official companion runtime");
        }
        if (j.members.contains(L"range")) {
            const auto& pair = j.At(L"range");
            Require((node.type == L"Slider" || node.type == L"NumberBox" || node.type == L"RangeSlider") && pair.kind == Json::Array &&
                pair.items.size() == 2 && pair.items[0].kind == Json::Number && pair.items[1].kind == Json::Number,
                L"Expected numeric range " + id);
            node.low = pair.items[0].number;
            node.high = pair.items[1].number;
            Require(node.low >= -1000000.0f && node.low < node.high && node.high <= 1000000.0f,
                L"Invalid range " + id);
        }
        if (j.members.contains(L"items")) {
            const auto& items = j.At(L"items");
            const bool listBacked = node.type == L"ComboBox" || node.type == L"AutoCompleteBox" ||
                node.type == L"SegmentedControl" || node.type == L"ListView" ||
                node.type == L"SettingsList" || node.type == L"TagInput" ||
                node.type == L"NavigationView" || node.type == L"RadioGroup" ||
                node.type == L"MenuBar" || node.type == L"StatusBar" ||
                node.type == L"TabView" || node.type == L"RibbonBar" || node.type == L"ToastStack";
            Require(listBacked && items.kind == Json::Array && items.items.size() <= 65536,
                L"Invalid items " + id);
            for (const auto& item : items.items) node.items.push_back(item.StringValue());
        }
        if (j.members.contains(L"responsive")) {
            Require(responsiveParent, L"responsive needs a Responsive parent on " + id);
            node.responsive = ReadResponsive(j.At(L"responsive"), false, *diagnostics_, id);
        }
        if (j.members.contains(L"layout")) {
            Require(node.type == L"Responsive", L"layout needs Responsive on " + id);
            node.layout = ReadResponsive(j.At(L"layout"), true, *diagnostics_, id);
        }
        if (j.members.contains(L"style")) {
            const auto style = j.At(L"style").StringValue();
            Require(styles.contains(style), L"Unknown style " + style);
            node.props = styles.at(style);
        }
        if (j.members.contains(L"props")) {
            for (const auto& [key, value] : j.At(L"props").ObjectValue()) node.props[key] = value;
        }
        // props.items is the documented spelling for several controls and
        // overrides top-level items. Normalise it into node.items so range,
        // selection and hydration validation all observe the same source.
        if (const auto propFound = node.props.find(L"items"); propFound != node.props.end()) {
            const Json* propItems = &propFound->second;
            const bool listBacked = node.type == L"ComboBox" || node.type == L"AutoCompleteBox" ||
                node.type == L"SegmentedControl" || node.type == L"TabView" || node.type == L"RibbonBar" ||
                node.type == L"ListView" || node.type == L"LogViewer" || node.type == L"SettingsList" ||
                node.type == L"TagInput" || node.type == L"ToastStack" || node.type == L"NavigationView" ||
                node.type == L"RadioGroup" || node.type == L"MenuBar" || node.type == L"StatusBar";
            if (listBacked) {
                Require(propItems->kind == Json::Array && propItems->items.size() <= 65536,
                    L"Invalid items " + id);
                node.items.clear();
                for (const auto& item : propItems->items) node.items.push_back(item.StringValue());
            }
        }
        if (node.builtin && node.props.contains(L"value")) {
            const float value = node.props.at(L"value").number;
            const float upper = node.type == L"ProgressBar" || node.type == L"ProgressRing" ? 1.0f :
                node.type == L"Rating" ? 5.0f : node.high;
            Require(value >= node.low && value <= upper,
                L"Value outside range " + id);
        }
        if (node.builtin && node.props.contains(L"low") && node.props.contains(L"high")) {
            Require(node.props.at(L"low").number <= node.props.at(L"high").number,
                L"Inverted range " + id);
        }
        if (node.builtin && node.props.contains(L"selectedIndex")) {
            const float selected = node.props.at(L"selectedIndex").number;
            Require(selected >= -1.0f, L"Invalid selection " + id);
            if (node.type == L"ComboBox" || node.type == L"AutoCompleteBox") {
                Require(selected < static_cast<float>(node.items.size()), L"Invalid selection " + id);
            }
        }
        for (const auto& [key, value] : node.props) {
            if (const auto* adapter = node.Adapter(key)) {
                // Parent layout and tab adapters consume these fields independently.
                if (key == L"gridRow" || key == L"gridColumn" || key == L"gridRowSpan" ||
                    key == L"gridColumnSpan" || key == L"gridHAlign" || key == L"gridVAlign" ||
                    key == L"tabTitle" || key == L"tabClosable")
                    (void)ValidateProperty(node.type, key, value);
                const auto& schema = adapter->schema;
                const PropertyDef field{key.c_str(), node.type.c_str(), schema.kind.c_str(), schema.low, schema.high};
                (void)ValidateProperty(node.type, key, value, &field);
                if (adapter->validate) adapter->validate(value);
            } else {
                (void)ValidateProperty(node.type, key, value);
            }
            std::function<std::size_t(const Json&)> textSize = [&](const Json& item) -> std::size_t {
                std::size_t total = item.kind == Json::String ? item.text.size() : 0;
                for (const auto& [member, child] : item.members) { total += member.size() + textSize(child); }
                for (const auto& child : item.items) total += textSize(child);
                return total;
            };
            const std::size_t expanded = textSize(value);
            Require(expanded <= textBudget, L"Expanded UI text too large");
            textBudget -= expanded;
            if (!node.Adapter(key)) WarnDegradedProperty(node.type, key, *diagnostics_, id);
        }
        if (j.members.contains(L"command")) {
            node.command = j.At(L"command").StringValue();
            Require(Name(node.command) && node.type == L"Button", L"Invalid command on " + id);
        }
        if (j.members.contains(L"events")) {
            const auto& events = j.At(L"events").ObjectValue();
            Require(events.size() <= 64, L"Too many events on " + id);
            for (const auto& [rawEvent, value] : events) {
                const Str event = node.definition->events.contains(rawEvent) ? rawEvent : CanonicalEvent(rawEvent);
                const Str command = value.StringValue();
                Require(node.definition->events.contains(event) || (node.builtin && EventSupported(node.type, event)),
                    L"Unsupported event " + rawEvent + L" on " + node.type);
                Require(Name(command) && !node.events.contains(event), L"Invalid event command on " + id);
                Require(!(event == L"clicked" && !node.command.empty()), L"Duplicate clicked command on " + id);
                node.events.emplace(event, command);
            }
        }
        if (j.members.contains(L"bind")) {
            for (const auto& [prop, keyValue] : j.At(L"bind").ObjectValue()) {
                const auto key = keyValue.StringValue();
                const bool supported = node.builtin ? BindingSupported(node.type, prop) :
                    node.definition->properties.contains(prop);
                Require(supported && !node.props.contains(prop) && Name(key),
                    L"Invalid binding on " + id);
                node.bind[prop] = key;
            }
        }
        for (const auto* axis : { L"Width", L"Height" }) {
            const Str lowKey = Str(L"min") + axis;
            const Str highKey = Str(L"max") + axis;
            if (node.props.contains(lowKey) && node.props.contains(highKey)) {
                Require(node.props.at(lowKey).number <= node.props.at(highKey).number,
                    L"Invalid constraints " + id);
            }
        }
        if (raw.members.contains(L"children")) {
            const auto& list = raw.At(L"children");
            Require(list.kind == Json::Array, L"Expected children array");
            for (const auto& child : list.items) {
                const auto childId = Add(child, node.type == L"Responsive", depth + 1);
                if (node.type == L"PageHost") Require(nodes.at(childId).type == L"Page", L"PageHost requires Page children");
                node.children.push_back(childId);
            }
        }
        // Child policy comes from the same manifest used by factories and tests.
        const auto policy = node.definition->children;
        if (policy == ChildPolicy::Leaf) {
            Require(node.children.empty(), L"Unexpected children for " + id);
        } else if (policy == ChildPolicy::RequiredOne) {
            Require(node.children.size() == 1, L"Expected one child for " + id);
        } else if (policy == ChildPolicy::OptionalOne) {
            Require(node.children.size() <= 1, node.type + L" accepts at most one child on " + id);
        } else if ((node.type == L"SplitView" || node.type == L"Drawer") &&
                   node.children.size() > 2) {
            Require(false, node.type + L" accepts at most two children on " + id);
        }
        if (node.type == L"Responsive") {
            std::map<Str, std::size_t> degree;
            std::map<Str, std::vector<Str>> dependents;
            for (const auto& key : node.children) degree[key] = 0;
            for (const auto& key : node.children) {
                for (const auto& rule : nodes.at(key).responsive) {
                    if (rule.relativeTo.empty()) continue;
                    Require(degree.contains(rule.relativeTo), L"Missing sibling " + rule.relativeTo);
                    ++degree[key];
                    dependents[rule.relativeTo].push_back(key);
                }
            }
            std::vector<Str> ready;
            for (const auto& [key, count] : degree) if (count == 0) ready.push_back(key);
            for (std::size_t i = 0; i < ready.size(); ++i) {
                for (const auto& key : dependents[ready[i]]) {
                    if (--degree[key] == 0) ready.push_back(key);
                }
            }
            Require(ready.size() == degree.size(), L"Cyclic sibling layout in " + id);
        }
        return id;
    }

    Document(const Json& j, std::vector<RuntimeDiagnostic>& output) : diagnostics_(&output) {
        j.Keys({ L"schema", L"root", L"styles", L"materials", L"window" });
        if (j.members.contains(L"window")) {
            const auto& config = j.At(L"window");
            config.ObjectValue();
            for (const auto& [key, value] : config.members) {
                ValidateWindowField(key, value);
                const bool supported = key == L"title" || key == L"width" || key == L"height" ||
                    key == L"minWidth" || key == L"minHeight" || key == L"resizable" ||
                    key == L"background" || key == L"backdrop" || key == L"theme";
                if (!supported) {
                    Warn(*diagnostics_, L"D_DEGRADED_WINDOW", L"window",
                        L"window." + key + L" is accepted by zufyui.ui.v1 but not applied by the official companion runtime");
                }
            }
            const bool width = config.members.contains(L"width");
            const bool height = config.members.contains(L"height");
            const bool minWidth = config.members.contains(L"minWidth");
            const bool minHeight = config.members.contains(L"minHeight");
            Require(width == height && minWidth == minHeight, L"Expected matching window width and height");
            window = config;
        }
        if (j.members.contains(L"materials")) {
            for (const auto& [name, value] : j.At(L"materials").ObjectValue()) {
                Require(Name(name), L"Invalid material name");
                value.Keys({ L"props", L"motion", L"glass", L"effects" });
                if (value.members.contains(L"motion") || value.members.contains(L"glass") ||
                    value.members.contains(L"effects")) {
                    Warn(*diagnostics_, L"D_DEGRADED_VISUAL", name,
                        L"material motion/glass/effects are ignored by the official companion runtime");
                }
                if (value.members.contains(L"props")) {
                    for (const auto& [key, prop] : value.At(L"props").ObjectValue()) {
                        (void)ValidateProperty(L"", key, prop);
                    }
                }
                materials.emplace(name, value);
            }
        }
        Require(j.At(L"schema").StringValue() == L"zufyui.ui.v1", L"Unsupported UI schema");
        if (j.members.contains(L"styles")) {
            for (const auto& [name, value] : j.At(L"styles").ObjectValue()) {
                Require(Name(name), L"Invalid style name");
                for (const auto& [key, prop] : value.ObjectValue()) {
                    (void)ValidateProperty(L"", key, prop);
                }
                styles.emplace(name, value.members);
            }
        }
        root = Add(j.At(L"root"), false, 0);
        Require(nodes.at(root).definition->root, L"Expected layout root");
        // Nodes retain only definitions in use. Release unrelated plugins.
        registry.reset();
    }
};

} // namespace ZufyUI::decl::runtime_detail
