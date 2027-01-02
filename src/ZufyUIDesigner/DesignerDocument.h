#pragma once
// zufyui.ui.v1 workbench model. The complete community-compatible JSON
// document is the single source of truth and is validated by the official
// declarative runtime before a live preview is mounted.

#include "ZufyUI/declarative/runtime/Document.h"
#include "ZufyUI/declarative/runtime/Registry.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cwchar>
#include <cwctype>
#include <iomanip>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ZufyUI::Designer {

using Json = ZufyUI::decl::runtime_detail::Json;
using RuntimeDiagnostic = ZufyUI::decl::RuntimeDiagnostic;

inline Json StringValue(const std::wstring& text) {
    Json value;
    value.kind = Json::String;
    value.text = text;
    return value;
}

inline Json NumberValue(float number) {
    Json value;
    value.kind = Json::Number;
    value.number = number;
    return value;
}

inline Json BooleanValue(bool enabled) {
    Json value;
    value.kind = Json::Boolean;
    value.number = enabled ? 1.0f : 0.0f;
    return value;
}

inline Json ArrayValue(std::vector<Json> items = {}) {
    Json value;
    value.kind = Json::Array;
    value.items = std::move(items);
    return value;
}

inline bool JsonEqual(const Json& a, const Json& b) {
    if (a.kind != b.kind) return false;
    if (a.kind == Json::String) return a.text == b.text;
    if (a.kind == Json::Number) return a.number == b.number;
    if (a.kind == Json::Boolean) return (a.number != 0.0f) == (b.number != 0.0f);
    if (a.kind == Json::Array) {
        if (a.items.size() != b.items.size()) return false;
        for (std::size_t i = 0; i < a.items.size(); ++i) if (!JsonEqual(a.items[i], b.items[i])) return false;
        return true;
    }
    if (a.members.size() != b.members.size()) return false;
    for (auto left = a.members.begin(), right = b.members.begin(); left != a.members.end(); ++left, ++right)
        if (left->first != right->first || !JsonEqual(left->second, right->second)) return false;
    return true;
}

struct PropertyInfo {
    std::wstring key;
    std::wstring types;
    std::wstring kind;
    float low = 0.0f;
    float high = 0.0f;
};

struct ComponentInfo {
    std::wstring type;
    std::wstring label;
    std::wstring group;
    bool layoutRoot = false;
    bool acceptsChildren = false;
    bool singleChild = false;
    bool leaf = false;
};

// Candidate property keys in inspector order. The official runtime's
// runtime_detail::FindProperty(type, key) remains the single source of truth
// for whether a key belongs to a type and for its kind/range; this list only
// enumerates the keys exposed by the expanded zufyui.ui.v1 schema.
inline const std::vector<const wchar_t*>& CandidatePropertyKeys() {
    static const std::vector<const wchar_t*> keys = {
        L"width", L"height", L"minWidth", L"minHeight", L"maxWidth", L"maxHeight",
        L"weightX", L"weightY", L"fillWidth", L"fillHeight", L"visible", L"enabled",
        L"margin", L"tooltip", L"fontSize", L"fontWeight", L"fontFamily", L"spacing",
        L"crossAlign", L"justify", L"padding", L"rows", L"columns", L"rowGap", L"columnGap",
        L"radius", L"text", L"label", L"placeholder", L"foreground", L"background",
        L"hoverBackground", L"pressedBackground", L"borderColor", L"focusBorder", L"focusBackground",
        L"hoverSeconds", L"animationSeconds", L"transitionSeconds", L"value", L"low", L"high",
        L"indeterminate", L"showText", L"wheelStep", L"barWidth", L"barHitExtra", L"barMinLength",
        L"barAutoShrink", L"barIdleSeconds", L"barShrunkRatio", L"barHoverSpeed", L"barThumbInset",
        L"barThumbRadius", L"barTrackRadius", L"barHoverScale", L"barTrack", L"barHoverTrack",
        L"barDragTrack", L"barThumb", L"barHoverThumb", L"barDragThumb", L"edgeBounce",
        L"scrollHorizontal", L"scrollVertical", L"step", L"snap", L"thumbSize", L"trackHeight",
        L"decimals", L"spinButtons", L"spinWidth", L"wrap", L"itemHeight", L"indicatorWidth",
        L"selectedIndex", L"readOnly", L"multiline", L"showLineNumbers", L"showCurrentLine",
        L"wrapMode", L"tabSize", L"maxLength", L"password", L"clearButton", L"triState",
        L"editable", L"filterEnabled", L"open", L"maxVisibleItems", L"editText", L"query",
        L"caption", L"helpText", L"accent", L"fillColor", L"trackColor", L"thumbColor",
        L"icon", L"iconSize", L"iconColor", L"title", L"subtitle", L"expanded", L"message",
        L"action", L"level", L"closable", L"durationMs", L"count", L"page", L"pageCount",
        L"path", L"selected", L"items", L"subtitles", L"colors", L"color", L"orientation",
        L"itemSpacing", L"splitRatio", L"splitterWidth", L"firstText", L"secondText", L"side",
        L"drawerMode", L"panelSize", L"modal", L"date", L"time", L"dateTime", L"startDate",
        L"endDate", L"emptyText", L"checkable", L"gridVisible", L"headerVisible", L"alternatingRows",
        L"headers", L"nodes", L"links", L"categories", L"values", L"series", L"labels", L"bytes",
        L"shapes", L"donut", L"lineWidth", L"smooth", L"dashed", L"showMarkers", L"areaFill",
        L"showLegend", L"showValues", L"showGrid", L"animate", L"valueMin", L"valueMax", L"zoom",
        L"fallback", L"extensions", L"kind",
    };
    return keys;
}

// Friendly palette names for the official runtime component manifest. The
// registry (runtime/Registry.h) is the single source of truth for which types
// exist, whether they accept children and how they are grouped; this map only
// supplies Chinese workbench labels.
inline std::wstring ComponentDescriptor(std::wstring_view type) {
    static const std::map<std::wstring, std::wstring> names = {
        { L"Responsive", L"响应式布局" }, { L"ColumnBox", L"纵向容器" }, { L"RowBox", L"横向容器" },
        { L"GridLayout", L"网格布局" }, { L"LayoutHost", L"布局宿主" }, { L"Card", L"卡片" },
        { L"PageHost", L"页面宿主" }, { L"Page", L"页面" }, { L"ScrollViewer", L"滚动视口" },
        { L"Expander", L"展开器" }, { L"SplitView", L"分栏视图" }, { L"Drawer", L"抽屉" },
        { L"ExpanderHeader", L"展开头" }, { L"ScrollBar", L"滚动条" },
        { L"Label", L"标签" }, { L"Button", L"按钮" }, { L"SplitButton", L"拆分按钮" },
        { L"TextBox", L"单行输入" }, { L"TextEdit", L"多行编辑" },
        { L"CheckBox", L"复选框" }, { L"ToggleSwitch", L"开关" }, { L"Slider", L"滑杆" },
        { L"RangeSlider", L"范围滑杆" }, { L"NumberBox", L"数值框" },
        { L"ProgressBar", L"进度条" }, { L"ProgressRing", L"进度环" },
        { L"ComboBox", L"下拉框" }, { L"AutoCompleteBox", L"自动完成" },
        { L"RadioButton", L"单选按钮" }, { L"RadioGroup", L"单选组" },
        { L"DatePicker", L"日期选择" }, { L"TimePicker", L"时间选择" },
        { L"DateTimePicker", L"日期时间" }, { L"DateRangePicker", L"日期范围" },
        { L"Calendar", L"日历" },
        { L"MenuBar", L"菜单栏" }, { L"StatusBar", L"状态栏" }, { L"TabView", L"标签页" },
        { L"SettingsList", L"设置列表" }, { L"NavigationView", L"导航视图" },
        { L"InfoBar", L"信息栏" }, { L"Notification", L"通知" }, { L"Breadcrumb", L"面包屑" },
        { L"Badge", L"徽标" }, { L"Tag", L"标签片" }, { L"Pagination", L"分页" },
        { L"SegmentedControl", L"分段控件" }, { L"Rating", L"评分" }, { L"Skeleton", L"骨架屏" },
        { L"FontIcon", L"字体图标" }, { L"SearchBox", L"搜索框" },
        { L"ColorPicker", L"颜色选择" }, { L"ColorPalette", L"调色板" },
        { L"HotKeyBox", L"热键框" }, { L"ShortcutRecorder", L"快捷键录制" },
        { L"TagInput", L"标签输入" }, { L"EmptyState", L"空状态" },
        { L"Stepper", L"步骤条" }, { L"ToastStack", L"通知堆栈" },
        { L"ListView", L"列表视图" }, { L"TableView", L"表格视图" },
        { L"TreeView", L"树视图" }, { L"DataGrid", L"数据网格" },
        { L"BarChart", L"柱状图" }, { L"LineChart", L"折线图" }, { L"PieChart", L"饼图" },
        { L"LogViewer", L"日志视图" }, { L"CodeEditor", L"代码编辑" },
        { L"TerminalView", L"终端视图" }, { L"HexView", L"十六进制视图" },
        { L"JsonViewer", L"JSON 视图" }, { L"MarkdownView", L"Markdown 视图" },
        { L"MarkdownEditor", L"Markdown 编辑" }, { L"ImageViewer", L"图像查看" },
        { L"DockingManager", L"停靠管理" }, { L"RibbonBar", L"功能区" },
        { L"DiagramCanvas", L"图表画布" }, { L"DrawSurface", L"绘制表面" },
        { L"HwndView", L"HWND 宿主" }, { L"WebView", L"Web 视图" },
        { L"CaptionButton", L"标题栏按钮" }, { L"TitleBar", L"标题栏" },
        { L"DefaultTitleBar", L"默认标题栏" }, { L"FormField", L"表单字段" },
        { L"PathPicker", L"路径选择" }, { L"FileDropZone", L"文件拖放区" },
    };
    auto it = names.find(std::wstring(type));
    return it == names.end() ? std::wstring(type) : it->second;
}

inline std::wstring ComponentGroupLabel(std::wstring_view group) {
    if (group == L"layout") return L"布局";
    if (group == L"basic") return L"基础";
    if (group == L"input") return L"输入";
    if (group == L"feedback") return L"反馈";
    if (group == L"datetime") return L"日期时间";
    if (group == L"navigation") return L"导航";
    if (group == L"data") return L"数据视图";
    if (group == L"charts") return L"图表";
    if (group == L"professional") return L"专业组件";
    if (group == L"drawing") return L"绘图";
    if (group == L"platform") return L"平台宿主";
    if (group == L"window") return L"窗口元素";
    return std::wstring(group);
}

inline const std::vector<ComponentInfo>& ComponentCatalog() {
    using namespace ZufyUI::decl::runtime_detail;
    // The registry is extensible, so the designer palette follows the current
    // immutable manifest instead of freezing the built-ins on first use.
    // thread_local keeps references returned to one UI thread stable while
    // still rebuilding after registration, override or token release.
    thread_local std::shared_ptr<std::vector<ComponentInfo>> catalog;
    thread_local std::wstring signature;
    const std::vector<ComponentDef> defs = Components();
    std::wstring current;
    for (const auto& def : defs) {
        current += def.type ? def.type : L"";
        current.push_back(L'\x1f');
        current += def.group ? def.group : L"";
        current.push_back(def.root ? L'R' : L'-');
        current.push_back(def.acceptsChildren ? L'C' : L'-');
        current.push_back(def.singleChild ? L'S' : L'-');
        current += std::to_wstring(reinterpret_cast<std::uintptr_t>(def.definition.get()));
        current.push_back(L'\x1e');
    }
    if (!catalog || current != signature) {
        auto next = std::make_shared<std::vector<ComponentInfo>>();
        std::set<std::wstring> emitted;
        auto append = [&](const ComponentDef& def) {
            ComponentInfo info;
            info.type = def.type;
            info.label = ComponentDescriptor(info.type);
            info.group = ComponentGroupLabel(def.group ? def.group : L"");
            info.layoutRoot = def.root;
            info.acceptsChildren = def.acceptsChildren;
            info.singleChild = def.singleChild;
            info.leaf = !def.acceptsChildren;
            next->push_back(std::move(info));
            emitted.insert(std::wstring(def.type));
        };
        // Keep the palette grouped predictably while preserving registry order
        // inside each section.
        static const wchar_t* kGroupOrder[] = {
            L"layout", L"basic", L"input", L"feedback", L"datetime", L"navigation",
            L"data", L"charts", L"professional", L"drawing", L"platform", L"window"
        };
        for (const wchar_t* group : kGroupOrder) {
            for (const auto& def : defs) {
                if (def.group && std::wstring_view(def.group) == group && !emitted.contains(def.type)) append(def);
            }
        }
        for (const auto& def : defs) {
            if (!emitted.contains(def.type)) append(def);
        }
        catalog = std::move(next);
        signature = std::move(current);
    }
    return *catalog;
}

inline const ComponentInfo* FindComponent(std::wstring_view type) {
    for (const auto& item : ComponentCatalog()) if (item.type == type) return &item;
    return nullptr;
}

inline bool DescribeProperty(std::wstring_view type, std::wstring_view key, PropertyInfo& info) {
    const std::wstring typeName(type), keyName(key);
    if (keyName == L"checked") {
        if (typeName != L"CheckBox" && typeName != L"ToggleSwitch") return false;
        info = PropertyInfo{ L"checked", L"CheckBox|ToggleSwitch", L"boolean", 0.0f, 1.0f };
        return true;
    }
    const auto* field = ZufyUI::decl::runtime_detail::FindProperty(typeName, keyName);
    if (!field) return false;
    info.key = field->key ? field->key : L"";
    info.types = field->types ? field->types : L"";
    info.kind = field->kind ? field->kind : L"";
    info.low = field->low;
    info.high = field->high;
    return true;
}

inline const std::vector<PropertyInfo>& PropertyInfosFor(std::wstring_view type) {
    static std::map<std::wstring, std::vector<PropertyInfo>> cache;
    const std::wstring key(type);
    auto found = cache.find(key);
    if (found != cache.end()) return found->second;
    std::vector<PropertyInfo> props;
    for (const wchar_t* candidate : CandidatePropertyKeys()) {
        PropertyInfo info;
        if (DescribeProperty(type, candidate, info)) props.push_back(std::move(info));
    }
    return cache.emplace(key, std::move(props)).first->second;
}

inline std::vector<const PropertyInfo*> PropertiesFor(std::wstring_view type) {
    std::vector<const PropertyInfo*> result;
    for (const auto& prop : PropertyInfosFor(type)) result.push_back(&prop);
    return result;
}

inline bool ParseNumber(std::wstring_view text, float& value) {
    if (text.empty()) return false;
    const std::wstring copy(text);
    wchar_t* end = nullptr;
    errno = 0;
    const double parsed = std::wcstod(copy.c_str(), &end);
    if (end == copy.c_str() || errno == ERANGE || !std::isfinite(parsed)) return false;
    while (end && *end && std::iswspace(*end)) ++end;
    if (end && *end) return false;
    value = static_cast<float>(parsed);
    return std::isfinite(value);
}

inline bool ValidColor(std::wstring_view text) {
    if (text.size() != 7 && text.size() != 9) return false;
    if (text.front() != L'#') return false;
    for (std::size_t i = 1; i < text.size(); ++i) {
        const wchar_t c = text[i];
        if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f') || (c >= L'A' && c <= L'F'))) return false;
    }
    return true;
}

struct DocumentEditResult {
    bool ok = false;
    std::wstring error;
};

class DesignerDocument {
public:
    static constexpr std::size_t kMaxHistory = 160;
    static constexpr std::size_t kMaxNodes = 2048;

    DesignerDocument() { ResetSample(); }

    const Json& Raw() const noexcept { return document_; }
    const Json& Root() const { return document_.At(L"root"); }
    Json* MutableNodeForTest(std::wstring_view id) { return FindMutable(id); }

    static Json Parse(std::wstring_view source) {
        return ZufyUI::decl::runtime_detail::Reader{ source }.Read();
    }

    static bool HasModuleNodes(const Json& value, int depth = 0) {
        if (depth > 64) return false;
        if (value.kind == Json::Object) {
            if (value.members.contains(L"include") || value.members.contains(L"component") ||
                value.members.contains(L"template") || value.members.contains(L"layers")) return true;
            for (const auto& [key, child] : value.members) {
                if ((key == L"materials" || key == L"tokens") && child.kind == Json::String) return true;
                if (key == L"images" && child.kind == Json::Object) return true;
                if (HasModuleNodes(child, depth + 1)) return true;
            }
        } else if (value.kind == Json::Array) {
            for (const auto& child : value.items) if (HasModuleNodes(child, depth + 1)) return true;
        }
        return false;
    }

    bool HasModuleNodes() const { return HasModuleNodes(document_); }

    static bool ValidateJson(const Json& value, std::wstring* error = nullptr,
                             std::vector<RuntimeDiagnostic>* diagnostics = nullptr) {
        try {
            std::vector<RuntimeDiagnostic> warnings;
            ZufyUI::decl::runtime_detail::Document parsed(value, warnings);
            if (diagnostics) *diagnostics = std::move(warnings);
            return true;
        } catch (const std::wstring& failure) {
            if (error) *error = failure;
            return false;
        } catch (const ZufyUI::decl::runtime_detail::RuntimeFailure& failure) {
            if (error) *error = failure.detail;
            return false;
        } catch (const std::exception& failure) {
            if (error) error->assign(failure.what(), failure.what() + std::char_traits<char>::length(failure.what()));
            return false;
        }
    }

    bool Validate(std::wstring* error = nullptr, std::vector<RuntimeDiagnostic>* diagnostics = nullptr) const {
        if (HasModuleNodes()) return DocumentSchemaShape(document_, error);
        return ValidateJson(document_, error, diagnostics);
    }

    static bool DocumentSchemaShape(const Json& document, std::wstring* error = nullptr) {
        if (document.kind != Json::Object) { if (error) *error = L"UI document must be an object"; return false; }
        auto schema = document.members.find(L"schema");
        if (schema == document.members.end() || schema->second.kind != Json::String ||
            schema->second.text != L"zufyui.ui.v1") {
            if (error) *error = L"Expected schema zufyui.ui.v1";
            return false;
        }
        auto root = document.members.find(L"root");
        if (root == document.members.end() || root->second.kind != Json::Object) {
            if (error) *error = L"Missing root object";
            return false;
        }
        return true;
    }

    bool LoadJson(std::wstring_view source, std::wstring* error = nullptr) {
        try {
            Json candidate = Parse(source);
            std::wstring why;
            if (HasModuleNodes(candidate)) {
                if (!DocumentSchemaShape(candidate, &why)) { if (error) *error = why; return false; }
            } else if (!ValidateJson(candidate, &why)) {
                if (error) *error = why;
                return false;
            }
            document_ = std::move(candidate);
            undo_.clear(); redo_.clear(); coalesce_.clear();
            return true;
        } catch (const std::wstring& failure) {
            if (error) *error = failure;
            return false;
        } catch (const ZufyUI::decl::runtime_detail::RuntimeFailure& failure) {
            if (error) *error = failure.detail;
            return false;
        }
    }

    // Live JSON editor path: a valid edit replaces the document and coalesces
    // repeated keystrokes into one undo entry. Invalid input keeps the last
    // valid document and preview.
    DocumentEditResult ReplaceJson(std::wstring_view source, bool coalesce = true) {
        DocumentEditResult result;
        try {
            Json candidate = Parse(source);
            std::wstring why;
            if (!HasModuleNodes(candidate)) {
                if (!ValidateJson(candidate, &why)) {
                    result.error = why.empty() ? L"Invalid zufyui.ui.v1 document" : why;
                    return result;
                }
            } else if (!DocumentSchemaShape(candidate, &why)) {
                result.error = why; return result;
            }
            if (JsonEqual(candidate, document_)) { result.ok = true; return result; }
            result.ok = Commit(std::move(candidate), coalesce ? std::wstring(L"json-editor") : std::wstring(),
                               &result.error, true);
            return result;
        } catch (const std::wstring& failure) {
            result.error = failure;
            return result;
        } catch (const ZufyUI::decl::runtime_detail::RuntimeFailure& failure) {
            result.error = failure.detail;
            return result;
        }
    }

    bool CanUndo() const noexcept { return !undo_.empty(); }
    bool CanRedo() const noexcept { return !redo_.empty(); }
    std::size_t UndoDepth() const noexcept { return undo_.size(); }
    std::size_t RedoDepth() const noexcept { return redo_.size(); }
    void EndEdit() noexcept { coalesce_.clear(); }

    bool Undo() {
        if (undo_.empty()) return false;
        Json previous = std::move(undo_.back());
        undo_.pop_back();
        redo_.push_back(std::move(document_));
        document_ = std::move(previous);
        coalesce_.clear();
        return true;
    }

    bool Redo() {
        if (redo_.empty()) return false;
        Json next = std::move(redo_.back());
        redo_.pop_back();
        undo_.push_back(std::move(document_));
        document_ = std::move(next);
        coalesce_.clear();
        return true;
    }

    std::wstring RootId() const {
        auto it = document_.members.find(L"root");
        if (it == document_.members.end() || it->second.kind != Json::Object) return {};
        auto id = it->second.members.find(L"id");
        return id != it->second.members.end() && id->second.kind == Json::String ? id->second.text : std::wstring();
    }

    const Json* Find(std::wstring_view id) const {
        auto it = document_.members.find(L"root");
        return it == document_.members.end() ? nullptr : FindIn(it->second, id);
    }

    Json* FindMutable(std::wstring_view id) {
        auto it = document_.members.find(L"root");
        return it == document_.members.end() ? nullptr : FindInMutable(it->second, id);
    }

    std::vector<std::wstring> ChildIds(std::wstring_view id) const {
        std::vector<std::wstring> result;
        const Json* node = Find(id);
        if (!node || node->kind != Json::Object) return result;
        auto it = node->members.find(L"children");
        if (it == node->members.end() || it->second.kind != Json::Array) return result;
        for (const auto& child : it->second.items) {
            if (child.kind == Json::Object) {
                auto childId = child.members.find(L"id");
                if (childId != child.members.end() && childId->second.kind == Json::String)
                    result.push_back(childId->second.text);
            }
        }
        return result;
    }

    bool ParentIdOf(std::wstring_view id, std::wstring& parentId) const {
        auto it = document_.members.find(L"root");
        return it != document_.members.end() && ParentIdIn(it->second, id, parentId);
    }

    int IndexOf(std::wstring_view id) const {
        std::wstring parentId;
        if (!ParentIdOf(id, parentId)) return -1;
        const auto ids = ChildIds(parentId);
        for (std::size_t i = 0; i < ids.size(); ++i) if (ids[i] == id) return static_cast<int>(i);
        return -1;
    }

    std::size_t NodeCount() const {
        auto it = document_.members.find(L"root");
        return it == document_.members.end() ? 0 : CountIn(it->second);
    }

    int DepthOf(std::wstring_view id) const {
        auto it = document_.members.find(L"root");
        return it == document_.members.end() ? -1 : DepthIn(it->second, id, 0);
    }

    std::wstring TypeOf(std::wstring_view id) const {
        const Json* node = Find(id);
        return node ? FieldString(*node, L"type") : std::wstring();
    }

    const Json* Property(std::wstring_view id, std::wstring_view key) const {
        const Json* node = Find(id);
        if (!node || node->kind != Json::Object) return nullptr;
        auto props = node->members.find(L"props");
        if (props == node->members.end() || props->second.kind != Json::Object) return nullptr;
        auto value = props->second.members.find(std::wstring(key));
        return value == props->second.members.end() ? nullptr : &value->second;
    }

    std::wstring StyleOf(std::wstring_view id) const {
        const Json* node = Find(id);
        return node ? FieldString(*node, L"style") : std::wstring();
    }

    std::wstring CommandOf(std::wstring_view id) const {
        const Json* node = Find(id);
        return node ? FieldString(*node, L"command") : std::wstring();
    }

    std::vector<std::wstring> StyleNames() const {
        std::vector<std::wstring> result;
        auto it = document_.members.find(L"styles");
        if (it != document_.members.end() && it->second.kind == Json::Object)
            for (const auto& [key, unused] : it->second.members) { (void)unused; result.push_back(key); }
        return result;
    }

    std::wstring BindingOf(std::wstring_view id, std::wstring_view property) const {
        const Json* node = Find(id);
        if (!node || node->kind != Json::Object) return {};
        auto bind = node->members.find(L"bind");
        if (bind == node->members.end() || bind->second.kind != Json::Object) return {};
        auto it = bind->second.members.find(std::wstring(property));
        return it != bind->second.members.end() && it->second.kind == Json::String ? it->second.text : std::wstring();
    }

    DocumentEditResult SetProperty(std::wstring_view id, std::wstring_view key, const Json& value,
                                   bool coalesce = true) {
        DocumentEditResult result;
        if (HasModuleNodes()) { result.error = L"Module-backed documents are edited through raw JSON"; return result; }
        Json candidate = document_;
        Json* node = FindInMutableObject(candidate, id);
        if (!node) { result.error = L"Unknown node " + std::wstring(id); return result; }
        const std::wstring type = FieldString(*node, L"type");
        try {
            if (key == L"checked") {
                if ((type != L"CheckBox" && type != L"ToggleSwitch") || value.kind != Json::Boolean)
                    throw ZufyUI::decl::runtime_detail::RuntimeFailure(L"checked expects a boolean on CheckBox/ToggleSwitch");
            } else {
                (void)ZufyUI::decl::runtime_detail::ValidateProperty(type, std::wstring(key), value);
            }
        } catch (const std::wstring& failure) {
            result.error = failure; return result;
        } catch (const ZufyUI::decl::runtime_detail::RuntimeFailure& failure) {
            result.error = failure.detail; return result;
        }
        if (!node->members.contains(L"props")) node->members[L"props"] = Json{};
        node->members[L"props"].members[std::wstring(key)] = value;
        const std::wstring tag = coalesce ? L"prop:" + std::wstring(id) + L":" + std::wstring(key) : std::wstring();
        result.ok = Commit(std::move(candidate), tag, &result.error);
        return result;
    }

    DocumentEditResult SetPropertyText(std::wstring_view id, std::wstring_view key,
                                       std::wstring_view text, bool coalesce = true) {
        DocumentEditResult result;
        PropertyInfo info;
        if (!DescribeProperty(TypeOf(id), key, info)) {
            result.error = L"Unknown property " + std::wstring(key) + L" for " + TypeOf(id);
            return result;
        }
        const std::wstring_view kind(info.kind);
        if (kind == L"string" || kind == L"date" || kind == L"time" || kind == L"dateTime") {
            if (kind == L"string" && text.size() > static_cast<std::size_t>(info.high)) {
                result.error = L"Text is too long"; return result;
            }
            return SetProperty(id, key, StringValue(std::wstring(text)), coalesce);
        }
        if (kind == L"color") {
            if (!ValidColor(text)) { result.error = L"Expected #RRGGBB or #AARRGGBB"; return result; }
            return SetProperty(id, key, StringValue(std::wstring(text)), coalesce);
        }
        if (kind == L"stringList" || kind == L"numberList" || kind == L"json") {
            try {
                Json parsed = Parse(text);
                return SetProperty(id, key, std::move(parsed), coalesce);
            } catch (const std::wstring& failure) {
                result.error = failure; return result;
            } catch (const ZufyUI::decl::runtime_detail::RuntimeFailure& failure) {
                result.error = failure.detail; return result;
            }
        }
        if (kind == L"edges") {
            std::wstring normalized(text);
            for (wchar_t& ch : normalized) if (ch == L'[' || ch == L']' || ch == L',') ch = L' ';
            std::wistringstream input(normalized);
            input.imbue(std::locale::classic());
            std::vector<Json> edges;
            for (int i = 0; i < 4; ++i) {
                float number = 0;
                if (!(input >> number) || !std::isfinite(number) || number < info.low || number > info.high) {
                    result.error = L"margin expects four numbers: left top right bottom"; return result;
                }
                edges.push_back(NumberValue(number));
            }
            std::wstring trailing;
            if (input >> trailing) { result.error = L"margin expects exactly four numbers"; return result; }
            return SetProperty(id, key, ArrayValue(std::move(edges)), coalesce);
        }
        if (kind == L"boolean") {
            if (text == L"true" || text == L"1") return SetProperty(id, key, BooleanValue(true), coalesce);
            if (text == L"false" || text == L"0") return SetProperty(id, key, BooleanValue(false), coalesce);
            result.error = L"Expected true or false"; return result;
        }
        float number = 0;
        if (!ParseNumber(text, number) || number < info.low || number > info.high) {
            result.error = L"Number outside " + FormatNumber(info.low) + L" .. " + FormatNumber(info.high);
            return result;
        }
        if (kind == L"integer" && number != std::floor(number)) {
            result.error = L"Expected an integer"; return result;
        }
        return SetProperty(id, key, NumberValue(number), coalesce);
    }

    DocumentEditResult RemoveProperty(std::wstring_view id, std::wstring_view key) {
        DocumentEditResult result;
        if (HasModuleNodes()) { result.error = L"Module-backed documents are edited through raw JSON"; return result; }
        Json candidate = document_;
        Json* node = FindInMutableObject(candidate, id);
        if (!node) { result.error = L"Unknown node " + std::wstring(id); return result; }
        auto props = node->members.find(L"props");
        if (props != node->members.end() && props->second.kind == Json::Object) {
            props->second.members.erase(std::wstring(key));
            if (props->second.members.empty()) node->members.erase(L"props");
        }
        result.ok = Commit(std::move(candidate), {}, &result.error);
        return result;
    }

    DocumentEditResult SetStyle(std::wstring_view id, std::wstring name) {
        DocumentEditResult result;
        if (HasModuleNodes()) { result.error = L"Module-backed documents are edited through raw JSON"; return result; }
        Json candidate = document_;
        Json* node = FindInMutableObject(candidate, id);
        if (!node) { result.error = L"Unknown node " + std::wstring(id); return result; }
        if (name.empty()) node->members.erase(L"style");
        else {
            auto styles = candidate.members.find(L"styles");
            if (styles == candidate.members.end() || styles->second.kind != Json::Object ||
                !styles->second.members.contains(name)) {
                result.error = L"Unknown style " + name; return result;
            }
            node->members[L"style"] = StringValue(name);
        }
        result.ok = Commit(std::move(candidate), {}, &result.error);
        return result;
    }

    DocumentEditResult SetCommand(std::wstring_view id, std::wstring command) {
        DocumentEditResult result;
        if (HasModuleNodes()) { result.error = L"Module-backed documents are edited through raw JSON"; return result; }
        Json candidate = document_;
        Json* node = FindInMutableObject(candidate, id);
        if (!node) { result.error = L"Unknown node " + std::wstring(id); return result; }
        if (FieldString(*node, L"type") != L"Button") { result.error = L"command is only valid on Button"; return result; }
        if (command.empty()) node->members.erase(L"command");
        else {
            if (!ZufyUI::decl::runtime_detail::Name(command)) { result.error = L"Invalid command name"; return result; }
            node->members[L"command"] = StringValue(command);
        }
        result.ok = Commit(std::move(candidate), {}, &result.error);
        return result;
    }

    DocumentEditResult SetBinding(std::wstring_view id, std::wstring property, std::wstring key) {
        DocumentEditResult result;
        if (HasModuleNodes()) { result.error = L"Module-backed documents are edited through raw JSON"; return result; }
        Json candidate = document_;
        Json* node = FindInMutableObject(candidate, id);
        if (!node) { result.error = L"Unknown node " + std::wstring(id); return result; }
        if (key.empty()) {
            auto bind = node->members.find(L"bind");
            if (bind != node->members.end() && bind->second.kind == Json::Object) {
                bind->second.members.erase(property);
                if (bind->second.members.empty()) node->members.erase(L"bind");
            }
        } else {
            if (!ZufyUI::decl::runtime_detail::Name(key)) { result.error = L"Invalid binding key"; return result; }
            auto props = node->members.find(L"props");
            if (props != node->members.end() && props->second.members.contains(property)) {
                result.error = L"A bound property cannot also have a direct props value"; return result;
            }
            if (!node->members.contains(L"bind")) node->members[L"bind"] = Json{};
            node->members[L"bind"].members[property] = StringValue(key);
        }
        result.ok = Commit(std::move(candidate), {}, &result.error);
        return result;
    }

    bool AcceptsChild(std::wstring_view parentType, std::wstring_view childType, std::size_t count) const {
        const ComponentInfo* parent = FindComponent(parentType);
        if (!parent || !parent->acceptsChildren) return false;
        if (parentType == L"PageHost") return childType == L"Page";
        if (parent->singleChild) return count < 1;
        return true;
    }

    std::wstring ChooseParent(std::wstring_view selected, std::wstring_view childType) const {
        const Json* selectedNode = Find(selected);
        if (selectedNode) {
            const std::wstring selectedType = FieldString(*selectedNode, L"type");
            if (AcceptsChild(selectedType, childType, ChildIds(selected).size())) return std::wstring(selected);
        }
        std::wstring current(selected);
        while (!current.empty()) {
            std::wstring parentId;
            if (!ParentIdOf(current, parentId)) break;
            const Json* parent = Find(parentId);
            if (parent) {
                const std::wstring parentType = FieldString(*parent, L"type");
                if (AcceptsChild(parentType, childType, ChildIds(parentId).size())) return parentId;
            }
            current = parentId;
        }
        return RootId();
    }

    static bool IsContainerType(std::wstring_view type) {
        const ComponentInfo* info = FindComponent(type);
        return info && info->acceptsChildren;
    }

    std::wstring AddNode(std::wstring_view parentId, std::wstring_view type, std::wstring* error = nullptr) {
        const ComponentInfo* info = FindComponent(type);
        if (!info) { if (error) *error = L"Unknown component " + std::wstring(type); return {}; }
        if (!HasModuleNodes() && !AcceptsChild(TypeOf(parentId), type, ChildIds(parentId).size())) {
            if (error) *error = L"Parent does not accept this child"; return {};
        }
        if (type == L"Page" && TypeOf(parentId) != L"PageHost" && !HasModuleNodes()) {
            if (error) *error = L"Page can only be added inside PageHost"; return {};
        }
        Json candidate = document_;
        Json* parent = FindInMutableObject(candidate, parentId);
        if (!parent) { if (error) *error = L"Unknown parent " + std::wstring(parentId); return {}; }
        const std::wstring id = NextNodeId(*parent, type, candidate);
        Json child = MakeDefaultNode(id, type, candidate);
        if (!parent->members.contains(L"children")) parent->members[L"children"] = ArrayValue();
        parent->members[L"children"].items.push_back(std::move(child));
        std::wstring why;
        if (!Commit(std::move(candidate), {}, &why, true)) { if (error) *error = why; return {}; }
        return id;
    }

    bool RemoveNode(std::wstring_view id, std::wstring* error = nullptr) {
        if (id == RootId()) { if (error) *error = L"The root node cannot be removed"; return false; }
        if (HasModuleNodes()) { if (error) *error = L"Module-backed documents are edited through raw JSON"; return false; }
        Json candidate = document_;
        Location where = LocateIn(candidate.members[L"root"], id);
        if (!where.node || !where.parent) { if (error) *error = L"Unknown node"; return false; }
        auto& children = where.parent->members[L"children"].items;
        children.erase(children.begin() + static_cast<std::ptrdiff_t>(where.index));
        if (children.empty()) where.parent->members.erase(L"children");
        return Commit(std::move(candidate), {}, error);
    }

    bool MoveBy(std::wstring_view id, int delta, std::wstring* error = nullptr) {
        if (HasModuleNodes()) { if (error) *error = L"Module-backed documents are edited through raw JSON"; return false; }
        Json candidate = document_;
        Location where = LocateIn(candidate.members[L"root"], id);
        if (!where.node || !where.parent) return false;
        auto& children = where.parent->members[L"children"].items;
        const int target = static_cast<int>(where.index) + delta;
        if (target < 0 || target >= static_cast<int>(children.size()) || delta == 0) return false;
        std::swap(children[where.index], children[static_cast<std::size_t>(target)]);
        return Commit(std::move(candidate), {}, error);
    }

    bool MoveOutdent(std::wstring_view id, std::wstring* error = nullptr) {
        if (id == RootId()) return false;
        if (HasModuleNodes()) { if (error) *error = L"Module-backed documents are edited through raw JSON"; return false; }
        std::wstring parentNodeId, aboveId;
        if (!ParentIdOf(id, parentNodeId) || parentNodeId == RootId() || !ParentIdOf(parentNodeId, aboveId)) {
            if (error) *error = L"No parent above this container"; return false;
        }
        Json candidate = document_;
        Location child = LocateIn(candidate.members[L"root"], id);
        Location container = LocateIn(candidate.members[L"root"], parentNodeId);
        if (!child.node || !child.parent) {
            if (error) *error = !child.node ? L"Cannot locate moved node" : L"Moved node has no parent record"; return false;
        }
        if (!container.node || !container.parent) {
            if (error) *error = L"Cannot locate parent container"; return false;
        }
        auto& from = child.parent->members[L"children"].items;
        Json moved = std::move(from[child.index]);
        from.erase(from.begin() + static_cast<std::ptrdiff_t>(child.index));
        if (from.empty()) child.parent->members.erase(L"children");
        // container.parent is the grandparent node; insert after its parent item.
        auto& to = container.parent->members[L"children"].items;
        const std::size_t pos = (std::min)(to.size(), container.index + 1);
        to.insert(to.begin() + static_cast<std::ptrdiff_t>(pos), std::move(moved));
        return Commit(std::move(candidate), {}, error);
    }

    bool Indent(std::wstring_view id, std::wstring* error = nullptr) {
        const int index = IndexOf(id);
        if (index <= 0) { if (error) *error = L"No previous sibling to parent into"; return false; }
        std::wstring parentId;
        if (!ParentIdOf(id, parentId)) return false;
        const auto siblings = ChildIds(parentId);
        const std::wstring targetParent = siblings[static_cast<std::size_t>(index - 1)];
        if (!IsContainerType(TypeOf(targetParent)) || (!HasModuleNodes() &&
            !AcceptsChild(TypeOf(targetParent), TypeOf(id), ChildIds(targetParent).size()))) {
            if (error) *error = L"Previous sibling is not an available container"; return false;
        }
        return MoveTo(id, targetParent, ChildIds(targetParent).size(), error);
    }

    bool MoveTo(std::wstring_view id, std::wstring_view newParent, std::size_t index,
                std::wstring* error = nullptr) {
        if (id == RootId()) return false;
        if (HasModuleNodes()) { if (error) *error = L"Module-backed documents are edited through raw JSON"; return false; }
        Json candidate = document_;
        Location old = LocateIn(candidate.members[L"root"], id);
        if (!old.node || !old.parent) return false;
        Json* target = FindInMutableObject(candidate, newParent);
        if (!target) { if (error) *error = L"Unknown target container"; return false; }
        for (const Json* cursor = target; cursor; ) {
            const std::wstring cursorId = FieldString(*cursor, L"id");
            if (cursorId == id) { if (error) *error = L"Cannot move a node into itself"; return false; }
            std::wstring parentId;
            if (!ParentIdIn(candidate.At(L"root"), cursorId, parentId)) break;
            cursor = FindIn(candidate.At(L"root"), parentId);
        }
        auto& from = old.parent->members[L"children"].items;
        Json moved = std::move(from[old.index]);
        from.erase(from.begin() + static_cast<std::ptrdiff_t>(old.index));
        if (from.empty()) old.parent->members.erase(L"children");
        // Re-resolve after erase: vectors may have reallocated or shifted.
        Json* freshTarget = FindInMutableObject(candidate, newParent);
        if (!freshTarget) return false;
        if (!freshTarget->members.contains(L"children")) freshTarget->members[L"children"] = ArrayValue();
        auto& to = freshTarget->members[L"children"].items;
        to.insert(to.begin() + static_cast<std::ptrdiff_t>((std::min)(index, to.size())), std::move(moved));
        return Commit(std::move(candidate), {}, error);
    }

    static std::wstring FormatNumber(float value) {
        std::wostringstream out;
        out.imbue(std::locale::classic());
        out << std::setprecision(9) << value;
        return out.str();
    }

    void ResetSample() {
        document_ = MakeResponsiveSample();
        undo_.clear(); redo_.clear(); coalesce_.clear();
    }

    static Json MakeResponsiveSample() {
        return Parse(LR"ZUFYUI({
  "schema": "zufyui.ui.v1",
  "window": {
    "title": "ZufyUI Responsive Preview",
    "width": 720,
    "height": 640,
    "minWidth": 320,
    "minHeight": 420,
    "resizable": true
  },
  "styles": {
    "title": { "fontSize": 25, "fontWeight": 600 },
    "primary": { "height": 36, "radius": 8, "hoverSeconds": 0.16 }
  },
  "root": {
    "id": "app",
    "type": "Responsive",
    "layout": {
      "base": { "mode": "grid", "columns": 2, "gap": 16 },
      "breakpoints": [ { "maxWidth": 620, "set": { "columns": 1 } } ]
    },
    "children": [
      {
        "id": "intro",
        "type": "ColumnBox",
        "props": { "spacing": 10, "fillWidth": true },
        "children": [
          { "id": "title", "type": "Label", "style": "title", "props": { "text": "ZufyUI vNext" } },
          { "id": "subtitle", "type": "Label", "props": { "text": "zufyui.ui.v1 · 响应式布局 · Runtime 实时预览", "fontSize": 13 } },
          { "id": "divider", "type": "ProgressBar", "props": { "value": 0.72, "fillWidth": true, "height": 8 } },
          { "id": "hint", "type": "Label", "props": { "text": "调整窗口宽度：720 DIP 双栏，小于 620 DIP 自动单栏。", "fontSize": 13 } }
        ]
      },
      {
        "id": "formCard",
        "type": "Card",
        "props": { "padding": 18, "radius": 14, "fillWidth": true },
        "children": [
          {
            "id": "form",
            "type": "ColumnBox",
            "props": { "spacing": 10, "fillWidth": true },
            "children": [
              { "id": "formTitle", "type": "Label", "props": { "text": "快速配置", "fontSize": 17, "fontWeight": 600 } },
              { "id": "name", "type": "TextBox", "props": { "placeholder": "项目名称", "height": 36, "fillWidth": true } },
              { "id": "layoutChoice", "type": "ComboBox", "items": [ "自动布局", "桌面布局", "移动布局" ], "props": { "selectedIndex": 0, "height": 36, "fillWidth": true } },
              { "id": "density", "type": "RowBox", "props": { "spacing": 10, "fillWidth": true }, "children": [
                { "id": "densityLabel", "type": "Label", "props": { "text": "信息密度", "width": 78 } },
                { "id": "densityValue", "type": "Slider", "props": { "value": 42, "step": 1, "width": 180, "height": 28 } }
              ] },
              { "id": "compact", "type": "CheckBox", "props": { "label": "紧凑模式" } },
              { "id": "actions", "type": "RowBox", "props": { "spacing": 8, "fillWidth": true }, "children": [
                { "id": "apply", "type": "Button", "style": "primary", "command": "apply", "props": { "text": "应用", "fillWidth": true } },
                { "id": "reset", "type": "Button", "style": "primary", "command": "reset", "props": { "text": "重置", "fillWidth": true } }
              ] }
            ]
          }
        ]
      }
    ]
  }
})ZUFYUI");
    }

private:
    Json document_;
    std::vector<Json> undo_;
    std::vector<Json> redo_;
    std::wstring coalesce_;

    static std::wstring FieldString(const Json& object, std::wstring_view key) {
        if (object.kind != Json::Object) return {};
        auto it = object.members.find(std::wstring(key));
        return it != object.members.end() && it->second.kind == Json::String ? it->second.text : std::wstring();
    }

    static const Json* FindIn(const Json& node, std::wstring_view id) {
        if (node.kind != Json::Object) return nullptr;
        auto nodeId = node.members.find(L"id");
        if (nodeId != node.members.end() && nodeId->second.kind == Json::String && nodeId->second.text == id) return &node;
        auto children = node.members.find(L"children");
        if (children == node.members.end() || children->second.kind != Json::Array) return nullptr;
        for (const auto& child : children->second.items) if (const Json* found = FindIn(child, id)) return found;
        return nullptr;
    }

    static Json* FindInMutable(Json& node, std::wstring_view id) {
        if (node.kind != Json::Object) return nullptr;
        auto nodeId = node.members.find(L"id");
        if (nodeId != node.members.end() && nodeId->second.kind == Json::String && nodeId->second.text == id) return &node;
        auto children = node.members.find(L"children");
        if (children == node.members.end() || children->second.kind != Json::Array) return nullptr;
        for (auto& child : children->second.items) if (Json* found = FindInMutable(child, id)) return found;
        return nullptr;
    }

    static Json* FindInMutableObject(Json& document, std::wstring_view id) {
        auto root = document.members.find(L"root");
        return root == document.members.end() ? nullptr : FindInMutable(root->second, id);
    }

    struct Location {
        Json* node = nullptr;
        Json* parent = nullptr;
        std::size_t index = 0;
    };

    static Location LocateIn(Json& node, std::wstring_view id) {
        auto children = node.members.find(L"children");
        if (children != node.members.end() && children->second.kind == Json::Array) {
            for (std::size_t i = 0; i < children->second.items.size(); ++i) {
                Json& child = children->second.items[i];
                if (FieldString(child, L"id") == id) return Location{ &child, &node, i };
                Location nested = LocateIn(child, id);
                if (nested.node) return nested;
            }
        }
        return {};
    }

    static std::size_t CountIn(const Json& node) {
        if (node.kind != Json::Object) return 0;
        std::size_t count = node.members.contains(L"id") ? 1u : 0u;
        auto children = node.members.find(L"children");
        if (children != node.members.end() && children->second.kind == Json::Array)
            for (const auto& child : children->second.items) count += CountIn(child);
        return count;
    }

    static bool ParentIdIn(const Json& node, std::wstring_view id, std::wstring& parentId) {
        if (node.kind != Json::Object) return false;
        auto children = node.members.find(L"children");
        if (children == node.members.end() || children->second.kind != Json::Array) return false;
        for (const auto& child : children->second.items) {
            if (child.kind == Json::Object) {
                auto cid = child.members.find(L"id");
                if (cid != child.members.end() && cid->second.kind == Json::String && cid->second.text == id) {
                    parentId = FieldString(node, L"id"); return true;
                }
            }
            if (ParentIdIn(child, id, parentId)) return true;
        }
        return false;
    }

    static int DepthIn(const Json& node, std::wstring_view id, int depth) {
        if (FieldString(node, L"id") == id) return depth;
        auto children = node.members.find(L"children");
        if (children != node.members.end() && children->second.kind == Json::Array)
            for (const auto& child : children->second.items) {
                const int found = DepthIn(child, id, depth + 1);
                if (found >= 0) return found;
            }
        return -1;
    }

    bool Commit(Json candidate, std::wstring coalesce, std::wstring* error, bool allowModules = false) {
        if (JsonEqual(candidate, document_)) {
            if (error) error->clear();
            return true;
        }
        if (HasModuleNodes(candidate)) {
            if (!allowModules) {
                if (error) *error = L"Module-backed documents are edited through raw JSON";
                return false;
            }
        } else {
            std::wstring why;
            if (!ValidateJson(candidate, &why)) {
                if (error) *error = why;
                return false;
            }
        }
        if (coalesce.empty() || coalesce != coalesce_) {
            undo_.push_back(document_);
            if (undo_.size() > kMaxHistory) undo_.erase(undo_.begin());
            redo_.clear();
        }
        document_ = std::move(candidate);
        coalesce_ = std::move(coalesce);
        return true;
    }

    static std::wstring NextNodeId(const Json& parent, std::wstring_view type, const Json& document) {
        (void)parent;
        std::wstring base(type);
        for (wchar_t& ch : base) ch = static_cast<wchar_t>(std::towlower(ch));
        if (base == L"columnbox") base = L"column";
        else if (base == L"rowbox") base = L"row";
        else if (base == L"toggleswitch") base = L"toggle";
        else if (base == L"combobox") base = L"combo";
        else if (base == L"numberbox") base = L"number";
        else if (base == L"progressbar") base = L"progress";
        else if (base == L"scrollviewer") base = L"scroll";
        else if (base == L"pagehost") base = L"pages";
        for (std::uint32_t i = 1; i < 1000000; ++i) {
            const std::wstring candidate = i == 1 ? base : base + std::to_wstring(i);
            if (!FindIn(document.At(L"root"), candidate)) return candidate;
        }
        return base + L"new";
    }

    static Json MakeDefaultNode(const std::wstring& id, std::wstring_view type, const Json& document) {
        Json node;
        node.members[L"id"] = StringValue(id);
        node.members[L"type"] = StringValue(std::wstring(type));
        auto prop = [&](const wchar_t* key, Json value) { node.members[L"props"].members[key] = std::move(value); };
        if (type == L"Responsive") {
            node.members[L"layout"].members[L"base"].members[L"mode"] = StringValue(L"column");
            node.members[L"layout"].members[L"base"].members[L"gap"] = NumberValue(12);
        } else if (type == L"ColumnBox" || type == L"RowBox") {
            prop(L"spacing", NumberValue(10)); prop(L"fillWidth", BooleanValue(true));
        } else if (type == L"Card") {
            prop(L"padding", NumberValue(16)); prop(L"radius", NumberValue(12)); prop(L"fillWidth", BooleanValue(true));
            AppendDefaultContent(node, document);
        } else if (type == L"ScrollViewer") {
            prop(L"fillWidth", BooleanValue(true)); prop(L"height", NumberValue(220));
            AppendDefaultContent(node, document);
        } else if (type == L"Page") {
            prop(L"padding", NumberValue(16)); AppendDefaultContent(node, document);
        } else if (type == L"PageHost") {
            node.members[L"children"] = ArrayValue();
        } else if (type == L"Label") {
            prop(L"text", StringValue(L"标签文本")); prop(L"fontSize", NumberValue(16));
        } else if (type == L"Button") {
            prop(L"text", StringValue(L"按钮")); prop(L"height", NumberValue(36));
        } else if (type == L"TextBox") {
            prop(L"placeholder", StringValue(L"请输入内容")); prop(L"height", NumberValue(36)); prop(L"fillWidth", BooleanValue(true));
        } else if (type == L"CheckBox") {
            prop(L"label", StringValue(L"复选项"));
        } else if (type == L"ToggleSwitch") {
            prop(L"label", StringValue(L"开关项"));
        } else if (type == L"Slider") {
            prop(L"value", NumberValue(40)); prop(L"width", NumberValue(220)); prop(L"height", NumberValue(28));
        } else if (type == L"NumberBox") {
            prop(L"value", NumberValue(10)); prop(L"height", NumberValue(36)); prop(L"fillWidth", BooleanValue(true));
        } else if (type == L"ComboBox") {
            node.members[L"items"] = ArrayValue({ StringValue(L"选项 A"), StringValue(L"选项 B"), StringValue(L"选项 C") });
            prop(L"selectedIndex", NumberValue(0)); prop(L"height", NumberValue(36)); prop(L"fillWidth", BooleanValue(true));
        } else if (type == L"ProgressBar") {
            prop(L"value", NumberValue(0.6f)); prop(L"height", NumberValue(10)); prop(L"fillWidth", BooleanValue(true));
        } else {
            // Controls contributed by the expanded runtime registry. Use only
            // generic layout props here so Runtime property validation remains
            // authoritative for each new widget's typed fields.
            const ComponentInfo* info = FindComponent(type);
            const std::wstring group = info ? info->group : std::wstring();
            float w = 240.0f, h = 36.0f;
            bool fill = false;
            bool withContent = false;
            if (group == L"布局") {
                w = 420.0f; h = 220.0f; fill = true;
                if (type == L"LayoutHost" || type == L"Expander") { withContent = true; }
                if (type == L"Expander") { w = 360.0f; h = 180.0f; fill = false; }
                else if (type == L"ExpanderHeader") { w = 360.0f; h = 44.0f; fill = false; }
                else if (type == L"Drawer") { w = 320.0f; }
            } else if (group == L"数据视图" || group == L"图表" || group == L"平台宿主") {
                w = 420.0f; h = 220.0f; fill = true;
            } else if (group == L"专业组件") {
                w = 420.0f; h = type == L"RibbonBar" ? 92.0f : 220.0f; fill = true;
            } else if (group == L"绘图") {
                w = 320.0f; h = 200.0f;
            } else if (group == L"窗口元素") {
                if (type == L"CaptionButton") { w = 44.0f; h = 32.0f; }
                else { w = 420.0f; h = 44.0f; fill = true; }
            } else if (type == L"ScrollBar") { w = 200.0f; h = 16.0f; }
            else if (type == L"SplitButton") { w = 140.0f; }
            else if (type == L"TextEdit") { w = 320.0f; h = 120.0f; }
            else if (type == L"RangeSlider") { w = 260.0f; h = 30.0f; }
            else if (type == L"ProgressRing") { w = 48.0f; h = 48.0f; }
            else if (type == L"RadioGroup") { w = 280.0f; h = 120.0f; }
            else if (type == L"Calendar") { w = 300.0f; h = 280.0f; }
            else if (type == L"DateRangePicker") { w = 300.0f; }
            else if (type == L"MenuBar") { w = 420.0f; h = 40.0f; fill = true; }
            else if (type == L"StatusBar") { w = 420.0f; h = 28.0f; fill = true; }
            else if (type == L"TabView") { w = 420.0f; h = 240.0f; fill = true; }
            else if (type == L"NavigationView") { w = 420.0f; h = 280.0f; fill = true; }
            else if (type == L"SettingsList") { w = 340.0f; h = 220.0f; }
            else if (type == L"Breadcrumb") { w = 360.0f; h = 32.0f; }
            else if (type == L"Pagination") { w = 260.0f; }
            else if (type == L"Stepper") { w = 360.0f; h = 56.0f; }
            else if (type == L"InfoBar") { w = 420.0f; h = 56.0f; fill = true; }
            else if (type == L"Notification") { w = 340.0f; h = 72.0f; }
            else if (type == L"Badge") { w = 64.0f; h = 24.0f; }
            else if (type == L"Tag") { w = 88.0f; h = 26.0f; }
            else if (type == L"Skeleton") { w = 260.0f; h = 20.0f; }
            else if (type == L"EmptyState") { w = 360.0f; h = 180.0f; fill = true; }
            else if (type == L"ToastStack") { w = 340.0f; h = 160.0f; }
            else if (type == L"FontIcon") { w = 32.0f; h = 32.0f; }
            else if (type == L"SegmentedControl") { w = 280.0f; h = 34.0f; }
            else if (type == L"Rating") { w = 180.0f; h = 32.0f; }
            else if (type == L"ColorPalette") { w = 260.0f; h = 150.0f; }
            else if (type == L"HotKeyBox") { w = 200.0f; }
            else if (type == L"ShortcutRecorder") { w = 240.0f; }
            else if (type == L"TagInput") { w = 300.0f; }
            else if (type == L"FormField") { w = 300.0f; h = 56.0f; }
            else if (type == L"PathPicker") { w = 360.0f; h = 40.0f; }
            else if (type == L"FileDropZone") { w = 360.0f; h = 120.0f; }
            // Representative content for newly registered controls so a palette
            // insertion is visible and inspectable immediately.
            if (type == L"SplitButton") prop(L"text", StringValue(L"拆分按钮"));
            else if (type == L"TextEdit") { prop(L"text", StringValue(L"多行文本编辑区域")); prop(L"placeholder", StringValue(L"输入多行文本…")); }
            else if (type == L"RangeSlider") { prop(L"low", NumberValue(25)); prop(L"high", NumberValue(75)); }
            else if (type == L"ProgressRing") prop(L"value", NumberValue(0.68f));
            else if (type == L"AutoCompleteBox") { prop(L"placeholder", StringValue(L"输入以搜索")); prop(L"items", ArrayValue({ StringValue(L"Alpha"), StringValue(L"Beta"), StringValue(L"Gamma") })); }
            else if (type == L"RadioButton") prop(L"label", StringValue(L"单选选项 A"));
            else if (type == L"RadioGroup") { prop(L"items", ArrayValue({ StringValue(L"选项 A"), StringValue(L"选项 B"), StringValue(L"选项 C") })); prop(L"selectedIndex", NumberValue(1)); }
            else if (type == L"MenuBar") prop(L"items", ArrayValue({ StringValue(L"文件"), StringValue(L"编辑"), StringValue(L"视图"), StringValue(L"帮助") }));
            else if (type == L"StatusBar") prop(L"items", ArrayValue({ StringValue(L"就绪"), StringValue(L"UTF-8"), StringValue(L"Ln 1, Col 1") }));
            else if (type == L"DatePicker") prop(L"date", StringValue(L"2026-01-15"));
            else if (type == L"TimePicker") prop(L"time", StringValue(L"09:30:00"));
            else if (type == L"DateTimePicker") prop(L"dateTime", StringValue(L"2026-01-15T09:30:00"));
            else if (type == L"DateRangePicker") { prop(L"startDate", StringValue(L"2026-01-01")); prop(L"endDate", StringValue(L"2026-01-31")); }
            else if (type == L"Calendar") prop(L"date", StringValue(L"2026-01-15"));
            else if (type == L"TabView") { prop(L"items", ArrayValue({ StringValue(L"概览"), StringValue(L"详情"), StringValue(L"设置") })); prop(L"selectedIndex", NumberValue(0)); }
            else if (type == L"RibbonBar") { prop(L"items", ArrayValue({ StringValue(L"文件"), StringValue(L"编辑"), StringValue(L"视图") })); prop(L"selectedIndex", NumberValue(0)); }
            else if (type == L"SettingsList") {
                prop(L"items", ArrayValue({ StringValue(L"通用"), StringValue(L"外观"), StringValue(L"高级") }));
                prop(L"subtitles", ArrayValue({ StringValue(L"基础设置"), StringValue(L"主题与字体"), StringValue(L"开发者选项") }));
            }
            else if (type == L"NavigationView") prop(L"items", ArrayValue({ StringValue(L"首页"), StringValue(L"组件"), StringValue(L"设置") }));
            else if (type == L"InfoBar") { prop(L"title", StringValue(L"提示")); prop(L"message", StringValue(L"这是一条信息栏提示")); prop(L"level", NumberValue(0)); }
            else if (type == L"Notification") { prop(L"title", StringValue(L"通知")); prop(L"message", StringValue(L"预览已更新")); prop(L"level", NumberValue(1)); prop(L"durationMs", NumberValue(4000)); }
            else if (type == L"Breadcrumb") prop(L"path", StringValue(L"首页/组件/详情"));
            else if (type == L"Badge") { prop(L"text", StringValue(L"NEW")); prop(L"count", NumberValue(3)); }
            else if (type == L"Tag") { prop(L"text", StringValue(L"标签")); prop(L"selected", BooleanValue(true)); }
            else if (type == L"Pagination") { prop(L"page", NumberValue(1)); prop(L"pageCount", NumberValue(5)); }
            else if (type == L"SegmentedControl") { prop(L"items", ArrayValue({ StringValue(L"日"), StringValue(L"周"), StringValue(L"月") })); prop(L"selectedIndex", NumberValue(1)); }
            else if (type == L"Rating") prop(L"value", NumberValue(4));
            else if (type == L"SearchBox") prop(L"placeholder", StringValue(L"搜索组件…"));
            else if (type == L"ColorPicker") prop(L"color", StringValue(L"#2563EB"));
            else if (type == L"ColorPalette") prop(L"colors", ArrayValue({ StringValue(L"#2563EB"), StringValue(L"#16A34A"), StringValue(L"#DC2626"), StringValue(L"#F59E0B") }));
            else if (type == L"HotKeyBox") prop(L"text", StringValue(L"Ctrl+K"));
            else if (type == L"ShortcutRecorder") prop(L"text", StringValue(L"Ctrl+Shift+P"));
            else if (type == L"TagInput") { prop(L"items", ArrayValue({ StringValue(L"设计"), StringValue(L"响应式"), StringValue(L"Runtime") })); prop(L"placeholder", StringValue(L"添加标签…")); }
            else if (type == L"EmptyState") { prop(L"title", StringValue(L"暂无内容")); prop(L"message", StringValue(L"当前视图没有可显示的数据")); prop(L"action", StringValue(L"刷新")); }
            else if (type == L"ToastStack") prop(L"items", ArrayValue({ StringValue(L"已保存"), StringValue(L"热重载完成") }));
            else if (type == L"ListView") { prop(L"items", ArrayValue({ StringValue(L"列表项 A"), StringValue(L"列表项 B"), StringValue(L"列表项 C") })); prop(L"emptyText", StringValue(L"暂无列表项")); }
            else if (type == L"TableView" || type == L"DataGrid") {
                prop(L"columns", ArrayValue({ StringValue(L"名称"), StringValue(L"状态"), StringValue(L"分组") }));
                prop(L"rows", ArrayValue({ ArrayValue({ StringValue(L"响应式布局"), StringValue(L"启用"), StringValue(L"布局") }),
                    ArrayValue({ StringValue(L"热重载"), StringValue(L"就绪"), StringValue(L"运行时") }),
                    ArrayValue({ StringValue(L"设计器"), StringValue(L"实时"), StringValue(L"工具") }) }));
            }
            else if (type == L"TreeView") { prop(L"headers", ArrayValue({ StringValue(L"名称"), StringValue(L"说明") })); prop(L"nodes", ArrayValue({ StringValue(L"ZufyUI"), StringValue(L"声明式 Runtime"), StringValue(L"设计器") })); }
            else if (type == L"BarChart") { prop(L"categories", ArrayValue({ StringValue(L"Q1"), StringValue(L"Q2"), StringValue(L"Q3"), StringValue(L"Q4") })); prop(L"values", ArrayValue({ NumberValue(12), NumberValue(20), NumberValue(15), NumberValue(28) })); }
            else if (type == L"LineChart") { prop(L"categories", ArrayValue({ StringValue(L"1月"), StringValue(L"2月"), StringValue(L"3月"), StringValue(L"4月") })); prop(L"values", ArrayValue({ NumberValue(8), NumberValue(14), NumberValue(11), NumberValue(22) })); }
            else if (type == L"PieChart") { prop(L"labels", ArrayValue({ StringValue(L"布局"), StringValue(L"输入"), StringValue(L"数据"), StringValue(L"其他") })); prop(L"values", ArrayValue({ NumberValue(38), NumberValue(27), NumberValue(21), NumberValue(14) })); }
            else if (type == L"LogViewer") prop(L"text", StringValue(L"[info] ZufyUI Runtime ready\n[info] 同窗嵌入预览已挂载"));
            else if (type == L"CodeEditor") prop(L"text", StringValue(L"// ZufyUI vNext\nconst app = ZufyUI.declarative();"));
            else if (type == L"TerminalView") prop(L"text", StringValue(L"$ zufyui --vnext\nRuntime ready."));
            else if (type == L"HexView") prop(L"bytes", ArrayValue({ NumberValue(0x5A), NumberValue(0x75), NumberValue(0x66), NumberValue(0x79), NumberValue(0x55), NumberValue(0x49) }));
            else if (type == L"JsonViewer") prop(L"text", StringValue(L"{\"schema\":\"zufyui.ui.v1\",\"controls\":\"all\"}"));
            else if (type == L"MarkdownView") prop(L"text", StringValue(L"# ZufyUI\n\n声明式 Runtime 示例"));
            else if (type == L"MarkdownEditor") prop(L"text", StringValue(L"# 标题\n\n在此编辑 Markdown 内容"));
            else if (type == L"WebView") prop(L"fallback", StringValue(L"WebView 未设置导航地址"));
            else if (type == L"TitleBar" || type == L"DefaultTitleBar") prop(L"title", StringValue(L"ZufyUI 窗口"));
            else if (type == L"FormField") { prop(L"caption", StringValue(L"字段标题")); prop(L"placeholder", StringValue(L"请输入内容")); prop(L"helpText", StringValue(L"辅助说明")); }
            else if (type == L"PathPicker") prop(L"path", StringValue(L"C:\\Users\\Public\\Documents"));
            else if (type == L"FileDropZone") { prop(L"text", StringValue(L"拖放文件到此处")); prop(L"extensions", ArrayValue({ StringValue(L"*") })); }
            if (info) {
                prop(L"width", NumberValue(w));
                prop(L"height", NumberValue(h));
                if (fill) prop(L"fillWidth", BooleanValue(true));
                if (withContent) AppendDefaultContent(node, document);
            }
        }
        if (node.members.contains(L"props") && node.members[L"props"].members.empty()) node.members.erase(L"props");
        return node;
    }

    static void AppendDefaultContent(Json& parent, const Json& document) {
        const std::wstring childId = NextNodeId(parent, L"ColumnBox", document);
        Json child = MakeDefaultNode(childId, L"ColumnBox", document);
        parent.members[L"children"] = ArrayValue({ std::move(child) });
    }
};

inline bool IsContainerType(std::wstring_view type) {
    return DesignerDocument::IsContainerType(type);
}

} // namespace ZufyUI::Designer
