<div class="zf-readme-hero" align="center">
  <h1 align="center">ZufyUI</h1>
  <p class="zf-readme-lead"><strong>A header-only C++20 UI framework for Windows 10 and 11</strong></p>
  <p>Direct2D &nbsp; · &nbsp; DirectWrite &nbsp; · &nbsp; DirectComposition</p>
  <p class="zf-readme-actions"><a href="https://github.com/zhc9968/ZufyUI/releases"><strong>Releases</strong></a> &nbsp; · &nbsp; <a href="https://zhc9968.github.io/ZufyUI/en/">Documentation</a> &nbsp; · &nbsp; <a href="https://zhc9968.github.io/ZufyUI/en/api/">API reference</a> &nbsp; · &nbsp; <a href="README.md">简体中文</a></p>
</div>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/showcase-night.png">
  <img alt="ZufyUI gallery with shortcuts to a device dashboard, forms, charts and window materials" src="docs/images/showcase-home.png" width="100%">
</picture>

You can create controls directly in C++ or load their layout from JSON with the optional declarative runtime. Both paths use the same C++ classes. For example, a `TableView` defined in JSON is available through `runtime.Native<TableView>(id)`, so the host can supply its data source and editors.

Add `src/include` to the include path. The core requires no separate ZufyUI DLL. Integrations such as WebView2 are optional.

## Declarative demo

The screenshot above shows the declarative gallery on `master`. The v2.5.1 release includes the imperative demo. To build the current gallery, install the Visual Studio desktop C++ workload and Windows SDK. Run these commands in an **x64 Developer Command Prompt** at the repository root.

```bat
msbuild src\ZufyUIDeclarativeDemo\ZufyUIDeclarativeDemo.vcxproj /p:Configuration=Release /p:Platform=x64
build\declarative-demo\x64\Release\ZufyUIDeclarativeDemo.exe
```

The gallery keeps each of its 30 pages in a separate file under `ui/pages/`. Save a change to the subtitle in [the home page JSON](https://github.com/zhc9968/ZufyUI/blob/master/src/ZufyUIDeclarativeDemo/ui/pages/01_home.json) to reload the page. A syntax error leaves the last valid page on screen.

| Device dashboard · Light | Line chart · Dark |
| --- | --- |
| ![Filter devices by status and page through latency readings](docs/images/showcase-devices.png) | ![Monthly sessions and response metrics](docs/images/showcase-chart.png) |
| Filter by connection status and page through latency readings by location. | Hover over the curves to compare two metrics for the same month. |

## Controls and windows

These four sets of screenshots come from the imperative demo. The declarative gallery uses the same controls with a different page layout.

### Themes and StyleProvider

The three screenshots show the same page. Compare the button colors, text box borders and switch fills under the default Fluent provider, a gradient provider and the Gallery provider.

![Buttons, text boxes and switches rendered by the Fluent, vendor gradient and Gallery providers](docs/images/promo-theme.en.png)

Call `Window::SetStyleProvider` to style a single window. Override a resource or a part’s state for a color change. Implement `PaintOverride` to draw the background, content or overlay yourself. Controls continue to handle layout, hit testing, scrolling and animation timing.

### Data views and Flyout editors

The screenshot shows a name field being edited in a `TableView`. The editor opens in a separate `Flyout`. If validation or submission fails, the editor stays open with the input and error message in place.

![TableView with grouped actions and an open Flyout beside the name cell](docs/images/promo-data.en.png)

- **Editing and persistence** · Use `SetColumnEditorFactory` to supply an editor for a particular column, `SetEditValidator` to check input and `SetEditCommitter` to write changes to the application’s model.
- **Column sizing** · The last column of a `TableView`, `DataGrid` or multi-column `TreeView` takes up unused viewport width by default. Call `SetStretchLastColumn(false)` to keep the configured widths.

### Native windows and WebView2

The same WebView2 controller displays all four pages. ZufyUI draws the address bar, load button and navigation status. WebView2 renders the web content.

![WebView2 in HwndView displaying example.com, Bilibili, YouTube and Google](docs/images/promo-hwnd.en.png)

`HwndView` keeps an existing HWND in sync with layout, visibility and viewport clipping. Child windows have their own stacking rules. Ordinary custom-drawn controls cannot paint over the web content. The example reserves a separate row for the toolbar so that it stays visible. Running it requires the WebView2 Runtime.

### Charts and data points

The circles on this `LineChart` mark the original samples. The curve connects adjacent points and the translucent fill extends to the zero baseline. When comparing several series, you can turn off the fill and keep the markers and hover tooltips.

![LineChart showing monthly visits, downloads and registrations](docs/images/promo-charts.en.png)

`SetSmooth`, `SetAreaFill` and `SetShowMarkers` control these options independently. Smoothing only changes the connecting lines. To read a monthly value, hover over the point or enable data labels with `SetShowValues(true)`.

## Rendering and partial updates

A caret can blink on the left while a progress bar advances on the right. The content between them may be unchanged. ZufyUI handles this at both the control and window levels.

1. **Control cache** · A control can reuse its offscreen bitmap while the cache is valid. When the control moves, both its old and new positions need updating.
2. **Damage calculation** · The window compares content revisions, transforms and clipping in successive `PaintPlan` snapshots. It converts changed bounds to physical pixels, expands them to cover antialiased edges and merges intersecting regions.
3. **Presentation** · For a partial frame, the window restores each background region, draws the scene once through a geometry mask for multiple regions and submits them in one `Present1` call. The default limit is four rectangles. The window repaints in full if it cannot determine the bounds or the combined area reaches the threshold.

The default mode is `FullFrame`. To enable partial updates, set the policy after creating the window.

```cpp
auto policy = window.GetPresentDamagePolicy();
policy.mode = ZufyUI::Window::PresentDamageMode::PartialWhenSafe;
window.SetPresentDamagePolicy(policy);
```

Read `window.GetPresentDamageStats()` before and after an interaction. Compare the changes in `framesPartialAccepted`, `framesFull` and `dirtyRectsSubmitted`. See [release measurements](docs/RELEASE_METRICS.en.md) for historical results and test conditions.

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

Keep window, control and binding operations on the UI thread. The example creates the window before the runtime so the runtime can stop watching the file before the window is destroyed. To expose a custom `UIElement` to JSON, declare its properties and signals with `RegisterComponent<T>` and retain the registration token returned by `Commit()`.

## Documentation and tools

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
