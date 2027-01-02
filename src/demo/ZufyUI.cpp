// main.cpp - ZufyUI 综合自动化布局测试（使用 Connect 自动管理连接）
#include "pch.h"
#include "resource.h"
#include "WebView2Demo.h"
#include "ZDataViewer.h"
#include "ZufyUIWindowTool.h"
#include "ZufyUICharts.h"
#include "ZufyUIDsl.h"
#include "ZufyUIInput.h"
#include "ZufyUIProfessional.h"
#include "ZufyUIDraw.h"
#include "ZufyUIVector.h"
#include <cwctype>
#include <dbghelp.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <psapi.h>
#include <tlhelp32.h>
#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "psapi.lib")

using namespace ZufyUI;

namespace {
    LONG WINAPI WriteExecutableLocalDump(EXCEPTION_POINTERS* exceptionInfo) {
        static LONG entered = 0;
        if (InterlockedExchange(&entered, 1) != 0) return EXCEPTION_CONTINUE_SEARCH;
        wchar_t exePath[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        if (!length || length >= MAX_PATH) return EXCEPTION_CONTINUE_SEARCH;
        std::wstring folder(exePath, length);
        const size_t slash = folder.find_last_of(L"\\/");
        if (slash == std::wstring::npos) return EXCEPTION_CONTINUE_SEARCH;
        folder.resize(slash + 1);
        folder += L"SystemDump";
        if (!CreateDirectoryW(folder.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
            return EXCEPTION_CONTINUE_SEARCH;
        SYSTEMTIME now{};
        GetLocalTime(&now);
        wchar_t name[96]{};
        swprintf_s(name, L"\\ZufyUIImperativeDemo.exe.%lu.%04u%02u%02u-%02u%02u%02u.dmp",
            GetCurrentProcessId(), now.wYear, now.wMonth, now.wDay,
            now.wHour, now.wMinute, now.wSecond);
        const std::wstring dumpPath = folder + name;
        HANDLE file = CreateFileW(dumpPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return EXCEPTION_CONTINUE_SEARCH;
        MINIDUMP_EXCEPTION_INFORMATION info{ GetCurrentThreadId(), exceptionInfo, FALSE };
        const BOOL written = MiniDumpWriteDump(
            GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal, &info, nullptr, nullptr);
        CloseHandle(file);
        if (!written) DeleteFileW(dumpPath.c_str());
        return EXCEPTION_CONTINUE_SEARCH;
    }

    inline bool ContainsNoCase(std::wstring_view text, std::wstring_view query) {
        if (query.empty()) return true;
        if (query.size() > text.size()) return false;
        for (size_t start = 0; start + query.size() <= text.size(); ++start) {
            bool match = true;
            for (size_t i = 0; i < query.size(); ++i) {
                if (std::towlower(text[start + i]) != std::towlower(query[i])) {
                    match = false;
                    break;
                }
            }
            if (match) return true;
        }
        return false;
    }

    // 状态栏刷新：把"当前页 / 主题 / 背景 / DPI·客户区 / 窗口状态"写进 5 个面板。
    //   做成结构体而不是 lambda：主题钩子是全局的，捕获裸指针/状态对象更直观，也避免 lambda 相互捕获。
    inline const wchar_t* kPageNames[] = {
        L"首页", L"基础控件", L"输入与滚动", L"嵌套与联动", L"列表视图", L"表格视图",
        L"树形视图", L"树形增强", L"图像", L"多窗口", L"窗口属性", L"页签与单选", L"进度与分割",
        L"多行文本", L"条形图", L"折线图", L"饼图", L"拖放", L"设置卡片", L"主题", L"DSL", L"环境组合", L"原生HWND", L"抽屉",
        L"布局实验室", L"弹窗与浮层", L"右键菜单行", L"日期时间选择", L"扩展控件验收", L"全控件总览"
    };
    inline constexpr int kPageCount = (int)(sizeof(kPageNames) / sizeof(kPageNames[0]));
    inline const wchar_t* kPageDescriptions[] = {
        L"组件展厅与快速上手。",
        L"按钮层级、选择、开关、滑块和进度的真实交互。",
        L"文本、数字、密码、输入过滤与滚动容器。",
        L"PageHost 嵌套、信号联动与组合布局。",
        L"ListView 的勾选、多选、虚拟化和异步富项。",
        L"TableView 的行列选择、排序、列控制和数据反馈。",
        L"TreeView 的层级导航、过滤与节点状态。",
        L"三态勾选、多选、图标与树形操作。",
        L"图片加载、变换、裁剪与图标系统。",
        L"独立窗口、托管窗口、托盘与任务栏行为。",
        L"亚克力、云母、标题栏与窗口状态。",
        L"TabView 与 RadioGroup 的组合和状态。",
        L"ProgressRing、SplitView 与折叠交互。",
        L"TextEdit 的行号、换行、选择和编辑。",
        L"条形图的分组、堆叠、参考线与交互。",
        L"折线图的多系列、平滑、面积与 Tooltip。",
        L"饼图的环形、标签、缩放和平移。",
        L"文件与文本拖放、拖出和命中反馈。",
        L"SettingsList 的设置行与操作组织。",
        L"Fluent、厂商渐变、Gallery Provider 与主题状态。",
        L"DSL 链式构造、网格、图表与信号。",
        L"主题 × 背景、DPI、尺寸与边界压力测试。",
        L"HwndView 的进程内/外原生窗口托管与真实 WebView2。",
        L"Drawer 的打开、关闭、遮罩与内容交互。",
        L"对齐、Grid、表单数据、应用壳与复杂组合五类真实布局。",
        L"Window、Flyout、owner 跟随、首帧和关闭策略。",
        L"横向菜单行、图标、快捷键与子菜单。",
        L"日期与时间选择的限位、精度和输入交互。",
        L"集中验收通知、专业控件与停靠。",
        L"一页浏览全部控件、容器与窗口组件。",
    };
    static_assert(sizeof(kPageDescriptions) / sizeof(kPageDescriptions[0]) == kPageCount,
        "Every page needs a short description");
    inline const wchar_t* kPageJourneys[] = {
        L"快速开始 → 交互体验 → 分类入口",
        L"基础按钮 → 富文本与菜单 → 选择与反馈",
        L"文本输入 → 输入行为 → 系统对话框 → 调试",
        L"子页导航 → 嵌套内容 → 控件联动",
        L"列表核心 → 尺寸策略 → 异步失败",
        L"表格核心 → 异步映射 → 任意单元格",
        L"树结构 → 任意节点 → 异步加载",
        L"树内容 → 批量操作 → 状态反馈",
        L"图像变换 → 图标系统 → 组合用法",
        L"窗口生命周期 → 系统集成 → 任务栏与托盘",
        L"背景材质 → 窗口外框 → 渲染转场 → 材质参数",
        L"页签 → 纵向单选 → 横向单选",
        L"进度环 → 分割视图 → 折叠控制",
        L"代码编辑 → 富文本 → 压力测试 → 专业扩展",
        L"图表预览 → 堆叠方式 → 显示控制",
        L"图表预览 → 曲线样式 → 信息层次",
        L"图表预览 → 标签方向 → 缩放平移",
        L"拖入目标 → 结果反馈 → 拖出源",
        L"推荐设置 → 系统分类 → 任意内容",
        L"主题切换 → Provider → 扩展控件 → 阴影与色卡",
        L"链式构造 → 批量项 → 容器与图表",
        L"主题背景 → DPI → 窗口组合 → 嵌套巡检 → 边界",
        L"WebView2 → 同进程 HWND → 进程外 → 可见性",
        L"抽屉参数 → 主内容 → 筛选面板",
        L"对齐 → Grid → 表单数据 → 应用壳 → 复杂组合",
        L"弹窗参数 → 运行日志 → 应用内浮层",
        L"布局矩阵 → 压力菜单 → 动态右键",
        L"日期精度 → 时间精度 → 上下限",
        L"输入反馈 → 数据与专业 → 工作区宿主",
        L"输入与选择 → 容器与数据 → 图表与窗口",
    };
    static_assert(sizeof(kPageJourneys) / sizeof(kPageJourneys[0]) == kPageCount,
        "Every page needs a layer journey");

    inline Color WithAlpha(Color color, float alpha) {
        color.a = alpha;
        return color;
    }

    enum class ShowcaseMode { Gallery, Vendor };

    struct ShowcasePalette {
        Color text;
        Color textSecondary;
        Color textDisabled;
        Color onAccent;
        Color surface;
        Color surfaceRaised;
        Color surfaceAlt;
        Color control;
        Color controlHover;
        Color controlPressed;
        Color controlDisabled;
        Color accent;
        Color accentHover;
        Color accentPressed;
        Color selection;
        Color border;
        Color divider;
        Color gradientA;
        Color gradientB;

        static ShowcasePalette Get(ShowcaseMode mode, bool dark) {
            ShowcasePalette p{};
            if (mode == ShowcaseMode::Gallery && !dark) {
                p.text = Color::FromArgb(255, 24, 35, 45);
                p.textSecondary = Color::FromArgb(255, 70, 82, 94);
                p.textDisabled = Color::FromArgb(255, 128, 143, 156);
                p.onAccent = Color::FromArgb(255, 255, 255, 255);
                p.surface = Color::FromArgb(132, 255, 255, 255);
                p.surfaceRaised = Color::FromArgb(142, 255, 255, 255);
                p.surfaceAlt = Color::FromArgb(136, 232, 238, 243);
                p.control = Color::FromArgb(156, 229, 236, 242);
                p.controlHover = Color::FromArgb(188, 211, 225, 236);
                p.controlPressed = Color::FromArgb(226, 184, 206, 223);
                p.controlDisabled = Color::FromArgb(164, 229, 236, 242);
                p.accent = Color::FromArgb(255, 0, 85, 104);
                p.accentHover = Color::FromArgb(255, 0, 103, 121);
                p.accentPressed = Color::FromArgb(255, 0, 62, 80);
                p.selection = Color::FromArgb(235, 197, 226, 235);
                p.border = Color::FromArgb(112, 111, 133, 149);
                p.divider = Color::FromArgb(180, 209, 220, 228);
                p.gradientA = p.accent;
                p.gradientB = p.accentHover;
            }
            else if (mode == ShowcaseMode::Gallery) {
                p.text = Color::FromArgb(255, 243, 245, 247);
                p.textSecondary = Color::FromArgb(255, 197, 206, 215);
                p.textDisabled = Color::FromArgb(255, 126, 143, 156);
                p.onAccent = Color::FromArgb(255, 8, 37, 47);
                p.surface = Color::FromArgb(130, 37, 49, 60);
                p.surfaceRaised = Color::FromArgb(142, 38, 51, 63);
                p.surfaceAlt = Color::FromArgb(136, 55, 70, 83);
                p.control = Color::FromArgb(156, 56, 72, 86);
                p.controlHover = Color::FromArgb(188, 72, 94, 112);
                p.controlPressed = Color::FromArgb(228, 50, 68, 82);
                p.controlDisabled = Color::FromArgb(150, 55, 70, 83);
                p.accent = Color::FromArgb(255, 121, 213, 238);
                p.accentHover = Color::FromArgb(255, 158, 231, 248);
                p.accentPressed = Color::FromArgb(255, 83, 184, 210);
                p.selection = Color::FromArgb(228, 60, 99, 115);
                p.border = Color::FromArgb(105, 107, 131, 149);
                p.divider = Color::FromArgb(170, 71, 87, 100);
                p.gradientA = p.accent;
                p.gradientB = p.accentHover;
            }
            else if (!dark) {
                p.text = Color::FromArgb(255, 27, 35, 84);
                p.textSecondary = Color::FromArgb(255, 71, 85, 105);
                p.textDisabled = Color::FromArgb(255, 128, 143, 166);
                p.onAccent = Color::FromArgb(255, 255, 255, 255);
                p.surface = Color::FromArgb(136, 255, 255, 255);
                p.surfaceRaised = Color::FromArgb(148, 255, 255, 255);
                p.surfaceAlt = Color::FromArgb(142, 238, 244, 255);
                p.control = Color::FromArgb(160, 228, 237, 252);
                p.controlHover = Color::FromArgb(190, 218, 231, 250);
                p.controlPressed = Color::FromArgb(225, 196, 215, 247);
                p.controlDisabled = Color::FromArgb(150, 228, 237, 252);
                p.accent = Color::FromArgb(255, 79, 70, 229);
                p.accentHover = Color::FromArgb(255, 99, 92, 238);
                p.accentPressed = Color::FromArgb(255, 63, 55, 201);
                p.selection = Color::FromArgb(226, 224, 231, 255);
                p.border = Color::FromArgb(132, 118, 105, 240);
                p.divider = Color::FromArgb(176, 214, 222, 239);
                p.gradientA = Color::FromArgb(255, 79, 70, 229);
                p.gradientB = Color::FromArgb(255, 14, 165, 233);
            }
            else {
                p.text = Color::FromArgb(255, 238, 242, 255);
                p.textSecondary = Color::FromArgb(255, 190, 203, 225);
                p.textDisabled = Color::FromArgb(255, 118, 133, 158);
                p.onAccent = Color::FromArgb(255, 255, 255, 255);
                p.surface = Color::FromArgb(136, 28, 37, 58);
                p.surfaceRaised = Color::FromArgb(148, 32, 43, 66);
                p.surfaceAlt = Color::FromArgb(144, 45, 59, 84);
                p.control = Color::FromArgb(162, 52, 68, 96);
                p.controlHover = Color::FromArgb(192, 68, 88, 122);
                p.controlPressed = Color::FromArgb(225, 46, 61, 88);
                p.controlDisabled = Color::FromArgb(148, 52, 68, 96);
                p.accent = Color::FromArgb(255, 129, 140, 248);
                p.accentHover = Color::FromArgb(255, 160, 169, 255);
                p.accentPressed = Color::FromArgb(255, 102, 113, 226);
                p.selection = Color::FromArgb(226, 58, 72, 113);
                p.border = Color::FromArgb(110, 128, 144, 255);
                p.divider = Color::FromArgb(170, 68, 83, 113);
                p.gradientA = Color::FromArgb(255, 129, 140, 248);
                p.gradientB = Color::FromArgb(255, 56, 189, 248);
            }
            return p;
        }
    };

    class ShowcaseStyleProvider final : public StyleProvider {
    public:
        explicit ShowcaseStyleProvider(ShowcaseMode mode) : mode_(mode) {}

        std::wstring Name() const override {
            return mode_ == ShowcaseMode::Gallery
                ? L"ZufyUI.Gallery"
                : L"ZufyUI.VendorGradient";
        }

        StyleSnapshot ResolveResources(const StyleQuery& query) const override {
            const auto p = ShowcasePalette::Get(mode_, query.dark);
            StyleSnapshot style;
            style.name = Name();
            const auto fill = [&](Color color) { return StyleFill::Solid(color); };
            const auto emphasis = [&](bool hover = false, bool pressed = false) {
                if (mode_ == ShowcaseMode::Gallery)
                    return StyleFill::Solid(pressed ? p.accentPressed
                        : (hover ? p.accentHover : p.accent));
                const Color a = pressed ? WithAlpha(p.gradientA, 1.0f)
                    : (hover ? p.accentHover : p.gradientA);
                const Color b = pressed ? WithAlpha(p.gradientB, 0.84f)
                    : (hover ? Color::FromArgb(255, 56, 189, 248) : p.gradientB);
                return StyleFill::Linear(0.0f, 0.0f, 1.0f, 1.0f,
                    { { 0.0f, a }, { 1.0f, b } });
            };
            const auto set = [&](uint64_t key, StyleValue value) {
                style.values[key] = std::move(value);
            };

            // Shared typography and state colors. Structure backgrounds are
            // deliberately not assigned here: every meaningful background is
            // opt-in below so Page/Shell can reveal the window backdrop.
            set(StyleTokens::TextColor, p.text);
            set(StyleTokens::TextColorSecondary, p.textSecondary);
            set(StyleTokens::TextColorDisabled, p.textDisabled);
            set(StyleTokens::TextColorHover, p.text);
            set(StyleTokens::TextColorSelected, p.text);
            set(StyleTokens::BorderColor, p.border);
            set(StyleTokens::BorderColorHover, p.accent);
            set(StyleTokens::BorderColorFocus, p.accent);
            set(StyleTokens::BorderWidth, 0.0f);
            set(StyleTokens::Opacity, 1.0f);
            set(StyleTokens::RowHoverFill, fill(p.controlHover));
            set(StyleTokens::RowSelectedFill, fill(p.selection));
            set(StyleTokens::RowBackgroundFill, StyleFill::None());
            set(StyleTokens::HeaderBackgroundFill, fill(p.surfaceAlt));
            set(StyleTokens::GridLineColor, p.divider);
            set(StyleTokens::IndicatorFill, p.accent);
            set(StyleTokens::CaretColor, p.text);
            set(StyleTokens::ScrollTrackFill, fill(WithAlpha(p.textSecondary, 0.16f)));
            set(StyleTokens::ScrollThumbFill, WithAlpha(p.textSecondary, 0.72f));
            set(StyleTokens::ScrollThumbFillHover, p.accent);

            const auto type = query.controlType;
            if (type == L"Page" || type == L"Container" || type == L"ScrollViewer" ||
                type == L"SplitView" || type == L"HwndView") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::CornerRadius, StyleCorners(0.0f));
            }
            else if (type == L"Button") {
                set(StyleTokens::BackgroundFill, emphasis());
                set(StyleTokens::BackgroundFillHover, emphasis(true));
                set(StyleTokens::BackgroundFillPressed, emphasis(false, true));
                set(StyleTokens::BackgroundFillSelected, emphasis(false, true));
                set(StyleTokens::BackgroundFillDisabled, fill(p.controlDisabled));
                set(StyleTokens::TextColor, p.onAccent);
                set(StyleTokens::TextColorDisabled, p.textDisabled);
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
            }
            else if (type == L"TextBox" || type == L"ComboBox") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceAlt));
                set(StyleTokens::BackgroundFillHover, fill(p.controlHover));
                set(StyleTokens::BackgroundFillPressed, fill(p.controlPressed));
                Color textSelection = p.accent;
                textSelection.a = 0.28f;
                set(StyleTokens::BackgroundFillSelected, fill(textSelection));
                set(StyleTokens::BackgroundFillFocus, fill(p.surfaceRaised));
                Color invalid = Theme::Light().Get(ThemeRole::Danger);
                invalid.a = 0.14f;
                set(StyleTokens::BackgroundFillInvalid, fill(invalid));
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
                set(StyleTokens::TextColor, p.text);
                set(StyleTokens::TextColorSecondary, p.textSecondary);
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"TextEdit") {
                set(StyleTokens::BackgroundFill, fill(p.surface));
                set(StyleTokens::BorderColor, p.border);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
            }
            else if (type == L"SettingsList") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BorderWidth, 0.0f);
            }
            else if (type == L"Card") {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surfaceRaised, 1.0f)));
                set(StyleTokens::BackgroundFillHover, fill(WithAlpha(p.controlHover, 0.92f)));
                set(StyleTokens::BackgroundFillPressed, fill(p.controlPressed));
                set(StyleTokens::BorderColor, WithAlpha(p.divider, 0.42f));
                set(StyleTokens::BorderColorHover, p.accent);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(12.0f));
            }
            else if (type == L"ListView") {
                const bool navigation = std::find(query.classes.begin(), query.classes.end(),
                    L"navigation") != query.classes.end();
                set(StyleTokens::BackgroundFill,
                    navigation ? StyleFill::None() : fill(WithAlpha(p.surface, 1.0f)));
                set(StyleTokens::BorderColor, p.border);
                set(StyleTokens::BorderWidth, navigation ? 0.0f : 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(navigation ? 0.0f : 8.0f));
                set(StyleTokens::RowHoverFill, fill(navigation
                    ? WithAlpha(p.controlHover, 0.54f) : p.controlHover));
                set(StyleTokens::RowSelectedFill, fill(navigation ? p.selection
                    : WithAlpha(p.selection, 0.82f)));
                set(StyleTokens::RowAlternateFill, fill(WithAlpha(p.surfaceAlt, 0.42f)));
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"TableView" || type == L"TreeView") {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surface, 1.0f)));
                set(StyleTokens::BorderColor, p.border);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(8.0f));
                set(StyleTokens::RowHoverFill, fill(p.controlHover));
                set(StyleTokens::RowSelectedFill, fill(WithAlpha(p.selection, 0.82f)));
                set(StyleTokens::RowAlternateFill, fill(WithAlpha(p.surfaceAlt, 0.42f)));
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"ToggleSwitch") {
                set(StyleTokens::BackgroundFill, fill(p.control));
                set(StyleTokens::BackgroundFillHover, fill(p.controlHover));
                set(StyleTokens::BackgroundFillSelected, emphasis());
                set(StyleTokens::BackgroundFillDisabled, fill(p.controlDisabled));
                set(StyleTokens::ThumbFill, fill(p.surfaceRaised));
                set(StyleTokens::ThumbFillHover, fill(p.surfaceRaised));
            }
            else if (type == L"ProgressBar" || type == L"Slider") {
                set(StyleTokens::TrackFill, fill(p.surfaceAlt));
                set(StyleTokens::FillFill, emphasis());
                set(StyleTokens::ThumbFill, fill(p.surfaceRaised));
                set(StyleTokens::ThumbFillHover, fill(p.surfaceRaised));
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"ProgressRing") {
                set(StyleTokens::IndicatorFill, emphasis());
                set(StyleTokens::TrackFill, fill(p.surfaceAlt));
            }
            else if (type == L"CheckBox") {
                set(StyleTokens::CheckFill, p.accent);
                set(StyleTokens::CheckMarkColor, p.onAccent);
                set(StyleTokens::BackgroundFillHover, fill(p.controlHover));
            }
            else if (type == L"RadioButton") {
                set(StyleTokens::IndicatorFill, p.accent);
                set(StyleTokens::BackgroundFillHover, fill(p.controlHover));
                set(StyleTokens::BackgroundFillSelected, StyleFill::None());
            }
            else if (type == L"NumberBox") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceAlt));
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"TabView") {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surface, 1.0f)));
                set(StyleTokens::BorderColor, p.divider);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
                set(StyleTokens::BackgroundFillHover, fill(p.controlHover));
                set(StyleTokens::BackgroundFillSelected, fill(p.selection));
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"Expander") {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surface, 1.0f)));
                set(StyleTokens::BorderColor, p.divider);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(12.0f));
            }
            else if (type == L"ExpanderHeader") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BackgroundFillHover, fill(WithAlpha(p.controlHover, 0.54f)));
                set(StyleTokens::CornerRadius, StyleCorners(10.0f));
            }
            else if (type == L"Drawer") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BorderWidth, 0.0f);
            }
            else if (type == L"MenuBar") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::TextColor, p.text);
                set(StyleTokens::RowHoverFill, fill(WithAlpha(p.controlHover, 0.62f)));
                set(StyleTokens::RowSelectedFill, fill(WithAlpha(p.selection, 0.82f)));
                set(StyleTokens::CornerRadius, StyleCorners(5.0f));
            }
            else if (type == L"StatusBar") {
                // Keep the Fluent surface fill: StatusBar Draw multiplies it
                // by the active large-surface opacity so Acrylic remains visible.
                set(StyleTokens::TextColor, p.textSecondary);
                set(StyleTokens::GridLineColor, p.divider);
            }
            else if (type == L"TitleBar") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::CornerRadius, StyleCorners(0.0f));
                set(StyleTokens::TextColor, p.text);
            }
            else if (type == L"CaptionButton") {
                const auto* caption = dynamic_cast<const CaptionButton*>(query.element);
                const bool close = caption && caption->GetKind() == CaptionButton::Kind::Close;
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BackgroundFillHover, fill(close
                    ? Color::FromArgb(255, 196, 43, 28) : WithAlpha(p.controlHover, 0.72f)));
                set(StyleTokens::BackgroundFillPressed, fill(close
                    ? Color::FromArgb(255, 177, 36, 24) : p.controlPressed));
                set(StyleTokens::BackgroundFillSelected, fill(WithAlpha(p.controlHover, 0.72f)));
                set(StyleTokens::TextColor, p.text);
                set(StyleTokens::TextColorHover, close ? p.onAccent : p.text);
                set(StyleTokens::TextColorDisabled, p.textDisabled);
            }
            else if (type == L"Menu" || type == L"Tooltip") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceRaised));
                set(StyleTokens::BorderColor, p.border);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(type == L"Menu" ? 10.0f : 8.0f));
                set(StyleTokens::RowHoverFill, fill(p.controlHover));
                set(StyleTokens::RowSelectedFill, fill(p.selection));
                set(StyleTokens::GridLineColor, p.divider);
            }
            else if (type == L"MessageBox") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceRaised));
                set(StyleTokens::BorderColor, p.divider);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(0.0f));
            }
            else if (type == L"Chart") {
                set(StyleTokens::AxisColor, p.border);
                set(StyleTokens::GridLineColor, WithAlpha(p.divider, 0.56f));
                set(StyleTokens::ChartLabelColor, p.textSecondary);
                set(StyleTokens::ChartValueColor, p.textSecondary);
                set(StyleTokens::ReferenceLineColor, p.accent);
                set(StyleTokens::ReferenceLineColorSecondary, p.textSecondary);
            }

            if (type == L"ListView" &&
                (query.part == L"row" || query.part == L"row.alternate")) {
                // 导航外框透明且无圆角，但行是高亮部件，必须保留内收圆角。
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
            }
            else if (type == L"CheckBox" && query.part == L"root") {
                set(StyleTokens::CornerRadius, StyleCorners(4.0f));
            }
            else if (type == L"ComboBox" && query.part == L"dropdown") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceRaised));
                set(StyleTokens::BorderColor, p.border);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(11.0f));
            }
            else if (type == L"ComboBox" && query.part == L"dropdown.item") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::RowHoverFill, fill(WithAlpha(p.controlHover, 0.76f)));
                set(StyleTokens::RowSelectedFill, fill(p.selection));
                set(StyleTokens::CornerRadius, StyleCorners(6.0f));
            }
            else if (type == L"TextEdit" && query.part == L"gutter") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceAlt));
            }
            else if (type == L"TextEdit" && query.part == L"selection") {
                set(StyleTokens::BackgroundFillSelected, fill(p.selection));
            }
            else if (type == L"TextEdit" && query.part == L"current-line") {
                set(StyleTokens::BackgroundFillHover, fill(WithAlpha(p.controlHover, 0.46f)));
            }
            else if (type == L"TabView" && query.part == L"header") {
                set(StyleTokens::HeaderBackgroundFill, StyleFill::None());
                set(StyleTokens::CornerRadius, StyleCorners(0.0f));
            }
            else if (type == L"TabView" && query.part == L"content") {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surface, 1.0f)));
            }
            else if (type == L"Drawer" && (query.part == L"panel" || query.part == L"content-border")) {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surfaceRaised, 1.0f)));
                set(StyleTokens::BorderColor, p.divider);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(12.0f));
            }
            else if (type == L"Menu" && query.part == L"separator") {
                set(StyleTokens::GridLineColor, p.divider);
            }
            else if (type == L"Menu" && query.part == L"item") {
                set(StyleTokens::CornerRadius, StyleCorners(6.0f));
            }

            return style;
        }

        StyleSnapshot ResolveState(const StyleQuery& query) const override {
            const auto p = ShowcasePalette::Get(mode_, query.dark);
            StyleSnapshot style;
            style.name = Name();
            if ((query.controlType == L"TextBox" || query.controlType == L"TextEdit") &&
                HasStyleState(query.state, StyleState::Focused)) {
                style.values[StyleTokens::BorderColor] = p.accent;
                style.values[StyleTokens::BorderWidth] = 1.0f;
            }
            if (HasStyleState(query.state, StyleState::Invalid)) {
                style.values[StyleTokens::BorderColor] = Theme::Light().Get(ThemeRole::Danger);
                style.values[StyleTokens::BorderWidth] = 1.0f;
            }
            return style;
        }

    private:
        ShowcaseMode mode_;
    };

    inline std::shared_ptr<StyleProvider> MakeShowcaseProvider(bool gallery) {
        return std::make_shared<ShowcaseStyleProvider>(
            gallery ? ShowcaseMode::Gallery : ShowcaseMode::Vendor);
    }

    inline const wchar_t* CloseReasonName(Window::CloseReason reason) {
        switch (reason) {
        case Window::CloseReason::Programmatic: return L"Programmatic";
        case Window::CloseReason::Caption:      return L"Caption";
        case Window::CloseReason::Escape:       return L"Escape";
        case Window::CloseReason::System:       return L"System";
        case Window::CloseReason::Forced:       return L"Forced";
        }
        return L"Unknown";
    }

    inline const wchar_t* PageCategory(int page) {
        if (page == 0) return L"开始";
        if (page >= 1 && page <= 3) return L"基础与输入";
        if (page >= 4 && page <= 7) return L"数据与集合";
        if (page >= 8 && page <= 10) return L"视觉与桌面";
        if (page >= 11 && page <= 13) return L"组合与文档";
        if (page >= 14 && page <= 17) return L"图表与交互";
        if (page >= 18 && page <= 20) return L"设置与主题";
        if (page >= 21 && page <= 23) return L"系统与兼容";
        if (page >= 24 && page <= 27) return L"布局与诊断";
        return L"扩展与总览";
    }

    inline Color ThemeColor(ThemeRole r);

    // ---- 各页共用排版助手：统一页头与 section 层级 ----
    inline void AddDemoPageHeader(const std::shared_ptr<ColumnBox>& col, int page) {
        if (!col || page < 0 || page >= kPageCount) return;
        auto kicker = std::make_shared<Label>(
            L"ZUFYUI  /  " + std::wstring(PageCategory(page)));
        kicker->SetFontSize(11.0f);
        col->AddChild(kicker);

        auto title = std::make_shared<Label>(kPageNames[page]);
        title->SetFontSize(27.0f);
        title->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        col->AddChild(title);

        auto description = std::make_shared<Label>(kPageDescriptions[page]);
        description->SetFontSize(13.0f);
        description->SetTextOverflow(Label::TextOverflow::Wrap);
        col->AddChild(description);

        auto journey = std::make_shared<Label>(L"层级  " + std::wstring(kPageJourneys[page]));
        journey->SetIcon(Icon::ChevronRight, 11.0f);
        journey->SetIconSpacing(6.0f);
        journey->SetFontSize(11.0f);
        journey->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
        journey->SetTextOverflow(Label::TextOverflow::Wrap);
        journey->SetMargin(Thickness(0.0f, 1.0f, 0.0f, 4.0f));
        col->AddChild(journey);
    }

    inline void AddSection(const std::shared_ptr<ColumnBox>& col, const std::wstring& title) {
        if (!col) return;
        auto lbl = std::make_shared<Label>(title);
        lbl->SetIcon(Icon::ChevronRight, 12.0f);
        lbl->SetIconSpacing(7.0f);
        lbl->SetFontSize(16.0f);
        lbl->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        lbl->SetTextOverflow(Label::TextOverflow::Wrap);
        lbl->SetFillWidth(true);
        lbl->SetMargin(Thickness(0, 16, 0, 2));
        col->AddChild(lbl);
    }
    inline void AddSubsection(const std::shared_ptr<ColumnBox>& col, const std::wstring& title) {
        if (!col) return;
        auto lbl = std::make_shared<Label>(title);
        lbl->SetIcon(Icon::ChevronRight, 9.0f);
        lbl->SetIconSpacing(5.0f);
        lbl->SetFontSize(13.0f);
        lbl->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        lbl->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
        lbl->SetTextOverflow(Label::TextOverflow::Wrap);
        lbl->SetFillWidth(true);
        lbl->SetMargin(Thickness(0.0f, 8.0f, 0.0f, 0.0f));
        col->AddChild(lbl);
    }
    inline std::shared_ptr<Card> AddDemoPanel(
        const std::shared_ptr<ColumnBox>& col,
        const std::wstring& title,
        const std::wstring& hint,
        const std::shared_ptr<UIElement>& content) {
        auto card = std::make_shared<Card>();
        card->SetFillWidth(true);
        card->SetPadding(14.0f);
        auto body = std::make_shared<ColumnBox>();
        body->SetFillWidth(true);
        body->SetSpacing(8.0f);
        auto heading = std::make_shared<Label>(title);
        heading->SetFontSize(15.0f);
        heading->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        body->AddChild(heading);
        if (!hint.empty()) {
            auto note = std::make_shared<Label>(hint);
            note->SetFontSize(12.0f);
            note->SetTextOverflow(Label::TextOverflow::Wrap);
            note->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
            body->AddChild(note);
        }
        if (content) body->AddChild(content);
        card->SetContent(body);
        if (col) col->AddChild(card);
        return card;
    }
    inline std::shared_ptr<Expander> AddCollapsiblePanel(
        const std::shared_ptr<ColumnBox>& col,
        const std::wstring& title,
        const std::wstring& summary,
        bool expanded,
        const std::shared_ptr<UIElement>& content) {
        auto panel = std::make_shared<Expander>(title, summary);
        panel->SetFillWidth(true);
        panel->SetExpanded(expanded);
        panel->SetContent(content);
        if (col) col->AddChild(panel);
        return panel;
    }
    inline Color ThemeColor(ThemeRole r) { return ThemeManager::AppTheme().Get(r); }
    // 整页纵向滚动包装：现在直接调用 Page::SetScrollableContent（一行）。
    inline void SetScrollablePage(const std::shared_ptr<Page>& page,
                                  const std::shared_ptr<UIElement>& content,
                                  Thickness contentMargin = Thickness(0, 0, 0, 0)) {
        if (!page || !content) return;
        page->SetPadding(0.0f);
        auto outer = std::make_shared<GridLayout>();
        auto scroll = std::make_shared<ScrollViewer>();
        scroll->SetFillWidth(true);
        scroll->SetFillHeight(true);
        scroll->SetHorizontalScrollEnabled(true);
        scroll->SetHorizontalScrollBarVisibility(ScrollViewer::ScrollBarVisibility::Auto);
        scroll->SetContentMargin(contentMargin);
        scroll->SetContent(content);
        outer->AddChild(scroll, 0, 0);
        page->SetLayout(outer);
    }

    inline std::shared_ptr<Card> MakeDemoActionCard(
        const std::wstring& title,
        const std::wstring& hint,
        const std::vector<std::shared_ptr<Button>>& buttons,
        int columns = 2) {
        auto card = std::make_shared<Card>();
        card->SetFillWidth(true);
        card->SetHorizontalStretchWeight(1.0f);
        card->SetPadding(12.0f);
        auto body = std::make_shared<ColumnBox>();
        body->SetFillWidth(true);
        body->SetSpacing(7.0f);
        auto heading = std::make_shared<Label>(title);
        heading->SetFontSize(15.0f);
        heading->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        body->AddChild(heading);
        if (!hint.empty()) {
            auto note = std::make_shared<Label>(hint);
            note->SetFontSize(11.0f);
            note->SetTextOverflow(Label::TextOverflow::Wrap);
            body->AddChild(note);
        }
        const int cols = max(1, min(columns, 3));
        const int count = (int)buttons.size();
        auto grid = std::make_shared<GridLayout>();
        grid->SetFillWidth(true);
        grid->SetColumnCount(cols);
        grid->SetRowCount(max(1, (count + cols - 1) / cols));
        grid->SetSpacing(6.0f, 6.0f);
        for (int c = 0; c < cols; ++c) grid->SetColumnStretch(c, 1.0f);
        for (int i = 0; i < count; ++i) {
            auto button = buttons[(size_t)i];
            if (!button) continue;
            button->SetAutoSizeToText(false);
            button->SetFillWidth(true);
            button->SetHeight(31.0f);
            grid->AddChild(button, i / cols, i % cols, 1, 1);
        }
        body->AddChild(grid);
        card->SetContent(body);
        return card;
    }

    struct DemoStatus {
        StatusBar* sb = nullptr;
        Window* win = nullptr;
        std::wstring page = L"首页";
        std::wstring state = L"就绪";

        void Refresh() const {
            if (!sb || !win) return;
            const Theme& t = ThemeManager::AppTheme();
            std::wstring theme = t.isDark ? (t.cornerRadius <= 0.0f ? L"高对比度" : L"深色") : L"浅色";
            Backdrop bd = win->GetBackdrop();
            std::wstring bdName = (bd == Backdrop::Acrylic) ? L"亚克力" : (bd == Backdrop::Mica) ? L"云母" : L"无";
            std::wstring dpi = L"DPI -";
            if (HWND h = win->GetHwnd()) {
                int d = (int)GetDpiForWindow(h);
                RECT cr{}; GetClientRect(h, &cr);
                wchar_t b[96];
                swprintf(b, 96, L"DPI %d (%.0f%%) · %d×%d", d, d * 100.0 / 96.0, (int)(cr.right - cr.left), (int)(cr.bottom - cr.top));
                dpi = b;
            }
            RenderDriver rd = GetActiveRenderDriver();
            std::wstring render = (rd == RenderDriver::WARP) ? L"WARP" :
                (rd == RenderDriver::Hardware) ? L"GPU" :
                (rd == RenderDriver::Auto) ? L"Auto" : L"未知";
            std::wstring dev = GetRenderDeviceName();
            if (!dev.empty()) render += L" / " + dev;
            sb->SetPanelText(0, L"页面: " + page);
            sb->SetPanelText(1, L"主题: " + theme);
            sb->SetPanelText(2, L"背景: " + bdName);
            sb->SetPanelText(3, dpi);
            sb->SetPanelText(4, L"渲染: " + render);
            sb->SetPanelText(5, state);
        }
    };

    struct DemoPageStats {
        int elements = 0;
        int cacheable = 0;
        int perpetual = 0;
    };
    inline void CollectDemoPageStats(UIElement* element, DemoPageStats& stats) {
        if (!element) return;
        element->RefreshChildren();
        ++stats.elements;
        if (element->UseCache()) ++stats.cacheable;
        if (auto ring = dynamic_cast<ProgressRing*>(element)) {
            if (ring->IsIndeterminate()) ++stats.perpetual;
        }
        else if (dynamic_cast<Skeleton*>(element)) {
            ++stats.perpetual;
        }
        for (UIElement* child : element->GetChildren()) CollectDemoPageStats(child, stats);
    }

    inline void AuditPumpFor(DWORD milliseconds) {
        const ULONGLONG start = GetTickCount64();
        for (;;) {
            MSG msg{};
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
                if (GetTickCount64() - start >= milliseconds) return;
            }
            const ULONGLONG elapsed = GetTickCount64() - start;
            if (elapsed >= milliseconds) return;
            const DWORD wait = (DWORD)(std::max)(1, (int)(std::min<ULONGLONG>)(5, milliseconds - elapsed));
            MsgWaitForMultipleObjects(0, nullptr, FALSE, wait, QS_ALLINPUT);
        }
    }

    struct DemoAuditSample {
        double privateMB = 0, workingSetMB = 0;
        double gpuDedicatedMB = 0, gpuSharedMB = 0;
        double cpuCorePct = 0, appGpuPct = 0, dwmGpuPct = 0, systemGpuPct = 0;
        double fps = 0, cacheMs = 0, composeMs = 0, presentMs = 0;
        int activeAnims = 0;
    };

    class DemoResourceAuditSampler {
    public:
        DemoResourceAuditSampler() {
            SYSTEM_INFO si{}; GetSystemInfo(&si);
            nproc_ = si.dwNumberOfProcessors > 0 ? (int)si.dwNumberOfProcessors : 1;
            if (PdhOpenQueryW(nullptr, 0, &query_) == ERROR_SUCCESS) {
                if (PdhAddEnglishCounterW(query_, L"\\GPU Engine(*)\\Utilization Percentage", 0, &gpu_) != ERROR_SUCCESS)
                    gpu_ = nullptr;
                if (PdhAddEnglishCounterW(query_, L"\\GPU Process Memory(*)\\Dedicated Usage", 0, &gpuDedicated_) != ERROR_SUCCESS)
                    gpuDedicated_ = nullptr;
                if (PdhAddEnglishCounterW(query_, L"\\GPU Process Memory(*)\\Shared Usage", 0, &gpuShared_) != ERROR_SUCCESS)
                    gpuShared_ = nullptr;
                if (!gpu_ && !gpuDedicated_ && !gpuShared_) {
                    PdhCloseQuery(query_); query_ = nullptr;
                }
                else {
                    PdhCollectQueryData(query_);
                }
            }
            dwmPid_ = FindDwmPid();
        }
        ~DemoResourceAuditSampler() { if (query_) PdhCloseQuery(query_); }

        DemoAuditSample Sample(Window& window, DWORD milliseconds) {
            DemoAuditSample out;
            if (query_) PdhCollectQueryData(query_);
            FILETIME creation{}, exitTime{}, kernelStart{}, userStart{}, kernelEnd{}, userEnd{};
            GetProcessTimes(GetCurrentProcess(), &creation, &exitTime, &kernelStart, &userStart);
            const ULONGLONG wallStart = GetTickCount64();
            const unsigned long long frameStart = window.DebugStats().frame;
            AuditPumpFor(milliseconds);
            const unsigned long long frameEnd = window.DebugStats().frame;
            const ULONGLONG wallEnd = GetTickCount64();
            GetProcessTimes(GetCurrentProcess(), &creation, &exitTime, &kernelEnd, &userEnd);
            if (query_) PdhCollectQueryData(query_);

            auto fileTime = [](const FILETIME& ft) -> uint64_t {
                return ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
            };
            const double elapsedMs = (double)(std::max<ULONGLONG>)(1, wallEnd - wallStart);
            const double dCpu = (double)((fileTime(kernelEnd) - fileTime(kernelStart)) +
                (fileTime(userEnd) - fileTime(userStart)));
            out.cpuCorePct = (std::max)(0.0, dCpu / (elapsedMs * 10000.0) * 100.0);
            out.fps = (double)(frameEnd - frameStart) * 1000.0 / elapsedMs;
            const detail::FrameStats& stats = window.DebugStats();
            out.activeAnims = stats.activeAnims;
            out.cacheMs = stats.cacheMs; out.composeMs = stats.composeMs; out.presentMs = stats.presentMs;

            PROCESS_MEMORY_COUNTERS_EX memory{};
            memory.cb = sizeof(memory);
            if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory))) {
                out.privateMB = (double)memory.PrivateUsage / 1048576.0;
                out.workingSetMB = (double)memory.WorkingSetSize / 1048576.0;
            }

            wchar_t appTag[32]{}; swprintf(appTag, 32, L"pid_%lu_", (unsigned long)GetCurrentProcessId());
            wchar_t dwmTag[32]{}; if (dwmPid_) swprintf(dwmTag, 32, L"pid_%lu_", (unsigned long)dwmPid_);
            std::vector<BYTE> buf;
            PDH_FMT_COUNTERVALUE_ITEM_W* items = nullptr;
            DWORD count = 0;
            if (ReadArray(gpu_, buf, items, count)) {
                std::unordered_map<std::wstring, double> perEngine;
                for (DWORD i = 0; i < count; ++i) {
                    if (!items[i].szName) continue;
                    const double v = CounterValue(items[i]);
                    const wchar_t* eng = wcsstr(items[i].szName, L"_eng_");
                    perEngine[eng ? eng : items[i].szName] += v;
                    if (wcsstr(items[i].szName, appTag)) out.appGpuPct += v;
                    if (dwmTag[0] && wcsstr(items[i].szName, dwmTag)) out.dwmGpuPct += v;
                }
                for (const auto& kv : perEngine) out.systemGpuPct = (std::max)(out.systemGpuPct, kv.second);
            }
            auto readMemoryCounter = [&](PDH_HCOUNTER counter, double& result) {
                std::vector<BYTE> mbuf; PDH_FMT_COUNTERVALUE_ITEM_W* mi = nullptr; DWORD mc = 0;
                if (!ReadArray(counter, mbuf, mi, mc)) return;
                double bytes = 0;
                for (DWORD i = 0; i < mc; ++i)
                    if (mi[i].szName && wcsstr(mi[i].szName, appTag)) bytes += CounterValue(mi[i]);
                result = bytes / 1048576.0;
            };
            readMemoryCounter(gpuDedicated_, out.gpuDedicatedMB);
            readMemoryCounter(gpuShared_, out.gpuSharedMB);
            return out;
        }

    private:
        static double CounterValue(const PDH_FMT_COUNTERVALUE_ITEM_W& item) {
            const DWORD status = item.FmtValue.CStatus;
            return (status == PDH_CSTATUS_VALID_DATA || status == PDH_CSTATUS_NEW_DATA)
                ? item.FmtValue.doubleValue : 0.0;
        }
        static DWORD FindDwmPid() {
            HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            if (snap == INVALID_HANDLE_VALUE) return 0;
            PROCESSENTRY32W pe{}; pe.dwSize = sizeof(pe);
            DWORD result = 0;
            if (Process32FirstW(snap, &pe)) {
                do {
                    if (_wcsicmp(pe.szExeFile, L"dwm.exe") == 0) { result = pe.th32ProcessID; break; }
                } while (Process32NextW(snap, &pe));
            }
            CloseHandle(snap);
            return result;
        }
        bool ReadArray(PDH_HCOUNTER counter, std::vector<BYTE>& buf,
                       PDH_FMT_COUNTERVALUE_ITEM_W*& items, DWORD& count) const {
            items = nullptr; count = 0;
            if (!counter) return false;
            DWORD size = 0;
            PDH_STATUS status = PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE, &size, &count, nullptr);
            if (status != PDH_MORE_DATA || size == 0) return false;
            buf.resize(size);
            items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buf.data());
            return PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE, &size, &count, items) == ERROR_SUCCESS;
        }

        PDH_HQUERY query_ = nullptr;
        PDH_HCOUNTER gpu_ = nullptr, gpuDedicated_ = nullptr, gpuShared_ = nullptr;
        DWORD dwmPid_ = 0;
        int nproc_ = 1;
    };

    inline bool RestartWithRenderDriver(RenderDriver driver) {
        wchar_t exe[MAX_PATH]{};
        if (!GetModuleFileNameW(nullptr, exe, MAX_PATH)) return false;
        std::wstring cmd = L"\"" + std::wstring(exe) + L"\" ";
        cmd += (driver == RenderDriver::WARP) ? L"--warp" : L"--gpu";
        std::vector<wchar_t> buf(cmd.begin(), cmd.end());
        buf.push_back(0);
        STARTUPINFOW si{ sizeof(si) };
        PROCESS_INFORMATION pi{};
        if (!CreateProcessW(exe, buf.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi))
            return false;
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        PostQuitMessage(0);   // 当前进程退消息循环；新进程完整重新初始化 D3D/DComp
        return true;
    }

    // 库自带 MessageBox 的薄封装：统一替代系统 MessageBoxW（自带主题外观，按钮有点击反馈）。
    //   传 owner 时作为模态父窗口（更贴近原生观感）；不传则退化为无属主顶层弹窗。
    inline void ZuiInfo(const std::wstring& title, const std::wstring& text, Window* owner = nullptr) {
        if (owner) { MessageBox box(owner, title, text, MessageBox::Icon::None, FastButton::OK); }
        else       { MessageBox box(title, text, MessageBox::Icon::None, FastButton::OK); }
    }

    inline bool CopyTextToClipboard(HWND owner, const std::wstring& text) {
        if (!OpenClipboard(owner)) return false;
        EmptyClipboard();
        const SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (!memory) { CloseClipboard(); return false; }
        void* destination = GlobalLock(memory);
        if (!destination) { GlobalFree(memory); CloseClipboard(); return false; }
        memcpy(destination, text.c_str(), bytes);
        GlobalUnlock(memory);
        if (!SetClipboardData(CF_UNICODETEXT, memory)) {
            GlobalFree(memory);
            CloseClipboard();
            return false;
        }
        CloseClipboard();
        return true;
    }

    // ---- 原生 HWND 测试：GDI 画「全色条 + 彩虹渐变 + 移动扫描线」；静态部分缓存到 DIB，每帧只 BitBlt ----
    struct NativeHostPaint {
        int tick = 0; HFONT font = nullptr; int seed = 0; bool quitOnDestroy = false;
        HDC memDC = nullptr; HBITMAP memBmp = nullptr; HGDIOBJ oldBmp = nullptr;
        int bw = 0, bh = 0; bool patternValid = false;
    };

    inline void HsvToRgb(float h, int& r, int& g, int& b) {   // h in [0,1)
        float s = 1.0f, v = 1.0f;
        float c = v * s, x = c * (1 - fabsf(fmodf(h * 6.0f, 2.0f) - 1)), m = v - c;
        float rr = 0, gg = 0, bb = 0;
        int i = (int)(h * 6.0f) % 6;
        switch (i) {
        case 0: rr = c; gg = x; break;
        case 1: rr = x; gg = c; break;
        case 2: gg = c; bb = x; break;
        case 3: gg = x; bb = c; break;
        case 4: rr = x; bb = c; break;
        default: rr = c; bb = x; break;
        }
        r = (int)((rr + m) * 255); g = (int)((gg + m) * 255); b = (int)((bb + m) * 255);
    }

    inline LRESULT CALLBACK NativeHostProc(HWND h, UINT m, WPARAM w, LPARAM l) {
        auto* st = reinterpret_cast<NativeHostPaint*>(GetWindowLongPtrW(h, GWLP_USERDATA));
        switch (m) {
        case WM_PAINT: {
            PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
            RECT rc; GetClientRect(h, &rc);
            if (st && rc.right > 0 && rc.bottom > 0) {
                if (!st->memDC) { HDC sdc = GetDC(h); st->memDC = CreateCompatibleDC(sdc); ReleaseDC(h, sdc); }
                if (st->bw != rc.right || st->bh != rc.bottom) {   // 尺寸变 → 重建缓存位图
                    if (st->oldBmp) { SelectObject(st->memDC, st->oldBmp); st->oldBmp = nullptr; }
                    if (st->memBmp) { DeleteObject(st->memBmp); st->memBmp = nullptr; }
                    BITMAPINFO bmi{};
                    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                    bmi.bmiHeader.biWidth = rc.right;
                    bmi.bmiHeader.biHeight = -rc.bottom;   // top-down
                    bmi.bmiHeader.biPlanes = 1;
                    bmi.bmiHeader.biBitCount = 32;
                    bmi.bmiHeader.biCompression = BI_RGB;
                    void* bits = nullptr;
                    st->memBmp = CreateDIBSection(st->memDC, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
                    if (st->memBmp) st->oldBmp = SelectObject(st->memDC, st->memBmp);
                    st->bw = rc.right; st->bh = rc.bottom; st->patternValid = false;
                }
                if (st->bw > 0 && st->bh > 0) {
                    if (!st->patternValid) {   // 静态图案只画一次（全色条 + 彩虹渐变）
                        static const COLORREF kCols[8] = { RGB(255,0,0), RGB(0,255,0), RGB(0,0,255), RGB(0,255,255),
                                                           RGB(255,0,255), RGB(255,255,0), RGB(255,255,255), RGB(0,0,0) };
                        int topH = st->bh * 2 / 3, barW = (st->bw + 7) / 8;
                        for (int i = 0; i < 8; ++i) {
                            HBRUSH b = CreateSolidBrush(kCols[(i + st->seed) & 7]);
                            RECT r{ i * barW, 0, min(st->bw, (i + 1) * barW), topH };
                            FillRect(st->memDC, &r, b); DeleteObject(b);
                        }
                        int gh = max(1, st->bh - topH);
                        for (int y = topH; y < st->bh; ++y) {
                            int rr, gg, bb; HsvToRgb((float)(y - topH) / gh, rr, gg, bb);
                            HBRUSH b = CreateSolidBrush(RGB(rr, gg, bb));
                            RECT r{ 0, y, st->bw, y + 1 };
                            FillRect(st->memDC, &r, b); DeleteObject(b);
                        }
                        st->patternValid = true;
                    }
                    if (st->memBmp) BitBlt(dc, 0, 0, st->bw, st->bh, st->memDC, 0, 0, SRCCOPY);
                }
                // 动态部分：移动扫描线 + tick 文本
                int sx = (st->tick * 5 + st->seed * 41) % max(1, rc.right);
                HPEN pen = CreatePen(PS_SOLID, 3, RGB(255, 255, 255));
                HGDIOBJ old = SelectObject(dc, pen);
                MoveToEx(dc, sx, 0, nullptr); LineTo(dc, sx, rc.bottom);
                SelectObject(dc, old); DeleteObject(pen);
                if (st->font) {
                    SelectObject(dc, st->font); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(0, 0, 0));
                    wchar_t buf[160];
                    swprintf(buf, 160, L"HWND #%d   %d×%d px   tick=%d", st->seed, rc.right, rc.bottom, st->tick);
                    DrawTextW(dc, buf, -1, &rc, DT_LEFT | DT_TOP | DT_SINGLELINE);
                }
            }
            EndPaint(h, &ps);
            return 0;
        }
        case WM_ERASEBKGND: return 1;
        case WM_TIMER: if (st) { st->tick++; InvalidateRect(h, nullptr, FALSE); } return 0;
        case WM_DESTROY: if (st && st->quitOnDestroy) PostQuitMessage(0); break;
        case WM_NCDESTROY:
            if (st) {
                if (st->oldBmp) { SelectObject(st->memDC, st->oldBmp); st->oldBmp = nullptr; }
                if (st->memBmp) { DeleteObject(st->memBmp); st->memBmp = nullptr; }
                if (st->memDC) { DeleteDC(st->memDC); st->memDC = nullptr; }
                if (st->font) DeleteObject(st->font);
                delete st;
                SetWindowLongPtrW(h, GWLP_USERDATA, 0);
            }
            break;
        }
        return DefWindowProcW(h, m, w, l);
    }

    // 建一个自绘的全色图窗口（顶层 popup），交给 HwndView 定位托管（不改 HwndView 的 WNDPROC）
    inline HWND CreateNativePaintWindow(HWND owner, int seed) {
        static const wchar_t* kClass = L"ZufyUI_NativePaint";
        static bool registered = false;
        if (!registered) {
            WNDCLASSEXW wc{};
            wc.cbSize = sizeof(wc);
            wc.lpfnWndProc = NativeHostProc;
            wc.hInstance = GetModuleHandle(nullptr);
            wc.lpszClassName = kClass;
            wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
            RegisterClassExW(&wc);
            registered = true;
        }
        HWND h = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass, L"", WS_POPUP,
            0, 0, 1, 1, owner, nullptr, GetModuleHandle(nullptr), nullptr);
        if (!h) return nullptr;
        auto* st = new NativeHostPaint();
        st->seed = seed;
        st->font = CreateFontW(-15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)st);
        SetTimer(h, 1, 100, nullptr);
        return h;
    }

    // 进程外生产者：由同一个 exe 的 --outproc 分支启动，创建独立进程里的窗口（自己画全色图）。
    inline int RunOutProcProducer() {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = NativeHostProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.lpszClassName = L"ZufyUI_OutProcProducer";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassExW(&wc);
        // 先不显示：等主进程的 HwndView 定位/显示它
        HWND h = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"ZufyUI_OutProcProducer", L"", WS_POPUP,
            200, 200, 360, 240, nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
        if (!h) return 1;
        auto* st = new NativeHostPaint();
        st->seed = 9;
        st->quitOnDestroy = true;
        st->font = CreateFontW(-15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)st);
        SetTimer(h, 1, 100, nullptr);
        MSG msg{};
        BOOL result = FALSE;
        while ((result = GetMessageW(&msg, nullptr, 0, 0)) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return result == -1 ? 1 : 0;
    }


    // 主题色卡：按 ThemeRole 顺序画出当前应用主题的每个角色（色块 + 名称 + 十六进制），随主题变化刷新
    struct ThemeSwatch : public UIElement {
        Size MeasureOverride(const Size& avail) override {
            float w = (avail.width != FLT_MAX && avail.width > 0) ? avail.width : (width_ > 0 ? width_ : 600.0f);
            int per = max(1, (int)((w + 6.0f) / (118.0f + 6.0f)));
            int rows = ((int)ThemeRole::Count + per - 1) / per;
            return Size(w, rows * (44.0f + 6.0f));
        }
        void Draw(ID2D1RenderTarget* rt) override {
            const Theme& t = ThemeManager::AppTheme();
            static const wchar_t* names[] = { L"Text",L"TextSecondary",L"TextDisabled",L"TextOnAccent",L"Surface",L"SurfaceAlt",L"SurfaceRaised",L"Backdrop",L"Overlay",L"Control",L"ControlHover",L"ControlPressed",L"ControlDisabled",L"Accent",L"AccentHover",L"AccentPressed",L"Border",L"Divider",L"FocusRing",L"Selection",L"ScrollTrack",L"ScrollThumb",L"ScrollThumbHover",L"Danger",L"Warning",L"Success",L"Info",L"Shadow" };
            const float cw = 118.0f, ch = 44.0f, gap = 6.0f;
            int per = max(1, (int)((arrangedRect_.width + gap) / (cw + gap)));
            FontSpec fs; fs.size = 11.0f;
            IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(fs);
            for (int i = 0; i < (int)ThemeRole::Count; ++i) {
                int r = i / per, c = i % per;
                float x = arrangedRect_.x + c * (cw + gap), y = arrangedRect_.y + r * (ch + gap);
                Color col = t.Get((ThemeRole)i);
                ComPtr<ID2D1SolidColorBrush> b; rt->CreateSolidColorBrush(col.ToD2D(), b.GetAddressOf());
                if (b) rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + cw, y + ch), 4, 4), b.Get());
                float lum = 0.299f * col.r + 0.587f * col.g + 0.114f * col.b;
                Color fg = (lum > 0.55f) ? Color::FromArgb(255, 0, 0, 0) : Color::FromArgb(255, 255, 255, 255);
                wchar_t hex[24]; swprintf(hex, 24, L"#%02X%02X%02X", (int)(col.r * 255 + 0.5f), (int)(col.g * 255 + 0.5f), (int)(col.b * 255 + 0.5f));
                ComPtr<ID2D1SolidColorBrush> tb; rt->CreateSolidColorBrush(fg.ToD2D(), tb.GetAddressOf());
                if (tb && fmt) {
                    DrawTextWithEllipsis(rt, names[i], D2D1::RectF(x + 5, y + 4, x + cw - 4, y + ch * 0.5f), fg.ToD2D(), fs, tb, fmt, true, TextHAlign::Left);
                    DrawTextWithEllipsis(rt, hex, D2D1::RectF(x + 5, y + ch * 0.5f, x + cw - 4, y + ch - 3), fg.ToD2D(), fs, tb, fmt, true, TextHAlign::Left);
                }
            }
        }
    };
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    SetUnhandledExceptionFilter(WriteExecutableLocalDump);
    // 进程外测试：--outproc 分支只创建一个独立窗口（自己画全色图），给主进程的 HwndView 托管
    if (lpCmdLine && strstr(lpCmdLine, "--outproc")) return RunOutProcProducer();
    if (lpCmdLine && strstr(lpCmdLine, "--webview2-smoke"))
        return ZufyUIDemo::RunWebView2Smoke();
    // 渲染驱动必须在任何 Window::Create / D3D 设备创建之前决定。
    // --warp: 强制 WARP；--gpu/--hardware: 强制硬件；默认 Auto（硬件优先，失败回退 WARP）。
    if (lpCmdLine) {
        if (strstr(lpCmdLine, "--warp")) SetRenderDriver(RenderDriver::WARP);
        else if (strstr(lpCmdLine, "--gpu") || strstr(lpCmdLine, "--hardware"))
            SetRenderDriver(RenderDriver::Hardware);
    }
    // 纯边框诊断：不设置任何背景/圆角相关状态，只保留自定义标题栏，用来隔离 DWM frame 问题。
    const bool frameTest = lpCmdLine && strstr(lpCmdLine, "--frame-test");
    // 应用身份（名称 + 图标）统一在开头设置一次：
    //   图标打进 exe（资源 IDI_APPICON，见 ZufyUI.rc），运行时 Image::FromResource 从资源加载，不依赖外部 .ico 文件。
    //   RegisterApp 需在包含本库头文件前 #define ZUFYUI_ALLOW_APP_REGISTRATION 授权；授权后自动写注册表 + 缓存图标，退出清缓存。
    auto appIcon = Image::FromResource(IDI_APPICON, RT_GROUP_ICON);
    RegisterApp(AppInfo{ L"ZufyUI Demo", L"ZufyUI.Demo", appIcon });
    // 演示程序自己的默认背景：亚克力 + 半透明白色着色。
    // 库的默认是 Backdrop::None（不替应用决定），所以不透明/着色都由应用这里指定。
    if (!frameTest) Window::SetDefaultBackdrop(Backdrop::Acrylic, 0x80FFFFFF);
    ThemeManager::SetFollowSystem(true);   // 默认跟随系统深/浅色 + 系统强调色（启动时读一次 + 监听系统消息）
    MessageBox::SetLanguage(MessageBox::Lang::Chinese);
    DataEditController::SetLanguage(DataEditController::Lang::Chinese);
    RowBox::SetDefaultFitToAvailable(true);
    const wchar_t* kTitle = L"ZufyUI 自动化布局综合测试 " ZufyUI_VERSION_STRING;
    Window win;
    if (!win.Create(1000, 700, kTitle)) {
    // 注意：这是"窗口创建失败"的错误路径 —— 库的 MessageBox 依赖 ZufyUI 框架（D2D/DComp/Window），
    //   此刻窗口都没起来，只能用系统 MessageBox；其余 15 处已全部换成库自带弹窗。
        MessageBoxW(nullptr, L"窗口创建失败", L"错误", MB_ICONERROR);
        return 1;
    }
    // Demo 全局启用新的呈现机制：内容表面安全局部重画 + 无变化帧跳过。
    // Acrylic 背景是独立视觉层，显式允许其前景内容表面使用 partial。
    {
        Window::PresentDamagePolicy presentPolicy;
        presentPolicy.mode = Window::PresentDamageMode::PartialWhenSafe;
        presentPolicy.allowAcrylicContentPartial = true;
        win.SetPresentDamagePolicy(presentPolicy);
        win.ResetPresentDamageStats();
    }

    // 主窗口使用自定义标题栏（拖动标题栏移动窗口，右上角三件套与原生一致）
    win.SetResizable(true);
    auto titleBar = std::make_shared<DefaultTitleBar>();
    titleBar->SetTitle(kTitle);
    titleBar->SetIcon(appIcon);   // 自定义标题栏图标也来自同一个 appIcon
    titleBar->SetHeight(34);
    win.SetCustomTitleBar(titleBar);
    win.AddKeyHandler([w = &win](int vk) {
        if (vk == VK_F11) { w->ToggleFullscreen(); return true; }
        if (vk == VK_ESCAPE && w->IsFullscreen()) { w->ExitFullscreen(); return true; }
        return false;
    });

    // 创建全局右键菜单（与信号无关）
    auto globalMenu = std::make_shared<Menu>();
    globalMenu->AddItem(L"显示信息", []() {
        ZuiInfo(L"提示", L"这是全局右键菜单");
        });
    globalMenu->AddSeparator();

    auto subMenu = std::make_shared<Menu>();
    subMenu->AddItem(L"子项1", []() { ZuiInfo(L"提示", L"点击了子项1"); });
    subMenu->AddItem(L"子项2", []() { ZuiInfo(L"提示", L"点击了子项2"); });
    globalMenu->AddSubmenu(L"更多操作", subMenu);
    globalMenu->AddSeparator();
    globalMenu->AddItem(L"关于", []() {
        ZuiInfo(L"关于", L"ZufyUI 综合测试程序 v1.0");
        });
    win.SetContextMenu(globalMenu);


    // 获取默认根布局（ColumnBox）
    auto root = win.GetRootColumnBox();
    if (!root) return 1;
    root->SetSpacing(0);

    // 主水平布局：左侧导航 + 右侧内容
    auto mainRow = std::make_shared<RowBox>();
    mainRow->SetSpacing(12);
    mainRow->SetFillHeight(true);
    mainRow->SetFillWidth(true);
    root->AddChild(mainRow);

    // 左侧 Shell：品牌、页面搜索、分组入口。内容页仍由同一个 ListView
    // 的源索引驱动，因此现有页面跳转、菜单和状态栏逻辑不需要改。
    auto sidebar = std::make_shared<ColumnBox>();
    sidebar->SetWidth(196);
    sidebar->SetFillHeight(true);
    sidebar->SetSpacing(10);
    sidebar->SetMargin(Thickness(14, 12, 8, 10));

    auto brandRow = std::make_shared<RowBox>();
    brandRow->SetSpacing(10);
    brandRow->SetCrossAlign(LayoutAlignment::Center);
    auto brand = std::make_shared<Label>(L"ZufyUI");
    brand->SetImage(appIcon);
    brand->SetIconSize(28.0f, 28.0f);
    brand->SetIconSpacing(10.0f);
    brand->SetFontSize(22.0f);
    brand->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
    brand->SetAlignment(Label::HAlign::Left, Label::VAlign::Center);
    brandRow->AddChild(brand);
    sidebar->AddChild(brandRow);

    auto brandCaption = std::make_shared<Label>(L"控件展厅  ·  " ZufyUI_VERSION_STRING);
    brandCaption->SetFontSize(12.0f);
    sidebar->AddChild(brandCaption);

    auto search = std::make_shared<TextBox>();
    search->SetPlaceholder(L"搜索页面…");
    search->SetHeight(34.0f);
    search->SetFillWidth(true);
    sidebar->AddChild(search);

    auto navCaption = std::make_shared<Label>(L"按领域浏览");
    navCaption->SetFontSize(12.0f);
    navCaption->SetMargin(Thickness(2, 2, 0, 0));
    sidebar->AddChild(navCaption);

    // 左侧导航：使用 ListView 按钮模式
    auto navList = std::make_shared<ListView>();
    navList->SetFillWidth(true);
    navList->SetFillHeight(true);
    navList->SetButtonMode(true);
    navList->AddStyleClass(L"navigation");
    navList->SetButtonSpacing(3.0f);
    navList->SetItemHeight(34.0f);
    struct NavItem { const wchar_t* title; Icon icon; };
    const NavItem navItems[] = {
        { L"首页", Icon::Home },
        { L"基础控件", Icon::Edit },
        { L"输入与滚动", Icon::View },
        { L"嵌套与联动", Icon::Folder },
        { L"列表视图", Icon::AllApps },
        { L"表格视图", Icon::View },
        { L"树形视图", Icon::Folder },
        { L"树形增强", Icon::Settings },
        { L"图像", Icon::Image },
        { L"多窗口", Icon::Copy },
        { L"窗口属性", Icon::Settings },
        { L"页签与单选", Icon::Edit },
        { L"进度与分割", Icon::View },
        { L"多行文本", Icon::File },
        { L"条形图", Icon::View },
        { L"折线图", Icon::View },
        { L"饼图", Icon::View },
        { L"拖放", Icon::Share },
        { L"设置卡片", Icon::Settings },
        { L"主题", Icon::Favorite },
        { L"DSL", Icon::Edit },
        { L"环境组合", Icon::Warning },
        { L"原生HWND", Icon::GlobalNav },
        { L"抽屉", Icon::Folder },
        { L"布局实验室", Icon::View },
        { L"弹窗与浮层", Icon::Info },
        { L"右键菜单行", Icon::More },
        { L"日期时间选择", Icon::Calendar },
        { L"扩展控件验收", Icon::AllApps },
        { L"全控件总览", Icon::AllApps },
    };
    static_assert(sizeof(navItems) / sizeof(navItems[0]) == kPageCount,
        "Navigation must mirror every PageHost index");
    struct NavGroup { const wchar_t* title; int first; int last; };
    const NavGroup navGroups[] = {
        { L"开始", 0, 0 },
        { L"基础与输入", 1, 3 },
        { L"数据与集合", 4, 7 },
        { L"视觉与桌面", 8, 10 },
        { L"组合与文档", 11, 13 },
        { L"图表与交互", 14, 17 },
        { L"设置与主题", 18, 20 },
        { L"系统与兼容", 21, 23 },
        { L"布局与诊断", 24, 27 },
        { L"扩展与总览", 28, 29 },
    };
    std::vector<int> navPageRows(kPageCount, -1);
    std::vector<int> navRowToPage;
    for (const auto& group : navGroups) {
        const int headerRow = navList->GetItemCount();
        auto header = std::make_shared<Label>(group.title);
        header->SetIcon(Icon::ChevronDown, 10.0f);
        header->SetIconSpacing(6.0f);
        header->SetFontSize(11.0f);
        header->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        header->SetPadding(Thickness(5, 0, 4, 0));
        navList->AddItem(group.title);
        navList->SetItem(headerRow, header);
        navList->SetItemHeightAt(headerRow, 27.0f);
        navList->SetItemDisabled(headerRow, true);
        navRowToPage.push_back(-1);
        for (int page = group.first; page <= group.last; ++page) {
            const auto& item = navItems[page];
            auto label = std::make_shared<Label>(item.title);
            label->SetIcon(item.icon, 16.0f);
            label->SetIconSpacing(9.0f);
            label->SetPadding(Thickness(12, 0, 4, 0));
            const int row = navList->GetItemCount();
            navList->AddItem(item.title);
            navList->SetItem(row, label);
            navPageRows[(size_t)page] = row;
            navRowToPage.push_back(page);
        }
    }
    navList->SetSelectedIndex(navPageRows[0]);
    search->Connect(search->TextChanged, [navList, navRowToPage](const std::wstring& text) {
        if (text.empty()) {
            navList->ClearFilter();
            return;
        }
        navList->SetFilter([text, navRowToPage](int source) {
            if (source < 0 || source >= (int)navRowToPage.size()) return false;
            const int page = navRowToPage[(size_t)source];
            return page >= 0 && page < kPageCount && ContainsNoCase(kPageNames[page], text);
        });
    });
    sidebar->AddChild(navList);
    mainRow->AddChild(sidebar);

    // 右侧页面容器
    auto mainHost = std::make_shared<PageHost>();
    mainHost->SetTransitionDirection(PageHost::TransitionDirection::Left);
    mainHost->SetFillWidth(true);
    mainHost->SetFillHeight(true);
    mainRow->AddChild(mainHost);
    mainHost->SetUseCache(false);  // PageHost 本身也不应缓存
    // 页面槽位一次性建立，保证导航索引/转场顺序稳定；内容由首次访问对应的 builder 构造。
    std::vector<std::shared_ptr<Page>> demoPages;
    std::vector<std::function<void()>> demoPageBuilders(kPageCount);
    std::vector<bool> demoPageBuilt(kPageCount, false);
    demoPages.reserve(kPageCount);
    for (int i = 0; i < kPageCount; ++i) {
        auto page = std::make_shared<Page>();
        page->SetAutomationId(L"Demo.Page." + std::to_wstring(i));
        demoPages.push_back(page);
        mainHost->AddPage(page);
    }
    auto ensureDemoPage = [&](int index) {
        if (index < 0 || index >= kPageCount || demoPageBuilt[(size_t)index]) return;
        demoPageBuilt[(size_t)index] = true;
        if (demoPageBuilders[(size_t)index]) demoPageBuilders[(size_t)index]();
    };
    // ---------- 底部状态栏：实时反映窗口/内容状态（切主题/背景/页面/激活/设备丢失都会变）----------
    auto status = std::make_shared<DemoStatus>();
    {
        auto statusBar = std::make_shared<StatusBar>();
        statusBar->AddPanel(L"页面: 首页");            // 0
        statusBar->AddPanel(L"主题: -");               // 1
        statusBar->AddPanel(L"背景: -");               // 2
        statusBar->AddPanel(L"DPI -");                 // 3
        statusBar->AddPanel(L"渲染: -");                // 4
        statusBar->AddPanel(Icon::Home, L"就绪", true); // 5（右对齐）
        status->sb = statusBar.get();
        status->win = &win;
        win.SetStatusBar(statusBar);
        status->Refresh();

        // 主题变化（无论来自菜单、主题页还是跟随系统）→ 刷新。
        //   注册返回 RAII 句柄：存成 static 让它在整个程序生命周期内有效（局部丢弃 = 立即自动断开）。
        static auto demoStatusThemeHook = ThemeManager::RegisterHook([status](const Theme&) { status->Refresh(); });
        // 窗口状态信号 → 刷新第 5 个面板（"窗口某些状态变化时也跟着变"）
        win.Activated.connect([status]() { status->state = L"活动"; status->Refresh(); });
        win.Deactivated.connect([status]() { status->state = L"非活动"; status->Refresh(); });
        win.SizeChanged.connect([status](float, float) { status->Refresh(); });
        win.DpiChanged.connect([status](float) { status->Refresh(); });
        win.DeviceLost.connect([status]() { status->state = L"D3D 设备丢失"; status->Refresh(); });
        win.RenderingError.connect([status](HRESULT hr) {
            wchar_t b[64]; swprintf(b, 64, L"渲染错误 0x%08X", (unsigned)hr);
            status->state = b; status->Refresh(); });
        win.BackdropUnsupported.connect([status]() { status->state = L"当前系统不支持该背景层"; status->Refresh(); });
        win.ThumbButtonClicked.connect([status](Window::ThumbButtonId id) {
            status->state = L"缩略图按钮 #" + std::to_wstring((int)id); status->Refresh(); });
        // 页面切换（左栏 / 首页卡片 / 菜单共用同一条通道）→ 刷新"页面"面板
        navList->Connect(navList->SelectionChanged, [status, navRowToPage](int row) {
            const int page = (row >= 0 && row < (int)navRowToPage.size()) ? navRowToPage[(size_t)row] : -1;
            if (page >= 0 && page < kPageCount) status->page = kPageNames[page];
            status->Refresh(); });
    }

    // ---------- 顶部菜单栏：尽量"能干活"（切主题/背景/尺寸/帧率/页面跳转/窗口开关）----------
    auto menuBar = std::make_shared<MenuBar>();
    {
        auto mFile = std::make_shared<Menu>();
        mFile->AddItem(L"新建", []() { ZuiInfo(L"文件", L"新建（演示项）"); });
        mFile->AddItem(L"打开…", []() { ZuiInfo(L"文件", L"打开（演示项）"); });
        mFile->AddItem(L"保存", []() { ZuiInfo(L"文件", L"保存（演示项）"); });
        mFile->AddSeparator();
        mFile->AddItem(L"退出", [&win]() { if (win.GetHwnd()) PostMessageW(win.GetHwnd(), WM_CLOSE, 0, 0); });
        menuBar->AddMenu(L"文件(F)", mFile);

        auto mEdit = std::make_shared<Menu>();
        mEdit->AddItem(L"撤销", []() { ZuiInfo(L"编辑", L"撤销（未接编辑器，仅演示菜单项）"); });
        mEdit->AddItem(L"重做", []() { ZuiInfo(L"编辑", L"重做（未接编辑器，仅演示菜单项）"); });
        mEdit->AddSeparator();
        mEdit->AddItem(L"复制", []() { ZuiInfo(L"编辑", L"复制（演示项）"); });
        mEdit->AddItem(L"粘贴", []() { ZuiInfo(L"编辑", L"粘贴（演示项）"); });
        menuBar->AddMenu(L"编辑(E)", mEdit);

        // 视图：内容联动的核心菜单（页面跳转 / 背景层 / 尺寸 / 帧率 / 窗口开关）
        auto mView = std::make_shared<Menu>();
        mView->AddCheckItemCb(L"显示状态栏", true, [status](bool on) {
            if (auto sb = status->win->GetStatusBar()) sb->SetVisible(on);
            status->state = on ? L"状态栏: 显示" : L"状态栏: 隐藏"; status->Refresh(); });
        mView->AddCheckItemCb(L"自定义标题栏", true, [&win, titleBar, status](bool on) {
            win.SetCustomTitleBar(on ? std::static_pointer_cast<UIElement>(titleBar) : nullptr);
            status->state = on ? L"自定义标题栏: 开" : L"自定义标题栏: 关"; status->Refresh(); });
        mView->AddCheckItemCb(L"可调整大小", true, [&win, status](bool on) {
            win.SetResizable(on); status->state = on ? L"可调整大小: 开" : L"可调整大小: 关"; status->Refresh(); });
        mView->AddSeparator();
        {
            auto mPages = std::make_shared<Menu>();
            for (int i = 0; i < kPageCount; ++i)
                mPages->AddItem(kPageNames[i], [navList, row = navPageRows[(size_t)i]]() { navList->SetSelectedIndex(row); });
            mView->AddSubmenu(L"跳转到页面", mPages);
        }
        {
            auto mBd = std::make_shared<Menu>();
            mBd->AddItem(L"无背景", [status]() { status->win->SetBackdrop(Backdrop::None); status->Refresh(); });
            mBd->AddItem(L"亚克力", [status]() { status->win->SetBackdrop(Backdrop::Acrylic); status->Refresh(); });
            mBd->AddItem(L"云母", [status]() { status->win->SetBackdrop(Backdrop::Mica); status->Refresh(); });
            mView->AddSubmenu(L"背景层", mBd);
        }
        {
            auto mSize = std::make_shared<Menu>();
            mSize->AddItem(L"800 × 600（最小）", [&win]( ) { win.SetSize(800, 600); });
            mSize->AddItem(L"1024 × 768", [&win]() { win.SetSize(1024, 768); });
            mSize->AddItem(L"1280 × 720", [&win]() { win.SetSize(1280, 720); });
            mView->AddSubmenu(L"窗口尺寸", mSize);
        }
        {
            auto mFps = std::make_shared<Menu>();
            mFps->AddItem(L"不限制（跟随显示器）", [&win]() { win.SetFrameRateLimit(0); });
            mFps->AddItem(L"60 FPS", [&win]() { win.SetFrameRateLimit(60); });
            mFps->AddItem(L"120 FPS", [&win]() { win.SetFrameRateLimit(120); });
            mView->AddSubmenu(L"帧率上限", mFps);
        }
        mView->AddCheckItemCb(L"暂停演示动画", false, [&win, status](bool on) {
            win.SetAnimationsPaused(on);
            status->state = on ? L"演示动画已暂停" : L"演示动画已恢复";
            status->Refresh();
        });
        menuBar->AddMenu(L"视图(V)", mView);

        // 主题
        auto mTheme = std::make_shared<Menu>();
        mTheme->AddCheckItemCb(L"跟随系统主题", true, [](bool on) { ThemeManager::SetFollowSystem(on); });
        mTheme->AddSeparator();
        mTheme->AddItem(L"浅色", []() { ThemeManager::SetLightAppTheme(); });
        mTheme->AddItem(L"深色", []() { ThemeManager::SetDarkAppTheme(); });
        mTheme->AddItem(L"高对比度", []() { ThemeManager::SetAppTheme(Theme::HighContrast()); });
        mTheme->AddSeparator();
        mTheme->AddItem(L"模拟系统: 深色", []() { ThemeManager::DebugForceSystemTheme(true, true, false); });
        mTheme->AddItem(L"模拟系统: 高对比度", []() { ThemeManager::DebugForceSystemTheme(true, false, true); });
        mTheme->AddItem(L"关闭模拟", []() { ThemeManager::DebugForceSystemTheme(false, false, false); });
        menuBar->AddMenu(L"主题(T)", mTheme);

        // 工具：调试通道（与"多窗口"页的调试按钮同源）
        auto mTools = std::make_shared<Menu>();
        mTools->AddCheckItemCb(L"调试通道", false, [](bool on) { ZufyUI::SetDebugEnabled(on); });
        mTools->AddItem(L"导出元素树", [&win]() {
            std::wstring t = detail::DumpWindowTree(&win);
            ZufyUI_DEBUG_LOG_W(t.c_str());
            ZuiInfo(L"工具", L"元素树已导出到调试输出（" + std::to_wstring(t.size()) + L" 字符）"); });
        mTools->AddItem(L"导出帧统计", [&win]() {
            ZufyUI::SetDebugEnabled(true);
            ZuiInfo(L"工具", detail::DumpFrameStats(&win)); });
        menuBar->AddMenu(L"工具(O)", mTools);

        auto mHelp = std::make_shared<Menu>();
        mHelp->AddItem(L"关于 ZufyUI", []() { ZuiInfo(L"关于", L"ZufyUI 综合测试程序 v1.0"); });
        mHelp->AddItem(L"菜单键盘操作", []() { ZuiInfo(L"帮助", L"Alt / F10 打开菜单，方向键选择，Enter 执行，Esc 关闭。"); });
        menuBar->AddMenu(L"帮助(H)", mHelp);
    }
    win.SetMenuBar(menuBar);


    // ---------- 首页：分类展厅 ----------
    demoPageBuilders[0] = [&]() {
    auto pageHome = demoPages[0];
    {
        using namespace ::ZufyUI::dsl;
        auto go = [navList, search, navPageRows](int index) {
            search->SetText(L"");
            if (index >= 0 && index < kPageCount) navList->SetSelectedIndex(navPageRows[(size_t)index]);
        };

        auto body = ZCol().spacing(18.0f);
        body->SetFillWidth(true);

        auto heading = std::make_shared<RowBox>();
        heading->SetSpacing(12.0f);
        heading->SetCrossAlign(LayoutAlignment::Center);
        auto title = std::make_shared<Label>(L"控件展厅");
        title->SetFontSize(30.0f);
        title->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        title->SetAlignment(Label::HAlign::Left, Label::VAlign::Center);
        heading->AddChild(title);
        body->AddChild(heading);

        auto subtitle = std::make_shared<Label>(
            L"从真实控件开始，统一验证布局、交互、主题与亚克力材质。");
        subtitle->SetFontSize(14.0f);
        body->AddChild(subtitle);

        AddSection(body, L"快速开始");
        auto quickActions = std::make_shared<RowBox>();
        quickActions->SetSpacing(8.0f);
        auto allControls = std::make_shared<Button>(L"浏览全部控件");
        allControls->SetWidth(132.0f);
        allControls->SetAutoSizeToText(false);
        allControls->Clicked.connect([go]() { go(kPageCount - 1); });
        quickActions->AddChild(allControls);
        auto themeButton = std::make_shared<Button>(L"主题与材质");
        themeButton->SetWidth(116.0f);
        themeButton->SetAutoSizeToText(false);
        themeButton->Clicked.connect([go]() { go(19); });
        quickActions->AddChild(themeButton);
        auto dataButton = std::make_shared<Button>(L"数据视图");
        dataButton->SetWidth(104.0f);
        dataButton->SetAutoSizeToText(false);
        dataButton->Clicked.connect([go]() { go(4); });
        quickActions->AddChild(dataButton);
        body->AddChild(quickActions);

        auto gettingStarted = std::make_shared<GridLayout>();
        gettingStarted->SetFillWidth(true);
        gettingStarted->SetColumnCount(2);
        gettingStarted->SetRowCount(1);
        gettingStarted->SetSpacing(12.0f, 0.0f);
        gettingStarted->SetColumnStretch(0, 1.0f);
        gettingStarted->SetColumnStretch(1, 1.0f);

        auto codeCard = std::make_shared<Card>();
        codeCard->SetFillWidth(true);
        codeCard->SetPadding(16.0f);
        auto codeColumn = std::make_shared<ColumnBox>();
        codeColumn->SetSpacing(6.0f);
        auto codeHeading = std::make_shared<Label>(L"三行启动窗口");
        codeHeading->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        codeColumn->AddChild(codeHeading);
        auto codeText = std::make_shared<TextEdit>();
        codeText->SetHeight(82.0f);
        codeText->SetFillWidth(true);
        codeText->SetReadOnly(true);
        codeText->SetShowLineNumbers(false);
        codeText->SetWrapMode(TextEdit::WrapMode::NoWrap);
        FontSpec codeFont;
        codeFont.familyName = L"Consolas";
        codeFont.size = 12.0f;
        codeText->SetBaseFont(codeFont);
        codeText->SetPlainText(
            L"Window win;\nwin.Create(1000, 700, L\"My App\");\nwin.Run();");
        codeColumn->AddChild(codeText);
        auto copyCode = std::make_shared<Button>(L"复制示例");
        copyCode->SetWidth(96.0f);
        copyCode->SetHeight(30.0f);
        copyCode->SetAutoSizeToText(false);
        auto copyStatus = std::make_shared<Label>();
        copyStatus->SetFontSize(12.0f);
        copyCode->Clicked.connect([&win, copyStatus]() {
            const bool copied = CopyTextToClipboard(win.GetHwnd(),
                L"Window win;\nwin.Create(1000, 700, L\"My App\");\nwin.Run();");
            copyStatus->SetText(copied ? L"代码已复制。" : L"无法访问剪贴板。");
        });
        auto codeAction = std::make_shared<RowBox>();
        codeAction->AddChild(copyCode);
        codeColumn->AddChild(codeAction);
        codeColumn->AddChild(copyStatus);
        codeCard->SetLayout(codeColumn);
        gettingStarted->AddChild(codeCard, 0, 0);

        auto usageCard = std::make_shared<Card>();
        usageCard->SetFillWidth(true);
        usageCard->SetPadding(16.0f);
        auto usageColumn = std::make_shared<ColumnBox>();
        usageColumn->SetSpacing(6.0f);
        auto usageHeading = std::make_shared<Label>(L"从这里开始");
        usageHeading->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        usageColumn->AddChild(usageHeading);
        usageColumn->AddChild(std::make_shared<Label>(L"1. 基础控件：确认交互与状态"));
        usageColumn->AddChild(std::make_shared<Label>(L"2. 数据视图：查看虚拟化与大列表"));
        usageColumn->AddChild(std::make_shared<Label>(L"3. 主题：比较 Fluent 与自定义 Provider"));
        usageColumn->AddChild(std::make_shared<Label>(L"快捷键：F10 菜单 · Esc 关闭弹层"));
        usageCard->SetLayout(usageColumn);
        gettingStarted->AddChild(usageCard, 0, 1);
        body->AddChild(gettingStarted);

        AddSection(body, L"交互体验");
        auto playground = std::make_shared<Card>();
        playground->SetPadding(22.0f);
        playground->SetShadow(true);
        auto playgroundRow = std::make_shared<GridLayout>();
        playgroundRow->SetFillWidth(true);
        playgroundRow->SetColumnCount(2);
        playgroundRow->SetRowCount(1);
        playgroundRow->SetSpacing(16.0f, 0.0f);
        playgroundRow->SetColumnStretch(0, 1.0f);
        playgroundRow->SetColumnStretch(1, 1.0f);

        auto form = std::make_shared<ColumnBox>();
        form->SetSpacing(9.0f);
        form->SetFillWidth(true);
        auto playgroundTitle = std::make_shared<Label>(L"立即体验");
        playgroundTitle->SetFontSize(20.0f);
        playgroundTitle->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        form->AddChild(playgroundTitle);
        auto inputLabel = std::make_shared<Label>(L"项目名称");
        inputLabel->SetFontSize(13.0f);
        form->AddChild(inputLabel);
        auto projectName = std::make_shared<TextBox>();
        projectName->SetText(L"我的桌面应用");
        projectName->SetPlaceholder(L"给你的应用起个名字");
        projectName->SetHeight(36.0f);
        projectName->SetFillWidth(true);
        form->AddChild(projectName);
        auto previewButtons = std::make_shared<RowBox>();
        previewButtons->SetSpacing(8.0f);
        auto applyPreview = std::make_shared<Button>(L"应用预览");
        applyPreview->SetWidth(104.0f);
        applyPreview->SetAutoSizeToText(false);
        previewButtons->AddChild(applyPreview);
        auto resetPreview = std::make_shared<Button>(L"重置");
        resetPreview->SetWidth(72.0f);
        resetPreview->SetAutoSizeToText(false);
        previewButtons->AddChild(resetPreview);
        form->AddChild(previewButtons);
        auto feedback = std::make_shared<Label>(L"准备好了，试着修改名称。");
        feedback->SetFontSize(12.0f);
        form->AddChild(feedback);
        playgroundRow->AddChild(form, 0, 0);

        auto preview = std::make_shared<ColumnBox>();
        preview->SetFillWidth(true);
        preview->SetSpacing(9.0f);
        auto previewTitle = std::make_shared<Label>(L"实时状态");
        previewTitle->SetFontSize(15.0f);
        previewTitle->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        preview->AddChild(previewTitle);
        auto enabledRow = std::make_shared<RowBox>();
        enabledRow->SetSpacing(10.0f);
        enabledRow->SetCrossAlign(LayoutAlignment::Center);
        auto enabled = std::make_shared<ToggleSwitch>(true);
        enabledRow->AddChild(enabled);
        auto enabledLabel = std::make_shared<Label>(L"允许应用预览");
        enabledRow->AddChild(enabledLabel);
        preview->AddChild(enabledRow);
        auto progressLabel = std::make_shared<Label>(L"预览进度 · 64%");
        progressLabel->SetFontSize(12.0f);
        preview->AddChild(progressLabel);
        auto slider = std::make_shared<Slider>();
        slider->SetRange(0.0f, 100.0f);
        slider->SetValue(64.0f);
        slider->SetFillWidth(true);
        preview->AddChild(slider);
        auto progress = std::make_shared<ProgressBar>();
        progress->SetValue(0.64f);
        progress->SetHeight(7.0f);
        progress->SetFillWidth(true);
        preview->AddChild(progress);
        playgroundRow->AddChild(preview, 0, 1);
        playground->SetLayout(playgroundRow);

        slider->Connect(slider->ValueChanged,
            [progressLabel, progress](float value) {
                progressLabel->SetText(L"预览进度 · " + std::to_wstring((int)value) + L"%");
                progress->SetValue(value / 100.0f);
            });
        enabled->Connect(enabled->Toggled, [applyPreview](bool on) {
            applyPreview->SetEnabled(on);
        });
        applyPreview->Clicked.connect([projectName, feedback]() {
            const auto text = projectName->GetText();
            feedback->SetText(text.empty() ? L"先输入项目名称。" : L"已应用：" + text);
        });
        resetPreview->Clicked.connect([projectName, feedback, slider, enabled]() {
            projectName->SetText(L"我的桌面应用");
            slider->SetValue(64.0f);
            enabled->SetOn(true);
            feedback->SetText(L"已恢复默认预览。");
        });
        body->AddChild(playground);

        AddSection(body, L"分类浏览");

        struct GalleryEntry {
            Icon icon;
            const wchar_t* title;
            const wchar_t* detail;
            int page;
        };
        const GalleryEntry entries[] = {
            { Icon::Edit,     L"基础与输入",   L"按钮、选择、开关、滑块、文本框与滚动容器。", 1 },
            { Icon::AllApps,  L"数据与集合",   L"列表、表格、树和设置行，包含真实虚拟化。",   4 },
            { Icon::View,     L"图表与可视化", L"条形、折线和饼图，覆盖缩放、平移与 Tooltip。", 14 },
            { Icon::Copy,     L"窗口与材质",   L"亚克力、云母、多窗口、标题栏与弹窗行为。",     10 },
            { Icon::Favorite, L"主题与样式",   L"Fluent、厂商渐变、Gallery Provider 与色卡。",  19 },
            { Icon::Home,     L"全部控件",     L"在一个真实页面中浏览并操作所有控件。",         29 },
        };
        std::vector<std::shared_ptr<Card>> galleryCards;
        for (int i = 0; i < (int)(sizeof(entries) / sizeof(entries[0])); ++i) {
            const auto& entry = entries[i];
            auto card = std::make_shared<Card>();
            card->SetPadding(16.0f);
            card->SetFillWidth(true);
            card->SetClickEnabled(true);
            card->Clicked.connect([go, page = entry.page]() { go(page); });
            auto content = std::make_shared<ColumnBox>();
            content->SetSpacing(6.0f);
            content->SetFillWidth(true);
            auto cardTitle = std::make_shared<Label>(entry.title);
            cardTitle->SetIcon(entry.icon, 18.0f);
            cardTitle->SetIconSpacing(9.0f);
            cardTitle->SetFontSize(15.0f);
            cardTitle->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            content->AddChild(cardTitle);
            auto detail = std::make_shared<Label>(entry.detail);
            detail->SetTextOverflow(Label::TextOverflow::Wrap);
            detail->SetFontSize(12.0f);
            content->AddChild(detail);
            auto hint = std::make_shared<Label>(L"点击打开");
            hint->SetIcon(Icon::ChevronRight, 12.0f);
            hint->SetIconSpacing(5.0f);
            hint->SetFontSize(12.0f);
            content->AddChild(hint);
            card->SetLayout(content);
            galleryCards.push_back(card);
        }
        for (int i = 0; i < (int)galleryCards.size(); i += 2) {
            auto row = std::make_shared<RowBox>();
            row->SetSpacing(12.0f);
            row->SetFillWidth(true);
            row->AddChild(galleryCards[(size_t)i]);
            if (i + 1 < (int)galleryCards.size())
                row->AddChild(galleryCards[(size_t)i + 1]);
            body->AddChild(row);
        }

        RenderDriver active = GetActiveRenderDriver();
        bool isWarp = (active == RenderDriver::WARP);
        std::wstring device = GetRenderDeviceName();
        std::wstring current = isWarp ? L"WARP（软件渲染）" : L"GPU（硬件渲染）";
        if (!device.empty()) current += L" — " + device;
        AddSection(body, L"运行环境");
        auto runtime = std::make_shared<Card>();
        runtime->SetPadding(16.0f);
        auto runtimeRow = std::make_shared<RowBox>();
        runtimeRow->SetSpacing(16.0f);
        runtimeRow->SetCrossAlign(LayoutAlignment::Center);
        auto runtimeText = std::make_shared<ColumnBox>();
        runtimeText->SetSpacing(4.0f);
        runtimeText->SetFillWidth(true);
        auto runtimeTitle = std::make_shared<Label>(L"当前运行环境");
        runtimeTitle->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        runtimeText->AddChild(runtimeTitle);
        runtimeText->AddChild(std::make_shared<Label>(current));
        runtimeText->AddChild(std::make_shared<Label>(
            L"切换渲染设备会重启当前进程；Acrylic / Mica 与代理设置仍可在窗口属性页调整。"));
        runtimeRow->AddChild(runtimeText);
        auto warpButton = std::make_shared<Button>(isWarp ? L"使用 GPU" : L"使用 WARP");
        warpButton->SetWidth(112.0f);
        warpButton->SetAutoSizeToText(false);
        warpButton->Clicked.connect([isWarp]() {
            if (!RestartWithRenderDriver(isWarp ? RenderDriver::Hardware : RenderDriver::WARP))
                ZuiInfo(L"切换渲染设备失败", L"无法重新启动命令式示例。");
        });
        runtimeRow->AddChild(warpButton);
        runtime->SetLayout(runtimeRow);
        body->AddChild(runtime);

        SetScrollablePage(pageHome, body.shared(), Thickness(20, 16, 20, 24));
    }
    };
    // ---------- 页面1：基础控件（DSL 重排）----------
    // 排版约定（后续页面沿用）：外层 Scroll 包一个 Col；页内按"功能小节"分组，
    // 每节一个标题 Label + 一行/多行控件；统一 spacing / margin；颜色一律交给主题，不显式设色。
    demoPageBuilders[1] = [&]() {
    auto page1 = demoPages[1];
    {
        using namespace ::ZufyUI::dsl;

        // 回显标签先建（后面各处 Connect 捕获）
        auto lblToggleState = ZLbl(L"开关状态：关").shared();
        auto lblCheckState = ZLbl(L"勾选框：已选").shared();
        auto lblCombo = ZLbl(L"当前选择：选项 A").shared();

        auto col = ZCol().spacing(8.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 1);


        AddSection(col, L"基础按钮");
        col->AddChild(ZRow(
            ZBtn(L"普通按钮12345678901234567890123456789012345678901234567890").tooltip(L"超长文本：测试省略与裁剪")
                .on<&Button::Clicked>([]() { ZuiInfo(L"提示", L"普通按钮被点击（超长文案按钮）"); }),
            ZBtn(L"彩色按钮").with(&Button::SetColors,
                Color::FromArgb(255, 180, 60, 60), Color::FromArgb(255, 200, 80, 80), Color::FromArgb(255, 160, 40, 40))
                .on<&Button::Clicked>([]() { ZuiInfo(L"提示", L"按钮2被点击"); }),
            ZBtn(L"禁用按钮").enabled(false).tooltip(L"该按钮已被禁用"),
            ZBtn(L"可切换按钮").with(&Button::SetCheckable, true).tooltip(L"可切换按钮：点击切换选中状态")
        ).spacing(8.0f).shared());

        AddSection(col, L"富文本、下拉菜单与 SplitButton");
        // 富文本按钮 + 右侧下拉（split button）
        {
            auto richRow = std::make_shared<RowBox>();
            richRow->SetSpacing(6.0f);
            richRow->AddChild(std::make_shared<Label>(L"富文本"));
            auto badge = std::make_shared<Label>(L"NEW");
            badge->SetTextColor(Color::FromArgb(255, 255, 255, 255));
            badge->SetBackgroundColor(Color::FromArgb(255, 210, 60, 60));
            badge->SetBackgroundCornerRadius(4.0f);
            badge->SetPadding(Thickness(5, 1, 5, 1));
            richRow->AddChild(badge);

            auto richBtn = std::make_shared<Button>(L"");
            richBtn->SetAutoSizeToText(false);
            richBtn->SetWidth(190.0f);
            richBtn->SetContent(richRow);

            auto writeOpen = std::make_shared<Button>(L"写回+点击开");
            writeOpen->SetDropWriteBack(true);
            writeOpen->SetDropOpenOnClick(true);
            writeOpen->SetDropItems({ L"选项 A", L"选项 B" });

            auto noWriteOpen = std::make_shared<Button>(L"不写回+点击开");
            noWriteOpen->SetDropWriteBack(false);
            noWriteOpen->SetDropOpenOnClick(true);
            noWriteOpen->SetDropItems({ L"选项 A", L"选项 B" });

            auto writeNoOpen = std::make_shared<Button>(L"写回+点击不开");
            writeNoOpen->SetDropWriteBack(true);
            writeNoOpen->SetDropOpenOnClick(false);
            writeNoOpen->SetDropItems({ L"选项 A", L"选项 B" });

            auto noWriteNoOpen = std::make_shared<Button>(L"不写回+点击不开");
            noWriteNoOpen->SetDropWriteBack(false);
            noWriteNoOpen->SetDropOpenOnClick(false);
            noWriteNoOpen->SetDropItems({ L"选项 A", L"选项 B" });

            auto dropStatus = std::make_shared<Label>(L"下拉事件：-");
            auto bindDrop = [dropStatus](std::shared_ptr<Button> b, const std::wstring& name) {
                b->Clicked.connect([dropStatus, name]() { dropStatus->SetText(L"按钮回调: " + name); });
                b->DropSelected.connect([dropStatus, name](int i) {
                    dropStatus->SetText(L"菜单选中: " + name + L" #" + std::to_wstring(i));
                });
            };
            bindDrop(writeOpen, L"写回+点击开");
            bindDrop(noWriteOpen, L"不写回+点击开");
            bindDrop(writeNoOpen, L"写回+点击不开");
            bindDrop(noWriteNoOpen, L"不写回+点击不开");

            auto buttonGrid = std::make_shared<GridLayout>();
            buttonGrid->SetColumnCount(2);
            buttonGrid->SetRowCount(3);
            buttonGrid->SetSpacing(8.0f, 8.0f);
            buttonGrid->SetColumnStretch(0, 1.0f);
            buttonGrid->SetColumnStretch(1, 1.0f);
            for (const auto& button : { richBtn, writeOpen, noWriteOpen, writeNoOpen, noWriteNoOpen }) {
                button->SetFillWidth(true);
                button->SetHeight(34.0f);
            }
            buttonGrid->AddChild(richBtn, 0, 0, 1, 2);
            buttonGrid->AddChild(writeOpen, 1, 0);
            buttonGrid->AddChild(noWriteOpen, 1, 1);
            buttonGrid->AddChild(writeNoOpen, 2, 0);
            buttonGrid->AddChild(noWriteNoOpen, 2, 1);
            col->AddChild(buttonGrid);
            col->AddChild(dropStatus);
            auto split = std::make_shared<SplitButton>(L"保存");
            split->SetDropItems({ L"另存为", L"导出副本", L"取消" });
            auto splitStatus = std::make_shared<Label>(L"SplitButton：主按钮点击，箭头只开菜单");
            split->Clicked.connect([splitStatus]() { splitStatus->SetText(L"SplitButton：主命令已执行"); });
            split->DropSelected.connect([splitStatus](int i) {
                splitStatus->SetText(L"SplitButton：菜单项 #" + std::to_wstring(i));
            });
            col->AddChild(ZRow(split, splitStatus).spacing(10.0f).shared());
        }

        AddSection(col, L"切换与勾选");
        col->AddChild(ZRow(
            ZToggle(false).on<&ToggleSwitch::Toggled>([lblToggleState](bool on) {
                lblToggleState->SetText(on ? L"开关状态：开" : L"开关状态：关"); }),
            lblToggleState,
            ZCheck(L"已选").checked(true).on<&CheckBox::Toggled>([lblCheckState](bool on) {
                lblCheckState->SetText(on ? L"勾选框：已选" : L"勾选框：未选"); }),
            ZCheck(L"选项二"),
            lblCheckState
        ).spacing(10.0f).shared());

        AddSection(col, L"滑块与进度");
        auto progress = ZProgress().value(0.4f).with(&ProgressBar::SetShowText, true).shared();
        col->AddChild(ZRow(
            // 与类同名的短工厂（Slider/Card/Page/Expander…）在本文件（using namespace ZufyUI）
            //   下裸用会 C2872；统一改用无歧义别名 ZSlider / ZCard / ZPage / ZExpander…
            ZSlider().width(240.0f).with(&::ZufyUI::Slider::SetRange, 0.0f, 1.0f).value(0.4f)
                     .with(&::ZufyUI::Slider::SetStep, 0.1f).with(&::ZufyUI::Slider::SetSnapToStep, true)
                     .on<&::ZufyUI::Slider::ValueChanged>([progress](float v) { progress->SetValue(v); }),
            progress
        ).spacing(12.0f).shared());
        auto range = std::make_shared<RangeSlider>(25.0f, 75.0f);
        range->SetFillWidth(true);
        range->SetWidth(240.0f);
        auto rangeLabel = std::make_shared<Label>(L"范围：25 – 75");
        range->RangeChanged.connect([rangeLabel](float low, float high) {
            rangeLabel->SetText(L"范围：" + std::to_wstring((int)std::round(low)) +
                L" – " + std::to_wstring((int)std::round(high)));
        });
        col->AddChild(ZRow(range, rangeLabel).spacing(10.0f).shared());

        AddSection(col, L"下拉框");
        auto combo1 = ZCombo().placeholder(L"请选择").with(&ComboBox::SetMaxVisibleItems, 5)
                            .items({ L"选项 A", L"选项 B", L"选项 C" }).shared();
        combo1->SetItemDisabled(1, true);
        {   // 捕获裸指针，避免 对象→信号→lambda→shared_ptr 的引用环
            ComboBox* raw = combo1.get();
            combo1->Connect(combo1->SelectionChanged, [lblCombo, raw](int) { lblCombo->SetText(L"当前选择：" + raw->GetSelectedText()); });
            combo1->Connect(combo1->DropDownOpened, []() {});
        }
        col->AddChild(ZRow(combo1, lblCombo).spacing(10.0f).shared());

        // 可编辑 + 输入过滤的下拉框
        auto filterCombo = ZCombo().items({ L"Apple", L"Banana", L"Cherry", L"Avocado", L"Blueberry" })
            .with(&ComboBox::SetEditable, true)
            .with(&ComboBox::SetFilterEnabled, true)
            .placeholder(L"输入过滤...").width(320.0f).shared();
        filterCombo->SetMaxPopupWidth(320.0f);
        col->AddChild(ZRow(
            ZLbl(L"可编辑过滤下拉"),
            filterCombo
        ).spacing(10.0f).shared());
        auto previewCombo = ZCombo().items({ L"键盘预览 A", L"键盘预览 B", L"键盘预览 C" })
            .shared();
        previewCombo->SetPreviewSelection(true);
        auto previewStatus = std::make_shared<Label>(L"预览模式：方向键预览，Enter 提交，Esc 取消");
        previewCombo->DropDownOpened.connect([previewStatus]() {
            previewStatus->SetText(L"预览模式：正在浏览候选项");
        });
        col->AddChild(ZRow(previewCombo, previewStatus).spacing(10.0f).shared());

        AddSection(col, L"卡片与阴影");
        auto cardShadow = ZCard().padding(12.0f)
                               .with(&::ZufyUI::Card::SetShadow, true)          // 阴影颜色不设 → 跟随主题
                               .with(&::ZufyUI::Card::SetShadowBlur, 12.0f)
                               .with(&::ZufyUI::Card::SetShadowOffset, 0.0f, 3.0f)
                               .with(&::ZufyUI::Card::SetShadowCornerRadius, 8.0f).shared();
        if (auto cardGrid = cardShadow->GetLayoutAs<GridLayout>()) cardGrid->AddChild(std::make_shared<Label>(L"带阴影的卡片"), 0, 0);
        // ColumnBox 会把没有显式宽度的子元素拉满可用宽度（横向拉伸不吃 hWeight），
        // 所以想让卡片按内容收窄，必须把它放进 Row。
        col->AddChild(ZRow(cardShadow).shared());

        SetScrollablePage(page1, col.shared());

        // （原页面1上的「新控件」——TabView / RadioGroup / ProgressRing / SplitView——已拆到
        //   单独一页「新控件」，便于二分定位"持续更新"来源；见下方 pageNew）
    }
    };

    // ---------- 页面2：输入与滚动（DSL 重排）----------
    // 颜色一律取自主题角色（不要硬编码）：显式设色会让该实例退出主题管理，深色主题下就不会再变。
    demoPageBuilders[2] = [&]() {
    auto page2 = demoPages[2];
    {
        using namespace ::ZufyUI::dsl;


        auto iconBtn = [](Icon ic, const std::wstring& t) {
            return ZBtn(t).apply([ic](Button& b) { b.SetIcon(ic); });   // apply：避开 SetIcon 重载导致的成员指针歧义
        };

        auto lblText = ZLbl(L"你输入的内容将显示在这里").minWidth(160.0f)   // 固定宽度 → 超出即省略
                           .with(&Label::SetTextOverflow, Label::TextOverflow::Ellipsis).shared();
        auto dlgResult = ZLbl(L"结果：（点下面按钮后显示在这里）").shared();
        auto dbgResult = ZLbl(L"（调试关闭）").shared();

        auto col = ZCol().spacing(8.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 2);


        AddSection(col, L"文本输入");
        auto textBox1 = ZTxt().placeholder(L"输入文本...").shared();
        textBox1->Connect(textBox1->TextChanged, [lblText](const std::wstring& t) {
            lblText->SetText(t.empty() ? L"你输入的内容将显示在这里" : L"输入：" + t); });
        auto numBox = ZNum().with(&NumberBox::SetRange, -100000000.0, 100000000.0)   // ±1 亿
                            .with(&NumberBox::SetStep, 100.0)                       // 每次上下调 100
                            .with(&NumberBox::SetDefaultValue, 5.0)                 // 非默认时右侧出现「清除 ×」
                            .placeholder(L"数字（仅数字；范围 ±1 亿；步进 100）").shared();
        {   // 实时校验（每次输入就判断，不用等失焦）：空 → 错误；114514 / 1919810 → 错误；其余正常
            NumberBox* raw = numBox.get();
            numBox->Connect(numBox->TextChanged, [raw](const std::wstring& s) {
                double v = 0.0; bool ok = !s.empty();
                if (ok) { wchar_t* end = nullptr; v = wcstod(s.c_str(), &end); ok = (end && *end == L'\0' && end != s.c_str()); }
                raw->SetError(!ok || v == 114514.0 || v == 1919810.0);
            });
        }
        col->AddChild(ZRow(textBox1, lblText).spacing(10.0f).shared());
        col->AddChild(ZRow(ZTxt().placeholder(L"密码").with(&TextBox::SetPasswordMode, true)
                                 .with(&TextBox::SetMaxLength, 16).width(200.0f),
                          numBox).spacing(10.0f).shared());

        AddSection(col, L"滚动容器（垂直滚动 30 项）");
        auto scrollContent = ZCol().spacing(6.0f);
        for (int i = 1; i <= 30; i++) scrollContent->AddChild(ZLbl(L"滚动条目 " + std::to_wstring(i)).shared());
        auto scrollView = ZScroll().height(150.0f)
                                 .with(&ScrollViewer::SetVerticalScrollEnabled, true)
                                 .with(&ScrollViewer::SetHorizontalScrollEnabled, true)
                                 .with(&ScrollViewer::SetVerticalScrollBarVisibility, ScrollViewer::ScrollBarVisibility::Always)
                                 .with(&ScrollViewer::SetContentMargin, Thickness(8, 8, 8, 8))
                                 .with(&ScrollViewer::SetContent, scrollContent.shared());

        col->AddChild(scrollView.shared());

        AddSection(col, L"TextBox 进阶：输入过滤 / 只读 / 密码显隐 / 占位色");
        auto filterBox = ZTxt().placeholder(L"仅数字").fillWidth(true)
                             .apply([](TextBox& t) { t.SetInputFilter([](wchar_t c) { return c >= L'0' && c <= L'9'; }); })
                             .with(&TextBox::SetAutomationId, L"filterBox").shared();   // 供外部工具/自动化定位
        filterBox->Connect(filterBox->ReturnPressed, [raw = filterBox.get()]() {
            ZuiInfo(L"回车", raw->GetText()); });
        auto filterCard = std::make_shared<Card>();
        filterCard->SetPadding(16.0f);
        auto filterColumn = std::make_shared<ColumnBox>();
        filterColumn->SetSpacing(10.0f);
        auto filterTitle = std::make_shared<Label>(L"输入行为");
        filterTitle->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        filterColumn->AddChild(filterTitle);
        auto filterGrid = std::make_shared<GridLayout>();
        filterGrid->SetColumnCount(2);
        filterGrid->SetRowCount(3);
        filterGrid->SetSpacing(12.0f, 10.0f);
        filterGrid->SetColumnStretch(0, 1.0f);
        filterGrid->SetColumnStretch(1, 1.0f);
        auto addField = [&](const std::wstring& caption,
                            const std::shared_ptr<UIElement>& field,
                            int row, int column) {
            auto group = std::make_shared<ColumnBox>();
            group->SetSpacing(5.0f);
            auto label = std::make_shared<Label>(caption);
            label->SetFontSize(12.0f);
            group->AddChild(label);
            group->AddChild(field);
            filterGrid->AddChild(group, row, column);
        };
        auto readOnlyBox = ZTxt(L"只读内容").with(&TextBox::SetReadOnly, true);
        readOnlyBox->SetFillWidth(true);
        auto passwordBox = ZTxt().placeholder(L"密码(可显)")
            .with(&TextBox::SetPasswordMode, true)
            .with(&TextBox::SetRevealPassword, true);
        passwordBox->SetFillWidth(true);
        auto coloredPlaceholder = ZTxt().placeholder(L"彩色占位")
            .with(&TextBox::SetPlaceholderColor, ThemeColor(ThemeRole::Danger));
        coloredPlaceholder->SetFillWidth(true);
        auto clearBox = ZTxt(L"点击右侧 × 清空")
            .with(&TextBox::SetClearButtonEnabled, true);
        clearBox->SetFillWidth(true);
        addField(L"仅允许数字", filterBox, 0, 0);
        addField(L"只读", readOnlyBox.shared(), 0, 1);
        addField(L"密码与显隐", passwordBox.shared(), 1, 0);
        addField(L"自定义占位色", coloredPlaceholder.shared(), 1, 1);
        addField(L"清除按钮", clearBox.shared(), 2, 0);
        filterColumn->AddChild(filterGrid);
        filterCard->SetLayout(filterColumn);
        col->AddChild(filterCard);

        AddSection(col, L"系统对话框：打开(可多选) / 文件夹 / 另存为 / 颜色（新版 IFileDialog + ChooseColor）");
        col->AddChild(dlgResult);
        auto setRes = [dlgResult](const std::wstring& s) { dlgResult->SetText(s); };
        col->AddChild(ZRow(
            iconBtn(Icon::Open, L"打开文件(多选)").on<&Button::Clicked>([w = &win, setRes]() {
                FileDialogOptions o;
                o.title = L"选择文件（可多选）";
                o.filters = { { L"图片", { L"*.png", L"*.jpg", L"*.jpeg", L"*.bmp", L"*.gif" } },
                              { L"文本", { L"*.txt", L"*.log" } } };
                auto files = FileDialog::OpenFiles(w->GetHwnd(), o);
                if (files.empty()) { setRes(L"打开文件：已取消"); return; }
                std::wstring s = L"打开文件：共 " + std::to_wstring(files.size()) + L" 个 → " + files.front();
                if (files.size() > 1) s += L" …";
                setRes(s);
            }),
            iconBtn(Icon::Folder, L"选文件夹(多选)").on<&Button::Clicked>([w = &win, setRes]() {
                FileDialogOptions o; o.title = L"选择文件夹（可多选）"; o.multiSelect = true;
                auto folders = FileDialog::PickFolders(w->GetHwnd(), o);
                if (folders.empty()) { setRes(L"选文件夹：已取消"); return; }
                setRes(L"选文件夹：共 " + std::to_wstring(folders.size()) + L" 个 → " + folders.front());
            }),
            iconBtn(Icon::Save, L"另存为").on<&Button::Clicked>([w = &win, setRes]() {
                FileDialogOptions o;
                o.title = L"另存为"; o.defaultFileName = L"output"; o.defaultExtension = L"txt";
                o.filters = { { L"文本", { L"*.txt" } } };
                auto path = FileDialog::SaveOne(w->GetHwnd(), o);
                setRes(path ? (L"另存为：" + *path) : L"另存为：已取消");
            }),
            iconBtn(Icon::Edit, L"选择颜色").on<&Button::Clicked>([w = &win, setRes, dlgResult]() {
                ColorDialog::Options co;
                co.custom = { Color(1, 0, 0, 1), Color(0, 1, 0, 1), Color(0, 0, 1, 1) };
                auto c = ColorDialog::Pick(w->GetHwnd(), Color(0.2f, 0.6f, 1.0f, 1.0f), co);
                if (!c) { setRes(L"颜色：已取消"); return; }
                wchar_t buf[96];
                swprintf(buf, 96, L"颜色：R=%d G=%d B=%d", (int)(c->r * 255 + 0.5f), (int)(c->g * 255 + 0.5f), (int)(c->b * 255 + 0.5f));
                dlgResult->SetTextColor(*c);   // 文字直接用所选颜色，直观
                setRes(buf);
            })
        ).spacing(8.0f).shared());

        AddSection(col, L"调试 / 无障碍（调试默认关；外部工具向 ZufyUI_DispatcherWindow 发 WM_COPYDATA）");
        col->AddChild(dbgResult);
        col->AddChild(ZRow(
            iconBtn(Icon::Settings, L"开/关调试通道").on<&Button::Clicked>([dbgResult]() {
                bool on = !ZufyUI::IsDebugEnabled();
                ZufyUI::SetDebugEnabled(on);
                dbgResult->SetText(on ? L"调试通道：已开启" : L"调试通道：已关闭");
            }),
            iconBtn(Icon::AllApps, L"导出元素树").on<&Button::Clicked>([w = &win, dbgResult]() {
                std::wstring t = detail::DumpWindowTree(w);
                dbgResult->SetText(L"元素树：" + std::to_wstring(t.size()) + L" 字符（已 OutputDebugString）");
                ZufyUI_DEBUG_LOG_W(t.c_str());
            }),
            iconBtn(Icon::View, L"导出帧统计").on<&Button::Clicked>([w = &win, dbgResult]() {
                ZufyUI::SetDebugEnabled(true);   // 采样需要开
                dbgResult->SetText(detail::DumpFrameStats(w));
            }),
            iconBtn(Icon::Edit, L"自动化:聚焦 filterBox").on<&Button::Clicked>([dbgResult]() {
                bool ok = detail::DebugFocusElement(L"filterBox");
                dbgResult->SetText(ok ? L"已聚焦 filterBox" : L"未找到 filterBox");
            })
        ).spacing(8.0f).shared());

        SetScrollablePage(page2, col.shared());
    }
    };

    // ---------- 页面3：嵌套与联动（DSL 重排）----------
    // 三个嵌套子页各自用 DSL 独立构建，子页内容用 SetLayout(ZCol(...)) 直接给，不再走 GetLayoutAs<GridLayout>()。
    demoPageBuilders[3] = [&]() {
    auto page3 = demoPages[3];
    {
        using namespace ::ZufyUI::dsl;



        // ---- 子页 A：滑块 ↔ 进度条 ----
        auto sliderA = ZSlider().with(&::ZufyUI::Slider::SetRange, 0.0f, 100.0f).value(50.0f).fillWidth(true);
        auto progressA = ZProgress().value(0.5f).fillWidth(true);
        sliderA.on<&::ZufyUI::Slider::ValueChanged>([progressA](float v) { progressA->SetValue(v / 100.0f); });
        auto nestedPageA = ZPage();
        nestedPageA->SetLayout(ZCol().spacing(8.0f).margin(Thickness(12, 12, 12, 12))
            .add(ZLbl(L"嵌套 A：滑块控制进度条"))
            .add(ZRow(sliderA, progressA).spacing(10.0f).shared())
            .add(ZBtn(L"重置为 50%").on<&Button::Clicked>([sliderA]() { sliderA->SetValue(50.0f); }))
            .shared());

        // ---- 子页 B：下拉框 ↔ 标签颜色（颜色取主题角色，不硬编码）----
        auto displayLabel = ZLbl(L"当前颜色：红色").textColor(ThemeColor(ThemeRole::Danger)).shared();
        auto comboB = ZCombo().items({ L"红色", L"绿色", L"蓝色" }).shared();
        comboB->Connect(comboB->SelectionChanged, [displayLabel, raw = comboB.get()](int) {
            std::wstring name = raw->GetSelectedText();
            displayLabel->SetText(L"当前颜色：" + name);
            displayLabel->SetTextColor(name == L"红色" ? ThemeColor(ThemeRole::Danger)
                                     : name == L"绿色" ? ThemeColor(ThemeRole::Success)
                                                       : ThemeColor(ThemeRole::Accent));
        });
        auto nestedPageB = ZPage();
        nestedPageB->SetLayout(ZCol().spacing(8.0f).margin(Thickness(12, 12, 12, 12))
            .add(ZLbl(L"嵌套 B：下拉框控制标签"))
            .add(ZRow(comboB, displayLabel).spacing(10.0f).shared())
            .add(ZBtn(L"重置选择").on<&Button::Clicked>([comboB]() { comboB->SetSelectedIndex(0); }))
            .shared());

        // ---- 子页 C：密集交叉测试（4 列 × 5 行，下拉框/按钮/滑块/进度/开关混合）----
        auto clickA = []() { ZuiInfo(L"提示", L"按钮A被点击"); };
        auto clickB = []() { ZuiInfo(L"提示", L"按钮B被点击"); };
        auto clickC = []() { ZuiInfo(L"提示", L"按钮C被点击"); };
        auto clickD = []() { ZuiInfo(L"提示", L"按钮D被点击"); };
        auto nestedPageC = ZPage();
        nestedPageC->SetLayout(ZScroll().fill(true).margin(Thickness(8, 8, 8, 8)).with(&ScrollViewer::SetContent,
            ZGrid(
                ZCell(0, 0, ZLbl(L"密集交叉测试：多个下拉框与控件混合"), 1, 4),
                ZCell(1, 0, ZCombo().items({ L"选项1-A", L"选项1-B", L"选项1-C" })),
                ZCell(1, 1, ZBtn(L"按钮A").on<&Button::Clicked>(clickA)),
                ZCell(1, 2, ZCombo().items({ L"选项2-A", L"选项2-B", L"选项2-C" })),
                ZCell(1, 3, ZLbl(L"状态1")),
                ZCell(2, 0, ZLbl(L"固定文本")),
                ZCell(2, 1, ZCombo().items({ L"选项3-A", L"选项3-B", L"选项3-C" })),
                ZCell(2, 2, ZSlider().with(&::ZufyUI::Slider::SetRange, 0.0f, 100.0f).value(50.0f)),
                ZCell(2, 3, ZBtn(L"按钮B").on<&Button::Clicked>(clickB)),
                ZCell(3, 0, ZProgress().value(0.7f)),
                ZCell(3, 1, ZCombo().items({ L"选项4-A", L"选项4-B", L"选项4-C" })),
                ZCell(3, 2, ZBtn(L"按钮C").on<&Button::Clicked>(clickC)),
                ZCell(3, 3, ZCombo().items({ L"选项5-A", L"选项5-B", L"选项5-C" })),
                ZCell(4, 0, ZToggle(false)),
                ZCell(4, 1, ZLbl(L"开关")),
                // 故意超长选项：测下拉展开后的滚动
                ZCell(4, 2, ZCombo().items({ L"选项6-A", L"选项6-B", L"选项6-C", L"选项6-D", L"选项6-E", L"选项6-F",
                                           L"选项6-G", L"选项6-H", L"选项6-I", L"选项6-J", L"选项6-K", L"选项6-L" })),
                ZCell(4, 3, ZBtn(L"按钮D").on<&Button::Clicked>(clickD))
            ).spacing(6.0f, 6.0f).fillWidth(true).shared()).shared());

        auto nestedHost = ZPages()
            .with(&PageHost::SetTransitionDirection, PageHost::TransitionDirection::Up)
            .height(300.0f).fillWidth(true);
        nestedHost->AddPage(nestedPageA.shared());
        nestedHost->AddPage(nestedPageB.shared());
        nestedHost->AddPage(nestedPageC.shared());

        auto nestedStatus = ZLbl(L"当前子页：A · 滑块驱动进度").shared();
        // 嵌套页切换：按相对位置设置左右方向
        auto navigateNested = [host = nestedHost.shared(), nestedStatus](int target) {
            int cur = host->GetCurrentIndex();
            if (target > cur) host->SetTransitionDirection(PageHost::TransitionDirection::Left);
            else if (target < cur) host->SetTransitionDirection(PageHost::TransitionDirection::Right);
            host->NavigateTo(target);
            static const wchar_t* names[] = {
                L"A · 滑块驱动进度", L"B · 下拉框驱动标签", L"C · 密集控件矩阵"
            };
            if (target >= 0 && target < 3)
                nestedStatus->SetText(L"当前子页：" + std::wstring(names[target]));
        };

        auto col = ZCol().spacing(8.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 3);


        AddSection(col, L"子页导航");
        col->AddChild(ZRow(
            ZBtn(L"A · 滑块联动").on<&Button::Clicked>([navigateNested]() { navigateNested(0); }),
            ZBtn(L"B · 下拉联动").on<&Button::Clicked>([navigateNested]() { navigateNested(1); }),
            ZBtn(L"C · 密集矩阵").on<&Button::Clicked>([navigateNested]() { navigateNested(2); })
        ).spacing(10.0f).shared());
        col->AddChild(nestedStatus);
        AddSection(col, L"当前子页内容");
        col->AddChild(nestedHost.shared());

        SetScrollablePage(page3, col.shared());
    }
    };

    // ---------- 页面4：列表视图（DSL 重排）----------
    demoPageBuilders[4] = [&]() {
    auto page4 = demoPages[4];
    {
        using namespace ::ZufyUI::dsl;



        auto listView = ZList().size(300.0f, 250.0f)
                            .with(&ListView::SetCheckable, true)                                    // 列表勾选框
                            .with(&ListView::SetSelectionMode, ListView::SelectionMode::Extended)
                            .cache(false);
        for (int i = 1; i <= 50; i++) listView->AddItem(L"列表项 " + std::to_wstring(i));
        listView->SetSelectedIndex(0);
        // 单项禁用 / 单项文字色（取主题色）/ ToolTip / 排序指示
        listView->SetItemDisabled(2, true);
        listView->SetItemTextColor(3, ThemeColor(ThemeRole::Danger));
        listView->SetItemToolTip(1, L"这是第 2 项的提示");
        listView->SetSortComparator([](const std::wstring& a, const std::wstring& b) { return a < b; });
        listView->SetShowSortIndicator(true);
        auto lv = listView.shared();
        lv->SetEditValidator([](const DataEditRequest&, const std::wstring& value) {
            return value.empty() ? DataEditResult::Reject(L"列表内容不能为空") : DataEditResult::Accept();
        });
        lv->SetEditCommitter([raw = lv.get()](const DataEditRequest& request, const std::wstring& value) {
            raw->SetItem(request.row, value);
            return DataEditResult::Accept();
        });

        auto lblListInfo = ZLbl(L"当前选中：列表项 1").shared();
        lv->Connect(lv->SelectionChanged, [lblListInfo](int index) {
            if (index >= 0) lblListInfo->SetText(L"当前选中：列表项 " + std::to_wstring(index + 1));
            else            lblListInfo->SetText(L"无选中项");
        });

        auto col = ZCol().spacing(8.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 4);


        AddSection(col, L"列表视图 (ListView)：双击或按 F2 打开 Flyout 编辑 / 勾选与多选 / 虚拟化 / 视图筛选");
        col->AddChild(ZRow(lv, lblListInfo).spacing(12.0f).shared());
        auto listActions = std::make_shared<RowBox>();
        listActions->SetFillWidth(true);
        listActions->SetSpacing(10.0f);
        listActions->AddChild(MakeDemoActionCard(
            L"数据操作", L"单条增删、批量更新、清空与富文本行",
            {
                ZBtn(L"添加一项").on<&Button::Clicked>([lv]() {
                    static int n = 51; lv->AddItem(L"新增项 " + std::to_wstring(n++)); }).shared(),
                ZBtn(L"批量 +50").on<&Button::Clicked>([lv]() {
                lv->BeginUpdate();
                for (int k = 0; k < 50; ++k) lv->AddItem(L"批量项 " + std::to_wstring(k + 1));
                lv->EndUpdate(); }).shared(),
                ZBtn(L"富文本行").on<&Button::Clicked>([lv]() {
                auto rich = ZLbl(L"富项 ").textColor(ThemeColor(ThemeRole::Accent));
                auto inner = ZLbl(L"[内嵌]").textColor(ThemeColor(ThemeRole::Danger));
                rich->AddChild(inner.shared());          // 内嵌 Label → 走 Window 合成递归画出
                lv->AddItemWidget(rich.shared()); }).shared(),
                ZBtn(L"清空列表").on<&Button::Clicked>([lv]() { lv->Clear(); }).shared()
            }, 2));
        listActions->AddChild(MakeDemoActionCard(
            L"视图与选择", L"排序、筛选、隐藏、重置与选择模式",
            {
                ZBtn(L"排序").on<&Button::Clicked>([lv]() {
                    static bool asc = true; lv->Sort(asc); asc = !asc; }).shared(),
                ZBtn(L"筛选含 7").on<&Button::Clicked>([lv]() {
                    ListView* raw = lv.get();
                    lv->SetFilter([raw](int i) { return raw->GetItemText(i).find(L"7") != std::wstring::npos; }); }).shared(),
                ZBtn(L"按文本排序").on<&Button::Clicked>([lv]() {
                    ListView* raw = lv.get();
                    lv->SetViewComparator([raw](int a, int b) { return raw->GetItemText(a) < raw->GetItemText(b); });
                    lv->SortView(true); }).shared(),
                ZBtn(L"隐藏偶数行").on<&Button::Clicked>([lv]() {
                    for (int i = 0; i < lv->GetItemCount(); i += 2) lv->SetItemHidden(i, true); }).shared(),
                ZBtn(L"重置视图").on<&Button::Clicked>([lv]() {
                    lv->ClearHidden(); lv->ClearFilter(); lv->ClearViewSort(); }).shared(),
                ZBtn(L"无选择模式").on<&Button::Clicked>([lv]() {
                    lv->SetSelectionMode(ListView::SelectionMode::None); }).shared()
            }, 2));
        listActions->AddChild(MakeDemoActionCard(
            L"规模与 Provider", L"同步 / 异步文本与富 Label 虚拟化",
            {
                ZBtn(L"虚拟 20 万").on<&Button::Clicked>([lv]() {
                lv->SetAsyncItemProvider(200000, [](int first, int count, AsyncCancelToken, AsyncProgress) {
                    ListView::AsyncRowBatch batch;
                    batch.first = first;
                    for (int i = first; i < first + count; ++i) {
                        wchar_t buf[96];
                        const unsigned x = (unsigned)i * 2654435761u;
                        swprintf(buf, 96, L"\u865A\u62DF\u884C %d  \u968F\u673A %08X", i, x);
                        batch.rows.push_back(buf);
                    }
                    return batch;
                });
            }).shared(),
                ZBtn(L"虚拟富 Label").on<&Button::Clicked>([lv]() {
                lv->SetItemLabelProvider(100000, [](int i, Label& lb) {
                    LabelRun a; a.text = L"Rich "; a.color = Color::FromArgb(255, 0, 120, 212);
                    LabelRun b; b.text = std::to_wstring(i); b.color = Color::FromArgb(255, 220, 40, 40);
                    lb.SetRichText({ a, b });
                    lb.SetIcon((i & 1) ? Icon::Folder : Icon::Save);
                });
            }).shared(),
                ZBtn(L"异步富 Label").on<&Button::Clicked>([lv]() {
                lv->SetAsyncLabelProvider(100000, [](int first, int count, AsyncCancelToken, AsyncProgress) {
                    AsyncLabelBatch batch;
                    batch.first = first;
                    batch.rows.reserve((size_t)count);
                    for (int i = first; i < first + count; ++i) {
                        ViewLabelData d;
                        LabelRun a; a.text = L"Async "; a.color = Color::FromArgb(255, 0, 120, 212);
                        LabelRun b; b.text = std::to_wstring(i); b.color = Color::FromArgb(255, 220, 40, 40);
                        d.runs.push_back(a); d.runs.push_back(b);
                        d.icon = (i & 1) ? Icon::Folder : Icon::Save;
                        batch.rows.push_back(std::move(d));
                    }
                    return batch;
                });
            }).shared()
            }, 2));
        col->AddChild(listActions);

        AddSection(col, L"ListView 可变行高：内容自动测量 / 上下限 / 单行手动覆盖");
        auto listSizeStatus = ZLbl(L"当前：自动行高，行高由右侧内容实时决定。").shared();
        auto autoList = ZList().size(560.0f, 208.0f).cache(false).shared();
        autoList->SetItemContentPadding(Thickness(8.0f, 3.0f, 8.0f, 3.0f));
        autoList->SetAutoItemHeightPadding(2.0f);
        autoList->SetAutoItemHeightLimits(32.0f, 84.0f);
        autoList->SetAutoItemHeight(true);
        ListView* autoListRaw = autoList.get();
        autoList->SetItemContentProvider(6, [listSizeStatus, autoListRaw](int row) -> std::shared_ptr<UIElement> {
            auto rowBox = std::make_shared<RowBox>();
            rowBox->SetSpacing(10.0f);
            auto title = std::make_shared<Label>(L"可调内容行 " + std::to_wstring(row + 1));
            title->SetUseCache(false);
            title->SetWidth(176.0f);
            title->SetHeight(24.0f + row * 7.0f);
            auto note = std::make_shared<Label>(L"内容 DesiredSize 改变后，下一次布局自动重算行高。");
            note->SetUseCache(false);
            note->SetWidth(190.0f);
            note->SetHeight(22.0f);
            note->SetTextOverflow(Label::TextOverflow::Ellipsis);
            auto grow = std::make_shared<Button>(L"增高此行");
            grow->SetAutoSizeToText(false);
            grow->SetWidth(96.0f);
            grow->SetHeight(28.0f);
            grow->Connect(grow->Clicked, [title, listSizeStatus, row, autoListRaw] {
                const float next = min(72.0f, title->GetHeight() + 18.0f);
                title->SetHeight(next);
                autoListRaw->RefreshChildren();
                listSizeStatus->SetText(L"第 " + std::to_wstring(row + 1) +
                    L" 行内容高度 -> " + std::to_wstring((int)next) +
                    L" px，实际行高 = " + std::to_wstring((int)autoListRaw->GetItemHeightAt(row)) +
                    L" px（未手动调用重算）。");
            });
            rowBox->AddChild(title);
            rowBox->AddChild(note);
            rowBox->AddChild(grow);
            return rowBox;
        });
        auto describeList = [autoList](const std::wstring& prefix) {
            autoList->RefreshChildren();
            return prefix + L" 实际高度：1=" + std::to_wstring((int)autoList->GetItemHeightAt(0)) +
                L", 2=" + std::to_wstring((int)autoList->GetItemHeightAt(1)) +
                L", 4=" + std::to_wstring((int)autoList->GetItemHeightAt(3)) + L" px";
        };
        auto btnListFixed = ZBtn(L"固定 42 px").on<&Button::Clicked>([autoList, listSizeStatus, describeList]() {
            autoList->SetAutoItemHeight(false);
            autoList->SetItemHeight(42.0f);
            listSizeStatus->SetText(describeList(L"固定模式：") + L"（自动结果暂不参与布局）");
        }).shared();
        auto btnListAuto = ZBtn(L"自动行高").on<&Button::Clicked>([autoList, listSizeStatus, describeList]() {
            autoList->SetAutoItemHeight(true);
            listSizeStatus->SetText(describeList(L"自动模式（32–84 px）："));
        }).shared();
        auto btnListOverride = ZBtn(L"第 2 行 = 78 px").on<&Button::Clicked>([autoList, listSizeStatus, describeList]() {
            autoList->SetAutoItemHeight(true);
            autoList->SetItemHeightAt(1, 78.0f);
            listSizeStatus->SetText(describeList(L"手动覆盖：") + L"；手动值优先于自动测量");
        }).shared();
        auto btnListClear = ZBtn(L"清除覆盖").on<&Button::Clicked>([autoList, listSizeStatus, describeList]() {
            autoList->ClearItemHeightAt(1);
            listSizeStatus->SetText(describeList(L"已清除覆盖："));
        }).shared();
        auto listWidePadding = std::make_shared<bool>(false);
        auto btnListPadding = ZBtn(L"留白 2 / 8 px").on<&Button::Clicked>(
            [autoList, listSizeStatus, listWidePadding, describeList]() {
                *listWidePadding = !*listWidePadding;
                autoList->SetAutoItemHeightPadding(*listWidePadding ? 8.0f : 2.0f);
                listSizeStatus->SetText(describeList(*listWidePadding
                    ? L"垂直留白 8 px/侧：" : L"垂直留白 2 px/侧："));
            }).shared();
        auto btnListRecalc = ZBtn(L"重新测量").on<&Button::Clicked>(
            [autoList, listSizeStatus, describeList]() {
                autoList->RecalculateItemHeights();
                listSizeStatus->SetText(describeList(L"RecalculateItemHeights："));
        }).shared();
        col->AddChild(autoList);
        col->AddChild(listSizeStatus);
        col->AddChild(MakeDemoActionCard(
            L"行高策略", L"固定、自动、逐源行覆盖、上下限、垂直留白和强制重测；行内按钮修改真实控件高度。",
            { btnListFixed, btnListAuto, btnListOverride, btnListClear, btnListPadding, btnListRecalc }, 3));

        AddSection(col, L"ListView 异步加载失败：占位文本 / 失败信号 / 显式重试");
        auto listAsyncStatus = ZLbl(L"首次请求将失败，列表应显示自定义失败占位。").shared();
        auto listFailMode = std::make_shared<std::atomic<bool>>(true);
        auto asyncFailureList = ZList().size(560.0f, 104.0f).cache(false).shared();
        asyncFailureList->SetAsyncPlaceholder(L"加载中…", L"加载失败");
        asyncFailureList->SetAsyncItemProvider(40, [listFailMode](int first, int count,
            AsyncCancelToken token, AsyncProgress) {
            if (listFailMode->load()) throw std::runtime_error("demo list async failure");
            ListView::AsyncRowBatch batch;
            batch.first = first;
            for (int i = first; i < first + count; ++i) {
                if (token.IsCancellationRequested()) break;
                batch.rows.push_back(L"恢复加载：数据行 " + std::to_wstring(i));
            }
            return batch;
        });
        asyncFailureList->AsyncLoadFailed.connect([listAsyncStatus](std::exception_ptr error) {
            listAsyncStatus->SetText(L"加载失败：" + viewcore::ExceptionMessage(error) +
                L"。失败状态不会自动重发；点击“重试加载”。");
        });
        auto btnListFail = ZBtn(L"再次触发失败").on<&Button::Clicked>(
            [asyncFailureList, listFailMode, listAsyncStatus]() {
                listFailMode->store(true);
                listAsyncStatus->SetText(L"正在触发异步失败…");
                asyncFailureList->NotifyReset(40);
            }).shared();
        auto btnListRetry = ZBtn(L"重试加载").on<&Button::Clicked>(
            [asyncFailureList, listFailMode, listAsyncStatus]() {
                listFailMode->store(false);
                if (!asyncFailureList->RetryAsyncLoad()) asyncFailureList->NotifyReset(40);
                listAsyncStatus->SetText(L"已发起重试，成功后列表显示恢复的数据。");
            }).shared();
        col->AddChild(asyncFailureList);
        col->AddChild(listAsyncStatus);
        col->AddChild(MakeDemoActionCard(
            L"失败与重试", L"失败占位可替换；失败后不会形成自动请求风暴。",
            { btnListFail, btnListRetry }, 2));

        SetScrollablePage(page4, col.shared());
    }
    };

    // ---------- 页面5：表格视图（DSL 重排）----------
    demoPageBuilders[5] = [&]() {
    auto page5 = demoPages[5];
    {
        using namespace ::ZufyUI::dsl;


        auto info = ZLbl(L"点击单元格查看信息").shared();

        auto tableView = ZTable().size(600.0f, 190.0f)
                               .with(&TableView::SetCheckable, true)          // 行勾选框
                               .rows(20).cols(4)
                               .header(0, L"姓名").header(1, L"年龄").header(2, L"城市").header(3, L"备注")
                               .with(&TableView::SetColumnWidth, 0, 120.0f)
                               .with(&TableView::SetColumnWidth, 1, 80.0f)
                               .with(&TableView::SetColumnWidth, 2, 120.0f)
                               .with(&TableView::SetColumnWidth, 3, 200.0f)
                               .cache(false);
        for (int row = 0; row < 20; row++) {
            tableView->SetItem(row, 0, L"用户 " + std::to_wstring(row + 1));
            tableView->SetItem(row, 1, std::to_wstring(20 + row % 30));
            tableView->SetItem(row, 2, (row % 3 == 0) ? L"北京" : (row % 3 == 1) ? L"上海" : L"广州");
            tableView->SetItem(row, 3, L"备注信息 " + std::to_wstring(row));
        }
        tableView->SetSelectionMode(TableView::SelectionMode::Row);
        tableView->SetCurrentCell(0, 0);
        // 列排序 / 排序指示 / 单元格颜色（取主题色）/ 单元格提示 / 列对齐 / 每行高度 / 行禁用
        tableView->SetColumnComparator(1, [](const std::wstring& a, const std::wstring& b) { return a < b; });
        tableView->SetShowSortIndicator(true);
        tableView->SetCellTextColor(0, 2, ThemeColor(ThemeRole::Success));
        tableView->SetCellToolTip(0, 0, L"第一行的提示");
        tableView->SetColumnAlignment(1, TextHAlign::Center);
        tableView->SetColumnAlignment(2, TextHAlign::Center);
        tableView->SetRowHeightAt(3, 44.0f);
        tableView->SetRowDisabled(5, true);
        auto tv = tableView.shared();
        tv->SetEditor(DataEditKind::Text);
        tv->SetColumnEditor(1, DataEditKind::Number);
        tv->SetColumnEditor(2, DataEditKind::Choice, { L"北京", L"上海", L"广州" });
        tv->SetEditValidator([](const DataEditRequest&, const std::wstring& value) {
            return value.empty() ? DataEditResult::Reject(L"单元格不能为空") : DataEditResult::Accept();
        });
        tv->SetEditCommitter([raw = tv.get()](const DataEditRequest& request, const std::wstring& value) {
            raw->SetItem(request.row, request.column, value);
            return DataEditResult::Accept();
        });

        tv->Connect(tv->CellClicked, [info](int row, int col) {
            info->SetText(L"选中：行 " + std::to_wstring(row) + L", 列 " + std::to_wstring(col)); });

        auto btnRowSel = ZBtn(L"行选择").on<&Button::Clicked>([tv]() { tv->SetSelectionMode(TableView::SelectionMode::Row); }).shared();
        auto btnColSel = ZBtn(L"列选择").on<&Button::Clicked>([tv]() { tv->SetSelectionMode(TableView::SelectionMode::Column); }).shared();
        auto btnCellSel = ZBtn(L"单元格选择").on<&Button::Clicked>([tv]() { tv->SetSelectionMode(TableView::SelectionMode::Cell); }).shared();
        auto btnSortAge = ZBtn(L"按年龄排序").on<&Button::Clicked>([tv]() {
            static bool asc = true; tv->SortByColumn(1, asc); asc = !asc; }).shared();
        auto btnHideRows = ZBtn(L"隐藏偶数行").on<&Button::Clicked>([tv]() {
            for (int i = 0; i < tv->GetRowCount(); i += 2) tv->SetItemHidden(i, true); }).shared();
        // SetFilter 的 lambda 存在 TableView 内部 → 捕获裸指针，避免引用环
        auto btnFilter = ZBtn(L"筛选含1").on<&Button::Clicked>([tv]() {
            TableView* raw = tv.get();
            tv->SetFilter([raw](int r) { return raw->GetItemText(r, 0).find(L"1") != std::wstring::npos; }); }).shared();
        auto btnReset = ZBtn(L"重置视图").on<&Button::Clicked>([tv]() {
            tv->ClearHidden(); tv->ClearFilter(); tv->ClearViewSort(); }).shared();
        auto btnBig = ZBtn(L"表格 1 万行").on<&Button::Clicked>([tv]() {
            tv->SetRowCount(10000);
            for (int r = 0; r < 10000; ++r) {
                tv->SetItem(r, 0, L"用户 " + std::to_wstring(r + 1));
                tv->SetItem(r, 1, std::to_wstring(18 + r % 40));
                tv->SetItem(r, 2, (r % 3 == 0) ? L"北京" : (r % 3 == 1) ? L"上海" : L"广州");
                tv->SetItem(r, 3, L"备注 " + std::to_wstring(r));
            } }).shared();
        auto btnRich = ZBtn(L"\u865A\u62DF\u5BCC\u5355\u5143").on<&Button::Clicked>([tv]() {
            tv->SetCellLabelProvider(100000, 4, [](int r, int c, Label& lb) {
                LabelRun a; a.text = L"Cell "; a.color = Color::FromArgb(255, 0, 120, 212);
                LabelRun b; b.text = std::to_wstring(r) + L"," + std::to_wstring(c);
                b.color = Color::FromArgb(255, 220, 40, 40);
                lb.SetRichText({ a, b });
                lb.SetIcon((c & 1) ? Icon::Folder : Icon::Save);
            });
        }).shared();
        auto btnAsyncRich = ZBtn(L"\u5F02\u6B65\u5BCC\u5355\u5143").on<&Button::Clicked>([tv]() {
            tv->SetAsyncCellLabelProvider(100000, 4, [](int first, int count, AsyncCancelToken, AsyncProgress) {
                AsyncCellBatch batch;
                batch.first = first; batch.cols = 4;
                batch.rows.reserve((size_t)count);
                for (int r = first; r < first + count; ++r) {
                    std::vector<ViewLabelData> row;
                    for (int c = 0; c < 4; ++c) {
                        ViewLabelData d;
                        LabelRun a; a.text = L"Cell "; a.color = Color::FromArgb(255, 0, 120, 212);
                        LabelRun b; b.text = std::to_wstring(r) + L"," + std::to_wstring(c);
                        b.color = Color::FromArgb(255, 220, 40, 40);
                        d.runs.push_back(a); d.runs.push_back(b);
                        d.icon = (c & 1) ? Icon::Folder : Icon::Save;
                        row.push_back(std::move(d));
                    }
                    batch.rows.push_back(std::move(row));
                }
                return batch;
            });
        }).shared();
        auto btnClip = ZBtn(L"\u88C1\u526A\uFF1AClip").shared();
        btnClip->Connect(btnClip->Clicked, [tv, b = btnClip.get()]() {
            static int mode = 0;
            mode = (mode + 1) % 3;
            Label::RichTextClip clip = mode == 0 ? Label::RichTextClip::Clip
                : (mode == 1 ? Label::RichTextClip::Ellipsis : Label::RichTextClip::None);
            tv->SetRichTextClip(clip);
            b->SetText(mode == 0 ? L"\u88C1\u526A\uFF1AClip" : (mode == 1 ? L"\u88C1\u526A\uFF1AEllipsis" : L"\u88C1\u526A\uFF1ANone"));
        });
        auto btnHideCol = ZBtn(L"隐藏备注列").shared();
        btnHideCol->Connect(btnHideCol->Clicked, [tv, b = btnHideCol.get()]() {   // 自引用要裸指针（否则引用环）
            bool vis = tv->IsColumnVisible(3);
            tv->SetColumnVisible(3, !vis);
            b->SetText(!vis ? L"隐藏备注列" : L"显示备注列");
        });

        auto col = ZCol().spacing(8.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 5);


        AddSection(col, L"表格视图 (TableView)：双击或 F2 打开 Flyout 编辑（文本/数字/下拉）/ 多选模式 / 列排序 / 万行虚拟化");
        col->AddChild(tv);
        col->AddChild(info);
        auto actions = std::make_shared<RowBox>();
        actions->SetFillWidth(true);
        actions->SetSpacing(10.0f);
        actions->AddChild(MakeDemoActionCard(
            L"选择与列", L"行、列、单元格选择与列显隐",
            { btnRowSel, btnColSel, btnCellSel, btnHideCol }, 2));
        actions->AddChild(MakeDemoActionCard(
            L"排序与筛选", L"排序、隐藏行、过滤与重置视图",
            { btnSortAge, btnHideRows, btnFilter, btnReset }, 2));
        actions->AddChild(MakeDemoActionCard(
            L"规模与富内容", L"万行虚拟化、10 万富单元、异步 provider 与裁剪模式",
            { btnBig, btnRich, btnAsyncRich, btnClip }, 2));
        col->AddChild(actions);

        AddSection(col, L"可视回归：异步映射在倒序 / 随机 / 过滤视图中仍按源行加载");
        auto mapStatus = ZLbl(L"等待异步数据…").shared();
        auto mapTable = ZTable().size(600.0f, 158.0f)
            .with(&TableView::SetRowHeight, 30.0f)
            .cache(false).shared();
        auto mapFailMode = std::make_shared<std::atomic<bool>>(false);
        mapTable->SetAsyncCellLabelProvider(12, 2,
            [mapFailMode](int first, int count, AsyncCancelToken token, AsyncProgress) {
                if (mapFailMode->load()) throw std::runtime_error("demo table async failure");
                AsyncCellBatch batch;
                batch.first = first;
                batch.cols = 2;
                for (int r = first; r < first + count; ++r) {
                    if (token.IsCancellationRequested()) break;
                    std::vector<ViewLabelData> row;
                    for (int c = 0; c < 2; ++c) {
                        ViewLabelData d;
                        d.text = L"源行 " + std::to_wstring(r) + L" · 列 " + std::to_wstring(c);
                        row.push_back(std::move(d));
                    }
                    batch.rows.push_back(std::move(row));
                }
                return batch;
            });
        mapTable->SetAsyncPlaceholder(L"加载中…", L"加载失败");
        mapTable->AsyncLoadFailed.connect([mapStatus](std::exception_ptr error) {
            mapStatus->SetText(L"异步失败：" + viewcore::ExceptionMessage(error) +
                L"；失败占位保留，点击“重试单元格”。");
        });
        mapTable->SetColumnWidth(0, 150.0f);
        mapTable->SetColumnWidth(1, 300.0f);
        auto mapOrder = std::make_shared<std::vector<int>>(
            std::initializer_list<int>{ 10, 2, 8, 0, 11, 5, 7, 3, 9, 1, 6, 4 });
        auto applyMapMode = [mapTable, mapOrder, mapStatus](int mode) {
            if (mode == 0) {
                mapTable->ClearFilter();
                mapTable->SetViewComparator([](int a, int b) { return a < b; });
                mapTable->SortView(false);
                mapStatus->SetText(L"模式：倒序（源行 11 → 0）");
            } else if (mode == 1) {
                mapTable->ClearFilter();
                mapTable->SetViewComparator([mapOrder](int a, int b) {
                    return (*mapOrder)[(size_t)a] < (*mapOrder)[(size_t)b];
                });
                mapTable->SortView(true);
                mapStatus->SetText(L"模式：随机排列（视图序与源行不连续）");
            } else {
                mapTable->ClearViewSort();
                mapTable->SetFilter([](int source) { return (source & 1) == 0; });
                mapStatus->SetText(L"模式：仅偶数源行（稀疏映射）");
            }
        };
        auto mapModes = ZCombo().items({ L"倒序源行", L"随机源行", L"仅偶数行" }).shared();
        mapModes->Connect(mapModes->SelectionChanged, [applyMapMode](int mode) { applyMapMode(mode); });
        auto btnMapFail = ZBtn(L"触发加载失败").on<&Button::Clicked>(
            [mapTable, mapFailMode, mapStatus]() {
                mapFailMode->store(true);
                mapStatus->SetText(L"正在触发异步失败…");
                mapTable->RefreshCells();
            }).shared();
        auto btnMapRetry = ZBtn(L"重试单元格").on<&Button::Clicked>(
            [mapTable, mapFailMode, mapStatus]() {
                mapFailMode->store(false);
                if (!mapTable->RetryCells()) mapTable->RefreshCells();
                mapStatus->SetText(L"已发起重试，成功后恢复异步单元格。");
            }).shared();
        col->AddChild(ZRow(mapModes, mapStatus).spacing(10.0f).shared());
        col->AddChild(mapTable);
        col->AddChild(ZRow(btnMapFail, btnMapRetry).spacing(8.0f).shared());
        applyMapMode(0);

        AddSection(col, L"任意 UIElement 单元格：自动行列尺寸 / 手动覆盖 / 排序后归属");
        auto cellStatus = ZLbl(L"点击按钮或切换开关；滚动、排序、重置后仍保持正确归属。").shared();
        auto cellSizeStatus = ZLbl(L"当前：自动列宽 + 自动行高；不同按钮高度会直接改变数据行高度。").shared();
        auto cellClicks = std::make_shared<int>(0);
        auto controlCells = ZTable().size(600.0f, 214.0f).cache(false).shared();
        controlCells->SetCellContentPadding(Thickness(3.0f, 3.0f, 3.0f, 3.0f));
        controlCells->SetAutoColumnWidthPadding(Thickness(8.0f, 2.0f, 8.0f, 2.0f));
        controlCells->SetAutoColumnWidthLimits(88.0f, 360.0f);
        controlCells->SetAutoRowHeightLimits(34.0f, 86.0f);
        controlCells->SetAutoRowHeightPadding(2.0f);
        controlCells->SetAutoColumnWidth(true);
        controlCells->SetAutoRowHeight(true);
        controlCells->SetCellContentProvider(5, 2, [cellStatus, cellClicks](int row, int col) -> std::shared_ptr<UIElement> {
            if (col == 0) {
                auto action = std::make_shared<Button>(L"操作数据行 " + std::to_wstring(row));
                action->SetAutoSizeToText(false);
                action->SetWidth(116.0f + row * 20.0f);
                action->SetHeight(28.0f + row * 8.0f);
                action->Connect(action->Clicked, [cellStatus, cellClicks, row] {
                    ++*cellClicks;
                    cellStatus->SetText(L"按钮回调：数据行 " + std::to_wstring(row) +
                        L"，累计 " + std::to_wstring(*cellClicks) + L" 次");
                });
                return action;
            }
            if (col == 1) {
                auto toggle = std::make_shared<ToggleSwitch>(false);
                toggle->SetLabel(L"启用行 " + std::to_wstring(row));
                toggle->Connect(toggle->Toggled, [cellStatus, row](bool on) {
                    cellStatus->SetText(L"开关回调：数据行 " + std::to_wstring(row) +
                        (on ? L" 已启用" : L" 已停用"));
                });
                return toggle;
            }
            return nullptr;
        });
        auto describeCells = [controlCells](const std::wstring& prefix) {
            controlCells->RefreshChildren();
            return prefix + L" 实际：列 1=" +
                std::to_wstring((int)controlCells->GetColumnWidth(0)) +
                L", 列 2=" + std::to_wstring((int)controlCells->GetColumnWidth(1)) +
                L", 行 1=" + std::to_wstring((int)controlCells->GetRowHeightAt(0)) +
                L", 行 3=" + std::to_wstring((int)controlCells->GetRowHeightAt(2)) + L" px";
        };
        auto setCellAuto = [controlCells]() {
            for (int row = 0; row < 5; ++row) controlCells->ClearRowHeightAt(row);
            controlCells->ClearColumnWidth(0);
            controlCells->ClearColumnWidth(1);
            controlCells->SetAutoRowHeight(true);
            controlCells->SetAutoColumnWidth(true);
        };
        auto btnCellAuto = ZBtn(L"自动尺寸").on<&Button::Clicked>(
            [setCellAuto, cellSizeStatus, describeCells]() {
                setCellAuto();
                cellSizeStatus->SetText(describeCells(L"自动尺寸："));
            }).shared();
        auto btnCellFixed = ZBtn(L"固定 44 px").on<&Button::Clicked>(
            [controlCells, cellSizeStatus, describeCells]() {
                controlCells->SetAutoRowHeight(false);
                controlCells->SetAutoColumnWidth(false);
                controlCells->SetRowHeight(44.0f);
                controlCells->SetColumnWidth(0, 190.0f);
                controlCells->SetColumnWidth(1, 220.0f);
                cellSizeStatus->SetText(describeCells(L"固定尺寸：") + L"；较高按钮会被裁剪");
            }).shared();
        auto btnCellOverride = ZBtn(L"各项覆盖").on<&Button::Clicked>(
            [controlCells, cellSizeStatus, describeCells]() {
                controlCells->SetAutoRowHeight(true);
                controlCells->SetAutoColumnWidth(true);
                controlCells->SetRowHeightAt(2, 82.0f);
                controlCells->SetColumnWidth(1, 142.0f);
                cellSizeStatus->SetText(describeCells(L"手动覆盖："));
            }).shared();
        auto cellWidePadding = std::make_shared<bool>(false);
        auto btnCellPadding = ZBtn(L"切换留白").on<&Button::Clicked>(
            [controlCells, cellSizeStatus, cellWidePadding, describeCells]() {
                *cellWidePadding = !*cellWidePadding;
                const float horizontal = *cellWidePadding ? 16.0f : 8.0f;
                const float vertical = *cellWidePadding ? 8.0f : 2.0f;
                controlCells->SetAutoColumnWidthPadding(Thickness(horizontal, 2.0f, horizontal, 2.0f));
                controlCells->SetAutoRowHeightPadding(vertical);
                controlCells->RecalculateColumnWidths();
                controlCells->RecalculateRowHeights();
                cellSizeStatus->SetText(describeCells(*cellWidePadding
                    ? L"加大留白：" : L"恢复默认留白："));
            }).shared();
        auto btnCellRecalc = ZBtn(L"重新测量").on<&Button::Clicked>(
            [controlCells, cellSizeStatus, describeCells]() {
                controlCells->RecalculateColumnWidths();
                controlCells->RecalculateRowHeights();
                cellSizeStatus->SetText(describeCells(L"Recalculate 行列："));
            }).shared();
        col->AddChild(cellStatus);
        col->AddChild(ZRow(btnCellAuto, btnCellFixed, btnCellOverride, btnCellPadding, btnCellRecalc).spacing(8.0f).shared());
        col->AddChild(cellSizeStatus);
        col->AddChild(controlCells);

        SetScrollablePage(page5, col.shared());
    }
    };

    // ---------- 页面6：树形视图（DSL 重排）----------
    demoPageBuilders[6] = [&]() {
    auto page6 = demoPages[6];
    {
        using namespace ::ZufyUI::dsl;

        auto treeView = ZTree().size(500.0f, 300.0f).cache(false)
                             .with(&TreeView::SetColumnCount, 2)
                             .apply([](TreeView& t) { t.SetHeaderLabels({ L"名称", L"类型" }); })   // 花括号列表不能走 with 转发
                             .with(&TreeView::SetColumnWidth, 0, 250.0f)
                             .with(&TreeView::SetColumnWidth, 1, 150.0f);

        // 树结构（两列：名称 / 类型）
        auto root1 = treeView->AddRoot(std::vector<std::wstring>{ L"根节点1", L"文件夹" });
        treeView->AddChild(root1, std::vector<std::wstring>{ L"子节点1-1", L"文件" });
        auto child1_2 = treeView->AddChild(root1, std::vector<std::wstring>{ L"子节点1-2", L"文件夹" });
        treeView->AddChild(child1_2, std::vector<std::wstring>{ L"子节点1-2-1", L"文件" });
        treeView->AddChild(child1_2, std::vector<std::wstring>{ L"子节点1-2-2", L"文件" });
        auto root2 = treeView->AddRoot(std::vector<std::wstring>{ L"根节点2", L"文件夹" });
        treeView->AddChild(root2, std::vector<std::wstring>{ L"子节点2-1", L"文件" });

        treeView->SetSelectedNode(root1);
        treeView->ExpandNode(root1, true);
        treeView->ExpandNode(child1_2, true);
        treeView->SetDefaultExpandDepth(2);                                  // 默认展开深度
        child1_2->tooltip = L"这是一个可展开的文件夹节点";
        auto tv = treeView.shared();
        tv->SetEditor(DataEditKind::Text);
        tv->SetColumnEditor(1, DataEditKind::Choice, { L"文件夹", L"文件" });
        tv->SetEditValidator([](const DataEditRequest&, const std::wstring& value) {
            return value.empty() ? DataEditResult::Reject(L"节点内容不能为空") : DataEditResult::Accept();
        });
        tv->SetEditCommitter([raw = tv.get()](const DataEditRequest& request, const std::wstring& value) {
            if (!request.node || request.column < 0 || request.column >= (int)request.node->columns.size())
                return DataEditResult::Reject(L"节点已失效");
            if (auto label = request.node->columns[(size_t)request.column]) label->SetText(value);
            raw->RefreshNodeLabels();
            return DataEditResult::Accept();
        });

        auto lblTreeInfo = ZLbl(L"点击节点查看信息").shared();
        tv->Connect(tv->SelectionChanged, [lblTreeInfo](std::shared_ptr<TreeNode> node) {
            if (node) {
                std::wstring text = (!node->columns.empty() && node->columns[0]) ? node->columns[0]->GetText() : L"";
                lblTreeInfo->SetText(L"选中节点：" + text);
            }
            else {
                lblTreeInfo->SetText(L"无选中节点");
            }
        });
        tv->Connect(tv->NodeClicked, [lblTreeInfo, raw = tv.get()](std::shared_ptr<TreeNode> node) {
            if (node) lblTreeInfo->SetText(L"路径：" + raw->GetNodePath(node)); });

        auto col = ZCol().spacing(8.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 6);


        AddSection(col, L"树形视图 (TreeView)：双击节点列或按 F2 打开 Flyout 编辑 / 多列 / 过滤搜索 / 展开动画");
        col->AddChild(tv);
        col->AddChild(lblTreeInfo);
        col->AddChild(ZGrid(
            ZCell(0, 0, ZBtn(L"展开全部").on<&Button::Clicked>([tv, root1, root2]() {
                tv->ExpandNodeRecursive(root1, true); tv->ExpandNodeRecursive(root2, true); })),
            ZCell(0, 1, ZBtn(L"折叠全部").on<&Button::Clicked>([tv, root1, root2]() {
                tv->ExpandNodeRecursive(root1, false); tv->ExpandNodeRecursive(root2, false); })),
            ZCell(0, 2, ZBtn(L"搜索 1-2").on<&Button::Clicked>([tv]() { tv->Search(L"1-2"); })),
            ZCell(0, 3, ZBtn(L"清除过滤").on<&Button::Clicked>([tv]() { tv->ClearFilter(); })),
            ZCell(1, 0, ZBtn(L"\u5BCC\u8282\u70B9").on<&Button::Clicked>([tv]() {
                tv->SetNodeLabelProvider([](const std::shared_ptr<TreeNode>& node, int c, Label& lb) {
                    std::wstring text = (node && c < (int)node->columns.size() && node->columns[c]) ? node->columns[c]->GetText() : L"";
                    LabelRun a; a.text = text; a.color = Color::FromArgb(255, 0, 120, 212);
                    lb.SetRichText({ a });
                    if (c == 0) lb.SetIcon(node && !node->children.empty() ? Icon::Folder : Icon::Save);
                    else lb.SetIcon(Icon::Save);
                });
            })),
            ZCell(1, 1, ZBtn(L"\u5F02\u6B65\u5BCC\u8282\u70B9").on<&Button::Clicked>([tv]() {
                tv->SetAsyncNodeLabelProvider([](int first, int count, AsyncCancelToken, AsyncProgress) {
                    AsyncCellBatch batch;
                    batch.first = first; batch.cols = 1;
                    batch.rows.reserve((size_t)count);
                    for (int i = first; i < first + count; ++i) {
                        ViewLabelData d;
                        LabelRun r; r.text = L"Node " + std::to_wstring(i);
                        r.color = Color::FromArgb(255, 0, 120, 212);
                        d.runs.push_back(r);
                        d.icon = Icon::Save;
                        batch.rows.push_back({ std::move(d) });
                    }
                    return batch;
                });
            }))
        ).spacing(6.0f, 6.0f).shared());

        AddSection(col, L"TreeView 节点内任意控件：自动行高 / 自动列宽 / 手动覆盖");
        auto nodeControlStatus = ZLbl(L"切换节点开关；折叠、滚动或展开后控件与自动尺寸保持一致。").shared();
        auto treeSizeStatus = ZLbl(L"当前：自动行列尺寸；偶数节点单行，奇数节点带附加说明，高度由内容决定。").shared();
        auto controlTree = ZTree().size(560.0f, 218.0f).cache(false).shared();
        controlTree->SetColumnCount(2);
        controlTree->SetHeaderLabels({ L"数据节点", L"节点控件" });
        controlTree->SetNodeContentPadding(Thickness(3.0f, 3.0f, 3.0f, 3.0f));
        controlTree->SetAutoColumnWidthPadding(Thickness(8.0f, 2.0f, 8.0f, 2.0f));
        controlTree->SetAutoColumnWidthLimits(96.0f, 360.0f);
        controlTree->SetAutoRowHeightLimits(34.0f, 88.0f);
        controlTree->SetAutoRowHeightPadding(2.0f);
        std::vector<std::shared_ptr<TreeNode>> controlNodes;
        for (int i = 0; i < 6; ++i) {
            auto node = controlTree->AddRoot(std::vector<std::wstring>{ L"配置节点 " + std::to_wstring(i), L"" });
            node->userData = (void*)(intptr_t)i;
            controlNodes.push_back(node);
        }
        controlTree->SetNodeContentProvider([nodeControlStatus](const std::shared_ptr<TreeNode>& node, int col) -> std::shared_ptr<UIElement> {
            if (!node || col != 1) return nullptr;
            auto body = std::make_shared<ColumnBox>();
            body->SetSpacing(2.0f);
            auto toggle = std::make_shared<ToggleSwitch>(false);
            toggle->SetLabel(L"节点策略 " + node->columns[0]->GetText());
            toggle->Connect(toggle->Toggled, [nodeControlStatus, node](bool on) {
                std::wstring name = (!node->columns.empty() && node->columns[0]) ? node->columns[0]->GetText() : L"";
                nodeControlStatus->SetText(name + (on ? L"：已启用" : L"：已停用"));
            });
            body->AddChild(toggle);
            const int id = (int)(intptr_t)node->userData;
            if (id & 1) {
                auto detail = std::make_shared<Label>(L"附加说明：该行内容更高，TreeView 必须自动扩展本节点高度。");
                detail->SetUseCache(false);
                detail->SetHeight(23.0f);
                body->AddChild(detail);
            }
            return body;
        });
        controlTree->SetAutoColumnWidth(true);
        controlTree->SetAutoRowHeight(true);
        auto describeTree = [controlTree, controlNodes](const std::wstring& prefix) {
            controlTree->RefreshChildren();
            return prefix + L" 实际：列 2=" +
                std::to_wstring((int)controlTree->GetColumnWidth(1)) +
                L", 节点 1=" + std::to_wstring((int)controlTree->GetNodeRowHeight(controlNodes[0])) +
                L", 节点 2=" + std::to_wstring((int)controlTree->GetNodeRowHeight(controlNodes[1])) +
                L", 节点 3=" + std::to_wstring((int)controlTree->GetNodeRowHeight(controlNodes[2])) + L" px";
        };
        auto setTreeAuto = [controlTree, controlNodes]() {
            for (const auto& node : controlNodes) controlTree->ClearNodeRowHeight(node);
            controlTree->ClearColumnWidth(0);
            controlTree->ClearColumnWidth(1);
            controlTree->SetAutoColumnWidth(true);
            controlTree->SetAutoRowHeight(true);
        };
        auto btnTreeAuto = ZBtn(L"自动尺寸").on<&Button::Clicked>(
            [setTreeAuto, treeSizeStatus, describeTree]() {
                setTreeAuto();
                treeSizeStatus->SetText(describeTree(L"自动尺寸："));
            }).shared();
        auto btnTreeFixed = ZBtn(L"固定 36 px").on<&Button::Clicked>(
            [controlTree, treeSizeStatus, describeTree]() {
                controlTree->SetAutoRowHeight(false);
                controlTree->SetAutoColumnWidth(false);
                controlTree->SetRowHeight(36.0f);
                controlTree->SetColumnWidth(0, 190.0f);
                controlTree->SetColumnWidth(1, 240.0f);
                treeSizeStatus->SetText(describeTree(L"固定尺寸：") + L"；较高节点会被裁剪");
            }).shared();
        auto btnTreeOverride = ZBtn(L"节点 3 / 列 2").on<&Button::Clicked>(
            [controlTree, controlNodes, treeSizeStatus, describeTree]() {
                controlTree->SetAutoRowHeight(true);
                controlTree->SetAutoColumnWidth(true);
                controlTree->SetNodeRowHeight(controlNodes[2], 84.0f);
                controlTree->SetColumnWidth(1, 168.0f);
                treeSizeStatus->SetText(describeTree(L"手动覆盖："));
            }).shared();
        auto treeWidePadding = std::make_shared<bool>(false);
        auto btnTreePadding = ZBtn(L"切换留白").on<&Button::Clicked>(
            [controlTree, treeSizeStatus, treeWidePadding, describeTree]() {
                *treeWidePadding = !*treeWidePadding;
                const float horizontal = *treeWidePadding ? 16.0f : 8.0f;
                const float vertical = *treeWidePadding ? 8.0f : 2.0f;
                controlTree->SetAutoColumnWidthPadding(Thickness(horizontal, 2.0f, horizontal, 2.0f));
                controlTree->SetAutoRowHeightPadding(vertical);
                controlTree->RecalculateColumnWidths();
                controlTree->RecalculateRowHeights();
                treeSizeStatus->SetText(describeTree(*treeWidePadding
                    ? L"加大留白：" : L"恢复默认留白："));
            }).shared();
        auto btnTreeRecalc = ZBtn(L"重新测量").on<&Button::Clicked>(
            [controlTree, treeSizeStatus, describeTree]() {
                controlTree->RecalculateColumnWidths();
                controlTree->RecalculateRowHeights();
                treeSizeStatus->SetText(describeTree(L"Recalculate 尺寸："));
            }).shared();
        col->AddChild(nodeControlStatus);
        col->AddChild(ZRow(btnTreeAuto, btnTreeFixed, btnTreeOverride, btnTreePadding, btnTreeRecalc).spacing(8.0f).shared());
        col->AddChild(treeSizeStatus);
        col->AddChild(controlTree);

        AddSection(col, L"TreeView 异步懒加载：加载中 / 失败信号 / 单节点重试");
        auto lazyStatus = ZLbl(L"远程根节点首次请求会失败；失败后不会自动重发，需显式重试。").shared();
        auto lazyTree = ZTree().size(560.0f, 136.0f).cache(false).shared();
        lazyTree->SetColumnCount(1);
        lazyTree->SetHeaderVisible(false);
        auto lazyRoot = lazyTree->AddRoot(L"远程目录（首次加载失败）");
        lazyRoot->userData = (void*)0x7A11;
        auto lazyFailMode = std::make_shared<std::atomic<bool>>(true);
        lazyTree->SetAsyncLazyLoader([lazyFailMode](void*, AsyncCancelToken token) {
            token.ThrowIfCancellationRequested();
            if (lazyFailMode->load()) throw std::runtime_error("demo tree lazy-loader failure");
            std::vector<AsyncTreeNodeData> children(2);
            children[0].columns = { L"远程子节点 A" };
            children[1].columns = { L"远程子节点 B（带下级）" };
            children[1].hasChildren = true;
            return children;
        });
        lazyTree->NodeChildrenFailed.connect([lazyStatus](std::shared_ptr<TreeNode>, std::exception_ptr error) {
            lazyStatus->SetText(L"节点加载失败：" + viewcore::ExceptionMessage(error) +
                L"。IsNodeLoadFailed=true，可重试。");
        });
        lazyTree->NodeChildrenLoaded.connect([lazyStatus](std::shared_ptr<TreeNode>) {
            lazyStatus->SetText(L"节点加载成功：两个远程子节点已写入树，后续展开只加载一次。");
        });
        auto btnLazyRetry = ZBtn(L"重试远程节点").on<&Button::Clicked>(
            [lazyTree, lazyRoot, lazyFailMode, lazyStatus]() {
                lazyFailMode->store(false);
                if (lazyTree->IsNodeLoadFailed(lazyRoot)) lazyTree->RetryAsyncNodeLoad(lazyRoot);
                else if (lazyRoot->children.empty()) {
                    lazyRoot->expanded = false;
                    lazyTree->ExpandNode(lazyRoot, true);
                }
                lazyStatus->SetText(L"已发起单节点重试；加载中状态：IsNodeLoading=true。");
            }).shared();
        lazyTree->ExpandNode(lazyRoot, true);
        col->AddChild(lazyTree);
        col->AddChild(ZRow(btnLazyRetry, lazyStatus).spacing(10.0f).shared());

        AddSection(col, L"TreeView 异步节点标签失败：占位文本 / 失败信号 / RetryAsyncLoad");
        auto labelFailStatus = ZLbl(L"节点标签首次请求将失败，失败占位显示为自定义文本。").shared();
        auto labelTree = ZTree().size(560.0f, 108.0f).cache(false).shared();
        labelTree->SetColumnCount(1);
        labelTree->SetHeaderVisible(false);
        labelTree->AddRoot(L"节点标签待加载");
        auto labelFailMode = std::make_shared<std::atomic<bool>>(true);
        labelTree->SetAsyncPlaceholder(L"节点加载中…", L"节点标签加载失败");
        labelTree->SetAsyncNodeLabelProvider(
            [labelFailMode](int first, int count, AsyncCancelToken token, AsyncProgress) {
                if (labelFailMode->load()) throw std::runtime_error("demo tree node-label failure");
                token.ThrowIfCancellationRequested();
                AsyncCellBatch batch;
                batch.first = first;
                batch.cols = 1;
                for (int i = first; i < first + count; ++i) {
                    ViewLabelData data;
                    data.text = L"节点标签已恢复 " + std::to_wstring(i);
                    batch.rows.push_back({ std::move(data) });
                }
                return batch;
            });
        labelTree->AsyncLoadFailed.connect([labelFailStatus](std::exception_ptr error) {
            labelFailStatus->SetText(L"节点标签失败：" + viewcore::ExceptionMessage(error) +
                L"。RetryAsyncLoad() 可恢复。");
        });
        auto btnTreeLabelRetry = ZBtn(L"重试节点标签").on<&Button::Clicked>(
            [labelTree, labelFailMode, labelFailStatus]() {
                labelFailMode->store(false);
                if (!labelTree->RetryAsyncLoad()) labelTree->RefreshNodeLabels();
                labelFailStatus->SetText(L"已重试节点标签；恢复后应显示“节点标签已恢复 0”。");
            }).shared();
        col->AddChild(labelTree);
        col->AddChild(ZRow(btnTreeLabelRetry, labelFailStatus).spacing(10.0f).shared());

        AddSection(col, L"\u6811\u5F62\u89C6\u56FE\u538B\u529B\uFF1A\u540C\u6B65 / \u5F02\u6B65\u5BCC\u6587\u672C + \u5FEB\u901F\u6EDA\u52A8");
        auto stressInfo = ZLbl(L"Tree stress: idle").shared();
        auto stressTree = ZTree().size(560.0f, 260.0f).cache(false);
        stressTree->SetColumnCount(1);
        stressTree->SetHeaderLabels({ L"Stress Node" });
        auto loadStressChildren = [stressTree](const std::shared_ptr<TreeNode>& node) {
            if (!node || node->userData != (void*)1) return;
            node->userData = (void*)2;
            stressTree->BeginBatch();
            stressTree->RemoveChildren(node);
            if (node->depth < 4) {
                for (int c = 0; c < 6; ++c) {
                    auto child = stressTree->AddChild(node, L"L" + std::to_wstring(node->depth + 1) + L"." + std::to_wstring(c));
                    child->userData = (void*)1;
                    child->tooltip = L"L" + std::to_wstring(node->depth + 1) + L"." + std::to_wstring(c);
                    stressTree->SetNodeHasChildren(child, node->depth + 1 < 4);
                }
            }
            stressTree->EndBatch();
        };
        auto prepareStress = [stressTree]() {
            if (stressTree->GetRootCount() > 0) return;
            stressTree->BeginBatch();
            for (int i = 0; i < 10; ++i) {
                auto root = stressTree->AddRoot(L"root " + std::to_wstring(i));
                root->userData = (void*)1;
                root->tooltip = L"root " + std::to_wstring(i);
                stressTree->SetNodeHasChildren(root, true);
            }
            stressTree->EndBatch();
        };
        stressTree->SetLazyLoader(loadStressChildren);
        auto stressTimer = win.CreateTimer(16);
        stressTimer->Stop();
        auto stressTick = std::make_shared<int>(0);
        stressTimer->Tick.connect([stressTree, stressInfo, stressTick]() {
            auto nodes = stressTree->GetVisibleNodes();
            if (nodes.empty()) return;
            int i = (*stressTick * 37) % (int)nodes.size();
            auto node = nodes[(size_t)i];
            if ((*stressTick % 3) == 0 && node) stressTree->ExpandNode(node, !node->expanded);
            stressTree->ScrollToNode(node);
            if ((*stressTick & 7) == 0) stressTree->RefreshNodeLabels();
            stressInfo->SetText(L"Tree stress: tick " + std::to_wstring(*stressTick) +
                L" / visible " + std::to_wstring(nodes.size()) + L" / node " + std::to_wstring(i));
            ++*stressTick;
        }, ConnectionThread::CurrentThread, nullptr);
        auto stressSync = ZBtn(L"\u540C\u6B65\u60F0\u6027\u538B\u529B").on<&Button::Clicked>([stressTree, stressTimer, stressInfo, prepareStress]() {
            prepareStress();
            stressTree->SetNodeLabelProvider([](const std::shared_ptr<TreeNode>& node, int, Label& lb) {
                std::wstring text = (node && !node->tooltip.empty()) ? node->tooltip : L"node";
                LabelRun a; a.text = L"sync "; a.color = Color::FromArgb(255, 0, 120, 212);
                LabelRun b; b.text = text; b.color = Color::FromArgb(255, 220, 40, 40);
                lb.SetRichText({ a, b });
                lb.SetIcon(Icon::Save);
            });
            stressInfo->SetText(L"Tree stress: sync provider running");
            stressTimer->Start();
        }).shared();
        auto stressAsync = ZBtn(L"\u5F02\u6B65\u60F0\u6027\u538B\u529B").on<&Button::Clicked>([stressTree, stressTimer, stressInfo, prepareStress]() {
            prepareStress();
            stressTree->SetAsyncNodeLabelProvider([](int first, int count, AsyncCancelToken token, AsyncProgress) {
                AsyncCellBatch batch;
                batch.first = first; batch.cols = 1;
                for (int i = first; i < first + count; ++i) {
                    if (token.IsCancellationRequested()) break;
                    ViewLabelData d;
                    LabelRun a; a.text = L"async "; a.color = Color::FromArgb(255, 0, 120, 212);
                    LabelRun b; b.text = L"node " + std::to_wstring(i); b.color = Color::FromArgb(255, 220, 40, 40);
                    d.runs = { a, b };
                    d.icon = Icon::Folder;
                    batch.rows.push_back({ std::move(d) });
                }
                return batch;
            });
            stressInfo->SetText(L"Tree stress: async provider running");
            stressTimer->Start();
        }).shared();
        auto stressStop = ZBtn(L"\u505C\u6B62\u538B\u529B").on<&Button::Clicked>([stressTimer, stressInfo]() {
            stressTimer->Stop();
            stressInfo->SetText(L"Tree stress: stopped");
        }).shared();
        col->AddChild(stressInfo);
        col->AddChild(stressTree.shared());
        col->AddChild(ZRow(stressSync, stressAsync, stressStop).spacing(8.0f).shared());

        SetScrollablePage(page6, col.shared());
    }
    };

    // ---------- 页面7：树形视图增强（DSL 重排）----------
    demoPageBuilders[7] = [&]() {
    auto page7 = demoPages[7];
    {
        using namespace ::ZufyUI::dsl;

        auto tree = ZTree().size(560.0f, 320.0f).cache(false)
                         .with(&TreeView::SetColumnCount, 3)
                         .apply([](TreeView& t) { t.SetHeaderLabels({ L"名称", L"大小", L"类型" }); })
                         .with(&TreeView::SetColumnWidth, 0, 260.0f)
                         .with(&TreeView::SetColumnWidth, 1, 100.0f)
                         .with(&TreeView::SetColumnWidth, 2, 120.0f)
                         .with(&TreeView::SetSelectionMode, TreeView::SelectionMode::Extended)
                         .with(&TreeView::SetAlternatingRowColors, true)
                         // SetCheckable 已拆成单参（无默认参数）→ `.with` 直接可用；
                         //   旧的“只设视图级开关、不动节点”用 SetCheckableShallow。
                         .with(&TreeView::SetCheckable, true);

        auto proj = tree->AddRoot(std::vector<std::wstring>{ L"我的项目", L"", L"文件夹" });
        proj->icon = L"\u25A0";
        proj->checkable = true; proj->checkState = TreeNode::CheckState::PartiallyChecked;
        auto src = tree->AddChild(proj, std::vector<std::wstring>{ L"src", L"", L"文件夹" });
        src->icon = L"\u25A0"; src->checkable = true; src->checkState = TreeNode::CheckState::PartiallyChecked;
        auto mainCpp = tree->AddChild(src, std::vector<std::wstring>{ L"main.cpp", L"12 KB", L"源文件" });
        mainCpp->icon = L"\u2022"; mainCpp->checkable = true; mainCpp->checkState = TreeNode::CheckState::Checked;
        auto uiCpp = tree->AddChild(src, std::vector<std::wstring>{ L"ui.cpp", L"8 KB", L"源文件" });
        uiCpp->icon = L"\u2022"; uiCpp->checkable = true; uiCpp->checkState = TreeNode::CheckState::Unchecked;
        auto docs = tree->AddChild(proj, std::vector<std::wstring>{ L"docs", L"", L"文件夹" });
        docs->icon = L"\u25A0"; docs->checkable = true; docs->checkState = TreeNode::CheckState::Unchecked;
        tree->AddChild(docs, std::vector<std::wstring>{ L"README.md", L"4 KB", L"文本" })->icon = L"\u2022";
        tree->AddChild(docs, std::vector<std::wstring>{ L"API.md", L"20 KB", L"文本" })->icon = L"\u2022";
        auto buildDir = tree->AddRoot(std::vector<std::wstring>{ L"build", L"", L"文件夹" });
        buildDir->icon = L"\u25A0";
        tree->AddChild(buildDir, std::vector<std::wstring>{ L"ZufyUI.exe", L"600 KB", L"程序" })->icon = L"\u2022";
        tree->ExpandAll();
        tree->SetSelectedNode(proj);
        auto tv7 = tree.shared();

        auto info = ZLbl(L"选中 1 个节点").shared();
        tv7->Connect(tv7->SelectionChangedMulti, [info](std::vector<std::shared_ptr<TreeNode>> nodes) {
            info->SetText(L"选中 " + std::to_wstring(nodes.size()) + L" 个节点"); });
        tv7->Connect(tv7->ItemCheckStateChanged, [info](std::shared_ptr<TreeNode> node, TreeNode::CheckState st) {
            info->SetText((node->columns.empty() || !node->columns[0] ? std::wstring() : node->columns[0]->GetText()) +
                          (st == TreeNode::CheckState::Checked ? L" 已勾选" :
                           (st == TreeNode::CheckState::PartiallyChecked ? L" 部分勾选" : L" 取消勾选"))); });
        tv7->Connect(tv7->ItemDoubleClicked, [](std::shared_ptr<TreeNode> node) {
            ZuiInfo(L"双击节点", (node->columns.empty() || !node->columns[0] ? std::wstring() : node->columns[0]->GetText())); });


        // 需要改自己文字的三个按钮：捕获裸指针，避免 对象→信号→lambda→shared_ptr→对象 引用环
        auto bCheckMode = ZBtn(L"勾选:联动").shared();
        bCheckMode->Connect(bCheckMode->Clicked, [tv7, b = bCheckMode.get()]() {
            bool indep = (tv7->GetCheckMode() == TreeView::CheckMode::Independent);
            tv7->SetCheckMode(indep ? TreeView::CheckMode::Linked : TreeView::CheckMode::Independent);
            b->SetText(indep ? L"勾选:联动" : L"勾选:独立"); });
        auto bMarquee = ZBtn(L"框选:开").shared();
        bMarquee->Connect(bMarquee->Clicked, [tv7, b = bMarquee.get()]() {
            bool on = tv7->IsMarqueeEnabled();
            tv7->SetMarqueeEnabled(!on);
            b->SetText(!on ? L"框选:开" : L"框选:关"); });
        auto bSync = ZBtn(L"框选同步勾选:关").shared();
        bSync->Connect(bSync->Clicked, [tv7, b = bSync.get()]() {
            bool on = tv7->IsMarqueeCheckSync();
            tv7->SetMarqueeCheckSync(!on);
            b->SetText(!on ? L"框选同步勾选:开" : L"框选同步勾选:关"); });

        auto btnCol = ZCol().spacing(8.0f)
            .add(ZBtn(L"展开全部").on<&Button::Clicked>([tv7]() { tv7->ExpandAll(); }))
            .add(ZBtn(L"折叠全部").on<&Button::Clicked>([tv7]() { tv7->CollapseAll(); }))
            .add(ZBtn(L"添加节点").on<&Button::Clicked>([tv7]() {
                auto sel = tv7->GetSelectedNode();
                if (sel) {
                    auto n = tv7->AddChild(sel, std::vector<std::wstring>{ L"新节点", L"-", L"新建" });
                    n->icon = L"\u2022";
                    tv7->ExpandNode(sel, true);
                }
                else {
                    auto n = tv7->AddRoot(std::vector<std::wstring>{ L"新节点", L"-", L"根" });
                    n->icon = L"\u25A0";
                } }))
            .add(ZBtn(L"删除选中").on<&Button::Clicked>([tv7]() {
                auto nodes = tv7->GetSelectedNodes();
                for (auto& n : nodes) tv7->RemoveNode(n); }))
            .add(ZBtn(L"按名称排序").on<&Button::Clicked>([tv7]() {
                tv7->SortChildren(nullptr, true, [](const std::shared_ptr<TreeNode>& a, const std::shared_ptr<TreeNode>& b) {
                    const std::wstring ta = (a->columns.empty() || !a->columns[0]) ? L"" : a->columns[0]->GetText();
                    const std::wstring tb = (b->columns.empty() || !b->columns[0]) ? L"" : b->columns[0]->GetText();
                    return ta < tb;   // 按首列文本排序（原来比较 shared_ptr 是指针地址）
                }); }))
            .add(ZBtn(L"全选").on<&Button::Clicked>([tv7]() { tv7->SelectAll(); }))
            .add(bCheckMode).add(bMarquee).add(bSync);

        auto col = ZCol().spacing(8.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 7);


        AddSection(col, L"树形内容：三态勾选 / 多选 / 图标 / 框选");
        col->AddChild(ZRow(tv7, btnCol.shared()).spacing(12.0f).shared());
        AddSection(col, L"交互结果");
        col->AddChild(info);

        SetScrollablePage(page7, col.shared());
    }
    };

    // ---------- 页面8：图像与图标（DSL 重排）----------
    // 图标色一律取主题角色（原来硬编码 → 切深色主题后不变）
    demoPageBuilders[8] = [&]() {
    auto page8 = demoPages[8];
    {
        using namespace ::ZufyUI::dsl;


        const Color kIconText  = ThemeColor(ThemeRole::Text);
        const Color kIconBlue  = ThemeColor(ThemeRole::Accent);
        const Color kIconRed   = ThemeColor(ThemeRole::Danger);
        const Color kIconGreen = ThemeColor(ThemeRole::Success);
        const Color kIconAmber = ThemeColor(ThemeRole::Warning);

        auto iconLabel = [](const std::wstring& t, Icon ic, Color c) {
            return ZLbl(t).apply([ic, c](Label& l) { l.SetIcon(ic); l.SetIconColor(c); });
        };
        auto iconButton = [](const std::wstring& t, Icon ic, float w = 0.0f) {
            auto r = ZBtn(t).apply([ic](Button& b) { b.SetIcon(ic); });
            if (w > 0.0f) r.width(w);
            return r;
        };
        auto mkImg = [](const std::wstring& caption, std::shared_ptr<Image> img) {
            auto l = ZLbl(caption);
            if (img) { l->SetImage(img); l->SetIconSize(48, 48); }
            return l;
        };

        // 内嵌 base64（1x1 PNG），演示从 base64 加载
        std::shared_ptr<Image> base = Image::FromBase64(
            "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAKIAAACqCAYAAAAuoZR2AAAAAXNSR0IArs4c6QAAAARnQU1BAACxjwv8YQUAAAAJcEhZcwAAHYcAAB2HAY/l8WUAAAhXSURBVHhe7d2xauNKFAbgs7fRiwRCMKRR5ycwpLC7dAvq3KW5uNxiS7GNOneB7dLFRUBPkC7NggiBeRFV9xaOk11ZnjPSzBmdHf8fqHGIxxn9njMajZ0vbdv+RwAT+6f7AMAUEERQAUEEFRBEUAFBBBUQRFABQQQVEERQAUEEFRBEUAFBBBUQRFABQQQVEERQAUEEFRBEUOGLto2x9Tqj5X330cDykprnO7roPg6TUTYi1vQoHUIiym9vEEJldAWxfiT5HOZ0e4MYaqMqiHWc4ZCQQ30UBRFl+ZzpCSLK8llTE0SU5fOmZPmmpnW2jDAiBsQtAdVrykKuQ2lrLzAdI6JTWc6pbFpq2xFHU1LefTpJpqJ5yFBwYrcnQEUQncqyR1k1Tw/00n3Q1/XlydEi9fYkKAii29Wyz9WueQ1+mii/Ov1qUm9PwvRBdCzL4692Db396j7my/Z6Um9PxuRBlC7LRIaCDxjFN7o7+XpSb0/GxEGUL8tk3sg2YORlc3xxwx3bRfdpPqXenpBpgyhelvmJ/PXl+Ofuk3p7UiYNonxZ5ibyBa0Cv/lTb0/KhEGMUJa5iXx+5fHcfVJvT850QYxQltmJfPC1stTbkzNZEGOUZXYiH3qtLPX2BE0URLeyTC8bmmUZZYOPOVUm/kQ+9fYkTRJEU313KMse3tfB7BP5nEIPGKm3J2mCIBp6erB1oL9itXCYyHuW/SOptycrfhDNE8nm8LBkEXsin3p7sqIHkZvXeCtWtM9h5Il86u0JixzEWGWZD/zLZtZzkWM55hWZ7pP8JvX2pMUNYrSyzE3kw0u9PWneQTx6Z9mO2cb6LvZ2KMvcRH4M65wr9fbkeQdRg+NdI8xEfgT7nCv19uQlEcQjTrcPh2BuNabeXgTeQTzay3biaEqXjy8VtOv5Xe7oMqHrFrNRNPX2Yoj0cVJD1XxGG66cFLtRmzKzLOs+BB763tzSvEdEJ45Xy4elFzg/UYLIrXnt/T2bOCG8CEF0XMT+WHqBcyQfRJRlcCAeRJRlcCEcxDhl+XMppyHrKlFeUtOz/DP+SLO9KcgGMXpZZu44BL+NlXp78YgGMXpZZu44BL+NlXp7EQkGMU5Z/h13xyH0ZzhSby8muSBGL8vc1qjwn+FIvb2YxIIYvSxzW6OCf4Yj9fbiEgpi/LIcfyKfentxyQRxgrIcfSKfenuRiQSx/uGyEztkWSaixYqK7mMHeUk/Q+9zSr29yCJtAwOwExkRAYZCEEEFBBFUQBBBBQQRVEAQQQUEEVRAEEEFBBFUQBBBBQQRVEAQQQUEEVRAEEEFBBFUQBBBBQQRVEAQQQUEEVRAEEEFBBFUQBBBBQQRVEAQQQUEEVRAEEEFBBFUQBBBBQQRVEAQQQUEEVRAEEEFBBFUQBBBBQQRVEAQQQUEEVRAEEEFBBFUQBBBBQQRVEAQQQUEEVRAEEEFBBFUQBCJqF5nlGX8sa67v5mWKfshzr/JrdeULW3/9nqgvKTm+W78f2w3Fc1nLv9T2qLYUbsd+A+n0Q8nyY+IpqJ5yM73YKr5/l3t2/lERPfL/XPNKzLdn/VBP1iJB9E8Pfj/sV3Xl8NGAVPRPMtotgn+SoheNjTL5lQxZwH9YCcfxNfwf3R+5d799TrQO9/qhR6e7GcA/WAnHERDb7+6j/nK6fbG5QQYquYZ6aiG6AeOeBCDDwTFN7pj+7+mdTajIRWo2LXUtpZjV3R/5Q/Xl7YXhX7gyAbRvJFtIMjL5vgP5Q72Cs1QNV+S0wCQl9S8Py/7tIvtx2toyrzzw4JWtt9HP7BEg8hN0Me+e2zqtcsIkFPZtNSOXPq4uHven4z30SEv/yVb/6MfeKLriPXaNjcpaNduR7/wPqaa81eEvmtvI6AfeIIjIjNBz6/CdoKp6KvKzkc/uBANonWCPnQNzMpQ9ZVbmihoN0nnox9cyAWRm6APWANj1T/Y+VCxC1v+nKEfnIgFMd4E3VD1/eQEbK/Y8VeDQtAPbuSCaK1HOQUbCMwTPdiaooJ2E/Y++sGNUBC5CfotOd0UcFD/sM+JfJYU/KEfXIkF0ToQBJug1/RorUaut8GkoB9cyQQx1gS9frTfOXAYcT62RA0+HHaaoB+ciQSRm6C/bGY9f5DlOLHXzVjrHlF+e2MfcVzW3E7id5qgH9zJBNFaj8Kxt+NQjsyrNSi+7K8vHHs70/eDC4EgMhP0MXrnUty86Jq4lZHa/gQs+9IL+mEIkSBa36AjjJpLhb51doRbekE/DBE+iNzEebATpYW5EOgfPUJiRhr0wyDBg8hNnAdz2gA6zmLbs8/v42joaLvd75iRBv0wjPc2sCzLug/BGWvbtvuQk+AjIsAYCCKogCCCCggiqIAgggreQXS/zP/8yGKo4/jjjF3vn1Lr+V3rwXx21/7Z3/Puh7G8g/iJuZMgsLB6cXNL9lPwQpvZmoZ+i5p9DZC7k4B+GCNcEJk7CaNuT3EubujWfgaI6J6WQ77Tj92JwtxJQD+MEiyI9ndPmBvjxy7o7pu9fBzcL/dbqU6eiPdvymK/qKhYWXc6ox/GCRdEaz0KO4z/YbElZirzh8OJODq4jn/HjWjoh3ECBZHZ8uSwQ9jHYtsOOgk+7CMa+mGsYEG0DgQCE/SuOCeB+5Ih9MNYYYI4xQS9x2LLLzmMlpfUcN9Rg34YLUwQFys6+WfnJf2U2r/U5/C1aYFOxMdamcvXdKAfRvPeBvZ3qGmduX1XYF429BwzMFHp7YczCSJoF6Y0A3hCEEEFBBFUQBBBBQQRVEAQQQUEEVRAEEEFBBFUQBBBBQQRVEAQQQUEEVRAEEEFBBFUQBBBBQQRVEAQQQUEEVRAEEEFBBFU+B+chozQXr4A2QAAAABJRU5ErkJggg==");

        auto col = ZCol().spacing(10.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 8);


        AddSection(col, L"图像（WIC 解码 + Direct2D GPU 绘制/变换）");
        col->AddChild(ZRow(
            mkImg(L"原图（放大）", base ? base->Scaled(48, 48) : nullptr),
            mkImg(L"旋转 45°", base ? base->Scaled(48, 48)->Rotated(45) : nullptr),
            mkImg(L"水平镜像", base ? base->Scaled(48, 48)->Mirrored(true, false) : nullptr)
        ).spacing(20.0f).shared());

        // 嵌套 Label：外层带图标，内层是子 Label（内联横排）
        auto outer = ZLbl(L"嵌套 Label：");
        auto inner = ZLbl(L"我是内层 Label（红色）").textColor(kIconRed);
        outer->AddChild(inner.shared());
        if (base) { outer->SetImage(base->Scaled(20, 20)); outer->SetIconSize(20, 20); }
        col->AddChild(outer.shared());
        col->AddChild(ZLbl(L"提示：可从文件/资源/DLL/base64 加载，支持缩放、旋转、镜像、裁剪、编码保存。").shared());

        AddSection(col, L"图标系统：FontIcon（系统图标字体；Win11 = Segoe Fluent Icons / Win10 = Segoe MDL2 Assets，自动回退）");
        col->AddChild(ZRow(
            ZGlyph(Icon::Home, 16.0f, kIconText), ZGlyph(Icon::Search, 16.0f, kIconBlue),
            ZGlyph(Icon::Settings, 16.0f, kIconText), ZGlyph(Icon::Favorite, 16.0f, kIconRed),
            ZGlyph(Icon::Add, 16.0f, kIconGreen), ZGlyph(Icon::Delete, 16.0f, kIconRed),
            ZGlyph(Icon::Edit, 16.0f, kIconText), ZGlyph(Icon::Copy, 16.0f, kIconText),
            ZGlyph(Icon::Info, 16.0f, kIconBlue), ZGlyph(Icon::Warning, 16.0f, kIconAmber),
            ZGlyph(Icon::Error, 16.0f, kIconRed), ZGlyph(Icon::Success, 16.0f, kIconGreen),
            ZGlyph(Icon::Person, 16.0f, kIconText), ZGlyph(Icon::Folder, 16.0f, kIconAmber),
            ZGlyph(Icon::Image, 16.0f, kIconBlue), ZGlyph(Icon::ChevronRight, 16.0f, kIconText)
        ).spacing(14.0f).shared());

        AddSection(col, L"同一图标的不同大小（字号 = 图标大小）");
        col->AddChild(ZRow(
            ZGlyph(Icon::Settings, 14.0f, kIconBlue), ZGlyph(Icon::Settings, 20.0f, kIconBlue),
            ZGlyph(Icon::Settings, 28.0f, kIconBlue), ZGlyph(Icon::Settings, 40.0f, kIconBlue)
        ).spacing(18.0f).shared());

        AddSection(col, L"图标 + 文字 / Label·Button 内置字形图标（不需要外部 FontIcon）");
        col->AddChild(ZRow(ZGlyph(Icon::Folder, 18.0f, kIconAmber), ZLbl(L"图标 + 文字（Row 自由组合）")).spacing(6.0f).shared());
        col->AddChild(ZRow(
            iconLabel(L"内置图标标签", Icon::Folder, kIconAmber),
            iconLabel(L"邮件", Icon::Mail, kIconBlue),
            iconLabel(L"成功", Icon::Success, kIconGreen)
        ).spacing(16.0f).shared());
        col->AddChild(ZRow(
            iconButton(L"新建", Icon::Add), iconButton(L"刷新", Icon::Refresh),
            iconButton(L"删除", Icon::Delete), iconButton(L"关闭", Icon::Close),
            iconButton(L"", Icon::More, 40.0f)          // 纯图标按钮
        ).spacing(8.0f).shared());
        col->AddChild(ZLbl(L"图标用系统字体（Win11 Segoe Fluent Icons / Win10 Segoe MDL2 Assets）；Icon 枚举值即码点，字号决定大小。").shared());

        SetScrollablePage(page8, col.shared());
    }
    };

    // ---------- 页面9：多窗口 / 托盘 / 任务栏（DSL 重排）----------
    demoPageBuilders[9] = [&]() {
    auto page9 = demoPages[9];
    {
        using namespace ::ZufyUI::dsl;

        auto col = ZCol().spacing(10.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 9);


        auto ownedPolicy = std::make_shared<Window::OwnedMinimizePolicy>(Window::OwnedMinimizePolicy::Hide);
        auto tcombo = std::make_shared<ComboBox>();
        tcombo->AddItem(L"方案1：不处理");
        tcombo->AddItem(L"方案2：最小化则隐藏");
        tcombo->AddItem(L"方案3：禁用最小化");
        tcombo->SetPlaceholder(L"选择 owned 子窗口的最小化方案");
        tcombo->Connect(tcombo->SelectionChanged, [w = &win, ownedPolicy](int idx) {
            if (idx < 0) return;
            *ownedPolicy = (Window::OwnedMinimizePolicy)idx;
            for (auto* c : w->GetOwnedWindows()) c->SetOwnedMinimizePolicy(*ownedPolicy);
            });
        tcombo->SetSelectedIndex(1);

        auto tbtn = std::make_shared<Button>(L"新建独立窗口");
        tbtn->Connect(tbtn->Clicked, []() {
            static int n = 0;
            auto w = Application::Instance().CreateWindow(360, 240, L"动态窗口");
            if (w) {
                w->GetRootColumnBox()->AddChild(std::make_shared<Label>(L"动态创建的窗口 " + std::to_wstring(++n)));
                static std::vector<std::shared_ptr<Window>> keep;
                keep.push_back(w);
                w->Show();
            }
            });

        auto tchildBtn = std::make_shared<Button>(L"子窗口 (owned)");
        tchildBtn->Connect(tchildBtn->Clicked, [w = &win, ownedPolicy]() {
            auto c = Application::Instance().CreateWindow(360, 240, L"子窗口 (owned)", w);
            if (c) {
                c->SetOwnedMinimizePolicy(*ownedPolicy);
                c->GetRootColumnBox()->AddChild(std::make_shared<Label>(L"这是主窗口的 owned 子窗口"));
                static std::vector<std::shared_ptr<Window>> keep;
                keep.push_back(c);
                c->Show();
            }
            });

        auto tshowBtn = std::make_shared<Button>(L"显示并置顶所有子窗口");
        tshowBtn->Connect(tshowBtn->Clicked, [w = &win]() {
            for (auto* c : w->GetOwnedWindows()) { c->Show(); c->Raise(); }
            });

        auto tmodalBtn = std::make_shared<Button>(L"模态窗口");
        tmodalBtn->Connect(tmodalBtn->Clicked, [w = &win]() {
            auto m = Application::Instance().CreateWindow(320, 200, L"模态窗口", w);
            if (!m) return;
            auto r = m->GetRootColumnBox();
            r->AddChild(std::make_shared<Label>(L"模态窗口：所有者被禁用，关闭后恢复"));
            auto ok = std::make_shared<Button>(L"关闭");
            ok->Connect(ok->Clicked, [mp = m.get()]() { mp->Close(); });
            r->AddChild(ok);
            static std::vector<std::shared_ptr<Window>> keep;
            keep.push_back(m);
            m->Show();
            m->RunModal(w);
            });

        // 弹窗结果会显示在这里
        auto mbResult = std::make_shared<Label>(L"（弹窗结果会显示在这里）");

        // 按钮文本库默认英文；这里切成中文演示（SetLanguage / SetButtonText）
        MessageBox::SetLanguage(MessageBox::Lang::Chinese);

        auto tmsgBtn = std::make_shared<Button>(L"消息框 (预设 FastButton)");
        tmsgBtn->Connect(tmsgBtn->Clicked, [w = &win, mbResult]() {
            MessageBox box(w, L"提示",
                L"这是一个 ZufyUI 消息框：图标 + 文字 + 按钮。\n按钮用 FastButton 位标志组合，结果可按位判定。",
                MessageBox::Icon::Info, FastButton::Yes | FastButton::No | FastButton::Cancel);
            FastButton r = box.GetResult();
            if (mbResult) mbResult->SetText(L"预设弹窗：你点了「" + MessageBox::ButtonLabel(r) + L"」" +
                (HasFlag(r, FastButton::Yes) ? L"（Yes 位命中）" : L""));
            });

        // 自定义样式①：输入框（内容直接传控件；按钮仍由 MessageBox 提供）
        auto tinputBtn = std::make_shared<Button>(L"弹窗：输入框");
        tinputBtn->Connect(tinputBtn->Clicked, [w = &win, mbResult]() {
            auto edit = std::make_shared<TextBox>();
            edit->SetPlaceholder(L"请输入名称…");
            MessageBox box(w, L"输入", edit, MessageBox::Icon::None, FastButton::OK | FastButton::Cancel);
            if (mbResult) mbResult->SetText(L"输入框弹窗：你点了「" + MessageBox::ButtonLabel(box.GetResult()) +
                L"」，输入内容「" + edit->GetText() + L"」");
            });

        // 自定义样式②：三个开关
        auto tswitchBtn = std::make_shared<Button>(L"弹窗：三个开关");
        tswitchBtn->Connect(tswitchBtn->Clicked, [w = &win, mbResult]() {
            auto col = std::make_shared<ColumnBox>();
            col->SetSpacing(8.0f);
            auto s1 = std::make_shared<ToggleSwitch>(true);
            auto s2 = std::make_shared<ToggleSwitch>(false);
            auto s3 = std::make_shared<ToggleSwitch>(true);
            col->AddChild(s1); col->AddChild(s2); col->AddChild(s3);
            MessageBox box(w, L"三个开关", col, MessageBox::Icon::None, FastButton::OK | FastButton::Cancel);
            if (mbResult) mbResult->SetText(std::wstring(L"开关弹窗：") + (s1->IsOn() ? L"开" : L"关") + L"/" +
                (s2->IsOn() ? L"开" : L"关") + L"/" + (s3->IsOn() ? L"开" : L"关") +
                L"，你点了「" + MessageBox::ButtonLabel(box.GetResult()) + L"」");
            });

        // 自定义样式③：密集交叉测试（把嵌套页那段布局直接塞进弹窗）
        auto tdenseBtn = std::make_shared<Button>(L"弹窗：密集交叉测试");
        tdenseBtn->Connect(tdenseBtn->Clicked, [w = &win, mbResult]() {
            auto grid = std::make_shared<GridLayout>();
            grid->SetSpacing(6, 6);
            auto l1 = std::make_shared<Label>(L"密集交叉测试：多个下拉框与控件混合");
            grid->AddChild(l1, 0, 0, 1, 4);
            auto c1 = std::make_shared<ComboBox>();
            c1->AddItem(L"选项1-A"); c1->AddItem(L"选项1-B"); c1->AddItem(L"选项1-C");
            grid->AddChild(c1, 1, 0);
            auto bA = std::make_shared<Button>(L"按钮A"); grid->AddChild(bA, 1, 1);
            auto c2 = std::make_shared<ComboBox>();
            c2->AddItem(L"选项2-A"); c2->AddItem(L"选项2-B");
            grid->AddChild(c2, 1, 2);
            auto st1 = std::make_shared<Label>(L"状态1"); grid->AddChild(st1, 1, 3);
            auto l2 = std::make_shared<Label>(L"固定文本"); grid->AddChild(l2, 2, 0);
            auto c3 = std::make_shared<ComboBox>();
            c3->AddItem(L"选项3-A"); c3->AddItem(L"选项3-B");
            grid->AddChild(c3, 2, 1);
            auto sl = std::make_shared<::ZufyUI::Slider>(); grid->AddChild(sl, 2, 2);
            auto bB = std::make_shared<Button>(L"按钮B"); grid->AddChild(bB, 2, 3);
            MessageBox box(w, L"密集交叉测试", grid, MessageBox::Icon::None, FastButton::OK | FastButton::Cancel);
            if (mbResult) mbResult->SetText(L"密集弹窗：你点了「" + MessageBox::ButtonLabel(box.GetResult()) + L"」");
            });

        // 独立右键菜单：不绑定任何窗口，ShowAtCursor 在鼠标处弹出（托盘菜单将复用这套）
        auto tmenuBtn = std::make_shared<Button>(L"独立弹出菜单 (ShowAtCursor)");
        tmenuBtn->Connect(tmenuBtn->Clicked, [mbResult]() {
            auto menu = std::make_shared<::ZufyUI::Menu>();
            static bool showIcon = true;
            menu->AddCheckItemCb(L"显示图标", showIcon, [mbResult](bool on) {
                showIcon = on;
                if (mbResult) mbResult->SetText(on ? L"菜单：显示图标 = 勾选" : L"菜单：显示图标 = 取消");
                });
            static int viewMode = 0;   // 0 列表 / 1 网格（单选）
            menu->AddCheckItemRadio(L"列表视图", viewMode == 0, [mbResult](bool) { viewMode = 0; if (mbResult) mbResult->SetText(L"菜单：列表视图"); });
            menu->AddCheckItemRadio(L"网格视图", viewMode == 1, [mbResult](bool) { viewMode = 1; if (mbResult) mbResult->SetText(L"菜单：网格视图"); });
            menu->AddSeparator();
            menu->AddItem(L"菜单项 A", [mbResult]() { if (mbResult) mbResult->SetText(L"独立菜单：菜单项 A"); }, 101);
            menu->AddItem(L"默认项(回车)", [mbResult]() { if (mbResult) mbResult->SetText(L"独立菜单：默认项"); }, 102);
            menu->items.back()->isDefault = true;
            menu->items.back()->shortcut = L"Enter";
            menu->AddItem(L"复制", nullptr, 103);
            menu->items.back()->shortcut = L"Ctrl+C";
            menu->AddItem(L"删除", nullptr, 104);
            menu->items.back()->danger = true;
            menu->AddItem(L"禁用项", nullptr, 105);
            menu->items.back()->enabled = false;
            menu->AddSeparator();
            auto sub = std::make_shared<::ZufyUI::Menu>();
            sub->AddItem(L"子项 1", nullptr, 201);
            sub->AddItem(L"子项 2", nullptr, 202);
            menu->AddSubmenu(L"子菜单", sub);
            // 演示：菜单项自定义背景色 / 文字色
            if (menu->items.size() > 6) {
                menu->items[4]->bgColor = Color(0.85f, 0.93f, 1.0f, 1.0f);      // 菜单项 A：浅蓝底
                menu->items[6]->textColor = Color(0.10f, 0.60f, 0.25f, 1.0f);    // 复制：绿字
            }
            // 另一条结果通道：id
            menu->ItemSelected.connect([mbResult](int id) {
                if (mbResult) mbResult->SetText(L"独立菜单：ItemSelected id=" + std::to_wstring(id));
                }, ConnectionThread::CurrentThread, nullptr);
            menu->ShowAtCursor();
            });

        // 托盘图标 / 任务栏状态 / 统一窗口图标
        static TrayIcon s_tray;
        // 托盘左键单击回调：弹一个 ZUI 消息框
        s_tray.Clicked.connect([w = &win, mbResult]() {
            MessageBox box(w, L"托盘", L"托盘图标被左键单击了。", MessageBox::Icon::Info,
                       FastButton::OK | FastButton::Cancel);
            if (mbResult) mbResult->SetText(std::wstring(L"托盘点击 → 消息框，你点了「") +
                MessageBox::ButtonLabel(box.GetResult()) + L"」");
            }, ConnectionThread::CurrentThread, nullptr);
        // 气泡通知被点击 → 也弹消息框
        s_tray.BalloonClicked.connect([w = &win, mbResult]() {
            MessageBox box(w, L"通知", L"你点击了那条托盘通知（toast）。", MessageBox::Icon::Info,
                       FastButton::OK);
            if (mbResult) mbResult->SetText(std::wstring(L"通知点击 → 消息框，你点了「") +
                MessageBox::ButtonLabel(box.GetResult()) + L"」");
            }, ConnectionThread::CurrentThread, nullptr);
        // 应用图标（从 exe 资源加载，不依赖外部文件）
        auto loadAppImage = []() -> std::shared_ptr<Image> {
            return Image::FromResource(IDI_APPICON, RT_GROUP_ICON);
        };

        // 保证"无论从哪个按钮添加托盘，右键都有菜单"（否则 menu_ 为空 → 右键不弹菜单）
        {
            auto trayMenu = std::make_shared<::ZufyUI::Menu>();
            trayMenu->AddItem(L"显示并激活 (2→3→1)", [w = &win]() { w->ShowActivate(Window::ActivateMode::All); });
            trayMenu->AddItem(L"提升到 Z 序", [w = &win]() { w->ShowActivate(Window::ActivateMode::Raise); });
            trayMenu->AddItem(L"闪烁任务栏", [w = &win]() { w->Flash(5); });
            trayMenu->AddSeparator();
            trayMenu->AddItem(L"退出", [w = &win]() { w->Close(); });
            s_tray.SetMenu(trayMenu);
        }

        auto trayBtn = std::make_shared<Button>(L"托盘图标：添加/移除");
        trayBtn->Connect(trayBtn->Clicked, [mbResult, w = &win, loadAppImage]() {
            if (!s_tray.IsAdded()) {
                auto menu = std::make_shared<::ZufyUI::Menu>();
                menu->AddItem(L"显示并激活 (2→3→1)", [w]() { w->ShowActivate(Window::ActivateMode::All); });
                menu->AddItem(L"仅提升 Z 序", [w]() { w->ShowActivate(Window::ActivateMode::Raise); });
                menu->AddItem(L"闪烁任务栏", [w]() { w->Flash(5); });
                menu->AddSeparator();
                menu->AddItem(L"退出", [w]() { w->Close(); });
                s_tray.SetMenu(menu);
                bool ok = s_tray.Add(loadAppImage(), L"ZufyUI 托盘演示");   // 库自带 Image
                if (mbResult) mbResult->SetText(ok ? L"托盘：已添加（右键看菜单，悬停看提示）" : (L"托盘：添加失败：" + s_tray.GetLastErrorText()));
            }
            else {
                s_tray.Remove();
                if (mbResult) mbResult->SetText(L"托盘：已移除");
            }
            });

        auto trayToastBtn = std::make_shared<Button>(L"托盘气泡(→toast) 循环主图标");
        trayToastBtn->Connect(trayToastBtn->Clicked, [mbResult, loadAppImage]() {
            if (!s_tray.IsAdded()) s_tray.Add(loadAppImage(), L"ZufyUI");
            static const TrayIcon::BalloonIcon kinds[] = {
                TrayIcon::BalloonIcon::Custom, TrayIcon::BalloonIcon::Info,
                TrayIcon::BalloonIcon::Warning, TrayIcon::BalloonIcon::Error,
                TrayIcon::BalloonIcon::None };
            static const wchar_t* names[] = { L"自定义(应用图标)", L"信息", L"警告", L"错误", L"不显示" };
            static int k = 0;
            int cur = k % 5; ++k;
            s_tray.ShowBalloon(L"ZufyUI",
                std::wstring(L"主图标 = ") + names[cur] + L"，Win10/11 会显示成 toast。", kinds[cur]);
            if (mbResult) mbResult->SetText(std::wstring(L"已发送托盘气泡，主图标=") + names[cur]);
            });

        auto trayBadgeRow = std::make_shared<RowBox>();
        trayBadgeRow->SetSpacing(8.0f);
        trayBadgeRow->AddChild(std::make_shared<Label>(L"托盘徽章"));
        auto trayBadgeSw = std::make_shared<ToggleSwitch>(false);
        trayBadgeSw->Connect(trayBadgeSw->Toggled, [mbResult, loadAppImage](bool on) {
            if (!s_tray.IsAdded()) s_tray.Add(loadAppImage(), L"ZufyUI");
            if (on) s_tray.SetBadge(); else s_tray.ClearBadge();
            if (mbResult) mbResult->SetText(on ? L"托盘徽章：开（右下角红点）" : L"托盘徽章：关");
            });
        trayBadgeRow->AddChild(trayBadgeSw);

        auto progRow = std::make_shared<RowBox>();
        progRow->SetSpacing(8.0f);
        progRow->AddChild(std::make_shared<Label>(L"任务栏进度"));
        auto progSlider = std::make_shared<::ZufyUI::Slider>();
        progSlider->SetRange(0, 100);
        progSlider->SetWidth(200);
        progSlider->Connect(progSlider->ValueChanged, [mbResult, w = &win](float v) {
            int p = (int)(v + 0.5f);
            if (p <= 0) w->SetTaskbarProgress(Window::TaskbarProgress::None);
            else w->SetTaskbarProgress(Window::TaskbarProgress::Normal, (ULONGLONG)p, 100);
            if (mbResult) mbResult->SetText(L"任务栏进度：" + std::to_wstring(p) + L"%");
            });
        progRow->AddChild(progSlider);

        auto appIconBtn = std::make_shared<Button>(L"统一设置应用图标(项目自带图标)");
        appIconBtn->Connect(appIconBtn->Clicked, [mbResult, w = &win, loadAppImage]() {
            w->SetAppIcon(loadAppImage());   // 库自带 Image，直接传
            if (mbResult) mbResult->SetText(L"已用项目自带图标统一设置（原生 + 自定义标题栏）");
            });

        auto tbBadgeRow = std::make_shared<RowBox>();
        tbBadgeRow->SetSpacing(8.0f);
        tbBadgeRow->AddChild(std::make_shared<Label>(L"任务栏覆盖徽章"));
        auto tbBadgeSw = std::make_shared<ToggleSwitch>(false);
        tbBadgeSw->Connect(tbBadgeSw->Toggled, [mbResult, w = &win, loadAppImage](bool on) {
            if (on) w->SetTaskbarOverlayIcon(loadAppImage(), L"徽章");
            else w->ClearTaskbarOverlayIcon();
            if (mbResult) mbResult->SetText(on ? L"任务栏覆盖徽章：开（看任务栏按钮右下角）" : L"任务栏覆盖徽章：关");
            });
        tbBadgeRow->AddChild(tbBadgeSw);

        auto tbIconRow = std::make_shared<RowBox>();
        tbIconRow->SetSpacing(8.0f);
        tbIconRow->AddChild(std::make_shared<Label>(L"标题栏图标"));
        tbIconRow->AddChild(std::make_shared<Label>(L"徽章"));
        auto tbIconBadgeSw = std::make_shared<ToggleSwitch>(false);
        tbIconBadgeSw->Connect(tbIconBadgeSw->Toggled, [w = &win, loadAppImage](bool on) {
            w->SetAppIcon(loadAppImage());
            if (auto tb = std::dynamic_pointer_cast<TitleBar>(w->GetCustomTitleBar())) {
                if (on) tb->SetIconBadge(true); else tb->ClearIconBadge();
            }
            });
        tbIconRow->AddChild(tbIconBadgeSw);
        tbIconRow->AddChild(std::make_shared<Label>(L"进度"));
        auto tbIconProgSlider = std::make_shared<::ZufyUI::Slider>();
        tbIconProgSlider->SetRange(0, 100);
        tbIconProgSlider->SetWidth(160);
        tbIconProgSlider->Connect(tbIconProgSlider->ValueChanged, [w = &win, loadAppImage](float v) {
            w->SetAppIcon(loadAppImage());
            if (auto tb = std::dynamic_pointer_cast<TitleBar>(w->GetCustomTitleBar())) {
                float p = clamp(v / 100.0f, 0.0f, 1.0f);
                if (p <= 0.001f) tb->ClearIconProgress(); else tb->SetIconProgress(p);
            }
            });
        tbIconRow->AddChild(tbIconProgSlider);

        auto thumbBarBtn = std::make_shared<Button>(L"缩略图工具栏(库自带Image)");
        thumbBarBtn->Connect(thumbBarBtn->Clicked, [mbResult, w = &win, loadAppImage]() {
            std::vector<std::pair<Window::ThumbButtonId, std::wstring>> bs = {
                { Window::ThumbButtonId::Prev, L"上一个" },
                { Window::ThumbButtonId::Play, L"播放" },
                { Window::ThumbButtonId::Pause, L"暂停" },
                { Window::ThumbButtonId::Next, L"下一个" } };
            std::vector<std::shared_ptr<Image>> imgs = {
                loadAppImage(), loadAppImage(), loadAppImage(), loadAppImage() };
            w->SetThumbButtons(bs, imgs);
            static bool thumbHooked = false;
            if (!thumbHooked) {   // 每个缩略图按钮点击 → 弹窗提示是哪一个
                thumbHooked = true;
                w->ThumbButtonClicked.connect([w, mbResult](Window::ThumbButtonId id) {
                    const wchar_t* names[] = { L"播放", L"暂停", L"上一个", L"下一个", L"未知" };
                    int idx = (int)id; if (idx < 0 || idx > 3) idx = 4;
                    MessageBox box(w, L"缩略图按钮", std::wstring(L"点击了：") + names[idx],
                                   MessageBox::Icon::Info, FastButton::OK);
                    if (mbResult) mbResult->SetText(std::wstring(L"缩略图按钮「") + names[idx] + L"」被点击");
                    }, ConnectionThread::CurrentThread, nullptr);
            }
            if (mbResult) mbResult->SetText(L"已设置缩略图工具栏（鼠标悬停任务栏按钮查看）");
            });

        auto jumpListBtn = std::make_shared<Button>(L"跳转列表：自定义任务/分类");
        jumpListBtn->Connect(jumpListBtn->Clicked, [mbResult, w = &win]() {
            std::vector<Window::JumpListItem> tasks = {
                { L"新建窗口", L"--new-window" },
                { L"打开设置", L"--settings" },
                { L"关于",     L"--about" },
            };
            std::vector<std::pair<std::wstring, std::vector<Window::JumpListItem>>> cats = {
                { L"常用操作", {
                    { L"打开项目 A", L"--open A" },
                    { L"打开项目 B", L"--open B" },
                } },
            };
            w->SetJumpList(tasks, cats, true);
            if (mbResult) mbResult->SetText(L"已写入跳转列表（右键任务栏按钮查看 Tasks / 常用操作 / 最近使用）");
            });


        auto tclose = std::make_shared<Button>(L"关闭主窗口");
        tclose->Connect(tclose->Clicked, [w = &win]() { w->Close(); });

        auto privacyStatus = std::make_shared<Label>(L"当前窗口允许捕获；未进入全屏。");
        auto windowPrivacy = std::make_shared<ComboBox>();
        windowPrivacy->AddItem(L"当前窗口：允许捕获");
        windowPrivacy->AddItem(L"当前窗口：排除截屏（WDA_EXCLUDEFROMCAPTURE）");
        windowPrivacy->AddItem(L"当前窗口：受保护监视器（WDA_MONITOR）");
        windowPrivacy->SetSelectedIndex(0);
        windowPrivacy->Connect(windowPrivacy->SelectionChanged,
            [w = &win, privacyStatus](int idx) {
                Window::DisplayAffinity affinity = Window::DisplayAffinity::Allow;
                if (idx == 1) affinity = Window::DisplayAffinity::ExcludeFromCapture;
                else if (idx == 2) affinity = Window::DisplayAffinity::MonitorOnly;
                bool ok = w->SetDisplayAffinity(affinity);
                privacyStatus->SetText(ok ? L"当前窗口隐私策略已应用。" : L"当前系统不支持该隐私策略。");
            });
        auto appPrivacy = std::make_shared<ComboBox>();
        appPrivacy->AddItem(L"整个应用：允许捕获");
        appPrivacy->AddItem(L"整个应用：排除截屏");
        appPrivacy->AddItem(L"整个应用：受保护监视器");
        appPrivacy->SetSelectedIndex(0);
        appPrivacy->Connect(appPrivacy->SelectionChanged,
            [privacyStatus](int idx) {
                Window::DisplayAffinity affinity = Window::DisplayAffinity::Allow;
                if (idx == 1) affinity = Window::DisplayAffinity::ExcludeFromCapture;
                else if (idx == 2) affinity = Window::DisplayAffinity::MonitorOnly;
                bool ok = Window::SetApplicationDisplayAffinity(affinity);
                privacyStatus->SetText(ok ? L"应用级隐私策略已应用到全部窗口。" : L"部分窗口或当前系统不支持该策略。");
            });
        auto fullscreenBtn = std::make_shared<Button>(L"切换无边框全屏（F11）");
        fullscreenBtn->Connect(fullscreenBtn->Clicked, [w = &win, privacyStatus]() {
            bool entered = w->ToggleFullscreen();
            privacyStatus->SetText(entered ? L"已切换到当前显示器全屏。" : L"全屏切换要求窗口已创建。");
        });
        win.Connect(win.FullscreenChanged, [privacyStatus](bool entered) {
            privacyStatus->SetText(entered ? L"当前窗口已覆盖显示器；按 F11 / Esc 退出。" : L"已恢复窗口位置、样式和标题栏。");
        });

        // ---- 按功能分节改成多张可折叠卡片（原来是一大块平铺，看着很乱）----
        auto addCard = [&col](const std::wstring& title, const std::wstring& sub, bool expanded, const Ref<ColumnBox>& body) {
            AddCollapsiblePanel(col, title, sub, expanded, body.shared());
        };

        AddSection(col, L"窗口生命周期与弹窗");
        addCard(L"多窗口 / owned 子窗口 / 模态", L"独立窗口 / 子窗口 / 模态 / 关闭主窗口", true,
                ZCol().spacing(8.0f)
                     .add(tcombo)
                     .add(ZRow(tbtn, tchildBtn).spacing(8.0f).shared())
                     .add(ZRow(tshowBtn, tmodalBtn).spacing(8.0f).shared())
                     .add(tclose)
                     .add(mbResult));

        AddSection(col, L"系统交互与隐私");
        addCard(L"窗口隐私 / 系统全屏", L"Win32 截屏保护；应用级或单窗口；无边框覆盖当前显示器", true,
                ZCol().spacing(8.0f)
                     .add(windowPrivacy)
                     .add(appPrivacy)
                     .add(fullscreenBtn)
                     .add(privacyStatus));

        addCard(L"消息框与自定义内容弹窗", L"预设按钮 / 输入框 / 三个开关 / 密集交叉", true,
                ZCol().spacing(8.0f)
                     .add(tmsgBtn)
                     .add(ZRow(tinputBtn, tswitchBtn).spacing(8.0f).shared())
                     .add(tdenseBtn));

        addCard(L"独立弹出菜单", L"ShowAtCursor：不绑定任何窗口，在鼠标处弹出", false,
                ZCol().spacing(8.0f).add(tmenuBtn));

        AddSection(col, L"Shell 集成：托盘、任务栏与标题栏");
        addCard(L"托盘图标 / 徽章 / 气泡通知", L"添加移除 / 气泡 toast / 右上角徽章", false,
                ZCol().spacing(8.0f)
                     .add(ZRow(trayBtn, trayToastBtn).spacing(8.0f).shared())
                     .add(trayBadgeRow));

        addCard(L"任务栏：进度 / 覆盖徽章", L"任务栏按钮上的进度条与右下角覆盖图标", false,
                ZCol().spacing(8.0f).add(progRow).add(tbBadgeRow));

        addCard(L"自定义标题栏：图标徽章 / 图标进度", L"标题栏图标上的红点与进度环", false,
                ZCol().spacing(8.0f).add(tbIconRow));

        addCard(L"缩略图工具栏 / 跳转列表 / 应用图标", L"任务栏悬停按钮 / 右键跳转列表 / 统一应用图标", false,
                ZCol().spacing(8.0f).add(thumbBarBtn).add(jumpListBtn).add(appIconBtn));

        SetScrollablePage(page9, col.shared());
    }
    };

    // ---------- 页面10：窗口属性（DSL 重排）----------
    demoPageBuilders[10] = [&]() {
    auto page10 = demoPages[10];
    {
        using namespace ::ZufyUI::dsl;

        auto backdropState = std::make_shared<Backdrop>(Backdrop::Acrylic);
        auto tintState = std::make_shared<DWORD>(0x80FFFFFFu);
        auto followTheme = std::make_shared<bool>(true);   // true = 底色跟随主题（不锁定为固定色）

        auto col = ZCol().spacing(8.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 10);

        const float kLabelW = 220.0f;   // 左侧说明列统一宽度，右侧控件对齐

        AddSection(col, L"背景材质与叠加色");
        // 背景模式（空 / 亚克力 / 云母）：颜色叠在这个背景之上
        auto backdropCombo = ZCombo().items({ L"空（透明）", L"亚克力", L"云母" }).fillWidth(true);
        backdropCombo->SetSelectedIndex(1);
        backdropCombo->Connect(backdropCombo->SelectionChanged, [w = &win, backdropState, tintState, followTheme](int idx) {
            if (idx < 0) return;
            *backdropState = (idx == 2) ? Backdrop::Mica : (idx == 1 ? Backdrop::Acrylic : Backdrop::None);
            if (*followTheme) w->SetBackdrop(*backdropState);                // 只换模式 → 底色继续跟主题
            else              w->SetBackdrop(*backdropState, *tintState);    // 已显式指定底色 → 保持
        });
        col->AddChild(ZRow(ZLbl(L"背景层（亚克力 / 云母 / 无）").minWidth(kLabelW), backdropCombo).spacing(10.0f).shared());

        // 背景叠加层（ARGB）：A = 能透出多少背景（0 全透、255 不透），RGB = 叠加颜色
        auto colorCombo = ZCombo().items({
            L"跟随主题（推荐：浅色白 / 深色黑）",
            L"全透明 0x00000000（透出背景）",
            L"白色不透明 0xFFFFFFFF（纯白，盖住背景）",
            L"白色 50%  0x80FFFFFF（半透明白 + 背景）",
            L"红色 50%  0x80FF0000（半透明红 + 背景）",
            L"深灰不透明 0xFF202020" }).fillWidth(true);
        colorCombo->SetSelectedIndex(0);
        colorCombo->Connect(colorCombo->SelectionChanged, [w = &win, backdropState, tintState, followTheme](int idx) {
            static const DWORD kColors[] = { 0x00000000u, 0xFFFFFFFFu, 0x80FFFFFFu, 0x80FF0000u, 0xFF202020u };
            if (idx < 0) return;
            if (idx == 0) { *followTheme = true; w->SetBackdrop(*backdropState); return; }   // 交回主题
            int k = idx - 1;
            if (k > 4) return;
            *followTheme = false;
            *tintState = kColors[k];
            w->SetBackdrop(*backdropState, *tintState);
        });
        col->AddChild(ZRow(ZLbl(L"背景叠加层（带 Alpha 的颜色）").minWidth(kLabelW), colorCombo).spacing(10.0f).shared());

        AddSection(col, L"窗口外框");
        col->AddChild(ZRow(ZLbl(L"使用自定义标题栏").minWidth(kLabelW),
            ZToggle(true).on<&ToggleSwitch::Toggled>([w = &win, titleBar](bool on) {
                if (on) w->SetCustomTitleBar(titleBar);
                else w->SetCustomTitleBar(nullptr); })
        ).spacing(10.0f).shared());
        col->AddChild(ZRow(ZLbl(L"标题栏可见 SetTitleBarVisible").minWidth(kLabelW),
            ZToggle(true).on<&ToggleSwitch::Toggled>([w = &win](bool on) { w->SetTitleBarVisible(on); })
        ).spacing(10.0f).shared());
        col->AddChild(ZRow(ZLbl(L"可调整大小 SetResizable").minWidth(kLabelW),
            ZToggle(true).on<&ToggleSwitch::Toggled>([w = &win](bool on) { w->SetResizable(on); })
        ).spacing(10.0f).shared());

        AddSection(col, L"渲染与转场");
        col->AddChild(ZRow(ZLbl(L"非阻塞 Present").minWidth(kLabelW),
            ZToggle(false).on<&ToggleSwitch::Toggled>([w = &win](bool on) { w->SetNonBlockingPresent(on); })
        ).spacing(10.0f).shared());
        col->AddChild(ZRow(ZLbl(L"高刷新帧节拍（需上方开启）").minWidth(kLabelW),
            ZToggle(false).on<&ToggleSwitch::Toggled>([w = &win](bool on) { w->SetDisplayFramePacing(on); })
        ).spacing(10.0f).shared());

        // 呈现 damage 策略可视化验收：默认 FullFrame；用户可逐窗口切换
        // TrackOnly / SkipUnchanged / PartialWhenSafe，并观察真实统计。
        auto damageInfo = ZLbl(L"呈现策略：FullFrame｜等待首帧统计…");
        damageInfo->SetTextOverflow(Label::TextOverflow::Ellipsis);
        auto damageMode = ZCombo().items({
            L"FullFrame（整窗）", L"TrackOnly（只统计）",
            L"SkipUnchanged（无变化跳过）", L"PartialWhenSafe（安全局部）" }).fillWidth(true);
        damageMode->SetSelectedIndex(3);
        auto acrylicPartial = ZToggle(true);
        auto damageOverlay = ZToggle(false);
        auto pulseLabel = ZLbl(L"局部脉冲目标 · 点击下方按钮切换颜色");
        pulseLabel->SetWidth(220.0f);
        auto pulseState = std::make_shared<int>(0);
        auto refreshDamageInfo = [w = &win, damageInfo, damageMode, acrylicPartial]() {
            auto d = w->GetPresentDamageStats();
            wchar_t buf[720];
            swprintf(buf, 720,
                L"策略 %d｜maxRects=%u｜scheduled=%llu full=%llu partial=%llu skipped=%llu rects=%llu/%llu(提交/规划) composedPx=%llu | fallback: layout=%llu theme=%llu anim=%llu request=%llu retry=%llu focus=%llu mode=%llu area=%llu custom=%llu overlay=%llu nodmg=%llu",
                damageMode->GetSelectedIndex(),
                (unsigned)w->GetPresentDamagePolicy().maxDirtyRects,
                (unsigned long long)d.framesScheduled,
                (unsigned long long)d.framesFull, (unsigned long long)d.framesPartialAccepted,
                (unsigned long long)d.framesSkippedNoDamage,
                (unsigned long long)d.dirtyRectsSubmitted,
                (unsigned long long)d.dirtyRectsPredicted,
                (unsigned long long)d.pixelsComposed,
                (unsigned long long)d.fallbackLayout, (unsigned long long)d.fallbackTheme,
                (unsigned long long)d.fallbackAnimation, (unsigned long long)d.fallbackFullRequest,
                (unsigned long long)d.fallbackRetry, (unsigned long long)d.fallbackFocus,
                (unsigned long long)d.fallbackMode,
                (unsigned long long)d.fallbackAreaRatio,
                (unsigned long long)d.fallbackCustomRender,
                (unsigned long long)d.fallbackOverlay,
                (unsigned long long)d.fallbackNoDamage);
            // Live diagnostics should not invalidate the page layout every
            // 250ms (which would force a genuinely full frame on the readout
            // itself). Repaint just this label within its existing bounds.
            damageInfo->SetTextFast(buf);
            damageInfo->RequestRepaint();
        };
        auto applyDamagePolicy = [w = &win, damageMode, acrylicPartial, refreshDamageInfo]() {
            Window::PresentDamagePolicy p;
            p.mode = (Window::PresentDamageMode)max(0, damageMode->GetSelectedIndex());
            p.allowAcrylicContentPartial = acrylicPartial->IsOn();
            w->SetPresentDamagePolicy(p);
            w->ResetPresentDamageStats();
            refreshDamageInfo();
        };
        damageMode->Connect(damageMode->SelectionChanged, [applyDamagePolicy](int) { applyDamagePolicy(); });
        acrylicPartial->Connect(acrylicPartial->Toggled, [applyDamagePolicy](bool) { applyDamagePolicy(); });
        damageOverlay->Connect(damageOverlay->Toggled, [w = &win, refreshDamageInfo](bool on) {
            if (on) {
                // 半透明紫色：只覆盖本帧实际提交的局部脏区。
                w->SetPresentDamageDebugOverlayColor(Color::FromArgb(96, 174, 86, 255));
                w->SetPresentDamageDebugOverlay(true);
            }
            else {
                w->SetPresentDamageDebugOverlay(false);
            }
            refreshDamageInfo();
        });
        col->AddChild(ZRow(ZLbl(L"呈现 damage 策略").minWidth(kLabelW), damageMode).spacing(10.0f).shared());
        col->AddChild(ZRow(ZLbl(L"允许 Acrylic 内容局部").minWidth(kLabelW), acrylicPartial).spacing(10.0f).shared());
        col->AddChild(ZRow(
            ZLbl(L"实验：显示真实脏区（半透明紫色）").minWidth(kLabelW),
            damageOverlay
        ).spacing(10.0f).shared());
        col->AddChild(ZRow(
            ZBtn(L"局部脉冲").on<&Button::Clicked>([pulseLabel, pulseState, refreshDamageInfo]() {
                ++*pulseState;
                pulseLabel->SetTextColor((*pulseState & 1)
                    ? Color::FromArgb(255, 214, 64, 64)
                    : Color::FromArgb(255, 32, 120, 220));
                refreshDamageInfo();
            }),
            ZBtn(L"强制整窗").on<&Button::Clicked>([w = &win, refreshDamageInfo]() {
                w->RequestFullRedraw();
                w->RenderNowSync();
                refreshDamageInfo();
            }),
            pulseLabel
        ).spacing(10.0f).shared());
        col->AddChild(damageInfo.shared());
        // Timer only registers a raw observer on the window; keep the shared
        // owner alive for the lifetime of the demo process.
        static std::vector<std::shared_ptr<Timer>> demoPageTimers;
        demoPageTimers.push_back(win.CreateTimer(250));
        demoPageTimers.back()->Tick.connect(refreshDamageInfo, ConnectionThread::CurrentThread, nullptr);
        refreshDamageInfo();

        // 页面切换缓动
        auto easingCombo = ZCombo().items({ L"Linear（匀速）", L"EaseInOut（平滑）", L"EaseOut（缓出）" }).fillWidth(true);
        easingCombo->SetSelectedIndex(1);
        easingCombo->Connect(easingCombo->SelectionChanged, [mainHost](int idx) {
            if (idx < 0) return;
            mainHost->SetTransitionEasing((PageHost::TransitionEasing)idx);
        });
        col->AddChild(ZRow(ZLbl(L"页面切换缓动 SetTransitionEasing").minWidth(kLabelW), easingCombo).spacing(10.0f).shared());

        AddSection(col, L"材质参数");
        // 一个参数项 = 「名称 + 滑条」的 DSL Row
        auto addSlider = [](const std::wstring& name, float lo, float hi, float step, float init, std::function<void(float)> apply) {
            auto s = ZSlider().fillWidth(true)
                           .with(&::ZufyUI::Slider::SetRange, lo, hi)
                           .with(&::ZufyUI::Slider::SetStep, step)
                           .with(&::ZufyUI::Slider::SetSnapToStep, true)
                           .value(init);
            s.on<&::ZufyUI::Slider::ValueChanged>([apply](float v) { apply(v); });
            return ZRow(ZLbl(name).minWidth(90.0f), s).spacing(10.0f);   // 名字列 minWidth（原固定 width(90) 会把长名字省略号裁掉）
        };

        auto acrylicCard = ZCard().padding(10.0f).with(&::ZufyUI::Card::SetShadow, true);
        if (auto g = acrylicCard->GetLayoutAs<GridLayout>()) {
            g->SetSpacing(8, 8);
            g->SetColumnStretch(1, 1.0f);   // 滑条列吃掉剩余宽度（原来只占自然宽 → 卡片右侧大片空白）
            g->AddChild(std::make_shared<Label>(L"亚克力参数"), 0, 0, 1, 2);
            int r = 1;
            g->AddChild(addSlider(L"模糊量", 0.0f, 200.0f, 1.0f, Window::AcrylicParams.blurAmount,
                [](float v) { Window::AcrylicParams.blurAmount = v; Window::SetBackgroundParams(Backdrop::Acrylic, Window::AcrylicParams); }).shared(), r++, 0, 1, 2);
            g->AddChild(addSlider(L"饱和度", 0.0f, 3.0f, 0.05f, Window::AcrylicParams.saturation,
                [](float v) { Window::AcrylicParams.saturation = v; Window::SetBackgroundParams(Backdrop::Acrylic, Window::AcrylicParams); }).shared(), r++, 0, 1, 2);
            g->AddChild(addSlider(L"色调 alpha", 0.0f, 1.0f, 0.05f, Window::AcrylicParams.tint.a,
                [](float v) { Window::AcrylicParams.tint.a = v; Window::SetBackgroundParams(Backdrop::Acrylic, Window::AcrylicParams); }).shared(), r++, 0, 1, 2);
            g->AddChild(addSlider(L"噪点", 0.0f, 0.1f, 0.005f, Window::AcrylicParams.noiseOpacity,
                [](float v) { Window::AcrylicParams.noiseOpacity = v; Window::SetBackgroundParams(Backdrop::Acrylic, Window::AcrylicParams); }).shared(), r++, 0, 1, 2);
        }
        col->AddChild(acrylicCard.shared());

        auto micaCard = ZCard().padding(10.0f).with(&::ZufyUI::Card::SetShadow, true);
        if (auto g = micaCard->GetLayoutAs<GridLayout>()) {
            g->SetSpacing(8, 8);
            g->SetColumnStretch(1, 1.0f);   // 滑条列吃掉剩余宽度（原来只占自然宽 → 卡片右侧大片空白）
            g->AddChild(std::make_shared<Label>(L"云母参数"), 0, 0, 1, 2);
            int r = 1;
            g->AddChild(addSlider(L"模糊量", 0.0f, 400.0f, 1.0f, Window::MicaParams.blurAmount,
                [](float v) { Window::MicaParams.blurAmount = v; Window::SetBackgroundParams(Backdrop::Mica, Window::MicaParams); }).shared(), r++, 0, 1, 2);
            g->AddChild(addSlider(L"饱和度", 0.0f, 3.0f, 0.05f, Window::MicaParams.saturation,
                [](float v) { Window::MicaParams.saturation = v; Window::SetBackgroundParams(Backdrop::Mica, Window::MicaParams); }).shared(), r++, 0, 1, 2);
            g->AddChild(addSlider(L"色调 alpha", 0.0f, 1.0f, 0.05f, Window::MicaParams.tint.a,
                [](float v) { Window::MicaParams.tint.a = v; Window::SetBackgroundParams(Backdrop::Mica, Window::MicaParams); }).shared(), r++, 0, 1, 2);
            g->AddChild(addSlider(L"噪点", 0.0f, 0.1f, 0.005f, Window::MicaParams.noiseOpacity,
                [](float v) { Window::MicaParams.noiseOpacity = v; Window::SetBackgroundParams(Backdrop::Mica, Window::MicaParams); }).shared(), r++, 0, 1, 2);
        }
        col->AddChild(micaCard.shared());

        // 选亚克力显示亚克力卡；选云母显示云母卡；选无则都隐藏
        auto syncCards = [acrylicCard, micaCard, backdropCombo]() {
            int b = backdropCombo->GetSelectedIndex();
            acrylicCard->SetVisible(b == 1);
            micaCard->SetVisible(b == 2);
        };
        backdropCombo->Connect(backdropCombo->SelectionChanged, [syncCards](int) { syncCards(); });
        syncCards();

        SetScrollablePage(page10, col.shared());
    }
    };

    // 所有页面加入 PageHost
    // ---------- 新控件页 A：TabView + RadioGroup（DSL 重排）----------
    demoPageBuilders[11] = [&]() {
    auto pageNewA = demoPages[11];
    {
        using namespace ::ZufyUI::dsl;

        auto col = ZCol().spacing(10.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 11);


        AddSection(col, L"TabView：12 个页签（带图标，每 3 个可关闭）");
        static const Icon kTabIcons[] = { Icon::Home, Icon::Search, Icon::Settings, Icon::Folder,
                                          Icon::File, Icon::Person, Icon::Calendar, Icon::Mail,
                                          Icon::Image, Icon::Favorite, Icon::View, Icon::Info };
        auto tabs = ZTabs().height(150.0f);
        for (int i = 1; i <= 12; ++i) {
            auto tabLabel = ZLbl(L"页签 " + std::to_wstring(i)).apply([i](Label& l) { l.SetIcon(kTabIcons[i - 1]); });
            tabs->AddTab(tabLabel.shared(),
                         ZLbl(L"  这里是「页签 " + std::to_wstring(i) + L"」的内容。").shared(),
                         (i % 3 == 0));
        }
        tabs->Connect(tabs->TabCloseRequested, [t = tabs.shared()](int idx) { t->RemoveTab(idx); });
        col->AddChild(tabs.shared());

        AddSection(col, L"单选组 RadioGroup");
        AddSubsection(col, L"纵向 · 含禁用项");
        // RadioGroup 与类同名 → 工厂必须全限定
        auto radios = ZRadioGroup();
        radios->AddItemSelected(L"单选 A（默认选中）", true);
        radios->AddItem(L"单选 B");
        radios->AddItem(L"单选 C");
        radios->AddItem(L"单选 D（禁用）");
        if (auto d = radios->GetButton(3)) d->SetEnabled(false);
        col->AddChild(radios.shared());

        AddSubsection(col, L"横向 · 紧凑排列");
        auto radiosH = ZRadioGroup()
            .with(&::ZufyUI::RadioGroup::SetOrientation, ::ZufyUI::RadioGroup::Orientation::Horizontal);
        radiosH->AddItemSelected(L"甲", true);
        radiosH->AddItem(L"乙");
        radiosH->AddItem(L"丙");
        col->AddChild(radiosH.shared());

        SetScrollablePage(pageNewA, col.shared());
    }
    };

    // ---------- 新控件页 B：ProgressRing + SplitView（DSL 重排）----------
    demoPageBuilders[12] = [&]() {
    auto pageNewB = demoPages[12];
    {
        using namespace ::ZufyUI::dsl;

        auto col = ZCol().spacing(10.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 12);


        AddSection(col, L"ProgressRing：定值 / 自定义色（主题色）/ 不定态（持续旋转）");
        // 注：DSL 的 ZRing() 工厂是 ZMake<ProgressRing>() 无参，无法传尺寸；本页演示要 36px → 仍用类直接构造
        auto ring1 = std::make_shared<ProgressRing>(36.0f); ring1->SetValue(0.35f);
        auto ring2 = std::make_shared<ProgressRing>(36.0f); ring2->SetValue(0.72f);
        ring2->SetColor(ThemeManager::AppTheme().Get(ThemeRole::Success));   // 原来硬编码绿 → 主题色
        auto ring3 = std::make_shared<ProgressRing>(36.0f); ring3->SetIndeterminate(true);
        col->AddChild(ZRow(ring1, ring2, ring3).spacing(16.0f).shared());

        AddSection(col, L"SplitView：左 = Card（内嵌 PageHost + 导航按钮）/ 右 = ListView（按钮模式）");
        auto nested = ZPages().height(120.0f);
        auto navRow = ZRow().spacing(6.0f);
        for (int i = 1; i <= 3; ++i) {
            auto pg = ZPage();
            pg->SetLayout(ZLbl(L"交叉页 " + std::to_wstring(i)).margin(Thickness(8, 8, 8, 8)).shared());
            nested->AddPage(pg.shared());
            navRow.add(ZBtn(L"页" + std::to_wstring(i)).size(44.0f, 26.0f)
                       .on<&Button::Clicked>([n = nested.shared(), i]() { n->NavigateTo(i - 1); }));
        }

        auto leftPane = ZCard();
        if (auto lg = leftPane->GetLayoutAs<GridLayout>()) {
            lg->AddChild(navRow.shared(), 0, 0);
            lg->AddChild(nested.shared(), 1, 0);
        }
        auto rightPane = ZList().with(&ListView::SetButtonMode, true);
        for (int i = 1; i <= 8; ++i) rightPane->AddItem(L"列表项 " + std::to_wstring(i));

        auto split = ZSplit().height(200.0f)
                            .with(&SplitView::SetSplitterWidth, 8.0f)
                            .with(&SplitView::SetMinFirst, 120.0f)
                            .with(&SplitView::SetMinSecond, 120.0f)
                            .with(&SplitView::SetFirst, leftPane.shared())
                            .with(&SplitView::SetSecond, rightPane.shared());
        col->AddChild(split.shared());

        // ---- SplitView 折叠功能：拖到距边缘阈值内 → 先出"即将折叠"提示（不改内容），松手才真折叠；
        //      折叠后该侧出现圆角浅灰小按钮（箭头指展开方向），点它展开到最小状态；整个功能可关闭。----
        AddSection(col, L"SplitView 折叠与展开");
        auto splitState = ZLbl(L"状态：拖分隔条到距边缘 28px 内试试（松手折叠）").shared();
        auto splitRef = split.shared();
        AddSubsection(col, L"折叠参数与操作");
        col->AddChild(ZRow(
            ZLbl(L"折叠功能").width(80.0f),
            ZToggle(true).on<&ToggleSwitch::Toggled>([splitRef, splitState](bool on) {
                splitRef->SetCollapseEnabled(on);
                splitState->SetText(on ? L"状态：折叠功能已开启（拖到边缘会先出现提示）" : L"状态：折叠功能已关闭（拖到边缘不再提示/折叠）"); }),
            ZLbl(L"阈值").width(44.0f).margin(Thickness(16, 0, 0, 0)),
            ZSlider().width(140.0f)
                .with(&::ZufyUI::Slider::SetRange, 8.0f, 80.0f)
                .with(&::ZufyUI::Slider::SetStep, 4.0f)
                .with(&::ZufyUI::Slider::SetSnapToStep, true)
                .value(28.0f)
                .on<&::ZufyUI::Slider::ValueChanged>([splitRef, splitState](float v) {
                    splitRef->SetCollapseThreshold(v);
                    splitState->SetText(L"状态：折叠阈值 = " + std::to_wstring((int)v) + L" px（拖到该范围内松手即折叠）"); }),
            ZBtn(L"折叠左栏").on<&Button::Clicked>([splitRef, splitState]() { splitRef->CollapseFirst(); }),
            ZBtn(L"折叠右栏").on<&Button::Clicked>([splitRef, splitState]() { splitRef->CollapseSecond(); }),
            ZBtn(L"展开").on<&Button::Clicked>([splitRef, splitState]() { splitRef->Expand(); }),
            ZBtn(L"恢复 50%").on<&Button::Clicked>([splitRef, splitState]() { splitRef->Expand(); splitRef->SetSplitRatio(0.5f); splitState->SetText(L"状态：已恢复为 50% / 50%"); })
        ).spacing(8.0f).shared());
        AddSubsection(col, L"状态反馈");
        col->AddChild(splitState);
        splitRef->CollapsedChanged.connect([splitState](int side) {
            if (side == 1) splitState->SetText(L"状态：左栏已折叠（点左侧小按钮展开）");
            else if (side == 2) splitState->SetText(L"状态：右栏已折叠（点右侧小按钮展开）");
            else splitState->SetText(L"状态：已展开到最小状态（min = 120px）"); });

        SetScrollablePage(pageNewB, col.shared());
    }
    };

    // ---------- 多行文本 TextEdit 演示（DSL 重排）----------
    demoPageBuilders[13] = [&]() {
    auto pageText = demoPages[13];
    {
        using namespace ::ZufyUI::dsl;


        auto col = ZCol().spacing(10.0f).margin(Thickness(16, 16, 16, 16));
        AddDemoPageHeader(col, 13);
        AddSection(col, L"代码编辑与工具栏");

        auto codeRef = ZEdit()
            .with(&TextEdit::SetShowLineNumbers, false)          // 默认禁用行号（可按需开）
            .with(&TextEdit::SetWrapMode, TextEdit::WrapMode::NoWrap)
            .with(&TextEdit::SetTabSize, 4)
            .with(&TextEdit::SetBaseFont, [] { FontSpec f; f.familyName = L"Consolas"; f.size = 14.0f; return f; }())
            .height(240.0f).fillWidth(true);
        codeRef->SetPlainText(
            L"// ZufyUI TextEdit 演示（点这里编辑）\n"
            L"#include <vector>\n"
            L"int main() {\n"
            L"\tstd::vector<int> v{1, 2, 3};\n"
            L"\tfor (auto x : v) {\n"
            L"\t\tprintf(\"%d\\n\", x);\n"
            L"\t}\n"
            L"\treturn 0;\n"
            L"}\n");
        auto code = codeRef.shared();

        auto row = ZRow(
            ZBtn(L"切换只读").on<&Button::Clicked>([code]() { code->SetReadOnly(!code->IsReadOnly()); }),
            ZBtn(L"自动换行 开/关").on<&Button::Clicked>([code]() {
                code->SetWrapMode(code->GetWrapMode() == TextEdit::WrapMode::NoWrap ? TextEdit::WrapMode::WidgetWidth : TextEdit::WrapMode::NoWrap); }),
            ZBtn(L"追加一行").on<&Button::Clicked>([code]() { code->AppendPlainText(L"// 追加行"); }),
            ZBtn(L"查找 int").on<&Button::Clicked>([code]() { code->Find(L"int"); }),
            ZBtn(L"跳到 5 行 3 列").on<&Button::Clicked>([code]() { code->SetCursorLineColumn(4, 2); }),
            ZBtn(L"行号开关").on<&Button::Clicked>([code]() { code->SetShowLineNumbers(!code->IsShowLineNumbers()); })
        ).spacing(8.0f).height(32.0f);
        col->AddChild(code);
        col->AddChild(row.shared());

        AddSection(col, L"富文本与只读内容");
        // 只读富文本（颜色取主题角色，替代原硬编码蓝/灰/红）
        auto richRef = ZEdit().height(120.0f).fillWidth(true);
        {
            std::vector<std::vector<TextRun>> lines;
            TextRun h; h.text = L"富文本标题";
            h.font = [] { FontSpec f; f.familyName = L"Segoe UI"; f.size = 20.0f; f.weight = DWRITE_FONT_WEIGHT_BOLD; return f; }();
            h.color = ThemeColor(ThemeRole::Accent);
            lines.push_back({ h });
            TextRun a; a.text = L"普通  "; a.font = [] { FontSpec f; f.size = 14.0f; return f; }(); a.color = ThemeColor(ThemeRole::Text);
            TextRun b; b.text = L"红色"; b.font = [] { FontSpec f; f.size = 14.0f; return f; }(); b.color = ThemeColor(ThemeRole::Danger);
            TextRun c; c.text = L"  下划线"; c.font = [] { FontSpec f; f.size = 14.0f; return f; }();
            c.color = ThemeColor(ThemeRole::Text); c.underline = true;
            lines.push_back({ a, b, c });
            richRef.apply([&lines](TextEdit& t) { t.SetRichText(lines); });
        }
        col->AddChild(richRef.shared());

        auto addTextExtension = [&](const std::wstring& title, const std::wstring& hint,
                                    const std::shared_ptr<UIElement>& control) {
            AddDemoPanel(col, title, hint, control);
        };

        // 10 万行虚拟视口压力测试：完整历史只保留轻量度量，DWrite layout 只缓存当前视口。
        AddSection(col, L"虚拟视口与性能压力");
        {
            auto stress = std::make_shared<TextEdit>();
            stress->SetHeight(300.0f);
            stress->SetFillWidth(true);
            stress->SetShowLineNumbers(true);
            stress->SetWrapMode(TextEdit::WrapMode::NoWrap);
            stress->SetBaseFont([] {
                FontSpec f; f.familyName = L"Consolas"; f.size = 13.5f; return f;
            }());

            auto populate = [stress]() {
                std::wstring text;
                text.reserve(3600000);
                for (int i = 0; i < 100000; ++i) {
                    text += L"[line " + std::to_wstring(i) + L"] ";
                    text += L"virtual viewport stress payload";
                    if ((i % 1000) == 0) text.append(140, L'x');
                    text.push_back(L'\n');
                }
                stress->SetPlainText(std::move(text));
                stress->SetCursorPosition(0);
                stress->SetScrollOffsetY(0.0f);
            };
            populate();

            auto stressStatus = std::make_shared<Label>();
            stressStatus->SetFontSize(12.0f);
            stressStatus->SetTextOverflow(Label::TextOverflow::Ellipsis);
            stressStatus->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
            auto updateStressStatus = [stress, stressStatus]() {
                stressStatus->SetText(
                    L"行数：" + std::to_wstring(stress->LineCount()) +
                    L"  ·  常驻 DWrite layout：" +
                    std::to_wstring(stress->DebugCachedLineLayouts()) +
                    L"  ·  累计创建：" +
                    std::to_wstring(stress->DebugLineLayoutCreations()) +
                    L"  ·  视口缓存上限 ≤ 1024");
            };
            updateStressStatus();

            auto stressBody = std::make_shared<ColumnBox>();
            stressBody->SetFillWidth(true);
            stressBody->SetSpacing(8.0f);
            stressBody->AddChild(stress);

            auto controls1 = ZRow(
                ZBtn(L"重建 10 万行").on<&Button::Clicked>([populate, updateStressStatus]() {
                    populate(); updateStressStatus();
                }),
                ZBtn(L"追加 100 行").on<&Button::Clicked>([stress, updateStressStatus]() {
                    std::wstring add;
                    add.reserve(4096);
                    const int base = stress->LineCount();
                    for (int i = 0; i < 100; ++i)
                        add += L"[append " + std::to_wstring(base + i) +
                               L"] appended pressure line\n";
                    stress->AppendPlainText(add);
                    stress->SetScrollOffsetY(1.0e9f);
                    updateStressStatus();
                }),
                ZBtn(L"跳到顶部").on<&Button::Clicked>([stress, updateStressStatus]() {
                    stress->SetCursorPosition(0);
                    stress->SetScrollOffsetY(0.0f);
                    updateStressStatus();
                }),
                ZBtn(L"跳到尾部").on<&Button::Clicked>([stress, updateStressStatus]() {
                    stress->SetCursorPosition((int)stress->GetText().size());
                    stress->SetScrollOffsetY(1.0e9f);
                    updateStressStatus();
                })
            ).spacing(8.0f).height(32.0f);
            stressBody->AddChild(controls1.shared());

            auto controls2 = ZRow(
                ZBtn(L"定位并编辑第 50000 行").on<&Button::Clicked>([stress, updateStressStatus]() {
                    const std::wstring needle = L"[line 50000]";
                    const size_t pos = stress->GetTextView().find(needle);
                    if (pos != std::wstring::npos) {
                        const std::wstring replace = L"[EDITED 50000]";
                        stress->SetSelection((int)pos, (int)pos + (int)needle.size());
                        stress->ReplaceRange((int)pos, (int)needle.size(), replace);
                        stress->SetCursorPosition((int)pos + (int)replace.size());
                        stress->EnsureCursorVisible();
                    }
                    updateStressStatus();
                }),
                ZBtn(L"自动换行 开/关").on<&Button::Clicked>([stress, updateStressStatus]() {
                    stress->SetWrapMode(stress->GetWrapMode() == TextEdit::WrapMode::NoWrap
                        ? TextEdit::WrapMode::WidgetWidth : TextEdit::WrapMode::NoWrap);
                    updateStressStatus();
                }),
                ZBtn(L"刷新统计").on<&Button::Clicked>([updateStressStatus]() {
                    updateStressStatus();
                })
            ).spacing(8.0f).height(32.0f);
            stressBody->AddChild(controls2.shared());
            stressStatus->SetFillWidth(true);
            stressBody->AddChild(stressStatus);

            addTextExtension(L"10 万行压力测试（虚拟视口）",
                L"完整历史只保存轻量行度量；滚轮滚动与增量编辑只创建/复用视口附近的 DWrite layout。"
                L"跳到不同位置后点“刷新统计”，常驻缓存应远小于总行数且不超过 1024；"
                L"切换自动换行会重新估算度量，但同样只懒建当前可见行。",
                stressBody);
        }

        AddSection(col, L"专业文本扩展");
        auto codeEditor = std::make_shared<CodeEditor>();
        codeEditor->SetHeight(170.0f);
        codeEditor->SetFillWidth(true);
        codeEditor->SetPlainText(
            L"// CodeEditor：语法着色、当前行与选择态\n"
            L"int main() {\n"
            L"    const int value = 42;\n"
            L"    return value;\n"
            L"}");
        addTextExtension(L"CodeEditor",
            L"多行代码编辑：关键字、字符串、数字、注释分色，当前行与选区亮度独立。",
            codeEditor);

        auto logViewer = std::make_shared<LogViewer>();
        logViewer->SetHeight(120.0f);
        logViewer->SetFillWidth(true);
        logViewer->Append(L"编辑器已创建", InfoLevel::Success);
        logViewer->Append(L"语法服务就绪", InfoLevel::Info);
        logViewer->Append(L"示例警告：配置项已回退", InfoLevel::Warning);
        addTextExtension(L"LogViewer",
            L"多行日志视图：级别着色、筛选、尾部跟随与保留数量均由调用方控制。",
            logViewer);

        auto markdownView = std::make_shared<MarkdownView>();
        markdownView->SetHeight(150.0f);
        markdownView->SetFillWidth(true);
        markdownView->SetMarkdown(
            L"# MarkdownView\n\n- **粗体** 与 *斜体*\n- `inline code`\n"
            L"- [链接](https://example.com)\n\n```\ncode fence\n```");
        addTextExtension(L"MarkdownView",
            L"只读 Markdown：标题、强调、链接、行内代码与围栏代码。"
            L"可复制的嵌套只读 TextEdit 已登记为 TODO。",
            markdownView);

        auto markdownEditor = std::make_shared<MarkdownEditor>();
        markdownEditor->SetHeight(170.0f);
        markdownEditor->SetFillWidth(true);
        markdownEditor->SetMarkdown(L"# MarkdownEditor\n\n- 指令式 API\n- Provider\n`DrawSurface`");
        addTextExtension(L"MarkdownEditor",
            L"Markdown 编辑与预览切换；内容由调用方直接写入。",
            markdownEditor);

        auto terminal = std::make_shared<TerminalView>();
        terminal->SetHeight(130.0f);
        terminal->SetFillWidth(true);
        terminal->WriteLine(L"$ zufyui --release");
        terminal->WriteLine(L"build succeeded");
        terminal->WriteLine(L"tests 16200 / failed 0");
        addTextExtension(L"TerminalView",
            L"只读等宽终端视图，继承 TextEdit 选择与复制规则。",
            terminal);

        pageText->SetLayout(ZScroll().fill(true)
                                    .with(&ScrollViewer::SetHorizontalScrollEnabled, true)
                                    .with(&ScrollViewer::SetContentMargin, Thickness(4, 4, 4, 4))
                                    .with(&ScrollViewer::SetContent, col.shared()).shared());
    }
    };

    // ---------- 条形图 BarChart 演示（DSL 重排）----------
    demoPageBuilders[14] = [&]() {
    auto pageChart = demoPages[14];
    {
        using namespace ::ZufyUI::dsl;
        auto showVal = std::make_shared<bool>(false), showGrid = std::make_shared<bool>(true);

        auto chartRef = ZBar().fillWidth(true).vWeight(1.0f);   // 填满=视口；内容超出由图表内部滚动条滚动
        const wchar_t* months[] = { L"一月", L"二月", L"三月", L"四月", L"五月", L"六月",
                                    L"七月", L"八月", L"九月", L"十月", L"十一月", L"十二月" };
        for (auto m : months) chartRef.category(m);            // 12 个月 → 测横向滚动
        chartRef.series(L"收入", { 120, 200, 150, 40, 170, 90, 210, 130, 60, 180, 140, 100 })
                .series(L"支出", { 60, 90, 120, 70, 110, 50, 160, 80, 40, 120, 90, 60 })
                .series(L"利润", { 60, 110, 30, -30, 60, 40, 50, 50, 20, 60, 50, 40 });
        auto chart = chartRef.shared();

        auto btnGrouped = ZBtn(L"分组").on<&Button::Clicked>([chart]() { chart->SetStackMode(BarChart::StackMode::Grouped); }).shared();
        auto btnStacked = ZBtn(L"堆叠").on<&Button::Clicked>([chart]() { chart->SetStackMode(BarChart::StackMode::Stacked); }).shared();
        auto btnPercent = ZBtn(L"百分比堆叠").on<&Button::Clicked>([chart]() { chart->SetStackMode(BarChart::StackMode::PercentStacked); }).shared();
        auto btnOverlap = ZBtn(L"重叠").on<&Button::Clicked>([chart]() { chart->SetStackMode(BarChart::StackMode::Overlapped); }).shared();
        auto btnValues = ZBtn(L"数值").on<&Button::Clicked>([chart, showVal]() { *showVal = !*showVal; chart->SetShowValues(*showVal); }).shared();
        auto btnGrid = ZBtn(L"网格").on<&Button::Clicked>([chart, showGrid]() { *showGrid = !*showGrid; chart->SetShowGrid(*showGrid); }).shared();
        auto btnOutline = ZBtn(L"柱体描边").on<&Button::Clicked>([chart]() { chart->SetBarOutline(1.5f); }).shared();
        auto btnHRef = ZBtn(L"水平参考线").on<&Button::Clicked>([chart]() { chart->SetReferenceLine(100.0, L"目标 100"); }).shared();
        auto btnVRef = ZBtn(L"垂直参考线").on<&Button::Clicked>([chart]() { chart->SetVReferenceLine(2, L"三月"); }).shared();

        auto actions = std::make_shared<RowBox>();
        actions->SetFillWidth(true);
        actions->SetSpacing(10.0f);
        actions->AddChild(MakeDemoActionCard(
            L"堆叠方式", L"分组、堆叠、百分比与重叠",
            { btnGrouped, btnStacked, btnPercent, btnOverlap }, 2));
        actions->AddChild(MakeDemoActionCard(
            L"图表显示", L"数值、网格与柱体描边",
            { btnValues, btnGrid, btnOutline }, 2));
        actions->AddChild(MakeDemoActionCard(
            L"参考线", L"水平目标线与垂直分类线",
            { btnHRef, btnVRef }, 2));

        auto col = ZCol().spacing(10.0f).margin(Thickness(16, 16, 16, 16));
        AddDemoPageHeader(col, 14);
        AddSection(col, L"条形图预览");
        col->AddChild(chart);
        AddSection(col, L"堆叠与显示控制");
        col->AddChild(actions);
        SetScrollablePage(pageChart, col.shared());
    }
    };

    // ---------- 折线图 LineChart 演示（DSL 重排）----------
    demoPageBuilders[15] = [&]() {
    auto pageLine = demoPages[15];
    {
        using namespace ::ZufyUI::dsl;
        auto s1 = std::make_shared<bool>(true), s2 = std::make_shared<bool>(false), s3 = std::make_shared<bool>(true);
        auto s4 = std::make_shared<bool>(false), s5 = std::make_shared<bool>(true), s6 = std::make_shared<bool>(true);

        auto lineRef = ZLine().fillWidth(true).vWeight(1.0f).with(&LineChart::SetShowVGrid, true);
        const wchar_t* lms[] = { L"一月", L"二月", L"三月", L"四月", L"五月", L"六月",
                                 L"七月", L"八月", L"九月", L"十月", L"十一月", L"十二月" };
        for (auto m : lms) lineRef.category(m);
        lineRef.series(L"访问", { 120, 160, 150, 190, 230, 210, 260, 240, 280, 300, 270, 320 })
               .series(L"下载", { 60, 80, 70, 100, 130, 110, 150, 140, 170, 180, 160, 200 })
               .series(L"注册", { 20, 30, 25, 40, 55, 45, 60, 58, 70, 80, 72, 95 });
        auto line = lineRef.shared();
        line->SetSmooth(true);
        line->SetAreaFill(true, 0.20f);
        line->SetShadow(true);
        line->SetShadowBlur(18.0f);
        line->SetShadowOffset(0.0f, 6.0f);

        auto btnSmooth = ZBtn(L"平滑曲线").on<&Button::Clicked>([line, s1]() { *s1 = !*s1; line->SetSmooth(*s1); }).shared();
        auto btnArea = ZBtn(L"面积填充").on<&Button::Clicked>([line, s5]() { *s5 = !*s5; line->SetAreaFill(*s5, 0.20f); }).shared();
        auto btnDash = ZBtn(L"虚线").on<&Button::Clicked>([line, s2]() { *s2 = !*s2; line->SetDashed(*s2); }).shared();
        auto btnMarkers = ZBtn(L"标记点").on<&Button::Clicked>([line, s3]() { *s3 = !*s3; line->SetShowMarkers(*s3); }).shared();
        auto btnValues = ZBtn(L"数值").on<&Button::Clicked>([line, s4]() { *s4 = !*s4; line->SetShowValues(*s4); }).shared();
        auto btnShadow = ZBtn(L"阴影").on<&Button::Clicked>([line, s6]() { *s6 = !*s6; line->SetShadow(*s6); }).shared();

        auto actions = std::make_shared<RowBox>();
        actions->SetFillWidth(true);
        actions->SetSpacing(10.0f);
        actions->AddChild(MakeDemoActionCard(
            L"曲线与填充", L"贝塞尔平滑、面积与虚线",
            { btnSmooth, btnArea, btnDash }, 3));
        actions->AddChild(MakeDemoActionCard(
            L"信息与层次", L"标记点、数值标签与阴影",
            { btnMarkers, btnValues, btnShadow }, 3));

        auto col = ZCol().spacing(10.0f).margin(Thickness(16, 16, 16, 16));
        AddDemoPageHeader(col, 15);
        AddSection(col, L"折线图预览");
        col->AddChild(line);
        AddSection(col, L"曲线与信息控制");
        col->AddChild(actions);
        SetScrollablePage(pageLine, col.shared());
    }
    };

    // ---------- 饼图 PieChart 演示（DSL 重排）----------
    // PieChart 已改为继承 ChartBase：滚轮缩放、拖拽平移、双向滚动条
    demoPageBuilders[16] = [&]() {
    auto pagePie = demoPages[16];
    {
        using namespace ::ZufyUI::dsl;
        auto d = std::make_shared<bool>(false), cw = std::make_shared<bool>(true), gp = std::make_shared<bool>(false);
        auto lm = std::make_shared<int>(0);

        auto pie = ZPie().fillWidth(true).vWeight(1.0f)
                        .slice(L"桌面", 45).slice(L"移动", 35).slice(L"平板", 12).slice(L"其他", 8).shared();

        auto row = ZRow(
            ZBtn(L"环形开关").on<&Button::Clicked>([pie, d]() { *d = !*d; pie->SetDonut(*d ? 0.55f : 0.0f); }),
            ZBtn(L"标签模式").on<&Button::Clicked>([pie, lm]() {
                *lm = (*lm + 1) % 4;
                pie->SetLabelMode((PieChart::LabelMode)(*lm == 0 ? PieChart::LabelMode::LabelAndPercent
                                                   : *lm == 1 ? PieChart::LabelMode::Percent
                                                   : *lm == 2 ? PieChart::LabelMode::Value
                                                              : PieChart::LabelMode::None)); }),
            ZBtn(L"方向").on<&Button::Clicked>([pie, cw]() { *cw = !*cw; pie->SetClockwise(*cw); }),
            ZBtn(L"扇隙").on<&Button::Clicked>([pie, gp]() { *gp = !*gp; pie->SetSliceGap(*gp ? 2.0f : 0.0f); }),
            ZBtn(L"放大 1.6×").on<&Button::Clicked>([pie]() { pie->SetZoom(1.6f); }),   // 缩放后才能拖拽平移
            ZBtn(L"重置缩放").on<&Button::Clicked>([pie]() { pie->SetZoom(1.0f); })
        ).spacing(8.0f);
        row->SetFitToAvailable(false);

        auto rowScroll = ZScroll().height(46.0f).fillWidth(true)
                                 .with(&ScrollViewer::SetHorizontalScrollEnabled, true)
                                 .with(&ScrollViewer::SetVerticalScrollEnabled, false)
                                 .with(&ScrollViewer::SetHorizontalScrollBarVisibility, ScrollViewer::ScrollBarVisibility::Always)
                                 .with(&ScrollViewer::SetContent, row.shared());

        auto col = ZCol().spacing(10.0f).margin(Thickness(16, 16, 16, 16));
        AddDemoPageHeader(col, 16);
        AddSection(col, L"饼图预览");
        col->AddChild(pie);
        AddSection(col, L"标签、方向与缩放");
        col->AddChild(rowScroll.shared());
        SetScrollablePage(pagePie, col.shared());
    }
    };


    // ---------- 拖放（阶段 1：接收拖入）—— DSL 重排 ----------
    demoPageBuilders[17] = [&]() {
    auto pageDragPage = demoPages[17];
    {
        using namespace ::ZufyUI::dsl;
        // 拖放高亮色取主题角色（原为硬编码浅蓝灰 / 浅蓝）
        const Color kZoneBg = ThemeManager::AppTheme().Get(ThemeRole::SurfaceAlt);
        const Color kZoneHi = ThemeManager::AppTheme().Get(ThemeRole::Selection);

        auto lastImgPath = std::make_shared<std::wstring>();
        auto zonePtr = ZLbl(L"拖放目标（拖到这里）").height(220.0f)
                           .background(kZoneBg)
                           .dropTarget(true)
                           .apply([](Label& l) {
                               l.SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
                               l.SetBackgroundCornerRadius(10.0f); }).shared();
        auto statusPtr = ZLbl(L"状态：等待拖入…").fillWidth(true).height(64.0f)
                             .apply([](Label& l) {
                                 l.SetTextOverflow(Label::TextOverflow::Wrap);   // 结果（含长路径）换行显示，不省略
                                 l.SetAlignment(Label::HAlign::Left, Label::VAlign::Top); }).shared();
        auto imgPtr = ZLbl().fillWidth(true).height(220.0f).imageFit(true).shared();   // 等比缩放至完整可见，且可拖出
        imgPtr->SetDragSource([lastImgPath](DragDataBuilder& b) { if (!lastImgPath->empty()) b.AddFile(*lastImgPath); },
                              DROPEFFECT_COPY | DROPEFFECT_MOVE);

        zonePtr->Connect(zonePtr->DragEnter, [zonePtr, kZoneHi](DragEventArgs&) { zonePtr->SetBackgroundColor(kZoneHi); });
        zonePtr->Connect(zonePtr->DragLeave, [zonePtr, kZoneBg](DragEventArgs&) { zonePtr->SetBackgroundColor(kZoneBg); });
        zonePtr->Connect(zonePtr->Drop, [zonePtr, statusPtr, imgPtr, lastImgPath, kZoneBg](DragEventArgs& e) {
            if (e.data.HasFiles()) {
                auto fs = e.data.GetFiles();
                statusPtr->SetText(L"状态：收到 " + std::to_wstring(fs.size()) + L" 个文件，第一个：" + (fs.empty() ? std::wstring() : fs[0]));
                if (!fs.empty()) {   // 若是图片文件 → 加载显示
                    std::wstring ext; size_t d = fs[0].find_last_of(L'.'); if (d != std::wstring::npos) ext = fs[0].substr(d);
                    for (auto& c : ext) if (c >= L'A' && c <= L'Z') c = (wchar_t)(c + 32);
                    if (ext == L".png" || ext == L".jpg" || ext == L".jpeg" || ext == L".bmp" || ext == L".gif" || ext == L".ico" || ext == L".webp") {
                        auto img = Image::FromFile(fs[0]);
                        if (img && !img->IsNull()) { imgPtr->SetImage(img); *lastImgPath = fs[0]; }   // 记住路径 → 可再拖出去
                    }
                }
            }
            else if (e.data.HasText()) {
                statusPtr->SetText(L"状态：收到文本：" + e.data.GetText());
            }
            else {
                statusPtr->SetText(L"状态：收到未知数据");
            }
            zonePtr->SetBackgroundColor(kZoneBg);
            e.effect = DROPEFFECT_COPY;
        });

        auto dragOut = ZBtn(L"按住并拖动：拖出文本（拖到别处 / 记事本）");
        dragOut->Connect(dragOut->Clicked, []() { ZuiInfo(L"提示", L"这是「拖出文本」拖源：按住并拖动可拖到别处或记事本"); });
        dragOut->SetDragSource([](DragDataBuilder& b) { b.AddText(L"ZufyUI 拖放示例文本"); }, DROPEFFECT_COPY | DROPEFFECT_MOVE);
        auto dragFile = ZBtn(L"按住并拖动：把本程序拖成文件（拖到资源管理器 / 桌面）");
        dragFile->Connect(dragFile->Clicked, []() { ZuiInfo(L"提示", L"这是「拖出文件」拖源：按住并拖到资源管理器或桌面"); });
        dragFile->SetDragSource([](DragDataBuilder& b) {
            wchar_t exe[MAX_PATH] = {}; GetModuleFileNameW(nullptr, exe, MAX_PATH);
            b.AddFile(exe); b.SetPreferredEffect(DROPEFFECT_COPY);
        });

        auto col = ZCol().spacing(10.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 17);
        AddSection(col, L"拖入目标：文件与文本");
        col->AddChild(zonePtr);
        col->AddChild(imgPtr);
        AddSection(col, L"拖放结果");
        col->AddChild(statusPtr);
        col->AddChild(ZTxt().placeholder(L"把文本拖到这里（插入到光标处）").shared());
        AddSection(col, L"拖出源");
        col->AddChild(dragOut.shared());
        col->AddChild(dragFile.shared());
        SetScrollablePage(pageDragPage, col.shared());
    }
    };

    // ---------- 设置卡片（折叠 / 展开）—— DSL 重排 ----------
    demoPageBuilders[18] = [&]() {
    auto pageCardPage = demoPages[18];
    {
        using namespace ::ZufyUI::dsl;

        auto list1 = ZSettings().fillWidth(true);
        list1->AddRow(Icon::View, L"屏幕", L"亮度、颜色、夜间模式", [] {});
        list1->AddRow(Icon::Settings, L"电源和电池", L"睡眠、节电模式、电池使用情况", [] {});
        list1->AddRow(Icon::Folder, L"安装的应用", L"卸载、默认应用、可选功能", [] {});
        auto card1 = ZExpander(L"推荐设置", L"最近使用的和常用的设置")
                         .fillWidth(true).with(&Expander::SetContent, list1.shared());

        auto list2 = ZSettings().fillWidth(true);
        list2->AddRow(Icon::View, L"显示", L"监视器、亮度、缩放", [] {});
        list2->AddRow(Icon::Volume, L"声音", L"音量、输出、输入", [] {});
        list2->AddRow(Icon::Settings, L"通知", L"来自应用和系统的通知", [] {});
        auto card2 = ZExpander(L"系统", L"显示、声音、通知、电源")
                         .fillWidth(true).with(&Expander::SetContent, list2.shared());

        // 任意内容的折叠卡片（内容本身也是 DSL 构建）
        auto content = ZCol().spacing(8.0f)
                            .add(ZLbl(L"这是一个可放任意内容的折叠卡片："))
                            .add(ZBtn(L"按钮 A").on<&Button::Clicked>([]() { ZuiInfo(L"提示", L"卡片内按钮 A"); }))
                            .add(ZBtn(L"按钮 B").on<&Button::Clicked>([]() { ZuiInfo(L"提示", L"卡片内按钮 B"); }))
                            .add(ZToggle(false));
        auto card3 = ZExpander(L"任意内容", L"里面放按钮 / 开关等真实控件")
                         .fillWidth(true).with(&Expander::SetContent, content.shared());

        auto col = ZCol().spacing(10.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 18);
        AddSection(col, L"设置列表卡片");
        col->AddChild(card1.shared());
        AddSubsection(col, L"系统分类折叠卡片");
        col->AddChild(card2.shared());
        AddSubsection(col, L"任意内容折叠卡片");
        col->AddChild(card3.shared());
        SetScrollablePage(pageCardPage, col.shared());
    }
    };

    // ---------- 主题测试页（DSL 重排）----------
    demoPageBuilders[19] = [&]() {
    auto pageTheme = demoPages[19];
    {
        using namespace ::ZufyUI::dsl;

        auto col = ZCol().spacing(10.0f).margin(Thickness(16, 16, 16, 16));
        AddDemoPageHeader(col, 19);
        auto addActionGrid = [&](int columns,
            const std::vector<std::pair<std::wstring, std::function<void()>>>& actions) {
            auto grid = std::make_shared<GridLayout>();
            grid->SetFillWidth(true);
            grid->SetColumnCount(columns);
            grid->SetRowCount(max(1, ((int)actions.size() + columns - 1) / columns));
            grid->SetSpacing(8.0f, 8.0f);
            for (int c = 0; c < columns; ++c) grid->SetColumnStretch(c, 1.0f);
            for (int index = 0; index < (int)actions.size(); ++index) {
                auto button = std::make_shared<Button>(actions[(size_t)index].first);
                button->SetWidth(0.0f);
                button->SetFillWidth(true);
                button->SetHeight(36.0f);
                button->Clicked.connect(actions[(size_t)index].second);
                grid->AddChild(button, index / columns, index % columns, 1, 1);
            }
            col->AddChild(grid);
        };


        AddSection(col, L"主题系统：切换浅色 / 深色 / 高对比度（也可模拟系统主题变化）");
        addActionGrid(3, {
            { L"浅色", []() { ThemeManager::SetLightAppTheme(); } },
            { L"深色", []() { ThemeManager::SetDarkAppTheme(); } },
            { L"高对比度", []() { ThemeManager::SetAppTheme(Theme::HighContrast()); } },
            { L"模拟系统:深色", []() { ThemeManager::DebugForceSystemTheme(true, true, false); } },
            { L"模拟系统:高对比度", []() { ThemeManager::DebugForceSystemTheme(true, false, true); } },
            { L"关闭模拟", []() { ThemeManager::DebugForceSystemTheme(false, false, false); } }
        });

        AddSection(col, L"StyleProvider v2：默认 Fluent / 厂商渐变 / Gallery / 紧凑主题（只换绘制值，不改交互与布局）");
        auto vendor = MakeShowcaseProvider(false);
        auto gallery = MakeShowcaseProvider(true);
        struct PaintDemoProvider final : StyleProvider {
            StyleSnapshot ResolveResources(const StyleQuery& query) const override {
                StyleSnapshot out;
                if (query.element && query.element->HasStyleClass(L"paint-demo-text"))
                    out.Set(StyleTokens::TextColor, Color::FromArgb(255, 255, 255, 255));
                return out;
            }
            bool PaintOverride(const StylePaintContext& context,
                               StylePaintLayer layer) const override {
                if (layer != StylePaintLayer::Background || !context.query.element ||
                    !context.query.element->HasStyleClass(L"paint-demo"))
                    return false;
                StyleFill fill = StyleFill::Radial(0.35f, 0.25f, 0.85f, 0.85f, {
                    { 0.0f, Color::FromArgb(235, 48, 145, 220) },
                    { 0.55f, Color::FromArgb(225, 82, 74, 190) },
                    { 1.0f, Color::FromArgb(230, 20, 28, 56) }
                });
                PaintStyleFill(context.renderTarget, context.bounds,
                    StyleCorners(14.0f), fill, 1.0f);
                StrokeStyleBorder(context.renderTarget, context.bounds,
                    StyleCorners(14.0f), Color::FromArgb(180, 255, 255, 255), 1.5f);
                return true;
            }
        };
        auto paintDemo = std::make_shared<PaintDemoProvider>();
        auto compact = std::make_shared<StyleSheetProvider>();
        {
            auto& button = compact->AddResourceRule(L"Button");
            button.SetCorners(StyleTokens::CornerRadius, StyleCorners(2.0f));
            button.SetFill(StyleTokens::BackgroundFill,
                StyleFill::Solid(Color::FromArgb(255, 24, 24, 27)));
            button.SetColor(StyleTokens::TextColor,
                Color::FromArgb(255, 245, 245, 245));
            auto& card = compact->AddResourceRule(L"Card");
            card.SetCorners(StyleTokens::CornerRadius, StyleCorners(2.0f));
            card.SetColor(StyleTokens::BorderColor, Color::FromArgb(255, 64, 64, 70));
            auto& list = compact->AddResourceRule(L"ListView");
            list.SetCorners(StyleTokens::CornerRadius, StyleCorners(2.0f));
            list.SetFill(StyleTokens::RowHoverFill,
                StyleFill::Solid(Color::FromArgb(70, 255, 255, 255)));
        }
        addActionGrid(3, {
            { L"默认 Fluent", [&win]() { win.ClearStyleProvider(); } },
            { L"厂商渐变", [&win, vendor]() { win.SetStyleProvider(vendor); } },
            { L"Gallery 全控件", [&win, navList, gallery, navPageRows]() {
                win.SetStyleProvider(gallery);
                navList->SetSelectedIndex(navPageRows[kPageCount - 1]);
            } },
            { L"紧凑黑色", [&win, compact]() { win.SetStyleProvider(compact); } },
            { L"第三层：自定义绘制", [&win, paintDemo]() { win.SetStyleProvider(paintDemo); } }
        });
        auto paintCard = std::make_shared<Card>();
        paintCard->AddStyleClass(L"paint-demo");
        paintCard->SetUseCache(false);
        paintCard->SetHeight(96.0f);
        auto paintLabel = std::make_shared<Label>(L"PaintOverride：径向渐变 + 自定义背景绘制");
        paintLabel->AddStyleClass(L"paint-demo-text");
        paintCard->SetContent(paintLabel);
        col->AddChild(paintCard);

        AddSection(col, L"Provider 下的扩展控件：表单 / 数据 / 专业组件 / 图层绘制");
        auto providerHint = std::make_shared<Label>(
            L"页签按用途分层：表单与输入、数据与文档、专业组件、图层绘制；每个页签都是独立验证区。");
        providerHint->SetFontSize(12.0f);
        providerHint->SetTextOverflow(Label::TextOverflow::Wrap);
        providerHint->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
        col->AddChild(providerHint);
        auto communityTabs = std::make_shared<TabView>();
        communityTabs->SetFillWidth(true);
        communityTabs->SetHeight(590.0f);

        auto formDemo = std::make_shared<ColumnBox>();
        formDemo->SetSpacing(10.0f);
        formDemo->SetMargin(Thickness(12.0f));
        auto formGrid = std::make_shared<GridLayout>();
        formGrid->SetFillWidth(true);
        formGrid->SetColumnCount(2);
        formGrid->SetRowCount(1);
        formGrid->SetColumnStretch(0, 1.0f);
        formGrid->SetColumnStretch(1, 1.0f);
        formGrid->SetRowStretch(0, 1.0f);
        formGrid->SetSpacing(12.0f, 10.0f);

        auto scheduleCard = std::make_shared<Card>();
        scheduleCard->SetPadding(16.0f);
        auto schedule = std::make_shared<ColumnBox>();
        schedule->SetSpacing(10.0f);
        auto scheduleTitle = std::make_shared<Label>(L"日程与提醒");
        scheduleTitle->SetFontSize(18.0f);
        scheduleTitle->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        schedule->AddChild(scheduleTitle);
        auto scheduleHint = std::make_shared<Label>(L"日期与时间采用一致的表单层级；时间按钮会在 Flyout 中显示大号预览。");
        scheduleHint->SetFontSize(12.0f);
        scheduleHint->SetTextOverflow(Label::TextOverflow::Wrap);
        scheduleHint->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
        schedule->AddChild(scheduleHint);
        schedule->AddChild(std::make_shared<DatePicker>());
        schedule->AddChild(std::make_shared<TimePicker>());
        auto email = std::make_shared<FormField>(L"demo.email", L"通知邮箱", L"请输入邮箱");
        email->SetHelpText(L"仅在保存后发送一条测试提醒。");
        email->GetEditor()->SetPlaceholder(L"name@example.com");
        schedule->AddChild(email);
        auto shortcut = std::make_shared<ShortcutRecorder>();
        shortcut->SetChord({ 'K', true, false, false });
        schedule->AddChild(shortcut);
        auto toasts = std::make_shared<ToastStack>();
        auto toastButton = std::make_shared<Button>(L"保存并显示 Toast");
        toastButton->Clicked.connect([toasts]() {
            toasts->Push(L"设置已保存", InfoLevel::Success, 2500);
        });
        schedule->AddChild(toastButton);
        schedule->AddChild(toasts);
        scheduleCard->SetContent(schedule);
        formGrid->AddChild(scheduleCard, 0, 0);

        auto styleCard = std::make_shared<Card>();
        styleCard->SetPadding(16.0f);
        auto styleForm = std::make_shared<ColumnBox>();
        styleForm->SetSpacing(8.0f);
        auto styleTitle = std::make_shared<Label>(L"外观与标签");
        styleTitle->SetFontSize(18.0f);
        styleTitle->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        styleForm->AddChild(styleTitle);
        auto rating = std::make_shared<Rating>(5);
        rating->SetValue(3);
        styleForm->AddChild(rating);
        auto segment = std::make_shared<SegmentedControl>();
        segment->SetItems({ L"桌面", L"移动", L"网页" });
        styleForm->AddChild(segment);
        styleForm->AddChild(std::make_shared<Pagination>(8));
        styleForm->AddChild(std::make_shared<ColorPicker>());
        auto search = std::make_shared<SearchBox>();
        search->SetFillWidth(true);
        styleForm->AddChild(search);
        auto tags = std::make_shared<TagInput>();
        tags->SetMaxTags(6);
        tags->SetTags({ L"Fluent", L"Provider", L"指令式" });
        styleForm->AddChild(tags);
        styleCard->SetContent(styleForm);
        formGrid->AddChild(styleCard, 0, 1);
        formDemo->AddChild(formGrid);
        auto formScroll = std::make_shared<ScrollViewer>();
        formScroll->SetFillWidth(true);
        formScroll->SetFillHeight(true);
        formScroll->SetHorizontalScrollEnabled(false);
        formScroll->SetHorizontalScrollBarVisibility(ScrollViewer::ScrollBarVisibility::Hidden);
        formScroll->SetContentMargin(Thickness(0.0f));
        formScroll->SetContent(formDemo);
        communityTabs->AddTab(L"表单与输入", formScroll);

        auto dataDemo = std::make_shared<ColumnBox>();
        dataDemo->SetSpacing(8.0f);
        dataDemo->SetMargin(Thickness(10.0f));
        dataDemo->AddChild(std::make_shared<Label>(
            L"用户可编辑数据控件：双击单元格/行/节点或按 F2 打开 Flyout；点击 Apply 提交，Esc/Cancel 取消。"));
        auto gridData = std::make_shared<std::vector<std::vector<std::wstring>>>();
        *gridData = {
            { L"连接", L"已就绪", L"12 ms" },
            { L"缓存", L"刷新中", L"48 ms" },
            { L"渲染器", L"正常", L"6 ms" }
        };
        auto gridSource = std::make_shared<ViewDataSource>();
        gridSource->rows = 3;
        gridSource->columns = 3;
        gridSource->header = [](int col) {
            return col == 0 ? L"项目" : col == 1 ? L"状态" : L"延迟";
        };
        gridSource->read = [gridData](int row, int col) {
            return gridData->at((size_t)row).at((size_t)col);
        };
        gridSource->write = [gridData](int row, int col, const std::wstring& value) {
            gridData->at((size_t)row).at((size_t)col) = value;
        };
        auto demoGrid = std::make_shared<DataGrid>();
        demoGrid->SetFillWidth(true);
        demoGrid->SetHeight(170.0f);
        demoGrid->SetSource(gridSource);
        demoGrid->SetEditor(0, GridEditor::Text);
        demoGrid->SetEditor(1, GridEditor::Choice, { L"已就绪", L"刷新中", L"错误" });
        demoGrid->SetEditor(2, GridEditor::Number);
        demoGrid->SetColumnWidth(0, 210.0f);
        demoGrid->SetColumnWidth(1, 210.0f);
        demoGrid->SetColumnWidth(2, 210.0f);
        dataDemo->AddChild(demoGrid);
        dataDemo->AddChild(std::make_shared<Label>(
            L"ListView 任意内容（按钮模式）：每行可以直接放 Button / Label / 输入框 / 自定义布局，背景与指示器仍由 ListView 绘制。"));
        auto contentList = std::make_shared<ListView>();
        contentList->SetFillWidth(true);
        contentList->SetHeight(126.0f);
        contentList->SetButtonMode(true);
        contentList->SetButtonSpacing(6.0f);
        contentList->SetItemHeight(36.0f);
        contentList->SetItemContentPadding(Thickness(6.0f, 3.0f, 6.0f, 3.0f));
        auto customRow = std::make_shared<RowBox>();
        customRow->SetSpacing(8.0f);
        auto runAction = std::make_shared<Button>(L"运行任务");
        runAction->SetWidth(100.0f);
        runAction->SetHeight(28.0f);
        auto taskState = std::make_shared<Label>(L"待命 · 自定义行内容");
        runAction->Clicked.connect([taskState] { taskState->SetText(L"已运行 · 按钮事件正常到达"); });
        customRow->AddChild(runAction);
        customRow->AddChild(taskState);
        contentList->AddItemContent(customRow, L"自定义按钮行");
        contentList->AddItem(L"普通文本行仍按原有 Label 路径工作");
        dataDemo->AddChild(contentList);
        dataDemo->AddChild(std::make_shared<Label>(
            L"TreeView：节点列也可通过 Flyout 编辑，提交回调负责更新 TreeNode 的显示和数据。"));
        auto editTree = std::make_shared<TreeView>();
        editTree->SetFillWidth(true);
        editTree->SetHeight(130.0f);
        editTree->SetColumnCount(2);
        editTree->SetHeaderLabels({ L"服务", L"状态" });
        auto serviceNode = editTree->AddRoot(std::vector<std::wstring>{ L"渲染服务", L"Enabled" });
        editTree->SetColumnEditor(1, DataEditKind::Choice, { L"Enabled", L"Paused" });
        editTree->SetEditValidator([](const DataEditRequest&, const std::wstring& value) {
            return value.empty() ? DataEditResult::Reject(L"状态不能为空") : DataEditResult::Accept();
        });
        editTree->SetEditCommitter([serviceNode](const DataEditRequest& request, const std::wstring& value) {
            if (!request.node || request.column < 0 || request.column >= (int)request.node->columns.size())
                return DataEditResult::Reject(L"节点已失效");
            if (auto label = request.node->columns[(size_t)request.column]) label->SetText(value);
            return DataEditResult::Accept();
        });
        dataDemo->AddChild(editTree);
        auto jsonViewer = std::make_shared<JsonViewer>();
        jsonViewer->SetHeight(150.0f);
        jsonViewer->SetFillWidth(true);
        jsonViewer->SetJson(L"{\"theme\":\"Fluent\",\"acrylic\":true,\"layers\":[1,2,3]}");
        dataDemo->AddChild(jsonViewer);
        communityTabs->AddTab(L"数据与文档", dataDemo);

        auto professionalDemo = std::make_shared<ColumnBox>();
        professionalDemo->SetSpacing(8.0f);
        professionalDemo->SetMargin(Thickness(10.0f));
        auto diagram = std::make_shared<DiagramCanvas>();
        diagram->SetHeight(170.0f);
        diagram->SetFillWidth(true);
        const int nodeA = diagram->AddNode(L"主题 Provider", 20.0f, 24.0f);
        const int nodeB = diagram->AddNode(L"控件", 210.0f, 70.0f);
        const int nodeC = diagram->AddNode(L"渲染", 400.0f, 24.0f);
        diagram->Link(nodeA, nodeB);
        diagram->Link(nodeB, nodeC);
        professionalDemo->AddChild(diagram);
        communityTabs->AddTab(L"专业控件", professionalDemo);

        auto drawDemo = std::make_shared<ColumnBox>();
        drawDemo->SetSpacing(8.0f);
        drawDemo->SetMargin(Thickness(10.0f));
        auto drawSurface = std::make_shared<DrawSurface>();
        drawSurface->SetWidth(520.0f);
        drawSurface->SetHeight(260.0f);
        drawSurface->AddRoundedRectangle(Rect(0.0f, 0.0f, 520.0f, 260.0f), 18.0f,
            StyleFill::Linear(0.0f, 0.0f, 1.0f, 1.0f, {
                { 0.0f, Color::FromArgb(255, 24, 76, 164) },
                { 0.5f, Color::FromArgb(255, 68, 49, 154) },
                { 1.0f, Color::FromArgb(255, 122, 37, 108) }
            }));
        const uint64_t drawButton = drawSurface->AddRoundedRectangle(
            Rect(34.0f, 84.0f, 180.0f, 48.0f), 10.0f,
            StyleFill::Solid(Color::FromArgb(245, 255, 255, 255)));
        drawSurface->SetLayerFill(drawButton, VisualState::Hover,
            StyleFill::Solid(Color::FromArgb(255, 255, 204, 102)));
        drawSurface->SetLayerFill(drawButton, VisualState::Pressed,
            StyleFill::Solid(Color::FromArgb(255, 255, 174, 54)));
        drawSurface->SetLayerFill(drawButton, VisualState::Selected,
            StyleFill::Solid(Color::FromArgb(255, 116, 226, 158)));
        drawSurface->AddEllipse(Rect(385.0f, 34.0f, 88.0f, 88.0f),
            StyleFill::Radial(0.35f, 0.28f, 0.75f, 0.75f, {
                { 0.0f, Color::FromArgb(255, 255, 255, 255) },
                { 1.0f, Color::FromArgb(70, 255, 255, 255) }
            }));
        drawSurface->AddPolygon(Rect(370.0f, 150.0f, 112.0f, 66.0f),
            { { 56.0f, 0.0f }, { 112.0f, 66.0f }, { 0.0f, 66.0f } },
            StyleFill::Solid(Color::FromArgb(220, 78, 226, 166)));
        drawSurface->AddPath(Rect(300.0f, 36.0f, 62.0f, 62.0f),
            [](ID2D1RenderTarget* rt) {
                return SvgPathGeometry(rt,
                    L"M 50 0 L 61 35 L 98 35 L 68 57 L 79 92 L 50 70 L 21 92 L 32 57 L 2 35 L 39 35 Z",
                    D2D1::RectF(0.0f, 0.0f, 100.0f, 100.0f),
                    D2D1::RectF(0.0f, 0.0f, 62.0f, 62.0f));
            }, StyleFill::Solid(Color::FromArgb(245, 255, 229, 143)));
        drawSurface->AddText(Rect(34.0f, 146.0f, 300.0f, 34.0f),
            L"DrawSurface：线性/径向渐变、几何图层与状态绘制",
            FontSpec{}, Color::FromArgb(255, 255, 255, 255));
        auto drawStatus = std::make_shared<Label>(L"点击左侧白色按钮：Hover → Pressed → Selected");
        drawSurface->LayerClicked.connect([drawStatus](uint64_t) {
            drawStatus->SetText(L"LayerClicked：交互图层已选中");
        });
        drawDemo->AddChild(drawSurface);
        drawDemo->AddChild(drawStatus);
        communityTabs->AddTab(L"图层绘制", drawDemo);
        col->AddChild(communityTabs);

        AddSection(col, L"阴影模式：Filled / Outer / OuterInner（半透明大表面实际效果）");
        col->AddChild(ZLbl(L"三种模式使用相同颜色、偏移和模糊；Outer 挖空内部，OuterInner 再叠加向内渐隐阴影。")
            .with(&Label::SetTextOverflow, Label::TextOverflow::Wrap).shared());
        auto shadowSamples = std::make_shared<GridLayout>();
        shadowSamples->SetColumnCount(3);
        shadowSamples->SetRowCount(1);
        shadowSamples->SetSpacing(18.0f, 10.0f);
        shadowSamples->SetHeight(150.0f);
        shadowSamples->SetFillWidth(true);
        for (int i = 0; i < 3; ++i) shadowSamples->SetColumnStretch(i, 1.0f);
        const ShadowMode modes[] = {
            ShadowMode::Filled, ShadowMode::Outer, ShadowMode::OuterInner
        };
        const wchar_t* modeNames[] = { L"Filled", L"Outer", L"OuterInner" };
        const wchar_t* modeDetails[] = {
            L"旧式填充：半透明中心会看到阴影",
            L"仅外轮廓：中心保持通透",
            L"外阴影 + 向内渐隐的边缘阴影"
        };
        for (int i = 0; i < 3; ++i) {
            auto card = std::make_shared<Card>();
            card->SetPadding(16.0f);
            card->SetShadow(true);
            card->SetShadowMode(modes[i]);
            card->SetShadowBlur(14.0f);
            card->SetShadowOffset(0.0f, 4.0f);
            card->SetShadowColor(Color::FromArgb(110, 0, 0, 0));
            auto body = std::make_shared<ColumnBox>();
            body->SetSpacing(8.0f);
            body->SetJustify(Justify::Center);
            auto title = std::make_shared<Label>(modeNames[i]);
            title->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            title->SetFontSize(16.0f);
            auto detail = std::make_shared<Label>(modeDetails[i]);
            detail->SetFontSize(12.0f);
            detail->SetTextOverflow(Label::TextOverflow::Wrap);
            body->AddChild(title);
            body->AddChild(detail);
            card->SetLayout(body);
            shadowSamples->AddChild(card, 0, i);
        }
        col->AddChild(shadowSamples);

        AddSection(col, L"当前主题每个 ThemeRole 的取值（色卡）");
        auto swatch = std::make_shared<ThemeSwatch>();
        swatch->SetFillWidth(true);
        col->AddChild(swatch);

        AddSection(col, L"控件在主题下的实际外观");
        col->AddChild(ZRow(
            ZTxt(L"文本框").width(140.0f),
            ZCombo().items({ L"选项 A", L"选项 B" }).with(&ComboBox::SetSelectedIndex, 0),
            ZToggle(true),
            ZProgress().value(0.6f).width(120.0f).height(22.0f)
        ).spacing(8.0f).height(34.0f).shared());

        col->AddChild(ZList().height(120.0f).fillWidth(true)
                            .items({ L"列表项 1", L"列表项 2", L"列表项 3", L"列表项 4", L"列表项 5", L"列表项 6" }).shared());

        SetScrollablePage(pageTheme, col.shared());
    }
    };

    // ---------- DSL 综合演示页（原"复杂构造测试页"）----------
    demoPageBuilders[20] = [&]() {
    auto pageDsl = demoPages[20];
    {
        using namespace ::ZufyUI::dsl;
        auto clicks = std::make_shared<int>(0);
        auto counter = ZLbl(L"点击次数：0");

        auto makeBtn = [&](const std::wstring& t, int d) {
            return ZBtn(t).size(84.0f, 30.0f).on<&Button::Clicked>([clicks, counter, d]() {
                *clicks += d;
                counter->SetText(L"点击次数：" + std::to_wstring(*clicks));
            });
        };

        auto tint = [](ThemeRole r) { Color c = ThemeManager::AppTheme().Get(r); c.a = 0.16f; return c; };

        auto col = ZCol().spacing(10.0f).margin(Thickness(16, 16, 16, 16));
        AddDemoPageHeader(col, 20);


        AddSection(col, L"链式构造 + 连信号（多个按钮共用一个计数）");
        col->AddChild(
            ZRow(
                makeBtn(L"+1", 1), makeBtn(L"+10", 10), makeBtn(L"-1", -1),
                ZCheck(L"复选").checked(true),
                ZToggle(false).on<&ToggleSwitch::Toggled>([](bool) {})
            ).spacing(8.0f).shared());
        col.add(counter);                       // add() 的 ColumnBox 分支

        AddSection(col, L"items() 批量加项 / Grid 坐标（Cell）");
        col->AddChild(
            ZList().fillWidth(true).height(90.0f)
                  .items({ L"DSL 列表项 1", L"DSL 列表项 2", L"DSL 列表项 3", L"DSL 列表项 4" })
                  .shared());

        // Grid 坐标：ZCell(行, 列, 子元素)；色块取主题色 + 低 alpha（原来硬编码三个固定色）
        col->AddChild(
            ZGrid(
                ZCell(0, 0, ZLbl(L"强调色").background(tint(ThemeRole::Accent))),
                ZCell(1, 0, ZLbl(L"成功色").background(tint(ThemeRole::Success))),
                ZCell(2, 0, ZLbl(L"危险色").background(tint(ThemeRole::Danger)))
            ).spacing(6.0f, 6.0f).shared());

        AddSection(col, L"Expander / 输入回显 / 进度");
        col->AddChild(
            ZExpander(L"DSL 折叠卡片", L"内容也是 DSL 构建")
                .with(&Expander::SetExpanded, true)
                .with(&Expander::SetContent,
                      ZCol(ZLbl(L"展开内容 1"), ZBtn(L"卡片内按钮").size(120.0f, 30.0f).on<&Button::Clicked>([]() { ZuiInfo(L"提示", L"DSL 折叠卡片内的按钮"); }).shared()).shared())
                .shared());

        auto echo = ZLbl(L"输入回显：");
        auto tbi = ZTxt(L"在此输入").width(220.0f);
        tbi.on<&TextBox::TextChanged>([echo](const std::wstring& s) { echo->SetText(L"输入回显：" + s); });
        col->AddChild(ZRow(tbi.shared(), echo.shared()).spacing(8.0f).shared());

        col->AddChild(ZProgress().value(0.65f).width(160.0f).height(22.0f).shared());

        AddSection(col, L"图表也能直接嵌进布局（Pie / Bar）");
        col->AddChild(
            ZRow(
                ZPie().size(220.0f, 170.0f).slice(L"A", 3).slice(L"B", 5).slice(L"C", 2),
                ZBar().size(360.0f, 170.0f).category(L"一").category(L"二").category(L"三")
                         .series(L"甲", { 3, 5, 2 }).series(L"乙", { 2, 4, 6 })
            ).spacing(8.0f).shared());

        SetScrollablePage(pageDsl, col.shared());
    }
    };

    // ---------- 环境与组合矩阵（主题 × 背景 × 嵌套 × 尺寸边界）----------
    // 目的：把"单独看没问题、组合起来才暴露"的情况放进同一页，方便切换后一眼对比。
    demoPageBuilders[21] = [&]() {
    auto pageEnv = demoPages[21];
    {
        using namespace ::ZufyUI::dsl;


        auto col = ZCol().spacing(8.0f).margin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 21);


        // ---- 1. 主题 × 背景：3×3 = 9 种组合，可逐个切换或循环遍历 ----
        AddSection(col, L"主题与背景组合");
        auto comboIdx = std::make_shared<int>(0);
        auto comboLabel = ZLbl(L"当前组合：1/9").shared();
        auto applyCombo = [comboIdx, comboLabel, w = &win](int i) {
            *comboIdx = ((i % 9) + 9) % 9;
            int ti = *comboIdx / 3, bi = *comboIdx % 3;
            if (ti == 0) ThemeManager::SetLightAppTheme();
            else if (ti == 1) ThemeManager::SetDarkAppTheme();
            else ThemeManager::SetAppTheme(Theme::HighContrast());
            // 不传 tint → 叠加底色跟随主题（这就是"跟随主题"语义）
            w->SetBackdrop(bi == 0 ? Backdrop::None : (bi == 1 ? Backdrop::Acrylic : Backdrop::Mica));
            static const wchar_t* tn[] = { L"浅色", L"深色", L"高对比度" };
            static const wchar_t* bn[] = { L"无背景", L"亚克力", L"云母" };
            comboLabel->SetText(std::wstring(L"当前组合：") + std::to_wstring(*comboIdx + 1) + L"/9　→　" + tn[ti] + L" + " + bn[bi]);
        };
        applyCombo(0);
        col->AddChild(ZRow(
            ZBtn(L"上一组").on<&Button::Clicked>([applyCombo, comboIdx]() { applyCombo(*comboIdx - 1); }),
            ZBtn(L"下一组（循环）").on<&Button::Clicked>([applyCombo, comboIdx]() { applyCombo(*comboIdx + 1); }),
            ZBtn(L"浅色").on<&Button::Clicked>([]() { ThemeManager::SetLightAppTheme(); }),
            ZBtn(L"深色").on<&Button::Clicked>([]() { ThemeManager::SetDarkAppTheme(); }),
            ZBtn(L"高对比度").on<&Button::Clicked>([]() { ThemeManager::SetAppTheme(Theme::HighContrast()); }),
            comboLabel
        ).spacing(8.0f).shared());
        col->AddChild(ZRow(
            ZBtn(L"背景：无").on<&Button::Clicked>([w = &win]() { w->SetBackdrop(Backdrop::None); }),
            ZBtn(L"背景：亚克力").on<&Button::Clicked>([w = &win]() { w->SetBackdrop(Backdrop::Acrylic); }),
            ZBtn(L"背景：云母").on<&Button::Clicked>([w = &win]() { w->SetBackdrop(Backdrop::Mica); }),
            ZLbl(L"（都不传 tint → 底色跟随主题；显式 tint 才锁定）")
        ).spacing(8.0f).shared());

        // ---- 2. DPI / 尺寸边界：布局在不同尺寸与缩放下是否还成立 ----
        AddSection(col, L"DPI 与窗口尺寸");
        auto dpiLabel = ZLbl(L"（点「查询」读取当前 DPI / 客户区尺寸）").shared();
        auto queryDpi = [dpiLabel, w = &win]() {
            HWND h = w->GetHwnd();
            int dpi = h ? (int)GetDpiForWindow(h) : 96;
            RECT cr{}; if (h) GetClientRect(h, &cr);
            wchar_t buf[200];
            swprintf(buf, 200, L"DPI=%d　缩放=%.0f%%　客户区=%d×%d",
                     dpi, dpi * 100.0 / 96.0, (int)(cr.right - cr.left), (int)(cr.bottom - cr.top));
            dpiLabel->SetText(buf);
        };
        col->AddChild(ZRow(
            ZBtn(L"查询").on<&Button::Clicked>(queryDpi),
            ZBtn(L"800×600（最小）").on<&Button::Clicked>([w = &win]() { w->SetSize(800, 600); }),
            ZBtn(L"1024×768").on<&Button::Clicked>([w = &win]() { w->SetSize(1024, 768); }),
            ZBtn(L"1280×720").on<&Button::Clicked>([w = &win]() { w->SetSize(1280, 720); }),
            dpiLabel
        ).spacing(8.0f).shared());

        // ---- 3. 窗口周边组合：自定义标题栏 × 标题栏可见 × 可调整大小 ----
        AddSection(col, L"窗口框架组合");
        col->AddChild(ZRow(
            ZLbl(L"自定义标题栏").width(120.0f),
            ZToggle(true).on<&ToggleSwitch::Toggled>([w = &win, titleBar](bool on) {
                if (on) w->SetCustomTitleBar(titleBar); else w->SetCustomTitleBar(nullptr); }),
            ZLbl(L"标题栏可见").width(100.0f).margin(Thickness(12, 0, 0, 0)),
            ZToggle(true).on<&ToggleSwitch::Toggled>([w = &win](bool on) { w->SetTitleBarVisible(on); }),
            ZLbl(L"可调整大小").width(100.0f).margin(Thickness(12, 0, 0, 0)),
            ZToggle(true).on<&ToggleSwitch::Toggled>([w = &win](bool on) { w->SetResizable(on); })
        ).spacing(8.0f).shared());

        // ---- 4. 深层嵌套：TabView → PageHost → Col/Row；TabView → Expander → ListView；TabView → TableView ----
        AddSection(col, L"深层嵌套组合");
        auto deep = ZTabs().height(210.0f).fillWidth(true);
        auto host2 = ZPages().height(120.0f);
        for (int i = 1; i <= 2; ++i) {
            auto pg = ZPage();
            pg->SetLayout(ZCol().spacing(6.0f).margin(Thickness(8, 8, 8, 8))
                .add(ZLbl(L"页中页 " + std::to_wstring(i) + L"：再套一层 PageHost"))
                .add(ZRow(ZBtn(L"按钮").on<&Button::Clicked>([]() { ZuiInfo(L"提示", L"页中页里的按钮"); }), ZCheck(L"勾选"), ZToggle(true), ZProgress().value(0.3f * i).width(120.0f)).spacing(10.0f).shared())
                .shared());
            host2->AddPage(pg.shared());
        }
        deep->AddTab(ZLbl(L"页中页").shared(), host2.shared(), false);
        deep->AddTab(ZLbl(L"卡片套列表").shared(),
            ZExpander(L"卡片里的列表", L"Expander → ListView")
                .with(&Expander::SetExpanded, true)
                .with(&Expander::SetContent,
                      ZList().height(90.0f).fillWidth(true).items({ L"嵌套甲", L"嵌套乙", L"嵌套丙" }).shared())
                .shared(), false);
        auto tv3 = ZTable().rows(4).cols(2).header(0, L"列一").header(1, L"列二").height(130.0f).fillWidth(true);
        for (int r = 0; r < 4; ++r) tv3.cell(r, 0, L"行" + std::to_wstring(r + 1)).cell(r, 1, L"值" + std::to_wstring(r * 7));
        deep->AddTab(ZLbl(L"表格").shared(), tv3.shared(), false);
        col->AddChild(deep.shared());

        // ---- 5. 控件墙：切主题后一屏目检所有控件 ----
        AddSection(col, L"全控件主题巡检");
        col->AddChild(ZGrid(
            ZCell(0, 0, ZLbl(L"标签")), ZCell(0, 1, ZBtn(L"按钮").on<&Button::Clicked>([]() { ZuiInfo(L"提示", L"控件墙里的按钮"); })), ZCell(0, 2, ZTxt(L"文本框").width(120.0f)),
            ZCell(0, 3, ZCombo().items({ L"下拉 A", L"下拉 B" })),
            ZCell(1, 0, ZCheck(L"复选").checked(true)), ZCell(1, 1, ZRadio(L"单选")),
            ZCell(1, 2, ZToggle(true)),
            ZCell(1, 3, ZSlider().width(120.0f).with(&::ZufyUI::Slider::SetRange, 0.0f, 1.0f).value(0.4f)),
            ZCell(2, 0, ZProgress().value(0.6f).width(120.0f)), ZCell(2, 1, ZRing().value(0.7f)),
            ZCell(2, 2, ZBtn(L"禁用按钮").enabled(false)), ZCell(2, 3, ZTxt(L"只读").with(&TextBox::SetReadOnly, true).width(120.0f)),
            ZCell(3, 0, ZCard().padding(8.0f).with(&::ZufyUI::Card::SetShadow, true)
                           .apply([](::ZufyUI::Card& c) {
                               if (auto g = c.GetLayoutAs<GridLayout>()) g->AddChild(std::make_shared<Label>(L"带阴影卡片"), 0, 0); })),
            ZCell(3, 1, ZList().height(70.0f).items({ L"列表 1", L"列表 2" })),
            ZCell(3, 2, ZTree().size(150.0f, 70.0f).roots({ L"根 1", L"根 2" })),
            ZCell(3, 3, ZPie().size(150.0f, 70.0f).slice(L"A", 3).slice(L"B", 2))
        ).spacing(8.0f, 8.0f).shared());

        // ---- 6. 边界 / 异常态 ----
        AddSection(col, L"边界与异常态");
        col->AddChild(ZRow(
            ZLbl(L"超长文本应显示省略号而不是撑破容器：这一行故意写得非常非常非常非常非常非常非常长").width(240.0f)
                .with(&Label::SetTextOverflow, Label::TextOverflow::Ellipsis),
            ZList().width(120.0f).height(60.0f),                       // 空列表
            ZProgress().value(0.0f).width(80.0f),
            ZProgress().value(1.0f).width(80.0f),
            ZCol().width(56.0f).spacing(4.0f)
                 .add(ZBtn(L"窄").on<&Button::Clicked>([]() { ZuiInfo(L"提示", L"极窄容器里的按钮"); })).add(ZCheck(L"窄")).add(ZToggle(false)).shared()   // 极窄容器
        ).spacing(10.0f).shared());
        col->AddChild(ZCombo().width(240.0f).items({
            L"这一项特别长，用来测试下拉列表里的省略与横向裁剪——第一项",
            L"第二项", L"第三项", L"第四项", L"第五项", L"第六项", L"第七项", L"第八项", L"第九项", L"第十项" }).shared());

        SetScrollablePage(pageEnv, col.shared());
    }
    };

    // ---------- 页面：原生 HWND 子控件（HwndView）—— 全色图 + 复杂布局测试 ----------
    demoPageBuilders[22] = [&]() {
    auto pageHwnd = demoPages[22];
    {
        using namespace ::ZufyUI::dsl;
        auto views = std::make_shared<std::vector<std::shared_ptr<ZufyUI::HwndView>>>();

        auto mkView = [&win, views](int seed) {
            auto v = std::make_shared<ZufyUI::HwndView>(win.GetHwnd());
            v->SetFillWidth(true);
            v->SetFillHeight(true);
            if (HWND w = CreateNativePaintWindow(win.GetHwnd(), seed)) v->SetContentHwnd(w, true);
            views->push_back(v);
            return v;
        };

        auto col = ZCol().spacing(10.0f).margin(Thickness(12, 12, 12, 12));
        AddDemoPageHeader(col, 22);
        auto tip = ZLbl(L"原生 HWND 子控件（HwndView）复杂布局测试：GDI 实时画「全色条 + 彩虹渐变 + 移动扫描线」。\n放入 Card / Grid / 嵌套 Column / ScrollViewer；注意 airspace：HWND 盖在 ZufyUI 内容之上、不随 ScrollViewer 裁剪。");
        tip->SetTextOverflow(Label::TextOverflow::Wrap);
        col->AddChild(tip.shared());

        // 真实 WebView2：由 Demo 动态加载 Loader，主库只通过 HwndView/WebView 适配器接管控制器。
        AddSection(col, L"真实 WebView2（外部 HWND 控制器，默认加载 www.example.com）");
        auto webView = std::make_shared<ZufyUI::WebView>(win.GetHwnd());
        webView->SetFillWidth(true);
        webView->SetHeight(340.0f);
        views->push_back(webView);
        auto webHost = std::make_shared<ZufyUIDemo::WebView2Host>(webView);
        auto webStatus = std::make_shared<Label>(L"准备初始化 WebView2…");
        webStatus->SetFillWidth(true);
        webStatus->SetTextOverflow(Label::TextOverflow::Wrap);
        webStatus->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
        webHost->SetStatusCallback([webStatus](std::wstring_view text, bool error) {
            webStatus->SetText(std::wstring(text));
            webStatus->SetTextColor(error
                ? ThemeColor(ThemeRole::Danger)
                : ThemeColor(ThemeRole::TextSecondary));
        });

        auto urlInput = std::make_shared<TextBox>();
        urlInput->SetFillWidth(true);
        urlInput->SetHorizontalStretchWeight(1.0f);
        urlInput->SetText(ZufyUIDemo::DefaultWebView2Url);
        auto loadButton = std::make_shared<Button>(L"加载");
        loadButton->Clicked.connect([webHost, urlInput]() {
            webHost->Navigate(urlInput->GetText());
        });
        auto urlRow = std::make_shared<RowBox>();
        urlRow->SetFillWidth(true);
        urlRow->SetSpacing(8.0f);
        urlRow->AddChild(urlInput);
        urlRow->AddChild(loadButton);

        auto webHeading = std::make_shared<Label>(L"WebView2 / HwndView");
        webHeading->SetFontSize(16.0f);
        webHeading->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        auto webBody = std::make_shared<ColumnBox>();
        webBody->SetFillWidth(true);
        webBody->SetSpacing(8.0f);
        webBody->AddChild(webHeading);
        webBody->AddChild(urlRow);
        webBody->AddChild(webStatus);
        webBody->AddChild(webView);
        auto webCard = std::make_shared<Card>();
        webCard->SetFillWidth(true);
        webCard->SetPadding(12.0f);
        webCard->SetContent(webBody);
        col->AddChild(webCard);

        win.Closed.connect([webHost]() { webHost->Close(); });
        detail::QueueToUIThread([webHost]() {
            webHost->Initialize(ZufyUIDemo::DefaultWebView2Url);
        });

        AddSection(col, L"同进程 GDI 原生 HWND：Card / Grid / 嵌套 Column / ScrollViewer");
        // 左：Card 内 2 列 Grid（A 无 margin / B 带 margin）
        auto card = ZCard().padding(10.0f).with(&ZufyUI::Card::SetShadow, true);
        if (auto g = card->GetLayoutAs<GridLayout>()) {
            g->SetSpacing(8.0f, 8.0f);
            g->SetColumnStretch(0, 1.0f); g->SetColumnStretch(1, 1.0f); g->SetRowStretch(1, 1.0f);
            g->AddChild(ZLbl(L"Card / Grid：A（左） + B（右，带 margin）").shared(), 0, 0, 1, 2);
            auto a = mkView(0);
            auto b = mkView(1); b->SetMargin(Thickness(10, 10, 10, 10));
            g->AddChild(a, 1, 0, 1, 1);
            g->AddChild(b, 1, 1, 1, 1);
        }
        card->SetHeight(230.0f);
        card->SetHorizontalStretchWeight(1.0f);

        // 右：嵌套 Column + 固定高 HWND + ScrollViewer（里面再放一个 HWND，滚出去看裁剪/位置）
        auto right = std::make_shared<ColumnBox>();
        right->SetSpacing(8.0f);
        right->SetHeight(230.0f);
        right->SetHorizontalStretchWeight(1.0f);
        right->AddChild(std::make_shared<Label>(L"Column + ScrollViewer（滚出去观察裁剪/位置）"));
        auto c = mkView(2); c->SetHeight(110.0f); right->AddChild(c);
        auto sv = std::make_shared<ScrollViewer>();
        sv->SetFillWidth(true);
        sv->SetVerticalStretchWeight(1.0f);
        auto tall = std::make_shared<ColumnBox>();
        tall->SetSpacing(6.0f);
        for (int i = 0; i < 12; ++i) tall->AddChild(std::make_shared<Label>(L"滚动占位行 " + std::to_wstring(i + 1)));
        auto d = mkView(3); d->SetHeight(150.0f); tall->AddChild(d);
        for (int i = 0; i < 12; ++i) tall->AddChild(std::make_shared<Label>(L"滚动占位行 " + std::to_wstring(i + 13)));
        sv->SetContent(tall);
        right->AddChild(sv);

        auto mainRow = ZRow(card.shared(), right).spacing(12.0f);
        mainRow->SetFillWidth(true);
        col->AddChild(mainRow.shared());

        // 进程外：启动独立进程里的窗口（--outproc 生产者），由 HwndView 定位/托管
        AddSubsection(col, L"进程外 HwndView");
        auto outView = std::make_shared<ZufyUI::HwndView>(win.GetHwnd());
        outView->SetFillWidth(true);
        outView->SetHeight(150.0f);
        {
            wchar_t exe[MAX_PATH]{};
            GetModuleFileNameW(nullptr, exe, MAX_PATH);
            std::wstring cmd = L"\"" + std::wstring(exe) + L"\" --outproc";
            STARTUPINFOW si{}; si.cb = sizeof(si);
            PROCESS_INFORMATION pi{};
            if (CreateProcessW(exe, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
                CloseHandle(pi.hThread);
                HANDLE prodProc = pi.hProcess;   // 窗口关闭时兜底结束生产者进程
                win.Closed.connect([prodProc]() { TerminateProcess(prodProc, 0); CloseHandle(prodProc); });
                HWND prod = nullptr;
                for (int i = 0; i < 100 && !prod; ++i) { prod = FindWindowW(L"ZufyUI_OutProcProducer", nullptr); if (!prod) Sleep(20); }
                if (prod) outView->SetContentHwnd(prod, true);
            }
        }
        views->push_back(outView);
        col->AddChild(outView);

        AddSubsection(col, L"可见性与遮挡控制");
        col->AddChild(ZRow(
            ZBtn(L"隐藏全部").on<&Button::Clicked>([views]() { for (auto& v : *views) v->SetVisible(false); }),
            ZBtn(L"显示全部").on<&Button::Clicked>([views]() { for (auto& v : *views) v->SetVisible(true); }),
            ZBtn(L"遮挡 SetObscured(true)").on<&Button::Clicked>([views]() { for (auto& v : *views) v->SetObscured(true); }),
            ZBtn(L"取消遮挡").on<&Button::Clicked>([views]() { for (auto& v : *views) v->SetObscured(false); })
        ).spacing(8.0f).shared());

        SetScrollablePage(pageHwnd, col.shared());
    }
    };

    // ---------- 抽屉（Drawer）----------
    demoPageBuilders[23] = [&]() {
    auto pageDrawer = demoPages[23];
    {
        using namespace ::ZufyUI::dsl;

        auto contentCol = ZCol().spacing(10.0f).margin(Thickness(20, 20, 20, 20));
        AddDemoPageHeader(contentCol, 23);
        auto panelCol = ZCol().spacing(10.0f);

        auto drawerState = ZLbl(L"抽屉：关闭").shared();
        auto modeInfo = ZLbl(L"Overlay：圆角遮罩压暗内容，点外部/按 Esc 可关闭").shared();
        auto sideCombo = ZCombo().items({ L"左侧", L"右侧", L"上侧", L"下侧" }).width(110.0f);
        auto modeCombo = ZCombo().items({ L"Overlay", L"Push", L"Permanent" }).width(130.0f);
        auto openBtn = ZBtn(L"打开");
        auto closeBtn = ZBtn(L"关闭");
        auto panelCloseBtn = ZBtn(L"").size(30.0f, 30.0f)
            .with(&Button::SetIcon, Icon::Close, 12.0f);
        panelCloseBtn->SetAccessibleName(L"关闭抽屉");

        AddSection(contentCol, L"抽屉控制");
        auto tip = ZLbl(L"Drawer 组合测试：下拉选择左/右/上/下 + 三种模式，按钮打开/关闭；面板顶部 X 可关闭。");
        tip->SetTextOverflow(Label::TextOverflow::Wrap);
        contentCol->AddChild(tip.shared());
        contentCol->AddChild(ZRow(sideCombo, modeCombo, openBtn, closeBtn).spacing(8.0f).shared());
        contentCol->AddChild(drawerState);
        contentCol->AddChild(modeInfo);

        AddSection(contentCol, L"主内容示例");
        auto chart = ZBar().width(540.0f).height(170.0f)
            .category(L"一月").category(L"二月").category(L"三月")
            .category(L"四月").category(L"五月").category(L"六月")
            .series(L"访问", { 120, 160, 90, 200, 150, 180 })
            .series(L"转化", { 40, 70, 30, 90, 60, 75 });
        contentCol->AddChild(chart.shared());

        AddSubsection(contentCol, L"基础控件与列表");
        auto threshold = ZSlider().value(42.0f).width(180.0f);
        auto liveToggle = ZToggle(true);
        auto autoRefresh = ZCheck(L"自动刷新");
        contentCol->AddChild(ZRow(
            ZLbl(L"阈值"), threshold, liveToggle, autoRefresh
        ).spacing(12.0f).shared());

        auto mainList = ZList().height(110.0f)
            .items({ L"北区 · 在线设备 128", L"南区 · 在线设备 96", L"东区 · 在线设备 74", L"西区 · 在线设备 61" });
        contentCol->AddChild(mainList.shared());

        auto search = ZTxt().fillWidth(true);
        search->SetPlaceholder(L"搜索名称...");
        auto category = ZCombo().fillWidth(true).items({ L"全部", L"设备", L"告警", L"用户" });
        auto onlyActive = ZCheck(L"只看活动");
        auto countLabel = ZLbl(L"0 项").shared();
        auto filterList = ZList().height(220.0f).fillWidth(true);

        struct FilterRow { std::wstring name; int category; bool active; };
        const std::vector<FilterRow> rows = {
            { L"摄像头 A-01", 1, true },
            { L"摄像头 B-07", 1, false },
            { L"网关 C-12", 1, true },
            { L"高温告警", 2, true },
            { L"离线告警", 2, false },
            { L"用户 张工", 3, true },
            { L"用户 李工", 3, false },
        };
        auto filterListRaw = filterList.ptr();
        auto countLabelRaw = countLabel.get();
        auto applyFilter = [searchRaw = search.ptr(), categoryRaw = category.ptr(),
                            activeRaw = onlyActive.ptr(), filterListRaw, countLabelRaw, rows]() {
            const std::wstring query = searchRaw->GetText();
            const int cat = categoryRaw->GetSelectedIndex();
            const bool only = activeRaw->IsChecked();
            filterListRaw->Clear();
            int shown = 0;
            for (const auto& row : rows) {
                if (cat > 0 && row.category != cat) continue;
                if (only && !row.active) continue;
                if (!query.empty() && row.name.find(query) == std::wstring::npos) continue;
                filterListRaw->AddItem(row.name + (row.active ? L" · 活动" : L" · 停用"));
                ++shown;
            }
            countLabelRaw->SetText(L"筛选结果：" + std::to_wstring(shown) + L" 项");
        };
        applyFilter();
        search->Connect(search->TextChanged, [applyFilter](const std::wstring&) { applyFilter(); });
        category->Connect(category->SelectionChanged, [applyFilter](int) { applyFilter(); });
        onlyActive->Connect(onlyActive->Toggled, [applyFilter](bool) { applyFilter(); });

        auto panelHeader = ZRow(ZLbl(L"筛选面板").fillWidth(true), panelCloseBtn).spacing(8.0f);
        panelCol->AddChild(panelHeader.shared());
        panelCol->AddChild(search.shared());
        panelCol->AddChild(category.shared());
        panelCol->AddChild(onlyActive.shared());
        panelCol->AddChild(countLabel);
        panelCol->AddChild(filterList.shared());

        auto contentScroll = ZScroll().fillWidth(true).fillHeight(true)
            .with(&ScrollViewer::SetHorizontalScrollEnabled, true)
            .with(&ScrollViewer::SetContent, contentCol.shared());
        auto panelScroll = ZScroll().fillWidth(true).fillHeight(true)
            .with(&ScrollViewer::SetHorizontalScrollEnabled, true)
            .with(&ScrollViewer::SetContentMargin, Thickness(4, 4, 4, 4))
            .with(&ScrollViewer::SetContent, panelCol.shared());

        auto drawer = ZDrawer(contentScroll, panelScroll);
        drawer->SetPanelSize(320.0f);
        drawer->SetPanelCornerRadius(12.0f);
        drawer->SetContentBorderCornerRadius(12.0f);
        Color hostBorder = ThemeColor(ThemeRole::Border);
        hostBorder.a = max(hostBorder.a, 0.28f);
        drawer->SetContentBorderColor(hostBorder);
        drawer->SetPanelBorderColor(hostBorder);
        drawer->SetDismissOnScrimClick(true);
        drawer->SetDismissOnEscape(true);
        auto d = drawer.ptr();

        auto modeInfoRaw = modeInfo.get();
        auto closeBtnRaw = closeBtn.ptr();
        auto panelCloseBtnRaw = panelCloseBtn.ptr();
        sideCombo->Connect(sideCombo->SelectionChanged, [d](int index) {
            d->SetSide(index == 1 ? DrawerSide::Right : index == 2 ? DrawerSide::Top : index == 3 ? DrawerSide::Bottom : DrawerSide::Left);
        });
        modeCombo->Connect(modeCombo->SelectionChanged, [d, modeInfoRaw, closeBtnRaw, panelCloseBtnRaw](int index) {
            const DrawerMode mode = index == 1 ? DrawerMode::Push
                : (index == 2 ? DrawerMode::Permanent : DrawerMode::Overlay);
            d->SetMode(mode);
            d->SetModal(mode == DrawerMode::Overlay);
            const bool permanent = mode == DrawerMode::Permanent;
            closeBtnRaw->SetVisible(!permanent);
            panelCloseBtnRaw->SetVisible(!permanent);
            modeInfoRaw->SetText(
                mode == DrawerMode::Push ? L"Push：内容让位，面板可关闭"
                : (mode == DrawerMode::Permanent ? L"Permanent：常驻侧栏，Close 无效"
                    : L"Overlay：圆角遮罩压暗内容，点外部/按 Esc 可关闭"));
        });
        openBtn->Connect(openBtn->Clicked, [d]() { d->Open(); });
        closeBtn->Connect(closeBtn->Clicked, [d]() { d->Close(); });
        panelCloseBtn->Connect(panelCloseBtn->Clicked, [d]() { d->Close(); });

        auto drawerStateRaw = drawerState.get();
        drawer->Connect(drawer->OpenChanged, [drawerStateRaw](bool open) {
            drawerStateRaw->SetText(open ? L"抽屉：打开" : L"抽屉：关闭");
        });

        pageDrawer->SetLayout(drawer.shared());
    }
    };

    // ===================== 布局实验室：5 个超级复杂页 =====================
    // 每个 tab 都不是单一 demo，而是 5~6 组布局/控件组合；内容使用真实 TextBox/Button/
    // ComboBox/ListView/TableView/TreeView/Chart/Expander/SplitView，而不是只放色块。
    demoPageBuilders[24] = [&]() {
        auto tint = [](ThemeRole role, float alpha = 0.20f) {
            Color c = ThemeColor(role);
            c.a = alpha;
            return c;
        };
        auto tag = [](const std::wstring& text, float w, float h, Color bg) {
            auto l = std::make_shared<Label>(text);
            l->SetWidth(w);
            l->SetHeight(h);
            l->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            l->SetBackgroundColor(bg);
            l->SetBackgroundCornerRadius(6.0f);
            return l;
        };
        auto wrapLabel = [](const std::wstring& text, float w) {
            auto l = std::make_shared<Label>(text);
            l->SetWidth(w);
            l->SetTextOverflow(Label::TextOverflow::Wrap);
            return l;
        };
        auto section = [](const std::wstring& title, const std::shared_ptr<UIElement>& content) {
            auto box = std::make_shared<Card>();
            box->SetFillWidth(true);
            auto col = std::make_shared<ColumnBox>();
            col->SetSpacing(8.0f);
            auto t = std::make_shared<Label>(title);
            t->SetFontSize(15.0f);
            col->AddChild(t);
            col->AddChild(content);
            box->SetContent(col);
            return box;
        };
        auto makeInput = [](const std::wstring& placeholder, float w) {
            auto e = std::make_shared<TextBox>();
            e->SetPlaceholder(placeholder);
            e->SetWidth(w);
            e->SetHeight(34.0f);
            return e;
        };
        auto labStatus = std::make_shared<Label>(L"最近操作：等待点击实验区内的按钮");
        labStatus->SetFontSize(12.0f);
        labStatus->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
        auto makeButton = [labStatus](const std::wstring& text, float w = 92.0f) {
            auto b = std::make_shared<Button>(text);
            b->SetWidth(w);
            b->SetHeight(34.0f);
            b->Clicked.connect([labStatus, text]() {
                labStatus->SetText(L"最近操作：" + text);
            });
            return b;
        };
        auto makeList = [](float h) {
            auto l = std::make_shared<ListView>();
            l->SetFillWidth(true);
            l->SetHeight(h);
            return l;
        };
        auto makeTable = [](float h) {
            auto t = std::make_shared<TableView>();
            t->SetFillWidth(true);
            t->SetHeight(h);
            t->SetRowCount(8);
            t->SetColumnCount(3);
            t->SetHeaderLabel(0, L"名称");
            t->SetHeaderLabel(1, L"状态");
            t->SetHeaderLabel(2, L"数值");
            for (int r = 0; r < 8; ++r) {
                t->SetItem(r, 0, L"节点 " + std::to_wstring(r + 1));
                t->SetItem(r, 1, (r % 3) ? L"在线" : L"离线");
                t->SetItem(r, 2, std::to_wstring((r + 1) * 17));
            }
            return t;
        };
        auto makeTree = [](float h) {
            auto t = std::make_shared<TreeView>();
            t->SetFillWidth(true);
            t->SetHeight(h);
            t->SetColumnCount(1);
            auto root = t->AddRoot(L"根节点");
            for (int i = 0; i < 5; ++i) {
                auto c = t->AddChild(root, L"子节点 " + std::to_wstring(i + 1));
                t->AddChild(c, L"孙节点 " + std::to_wstring(i + 1));
            }
            t->ExpandAll();
            return t;
        };
        auto makeBar = [](float w, float h) {
            auto c = std::make_shared<BarChart>();
            c->SetWidth(w);
            c->SetHeight(h);
            c->AddSeries(L"访问");
            c->AddSeries(L"转化");
            c->AddCategory(L"一");
            c->AddCategory(L"二");
            c->AddCategory(L"三");
            c->AddCategory(L"四");
            c->SetSeriesValues(0, { 12.0, 28.0, 19.0, 35.0 });
            c->SetSeriesValues(1, { 5.0, 11.0, 8.0, 16.0 });
            return c;
        };

        auto tabs = std::make_shared<TabView>();
        tabs->SetFillWidth(true);
        tabs->SetFillHeight(true);
        tabs->SetVerticalStretchWeight(1.0f);

        auto addTab = [&](const std::wstring& name, const std::wstring& expected,
                          const std::shared_ptr<ColumnBox>& body) {
            auto page = std::make_shared<Page>();
            auto col = std::make_shared<ColumnBox>();
            // 不固定宽度：Page ScrollViewer 给视口宽，Card 用 FillWidth 正常铺满；
            // 只有内容最小尺寸确实超过视口时才由 ScrollViewer 出横向滚动。
            col->SetSpacing(10.0f);
            col->SetMargin(Thickness(14, 14, 14, 14));
            auto title = std::make_shared<Label>(name);
            title->SetWidth(660.0f);
            title->SetFontSize(20.0f);
            title->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            auto expect = wrapLabel(L"预期：" + expected, 660.0f);
            expect->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
            expect->SetAlignment(Label::HAlign::Center, Label::VAlign::Top);
            col->AddChild(title);
            col->AddChild(expect);
            col->AddChild(body);
            page->SetScrollableContent(col);
            tabs->AddTab(name, page);
        };

        // ------------------------------------------------------------------
        // 01 对齐组合：居中表单 / 右对齐 / 垂直居中 / SpaceBetween / SpaceAround / 嵌套 Page
        // ------------------------------------------------------------------
        {
            auto body = std::make_shared<ColumnBox>();
            body->SetSpacing(12.0f);

            auto form = std::make_shared<ColumnBox>();
            form->SetSpacing(8.0f);
            form->SetCrossAlign(LayoutAlignment::Center);
            form->AddChild(tag(L"登录", 300.0f, 34.0f, tint(ThemeRole::Accent)));
            form->AddChild(makeInput(L"用户名", 300.0f));
            form->AddChild(makeInput(L"密码", 300.0f));
            form->AddChild(makeButton(L"登录", 300.0f));
            auto formCard = std::make_shared<Card>();
            formCard->SetWidth(360.0f);
            formCard->SetHeight(250.0f);
            formCard->SetContentAlignment(LayoutAlignment::Center, LayoutAlignment::Center);
            formCard->SetContent(form);
            auto centerRow = std::make_shared<RowBox>();
            centerRow->SetFillWidth(true);
            centerRow->SetJustify(Justify::Center);
            centerRow->AddChild(formCard);
            body->AddChild(section(L"居中表单（Row justify Center + Card 内容居中）", centerRow));

            auto toolbar = std::make_shared<RowBox>();
            toolbar->SetFillWidth(true);
            toolbar->SetSpacing(8.0f);
            toolbar->SetJustify(Justify::End);
            toolbar->SetCrossAlign(LayoutAlignment::Center);
            toolbar->AddChild(makeInput(L"搜索名称", 220.0f));
            auto cat = std::make_shared<ComboBox>();
            cat->SetWidth(110.0f);
            cat->AddItem(L"全部");
            cat->AddItem(L"设备");
            cat->AddItem(L"告警");
            toolbar->AddChild(cat);
            toolbar->AddChild(makeButton(L"查询"));
            toolbar->AddChild(makeButton(L"重置"));
            body->AddChild(section(L"右对齐工具栏（justify End；输入框/下拉/按钮同一基线）", toolbar));

            auto vertical = std::make_shared<ColumnBox>();
            vertical->SetFillWidth(true);
            vertical->SetFillHeight(true);
            vertical->SetSpacing(10.0f);
            vertical->SetJustify(Justify::Center);
            vertical->SetCrossAlign(LayoutAlignment::Center);
            auto ring = std::make_shared<ProgressRing>(54.0f);
            ring->SetIndeterminate(true);
            vertical->AddChild(ring);
            vertical->AddChild(tag(L"正在同步数据", 220.0f, 32.0f, tint(ThemeRole::Success)));
            auto pb = std::make_shared<ProgressBar>();
            pb->SetWidth(240.0f);
            pb->SetHeight(18.0f);
            pb->SetValue(0.67f);
            vertical->AddChild(pb);
            auto verticalCard = std::make_shared<Card>();
            verticalCard->SetFillWidth(true);
            verticalCard->SetHeight(230.0f);
            verticalCard->SetContent(vertical);
            body->AddChild(section(L"垂直居中（Column justify Center + cross Center）", verticalCard));

            auto between = std::make_shared<RowBox>();
            between->SetFillWidth(true);
            between->SetHeight(66.0f);
            between->SetJustify(Justify::SpaceBetween);
            between->SetCrossAlign(LayoutAlignment::Center);
            between->AddChild(tag(L"左侧", 100.0f, 34.0f, tint(ThemeRole::Accent)));
            auto combo = std::make_shared<ComboBox>();
            combo->SetWidth(130.0f);
            combo->AddItem(L"选项 A");
            combo->AddItem(L"选项 B");
            between->AddChild(combo);
            between->AddChild(makeInput(L"中间输入", 160.0f));
            between->AddChild(makeButton(L"右侧按钮"));
            body->AddChild(section(L"SpaceBetween（首尾贴边，中间元素等距）", between));

            auto around = std::make_shared<RowBox>();
            around->SetFillWidth(true);
            around->SetHeight(76.0f);
            around->SetJustify(Justify::SpaceAround);
            around->SetCrossAlign(LayoutAlignment::Center);
            auto t1 = std::make_shared<ToggleSwitch>(); t1->SetOn(true);
            auto t2 = std::make_shared<CheckBox>(L"自动刷新"); t2->SetChecked(true);
            auto s1 = std::make_shared<Slider>(); s1->SetWidth(140.0f); s1->SetRange(0.0f, 100.0f); s1->SetValue(42.0f);
            around->AddChild(tag(L"环绕 A", 90.0f, 34.0f, tint(ThemeRole::Success)));
            around->AddChild(t1);
            around->AddChild(t2);
            around->AddChild(s1);
            around->AddChild(tag(L"环绕 B", 90.0f, 34.0f, tint(ThemeRole::Danger)));
            body->AddChild(section(L"SpaceAround（两端各半空隙，元素之间完整空隙）", around));

            auto innerPage = std::make_shared<Page>();
            innerPage->SetWidth(340.0f);
            innerPage->SetHeight(170.0f);
            innerPage->SetContentAlignment(LayoutAlignment::Center, LayoutAlignment::Center);
            auto innerCard = std::make_shared<Card>();
            innerCard->SetWidth(260.0f);
            innerCard->SetHeight(120.0f);
            innerCard->SetContent(tag(L"嵌套 Page 内容居中", 220.0f, 40.0f, tint(ThemeRole::Warning)));
            innerPage->SetContent(innerCard);
            auto pageRow = std::make_shared<RowBox>();
            pageRow->SetFillWidth(true);
            pageRow->SetJustify(Justify::Center);
            pageRow->AddChild(innerPage);
            body->AddChild(section(L"嵌套 Page：Page::SetContentAlignment(Center, Center)", pageRow));

            addTab(L"对齐组合", L"居中表单、右侧工具栏、垂直居中、首尾对齐、环绕分布、嵌套 Page 居中。", body);
        }

        // ------------------------------------------------------------------
        // 02 Grid 轨道组合：3×3 / 空轨道 / cell align / 嵌套 / 跨格 / wrap
        // ------------------------------------------------------------------
        {
            auto body = std::make_shared<ColumnBox>();
            body->SetSpacing(12.0f);

            auto g1 = std::make_shared<GridLayout>();
            g1->SetFillWidth(true); g1->SetFillHeight(true);
            g1->SetColumnCount(3); g1->SetRowCount(3);
            g1->SetColumnStretch(0, 1.0f); g1->SetColumnStretch(2, 1.0f);
            g1->SetRowStretch(0, 1.0f); g1->SetRowStretch(2, 1.0f);
            auto center = std::make_shared<Card>();
            center->SetWidth(260.0f); center->SetHeight(120.0f);
            auto centerCol = std::make_shared<ColumnBox>();
            centerCol->SetSpacing(6.0f); centerCol->SetCrossAlign(LayoutAlignment::Center);
            centerCol->AddChild(tag(L"3×3 中间", 180.0f, 36.0f, tint(ThemeRole::Accent)));
            centerCol->AddChild(makeButton(L"真实按钮", 140.0f));
            center->SetContent(centerCol);
            g1->AddChild(center, 1, 1);
            g1->SetSpacing(8.0f, 8.0f);
            g1->SetHeight(300.0f);
            body->AddChild(section(L"3×3 仅放置 (1,1)：空轨道仍保留，中间卡片居中", g1));

            auto g2 = std::make_shared<GridLayout>();
            g2->SetFillWidth(true); g2->SetFillHeight(true);
            g2->SetColumnCount(4); g2->SetRowCount(3);
            g2->SetColumnStretch(0, 1.0f); g2->SetColumnStretch(3, 1.0f);
            g2->SetRowStretch(1, 1.0f);
            g2->AddChild(tag(L"左上", 100.0f, 34.0f, tint(ThemeRole::Accent)), 0, 0);
            g2->AddChild(tag(L"中右", 110.0f, 34.0f, tint(ThemeRole::Success)), 1, 2);
            g2->AddChild(tag(L"右下", 100.0f, 34.0f, tint(ThemeRole::Danger)), 2, 3);
            g2->SetSpacing(8.0f, 8.0f);
            g2->SetHeight(250.0f);
            body->AddChild(section(L"4×3 空轨道：三个控件分散放置，空列/空行不显示占位", g2));

            auto g3 = std::make_shared<GridLayout>();
            g3->SetFillWidth(true); g3->SetFillHeight(true);
            g3->SetColumnCount(3); g3->SetRowCount(3);
            for (int c = 0; c < 3; ++c) g3->SetColumnStretch(c, 1.0f);
            for (int r = 0; r < 3; ++r) g3->SetRowStretch(r, 1.0f);
            g3->AddChild(tag(L"左", 96.0f, 34.0f, tint(ThemeRole::Accent)), 1, 0);
            g3->AddChild(tag(L"中", 96.0f, 34.0f, tint(ThemeRole::Success)), 1, 1);
            g3->AddChild(tag(L"右", 96.0f, 34.0f, tint(ThemeRole::Danger)), 1, 2);
            g3->SetCellAlignment(1, 0, GridLayout::Alignment::Start, GridLayout::Alignment::Center);
            g3->SetCellAlignment(1, 1, GridLayout::Alignment::Center, GridLayout::Alignment::Center);
            g3->SetCellAlignment(1, 2, GridLayout::Alignment::End, GridLayout::Alignment::Center);
            g3->SetSpacing(8.0f, 8.0f);
            g3->SetHeight(220.0f);
            body->AddChild(section(L"Cell 内对齐：左/中/右三个 cell 使用 Start/Center/End", g3));

            auto g4 = std::make_shared<GridLayout>();
            g4->SetFillWidth(true); g4->SetFillHeight(true);
            g4->SetColumnCount(2); g4->SetRowCount(2);
            g4->SetColumnStretch(0, 1.0f); g4->SetColumnStretch(1, 1.0f);
            g4->SetRowStretch(0, 1.0f); g4->SetRowStretch(1, 1.0f);
            auto inner = std::make_shared<GridLayout>();
            inner->SetColumnCount(2); inner->SetRowCount(2);
            inner->SetColumnStretch(0, 1.0f); inner->SetColumnStretch(1, 1.0f);
            inner->SetRowStretch(0, 1.0f); inner->SetRowStretch(1, 1.0f);
            inner->AddChild(makeList(80.0f), 0, 0);
            inner->AddChild(makeTable(80.0f), 0, 1);
            inner->AddChild(makeTree(80.0f), 1, 0);
            inner->AddChild(makeBar(180.0f, 80.0f), 1, 1);
            g4->AddChild(makeList(130.0f), 0, 0);
            g4->AddChild(makeTable(130.0f), 0, 1);
            g4->AddChild(inner, 1, 0, 1, 2);
            g4->SetSpacing(8.0f, 8.0f);
            g4->SetHeight(360.0f);
            body->AddChild(section(L"Grid 嵌套 + 跨列：外层 2×2，内层 2×2，真实数据控件", g4));

            auto g5 = std::make_shared<GridLayout>();
            g5->SetFillWidth(true); g5->SetFillHeight(true);
            g5->SetColumnCount(4); g5->SetRowCount(4);
            for (int c = 0; c < 4; ++c) g5->SetColumnStretch(c, 1.0f);
            for (int r = 0; r < 4; ++r) g5->SetRowStretch(r, 1.0f);
            g5->AddChild(makeBar(180.0f, 100.0f), 0, 0, 1, 2);
            g5->AddChild(makeList(90.0f), 0, 2, 1, 2);
            g5->AddChild(makeTable(120.0f), 1, 0, 1, 3);
            g5->AddChild(makeTree(120.0f), 1, 3, 2, 1);
            g5->AddChild(tag(L"跨两列", 180.0f, 34.0f, tint(ThemeRole::Warning)), 3, 0, 1, 2);
            g5->AddChild(makeButton(L"跨格按钮"), 3, 2);
            g5->SetCellAlignment(3, 2, GridLayout::Alignment::Center, GridLayout::Alignment::End);
            g5->SetSpacing(8.0f, 8.0f);
            g5->SetHeight(380.0f);
            body->AddChild(section(L"4×4 跨行跨列：图表/列表/表格/树/按钮混排", g5));

            auto g6 = std::make_shared<GridLayout>();
            g6->SetFillWidth(true);
            g6->SetColumnCount(1); g6->SetColumnStretch(0, 1.0f);
            g6->SetRowCount(2); g6->SetRowStretch(0, 1.0f); g6->SetRowStretch(1, 1.0f);
            g6->AddChild(wrapLabel(L"这段长文本放在 Grid 的 cell 里，必须按 cell 宽度换行；如果布局在 Arrange 阶段重新用无限宽测量，这里就会变成一行被裁剪，下面的按钮会压到文字上。", 560.0f), 0, 0);
            auto wrapRow = std::make_shared<RowBox>();
            wrapRow->SetJustify(Justify::End);
            wrapRow->AddChild(makeButton(L"确认"));
            wrapRow->AddChild(makeButton(L"取消"));
            g6->AddChild(wrapRow, 1, 0);
            g6->SetSpacing(8.0f, 8.0f);
            g6->SetHeight(230.0f);
            body->AddChild(section(L"Grid cell 约束换行 + 底部右对齐按钮", g6));

            addTab(L"Grid 轨道", L"显式 3×3/4×3/4×4、空轨道、cell 对齐、嵌套、跨格和 cell 宽度换行。", body);
        }

        // ------------------------------------------------------------------
        // 03 表单 / 设置 / 数据组合：Grid 表单 + SettingsList + Expander + SplitView + Tree + Chart
        // ------------------------------------------------------------------
        {
            auto body = std::make_shared<ColumnBox>();
            body->SetSpacing(12.0f);

            auto form = std::make_shared<GridLayout>();
            form->SetFillWidth(true);
            form->SetColumnCount(2); form->SetRowCount(5);
            form->SetColumnStretch(1, 1.0f);
            form->SetSpacing(8.0f, 8.0f);
            form->AddChild(tag(L"名称", 80.0f, 30.0f, tint(ThemeRole::Control)), 0, 0);
            form->AddChild(makeInput(L"设备名称", 260.0f), 0, 1);
            form->AddChild(tag(L"类型", 80.0f, 30.0f, tint(ThemeRole::Control)), 1, 0);
            auto type = std::make_shared<ComboBox>(); type->AddItem(L"摄像头"); type->AddItem(L"网关"); type->AddItem(L"传感器");
            form->AddChild(type, 1, 1);
            form->AddChild(tag(L"阈值", 80.0f, 30.0f, tint(ThemeRole::Control)), 2, 0);
            auto slider = std::make_shared<Slider>(); slider->SetRange(0.0f, 100.0f); slider->SetValue(64.0f);
            form->AddChild(slider, 2, 1);
            form->AddChild(tag(L"启用", 80.0f, 30.0f, tint(ThemeRole::Control)), 3, 0);
            auto on = std::make_shared<ToggleSwitch>(); on->SetOn(true);
            form->AddChild(on, 3, 1);
            auto actions = std::make_shared<RowBox>();
            actions->SetJustify(Justify::End);
            actions->AddChild(makeButton(L"保存"));
            actions->AddChild(makeButton(L"取消"));
            form->AddChild(actions, 4, 0, 1, 2);
            form->SetHeight(260.0f);
            body->AddChild(section(L"Grid 两列表单：标签列 + 输入列 + 底部右对齐按钮", form));

            auto settings = std::make_shared<SettingsList>();
            settings->SetFillWidth(true);
            settings->AddRow(Icon::Settings, L"常规设置", L"启动、刷新间隔、默认页面", []() {});
            settings->AddRow(Icon::View, L"外观", L"主题、背景层、字体", []() {});
            settings->AddRow(Icon::Copy, L"数据与缓存", L"池化上限、缓存策略", []() {});
            settings->AddRow(Icon::Warning, L"高级", L"实验性选项与调试通道", []() {});
            body->AddChild(section(L"SettingsList：真实设置列表行，放在布局里", settings));

            auto expCol = std::make_shared<ColumnBox>();
            expCol->SetSpacing(8.0f);
            auto filter = std::make_shared<RowBox>();
            filter->SetSpacing(8.0f);
            filter->AddChild(makeInput(L"筛选", 220.0f));
            filter->AddChild(makeButton(L"应用"));
            expCol->AddChild(filter);
            auto list = makeList(130.0f);
            list->AddItem(L"摄像头 A-01 · 在线");
            list->AddItem(L"网关 C-12 · 在线");
            list->AddItem(L"高温告警 · 活动");
            list->AddItem(L"用户 张工 · 在线");
            expCol->AddChild(list);
            auto exp = std::make_shared<Expander>(L"筛选与列表", L"Expander 内再嵌 Row + ListView");
            exp->SetContent(expCol);
            exp->SetExpanded(true);
            body->AddChild(section(L"Expander 内嵌 Row + ListView：折叠时父布局应收拢", exp));

            auto split = std::make_shared<SplitView>();
            split->SetFillWidth(true);
            split->SetHeight(280.0f);
            split->SetFirst(makeList(180.0f));
            split->SetSecond(makeTable(180.0f));
            split->SetSplitRatio(0.36f);
            body->AddChild(section(L"SplitView：左列表 / 右表格，拖动分隔条 + 折叠", split));

            auto treeRow = std::make_shared<RowBox>();
            treeRow->SetSpacing(8.0f);
            treeRow->SetFillWidth(true);
            auto treeTools = std::make_shared<ColumnBox>();
            treeTools->SetWidth(180.0f);
            treeTools->SetSpacing(6.0f);
            treeTools->AddChild(makeButton(L"展开全部"));
            treeTools->AddChild(makeButton(L"折叠全部"));
            treeTools->AddChild(makeInput(L"搜索节点", 160.0f));
            treeRow->AddChild(treeTools);
            treeRow->AddChild(makeTree(220.0f));
            body->AddChild(section(L"树 + 工具列：Row 内固定宽工具列 + 拉伸树", treeRow));

            auto charts = std::make_shared<RowBox>();
            charts->SetSpacing(10.0f);
            charts->AddChild(makeBar(300.0f, 180.0f));
            auto pie = std::make_shared<PieChart>();
            pie->SetWidth(180.0f); pie->SetHeight(180.0f);
            pie->AddSlice(L"A", 3.0); pie->AddSlice(L"B", 5.0); pie->AddSlice(L"C", 2.0);
            charts->AddChild(pie);
            charts->AddChild(tag(L"真实图表\n参与布局", 110.0f, 80.0f, tint(ThemeRole::Warning)));
            body->AddChild(section(L"图表 + 文本块混合：Row 内不同宽度元素", charts));

            addTab(L"表单与数据", L"表单 Grid、SettingsList、Expander + ListView、SplitView、Tree + 工具栏、图表混排。", body);
        }

        // ------------------------------------------------------------------
        // 04 应用壳组合：工具栏 + 侧栏/内容 + 嵌套 TabView + 表格 + 图表
        // ------------------------------------------------------------------
        {
            auto body = std::make_shared<ColumnBox>();
            body->SetSpacing(12.0f);

            auto toolbar = std::make_shared<RowBox>();
            toolbar->SetFillWidth(true);
            toolbar->SetSpacing(8.0f);
            toolbar->SetJustify(Justify::End);
            toolbar->SetCrossAlign(LayoutAlignment::Center);
            toolbar->AddChild(makeInput(L"全局搜索", 220.0f));
            toolbar->AddChild(makeButton(L"刷新"));
            toolbar->AddChild(makeButton(L"设置"));
            body->AddChild(section(L"应用工具栏：输入 + 两个按钮整体贴右", toolbar));

            auto shell = std::make_shared<GridLayout>();
            shell->SetFillWidth(true);
            shell->SetColumnCount(3); shell->SetRowCount(3);
            shell->SetColumnStretch(1, 1.0f);
            shell->SetRowStretch(1, 1.0f);
            shell->SetColumnStretch(2, 1.0f);
            auto nav = makeList(260.0f);
            nav->AddItem(L"总览"); nav->AddItem(L"设备"); nav->AddItem(L"告警"); nav->AddItem(L"用户"); nav->AddItem(L"设置");
            shell->AddChild(nav, 0, 0, 3, 1);
            shell->AddChild(makeTable(150.0f), 1, 1);
            shell->AddChild(makeTree(150.0f), 1, 2);
            shell->AddChild(makeBar(320.0f, 90.0f), 2, 1, 1, 2);
            shell->AddChild(tag(L"顶部标题区", 300.0f, 30.0f, tint(ThemeRole::Accent)), 0, 1, 1, 2);
            shell->SetSpacing(8.0f, 8.0f);
            shell->SetHeight(380.0f);
            body->AddChild(section(L"应用壳 Grid：左侧导航跨 3 行 + 右侧表格/树/图表", shell));

            auto innerTabs = std::make_shared<TabView>();
            innerTabs->SetFillWidth(true);
            innerTabs->SetHeight(280.0f);
            for (int i = 0; i < 3; ++i) {
                auto p = std::make_shared<Page>();
                p->SetContentAlignment(LayoutAlignment::Center, LayoutAlignment::Center);
                auto c = std::make_shared<ColumnBox>();
                c->SetSpacing(8.0f);
                c->SetCrossAlign(LayoutAlignment::Center);
                c->AddChild(tag(L"内层 Tab " + std::to_wstring(i + 1), 220.0f, 36.0f, tint(ThemeRole::Success)));
                c->AddChild(makeInput(L"输入点东西", 220.0f));
                c->AddChild(makeButton(L"执行"));
                p->SetContent(c);
                innerTabs->AddTab(L"内页" + std::to_wstring(i + 1), p);
            }
            body->AddChild(section(L"页面里再嵌 TabView：每个内页内容居中", innerTabs));

            auto cardRow = std::make_shared<RowBox>();
            cardRow->SetSpacing(10.0f);
            cardRow->SetFillWidth(true);
            auto leftCard = std::make_shared<Card>();
            leftCard->SetWidth(260.0f);
            leftCard->SetHeight(180.0f);
            leftCard->SetContent(makeList(120.0f));
            auto rightCard = std::make_shared<Card>();
            rightCard->SetWidth(260.0f);
            rightCard->SetHeight(180.0f);
            rightCard->SetContent(makeTree(120.0f));
            auto centerBtn = makeButton(L"中间按钮", 100.0f);
            cardRow->AddChild(leftCard);
            cardRow->AddChild(centerBtn);
            cardRow->AddChild(rightCard);
            body->AddChild(section(L"两张固定宽卡片 + 中间按钮：Row 自然宽度/间距", cardRow));

            auto progress = std::make_shared<RowBox>();
            progress->SetSpacing(12.0f);
            progress->SetFillWidth(true);
            progress->SetCrossAlign(LayoutAlignment::Center);
            auto pr = std::make_shared<ProgressRing>(44.0f); pr->SetIndeterminate(true);
            auto pbar = std::make_shared<ProgressBar>(); pbar->SetWidth(260.0f); pbar->SetHeight(18.0f); pbar->SetValue(0.48f);
            progress->AddChild(pr);
            progress->AddChild(pbar);
            progress->AddChild(tag(L"同步中", 90.0f, 32.0f, tint(ThemeRole::Warning)));
            body->AddChild(section(L"进度组合：Ring + Bar + 文本，交叉轴居中", progress));

            auto longCol = std::make_shared<ColumnBox>();
            longCol->SetSpacing(6.0f);
            for (int i = 0; i < 18; ++i) longCol->AddChild(tag(L"压力行 " + std::to_wstring(i + 1), 520.0f, 26.0f, tint(i % 2 ? ThemeRole::Control : ThemeRole::Accent)));
            auto sc = std::make_shared<ScrollViewer>();
            sc->SetFillWidth(true);
            sc->SetHeight(160.0f);
            sc->SetContent(longCol);
            body->AddChild(section(L"ScrollViewer + 18 行：父布局高度受限，内容滚动", sc));

            addTab(L"应用壳", L"工具栏、侧栏/表格/树/图表应用壳、内层 TabView、固定宽卡片、进度组合、滚动。", body);
        }

        // ------------------------------------------------------------------
        // 子页 5：复杂边界组合
        // ------------------------------------------------------------------
        {
            auto body = std::make_shared<ColumnBox>();
            body->SetSpacing(12.0f);

            auto chaos = std::make_shared<GridLayout>();
            chaos->SetFillWidth(true);
            chaos->SetColumnCount(5); chaos->SetRowCount(5);
            for (int c = 0; c < 5; ++c) chaos->SetColumnStretch(c, 1.0f);
            for (int r = 0; r < 5; ++r) chaos->SetRowStretch(r, 1.0f);
            chaos->AddChild(makeInput(L"0,0", 120.0f), 0, 0);
            chaos->AddChild(makeButton(L"0,1"), 0, 1);
            chaos->AddChild(tag(L"0,2", 80.0f, 30.0f, tint(ThemeRole::Accent)), 0, 2);
            auto toggle = std::make_shared<ToggleSwitch>(); toggle->SetOn(true);
            chaos->AddChild(toggle, 0, 3);
            chaos->AddChild(makeInput(L"0,4", 110.0f), 0, 4);
            chaos->AddChild(makeList(60.0f), 1, 0, 1, 2);
            chaos->AddChild(makeButton(L"跨两列"), 1, 2, 1, 2);
            chaos->AddChild(tag(L"跨两行", 80.0f, 80.0f, tint(ThemeRole::Danger)), 1, 4, 2, 1);
            chaos->AddChild(makeTable(60.0f), 2, 0, 1, 2);
            auto slider = std::make_shared<Slider>(); slider->SetRange(0, 100); slider->SetValue(30);
            chaos->AddChild(slider, 2, 2, 1, 2);
            chaos->AddChild(makeTree(60.0f), 3, 0, 1, 3);
            chaos->AddChild(makeButton(L"3,3"), 3, 3);
            chaos->AddChild(makeInput(L"3,4", 110.0f), 3, 4);
            chaos->AddChild(tag(L"4,0", 60.0f, 26.0f, tint(ThemeRole::Warning)), 4, 0);
            chaos->AddChild(makeButton(L"4,1"), 4, 1);
            chaos->AddChild(makeButton(L"4,2"), 4, 2);
            chaos->AddChild(makeInput(L"4,3", 100.0f), 4, 3);
            chaos->AddChild(makeButton(L"4,4"), 4, 4);
            chaos->SetCellAlignment(1, 2, GridLayout::Alignment::Center, GridLayout::Alignment::Center);
            chaos->SetCellAlignment(4, 4, GridLayout::Alignment::End, GridLayout::Alignment::End);
            chaos->SetSpacing(6.0f, 6.0f);
            chaos->SetHeight(480.0f);
            body->AddChild(section(L"5×5 密集网格：真实控件 + 跨行跨列 + 空轨道", chaos));

            auto nested = std::make_shared<ColumnBox>();
            nested->SetSpacing(8.0f);
            auto r1 = std::make_shared<RowBox>(); r1->SetSpacing(8.0f); r1->SetJustify(Justify::SpaceBetween);
            r1->AddChild(makeInput(L"嵌套左", 160.0f)); r1->AddChild(makeButton(L"中")); r1->AddChild(makeInput(L"嵌套右", 160.0f));
            auto r2 = std::make_shared<RowBox>(); r2->SetSpacing(8.0f); r2->SetJustify(Justify::SpaceAround); r2->SetCrossAlign(LayoutAlignment::Center);
            r2->AddChild(tag(L"藏", 60.0f, 30.0f, tint(ThemeRole::Accent)));
            r2->AddChild(tag(L"得", 60.0f, 30.0f, tint(ThemeRole::Success)));
            r2->AddChild(tag(L"很", 60.0f, 30.0f, tint(ThemeRole::Danger)));
            r2->AddChild(tag(L"深", 60.0f, 30.0f, tint(ThemeRole::Warning)));
            auto g = std::make_shared<GridLayout>();
            g->SetFillWidth(true); g->SetColumnCount(2); g->SetColumnStretch(0, 1.0f); g->SetColumnStretch(1, 2.0f);
            g->SetSpacing(8.0f, 8.0f);
            g->AddChild(makeList(90.0f), 0, 0); g->AddChild(makeTable(90.0f), 0, 1);
            auto r3 = std::make_shared<RowBox>(); r3->SetSpacing(8.0f);
            r3->AddChild(makeInput(L"最深一层", 180.0f)); r3->AddChild(makeButton(L"执行"));
            nested->AddChild(r1); nested->AddChild(r2); nested->AddChild(g); nested->AddChild(r3);
            body->AddChild(section(L"Row / Column / Grid 三层嵌套：SpaceBetween / SpaceAround / 2 列比例", nested));

            auto weird = std::make_shared<GridLayout>();
            weird->SetFillWidth(true); weird->SetColumnCount(3); weird->SetRowCount(2);
            weird->SetColumnStretch(0, 1.0f); weird->SetColumnStretch(2, 1.0f);
            auto exp = std::make_shared<Expander>(L"乱放里的 Expander", L"内容再嵌 Slider + Toggle");
            auto expBody = std::make_shared<RowBox>(); expBody->SetSpacing(8.0f); expBody->SetCrossAlign(LayoutAlignment::Center);
            auto sl = std::make_shared<Slider>(); sl->SetWidth(160.0f); sl->SetRange(0, 100); sl->SetValue(72);
            auto tg = std::make_shared<ToggleSwitch>(); tg->SetOn(true);
            expBody->AddChild(sl); expBody->AddChild(tg); expBody->AddChild(makeButton(L"应用"));
            exp->SetContent(expBody); exp->SetExpanded(true);
            weird->AddChild(exp, 0, 0, 1, 2);
            weird->AddChild(makeInput(L"右上", 120.0f), 0, 2);
            weird->AddChild(makeList(80.0f), 1, 0);
            auto split = std::make_shared<SplitView>();
            split->SetFirst(makeList(80.0f)); split->SetSecond(makeTable(80.0f));
            split->SetSplitRatio(0.4f);
            weird->AddChild(split, 1, 1, 1, 2);
            weird->SetSpacing(8.0f, 8.0f);
            weird->SetHeight(260.0f);
            body->AddChild(section(L"跨格 Expander + SplitView：空轨道与嵌套数据控件", weird));

            auto pageRow = std::make_shared<RowBox>();
            pageRow->SetFillWidth(true); pageRow->SetJustify(Justify::Center); pageRow->SetCrossAlign(LayoutAlignment::Center);
            auto p = std::make_shared<Page>();
            p->SetWidth(360.0f); p->SetHeight(180.0f);
            p->SetContentAlignment(LayoutAlignment::Center, LayoutAlignment::Center);
            auto pc = std::make_shared<Card>();
            pc->SetWidth(280.0f); pc->SetHeight(120.0f);
            auto pcc = std::make_shared<ColumnBox>(); pcc->SetSpacing(6.0f); pcc->SetCrossAlign(LayoutAlignment::Center);
            pcc->AddChild(tag(L"居中内容页", 220.0f, 34.0f, tint(ThemeRole::Accent)));
            pcc->AddChild(makeButton(L"按钮"));
            pc->SetContent(pcc); p->SetContent(pc);
            pageRow->AddChild(p);
            body->AddChild(section(L"固定尺寸 Page：内容对齐 + 外层 Row 居中", pageRow));

            auto sc = std::make_shared<ScrollViewer>();
            sc->SetFillWidth(true); sc->SetHeight(180.0f);
            auto tall = std::make_shared<ColumnBox>(); tall->SetSpacing(4.0f);
            for (int i = 0; i < 22; ++i) {
                auto r = std::make_shared<RowBox>(); r->SetSpacing(6.0f); r->SetJustify(i % 2 ? Justify::End : Justify::Start);
                r->AddChild(tag(L"行 " + std::to_wstring(i + 1), 90.0f, 24.0f, tint(i % 3 ? ThemeRole::Control : ThemeRole::Accent)));
                r->AddChild(makeButton(L"操作", 70.0f));
                tall->AddChild(r);
            }
            sc->SetContent(tall);
            body->AddChild(section(L"ScrollViewer + 22 行：行内 Start / End 交替与滚动对齐", sc));

            auto finalRow = std::make_shared<RowBox>();
            finalRow->SetFillWidth(true); finalRow->SetSpacing(8.0f); finalRow->SetCrossAlign(LayoutAlignment::Center);
            finalRow->AddChild(makeInput(L"最后一行", 220.0f));
            finalRow->AddChild(makeButton(L"取消"));
            finalRow->AddChild(makeButton(L"保存"));
            finalRow->SetJustify(Justify::End);
            body->AddChild(section(L"操作栏收尾：输入 + 取消 + 保存，整体右对齐", finalRow));

            addTab(L"复杂组合", L"密集跨格、三层嵌套、Expander + SplitView、居中 Page、滚动对齐与操作栏收尾。", body);
        }

        auto labPage = demoPages[24];
        auto labRoot = std::make_shared<ColumnBox>();
        labRoot->SetSpacing(8.0f);
        labRoot->SetMargin(Thickness(12, 12, 12, 12));
        labRoot->SetFillHeight(true);
        AddDemoPageHeader(labRoot, 24);
        AddSection(labRoot, L"实验分组");
        auto labTitle = std::make_shared<Label>(
            L"每个页签是一类独立布局实验；页签内卡片是具体验证项，内容全部由真实控件组成。");
        labTitle->SetFontSize(12.0f);
        labTitle->SetTextOverflow(Label::TextOverflow::Wrap);
        labTitle->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
        labRoot->AddChild(labTitle);
        labRoot->AddChild(labStatus);
        labRoot->AddChild(tabs);
        labPage->SetLayout(labRoot);
    };

    // ---------- 弹窗行为完整测试页 ----------
    demoPageBuilders[25] = [&]() {
    auto pagePopup = demoPages[25];
    {
        auto col = std::make_shared<ColumnBox>();
        col->SetSpacing(8.0f);
        col->SetMargin(Thickness(14, 14, 14, 14));
        AddDemoPageHeader(col, 25);

        AddSection(col, L"弹窗参数：位置 / 边界 / 关闭策略");
        auto intro = std::make_shared<Label>(
            L"先选参数并打开弹窗，再拖动主窗口测试跟随、拖动弹窗测试边界。"
            L"关闭按钮、Esc、Alt+F4、标题栏关闭和强制关闭都会记录到下方事件日志。");
        intro->SetTextOverflow(Label::TextOverflow::Wrap);
        col->AddChild(intro);

        auto placement = std::make_shared<ComboBox>();
        placement->SetItems({ L"系统默认位置", L"居中于 owner", L"居中于屏幕" });
        placement->SetSelectedIndex(1);

        auto bounds = std::make_shared<ComboBox>();
        bounds->SetItems({ L"无限制（可拖出边界）", L"限制在 owner 客户区", L"限制在当前显示器工作区" });
        bounds->SetSelectedIndex(0);

        auto addChoiceRow = [&col](const wchar_t* text, const std::shared_ptr<UIElement>& control) {
            auto row = std::make_shared<RowBox>();
            row->SetSpacing(10.0f);
            row->SetFillWidth(true);
            auto label = std::make_shared<Label>(text);
            label->SetWidth(190.0f);
            label->SetTextOverflow(Label::TextOverflow::Wrap);
            control->SetFillWidth(true);
            row->AddChild(label);
            row->AddChild(control);
            col->AddChild(row);
        };
        addChoiceRow(L"弹窗初始位置（Placement）", placement);
        addChoiceRow(L"移动边界（MoveBounds）", bounds);

        auto movable = std::make_shared<ToggleSwitch>(true);
        auto follow = std::make_shared<ToggleSwitch>(true);
        auto escape = std::make_shared<ToggleSwitch>(true);
        auto closable = std::make_shared<ToggleSwitch>(true);
        auto guard = std::make_shared<ToggleSwitch>(false);

        auto addToggleRow = [&col](const wchar_t* text, const std::shared_ptr<ToggleSwitch>& toggle) {
            auto row = std::make_shared<RowBox>();
            row->SetSpacing(10.0f);
            row->SetFillWidth(true);
            auto label = std::make_shared<Label>(text);
            label->SetWidth(190.0f);
            row->AddChild(label);
            row->AddChild(toggle);
            col->AddChild(row);
        };
        addToggleRow(L"允许拖动（SetMovable）", movable);
        addToggleRow(L"owner 移动时跟随（SetFollowOwner）", follow);
        addToggleRow(L"Esc 关闭（SetCloseOnEscape）", escape);
        addToggleRow(L"允许关闭（SetCloseEnabled）", closable);
        addToggleRow(L"拦截普通关闭（CloseRequested）", guard);

        auto hint = std::make_shared<Label>(
            L"提示：限制在 owner 客户区时最大化按钮会置灰；拦截开启后标题栏关闭、Esc 和 Alt+F4 都会留在弹窗内，"
            L"需用“强制关闭”或先关闭拦截。居中于屏幕在“限制在 owner 客户区”下仍会被边界拉回 owner。");
        hint->SetTextOverflow(Label::TextOverflow::Wrap);
        col->AddChild(hint);

        AddSection(col, L"运行日志");
        auto logText = std::make_shared<std::wstring>(L"事件日志：尚未打开弹窗。");
        auto log = std::make_shared<TextEdit>();
        log->SetFillWidth(true);
        log->SetHeight(140.0f);
        log->SetReadOnly(true);
        log->SetShowLineNumbers(false);
        log->SetWrapMode(TextEdit::WrapMode::WidgetWidth);
        log->SetPlainText(*logText);
        col->AddChild(log);

        auto appendLog = [logText, log](const std::wstring& line) {
            *logText += L"\n" + line;
            log->SetPlainText(*logText);
            int rows = 1;
            size_t lastLine = 0;
            for (size_t i = 0; i < logText->size(); ++i) {
                if ((*logText)[i] == L'\n') { ++rows; lastLine = i + 1; }
            }
            log->SetCursorLineColumn(max(0, rows - 1),
                (int)(logText->size() - lastLine));
            log->EnsureCursorVisible();
        };

        auto popupKeep = std::make_shared<std::vector<std::shared_ptr<Window>>>();
        std::weak_ptr<std::vector<std::shared_ptr<Window>>> popupKeepWeak = popupKeep;
        auto retain = [popupKeepWeak](const std::shared_ptr<Window>& window) {
            auto keep = popupKeepWeak.lock();
            if (!keep) return;
            for (auto it = keep->begin(); it != keep->end();) {
                if (!(*it)->IsValid()) it = keep->erase(it);
                else ++it;
            }
            keep->push_back(window);
        };

        AddSection(col, L"打开与关闭验证");
        auto open = std::make_shared<Button>(L"打开测试弹窗");
        open->SetFillWidth(true);
        col->AddChild(open);

        AddSection(col, L"应用内小浮层");
        // 应用内小浮层：沿用社区 Flyout 的触发、定位、Pin 和生命周期，
        // 只在现有弹窗行为页保留一个真实“连接设置”场景。
        auto flyoutAnchor = std::make_shared<Button>(L"连接设置…");
        auto flyout = std::make_shared<Flyout>();
        auto flyoutBody = std::make_shared<ColumnBox>();
        flyoutBody->SetSpacing(8.0f);
        flyoutBody->AddChild(std::make_shared<Label>(L"连接设置"));
        auto flyoutAddress = std::make_shared<TextBox>();
        flyoutAddress->SetText(L"localhost");
        flyoutAddress->SetPlaceholder(L"主机地址");
        flyoutAddress->SetFillWidth(true);
        flyoutBody->AddChild(flyoutAddress);
        auto flyoutApply = std::make_shared<Button>(L"应用");
        flyoutApply->Clicked.connect([flyoutAddress, appendLog]() {
            appendLog(L"连接地址：" + flyoutAddress->GetText());
        });
        flyoutBody->AddChild(flyoutApply);
        flyout->SetContent(flyoutBody);
        flyout->SetTrigger(FlyoutTrigger::Click);
        flyout->SetPlacement(FlyoutPlacement::Bottom);
        flyout->SetAlignment(FlyoutAlignment::Start);
        flyout->SetPinnable(true);
        flyout->SetDraggable(true);
        flyoutAnchor->SetFlyout(flyout);
        col->AddChild(flyoutAnchor);

        open->Connect(open->Clicked, [w = &win, placement, bounds, movable, follow, escape, closable, guard,
                                      popupKeep, retain, appendLog, appIcon]() {
            auto popup = Application::Instance().CreateWindow(480, 380, L"弹窗行为测试", w);
            if (!popup) {
                appendLog(L"CreateWindow 失败");
                return;
            }
            retain(popup);
            popup->SetMinSize(380, 300);

            int placementIndex = placement->GetSelectedIndex();
            int boundsIndex = bounds->GetSelectedIndex();
            if (placementIndex < 0) placementIndex = 0;
            if (boundsIndex < 0) boundsIndex = 0;
            popup->SetPlacement((Window::Placement)placementIndex);
            popup->SetMoveBounds((Window::MoveBounds)boundsIndex);
            popup->SetMovable(movable->IsOn());
            popup->SetFollowOwner(follow->IsOn());
            popup->SetCloseOnEscape(escape->IsOn());
            popup->SetCloseEnabled(closable->IsOn());

            auto tb = std::make_shared<DefaultTitleBar>();
            tb->SetTitle(L"弹窗行为测试");
            tb->SetHeight(34.0f);
            if (appIcon) tb->SetIcon(appIcon);
            popup->SetCustomTitleBar(tb);

            auto root = popup->GetRootColumnBox();
            root->SetSpacing(10.0f);
            root->SetMargin(Thickness(16, 16, 16, 16));

            auto summary = std::make_shared<Label>(
                L"Placement=" + placement->GetSelectedText() + L"  /  MoveBounds=" + bounds->GetSelectedText());
            summary->SetTextOverflow(Label::TextOverflow::Wrap);
            root->AddChild(summary);

            auto body = std::make_shared<Label>(
                L"拖动主窗口验证 FollowOwner；拖动本窗口到边界验证 MoveBounds；"
                L"在输入框里打字可验证焦点和子窗口跟随。");
            body->SetTextOverflow(Label::TextOverflow::Wrap);
            root->AddChild(body);

            auto edit = std::make_shared<TextBox>();
            edit->SetPlaceholder(L"输入内容，测试弹窗内输入与跟随");
            edit->SetFillWidth(true);
            root->AddChild(edit);

            auto feedback = std::make_shared<Label>(L"标题栏关闭 = Caption；Esc = Escape；Alt+F4/系统菜单 = System。");
            feedback->SetTextOverflow(Label::TextOverflow::Wrap);
            root->AddChild(feedback);

            auto actions = std::make_shared<GridLayout>();
            actions->SetSpacing(8.0f, 8.0f);
            auto closeBtn = std::make_shared<Button>(L"关闭（RequestClose）");
            auto forceBtn = std::make_shared<Button>(L"强制关闭");
            auto centerOwnerBtn = std::make_shared<Button>(L"居中 owner");
            auto centerScreenBtn = std::make_shared<Button>(L"居中屏幕");
            auto followBtn = std::make_shared<Button>(L"切换 FollowOwner");
            auto boundsBtn = std::make_shared<Button>(L"切换 MoveBounds");
            auto closeStateBtn = std::make_shared<Button>(L"切换关闭可用");
            auto childBtn = std::make_shared<Button>(L"添加跟随子窗");
            for (auto& button : { closeBtn, forceBtn, centerOwnerBtn, centerScreenBtn,
                                  followBtn, boundsBtn, closeStateBtn, childBtn })
                button->SetFillWidth(true);
            actions->AddChild(closeBtn, 0, 0);
            actions->AddChild(forceBtn, 0, 1);
            actions->AddChild(centerOwnerBtn, 1, 0);
            actions->AddChild(centerScreenBtn, 1, 1);
            actions->AddChild(followBtn, 2, 0);
            actions->AddChild(boundsBtn, 2, 1);
            actions->AddChild(closeStateBtn, 3, 0);
            actions->AddChild(childBtn, 3, 1);
            root->AddChild(actions);

            Window* host = popup.get();
            closeBtn->Connect(closeBtn->Clicked, [host, feedback]() {
                feedback->SetText(L"已调用 RequestClose(Programmatic)");
                host->RequestClose(Window::CloseReason::Programmatic);
            });
            forceBtn->Connect(forceBtn->Clicked, [host, feedback]() {
                feedback->SetText(L"已调用 ForceClose()；会跳过关闭拦截");
                host->ForceClose();
            });
            centerOwnerBtn->Connect(centerOwnerBtn->Clicked, [host, feedback]() {
                host->CenterOnOwner();
                feedback->SetText(L"已调用 CenterOnOwner()");
            });
            centerScreenBtn->Connect(centerScreenBtn->Clicked, [host, feedback]() {
                host->CenterOnScreen();
                feedback->SetText(L"已调用 CenterOnScreen()");
            });
            followBtn->Connect(followBtn->Clicked, [host, feedback]() {
                host->SetFollowOwner(!host->GetFollowOwner());
                feedback->SetText(host->GetFollowOwner() ? L"FollowOwner = 开" : L"FollowOwner = 关");
            });
            boundsBtn->Connect(boundsBtn->Clicked, [host, feedback]() {
                int next = ((int)host->GetMoveBounds() + 1) % 3;
                host->SetMoveBounds((Window::MoveBounds)next);
                static const wchar_t* names[] = { L"Unrestricted", L"OwnerClient", L"MonitorWorkArea" };
                feedback->SetText(std::wstring(L"MoveBounds = ") + names[next]);
            });
            closeStateBtn->Connect(closeStateBtn->Clicked, [host, feedback]() {
                host->SetCloseEnabled(!host->IsCloseEnabled());
                feedback->SetText(host->IsCloseEnabled() ? L"关闭可用 = 是" : L"关闭可用 = 否（标题栏按钮会置灰）");
            });
            childBtn->Connect(childBtn->Clicked, [host, retain, appendLog, appIcon]() {
                auto child = Application::Instance().CreateWindow(300, 200, L"跟随子窗", host);
                if (!child) {
                    appendLog(L"创建跟随子窗失败");
                    return;
                }
                retain(child);
                child->SetMinSize(240, 160);
                child->SetFollowOwner(true);
                child->SetMoveBounds(Window::MoveBounds::OwnerClient);
                child->SetPlacement(Window::Placement::CenterOwner);
                auto childTb = std::make_shared<DefaultTitleBar>();
                childTb->SetTitle(L"跟随子窗");
                childTb->SetHeight(34.0f);
                if (appIcon) childTb->SetIcon(appIcon);
                child->SetCustomTitleBar(childTb);
                auto childRoot = child->GetRootColumnBox();
                childRoot->SetSpacing(8.0f);
                childRoot->SetMargin(Thickness(14, 14, 14, 14));
                auto childText = std::make_shared<Label>(L"拖动父弹窗时我会跟随；我自己的移动被限制在父弹窗客户区。");
                childText->SetTextOverflow(Label::TextOverflow::Wrap);
                childRoot->AddChild(childText);
                child->Connect(child->Closed, [appendLog]() { appendLog(L"跟随子窗 Closed"); });
                child->Connect(child->CloseCancelled, [appendLog](Window::CloseReason reason) {
                    appendLog(L"跟随子窗 CloseCancelled: " + std::wstring(CloseReasonName(reason)));
                });
                appendLog(L"创建跟随子窗（FollowOwner + MoveBounds::OwnerClient）");
                child->Show();
            });

            popup->Connect(popup->Opening, [appendLog]() { appendLog(L"Opening"); });
            popup->Connect(popup->Opened, [appendLog]() { appendLog(L"Opened（首帧已提交）"); });
            popup->Connect(popup->CloseRequested, [guard, appendLog](Window::CloseReason reason, bool* cancel) {
                appendLog(L"CloseRequested: " + std::wstring(CloseReasonName(reason)));
                if (guard->IsOn()) {
                    if (cancel) *cancel = true;
                    appendLog(L"  -> 被 CloseRequested 拦截");
                }
            });
            popup->Connect(popup->CloseAccepted, [appendLog](Window::CloseReason reason) {
                appendLog(L"CloseAccepted: " + std::wstring(CloseReasonName(reason)));
            });
            popup->Connect(popup->CloseCancelled, [appendLog](Window::CloseReason reason) {
                appendLog(L"CloseCancelled: " + std::wstring(CloseReasonName(reason)));
            });
            popup->Connect(popup->Closed, [appendLog]() { appendLog(L"Closed（HWND 已销毁）"); });

            appendLog(L"创建弹窗：Placement=" + placement->GetSelectedText() +
                      L"，MoveBounds=" + bounds->GetSelectedText() +
                      L"，Movable=" + (movable->IsOn() ? L"开" : L"关") +
                      L"，FollowOwner=" + (follow->IsOn() ? L"开" : L"关") +
                      L"，CloseEnabled=" + (closable->IsOn() ? L"开" : L"关") +
                      L"，Guard=" + (guard->IsOn() ? L"开" : L"关"));
            popup->Show();
            appendLog(L"Show() 返回");
        });

        SetScrollablePage(pagePopup, col);
    }
    };


    demoPageBuilders[27] = [&]() {
    auto pageDateTime = demoPages[27];
    {
        auto col = std::make_shared<ColumnBox>();
        col->SetSpacing(12.0f);
        col->SetMargin(Thickness(16.0f));
        AddDemoPageHeader(col, 27);
        auto intro = std::make_shared<Label>(
            L"集中验证日期与时间选择：日期支持年/月/日精度和完整上下限；时间支持时/分/秒精度与时间范围。");
        intro->SetTextOverflow(Label::TextOverflow::Wrap);
        intro->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
        col->AddChild(intro);

        auto makeCard = [](const std::wstring& title, const std::wstring& hint,
                           const std::shared_ptr<UIElement>& control) {
            auto card = std::make_shared<Card>();
            card->SetPadding(16.0f);
            auto body = std::make_shared<ColumnBox>();
            body->SetSpacing(10.0f);
            auto heading = std::make_shared<Label>(title);
            heading->SetFontSize(17.0f);
            heading->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            body->AddChild(heading);
            auto note = std::make_shared<Label>(hint);
            note->SetTextOverflow(Label::TextOverflow::Wrap);
            note->SetFontSize(12.0f);
            note->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
            body->AddChild(note);
            body->AddChild(control);
            card->SetContent(body);
            return card;
        };

        AddSection(col, L"日期选择");
        auto dateGrid = std::make_shared<GridLayout>();
        dateGrid->SetFillWidth(true);
        dateGrid->SetColumnCount(3);
        dateGrid->SetRowCount(1);
        dateGrid->SetSpacing(12.0f, 12.0f);
        for (int c = 0; c < 3; ++c) dateGrid->SetColumnStretch(c, 1.0f);
        auto dateDay = std::make_shared<DatePicker>();
        dateDay->SetDateLimits(2024, 3, 15, 2026, 11, 20);
        dateDay->SetDate(2025, 6, 18, false);
        auto dateMonth = std::make_shared<DatePicker>();
        dateMonth->SetSelectionPrecision(DatePicker::SelectionPrecision::Month);
        dateMonth->SetDateLimits(2024, 1, 1, 2026, 12, 31);
        dateMonth->SetDate(2025, 8, 1, false);
        auto dateYear = std::make_shared<DatePicker>();
        dateYear->SetSelectionPrecision(DatePicker::SelectionPrecision::Year);
        dateYear->SetDateLimits(2020, 1, 1, 2035, 12, 31);
        dateYear->SetDate(2026, 1, 1, false);
        dateGrid->AddChild(makeCard(L"年 / 月 / 日",
            L"范围 2024-03-15 至 2026-11-20；越界日期留空，边界翻页禁用，年份标题可键入。", dateDay), 0, 0);
        dateGrid->AddChild(makeCard(L"只选到月",
            L"显示 YYYY年MM月，选中月份即提交。", dateMonth), 0, 1);
        dateGrid->AddChild(makeCard(L"只选到年",
            L"显示 YYYY年，年份预览中选择或键入后直接提交。", dateYear), 0, 2);
        col->AddChild(dateGrid);

        AddSection(col, L"时间选择");
        auto timeGrid = std::make_shared<GridLayout>();
        timeGrid->SetFillWidth(true);
        timeGrid->SetColumnCount(3);
        timeGrid->SetRowCount(1);
        timeGrid->SetSpacing(12.0f, 12.0f);
        for (int c = 0; c < 3; ++c) timeGrid->SetColumnStretch(c, 1.0f);
        auto timeSecond = std::make_shared<TimePicker>();
        timeSecond->SetTimeLimits(8, 30, 15, 18, 45, 30);
        timeSecond->SetTime(10, 20, 30, false);
        auto timeMinute = std::make_shared<TimePicker>();
        timeMinute->SetSelectionPrecision(TimePicker::SelectionPrecision::Minute);
        timeMinute->SetTimeLimits(9, 15, 0, 17, 40, 59);
        timeMinute->SetTime(11, 25, 0, false);
        auto timeHour = std::make_shared<TimePicker>();
        timeHour->SetSelectionPrecision(TimePicker::SelectionPrecision::Hour);
        timeHour->SetTimeLimits(7, 0, 0, 21, 59, 59);
        timeHour->SetTime(12, 0, 0, false);
        timeGrid->AddChild(makeCard(L"时 / 分 / 秒",
            L"范围 08:30:15 至 18:45:30；边界字段错误时拒绝应用。", timeSecond), 0, 0);
        timeGrid->AddChild(makeCard(L"只选到分",
            L"显示 HH:MM，仅展开时与分输入框。", timeMinute), 0, 1);
        timeGrid->AddChild(makeCard(L"只选到时",
            L"显示 HH时，仅展开小时输入框。", timeHour), 0, 2);
        col->AddChild(timeGrid);
        SetScrollablePage(pageDateTime, col);
    }
    };

    demoPageBuilders[28] = [&]() {
    auto pageExtended = demoPages[28];
    {
        auto outer = std::make_shared<ColumnBox>();
        outer->SetSpacing(12.0f);
        outer->SetMargin(Thickness(16.0f));
        AddDemoPageHeader(outer, 28);
        auto intro = std::make_shared<Label>(
            L"本页按用途集中验收此前只存在于代码中的指令式能力；每个卡片都可直接操作。");
        intro->SetTextOverflow(Label::TextOverflow::Wrap);
        intro->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
        outer->AddChild(intro);

        auto tabs = std::make_shared<TabView>();
        tabs->SetFillWidth(true);
        tabs->SetHeight(620.0f);

        auto makeCard = [](const std::wstring& title, const std::wstring& hint,
                           const std::shared_ptr<UIElement>& control) {
            auto card = std::make_shared<Card>();
            card->SetPadding(14.0f);
            auto body = std::make_shared<ColumnBox>();
            body->SetSpacing(8.0f);
            auto heading = std::make_shared<Label>(title);
            heading->SetFontSize(16.0f);
            heading->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            body->AddChild(heading);
            auto note = std::make_shared<Label>(hint);
            note->SetTextOverflow(Label::TextOverflow::Wrap);
            note->SetFontSize(12.0f);
            note->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
            body->AddChild(note);
            body->AddChild(control);
            card->SetContent(body);
            return card;
        };
        auto makeGrid = [](int columns) {
            auto grid = std::make_shared<GridLayout>();
            grid->SetFillWidth(true);
            grid->SetColumnCount(columns);
            grid->SetRowCount(1);
            grid->SetSpacing(10.0f, 10.0f);
            for (int c = 0; c < columns; ++c) grid->SetColumnStretch(c, 1.0f);
            return grid;
        };
        auto makeScrollPage = [](const std::shared_ptr<ColumnBox>& content) {
            auto scroll = std::make_shared<ScrollViewer>();
            scroll->SetFillWidth(true);
            scroll->SetFillHeight(true);
            scroll->SetContentMargin(Thickness(10.0f));
            scroll->SetContent(content);
            return scroll;
        };

        // ---------- 输入、反馈与系统能力 ----------
        auto feedbackCol = std::make_shared<ColumnBox>();
        feedbackCol->SetSpacing(10.0f);
        AddSection(feedbackCol, L"反馈与路径");
        auto feedbackGrid1 = makeGrid(2);
        {
            auto notification = std::make_shared<Notification>();
            auto info = std::make_shared<InfoBar>();
            auto strip = std::make_shared<ColumnBox>();
            strip->SetSpacing(6.0f);
            auto enqueue = std::make_shared<Button>(L"发送通知");
            enqueue->Clicked.connect([notification]() {
                notification->Enqueue(L"通知队列：设置已同步", InfoLevel::Success, 3000);
            });
            auto infoButton = std::make_shared<Button>(L"显示 InfoBar");
            infoButton->Clicked.connect([info]() {
                info->ShowMessage(L"InfoBar：这是可关闭的状态提示", InfoLevel::Warning);
            });
            auto closableButton = std::make_shared<Button>(L"切换关闭能力");
            auto closable = std::make_shared<bool>(true);
            closableButton->Clicked.connect([info, notification, closable, closableButton]() {
                *closable = !*closable;
                info->SetClosable(*closable);
                notification->SetClosable(*closable);
                closableButton->SetText(*closable ? L"关闭能力：开" : L"关闭能力：关");
            });
            strip->AddChild(notification);
            strip->AddChild(info);
            strip->AddChild(enqueue);
            strip->AddChild(infoButton);
            strip->AddChild(closableButton);
            feedbackGrid1->AddChild(makeCard(L"Notification / InfoBar",
                L"点击两个按钮：通知会按队列展示，InfoBar 可切换级别。", strip), 0, 0);
        }
        {
            auto status = std::make_shared<Label>(L"Breadcrumb：尚未导航");
            auto crumb = std::make_shared<Breadcrumb>();
            crumb->SetPathString(L"C:\\project\\ZufyUI\\docs");
            crumb->SetEditable(true);
            crumb->SetPathValidator([](const std::wstring& value) {
                std::error_code error;
                return !value.empty() && std::filesystem::exists(value, error) && !error;
            });
            crumb->PathChanged.connect([status](const std::wstring& path) {
                status->SetText(L"路径：" + path);
            });
            crumb->Navigate.connect([status](int index) {
                status->SetText(L"Breadcrumb 点击索引：" + std::to_wstring(index));
            });
            auto skeleton = std::make_shared<Skeleton>();
            skeleton->SetWidth(180.0f);
            skeleton->SetHeight(20.0f);
            auto stack = std::make_shared<ColumnBox>();
            stack->SetSpacing(8.0f);
            stack->AddChild(crumb); stack->AddChild(status); stack->AddChild(skeleton);
            feedbackGrid1->AddChild(makeCard(L"Breadcrumb / Skeleton",
                L"点击路径右侧空白进入地址编辑，回车提交；不存在路径显示错误态。骨架条持续呼吸。", stack), 0, 1);
        }
        feedbackCol->AddChild(feedbackGrid1);

        AddSection(feedbackCol, L"导航与流程");
        auto feedbackGrid2 = makeGrid(2);
        {
            auto navigation = std::make_shared<NavigationView>();
            navigation->SetHeight(170.0f);
            navigation->AddPage(L"概览", std::make_shared<Label>(L"NavigationView / 概览"));
            navigation->AddPage(L"设置", std::make_shared<Label>(L"NavigationView / 设置"));
            navigation->AddChildPage(0, L"子页面", std::make_shared<Label>(L"嵌套子页面"));
            feedbackGrid2->AddChild(makeCard(L"NavigationView / TreeView 按钮模式",
                L"左侧为无表头/无网格的树形按钮列表，点击页面切换；可展开子页面。", navigation), 0, 0);
        }
        feedbackCol->AddChild(feedbackGrid2);

        auto feedbackGrid3 = makeGrid(2);
        {
            auto state = std::make_shared<EmptyState>(L"没有匹配结果",
                L"EmptyState 支持标题、说明与一个操作按钮。", L"重试", []() {});
            feedbackGrid3->AddChild(makeCard(L"EmptyState",
                L"空状态排版应清晰，重试按钮可点击。", state), 0, 0);
        }
        {
            auto stepper = std::make_shared<Stepper>(std::vector<std::wstring>{
                L"账号", L"验证", L"完成" });
            auto status = std::make_shared<Label>(L"当前步骤：0");
            stepper->Changed.connect([status](int index) {
                status->SetText(L"当前步骤：" + std::to_wstring(index));
            });
            auto tipAnchor = std::make_shared<Button>(L"打开 TeachingTip");
            auto tip = TeachingTip(*tipAnchor, L"新手提示", L"TeachingTip 是有箭头的可交互浮层。");
            tipAnchor->Clicked.connect([tip]() { tip->ShowInteractive(); });
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(8.0f);
            body->AddChild(stepper); body->AddChild(status); body->AddChild(tipAnchor);
            feedbackGrid3->AddChild(makeCard(L"Stepper / TeachingTip",
                L"步骤按钮应高亮切换；TeachingTip 应贴近按钮显示并可关闭。", body), 0, 1);
        }
        feedbackCol->AddChild(feedbackGrid3);

        AddSection(feedbackCol, L"文件、提示与命中");
        auto feedbackGrid4 = makeGrid(2);
        {
            auto path = std::make_shared<PathPicker>(L"demo.path", PathPicker::Mode::OpenFile, L"选择文件");
            path->SetTitle(L"选择文件（右侧按钮打开 Shell 文件选择）");
            path->GetEditor()->SetText(L"C:\\project\\ZufyUI\\README.md");
            auto zone = std::make_shared<FileDropZone>(L"demo.drop", L"点击或拖入文件");
            auto dropStatus = std::make_shared<Label>(L"文件区：等待选择");
            zone->FilesChanged.connect([dropStatus](FileDropZone::Files files) {
                dropStatus->SetText(files.empty() ? L"文件区：已清空" :
                    L"文件区：" + files.front());
            });
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(8.0f);
            body->AddChild(zone); body->AddChild(dropStatus);
            auto wrap = std::make_shared<ColumnBox>();
            wrap->SetSpacing(8.0f);
            wrap->AddChild(path);
            auto hint = std::make_shared<Label>(
                L"PathPicker 右侧按钮调用真实 Shell 文件选择；下方按钮打开同款 PathPicker 卡片 Flyout，可置顶、失焦不收起并支持拖入文件。");
            hint->SetTextOverflow(Label::TextOverflow::Wrap);
            hint->SetFontSize(12.0f);
            hint->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
            wrap->AddChild(hint);
            auto showFlyout = std::make_shared<Button>(L"打开常驻拖放 Flyout");
            showFlyout->SetAutoSizeToText(false);
            showFlyout->SetFillWidth(true);
            showFlyout->Clicked.connect([path]() { path->ShowDropFlyout(); });
            wrap->AddChild(showFlyout);
            wrap->AddChild(body);
            feedbackGrid4->AddChild(wrap, 0, 0);
        }
        {
            auto richAnchor = std::make_shared<Button>(L"悬停查看 RichToolTip");
            RichToolTip rich;
            rich.title = L"富提示";
            rich.description = L"支持标题、说明、快捷键与图片。";
            rich.shortcut = L"Ctrl+K";
            rich.openDelay = 100; rich.closeDelay = 120; rich.fadeDuration = 100;
            richAnchor->SetRichToolTip(rich);
            auto hitStatus = std::make_shared<Label>(L"圆角命中：点击次数 0");
            auto hit = std::make_shared<Button>(L"圆角 HitShape");
            hit->SetHitShape(HitShape::Rounded(18.0f));
            int clicks = 0;
            hit->Clicked.connect([hitStatus, clicks]() mutable {
                ++clicks;
                hitStatus->SetText(L"圆角命中：点击次数 " + std::to_wstring(clicks));
            });
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(8.0f);
            body->AddChild(richAnchor); body->AddChild(hit); body->AddChild(hitStatus);
            feedbackGrid4->AddChild(makeCard(L"RichToolTip / HitShape",
                L"悬停按钮查看富提示；圆角控件四角应不命中、主体应计数。", body), 0, 1);
        }
        feedbackCol->AddChild(feedbackGrid4);

        AddSection(feedbackCol, L"系统能力");
        auto systemGrid = makeGrid(2);
        {
            auto tray = std::make_shared<SystemTray>();
            auto status = std::make_shared<Label>(L"SystemTray：0 个图标");
            auto add = std::make_shared<Button>(L"添加托盘图标");
            auto remove = std::make_shared<Button>(L"移除托盘图标");
            add->Clicked.connect([tray, status]() {
                tray->AddResource(0x5101, IDI_APPICON, L"ZufyUI 验收");
                status->SetText(L"SystemTray：" + std::to_wstring(tray->Count()) + L" 个图标");
            });
            remove->Clicked.connect([tray, status]() {
                tray->Remove(0x5101);
                status->SetText(L"SystemTray：" + std::to_wstring(tray->Count()) + L" 个图标");
            });
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(8.0f);
            body->AddChild(add); body->AddChild(remove); body->AddChild(status);
            systemGrid->AddChild(makeCard(L"SystemTray",
                L"添加后通知区域出现 ZufyUI 图标，移除后消失；应用退出时自动清理。", body), 0, 0);
        }
        {
            auto layers = std::make_shared<InputLayers>();
            InputLayers::Layer base;
            base.id = 1;
            base.policy = InputLayers::Policy::Shared;
            base.regions.push_back({ 1, Rect(0, 0, 280, 120), HitShape::Rounded(18.0f) });
            auto modal = std::make_shared<InputLayers::Layer>();
            modal->id = 2;
            modal->policy = InputLayers::Policy::Modal;
            modal->regions.push_back({ 2, Rect(70, 14, 140, 92), HitShape::Ellipse() });
            layers->Push(base); layers->Push(*modal);
            auto surface = std::make_shared<DrawSurface>();
            surface->SetWidth(280.0f);
            surface->SetHeight(120.0f);
            const uint64_t baseLayer = surface->AddRoundedRectangle(
                Rect(0, 0, 280, 120), 18.0f,
                StyleFill::Solid(Color::FromArgb(90, 90, 148, 214)));
            const uint64_t modalLayer = surface->AddEllipse(
                Rect(70, 14, 140, 92),
                StyleFill::Solid(Color::FromArgb(190, 28, 118, 218)));
            surface->SetLayerFill(baseLayer, VisualState::Hover,
                StyleFill::Solid(Color::FromArgb(130, 90, 148, 214)));
            surface->SetLayerFill(baseLayer, VisualState::Pressed,
                StyleFill::Solid(Color::FromArgb(160, 61, 121, 193)));
            surface->SetLayerFill(modalLayer, VisualState::Hover,
                StyleFill::Solid(Color::FromArgb(220, 37, 132, 232)));
            surface->SetLayerFill(modalLayer, VisualState::Pressed,
                StyleFill::Solid(Color::FromArgb(235, 17, 99, 194)));
            surface->SetLayerStroke(baseLayer,
                Color::FromArgb(175, 78, 127, 188), 1.0f);
            surface->SetInputLayers(layers);
            auto status = std::make_shared<Label>(L"InputLayers：等待路由");
            status->SetTextOverflow(Label::TextOverflow::Wrap);
            surface->InputRouted.connect([status, modalLayer](const InputLayers::Result& hit) {
                if (hit.target == (InputLayers::Key{ 2, 2 }))
                    status->SetText(L"InputLayers：顶层模态椭圆优先命中。");
                else if (hit.blocked && hit.target.id != modalLayer)
                    status->SetText(L"InputLayers：空白区被模态层拦截，未传给下层圆角基座。");
                else
                    status->SetText(hit.target
                        ? L"InputLayers：命中下层圆角基座" : L"InputLayers：未命中");
            });
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(8.0f);
            body->AddChild(surface); body->AddChild(status);
            systemGrid->AddChild(makeCard(L"InputLayers",
                L"点击蓝色椭圆应命中模态层；点击椭圆外也应显示模态层拦截，不能再选中下层圆角基座。", body), 0, 1);
        }
        feedbackCol->AddChild(systemGrid);

        AddSection(feedbackCol, L"复合日期与输入");
        auto compositeInputGrid = makeGrid(2);
        {
            auto dateTime = std::make_shared<DateTimePicker>();
            SYSTEMTIME value{};
            value.wYear = 2025; value.wMonth = 6; value.wDay = 18;
            value.wHour = 10; value.wMinute = 20; value.wSecond = 30;
            dateTime->SetValue(value);
            auto status = std::make_shared<Label>(L"DateTimePicker：日期与时间联动");
            dateTime->ValueChanged.connect([status](SYSTEMTIME v) {
                status->SetText(L"DateTime：" + std::to_wstring(v.wYear) + L"-" +
                    std::to_wstring(v.wMonth) + L"-" + std::to_wstring(v.wDay) + L" " +
                    std::to_wstring(v.wHour) + L":" + std::to_wstring(v.wMinute));
            });
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(8.0f);
            body->AddChild(dateTime); body->AddChild(status);
            compositeInputGrid->AddChild(makeCard(L"DateTimePicker",
                L"选择日期或时间后，状态行应同步组合值。", body), 0, 0);
        }
        {
            auto range = std::make_shared<DateRangePicker>();
            SYSTEMTIME start{}, end{};
            start.wYear = 2025; start.wMonth = 6; start.wDay = 10;
            end.wYear = 2025; end.wMonth = 6; end.wDay = 20;
            range->SetRange(start, end);
            auto status = std::make_shared<Label>(L"DateRangePicker：2025-06-10 → 2025-06-20");
            range->RangeChanged.connect([status](SYSTEMTIME a, SYSTEMTIME b) {
                status->SetText(L"日期范围：" + std::to_wstring(a.wYear) + L"-" +
                    std::to_wstring(a.wMonth) + L"-" + std::to_wstring(a.wDay) + L" → " +
                    std::to_wstring(b.wYear) + L"-" + std::to_wstring(b.wMonth) + L"-" +
                    std::to_wstring(b.wDay));
            });
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(8.0f);
            body->AddChild(range); body->AddChild(status);
            compositeInputGrid->AddChild(makeCard(L"DateRangePicker",
                L"起始日期不得晚于结束日期；非法组合应保留旧范围并显示提示。", body), 0, 1);
        }
        {
            auto palette = std::make_shared<ColorPalette>();
            palette->SetColors({
                Color::FromArgb(255, 21, 127, 131), Color::FromArgb(255, 57, 112, 200),
                Color::FromArgb(255, 118, 82, 181), Color::FromArgb(255, 208, 79, 70),
                Color::FromArgb(255, 231, 150, 39)
            }, { L"青", L"蓝", L"紫", L"红", L"橙" });
            auto status = std::make_shared<Label>(L"ColorPalette：选择色块");
            palette->ColorChanged.connect([status, palette](Color) {
                status->SetText(L"已选择色块索引：" + std::to_wstring(palette->Selected()));
            });
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(8.0f);
            body->AddChild(palette); body->AddChild(status);
            compositeInputGrid->AddChild(makeCard(L"ColorPalette",
                L"点击色块应显示勾选与索引；颜色来自调用方传入。", body), 1, 0);
        }
        {
            auto hotkey = std::make_shared<HotKeyBox>();
            hotkey->SetChord({ 'S', true, false, true });
            auto autoComplete = std::make_shared<AutoCompleteBox>();
            autoComplete->SetSuggestions({ L"Fluent", L"Gallery", L"Vendor", L"Acrylic" });
            auto status = std::make_shared<Label>(L"快捷键与自动完成");
            hotkey->ChordChanged.connect([status](KeyChord) {
                status->SetText(L"快捷键已更新");
            });
            autoComplete->Submitted.connect([status](std::wstring text) {
                status->SetText(L"自动完成提交：" + text);
            });
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(8.0f);
            body->AddChild(hotkey); body->AddChild(autoComplete); body->AddChild(status);
            compositeInputGrid->AddChild(makeCard(L"HotKeyBox / AutoCompleteBox",
                L"焦点进入快捷键后按键录入；自动完成输入关键字并从建议中选择。", body), 1, 1);
        }
        feedbackCol->AddChild(compositeInputGrid);
        tabs->AddTab(L"输入与反馈", makeScrollPage(feedbackCol));

        // ---------- 数据、文档与专业控件 ----------
        auto dataCol = std::make_shared<ColumnBox>();
        dataCol->SetSpacing(10.0f);
        auto dataGrid1 = makeGrid(2);
        {
            auto note = std::make_shared<Label>(
                L"通用属性编辑层延后实施，未来作为可选能力供 List/Table/Tree/Property "
                L"等数据视图复用；调用方继续通过各视图现有指令式 API 配置字段与提交。");
            note->SetTextOverflow(Label::TextOverflow::Wrap);
            dataGrid1->AddChild(makeCard(L"通用属性编辑（延后）",
                L"该项已登记为后续通用能力；本次不保留已删除的组合控件卡片。", note), 0, 0);
        }
        auto dataGrid2 = makeGrid(1);
        {
            auto note = std::make_shared<Label>(
                L"FileExplorer 已从官方库移除，计划参考 ZExplorer 作为独立扩展头提供；"
                L"当前先保留 TODO，不在官方库内固化私有文件浏览策略。");
            note->SetTextOverflow(Label::TextOverflow::Wrap);
            dataGrid2->AddChild(makeCard(L"FileExplorer（延后）",
                L"该组合控件归入 TODO，由用户后续亲自规划 ZExplorer 风格扩展。", note), 0, 0);
        }
        AddSection(dataCol, L"可用数据视图");
        auto dataGrid3 = makeGrid(2);
        {
            auto hex = std::make_shared<HexView>();
            hex->SetHeight(150.0f); hex->SetFillWidth(true);
            std::vector<unsigned char> bytes;
            for (int i = 0; i < 64; ++i) bytes.push_back((unsigned char)(i * 3));
            hex->SetBytes(bytes);
            dataGrid3->AddChild(makeCard(L"HexView",
                L"应显示偏移、十六进制列与 ASCII 列。", hex), 0, 0);
        }
        dataCol->AddChild(dataGrid3);

        auto dataGrid5 = makeGrid(1);
        {
            auto viewer = std::make_shared<ImageViewer>();
            viewer->SetHeight(170.0f); viewer->SetFillWidth(true);
            viewer->SetImage(Image::FromResource(IDI_APPICON, RT_GROUP_ICON));
            dataGrid5->AddChild(makeCard(L"ImageViewer",
                L"滚轮缩放、左键拖动平移；ResetView 可复位。", viewer), 0, 0);
        }
        dataCol->AddChild(dataGrid5);
        AddSection(dataCol, L"后续规划");
        dataCol->AddChild(dataGrid1);
        dataCol->AddChild(dataGrid2);
        tabs->AddTab(L"数据与专业", makeScrollPage(dataCol));

        // ---------- 工作区、命令与宿主 ----------
        auto workCol = std::make_shared<ColumnBox>();
        workCol->SetSpacing(10.0f);
        AddSection(workCol, L"工作区与命令宿主");
        {
            auto docking = std::make_shared<DockingManager>();
            docking->SetHeight(260.0f); docking->SetFillWidth(true);
            auto workspace = std::make_shared<Label>(L"工作区：中央内容");
            workspace->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            docking->SetWorkspace(workspace);
            auto left = std::make_shared<Label>(L"资源管理器");
            auto right = std::make_shared<Label>(L"属性");
            docking->AddPane(L"left", DockSide::Left, 0.25f, left);
            docking->AddPane(L"right", DockSide::Right, 0.25f, right);
            auto controls = std::make_shared<RowBox>();
            controls->SetSpacing(6.0f);
            for (auto [name, edge] : std::vector<std::pair<std::wstring, DockSide>>{
                     { L"左", DockSide::Left }, { L"右", DockSide::Right },
                     { L"上", DockSide::Top }, { L"下", DockSide::Bottom } }) {
                auto button = std::make_shared<Button>(name);
                button->Clicked.connect([docking, edge]() { docking->DockPane(L"left", edge); });
                controls->AddChild(button);
            }
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(8.0f);
            body->AddChild(docking); body->AddChild(controls);
            workCol->AddChild(makeCard(L"DockingManager",
                L"点击左/右/上/下，将左侧“资源管理器”面板停靠到对应边缘。", body));
        }
        {
            auto ribbon = std::make_shared<RibbonBar>();
            ribbon->SetHeight(170.0f); ribbon->SetFillWidth(true);
            auto status = std::make_shared<Label>(L"RibbonBar：点击命令");
            auto homeCommands = std::vector<std::shared_ptr<Command>>{
                std::make_shared<Command>(L"新建", [status]() { status->SetText(L"执行：新建"); }),
                std::make_shared<Command>(L"打开", [status]() { status->SetText(L"执行：打开"); })
            };
            auto viewCommands = std::vector<std::shared_ptr<Command>>{
                std::make_shared<Command>(L"主题", [status]() { status->SetText(L"执行：主题"); })
            };
            ribbon->AddGroup(L"开始", homeCommands);
            ribbon->AddGroup(L"视图", viewCommands);
            auto body = std::make_shared<ColumnBox>(); body->SetSpacing(6.0f);
            body->AddChild(ribbon); body->AddChild(status);
            workCol->AddChild(makeCard(L"RibbonBar",
                L"切换“开始/视图”页签，点击命令应更新状态行。", body));
        }
        tabs->AddTab(L"工作区与宿主", makeScrollPage(workCol));

        outer->AddChild(tabs);
        SetScrollablePage(pageExtended, outer);
    }
    };

    demoPageBuilders[29] = [&]() {
    auto pageAll = demoPages[29];
    {
        auto col = std::make_shared<ColumnBox>();
        col->SetSpacing(12.0f);
        AddDemoPageHeader(col, 29);

        auto intro = std::make_shared<Label>(
            L"本页用于一次性检查：基础控件、输入控件、选择控件、进度控件、文本编辑、数据视图、图表、"
            L"Card/Page/PageHost/Column/Row/Grid/ScrollViewer/TabView/SplitView/Drawer/Expander，"
            L"以及 MenuBar/StatusBar/TitleBar/CaptionButton/MessageBox/HwndView。所有区块都由外层 Page 的 ScrollViewer 滚动。");
        intro->SetTextOverflow(Label::TextOverflow::Wrap);
        intro->SetTextColor(ThemeColor(ThemeRole::TextSecondary));
        col->AddChild(intro);

        auto addCard = [&col](const std::wstring& heading, const std::shared_ptr<UIElement>& body) {
            auto card = std::make_shared<Card>();
            card->SetFillWidth(true);
            auto inner = std::make_shared<ColumnBox>();
            inner->SetSpacing(8.0f);
            auto head = std::make_shared<Label>(heading);
            head->SetFontSize(16.0f);
            head->SetTextOverflow(Label::TextOverflow::Wrap);
            inner->AddChild(head);
            inner->AddChild(body);
            card->SetContent(inner);
            col->AddChild(card);
        };

        auto basic = std::make_shared<ColumnBox>();
        basic->SetSpacing(8.0f);
        auto basicRow = std::make_shared<RowBox>();
        basicRow->SetSpacing(8.0f);
        basicRow->SetCrossAlign(LayoutAlignment::Center);
        basicRow->AddChild(std::make_shared<Label>(L"Label"));
        basicRow->AddChild(std::make_shared<FontIcon>(Icon::Favorite, 24.0f));
        auto imageLabel = std::make_shared<Label>(L"Image");
        imageLabel->SetImage(appIcon);
        imageLabel->SetIconSize(28.0f, 28.0f);
        basicRow->AddChild(imageLabel);
        auto normalButton = std::make_shared<Button>(L"Button");
        basicRow->AddChild(normalButton);
        auto checkButton = std::make_shared<Button>(L"Checkable");
        checkButton->SetCheckable(true);
        basicRow->AddChild(checkButton);
        auto dropButton = std::make_shared<Button>(L"DropDown");
        dropButton->SetDropItems({ L"选项 A", L"选项 B" });
        basicRow->AddChild(dropButton);
        auto disabledButton = std::make_shared<Button>(L"Disabled");
        disabledButton->SetEnabled(false);
        basicRow->AddChild(disabledButton);
        basic->AddChild(basicRow);

        auto inputRow1 = std::make_shared<RowBox>();
        inputRow1->SetSpacing(8.0f);
        inputRow1->SetCrossAlign(LayoutAlignment::Center);
        auto textBox = std::make_shared<TextBox>();
        textBox->SetWidth(220.0f);
        textBox->SetPlaceholder(L"TextBox");
        inputRow1->AddChild(textBox);
        auto numberBox = std::make_shared<NumberBox>();
        numberBox->SetWidth(120.0f);
        numberBox->SetRange(0.0, 100.0);
        numberBox->SetValue(42.0, false);
        inputRow1->AddChild(numberBox);
        auto comboBox = std::make_shared<ComboBox>();
        comboBox->SetWidth(160.0f);
        comboBox->AddItem(L"ComboBox A");
        comboBox->AddItem(L"ComboBox B");
        inputRow1->AddChild(comboBox);
        basic->AddChild(inputRow1);

        auto inputRow2 = std::make_shared<RowBox>();
        inputRow2->SetSpacing(8.0f);
        inputRow2->SetCrossAlign(LayoutAlignment::Center);
        auto toggle = std::make_shared<ToggleSwitch>();
        toggle->SetOn(true);
        inputRow2->AddChild(toggle);
        auto checkBox = std::make_shared<CheckBox>(L"CheckBox");
        checkBox->SetChecked(true);
        inputRow2->AddChild(checkBox);
        auto slider = std::make_shared<Slider>();
        slider->SetWidth(180.0f);
        slider->SetRange(0.0f, 100.0f);
        slider->SetValue(55.0f);
        inputRow2->AddChild(slider);
        basic->AddChild(inputRow2);

        auto textEdit = std::make_shared<TextEdit>();
        textEdit->SetHeight(150.0f);
        textEdit->SetShowLineNumbers(true);
        textEdit->SetPlainText(L"TextEdit\n第二行\n第三行：多行文本、行号、Tab、选择。");
        basic->AddChild(textEdit);
        AddSection(col, L"输入与选择");
        addCard(L"基础 / 输入控件", basic);

        auto indicators = std::make_shared<ColumnBox>();
        indicators->SetSpacing(10.0f);
        auto progressRow = std::make_shared<RowBox>();
        progressRow->SetSpacing(14.0f);
        progressRow->SetCrossAlign(LayoutAlignment::Center);
        auto progressBar = std::make_shared<ProgressBar>();
        progressBar->SetWidth(240.0f);
        progressBar->SetHeight(18.0f);
        progressBar->SetValue(0.62f);
        progressBar->SetShowText(true);
        progressRow->AddChild(progressBar);
        auto ring = std::make_shared<ProgressRing>(40.0f);
        ring->SetValue(0.48f);
        progressRow->AddChild(ring);
        auto busyRing = std::make_shared<ProgressRing>(40.0f);
        busyRing->SetIndeterminate(true);
        progressRow->AddChild(busyRing);
        auto verticalBar = std::make_shared<ScrollBar>(true);
        verticalBar->SetVisible(true);
        verticalBar->SetBarWidth(10.0f);
        verticalBar->SetRange(20.0f, 100.0f, 40.0f);
        verticalBar->SetHeight(90.0f);
        progressRow->AddChild(verticalBar);
        indicators->AddChild(progressRow);

        auto horizontalBarRow = std::make_shared<RowBox>();
        horizontalBarRow->SetSpacing(10.0f);
        horizontalBarRow->SetCrossAlign(LayoutAlignment::Center);
        horizontalBarRow->SetHeight(24.0f);
        auto horizontalBar = std::make_shared<ScrollBar>(false);
        horizontalBar->SetVisible(true);
        horizontalBar->SetBarWidth(10.0f);
        horizontalBar->SetRange(15.0f, 100.0f, 45.0f);
        horizontalBar->SetWidth(220.0f);
        horizontalBarRow->AddChild(horizontalBar);
        horizontalBarRow->AddChild(std::make_shared<Label>(L"独立 ScrollBar"));
        indicators->AddChild(horizontalBarRow);
        addCard(L"进度 / 滚动条", indicators);

        auto radios = std::make_shared<RadioGroup>();
        radios->AddItemSelected(L"RadioGroup 选项 A", true);
        radios->AddItem(L"RadioGroup 选项 B");
        radios->AddItem(L"RadioGroup 选项 C");
        addCard(L"RadioGroup / RadioButton", radios);

        auto containers = std::make_shared<ColumnBox>();
        containers->SetSpacing(12.0f);

        auto grid = std::make_shared<GridLayout>();
        grid->SetFillWidth(true);
        grid->SetHeight(230.0f);
        grid->SetColumnCount(2);
        grid->SetRowCount(2);
        grid->SetSpacing(8.0f, 8.0f);
        grid->SetColumnStretch(0, 1.0f);
        grid->SetColumnStretch(1, 1.0f);
        grid->SetRowStretch(0, 1.0f);
        grid->SetRowStretch(1, 1.0f);
        auto makeGridCard = [](const std::wstring& text) {
            auto c = std::make_shared<Card>();
            auto l = std::make_shared<Label>(text);
            l->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            c->SetContent(l);
            return c;
        };
        grid->AddChild(makeGridCard(L"Grid 0,0"), 0, 0);
        grid->AddChild(makeGridCard(L"Grid 0,1"), 0, 1);
        grid->AddChild(makeGridCard(L"Grid 1,0"), 1, 0);
        grid->AddChild(makeGridCard(L"Grid 1,1"), 1, 1);
        containers->AddChild(grid);

        auto nestedHost = std::make_shared<PageHost>();
        nestedHost->SetFillWidth(true);
        nestedHost->SetHeight(190.0f);
        auto nestedNav = std::make_shared<RowBox>();
        nestedNav->SetSpacing(8.0f);
        for (int i = 1; i <= 3; ++i) {
            auto pg = std::make_shared<Page>();
            auto pageText = std::make_shared<Label>(L"PageHost 内嵌 Page " + std::to_wstring(i));
            pageText->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            pg->SetContent(pageText);
            nestedHost->AddPage(pg);
            auto navButton = std::make_shared<Button>(L"Page " + std::to_wstring(i));
            navButton->Clicked.connect([nestedHost, i]() { nestedHost->NavigateTo(i - 1); });
            nestedNav->AddChild(navButton);
        }
        containers->AddChild(nestedNav);
        containers->AddChild(nestedHost);

        auto expander = std::make_shared<Expander>(L"Expander", L"标题 + 可折叠内容");
        auto expanderBody = std::make_shared<RowBox>();
        expanderBody->SetSpacing(8.0f);
        expanderBody->SetCrossAlign(LayoutAlignment::Center);
        expanderBody->AddChild(std::make_shared<Label>(L"Expander 内容"));
        expanderBody->AddChild(std::make_shared<CheckBox>(L"内部 CheckBox"));
        auto expanderSlider = std::make_shared<Slider>();
        expanderSlider->SetWidth(160.0f);
        expanderSlider->SetRange(0.0f, 100.0f);
        expanderSlider->SetValue(33.0f);
        expanderBody->AddChild(expanderSlider);
        expander->SetContent(expanderBody);
        containers->AddChild(expander);

        auto scrollViewer = std::make_shared<ScrollViewer>();
        scrollViewer->SetFillWidth(true);
        scrollViewer->SetHeight(190.0f);
        auto tallContent = std::make_shared<ColumnBox>();
        tallContent->SetSpacing(4.0f);
        for (int i = 0; i < 24; ++i)
            tallContent->AddChild(std::make_shared<Label>(L"ScrollViewer 行 " + std::to_wstring(i + 1)));
        scrollViewer->SetContent(tallContent);
        containers->AddChild(scrollViewer);

        auto split = std::make_shared<SplitView>();
        split->SetFillWidth(true);
        split->SetHeight(240.0f);
        auto splitLeft = std::make_shared<ColumnBox>();
        splitLeft->SetSpacing(6.0f);
        splitLeft->AddChild(std::make_shared<Label>(L"SplitView 第一栏"));
        splitLeft->AddChild(std::make_shared<Button>(L"Pane Button"));
        auto splitRight = std::make_shared<ListView>();
        splitRight->SetFillWidth(true);
        splitRight->SetFillHeight(true);
        for (int i = 1; i <= 6; ++i) splitRight->AddItem(L"SplitView 第二栏 " + std::to_wstring(i));
        split->SetFirst(splitLeft);
        split->SetSecond(splitRight);
        containers->AddChild(split);

        auto drawer = std::make_shared<Drawer>();
        drawer->SetFillWidth(true);
        drawer->SetHeight(260.0f);
        drawer->SetSide(DrawerSide::Right);
        drawer->SetPanelSize(240.0f);
        auto drawerContent = std::make_shared<ColumnBox>();
        drawerContent->SetSpacing(8.0f);
        drawerContent->AddChild(std::make_shared<Label>(L"Drawer 内容区"));
        auto drawerOpen = std::make_shared<Button>(L"打开右侧 Drawer");
        drawerOpen->Clicked.connect([d = drawer.get()]() { d->Open(); });
        drawerContent->AddChild(drawerOpen);
        drawerContent->AddChild(std::make_shared<Button>(L"另一个内容按钮"));
        auto drawerPanel = std::make_shared<ColumnBox>();
        drawerPanel->SetSpacing(8.0f);
        drawerPanel->AddChild(std::make_shared<Label>(L"Drawer 面板"));
        auto drawerClose = std::make_shared<Button>(L"关闭 Drawer");
        drawerClose->Clicked.connect([d = drawer.get()]() { d->Close(); });
        drawerPanel->AddChild(drawerClose);
        auto drawerEditor = std::make_shared<TextEdit>();
        drawerEditor->SetHeight(160.0f);
        drawerPanel->AddChild(drawerEditor);
        drawer->SetContent(drawerContent);
        drawer->SetPanel(drawerPanel);
        containers->AddChild(drawer);

        auto tabs = std::make_shared<TabView>();
        tabs->SetFillWidth(true);
        tabs->SetHeight(240.0f);
        for (int i = 1; i <= 3; ++i) {
            auto tabContent = std::make_shared<ColumnBox>();
            tabContent->SetSpacing(6.0f);
            tabContent->AddChild(std::make_shared<Label>(L"TabView 内容 " + std::to_wstring(i)));
            tabContent->AddChild(std::make_shared<Button>(L"Tab 按钮 " + std::to_wstring(i)));
            tabs->AddTab(L"Tab " + std::to_wstring(i), tabContent, i == 3);
        }
        tabs->Connect(tabs->TabCloseRequested, [tabs](int index) { tabs->RemoveTab(index); });
        containers->AddChild(tabs);

        AddSection(col, L"容器与数据");
        addCard(L"容器：Grid / PageHost / Expander / ScrollViewer / SplitView / Drawer / TabView", containers);

        auto dataViews = std::make_shared<ColumnBox>();
        dataViews->SetSpacing(10.0f);
        auto listView = std::make_shared<ListView>();
        listView->SetFillWidth(true);
        listView->SetHeight(180.0f);
        for (int i = 1; i <= 8; ++i) listView->AddItem(L"ListView 项 " + std::to_wstring(i));
        dataViews->AddChild(listView);

        auto tableView = std::make_shared<TableView>();
        tableView->SetFillWidth(true);
        tableView->SetHeight(200.0f);
        tableView->SetRowCount(5);
        tableView->SetColumnCount(3);
        tableView->SetHeaderLabel(0, L"名称");
        tableView->SetHeaderLabel(1, L"数量");
        tableView->SetHeaderLabel(2, L"状态");
        for (int r = 0; r < tableView->GetRowCount(); ++r) {
            tableView->SetItem(r, 0, L"TableView " + std::to_wstring(r + 1));
            tableView->SetItem(r, 1, std::to_wstring((r + 1) * 10));
            tableView->SetItem(r, 2, (r % 2 == 0) ? L"在线" : L"离线");
        }
        dataViews->AddChild(tableView);

        auto treeView = std::make_shared<TreeView>();
        treeView->SetFillWidth(true);
        treeView->SetHeight(200.0f);
        auto root = treeView->AddRoot(L"TreeView 根");
        treeView->AddChild(root, L"子节点 A");
        treeView->AddChild(root, L"子节点 B");
        treeView->AddRoot(L"TreeView 第二个根");
        dataViews->AddChild(treeView);

        auto settings = std::make_shared<SettingsList>();
        settings->SetFillWidth(true);
        settings->AddRow(Icon::Settings, L"SettingsList 行 A", L"图标 / 标题 / 副标题 / 箭头", []() {});
        settings->AddRow(Icon::View, L"SettingsList 行 B", L"第二行", []() {});
        dataViews->AddChild(settings);
        addCard(L"数据视图：ListView / TableView / TreeView / SettingsList", dataViews);

        auto charts = std::make_shared<GridLayout>();
        charts->SetFillWidth(true);
        charts->SetHeight(420.0f);
        charts->SetColumnCount(2);
        charts->SetRowCount(2);
        charts->SetSpacing(10.0f, 10.0f);
        charts->SetColumnStretch(0, 1.0f);
        charts->SetColumnStretch(1, 1.0f);
        auto barChart = std::make_shared<BarChart>();
        barChart->SetFillWidth(true);
        barChart->SetHeight(190.0f);
        barChart->AddSeries(L"系列 A");
        barChart->AddSeries(L"系列 B");
        barChart->AddCategory(L"一");
        barChart->AddCategory(L"二");
        barChart->AddCategory(L"三");
        barChart->SetSeriesValues(0, { 12.0, 24.0, 18.0 });
        barChart->SetSeriesValues(1, { 6.0, 14.0, 9.0 });
        auto lineChart = std::make_shared<LineChart>();
        lineChart->SetFillWidth(true);
        lineChart->SetHeight(190.0f);
        lineChart->AddSeries(L"折线 A");
        lineChart->AddCategory(L"一月");
        lineChart->AddCategory(L"二月");
        lineChart->AddCategory(L"三月");
        lineChart->SetSeriesValues(0, { 10.0, 22.0, 16.0 });
        auto pieChart = std::make_shared<PieChart>();
        pieChart->SetFillWidth(true);
        pieChart->SetHeight(190.0f);
        pieChart->AddSlice(L"桌面", 45.0);
        pieChart->AddSlice(L"移动", 35.0);
        pieChart->AddSlice(L"其他", 20.0);
        charts->AddChild(barChart, 0, 0);
        charts->AddChild(lineChart, 0, 1);
        charts->AddChild(pieChart, 1, 0, 1, 2);
        AddSection(col, L"图表与窗口");
        addCard(L"图表：BarChart / LineChart / PieChart", charts);

        auto chrome = std::make_shared<ColumnBox>();
        chrome->SetSpacing(8.0f);
        auto titleBar = std::make_shared<TitleBar>();
        titleBar->SetTitle(L"TitleBar / CaptionButton（页内展示）");
        titleBar->SetHeight(32.0f);
        auto pinButton = std::make_shared<CaptionButton>(CaptionButton::Kind::Pin);
        titleBar->AddCustomButton(pinButton);
        chrome->AddChild(titleBar);

        auto menuBar = std::make_shared<MenuBar>();
        auto menu = std::make_shared<Menu>();
        menu->AddItem(L"菜单项 A", []() {});
        menu->AddSeparator();
        menu->AddItem(L"菜单项 B", []() {});
        menuBar->AddMenu(L"全控件菜单", menu);
        chrome->AddChild(menuBar);

        auto statusBar = std::make_shared<StatusBar>();
        statusBar->AddPanel(L"StatusBar 左");
        statusBar->AddPanel(Icon::Info, L"StatusBar 右", true);
        chrome->AddChild(statusBar);

        auto chromeButtons = std::make_shared<RowBox>();
        chromeButtons->SetSpacing(8.0f);
        auto messageButton = std::make_shared<Button>(L"打开 MessageBox");
        messageButton->Clicked.connect([&win]() {
            ZuiInfo(L"全控件测试", L"这是库自带 MessageBox。", &win);
        });
        chromeButtons->AddChild(messageButton);
        chrome->AddChild(chromeButtons);

        const int allPageIndex = kPageCount - 1;
        auto nativeRow = std::make_shared<RowBox>();
        nativeRow->SetSpacing(8.0f);
        nativeRow->SetHeight(170.0f);
        nativeRow->SetCrossAlign(LayoutAlignment::Center);
        auto hwndView = std::make_shared<HwndView>(win.GetHwnd());
        hwndView->SetWidth(260.0f);
        hwndView->SetHeight(150.0f);
        hwndView->SetVisible(false);
        if (HWND native = CreateNativePaintWindow(win.GetHwnd(), 31))
            hwndView->SetContentHwnd(native, true);
        nativeRow->AddChild(hwndView);
        auto nativeToggle = std::make_shared<ToggleSwitch>(false);
        nativeToggle->Toggled.connect([hwndView](bool on) { hwndView->SetVisible(on); });
        nativeRow->AddChild(nativeToggle);
        auto nativeInfo = std::make_shared<Label>(L"显示 HwndView：承载同进程原生 HWND；这是顶层浮窗，会跟随元素位置并受滚动裁剪。");
        nativeInfo->SetWidth(300.0f);
        nativeInfo->SetTextOverflow(Label::TextOverflow::Wrap);
        nativeRow->AddChild(nativeInfo);
        navList->Connect(navList->SelectionChanged, [hwndView, nativeToggle, allPageIndex, navRowToPage](int row) {
            const int page = (row >= 0 && row < (int)navRowToPage.size()) ? navRowToPage[(size_t)row] : -1;
            hwndView->SetVisible(page == allPageIndex && nativeToggle->IsOn());
        });
        chrome->AddChild(nativeRow);
        addCard(L"窗口控件：TitleBar / CaptionButton / MenuBar / StatusBar / MessageBox / HwndView", chrome);

        auto allScroll = std::make_shared<ScrollViewer>();
        allScroll->SetFillWidth(true);
        allScroll->SetFillHeight(true);
        allScroll->SetContentMargin(Thickness(0));
        allScroll->SetContent(col);
        auto allOuter = std::make_shared<GridLayout>();
        allOuter->AddChild(allScroll, 0, 0);
        pageAll->SetLayout(allOuter);
    }
    };
    // ---------- 右键菜单横向行压力测试页 ----------
    demoPageBuilders[26] = [&]() {
    auto pageMenuRows = demoPages[26];
    {
        using namespace ::ZufyUI::dsl;
        auto col = ZCol().spacing(8.0f).margin(Thickness(16, 16, 16, 16));
        AddDemoPageHeader(col, 26);
        auto info = ZLbl(L"点按钮打开不同构造方式的右键菜单；卡片空白处可直接右键。").shared();
        AddSection(col, L"布局矩阵：Inline / IconTop / ContentFit / 禁用 / 危险项 / 快捷键 / 子菜单");
        col->AddChild(info);

        auto makeItem = [&](const std::wstring& text, Icon icon, bool danger = false,
                            bool disabled = false, const std::wstring& shortcut = L"") {
            auto item = Menu::MakeItem(text, [info, text]() { info->SetText(L"触发：" + text); });
            item->SetGlyphIcon(icon, 18.0f);
            item->danger = danger;
            item->enabled = !disabled;
            item->shortcut = shortcut;
            return item;
        };
        auto makeSubmenu = [&](const std::wstring& text, Icon icon) {
            auto sub = std::make_shared<Menu>();
            sub->AddItem(L"子命令 A", [info, text]() { info->SetText(L"子菜单：" + text + L" / A"); });
            sub->AddItem(L"子命令 B", [info, text]() { info->SetText(L"子菜单：" + text + L" / B"); });
            auto item = Menu::MakeItem(text);
            item->type = MenuItem::Type::Submenu;
            item->submenu = sub;
            item->SetGlyphIcon(icon, 18.0f);
            return item;
        };
        auto makeBaseMenu = [&](const std::wstring& title) {
            auto menu = std::make_shared<Menu>();
            menu->AddItem(L"普通纵向命令", [info, title]() { info->SetText(title + L" / 普通命令"); });
            menu->items.back()->SetGlyphIcon(Icon::Edit, 18.0f);
            return menu;
        };
        auto addMenuButton = [&](const std::shared_ptr<GridLayout>& grid, int row, int column,
                                 const std::wstring& text, const std::shared_ptr<Menu>& menu,
                                 const std::wstring& note) {
            auto button = std::make_shared<Button>(text);
            button->SetHeight(30.0f);
            button->SetFillWidth(true);
            button->Clicked.connect([menu, info, note]() { info->SetText(note); menu->ShowAtCursor(); });
            grid->AddChild(button, row, column);
        };

        auto grid = std::make_shared<GridLayout>();
        grid->SetSpacing(6.0f, 6.0f);
        for (int c = 0; c < 3; ++c) grid->SetColumnStretch(c, 1.0f);

        {
            MenuRowOptions o; o.showShortcuts = true;
            auto m = makeBaseMenu(L"2 列 Inline");
            m->AddSeparator();
            m->AddRow({ makeItem(L"打开", Icon::Open), makeItem(L"打开位置", Icon::Folder, false, false, L"Ctrl+O") }, o);
            addMenuButton(grid, 0, 0, L"2 列 Inline", m, L"2 列 Inline：打开 / 打开位置");
        }
        {
            MenuRowOptions o; o.layout = MenuRowLayout::Inline;
            auto m = makeBaseMenu(L"3 列 Inline");
            m->AddSeparator();
            m->AddRow({ makeItem(L"复制", Icon::Copy), makeItem(L"剪切", Icon::Cut),
                        makeItem(L"删除", Icon::Delete, true) }, o);
            addMenuButton(grid, 0, 1, L"3 列 Inline", m, L"3 列 Inline：复制 / 剪切 / danger 删除");
        }
        {
            MenuRowOptions o;
            auto m = makeBaseMenu(L"4 列 Inline");
            m->AddSeparator();
            m->AddRow({ makeItem(L"复制", Icon::Copy), makeItem(L"剪切", Icon::Cut),
                        makeItem(L"粘贴", Icon::Paste), makeItem(L"删除", Icon::Delete, true) }, o);
            addMenuButton(grid, 3, 0, L"4 列 Inline", m, L"4 列 Inline：复制 / 剪切 / 粘贴 / 删除");
        }
        {
            MenuRowOptions o; o.columns = 5; o.gap = 3.0f; o.minItemWidth = 62.0f; o.maxItemWidth = 120.0f;
            auto m = makeBaseMenu(L"5 列压缩");
            m->AddSeparator();
            m->AddRow({ makeItem(L"新建", Icon::Add), makeItem(L"保存", Icon::Save),
                        makeItem(L"刷新", Icon::Refresh), makeItem(L"固定", Icon::Pin),
                        makeItem(L"禁用", Icon::Settings, false, true) }, o);
            addMenuButton(grid, 0, 2, L"5 列压缩", m, L"5 列压缩：含禁用项");
        }
        {
            MenuRowOptions o; o.layout = MenuRowLayout::IconTop; o.iconTopHeight = 56.0f; o.iconTopSize = 22.0f;
            auto m = makeBaseMenu(L"图标在上");
            m->AddSeparator();
            m->AddRow({ makeItem(L"设置", Icon::Settings), makeItem(L"共享", Icon::Share),
                        makeItem(L"下载", Icon::Download) }, o);
            addMenuButton(grid, 1, 0, L"图标在上", m, L"IconTop：图标在上、文字在下");
        }
        {
            MenuRowOptions o; o.width = MenuRowWidth::ContentFit; o.gap = 8.0f;
            auto m = makeBaseMenu(L"ContentFit");
            m->AddSeparator();
            m->AddRow({ makeItem(L"短", Icon::Check), makeItem(L"更长的命令名称", Icon::Search),
                        makeItem(L"中", Icon::More) }, o);
            addMenuButton(grid, 1, 1, L"ContentFit", m, L"ContentFit：按内容测宽再分配");
        }
        {
            MenuRowOptions o;
            auto m = makeBaseMenu(L"Row 子菜单");
            m->AddSeparator();
            m->AddRow({ makeSubmenu(L"打开方式", Icon::Open), makeItem(L"属性", Icon::Settings),
                        makeItem(L"快捷键", Icon::Link, false, false, L"Ctrl+K") }, o);
            addMenuButton(grid, 1, 2, L"Row 子菜单", m, L"Row 子项带子菜单与快捷键");
        }
        {
            MenuRowOptions o;
            auto m = makeBaseMenu(L"混合分组");
            m->AddSeparator();
            m->AddRow({ makeItem(L"第一组 A", Icon::Add), makeItem(L"第一组 B", Icon::Remove) }, o);
            m->AddSeparator();
            m->AddRow({ makeItem(L"危险一", Icon::Delete, true), makeItem(L"危险二", Icon::Delete, true),
                        makeItem(L"普通", Icon::Edit) }, o);
            addMenuButton(grid, 2, 0, L"混合分组", m, L"分隔线不会破坏横向行");
        }
        {
            auto m = makeBaseMenu(L"空行 / 单列");
            MenuRowOptions o;
            m->AddRow({ makeItem(L"单列行", Icon::View) }, o);
            m->AddRow({}, o);
            m->AddItem(L"普通尾部", [info]() { info->SetText(L"空行后的普通项"); });
            addMenuButton(grid, 2, 1, L"空行 / 单列", m, L"空 Row 与单列 Row 边界");
        }
        {
            auto m = makeBaseMenu(L"极端行");
            MenuRowOptions o; o.columns = 6; o.gap = 0.0f; o.minItemWidth = 40.0f; o.maxItemWidth = 240.0f;
            m->AddRow({ makeItem(L"1", Icon::Add), makeItem(L"2", Icon::Remove),
                        makeItem(L"3", Icon::Save), makeItem(L"4", Icon::Copy),
                        makeItem(L"5", Icon::Cut), makeItem(L"6", Icon::Delete, true) }, o);
            addMenuButton(grid, 2, 2, L"极端行", m, L"6 列 / gap 0 / 极窄与极宽");
        }
        {
            auto m = makeBaseMenu(L"行内竖向分割");
            MenuRowOptions o;
            m->AddSeparator();
            m->AddRow({ makeItem(L"打开", Icon::Open), Menu::MakeSeparator(),
                        makeItem(L"编辑", Icon::Edit), Menu::MakeSeparator(),
                        makeItem(L"属性", Icon::Settings) }, o);
            addMenuButton(grid, 3, 1, L"行内竖向分割", m, L"横向行中间的竖向分割");
        }
        col->AddChild(grid);

        AddSection(col, L"压力与动态菜单");
        auto stress = std::make_shared<Menu>();
        stress->AddItem(L"压力菜单：30 行混合构造", [info]() { info->SetText(L"压力菜单已触发"); });
        for (int i = 0; i < 30; ++i) {
            MenuRowOptions o;
            o.gap = (i % 3 == 0) ? 0.0f : 5.0f;
            o.layout = (i % 4 == 0) ? MenuRowLayout::IconTop : MenuRowLayout::Inline;
            o.width = (i % 2 == 0) ? MenuRowWidth::Equal : MenuRowWidth::ContentFit;
            o.minItemWidth = (i % 5 == 0) ? 42.0f : 68.0f;
            o.maxItemWidth = (i % 7 == 0) ? 220.0f : 150.0f;
            std::vector<std::shared_ptr<MenuItem>> row;
            const int count = 1 + (i % 5);
            for (int c = 0; c < count; ++c) {
                static const Icon icons[] = { Icon::Add, Icon::Copy, Icon::Delete, Icon::Save, Icon::Settings, Icon::Open };
                auto it = makeItem(L"项 " + std::to_wstring(i) + L"-" + std::to_wstring(c), icons[c % 6],
                                   (c + i) % 11 == 0, (c + i) % 13 == 0,
                                   (c == 0 && i % 3 == 0) ? L"Ctrl+" + std::to_wstring(c + 1) : L"");
                row.push_back(it);
            }
            stress->AddRow(std::move(row), o);
            if (i % 7 == 6) stress->AddSeparator();
        }
        auto stressBtn = std::make_shared<Button>(L"30 行压力菜单");
        stressBtn->SetHeight(30.0f);
        stressBtn->Clicked.connect([stress, info]() { info->SetText(L"30 行混合菜单"); stress->ShowAtCursor(); });
        col->AddChild(stressBtn);

        auto rightCard = std::make_shared<Card>();
        rightCard->SetHeight(72.0f);
        rightCard->SetContent(std::make_shared<Label>(L"在这里右键：动态构造菜单（随机列数 / 图标 / 禁用 / danger / 子菜单）"));
        auto dynamicMenu = [info]() {
            auto m = std::make_shared<Menu>();
            m->AddItem(L"动态菜单命中", [info]() { info->SetText(L"动态菜单命中"); });
            MenuRowOptions o;
            o.width = MenuRowWidth::ContentFit;
            o.layout = (rand() & 1) ? MenuRowLayout::IconTop : MenuRowLayout::Inline;
            std::vector<std::shared_ptr<MenuItem>> row;
            for (int c = 0; c < 2 + (rand() % 4); ++c) {
                auto it = Menu::MakeItem(L"动态 " + std::to_wstring(c),
                                         [info, c]() { info->SetText(L"动态项 " + std::to_wstring(c)); });
                it->SetGlyphIcon((c & 1) ? Icon::Folder : Icon::Edit, 18.0f);
                it->danger = (c % 4 == 3);
                it->enabled = !(c % 5 == 4);
                row.push_back(it);
            }
            m->AddRow(std::move(row), o);
            return m;
        };
        rightCard->SetContextMenuFactory(dynamicMenu);
        col->AddChild(rightCard);
        SetScrollablePage(pageMenuRows, col.shared());
    }
    };

    // 首次访问才构造页面内容；首页在 Show 前预热，其它页面在导航选择时懒构造。
    ensureDemoPage(0);
    {
        DemoPageStats initialStats;
        CollectDemoPageStats(demoPages[0].get(), initialStats);
        status->state = L"元素 " + std::to_wstring(initialStats.elements) +
            L" · 可缓存 " + std::to_wstring(initialStats.cacheable) +
            L" · 永动 " + std::to_wstring(initialStats.perpetual);
        status->Refresh();
    }

    // 自动化验收：正常启动必须只有首页预构造；随后逐个执行 builder，确认 30 个页面均可构造且非空。
    if (lpCmdLine && strstr(lpCmdLine, "--verify-lazy-pages")) {
        int bad = 0;
        int prebuilt = 0;
        for (int i = 0; i < kPageCount; ++i)
            if (demoPages[(size_t)i]->GetContent()) ++prebuilt;
        if (prebuilt != 1) {
            ++bad;
            std::wprintf(L"lazy-page check: expected only home prebuilt, got %d\n", prebuilt);
        }
        for (int i = 0; i < kPageCount; ++i) {
            ensureDemoPage(i);
            DemoPageStats stats;
            CollectDemoPageStats(demoPages[(size_t)i].get(), stats);
            std::wprintf(L"page %02d: elements=%d cacheable=%d perpetual=%d\n",
                i, stats.elements, stats.cacheable, stats.perpetual);
            if (!demoPageBuilders[(size_t)i] || stats.elements <= 1) ++bad;
        }
        win.Close();
        std::fflush(stdout);
        return bad == 0 ? 0 : 2;
    }

    if (lpCmdLine && strstr(lpCmdLine, "--resource-audit")) {
        SetDebugEnabled(true);
        win.ShowNoActivate();
        SetWindowPos(win.GetHwnd(), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        win.SetBackdrop(Backdrop::Acrylic, 0x80FFFFFF);
        win.RenderNowSync();
        AuditPumpFor(300);
        DemoResourceAuditSampler sampler;
        std::printf("page,elements,cacheable,perpetual,private_mb,working_set_mb,gpu_dedicated_mb,gpu_shared_mb,fps,cpu_core_pct,app_gpu_pct,dwm_gpu_pct,system_gpu_pct,active_anims\n");
        for (int i = 0; i < kPageCount; ++i) {
            ensureDemoPage(i);
            mainHost->SetCurrentIndexInstant(i);
            win.RenderNowSync();
            AuditPumpFor(800);   // 预热并让上一隐藏页的 1.2 s grace 到期
            DemoPageStats pageStats;
            CollectDemoPageStats(demoPages[(size_t)i].get(), pageStats);
            const DemoAuditSample sample = sampler.Sample(win, 700);
            std::printf("%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f,%.3f,%d\n",
                i, pageStats.elements, pageStats.cacheable, pageStats.perpetual,
                sample.privateMB, sample.workingSetMB, sample.gpuDedicatedMB, sample.gpuSharedMB,
                sample.fps, sample.cpuCorePct, sample.appGpuPct, sample.dwmGpuPct,
                sample.systemGpuPct, sample.activeAnims);
            std::fflush(stdout);
        }
        win.Close();
        SetDebugEnabled(false);
        return 0;
    }

    // 主页面导航：记录当前索引，根据相对位置设置上下方向
    auto currentMainIndex = std::make_shared<int>(0);
    navList->Connect(navList->SelectionChanged, [mainHost, currentMainIndex, &ensureDemoPage, &demoPages, status, navRowToPage](int row) {
        const int index = (row >= 0 && row < (int)navRowToPage.size()) ? navRowToPage[(size_t)row] : -1;
        if (index < 0) return;
        ensureDemoPage(index);
        if (index >= 0 && index < (int)demoPages.size()) {
            DemoPageStats stats;
            CollectDemoPageStats(demoPages[(size_t)index].get(), stats);
            status->state = L"元素 " + std::to_wstring(stats.elements) +
                L" · 可缓存 " + std::to_wstring(stats.cacheable) +
                L" · 永动 " + std::to_wstring(stats.perpetual);
            status->Refresh();
        }
        int oldIndex = *currentMainIndex;
        if (index > oldIndex) {
            mainHost->SetTransitionDirection(PageHost::TransitionDirection::Up);
        }
        else if (index < oldIndex) {
            mainHost->SetTransitionDirection(PageHost::TransitionDirection::Down);
        }
        *currentMainIndex = index;
        mainHost->NavigateTo(index);
        });

    // 多窗口相关演示（新建窗口 / owned / 模态）已移入主窗口"多窗口"页。

    // A3：帧率上限（0 = 不限/跟随显示器刷新）。改成 60 可限制动画平均出帧率以降低 GPU/CPU。
    win.SetFrameRateLimit(0);

    win.Show();            // 显示由应用决定
    if (!frameTest) win.SetBackdrop(Backdrop::Acrylic, 0x80FFFFFF);   // DWM 在窗口可见后应用一次，确保默认就是亚克力
    win.SetMinSize(800, 600);
    win.Run();

    return 0;
}
