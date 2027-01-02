#include "pch.h"

#include "DesignerCodegen.h"
#include "DesignerDocument.h"
#include "DesignerPreviewHost.h"
#include "DesignerSerialization.h"

using namespace ZufyUI;
namespace zd = ZufyUI::Designer;

namespace {

const Color kAccent = Color::FromArgb(255, 37, 99, 235);
const Color kAccentHover = Color::FromArgb(255, 29, 78, 216);
const Color kAccentPressed = Color::FromArgb(255, 30, 64, 175);
const Color kInk = Color::FromArgb(255, 24, 35, 50);
const Color kMuted = Color::FromArgb(255, 91, 105, 123);
const Color kBorder = Color::FromArgb(255, 214, 221, 231);
const Color kPanel = Color::FromArgb(255, 250, 251, 253);
const Color kCanvas = Color::FromArgb(255, 233, 238, 246);
const Color kToolbar = Color::FromArgb(255, 15, 23, 42);
const Color kStatusOk = Color::FromArgb(255, 51, 78, 64);
const Color kStatusDirty = Color::FromArgb(255, 146, 64, 14);
const Color kDanger = Color::FromArgb(255, 185, 28, 28);

void StyleButton(const std::shared_ptr<Button>& button, Color normal, Color hover,
                 Color pressed, Color text) {
    button->SetColors(normal, hover, pressed);
    button->SetTextColor(text);
    button->SetCornerRadius(7.0f);
    button->SetAutoSizeToText(false);
    button->SetHoverAnimationSpeed(16.0f);
}

std::shared_ptr<Button> MakeToolbarButton(const std::wstring& text, float width, bool primary = false) {
    auto button = std::make_shared<Button>(text);
    button->SetWidth(width);
    button->SetHeight(34.0f);
    button->SetFontSize(13.0f);
    if (primary) StyleButton(button, kAccent, kAccentHover, kAccentPressed, Color(1, 1, 1, 1));
    else StyleButton(button, Color::FromArgb(255, 30, 41, 59), Color::FromArgb(255, 51, 65, 85),
                     Color::FromArgb(255, 71, 85, 105), Color::FromArgb(255, 241, 245, 249));
    return button;
}

std::shared_ptr<Button> MakePanelButton(const std::wstring& text, float width, float height = 34.0f) {
    auto button = std::make_shared<Button>(text);
    button->SetWidth(width);
    button->SetHeight(height);
    button->SetFontSize(12.5f);
    StyleButton(button, Color::FromArgb(255, 241, 245, 249), Color::FromArgb(255, 226, 232, 240),
                Color::FromArgb(255, 203, 213, 225), kInk);
    return button;
}

std::shared_ptr<Button> MakePaletteButton(const std::wstring& text) {
    auto button = std::make_shared<Button>(text);
    button->SetWidth(0.0f);
    button->SetHeight(29.0f);
    button->SetFillWidth(true);
    button->SetFontSize(12.5f);
    button->SetAutoSizeToText(false);
    button->SetTextAlignment(Label::HAlign::Left);
    button->SetCornerRadius(6.0f);
    StyleButton(button, Color::FromArgb(255, 239, 244, 251), Color::FromArgb(255, 224, 234, 249),
                Color::FromArgb(255, 206, 222, 247), Color::FromArgb(255, 30, 64, 175));
    return button;
}

std::shared_ptr<Label> MakeSectionLabel(const std::wstring& text) {
    auto label = std::make_shared<Label>(text);
    label->SetFontSize(15.0f);
    label->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
    label->SetTextColor(kInk);
    return label;
}

std::shared_ptr<Label> MakeFieldLabel(const std::wstring& text) {
    auto label = std::make_shared<Label>(text);
    label->SetFontSize(12.0f);
    label->SetTextColor(kMuted);
    return label;
}

std::shared_ptr<TextBox> MakeEditor(const std::wstring& placeholder = L"") {
    auto edit = std::make_shared<TextBox>();
    edit->SetWidth(0.0f);
    edit->SetHeight(32.0f);
    edit->SetFillWidth(true);
    edit->SetFontSize(13.0f);
    edit->SetTextColor(kInk);
    edit->SetBackgroundColor(Color::FromArgb(255, 255, 255, 255));
    edit->SetBorderColor(kBorder);
    edit->SetHoverBorderColor(Color::FromArgb(255, 147, 163, 184));
    edit->SetFocusedBorderColor(kAccent);
    if (!placeholder.empty()) edit->SetPlaceholder(placeholder);
    return edit;
}

std::wstring QuoteJsonString(const std::wstring& text) {
    std::wstring out = L"\"";
    for (wchar_t ch : text) {
        switch (ch) {
        case L'"': out += L"\\\""; break;
        case L'\\': out += L"\\\\"; break;
        case L'\n': out += L"\\n"; break;
        case L'\r': out += L"\\r"; break;
        case L'\t': out += L"\\t"; break;
        default: out.push_back(ch); break;
        }
    }
    out.push_back(L'"');
    return out;
}

std::wstring DisplayJsonValue(const zd::Json& value, bool nested = false) {
    switch (value.kind) {
    case zd::Json::String: return nested ? QuoteJsonString(value.text) : value.text;
    case zd::Json::Number: return zd::FormatJsonNumber(value.number);
    case zd::Json::Boolean: return value.number != 0.0f ? L"true" : L"false";
    case zd::Json::Array: {
        std::wstring out = L"[";
        for (std::size_t i = 0; i < value.items.size(); ++i) {
            if (i) out += L", ";
            out += DisplayJsonValue(value.items[i], true);
        }
        out.push_back(L']');
        return out;
    }
    case zd::Json::Object: {
        std::wstring out = L"{";
        bool first = true;
        for (const auto& [key, item] : value.members) {
            if (!first) out += L", ";
            first = false;
            out += QuoteJsonString(key) + L": " + DisplayJsonValue(item, true);
        }
        out.push_back(L'}');
        return out;
    }
    }
    return {};
}

std::wstring ExactRuntimeError(const std::wstring& message) {
    return message.empty() ? std::wstring(L"未知错误") : message;
}

class DesignerApp {
public:
    int Run() {
        ThemeManager::SetLightAppTheme();
        if (!window_.Create(1680, 960, L"ZufyUI Designer · zufyui.ui.v1 Runtime Workbench")) return 1;
        window_.SetMinSize(1280, 760);
        BuildUi();
        if (!InitializePreviewRuntime()) return 1;
        window_.Closing.connect([this](bool* allow) {
            if (allow && dirty_ && MessageBoxW(window_.GetHwnd(),
                L"当前文档有未保存的修改。关闭设计器将丢弃这些修改。\n\n确定关闭吗？",
                L"ZufyUI Designer", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) {
                *allow = false;
            }
        });
        window_.Show();
        selected_ = document_.RootId();
        RefreshAll(true);
        if (ApplyPreview()) {
            SetStatus(L"就绪 · 已载入响应式 zufyui.ui.v1 示例 · 官方 Runtime 同窗嵌入预览");
        }
        engineTimer_ = window_.CreateTimer(90);
        if (engineTimer_) {
            engineTick_ = engineTimer_->Tick.connect([this] { OnTick(); });
            engineTimer_->Start(90);
        }
        window_.Run();
        if (previewRuntime_) {
            previewRuntime_->StopWatching();
            previewRuntime_.reset();
        }
        return 0;
    }

private:
    enum class SideTab { Properties, Json };

    Window window_;
    std::unique_ptr<ZufyUI::decl::Runtime> previewRuntime_;
    std::shared_ptr<Timer> engineTimer_;
    Connection engineTick_;

    zd::DesignerDocument document_;
    std::wstring selected_;
    std::filesystem::path currentPath_;
    bool dirty_ = false;
    bool syncingInspector_ = false;
    bool syncingJson_ = false;
    bool applyingPreview_ = false;
    bool hotReload_ = false;
    bool previewDirty_ = false;
    bool jsonPending_ = false;
    ULONGLONG previewApplyAt_ = 0;
    ULONGLONG jsonApplyAt_ = 0;
    int viewportW_ = 960;
    int viewportH_ = 680;
    std::uint64_t shownRuntimeRevision_ = 0;
    std::uint64_t shownRuntimeAttempts_ = 0;
    SideTab sideTab_ = SideTab::Properties;

    std::shared_ptr<Label> statusLabel_;
    std::shared_ptr<Label> selectionLabel_;
    std::shared_ptr<Label> idLabel_;
    std::shared_ptr<Label> typeLabel_;
    std::shared_ptr<Label> runtimeLabel_;
    std::shared_ptr<Label> fileLabel_;
    std::shared_ptr<Label> nodeCountLabel_;
    std::shared_ptr<Label> jsonStatusLabel_;
    std::shared_ptr<Label> previewHint_;
    std::shared_ptr<Button> undoButton_;
    std::shared_ptr<Button> redoButton_;
    std::shared_ptr<Button> propertiesTab_;
    std::shared_ptr<Button> jsonTab_;
    std::shared_ptr<Button> phoneButton_;
    std::shared_ptr<Button> tabletButton_;
    std::shared_ptr<Button> desktopButton_;
    std::shared_ptr<ToggleSwitch> hotToggle_;
    std::shared_ptr<ColumnBox> treeList_;
    std::shared_ptr<zd::PreviewDock> previewDock_;
    std::shared_ptr<ScrollViewer> inspectorScroll_;
    std::shared_ptr<ColumnBox> inspectorForm_;
    std::shared_ptr<ColumnBox> jsonPane_;
    std::shared_ptr<TextEdit> jsonEditor_;

    void BuildUi() {
        auto root = window_.GetRootColumnBox();
        root->SetSpacing(0.0f);
        root->SetFillWidth(true);
        root->SetFillHeight(true);

        auto toolbarCard = std::make_shared<Card>();
        toolbarCard->SetPadding(10.0f);
        toolbarCard->SetCornerRadius(0.0f);
        toolbarCard->SetBackgroundColor(kToolbar);
        toolbarCard->SetBorderColor(kToolbar);
        toolbarCard->SetHoverAnimationEnabled(false);
        toolbarCard->SetFillWidth(true);
        toolbarCard->SetHeight(54.0f);
        auto toolbar = std::make_shared<RowBox>();
        toolbar->SetSpacing(7.0f);
        toolbar->SetCrossAlign(LayoutAlignment::Center);
        toolbar->SetFillWidth(true);

        auto brand = std::make_shared<Label>(L"ZufyUI Designer");
        brand->SetWidth(178.0f);
        brand->SetFontSize(19.0f);
        brand->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        brand->SetTextColor(Color::FromArgb(255, 248, 250, 252));
        toolbar->AddChild(brand);
        auto badge = std::make_shared<Label>(L"zufyui.ui.v1 · Runtime Workbench");
        badge->SetWidth(252.0f);
        badge->SetFontSize(12.0f);
        badge->SetTextColor(Color::FromArgb(255, 148, 163, 184));
        toolbar->AddChild(badge);

        auto newButton = MakeToolbarButton(L"新建示例", 88.0f);
        auto openButton = MakeToolbarButton(L"打开 JSON", 88.0f);
        auto saveButton = MakeToolbarButton(L"保存", 66.0f, true);
        auto saveAsButton = MakeToolbarButton(L"另存为", 76.0f);
        auto exportButton = MakeToolbarButton(L"导出 C++", 88.0f);
        undoButton_ = MakeToolbarButton(L"撤销", 64.0f);
        redoButton_ = MakeToolbarButton(L"重做", 64.0f);
        for (const auto& button : { newButton, openButton, saveButton, saveAsButton, exportButton, undoButton_, redoButton_ })
            toolbar->AddChild(button);

        auto flex = std::make_shared<Label>(L"");
        flex->SetFillWidth(true);
        flex->SetHorizontalStretchWeight(1.0f);
        toolbar->AddChild(flex);
        fileLabel_ = std::make_shared<Label>(L"未命名 · 未保存");
        fileLabel_->SetWidth(230.0f);
        fileLabel_->SetFontSize(12.0f);
        fileLabel_->SetAlignment(Label::HAlign::Right, Label::VAlign::Center);
        fileLabel_->SetTextColor(Color::FromArgb(255, 191, 219, 254));
        toolbar->AddChild(fileLabel_);
        toolbarCard->SetContent(toolbar);
        root->AddChild(toolbarCard);

        newButton->Clicked.connect([this] { NewSample(); });
        openButton->Clicked.connect([this] { OpenDocument(); });
        saveButton->Clicked.connect([this] { SaveDocument(false); });
        saveAsButton->Clicked.connect([this] { SaveDocument(true); });
        exportButton->Clicked.connect([this] { ExportCpp(); });
        undoButton_->Clicked.connect([this] { Undo(); });
        redoButton_->Clicked.connect([this] { Redo(); });

        auto workspace = std::make_shared<RowBox>();
        workspace->SetSpacing(0.0f);
        workspace->SetFillWidth(true);
        workspace->SetFillHeight(true);
        workspace->SetVerticalStretchWeight(1.0f);

        // Left: component catalogue and document tree.
        auto leftCard = std::make_shared<Card>();
        leftCard->SetWidth(280.0f);
        leftCard->SetMinWidth(280.0f);
        leftCard->SetFillWidth(false);
        leftCard->SetHorizontalStretchWeight(0.0f);
        leftCard->SetFillHeight(true);
        leftCard->SetPadding(13.0f);
        leftCard->SetCornerRadius(0.0f);
        leftCard->SetBackgroundColor(kPanel);
        leftCard->SetBorderColor(kBorder);
        leftCard->SetHoverAnimationEnabled(false);
        auto leftBody = std::make_shared<ColumnBox>();
        leftBody->SetSpacing(7.0f);
        leftBody->SetFillWidth(true);
        leftBody->SetFillHeight(true);
        const auto& componentCatalog = zd::ComponentCatalog();
        leftBody->AddChild(MakeSectionLabel(L"组件库 · " + std::to_wstring(componentCatalog.size()) + L" 个控件"));
        auto paletteHint = MakeFieldLabel(L"官方 Runtime 清单驱动 · 点击加入选中容器或最近可用父级");
        paletteHint->SetFontSize(11.5f);
        leftBody->AddChild(paletteHint);

        auto paletteList = std::make_shared<ColumnBox>();
        paletteList->SetSpacing(3.0f);
        paletteList->SetFillWidth(true);
        std::wstring paletteGroup;
        for (const auto& component : componentCatalog) {
            if (component.group != paletteGroup) {
                paletteGroup = component.group;
                auto groupLabel = MakeFieldLabel(paletteGroup);
                groupLabel->SetFontSize(11.5f);
                groupLabel->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
                groupLabel->SetTextColor(kMuted);
                groupLabel->SetPadding(Thickness(4.0f, 5.0f, 0.0f, 1.0f));
                groupLabel->SetHeight(24.0f);
                paletteList->AddChild(groupLabel);
            }
            auto button = MakePaletteButton(component.label + L"  ·  " + component.type);
            const std::wstring type = component.type;
            button->Clicked.connect([this, type] { AddFromPalette(type); });
            paletteList->AddChild(button);
        }
        auto paletteScroll = std::make_shared<ScrollViewer>();
        paletteScroll->SetWidth(0.0f);
        paletteScroll->SetFillWidth(true);
        paletteScroll->SetHeight(224.0f);
        paletteScroll->SetHorizontalScrollEnabled(false);
        paletteScroll->SetVerticalScrollEnabled(true);
        paletteScroll->SetScrollBarWidth(6.0f);
        paletteScroll->SetContent(paletteList);
        leftBody->AddChild(paletteScroll);

        auto hierarchyHeading = std::make_shared<RowBox>();
        hierarchyHeading->SetHeight(28.0f);
        hierarchyHeading->SetFillWidth(true);
        hierarchyHeading->SetCrossAlign(LayoutAlignment::Center);
        auto hierarchyTitle = MakeSectionLabel(L"文档层级");
        hierarchyTitle->SetFillWidth(true);
        hierarchyTitle->SetHorizontalStretchWeight(1.0f);
        hierarchyHeading->AddChild(hierarchyTitle);
        nodeCountLabel_ = MakeFieldLabel(L"0 nodes");
        nodeCountLabel_->SetAlignment(Label::HAlign::Right, Label::VAlign::Center);
        hierarchyHeading->AddChild(nodeCountLabel_);
        leftBody->AddChild(hierarchyHeading);

        treeList_ = std::make_shared<ColumnBox>();
        treeList_->SetSpacing(2.0f);
        treeList_->SetFillWidth(true);
        auto treeScroll = std::make_shared<ScrollViewer>();
        treeScroll->SetWidth(0.0f);
        treeScroll->SetFillWidth(true);
        treeScroll->SetFillHeight(true);
        treeScroll->SetVerticalStretchWeight(1.0f);
        treeScroll->SetHorizontalScrollEnabled(false);
        treeScroll->SetVerticalScrollEnabled(true);
        treeScroll->SetScrollBarWidth(6.0f);
        treeScroll->SetContent(treeList_);
        leftBody->AddChild(treeScroll);
        leftCard->SetContent(leftBody);
        workspace->AddChild(leftCard);

        // Centre: live native runtime preview dock.
        auto centerCard = std::make_shared<Card>();
        centerCard->SetWidth(430.0f);
        centerCard->SetMinWidth(430.0f);
        centerCard->SetFillWidth(true);
        centerCard->SetFillHeight(true);
        centerCard->SetHorizontalStretchWeight(1.0f);
        centerCard->SetPadding(0.0f);
        centerCard->SetCornerRadius(0.0f);
        centerCard->SetBackgroundColor(kCanvas);
        centerCard->SetBorderColor(kBorder);
        centerCard->SetHoverAnimationEnabled(false);
        auto centerBody = std::make_shared<ColumnBox>();
        centerBody->SetSpacing(0.0f);
        centerBody->SetFillWidth(true);
        centerBody->SetFillHeight(true);

        auto previewHeader = std::make_shared<RowBox>();
        previewHeader->SetHeight(46.0f);
        previewHeader->SetFillWidth(true);
        previewHeader->SetSpacing(8.0f);
        previewHeader->SetCrossAlign(LayoutAlignment::Center);
        auto previewTitle = std::make_shared<Label>(L"Runtime 实时预览");
        previewTitle->SetWidth(132.0f);
        previewTitle->SetPadding(Thickness(16.0f, 0.0f, 4.0f, 0.0f));
        previewTitle->SetFontSize(14.5f);
        previewTitle->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        previewTitle->SetTextColor(kInk);
        previewHeader->AddChild(previewTitle);
        phoneButton_ = MakePanelButton(L"手机 390×720", 106.0f, 30.0f);
        tabletButton_ = MakePanelButton(L"平板 720×700", 106.0f, 30.0f);
        desktopButton_ = MakePanelButton(L"桌面 960×680", 106.0f, 30.0f);
        previewHeader->AddChild(phoneButton_);
        previewHeader->AddChild(tabletButton_);
        previewHeader->AddChild(desktopButton_);
        auto previewFlex = std::make_shared<Label>(L"");
        previewFlex->SetFillWidth(true);
        previewFlex->SetHorizontalStretchWeight(1.0f);
        previewHeader->AddChild(previewFlex);
        hotToggle_ = std::make_shared<ToggleSwitch>();
        hotToggle_->SetLabel(L"Hot reload");
        hotToggle_->SetTrackSize(42.0f, 22.0f);
        hotToggle_->SetFontSize(12.0f);
        previewHeader->AddChild(hotToggle_);
        runtimeLabel_ = std::make_shared<Label>(L"rev 0");
        runtimeLabel_->SetWidth(116.0f);
        runtimeLabel_->SetAlignment(Label::HAlign::Right, Label::VAlign::Center);
        runtimeLabel_->SetPadding(Thickness(4.0f, 0.0f, 14.0f, 0.0f));
        runtimeLabel_->SetFontSize(11.5f);
        runtimeLabel_->SetTextColor(kMuted);
        previewHeader->AddChild(runtimeLabel_);
        centerBody->AddChild(previewHeader);

        previewDock_ = std::make_shared<zd::PreviewDock>();
        previewDock_->SetWidth(0.0f);
        previewDock_->SetFillWidth(true);
        previewDock_->SetFillHeight(true);
        previewDock_->SetVerticalStretchWeight(1.0f);
        previewHint_ = std::make_shared<Label>(
            L"正在同窗挂载官方 ZufyUI::decl::Runtime 控件树…");
        previewHint_->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
        previewHint_->SetFontSize(13.5f);
        previewHint_->SetTextColor(Color::FromArgb(255, 100, 116, 139));
        previewHint_->SetTextOverflow(Label::TextOverflow::Wrap);
        previewHint_->SetFillWidth(true);
        previewHint_->SetHeight(48.0f);
        previewHint_->SetPadding(Thickness(18.0f, 6.0f, 18.0f, 6.0f));
        // Banner and live dock are siblings in the center column. The hint
        // only takes layout space while there is no valid tree or a load error,
        // so it can never cover the real controls mounted inside previewDock_.
        centerBody->AddChild(previewHint_);
        centerBody->AddChild(previewDock_);
        centerCard->SetContent(centerBody);
        workspace->AddChild(centerCard);

        // Right: schema-driven inspector and raw JSON view.
        auto rightCard = std::make_shared<Card>();
        rightCard->SetWidth(410.0f);
        rightCard->SetMinWidth(410.0f);
        rightCard->SetFillWidth(false);
        rightCard->SetHorizontalStretchWeight(0.0f);
        rightCard->SetFillHeight(true);
        rightCard->SetPadding(13.0f);
        rightCard->SetCornerRadius(0.0f);
        rightCard->SetBackgroundColor(kPanel);
        rightCard->SetBorderColor(kBorder);
        rightCard->SetHoverAnimationEnabled(false);
        auto rightBody = std::make_shared<ColumnBox>();
        rightBody->SetSpacing(8.0f);
        rightBody->SetFillWidth(true);
        rightBody->SetFillHeight(true);
        auto inspectorHeader = std::make_shared<RowBox>();
        inspectorHeader->SetHeight(32.0f);
        inspectorHeader->SetFillWidth(true);
        inspectorHeader->SetSpacing(6.0f);
        inspectorHeader->SetCrossAlign(LayoutAlignment::Center);
        auto inspectorTitle = MakeSectionLabel(L"检查器");
        inspectorTitle->SetFillWidth(true);
        inspectorTitle->SetHorizontalStretchWeight(1.0f);
        inspectorHeader->AddChild(inspectorTitle);
        propertiesTab_ = MakePanelButton(L"属性", 64.0f, 29.0f);
        jsonTab_ = MakePanelButton(L"JSON", 64.0f, 29.0f);
        inspectorHeader->AddChild(propertiesTab_);
        inspectorHeader->AddChild(jsonTab_);
        rightBody->AddChild(inspectorHeader);
        idLabel_ = std::make_shared<Label>(L"ID  —");
        idLabel_->SetWidth(380.0f);
        idLabel_->SetFontSize(12.0f);
        idLabel_->SetTextColor(kMuted);
        idLabel_->SetTextOverflow(Label::TextOverflow::Ellipsis);
        rightBody->AddChild(idLabel_);
        typeLabel_ = std::make_shared<Label>(L"无选中节点");
        typeLabel_->SetWidth(380.0f);
        typeLabel_->SetFontSize(18.0f);
        typeLabel_->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        typeLabel_->SetTextColor(kInk);
        typeLabel_->SetTextOverflow(Label::TextOverflow::Ellipsis);
        rightBody->AddChild(typeLabel_);

        inspectorForm_ = std::make_shared<ColumnBox>();
        inspectorForm_->SetSpacing(9.0f);
        inspectorForm_->SetFillWidth(true);
        inspectorScroll_ = std::make_shared<ScrollViewer>();
        inspectorScroll_->SetWidth(0.0f);
        inspectorScroll_->SetFillWidth(true);
        inspectorScroll_->SetFillHeight(true);
        inspectorScroll_->SetVerticalStretchWeight(1.0f);
        inspectorScroll_->SetHorizontalScrollEnabled(false);
        inspectorScroll_->SetVerticalScrollEnabled(true);
        inspectorScroll_->SetScrollBarWidth(6.0f);
        inspectorScroll_->SetContentMargin(Thickness(0.0f, 2.0f, 4.0f, 0.0f));
        inspectorScroll_->SetContent(inspectorForm_);
        rightBody->AddChild(inspectorScroll_);

        jsonPane_ = std::make_shared<ColumnBox>();
        jsonPane_->SetSpacing(6.0f);
        jsonPane_->SetFillWidth(true);
        jsonPane_->SetFillHeight(true);
        jsonPane_->SetVisible(false);
        jsonStatusLabel_ = std::make_shared<Label>(L"zufyui.ui.v1 实时校验 · 合法修改会直接驱动 Runtime");
        jsonStatusLabel_->SetHeight(30.0f);
        jsonStatusLabel_->SetFontSize(11.5f);
        jsonStatusLabel_->SetTextColor(kMuted);
        jsonPane_->AddChild(jsonStatusLabel_);
        jsonEditor_ = std::make_shared<TextEdit>();
        jsonEditor_->SetWidth(0.0f);
        jsonEditor_->SetFillWidth(true);
        jsonEditor_->SetHeight(0.0f);
        jsonEditor_->SetFillHeight(true);
        jsonEditor_->SetVerticalStretchWeight(1.0f);
        jsonEditor_->SetWrapMode(TextEdit::WrapMode::NoWrap);
        jsonEditor_->SetReadOnly(false);
        jsonEditor_->SetPlaceholder(L"zufyui.ui.v1 JSON");
        FontSpec mono;
        mono.familyName = L"Consolas";
        mono.size = 12.5f;
        jsonEditor_->SetFont(mono);
        jsonEditor_->SetTextColor(kInk);
        jsonPane_->AddChild(jsonEditor_);
        rightBody->AddChild(jsonPane_);
        rightCard->SetContent(rightBody);
        workspace->AddChild(rightCard);
        root->AddChild(workspace);

        auto statusCard = std::make_shared<Card>();
        statusCard->SetPadding(0.0f);
        statusCard->SetCornerRadius(0.0f);
        statusCard->SetBackgroundColor(Color::FromArgb(255, 241, 245, 249));
        statusCard->SetBorderColor(kBorder);
        statusCard->SetHoverAnimationEnabled(false);
        statusCard->SetFillWidth(true);
        statusCard->SetHeight(30.0f);
        statusLabel_ = std::make_shared<Label>(L"就绪");
        statusLabel_->SetFillWidth(true);
        statusLabel_->SetPadding(Thickness(16.0f, 0.0f, 16.0f, 0.0f));
        statusLabel_->SetFontSize(12.0f);
        statusLabel_->SetTextColor(kStatusOk);
        statusCard->SetContent(statusLabel_);
        root->AddChild(statusCard);

        propertiesTab_->Clicked.connect([this] { SetSideTab(SideTab::Properties); });
        jsonTab_->Clicked.connect([this] { SetSideTab(SideTab::Json); });
        phoneButton_->Clicked.connect([this] { SetViewport(390, 720); });
        tabletButton_->Clicked.connect([this] { SetViewport(720, 700); });
        desktopButton_->Clicked.connect([this] { SetViewport(960, 680); });
        hotToggle_->Toggled.connect([this](bool on) { SetHotReload(on); });
        jsonEditor_->TextChanged.connect([this](const std::wstring&) {
            if (syncingJson_ || sideTab_ != SideTab::Json) return;
            jsonPending_ = true;
            jsonApplyAt_ = GetTickCount64() + 240;
            jsonStatusLabel_->SetTextColor(kMuted);
            jsonStatusLabel_->SetText(L"等待校验 · 应用合法 JSON 后驱动 Runtime…");
        });
        UpdateSideTabStyle();
    }

    // The preview is a real LayoutHost inside the designer window. Runtime
    // mounts its root through LayoutHost::SetContent() and the window's normal
    // paint pass draws those controls as descendants of previewDock_. No
    // preview HWND, owned Window or second DirectComposition target is created.
    bool InitializePreviewRuntime() {
        if (!previewDock_) return false;
        previewRuntime_ = std::make_unique<ZufyUI::decl::Runtime>(window_, *previewDock_);
        previewRuntime_->Reloaded.connect([this] { OnExternalReload(); });
        return true;
    }

    void ApplyEmbeddedViewport() {
        if (!previewRuntime_ || !previewDock_) return;
        previewRuntime_->SetEmbeddedViewport(static_cast<float>(viewportW_), static_cast<float>(viewportH_));
        previewDock_->RefreshChildren();
        previewDock_->InvalidateLayout();
        previewDock_->RequestRepaint();
    }

    // previewHint_ is a sibling banner above the dock. It is shown only while
    // no tree is mounted or while the last Runtime attempt failed, and hidden
    // immediately after a successful load. A failed load keeps the previously
    // mounted tree visible beneath a structured error banner.
    void RefreshPreviewState() {
        if (!previewHint_) return;
        if (!previewRuntime_) {
            previewHint_->SetText(L"正在同窗挂载官方 ZufyUI::decl::Runtime 控件树…");
            previewHint_->SetTextColor(kMuted);
            previewHint_->SetHeight(48.0f);
            if (!previewHint_->IsVisible()) previewHint_->SetVisible(true);
            return;
        }
        const auto& status = previewRuntime_->Status();
        const bool hasTree = previewDock_ && previewDock_->GetContent() != nullptr;
        const bool hasError = !status.lastError.empty();
        if (hasTree && !hasError) {
            if (previewHint_->IsVisible()) {
                previewHint_->SetVisible(false);
                if (previewDock_) previewDock_->InvalidateLayout();
            }
            return;
        }
        std::wstring message;
        if (hasError) {
            message = L"Runtime 预览错误 · " + ExactRuntimeError(status.lastError);
            if (hasTree) message += L"\n已保留上一次成功渲染的控件树；修正 JSON 后会自动恢复。";
        } else {
            message = L"暂无可用预览 · 输入合法的 zufyui.ui.v1 JSON 后将在此区域直接渲染官方控件。";
        }
        previewHint_->SetText(message);
        previewHint_->SetTextColor(hasError ? kDanger : kMuted);
        previewHint_->SetHeight(hasError ? 68.0f : 48.0f);
        if (!previewHint_->IsVisible()) previewHint_->SetVisible(true);
        if (previewDock_) previewDock_->InvalidateLayout();
    }

    zd::Json PreviewDocument() const {
        zd::Json preview = document_.Raw();
        if (!preview.members.contains(L"window") || preview.members[L"window"].kind != zd::Json::Object)
            preview.members[L"window"] = zd::Json{};
        std::wstring baseTitle = L"Preview";
        if (preview.members[L"window"].members.contains(L"title") &&
            preview.members[L"window"].members[L"title"].kind == zd::Json::String)
            baseTitle = preview.members[L"window"].members[L"title"].text;
        auto& window = preview.members[L"window"].members;
        window[L"title"] = zd::StringValue(L"Live Preview · " + baseTitle);
        window[L"width"] = zd::NumberValue(static_cast<float>(viewportW_));
        window[L"height"] = zd::NumberValue(static_cast<float>(viewportH_));
        window[L"minWidth"] = zd::NumberValue(1);
        window[L"minHeight"] = zd::NumberValue(1);
        window[L"resizable"] = zd::BooleanValue(true);
        return preview;
    }

    bool ApplyPreview() {
        previewDirty_ = false;
        if (!previewRuntime_) return false;
        if (document_.HasModuleNodes()) {
            if (currentPath_.empty()) {
                SetStatus(L"模块文档需要先保存为文件，Runtime 才能解析 include/component 相对路径", true);
                return false;
            }
            if (dirty_) {
                SetStatus(L"模块文档有未保存修改 · 保存后 Runtime 将重新加载模块图");
                return false;
            }
            if (previewRuntime_->IsWatching()) previewRuntime_->StopWatching();
            applyingPreview_ = true;
            const bool ok = previewRuntime_->LoadFile(currentPath_);
            applyingPreview_ = false;
            if (ok) ApplyEmbeddedViewport();
            RefreshPreviewState();
            UpdateRuntimeLabel();
            if (!ok) SetStatus(L"Runtime 加载失败 · " + ExactRuntimeError(previewRuntime_->LastError()), true);
            return ok;
        }
        if (previewRuntime_->IsWatching()) previewRuntime_->StopWatching();
        const std::wstring source = zd::FormatJson(PreviewDocument()) + L"\n";
        applyingPreview_ = true;
        const bool ok = previewRuntime_->Load(source);
        applyingPreview_ = false;
        if (ok) ApplyEmbeddedViewport();
        RefreshPreviewState();
        UpdateRuntimeLabel();
        if (!ok) SetStatus(L"Runtime 加载失败 · " + ExactRuntimeError(previewRuntime_->LastError()), true);
        return ok;
    }

    void QueuePreview() {
        previewDirty_ = true;
        previewApplyAt_ = GetTickCount64() + 70;
    }

    void OnTick() {
        const ULONGLONG now = GetTickCount64();
        if (jsonPending_ && sideTab_ == SideTab::Json && now >= jsonApplyAt_) {
            jsonPending_ = false;
            CommitJsonEditor();
        }
        if (previewDirty_ && now >= previewApplyAt_ && !jsonPending_) {
            previewDirty_ = false;
            ApplyPreview();
        }
        if (previewRuntime_ &&
            (previewRuntime_->Revision() != shownRuntimeRevision_ ||
             previewRuntime_->Attempts() != shownRuntimeAttempts_)) {
            RefreshPreviewState();
            UpdateRuntimeLabel();
        }
    }

    void UpdateRuntimeLabel() {
        if (!runtimeLabel_ || !previewRuntime_) return;
        shownRuntimeRevision_ = previewRuntime_->Revision();
        const auto& status = previewRuntime_->Status();
        shownRuntimeAttempts_ = status.attempts;
        std::wstring text = L"rev " + std::to_wstring(status.revision) +
            L" · " + std::to_wstring(status.nodes) + L"n";
        if (status.degraded) text += L" · !" + std::to_wstring(status.diagnostics.size());
        runtimeLabel_->SetText(text);
        if (!status.lastError.empty()) {
            runtimeLabel_->SetTextColor(kDanger);
            runtimeLabel_->SetToolTip(L"Runtime 同窗嵌入 · " + status.lastError);
        } else {
            runtimeLabel_->SetTextColor(status.degraded ? kStatusDirty : kMuted);
            runtimeLabel_->SetToolTip(L"Runtime 同窗嵌入 · " + std::to_wstring(status.nodes) +
                L" nodes · viewport " + std::to_wstring(viewportW_) + L"×" + std::to_wstring(viewportH_) +
                L" · zf: " + previewRuntime_->ContentHash());
        }
    }

    void SetHotReload(bool on) {
        hotReload_ = on;
        if (!on) {
            if (previewRuntime_ && previewRuntime_->IsWatching()) previewRuntime_->StopWatching();
            SetStatus(L"Hot reload 已关闭 · 未保存修改仍会即时应用到预览");
            return;
        }
        if (!dirty_ && !currentPath_.empty() && previewRuntime_) {
            if (previewRuntime_->Watch(currentPath_, 100)) {
                ApplyEmbeddedViewport();
                RefreshPreviewState();
                SetStatus(L"Hot reload 已启用 · 正在监听 " + currentPath_.filename().wstring());
                UpdateRuntimeLabel();
            } else {
                RefreshPreviewState();
                UpdateRuntimeLabel();
                SetStatus(L"Hot reload 启动失败 · " + ExactRuntimeError(previewRuntime_->LastError()), true);
            }
        } else {
            SetStatus(L"Hot reload 已启用 · 保存文档后开始监听磁盘变更");
        }
    }

    void OnExternalReload() {
        if (currentPath_.empty() || dirty_) return;
        zd::DesignerDocument candidate;
        std::wstring error;
        if (!zd::LoadDocumentFile(currentPath_, candidate, &error)) {
            SetStatus(L"磁盘热重载文件无法读入设计器 · " + error, true);
            return;
        }
        document_ = std::move(candidate);
        if (!document_.Find(selected_)) selected_ = document_.RootId();
        dirty_ = false;
        previewDirty_ = false;
        jsonPending_ = false;
        RefreshAll(true);
        SyncJsonEditorFromDocument();
        ApplyEmbeddedViewport();
        RefreshPreviewState();
        UpdateRuntimeLabel();
        SetStatus(L"已从磁盘热重载 · Runtime 与设计模型已同步 · rev " +
                  std::to_wstring(previewRuntime_ ? previewRuntime_->Revision() : 0));
    }

    void SetViewport(int width, int height) {
        viewportW_ = width; viewportH_ = height;
        if (!previewRuntime_) return;
        if (document_.HasModuleNodes() && dirty_) {
            RefreshPreviewState();
            UpdateRuntimeLabel();
            SetStatus(L"已切换视口尺寸 · 保存模块文档后生效");
            return;
        }
        if (previewDock_ && previewDock_->GetContent()) {
            ApplyEmbeddedViewport();
            RefreshPreviewState();
            UpdateRuntimeLabel();
        } else {
            ApplyPreview();
        }
        SetStatus(L"响应式视口 · " + std::to_wstring(width) + L"×" + std::to_wstring(height) +
                  L" · 同窗嵌入预览已按宽度重排");
    }

    void RefreshAll(bool structural) {
        if (!document_.Find(selected_)) selected_ = document_.RootId();
        if (structural) RebuildTree();
        RefreshInspector();
        if (structural && sideTab_ == SideTab::Properties) SyncJsonEditorFromDocument();
        UpdateChrome();
    }

    void UpdateChrome() {
        if (nodeCountLabel_) nodeCountLabel_->SetText(std::to_wstring(document_.NodeCount()) + L" nodes");
        if (undoButton_) undoButton_->SetEnabled(document_.CanUndo());
        if (redoButton_) redoButton_->SetEnabled(document_.CanRedo());
        if (fileLabel_) {
            std::wstring name = currentPath_.empty() ? L"未命名" : currentPath_.filename().wstring();
            fileLabel_->SetText(name + (dirty_ ? L" · 未保存" : L" · 已保存"));
            fileLabel_->SetTextColor(dirty_ ? Color::FromArgb(255, 253, 186, 116) : Color::FromArgb(255, 191, 219, 254));
        }
        if (selectionLabel_) {
            selectionLabel_->SetText(L"选中 " + selected_ + L" · " + document_.TypeOf(selected_));
        }
    }

    void OnModelEdited(bool structural) {
        dirty_ = true;
        if (previewRuntime_ && previewRuntime_->IsWatching()) previewRuntime_->StopWatching();
        QueuePreview();
        if (structural) {
            document_.EndEdit();
            RebuildTree();
            RefreshInspector();
            if (!syncingJson_) SyncJsonEditorFromDocument();
        } else if (sideTab_ == SideTab::Properties && !syncingJson_) {
            SyncJsonEditorFromDocument();
        }
        UpdateChrome();
    }

    void RebuildTree() {
        if (!treeList_) return;
        treeList_->ClearChildren();
        if (document_.Find(document_.RootId())) AppendTreeRows(document_.RootId(), 0);
    }

    void AppendTreeRows(const std::wstring& id, int depth) {
        const auto* node = document_.Find(id);
        if (!node) return;
        const std::wstring type = document_.TypeOf(id);
        const bool container = zd::IsContainerType(type);
        auto row = std::make_shared<Button>();
        std::wstring text(static_cast<std::size_t>(depth) * 2u, L' ');
        text += container ? L"▾ " : L"• ";
        text += type + L"  #" + id;
        row->SetText(text);
        row->SetWidth(0.0f);
        row->SetHeight(29.0f);
        row->SetFillWidth(true);
        row->SetFontSize(12.0f);
        row->SetCornerRadius(6.0f);
        row->SetPadding(7.0f);
        row->SetAutoSizeToText(false);
        row->SetTextAlignment(Label::HAlign::Left);
        if (id == selected_) {
            StyleButton(row, Color::FromArgb(255, 219, 234, 254), Color::FromArgb(255, 202, 224, 253),
                        Color::FromArgb(255, 184, 214, 252), Color::FromArgb(255, 30, 64, 175));
        } else {
            StyleButton(row, kPanel, Color::FromArgb(255, 235, 240, 247), Color::FromArgb(255, 221, 229, 240), kInk);
        }
        row->Clicked.connect([this, id] { SelectNode(id); });
        treeList_->AddChild(row);
        for (const auto& child : document_.ChildIds(id)) AppendTreeRows(child, depth + 1);
    }

    void SelectNode(const std::wstring& id) {
        if (!document_.Find(id) || id == selected_) return;
        document_.EndEdit();
        selected_ = id;
        RefreshAll(true);
        SetStatus(L"已选择 · " + id + L" · " + document_.TypeOf(id));
    }

    void SetSideTab(SideTab tab) {
        if (sideTab_ != tab) document_.EndEdit();
        if (sideTab_ == SideTab::Json && tab == SideTab::Properties && jsonPending_) {
            jsonPending_ = false;
            CommitJsonEditor();
        }
        sideTab_ = tab;
        inspectorScroll_->SetVisible(tab == SideTab::Properties);
        jsonPane_->SetVisible(tab == SideTab::Json);
        UpdateSideTabStyle();
        if (tab == SideTab::Json) SyncJsonEditorFromDocument();
        else RefreshInspector();
    }

    void UpdateSideTabStyle() {
        auto apply = [](const std::shared_ptr<Button>& button, bool active) {
            if (active) StyleButton(button, Color::FromArgb(255, 37, 99, 235), Color::FromArgb(255, 29, 78, 216),
                                    Color::FromArgb(255, 30, 64, 175), Color(1, 1, 1, 1));
            else StyleButton(button, Color::FromArgb(255, 241, 245, 249), Color::FromArgb(255, 226, 232, 240),
                             Color::FromArgb(255, 203, 213, 225), kInk);
        };
        apply(propertiesTab_, sideTab_ == SideTab::Properties);
        apply(jsonTab_, sideTab_ == SideTab::Json);
    }

    void SyncJsonEditorFromDocument() {
        if (!jsonEditor_) return;
        const std::wstring source = zd::SerializeDocument(document_);
        if (jsonEditor_->GetText() == source) return;
        syncingJson_ = true;
        jsonEditor_->SetText(source);
        syncingJson_ = false;
        jsonPending_ = false;
        if (jsonStatusLabel_) {
            jsonStatusLabel_->SetTextColor(kMuted);
            jsonStatusLabel_->SetText(L"zufyui.ui.v1 实时校验 · 合法修改会直接驱动 Runtime");
        }
    }

    void CommitJsonEditor() {
        if (!jsonEditor_) return;
        const std::wstring source = jsonEditor_->GetText();
        auto result = document_.ReplaceJson(source, true);
        if (!result.ok) {
            if (jsonStatusLabel_) {
                jsonStatusLabel_->SetTextColor(kDanger);
                jsonStatusLabel_->SetText(L"未应用 · " + ExactRuntimeError(result.error));
            }
            SetStatus(L"JSON 未应用 · " + ExactRuntimeError(result.error), true);
            return;
        }
        if (!document_.Find(selected_)) selected_ = document_.RootId();
        dirty_ = true;
        if (previewRuntime_ && previewRuntime_->IsWatching()) previewRuntime_->StopWatching();
        QueuePreview();
        RebuildTree();
        RefreshInspector();
        UpdateChrome();
        if (jsonStatusLabel_) {
            jsonStatusLabel_->SetTextColor(kStatusOk);
            jsonStatusLabel_->SetText(L"已应用 · " + std::to_wstring(document_.NodeCount()) +
                                      L" nodes · 等待 Runtime patch…");
        }
        SetStatus(L"已应用合法 zufyui.ui.v1 JSON · 预览增量更新");
    }

    void RefreshInspector() {
        if (!inspectorForm_) return;
        syncingInspector_ = true;
        inspectorForm_->ClearChildren();
        const std::wstring id = selected_;
        const auto* node = document_.Find(id);
        if (!node) {
            idLabel_->SetText(L"ID  —");
            typeLabel_->SetText(L"无选中节点");
            syncingInspector_ = false;
            return;
        }
        const std::wstring type = document_.TypeOf(id);
        idLabel_->SetText(L"ID  " + id + (zd::IsContainerType(type) ? L"  ·  容器" : L"  ·  控件"));
        typeLabel_->SetText(type + L"  ·  zufyui.ui.v1");
        if (selectionLabel_) selectionLabel_->SetText(L"选中 " + id + L" · " + type);

        auto actions = std::make_shared<RowBox>();
        actions->SetSpacing(6.0f);
        actions->SetFillWidth(true);
        auto up = MakePanelButton(L"上移", 64.0f, 32.0f);
        auto down = MakePanelButton(L"下移", 64.0f, 32.0f);
        auto indent = MakePanelButton(L"缩进", 64.0f, 32.0f);
        auto outdent = MakePanelButton(L"提级", 64.0f, 32.0f);
        auto remove = MakePanelButton(L"删除", 64.0f, 32.0f);
        remove->SetTextColor(kDanger);
        for (const auto& button : { up, down, indent, outdent, remove }) actions->AddChild(button);
        inspectorForm_->AddChild(actions);
        up->Clicked.connect([this] { MoveSelected(0); });
        down->Clicked.connect([this] { MoveSelected(1); });
        indent->Clicked.connect([this] { IndentSelected(); });
        outdent->Clicked.connect([this] { OutdentSelected(); });
        remove->Clicked.connect([this] { DeleteSelected(); });
        if (id == document_.RootId()) {
            up->SetEnabled(false); down->SetEnabled(false); indent->SetEnabled(false);
            outdent->SetEnabled(false); remove->SetEnabled(false);
        }

        if (document_.HasModuleNodes()) {
            auto moduleHint = std::make_shared<Label>(
                L"此文档含 include / component / tokens / materials 模块。左侧树与属性为原始入口文档；请在 JSON 页编辑并保存，Runtime 会按模块图热重载。");
            moduleHint->SetTextOverflow(Label::TextOverflow::Wrap);
            moduleHint->SetWidth(360.0f);
            moduleHint->SetHeight(70.0f);
            moduleHint->SetFontSize(12.0f);
            moduleHint->SetTextColor(kStatusDirty);
            inspectorForm_->AddChild(moduleHint);
        }

        // Style reference.
        {
            auto group = std::make_shared<ColumnBox>();
            group->SetSpacing(4.0f);
            group->SetFillWidth(true);
            group->AddChild(MakeFieldLabel(L"style · 共享样式引用"));
            auto edit = MakeEditor(L"未引用 style");
            edit->SetText(document_.StyleOf(id));
            group->AddChild(edit);
            std::wstring names;
            for (const auto& name : document_.StyleNames()) {
                if (!names.empty()) names += L", ";
                names += name;
            }
            auto available = MakeFieldLabel(names.empty() ? L"文档暂无 styles 定义" : L"可用 styles: " + names);
            available->SetFillWidth(true);
            available->SetTextOverflow(Label::TextOverflow::Wrap);
            available->SetHeight(34.0f);
            available->SetFontSize(11.0f);
            group->AddChild(available);
            edit->TextChanged.connect([this, id, edit](const std::wstring& value) {
                if (syncingInspector_) return;
                auto result = document_.SetStyle(id, value);
                edit->SetError(!result.ok);
                if (!result.ok) { SetStatus(L"style 未应用 · " + ExactRuntimeError(result.error), true); return; }
                OnModelEdited(false);
                SetStatus(L"样式引用已更新 · " + id);
            });
            inspectorForm_->AddChild(group);
        }

        if (type == L"Button") {
            auto group = std::make_shared<ColumnBox>();
            group->SetSpacing(4.0f);
            group->SetFillWidth(true);
            group->AddChild(MakeFieldLabel(L"command · ViewModel 命令名"));
            auto edit = MakeEditor(L"未绑定命令");
            edit->SetText(document_.CommandOf(id));
            group->AddChild(edit);
            edit->TextChanged.connect([this, id, edit](const std::wstring& value) {
                if (syncingInspector_) return;
                auto result = document_.SetCommand(id, value);
                edit->SetError(!result.ok);
                if (!result.ok) { SetStatus(L"command 未应用 · " + ExactRuntimeError(result.error), true); return; }
                OnModelEdited(false);
                SetStatus(L"命令已更新 · " + id);
            });
            inspectorForm_->AddChild(group);
        }

        // Bindings are preserved and summarized; raw JSON provides full editing.
        std::wstring bindSummary;
        if (node->members.contains(L"bind") && node->members.at(L"bind").kind == zd::Json::Object) {
            for (const auto& [prop, key] : node->members.at(L"bind").members) {
                if (!bindSummary.empty()) bindSummary += L" · ";
                bindSummary += prop + L" ← " + (key.kind == zd::Json::String ? key.text : L"?");
            }
        }
        auto bindingLabel = MakeFieldLabel(bindSummary.empty() ? L"ViewModel bind · 无（可在 JSON 页添加 bind）" : L"ViewModel bind · " + bindSummary);
        bindingLabel->SetTextOverflow(Label::TextOverflow::Wrap);
        bindingLabel->SetWidth(360.0f);
        bindingLabel->SetHeight(bindSummary.empty() ? 22.0f : 40.0f);
        bindingLabel->SetFillWidth(true);
        bindingLabel->SetFontSize(11.5f);
        inspectorForm_->AddChild(bindingLabel);

        if (type == L"Responsive" || node->members.contains(L"responsive") || node->members.contains(L"layout")) {
            auto hint = MakeFieldLabel(L"layout / responsive / breakpoints 完整保存在文档中；在 JSON 页可编辑 base、断点、grid/flex、calc、anchor、relativeTo。");
            hint->SetTextOverflow(Label::TextOverflow::Wrap);
            hint->SetWidth(360.0f);
            hint->SetHeight(52.0f);
            hint->SetFillWidth(true);
            inspectorForm_->AddChild(hint);
        }

        const auto props = zd::PropertiesFor(type);
        for (const auto* prop : props) {
            const zd::PropertyInfo& info = *prop;
            if (info.key == L"checked" || info.key == L"label" && false) continue;
            if (!document_.BindingOf(id, info.key).empty()) {
                auto bound = MakeFieldLabel(info.key + L" → bind " + document_.BindingOf(id, info.key));
                bound->SetFontSize(11.5f);
                inspectorForm_->AddChild(bound);
                continue;
            }
            auto group = std::make_shared<ColumnBox>();
            group->SetSpacing(4.0f);
            group->SetFillWidth(true);
            auto header = std::make_shared<RowBox>();
            header->SetSpacing(6.0f);
            header->SetFillWidth(true);
            header->SetCrossAlign(LayoutAlignment::Center);
            auto caption = MakeFieldLabel(info.key + L"  ·  " + info.kind);
            caption->SetFillWidth(true);
            caption->SetHorizontalStretchWeight(1.0f);
            header->AddChild(caption);
            auto reset = MakePanelButton(L"重置", 46.0f, 23.0f);
            reset->SetFontSize(11.0f);
            const zd::Json* current = document_.Property(id, info.key);
            if (!current) reset->SetEnabled(false);
            header->AddChild(reset);
            group->AddChild(header);

            if (info.kind == L"boolean") {
                auto toggle = std::make_shared<ToggleSwitch>();
                toggle->SetLabel(current ? (current->kind == zd::Json::Boolean && current->number != 0.0f ? L"true" : L"false")
                                         : L"未设置（继承默认值）");
                toggle->SetTrackSize(42.0f, 22.0f);
                toggle->SetFontSize(12.0f);
                if (current && current->kind == zd::Json::Boolean) toggle->SetOn(current->number != 0.0f);
                group->AddChild(toggle);
                const std::wstring key = info.key;
                toggle->Toggled.connect([this, id, key, toggle](bool value) {
                    if (syncingInspector_) return;
                    auto result = document_.SetProperty(id, key, zd::BooleanValue(value), false);
                    if (!result.ok) { SetStatus(L"属性未应用 · " + ExactRuntimeError(result.error), true); return; }
                    toggle->SetLabel(value ? L"true" : L"false");
                    OnModelEdited(false);
                    SetStatus(L"已更新 · " + id + L"." + key + L" = " + (value ? L"true" : L"false"));
                });
            } else {
                auto edit = MakeEditor(L"未设置 · 继承 style/组件默认值");
                edit->SetText(current ? DisplayJsonValue(*current) : L"");
                group->AddChild(edit);
                const std::wstring key = info.key;
                edit->TextChanged.connect([this, id, key, edit](const std::wstring& value) {
                    if (syncingInspector_) return;
                    zd::DocumentEditResult result;
                    if (value.empty()) result = document_.RemoveProperty(id, key);
                    else result = document_.SetPropertyText(id, key, value, true);
                    edit->SetError(!result.ok);
                    if (!result.ok) {
                        SetStatus(L"属性未应用 · " + ExactRuntimeError(result.error), true);
                        return;
                    }
                    OnModelEdited(false);
                    SetStatus(L"已更新 · " + id + L"." + key);
                });
            }
            const std::wstring key = info.key;
            reset->Clicked.connect([this, id, key] {
                auto result = document_.RemoveProperty(id, key);
                if (!result.ok) { SetStatus(L"重置失败 · " + ExactRuntimeError(result.error), true); return; }
                OnModelEdited(false);
                RefreshInspector();
                SetStatus(L"已恢复继承值 · " + id + L"." + key);
            });
            inspectorForm_->AddChild(group);
        }
        syncingInspector_ = false;
        UpdateChrome();
    }

    void AddFromPalette(const std::wstring& type) {
        document_.EndEdit();
        const std::wstring parent = document_.ChooseParent(selected_, type);
        std::wstring error;
        const std::wstring id = document_.AddNode(parent, type, &error);
        if (id.empty()) {
            SetStatus(L"无法添加 " + type + L" · " + ExactRuntimeError(error), true);
            return;
        }
        selected_ = id;
        dirty_ = true;
        RefreshAll(true);
        QueuePreview();
        SetStatus(L"已添加 " + type + L" · " + id + L" → " + parent);
    }

    void MoveSelected(int delta) {
        std::wstring error;
        if (!document_.MoveBy(selected_, delta, &error)) {
            if (!error.empty()) SetStatus(L"无法移动 · " + error, true);
            return;
        }
        dirty_ = true;
        RefreshAll(true);
        QueuePreview();
        SetStatus(L"已调整顺序 · " + selected_);
    }

    void IndentSelected() {
        std::wstring error;
        if (!document_.Indent(selected_, &error)) {
            SetStatus(L"无法缩进 · " + ExactRuntimeError(error), true);
            return;
        }
        dirty_ = true;
        RefreshAll(true);
        QueuePreview();
        SetStatus(L"已移入前一个容器 · " + selected_);
    }

    void OutdentSelected() {
        std::wstring error;
        if (!document_.MoveOutdent(selected_, &error)) {
            SetStatus(L"无法提级 · " + ExactRuntimeError(error), true);
            return;
        }
        dirty_ = true;
        RefreshAll(true);
        QueuePreview();
        SetStatus(L"已提级 · " + selected_);
    }

    void DeleteSelected() {
        if (selected_ == document_.RootId()) return;
        const std::wstring removed = selected_;
        std::wstring parent;
        document_.ParentIdOf(selected_, parent);
        std::wstring error;
        if (!document_.RemoveNode(selected_, &error)) {
            SetStatus(L"无法删除 · " + ExactRuntimeError(error), true);
            return;
        }
        selected_ = document_.Find(parent) ? parent : document_.RootId();
        dirty_ = true;
        RefreshAll(true);
        QueuePreview();
        SetStatus(L"已删除 · " + removed);
    }

    void Undo() {
        document_.EndEdit();
        if (!document_.Undo()) return;
        dirty_ = true;
        if (!document_.Find(selected_)) selected_ = document_.RootId();
        if (sideTab_ == SideTab::Json) SyncJsonEditorFromDocument();
        RefreshAll(true);
        QueuePreview();
        SetStatus(L"已撤销");
    }

    void Redo() {
        document_.EndEdit();
        if (!document_.Redo()) return;
        dirty_ = true;
        if (!document_.Find(selected_)) selected_ = document_.RootId();
        if (sideTab_ == SideTab::Json) SyncJsonEditorFromDocument();
        RefreshAll(true);
        QueuePreview();
        SetStatus(L"已重做");
    }

    void NewSample() {
        if (!ConfirmDiscard()) return;
        document_.ResetSample();
        currentPath_.clear();
        selected_ = document_.RootId();
        dirty_ = false;
        jsonPending_ = false;
        if (previewRuntime_ && previewRuntime_->IsWatching()) previewRuntime_->StopWatching();
        RefreshAll(true);
        SyncJsonEditorFromDocument();
        ApplyPreview();
        SetStatus(L"已新建 · 内置 zufyui.ui.v1 响应式示例");
    }

    bool PickFile(bool save, const wchar_t* filter, const wchar_t* extension,
                  const wchar_t* suggested, std::filesystem::path& result) {
        wchar_t buffer[1024]{};
        std::wstring initial = suggested ? suggested : L"";
        if (save && !currentPath_.empty()) initial = currentPath_.filename().wstring();
        if (!initial.empty()) wcsncpy_s(buffer, initial.c_str(), _TRUNCATE);
        OPENFILENAMEW dialog{};
        dialog.lStructSize = sizeof(dialog);
        dialog.hwndOwner = window_.GetHwnd();
        dialog.lpstrFilter = filter;
        dialog.lpstrFile = buffer;
        dialog.nMaxFile = static_cast<DWORD>(std::size(buffer));
        dialog.lpstrDefExt = extension;
        dialog.Flags = save ? (OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_EXPLORER)
                            : (OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER);
        const BOOL ok = save ? GetSaveFileNameW(&dialog) : GetOpenFileNameW(&dialog);
        if (!ok) return false;
        result = std::filesystem::path(buffer);
        return !result.empty();
    }

    void OpenDocument() {
        if (!ConfirmDiscard()) return;
        document_.EndEdit();
        std::filesystem::path path;
        if (!PickFile(false, L"zufyui.ui.v1 JSON (*.json)\0*.json\0All Files (*.*)\0*.*\0\0",
                      L"json", L"ui.json", path)) return;
        zd::DesignerDocument candidate;
        std::wstring error;
        if (!zd::LoadDocumentFile(path, candidate, &error)) {
            SetStatus(L"打开失败 · " + ExactRuntimeError(error), true);
            return;
        }
        document_ = std::move(candidate);
        currentPath_ = path;
        selected_ = document_.RootId();
        dirty_ = false;
        jsonPending_ = false;
        previewDirty_ = false;
        if (previewRuntime_ && previewRuntime_->IsWatching()) previewRuntime_->StopWatching();
        RefreshAll(true);
        SyncJsonEditorFromDocument();
        if (hotReload_ && previewRuntime_) {
            applyingPreview_ = true;
            const bool ok = previewRuntime_->Watch(currentPath_, 100);
            applyingPreview_ = false;
            if (ok) {
                ApplyEmbeddedViewport();
                RefreshPreviewState();
            }
            UpdateRuntimeLabel();
            if (ok) SetStatus(L"已打开并启用 Hot reload · " + currentPath_.filename().wstring());
            else {
                RefreshPreviewState();
                SetStatus(L"已打开 · Hot reload 启动失败 · " + ExactRuntimeError(previewRuntime_->LastError()), true);
            }
        } else {
            if (ApplyPreview()) {
                SetStatus(L"已打开 · " + currentPath_.filename().wstring() +
                          (document_.HasModuleNodes() ? L" · 含模块/资源引用" : L""));
            }
        }
    }

    void SaveDocument(bool forceDialog) {
        document_.EndEdit();
        std::filesystem::path path = currentPath_;
        if (path.empty() || forceDialog) {
            if (!PickFile(true, L"zufyui.ui.v1 JSON (*.json)\0*.json\0All Files (*.*)\0*.*\0\0",
                          L"json", L"ui.json", path)) return;
        }
        std::wstring error;
        if (!zd::SaveDocumentFile(path, document_, &error)) {
            SetStatus(L"保存失败 · " + ExactRuntimeError(error), true);
            return;
        }
        currentPath_ = path;
        dirty_ = false;
        SyncJsonEditorFromDocument();
        if (hotReload_ && previewRuntime_) {
            applyingPreview_ = true;
            const bool ok = previewRuntime_->Watch(currentPath_, 100);
            applyingPreview_ = false;
            if (ok) {
                ApplyEmbeddedViewport();
                RefreshPreviewState();
            }
            UpdateRuntimeLabel();
            if (!ok) {
                RefreshPreviewState();
                SetStatus(L"已保存 · 预览重载失败 · " + ExactRuntimeError(previewRuntime_->LastError()), true);
                return;
            }
        } else if (document_.HasModuleNodes()) {
            ApplyPreview();
        }
        UpdateChrome();
        SetStatus(L"已保存 · " + currentPath_.filename().wstring() +
                  (hotReload_ ? L" · Hot reload 监听中" : L""));
    }

    void ExportCpp() {
        document_.EndEdit();
        std::filesystem::path path;
        if (!PickFile(true, L"C++ Runtime Header (*.h)\0*.h\0All Files (*.*)\0*.*\0\0",
                      L"h", L"UiDocument.h", path)) return;
        std::wstring error;
        const std::wstring source = zd::GenerateRuntimeHeader(document_);
        if (!zd::WriteUtf8FileAtomic(path, source, &error)) {
            SetStatus(L"导出失败 · " + ExactRuntimeError(error), true);
            return;
        }
        SetStatus(L"已导出可直接编译的官方 Runtime C++ 头文件 · " + path.filename().wstring());
    }

    void SetStatus(const std::wstring& text, bool attention = false) {
        if (!statusLabel_) return;
        if (statusLabel_->GetText() != text) statusLabel_->SetText(text);
        statusLabel_->SetTextColor(attention ? kDanger : kStatusOk);
    }

    bool ConfirmDiscard() {
        if (!dirty_) return true;
        return MessageBoxW(window_.GetHwnd(),
            L"当前文档有未保存的修改。继续将丢弃这些修改。\n\n确定继续吗？",
            L"ZufyUI Designer", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
    }
};

} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    try {
        DesignerApp app;
        return app.Run();
    } catch (const std::wstring& failure) {
        MessageBoxW(nullptr, (L"ZufyUI Designer 启动失败：\n" + failure).c_str(),
                    L"ZufyUI Designer", MB_OK | MB_ICONERROR);
        return 2;
    } catch (const ZufyUI::decl::runtime_detail::RuntimeFailure& failure) {
        MessageBoxW(nullptr, (L"ZufyUI Designer 启动失败：\n" + failure.detail).c_str(),
                    L"ZufyUI Designer", MB_OK | MB_ICONERROR);
        return 2;
    } catch (const std::exception&) {
        MessageBoxW(nullptr, L"ZufyUI Designer 启动失败。", L"ZufyUI Designer", MB_OK | MB_ICONERROR);
        return 3;
    }
}
