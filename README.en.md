<div class="zf-readme-hero" align="center">
  <h1 align="center">ZufyUI</h1>
  <p class="zf-readme-lead"><strong>Native Windows UI in C++. Live layout changes with JSON.</strong></p>
  <p>Header-only C++20 &nbsp; · &nbsp; Windows 10 / 11 &nbsp; · &nbsp; Direct2D + DirectComposition</p>
  <p class="zf-readme-actions"><a href="https://github.com/zhc9968/ZufyUI/releases"><strong>Releases</strong></a> &nbsp; · &nbsp; <a href="https://zhc9968.github.io/ZufyUI/en/">Documentation</a> &nbsp; · &nbsp; <a href="https://zhc9968.github.io/ZufyUI/en/api/">API reference</a> &nbsp; · &nbsp; <a href="README.md">简体中文</a></p>
</div>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/showcase-night.png">
  <img alt="ZufyUI gallery with shortcuts to a device dashboard, forms, charts and window materials" src="docs/images/showcase-home.png" width="100%">
</picture>

**One set of native controls, two ways to build.** Assemble a window in C++, or keep the layout in JSON and the behavior in C++. Both paths create the same `Button`, `TableView` and custom controls. The core ships as headers, with no third-party UI dependency or separate ZufyUI DLL.

> **Version guide** · The screenshots show the development branch. Build `master` for the declarative gallery, hot reload and designer. The v2.5.1 download includes the imperative demo.

## Explore the gallery

Install the Visual Studio desktop C++ workload and Windows SDK. Open an **x64 Developer Command Prompt** at the repository root.

```bat
msbuild src\ZufyUIDeclarativeDemo\ZufyUIDeclarativeDemo.vcxproj /p:Configuration=Release /p:Platform=x64
build\declarative-demo\x64\Release\ZufyUIDeclarativeDemo.exe
```

Two places to start in the 30-page gallery.

| Device dashboard · Filter and page | Line chart · Inspect a data point |
| --- | --- |
| ![Light device dashboard](docs/images/showcase-devices.png) | ![Dark service metrics chart](docs/images/showcase-chart.png) |
| Select 在线 (online), then change pages. Widen the window to see the last column fill the extra space. | Hover over the lines to compare two monthly metrics. Click 刷新数据 to refresh the series. |

Edit the subtitle in [the home page JSON](https://github.com/zhc9968/ZufyUI/blob/master/src/ZufyUIDeclarativeDemo/ui/pages/01_home.json) and save. The running window updates. Try removing a comma. A parse error leaves the last valid page on screen.

## Build a counter

### Create the controls in C++

Add `src/include` to your include path. Save this as `counter.cpp` in the repository root.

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

### Move the layout to JSON and keep the C++ callback

Save `counter.json` in the working directory. Replace `counter.cpp` with the second listing below and rebuild once with the same command.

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

Click twice to reach **2**. With the window open, change `+1` in the JSON to `Add one`, save and click again. The result is **3**. C++ owns the count while `Watch` reloads the layout.

## How it works on the desktop

**Update distant regions together.** A caret can blink on the left while a progress bar advances on the right. Opt into `PartialWhenSafe` to keep separate dirty regions, reuse cached controls and replay the scene once for one `Present1` call. The default limit is four rectangles. Uncertain damage falls back to a full repaint. The initial mode is `FullFrame`.

**Restyle controls without rewriting input.** Start with Fluent and use `StyleProvider` to recolor a single part or replace an entire control’s drawing. The control still handles keyboard navigation, scrolling, hit testing and UI Automation.

**Integrate existing code.** Expose properties and signals from a custom `UIElement` with `RegisterComponent<T>`. Embedded windows in `HwndView` follow HWND airspace and stacking rules. The WebView2 example needs its runtime. Mica and Acrylic depend on system support.

**Threading and lifetime.** Keep windows, control trees and bindings on the UI thread. Construct the window before the runtime so the runtime can disconnect its watcher before the window is destroyed.

## Where to go next

| Goal | Start here |
| --- | --- |
| Find a control or window API | [API manual](docs/src/API.en.md) · [Build and CMake](docs/ENGINEERING.en.md) |
| Use responsive layouts, bindings and custom components | [Runtime](https://github.com/zhc9968/ZufyUI/blob/master/docs/DECLARATIVE.md) · [Gallery guide](https://github.com/zhc9968/ZufyUI/blob/master/src/ZufyUIDeclarativeDemo/README.md) |
| Edit a page or inspect the element tree and frame stats | [Designer](https://github.com/zhc9968/ZufyUI/blob/master/docs/DESIGNER.md) · [Debugger](https://github.com/zhc9968/ZufyUI/blob/master/src/ZufyUIDebugger/ZufyUIDebugger.cpp) · [MCP (experimental, read-only by default)](https://github.com/zhc9968/ZufyUI/blob/master/src/ai/mcp/README.md) |
| Persist settings or check release measurements | [SettingsStore](https://github.com/zhc9968/ZufyUI/blob/master/docs/SETTINGS.md) · [Measurements](docs/RELEASE_METRICS.en.md) · [Changelog](CHANGELOG.en.md) |

## Credits and license

Thanks to **whrct22（gitee）** for maintaining the [ZufyUI community fork](https://gitee.com/whrct22/ZufyUI) (MIT). We selectively ported and adapted the JSON runtime, responsive layout, ViewModel and hot reload from `21dfaf83`. The designer, MCP workflows and settings backup and migration model also draw on that work.

Earlier contributions cover popups, Flyout, hit testing and input layers, data sources, form and professional controls, vector drawing, tray and file integration, drag-and-drop ownership fixes and modularization. The browser demo uses the Microsoft WebView2 SDK. See [Contributors](docs/src/CONTRIBUTORS.en.md) · [Third-party notices](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md).

**ZufyUI** (formerly ZUI) · [MIT](https://github.com/zhc9968/ZufyUI/blob/master/LICENSE)
