# ZufyUI 文档 完整文档

> ZufyUI 原生自绘 UI 框架的完整 API 参考。

---

# README

<div class="zf-readme-hero" align="center">
  <h1 class="zf-readme-name" align="center">ZufyUI</h1>
  <p class="zf-readme-lead"><strong>用 C++20 构建 Windows 桌面界面</strong><br>纯头文件 · Direct2D + DirectComposition · 命令式 C++ 与声明式 JSON</p>
  <p class="zf-readme-badges">
    <a href="https://github.com/zhc9968/ZufyUI/releases"><img src="https://img.shields.io/github/v/release/zhc9968/ZufyUI?style=flat-square&amp;label=release&amp;color=0078D6" alt="Latest Release"></a>
    <a href="https://github.com/zhc9968/ZufyUI/stargazers"><img src="https://img.shields.io/github/stars/zhc9968/ZufyUI?style=flat-square&amp;color=1F883D" alt="GitHub Stars"></a>
    <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square" alt="C++20">
    <img src="https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6?style=flat-square" alt="Windows 10/11">
    <img src="https://img.shields.io/badge/header--only-no%20build-2EA043?style=flat-square" alt="Header-only, no build">
    <img src="https://img.shields.io/badge/license-MIT-F4B942?style=flat-square" alt="MIT">
  </p>
  <p class="zf-readme-actions">
    <a href="https://github.com/zhc9968/ZufyUI/releases"><strong>下载可运行 Demo</strong></a>
    · <a href="https://zhc9968.github.io/ZufyUI/">在线文档</a>
    · <a href="https://zhc9968.github.io/ZufyUI/api/">API 参考</a>
    · <a href="README.en.md">English</a>
  </p>
  <div class="zf-readme-points-wrap" align="left">
    <ul class="zf-readme-points">
      <li><img class="zf-readme-point-icon" src="docs/images/icons/header-only.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>按需包含</strong> <span>只需添加包含路径。核心没有额外的运行时或第三方 UI 依赖。</span></div></li>
      <li><img class="zf-readme-point-icon" src="docs/images/icons/provider-layers.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>主题与交互</strong> <span>通过 StyleProvider 改变颜色、模板和绘制，复用现有控件的交互与动画。</span></div></li>
      <li><img class="zf-readme-point-icon" src="docs/images/icons/native-window.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>原生窗口</strong> <span>HwndView 把 WebView2 和第三方 HWND 接入布局，处理滚动、裁剪和显隐。</span></div></li>
    </ul>
  </div>
  <blockquote class="zf-readme-claim">
    <p>下载单文件展厅，或在源码目录中修改 JSON，保存后查看页面变化。</p>
  </blockquote>
</div>

## 项目定位

ZufyUI 是面向 **Windows 10 / 11** 的 **C++20 纯头文件桌面 UI 框架**。控件与窗口直接构建在 Direct2D 1.1、DirectWrite 与 DirectComposition 之上，不依赖 Qt、MFC、WebView 或第三方 UI 库。

- **分发形态**：把 `src/include` 加入包含路径即可使用；主库没有需要编译的 `.cpp`，也没有自有运行时或第三方依赖。系统库由头文件内的 `#pragma comment(lib, ...)` 自动链接。
- **编程模型**　直接用 C++ 创建控件，或通过可选的 `ZufyUIDeclarative.h` 加载 JSON、绑定 ViewModel、注册事件与自定义组件。两种入口使用相同的窗口、布局和原生控件。
- **视觉与逻辑的边界**：默认主题是 Fluent；`StyleProvider` 可以替换资源、模板、状态样式、渐变、位图、自定义 Brush 与三个阶段的自定义绘制，但布局、命中、拖拽、动画、滚动和裁剪始终由控件逻辑负责。
- **原生 Windows 能力**：Acrylic / Mica、Per-Monitor V2 DPI、标题栏、菜单、托盘、任务栏、系统对话框、OLE 拖放、UIA、截屏保护与无边框全屏均在库内提供。

### 先试试声明式展厅

从 [Release](https://github.com/zhc9968/ZufyUI/releases) 下载单个 `ZufyUI-v2.6.0-win64.exe`。从首页进入设备工作台，按状态筛选设备，拖动表格列宽，再切到拓扑页移动节点。30 个页面的 JSON 和图片都在 EXE 里。

想改一处看看效果，可以按下面的构建命令启动文件模式。试着修改 [首页副标题](https://github.com/zhc9968/ZufyUI/blob/master/src/ZufyUIDeclarativeDemo/ui/pages/01_home.json) 并保存。文件有语法错误时，展厅会保留上一版可用界面。修好再保存即可恢复。

**ZufyUI 与 ZufyApp**　ZufyUI v2.6.0 支持声明式 JSON、页面图片、查找回调和同步懒加载。[下一修复版 v2.6.1](https://github.com/zhc9968/ZufyUI/blob/master/TODO.md) 计划在 ZufyUI 中加入自定义等待页、进度、取消和重试。[ZufyApp](https://github.com/zhc9968/ZufyApp) 独立负责应用生命周期、通用资源打包与文件释放。

## 核心能力

> 默认主题为 Fluent Design。以下图片保留了早期命令式 Demo 的实机截图与功能解说。当前默认展厅采用声明式布局，页面组织已有变化。

| 领域 | 已实现能力 |
| --- | --- |
| **渲染与布局** | Direct2D 1.1 + DirectWrite + DirectComposition；Per-Monitor V2 DPI；`ColumnBox` / `RowBox` / `GridLayout`、显式尺寸与 Fill、`ScrollViewer` 滚动链、`PageHost` 转场；**逐元素离屏缓存 + 交换链/DWM 持久合成表面**的双级缓存、PaintPlan 元数据差分、裁剪/矩阵感知脏矩形、无变化跳帧、裁剪感知动画、WARP / GPU 选择与 FrameStats。 |
| **基础与输入控件** | `Label`、`Button`（图标、任意内容、下拉模式）、`TextBox`（选区、剪贴板、撤销、IME、密码、拖放）、`TextEdit`（增量编辑与视口虚拟化）、`ComboBox`、`CheckBox`、`RadioButton`、`ToggleSwitch`、`Slider`、`NumberBox`、`ProgressBar` / `ProgressRing`、`ScrollViewer` / `ScrollBar`。 |
| **容器与浮层** | `Card`、`LayoutHost`、`Page`、`PageHost`、`TabView`、`SplitView`、`Drawer`、`Expander`、`SettingsList`、`Flyout`、`ToolTip` / `RichToolTip`、`Menu`、`MessageBox`、`InfoBar`、`Notification`。 |
| **图像、文本与文档** | `Image` / `ImageManager` 与 WIC 设备缓存；`TextEdit` / `CodeEditor`（增量编辑与视口虚拟化）、`MarkdownView`、`JsonViewer`、`ImageViewer`、`DiagramCanvas`。 |
| **输入、无障碍与调试** | 鼠标 / 键盘 / IME / 拖放输入；UIA 角色与 Pattern；`AutomationId`；调试通道、元素树导出、FrameStats、进程外 `ZufyUIDebugger` 与错误日志。 |
| **工程化** | 单向模块分层、兼容聚合头、CMake `INTERFACE` 目标、5-TU 跨模块链接验证、可选 MSVC C++20 named modules；17 个独立测试模块、共享 PCH、并行测试脚本与文档站生成器。 |

### 渲染架构：双级缓存 × 脏矩形呈现

ZufyUI 没有把所有控件压成一张陈旧的整页纹理，而是在两个粒度协同复用已有结果：

<div class="zf-render-flow">
  <div><strong>控件级缓存</strong><span>静态外观按需进入逐元素离屏位图；软预算与离屏 LRU 控制显存和内存，当前可见工作集不强制淘汰。</span></div>
  <div class="zf-render-arrow" aria-hidden="true">→</div>
  <div><strong>PaintPlan + DamagePlan</strong><span>预遍历记录稳定元素 ID、revision、累计矩阵、裁剪和绘制顺序；内容、尺寸、变换与覆盖关系变化生成旧∪新投影脏区。</span></div>
  <div class="zf-render-arrow" aria-hidden="true">→</div>
  <div><strong>帧级局部 Present</strong><span>交换链与 DWM 合成表面保留上一帧；只清理并重放真实脏区，再通过 <code>Present1</code> 提交脏矩形，无变化时直接跳过。</span></div>
</div>

这套路径不是只覆盖“静态画面”：光标闪烁、IME 组合、输入字符、焦点切换、列表滚动、矩阵转场和持续动画都能在可证明的局部范围内 Present。命中测试、阴影、裁剪、Animated Overlay 或主题切换等无法由 PaintPlan 完整证明的情况仍保守地回到整窗，`RequestFullRedraw()` 保留为强制整窗的逃生舱，调试紫色叠层则如实标出本帧实际更新的区域。

### 主题与 StyleProvider

Light / Dark / HighContrast 与默认 `FluentStyleProvider` 均可通过 `StyleProvider` 在应用、窗口、控件和 part 级覆盖资源、模板与状态；支持渐变、位图、自定义 Brush、三阶段 `PaintOverride`，大表面默认 `surfaceOpacity = 0.40`。右图展示同一 Demo 的全控件页面在 **默认 Fluent Design、厂商渐变与 Gallery Provider** 下实际渲染出的界面。

<p class="zf-feature-shot">
  <img loading="lazy" src="docs/images/promo-theme.zh.png" alt="StyleProvider 已经实际应用到 Gallery 的多种主题渲染">
</p>

### 数据视图与 Flyout 编辑

`ListView`、`TableView`、`TreeView` 支持任意 `UIElement` 内容、按内容自动测量行高/列宽、稳定的固定采样集合，以及带错误文本、占位与显式重试的异步加载；同时保留虚拟化、多选、筛选、排序与按钮模式。用户编辑统一进入独立 Flyout，可替换编辑内容和外观，校验失败保持打开，写回由调用方负责。右图展示分组后的 TableView 操作卡片及实际打开的 Flyout。

<p class="zf-feature-shot">
  <img loading="lazy" src="docs/images/promo-data.zh.png" alt="分组后的 TableView 操作卡片与实际打开的 Flyout 编辑器">
</p>

### 窗口、原生 HWND 与 WebView2

`Window` / `Application` 提供多窗口、模态窗口、自定义标题栏、菜单栏与状态栏；Acrylic / Mica、Per-Monitor V2 DPI、Timer、任务栏、托盘、系统对话框、OLE 拖放、截屏保护与无边框全屏均在库内。`HwndView` 将外部 HWND 作为布局成员，`WebView` 适配器管理真实 WebView2 Controller。右图四张均保留 ZufyUI 的 HwndView 卡片边框、地址框、加载按钮与导航状态，并展示实际打开的 example.com、Bilibili、YouTube 与 Google。

<p class="zf-feature-shot">
  <img loading="lazy" src="docs/images/promo-hwnd.zh.png" alt="HwndView 与真实 WebView2 打开 Bilibili、YouTube 和 Google">
</p>

### 图表与可视化

`BarChart`、`LineChart`、`PieChart` 共用多系列、缩放、平移、Tooltip、图例与主题配色；折线图支持 Bézier 平滑、虚线、标记、面积填充与控件阴影。右图使用 LineChart，并开启平滑曲线、面积填充和阴影。

<p class="zf-feature-shot">
  <img loading="lazy" src="docs/images/promo-charts.zh.png" alt="开启贝塞尔平滑、面积填充和阴影的 LineChart">
</p>

### 两个关键契约

- **Provider 只改“怎么画”**：它可以改变颜色、边框、圆角、渐变、背景图片、模板和绘制过程，但不能接管布局、命中测试、拖拽、滚动、动画时钟、裁剪边界或控件状态机。因此换肤不会连带改变交互语义。
- **外部 HWND 是一等布局成员**：`HwndView` 为外部窗口提供 owned 顶层宿主、`WS_CHILD` 重父化、视口区域裁剪、显隐与销毁同步；`WebView` 适配器封装 Controller 生命周期。其 airspace 与跨进程边界见“已知限制”。

## 体积、内存与实测数据

> [发布复测清单](docs/RELEASE_METRICS.md) 记录本机 Windows 11、MSVC Release x64 的数据。进度环对照图沿用当时的截图。

| 指标 | 当前观测 | 测量口径 |
| --- | --- | --- |
| **默认展厅** | **5,379.5 KiB (5,508,608 bytes)** | 单文件声明式展厅，内含 JSON、PNG、WebView2 Loader 和许可文本。 |
| **按需链接** | Core 36.5 KiB · Data 1,092.0 KiB · All 694.5 KiB · Companion 3,023.0 KiB | 四个 CMake 示例分别引用不同功能。纯头文件库没有固定的链接体积。 |
| **归档命令式示例内存** | 工作集 155.80–168.60 MiB，均值 167.19 MiB | 175% DPI，1750×1225，Acrylic，未打开 WebView2。20 次采样，Private Bytes 均值 184.23 MiB。单文件展厅未测。 |
| **任务管理器旧/新进度环快照** | 旧 `v2.3.8`：DWM GPU **49.9%**、ZufyUI GPU **8.1%**、总 GPU **58%**、DWM 内存 **230.8 MB**、ZufyUI 内存 **144.1 MB**、CPU **1.1% / 0.8%**；新 `v2.4.1`：DWM GPU **12.1%**、ZufyUI GPU **4.9%**、总 GPU **17%**、DWM 内存 **190.2 MB**、ZufyUI 内存 **135.0 MB**、CPU **1.1% / 0.3%** | Windows 11 任务管理器同级进程列稳态实拍：DWM GPU **−75.8%**、总 GPU **−70.7%**、DWM 内存 **−17.6%**；ZufyUI GPU **−39.5%**、内存 **−6.3%**、CPU **−62.5%**。两图均为 1000×700 逻辑窗口、DPI 200%、Acrylic 的进度环页。此前用通用性能计数器把 DWM GPU 采成 73%→72% 与任务管理器进程列口径不一致，该错误结论已撤回。 |

进度环对照记录的是 v2.3.8 和 v2.4.1 在同一台机器上的任务管理器读数，供了解局部呈现的效果。

本机编译基准为 热缓存准备 2556 ms，PCH 单模块 17.341 s，Core 探针 13.519 s，Widgets 聚合探针 18.347 s。

<div class="zf-readme-deep-dives">
  <p><a href="docs/ENGINEERING.md"><strong>工程说明</strong><br><span>目录结构、脚本职责、构建与测试产物</span></a></p>
  <p><a href="docs/RELEASE_METRICS.md"><strong>版本敏感数据</strong><br><span>体积、内存、编译基准与每次发布复测清单</span></a></p>
  <p><a href="CHANGELOG.md"><strong>更新日志</strong><br><span>按版本查看能力、修复与行为变化</span></a></p>
</div>

## 快速开始

### 环境要求

| 项 | 要求 |
| --- | --- |
| 操作系统 | Windows 10 / 11 |
| 编译器 | Visual Studio，C++20 及以上（x64 / x86） |
| Windows SDK | 10.0 及以上 |
| 运行时依赖 | 主库无自有运行时、无第三方运行库；使用标准 MSVC / Windows 系统库 |
| 源文件编码 | `.h/.cpp` 为 UTF-8 with BOM；需要无 BOM 环境时使用 `tools/export_ascii.py` |
| Demo 额外依赖 | 仅 WebView2 示例附带 Microsoft.Web.WebView2 `1.0.3967.48` SDK 与 `WebView2Loader.dll` |

系统库由库内头文件自动链接，包括 `d2d1`、`dwrite`、`d3d11`、`dxgi`、`dcomp`、`dwmapi`、`imm32`、`winmm`、`comctl32`、`shell32`、`ole32`、`shlwapi`、`windowscodecs`、`uiautomationcore` 等。

### 最小窗口

```cpp
#include "ZufyUIWidgets.h"
using namespace ZufyUI;

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    Window win;
    if (!win.Create(1000, 700, L"ZufyUI Demo"))
        return 1;

    auto root = win.GetRootColumnBox();
    root->SetSpacing(10);

    auto row = std::make_shared<RowBox>();
    row->SetSpacing(10);

    auto button = std::make_shared<Button>(L"点我");
    button->Connect(button->Clicked, []() {
        MessageBoxW(nullptr, L"Hello ZufyUI!", L"提示", MB_OK);
    });

    auto toggle = std::make_shared<ToggleSwitch>(false);
    auto state = std::make_shared<Label>(L"开关：关");
    toggle->Connect(toggle->Toggled, [state](bool on) {
        state->SetText(on ? L"开关：开" : L"开关：关");
    });

    row->AddChild(button);
    row->AddChild(toggle);
    row->AddChild(state);
    root->AddChild(row);

    win.Run();
    return 0;
}
```

- **所有权**：控件由 `std::shared_ptr<T>` 持有，父容器保存子元素；事件连接随接收者析构自动断开。
- **尺寸**：布局与绘制坐标均为 DIP；DPI 吸附由框架处理。
- **线程**：窗口与控件只在同一 UI 线程创建和修改；后台线程更新通过 `UIThread` / `QueueToUIThread` 回到 UI 线程。
- **入口**：GUI 程序使用 `wWinMain` + `/SUBSYSTEM:WINDOWS`；使用 `int main()` 时需同步配置入口子系统。

### 构建与运行

打开 `src/ZufyUI.slnx`，选择 **Release | x64**，生成后运行：

```text
build/demo/x64/Release/ZufyUI.exe
# 显式指定入口，开启文件热重载
build/demo/x64/Release/ZufyUI.exe src/ZufyUIDeclarativeDemo/ui/main.zufyui.json
```

构建默认展厅、调试器、设计器并运行完整自测

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64
```

仅构建单文件展厅

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64 -SkipDebugger -SkipDesigner -SkipTests
```

命令式 Demo 已归档。构建时追加 `-IncludeImperativeDemo` 可获得 `archive/ZufyUIImperativeDemo.exe`。

## 架构与工程化

```text
core
 ├─ style / platform / drawing
 ├─ controls
 ├─ data / charts
 └─ services / professional
      └─ dsl（可选语法糖）
```

- **公共入口**：`src/include/` 保留 `ZufyUI.h`、`ZufyUIWidgets.h`、`ZDataViewer.h`、`ZufyUICharts.h`、`ZufyUIWindowTool.h`、`ZufyUIProfessional.h` 等兼容聚合头；真实实现位于 `src/include/ZufyUI/<模块>/`。
- **CMake**：提供 `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All / Resources / Settings / Declarative` 接口目标；无需先构建库文件。
- **可选 named modules**：MSVC 下可通过 `tools/build_modules.ps1` 构建 `ZufyUI.Core / Widgets / Data / Professional` 头单元；默认 header-only 构建不依赖该路线。
- **工程脚本**　`tools/build.ps1` 负责构建和自测，`tools/run_tests.ps1` 并行运行 17 个模块，`tools/check_repo.ps1` 检查源码和文档，`tools/package_demo.ps1` 整理发布资产。
- **目录说明**：完整目录职责、每个脚本参数、构建/测试产物与缓存布局见 [工程、脚本与项目结构](docs/ENGINEERING.md)。

需要无 BOM / 纯 ASCII 源文件时：

```powershell
python tools/export_ascii.py --force
```

输出位于忽略的 `temp/ascii/`，保留运行时字符串转义。

## 质量与验证

v2.6.0 增加了声明式文档、注册表、热重载、资源来源、设置恢复、设计器和调试检查等回归用例。

| 验证项 | 结果 |
| --- | --- |
| `Release / x64` | 17 个模块，23,540 项通过，0 失败。其中资源专项 144 项。 |
| 展厅 | 文件模式校验通过 30 页、1,703 个节点，零诊断。单文件版静态核对 39 项内嵌资源。 |
| 扩展矩阵 | Release / Debug × x64 / x86，每配置 23,540 项，合计 94,160 项通过，0 失败。 |
| 模块与工具 | 四个 CMake 示例、5 个翻译单元链接、x64 Release / Debug 命名模块及 30 项 MCP 测试均通过。 |
| 文档 | 332 个 HTML 页面，内部链接无缺失，双语 API 代码块一致。 |

窗口、跨进程检查和原生 HWND 交互涉及系统接口，因此本次扩展了验证范围。

以上为当前仓库和本机工具链的自动化结果，不等同于所有 GPU、DPI、Windows 版本、输入法、触摸/笔设备和长期运行场景的穷尽验证。

## 已知限制与适用场景

| 更适合 | 不太适合 |
| --- | --- |
| 需要原生 Windows 外观、自绘控件、复杂数据视图或图表的桌面工具 | 需要同时支持 macOS / Linux 的跨平台应用 |
| 需要统一主题、响应式布局或 ViewModel 绑定的桌面工具 | 依赖浏览器 DOM 和 CSS 语义的界面 |
| 希望无框架运行时、无第三方 UI 依赖、直接随源码分发 | 必须依赖旧版 Windows 7 / 8 回退渲染的官方构建 |
| 需要在同一界面嵌入 WebView2、摄像头、第三方 HWND 或进程外窗口 | 需要让外部 HWND 被窗口内任意弹层遮挡，或任意非矩形裁剪 |

### 已知边界

- **平台与工具链**：官方主线面向 Windows 10 / 11 与 C++20 MSVC；Windows 7 / 8 兼容由社区分支单独维护，不属于当前官方主线。
- **线程模型**　窗口、控件与声明式 Runtime 在所属 UI 线程操作。后台任务通过消息队列提交结果。
- **Provider 边界**：`StyleProvider` 负责视觉资源、模板、状态与绘制；它不能替换控件布局、命中、动画状态机、滚动或裁剪逻辑。
- **HwndView / Airspace**：`HwndView` 是 owned 顶层宿主，天然位于 ZufyUI 内容之上，不能被子窗口内的下拉或 Tooltip 覆盖；裁剪使用窗口区域，不是任意 alpha / 路径裁剪。跨进程 `SetParent` 会耦合输入队列，只在确有需要时使用。
- **WebView2**　首次进入原生窗口页才按需释放内嵌 Loader，正常退出时尝试清理。该页面仍需系统安装 WebView2 Runtime。
- **文本与富内容**：`TextEdit` 面向大文本编辑与只读 CodeEditor 场景，提供增量编辑和视口虚拟化，但不是完整富文本排版引擎；Markdown 与代码高亮由独立控件承担。
- **无障碍与验证范围**：核心控件暴露 UIA Pattern，自定义控件或第三方 HWND 仍由对应实现维护自己的无障碍语义；当前自动化矩阵不代表所有硬件与系统组合。

## 版本与发布

> 当前版本：**2.6.0**，唯一版本来源为 `src/include/ZufyUI/core/Foundation.h` 的 `ZufyUI_VERSION_STRING`。完整历史见 [CHANGELOG.md](CHANGELOG.md)。

- **2.6.0**　声明式展厅、组件注册、JSON 查找与热重载、同步懒加载和设置存储。表格和树的最末可见列默认填充剩余空间。
- **2.5.1**：多脏矩形规划、单次几何遮罩重放与多 RECT `Present1`；完整请求、Overlay 退订、交换链基线、缓存与统计恢复收紧；透明容器空白 hover 不再触发整窗。
- **2.5.0**：范围式 `DrawOverlay`、DropDown/Tooltip/复合控件局部 DamagePlan、动画末帧与主题单事务收尾；补齐状态栏真实大表面透明度和数据控件中英文切换；README 首屏改为大号品牌标题。
- **2.4.2**：局部呈现正确性收尾——应用默认策略与面积阈值生效、Present 事务失败后持久整窗恢复、未缓存阴影与自定义自绘边界补齐；状态栏恢复 Fluent 表面透明度，编辑 Flyout 支持中文，README 图片改用 2000×1400 原图。
- **2.4.1**：双级缓存渲染架构再进一步——PaintPlan/DamagePlan、局部脏矩形 Present、无变化跳帧、光标 deadline 与输入/IME/焦点局部更新；Demo 新增默认关闭的真实脏区紫色叠层。
- **2.3.8**：窗口级逐元素渲染缓存预算、离屏 LRU 回收、实时统计与强制裁剪 API；DWM cloak 时暂停帧时钟与动画。
- **2.3.7**：ListView / TableView / TreeView 自动行高与列宽、稳定采样、任意单元格/节点内容、异步失败态与显式重试；修复滚动导致自动列宽与行高抖动。
- **2.3.6**：README / 双语文档门面、真实渲染功能图、体积与内存实测数据、版本敏感发布复测清单及 Gallery 展示整理；无主库运行时 API 变更。
- **2.3.5**：外部 HWND 重父化、尺寸与生命周期修正；真实 WebView2 Demo、`native-hwnd-host` 回归与 `--webview2-smoke`；GitHub Release 自动发布 Demo 包与 SHA256。
- **2.3.4**：`TextEdit` 视口虚拟化与 10 万行压力测试。
- **2.3.3**：`TextEdit` 增量编辑、局部撤销与行布局复用。
- **2.3.2**：离屏缓存剔除、裁剪感知动画、UIA 线程契约与性能诊断。
- **2.3.1**：StyleProvider 缓存正确性、帧率上限与菜单完整量宽。
- **2.3.0**：数据控件 Flyout 编辑与 `ListView` 任意内容；消息循环与跨线程异常边界。
- **2.2.0**：按职责拆分 43 个模块头、CMake 与可选 named modules 工程路线。

GitHub Release 资产包含：

- `ZufyUI-v<version>-win64.exe` 和 `.exe.sha256`，单文件声明式展厅与校验值。
- `ZufyUI-v<version>-win64.zip`，展厅、调试器、设计器、归档命令式示例和配套文件。
- `ZufyUI-v<version>-win64.zip.sha256`：压缩包 SHA256。

## 参与、待办与路线图

- 问题与需求：[GitHub Issues](https://github.com/zhc9968/ZufyUI/issues) · [Gitee Issues](https://gitee.com/zhc9968/ZufyUI/issues)
- 当前未完成与明确延后的项目见 [TODO.md](https://github.com/zhc9968/ZufyUI/blob/master/TODO.md)，包括 `FileExplorer` 独立扩展、属性编辑抽象到所有视图、控件内部 Acrylic 合成与 Markdown 行内代码真实嵌入控件。
- 欢迎提交交叉编译、DPI、输入法、硬件 GPU、WARP 与 Win10 / Win11 实机兼容性反馈；提交时请附版本、系统、DPI、渲染驱动与最小复现。

## 文档

- 文档站：<https://zhc9968.github.io/ZufyUI/>
- 中文 API 参考：<https://zhc9968.github.io/ZufyUI/api/>
- English API Reference：<https://zhc9968.github.io/ZufyUI/en/api/>
- API 源文件：[docs/src/API.md](docs/src/API.md) / [docs/src/API.en.md](docs/src/API.en.md)
- 工程说明：[docs/ENGINEERING.md](docs/ENGINEERING.md) / [docs/ENGINEERING.en.md](docs/ENGINEERING.en.md)
- 版本敏感数据与发布复测：[docs/RELEASE_METRICS.md](docs/RELEASE_METRICS.md) / [docs/RELEASE_METRICS.en.md](docs/RELEASE_METRICS.en.md)
- 性能与调试：`ZufyUIDebugger`、`FrameStats`、调试通道 API 见 API 文档相关章节
- [声明式开发](https://github.com/zhc9968/ZufyUI/blob/master/docs/DECLARATIVE.md) · [设置存储](https://github.com/zhc9968/ZufyUI/blob/master/docs/SETTINGS.md) · [设计器](https://github.com/zhc9968/ZufyUI/blob/master/docs/DESIGNER.md) · [MCP](https://github.com/zhc9968/ZufyUI/blob/master/src/ai/mcp/README.md)

## 第三方代码与致谢

- 感谢 **whrct22（gitee）** 维护的 [ZufyUI 社区分支](https://gitee.com/whrct22/ZufyUI)。v2.6.0 参考了 `21dfaf8` 的 JSON 文档、响应式布局、热重载、设置与设计器工具，适配为独立伴随层。
- **Microsoft WebView2 SDK（仅 Demo）**：Demo 在 `src/demo/third_party/webview2/` 内附带 Microsoft.Web.WebView2 `1.0.3967.48` 的官方 `WebView2.h` 与 x64/x86 `WebView2Loader.dll`；主库头文件、静态/动态用户构建均不依赖该 SDK。来源、版权与许可证见 [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md) 及该目录的 `LICENSE.txt` / `NOTICE.txt`。
- **模块化方向**：v2.2.0 的职责拆分、兼容聚合入口与可选 C++20 modules 评估参考自 **whrct22（gitee）** 维护的 ZufyUI 社区分支（<https://gitee.com/whrct22/ZufyUI>，MIT）。官方版按自身源码手工拆分并重新验证，未引入声明式 UI、StyleManager、ViewModel 或响应式路线；**感谢 whrct22（gitee）的工程分享与贡献。**
- **拖放边界修复**：v2.1.1 的 `IDataObject::SetData` 错误路径 `STGMEDIUM` 释放参考社区 commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`，并整理为函数作用域 RAII 与独立回归断言。
- **v2.1.0 社区能力同步**：Flyout / RichToolTip、HitShape / InputLayers、DataGrid / ViewDataSource、表单/通用/专业控件、DrawSurface / VectorGeometry、SystemTray、PathPicker / FileDropZone 的 API 形状与交互参考并手工适配自 **whrct22（gitee）** 社区分支；官方版保留纯指令式主线与 Provider 架构，未整包导入社区代码。

完整来源、作者、许可证与适配范围见 [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md)。

## 许可证

ZufyUI 原名 `ZUI`，采用 **MIT** 许可证，详见 [LICENSE](https://github.com/zhc9968/ZufyUI/blob/master/LICENSE)。

---

# 工程、脚本与项目结构

> 目标：打开仓库就能判断“源码在哪、产物去哪、缓存能不能删、改完到底跑哪个脚本”。`src/` 与 `docs/` 是权威源；`build/`、`temp/` 都是可重建产物且不入库。

### 目录职责

| 路径 | 作用 | 是否提交 |
|---|---|---|
| `src/include/` | 公共兼容聚合头（`ZufyUI.h`、`ZufyUIWidgets.h`、`ZDataViewer.h`、`ZufyUIWindowTool.h`、`ZufyUIProfessional.h`、`ZufyUIDsl.h` 等）与可选伴随入口 `ZufyUIDeclarative.h`、`ZufyUISettings.h`、`ZufyUIResources.h`；使用库时把此目录加入包含路径 | 是 |
| `src/include/ZufyUI/core/` | 基础类型、信号、样式桥、UIElement、布局、PageHost、菜单、Window、Application；`WindowAccessibility.inl` 是 `Window.h` 自带的 UIA/调试实现续篇 | 是 |
| `src/include/ZufyUI/style/`、`platform/`、`drawing/` | Style；拖放/输入/原生 HWND 宿主；图片、矢量与 DrawSurface（`Drawing` 目标只含低层图片/矢量，`Draw.h` 归 `Controls` 目标） | 是 |
| `src/include/ZufyUI/controls/` | 按控件族拆分的 12 个头：WidgetBase、基础控件、组合开关、输入滚动、导航分栏、抽屉文本设置、菜单面板、Flyout、反馈、日期时间、扩展表单、Icons | 是 |
| `src/include/ZufyUI/data/`、`charts/` | DataEditing、ViewCore、ListView、TableView、TreeView、DataGrid 与 Charts | 是 |
| `src/include/ZufyUI/services/`、`professional/`、`dsl/` | 窗口工具/标题栏/对话框、`SettingsStore.h`、`Resources.h`、专业控件与指令式 DSL | 是 |
| `src/include/ZufyUI/modules/` | 可选 C++20 named modules（`ZufyUI.Core/Widgets/Data/Professional.ixx`）与 `ModuleData.h` 头单元聚合器；默认 header-only 构建不依赖它 | 是 |
| `src/include/ZufyUI/declarative/` | 可选的类型化节点、`Var/Derived`/校验/导出，以及 `runtime/` 下的 `zufyui.ui.v1` 运行时、公开组件注册、Responsive、`ResourceManager` 接入与 `LazyPages` | 是 |
| `src/ZufyUIDeclarativeDemo/` | 默认单文件声明式主展厅：解决方案第一项工程 `ZufyUIDeclarativeDemo.vcxproj`、C++ 宿主、`Gallery.rc`/`GalleryFiles.inc` RCDATA、`ui/main.zufyui.json`、30 个页面模块、令牌与图片资源 | 是 |
| `src/demo/`、`src/ZufyUI.vcxproj` | 已归档的命令式 Demo（仅维护）：`ZufyUI.vcxproj`、`ZufyUI.cpp`、`pch.h/cpp`、`resource.h`、`ZufyUI.rc`、`ZufyUI.ico`、`small.ico` | 是 |
| `src/tests/` | 测试公共设施 `test_pch.h/cpp`、`test_harness.h`，以及 CMake/命名模块冒烟源 | 是 |
| `src/tests/modules/` | 按模块拆分的 17 个完整自测源：core-layout、async、controls、style-safety、signals、flyout、input-controls、data-editing、professional、debugger-inspection、declarative、declarative-registry、declarative-runtime、designer、settings-store、resources 与 uia-threading | 是 |
| `src/tests/multi_tu/` | 五个独立编译单元（core/controls/data/professional/main），只包含各自最小模块头后链接，验证 ODR、内联状态与依赖闭合 | 是 |
| `src/tests/benchmarks/` | 聚焦 Core 与聚合 Widgets 的干净编译探针；仅供 `benchmark_build.ps1` 使用 | 是 |
| `src/ZufyUIDebugger/`、`src/ZufyUIDesigner/` | 官方自绘调试器（UIA + 调试检查通道）与设计器（完整 `zufyui.ui.v1` 工作台、同窗预览）工程与源码 | 是 |
| `src/ai/mcp/` | 标准库 Python 的只读优先 MCP 工作流与设计稿事务实验 | 可选开发工具 |
| `src/ZufyUI.slnx`、`src/ZufyUIDeclarativeDemo/ZufyUIDeclarativeDemo.vcxproj` | MSBuild 解决方案与默认声明式主展厅工程入口（主展厅为解决方案第一项） | 是 |
| `src/CMakeLists.txt`、`src/CMakePresets.json` | CMake 3.28+ 模块化 INTERFACE 目标、四个 smoke（包含 `ZufyUI::Resources`、`ZufyUI::Declarative` 与 `ZufyUI::Settings`） 与可选命名模块构建入口 | 是 |
| `tools/` | 构建、测试、诊断、文档和发布辅助脚本；脚本统一用 `$PSScriptRoot`/相对路径定位仓库 | 是 |
| `docs/src/` | API、附加信息、第三方贡献的 Markdown 源：`API*.md`、`APPENDIX*.md`、`CONTRIBUTORS*.md` | 是 |
| `docs/site/` | 由 `tools/build_docs.py` 生成的正式静态文档站，发布时整体同步到 gh-pages | 是 |
| `docs/snippets/` | 文档代码样例（如最小可运行程序 `minimal.cpp`） | 是 |
| `docs/images/` | README/文档使用的截图素材 | 是 |
| `docs/diagrams/` | 图表/截图源程序与说明 | 是 |
| `docs/dev/` | 历史交接文档与开发经验（`HANDOFF.md`，路径以当前 AGENTS 为准） | 是 |
| `docs/` 根文件 | `site.json` 站点配置、`README.md` 文档入口、`DECLARATIVE.md`、`DESIGNER.md`、`SETTINGS.md`、`pitfalls.md`、`community-feedback.md` 与站点图标 | 是 |
| `build/demo/<平台>/<配置>/` | 默认声明式主展厅产物：`ZufyUI.exe` 单文件；Release 使用静态 CRT，32 个 JSON 与 2 张 PNG 以及按架构选择的 WebView2 Loader 均嵌入 RCDATA，无外置 `ui/` 或主展厅 DLL；Debug 可附 PDB | 否 |
| `build/demo/<平台>/<配置>/archive/` | 仅显式构建的命令式归档产物：`ZufyUIImperativeDemo.exe`、同目录 `WebView2Loader.dll` 及可选 Debug PDB/`SystemDump/` | 否 |
| `build/declarative-demo/<平台>/<配置>/` | 仅为兼容历史本地产物保留，不是当前默认主展厅输出路径 | 否 |
| `build/debugger/<平台>/<配置>/`、`build/designer/<平台>/<配置>/` | Debugger / Designer EXE 及对应 Debug PDB | 否 |
| `build/obj/<项目>/<平台>/<配置>/` | MSBuild 生成的 `.obj/.tlog/.pch` 等中间文件 | 否 |
| `build/cmake/` | CMake 配置/构建目录、`bin/<配置>/` smoke 可执行文件、可选 C++20 modules 的 IFC/OBJ 缓存与编译基准 `benchmarks/latest.json` | 否 |
| `build/tests/bin/<平台>/<配置>/` | 17 个测试模块编译出的独立 EXE（按平台/配置分别输出） | 否 |
| `build/tests/symbols/<平台>/<配置>/` | 测试模块的 Debug PDB（与 EXE 分开放） | 否 |
| `build/tests/logs/<平台>/<配置>/<run-id>/` | 每次运行的逐模块 stdout/stderr 与 `compile/` 编译日志 | 否 |
| `build/tests/results/<平台>/<配置>/` | 每次运行的 `summary.txt`、`latest.txt`、`latest-log.txt` | 否 |
| `build/tests/helpers/` | 多 TU 等测试辅助程序，和主测试 EXE/日志/符号隔离 | 否 |
| `temp/test-cache/<平台>/<配置>/` | 共享测试 PCH、模块 `.obj`、哈希戳，供增量编译复用 | 否 |
| `temp/benchmarks/` | 编译基准的临时 OBJ 与日志 | 否 |
| `temp/ascii/` | `export_ascii.py` 默认生成的纯 ASCII 临时分发副本 | 否 |
| `.github/`、`.gitee/` | GitHub/Gitee 的 Issue/PR 模板、GitHub Actions CI 与 Release Demo 自动上传 workflow | 是 |
| 仓库根文件 | `AGENTS.md` 工程/协作硬规则、`TODO.md` 权威待办、`CHANGELOG*.md`、`README*.md`、`THIRD_PARTY_NOTICES.md`、`LICENSE` | 是 |

`build/` 只允许出现 `cmake/`、`declarative-demo/`、`demo/`、`debugger/`、`designer/`、`obj/`、`tests/` 七个顶层分类；缓存只放 `temp/`。旧实验目录、`final*`、`provider-test*`、源码和散落日志不进入 `build/`，`tools/check_repo.ps1` 会拦截违规顶层条目。

### 模块分层与兼容路线

默认构建仍是纯 header-only：旧聚合头继续作为兼容入口，所有既有 `#include`、签名、信号与默认 Fluent 行为不变。内部实现按依赖单向分层，`tools/check_modules.py` 会拒绝未分类头、向上依赖、兼容头反向包含、循环与缺失的命名模块接口：

| 层 | 目录 | 规则 |
|---|---|---|
| L0 | `core/`、`style/`、启动所需的 `FrameClock.h`/`Acrylic.h` | 不依赖控件或高层服务；UIA/调试桥属于 Window 核心契约 |
| L1 | `platform/`、`drawing/Images.h`、`drawing/Vector.h` | 依赖 L0 |
| L2 | `controls/`（含 `drawing/Draw.h`） | 依赖 L0-L1；每个控件族按实际使用包含下层头 |
| L3 | `data/`、`charts/` | 依赖 L0-L2 |
| L4 | `services/`、`professional/` | 依赖 L0-L3 |
| L5 | `dsl/` | 只提供指令式语法糖，依赖 L0-L4 |

CMake 对应提供 `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All`，以及独立的伴随目标 `ZufyUI::Settings`、`ZufyUI::Resources`、`ZufyUI::Declarative`。`ZufyUI::All` 仍是指令式聚合，不强制链接可选伴随层；`Declarative` 公开依赖 `All` 与 `Resources`，`Settings` 与核心互不反向依赖。CMake 同时生成四个 smoke：Core、Data、All 与 Companion（Companion 同时链接 Declarative 与 Settings）。可选 C++20 路线由 `src/include/ZufyUI/modules/*.ixx` 导出 `ZufyUI.Core / Widgets / Data / Professional`；Windows SDK 的 WRL inline static 由独立 bridge TU 补齐，`d2d1helper.h` 的内部链接常量由导入方普通包含处理，不强迫默认用户切换构建方式。

### 所有脚本与工具

| 文件 | 作用 |
|---|---|
| `tools/build.ps1` | 一键工程入口：默认构建声明式主展厅 → Debugger → Designer → 调用测试脚本；加 `-IncludeImperativeDemo` 才额外构建命令式归档，`-SkipDeclarativeDemo` 可跳过主展厅。另支持 `-Configuration Release/Debug`、`-Platform x64/x86`、`-SkipDebugger`、`-SkipDesigner`、`-SkipTests`、`-ForceTestRebuild`；仅按调用者显式指定的 `-KillProcesses` 列表停止进程，不默认结束任何同名进程 |
| `tools/run_tests.ps1` | 多模块测试构建与运行器：共享 PCH 缓存、按模块增量编译、并行运行、失败隔离、日志/结果保留；支持 `-Suite`、`-ListSuites`、`-BuildOnly`、`-ForceRebuild`、`-MaxParallel`、`-BuildParallel` |
| `tools/check_repo.ps1` | 发布/提交前质量门禁：API 中英代码块 parity、BOM、目录布局、`build` 卫生、PowerShell ASCII/语法、Python 语法、diff 空白、`docs/site` 内部链接扫描；可加 `-SkipDocs` 快跑 |
| `tools/check_modules.py` | 静态校验 45 个模块头/续篇的归属层、引用目标、向上依赖、循环和可选 `.ixx` 接口声明；由 `check_repo.ps1` 调用 |
| `tools/clean_build.ps1` | 安全清理 `build/`（加 `-IncludeTemp` 同时清理 `temp/`）：确认进程未占用并校验删除路径均在目标目录内 |
| `tools/ensure_bom.ps1` | 给缺 BOM 且含非 ASCII 的 C++/PowerShell 源码补 UTF-8 BOM；`-Check` 只检查不写入，`-Root` 可指定根目录 |
| `tools/configure_dumps.ps1` | 管理员 PowerShell 下把 WER `LocalDumps\ZufyUI.exe` 的 `DumpFolder` 指到 `build/demo/<平台>/<配置>/SystemDump/`，保留既有 DumpCount/DumpType；非管理员会提示目标路径并退出 2 |
| `tools/vs_tools.ps1` | 供其他脚本 dot-source 的 VS 工具链定位函数：通过 vswhere / `VSINSTALLDIR` 解析 VS、MSBuild、CMake 与 `vcvars*.bat`，不写死安装路径 |
| `tools/run_multi_tu_test.ps1` | 无共享 PCH 地并行编译 5 个独立 TU，按 core/controls/data/professional 边界链接并运行 ODR/依赖闭合冒烟 |
| `tools/build_modules.ps1` | 可选 MSVC C++20 named modules：编译/缓存 header units 与四个模块 IFC，编译 WRL bridge，构建并运行 `module_smoke.exe`；支持 `-ForceRebuild` 与 x64/x86、Release/Debug |
| `tools/benchmark_build.ps1` | 记录热缓存测试准备、PCH 下单模块编译、干净 Core 探针与聚合 Widgets 探针耗时，输出 `build/cmake/benchmarks/latest.json` |
| `tools/build_docs.py` | 文档站包装器：读取 `src/include/ZufyUI/core/Foundation.h` 版本、选 `docs/site.json`、调用通用 md2html，并固定输出到 `docs/site/`；支持 `--lang zh/en/both` |
| `tools/package_demo.ps1` | 整理 `Release | x64` 发布物并生成 SHA256：直接发布单个主展厅 `ZufyUI.exe` 与校验文件，另生成工具合集 ZIP 与校验文件。ZIP 根目录含同一单文件 `ZufyUI.exe`（无外置 `ui/`，主展厅不再需要外置 Loader）、`ZufyUIDebugger.exe`、`ZufyUIDesigner.exe`、兼容用 `ZufyUIImperativeDemo.exe` 及其同目录 `WebView2Loader.dll`，以及 README、LICENSE、第三方声明与 WebView2 许可证；由 GitHub Release workflow 调用 |
| `tools/build_readme_media.py` | 从真实 ZufyUI 截图合成中英文 README 功能图（外部背景、技术排版、说明、圆角框与阴影），要求 Python 3.10+、Pillow 与系统字体；不重画控件或伪造界面状态 |
| `tools/capture_native_window.ps1` | 按进程名捕获真实顶层窗口到图片，供 README/文档截图使用；支持指定输出路径与目标进程 |
| `tools/check_api_parity.py` | 校验 `docs/src/API.md` 与 `API.en.md` 各章节代码块的方法集合与行数一致 |
| `tools/export_ascii.py` | 生成纯 ASCII、无 BOM 的临时源码/文档导出（默认 `temp/ascii/`）；保留字符串转义并输出 `EXPORT_REPORT.txt` |
| `tools/make_icon.py` | 生成 `docs/icon.{png,ico,svg}` 与 `src/demo/{ZufyUI.ico,small.ico}` 草稿图标 |
| `tools/colorscan.py` | 扫描硬编码主题色分布，辅助审查颜色 token 覆盖 |
| `tools/ascii_map.json` | `export_ascii.py` 使用的中文字符串/字体名替换映射 |
| `tools/color_inventory.md` | 历史硬编码颜色审计快照（只读参考，不参与运行时） |

### 常用工程命令

```powershell
# 默认构建：声明式主展厅 + Debugger + Designer + 完整测试（Release x64）
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64

# 额外构建命令式归档 Demo（输出到 build/demo/<平台>/<配置>/archive/）
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64 -IncludeImperativeDemo

# 校验默认主展厅，不显示主窗口。示例使用绝对路径，方便定位报告
.\build\demo\x64\Release\ZufyUI.exe --validate --report C:\project\ZufyUI\build\declarative-validate.txt

# 显式入口：仅此模式从磁盘读取模块并启用 Watch；默认不带路径时读取内嵌 RCDATA
.\build\demo\x64\Release\ZufyUI.exe C:\project\ZufyUI\src\ZufyUIDeclarativeDemo\ui\main.zufyui.json

# 只跑某个 suite；脚本只启动匹配模块（资源、设计器、设置示例）
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite resources
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite designer
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite settings

# 生成 x64 发布附件（先按上面的 -IncludeImperativeDemo 命令构建）
powershell -ExecutionPolicy Bypass -File tools/package_demo.ps1 -Tag v2.6.0

# 列出全部 suite / 只编译不运行
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -ListSuites
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -BuildOnly

# 提交前快速门禁 / 彻底清理构建与缓存
powershell -ExecutionPolicy Bypass -File tools/check_repo.ps1 -SkipDocs
powershell -ExecutionPolicy Bypass -File tools/clean_build.ps1 -IncludeTemp

# CMake 目标与 smoke（使用 Visual Studio 生成器；也可通过 CMakePresets）
cmake -S src -B build/cmake/local-x64 -A x64
cmake --build build/cmake/local-x64 --config Release --parallel
.\build\cmake\bin\Release\zufyui_cmake_core_smoke.exe
.\build\cmake\bin\Release\zufyui_cmake_data_smoke.exe
.\build\cmake\bin\Release\zufyui_cmake_smoke.exe
.\build\cmake\bin\Release\zufyui_cmake_companion_smoke.exe

# 多 TU 边界验证 / 可选 C++20 named modules / 编译基准
powershell -ExecutionPolicy Bypass -File tools/run_multi_tu_test.ps1 -Platform x64 -Configuration Release
powershell -ExecutionPolicy Bypass -File tools/build_modules.ps1 -Platform x64 -Configuration Release
powershell -ExecutionPolicy Bypass -File tools/benchmark_build.ps1 -Platform x64 -Configuration Release

# 重新生成文档站（固定写回 docs/site）
python tools/build_docs.py --out-dir docs/site --md2html ..\md2html\zufydocs.py
```

---

# 版本敏感数据与发布复测清单

> 本文记录会随实现、优化、工具链和文档规模变化的数据。它不是“永远不变的规格”，而是每次版本更新必须重新测量的发布基线。README 中可以引用这些数字，但发布前必须以本版本的实测结果为准，同时更新中英文版本。

## 当前基线：v2.6.0

> v2.6.0 默认展厅改用声明式 JSON。构建环境为 Windows 11 26300、Visual Studio 18、MSVC、Windows SDK 10.0.26100.0。新增跨进程检查、原生 HWND 和 WebView2 加载路径，覆盖 x64 / x86 和 Release / Debug。

| 项目 | 当前记录 | 口径与说明 | 主要位置 |
| --- | --- | --- | --- |
| 当前版本号 | **2.6.0** | 唯一来源是 `src/include/ZufyUI/core/Foundation.h` 的 `ZufyUI_VERSION_STRING`。 | 中英文 README、CHANGELOG、文档站 |
| 声明式展厅 | 5,379.5 KiB (5,508,608 bytes) | 本机 Release x64 单文件，静态 CRT。GitHub 在 Windows runner 重新编译，字节数以对应的发布附件为准。 | ZufyUI.exe |
| 按需链接探针 | Core 36.5 KiB · Data 1,092.0 KiB · All 694.5 KiB · Companion 3,023.0 KiB | 四个 CMake 目标已分别编译并运行。 | CMake |
| WebView2Loader.dll | 159,112 bytes | 已计入单文件展厅。工具合集保留副本供归档示例使用，WebView2 Runtime 由系统提供。 | WebView2 SDK |
| 归档示例内存 | 工作集 155.80–168.60 MiB，均值 167.19 MiB。Private Bytes 均值 184.23 MiB。 | 命令式示例，Release x64，1000×700 DIP，175% DPI，1750×1225 像素，Acrylic，未打开 WebView2。启动 8 秒后每 0.75 秒采主进程，共 20 次。单文件版交由用户验收，未测内存。 | README |
| 任务管理器旧/新进度环实拍 | 旧 v2.3.8：DWM GPU **49.9%**、ZufyUI GPU **8.1%**、总 GPU **58%**、DWM 内存 **230.8 MB**、ZufyUI 内存 **144.1 MB**；新 v2.4.1：DWM GPU **12.1%**、ZufyUI GPU **4.9%**、总 GPU **17%**、DWM 内存 **190.2 MB**、ZufyUI 内存 **135.0 MB** | v2.4.1 建立当前局部呈现主路径时的 Windows 11 任务管理器同级进程列稳态实拍，同一进度环页、1000×700@200% Acrylic：DWM GPU **−75.8%**、总 GPU **−70.7%**、DWM 内存 **−17.6%**；ZufyUI GPU **−39.5%**、内存 **−6.3%**、CPU **0.8%→0.3%**。v2.5.1 延续该主路径并补齐多矩形/悬停范围，不重复宣称新的 GPU 降幅。 | README、本文、发布报告、用户现场截图 |
| 完整自测 | Release / Debug × x64 / x86，每配置 23,540 项，合计 94,160 项通过，0 失败。 | 每配置 17 个测试模块，资源专项 144 项。 | `build/tests/results/` |
| 专项验证 | 文件模式 30 页、1,703 节点、零诊断。单文件版静态核对 39 项 RCDATA。 | 五个翻译单元链接（x64 Release / Debug，x86 Release），x64 Release / Debug 命名模块，MCP 30 项通过。 | MSVC / Python |
| 编译基准 | 热缓存准备 2556 ms，PCH 单模块 17.341 s，Core 探针 13.519 s，Widgets 聚合探针 18.347 s | 2027-01-02 22:19 本地时间，MSVC x64 Release，与其他架构构建并行。仅供本机参考。 | `build/cmake/benchmarks/latest.json` |
| 文档站 | 332 个 HTML 页面 | 内部链接无缺失，双语 API 代码块一致。 | `tools/check_repo.ps1` |
| 功能截图 | 保留命令式展厅原图和解说。 | 截图用于说明主题、数据、窗口与图表。v2.6.0 的默认声明式页面布局有变化。 | `docs/images/` |
| 平台、依赖与边界 | Windows 10 / 11、C++20 MSVC；WebView2 仅 Demo | 新增平台回退、改变依赖、取消或增加重要限制时必须同步修改。 | README、API、已知限制 |

## 每次版本更新必须复测的项目

- [ ] **版本号和发布日期相关描述**：确认 README、CHANGELOG、API、文档站全部指向本版本。
- [ ] **Demo `Release / x64` 二进制大小**：重新构建后按字节读取 `ZufyUI.exe`；Windows 资源管理器口径用 KiB，同时保留字节数，避免 KB / KiB 混用。
- [ ] **可选外部 DLL 大小与 LICENSE**：升级 WebView2 SDK、Loader 或打包内容时更新大小、版本与第三方声明。
- [ ] **Demo 内存区间**：按同一场景采样并注明操作系统、配置、窗口像素、DPI、背景材质、是否加载 WebView2、采样指标和持续时间。如果范围变化，同时说明优化或回归原因。
- [ ] **编译性能**：运行 `tools/benchmark_build.ps1 -Platform x64 -Configuration Release`，记录本次 `latest.json`；不得复制旧版本数字。
- [ ] **测试规模与结果**：从本版本测试日志读取模块数、断言总数、失败数和扩展矩阵触发原因；只编译而未运行时必须明确写“仅编译”。
- [ ] **链接探针大小**：修改模块边界、聚合头或 CMake target 后重测 Core / All smoke；未重建时不要把旧探针写成当前值。
- [ ] **文档站页面数与链接扫描**：重建 `docs/site/` 后运行完整 `tools/check_repo.ps1`，同步中英文 README 与本清单中的页面数字。
- [ ] **截图、示例覆盖和措辞**：检查 Demo 是否新增/删减公开控件，更新功能图、alt 文本、API 覆盖描述和已知限制；删除不再存在的旧图。
- [ ] **第三方参考与许可证**：本版本若参考社区分支或更新第三方 SDK，同步 `THIRD_PARTY_NOTICES.md`、README 与文档站“第三方贡献”。

## 测量与记录规范

1. **二进制大小**：报告 `bytes` 与 `KiB`，注明平台、架构、配置、编译器和是否包含 Debug Symbols。默认比较发布用 `Release / x64` 的优化后 EXE，不用 PDB 或中间 OBJ。
2. **内存**：明确是主进程工作集、Private Bytes 还是 Commit Size，三者不可混写。外部 WebView2、Shell 或第三方进程单独统计。不得把某次峰值当作平均值。
3. **编译性能**：注明热缓存或冷启动、探针名称、工具链版本与本机环境；单次本机数据只用于纵向回归。
4. **体积结论**：ZufyUI 是 header-only，没有固定库文件体积。必须同时说明“按需链接范围”和“接近全量 Demo 上界”，避免把单个程序大小说成所有应用固定开销。
5. **过期处理**：若本版本未重新测量某项，应在发布报告里写“沿用上一版本基线，未复测”或直接省略，不能伪装成本版本实测。

## 发布报告最小字段

```text
ZufyUI version:
OS / build:
Compiler / SDK:
Configuration / architecture:
Demo EXE bytes / KiB:
Optional DLL sizes:
Memory metric / range / workload / window / DPI / backdrop:
Benchmark timestamp / results:
Test run id / modules / assertions / failures:
Extended matrix trigger and results:
Documentation pages / broken links:
Screenshots and README claims refreshed: yes/no + note
```

只要上表中的任一项发生改变，就同步更新本文件、`docs/RELEASE_METRICS.en.md`、中英文 README，并重新生成 `docs/site/`。

---

# 更新日志（CHANGELOG）

> 完整历史与逐项说明。README 只保留简略版本历史。

> 当前版本：**2.6.0**（以 `src/include/ZufyUI/core/Foundation.h` 的 `ZufyUI_VERSION_STRING` 为准；本日志与 API 文档顶部版本号均以该宏为单一来源）。

### 2027-01-02 — 声明式伴随层、官方声明式工具与工程链扩展（v2.6.0）
- **声明式伴随层正式落地**：新增可选、纯头文件、C++20 的 `ZufyUIDeclarative.h`（命名空间 `ZufyUI::decl`），包含类型化 `Node` / `Value` / `Props` / `Var` / `Derived` / `mount` / 校验与确定性导出，以及直接加载 `zufyui.ui.v1` 的 `Runtime`。声明层不进入 `ZufyUI.h`、`Window`、`UIElement`、样式 Provider、测量、布局、绘制或命中路径；节点只通过公开 setter、子节点 API 与信号降为官方控件。
- **公开组件注册与 JSON 运行时**：`ComponentRegistry` 统一登记 86 个官方内置组件与第三方组件；`RegisterComponent<T>()` 支持属性适配器、事件、子节点策略、复合水合、挂载/卸载生命周期与 RAII 作用域覆盖。Runtime 支持键控复用、`ViewModel` 单/双向绑定、命令与结构化 `EventContext`、覆盖布局/输入/数据/图表/日期/窗口等公开属性面、Responsive 断点/flex/grid/锚点/相对定位、模块 `include`、组件模板、令牌主题与外部文件。
- **热重载、Watch 所有权与失败回滚**：`Watch` 覆盖入口、include/component、tokens/materials、图片与缺失覆盖探针，采用稳定快照确认、时间戳/大小快速路径、周期内容复核与资源版本；内置控件先做脱离窗口的影子验证，第三方 setter/reset/attach 在提交阶段失败时回滚到最近成功文档并恢复绑定。窗口块按字段差异重载，资产变化刷新复用的 `Label` / `ImageViewer`，`Load` 或跨入口 `LoadFile` 会释放旧 Watch；Tab/Nav 结构编辑保留无显式覆盖时的选择，迟到注册命令会刷新 `D_UNBOUND_COMMAND`。
- **JSON 查找器、文件/内存混合来源与同步懒加载**：新增可单独包含的 `ZufyUIResources.h` / `ResourceManager`，统一目录根、搜索路径、`@alias` 挂载、嵌入表、内存 `PutText/PutBytes/MountMemory`、`SetFileResolver` 与 `OnResourceMissing` 回调；全局及按名称/`**` 的 `FileOnly / EmbeddedOnly / FileFirst / EmbeddedFirst / MountOrder` 策略控制覆盖优先级，并提供版本、缓存预算、命中/读取/失败统计、预加载与回收。`Runtime::Resources()` / `SetResources()` 用于多文档共享来源，`ResourceDigests()` 暴露已提交依赖摘要。`LazyPages` 为每个路由创建独立 Runtime、ID 与 ViewModel，支持同步 `Navigate`、最近使用缓存上限、`Cache / ReleaseOnLeave` 与活动页 Watch；打包、落盘和 DLL 分发不在 UI 库内。
- **SettingsStore**：新增 header-only、核心无关的 `ZufyUISettings.h` / `Services/SettingsStore.h`。提供严格类型化标量、确定性 UTF-8 JSON、可注入 `SettingsBackend`、`MemorySettingsBackend` 与原子 `FileSettingsBackend`、主/备轮换、损坏隔离与 `.bak` 回退、schema 迁移回滚及不触碰窗口/主题的普通数据布局快照；失败加载不修改内存或 revision。
- **声明式组件展厅升级为默认单文件 Demo**：`src/ZufyUIDeclarativeDemo/ZufyUIDeclarativeDemo.vcxproj` 成为解决方案第一项，默认输出 `build/demo/<平台>/<配置>/ZufyUI.exe`。Release 链接静态 CRT，`Gallery.rc` / `GalleryFiles.inc` 以 RCDATA 内嵌 32 个 JSON、2 张 PNG 和按目标架构选择的 `WebView2Loader.dll`；默认无参启动直接从内嵌资源加载，不写盘释放页面资源，不自动探测源码路径，也不启用文件 Watch。只有显式传入入口文件路径时才按文件来源读取并以 `Watch` 热重载。入口与 30 个页面含侧栏搜索/分组导航、页面转场、自定义标题栏、主题 Provider、官方 FileDialog / 拖放 / Flyout / 日期时间 / 图表 / 数据视图 / 原生 HWND 与 WebView2；首次进入“原生窗口”页才创建 WebView2 宿主，按架构将内嵌 Loader 写入本用户 `LocalAppData` 下的 GUID 独占子目录，逐字节校验后加载，正常退出时尝试清理，WebView2 Runtime 仍须系统安装。其余宿主能力、WARP/GPU 重启切换与跨进程 `--outproc` HwndView 保持可用；宿主边界与 30 页结构均有文档说明。`tools/build.ps1` 默认构建主展厅、Debugger、Designer 与测试，`-SkipDeclarativeDemo` 可跳过主展厅；无窗口校验使用 `ZufyUI.exe --validate --report <绝对路径>`。
- **命令式 Demo 归档与发布布局**：原 `src/ZufyUI.vcxproj` / `src/demo/` 作为归档保留，只有 `tools/build.ps1 -IncludeImperativeDemo` 才额外生成 `build/demo/<平台>/<配置>/archive/ZufyUIImperativeDemo.exe` 与同目录 `WebView2Loader.dll`；`build/declarative-demo/` 仅兼容历史本地产物。发布直接附单文件主展厅 `ZufyUI.exe` 与 SHA256，另附工具合集 ZIP 与 SHA256：ZIP 根目录包含同一单文件 `ZufyUI.exe`（无外置 `ui/`，主展厅无需外置 Loader）、`ZufyUIDebugger.exe`、`ZufyUIDesigner.exe`、兼容用 `ZufyUIImperativeDemo.exe` 及其 `WebView2Loader.dll` 等原有文件，不再把旧命令式程序作为默认 `ZufyUI.exe`。`tools/build.ps1` 只按调用者显式指定的 `-KillProcesses` 停止进程。单文件内嵌与按需 Loader 是 Demo 私有示例，没有通用打包器或 DLL 分发接口进入 UI 核心。
- **官方设计器重建**：新增 `src/ZufyUIDesigner/`（`build/designer/x64/Release/ZufyUIDesigner.exe`），以完整 `zufyui.ui.v1` JSON 为唯一文档模型，组件库直接消费运行时清单，支持层级/属性/原始 JSON 检查、类型化约束、合并撤销、原子保存、外部 Hot reload 与 Runtime C++ 导出。预览由 `Runtime(window, LayoutHost&)` 直接挂入主窗 `PreviewDock`，在 390×720 / 720×700 / 960×680 视口真实响应式重排，不创建嵌套预览 Window 或第二张 DirectComposition 表面。
- **调试器只读检查**：`Window::QueryInspection` 新增按目标窗口返回的只读命令 24–29；官方调试器增加总览、最后帧损伤/PaintPlan、缓存、主题、Overlay/Tooltip/Focus 与进程窗口清单页面，并扩展快照格式、回复魔数/长度校验、超时与错误区分、排除自身进程；持久化/视觉项不可用或规范不允许时仍由 Runtime 诊断明确降级或拒绝。
- **MCP 实验服务**：新增 `src/ai/mcp/` 标准库 Python 本地 stdio JSON-RPC 2.0 实验服务，默认只读，支持调试器快照/工作区输入、可信进程快照桥接，以及设计稿读取、校验、SVG 预览、JSON/C++ 导出、候选预检、显式确认提交与按收据撤销；不联网、不自动发现进程、不是 C++ 主库依赖。
- **数据与表单修正**：`TableView`、仅继承 `TableView` 的 `DataGrid` 与独立的 `TreeView` 统一 `SetStretchLastColumn / GetStretchLastColumn`；补宽只影响显示宽度与命中，`GetColumnWidth` 保留配置/自动测量值，滚动范围按未拉伸宽度计算，隐藏末列自动改由前一个可见列吸收剩余宽度，列拖拽边界只遍历可见列。同步修复 Provider 内容释放/父级回收、富单元格替换、纯文本覆盖、文本色缓存、行高/列宽有效宽度与隐藏表头滚动几何；`SearchBox` 在有限宽度下压缩输入区以保持提交/清除按钮在 bounds 内，并补充 `SetPlaceholder / GetPlaceholder`。
- **ZufyApp 独立路线**：应用框架 [ZufyApp](https://github.com/zhc9968/ZufyApp) 是独立规划仓库，负责建立工程到发布应用的流程、通用资源/虚拟文件系统、打包器、外部文件落盘和 DLL 管理；这些职责不进入 ZufyUI 的 UI 核心或声明式层。ZufyUI 保留 JSON、页面图片、可选文件/内存同步读取、查找回调与 `LazyPages`，只取头文件或只使用伴随层的用户不受影响；详见 `app_todo.md`。
- **社区参考与致谢**：感谢 **whrct22（gitee）** 维护的 [ZufyUI 社区分支](https://gitee.com/whrct22/ZufyUI)（MIT，本次对照提交 `21dfaf833366f95c8a86f5a3da127eeb2be49b2e`）。官方版参考并手工适配了社区 `zufyui.ui.v1` 文档与模块、响应式布局、ViewModel 绑定、命令与热重载，以及设计器编辑预览、检查工具、MCP 工作流和 Settings 可注入后端/备份迁移/布局快照的设计；适配范围限于可选伴随层与独立工具，未整包引入社区工程，控件实例、布局挂载、绘制与事件始终使用官方 C++ API。
- **发布验证**　x64 / x86 × Release / Debug 四个配置各执行 17 个模块，合计 94,160 项通过，零失败。每个配置包含 144 项资源检查。四个 CMake 示例、多文件链接、命名模块和 30 项 MCP 测试通过。展厅验证覆盖文件模式，单文件版逐字节核对了 39 项内嵌资源。

### 2027-01-01 — 多脏矩形局部呈现落地与透明容器 hover 整窗回归修复（v2.5.1）
- **多脏矩形真正进入呈现路径**：`PresentDamagePolicy::maxDirtyRects` 默认提升为 `4` 并实际生效。PaintPlan diff、`RequestRepaint(Rect)`、`RequestPresentDamage(Rect)`、焦点、Tooltip 与 `DrawOverlay` 的多范围声明保留为独立候选；候选转物理像素并外扩 1px 抗锯齿保护，重叠范围合并，超限时按包含后续相交吸收的最终增面积合并，最多 64 个候选执行详细搜索，更大集合保守折叠为包围矩形。
- **一次遮罩重放与一次多 RECT Present**：单矩形继续使用轴裁剪；多矩形逐块恢复背景后，用单个 `WINDING` 路径几何遮罩重放完整场景一次，`RenderContent()` 与 `DrawOverlay()` 仍每帧各调用一次，再由一次 `Present1` 提交全部物理 RECT。`fullRepaintAreaRatio` 改按最终规划矩形（包含必要过绘）的总面积判断，紫色叠层也分别标记真实矩形。
- **呈现事务和缓存正确性收紧**：同帧已挂起的整元素重绘不再被后来的局部 hint 缩小；无界 Overlay 退订或变为有界时先整窗清除未知旧像素；主帧绘制前恢复 `Identity / DIPS / SOURCE_OVER`；缓存重建前失效，`EndDraw` 失败时退回直接绘制；交换链创建、Resize、Present 失败和设备重建后重新建立完整帧基线，Resize 失败可在安全时机重试且新后缓冲必须匹配客户区物理尺寸。`framesFull / framesPartialAccepted / dirtyRectsSubmitted / pixelsDeclaredDirty / pixelsComposed` 只在成功呈现后累计。
- **透明容器 hover 不再放大为整窗**：`Label`、`Layout`、`LayoutHost`、`PageHost` 与 `ScrollViewer` 默认没有根级 hover 外观，新增 `HoverPaintRequiresProvider()` 让基类只在显式窗口/应用 `StyleProvider` 可能定制根 hover 时重绘。修复窗口属性页中指针进入导航栏与内容之间空白视口、触发约 60% 面积回退的问题；`Button`、`Card`、`ScrollBar`、`Slider` 等真实 hover 状态机保持原路径，并删除 `ScrollViewer` 向内容根伪造的 `OnMouseLeave` 和重复 `OnMouseMove` 转发。
- **发布验证**：最终 `Release | x64` 重新构建 Demo、`ZufyUIDebugger` 并通过 10 个模块 **17,685 项 / 0 失败**；`Release/Debug × x64/x86` 四配置均为 **17,685 项 / 0 失败**，合计 **70,740 项**（扩展矩阵用于覆盖 Direct2D 几何遮罩、DXGI 多 RECT Present、交换链 Resize 与 hover 消息路由）。CMake Core/Data/All smoke、5-TU multi-TU 与 x64 Release C++20 named modules 全部通过。Demo `ZufyUI.exe` **4,091.0 KiB（4,189,184 bytes）**；默认首页 20 次采样 Working Set **147.76–152.43 MB**、均值 **151.73 MB**，Private Bytes 均值 **178.70 MB**。编译基准：热测试缓存准备 **671 ms**、PCH 单模块 **11.550 s**、干净 Core **13.502 s**、聚合 Widgets **19.191 s**（Core 聚焦包含耗时降低 **29.6%**）。文档站 **328 个 HTML 页面**、0 个内部链接缺失。

### 2027-01-01 — 范围式 Overlay、精确 DamagePlan 与全库局部呈现收尾（v2.5.0）
- **范围式全局 Overlay API**：`UIZSignals::DrawOverlay` 改为 `OverlaySignal`，范围回调收到 `OverlayDrawScope`，通过 `DeclareDamage / DeclareNoDamage / DeclareFullWindow` 声明覆盖区域；窗口先以 `rt == nullptr` 做 DamagePlan 预检，再正式绘制。旧两参数订阅、遗漏声明和范围不足仍保守回退整窗；`ConnectionOwner::Connect`、自由 `Connect` 与 `ConnectWeak` 均可连接新信号。
- **DropDown / Tooltip 不再封锁局部呈现**：内置 ComboBox 下拉面板及阴影接入同一个 Overlay 范围接口；Tooltip 复用同一套圆角几何计算，把旧范围 ∪ 新范围纳入 DamagePlan。已经通过范围证明安全的 `PartialWhenSafe` 与 `SkipUnchanged` 不再因为“存在 Overlay / Tooltip”而整窗。
- **复合控件与动画末帧精确化**：新增公开 `UIElement::RequestRepaint(Rect)`；ListView/TableView/TreeView、TabView、SplitView、MenuBar、SettingsList 与 ScrollBar 的行、单元格、页签、分隔条、滚动条变化只提交对应局部范围，相关容器根不再把内部条目悬停伪装成整控件 `Hover`。活跃动画集合只登记最末端实际活动元素，不再把根容器带进最终补绘集合。
- **主题切换单事务**：主题应用现在只产生一次必要的整窗提交；主题套用期间逐元素 setter 不再排队后续整窗。桌面背景、文字、缓存和 Provider 全部重套完成后，下一帧即恢复局部呈现。
- **状态栏透明度真正进入绘制路径**：修复 v2.4.2 文档已说明但 `StatusBar::Draw()` 漏乘透明度的问题；背景现在实际使用 `Fluent background × Opacity × SurfaceOpacity`。新增离屏 WIC 像素回归，默认 0.40 时要求 Alpha 约 102，既非不透明 255 也非全透明 0。
- **数据控件本地化补齐**：ListView 编辑标题改为 `Edit item / 编辑条目`，TreeView 默认首列跟随 `DataEditController::SetLanguage()` 切换，DataGrid 的数据源/列/校验/只读/提交错误与异步加载兜底错误也使用同一语言状态。
- **README 首屏调整**：品牌名 `ZufyUI` 放大并成为主视觉；删除旧副标题，把“把别人不敢想的，做成几个头文件。”移到原副标题位置，中文与英文 README 同步。
- **发布验证**：`Release/Debug × x64/x86` 四配置均重新构建 Demo、ZufyUIDebugger 并通过 10 个模块每配置 **17,606 项 / 0 失败**（四配置合计 **70,424 项**）；`--verify-lazy-pages` 30/30 页通过，`--resource-audit` 完成 30 页采样。CMake Core/Data/All smoke、5-TU multi-TU 与 x64 Release C++20 named modules 全部通过。Demo `ZufyUI.exe` **4,074.5 KiB（4,172,288 bytes）**；默认首页 20 次采样 Working Set 151.64–156.32 MB、均值 154.67 MB，Private Bytes 均值 178.44 MB。编译基准：热缓存准备 613 ms、PCH 单模块 12.339 s、干净 Core 12.433 s、聚合 Widgets 18.189 s（Core 聚焦包含耗时降低 31.6%）。文档站 328 个 HTML 页面、0 个内部链接缺失。

### 2027-01-01 — 局部呈现收尾、状态栏材质与编辑本地化（v2.4.2）
- **Present 策略真正生效**：应用默认的 `PartialWhenSafe / SkipUnchanged` 在没有窗口 override 时会直接进入实际渲染路径；`fullRepaintAreaRatio` 按合并后的物理脏区面积决定是否回退整窗，新增 `fallbackAreaRatio` 统计。`maxDirtyRects` 仍明确保留为后续多矩形规划。
- **失败恢复契约收紧**：`EnsureSwapBackBuffer`、`EndDraw`、`Present1` 共用失败分类并保留“下一次成功提交前必须整窗”的持久恢复需求；覆盖 `DXGI_ERROR_WAS_STILL_DRAWING`、遮挡、设备移除/重置、`D2DERR_RECREATE_TARGET` 和普通 Present 失败。
- **PaintPlan 边界补齐**：`bleed + shadow extent` 不再取决于是否启用离屏缓存；绕过基类的自定义 `RenderContent()` 自动固定整窗，保留基类并追加直接绘制时可使用新的 `RequestPresentDamage(Rect)` 报告客户区 DIP 范围，并新增 `fallbackCustomRender` 统计。
- **状态栏恢复统一表面语义**：`StatusBar` 使用 Fluent `SurfaceAlt` 背景并乘 `Opacity × SurfaceOpacity`，Acrylic / Mica 可以透出；Demo 的厂商渐变与 Gallery Provider 不再将状态栏默认写成全透明。
- **数据编辑 Flyout 本地化**：新增 `DataEditController::SetLanguage(English / Chinese)`，内置编辑器的标题、Enabled、Cancel、Apply 与默认错误文案可切换中文；Demo 中文界面已启用。
- **README 图片重制**：Theme / Data / Charts 中英文海报由用户提供的 2000×1400 原图重排；原图保存在 `docs/images/originals/`，顶部 68 px 无损裁切为 2000×1332 并保存在 `docs/images/gallery-*.png`，成品为 1920×1080 `docs/images/promo-*.png`。HWND 网页图按约定不改。
- **发布验证**：Release/Debug × x64/x86 四配置均构建 Demo 与 ZufyUIDebugger，并通过 10 个模块每配置 **17,469 项 / 0 失败**（合计 69,876 项）；`--verify-lazy-pages` 30/30 页通过。Demo `ZufyUI.exe` **4,050.0 KiB（4,147,200 bytes）**；默认首页 20 次采样 Working Set 153.2–157.9 MB、均值 157.2 MB，Private Bytes 均值 177.7 MB。编译基准：热缓存准备 638 ms、PCH 单模块 7.860 s、干净 Core 9.568 s、聚合 Widgets 13.215 s（Core 聚焦包含耗时降低 27.6%）。文档站 328 个 HTML 页面、0 个内部链接缺失。

### 2027-01-01 — 双级缓存 × 脏矩形局部呈现（v2.4.1）
- **双级缓存渲染架构**：第一级按需把静态外观缓存进逐元素离屏位图，并由软预算/离屏 LRU 管理；第二级利用交换链与 DWM 持久合成表面保留未变区域。新增完整 PaintPlan 预遍历、稳定元素 ID/generation/revision、累计矩阵/裁剪/绘制顺序元数据和 `PresentDamagePolicy / PresentDamageStats`，支持 `FullFrame / TrackOnly / SkipUnchanged / PartialWhenSafe`。
- **正确性优先的 DamagePlan**：内容、尺寸、缓存、变换、裁剪、顺序变化与增删均采用旧投影范围 ∪ 新投影范围；虚拟列表插入/删除只比较存活元素相对顺序，不再因全局索引移动把后续兄弟控件误判为脏。无法由 PaintPlan 证明的全局 Overlay、活动 Tooltip、主题重排、非阻塞 Present、窗口大小移动、设备恢复与 Present 重试仍整窗提交，`RequestFullRedraw()` 作为显式整窗逃生舱。
- **输入路径不再误触整窗**：焦点新旧目标只更新局部焦点范围；布局失效由 PaintPlan 旧/新矩形决定，而非一律整窗；等待下一次触发的活跃动画不再视为本帧视觉变化；IME 组合更新只 `RequestRepaint` 当前输入控件。`TextBox` / `TextEdit` 光标闪烁改为窗口 deadline 驱动的离散事件，不再为等待闪烁维持 60Hz 空动画循环。
- **可验证的真实脏区**：Demo“窗口属性 → 渲染与转场”新增“实验：显示真实脏区（半透明紫色）”，默认关闭，开启时只给本帧真实更新区域叠色，关闭时整窗重绘清除旧紫色。诊断文本改为不自失效页面布局的局部刷新，并显示整窗回退分项计数。
- **任务管理器旧/新实拍**：同一进度环页、1000×700@DPI 200% Acrylic 下，旧 v2.3.8 → 新 v2.4.1：DWM GPU 49.9% → **12.1%**（−75.8%）、总 GPU 58% → **17%**（−70.7%）、ZufyUI GPU 8.1% → **4.9%**（−39.5%）、DWM 内存 230.8 → **190.2 MB**（−17.6%）、ZufyUI 内存 144.1 → **135.0 MB**（−6.3%）、ZufyUI CPU 0.8% → **0.3%**。通用性能计数器此前把 DWM GPU 采成 73%→72%，与任务管理器进程列口径不一致，已撤回该错误结论。
- **发布验证**：Release/Debug × x64/x86 四配置均构建 Demo 与 ZufyUIDebugger，并通过 10 个模块每配置 **17,395 项 / 0 失败**（四配置合计 69,580 项）；`test_controls` 634 项。Demo `ZufyUI.exe` **4,049.0 KiB（4,146,176 bytes）**；默认首页 20 次采样 Working Set 155.5–161.2 MB、均值 159.5 MB，Private Bytes 均值 178.7 MB。编译基准：热缓存准备 617 ms、PCH 单模块 8.003 s、干净 Core 9.350 s、聚合 Widgets 12.963 s（Core 聚焦包含耗时降低 27.9%）。文档站 328 个 HTML 页面、0 内部链接缺失。

### 2026-12-28 — 窗口渲染缓存预算与 DWM 可见性节能（v2.3.8）
- **窗口级逐元素缓存预算**：新增 `Window::RenderCachePolicy`、`RenderCacheStats`、`Set/GetRenderCachePolicy`、`GetRenderCacheStats` 与 `TrimRenderCache()`。默认 64 MiB 软预算、1200 ms 离屏宽限；预算压力下只按最近可见时间淘汰离屏位图，当前可见工作集永不强制淘汰，滚回视口时同帧重建。Card 默认缓存关闭、阴影质量与 Provider 绘制语义保持不变。
- **可观测与可控回收**：统计实时记录缓存总字节、可见/离屏字节与条目、峰值及累计淘汰；`SetRenderCachePolicy` 会立即按新策略回收，`TrimRenderCache()` 强制释放所有当前不可见缓存并返回释放字节。缓存活跃时间保存在元素自身，不维护容易悬垂的裸指针注册表。
- **DWM cloak 节能**：`MarkRepaint`、节拍续帧与 `UpdateTimerState` 统一使用可见性判定，除最小化/隐藏外还读取 `DWMWA_CLOAKED`；虚拟桌面切换等被 DWM cloak 的窗口暂停帧时钟与动画推进，恢复可见后继续。
- **文档与验证**：中英文 API 参考新增“窗口逐元素渲染缓存预算”章节。最终 `Release | x64` 重建 Demo、ZufyUIDebugger 并通过 10 个模块 **17,316 项 / 0 失败**（`test_controls` 增至 555 项，含真实滚动后离屏缓存淘汰、可见缓存保留与字节统计断言）；`--verify-lazy-pages` 30/30 页通过。Demo `ZufyUI.exe` **4,025.5 KiB（4,122,112 bytes）**；默认 1000×700 逻辑窗口（DPI 200%，2000×1400 像素）Acrylic 下 20 次采样 Working Set 151.4–156.1 MB、均值 153.9 MB，Private Bytes 均值 177.9 MB。编译基准：热缓存 620 ms、PCH 单模块 6.840 s、干净 Core 11.284 s、聚合 Widgets 16.628 s（节省 32.1%）。文档站重建为 **326 个 HTML 页面**。

### 2026-12-28 — 数据视图自动尺寸、任意内容与异步失败态（v2.3.7）
- **ListView / TableView / TreeView 自动尺寸**：ListView 支持按源行高度覆盖、按可用宽度自动测量行高、上下界与垂直留白；TableView / TreeView 支持自动列宽、自动行高、限制、padding 与显式重算。手动列宽或行/节点高度覆盖优先于自动测量，清除覆盖后恢复自动策略。
- **稳定采样，不再随滚动漂移**：TableView / TreeView 的自动列宽改为固定采样当前视图顺序的前 N 行（默认 128，`0` 为全量），滚动不会改变采样集；宽度变化不再清空已测量的离屏行高度。修复 Demo 最后一个表格滚动时首列在 198 / 218 px 间跳动、行高回落导致可视区抖动的问题。
- **任意单元格与节点内容**：TableView 新增 `SetCellContent` / `ClearCellContent` / `SetCellContentProvider` 等 API，TreeView 新增 `SetNodeContent` / `ClearNodeContent` / `SetNodeContentProvider` 等 API，与 ListView 的任意内容模型一致；可见区域内按需绑定、交互控件消费点击、排序与重置同步生命周期，离屏 provider 缓存会裁剪并解除父级。
- **异步加载失败与重试**：三个视图的异步 provider 失败时不再只静默留空，而是保存错误信息、显示可定制的加载/失败占位、发出 `AsyncLoadFailed(std::exception_ptr)`，并提供 `IsAsyncLoading` / `HasAsyncLoadFailed` / `GetAsyncLoadError` / `RetryAsyncLoad`；TreeView 的按需子节点另有 `IsNodeLoading` / `IsNodeLoadFailed` / `RetryAsyncNodeLoad(node)`。重试只能由调用方显式发起，不会无限自动重试。
- **范围调度与缓存**：异步抓取改为缺失范围规划与顺序调度，滚动/筛选变化只请求当前需要的范围；自定义内容与异步缓存随源行移动、插入、删除、排序与重置同步失效，避免陈旧行或悬空父级。
- **Demo 与文档**：Demo 数据页整理为同一套可视化验收，可操作自动行高/列宽、稳定采样、表格/树形任意内容与异步失败重试；中英文 API 参考新增三个 v2.3.7 章节，标记推荐、警告与版本。
- **独立审核加固**：DSH 只读审查后补上自动行高滚动锚点与定位重算、结构增删/物理排序时 TableView 内容与异步缓存重映射、TreeView 减列清理陈旧节点内容、ListView 虚拟删行内容迁移与既有父级拒绝、设备资源递归释放；异步 batch 现在严格校验 `first`、行数、列数与每行列数，非法响应进入失败态而非错行或请求风暴。稀疏源键规划也修复了步长等于合并阈值时退化成巨大区间的问题。
- **验证**：默认 `Release | x64` 完整重建 Demo 与 ZufyUIDebugger，10 个测试模块 **17,304 项 / 0 失败**（Release x64 单配置，系统互操作未变不扩矩阵）；`--verify-lazy-pages` 30/30 页通过。Demo `ZufyUI.exe` **4,018.5 KiB（4,114,944 bytes）**；默认 1000×700 逻辑窗口（DPI 200%，即 2000×1400 像素）Acrylic 下 20 次采样 Working Set 151.4–156.0 MB、均值 155.8 MB，Private Bytes 均值 177.9 MB。编译基准：热缓存准备 614 ms、PCH 单模块 6.625 s、干净 Core 11.707 s、聚合 Widgets 17.028 s（节省 31.2%）。文档站重建为 **324 个 HTML 页面**。

### 2026-12-26 — README 门面、文档站与 Gallery 展示整理（v2.3.6）
- **README 与双语文档门面**：重写中英文 README 的定位、核心能力、快速开始、质量验证与已知边界；首屏采用 Fluent 蓝白 HTML 结构与三张黑白 SVG 图标，中段四张功能图分别展示 StyleProvider 多主题真实渲染、带 Flyout 的 TableView、真实 WebView2 打开 Bilibili / YouTube / Google，以及启用 Bézier 平滑、面积填充、标记与阴影的 LineChart。README 图片移除手工跳转链接，交由文档站统一图片预览处理。
- **实测数据与版本敏感清单**：新增“体积、内存与实测数据”和独立 [`docs/RELEASE_METRICS.md`](docs/RELEASE_METRICS.md) / [`docs/RELEASE_METRICS.en.md`](docs/RELEASE_METRICS.en.md)，记录 Demo `Release | x64` EXE 3,791 KiB（3,881,984 bytes）、Core / All 链接探针 36.5 / 599 KiB、Demo 平均内存约 120–160 MB（Windows 11、2000×1400、DPI 200%、Acrylic），并说明 DPI 200% 的表面与离屏缓存成本、后续继续优化。每次版本更新必须复测并同步该清单；相关规则写入 `AGENTS.md`。
- **Gallery 展示整理**：TableView 操作按钮按“选择与列 / 排序与筛选 / 规模与富内容”分组为卡片，缩短超长按钮文案；BarChart 与 LineChart 操作区按功能分组，LineChart 示例默认启用平滑、面积填充、标记与阴影。此次只调整 Demo 展示层，不修改主库公开 API、控件运行时行为或默认 Fluent Provider。
- **文档站与发布**：增加“版本敏感数据”中英文页面与工程 / 指标 / 更新日志入口卡片；重建 `docs/site/`，最终门禁覆盖 **318 个 HTML 页面、0 个失效内部链接**。本版本核心运行时未变，按用户授权不重复执行本地完整构建与弹窗自测；v2.3.5 的 Release x64 与四配置完整自测基线继续作为库层回归参考，GitHub Release 工作流仍会从本标签重新构建并打包 Demo。

### 2026-12-26 — 外部 HWND 宿主与真实 WebView2 集成（v2.3.5）
- **HWND 重父化与填充**：`HwndView::SetContentHwnd` 在 `SetParent` 前清理 `WS_POPUP / WS_CAPTION / WS_THICKFRAME` 等顶层边框样式并设置 `WS_CHILD`，随后立即把外部窗口调整到宿主当前客户区尺寸；解决外部 HWND 原先保持旧尺寸、需要等待一次宿主 resize 才填满的问题。
- **宿主脱离与生命周期**：`HwndView` 在元素脱离窗口时注销 overlay 同步回调，避免窗口继续同步已移除控件；销毁时关闭 owned 内容、销毁宿主并清理区域状态。`WebView` 适配器新增 `Close()` / `IsAttached()`，析构时关闭 Controller，重新 `Attach` 前释放旧连接。
- **真实 WebView2 Demo**：Demo“原生HWND”页使用 Demo-only Microsoft WebView2 SDK `1.0.3967.48` 动态加载 `WebView2Loader.dll`，创建真实 Environment/Controller 并挂到 `HwndView` 顶层宿主；默认加载 `https://www.example.com/`，支持 URL 输入、加载按钮、Runtime/导航状态与 Loader/Runtime 缺失回退。修复 WebView2 在隐藏宿主上创建时 Chrome 子窗口保持隐藏的问题：显示宿主后显式切换 Controller `IsVisible`。
- **可视化验收与 Smoke**：Demo 页面整理为纵向滚动布局，真实 WebView2 卡片放在原生 HWND 页顶部；`--webview2-smoke` 会真实创建 Controller、导航 `example.com`、验证可见子 HWND 与窗口正常关闭生命周期，并由 x64/x86 Release 输出 `ready/completed/succeeded/visibleChild/lifecycle` 报告。
- **自动化与发布工程**：新增 `native-hwnd-host` 回归 suite，覆盖外部 HWND 重父化、样式、尺寸、区域裁剪、显隐、脱离与销毁；Demo 依赖只放 `src/demo/third_party/webview2/` 并在 `THIRD_PARTY_NOTICES.md` 加 Microsoft 许可声明。新增 `tools/package_demo.ps1` 与 `.github/workflows/release.yml`，每次 GitHub Release 自动打包 `ZufyUI.exe + WebView2Loader.dll + README/License/Notices` 为 `ZufyUI-<tag>-win64.zip` 并上传 `.sha256`。同时把默认测试规则记录为 `Release | x64` 基线，系统/平台相关改动才扩展矩阵。
- **验证**：因本版本涉及 HWND/WebView2 系统互操作，按规则扩展执行 x64/x86 × Release/Debug 四配置。四配置均重新构建 Demo、ZufyUIDebugger，并通过 10 个模块每配置 **17,053 项自测 / 0 失败**（四配置合计 **68,212 项**）；`test_controls` 543（含新增 `native-hwnd-host` 36 项）、`test_async` 7,045、`test_style_safety` 8,368。x64/x86 Release 的 `--webview2-smoke` 均返回 `ready=1 / completed=1 / succeeded=1 / visibleChild=1 / lifecycle=1`、最终来源 `https://www.example.com/`。CMake Core/Data/All 三个 smoke、multi-TU x64 Release/Debug 与 x86 Release、x64 C++20 named modules Release/Debug 全部通过；x64 Release 编译基准为热缓存准备 644 ms、PCH 单模块 10.41 s、干净 Core 9.06 s、聚合 Widgets 12.89 s（聚焦包含耗时降低 29.8%）。

### 2026-12-26 — TextEdit 真正的视口虚拟化与 10 万行压力测试（v2.3.4）
- **DWrite layout 视口虚拟化**：`TextEdit` 把完整历史的轻量 `LineMetrics`（高度/宽度/单视觉行高/是否实测）与 DWrite `LineEntry` 分离；布局移入按视口行数计算容量的 LRU 缓存，上限 1024，只创建当前可见行，滚出后自动淘汰。
- **离屏轻量度量**：未访问行只保存估算度量，不创建 DWrite layout；行进入视口后才实测并修正高度/宽度。`NoWrap` 使用精确统一行高，`WidgetWidth` 在显示时用真实测量收敛换行高度。
- **可视区收口**：正文、选区、行号、光标与命中测试只遍历可视行；远端编辑与远端追加不创建不可见行布局；全局字体/换行/制表位变化清空几何缓存后仍按视口懒建。
- **Demo 压力测试**：多行文本页新增 10 万行虚拟视口卡片，可重建、追加 100 行、跳顶/跳尾、定位并编辑第 50000 行、切换自动换行，并显示行数、常驻 layout、累计创建数和 1024 上限。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并通过 10 个模块的 **17,017 项自测 / 0 失败**（四配置合计 68,068 项）；其中 `test_input_controls` 279、`test_core_layout` 266、`test_controls` 507、`test_style_safety` 8,368、`test_uia_threading` 32。Demo `--verify-lazy-pages` 30/30 页通过（页面 13 含 10 万行虚拟视口压测卡片，总计 1,985 个元素）。CMake Core/Data/All 三个 smoke、multi-TU x64 Release、x64 Release C++20 named modules 全部通过；x64 Release 编译基准为热测试缓存准备 707 ms、共享 PCH 单模块 7.43 s、干净 Core 10.04 s、聚合 Widgets 13.71 s（聚焦包含耗时降低 26.8%）。

### 2026-12-26 — TextEdit 增量编辑与行布局缓存复用（v2.3.3）
- **增量编辑事务**：`TextEdit` 的输入、删除、粘贴、选区替换、拖拽、IME、撤销和重做统一通过区间编辑路径；只重建受影响行的行索引与 DWrite 行布局，未修改行直接复用原缓存。
- **追加与整文更新**：`AppendPlainText()` 走纯追加快速路径；`SetPlainText()` / `SetText()` 支持右值移动，并通过公共前后缀 diff 找出最小修改区间，整篇日志只追加末尾时不再重建全部历史行。
- **公开增量 API**：新增 `TextEdit::ReplaceRange(start, length, replacement)` 与零拷贝只读视图 `GetTextView()`；单行日志/终端类控件可用 Range API 把每次更新限制在修改区间内。
- **增量撤销与度量**：撤销栈由完整文本快照改为局部删除/插入记录，最多 200 步不再复制整篇文档；`EnsureMetrics()` 从首个脏行开始更新。换行模式、字体、字号、制表位等全局几何变化仍会主动全量失效。
- **正确性修复与回归**：同步修正字体/制表位变化未清理旧行布局的问题；新增 400 轮随机跨行编辑对照、撤销/重做、选区输入、换行合并、CRLF 与只读拒绝测试，并用真实布局创建计数断言仅重建受影响行。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并通过 10 个模块的 **16,994 项自测 / 0 失败**（四配置合计 67,976 项）；其中 `test_input_controls` 256、`test_core_layout` 266、`test_controls` 507、`test_style_safety` 8,368、`test_uia_threading` 32。Demo `--verify-lazy-pages` 30/30 页通过（启动仅首页 96 个元素，全量 1,985 个元素）。CMake Core/Data/All 三个 smoke、multi-TU x64 Release、x64 Release C++20 named modules 全部通过；x64 Release 编译基准为热测试缓存准备 656 ms、共享 PCH 单模块 7.25 s、干净 Core 11.86 s、聚合 Widgets 17.32 s（聚焦包含耗时降低 31.5%）。

### 2026-12-25 — 缓存/动画/背景资源与诊断稳定性补丁（v2.3.2）
- **视口感知的离屏缓存**：缓存预通道与正式合成共用 `PaintTraversal`（累计裁剪与子元素变换）；完全离屏元素不再分配逐元素 GPU 位图。未消费脏标记转入延迟队列，不驱动空帧，滚回/重新可见时同帧重建；阴影 bleed、变换入屏与离屏改色均有真实分配/重绘断言。
- **裁剪感知动画**：`UIElement::TickAnimation()` / `IsAnimationTickEligible()` 统一容器转发；被祖先裁剪或滚出视口的动画子树不推进、不计入活跃集，重新进入时只恢复一个钳制帧步长。新增 `Window::SetAnimationsPaused()` 暂停整个窗口动画且不丢失交互/静态绘制。
- **永动控件与隐藏页成本**：`ProgressRing` 按半径与 1° sweep 桶复用不可变 D2D 几何并旋转摆放；`Skeleton` 关闭静态 Label 位图缓存改走直绘；空 TreeView 指示器重置后不再假活跃；PageHost 通过窗口 deadline 在隐藏 grace 到期时主动释放资源。
- **FrameStats 与性能诊断**：FrameStats 分项记录 `frameIntervalMs / advanceMs / cacheMs / composeMs / presentMs / frameMs`，兼容 `renderMs = cacheMs + composeMs` 且不含阻塞 Present；每帧重置 `visibleCount`。Debugger 分开采样 App GPU、DWM GPU、System GPU、Working Set、Private、GPU Dedicated/Shared。
- **进程级 Mica 共享**：同进程多个 Mica 窗口共享一份烘焙壁纸交换链/合成表面，每窗口只保留 SpriteVisual 与偏移；壁纸文件时间戳/大小、虚拟屏范围或 Mica 参数变化时只重建一次。Acrylic 仍使用共享系统噪点 brush 与各窗口独立的 HostBackdrop 效果链。
- **UIA STA 契约**：`Window::Create` 在创建 HWND 前明确拒绝 MTA 线程；跨进程 STA/MTA 客户端回归覆盖 Invoke、Toggle、Value、RangeValue、SetFocus、并发 UI 修改与嵌套消息循环重入，实测 provider 回调回到 STA UI 线程。修正 Slider / ScrollBar 的 RangeValue 只读错误。
- **Demo 资源基线**：30 个页面槽位保持稳定索引，仅首页启动预构造，其余页面首次访问时运行原 builder；状态栏显示元素/可缓存/永动叶子计数；新增 `--verify-lazy-pages` 验收入口。视图菜单新增“暂停演示动画”。
- **布局测量契约收口**：`MinWidth / MinHeight / MaxWidth / MaxHeight` 现在统一夹取 `UIElement::Measure()` 的最终 `DesiredSize`，父容器与 `Arrange` 不再分别使用不同尺寸。修复 `RowBox::SetMinHeight()` 在 `ColumnBox → Card` 中只影响排列高度、却未计入 Card 测量，导致卡片底边穿过最后一行的问题。
- **带标签选择控件尺寸**：`ToggleSwitch` 与 `CheckBox` 的 `SetSize()` 只定义轨道/勾选框本体，整控件外框由自然内容或 `SetWidth / SetHeight` 控制；新增 `SetTrackSize / GetTrackRect`（ToggleSwitch）与 `GetBoxSize / GetBoxRect`（CheckBox）。修复二者带标签进入 `RowBox` 时把本体宽度误当整控件宽度、标签空间归零、后续文本被覆盖的问题。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并通过 10 个模块的 **16,960 项自测 / 0 失败**（四配置合计 67,840 项）；其中 `test_controls` 507、`test_core_layout` 266、`test_style_safety` 8,368、`test_uia_threading` 32。Demo `--verify-lazy-pages` 30/30 页通过（启动仅首页 96 个元素，全量 1,985 个元素）。CMake Core/Data/All 三个 smoke、multi-TU x64 Release/Debug 与 x86 Release、x64 Release C++20 named modules 全部通过；x64 Release 编译基准为热测试缓存准备 677 ms、共享 PCH 单模块 9.16 s、干净 Core 12.08 s、聚合 Widgets 20.85 s（聚焦包含耗时降低 42.1%）。

### 2026-12-20 — StyleProvider 缓存正确性、统一帧率节拍与菜单完整量宽（v2.3.1）
- **StyleProvider 缓存正确性与 LRU**：`StyleCacheKey` 现在包含 `stateProgress`、`backdrop` 与 `dpi`；连续动画进度不进入通用缓存，静止态仍命中。达到容量后由整表清空改为逐项 LRU 淘汰，并新增 `Window::SetStyleCacheCapacity / GetStyleCacheCapacity / GetStyleCacheSize`。
- **统一帧率上限**：`SetFrameRateLimit` 在默认阻塞 Present、非阻塞 Present 和运行时切换中都真正生效；修正 `DisplayFrameClock` 停用状态与旧 deadline 残留，运行时 `limit → 0 → limit` 不再停摆或饿死框架 Timer，低帧率下 `deltaTime` 上限不再拖慢动画。
- **菜单完整量宽**：`MenuBar` 按真实条目内容计算自身期望宽度，不再把父级可用宽度误作内容宽度；`MenuWindow` 使用保守测量兜底、按实际快捷键宽度预留并增加安全水平空间，未限宽菜单不再把“打开… / 撤销 / 重做”等错误截成省略号。
- **回归测试**：新增缓存 key/LRU/动态进度/DPI 回归、真实消息循环阻塞/非阻塞帧率与运行时 reset/心跳回归、菜单自然宽度与弹窗宽度回归；完整发布矩阵结果见本版本末尾。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并通过 9 个模块的 **16,653 项自测 / 0 失败**（四配置合计 66,612 项）；`test_controls` 271 项、`test_style_safety` 8,368 项。CMake Core/Data/All 三个 smoke、multi-TU x64 Release/Debug 与 x86 Release、x64 Release C++20 named modules 均通过。x64 Release 编译基准：热测试缓存准备 825 ms、共享 PCH 单模块 11.29 s、干净 Core 19.65 s、聚合 Widgets 30.12 s（聚焦包含耗时降低 34.8%）。

### 2026-12-20 — 可编辑数据控件、Flyout 内容定制与 ListView 任意内容（v2.3.0）
- **数据控件 Flyout 编辑**：新增共享 `DataEditing.h` 指令式编辑层，ListView / TableView / DataGrid / TreeView 统一双击、F2 或配置后的 Enter 打开独立 Flyout 编辑；库只提供定位、生命周期、校验、错误态、提交/取消与默认 Text/Number/Choice/Boolean 面板，不修改调用方数据模型。
- **完全自定义编辑内容**：`SetEditorFactory` 接收 `DataEditRequest` 与 `DataEditActions`，返回任意 `UIElement` 内容和可选读取值/错误态/聚焦回调；`SetEditorFlyout` 可调整 Flyout placement、尺寸、箭头、阴影、拖动、Pin、背景等。校验或提交返回 `Reject(message)` 时 Flyout 保持打开并显示错误。
- **DataGrid 兼容**：`SetEditor(sourceColumn, GridEditor::...)`、`EditCell`、`ValidateCell`、`Undo` / `Redo` 保持兼容；原 Flyout 表单改为共享 Flyout 编辑层，列重排后编辑规则跟随来源列，数据源/结构变化会取消旧编辑会话。
- **ListView 任意内容**：新增 `AddItemContent` / `SetItemContent` / `ClearItemContent`、懒加载 `SetItemContentProvider`、`SetItemContentPadding`、`GetItemContent` 等 API。每行可放 Button、Label、输入框或任意组合布局；按钮模式继续由 ListView 绘制内缩圆角悬停/选中背景和指示器，自定义内容排在按钮内部真实内容区并裁剪到视口。
- **任意内容交互与数据联动**：交互控件通过 `IsFocusable()` / 新 `IsPointerInteractive()` 命中并消费点击，空白区仍选择行；嵌套按钮悬停会通过 HoverTick 反向更新所属行 hover。移动、交换、排序会同步搬运行内容；禁用行阻止内容交互；provider 仅为已访问可见行创建并缓存，`NotifyChanged` / `NotifyReset` 按范围失效缓存；移除/清空解除内容父级但不替调用方销毁 `shared_ptr`。
- **Demo 与 API 文档**：数据页加入可编辑 DataGrid、TreeView Flyout 编辑说明和按钮模式任意内容 ListView；API 新增“ListView 任意内容”和“数据控件 Flyout 编辑”双语章节。
- **渲染模型收口**：彻底删除 v1.27.1 已停用但残留在 `Window.h` 的 `RenderHost`、渲染线程唤醒/生存令牌与 `RenderOnThread` 路径；唯一正式路径固定为 UI 线程布局、动画、绘制和 Present。`OnPaint` 现在与 `RenderNowSync` 一样持有 `renderLock_`，并补上 `uiAnimating_` 的帧末状态发布，避免计时器与 present 自驱重复提交动画帧。
- **消息循环健壮性**：`AppCore::Run` 与 `Window::RunModal` 只在 `GetMessage > 0` 时派发；返回 `-1` 时捕获 `GetLastError()`、写入 `MessageLoop` 错误日志并返回 `-1`。`RunModal` 消费 `WM_QUIT` 后会重新投递给外层循环；Demo 外部进程消息循环同步修正。
- **异常屏障**：`ZSignal` 的 `NewThread` 槽、`UIThread` 同步直调及 `WM_UI_TASK` 派发统一经过 `detail::InvokeGuarded`，C++ 异常写入 `RecordError()`（`Signal` / `UIThread` 标签）且不穿过 detached 线程或 `WndProc`；`CurrentThread` 同步异常传播语义保持不变。`RunAsync` 既有任务/回调边界保留。
- **回归测试**：新增 `test_data_editing` 模块覆盖真实双击/F2、校验失败、Apply/Cancel/外部关闭、完全自定义内容、Flyout 配置、List/Tree/DataGrid 编辑、按钮模式任意内容点击、行悬停、禁用、移动、provider 懒加载与重置；`test_signals` 保留 20 项消息循环/跨线程异常边界断言。最终全量验证结果见本版本末尾。
- **Flyout 同步关闭悬停生命周期**：修复点击 Apply 提交后 Flyout 清空内容时只注销顶层元素、嵌套按钮仍留在 `Window::currentHovered_`，返回 `OnMouseUp` 后在 `UpdateHover` 解引用已释放内存的 UAF。`UIElement::SetParent` 脱离窗口时递归注销整棵子树的焦点/悬停/按下/捕获指针，`SetRootLayout` 改走同一路径；`OnMouseUp` 只在捕获元素仍登记时继续派发。新增嵌套 `ClearChildren`、根布局替换与同步销毁回归，以及真实 `WM_TIMER(id=1) → HoverTick` 的任意内容行悬停验证。
- **可选 C++20 named modules 链接兼容**：MSVC 14.52 的 header-unit 导入会把 `Flyout::Active()` 内可析构 `thread_local` 克隆进模块 TU 并发射 CRT 无匹配的 C++ 修饰 `__tlregdtor`；官方库仅支持单一 UI 线程，因此把活动 Flyout 栈收口为进程级 UI 状态，并在 `module_smoke` 中实际触发 `ZSignal::Fire` 验证模块导入链接与运行。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger，并通过 9 个模块的 **16595 项自测 / 0 失败**（四配置合计 66,380 项）；其中 `test_data_editing` 100 项、`test_controls` 242 项。静态门禁确认 17 个公共 facade、45 个模块头/续篇、六层无环且 API 双语代码块一致。CMake Core/Data/All 三个 smoke、multi-TU 的 x64 Release/Debug 与 x86 Release、C++20 named modules 的 x64 Release/Debug 与 x86 Release 均通过。x64 Release 编译基准：热测试缓存准备 818 ms、共享 PCH 单模块 9.56 s、干净 Core 10.77 s、聚合 Widgets 16.41 s（聚焦包含耗时降低 34.4%）。

### 2026-12-20 — 模块化源码分层、CMake 与可选 C++20 模块（v2.2.0）
- **社区参考与致谢**：v2.2.0 的“按职责把单体实现拆入模块目录、保留公共聚合入口并评估可选 C++20 modules”的方向参考自 **whrct22（gitee）** 维护的 ZufyUI 社区分支（<https://gitee.com/whrct22/ZufyUI>，MIT）及其整合分支的模块化思路。官方版没有复制社区代码或引入其声明式 UI、StyleManager、ViewModel 与响应式路线，而是以官方聚合头源码为唯一基线手工拆分、审核和验证；感谢 whrct22（gitee）持续提供工程思路。
- **源码分层**：原 11,488 行 `ZufyUI.h`、15,520 行 `ZufyUIWidgets.h`、7,276 行 `ZDataViewer.h` 等单体拆入 `src/include/ZufyUI/{core,style,platform,drawing,controls,data,charts,services,professional,dsl}/`，形成 43 个职责模块头 + `core/WindowAccessibility.inl` 续篇；所有旧公共头保留为兼容聚合入口，位置、包含路径、公开签名、信号和默认 Fluent 行为不变。
- **最小依赖与根因修正**：`ViewCore.h` 不再为 `Label` 整包拉入扩展表单；`ListView.h` 按实际使用包含 `InputScrollingControls.h`（`CheckBox`），`DataGrid.h` 包含 `ExtraFormControls.h`（`NavigationView`）；`WidgetBase.h` 只保留图片基础，`BasicControls.h` 自己包含拖放实现。UIA/调试通道原本只在高层 `WindowTool.h` 定义，导致真实分模块链接缺符号；现下沉为 Core 自己的 `WindowAccessibility.inl`，由 `Window.h` 收口，彻底闭合 Core 依赖。
- **CMake 双构建图**：新增 `src/CMakeLists.txt`、`src/CMakePresets.json` 与 `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All` INTERFACE 目标；新增 Core、Data、All 三个可执行 smoke。`Drawing` 只承载低层 Images/Vector；依赖输入与控件的 `Draw.h` 归 `Controls` 目标，避免目标循环。MSBuild 发布脚本保持原入口。
- **多 TU 与依赖门禁**：`src/tests/multi_tu/` 改为五个独立编译单元，分别只包含 `core/Application.h`、`controls/BasicControls.h`、`data/ListView.h`、`professional/Professional.h` 与 `core/StyleBridge.h`，不经过聚合头、无共享 PCH，验证 inline 主题状态与跨模块链接。新增 `tools/check_modules.py` 校验 44 个模块头/续篇的层归属、向上依赖、兼容头反向包含、循环和 `.ixx` 声明，并接入 `check_repo.ps1`。
- **可选 C++20 named modules**：`modules/` 提供 `ZufyUI.Core / Widgets / Data / Professional` 与 `ModuleData.h` 头单元聚合器；`tools/build_modules.ps1` 编译并缓存 header units 与模块 IFC，按内容哈希增量失效，处理 Windows SDK WRL inline static 的独立 bridge TU，并分别导入四个模块运行 `module_smoke.exe`。默认 header-only 路线完全不依赖此功能。
- **编译基准与工具链**：新增 `tools/benchmark_build.ps1` 与干净编译探针，记录热测试缓存准备、共享 PCH 下单测试模块、聚焦 Core 与聚合 Widgets 的耗时，结果写入 ignore 的 `build/cmake/benchmarks/latest.json`；`vs_tools.ps1` 增加 `Resolve-CMake`，CI 增加 CMake smoke、multi-TU 与 x64 named-module 验证。
- **文档与版本**：工程、脚本、目录页面同步模块六层图、CMake/module 命令与 `build/cmake`/`temp/benchmarks` 布局；README、API 头文件章节、APPENDIX、AGENTS、TODO 同步。版本唯一来源随实现迁至 `src/include/ZufyUI/core/Foundation.h`，`build_docs.py`/`export_ascii.py` 同步读取该路径；ASCII 导出递归收录 `.h/.inl/.ixx`、新测试、CMake 与脚本。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并通过 8 个模块的 16468 项自测（每配置 0 失败，四配置合计 65,872 项）；静态门禁确认 17 个公共 facade、44 个模块头/续篇、六层无环且 API 双语代码块一致。CMake 的 Core/Data/All 三个 smoke、multi-TU 的 x64 Release/Debug 与 x86 Release、x64 Release/Debug 的四个 C++20 named modules 均通过；Release 模块缓存复跑全部 header-unit/interface cache hit。基准实测 x64 Release：热测试缓存准备 615 ms、共享 PCH 下单模块 6.77 s、干净 Core 探针 10.32 s、聚合 Widgets 探针 14.63 s（聚焦包含耗时降低 29.5%，对应同一机器同轮测试）。

### 2026-12-19 — 工程说明独立成章（v2.1.2）
- **文档导航**：将工程目录、全部 `tools/` 脚本说明、构建/测试产物与缓存布局、常用命令从 README 正文拆为独立文档 [`docs/ENGINEERING.md`](docs/ENGINEERING.md) / [`docs/ENGINEERING.en.md`](docs/ENGINEERING.en.md)，在文档站“项目文档”下新增与 README、更新日志同级的“工程 / Engineering”入口；README 保留简短入口链接。
- **范围**：纯文档导航调整，不修改运行库代码、公共 API 或默认 Fluent 行为；`docs/site/` 重新生成。

### 2026-12-19 — 工程化整理、目录分层与模块测试（v2.1.1）
- **社区参考与致谢**：`IDataObject::SetData` 在 `fRelease=TRUE` 的失败路径仍按 COM 所有权契约释放 `STGMEDIUM` 的边界处理参考自 **whrct22（gitee）** 维护的 ZufyUI 社区分支（<https://gitee.com/whrct22/ZufyUI>，MIT）commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`。官方版没有整包照搬，而是手工改为函数作用域 RAII，保留既有效果解析逻辑，并新补空 `FORMATETC`、`tymed` 不匹配、缓冲区不足、`fRelease=FALSE` 与成功路径的回归断言；感谢 whrct22（gitee）的贡献。
- **仓库目录收口**：根目录只保留标准元数据与 `src/`、`build/`、`docs/`、`tools/`（外加忽略的 `temp/` 缓存）；全部公共头迁入 `src/include/`，Demo 源码/PCH/资源/图标迁入 `src/demo/`，测试与工程文件归位 `src/tests/`、`src/ZufyUIDebugger/`、`src/ZufyUI.slnx` 与 `src/ZufyUI.vcxproj`。外部集成改为把 `src/include` 加入包含路径，公共头名称与 API 签名保持不变。
- **构建产物与缓存分离**：`build/` 只允许 `demo/`（EXE/PDB/SystemDump）、`debugger/`（EXE/PDB）、`obj/`（MSBuild 中间文件）和 `tests/`（`bin/symbols/logs/results/helpers`）；测试 PCH/OBJ/哈希与 ASCII 临时导出统一进 gitignore 的 `temp/`。旧的 `final*`、`provider-test*`、`fork-review`、`docs-*`、`legacy-*` 与散落日志全部清除；新增 `tools/clean_build.ps1` 做受边界校验的清理。
- **模块测试与运行器**：原单体 `zufyui_tests.cpp` 拆为共享 `test_pch.h`/`test_harness.h` + 8 个独立模块 EXE（core-layout、async、controls、style-safety、signals、flyout、input-controls、professional），仍覆盖全部 39 个 suite 与 16468 项断言。`tools/run_tests.ps1` 支持共享 PCH 增量缓存、按模块哈希失效、并行编译/并行运行、失败隔离；逐模块 stdout/stderr、编译日志、`summary.txt`、`latest.txt` 全部保留，支持旧的 `-Suite`/`-ListSuites`/`-BuildOnly`/`-ForceRebuild` 并新增 `-MaxParallel`/`-BuildParallel`。
- **工程脚本与 CI**：新增 `tools/check_repo.ps1` 聚合 API 双语 parity、BOM、目录/构建卫生、PowerShell 纯 ASCII/语法、Python 语法、diff 空白与 `docs/site` 内部链接检查；新增 GitHub Actions CI；`tools/export_ascii.py` 修复逐字符对剩余字符串做正则的 O(n²) 扫描，默认输出改到 `temp/ascii/`；`tools/configure_dumps.ps1` 将 WER LocalDumps 指向新可执行文件目录；Demo 在可执行文件旁直接写本地 minidump。
- **文档整理**：README 中英新增“工程、脚本与项目结构”章节，逐目录说明职责并列出每个脚本、JSON 与审计快照的用途和常用工程命令；API 头文件章节同步 `src/include`、`temp/ascii` 与版本信息；AGENTS、TODO、CI 缓存键与中英 CHANGELOG 同步。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并运行全部 8 个模块测试，每配置 **16468 项通过、0 失败**；`tools/check_repo.ps1` 全项通过（306 个站点 HTML 页面、0 缺失链接）；`docs/site/` 已按 v2.1.1 重建。

### 2026-12-19 — 社区八层指令式同步完成（v2.1.0）
- **社区参考与致谢**：本版本最近一次社区能力同步参考并手工适配自 **whrct22（gitee）** 维护的 ZufyUI 社区分支（<https://gitee.com/whrct22/ZufyUI>，MIT）的八层指令式规划、API 形状与交互，包括 Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、表单/通用/专业控件、DrawSurface/VectorGeometry、SystemTray、PathPicker/FileDropZone 等。没有整包照搬，均按官方主线的纯指令式结构和 StyleProvider 重新审核实现。感谢 whrct22（gitee）的贡献；详见 `THIRD_PARTY_NOTICES.md`。
- **合并边界**：继续保留 v2.0.1 主线、唯一 `StyleProvider`、指令式 C++ API 和聚合头结构；未引入社区版 `StyleManager`、声明式 JSON UI、ViewModel、绑定表达式、设计器、响应式布局或 Win7/Win8/Win11 渲染回退。
- **第 4 层收尾**：新增纯 C++ `SystemTray` 多图标控制器、`HitShape`（圆角/椭圆/多边形/几何/alpha 蒙版）、`InputLayers` 输入栈、TextEdit 可编辑语法色和结构化 `KeyChord`；TextBox 提供验证与只读回调基础。
- **第 5 层数据**：新增 `ViewDataSource`、同步/异步分页 `DataGrid`、列映射、排序筛选、编辑历史、CSV 导入导出和 Flyout 单元格编辑；ListView/TableView/TreeView 可直接用 `BindSource`。
- **第 6 层控件**：新增 InfoBar/Notification、Badge/Tag/TagInput、Breadcrumb/Pagination/SegmentedControl/Rating/Skeleton、Date/Time/DateTime/DateRange/Calendar、ColorPicker/ColorPalette、HotKeyBox/ShortcutRecorder、AutoCompleteBox/SearchBox、NavigationView/EmptyState/Stepper/ToastStack/TeachingTip、FormField/PathPicker/FileDropZone；InfoBar/Notification 关闭能力与悬停态收敛，Breadcrumb 抽象为可校验地址栏，PathPicker 右侧按钮直接打开 Shell 选择器并提供独立常驻拖放 Flyout，NavigationView 使用 TreeView 单列圆角按钮模式。
- **第 7 层专业与绘制**：新增 LogViewer、CodeEditor、TerminalView、HexView、JsonViewer、MarkdownView/Editor、ImageViewer、DockingManager、RibbonBar、DiagramCanvas、WebView 宿主适配；新增纯 C++ 多图层 `DrawSurface` / `VisualState`、SVG path data 与 `VectorGeometry`。PropertyGrid、VirtualTreeGrid、Timeline、DiffViewer、CommandPalette、CommandBar 已从官方库移除，FileExplorer 转为 ZExplorer 风格独立扩展 TODO，不在 Demo 保留已删除控件卡片。
- **实点验收修复**：DataGrid 默认列宽改为可读等宽，避免 40 DIP 最小列把文字挤成省略号；DrawSurface 命中坐标改为元素局部坐标，SVG path 几何按图层偏移绘制；交互状态改为逐图层独立过渡，移出后旧 Hover 立即回到 Normal/Selected；ColorPicker/ColorPalette 色块清除默认按钮文字；SearchBox 在有限父宽度内收束编辑区，分页与评分分行避免 Demo 横向溢出。
- **表单与文本视觉复核**：表单页改为双卡片布局并放入独立纵向 ScrollViewer，右侧评分/分段/分页/颜色/搜索/标签各占自然行，不再重叠；DatePicker 改为完整三层选择器（6×7 日期、4×3 月份、12 年分页），修正 Grid 行列坐标与格子宽度，年月标题、左右翻页和选日提交均可实际操作，三层由 DatePicker 自己维护，年视图左右切 12 年页时仿照 PageHost 用旧页快照与新页并行整页滑入滑出，年标题再次点击进入数字年份输入页（标题在顶、输入框整行且垂直居中、取消/应用在底部右侧，中性取消/强调应用），其余层级切换使用新旧双层缩放交叉转场，所有转场裁剪到层内边界，Label/Button 背景与文字共享真实透明度，退场层禁用命中且由 Flyout 自身时钟驱动；日期新增 Year/Month/Day 选择精度与年月日最小/最大范围，越界项留空、边界翻页禁用、输入与 SetDate 自动钳制；TreeView 展开/收起使用可反向中断的子树高度、裁剪揭示和箭头旋转动画；TimePicker 使用紧凑按钮 + Flyout 大号实时预览，时/分/秒与底部三按钮等宽，“应用”是强调色，“现在/取消”是普通半透明中性色，新增 Hour/Minute/Second 精度与完整时分秒上下限，草稿整数与范围错误都会进入错误态并禁用应用；Demo 新增独立“日期时间选择”页集中展示日/月/年精度和时/分/秒精度、范围限位与输入交互，并新增“扩展控件验收”页，将 Notification、Breadcrumb、Skeleton、DateTime/DateRange、ColorPalette、HotKeyBox、AutoCompleteBox、CommandBar、NavigationView、EmptyState、Stepper、TeachingTip、PathPicker、FileDropZone、SystemTray、HitShape、InputLayers、PropertyGrid、VirtualTreeGrid、TerminalView、FileExplorer、HexView、Timeline、DiffViewer、CommandPalette、MarkdownView、ImageViewer、DockingManager、RibbonBar 与 WebView 回退集中到三个可操作页签；ColorPicker 与 TagInput 服从有限父宽，避免表单横向溢出；TextEdit 滚轮到边界时向外层 ScrollViewer 冒泡；DiagramCanvas 节点文字增加内边距并支持水平/垂直居中；MarkdownView 正确解析行内代码、反引号转义、强调、链接和代码围栏；CodeEditor 对关键字/字符串/数字/注释分色，并将当前行与选区亮度正确区分。
- **绘制修复**：无激活弹出层在 `WM_WINDOWPOSCHANGED` 同步定时器；Tooltip 关闭后立即标脏；Flyout 表面使用主题 Backdrop；状态动画从当前绘制值直接混合到目标值。
- **PathPicker 与浮层稳定性**：PathPicker 校验细分为空值/非法字符/不存在/文件类型不匹配/无法访问，新增 `SetAllowEmpty`、`ValidationError` 与候选值校验 API，并在构造完成时立即应用初始错误态与按钮启用状态；PathPicker Flyout 取消淡入并改为鼠标消息直接拖动，避免第二次打开停在半透明。Window 消息处理栈现在持有自身生命周期，修复按钮打开 Shell 模态框期间旧浮层在嵌套消息循环中被释放、返回后 `OnMouseUp` 访问悬垂 `this` 的崩溃；窗口在析构回调前退出全局登记表。DatePicker 年份分页在创建转场快照后立即同步 `childrenView_`，确保快照按钮的透明度与命中状态在首帧前生效；完整自测改用确定性动画时钟验证中间帧，消除 WOW64 下固定等待的偶发超时。
- **Demo 与测试**：现有“主题与样式”页加入四页签社区扩展区；自检覆盖 Flyout 输入路由/嵌套/Pin/拖动、命中与输入层、DataGrid 同步/异步、全部新增控件、专业控件和 DrawSurface 实际 Direct2D 绘制，并新增日期月/年预览切换、弹层时钟驱动的滑动/缩放过渡完成、TreeView 展开/收起中间态与反向接续、选中提交、反复开合、时间按钮等宽/主次色、数值错误态与拒绝提交及有限宽度表单测量回归。Release/Debug × x64/x86 四配置构建与自检均须通过。

### 2026-12-11 — 窗口隐私与无边框全屏（v2.0.1）
- **截屏保护**：新增 `Window::DisplayAffinity::{Allow, ExcludeFromCapture, MonitorOnly}`；`SetDisplayAffinity()` 控制当前窗口，`SetApplicationDisplayAffinity()` 覆盖现有全部窗口并成为后续窗口默认值。
- **隐私状态**：新增 `DisplayAffinityChanged`；`SetDisplayAffinity` 返回系统是否接受该策略，`IsDisplayAffinityApplied()` 可查询实际应用状态。`ExcludeFromCapture` 依赖 Windows 10 2004+，不支持时明确返回 false。
- **无边框全屏**：新增 `SetFullscreen / EnterFullscreen / ExitFullscreen / ToggleFullscreen / IsFullscreen`；进入时保存窗口样式、位置和标题栏状态，覆盖当前显示器，退出时完整恢复；DPI/显示器变化时重新贴合。
- **输入与演示**：全屏期间不暴露缩放边；演示“多窗口”页新增应用级/窗口级隐私三态选择和无边框全屏按钮，F11 切换、Esc 退出。
- **DSL**：`WindowApp` 新增 `fullscreen(bool)` 与 `displayAffinity(...)`。
- **验证**：x64/x86 的 Release 与 Debug、ZufyUIDebugger、API 中英一致性全部通过；隐藏 HWND 集成测试实际切换捕获策略与全屏样式并验证恢复；x64 Release 7631 项、x86 Release 7593 项，0 失败。

### 2026-12-11 — 三层 StyleProvider 与默认 Fluent 保真（v2.0.0）
- **Provider 架构**：新增 `ZufyUIStyle.h`，提供资源层、模板层、状态层；控件行为、动画、命中、布局、滚动和裁剪保持原逻辑，绘制时只向 Provider 查询可替换视觉值。
- **级联与 API**：支持应用级、窗口级、元素级和 part 级覆盖；支持 class/controlType/part/复合状态匹配；新增 `StyleManager`、`StyleSheetProvider`、线性渐变、圆角、字体、样式 token 和语义化弹层类型。
- **控件接入**：Button、TextBox、ComboBox、Card、List/Table/Tree、滚动、选择、进度、容器、Tab/Split/Drawer、NumberBox、TextEdit、SettingsList、MenuBar/StatusBar/Expander、TitleBar、Tooltip、Menu、Chart、HwndView 均以原 Fluent 值为基线接入。
- **交互修复**：模态窗口现在释放真正持有捕获的 owner，并在模态期间阻塞父窗口输入；修复弹窗首次点击穿透和初次 Hover 被父窗口接收。
- **视觉修复**：Tooltip 恢复文字与紧凑 Fluent 外观；ComboBox 普通项不再重复铺不透明表面；圆角统一内收；标题栏按钮保持直角和线性过渡。
- **大表面材质**：新增 `Theme::surfaceOpacity`（默认 0.40，高对比度 1.0），Card、列表/表格/树、Tab 内容、Expander、Drawer 透出窗口 Acrylic/Mica；支持全局、元素与 Provider 级覆盖。
- **性能与稳定性**：无 Provider 时走 Fluent 快路径；Tooltip 样式绑定存活目标并在脱离窗口时安全回退；修复 Provider 路径的 Tooltip 崩溃。
- **渲染管线**：`Card` 默认关闭离屏缓存，阴影在正常合成阶段直接绘制；显式 `SetUseCache(true)` 仍可启用缓存，避免 Hover/Pressed 动画反复重建大位图。
- **阴影模式**：新增 `ShadowMode::Filled / Outer / OuterInner`；默认仅绘制外轮廓阴影，不再从半透明表面下透出灰块；`OuterInner` 可显式叠加向内渐隐的边缘阴影。
- **阴影几何**：Card 改为自行按最终 Provider 圆角和内收后的可见表面边界绘制阴影，避免 Window 使用默认尺寸导致的错位。
- **布局与输入**：`RowBox` 可约束到有限父宽度；ComboBox 收起态默认保持设定宽度、弹层限宽并省略超长文本；滚轮导致内容移动时立即刷新 Hover 命中；指针位于滚动条上时按当前坐标强制滚动对应轴，到极限后向外层冒泡；ScrollViewer 正确扣除内容 Margin，并恢复高频滚轮下更连续的逐帧指数平滑。
- **演示与文档**：主题页提供 Fluent / Gallery / 厂商渐变 / 紧凑主题；演示首页和 28 个页面加入统一分类、用途说明与卡片导航；API 中英新增样式 Provider 章节；README、版本号与日志同步到 2.0.0。
- **验证**：x64/x86 的 Release 与 Debug、ZufyUIDebugger、API 中英文一致性、控件总览和交互回归均通过；x64 Release 自检 7582 项、x86 Release 7586 项，0 失败。

### 2026-11-22 — 表格命中/无滚动选择、Label 缓存和 ComboBox 下拉修复（v1.31.0）
- **TableView 精确命中**：新增 `TableView::CellHit` / `HitTestCellAt()`，按表头、滚动条、滚动偏移和行高命中真实行列；表头、滚动条和空白区返回无效。
- **TableView 选择与视口**：新增 `SelectRowNoScroll` / `SetCurrentCellNoScroll`，程序化恢复选择不改变滚动位置；新增 `GetScrollOffsetY` / `SetScrollOffsetY`。
- **Label 缓存**：`SetText` 改变文本时显式 `InvalidateCache()`，固定尺寸动态文本不再复用旧位图。
- **ComboBox 下拉几何**：绘制、悬停、点击和宽度限制统一使用 `ExpandedListRect()`；展开动画期间命中区域与实际绘制高度一致；`Arrange`、项目/可见数量/行高变化时刷新几何；宽下拉框限制在窗口内；禁用、隐藏或清空后不再保留可交互覆盖层。
- **菜单键盘导航**：Home/End 正确定位首个/末个可用项；行内左右移动跳过禁用项和分隔符。
- **验证**：x64 / x86 Release + ZufyUIDebugger 构建与全量自检通过。

### 2026-11-20 — 右键菜单横向行（v1.30.0）
- **横向菜单行**：`MenuItem::Type::Row` + `MenuRowLayout/MenuRowWidth/MenuRowOptions`；`Menu::AddRow` / `MakeItem` / `MakeSeparator`，`SetGlyphIcon` / `SetImageIcon`。支持 2–6 列、Inline/IconTop、Equal/ContentFit、行内竖向分割线、独立 hover/pressed/disabled/danger/快捷键/子菜单；MenuWindow 的测量、命中、键盘、子菜单锚点同步升级。IconTop 文字居中，单元格文本/快捷键/箭头按单元格裁剪并省略，禁用项的图标/图片使用禁用色或透明度，省略项悬停显示完整 tooltip。
- **菜单栏位置**：菜单栏保留内容根布局的左右 margin，并紧接标题栏，不再被根布局顶部 margin 撑开。
- **演示与验证**：新增“右键菜单行”页面，覆盖 2/3/4/5/6 列、图标在上、ContentFit、混合分组、空行、禁用/danger、动态右键菜单与 30 行压力菜单；新增 API 回归检查。

### 2026-11-20 — Card 悬停与 ComboBox 展开层命中修复（v1.29.2）
- **Card 默认静态**：`Card` 不再默认播放悬停动画；主题只更新背景/边框，不再强制注入悬停背景。需要悬停效果的卡片可显式调用 `SetHoverAnimationEnabled(true)`、`SetHoverBackgroundColor`、`SetHoverBorderColor` 或 `SetHoverAnimationSpeed`。
- **ComboBox 展开层命中**：新增 `UIElement::HitTestOverlay`；窗口命中测试先检查展开的下拉列表覆盖层，再走普通布局树。下拉列表覆盖在后续兄弟控件（如 Card）之上时，鼠标点击/悬停归属于 ComboBox，不再落到下面的卡片。
- **捕获丢失修复**：正常 `ReleaseCapture` 不再被当作指针取消；新增 `ReleaseMouseCapture()` 抑制自身释放触发的 `WM_CAPTURECHANGED`。ComboBox 展开后保留元素捕获，避免第一次点击后下拉列表失联。
- **标题栏默认显示**：`Window::showTitleText_` 默认改为 true；`SetIcon` 现在同时同步原生窗口和当前自定义标题栏，`SetCustomTitleBar` 会继承创建时已有的窗口图标；`SetAppIcon` 复用 `SetIcon` 后再补窗口类图标。自定义图标/标题不再需要应用额外调用可见性开关。
- **菜单栏默认位置**：`menuBarInTitleBar_` 默认改为 false；标题默认可见时菜单栏默认在标题栏下方，只有显式请求且隐藏标题文字时才叠加到标题栏。
- **数据视图列宽缓存**：`TableView`/`TreeView` 的 `SetColumnWidth` 现在同时 `InvalidateCache()`，避免列宽变化后重画旧表头缓存。
- **ColumnBox 弹性高度 / 换行标签**：`FillHeight`/权重子元素在 Arrange 阶段改用 Measure 分配后的高度，而不是控件默认 `height_`（如 `ListView` 默认 200）；固定宽度的换行 `Label` 在 Arrange 时按最终宽度计算高度（新增 `UIElement::MeasureHeightForWidth`，`Label` 覆盖），避免窗口改变宽度后状态行按旧行数分配、被下方列表裁掉。缩小文件占用/流管理对话框时，列表也不会用默认高度压住上方的状态标签和下方的选择信息。
- **回归测试**：新增 headless 覆盖层命中、Card 默认无悬停动画、TableView 列宽调整和标题文字默认值检查；x64 / x86 Release + ZufyUIDebugger 构建与全量自检通过。

### 2026-11-20 — PageHost 动画与指针取消修复（v1.29.1）
- **PageHost 反向过渡**：EaseOut 反向进度改回 `1 - cbrt(EasedProgress())`，修复反向瞬间跳动。
- **PageHost 命中测试**：动画期间先按页面的 `GetChildRenderTransform` 反向平移坐标再命中，悬停/点击/右键不再落到未移动的旧位置。
- **PageHost 删除页**：`RemovePage` 在动画中会调整/取消 `fromIndex_`、`toIndex_`，不留下旧索引。
- **OnPointerCancel 接线**：`WM_CANCELMODE` / `WM_CAPTURECHANGED` 现在会取消 `pressedElement_`/`mouseCaptureElement_` 并清理捕获；OLE 拖出期间跳过，避免再次破坏文件拖出。
- **显示事件**：`Opening` / `Opened` 对菜单等 `WantDwmChrome()==false` 的窗口也会触发，`PresentationState` 正确进入 `Open`。
- **回归测试**：新增 PageHost 动画反向、动画中命中、动画中删除页的 headless 自检；`TODO.md` 基线更新到 `1.29.1`。
- **验证**：x64 / x86 Release + ZufyUIDebugger 构建与全量自检通过。

### 2026-11-20 — 指针/焦点反馈、窗口过渡与文档修复（v1.29.0）
- **指针 / 焦点 / 输入反馈**：新增 `SetPointerCursors` / `GetPointerCursorAt` / `OnPointerCancel`；完善 TextBox 焦点背景/边框、光标颜色/粗细、指示条和密码眼睛；ComboBox 支持键盘展开与上下选择；Slider 松手补齐最终坐标；ListView/TableView/TreeView、ScrollBar、Expander、SettingsList、NumberBox 补光标与取消状态。
- **布局 / 字体修正**：Expander、SettingsList、ChartBase/PieChart 继承有效字体；MenuBar 增加分数字形宽度余量；Button `FillWidth` Measure 修正；ListView 首次 Arrange 前的 `EnsureVisible` 延迟处理；标题栏激活标题色修正。
- **窗口过渡**：新增 `PresentationState`、`SetTransitionDurations`、`GetPresentationState`、`GetPresentationProgress`、`IsTransitionActive` 和 `DefaultWindowSetup`；普通窗口支持 DComp 淡入淡出，默认时长仍为 0，菜单自身的透明度动画不受影响。
- **菜单 / PageHost**：菜单点击回调改用 `QueueToUIThread`，避免在 WndProc 栈上析构菜单；PageHost 支持切换中途反向导航，并修正 EaseOut 反向进度计算。
- **文档**：修复第 8 章标题乱码、配套 README 链接和 4 处 API 文档乱码，重新生成中英文 API 文档。
- **验证**：x64 / x86 Release + ZufyUIDebugger 构建与全量自检通过。

### 2026-11-19 — 非阻塞 Present、高刷新帧节拍、私有字体与 UIA 生命周期（v1.28.0）
- **非阻塞 Present**：新增 `Window::SetNonBlockingPresent`（opt-in）。开启后 `Present1(0, DXGI_PRESENT_DO_NOT_WAIT)`；队列忙时由现有定时器/帧时钟重试最新帧，不阻塞 UI 线程、不空转。
- **高刷新帧节拍**：新增 `SetDisplayFramePacing` / `GetDisplayRefreshHz` 与 `ZufyUIFrameClock.h`。后台线程只做定时器 + `PostMessage`，布局、绘制、Present 仍在 UI 线程；默认关，菜单默认开。
- **菜单同步**：`MenuWindowBase` 默认同步非阻塞 Present 与帧节拍；`UseNonBlockingPresent` / `UseFramePacing` 是静态退避开关；隐藏、关闭、`WM_DESTROY` 与析构都会 `Stop()` 帧时钟。
- **私有字体**：`FontManager::SetAppFontCollection`；必须在任何 format/layout 之前安装，内部持有集合引用；菜单直接 `CreateTextFormat` 路径仍用系统字体。
- **UIA 生命周期**：根 provider 与子 provider 统一 `DetachElement + UiaDisconnectProvider`；`WM_DESTROY` 调用 `UiaReturnRawElementProvider(hwnd,0,0,nullptr)`；`UiaDisconnectProvider` 移出 `UiaMutex` 锁外；`SetRootLayout` / `SetAccessibilityEnabled(false)` 也统一回收。
- **Demo**：“窗口属性”页新增非阻塞 Present / 高刷新帧节拍开关；“弹窗行为”页覆盖位置、跟随、边界、关闭策略与事件日志。
- **验证**：x64 `7408` / x86 `7425` 自检通过。

### 2026-11-19 — 弹窗窗口行为（v1.27.3）
- **窗口位置**：新增 `Window::Placement`（系统默认 / 居中于 owner / 居中于屏幕），以及 `CenterOnOwner/CenterOnScreen`。
- **owner 跟随与移动边界**：新增 `SetFollowOwner` 和 `MoveBounds`（无限制 / owner 客户区 / 显示器工作区）。owner 移动时 owned 子窗口跟随并裁剪。
- **关闭策略**：新增 `CloseReason`、`RequestClose`、`ForceClose`、`Opening/Opened/CloseRequested/CloseAccepted/CloseCancelled`。支持禁用关闭、Esc 关闭、关闭拦截和强制关闭。
- **标题栏联动**：自定义标题栏的关闭按钮使用 `RequestClose(Caption)`；`BehaviorChanged` 同步 owner-client 下的最大化不可用状态。
- **弹窗首帧**：`RenderNowSync` 在首次 `Show` 时先推进布局并合成帧，减少弹窗首次显示空白。
- **知识产权**：弹窗行为适配自 **whrct22** 的 ZufyUI 分支（MIT，commit `33c9d7e`），详见 [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md)。
- **验证**：x64/x86 Release + ZufyUIDebugger 构建通过，自检通过。

### 2026-11-14 — 稳定性、控件交互与全页面切换补丁（v1.27.2）
- **窗口裸指针/UIA 崩溃**：新增 `Window::ForgetElement`，统一清焦点、按下、捕获、悬停、tooltip、待重绘与 UIA provider 缓存；`UIElement::SetParent` 在脱离窗口时提前注销，`~UIElement` 继续兜底。UIA provider 释放前调用 `UiaDisconnectProvider`，修复 `ClearChildren()`/成员操作后的 AV 与 CFG `FAST_FAIL_GUARD_ICALL_CHECK_FAILURE`。
- **TreeView 列宽**：新增 `SetStretchLastColumn(bool)` / `GetStretchLastColumn()`（默认开）；内容总宽小于视口时把剩余宽度补给最后一列，修复单列树中文标签被 40px 最小列宽截成 `...`。
- **R7 选择一致性**：ListView `GetSelectedIndices` 现在包含 `selectedIndex_`；`SelectAll`/切换/Shift/框选都会发出多选信号；清空 API 会清理当前状态。TableView 新增 `SelectAll`，`GetSelected*` 包含当前单元格，清空/框选也会发信号。TreeView 多选模式下 `SetSelectedNode` 改为替换而不是累积。
- **ViewCore 脚手架**：新增 `viewcore::ScrollAxis/ScrollViewport`、`RecyclePool<T>` 和 `FetchFlow<Result>`；ListView 使用 `ScrollAxis` 管理垂直滚动状态，并支持 `SetItemProvider(count, fetch)` / `SetAsyncItemProvider(count, fetcher)` 虚拟文本；demo 用 20 万条伪随机数据做异步压力。
- **SplitView**：左右/上下分栏的展开按钮按分隔条方向自适应；空间不足时按钮仍显示但灰化、不可悬停/点击；新增 `SwitchToFirst/Second/Pane` 全页面滑动过渡（复用 PageHost 风格缓动），即使两侧最小尺寸放不下也完整播放，结束后提交折叠状态并发出 `ActivePaneChanged`。
- **异步任务**：新增 `RunAsync<T>` / `AsyncTask` / `AsyncCancelToken` / `AsyncProgress` / `AsyncOwner`；后台执行、协作取消、合并 UI 进度、UI 线程上的完成/失败/取消回调，以及弱 owner 过期后丢弃回调；补充基础、异常、取消、生命周期、1000 次取消/完成竞态和 1000 任务随机压力自检。
- **图像 / 窗口事件**：`Image::FromHBITMAP` 读取 32bpp DIB 像素并保留 alpha（可选预乘标志）；新增 `Window::SizeChanged` / `DpiChanged`；补多选和 HBITMAP alpha 自检。
- **SplitView 折叠/拖动**：统一 `ClampFirstLen`，修复最小宽度冲突、反向拖动与首尾空间不足展开；新增不足空间默认侧/自动折叠配置。
- **TrayIcon**：同时处理 NOTIFYICON_VERSION_4 与 v3 的 `WM_LBUTTONUP`/`WM_RBUTTONUP`/`WM_LBUTTONDBLCLK` 回退，修复托盘左键、右键、悬停无响应；新增 `SetClickImmediate`。
- **Drawer**：关闭完成时递归失效内容区布局并重绘，修复 overlay 外点击关闭后内容不刷新。
- **Card**：内容布局测量/摆放纳入子布局 margin，修复 Card → ColumnBox 首尾 margin 被忽略。
- **TextBox 密码框**：密码模式右侧增加矢量眼睛按钮，默认隐藏，点击切换明文/密文；新增 `TogglePasswordReveal`、`SetPasswordRevealButtonVisible` 等控制接口。
- **MessageBox**：先按内容计算尺寸并 `SetSize`，再禁用缩放，避免 `WM_GETMINMAXINFO` 把高度截断导致底部按钮被裁；测量宽度扣除 root margin。
- **验证**：x64 Release + ZufyUIDebugger 构建通过；297 项自检通过。

### 2026-10-31 — 菜单/标题栏/resize 修复与独立渲染线程停用（v1.27.1）
- **独立渲染线程**：停用并清理实验性 `ZUFYUI_RENDER_THREAD` 路径，保留稳定的单线程渲染与 VBLANK 帧同步代码；README/API 不再公开该实验特性。
- **右键菜单**：非 DWM chrome 弹出层跳过 DWM frame/圆角处理，设置为不圆角、无 DWM 边框，修复菜单周围多余边框。
- **顶部菜单栏**：菜单关闭时同时清理 `openIndex_` 与 `hoverIndex_`，避免菜单栏残留半截 hover/打开高亮。
- **标题栏**：`AdvanceFrame` 改用实际 `IsVisible()` 判断自定义标题栏；`SetTitleBarVisible(false)` 立即清标题栏高度并重新布局，修复隐藏标题栏或切回原生标题栏后菜单仍被下压。
- **resize**：`WM_SIZE` 调整交换链后同步提交一帧，拖拽期间 `Present1` 不等 vblank，避免布局已按新尺寸更新但画面仍是旧帧/透明。
- **验证**：x64 Release + ZufyUIDebugger 构建通过；280 项自检通过。

### 2026-10-29 — Win10 背景/边框、Snap、渲染驱动与 API 收敛（v1.27.0）
- **Windows 10 Acrylic**：在创建 `HostBackdropBrush` 前启用 `ACCENT_ENABLE_HOSTBACKDROP`，保留自定义模糊/饱和度/tint/噪点链；Win10 不再写 Win11 专属 DWM 属性，避免灰色半透明和边框阴影丢失。
- **自定义边框 / Snap**：Win10/Win11 都保留 `DwmExtendFrameIntoClientArea({1,1,1,1})`；`WM_SIZE` / `WM_WINDOWPOSCHANGED` / 背景重载后重新挂 frame 状态，修复 Win11 Snap 丢边框/阴影。
- **标题栏**：Win10 三件套字体按 `Segoe MDL2 Assets` 回退；最大化/还原按钮在系统 Snap、双击标题栏、Win+Up 等路径后主动刷新；拖动/缩放期间暂停 UI 动画更新，优先保证低性能设备跟手。
- **渲染驱动**：新增 `RenderDriver`、`SetRenderDriver()`、`GetActiveRenderDriver()`、`GetRenderDeviceName()`；`Auto` 硬件优先回退 WARP，demo 支持 `--warp` / `--gpu` 和首页底部重启切换，状态栏显示实际驱动/适配器。WARP 只改变应用内容渲染，DWM/Compositor 仍可能使用 GPU。
- **破坏性 API 收敛**：删除公开 `WindowCorner`、`SetWindowCorner()`、`GetWindowCorner()` 和 DSL `corner()`；Win10 保持直角，Win11 跟随 DWM，自定义圆角由用户自行调用 Win32 DWM API 并承担风险。
- **验证**：Win10/Win11 普通窗口、Snap 1/2、1/4、最大化/还原；x64 Release 构建通过，280 项自检通过。

### 2026-10-27 — 布局测量契约、UIA 生命周期修复、控件细化（v1.26.0）

- **布局 · 显式尺寸契约**：`GridLayout` 的显式宽高现在同时作为 cell 测量范围，不再出现“对外返回 260、内部按 274+ 排”的溢出；`RowBox/ColumnBox` 在有限主轴下给 Fill 子元素分配剩余空间；`Card/Page/ScrollViewer` 无内容时也尊重显式尺寸；`Button` 即使关闭 autoSize 也测量内容；`Label` 的显式宽度参与 Wrap 折行；`TabView` 的页签 Label 在 Measure 量宽、Arrange/Update 摆放；`ScrollViewer` 不在 Arrange 重测内容。
- **UIA · CFG 崩溃修复**：minidump 确认为 `c0000409` + `Subcode 0xA FAST_FAIL_GUARD_ICALL_CHECK_FAILURE`，不是 Stack Cookie/TDR。`UiaContexts` 改为共享 context，UIA context/provider 缓存统一递归锁；provider 不再保存裸 context；`ReleaseAccessibility`/`ForgetAccessibleElement` 与回调串行化；通知路径保证 provider 存活。用 100 轮 UIA 树遍历 + 300 次 `ElementFromPoint` 压力查询验证。
- **Expander**：初始折叠也测量一次 content；展开状态内容始终在 `childrenView_`，折叠再展开不再丢失；动画不再每帧 `SetHeight`/重复失效；内容裁剪至少留 4px bleed；修复首次展开文字偏右/下拉控件被裁。
- **ToggleSwitch**：点击改为松开时切换；按住左右拖动使 knob 跟随鼠标，按拖动进度切换；鼠标捕获；默认动画时长 0.18s。
- **Slider**：新增 `GetDisplayValue()`；普通拖动立即跟手，点击轨道和吸附才缓动到目标；保留 UIA RangeValue。
- **Demo**：布局压力测试页修复 Grid 高度/输入行宽度/标签折行；新增“全控件总览”页；HwndView 页内浮窗默认隐藏并可开关。
- **文档**：API 中英文同步（Grid/Expander/ToggleSwitch/Slider、UIA）；README 版本历史与功能说明；AGENTS 增加布局/UIA/动画/崩溃码事故教训。
- **验证**：x64 Release 构建通过；ZufyUI 自检 **280** 项通过；UIA 压力查询通过。

### 2026-10-25 — Drawer 侧边抽屉、临时键处理器、信号测试（v1.25.0）

- **新增 · `Drawer` 侧边抽屉**：左/右/上/下四方向 × Overlay / Push / Permanent 三模式。Overlay 使用圆角遮罩；Push 让内容让位；Permanent 常驻、无动画/遮罩、`Close` 无效。面板支持圆角、边框、真实外侧阴影（先画阴影，再用不透明面板背景盖住内层，边框最后绘制）。
- **新增 · `Window::AddKeyHandler / RemoveKeyHandler`**：临时窗口级键处理器，在 `OnWindowKeyDown` 之后、焦点元素之前调用；Drawer 打开时处理 Esc，关闭/detach/析构时移除。
- **新增 · Drawer Demo**：下拉选择左/右/上/下与模式、打开/关闭、面板顶部 X、搜索/类别/只看活动/结果计数/筛选列表；内容含 BarChart、Slider、Toggle、CheckBox、ListView。
- **改进 · `ScrollViewer` 出血**：内容裁剪出血从固定 1px 改为跟随内容 `GetBleed()`（默认 4px），避免抽屉内控件边框/阴影被裁掉。
- **工程 · 测试改名**：`tests/dsl_tests.cpp` → `tests/zufyui_tests.cpp`，`tools/run_dsl_tests.ps1` → `tools/run_tests.ps1`。
- **测试**：新增信号重入/槽异常/`NewThread` 弱引用保活/`UIThread` 取消、Drawer 布局/动画/遮罩/Push/Permanent/上下面；ZufyUI 自检 **213** 项。
- **Demo 默认背景**：启动 `Show()` 后再次应用 Acrylic，避免首次 DWM 应用不生效。
- **验证**：x64 Debug/Release、x86 Release 构建通过；自检 213 项通过。

### 2026-10-25 — 信号生命周期、接收者上下文、ConnectWeak（v1.24.0）

- **破坏性 · `ZSignal` 非移动**：删除 `ZSignal` 的移动构造/赋值；信号作为控件/窗口成员使用，不要放进可移动容器。旧代码若移动 `ZSignal` 会编译失败。
- **破坏性 · 成员函数指针连接**：`elem->Connect(sig, &Class::Method)` 不再支持；改用 `Connect(elem, sig, &Class::Method)`（编译期检查）或 `ConnectWeak(elem, sig, &Class::Method)`。
- **破坏性 · `Connection` 语义**：`disconnect()` 现在会逻辑取消已排队的 `UIThread` / `NewThread` 任务；不会中断已经执行中的槽。
- **修复 · 信号存活竞争**：`ConnectionState::alive` 改为原子；`disconnect` 在状态锁内执行内部移除回调，信号析构先 `kill()` 再释放；修复 `alive` 数据竞争和 check-then-call UAF。
- **修复 · 队列任务**：`UIThread` / `NewThread` 任务捕获连接状态，执行前检查存活；接收者析构或手动断开后不再执行。
- **新增 · 接收者上下文**：`ConnectionOwner` 基类；`UIElement` / `Window` 继承它。`elem->Connect(...)`、自由 `Connect(elem, ...)`、`sig.connect(elem, ...)` 的自动断开跟随接收者，而不是信号拥有者。
- **新增 · `ConnectWeak`**：弱引用接收者，槽第一个参数为 `T*` / `T&` 或成员函数指针；槽执行期间保活，对象已销毁则跳过。适用于 `NewThread` 或无法保证生命周期的场景。
- **改进**：`Window` 的 `ReloadAcrylic` / `ThemeChanged` / `ThemeReapply` 三条全局连接改走 `Window::ConnectionGroup`；删除手工 `Connection` 成员。`ConnectionGroup::size()` 只统计存活连接，并定期清理已断开弱引用。
- **范围**：`Menu` / `MenuItem` / `Timer` 仍使用 `signal.connect`，不自动断开。
- **测试**：ZufyUI 自检 140 → **175** 项；新增接收者析构断开、自由 `Connect`、`ConnectWeak`、`Connection` 拷贝/移动、信号先析构、重入、槽异常、`NewThread` 弱引用保活、`UIThread` 取消等回归。
- **验证**：x64 Debug/Release、x86 Debug 构建通过；DSL 175 项通过。x86 Release 本轮未重跑。

### 2026-10-23 — Button 富文本/下拉、SetBackdrop 修复、ListView 除零（v1.23.3）

- **新增 · Button 富文本 / 自定义内容**：内部 `Label` 现在是真正的子元素，`GetLabel()->AddChild(...)` 会正常布局/合成/绘制；新增 `SetContent(shared_ptr<UIElement>)` / `ClearContent()`，可整体替换按钮内容。
- **新增 · Button 下拉 2×2**：`SetDropWriteBack(bool)` × `SetDropOpenOnClick(bool)`。按钮点击**始终触发 `Clicked`**；开菜单时先回调再弹菜单。菜单为**单选**（上次选中项有标记），选中触发 `DropSelected(index)`，可 `GetDropSelectedIndex/GetDropSelectedText` 读取；`SetDropItems` 建文字列表，`SetDropMenu` 接自定义菜单，`ShowDropMenu()` 可在 `DropOpenOnClick=false` 时手动打开。菜单只在按钮下方弹出，不弹 MessageBox。
- **修复（下拉菜单位置）**：`GetDpiScale()` 返回 96/144（不是 1.0/1.5）；旧乘法会把菜单送到屏幕右下角。除以 96 后菜单会落在按钮下方，demo 的 split 点击也不再弹 MessageBox。
- **修复 · `SetBackdrop`**：未显式设置 tint 时，`SetBackdrop(Acrylic/Mica)` 不再使用不透明白色叠加层（旧默认 `backdropFollowAlpha_=0xFF` 会盖住系统材质）；`None` 仍保持默认不透明白；显式 tint（含 alpha）保持不变。新增 `GetBackdropColor()` 便于诊断。
- **修复 · `ListView`**：`SetItemHeight` 夹到 ≥1px；`Draw` / 命中测试补行高 >0 防御，避免 `SetItemHeight(0)` 的浮点除零与 `int` 转换 UB。
- **文档/清理**：`HwndView` 注释补跨进程 `SetParent` 的输入队列/消息阻止/间歇不稳定风险；删除 `WM_ACTIVATE` 冗余判断；`ZDataViewer.h` 显式包含 `<cstring>`；移除 demo 空 `ScrollChanged` 回调。
- **demo**：按钮页新增富文本按钮与 split button 示例。

### 2026-10-22 — Debug 构建补 `/bigobj`（v1.23.2）

- **构建**：`ZufyUI.vcxproj` / `ZufyUIDebugger.vcxproj` 的 **Debug|Win32** 与 **Debug|x64** 补 `/bigobj`（Release 已有）。全量 Debug 构建此前会在 `ZufyUI.cpp` / `ZufyUIDebugger.cpp` 报 `C1128: 节数超过对象文件格式限制`。
- **验证**：Release / Debug × x64 / x86 的 demo + Debugger + ZufyUI 自检全部通过。
- **文档**：README / AGENTS / API 补充“纯 ASCII 导出”与编码要求；`dist/ascii` 已加入 `.gitignore`，不会提交。

### 2026-10-22 — PageHost 页面测量 + 文档 / 工程整理（v1.23.1）

- **修复（布局 / 命中）**：`PageHost` 此前只 `Arrange` 页面、**从不 `Measure` 页面**，而 `Page::Arrange` 仅在“尺寸变化”时补测。页面内元素由隐藏变为可见（典型：选择下拉后 `SetVisible(true)` 的 `Expander` 卡片）时，脏的 measure 传不到页面 → 新显示元素的 `desiredSize/arrangedRect` 为 0 → 画面能画出来却没有边框、`HitTest` 命中失败，必须手动改变一次窗口大小才恢复。现 `PageHost::MeasureOverride` 测量所有页面；未变脏的页面命中 `Measure` 缓存，不增加重复测量。
- **文档**：README 首屏改为“定位 + 差异点 + Release + 截图 + 单行实验提示”；完整功能总览折叠；新增 Issue/PR 模板；文档源移至 `docs/src/` 并新增 `docs/README.md`；中英文首屏对齐。
- **工程**：`ZufyUIDebugger` 收入本仓库并加入解决方案；`tools/build.ps1` / `run_tests.ps1` 通过 `vswhere` 自动定位 VS（不再写死路径），并修正 x86→Win32 输出路径；新增 `tools/export_ascii.py`（纯 ASCII 分发，无 BOM）、`tools/build_docs.py`（ZufyUI 专用文档包装）、`tools/make_icon.py`（图标生成：`docs/icon.*` + 应用图标 `ZufyUI.ico` / `small.ico`）。
- **文档工具**：通用 `md2html` 移除 ZufyUI 专用版本探测，改为 `--var KEY=VALUE`；新增 `--icon` favicon；ZufyUI 的版本注入/图标改由 `tools/build_docs.py` 负责。
- **仓库卫生**：`TODO.md` 不再随仓库发布（已移出索引并加入 `.gitignore`）；`dist/` 构建产物忽略。

### 2026-10-13 — 原生窗口宿主、外部视觉挂载、浮窗同步/性能、NumberBox 错误态、数据视图填充（v1.23.0）

- **新增**：`ZufyUIHwndView.h`（`HwndView`）——把 WebView2 HWND controller / 摄像头 / 第三方控件 / 进程外窗口嵌进布局。宿主为顶层 owned 弹窗，外部 HWND 以 `WS_CHILD` 嵌入（可跨进程）；移动宿主时子窗口由系统一起走；裁剪 = 宿主客户区 + `SetWindowRgn`（元素矩形 ∩ 主窗口 ∩ 祖先 `GetClipRect`）。
- **新增**：`Window::CreateExternalVisual / SetExternalVisualBounds / RemoveExternalVisual`（WinRT `ContainerVisual` 挂到根视觉，供 WebView2 CompositionController / 视频）；`Window::AddOverlaySync / RemoveOverlaySync / SyncOverlays`（浮窗统一同步）。
- **性能**：浮窗同步改为窗口级单点（`WM_MOVE/WM_SIZE/WM_DPICHANGED` 即时 + 共享 16ms 兜底），去掉每实例定时器；缓存 DPI/客户区；跳过冗余 `SetWindowPos`、按变化带 `SWP_NOSIZE/NOMOVE`；demo 全色图缓存 DIB。
- **修复（NumberBox）**：合法数值清除空文本错误态；`ResetToDefault` 通知后强制清错误；步进/清除按钮按下即触发（不再二次判定矩形）。
- **修复（数据视图）**：`ListView`/`TableView`/`TreeView` 的 `MeasureOverride` 认 `SetFillWidth/SetFillHeight`。
- **demo**：新增「原生HWND」页（GDI 全色图 + 多布局 + 进程外 `--outproc` 窗口托管）。

### 2026-10-13 — Tier 0 修复：布局溢出/对齐、IME、无障碍、外观/工程（v1.22.1）

- **修复（布局）**：`RowBox`/`ColumnBox` 里子元素 `base` 未夹到 min/max → 带 `SetMinWidth/Height` 的子元素把多余空间错误分给拉伸兄弟、整行/列溢出（滑条超出卡片就是这个）。现 `base` 先 `clamp(base,min,max)`。
- **行为**：`ColumnBox`/`RowBox`/`GridLayout` **不再缩小内容**，空间不足即溢出、交给外层 `ScrollViewer`。
- **修复（对齐）**：`GridLayout` 的 `SetHorizontalAlignment/SetVerticalAlignment` 判据写错（`.empty()` 恒假）→ 永不生效；改为“全为 0”判断，`Center/End` 生效。
- **修复（文本/IME）**：`TextBox`/`TextEdit` 合并 **UTF-16 代理对**（emoji/超 BMP）整段插入，光标/退格/删除跨整对；**失焦时**控件清自身组合态 + `Window::ResetImeState()` 取消程序侧 IME 组合。`SetImeEnabled(false)` 也清组合态。
- **修复（无障碍）**：`GetAutomationIdOrAuto()` 改**每窗口**计数（不再跨窗口撞号）；`ElementProviderFromPoint` 先子后父下潜到最深命中。
- **修复**：数据视图项/单元格 `bleedY` 读元素自身 `GetBleed()`；`indicatorY_` 初始化 `-1`（首帧指示条就位）；焦点框用 `ThemeRole::FocusRing` + `Theme::cornerRadius`；`WM_NCHITTEST` 里标题栏按钮优先于缩放边框（Snap Layouts 可弹）。
- **工程**：`pch.h` 不再含库头；新增 `UIElement::MarkUserColor()`；删死代码 `ListView::FindEnabledFrom`。
- **文档**：`docs/API.md`/`API.en.md` 版本摘录、`docs/pitfalls.md`、`AGENTS.md` 同步。


### 2026-10-12 — API 债整理（P0~P3）：`.with` 可用性、无歧义工厂、RAII 主题钩子、整页滚动（v1.22.0）

- **破坏性 · 带默认参数的成员函数拆成无默认参数重载**（让 `.with()` 真正可用）：`TreeView::SetCheckable(bool)` + `SetCheckableShallow(bool)`；`SetNodeCheckable` + `SetNodeCheckableRecursive`；`SetNodeEnabled` + `SetNodeEnabledRecursive`；`SetNodeCheckState` + `SetNodeCheckStateFull`；`ListView::AddItem(text)` 与富项 **`AddItemWidget(shared_ptr<Label>)`**；`RadioGroup::AddItem` / **`AddItemSelected`** / `AddButton` / **`AddButtonSelected`**；`Menu::AddCheckItem` / **`AddCheckItemCb`** / **`AddCheckItemRadio`**。
- **新增 · 同名 dsl 工厂无歧义别名**：`make_slider` / `make_card` / `make_page` / `make_menu` / `make_menu_bar` / `make_status_bar` / `make_radio_group` / `make_scroll_bar` / `make_expander`（避开 `using namespace` 同时命中两类时的 C2872）。
- **新增 · `Page::SetScrollableContent(content)`**：一行把整页内容套进 `ScrollViewer` + 边距。
- **新增 · `ThemeManager::RegisterHook`/`RegisterSubtreeApplier` 返回 RAII `HookHandle`**（析构自动断开）；库内部固定钩子改用 `RegisterHookPermanent`。
- **新增 · `docs/pitfalls.md`**（易错点总表）；`AGENTS.md` 增补「链式构造 / API 约定」。
- **修复**：`MessageBox`（及模态框）**首次点击穿透**（`RunModal` 进入前 `ReleaseCapture`）；`ScrollViewer` **滚动链**（到边界不再吞滚轮）；`SplitView` **展开无缓动 + 小按钮跳侧**。
- **文档**：`docs/API.md`/`API.en.md` 同步（版本摘录、`make_*`、`SetScrollableContent`、`HookHandle`、`AddItemWidget` 等）。


### 2026-10-12 — 反馈批次：SplitView 折叠、一批渲染/布局修复、demo 首页与菜单状态栏（v1.21.0）

- **新增 · SplitView 折叠**：把分隔条拖到**距某侧边缘阈值内**，该侧内容**上方**先浮出半透明强调色覆盖层 + 指向折叠方向的箭头（alpha 渐入渐出，**此时不改内容**）；**松手**才真正折叠（该侧尺寸带缓动变为 0）。折叠后该侧边缘出现小按钮（圆角浅灰 + 指向展开方向的箭头 + 悬停缓动），点击后带缓动展开到**最小极限值**。`SetCollapseEnabled(false)` 可整体关闭；新增 `CollapsedChanged(int)` 信号与 `CollapseFirst/CollapseSecond/Expand/IsFirstCollapsed/IsSecondCollapsed` 等。
- **新增 · 动画口径统一**：`detail::EaseOutCubic`/`EaseInOutCubic`（时长驱动，到点精确结束）。`ToggleSwitch` 改为 ease-in-out（`DefaultAnimationDuration=0.25s`，并修"点击/键盘绕过 `SetOn` 导致动画不启动 = 瞬间开关"）；`ProgressBar` 数值加缓动（`DefaultValueAnimDuration=0.22s`）。
- **修复 · 渲染**：`Card` 悬停闪出蓝色边框（主题给卡片设了 hover 边框色，卡片本无此行为）；`ProgressBar` 拉伸后内填充圆角与外框对不上（轨道/裁剪/边框仍在用构造时的高度）。
- **修复 · 布局**：`Button` 文案有空间却被省略号裁掉（宽度恒为 `DefaultWidth`，现按文案撑开，可用 `AutoSizeToText(false)` 关闭）。
- **修复 · 图表**：`PieChart` 的 `zoom_` 遮蔽了 `ChartBase::zoom_` 导致 **Ctrl+滚轮缩放无效**（现由饼图自己处理）；滚轮平移"画面不动"（平移路径缺 `SyncScrollPositions()`）。语义明确为 **Ctrl+滚轮 = 缩放 / 普通滚轮 = 只平移**。
- **文档**：补充"`ColumnBox` 会把无显式宽度的子元素按可用宽摆（横向不吃拉伸权值）→ 卡片想按内容收窄要放进 `Row`"、"`SettingsList` 放进 `Card` 自带 `GridLayout` 会退化成 0 宽"两条易错点；`ThemeRole::Shadow`（枚举末尾追加）+ `Window::SetBackdrop(Backdrop)` 跟随主题。
- **demo**：新增**首页**（设置卡片式导航，点击跳转对应页）；**多窗口页**改为 7 张可折叠卡片；**菜单栏**扩到 6 个菜单（含跳转页面/背景层/窗口尺寸/帧率上限等真改状态的子菜单）；**状态栏**改为 5 个实时面板（页面/主题/背景/DPI·客户区/窗口状态，随主题切换与窗口信号刷新）；全部 `MessageBoxW` 换成库自带 `MessageBox` 并补齐按钮点击反馈；抽掉重复样板（`section` 14 份、`accent` 7 份、Scroll 包装 14 处 → 3 个共用助手）。
- **自检**：`tests/zufyui_tests.cpp` 62 → **85** 项断言（含本批修复的回归断言）。

### 2026-10-11 — DSL 完善 + 一键构建脚本 + 空值/自洽修复（v1.20.0）

- **DSL**：`root()` 改为接受**任意 `Layout` 子类**（`Row`/`Grid` 原先因 `Ref` → `shared_ptr<Layout>` 需要两次用户定义转换而**编译不过**）；`add()` 按容器真实接口分派；`GridLayout` 新增 `Cell(row,col,child[,rowSpan,colSpan])` 坐标；新增 `apply()`/`Wrap()`、一批布局/尺寸/权重/配色/间距/对齐快捷，以及 `RadioGroup()`/`ScrollBar()`/`Glyph()` 工厂与数据视图、菜单构建糖。
- **DSL**：`WindowApp::run()` 补上 `Show()`（`Window::Create` 本身不显示窗口，原实现会跑一个没有窗口的消息循环）；新增 `hidden/minSize/position/frameRateLimit/theme/useAppTheme/dropTarget/icon/titleBarVisible/showTitleText/menuBarInTitleBar` 与窗口信号 `on<&Window::Closed>`；`WindowApp` 改为可移动。
- **修复**：`ColumnBox`/`RowBox`/`GridLayout::AddChild` 补**空值守卫**（DSL 的 variadic 转发可能送来 `nullptr`）。
- **修复**：`ZufyUIWindowTool.h` 补 `#include "ZufyUIWidgets.h"` —— 它用到 `Label`/`Button` 却一直依赖调用方先包含。
- **工程**：新增 `tools/build.ps1`（一键：**构建前自动补 BOM** → 杀占用进程 → 构建 demo + `ZufyUIDebugger` → 跑自检）、`tools/ensure_bom.ps1`（BOM 守卫）、`tests/zufyui_tests.cpp` + `tools/run_tests.ps1`（47 项断言，不建窗口，可命令行 / CI 直接跑）。

### 2026-10-11 — 主题系统 + 链式构造 DSL + 卡片/拖放控件 + 一批修复（v1.18.1 → v1.19.7）

- **v1.19.0**：图表 `ZufyUICharts.h`（`BarChart`/`LineChart`/`PieChart`）；`TextEdit` 多行编辑器；拖放 `ZufyUIDragDrop.h` + 卡片控件 `Expander`/`SettingsList`；`ComboBox` 旋转箭头。
- **v1.19.1**：`TextEdit` 撤销/重做标准方案（还原选区/光标）；拖放修复（落点光标、保留源选区）；`ScrollViewer` 按视口宽度测量 + 1px 出血；`Label::SetImageFit`（移除独立 `ImageView`）。
- **v1.19.2**：`MenuBar` 顶部菜单栏 + `StatusBar` 底部状态栏（默认叠在自定义标题栏上）。
- **v1.19.3**：**主题系统**（`Theme`/`ThemeRole`/`ThemeManager`；浅/深/高对比度；跟随系统深浅色与强调色；实例显式设色优先）；`UIZSignals::ThemeChanged`/`ThemeReapply`。
- **v1.19.4**：**链式构造 DSL**（`ZufyUIDsl.h`）；修复 `CheckBox` 带标签被裁；`ListView/TableView` 缓存判据收敛为单一签名 `ChildrenSig()`；`ChartBase` fill 回退。
- **v1.19.5**：DSL 增强——`dsl::App()` 窗口构建器 + SFINAE 控件糖 + 图表组合。
- **v1.19.6**：修复 `ListView` 按钮模式勾选框命中偏 4px、`Label` 换行漏算子控件宽度；版本号单一来源（生成器注入 `2.6.0`）+ 文档清理。
- **v1.19.7**：审计修复一批（图表滚动条占位、NumberBox 滚轮、动画集合悬垂、`Menu::ShowAt` 异常、布局 spacing、数据视图释放子 Label、IME 关联等）；新增 `TODO.md` 合并原计划文件。

### 2026-10-06 — 文档与配图更新（v1.18.1）

- 重截并更新 README「快速开始」配图（`quickstart` / 背景 / 自定义标题栏 / 总览）。
- README 第 3 步示例补上云母背景（`SetBackdrop(Backdrop::Mica, ...)`），让自定义标题栏更明显。
- 新增 `docs/diagrams/`：截图程序 `screenshots.cpp` + 配图清单（含文字版“示意图”，尽量不画图）。
- 库版本宏更新为 `1.18.1`。

- 版本 **1.18.0 → 1.18.1**。

### 2026-10-05 — 图表控件（BarChart/LineChart/PieChart）+ 多行编辑器 TextEdit + 修复与文档重整（v1.18.0）

**新增：图表（新头文件 `ZufyUICharts.h`）**
- `ChartBase`：数据/多系列、Nice 刻度、类别轴、网格、图例、调色板、内部滚动条、吸附轴、Ctrl 缩放、拖动平移、进场动画、水平/竖直参考线；`UpdateSeriesValues` 实时更新**不重播**进场动画。
- `BarChart`：分组 / 堆叠 / 百分比堆叠 / 重叠、**横向方向**、每柱配色、选中高亮、描边、圆角；`SetFitPlotSize` 让值轴铺满控件。
- `LineChart`：直线 / 平滑 / 虚线、标记点、面积填充（基线夹在可见范围内）、悬停/点击。
- `PieChart`：饼图/环形、标签+引导线、图例、悬停弹出、整圆扫入动画、**滚轮缩放**（`SetZoom`）。
- 详见 API「图表」章。

**新增：多行编辑器 `TextEdit`（`ZufyUIWidgets.h`）**
- `QPlainTextEdit` 风格：行号、换行（`WrapMode`）、Tab 缩进、跨行选择、剪贴板、撤销/重做、查找、只读富文本（`TextRun`）；自动伸缩内部滚动条；IME 候选框定位；`UseCache()=false`。
- 基类新增 `UIElement::AcceptsTab()`（多行编辑器吞 Tab 做缩进，而非切换焦点）。

**修复**
- **高频切页内存抖动增长**：`PageHost` 隐藏页缓存改**延迟释放**（隐藏约 1.2s 后才释放、整棵子树递归；期间切回复用），不再“建位图→删位图”抖动式增长。新增 `UIElement::ReleaseDeviceResourcesRecursive()`。
- **滚动条扩张/收缩时视图不刷新**：`ScrollBar` 动画进度变化时同时重画宿主。
- **空闲 2 秒等待缩小期间折线图不刷新**：不再把“空闲缩小倒计时”当作活跃动画（否则整窗被顶进动画模式、数据重绘不落屏）；空闲缩小改为惰性（到点后由下一帧触发）。
- **`ScrollViewer` 离屏缓存**：改为 `UseCache()=false`（内容常变/可滚动，缓存无益且占大位图）；`SetUseCache(false)` 现在会立即释放已有位图。
- `Snap` 的 DPI 上下文在 UI 线程也设置（`Window::Create` / `WM_DPICHANGED`），修非 100% DPI 下命中测试与渲染吸附不一致。
- `ZSignal::Fire` 异常安全（RAII 守卫）；`TextBox` shift+点击自锚点扩展；`TextEdit::SetCursorImpl` 去重复语句；`Slider` 0 宽 NaN 守卫；`ListView` 池标签宽度变化重测（修省略号错位）。

**文档**
- **API 文档按“使用分类”重整**（中英）：新增「图表」「无障碍与调试通道」「版本变化摘录」「易错点总表」「附录」等；全文加入 **`易错`** 与 **`版本`** 标注。

- 版本 **1.17.0 → 1.18.0**。

### 2026-10-04 — UIA 无障碍 + 外部调试通道 + 布局拉伸权值 + 若干修复（v1.17.0）

**无障碍（UI Automation，`ZufyUIWindowTool.h`，默认开启）**
- `Window::SetAccessibilityEnabled`（默认 true）：窗口经 `WM_GETOBJECT` 暴露 UIA provider（`IRawElementProviderSimple/Fragment/FragmentRoot`）。
- `UIElement` 无障碍 API：`SetAccessibleName/Description/AutomationId/Role`、`GetAccessibleName/Role`、`GetAccessibleChildren`、`IsAccessibilityIgnored`、`GetAutomationIdOrAuto()`（未设时自动 `e{n}`）。
- 控件按角色暴露 Pattern（Invoke / Toggle / Value / RangeValue / ExpandCollapse）；`AccessibilityNotify*` 主动上报；`SetText/SetChecked/SetOn` 已自动上报属性变化。`AccessibleRole` 枚举。
- `Window::GetFocusedElement/GetHoveredElement/GetPressedElement/FocusElement/HitTestElementDIP/ForgetAccessibleElement`。

**外部调试 / 自动化通道（`ZufyUIWindowTool.h`，默认关闭）**
- `ZufyUI::SetDebugEnabled(bool)` / `IsDebugEnabled()`：开启后目标窗口响应 `WM_COPYDATA`（`dwData = 0x5A554631`），回包发回 `wParam`。库**不做文件读写**，只返回当前帧信息。
- 命令：`1 Ping / 2 ListWindows / 3 GetFrameStats / 4 GetElementTree / 5 ForceRepaint / 6 SetElementText / 7 InvokeElement / 8 FocusElement / 9 GetElementInfo / 10 GetElementAt / 11 Highlight / 12 ClearHighlight / 13 GetErrors / 14 ClearErrors / 15~18 Top-N（重绘/布局/缓存/绘制）/ 19 ResetCounters / 20 SetVisible / 21 SetMargin / 22 SetHighlightColor`；高亮框颜色可配（默认绿）。

**布局拉伸权值**
- `ColumnBox` / `RowBox` 按子元素**拉伸权值**分配剩余空间（`SetVerticalStretchWeight` / `SetHorizontalStretchWeight`，或 `SetFillHeight` / `SetFillWidth` 参与）；不再用类型默认权值判定。

**其它**
- 省略文本自动 ToolTip：`Label`（Ellipsis 截断时）悬停显示完整文本，`Button` 委托内部 Label。
- 自定义标题栏：`CaptionButton::Kind::Pin`（客户端可切换按钮，置顶）+ `TitleBar::AddCustomButton`。
- `TreeView`：`TreeNode::bgColor` 行背景色 + `GetScrollOffsetY/SetScrollOffsetY`。
- `Window::DefaultBackdropColor` 默认纯白（`0xFFFFFFFF`）。

- 版本 **1.16.0 → 1.17.0**。

### 2026-10-03 — 渲染线程默认关闭 + 系统对话框（文件/文件夹/颜色）+ 稳定性修复（v1.16.0）

**独立渲染线程改为默认关闭**
- `ZUFYUI_RENDER_THREAD` 默认 **`0`**（单线程 `WM_PAINT`，稳定）；该机制目前**不稳定、bug 较多**（弹窗空白、悬停/hover 与嵌套页面切换延迟、大数据量偶发崩溃等），**不建议开启**；仅在确需 vblank 级顺滑且能承担调试成本时置 `1` 试用。README / API 文档已注明。

**新增系统对话框（`ZufyUIWindowTool.h`）**
- **文件/文件夹**：`FileDialog`（新版 `IFileOpenDialog` / `IFileSaveDialog`）——支持**类型过滤**（`FileFilter` 多组）、**多选**、**选文件夹**、**另存为**、初始目录 / 默认名 / 默认扩展名；`Open` / `OpenFiles` / `PickFolders` / `Save` + `*One` 便捷版 + `FilterLabels`。
- **颜色**：`ColorDialog::Pick(owner, initial, opts)`（`ChooseColor`），支持预置自定义色。
- **可选宏** `ZUFYUI_ENABLE_COMCTL_V6`：定义后本库注入 Common Controls v6 的 manifest 依赖（`ChooseColor` / `MessageBox` 等主题化）；因 manifest 是**应用级**的，**默认不开**，由应用自行决定。

**稳定性 / 正确性修复**
- 渲染线程结构修复：`Present1` 移出 `renderLock_`（`gpuLock_` 护交换链/设备资源）；`PageHost` 过渡态 / `pages_` 变更统一加锁；弹窗首次显示 `RenderNowSync` 同步出帧；新增库内错误信号 `UIZSignals::Error`（菜单/窗口/合成后端创建失败会上报，不再静默）。
- **光标**：新增"期望光标"跟踪，`WM_SETCURSOR` 按悬停元素回设，修控件自设光标被反复重置导致的闪烁。
- **悬停穿透**：有菜单打开或模态屏蔽时，主窗口元素不再悬停。
- **TreeView 首列**：空间不足时依次隐藏 图标 / 勾选 / 三角，并把文字起点压回列内、文本以**省略号**显示（不再整条消失）。
- **TrayIcon**：回调消息号不再与 `WM_RENDER_TICK` 撞号；`MenuWindow` 创建失败不再静默。

- 版本 **1.15.0 → 1.16.0**。

### 2026-10-03 — 数据视图虚拟化 + 跨线程并发收口（v1.15.0）

**数据视图（ListView / TableView / TreeView）虚拟化**
- 改为**按视口虚拟化**：只对可见行创建 / 布局 / 绘制单元格（池化复用 Label），**百万级数据**不再因行数爆炸。`ListView` / `TableView` 新增：
  - **隐藏**：`SetItemHidden` / `IsItemHidden` / `ClearHidden`；
  - **筛选**：`SetFilter(pred)`（谓词按源行号）/ `ClearFilter`；
  - **可见序排序**：`SetViewComparator` + `SortView` / `ClearViewSort`；
  - **两套坐标**：`VisibleCount` / `SourceOfVisible` / `VisibleOfSource` / `TextAtVisible` / `SetSelectedVisible` / `GetSelectedVisible`（可见序），其余既有 API 一律**源行号**。
- `ListView` 数据 API 统一为 **`*Item*`**（`SetItemCount` / `SetItem` / `AddItem` / `SetItemHidden` / `SetItemToolTip` / `GetItemText` 等），移除重复的 `*Row*`。
- `TreeView`：新增 **`BeginUpdate` / `EndUpdate`**（批量重建可见列表，消除逐个 `AddRoot/AddChild` 的 O(N²)）、**`SetNodeText` / `GetNodeText`**（按列写文本，空列自动补 Label）、**`SetNodeTooltip` / `GetNodeTooltip`**。
- **`GetChildren` 纯读化**：所有容器的子元素列表统一在「更新阶段」由 `RefreshChildren()` 重建，`GetChildren()` 只读——render 线程不再于渲染期改元素树。

**跨线程并发收口（独立渲染线程 架构 B）**
- **窗口析构 UAF 根治**：引入脱离 `this` 内存的**生存令牌**（`alive` + `inFlight`）；render 线程批处理前先 pin，析构置 `alive=false` 并**等 `inFlight` 归零**（`condition_variable`，不烧 CPU）后才拆卸。
- `ComboBox` / `TabView` / `TreeView` 等**输入与数据变更**统一持 `renderLock_`；补 `Window::OnMouseUp` 锁（修 `UpdateHover → OnMouseEnter/Leave` 的 hover 动画字段竞态）。
- `g_imageDeviceEpoch` / `frameRateLimit_` / `windowId_` 改**原子**；`AppCore` 窗口注册表加 `shared_mutex`；`WM_SIZE` resize 请求打包成 64 位原子；`~UIElement` 从待重绘集合反注册；字体缓存改**事件驱动**（`GetFontFormat` 快路径无锁，不再每帧拷贝 `wstring`）；`ComboBox::overlayConn_` 断连改由 UI 线程执行。
- **丢帧修复**：`renderRequested_` 在帧处理完后清除，并补偿一次唤醒，消除「去抖窗口丢唤醒 → 多等一帧到 WM_TIMER」。

**ComboBox 修复**
- 下拉**几何统一**（`UpdateListGeometry`，UI 与 render 共用）：命中区 / 箭头方向不再用「上一帧」的值。
- **禁用状态跨过滤持久**（内部按源索引存储）；新增源索引选中 API `SetSelectedSourceIndex` / `GetSelectedSourceIndex` / `SourceIndexOf`。

**其它修复**
- `TreeView`：`Clear()` 清可见索引映射；`GetNodeAtY` 表头不再误判；`VK_UP/DOWN` 首末回绕；列布局改用版本号判断（不再每帧算列签名）；`rootDecorated_=false` 时根节点箭头与命中区保持一致。
- `TabView`：`AddTab/InsertTab/RemoveTab/ClearTabs` 在选中变化时补发 `SelectionChanged`。
- `TextBox::Copy/Paste` 用所属窗口 `HWND` 打开剪贴板。

- 版本 **1.14.2 → 1.15.0**。

### 2026-10-02 — 修复 A1「双驱动」占用翻倍 + A3 帧率上限（v1.14.2）

- **修复（关键）**：A1 的 vblank tick 与旧的 `WM_TIMER → HasRenderWork → InvalidateRect → WM_PAINT` 在动画期间**同时驱动**，各触发一次 `AdvanceFrame + RequestRender` → **每 vblank 可能出两帧 → GPU/CPU 翻倍**（这就是"稳了但更耗"的根因）。现**动画期间 `WM_TIMER` 让位给 tick，不再插 `InvalidateRect`**；非动画期（tooltip / 标题轮询 / 一次性重绘）仍走 `WM_PAINT`。
- **A3 帧率上限**：`Window::SetFrameRateLimit(fps)` / `GetFrameRateLimit()`，静态 `Window::SetDefaultFrameRateLimit(fps)` / `GetDefaultFrameRateLimit()`。**`0` 或未设 = 跟随显示器刷新（默认，不改变现状）**；`>0` 限制动画平均出帧率。实现用 `detail::NowMs()`（QPC 单调毫秒）+ `detail::PreciseSleepMs()`（高精度 waitable timer，不可用退化 `Sleep`），在合成前补齐间隔。demo 加了 `win.SetFrameRateLimit(0);`（改成 `60` 即可测降占用）。
- 版本 **1.14.1 → 1.14.2**。

### 2026-10-02 — A1 帧节拍：动画续帧去 WM_PAINT 往返（消 120/60 抖动）+ 恢复不定态 ProgressRing 演示（v1.14.1）

- **A1 帧节拍（`ZUFYUI_VBLANK_CLOCK`，默认 1）**：动画续帧不再走 `ContinueFrame → InvalidateRect → WM_PAINT`——WM_PAINT 只在队列无更高优先级消息时才合成，会被输入消息推迟，**帧开始时刻方差大 → `120↔60` 抖动**；改为渲染线程直接 `PostMessage(WM_RENDER_TICK)` 让 UI 线程跑 `AdvanceFrame()`（从 `OnPaint` 抽出的「布局 + 动画 + 收集活跃动画」），并用 `frameTickPending_` 去抖防积压。置 0 回退 v1.14.0 行为。
- 抽出 `Window::AdvanceFrame()`，`WM_PAINT` 与新的 tick 共用；`DwmFlush` 节拍不变（present 仍对齐 vblank）。
- **恢复 demo「新控件B」页的不定态 `ProgressRing`（持续旋转）**——v1.14.0 阶段 0 误删（那是功能演示，不是临时诊断件）。
- 版本 **1.14.0 → 1.14.1**。

### 2026-10-02 — 独立渲染线程（架构 B）+ 悬停重绘优化（v1.14.0）

**独立渲染线程（架构 B）**
- **渲染从 UI 线程剥离**：新增进程级 render 线程负责**合成 / `Present1` / `DwmFlush`(vblank) 节拍**；UI 线程只做消息、输入、布局、动画，并用**去抖**的 `RequestRender()` 标脏唤醒 render。
- **共享设备、各用各的上下文**：`ID2D1Device` 与 DComp / 交换链在 UI 线程建；render 线程自建自己的 `ID2D1DeviceContext`；元素缓存从 `ID2D1BitmapRenderTarget` 改为 **device 作用域的 `ID2D1Bitmap1`**（两遍式：先在独立 DC 把脏缓存画好，主帧只 blit），跨 DC 共享成立。
- **跨线程正确性**：DC 操作段用 `renderLock_` 串行（节拍在锁外，UI 不被卡帧）；`WM_SIZE` 只置 pending、由 render 线程锁内 `ResizeBuffers`；`WM_DPICHANGED` 持锁串行重建；device lost 走「render 检测 → 暂停 render → 回 UI 线程重建 → 恢复」；最小化不出帧。
- 编译期开关 **`ZUFYUI_RENDER_THREAD`（默认 `1`）**；设为 `0` 退回原单线程 `WM_PAINT` 路径。

**悬停重绘优化（降 CPU）**
- 修「在按钮列表（`ListView`）空白处移动鼠标也持续占 CPU」：根因是 `ListView::OnMouseMove` **每次移动都无条件 `RequestRepaint()`**（不管悬停项是否变化、是不是空白）→ `pendingRepaint_` 恒非空 → 每帧整窗重合成。
- 同类修复 `ComboBox` 下拉、`DataViewer` 网格、`TreeView`：**只在悬停状态真的变化时**才重绘（悬停高亮行为不变）。

**健壮性**
- `TabView` / `ProgressRing` / `SplitView` 的 `Draw` 增加 `arrangedRect_` 非有限值守卫，避免布局未就绪 / 退化尺寸触发 Direct2D 几何断言。
- 版本 **1.13.0 → 1.14.0**。

### 2026-10-01 — 菜单重构：弹出层继承 Window（根治每次 +90MB）+ 窗口底层开放

**菜单（重要架构重构）**
- 右键 / 独立 / 子菜单的弹出层改为**继承 `Window`**（`MenuWindowBase : Window` + `MenuWindow : MenuWindowBase`），走 **DComp + 进程级共享 D3D/D2D 设备** —— **根治「每弹一次菜单约 +90MB」**（旧实现是 `WS_EX_LAYERED + UpdateLayeredWindow + DIB + 自建 D2D 工厂/DC 渲染目标`，每个菜单一套软件渲染设备）。
- 柔阴影、圆角、渐显、屏幕边缘避让、点外/Esc 关闭、子菜单延时开/收，全部保留。
- 弹出层 `WM_MOUSEACTIVATE → MA_NOACTIVATE`、`WM_NCACTIVATE → FALSE`（拒绝激活），点击它们不再让主窗口收到伪 `WM_KILLFOCUS`（这是「点菜单项不触发、直接关闭」的根因）。
- `MenuWindowBase` 可继承 → 用户可用它做**自定义浮层**（flyout / 面板）。

**窗口底层开放（新）**
- 创建参数可重写：`GetCreateStyle` / `GetCreateExStyle` / `GetCreatePos` / `WantDwmChrome` / `WantBackdrop`。
- 消息拦截：`OnWindowMessage`（万能入口，返回 true 拦截）+ `OnWindowMessageHandled`（旁路观察）+ `OnWindowClosing`。
- 自绘：`RenderContent(ID2D1DeviceContext*)`；`SetContentOpacity`（整窗不透明度，弹窗渐显）。
- `Window` 现为**可继承**（虚析构 + 上述虚函数）。

**其它**
- 菜单键盘：`↑/↓/Home/End`、`Enter`、`Esc`、`←/→` 子菜单、菜单项快捷键（`Ctrl+C` 等）；`Tab` 关菜单。
- ToolTip：修「文字画到框外」（布局宽/高夹到渲染目标范围 + 省略号 + 截断裁剪）。
- **修复崩溃**：菜单项回调里弹模态框（`MessageBox` 等）导致的 use-after-free —— `Window::WndProc` 加**自毁保护**（`HandleMessage` 期间窗口对象可能被析构，之后只按 HWND 判断、不再碰 `self`）；菜单项回调**延迟到本帧消息处理之后**再触发（`detail::PostToUIThread`，`shared_ptr` 保活），彻底避开"在消息栈内被析构"。

**数据视图 / 文档（v1.10.0）**
- 数据视图新增坐标换算辅助 `ContentToLocalX/Y` + `LocalToContentX/Y`（把散落的 `arrangedRect_.x - Snap(scrollOffsetX_)` 收敛到一处）。
- 核对确认：数据变更方法（`SetRowCount` / `SetColumnCount` / 增删行列 / `SetItem` / `AddItem`…）内部均已自动 `InvalidateLayout` + `RequestRepaint`；容器 `AddChild`/`SetParent` 自动标脏——**无需手动 `MarkChildrenDirty`**。
- 文档补充「窗口生命周期与语义」（`Show` / `RunModal` / owned / `shared_ptr`）。
- 版本 **1.9.6 → 1.10.0**。

**内部健壮性 / 性能（v1.10.1）**
- **进程级 DPI 感知**改到静态初始化阶段（早于 `main`、早于任何窗口）——原先放在 `Window::Create` 里、且忽略返回值，若进程先建过别的窗口就会静默失败、全进程坐标皆错。
- `Window::Create` 增加 `x` / `y` 位置参数（默认 `CW_USEDEFAULT`；未传时仍可由 `GetCreatePos` 覆盖）。
- `ListView` 子元素缓存改用**逐字段比较**——原来的浮点 key（`项数×1e6 + 行高×1e5 + …`）字段区间本身就会重叠，上万项时丢精度必撞。
- `TreeView::TreeNode::parent` 改 `std::weak_ptr`（弱引用断环），勾选沿父链直接 `lock()`，去掉每层一次 `FindNode` 的全树搜索（原 O(n·d)）。
- 系统噪点贴图缓存 **module 句柄 + 解码后的 WIC 位图**：DPI 变化不再重复 `LoadLibrary` + WIC 解码。
- `ImageDeviceCache::Get` 把 GPU 上传（`CreateBitmapFromWicBitmap`）移出锁（双检）。
- `ComboBox` 展开列表改**按需连接**全局 `DrawOverlay`：未展开的 ComboBox 不再每帧空跑。
- `Label::Draw` / `Label::MeasureOverride` 走 `FontManager` 布局缓存（缓存 key 增加**对齐 / 行距 / 多行**；Ellipsis 的截断结果按**原文本**缓存，命中即跳过整段截断计算）。最高频控件路径，表格里放大收益。

**稳定性修复（v1.10.2）**
- **文本布局缓存返回值从裸指针改为强引用 `ComPtr`**。`GetRawLayout` / `GetDisplayLayout` / `GetStyledLayout` / `GetStyledDisplayLayout` 之前返回缓存内部的**裸借用指针**，而有界 FIFO（上限 400、一次淘汰 1/4）可能在"取到指针"与"使用"之间把条目释放 → 悬垂（大规模表格 + 高频刷新时表现为 `Label::MeasureOverride` → `GetMetrics` 的访问冲突）。现在调用方持有强引用，条目即使被淘汰、对象也不会失效。
- `FontManager` 的工厂初始化、`formatCache_`、`layoutCache_` / `layoutFifo_` 统一加 `std::mutex` 保护（防御未来可能的跨线程调用）。

**稳定性 / 健壮性修复（v1.10.3）**
- **`MenuWindow` 资源泄漏**：其画笔 / 文本格式 / 描边样式是裸指针成员（不走 `rootElement_` 链），每次打开菜单都会漏一套 D2D/DWrite 资源；新增 `~MenuWindow()` 显式 `Release()` 全部。
- **`UIElement::SetParent`**：解绑到 `nullptr` 时旧父的 `childrenDirty_` 不置脏 → 旧父子元素列表缓存不失效；现在旧父、新父都置脏。
- **`UIElement::AttachWindowRecursive`（基类）**：默认递归 `GetChildren()`，修复普通控件被移动后子树 `windowId_` 不更新的问题（此前只有容器 override 才递归）。
- **`WndProc` 自毁保护**：判据补充 `GWLP_USERDATA == self`，并在 `WM_NCDESTROY` 清空 `GWLP_USERDATA`，覆盖 HWND 号被复用的情形。
- **`TableView` / `TreeView` 子元素缓存**：列宽校验从"列宽总和"改为**顺序敏感哈希**，修复交换两列宽度后缓存不失效（单元格文字停在旧位置）。

**新增控件 / 滚动条抽离（v1.11.0）**
- **图标系统 `FontIcon` + `Icon`**（新头 `ZufyUIIcons.h`）：**枚举值即字体码点**；Win11 `Segoe Fluent Icons` / Win10 `Segoe MDL2 Assets` 运行期自动回退；字形 layout 走 `FontManager` 全局缓存。
- **`TabView` 页签**：顶部横向紧凑页签（文字居中 + 选中浅蓝底 `#D6E8FB` + 下划线指示器 + 悬停 + 圆角边框）；可选关闭 ×（悬停变深色）；内容用内建 **`PageHost`** 托管 → 切换**复用过渡动画**；溢出时出现 **◀/▶ 按钮**（按能否再滚显隐）+ **底部横向滚动条**；滚轮只在页签条上滚动页签；关闭页签时后续页签**平滑移动**。
- **`RadioButton` + `RadioGroup`**：圆形单选；**组内互斥**（显式成组，不靠父容器推断）、**横/纵**两种方向、**组整体键盘导航**（自动跳过禁用项）、选中**整行浅蓝底 + 左侧竖条**；`SelectionChanging` 可否决、`SelectionChanged` 信号 → 支持自定义互斥/联动。
- **`ScrollBar` 抽成独立可复用控件**（从 `ScrollViewer` 提炼）：自带**悬停扩张 + 空闲缩小**（默认 2 秒缩成细线）、**回调式**数值（拖动跟手 / 点轨道平滑）；`ScrollViewer` 与 `TabView` 共用同一个类。

**新增控件 / 体验（v1.12.0）**
- **`ProgressRing` 环形进度**：确定值（弧 + 值变化缓动）/ 不确定值（头部每周期整整 2 圈 + 弧长呼吸，**不跳变、尾端不倒走**）。
- **`NumberBox` 数字输入 / Spinner**：内部 `TextBox` + 字符过滤 + **关闭 IME**；右侧（**框内**）叠上/下步进与**清除 ×**（值 ≠ 默认值时出现，点击恢复默认值）；**空文本 → 错误**（**控件自身行为**）；`ValueChanged`（提交）/ `TextChanged`（实时校验）；超范围提交时夹到 `[min,max]`。
- **`SplitView` 两栏分栏**：可拖动分隔条（圆角 + 悬停高亮）；拖动**只重新标记两栏**（不是重排整个控件）；两栏各自按**出血**裁剪（`SetClipRect(栏矩形 ± bleed)`）；多栏用**嵌套**实现。
- **`TextBox`**：新增**底部蓝色指示器**（替换下边框、与圆角融合）、**错误态**（`SetError`，整体变红、**边框粗细不变**）、**IME 开关**（`SetImeEnabled`）；只读**不显示光标**（仍可选中）。
- **`ScrollBar`**：抽成独立可复用控件；空闲 2 秒缩小、悬停恢复 + 悬停动画。
- **修复**：容器（`LayoutHost` / `SplitView` / `NumberBox`）此前**没有把动画 tick 递归下发给子控件** → 子控件的悬停/翻页等动画不跑；现已补齐。

**帧节奏修复 · 动画丝滑（v1.12.1）**
- **现象**：帧率测着是 60，**肉眼却像 30–40**（"卡卡的"）。
- **根因**：**帧间隔不均匀**（不是帧率低）。`WM_TIMER` 里排队 `InvalidateRect` → `WM_PAINT` 会被鼠标/键盘消息**插队**，帧开始时刻漂移，再被 `Present1(1)` 量化成整 vblank 的错位；叠加定时器（~15.6ms）与 vblank（16.67ms）天生错位 → 周期性微顿。
- **修法（两处，都很小）**：
  1. `WM_TIMER` 里改用 **`RedrawWindow(…, RDW_INVALIDATE | RDW_UPDATENOW)`** —— **同步**触发 WM_PAINT，绕过消息队列被插队；
  2. `OnPaint` **在 `Present1(1)` 返回后立刻排下一帧**（`InvalidateRect`）—— 让节拍由 **vblank** 决定，而不是定时器。
- **效果**：主观帧率显著变顺，动画接近原生 WinUI。

**右键菜单 / CPU 修复（v1.12.2）**
- **修「主窗口有持续动画时右键菜单完全不出现」**：根因是 **`WM_PAINT` 的检索优先级高于 `WM_TIMER`** —— 主窗口 present 循环每帧发一个 `WM_PAINT`，把菜单窗口的**淡入定时器**和它自己的 `WM_PAINT` 一起饿死 → 菜单永远停在透明度 0（看起来"没弹出来"）。改为**显示时立即置为不透明 + `RedrawWindow(RDW_UPDATENOW)` 同步画一帧**，不再依赖被饿死的定时器。（副作用：菜单**不再淡入**，改为即时出现 —— 为了在持续动画下可靠显示。）
- **降 CPU**：`HasRenderWork()` 去掉「鼠标停在任何带 tooltip 的元素上就恒为 true」的判据 —— 它会让定时器**每 16ms 全窗重绘一次**。tooltip 的 500ms 延迟与渐显本来就由定时器里的 `UpdateTooltip()` 推进，不需要靠"重绘"驱动。
- **降 GPU**：不再把整棵「活跃动画集合」（一个转圈圈会带出十几个祖先容器）每帧塞进 `pendingRepaint_` —— 实测那会导致整窗每帧重新合成（约 10% GPU）。
- **帧节奏**：`WM_TIMER` 回到 `InvalidateRect`（去掉上一版的 `RDW_UPDATENOW` 同步画），避免与 present 驱动**叠成"每帧画两遍"**、还堵消息泵；present 驱动下一帧的门控从 `HasRenderWork()` 改为「确有动画在跑」，避免自持死循环饿死 `WM_TIMER`（否则 tooltip 不弹）。
- **菜单**：`MenuWindow` 里 `GetFactory` 的 `AddRef` 未配对 `Release`（每次菜单漏一个 factory 引用）；同一子菜单**已展开时不再重复展开**。
- **控件**：`TabView::LayoutStrip` 加**零尺寸守卫**（避免零宽高下的异常排列）；`ProgressRing` 改 `UseCache()=false`（每帧都变，缓存只会白重建一遍）；`NumberBox::ResetToDefault()` 恢复默认后**清除错误态**并触发 `TextChanged`。
- 版本 **1.12.1 → 1.12.2**。

**框架 Timer / Label 图标 / 页签用 Label（v1.13.0）**
- **框架 `Timer`（信号通知）**：`Window::CreateTimer(ms)` → `std::shared_ptr<Timer>`，`Timer::Tick` 是 `ZSignal<>`；底层仍是 `WM_TIMER`，但 **id 用框架保留段（`0x7F00+`）**，不干扰库内部定时器与应用自定义 id；**窗口先析构自动解绑**、Timer 先析构自动 `Stop`+注销。
- **`Label` 内置字体字形图标**：`SetIcon(Icon[,size])` / `SetIconColor` / `GetIcon`（复用原「图片图标」槽位；`size<=0` 跟随字号；颜色默认取文字色；**只设图标无文字 = 纯图标标签**）；「图标 + 文本(+子控件)」作为**一个整体**做左右对齐（按钮里图标与居中文字贴在一起）。
- **图标系统下沉到核心**：`Icon` / `IconGlyph` / `IconFontFamily` 从 `ZufyUIIcons.h` 移到 **`ZufyUIWidgets.h`**，任何控件都能直接用；`FontIcon` / `MakeFontIcon` 仍在 `ZufyUIIcons.h`。
- **`Button` 转发图标**：`SetIcon` / `GetIcon` / `SetIconColor`（转发给内部 `Label`）。
- **`TabView` 页签标题改为 `Label`**：`AddTab(shared_ptr<Label>, …)` / `SetTabLabel` / `GetTabLabel`（`wstring` 重载保留为便捷写法）→ 页签天然支持图标。
- **`ScrollBar::ShrunkWidthRatio`**（默认 `0.30`）：宿主据此留边；`TabView` 的「标签条 ↔ 内容」间距改为「细线粗细」。
- **帧循环改进**（针对「动画期间定时器/弹窗被饿死」）：present 自续前先**派发到期的 `WM_TIMER`**（修定时轮询不准时）；并新增**让位闸门** `HasSiblingWindowNeedingPaint()`（`EnumThreadWindows` + `GetUpdateRect` 精确判据）——本线程若有其它窗口正等着出画，本轮**不给自己排帧**，避免其重绘被无限期推迟。
- **菜单打开淡入恢复**（`ShowAtPoint`：先同步画一帧把内容渲染出来，再 `SetContentOpacity(0)` + 淡入；WM_TIMER 不再被饿死）。
- 版本 **1.12.2 → 1.13.0**。

### 2026-09-26 — 托盘 / 任务栏 / 菜单增强 + 应用身份自注册

**菜单**
- 重做右键菜单为**分层窗口 + 自绘柔阴影 + 圆角 + 渐显**；修复「第二次弹不出」（根因：勾选对勾的 `ID2D1StrokeStyle` 静态跨工厂复用 → `EndDraw` 报 `D2DERR_WRONG_FACTORY`，改为随实例工厂创建/释放）。
- 菜单项增强：`id` / 勾选 / 单选 / 默认项（加粗 + 回车）/ 危险项（红字）/ 快捷键提示 / 禁用；逐项 `bgColor` / `textColor` / `font`；`Menu::font` / `SetDefaultFont`。
- **动态菜单工厂** `UIElement::SetContextMenuFactory`（每次右键现搭）+ `SetContextMenuEnabled`。
- 独立弹出 `Menu::ShowAt` / `ShowAtCursor`（不绑定窗口，托盘菜单用）；开关菜单互斥。
- 悬停高亮改为半透明叠加（自定义底色上仍可见）。

**托盘 / 任务栏 / 图标**
- `TrayIcon`（`Shell_NotifyIcon` v4）：悬停 / 点击 / 右键 / 双击、徽章（自绘合成）、气泡通知（`ShowBalloon`，`BalloonIcon` 可选 None/Info/Warning/Error/Custom，支持实时 / 静音）；`explorer` 重启自动重加。
- 任务栏：进度（`SetTaskbarProgress`）、覆盖徽章（`SetTaskbarOverlayIcon`）、缩略图工具栏（`SetThumbButtons`，`Image` 版自动建 `HIMAGELIST`）、跳转列表（`SetJumpList`，Tasks + 分类 + 最近）。
- `Window::SetAppIcon`（统一原生大/小 + 类图标 + 自定义标题栏）、`ShowActivate`（四模式）、`Flash`（`FLASHW_ALL`）；`TitleBar` 图标徽章 / 进度。
- `Image::ToHICON` / `CopyPixelsBgra`。

**数据视图**
- `ListView::ItemRightClicked(row)` + `GetContextRow()`；`TableView::CellRightClicked(row,col)` + `GetContextRow()/GetContextColumn()`，支持列表/表格右键菜单。

**应用身份自注册（新）**
- 声明 `AppInfo{ displayName, aumid, icon }` + `RegisterApp(...)`（自由函数 / `Application::RegisterApp` 转发）：统一进程 AUMID，让 toast / 跳转列表 / 任务栏分组归属同一身份。
- **需显式授权宏 `ZUFYUI_ALLOW_APP_REGISTRATION`**；授权后写注册表 `HKCU\...\AppUserModelId\<AUMID>`（DisplayName + IconUri）+ 把图标缓存到 `%LOCALAPPDATA%\ZufyUI\AppReg\<AUMID>\app.ico`，**进程退出清理缓存与注册表项**；未授权则只设 AUMID、零副作用。

**构建**
- 引入预编译头 `pch.h` / `pch.cpp`（改 demo 的编译 ~1.1s）；`Release` 关闭调试信息；`Debug` 补 `/bigobj`。

> 说明（历史）：菜单弹出层早期走「分层窗口 + 软件渲染目标」且每个菜单自建 D2D 工厂 → 每弹一次约 +90MB；**自 v1.8.0 重构（`MenuWindowBase : Window` + DComp + 进程级共享设备）已根治**。保留此条仅作历史记录。

### 2026-09-20 — 性能优化 + 背景 API 收敛（v1.9.6）

- **性能**：切页内存峰值 300–400MB → **~30MB 封顶**；布局机制重构（DesiredSize 缓存 + 两级脏位，去掉"布局失效即全清缓存"、切页不再全量重排）；拖动/缩放期间不再每帧整树命中检测；**全局文本布局缓存**（跨控件共享）+ `Label` 省略号改二分；去每元素 `GetDpi()`。
- **背景 API 收敛为"背景层三选一 + 叠加色"**：`Backdrop` 只有 `None / Acrylic / Mica`；**删除 `BackdropMode`**；删除 `ReloadAcrylic/ReloadMica`；新增 `SetBackgroundParams(层, BackgroundParams/AcrylicPreset)` 与 `AcrylicParams`/`MicaParams`。亚克力/云母一律由 ZufyUI 自己实现，**Win10 与 Win11 效果一致**。
- **数据控件**：`ListView` 新增 `BeginUpdate/EndUpdate` 批量增删。
- **一批修复**：排序补发 `SelectionChanged`、`ComboBox` 过滤保留选中、`TextBox` 撤销栈、`CaptionButton` 按下行为、滚动条除零守卫、图像缓存加设备代次等。

### 2026-09-19 — 1.8.0 后续修复与完善（v1.8.1）

**背景**
- DComp 亚克力背景层改为**可运行时重建**（新增 `UpdateDCompBackdrop()`）：`SetBackdrop` / `SetBackdropMode` 在窗口创建后再切换也会生效；`Acrylic → Mica/其它` 时会正确清除旧背景层（不再露底/发黑）；设备丢失重建后也会重新挂上。

**窗口**
- 新增 `Window::SetTitle(const std::wstring&)` 与 `Window::SetIcon(HICON bigIcon, HICON smallIcon)`（原生标题栏；自定义标题栏请用 `TitleBar::SetTitle`）。
- `SetCustomTitleBar` 会套用当前 `SetTitleBarVisible` 状态，消除"先隐藏再装栏"的不一致。

**信号（连接）**
- `Connection` 改为 **Qt `QMetaObject::Connection` 风格的被动句柄**：可拷贝、**析构不再自动断连**；`UIElement::Connect(...)` 现在**返回 `Connection`**，忽略返回值安全，需要单独断开时 `auto c = elem->Connect(sig, slot); … c.disconnect();`。自动断连仍由元素的 `ConnectionGroup` 负责（`ImageManager` 的 DeviceReset 订阅同样改走 group）。移除冗余的 `autoConnections_`。

**数据视图 / 控件**
- `TableView` 单元格键由 `(long long)row*10000+col` 改为 `(uint64)row<<32 | col`，修列数 ≥ 10000 时键冲突（`cellSel_` / `cellTextColors_` / `cellTips_`）。
- `ListView::MoveItem` 现在会触发 `SelectionChanged`（并 `EnsureVisible`）。
- `ComboBox` 选项宽度加缓存（仅数据变化重算），`SetToolTip` 移出 `Measure`（去每帧测量与副作用）。
- `ScrollViewer` 内容裁到视口（新增 `UIElement::SetClipRect`），不再画到滚动条下面；滚动条本身不受影响。

**其它**
- `PageHost` 新增过渡缓动 `TransitionEasing { Linear, EaseInOut, EaseOut }`，默认 `EaseInOut`（缓入缓出，平滑）；`SetTransitionEasing` 切换。
- 进程 DPI 感知只设置一次；删除 `D2DERR_RECREATE_TARGET` 死判断。
- **修复内存泄漏**：`AppCore::dqController_` 改用 `ComPtr` 持有并释放。
- demo：移除独立的"自定义标题栏窗口"（主窗口已是自定义标题栏）。

### 2026-09-19 — 渲染迁移到 DirectComposition + 背景/信号 API 重整（v1.8.0）

**渲染：迁移到 Direct2D 1.1 + DXGI flip SwapChain + DirectComposition**

- `Window` 不再使用 `ID2D1HwndRenderTarget`，改为 `ID2D1DeviceContext` + `IDXGISwapChain1`（`CreateSwapChainForComposition`）+ DComp 视觉树，窗口加 `WS_EX_NOREDIRECTIONBITMAP`，内容经 DComp 提交、支持逐像素透明。
- `AppCore` 进程级共享 `ID3D11Device → IDXGIDevice → ID2D1Device` 与 WinRT `ICompositor`，多窗口复用。
- 设备丢失/DPI 变化/尺寸变化走统一的资源丢弃与重建（`DiscardDeviceResources` / `ResizeSwapChain`），并新增 `DeviceLost` / `RenderingError` 信号。

**亚克力：改用 DComp `HostBackdropBrush` + 高斯模糊**

- 亚克力由 DComp 背景层（`ICompositor3::CreateHostBackdropBrush`，回退 `ICompositor2::CreateBackdropBrush`，外包高斯模糊效果）采样宿主背景绘制，配合 `DWMWA_USE_HOSTBACKDROPBRUSH` + `AccentState(HOSTBACKDROP)`；不再依赖会随窗口框架失效的 `DWMWA_SYSTEMBACKDROP_TYPE`。
- 附带手写的 `IGraphicsEffect` / `IGraphicsEffectD2D1Interop` 封装（无需 Win2D），依赖新增 `d2d1effects_2.h` 与 `dxguid.lib`。

**背景 API 重整（表示“要什么” vs “用什么 API”）**

- 新增 `Backdrop { None, Normal, Blur, Acrylic, Mica, MicaAlt }`：表示**要什么效果**。
- `BackdropMode { Auto, System, Accent }`：表示**用什么 API 实现**。
- `SetBackdrop(Backdrop, tint = 0)` / `GetBackdrop()`、`SetBackdropMode` / `GetBackdropMode()`。
- 删除旧的 `WindowBackdrop` / `SystemBackdropMaterial`（含义与命名混淆）。

**回调 → 信号（统一用信号槽）**

- `UIElement` 的事件由裸 `std::function` 成员改为信号：`MouseEnter / MouseLeave / MouseMove / MouseDown / MouseUp / KeyDown / KeyUp / Char / Focused / Blurred`。
- `MenuItem::Clicked`、`CaptionButton::Clicked`（默认行为由 `DefaultTitleBar` 接线，自定义标题栏可自行连接/拦截）。
- 新增 `Window::Closing`（`ZSignal<bool*>`，槽可置 `*cancel=true` 取消关闭，用于“关闭前询问保存”）、`Window::BackdropUnsupported` / `Window::DeviceLost` / `Window::RenderingError`。
- 全局 `UIZSignals::DeviceReset`：渲染设备资源被丢弃/重建时触发，供订阅者清理按设备缓存（`ImageManager` 据此清图像位图缓存，修复旧渲染目标指针悬垂与位图泄漏）。
- 删除 `SetBackdropUnsupportedHandler` / `SetDeviceLostHandler` / `SetRenderingErrorHandler`。

**窗口**

- `Window::Create` **不再自动显示**，何时显示由应用 `Show()` 决定。
- 自定义标题栏新增**每个按钮**的启用/可见控制：`TitleBar::GetButton / SetButtonEnabled / IsButtonEnabled / SetButtonVisible / IsButtonVisible`；`DefaultTitleBar` 便捷封装 `SetMinimizeEnabled / SetMaximizeEnabled / SetCloseEnabled` 及对应 `...Visible`。
- `DWMWA_BORDER_COLOR` 默认改为系统默认（不再硬编码灰色）。

**修复与清理**

- 组合框弹出列表的 hover/点击判定改用与绘制一致的宽度（`ListWidth()`），修右侧超出区域点不到。
- `TableView::SortByColumn` 排序后同步重映射 `checkedRows_`。
- 双击判定改用系统 `GetDoubleClickTime()`（三处）。
- `ScrollViewer::Arrange` 用 `SetVisibleNoInvalidate()` 避免布局循环；`DrawTextWithEllipsis` 截断由 O(n²) 改为二分。
- `MenuWindow` 多显示器定位改用 `MonitorFromPoint` + `GetMonitorInfo`。
- 清理多项兜底/临时逻辑（`PageHost` 调试特例、无用的 `animationIdleFrames_` 等）。

**测试程序（`ZufyUI.cpp`）**

- 主窗口改为**自定义标题栏**。
- 移除独立的小工具窗口，多窗口 / owned / 模态演示移入主窗口的**“多窗口”页**。
- 版本号提升到 **1.8.0**（新增 `ZufyUI_VERSION_STRING` 等宏，demo 标题引用）。

### 2026-09-16 — 自定义标题栏（ZufyUIWindowTool）与背景三模式

**新增：自定义标题栏（新文件 `ZufyUIWindowTool.h`）**

- `TitleBar` / `CaptionButton` / `DefaultTitleBar`：窗口级控件，作为“不参与布局”的覆盖控件由 `Window::SetCustomTitleBar` 安装；传 `nullptr` 恢复原生标题栏。
- 三件套用系统图标字体绘制（`Segoe Fluent Icons` / `Segoe MDL2 Assets`，码位 `E921/E922/E923/E8BB`），带 **hover/pressed 渐变**，关闭悬停红 `#C42B1C`；按钮在 `WM_NCHITTEST` 报告为 `HTMINBUTTON/HTMAXBUTTON/HTCLOSE`，从而启用系统 **Snap Layouts**；点击在 `WM_NCLBUTTONUP` 处理；标题栏区域为**拖动区域**（拖动 / Aero Snap / 双击最大化交给系统）。
- 标题栏与按钮**不参与 Tab 焦点**；默认 `DrawAfterLayout`、`UseCache`（仅状态变化重绘）。
- 便捷设置：`SetTitleBarVisible`、`SetButtonsEnabled`、`SetButtonWidth/Height`、`SetRightMargin`、`CaptionButton::SetAnimationSpeed` 等。

**新增：布局参与 / 拖动机制（`UIElement`）**

- `LayoutParticipation { Normal, DrawBeforeLayout, DrawAfterLayout }`：不参与布局的元素由 Window 在正常布局树**之前/之后**单独绘制；布局与 `ComposeImpl` 子递归都会跳过它们。
- 拖动区域：`SetDraggable / SetDragRegion / CollectDragRegions`；Window 每帧收集并交 `WM_NCHITTEST`（返回 `HTCAPTION`）。

**新增：背景三模式**

- `BackdropMode { Auto, Acrylic, SystemBackdrop }` + `SystemBackdropMaterial { Auto, Mica, MicaAlt, Acrylic }` + `SetBackdropUnsupportedHandler`（运行时不受支持的回调）。
- `SystemBackdrop` 走 Win11 `DWMWA_SYSTEMBACKDROP_TYPE`；不支持时回调并回退 `AccentState`。

**窗口 / 边框修复**

- 分屏（Snap）状态保留 DWM 边框与阴影：`WM_NCCALCSIZE` 只内缩**被吸附到工作区边缘**的那几条边（内缩量取 `DWMWA_VISIBLE_FRAME_BORDER_THICKNESS` 的实际厚度），最大化不内缩；最大化/还原/分屏状态变化时发 `SWP_FRAMECHANGED` 重算框架。
- 最大化时贴顶下拖可还原窗口；关闭键位置与原生一致。

**演示**：`ZufyUI.cpp` 新增“自定义标题栏窗口”。

**已知限制（重要）**

- ZufyUI 当前渲染在 `ID2D1HwndRenderTarget`（不透明重定向表面）上，**无法显示 DWM 系统材质**：`BackdropMode::Auto` 目前在 Win10/Win11 都走 `AccentState`；`SystemBackdrop` 模式在渲染目标迁移到 **DirectComposition** 之前**不可见**（会发灰/发黑）。
- `AccentState` 亚克力是未公开 API，会让 DWM **跳过最小化/最大化等窗口过渡动画**（Win10/Win11 均如此）。要同时获得“亚克力 + 原生动画 + Mica”，需把渲染迁移到 DirectComposition（SwapChain / CompositionSurface），属后续规划。

### 2026-09-15 — 图像系统、窗口机制增强与多项根源修复

**图像（新增 `ZufyUIImages.h`）**

- 新增 `Image`：WIC 解码 + Direct2D GPU 绘制/变换。加载：`FromFile / FromMemory / FromBase64 / FromResource(HMODULE,name,type) / FromResource(id,type) / FromHBITMAP / FromHICON`；变换：`Scaled / ScaledToWidth / ScaledToHeight / Rotated / Mirrored / Cropped`（轻量描述符，绘制时 GPU 施加）；绘制：`Draw`（opacity / 插值）、`Bake`；编码：`Save / Encode`（`CreateStreamOnHGlobal` 内存流，**无临时文件**）。
- `ImageManager`：共享 `IWICImagingFactory` 并登记设备缓存；`ImageDeviceCache`：每个渲染目标一张 `ID2D1Bitmap` 缓存，设备丢失统一重建。同一图像同一窗口只上传一次 GPU 位图。
- **根源修复**：`IWICStream::InitializeFromMemory` 不复制内存，而解码/转换是惰性的；改为在解码时用 `WICBitmapCacheOnLoad` 立即把像素拷进独立 WIC 位图，避免 `FromMemory/FromBase64/RT_BITMAP` 在绘制阶段读到已释放内存（此前表现为**图像完全不显示**）。
- **根源修复**：`DrawWithTransform` 的变换矩阵合成顺序写反，导致旋转/镜像后的图像被推出目标矩形（表现为旋转/镜像**什么都看不到**）；改用带 `center` 的 `Rotation/Scale` 重载。
- `Label` 支持**图标与嵌套子控件**：`SetImage/GetImage`、`SetIconSize/GetIconSize`、`SetIconSpacing/GetIconSpacing`、`AddChild/ClearChildren/GetChildCount`（图标 + 文本 + 子控件内联横排）。

**窗口**

- `RunModal` 改为官方机制：`EnableWindow(owner, FALSE)` + 激活模态窗 + `IsDialogMessage` 嵌套循环；**移除了全局低级鼠标钩子**（之前会吞掉其它进程的点击，模态一开整个桌面点击失灵）。
- owned 子窗口：**创建时**即通过 `CreateWindowEx` 的父窗口参数建立所有者关系，因此不再有独立任务栏按钮；父窗口最小化时**无条件**隐藏其 owned 子窗口、还原/激活时恢复（不再依赖系统“最小化分组”，避免父窗口在后台时子窗口不跟随）。
- 新增便捷 API：`Flash(times=5, captionOnly=true)` / `StopFlash()`（`FlashWindowEx`）、`GetOwnedWindows()`、`GetStyle()/GetExStyle()`、`SetWindowStyleFlag/SetWindowExStyleFlag`（如 `WS_EX_TOOLWINDOW`）、`Show()/ShowNoActivate()/Hide()/Raise()`。
- 新增 `OwnedMinimizePolicy { None, Hide, DisableMinimize }` + `SetOwnedMinimizePolicy`：处理 owned 子窗口被单独最小化的方式。
- **修复**：窗口销毁时清除其它窗口对它的裸引用（`owner_` / 隐藏列表），避免地址被复用后牵连不相干的窗口。
- **修复**：`SIZE_RESTORED` 在拖拽改变窗口大小时也会触发，之前会无条件恢复已隐藏的 owned 子窗口（拖一下大小子窗口就冒出来）；改为只在“最小化 → 还原”时恢复。

**控件 / 渲染**

- **根源修复**：元素缓存位图合成到主渲染目标时，目标像素尺寸必须与位图像素尺寸**完全一致**，否则任何插值都会把缓存整体重采样，导致文字发糊；改为用位图实际像素数反推目标尺寸。
- `ComboBox`：折叠框宽度按选项文本**平均宽度**自适应（放不下时省略号截断 + 自动 `ToolTip` 显示完整文本）；下拉列表宽度按**最宽选项**自适应，保证每个选项完整显示；修复“列表比框体宽时滚动条画到中间”的问题。

**文档**

- API 文档新增“**图像**”章节（中英），并补充 `Window`、`Label`、`ComboBox` 的新 API 与要点。

### 2026-09-13 — 大优化：交互状态、阴影 / ToolTip、控件与数据视图增强

**核心框架**

- `UIElement` 新增：启用/禁用（`SetEnabled/IsEnabled/IsEffectivelyEnabled`，禁用状态沿父链继承、拦截鼠标键盘、控件自行置灰）、通用 ToolTip（`SetToolTip/GetToolTip`）、阴影（`SetShadow/SetShadowColor/SetShadowBlur/SetShadowOffset/SetShadowCornerRadius/GetShadowExtent`）、右键菜单钩子 `OnContextMenu`。
- `Window`：元素阴影合成进离屏缓存；统一 ToolTip 浮层（锚定“显示时鼠标位置”上方固定偏移、悬停 0.5s 渐显、白底黑字带柔和阴影、鼠标移动即关闭）；Tab 焦点遍历（焦点环仅在 Tab 导航时显示，鼠标点击不显示）。
- 阴影重写为 **高斯 CDF 分层**（`DrawSoftShadow`）：按高斯分布分配每层 alpha，使叠加结果逼近 `targetA·(1-Φ(d/σ))`；`SetShadowColor` 的 alpha 语义为“边缘可见透明度”，内部约为其 2 倍。
- 帧时间钳制：`OnPaint` 的 `deltaTime` 上限 `0.033s`，修复空闲 / 最小化恢复后“动画一帧跳到终点”的问题。
- `PageHost` 修复切页动画期间同一页面每帧被 `UpdateAnimation` 两次、导致页面内嵌动画速度翻倍的问题。
- 定时器精度：窗口创建 `timeBeginPeriod(1)`、销毁 `timeEndPeriod(1)`，降低动画抖动。
- 调试输出统一由宏 `ZufyUI_DEBUG` 控制（默认关闭，定义后启用），Release 热路径不再有调试字符串构造。
- 性能 / 内存：`GetChildren()` 改为返回 `const&`（复用缓冲，消除每帧每节点分配）；`ZSignal::Fire` 用线程本地快照；`Compose` 增加裁剪剔除（完全在裁剪区外的子树直接跳过）；活跃动画集合复用缓冲；`DrawSoftShadow` 用定长数组避免每帧堆分配。

**基础控件**

- `Button`：禁用态、Enter/Space 键盘触发、可切换（`SetCheckable/SetChecked/IsChecked/Toggled`）、文字对齐 / 内边距、自动重复。
- `CheckBox`：悬停光晕动画、文字标签与颜色、悬停框色、键盘、禁用。
- `ToggleSwitch`：禁用、文字标签、键盘、`SetSize`、不确定态、自定义颜色。
- `Label`：内边距、行距、最大行数（超出省略）、`GetDesiredSize`、禁用色。
- `ProgressBar`：`ValueChanged`、范围、显示百分比文本与文字颜色、禁用。
- `Slider`：`SliderReleased`、步进 / 吸附（`SetStep/SetSnapToStep`）、方向键 / Home / End、禁用。
- `ScrollViewer`：滚动条可见性策略（`Auto/Always/Hidden`）、`ScrollChanged`、`GetScrollOffset`、实例颜色、`ContentMargin`。
- `TextBox`：只读（`SetReadOnly`）、输入过滤（`SetInputFilter`）、`ReturnPressed`、公开选区 / 撤销 / 复制粘贴 / 全选、占位符颜色、密码显隐（`SetRevealPassword`）；修复 Shift 与鼠标拖选“选区不累积”的问题（引入独立锚点）。
- `ComboBox`：数据增删查、占位符、每项禁用、最大可见项、开合信号（`DropDownOpened/DropDownClosed`）、**可编辑 + 输入过滤**（`SetEditable/SetFilterEnabled/SetEditText`，带闪烁光标与点击定位）。

**数据视图**

- `ListView`：选择模式新增 `None`；首字母定位（type-ahead）；排序回调 + 排序指示；每项禁用 / 单独文字色 / ToolTip（**按项目绑定，排序后仍然跟随原项目**）；键盘上下键跳过禁用项。
- `TableView`：按列排序 + 排序指示（排序 / 增删行列时行级元数据随行重映射）；单元格文字色 / ToolTip；按行禁用；列隐藏；列对齐；按行高度；键盘上下键跳过禁用行。
- `TreeView`：过滤 / 搜索、`GetNodePath`、默认展开深度；节点 `tooltip` 接入基础类的统一 ToolTip。

**文档**

- 新增本更新日志；API 文档从“定义罗列”改为更详细的“实现要点 + 易混点”风格；补充信号与对象生命周期的引用环警示。

### 2026-09-13（续）— 多窗口支持（Application）

- 新增 `ZufyUI::Application`：`app.CreateWindow(...)` 创建窗口、`app.Run()` 运行单一共享消息循环，Qt 风格；窗口之间真正独立。
- 重绘 / 布局按所属窗口路由（`UIElement::GetWindow()`）；DPI 缩放改为**线程本地**（每个窗口渲染前设置自己的缩放）；`Window` 新增实例信号 `Activated` / `Deactivated` / `Closed`，全局 `UIZSignals::WindowDeactivated` 与 `GlobalMouseDown` 增加 `Window*` 参数。
- 关闭单个窗口不再退出应用，**最后一个窗口关闭才退出**；`ID2D1Factory` 与 `timeBeginPeriod` 由应用核心共享。
- 所有窗口相关全局信号统一带 `Window*`（含 `DrawOverlay` / `GlobalMouseDown` / `WindowDeactivated` 及捕获、重绘兜底），订阅者用 `GetWindow()` 过滤；修复“A 窗口的下拉弹层被画到 B 窗口 / 点击 B 导致 A 误收起”的串扰。新增 `Window::SetPosition/SetSize/IsValid`。
- 修复“ComboBox 展开后一直持有系统鼠标捕获、导致其它窗口无法使用”：Win32 捕获只在按住鼠标期间持有，松开立即释放（元素级逻辑捕获不受影响）；另处理 `WM_CAPTURECHANGED`。
- 新增模态与 owned 父子窗口：`Window::SetOwner` / `GetOwner`、`Window::RunModal(owner)`、`Application::CreateWindow(..., owner)`；模态期间点击被禁用的父窗口会让模态窗口**闪烁**提示。
- 稳健性：元素改用**窗口 id** 记录所属窗口（替代裸指针），窗口销毁后 `GetWindow()` 返回 nullptr，消除“悬垂窗口指针”导致的崩溃。
- 修复 `PageHost` 过渡结束后**每帧重复**对非当前页 `ReleaseDeviceResources()` 的问题（改为仅在过渡完成的那一帧释放一次）；非当前页会被设为不可见，其中的展开控件（ComboBox）随之自动收起。
- 修复 `UIElement::Connect` 返回被移动过的空 `Connection` 的隐患（改为不返回）；修复 `TreeView::RemoveChildren` 未清理 `checkAnim_` 造成的悬垂节点键。
- 新增 `AGENTS.md`，固化“任何 bug 先定位根源、从根源修复，不用新机制掩盖”的开发原则。
- 向后兼容：单窗口 `Window win; win.Create(...); win.Run();` 仍可用。`#undef CreateWindow` 以避免与 Win32 宏冲突。

---

# ZufyUI API 参考

> 本文档覆盖 ZufyUI 框架的全部公开 API，**按“使用分类”组织**（不是按代码/头文件顺序）。
> 配套阅读：[项目说明与构建](https://github.com/zhc9968/ZufyUI/blob/master/README.md)。

> **阅读方式**：本文不是“签名清单”，而是按“它是什么 → 框架内部怎么处理 → 你需要注意什么”来写。
> 每个类先讲整体行为，再逐函数讲副作用、默认值与易混点。**没有读过源码也能据此正确使用。**

> **两个贯穿全文的标记**：
> - **`易错`**：真实踩过的坑 / 反直觉行为，优先看这些。
> - **`版本`**：该 API 或语义发生显著变化的版本（`新增`/`变更`/`废弃`）。当前发布为 **v2.6.0**。

---

# 颜色与标记

- **普通文字**：说明这个控件/API 是什么、默认行为和语义。第一次读先看普通文字建立概念。
- **绿色块 · 推荐**：不知道从哪写起时先看这里；给出最短的正确起手式、所有权模型和常用配置顺序。
- **橙色块 · 警告**：遇到“不生效、卡住、顺序不对、边界异常”时来这里排查；记录线程、生命周期、布局、裁剪和动画契约。
- **红色块 · 错误 / 易错**：修改底层或 Provider 前必看；这些做法会崩溃、UAF、竞争、越界或破坏既有交互，不是风格偏好。
- **`版本`**：只标记 API 或语义发生显著变化的版本（新增/变更/废弃），不是风险等级。

---

# 命名空间与头文件

- 所有内容位于 `namespace ZufyUI`。
- 公共兼容头统一位于 `src/include/`：把该目录加入包含路径即可；完整目录职责、每个 `tools/` 脚本用途以及常用工程命令见独立“工程”文档。
- v2.2.0 起真实实现按层位于 `src/include/ZufyUI/{core,style,platform,drawing,controls,data,charts,services,professional,dsl}/`；旧的聚合头只按依赖顺序转发，全部既有 `#include` 保持兼容，默认仍是纯 header-only。`WindowAccessibility.inl` 由 `src/include/ZufyUI/core/Window.h` 自行包含，不是独立入口。
- 兼容头职责：
  - `ZufyUI.h`：核心——类型 / 信号槽 / 字体 / 元素基类 / 布局 / 菜单 / 窗口。
  - `ZufyUIAcrylic.h`：手写 DComp 合成效果 + 官方亚克力/云母配方（由核心启动层包含）。
  - `ZufyUIWidgets.h`：控件族聚合入口（Label/Button/TextBox/TextEdit/ComboBox/…/ScrollViewer/TabView/图标…）。
  - `ZDataViewer.h`：数据视图（ListView/TableView/TreeView/DataGrid）。
  - `ZufyUICharts.h`：**图表（BarChart/LineChart/PieChart）**。
  - `ZufyUIImages.h`：`Image` / `ImageManager`（图片加载与设备缓存）。
  - `ZufyUIIcons.h`：`FontIcon` 字形控件（`Icon` 枚举本身在 `ZufyUIWidgets.h`）。
  - `ZufyUIWindowTool.h`：窗口周边（标题栏 / MessageBox / 托盘 / 系统对话框 / 主题桥）；UIA 与调试通道实现自 v2.2.0 归回核心 `WindowAccessibility.inl`，不再要求 Core 反向依赖此高层头。
  - `ZufyUIHwndView.h`：原生 HWND 宿主 `HwndView`（WebView2 / 摄像头 / 第三方 / 进程外窗口）。
  - `ZufyUIDragDrop.h`：拖放（由 `ZufyUI.h` 末尾包含）。
  - `ZufyUIInput.h`：`HitShape` 几何/透明位图命中和 `InputLayers` 输入层路由。
  - `ZufyUIProfessional.h`：`DataGrid` 之上的 `LogViewer`、`CodeEditor`、`TerminalView`、`HexView`、`JsonViewer`、Markdown/Editor、`ImageViewer`、停靠、Ribbon、`DiagramCanvas` 与 WebView 宿主适配。
  - `ZufyUIDraw.h`：纯 C++ 指令式多图层 `DrawSurface`；`ZufyUIVector.h`：紧凑归一化矢量路径 `VectorGeometry`。
  - `ZufyUIDsl.h`：可选**链式构造 DSL**（纯附加，不修改任何现有控件）。
- 全部是**纯头文件**；`#pragma comment(lib, ...)` 会自动链接 `d2d1 / dwrite / dwmapi / imm32 / winmm`。
- CMake 目标为 `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All`；`Drawing` 只含低层图片/矢量，`Draw.h` 随依赖放入 `Controls`。可选 C++20 named modules 导出 `ZufyUI.Core / Widgets / Data / Professional`，用 `tools/build_modules.ps1` 启用，不改变默认 header-only 构建。
- **源码编码**：含中文的 `.h` / `.cpp` 必须存为 **UTF-8 带 BOM**（否则 MSVC 按本地代码页解析，报 `C2143/C2259/C2888/C4819`）；`.md` / `.tex` 存为 **UTF-8 无 BOM**。需要无 BOM / 纯 ASCII 副本时，用 `tools/export_ascii.py` 生成 `temp/ascii`（不提交）。

---

# 单位

- 所有坐标与尺寸都是 **DIP**（设备无关像素），不是物理像素。
- 框架在绘制前用内部 `Snap()` 吸附到物理像素网格；你写代码时**不需要**自己做 DPI 换算。
- 鼠标事件坐标也是 DIP。屏幕坐标只在系统 API（`Create`、`ShowAt`、`FileDialog`）里出现。

###block_red_start
**易错**

###block_red_end

---

# v2.6.0 伴随层与扩展 API（可选，零渲染核心依赖）

声明式、设置存储、设计器与 AI/MCP 都属于可选伴随层：不进入 `Window / UIElement / Measure / Arrange / Draw`，不增加核心第三方运行时依赖。完整用法分别见 `docs/DECLARATIVE.md`、`docs/DESIGNER.md`、`docs/SETTINGS.md` 与 `src/ai/mcp/README.md`。

```cpp
#include "ZufyUIDeclarative.h"
namespace zd = ZufyUI::decl;

zd::Session attachVolume(ZufyUI::Window& window, zd::Var<float> volume) {
    auto panel = zd::Column("root")
        .add(zd::Slider("volume").bindNumber(volume, zd::BindingMode::TwoWay));
    return zd::mount(window, panel);
}

zd::RegistrationToken registerCaption() {
    return zd::RegisterComponent<ZufyUI::Label>(L"AppCaption")
        .Group(L"app").Commit();
}

bool watchPanel(zd::Runtime& runtime, const std::filesystem::path& path) {
    runtime.Action(L"save", [](const zd::EventContext& e) {
        OutputDebugStringW(e.id.c_str());
    });
    return runtime.Watch(path, 125);
}
```

- 类型化声明层由 `Reactive.h / Node.h / Validation.h / Mount.h / Json.h / Export.h` 组成；`zd::mount` 只通过公开 setter、子节点 API 与信号降为官方控件，`Session` 析构卸载响应式连接但保留窗口中的原生控件。
- `zd::Runtime` 是 `zufyui.ui.v1` JSON 运行时：键控复用、绑定、命令/事件、Responsive、模块展开、资源与文件热重载都在独立头文件层完成。`ComponentRegistry::Default()` 同时登记内置与第三方组件；`RegisterComponent<T>()` 返回构建器，调用 `Commit()` 才会注册。持有返回的 RAII `RegistrationToken` 可维持注册，作用域覆盖仅适用于第三方定义。上例可传入具名变量 `zd::Var<float> volume("volume", 0.5f)`，并保留返回的 Session 以维持绑定。
- 自定义 `PropertyAdapter` 的 `boolean / number / integer / string` 属性可直接用于 JSON `bind`（模型到控件）；`Event`/`Bind` 把公开信号写入 `EventContext`，`Hydrate` 处理复合 JSON，`Lifecycle` 的 `mount/unmount` 只在挂载/脱离时触发。
- 热重载按 `window` 块字段差异应用；`Load`/跨入口 `LoadFile` 会停止旧 `Watch`。资产内容变化会重新应用到复用的 `Label` / `ImageViewer`。纯内置节点先做影子预验证；提交期异常回滚到最近成功文档并恢复绑定。

```cpp
#include "ZufyUIDeclarative.h"

bool LoadHome(ZufyUI::decl::Runtime& ui, const std::filesystem::path& directory) {
    using namespace ZufyUI;
    auto& files = ui.Resources();
    files.SetResourceRoot(directory);
    files.SetPolicy(ResourcePolicy::FileFirst);
    files.PutText(L"main.json", R"({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox"}})");
    files.OnResourceMissing([](const ResourceRequest& req) {
        if (req.kind == ResourceKind::Include && req.name == L"help.json")
            return ResolveResult::Bytes(R"({"id":"help","type":"Label"})");
        return ResolveResult::Pass();
    });
    return ui.LoadFile(L"main.json");
}
```

- `ZufyUIResources.h` 提供 JSON 与页面图片的同步查找。用 `SetResourceRoot`、`AddSearchPath`、`MountDirectory(L"@theme", dir)` 或 `SetRelativeToRequester(true)` 配置路径。`PutText/PutBytes` 持有数据，`MountMemory` 需要共享 owner，使用字节视图时应保留 `ResourceData`。
- `SetPolicy` 支持全局、精确路径及 `目录/**`，可选 `FileFirst`（默认）、`EmbeddedFirst`、`FileOnly`、`EmbeddedOnly`、`MountOrder`。`SetFileResolver` 先执行，`OnResourceMissing` 只在未命中时执行，返回 `Pass/File/Bytes/Fail`。外部内容更新用 `NotifyResourceChanged` 通知。管理器仅在所属线程使用，回调避免重入。
- 多文件文档（包括全内存来源）使用 `LoadFile/Watch`。启用 `SetWaitForResources(true)` 后 Watch 启动时首屏可能尚未就绪，检查 `Root()` 与 `LastError()`。`ResourceDigests()` 返回已提交来源。`decl::LazyPages` 在 `Navigate` 时同步加载完整页面文档，失败保留当前页。打包和文件释放归入 ZufyApp 规划。

```cpp
#include "ZufyUISettings.h"
#include "ZufyUI/services/SettingsStore.h"

class SettingsStore {
public:
    using Migration = std::function<bool(std::int64_t from, std::int64_t to, SettingsValues&)>;
    enum class LayoutTheme { System, Light, Dark };
    struct WindowPlacement { int x, y, width, height; bool maximized; };
    struct LayoutState { std::optional<WindowPlacement> window; std::optional<LayoutTheme> theme; std::optional<int> selectedPage; };
    explicit SettingsStore(SettingsBackend&, std::int64_t schemaVersion = 1, Migration = {});
    bool Load();  bool Save();  std::string ExportJson() const;
    std::uint64_t Revision() const;  bool WasRecovered() const;  bool WasMigrated() const;
    bool CaptureLayout(const LayoutState&);  std::optional<LayoutState> RestoreLayout() const;
};
// MemorySettingsBackend / FileSettingsBackend 实现 SettingsBackend；后者使用同目录原子替换与 .bak 回退。
```

- `SettingsStore` 是核心无关的确定性 JSON 设置层：类型化读写、schema 迁移、主/备原子轮换、损坏隔离与回退、可选普通数据布局快照；它不直接操作窗口、主题或文件对话框。
- 官方设计器源码与构建目标为 `src/ZufyUIDesigner/ZufyUIDesigner.vcxproj`；预览通过 `Runtime(window, LayoutHost&)` 挂入主窗 `LayoutHost`，不创建嵌套 Window 或第二张 DirectComposition 表面。
- `src/ai/mcp/` 是标准库 Python 的可选只读优先 MCP 实验服务，提供工作区/快照、调试器只读桥接和事务式设计稿编辑；它不是 C++ 主库依赖，不随 `ZufyUI.h` 编译。

---

# 对象模型与生命周期

- 控件一律 `std::shared_ptr<T>` 拥有，用 `std::make_shared<T>()` 创建。
- 通过布局/容器的 `AddChild()` 挂到父容器；父容器保存子元素的 `shared_ptr`，**父容器存活期间子元素不会释放**。
- 脱离布局后若没有其它 `shared_ptr`，元素即回收；元素析构会自动释放自身离屏缓存与已注册连接（内部 `ConnectionGroup`）。
- 一个元素同时最多只能有一个父级。容器会忽略空指针、已挂到其它父级/窗口的元素，以及会形成父子环的挂载；需要迁移时先显式移除旧父级。
- 单内容替换接口先验证新子树是否可被接管，再替换旧子树；接管失败时旧内容保持不变。移除、清空和容器析构都会撤销直接子元素的父级关系，脱离后的子树可再次挂载。

###block_green_start
**推荐的所有权模型**

控件由 `std::shared_ptr` 拥有；父容器通过 `AddChild` 持有子元素。跨层引用用裸指针或 `weak_ptr`，不要反向持有父容器的 `shared_ptr`，也不要让两个容器同时拥有同一个控件。
###block_green_end

###block_red_start
**易错**

- `UIElement::SetParent` 存的是**裸指针**（非拥有）；所有权永远在容器/`Application` 的 `shared_ptr` 上。窗口在元素里只以 **window id** 记录，避免窗口先销毁导致 UAF。
###block_red_end

---

# 信号与事件

- 用 `Connect(signal, slot)` 绑定，返回 `Connection`，默认随宿主元素析构自动断开。
- 槽可以是任意可调用对象（lambda / 函数指针 / `std::function`）。

###block_red_start
**易错**

- 不要用“按值捕获宿主自身 `shared_ptr`”的 lambda 连接宿主自己的信号 → 引用环，整棵子树泄漏。详见「事件与信号」章。
###block_red_end

---

# 默认值体系

- 每个控件有 `inline static` 的 `Default*` 静态字段（如 `Button::DefaultSize`）。
- `static SetDefault*()` 修改后**只影响之后新建的实例**；实例级 setter 只影响该实例。

###block_red_start
**易错**

- 静态默认字段是**进程全局**的；多窗口若需要不同观感，请在创建前设置或逐实例 setter。
###block_red_end

---

# 禁用、焦点、缓存三个通用概念（贯穿所有控件）

- **启用/禁用**：`UIElement::SetEnabled(false)` 让该元素及子树不可交互（鼠标/键盘被拦截），控件需自己用 `IsEffectivelyEnabled()` 决定是否画灰。**禁用不改变布局**（仍占位）。`SetEnabled(false)` ≠ `SetVisible(false)`。
- **焦点**：只有已挂载、整个父链可见且 `IsEffectivelyEnabled()` 为 true 且 `IsFocusable()` 为 true 的元素能拿键盘焦点。窗口按 Tab 遍历聚焦元素；焦点环只在“通过 Tab 获得焦点”时显示，鼠标点击焦点不显示。隐藏或禁用子树会立即释放其中的当前焦点，切换到不可用元素的焦点请求会被拒绝。
- **离屏缓存**：见「元素基类」的“缓存机制”。默认开启；动画频繁/实例极多的控件用 `SetUseCache(false)` 关掉以省显存。

---

# 最小程序

```cpp
#include "ZufyUI.h"
#include "ZufyUIWidgets.h"
using namespace ZufyUI;

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {   // Windows 子系统（/SUBSYSTEM:WINDOWS）
    Application app = Application::Instance();
    auto win = app.CreateWindow(900, 600, L"Hello ZufyUI");
    auto root = win->GetRootColumnBox();          // 默认根是 ColumnBox，margin(20)，spacing 10
    auto btn  = std::make_shared<Button>(L"点我");
    btn->Connect(btn->Clicked, [] { /* ... */ });
    root->AddChild(btn);
    win->Show();                                  // Create 不会自动 Show（v1.8.0 起）
    return app.Run();
}
```

###block_red_start
**易错**

- GUI 程序用 `wWinMain` + `/SUBSYSTEM:WINDOWS`。若坚持用 `int main()`，请把子系统设为控制台 `/SUBSYSTEM:CONSOLE`，或加 `#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")`，否则链接会找不到入口。
###block_red_end

---

# 事件循环与线程模型

- `Application::Run()` 跑唯一消息循环；**所有窗口/控件必须在同一 UI 线程创建与操作**。
- 后台线程改 UI：用信号的 `ConnectionThread::UIThread`，或 `detail::PostToUIThread`。

---

# 组件结构（从外到内）

`Application`（进程）→ `Window`（顶层窗口，可 owned/模态）→ 根 `Layout`（默认 `ColumnBox`）→ 容器（`Card`/`PageHost`/`TabView`/`ScrollViewer`/数据视图…）→ 具体控件。
浮层（菜单/下拉/提示/系统对话框）走独立窗口或全局覆盖层，不放进根树。

---

# 阅读路径建议

1. 先读本章与「约定」，建立 DIP / shared_ptr / 信号 / 默认值四个心智模型。
2. 写界面：读「布局系统」+「元素基类」+「基础控件」。
3. 写数据界面：读「数据视图」。
4. 画图表：读「图表」。
5. 窗口周边（标题栏/托盘/对话框/无障碍/调试）：读对应章节。

---

# Color

```cpp
struct Color {
    float r, g, b, a;                 // 分量范围 [0,1]，不是 0..255
    Color(float r=0, float g=0, float b=0, float a=1.0f);
    static Color FromArgb(uint8_t a, uint8_t r, uint8_t g, uint8_t b);
    D2D1_COLOR_F ToD2D() const;
    static Color Lerp(const Color& c1, const Color& c2, float t);
};
```

###block_orange_start

###block_red_start
**易错**

- 分量是浮点 **[0,1]**；写 `Color(255,0,0)` 会得到“超亮”的错色。整数入参请用 `Color::FromArgb(255,255,0,0)`。
###block_red_end

---

# Rect

```cpp
struct Rect {
    float x, y, width, height;
    Rect(float x=0, float y=0, float w=0, float h=0);
    bool Contains(float px, float py) const;   // 半开区间：x<=px<x+w
    D2D1_RECT_F ToD2D() const;
};
```
- `Contains` 是**左闭右开**。命中测试多处依赖它。

---

# Thickness

```cpp
struct Thickness { float left, top, right, bottom; Thickness(float l=0,float t=0,float r=0,float b=0); };
```

---

# Size

```cpp
struct Size { float width, height; Size(float w=0, float h=0); };
```

---

# 何时用信号

- 控件对外通知（点击、选中、值变化）用内置 `ZSignal`。
- 自定义控件对外事件：自己声明 `ZSignal<...>` 成员并 `Fire`。

---

# ConnectionThread

```cpp
enum class ConnectionThread { CurrentThread, NewThread, UIThread };
```
- `CurrentThread`（默认）：槽在 Fire 的线程同步执行。
- `NewThread`：**每次 Fire 起一个 detach 线程**执行槽——不要在槽里碰 UI；已开始执行的槽无法中途取消；**不适合高频信号**，高频场景用 `UIThread` 或自行池化。槽抛出的 C++ 异常会被边界捕获并写入错误日志，不会终止进程。
- `UIThread`：把槽投递到 UI 线程（后台线程改 UI 的唯一正确方式）；`disconnect` / 接收者析构后，已排队任务执行时检查存活并跳过。同步直调与 `WM_UI_TASK` 派发都有异常屏障，槽异常写入 `UIThread` 错误日志，不穿过 `WndProc`。

###block_red_start
**易错**

- `Fire` 默认应在 UI 线程执行；从后台线程 Fire 且槽使用 `CurrentThread` 会直接在后台执行 UI 槽，属于调用方违约。跨线程触发请让槽用 `UIThread`，或自行保证订阅者存活。
- `NewThread` + 捕获裸 `this` + 接收者可能提前析构 = UAF；需要保活用 `ConnectWeak`，或改用 `UIThread`。
###block_red_end

- **`版本`**：`v1.15.0` 起跨线程与锁语义收口；`v1.24.0` 起队列任务带存活检查。

---

# Connection（Qt 风格被动句柄）

```cpp
class Connection {
    void disconnect();
    bool isConnected() const;
    explicit operator bool() const;   // 析构不自动断开
};
```
- 默认随接收者的 `ConnectionGroup` 在其析构时断开；**`Connection` 自身析构不断开**。
- `disconnect()` 会让已排队的 `UIThread` / `NewThread` 任务逻辑失效，但**不会中断已经执行中的槽**。

###block_red_start
**易错**

- `Connection` **不是 RAII 守卫**；临时句柄析构不会断开，必须显式 `disconnect()` 或依赖接收者 group。
- 可以忽略 `connect` 的返回值；信号销毁后再 `disconnect` 是安全的（`alive` 为原子标志）。
###block_red_end

- **`版本`**：`v1.8.1` 起为被动句柄语义；`v1.24.0` 起存活标志原子化并取消排队任务。

---

# ConnectionGroup

```cpp
class ConnectionGroup : public std::enable_shared_from_this<ConnectionGroup> {
    void disconnectAll(); size_t size() const;
};
```
- `UIElement` / `Window` 内部用它批量断开自己注册的所有连接。
- `size()` 只统计仍存活的连接；已手动断开的连接不计数。

###block_red_start
**易错**

- `ConnectionGroup` 的 `disconnectAll()` 只移除连接，不执行用户槽。
###block_red_end

---

# ZSignal

```cpp
template<typename... TArgs> class ZSignal {
    using SlotType = std::function<void(TArgs...)>;
    Connection connect(SlotType slot,
                       ConnectionThread thread = ConnectionThread::CurrentThread,
                       std::shared_ptr<ConnectionGroup> group = nullptr);
    template<class Receiver, class Slot>
    Connection connect(Receiver* receiver, Slot&& slot,
                       ConnectionThread thread = ConnectionThread::CurrentThread);
    void Fire(TArgs... targs) const;    // 触发
    void operator()(TArgs... targs) const;
};
```
- 触发用 `Fire`（**没有 `emit` 宏**）。
- `ZSignal` **不可拷贝、不可移动**；信号是控件/窗口的成员，不要放进可移动容器。
- 信号参数按**左值**传给槽；槽不要写 `T&&` 形参，大对象建议 `const T&`。

###block_red_start
**易错**

- `Fire` 基于**快照**遍历，槽内可以安全 `disconnect`；槽内再次 `Fire` 同一信号会走“重入”分支（局部拷贝），**不要**在重入里做递归深链。
- `Fire` 与 `ZSignal` 析构并发是 UB；信号必须在同一线程完成触发/析构。
- `CurrentThread` 槽仍在调用方线程同步执行，抛异常会直接穿出 `Fire`，后续槽不再执行；不要依赖它在 UI 事件循环外终止进程。
- `NewThread` / `UIThread` 属于跨线程边界：C++ 异常被捕获并调用 `RecordError()`（调试通道 cmd 13 可查），不会终止进程；这不等价于捕获 access violation 等结构化异常。
###block_red_end

- **`版本`**：`v1.18.0` 加 RAII 守卫：槽抛异常也会正确还原重入深度并释放快照；`v1.24.0` 禁止移动。

---

# 接收者上下文与 ConnectWeak

- `elem->Connect(sig, slot)`、`Connect(elem, sig, slot)`、`sig.connect(elem, slot)` 都把连接登记到 `elem` 的 `ConnectionGroup`，`elem` 析构时自动断开；`Window` 同样支持。
- `ConnectWeak(self, sig, slot)` 用弱引用；槽第一个参数为 `T*` 或 `T&`，执行期间 `self` 保活；对象已销毁则不调用。
- 成员函数指针只走自由 `Connect` / `ConnectWeak`（有编译期类型检查）；`elem->Connect(sig, &Class::Method)` 不再支持。

```cpp
auto panel = std::make_shared<Panel>();

panel->Connect(btn->Clicked, [this] { Refresh(); });
Connect(panel, btn->Clicked, &Panel::OnClick);
btn->Clicked.connect(panel, [this] { Refresh(); });

ConnectWeak(panel, btn->Clicked, [](Panel* self) { self->Refresh(); });
ConnectWeak(panel, btn->Clicked, &Panel::OnClick);
```

###block_orange_start

###block_red_start
**易错**

- `ConnectWeak` 的槽里不要再按值捕获 `self` 的 `shared_ptr`，否则会形成“信号→槽→self→信号”的强引用环。
###block_red_end

---

# 异步任务 / RunAsync

```cpp
enum class AsyncTaskStatus { Pending, Running, Completed, Canceled, Failed };
class AsyncOwner { /* weak owner: callbacks are dropped after it dies */ };
class AsyncCancelToken { bool IsCancellationRequested() const; void ThrowIfCancellationRequested() const; };
class AsyncProgress { void Report(float value, const std::wstring& message = {}); };
template<class T> class AsyncTask { bool Cancel(); bool Wait(); AsyncTaskStatus GetStatus() const; AsyncCancelToken GetCancelToken() const; };
template<class T, class Work> std::shared_ptr<AsyncTask<T>> RunAsync(AsyncOwner, Work&&,
    std::function<void(T)> onCompleted, std::function<void(std::exception_ptr)> onFailed = {},
    std::function<void(float, const std::wstring&)> onProgress = {}, std::function<void()> onCanceled = {});
```

- **v1.27.2 异步：** `RunAsync<T>` 在后台执行，`AsyncCancelToken` 取消，`AsyncProgress::Report` 合并到 UI 线程；完成/失败/取消回调都在 UI 线程发送，`AsyncOwner` 弱引用失效后丢弃回调。

---

# ViewCore / virtual view scaffolding

```cpp
struct ScrollAxis { float offset, target, viewport, content, maxOffset;
    void SetMetrics(float viewport, float content);  void ScrollTo(float);  void EnsureVisible(float start, float size);
    Range VisibleRange(float itemExtent, float overscan = 0, int itemCount = -1) const; };
template<class T> class RecyclePool { std::shared_ptr<T> Acquire();  void Release(std::shared_ptr<T>);
    void Trim(size_t maxIdle);  void Clear(); };
template<class Result> class FetchFlow { void Start(AsyncOwner, Work, Ready, Error = {}, Progress = {}, Canceled = {});
    void Cancel();  bool Wait();  FetchState GetState() const; };
```

- ViewCore 只抽象滚动、元素回收和请求生命周期，不定义通用数据源；ListView 已经用 `ScrollAxis` 管理垂直滚动状态。

---

# 全局信号 UIZSignals

```cpp
struct OverlayDrawScope {
    void DeclareDamage(const Rect& rect);
    void DeclareNoDamage();
    void DeclareFullWindow();
};
class OverlaySignal {
public:
    template<class Slot> Connection connect(Slot&& slot, ...);
    size_t size() const;
    void Fire(Window*, ID2D1RenderTarget*) const;
};
namespace UIZSignals {
    inline OverlaySignal DrawOverlay;
    inline ZSignal<Window*, float, float> GlobalMouseDown;
    inline ZSignal<Window*> WindowActivated, WindowDeactivated;
    inline ZSignal<Window*, UIElement*> ElementCaptureRequest, ElementCaptureRelease, RepaintRequest;
    inline ZSignal<Window*> LayoutInvalidated;
    inline ZSignal<> DeviceReset, ReloadAcrylic;
    inline ZSignal<const std::wstring&> Error;         // v1.16.0
}
```
- `RepaintRequest`/`LayoutInvalidated`/capture 信号只对**未挂载**元素兜底；已挂载元素直接走 `Window`。
- `DeviceReset`：释放一切与渲染目标/设备绑定的缓存（如 `ImageDeviceCache`）。
- `DrawOverlay` 的范围式回调为 `(Window*, ID2D1RenderTarget*, OverlayDrawScope&)`。窗口先以 `rt == nullptr` 调用一次只做 DamagePlan 预检，正式绘制时再以非空 `rt` 调用；回调每次都要声明当前覆盖范围。库内下拉层也走同一个接口。

###block_red_start
**易错**

- `DrawOverlay` 带 `Window*`，subscriber **必须**按 `GetWindow()` 过滤；无关窗口调用 `DeclareNoDamage()`。回调若未声明、声明范围未覆盖真实绘制，或仍使用旧的两参数签名，窗口会保守回退整窗。
###block_red_end

- **`版本`**：`UIZSignals::Error` = `v1.16.0`；范围式 `OverlaySignal / OverlayDrawScope` 与旧两参数兜底 = `v2.5.0`。

---

# FontSpec

```cpp
struct FontSpec {
    std::wstring familyName = L"Segoe UI";
    float size = 14.0f;
    DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL;
    DWRITE_FONT_STYLE  style  = DWRITE_FONT_STYLE_NORMAL;
    DWRITE_FONT_STRETCH stretch = DWRITE_FONT_STRETCH_NORMAL;
    std::wstring locale = L"en-us";
    bool operator==/!=(...) const;
};
```

---

# FontManager（单例，文本布局缓存）

```cpp
static FontManager& Instance();
IDWriteFactory* GetFactory();
IDWriteTextFormat* GetFormat(const FontSpec&);
bool SetAppFontCollection(IDWriteFontCollection*);   // install once, before formats
ComPtr<IDWriteTextLayout> GetRawLayout(text, fmt, maxW, maxH, noWrap);
ComPtr<IDWriteTextLayout> GetDisplayLayout(origText, fmt, maxW, maxH, noWrap);   // 带省略号
ComPtr<IDWriteTextLayout> GetStyledLayout(text, fmt, w, h, noWrap, hAlign, vAlign, lineSpacing, maxLines);
ComPtr<IDWriteTextLayout> GetStyledDisplayLayout(...);
void CacheDisplayLayout(...); void CacheStyledDisplayLayout(...);
void SetGlobalFont(const FontSpec&);
ZSignal<> GlobalFontChanged;
```
- `SetAppFontCollection` 必须在任何 format/layout 创建之前调用；已有缓存或已安装时返回 `false`。内部持有集合引用；菜单直接 `CreateTextFormat` 的路径仍用系统字体。
- 布局缓存**有上限**（400 条，FIFO 淘汰 ¼）；返回强引用（`ComPtr`），调用期间不会被淘汰。

###block_red_start
**易错**

- 返回的 layout 是**共享只读**对象，**不要**对它 `SetTextAlignment/SetLineSpacing/SetTrimming`——缓存 key 会与对象不一致。
- `GetFormat` 返回的 `IDWriteTextFormat*` **永不淘汰**，请勿修改它。
- `GetFormat` 的共享 format 把 `ParagraphAlignment` 设成了 `CENTER`。**不要直接拿它画多行自绘文本**，否则会被垂直居中到高盒外（看起来“没字”）；用 `GetStyledLayout(..., vAlign)` 或自建 format 并设 `NEAR`。
###block_red_end

- **`版本`**：`GetStyledLayout` 与全局布局缓存在 `v1.10.1` 强化；有界缓存/强引用契约在 `v1.15.0` 前后定型。

---

# 图标 Icon（字体字形）

```cpp
enum class Icon : unsigned short { None=0x0000, Add=0xE710, Remove=0xE738, ..., Pin=0xE718, View=0xE890, ... };
inline const std::wstring& IconFontFamily();   // Segoe Fluent Icons → 回退 Segoe MDL2 Assets
inline std::wstring IconGlyph(Icon);           // 码点 → 单字宽字符串
```

###block_red_start
**易错**

- 枚举值**就是字体码点**（无独立映射表）。字体回退**只在首次静态探测**，运行期换系统字体不会重探；个别 Win11 专有字形在两版字体里缺失会显示方框。
###block_red_end

- **`版本`**：`v1.13.0` 起 `Icon` 下沉到 `ZufyUIWidgets.h`，所有 `Label` 派生控件获得 `SetIcon`。

---

# 布局属性

```cpp
virtual Size MeasureOverride(const Size& avail) = 0;
Size Measure(const Size& avail);      Size GetDesiredSize() const;
virtual void ArrangeOverride(const Rect&);   void Arrange(const Rect&);
Rect GetArrangedRect() const;
void InvalidateLayout();      // 冒泡：向根标脏
void InvalidateLayoutSelf();  // 只标自己（池化/虚拟 rebind 用，不冒泡）
void SetWidth/SetHeight(float);  float GetWidth/GetHeight() const;
void SetFillWidth/SetFillHeight(bool);   bool GetFillWidth/GetFillHeight() const;
void SetMargin(const Thickness&);
void SetMinWidth/SetMinHeight/SetMaxWidth/SetMaxHeight(float);
void SetMinSize/SetMaxSize(float,float);
void SetStretchWeights(float h, float v);
void SetHorizontalStretchWeight(float);   void SetVerticalStretchWeight(float);
virtual float GetDefaultHorizontalStretchWeight() const;   // 同理 Vertical
```
- **拉伸权值**：容器（`ColumnBox`/`RowBox`/`GridLayout`）把**剩余空间**按子元素权值分配。`FillWidth/Height` 等价“该轴权值 1”。`GetDefault*` 是类型默认，`Set*` 覆盖它。

###block_red_start
**易错**

- `SetWidth/SetHeight` 是**固定尺寸**；`SetFillWidth/Height` 是**填满父轴**；两者与拉伸权值叠加，行为要分清。
- `MinWidth / MinHeight / MaxWidth / MaxHeight` 在 `Measure()` 末统一夹取 `DesiredSize`；如果某条边由内容自然撑开，父容器拿到的已经是约束后的尺寸，不依赖 `Arrange` 二次修正。
- `GetDesiredSize()` 是上一次 `Measure` 的结果；未测量过/刚改内容时可能是旧值。
###block_red_end

- **`版本`**：`SetStretchWeights`/`GetDefault*` 自初版存在；**`ColumnBox`/`RowBox`/`GridLayout` 真正按显式权值分配剩余空间 = `v1.17.0`**。

---

# 绘制 / 子元素 / 裁剪 / 缓存

```cpp
virtual void Draw(ID2D1RenderTarget* rt) = 0;
virtual void RefreshChildren();                       // 更新阶段（UI 线程）重建可见子列表
virtual const std::vector<UIElement*>& GetChildren() const;   // 渲染阶段纯读
virtual bool UseCache() const;   void SetUseCache(bool);      // 默认 true
virtual std::optional<D2D1_RECT_F> GetClipRect() const;
void SetClipRect(const std::optional<Rect>&);
void SetBleed(float);            // 阴影/外发光留边
virtual void ReleaseDeviceResources();        // 只释放自身
void ReleaseDeviceResourcesRecursive();        // 释放整棵子树
virtual D2D1::Matrix3x2F GetChildRenderTransform(UIElement* child) const;
```
- **缓存机制**：`UseCache()==true` 的元素渲染到自身 `ID2D1Bitmap1` 离屏位图；仅当被 `RequestRepaint()` 标记或尺寸变化时重建。出现阴影时自动加 `bleed`。

###block_red_start
**易错**

- **每帧内容在变**（动画、实时文本、旋转）或**实例极多**（上千个）的控件应 `SetUseCache(false)`，否则显存与重建开销爆炸。
- `GetChildren()` 在渲染阶段**必须纯读**；渲染前要保证 `RefreshChildren()` 已调用（窗口在 `AdvanceFrame` 里统一做）。
- `ReleaseDeviceResources()` 只释放自身；释放整棵子树用 `ReleaseDeviceResourcesRecursive()`。
- `SetVisible(false)` 与 `SetEnabled(false)` 不只是停止绘制/命中：它们还会释放该子树当前持有的键盘焦点，避免隐藏页或禁用控件继续接收输入。
###block_red_end

- **`版本`**：`ReleaseDeviceResourcesRecursive()` = `v1.18.0`（用于隐藏页缓存延迟释放）；`SetUseCache(false)` 现在会**立即释放**已有位图。

---

# 可见性 / 启用 / 提示 / 光标

```cpp
void SetVisible(bool);  void SetVisibleNoInvalidate(bool);  bool IsVisible() const;
void SetEnabled(bool);  bool IsEnabled() const;  bool IsEffectivelyEnabled() const;  // 沿父链
void SetToolTip(const std::wstring&);   virtual std::wstring GetToolTip() const;
void SetCursor(HCURSOR);   HCURSOR GetDesiredCursor() const;
void SetPointerCursors(HCURSOR normal, HCURSOR pressed, HCURSOR disabled);
HCURSOR GetPointerCursor(bool pressed) const;  virtual HCURSOR GetPointerCursorAt(float x, float y, bool pressed) const;
virtual void OnPointerCancel();   // capture stolen/system cancel
```
- 禁用元素不参与命中/悬停。提示会**向上解析**父级提示（如 Button → Label）。

###block_red_start
**易错**

- `SetCursor` 不直接调 `::SetCursor`，而是延迟到 `WM_SETCURSOR`，避免闪烁。
###block_red_end

---

# 右键菜单 / 拖动区 / 布局参与

```cpp
void SetContextMenu(std::shared_ptr<Menu>);
void SetContextMenuFactory(std::function<std::shared_ptr<Menu>()>);
std::shared_ptr<Menu> BuildContextMenu() const;
enum class LayoutParticipation { Normal, DrawBeforeLayout, DrawAfterLayout };
void SetLayoutParticipation(LayoutParticipation);
void SetDraggable(bool); void SetDragRegion(const Rect&); void ClearDragRegion();
virtual int NonClientHitTest(float x, float y) const;
```

###block_red_start
**易错**

- `DrawBeforeLayout`/`DrawAfterLayout` 由独立通道绘制，**不要再放进根树**，否则画两遍。自定义标题栏就是 `DrawBeforeLayout` 且自己管位置。
###block_red_end

---

# 事件虚函数与元素信号

```cpp
virtual UIElement* HitTest(float x, float y);
virtual void OnMouseEnter/Leave/Move/Down/Up(...);  virtual bool OnContextMenu(float,float);
virtual bool HoverPaintRequiresProvider() const;
virtual void OnKeyDown/Up(WPARAM,LPARAM);  virtual void OnChar(wchar_t);
virtual void OnFocus()/OnBlur();
virtual void UpdateAnimation(float dt);  virtual bool HasActiveAnimation() const;
void TickAnimation(float dt);  bool IsAnimationTickEligible() const;
virtual bool OnMouseWheel(float dx, float dy);
virtual bool OnMouseWheelAt(float x, float y, float dx, float dy);   // 默认转发旧接口
virtual bool IsTextInput() const;  virtual bool AcceptsTab() const;  virtual bool IsFocusable() const;
virtual Rect GetImeCandidateRect() const;  virtual void SetCompositionText(...);
// 元素内置信号
ZSignal<> MouseEnter, MouseLeave, Focused, Blurred;
ZSignal<float,float> MouseMove, MouseDown, MouseUp;
ZSignal<WPARAM,LPARAM> KeyDown, KeyUp;   ZSignal<wchar_t> Char;
```
- 窗口优先调用 `OnMouseWheelAt` 并传入当前 DIP 坐标；默认实现转发给旧的 `OnMouseWheel`。滚动容器据此保证“指针在滚动条上时强制滚动该轴，到极限后返回 false 冒泡”。
- `Label`、`Layout`、`LayoutHost`、`PageHost` 与 `ScrollViewer` 默认没有根级 hover 外观，故覆写 `HoverPaintRequiresProvider()`；基类只在显式窗口/应用 `StyleProvider` 可能存在根 hover 定制时 `RequestRepaint()`。自定义被动子类若在 `Draw()` 中依赖 `DebugHovered()`，应自行重写 `OnMouseEnter/Leave` 并登记实际范围；有真实 hover 动画或外观的控件继续使用自己的回调。
- 容器向子元素转发动画时必须调用 `TickAnimation(dt)`；窗口会在本帧把被祖先裁剪/滚出视口的子树排除推进与活跃集合。无窗口帧上下文时它等价于直接调用 `UpdateAnimation(dt)`。

###block_red_start
**易错**

- 有动画的控件必须让 `HasActiveAnimation()` 正确返回，否则帧循环停了动画就不走。
- `HasActiveAnimation()` 聚合子元素时需检查 `IsAnimationTickEligible()`；不要用离屏子项的活跃状态反推父容器仍应续帧。
- 多行编辑器要让 `AcceptsTab()` 返回 true 才会吞掉 Tab 做缩进，否则 Tab 切焦点。
###block_red_end

- **`版本`**：`AcceptsTab()` = `v1.18.0`（配合 `TextEdit`）；`TickAnimation` / `IsAnimationTickEligible` = `v2.3.2`；`HoverPaintRequiresProvider()` 与透明被动表面的条件式根 hover 重绘 = `v2.5.1`。

---

# 无障碍（UIA）— v1.17.0

###block_green_start
**推荐**

- 每个可交互控件设可访问名和稳定 automation id；动作前框架会复查可见、启用与生命周期。
###block_green_end

###block_orange_start
**警告**

- UIA 回调可来自 COM/RPC 线程；provider/context/元素缓存必须锁保护，窗口释放前 detach。
###block_orange_end

```cpp
void SetAccessibleName(const std::wstring&);  std::wstring GetAccessibleName() const;
void SetAccessibleDescription(const std::wstring&);
void SetAutomationId(const std::wstring&);     std::wstring GetAutomationIdOrAuto() const;  // 自动 e{n}
void SetAccessibleRole(AccessibleRole);  virtual AccessibleRole GetAccessibleRole() const;
virtual std::wstring DefaultAccessibleName() const;  virtual bool IsAccessibilityIgnored() const;
std::vector<UIElement*> GetAccessibleChildren() const;
// Pattern 虚函数（按角色分派）
virtual void AccessibilityInvoke();
virtual std::wstring GetAccessibleValue() const;  virtual void SetAccessibleValue(const std::wstring&);
virtual bool IsAccessibleReadOnly() const;
virtual int  GetAccessibleToggleState() const;  virtual void AccessibilityToggle();
virtual int  GetAccessibleExpandState() const;  virtual void AccessibilityExpand/Collapse();
virtual double GetAccessibleRangeValue() const; virtual void SetAccessibleRangeValue(double);
virtual double GetAccessibleRangeMin/Max/Step() const;
void AccessibilityNotifyFocus/PropertyChanged/StructureChanged();
```

###block_red_start
**易错**

- 角色决定暴露哪些 UIA Pattern：Button/MenuItem→Invoke；Edit/Document→Value；Slider/ProgressBar→RangeValue；toggle 状态 ≥0→Toggle；expand 状态 ≥0→ExpandCollapse。隐藏节点默认不暴露。
- UIA 动作会先校验元素仍在窗口、整条父链可见且有效启用。元素不可用时返回 `UIA_E_ELEMENTNOTAVAILABLE`，禁用时返回 `UIA_E_ELEMENTNOTENABLED`，隐藏、只读写入或元素不具备对应 Toggle/Expand/Collapse 状态时返回 `UIA_E_INVALIDOPERATION`；已处于目标展开状态时是幂等成功，RangeValue 必须是有限值且位于控件范围内，否则返回 `E_INVALIDARG`。
###block_red_end

- **`版本`**：整套 = `v1.17.0`（对应 `Window::SetAccessibilityEnabled`，默认开）。`v1.26.0` 起 UIA provider 缓存/context 生命周期与 COM 回调线程同步，避免 provider 已释放后仍被 UIA 调用。

---

# 字体（元素级）

```cpp
static void SetGlobalFont(const FontSpec&);  void SetFont(const FontSpec&);
void SetFontFamily/SetFontSize/SetFontWeight(...);  void ClearFont();
virtual std::optional<FontSpec> GetTypeDefaultFont() const;  FontSpec GetEffectiveFontSpec() const;
```
- 解析链：**实例覆盖 → 类型默认 → 全局**。

###block_red_start
**易错**

- 写 `fontOverride_`（含 `std::wstring`）必须与渲染串行；已挂载元素的 `StoreFontOverride`/`InvalidateFontCache` 内部会取 `renderLock_`。
###block_red_end

---

# 阴影

###block_green_start
**推荐**

- 默认只画向外阴影；需要内部层次时显式选择外阴影+内阴影，真实填充模式按 API 开启。
###block_green_end

###block_orange_start
**警告**

- 阴影必须按元素真实 arranged bounds 对齐；不要给未缓存 Card 偷偷降低阴影层级或质量。
###block_orange_end

```cpp
void SetShadow(bool);  bool HasShadow() const;
enum class ShadowMode { Filled, Outer, OuterInner };
void SetShadowMode(ShadowMode);   ShadowMode GetShadowMode() const;
void SetShadowColor(Color); SetShadowBlur(float); SetShadowOffset(float,float); SetShadowCornerRadius(float);
float GetShadowExtent() const;
```
- 未缓存元素在正常合成阶段直接绘制阴影；显式开启缓存的元素会把阴影烘进位图。`Card` 默认不缓存。
- `Filled` 保留旧重填充；`Outer` 挖空对象内部，只保留外阴影；`OuterInner` 再叠加向内渐隐的边缘阴影。所有元素默认 `Outer`，其余模式显式选择。
- `Card` 自己按最终 Provider 圆角和内收后的可见背景边界绘制阴影，Window 不再代画，避免阴影与卡片错位。

---

# 调试计数（按元素）

`DebugMeasureCount/ArrangeCount/RepaintCount/DrawCount/CacheValid/CacheBytes/MeasureMs/ArrangeMs/DrawMs/AnimationProgress/ResetCounters` 等。
- **`版本`**：`v1.17.0` 加入的逐元素调试计数，配合调试通道 Top-N 使用。

---

# Layout（布局基类）

###block_green_start
**推荐**

- 子类只实现 `MeasureOverride` / `ArrangeOverride`；尺寸和位置都用 DIP，并尊重父容器给的尺寸契约。
###block_green_end

###block_orange_start
**警告**

- 不要在 `ArrangeOverride` 里再次 `Measure` 子元素；需要压缩重测时交给基类 `Arrange` 包装器。
###block_orange_end

```cpp
class Layout : public UIElement { bool UseCache() const override { return false; } };
```
- 布局容器**一律不缓存**。

---

# ColumnBox（垂直）/ RowBox（水平）

###block_green_start
**推荐**

- 需要占满父宽用 `SetFillWidth(true)`；需要固定尺寸就显式设置，不要用拉伸权值猜结果。
###block_green_end

###block_orange_start
**警告**

- `RowBox` 默认按自然宽测量，长文本可能把父级横向滚动区撑开；外层有限宽时先约束子项宽度。
###block_orange_end

```cpp
enum class LayoutAlignment { Start, Center, End, Stretch };
enum class Justify { Start, Center, End, SpaceBetween, SpaceAround };
ColumnBox(); RowBox();
void AddChild(std::shared_ptr<UIElement>);  void ClearChildren();
void RemoveChild(std::shared_ptr<UIElement>);  void RemoveChildAt(int);  void InsertChild(int, std::shared_ptr<UIElement>);
void SetSpacing(float);
void SetJustify(Justify);              // 主轴：Start/Center/End/SpaceBetween/SpaceAround
void SetCrossAlign(LayoutAlignment);   // 交叉轴，默认 Stretch（兼容旧行为）
void SetFitToAvailable(bool);          // RowBox：空间不足时按比例压缩，默认 false
```
- `ColumnBox` 默认水平填满、垂直不拉伸；`RowBox` 相反。
- `Justify` 只在没有 flex/拉伸子元素时分配剩余空间；`CrossAlign` 设为 Center/Start/End 时按子元素 desiredSize 摆放，不再强制拉满。
- `RowBox::SetFitToAvailable(true)` 会在有限父宽度内压缩子元素，避免普通单行表单把页面横向撑开；需要保留横向滚动的行应保持 `false`。

###block_red_start
**易错**

- `AddChild` 会 `SetParent(this)`；容器用 `shared_ptr` 拥有子元素。一个仍属于其它父级或窗口的子元素必须先移除再添加，循环挂载会被拒绝。子元素设了显式 `SetHeight` 时，剩余空间按权值**叠加**到该高度上。
###block_red_end

- **`版本`**：`v1.17.0` 起按子元素拉伸权值分配剩余空间。

---

# GridLayout（网格）

###block_green_start
**推荐**

- 先 `SetColumnCount/SetRowCount` 或 `SetColumnStretch/SetRowStretch` 建轨道，再把子项放到明确 cell。
###block_green_end

###block_red_start
**错误**

- 不要靠 Label/ColumnBox 占位来补行列；空轨道本身会保留，错误占位会破坏间距和命中。
###block_red_end

```cpp
using Alignment = LayoutAlignment;   // Start / Center / End / Stretch
void AddChild(std::shared_ptr<UIElement>, int row, int col, int rowSpan=1, int colSpan=1,
              Alignment hAlign=Alignment::Stretch, Alignment vAlign=Alignment::Stretch);
void SetColumnCount(int);  void SetRowCount(int);
void SetSpacing(float h, float v);
void SetColumnStretch(int col, float weight);  void SetRowStretch(int row, float weight);
void SetHorizontalAlignment(Alignment);        void SetVerticalAlignment(Alignment);
void SetCellAlignment(int row, int col, Alignment h, Alignment v);
void ClearChildren();
```
- 行/列数由 `SetColumnCount/SetRowCount`（或 `SetColumnStretch/SetRowStretch`）定义；**空轨道仍然存在**，不需要占位元素。
- `SetCellAlignment` 控制子元素在自己的 cell 内如何摆放，默认 `Stretch`；`SetHorizontalAlignment/SetVerticalAlignment` 控制整个 Grid 内容在剩余空间中的位置。
- 1×1 Grid 也可以使用内容对齐；`SetColumnStretch(2, ...)` 会建立第 3 列。
- 未显式设行/列拉伸时，单元格轨道权重取**所跨子元素权值的最大者**。
- **`版本`**：`v1.26.0` 起，Grid 自身的显式 `SetWidth/SetHeight` 同时作为 cell 测量范围；不会再出现“对外返回 260、内部按 274+ 排列”的溢出。

---

# LayoutHost / Card / Page

###block_green_start
**推荐**

- 整页滚动直接用 `Page::SetScrollableContent`；Card 默认不缓存，阴影模式按需显式选择。
###block_green_end

###block_orange_start
**警告**

- 布局缓存是逐控件的，不是整页位图；内容或状态变化后按契约调用 `RequestRepaint`，不要期待父缓存替子控件失效。
###block_orange_end

```cpp
class LayoutHost : public UIElement {
    std::shared_ptr<UIElement> GetLayout() const;  void SetLayout(...);
    std::shared_ptr<UIElement> GetContent() const; void SetContent(...);   // 单内容别名
    void SetContentAlignment(LayoutAlignment h, LayoutAlignment v);        // 默认 Stretch
};
class Card  : public LayoutHost { DefaultPadding=12; DefaultCornerRadius=8; ... };
void SetHoverAnimationEnabled(bool);   bool IsHoverAnimationEnabled() const;   // 默认 false
void SetClickEnabled(bool);   bool IsClickEnabled() const;   ZSignal<> Clicked;   // 整卡点击
void SetPressedBackgroundColor(Color);
void SetPressAnimationSpeed(float);
void SetContent(const std::wstring& title, const std::wstring& description, std::shared_ptr<UIElement> action=nullptr);
class Page  : public LayoutHost { DefaultPadding=10; ... };
void Page::SetScrollableContent(std::shared_ptr<UIElement> content);   // 一行套 ScrollViewer(fill)+8px 边距
```
- `LayoutHost` 是“单内容宿主”；`Card` 是带圆角/描边的静态卡片，默认不播放悬停动画；需要悬停效果时显式调用 `SetHoverAnimationEnabled(true)` 或设置悬停颜色/速度。`Page` 是 `TabView`/`PageHost` 的页面容器。
- `LayoutHost::SetLayout` / `SetContent` 以及 `PageHost`、`TabView`、`SplitView`、`Drawer`、`Expander` 等单内容/多内容替换接口都遵守同一归属规则：无效或循环子树不会替换现有内容，失败时旧子树仍有效。
- `SetClickEnabled(true)` 让整张卡片成为点击目标（手型、Hover、Pressed、`Clicked`）；默认颜色取主题 `ControlHover` / `ControlPressed`，按下与松开都有连续动画，适合导航卡与功能卡。
- `SetContentAlignment(Center, Center)` 可让 Page/Card 的内容整体居中；默认 `Stretch` 保持旧行为。
- 空内容时，`Card/Page` 的显式 `SetWidth/SetHeight` 仍然生效；`ScrollViewer` 无内容时也返回显式/有限视口尺寸。
- `Card::UseCache()` 默认 false，阴影不会隐式开启缓存；需要缓存时显式 `SetUseCache(true)`。`Page::UseCache()` = false。

---

# PageHost（页面宿主 / 过渡）

```cpp
enum class TransitionDirection { Left, Right, Up, Down };
enum class TransitionEasing { Linear, EaseInOut, EaseOut };
void AddPage(std::shared_ptr<Page>);  void RemovePage(int);  void ClearPages();
void NavigateTo(int index);   void SetCurrentIndexInstant(int index);
void SetTransitionDirection(...);  void SetTransitionEasing(...);  void SetAnimationDuration(float);
int GetCurrentIndex() const;  std::shared_ptr<Page> GetCurrentPage() const;
```
- 过渡期间**同时**把源页与目标页作为可见子元素返回；`UpdateAnimation` 每页只更新一次（否则动画速度翻倍）。
- 切页时页面可见状态会立即与导航目标同步：过渡期间源页和目标页可见，其他页隐藏；源页内焦点会立即撤销。过渡结束后仅目标页保持可见。

###block_red_start
**易错**

- `NavigateTo` 是**异步**的（动画结束才真正切到目标），`GetCurrentPage()`/`GetCurrentIndex()` 在动画期间可能还是旧值。
- 页面内元素显隐请用 `SetVisible()`（会 `InvalidateLayout()`）；不要直接改内部可见标志，否则既不会重测也不会重绘。
###block_red_end

- **`版本`**：缓动 `v1.8.1`；**隐藏页缓存延迟释放（约 1.2s，整棵子树递归）** = `v1.18.0`——解决快速切页内存抖动式增长；`MeasureOverride` **测量全部页面** = `v1.23.1`——页面内元素运行时显隐（如选择下拉后显示的 `Expander` 卡片）会立即重新布局并参与命中，不再需要改变窗口尺寸来触发。

---

# TabView（页签）

###block_green_start
**推荐**

- 用 AddTab 添加页签和内容；页签背景、指示器、圆角都走主题 Provider。
###block_green_end

###block_orange_start
**警告**

- 切页/关闭时注意内容 host 与页签子元素的设备资源释放，不能只释放根画刷。
###block_orange_end

见「容器与滚动 / 页签」章。

---

# 嵌套公开类型

```cpp
struct BackgroundParams { float blurAmount=30, saturation=1; D2D1_COLOR_F tint, luminosity; float noiseOpacity=0.02f; };
enum class AcrylicPreset { Legacy, Luminosity, Base, Thin };
struct CaptionMetrics { bool valid; float rightMargin, top, height, width; };
enum class TaskbarProgress { None=0, Indeterminate=1, Normal=2, Error=4, Paused=8 };
enum class ThumbButtonId : UINT { Play=0, Pause=1, Prev=2, Next=3, MaxId=4 };
struct JumpListItem { std::wstring title, arguments, target, iconPath; int iconIndex=0; };
enum class ActivateMode { Raise, Activate, Foreground, All };
enum class OwnedMinimizePolicy { None, Hide, DisableMinimize };
```

---

# 静态配置

```cpp
inline static Backdrop DefaultBackdrop = Backdrop::None;
inline static DWORD     DefaultBackdropColor = 0xFFFFFFFF;   // 默认纯白，v1.17.0
static void SetDefaultBackdrop(Backdrop, DWORD tint = 0);
static void SetBackgroundParams(Backdrop which, const BackgroundParams&);
static void SetBackgroundParams(Backdrop which, AcrylicPreset);
static void SetDefaultFrameRateLimit(int fps);   // v1.14.2
static void SetDefaultAppIcon(HICON big, HICON small = nullptr);
static void SetProcessAppUserModelID(const std::wstring& id);
```

---

# 渲染驱动（v1.27.0）

```cpp
enum class RenderDriver { Auto, Hardware, WARP, Unknown };
void SetRenderDriver(RenderDriver);
RenderDriver GetRequestedRenderDriver();
RenderDriver GetActiveRenderDriver();
bool IsRenderDriverReady();
std::wstring GetRenderDeviceName();
```
- **必须在第一次 `Window::Create` / D3D 设备创建之前调用**；设备创建后再调用只记录错误，不会切换。
- `Auto`：硬件优先，失败回退 WARP；`Hardware`：强制硬件，失败即不可用；`WARP`：强制软件光栅化。
- `GetActiveRenderDriver()` 返回实际创建成功的驱动，`GetRenderDeviceName()` 返回 DXGI 适配器名称。
- **`注意`**：WARP 只改变 ZufyUI 自己的 D3D11/D2D 内容渲染；WinRT Compositor、DWM 合成和 Acrylic 效果仍可能使用 GPU。Win10 无 GPU 虚拟机中 DWM 整体软件化时，GPU 才接近 0。
- demo 支持 `--warp` / `--gpu`，首页底部也有重启进程的切换按钮。
- **`版本`**：`v1.27.0`。

---

# 窗口逐元素渲染缓存预算（v2.3.8）

Window 为逐元素离屏位图维护软预算与离屏回收。当前帧可见缓存永不淘汰；Card 默认缓存关闭、阴影质量与所有 Provider 的绘制语义保持不变。

```cpp
struct RenderCachePolicy {
    bool enabled = true;
    uint64_t byteBudget = 64ull * 1024ull * 1024ull;
    uint32_t offscreenGraceMs = 1200;
};
struct RenderCacheStats {
    uint64_t bytes = 0;
    uint64_t visibleBytes = 0;
    uint64_t offscreenBytes = 0;
    uint64_t peakBytes = 0;
    uint64_t evictedBytes = 0;
    size_t entries = 0;
    size_t visibleEntries = 0;
    size_t offscreenEntries = 0;
    size_t evictions = 0;
    size_t bypasses = 0;
};
static void SetDefaultRenderCachePolicy(const RenderCachePolicy& policy);
static RenderCachePolicy GetDefaultRenderCachePolicy();
void SetRenderCachePolicy(const RenderCachePolicy& policy);
void ResetRenderCachePolicy();
bool IsRenderCachePolicyOverridden() const;
RenderCachePolicy GetRenderCachePolicy() const;
RenderCacheStats GetRenderCacheStats() const;
uint64_t TrimRenderCache();
```

###block_green_start
**推荐**

- 应用级用静态 `SetDefaultRenderCachePolicy` 设一次默认值，所有未覆盖的窗口继承它；需要单独调优的窗口调用 `SetRenderCachePolicy`，`ResetRenderCachePolicy` 清除窗口覆盖并重新继承应用默认值。
- 需要限制长页面 GPU/Private 峰值时设置 `byteBudget`；预算不足时只淘汰离屏且最久未使用的缓存，可见工作集超过预算时允许暂时超限，避免每帧重建。
- `offscreenGraceMs` 控制离屏对象保留多久后可回收；`TrimRenderCache()` 可立即强制回收全部离屏缓存并返回释放字节数。统计中的字节数是实际位图像素 `width × height × 4`，包含 bleed/shadow 扩展。
###block_green_end

###block_orange_start
**警告**

- 这是软预算与缓存生命周期管理，不改变 `SetUseCache(false)`、Card 默认不缓存或阴影质量；不要把它理解成“可见内容降质”。
- 应用级默认值作用于没有窗口覆盖的窗口；窗口覆盖存在时应用默认变化不会覆盖它。`IsRenderCachePolicyOverridden()` 可查询当前窗口是否显式覆盖。
- 被淘汰的元素滚回视口时会在同一帧重建缓存；`peakBytes`、`evictedBytes`、`evictions` 只增不减，重新创建 Window 才会清零。
- 隐藏、最小化或 DWM cloaked（如虚拟桌面切换）的窗口暂停帧时钟与动画推进，重新可见后恢复；不要用“失去前台焦点”代替可见性判断。
###block_orange_end

- **`版本`**：`v2.3.8` 新增窗口级缓存策略、统计、强制裁剪与 DWM cloak 感知。

---

# 窗口局部呈现与脏矩形（v2.4.1）

Window 在每次正式合成前预遍历完整 PaintPlan，以稳定元素 ID、revision、累计矩阵、裁剪和绘制顺序比较上一帧；内容、尺寸、变换、增删或覆盖顺序变化时生成旧范围 ∪ 新范围的多个候选脏区，再与外部请求、焦点、Tooltip、Overlay 的独立范围一起规划。局部模式会规范化出至多 `maxDirtyRects` 个互不重叠的物理像素矩形，分别恢复背景后单次重放场景，并通过一次 `Present1` 提交全部矩形；没有可见变化时可跳过 Present。

```cpp
enum class PresentDamageMode : uint8_t {
    FullFrame = 0,
    TrackOnly,
    SkipUnchanged,
    PartialWhenSafe
};
struct PresentDamagePolicy {
    PresentDamageMode mode = PresentDamageMode::FullFrame;
    uint32_t maxDirtyRects = 4;
    float fullRepaintAreaRatio = 0.60f;
    bool allowAcrylicContentPartial = false;
};
struct PresentDamageStats {
    uint64_t framesScheduled = 0;
    uint64_t framesSkippedNoDamage = 0;
    uint64_t framesFull = 0;
    uint64_t framesPartialAccepted = 0;
    uint64_t fullFallbacks = 0;
    uint64_t dirtyRectsPredicted = 0;
    uint64_t dirtyRectsSubmitted = 0;
    uint64_t pixelsComposed = 0;
    uint64_t pixelsDeclaredDirty = 0;
    uint64_t presentRetries = 0;
    uint64_t fallbackLayout = 0;
    uint64_t fallbackTheme = 0;
    uint64_t fallbackAnimation = 0;
    uint64_t fallbackFullRequest = 0;
    uint64_t fallbackRetry = 0;
    uint64_t fallbackFocus = 0;
    uint64_t fallbackMode = 0;
    uint64_t fallbackAreaRatio = 0;
    uint64_t fallbackCustomRender = 0;
    uint64_t fallbackNoDamage = 0;
    uint64_t fallbackOverlay = 0;
};
static void SetDefaultPresentDamagePolicy(const PresentDamagePolicy& policy);
static PresentDamagePolicy GetDefaultPresentDamagePolicy();
void SetPresentDamagePolicy(const PresentDamagePolicy& policy);
void ResetPresentDamagePolicy();
bool IsPresentDamagePolicyOverridden() const;
PresentDamagePolicy GetPresentDamagePolicy() const;
PresentDamageStats GetPresentDamageStats() const;
void ResetPresentDamageStats();
void RequestFullRedraw();
void RequestPresentDamage(const Rect& rect);

#ifdef ZUFYUI_EXPERIMENTAL_DIRTY_RECT_OVERLAY
void SetPresentDamageDebugOverlay(bool enabled);
bool GetPresentDamageDebugOverlay() const;
void SetPresentDamageDebugOverlayColor(Color color);
Color GetPresentDamageDebugOverlayColor() const;
#endif
```

###block_green_start
**推荐**

- 默认先用 `FullFrame`；确认全局 Overlay 已按范围声明、Tooltip 几何正常且没有非阻塞 Present 依赖后，为窗口设置 `PartialWhenSafe`。应用级默认用静态 `SetDefaultPresentDamagePolicy`，未设置窗口策略时它直接驱动实际呈现路径；单个窗口可用 `SetPresentDamagePolicy` 覆盖并用 `ResetPresentDamagePolicy` 恢复继承。
- Acrylic 的模糊背景是独立表面；仅当窗口显式设置 `allowAcrylicContentPartial = true` 时，前景内容才允许局部 Present。需要保留强制整窗路径时直接调用 `RequestFullRedraw()`。
- 正常元素树的 `bleed + shadow extent` 不论是否启用离屏缓存都会进入 PaintPlan。重写 `RenderContent()` 并绕过基类元素树时，首帧后会固定整窗并计入 `fallbackCustomRender`；若仍调用基类但额外直接绘制，每次改动都要用 `RequestPresentDamage(Rect)` 报告旧范围 ∪ 新范围的客户区 DIP 区域，范围无界或无法证明完整时调用 `RequestFullRedraw()`。
- 自绘复合控件内的局部变化可调用 `RequestRepaint(Rect)`，坐标与 `GetArrangedRect()` 相同；窗口会映射祖先变换与裁剪，并保留同一元素的不同局部范围。普通控件状态变化继续用无参 `RequestRepaint()`；同帧先发生整元素重绘后，后续局部提示不能把它缩小。`RequestPresentDamage(Rect)` 连续调用也会保留各次独立范围。
- 通过 `GetPresentDamageStats()` 观察 `framesFull / framesPartialAccepted / framesSkippedNoDamage / dirtyRectsPredicted / dirtyRectsSubmitted / pixelsComposed / pixelsDeclaredDirty` 与各 `fallback*` 分项。Demo 的“窗口属性 → 渲染与转场”可直接切换策略与实验紫色叠层；紫色分别标记当前帧的真实更新区域。
###block_green_end

###block_orange_start
**警告**

- `maxDirtyRects` 小于 1 时按 1 处理。每个候选范围转为物理像素并外扩 1px 保护抗锯齿边缘；重叠范围会合并，候选数仍超限时按包含后续相交吸收的最终增面积合并。最终矩形占客户区的总面积达到 `fullRepaintAreaRatio` 时回退整窗；`<= 0` 或非有限值禁用阈值，大于 `1` 按 `1` 处理，命中计入 `fallbackAreaRatio`。单帧超过 64 个独立候选时采用保守包围矩形规划，避免在 UI 线程上执行大规模组合搜索，因此可能更容易触发面积回退。
- `dirtyRectsPredicted` 累计最终真实规划矩形数，`dirtyRectsSubmitted` 累计成功 Present 的矩形数；`pixelsDeclaredDirty` 与 `pixelsComposed` 在成功提交后分别累计声明/合成面积。`framesFull` 与 `framesPartialAccepted` 只统计成功呈现的帧。
- 首帧或交换链重建后的未确认基线、主题切换的首个整窗事务、显式整窗请求、Present 重试/设备状态恢复、非阻塞 Present、窗口拖动/缩放、未声明范围的 `DrawOverlay` 与调试高亮仍会整窗提交；无界 Overlay 退订或变为有界时也会先整窗清除其未知旧像素。主题切换只保留这一帧整窗，后续恢复局部呈现。范围式 `DrawOverlay` 与活动 Tooltip 使用各声明的范围和旧范围做局部 Present。`EnsureSwapBackBuffer`、`EndDraw` 或 `Present1` 失败都会保留“下次成功提交前必须整窗”的需求；重试、遮挡和设备重建不能清掉它，只有成功提交才解除。
- `RequestPresentDamage(Rect)` 只记录客户区 DIP 范围，不代替重绘场景；直接绘制必须服从当前活动裁剪并在该范围内重画完整内容。它只接受之后的视觉变化，已经画在交换链上的旧像素不会被追溯清除，所以提交变化前必须同时报告旧范围和新范围。多个局部矩形通过几何遮罩单次重放，`RenderContent()` 与 `DrawOverlay` 仍每帧各调用一次；自定义自绘若在局部路径主动 `Clear`、读取目标旧像素或使用依赖目标内容的混合模式，应改用完整帧。
- `SkipUnchanged` 仅在 `Backdrop::None` 使用；`PartialWhenSafe` 对 Acrylic 需要显式 opt-in。关闭实验紫色叠层会触发一次整窗重绘，用于清除已写入交换链的紫色像素。
###block_orange_end

- **`版本`**：`v2.4.1` 新增 PaintPlan/DamagePlan 局部 Present、无变化跳过、统计策略、强制整窗与实验脏区叠层 API；`v2.4.2` 补齐应用默认策略生效、面积阈值回退、未缓存阴影/自绘边界、Present 事务失败恢复与 `RequestPresentDamage()`；`v2.5.0` 新增范围式 Overlay、Tooltip/Combo 旧∪新范围、`RequestRepaint(Rect)`、只登记叶子动画末帧与主题单次整窗事务；`v2.5.1` 启用默认 4 个多脏矩形、几何遮罩单次重放、多 RECT `Present1`、最终规划面积阈值与成功提交统计，并补齐交换链基线、缓存失败和透明被动 hover 边界。

---

# 创建 / 生命周期

```cpp
bool Create(int w, int h, const std::wstring& title, int x=CW_USEDEFAULT, int y=CW_USEDEFAULT);
bool IsValid() const;   HWND GetHwnd() const;   int GetId() const;
void Show(); void ShowNoActivate(); void Hide(); void Raise(); void Close();
void Run();  int RunModal(Window* owner = nullptr);
void SetInputBlocked(bool);  bool IsInputBlocked() const;
std::unique_lock<std::recursive_mutex> LockRender();  void RenderNowSync();
void SetNonBlockingPresent(bool);   bool GetNonBlockingPresent() const;
void SetDisplayFramePacing(bool);   bool GetDisplayFramePacing() const;
void SetFrameRateLimit(int fps);    int GetFrameRateLimit() const;
void SetAnimationsPaused(bool);     bool AreAnimationsPaused() const;
double GetDisplayRefreshHz() const;
enum class PresentationState { Hidden, Opening, Open, Closing, Closed };
void SetTransitionDurations(int enterMs, int exitMs);
PresentationState GetPresentationState() const;  float GetPresentationProgress() const;  bool IsTransitionActive() const;
inline static std::function<void(Window&)> DefaultWindowSetup;
```
- `SetNonBlockingPresent` / `SetDisplayFramePacing` 默认关，菜单默认开；`SetFrameRateLimit` 独立约束默认阻塞与非阻塞 Present，并支持运行时切回 0 或重新限速。`GetDisplayRefreshHz()` 返回当前显示器刷新率（未知时为 60）。
- `SetAnimationsPaused(true)` 保持所有动画当前相位、停止续帧并清空活跃集合；交互和静态重绘仍可进行。恢复后首帧按正常钳制步长继续，不追赶暂停期间的墙钟。

###block_red_start
**易错**

- `Create` **不自动 `Show`**（v1.8.0 起）。`RunModal` 用 `EnableWindow(FALSE)` 禁用 owner、**不使用** `IsDialogMessage`。
- `Create` 要求当前 UI 线程为 STA；若线程已被初始化为 MTA，会在创建 HWND 前失败并记录错误。布局、绘制、输入、OLE 和 UIA provider 共享这一 STA 契约。
###block_red_end

---

# 窗口隐私与无边框全屏（v2.0.1）

```cpp
enum class DisplayAffinity { Allow, ExcludeFromCapture, MonitorOnly };
inline static DisplayAffinity DefaultDisplayAffinity = DisplayAffinity::Allow;
bool Window::SetDisplayAffinity(DisplayAffinity);
Window::DisplayAffinity Window::GetDisplayAffinity() const;
bool Window::IsDisplayAffinityApplied() const;
bool Window::SetApplicationDisplayAffinity(DisplayAffinity);
bool Window::SetFullscreen(bool);   bool Window::EnterFullscreen();   bool Window::ExitFullscreen();
bool Window::ToggleFullscreen();    bool Window::IsFullscreen() const;
ZSignal<DisplayAffinity, bool> Window::DisplayAffinityChanged;
ZSignal<bool> Window::FullscreenChanged;
```
- `ExcludeFromCapture` 对应 `WDA_EXCLUDEFROMCAPTURE`，要求 Windows 10 2004+；`MonitorOnly` 对应兼容的 `WDA_MONITOR` 受保护内容语义。`Allow` 恢复捕获。
- 单窗口设置立即应用到已有 HWND；创建前设置会缓存，并在 `Create` / 首次显示时应用。`SetApplicationDisplayAffinity` 会同时覆盖所有当前窗口，并成为后续窗口默认值。
- `SetDisplayAffinity` 的返回值表示系统是否接受策略；失败不会关闭窗口，可通过 `IsDisplayAffinityApplied()` 与 `DisplayAffinityChanged` 查询实际状态。
- 全屏是当前显示器上的无边框覆盖，不修改显示分辨率、不独占显示设备。进入时保存窗口样式、位置和标题栏状态，退出时恢复；DPI/显示器变化时自动重新贴合。
- 全屏默认隐藏自定义标题栏，不隐藏菜单栏、状态栏或页面内容；这些仍由应用自行控制。

###block_red_start
**易错**

- 截屏保护是 Win32 `SetWindowDisplayAffinity`，不是 DWM 圆角/材质属性；不同 Windows 版本与图形捕获后端支持程度不同，必须检查返回值。
- 全屏 API 需要已创建的 HWND。不要在 `FullscreenChanged` 回调里重复调用同一个方向并假设不会重入；先查询 `IsFullscreen()`。
###block_red_end

---

# 临时键处理器（v1.25.0）

```cpp
using KeyHandler = std::function<bool(int)>;
int  AddKeyHandler(KeyHandler handler);
void RemoveKeyHandler(int id);
```
- 在 `OnWindowKeyDown` 之后、焦点元素之前调用；返回 true 表示已处理。
- 按注册顺序调用；`AddKeyHandler` 返回 id，`RemoveKeyHandler(id)` 注销。
- 供抽屉/浮层临时拦截 Esc；组件关闭/detach/析构时必须移除。
- **`版本`**：`v1.25.0`。

###block_red_start
**易错**

- 每次按键会先复制一份 handler 快照；在回调里 `RemoveKeyHandler` 不会取消当前这一轮，已经被移除的 handler 仍可能再执行一次。
- 返回 true 会吞掉按键，焦点元素和后续 handler 都收不到；不要无条件拦截 Tab/Enter/Esc。
- handler 通常捕获裸 `this`；宿主必须在销毁前移除，否则窗口还活着时会回调悬空对象（`Drawer` 已自动处理）。
- 键处理器在 UI 线程调用；不要在 handler 里长时间阻塞，也不要在其他线程增删。
###block_red_end

---

# 三种建窗方式（选哪个）

| 方式 | 代码 | 所有权 | 消息循环 | 适用场景 |
|---|---|---|---|---|
| 栈上值 | `Window w; w.Create(...); w.Show(); app.Run();` | 你自己（作用域） | 共享 `Run()` | 单一主窗口、生命周期简单 |
| `shared_ptr` | `auto w = app.CreateWindow(...); w->Show(); app.Run();` | `shared_ptr` 引用计数 | 共享 `Run()` | 多窗口、需动态创建/销毁 |
| 模态 | `int r = w->RunModal(owner);` | 同 `shared_ptr` | **嵌套**循环，阻塞至关闭 | 对话框 / 确认框 |

###block_red_start
**易错**

- `Window` **不可拷贝**；栈上用法要保证它**活得比 `Run()` 久**（否则消息循环仍在引用已析构窗口）。
- `Application::CreateWindow` 返回的 `shared_ptr` **就是所有权**——丢掉指针窗口就销毁；`Create` 也不会自动 `Show`。
###block_red_end

---

# 所有权 / 多窗口 / 尺寸

```cpp
void SetOwner(Window*);  Window* GetOwner() const;
std::vector<Window*> GetOwnedWindows() const;
void HideOwnedWindows(); void ShowOwnedWindows();
void SetPosition(int x, int y);  void SetSize(int w, int h);   // DIP
void SetMinSize(int w, int h);
void SetOwnedMinimizePolicy(OwnedMinimizePolicy);
```

###block_red_start
**易错**

- `SetOwner` 要在 `Create` **之前**，否则会自带任务栏按钮、且不随 owner 最小化。
- `SetMinSize` 会**覆盖**基于内容的最小尺寸计算。含长文本/图表的窗口若不设，最小尺寸可能被内容撑大（内部用 `rootElement->Measure(Size(0,0))`，宽度 0 时换行 Label 会按整行宽度上报）。**含图表的调试器窗口已显式 `SetMinSize`。**
###block_red_end

---

# 根内容 / 捕获

```cpp
void SetRootLayout(std::shared_ptr<Layout>);
std::shared_ptr<ColumnBox> GetRootColumnBox() const;   // 默认根：ColumnBox margin(20) spacing 10
void SetContextMenu(std::shared_ptr<Menu>);  void CloseContextMenu();
UIElement* HitTestElement(float x, float y);
void CollectDragRegions();  bool PointInDragRegion(float,float) const;
void MarkRepaint(UIElement*);   // 标脏；只记录，不定帧（帧由定时器/动画驱动）
float GetDpiScale() const;  float GetClientWidthDip/HeightDip() const;
```

###block_red_start
**易错**

- `MarkRepaint` 存**裸指针**，元素析构会自动注销；不要跨销毁持有外部指针。
- `RequestRepaint()` → `MarkRepaint` **不会**主动排一帧。帧由 16ms `WM_TIMER`（忙时）或动画续帧驱动。历史教训：曾在这里强制排帧，导致“每次重绘都出一帧”的持续重渲染（严重卡顿），**已回退**。
###block_red_end

---

# 外观 / 背景

```cpp
void SetBackdrop(Backdrop, DWORD tint=0);  Backdrop GetBackdrop() const;
void SetBackgroundColor(Color);            // 叠加在背景（空/亚克力/云母）之上的颜色
void SetContentOpacity(float opacity);     // 弹窗淡入
void SetTitleBarColors(COLORREF caption, COLORREF text, COLORREF border);
void SetResizable(bool);   void SetTitle(const std::wstring&);
void SetIcon(HICON big, HICON small);   void SetAppIcon(HICON big, HICON small);
void SetSuspendAnimationsWhileResizing(bool);   bool GetSuspendAnimationsWhileResizing() const;
struct BackdropCacheStats { ... }; static BackdropCacheStats GetBackdropCacheStats();
```
- `SetIcon` 设置本窗口原生图标并同步当前自定义标题栏；`SetAppIcon` 额外更新窗口类图标，供任务栏/原生标题栏使用。两者都只在 `Create` 之后有效。
- 背景是**自绘**：Acrylic = 宿主背景 + 自带效果链；Mica = 缓存壁纸层。改参数用 `SetBackgroundParams` 或 `UIZSignals::ReloadAcrylic`。
- Mica 使用进程级共享：同壁纸路径/时间戳/大小、虚拟屏范围和 Mica 参数相同的窗口共用一份烘焙表面，各窗口只保留 SpriteVisual 与偏移。`GetBackdropCacheStats()` 返回构建、复用、失效计数供诊断。
- 窗口圆角不再提供公开 API：Win10 保持系统直角以保留 DWM 边框/阴影，Win11 跟随系统圆角。需要自定义圆角时请自行调用 Win32 DWM API，并自行处理 Win10/Snap 的边框阴影风险。
- `DefaultBackdropColor` 默认纯白（v1.17.0）。`SetContentOpacity` 需合成后端就绪。
- **`版本`**：四层参数 `v1.8.1`；`SetContentOpacity` `v1.9.6`；进程级 Mica 缓存统计 `v2.3.2`。

---

# 自定义标题栏

```cpp
void SetCustomTitleBar(std::shared_ptr<UIElement>);  std::shared_ptr<UIElement> GetCustomTitleBar() const;
bool HasCustomTitleBar() const;   void SetTitleBarVisible(bool);
CaptionMetrics QueryCaptionMetrics() const;
void Minimize(); void Maximize(); void Restore(); void MaximizeRestore();
bool IsMaximizedWindow() const;   void BeginSystemDrag();
// 顶部菜单栏 / 底部状态栏（窗口级 chrome，v1.19.2）
void SetMenuBar(std::shared_ptr<UIElement>);    std::shared_ptr<UIElement> GetMenuBar() const;
void SetStatusBar(std::shared_ptr<UIElement>);  std::shared_ptr<UIElement> GetStatusBar() const;
void SetMenuBarInTitleBar(bool on = true);      bool IsMenuBarInTitleBar() const;
void SetShowTitleText(bool on);                 bool IsShowTitleText() const;
```
- 自定义标题栏默认显示图标和标题文字；菜单栏随后默认位于标题栏下方的客户区顶部。`SetShowTitleText(false)` 隐藏标题，菜单栏可叠在标题栏上；`SetMenuBarInTitleBar(false)` 强制菜单放到客户区顶部。状态栏固定贴底，根内容高度相应收缩。

###block_red_start
**易错**

- 自定义标题栏**不参与布局**——`Window` 把它放 `(0,0)`，并把根内容下移它测量出的高度。别手动 `AddChild`。
###block_red_end

- **`版本`**：`v1.7.0` 起；`CaptionButton::Kind::Pin` = `v1.17.0`。

---

# 任务栏 / 缩略图 / 跳转列表

```cpp
void SetTaskbarProgress(TaskbarProgress, ULONGLONG done=0, ULONGLONG total=0);  void ClearTaskbarProgress();
void SetTaskbarOverlayIcon(HICON, const std::wstring& = L"");  void ClearTaskbarOverlayIcon();
ZSignal<ThumbButtonId> ThumbButtonClicked;
void SetThumbButtons(...);   void UpdateThumbButton(ThumbButtonId, bool enabled);
void SetJumpList(...);  void Flash(int times=5, bool alsoTaskbar=true);  void FlashUntilForeground();
void SetAppUserModelID(const std::wstring&);
```
###block_orange_start

- **`版本`**：均 `v1.9.6`。

---

# DPI

- 进程级 Per-Monitor-v2 在静态初始化设置（回退 `SetProcessDPIAware`）。
- `WM_DPICHANGED` 会重建整条渲染链并清空所有缓存。

###block_red_start
**易错**

- 元素缓存会在 DPI 变更时被清；但子布局**不需要**你手动重测。
###block_red_end

---

# 无障碍 / 信号

```cpp
void SetAccessibilityEnabled(bool);   bool IsAccessibilityEnabled() const;   // 默认开，v1.17.0
UIElement* GetFocusedElement/HoveredElement/PressedElement() const;
void FocusElement(UIElement*);
ZSignal<> Activated, Deactivated;   ZSignal<bool*> Closing;   ZSignal<> Closed;
ZSignal<float, float> SizeChanged;   // client size in DIP
ZSignal<float> DpiChanged;           // DPI scale (96 = 1.0)
ZSignal<> BackdropUnsupported, DeviceLost;   ZSignal<HRESULT> RenderingError;
std::shared_ptr<Timer> CreateTimer(int intervalMs = 1000);
```
- `SizeChanged` 在客户端 DIP 尺寸实际变化时触发（最小化时不触发）；初始尺寸用 `GetClientWidthDip/HeightDip()` 读取。`DpiChanged` 在 DPI 变化时先触发，即使后续设备重建失败；DIP 客户端尺寸变化时会再触发 `SizeChanged`。

###block_orange_start

###block_red_start
**易错**

- `Closing` 里把 `*cancel = true` 可取消关闭。`Closing` 的参数是 `bool*`（不是引用）。
- `FocusElement(e)` 只接受属于该窗口、父链全部可见且有效启用的元素；隐藏或禁用当前焦点所在子树会主动清除焦点。窗口切换、页面切走或控件卸载时不会保留悬在隐藏子树里的焦点指针。
###block_red_end

---

# 弹窗窗口行为（v1.27.3）

```cpp
enum class Placement { SystemDefault, CenterOwner, CenterScreen };
enum class MoveBounds { Unrestricted, OwnerClient, MonitorWorkArea };
enum class CloseReason { Programmatic, Caption, Escape, System, Forced };
void SetPlacement(Placement);   Placement GetPlacement() const;
void CenterOnOwner();   void CenterOnScreen();
void SetMovable(bool);   bool IsMovable() const;
void SetCloseEnabled(bool);   bool IsCloseEnabled() const;
void SetCloseOnEscape(bool);   bool GetCloseOnEscape() const;
void SetFollowOwner(bool);   bool GetFollowOwner() const;
void SetMoveBounds(MoveBounds);   MoveBounds GetMoveBounds() const;
void RequestClose(CloseReason = CloseReason::Programmatic);   void ForceClose();
ZSignal<> Opening, Opened, BehaviorChanged;
ZSignal<CloseReason, bool*> CloseRequested;   ZSignal<CloseReason> CloseAccepted, CloseCancelled;
```

- `CenterOwner` 仅在未显式设置初始位置时生效；`SetPosition` 会标记为显式位置。
- `FollowOwner` 让 owned 子窗口在 owner 移动时跟随；`MoveBounds` 同时用于拖动和屏幕/工作区裁剪。
- 关闭优先级：`CloseRequested` 可拦截；`ForceClose` 跳过拦截但仍走正常 HWND 清理。
- 首次 `Show` 前会推进一帧，减少弹窗首帧空白。

---

# 基础控件

> 本类控件共享的坑：文本布局按 `(文本, 盒, 格式)` 全局缓存；改内部字符串务必走 setter（否则绕过失效逻辑）；`Color` 分量是 [0,1]；`SetEnabled(false)` ≠ `SetVisible(false)`。

---

# Label

###block_green_start
**推荐**

- 只读文字、富文本和图标优先用 Label；加 `SetAlignment` 控制对齐，图片用 `SetImage` + `SetImageFit`。
###block_green_end

###block_orange_start
**警告**

- 自动换行依赖明确可用宽度；先给父容器或 Label 显式宽度，再看高度测量结果。
###block_orange_end

```cpp
enum class TextOverflow { Wrap, Ellipsis };
enum class HAlign { Left, Center, Right };   enum class VAlign { Top, Center, Bottom };
Label(const std::wstring& text = L"");   // 默认空文本；不再自动显示 "Label"
void SetText(const std::wstring&);   std::wstring GetText() const;      // 失效布局 + 重绘
void SetTextFast(const std::wstring&);   // 仅池化 rebind：自身脏、不冒泡、不重绘
struct LabelRun { std::wstring text; std::optional<FontSpec> font; Color color = Color(0,0,0,0); bool underline = false; };
void SetRichText(const std::vector<LabelRun>&);  void ClearRichText();  bool HasRichText() const;
enum class RichTextClip { None, Clip, Ellipsis };  void SetRichTextClip(RichTextClip);  RichTextClip GetRichTextClip() const;
void SetTextColor(Color);   void SetTextOverflow(TextOverflow);
void SetAlignment(HAlign, VAlign);   void SetPadding(const Thickness&);
void SetBackgroundColor(Color);  void SetBackgroundCornerRadius(float);
void SetLineSpacing(float);  void SetMaxLines(int);   // 仅在 Wrap 下有意义
void SetImage(std::shared_ptr<Image>);   void SetIcon(Icon, float size=0);
void AddChild(std::shared_ptr<UIElement>);   // 图标/文本之后的内联子元素
std::wstring GetToolTip() const override;   // 省略时自动全量 tooltip（v1.17.0）
```

###block_red_start
**易错**

- `SetTextFast` 不重绘——池化容器（ListView/TableView）用它 + 容器自己重绘。直接用它设文本可能“看不到更新”。
- 同时设了 image 与 glyph 时 **image 优先**。
- `GetDesiredSize()` 只是上一次 `Measure` 的结果；用 `FLT_MAX` 直接测量得到的是理想尺寸，不代表父容器夹取后的尺寸。
###block_red_end
- 省略号判断与 Arrange 统一使用 0.5 DIP 容差，避免小数字号下可容纳文本被误截断。

- **`版本`**：`SetIcon` 家族 `v1.13.0`；省略自动 tooltip `v1.17.0`。

---

# Button

###block_green_start
**推荐**

- 普通点击连接 `Clicked`；文字用 `SetText`，纯图标用 `SetIcon`，可点击卡片用主题悬停/按下色。
###block_green_end

###block_orange_start
**警告**

- `Clicked` 同步触发，槽里可能隐藏、禁用或销毁按钮；回调返回后不要继续假设控件仍可用。
###block_orange_end

```cpp
ZSignal<> Clicked;   ZSignal<bool> Toggled;     // Toggled 需先 SetCheckable(true)
ZSignal<int> DropSelected;   ZSignal<> DropMenuOpened;   // 菜单项索引 / 菜单打开
Button(const std::wstring& text = L"Button");
void SetText/SetIcon/SetIconColor(...);
void SetColors(Color normal, Color hover, Color pressed);   void SetTextColor(Color);
void SetCornerRadius(float);   void SetHoverAnimationSpeed(float);
void SetCheckable(bool);  void SetChecked(bool);  bool IsChecked() const;
void SetAutoRepeat(bool enable, float intervalMs=400);   // 长按重复
void SetAutoSizeToText(bool);   inline static bool AutoSizeToText;   // 默认 true：按文案撑宽
std::shared_ptr<Label> GetLabel();  void SetContent(std::shared_ptr<UIElement>);  void ClearContent();
void SetDropWriteBack(bool);  void SetDropOpenOnClick(bool);   // 两个独立开关（2×2）
void SetDropItems(const std::vector<std::wstring>&, int selected=-1);  void SetDropMenu(std::shared_ptr<Menu>);  void ShowDropMenu();
```
- 默认 `120×36`；按钮按下+抬起都在内部才 `Clicked`（**点击始终回调**）。
- **富文本**：内部 `Label` 已经是真正的子元素，`GetLabel()->AddChild(...)` 的子元素会被合成/布局/绘制；也可 `SetContent` 换成任意 `UIElement`。
- **下拉 2×2**：`SetDropWriteBack` 控制菜单选中是否回写按钮文字；`SetDropOpenOnClick` 控制按钮 `Clicked` 之后是否打开菜单。菜单是**单选**（上次选中项有标记）；选中触发 `DropSelected(index)`，可用 `GetDropSelectedIndex/GetDropSelectedText` 读取。`SetDropItems` 是文字列表快捷方式；自定义菜单用 `SetDropMenu`。
- **主按钮 / 展开区**：主区域点击始终 `Clicked`；右侧展开区（与主区域之间有一条跟随主题的浅色短分隔线）**只打开菜单，不触发 `Clicked`**；点菜单项只触发 `DropSelected`，不会触发 `Clicked`。`DropOpenOnClick=false` 时主区域只回调，菜单仍可由展开区打开。
- 鼠标、键盘与 UIA `Invoke` 共用同一条激活路径；一次按压中的重复 MouseDown 会被忽略。激活或 `Toggled` 回调隐藏、禁用或销毁按钮后，后续逻辑不会继续访问已失效按钮；若按钮仍存活且可用，`DropOpenOnClick` 才继续打开菜单。
- 自动连发会在松键、指针取消、键盘失焦、隐藏或从窗口卸载时停止。下拉选择按 `MenuItem` 对象身份跟踪，不保存易失效的下标：菜单重排后 `GetDropSelectedIndex()` 返回新位置，删除该项后返回 `-1`，且按钮/菜单/菜单项已销毁时不会再派发旧回调。

###block_red_start
**易错**

- 非 checkable 时 `IsChecked()` 无意义；`SetContent` 的内容在扣除 `padding` 和右侧箭头后的矩形内布局。
###block_red_end

- **`版本`**：`v1.21.0` 起按钮**默认按文案自动撑宽**；`v1.23.3` 支持富文本内容与下拉 2×2 组合。

---

# TextBox（单行）

###block_green_start
**推荐**

- 用 `SetText/GetText` 读写，`TextChanged` 做实时逻辑；限长、过滤和错误态分别用现成 setter。
###block_green_end

###block_orange_start
**警告**

- 文本回调和拖拽都可能触发窗口/控件生命周期变化；外层持有 weak/窗口 id，回调后先检查仍存活再继续。
###block_orange_end

```cpp
ZSignal<const std::wstring&> TextChanged;   ZSignal<> ReturnPressed;
void SetText(const std::wstring&);   // 会去掉 \r\n、截断到 maxLength、清撤销
void SetPlaceholder(...);  void SetPasswordMode(bool);  void SetMaxLength(int);   // -1 不限
void SetRevealPassword(bool);  bool IsPasswordRevealed() const;  void TogglePasswordReveal();
void SetPasswordRevealButtonVisible(bool);  bool IsPasswordRevealButtonVisible() const;
void SetReadOnly(bool);    void SetInputFilter(std::function<bool(wchar_t)>);
void SetError(bool);   void SetImeEnabled(bool);        // v1.12.0
void SetCursorBlinkInterval(float);  void SetCursorColor(Color);  void SetCursorThickness(float);
void SetFocusedBackgroundColor(Color);  void ClearFocusedBackgroundColor();
void SetFocusedBorderColor(Color);  void ClearFocusedBorderColor();  void SetIndicatorAlwaysVisible(bool);
void SelectAll/Copy/Cut/Paste/Undo/Redo();
int GetSelectionStart/End/CursorPosition() const;  void SetSelection(int,int);
```

###block_red_start
**易错**

- `SetImeEnabled(false)` 会抑制 IME/屏幕键盘（`IsTextInput()` 返回 `imeEnabled_`）。
- 程序化 `SetText` **不产生撤销步**。
- `SetMaxLength` 以 UTF-16 码元计数；限长截断正好切在代理对中间时会回退到高代理项之前，不会把一对拆开。用户键入与粘贴统一经过输入过滤器、限长和完整代理对校验，整次插入被拒绝时文本不变。
- 只读或禁用状态的 `TextBox`/`TextEdit` 不接受拖放插入。从窗口卸载（包括跨窗口迁移时的卸载阶段）会清理焦点、悬停、鼠标捕获、待组合代理项和 IME 组合状态，避免残留输入状态进入另一个窗口。
###block_red_end

- **`版本`**：error/indicator/IME `v1.12.0`；`v1.18.0` 修 shift+点击语义（无选区时也自锚点扩展）。

密码模式默认隐藏；右侧眼睛按钮可切换明文/密文。代码用 `SetRevealPassword` / `TogglePasswordReveal` 控制显示状态，`SetPasswordRevealButtonVisible(false)` 可隐藏按钮。

---

# TextEdit（多行编辑器 / 只读查看器）— v1.18.0

###block_green_start
**推荐**

- 交互编辑用 TextEdit，只读日志/查看用只读模式；滚轮先在自身滚动范围消费。
- 长日志优先用 `AppendPlainText()` 或 `ReplaceRange()` 做区间更新；只读扫描/前缀检查用 `GetTextView()`，避免反复 `GetText()` 复制全文。
###block_green_end

###block_orange_start
**警告**

- 到达本地滚动边界后滚轮必须返回 false 给外层 ScrollViewer，否则页面会突然滚不动。
###block_orange_end

> `QPlainTextEdit` 风格：行号、换行、Tab 缩进、跨行选择、剪贴板、撤销/重做、查找、只读富文本。

```cpp
enum class WrapMode { NoWrap, WidgetWidth };
ZSignal<const std::wstring&> TextChanged;   ZSignal<int,int> CursorPositionChanged;  ZSignal<> SelectionChanged;
std::wstring ToPlainText() const;  void SetPlainText(const std::wstring&);   // 清撤销
std::wstring_view GetTextView() const;   // 只读零拷贝视图，下次修改前有效
void SetText(const std::wstring&);  void SetText(std::wstring&&);   // 右值可移动，少一次整文复制
void AppendPlainText(const std::wstring&);  void InsertPlainText(const std::wstring&);
bool ReplaceRange(int start, int length, const std::wstring& replacement);   // 一个撤销步骤
void SetRichText(const std::vector<std::vector<TextRun>>&);   // 强制只读；TextRun{ text, font, color, underline }
void SetReadOnly(bool);  void SetShowLineNumbers(bool);  void SetShowNewlines(bool);
void SetWrapMode(WrapMode);  void SetTabSize(int);  void SetInsertSpaces(bool);
int GetCursorLine/Column() const;  void SetCursorLineColumn(int,int);   // 0 基
void SelectLine(int);  void SelectWordAt(int);  bool Find(const std::wstring&, bool fwd=true, bool matchCase=false);
void EnsureCursorVisible();  float GetScrollOffsetY() const;  void SetScrollOffsetY(float);
bool UseCache() const override { return false; }
bool AcceptsTab() const override { return !readOnly_; }   // 依赖基类新虚函数
```
- 默认 `Consolas 14`、`320×160`、tabSize 4。
- 普通输入、删除、粘贴、拖拽、IME、`AppendPlainText`、Range 编辑和撤销/重做只重建受影响行的 DWrite 布局；`SetPlainText` 用公共前后缀 diff 复用未修改行的缓存。
- **`版本`**：`v2.3.3` 新增 `ReplaceRange` / `GetTextView`、右值设置、增量行缓存和局部撤销记录。
- **`版本`**：`v2.3.4` 起完整历史只保留轻量 `LineMetrics`，DWrite layout 按当前视口懒建并进入 64～1024 容量 LRU；正文、选区、行号和命中也只遍历可视行。未访问行只做不创建 layout 的轻量估算，进入视口后再实测修正。

最小示例：
```cpp
auto edit = std::make_shared<TextEdit>();
edit->SetPlainText(L"hello\nworld");
edit->SetShowLineNumbers(true);
root->AddChild(edit);                 // 记得给尺寸或让它随布局铺满
```

###block_red_start
**易错**

- 换行宽度变化会清空全部行度量与旧 layout 缓存；虚拟视口仍只为当前可见行重新创建 DWrite layout，不会为 10 万行历史一次性建满。
- 字体、换行模式、制表位等全局几何变化会主动清空几何缓存；普通文本编辑不会。
- 富文本**构造即只读**。行/列 API 是 **0 基**。
- 因 `AcceptsTab` 为真，Tab 是**插入缩进**而非切换焦点。
###block_red_end

---

# ComboBox

###block_green_start
**推荐**

- 用 `SetDropItems`/索引 API 填选项；悬停和选中由主题统一成整行内缩圆角项。
###block_green_end

###block_orange_start
**警告**

- 本体宽度、下拉宽度和拉伸由同一几何契约决定；有限父宽下先设 FillWidth/显式宽度，避免下拉与布局脱节。
###block_orange_end

```cpp
ZSignal<int> SelectionChanged;   ZSignal<> DropDownOpened, DropDownClosed;
void AddItem/SetItems/InsertItem/RemoveItemAt/ClearItems(...);
void SetSelectedIndex(int);  int GetSelectedIndex() const;   // 过滤后“可见序”
void SetSelectedSourceIndex(int);  int GetSelectedSourceIndex() const;   // v1.15.0：源序
void SetItemDisabled(int visibleIndex, bool);   // 按源索引持久
void SetEditable(bool);  void SetFilterEnabled(bool);  void ApplyFilter();
void SetMaxPopupWidth(float);   float GetMaxPopupWidth() const;   // 下拉弹层宽度上限
void SetAutoSizeToContent(bool);   bool IsAutoSizeToContent() const;   // 默认 false
```

###block_red_start
**易错**

- 下拉画在全局 `DrawOverlay`，可超出控件边界；内置下拉层通过同一 `OverlayDrawScope` 报告展开面板及阴影范围，不能绕过 DamagePlan。
- 弹层默认最大宽度 360px；超长选项单行省略，不会把整个弹层无限撑宽。
- 收起态默认保持控件设定宽度，不随选项文本改变；需要自适应时显式启用 `SetAutoSizeToContent(true)`。
- `GetSelectedIndex()` 是**过滤后可见序**；`SetItemDisabled` 按**源索引**持久（v1.15.0 修）。
- `SetSelectedIndex` 先提交内部选择、文本与收起状态，再发出 `SelectionChanged`；回调可以替换数据或销毁控件，回调返回后不会再访问旧数据。过滤时优先按源索引保留选择（同名项也稳定），插入/删除会同步修正映射，自动选中会跳过禁用项。
###block_red_end

- **`版本`**：下拉几何/状态 `v1.12.0`；源索引 API `v1.15.0`；下拉箭头随展开进度旋转（smoothstep，`v1.19.0`）。自 `v1.31.0` 起，绘制、悬停、点击与宽度限制共用同一份动画几何矩形。

---

# 选择与输入

> 本类共性：多个控件会**同时**发“过程信号”和“提交信号”；静态 `DrawBox` 与数据视图共用，改外观会同时影响列表/表格/树的勾选行。

- `CheckBox`、`RadioButton`、`ToggleSwitch`、`Slider`、`ProgressBar` 的状态/数值信号都是同步派发的。对应的状态设置函数与鼠标按下、拖动、抬起路径在回调返回后会检查控件是否已被销毁，若是则停止后续访问；调用方不应假设同步回调之后控件仍然存在。

---

# CheckBox

###block_green_start
**推荐**

- 用 `SetChecked/IsChecked` 与状态信号同步业务，不要通过绘制颜色猜状态。
###block_green_end

###block_orange_start
**警告**

- 状态信号同步派发；槽里销毁控件后，控件会停止后续访问，但调用方不应再保存裸指针。
###block_orange_end

```cpp
enum class State { Unchecked, PartiallyChecked, Checked };
ZSignal<bool> Toggled;   ZSignal<State> StateChanged;
void SetChecked(bool);  void SetState(State);  void Toggle();  void SetTriState(bool);
void SetSize(float);  float GetBoxSize() const;  Rect GetBoxRect() const;
static void DrawBox(...);   // 可复用的勾选框绘制（数据视图也用）
```
- `SetSize()` 只设置勾选框本体；带标签时整控件自然宽度为“本体 + 6px + 文本”，需要限制整块外框时使用 `SetWidth / SetHeight`。
- **`版本`**：早期加入（`1d886f5`，v1.6.0 之前）。

---

# RadioButton / RadioGroup

###block_green_start
**推荐**

- 互斥选项放进 RadioGroup，用组管理当前项；单体 RadioButton 只表达自身选中。
###block_green_end

###block_orange_start
**警告**

- 切换组时旧项失活和新项激活都属于同一同步调用，监听器不要依赖中间态顺序。
###block_orange_end

```cpp
class RadioButton { ZSignal<bool> CheckedChanged; ZSignal<> Clicked; void SetChecked(bool); ... };
class RadioGroup  { enum class Orientation { Vertical, Horizontal };
                    ZSignal<int> SelectionChanged;
                    std::function<bool(int newIdx, int oldIdx)> SelectionChanging;   // 返回 false 可否决
                    int AddItem(const std::wstring&);   int AddItemSelected(const std::wstring&, bool selected);
                    int AddButton(std::shared_ptr<RadioButton>);   int AddButtonSelected(std::shared_ptr<RadioButton>, bool selected);
                    std::shared_ptr<RadioButton> GetButton(int index) const; int GetItemCount() const; void SetSelectedIndex(int); ... };
```

###block_red_start
**易错**

- 单独一个 `RadioButton` 不做互斥；互斥由 `RadioGroup` 保证。
###block_red_end

- **`版本`**：`v1.11.0`。

---

# ToggleSwitch

###block_green_start
**推荐**

- 用 `SetOn/IsOn` 与 Toggled 信号表达二元状态；拖动手势由控件自己处理。
###block_green_end

###block_red_start
**错误**

- 开关轨道和圆形滑块有自己的几何，不应被通用圆角设置改成矩形。
###block_red_end

```cpp
ZSignal<bool> Toggled;   void SetOn(bool);  bool IsOn() const;
void SetIndeterminate(bool);   // 半选外观
void SetSize(float w, float h);  void SetTrackSize(float w, float h);  Rect GetTrackRect() const;
inline static float DefaultAnimationDuration;   // 一次完整动画时长(秒)，默认 0.18
```
- 默认 50×24。
- `SetSize / SetWidth / SetHeight` 定义整个控件外框；轨道默认保持 50×24，需要单独改轨道时用 `SetTrackSize()`。带标签时标签占用轨道右侧剩余宽度。
- 点击在**松开时**切换；按住左右拖动时 knob 跟随鼠标，松开按拖动进度 >= 0.5 决定开/关。拖动期间轨道颜色同步变化。
- **`版本`**：`v1.21.0` 起滑块/底色/悬停改为**时长驱动 ease-in-out**；`v1.26.0` 支持 WinUI3 风格按住拖动，默认时长调为 0.18s。`SetAnimationSpeed` 仍保留"越大越快"（换算成时长倍率）。

---

# Slider

###block_green_start
**推荐**

- 先设 min/max/value，再按需要设置步长；宽度交给父布局或用 FillWidth，不要写死小宽度。
###block_green_end

###block_orange_start
**警告**

- 拖动期间的数值信号会连续派发；重计算放到松手回调或自己做节流。
###block_orange_end

```cpp
ZSignal<float> ValueChanged;   ZSignal<> SliderReleased;
void SetRange(float min,float max);  void SetValue(float);  void SetStep(float);  void SetSnapToStep(bool);
float GetDisplayValue() const;   // 动画中的显示值（刻度位置），用于调试/测试
```

###block_red_start
**易错**

- `ValueChanged` 在拖动中**连续**触发；提交用 `SliderReleased`。
- 普通拖动**不做显示缓动**（跟手）；点击轨道和开启 `SetSnapToStep` 时才缓动到目标/吸附点。
###block_red_end

- **`版本`**：`v1.18.0` 修 0 宽时 0/0→NaN 静默把值设成 min/max；`v1.26.0` 区分拖动/点击/吸附缓动并新增 `GetDisplayValue()`。

---

# NumberBox（+ 内部 SpinButton）

###block_green_start
**推荐**

- 设置范围和步长后交给 NumberBox 校验；非法/越界输入进入错误态并拒绝提交。
###block_green_end

###block_orange_start
**警告**

- 空文本、非数字和越界不是同一件事；需要允许空值时必须由调用方明确处理分支。
###block_orange_end

```cpp
ZSignal<double> ValueChanged;   ZSignal<const std::wstring&> TextChanged;
void SetValue(double, bool fire=true);  void SetRange(double lo,double hi);
void SetStep(double);  void SetDecimals(int);  void SetWrap(bool);
void SetDefaultValue(double);  void ResetToDefault();
void SetReadOnly(bool);  bool IsReadOnly() const;
```

###block_red_start
**易错**

- 数字文本只接受可选正负号、十进制数字和至多一个小数点；空串、纯符号、多余小数点、空白、指数写法及 `NaN`/`Inf` 都视为非法。输入超过 `[min,max]` 也立即显示错误态；非法或越界文本保持上一次有效值，失焦或回车不会把它静默钳制后提交；`Esc` 恢复当前有效值。
- `SetValue` 只接受有限值并按 `[min,max]` 钳制；`SetRange` 拒绝非有限值或 `lo > hi`，`SetStep` 对非有限/非正值回退为 1，`SetDecimals` 限制到 `0..12`。`SetDefaultValue` 只接受有限值。
- 可编辑时 `Up`/`Down` 步进、`Esc` 撤销未提交文本；只读状态禁止键入、步进、清除键、滚轮和方向键改值，`SetEnabled` 会同步到内部输入框。步进按钮先提交当前合法编辑值；若 `ValueChanged` 回调重入修改值或销毁控件，外层更新会立即停止。
###block_red_end

- **`版本`**：`v1.12.0`；`ResetToDefault` 清错误 `v1.12.2`。

---

# ProgressBar

```cpp
ZSignal<float> ValueChanged;
void SetValue(float);          // 归一化到 [0,1]
void SetRange(float min,float max);  void SetRangeValue(float);   // [min,max]
void SetIndeterminate(bool);   void SetIndeterminateBlockWidth(float);  void SetIndeterminateSpeed(float);
inline static float DefaultValueAnimDuration;   // 数值缓动时长(秒)，默认 0.22
```

###block_red_start
**易错**

- `SetValue` 是 `[0,1]`，`SetRangeValue` 是 `[min,max]`，**别混用**。
###block_red_end

- **`版本`**：`v1.21.0` 起数值变化有**缓动**（内部 `displayValue_` 时长驱动，填充条与 `%` 文字同步，到点即停）；同版本修**拉伸后内填充圆角与外框对不上**（轨道/裁剪/边框原用成员 `height_`，改用 `arrangedRect_.height/2`）。

---

# ProgressRing

###block_green_start
**推荐**

- 用 Value/范围 API 驱动进度环，尺寸由父布局或显式宽高决定。
###block_green_end

###block_red_start
**错误**

- 圆环和胶囊有自己的几何，不能被通用圆角 token 改成圆角矩形。
###block_red_end

```cpp
void SetValue(float);  void SetIndeterminate(bool);  void SetThickness(float);
bool UseCache() const override { return false; }   // 每帧重绘
```
- **`版本`**：`v1.12.0`；`UseCache=false` `v1.12.2`；NaN/Inf 守卫 `v1.14.0`。

---

# ScrollViewer

###block_green_start
**推荐**

- 内容交给 `SetScrollableContent`；优先让 ScrollViewer 管理视口、滚动条、裁剪和滚轮冒泡。
###block_green_end

###block_orange_start
**警告**

- 布局会按视口宽测内容，并在竖向滚动条出现后处理变窄宽度；子项不要用无限宽自然尺寸撑破它。
###block_orange_end

```cpp
enum class ScrollBarVisibility { Auto, Always, Hidden };
ZSignal<float,float> ScrollChanged;   // (offsetX, offsetY)，动画中也发
void SetContent(std::shared_ptr<UIElement>);
void SetVertical/HorizontalScrollEnabled(bool);
void SetVertical/HorizontalScrollBarVisibility(ScrollBarVisibility);
void SetScrollBarWidth(float);  void SetScrollWheelStep(float);  void SetAnimationSpeed(float);
void ScrollTo(float x,float y,bool animated=true);  void ScrollBy(...);
float GetScrollOffsetX/Y() const;
```

###block_red_start
**易错**

- `Hidden` 仍允许程序化/滚轮滚动（只是不显示条）。
- 默认滚轮步长 42 DIP、`animationSpeed = 14`，使用逐帧指数平滑；`SetScrollWheelStep` 调步长，`SetAnimationSpeed` 调逼近速度。高频滚轮/触控板不会反复重置动画起点。
###block_red_end

- **`版本`**：`v1.18.0` 起 `ScrollViewer::UseCache()==false`（内容常变/可滚动，缓存无益且占大位图）。

---

# ScrollBar（独立可复用）

```cpp
std::function<void(float value, bool animate)> ValueChanged;
explicit ScrollBar(bool vertical);
void SetRange(float value, float maxValue, float viewportSize);   // 宿主每帧推入
void SetBarWidth(float);  void SetMinLength(float);  void SetHitExtra(float);
void SetColors(D2D1_COLOR_F thumb, D2D1_COLOR_F hoverThumb, D2D1_COLOR_F track);
void SetIdleDelay(float);  void SetAutoShrink(bool);  void MarkActive();
inline static float ShrunkWidthRatio;   // 默认 0.30
```
- 拖动 → `animate=false`（跟手）；点轨道 → `animate=true`。悬停扩张 + 空闲缩小；宿主用 `ShrunkWidthRatio` 预留槽位。

###block_red_start
**易错**

- `ValueChanged` 是 `std::function`（不是 `ZSignal`），签名 `(float, bool)`。
- `ShrinkTarget` 的“空闲等待缩小”倒计时**不再**算作活跃动画——否则会把整窗顶进动画模式导致数据重绘不落屏。代价：空闲缩小变**惰性**（到点后由下一帧触发）。
###block_red_end

- **`版本`**：`v1.11.0` 起独立复用；`ShrunkWidthRatio` `v1.13.0`。

---

# SplitView

###block_green_start
**推荐**

- 用 pane 长度 API 配置两侧区域和折叠状态；动画由控件测量进度驱动。
###block_green_end

###block_orange_start
**警告**

- 折叠/展开共享同一侧别状态；调整 pane 时同时考虑最小值和拖动释放后的缓动。
###block_orange_end

```cpp
enum class Orientation { Vertical, Horizontal };   // Vertical = 左右两栏 + 竖直分隔条
ZSignal<float> SplitChanged;   // 新比例 0..1
void SetFirst/SetSecond(std::shared_ptr<UIElement>);
void SetSplitRatio(float);  void SetSplitterWidth(float);  void SetMinFirst/MinSecond(float);
void SetInsufficientSpaceDefaultSide(int);  int GetInsufficientSpaceDefaultSide() const;
void SetAutoCollapseOnInsufficientSpace(bool);  bool GetAutoCollapseOnInsufficientSpace() const;
ZSignal<int> CollapsedChanged;   // 0=未折叠 1=第一栏 2=第二栏
void SetCollapseEnabled(bool);   bool IsCollapseEnabled() const;   void SetCollapseThreshold(float);
void CollapseFirst/CollapseSecond();   void Expand();   bool IsFirstCollapsed/IsSecondCollapsed() const;
void SetExpandButtonColors(Color,Color,Color);   void SetExpandButtonSize(float w,float h);
void SwitchToFirst/SwitchToSecond(bool animate = true);  void SwitchToPane(int side, bool animate = true);
void SetSwitchAnimationDuration(float);  void SetSwitchAnimationEasing(Easing);
bool IsSwitching() const;  float GetSwitchProgress() const;  int GetActivePane() const;
ZSignal<int> ActivePaneChanged;   // 1=first, 2=second
bool UseCache() const override { return false; }
```
- **折叠（`v1.21.0`）**：分隔条拖近边缘时只显示半透明方向预览，松手后才把该侧尺寸缓动到 0。边缘随后出现展开按钮，点击缓动回 `SetMinFirst/MinSecond`（未设则回折叠前比例）；可用 `SetCollapseEnabled(false)` 整体关闭。
- **全屏面板切换（v1.28.0）**：`SwitchToFirst/Second` 从一个完整面板滑动过渡到另一个完整面板（类似 PageHost），不依赖两面板同时容得下；方向/时长/缓动可配置，结束后更新折叠状态并发出 `ActivePaneChanged`。
- 当剩余空间连 `minFirst + minSecond` 都放不下时，展开按钮仍然显示，但会变灰、不可悬停也不可点击；空间恢复后自动重新启用。

###block_red_start
**易错**

- `Orientation` 命名反直觉（`Vertical` 指竖直分隔条、水平排列两栏）。
- 覆盖层与本控件内部的 `Overlay` 子元素有关——它是**最后一个子元素**（框架按子元素顺序绘制），所以天生画在两栏内容**之上**；不要试图在 `SplitView::Draw` 里画这类装饰（会被内容盖住）。
###block_red_end

- **`版本`**：`v1.12.0`；NaN/Inf 守卫 `v1.14.0`；折叠/小按钮 `v1.21.0`。

---

# Drawer（v1.25.0）

###block_green_start
**推荐**

- 先选 Overlay/Push/Permanent 与四边方向，再设置面板内容和遮罩；Esc/点外部关闭由控件统一处理。
###block_green_end

###block_orange_start
**警告**

- Overlay 的命中区域必须跟可见带圆角面板一致，透明基座不能挡住底层页面。
###block_orange_end

```cpp
enum class DrawerSide { Left, Right, Top, Bottom };
enum class DrawerMode { Overlay, Push, Permanent };
ZSignal<bool> OpenChanged;  ZSignal<> Opened, Closed, ScrimClicked;
void SetContent/SetPanel(std::shared_ptr<UIElement>);
void SetSide(DrawerSide);  void SetMode(DrawerMode);  void SetPanelSize(float);
void SetPanelPadding(const Thickness&);  void SetPanelCornerRadius(float);
void SetPanelBackgroundColor(Color);  void SetPanelBorderColor(Color);
void SetPanelShadow(bool);  void SetPanelShadowColor(Color);
void SetContentBorder(bool);  void SetContentBorderColor(Color);  void SetContentBorderCornerRadius(float);
void SetScrimColor(Color);  void SetScrimOpacity(float);  void SetModal(bool);
void SetDismissOnScrimClick(bool);  void SetDismissOnEscape(bool);
void SetFocusOnOpen(std::shared_ptr<UIElement>);
void SetAnimationDuration(float);  void SetAnimationEasing(Easing);
void Open/Close/Toggle();  bool IsOpen/IsAnimating() const;  float GetOpenProgress() const;
```
###block_list_start
###block_item_start
**Overlay**

圆角遮罩覆盖内容；点外部或 Esc 关闭。适合导航、筛选等临时面板。
###block_item_end
###block_item_start
**Push**

打开时内容让位，面板参与布局；适合需要同时查看列表和详情的场景。
###block_item_end
###block_item_start
**Permanent**

常驻侧栏，无动画/遮罩，`Close` 无效；适合固定导航或设置入口。
###block_item_end
###block_list_end

###block_green_start
**推荐**

优先把 `Drawer` 当根布局或放进 `GridLayout` 的 cell；普通内容放 Overlay，需要内容缩窄时用 Push，长期导航用 Permanent。面板内容用 `SetPanel`，主内容用 `SetContent`。
###block_green_end

###block_orange_start

###block_red_start
**易错**

- `SetContent` 是主内容（会被抽屉遮住/让位），`SetPanel` 才是抽屉面板。把面板内容塞进 `SetContent` 不会得到面板背景、内边距、圆角和阴影。
- `SetPanelSize` 是面板**外框**尺寸；默认 16px 内边距会先从面板内容中扣除（例如 `200` 的外宽只剩 `168` 给内容）。面板内容需要更宽时，调大 `SetPanelSize` 或减小 `SetPanelPadding`。
- `Drawer` 是布局控件，只覆盖它自己的 arranged rect（根布局或某个 `GridLayout` cell），**不覆盖**窗口标题栏/菜单栏；要压暗整个内容区就放在对应区域的最外层。
- `Open()` 立即把目标状态设为打开并触发 `OpenChanged`；`Opened`/`Closed` 要等动画结束才触发。`IsOpen()` 返回目标状态，不是当前进度；动画中请用 `IsAnimating()` / `GetOpenProgress()`。
- `Permanent` 模式会强制打开、进度直接为 1、无动画/遮罩；`Close()` / `SetOpen(false)` 被忽略。从 Permanent 切回 Overlay/Push **不会自动关闭**，需要再调 `Close()`。
- Scrim 只在 Overlay 模式存在；`SetDismissOnScrimClick` / `ScrimClicked` 只在 `SetModal(true)` 且进度 > 0 时生效。`SetModal(false)` 后点击会落到内容上，`ScrimClicked` 不会触发。
- `SetScrimOpacity(0)` 只是把遮罩画成透明，模态命中仍在（仍拦截点击）；要穿透请用 `SetModal(false)`。
- `SetContentBorder` 只在 Overlay 模式绘制；Push/Permanent 没有内容边框。`SetPanelShadow` 的内层会被不透明面板背景覆盖，只有外侧阴影可见，边框最后绘制。
- Esc 拦截和 `SetFocusOnOpen` 都要求 `Drawer` 已挂到 `Window`；还没 attach 时不会注册 Esc，也不会执行聚焦。
###block_red_end

- **`版本`**：`v1.25.0`。

---

# TabView

```cpp
struct Tab { std::shared_ptr<Label> label; std::shared_ptr<Page> page; bool closable; ... };
ZSignal<int> SelectionChanged;   ZSignal<int> TabCloseRequested;
int  AddTab(const std::wstring&, std::shared_ptr<UIElement> content=nullptr, bool closable=false, int id=-1);
int  AddTab(std::shared_ptr<Label>, ...);  int FindTabById(int) const;  int GetTabId(int) const;  bool RemoveTabById(int);
void InsertTab(int, ...);  void RemoveTab(int);  void ClearTabs();
void SetTabTitle(int, ...);  void SetTabLabel(int, std::shared_ptr<Label>);  void SetTabContent(int, ...);
void SetSelectedIndex(int);  int GetSelectedIndex() const;
void SetTransitionDirection(PageHost::TransitionDirection);  void SetAutoTransitionDirection(bool);
```

###block_red_start
**易错**

- 内容由内部 `PageHost` 承载；`AddTab` 首个页签会自动选中并触发 `SelectionChanged`。
- `SetSelectedIndex`/切换是**异步**的（过渡动画结束才定），`GetSelectedContent()`/索引在动画期间可能仍是旧值。
###block_red_end

- **`版本`**：`v1.11.0`；Label 化标题 + `SetTabLabel` `v1.13.0`；加锁 `v1.15.0`。

---

# MenuItem

###block_green_start
**推荐**

- 普通项、复选项、单选项、子菜单和横向 Row 用现成工厂；动作放 Clicked 或菜单回调。
###block_green_end

###block_orange_start
**警告**

- 菜单项回调可能打开模态框；框架会排队派发以避免在菜单析构栈上直接重入。
###block_orange_end

```cpp
enum class Type { Normal, Separator, Submenu, Row };
enum class MenuRowLayout { Inline, IconTop };
enum class MenuRowWidth { Equal, ContentFit };
struct MenuRowOptions {
    int columns = 0;   float gap = 4.0f;   float minItemWidth = 72.0f;   float maxItemWidth = 180.0f;
    float inlineHeight = 32.0f;   float iconTopHeight = 64.0f;
    float iconSize = 18.0f;   float iconTopSize = 24.0f;
    MenuRowLayout layout = MenuRowLayout::Inline;   MenuRowWidth width = MenuRowWidth::Equal;
    bool showShortcuts = false;
};
std::wstring text;   ZSignal<> Clicked;   std::shared_ptr<Menu> submenu;
Type type = Normal;   bool enabled = true;   int id = 0;
bool checkable = false, checked = false, radio = false, isDefault = false, danger = false;
std::wstring shortcut;   std::optional<Color> bgColor, textColor;   std::optional<FontSpec> font;
std::shared_ptr<UIElement> icon;
std::vector<std::shared_ptr<MenuItem>> children;   MenuRowOptions rowOptions;
void SetGlyphIcon(Icon, float size = 0.0f);   void SetImageIcon(std::shared_ptr<Image>, float w = 0, float h = 0);
```

---

# Menu

###block_green_start
**推荐**

- 用 AddItem/AddCheckItem/AddSubmenu 声明一个短生命周期菜单，再交给按钮、上下文菜单或 `ShowAt`。
- `StatusBar` 的默认 `SurfaceAlt` 背景会乘以当前大表面的 `SurfaceOpacity`（Fluent 默认 0.40），因此始终能透出 Acrylic / Mica；自定义 Provider 不应把状态栏默认设成全透明 `None`，需要更弱或更强时覆盖 `Surface.Opacity`。
###block_green_end

###block_orange_start
**警告**

- 菜单是临时顶层；回调里不要再同步遍历已经关闭的菜单对象，持有 shared_ptr 或依赖框架保活。
###block_orange_end

```cpp
void AddItem(const std::wstring& text, std::function<void()> cb = nullptr, int id = 0);
void AddCheckItem(const std::wstring& text, bool checked);
void AddCheckItemCb(const std::wstring& text, bool checked, std::function<void(bool)> onToggle);
void AddCheckItemRadio(const std::wstring& text, bool checked, std::function<void(bool)> onToggle);
void AddSeparator();   void AddSubmenu(const std::wstring& text, std::shared_ptr<Menu> submenu, int id=0);
static std::shared_ptr<MenuItem> MakeItem(const std::wstring& text, std::function<void()> cb = nullptr, int id = 0);
static std::shared_ptr<MenuItem> MakeSeparator();
void AddRow(std::vector<std::shared_ptr<MenuItem>> children, MenuRowOptions options = {});
std::vector<std::shared_ptr<MenuItem>> items;
std::function<void(Menu&)> onOpening;   ZSignal<int> ItemSelected;
std::function<void()> onClosed;   // 弹出层关闭后回调
void ShowAt(int screenX, int screenY);   void ShowAtCursor();   // 独立弹出（托盘/右键）
```
- `AddRow` 创建一个横向行（`Type::Row`）；子项使用独立图标/文字/禁用/danger/快捷键/子菜单。行内每项拥有独立 hover 区域，Row 本身不是可点击命令。
- `MenuRowLayout::IconTop` 使用图标在上、文字在下；`ContentFit` 按内容测宽后分配，`Equal` 均分；Row 内可用 `Menu::MakeSeparator()` 插入竖向分割线。
- `MenuItem::icon` 是独立 `UIElement`；`SetGlyphIcon` / `SetImageIcon` 会创建自己的 `Label`，不要跨菜单项复用同一可视元素。
- 菜单回调仍然推迟到 UI 帧执行；Row 子项回调只触发一次。
- `AddCheckItemCb` / `AddCheckItemRadio` 用弱引用观察菜单项；菜单项在回调执行前被删除时，旧回调会自动失效，不会访问已销毁对象。

###block_red_start
**易错**

- 菜单项回调会 `PostToUIThread` **推迟到当前消息之后**执行（因为回调常开模态框，若在当前 WndProc 栈上关菜单会触发 UAF）。
###block_red_end

---

# MenuWindowBase / MenuWindow

###block_green_start
**推荐**

- 用 AddItem/AddCheckItem/AddSubmenu 声明一个短生命周期菜单，再交给按钮、上下文菜单或 `ShowAt`。
###block_green_end

###block_orange_start
**警告**

- 菜单是临时顶层；回调里不要再同步遍历已经关闭的菜单对象，持有 shared_ptr 或依赖框架保活。
###block_orange_end

```cpp
class MenuWindowBase : public Window {
    bool CreatePopup(int widthDip, int heightDip, int screenX, int screenY);
    void ShowAtPoint(int x, int y);  void Hide();  void CloseAll();
    void SetStandalone(bool);  bool IsPointInPopupTree(POINT ptScreen);
    virtual bool OnMenuKeyDown(int vk);
};
class MenuWindow : public MenuWindowBase {
    MenuWindow(std::shared_ptr<Menu> menu, HWND ownerHwnd, int x, int y);
};
```
- 弹出窗口用 `WS_EX_NOACTIVATE|TOOLWINDOW|TOPMOST`、无 DWM 边框，`WM_MOUSEACTIVATE` 返回 `MA_NOACTIVATE` 不抢焦点。
- 菜单未限宽时按全部项目文字、粗体默认项与快捷键列完整测量宽度，不把可读标签压缩为省略号。

###block_red_start
**易错**

- `CloseAll()` 只销毁 HWND；对象的 `shared_ptr`/`unique_ptr` 在消息处理器**之外**析构。
###block_red_end

---

# MenuBar / StatusBar（v1.19.2）

###block_green_start
**推荐**

- 用 AddItem/AddCheckItem/AddSubmenu 声明一个短生命周期菜单，再交给按钮、上下文菜单或 `ShowAt`。
###block_green_end

###block_orange_start
**警告**

- 菜单是临时顶层；回调里不要再同步遍历已经关闭的菜单对象，持有 shared_ptr 或依赖框架保活。
###block_orange_end

```cpp
class MenuBar : public UIElement {
    int AddMenu(const std::wstring& title, std::shared_ptr<Menu> menu = nullptr);   // menu 省略自动建
    std::shared_ptr<Menu> GetMenu(int i) const;   int MenuCount() const;   void CloseMenu();
    void SetFont(const FontSpec&);   void SetTextColor(Color);   void SetHoverColor(Color);   void SetOpenColor(Color);
};
class StatusBar : public UIElement {
    int AddPanel(const std::wstring& text, bool rightAlign = false);
    int AddPanel(Icon, const std::wstring& text, bool rightAlign = false);
    void SetPanelText(int i, const std::wstring&);   void SetPanelIcon(int i, Icon);   int PanelCount() const;
    void SetFont(const FontSpec&);   void SetColors(Color bg, Color border, Color text);
};
```
- `MenuBar` 点击条目弹出该 `Menu`（复用菜单弹层）；**悬停只高亮、不自动展开**；菜单打开期间条目保持“按下”，关闭后复原。
- 用 `Window::SetMenuBar` / `SetStatusBar` 挂到窗口（见「自定义标题栏」）。
- **`版本`**：`v2.5.0` 让 Fluent `SurfaceAlt × Opacity × SurfaceOpacity` 真正进入 `StatusBar::Draw()` 绘制乘数，并由离屏 WIC 像素回归验证既非不透明白底也非全透明。

###block_orange_start

---

# MessageBox / FastButton

###block_green_start
**推荐**

- 总是传所属窗口/owner，让弹窗居中、任务栏分组和焦点恢复遵循模态规则。
###block_green_end

###block_orange_start
**警告**

- 进入模态循环前会释放调用窗口的鼠标捕获，保证首次点击不会穿透或丢失。
###block_orange_end

```cpp
enum class FastButton : unsigned { None=0, OK=1<<0, Cancel=1<<1, Apply=1<<2, Close=1<<3, Yes=1<<4, No=1<<5, Help=1<<6 };
bool HasFlag(FastButton set, FastButton flag);
class MessageBox : public Window {
    enum class Icon { None, Info, Warning, Error, Question };
    enum class Lang { English, Chinese };
    MessageBox(Window* parent, const std::wstring& title, const std::wstring& content,
               Icon icon = Icon::None, FastButton buttons = FastButton::OK, bool blocking = true);
    FastButton GetResult() const;   ZSignal<FastButton> ButtonClicked;   void EndDialog(FastButton);
    void SetUserContent(std::shared_ptr<UIElement>);
};
```
- 按钮顺序 Yes/No/OK/Apply/Cancel/Close/Help；**Enter = 最左按钮**，**ESC = Cancel/Close**（否则最左）。

###block_red_start
**易错**

- `ZufyUIWindowTool.h` 里 `#undef` 了 Win32 `MessageBox` 宏——调用 Win32 请用 `MessageBoxW/A`。
- `blocking=true` 会在**构造函数内部**跑模态循环；`SetUserContent` 后没有预设按钮，必须自己 `EndDialog`。
###block_red_end

---

# 数据视图

```cpp
struct ViewLabelData { std::wstring text; std::vector<LabelRun> runs; Icon icon = Icon::None; float iconSize = 0; Color iconColor, textColor; };
struct AsyncLabelBatch { int first = 0; std::vector<ViewLabelData> rows; };
struct AsyncCellBatch { int first = 0; int cols = 0; std::vector<std::vector<ViewLabelData>> rows; };
using AsyncLabelFetcher = std::function<AsyncLabelBatch(int, int, AsyncCancelToken, AsyncProgress)>;
using AsyncCellFetcher = std::function<AsyncCellBatch(int, int, AsyncCancelToken, AsyncProgress)>;
```


###block_red_start
**易错重灾区**

- 自 **v1.15.0** 起三个视图都是**视口虚拟化 + Label 池化**。
- 存在**两套坐标**：**源行号**（稳定，旧 API/信号用它）与**可见序**（隐藏/筛选/排序之后）。**混用是头号 bug 来源。**
- 虚拟模式下每行没有持久 `Label`；`SetTextFast` 是池 rebind 路径。
###block_red_end

---

# ListView

###block_green_start
**推荐**

- 大数据优先 `SetItemProvider`；需要按钮式导航行时用主题圆角模式，元数据绑定项目而不是易变下标。
###block_green_end

###block_orange_start
**警告**

- 渲染线程开启时，排序/增删/换项等数据修改用 RenderGuard 串行化。
###block_orange_end

```cpp
enum class SelectionMode { Single, Extended, Multi, None };
ZSignal<int> SelectionChanged, ItemClicked, ItemDoubleClicked, ItemRightClicked;
ZSignal<std::vector<int>> SelectionChangedMulti;   ZSignal<int,bool> ItemCheckStateChanged;
float ContentToLocalX/Y(float) const;   float LocalToContentX/Y(float) const;   // v1.10.0
void AddItem(const std::wstring&);   void AddItemWidget(std::shared_ptr<Label> rich);   void SetItem(int, const std::wstring&);
std::wstring GetItemText(int) const;   int GetItemCount() const;
void SortItems(std::function<bool(const std::wstring&,const std::wstring&)>);   void ScrollToItem(int);
void BeginUpdate();   void EndUpdate();
// 虚拟化（v1.15.0）
void SetItemCount(int n);
void SetItemProvider(int n, std::function<std::wstring(int)>);
using AsyncRowFetcher = std::function<AsyncRowBatch(int first, int count, AsyncCancelToken, AsyncProgress)>;
void SetAsyncItemProvider(int n, AsyncRowFetcher);  void NotifyReset(int n = -1);  void NotifyChanged(int first, int count);
using ItemLabelProvider = std::function<void(int, Label&)>;   void SetItemLabelProvider(int n, ItemLabelProvider);
void SetAsyncLabelProvider(int n, AsyncLabelFetcher);
void SetRichTextClip(Label::RichTextClip);
void SetItemHidden(int src, bool=true);   bool IsItemHidden(int src) const;   void ClearHidden();
void SetFilter(std::function<bool(int)>);  void ClearFilter();
void SetViewComparator(std::function<bool(int,int)>);  void SortView(bool ascending=true);  void ClearViewSort();
int  VisibleCount() const;   int SourceOfVisible(int vi) const;   int VisibleOfSource(int src) const;
std::wstring TextAtVisible(int vi) const;   void SetSelectedVisible(int vi);   int GetSelectedVisible() const;
// 勾选 / 每项元数据
void SetCheckable(bool);  void SetItemChecked(int src,bool);  std::vector<int> GetCheckedIndices() const;
void SetItemDisabled(int src,bool=true);  void SetItemTextColor(int src,Color);  void SetItemToolTip(int src,const std::wstring&);
void SelectAll();  void ClearSelection();  void ClearMultiSelection();
std::vector<int> GetSelectedIndices() const;  std::vector<bool> GetSelectionStates() const;  bool IsIndexSelected(int) const;
```

###block_red_start
**易错**

- `SortItems()` 会重排 `items_` 并**清空多选/勾选**；`SortView` 只改**可见序**。
- 池化下改行文本走 `SetTextFast`，且容器宽度变化必须重测（`v1.18.0` 修：新增 `poolW_`，宽度变也重测，修省略号错位）。
- `SetFilter` / `SetViewComparator` 把 `std::function` **存在控件里**；按引用捕获外部变量会有悬空风险。虚拟模式下比较器每次都会调 `GetItemText`，大表请先快照文本，避免重复哈希查找。
- `SetItemHeight`、`SetRowHeight`、`SetItemHeightAt`、`SetRowHeightAt`、`SetNodeRowHeight` 都会把高度夹到 ≥1；需要按内容自动计算时使用各自 `Auto*` API，不要用 0 代替自动模式。
- `ListView` 的按钮模式把普通/悬停/选中背景都画成内缩圆角矩形；Y 轴指示器按行中心缓动。
###block_red_end

- **`版本`**：`BeginUpdate` `v1.9.6`；坐标转换 `v1.10.0`；虚拟化/隐藏/筛选/可见序 `v1.15.0`。

---

# ListView 任意内容（v2.3.0）

ListView 每一行除了普通文本 `Label`，还可以放任意一个尚未挂载父级的 `UIElement`；按钮模式、圆角选中/悬停背景、指示器和勾选框仍由 ListView 绘制，自定义内容放在按钮内部真实内容区。

```cpp
using ItemContentProvider = std::function<std::shared_ptr<UIElement>(int)>;
bool AddItemContent(std::shared_ptr<UIElement> content, const std::wstring& text = {});
bool SetItemContent(int row, std::shared_ptr<UIElement> content);
bool ClearItemContent(int row);
bool SetItemContentProvider(int count, ItemContentProvider provider);
void SetItemContentPadding(const Thickness& padding);
const Thickness& GetItemContentPadding() const;
std::shared_ptr<UIElement> GetItemContent(int row) const;
int GetHoveredIndex() const;
```

###block_green_start
**推荐**

- 固定行内容用 `AddItemContent` / `SetItemContent`；大列表用 `SetItemContentProvider`，仅在行第一次进入可见视口时创建内容。
- 行中按钮、输入框、勾选框等需要交互的控件实现 `IsFocusable()`（或重写 `IsPointerInteractive()`）；点击交互控件由控件消费，点击行内内容空白区域仍选择该行。
- 内容的数据刷新由调用方完成：provider 内容变化后调用 `NotifyChanged(first, count)`，整批重建调用 `NotifyReset()`。
###block_green_end

###block_orange_start
**警告**

- 同一 `UIElement` 不能同时绑定到多行；先 `ClearItemContent` 或替换原行再复用。
- `MoveItem` / 交换 / 排序会同步移动每行内容和普通文本；`RemoveItem` / `Clear` 会解除自定义内容的父级，不会替调用方销毁外部持有的 `shared_ptr`。
- 虚拟 provider 返回的内容由 ListView 缓存并持有；`NotifyChanged` 会使对应范围的缓存失效并解除父级，下一次可见时才重新调用 provider。
###block_orange_end

- **`版本`**：`v2.3.0` 新增任意内容、懒加载 provider、按钮模式统一内容区与交互路由。

---

# ListView 自动行高与异步失败（v2.3.7）

ListView 支持固定行高、按源行手动覆盖、按当前宽度自动测量三种模式。自动模式优先服从手动行高覆盖；新行滚入视口时补测，并用首个可见行做滚动锚点补偿。自动列宽与行高缓存不会因滚动位置改变采样集合。

```cpp
inline static float DefaultAutoItemHeightMin = 8.0f;
inline static float DefaultAutoItemHeightMax = 4096.0f;
void SetItemHeightAt(int sourceRow, float height);
bool ClearItemHeightAt(int sourceRow);
float GetItemHeightAt(int sourceRow) const;
void SetAutoItemHeight(bool enable);
bool IsAutoItemHeight() const;
void SetAutoItemHeightLimits(float minimum, float maximum);
float GetAutoItemHeightMin() const;
float GetAutoItemHeightMax() const;
void SetAutoItemHeightPadding(float verticalPadding);
float GetAutoItemHeightPadding() const;
void RecalculateItemHeights();
ZSignal<std::exception_ptr> AsyncLoadFailed;
void SetAsyncPlaceholder(std::wstring loading, std::wstring failed);
bool IsAsyncLoading() const;
bool HasAsyncLoadFailed() const;
const std::wstring& GetAsyncLoadError() const;
bool RetryAsyncLoad();
```

###block_green_start
**推荐**

- 富内容行或需要随可用宽度换行的行启用 `SetAutoItemHeight(true)`，再用 `SetAutoItemHeightLimits` 和 `SetAutoItemHeightPadding` 限定上下界与上下留白。
- 异步 provider 抛异常时，用 `SetAsyncPlaceholder` 给出明确的加载/失败文案，并订阅 `AsyncLoadFailed` 或读取 `GetAsyncLoadError()`；由用户点击后退避调用 `RetryAsyncLoad()`。
###block_green_end

###block_orange_start
**警告**

- 旧的成功缓存行在失败后仍可继续显示；失败状态不会自动无限重试，`RetryAsyncLoad()` 只在失败态返回 `true` 并重新调度缺失范围。
- 手动 `SetItemHeightAt` / `SetAutoItemHeight(false)` 会改变后续行高策略；富内容内容尺寸变化后应调用 `NotifyChanged` 或 `RecalculateItemHeights`，不要依赖滚动触发隐式全量重测。
- 异步 label/row batch 的 `first` 与行数必须严格等于请求范围；响应契约不匹配会进入失败态并发出 `AsyncLoadFailed`，错误响应不会写入缓存，也不会自动重试。
###block_orange_end

- **`版本`**：`v2.3.7` 新增按源行高度覆盖、自动行高与限制、异步加载/失败占位和重试查询。

---

# TableView

###block_green_start
**推荐**

- 列、行、单元格数据由 source 或 provider 提供；列宽和可见性变化显式失效缓存。
###block_green_end

###block_orange_start
**警告**

- 富单元格与纯文本单元格是两条路径；排序/删列后必须重映射按行列的元数据。
###block_orange_end

```cpp
enum class SelectionMode { Cell, Row, Column, None };
static long long CellKey(int r,int c); static int CellKeyRow(long long); static int CellKeyCol(long long);
ZSignal<int,int> CellClicked, CellDoubleClicked, CurrentCellChanged, CellRightClicked;
ZSignal<int> HeaderClicked;  ZSignal<std::vector<std::pair<int,int>>> SelectionChangedCells;
void SetRowCount(int);  void SetColumnCount(int);  void BeginUpdate();  void EndUpdate();  void AppendRow/Column(); InsertRow/Column(int); RemoveRow/Column(int);
void SetItem(int row,int col,const std::wstring&);  std::wstring GetItemText(int r,int c) const;
using CellLabelProvider = std::function<void(int,int, Label&)>;   void SetCellLabelProvider(int rows,int cols,CellLabelProvider);
void SetAsyncCellLabelProvider(int rows, int cols, AsyncCellFetcher);
void SetRichTextClip(Label::RichTextClip);
void SetHeaderLabel(int,const std::wstring&);  void SetColumnWidth(int,float);   // 最小 40
void SetColumnAlignment(int, TextHAlign);   void SetRowHeight(float);  void SetRowHeightAt(int,float);
void SetColumnVisible(int,bool);
void SetStretchLastColumn(bool);  bool GetStretchLastColumn() const;   // 默认 true
// 虚拟化（v1.15.0，全部按“源行”）：SetItemHidden/SetFilter/SetViewComparator/SortView/VisibleCount/SourceOfVisible/VisibleOfSource
// 选中 / 勾选 / 元数据
void SetSelectionMode(SelectionMode);  void SetCurrentCell(int,int);  void SelectRow/Column(int);
void SelectRowNoScroll(int);  void SetCurrentCellNoScroll(int,int);
struct CellHit { int row = -1, col = -1; explicit operator bool() const; };
CellHit HitTestCellAt(float x,float y);  float GetScrollOffsetY() const; void SetScrollOffsetY(float);
void SelectAll();  void ClearSelection();  std::vector<std::pair<int,int>> GetSelectedCells() const;  std::vector<int> GetSelectedRows() const;
void SetCheckable(bool);  void SetRowChecked(int,bool);  void SetRowDisabled(int,bool);
void SetCellTextColor(int,int,Color);   void SetCellToolTip(int,int,const std::wstring&);
void SetColumnComparator(int, std::function<bool(const std::wstring&,const std::wstring&)>);  void SortByColumn(int,bool=true);
```

`HitTestCellAt` 与鼠标路由使用同一套表头、滚动条和行高几何。`SelectRowNoScroll` / `SetCurrentCellNoScroll` 用于程序化恢复选择但不移动视口；`GetScrollOffsetY` / `SetScrollOffsetY` 读写当前滚动位置。

`SetStretchLastColumn(true)`（默认）在可见列总宽小于视口时把剩余宽度补给最后一个可见列；`SetStretchLastColumn(false)` 恢复固定列宽。补宽只影响显示宽度与命中几何：`GetColumnWidth` 仍返回配置/自动测量宽度，滚动范围按未拉伸总宽计算，隐藏最后一列时自动改由前一个可见列补宽。`DataGrid` 继承同一策略。

###block_red_start
**易错**

- 默认 `Cell` 选择；行/单元格元数据随插入/删除/排序**重映射**；隐藏列不参与命中。
- `SetRowHeight` 与 `SetRowHeightAt` 都夹到 ≥1；自动行高需显式 `SetAutoRowHeight(true)`，不要靠传 0。
- 自动列宽默认只采样当前视图顺序的前 128 行；滚动不会改变采样集合。需要完整扫描时设 `SetAutoColumnWidthSampleRows(0)`。
###block_red_end

---

# TableView 任意内容、自动尺寸与异步失败（v2.3.7）

任意 `UIElement` 可作为单元格内容；自动列宽、自动行高、异步加载失败状态与重试均提供显式 API，provider 内容按需绑定到可见区域并在失效时释放父级。

```cpp
using CellContentProvider = std::function<std::shared_ptr<UIElement>(int row, int col)>;
bool SetCellContent(int row, int col, std::shared_ptr<UIElement> content);
bool ClearCellContent(int row, int col);
std::shared_ptr<UIElement> GetCellContent(int row, int col) const;
bool SetCellContentProvider(int rows, int cols, CellContentProvider provider);
void SetCellContentPadding(const Thickness& padding);
const Thickness& GetCellContentPadding() const;
size_t GetCachedCellContentCount() const;
void SetAutoColumnWidth(bool enable);
bool IsAutoColumnWidth() const;
void SetAutoColumnWidthLimits(float minimum, float maximum);
float GetAutoColumnWidthMin() const;
float GetAutoColumnWidthMax() const;
void SetAutoColumnWidthPadding(const Thickness& padding);
Thickness GetAutoColumnWidthPadding() const;
void SetAutoColumnWidthSampleRows(int maximumRows);
int GetAutoColumnWidthSampleRows() const;
void RecalculateColumnWidths();
void SetAutoRowHeight(bool enable);
bool IsAutoRowHeight() const;
void SetAutoRowHeightLimits(float minimum, float maximum);
float GetAutoRowHeightMin() const;
float GetAutoRowHeightMax() const;
void SetAutoRowHeightPadding(float verticalPadding);
float GetAutoRowHeightPadding() const;
void RecalculateRowHeights();
ZSignal<std::exception_ptr> AsyncLoadFailed;
void SetAsyncPlaceholder(std::wstring loading, std::wstring failed);
bool IsAsyncLoading() const;
bool HasAsyncLoadFailed() const;
bool AsyncCellsFailed() const;
const std::wstring& GetAsyncLoadError() const;
bool RetryAsyncLoad();
bool RetryCells();
```

###block_green_start
**推荐**

- 单元格里放按钮、开关、输入框等交互控件时，控件的点击由自身消费；空白区域仍按表格行/单元格规则命中。大表优先 `SetCellContentProvider`，不要一次性创建所有单元格。
- 自动列宽使用固定采样集合，默认 128 行；如果数据列可能超过采样范围，启动时调用 `SetAutoColumnWidthSampleRows(n)` 或设 `0` 全量扫描，之后滚动不会改变列宽。
- 异步单元格加载失败后显示失败占位并保持最后一次成功缓存，调用者订阅 `AsyncLoadFailed`，读取 `GetAsyncLoadError()`，再显式 `RetryAsyncLoad()` / `RetryCells()`。
###block_green_end

###block_orange_start
**警告**

- 同一个 `UIElement` 不能绑定多个单元格；替换内容会解除旧内容父级但不会销毁调用方仍持有的 `shared_ptr`。
- `SetColumnWidth` 为单列设置手动覆盖；`ClearColumnWidth` 才把该列交还给自动列宽。手动行高覆盖优先于自动行高。
- TableView 没有 `NotifyChanged` / `NotifyReset`；provider 数据变化后调用 `RefreshCells()`，需要刷新自动尺寸时显式 `RecalculateColumnWidths()` / `RecalculateRowHeights()`。View 内滚动或重复选中不会重新调用 provider。
- 异步单元格 batch 的 `first`、总列数 `cols`、行数与每行宽度必须严格匹配请求；不匹配会进入失败态并发出 `AsyncLoadFailed`，不会写到别的行/列，也不会自动无限重试。
###block_orange_end

- **`版本`**：`v2.3.7` 新增任意单元格内容、自动列宽/行高、固定采样集合、异步失败状态与重试。

---

# TreeNode（普通结构体）

```cpp
enum class CheckState { Unchecked, PartiallyChecked, Checked };
std::vector<std::shared_ptr<Label>> columns;   // 每列一个真实 Label；col0 = 节点文本
std::weak_ptr<TreeNode> parent;                // 弱引用！用 .lock()
std::vector<std::shared_ptr<TreeNode>> children;
bool expanded;  int depth;  void* userData;
bool hasChildren;  bool hasChildrenHinted;
std::wstring icon;  bool checkable;  CheckState checkState;  bool selected;  bool enabled;
std::wstring tooltip;   Color bgColor = Color(0,0,0,0);   // 行背景，v1.17.0
```

###block_red_start
**易错**

- `parent` 是 `weak_ptr`；行背景用 **`node->bgColor`** 直接字段（**没有** `SetNodeBackgroundColor`）。
###block_red_end

- **`版本`**：`bgColor` `v1.17.0`。

---

# TreeView

###block_green_start
**推荐**

- 普通模式保留层级指针和表头；NavigationView 使用单列按钮模式，悬停/选中由行背景统一绘制。
###block_green_end

###block_orange_start
**警告**

- 指示器纵向比例全库一致；同层切换沿 Y 缓动，跨层切换先定 Y 再沿 X 进缓出。
###block_orange_end

```cpp
enum class SelectionMode { Single, Extended, Multi };   enum class CheckMode { Linked, Independent };
ZSignal<std::shared_ptr<TreeNode>> SelectionChanged, NodeClicked, ItemDoubleClicked, ItemRightClicked;
ZSignal<std::shared_ptr<TreeNode>,bool> ExpandChanged;   ZSignal<int> HeaderClicked;
ZSignal<std::shared_ptr<TreeNode>, TreeNode::CheckState> ItemCheckStateChanged;
void SetColumnCount(int);  void SetHeaderLabels(const std::vector<std::wstring>&);  void SetColumnWidth(int,float);
using NodeLabelProvider = std::function<void(const std::shared_ptr<TreeNode>&, int, Label&)>;
void SetNodeLabelProvider(NodeLabelProvider);   void RefreshNodeLabels();
void SetAsyncNodeLabelProvider(AsyncCellFetcher);
void SetRichTextClip(Label::RichTextClip);
void SetStretchLastColumn(bool);  bool GetStretchLastColumn() const;   // v1.27.2
void SetButtonMode(bool);  bool IsButtonMode() const;
void SetButtonSpacing(float);  float GetButtonSpacing() const;
void SetButtonCornerRadius(float);  float GetButtonCornerRadius() const;
std::shared_ptr<TreeNode> AddRoot(const std::wstring&);   std::shared_ptr<TreeNode> AddChild(parent, const std::wstring&);
void RemoveNode(node);  void RemoveChildren(node);  void MoveNode(node, newParent, int index);  void Clear();
void BeginUpdate();  void EndUpdate();                       // v1.15.0：延后 BuildVisibleList（避免 O(N^2)）
void SetLazyLoader(std::function<void(std::shared_ptr<TreeNode>)>);   // called before expanding a node
void SetNodeText(node,int col,const std::wstring&);   void SetNodeTooltip(node, ...);   void SetNodeIcon(node, ...);   void SetNodeHasChildren(node, bool);
void ExpandNode(node,bool);  void ExpandAll();  void CollapseAll();  void ExpandToDepth(int);
void SetExpandAnimationDuration(float seconds);  float GetExpandAnimationDuration() const;
float GetNodeExpandProgress(node) const;  bool HasActiveExpandAnimation() const;
void SetDefaultExpandDepth(int);                             // 只影响之后插入的节点
void SetFilter(std::function<bool(const std::shared_ptr<TreeNode>&)>);   void Search(const std::wstring&);
void SetSelectionMode(SelectionMode);  void SetSelectedNode(node);  std::vector<std::shared_ptr<TreeNode>> GetSelectedNodes() const;
void SetCheckable(bool enable);  void SetCheckableShallow(bool enable);  void SetCheckMode(CheckMode);
void SetNodeCheckable(node, bool);   void SetNodeCheckableRecursive(node, bool);
void SetNodeEnabled(node, bool);     void SetNodeEnabledRecursive(node, bool);
void SetNodeCheckState(node, TreeNode::CheckState);
void SetNodeCheckStateFull(node, TreeNode::CheckState, bool updateChildren, bool updateParent);
float GetScrollOffsetY() const;   void SetScrollOffsetY(float);   void ScrollToNode(node);   // v1.17.0
```

###block_red_start
**易错**

- `Search` 保留命中节点**及其祖先链**；`SetDefaultExpandDepth` 只影响**未来**插入；`CheckMode::Linked` 自动算 `PartiallyChecked`。
- `GetVisibleNodeAt` 按**最新重建**的可见列表索引，不是节点树顺序。
- `MoveNode` 不能把节点移到自己的后代（返回 `false`，树不变）；忽略返回值会误以为移动成功。
- 节点展开/收起默认使用 0.18 秒、可反向中断的连续动画：子树按实际高度逐步展开，子行通过祖先裁剪区逐行揭示，箭头旋转与进度同步；设为 0 可立即切换。
- `SetButtonMode(true)` 面向导航场景：强制单列，隐藏表头和网格线，根表面默认透明且无外围边框，并默认关闭框选；每个节点的普通、悬停、选中背景都是显式内缩圆角按钮，按钮间距与圆角由 `SetButtonSpacing` / `SetButtonCornerRadius` 控制。
- 按钮模式下圆角背景覆盖完整行，展开箭头、文字与圆角指示器都位于按钮命中区内；指示器左缘与按钮可见左边界对齐。`NavigationView` 默认折叠子页，并把 `ExpandChanged` 写回页面状态，重建可见列表时不会重新展开所有页面。
- 原版 TreeView 的指示器独立于行绘制并区分两套转场：新旧节点层级相同（或按钮模式）时 X 固定、仅 Y 按 ListView 的方式缓动；跨层级时 Y 立即到目标行，X 先短暂保持，再匀速移动，末段平滑减速到目标缩进。纵向高度比例继续与 ListView 等控件统一使用 `IndicatorHeightRatio`。
###block_red_end

- **`版本`**：`BeginUpdate`/`SetNodeText`/tooltip + 并发 `v1.15.0`；首列省略号修 `v1.16.0`；`Get/SetScrollOffsetY` + `ScrollToNode` + 节点 `bgColor` `v1.17.0`；`SetStretchLastColumn` 末列补宽 `v1.27.2`。
- **v1.27.2 列宽补充**：`SetStretchLastColumn(true)`（默认）在内容总宽小于视口时把剩余宽度补给最后一列，避免单列树中文标签被 40px 最小列宽截成 `...`；`SetStretchLastColumn(false)` 恢复固定列宽行为。

---

# TreeView 任意内容、自动尺寸与异步失败（v2.3.7）

TreeView 可以把任意 `UIElement` 放入节点列，自动测量列宽与节点行高，并对节点标签和按需子节点加载分别提供失败状态、错误文本与重试入口。

```cpp
using NodeContentProvider = std::function<std::shared_ptr<UIElement>(const std::shared_ptr<TreeNode>& node, int column)>;
bool SetNodeContent(const std::shared_ptr<TreeNode>& node, int column, std::shared_ptr<UIElement> content);
bool ClearNodeContent(const std::shared_ptr<TreeNode>& node, int column);
std::shared_ptr<UIElement> GetNodeContent(const std::shared_ptr<TreeNode>& node, int column) const;
void SetNodeContentProvider(NodeContentProvider provider);
void SetNodeContentPadding(const Thickness& padding);
const Thickness& GetNodeContentPadding() const;
size_t GetCachedNodeContentCount() const;
void SetAutoColumnWidth(bool enable);
bool IsAutoColumnWidth() const;
void SetAutoColumnWidthLimits(float minimum, float maximum);
float GetAutoColumnWidthMin() const;
float GetAutoColumnWidthMax() const;
void SetAutoColumnWidthPadding(const Thickness& padding);
Thickness GetAutoColumnWidthPadding() const;
void SetAutoColumnWidthSampleRows(int maximumRows);
int GetAutoColumnWidthSampleRows() const;
void RecalculateColumnWidths();
void SetAutoRowHeight(bool enable);
bool IsAutoRowHeight() const;
void SetAutoRowHeightLimits(float minimum, float maximum);
float GetAutoRowHeightMin() const;
float GetAutoRowHeightMax() const;
void SetAutoRowHeightPadding(float verticalPadding);
float GetAutoRowHeightPadding() const;
void RecalculateRowHeights();
void SetAsyncLazyLoader(AsyncTreeChildrenFetcher fetcher);
bool IsNodeLoading(const std::shared_ptr<TreeNode>& node) const;
bool IsNodeLoadFailed(const std::shared_ptr<TreeNode>& node) const;
bool RetryAsyncNodeLoad(const std::shared_ptr<TreeNode>& node);
ZSignal<std::exception_ptr> AsyncLoadFailed;
void SetAsyncPlaceholder(std::wstring loading, std::wstring failed);
bool IsAsyncLoading() const;
bool HasAsyncLoadFailed() const;
const std::wstring& GetAsyncLoadError() const;
bool RetryAsyncLoad();
```

###block_green_start
**推荐**

- 树节点承载开关、按钮或复合布局时，为 provider 返回的节点内容保持稳定节点身份；虚拟化区域离开视口后 provider 缓存会被裁剪，滚回时按需重建。
- 自动行高适用于中英文换行和自定义内容；自动列宽默认只采样当前视图顺序前 128 行，设 `SetAutoColumnWidthSampleRows(0)` 可改为全量扫描，滚动不会触发隐式重采样。
- 按需子节点加载用 `IsNodeLoading` / `IsNodeLoadFailed` 显示当前节点状态并调用 `RetryAsyncNodeLoad(node)`；节点标签异步加载则用 `AsyncLoadFailed` / `HasAsyncLoadFailed` / `RetryAsyncLoad`。
###block_green_end

###block_orange_start
**警告**

- `SetNodeContent` 的同一元素只能属于一个节点列；替换、清除、折叠虚拟缓存和重置会解除旧父级，但不会替调用方销毁其仍持有的 `shared_ptr`。
- 手动 `SetColumnWidth` / `SetNodeRowHeight` 会覆盖对应列或节点的自动测量；`ClearColumnWidth` / `ClearNodeRowHeight` 恢复自动策略。已绑定的可见内容尺寸变化会在下一次布局中基于已缓存控件重新测量；其他数据/内容变化后仍需显式重算，不要依赖滚动。
- `RetryAsyncLoad()` 只重试节点标签批量加载；单个子节点失败必须调用 `RetryAsyncNodeLoad(node)`。失败不会自动无限重试。
- 节点标签 batch 的 `first`、`cols`、行数与每行宽度必须严格匹配请求，否则进入失败态并发出 `AsyncLoadFailed`，不会把错误数据绑定到其他节点。
###block_orange_end

- **`版本`**：`v2.3.7` 新增 TreeView 任意节点内容、自动列宽/行高、固定采样集合、节点异步加载失败态与重试。

---

# 数据控件 Flyout 编辑（v2.3.0）

ListView、TableView、DataGrid、TreeView 的用户编辑统一使用 **独立 Flyout**，不在单元格内塞编辑控件。双击、F2 或配置后的 Enter 打开 Flyout；目标行/单元格/节点只作为锚点。库不修改数据模型，提交回调负责写回。

```cpp
enum class DataEditKind { Text, Number, Choice, Boolean, Custom };
enum class DataEditTriggers : unsigned { None, DoubleClick, F2, Enter, Default };
enum class DataEditLanguage { English, Chinese };
class DataEditController {
public:
    using Lang = DataEditLanguage;
    static void SetLanguage(Lang language);  static Lang GetLanguage();
    // editing / commit / cancel API omitted
};
struct DataEditRequest { /* row, column, TreeNode, text, columnTitle, bounds, view */ };
struct DataEditActions { std::function<void()> commit, cancel; std::function<void(const std::wstring&)> setError; };
struct DataEditorSession {
    std::shared_ptr<UIElement> content;
    std::shared_ptr<UIElement> focusTarget;
    std::function<std::wstring()> readValue;
    std::function<void(const std::wstring&)> setError;
    std::function<void()> activate;
    bool allowEmptyRead = false;
};
using DataEditorFactory = std::function<DataEditorSession(const DataEditRequest&, const DataEditActions&)>;
using DataEditValidator = std::function<DataEditResult(const DataEditRequest&, const std::wstring&)>;
using DataEditCommitter = std::function<DataEditResult(const DataEditRequest&, const std::wstring&)>;
using DataEditFlyoutFactory = std::function<void(Flyout&)>;
// Shared by ListView / TableView / DataGrid / TreeView:
void SetEditor(DataEditKind kind, std::vector<std::wstring> choices = {});
void SetEditorFactory(DataEditorFactory factory);
void SetEditValidator(DataEditValidator validator);
void SetEditCommitter(DataEditCommitter committer);
void SetEditorFlyout(DataEditFlyoutFactory factory);
void SetEditTriggers(DataEditTriggers triggers);
bool BeginEdit(int row, int column = 0);  bool CommitEdit();  void CancelEdit();
bool IsEditing() const;  std::optional<DataEditRequest> CurrentEdit() const;
const std::wstring& GetEditError() const;
```

###block_green_start
**推荐**

- 内置 `Text / Number / Choice / Boolean` 提供统一 Flyout 面板、错误标签、Cancel / Apply 按钮，文案默认英文；应用可调用 `DataEditController::SetLanguage(DataEditController::Lang::Chinese)` 切换为“编辑值 / 编辑条目 / 启用 / 取消 / 应用”等中文文案。同一语言状态也覆盖 TreeView 默认首列、DataGrid 校验/提交错误和异步加载兜底错误。只需要改内容时优先使用 `SetEditorFactory`。
- 工厂返回的 `content` 是完全由用户控制的 `UIElement`（可包含任意按钮、布局、输入控件、预览）。用提供的 `actions.commit()` / `actions.cancel()` / `actions.setError()` 驱动会话；自己提供 `readValue` 或用 `allowEmptyRead` + 自定义提交逻辑。
- 需要改 Flyout 本身（Placement、Alignment、最大尺寸、箭头、阴影、拖动、Pin、背景等）时使用 `SetEditorFlyout`，它在每次打开前收到原始 `Flyout&`。
###block_green_end

###block_orange_start
**警告**

- `DataEditorFactory` 返回的 `content` 必须是新建且未挂载父级/窗口的元素；库把它作为 Flyout 内容拥有并在关闭时释放。
- `DataEditValidator` / `DataEditCommitter` 返回 `DataEditResult::Reject(message)` 时 Flyout 保持打开并显示错误；只有接受后才关闭并发出 `EditCommitted`。
- Esc、点击外部或调用 `CancelEdit()` 会取消并发出 `EditCanceled`，不会调用提交回调。普通列表/表格视图滚动会取消编辑；DataGrid 的结构/数据源变化也会取消。
- `DataGrid::SetEditor(sourceColumn, GridEditor::...)`、`EditCell`、`Undo` / `Redo` 保持兼容；`DataGrid` 的编辑历史仍由它自己维护。
###block_orange_end

- **`版本`**：`v2.3.0` 新增 Flyout 编辑、自定义内容工厂和 Flyout 配置回调；`v2.4.2` 增加 `DataEditController::SetLanguage()` 基础文案切换；`v2.5.0` 将语言状态补齐到列表编辑标题、TreeView 默认首列、DataGrid 校验/提交错误与异步加载兜底错误。

---

# 图表

> 头文件 `ZufyUICharts.h`。`ChartBase` 集中处理绘图几何、Nice 刻度、类别轴、网格、图例、调色板、内部滚动条、吸附轴、悬停/命中、Ctrl 缩放、拖动平移、进场动画；`BarChart`/`LineChart` 只实现 `DrawData`。

最小示例：
```cpp
#include "ZufyUICharts.h"
auto chart = std::make_shared<BarChart>();
chart->AddSeries(L"销量");
chart->AddCategory(L"Q1"); chart->AddCategory(L"Q2"); chart->AddCategory(L"Q3");
chart->SetSeriesValues(0, { 12.0, 30.0, 22.0 });
chart->SetWidth(420); chart->SetHeight(260);   // 图表尺寸来自自身，必须显式给或给布局权值
root->AddChild(chart);
```

---

# ChartBase

```cpp
enum class AText { Left, Center, Right };   enum class AVert { Top, Center };
struct Series { std::wstring name; std::vector<double> values; Color color; };
inline static std::vector<Color> DefaultPalette;   // 8 色
ZSignal<int,int> PointClicked;    // (series, category)
ZSignal<int> CategoryClicked;     // (category)

// 数据
void AddCategory(const std::wstring&);
void AddSeries(const std::wstring& name, const std::vector<double>& v = {});
void SetValue(int s, int c, double);
void SetSeriesValues(int s, const std::vector<double>&);      // 重置并重播进场动画
void UpdateSeriesValues(int s, const std::vector<double>&);   // 只重绘，不重播动画（实时刷新用）
void ClearData();
int CategoryCount() const;   int SeriesCount() const;

// 配置
void SetPalette(const std::vector<Color>&);   void SetSeriesColor(int s, Color);
void SetValueAxisRange(double min, double max);   void SetValueAxisAutoRange();
void SetValueTickCount(int n);   void SetValueTickStep(double);
void SetValueFormat(int decimals, const std::wstring& prefix=L"", const std::wstring& suffix=L"");
void SetShowGrid(bool);  void SetShowVGrid(bool);  void SetShowLegend(bool);  void SetShowValues(bool);
void SetShowCategoryLabels(bool);  void SetLabelFont(const FontSpec&);   void SetColors(Color axis, Color grid, Color label);
void SetStickyAxes(bool);   // 吸附轴（默认开）
void SetAnimationEnabled(bool);   void SetAnimationDuration(float);
void SetCategoryWidth(float);   void SetPlotHeight(float);   void SetFitPlotSize(bool);
void SetReferenceLine(double value, const std::wstring& label=L"", Color c=...);   void ClearReferenceLine();
void SetVReferenceLine(int category, const std::wstring& label=L"", Color c=...);  void ClearVReferenceLine();

// 扩展点
virtual void DrawData(ID2D1RenderTarget*) = 0;
virtual void ComputeValueRange(double& lo, double& hi);
virtual void UpdateHover(float,float);   virtual void OnDataClick(float,float);
virtual std::wstring HoveredText() const;
```

###block_red_start
**易错**

- 自定义 `ChartBase` 子类**必须调用 `InitScrollBars()`**（`BarChart`/`LineChart` 构造里已调），否则内部滚动条为空。
- 实时数据用 `UpdateSeriesValues`（不重播动画），别用 `SetSeriesValues`（会重置进场动画，配合 250ms 刷新会一直闪）。
- `SetValueAxisRange(min,max)` 仅当 `max>min` 生效；滚轮 `Ctrl`=缩放(0.4..3)、`Shift`=横向滚动、否则纵向；拖动位移 > 4 DIP 才判为平移。
- 折线**面积填充的基线夹在可见轴范围内**（`ValueY(clamp(0, axisMin, axisMax))`），自动量程下不会填满整块。`LineChart` 进场为左→右揭示。
###block_red_end

- **`版本`**：`SetFillWidth/Height(true)` 在父级给出约束时会铺满；无约束（`avail=FLT_MAX`）且未设尺寸时**回退默认 `420×260`**（v1.19.4 起；不再塌成 0）。图表默认拉伸权值为 0，需要它随布局铺满时用 `SetFillWidth/Height(true)` 或权值。

---

# BarChart

###block_green_start
**推荐**

- 通过系列/数据 API 填值，再设值轴、网格、图例与标签；动画只作用于视觉进度。
###block_green_end

###block_orange_start
**警告**

- 实时更新值不应重播整段进场动画；固定范围时明确设置 min/max 防止坐标跳动。
###block_orange_end

```cpp
enum class Orientation { Vertical, Horizontal };   // v1.18.0补全 Horizontal 实现
enum class StackMode { Grouped, Stacked, PercentStacked, Overlapped };
void SetOrientation(Orientation);  void SetStackMode(StackMode);
void SetBarGap(float 0..0.9);  void SetStackBarRatio(float 0.1..1);  void SetGroupGap(float 0..0.9);
void SetCornerRadius(float);  void SetBarOutline(float w, Color c=...);
void SetBarColor(int s, int c, Color);  void SetSelectedCategory(int c);
```

---

# LineChart

###block_green_start
**推荐**

- 用系列数据、标记、面积填充与坐标轴 API 组合折线图；数据更新和样式更新分开。
###block_green_end

###block_orange_start
**警告**

- 颜色/标记/面积 alpha 都是显式状态，主题切换后不要在绘制内部保留旧颜色。
###block_orange_end

```cpp
enum class Marker { None, Circle, Square };
void SetLineWidth(float);  void SetSmooth(bool);  void SetDashed(bool);
void SetShowMarkers(bool);  void SetMarkerSize(float);  void SetMarker(Marker);
void SetAreaFill(bool on, float alpha=0.25f);
```

---

# PieChart（独立 UIElement）

###block_green_start
**推荐**

- PieChart 默认拉伸权为 0，给它显式尺寸或布局权值，再由 `AddSlice` 加数据。
###block_green_end

###block_orange_start
**警告**

- 绘制半径、命中半径与滚轮缩放共用同一 zoom；改缩放不要只改绘制。
###block_orange_end

```cpp
enum class LabelMode { None, Percent, Value, LabelAndPercent };
ZSignal<int> SliceClicked;
void AddSlice(const std::wstring& label, double value, Color = auto);
void Clear();   int SliceCount() const;
void SetDonut(float ratio);   // 0=饼图，0.5=环形
void SetStartAngle(float deg);   void SetClockwise(bool);   void SetSliceGap(float deg);
void SetLabelMode(LabelMode);   void SetShowLegend(bool);   void SetPalette(...);
void SetZoom(float);   float GetZoom() const;   // v1.18.0：滚轮缩放 0.4..4
bool OnMouseWheel(float,float) override;   // 滚轮缩放；绘制半径与命中检测同用 zoom_
void SetAnimationEnabled(bool);
```

###block_red_start
**易错**

- `PieChart` 默认拉伸权值为 0，需要显式尺寸或布局权值。
- 标签带引导线，**右半边文字左对齐接在引线末端右边、左半边右对齐贴在末端左边**。
###block_red_end

---

# Image / ImageManager / ImageDeviceCache

```cpp
class Image { int Width() const; int Height() const; bool IsNull() const; ... };
static std::shared_ptr<Image> Image::FromHBITMAP(HBITMAP, bool premultipliedAlpha = true);   // 从文件/资源/HICON/流加载
class ImageDeviceCache { /* 按渲染目标缓存的设备位图 */ };
```
- 设备丢失时（`UIZSignals::DeviceReset`）应释放与渲染目标绑定的位图缓存。
- `Image::FromHBITMAP(hbmp, premultipliedAlpha = true)` 默认按 **HBITMAP 的 alpha 通道处理**；Shell 图标或 GDI+ 生成的 alpha 位图可传 `false`；32bpp 无 alpha 的位图按不透明处理。

###block_red_start
**易错**

###block_red_end

---

# TrayIcon

```cpp
bool Add(HICON icon, const std::wstring& tooltip, UINT id=1);
void SetIcon(HICON);  void SetToolTip(const std::wstring&);  void SetMenu(std::shared_ptr<Menu>);
void SetClickImmediate(bool);   bool IsClickImmediate() const;
void SetBadge(Color = ...);   void ClearBadge();
enum class BalloonIcon : DWORD { None, Info, Warning, Error, Custom };
void ShowBalloon(const std::wstring& title, const std::wstring& text, BalloonIcon = BalloonIcon::Custom, HICON = nullptr, ...);
ZSignal<> Clicked, DoubleClicked, RightClicked, HoverEnter, HoverLeave, BalloonClicked, ...;
```
- 相同 `id` 再次 `Add` 变 `NIM_MODIFY`；Explorer 重启后自动重加。

###block_red_start
**易错**

- NOTIFYICON_VERSION_4 下右键以 `WM_CONTEXTMENU` 在回调里到达，**双击需手动计时**（没有 `WM_LBUTTONDBLCLK`）。自定义回调消息 `WM_APP+0x400`。
###block_red_end

- **`版本`**：`v1.16.0` 修回调消息撞号。

---

# 系统对话框 — FileDialog / ColorDialog（v1.16.0）

###block_green_start
**推荐**

- 始终调用真实 Windows Shell 文件/颜色对话框，并把 owner、过滤器、文件夹、多选策略交给调用方。
###block_green_end

###block_orange_start
**警告**

- 取消返回空 optional，不代表错误；调用方要区分取消、无选择和路径校验失败。
###block_orange_end

```cpp
struct FileFilter { std::wstring label; std::vector<std::wstring> patterns; };
struct FileDialogOptions {
    std::wstring title, initialDir, defaultFileName, defaultExtension;
    std::vector<FileFilter> filters; int filterIndex = 1;
    bool addAllFiles = true, pickFolders = false, multiSelect = false, save = false, forceFilesystem = true;
};
```
- 基于 `IFileDialog`/`ChooseColor`；`forceFilesystem=true` 强制文件系统路径（否则可能返回虚拟项）。

---

# 应用注册 AppInfo / RegisterApp

###block_green_start
**推荐**

- 只有确实需要任务栏身份/通知归属时才注册 AUMID，并显式提供身份信息。
###block_green_end

###block_orange_start
**警告**

- 应用注册涉及用户级注册表和图标缓存；必须尊重显式授权宏，退出时清理自己写入的内容。
###block_orange_end

```cpp
struct AppInfo { std::wstring displayName, aumid; std::shared_ptr<Image> icon; };
bool RegisterApp(const AppInfo&);     // 或 Application::Instance().RegisterApp(info)
```
- 默认只设 AUMID（零文件/注册表副作用）；定义 `ZUFYUI_ALLOW_APP_REGISTRATION` 才会写 `%LOCALAPPDATA%\ZufyUI\AppReg\...` 与 `HKCU\...\AppUserModelId`（让 Win10/11 toast 显示应用名/图标），退出自动清理。

---

# 原生窗口宿主 — `HwndView`（v1.23.0）

> 头文件 `ZufyUIHwndView.h`（`ZufyUIWindowTool.h` 末尾会包含）。用于把 WebView2 的 HWND controller、摄像头/采集窗口、第三方原生控件、进程外窗口嵌进 ZufyUI 布局。

```cpp
class HwndView : public UIElement {
public:
    explicit HwndView(HWND owner, bool activate = false);
    HWND GetHostHwnd() const;
    void SetContentHwnd(HWND external, bool own = false);
    HWND GetContentHwnd() const;
    void SetObscured(bool on);
    bool IsObscured() const;
    void SetOnBoundsChanged(std::function<void(HWND, int, int)>);
};
```

- 实现：创建一个**普通 Win32 顶层 owned 弹窗**作为宿主；`SetContentHwnd` 会把外部 HWND `SetParent` 成它的 `WS_CHILD` 并显式显示。移动/缩放宿主时子窗口由系统一起走；宿主客户区负责裁剪，再叠加 `SetWindowRgn`（元素矩形 ∩ 主窗口客户区 ∩ 所有祖先 `GetClipRect`，含 `ScrollViewer` 视口）。
- **`v2.3.5` 生命周期与尺寸修正**：`SetContentHwnd` 在重父化前清理 `WS_POPUP / WS_CAPTION / WS_THICKFRAME / WS_MINIMIZEBOX / WS_MAXIMIZEBOX / WS_SYSMENU` 顶层边框样式，并立即按宿主当前客户区调整外部 HWND；元素脱离窗口时注销 overlay 同步回调，销毁时关闭 owned 内容并清理宿主。`ZufyUIProfessional.h` 的 `WebView` 适配器同步提供 `Close()`、`IsAttached()`，析构时关闭 Controller。
- **`跨进程风险`**：跨进程 `SetParent` 技术合法但不推荐——会串联输入队列（一方卡死拖死另一方）、阻止部分窗口消息、可能出现间歇性不稳定，且目标进程可能不知道窗口被重父化。**优先同进程**；跨进程仅作最后手段。
- **`约定`**：需要“内容进合成、无 airspace”的网页/视频 → 用下面的 `CreateExternalVisual` / WebView2 `CompositionController`。

###block_red_start
**易错**

- 主窗口是 `WS_EX_NOREDIRECTIONBITMAP + DComp`，**子 HWND 不会被合成**，不能用普通子控件；`HwndView` 是 **airspace 浮窗**——永远在主窗口内容之上、窗口内自绘的下拉/ToolTip 压不住它（菜单是独立顶层窗口，不受影响）。
###block_red_end

---

# 外部视觉挂载 — `Window::CreateExternalVisual`（v1.23.0）

适合 WebView2 CompositionController、视频/采集等**能渲染进 DComp** 的内容。

```cpp
IUnknown* Window::CreateExternalVisual();
void Window::SetExternalVisualBounds(IUnknown* visual, float x, float y, float w, float h);
void Window::RemoveExternalVisual(IUnknown* visual);
int  Window::AddOverlaySync(std::function<void()>);
void Window::RemoveOverlaySync(int id);
void Window::SyncOverlays();
```

- 返回一个 WinRT `ContainerVisual`（已插到根视觉最上层），交给 `controller->put_RootVisualTarget(visual)`；元素 `Arrange` 时用 `SetExternalVisualBounds` 设位置/尺寸（DIP，内部换算物理像素）。
- `AddOverlaySync/RemoveOverlaySync/SyncOverlays` 供 `HwndView` 等“外部窗口宿主”注册同步回调，一般无需直接调用。

###block_red_start
**易错**

- 设备丢失/重建后视觉树会重建 → 监听 `Window::DeviceLost`，重新 `CreateExternalVisual` 并重挂。
###block_red_end

---

# Drag & Drop

###block_green_start
**推荐**

- 拖放优先元素级 `SetDropTargetEnabled`/`Drag*` 信号；图片可作拖源，Expander 用内容与展开 API。
###block_green_end

###block_orange_start
**警告**

- 拖放更新会重新检查可见、启用、只读与生命周期；回调里隐藏/销毁目标会自动离开并取消效果。
###block_orange_end

###block_red_start
**错误**

- 禁止重新引入 `IDragSourceHelper::InitializeFromWindow`；Shell 在部分系统会在错误路径 `GlobalFree` 造成崩溃。
###block_red_end

> 拖放由 `ZufyUIDragDrop.h` 提供（`ZufyUI.h` 末尾已包含）。应用内默认 MOVE，跨应用 COPY。

- 同控件内文本拖动：源端先删原选区、再按落点插入并左移修正；目标端检测私有格式 `ZufyUI.TextSource` 跳过重复插入。
- `DragData` 按 `GlobalSize` 有界读取 HGLOBAL，不假设载荷已终止；文本在缓冲区中找不到 `L'\0'`、文件列表为空或结构非法、格式/存储介质不匹配时返回空结果，`GetFormatData` 会先清空输出。
- `DragDataBuilder` 会忽略含嵌入 NUL 的文本、空文件列表、含空路径/NUL 的路径列表和无效自定义格式名；没有任何有效载荷时 `Window::BeginDrag` 返回 `DROPEFFECT_NONE`。
- 落点在每次拖动更新时重新检查有效启用、可见、只读和元素生命周期；目标在回调中隐藏、禁用或被销毁时会派发离开并取消效果。窗口在 `IDataObject::SetData(..., fRelease=TRUE)` 的不支持格式、介质不匹配和错误路径上也会释放 `STGMEDIUM`。

###block_red_start
**易错**

- `DragEventArgs.x/y` 是**元素相对 DIP**（不是屏幕像素）。
- 拖放路由不持有会跨回调失效的裸目标；目标/窗口在 `DragEnter`、`DragOver`、`DragLeave` 或 `Drop` 中销毁后，旧悬停与数据对象会立即清理。`BeginDrag` 的已执行效果使用独立 receipt，`DoDragDrop` 期间源窗口销毁也不会在消息循环返回后访问已亡窗口。
- `Expander` 的展开高度由动画进度进入 `Measure`，不再写用户可见的 `height_`；父布局仍会随动画收拢/推开后续元素。
- 初始折叠时也会测量一次 content；展开状态的内容始终留在 `childrenView_` 中，避免折叠再展开后内容不显示。
- 内容裁剪会留 at least 4px bleed（并叠加 content 自身 bleed），避免 ComboBox 边框/阴影/焦点环被切。
###block_red_end

- **`版本`**：折叠/展开用与页面切换相同的 **smoothstep 缓动**；箭头随同一缓动**旋转**（收起向下 → 展开向上）。`v1.26.0` 修复首次展开未测量、折叠再展开内容丢失和内容裁剪。
- **`版本`**：标题条悬停**高亮**（圆角）；`ComboBox` 下拉箭头同样改为随展开**旋转**的 chevron。
- 图片展示用 `Label`：`SetImage` + `SetImageFit(true)`（等比缩放至完整可见）+ `SetDragSource`（拖出）。
- **`版本`**：整窗接收——`Window::SetDropTargetEnabled(true)` + 窗口级 `DragEnter/DragOver/DragLeave/Drop`（`x/y` 为客户区 DIP）。
- **`版本`**：`Expander::SetIcon(Icon, size)` 在标题前加图标；`TextEdit` 撤销/重做改为标准方案（撤销/重做都还原当时的选区与光标）。

---

# Expander

###block_green_start
**推荐**

- 用 `SetContent` 提供折叠内容，`SetExpanded/Toggle` 控制状态，`ExpandedChanged` 同步业务；标题图标由 `SetIcon` 设置。
###block_green_end

```cpp
// ---- Expander：可折叠卡片 ----
class Expander : public UIElement {
    Expander(const std::wstring& title = L"", const std::wstring& subtitle = L"");
    void SetTitle/SetSubtitle(const std::wstring&);   void SetContent(std::shared_ptr<UIElement>);
    std::shared_ptr<UIElement> GetContent() const;
    void SetExpanded(bool);   bool IsExpanded() const;   void Toggle();
    void SetIcon(Icon, float size = 22.0f);   // 标题前图标（None = 无）
    ZSignal<bool> ExpandedChanged;
};

```

---

# SettingsList

###block_green_start
**推荐**

- 每个设置项通过 `AddRow` 提供图标、标题、副标题与点击回调；需要稳定定位时传显式 id，并连接 `RowClicked`。
###block_green_end

```cpp
// ---- SettingsList：设置行列表 ----
class SettingsList : public UIElement {
    void AddRow(Icon, const std::wstring& text, const std::wstring& subtitle, std::function<void()> onClick, const std::wstring& id = {});
    ZSignal<int> RowClicked;
};
```

---

# 主题系统

###block_green_start
**推荐**

- 优先通过语义 ThemeRole 取色；大表面保留约 40% 透明度让窗口 Acrylic/Mica 透出。
###block_green_end

###block_orange_start
**警告**

- 显式调用过 `Set*Color` 的控件会锁定颜色，主题切换不再覆盖；想继续换肤就不要提前写死颜色。
###block_orange_end

###block_red_start
**错误**

- `Backdrop` 是窗口基色；显式设置 tint 后主题不会替你改回来，别把它当成控件背景色。
###block_red_end

```cpp
// 语义色角色（按“角色”取色，而不是按控件）
enum class ThemeRole { Text, TextSecondary, TextDisabled, TextOnAccent,
    Surface, SurfaceAlt, SurfaceRaised, Backdrop, Overlay,
    Control, ControlHover, ControlPressed, ControlDisabled,
    Accent, AccentHover, AccentPressed,
    Border, Divider, FocusRing, Selection,
    ScrollTrack, ScrollThumb, ScrollThumbHover,
    Danger, Warning, Success, Info, Shadow, Count };
struct Theme { Color colors[(int)ThemeRole::Count]; FontSpec font, fontCaption, fontMono;
    float cornerRadius; float surfaceOpacity; bool isDark; std::wstring name;
    Color Get(ThemeRole) const;   void Set(ThemeRole, Color);
    static Theme Light();   static Theme Dark();   static Theme HighContrast(); };

// 应用级
void ThemeManager::SetAppTheme(const Theme&);   void ThemeManager::SetLight/DarkAppTheme();
Theme& ThemeManager::AppTheme();   bool ThemeManager::IsDark();
void ThemeManager::SetSurfaceOpacity(float);   float ThemeManager::GetSurfaceOpacity();
// 跟随系统（注册表 AppsUseLightTheme + DWM AccentColor；WM_SETTINGCHANGE 等自动重解析）
void ThemeManager::SetFollowSystem(bool);   bool ThemeManager::IsFollowingSystem();
bool ThemeManager::SystemPrefersDark();   Color ThemeManager::SystemAccent();   Theme ThemeManager::SystemTheme();
// 测试钩子：模拟系统主题（绕过注册表）
void ThemeManager::DebugForceSystemTheme(bool enable, bool dark, bool highContrast);
// 色差重映射：任意硬编码色 → 主题色（精确表，未命中原样返回、保留 alpha）
void ThemeManager::SetColorMap(std::unordered_map<uint32_t, Color>);   Color ThemeManager::Map(Color);
// 钩子注册：返回 RAII HookHandle（析构自动断开）；库内部固定钩子用 RegisterHookPermanent
HookHandle ThemeManager::RegisterHook(std::function<void(const Theme&)>);
HookHandle ThemeManager::RegisterSubtreeApplier(std::function<void(UIElement*, const Theme&)>);
// 调试：主题名 + 各 Role 的 AARRGGBB（调试通道命令 23 GetTheme）
std::wstring ThemeManager::Dump();

// 窗口级
void Window::SetTheme(const Theme&);   const Theme& Window::GetTheme();
void Window::SetUseAppTheme(bool = true);   bool Window::IsUsingAppTheme();   void Window::RefreshTheme();
ZSignal<Window*> UIZSignals::ThemeChanged;   // nullptr=应用级
ZSignal<Window*> UIZSignals::ThemeReapply;   // 页面/标签切换后重套可见子树
```
- 取色优先级：**实例显式设色 > 窗口主题 > 应用主题**。控件只要被显式调用过任何 `Set*Color`，就标记为“用户设色”，主题切换**不再覆盖它**；其余控件跟随主题。
- `Theme::surfaceOpacity` 默认 `0.40`，用于 Card、List/Table/Tree、Tab 内容、Expander、Drawer 等大表面，让窗口 Acrylic/Mica 透出；高对比度默认 `1.0`。可通过 `ThemeManager::SetSurfaceOpacity()` 全局调整，或用元素 `SetSurfaceOpacity()` / `StyleTokens::SurfaceOpacity` 局部覆盖。

###block_red_start
**易错**

- `Backdrop` 是**窗口/背景基色**（浅色白、深色黑）；`SetBackdrop/SetBackgroundColor` 显式指定 tint 后主题不再改它。
###block_red_end

- **`版本`**：`v1.19.0` 引入；窗口周边（标题栏三件套）跟随**系统**主题而非窗口主题；`WM_SETTINGCHANGE/WM_THEMECHANGED/WM_DWMCOLORIZATIONCOLORCHANGED/WM_SYSCOLORCHANGE` 自动重解析。

---

# 样式 Provider

###block_green_start
**推荐**

- 先从默认 Fluent 快路径开始，只覆盖需要的 token；复杂视觉再上渐变、位图、Custom Brush 或 PaintOverride。
###block_green_end

###block_orange_start
**警告**

- 级联顺序是默认值 → 应用 Provider → 窗口 Provider → 元素值 → part 值；规则越具体优先，同具体度后加覆盖。
###block_orange_end

###block_red_start
**错误**

- Provider 不能外扩圆角边界、改裁剪边界、改命中/布局，也不能做成“先变亮再变暗”的状态动画。
###block_red_end

> 主题不是重写控件，而是把“已经存在的绘制逻辑”接到可替换的视觉值上。动画、命中、布局、滚动和裁剪仍由控件自己负责；Provider 只决定颜色、填充、圆角、边框、字体和 part 模板。

```cpp
enum class StyleState : uint32_t {
    Normal, Hover, Pressed, Selected, Checked, Focused, Disabled,
    Expanded, Dragging, Indeterminate, Invalid
};
struct StyleFill {
    enum class Kind { Inherit, None, Solid, LinearGradient,
                      RadialGradient, Bitmap, Custom };
    static StyleFill None();
    static StyleFill Solid(Color);
    static StyleFill Linear(float x1, float y1, float x2, float y2,
                            std::vector<StyleGradientStop>);
    static StyleFill Radial(float cx, float cy, float rx, float ry,
                            std::vector<StyleGradientStop>);
    static StyleFill Bitmap(std::function<ComPtr<ID2D1Bitmap>(ID2D1RenderTarget*)>,
                            D2D1_BITMAP_BRUSH_PROPERTIES, D2D1_EXTEND_MODE = D2D1_EXTEND_MODE_CLAMP);
    static StyleFill Custom(std::function<ComPtr<ID2D1Brush>(ID2D1RenderTarget*, const Rect&)>);
};
enum class StylePaintLayer { Background, Content, Overlay };
struct StylePaintContext {
    StyleQuery query;
    ID2D1RenderTarget* renderTarget;
    Rect bounds;
    StyleCorners corners;
};
enum class StyleValueOrigin { Default, Provider, Element, Part };
struct StyleCorners {
    StyleCorners(); explicit StyleCorners(float uniform);
    StyleCorners(float tl, float tr, float br, float bl);
};
using StyleValue = std::variant<Color, float, bool, Thickness,
                                FontSpec, StyleFill, StyleCorners>;

class StyleProvider {
public:
    virtual StyleSnapshot ResolveBase(const StyleQuery&, const StyleSnapshot&);
    virtual StyleSnapshot ResolveResources(const StyleQuery&) const;
    virtual StyleSnapshot ResolveState(const StyleQuery&) const;
    virtual bool PaintOverride(const StylePaintContext&, StylePaintLayer) const;
    virtual std::shared_ptr<const ControlTemplate>
        ResolveTemplate(const TemplateQuery&) const;
};
class StyleSheetProvider : public StyleProvider {
public:
    StyleRule& AddRule(std::wstring controlType = {});
    StyleRule& AddResourceRule(std::wstring controlType = {});
    void Clear();
};
void Window::SetStyleProvider(std::shared_ptr<const StyleProvider>);
void Window::ClearStyleProvider();
void Window::RefreshStyle();
void Window::SetUseAppStyleProvider(bool = true);
void Window::SetStyleCacheCapacity(size_t capacity);
size_t Window::GetStyleCacheCapacity() const;
size_t Window::GetStyleCacheSize() const;
StyleSnapshot Window::ResolveStyle(const UIElement*, std::wstring_view part,
    StyleState, const StyleSnapshot& fluentDefaults, int item = -1,
    int subItem = -1, std::wstring_view controlType = {});
std::shared_ptr<const ControlTemplate> Window::ResolveTemplate(
    const UIElement*, std::wstring_view region, StyleState,
    std::shared_ptr<const ControlTemplate> fluentDefault = nullptr,
    int item = -1, int subItem = -1,
    std::wstring_view controlType = {});
void StyleManager::SetAppProvider(std::shared_ptr<const StyleProvider>);
void StyleManager::ClearAppProvider();   void StyleManager::Invalidate();
void UIElement::AddStyleClass(const std::wstring&);
void UIElement::SetStyleValue(uint64_t, StyleValue);
void UIElement::SetStyleValueForPart(const std::wstring&, uint64_t, StyleValue);
void UIElement::ResetStyle();
StyleValueOrigin StyleSnapshot::GetOrigin(uint64_t key) const;
StyleValueOrigin UIElement::GetStyleValueOrigin(uint64_t key) const;
void UIElement::SetHitShape(HitShape::Test);
void UIElement::SetHitTestVisible(bool);
```

- **级联顺序**：控件原有 Fluent 默认值 → 应用 Provider → 窗口 Provider → 元素值（`SetStyleValue`）→ 元素 part 值（`SetStyleValueForPart`）。后写入者覆盖前写入者；这保证默认 Fluent 始终可原样返回。
- StyleProvider 通用缓存键包含动画进度、背景类型与 DPI；连续动画进度不缓存，静止态进入逐项 LRU（默认 512，可设 0 禁用或调整容量）。
- **规则顺序**：`AddResourceRule` 先于状态规则；同一层中 `controlType`、`part`、class 越多越具体，状态位越多越具体，相同具体度按添加顺序后者覆盖前者。
- `StyleTokens` 提供颜色、填充、字体、边框、圆角、透明度、行/表头/指示器/滚动条等 token。`StyleFill::None()` 可用于让控件透出窗口的 Acrylic/Mica 背景。
- 控件类型和 part 是语义名，例如 `Button/root`、`TextBox/root`、`ListView/row`、`ComboBox/dropdown.item`、`Menu/item`、`Tooltip/root`。Provider 不知道控件内部指针或布局，只接收 `StyleQuery`。
- `ControlTemplate` / `TemplateNode` 负责可替换的 part 结构、间距和指示器尺寸；未提供模板时沿用控件 Fluent 模板。
- 没有 Provider 时窗口走默认 Fluent 快路径，不构造规则查询；自定义 Provider 的视觉效果只改变绘制值，不应修改动画、命中、滚动或裁剪逻辑。
###block_red_start
**易错**

- 不要用 Provider 覆盖圆角的几何边界；圆角填充会向控件矩形内部收，禁止扩大到父容器或下拉框外面。
- 动画禁止“先变暗再变亮”。状态过渡应从当前视觉值直接混合到目标值；按钮、下拉项、标题栏按钮也应遵守。
###block_red_end

- `ResolveResources/ResolveState` 可返回径向渐变、位图或自定义 Brush；`PaintOverride` 在 `Background / Content / Overlay` 三个阶段接管任意 Direct2D 绘制。`Background` 返回 `true` 时完全接管背景，默认控件绘制不会重复。
- 模板的 `measure / arrange / paint` 回调进入实际布局/绘制路径；`StyleSnapshot` 与元素分别记录 `Default / Provider / Element / Part` 来源。解析缓存按 Provider revision、元素稳定身份与样式 revision、class、part、state、item 和默认值指纹失效。
- `DrawSurface` 是独立于 Provider 的纯 C++ 图层表面：矩形、圆角矩形、椭圆、线、折线、多边形、路径、文本、图片和自定义回调共用 state 过渡与命中模型；它不是 JSON 或声明式节点。
- **`版本`**：`v2.0.0` 引入三层 Provider；`v2.1.0` 增加径向/位图/自定义 Brush、三阶段 `PaintOverride`、模板回调、来源追踪与缓存。控件内部 Acrylic 合成可通过 `StyleFill::Bitmap/Custom` 接管，Provider 不修改控件裁剪边界。

---

# Flyout / RichToolTip

###block_green_start
**推荐**

- 普通浮层用 `SetContent` + Trigger/Placement；需要常驻就 Pin，RichToolTip 用结构体配置。
###block_green_end

###block_orange_start
**警告**

- Flyout 的窗口和宿主元素可能在不同消息循环中被销毁；调用方用 shared_ptr/weak 管理生命周期。
###block_orange_end

###block_red_start
**错误**

- 不要在按钮回调里假设旧 Flyout 消息栈已经结束；Windows 消息处理场景必须由 Window 消息保活收尾。
###block_red_end

- `Flyout` 是从社区普通窗口路径移植的小型应用浮层，支持 `Hover / Click / RightClick / Manual`、自动翻转、嵌套、拖动、Pin、外部点击、Esc 逐层关闭和焦点恢复。
- `FlyoutFrame` 以 `ThemeRole::Backdrop` 绘制完整不透明表面；`SetBackgroundColor` 可显式覆盖。`RichToolTip` 本身就是被动、点击透明的 Flyout，默认 450 ms 打开、6 s 持续。
- `HoverTick` 是窗口级 16 ms 生命周期节拍；无激活弹出层通过 `WM_WINDOWPOSCHANGED` 补同步定时器，不能依赖 `WM_SHOWWINDOW` 必然送达。

```cpp
enum class FlyoutTrigger { Hover, Click, RightClick, Manual };
enum class FlyoutPlacement { Bottom, Top, Left, Right };
enum class FlyoutAlignment { Start, Center, End };
struct RichToolTip {
    std::wstring title, description, shortcut;
    std::shared_ptr<Image> image;
    float maxWidth = 320.0f, imageSize = 32.0f;
    int openDelay = 450, closeDelay = 120, duration = 6000, fadeDuration = 100;
    FlyoutPlacement placement = FlyoutPlacement::Top;
};
class Flyout {
public:
    void SetContent(std::shared_ptr<UIElement>);
    std::shared_ptr<UIElement> GetContent() const;
    void SetTrigger(FlyoutTrigger);
    void SetOpenOnClick(bool);
    void SetPlacement(FlyoutPlacement);
    void SetAlignment(FlyoutAlignment);
    void SetOpenDelay(int); void SetCloseDelay(int);
    void SetMinSize(float, float); void SetMaxSize(float, float);
    void SetPadding(float, float, float, float);
    void SetCornerRadius(float);
    void SetPinnable(bool); void SetDraggable(bool); void SetSnapDistance(int);
    void SetArrowVisible(bool); void SetShadow(bool);
    void SetBackgroundColor(Color); void SetOpacity(float);
    bool Show(); bool ShowInteractive(); void Hide(); bool IsOpen() const;
    void SetPinned(bool); bool IsPinned() const; HWND GetHwnd() const;
    ZSignal<> Opened, Closed; ZSignal<bool> PinnedChanged;
};
void UIElement::SetFlyout(std::shared_ptr<Flyout>);
void UIElement::SetRichToolTip(const RichToolTip&);
void UIElement::ClearRichToolTip();
```

---

# 输入命中与输入层

###block_green_start
**推荐**

- 非矩形区域用 HitShape；自定义绘制表面用 InputLayers 把 Hover/Press/Wheel/触摸走统一栈。
###block_green_end

###block_orange_start
**警告**

- Modal 层在区域外仍返回 blocked；透明背景不等于可以通过下层。
###block_orange_end

###block_red_start
**错误**

- 不可见、禁用或被裁剪掉的部分不能继续命中；绘制形状与命中形状必须是同一份几何。
###block_red_end

- `HitShape` 使用元素局部 DIP：支持圆角矩形、椭圆、多边形、`ID2D1Geometry` 与透明位图 alpha 蒙版。`SetHitShape({})` 恢复普通矩形命中；`SetHitTestVisible(false)` 让元素完全退出命中。
- `InputLayers` 是自绘表面的 UI 线程输入栈，可叠放 `Modal / NonModal / PassThrough / Shared / Observe / Custom` 层，并分别路由 Hover、Press、Wheel、Drag、Capture、Focus、Keyboard 与 Touch。
- `DrawSurface::SetInputLayers` 把输入栈真正接入图层 Hover / Down / Up / Cancel 流程：坐标转换为画布局部 DIP，`Region::id` 与图层 id 对应。`Modal` 层在区域外仍返回 `blocked`，因此不会选中下层图层；`InputRouted` 暴露按下时的路由结果。

```cpp
struct HitShape {
    using Test = std::function<bool(float x, float y, float w, float h)>;
    static Test Rounded(float radius);
    static Test Ellipse(bool circle = false);
    static Test Polygon(std::vector<D2D1_POINT_2F>);
    static Test Geometry(ComPtr<ID2D1Geometry>);
    static Test AlphaMask(UINT width, UINT height, std::vector<BYTE> alpha, BYTE threshold = 1);
};
void UIElement::SetHitShape(HitShape::Test);
void UIElement::SetHitTestVisible(bool);
class InputLayers {
public:
    enum class Policy { Auto, Modal, NonModal, PassThrough, Shared, Observe, Custom };
    enum class Channel { Hover, Press, Wheel, Drag, Capture, Focus, Keyboard, Touch, Count };
    bool Push(Layer); bool Pop(uint64_t layer); bool Replace(uint64_t layer, std::vector<Region>);
    Result Route(Channel, float x, float y) const;
    const Result& Move(float x, float y); void Leave();
    Result Down(float x, float y); Key Up(float x, float y); void Cancel();
    Key Pressed() const; Key Captured() const; Key Focused() const; Key KeyboardTarget() const;
    bool Focus(Key); bool Tab(bool backward = false);
};
void DrawSurface::SetInputLayers(std::shared_ptr<InputLayers>);
ZSignal<InputLayers::Result> DrawSurface::InputRouted;
```

---

# DataGrid / ViewDataSource

###block_green_start
**推荐**

- 同步/异步行都通过 ViewDataSource 或显式 provider 注入；列顺序、筛选、编辑历史由数据层组合。
###block_green_end

###block_orange_start
**警告**

- 异步页返回前检查请求 revision/对象生命周期；过期批次不能覆盖新数据。
###block_orange_end

###block_red_start
**错误**

- 这是纯指令式数据源，不绑定 ViewModel，也不解析声明式列定义。
###block_red_end

- 数据层以 `ViewDataSource` 或显式 provider 提供行；DataGrid 提供列顺序、排序筛选、编辑历史、CSV 导入导出与 Flyout 单元格编辑。
- `DataGrid` 继承 `TableView` 的 `SetStretchLastColumn(bool)` / `GetStretchLastColumn()`：默认由最后一个可见显示列吸收剩余视口宽度，固定列宽演示可显式关闭。

```cpp
struct ViewDataSource {
    int rows = 0, columns = 1;
    std::function<std::wstring(int,int)> read;
    std::function<void(int,int,const std::wstring&)> write;
    std::function<int(int)> parent;
    std::function<std::wstring(int)> header;
};
class DataGrid : public TableView {
public:
    void SetSource(std::shared_ptr<ViewDataSource>);
    bool SetServerSource(GridFetcher, GridQuery = {});
    bool LoadPage(GridQuery); void CancelPage(); bool Loading() const;
    int TotalRows() const; int GetCellText(int row, int displayColumn) const;
    bool SetColumnFilter(int, std::function<bool(const std::wstring&)>);
    void SortColumn(int, bool ascending = true); void MoveColumn(int from, int to);
    void SetEditor(int sourceColumn, GridEditor, std::vector<std::wstring> choices = {});
    bool EditCell(int row, int column, const std::wstring&);
    bool BeginEdit(int row, int column); bool Undo(); bool Redo();
    std::wstring Export(wchar_t separator = L',', bool selectedOnly = false) const;
    bool Import(const std::wstring&, int row = 0, int col = 0, wchar_t separator = L',');
};
```

---

# 常用表单与导航控件

###block_green_start
**推荐**

- 按控件名选用对应类并只设置业务需要的属性；所有控件都保持纯指令式 setter/信号。
###block_green_end

###block_orange_start
**警告**

- 网格和通道行服从有限父宽；放进表单前先约束父容器，不能靠横向溢出展示全部项。
###block_orange_end

- 日期时间、颜色、快捷键、搜索、标签、分页、评分、骨架、步骤、导航与表单辅助控件均使用显式属性 setter 和状态信号；不引入绑定表达式。
- `SearchBox::SetPlaceholder` / `GetPlaceholder` 转发内部编辑框；复合控件按分配宽度压缩输入区，提交与清除按钮仍保持在自身 bounds 内。

---

# InfoBar / Notification

###block_green_start
**推荐**

- 调用 `ShowMessage` 后才显示内容；需要关闭能力就保留 closable，不需要可关掉。
###block_green_end

###block_orange_start
**警告**

- 关闭按钮是即时按下关闭，不再展示单独按下态；悬停只做无背景到提示色加深。
###block_orange_end

- 默认隐藏，调用 `ShowMessage` 后显示内容和可选关闭叉；关闭按钮由控件统一绘制，不再额外叠第二套外部按钮。

---

# Breadcrumb

###block_green_start
**推荐**

- 用 `SetPathCodec` 把任意路径语言转成段；文件系统只是其中一种 validator/codec。
###block_green_end

###block_orange_start
**警告**

- 点路径段只导航，点右侧空白才进入编辑；首次编辑应显示完整路径而不是单个字符。
###block_orange_end

###block_red_start
**错误**

- 不要把地址栏焊死在文件系统；不存在路径/非法路径的错误态必须由开放校验接口表达。
###block_red_end

- 由前导图标/文字、路径段、分隔符、溢出菜单和右侧空白编辑区组成；通过 codec 与 validator 连接任意路径语言。

```cpp
class Breadcrumb : public GridLayout {
public:
    using PathParser = std::function<std::vector<std::wstring>(const std::wstring&)>;
    using PathFormatter = std::function<std::wstring(const std::vector<std::wstring>&)>;
    ZSignal<int> Navigate;
    ZSignal<std::wstring> PathChanged, EditCommitted, ValidationFailed;
    void SetPath(const std::vector<std::wstring>&);
    void SetPathText(const std::wstring&);
    void SetPathString(const std::wstring&, wchar_t separator = L'\\');
    const std::wstring& GetPath() const; const std::wstring& GetPathText() const;
    void SetPathCodec(PathParser, PathFormatter);
    void SetLeadingIcon(Icon, float size = 14.0f); void SetLeadingText(std::wstring);
    void SetPathValidator(std::function<bool(const std::wstring&)>);
    void SetEditable(bool); bool IsEditable() const; bool IsEditing() const;
    void BeginEdit(); void CommitEdit(); void CancelEdit();
    bool IsError() const; bool ValidatePath(const std::wstring&) const;
    std::shared_ptr<TextBox> GetEditor() const;
    void NavigateTo(int index);
};
```

---

# PathPicker

###block_green_start
**推荐**

- 文件/目录策略通过 Mode、FileDialogOptions、文件过滤与多选控制；某些业务允许空路径时调用 `SetAllowEmpty(true)`。
###block_green_end

###block_orange_start
**警告**

- 校验细分 Empty/InvalidCharacters/NotFound/TypeMismatch/IoError，并显示具体文案；输入防抖 300ms，程序化/Shell 立即校验。
###block_orange_end

###block_red_start
**错误**

- Shell owner 必须是主窗口；打开前隐藏置顶 Flyout，返回后恢复。禁止用假文件选择器替代真实 Shell。
###block_red_end

- 由标题、路径输入框、Shell 选择按钮、错误文案与可选取消/应用组成；支持文件拖入和独立常驻 Flyout。

```cpp
class PathPicker : public Card {
public:
    enum class Mode { OpenFile, SaveFile, Folder };
    enum class ValidationError { None, Empty, InvalidCharacters, NotFound, TypeMismatch, IoError };
    ZSignal<std::wstring> PathChanged, PathApplied; ZSignal<> Cancelled;
    void SetTitle(const std::wstring&); std::wstring GetTitle() const;
    void SetActionsVisible(bool); bool AreActionsVisible() const;
    void SetFilesystemValidation(bool); void SetAllowEmpty(bool); bool AllowsEmpty() const;
    bool IsValid() const;
    ValidationError ValidatePath(const std::wstring&) const;
    std::wstring DescribeValidationError(ValidationError) const;
    ValidationError GetValidationError() const; std::wstring GetValidationMessage() const;
    void SetDropFlyoutPinned(bool);
    void SetMode(Mode); Mode GetMode() const;
    void ShowDropFlyout(); void HideDropFlyout();
    bool IsDropFlyoutOpen() const; std::shared_ptr<Flyout> GetDropFlyout() const;
    bool SetPath(const std::wstring&); const std::wstring& GetPath() const;
    void SetOptions(FileDialogOptions); const FileDialogOptions& GetOptions() const;
    void SetPicker(std::function<std::optional<std::wstring>(HWND, const FileDialogOptions&)>);
    bool Browse(); std::shared_ptr<TextBox> GetEditor() const;
    std::shared_ptr<Button> GetBrowseButton() const;
};
```

---

# DatePicker

###block_green_start
**推荐**

- 先设 SelectionPrecision 与日期上下限；普通用例只读日期/连接 DateChanged。
###block_green_end

###block_orange_start
**警告**

- 年/月/日三层和年份输入页会裁剪并做独立转场；退场层禁用命中，不能让旧页挡新页。
###block_orange_end

###block_red_start
**错误**

- 不要只检查当前显示文字；边界月份/年份必须同样从可选项和提交路径中拒绝。
###block_red_end

- 默认按钮打开日/月/年三层选择器；点击标题逐层切换，左右按钮翻页，年份页可进入数字输入。
- 通过 `SelectionPrecision` 控制年/月/日提交粒度，通过 `SetDateLimits` 同时约束年、月、日和翻页边界。

```cpp
class DatePicker : public RowBox {
public:
    enum class ViewMode { Days, Months, Years };
    enum class SelectionPrecision { Year, Month, Day };
    void SetDate(int year, int month, int day, bool notify = true);
    SYSTEMTIME GetDate() const;
    void SetSelectionPrecision(SelectionPrecision); SelectionPrecision GetSelectionPrecision() const;
    bool SetDateLimits(int minY, int minM, int minD, int maxY, int maxM, int maxD);
    bool SetMinDate(int year, int month = 1, int day = 1);
    bool SetMaxDate(int year, int month = 12, int day = 31);
    void ClearDateLimits(); bool HasDateLimits() const;
    SYSTEMTIME GetMinDate() const; SYSTEMTIME GetMaxDate() const;
    ViewMode GetViewMode() const; std::wstring GetHeaderText() const;
    void SetViewAnimationDuration(float seconds); float GetViewAnimationDuration() const;
    bool IsViewAnimating() const;
    void ShowMonthView(); void ShowYearView();
    bool ShowPopup(); void HidePopup(); bool IsPopupOpen() const;
    std::shared_ptr<Flyout> GetPopup() const;
};
```

---

# TimePicker

###block_green_start
**推荐**

- 选择 Hour/Minute/Second 精度并设置上下限；无效字段由控件进入错误态并禁用应用。
###block_green_end

###block_orange_start
**警告**

- 错误态下预览明确显示无效时间；修正输入后立即恢复，不保留旧合法值伪装成功。
###block_orange_end

- 默认按钮打开带大号预览和时分秒编辑器的 Flyout；底部“现在 / 取消 / 应用”等宽排列。

```cpp
class TimePicker : public RowBox {
public:
    enum class SelectionPrecision { Hour, Minute, Second };
    void SetTime(int hour, int minute, int second = 0, bool notify = true);
    SYSTEMTIME GetTime() const;
    void SetSelectionPrecision(SelectionPrecision); SelectionPrecision GetSelectionPrecision() const;
    bool SetTimeLimits(int minH, int minM, int minS, int maxH, int maxM, int maxS);
    bool SetMinTime(int hour, int minute = 0, int second = 0);
    bool SetMaxTime(int hour, int minute = 59, int second = 59);
    void ClearTimeLimits(); bool HasTimeLimits() const;
    SYSTEMTIME GetMinTime() const; SYSTEMTIME GetMaxTime() const;
    bool IsDraftValid() const;
    bool ShowPopup(); void HidePopup(); bool IsPopupOpen() const;
    std::wstring GetPreviewText() const;
    std::shared_ptr<Flyout> GetPopup() const;
};
```

---

# ColorPicker / TagInput

###block_green_start
**推荐**

- 颜色选择用 ColorPicker 的色卡/HEX/通道行，标签编辑用 TagInput 的网格；值变化走显式信号。
###block_green_end

###block_orange_start
**警告**

- 两者都必须在有限父宽内测量，不能把表单/滚动区撑出 X 轴。
###block_orange_end

- `ColorPicker` 与 `TagInput` 的网格、HEX 和通道行服从有限父宽，不撑开表单滚动区。

---

# TextEdit / CodeEditor

###block_green_start
**推荐**

- 多行编辑与代码展示优先复用 TextEdit/CodeEditor；滚动边界交给外层 ScrollViewer。
###block_green_end

###block_orange_start
**警告**

- CodeEditor 当前行与选区要明显区分，代码语法色刷新时要跟随主题，不能把整块涂成同一种蓝色。
###block_orange_end

- `TextEdit` 到滚动边界后把滚轮交给外层；`CodeEditor` 区分关键字、字符串、数字、注释以及当前行与选区。

---

# 专业数据与文档控件

###block_green_start
**推荐**

- 从 `ZufyUIProfessional.h` 按需选 LogViewer、CodeEditor、Hex/JsonViewer、Markdown、ImageViewer、Dock、Ribbon 或 Diagram。
###block_green_end

###block_red_start
**错误**

- PropertyGrid、VirtualTreeGrid、Timeline、DiffViewer、CommandPalette、CommandBar 已移出官方 API；FileExplorer 只作为独立扩展规划。
###block_red_end

- `ZufyUIProfessional.h` 提供日志、代码、终端、十六进制、JSON、Markdown、图像、停靠、Ribbon、节点图和 WebView2 宿主适配；私有组合控件不进入主库。

---

# MarkdownView / DiagramCanvas

###block_green_start
**推荐**

- MarkdownView 用标准 setter 更新文本；节点图通过 padding/alignment API 调文字而不改绘制内部。
###block_green_end

###block_orange_start
**警告**

- 行内代码目前是语义分色；真实嵌入只读控件仍是延后项，不要宣称支持复制框。
###block_orange_end

- `MarkdownView` 解析常见行内/块级语法与围栏代码；`DiagramCanvas` 开放节点文字边距和对齐 API。

```cpp
class DiagramCanvas : public UIElement {
public:
    void SetNodeTextPadding(float padding); float GetNodeTextPadding() const;
    void SetNodeTextAlignment(Label::HAlign); Label::HAlign GetNodeTextAlignment() const;
    int AddNode(std::wstring title, float x, float y);
    bool Link(int from, int to); bool Selected(int index) const;
};
```

---

# DrawSurface

###block_green_start
**推荐**

- 图层只用 C++ 结构和 Add* 方法创建；颜色/几何状态用 VisualState，交互接 InputLayers。
###block_green_end

###block_orange_start
**警告**

- 命中与绘制必须共用同一形状、局部 DIP 和状态进度。
###block_orange_end

- 图层由 C++ `Add*` API 创建，每个图层维护 `VisualState`，绘制和命中共享同一几何。

```cpp
class DrawSurface : public UIElement {
public:
    uint64_t AddRectangle(const Rect&, StyleFill);
    uint64_t AddRoundedRectangle(const Rect&, float radius, StyleFill);
    uint64_t AddEllipse(const Rect&, StyleFill);
    uint64_t AddLine(D2D1_POINT_2F, D2D1_POINT_2F, Color, float width = 1.0f);
    uint64_t AddPolyline(std::vector<PointF>, Color, float width = 1.0f);
    uint64_t AddPolygon(const Rect&, std::vector<PointF>, StyleFill);
    uint64_t AddPath(const Rect&, std::function<ComPtr<ID2D1PathGeometry>(ID2D1RenderTarget*)>, StyleFill);
    uint64_t AddText(const Rect&, std::wstring, FontSpec, Color);
    uint64_t AddImage(const Rect&, std::shared_ptr<Image>);
    uint64_t AddCustom(const Rect&, std::function<void(ID2D1RenderTarget*, const Rect&)>);
    bool SetLayerFill(uint64_t, VisualState, StyleFill);
    bool SetLayerStroke(uint64_t, Color, float width = 1.0f);
    bool SetLayerHitShape(uint64_t, HitShape::Test);
    std::optional<VisualState> GetLayerVisualState(uint64_t id) const;
    void SetVisualState(VisualState, float durationSeconds = 0.14f);
    ZSignal<uint64_t> LayerClicked; ZSignal<VisualState> VisualStateChanged;
};
ComPtr<ID2D1PathGeometry> VectorGeometry(ID2D1RenderTarget*, std::span<const BYTE>, D2D1_RECT_F);
ComPtr<ID2D1PathGeometry> SvgPathGeometry(ID2D1RenderTarget*, const std::wstring&, D2D1_RECT_F, D2D1_RECT_F);
ComPtr<ID2D1PathGeometry> CombineVectorGeometry(ID2D1RenderTarget*, ID2D1Geometry*, ID2D1Geometry*, D2D1_COMBINE_MODE);
float VectorGeometryLength(ID2D1Geometry*);
```

---

# VectorGeometry

###block_green_start
**推荐**

- 把 VectorGeometry 当作可缩放矢量图片资源：解析 SVG path data、归一化坐标，再查询几何/长度。
###block_green_end

###block_orange_start
**警告**

- 它不承载界面结构或控件逻辑；不要把路径数据当成声明式 UI 描述。
###block_orange_end

- `ZufyUIVector.h` 提供 SVG path data 解析、归一化路径、几何组合和长度查询，是图片资源而非 UI 树。

---

# DSL

> 这一章先给可直接照抄的写法，再给 API 摘要。`ZufyUIDsl.h` 是可选层，不改变底层控件树；遇到不确定的名字时，以本头文件和本章为准，不要凭 Qt 习惯猜。

---

# 最小可运行示例

```cpp
#include "ZufyUI.h"
#include "ZufyUIWidgets.h"
#include "ZufyUIDsl.h"

using namespace ZufyUI;
using namespace ZufyUI::dsl;

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    auto nameBox = ZTxt().placeholder(L"在这里输入...");
    auto greeting = ZLbl(L"你好，等待输入...");
    auto greetBtn = ZBtn(L"打招呼");

    auto root = ZCol(
        ZRow(ZLbl(L"你的名字："), nameBox).spacing(12),
        greeting.vWeight(1),
        ZRow(greetBtn).spacing(12)
    ).spacing(10).margin(Thickness(20));

    greetBtn.on<&Button::Clicked>([nameBox, greeting] {
        auto name = nameBox->GetText();
        greeting->SetText(name.empty() ? L"你好，陌生人。" : L"你好，" + name + L"！");
    });

    return ZApp().title(L"ZufyUI DSL 示例").size(760, 520).root(root).run();
}
```

- `ZTxt()` / `ZLbl()` / `ZBtn()` 返回**已经创建好的控件句柄**；`nameBox` 不是空壳。
- 不需要先写 `Ref<TextBox>()` 再“等它变成控件”。
- `ZApp().run()` 内部已经 `Create → 应用配置 → Show → Run`，不要额外 `win->Show()`。
- 如果项目启用了预编译头，文件第一行需要 `#include "pch.h"`；这是工程配置，不属于 ZufyUI API。

###block_green_start
**推荐写法**

能内联就内联：`ZRow(ZLbl(L"名字"), ZTxt().placeholder(L"..."))`。只有后面还要读取/修改某个控件时，才用 `auto nameBox = ZTxt()` 保存句柄；不要用空 `Ref<T>()` 占位。
###block_green_end

---

# 变量、句柄与 `Ref<T>`

- `auto nameBox = ZTxt();` 返回 `Ref<TextBox>`，内部持有真实的 `std::shared_ptr<TextBox>`；`auto` 把类型藏起来，正常使用不需要写出 `Ref`。
- `Ref<T>()` 是**空句柄**，不是工厂：它不会创建控件，`ZRow` / `ZCol` 会忽略它，直接 `->` 访问会得到空指针。普通界面不需要用它。
- 只有“类成员先声明、之后再赋值”或“明确需要可空引用”才用默认空 `Ref`；即使是这种场景，也建议优先用 `std::shared_ptr<T>` + 成员初始化。
- 不想用 `Ref` 的链式糖时，DSL 容器也直接接受 `shared_ptr`，事件改回核心 `Connect` 即可：

```cpp
auto nameBox = std::make_shared<TextBox>();
nameBox->SetPlaceholder(L"在这里输入...");

auto root = ZCol(
    ZRow(ZLbl(L"你的名字："), nameBox).spacing(12)
);

nameBox->Connect(nameBox->TextChanged, [](const std::wstring&) {});
```

- 类成员示例（不推荐把空 Ref 当普通构造）：

```cpp
dsl::Ref<Label> status_;          // 空句柄，等待赋值
status_ = dsl::ZLbl(L"就绪");     // 赋值后才指向真实控件
```

---

# 事件绑定

- DSL 推荐语法是信号成员指针：`.on<&Button::Clicked>(...)`、`.on<&ToggleSwitch::Toggled>(...)`。
- 也可以直接用核心信号槽：`btn->Connect(btn->Clicked, ...)`。
- 不存在 `Button::OnClicked`，也不存在链式 `.On(...)`。`Button::Clicked` 只在 `.on<&Button::Clicked>` 这种成员指针位置合法。

---

# `WindowApp` 的两种写法

直接链到 `.run()`：

```cpp
return ZApp()
    .title(L"ZufyUI DSL 示例")
    .size(760, 520)
    .root(ZCol(ZLbl(L"你好")))
    .run();
```

需要保存 builder 时，先构造再分步调用：

```cpp
WindowApp app = ZApp();
app.title(L"ZufyUI DSL 示例");
app.size(760, 520);
app.root(ZCol(ZLbl(L"你好")));
return app.run();
```

不要写 `auto app = ZApp().title(...)`：链式方法返回 `WindowApp&`，而 `WindowApp` 拷贝构造被删除，所以这条会编译失败。`WindowApp` 可移动但不可拷贝；直接链到 `.run()`，或先 `WindowApp app = ZApp();` 是正确写法。

---

# 常见错误对照

| 容易写成 | 正确写法 | 原因 |
|---|---|---|
| `ZufyUI::Dsl` | `ZufyUI::dsl` | 命名空间是小写 `dsl` |
| `Col(...)` / `Row(...)` | `ZCol(...)` / `ZRow(...)` | 短工厂统一 `Z` 前缀 |
| `Ref<TextBox>()` | `ZTxt()` | 默认 Ref 是空句柄，不是工厂 |
| `SetPlaceholderText(...)` | `SetPlaceholder(...)` / `.placeholder(...)` | 实际 API 名不同 |
| `ToggleSwitch(L"开关")` | `ZToggle(true)` + 旁边 `ZLbl` | `ZToggle` 只接收 bool，不带标签 |
| `Button::OnClicked` / `.On(...)` | `.on<&Button::Clicked>(...)` 或 `Connect` | ZufyUI 使用信号槽 |
| `auto app = ZApp().title(...)` | 直接链 `.run()`，或 `WindowApp app = ZApp()` | 链式返回左值引用，拷贝被删除 |
| `ZApp().root(Col(...))` | `ZApp().root(ZCol(...))` | root 需要 `Ref<Layout>`，短工厂是 `ZCol` |

> 同时 `using namespace ZufyUI;` 和 `using namespace ZufyUI::dsl;` 是允许的：短工厂都有 `Z` 前缀，不会和类名冲突。

---

# API 摘要

```cpp
// 头文件：ZufyUIDsl.h（可选，零侵入；不改任何现有控件）
namespace ZufyUI::dsl {
template<class T> class Ref {                      // 包装 shared_ptr<T>
    T* operator->() const;   std::shared_ptr<T> shared() const;
    operator std::shared_ptr<T>() const;           // 兼容 AddChild/SetContent
    template<class C, class R, class...A0, class...A>
    Ref& with(R(C::*fn)(A0...), A&&... a);         // 通用 setter 转发（含继承来的 setter）
    template<class F> Ref& apply(F&& f);           // 逃生口：多步/条件逻辑用 lambda
    template<class Sig, class F> Ref& on(Sig& sig, F&& f);
    template<auto SigMem, class F> Ref& on(F&& f);
    template<class...C> Ref& add(C&&... c);        // 容器加子（按容器真实接口分派）
    Ref& cell(int row, int col, child, int rowSpan=1, int colSpan=1);   // GridLayout 专用
    Ref& width(float); Ref& height(float); Ref& size(float,float); Ref& margin(Thickness);
    Ref& minWidth(float); Ref& minHeight(float); Ref& maxWidth(float); Ref& maxHeight(float);
    Ref& minSize(float,float); Ref& maxSize(float,float);
    Ref& weight(float h,float v); Ref& hWeight(float); Ref& vWeight(float);
    Ref& fill(bool w=true,bool h=true); Ref& visible(bool=true); Ref& enabled(bool=true);
    Ref& tooltip(const std::wstring&); Ref& cache(bool=true); Ref& bleed(float);
    Ref& clipRect(const Rect&); Ref& noClip(); Ref& cursor(HCURSOR);
    Ref& dropTarget(bool=true); Ref& contextMenuEnabled(bool=true); Ref& accessible(const std::wstring&);
    // SFINAE 门控糖：仅当该控件有对应方法时才存在
    Ref& spacing(float); Ref& spacing(float,float); Ref& padding(const Thickness&);
    Ref& background(Color); Ref& textColor(Color); Ref& align(Alignment, Alignment);
    Ref& text(const std::wstring&); Ref& checked(bool=true); Ref& value(float);
    Ref& placeholder(const std::wstring&); Ref& image(std::shared_ptr<Image>); Ref& imageFit(bool=true);
    Ref& items({...}); Ref& rows(int); Ref& cols(int); Ref& header(int, const std::wstring&);
    Ref& cell(int row, int col, const std::wstring&);   // TableView 单元格
    Ref& root(const std::wstring&); Ref& separator(); Ref& submenu(const std::wstring&, Menu);
};
template<class T, class...A> Ref<T> ZMake(A&&... a);          // 通用工厂
template<class T> Ref<T> ZWrap(std::shared_ptr<T> p);         // 把已有 shared_ptr 接进链
Ref<ColumnBox> ZCol(children...);   Ref<RowBox> ZRow(...);
Ref<GridLayout> ZGrid(children...);                          // 也接受 ZCell(row,col,child)
CellSpec ZCell(int row, int col, child, int rowSpan=1, int colSpan=1);
using Align = GridLayout::Alignment;                        // 供 Ref::align 使用
// 短工厂统一 Z 前缀：ZLbl ZBtn ZTxt ZEdit ZCombo ZCheck ZRadio ZToggle
//   ZSlider ZNum ZProgress ZRing ZScroll ZSplit ZTabs ZList ZTable ZTree
//   ZBar ZLine ZPie ZCard ZExpander ZPages ZPage ZMenu ZSettings
//   ZMenuBar ZStatusBar ZRadioGroup ZScrollBar ZGlyph
// 因此与类同名也不会冲突；不需要额外别名。
class WindowApp {                                  // dsl::ZApp()
    WindowApp& size(int,int);   WindowApp& title(const std::wstring&);
    WindowApp& resizable(bool=true);
    WindowApp& backdrop(Backdrop, DWORD tint=0);   WindowApp& hidden(bool=true);
    WindowApp& minSize(int,int);   WindowApp& position(int,int);   WindowApp& frameRateLimit(int);
    WindowApp& theme(const Theme&);   WindowApp& useAppTheme(bool=true);
    WindowApp& dropTarget(bool=true);   WindowApp& titleBarVisible(bool=true);
    WindowApp& showTitleText(bool=true);   WindowApp& menuBarInTitleBar(bool=true);
    WindowApp& icon(HICON, HICON);
    WindowApp& root(Ref<Layout>);   WindowApp& titleBar(Ref<T>);   WindowApp& menuBar(Ref<T>);
    WindowApp& statusBar(Ref<T>);
    template<auto SigMem, class F> WindowApp& on(F&& f);      // 如 on<&Window::Closed>
    Window& window();   int run();                 // run(): Create → 应用配置 → Show() → Run()
};
WindowApp ZApp();
}
```
- 用法：`using namespace ZufyUI::dsl;` 后 `ZRow(ZBtn(L"OK").size(100,36).on<&Button::Clicked>([]{...}), ...)`。所有短工厂统一 `Z` 前缀，因此与 `using namespace ZufyUI;` 同时用时也不会和类名冲突。
- **容器 `add()` 按真实接口分派**：`ColumnBox`/`RowBox`/`Label` → `AddChild`；`PageHost` → `AddPage`（非 `Page` 实参会被跳过）；`GridLayout` 需要坐标，用 `.cell(row,col,child[,rowSpan,colSpan])` 或 `dsl::ZCell(...)`。空元素（`nullptr` / 空 `Ref`）一律被忽略，不会解引用空指针。
- **ZGrid 坐标**：`ZGrid(ZCell(1,2,ZLbl(L"x")), ZCell(0,0,btn,1,2))` 显式定位；也仍接受**裸子元素**（沿用旧行为，按出现顺序排 `(i,0)`，现有代码不受影响）。
- **窗口构建器**：`dsl::ZApp()` → `WindowApp`（链式 `size/title/resizable/corner/backdrop/minSize/position/frameRateLimit/theme/useAppTheme/dropTarget/icon/titleBarVisible/showTitleText/menuBarInTitleBar/fullscreen/displayAffinity/root/titleBar/menuBar/statusBar/hidden`；信号用 `on<&Window::Closed>(...)`）。`root()` 接受**任意 `Layout` 子类**（`ZCol`/`ZRow`/`ZGrid` 都行），`titleBar/menuBar/statusBar` 可直接收 `Ref<T>`。
- **控件专属糖**（**SFINAE 门控**：仅当控件有该方法时才存在）：`text/checked/value/placeholder/padding(float 与 Thickness)/category/series/slice/item/menu/separator/submenu/items/rows/cols/header/cell/root(s)/background/textColor/spacing(f 与 h,v)/align/image/imageFit`；短工厂另有 `ZPage()`/`ZMenu()`/`ZSettings()`/`ZRadioGroup()`/`ZScrollBar()`/`ZGlyph()`。

###block_red_start
**易错**

- `with(&T::Setter, args...)` 传**成员函数指针**；setter 重载需 `static_cast<...>(&T::SetX)` 消歧。**带默认参数的函数不能直接用于 `with`**（成员指针含全部形参 → “参数太少”）；这类函数自 **v1.22.0** 起已拆成**无默认参数的重载**（如 `TreeView::SetCheckable(bool)` / `SetCheckableShallow(bool)`，`ListView::AddItem(text)` / `AddItemWidget(shared_ptr<Label>)`，`RadioGroup::AddItem` / `AddItemSelected`，`Menu::AddCheckItem` / `AddCheckItemCb` / `AddCheckItemRadio`）。
- 不宜用 `with` 表达的（多步、条件、需要迭代）用 `apply(lambda)`，避免链断掉。普通类型转换告警也顺手消掉：`.with(&TextBox::SetWidth, 220)` 传 `int` 会报 `C4244`，直接用 `.width(220.0f)`。
- `Window::Create` **不显示窗口**（何时显示由应用决定），所以 `WindowApp::run()` 内部会补 `Show()`；要隐藏启动就调 `.hidden()`。`WindowApp` 可移动、不可拷贝。`Window::Run()` 返回 `void`；`Window` 无公开 `SetContent`，根内容走 `root(...)`。
- `Image` 不是 `UIElement`（是资源对象），所以没有 `Ref<Image>` 工厂 —— 用 `Label` 上的 `.image(Image::FromFile(...)).imageFit(true)`。
- `Ref<T>()` 是空句柄，不是工厂；它不会自动变成控件，容器会忽略。普通 UI 用 `ZTxt()` / `ZLbl()` / `ZBtn()` / `ZMake<T>()`。
- 事件绑定用 `.on<&Button::Clicked>(...)` 或核心 `Connect`；不存在 `OnClicked` / `OnToggled` / `.On(...)`。
- `auto app = ZApp().title(...)` 会因拷贝构造被删除而失败；直接链到 `.run()`，或先 `WindowApp app = ZApp();` 再分步调用。
- 命名空间是小写 `ZufyUI::dsl`，短工厂是 `ZCol` / `ZRow` / `ZLbl` / `ZBtn` / `ZTxt`；不是 `ZufyUI::Dsl` / `Col` / `Row`。
###block_red_end

---

# 无障碍（UIA）

###block_green_start
**推荐**

- 每个可交互控件设可访问名和稳定 automation id；动作前框架会复查可见、启用与生命周期。
###block_green_end

###block_orange_start
**警告**

- Window 只能在 STA UI 线程创建；`ProviderOptions_UseComThreading` 使外部 STA/MTA 客户端调用经 COM 封送回该 STA。嵌套消息循环重入仍发生在同一 UI 线程，不得把 provider 改成依赖任意 RPC 线程直接访问 UIElement。
###block_orange_end

- UI Automation 提供程序实现在核心 `core/WindowAccessibility.inl`；元素侧 API 见「元素基类」。
- 窗口侧：`SetAccessibilityEnabled(bool)`（默认开）、`FocusElement`、`GetFocused/Hovered/PressedElement`。

###block_red_start
**易错**

- 库**不存历史、不读写文件**，提供程序只反映当前帧。`WM_GETOBJECT` 仅在开启时处理。
###block_red_end

---

# FrameStats 性能快照（v2.3.2）

```cpp
const detail::FrameStats& DebugStats() const;
std::wstring detail::DumpFrameStats(Window*);

struct detail::FrameStats {
    unsigned long long frame;
    double deltaTimeMs, frameIntervalMs, advanceMs;
    double renderMs, cacheMs, composeMs, presentMs, frameMs;
    int elementCount, visibleCount, pendingRepaint, activeAnims;
};
```
- `deltaTimeMs` 是钳制后的动画步长；`frameIntervalMs` 是相邻 `AdvanceFrame` 的未钳制墙钟间隔。
- `advanceMs` 为布局/动画/收集，`cacheMs` 为缓存预通道，`composeMs` 为交换链目标 `BeginDraw → EndDraw`，`presentMs` 包含阻塞等待，`frameMs` 为整次 `RenderFrame` 墙钟。
- 兼容字段 `renderMs = cacheMs + composeMs`，不再包含 Present 等待；所有计数都是当前帧快照，`visibleCount` 不跨帧累计。
- `DumpFrameStats()` 输出 `interval / dt / advance / render / cache / compose / present / frameWall` 与元素计数。

---

# 调试 / 自动化通道

###block_green_start
**推荐**

- 需要外部检查时显式 `SetDebugEnabled(true)`；日志走统一 Error/日志信号，不要静默失败。
###block_green_end

###block_orange_start
**警告**

- 调试通道默认关闭且不做文件 IO；不要把它当作生产遥测或安全边界。
###block_orange_end

```cpp
inline void SetDebugEnabled(bool);   inline bool IsDebugEnabled();
```
- 默认**关闭**；开启后目标窗口处理 `WM_COPYDATA`（`dwData` = 命令号，回包 `0x5A554631`）。
- 命令集（1..23）：

| 命令 | 作用 | 命令 | 作用 |
|---|---|---|---|
| 1 | Ping | 12 | ClearHighlight |
| 2 | ListWindows | 13 | GetErrors（统一日志 E/W/I/D，≤500） |
| 3 | GetFrameStats | 14 | ClearErrors |
| 4 | GetElementTree | 15/16/17 | TopN 重绘/布局/缓存（`all`=全部） |
| 5 | ForceRepaint | 18 | TopN 绘制 |
| 6 | SetElementText("id\ttext") | 19 | ResetCounters |
| 7 | InvokeElement | 20 | SetVisible("id\t0/1") |
| 8 | FocusElement | 21 | SetMargin("id\tx\ty") |
| 9 | GetElementInfo | 22 | SetHighlightColor("RRGGBB") |
| 10 | GetElementAt("x,y" 屏幕→AutomationId) | — | — |
| 11 | Highlight(id) | 23 | GetTheme（主题名 + 各 Role 的 AARRGGBB） |

- 统一日志：`detail::Log(level, tag, msg)`、`LogWarning/LogInfo/DebugLog`、`RecordError`（→ E 级并触发 `UIZSignals::Error`）。

###block_red_start
**易错**

- 调试器侧发命令要带超时（`SendMessageTimeout`，不加 `SMTO_BLOCK`），否则目标忙时会卡死调试器。`ZUFYUI_DEBUG` 是**编译期**开关（日志），`SetDebugEnabled` 是**运行期**开关（通道/统计）——两套语义别混。
###block_red_end

---

# 附加信息

---

# 版本变化摘录

> 只列**对你写代码有影响**的显著变化。

- **v2.3.0**：数据控件用户编辑统一使用独立 Flyout（双击 / F2 / Enter 可配），内置 Text/Number/Choice/Boolean，也支持完全自定义 Flyout 内容与 Flyout 配置；ListView 支持任意 `UIElement` 行内容、按钮模式、懒加载 provider 与交互命中。另并入渲染线程收口、消息循环错误处理和跨线程异常边界修复。
- **v2.2.0**：纯重构模块化版本，不新增业务控件、不改公共 API 或默认 Fluent 外观。实现拆入 `src/include/ZufyUI/<模块>/`，旧聚合头保持兼容；新增 CMake `ZufyUI::*` 目标、可选 C++20 named modules、5-TU 链接测试、依赖图门禁与编译基准。聚焦包含只需引入实际使用的模块头。
- **v2.1.2**：纯文档导航版本；工程目录与全部脚本说明独立成“工程”文档页，与 README、更新日志同级；API 与运行库行为无变化。
- **v2.1.1**：工程化整理与稳定性版本。公共头统一迁入 `src/include/`（包含路径改为加入该目录）；`src/tests/` 拆为共享 PCH/harness + 8 个模块测试 EXE，`tools/run_tests.ps1` 支持增量缓存、并行运行与独立日志；`src/build/demo`、`debugger`、`obj`、`tests` 与 `temp/test-cache` 分离。`IDataObject::SetData` 在 `fRelease=TRUE` 的失败路径释放 `STGMEDIUM` 的边界修复参考自 **whrct22（gitee）** 的社区分支 commit `dbd351c`（<https://gitee.com/whrct22/ZufyUI>）；公共 API 签名与行为保持兼容。
- **v1.15.0**：数据视图虚拟化（`SetItemCount` 等）+ 隐藏/筛选/可见序排序（源行号 vs 可见序两套坐标）；跨线程/锁语义收口；`ComboBox` 源索引 API；`TreeView::BeginUpdate/SetNodeText`。
- **v1.17.0**：**UIA 无障碍**（默认开）；**外部调试/自动化通道**（`SetDebugEnabled`，默认关，命令 1~22）；**布局拉伸权值**（`ColumnBox`/`RowBox`/`GridLayout` 按权值分配剩余空间）；**省略文本自动 ToolTip**（Label/Button）；`CaptionButton::Kind::Pin`；`TreeView` 节点 `bgColor`/`Get/SetScrollOffsetY`/`ScrollToNode`；`Window::DefaultBackdropColor` 默认纯白。
- **v1.18.0**：
  - 新增 `ZufyUICharts.h`：`ChartBase` / `BarChart` / `LineChart` / `PieChart`；`BarChart` 补全横向方向；`PieChart` 滚轮缩放。
  - 新增 `TextEdit` 多行编辑器 / 只读查看器；`TextRun`；基类新增 `AcceptsTab()`。
  - `UIElement::ReleaseDeviceResourcesRecursive()`；`PageHost` 隐藏页缓存**延迟释放**（约 1.2s）；`ScrollViewer::UseCache()=false`；`SetUseCache(false)` 立即释放位图。
  - 库层修复：`Snap` 的 DPI 上下文在 UI 线程也设置；`ZSignal::Fire` RAII 异常安全；`TextBox` shift+点击语义；`Slider` 0 宽 NaN 守卫；`ListView` 池宽度变化重测（`poolW_`）。
- **v1.19.0**：
  - 新增**拖放**（`ZufyUIDragDrop.h`）：`Window::BeginDrag` + `DragDataBuilder`；元素 `SetDropTargetEnabled`/`OnDragEnter/Over/Leave/Drop` + 信号；`Label`/`Button`/`TextBox`/`TextEdit`/`ComboBox` 支持拖入/拖出；跨应用文件拖出。
  - 新增 `Expander`（可折叠卡片：smoothstep 缓动 + 箭头旋转 + 标题悬停高亮）、`SettingsList`（设置行列表）；图片展示用 `Label::SetImage` + `SetImageFit`（等比缩放至完整可见）。
  - `ComboBox` 下拉箭头改为随展开旋转的 chevron。
  - 文本拖动为**移动**语义：源端先删原选区再按落点插入（同控件用私有格式去重）。
- **v1.19.1**：
  - `TextEdit` 撤销/重做改为**标准方案**（栈顶=当前态）：撤销/重做都**还原当时的选区与光标**；Backspace/Delete/输入/粘贴各一步；拖放插入/移动均可撤销、可重做。
  - `ScrollViewer`：内容改按**视口宽度**测量（修复 FillWidth/换行内容期望宽度无穷大导致的“卡片被裁剪”与滚动范围错乱）；内容**两遍测量**（出现竖滚动条后按变窄宽度重量）；**尊重内容元素自身的 `margin`**；裁剪四周留 **1px 出血**，避免内容边缘边框被切掉一半。
  - 拖放落点光标在目标**未聚焦**时也显示；拖动期间**保留源选区**并在落点显示预览光标；落点落在原选区内 → 不变更。
  - `Expander`：标题条悬停高亮（不再遮挡卡片边框）、箭头随折叠缓动旋转、`SetIcon` 标题图标。
  - 整窗拖放：`Window::SetDropTargetEnabled` + 窗口级 `DragEnter/DragOver/DragLeave/Drop`。
  - 图片展示并入 `Label`（新增 `SetImageFit`），移除独立的 `ImageView`。
- **v1.19.2**：
  - 新增顶部**菜单栏** `MenuBar`（VS 风格：点击弹 `Menu`；悬停仅高亮**不自动展开**；菜单打开期间条目**保持按下**、关闭复原；默认叠在自定义标题栏上、空白处放行以便拖动标题栏）。
  - 新增底部**状态栏** `StatusBar`（左右面板：可选图标 + 文本）。
  - `Window`：`SetMenuBar` / `SetStatusBar` / `SetMenuBarInTitleBar` / `SetShowTitleText`（标题文字与标题栏上的菜单**互斥**）。
  - `Menu` 新增 `onClosed` 回调；`MenuWindow::OnPopupClosed`。
- **v1.19.3**：
  - 新增**主题系统**（`ThemeRole` / `Theme` / `ThemeManager`；`Light/Dark/HighContrast`；窗口级 `SetTheme`；`UIZSignals::ThemeChanged/ThemeReapply`）——按角色统一配色；切页/切标签自动重套可见子树。
  - **跟随系统**：读注册表深/浅色 + 系统强调色，处理 `WM_SETTINGCHANGE`/`WM_THEMECHANGED`/`WM_DWMCOLORIZATIONCOLORCHANGED`/`WM_SYSCOLORCHANGE`；`ThemeManager::SetFollowSystem(bool)`。
  - **实例显式色优先**：控件被显式 `Set*Color` 后标记“用户设色”，主题不再覆盖；ListView 单项 / TableView 单格与富格 / TreeView 单元格 / 表头 / 交叉行 / Tab 选中与悬停 / 单选框 / NumberBox 悬停 / CheckBox 悬停等全部接入主题。
  - `Backdrop` 令牌（窗口基色白/黑）；窗口周边（标题栏三件套）跟随**系统**主题；`ThemeManager::Map` 色差重映射。
  - 修复：`ThemeReapply` 连接未断开的 UAF；`SyncThemeBackdrop` 吞用户 tint；ListView/TableView/TreeView 主题覆盖单项色。
- **v1.19.4**：
  - 新增 **DSL**（`ZufyUIDsl.h`）：`Ref<T>`（`with/on/add` + 布局快捷）、`Make<T>`、`Col/Row/Grid` 与各控件短工厂——链式构造 / 组子树 / 连信号；demo 新增「DSL」页压测。
  - 修复：`CheckBox` 构造写死 `width_/height_` → 带标签时在 `RowBox/ColumnBox` 里被当**固定宽度**、**标签被裁**。
  - `ListView/TableView` 的 `RefreshChildren` 缓存判据改为**单一签名** `ChildrenSig()`（判据集中一处，防将来漏加）；与 `TreeView` 一致。
  - `ChartBase::MeasureOverride`：`fill` 但无约束/未设尺寸时回退 `420×260`（不再塌成 0）。
  - `Window::SetMinSize` 默认内容测量给 **600 DIP** 宽度下限；`pch.h` 的 `ZufyUI_DEBUG` 改为 `#ifdef _DEBUG`；`Theme::HighContrast` 语义色区分（不再全黄）。
- **v1.19.5**：
  - DSL 增强：`dsl::App()` / `WindowApp` 窗口构建器（链式配置 + `run()`）；`Page()/Menu()/Settings()` 短工厂；**SFINAE 门控**的控件专属糖（`text/checked/value/placeholder/padding/category/series/slice/item/menu`）。
  - demo「DSL」页用上糖与图表组合（`Pie().slice(...)`、`Bar().category(...).series(...)`、`Progress().value(...)`）。
- **v1.19.6**：
  - 修复：`ListView` 按钮模式下勾选框**命中位置少偏移 4px**（与绘制/子元素左边界对齐）。
  - 修复：`Label::MeasureOverride` 的 Wrap 分支**漏算内联子控件宽度**（带 `AddChild` 的换行 Label 文本会挤压/溢出）。
  - 文档：版本号改为**单一来源**（`API.md`/`README.md` 顶部引用 `ZufyUI.h` 宏，生成器 `mdapi2html.py` 注入 `2.6.0`）；清理过时项（`ImageView` 默认值行、`Sort`→`SortItems`、`Menu::onClosed`、图表 fill 说明、README 菜单 `+90MB` 历史条目）；`mdapi2html.py` 修正 `--theme auto` 语义与 `c++` 类语言名正则。
- **v1.19.7**：
  - 修复：`ChartBase` 横/纵滚动条占位写反（`viewW` 用竖条、`viewH` 用横条）→ 最右/最底滚不到；`NumberBox` 滚轮焦点判断（焦点在内部 `TextBox`）；`lastActiveAnimElements_` 悬垂（析构时从动画集合擦除，防随机崩溃）；`Menu::ShowAt` 非 `shared_ptr` 时抛 `bad_weak_ptr`；`ChildrenSig` 缺 `EnsureView`；`TreeView::SetDefaultExpandDepth` 对 `AddRoot`/`AddChild` 不生效。
  - 修复：`ColumnBox`/`RowBox` spacing 按“参与布局的子元素数”算；`GridLayout` 行列数过滤不可见元素；`Label` 换行漏算子控件宽度 / 多算一个间距；`ListView`/`TableView` 释放 Label 前清 `childrenView_`、补释放池化/富项/单元格 Label；`Window::defaultIMC_` 改 `ImmAssociateContext`；`DragData::GetFiles` 缓冲 `len+1`；`TextEdit` 清选区补发 `SelectionChanged`；`MessageBox` 默认标题本地化。
  - 新增 `TODO.md`（合并原 `FEATURE_PLAN.md`/`OPTIMIZATION_PLAN.md`，唯一权威待办清单）。
- **v1.20.0**：
  - **DSL**：`root()` 改为接受**任意 `Layout` 子类**（原先只有 `Col` 有专门重载，`Row`/`Grid` 会因「`Ref` → `shared_ptr<Layout>` 需要**两次用户定义转换**」而编译失败）；`titleBar/menuBar/statusBar` 同样可直接收 `Ref<T>`。
  - **DSL**：`add()` 按容器的真实接口分派（`ColumnBox`/`RowBox`/`Label` → `AddChild`；`PageHost` → `AddPage`，非 `Page` 实参跳过；`GridLayout` 改走坐标 API）。新增 `dsl::Cell(row,col,child[,rowSpan,colSpan])` 与 `Ref::cell`、`apply()` 逃生口、`Wrap()`。
  - **DSL**：补齐快捷——尺寸上下限（`minWidth/minHeight/maxWidth/maxHeight/minSize/maxSize`）、拉伸权重（`weight/hWeight/vWeight`）、`cache/bleed/clipRect/noClip/cursor/dropTarget/contextMenuEnabled/accessible`、`spacing`（`Col`/`Row` 单参、`GridLayout` 双参）、`padding(Thickness)`、`background/textColor`、`align`（GridLayout）；控件糖新增 `image/imageFit/items/rows/cols/header/cell/root(s)/separator/submenu`；工厂新增 `RadioGroup()/ScrollBar()/Glyph()`（`Image` 是资源对象而非 `UIElement`，故不做工厂，走 `Label::SetImage` 糖）。
  - **DSL**：`WindowApp::run()` **补上 `Show()`**——`Window::Create` 本身不显示窗口，原实现会跑一个**没有窗口的消息循环**（表现为卡死）；新增 `hidden/minSize/position/frameRateLimit/theme/useAppTheme/dropTarget/icon/titleBarVisible/showTitleText/menuBarInTitleBar` 与窗口信号 `on<&Window::Closed>`（`Window` 的信号是裸成员、没有 `Connect`）；`WindowApp` 改为**可移动**（内部改持 `unique_ptr<Window>`，因为 `Window` 自身既不可拷贝也不可移动）。
  - **修复**：`ColumnBox`/`RowBox`/`GridLayout::AddChild` 补**空值守卫**——DSL 的 variadic 转发可能送来 `nullptr`，原实现会解引用空指针。
  - **修复**：`ZufyUIWindowTool.h` **自身不完整**——它用到 `Label`/`Button`/`ColumnBox::AddChild` 却未 include `ZufyUIWidgets.h`，一直依赖调用方先包含（`pch.h` 恰好是这个顺序）；已补上，该头现在可单独包含。
  - **工程**：新增 `tools/build.ps1`（一键：**构建前自动补 BOM** → 杀占用进程 → 构建 demo + `ZufyUIDebugger` → 跑自检）、`tools/ensure_bom.ps1`（只对「含非 ASCII 且缺 BOM」的 C++ 源文件补 BOM，顺带挡下 GBK 误解析导致的 `C2143/C2259/C2888/C4819`）、`tests/zufyui_tests.cpp` + `tools/run_tests.ps1`（47 项编译期/运行期断言，不创建窗口，可在命令行 / CI 直接跑）。
- **v1.21.0**：
  - **修复**：`Card` 悬停**闪出蓝色边框**——主题套用器给卡片设了 `SetHoverBorderColor(Accent)`，而卡片本没有这个行为；已移除（悬停仍改背景色）。
  - **修复**：`ProgressBar` **拉伸后内填充圆角与外框对不上**——轨道、裁剪几何、边框三处用的仍是成员 `height_`（初始高度），只有填充用了实际高度；三处统一为 `arrangedRect_.height / 2`。
  - **修复**：`Button` 文案**有空间却被省略号裁掉**——`MeasureOverride` 直接返回恒定 `width_`（构造时 `DefaultWidth=120`）；改为按文案撑开（`max(width_, 文案宽 + 2*padding)`），新增 `Button::AutoSizeToText`（静态，默认 `true`）与 `SetAutoSizeToText(false)`。**这是布局行为变更**。
  - **新增**：`ToggleSwitch` 改**时长驱动 ease-in-out** 缓动（`DefaultAnimationDuration=0.25s`，到点精确结束）；修鼠标点击/键盘路径绕过 `SetOn` 导致动画不启动（表现为"瞬间开关"）。
  - **新增**：`ProgressBar` 数值**缓动**（`DefaultValueAnimDuration=0.22s`，填充条与百分比文字同步）；同版本修 `ProgressBar` 悬停/数值在长空闲后一帧跳到位的观感问题（动画一律时长驱动）。
  - **新增**：`SplitView` **折叠**能力——拖到边缘阈值内先出"即将折叠"覆盖层（半透明强调色 + 方向箭头，alpha 渐入渐出，**不改内容**），松手才折叠（尺寸带缓动到 0）；折叠后该侧显示小按钮（画在内容**之上**，圆角浅灰 + 指向展开方向的箭头 + 悬停缓动），点击后带缓动展开到最小极限值；`SetCollapseEnabled(false)` 可整体关闭。公开 API：`SetCollapseEnabled/IsCollapseEnabled/SetCollapseThreshold/CollapseFirst/CollapseSecond/Expand/IsFirstCollapsed/IsSecondCollapsed/GetCollapsedSide/IsCollapsing/GetCollapseProgress/SetExpandButtonColors/SetExpandButtonSize` + 信号 `CollapsedChanged(int)`。
  - **新增**：`detail::EaseOutCubic` / `detail::EaseInOutCubic`（时长驱动缓动，库内动画统一口径）。
  - **新增**：`ThemeRole::Shadow`（**追加在枚举末尾**，避免改动既有枚举值）+ 浅色/深色/高对比度取值；`UIElement::DefaultShadowColor`/`SetDefaultShadowColor`；`Window::SetBackdrop(Backdrop)` 跟随主题（带 `tint` 的重载表示锁定）+ `ApplyThemeToBackdropParams` 钩子。
  - **修复**：`PieChart` Ctrl+滚轮**缩放无效**——`PieChart` 自己的 `zoom_` 遮蔽了 `ChartBase::zoom_`（委派基类只改基类那份）；现由饼图自己处理 Ctrl 并走 `SetZoom`。语义明确为 **Ctrl+滚轮 = 缩放 / 普通滚轮 = 只平移**。
  - **修复**：图表滚轮平移"画面不动"——平移路径缺 `SyncScrollPositions()`（只改了 `scrollX_/scrollY_`，未重算 `baseX_/baseY_`）。
  - **修复**：`ColumnBox` 会把**没有显式宽度的子元素**按可用宽度摆（横向不吃拉伸权值）→ 文档补充"想让卡片按内容收窄要放进 `Row`"；`SettingsList` 被放进 `Card` 自带 `GridLayout`（自动列给 `FLT_MAX`）时会退化成 0 宽 → 文档补充正确用法（`SetLayout(Col(...))` + `SetFillWidth(true)`）。
  - **工程**：`tests/zufyui_tests.cpp` 62 → **85** 项断言（新增本批修复的回归断言：按钮自动撑宽/可关闭、Label 宽度跟随文本、进度条与开关缓动收敛、SplitView 折叠与展开到最小状态）。
- **v1.22.0**（**含破坏性 API 变更**）：
  - **修复**：`MessageBox`（及一切模态框）**首次点击穿透到后面的主窗口**——模态若在 `Window::OnMouseUp` 的槽里弹出，该函数末尾的 `ReleaseCapture()` 要等模态循环结束才执行 → 整段模态期间主窗口仍持 `SetCapture`，系统把鼠标消息优先给捕获窗口；`Window::RunModal` 现于进入循环前 `if (GetCapture()) ReleaseCapture();`。
  - **修复**：`ScrollViewer` **滚动链**——滚到顶/底后不再吞掉滚轮（该方向不能再滚则返回 `false` 沿父链冒泡），外层页面可继续滚动。
  - **修复**：`SplitView` **展开无缓动 + 小按钮跳侧**——旧 `Expand()` 在动画开始前就清掉折叠标志，而 `PaneLengths` 正靠它做插值 → 尺寸瞬跳；改用贯穿折叠/展开的 `collapseSide_`，动画收尾才清零；按钮位置/箭头也按其判断。
  - **破坏性 · P0-1**：**带默认参数的成员函数拆成无默认参数的重载**（让 `.with()` 可用）：`TreeView::SetCheckable(bool)` + `SetCheckableShallow(bool)`；`SetNodeCheckable(node,bool)` + `SetNodeCheckableRecursive`；`SetNodeEnabled(node,bool)` + `SetNodeEnabledRecursive`；`SetNodeCheckState(node,state)` + `SetNodeCheckStateFull(...,updateChildren,updateParent)`；`ListView::AddItem(text)` 与富项 **`AddItemWidget(shared_ptr<Label>)`**（原名弃用）；`RadioGroup::AddItem` / **`AddItemSelected`** / `AddButton` / **`AddButtonSelected`**；`Menu::AddCheckItem(text,checked)` / **`AddCheckItemCb`** / **`AddCheckItemRadio`**。
  - **新增 · P0-2**：同名 dsl 工厂的**无歧义别名** `make_slider/make_card/make_page/make_menu/make_menu_bar/make_status_bar/make_radio_group/make_scroll_bar/make_expander`（避开 `using namespace` 同时命中两类时的 C2872）。
  - **新增 · P1-2**：`Page::SetScrollableContent(content)`——一行把整页内容套进 `ScrollViewer` + 边距。
  - **新增 · P1-4**：`ThemeManager::RegisterHook` / `RegisterSubtreeApplier` 返回 **RAII `HookHandle`**（析构自动断开）；库内部固定钩子改用 `RegisterHookPermanent` / `RegisterSubtreeApplierPermanent`。
  - **文档 · P3**：新增 `docs/pitfalls.md`（易错点总表）；`AGENTS.md` 增补「链式构造 / API 约定」。
- **v1.22.1**：
  - **修复（布局）**：`RowBox` / `ColumnBox` 的 `ArrangeOverride` 里子元素 `base` **未先夹到 min/max** → 带 `SetMinWidth/Height` 的子元素会把多余空间错误地分给拉伸兄弟，导致整行/列**溢出容器**（典型：标签 `SetMinWidth` + 滑条 `SetFillWidth` → 滑条超长、越出卡片）。现 `base = clamp(base, min, max)` 后再算 leftover。
  - **行为**：`ColumnBox` / `RowBox` / `GridLayout` **不再“缩小”内容**——空间不足即**溢出**，交由外层 `ScrollViewer` 滚动（桌面 UI 不压缩内容）。`GridLayout` 移除了行高/列宽不足时的等比压缩。
  - **修复（对齐）**：`GridLayout` 的 `SetHorizontalAlignment/SetVerticalAlignment` 此前因判据 `colStretchWeights.empty()` 恒为空而**永不生效**；改为判“全为 0”，`Center/End` 现在生效（仅在无列/行拉伸权值时）。
  - **修复（文本/IME）**：`TextBox` / `TextEdit` 合并 **UTF-16 代理对**（emoji/超 BMP）后整段插入；光标 `←/→`、`Backspace`、`Delete` 跨整对。**失焦时**控件清自身组合态，`Window` 统一取消 IME 组合（`ResetImeState()`）——程序/控件两侧输入法状态一起复位。`TextBox::SetImeEnabled(false)` 也清组合态。
  - **修复（无障碍）**：`GetAutomationIdOrAuto()` 自动编号改为**每窗口**计数（`Window::NextAccessibleAutoId()`），多窗口/多根不再撞号；`ElementProviderFromPoint` **先子后父**下潜到最深命中后代（Label 内嵌控件也能拿到）。
  - **修复**：数据视图 ListView/TableView/TreeView 的项/单元格摆放 `bleedY` 由固定 `3.0f` 改为读元素自身 `GetBleed()`（阴影/出血不再被切）；`indicatorY_` 初始化改为 `-1`，首帧选中指示条直接就位。
  - **修复（外观）**：焦点框颜色改用 `ThemeRole::FocusRing`、圆角改用 `Theme::cornerRadius`（原硬编码蓝 + 固定 4）；`WM_NCHITTEST` 里自定义标题栏按钮**优先于缩放边框**（最大化按钮角落不再被 `HTTOPRIGHT` 抢走 → Win11 Snap Layouts 可弹）。
  - **工程**：`pch.h` 不再包含本库头（改库头不再整份重建 PCH）；新增 `UIElement::MarkUserColor()` 统一 40+ 处“用户设色”标记；删除死代码 `ListView::FindEnabledFrom`。
  - **文档**：`docs/pitfalls.md` / `AGENTS.md` 持续维护。
- **v1.23.0**：
  - **新增 · `ZufyUIHwndView.h`（`HwndView`）**：原生 HWND 内容宿主。主窗口是 NRB+DComp（子 HWND 不合成），故用**顶层 owned 弹窗**作宿主；`SetContentHwnd` 把外部窗口 `SetParent` 成宿主的 `WS_CHILD`（可跨进程）并显式显示。宿主移动时子窗口由系统一起走；裁剪 = 宿主客户区 + `SetWindowRgn`（元素矩形 ∩ 主窗口 ∩ 祖先 `GetClipRect`，含 `ScrollViewer` 视口）。支持 `SetObscured`、`SetOnBoundsChanged`、`SetFill*`。
  - **新增 · `Window` 外部视觉挂载**：`CreateExternalVisual()`（WinRT `ContainerVisual`，插根视觉最上层，供 WebView2 `put_RootVisualTarget`）、`SetExternalVisualBounds`（DIP→物理像素）、`RemoveExternalVisual`；`AddOverlaySync/RemoveOverlaySync/SyncOverlays`（浮窗统一同步）。
  - **性能**：浮窗同步改为**窗口级单点**（`WM_MOVE/WM_SIZE/WM_DPICHANGED` 立即同步 + 共享 16ms 兜底），去掉每实例定时器；缓存 DPI/客户区；跳过冗余 `SetWindowPos`、按变化带 `SWP_NOSIZE/NOMOVE`；demo 全色图静态部分缓存 DIB。
  - **修复 · `NumberBox`**：空文本错误态在文本恢复为**合法数值**时清除；`ResetToDefault` 在通知应用后强制清错误；步进/清除按钮改为**按下即触发**（不再用会变化的矩形二次判定，修复点 × 后仍红）。
  - **修复 · 数据视图填充**：`ListView`/`TableView`/`TreeView` 的 `MeasureOverride` 认 `SetFillWidth/SetFillHeight`（与图表一致），不再固定返回默认 200/400。
  - **demo**：新增「原生HWND」页（GDI 全色图 + Card/Grid/Column/ScrollViewer 多布局 + 进程外 `--outproc` 生产者窗口托管）。
- **v1.23.1**：
  - **修复（布局 / 命中）**：`PageHost::MeasureOverride` **测量所有页面**。此前 `PageHost` 只 `Arrange` 页面，而 `Page::Arrange` 仅在尺寸变化时补测 → 页面内元素由隐藏变可见（如选下拉后 `SetVisible(true)` 的 `Expander` 卡片）不会重测，新元素 `arrangedRect` 为 0（无边框、`HitTest` 点不到），直到窗口尺寸变化才恢复。未变脏的页面命中 `Measure` 缓存，不增加重复测量。
- **v1.23.2**：
  - **构建**：`ZufyUI.vcxproj` / `ZufyUIDebugger.vcxproj` 的 **Debug|Win32** / **Debug|x64** 补 `/bigobj`（Release 已有）；全量 Release/Debug 构建通过。
- **v1.23.3**：
  - **Button**：内部 `Label` 成为真正的子元素（富文本 `GetLabel()->AddChild` / `SetContent`）；新增右侧下拉区 `SplitClicked` / `SetSplitMenu` / `SetSplitButton`。
  - **修复（下拉菜单位置）**：`GetDpiScale()` 返回 96/144（不是 1.0/1.5）；旧乘法会把菜单送到屏幕右下角。除以 96 后菜单会落在按钮下方，demo 不再弹 MessageBox。
  - **修复**：`SetBackdrop(Acrylic/Mica)` 在未显式设 tint 时不再用不透明白盖住系统材质；`ListView::SetItemHeight` 夹到 ≥1px，Draw/命中不再除零。
  - **文档/清理**：`HwndView` 跨进程风险说明；`WM_ACTIVATE` 冗余判断、`<cstring>`、demo 空回调清理。
- **v1.24.0**（**含破坏性变更**）：
  - **信号生命周期**：`ConnectionState::alive` 改为原子；`Connection::disconnect` / 接收者析构会逻辑取消已排队的 `UIThread` / `NewThread` 任务；`Fire` 与信号析构并发明确为 UB。
  - **接收者上下文**：`UIElement` / `Window` 继承 `ConnectionOwner`，`elem->Connect(...)` / `Connect(elem, ...)` / `sig.connect(elem, ...)` 自动随接收者断开；新增自由 `Connect` 与 `ConnectWeak`。
  - **破坏性**：`ZSignal` 不可拷贝/移动；成员函数指针改用 `Connect(elem, sig, &Class::Method)` / `ConnectWeak`；`elem->Connect(sig, &Class::Method)` 不再支持。
  - **注意**：`Menu` / `MenuItem` / `Timer` 仍用 `signal.connect`，不自动断开；信号参数按左值传递。
- **v1.25.0**：
  - **新增 · `Drawer`**：左/右/上/下 × Overlay / Push / Permanent；圆角遮罩、面板圆角/边框/外侧阴影、Esc/点外部关闭。
  - **新增 · `Window::AddKeyHandler / RemoveKeyHandler`**：临时窗口级键处理器。
  - **改进**：`ScrollViewer` 裁剪出血跟随内容 `GetBleed()`；测试改名 `zufyui_tests`，新增信号专项与 Drawer 测试（213 项）。
- **v2.1.0**：按社区版八层计划吸收指令式能力：三阶段 `PaintOverride` 与位图/自定义 Brush、完整 Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、日期/颜色/搜索/标签/通知等通用控件、LogViewer/CodeEditor/HexView/JsonViewer 等专业控件、DrawSurface 与 VectorGeometry；新增 SystemTray/FormField/PathPicker/FileDropZone。私有组合控件 PropertyGrid、VirtualTreeGrid、Timeline、DiffViewer、CommandPalette、CommandBar 不进入官方 API，FileExplorer 延后为独立扩展。
- **v2.0.1**：新增单窗口/应用级 `DisplayAffinity` 截屏保护、应用级默认、实际应用状态与变更信号；新增可恢复样式、位置和标题栏状态的无边框显示器全屏，支持 DPI/显示器变化重新贴合与 F11 / Esc 演示。
- **v2.0.0**：新增资源 / 模板 / 状态三层 `StyleProvider` 与应用、窗口、元素、part 级联；内置 Fluent 基线及 Gallery、厂商渐变、紧凑示例；大表面默认 40% 透明并可全局/局部覆盖；Card 支持整卡交互、默认不缓存及 `Filled/Outer/OuterInner` 阴影；统一 Row/ComboBox/ScrollViewer 宽度约束、滚动条轴特判、滚轮后 Hover 刷新和逐帧指数平滑滚动。
- **v1.31.0**：`TableView` 新增精确单元格命中、无滚动恢复选择和滚动偏移读写；`Label::SetText` 显式失效缓存；`ComboBox` 的绘制、命中、动画和宽度限制共用最终弹层几何；菜单 Home/End 与行内方向键跳过不可用项。
- **v1.30.0**：右键菜单支持 `MenuItem::Type::Row` 横向行（2–6 列、Inline/IconTop、Equal/ContentFit、行内分隔与独立状态、图标/图片、快捷键和子菜单）；菜单栏位置恢复内容根 margin 契约。
- **v1.29.1**：修复 PageHost EaseOut 反向进度、动画期间命中变换和动画中删页索引；`OnPointerCancel` 已接入 `WM_CANCELMODE/WM_CAPTURECHANGED`（OLE 拖出豁免）；菜单等非标准窗口恢复 `Opening/Opened`。
- **v1.29.0**：指针/焦点/输入反馈（光标状态、拖动取消、TextBox 焦点样式/光标/密码眼睛、ComboBox 键盘、Slider 松手、数据视图/滚动条/Expander 指针）；窗口过渡动画 `SetTransitionDurations`/`PresentationState`/`DefaultWindowSetup`；菜单回调 `QueueToUIThread`、PageHost 反向导航；Expander/SettingsList/图表字体继承、MenuBar/Button/EnsureVisible 修正；API 文档乱码与第 8 章标题修复。
- **v1.28.0**：非阻塞 Present / 高刷新帧节拍（`SetNonBlockingPresent` / `SetDisplayFramePacing` / `GetDisplayRefreshHz`）；私有 `IDWriteFontCollection`；UIA 根/子 provider 统一断开、`WM_DESTROY` 清理 UIA 事件映射；菜单默认同步提示策略。
- **v1.27.3**：窗口弹出行为。`Placement`（居中 owner/屏幕）、`FollowOwner`、`MoveBounds`（owner 客户区/显示器工作区）、`CloseReason`、`RequestClose/ForceClose` 与关闭拦截信号；`SetMovable/SetCloseEnabled/SetCloseOnEscape`；自定义标题栏按钮随窗口策略同步；弹窗首帧预推进。
- **v1.27.2**：
  - 窗口裸指针/UIA 生命周期：`Window::ForgetElement` 统一注销焦点/按下/捕获/悬停/tooltip/待重绘/UIA provider；`SetParent` 脱离时提前注销，`UiaDisconnectProvider` 修复 CFG 崩溃。
  - `TreeView::SetStretchLastColumn`（默认开）末列补宽；SplitView 按钮方向/禁用态、全页面滑动切换与折叠钳制；TrayIcon v3/v4 点击回退；Drawer 关闭刷新；Card margin；密码框眼睛按钮；MessageBox 尺寸修复。
- **v1.27.1**：停用实验性独立渲染线程，保留 VBLANK 帧同步；右键菜单适配非 DWM chrome；修复菜单栏残留 hover、标题栏隐藏/切回原生标题栏后的菜单位置；resize 时同步提交新帧，避免布局更新但画面透明。
- **v1.27.0**：
  - **Windows 10 Acrylic**：Win10 在创建 HostBackdropBrush 前启用 `ACCENT_ENABLE_HOSTBACKDROP`，保留自定义模糊/色调/噪点链；不再把 Win11 专属 DWM 属性写到 Win10。
  - **DWM / Snap**：自定义边框在 Win10/Win11 都保留 `DwmExtendFrameIntoClientArea({1,1,1,1})`；`WM_SIZE`/`WM_WINDOWPOSCHANGED` 后重新挂 frame 状态，修复 Snap 丢边框/阴影。
  - **渲染驱动**：新增 `RenderDriver` / `SetRenderDriver()` / `GetActiveRenderDriver()` / `GetRenderDeviceName()`；demo 支持 `--warp` / `--gpu` 与首页重启切换。WARP 只改变应用内容渲染，DWM/Compositor 仍可能使用 GPU。
  - **破坏性**：删除公开圆角 API `WindowCorner`、`SetWindowCorner()`、`GetWindowCorner()` 与 DSL `corner()`；Win10 保持系统直角，Win11 跟随 DWM，自定义圆角需自行调用 Win32 DWM API。
  - **控件/演示**：标题栏三件套字形在 Win10 正确回退到 `Segoe MDL2 Assets`；最大化按钮随系统 Snap/还原状态刷新；拖动/缩放期间暂停 UI 动画更新。
- **v1.26.0**：
  - **布局**：Grid 显式宽高进入 cell 测量；Row/Column 有限主轴分配；Card/Page/ScrollViewer 空内容显式尺寸；Button 关闭 autoSize 也测量内容；Label 显式宽度参与 Wrap；ScrollViewer 不在 Arrange 重测。
  - **UIA**：provider 缓存/context 与 COM 回调线程同步，修复 CFG `FAST_FAIL_GUARD_ICALL_CHECK_FAILURE`。
  - **控件**：Expander 首次展开/折叠再展开/裁剪修复；ToggleSwitch 按住拖动切换；Slider 拖动跟手、点击/吸附缓动、`GetDisplayValue()`。

---

# 易错点总表

###block_red_start
**易错点总表**

- **颜色**：`Color` 分量是 [0,1]；整数用 `Color::FromArgb`。
- **尺寸/布局**：`SetWidth/Height` 是固定尺寸；`SetFill*` 是填满父轴；拉伸权值分配**剩余**空间（v1.17.0）；图表默认权值 0，`SetFill*` 在父级有约束时生效、无约束时回退 `420×260`（v1.19.4）。
- **窗口最小尺寸**：含长文本/图表的窗口建议显式 `SetMinSize`，否则会被内容测量结果撑大。
- **重绘**：`RequestRepaint()` 只标脏、**不排帧**；不要试图在标脏处强制出帧（会持续重渲染卡顿）。`InvalidateLayout()` 冒泡，`InvalidateLayoutSelf()` 不冒泡（池化/虚拟 rebind 用）。
- **缓存**：默认开；每帧内容变化/实例极多的控件 `SetUseCache(false)`；释放整棵子树用 `ReleaseDeviceResourcesRecursive()`。
- **文本**：`SetTextFast` 不重绘（池化专用）；`FontManager` 返回的 layout/format 共享只读，勿改；`GetFormat` 的共享 format 是 `ParagraphAlignment=CENTER`，多行自绘要自己设 `NEAR` 或走 `GetStyledLayout`。
- **信号**：`Fire` 快照遍历、可安全 disconnect；`Connection` 析构不断开；`DrawOverlay` 必须按窗口过滤；别用捕获自身 `shared_ptr` 的 lambda 连自己；`AddKeyHandler` 的 handler 是快照调用，移除不取消当前轮。
- **数据视图**：源行号 vs 可见序两套坐标；`SortItems` 重排并清多选，`SortView` 只改可见序；`parent` 是 `weak_ptr`；行背景用 `node->bgColor`；`SetFilter`/`SetViewComparator` 会保存 lambda；行高必须 >0。
- **多行编辑**：`AcceptsTab` 为真时 Tab 是缩进；富文本只读；换行宽度变化重建全部行 layout。
- **滚动条**：宿主用 `ShrunkWidthRatio` 预留槽位；空闲缩小是**惰性**的。
- **Drawer**：`SetContent` 是主内容、`SetPanel` 是抽屉面板；`SetPanelSize` 是外框且默认 16px padding 会扣内容；Permanent 下 `Close` 无效；Scrim 只在 Overlay+Modal 生效，`SetScrimOpacity(0)` 仍拦点击。
- **窗口周边**：`Window` 没有尺寸/DPI 变化信号；`StatusBar::AddPanel` 没有点击回调；任务栏 COM 失败静默，`FLASHW_CAPTION` 对自绘标题栏无效。
- **无障碍/调试**：角色决定暴露的 UIA Pattern；调试命令发送要带超时。
- **DSL（`ZufyUIDsl.h`，可选）**：`root()` 收任意 `Layout` 子类；`add()` 按容器真实接口分派（`GridLayout` 必须用 `.cell(row,col,child)` 或 `dsl::Cell(...)`）；空元素（`nullptr` / 空 `Ref`）一律被忽略；`with()` 只接成员函数指针，多步逻辑用 `apply(lambda)`；`WindowApp::run()` 会 `Show()`（`Window::Create` 不显示窗口），隐藏启动用 `.hidden()`。
###block_red_end

---

# 常见默认值速查

| 项 | 值 |
|---|---|
| 根布局 | `ColumnBox`，margin 20，spacing 10 |
| `Color` 默认 | `(0,0,0,1)` |
| `Button` 默认尺寸 | 120×36 |
| `ToggleSwitch` | 50×24 |
| `ScrollBar` 默认宽 / `ShrunkWidthRatio` | 8 / 0.30 |
| `TabView` 页签高 / 指示条高 | 34 / 2.5 |
| `Card` padding / 圆角 | 12 / 8 |
| `Page` padding | 10 |
| `ChartBase` 默认尺寸 / 调色板 | 420×260 / 8 色 |
| `PieChart` 默认尺寸 | 320×260 |
| `TextEdit` 默认字体 / 尺寸 / tab | Consolas 14 / 320×160 / 4 |
| `Expander` 标题高 / 圆角 | 66 / 8 |
| `Window::DefaultBackdropColor` | `0xFFFFFFFF`（纯白） |

---

# 内置信号索引

- 元素：`MouseEnter/MouseLeave/MouseMove/MouseDown/MouseUp/Focused/Blurred/KeyDown/KeyUp/Char`
- Button：`Clicked/Toggled`；TextBox：`TextChanged/ReturnPressed`；TextEdit：`TextChanged/CursorPositionChanged/SelectionChanged`
- ComboBox：`SelectionChanged/DropDownOpened/DropDownClosed`；CheckBox：`Toggled/StateChanged`
- RadioButton：`CheckedChanged/Clicked`；RadioGroup：`SelectionChanged`；ToggleSwitch：`Toggled`
- Slider：`ValueChanged/SliderReleased`；NumberBox：`ValueChanged/TextChanged`；ProgressBar：`ValueChanged`
- ScrollViewer：`ScrollChanged`；SplitView：`SplitChanged`；TabView：`SelectionChanged/TabCloseRequested`
- ListView/TableView/TreeView：`SelectionChanged/ItemClicked(CellClicked)/ItemDoubleClicked/ItemRightClicked/…CheckStateChanged`
- Chart：`PointClicked/CategoryClicked`；PieChart：`SliceClicked`
- 拖放：元素 `DragEnter/DragOver/DragLeave/Drop`；窗口级 `Window::DragEnter/DragOver/DragLeave/Drop`；Expander：`ExpandedChanged`；SettingsList：`RowClicked`
- Window：`Activated/Deactivated/Closing/Closed/DeviceLost/RenderingError`
- 全局：`UIZSignals::DrawOverlay/GlobalMouseDown/WindowActivated/WindowDeactivated/DeviceReset/ReloadAcrylic/Error`

---

# 第三方贡献

> 本大类真诚记录 **whrct22（gitee）** 维护的 ZufyUI 社区分支为本项目提供的规划、API 思路、交互设计和工程经验。
> 社区仓库：<https://gitee.com/whrct22/ZufyUI>。这里写清“参考了什么、怎样落地、做了哪些改进、哪些没有吸收”，不是笼统致谢。

---

# 贡献概览与审计基线

> **参考项目**：**whrct22（gitee）** 维护的 ZufyUI 社区分支，采用 MIT 许可。
> **上游关系**：社区分支基于官方主线发展；双方共同祖先是官方 v1.29.1（`d41ed868`）。
> **差异报告基线**：2026-12-18 审计时，官方为 v2.0.1（`127e8a90`），社区为自报 2.115.8（`a014ac39`）；社区相对共同祖先累计约 628 个提交。

原作者最值得感谢的不是单独某个控件，而是持续把大量桌面 UI 场景拆成可讨论的 API 形状和边界案例：弹层、输入路由、数据分页、表单校验、复杂控件、绘制表面、矢量资源以及 Win7 降级路线。官方版从中选取适合“纯指令式、单一样式 Provider、稳定兼容入口与清晰模块分层”主线的部分，再重新审核和实现。

---

# 早期贡献：窗口弹窗行为（v1.27.3）

**原作者提供的思路**：窗口不能只有 `Create/Show`。弹窗还需要 placement、移动边界、owner 跟随、关闭原因、可拦截关闭、标题栏按钮状态同步，以及首帧稳定显示。

**官方版实际吸收**：`Placement`、`MoveBounds`、`CloseReason`、`CloseRequested` / `CloseAccepted`、owner 移动边界、`DefaultTitleBar` 最大化/关闭联动和弹窗首帧 `RenderNowSync`。这些行为参考社区早期提交 `33c9d7e` 后手工适配，不是覆盖社区窗口类。

**官方版的后续改进**：在真实崩溃中继续补强了窗口消息栈保活（`enable_shared_from_this` + `WndProc` 局部 `shared_ptr`）、窗口在 `Closed` 回调前退出全局登记表，以及 `RunModal` 进入模态循环前释放父窗口鼠标捕获。这样社区思路进入官方版后，更适合复杂的 Shell 模态框和同步析构场景。

---

# 八层吸收计划：原作者提供的结构思路

**原作者提供的思路**：不要只按“再加几个控件”思考，而要把现代桌面 UI 拆成资源/绘制、输入命中、弹层、数据、表单、专业控件、绘制表面与矢量资源等层，并明确每层提供什么。

**官方版怎样采用**：官方保留纯 C++ 指令式风格，把社区八层计划改成官方合并清单：三阶段 `PaintOverride` 与画笔/位图、Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、通用/表单控件、专业控件、DrawSurface、VectorGeometry/SystemTray。

**关键取舍**：社区计划里的规划方法被吸收，但社区整个代码架构没有整包搬入。每一项都要重新回答：是否符合官方指令式 API、是否复用现有 `StyleProvider`、是否保持默认 Fluent 外观、是否引入隐式绑定或声明式语义。

---

# 模块化工程方向（v2.2.0）

**社区提供的思路**：大型 UI 库应把实现按职责拆入模块目录，提供清晰的编译边界和可选的新标准构建路线，避免每次修改都让所有使用方重编译整个单体头。

**官方版怎样采用**：v2.2.0 以官方聚合头为唯一源码基线，拆成 43 个职责模块头 + `WindowAccessibility.inl`，按六层单向依赖归位，并提供 CMake `ZufyUI::*` 目标、5-TU 链接验收和可选的四个 C++20 named modules。旧聚合头仍原样可用，默认继续 header-only。

**没有照搬的部分**：社区模块里的声明式 UI、StyleManager、ViewModel 与其它私有组合控件均不进入主库；官方版也没有整段复制社区实现，而是重新梳理 Core 的 UIA/调试归属、最小包含、模块缓存和 Windows SDK header-unit 兼容桥。感谢社区在模块化工程方向上的启发。

---

# Flyout / RichToolTip：思路与生命周期改进

**社区提供的思路**：弹层应有独立的触发器、自动翻转、嵌套层级、外部点击关闭、Esc 逐层关闭、焦点恢复、Pin 与拖动，而不是每个控件各写一套顶层窗口。

**官方版落地**：实现手动 `Flyout`、`Hover/Click/RightClick/Manual`、四向 placement、边缘翻转、嵌套、Pin、拖动、焦点恢复，以及被动点击透明的 `RichToolTip`。表面按主题 `Backdrop` 绘制，不使用 JSON 或声明式节点描述弹层内容。

**官方版改进**：PathPicker 的交互 Flyout 明确关闭淡入，避免第二次打开停在 65% 半透明；时钟在首显前连接；空白区域拖动改由 `WM_MOUSEMOVE` 直接驱动。针对“按钮打开 Shell 模态框，嵌套消息循环释放旧 Flyout，返回后旧 `OnMouseUp` 访问悬空 `this`”的崩溃，加入了窗口消息栈保活和登记表提前注销。

---

# HitShape / InputLayers：更准确的输入模型

**社区提供的思路**：控件命中不应只有矩形。透明像素、圆角、椭圆、多边形以及叠加层都需要参与输入路由；模态层、观察层和穿透层不能由调用方临时猜。

**官方版落地**：`HitShape` 支持圆角、椭圆、多边形、Direct2D 几何与 alpha 蒙版；`InputLayers` 在 UI 线程管理 `Modal/NonModal/PassThrough/Observe/Custom` 等策略，并接入 `DrawSurface` 的 Hover/Down/Up/Cancel。

**官方版改进**：强调绘制与命中共享同一局部 DIP 几何和裁剪边界；模态层在区域外仍返回 blocked；不可见、禁用、退场页面不参与命中。这样不是只增加“形状类”，而是把绘制、裁剪、路由和生命周期统一到同一契约。

---

# DataGrid / ViewDataSource：数据层吸收

**社区提供的思路**：表格应支持同步/异步取数、行页、排序筛选、可写单元格、编辑历史和导出，而且这些策略不应焊进某个具体控件。

**官方版落地**：保留纯 C++ `ViewDataSource` / `DataGrid`，支持同步行、异步页、来源列顺序、排序筛选、编辑历史、CSV 导入导出和 Flyout 单元格编辑；ListView/TableView/TreeView 通过显式 provider 或绑定方法接入数据。

**改进与边界**：官方只吸收“数据源接口 + 显式指令式控制”，没有吸收社区 ViewModel、属性绑定或声明式行定义。异步批次必须用 revision/生命周期防止旧请求覆盖新数据；数据变更仍由调用方通过 `RenderGuard` 等现有规则串行化。

---

# 主题思路：从 StyleManager 到官方 StyleProvider

**社区提供的思路**：主题不应只是一组颜色常量；它需要资源、规则、模板、视觉状态、scope 和状态映射，才能让应用定义自己的视觉语言。

**官方版没有照搬**：官方 v2 主线已经有独一无二的三层 `StyleProvider`：资源、模板、状态，支持应用/窗口/元素/part 级联。社区 `StyleManager` 是另一套并行的规则和作用域模型，合入会造成两套主题系统冲突，因此没有采用。

**官方版吸收后做了什么**：从社区得到“所有可视图层都应可替换”的启发，给现有 Provider 增加径向渐变、位图、自定义 Brush、模板 measure/arrange/paint 回调、Background/Content/Overlay 三阶段 `PaintOverride`、值来源追踪和更严格的缓存键。核心绘制、动画、命中、滚动和裁剪仍由控件负责，Provider 只改视觉值。

---

# 通用与表单控件：按场景吸收、按美观重做

**社区提供的思路**：现代应用需要 InfoBar/Notification、日期时间、颜色、快捷键、搜索、标签、分页、评分、骨架、步骤、NavigationView、FormField 等常用件，而不是每个应用重复搭建。

**官方版落地范围**：信息提示、日期时间/日历/范围、颜色面板、快捷键、搜索/自动补全、标签/徽章、通知、分页、评分、骨架、步骤、导航、空状态、Toast/TeachingTip、FormField、SystemTray 等；同时保留官方控件命名、信号风格和主题 Provider。

**官方版改进**：Notification 关闭叉改为无常态背景、悬停向提示色加深、按下立即关闭；NavigationView 改用单列圆角按钮 TreeView；表单网格服从有限父宽，Date/Color/Tag/Search 不把页面横向撑爆。社区提供的是控件清单和场景，官方在此基础上重做了视觉细节与 Fluent 默认体验。

---

# PathPicker / FileDropZone：真实 Shell 与具体校验

**社区提供的思路**：路径和文件输入不是单一文本框；需要文件、目录、另存、过滤器、多选、拖入、错误态和业务校验。

**官方版落地**：`PathPicker` 使用真实 `FileDialog` Shell API，右侧按钮打开系统选择器；支持拖入、取消/应用和常驻拖放 Flyout。`FileDropZone` 把文件扩展名、数量上限、文件/文件夹类型策略交还调用方。

**官方版改进**：社区式“通用路径输入”被细化为结构化 `ValidationError`：空值、非法字符、不存在、类型不匹配、IO 错误分别显示具体文案；新增 `SetAllowEmpty` 让特殊业务可以接受空路径。Shell owner 必须是主窗口，打开前隐藏置顶 Flyout，之后恢复；取消/应用直接关闭 Flyout 并调用 `ShowActivate(Window::ActivateMode::All)` 找回主窗口。

---

# Breadcrumb：借助地址栏思路做通用路径语言

**原作者提供的思路**：地址栏应支持路径段、分隔符、长路径省略、溢出菜单和空白点击编辑；编辑不应强制用户先猜“编辑按钮”在哪。

**官方版怎样改造**：在参考社区 Breadcrumb 方向的同时，官方版进一步按 ZExplorer 地址栏形态重做，并把文件系统完全抽象掉：`SetPathCodec` 注入“路径文本 ↔ 逻辑段”的解析/格式化，`SetPathValidator` 注入任意业务校验。

**官方版改进**：点击路径段只导航，点击右侧空白区才进入编辑；首次编辑直接显示完整路径，修复只出现一个字母的问题；前导图标/文字可替换，错误态开放查询，任意 `::` 等非文件系统路径也能使用。它借鉴社区“通用地址栏”的意图，但最终 API 和交互是官方版独立设计。

---

# DatePicker / TimePicker：从基础控件到完整交互

**社区提供的思路**：日期和时间需要独立的年/月/日及时分秒编辑、范围限制、精度和无障碍显示，不能只靠文本框拼字符串。

**官方版落地**：DatePicker 提供 6×7 日期、4×3 月份、12 年分页和数字年份输入页；TimePicker 提供大号预览、等宽时分秒输入和“现在/取消/应用”操作行。

**官方版改进**：增加 Year/Month/Day 精度，时间增加 Hour/Minute/Second 精度与完整上下限；越界项留空、翻页禁用、非法提交拒绝；三层切换加入裁剪、缩放、左右滑动和退场层禁命中。后续修复了年份快照 `childrenView_` 未同步导致首帧状态错误的问题，并用确定性动画时钟完善回归。

---

# DrawSurface / VectorGeometry：自绘与矢量资源

**社区提供的思路**：自绘界面不应要求每个应用重复处理背景、内容、叠加层、状态切换和命中；矢量能力也不应等于声明式 UI。

**官方版落地**：`DrawSurface` 提供纯 C++ 多图层、五种 `VisualState`、状态直接混合、矩形/圆角/椭圆/线/折线/多边形/路径/文本/图片/自定义图层，并与 `InputLayers` 共用命中几何。`VectorGeometry` 提供 SVG path data 解析、归一化路径、布尔组合和长度查询。

**改进与边界**：官方版没有带入社区完整的动画时间线、设计器、SVG 热编译或声明式节点树；只吸收“可组合绘制表面 + 矢量资源”的纯指令式核心，并保持 Provider 不修改裁剪、命中与状态插值逻辑。

---

# 专业控件：保留通用能力，移除私有组合

**社区提供的思路**：桌面应用需要日志、代码、终端、Hex、JSON、Markdown、图像查看、停靠、Ribbon、节点图和 WebView 宿主等专业件；接口应尽量独立于具体应用。

**官方版保留**：`LogViewer`、`CodeEditor`、`TerminalView`、`HexView`、`JsonViewer`、Markdown/Editor、`ImageViewer`、`DockingManager`、`RibbonBar`、`DiagramCanvas` 和 WebView2 宿主适配。

**官方版删减/延后**：PropertyGrid、VirtualTreeGrid、Timeline、DiffViewer、CommandPalette、CommandBar 属于社区私有或高度组合策略，官方主线不提供；FileExplorer 改为 ZExplorer 风格独立扩展待办。官方还给 Markdown 行内代码、DiagramCanvas 文本边距/对齐、CodeEditor 当前行和选区颜色做了独立修正。

---

# 声明式伴随层与工具（v2.6.0）

感谢 **whrct22（gitee）** 维护的 [ZufyUI 社区分支](https://gitee.com/whrct22/ZufyUI)（MIT）。此次参考提交为 `21dfaf833366f95c8a86f5a3da127eeb2be49b2e`。上文记录各历史版本当时的取舍。

v2.6.0 移植并手工适配了 `zufyui.ui.v1`、模块与令牌、响应式布局、ViewModel 绑定、命令和热重载。设计器的编辑预览、MCP 检查流程和设置存储的备份迁移设计也参考了社区工作。官方版通过可选头文件和独立工具提供这些功能，没有整包引入社区工程。使用命令式核心的应用仍可只包含控件头文件。

---

# 核心与工具的边界

- **Win7/Win8/Win11 多渲染后端回退**：本轮明确暂缓；不把普通 Direct2D、软件 DC、GDI/DIB 三条路线混入当前现代合成主线。
- **社区 `StyleManager` / Design scope**：官方保留唯一三层 `StyleProvider`，不并行维护两套样式系统。
- **完整 IDE/MCP/代码生成工具链**：不作为运行库 API 合入。

---

# 质量改进与双向回馈

官方版不是单向获取。吸收过程中也审计了社区实现，并把确认的问题记入 `docs/community-feedback.md`，便于后续向社区提交 issue。

**已确认的回馈项**：社区 `IDataObject::SetData` 在“不支持的格式”或 `tymed` 不匹配等错误分支未在 `fRelease=TRUE` 时释放 `STGMEDIUM`，违反 Windows COM 所有权契约并可能泄漏 HGLOBAL。官方移植版本统一走释放收尾，在支持格式、存储介质不匹配、句柄无效和锁失败路径都正确释放。

**v2.1.1 双向修复落地**：官方提交问题后，社区分支在 commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd` 修复了该边界；官方版在 v2.1.1 对照该修复，将实现整理为函数作用域 RAII，并新增空 `FORMATETC`、`tymed` 不匹配、缓冲区不足、`fRelease=FALSE` 与成功路径的独立断言。感谢 **whrct22（gitee）** 快速修复并持续回馈社区（<https://gitee.com/whrct22/ZufyUI>，MIT）。

**官方版对吸收代码的进一步加固**：窗口消息栈保活修复嵌套模态循环 UAF；Window 析构/销毁回调前先退出登记表；Flyout 时钟提前连接，PathPicker Flyout 无淡入并直接驱动拖动；DatePicker 快照立即刷新；所有核心路径新增真实回归断言，而不是只验证“能编译”。

---

# 来源、许可证与致谢

> **参考项目**：whrct22（gitee）维护的 ZufyUI 社区分支：<https://gitee.com/whrct22/ZufyUI>。
>
> **许可证**：MIT。社区分支沿用上游 MIT 许可（`Copyright (c) 2026 zhc9968`）；本项目保留该许可，并在 `LICENSE`、`THIRD_PARTY_NOTICES.md` 记录来源。
>
> **早期 commit**：v1.27.3 弹窗行为对应的历史提交为 `33c9d7e8c1608f850b6bb31da1692084a71a5721`；v2.1.0 的社区能力同步参考审查时的社区主线，不是单一提交的整包代码。
>
> **致谢**：感谢 **whrct22（gitee）** 长期维护社区分支、梳理大量桌面 UI 场景并公开分享思路。官方版会继续保留署名；如发现本说明与事实不符，请以 `THIRD_PARTY_NOTICES.md` 和社区仓库历史为准。
