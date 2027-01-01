<div class="zf-readme-hero" align="center">
  <h1 class="zf-readme-name" align="center">ZufyUI</h1>
  <p class="zf-readme-lead"><strong>把别人不敢想的，做成几个头文件。</strong><br>纯头文件 · 零自有运行时 · 原生 Direct2D + DirectComposition · 双级缓存与脏矩形局部呈现</p>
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
      <li><img class="zf-readme-point-icon" src="docs/images/icons/header-only.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>几个头文件，直接开画：</strong><span>没有库 <code>.cpp</code>、没有自有运行时、没有第三方 UI 依赖。</span></div></li>
      <li><img class="zf-readme-point-icon" src="docs/images/icons/provider-layers.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>你的品牌，不必长成别人的样子：</strong><span>圆角、边框、渐变、背景、整块绘制都能重写；交互动画一件不少。</span></div></li>
      <li><img class="zf-readme-point-icon" src="docs/images/icons/native-window.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>让网页、摄像头与外部程序，坐进同一张桌面：</strong><span>WebView2、第三方控件、进程外窗口，全部成为布局的一部分。</span></div></li>
    </ul>
  </div>
  <blockquote class="zf-readme-claim">
    <p><strong>不是“像 WinUI”，是把 Windows 原生能力拿来即用。</strong></p>
  </blockquote>
</div>

## 项目定位

ZufyUI 是面向 **Windows 10 / 11** 的 **C++20 纯头文件桌面 UI 框架**。控件与窗口直接构建在 Direct2D 1.1、DirectWrite 与 DirectComposition 之上，不依赖 Qt、MFC、WebView 或第三方 UI 库。

- **分发形态**：把 `src/include` 加入包含路径即可使用；主库没有需要编译的 `.cpp`，也没有自有运行时或第三方依赖。系统库由头文件内的 `#pragma comment(lib, ...)` 自动链接。
- **编程模型**：纯指令式 C++ API。控件由 `std::shared_ptr<T>` 持有，用 `AddChild` 进入布局，用信号槽连接事件；所有窗口、布局、绘制与输入都遵循单一 UI 线程契约。可选 DSL 只是构造语法糖，不引入绑定、ViewModel 或声明式节点树。
- **视觉与逻辑的边界**：默认主题是 Fluent；`StyleProvider` 可以替换资源、模板、状态样式、渐变、位图、自定义 Brush 与三个阶段的自定义绘制，但布局、命中、拖拽、动画、滚动和裁剪始终由控件逻辑负责。
- **原生 Windows 能力**：Acrylic / Mica、Per-Monitor V2 DPI、标题栏、菜单、托盘、任务栏、系统对话框、OLE 拖放、UIA、截屏保护与无边框全屏均在库内提供。

## 核心能力

> ZufyUI 的默认主题是 **Fluent Design**；**Gallery** 是仓库演示程序的名称，不是主题名称。以下功能图来自 Demo 的真实运行截图，仅添加说明排版、边框与必要缩放，不重绘控件内容；部分截图关闭背景层以隔离桌面壁纸，Demo 默认启动仍启用亚克力背景。

| 领域 | 已实现能力 |
| --- | --- |
| **渲染与布局** | Direct2D 1.1 + DirectWrite + DirectComposition；Per-Monitor V2 DPI；`ColumnBox` / `RowBox` / `GridLayout`、显式尺寸与 Fill、`ScrollViewer` 滚动链、`PageHost` 转场；**逐元素离屏缓存 + 交换链/DWM 持久合成表面**的双级缓存、PaintPlan 元数据差分、裁剪/矩阵感知脏矩形、无变化跳帧、裁剪感知动画、WARP / GPU 选择与 FrameStats。 |
| **基础与输入控件** | `Label`、`Button`（图标、任意内容、下拉模式）、`TextBox`（选区、剪贴板、撤销、IME、密码、拖放）、`TextEdit`（增量编辑与视口虚拟化）、`ComboBox`、`CheckBox`、`RadioButton`、`ToggleSwitch`、`Slider`、`NumberBox`、`ProgressBar` / `ProgressRing`、`ScrollViewer` / `ScrollBar`。 |
| **容器与浮层** | `Card`、`LayoutHost`、`Page`、`PageHost`、`TabView`、`SplitView`、`Drawer`、`Expander`、`SettingsList`、`Flyout`、`ToolTip` / `RichToolTip`、`Menu`、`MessageBox`、`InfoBar`、`Notification`。 |
| **图像、文本与文档** | `Image` / `ImageManager` 与 WIC 设备缓存；`TextEdit` / `CodeEditor`（增量编辑与视口虚拟化）、`MarkdownView`、`JsonViewer`、`ImageViewer`、`DiagramCanvas`。 |
| **输入、无障碍与调试** | 鼠标 / 键盘 / IME / 拖放输入；UIA 角色与 Pattern；`AutomationId`；调试通道、元素树导出、FrameStats、进程外 `ZufyUIDebugger` 与错误日志。 |
| **工程化** | 单向模块分层、兼容聚合头、CMake `INTERFACE` 目标、5-TU 跨模块链接验证、可选 MSVC C++20 named modules；10 个独立测试模块、共享 PCH、并行测试脚本与文档站生成器。 |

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

> 以下为当前 `v2.5.1` 在 Windows 11 与本地 MSVC Release 工具链上的观测快照。二进制大小、内存、测试项数、编译耗时与文档页数都会随版本变化；每次发版逐项复测并更新[版本敏感数据与发布复测清单](docs/RELEASE_METRICS.md)。任务管理器对照图仍来自 `v2.4.1` 局部呈现架构落地时的同口径实拍；`v2.5.1` 延续该主路径，把多脏矩形规划、几何遮罩重放和透明容器悬停边界补齐。

| 指标 | 当前观测 | 测量口径 |
| --- | --- | --- |
| **Demo Release 二进制** | **4,091.0 KiB**（4,189,184 bytes，约 3.995 MiB） | `Release / x64` 的 `ZufyUI.exe`；Demo 基本覆盖全部公开控件与主要功能路径，可作为当前版本接近完整链接的最大体积样本。 |
| **按需链接范围** | Core smoke **36.5 KiB**；All smoke **643.5 KiB** | 同一 `Release / x64` 工具链的 CMake 链接探针。ZufyUI 是纯头文件库，没有固定的 `ZufyUI.dll` 或 `.lib` 体积；最终 EXE 取决于实际使用的模块与 CRT / 系统导入，包含系统符号与少量程序入口。 |
| **Demo 平均内存** | **147.76–152.43 MB Working Set**（20 次采样均值 **151.73 MB**） | `ZufyUI.exe` 主进程，默认 1000×700 逻辑窗口在 **DPI 200%** 下对应 **2000×1400** 像素，启用 Acrylic，未打开 WebView2。Private Bytes 同期均值 178.70 MB；WebView2 等外部进程内存另计。DPI 200% 会使同逻辑尺寸对应的光栅像素数达到 100% 时的 4 倍，并增加 Direct2D / DirectComposition 表面与离屏缓存占用；该区间不是最低内存保证。 |
| **任务管理器旧/新进度环快照** | 旧 `v2.3.8`：DWM GPU **49.9%**、ZufyUI GPU **8.1%**、总 GPU **58%**、DWM 内存 **230.8 MB**、ZufyUI 内存 **144.1 MB**、CPU **1.1% / 0.8%**；新 `v2.4.1`：DWM GPU **12.1%**、ZufyUI GPU **4.9%**、总 GPU **17%**、DWM 内存 **190.2 MB**、ZufyUI 内存 **135.0 MB**、CPU **1.1% / 0.3%** | Windows 11 任务管理器同级进程列稳态实拍：DWM GPU **−75.8%**、总 GPU **−70.7%**、DWM 内存 **−17.6%**；ZufyUI GPU **−39.5%**、内存 **−6.3%**、CPU **−62.5%**。两图均为 1000×700 逻辑窗口、DPI 200%、Acrylic 的进度环页。此前用通用性能计数器把 DWM GPU 采成 73%→72% 与任务管理器进程列口径不一致，该错误结论已撤回。 |

任务管理器直接按进程 GPU 列展示合成器与应用的最终占用，是本次渲染优化最直观的验收口径：新版的局部脏矩形 Present 同时显著降低了应用自身渲染与 DWM 合成压力。表中为同机、同页面、同窗口规格、同背景与相近桌面负载下的稳态截图读数，不是跨硬件的最低占用保证。

本版本同工具链编译基准：热测试缓存准备 671 ms、共享 PCH 下单模块编译 11.550 s、干净 Core 探针 13.502 s、聚合 Widgets 探针 19.191 s（Core 聚焦包含耗时降低 29.6%）。上述数字均为版本间回归基线，不是跨硬件普遍保证。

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
```

命令行一键构建 Demo、Debugger 与测试：

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64
```

只构建 Demo：

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64 -SkipDebugger -SkipTests
```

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
- **CMake**：提供 `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All` 接口目标；无需先构建库文件。
- **可选 named modules**：MSVC 下可通过 `tools/build_modules.ps1` 构建 `ZufyUI.Core / Widgets / Data / Professional` 头单元；默认 header-only 构建不依赖该路线。
- **工程脚本**：`tools/build.ps1` 负责 BOM、Demo、Debugger 与自测；`tools/run_tests.ps1` 并行构建并运行 10 个测试模块；`tools/check_repo.ps1` 汇总静态门禁；`tools/package_demo.ps1` 生成 GitHub Release Demo 包。
- **目录说明**：完整目录职责、每个脚本参数、构建/测试产物与缓存布局见 [工程、脚本与项目结构](docs/ENGINEERING.md)。

需要无 BOM / 纯 ASCII 源文件时：

```powershell
python tools/export_ascii.py --force
```

输出位于忽略的 `temp/ascii/`，保留运行时字符串转义。

## 质量与验证

`v2.5.1` 让多脏矩形真正进入局部呈现路径：默认最多规划 4 个互不重叠的物理矩形，单次几何遮罩重放后由一次 `Present1` 提交。完整请求、未知 Overlay 退订、交换链基线与缓存失败恢复也同步收紧；透明 `Label / Layout / PageHost / ScrollViewer` 不再因空白边距 hover 整块标脏，修复窗口属性页导航与内容之间触发面积回退的问题。

| 验证项 | 结果 |
| --- | --- |
| `Release / x64` | Demo + `ZufyUIDebugger` 构建通过；10 个模块 **17,685 项 / 0 失败**（`test_async` 7,127、`test_controls` 898、`test_data_editing` 284、`test_style_safety` 8,379） |
| Demo 页面验收 | `--verify-lazy-pages` 30/30 页通过 |
| 扩展矩阵 | `Release/Debug × x64/x86` 四配置均构建并运行完整测试并通过 **17,685 项 / 0 失败**，合计 **70,740 项** |
| 模块与系统专项 | 因多 RECT `Present1`、Direct2D 几何遮罩、交换链 Resize 与 hover 路由涉及系统和公共头边界，执行完整四配置矩阵；CMake Core/Data/All smoke、5-TU multi-TU 与 x64 Release C++20 named modules 均通过 |
| 文档门禁 | 328 个 HTML 页面、0 个失效内部链接；API 双语代码块 parity、BOM、目录依赖图与脚本语法检查通过 |

本版本 x64 Release 编译基准：热测试缓存准备 671 ms、共享 PCH 下单模块 11.550 s、干净 Core 探针 13.502 s、聚合 Widgets 探针 19.191 s（Core 聚焦包含耗时降低 29.6%）。

以上为当前仓库和本机工具链的自动化结果，不等同于所有 GPU、DPI、Windows 版本、输入法、触摸/笔设备和长期运行场景的穷尽验证。

## 已知限制与适用场景

| 更适合 | 不太适合 |
| --- | --- |
| 需要原生 Windows 外观、自绘控件、复杂数据视图或图表的桌面工具 | 需要同时支持 macOS / Linux 的跨平台应用 |
| 希望统一主题并允许厂商/产品线重画外观，同时保持交互逻辑一致 | 需要声明式 MVVM、响应式布局或 Web DOM/CSS 语义的应用 |
| 希望无框架运行时、无第三方 UI 依赖、直接随源码分发 | 必须依赖旧版 Windows 7 / 8 回退渲染的官方构建 |
| 需要在同一界面嵌入 WebView2、摄像头、第三方 HWND 或进程外窗口 | 需要让外部 HWND 被窗口内任意弹层遮挡，或任意非矩形裁剪 |

### 已知边界

- **平台与工具链**：官方主线面向 Windows 10 / 11 与 C++20 MSVC；Windows 7 / 8 兼容由社区分支单独维护，不属于当前官方主线。
- **线程模型**：ZufyUI 是单 UI 线程指令式框架。后台线程只能通过信号或 UI 队列提交更新，不支持从任意线程直接修改窗口树。
- **Provider 边界**：`StyleProvider` 负责视觉资源、模板、状态与绘制；它不能替换控件布局、命中、动画状态机、滚动或裁剪逻辑。
- **HwndView / Airspace**：`HwndView` 是 owned 顶层宿主，天然位于 ZufyUI 内容之上，不能被子窗口内的下拉或 Tooltip 覆盖；裁剪使用窗口区域，不是任意 alpha / 路径裁剪。跨进程 `SetParent` 会耦合输入队列，只在确有需要时使用。
- **WebView2 示例依赖**：WebView2 集成示例需要系统已安装 WebView2 Runtime，并在 Demo / Release 包内携带 `WebView2Loader.dll`；运行时缺失或创建失败时 Demo 显示自绘回退信息。主库本身不链接 WebView2。
- **文本与富内容**：`TextEdit` 面向大文本编辑与只读 CodeEditor 场景，提供增量编辑和视口虚拟化，但不是完整富文本排版引擎；Markdown 与代码高亮由独立控件承担。
- **无障碍与验证范围**：核心控件暴露 UIA Pattern，自定义控件或第三方 HWND 仍由对应实现维护自己的无障碍语义；当前自动化矩阵不代表所有硬件与系统组合。

## 版本与发布

> 当前版本：**2.5.1**，唯一版本来源为 `src/include/ZufyUI/core/Foundation.h` 的 `ZufyUI_VERSION_STRING`。完整历史见 [CHANGELOG.md](CHANGELOG.md)。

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

- `ZufyUI-v<version>-win64.zip`：`ZufyUI.exe`、`WebView2Loader.dll`、README、`LICENSE`、`THIRD_PARTY_NOTICES.md`、WebView2 `LICENSE` / `NOTICE`。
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

## 第三方代码与致谢

- **Microsoft WebView2 SDK（仅 Demo）**：Demo 在 `src/demo/third_party/webview2/` 内附带 Microsoft.Web.WebView2 `1.0.3967.48` 的官方 `WebView2.h` 与 x64/x86 `WebView2Loader.dll`；主库头文件、静态/动态用户构建均不依赖该 SDK。来源、版权与许可证见 [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md) 及该目录的 `LICENSE.txt` / `NOTICE.txt`。
- **模块化方向**：v2.2.0 的职责拆分、兼容聚合入口与可选 C++20 modules 评估参考自 **whrct22（gitee）** 维护的 ZufyUI 社区分支（<https://gitee.com/whrct22/ZufyUI>，MIT）。官方版按自身源码手工拆分并重新验证，未引入声明式 UI、StyleManager、ViewModel 或响应式路线；**感谢 whrct22（gitee）的工程分享与贡献。**
- **拖放边界修复**：v2.1.1 的 `IDataObject::SetData` 错误路径 `STGMEDIUM` 释放参考社区 commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`，并整理为函数作用域 RAII 与独立回归断言。
- **v2.1.0 社区能力同步**：Flyout / RichToolTip、HitShape / InputLayers、DataGrid / ViewDataSource、表单/通用/专业控件、DrawSurface / VectorGeometry、SystemTray、PathPicker / FileDropZone 的 API 形状与交互参考并手工适配自 **whrct22（gitee）** 社区分支；官方版保留纯指令式主线与 Provider 架构，未整包导入社区代码。

完整来源、作者、许可证与适配范围见 [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md)。

## 许可证

ZufyUI 原名 `ZUI`，采用 **MIT** 许可证，详见 [LICENSE](https://github.com/zhc9968/ZufyUI/blob/master/LICENSE)。
