#include "pch.h"
#include "WebView2Demo.h"

#include <cstdio>
#include <cwchar>
#include <cstdint>
#include <thread>
#include <atomic>
#include <stdexcept>

using namespace ZufyUI;
namespace zd = ZufyUI::decl;
namespace fs = std::filesystem;

namespace {

#include "ShowcaseProviders.h"
#include "GalleryArt.h"

struct PageInfo {
    const wchar_t* name;
    const wchar_t* description;
    const wchar_t* keywords;
    const wchar_t* command;
};

constexpr std::array<PageInfo, 30> kPages = { {
    { L"首页", L"从一个示例开始，亲手试试原生桌面交互。", L"开始 最近 Button FontIcon TextEdit", L"go_home" },
    { L"按钮与选择", L"试试点击按钮和切换开关，再比较下拉按钮的行为。", L"基础控件 单选框 复选框 滑块 进度 下拉 分割按钮 阴影 Button CheckBox ComboBox ProgressBar RangeSlider Slider SplitButton ToggleSwitch", L"go_basics" },
    { L"输入与滚动", L"输入文字，试试数字步进、密码显隐和输入过滤。", L"表单 密码 选择文件 对话框 颜色 快捷键 自动补全 调试 AutoCompleteBox Button ColorPicker HotKeyBox NumberBox PathPicker ScrollBar TextBox", L"go_input" },
    { L"嵌套与联动", L"在三个子页间切换，观察选项与进度如何同步。", L"导航 子页面 Button ComboBox NavigationView PageHost ProgressBar Slider TextBox ToggleSwitch", L"go_nested" },
    { L"列表视图", L"双击或按 F2 编辑，切到虚拟模式浏览 20 万项。", L"排序 虚拟化 异步 Button ListView", L"go_lists" },
    { L"表格视图", L"切换行列选择，排序后再双击单元格编辑。", L"排序 筛选 单元格 Button TableView", L"go_tables" },
    { L"树形视图", L"展开分支、搜索节点，试试加载失败后的重试。", L"加载 节点 懒加载 Button TabView TreeView", L"go_trees" },
    { L"树形多选", L"勾选父节点，对比联动选择与独立选择。", L"树形增强 勾选 框选 Button CheckBox ToggleSwitch TreeView", L"go_tree_advanced" },
    { L"图像与图标", L"滚轮缩放、拖动平移，再比较图标的尺寸与颜色。", L"图片 查看器 缩放 Button FontIcon ImageViewer", L"go_images" },
    { L"多窗口", L"比较独立窗口、子窗口和模态对话框。", L"托盘 任务栏 隐私 Button Expander", L"go_windows" },
    { L"窗口与材质", L"切换材质，拖动滑块调整亚克力的质感。", L"窗口属性 渲染 性能 亚克力 云母 gpu warp Button CaptionButton CheckBox Expander MenuBar Slider StatusBar TitleBar", L"go_window_props" },
    { L"页签与单选", L"切换十二个月的记录，再比较不同的单选布局。", L"单选组 ProgressBar RadioGroup SegmentedControl TabView", L"go_tabs" },
    { L"进度与分割", L"拖动分隔条靠近边缘，松开试试自动折叠。", L"分栏 折叠 Button CheckBox ListView NumberBox PageHost ProgressRing SplitView", L"go_progress_split" },
    { L"文本编辑", L"编辑代码、查找文本，或在长文档中快速定位。", L"多行文本 代码 日志 终端 十六进制 Button CodeEditor ComboBox Expander HexView JsonViewer LogViewer MarkdownEditor MarkdownView TabView TerminalView TextEdit", L"go_text" },
    { L"条形图", L"比较桌面端与移动端，切换分组或百分比堆叠。", L"柱状图 堆叠 BarChart Button", L"go_bar" },
    { L"折线图", L"沿曲线移动鼠标，查看每月的会话与达标情况。", L"曲线 面积 Button LineChart", L"go_line" },
    { L"饼图", L"切换环形、标签与扇区间隙，查看四类组件占比。", L"环形图 Button PieChart", L"go_pie" },
    { L"文件拖放", L"拖入一张图片，再把预览拖到其他应用。", L"文件 图片 路径 面包屑 Breadcrumb Button FileDropZone PathPicker Skeleton TextEdit", L"go_drag_drop" },
    { L"设置卡片", L"展开设置组，比较标准设置行与自定义内容。", L"偏好 Button Expander SettingsList ToggleSwitch", L"go_settings" },
    { L"主题与样式", L"切换配色与绘制方案，观察同一组控件的变化。", L"深色 浅色 样式 颜色 Provider 调色板 Button CheckBox ColorPalette ComboBox DatePicker DrawSurface Expander FormField JsonViewer ListView LogViewer RadioButton TabView TableView TextBox ToastStack ToggleSwitch TreeView", L"go_theme" },
    { L"组合与绑定", L"用多个动作更新同一个值，再试试双向绑定。", L"DSL 信号 BarChart Button CheckBox Expander ListView PieChart ProgressBar TextBox", L"go_dsl" },
    { L"环境适配", L"轮换主题与背景组合，检查不同尺寸的布局。", L"DPI 组合 分辨率 Button CheckBox Expander InfoBar ListView PageHost", L"go_environment" },
    { L"原生窗口", L"观察网页与原生窗口在滚动、遮挡时的表现。", L"HWND WebView2 Button InfoBar", L"go_native" },
    { L"抽屉筛选", L"打开筛选面板，比较覆盖、推开和常驻模式。", L"面板 过滤 Button CheckBox ComboBox Drawer LineChart ListView SearchBox ToggleSwitch", L"go_drawer" },
    { L"布局实验室", L"调整窗口宽度，比较对齐、跨格和嵌套布局。", L"网格 跨行 BarChart Button ComboBox Expander ListView PieChart ProgressBar SearchBox SettingsList SplitView TabView TableView TextBox TreeView", L"go_layout_lab" },
    { L"弹窗与浮层", L"设置位置和关闭规则，打开弹窗并查看事件日志。", L"对话框 关闭 Button CheckBox ComboBox LogViewer", L"go_popups" },
    { L"右键菜单", L"打开不同排列的菜单，或右键点击下方的动态区域。", L"菜单行 Button", L"go_context_menu" },
    { L"日期与时间", L"选择日期区间，再试试不同精度和范围的输入。", L"范围 区间 DatePicker DateRangePicker DateTimePicker TimePicker", L"go_datetime" },
    { L"消息与引导", L"发送通知，试试步骤引导、空状态和悬停提示。", L"通知 消息 提示 步骤 Button EmptyState InfoBar Notification Stepper", L"go_extended" },
    { L"设备工作台", L"按连接状态筛选示例设备，翻页查看延迟与分组。", L"数据网格 页码 分页 标签 评分 录制 快捷键 停靠 功能区 流程图 DataGrid DiagramCanvas DockingManager InfoBar Pagination Rating RibbonBar SegmentedControl ShortcutRecorder TabView TagInput", L"go_overview" },
} };

static_assert(kPages.size() == 30);

constexpr std::array<int, 40> kNavRowToPage = {
    -1, 0,
    -1, 1, 2, 3,
    -1, 4, 5, 6, 7,
    -1, 8, 9, 10,
    -1, 11, 12, 13,
    -1, 14, 15, 16, 17,
    -1, 18, 19, 20,
    -1, 21, 22, 23,
    -1, 24, 25, 26, 27,
    -1, 28, 29
};

std::wstring Lower(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(std::towlower(ch));
    });
    return value;
}

std::wstring Utf8ToWide(const std::string& value) {
    if (value.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (size <= 0) return {};
    std::wstring out(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), out.data(), size);
    return out;
}

std::string WideToUtf8(const std::wstring& value) {
    if (value.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string out(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), out.data(), size, nullptr, nullptr);
    return out;
}

fs::path DefaultReportPath() {
    wchar_t temp[MAX_PATH + 1]{};
    const DWORD length = GetTempPathW(MAX_PATH, temp);
    if (length > 0 && length <= MAX_PATH) return fs::path(temp) / L"zufyui-declarative-demo-report.txt";
    return fs::path(L"zufyui-declarative-demo-report.txt");
}

struct DeclarativeNativePaintState {
    int seed = 0;
    ULONGLONG started = 0;
    bool quitOnDestroy = false;
    HANDLE parentWatch = nullptr;
    HWND parentWindow = nullptr;
};

LRESULT CALLBACK DeclarativeNativePaintProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<DeclarativeNativePaintState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        const int width = (std::max)(1L, rc.right - rc.left);
        const int height = (std::max)(1L, rc.bottom - rc.top);
        const int seed = state ? state->seed : 0;
        const int phase = state ? static_cast<int>((GetTickCount64() - state->started) / 80) : 0;
        for (int y = 0; y < height; ++y) {
            const float t = static_cast<float>(y) / static_cast<float>(height);
            const int r = static_cast<int>(255.0f * std::clamp(t + 0.15f * std::sin((phase + seed) * 0.08f), 0.0f, 1.0f));
            const int g = static_cast<int>(255.0f * std::clamp(0.5f + 0.5f * std::cos((t * 3.1f) + seed), 0.0f, 1.0f));
            const int b = static_cast<int>(255.0f * std::clamp(1.0f - t + 0.1f * std::cos((phase + seed) * 0.06f), 0.0f, 1.0f));
            const int span = width - 28;
            const int bar = state && span > 0 ? ((phase * 7 + seed * 31) % span) + 14 : width / 2;
            HBRUSH brush = CreateSolidBrush(RGB(
                (std::max)(0, (std::min)(255, r + (std::abs(width / 2 - bar) < 10 ? 60 : 0) - 100)),
                (std::max)(0, (std::min)(255, g - 30)),
                (std::max)(0, (std::min)(255, b - 40))));
            RECT line{ rc.left, rc.top + y, rc.right, rc.top + y + 1 };
            FillRect(dc, &line, brush);
            DeleteObject(brush);
        }
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        HGDIOBJ oldFont = SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
        std::wstring caption = L"ZufyUI HwndView · GDI 原生 HWND · seed " + std::to_wstring(seed) +
            L" · scan " + std::to_wstring(phase % 100);
        DrawTextW(dc, caption.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        SelectObject(dc, oldFont);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (message == WM_TIMER) {
        if (state && ((state->parentWindow && !IsWindow(state->parentWindow)) ||
            (state->parentWatch && WaitForSingleObject(state->parentWatch, 0) == WAIT_OBJECT_0))) {
            PostQuitMessage(0);
            return 0;
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    if (message == WM_DESTROY) {
        if (state && state->quitOnDestroy) PostQuitMessage(0);
        return 0;
    }
    if (message == WM_NCDESTROY) {
        if (state && state->parentWatch) { CloseHandle(state->parentWatch); state->parentWatch = nullptr; }
        delete state;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

HWND CreateDeclarativeNativeWindow(HWND owner, int seed) {
    static const wchar_t* kClass = L"ZufyUI_DeclarativeNativePaint";
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = DeclarativeNativePaintProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = kClass;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        RegisterClassExW(&wc);
        registered = true;
    }
    HWND window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass, L"", WS_POPUP,
        0, 0, 1, 1, owner, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!window) return nullptr;
    auto* state = new DeclarativeNativePaintState();
    state->seed = seed;
    state->started = GetTickCount64();
    SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
    SetTimer(window, 1, 80, nullptr);
    return window;
}

int RunOutProcProducer(DWORD parentPid, HWND parentWindow) {
    static const wchar_t* kClass = L"ZufyUI_OutProcProducer";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = DeclarativeNativePaintProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = kClass;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);
    HWND window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass, L"", WS_POPUP,
        200, 200, 360, 240, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!window) return 1;
    auto* state = new DeclarativeNativePaintState();
    state->seed = 9;
    state->started = GetTickCount64();
    state->quitOnDestroy = true;
    state->parentWindow = parentWindow;
    if (parentPid != 0) state->parentWatch = OpenProcess(SYNCHRONIZE, FALSE, parentPid);
    const HANDLE watch = state->parentWatch;
    std::thread([watch, parentWindow]() {
        for (;;) {
            Sleep(100);
            if ((parentWindow && !IsWindow(parentWindow)) ||
                (watch && WaitForSingleObject(watch, 0) == WAIT_OBJECT_0)) {
                TerminateProcess(GetCurrentProcess(), 0);
                return;
            }
        }
    }).detach();
    SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
    SetTimer(window, 1, 100, nullptr);
    MSG message{};
    BOOL result = FALSE;
    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return result == -1 ? 1 : 0;
}

class DeclarativeDemoApp {
public:
    ~DeclarativeDemoApp() {
        if (outProcProcess_) {
            TerminateProcess(outProcProcess_, 0);
            CloseHandle(outProcProcess_);
            outProcProcess_ = nullptr;
        }
    }

    int Run(HINSTANCE, const std::vector<std::wstring>& args) {
        bool validateOnly = false;
        std::wstring explicitEntry;
        fs::path reportPath;
        for (std::size_t i = 0; i < args.size(); ++i) {
            if (args[i] == L"--validate") validateOnly = true;
            else if (args[i] == L"--report" && i + 1 < args.size()) reportPath = fs::path(args[++i]);
            else if (args[i] == L"--warp") SetRenderDriver(RenderDriver::WARP);
            else if (args[i] == L"--gpu" || args[i] == L"--hardware") SetRenderDriver(RenderDriver::Hardware);
            else if (!args[i].empty() && args[i][0] != L'-' && explicitEntry.empty()) explicitEntry = args[i];
        }
        const bool embedded = explicitEntry.empty();
        std::error_code entryError;
        entryPath_ = embedded ? fs::path(L"main.zufyui.json") :
            fs::absolute(fs::path(explicitEntry), entryError).lexically_normal();
        if (entryError) {
            const auto message = L"无效的声明式入口路径：" + explicitEntry;
            WriteErrorReport(reportPath.empty() ? DefaultReportPath() : reportPath, message);
            if (!validateOnly) MessageBoxW(nullptr, message.c_str(), L"ZufyUI", MB_OK | MB_ICONERROR);
            return 2;
        }
        auto resources = std::make_shared<ResourceManager>();
        if (embedded) {
            resources->SetPolicy(ResourcePolicy::EmbeddedOnly);
            // The executable owns RCDATA for the lifetime of this process.
            const auto lifetime = std::shared_ptr<const void>(GetModuleHandleW(nullptr), [](const void*) {});
            auto bind = [&](int id, std::wstring_view path) {
                auto item = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
                if (!item) return;
                auto data = LoadResource(nullptr, item);
                const auto* bytes = data ? static_cast<const char*>(LockResource(data)) : nullptr;
                if (bytes) resources->MountMemory(std::wstring(path.substr(3)), {bytes, SizeofResource(nullptr, item)}, lifetime);
            };
// Each manifest path starts with "ui/". Expose its suffix to the document.
#define GALLERY_FILE(id, file) bind(id, L##file);
#include "GalleryFiles.inc"
#undef GALLERY_FILE
        } else {
            resources->SetResourceRoot(entryPath_.parent_path());
            resources->SetPolicy(ResourcePolicy::FileOnly);
        }
        if (reportPath.empty()) reportPath = DefaultReportPath();

        ThemeManager::SetLightAppTheme();
        if (!window_.Create(1120, 760, L"ZufyUI   /   声明式组件展厅")) return 1;
        window_.SetMinSize(800, 600);
        window_.SetStyleProvider(std::make_shared<gallery::GalleryStyle>());
        {
            try {
                auto data = resources->Open(L"assets/app-icon.png");
                auto icon = Image::FromMemory(data.bytes.data(), data.bytes.size());
                if (icon && !icon->IsNull()) window_.SetAppIcon(icon);
            } catch (const ResourceError&) {} // Optional for custom entries.
            window_.SetCustomTitleBar(EnsureCustomTitleBar());
        }

        runtime_ = std::make_unique<zd::Runtime>(window_);
        runtime_->SetResources(resources);
        InitializeModel();
        SubscribeModel();
        RegisterActions();

        if (validateOnly) {
            const bool loaded = runtime_->LoadFile(entryPath_);
            ConfigureApplicationMenus();
            const bool ok = WriteValidationReport(reportPath, loaded);
            runtime_->StopWatching();
            return ok ? 0 : 2;
        }

        std::error_code ec;
        if (!embedded && !fs::exists(entryPath_, ec)) {
            const std::wstring message = L"找不到声明式入口文件：\n" + entryPath_.wstring();
            WriteErrorReport(reportPath, message);
            MessageBoxW(window_.GetHwnd(), message.c_str(), L"ZufyUI 声明式 Demo", MB_OK | MB_ICONERROR);
            return 2;
        }

        reloadedTick_ = runtime_->Reloaded.connect([this]() { OnReloaded(); });
        if (!(embedded ? runtime_->LoadFile(entryPath_) : runtime_->Watch(entryPath_, 125))) {
            const std::wstring message = L"声明式文档加载失败：\n" + runtime_->LastError();
            WriteErrorReport(reportPath, message);
            MessageBoxW(window_.GetHwnd(), message.c_str(), L"ZufyUI 声明式 Demo", MB_OK | MB_ICONERROR);
            return 2;
        }

        ConfigureApplicationMenus();
        ConfigureContextMenus();
        ConfigureExtendedRuntime();
        themeTick_ = UIZSignals::ThemeChanged.connect([this](Window* owner) {
            if (runtime_ && (!owner || owner == &window_)) ConfigureVisualDefaults();
        });
        if (IsNativePage()) EnsureNativeViews();
        ApplyBackdropChoice(backdropChoice_);
        RefreshStatus();
        statusTimer_ = window_.CreateTimer(500);
        if (statusTimer_) statusTick_ = statusTimer_->Tick.connect([this]() { RefreshStatus(); });

        window_.Show();
        window_.Run();
        if (statusTimer_) statusTimer_->Stop();
        if (webHost_) webHost_->Close();
        themeTick_.disconnect();
        if (runtime_) runtime_->StopWatching();
        return 0;
    }

private:
    bool CopyToClipboard(const std::wstring& text) const {
        if (!OpenClipboard(window_.GetHwnd())) return false;
        EmptyClipboard();
        const SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
        bool copied = false;
        if (memory) {
            void* target = GlobalLock(memory);
            if (target) {
                memcpy(target, text.c_str(), bytes);
                GlobalUnlock(memory);
                copied = SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
            }
            if (!copied) GlobalFree(memory);
        }
        CloseClipboard();
        return copied;
    }

    void SetStatus(const std::wstring& text) {
        if (!runtime_) return;
        runtime_->Model().Text(L"statusMessage")->Set(text);
        runtime_->Model().Text(L"pageFeedback")->Set(text);
    }

    void InitializeModel() {
        auto& model = runtime_->Model();
        model.Text(L"navCount")->Set(L"浏览全部  ·  30");
        model.Text(L"recentTitle")->Set(L"推荐起点");
        SyncRecentPages();
        model.Number(L"pageIndex")->Set(0.0f);
        model.Number(L"previewVolume")->Set(0.64f);
        model.Number(L"previewPercent")->Set(64.0f);
        model.Number(L"previewFraction")->Set(0.64f);
        model.Number(L"sliderValue")->Set(42.0f);
        model.Number(L"numberValue")->Set(0.0f);
        model.Number(L"progressValue")->Set(0.35f);
        model.Number(L"ratingValue")->Set(4.0f);
        model.Number(L"radioChoice")->Set(0.0f);
        model.Number(L"radioDensity")->Set(0.0f);
        model.Number(L"radioTheme")->Set(0.0f);
        model.Number(L"segmentIndex")->Set(2.0f);
        model.Number(L"segmentPeriod")->Set(1.0f);
        model.Number(L"comboChoice")->Set(0.0f);
        model.Number(L"unitSlider")->Set(0.4f);
        model.Number(L"rangeLow")->Set(25.0f);
        model.Number(L"rangeHigh")->Set(75.0f);
        model.Number(L"listIndex")->Set(0.0f);
        model.Number(L"nestedIndex")->Set(0.0f);
        model.Number(L"nestedProgressPercent")->Set(50.0f);
        model.Number(L"nestedProgress")->Set(0.5f);
        model.Number(L"nestedChoice")->Set(0.0f);
        model.Number(L"drawerSide")->Set(1.0f);
        model.Number(L"drawerModeIndex")->Set(0.0f);
        model.Number(L"linkValue")->Set(62.0f);
        model.Number(L"linkProgress")->Set(0.62f);
        model.Number(L"tabIndex")->Set(0.0f);
        model.Number(L"paletteIndex")->Set(2.0f);
        model.Number(L"navViewIndex")->Set(0.0f);
        model.Number(L"dslClickCount")->Set(0.0f);
        model.Number(L"acrylicBlur")->Set(30.0f);
        model.Number(L"acrylicSaturation")->Set(1.0f);
        model.Number(L"acrylicTintAlpha")->Set(0.0f);
        model.Number(L"acrylicNoise")->Set(0.02f);
        model.Number(L"splitThreshold")->Set(28.0f);
        model.Number(L"popupPlacementIndex")->Set(1.0f);
        model.Number(L"popupBoundsIndex")->Set(0.0f);
        model.Number(L"envWallComboIndex")->Set(0.0f);

        model.Flag(L"previewEnabled")->Set(true);
        model.Flag(L"settingsNotificationsOn")->Set(true);
        model.Flag(L"themeAutoRefresh")->Set(true);
        model.Flag(L"themeCheckA")->Set(true);
        model.Flag(L"themeRadioStatic")->Set(true);
        model.Flag(L"dslCheckA")->Set(true);
        model.Flag(L"envCheckA")->Set(true);
        model.Flag(L"envRadioStatic")->Set(true);
        model.Flag(L"overviewCheckA")->Set(true);
        model.Flag(L"overviewNotificationsOn")->Set(true);
        model.Flag(L"overviewRadioStatic")->Set(true);
        model.Flag(L"drawerMarkers")->Set(true);
        model.Flag(L"checkA")->Set(true);
        model.Flag(L"checkB")->Set(false);
        model.Flag(L"drawerOpen")->Set(false);
        model.Flag(L"detailsOpen")->Set(true);
        model.Flag(L"darkMode")->Set(false);
        model.Flag(L"modalPreview")->Set(false);
        model.Flag(L"toggleDemo")->Set(false);
        model.Flag(L"frameCustomTitle")->Set(true);
        model.Flag(L"frameTitleVisible")->Set(true);
        model.Flag(L"frameResizable")->Set(true);
        model.Flag(L"presentAsync")->Set(false);
        model.Flag(L"presentPaced")->Set(false);
        model.Flag(L"splitCollapseEnabled")->Set(true);
        model.Flag(L"envNestedCheck")->Set(false);
        model.Flag(L"drawerDevice")->Set(true);
        model.Flag(L"drawerAlarm")->Set(true);
        model.Flag(L"drawerUser")->Set(true);
        model.Flag(L"popupMovable")->Set(true);
        model.Flag(L"popupFollow")->Set(true);
        model.Flag(L"popupCloseOnEscape")->Set(true);
        model.Flag(L"popupCloseEnabled")->Set(true);
        model.Flag(L"popupIntercept")->Set(false);
        model.Flag(L"treeMarqueeEnabled")->Set(true);
        model.Flag(L"treeMarqueeSync")->Set(false);
        model.Flag(L"treeCheckLinked")->Set(true);
        model.Flag(L"treeCheckIndependent")->Set(false);

        model.Text(L"projectName")->Set(L"我的桌面应用");
        model.Text(L"inputDraft")->Set(L"声明式输入随时写入 ViewModel");
        model.Text(L"inputReadout")->Set(L"输入：声明式输入随时写入 ViewModel");
        model.Text(L"editorDraft")->Set(L"第一行：所有可见界面来自外部 JSON。\n第二行：输入会同步到 ViewModel。\n第三行：保存任意 page 模块即可热重载。");
        model.Text(L"editorReadout")->Set(L"字符数: 64");
        model.Text(L"textStressInfo")->Set(L"行数：6   ·   常驻 DWrite layout：按视口复用   ·   视口缓存上限 ≤ 1024");
        model.Text(L"previewLabel")->Set(L"预览进度 · 64%");
        model.Text(L"previewFeedback")->Set(L"准备好了，试着修改名称。");
        model.Text(L"copyCodeStatus")->Set(L"");
        model.Text(L"toggleState")->Set(L"开关状态：关");
        model.Text(L"checkState")->Set(L"勾选框：已选");
        model.Text(L"rangeReadout")->Set(L"范围：25 – 75");
        model.Text(L"comboReadout")->Set(L"当前选择：选项 A");
        model.Text(L"dropStatus")->Set(L"下拉事件：-");
        model.Text(L"splitStatus")->Set(L"SplitButton：主按钮点击，箭头只开菜单");
        model.Text(L"previewComboStatus")->Set(L"方向键预览，回车提交，Esc 取消");
        model.Text(L"openFilesStatus")->Set(L"打开文件：已取消");
        model.Text(L"openFolderStatus")->Set(L"选文件夹：已取消");
        model.Text(L"saveAsStatus")->Set(L"另存为：已取消");
        model.Text(L"debugStatus")->Set(L"（调试关闭）");
        model.Text(L"nestedPageReadout")->Set(L"当前子页：A · 滑块驱动进度");
        model.Text(L"nestedChoiceReadout")->Set(L"当前选择：选项 1-A");
        model.Text(L"dslCounter")->Set(L"点击次数：0");
        model.Text(L"dslInput")->Set(L"");
        model.Text(L"dslInputEcho")->Set(L"输入回显：");
        model.Text(L"drawerState")->Set(L"抽屉：关闭");
        model.Text(L"statusMessage")->Set(L"就绪");
        model.Text(L"statusPage")->Set(L"页面: 首页");
        model.Text(L"statusRuntime")->Set(L"Runtime 正在加载…");
        model.Text(L"statusClock")->Set(L"--:--:--");
        model.Text(L"themeLabel")->Set(L"浅色");
        model.Text(L"themeActionLabel")->Set(L"切换深色");
        model.Text(L"backdropLabel")->Set(L"亚克力 (Acrylic)");
        model.Text(L"actionNote")->Set(L"点按钮打开不同构造方式的右键菜单；卡片空白处可直接右键。");
        model.Text(L"barInfo")->Set(L"6 个月 · 2 个终端系列");
        model.Text(L"lineInfo")->Set(L"12 个月 · 2 个服务指标");
        model.Text(L"pieInfo")->Set(L"4 个分类 · 实心饼图");
        model.Text(L"sliderReadout")->Set(L"滑块值：42");
        model.Text(L"listReadout")->Set(L"当前选中：项目草稿");
        model.Text(L"listHeightStatus")->Set(L"当前：自动行高，行高由右侧内容实时决定。");
        model.Text(L"listAsyncStatus")->Set(L"加载中…");
        model.Text(L"treeSelected")->Set(L"选中 1 个节点");
        model.Text(L"tableReadout")->Set(L"点击表格单元格查看当前选择。");
        model.Text(L"progressReadout")->Set(L"当前进度 35%");
        model.Text(L"linkReadout")->Set(L"联动值：62 / 100");
        model.Text(L"segmentReadout")->Set(L"统计周期：周");
        model.Text(L"radioReadout")->Set(L"布局密度：标准");
        model.Text(L"paletteReadout")->Set(L"主题色板：Ocean");
        model.Text(L"pageFeedback")->Set(L"");
        model.Text(L"nestedColorReadout")->Set(L"当前颜色：红色");
        model.Text(L"nestedDenseStatus")->Set(L"状态1");
        model.Text(L"windowLifecycleStatus")->Set(L"（弹窗结果会显示在这里）");
        model.Text(L"privacyStatus")->Set(L"当前窗口允许捕获；未进入全屏。");
        model.Text(L"shellStatus")->Set(L"托盘未创建；任务栏进度：正常。");
        model.Text(L"damageStatus")->Set(L"呈现策略：FullFrame｜等待首帧统计…");
        model.Text(L"splitStatus")->Set(L"状态反馈");
        model.Text(L"splitViewStatus")->Set(L"SplitView：状态反馈");
        model.Text(L"dateFeedback")->Set(L"日期与时间：尚未修改");
        model.Text(L"overviewExtStatus")->Set(L"双击单元格查看位置，切换状态或翻页更新数据。");
        model.Text(L"envComboLabel")->Set(L"当前组合：2/9  →  浅色 + 亚克力");
        model.Text(L"nativeStatus")->Set(L"准备初始化 WebView2…");
        model.Text(L"popupNote")->Set(L"已调用 CenterOnOwner() · FollowOwner = 开");
        model.Text(L"inlineConnectionStatus")->Set(L"应用内小浮层保留在单一 DComp 表面中；真实独立弹窗属于宿主 C++ 能力。");
        model.Text(L"breadcrumbStatus")->Set(L"Breadcrumb：尚未导航");
        model.Text(L"extendedStepStatus")->Set(L"当前步骤：1");
        model.Text(L"filesStatus")->Set(L"文件区：等待选择");
        model.Text(L"hitText")->Set(L"圆角命中：点击次数 0");
        model.Text(L"tableMapStatus")->Set(L"等待异步数据…");
        model.Text(L"tableCellStatus")->Set(L"当前：自动列宽 + 自动行高；点击按钮或开关查看真实回调。");
        model.Text(L"treeControlStatus")->Set(L"当前：自动行列尺寸；节点高度由内容决定。");
        model.Text(L"treeLazyStatus")->Set(L"远程目录（首次加载失败）");
        model.Text(L"treeLabelStatus")->Set(L"节点标签首次请求将失败，失败占位显示为自定义文本。");
        model.Text(L"treeStressStatus")->Set(L"Tree stress: idle");
    }

    void SubscribeText(const std::wstring& key, std::function<void(const std::wstring&)> callback) {
        auto cell = runtime_->Model().Text(key);
        modelReleases_.push_back(cell->Subscribe([callback = std::move(callback)](const std::wstring& value) {
            callback(value);
        }));
    }

    void SubscribeNumber(const std::wstring& key, std::function<void(float)> callback) {
        auto cell = runtime_->Model().Number(key);
        modelReleases_.push_back(cell->Subscribe([callback = std::move(callback)](const float& value) {
            callback(value);
        }));
    }

    void SubscribeFlag(const std::wstring& key, std::function<void(bool)> callback) {
        auto cell = runtime_->Model().Flag(key);
        modelReleases_.push_back(cell->Subscribe([callback = std::move(callback)](const bool& value) {
            callback(value);
        }));
    }

    void SubscribeModel() {
        auto& model = runtime_->Model();
        SubscribeNumber(L"pageIndex", [this](float value) { OnPageChanged(static_cast<int>(value)); });
        SubscribeNumber(L"previewVolume", [this](float value) {
            const int percent = static_cast<int>(std::lround(value * 100.0f));
            runtime_->Model().Text(L"previewLabel")->Set(L"预览进度 · " + std::to_wstring(percent) + L"%");
        });
        SubscribeNumber(L"previewPercent", [this](float value) {
            const float clamped = std::clamp(value, 0.0f, 100.0f);
            const int percent = static_cast<int>(std::lround(clamped));
            runtime_->Model().Text(L"previewLabel")->Set(L"预览进度 · " + std::to_wstring(percent) + L"%");
            runtime_->Model().Number(L"previewFraction")->Set(clamped / 100.0f);
        });
        SubscribeFlag(L"toggleDemo", [this](bool value) {
            runtime_->Model().Text(L"toggleState")->Set(value ? L"开关状态：开" : L"开关状态：关");
        });
        SubscribeFlag(L"checkA", [this](bool value) {
            runtime_->Model().Text(L"checkState")->Set(value ? L"勾选框：已选" : L"勾选框：未选");
        });
        auto updateRange = [this]() {
            const int low = static_cast<int>(std::lround(runtime_->Model().Number(L"rangeLow")->Get()));
            const int high = static_cast<int>(std::lround(runtime_->Model().Number(L"rangeHigh")->Get()));
            runtime_->Model().Text(L"rangeReadout")->Set(L"范围：" + std::to_wstring(low) + L" – " + std::to_wstring(high));
        };
        SubscribeNumber(L"rangeLow", [updateRange](float) { updateRange(); });
        SubscribeNumber(L"rangeHigh", [updateRange](float) { updateRange(); });
        SubscribeNumber(L"comboChoice", [this](float value) {
            const wchar_t* names[] = { L"选项 A", L"选项 B", L"选项 C" };
            const int index = std::clamp(static_cast<int>(std::lround(value)), 0, 2);
            runtime_->Model().Text(L"comboReadout")->Set(std::wstring(L"当前选择：") + names[index]);
        });
        SubscribeNumber(L"nestedProgressPercent", [this](float value) {
            runtime_->Model().Number(L"nestedProgress")->Set(std::clamp(value / 100.0f, 0.0f, 1.0f));
        });
        SubscribeNumber(L"nestedChoice", [this](float value) {
            const wchar_t* names[] = { L"选项 1-A", L"选项 1-B", L"选项 1-C" };
            const int index = std::clamp(static_cast<int>(std::lround(value)), 0, 2);
            runtime_->Model().Text(L"nestedChoiceReadout")->Set(std::wstring(L"当前选择：") + names[index]);
        });
        SubscribeNumber(L"nestedIndex", [this](float value) {
            const int index = std::clamp(static_cast<int>(std::lround(value)), 0, 2);
            if (auto host = runtime_->Native<PageHost>(L"p03_nestedHost")) {
                const int current = host->GetCurrentIndex();
                if (index > current) host->SetTransitionDirection(PageHost::TransitionDirection::Left);
                else if (index < current) host->SetTransitionDirection(PageHost::TransitionDirection::Right);
            }
            const wchar_t* names[] = { L"当前子页：A · 滑块驱动进度", L"当前子页：B · 下拉框驱动标签", L"当前子页：C · 密集控件矩阵" };
            runtime_->Model().Text(L"nestedPageReadout")->Set(names[index]);
        });
        SubscribeNumber(L"dslClickCount", [this](float value) {
            runtime_->Model().Text(L"dslCounter")->Set(L"点击次数：" + std::to_wstring(static_cast<int>(std::lround(value))));
        });
        SubscribeText(L"dslInput", [this](const std::wstring& value) {
            runtime_->Model().Text(L"dslInputEcho")->Set(L"输入回显：" + value);
        });
        SubscribeNumber(L"linkValue", [this](float value) {
            runtime_->Model().Text(L"linkReadout")->Set(L"联动值：" + std::to_wstring(static_cast<int>(std::lround(value))) + L" / 100");
            runtime_->Model().Number(L"linkProgress")->Set(std::clamp(value / 100.0f, 0.0f, 1.0f));
        });
        SubscribeNumber(L"sliderValue", [this](float value) {
            runtime_->Model().Text(L"sliderReadout")->Set(L"滑块值：" + std::to_wstring(static_cast<int>(std::lround(value))));
        });
        SubscribeNumber(L"listIndex", [this](float value) {
            const int index = static_cast<int>(std::lround(value));
            std::wstring text = index >= 0 ? L"当前选中：列表项 " + std::to_wstring(index + 1) : L"无选中项";
            runtime_->Model().Text(L"listReadout")->Set(text);
        });
        SubscribeNumber(L"progressValue", [this](float value) {
            runtime_->Model().Text(L"progressReadout")->Set(L"当前进度 " + std::to_wstring(static_cast<int>(std::lround(value * 100.0f))) + L"%");
        });
        SubscribeNumber(L"segmentPeriod", [this](float value) {
            const wchar_t* periods[] = { L"日", L"周", L"月", L"年" };
            const int index = std::clamp(static_cast<int>(std::lround(value)), 0, 3);
            runtime_->Model().Text(L"segmentReadout")->Set(std::wstring(L"统计周期：") + periods[index]);
        });
        SubscribeNumber(L"radioDensity", [this](float value) {
            const wchar_t* density[] = { L"紧凑", L"标准", L"宽松" };
            const int index = std::clamp(static_cast<int>(std::lround(value)), 0, 2);
            runtime_->Model().Text(L"radioReadout")->Set(std::wstring(L"布局密度：") + density[index]);
        });
        SubscribeNumber(L"paletteIndex", [this](float value) {
            const wchar_t* names[] = { L"Fluent", L"Violet", L"Ocean", L"Emerald", L"Amber", L"Rose", L"Slate", L"High Contrast" };
            const int index = std::clamp(static_cast<int>(std::lround(value)), 0, 7);
            runtime_->Model().Text(L"paletteReadout")->Set(std::wstring(L"主题色板：") + names[index]);
        });
        SubscribeText(L"inputDraft", [this](const std::wstring& value) {
            runtime_->Model().Text(L"inputReadout")->Set(L"输入：" + value);
        });
        SubscribeText(L"editorDraft", [this](const std::wstring& value) {
            runtime_->Model().Text(L"editorReadout")->Set(L"字符数: " + std::to_wstring(value.size()));
        });
        // Touch the remaining bound fields so their observables exist before first load.
        model.Flag(L"detailsOpen"); model.Number(L"comboChoice"); model.Number(L"tabIndex");
    }

    // Keep three distinct destinations for this window only. Until the first
    // visit these slots lead to a small selection of starter examples.
    std::array<int, 3> recentPages_{1, 4, 19};
    void SyncRecentPages() {
        for (size_t i = 0; i < recentPages_.size(); ++i)
            runtime_->Model().Text(L"recent" + std::to_wstring(i))->Set(kPages[recentPages_[i]].name);
    }

    bool IsNativePage() const {
        return std::wstring_view(kPages[static_cast<std::size_t>(lastPageIndex_)].command) == L"go_native";
    }

    void OnPageChanged(int rawIndex) {
        if (!runtime_) return;
        const int index = std::clamp(rawIndex, 0, static_cast<int>(kPages.size()) - 1);
        auto& model = runtime_->Model();
        if (auto pages = runtime_->Native<PageHost>(L"pageHost")) {
            if (index > lastPageIndex_) pages->SetTransitionDirection(PageHost::TransitionDirection::Up);
            else if (index < lastPageIndex_) pages->SetTransitionDirection(PageHost::TransitionDirection::Down);
        }
        if (index > 0 && index != lastPageIndex_) {
            auto end = std::find(recentPages_.begin(), recentPages_.end(), index);
            if (end == recentPages_.end()) --end;
            std::move_backward(recentPages_.begin(), end, end + 1);
            recentPages_.front() = index;
            SyncRecentPages();
            model.Text(L"recentTitle")->Set(L"最近与推荐");
        }
        lastPageIndex_ = index;
        if (IsNativePage()) {
            EnsureNativeViews();
            ConfigureWebViewHost();
        }
        model.Text(L"statusPage")->Set(std::wstring(L"页面: ") + kPages[static_cast<std::size_t>(index)].name);
        model.Text(L"statusMessage")->Set(std::wstring(L"就绪 · ") + kPages[static_cast<std::size_t>(index)].description);
        model.Text(L"pageFeedback")->Set(L"");
        model.Text(L"actionNote")->Set(L"");
        RefreshStatus();
    }

    void RegisterActions() {
        for (std::size_t i = 0; i < kPages.size(); ++i) {
            const std::wstring name = kPages[i].command;
            const float target = static_cast<float>(i);
            runtime_->Action(name, [this, target]() {
                runtime_->Model().Text(L"navQuery")->Set(L"");
                ApplyNavFilter();
                runtime_->Model().Number(L"pageIndex")->Set(target);
            });
        }

        for (size_t i = 0; i < recentPages_.size(); ++i) {
            runtime_->Action(L"visit" + std::to_wstring(i), [this, i]() {
                runtime_->Model().Text(L"navQuery")->Set(L"");
                ApplyNavFilter();
                runtime_->Model().Number(L"pageIndex")->Set(static_cast<float>(recentPages_[i]));
            });
        }
        runtime_->Action(L"toggleTheme", [this]() {
            SetThemeMode(!runtime_->Model().Flag(L"darkMode")->Get(), nullptr);
        });
        runtime_->Action(L"galleryStyle", [this]() {
            window_.SetStyleProvider(std::make_shared<gallery::GalleryStyle>());
            styleProviderName_ = L"展厅";
            SetStatus(L"已恢复展厅配色");
        });
        runtime_->Action(L"setThemeLight", [this]() { SetThemeMode(false, L"已切换为浅色主题"); });
        runtime_->Action(L"setThemeDark", [this]() { SetThemeMode(true, L"已切换为深色主题"); });
        runtime_->Action(L"themeHighContrast", [this]() {
            highContrastTheme_ = true;
            ThemeManager::SetAppTheme(Theme::HighContrast());
            window_.SetTheme(Theme::HighContrast());
            window_.RequestThemeReapply();
            runtime_->Model().Text(L"themeLabel")->Set(L"高对比度");
            SetStatus(L"已切换为高对比度主题");
            RefreshStatus();
        });
        runtime_->Action(L"themeSimDark", [this]() {
            highContrastTheme_ = false;
            ThemeManager::DebugForceSystemTheme(true, true, false);
            window_.SetTheme(Theme::Dark());
            runtime_->Model().Text(L"themeLabel")->Set(L"深色");
            RefreshStatus();
        });
        runtime_->Action(L"themeSimHighContrast", [this]() {
            highContrastTheme_ = true;
            ThemeManager::DebugForceSystemTheme(true, false, true);
            window_.SetTheme(Theme::HighContrast());
            runtime_->Model().Text(L"themeLabel")->Set(L"高对比度");
            RefreshStatus();
        });
        runtime_->Action(L"themeSimOff", [this]() {
            ThemeManager::DebugForceSystemTheme(false, false, false);
            SetThemeMode(false, L"已关闭模拟并恢复浅色");
        });

        runtime_->Action(L"navSearch", [this]() { ApplyNavFilter(); });
        runtime_->Action(L"navClear", [this]() {
            runtime_->Model().Text(L"navQuery")->Set(L"");
            ApplyNavFilter();
            SetStatus(L"已清除导航过滤，显示全部 30 页");
        });

        runtime_->Action(L"applyPreview", [this]() {
            const std::wstring name = runtime_->Model().Text(L"projectName")->Get();
            const std::wstring feedback = !runtime_->Model().Flag(L"previewEnabled")->Get() ?
                L"请先打开预览开关。" : name.empty() ? L"先输入项目名称。" : L"已应用：" + name;
            runtime_->Model().Text(L"previewFeedback")->Set(feedback);
            SetStatus(feedback);
        });
        runtime_->Action(L"resetPreview", [this]() {
            auto& model = runtime_->Model();
            model.Text(L"projectName")->Set(L"我的桌面应用");
            model.Number(L"previewVolume")->Set(0.64f);
            model.Number(L"previewPercent")->Set(64.0f);
            model.Flag(L"previewEnabled")->Set(true);
            model.Text(L"previewFeedback")->Set(L"已恢复默认预览。");
            SetStatus(L"预览设置已恢复默认值");
        });
        runtime_->Action(L"copyCode", [this]() {
            const auto edit = runtime_->Native<TextEdit>(L"p00_codeText");
            const bool copied = edit && CopyToClipboard(edit->GetText());
            runtime_->Model().Text(L"copyCodeStatus")->Set(copied ? L"代码已复制。" : L"无法访问剪贴板。");
            SetStatus(copied ? L"代码已复制。" : L"无法访问剪贴板。");
        });
        runtime_->Action(L"runtimeInfo", [this]() {
            const bool isWarp = GetActiveRenderDriver() == RenderDriver::WARP;
            wchar_t exe[32768]{};
            const DWORD length = GetModuleFileNameW(nullptr, exe, static_cast<DWORD>(std::size(exe)));
            std::wstring command = std::wstring(L"\"") + exe + L"\" " + (isWarp ? L"--gpu" : L"--warp");
            if (entryPath_.is_absolute()) command += L" \"" + entryPath_.wstring() + L"\"";
            std::vector<wchar_t> buffer(command.begin(), command.end());
            buffer.push_back(0);
            STARTUPINFOW startup{ sizeof(startup) };
            PROCESS_INFORMATION process{};
            if (length == 0 || !CreateProcessW(exe, buffer.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
                const std::wstring text = L"无法启动新的渲染进程；当前仍使用原有渲染设备。";
                runtime_->Model().Text(L"previewFeedback")->Set(text);
                SetStatus(text);
                return;
            }
            CloseHandle(process.hThread);
            CloseHandle(process.hProcess);
            const std::wstring text = isWarp ? L"正在以 GPU 硬件渲染重启…" : L"正在以 WARP 软件渲染重启…";
            runtime_->Model().Text(L"previewFeedback")->Set(text);
            SetStatus(text);
            PostQuitMessage(0);
        });
        runtime_->Action(L"resize800", [this]() { window_.SetSize(800, 600); RefreshStatus(); });
        runtime_->Action(L"resize1024", [this]() { window_.SetSize(1024, 768); RefreshStatus(); });
        runtime_->Action(L"resize1280", [this]() { window_.SetSize(1280, 720); RefreshStatus(); });
        runtime_->Action(L"queryDpi", [this]() { RefreshStatus(); SetStatus(L"已刷新 DPI 与客户区尺寸"); });
        runtime_->Action(L"onPreviewVolume", [this]() {
            const int percent = static_cast<int>(std::lround(runtime_->Model().Number(L"previewVolume")->Get() * 100.0f));
            runtime_->Model().Text(L"previewLabel")->Set(L"预览进度 · " + std::to_wstring(percent) + L"%");
        });
        runtime_->Action(L"commitInput", [this]() {
            const std::wstring draft = runtime_->Model().Text(L"inputDraft")->Get();
            runtime_->Model().Text(L"inputReadout")->Set(L"已提交：" + draft);
            SetStatus(L"输入已提交到 ViewModel 命令");
        });
        runtime_->Action(L"resetListSelection", [this]() {
            runtime_->Model().Number(L"listIndex")->Set(0.0f);
            SetStatus(L"ListView 选择已重置为第一项");
        });
        runtime_->Action(L"listAdd", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) list->AddItem(L"新增项 " + std::to_wstring(51 + listAddCount_++));
            SetStatus(L"ListView：已添加一项");
        });
        runtime_->Action(L"listBatch", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) {
                for (int i = 1; i <= 50; ++i) list->AddItem(L"批量项 " + std::to_wstring(i));
            }
            SetStatus(L"ListView：已批量添加 50 项");
        });
        runtime_->Action(L"listClear", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) list->Clear();
            SetStatus(L"ListView：已清空");
        });
        runtime_->Action(L"listFilter7", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) {
                list->SetFilter([list = list.get()](int row) { return list->GetItemText(row).find(L"7") != std::wstring::npos; });
            }
            SetStatus(L"ListView：已筛选含 7 的项");
        });
        runtime_->Action(L"listHideEven", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) {
                for (int i = 1; i < list->GetItemCount(); i += 2) list->SetItemHidden(i, true);
            }
            SetStatus(L"ListView：已隐藏偶数行");
        });
        runtime_->Action(L"listResetView", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) {
                list->ClearHidden(); list->ClearFilter(); list->ClearViewSort();
            }
            SetStatus(L"ListView：视图已重置");
        });
        runtime_->Action(L"listSortText", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) {
                list->SetViewComparator([list = list.get()](int a, int b) { return list->GetItemText(a) < list->GetItemText(b); });
                list->SortView(true);
            }
            SetStatus(L"ListView：已按文本排序");
        });
        runtime_->Action(L"listSort", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) {
                list->SetViewComparator([list = list.get()](int a, int b) { return list->GetItemText(a) < list->GetItemText(b); });
                list->SortView(listSortAscending_);
            }
            SetStatus(listSortAscending_ ? L"ListView：升序排序" : L"ListView：降序排序");
            listSortAscending_ = !listSortAscending_;
        });
        runtime_->Action(L"listNoSelect", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) list->SetSelectionMode(ListView::SelectionMode::None);
            runtime_->Model().Text(L"listReadout")->Set(L"选择模式：None（禁止选择）");
            SetStatus(L"ListView SelectionMode::None");
        });
        runtime_->Action(L"listRichMode", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) {
                auto rich = std::make_shared<Label>(L"富项 ");
                rich->SetTextColor(ThemeManager::AppTheme().Get(ThemeRole::Accent));
                auto inner = std::make_shared<Label>(L"[内嵌]");
                inner->SetTextColor(ThemeManager::AppTheme().Get(ThemeRole::Danger));
                rich->AddChild(inner);
                list->AddItemWidget(rich);
            }
            SetStatus(L"ListView：已添加真实富文本行（嵌套 Label + 主题角色颜色）");
        });
        auto describeAutoList = [this](const std::wstring& prefix) {
            auto list = runtime_->Native<ListView>(L"p04_autoList");
            if (!list) return prefix;
            list->RefreshChildren();
            return prefix + L" 实际高度：1=" + std::to_wstring(static_cast<int>(list->GetItemHeightAt(0))) +
                L", 2=" + std::to_wstring(static_cast<int>(list->GetItemHeightAt(1))) +
                L", 4=" + std::to_wstring(static_cast<int>(list->GetItemHeightAt(3))) + L" px";
        };
        runtime_->Action(L"listHeightGrow", [this, describeAutoList]() {
            if (auto list = runtime_->Native<ListView>(L"p04_autoList")) {
                list->SetAutoItemHeight(true);
                list->SetItemHeightAt(0, 58.0f);
            }
            const std::wstring text = describeAutoList(L"手动覆盖：") + L"；手动值优先于自动测量";
            runtime_->Model().Text(L"listHeightStatus")->Set(text); SetStatus(L"ListView：" + text);
        });
        runtime_->Action(L"listHeightFixed", [this, describeAutoList]() {
            if (auto list = runtime_->Native<ListView>(L"p04_autoList")) {
                list->SetAutoItemHeight(false); list->SetItemHeight(42.0f);
            }
            const std::wstring text = describeAutoList(L"固定模式：") + L"（自动结果暂不参与布局）";
            runtime_->Model().Text(L"listHeightStatus")->Set(text); SetStatus(L"ListView：" + text);
        });
        runtime_->Action(L"listHeightAuto", [this, describeAutoList]() {
            if (auto list = runtime_->Native<ListView>(L"p04_autoList")) {
                for (int row : { 0, 1 }) list->ClearItemHeightAt(row);
                list->SetAutoItemHeight(true);
                list->RecalculateItemHeights();
            }
            const std::wstring text = describeAutoList(L"自动模式（32–84 px）：");
            runtime_->Model().Text(L"listHeightStatus")->Set(text); SetStatus(L"ListView：" + text);
        });
        runtime_->Action(L"listHeightOverride", [this, describeAutoList]() {
            if (auto list = runtime_->Native<ListView>(L"p04_autoList")) {
                list->SetAutoItemHeight(true);
                list->SetItemHeightAt(1, 78.0f);
            }
            const std::wstring text = describeAutoList(L"手动覆盖：") + L"；第 2 行固定为 78 px";
            runtime_->Model().Text(L"listHeightStatus")->Set(text); SetStatus(L"ListView：" + text);
        });
        runtime_->Action(L"listHeightClear", [this, describeAutoList]() {
            if (auto list = runtime_->Native<ListView>(L"p04_autoList")) {
                for (int row : { 0, 1 }) list->ClearItemHeightAt(row);
            }
            const std::wstring text = describeAutoList(L"已清除覆盖：");
            runtime_->Model().Text(L"listHeightStatus")->Set(text); SetStatus(L"ListView：" + text);
        });
        runtime_->Action(L"listHeightPadding", [this, describeAutoList]() {
            listWidePadding_ = !listWidePadding_;
            if (auto list = runtime_->Native<ListView>(L"p04_autoList")) {
                list->SetAutoItemHeightPadding(listWidePadding_ ? 8.0f : 2.0f);
                list->RecalculateItemHeights();
            }
            const std::wstring text = describeAutoList(listWidePadding_ ? L"垂直留白 8 px/侧：" : L"垂直留白 2 px/侧：");
            runtime_->Model().Text(L"listHeightStatus")->Set(text); SetStatus(L"ListView：" + text);
        });
        runtime_->Action(L"listHeightRecalc", [this, describeAutoList]() {
            if (auto list = runtime_->Native<ListView>(L"p04_autoList")) list->RecalculateItemHeights();
            const std::wstring text = describeAutoList(L"RecalculateItemHeights：");
            runtime_->Model().Text(L"listHeightStatus")->Set(text); SetStatus(L"ListView：" + text);
        });
        runtime_->Action(L"listAsyncFail", [this]() {
            listAsyncFailMode_->store(true);
            if (auto list = runtime_->Native<ListView>(L"p04_asyncList")) list->NotifyReset(40);
            const std::wstring text = L"正在触发异步失败，列表将显示自定义失败占位。";
            runtime_->Model().Text(L"listAsyncStatus")->Set(text); SetStatus(text);
        });
        runtime_->Action(L"listAsyncRestore", [this]() {
            listAsyncFailMode_->store(false);
            if (auto list = runtime_->Native<ListView>(L"p04_asyncList")) {
                if (!list->RetryAsyncLoad()) list->NotifyReset(40);
            }
            const std::wstring text = L"已恢复加载：异步 Provider 重新请求数据。";
            runtime_->Model().Text(L"listAsyncStatus")->Set(text); SetStatus(L"ListView：" + text);
        });
        runtime_->Action(L"listAsyncRetry", [this]() {
            listAsyncFailMode_->store(false);
            if (auto list = runtime_->Native<ListView>(L"p04_asyncList")) {
                if (!list->RetryAsyncLoad()) list->NotifyReset(40);
            }
            const std::wstring text = L"已发起重试，成功后列表显示恢复数据。";
            runtime_->Model().Text(L"listAsyncStatus")->Set(text); SetStatus(L"ListView：" + text);
        });
        runtime_->Action(L"textToggleReadOnly", [this]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_codeEditor")) {
                edit->SetReadOnly(!edit->IsReadOnly());
                SetStatus(edit->IsReadOnly() ? L"TextEdit：已切换为只读" : L"TextEdit：已恢复编辑");
            }
        });
        runtime_->Action(L"textToggleWrap", [this]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_codeEditor")) {
                const bool wrap = edit->GetWrapMode() == TextEdit::WrapMode::NoWrap;
                edit->SetWrapMode(wrap ? TextEdit::WrapMode::WidgetWidth : TextEdit::WrapMode::NoWrap);
                SetStatus(wrap ? L"TextEdit：自动换行已开启" : L"TextEdit：自动换行已关闭");
            }
        });
        runtime_->Action(L"textAppendLine", [this]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_codeEditor")) {
                edit->AppendPlainText(L"\n// 追加行：由 Runtime::Action 写入真实 TextEdit");
                edit->SetCursorLineColumn(edit->LineCount() - 1, 0);
                SetStatus(L"TextEdit：已追加一行");
            }
        });
        runtime_->Action(L"textFindInt", [this]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_codeEditor")) {
                SetStatus(edit->Find(L"int") ? L"TextEdit：已查找并选中 int" : L"TextEdit：未找到 int");
            }
        });
        runtime_->Action(L"textJump", [this]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_codeEditor")) {
                edit->SetCursorLineColumn(4, 2);
                SetStatus(L"TextEdit：光标已定位到第 5 行第 3 列");
            }
        });
        runtime_->Action(L"textToggleLines", [this]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_codeEditor")) {
                edit->SetShowLineNumbers(!edit->IsShowLineNumbers());
                SetStatus(edit->IsShowLineNumbers() ? L"TextEdit：行号已开启" : L"TextEdit：行号已关闭");
            }
        });
        auto stressInfo = [this](const TextEdit& edit, const wchar_t* extra = L"") {
            std::wstring text = L"行数：" + std::to_wstring(edit.LineCount()) +
                L"  ·  常驻 DWrite layout：" + std::to_wstring(edit.DebugCachedLineLayouts()) +
                L"  ·  累计创建：" + std::to_wstring(edit.DebugLineLayoutCreations()) +
                L"  ·  视口缓存上限 ≤ 1024";
            if (extra && *extra) text += L"   ·   " + std::wstring(extra);
            runtime_->Model().Text(L"textStressInfo")->Set(text);
            SetStatus(text);
        };
        runtime_->Action(L"textStressRebuild", [this, stressInfo]() {
            auto edit = runtime_->Native<TextEdit>(L"p13_stressView");
            if (!edit) return;
            std::wstring payload; payload.reserve(3600000u);
            for (int i = 0; i < 100000; ++i) {
                payload += L"[line " + std::to_wstring(i) + L"] virtual viewport stress payload";
                if ((i % 1000) == 0) payload.append(140, L'x');
                payload.push_back(L'\n');
            }
            edit->SetPlainText(std::move(payload));
            edit->SetCursorPosition(0);
            edit->SetScrollOffsetY(0.0f);
            stressInfo(*edit, L"已重建 100000 行（每 1000 行含 140 字符长行）");
        });
        runtime_->Action(L"textStressAppend100", [this, stressInfo]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_stressView")) {
                std::wstring payload;
                const int base = edit->LineCount();
                for (int i = 0; i < 100; ++i)
                    payload += L"[append " + std::to_wstring(base + i) + L"] appended pressure line\n";
                edit->AppendPlainText(payload);
                edit->SetScrollOffsetY(1.0e9f);
                stressInfo(*edit, L"已追加 100 行");
            }
        });
        runtime_->Action(L"textStressTop", [this, stressInfo]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_stressView")) {
                edit->SetCursorPosition(0);
                edit->SetScrollOffsetY(0.0f);
                stressInfo(*edit, L"已跳到顶部");
            }
        });
        runtime_->Action(L"textStressBottom", [this, stressInfo]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_stressView")) {
                edit->SetCursorPosition(static_cast<int>(edit->GetTextView().size()));
                edit->SetScrollOffsetY(1.0e9f);
                stressInfo(*edit, L"已跳到尾部");
            }
        });
        runtime_->Action(L"textStressLine50000", [this, stressInfo]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_stressView")) {
                const std::wstring needle = L"[line 50000]";
                const std::size_t pos = edit->GetTextView().find(needle);
                std::wstring extra = L"未找到第 50000 行";
                if (pos != std::wstring_view::npos) {
                    const std::wstring replace = L"[EDITED 50000]";
                    edit->SetSelection(static_cast<int>(pos), static_cast<int>(pos + needle.size()));
                    const bool replaced = edit->ReplaceRange(static_cast<int>(pos), static_cast<int>(needle.size()), replace);
                    edit->SetCursorPosition(static_cast<int>(pos + replace.size()));
                    edit->EnsureCursorVisible();
                    extra = replaced ? L"已将第 50000 行标记替换为 [EDITED 50000] 并滚动到光标" : L"第 50000 行处于只读状态，替换被拒绝";
                }
                stressInfo(*edit, extra.c_str());
            }
        });
        runtime_->Action(L"textStressWrap", [this, stressInfo]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_stressView")) {
                const bool wrap = edit->GetWrapMode() == TextEdit::WrapMode::NoWrap;
                edit->SetWrapMode(wrap ? TextEdit::WrapMode::WidgetWidth : TextEdit::WrapMode::NoWrap);
                stressInfo(*edit, wrap ? L"已开启自动换行" : L"已关闭自动换行");
            }
        });
        runtime_->Action(L"textStressRefresh", [this, stressInfo]() {
            if (auto edit = runtime_->Native<TextEdit>(L"p13_stressView")) stressInfo(*edit);
        });
        runtime_->Action(L"nestedA", [this]() { runtime_->Model().Number(L"nestedIndex")->Set(0.0f); });
        runtime_->Action(L"nestedB", [this]() { runtime_->Model().Number(L"nestedIndex")->Set(1.0f); });
        runtime_->Action(L"nestedC", [this]() { runtime_->Model().Number(L"nestedIndex")->Set(2.0f); });
        runtime_->Action(L"resetNestedSlider", [this]() {
            runtime_->Model().Number(L"nestedProgressPercent")->Set(50.0f);
            SetStatus(L"嵌套 A 进度已重置为 50%");
        });
        runtime_->Action(L"resetNestedChoice", [this]() {
            runtime_->Model().Number(L"nestedChoice")->Set(0.0f);
            SetStatus(L"嵌套 B 下拉选择已重置");
        });
        runtime_->Action(L"tabSelected", [this]() {
            SetStatus(L"TabView 选择已同步到 ViewModel");
        });
        runtime_->Action(L"progressStep", [this]() {
            const float current = runtime_->Model().Number(L"progressValue")->Get();
            const float next = std::fmod(current + 0.15f, 1.0f);
            runtime_->Model().Number(L"progressValue")->Set(next);
            SetStatus(L"进度已推进 15%");
        });
        runtime_->Action(L"splitCollapseLeft", [this]() {
            if (auto split = runtime_->Native<SplitView>(L"demoSplit")) split->CollapseFirst();
            SetStatus(L"状态：左栏已折叠（点左侧小按钮展开）");
        });
        runtime_->Action(L"splitCollapseRight", [this]() {
            if (auto split = runtime_->Native<SplitView>(L"demoSplit")) split->CollapseSecond();
            SetStatus(L"状态：右栏已折叠（点右侧小按钮展开）");
        });
        runtime_->Action(L"splitExpand", [this]() {
            if (auto split = runtime_->Native<SplitView>(L"demoSplit")) split->Expand();
            SetStatus(L"状态：已展开到最小状态（min = 120px）");
        });
        runtime_->Action(L"splitReset", [this]() {
            if (auto split = runtime_->Native<SplitView>(L"demoSplit")) {
                split->Expand();
                split->SetSplitRatio(0.5f);
            }
            SetStatus(L"状态：已恢复为 50% / 50%");
        });
        runtime_->Action(L"splitPage0", [this]() { runtime_->Model().Number(L"splitPageIndex")->Set(0.0f); });
        runtime_->Action(L"splitPage1", [this]() { runtime_->Model().Number(L"splitPageIndex")->Set(1.0f); });
        runtime_->Action(L"radioDensityChanged", [this]() {
            const int index = static_cast<int>(std::lround(runtime_->Model().Number(L"radioDensity")->Get()));
            SetStatus(L"RadioGroup 布局密度索引：" + std::to_wstring(index));
        });
        runtime_->Action(L"radioThemeChanged", [this]() {
            const int index = static_cast<int>(std::lround(runtime_->Model().Number(L"radioTheme")->Get()));
            SetStatus(L"RadioGroup 主题偏好索引：" + std::to_wstring(index));
        });
        auto dropSelected = [this](const wchar_t* id, const wchar_t* mode) {
            if (auto button = runtime_->Native<Button>(id)) {
                const std::wstring text = L"下拉事件：" + std::wstring(mode) + L" → 选中「" +
                    button->GetDropSelectedText() + L"」，按钮文字「" + button->GetText() + L"」";
                runtime_->Model().Text(L"dropStatus")->Set(text);
                SetStatus(text);
            }
        };
        auto dropClick = [this](const wchar_t* id, const wchar_t* mode, bool opens) {
            if (auto button = runtime_->Native<Button>(id)) {
                const std::wstring text = std::wstring(L"下拉事件：") + mode + L" → 主按钮 Clicked" +
                    (opens ? L"，随后打开菜单" : L"，不自动打开菜单") + L"；当前值「" + button->GetText() + L"」";
                runtime_->Model().Text(L"dropStatus")->Set(text);
                SetStatus(text);
            }
        };
        runtime_->Action(L"drop1Click", [dropClick]() { dropClick(L"p01_drop1", L"写回+点击开", true); });
        runtime_->Action(L"drop2Click", [dropClick]() { dropClick(L"p01_drop2", L"不写回+点击开", true); });
        runtime_->Action(L"drop3Click", [dropClick]() { dropClick(L"p01_drop3", L"写回+点击不开", false); });
        runtime_->Action(L"drop4Click", [dropClick]() { dropClick(L"p01_drop4", L"不写回+点击不开", false); });
        runtime_->Action(L"drop1Selected", [dropSelected]() { dropSelected(L"p01_drop1", L"写回+点击开"); });
        runtime_->Action(L"drop2Selected", [dropSelected]() { dropSelected(L"p01_drop2", L"不写回+点击开"); });
        runtime_->Action(L"drop3Selected", [dropSelected]() { dropSelected(L"p01_drop3", L"写回+点击不开"); });
        runtime_->Action(L"drop4Selected", [dropSelected]() { dropSelected(L"p01_drop4", L"不写回+点击不开"); });
        runtime_->Action(L"dropMenuOpened", [this]() {
            const std::wstring text = L"下拉事件：DropMenuOpened → 菜单已弹出，请选择条目";
            runtime_->Model().Text(L"dropStatus")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"splitClick", [this]() {
            const std::wstring text = L"SplitButton：主按钮 Clicked，不打开箭头菜单";
            runtime_->Model().Text(L"splitStatus")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"splitMenuOpened", [this]() {
            const std::wstring text = L"SplitButton：箭头 DropMenuOpened，菜单已展开";
            runtime_->Model().Text(L"splitStatus")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"splitSelected", [this]() {
            if (auto button = runtime_->Native<Button>(L"p01_split")) {
                const std::wstring text = L"SplitButton：DropSelected → 「" + button->GetDropSelectedText() + L"」";
                runtime_->Model().Text(L"splitStatus")->Set(text);
                SetStatus(text);
            }
        });
        runtime_->Action(L"filterComboSelected", [this]() {
            if (auto combo = runtime_->Native<ComboBox>(L"p01_filterCombo")) {
                const std::wstring text = L"过滤下拉 SelectionChanged → 「" + combo->GetSelectedText() + L"」";
                runtime_->Model().Text(L"comboReadout")->Set(text);
                SetStatus(text);
            }
        });
        runtime_->Action(L"previewComboOpened", [this]() {
            runtime_->Model().Text(L"previewComboStatus")->Set(L"方向键预览，回车提交，Esc 取消");
        });
        runtime_->Action(L"previewComboSelected", [this]() {
            if (auto combo = runtime_->Native<ComboBox>(L"p01_previewCombo")) {
                runtime_->Model().Text(L"previewComboStatus")->Set(L"SelectionChanged：已提交「" + combo->GetSelectedText() + L"」");
            }
        });
        runtime_->Action(L"advanceInputChanged", [this]() {
            if (auto edit = runtime_->Native<TextBox>(L"p02_advFilter")) {
                const std::wstring text = L"TextBox TextChanged：" + edit->GetText();
                runtime_->Model().Text(L"actionNote")->Set(text);
            }
        });
        runtime_->Action(L"advanceInputSubmitted", [this]() {
            std::wstring text = L"输入行为已提交";
            if (auto edit = runtime_->Native<TextBox>(L"p02_advFilter")) text += L"：" + edit->GetText();
            runtime_->Model().Text(L"actionNote")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"openFilesDialog", [this]() {
            FileDialogOptions options;
            options.title = L"选择文件（可多选）";
            options.filters = {
                { L"图片", { L"*.png", L"*.jpg", L"*.jpeg", L"*.bmp", L"*.gif" } },
                { L"文本", { L"*.txt", L"*.log" } },
                { L"所有文件", { L"*.*" } }
            };
            const auto files = FileDialog::OpenFiles(window_.GetHwnd(), options);
            std::wstring text = L"打开文件：已取消";
            if (!files.empty()) {
                text = L"打开文件：共 " + std::to_wstring(files.size()) + L" 个 → " + files.front();
                if (files.size() > 1) text += L" …";
            }
            runtime_->Model().Text(L"openFilesStatus")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"openFolderDialog", [this]() {
            FileDialogOptions options;
            options.title = L"选择文件夹（可多选）";
            options.multiSelect = true;
            const auto folders = FileDialog::PickFolders(window_.GetHwnd(), options);
            std::wstring text = L"选文件夹：已取消";
            if (!folders.empty()) text = L"选文件夹：共 " + std::to_wstring(folders.size()) + L" 个 → " + folders.front();
            runtime_->Model().Text(L"openFolderStatus")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"saveAsDialog", [this]() {
            FileDialogOptions options;
            options.title = L"另存为";
            options.defaultFileName = L"output";
            options.defaultExtension = L"txt";
            options.filters = { { L"文本", { L"*.txt" } }, { L"所有文件", { L"*.*" } } };
            const auto path = FileDialog::SaveOne(window_.GetHwnd(), options);
            const std::wstring text = path ? (L"另存为：" + *path) : L"另存为：已取消";
            runtime_->Model().Text(L"saveAsStatus")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"colorPicked", [this]() {
            if (auto picker = runtime_->Native<ColorPicker>(L"p02_colorPicker")) {
                const std::wstring text = L"ColorPicker ColorChanged：" + picker->GetHex();
                runtime_->Model().Text(L"actionNote")->Set(text);
                SetStatus(text);
            }
        });
        runtime_->Action(L"toggleDebugChannel", [this]() {
            debugEnabled_ = !debugEnabled_;
            ZufyUI::SetDebugEnabled(debugEnabled_);
            const std::wstring text = debugEnabled_ ? L"（调试开启）" : L"（调试关闭）";
            runtime_->Model().Text(L"debugStatus")->Set(text);
            runtime_->Model().Text(L"actionNote")->Set(L"调试通道：" + std::wstring(debugEnabled_ ? L"开" : L"关"));
            SetStatus(L"调试通道已" + std::wstring(debugEnabled_ ? L"开启" : L"关闭"));
        });
        runtime_->Action(L"exportElementTree", [this]() {
            const std::wstring tree = ZufyUI::detail::DumpWindowTree(&window_);
            const std::wstring text = L"元素树已导出：" + std::to_wstring(tree.size()) + L" 字符";
            runtime_->Model().Text(L"actionNote")->Set(text);
            runtime_->Model().Text(L"debugStatus")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"exportFrameStats", [this]() {
            ZufyUI::SetDebugEnabled(true); debugEnabled_ = true;
            const std::wstring stats = ZufyUI::detail::DumpFrameStats(&window_);
            const std::wstring text = L"帧统计已导出：" + std::to_wstring(stats.size()) + L" 字符";
            runtime_->Model().Text(L"actionNote")->Set(stats.empty() ? text : stats.substr(0, 120));
            runtime_->Model().Text(L"debugStatus")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"focusFilterBox", [this]() {
            auto edit = runtime_->Native<TextBox>(L"p02_advFilter");
            if (edit) window_.FocusElement(edit.get());
            const std::wstring text = edit ? L"已聚焦 p02_advFilter（TextBox）" : L"未找到 filterBox";
            runtime_->Model().Text(L"actionNote")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"tableSelectionChanged", [this]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) {
                const int row = table->GetCurrentRow();
                const int column = table->GetCurrentColumn();
                if (row >= 0 && column >= 0) {
                    const std::wstring text = L"选中第 " + std::to_wstring(row + 1) + L" 行，第 " + std::to_wstring(column + 1) + L" 列";
                    runtime_->Model().Text(L"tableReadout")->Set(text);
                    SetStatus(text);
                }
            }
        });
        auto setTableReadout = [this](const std::wstring& text) {
            runtime_->Model().Text(L"tableReadout")->Set(text);
            SetStatus(text);
        };
        runtime_->Action(L"tableRowSelect", [this, setTableReadout]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) table->SetSelectionMode(TableView::SelectionMode::Row);
            setTableReadout(L"TableView 选择模式：Row（整行）");
        });
        runtime_->Action(L"tableColumnSelect", [this, setTableReadout]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) table->SetSelectionMode(TableView::SelectionMode::Column);
            setTableReadout(L"TableView 选择模式：Column（整列）");
        });
        runtime_->Action(L"tableCellSelect", [this, setTableReadout]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) table->SetSelectionMode(TableView::SelectionMode::Cell);
            setTableReadout(L"TableView 选择模式：Cell（单元格）");
        });
        runtime_->Action(L"tableHideNote", [this, setTableReadout]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) {
                const bool visible = !table->IsColumnVisible(3);
                table->SetColumnVisible(3, visible);
                if (auto button = runtime_->Native<Button>(L"p05_hideCol")) button->SetText(visible ? L"隐藏备注列" : L"显示备注列");
                setTableReadout(visible ? L"备注列已恢复，自动占用剩余宽度" : L"备注已隐藏，城市列自动补齐剩余宽度");
            }
        });
        runtime_->Action(L"tableSortAge", [this, setTableReadout]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) table->SortByColumn(1, tableSortAscending_);
            setTableReadout(tableSortAscending_ ? L"已按「年龄」列升序排序" : L"已按「年龄」列降序排序");
            tableSortAscending_ = !tableSortAscending_;
        });
        runtime_->Action(L"tableHideEven", [this, setTableReadout]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) for (int i = 1; i < table->GetRowCount(); i += 2) table->SetItemHidden(i, true);
            setTableReadout(L"已隐藏偶数行");
        });
        runtime_->Action(L"tableFilter1", [this, setTableReadout]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) {
                table->SetFilter([table = table.get()](int row) {
                    return table->GetItemText(row, 0).find(L'1') != std::wstring::npos;
                });
            }
            setTableReadout(L"已应用筛选视图（成员含字符 1）");
        });
        runtime_->Action(L"tableResetView", [this, setTableReadout]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) {
                table->ClearFilter(); table->ClearHidden(); table->ClearViewSort(); table->SetColumnVisible(3, true);
            }
            if (auto button = runtime_->Native<Button>(L"p05_hideCol")) button->SetText(L"隐藏备注列");
            tableSortAscending_ = true;
            setTableReadout(L"表格视图已重置：显示全部行列");
        });
        runtime_->Action(L"treeEvent", [this]() {
            runtime_->Model().Text(L"actionNote")->Set(L"TreeView 节点选择或展开状态已变化");
            SetStatus(L"TreeView 事件已触发");
        });
        runtime_->Action(L"treeExpandAll", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) tree->ExpandAll();
            SetStatus(L"TreeView 已展开全部节点");
        });
        runtime_->Action(L"treeCollapseAll", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) tree->CollapseAll();
            SetStatus(L"TreeView 已折叠全部节点");
        });
        runtime_->Action(L"treeSelectAll", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) {
                tree->SetSelectionMode(TreeView::SelectionMode::Extended);
                tree->SelectAll();
                const std::wstring text = L"选中 " + std::to_wstring(tree->GetSelectedCount()) + L" 个节点";
                runtime_->Model().Text(L"treeSelected")->Set(text);
                SetStatus(L"TreeView：" + text);
            }
        });
        runtime_->Action(L"treeAddNode", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) {
                auto selected = tree->GetSelectedNode();
                if (selected) {
                    auto child = tree->AddChild(selected, std::vector<std::wstring>{ L"新节点", std::to_wstring(selected->depth + 2), L"新建" });
                    if (child) child->icon = L"\u2022";
                    tree->ExpandNode(selected, true);
                } else {
                    auto root = tree->AddRoot(std::vector<std::wstring>{ L"新节点", L"-", L"根" });
                    if (root) root->icon = L"\u2022";
                }
                runtime_->Model().Text(L"treeSelected")->Set(L"节点总数：" + std::to_wstring(tree->GetTotalNodeCount()));
            }
            runtime_->Model().Text(L"actionNote")->Set(L"已按当前选择添加三列节点");
            SetStatus(L"TreeView：添加节点成功");
        });
        runtime_->Action(L"treeNewNode", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) {
                auto selected = tree->GetSelectedNode();
                std::shared_ptr<TreeNode> created;
                if (selected) {
                    created = tree->AddChild(selected, std::vector<std::wstring>{ L"新子节点", std::to_wstring(selected->depth + 2), L"新建" });
                    tree->ExpandNode(selected, true);
                } else {
                    created = tree->AddRoot(std::vector<std::wstring>{ L"新节点", L"-", L"根" });
                }
                if (created) created->icon = L"\u2022";
                runtime_->Model().Text(L"treeSelected")->Set(L"节点总数：" + std::to_wstring(tree->GetTotalNodeCount()));
            }
            runtime_->Model().Text(L"actionNote")->Set(L"已创建新节点");
            SetStatus(L"TreeView：新节点已创建");
        });
        runtime_->Action(L"treeDeleteNode", [this]() {
            std::wstring text = L"没有可删除的选中节点";
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) {
                const auto selected = tree->GetSelectedNodes();
                if (!selected.empty()) {
                    for (const auto& item : selected) tree->RemoveNode(item);
                    runtime_->Model().Text(L"treeSelected")->Set(L"节点总数：" + std::to_wstring(tree->GetTotalNodeCount()));
                    text = L"已删除 " + std::to_wstring(selected.size()) + L" 个选中节点";
                }
            }
            runtime_->Model().Text(L"actionNote")->Set(text); SetStatus(text);
        });
        runtime_->Action(L"treeSortName", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) {
                tree->SortChildren(nullptr, true, [](const std::shared_ptr<TreeNode>& a, const std::shared_ptr<TreeNode>& b) {
                    const std::wstring av = a && !a->columns.empty() ? a->columns[0]->GetText() : L"";
                    const std::wstring bv = b && !b->columns.empty() ? b->columns[0]->GetText() : L"";
                    return av < bv;
                });
            }
            runtime_->Model().Text(L"actionNote")->Set(L"已按节点名称递归排序"); SetStatus(L"TreeView：按名称排序完成");
        });
        runtime_->Action(L"treeBasicExpandAll", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeBasic")) tree->ExpandAll();
            SetStatus(L"TreeView 已展开全部节点");
        });
        runtime_->Action(L"treeBasicCollapseAll", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeBasic")) tree->CollapseAll();
            SetStatus(L"TreeView 已折叠全部节点");
        });
        runtime_->Action(L"treeBasicSearch", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeBasic")) tree->Search(L"插画");
            SetStatus(L"已在项目文件中搜索“插画”");
        });
        runtime_->Action(L"treeBasicClearFilter", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeBasic")) tree->ClearFilter();
            SetStatus(L"TreeView 已清除过滤");
        });
        runtime_->Action(L"imageZoomIn", [this]() {
            imageZoom_ = std::clamp(imageZoom_ + 0.2f, 0.5f, 4.0f);
            if (auto viewer = runtime_->Native<ImageViewer>(L"p08_viewer")) viewer->SetZoom(imageZoom_);
            SetStatus(L"ImageViewer 缩放：" + FormatFloat(imageZoom_, 1) + L"x");
        });
        runtime_->Action(L"imageZoomOut", [this]() {
            imageZoom_ = std::clamp(imageZoom_ - 0.2f, 0.5f, 4.0f);
            if (auto viewer = runtime_->Native<ImageViewer>(L"p08_viewer")) viewer->SetZoom(imageZoom_);
            SetStatus(L"ImageViewer 缩放：" + FormatFloat(imageZoom_, 1) + L"x");
        });
        runtime_->Action(L"imageReset", [this]() {
            imageZoom_ = 1.25f;
            if (auto viewer = runtime_->Native<ImageViewer>(L"p08_viewer")) viewer->SetZoom(imageZoom_);
            SetStatus(L"ImageViewer 缩放已重置");
        });
        runtime_->Action(L"backdropNone", [this]() { SetBackdropChoice(BackdropChoice::None, L"窗口背景已切换为无材质"); });
        runtime_->Action(L"backdropMica", [this]() { SetBackdropChoice(BackdropChoice::Mica, L"窗口背景已切换为云母 Mica"); });
        runtime_->Action(L"backdropAcrylic", [this]() { SetBackdropChoice(BackdropChoice::Acrylic, L"窗口背景已切换为亚克力 Acrylic"); });
        runtime_->Action(L"toggleDrawer", [this]() {
            auto open = runtime_->Model().Flag(L"drawerOpen");
            const bool permanent = runtime_->Model().Number(L"drawerModeIndex")->Get() == 2.0f;
            open->Set(permanent || !open->Get());
            SetStatus(permanent ? L"常驻模式下抽屉保持打开" : open->Get() ? L"已打开筛选面板" : L"已关闭筛选面板");
        });
        runtime_->Action(L"closeDrawer", [this]() {
            const int mode = static_cast<int>(std::lround(runtime_->Model().Number(L"drawerModeIndex")->Get()));
            if (mode == 2) {
                runtime_->Model().Text(L"drawerState")->Set(L"抽屉：常驻打开（Permanent 模式关闭无效）");
                SetStatus(L"Permanent Drawer：保持常驻打开");
                return;
            }
            runtime_->Model().Flag(L"drawerOpen")->Set(false);
            runtime_->Model().Text(L"drawerState")->Set(L"抽屉：关闭");
            SetStatus(L"抽屉已关闭");
        });
        runtime_->Action(L"drawerEvent", [this]() {
            const bool open = runtime_->Model().Flag(L"drawerOpen")->Get();
            runtime_->Model().Text(L"drawerState")->Set(open ? L"抽屉：打开" : L"抽屉：关闭");
            SetStatus(open ? L"Drawer openChanged → 已打开" : L"Drawer openChanged → 已关闭");
        });
        runtime_->Action(L"drawerSideChanged", [this]() {
            const int side = std::clamp(static_cast<int>(std::lround(runtime_->Model().Number(L"drawerSide")->Get())), 0, 3);
            if (auto drawer = runtime_->Native<Drawer>(L"mainDrawer")) drawer->SetSide(static_cast<DrawerSide>(side));
        });
        runtime_->Action(L"drawerModeChanged", [this]() {
            const int mode = std::clamp(static_cast<int>(std::lround(runtime_->Model().Number(L"drawerModeIndex")->Get())), 0, 2);
            if (auto drawer = runtime_->Native<Drawer>(L"mainDrawer")) {
                drawer->SetMode(static_cast<DrawerMode>(mode));
                drawer->SetModal(mode == 0);
            }
            if (mode == 2) runtime_->Model().Flag(L"drawerOpen")->Set(true);
            const wchar_t* modes[] = { L"Overlay：遮罩模态，点外部/Esc 关闭", L"Push：内容让位，可关闭", L"Permanent：常驻侧栏，Close 无效" };
            runtime_->Model().Text(L"drawerState")->Set(std::wstring(L"抽屉：") + modes[mode]);
            SetStatus(std::wstring(L"Drawer 模式 → ") + modes[mode]);
        });
        runtime_->Action(L"refreshBar", [this]() { RefreshBarChart(); });
        runtime_->Action(L"barGrouped", [this]() {
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) chart->SetStackMode(BarChart::StackMode::Grouped);
        });
        runtime_->Action(L"barStacked", [this]() {
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) chart->SetStackMode(BarChart::StackMode::Stacked);
        });
        runtime_->Action(L"barPercent", [this]() {
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) chart->SetStackMode(BarChart::StackMode::PercentStacked);
        });
        runtime_->Action(L"barOverlap", [this]() {
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) chart->SetStackMode(BarChart::StackMode::Overlapped);
        });
        runtime_->Action(L"barValuesToggle", [this]() {
            barShowValues_ = !barShowValues_;
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) chart->SetShowValues(barShowValues_);
        });
        runtime_->Action(L"barGridToggle", [this]() {
            barShowGrid_ = !barShowGrid_;
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) chart->SetShowGrid(barShowGrid_);
        });
        runtime_->Action(L"barOutline", [this]() {
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) chart->SetBarOutline(1.5f);
        });
        runtime_->Action(L"barHRef", [this]() {
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) chart->SetReferenceLine(100.0, L"目标 100");
        });
        runtime_->Action(L"barVRef", [this]() {
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) chart->SetVReferenceLine(2, L"三月");
        });
        runtime_->Action(L"barOrientationToggle", [this]() {
            barHorizontal_ = !barHorizontal_;
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) {
                chart->SetOrientation(barHorizontal_ ? BarChart::Orientation::Horizontal : BarChart::Orientation::Vertical);
            }
            SetStatus(barHorizontal_ ? L"条形图已切换为横向" : L"条形图已切换为纵向");
        });
        runtime_->Action(L"barStyleCycle", [this]() {
            barStyleStep_ = (barStyleStep_ + 1) % 3;
            if (auto chart = runtime_->Native<BarChart>(L"barChart")) {
                chart->SetStackMode(barStyleStep_ == 0 ? BarChart::StackMode::Grouped :
                    barStyleStep_ == 1 ? BarChart::StackMode::Stacked : BarChart::StackMode::PercentStacked);
            }
            const wchar_t* mode = barStyleStep_ == 0 ? L"分组" : barStyleStep_ == 1 ? L"堆叠" : L"百分比堆叠";
            runtime_->Model().Text(L"barInfo")->Set(std::wstring(L"6 个月 · 2 系列 · ") + mode);
            SetStatus(std::wstring(L"条形图堆叠模式：") + mode);
        });
        runtime_->Action(L"refreshLine", [this]() { RefreshLineChart(); });
        runtime_->Action(L"lineSmoothToggle", [this]() {
            lineSmooth_ = !lineSmooth_;
            if (auto chart = runtime_->Native<LineChart>(L"lineChart")) chart->SetSmooth(lineSmooth_);
            SetStatus(lineSmooth_ ? L"折线图已启用平滑曲线" : L"折线图已切换为折线");
        });
        runtime_->Action(L"lineAreaToggle", [this]() {
            lineArea_ = !lineArea_;
            if (auto chart = runtime_->Native<LineChart>(L"lineChart")) chart->SetAreaFill(lineArea_, 0.20f);
            SetStatus(lineArea_ ? L"折线图已开启面积填充" : L"折线图已关闭面积填充");
        });
        runtime_->Action(L"lineDashToggle", [this]() {
            lineDashed_ = !lineDashed_;
            if (auto chart = runtime_->Native<LineChart>(L"lineChart")) chart->SetDashed(lineDashed_);
        });
        runtime_->Action(L"lineMarkersToggle", [this]() {
            lineMarkers_ = !lineMarkers_;
            if (auto chart = runtime_->Native<LineChart>(L"lineChart")) chart->SetShowMarkers(lineMarkers_);
        });
        runtime_->Action(L"lineValuesToggle", [this]() {
            lineValues_ = !lineValues_;
            if (auto chart = runtime_->Native<LineChart>(L"lineChart")) chart->SetShowValues(lineValues_);
        });
        runtime_->Action(L"lineShadowToggle", [this]() {
            lineShadow_ = !lineShadow_;
            if (auto chart = runtime_->Native<LineChart>(L"lineChart")) chart->SetShadow(lineShadow_);
        });
        runtime_->Action(L"refreshPie", [this]() { RefreshPieChart(); });
        runtime_->Action(L"pieDonutToggle", [this]() {
            pieDonut_ = !pieDonut_;
            if (auto chart = runtime_->Native<PieChart>(L"pieChart")) chart->SetDonut(pieDonut_ ? 0.55f : 0.0f);
            runtime_->Model().Text(L"pieInfo")->Set(pieDonut_ ? L"4 个分类 · 环形 55%" : L"4 个分类 · 实心饼图");
            SetStatus(pieDonut_ ? L"饼图已切换为环形图" : L"饼图已切换为实心饼图");
        });
        runtime_->Action(L"pieLabelModeCycle", [this]() {
            pieLabelMode_ = (pieLabelMode_ + 1) % 4;
            if (auto chart = runtime_->Native<PieChart>(L"pieChart")) {
                chart->SetLabelMode(pieLabelMode_ == 0 ? PieChart::LabelMode::None :
                    pieLabelMode_ == 1 ? PieChart::LabelMode::Percent :
                    pieLabelMode_ == 2 ? PieChart::LabelMode::Value : PieChart::LabelMode::LabelAndPercent);
            }
        });
        runtime_->Action(L"pieDirectionToggle", [this]() {
            pieClockwise_ = !pieClockwise_;
            if (auto chart = runtime_->Native<PieChart>(L"pieChart")) chart->SetClockwise(pieClockwise_);
        });
        runtime_->Action(L"pieGapToggle", [this]() {
            pieGap_ = !pieGap_;
            if (auto chart = runtime_->Native<PieChart>(L"pieChart")) chart->SetSliceGap(pieGap_ ? 2.0f : 0.0f);
        });
        runtime_->Action(L"pieZoomIn", [this]() {
            if (auto chart = runtime_->Native<PieChart>(L"pieChart")) chart->SetZoom(1.6f);
        });
        runtime_->Action(L"pieZoomReset", [this]() {
            if (auto chart = runtime_->Native<PieChart>(L"pieChart")) chart->SetZoom(1.0f);
        });
        runtime_->Action(L"dropDemo", [this]() {
            runtime_->Model().Text(L"actionNote")->Set(L"FileDropZone 控件已响应；OLE 数据包请由 C++ 宿主提供。");
            SetStatus(L"FileDropZone 交互已记录");
        });
        runtime_->Action(L"settingsEvent", [this]() {
            runtime_->Model().Text(L"actionNote")->Set(L"SettingsList 行点击已触发 Runtime::Action");
            SetStatus(L"设置行已点击");
        });
        runtime_->Action(L"notifyInfo", [this]() {
            if (auto notification = runtime_->Native<Notification>(L"p28_notification")) {
                notification->Enqueue(L"通知队列：设置已同步", InfoLevel::Success, 2600);
                SetStatus(L"已向 Notification 入队一条 Success 消息");
            } else SetStatus(L"Notification 目标不存在");
        });
        runtime_->Action(L"notifySuccess", [this]() {
            if (auto notification = runtime_->Native<Notification>(L"p28_notification")) {
                notification->Enqueue(L"操作成功 · 状态已同步到 ViewModel", InfoLevel::Success, 2600);
                SetStatus(L"已向 Notification 入队一条 Success 消息");
            } else SetStatus(L"Notification 目标不存在");
        });
        runtime_->Action(L"toastDemo", [this]() {
            if (auto stack = runtime_->Native<ToastStack>(L"p19_extToast")) {
                stack->Push(L"ToastStack：页面主体仍共享单一 DComp 表面", InfoLevel::Info, 3200);
                SetStatus(L"已向 ToastStack 推入一条消息");
            } else SetStatus(L"ToastStack 目标不存在");
        });
        runtime_->Action(L"contextDemo", [this]() {
            if (auto menu = BuildContextMenu(5)) menu->ShowAtCursor();
            runtime_->Model().Text(L"actionNote")->Set(L"已在鼠标位置打开声明式宿主 Menu；右键卡片/按钮也可打开。");
            SetStatus(L"菜单命令已执行并弹出真实右键菜单");
        });
        runtime_->Action(L"dateEvent", [this](const zd::EventContext& context) {
            std::wstring detail = context.id.empty() ? L"日期/时间控件" : context.id;
            if (context.event == L"valueChanged") detail += L" · valueChanged";
            else if (context.event == L"dateChanged") detail += L" · dateChanged";
            else if (context.event == L"timeChanged") detail += L" · timeChanged";
            else if (context.event == L"rangeChanged") detail += L" · rangeChanged";
            if (context.dateTime.has_value()) {
                wchar_t buffer[96]{};
                swprintf_s(buffer, L"%04u-%02u-%02u %02u:%02u:%02u",
                    context.dateTime->wYear, context.dateTime->wMonth, context.dateTime->wDay,
                    context.dateTime->wHour, context.dateTime->wMinute, context.dateTime->wSecond);
                detail += L" → ";
                detail += buffer;
            }
            const std::wstring text = L"日期时间已变化：" + detail;
            runtime_->Model().Text(L"dateFeedback")->Set(text);
            SetStatus(text);
        });
        runtime_->Action(L"pageSearch", [this]() {
            const std::wstring query = runtime_->Model().Text(L"pageQuery")->Get();
            runtime_->Model().Text(L"inputReadout")->Set(query.empty() ? L"搜索已清空" : L"当前搜索：" + query);
            SetStatus(L"页面 SearchBox 已提交查询");
        });
        runtime_->Action(L"pageClear", [this]() {
            runtime_->Model().Text(L"inputReadout")->Set(L"搜索已清空");
            SetStatus(L"SearchBox 已清空");
        });
        runtime_->Action(L"promoteTheme", [this]() {
            SetThemeMode(!runtime_->Model().Flag(L"darkMode")->Get(), nullptr);
        });
        auto adjustDsl = [this](float delta) {
            auto cell = runtime_->Model().Number(L"dslClickCount");
            cell->Set(cell->Get() + delta);
        };
        runtime_->Action(L"dslPlus1", [adjustDsl]() { adjustDsl(1.0f); });
        runtime_->Action(L"dslPlus10", [adjustDsl]() { adjustDsl(10.0f); });
        runtime_->Action(L"dslMinus1", [adjustDsl]() { adjustDsl(-1.0f); });
        runtime_->Action(L"scrollTopEvent", [this]() {
            runtime_->Model().Text(L"actionNote")->Set(L"ScrollViewer 滚动位置已变化");
        });
        RegisterExtendedActions();
    }

    #include "ExtendedActions.inc"

    void ConfigureApplicationMenus() {
        if (!runtime_) return;
        auto bar = runtime_->Native<MenuBar>(L"appMenuBar");
        if (!bar || bar->MenuCount() < 6) return;
        bar->CloseMenu();
        auto notify = [this](const std::wstring& title, const std::wstring& detail) {
            const std::wstring message = title + L" → " + detail;
            runtime_->Model().Text(L"actionNote")->Set(detail);
            SetStatus(message);
        };
        auto menu = [&](int index) { return bar->GetMenu(index); };
        if (auto m = menu(0)) {
            m->items.clear();
            m->AddItem(L"新建", [notify]() { notify(L"文件", L"新建（演示项）"); });
            m->AddItem(L"打开…", [notify]() { notify(L"文件", L"打开（演示项）"); });
            m->AddItem(L"保存", [notify]() { notify(L"文件", L"保存（演示项）"); });
            m->AddSeparator();
            m->AddItem(L"退出", [this]() { if (window_.GetHwnd()) PostMessageW(window_.GetHwnd(), WM_CLOSE, 0, 0); });
        }
        if (auto m = menu(1)) {
            m->items.clear();
            m->AddItem(L"撤销", [notify]() { notify(L"编辑", L"撤销（未接编辑器，仅演示菜单项）"); });
            m->AddItem(L"重做", [notify]() { notify(L"编辑", L"重做（未接编辑器，仅演示菜单项）"); });
            m->AddSeparator();
            m->AddItem(L"复制", [this, notify]() { CopyToClipboard(L"ZufyUI"); notify(L"编辑", L"已复制演示文本"); });
            m->AddItem(L"粘贴", [notify]() { notify(L"编辑", L"粘贴（演示项）"); });
        }
        if (auto m = menu(2)) {
            m->items.clear();
            bool statusVisible = true;
            if (auto status = runtime_->Native<StatusBar>(L"demoStatusBar")) statusVisible = status->IsVisible();
            m->AddCheckItemCb(L"显示状态栏", statusVisible, [this](bool on) {
                if (auto status = runtime_->Native<StatusBar>(L"demoStatusBar")) status->SetVisible(on);
                SetStatus(on ? L"状态栏: 显示" : L"状态栏: 隐藏");
            });
            m->AddCheckItemCb(L"自定义标题栏", window_.HasCustomTitleBar(), [this, notify](bool on) {
                window_.SetCustomTitleBar(on ? EnsureCustomTitleBar() : nullptr);
                runtime_->Model().Flag(L"frameCustomTitle")->Set(on);
                notify(L"视图", on ? L"自定义标题栏: 已启用" : L"自定义标题栏: 已恢复系统标题栏");
            });
            m->AddCheckItemCb(L"可调整大小", window_.IsResizable(), [this](bool on) {
                window_.SetResizable(on);
                SetStatus(on ? L"窗口已允许调整大小" : L"窗口已禁止调整大小");
            });
            m->AddSeparator();
            auto pages = std::make_shared<Menu>();
            for (std::size_t i = 0; i < kPages.size(); ++i) {
                const float target = static_cast<float>(i);
                pages->AddItem(kPages[i].name, [this, target]() {
                    runtime_->Model().Number(L"pageIndex")->Set(target);
                });
            }
            m->AddSubmenu(L"跳转到页面", pages);
            auto backdrop = std::make_shared<Menu>();
            backdrop->AddItem(L"无背景", [this]() { SetBackdropChoice(BackdropChoice::None, L"视图 → 背景层: 无背景"); });
            backdrop->AddItem(L"亚克力", [this]() { SetBackdropChoice(BackdropChoice::Acrylic, L"视图 → 背景层: 亚克力"); });
            backdrop->AddItem(L"云母", [this]() { SetBackdropChoice(BackdropChoice::Mica, L"视图 → 背景层: 云母"); });
            m->AddSubmenu(L"背景层", backdrop);
            auto sizes = std::make_shared<Menu>();
            sizes->AddItem(L"800 × 600（最小）", [this]() { window_.SetSize(800, 600); RefreshStatus(); });
            sizes->AddItem(L"1024 × 768", [this]() { window_.SetSize(1024, 768); RefreshStatus(); });
            sizes->AddItem(L"1280 × 720", [this]() { window_.SetSize(1280, 720); RefreshStatus(); });
            m->AddSubmenu(L"窗口尺寸", sizes);
            auto fps = std::make_shared<Menu>();
            fps->AddItem(L"不限制（跟随显示器）", [this]() { window_.SetFrameRateLimit(0); SetStatus(L"帧率: 跟随显示器"); });
            fps->AddItem(L"60 FPS", [this]() { window_.SetFrameRateLimit(60); SetStatus(L"帧率上限: 60 FPS"); });
            fps->AddItem(L"120 FPS", [this]() { window_.SetFrameRateLimit(120); SetStatus(L"帧率上限: 120 FPS"); });
            m->AddSubmenu(L"帧率上限", fps);
            m->AddCheckItemCb(L"暂停演示动画", animationsPaused_, [this](bool on) {
                animationsPaused_ = on;
                window_.SetAnimationsPaused(on);
                SetStatus(on ? L"演示动画已暂停" : L"演示动画已恢复");
            });
        }
        if (auto m = menu(3)) {
            m->items.clear();
            m->AddCheckItemCb(L"跟随系统主题", ThemeManager::IsFollowingSystem(), [this, notify](bool on) {
                ThemeManager::SetFollowSystem(on);
                if (on) {
                    highContrastTheme_ = false;
                    window_.SetUseAppTheme(true);
                    window_.RequestThemeReapply();
                } else {
                    window_.SetTheme(runtime_->Model().Flag(L"darkMode")->Get() ? Theme::Dark() : Theme::Light());
                }
                notify(L"主题", on ? L"跟随系统主题" : L"手动主题");
            });
            m->AddSeparator();
            m->AddItem(L"浅色", [this]() { SetThemeMode(false, L"主题 → 浅色"); });
            m->AddItem(L"深色", [this]() { SetThemeMode(true, L"主题 → 深色"); });
            m->AddItem(L"高对比度", [this]() { highContrastTheme_ = true; ThemeManager::SetAppTheme(Theme::HighContrast()); window_.SetTheme(Theme::HighContrast()); window_.RequestThemeReapply(); SetStatus(L"主题 → 高对比度"); });
            m->AddSeparator();
            m->AddItem(L"模拟系统: 深色", [this]() { ThemeManager::DebugForceSystemTheme(true, true, false); SetThemeMode(true, L"主题 → 模拟系统深色"); });
            m->AddItem(L"模拟系统: 高对比度", [this]() { ThemeManager::DebugForceSystemTheme(true, false, true); SetStatus(L"主题 → 模拟系统高对比度"); });
            m->AddItem(L"关闭模拟", [this]() { ThemeManager::DebugForceSystemTheme(false, false, false); SetThemeMode(false, L"主题 → 已关闭模拟"); });
        }
        if (auto m = menu(4)) {
            m->items.clear();
            m->AddCheckItemCb(L"调试通道", debugEnabled_, [this, notify](bool on) {
                debugEnabled_ = on;
                ZufyUI::SetDebugEnabled(on);
                notify(L"工具", on ? L"调试通道: 开" : L"调试通道: 关");
            });
            m->AddItem(L"导出元素树", [this, notify]() {
                const std::wstring tree = ZufyUI::detail::DumpWindowTree(&window_);
                notify(L"工具", L"元素树已导出（" + std::to_wstring(tree.size()) + L" 字符）");
            });
            m->AddItem(L"导出帧统计", [this, notify]() {
                ZufyUI::SetDebugEnabled(true); debugEnabled_ = true;
                const std::wstring stats = ZufyUI::detail::DumpFrameStats(&window_);
                notify(L"工具", L"帧统计已导出（" + std::to_wstring(stats.size()) + L" 字符）");
            });
        }
        if (auto m = menu(5)) {
            m->items.clear();
            m->AddItem(L"关于 ZufyUI", [notify]() { notify(L"关于", L"ZufyUI 声明式展厅 v" ZufyUI_VERSION_STRING); });
            m->AddItem(L"菜单键盘操作", [notify]() { notify(L"帮助", L"Alt / F10 打开菜单，方向键选择，Enter 执行，Esc 关闭。"); });
        }
    }

    std::shared_ptr<Menu> BuildContextMenu(int variant) {
        auto menu = std::make_shared<Menu>();
        auto note = [this](const std::wstring& text) {
            runtime_->Model().Text(L"actionNote")->Set(L"菜单回调：" + text);
            SetStatus(L"右键菜单 → " + text);
        };
        auto item = [&](const std::wstring& text, bool enabled = true, bool danger = false) {
            auto value = Menu::MakeItem(text, [note, text]() { note(text); });
            value->enabled = enabled;
            value->danger = danger;
            return value;
        };
        if (variant == 0) {
            menu->AddRow({ item(L"打开"), item(L"打开位置") });
        } else if (variant == 1) {
            menu->AddRow({ item(L"复制"), item(L"剪切"), item(L"删除", true, true) });
        } else if (variant == 2) {
            menu->AddRow({ item(L"新建"), item(L"保存"), item(L"刷新"), item(L"固定"), item(L"禁用", false) });
        } else if (variant == 3) {
            auto a = item(L"图标项"); a->SetGlyphIcon(Icon::Favorite, 18.0f);
            auto b = item(L"第二项"); b->SetGlyphIcon(Icon::Edit, 18.0f);
            MenuRowOptions options; options.layout = MenuRowLayout::IconTop; options.columns = 2;
            menu->AddRow({ a, b }, options);
        } else if (variant == 4) {
            for (int i = 1; i <= 30; ++i) menu->AddItem(L"压力菜单项 " + std::to_wstring(i), [note, i]() { note(L"压力项 " + std::to_wstring(i)); });
        } else if (variant == 5) {
            MenuRowOptions options; options.columns = 4; options.showShortcuts = true;
            auto a = item(L"新建"); a->shortcut = L"Ctrl+N";
            auto b = item(L"保存"); b->shortcut = L"Ctrl+S";
            auto c = item(L"删除", true, true); c->shortcut = L"Del";
            auto d = item(L"更多");
            auto sub = std::make_shared<Menu>();
            sub->AddItem(L"子项一", [note]() { note(L"子项一"); });
            sub->AddItem(L"子项二", [note]() { note(L"子项二"); });
            d->type = MenuItem::Type::Submenu; d->submenu = sub;
            menu->AddRow({ a, b, c, d }, options);
        } else {
            menu->AddItem(L"动态刷新数据", [this]() { RefreshBarChart(); SetStatus(L"动态菜单 → 刷新 BarChart"); });
            menu->AddItem(L"切换主题", [this]() { SetThemeMode(!runtime_->Model().Flag(L"darkMode")->Get(), L"动态菜单 → 切换主题"); });
            menu->AddSeparator();
            auto nested = std::make_shared<Menu>();
            nested->AddItem(L"打开主题页", [this]() { runtime_->Model().Number(L"pageIndex")->Set(19.0f); });
            nested->AddItem(L"打开图表页", [this]() { runtime_->Model().Number(L"pageIndex")->Set(14.0f); });
            menu->AddSubmenu(L"跳转", nested);
        }
        menu->ItemSelected.connect([note](int id) {
            if (id != 0) note(L"ItemSelected id=" + std::to_wstring(id));
        });
        return menu;
    }

    void ConfigureContextMenus() {
        if (!runtime_) return;
        window_.SetContextMenu(BuildContextMenu(6));
        const std::pair<const wchar_t*, int> buttons[] = {
            { L"p26_b20", 0 }, { L"p26_b30", 1 }, { L"p26_b50", 2 }, { L"p26_bIconTop", 3 },
            { L"p26_bContentFit", 0 }, { L"p26_bSubmenu", 5 }, { L"p26_b4", 0 }, { L"p26_bMixed", 1 },
            { L"p26_bEmpty", 2 }, { L"p26_bExtreme", 4 }, { L"p26_bDivider", 1 }, { L"p26_bAll", 5 },
            { L"p26_stressBtn", 4 }
        };
        for (const auto& [id, variant] : buttons) {
            if (auto button = runtime_->Native<Button>(id)) button->SetContextMenu(BuildContextMenu(variant));
        }
        if (auto dynamic = runtime_->Native<Card>(L"p26_dynamicCard")) {
            dynamic->SetContextMenuFactory([this]() { return BuildContextMenu(6); });
        }
        if (auto dynamicLabel = runtime_->Native<Label>(L"p26_dynamicLabel")) {
            dynamicLabel->SetContextMenuFactory([this]() { return BuildContextMenu(6); });
        }
    }

    std::wstring FormatFloat(float value, int decimals) const {
        wchar_t buffer[64]{};
        swprintf_s(buffer, L"%.*f", decimals, value);
        return buffer;
    }

    void OnReloaded() {
        chartSteps_.fill(0);
        lastGridColumn_ = 0;
        const bool dark = runtime_->Model().Flag(L"darkMode")->Get();
        if (highContrastTheme_) {
            ThemeManager::SetAppTheme(Theme::HighContrast());
            window_.SetTheme(Theme::HighContrast());
        } else {
            if (dark) ThemeManager::SetDarkAppTheme();
            else ThemeManager::SetLightAppTheme();
            window_.SetTheme(dark ? Theme::Dark() : Theme::Light());
        }
        window_.RequestThemeReapply();
        ApplyBackdropChoice(backdropChoice_);

        // Reused native controls keep their runtime-mutated properties. Preserve
        // the host mirrors instead of resetting them to values the control no
        // longer has (which used to swallow the next toggle click).
        if (!runtime_->Model().Text(L"navQuery")->Get().empty()) ApplyNavFilter();
        tableMapFailMode_->store(false);
        listAsyncFailMode_->store(true);
        tableClipMode_ = 0;
        treeLazyFailMode_->store(true);
        treeLabelFailMode_->store(true);
        treeStressTick_ = 0;
        if (treeStressTimer_) treeStressTimer_->Stop();
        teachingTip_.reset();
        ConfigureApplicationMenus();
        ConfigureContextMenus();
        ConfigureExtendedRuntime();
        if (IsNativePage()) EnsureNativeViews();
        RefreshStatus();
        SetStatus(L"热重载成功 · 修订 " + std::to_wstring(runtime_->Revision()));
    }

    void ApplyNavFilter() {
        auto list = runtime_->Native<ListView>(L"navList");
        if (!list) return;
        const std::wstring needle = Lower(runtime_->Model().Text(L"navQuery")->Get());
        if (needle.empty()) {
            list->ClearFilter();
            runtime_->Model().Text(L"navCount")->Set(L"浏览全部  ·  30");
            return;
        }
        std::array<bool, kNavRowToPage.size()> allowed{};
        std::array<std::wstring, kPages.size()> names{};
        for (std::size_t i = 0; i < kPages.size(); ++i) names[i] = Lower(std::wstring(kPages[i].name) + L" " + kPages[i].keywords + L" " + kPages[i].description);
        int matches = 0;
        for (std::size_t row = 0; row < kNavRowToPage.size(); ++row) {
            const int page = kNavRowToPage[row];
            if (page >= 0 && names[static_cast<std::size_t>(page)].find(needle) != std::wstring::npos) {
                allowed[row] = true;
                ++matches;
            }
        }
        list->SetFilter([allowed](int source) {
            return source >= 0 && source < static_cast<int>(allowed.size()) &&
                allowed[static_cast<std::size_t>(source)];
        });
        runtime_->Model().Text(L"navCount")->Set(matches ? std::to_wstring(matches) + L" 个匹配页面" : L"没有匹配，换个关键词");
    }

    void SetThemeMode(bool dark, const wchar_t* message) {
        auto& model = runtime_->Model();
        const bool previous = model.Flag(L"darkMode")->Get();
        highContrastTheme_ = false;
        if (dark) ThemeManager::SetDarkAppTheme();
        else ThemeManager::SetLightAppTheme();
        window_.SetTheme(dark ? Theme::Dark() : Theme::Light());
        window_.RequestThemeReapply();
        if (previous != dark) model.Flag(L"darkMode")->Set(dark);
        model.Text(L"themeLabel")->Set(dark ? L"深色" : L"浅色");
        SetStatus(message ? message : (dark ? L"ThemeManager → 深色主题" : L"ThemeManager → 浅色主题"));
        RefreshStatus();
    }

    enum class BackdropChoice { None, Mica, Acrylic };
    inline static constexpr DWORD tintChoices_[] = {
        0x00000000u, 0xFFFFFFFFu, 0x80FFFFFFu, 0x80FF0000u, 0xFF202020u
    };

    void ApplyBackdropChoice(BackdropChoice choice) {
        // Menu actions and environment presets share the same two controls.
        // Synchronization must not re-enter the material change handlers.
        if (auto combo = runtime_->Native<ComboBox>(L"p10_materialChoice"))
            combo->SetSelectedIndexInternal(choice == BackdropChoice::None ? 0 : choice == BackdropChoice::Acrylic ? 1 : 2, false, false);
        if (auto combo = runtime_->Native<ComboBox>(L"p10_overlayChoice")) {
            int index = 0;
            if (!backdropTintFollow_) {
                index = -1;
                for (int i = 0; i < 5; ++i)
                    if (tintChoices_[i] == backdropTint_) index = i + 1;
            }
            combo->SetSelectedIndexInternal(index, false, false);
        }
        // Seed the material's theme-following alpha before releasing its RGB
        // to the theme. Explicit tint samples still use their exact ARGB.
        if (backdropTintFollow_ && choice != BackdropChoice::None) {
            const auto mode = choice == BackdropChoice::Acrylic ? Backdrop::Acrylic : Backdrop::Mica;
            window_.SetBackdrop(mode, 0xDFFFFFFFu);
        }
        if (choice == BackdropChoice::Acrylic) {
            if (backdropTintFollow_) window_.SetBackdrop(Backdrop::Acrylic);
            else window_.SetBackdrop(Backdrop::Acrylic, backdropTint_);
        } else if (choice == BackdropChoice::Mica) {
            if (backdropTintFollow_) window_.SetBackdrop(Backdrop::Mica);
            else window_.SetBackdrop(Backdrop::Mica, backdropTint_);
        } else {
            if (backdropTintFollow_) {
                window_.SetBackdrop(Backdrop::None, 0xFFFFFFFFu);
                window_.SetBackdrop(Backdrop::None);
            }
            else window_.SetBackdrop(Backdrop::None, backdropTint_);
        }
        runtime_->Model().Text(L"backdropLabel")->Set(
            choice == BackdropChoice::Acrylic ? L"亚克力 (Acrylic)" :
            choice == BackdropChoice::Mica ? L"云母 (Mica)" : L"无 (None)");
        RefreshStatus();
    }

    void SetBackdropChoice(BackdropChoice choice, const wchar_t* message) {
        backdropChoice_ = choice;
        ApplyBackdropChoice(choice);
        SetStatus(message);
        window_.RequestThemeReapply();
    }

    void RefreshBarChart() {
        auto chart = runtime_->Native<BarChart>(L"barChart");
        if (!chart) return;
        ++chartSeed_;
        const double spread[] = { 0.0, 8.0, -4.0, 12.0, 4.0, -6.0 };
        const double baseA[] = { 42, 58, 64, 71, 78, 84 };
        const double baseB[] = { 28, 36, 45, 49, 57, 63 };
        chart->ClearData();
        for (const wchar_t* category : { L"1月", L"2月", L"3月", L"4月", L"5月", L"6月" }) chart->AddCategory(category);
        std::vector<double> a(6), b(6);
        for (int i = 0; i < 6; ++i) {
            const double delta = spread[(i + chartSeed_) % 6];
            a[static_cast<std::size_t>(i)] = std::clamp(baseA[i] + delta, 10.0, 100.0);
            b[static_cast<std::size_t>(i)] = std::clamp(baseB[i] + (delta * 0.6), 8.0, 100.0);
        }
        chart->AddSeries(L"桌面端", a);
        chart->AddSeries(L"移动端", b);
        chart->SetValueAxisAutoRange();
        const std::wstring info = L"已刷新 · 6 个月 · 2 系列 · 种子 " + std::to_wstring(chartSeed_);
        runtime_->Model().Text(L"barInfo")->Set(info);
        SetStatus(L"BarChart 系列数据已由 Action 更新");
    }

    void RefreshLineChart() {
        auto chart = runtime_->Native<LineChart>(L"lineChart");
        if (!chart) return;
        ++chartSeed_;
        const wchar_t* months[] = { L"1月", L"2月", L"3月", L"4月", L"5月", L"6月", L"7月", L"8月", L"9月", L"10月", L"11月", L"12月" };
        const double baseA[] = { 48, 52, 55, 61, 66, 62, 69, 74, 71, 78, 82, 86 };
        const double baseB[] = { 38, 41, 44, 47, 50, 53, 56, 59, 60, 63, 65, 68 };
        chart->ClearData();
        for (const wchar_t* month : months) chart->AddCategory(month);
        std::vector<double> a(12), b(12);
        for (int i = 0; i < 12; ++i) {
            const double wave = std::sin(static_cast<double>(i + chartSeed_) * 0.72) * 5.0;
            a[static_cast<std::size_t>(i)] = std::clamp(baseA[i] + wave, 5.0, 100.0);
            b[static_cast<std::size_t>(i)] = std::clamp(baseB[i] - wave * 0.5, 5.0, 100.0);
        }
        chart->AddSeries(L"活跃会话", a);
        chart->AddSeries(L"响应达标", b);
        chart->SetValueAxisRange(0.0, 100.0);
        runtime_->Model().Text(L"lineInfo")->Set(L"已刷新 · 12 个采样点 · 2 系列 · 种子 " + std::to_wstring(chartSeed_));
        SetStatus(L"LineChart 系列数据已由 Action 更新");
    }

    void RefreshPieChart() {
        auto chart = runtime_->Native<PieChart>(L"pieChart");
        if (!chart) return;
        ++chartSeed_;
        const wchar_t* labels[] = { L"核心布局", L"输入控件", L"数据视图", L"图表与扩展" };
        const double base[] = { 34, 26, 22, 18 };
        chart->Clear();
        for (int i = 0; i < 4; ++i) {
            const double delta = static_cast<double>(((i + chartSeed_) % 5) - 2);
            chart->AddSlice(labels[i], (std::max)(4.0, base[i] + delta));
        }
        runtime_->Model().Text(L"pieInfo")->Set(L"已刷新 · 4 个分类 · 种子 " + std::to_wstring(chartSeed_));
        SetStatus(L"PieChart 分类占比已由 Action 更新");
    }

    void FitGallerySamples(int page) {
        if (page != 14 && page != 15 && page != 23 && page != 29) return;
        if (page == 29) {
            auto grid = runtime_->Native<DataGrid>(L"p29_dataGrid");
            if (!grid || grid->GetColumnCount() != 4) return;
            const float width = std::floor((grid->GetArrangedRect().width - 4.0f) / 4.0f);
            if (width < 100 || width == lastGridColumn_) return;
            lastGridColumn_ = width;
            for (int col = 0; col < 4; ++col) grid->SetColumnWidth(col, width);
            return;
        }
        auto chart = runtime_->Native<ChartBase>(page == 14 ? L"barChart" :
            page == 15 ? L"lineChart" : L"p23_line");
        if (!chart || !chart->CategoryCount()) return;
        const float step = (chart->GetArrangedRect().width - 72.0f) / chart->CategoryCount();
        if (step < 24 || chartSteps_[page] == step) return;
        chartSteps_[page] = step;
        chart->SetCategoryWidth(step);
        chart->SetFitPlotSize(true);
    }

    void RefreshStatus() {
        if (!runtime_) return;
        const auto& status = runtime_->Status();
        std::wstring runtimeText = L"Runtime r" + std::to_wstring(status.revision) + L" · " + std::to_wstring(status.nodes) + L" 节点";
        if (status.watching) runtimeText += L" · 热重载 ON";
        else if (!entryPath_.is_absolute()) runtimeText += L" · 内嵌资源";
        if (status.degraded) runtimeText += L" · 降级 " + std::to_wstring(status.diagnostics.size());
        if (!status.lastError.empty()) {
            std::wstring error = status.lastError;
            if (error.size() > 56) error = error.substr(0, 56) + L"…";
            runtimeText += L" · 错误: " + error;
        }
        runtime_->Model().Text(L"statusRuntime")->Set(runtimeText);
        SYSTEMTIME now{};
        GetLocalTime(&now);
        wchar_t clock[32]{};
        swprintf_s(clock, L"%02u:%02u:%02u", now.wHour, now.wMinute, now.wSecond);
        runtime_->Model().Text(L"statusClock")->Set(clock);
        const int pageIndex = std::clamp(static_cast<int>(std::lround(runtime_->Model().Number(L"pageIndex")->Get())), 0, 29);
        FitGallerySamples(pageIndex);
        const bool dark = runtime_->Model().Flag(L"darkMode")->Get();
        const wchar_t* backdrop = backdropChoice_ == BackdropChoice::Acrylic ? L"亚克力" :
            backdropChoice_ == BackdropChoice::Mica ? L"云母" : L"无";
        const int dpi = (std::max)(96, static_cast<int>(std::lround(window_.GetDpiScale())));
        const int scale = static_cast<int>(std::lround(dpi * 100.0f / 96.0f));
        const int physicalW = static_cast<int>(std::lround(window_.GetClientWidthDip() * dpi / 96.0f));
        const int physicalH = static_cast<int>(std::lround(window_.GetClientHeightDip() * dpi / 96.0f));
        std::array<std::wstring, 6> panels = {
            std::wstring(L"页面: ") + kPages[static_cast<std::size_t>(pageIndex)].name,
            std::wstring(L"主题: ") + (dark ? L"深色" : L"浅色"),
            std::wstring(L"背景: ") + backdrop,
            L"DPI " + std::to_wstring(dpi) + L" (" + std::to_wstring(scale) + L"%) · " +
                std::to_wstring(physicalW) + L"×" + std::to_wstring(physicalH),
            GetActiveRenderDriver() == RenderDriver::WARP ? L"WARP  ·  D2D" : L"GPU  ·  D2D",
            status.lastError.empty() ? (status.watching ? L"活动 · 热重载 ON" : L"活动") : L"热重载错误（保留上一有效版本）"
        };
        if (auto bar = runtime_->Native<StatusBar>(L"demoStatusBar")) {
            for (int i = 0; i < static_cast<int>(panels.size()) && i < bar->PanelCount(); ++i) {
                bar->SetPanelText(i, panels[static_cast<std::size_t>(i)]);
            }
        }
    }

    // Exercise the same second host setup as a keyed reload while the table
    // page is hidden. Inspect ownership before any resource traversal.
    bool ValidateRetainedCells() {
        auto table = runtime_->Native<TableView>(L"p05_controlCells");
        if (!table) return false;
        ConfigureEmbeddedCells();
        table->Arrange(Rect(0, 0, 520, 214));
        table->RefreshChildren();
        auto first = table->GetCellContent(0, 0);
        if (!first) return false;
        ConfigureEmbeddedCells();
        const bool retained = table->GetCellContent(0, 0) == first;
        table->RefreshChildren();
        return retained;
    }

    bool ValidateGalleryData() {
        auto tree = runtime_->Native<TreeView>(L"treeAdvanced");
        auto basic = runtime_->Native<TreeView>(L"treeBasic");
        auto search = runtime_->Native<SearchBox>(L"p24_shellSearch");
        auto table = runtime_->Native<TableView>(L"p24_shellTable");
        if (!tree || tree->GetColumnCount() != 3 || !tree->GetRootAt(0) ||
            tree->GetNodeText(tree->GetRootAt(0), 2) != L"文件夹" ||
            !basic || basic->GetColumnCount() != 2 || !search || !table) return false;
        search->SetQuery(L"离线");
        search->Submit();
        const bool found = table->VisibleCount() == 1 && table->SourceOfVisible(0) == 2;
        search->Clear();
        return found && table->VisibleCount() == 4;
    }

    bool ValidateDeviceActions() {
        auto grid = runtime_->Native<DataGrid>(L"p29_dataGrid");
        auto filter = runtime_->Native<SegmentedControl>(L"p29_segment");
        auto pages = runtime_->Native<Pagination>(L"p29_pagination");
        if (!grid || !filter || !pages) return false;
        ShowDevicePage();
        filter->Select(2);
        pages->GoTo(2);
        const bool filtered = grid->GetItemText(2, 0) == L"EDGE-112";
        filter->Select(0);
        return filtered && pages->CurrentPage() == 1 && grid->GetItemText(0, 0) == L"EDGE-101";
    }

    bool WriteValidationReport(const fs::path& path, bool loaded) {
        const auto* pages = runtime_->Native<PageHost>(L"pageHost").get();
        const auto* nav = runtime_->Native<ListView>(L"navList").get();
        const int pageCount = runtime_->Native<PageHost>(L"pageHost") ? runtime_->Native<PageHost>(L"pageHost")->GetPageCount() : -1;
        const int navCount = runtime_->Native<ListView>(L"navList") ? runtime_->Native<ListView>(L"navList")->GetItemCount() : -1;
        const int currentPage = runtime_->Native<PageHost>(L"pageHost") ? runtime_->Native<PageHost>(L"pageHost")->GetCurrentIndex() : -1;
        const int navSelected = runtime_->Native<ListView>(L"navList") ? runtime_->Native<ListView>(L"navList")->GetSelectedIndex() : -1;
        int menuItems = 0;
        if (auto menuBar = runtime_->Native<MenuBar>(L"appMenuBar")) {
            for (int i = 0; i < menuBar->MenuCount(); ++i) {
                if (auto menu = menuBar->GetMenu(i)) menuItems += static_cast<int>(menu->items.size());
            }
        }
        (void)pages; (void)nav;
        const auto& status = runtime_->Status();
        const bool retainedCells = loaded && ValidateRetainedCells();
        const bool deviceActions = loaded && ValidateDeviceActions();
        const bool galleryData = loaded && ValidateGalleryData();
        const bool ok = retainedCells && deviceActions && galleryData && pageCount == static_cast<int>(kPages.size()) &&
            navCount == static_cast<int>(kNavRowToPage.size()) && currentPage == 0 && navSelected == 1 && menuItems >= 30 &&
            !status.degraded && status.lastError.empty();
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (out) {
            out << "entry=" << WideToUtf8(entryPath_.wstring()) << "\n";
            out << "loaded=" << (loaded ? 1 : 0) << "\n";
            out << "ok=" << (ok ? 1 : 0) << "\n";
            out << "retainedCells=" << retainedCells << "\n";
            out << "galleryData=" << galleryData << "\n";
            out << "deviceActions=" << deviceActions << "\n";
            out << "revision=" << status.revision << "\n";
            out << "nodes=" << status.nodes << "\n";
            out << "pages=" << pageCount << "\n";
            out << "navItems=" << navCount << "\n";
            out << "currentPage=" << currentPage << "\n";
            out << "navSelected=" << navSelected << "\n";
            out << "menuItems=" << menuItems << "\n";
            out << "watching=" << (status.watching ? 1 : 0) << "\n";
            out << "degraded=" << (status.degraded ? 1 : 0) << "\n";
            out << "diagnostics=" << status.diagnostics.size() << "\n";
            out << "error=" << WideToUtf8(status.lastError) << "\n";
            for (const auto& diagnostic : status.diagnostics) {
                out << "diagnostic=" << WideToUtf8(diagnostic.code) << ":" << WideToUtf8(diagnostic.path) << ":" << WideToUtf8(diagnostic.message) << "\n";
            }
        }
        return ok;
    }

    void WriteErrorReport(const fs::path& path, const std::wstring& message) {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (out) out << "entry=" << WideToUtf8(entryPath_.wstring()) << "\nerror=" << WideToUtf8(message) << "\n";
    }

    Window window_;
    std::unique_ptr<zd::Runtime> runtime_;
    fs::path entryPath_;
    std::shared_ptr<Timer> statusTimer_;
    Connection statusTick_;
    Connection reloadedTick_;
    Connection themeTick_;
    std::vector<std::function<void()>> modelReleases_;
    BackdropChoice backdropChoice_ = BackdropChoice::Acrylic;
    bool barHorizontal_ = false;
    int barStyleStep_ = 0;
    bool lineSmooth_ = true;
    bool lineArea_ = true;
    bool pieDonut_ = false;
    bool barShowValues_ = false;
    bool barShowGrid_ = true;
    bool lineDashed_ = false;
    bool lineMarkers_ = true;
    bool lineValues_ = false;
    bool lineShadow_ = false;
    int pieLabelMode_ = 0;
    bool pieClockwise_ = true;
    bool pieGap_ = false;
    float imageZoom_ = 1.0f;
    int chartSeed_ = 0;
    int listAddCount_ = 0;
    bool animationsPaused_ = false;
    bool debugEnabled_ = false;
    int basicsLongClicks_ = 0;
    int colorButtonStep_ = -1;
    int richButtonClicks_ = 0;
    int nestedButtonClicks_ = 0;
    std::array<int, 4> denseButtonClicks_{};
    int tableClipMode_ = 0;
    int tableCellClicks_ = 0;
    int treeStressTick_ = 0;
    int envComboIndex_ = 1;
    int damagePulseState_ = 0;
    int infoBarStep_ = 0;
    int extendedHitCount_ = 0;
    int dynamicWindowCount_ = 0;
    int ownedWindowCount_ = 0;
    int ownedMinimizePolicy_ = 1;
    int trayBalloonStep_ = 0;
    bool listSortAscending_ = true;
    bool tableSortAscending_ = true;
    bool highContrastTheme_ = false;
    std::array<float, kPages.size()> chartSteps_{};
    float lastGridColumn_ = 0;
    int lastPageIndex_ = 0;
    bool syncingTreeMode_ = false;
    bool treeWidePadding_ = false;
    bool listWidePadding_ = false;
    bool tableCellWidePadding_ = false;
    std::shared_ptr<std::atomic<bool>> listAsyncFailMode_ = std::make_shared<std::atomic<bool>>(true);
    bool backdropTintFollow_ = true;
    DWORD backdropTint_ = 0x80FFFFFFu;
    std::wstring styleProviderName_ = L"展厅";
    std::shared_ptr<std::atomic<bool>> tableMapFailMode_ = std::make_shared<std::atomic<bool>>(false);
    std::shared_ptr<std::atomic<bool>> treeLazyFailMode_ = std::make_shared<std::atomic<bool>>(true);
    std::shared_ptr<std::atomic<bool>> treeLabelFailMode_ = std::make_shared<std::atomic<bool>>(true);
    std::shared_ptr<Timer> treeStressTimer_;
    std::weak_ptr<TreeView> treeAdvancedHooksOwner_;
    std::weak_ptr<TreeView> treeBasicHooksOwner_;
    std::weak_ptr<SplitView> splitHooksOwner_;
    std::weak_ptr<TabView> tabHooksOwner_;
    // RibbonBar buttons keep weak command references.
    std::vector<std::shared_ptr<Command>> ribbonCommands_;
    std::unordered_map<const UIElement*, std::weak_ptr<UIElement>> hookedControls_;
    std::shared_ptr<UIElement> customTitleBar_;
    std::shared_ptr<StyleProvider> vendorProvider_;
    std::shared_ptr<StyleProvider> galleryProvider_;
    std::shared_ptr<StyleProvider> compactProvider_;
    std::unique_ptr<TrayIcon> tray_;
    std::vector<std::shared_ptr<Window>> extraWindows_;
    std::vector<std::shared_ptr<HwndView>> nativeViews_;
    std::shared_ptr<HwndView> outProcView_;
    HANDLE outProcProcess_ = nullptr;
    std::wstring lastDroppedImage_;
    std::shared_ptr<Window> popup_;
    std::vector<Connection> popupConnections_;
    std::shared_ptr<Flyout> teachingTip_;
    std::shared_ptr<ZufyUIDemo::WebView2Host> webHost_;
    std::shared_ptr<WebView> webView_;
    std::shared_ptr<UIElement> webBody_;
    std::shared_ptr<TextBox> webUrlInput_;
    std::shared_ptr<Label> webViewStatus_;
    bool webClosedHooked_ = false;
};

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::wstring> args;
    if (argv) {
        for (int i = 1; i < argc; ++i) args.emplace_back(argv[i]);
        LocalFree(argv);
    }
    if (auto out = std::find(args.begin(), args.end(), L"--outproc"); out != args.end()) {
        DWORD parentPid = 0;
        HWND parentWindow = nullptr;
        if (out + 1 != args.end()) parentPid = static_cast<DWORD>(std::wcstoul((out + 1)->c_str(), nullptr, 10));
        if (out + 2 != args.end()) parentWindow = reinterpret_cast<HWND>(static_cast<std::uintptr_t>(std::wcstoull((out + 2)->c_str(), nullptr, 10)));
        return RunOutProcProducer(parentPid, parentWindow);
    }
    DeclarativeDemoApp app;
    return app.Run(instance, args);
}
