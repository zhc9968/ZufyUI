<div class="zf-readme-hero" align="center">
  <h1 align="center">ZufyUI</h1>
  <p class="zf-readme-lead"><strong>用 C++ 写 Windows 界面，改一行 JSON 就能看到变化。</strong></p>
  <p>C++20 纯头文件　·　Windows 10 / 11　·　Direct2D + DirectComposition</p>
  <p class="zf-readme-actions"><a href="https://github.com/zhc9968/ZufyUI/releases"><strong>下载稳定版</strong></a> &nbsp; · &nbsp; <a href="https://zhc9968.github.io/ZufyUI/">在线文档</a> &nbsp; · &nbsp; <a href="https://zhc9968.github.io/ZufyUI/api/">API 参考</a> &nbsp; · &nbsp; <a href="README.en.md">English</a></p>
</div>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/showcase-night.png">
  <img alt="ZufyUI 声明式组件展厅，首页可直接打开设备工作台、表单、图表和窗口材质" src="docs/images/showcase-home.png" width="100%">
</picture>

**一套原生控件，两种写法。** 可以用 C++ 直接组装窗口，也可以把布局放在 JSON 里，由 C++ 处理事件和数据。两条路径创建的都是同一个 `Button`、`TableView` 或你的自定义控件。核心无需第三方 UI 库，也没有单独的 ZufyUI DLL。

> **版本提示**　截图来自 `master` 开发版。要体验声明式展厅、热重载和设计器，请从源码构建。v2.5.1 发布包提供命令式 Demo。

## 先逛展厅

在仓库根目录打开 Visual Studio 的 **x64 开发者命令提示符**，安装好桌面 C++ 工具和 Windows SDK 后运行以下两行。

```bat
msbuild src\ZufyUIDeclarativeDemo\ZufyUIDeclarativeDemo.vcxproj /p:Configuration=Release /p:Platform=x64
build\declarative-demo\x64\Release\ZufyUIDeclarativeDemo.exe
```

在 30 个页面里，建议先试这两个。

| 设备工作台 · 筛选与分页 | 折线图 · 悬停读数 |
| --- | --- |
| ![浅色设备工作台](docs/images/showcase-devices.png) | ![深色服务趋势图](docs/images/showcase-chart.png) |
| 选“在线”，再翻页。拉宽窗口，观察末列如何填满剩余宽度。 | 沿曲线移动鼠标，比较每月的两组指标。点“刷新数据”再看一次。 |

打开 [首页 JSON](https://github.com/zhc9968/ZufyUI/blob/master/src/ZufyUIDeclarativeDemo/ui/pages/01_home.json)，改掉“选一个场景，亲手试试它的交互。”并保存。窗口会自动更新。试着少写一个逗号，解析失败时会保留上一次成功加载的页面。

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

## 桌面应用里的几个细节

**只更新变化的区域。** 例如窗口左侧的光标闪烁，同时右侧的进度条前进。开启 `PartialWhenSafe` 后，渲染器可以保留两处独立脏区，复用控件缓存，重放一次场景，再用一次 `Present1` 提交。默认上限为 4 个矩形，范围不确定时回退整窗。默认呈现模式是 `FullFrame`。

**外观可以换，交互保持一致。** 从默认 Fluent 主题出发，`StyleProvider` 可以只改一个部件的颜色，也能重绘完整控件。键盘导航、滚动、命中测试与 UI 自动化仍由控件处理。

**接入已有业务。** 用 `RegisterComponent<T>` 把自定义 `UIElement` 的属性和信号公开给 JSON。用 `HwndView` 嵌入已有子窗口时，需遵守 HWND 的层叠与遮挡规则。WebView2 示例另需对应运行时，Mica 和 Acrylic 的效果取决于系统支持。

**线程与生命周期。** 在 UI 线程上操作窗口、控件树和绑定。先创建 `Window`，再创建 `Runtime`，让运行时先析构并解除监听。

## 按需深入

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
