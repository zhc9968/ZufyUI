<div class="zf-readme-hero" align="center">
  <h1 align="center">ZufyUI</h1>
  <p class="zf-readme-lead"><strong>面向 Windows 10 / 11 的 C++20 纯头文件 UI 框架</strong></p>
  <p>Direct2D　·　DirectWrite　·　DirectComposition</p>
  <p class="zf-readme-actions"><a href="https://github.com/zhc9968/ZufyUI/releases"><strong>下载稳定版</strong></a> &nbsp; · &nbsp; <a href="https://zhc9968.github.io/ZufyUI/">在线文档</a> &nbsp; · &nbsp; <a href="https://zhc9968.github.io/ZufyUI/api/">API 参考</a> &nbsp; · &nbsp; <a href="README.en.md">English</a></p>
</div>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/showcase-night.png">
  <img alt="ZufyUI 声明式组件展厅，首页可直接打开设备工作台、表单、图表和窗口材质" src="docs/images/showcase-home.png" width="100%">
</picture>

ZufyUI 的控件可以直接在 C++ 中创建，也可以由可选的声明式运行时从 JSON 加载。两种方式使用相同的控件类。比如 JSON 中的 `TableView`，在 C++ 中可以通过 `runtime.Native<TableView>(id)` 取回实例，设置数据源和编辑器。

核心库只需添加 `src/include` 包含目录，无需单独编译或分发 ZufyUI DLL。WebView2 等外部组件按需接入。

## 声明式 Demo

首页截图来自 `master` 分支的声明式组件展厅。v2.5.1 发布包附带的是命令式 Demo。构建当前展厅需要 Visual Studio 的桌面 C++ 工作负载和 Windows SDK。在仓库根目录打开 **x64 开发者命令提示符**，运行以下命令。

```bat
msbuild src\ZufyUIDeclarativeDemo\ZufyUIDeclarativeDemo.vcxproj /p:Configuration=Release /p:Platform=x64
build\declarative-demo\x64\Release\ZufyUIDeclarativeDemo.exe
```

展厅的 30 个页面分别保存在 `ui/pages/` 下。修改[首页 JSON](https://github.com/zhc9968/ZufyUI/blob/master/src/ZufyUIDeclarativeDemo/ui/pages/01_home.json) 中的副标题并保存，窗口会自动更新。文件有语法错误时，窗口保留上一次成功加载的页面。

| 设备工作台 · 浅色 | 折线图 · 深色 |
| --- | --- |
| ![按状态筛选设备并分页查看延迟](docs/images/showcase-devices.png) | ![查看各月会话量和响应达标情况](docs/images/showcase-chart.png) |
| 按连接状态筛选设备，翻页查看各地节点的延迟。 | 沿曲线移动鼠标，查看同一个月的两项指标。 |

## 控件与窗口

下面四组图取自命令式 Demo，保留了当时的界面和操作状态。对应的控件也可以在声明式展厅中使用。

### 主题与 StyleProvider

三张截图使用同一棵控件树。切换 Provider 后，按钮从纯色变为渐变，输入框的边框和开关的填充也随之变化。

![同一组按钮、输入框和开关在默认 Fluent、厂商渐变和 Gallery 三种 Provider 下的外观](docs/images/promo-theme.zh.png)

要给一个窗口单独换肤，调用 `Window::SetStyleProvider`。只改配色时可以覆盖资源或部件状态，需要自绘背景、内容或叠加层时可以实现 `PaintOverride`。布局、命中测试、滚动和动画计时仍由控件负责。

### 数据视图与浮窗编辑

图中正在编辑 `TableView` 的“姓名”单元格。编辑器在独立的 `Flyout` 中打开。校验或提交失败时，浮窗会保留输入并显示错误，用户可以直接修正。

![TableView 中的“用户 3”正在编辑，浮窗内有取消和应用按钮](docs/images/promo-data.zh.png)

- **编辑与写回**　用 `SetColumnEditorFactory` 为某一列提供编辑控件，`SetEditValidator` 校验输入，`SetEditCommitter` 负责写回应用的数据模型。
- **列宽**　`TableView`、`DataGrid` 和多列 `TreeView` 默认把视口剩余宽度分给末列。需要保留设定列宽时，调用 `SetStretchLastColumn(false)`。

### 原生窗口与 WebView2

图中四个页面使用同一个 WebView2 控制器。地址栏、加载按钮和导航状态由 ZufyUI 绘制，网页内容由 WebView2 渲染。

![HwndView 中的 WebView2 分别显示示例站、哔哩哔哩、YouTube 和 Google](docs/images/promo-hwnd.zh.png)

`HwndView` 让已有的 HWND 跟随布局调整位置、大小、可见性和视口裁剪。子窗口有独立的层叠规则，普通自绘控件无法直接覆盖网页。如果工具栏需要始终可见，可以像图中那样给它单独留一行。运行网页示例还需要 WebView2 Runtime。

### 图表与数据点

图中 `LineChart` 的圆点表示原始采样值，曲线连接相邻数据点，半透明区域填充到零基线。比较多条曲线时，可以关闭填充，保留标记和悬停提示。

![LineChart 用三条曲线展示逐月的访问、下载和注册数据](docs/images/promo-charts.zh.png)

`SetSmooth`、`SetAreaFill` 和 `SetShowMarkers` 分别控制平滑、填充和标记。平滑只改变点之间的连线。需要读出某个月的数值时，查看该点的提示或用 `SetShowValues(true)` 显示数值标签。

## 渲染与局部更新

窗口左侧的光标闪烁，右侧的进度条同时前进，中间的内容可能完全没变。ZufyUI 在控件和窗口两个层次处理这类更新。

1. **控件缓存**　未失效的控件可以复用离屏位图。控件移动时，原位置和新位置都需要更新。
2. **区域计算**　`PaintPlan` 比较前后两帧的内容版本、变换和裁剪。窗口将变化范围换算成物理像素，向外扩展以覆盖抗锯齿边缘，再合并相交区域。
3. **窗口呈现**　局部更新时，窗口逐块恢复背景，用几何遮罩一次绘制多个区域，最后通过一次 `Present1` 提交。默认最多保留 4 个矩形。无法确定变化范围或总面积达到阈值时，窗口会整帧重绘。

默认模式为 `FullFrame`。要在已有窗口中启用局部更新，可以在创建窗口后设置呈现策略。

```cpp
auto policy = window.GetPresentDamagePolicy();
policy.mode = ZufyUI::Window::PresentDamageMode::PartialWhenSafe;
window.SetPresentDamagePolicy(policy);
```

可以在操作前后分别读取 `window.GetPresentDamageStats()`，比较 `framesPartialAccepted`、`framesFull` 和 `dirtyRectsSubmitted` 的增量。历史版本的实测数据和测试环境见[版本指标](docs/RELEASE_METRICS.md)。

## 从一个计数器开始

### 直接用 C++ 创建控件

将 `src/include` 加入包含目录即可。把下面的代码保存为仓库根目录的 `counter.cpp`。

```cpp
#include "ZufyUIWidgets.h"
using namespace ZufyUI;

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    Window window;
    if (!window.Create(420, 240, L"Counter")) return 1;

    auto root = window.GetRootColumnBox();
    root->SetSpacing(12);
    auto total = std::make_shared<Label>(L"0");
    auto add = std::make_shared<Button>(L"+1");
    add->Connect(add->Clicked, [total, n = 0]() mutable {
        total->SetText(std::to_wstring(++n));
    });
    root->AddChild(total);
    root->AddChild(add);
    window.Show();
    window.Run();
    return 0;
}
```

```bat
cl /std:c++20 /EHsc /bigobj /utf-8 /DUNICODE /D_UNICODE /Isrc\include counter.cpp user32.lib gdi32.lib advapi32.lib comdlg32.lib /link /SUBSYSTEM:WINDOWS
counter.exe
```

### 把布局交给 JSON，保留 C++ 回调

把下面的 `counter.json` 放在运行目录，替换 `counter.cpp` 并用上面的命令重新编译一次。

```json
{
  "schema": "zufyui.ui.v1",
  "root": {
    "type": "ColumnBox", "id": "main", "props": { "spacing": 12 },
    "children": [
      { "type": "Label", "id": "total", "props": { "text": "0" } },
      { "type": "Button", "id": "add", "props": { "text": "+1" },
        "events": { "clicked": "increment" } }
    ]
  }
}
```

```cpp
#include "ZufyUIDeclarative.h"
using namespace ZufyUI;

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    Window window;
    if (!window.Create(420, 240, L"Counter")) return 1;

    int n = 0;
    decl::Runtime ui(window);
    ui.Action(L"increment", [&] {
        if (auto total = ui.Native<Label>(L"total"))
            total->SetText(std::to_wstring(++n));
    });
    if (!ui.Watch(L"counter.json")) {
        MessageBoxW(nullptr, ui.LastError().c_str(), L"Counter", MB_ICONERROR);
        return 2;
    }
    window.Show();
    window.Run();
    return 0;
}
```

点击两次，数字变成 **2**。保持窗口打开，把 JSON 中的 `+1` 改成“再加一”，保存后再点一次，结果是 **3**。计数由 C++ 持有，`Watch` 负责重新加载界面。

窗口、控件树和绑定都在 UI 线程上操作。示例先创建 `Window`，再创建 `Runtime`，确保 `Runtime` 在窗口对象析构前解除文件监听。自定义 `UIElement` 可以通过 `RegisterComponent<T>` 声明属性和信号，调用 `Commit()` 后保留返回的注册令牌。

## 文档与工具

| 想做什么 | 从这里开始 |
| --- | --- |
| 查询控件和窗口接口 | [API 手册](docs/src/API.md) · [工程与 CMake](docs/ENGINEERING.md) |
| 做响应式界面、绑定数据、注册控件 | [Runtime](https://github.com/zhc9968/ZufyUI/blob/master/docs/DECLARATIVE.md) · [展厅源码指南](https://github.com/zhc9968/ZufyUI/blob/master/src/ZufyUIDeclarativeDemo/README.md) |
| 编辑页面、检查元素和帧统计 | [Designer](https://github.com/zhc9968/ZufyUI/blob/master/docs/DESIGNER.md) · [Debugger](https://github.com/zhc9968/ZufyUI/blob/master/src/ZufyUIDebugger/ZufyUIDebugger.cpp) · [MCP 实验服务（默认只读）](https://github.com/zhc9968/ZufyUI/blob/master/src/ai/mcp/README.md) |
| 保存设置、核对版本和实测数据 | [SettingsStore](https://github.com/zhc9968/ZufyUI/blob/master/docs/SETTINGS.md) · [版本指标](docs/RELEASE_METRICS.md) · [更新记录](CHANGELOG.md) |

## 第三方代码与致谢

感谢 **whrct22（gitee）** 维护并分享 [ZufyUI 社区分支](https://gitee.com/whrct22/ZufyUI)（MIT）。开发版参考 `21dfaf83`，手工移植和适配了 JSON 运行时、响应式布局、ViewModel 和热重载，并参考了设计器、MCP 工作流和设置存储的备份迁移设计。官方版按模块接入，未整包引入社区工程。

历次合作还包括弹窗行为、Flyout、命中与输入层、数据源、表单和专业控件、矢量绘制、托盘与文件选择、拖放所有权修复和模块化思路。Demo 的 WebView2 示例使用 Microsoft WebView2 SDK。详见 [贡献记录](docs/src/CONTRIBUTORS.md) · [第三方声明](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md)。

**ZufyUI** （原名 ZUI） · [MIT](https://github.com/zhc9968/ZufyUI/blob/master/LICENSE)
