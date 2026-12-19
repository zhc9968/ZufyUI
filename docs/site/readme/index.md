# ZufyUI

**轻量到几 MB，快到原生合成。** 纯头文件、零第三方依赖的 C++20 Windows 自绘 UI 框架，直接构建在 Direct2D 1.1 + DirectComposition 之上。

- **没有 Qt 的打包包袱，没有 Electron 的内存税。** 几个头文件，`#include` 即用；应用工程不链接任何第三方库。
- **WinUI 3 / Fluent Design 风格。** 亚克力 / 云母、圆角、层次阴影、强调色与动效，接近 Windows 11 原生观感。
- **不只限于 Fluent。** 资源 / 模板 / 状态三层 `StyleProvider` 可在应用、窗口、控件和 part 级替换颜色、渐变、圆角、边框、字体与模板，同时保留原有动画、命中、布局、滚动和裁剪逻辑。
- **能嵌原生内容。** `HwndView` 把 WebView2、摄像头、第三方控件甚至进程外 HWND 嵌进布局（跨进程、区域裁剪、随窗口移动）。
- **系统窗口能力。** 应用级 / 单窗口截屏保护，以及可恢复的无边框显示器全屏。


**👉 [下载 Release Demo](https://github.com/zhc9968/ZufyUI/releases)** · [Gitee Releases](https://gitee.com/zhc9968/ZufyUI/releases) · [在线 API](https://zhc9968.github.io/ZufyUI/docs/api/) · [English](README.en.md) · MIT

![ZufyUI Demo](docs/images/demo-main.png)


## 快速开始

> 目标：**10 分钟内跑出第一个窗口**，并清楚接下来该看哪一章。按下面的步骤走即可。

**第 0 步：准备（纯头文件，零构建配置）**
- 把 `src/include` 加入**包含路径**即可（`ZufyUI.h`、`ZufyUIWidgets.h`、`ZDataViewer.h`、`ZufyUICharts.h`、`ZufyUIWindowTool.h`、`ZufyUIDragDrop.h` 等公共头都在这里）；**不需要编译任何 .cpp**，也不依赖第三方库。
- 依赖的系统库全部由库内 `#pragma comment(lib, ...)` 自动链接（完整清单见「环境要求」）。
- GUI 程序入口用 **`wWinMain` + `/SUBSYSTEM:WINDOWS`**。
- 环境对 BOM / 中文源码不友好时，先运行 [纯 ASCII 导出](#纯-ascii-导出)，用 `temp/ascii` 里的头文件。
- **⚠ 入口易错**：若坚持写 `int main()`，必须把子系统设成 `/SUBSYSTEM:CONSOLE`，或加 `#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")`，否则链接器找不到入口。

**第 1 步：最小窗口 + 一个按钮 + 一个开关**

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

    auto btn = std::make_shared<Button>(L"点我");
    btn->Connect(btn->Clicked, []() {
        MessageBoxW(nullptr, L"Hello ZufyUI!", L"提示", MB_OK);
    });

    auto toggle = std::make_shared<ToggleSwitch>(false);
    auto state = std::make_shared<Label>(L"开关：关");
    toggle->Connect(toggle->Toggled, [state](bool on) {
        state->SetText(on ? L"开关：开" : L"开关：关");
    });

    row->AddChild(btn);
    row->AddChild(toggle);
    row->AddChild(state);
    root->AddChild(row);

    win.Run();
    return 0;
}
```

要点（每一步都在做什么）：

- `Window::Create` 会创建窗口、初始化 Direct2D、应用背景并生成一个默认的根 `ColumnBox`（margin 20、spacing 10）；
- 控件用 `std::make_shared<T>()` 创建，`AddChild` 挂到布局上；**父容器用 `shared_ptr` 拥有子元素**；
- 用 `Connect(信号, 槽)` 绑定事件，连接会随接收者（控件/窗口）析构自动断开；需要弱引用保活时用 `ConnectWeak`；
- 最后 `win.Run()` 进入消息循环；所有窗口/控件都在**同一 UI 线程**创建与操作。
- **⚠ 单位**：坐标与尺寸都是 **DIP**（不是物理像素），框架自动做 DPI 吸附，你不必自己换算。

运行效果（就是上面这段代码）：

![快速开始：一个窗口 + 按钮 + 开关](docs/images/quickstart.png)

**第 2 / 3 步：换个背景、换个标题栏**

**第 2 步：换个背景。** 只有三个背景层可选——`无 / 亚克力 / 云母`，背景层之上再叠一个带 Alpha 的颜色：

```cpp
win.SetBackdrop(Backdrop::Mica, 0x00000000);   // 云母 + 全透明叠加色
```

![背景层：手动云母](docs/images/backdrop-mica.png)

**第 3 步：自定义标题栏。** 换个标题栏（顺带换成云母背景，标题栏更明显）：

```cpp
#include "ZufyUIWindowTool.h"   // DefaultTitleBar 在这里

auto bar = std::make_shared<DefaultTitleBar>();
win.SetCustomTitleBar(bar);
win.SetBackdrop(Backdrop::Mica, 0x00000000);   // 顺带换成云母
```

![自定义标题栏](docs/images/custom-titlebar.png)

**第 4 步：接下来看什么**
- 布局与控件总览：[API 参考 · 布局系统 / 基础控件](https://zhc9968.github.io/ZufyUI/docs/api/)
- 数据界面（列表 / 表格 / 树）：API 参考「数据视图」章
- 画图表：API 参考「图表」章（`BarChart` / `LineChart` / `PieChart`）
- 窗口周边（标题栏 / 托盘 / 系统对话框）：API 参考「窗口周边」章
- 无障碍与调试/自动化：API 参考「无障碍与调试通道」章

**务必记住的三件事**
1. **DIP**：所有尺寸/坐标都是 DIP，不用管 DPI。
2. **`shared_ptr` 即所有权**：控件用 `make_shared` 拥有、`AddChild` 挂父；丢掉唯一的 `shared_ptr` 就等于销毁。
3. **入口/子系统**：`wWinMain` + `/SUBSYSTEM:WINDOWS`（或按上面的“入口易错”处理）。


## 功能总览

> 下面按模块列出**当前已实现**的主要能力。API 细节、默认值与易错点见 [在线 API](https://zhc9968.github.io/ZufyUI/docs/api/)（[源文件](docs/src/API.md)）；逐项变更见 [CHANGELOG.md](CHANGELOG.md)。

<details>
<summary>展开查看完整模块清单（布局 / 控件 / 数据视图 / 图表 / 主题 / 原生嵌入 …）</summary>

### 框架与渲染

- **纯头文件 / 零第三方依赖**：包含 `.h` 即可使用，不需要编译库 `.cpp`，不依赖 Qt / MFC / 任何第三方库；所有系统库由库内 `#pragma comment(lib, ...)` 自动链接（完整清单见「环境要求」）。
- **Direct2D 1.1 + DirectWrite + DirectComposition**：DXGI flip model 合成，主窗口使用 `WS_EX_NOREDIRECTIONBITMAP`；几何、文本、图片统一在 GPU 上绘制。
- **渲染驱动可选**：`Auto`（硬件优先，失败回退 WARP）/ `Hardware` / `WARP`；必须在创建设备前选择。WARP 降低应用侧驱动内存，但 DWM/Compositor 仍可能使用 GPU。
- **背景层**：无 / **亚克力 Acrylic**（多种预设，可调模糊/饱和度/亮度/噪声）/ **云母 Mica**，可叠加 `tint`；窗口圆角跟随系统（Win11 DWM 圆角、Win10 直角），不再提供公开圆角 API。
- **元素级离屏缓存**：默认开启、可逐个关闭；带出血（bleed）避免裁掉阴影/边框；`ReleaseDeviceResourcesRecursive()` 整树释放；设备丢失后自动重建。
- **高 DPI**：Per-Monitor V2、`WM_DPICHANGED`、全 DIP 坐标、`Snap()` 吸附物理像素；光标/悬停/IME 候选框同口径。
- **帧率上限**：窗口级 `SetFrameRateLimit` + 全局默认值。

- **非阻塞 Present / 高刷新帧节拍**：`SetNonBlockingPresent` + `SetDisplayFramePacing`；默认关，菜单默认开。
- **私有字体**：`FontManager::SetAppFontCollection` 安装 DirectWrite 字体集合（须在任何 format/layout 之前）。
- **内建诊断**：帧统计、repaint / layout / cache / draw TopN、统一日志 `detail::Log`、`UIZSignals::Error`。

### 布局

- **三种布局容器**：`ColumnBox`（纵向）、`RowBox`（横向）、`GridLayout`（行列网格、跨行跨列、行列拉伸权值、对齐）。
- **尺寸语义**：显式 `SetWidth/Height`、`min/max`、`SetFillWidth/SetFillHeight`、水平/垂直拉伸权值（分配剩余空间）、`margin` / `padding` / `spacing`；Grid 的显式宽高同时作为 cell 测量范围。
- **溢出即滚动**：空间不足时**不压缩内容**，由外层 `ScrollViewer` 承担滚动（桌面 UI 语义）。
- **动态布局**：`InvalidateLayout()` 冒泡、Measure / Arrange 脏标记、可见性变化自动重排；`LayoutParticipation` 可让元素不参与布局。
- **容器控件**：`Card`（圆角/描边/悬停/可选阴影）、`LayoutHost`（单槽容器）、`Page`（`SetScrollableContent` 一行整页滚动）、`PageHost`（页面切换：四方向、三种缓动、可设时长；隐藏页缓存延迟释放）。
- **裁剪**：`SetClipRect` / `GetClipRect`；`ScrollViewer` 视口与嵌套祖先裁剪共同生效。

### 基础控件

- **Label**：多行/换行/省略号/最大行数、水平/垂直对齐、字体与颜色、内联子控件、前导图标、图片 + `SetImageFit`、省略时自动 ToolTip。 省略号判断使用 0.5 DIP 容差。
- **Button**：文本/图标、悬停/按下/禁用、`Clicked`；按文案自动撑宽（可关）；富文本/任意内容（`GetLabel()->AddChild` / `SetContent`）；下拉 2×2（`SetDropWriteBack` × `SetDropOpenOnClick`，单选菜单，`DropSelected` / `DropMenuOpened`）；`CaptionButton` 提供最小化/最大化/关闭/Pin。
- **TextBox**：placeholder、密码模式、最大长度、只读、选区/光标、复制/剪切/粘贴、撤销、IME 组合输入与候选框定位、UTF-16 代理对、拖放、Shift+点击。
- **TextEdit**：多行编辑器 / 只读查看器、标准撤销/重做（还原选区与光标）、Tab 缩进、滚动、只读富文本 `TextRun`。
- **ComboBox**：可编辑、过滤（`SetFilterEnabled`）、源索引与可见索引、最大可见项、禁用项、键盘导航、chevron 展开动画、懒连接全局 `DrawOverlay`。
- **CheckBox / RadioButton / RadioGroup**：勾选、不确定态、标签、单选组、按钮样式。
- **ToggleSwitch**：点击在松开时切换；按住左右拖动时 knob 跟随鼠标，松开按拖动进度切换；ease-in-out 缓动（默认 0.18s），鼠标、键盘、代码路径一致。
- **Slider**：范围/步进/吸附、轨道/填充/滑块配色、拖拽、UIA `RangeValue`；普通拖动跟手，点击/吸附才缓动；`GetDisplayValue()` 可读动画显示值。
- **NumberBox**：范围/步进/小数位、非法文本错误态、滚轮调节、步进/清除按钮（按下即触发）、`ResetToDefault`。
- **ProgressBar / ProgressRing**：确定/不确定进度、百分比文本、数值缓动、主题配色。
- **ScrollViewer / ScrollBar**：横竖滚动、平滑滚动、滚动链（到边界把滚轮交还父级）、滚动条 `Auto/Visible/Hidden`、内容边距、两遍测量、空闲惰性缩窄。
- **SplitView**：拖拽分栏、边缘阈值折叠/展开（覆盖提示 + 缓动）、折叠小按钮、最小极限。
- **Drawer**：左/右/上/下四边；Overlay（圆角遮罩）/ Push（内容让位）/ Permanent（常驻）；面板圆角、边框、真实阴影；Esc/点外部关闭（`Window::AddKeyHandler`）。
- **TabView**：页签可用任意 `Label`（含图标）、可关闭页签 + `TabCloseRequested`、指示条动画、内部 `PageHost` 转场。
- **Expander**：可折叠卡片（标题/副标题/图标）、smoothstep 高度动画、箭头旋转、标题悬停高亮；首次展开前也会预测量内容，折叠再展开不会丢失内容，内容裁剪带出血。
- **SettingsList**：设置行列表（标题/说明/右侧控件）。
- **MenuBar / StatusBar**：VS 风格顶部菜单栏、底部左右状态面板（图标 + 文本）。
- **ToolTip / ContextMenu**：省略文本自动提示；元素级/窗口级右键菜单（固定或工厂现搭）。

### 图像与图标

- **Image / ImageManager**：从文件 / 内存 / 资源 / `HICON` 加载（WIC 解码），按渲染设备缓存，设备丢失后重建。
- **图片展示**：`Label::SetImage` + `SetImageFit`（完整可见/等比缩放），可拖出到资源管理器；同一 `Image` 也可用于窗口图标、托盘图标。
- **FontIcon / Icon**：图标字体字形 + 内置常用 `Icon` 枚举，可指定字号与颜色。

### 数据视图

- **ListView**：按视口虚拟化 + Label 池；`SelectionMode`（Single / Extended / Multi / None）与多选信号；勾选；富项 `AddItemWidget`；隐藏/筛选/排序（源索引 vs 可见序两套坐标）；`ScrollToItem`；空状态文本；行/项 ToolTip；双击信号。
- **TableView**：多列、表头（显隐/高度/配色）、单元格颜色与富格、勾选、行高/列宽、滚动；单元格双击信号。
- **TreeView**：树形层级、多列、展开/收起、勾选（递归/浅层/三态 `Unchecked / PartiallyChecked / Checked`）、筛选/搜索、排序、`ScrollToNode`、节点背景色/ToolTip、`BeginUpdate/EndUpdate` 批量、默认展开深度、双击信号；`SetButtonMode(true)` 可切换为无表头、无网格、无外围边框的单列圆角按钮树，供 NavigationView 等导航结构使用。

### 图表

- **ChartBase**：多系列/分类、调色板、值轴自动或固定范围、刻度数/步长、数值格式（小数/前后缀）、横/竖网格、图例、数值/分类标签、粘性轴、水平/垂直参考线、入场动画、平移/缩放、滚动条、选中类别。
- **BarChart**：纵向/横向、分组/堆叠/百分比堆叠/重叠、柱/组间距、圆角、描边、单柱配色。
- **LineChart**：折线、平滑、虚线、标记点（形状/大小）、面积填充（透明度）、多系列。
- **PieChart**：饼图/环形（`SetDonut`）、起始角/顺逆时针/切片间隙、标签模式、图例、缩放、切片命中。
- 全部图表支持 `SetFillWidth/Height`；无约束时回退 `420×260`（饼图 `320×260`）。

### 菜单与弹层

- **Menu / MenuItem / MenuWindow**：普通项、勾选项、单选勾选项、分隔线、子菜单、回调/开关回调、`onClosed`；独立顶层窗口，不被主窗口裁剪、可超出窗口边界。
- **MenuBar**：点击展开、悬停只高亮不自动展开、打开期间保持按下、可叠在自定义标题栏上。
- **MessageBox**：库自带模态消息框（按钮组合、标题本地化）。
- **元素级/窗口级右键菜单**、**自动 ToolTip**。

### 窗口与系统集成

- **Window**：创建/显示/隐藏/置顶/提升/闪烁、标题/图标、最小尺寸、位置/尺寸、可调整、最小化/最大化/还原、内容透明度、`Run` / `RunModal`。
- **自定义标题栏**：`TitleBar` / `DefaultTitleBar` / `CaptionButton`（最小化/最大化/关闭/Pin）、标题栏配色、标题文字与菜单互斥、拖动区域、Win11 Snap Layouts。
- **多窗口**：`Application`（`CreateWindow`、owner/owned、`Run`、`Quit`、`CloseAllWindows`、`WindowCount`）；owned 窗口最小化策略（None / Hide / DisableMinimize）。
- **Timer**：窗口级/框架定时器，`Tick` 信号，自动随窗口销毁。
- **任务栏**：进度（普通/错误/暂停/不确定）、覆盖图标、缩略图工具栏按钮、跳转列表。
- **托盘**：图标/ToolTip/菜单/徽章/气泡通知（含自定义图标与点击信号）。
- **应用身份**：`AppInfo` / AUMID 注册、应用图标（HICON/资源/`Image`）。
- **系统对话框**：`FileDialog`（打开/保存/多选/过滤器）、`ColorDialog`。
- **拖放**：OLE 拖入/拖出，文本/文件/自定义格式，元素级与整窗级（`SetDropTargetEnabled`），拖出到资源管理器，拖拽影像。
- **原生 HWND 宿主**：`HwndView`（`ZufyUIHwndView.h`）把 WebView2 / 摄像头 / 第三方控件 / 进程外窗口嵌进布局；顶层 owned 弹窗宿主、`WS_CHILD` 重父化（可跨进程）、`SetWindowRgn` 区域裁剪、`SetObscured`、`SetOnBoundsChanged`、`SetFill*`。
- **外部视觉**：`Window::CreateExternalVisual` / `SetExternalVisualBounds` / `RemoveExternalVisual`（WinRT `ContainerVisual`，供 WebView2 CompositionController / 视频）；`AddOverlaySync` / `SyncOverlays` 统一同步浮窗。

### 主题

- **Theme / ThemeRole / ThemeManager**：语义色板；Light / Dark / HighContrast；应用级与窗口级切换。
- **StyleProvider v2**：应用 / 窗口样式表、class 与状态匹配、线性渐变、元素与 part 覆盖、ComboBox 项模板；默认 `FluentStyleProvider` 原样返回旧值。
- **大表面透明度**：Card、List/Table/Tree、Tab 内容、Expander、Drawer 默认使用主题 `surfaceOpacity = 0.40`，让窗口亚克力透出；可用 `ThemeManager::SetSurfaceOpacity()` 全局调整，或用元素 `SetSurfaceOpacity()` / Provider `Surface.Opacity` 单独覆盖。
- **跟随系统**：深浅色 + 强调色，监听 `WM_SETTINGCHANGE` / `WM_THEMECHANGED` / `WM_DWMCOLORIZATIONCOLORCHANGED` / `WM_SYSCOLORCHANGE`。
- **显式设色优先**：`MarkUserColor` 标记后主题不再覆盖；`ThemeManager::Map` 做色差重映射。
- **RAII 钩子**：`RegisterHook` / `RegisterSubtreeApplier` 返回 `HookHandle`（析构自动断开）；切页/切标签自动重套可见子树。

### 输入、文本与无障碍

- **输入**：鼠标悬停/按下/捕获、滚轮、双击（数据视图/托盘）、键盘焦点、Tab / Shift+Tab 焦点导航、Enter/Space、Esc 关闭弹层、Shift 选区。
- **文本**：UTF-16 代理对、IME 组合输入与候选框定位、失焦重置、剪贴板、撤销/重做、拖拽选择。
- **UIA 无障碍**：`AutomationId`（自动/显式，每窗口唯一）、按角色暴露 Pattern、`ElementProviderFromPoint` 先子后父、`RangeValue` 等；provider 缓存/context 生命周期与 COM 回调线程同步。
- **调试/自动化通道**：`SetDebugEnabled`、命令 1~23（窗口/元素树/文本/焦点/高亮/统计/主题）、统一日志、`UIZSignals::Error`、配套 `ZufyUIDebugger`。

### 动画

- `detail::EaseOutCubic` / `EaseInOutCubic`，时长驱动、到点精确结束。
- 悬停、展开、指示条、页面转场、平滑滚动、开关、进度、滑块、SplitView 折叠/展开。
- 动画元素集合管理：析构自动摘除，避免悬垂。

### 信号与线程

- **ZSignal / Connection / ConnectionGroup**：`Connect` 自动断开、`Fire` 快照遍历、异常安全。
- **三种分发**：当前线程 / 新线程 / UI 线程。
- **全局信号**：`UIZSignals::ThemeChanged` / `ThemeReapply` / `LayoutInvalidated` / `DrawOverlay` / `ElementCaptureRequest` / `Error` 等。

### 链式构造 DSL（可选）

- `Ref<T>`：`with / on / add / apply`；`Make / Wrap / Col / Row / Grid`；`Cell(row,col,...)` 坐标。
- 各控件短工厂 + `make_*` 无歧义别名；SFINAE 门控的尺寸/权重/配色/间距/对齐/数据视图/菜单糖。
- `dsl::App()` / `WindowApp`：链式配置、`hidden`、窗口信号、自动 `Show()`、`run()`。
- `src/tests/modules/`：按核心布局、异步、控件、样式安全、信号、Flyout、输入控件、专业绘图拆成 8 个独立测试 EXE；共享 `test_pch.h` 预编译头，脚本首次编译后各模块只编译自身 `.cpp`，并并行执行、分别保留日志。当前 x64/x86 的 Release/Debug 四配置各执行 16468 项检查；不显示可见窗口（`UIThread` 与窗口平台测试使用隐藏窗口）。

### 工程、工具与示例

- Visual Studio 解决方案/工程；任意工具集，C++20；支持 x64 / x86。
- `tools/build.ps1`（补 BOM → 构建 demo + Debugger → 跑自检）、`run_tests.ps1`、`check_repo.ps1`、`clean_build.ps1`、`check_api_parity.py`、`colorscan.py`。
- `src/ZufyUIDebugger`：进程外调试器（UIA + 调试通道）。
- `src/demo/ZufyUI.cpp`：28 页综合 demo（布局/控件/数据视图/图表/主题/多窗口/原生 HWND/进程外生产者/DSL/全控件总览…），兼作冒烟测试。
- 双语文档由 126 个 API 短章节（每控件/主题独立成章，推荐/警告/错误三色速查）、独立“附加信息”和“第三方贡献”大章节以及完整 CHANGELOG 组成。

</details>

> 关键词：WinUI 3、Fluent Design、Windows 11、Win32、Direct2D、DirectComposition、C++20、header-only、自绘 UI。

## 环境要求

| 项 | 要求 |
| --- | --- |
| 操作系统 | Windows 10 / 11 |
| 编译器 | Visual Studio（**任意工具集均可**，需 **C++20** 及以上） |
| Windows SDK | 10.0 及以上 |
| 源文件编码 | 仓库源码为 **UTF-8 带 BOM**（中文注释/宽字面量）；需要无 BOM 时使用下方的 [纯 ASCII 导出](#纯-ascii-导出) |
| 运行库 | 全部为系统自带（完整清单见下方），无需额外安装 |
| 第三方依赖 | 无 |

> **链接的系统库（一个不漏）**：
> - MSVC 默认：`kernel32` / `user32` / `gdi32` / `winspool` / `comdlg32` / `advapi32` / `shell32` / `ole32` / `oleaut32` / `uuid` / `odbccp32`
> - 库内 `#pragma comment(lib, ...)`：`comctl32` / `imm32` / `winmm` / `d2d1` / `dwrite` / `dwmapi` / `d3d11` / `dxgi` / `dcomp` / `dxguid` / `shlwapi` / `windowscodecs` / `uiautomationcore` / `windowsapp`
>
> 以上全部随 Windows 提供；库内已自动链接，应用工程无需再写 `#pragma` 或 `.lib`。

## 构建

1. 用 Visual Studio 打开解决方案 `src/ZufyUI.slnx`；
2. 选择配置 **Release | x64**；
3. 生成解决方案（Build Solution）；
4. 产物位于 `build\demo\x64\Release\ZufyUI.exe`，直接运行即可。

命令行构建（需要 MSBuild 在 PATH 中）：

```bash
msbuild src/ZufyUI.slnx /p:Configuration=Release /p:Platform=x64
```

> `src/demo/ZufyUI.cpp` 是一个综合演示程序（左侧导航 + 多个测试页），同时也充当框架的“冒烟测试”。真正要做自己的应用时，只需要包含头文件并写自己的 `WinMain`。

### 纯 ASCII 导出

如果你的环境对 UTF-8 BOM / 中文源码不友好（CI、旧工具链、代码审查、某些编辑器），可以生成一份纯 ASCII 副本：

```powershell
python tools/export_ascii.py --force
```

- 输出到 `temp/ascii/`（整个 `temp/` 已在 `.gitignore` 中排除，不会提交）。
- 所有源文件为纯 ASCII、无 BOM；中文注释替换为空格。
- 字符串/字体里的非 ASCII 用 `\uXXXX`（宽字符）或 UTF-8 八进制转义（窄字符）保留，运行时文本不变。
- 需要英文/自定义文本：编辑 `tools/ascii_map.json`；`--strings ascii` 把未映射文本替换为 `?`。
- 详见生成目录的 `README.md` 与 `EXPORT_REPORT.txt`。

## 工程、脚本与项目结构

> 目标：打开仓库就能判断“源码在哪、产物去哪、缓存能不能删、改完到底跑哪个脚本”。`src/` 与 `docs/` 是权威源；`build/`、`temp/` 都是可重建产物且不入库。

### 目录职责

| 路径 | 作用 | 是否提交 |
|---|---|---|
| `src/include/` | 全部公共头文件（`ZufyUI.h`、`ZufyUIWidgets.h`、`ZDataViewer.h` 等）；使用库时把此目录加入包含路径 | 是 |
| `src/demo/` | Gallery Demo 的 `ZufyUI.cpp`、`pch.h/cpp`、`resource.h`、`ZufyUI.rc`、`ZufyUI.ico`、`small.ico` | 是 |
| `src/tests/` | 测试公共设施：`test_pch.h/cpp`（共享 PCH）、`test_harness.h`（CHECK / PumpUntil / 独立运行入口） | 是 |
| `src/tests/modules/` | 按模块拆分的 8 个测试源：core-layout、async、controls、style-safety、signals、flyout、input-controls、professional | 是 |
| `src/ZufyUIDebugger/` | 进程外调试器（UIA + 调试通道）的工程与源码 | 是 |
| `src/ZufyUI.slnx`、`src/ZufyUI.vcxproj` | 解决方案与 Demo 工程入口 | 是 |
| `tools/` | 构建、测试、诊断、文档和发布辅助脚本；脚本统一用 `$PSScriptRoot`/相对路径定位仓库 | 是 |
| `docs/src/` | API、附加信息、第三方贡献的 Markdown 源：`API*.md`、`APPENDIX*.md`、`CONTRIBUTORS*.md` | 是 |
| `docs/site/` | 由 `tools/build_docs.py` 生成的正式静态文档站，发布时整体同步到 gh-pages | 是 |
| `docs/snippets/` | 文档代码样例（如最小可运行程序 `minimal.cpp`） | 是 |
| `docs/images/` | README/文档使用的截图素材 | 是 |
| `docs/diagrams/` | 图表/截图源程序与说明 | 是 |
| `docs/dev/` | 历史交接文档与开发经验（`HANDOFF.md`，路径以当前 AGENTS 为准） | 是 |
| `docs/` 根文件 | `site.json` 站点配置、`README.md` 文档入口、`pitfalls.md` 易错点、`community-feedback.md` 反馈记录、站点图标 | 是 |
| `build/demo/<平台>/<配置>/` | Demo 构建结果：`ZufyUI.exe`、Debug PDB、`SystemDump/` | 否 |
| `build/debugger/<平台>/<配置>/` | `ZufyUIDebugger.exe` 及其 Debug PDB | 否 |
| `build/obj/<项目>/<平台>/<配置>/` | MSBuild 生成的 `.obj/.tlog/.pch` 等中间文件 | 否 |
| `build/tests/bin/<平台>/<配置>/` | 8 个测试模块编译出的独立 EXE（四配置共 32 个） | 否 |
| `build/tests/symbols/<平台>/<配置>/` | 测试模块的 Debug PDB（与 EXE 分开放） | 否 |
| `build/tests/logs/<平台>/<配置>/<run-id>/` | 每次运行的逐模块 stdout/stderr 与 `compile/` 编译日志 | 否 |
| `build/tests/results/<平台>/<配置>/` | 每次运行的 `summary.txt`、`latest.txt`、`latest-log.txt` | 否 |
| `build/tests/helpers/` | 预留给测试辅助程序，和测试 EXE/日志/符号隔离 | 否 |
| `temp/test-cache/<平台>/<配置>/` | 共享测试 PCH、模块 `.obj`、哈希戳，供增量编译复用 | 否 |
| `temp/ascii/` | `export_ascii.py` 默认生成的纯 ASCII 临时分发副本 | 否 |
| `.github/`、`.gitee/` | GitHub/Gitee 的 Issue/PR 模板与 GitHub Actions CI | 是 |
| 仓库根文件 | `AGENTS.md` 工程/协作硬规则、`TODO.md` 权威待办、`CHANGELOG*.md`、`README*.md`、`THIRD_PARTY_NOTICES.md`、`LICENSE` | 是 |

`build/` 只允许出现 `demo/`、`debugger/`、`obj/`、`tests/` 四个顶层分类；缓存只放 `temp/`。旧实验目录、`final*`、`provider-test*`、源码和散落日志不进入 `build/`，`tools/check_repo.ps1` 会拦截违规顶层条目。

### 所有脚本与工具

| 文件 | 作用 |
|---|---|
| `tools/build.ps1` | 一键工程入口：BOM 检查 → 构建 Demo → 构建 ZufyUIDebugger → 调用测试脚本；支持 `-Configuration Release/Debug`、`-Platform x64/x86`、`-SkipDebugger`、`-SkipTests`、`-ForceTestRebuild` |
| `tools/run_tests.ps1` | 多模块测试构建与运行器：共享 PCH 缓存、按模块增量编译、并行运行、失败隔离、日志/结果保留；支持 `-Suite`、`-ListSuites`、`-BuildOnly`、`-ForceRebuild`、`-MaxParallel`、`-BuildParallel` |
| `tools/check_repo.ps1` | 发布/提交前质量门禁：API 中英代码块 parity、BOM、目录布局、`build` 卫生、PowerShell ASCII/语法、Python 语法、diff 空白、`docs/site` 内部链接扫描；可加 `-SkipDocs` 快跑 |
| `tools/clean_build.ps1` | 安全清理 `build/`（加 `-IncludeTemp` 同时清理 `temp/`）：确认进程未占用并校验删除路径均在目标目录内 |
| `tools/ensure_bom.ps1` | 给缺 BOM 且含非 ASCII 的 C++/PowerShell 源码补 UTF-8 BOM；`-Check` 只检查不写入，`-Root` 可指定根目录 |
| `tools/configure_dumps.ps1` | 管理员 PowerShell 下把 WER `LocalDumps\ZufyUI.exe` 的 `DumpFolder` 指到 `build/demo/<平台>/<配置>/SystemDump/`，保留既有 DumpCount/DumpType；非管理员会提示目标路径并退出 2 |
| `tools/vs_tools.ps1` | 供其他脚本 dot-source 的 VS 工具链定位函数：通过 vswhere / `VSINSTALLDIR` 解析 VS、MSBuild 与 `vcvars*.bat`，不写死安装路径 |
| `tools/build_docs.py` | 文档站包装器：读取 `src/include/ZufyUI.h` 版本、选 `docs/site.json`、调用通用 md2html，并固定输出到 `docs/site/`；支持 `--lang zh/en/both` |
| `tools/check_api_parity.py` | 校验 `docs/src/API.md` 与 `API.en.md` 各章节代码块的方法集合与行数一致 |
| `tools/export_ascii.py` | 生成纯 ASCII、无 BOM 的临时源码/文档导出（默认 `temp/ascii/`）；保留字符串转义并输出 `EXPORT_REPORT.txt` |
| `tools/make_icon.py` | 生成 `docs/icon.{png,ico,svg}` 与 `src/demo/{ZufyUI.ico,small.ico}` 草稿图标 |
| `tools/colorscan.py` | 扫描硬编码主题色分布，辅助审查颜色 token 覆盖 |
| `tools/ascii_map.json` | `export_ascii.py` 使用的中文字符串/字体名替换映射 |
| `tools/color_inventory.md` | 历史硬编码颜色审计快照（只读参考，不参与运行时） |

### 常用工程命令

```powershell
# 构建 + Debugger + 完整测试（Release x64）
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64

# 只跑某个 suite；脚本只启动匹配模块
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite flyout

# 列出全部 39 个 suite / 只编译不运行
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -ListSuites
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -BuildOnly

# 提交前快速门禁 / 彻底清理构建与缓存
powershell -ExecutionPolicy Bypass -File tools/check_repo.ps1 -SkipDocs
powershell -ExecutionPolicy Bypass -File tools/clean_build.ps1 -IncludeTemp

# 重新生成文档站（固定写回 docs/site）
python tools/build_docs.py --out-dir docs/site --md2html ..\md2html\zufydocs.py
```

## 版本历史

> 当前版本：**2.1.1**（以 `src/include/ZufyUI.h` 的 `ZufyUI_VERSION_STRING` 为准）。
> 只列“大概更新/修复了什么”（名词级）；完整逐项说明见 [CHANGELOG.md](CHANGELOG.md)。

- **2.1.1**：工程化整理与稳定性版本。公共头归位 `src/include/`，仓库收口为 `src/`、`build/`、`docs/`、`tools/` 与忽略的 `temp/` 缓存目录；Demo/Debugger/中间文件/测试 EXE/PDB/日志/结果分目录；39 个 suite 拆成 8 个模块测试 EXE，共享 PCH、增量缓存、并行运行与独立日志；补齐 `SetData` 所有权边界修复（参考 **whrct22（gitee）** 社区分支 commit `dbd351c`）、本地可执行文件旁 dump、质量门禁与 CI。
- **2.1.0**：最近一次社区能力同步参考自 **whrct22（gitee）** 维护的 ZufyUI 社区分支（<https://gitee.com/whrct22/ZufyUI>），按社区版八层计划完成纯指令式适配：三阶段 `PaintOverride`、径向/位图/自定义 Brush、Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、完整表单与通用控件、专业数据/文档控件、DrawSurface/VectorGeometry、SystemTray 与独立文件表单；感谢 whrct22（gitee）的贡献。官方主线未引入声明式 UI、绑定、响应式布局或旧系统渲染回退。
- **2.0.1**：新增应用级 / 单窗口截屏保护（`DisplayAffinity`）与可恢复的无边框全屏；演示加入隐私三态选择、全屏按钮、F11 / Esc。
- **2.0.0**：新增资源 / 模板 / 状态三层 `StyleProvider` 与 Fluent/Gallery/厂商渐变示例；Card 支持整卡交互、默认不缓存和 `Filled/Outer/OuterInner` 三种阴影；大表面默认 40% 透明度；Row/ComboBox/ScrollViewer 的宽度约束、滚动条特判、滚轮后 Hover 刷新与旧式指数平滑统一修复。
- **1.31.0**：TableView 精确单元格命中、无滚动恢复选择和滚动偏移读写；Label 动态文本缓存失效修复；ComboBox 下拉几何/命中/宽度统一；菜单 Home/End 与行内方向键跳过不可用项。
- **1.30.0**：右键菜单支持 Row 横向行（2–6 列、Inline/IconTop、Equal/ContentFit、独立图标/禁用/danger/快捷键/子菜单），新增“右键菜单行”压力测试页。
- **1.29.2**：自定义标题栏默认显示标题文字和图标（`SetIcon` 同步自定义栏，`SetAppIcon` 补窗口类图标）；Card 默认不再播放悬停动画（需显式启用）；ComboBox 展开层按覆盖层优先命中；正常释放捕获不再误触发指针取消；数据视图列宽变化会失效缓存。
- **1.29.1**：修复 PageHost EaseOut 反向跳动、动画中命中错位、动画中删页旧索引；接线 `OnPointerCancel`（OLE 拖出豁免）；菜单等非标准窗口恢复 `Opening/Opened`。
- **1.29.0**：窗口过渡与指针/焦点反馈（光标状态、TextBox/ComboBox/Slider、数据视图滚动条）、菜单回调排队与 PageHost 反向导航、字体继承与布局修正；API 文档清理第 8 章标题和乱码。
- **1.28.0**：非阻塞 Present / 高刷新帧节拍（opt-in）、私有 DirectWrite 字体集合、UIA provider 生命周期收口（根 provider 断开、WM_DESTROY 清理事件映射）、菜单默认同步非阻塞与帧节拍。
- **1.27.3**：窗口弹出行为（居中 owner/屏幕、owner 跟随移动、移动边界、关闭原因/拦截、标题栏按钮同步、首帧稳定）。
- **1.27.2**：窗口裸指针/UIA 崩溃修复；TreeView 末列自动补宽；SplitView 按钮方向/禁用态与全页面滑动切换；托盘点击回退；Drawer 关闭刷新；Card margin；密码框眼睛按钮；MessageBox 高度修复。
- **1.27.1**：停用实验性独立渲染线程；右键菜单适配非 DWM chrome；修复菜单栏残留 hover、标题栏隐藏/原生标题栏切换后的菜单位置；resize 时同步出帧，避免布局已更新但画面透明；文档清理。
- **1.27.0**：Win10 Acrylic host backdrop；Win10/Win11 自定义边框与 Snap 阴影修复；`RenderDriver` / WARP 切换与状态栏设备显示；删除公开圆角 API；标题栏字形/最大化状态/拖动动画优化。
- **1.26.0**：布局测量契约（Grid/Row/Column/Card/Page/ScrollViewer、显式尺寸与 Fill）；ToggleSwitch 拖动切换；Slider 拖动跟手/吸附缓动；Expander 首次展开与折叠再展开修复；UIA provider 生命周期/CFG 崩溃修复；全控件总览页与 280 项自检。
- **1.25.0**：`Drawer` 侧边抽屉（Overlay / Push / Permanent、四边、圆角遮罩、面板阴影、Esc）；`Window::AddKeyHandler`；信号专项测试与测试改名；`ScrollViewer` 出血跟随内容 bleed。
- **1.24.0**：信号生命周期（原子存活、队列任务取消、`ZSignal` 非移动）；接收者上下文（`ConnectionOwner`、`UIElement/Window::Connect`）；`ConnectWeak`；成员函数指针改走自由 `Connect`。
- **1.23.3**：Button 富文本 / 自定义内容 + 下拉模式（Split / Dropdown / Menu）；`SetBackdrop` 默认不再盖住亚克力/云母；ListView 行高除零修复。
- **1.23.2**：Debug 配置补 `/bigobj`（x64/x86）；全量 Release/Debug 构建通过。
- **1.23.1**：`PageHost` 测量页面；README/docs 分层；Debugger 入仓；构建脚本去绝对路径；ASCII 导出；WinUI 3 / Fluent Design 图标与文档。
- **1.23.0**：`HwndView` 原生窗口宿主；`Window` 外部视觉挂载；浮窗同步/性能；`NumberBox` 错误态；数据视图填充。
- **1.22.1**：布局溢出/对齐；IME/代理对；无障碍 id/命中；焦点框主题；pch/MarkUserColor。
- **1.22.0**：API 债（默认参数拆重载、`make_*`、`SetScrollableContent`、`HookHandle`）；MessageBox 首击；ScrollViewer 滚动链；SplitView 展开缓动。
- **1.21.0**：SplitView 折叠；渲染/布局/图表修复；demo 首页/菜单/状态栏；动画口径统一。
- **1.20.0**：DSL `root`/`add`/`Cell`/`apply`/`Wrap`；`WindowApp` 扩面；`build.ps1`；DSL 测试。
- **1.19.7**：图表滚动条；NumberBox 滚轮；动画集合悬垂；`Menu::ShowAt`；布局 spacing；数据视图释放；IME；`TODO.md`。
- **1.19.6**：ListView 勾选框命中；Label 换行宽度；版本单一来源。
- **1.19.5**：DSL `App`/`WindowApp` + SFINAE 糖 + 图表组合。
- **1.19.4**：DSL 链式构造；CheckBox 标签裁切；数据视图缓存签名；图表 fill 回退。
- **1.19.3**：主题系统 + 跟随系统 + 实例显式色优先。
- **1.19.2**：MenuBar / StatusBar；Menu `onClosed`。
- **1.19.1**：TextEdit 撤销/重做；拖放；ScrollViewer 视口测量；`Label::SetImageFit`。
- **1.19.0**：拖放；`Expander`/`SettingsList`；ComboBox 箭头；图表。
- **1.18.1**：文档/配图更新。
- **1.18.0**：图表 `ZufyUICharts.h`；`TextEdit`；`PageHost` 延迟释放；文档重整。
- **1.17.0**：UIA；调试通道；布局权值；Label/Button 自动 ToolTip；TreeView 背景/滚动；标题栏 Pin。
- **1.15.0**：数据视图虚拟化；跨线程收口；ComboBox 源索引。

> 更早版本（≤ 1.14）见 [CHANGELOG.md](CHANGELOG.md)。

## 路线图

如果你对本库有需求（新控件、平台集成、性能/兼容性等），欢迎提交 [Issue](https://github.com/zhc9968/ZufyUI/issues)（[Gitee](https://gitee.com/zhc9968/ZufyUI/issues)）；作者会尽快响应，通常 3–4 天内。

## 文档

- 在线文档站点：<https://zhc9968.github.io/ZufyUI/>
- API 参考（中文，126 个短章节）：<https://zhc9968.github.io/ZufyUI/docs/api/>
- API Reference (English)：<https://zhc9968.github.io/ZufyUI/docs/en/api/>
- 源文件：[docs/src/API.md](docs/src/API.md) / [docs/src/API.en.md](docs/src/API.en.md)（站点入口：<https://zhc9968.github.io/ZufyUI/docs/>）

## 第三方代码与致谢

- **v2.1.1 拖放所有权边界修复**：`IDataObject::SetData` 在 `fRelease=TRUE` 的失败路径释放 `STGMEDIUM` 的边界处理参考自 **whrct22（gitee）** 维护的 ZufyUI 社区分支 commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`（<https://gitee.com/whrct22/ZufyUI>，MIT）。官方版手工适配为函数作用域 RAII，并补充空 `FORMATETC`、`tymed` 不匹配、缓冲区不足、`fRelease=TRUE/FALSE` 的独立回归断言；**感谢 whrct22（gitee）的贡献！**
- **v2.1.0 最近一次社区能力同步**：Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、表单/通用/专业控件、DrawSurface/VectorGeometry、SystemTray、PathPicker/FileDropZone 等八层指令式能力的规划、API 形状与交互参考并手工适配自 **whrct22（gitee）** 维护的 ZufyUI 社区分支：<https://gitee.com/whrct22/ZufyUI>（MIT）。这些代码没有整包照搬，仍按官方主线的纯指令式结构和主题 Provider 体系重新审核实现。**感谢 whrct22（gitee）的贡献！**
- 窗口弹窗行为（`Placement`/`MoveBounds`/`CloseReason`、owner 跟随与移动边界、关闭拦截、`DefaultTitleBar` 按钮联动、弹窗首帧）参考并适配自 **whrct22（gitee）** 的 ZufyUI 分支（MIT，早期 commit `33c9d7e`，<https://gitee.com/whrct22/ZufyUI>）。
- 完整来源、作者与许可证声明见 [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md)。

## 关于

ZufyUI 原名 `ZUI`（避免与其他同名项目冲突）。



## 许可证

本项目采用 **MIT** 许可证，详见 [LICENSE](https://github.com/zhc9968/ZufyUI/blob/master/LICENSE)。
