#pragma once
// Single source of truth for every official built-in visual control exposed by
// the optional zufyui.ui.v1 companion runtime.  This header is public to the
// designer, demo and tests: manifest metadata, JSON validation and factories
// all consume this table.  Nothing in the imperative rendering core includes
// this file.
//
// Deliberately excluded (not UIElement visual controls): Window, Menu,
// MenuWindowBase/MenuWindow, MessageBox, Flyout/FlyoutWindow (popup service),
// SystemTray/TaskbarProgress (window services), ChartBase/Layout (abstract),
// DataEditAnchor/DataEditController (overlay plumbing), and private nested
// implementation parts (Scrim, PanelHost, ContentFrame, Overlay, SpinButton,
// DateBody, AnimatedGrid, CloseButton, EditorBox, Entry, ...).

#include "ZufyUI/declarative/runtime/Responsive.h"
#include "ZufyUI/core/Layouts.h"
#include "ZufyUI/core/PageHost.h"
#include "ZufyUI/controls/BasicControls.h"
#include "ZufyUI/controls/ComboToggleControls.h"
#include "ZufyUI/controls/DateTimeControls.h"
#include "ZufyUI/controls/DrawerTextSettingsControls.h"
#include "ZufyUI/controls/ExtraFormControls.h"
#include "ZufyUI/controls/FeedbackControls.h"
#include "ZufyUI/controls/Icons.h"
#include "ZufyUI/controls/InputScrollingControls.h"
#include "ZufyUI/controls/MenuPanelsControls.h"
#include "ZufyUI/controls/NavigationSplitControls.h"
#include "ZufyUI/data/DataGrid.h"
#include "ZufyUI/data/ListView.h"
#include "ZufyUI/data/TableView.h"
#include "ZufyUI/data/TreeView.h"
#include "ZufyUI/charts/Charts.h"
#include "ZufyUI/professional/Professional.h"
#include "ZufyUI/drawing/Draw.h"
#include "ZufyUI/platform/HwndView.h"
#include "ZufyUI/services/WindowTool.h"

#include <memory>
#include <algorithm>
#include <functional>
#include <string_view>
#include <vector>

namespace ZufyUI::decl::runtime_detail {

// These type names also exist as typed-builder free functions in ZufyUI::decl.
// Explicit using-declarations make the manifest factories unambiguously refer
// to the official imperative controls.
using ::ZufyUI::Card;
using ::ZufyUI::Label;
using ::ZufyUI::Button;
using ::ZufyUI::TextBox;
using ::ZufyUI::CheckBox;
using ::ZufyUI::ToggleSwitch;
using ::ZufyUI::Slider;
using ::ZufyUI::ComboBox;
using ::ZufyUI::ProgressBar;

using ManifestElement = std::shared_ptr<UIElement>;

// LayoutHost is an abstract single-content container (it deliberately leaves
// MeasureOverride to concrete containers such as Card).  The declarative layer
// needs a directly instantiable host, so this tiny public adapter supplies
// content-driven measurement and honours the inherited alignment settings.
class RuntimeLayoutHost : public ::ZufyUI::LayoutHost {
public:
    Size MeasureOverride(const Size& availableSize) override {
        auto content = GetLayout();
        Size desired{ 0.0f, 0.0f };
        if (content) {
            const Size childAvailable(
                GetFillWidth() && availableSize.width != FLT_MAX ? availableSize.width : FLT_MAX,
                GetFillHeight() && availableSize.height != FLT_MAX ? availableSize.height : FLT_MAX);
            desired = content->Measure(childAvailable);
        }
        float width = GetWidth();
        float height = GetHeight();
        if (width <= 0.0f) {
            width = GetFillWidth() && availableSize.width != FLT_MAX ? availableSize.width : desired.width;
        }
        if (height <= 0.0f) {
            height = GetFillHeight() && availableSize.height != FLT_MAX ? availableSize.height : desired.height;
        }
        return Size(width, height);
    }

    void ArrangeOverride(const Rect& finalRect) override {
        UIElement::ArrangeOverride(finalRect);
        auto content = GetLayout();
        if (!content) return;
        Size desired = content->Measure(Size(finalRect.width, finalRect.height));
        float width = content->GetWidth();
        float height = content->GetHeight();
        bool fillWidth = content->GetFillWidth();
        bool fillHeight = content->GetFillHeight();
        const LayoutAlignment h = GetContentHorizontalAlignment();
        const LayoutAlignment v = GetContentVerticalAlignment();
        if (fillWidth || h == LayoutAlignment::Stretch) width = finalRect.width;
        else if (width <= 0.0f) width = desired.width;
        if (fillHeight || v == LayoutAlignment::Stretch) height = finalRect.height;
        else if (height <= 0.0f) height = desired.height;
        width = (std::min)(width, finalRect.width);
        height = (std::min)(height, finalRect.height);
        float x = finalRect.x;
        float y = finalRect.y;
        if (h == LayoutAlignment::Center) x += (finalRect.width - width) * 0.5f;
        else if (h == LayoutAlignment::End) x += finalRect.width - width;
        if (v == LayoutAlignment::Center) y += (finalRect.height - height) * 0.5f;
        else if (v == LayoutAlignment::End) y += finalRect.height - height;
        content->Arrange(Rect(x, y, width, height));
    }
};

// Stable, renderer-independent description of one JSON component type.
struct BuiltinComponent {
    const wchar_t* type;
    const wchar_t* group;
    bool acceptsChildren;
    bool singleChild;
    bool root;
    ManifestElement (*create)();
};

inline const std::vector<BuiltinComponent>& BuiltinComponents() {
    using namespace ::ZufyUI;
    static const std::vector<BuiltinComponent> table = {
        // Layout and containers.
        { L"Responsive", L"layout", true, false, true, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ResponsiveBox>()); } },
        { L"ColumnBox", L"layout", true, false, true, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ColumnBox>()); } },
        { L"RowBox", L"layout", true, false, true, [] { return std::static_pointer_cast<UIElement>(std::make_shared<RowBox>()); } },
        { L"GridLayout", L"layout", true, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<GridLayout>()); } },
        { L"LayoutHost", L"layout", true, true, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<RuntimeLayoutHost>()); } },
        { L"Card", L"layout", true, true, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Card>()); } },
        { L"PageHost", L"layout", true, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<PageHost>()); } },
        { L"Page", L"layout", true, true, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Page>()); } },
        { L"ScrollViewer", L"layout", true, true, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ScrollViewer>()); } },
        { L"Expander", L"layout", true, true, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Expander>()); } },
        { L"SplitView", L"layout", true, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<SplitView>()); } },
        { L"Drawer", L"layout", true, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Drawer>()); } },
        { L"ExpanderHeader", L"layout", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ExpanderHeader>()); } },

        // Basic text, actions and scrolling.
        { L"ScrollBar", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ScrollBar>(false)); } },
        { L"Label", L"basic", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Label>()); } },
        { L"Button", L"basic", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Button>()); } },
        { L"SplitButton", L"basic", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<SplitButton>()); } },
        { L"TextBox", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<TextBox>()); } },
        { L"TextEdit", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<TextEdit>()); } },

        // Toggles, ranges and numeric input.
        { L"CheckBox", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<CheckBox>()); } },
        { L"ToggleSwitch", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ToggleSwitch>()); } },
        { L"Slider", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Slider>()); } },
        { L"RangeSlider", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<RangeSlider>()); } },
        { L"NumberBox", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<NumberBox>()); } },
        { L"ProgressBar", L"feedback", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ProgressBar>()); } },
        { L"ProgressRing", L"feedback", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ProgressRing>()); } },
        { L"ComboBox", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ComboBox>()); } },
        { L"AutoCompleteBox", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<AutoCompleteBox>()); } },
        { L"RadioButton", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<RadioButton>()); } },
        { L"RadioGroup", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<RadioGroup>()); } },

        // Date and time.
        { L"DatePicker", L"datetime", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<DatePicker>()); } },
        { L"TimePicker", L"datetime", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<TimePicker>()); } },
        { L"DateTimePicker", L"datetime", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<DateTimePicker>()); } },
        { L"DateRangePicker", L"datetime", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<DateRangePicker>()); } },
        { L"Calendar", L"datetime", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Calendar>()); } },

        // Navigation, menus and panels.
        { L"MenuBar", L"navigation", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<MenuBar>()); } },
        { L"StatusBar", L"navigation", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<StatusBar>()); } },
        { L"TabView", L"navigation", true, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<TabView>()); } },
        { L"SettingsList", L"navigation", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<SettingsList>()); } },
        { L"NavigationView", L"navigation", true, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<NavigationView>()); } },

        // Feedback, labels and small composite controls.
        { L"InfoBar", L"feedback", false, false, false, [] { auto value = std::make_shared<InfoBar>(); value->ShowMessage(L"Information"); return std::static_pointer_cast<UIElement>(value); } },
        { L"Notification", L"feedback", false, false, false, [] { auto value = std::make_shared<Notification>(); value->Enqueue(L"Notification", InfoLevel::Info, 3000); return std::static_pointer_cast<UIElement>(value); } },
        { L"Breadcrumb", L"navigation", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Breadcrumb>()); } },
        { L"Badge", L"feedback", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Badge>()); } },
        { L"Tag", L"feedback", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Tag>(L"")); } },
        { L"Pagination", L"navigation", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Pagination>()); } },
        { L"SegmentedControl", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<SegmentedControl>()); } },
        { L"Rating", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Rating>()); } },
        { L"Skeleton", L"feedback", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Skeleton>()); } },
        { L"FontIcon", L"basic", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<FontIcon>()); } },
        { L"SearchBox", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<SearchBox>()); } },
        { L"ColorPicker", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ColorPicker>()); } },
        { L"ColorPalette", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ColorPalette>()); } },
        { L"HotKeyBox", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<HotKeyBox>()); } },
        { L"ShortcutRecorder", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ShortcutRecorder>()); } },
        { L"TagInput", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<TagInput>()); } },
        { L"EmptyState", L"feedback", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<EmptyState>(L"No data", L"Nothing to display yet", L"", std::function<void()>{})); } },
        { L"Stepper", L"navigation", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<Stepper>(std::vector<std::wstring>{ L"Step 1", L"Step 2", L"Step 3" })); } },
        { L"ToastStack", L"feedback", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ToastStack>()); } },

        // Data views.
        { L"ListView", L"data", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ListView>()); } },
        { L"TableView", L"data", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<TableView>()); } },
        { L"TreeView", L"data", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<TreeView>()); } },
        { L"DataGrid", L"data", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<DataGrid>()); } },

        // Charts.
        { L"BarChart", L"charts", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<BarChart>()); } },
        { L"LineChart", L"charts", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<LineChart>()); } },
        { L"PieChart", L"charts", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<PieChart>()); } },

        // Professional text/data/IDE widgets.
        { L"LogViewer", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<LogViewer>()); } },
        { L"CodeEditor", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<CodeEditor>()); } },
        { L"TerminalView", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<TerminalView>()); } },
        { L"HexView", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<HexView>()); } },
        { L"JsonViewer", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<JsonViewer>()); } },
        { L"MarkdownView", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<MarkdownView>()); } },
        { L"MarkdownEditor", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<MarkdownEditor>()); } },
        { L"ImageViewer", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<ImageViewer>()); } },
        { L"DockingManager", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<DockingManager>()); } },
        { L"RibbonBar", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<RibbonBar>()); } },
        { L"DiagramCanvas", L"professional", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<DiagramCanvas>()); } },

        // Drawing and native hosting escape hatches.
        { L"DrawSurface", L"drawing", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<DrawSurface>()); } },
        { L"HwndView", L"platform", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<HwndView>(nullptr)); } },
        { L"WebView", L"platform", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<WebView>(nullptr)); } },

        // Window chrome and services widgets.
        { L"CaptionButton", L"window", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<CaptionButton>(CaptionButton::Kind::Minimize)); } },
        { L"TitleBar", L"window", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<TitleBar>()); } },
        { L"DefaultTitleBar", L"window", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<DefaultTitleBar>()); } },
        { L"FormField", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<FormField>(L"form.field", L"Field")); } },
        { L"PathPicker", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<PathPicker>(L"path.picker", PathPicker::Mode::OpenFile, L"Choose path")); } },
        { L"FileDropZone", L"input", false, false, false, [] { return std::static_pointer_cast<UIElement>(std::make_shared<FileDropZone>(L"file.drop.zone", L"Drop files here")); } },
    };
    return table;
}

} // namespace ZufyUI::decl::runtime_detail
