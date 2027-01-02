# ZufyUI Documentation complete documentation

> Complete API reference for the ZufyUI native-rendered Windows UI framework.

---

# README

<div class="zf-readme-hero" align="center">
  <h1 class="zf-readme-name" align="center">ZufyUI</h1>
  <p class="zf-readme-lead"><strong>Build Windows desktop interfaces in C++20</strong><br>Header-only · Direct2D + DirectComposition · C++ controls and JSON layouts</p>
  <p class="zf-readme-badges">
    <a href="https://github.com/zhc9968/ZufyUI/releases"><img src="https://img.shields.io/github/v/release/zhc9968/ZufyUI?style=flat-square&amp;label=release&amp;color=0078D6" alt="Latest Release"></a>
    <a href="https://github.com/zhc9968/ZufyUI/stargazers"><img src="https://img.shields.io/github/stars/zhc9968/ZufyUI?style=flat-square&amp;color=1F883D" alt="GitHub Stars"></a>
    <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square" alt="C++20">
    <img src="https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6?style=flat-square" alt="Windows 10/11">
    <img src="https://img.shields.io/badge/header--only-no%20build-2EA043?style=flat-square" alt="Header-only, no build">
    <img src="https://img.shields.io/badge/license-MIT-F4B942?style=flat-square" alt="MIT">
  </p>
  <p class="zf-readme-actions">
    <a href="https://github.com/zhc9968/ZufyUI/releases"><strong>Download the runnable Demo</strong></a>
    · <a href="https://zhc9968.github.io/ZufyUI/">Documentation</a>
    · <a href="https://zhc9968.github.io/ZufyUI/en/api/">API Reference</a>
    · <a href="README.md">简体中文</a>
  </p>
  <div class="zf-readme-points-wrap" align="left">
    <ul class="zf-readme-points">
      <li><img class="zf-readme-point-icon" src="docs/images/icons/header-only.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>Header-only</strong> <span>Add the include path. The core uses the Windows SDK and the C++ standard library.</span></div></li>
      <li><img class="zf-readme-point-icon" src="docs/images/icons/provider-layers.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>StyleProvider</strong> <span>Customize painting and templates while retaining control behavior and animation.</span></div></li>
      <li><img class="zf-readme-point-icon" src="docs/images/icons/native-window.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>Native windows</strong> <span>Host WebView2 or another HWND in a layout with scrolling, clipping and visibility changes.</span></div></li>
    </ul>
  </div>
  <blockquote class="zf-readme-claim">
    <p>Run the standalone gallery, or load a JSON file and edit it while the window stays open.</p>
  </blockquote>
</div>

## Project scope

ZufyUI is a **C++20, header-only desktop UI framework for Windows 10 and 11**. Controls and windows are built directly on Direct2D 1.1, DirectWrite and DirectComposition, with no Qt, MFC, WebView or third-party UI library dependency.

- **Distribution**: add `src/include` to the include path and include the headers. The main library has no `.cpp` to compile, no custom runtime and no third-party dependency. Windows libraries are auto-linked by `#pragma comment(lib, ...)` in the headers.
- **Programming model**　Create controls directly in C++ or include `ZufyUIDeclarative.h` for JSON layouts, ViewModel bindings, commands and custom components. Both approaches use the same windows, layouts and controls.
- **Boundary between appearance and behaviour**: Fluent is the default. `StyleProvider` can replace resources, templates, state styles, gradients, bitmaps, custom brushes and three-stage custom painting, while layout, hit-testing, dragging, animation, scrolling and clipping remain owned by the control logic.
- **Native Windows capabilities**: Acrylic / Mica, Per-Monitor V2 DPI, title bars, menus, tray, taskbar, system dialogs, OLE drag-and-drop, UIA, capture protection and borderless fullscreen are implemented in the library.

### Try the declarative gallery

Download `ZufyUI-v2.6.0-win64.exe` from [Releases](https://github.com/zhc9968/ZufyUI/releases). Open the device workbench, filter devices by status, resize a column and drag a node in the topology view. The executable contains the JSON and images for all 30 pages.

For live editing, use the file-mode command below. Edit the [home page subtitle](https://github.com/zhc9968/ZufyUI/blob/master/src/ZufyUIDeclarativeDemo/ui/pages/01_home.json) and save. If the JSON is invalid, the gallery keeps the last working UI until the file is fixed.

**ZufyUI and ZufyApp**　ZufyUI remains independent and handles controls, JSON, page images, custom lookup and synchronous lazy pages. [ZufyApp](https://github.com/zhc9968/ZufyApp) is a separate application framework in planning for project tooling, asset packages, file extraction and asynchronous loading. See the [roadmap](https://github.com/zhc9968/ZufyUI/blob/master/app_todo.md).

## Core capabilities

> Fluent Design is the default theme. The original screenshots and captions below show the earlier imperative demo. The default declarative gallery has a different page layout.

| Area | Implemented capabilities |
| --- | --- |
| **Rendering and layout** | Direct2D 1.1 + DirectWrite + DirectComposition; Per-Monitor V2 DPI; `ColumnBox` / `RowBox` / `GridLayout`, explicit sizing and Fill, `ScrollViewer` scroll chaining and `PageHost` transitions; **two-level caching across per-element offscreen bitmaps and retained swap-chain/DWM composition**, PaintPlan metadata diffs, clip/transform-aware damage rectangles, unchanged-frame skipping, clip-aware animation, GPU / WARP selection and FrameStats. |
| **Basic and input controls** | `Label`, `Button` (icons, arbitrary content, drop modes), `TextBox` (selection, clipboard, undo, IME, password, drag-and-drop), `TextEdit` (incremental editing and viewport virtualization), `ComboBox`, `CheckBox`, `RadioButton`, `ToggleSwitch`, `Slider`, `NumberBox`, `ProgressBar` / `ProgressRing`, `ScrollViewer` / `ScrollBar`. |
| **Containers and overlays** | `Card`, `LayoutHost`, `Page`, `PageHost`, `TabView`, `SplitView`, `Drawer`, `Expander`, `SettingsList`, `Flyout`, `ToolTip` / `RichToolTip`, `Menu`, `MessageBox`, `InfoBar` and `Notification`. |
| **Images, text and documents** | `Image` / `ImageManager` and WIC device cache; `TextEdit` / `CodeEditor` (incremental editing and viewport virtualization), `MarkdownView`, `JsonViewer`, `ImageViewer` and `DiagramCanvas`. |
| **Input, accessibility and diagnostics** | Mouse, keyboard, IME and drag-and-drop input; UIA roles and patterns; `AutomationId`; debug channel, element-tree dump, FrameStats and out-of-process `ZufyUIDebugger` with error logs. |
| **Engineering** | One-way module layers, compatible aggregate headers, CMake `INTERFACE` targets, five-TU cross-module link validation and optional MSVC C++20 named modules; 17 independent test modules, shared PCH, parallel test scripts and a static documentation generator. |

### Rendering architecture: two-level caching × dirty-rect presentation

ZufyUI does not flatten every control into a stale full-page texture. It reuses work at two complementary granularities:

<div class="zf-render-flow">
  <div><strong>Per-element cache</strong><span>Static visuals enter on-demand offscreen bitmaps. A soft budget and offscreen LRU limit VRAM and memory without force-evicting the visible working set.</span></div>
  <div class="zf-render-arrow" aria-hidden="true">→</div>
  <div><strong>PaintPlan + DamagePlan</strong><span>A prepass records stable element IDs, revisions, cumulative matrices, clips and paint order. Visual, size, transform and overlap changes produce old ∪ new projected damage rectangles.</span></div>
  <div class="zf-render-arrow" aria-hidden="true">→</div>
  <div><strong>Frame-level partial Present</strong><span>The swap chain and DWM composition retain the previous frame. Only real damage is cleared and replayed, then submitted through <code>Present1</code>; unchanged frames are skipped.</span></div>
</div>

This path is not limited to static content: caret blinking, IME composition, typed characters, focus changes, list scrolling, matrix transitions and continuous animations all stay inside a provably bounded region when possible. Hit shapes, shadows, animated overlays or theme changes that PaintPlan cannot fully prove still return conservatively to a full frame. `RequestFullRedraw()` remains the explicit full-window escape hatch, and the debug purple overlay truthfully shows the region actually updated by the current frame.

### Theme and StyleProvider

Light / Dark / HighContrast and default `FluentStyleProvider` are all driven through `StyleProvider`; resources, templates and states can be overridden at app, window, control and part scope, with gradients, bitmaps, custom brushes and three-stage `PaintOverride`. Large surfaces default to `surfaceOpacity = 0.40`. The image shows the same Demo controls page actually rendered under **default Fluent Design, vendor gradient and Gallery Provider**.

<p class="zf-feature-shot">
  <img loading="lazy" src="docs/images/promo-theme.en.png" alt="Multiple themes actually rendered in the Gallery through StyleProvider">
</p>

### Data views and Flyout editing

`ListView`, `TableView` and `TreeView` support arbitrary `UIElement` content, content-based auto row height/column width, stable fixed sampling, and async loading with error text, placeholders and explicit retry, alongside virtualization, multi-select, filtering, sorting and button mode. User editing always opens a separate Flyout with replaceable content and appearance; validation failures keep it open, and the caller writes back the model. The image shows grouped TableView action cards and a real open Flyout.

<p class="zf-feature-shot">
  <img loading="lazy" src="docs/images/promo-data.en.png" alt="Grouped TableView action cards and a real open Flyout editor">
</p>

### Windows, native HWND and WebView2

`Window` / `Application` provide multi-window and modal windows, custom title bars, menu and status bars; Acrylic / Mica, Per-Monitor V2 DPI, Timer, taskbar, tray, system dialogs, OLE drag-and-drop, capture protection and borderless fullscreen live in the library. `HwndView` makes external HWNDs layout members, and the `WebView` adapter manages a real WebView2 Controller. All four panels retain ZufyUI's HwndView card border, address box, load button and navigation state while showing example.com, Bilibili, YouTube and Google actually opened in the hosted viewport.

<p class="zf-feature-shot">
  <img loading="lazy" src="docs/images/promo-hwnd.en.png" alt="HwndView and real WebView2 opening Bilibili, YouTube and Google">
</p>

### Charts and visualization

`BarChart`, `LineChart` and `PieChart` share multi-series data, zoom, pan, tooltips, legends and theme colours. LineChart supports Bézier smoothing, dashed lines, markers, area fill and control shadow. The image uses LineChart with smoothing, area fill and shadow enabled.

<p class="zf-feature-shot">
  <img loading="lazy" src="docs/images/promo-charts.en.png" alt="LineChart with Bézier smoothing, area fill and shadow enabled">
</p>

### Two design contracts

- **Provider changes how it paints**: it can change colours, borders, corners, gradients, background images, templates and paint passes, but it never takes over layout, hit-testing, dragging, scroll routing, animation clocks, clipping bounds or the control state machine. Re-theming does not silently change interaction semantics.
- **An external HWND is a layout member**: `HwndView` provides an owned top-level host, `WS_CHILD` re-parenting, viewport region clipping, visibility and destruction synchronization; the `WebView` adapter manages Controller lifetime. Its airspace and cross-process boundaries are documented under Known limitations.

## Size, memory and measured data

> See the [release measurements](docs/RELEASE_METRICS.en.md) for the Windows 11 / MSVC Release x64 setup. The progress-ring comparison uses the original captures.

| Metric | Observed | Measurement scope |
| --- | --- | --- |
| **Default gallery** | **5,379.5 KiB (5,508,608 bytes)** | Standalone declarative gallery including JSON, PNGs, the WebView2 loader and licenses. |
| **Linked probes** | Core 36.5 KiB · Data 1,092.0 KiB · All 694.5 KiB · Companion 3,023.0 KiB | Four CMake samples exercise different features. Linked size varies by application. |
| **Archived imperative demo** | Working set 155.80–168.60 MiB, mean 167.19 MiB | 175% DPI, 1750×1225, Acrylic, WebView2 closed. Mean private bytes 184.23 MiB across 20 samples. The standalone gallery was not measured. |
| **Task Manager old/new progress-ring snapshots** | Old `v2.3.8`: DWM GPU **49.9%**, ZufyUI GPU **8.1%**, total GPU **58%**, DWM memory **230.8 MB**, ZufyUI memory **144.1 MB**, CPU **1.1% / 0.8%**; new `v2.4.1`: DWM GPU **12.1%**, ZufyUI GPU **4.9%**, total GPU **17%**, DWM memory **190.2 MB**, ZufyUI memory **135.0 MB**, CPU **1.1% / 0.3%** | Same-level Windows 11 Task Manager process-column captures on the progress-ring page, 1000×700 logical window, DPI 200%, Acrylic: DWM GPU **−75.8%**, total GPU **−70.7%**, DWM memory **−17.6%**; ZufyUI GPU **−39.5%**, memory **−6.3%**, CPU **−62.5%**. An earlier generic performance-counter result that reported DWM GPU as 73%→72% did not match Task Manager’s per-process scope and is withdrawn. |

The progress-ring comparison uses Task Manager readings for v2.3.8 and v2.4.1 on the same machine to illustrate partial presentation.

Local compile measurements were 2556 ms warm-cache preparation, 17.341 s for one module with PCH, 13.519 s for Core and 18.347 s for Widgets.

<div class="zf-readme-deep-dives">
  <p><a href="docs/ENGINEERING.en.md"><strong>Engineering guide</strong><br><span>Folders, script responsibilities, build and test outputs</span></a></p>
  <p><a href="docs/RELEASE_METRICS.en.md"><strong>Version-sensitive data</strong><br><span>Footprint, memory, compile baselines and release rechecks</span></a></p>
  <p><a href="CHANGELOG.en.md"><strong>Changelog</strong><br><span>Capabilities, fixes and behaviour changes by version</span></a></p>
</div>

## Quick start

### Requirements

| Item | Requirement |
| --- | --- |
| OS | Windows 10 / 11 |
| Compiler | Visual Studio, C++20 or newer (x64 / x86) |
| Windows SDK | 10.0 or newer |
| Runtime | No custom runtime or third-party runtime in the main library; standard MSVC / Windows libraries apply |
| Source encoding | `.h/.cpp` use UTF-8 with BOM; use `tools/export_ascii.py` for non-BOM environments |
| Demo-only dependency | WebView2 sample bundles Microsoft.Web.WebView2 `1.0.3967.48` SDK and `WebView2Loader.dll` |

Windows libraries are auto-linked by the headers, including `d2d1`, `dwrite`, `d3d11`, `dxgi`, `dcomp`, `dwmapi`, `imm32`, `winmm`, `comctl32`, `shell32`, `ole32`, `shlwapi`, `windowscodecs` and `uiautomationcore`.

### Smallest window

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

    auto button = std::make_shared<Button>(L"Click me");
    button->Connect(button->Clicked, []() {
        MessageBoxW(nullptr, L"Hello ZufyUI!", L"Info", MB_OK);
    });

    auto toggle = std::make_shared<ToggleSwitch>(false);
    auto state = std::make_shared<Label>(L"Switch: off");
    toggle->Connect(toggle->Toggled, [state](bool on) {
        state->SetText(on ? L"Switch: on" : L"Switch: off");
    });

    row->AddChild(button);
    row->AddChild(toggle);
    row->AddChild(state);
    root->AddChild(row);

    win.Run();
    return 0;
}
```

- **Ownership**: controls are owned by `std::shared_ptr<T>` and held by their parent container; signal connections disconnect when the receiver is destroyed.
- **Units**: layout and painting coordinates are DIP; the framework handles DPI snapping.
- **Threading**: create and modify windows and controls on the same UI thread; use `UIThread` / `QueueToUIThread` from worker threads.
- **Entry point**: GUI applications use `wWinMain` with `/SUBSYSTEM:WINDOWS`; using `int main()` requires matching subsystem/entry settings.

### Build and run

Open `src/ZufyUI.slnx`, select **Release / x64**, build and run:

```text
build/demo/x64/Release/ZufyUI.exe
# Pass an entry file to enable hot reload
build/demo/x64/Release/ZufyUI.exe src/ZufyUIDeclarativeDemo/ui/main.zufyui.json
```

Build the gallery, debugger and designer and run the full test suite

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64
```

Build the standalone gallery only

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64 -SkipDebugger -SkipDesigner -SkipTests
```

The imperative demo is archived. Add `-IncludeImperativeDemo` to build `archive/ZufyUIImperativeDemo.exe`.

## Architecture and engineering

```text
core
 ├─ style / platform / drawing
 ├─ controls
 ├─ data / charts
 └─ services / professional
      └─ dsl (optional construction sugar)
```

- **Public entry points**: `src/include/` keeps aggregate compatibility headers such as `ZufyUI.h`, `ZufyUIWidgets.h`, `ZDataViewer.h`, `ZufyUICharts.h`, `ZufyUIWindowTool.h` and `ZufyUIProfessional.h`; real implementations live under `src/include/ZufyUI/<module>/`.
- **CMake**: exposes `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All / Resources / Settings / Declarative` interface targets without requiring a prebuilt library.
- **Optional named modules**: `tools/build_modules.ps1` builds `ZufyUI.Core / Widgets / Data / Professional` header units on MSVC; the default header-only route does not depend on them.
- **Scripts**　`tools/build.ps1` builds and tests the project. `tools/run_tests.ps1` runs 17 modules in parallel. `tools/check_repo.ps1` checks source and docs. `tools/package_demo.ps1` stages release assets.
- **Directory guide**: full folder responsibilities, script arguments and build/test/cache layout are in [Engineering, scripts and project layout](docs/ENGINEERING.en.md).

ASCII-only export for non-BOM environments:

```powershell
python tools/export_ascii.py --force
```

Output is written to ignored `temp/ascii/`, preserving runtime strings with escapes.

## Quality and verification

v2.6.0 adds coverage for documents, registration, hot reload, resource lookup, settings recovery, the designer and debugger inspection.

| Check | Result |
| --- | --- |
| `Release / x64` | 17 modules, 23,540 checks passed, 0 failed, including 144 resource checks. |
| Gallery | File-mode validation covered 30 pages and 1,703 nodes with zero diagnostics. All 39 embedded resources were checked byte for byte. |
| Extended matrix | Release / Debug × x64 / x86, 23,540 checks each, 94,160 passed, 0 failed. |
| Modules and tools | Four CMake probes, a five-TU link test, x64 Release / Debug named modules and 30 MCP tests passed. |
| Documentation | 332 HTML pages, no missing internal links, matching bilingual API code blocks. |

Windowing, cross-process inspection and native HWND integration prompted wider platform coverage.

These are automated results for the current repository and toolchain. They are not exhaustive coverage of every GPU, DPI, Windows build, IME, touch/pen device or long-running scenario.

## Known limitations and fit

| Good fit | Less suitable |
| --- | --- |
| Native Windows tools that need custom painting, rich data views or charts | Cross-platform applications targeting macOS / Linux |
| Desktop apps that use shared themes, responsive layout or ViewModel binding | Interfaces that require browser DOM and CSS semantics |
| Distribution as source with no custom framework runtime or third-party UI dependency | Official builds requiring Windows 7 / 8 fallback rendering |
| Embedding WebView2, cameras, third-party HWNDs or out-of-process windows in one layout | Arbitrary layering of external HWNDs under in-window overlays, or non-rectangular clipping |

### Boundaries

- **Platform and toolchain**: the official mainline targets Windows 10 / 11 and C++20 MSVC. Windows 7 / 8 compatibility is maintained separately by the community fork and is not part of the official mainline.
- **Threading**　Operate windows, controls and the declarative Runtime on the owning UI thread. Post worker results through the UI queue.
- **Provider boundary**: `StyleProvider` owns visual resources, templates, states and paint passes. It cannot replace layout, hit-testing, animation state machines, scrolling or clipping logic.
- **HwndView / airspace**: `HwndView` uses an owned top-level host, so it sits above ZufyUI content and cannot be covered by in-window dropdowns or tooltips. Clipping uses a window region, not arbitrary alpha or path clipping. Cross-process `SetParent` couples input queues and should be used only when necessary.
- **WebView2**　The native window page extracts its bundled loader on first use and attempts cleanup on normal exit. This page needs an installed WebView2 Runtime.
- **Text and rich content**: `TextEdit` targets large plain-text editing and read-only CodeEditor workloads with incremental edits and viewport virtualization; it is not a full rich-text layout engine. Markdown and syntax highlighting are separate controls.
- **Accessibility and validation scope**: core controls expose UIA patterns, while custom controls and third-party HWNDs own their accessibility semantics. The automated matrix does not cover every hardware or system combination.

## Versions and releases

> Current version: **2.6.0**. The single source of truth is `ZufyUI_VERSION_STRING` in `src/include/ZufyUI/core/Foundation.h`. Full history: [CHANGELOG.en.md](CHANGELOG.en.md).

- **2.6.0**　Declarative gallery, component registration, JSON lookup and hot reload, synchronous lazy pages and settings. The last visible table or tree column fills spare width by default.
- **2.5.1**: multi-rectangle planning, one geometry-masked replay and multi-RECT `Present1`; tighter whole-request, Overlay unsubscription, swap-chain baseline, cache and statistics recovery; transparent blank hover no longer triggers full frames.
- **2.5.0**: range-aware `DrawOverlay`, precise Dropdown/Tooltip/composite damage, leaf-only terminal animation frames and single-transaction theme switches; completes real status-bar large-surface opacity and bilingual data-control text; enlarges the README hero brand.
- **2.4.2**: partial-present correctness closure — application defaults and area threshold take effect, commit failures retain full-frame recovery, uncached shadows and custom paint bounds are covered; status bar restores Fluent surface opacity, edit Flyouts support Chinese, and README artwork uses 2000×1400 originals.
- **2.4.1**: two-level cache rendering architecture with PaintPlan/DamagePlan, dirty-rect Present, unchanged-frame skipping, caret deadlines and bounded input/IME/focus updates; the Demo adds an opt-in truthful dirty-region purple overlay.
- **2.3.8**: window-level per-element render-cache budget, offscreen LRU reclamation, live statistics and forced trimming APIs; DWM cloak pauses the frame clock and animations.
- **2.3.7**: ListView / TableView / TreeView auto row height and column width, stable sampling, arbitrary cell/node content, async failure state and explicit retry; fixes scroll-driven auto-width and row-height jitter.
- **2.3.6**: README and bilingual documentation entry points, real-render feature images, measured footprint and memory, version-sensitive release recheck checklist and Gallery presentation refresh; no public runtime API change.
- **2.3.5**: external HWND re-parenting, sizing and lifetime fixes; real WebView2 Demo, `native-hwnd-host` regression and `--webview2-smoke`; automatic Demo zip and SHA256 on GitHub Releases.
- **2.3.4**: TextEdit viewport virtualization and 100k-line stress test.
- **2.3.3**: incremental TextEdit editing, local undo records and line-layout reuse.
- **2.3.2**: offscreen-cache culling, clip-aware animation, UIA thread contract and performance diagnostics.
- **2.3.1**: StyleProvider cache correctness, frame-rate limiting and unconstrained menu measurement.
- **2.3.0**: Flyout editing for data controls and arbitrary ListView content; message-loop and cross-thread exception boundaries.
- **2.2.0**: 43 responsibility headers, CMake targets and optional named modules.

GitHub Release assets:

- `ZufyUI-v<version>-win64.exe` and `.exe.sha256` contain the standalone gallery and its checksum.
- `ZufyUI-v<version>-win64.zip` contains the gallery, debugger, designer, archived imperative demo and supporting files.
- `ZufyUI-v<version>-win64.zip.sha256`: SHA256 of the zip.

## Contributing, roadmap and issues

- Issues and requests: [GitHub Issues](https://github.com/zhc9968/ZufyUI/issues) · [Gitee Issues](https://gitee.com/zhc9968/ZufyUI/issues)
- Deferred items are tracked in [TODO.md](https://github.com/zhc9968/ZufyUI/blob/master/TODO.md), including the standalone `FileExplorer` extension, property editing across all views, control-internal Acrylic composition and real embedded controls for Markdown inline code.
- Reports about DPI, IME, hardware GPU, WARP and Windows 10 / 11 compatibility are welcome. Include version, OS, DPI, render driver and a minimal reproduction.

## Documentation

- Documentation site: <https://zhc9968.github.io/ZufyUI/>
- Chinese API reference: <https://zhc9968.github.io/ZufyUI/api/>
- English API reference: <https://zhc9968.github.io/ZufyUI/en/api/>
- API sources: [docs/src/API.md](docs/src/API.md) / [docs/src/API.en.md](docs/src/API.en.md)
- Engineering guide: [docs/ENGINEERING.md](docs/ENGINEERING.md) / [docs/ENGINEERING.en.md](docs/ENGINEERING.en.md)
- Version-sensitive data and release rechecks: [docs/RELEASE_METRICS.md](docs/RELEASE_METRICS.md) / [docs/RELEASE_METRICS.en.md](docs/RELEASE_METRICS.en.md)
- Performance and debugging: see the `ZufyUIDebugger`, `FrameStats` and debug-channel chapters in the API reference
- [Declarative UI](https://github.com/zhc9968/ZufyUI/blob/master/docs/DECLARATIVE.md) · [Settings](https://github.com/zhc9968/ZufyUI/blob/master/docs/SETTINGS.md) · [Designer](https://github.com/zhc9968/ZufyUI/blob/master/docs/DESIGNER.md) · [MCP](https://github.com/zhc9968/ZufyUI/blob/master/src/ai/mcp/README.md)

## Third-party code and acknowledgements

- Thanks to **whrct22（gitee）** for the [ZufyUI community branch](https://gitee.com/whrct22/ZufyUI). The v2.6.0 companion layer adapts JSON documents, responsive layout, hot reload, settings and designer workflows from `21dfaf8`.
- **Microsoft WebView2 SDK (Demo only)**: the Demo bundles the official `WebView2.h` and x64/x86 `WebView2Loader.dll` from Microsoft.Web.WebView2 `1.0.3967.48` under `src/demo/third_party/webview2/`. The main library headers and user static/dynamic builds do not depend on this SDK. See [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md) and the SDK's `LICENSE.txt` / `NOTICE.txt`.
- **Modularization direction**: the v2.2.0 responsibility split, compatibility aggregates and optional C++20 modules evaluation were informed by the ZufyUI community fork maintained by **whrct22（gitee）** (<https://gitee.com/whrct22/ZufyUI>, MIT). The official edition split and verified its own source and introduced no declarative UI, StyleManager, ViewModel or responsive-layout route. **Thank you, whrct22（gitee）, for the engineering contribution.**
- **Drag-and-drop boundary fix**: v2.1.1's `IDataObject::SetData` error-path `STGMEDIUM` release was referenced from community commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`, then rewritten as function-scoped RAII with independent regression assertions.
- **v2.1.0 community capability sync**: the API shapes and interaction design for Flyout / RichToolTip, HitShape / InputLayers, DataGrid / ViewDataSource, form/common/professional controls, DrawSurface / VectorGeometry, SystemTray and PathPicker / FileDropZone were manually adapted from ideas in **whrct22（gitee）**'s community fork. No community code was imported wholesale, and the official mainline retained its imperative structure and Provider architecture.

Full sources, authors, licences and adaptation scope are recorded in [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md).

## License

ZufyUI was originally named `ZUI` and is released under the **MIT License**. See [LICENSE](https://github.com/zhc9968/ZufyUI/blob/master/LICENSE).

---

# Engineering, scripts and project layout

> Goal: after opening the repository, you should immediately know where sources live, where outputs go, what is safe to delete and which script to run. `src/` and `docs/` are authoritative sources; `build/` and `temp/` are reproducible generated trees and are not committed.

### Folder responsibilities

| Path | Purpose | Committed |
|---|---|---|
| `src/include/` | Public compatibility aggregate headers (`ZufyUI.h`, `ZufyUIWidgets.h`, `ZDataViewer.h`, `ZufyUIWindowTool.h`, `ZufyUIProfessional.h`, `ZufyUIDsl.h`, …) plus optional companion entries `ZufyUIDeclarative.h`, `ZufyUISettings.h` and `ZufyUIResources.h`. Add this directory to your include path. | Yes |
| `src/include/ZufyUI/core/` | Foundation types, signals, style bridge, UIElement, layouts, PageHost, menus, Window and Application; `WindowAccessibility.inl` is the core-owned UIA/debug continuation included by `Window.h`. | Yes |
| `src/include/ZufyUI/style/`, `platform/`, `drawing/` | Style; drag/drop, input and native HWND hosting; images, vectors and DrawSurface (`Drawing` contains low-level images/vectors; `Draw.h` belongs to `Controls` because it depends on controls + input). | Yes |
| `src/include/ZufyUI/controls/` | Twelve control-family headers: WidgetBase, basics, combo/toggle, input/scrolling, navigation/split, drawer/text/settings, menu panels, flyouts, feedback, date/time, extra forms and icons. | Yes |
| `src/include/ZufyUI/data/`, `charts/` | DataEditing, ViewCore, ListView, TableView, TreeView, DataGrid and Charts. | Yes |
| `src/include/ZufyUI/services/`, `professional/`, `dsl/` | Window tools/title bars/dialogs, `SettingsStore.h`, `Resources.h`, professional controls and the imperative DSL. | Yes |
| `src/include/ZufyUI/modules/` | Optional C++20 named-module interfaces (`ZufyUI.Core/Widgets/Data/Professional.ixx`) and the `ModuleData.h` header-unit umbrella; the default header-only build does not depend on it. | Yes |
| `src/include/ZufyUI/declarative/` | Optional typed nodes, `Var/Derived`/validation/export, plus the `zufyui.ui.v1` runtime, public component registry, Responsive layout, `ResourceManager` bridge and `LazyPages` under `runtime/`. | Yes |
| `src/ZufyUIDeclarativeDemo/` | Default single-file declarative main gallery: first solution project `ZufyUIDeclarativeDemo.vcxproj`, host, `Gallery.rc`/`GalleryFiles.inc` RCDATA, `ui/main.zufyui.json`, 30 page modules, tokens and image assets. | Yes |
| `src/demo/`, `src/ZufyUI.vcxproj` | Archived imperative demo (maintenance only): `ZufyUI.vcxproj`, `ZufyUI.cpp`, `pch.h/cpp`, `resource.h`, `ZufyUI.rc`, `ZufyUI.ico`, `small.ico`. | Yes |
| `src/tests/` | Shared test infrastructure (`test_pch.h/cpp`, `test_harness.h`) plus CMake and named-module smoke sources. | Yes |
| `src/tests/modules/` | Seventeen full self-test sources: core-layout, async, controls, style-safety, signals, flyout, input-controls, data-editing, professional, debugger-inspection, declarative, declarative-registry, declarative-runtime, designer, settings-store, resources and uia-threading. | Yes |
| `src/tests/multi_tu/` | Five independent TUs (core/controls/data/professional/main) that include only focused module headers before linking, proving ODR, inline state and dependency closure. | Yes |
| `src/tests/benchmarks/` | Clean-compile probes for focused Core versus aggregate Widgets; used only by `benchmark_build.ps1`. | Yes |
| `src/ZufyUIDesigner/` | Designer workbench for full `zufyui.ui.v1` documents with same-window live preview. | Yes |
| `src/ai/mcp/` | Python standard-library MCP experiments, read-only by default. | Optional |
| `src/ZufyUIDebugger/` | Official self-drawn debugger project and source (UIA + read-only inspection channel). | Yes |
| `src/ZufyUI.slnx`, `src/ZufyUIDeclarativeDemo/ZufyUIDeclarativeDemo.vcxproj` | MSBuild solution and default declarative main-gallery project entry (the main gallery is the first solution item). | Yes |
| `src/CMakeLists.txt`, `src/CMakePresets.json` | CMake 3.28+ modular INTERFACE targets, four smokes (including `ZufyUI::Resources`, `ZufyUI::Declarative` and `ZufyUI::Settings`) and optional named-module build entry points. | Yes |
| `tools/` | Build, test, diagnostics, documentation and release helper scripts; scripts locate the repo through `$PSScriptRoot`/relative paths. | Yes |
| `docs/src/` | Markdown sources for `API*.md`, `APPENDIX*.md` and `CONTRIBUTORS*.md`. | Yes |
| `docs/site/` | Generated static documentation site, copied as a whole to gh-pages on release. | Yes |
| `docs/snippets/` | Documentation code samples (including `minimal.cpp`). | Yes |
| `docs/images/` | README/documentation screenshots. | Yes |
| `docs/diagrams/` | Screenshot/diagram source program and notes. | Yes |
| `docs/dev/` | Historical handoff notes (`HANDOFF.md`; current engineering rules live in AGENTS). | Yes |
| `docs/` root files | `site.json`, documentation entry `README.md`, `DECLARATIVE.md`, `DESIGNER.md`, `SETTINGS.md`, `pitfalls.md`, `community-feedback.md` and site icons. | Yes |
| `build/demo/<platform>/<config>/` | Default declarative main-gallery output: single-file `ZufyUI.exe`. Release uses the static CRT and embeds 32 JSON files, 2 PNGs and the architecture-specific WebView2 Loader as RCDATA; there is no external `ui/` or main-gallery DLL. Debug may include a PDB. | No |
| `build/demo/<platform>/<config>/archive/` | Explicitly built imperative archive only: `ZufyUIImperativeDemo.exe`, adjacent `WebView2Loader.dll` and optional Debug PDB/`SystemDump/`. | No |
| `build/declarative-demo/<platform>/<config>/` | Kept only for compatibility with historical local outputs; it is no longer the current default gallery output path. | No |
| `build/debugger/<platform>/<config>/`, `build/designer/<platform>/<config>/` | Debugger / Designer EXE and matching Debug PDB. | No |
| `build/obj/<project>/<platform>/<config>/` | MSBuild intermediates (`.obj`, `.tlog`, `.pch`, …). | No |
| `build/cmake/` | CMake configure/build trees, `bin/<config>/` smoke executables, optional C++20 module IFC/OBJ caches and compile benchmark `benchmarks/latest.json`. | No |
| `build/tests/bin/<platform>/<config>/` | Seventeen independent module test EXEs, emitted per platform/configuration. | No |
| `build/tests/symbols/<platform>/<config>/` | Debug PDBs for test modules, separated from executables. | No |
| `build/tests/logs/<platform>/<config>/<run-id>/` | Per-run, per-module stdout/stderr and `compile/` compiler logs. | No |
| `build/tests/results/<platform>/<config>/` | Per-run `summary.txt`, `latest.txt` and `latest-log.txt`. | No |
| `build/tests/helpers/` | Multi-TU and other test helper programs, isolated from main test EXEs/logs/symbols. | No |
| `temp/test-cache/<platform>/<config>/` | Shared test PCH, module `.obj` and hash stamps for incremental builds. | No |
| `temp/benchmarks/` | Temporary objects and logs from compile benchmarks. | No |
| `temp/ascii/` | Default output of `export_ascii.py` for ASCII-only temporary distribution. | No |
| `.github/`, `.gitee/` | Issue/PR templates, GitHub Actions CI and the release-Demo upload workflow. | Yes |
| Repository root files | `AGENTS.md`, `TODO.md`, `CHANGELOG*.md`, `README*.md`, `THIRD_PARTY_NOTICES.md` and `LICENSE`. | Yes |

The only allowed top-level directories in `build/` are `cmake/`, `declarative-demo/`, `demo/`, `debugger/`, `designer/`, `obj/` and `tests/`; all caches live under `temp/`. Old experiments, `final*`, `provider-test*`, source files and loose logs must not be placed in `build/`; `tools/check_repo.ps1` rejects unexpected top-level entries.

### Module layers and compatibility route

The default build remains header-only: existing aggregate headers are compatibility entry points, with unchanged include paths, signatures, signals and default Fluent appearance. Implementations follow one-way layers; `tools/check_modules.py` rejects unclassified headers, upward dependencies, reverse facade includes, cycles and missing named-module interfaces:

| Layer | Directory | Rule |
|---|---|---|
| L0 | `core/`, `style/`, bootstrap `FrameClock.h`/`Acrylic.h` | No dependency on widgets or high-level services; the UIA/debug bridge is a core Window contract. |
| L1 | `platform/`, `drawing/Images.h`, `drawing/Vector.h` | Depends on L0. |
| L2 | `controls/` (including `drawing/Draw.h`) | Depends on L0-L1; each family includes only the lower-level headers it actually uses. |
| L3 | `data/`, `charts/` | Depends on L0-L2. |
| L4 | `services/`, `professional/` | Depends on L0-L3. |
| L5 | `dsl/` | Imperative sugar only; depends on L0-L4. |

CMake exposes matching `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All` targets plus independent companion targets `ZufyUI::Settings`, `ZufyUI::Resources` and `ZufyUI::Declarative`. `ZufyUI::All` remains the imperative aggregate and never forces optional companions; `Declarative` publicly depends on `All` and `Resources`, while `Settings` and the core do not depend on each other. CMake emits four smokes: Core, Data, All and Companion (Companion links both Declarative and Settings). The optional C++20 route exports `ZufyUI.Core / Widgets / Data / Professional` from `src/include/ZufyUI/modules/*.ixx`. A small bridge TU supplies the Windows SDK WRL inline static, while importers include `d2d1helper.h` normally for its SDK-internal constants; default users are never forced onto modules.

### Every script and tool

| File | Purpose |
|---|---|
| `tools/build.ps1` | One-shot entry point: by default builds declarative main gallery → Debugger → Designer → tests. `-IncludeImperativeDemo` additionally builds the imperative archive; `-SkipDeclarativeDemo` skips the main gallery. Also supports `-Configuration Release/Debug`, `-Platform x64/x86`, `-SkipDebugger`, `-SkipDesigner`, `-SkipTests` and `-ForceTestRebuild`. It stops only processes explicitly named by the caller in `-KillProcesses`; no same-name process is stopped by default. |
| `tools/run_tests.ps1` | Multi-module test builder/runner: shared PCH cache, per-module incremental builds, parallel execution, failure isolation and preserved logs/results. Supports `-Suite`, `-ListSuites`, `-BuildOnly`, `-ForceRebuild`, `-MaxParallel` and `-BuildParallel`. |
| `tools/check_repo.ps1` | Pre-commit/release quality gate: API zh/en code-block parity, BOM, folder layout, `build/` hygiene, pure-ASCII/PowerShell syntax, Python syntax, diff whitespace and `docs/site` internal links. Use `-SkipDocs` for a fast pass. |
| `tools/check_modules.py` | Statically validates layers, include targets, upward edges and cycles across 45 module headers/continuation units, plus optional `.ixx` declarations; invoked by `check_repo.ps1`. |
| `tools/clean_build.ps1` | Safely clears `build/` (and `temp/` with `-IncludeTemp`): verifies no process holds outputs and every removal stays within the target directory. |
| `tools/ensure_bom.ps1` | Adds a UTF-8 BOM to C++/PowerShell sources that contain non-ASCII and lack one; `-Check` is read-only and `-Root` overrides the repository root. |
| `tools/configure_dumps.ps1` | From an elevated PowerShell, points WER `LocalDumps\ZufyUI.exe` at `build/demo/<platform>/<config>/SystemDump/` while preserving DumpCount/DumpType; non-elevated runs print the target and exit 2. |
| `tools/vs_tools.ps1` | Dot-sourced VS toolchain resolver: finds Visual Studio, MSBuild, CMake and `vcvars*.bat` via vswhere/`VSINSTALLDIR` without hard-coded paths. |
| `tools/run_multi_tu_test.ps1` | Compiles five independent TUs in parallel without a shared PCH, then links and runs them across the core/controls/data/professional boundaries. |
| `tools/build_modules.ps1` | Optional MSVC C++20 named modules: builds/caches header units and four module IFCs, compiles the WRL bridge, then builds and runs `module_smoke.exe`; supports `-ForceRebuild` and x64/x86 Release/Debug. |
| `tools/benchmark_build.ps1` | Records warm test-cache preparation, PCH-backed single-module compile, clean Core probe and aggregate Widgets probe times under `build/cmake/benchmarks/latest.json`. |
| `tools/build_docs.py` | Documentation site wrapper: reads the version from `src/include/ZufyUI/core/Foundation.h`, selects `docs/site.json`, invokes generic md2html and writes to `docs/site/`; supports `--lang zh/en/both`. |
| `tools/package_demo.ps1` | Prepares `Release | x64` release outputs with SHA256: the directly published single-file main gallery `ZufyUI.exe` plus checksum, and a tools ZIP plus checksum. The ZIP root contains the same single-file `ZufyUI.exe` (no external `ui/` and no external main-gallery Loader), `ZufyUIDebugger.exe`, `ZufyUIDesigner.exe`, compatibility `ZufyUIImperativeDemo.exe` beside its `WebView2Loader.dll`, README, LICENSE, third-party notices and WebView2 licenses; invoked by the GitHub Release workflow. |
| `tools/build_readme_media.py` | Composes localized README feature art from real ZufyUI screenshots (external backgrounds, technical typography, captions, rounded frames and shadows); requires Python 3.10+, Pillow and system fonts, and never redraws controls or fabricates interface states. |
| `tools/capture_native_window.ps1` | Captures a real top-level window by process name for README/documentation screenshots, with explicit output path and target process controls. |
| `tools/check_api_parity.py` | Verifies that method sets and code-block line counts match chapter by chapter between `docs/src/API.md` and `API.en.md`. |
| `tools/export_ascii.py` | Produces a plain-ASCII, BOM-free temporary export under `temp/ascii/`, preserving runtime text via escapes and writing `EXPORT_REPORT.txt`. |
| `tools/make_icon.py` | Generates `docs/icon.{png,ico,svg}` and `src/demo/{ZufyUI.ico,small.ico}` draft icons. |
| `tools/colorscan.py` | Scans hard-coded colour literal distribution to audit theme-token coverage. |
| `tools/ascii_map.json` | String/font translation map used by `export_ascii.py`. |
| `tools/color_inventory.md` | Historical read-only colour audit snapshot, not part of runtime. |

### Common engineering commands

```powershell
# Default build: declarative main gallery + Debugger + Designer + full tests (Release x64)
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64

# Additionally build the archived imperative demo (output under build/demo/<platform>/<config>/archive/)
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64 -IncludeImperativeDemo

# Validate without showing the gallery. An absolute path makes the report easy to locate.
.\build\demo\x64\Release\ZufyUI.exe --validate --report C:\project\ZufyUI\build\declarative-validate.txt

# Explicit entry: only this mode reads modules from disk and enables Watch; with no path, embedded RCDATA is used
.\build\demo\x64\Release\ZufyUI.exe C:\project\ZufyUI\src\ZufyUIDeclarativeDemo\ui\main.zufyui.json

# Run one suite family; only matching modules launch (resources, designer, settings examples)
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite resources
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite designer
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite settings

# Stage x64 release assets after the -IncludeImperativeDemo build above
powershell -ExecutionPolicy Bypass -File tools/package_demo.ps1 -Tag v2.6.0

# List all suites / compile without running
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -ListSuites
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -BuildOnly

# Fast pre-commit gate / full local cleanup
powershell -ExecutionPolicy Bypass -File tools/check_repo.ps1 -SkipDocs
powershell -ExecutionPolicy Bypass -File tools/clean_build.ps1 -IncludeTemp

# CMake targets and smokes (Visual Studio generator; presets also available)
cmake -S src -B build/cmake/local-x64 -A x64
cmake --build build/cmake/local-x64 --config Release --parallel
.\build\cmake\bin\Release\zufyui_cmake_core_smoke.exe
.\build\cmake\bin\Release\zufyui_cmake_data_smoke.exe
.\build\cmake\bin\Release\zufyui_cmake_smoke.exe
.\build\cmake\bin\Release\zufyui_cmake_companion_smoke.exe

# Multi-TU boundary test / optional C++20 named modules / compile benchmark
powershell -ExecutionPolicy Bypass -File tools/run_multi_tu_test.ps1 -Platform x64 -Configuration Release
powershell -ExecutionPolicy Bypass -File tools/build_modules.ps1 -Platform x64 -Configuration Release
powershell -ExecutionPolicy Bypass -File tools/benchmark_build.ps1 -Platform x64 -Configuration Release

# Rebuild documentation site in place
python tools/build_docs.py --out-dir docs/site --md2html ..\md2html\zufydocs.py
```

---

# Version-sensitive data and release recheck checklist

> This document records figures that change with implementation, optimization, toolchain and documentation size. They are release baselines to re-measure, not permanent specifications. README may quote these figures, but every release must refresh both language versions from that release's measurements.

## Current baseline: v2.6.0

> v2.6.0 switches the default gallery to declarative JSON. The build used Windows 11 26300, Visual Studio 18, MSVC and Windows SDK 10.0.26100.0. Cross-process inspection, HWND hosting and the WebView2 loader warrant testing x64 / x86 and Release / Debug.

| Item | Current record | Scope and interpretation | Main location |
| --- | --- | --- | --- |
| Current version | **2.6.0** | Single source of truth: `ZufyUI_VERSION_STRING` in `src/include/ZufyUI/core/Foundation.h`. | Chinese/English README, CHANGELOG, documentation site |
| Declarative gallery | 5,379.5 KiB (5,508,608 bytes) | Local Release x64 executable with static CRT. GitHub rebuilds it on a Windows runner and the exact size can differ. | ZufyUI.exe |
| Link probes | Core 36.5 KiB · Data 1,092.0 KiB · All 694.5 KiB · Companion 3,023.0 KiB | All four CMake targets were built and run. | CMake |
| WebView2Loader.dll | 159,112 bytes | Included in the gallery binary. The toolkit ZIP also supplies a copy for the archived sample. The system provides WebView2 Runtime. | WebView2 SDK |
| Archived demo memory | Working set 155.80–168.60 MiB, mean 167.19 MiB. Private bytes averaged 184.23 MiB. | Imperative demo, Release x64, 1000×700 DIP, 175% DPI, 1750×1225 pixels, Acrylic, WebView2 closed. 20 main-process samples every 0.75 s starting 8 s after launch. No memory measurement for the new gallery. | README |
| Task Manager old/new progress-ring captures | Old v2.3.8: DWM GPU **49.9%**, ZufyUI GPU **8.1%**, total GPU **58%**, DWM memory **230.8 MB**, ZufyUI memory **144.1 MB**; new v2.4.1: DWM GPU **12.1%**, ZufyUI GPU **4.9%**, total GPU **17%**, DWM memory **190.2 MB**, ZufyUI memory **135.0 MB** | Same-scope Windows 11 Task Manager process-column captures from the v2.4.1 that established the current partial-presentation path: 1000×700@200% Acrylic, DWM GPU **−75.8%**, total GPU **−70.7%**, DWM memory **−17.6%**; ZufyUI GPU **−39.5%**, memory **−6.3%**, CPU **0.8%→0.3%**. v2.5.1 continues that path with tighter multi-rect/hover scope without claiming a new GPU reduction. | README, this document, release report, user-provided captures |
| Full suite | Release / Debug × x64 / x86, 23,540 checks each, 94,160 passed, 0 failed. | 17 modules per configuration, including 144 resource checks. | `build/tests/results/` |
| Focused checks | File mode covered 30 pages, 1,703 nodes and zero diagnostics. Static comparison covered all 39 RCDATA entries. | Five-TU link on x64 Release / Debug and x86 Release, x64 Release / Debug named modules and 30 MCP tests passed. | MSVC / Python |
| Build timings | 2556 ms warm-cache preparation, 17.341 s for one module with PCH, 13.519 s for Core and 18.347 s for Widgets | 2027-01-02 22:19 local, MSVC x64 Release, concurrent with another architecture build. A local sample only. | `build/cmake/benchmarks/latest.json` |
| Documentation | 332 HTML pages | No missing internal links. Bilingual API snippets match. | `tools/check_repo.ps1` |
| Feature images | Original imperative gallery captures and captions retained. | The images illustrate themes, data, windows and charts. The default v2.6.0 declarative gallery uses updated layouts. | `docs/images/` |
| Platform, dependencies and boundaries | Windows 10 / 11, C++20 MSVC; WebView2 Demo-only | Update when adding platform fallbacks, changing dependencies, or adding/removing material limitations. | README, API, Known limitations |

## Required rechecks for every version

- [ ] **Version and release wording**: confirm README, CHANGELOG, API and documentation site all identify the new version.
- [ ] **Demo `Release / x64` binary size**: read `ZufyUI.exe` in bytes after rebuilding; report bytes and Windows Explorer KiB so KB / KiB are never mixed.
- [ ] **Optional DLL size and licences**: when upgrading the WebView2 SDK, Loader or package contents, update sizes, versions and third-party notices.
- [ ] **Demo memory range**: sample the same scenario and state OS, configuration, window pixels, DPI, backdrop, whether WebView2 is active, the memory metric and duration. Explain material improvements or regressions.
- [ ] **Compile performance**: run `tools/benchmark_build.ps1 -Platform x64 -Configuration Release` and record this release's `latest.json`; never copy old results as current measurements.
- [ ] **Test scope and result**: read module count, assertion totals, failures and extended-matrix justification from this release's logs. If tests were only compiled, say “built only”.
- [ ] **Link-probe sizes**: re-measure Core / All smoke after module-boundary, aggregate-header or CMake-target changes; do not present stale probes as current.
- [ ] **Documentation page count and link scan**: rebuild `docs/site/`, run full `tools/check_repo.ps1`, and synchronize both README files plus this checklist.
- [ ] **Captures, API coverage and wording**: when the Demo adds or removes public controls, refresh feature images, alt text, coverage statements and Known limitations; delete obsolete assets.
- [ ] **Community references and licences**: whenever this release references the community fork or changes third-party SDKs, update `THIRD_PARTY_NOTICES.md`, README and the site's Third-party contributions section.

## Measurement and reporting rules

1. **Binary size**: report `bytes` and `KiB`; state platform, architecture, configuration, compiler and whether symbols are included. Compare the optimized `Release / x64` EXE, not PDB or object files.
2. **Memory**: state whether the number is Working Set, Private Bytes or Commit Size; never mix them. Count external WebView2, Shell and third-party processes separately. Never present a peak as a mean.
3. **Compile performance**: state warm/cold cache, probe name, compiler/toolchain and machine context. Single-machine results are longitudinal regression data only.
4. **Footprint conclusion**: ZufyUI is header-only and has no fixed library-file size. Report both the selective-linkage range and the near-full Demo upper bound so one executable is never presented as a universal fixed cost.
5. **Stale data**: if a metric was not re-measured for this release, mark it “previous baseline, not re-measured” in the release report or omit it; do not label it as a current measurement.

## Minimum release report fields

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

Whenever any value above changes, update this file, `docs/RELEASE_METRICS.md`, both README files, and regenerate `docs/site/`.

---

# Changelog

> Full history with per-item details. README keeps a concise version history.

> Current version: **2.6.0** (source of truth is `ZufyUI_VERSION_STRING` in `src/include/ZufyUI/core/Foundation.h`; this changelog and the API doc header both derive from that macro).

### 2027-01-02 — declarative companion layer, official declarative tooling and expanded engineering pipeline (v2.6.0)
- **Declarative companion layer**: added the optional header-only C++20 `ZufyUIDeclarative.h` (`ZufyUI::decl`) with a typed `Node / Value / Props / Var / Derived / mount`, validation and deterministic export, plus a `Runtime` that directly loads `zufyui.ui.v1`. The layer does not enter `ZufyUI.h`, `Window`, `UIElement`, style providers, measurement, layout, painting or hit routing; nodes lower to official controls only through public setters, child APIs and signals.
- **Public component registration and JSON runtime**: `ComponentRegistry` is the single catalog for 86 built-in and third-party components. `RegisterComponent<T>()` supports property adapters, events, child policies, composite hydration, mount/unmount lifecycle and RAII scoped overrides. Runtime provides keyed reuse, `ViewModel` one/two-way bindings, commands and structured `EventContext`, public property coverage for layout/input/data/charts/date/window controls, Responsive breakpoints/flex/grid/anchors/relative placement, `include` modules, component templates, token themes and external files.
- **Hot reload, watch ownership and failure rollback**: `Watch` covers entry/modules/tokens/materials/images and missing override probes with stable-snapshot confirmation, timestamp/size fast paths, periodic content rechecks and resource revisions. Builtins receive a detached shadow preflight; when a third-party setter/reset/attach throws during commit, Runtime rebuilds the last good document and restores bindings. Window blocks apply only changed fields, changed assets refresh reused `Label` / `ImageViewer` controls, and `Load` or a cross-entry `LoadFile` releases the old watch. Structural Tab/Nav edits preserve selection unless explicitly overridden, and late command registration refreshes `D_UNBOUND_COMMAND`.
- **JSON lookup, mixed file/memory sources and synchronous lazy pages**: added standalone `ZufyUIResources.h` / `ResourceManager` with a resource root, search paths, `@alias` mounts, embedded tables, in-memory `PutText/PutBytes/MountMemory`, `SetFileResolver` and `OnResourceMissing` callbacks. Global and per-name/`**` policies (`FileOnly / EmbeddedOnly / FileFirst / EmbeddedFirst / MountOrder`) control precedence, with revision, cache budget, hit/read/failure stats, preload and eviction. `Runtime::Resources()` / `SetResources()` share sources across documents and `ResourceDigests()` exposes committed dependency digests. `LazyPages` gives each route its own Runtime, IDs and ViewModel, with synchronous `Navigate`, an inactive-page LRU limit, `Cache / ReleaseOnLeave` retention and active-page Watch. Packaging, disk materialization, DLL distribution and custom asynchronous loading pages stay outside the UI library.
- **SettingsStore**: added the header-only, core-independent `ZufyUISettings.h` / `Services/SettingsStore.h` with strict typed scalars, deterministic UTF-8 JSON, injectable `SettingsBackend`, `MemorySettingsBackend` and atomic `FileSettingsBackend`, primary/backup rotation, corrupt-file quarantine and `.bak` fallback, transactional schema migration and a plain-data layout snapshot that never touches windows or themes. Failed loads leave memory and revision unchanged.
- **Declarative component gallery becomes the default single-file demo**: `src/ZufyUIDeclarativeDemo/ZufyUIDeclarativeDemo.vcxproj` is now the first solution item and defaults to `build/demo/<platform>/<config>/ZufyUI.exe`. Release links the static CRT; `Gallery.rc` / `GalleryFiles.inc` embed 32 JSON files, 2 PNGs and the architecture-specific `WebView2Loader.dll` as RCDATA. A default no-argument launch loads directly from embedded resources without extracting page assets, probing source paths or enabling file Watch. Only an explicitly supplied entry-file path reads from disk and enables `Watch` hot reload. The entry and 30 pages provide searchable grouped navigation, page transitions, a custom title bar, style providers, official FileDialog / drag-and-drop / Flyout / date-time / chart / data-view / native HWND and WebView2; the WebView2 host is created only on first entering the Native Windows page, extracts the embedded loader for the target architecture into an exclusive GUID directory under the current user's `LocalAppData`, verifies every byte before loading, and attempts cleanup on normal exit; the WebView2 Runtime must still be installed system-wide. Other host features, WARP/GPU restart switching and the cross-process `--outproc` HwndView remain available; the host boundary and 30-page structure are documented. `tools/build.ps1` builds the main gallery, Debugger, Designer and tests by default; `-SkipDeclarativeDemo` skips the gallery. Windowless validation uses `ZufyUI.exe --validate --report <absolute-path>`.
- **Imperative demo archive and release layout**: the former `src/ZufyUI.vcxproj` / `src/demo/` remains as an archive. Only `tools/build.ps1 -IncludeImperativeDemo` additionally produces `build/demo/<platform>/<config>/archive/ZufyUIImperativeDemo.exe` with an adjacent `WebView2Loader.dll`; `build/declarative-demo/` is kept only for historical local outputs. Releases directly attach the single-file main-gallery `ZufyUI.exe` with SHA256, plus a tools ZIP and SHA256. The ZIP root contains the same single-file `ZufyUI.exe` (no external `ui/` and no external main-gallery Loader), `ZufyUIDebugger.exe`, `ZufyUIDesigner.exe`, compatibility `ZufyUIImperativeDemo.exe` with its `WebView2Loader.dll` and the other existing files; the old imperative app is no longer the default `ZufyUI.exe`. `tools/build.ps1` stops processes only when the caller explicitly lists them in `-KillProcesses`. Embedded single-file resources and on-demand Loader extraction are private demo examples; no generic packager or DLL distribution interface enters the UI core.
- **Official designer rebuilt**: added `src/ZufyUIDesigner/` (`build/designer/x64/Release/ZufyUIDesigner.exe`). A complete `zufyui.ui.v1` JSON document is its single model; the catalog consumes the runtime registry directly, with hierarchy/property/raw-JSON editing, typed constraints, merged undo, atomic saving, external hot reload and Runtime C++ export. `Runtime(window, LayoutHost&)` mounts the preview directly inside the main window's `PreviewDock` at real 390×720 / 720×700 / 960×680 viewports with live responsive relayout; no nested preview Window or second DirectComposition surface is created.
- **Read-only debugger inspection**: `Window::QueryInspection` adds window-scoped read-only commands 24–29; the official debugger adds overview, last-frame damage/PaintPlan, cache, theme, Overlay/Tooltip/Focus and process-window pages, plus extended snapshots, reply magic/length validation, timeout/error distinction and exclusion of the debugger process itself. Unsupported visual fields still produce explicit Runtime diagnostics or rejection.
- **MCP experiment**: added `src/ai/mcp/`, a local Python standard-library stdio JSON-RPC 2.0 experiment that is read-only by default. It supports debugger snapshots/workspaces, trusted process snapshot bridges, and design read/validation/SVG preview/JSON-or-C++ export, candidate dry runs, explicitly confirmed apply and receipt-based undo. It does no networking, performs no automatic process discovery and is not a C++ core dependency.
- **Data and form fixes**: `TableView`, its `DataGrid` descendant (inheriting `TableView`, not `TreeView`) and the independent `TreeView` expose `SetStretchLastColumn / GetStretchLastColumn`. Stretching changes display width and hit geometry only; `GetColumnWidth` keeps configured/auto-measured widths, scroll ranges use unstretched widths, hiding the last column transfers spare width to the previous visible column, and resize hit bands iterate visible columns only. Provider content release/parent cleanup, rich-cell replacement, plain-text override, text-colour cache, row/column effective-width metrics and hidden-header scroll geometry are fixed. `SearchBox` shrinks its editor under finite widths so submit/clear buttons remain inside its bounds and now exposes `SetPlaceholder / GetPlaceholder`.
- **ZufyApp is a separate roadmap**: [ZufyApp](https://github.com/zhc9968/ZufyApp) is an independent planned repository for project-to-release workflows, a general resource/virtual filesystem, packagers, external file materialization, DLL management and custom asynchronous loading. Those responsibilities do not enter ZufyUI's UI core or declarative layer. ZufyUI keeps JSON, page images, optional synchronous file/memory lookup, resolver callbacks and `LazyPages`; users who take only headers or only the companion layer are unaffected. See `app_todo.md`.
- **Community reference and thanks**: thank **whrct22（gitee）** for the [ZufyUI community fork](https://gitee.com/whrct22/ZufyUI) (MIT; reference commit `21dfaf833366f95c8a86f5a3da127eeb2be49b2e`). The official edition referenced and manually adapted its `zufyui.ui.v1` documents/modules, responsive layout, ViewModel bindings, commands and hot reload, along with designer editing/preview, inspection tools, MCP workflows and Settings injectable-backend/backup-migration/layout-snapshot design. Adaptation is limited to the optional companion layer and standalone tools; no community project was imported wholesale, and control instances, layout mounting, painting and events always use the official C++ API.
- **Release checks**　17 modules across x64 / x86 and Release / Debug. All 94,160 checks passed, including 144 resource checks per configuration. Four CMake probes, five-TU linking, named modules and 30 MCP tests passed. The desktop gallery was checked in file mode. The standalone build was checked by comparing all 39 embedded resources against the source files.

### 2027-01-01 — multi-rectangle partial presentation and transparent-hover full-frame regression fix (v2.5.1)
- **Multiple dirty rectangles now reach presentation**: `PresentDamagePolicy::maxDirtyRects` defaults to `4` and is active. PaintPlan diffs, `RequestRepaint(Rect)`, `RequestPresentDamage(Rect)`, focus, Tooltips and multi-range `DrawOverlay` declarations remain independent candidates. Candidates convert to physical pixels with a 1px anti-aliasing guard; overlaps coalesce and excess rectangles merge by final cost including further intersections absorbed by the expanded box. Detailed search is bounded to 64 candidates; larger sets collapse conservatively to their bounding rectangle.
- **One masked replay and one multi-RECT Present**: one rectangle keeps the axis clip. Multiple rectangles clear each region, replay the complete scene once under a single `WINDING` path-geometry mask, and submit all physical RECTs through one `Present1`; `RenderContent()` and `DrawOverlay()` still run once per frame. `fullRepaintAreaRatio` now evaluates the final planned area including required overdraw, and the diagnostic overlay draws each real rectangle separately.
- **Presentation transactions and cache recovery tightened**: a pending whole-element repaint can no longer be narrowed by a later local hint. Unsubscribing or bounding an unknown Overlay first erases its unknown output with a full frame. Each frame restores `Identity / DIPS / SOURCE_OVER`; cache rebuild invalidates before drawing and falls back to direct painting when `EndDraw` fails. Swap-chain creation, resize, Present failure and device recreation require a new confirmed full baseline; failed resize can retry safely and every newly acquired back buffer must match the physical client size. `framesFull / framesPartialAccepted / dirtyRectsSubmitted / pixelsDeclaredDirty / pixelsComposed` accumulate only after successful presentation.
- **Transparent hover no longer becomes full-window damage**: passive `Label`, `Layout`, `LayoutHost`, `PageHost` and `ScrollViewer` roots have no default hover appearance. The new `HoverPaintRequiresProvider()` path repaints their root only when an explicit window/application `StyleProvider` may customize it. This removes the roughly 60% area fallback when the pointer entered the blank gap between navigation and content on the Window properties page. Controls with real hover visuals or state machines keep their own callbacks, and `ScrollViewer` no longer fabricates `OnMouseLeave` on its content root or duplicates `OnMouseMove` dispatch.
- **Release verification**: the final `Release | x64` build rebuilt Demo and `ZufyUIDebugger` and passed **17,685 assertions / 0 failures** across ten modules. Release/Debug × x64/x86 all passed **17,685 / 0** each, **70,740 total**; the extended matrix covers Direct2D geometry masks, DXGI multi-RECT Present, swap-chain resize and hover routing. CMake Core/Data/All smoke, five-TU multi-TU and x64 Release C++20 named modules passed. Demo `ZufyUI.exe` is **4,091.0 KiB (4,189,184 bytes)**. Twenty home-page samples measured Working Set **147.76–152.43 MB** (mean **151.73 MB**) and Private Bytes mean **178.70 MB**. Compile baseline: warm test cache **671 ms**, PCH-backed module **11.550 s**, clean Core **13.502 s**, aggregate Widgets **19.191 s** (**29.6%** lower Core-focused inclusion time). The documentation site contains **328 HTML pages** with 0 broken internal links.

### 2027-01-01 — range-aware Overlay, precise DamagePlan and library-wide partial presentation closure (v2.5.0)
- **Range-aware global Overlay API**: `UIZSignals::DrawOverlay` is now an `OverlaySignal`. Range callbacks receive `OverlayDrawScope` and declare coverage through `DeclareDamage / DeclareNoDamage / DeclareFullWindow`; the window first calls with `rt == nullptr` for DamagePlan planning and then with the real render target. Legacy two-argument subscribers, omitted declarations and undersized ranges still conservatively return to a full frame. `ConnectionOwner::Connect`, free `Connect` and `ConnectWeak` all support the new signal.
- **Dropdowns and Tooltips no longer block partial presentation**: the built-in ComboBox panel and shadow use the same overlay range contract. Tooltip damage shares the exact rounded geometry and contributes old ∪ new bounds to DamagePlan. Once coverage is provable, `PartialWhenSafe` and `SkipUnchanged` no longer drop to full frames merely because an overlay or tooltip exists.
- **Precise composite hover and terminal animation frames**: added public `UIElement::RequestRepaint(Rect)`. Row, cell, tab, splitter, menu-entry, settings-row and scrollbar changes in ListView/TableView/TreeView, TabView, SplitView, MenuBar, SettingsList and ScrollBar submit only their local bounds; composite roots no longer expose item hover as whole-root `Hover`. The active-animation set records only leaf-most active elements, so root containers never re-enter the final pending set.
- **Single-transaction theme switch**: theme application now produces exactly one required full-window commit. Per-element setters during theme application cannot queue additional full frames; once backdrop, colours, caches and Providers are refreshed, the next frame returns to partial presentation.
- **Status-bar opacity reaches the real paint path**: fixes the v2.4.2 documentation/implementation gap where `StatusBar::Draw()` had not multiplied surface opacity. The background now paints `Fluent background × Opacity × SurfaceOpacity`. A new offscreen WIC pixel regression requires alpha around 102 at the default 0.40, neither opaque 255 nor fully transparent 0.
- **Data-control localization completed**: ListView edit titles switch between `Edit item / 编辑条目`, TreeView's default first header follows `DataEditController::SetLanguage()`, and DataGrid source/column/validation/read-only/commit errors plus async-load fallback errors use the same language state.
- **README hero revision**: the `ZufyUI` brand name is enlarged as the primary visual; the old subtitle is removed and “What other UI libraries wouldn't dare to build — in a handful of headers.” moves into its former position in both Chinese and English README files.
- **Release verification**: Release/Debug × x64/x86 all rebuilt Demo and ZufyUIDebugger and passed **17,606 assertions / 0 failures** across ten modules per configuration (**70,424 total**). `--verify-lazy-pages` passed 30/30 pages and `--resource-audit` sampled all 30 pages. CMake Core/Data/All smoke, five-TU multi-TU and x64 Release C++20 named modules passed. Demo `ZufyUI.exe` is **4,074.5 KiB (4,172,288 bytes)**; 20 home-page samples measured Working Set 151.64–156.32 MB (mean 154.67 MB) and Private Bytes mean 178.44 MB. Compile baseline: warm cache 613 ms, PCH-backed module 12.339 s, clean Core 12.433 s, aggregate Widgets 18.189 s (31.6% lower Core-focused inclusion time). The documentation site contains 328 HTML pages with 0 broken internal links.

### 2027-01-01 — partial-present hardening, status-bar material and editor localization (v2.4.2)
- **Present policies now take effect**: application-default `PartialWhenSafe / SkipUnchanged` enters the real render path without a per-window override. `fullRepaintAreaRatio` compares the merged physical dirty area against the client area and falls back to a full frame when reached; `fallbackAreaRatio` records the reason. `maxDirtyRects` remains explicitly reserved for future multi-rectangle planning.
- **Sticky failure recovery**: `EnsureSwapBackBuffer`, `EndDraw` and `Present1` share one failure classifier and retain a full-frame requirement until a successful commit. `DXGI_ERROR_WAS_STILL_DRAWING`, occlusion, device removal/reset, `D2DERR_RECREATE_TARGET` and generic Present failures are covered.
- **PaintPlan bounds completed**: `bleed + shadow extent` no longer depends on offscreen caching. A custom `RenderContent()` that bypasses the base tree is forced to full frames; overrides that call the base and add direct drawing can report client-DIP bounds with the new `RequestPresentDamage(Rect)`, with `fallbackCustomRender` accounting.
- **Unified status-bar surface**: `StatusBar` paints the Fluent `SurfaceAlt` fill multiplied by `Opacity × SurfaceOpacity`, keeping Acrylic/Mica visible. Demo vendor-gradient and Gallery providers no longer default the status bar to fully transparent.
- **Data-edit Flyout localization**: `DataEditController::SetLanguage(English / Chinese)` localizes built-in titles, Enabled, Cancel, Apply and default error text; the Chinese Demo enables it at startup.
- **README artwork rebuilt**: Theme / Data / Charts bilingual posters were composed from user-provided 2000×1400 originals. Originals are retained in `docs/images/originals/`; lossless top-68 px crops are 2000×1332 in `docs/images/gallery-*.png`; final posters are 1920×1080 in `docs/images/promo-*.png`. HWND web captures remain unchanged as requested.
- **Release verification**: Release/Debug × x64/x86 all built Demo and ZufyUIDebugger and passed **17,469 assertions / 0 failures** per configuration across ten modules (69,876 total); `--verify-lazy-pages` passed 30/30 pages. Demo `ZufyUI.exe` is **4,050.0 KiB (4,147,200 bytes)**. The default home page measured 153.2–157.9 MB Working Set over 20 samples (mean 157.2 MB) and Private Bytes mean 177.7 MB. Compile benchmark: 638 ms warm-cache preparation, 7.860 s PCH-backed single-module compile, 9.568 s clean Core probe and 13.215 s aggregate Widgets probe (27.6% reduction in Core-focused inclusion time). The documentation site contains 328 HTML pages with 0 broken internal links.

### 2027-01-01 — two-level caching × dirty-rect partial presentation (v2.4.1)
- **Two-level render cache**: level one caches static visuals on demand in per-element offscreen bitmaps managed by a soft budget and offscreen LRU; level two retains unchanged regions in the swap chain and DWM composition surface. A complete PaintPlan prepass records stable element IDs/generations/revisions, cumulative matrices, clips and paint order, with `PresentDamagePolicy / PresentDamageStats` supporting `FullFrame / TrackOnly / SkipUnchanged / PartialWhenSafe`.
- **Correctness-first DamagePlan**: content, size, cache, transform, clip, order, insertion and removal changes use old projected bounds ∪ new projected bounds. Virtual-list insertion/removal compares relative order only among surviving elements, so global index shifts no longer misclassify later sibling controls as dirty. Global overlays, active tooltips, theme reapplication, non-blocking Present, move/size, device recovery and Present retries that PaintPlan cannot prove still submit full frames; `RequestFullRedraw()` remains the explicit full-window escape hatch.
- **Input paths stop triggering full frames**: focus only damages old/new target bounds; layout invalidation follows old/new PaintPlan rectangles instead of unconditional full presentation; active animations waiting for a later event no longer imply a visual change in this frame; IME composition repaints only the focused text input. `TextBox` / `TextEdit` caret blink is now a discrete window-deadline event instead of a 60 Hz empty animation loop.
- **Truthful dirty-region verification**: Demo “Window properties → Rendering and transitions” adds “Show real dirty region (semi-transparent purple)”, off by default. When enabled it overlays only pixels actually updated by the current frame; turning it off triggers a full repaint to erase old purple. The live diagnostic readout now updates locally without invalidating page layout and exposes per-reason full-frame fallback counters.
- **Task Manager old/new captures**: on the same progress-ring page at 1000×700, DPI 200%, Acrylic, old v2.3.8 → new v2.4.1: DWM GPU 49.9% → **12.1%** (−75.8%), total GPU 58% → **17%** (−70.7%), ZufyUI GPU 8.1% → **4.9%** (−39.5%), DWM memory 230.8 → **190.2 MB** (−17.6%), ZufyUI memory 144.1 → **135.0 MB** (−6.3%), ZufyUI CPU 0.8% → **0.3%**. An earlier generic performance-counter result that reported DWM GPU as 73%→72% did not match Task Manager’s per-process scope and is withdrawn.
- **Release verification**: Release/Debug × x64/x86 all built Demo and ZufyUIDebugger and passed **17,395 assertions / 0 failures** per configuration across ten modules (69,580 total over four configurations); `test_controls` has 634 checks. Demo `ZufyUI.exe` is **4,049.0 KiB (4,146,176 bytes)**. The default home page measured 155.5–161.2 MB Working Set over 20 samples (mean 159.5 MB) and Private Bytes mean 178.7 MB. Compile benchmark: 617 ms warm-cache preparation, 8.003 s PCH-backed single-module compile, 9.350 s clean Core probe and 12.963 s aggregate Widgets probe (27.9% reduction in Core-focused inclusion time). The documentation site contains 328 HTML pages with 0 broken internal links.

### 2026-12-28 — window render-cache budget and DWM visibility power saving (v2.3.8)
- **Window-level per-element cache budget**: added `Window::RenderCachePolicy`, `RenderCacheStats`, `Set/GetRenderCachePolicy`, `GetRenderCacheStats` and `TrimRenderCache()`. Defaults are a 64 MiB soft budget and 1200 ms offscreen grace; under pressure only offscreen bitmaps are evicted by least-recent visibility, the currently visible working set is never force-evicted, and entries rebuild in the same frame when scrolled back. Card's cache-off default, shadow quality and Provider paint semantics remain unchanged.
- **Observable and controllable reclamation**: stats report total/visible/offscreen bytes and entries, peak and cumulative evictions in real time. `SetRenderCachePolicy` immediately trims under the new policy; `TrimRenderCache()` force-releases every currently invisible cache and returns released bytes. Recency is stored on the element itself, avoiding a raw-pointer registry that could dangle.
- **DWM cloak awareness**: `MarkRepaint`, frame-clock continuation and `UpdateTimerState` now share one render-visibility check that also reads `DWMWA_CLOAKED`; windows cloaked by virtual-desktop switches or DWM pause their frame clock and animation advancement, then resume when visible.
- **Documentation and verification**: the bilingual API reference adds a window per-element render-cache budget chapter. The final `Release | x64` rebuild of Demo and ZufyUIDebugger passed **17,316 assertions / 0 failures** across 10 modules (`test_controls` now 555 checks, including real post-scroll offscreen eviction, visible-cache preservation and byte accounting); `--verify-lazy-pages` passed 30/30 pages. Demo `ZufyUI.exe` is **4,025.5 KiB (4,122,112 bytes)**. In the default 1000×700 logical window (2000×1400 pixels at DPI 200%) with Acrylic, 20 samples measured Working Set 151.4–156.1 MB with a 153.9 MB mean and Private Bytes mean 177.9 MB. Compile benchmark: 620 ms warm-cache preparation, 6.840 s PCH-backed single-module compile, 11.284 s clean Core probe and 16.628 s aggregate Widgets probe (32.1% reduction). The documentation site rebuilt to **326 HTML pages**.

### 2026-12-28 — data-view auto sizing, arbitrary content and async failure states (v2.3.7)
- **ListView / TableView / TreeView auto sizing**: ListView adds per-source-row height overrides, content-based row-height measurement at the available width, limits and vertical padding; TableView / TreeView add auto column width, auto row height, limits, padding and explicit recalculation. Manual column widths and row/node height overrides take precedence over auto measurement, and clearing an override restores auto policy.
- **Stable sampling without scroll drift**: TableView / TreeView auto column width now samples a fixed set comprising the first N rows in current view order (128 by default, `0` scans all). Scrolling never changes the sample set, and width changes no longer discard measured heights for offscreen rows. This fixes the Demo's last table where column 0 jumped between 198 and 218 px while scrolling and row-height fallback disturbed the visible range.
- **Arbitrary cell and node content**: TableView adds `SetCellContent` / `ClearCellContent` / `SetCellContentProvider` and TreeView adds `SetNodeContent` / `ClearNodeContent` / `SetNodeContentProvider`, following ListView's arbitrary-content model. Content binds on demand within the visible region, interactive controls consume pointer input, sorting/reset follows content lifetime, and offscreen provider cache entries are pruned and detached from their parent.
- **Async failure and retry**: when an async provider in any of the three views throws, it records the error, shows customizable loading/failed placeholders, emits `AsyncLoadFailed(std::exception_ptr)`, and exposes `IsAsyncLoading` / `HasAsyncLoadFailed` / `GetAsyncLoadError` / `RetryAsyncLoad`. TreeView on-demand child loading additionally provides `IsNodeLoading` / `IsNodeLoadFailed` / `RetryAsyncNodeLoad(node)`. Retry is always caller initiated and never loops automatically.
- **Range scheduling and cache correctness**: async fetching now plans missing source ranges and schedules them sequentially, so scroll/filter changes request only currently needed ranges. Custom-content and async caches follow source-row moves, inserts, removals, sorting and reset invalidation, preventing stale rows or dangling parents.
- **Demo and documentation**: the Demo's data pages are consolidated into a visual acceptance surface covering auto row height/column width, stable sampling, table/tree arbitrary content and async failure/retry. The bilingual API reference adds three v2.3.7 chapters with Recommended, Warning and Version markers.
- **Independent-audit hardening**: after the read-only DSH review, added auto-row-height scroll anchoring and target re-evaluation, remapped TableView content and async caches for structural row/column edits and physical sorting, pruned stale TreeView node content when columns shrink, migrated/remapped virtual ListView content on row removal and rejected already-parented content, and made device-resource release recursive. Async batches now validate `first`, row/column counts and per-row width; invalid responses enter the failed state instead of writing to wrong rows or causing a request storm. Sparse source-range planning no longer collapses into a giant interval when gaps equal the merge threshold.
- **Verification**: the default `Release | x64` full rebuild of Demo and ZufyUIDebugger passed **17,304 assertions / 0 failures** across 10 modules (single Release x64 configuration; no extended matrix because system interop is unchanged); `--verify-lazy-pages` passed 30/30 pages. Demo `ZufyUI.exe` is **4,018.5 KiB (4,114,944 bytes)**. In the default 1000×700 logical window at DPI 200% (2000×1400 pixels) with Acrylic, 20 samples measured Working Set 151.4–156.0 MB with a 155.8 MB mean and Private Bytes mean 177.9 MB. Compile benchmark: 614 ms warm-cache preparation, 6.625 s PCH-backed single-module compile, 11.707 s clean Core probe and 17.028 s aggregate Widgets probe (31.2% reduction). The documentation site rebuilt to **324 HTML pages**.

### 2026-12-26 — README, documentation site and Gallery presentation refresh (v2.3.6)
- **Bilingual README and documentation entry points**: rewrote project scope, core capabilities, quick start, quality evidence and known boundaries in both README files. The hero uses a Fluent blue-white HTML structure with three monochrome SVG icons; four feature images show real StyleProvider theme renders, TableView with its open Flyout, real WebView2 pages for Bilibili / YouTube / Google, and LineChart with Bézier smoothing, area fill, markers and shadow enabled. Manual image jump links were removed because the documentation runtime already provides image preview.
- **Measured footprint and version-sensitive checklist**: added the size, memory and measured-data section plus dedicated [`docs/RELEASE_METRICS.md`](docs/RELEASE_METRICS.md) / [`docs/RELEASE_METRICS.en.md`](docs/RELEASE_METRICS.en.md), recording the 3,791 KiB (3,881,984 bytes) `Release | x64` Demo EXE, 36.5 / 599 KiB Core / All link probes, and approximately 120–160 MB mean Demo memory on Windows 11 in a 2000×1400 window at DPI 200% with Acrylic enabled. The text explains the surface and offscreen-cache cost of 200% scaling and commits to further optimization. Every release must re-measure and synchronize this checklist; the rule is recorded in `AGENTS.md`.
- **Gallery presentation**: TableView actions are grouped into cards for selection/columns, sorting/filtering and scale/rich content, with long button labels shortened; BarChart and LineChart action rows are grouped by purpose, and the LineChart sample enables smoothing, area fill, markers and shadow by default. These are Demo presentation changes only; public library APIs, control runtime behaviour and the default Fluent Provider are unchanged.
- **Documentation site and release scope**: added bilingual version-sensitive-data pages and prominent Engineering / Metrics / Changelog link cards, regenerated `docs/site/`, and passed the final gate with **318 HTML pages and 0 broken internal links**. Because runtime code is unchanged, the user-authorized release skips repeated local full builds and popup self-tests; the v2.3.5 Release x64 and four-configuration full-test baselines remain the runtime reference, while the GitHub Release workflow still rebuilds and packages the Demo from this tag.

### 2026-12-26 — External HWND host and real WebView2 integration (v2.3.5)
- **HWND re-parenting and sizing**: `HwndView::SetContentHwnd` now strips top-level `WS_POPUP / WS_CAPTION / WS_THICKFRAME` chrome before `SetParent`, sets `WS_CHILD`, and immediately sizes the external HWND to the host client rectangle. This removes the old behavior where an external window retained its original size until the next host resize.
- **Detach and lifetime**: `HwndView` unregisters its overlay synchronization callback when detached from a window, preventing stale sync from a removed control; destruction closes owned content and clears the host/region state. The `WebView` adapter adds `Close()` / `IsAttached()`, closes controllers in its destructor and releases the previous attachment before re-attaching.
- **Real WebView2 Demo**: the Demo Native HWND page dynamically loads `WebView2Loader.dll` from the Demo-only Microsoft WebView2 SDK `1.0.3967.48`, creates a real Environment/Controller and hosts it in the `HwndView` popup. It defaults to `https://www.example.com/` and includes URL input, load button, runtime/navigation status and Loader/Runtime fallback. Fixed WebView2 Chrome child windows staying hidden when the parent host was hidden at creation by re-toggling Controller `IsVisible` after the host is shown.
- **Visual verification and smoke**: the Native HWND page is now a clean vertical scroll layout with the real WebView2 card at the top. `--webview2-smoke` creates a real controller, navigates to `example.com`, verifies a visible child HWND and clean window-close lifecycle, and reports `ready/completed/succeeded/visibleChild/lifecycle` on x64 and x86 Release.
- **Regression and release engineering**: added the `native-hwnd-host` suite for external HWND re-parenting, style, sizing, region clipping, visibility, detach and destruction; SDK files live only under `src/demo/third_party/webview2/` with Microsoft notices in `THIRD_PARTY_NOTICES.md`. Added `tools/package_demo.ps1` and `.github/workflows/release.yml`: every GitHub Release automatically packages `ZufyUI.exe + WebView2Loader.dll + README/License/Notices` as `ZufyUI-<tag>-win64.zip` and uploads its `.sha256`. The agent testing policy now defaults to `Release | x64` and expands only for system/platform-related changes.
- **Verification**: because this version changes HWND/WebView2 system interop, the matrix was expanded to x64/x86 × Release/Debug. All four configurations rebuilt Demo and ZufyUIDebugger and passed **17,053 assertions with 0 failures** across 10 modules per configuration (**68,212 total**); `test_controls` runs 543 checks (including 36 new `native-hwnd-host` checks), `test_async` 7,045 and `test_style_safety` 8,368. x64 and x86 Release `--webview2-smoke` both returned `ready=1 / completed=1 / succeeded=1 / visibleChild=1 / lifecycle=1` with final source `https://www.example.com/`. CMake Core/Data/All smokes, multi-TU x64 Release/Debug and x86 Release, and x64 C++20 named modules Release/Debug all passed. The x64 Release benchmark recorded 644 ms warm-cache preparation, 10.41 s PCH-backed single-module compile, 9.06 s clean Core probe and 12.89 s aggregate Widgets probe (29.8% lower focused-include time).

### 2026-12-26 — True viewport virtualization for TextEdit and 100k-line stress demo (v2.3.4)
- **Viewport-virtualized DWrite layouts**: TextEdit separates lightweight `LineMetrics` for the full history (height, width, single-row height, measured flag) from DWrite `LineEntry` objects. Layouts live in an LRU cache sized by visible rows with a hard cap of 1024; only viewport lines are created and offscreen entries are evicted.
- **Lightweight offscreen metrics**: unvisited lines retain estimated metrics without creating DWrite layouts; entering the viewport measures and corrects them. `NoWrap` uses the exact uniform line height, while `WidgetWidth` converges wrapped heights through real measurements as lines become visible.
- **Viewport-only traversal**: text drawing, selection, gutter, caret and hit-testing are bounded to visible lines; remote edits and appends create no layouts for invisible lines. Global font/wrap/tab changes clear geometry caches but still lazily create layouts only for the viewport.
- **Demo stress test**: the multiline text page now includes a 100k-line virtual-viewport card with rebuild, append 100, jump top/bottom, locate/edit line 50000, wrap toggle, and live line/layout/creation counters with the 1024 cap.
- **Verification**: all four x64/x86 × Release/Debug configurations rebuilt Demo and ZufyUIDebugger and passed **17,017 assertions with 0 failures** across 10 modules (68,068 total across four configurations); `test_input_controls` runs 279, `test_core_layout` 266, `test_controls` 507, `test_style_safety` 8,368 and `test_uia_threading` 32. Demo `--verify-lazy-pages` passed 30/30 pages (page 13 includes the 100k-line virtual-viewport stress card; 1,985 elements total). CMake Core/Data/All smokes, multi-TU x64 Release and x64 Release C++20 named modules passed. The x64 Release build benchmark recorded 707 ms warm test-cache preparation, 7.43 s PCH-backed single-module compile, 10.04 s clean Core probe and 13.71 s aggregate Widgets probe (26.8% lower focused-include time).

### 2026-12-26 — Incremental TextEdit editing and line-layout cache reuse (v2.3.3)
- **Incremental editing transaction**: TextEdit input, deletion, paste, selection replacement, drag, IME, undo and redo now share one range-edit path. Only affected line-index entries and DWrite line layouts are invalidated; unchanged lines reuse their existing cache entries.
- **Append and whole-text updates**: `AppendPlainText()` uses a dedicated append fast path. `SetPlainText()` / `SetText()` accept rvalue moves and find the minimal edit interval through a common-prefix/suffix diff, so appending to the end of a long log no longer rebuilds every historical line.
- **Public incremental API**: added `TextEdit::ReplaceRange(start, length, replacement)` and the zero-copy read-only view `GetTextView()`. Log/terminal-like controls can keep each update bounded to the modified range.
- **Incremental undo and metrics**: undo records now store local removed/inserted text instead of full-document snapshots, so 200 steps no longer retain 200 copies of the document; `EnsureMetrics()` starts from the first dirty line. Global geometry changes such as wrap mode, font, size or tab stop still invalidate every line deliberately.
- **Correctness fixes and regression coverage**: fixed stale line-layout reuse after font/tab-stop changes; added 400-round randomized cross-line edit comparison, undo/redo, selection input, newline merge, CRLF and read-only rejection tests, with real layout-creation counters asserting that only affected lines rebuild.
- **Verification**: all four x64/x86 × Release/Debug configurations rebuilt Demo and ZufyUIDebugger and passed **16,994 assertions with 0 failures** across 10 modules (67,976 total across four configurations); `test_input_controls` runs 256, `test_core_layout` 266, `test_controls` 507, `test_style_safety` 8,368 and `test_uia_threading` 32. Demo `--verify-lazy-pages` passed 30/30 pages (only the 96-element home page is prebuilt; all pages total 1,985 elements). CMake Core/Data/All smokes, multi-TU x64 Release and x64 Release C++20 named modules passed. The x64 Release build benchmark recorded 656 ms warm test-cache preparation, 7.25 s PCH-backed single-module compile, 11.86 s clean Core probe and 17.32 s aggregate Widgets probe (31.5% lower focused-include time).

### 2026-12-25 — Cache, animation, backdrop resource and diagnostics stability patch (v2.3.2)
- **Viewport-aware offscreen caching**: the cache pre-pass and final composition share `PaintTraversal` (accumulated clips and child transforms); fully offscreen elements no longer allocate per-element GPU bitmaps. Unconsumed dirty marks enter a deferred queue without driving empty frames and rebuild on the first visible frame; shadow bleed, transformed entry and offscreen recolouring have real allocation/repaint assertions.
- **Clip-aware animation**: `UIElement::TickAnimation()` / `IsAnimationTickEligible()` unify container forwarding; subtrees culled by an ancestor or scrolled out of view neither advance nor enter the active set, and resume with one clamped frame step when visible again. `Window::SetAnimationsPaused()` pauses all window animation while retaining input and static repaints.
- **Perpetual controls and hidden pages**: `ProgressRing` reuses immutable D2D geometry in radius + 1° sweep buckets with rotation; `Skeleton` bypasses static Label bitmap caching and draws directly; empty TreeView indicator state resets instead of staying falsely active; PageHost uses a window deadline to release hidden-page resources exactly when the grace period expires.
- **FrameStats and performance diagnostics**: FrameStats reports `frameIntervalMs / advanceMs / cacheMs / composeMs / presentMs / frameMs`, with compatibility `renderMs = cacheMs + composeMs` excluding blocking Present; `visibleCount` resets each frame. Debugger samples App GPU, DWM GPU, System GPU, Working Set, Private, GPU Dedicated and GPU Shared separately.
- **Process-level Mica reuse**: Mica windows in the same process share one baked wallpaper swap chain/composition surface; each window keeps only its SpriteVisual and offset. Wallpaper timestamp/size, virtual-screen bounds or Mica parameter changes rebuild once. Acrylic keeps the shared system-noise brush and per-window HostBackdrop chains.
- **UIA STA contract**: `Window::Create` explicitly rejects MTA threads before creating an HWND. Cross-process STA/MTA client coverage exercises Invoke, Toggle, Value, RangeValue, SetFocus, concurrent UI mutation and nested message-loop reentry; observed provider calls return on the STA UI thread. Fixed Slider / ScrollBar RangeValue being incorrectly read-only.
- **Demo resource baseline**: all 30 page slots retain stable indices, only the home page is prebuilt, and other original builders run on first visit; the status bar reports element/cacheable/perpetual counts and `--verify-lazy-pages` validates the catalog. View menu adds “Pause demo animations”.
- **Layout measurement contract**: `MinWidth / MinHeight / MaxWidth / MaxHeight` now clamp the final `DesiredSize` returned by `UIElement::Measure()`, so parents and `Arrange` no longer operate from different sizes. This fixes `RowBox::SetMinHeight()` affecting arrangement but not Card measurement inside `ColumnBox → Card`, which previously drew the last row through the card border.
- **Sized labelled selection controls**: `ToggleSwitch::SetSize()` and `CheckBox::SetSize()` now size only the track/box; the whole control is measured from content or constrained with `SetWidth / SetHeight`. Added `SetTrackSize / GetTrackRect` (ToggleSwitch) and `GetBoxSize / GetBoxRect` (CheckBox). This fixes labelled controls inside a `RowBox` treating the indicator width as the whole-control width, collapsing label space and overlapping following text.
- **Verification**: all four x64/x86 × Release/Debug configurations rebuilt Demo and ZufyUIDebugger and passed **16,960 assertions with 0 failures** across 10 modules (67,840 total across four configurations); `test_controls` runs 507, `test_core_layout` 266, `test_style_safety` 8,368 and `test_uia_threading` 32. Demo `--verify-lazy-pages` passed 30/30 pages (only the 96-element home page is prebuilt; all pages total 1,985 elements). CMake Core/Data/All smokes, multi-TU x64 Release/Debug plus x86 Release, and x64 Release C++20 named modules passed. The x64 Release build benchmark recorded 677 ms warm test-cache preparation, 9.16 s PCH-backed single-module compile, 12.08 s clean Core probe and 20.85 s aggregate Widgets probe (42.1% lower focused-include time).

### 2026-12-20 — StyleProvider cache correctness, unified frame pacing and complete menu sizing (v2.3.1)
- **StyleProvider cache correctness and LRU**: `StyleCacheKey` now includes `stateProgress`, `backdrop` and `dpi`; continuous animation progress bypasses the generic cache while settled states remain cached. Capacity overflow evicts one LRU entry instead of clearing the whole map; added `Window::SetStyleCacheCapacity / GetStyleCacheCapacity / GetStyleCacheSize`.
- **Unified frame-rate limit**: `SetFrameRateLimit` now works on the default blocking Present path, non-blocking Present and runtime transitions. Fixed stopped-clock state and stale deadlines so `limit → 0 → limit` cannot stall or starve framework timers, and low-FPS delta clamping no longer slows animation.
- **Complete menu measurement**: `MenuBar` measures its real intrinsic entry width instead of treating the parent's available width as its own. `MenuWindow` uses a conservative fallback, reserves the actual shortcut width and keeps a safe horizontal margin, so unconstrained menus no longer truncate labels such as "打开… / 撤销 / 重做" to ellipses.
- **Regression tests**: added cache key/LRU/dynamic-progress/DPI coverage, real-message-loop blocking/non-blocking frame pacing plus runtime reset/heartbeat coverage, and menu intrinsic/popup width regressions; full release-matrix results are recorded at the end of this version entry.
- **Verification**: all four x64/x86 × Release/Debug configurations rebuilt Demo and ZufyUIDebugger and passed **16,653 self-test assertions with 0 failures** across nine modules (66,612 total across four configurations); `test_controls` runs 271 and `test_style_safety` 8,368. CMake Core/Data/All smokes, multi-TU x64 Release/Debug plus x86 Release, and x64 Release C++20 named modules passed. x64 Release build benchmark: 825 ms warm test-cache preparation, 11.29 s PCH-backed single-module compile, 19.65 s clean Core probe and 30.12 s aggregate Widgets probe (34.8% lower focused-include compile time).

### 2026-12-20 — user-editable data controls, custom Flyout content and arbitrary ListView content (v2.3.0)
- **Data-control Flyout editing**: added the shared imperative `DataEditing.h` layer. ListView / TableView / DataGrid / TreeView open an independent Flyout on double-click, F2 or configured Enter; the library owns anchoring, lifetime, validation, errors, commit/cancel and default Text/Number/Choice/Boolean panels without mutating caller data.
- **Fully custom editor content**: `SetEditorFactory` receives `DataEditRequest` and `DataEditActions` and returns arbitrary `UIElement` content plus optional read-value/error/focus callbacks; `SetEditorFlyout` configures placement, size, arrow, shadow, dragging, Pin and background. A rejected validation/commit keeps the Flyout open and shows the message.
- **DataGrid compatibility**: `SetEditor(sourceColumn, GridEditor::...)`, `EditCell`, `ValidateCell`, `Undo` and `Redo` remain compatible. Editing rules follow source columns across reorder, and source/structural changes cancel stale sessions.
- **Arbitrary ListView content**: added `AddItemContent` / `SetItemContent` / `ClearItemContent`, lazy `SetItemContentProvider`, `SetItemContentPadding` and `GetItemContent`. Any `UIElement` layout may be placed in a row; button mode keeps ListView-owned inset rounded hover/selection backgrounds and indicator, arranges custom content inside the button's real content rect and clips it to the viewport.
- **Interactive content**: focusable controls (or custom `IsPointerInteractive()` overrides) receive clicks while empty space selects the row; nested hover updates the owning row through HoverTick. Move/swap/sort carry row content with the row, disabled rows block interaction, provider creates/caches only touched visible rows, `NotifyChanged` / `NotifyReset` invalidate cached content by range, and removal detaches but does not destroy caller-held `shared_ptr`s.
- **Demo and API docs**: the data page now demonstrates editable DataGrid/TreeView and button-mode arbitrary ListView content; bilingual API chapters were added for arbitrary ListView content and Flyout data editing.
- **Single render model**: removed the inactive `RenderHost`, wake/liveness tokens and `RenderOnThread` remnants left in `Window.h` after v1.27.1. UI-thread layout, animation, drawing and presentation are now the only supported path. `OnPaint` holds `renderLock_` like `RenderNowSync`, and `uiAnimating_` is published at the end of each frame so the timer and present-driven continuation cannot double-submit animation frames.
- **Message-loop hardening**: `AppCore::Run` and `Window::RunModal` dispatch only while `GetMessage > 0`; on `-1` they capture `GetLastError()`, write a `MessageLoop` error and return `-1`. `RunModal` reposts a consumed `WM_QUIT` for the outer loop. The demo out-of-process loop follows the same contract.
- **Exception barriers**: `ZSignal` `NewThread` slots, synchronous `UIThread` calls and `WM_UI_TASK` delivery now pass through `detail::InvokeGuarded`; C++ exceptions are logged via `RecordError()` under `Signal` / `UIThread` and cannot escape a detached thread or `WndProc`. Synchronous `CurrentThread` slots retain exception propagation. Existing `RunAsync` task/callback boundaries remain in place.
- **Regression tests**: the new `test_data_editing` module covers real double-click/F2, validation failure, Apply/Cancel/external close, fully custom content, Flyout configuration, List/Tree/DataGrid editing, arbitrary button-mode content clicks, row hover, disabled rows, move, lazy provider and reset; `test_signals` retains the 20 message-loop/cross-thread exception assertions. Final matrix results appear at the end of this version entry.
- **Flyout synchronous-close hover lifetime**: fixed the UAF where clicking Apply committed and cleared Flyout content while only the top-level element was unregistered; a nested button remained in `Window::currentHovered_` and `OnMouseUp` returned to `UpdateHover` with freed memory. `UIElement::SetParent` now recursively unregisters focus/hover/press/capture pointers for the whole subtree before clearing `windowId_`; `SetRootLayout` uses the same path, and `OnMouseUp` only dispatches a captured element if it is still registered. Added nested `ClearChildren`, root-replacement and synchronous-destruction regressions plus a real `WM_TIMER(id=1) → HoverTick` arbitrary-row hover check.
- **Optional C++20 named-module link compatibility**: MSVC 14.52 header-unit imports clone the destructible `thread_local` inside `Flyout::Active()` into the importing module TU and emit a C++-mangled `__tlregdtor` reference that does not match the C CRT symbol. The official library supports one UI thread, so the active Flyout stack is now process-wide UI state; `module_smoke` also fires `ZSignal::Fire` to verify imported-module link and runtime behavior.
- **Verification**: all four x64/x86 × Release/Debug configurations rebuilt Demo and ZufyUIDebugger and passed **16,595 self-test assertions with 0 failures** across nine modules (66,380 total across four configurations); `test_data_editing` runs 100 checks and `test_controls` 242. Static gates confirmed 17 public facades, 45 module headers/continuations, an acyclic six-layer graph and bilingual API code-block parity. All three CMake smokes (Core/Data/All), multi-TU x64 Release/Debug plus x86 Release, and C++20 named modules x64 Release/Debug plus x86 Release passed. x64 Release build benchmark: 818 ms warm test-cache preparation, 9.56 s PCH-backed single-module compile, 10.77 s clean Core probe and 16.41 s aggregate Widgets probe (34.4% lower focused-include compile time).

### 2026-12-20 — Modular source layering, CMake and optional C++20 modules (v2.2.0)
- **Community reference and thanks**: the v2.2.0 direction of splitting monoliths by responsibility, keeping public aggregate entry points and evaluating optional C++20 modules was informed by the modularization work in the ZufyUI community fork maintained by **whrct22（gitee）** (<https://gitee.com/whrct22/ZufyUI>, MIT). The official edition copied no community code and imported none of its declarative UI, StyleManager, ViewModel or responsive-layout route; it manually split, reviewed and verified the official aggregate sources instead. Thank you, whrct22（gitee）, for sharing the engineering direction.
- **Source layers**: the former 11,488-line `ZufyUI.h`, 15,520-line `ZufyUIWidgets.h`, 7,276-line `ZDataViewer.h` and related monoliths now live under `src/include/ZufyUI/{core,style,platform,drawing,controls,data,charts,services,professional,dsl}/` as 43 responsibility headers plus the `core/WindowAccessibility.inl` continuation. Every legacy public header remains a compatibility aggregate with unchanged location, include path, public signatures, signals and default Fluent appearance.
- **Minimal dependencies and root-cause fixes**: `ViewCore.h` no longer pulls all extra forms in for `Label`; `ListView.h` now includes `InputScrollingControls.h` for `CheckBox`, and `DataGrid.h` includes `ExtraFormControls.h` for `NavigationView`. `WidgetBase.h` keeps only image basics while `BasicControls.h` owns drag/drop. The UIA/debug channel was previously defined only in high-level `WindowTool.h`, leaving missing symbols in real focused builds; it is now Core-owned `WindowAccessibility.inl`, included by `Window.h`, which closes the Core dependency graph.
- **CMake build graph**: added `src/CMakeLists.txt`, `src/CMakePresets.json` and `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All` INTERFACE targets, plus runnable Core, Data and All smokes. `Drawing` contains only low-level Images/Vector, while dependency-heavy `Draw.h` belongs to `Controls` so targets stay acyclic. The MSBuild release entry points remain unchanged.
- **Multi-TU and dependency gate**: `src/tests/multi_tu/` is now five independent TUs including only `core/Application.h`, `controls/BasicControls.h`, `data/ListView.h`, `professional/Professional.h` and `core/StyleBridge.h`, with no aggregate headers or shared PCH, verifying inline theme state and cross-module linkage. New `tools/check_modules.py` checks layers, upward edges, reverse facade includes, cycles and `.ixx` declarations across 44 module headers/continuations and is wired into `check_repo.ps1`.
- **Optional C++20 named modules**: `modules/` exports `ZufyUI.Core / Widgets / Data / Professional` and the `ModuleData.h` header-unit umbrella. `tools/build_modules.ps1` compiles and content-caches header units and module IFCs, supplies an independent bridge TU for Windows SDK WRL inline statics, and imports all four modules in `module_smoke.exe`. The default header-only route has no dependency on this feature.
- **Compile benchmarks and tooling**: new `tools/benchmark_build.ps1` and clean probes record warm test-cache preparation, PCH-backed single-module compilation and focused Core versus aggregate Widgets timings in ignored `build/cmake/benchmarks/latest.json`. `vs_tools.ps1` adds `Resolve-CMake`; CI adds CMake smokes, multi-TU and x64 named-module verification.
- **Docs and version**: Engineering, README, API header chapter, APPENDIX, AGENTS and TODO document the six layers, CMake/module commands and new `build/cmake`/`temp/benchmarks` layout. The single version source moved with its implementation to `src/include/ZufyUI/core/Foundation.h`, and `build_docs.py`/`export_ascii.py` now read it there; ASCII export recursively includes `.h/.inl/.ixx`, new tests, CMake and scripts.
- **Verification**: all four x64/x86 × Release/Debug configurations rebuilt Demo and ZufyUIDebugger and passed all 16,468 assertions across the eight self-test modules (0 failures per configuration; 65,872 total). Static gates confirmed 17 public facades, 44 module headers/continuations, an acyclic six-layer graph and bilingual API code-block parity. All three CMake smokes (Core/Data/All), multi-TU x64 Release/Debug and x86 Release, and all four C++20 named modules in x64 Release/Debug passed; a repeated Release module run hit every header-unit/interface cache. Measured x64 Release baseline: 615 ms warm test-cache preparation, 6.77 s PCH-backed single-module compile, 10.32 s clean Core probe and 14.63 s aggregate Widgets probe (29.5% lower focused-include compile time on the same machine in the same run).

### 2026-12-19 — Engineering documentation as a top-level page (v2.1.2)
- **Documentation navigation**: moved the engineering folder guide, every `tools/` script description, build/test/cache layout and common commands from README into standalone [`docs/ENGINEERING.md`](docs/ENGINEERING.md) / [`docs/ENGINEERING.en.md`](docs/ENGINEERING.en.md), and added an "Engineering" entry under Project Documentation at the same level as README and Changelog in the documentation site. README now links to the dedicated page.
- **Scope**: documentation-navigation-only change; no runtime library, public API or default Fluent behavior changes. `docs/site/` was regenerated.

### 2026-12-19 — Engineering cleanup, layered folders and module tests (v2.1.1)
- **Community reference and acknowledgement**: the boundary handling that makes `IDataObject::SetData` release `STGMEDIUM` on failing paths when `fRelease=TRUE`, as required by COM ownership, was referenced from commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd` in the ZufyUI community fork maintained by **whrct22（gitee）** (<https://gitee.com/whrct22/ZufyUI>, MIT). The official edition did not copy it wholesale: it was manually adapted to function-scoped RAII while retaining the existing effect parsing, and regression assertions were added for null `FORMATETC`, `tymed` mismatch, undersized buffers, `fRelease=FALSE` and the success path. Thank you, whrct22（gitee）, for the contribution.
- **Repository layout**: the root now keeps only standard metadata plus `src/`, `build/`, `docs/`, `tools/` and the ignored `temp/` cache. Public headers live in `src/include/`; demo source/PCH/resources/icons live in `src/demo/`; tests, debugger and project files live in `src/tests/`, `src/ZufyUIDebugger/`, `src/ZufyUI.slnx` and `src/ZufyUI.vcxproj`. Integrators add `src/include` to the include path; public header names and API signatures are unchanged.
- **Build outputs and cache separation**: `build/` allows only `demo/` (EXE/PDB/SystemDump), `debugger/` (EXE/PDB), `obj/` (MSBuild intermediates) and `tests/` (`bin/symbols/logs/results/helpers`). Test PCH/OBJ/hash caches and ASCII temporary export live under the gitignored `temp/`. Old `final*`, `provider-test*`, `fork-review`, `docs-*`, `legacy-*` and loose logs were removed; `tools/clean_build.ps1` provides guarded cleanup.
- **Module tests and runner**: the monolithic `zufyui_tests.cpp` was split into shared `test_pch.h`/`test_harness.h` plus eight independent module EXEs (core-layout, async, controls, style-safety, signals, flyout, input-controls, professional), still covering all 39 suites and 16,468 assertions. `tools/run_tests.ps1` now supports shared-PCH incremental caching, per-module hash invalidation, parallel compilation/execution and failure isolation; logs, compile logs, `summary.txt` and `latest.txt` are preserved per run. Existing `-Suite`/`-ListSuites`/`-BuildOnly`/`-ForceRebuild` remain, with new `-MaxParallel`/`-BuildParallel` options.
- **Engineering scripts and CI**: added `tools/check_repo.ps1` covering bilingual API parity, BOM, layout/build hygiene, pure-ASCII/PowerShell syntax, Python syntax, diff whitespace and `docs/site` link checks; added GitHub Actions CI. `tools/export_ascii.py` fixes an O(n²) regex scan and defaults to `temp/ascii/`; `tools/configure_dumps.ps1` points WER LocalDumps at the new executable directory; the Demo writes local minidumps beside its executable.
- **Documentation**: Chinese and English READMEs gained an "Engineering, scripts and project layout" chapter explaining every folder, every script, JSON and audit snapshot plus common commands. API header sections now reflect `src/include`, `temp/ascii` and the current version; AGENTS, TODO, CI cache keys and bilingual CHANGELOG were synchronized.
- **Verification**: x64/x86 × Release/Debug configurations rebuilt Demo, ZufyUIDebugger and ran all eight module tests: **16,468 passed, 0 failed** per configuration. `tools/check_repo.ps1` passed all checks (306 site HTML pages, 0 missing links); `docs/site/` was regenerated for v2.1.1.

### 2026-12-19 — Community eight-layer imperative sync completed (v2.1.0)
- **Community reference and acknowledgement**: the latest community capability sync in this release was referenced and manually adapted from the imperative eight-layer plan, API shapes and interactions of the ZufyUI community fork maintained by **whrct22（gitee）** (<https://gitee.com/whrct22/ZufyUI>, MIT), including Flyout/RichToolTip, HitShape/InputLayers, DataGrid/ViewDataSource, form/common/professional controls, DrawSurface/VectorGeometry, SystemTray and PathPicker/FileDropZone. No code was imported wholesale; every adaptation was reviewed and rebuilt around the official imperative mainline and StyleProvider architecture. Thank you, whrct22（gitee）, for the contribution; see `THIRD_PARTY_NOTICES.md`.
- **Merge boundary**: keeps the v2.0.1 baseline, the single `StyleProvider`, imperative C++ APIs and aggregate headers. It does not introduce the community `StyleManager`, declarative JSON UI, ViewModel, binding expressions, designer, responsive layout or Win7/Win8/Win11 rendering fallback.
- **Layer 4 completion**: added the pure C++ `SystemTray` multi-icon controller, `HitShape` (rounded/ellipse/polygon/geometry/alpha mask), `InputLayers`, editable TextEdit syntax colours and structured `KeyChord`; TextBox gained validation and read-only callbacks.
- **Layer 5 data**: added `ViewDataSource`, synchronous/asynchronous paged `DataGrid`, column mapping, sorting/filtering, edit history, CSV import/export and Flyout cell editing; ListView/TableView/TreeView can use `BindSource`.
- **Layer 6 controls**: added InfoBar/Notification, Badge/Tag/TagInput, Breadcrumb/Pagination/SegmentedControl/Rating/Skeleton, Date/Time/DateTime/DateRange/Calendar, ColorPicker/ColorPalette, HotKeyBox/ShortcutRecorder, AutoCompleteBox/SearchBox, NavigationView/EmptyState/Stepper/ToastStack/TeachingTip and FormField/PathPicker/FileDropZone. InfoBar/Notification close capability and hover states were tightened, Breadcrumb became a validator-driven address bar, PathPicker's right button opens the Shell chooser directly and exposes a separate pinned drop Flyout, and NavigationView uses a single-column rounded-button TreeView.
- **Layer 7 professional and drawing**: added LogViewer, CodeEditor, TerminalView, HexView, JsonViewer, MarkdownView/Editor, ImageViewer, DockingManager, RibbonBar, DiagramCanvas and the WebView host adapter; plus imperative multi-layer `DrawSurface` / `VisualState`, SVG path data and `VectorGeometry`. PropertyGrid, VirtualTreeGrid, Timeline, DiffViewer, CommandPalette and CommandBar were removed from the official library; FileExplorer is now a deferred ZExplorer-style independent-extension TODO, and the Demo no longer keeps cards for removed controls.
- **Live acceptance fixes**: DataGrid now starts with readable equal columns instead of squeezing text into the 40 DIP base minimum; DrawSurface hit coordinates are element-local and SVG path geometry follows the layer offset; interactive state transitions are per layer, so moving away clears stale Hover back to Normal/Selected; ColorPicker/ColorPalette swatches clear the default button text; SearchBox constrains its editor under a finite parent width, and pagination/rating use separate rows to avoid horizontal demo overflow.
- **Form and text visual review**: the form page now uses two cards inside its own vertical ScrollViewer, so rating, segmented control, pagination, colour, search and tag rows flow without overlap. DatePicker is a complete three-level selector (6×7 days, 4×3 months and 12-year pages) with corrected Grid row/column coordinates and cell widths; headings, previous/next navigation and day commit are all interactive, DatePicker owns all three layers, year-view left/right page changes mirror PageHost's matrix transition with an old-page snapshot and new page moving in parallel across the full width, and clicking the year-range heading again opens a numeric year input page with the title at top, a full-width vertically centred editor, and compact bottom-right Cancel/Apply buttons using neutral/accent styling. Other hierarchy changes use a two-layer scale cross-transition, every transition clips to its layer bounds, Label/Button backgrounds and text share real opacity, the outgoing layer disables hit testing, and the Flyout clock drives everything. Date selection now adds Year/Month/Day precision plus full minimum/maximum date bounds; unavailable items are blank, boundary navigation is disabled, and input/SetDate clamp automatically. TreeView expansion/collapse uses a reversible subtree-height and clipping reveal animation with a rotating chevron. TimePicker is a compact button whose Flyout provides a large live preview, equal-width hour/minute/second editors and equal-width Now/Cancel/Apply actions, with accent Apply and translucent neutral Now/Cancel; it adds Hour/Minute/Second precision, complete hour/minute/second bounds, and error-state rejection for syntax or range violations. The demo gains a dedicated Date & Time selection page covering all date/time precisions, limits and input interactions, plus an Extended Control Acceptance page grouping Notification, Breadcrumb, Skeleton, DateTime/DateRange, ColorPalette, HotKeyBox, AutoCompleteBox, CommandBar, NavigationView, EmptyState, Stepper, TeachingTip, PathPicker, FileDropZone, SystemTray, HitShape, InputLayers, PropertyGrid, VirtualTreeGrid, TerminalView, FileExplorer, HexView, Timeline, DiffViewer, CommandPalette, MarkdownView, ImageViewer, DockingManager, RibbonBar and the WebView fallback into three directly operable tabs. ColorPicker and TagInput honour finite parent widths so the form no longer overflows horizontally. TextEdit bubbles the wheel to an outer ScrollViewer at its scroll boundary; DiagramCanvas node text gains padding and horizontal/vertical centring controls; MarkdownView parses inline code, escaped backticks, emphasis, links and code fences; CodeEditor distinguishes keywords, strings, numbers and comments while keeping current-line and selection colours visibly separate.
- **Paint fixes**: inactive popups synchronize their timer in `WM_WINDOWPOSCHANGED`; dismissed tooltips immediately mark their target dirty; Flyout surfaces use the theme Backdrop; state animation blends directly from the current paint value to the target.
- **PathPicker and popup stability**: PathPicker validation now distinguishes empty input, invalid characters, missing paths, file/folder type mismatches and inaccessible paths through `ValidationError`, `SetAllowEmpty` and candidate-value validation APIs, and applies the initial error/action state immediately after construction. The PathPicker Flyout disables fade-in and drags directly from pointer messages so a second open cannot stall semi-transparent. A `Window` now keeps itself alive for the full message-handler stack, fixing the use-after-free where opening a modal Shell chooser released the old popup inside the nested message loop and `OnMouseUp` resumed on a destroyed `this`; windows also leave the global registry before destruction callbacks run. DatePicker page transitions now refresh the snapshot grid's `childrenView_` immediately so copied-cell opacity and hit-test state are applied before the first frame; full self-tests drive the production animation clock deterministically for exact mid-frame assertions and no longer flake on WOW64 timer scheduling.
- **Demo and tests**: the existing Theme & Style page gains a four-tab community extension section. Self-tests cover Flyout routing/nesting/Pin/dragging, hit shapes and input layers, synchronous/asynchronous DataGrid, every added control family, professional controls and real Direct2D DrawSurface rendering, plus date month/year preview navigation and commit, popup-clock-driven slide/scale transition completion, TreeView intermediate expansion/collapse states and reversal, repeated open/close, equal-width time actions and priorities, numeric error states and commit rejection, and finite-width form measurements. Release/Debug × x64/x86 configurations must all build and pass self-tests.

### 2026-12-11 — Window privacy and borderless fullscreen (v2.0.1)
- **Capture protection**: added `Window::DisplayAffinity::{Allow, ExcludeFromCapture, MonitorOnly}`. `SetDisplayAffinity()` controls one window; `SetApplicationDisplayAffinity()` updates every existing window and becomes the default for future windows.
- **Privacy state**: added `DisplayAffinityChanged`; the setter reports whether the system accepted the policy and `IsDisplayAffinityApplied()` exposes the applied state. `ExcludeFromCapture` requires Windows 10 2004+ and returns false when unsupported.
- **Borderless fullscreen**: added `SetFullscreen / EnterFullscreen / ExitFullscreen / ToggleFullscreen / IsFullscreen`. Entering saves style, placement and title-bar state, covers the current monitor, and restores everything on exit; DPI/display changes refit the monitor.
- **Input and demo**: fullscreen exposes no resize edges. The Multi-window demo now has app/window privacy selectors and a fullscreen button; F11 toggles and Esc exits.
- **DSL**: `WindowApp` gains `fullscreen(bool)` and `displayAffinity(...)`.
- **Verification**: x64/x86 Release and Debug, ZufyUIDebugger and bilingual API parity all pass; the hidden-HWND integration test toggles capture affinity and fullscreen style and verifies restoration; x64 Release executes 7,631 checks and x86 Release 7,593, with zero failures.

### 2026-12-11 — Three-layer StyleProvider with exact Fluent baseline (v2.0.0)
- **Provider architecture**: added `ZufyUIStyle.h` with resource, template and visual-state layers. Control behavior, animation, hit-testing, layout, scrolling and clipping remain unchanged; paint code only requests replaceable visual values.
- **Cascade and API**: app, window, element and part overrides; class/controlType/part/combined-state matching; added `StyleManager`, `StyleSheetProvider`, linear-gradient fills, corners, fonts, style tokens and semantic popup types.
- **Control coverage**: Button, TextBox, ComboBox, Card, List/Table/Tree, scrolling, selection, progress, containers, Tab/Split/Drawer, NumberBox, TextEdit, SettingsList, MenuBar/StatusBar/Expander, TitleBar, Tooltip, Menu, Chart and HwndView keep their existing Fluent values as the provider baseline.
- **Interaction fixes**: modal windows release capture from the owner that actually holds it and block owner input during modality; this fixes first-click pass-through and initial Hover being routed to the parent.
- **Visual fixes**: Tooltip text and compact Fluent appearance are restored; ComboBox rows no longer repaint an opaque surface; rounded fills/borders are inset; caption buttons keep square geometry and linear transitions.
- **Large-surface material**: added `Theme::surfaceOpacity` (0.40 by default, 1.0 for High Contrast); Card, List/Table/Tree, Tab content, Expander and Drawer reveal the window Acrylic/Mica with global, element and Provider overrides.
- **Performance and stability**: windows without a provider use a Fluent fast path; Tooltip styles bind to a live target and safely fall back when detached, fixing the Provider-path Tooltip crash.
- **Rendering pipeline**: `Card` now disables offscreen caching by default and draws its shadow in the normal composition pass; explicit `SetUseCache(true)` still opts in, avoiding large-bitmap rebuilds during Hover/Pressed animation.
- **Shadow modes**: added `ShadowMode::Filled / Outer / OuterInner`; outer-only is now the default so no gray block appears through translucent surfaces, while `OuterInner` explicitly adds an inward-fading edge shadow.
- **Shadow geometry**: Card now draws its own shadow from the final Provider radius and inset visible surface bounds, preventing Window-side default geometry from becoming misaligned.
- **Layout and input**: `RowBox` can fit finite parent widths; ComboBox keeps its configured collapsed width, caps popup width and ellipsizes long text; wheel-induced geometry changes refresh Hover immediately; wheeling over a bar forces its axis and bubbles at the limit; ScrollViewer correctly excludes content margins and restores frame-wise exponential smoothing for continuous high-frequency wheel input.
- **Demo and documentation**: the theme page demonstrates Fluent, Gallery, vendor-gradient and compact providers; the home page and all 28 demos now share categories, purpose descriptions and card navigation; bilingual API, README, version macros and changelogs are updated to 2.0.0.
- **Verification**: x64/x86 Release and Debug, ZufyUIDebugger, API parity, the all-controls page and interaction regressions pass; x64 Release ran 7,582 checks and x86 Release ran 7,586, with zero failures.

### 2026-11-22 — Table hit-testing, no-scroll selection, Label cache and ComboBox dropdown fixes (v1.31.0)
- **TableView precise hit-testing**: added `TableView::CellHit` / `HitTestCellAt()` using the same header, scrollbar, scroll-offset and row metrics as mouse routing; the header, scrollbars and empty areas return invalid.
- **TableView selection and viewport**: added `SelectRowNoScroll` / `SetCurrentCellNoScroll` so restoring a selection identity does not move the viewport; added `GetScrollOffsetY` / `SetScrollOffsetY`.
- **Label cache**: `SetText` now explicitly calls `InvalidateCache()` when the text changes, so fixed-size dynamic labels cannot reuse an old cached bitmap.
- **ComboBox dropdown geometry**: drawing, hover, click and width clamping share `ExpandedListRect()`; the hit area follows the animated drawn height; `Arrange`, item/visible-count/row-height changes refresh the geometry; wide dropdowns are clamped to the window; disabled, hidden or cleared dropdowns retain no interactive overlay.
- **Menu keyboard navigation**: Home/End now select the first/last usable item; in-row Left/Right skips disabled items and separators.
- **Verification**: x64 / x86 Release + ZufyUIDebugger builds and full self-tests pass.

### 2026-11-20 — Horizontal context-menu rows (v1.30.0)
- **Horizontal menu rows**: added `MenuItem::Type::Row`, `MenuRowLayout/MenuRowWidth/MenuRowOptions`, `Menu::AddRow` / `MakeItem` / `MakeSeparator`, and `SetGlyphIcon` / `SetImageIcon`. Supports 2–6 columns, Inline/IconTop, Equal/ContentFit, in-row vertical dividers, independent hover/pressed/disabled/danger/shortcut/submenu; MenuWindow measurement, hit testing, keyboard navigation and submenu anchors were upgraded. IconTop text is centered; cell text/shortcuts/arrows are clipped and ellipsized; disabled icons/images use the disabled color or opacity; truncated items show a full-text tooltip on hover.
- **Menu-bar placement**: the menu bar keeps the content root's horizontal margins and sits directly below the title bar instead of being pushed down by the content root's top margin.
- **Demo and verification**: added the "Menu Rows" page with 2/3/4/5/6 columns, IconTop, ContentFit, mixed groups, empty rows, disabled/danger, dynamic right-click menu and a 30-row stress menu; added API regression checks.

### 2026-11-20 — Card hover and ComboBox overlay hit-test fixes (v1.29.2)
- **Static Card by default**: `Card` no longer runs a hover animation unless explicitly enabled; the theme now updates only its background/border and no longer injects a hover background. Opt in with `SetHoverAnimationEnabled(true)`, `SetHoverBackgroundColor`, `SetHoverBorderColor` or `SetHoverAnimationSpeed`.
- **ComboBox overlay hit testing**: added `UIElement::HitTestOverlay`; window hit testing checks expanded dropdown lists before the normal layout tree. A list covering a later sibling such as a Card now belongs to the ComboBox, so clicks/hover do not fall through to the card.
- **Capture-loss fix**: a normal `ReleaseCapture` is no longer treated as a pointer cancel; `ReleaseMouseCapture()` suppresses the resulting `WM_CAPTURECHANGED`. The expanded ComboBox keeps its element capture, so the dropdown remains clickable after the first click.
- **Title bar visible by default**: `Window::showTitleText_` is now true by default; `SetIcon` syncs both the native window and the current custom title bar, `SetCustomTitleBar` inherits an icon that existed before it was attached, and `SetAppIcon` reuses `SetIcon` before updating the window-class icon. Custom title/icon visibility no longer needs an extra application call.
- **Menu bar default position**: `menuBarInTitleBar_` now defaults to false; with the title visible by default, the menu bar starts below the title bar and only overlays it when explicitly requested with the title text hidden.
- **Data-view column cache**: `TableView`/`TreeView::SetColumnWidth` now also calls `InvalidateCache()` so a width change cannot redraw a stale header cache.
- **ColumnBox flex height / wrapped labels**: `FillHeight`/weighted children now use their height from the Measure allocation instead of the control's default `height_` (e.g. `ListView` default 200); wrapped fixed-width `Label`s get their height from the final Arrange width via the new `UIElement::MeasureHeightForWidth` (overridden by `Label`), so a status line is not allocated using the previous window's line count and clipped by the list. Shrinking the file-lock/stream dialog also no longer lets the list overlap the status or selection labels.
- **Regression tests**: added headless overlay-hit, default-static-Card, TableView column-resize and title-text-default checks; x64 / x86 Release + ZufyUIDebugger builds and full self-tests pass.

### 2026-11-20 — PageHost animation and pointer-cancel fixes (v1.29.1)
- **PageHost reverse transition**: restored the EaseOut inverse to `1 - cbrt(EasedProgress())`, removing the reverse jump.
- **PageHost hit testing**: during animation, points are inverse-translated with each page's `GetChildRenderTransform` before hit testing; hover/click/right-click no longer hit an element at its unshifted position.
- **PageHost page removal**: `RemovePage` adjusts or cancels `fromIndex_` / `toIndex_` during animation and leaves no stale indices.
- **OnPointerCancel wiring**: `WM_CANCELMODE` / `WM_CAPTURECHANGED` now cancel `pressedElement_` / `mouseCaptureElement_` and clear capture; OLE drag-out is exempt so file drag-out keeps working.
- **Show events**: `Opening` / `Opened` now fire for menus and other `WantDwmChrome()==false` windows, and `PresentationState` reaches `Open`.
- **Regression tests**: added headless PageHost checks for reverse animation, transformed hit testing and page removal; updated the `TODO.md` baseline to `1.29.1`.
- **Verification**: x64 / x86 Release + ZufyUIDebugger builds and full self-tests pass.

### 2026-11-20 — Pointer/focus feedback, window transitions and docs (v1.29.0)
- **Pointer / focus / input feedback**: added `SetPointerCursors` / `GetPointerCursorAt` / `OnPointerCancel`; TextBox gained focus background/border, caret colour/thickness, indicator and password-eye fixes; ComboBox supports keyboard expand and up/down selection; Slider commits the final release coordinate; ListView/TableView/TreeView, ScrollBar, Expander, SettingsList and NumberBox gained cursor/cancel handling.
- **Layout / font fixes**: Expander, SettingsList, ChartBase/PieChart now inherit the effective font; MenuBar reserves fractional glyph width; Button `FillWidth` measurement is fixed; ListView defers `EnsureVisible` before first Arrange; title-bar active title colour is fixed.
- **Window transitions**: added `PresentationState`, `SetTransitionDurations`, `GetPresentationState`, `GetPresentationProgress`, `IsTransitionActive` and `DefaultWindowSetup`; normal windows fade with DComp, default duration remains 0, and menu-owned opacity animation is unaffected.
- **Menus / PageHost**: menu click callbacks use `QueueToUIThread` so a menu cannot be destroyed on the WndProc stack; PageHost supports reversing mid-transition and fixes the EaseOut reverse progress calculation.
- **Docs**: fixed chapter 8 title mojibake, the companion README link and four API doc lines; regenerated the Chinese and English API docs.
- **Verification**: x64 / x86 Release + ZufyUIDebugger builds and full self-tests pass.

### 2026-11-19 — Nonblocking Present, high-refresh pacing, private fonts, UIA lifetime (v1.28.0)
- **Nonblocking Present**: opt-in `Window::SetNonBlockingPresent`. When enabled, `Present1(0, DXGI_PRESENT_DO_NOT_WAIT)`; a busy queue is retried by the existing timer/frame clock without blocking or busy-spinning.
- **High-refresh pacing**: `SetDisplayFramePacing` / `GetDisplayRefreshHz` and `ZufyUIFrameClock.h`. The worker only arms a timer and posts a message; layout/drawing/Present stay on the UI thread. Off by default; menus enable it by default.
- **Menu sync**: `MenuWindowBase` uses nonblocking Present + frame pacing by default; `UseNonBlockingPresent` / `UseFramePacing` are static opt-outs. Hide, close, `WM_DESTROY` and destruction call `Stop()` on the clock.
- **Private fonts**: `FontManager::SetAppFontCollection`; install before any format/layout, the manager holds a reference. Menu paths that call `CreateTextFormat` directly still use system fonts.
- **UIA lifetime**: root and child providers share `DetachElement + UiaDisconnectProvider`; `WM_DESTROY` calls `UiaReturnRawElementProvider(hwnd,0,0,nullptr)`; `UiaDisconnectProvider` runs outside `UiaMutex`; `SetRootLayout` / `SetAccessibilityEnabled(false)` release consistently.
- **Demo**: window-properties page gained nonblocking Present / pacing toggles; popup page covers placement, follow, bounds, close policy and event logs.
- **Verification**: x64 `7408` / x86 `7425` self-tests pass.

### 2026-11-19 — Popup window behavior (v1.27.3)
- **Window placement**: `Window::Placement` (system default / center on owner / center on screen) plus `CenterOnOwner/CenterOnScreen`.
- **Owner follow and move bounds**: `SetFollowOwner` and `MoveBounds` (unrestricted / owner client / monitor work area); owned child windows follow owner movement and are constrained.
- **Close policy**: `CloseReason`, `RequestClose`, `ForceClose`, and `Opening/Opened/CloseRequested/CloseAccepted/CloseCancelled`; supports disabled close, Escape close, close veto, and forced close.
- **Title bar integration**: the custom title bar close button uses `RequestClose(Caption)`; `BehaviorChanged` keeps the maximize button disabled in owner-client mode.
- **Popup first frame**: `RenderNowSync` advances layout and renders a frame on first `Show`, reducing blank first frames.
- **Attribution**: the popup behavior was adapted from **whrct22**'s ZufyUI fork (MIT, commit `33c9d7e`); see [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md).
- **Verification**: x64/x86 Release + ZufyUIDebugger builds and self-tests pass.

### 2026-11-14 — Stability, control interaction and full-pane transition patch (v1.27.2)
- **Window raw-pointer / UIA crashes**: added `Window::ForgetElement` to clear focus, pressed, capture, hover, tooltip, pending-repaint and UIA provider caches in one place; `UIElement::SetParent` detaches window-side references before `ClearChildren()` releases the shared pointer, and `~UIElement` remains the fallback. UIA providers now call `UiaDisconnectProvider` before release, fixing the AV and CFG `FAST_FAIL_GUARD_ICALL_CHECK_FAILURE` crashes after list/member rebuilds.
- **TreeView column width**: added `SetStretchLastColumn(bool)` / `GetStretchLastColumn()` (default on); when total content width is narrower than the viewport, the last column receives the remaining width, fixing Chinese labels truncated to `...` by the 40px minimum column width.
- **R7 selection consistency**: ListView `GetSelectedIndices` now includes `selectedIndex_`; `SelectAll`/toggle/shift/marquee emit multi-selection signals; clear APIs clear current state. TableView gained `SelectAll`, `GetSelected*` includes the current cell, and clear/marquee emit signals. TreeView `SetSelectedNode` replaces instead of accumulating in multi-select mode.
- **ViewCore scaffolding**: added `viewcore::ScrollAxis/ScrollViewport`, `RecyclePool<T>` and `FetchFlow<Result>`; ListView now uses `ScrollAxis` for vertical scroll state and has `SetItemProvider(count, fetch)` and `SetAsyncItemProvider(count, fetcher)` for virtual text; the demo exercises 200k pseudo-random rows asynchronously.
- **SplitView**: expand buttons now follow the splitter direction; when both minimum sizes cannot fit, the button stays visible but is greyed out and non-interactive. Added `SwitchToFirst/Second/Pane` full-pane slide transitions (PageHost-style easing); they play even when both panes cannot fit and commit the collapse state with `ActivePaneChanged` when finished.
- **Async tasks**: added `RunAsync<T>` / `AsyncTask` / `AsyncCancelToken` / `AsyncProgress` / `AsyncOwner`; background execution, cooperative cancellation, coalesced UI progress, ordered completion/failure/cancel callbacks on the UI thread, and callback drop after the weak owner expires; added basic, exception, cancellation, lifetime, 1000 cancellation/completion races and 1000-task randomized stress self-tests.
- **Image / window events**: `Image::FromHBITMAP` reads 32bpp DIB pixels and preserves alpha (optional premultiplied flag); `Window::SizeChanged` / `DpiChanged` added; multi-select and HBITMAP-alpha self-tests added.
- **SplitView collapse/drag**: unified `ClampFirstLen`, fixing minimum-width conflicts, reverse drags and expansion with insufficient space; added insufficient-space default-side/auto-collapse configuration.
- **TrayIcon**: handles both NOTIFYICON_VERSION_4 and v3 `WM_LBUTTONUP`/`WM_RBUTTONUP`/`WM_LBUTTONDBLCLK` fallbacks, fixing unresponsive left/right click and hover; added `SetClickImmediate`.
- **Drawer**: on close completion, recursively invalidate content layout and repaint, fixing stale content after clicking the overlay scrim.
- **Card**: content measure/arrange now includes the child layout margin, fixing ignored top/bottom margins in Card → ColumnBox.
- **TextBox password field**: added a vector eye button on the right in password mode; hidden by default, click toggles plain/masked text; added `TogglePasswordReveal` and `SetPasswordRevealButtonVisible`.
- **MessageBox**: compute content size and call `SetSize` before disabling resize, so `WM_GETMINMAXINFO` no longer clamps the height and clips the bottom button; measurement width now subtracts the root margin.
- **Verification**: x64 Release + ZufyUIDebugger build; full self-test (including 1000 cancellation races / randomized stress) passes.

### 2026-10-31 — Menu/title-bar/resize fixes and independent render thread disabled (v1.27.1)
- **Independent render thread**: disabled and cleaned up the experimental `ZUFYUI_RENDER_THREAD` path; stable single-thread rendering and the VBLANK frame-sync code remain. README/API no longer expose the experiment.
- **Context menu**: non-DWM chrome popups skip DWM frame/corner processing, use no rounding and no DWM border, removing the extra border around menus.
- **Top menu bar**: closing a menu now clears both `openIndex_` and `hoverIndex_`, preventing a stale half-hover/open highlight.
- **Title bar**: `AdvanceFrame` uses the title bar's actual `IsVisible()` state; `SetTitleBarVisible(false)` clears the title-bar height and invalidates layout immediately, fixing menus pushed down after hiding the title bar or returning to the native frame.
- **Resize**: after `WM_SIZE` resizes the swap chain it now submits a frame immediately, and `Present1` does not wait for vblank while dragging, avoiding a layout that is already new while the picture is stale/transparent.
- **Verification**: x64 Release + ZufyUIDebugger build; 280 self-test checks pass.

### 2026-10-29 — Windows 10 backdrop/frame, Snap, render driver and API cleanup (v1.27.0)
- **Windows 10 Acrylic**: enable `ACCENT_ENABLE_HOSTBACKDROP` before creating the HostBackdropBrush, preserving the custom blur/saturation/tint/noise chain; stop writing Win11-only DWM attributes on Win10, avoiding the gray translucent result and lost border/shadow.
- **Custom frame / Snap**: keep `DwmExtendFrameIntoClientArea({1,1,1,1})` for custom frames on both Win10 and Win11; reapply frame state after `WM_SIZE`, `WM_WINDOWPOSCHANGED`, and backdrop reloads, fixing lost borders/shadows after Win11 Snap.
- **Title bar**: Windows 10 caption glyphs fall back to `Segoe MDL2 Assets`; the maximize/restore button refreshes after system Snap, title-bar double-click, Win+Up, etc.; UI animation updates pause during drag/resize so low-end devices stay responsive.
- **Render driver**: added `RenderDriver`, `SetRenderDriver()`, `GetActiveRenderDriver()` and `GetRenderDeviceName()`; `Auto` prefers hardware and falls back to WARP. The demo supports `--warp` / `--gpu` and a restart-based home-page switcher, with the status bar showing the actual driver/adapter. WARP changes only application content rendering; DWM/Compositor may still use the GPU.
- **Breaking API cleanup**: removed public `WindowCorner`, `SetWindowCorner()`, `GetWindowCorner()` and DSL `corner()`. Win10 stays square, Win11 follows DWM; custom corners require calling Win32 DWM APIs directly and accepting the risks.
- **Verification**: Win10/Win11 normal windows, Snap 1/2 and 1/4, maximize/restore; x64 Release build passes, 280 self-test checks pass.

### 2026-10-27 — Layout measurement contract, UIA lifetime fix, control polish (v1.26.0)

- **Layout · explicit size contract**: an explicit `GridLayout` width/height now also constrains cell measurement, so it no longer reports 260 while arranging rows at 274+; `RowBox/ColumnBox` allocate finite main-axis space to Fill children; `Card/Page/ScrollViewer` honour explicit sizes with no content; `Button` measures its content even with autoSize disabled; `Label` explicit width participates in wrapping; `TabView` tab Labels are measured during Measure and arranged in Arrange/Update; `ScrollViewer` no longer re-measures content in Arrange.
- **UIA · CFG crash fix**: the minidump confirms `c0000409` + `Subcode 0xA FAST_FAIL_GUARD_ICALL_CHECK_FAILURE` (not Stack Cookie/TDR). `UiaContexts` now uses shared contexts, all UIA context/provider caches share a recursive lock, providers no longer keep raw contexts, `ReleaseAccessibility`/`ForgetAccessibleElement` are serialized with callbacks, and notification paths keep providers alive. Verified with 100 UIA tree walks + 300 `ElementFromPoint` queries.
- **Expander**: content is measured once even while initially collapsed; expanded content always stays in `childrenView_`, so collapse/re-expand no longer loses it; animation no longer calls `SetHeight`/duplicates invalidation every frame; content clipping keeps at least a 4 px bleed; fixes first-expand right-shifted text and clipped drop-downs.
- **ToggleSwitch**: click toggles on mouse-up; press-drag left/right makes the knob follow the pointer and commits by drag progress; mouse capture; default animation duration 0.18 s.
- **Slider**: added `GetDisplayValue()`; normal dragging is immediate, while clicking the track or snapping eases the display value; UIA RangeValue retained.
- **Demo**: layout-stress page fixes for Grid height/input-row width/label wrapping; added the "all controls" page; HwndView overlay is hidden by default with a toggle.
- **Docs**: API zh/en synced (Grid/Expander/ToggleSwitch/Slider/UIA); README history and feature bullets; AGENTS records the layout/UIA/animation/crash-code lessons.
- **Verification**: x64 Release build passes; ZufyUI self-test **280** checks pass; UIA stress queries pass.

### 2026-10-25 — Drawer side panel, temporary key handlers, signal tests (v1.25.0)

- **New · `Drawer`**: left/right/top/bottom × Overlay / Push / Permanent. Overlay uses a rounded scrim; Push makes room; Permanent stays open with no animation/scrim and ignores `Close`. Rounded panel, border, and a real outer shadow (shadow first, opaque panel background covers its inner layers, border painted last).
- **New · `Window::AddKeyHandler / RemoveKeyHandler`**: temporary window-level key handlers, called after `OnWindowKeyDown` and before the focused element; `Drawer` uses one for Esc while open and removes it on close/detach/destruction.
- **New · Drawer demo**: side/mode selectors, open/close, panel-top X, search/category/active-only/result count/filter list; content includes BarChart, Slider, Toggle, CheckBox and ListView.
- **Improvement · `ScrollViewer` bleed**: content clip bleed follows `GetBleed()` (default 4px) instead of a fixed 1px, so control borders/shadows inside the drawer are not clipped.
- **Tooling · test rename**: `tests/dsl_tests.cpp` → `tests/zufyui_tests.cpp`, `tools/run_dsl_tests.ps1` → `tools/run_tests.ps1`.
- **Tests**: signal reentrancy/slot exceptions/`NewThread` weak keep-alive/`UIThread` cancellation, Drawer layout/animation/scrim/Push/Permanent/vertical sides; ZufyUI self-test **213**.
- **Demo default backdrop**: reapply Acrylic after `Show()` so the first DWM application always takes effect.
- **Verification**: x64 Debug/Release and x86 Release builds pass; 213 self-test assertions pass.

### 2026-10-25 — Signal lifetime, receiver context, ConnectWeak (v1.24.0)

- **Breaking · `ZSignal` is non-movable**: removed its move constructor/assignment; signals are control/window members, so do not put them in movable containers. Old code that moves a `ZSignal` now fails to compile.
- **Breaking · member-function pointer connections**: `elem->Connect(sig, &Class::Method)` is no longer supported; use `Connect(elem, sig, &Class::Method)` (compile-time checked) or `ConnectWeak(elem, sig, &Class::Method)`.
- **Breaking · `Connection` semantics**: `disconnect()` now logically cancels pending `UIThread` / `NewThread` tasks; it does not interrupt a slot already running.
- **Fix · signal liveness race**: `ConnectionState::alive` is now atomic; `disconnect` runs its internal removal callback under the state lock; signal destruction `kill()`s states before releasing them, fixing the `alive` data race and the check-then-call UAF.
- **Fix · queued tasks**: `UIThread` / `NewThread` tasks capture the connection state and check liveness before running; they no longer execute after receiver destruction or a manual disconnect.
- **New · receiver context**: a `ConnectionOwner` base class; `UIElement` / `Window` derive from it. `elem->Connect(...)`, free `Connect(elem, ...)` and `sig.connect(elem, ...)` follow the receiver's lifetime, not the signal owner's.
- **New · `ConnectWeak`**: weakly-referenced receiver; the slot's first parameter is `T*` / `T&` or a member-function pointer; the receiver stays alive while the slot runs, and the slot is skipped after destruction. Useful for `NewThread` or uncertain lifetimes.
- **Improvement**: `Window`'s `ReloadAcrylic` / `ThemeChanged` / `ThemeReapply` global connections now go through `Window::ConnectionGroup`; manual `Connection` members were removed. `ConnectionGroup::size()` counts live connections only and periodically prunes dead weak references.
- **Scope**: `Menu` / `MenuItem` / `Timer` still use `signal.connect` and do not auto-disconnect.
- **Tests**: ZufyUI self-test 140 → **175**; added receiver-destruction disconnect, free `Connect`, `ConnectWeak`, `Connection` copy/move, signal-destroyed-first, reentrancy, slot exceptions, `NewThread` weak keep-alive and `UIThread` cancellation regressions.
- **Verification**: x64 Debug/Release and x86 Debug builds pass; DSL 175 assertions pass. x86 Release was not rerun this round.

### 2026-10-23 — Button rich content/split, SetBackdrop fix, ListView division (v1.23.3)

- **New · Button rich content**: the internal `Label` is a real child now, so `GetLabel()->AddChild(...)` is laid out/composited/drawn; `SetContent(shared_ptr<UIElement>)` / `ClearContent()` replace the content entirely.
- **New · Button drop 2x2**: `SetDropWriteBack(bool)` x `SetDropOpenOnClick(bool)`. A button click **always fires `Clicked`**; when opening, the callback runs first, then the menu appears. The menu is **single-select** (the previous choice is marked); selecting fires `DropSelected(index)`, readable via `GetDropSelectedIndex/GetDropSelectedText`; `SetDropItems` builds a text list, `SetDropMenu` accepts a custom menu, and `ShowDropMenu()` opens it when `DropOpenOnClick=false`. The menu appears below the button without a MessageBox.
- **Fix ? drop-menu position**: `GetDpiScale()` returns 96/144 (not 1.0/1.5); the old multiplier sent the menu to the screen bottom-right. Dividing by 96 places it under the button, and the demo no longer shows a MessageBox on split click.
- **Fix · `SetBackdrop`**: with no explicit tint, `SetBackdrop(Acrylic/Mica)` no longer applies an opaque white overlay (the old default `backdropFollowAlpha_=0xFF` covered the system material); `None` keeps the opaque white default, and explicit tints (including alpha) are preserved. Added `GetBackdropColor()` for diagnostics.
- **Fix · `ListView`**: `SetItemHeight` is clamped to >=1px; `Draw` / hit-testing guard against a non-positive row height, avoiding the `SetItemHeight(0)` divide-by-zero and `int` conversion UB.
- **Docs/cleanup**: documented the `HwndView` cross-process `SetParent` risks (input queue coupling, blocked messages, intermittent instability); removed the redundant `WM_ACTIVATE` check; added `<cstring>` to `ZDataViewer.h`; removed the demo's empty `ScrollChanged` callback.
- **Demo**: the buttons page now shows a rich-content button and a split button.

### 2026-10-22 — Debug builds: add `/bigobj` (v1.23.2)

- **Build**: added `/bigobj` to the **Debug|Win32** and **Debug|x64** configurations of `ZufyUI.vcxproj` / `ZufyUIDebugger.vcxproj` (Release already had it). Full Debug builds previously failed in `ZufyUI.cpp` / `ZufyUIDebugger.cpp` with `C1128: number of sections exceeded object file format limit`.
- **Verification**: Release / Debug × x64 / x86 demo + Debugger + ZufyUI self-test all pass.
- **Docs**: README / AGENTS / API now document the ASCII-only export and the encoding rule; `dist/ascii` is gitignored and never committed.

### 2026-10-22 — PageHost page measurement + docs & tooling (v1.23.1)

- **Fix (layout / hit-testing)**: `PageHost` used to only `Arrange` its pages and **never `Measure` them**, while `Page::Arrange` re-measures only when the arranged size changes. When a page element becomes visible at runtime (typically an `Expander` card shown by `SetVisible(true)` after a combo-box selection), the dirty measure never reached the page → the newly shown element kept a zero `desiredSize`/`arrangedRect` → it was drawn but had no border and failed `HitTest`, until the user resized the window (a size change) once. `PageHost::MeasureOverride` now measures every page; clean pages hit the `Measure` cache, so no duplicate work is added.
- **Docs**: the README first screen now leads with positioning, differentiators, the Release link, a screenshot and a one-line experimental note; the full feature list is collapsed; added issue/PR templates; sources moved to `docs/src/` with a new `docs/README.md`; Chinese and English first screens aligned.
- **Engineering**: `ZufyUIDebugger` moved into this repository and the solution; `tools/build.ps1` / `run_tests.ps1` locate Visual Studio via `vswhere` (no hard-coded paths) and map x86 to the Win32 output correctly; added `tools/export_ascii.py` (ASCII-only, BOM-free export), `tools/build_docs.py` (ZufyUI docs wrapper) and `tools/make_icon.py` (icons: `docs/icon.*` plus the app icons `ZufyUI.ico` / `small.ico`).
- **Docs tooling**: the generic `md2html` no longer probes for ZufyUI; it accepts `--var KEY=VALUE` and `--icon`; ZufyUI version/icon injection lives in `tools/build_docs.py`.
- **Repo hygiene**: `TODO.md` is no longer published (removed from the index and gitignored); `dist/` build outputs are ignored.

### 2026-10-13 — Native window host, external visual attachment, overlay sync/performance, NumberBox error state, data-view fill (v1.23.0)

- **New**: `ZufyUIHwndView.h` (`HwndView`) — embeds a WebView2 HWND controller / camera / third-party control / out-of-process window into the layout. The host is a top-level owned popup; the external HWND is embedded as a `WS_CHILD` (cross-process allowed). Moving the host moves the child natively; clipping = host client + `SetWindowRgn` (element rect ∩ window client ∩ ancestor `GetClipRect`).
- **New**: `Window::CreateExternalVisual / SetExternalVisualBounds / RemoveExternalVisual` (a WinRT `ContainerVisual` attached to the root visual, for WebView2 CompositionController / video); `Window::AddOverlaySync / RemoveOverlaySync / SyncOverlays` (unified overlay sync).
- **Performance**: overlay sync is a single window-level point (`WM_MOVE/WM_SIZE/WM_DPICHANGED` immediate + one shared 16ms fallback), removing per-instance timers; DPI/client cached; redundant `SetWindowPos` skipped and `SWP_NOSIZE/NOMOVE` used as appropriate; the demo's color pattern is cached into a DIB.
- **Fix (NumberBox)**: a valid number clears the empty-text error state; `ResetToDefault` force-clears the error after notifying the app; step/clear buttons fire on press (no second rect check).
- **Fix (data views)**: `ListView`/`TableView`/`TreeView` `MeasureOverride` honours `SetFillWidth/SetFillHeight`.
- **Demo**: new "Native HWND" page (GDI color pattern + multiple layouts + an out-of-process `--outproc` window hosted by `HwndView`).

### 2026-10-13 — Tier 0 fixes: layout overflow/alignment, IME, accessibility, visuals/engineering (v1.22.1)

- **Fix (layout)**: `RowBox`/`ColumnBox` didn't clamp each child's `base` to min/max → a child with `SetMinWidth/Height` pushed its extra space onto a stretching sibling and overflowed the row/column (the slider spilling outside its card). Now `base = clamp(base, min, max)`.
- **Behaviour**: `ColumnBox`/`RowBox`/`GridLayout` **no longer shrink content** — overflow is left to an outer `ScrollViewer`.
- **Fix (alignment)**: `GridLayout`'s `SetHorizontalAlignment/SetVerticalAlignment` used `.empty()` (always false) → never applied; now checks "all zero", so `Center/End` work.
- **Fix (text/IME)**: `TextBox`/`TextEdit` merge **UTF-16 surrogate pairs** (emoji / beyond-BMP) and insert them as one unit; cursor/backspace/delete span the whole pair; **on losing focus** the control clears its own composition state and `Window::ResetImeState()` cancels the program-side IME composition. `SetImeEnabled(false)` also clears composition.
- **Fix (accessibility)**: `GetAutomationIdOrAuto()` now uses a **per-window** counter (no cross-window collisions); `ElementProviderFromPoint` descends child-before-parent to the deepest hit.
- **Fix**: data view item/cell `bleedY` reads each element's `GetBleed()`; `indicatorY_` initialised to `-1` (indicator snaps on frame 1); focus ring uses `ThemeRole::FocusRing` + `Theme::cornerRadius`; title-bar buttons take priority over the resize border in `WM_NCHITTEST` (Snap Layouts can appear).
- **Engineering**: `pch.h` no longer includes the library headers; added `UIElement::MarkUserColor()`; removed dead `ListView::FindEnabledFrom`.
- **Docs**: `docs/API.md`/`API.en.md`, `docs/pitfalls.md`, `AGENTS.md` synced.


### 2026-10-12 — API debt cleanup (P0–P3): `.with` usability, collision-free factories, RAII theme hooks, one-line scrollable page (v1.22.0)

- **Breaking · member functions with default arguments split into non-defaulted overloads** (so `.with()` is usable): `TreeView::SetCheckable(bool)` + `SetCheckableShallow(bool)`; `SetNodeCheckable` + `SetNodeCheckableRecursive`; `SetNodeEnabled` + `SetNodeEnabledRecursive`; `SetNodeCheckState` + `SetNodeCheckStateFull`; `ListView::AddItem(text)` and rich-item **`AddItemWidget(shared_ptr<Label>)`**; `RadioGroup::AddItem` / **`AddItemSelected`** / `AddButton` / **`AddButtonSelected`**; `Menu::AddCheckItem` / **`AddCheckItemCb`** / **`AddCheckItemRadio`**.
- **New · collision-free aliases** for name-clashing factories: `make_slider` / `make_card` / `make_page` / `make_menu` / `make_menu_bar` / `make_status_bar` / `make_radio_group` / `make_scroll_bar` / `make_expander`.
- **New · `Page::SetScrollableContent(content)`** — one line wraps the whole page in a `ScrollViewer` + margin.
- **New · `ThemeManager::RegisterHook`/`RegisterSubtreeApplier` return a RAII `HookHandle`** (auto-disconnect on destruction); the library's fixed hooks use `RegisterHookPermanent`.
- **New · `docs/pitfalls.md`**; `AGENTS.md` gained a "chaining / API conventions" section.
- **Fixes**: `MessageBox` (and modals) **first-click fall-through** (`ReleaseCapture` before `RunModal`); `ScrollViewer` **scroll chaining** (no wheel swallowing at the edges); `SplitView` **expand had no easing + button jumped sides**.
- **Docs**: `docs/API.md`/`API.en.md` synced.


### 2026-10-12 — Feedback batch: SplitView collapse, rendering/layout fixes, demo home page + menu/status bar (v1.21.0)

- **New · SplitView collapse**: drag the splitter to within a threshold of one side's edge and a translucent accent overlay plus a direction arrow fades in **on top of that pane's content** (alpha fade, **the content is not changed yet**); the pane only collapses **on release** (its size eases to 0). Once collapsed, a small button appears at that edge (rounded light grey + arrow pointing in the expand direction + hover easing); clicking it eases that side to its **minimum limit**. Turn the whole feature off with `SetCollapseEnabled(false)`; new `CollapsedChanged(int)` signal plus `CollapseFirst/CollapseSecond/Expand/IsFirstCollapsed/IsSecondCollapsed` and friends.
- **New · one animation convention**: `detail::EaseOutCubic`/`EaseInOutCubic` (duration-driven, stops exactly on time). `ToggleSwitch` now uses ease-in-out (`DefaultAnimationDuration = 0.25s`, and fixes "click/keyboard bypassed `SetOn` so the animation never started = instant snap"); `ProgressBar` values are eased (`DefaultValueAnimDuration = 0.22s`).
- **Fixes · rendering**: `Card` flashed a blue hover border (the theme set a hover border colour on cards, which cards never had); `ProgressBar`'s inner fill radius no longer matched the outer frame after stretching (track/clip/border still used the construction-time height).
- **Fixes · layout**: `Button` captions were ellipsized even with room to spare (width was a constant `DefaultWidth`; it now grows to fit, and `AutoSizeToText(false)` opts out).
- **Fixes · charts**: `PieChart`'s `zoom_` shadowed `ChartBase::zoom_`, so **Ctrl+wheel zoom did nothing** (the pie now handles Ctrl itself); wheel panning "did not move" (the pan path was missing `SyncScrollPositions()`). Semantics are explicit: **Ctrl+wheel = zoom / plain wheel = pan only**.
- **Docs**: added two pitfalls — "`ColumnBox` arranges a child without an explicit width at the available width (horizontal stretch ignores the weight), so wrap a card in a `Row` to make it hug its content" and "a `SettingsList` inside a `Card`'s built-in `GridLayout` degenerates to zero width"; `ThemeRole::Shadow` (appended at the end of the enum) and `Window::SetBackdrop(Backdrop)` following the theme.
- **demo**: new **home page** (settings-card navigation that jumps to each page); the **multi-window page** became 7 collapsible cards; the **menu bar** grew to 6 menus (with sub-menus that really change state: jump to page / backdrop / window size / frame-rate limit); the **status bar** became 5 live panels (page / theme / backdrop / DPI·client area / window state, refreshed by theme switches and window signals); every `MessageBoxW` was replaced by the library `MessageBox` with click feedback on all buttons; duplicated boilerplate removed (14 `section` helpers, 7 `accent` helpers, 14 Scroll wrappers → 3 shared helpers).
- **Self-tests**: `tests/zufyui_tests.cpp` 62 → **85** assertions (including regressions for this batch).

### 2026-10-11 — DSL polish + one-shot build script + null/self-containment fixes (v1.20.0)

- **DSL**: `root()` now accepts **any `Layout` subclass** (`Row`/`Grid` did not even compile before, because `Ref` → `shared_ptr<Layout>` needs two user-defined conversions); `add()` dispatches on the container's real API; `GridLayout` gains `Cell(row,col,child[,rowSpan,colSpan])` coordinates; added `apply()`/`Wrap()`, a batch of layout/size/weight/colour/spacing/alignment shortcuts, plus `RadioGroup()`/`ScrollBar()`/`Glyph()` factories and data-view & menu builders.
- **DSL**: `WindowApp::run()` now calls `Show()` (`Window::Create` does not show the window, so the old code ran a message loop with no window); added `hidden/minSize/position/frameRateLimit/theme/useAppTheme/dropTarget/icon/titleBarVisible/showTitleText/menuBarInTitleBar` and the window signal hook `on<&Window::Closed>`; `WindowApp` is now movable.
- **Fixes**: null guards in `ColumnBox`/`RowBox`/`GridLayout::AddChild` (the DSL's variadic forwarding can pass `nullptr`).
- **Fix**: `ZufyUIWindowTool.h` now includes `ZufyUIWidgets.h` — it used `Label`/`Button` while depending on the caller to include it first.
- **Tooling**: new `tools/build.ps1` (one shot: **auto-fix BOM before building** → kill processes holding files → build demo + `ZufyUIDebugger` → run self-tests), `tools/ensure_bom.ps1` (BOM guard), and `tests/zufyui_tests.cpp` + `tools/run_tests.ps1` (47 assertions, no window needed, runnable from a shell or CI).

### 2026-10-11 — Theme system + fluent DSL + card/drag-drop controls + fixes (v1.18.1 → v1.19.7)

- **v1.19.0**: Charts `ZufyUICharts.h` (`BarChart`/`LineChart`/`PieChart`); `TextEdit` editor; drag & drop `ZufyUIDragDrop.h` + card controls `Expander`/`SettingsList`; `ComboBox` rotating arrow.
- **v1.19.1**: `TextEdit` standard undo/redo (restores selection/cursor); drag fixes (drop caret, keeps source selection); `ScrollViewer` measured at viewport width + 1px bleed; `Label::SetImageFit` (standalone `ImageView` removed).
- **v1.19.2**: `MenuBar` top menu + `StatusBar` bottom bar (overlaid on the custom title bar by default).
- **v1.19.3**: **theme system** (`Theme`/`ThemeRole`/`ThemeManager`; light/dark/high-contrast; follows system light/dark + accent; explicit instance colors win); `UIZSignals::ThemeChanged`/`ThemeReapply`.
- **v1.19.4**: **fluent construction DSL** (`ZufyUIDsl.h`); fixed clipped `CheckBox` label; `ListView/TableView` cache collapsed into a single `ChildrenSig()`; `ChartBase` fill fallback.
- **v1.19.5**: DSL enhancements — `dsl::App()` window builder + SFINAE per-control sugar + chart composition.
- **v1.19.6**: fixed `ListView` button-mode checkbox hit off by 4px and `Label` wrap ignoring inline children width; version is now a single source (generator injects `2.6.0`) + doc cleanup.
- **v1.19.7**: audit fixes (chart scrollbar allowance, NumberBox wheel, anim-set dangling, `Menu::ShowAt` exception, layout spacing, data-view child label release, IME association, etc.); added `TODO.md` merging the former plan files.

### 2026-10-06 — Docs & images update (v1.18.1)

- Re-shot and updated the README "Quick start" images (quickstart / backdrop / custom title bar / overview).
- README step 3 example now also sets the Mica backdrop (`SetBackdrop(Backdrop::Mica, ...)`), so the custom title bar stands out.
- Added `docs/diagrams/`: screenshot program `screenshots.cpp` + image manifest (with text-form diagrams — keep images to a minimum).
- Library version macro bumped to `1.18.1`.

- Version **1.18.0 → 1.18.1**.

### 2026-10-05 — Charts (BarChart/LineChart/PieChart) + multi-line editor TextEdit + fixes & docs rework (v1.18.0)

**New: Charts (new header `ZufyUICharts.h`)**
- `ChartBase`: data/multi-series, "nice" ticks, category axis, grid, legend, palette, internal scrollbars, sticky axes, Ctrl-zoom, drag-pan, entrance animation, horizontal/vertical reference lines; `UpdateSeriesValues` refreshes live without replaying the entrance animation.
- `BarChart`: Grouped / Stacked / PercentStacked / Overlapped, **horizontal orientation**, per-bar colors, selection highlight, outline, corner radius; `SetFitPlotSize` makes the value axis fill the control.
- `LineChart`: straight / smooth / dashed lines, markers, area fill (baseline clamped into the visible range), hover/click.
- `PieChart`: pie/donut, labels + leader lines, legend, hover pop-out, full-circle sweep-in, **wheel zoom** (`SetZoom`).
- See the "Charts" chapter of the API doc.

**New: multi-line editor `TextEdit` (`ZufyUIWidgets.h`)**
- `QPlainTextEdit`-style: line numbers, wrap (`WrapMode`), Tab indent, cross-line selection, clipboard, undo/redo, find, read-only rich text (`TextRun`); auto-hiding internal scrollbars; IME candidate rect; `UseCache()=false`.
- New base virtual `UIElement::AcceptsTab()` (multi-line editors consume Tab for indent instead of changing focus).

**Fixes**
- **Memory churn on rapid page switching**: `PageHost` now releases a hidden page's cache **after a grace period** (~1.2 s, recursively over the whole subtree; reuses it if switched back in time) instead of allocating/deleting bitmaps every switch. New `UIElement::ReleaseDeviceResourcesRecursive()`.
- **View not repainting while the scrollbar expands/shrinks**: `ScrollBar` now also repaints its host when its animation progresses.
- **Line chart freezing during the 2 s idle-shrink wait**: the idle-shrink countdown is no longer reported as an active animation (which had put the whole window into animation mode and stopped data repaints from landing); idle shrink is now lazy (triggered by the next frame).
- **`ScrollViewer` offscreen cache**: switched to `UseCache()=false` (content changes/scrolls; the cache costs a large bitmap for no benefit); `SetUseCache(false)` now immediately frees an existing bitmap.
- `Snap`'s DPI scale is now also set on the UI thread (`Window::Create` / `WM_DPICHANGED`), fixing hit-test vs. render snap mismatch at non-100% DPI.
- `ZSignal::Fire` exception safety (RAII guard); `TextBox` shift+click extends from the anchor; `TextEdit::SetCursorImpl` duplicate statement removed; `Slider` zero-width NaN guard; `ListView` pooled-label re-measure on width change (fixes stale ellipsis).

**Docs**
- **API docs reorganized by usage category** (zh + en): new chapters "Charts", "Accessibility & Debug Channel", "Version Digest", "Pitfall Index", "Appendix"; every API now carries **`易错`** (pitfall) and **`版本`** (version) notes.

- Version **1.17.0 → 1.18.0**.

### 2026-10-04 — UIA accessibility + external debug channel + layout stretch weights + fixes (v1.17.0)

**Accessibility (UI Automation, `ZufyUIWindowTool.h`, on by default)**
- `Window::SetAccessibilityEnabled` (default true): the window exposes a UIA provider (`IRawElementProviderSimple/Fragment/FragmentRoot`) via `WM_GETOBJECT`.
- `UIElement` API: `SetAccessibleName/Description/AutomationId/Role`, `GetAccessibleName/Role`, `GetAccessibleChildren`, `IsAccessibilityIgnored`, `GetAutomationIdOrAuto()` (auto `e{n}` when unset).
- Controls expose patterns by role (Invoke / Toggle / Value / RangeValue / ExpandCollapse); `AccessibilityNotify*` for manual updates; `SetText/SetChecked/SetOn` auto-raise property changes. `AccessibleRole` enum.
- `Window::GetFocusedElement/GetHoveredElement/GetPressedElement/FocusElement/HitTestElementDIP/ForgetAccessibleElement`.

**External debug/automation channel (`ZufyUIWindowTool.h`, off by default)**
- `ZufyUI::SetDebugEnabled(bool)` / `IsDebugEnabled()`: the target window then answers `WM_COPYDATA` (`dwData = 0x5A554631`), replying to `wParam`. The library does **no file I/O** — current-frame info only.
- Commands: `1 Ping / 2 ListWindows / 3 GetFrameStats / 4 GetElementTree / 5 ForceRepaint / 6 SetElementText / 7 InvokeElement / 8 FocusElement / 9 GetElementInfo / 10 GetElementAt / 11 Highlight / 12 ClearHighlight / 13 GetErrors / 14 ClearErrors / 15~18 Top-N (repaint/layout/cache/draw) / 19 ResetCounters / 20 SetVisible / 21 SetMargin / 22 SetHighlightColor`; highlight color customizable (green by default).

**Layout stretch weights**
- `ColumnBox` / `RowBox` now distribute leftover space by child **stretch weight** (`SetVerticalStretchWeight` / `SetHorizontalStretchWeight`, or `SetFillHeight` / `SetFillWidth`); no longer keyed on type defaults.

**Misc**
- Auto ToolTip for clipped text: `Label` (when Ellipsis-truncated) shows the full text on hover; `Button` delegates to its inner Label.
- Custom title bar: `CaptionButton::Kind::Pin` (client toggle, always-on-top) + `TitleBar::AddCustomButton`.
- `TreeView`: `TreeNode::bgColor` row background + `GetScrollOffsetY/SetScrollOffsetY`.
- `Window::DefaultBackdropColor` defaults to pure white (`0xFFFFFFFF`).

- Version **1.16.0 → 1.17.0**.

### 2026-10-03 — Render thread off by default + system dialogs (file/folder/color) + stability fixes (v1.16.0)

**Independent render thread now off by default**
- `ZUFYUI_RENDER_THREAD` defaults to **`0`** (single-threaded `WM_PAINT`, stable). The mechanism is currently **unstable and buggy** (blank popups, delayed hover/tooltip and nested page switches, occasional crashes with large data, ...) and is **not recommended**; set it to `1` only if you really need vblank-level smoothness and can afford the debugging cost. Noted in README / API docs.

**New system dialogs (`ZufyUIWindowTool.h`)**
- **File / folder**: `FileDialog` (modern `IFileOpenDialog` / `IFileSaveDialog`) — supports **type filters** (multiple `FileFilter` groups), **multi-select**, **folder picking**, **save-as**, initial directory / default name / default extension; `Open` / `OpenFiles` / `PickFolders` / `Save` + `*One` convenience + `FilterLabels`.
- **Color**: `ColorDialog::Pick(owner, initial, opts)` (`ChooseColor`) with preset custom colors.
- **Opt-in macro** `ZUFYUI_ENABLE_COMCTL_V6`: when defined, the library injects the Common Controls v6 manifest dependency (`ChooseColor` / `MessageBox` get themed). Because the manifest is **application-wide**, it is **off by default** and left to the application.

**Stability / correctness fixes**
- Render-thread structure: `Present1` moved out of `renderLock_` (a `gpuLock_` guards swap chain / device resources); `PageHost` transition state / `pages_` mutations now locked; popups render synchronously on first show via `RenderNowSync`; new library error signal `UIZSignals::Error` (menu/window/composition-backend creation failures are reported, not silent).
- **Cursor**: added "desired cursor" tracking; `WM_SETCURSOR` re-applies it per hovered element, fixing the flicker where a control's own cursor was repeatedly reset.
- **Hover pass-through**: while a menu is open or input is modal-blocked, main-window elements no longer hover.
- **TreeView first column**: when space is tight, hide icon / checkbox / triangle in order and clamp the text start into the column so the text **ellipsizes** (instead of disappearing).
- **TrayIcon**: callback message no longer collides with `WM_RENDER_TICK`; `MenuWindow` creation failures are no longer silent.

- Version **1.15.0 -> 1.16.0**.

### 2026-10-03 — Data-view virtualization + cross-thread concurrency hardening (v1.15.0)

**Data views (ListView / TableView / TreeView) virtualization**
- Now **viewport-virtualized**: cell labels are created / arranged / drawn only for visible rows (pooled label reuse), so **millions of rows** no longer blow up the visual tree. `ListView` / `TableView` gain:
  - **Hide**: `SetItemHidden` / `IsItemHidden` / `ClearHidden`;
  - **Filter**: `SetFilter(pred)` (predicate takes the source row) / `ClearFilter`;
  - **View-order sort**: `SetViewComparator` + `SortView` / `ClearViewSort`;
  - **Two coordinate systems**: `VisibleCount` / `SourceOfVisible` / `VisibleOfSource` / `TextAtVisible` / `SetSelectedVisible` / `GetSelectedVisible` (visible order); every other existing API keeps using the **source row**.
- `ListView` data API unified to **`*Item*`** (`SetItemCount` / `SetItem` / `AddItem` / `SetItemHidden` / `SetItemToolTip` / `GetItemText`, ...); the duplicate `*Row*` forms were removed.
- `TreeView`: new **`BeginUpdate` / `EndUpdate`** (rebuild the visible list once, removing the O(N^2) cost of adding nodes one by one), **`SetNodeText` / `GetNodeText`** (write a cell by column; empty slots auto-create a Label), **`SetNodeTooltip` / `GetNodeTooltip`**.
- **`GetChildren` made read-only**: every container now rebuilds its child list in the update phase via `RefreshChildren()`; `GetChildren()` just reads — the render thread no longer mutates the element tree while rendering.

**Cross-thread concurrency hardening (independent render thread, arch B)**
- **Window-destruction UAF eliminated**: a **liveness token** (`alive` + `inFlight`) that lives outside the window's memory. The render thread pins before each batch; destruction sets `alive=false` then **waits for `inFlight` to reach 0** (via `condition_variable`, no busy-spin) before tearing anything down.
- `ComboBox` / `TabView` / `TreeView` input/data mutations now hold `renderLock_`; added the lock to `Window::OnMouseUp` (fixes the hover-animation-field race via `UpdateHover -> OnMouseEnter/Leave`).
- `g_imageDeviceEpoch` / `frameRateLimit_` / `windowId_` made **atomic**; `AppCore`'s window registry guarded by a `shared_mutex`; `WM_SIZE` resize packed into a single 64-bit atomic; `~UIElement` unregisters from the pending-repaint set; font cache is now **event-driven** (`GetFontFormat` fast path is lock-free, no per-frame `wstring` copy); `ComboBox::overlayConn_` disconnect moved to the UI thread.
- **Lost-wakeup fix**: `renderRequested_` is cleared after a frame is processed and re-armed once, removing the "debounce window drops a wake -> wait one extra frame for WM_TIMER" case.

**ComboBox fixes**
- Dropdown **geometry unified** (`UpdateListGeometry`, shared by UI and render): hit-testing / arrow direction no longer use a stale previous-frame value.
- **Disabled state survives filtering** (stored by source index internally); added source-index selection API `SetSelectedSourceIndex` / `GetSelectedSourceIndex` / `SourceIndexOf`.

**Other fixes**
- `TreeView`: `Clear()` resets the visible-index map; `GetNodeAtY` no longer mis-hits the header; `VK_UP/DOWN` wrap at the ends; column layout tracked by a version counter (no per-frame column signature); the root arrow and its hit region agree when `rootDecorated_=false`.
- `TabView`: `AddTab/InsertTab/RemoveTab/ClearTabs` now emit `SelectionChanged` when the selection changes.
- `TextBox::Copy/Paste` open the clipboard with the owning window's `HWND`.

- Version **1.14.2 -> 1.15.0**.

### 2026-10-02 — Fix A1 double-drive (doubled CPU/GPU) + A3 frame-rate cap (v1.14.2)

- **Fix (critical)**: A1's vblank tick and the old `WM_TIMER -> HasRenderWork -> InvalidateRect -> WM_PAINT` path were **both** driving frames during animation, each triggering `AdvanceFrame + RequestRender` -> **potentially two frames per vblank -> doubled GPU/CPU** (this was the "smooth but more expensive" root cause). Now, while animating, `WM_TIMER` yields to the tick and no longer calls `InvalidateRect`; non-animation work (tooltip / title polling / one-off repaints) still goes through `WM_PAINT`.
- **A3 frame-rate cap**: `Window::SetFrameRateLimit(fps)` / `GetFrameRateLimit()`, plus static `Window::SetDefaultFrameRateLimit(fps)` / `GetDefaultFrameRateLimit()`. **`0` or unset = follow the display refresh (default, no behavior change)**; `>0` caps the average animation frame rate. Implemented with `detail::NowMs()` (QPC monotonic ms) + `detail::PreciseSleepMs()` (high-resolution waitable timer, falls back to `Sleep`) to pad the interval before composition. The demo now has `win.SetFrameRateLimit(0);` (change to `60` to test the lower load).
- Version **1.14.1 -> 1.14.2**.

### 2026-10-02 — A1 frame pacing: drop the WM_PAINT round-trip for animation continuation (fixes 120/60 jitter) + restore the indeterminate ProgressRing demo (v1.14.1)

- **A1 frame pacing (`ZUFYUI_VBLANK_CLOCK`, default 1)**: animation continuation no longer goes through `ContinueFrame -> InvalidateRect -> WM_PAINT` — WM_PAINT is only synthesized when the queue has no higher-priority message and can be delayed by input, which makes the **frame-start time vary a lot -> `120<->60` jitter**. Instead the render thread directly `PostMessage(WM_RENDER_TICK)`s the UI thread to run `AdvanceFrame()` (the "layout + animation + collect active animations" block extracted from `OnPaint`), debounced by `frameTickPending_`. Set to 0 to fall back to the v1.14.0 behavior.
- Extracted `Window::AdvanceFrame()`, shared by `WM_PAINT` and the new tick; `DwmFlush` pacing is unchanged (present still aligns to vblank).
- **Restored the indeterminate `ProgressRing` (continuous spinner) on the demo "New controls B" page** — mistakenly removed during the v1.14.0 phase-0 cleanup (it was a feature demo, not a temporary diagnostic).
- Version **1.14.0 -> 1.14.1**.

### 2026-10-02 — Independent render thread (arch B) + hover repaint optimization (v1.14.0)

**Independent render thread (arch B)**
- **Rendering is split off the UI thread**: a process-level render thread handles **composition / `Present1` / the `DwmFlush` (vblank) cadence**; the UI thread only does messages, input, layout and animation, and wakes the render thread via a **coalesced** `RequestRender()`.
- **Shared device, per-thread context**: the `ID2D1Device` and the DComp / swap chain are created on the UI thread; the render thread creates its own `ID2D1DeviceContext`; element caches move from `ID2D1BitmapRenderTarget` to **device-scoped `ID2D1Bitmap1`** (two-pass: dirty caches are drawn on a separate DC first, the main frame only blits) — sharing across DCs works.
- **Cross-thread correctness**: DC operations are serialized by `renderLock_` (the tick stays outside the lock so the UI is never blocked); `WM_SIZE` only sets a pending flag and the render thread calls `ResizeBuffers` under the lock; `WM_DPICHANGED` rebuilds under the lock; device-lost goes "render detects -> pause render -> rebuild on the UI thread -> resume"; minimized windows emit no frames.
- Compile-time switch **`ZUFYUI_RENDER_THREAD` (default `1`)**; set to `0` to fall back to the original single-threaded `WM_PAINT` path.

**Hover repaint optimization (lower CPU)**
- Fixes "moving the mouse over the blank area of the button list (`ListView`) keeps burning CPU": the root cause was `ListView::OnMouseMove` calling `RequestRepaint()` **unconditionally on every move** (regardless of whether the hovered item changed, or whether it was blank) -> `pendingRepaint_` was never empty -> full-window recomposition every frame.
- Same fix for the `ComboBox` dropdown, `DataViewer` grid and `TreeView`: repaint **only when the hover state actually changes** (hover highlight behavior is unchanged).

**Robustness**
- `TabView` / `ProgressRing` / `SplitView` `Draw` now guard against non-finite `arrangedRect_`, avoiding Direct2D geometry assertions from not-yet-laid-out / degenerate sizes.
- Version **1.13.0 -> 1.14.0**.

### 2026-10-01 — Menu rework: popup layer now derives from Window (fixes ~+90MB per open) + openable Window internals

**Menu (major architecture rework)**
- Right-click / standalone / submenu popups now **derive from `Window`** (`MenuWindowBase : Window` + `MenuWindow : MenuWindowBase`) and use **DComp + the process-shared D3D/D2D device** — fixing **~+90MB per menu open** (the old code used `WS_EX_LAYERED + UpdateLayeredWindow + DIB + its own D2D factory/DC render target`, i.e. a separate software render device per menu).
- Soft shadow, rounded corners, fade-in, screen-edge avoidance, outside-click/Esc close, and the submenu open/close delay are all preserved.
- Popups return `WM_MOUSEACTIVATE → MA_NOACTIVATE` and `WM_NCACTIVATE → FALSE` (refuse activation), so clicking them no longer makes the owner window receive a spurious `WM_KILLFOCUS` (the root cause of "clicking an item does nothing / just closes").
- `MenuWindowBase` is subclassable → users can build **custom flyouts** (flyout / panel).

**Openable Window internals (new)**
- Overridable creation parameters: `GetCreateStyle` / `GetCreateExStyle` / `GetCreatePos` / `WantDwmChrome` / `WantBackdrop`.
- Message interception: `OnWindowMessage` (single entry; return true to swallow) + `OnWindowMessageHandled` (observe) + `OnWindowClosing`.
- Self-draw: `RenderContent(ID2D1DeviceContext*)`; `SetContentOpacity` (whole-window opacity, for popup fade).
- `Window` is now **subclassable** (virtual dtor + the virtuals above).

**Misc**
- Menu keyboard: `↑/↓/Home/End`, `Enter`, `Esc`, `←/→` submenus, item shortcuts (`Ctrl+C`, ...); `Tab` closes the menu.
- ToolTip: fixed "text drawn outside the box" (clamp the layout to the render target + ellipsis + clip).
- **Crash fix**: a use-after-free when a menu item callback pops a modal (e.g. `MessageBox`) — `Window::WndProc` now has a **self-destruct guard** (the window object may be destroyed during `HandleMessage`, so afterwards it only checks the HWND and never touches `self`); menu item callbacks are **deferred to after the current message is handled** (`detail::PostToUIThread`, kept alive with `shared_ptr`), so they never run inside the message stack.

**Data views / docs (v1.10.0)**
- Data views gain coordinate helpers `ContentToLocalX/Y` + `LocalToContentX/Y` (collapsing the scattered `arrangedRect_.x - Snap(scrollOffsetX_)` into one place).
- Audited and confirmed: data-mutating methods (`SetRowCount` / `SetColumnCount` / row/column insert/remove / `SetItem` / `AddItem`, ...) already auto `InvalidateLayout` + `RequestRepaint`; containers' `AddChild`/`SetParent` auto-mark dirty — **no manual `MarkChildrenDirty` needed**.
- Docs: added "Window lifetime and semantics" (`Show` / `RunModal` / owned / `shared_ptr`).
- Version **1.9.6 -> 1.10.0**.

**Internal robustness / performance (v1.10.1)**
- **Process DPI awareness** moved to static-initialization time (before `main`, before any window) — it used to live in `Window::Create` with its return value ignored, so if the process created any other window first it would silently fail and every coordinate in the process would be wrong.
- `Window::Create` gained `x` / `y` position parameters (default `CW_USEDEFAULT`; when omitted it can still be overridden by `GetCreatePos`).
- `ListView` child cache now uses **field-by-field comparison** — the old float key (`count*1e6 + rowHeight*1e5 + ...`) had overlapping field ranges and lost precision past ~10k items.
- `TreeView::TreeNode::parent` is now `std::weak_ptr` (weak ref breaks the cycle); checking walks the parent chain with `lock()`, dropping the per-level whole-tree `FindNode` (was O(n·d)).
- System noise texture now caches the **module handle + decoded WIC bitmap**: a DPI change no longer re-runs `LoadLibrary` + WIC decode.
- `ImageDeviceCache::Get` moves the GPU upload (`CreateBitmapFromWicBitmap`) out of the lock (double-checked).
- `ComboBox` dropdown now connects to the global `DrawOverlay` **on demand**: collapsed combo boxes no longer run an empty lambda every frame.
- `Label::Draw` / `Label::MeasureOverride` go through the `FontManager` layout cache (key now includes **alignment / line spacing / max lines**; the Ellipsis truncation result is cached by **original text**, so a hit skips the whole truncation computation). Highest-frequency widget path — biggest win in tables.

**Stability fix (v1.10.2)**
- **Text-layout cache accessors now return a strong `ComPtr` instead of a raw pointer.** `GetRawLayout` / `GetDisplayLayout` / `GetStyledLayout` / `GetStyledDisplayLayout` used to hand back a **raw borrow** into the cache, and the bounded FIFO (cap 400, drops 1/4 at a time) could free that entry between "got the pointer" and "used it" -> dangling (surfaced as an access violation in `Label::MeasureOverride` -> `GetMetrics` under large tables + frequent refresh). The caller now holds a strong reference, so an evicted entry cannot invalidate the object.
- `FontManager`'s factory init, `formatCache_`, and `layoutCache_` / `layoutFifo_` are now guarded by a `std::mutex` (defends against any future cross-thread call).

**Stability / robustness fixes (v1.10.3)**
- **`MenuWindow` resource leak**: its brushes / text formats / stroke style are raw-pointer members (they do not live on the `rootElement_` chain), so every menu open leaked a full set of D2D/DWrite resources; added `~MenuWindow()` to `Release()` them all.
- **`UIElement::SetParent`**: detaching to `nullptr` never marked the old parent's `childrenDirty_`, so its child view cache stayed stale; now both the old and new parent are marked.
- **`UIElement::AttachWindowRecursive` (base)**: now recurses `GetChildren()` by default, fixing stale subtree `windowId_` when an ordinary control is moved (previously only containers that overrode it recursed).
- **`WndProc` self-destruct guard**: now also checks `GWLP_USERDATA == self` and clears `GWLP_USERDATA` on `WM_NCDESTROY`, covering HWND-handle reuse.
- **`TableView` / `TreeView` child cache**: the column check changed from a width *sum* to an **order-sensitive hash**, fixing a stale layout after swapping two column widths (cell text stayed at the old positions).

**New controls / ScrollBar extraction (v1.11.0)**
- **Icon system `FontIcon` + `Icon`** (new header `ZufyUIIcons.h`): the **enum value IS the font codepoint**; Win11 `Segoe Fluent Icons` / Win10 `Segoe MDL2 Assets` with runtime fallback; glyph layouts go through the global `FontManager` cache.
- **`TabView`**: a compact top tab strip (centered text + selected light-blue background `#D6E8FB` + underline indicator + hover + rounded border); optional close `x` (darkens on hover); content hosted by an internal **`PageHost`** so switching **reuses the transition animation**; on overflow, **◀/▶ buttons** (shown per scrollable direction) plus a **bottom horizontal scrollbar**; the wheel scrolls tabs only over the strip; closing a tab **slides** the rest into place.
- **`RadioButton` + `RadioGroup`**: circular radios; **group mutual exclusion** (an explicit group, not inferred from the parent), **vertical/horizontal**, **group keyboard navigation** (skips disabled items), selected item gets a **light-blue row background + accent left bar**; `SelectionChanging` (veto) and `SelectionChanged` enable custom exclusion/linkage.
- **`ScrollBar` extracted into a standalone reusable control** (from `ScrollViewer`): self-contained **hover-expand + idle-shrink** (default 2s -> thin line) and a **callback-based** value (drag immediate / track-click smooth); shared by `ScrollViewer` and `TabView`.

**New controls / UX (v1.12.0)**
- **`ProgressRing`**: determinate (arc + eased value changes) / indeterminate (head advances exactly **2 turns per cycle** + sweep "breath" -> **no jump, tail never reverses**).
- **`NumberBox` (numeric input / spinner)**: internal `TextBox` + character filter + **IME disabled**; overlaid **inside** the box on the right: up/down steps and a **clear ×** (shown when the value differs from the default; click restores it); **empty text -> error** (**the control's own behavior**); `ValueChanged` (commit) / `TextChanged` (live validation); out-of-range input clamped to `[min,max]`.
- **`SplitView` (two panes)**: draggable splitter (rounded + hover highlight); dragging **re-marks only the two children** (not the whole control); each pane is clipped to `pane rect ± bleed`; multi-pane via **nesting**.
- **`TextBox`**: new **bottom blue indicator** (replaces the bottom border, blends with corners), **error state** (`SetError`, whole box turns red, **border width unchanged**), **IME toggle** (`SetImeEnabled`); read-only **shows no caret** (still selectable).
- **`ScrollBar`**: extracted into a standalone reusable control; 2s idle shrink, hover restore + hover animation.
- **Fix**: containers (`LayoutHost` / `SplitView` / `NumberBox`) previously **did not recurse the animation tick down to their children** -> child hover/page animations did not run; fixed.

**Frame-pacing fix · buttery animations (v1.12.1)**
- **Symptom**: frame rate measures 60 but **looks like 30-40** ("stuttery").
- **Root cause**: **uneven frame intervals** (not a low frame rate). `WM_TIMER` queues `InvalidateRect` -> `WM_PAINT` gets **jumped by mouse/keyboard messages**, so the frame start drifts and `Present1(1)` quantizes it into whole-vblank misses; the timer (~15.6ms) and vblank (16.67ms) are also inherently misaligned -> periodic micro-hitches.
- **Fix (two small changes)**:
  1. In `WM_TIMER`, use **`RedrawWindow(..., RDW_INVALIDATE | RDW_UPDATENOW)`** to **synchronously** trigger WM_PAINT (bypass the message queue);
  2. In `OnPaint`, **schedule the next frame right after `Present1(1)` returns** (`InvalidateRect`) -> the cadence is driven by **vblank** instead of the timer.
- **Result**: subjectively far smoother, close to native WinUI.

**Right-click menu / CPU fixes (v1.12.2)**
- **Fixed "right-click menu never appears while the main window has a sustained animation"**: the root cause is that **`WM_PAINT` has higher retrieval priority than `WM_TIMER`** — the main window's present loop posts a `WM_PAINT` every frame, starving both the menu window's **fade-in timer** and its own `WM_PAINT`, so the menu stays at opacity 0 forever (looks like "it never opens"). Now the menu is **set opaque immediately and painted synchronously once via `RedrawWindow(RDW_UPDATENOW)`**, no longer depending on a starved timer. (Side effect: menus **no longer fade in**; they appear instantly, for reliable display under continuous animation.)
- **Lower CPU**: removed the "hovering any element that has a tooltip keeps `HasRenderWork()` true" condition from `HasRenderWork()` — it made the timer **repaint the whole window every 16ms**. The tooltip's 500ms delay and fade-in are already advanced by `UpdateTooltip()` inside the timer tick; they don't need repainting to progress.
- **Lower GPU**: no longer stuffs the whole "active animation set" (one spinner drags a dozen+ ancestor containers) into `pendingRepaint_` every frame — measured to cause a full-window recomposite each frame (~10% GPU).
- **Frame pacing**: `WM_TIMER` is back to `InvalidateRect` (removed the previous `RDW_UPDATENOW` synchronous draw) to avoid **double-drawing every frame** on top of the present-driven loop and to stop clogging the message pump; the present-driven next-frame gate changed from `HasRenderWork()` to "an animation is actually running", avoiding a self-sustaining loop that starves `WM_TIMER` (which would stop tooltips from showing).
- **Menus**: `MenuWindow`'s `GetFactory` `AddRef` was not paired with a `Release` (one factory reference leaked per menu); the same submenu is **no longer re-opened when it is already expanded**.
- **Controls**: `TabView::LayoutStrip` now has a **zero-size guard** (avoids bogus arrangement at zero width/height); `ProgressRing` now uses `UseCache()=false` (it changes every frame; the cache would just be rebuilt needlessly); `NumberBox::ResetToDefault()` now **clears the error state** and fires `TextChanged` after restoring the default.
- Version **1.12.1 -> 1.12.2**.

**Framework Timer / Label icons / Label-based tabs (v1.13.0)**
- **Framework `Timer` (signal-based)**: `Window::CreateTimer(ms)` -> `std::shared_ptr<Timer>`; `Timer::Tick` is a `ZSignal<>`. Still `WM_TIMER` underneath, but the **id uses a reserved framework range (`0x7F00+`)** so it never collides with the library's internal id or app-defined ids; the timer **auto-detaches when the window is destroyed** and auto-`Stop`s/unregisters when the `Timer` is destroyed.
- **`Label` built-in glyph icon**: `SetIcon(Icon[,size])` / `SetIconColor` / `GetIcon` (reusing the existing image-icon slot; `size<=0` follows the font size; color defaults to the text color; **icon-only when there is no text**); the "icon + text (+children)" block is aligned **as a unit** (so on a button the icon hugs the centered text).
- **Icon system moved to the core**: `Icon` / `IconGlyph` / `IconFontFamily` moved from `ZufyUIIcons.h` to **`ZufyUIWidgets.h`**, usable by any control; `FontIcon` / `MakeFontIcon` remain in `ZufyUIIcons.h`.
- **`Button` forwards the icon**: `SetIcon` / `GetIcon` / `SetIconColor` (to its internal `Label`).
- **`TabView` tab titles are now `Label`s**: `AddTab(shared_ptr<Label>, ...)` / `SetTabLabel` / `GetTabLabel` (the `wstring` overload stays as a convenience) -> tabs support icons naturally.
- **`ScrollBar::ShrunkWidthRatio`** (default `0.30`): hosts can reserve exactly the shrunk thickness; `TabView`'s "tab strip <-> content" gap is now that thin-line thickness.
- **Frame-loop improvements** (for "timers/popups starved while animating"): before the present-driven self-continuation, **dispatch due `WM_TIMER`s** (fixes inaccurate periodic polling), and add a **yield gate** `HasSiblingWindowNeedingPaint()` (`EnumThreadWindows` + `GetUpdateRect`, a precise test) — if another window of this thread is waiting to paint, the current round **does not schedule its own frame**, so their paint is not postponed indefinitely.
- **Menu open fade-in restored** (`ShowAtPoint`: synchronously paint one frame first, then `SetContentOpacity(0)` + fade in; `WM_TIMER` is no longer starved).
- Version **1.12.2 -> 1.13.0**.

### 2026-09-26 — Tray / taskbar / menu enhancements + app identity self-registration

**Menus**
- Rebuilt the right-click menu as a **layered window with self-drawn soft shadow, rounded corners, and fade-in**; fixed "menu won't open a second time" (root cause: the checkmark's `ID2D1StrokeStyle` was a `static` reused across factories → `EndDraw` returned `D2DERR_WRONG_FACTORY`; now created/released per instance).
- Menu item enhancements: `id` / check / radio / default item (bold + Enter) / danger (red) / shortcut hint / disabled; per-item `bgColor` / `textColor` / `font`; `Menu::font` / `SetDefaultFont`.
- **Dynamic menu factory** `UIElement::SetContextMenuFactory` (built on each right-click) + `SetContextMenuEnabled`.
- Standalone popup `Menu::ShowAt` / `ShowAtCursor` (bound to no window; for tray menus); open menus are mutually exclusive.
- Hover highlight is now a translucent overlay (still visible over a custom background).

**Tray / taskbar / icons**
- `TrayIcon` (`Shell_NotifyIcon` v4): hover / click / right-click / double-click, badge (self-drawn composite), balloon (`ShowBalloon`, `BalloonIcon` = None/Info/Warning/Error/Custom, realtime / silent); auto re-added after `explorer` restarts.
- Taskbar: progress (`SetTaskbarProgress`), overlay badge (`SetTaskbarOverlayIcon`), thumbnail toolbar (`SetThumbButtons`, the `Image` overload auto-builds an `HIMAGELIST`), jump lists (`SetJumpList`, tasks + categories + recent).
- `Window::SetAppIcon` (unifies native big/small + class icons + custom title bar), `ShowActivate` (four modes), `Flash` (`FLASHW_ALL`); `TitleBar` icon badge / progress.
- `Image::ToHICON` / `CopyPixelsBgra`.

**Data views**
- `ListView::ItemRightClicked(row)` + `GetContextRow()`; `TableView::CellRightClicked(row,col)` + `GetContextRow()/GetContextColumn()` for list/table right-click menus.

**App identity self-registration (new)**
- Declare `AppInfo{ displayName, aumid, icon }` + `RegisterApp(...)` (free function / `Application::RegisterApp` forwarding): sets the process AUMID so toast / jump list / taskbar grouping share one identity.
- **Requires the explicit authorization macro `ZUFYUI_ALLOW_APP_REGISTRATION`**; when authorized it writes `HKCU\...\AppUserModelId\<AUMID>` (DisplayName + IconUri) and caches the icon at `%LOCALAPPDATA%\ZufyUI\AppReg\<AUMID>\app.ico`, **cleaning both up on process exit**; without the macro it only sets the AUMID (zero side effects).

**Build**
- Added a precompiled header `pch.h` / `pch.cpp` (demo compile ~1.1s); `Release` drops debug info; `Debug` adds `/bigobj`.

> Note (historical): menu popups early on used the "layered window + software render target" path and each menu created its own D2D factory → ~+90MB per open; **fixed since v1.8.0 (`MenuWindowBase : Window` + DComp + process-shared device)**. Kept only as history.

### 2026-09-20 — Performance work + backdrop API consolidation (v1.9.6)

- **Performance**: page-switch peak memory 300–400MB → **capped at ~30MB**; layout rework (DesiredSize cache + two-level dirty flags; no more "clear all caches on any layout invalidation"; page switches no longer trigger a full relayout); no per-frame full-tree hit-testing while dragging/resizing; **global cross-widget text-layout cache** + binary-search ellipsis for `Label`; no per-element `GetDpi()`.
- **Backdrop API consolidated to "a 3-way layer + an overlay colour"**: `Backdrop` is only `None / Acrylic / Mica`; **`BackdropMode` removed**; `ReloadAcrylic/ReloadMica` removed; new `SetBackgroundParams(layer, BackgroundParams/AcrylicPreset)` plus `AcrylicParams`/`MicaParams`. Acrylic/Mica are rendered by ZufyUI itself, **identical on Win10 and Win11**.
- **Data views**: `ListView` gains `BeginUpdate/EndUpdate` for batched add/remove.
- **Fixes**: sort now emits `SelectionChanged`; `ComboBox` filtering keeps the selection; `TextBox` undo stack; `CaptionButton` press behaviour; scrollbar divide-by-zero guards; image cache device epoch.

### 2026-09-19 — Post-1.8.0 fixes and polish (v1.8.1)

**Backdrop**
- The DComp acrylic background layer is now **rebuilt at runtime** (new `UpdateDCompBackdrop()`): `SetBackdrop` / `SetBackdropMode` work even after the window is created; switching `Acrylic → Mica/other` properly clears the old layer (no more see-through/black); it is also re-attached after device-loss rebuilds.

**Window**
- Added `Window::SetTitle(const std::wstring&)` and `Window::SetIcon(HICON bigIcon, HICON smallIcon)` (native title bar; use `TitleBar::SetTitle` with a custom title bar).
- `SetCustomTitleBar` now applies the current `SetTitleBarVisible` state, removing the "hide then install" inconsistency.

**Signals (connections)**
- `Connection` is now a **Qt `QMetaObject::Connection`-style passive handle**: copyable, and **destroying it no longer disconnects**. `UIElement::Connect(...)` now **returns a `Connection`**; ignoring the result is safe, and to disconnect a single connection use `auto c = elem->Connect(sig, slot); … c.disconnect();`. Auto-disconnect is still handled by the element's `ConnectionGroup` (`ImageManager`'s DeviceReset subscription also goes through a group). Removed the redundant `autoConnections_`.

**Data views / controls**
- `TableView` cell keys changed from `(long long)row*10000+col` to `(uint64)row<<32 | col`, fixing key collisions when a column index ≥ 10000 (`cellSel_` / `cellTextColors_` / `cellTips_`).
- `ListView::MoveItem` now fires `SelectionChanged` (and `EnsureVisible`).
- `ComboBox` item widths are cached (recomputed only when data changes) and `SetToolTip` was moved out of `Measure` (no per-frame measuring / side effects).
- `ScrollViewer` clips content to the viewport (new `UIElement::SetClipRect`), so it no longer draws under the scrollbars; the scrollbars themselves are unaffected.

**Misc**
- `PageHost` gained transition easing `TransitionEasing { Linear, EaseInOut, EaseOut }`, default `EaseInOut` (smooth); switch via `SetTransitionEasing`.
- Process DPI awareness is set once; removed the dead `D2DERR_RECREATE_TARGET` branch.
- **Memory leak fixed**: `AppCore::dqController_` is held/released via `ComPtr`.
- Demo: removed the standalone "custom title bar window" (the main window is already custom).

### 2026-09-19 — Rendering migrated to DirectComposition + backdrop/signal API overhaul (v1.8.0)

**Rendering: migrated to Direct2D 1.1 + DXGI flip SwapChain + DirectComposition**

- `Window` no longer uses `ID2D1HwndRenderTarget`; it now uses an `ID2D1DeviceContext` + `IDXGISwapChain1` (`CreateSwapChainForComposition`) + a DComp visual tree, with `WS_EX_NOREDIRECTIONBITMAP`, so content is submitted via DComp and per-pixel transparency is supported.
- `AppCore` shares a process-wide `ID3D11Device → IDXGIDevice → ID2D1Device` and WinRT `ICompositor` across windows.
- Device loss / DPI change / resize go through a unified discard-and-recreate path (`DiscardDeviceResources` / `ResizeSwapChain`); new `DeviceLost` / `RenderingError` signals.

**Acrylic: switched to the DComp `HostBackdropBrush` + Gaussian blur**

- Acrylic is now drawn by a DComp background layer (`ICompositor3::CreateHostBackdropBrush`, falling back to `ICompositor2::CreateBackdropBrush`, wrapped in a Gaussian blur effect) that samples the host backdrop, together with `DWMWA_USE_HOSTBACKDROPBRUSH` + `AccentState(HOSTBACKDROP)`; it no longer relies on `DWMWA_SYSTEMBACKDROP_TYPE`, which breaks as the window frame changes.
- Includes a hand-written `IGraphicsEffect` / `IGraphicsEffectD2D1Interop` wrapper (no Win2D); new dependency on `d2d1effects_2.h` and `dxguid.lib`.

**Backdrop API overhaul ("what" vs "which API")**

- New `Backdrop { None, Normal, Blur, Acrylic, Mica, MicaAlt }`: **what effect you want**.
- `BackdropMode { Auto, System, Accent }`: **which API implements it**.
- `SetBackdrop(Backdrop, tint = 0)` / `GetBackdrop()`, `SetBackdropMode` / `GetBackdropMode()`.
- Removed the old `WindowBackdrop` / `SystemBackdropMaterial` (confusing names/semantics).

**Callbacks → signals**

- `UIElement` events changed from raw `std::function` members to signals: `MouseEnter / MouseLeave / MouseMove / MouseDown / MouseUp / KeyDown / KeyUp / Char / Focused / Blurred`.
- `MenuItem::Clicked`, `CaptionButton::Clicked` (default behaviour wired by `DefaultTitleBar`; custom title bars can connect/intercept themselves).
- New `Window::Closing` (`ZSignal<bool*>`, set `*cancel=true` to cancel, e.g. "confirm before close"), `Window::BackdropUnsupported` / `Window::DeviceLost` / `Window::RenderingError`.
- Global `UIZSignals::DeviceReset`: fired when render device resources are discarded/recreated, so subscribers can clear device-keyed caches (`ImageManager` clears image bitmap caches, fixing dangling render-target keys and bitmap leaks).
- Removed `SetBackdropUnsupportedHandler` / `SetDeviceLostHandler` / `SetRenderingErrorHandler`.

**Window**

- `Window::Create` **no longer shows the window automatically**; the app decides when to `Show()`.
- Custom title bar: added **per-button** enable/visible control: `TitleBar::GetButton / SetButtonEnabled / IsButtonEnabled / SetButtonVisible / IsButtonVisible`; `DefaultTitleBar` convenience `SetMinimizeEnabled / SetMaximizeEnabled / SetCloseEnabled` and `...Visible`.
- `DWMWA_BORDER_COLOR` now defaults to the system default (no hard-coded grey).

**Fixes and cleanup**

- ComboBox popup hover/click hit-testing now uses the same width as drawing (`ListWidth()`), fixing the unreachable overhang on the right.
- `TableView::SortByColumn` remaps `checkedRows_` after sorting.
- Double-click detection now uses the system `GetDoubleClickTime()` (three places).
- `ScrollViewer::Arrange` uses `SetVisibleNoInvalidate()` to avoid a layout loop; `DrawTextWithEllipsis` truncation changed from O(n²) to binary search.
- `MenuWindow` positioning now uses `MonitorFromPoint` + `GetMonitorInfo`.
- Removed several fallback/temporary bits (debug-only `PageHost` special case, unused `animationIdleFrames_`, etc.).

**Demo (`ZufyUI.cpp`)**

- The main window now uses a **custom title bar**.
- The separate small tool window was removed; the multi-window / owned / modal demos moved into a new **"Multi-window" page** of the main window.
- Version bumped to **1.8.0** (new `ZufyUI_VERSION_STRING` etc. macros, referenced by the demo title).

### 2026-09-16 — Custom title bar (ZufyUIWindowTool) and backdrop modes

**New: custom title bar (new file `ZufyUIWindowTool.h`)**

- `TitleBar` / `CaptionButton` / `DefaultTitleBar`: window-level controls installed as a non-layout overlay via `Window::SetCustomTitleBar`; pass `nullptr` to restore the native title bar.
- The three caption buttons are drawn with the system icon font (`Segoe Fluent Icons` / `Segoe MDL2 Assets`, glyphs `E921/E922/E923/E8BB`), with **hover/press gradients** and red close hover `#C42B1C`; buttons report `HTMINBUTTON/HTMAXBUTTON/HTCLOSE` from `WM_NCHITTEST`, enabling the system **Snap Layouts**; clicks are handled in `WM_NCLBUTTONUP`; the title bar area is the **drag region** (drag / Aero Snap / double-click maximize handled by the system).
- The title bar and buttons are **not Tab-focusable**; default `DrawAfterLayout`, `UseCache`.
- Helpers: `SetTitleBarVisible`, `SetButtonsEnabled`, `SetButtonWidth/Height`, `SetRightMargin`, `CaptionButton::SetAnimationSpeed`, etc.

**New: layout participation / drag mechanism (`UIElement`)**

- `LayoutParticipation { Normal, DrawBeforeLayout, DrawAfterLayout }`: non-participating elements are drawn by the window before/after the normal layout tree; layouts and the `ComposeImpl` child recursion skip them.
- Drag regions: `SetDraggable / SetDragRegion / CollectDragRegions`; the window collects them each frame and feeds `WM_NCHITTEST` (returns `HTCAPTION`).

**New: three backdrop modes**

- `BackdropMode { Auto, Acrylic, SystemBackdrop }` + `SystemBackdropMaterial { Auto, Mica, MicaAlt, Acrylic }` + `SetBackdropUnsupportedHandler`.
- `SystemBackdrop` uses Win11 `DWMWA_SYSTEMBACKDROP_TYPE`; if unsupported the handler is called and it falls back to `AccentState`.

**Window / frame fixes**

- Snapped windows keep the DWM border and shadow: `WM_NCCALCSIZE` insets only the edges snapped to the work area (using the actual `DWMWA_VISIBLE_FRAME_BORDER_THICKNESS`), and maximizing does not inset; `SWP_FRAMECHANGED` is sent when the maximize/snap state changes.
- From maximized, dragging down from the top edge restores the window; the close button aligns with the native position.

**Demo**: `ZufyUI.cpp` gained a "custom title bar window".

**Known limitations (important)**

- ZufyUI currently renders through `ID2D1HwndRenderTarget` (an opaque redirection surface) and **cannot display DWM system materials**: `BackdropMode::Auto` uses AccentState on both Win10 and Win11, and `SystemBackdrop` is **not visible** until the render target is migrated to **DirectComposition** (it looks gray/black).
- AccentState acrylic is an undocumented API and makes DWM **skip window transition animations** (minimize/maximize) on both Win10 and Win11. Getting "acrylic + native animations + Mica" together requires migrating rendering to DirectComposition (SwapChain / CompositionSurface), which is planned.

### 2026-09-15 — Image system, window mechanisms, and root-cause fixes

**Images (new `ZufyUIImages.h`)**

- New `Image`: WIC decoding + Direct2D (GPU) drawing/transforms. Loading: `FromFile / FromMemory / FromBase64 / FromResource(HMODULE,name,type) / FromResource(id,type) / FromHBITMAP / FromHICON`; transforms: `Scaled / ScaledToWidth / ScaledToHeight / Rotated / Mirrored / Cropped` (lightweight descriptors applied by the GPU at draw time); drawing: `Draw` (opacity / interpolation), `Bake`; encoding: `Save / Encode` (`CreateStreamOnHGlobal` memory stream, **no temp files**).
- `ImageManager`: shared `IWICImagingFactory` and device-cache registry; `ImageDeviceCache`: one `ID2D1Bitmap` per render target, rebuilt on device loss. The same image is uploaded to the GPU once per window.
- **Root-cause fix**: `IWICStream::InitializeFromMemory` does not copy the buffer and decoding/conversion are lazy; pixels are now copied into an independent WIC bitmap immediately at decode time via `WICBitmapCacheOnLoad`, so `FromMemory/FromBase64/RT_BITMAP` no longer read freed memory while drawing (previously the image **never appeared**).
- **Root-cause fix**: the transform matrix composition in `DrawWithTransform` was reversed, pushing rotated/mirrored images out of the target rect (they appeared **missing**); fixed by using the `Rotation/Scale` overloads that take a `center`.
- `Label` now supports an **icon and nested children**: `SetImage/GetImage`, `SetIconSize/GetIconSize`, `SetIconSpacing/GetIconSpacing`, `AddChild/ClearChildren/GetChildCount` (icon + text + children laid out inline).

**Windows**

- `RunModal` now uses the official mechanism: `EnableWindow(owner, FALSE)` + activating the modal window + an `IsDialogMessage` nested loop; the **global low-level mouse hook was removed** (it used to swallow clicks for other processes, breaking the whole desktop's input while modal).
- Owned child windows now establish the owner relationship **at creation** (via the `CreateWindowEx` parent parameter), so they have no separate taskbar button; when the owner is minimized their owned children are hidden **unconditionally** and restored on restore/activate (no longer relying on the shell's minimize grouping, which fails when the owner is in the background).
- New convenience APIs: `Flash(times=5, captionOnly=true)` / `StopFlash()` (`FlashWindowEx`), `GetOwnedWindows()`, `GetStyle()/GetExStyle()`, `SetWindowStyleFlag/SetWindowExStyleFlag` (e.g. `WS_EX_TOOLWINDOW`), `Show()/ShowNoActivate()/Hide()/Raise()`.
- New `OwnedMinimizePolicy { None, Hide, DisableMinimize }` + `SetOwnedMinimizePolicy` for how an owned child handles being minimized on its own.
- **Fix**: on destroy a window clears every reference other windows hold to it (`owner_` / hidden lists), so address reuse can never affect unrelated windows.
- **Fix**: `SIZE_RESTORED` also fires while dragging to resize, which used to unconditionally restore hidden owned children (resizing made them pop back); now they are restored only on a real "minimize -> restore".

**Controls / rendering**

- **Root-cause fix**: when an element cache bitmap is composited onto the main render target, the destination pixel size must exactly match the bitmap's pixel size; otherwise any interpolation resamples the whole cache and text looks blurry. Now the destination size is derived from the bitmap's actual pixel size.
- `ComboBox`: the collapsed box sizes to the **average item text width** (overflow is ellipsized with an automatic `ToolTip` of the full text); the drop-down list sizes to the **widest item** so every option is fully visible; fixed the scrollbar being drawn in the middle when the list is wider than the box.

**Docs**

- API docs gained an **Images** chapter (zh/en), plus new `Window`, `Label`, and `ComboBox` APIs and notes.

### 2026-09-13 — Major update: interaction states, shadows / tooltips, controls and data views

**Core**

- `UIElement` gained: enabled/disabled (`SetEnabled/IsEnabled/IsEffectivelyEnabled` — disabled state inherits from the parent chain, blocks mouse/keyboard input, and controls grey themselves), generic tooltips (`SetToolTip/GetToolTip`), shadows (`SetShadow/SetShadowColor/SetShadowBlur/SetShadowOffset/SetShadowCornerRadius/GetShadowExtent`), and a context-menu hook `OnContextMenu`.
- `Window`: element shadows are composited into the offscreen cache; a shared tooltip overlay (anchored at a fixed offset above the mouse position when shown, fades in after a 0.5s hover, white background with black text and a soft shadow, dismissed as soon as the mouse moves); Tab focus traversal (the focus ring is shown only for Tab navigation, not for mouse clicks).
- Shadows rewritten as **layered Gaussian CDF** (`DrawSoftShadow`): per-layer alpha is derived from the Gaussian distribution so the composite approximates `targetA·(1-Φ(d/σ))`; the alpha of `SetShadowColor` now means the *visible edge* opacity (the interior is roughly 2×).
- Frame-time clamping: `deltaTime` in `OnPaint` is capped at `0.033s`, fixing animations that jumped straight to their end after an idle period or a restore from minimize.
- `PageHost`: fixed a bug where, during a page transition, the same page was updated twice per frame, doubling the speed of animations nested inside it.
- Timer precision: `timeBeginPeriod(1)` on window creation and `timeEndPeriod(1)` on destruction reduce animation jitter.
- Debug output is now controlled by the `ZufyUI_DEBUG` macro (off by default; define it to enable); Release hot paths no longer build debug strings.
- Performance / memory: `GetChildren()` now returns `const&` (reused buffer, no per-frame allocation); `ZSignal::Fire` uses a thread-local snapshot; `Compose` culls subtrees entirely outside the clip; the active-animation set reuses a buffer; `DrawSoftShadow` uses fixed-size arrays to avoid per-frame heap allocation.

**Basic controls**

- `Button`: disabled state, Enter/Space activation, checkable mode (`SetCheckable/SetChecked/IsChecked/Toggled`), text alignment / padding, auto-repeat.
- `CheckBox`: hover halo animation, text label and color, hover box color, keyboard, disabled.
- `ToggleSwitch`: disabled, text label, keyboard, `SetSize`, indeterminate state, custom colors.
- `Label`: padding, line spacing, max lines (with ellipsis), `GetDesiredSize`, disabled color.
- `ProgressBar`: `ValueChanged`, range, percentage text with text color, disabled.
- `Slider`: `SliderReleased`, stepping / snapping (`SetStep/SetSnapToStep`), arrow keys / Home / End, disabled.
- `ScrollViewer`: scrollbar visibility policy (`Auto/Always/Hidden`), `ScrollChanged`, `GetScrollOffset`, per-instance colors, `ContentMargin`.
- `TextBox`: read-only (`SetReadOnly`), input filter (`SetInputFilter`), `ReturnPressed`, public selection / undo / copy-paste / select-all, placeholder color, password reveal (`SetRevealPassword`); fixed Shift and mouse-drag selection not accumulating (independent anchor).
- `ComboBox`: data add/remove/query, placeholder, per-item disabled, max visible items, open/close signals (`DropDownOpened/DropDownClosed`), **editable + input filtering** (`SetEditable/SetFilterEnabled/SetEditText`, with a blinking caret and click positioning).

**Data views**

- `ListView`: new `None` selection mode; type-ahead; sort comparator + indicator; per-item disabled / text color / tooltip (**bound to the item itself, so they survive sorting**); keyboard navigation skips disabled items.
- `TableView`: per-column sorting + indicator (row-level metadata is remapped when sorting or inserting/removing rows/columns); cell text color / tooltip; per-row disabled; column hiding; column alignment; per-row height; keyboard navigation skips disabled rows.
- `TreeView`: filter / search, `GetNodePath`, default expand depth; per-node `tooltip` wired to the shared tooltip in the base class.

**Docs**

- Added this changelog; the API docs were rewritten from a "list of signatures" into a more detailed "implementation notes + pitfalls" style; added a warning about signal/object lifetime reference cycles.

### 2026-09-13 (cont.) — Multi-window support (`Application`)

- New `ZufyUI::Application`: `app.CreateWindow(...)` to create windows and `app.Run()` for a single shared message loop, Qt style; windows are truly independent.
- Repaint/layout are routed per owning window (`UIElement::GetWindow()`); the DPI scale is now **thread-local** (set per window before drawing); `Window` gained instance signals `Activated` / `Deactivated` / `Closed`, and `UIZSignals::WindowDeactivated` / `GlobalMouseDown` now carry a `Window*`.
- Closing one window no longer quits the app; it quits when the **last** window closes. The `ID2D1Factory` and `timeBeginPeriod` are shared by the app core.
- All window-related global signals now carry a `Window*` (`DrawOverlay` / `GlobalMouseDown` / `WindowDeactivated`, plus capture and repaint fallbacks); subscribers filter with `GetWindow()`. This fixes the cross-talk where window A's popup was drawn onto window B or clicking B wrongly collapsed A. Added `Window::SetPosition/SetSize/IsValid`.
- Fixed ComboBoxes holding the thread-wide system mouse capture after expanding (which made other windows unusable): Win32 capture is now held only while the mouse button is down and released on mouse-up (element-level logical capture is unaffected); also handled `WM_CAPTURECHANGED`.
- Added modal and owned windows: `Window::SetOwner` / `GetOwner`, `Window::RunModal(owner)`, `Application::CreateWindow(..., owner)`; while modal, clicking the disabled owner **flashes** the modal window.
- Robustness: elements store the owning window as an **id** (instead of a raw pointer); after the window is destroyed `GetWindow()` returns nullptr, removing crashes from dangling window pointers.
- Fixed `PageHost` calling `ReleaseDeviceResources()` on non-current pages **every frame** after a transition finished (now released once, on the completing frame); non-current pages are made invisible, so expanded controls (ComboBox) auto-collapse.
- Fixed `UIElement::Connect` returning a moved-from empty `Connection` (now returns nothing); fixed `TreeView::RemoveChildren` not clearing `checkAnim_` (dangling node keys).
- Added `AGENTS.md` codifying the principle: for any bug, find and fix the root cause first — never mask it with a new mechanism.
- Backward compatible: `Window win; win.Create(...); win.Run();` still works. `#undef CreateWindow` avoids the Win32 macro clash.

---

# ZufyUI API Reference

> This document covers the entire public API of the ZufyUI framework, **organized by usage category** (not by code/header order).
> Companion reading: [Project README & build](https://github.com/zhc9968/ZufyUI/blob/master/README.en.md).

> **How to read**: this is not just a signature list — each class first explains overall behavior, then each method's side effects, defaults and pitfalls. **You can use it correctly without reading the source.**

> **Two markers used throughout**:
> - **`Pitfall`**: real traps / counter-intuitive behavior — read these first.
> - **`Version`**: the release in which the API or its semantics changed notably (`added`/`changed`/`deprecated`). Current release is **v2.6.0**.

---

# Colours and markers

- **Plain text** explains what the control/API is, its defaults and ordinary semantics. Read it first to build the mental model.
- **Green block · Recommended**: start here when you do not know how to write the first call; it gives the shortest correct setup, ownership model and configuration order.
- **Orange block · Warning**: check here when something does not apply, stalls, happens in the wrong order or breaks at a boundary; these are threading, lifetime, layout, clipping and animation contracts.
- **Red block · Error / Pitfall**: read before changing low-level paint or a provider; these cause crashes, UAF, races, out-of-bounds paint or broken interaction, not mere style preferences.
- **`Version`** only records significant API or semantic changes (added/changed/deprecated), not risk level.

---

# Namespaces and headers

- Everything is in `namespace ZufyUI`.
- Public compatibility headers live under `src/include/`: add that directory to the include path. See the standalone Engineering document for every folder responsibility, every `tools/` script and common commands.
- Since v2.2.0, real implementations live in `src/include/ZufyUI/{core,style,platform,drawing,controls,data,charts,services,professional,dsl}/`. Legacy aggregate headers only forward in dependency order; every existing `#include` remains compatible and the default is still header-only. `WindowAccessibility.inl` is included by `src/include/ZufyUI/core/Window.h` and is not a separate entry point.
- Compatibility header roles:
  - `ZufyUI.h`: core — types / signals / fonts / element base / layout / menus / window.
  - `ZufyUIAcrylic.h`: hand-written DComp composition effects + official acrylic/mica recipes (included by the core bootstrap layer).
  - `ZufyUIWidgets.h`: aggregate control-family entry (Label/Button/TextBox/TextEdit/ComboBox/…/ScrollViewer/TabView/icons).
  - `ZDataViewer.h`: data views (ListView/TableView/TreeView/DataGrid).
  - `ZufyUICharts.h`: **charts (BarChart/LineChart/PieChart)**.
  - `ZufyUIImages.h`: `Image` / `ImageManager` (image loading and device cache).
  - `ZufyUIIcons.h`: the `FontIcon` glyph control (the `Icon` enum itself lives in `ZufyUIWidgets.h`).
  - `ZufyUIWindowTool.h`: window extras (title bar / MessageBox / tray / system dialogs / theme bridge). Since v2.2.0 the UIA and debug-channel implementation belongs to core `WindowAccessibility.inl`, so Core no longer depends upward on this high-level header.
  - `ZufyUIHwndView.h`: native HWND host `HwndView` (WebView2 / camera / third-party / out-of-process windows).
  - `ZufyUIDragDrop.h`: drag & drop (included at the end of `ZufyUI.h`).
  - `ZufyUIInput.h`: `HitShape` geometry/alpha-mask hit testing and `InputLayers` routing.
  - `ZufyUIProfessional.h`: `LogViewer`, `CodeEditor`, `TerminalView`, `HexView`, `JsonViewer`, Markdown/Editor, `ImageViewer`, docking, Ribbon, `DiagramCanvas` and the WebView host adapter on top of `DataGrid`.
  - `ZufyUIDraw.h`: imperative multi-layer `DrawSurface`; `ZufyUIVector.h`: compact normalized vector path `VectorGeometry`.
  - `ZufyUIDsl.h`: optional **fluent construction DSL** (purely additive; changes no existing control).
- All are **header-only**; `#pragma comment(lib, ...)` auto-links `d2d1 / dwrite / dwmapi / imm32 / winmm`.
- CMake targets are `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All`; `Drawing` holds only low-level images/vectors while `Draw.h` belongs to `Controls` because of its dependencies. Optional C++20 named modules export `ZufyUI.Core / Widgets / Data / Professional` and are enabled through `tools/build_modules.ps1`, without changing the default header-only build.
- **Source encoding**: `.h` / `.cpp` files containing non-ASCII (e.g. Chinese) must be saved as **UTF-8 with BOM** (otherwise MSVC decodes them with the local code page and reports `C2143/C2259/C2888/C4819`); `.md` / `.tex` are saved as **UTF-8 without BOM**. For a BOM-free / ASCII-only copy, use `tools/export_ascii.py` (output `temp/ascii`, not committed).

---

# Units

- All coordinates and sizes are **DIP** (device-independent pixels), not physical pixels.
- The framework snaps to the physical pixel grid via `Snap()` before drawing; you do **not** do DPI math yourself.
- Mouse event coordinates are DIP too. Screen coordinates only appear in system APIs (`Create`, `ShowAt`, `FileDialog`).

###block_red_start
**Pitfall**

###block_red_end

---

# v2.6.0 companion layers and extension APIs (optional, zero core dependency)

Declarative UI, settings storage, the designer and AI/MCP are optional companion layers. They do not enter `Window / UIElement / Measure / Arrange / Draw` and add no third-party runtime dependency to the core. See `docs/DECLARATIVE.md`, `docs/DESIGNER.md`, `docs/SETTINGS.md` and `src/ai/mcp/README.md` for full usage.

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

- The typed layer consists of `Reactive.h / Node.h / Validation.h / Mount.h / Json.h / Export.h`. `zd::mount` lowers to official controls through public setters, child APIs and signals only; destroying `Session` releases reactive connections while leaving the native controls in the window.
- `zd::Runtime` implements the `zufyui.ui.v1` JSON runtime in the independent header-only companion layer: keyed reuse, bindings, commands/events, Responsive layout, module expansion, resources and watched hot reload. `ComponentRegistry::Default()` contains builtins and third-party registrations; `RegisterComponent<T>()` returns a builder. Keep its `Commit()` result, an RAII `RegistrationToken`, alive for the registration lifetime. Scoped overrides apply only to third-party definitions. Create a named variable such as `zd::Var<float> volume("volume", 0.5f)` and keep the returned session alive for the binding.
- Custom `PropertyAdapter` entries of kind `boolean / number / integer / string` can be used by JSON `bind` (model to control). `Event` / `Bind` route public signals into `EventContext`, `Hydrate` handles composite JSON and `Lifecycle` mount/unmount hooks run only on attach/detach.
- Hot reload applies only changed `window` fields; `Load` and a cross-entry `LoadFile` stop the old `Watch`. Changed asset bytes are reapplied to reused `Label` / `ImageViewer` controls. Pure builtin trees get a detached shadow preflight; commit-phase exceptions rebuild the last good document and restore bindings.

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

- `ZufyUIResources.h` supplies synchronous lookup for JSON and UI images. Use `SetResourceRoot`, `AddSearchPath`, `MountDirectory(L"@theme", dir)` or `SetRelativeToRequester(true)` to control resolution. `PutText/PutBytes` own their data. `MountMemory` needs a shared owner. Keep `ResourceData` alive while using its bytes.
- `SetPolicy` accepts a global, exact or `folder/**` rule. Options are `FileFirst` (default), `EmbeddedFirst`, `FileOnly`, `EmbeddedOnly` and `MountOrder`. `SetFileResolver` runs first, `OnResourceMissing` only on a miss. Return `Pass/File/Bytes/Fail`. Signal external changes with `NotifyResourceChanged`. Use the manager on its owning thread and avoid reentry.
- Use `LoadFile/Watch` for multi-file documents including in-memory ones. With `SetWaitForResources(true)`, a successful Watch may still be waiting for the first valid document. Check `Root()` and `LastError()`. `ResourceDigests()` lists committed sources. `decl::LazyPages` loads a complete document per route synchronously on `Navigate`, retaining the current page on failure. Packaging and file extraction belong to the planned ZufyApp project.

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
// MemorySettingsBackend / FileSettingsBackend implement SettingsBackend; the file backend uses same-directory atomic replace and .bak fallback.
```

- `SettingsStore` is a core-independent deterministic JSON settings layer: typed values, schema migration, atomic primary/backup rotation, corrupt-file quarantine and fallback, plus an optional plain-data layout snapshot. It never manipulates windows, themes or file dialogs directly.
- The official designer project is `src/ZufyUIDesigner/ZufyUIDesigner.vcxproj`; its preview mounts into the host window's `LayoutHost` through `Runtime(window, LayoutHost&)` and creates no nested Window or second DirectComposition surface.
- `src/ai/mcp/` is an optional Python standard-library, read-only-first MCP experiment providing workspace/snapshot access, a debugger inspection bridge and transactional design-document editing. It is not a C++ core dependency and is not compiled through `ZufyUI.h`.

---

# Object model & lifetime

- Controls are owned by `std::shared_ptr<T>`, created with `std::make_shared<T>()`.
- Mount to a parent via the container's `AddChild()`; the parent holds the child's `shared_ptr` — **the child survives as long as the parent**.
- Detached with no other `shared_ptr`, the element is destroyed; destruction auto-releases its offscreen cache and registered connections (internal `ConnectionGroup`).
- An element may have at most one parent at a time. Containers ignore null pointers, elements already attached to another parent/window, and mounts that would create a parent/descendant cycle; remove the old parent explicitly before moving a subtree.
- Single-content replacement validates the new subtree before swapping it in; a rejected replacement leaves the old content intact. Remove, clear, and container destruction all clear direct children's parent links, so detached subtrees can be mounted again.

###block_green_start
**Recommended ownership model**

Controls are owned by `std::shared_ptr`; the parent container holds children via `AddChild`. Use raw pointers or `weak_ptr` for cross-layer references; do not hold a parent's `shared_ptr` back, and do not let two containers own the same control.
###block_green_end

###block_red_start
**Pitfall**

- `UIElement::SetParent` stores a **raw** (non-owning) pointer; ownership always lives in the container/`Application` `shared_ptr`. An element records its window only as a **window id**, to avoid UAF if the window is destroyed first.
###block_red_end

---

# Signals & events

- Bind with `Connect(signal, slot)`, returns a `Connection`, auto-disconnected when the host element is destroyed.
- The slot may be any callable (lambda / function pointer / `std::function`).

###block_red_start
**Pitfall**

- do not connect a lambda that captures the host's own `shared_ptr` by value to the host's own signal — reference cycle, the whole subtree leaks. See the "Events & Signals" chapter.
###block_red_end

---

# Defaults

- Every control has `inline static` `Default*` fields (e.g. `Button::DefaultSize`).
- `static SetDefault*()` affects **only instances created afterwards**; instance setters affect only that instance.

###block_red_start
**Pitfall**

- static defaults are **process-global**; for different looks across windows, set before creating, or use per-instance setters.
###block_red_end

---

# Three cross-cutting concepts (all controls)

- **Enabled/disabled**: `UIElement::SetEnabled(false)` makes the element and subtree non-interactive (mouse/keyboard blocked); controls decide graying via `IsEffectivelyEnabled()`. **Disabled does not change layout** (still occupies space). `SetEnabled(false)` ≠ `SetVisible(false)`.
- **Focus**: an element can take keyboard focus only when it is mounted, its whole ancestor chain is visible, `IsEffectivelyEnabled()` is true, and `IsFocusable()` is true. Tab traversal moves focus; the focus ring shows only when focus comes from Tab, not mouse. Hiding or disabling a subtree immediately releases focus inside it, and focus requests for unavailable elements are rejected.
- **Offscreen cache**: see the "Element base" chapter. On by default; turn it off with `SetUseCache(false)` for frequently-animating / many-instance controls to save VRAM.

---

# Minimal program

```cpp
#include "ZufyUI.h"
#include "ZufyUIWidgets.h"
using namespace ZufyUI;

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {   // Windows subsystem (/SUBSYSTEM:WINDOWS)
    Application app = Application::Instance();
    auto win = app.CreateWindow(900, 600, L"Hello ZufyUI");
    auto root = win->GetRootColumnBox();          // default root: ColumnBox, margin(20), spacing 10
    auto btn  = std::make_shared<Button>(L"Click me");
    btn->Connect(btn->Clicked, [] { /* ... */ });
    root->AddChild(btn);
    win->Show();                                  // Create does NOT auto-Show (since v1.8.0)
    return app.Run();
}
```

###block_red_start
**Pitfall**

- GUI apps use `wWinMain` + `/SUBSYSTEM:WINDOWS`. If you insist on `int main()`, set `/SUBSYSTEM:CONSOLE`, or add `#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")` — otherwise the linker won't find an entry point.
###block_red_end

---

# Event loop & threading

- `Application::Run()` runs the single message loop; **all windows/controls must be created and touched on the same UI thread**.
- To touch UI from a worker: use a signal's `ConnectionThread::UIThread`, or `detail::PostToUIThread`.

---

# Structure (outer → inner)

`Application` (process) → `Window` (top-level, optionally owned/modal) → root `Layout` (default `ColumnBox`) → containers (`Card`/`PageHost`/`TabView`/`ScrollViewer`/data views/…) → controls.
Overlays (menus/dropdowns/tooltips/system dialogs) use separate windows or a global overlay — not the root tree.

---

# Suggested reading path

1. This chapter + "Conventions" (DIP / shared_ptr / signals / defaults).
2. UI: "Layout" + "Element base" + "Basic controls".
3. Data UI: "Data views".
4. Charts: "Charts".
5. Window extras (title bar/tray/dialogs/accessibility/debug): the matching chapter.

---

# Color

```cpp
struct Color {
    float r, g, b, a;                 // components in [0,1], NOT 0..255
    Color(float r=0, float g=0, float b=0, float a=1.0f);
    static Color FromArgb(uint8_t a, uint8_t r, uint8_t g, uint8_t b);
    D2D1_COLOR_F ToD2D() const;
    static Color Lerp(const Color& c1, const Color& c2, float t);
};
```

###block_orange_start

###block_red_start
**Pitfall**

- components are floats in **[0,1]**; `Color(255,0,0)` is wrong (over-bright). For integer input use `Color::FromArgb(255,255,0,0)`.
###block_red_end

---

# Rect

```cpp
struct Rect {
    float x, y, width, height;
    Rect(float x=0, float y=0, float w=0, float h=0);
    bool Contains(float px, float py) const;   // half-open: x<=px<x+w
    D2D1_RECT_F ToD2D() const;
};
```
- `Contains` is **half-open [left,right)**; hit-testing relies on it.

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

# When to use signals

- Built-in `ZSignal` for control notifications (click, selection, value change).
- Custom controls: declare your own `ZSignal<...>` members and `Fire` them.

---

# ConnectionThread

```cpp
enum class ConnectionThread { CurrentThread, NewThread, UIThread };
```
- `CurrentThread` (default): slot runs synchronously on the firing thread.
- `NewThread`: **spawns a detached thread per Fire** — do not touch UI inside; a running slot cannot be cancelled midway; **not suitable for high-frequency signals** — use `UIThread` or your own pool instead. C++ exceptions from the slot are caught at the boundary and recorded in the error log instead of terminating the process.
- `UIThread`: posts the slot to the UI thread (the correct way to update UI from workers); queued tasks check liveness and skip after `disconnect` / receiver destruction. Both same-thread synchronous dispatch and `WM_UI_TASK` delivery have an exception boundary: slot failures are logged under `UIThread` and never cross `WndProc`.

###block_red_start
**Pitfall**

- `Fire` should run on the UI thread by default; firing from a worker with `CurrentThread` slots runs UI slots on that worker — that is a caller contract violation. For cross-thread firing, use `UIThread` slots or guarantee subscriber lifetime yourself.
- `NewThread` + a raw `this` capture + a receiver that may die early = UAF; use `ConnectWeak` to keep it alive, or `UIThread`.
###block_red_end

- **`Version`**: cross-thread/locking semantics hardened in `v1.15.0`; queued tasks gained liveness checks in `v1.24.0`.

---

# Connection (Qt-style passive handle)

```cpp
class Connection {
    void disconnect();
    bool isConnected() const;
    explicit operator bool() const;   // destructor does NOT auto-disconnect
};
```
- Disconnected by the receiver's `ConnectionGroup` on destruction; **`Connection`'s own destructor does not**.
- `disconnect()` logically invalidates pending `UIThread` / `NewThread` tasks, but **does not interrupt a slot already running**.

###block_red_start
**Pitfall**

- `Connection` is **not an RAII guard**; a temporary handle's destructor does not disconnect. Call `disconnect()` explicitly or rely on the receiver's group.
- it is safe to ignore the return of `connect`; calling `disconnect` after the signal is destroyed is safe (`alive` is atomic).
###block_red_end

- **`Version`**: passive-handle semantics since `v1.8.1`; the alive flag became atomic and pending tasks are cancelled since `v1.24.0`.

---

# ConnectionGroup

```cpp
class ConnectionGroup : public std::enable_shared_from_this<ConnectionGroup> {
    void disconnectAll(); size_t size() const;
};
```
- Used internally by `UIElement` / `Window` to disconnect all connections they own.
- `size()` counts only live connections; manually disconnected connections are not counted.

###block_red_start
**Pitfall**

- `disconnectAll()` only removes connections; it does not invoke user slots.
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
    void Fire(TArgs... targs) const;
    void operator()(TArgs... targs) const;
};
```
- Fire with `Fire` (**there is no `emit` macro**).
- `ZSignal` is **not copyable or movable**; it is a member of controls/windows — never put it in a movable container.
- Signal arguments are passed to slots as **lvalues**; do not declare `T&&` slot parameters, and prefer `const T&` for large objects.

###block_red_start
**Pitfall**

- `Fire` iterates a **snapshot**, so a slot may safely `disconnect`; re-firing the same signal inside a slot goes through the "reentrant" path (local copy) — avoid deep recursion there.
- `Fire` concurrent with `ZSignal` destruction is UB; fire and destroy a signal on the same thread.
- A `CurrentThread` slot still runs synchronously on the caller's thread; its exception propagates out of `Fire` and later slots do not run. Do not rely on it to terminate the process outside the UI event loop.
- `NewThread` / `UIThread` are cross-thread boundaries: C++ exceptions are caught and sent to `RecordError()` (visible through debug command 13) without terminating the process. This does not catch structured exceptions such as access violations.
###block_red_end

- **`Version`**: `v1.18.0` adds a RAII guard so a throwing slot still restores reentrancy depth and releases the snapshot; non-movable since `v1.24.0`.

---

# Receiver context and ConnectWeak

- `elem->Connect(sig, slot)`, `Connect(elem, sig, slot)` and `sig.connect(elem, slot)` register the connection on `elem`'s `ConnectionGroup` and disconnect when `elem` is destroyed; `Window` supports the same.
- `ConnectWeak(self, sig, slot)` holds a weak reference; the slot's first parameter is `T*` or `T&`, keeps `self` alive during execution, and does nothing if the object is gone.
- Member-function pointers go through the free `Connect` / `ConnectWeak` only (compile-time type check); `elem->Connect(sig, &Class::Method)` is no longer supported.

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
**Pitfall**

- do not capture `self`'s `shared_ptr` by value inside a `ConnectWeak` slot — that creates a signal → slot → self → signal strong cycle.
###block_red_end

---

# Async tasks / RunAsync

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

- **v1.27.2 async:** `RunAsync<T>` runs on a worker, `AsyncCancelToken` cancels cooperatively, `AsyncProgress::Report` coalesces to the UI thread; completion/failure/cancel callbacks are delivered on the UI thread and dropped once `AsyncOwner` expires.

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

- ViewCore only abstracts scrolling, element recycling and request lifecycle; it does not define a universal data source. ListView already uses `ScrollAxis` for vertical scroll state.

---

# Global signals UIZSignals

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
- `RepaintRequest`/`LayoutInvalidated`/capture signals only fall back for **unmounted** elements; mounted ones route directly via `Window`.
- `DeviceReset`: release all caches keyed to the render target/device (e.g. `ImageDeviceCache`).
- `DrawOverlay` range-aware callbacks use `(Window*, ID2D1RenderTarget*, OverlayDrawScope&)`. The window first calls with `rt == nullptr` for a DamagePlan-only prepass, then calls with the real render target to draw; every call declares the current coverage. Built-in dropdown overlays use the same interface.

###block_red_start
**Pitfall**

- `DrawOverlay` carries a `Window*`; subscribers **must** filter by `GetWindow()` and call `DeclareNoDamage()` for unrelated windows. An omitted declaration, a range that does not cover the real drawing, or the legacy two-argument callback conservatively falls back to a full frame.
###block_red_end

- **`Version`**: `UIZSignals::Error` = `v1.16.0`; range-aware `OverlaySignal / OverlayDrawScope` and legacy two-argument full-frame fallback = `v2.5.0`.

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

# FontManager (singleton, text-layout cache)

```cpp
static FontManager& Instance();
IDWriteFactory* GetFactory();
IDWriteTextFormat* GetFormat(const FontSpec&);
bool SetAppFontCollection(IDWriteFontCollection*);   // install once, before formats
ComPtr<IDWriteTextLayout> GetRawLayout(text, fmt, maxW, maxH, noWrap);
ComPtr<IDWriteTextLayout> GetDisplayLayout(origText, fmt, maxW, maxH, noWrap);   // ellipsized
ComPtr<IDWriteTextLayout> GetStyledLayout(text, fmt, w, h, noWrap, hAlign, vAlign, lineSpacing, maxLines);
ComPtr<IDWriteTextLayout> GetStyledDisplayLayout(...);
void CacheDisplayLayout(...);  void CacheStyledDisplayLayout(...);
void SetGlobalFont(const FontSpec&);
ZSignal<> GlobalFontChanged;
```
- `SetAppFontCollection` must be called before any format/layout is created; it returns `false` when a cache or collection already exists. The manager holds a reference; menu paths that call `CreateTextFormat` directly still use system fonts.
- The layout cache is **bounded** (400 entries, FIFO evicts ¼) and returns strong refs (`ComPtr`), safe during use.

###block_red_start
**Pitfall**

- returned layouts are **shared read-only**; do not call `SetTextAlignment/SetLineSpacing/SetTrimming` on them (the cache key would no longer match).
- `GetFormat`'s `IDWriteTextFormat*` is **never evicted** — do not mutate it.
- the shared format returned by `GetFormat` sets `ParagraphAlignment` to `CENTER`. **Do not draw multi-line custom text with it directly**, or the text is vertically centred in a tall box and appears missing; use `GetStyledLayout(..., vAlign)` or your own format with `NEAR`.
###block_red_end

- **`Version`**: `GetStyledLayout`/global layout cache hardened in `v1.10.1`.

---

# Icon (font glyphs)

```cpp
enum class Icon : unsigned short { None=0x0000, Add=0xE710, Remove=0xE738, ..., Pin=0xE718, View=0xE890, ... };
inline const std::wstring& IconFontFamily();   // Segoe Fluent Icons → fallback Segoe MDL2 Assets
inline std::wstring IconGlyph(Icon);
```

###block_red_start
**Pitfall**

- the enum value **is the font codepoint**. Font fallback is probed **once, statically**; runtime font changes are not re-probed; a few Win11-only glyphs render as a box.
###block_red_end

- **`Version`**: `Icon` sunk into `ZufyUIWidgets.h` in `v1.13.0`; all `Label`-derived controls gained `SetIcon`.

---

# Layout properties

```cpp
virtual Size MeasureOverride(const Size& avail) = 0;
Size Measure(const Size& avail);   Size GetDesiredSize() const;
virtual void ArrangeOverride(const Rect&);   void Arrange(const Rect&);
Rect GetArrangedRect() const;
void InvalidateLayout();        // bubbles to root
void InvalidateLayoutSelf();    // self only (pool/virtual rebind), no bubble
void SetWidth/SetHeight(float);   float GetWidth/GetHeight() const;
void SetFillWidth/SetFillHeight(bool);   bool GetFillWidth/GetFillHeight() const;
void SetMargin(const Thickness&);
void SetMinWidth/SetMinHeight/SetMaxWidth/SetMaxHeight(float);
void SetMinSize/SetMaxSize(float,float);
void SetStretchWeights(float h, float v);
void SetHorizontalStretchWeight(float);   void SetVerticalStretchWeight(float);
virtual float GetDefaultHorizontalStretchWeight() const;   // and Vertical
```
- **Stretch weights**: containers (`ColumnBox`/`RowBox`/`GridLayout`) distribute **leftover** space by child weight. `FillWidth/Height` = "weight 1 on that axis". `GetDefault*` is the type default; `Set*` overrides it.

###block_red_start
**Pitfall**

- `SetWidth/SetHeight` is a **fixed size**; `SetFillWidth/Height` **fills the parent axis**; they compose with stretch weights.
- `MinWidth / MinHeight / MaxWidth / MaxHeight` clamp the final `DesiredSize` at the end of `Measure()`. Content-sized edges therefore reach the parent already constrained instead of relying on an `Arrange` correction.
- `GetDesiredSize()` is the result of the last `Measure`; may be stale right after changing content.
###block_red_end

- **`Version`**: `SetStretchWeights`/`GetDefault*` existed since the first release; **actual leftover distribution by explicit weights = `v1.17.0`**.

---

# Drawing / children / clipping / cache

```cpp
virtual void Draw(ID2D1RenderTarget* rt) = 0;
virtual void RefreshChildren();                              // update phase (UI thread)
virtual const std::vector<UIElement*>& GetChildren() const;  // render phase: pure read
virtual bool UseCache() const;   void SetUseCache(bool);     // default true
virtual std::optional<D2D1_RECT_F> GetClipRect() const;
void SetClipRect(const std::optional<Rect>&);
void SetBleed(float);
virtual void ReleaseDeviceResources();       // self only
void ReleaseDeviceResourcesRecursive();      // whole subtree
virtual D2D1::Matrix3x2F GetChildRenderTransform(UIElement* child) const;
```
- **Cache**: `UseCache()==true` renders into a per-element offscreen `ID2D1Bitmap1`; rebuilt only when `RequestRepaint()`-marked or size changes. Shadows add `bleed`.

###block_red_start
**Pitfall**

- controls whose content **changes every frame** (animation, live text, spinners) or with **many instances** (thousands) should `SetUseCache(false)`, or VRAM/rebuild cost explodes.
- `GetChildren()` must be pure-read at render time; `RefreshChildren()` must have run first (the window does this in `AdvanceFrame`).
- `ReleaseDeviceResources()` releases **self only**; use the recursive variant for subtrees.
- `SetVisible(false)` and `SetEnabled(false)` do more than stop drawing/hit testing: they also release keyboard focus held inside that subtree, so hidden pages and disabled controls cannot keep receiving input.
###block_red_end

- **`Version`**: `ReleaseDeviceResourcesRecursive()` = `v1.18.0`; `SetUseCache(false)` now immediately frees an existing bitmap.

---

# Visibility / enabled / tooltip / cursor

```cpp
void SetVisible(bool);  void SetVisibleNoInvalidate(bool);  bool IsVisible() const;
void SetEnabled(bool);  bool IsEnabled() const;  bool IsEffectivelyEnabled() const;
void SetToolTip(const std::wstring&);   virtual std::wstring GetToolTip() const;
void SetCursor(HCURSOR);   HCURSOR GetDesiredCursor() const;
void SetPointerCursors(HCURSOR normal, HCURSOR pressed, HCURSOR disabled);
HCURSOR GetPointerCursor(bool pressed) const;  virtual HCURSOR GetPointerCursorAt(float x, float y, bool pressed) const;
virtual void OnPointerCancel();   // capture stolen/system cancel
```
- Disabled elements are excluded from hit-test/hover. Tooltips **walk up** to parents.

###block_red_start
**Pitfall**

- `SetCursor` does not call `::SetCursor` directly; it defers to `WM_SETCURSOR` to avoid flicker.
###block_red_end

---

# Context menu / drag regions / layout participation

```cpp
void SetContextMenu(std::shared_ptr<Menu>);
void SetContextMenuFactory(std::function<std::shared_ptr<Menu>()>);
std::shared_ptr<Menu> BuildContextMenu() const;
enum class LayoutParticipation { Normal, DrawBeforeLayout, DrawAfterLayout };
void SetLayoutParticipation(LayoutParticipation);
void SetDraggable(bool);  void SetDragRegion(const Rect&);  void ClearDragRegion();
virtual int NonClientHitTest(float x, float y) const;
```

###block_red_start
**Pitfall**

- `DrawBeforeLayout`/`DrawAfterLayout` are drawn by separate channels — do **not** also place them in the root tree (double draw). The custom title bar is `DrawBeforeLayout` and manages its own position.
###block_red_end

---

# Event virtuals & element signals

```cpp
virtual UIElement* HitTest(float x, float y);
virtual void OnMouseEnter/Leave/Move/Down/Up(...);  virtual bool OnContextMenu(float,float);
virtual bool HoverPaintRequiresProvider() const;
virtual void OnKeyDown/Up(WPARAM,LPARAM);  virtual void OnChar(wchar_t);
virtual void OnFocus()/OnBlur();
virtual void UpdateAnimation(float dt);  virtual bool HasActiveAnimation() const;
void TickAnimation(float dt);  bool IsAnimationTickEligible() const;
virtual bool OnMouseWheel(float dx, float dy);
virtual bool OnMouseWheelAt(float x, float y, float dx, float dy);   // defaults to old virtual
virtual bool IsTextInput() const;  virtual bool AcceptsTab() const;  virtual bool IsFocusable() const;
virtual Rect GetImeCandidateRect() const;  virtual void SetCompositionText(...);
// element signals
ZSignal<> MouseEnter, MouseLeave, Focused, Blurred;
ZSignal<float,float> MouseMove, MouseDown, MouseUp;
ZSignal<WPARAM,LPARAM> KeyDown, KeyUp;   ZSignal<wchar_t> Char;
```
- The window prefers `OnMouseWheelAt`, passing the current DIP position; its default implementation forwards to the legacy `OnMouseWheel`. Scroll containers use it to force the bar's axis and return false at the limit so the wheel bubbles.
- `Label`, `Layout`, `LayoutHost`, `PageHost` and `ScrollViewer` have no default root-level hover appearance and override `HoverPaintRequiresProvider()`. The base implementation calls `RequestRepaint()` only when an explicit window/application `StyleProvider` may customize root hover. A custom passive subclass whose `Draw()` depends on `DebugHovered()` should override `OnMouseEnter/Leave` and register its real range; controls with intrinsic hover visuals or animations keep their own callbacks.
- Containers forwarding animation to children must call `TickAnimation(dt)`. The window excludes subtrees clipped by an ancestor or scrolled outside the viewport from both ticking and the active set for that frame. Without a window frame context it is equivalent to `UpdateAnimation(dt)`.

###block_red_start
**Pitfall**

- animated controls must make `HasActiveAnimation()` correct, or the frame loop stops and the animation freezes.
- when aggregating children in `HasActiveAnimation()`, check `IsAnimationTickEligible()`; do not let an offscreen child's active state keep a parent container alive.
- a multi-line editor must return true from `AcceptsTab()` to consume Tab for indent; otherwise Tab moves focus.
###block_red_end

- **`Version`**: `AcceptsTab()` = `v1.18.0`; `TickAnimation` / `IsAnimationTickEligible` = `v2.3.2`; `HoverPaintRequiresProvider()` and conditional root-hover repaint for passive transparent surfaces = `v2.5.1`.

---

# Accessibility (UIA) — v1.17.0

###block_green_start
**Recommended**

- Give every interactive element an accessible name and stable automation id; actions recheck visibility/enabled/lifetime.
###block_green_end

###block_orange_start
**Warning**

- UIA callbacks may enter from COM/RPC threads; protect provider/context/element caches and detach before window release.
###block_orange_end

```cpp
void SetAccessibleName(const std::wstring&);  std::wstring GetAccessibleName() const;
void SetAccessibleDescription(const std::wstring&);
void SetAutomationId(const std::wstring&);     std::wstring GetAutomationIdOrAuto() const;   // auto e{n}
void SetAccessibleRole(AccessibleRole);  virtual AccessibleRole GetAccessibleRole() const;
virtual std::wstring DefaultAccessibleName() const;  virtual bool IsAccessibilityIgnored() const;
std::vector<UIElement*> GetAccessibleChildren() const;
// Pattern virtuals (dispatched by role)
virtual void AccessibilityInvoke();
virtual std::wstring GetAccessibleValue() const;  virtual void SetAccessibleValue(const std::wstring&);
virtual bool IsAccessibleReadOnly() const;
virtual int  GetAccessibleToggleState() const;   virtual void AccessibilityToggle();
virtual int  GetAccessibleExpandState() const;   virtual void AccessibilityExpand/Collapse();
virtual double GetAccessibleRangeValue() const;  virtual void SetAccessibleRangeValue(double);
virtual double GetAccessibleRangeMin/Max/Step() const;
void AccessibilityNotifyFocus/PropertyChanged/StructureChanged();
```

###block_red_start
**Pitfall**

- the role decides which UIA Patterns are exposed (Button/MenuItem→Invoke; Edit/Document→Value; Slider/ProgressBar→RangeValue; toggle state ≥0→Toggle; expand state ≥0→ExpandCollapse). Hidden nodes are not exposed by default.
- UIA actions first verify that the element is still in a window, its whole ancestor chain is visible, and it is effectively enabled. An unavailable element returns `UIA_E_ELEMENTNOTAVAILABLE`, a disabled one returns `UIA_E_ELEMENTNOTENABLED`, and hidden targets, read-only writes, or elements without the corresponding Toggle/Expand/Collapse state return `UIA_E_INVALIDOPERATION`; a request for the already-current expand state succeeds idempotently. RangeValue must be finite and inside the control's range or the call returns `E_INVALIDARG`.
###block_red_end

- **`Version`**: UIA provider since `v1.17.0`. `v1.26.0` synchronizes the provider cache/context lifetime with COM callback threads, preventing UIA from invoking a released provider.

---

# Fonts (element-level)

```cpp
static void SetGlobalFont(const FontSpec&);  void SetFont(const FontSpec&);
void SetFontFamily/SetFontSize/SetFontWeight(...);  void ClearFont();
virtual std::optional<FontSpec> GetTypeDefaultFont() const;  FontSpec GetEffectiveFontSpec() const;
```
- Resolution chain: **instance override → type default → global**.

###block_red_start
**Pitfall**

- writing `fontOverride_` (contains `std::wstring`) must be serialized with rendering; `StoreFontOverride`/`InvalidateFontCache` take `renderLock_` for mounted elements.
###block_red_end

---

# Shadow

###block_green_start
**Recommended**

- The default paints only an outer shadow; opt into outer+inner or full filled shadow explicitly.
###block_green_end

###block_orange_start
**Warning**

- Align shadows to the element's real arranged bounds; never silently lower shadow quality or layers for uncached Cards.
###block_orange_end

```cpp
void SetShadow(bool);  bool HasShadow() const;
enum class ShadowMode { Filled, Outer, OuterInner };
void SetShadowMode(ShadowMode);   ShadowMode GetShadowMode() const;
void SetShadowColor(Color); SetShadowBlur(float); SetShadowOffset(float,float); SetShadowCornerRadius(float);
float GetShadowExtent() const;
```
- Uncached elements draw shadows directly in the normal composition pass; explicitly cached elements bake the shadow into their bitmap. `Card` is uncached by default.
- `Filled` keeps the legacy cumulative fill; `Outer` cuts out the object silhouette and keeps only the outer halo; `OuterInner` adds an inward-fading edge shadow. All elements default to `Outer`; other modes are opt-in.
- `Card` draws its own shadow from the resolved Provider corner radius and inset visible background bounds; the Window no longer draws Card shadows, preventing misalignment.

---

# Debug counters (per element)

`DebugMeasureCount/ArrangeCount/RepaintCount/DrawCount/CacheValid/CacheBytes/MeasureMs/ArrangeMs/DrawMs/AnimationProgress/ResetCounters`, etc. — **`Version`**: `v1.17.0`, used by the debug channel Top-N.

---

# Layout (base)

###block_green_start
**Recommended**

- Subclasses implement only `MeasureOverride` / `ArrangeOverride`; use DIP sizes and honour the parent's measure contract.
###block_green_end

###block_orange_start
**Warning**

- Never measure children again from `ArrangeOverride`; leave compressed remeasure to the base `Arrange` wrapper.
###block_orange_end

```cpp
class Layout : public UIElement { bool UseCache() const override { return false; } };
```
- Layout containers **never cache**.

---

# ColumnBox (vertical) / RowBox (horizontal)

###block_green_start
**Recommended**

- Use `SetFillWidth(true)` to occupy parent width and explicit sizes for fixed geometry; do not guess from stretch weights.
###block_green_end

###block_orange_start
**Warning**

- `RowBox` measures natural width by default; long text can widen an outer horizontal scroller unless children are constrained first.
###block_orange_end

```cpp
enum class LayoutAlignment { Start, Center, End, Stretch };
enum class Justify { Start, Center, End, SpaceBetween, SpaceAround };
ColumnBox(); RowBox();
void AddChild(std::shared_ptr<UIElement>);  void ClearChildren();
void RemoveChild(std::shared_ptr<UIElement>);  void RemoveChildAt(int);  void InsertChild(int, std::shared_ptr<UIElement>);
void SetSpacing(float);
void SetJustify(Justify);              // main axis: Start/Center/End/SpaceBetween/SpaceAround
void SetCrossAlign(LayoutAlignment);   // cross axis; Stretch is the compatibility default
void SetFitToAvailable(bool);          // RowBox: proportionally fit a constrained parent; default false
```
- `ColumnBox` fills width, no vertical stretch; `RowBox` the opposite.
- `Justify` distributes leftover only when no child is flex/stretching; `CrossAlign` set to Center/Start/End uses the child's desiredSize instead of forcing a fill.
- `RowBox::SetFitToAvailable(true)` shrinks children proportionally inside a finite parent, preventing ordinary form rows from widening the page; keep it `false` for rows designed to scroll horizontally.

###block_red_start
**Pitfall**

- `AddChild` calls `SetParent(this)`; the container owns via `shared_ptr`. A child still owned by another parent or window must be removed first, and cyclic mounts are rejected. If a child sets an explicit `SetHeight`, leftover space is **added on top** by weight.
###block_red_end

- **`Version`**: leftover distribution by child stretch weight since `v1.17.0`.

---

# GridLayout

###block_green_start
**Recommended**

- Create tracks with `SetColumnCount/SetRowCount` or stretch setters, then place each child in an explicit cell.
###block_green_end

###block_red_start
**Error**

- Do not add Label/ColumnBox spacers to create missing tracks; empty tracks exist and fake spacers break spacing and hit testing.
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
- Row/column counts come from `SetColumnCount/SetRowCount` (or `SetColumnStretch/SetRowStretch`); **empty tracks still exist**, so no placeholder children are needed.
- `SetCellAlignment` controls how a child sits inside its own cell (default `Stretch`); `SetHorizontalAlignment/SetVerticalAlignment` align the whole grid content in the leftover space.
- A 1×1 grid can also use content alignment; `SetColumnStretch(2, ...)` creates a third column.
- Without explicit row/col stretch, the cell weight is the **max** of spanned children's weights.
- **`Version`**: since `v1.26.0`, an explicit `SetWidth/SetHeight` on the Grid is also used as the cell measurement scope; it no longer reports 260 while arranging rows at 274+.

---

# LayoutHost / Card / Page

###block_green_start
**Recommended**

- Use `Page::SetScrollableContent` for page scrolling; Card caching is off and shadow mode is explicitly selected.
###block_green_end

###block_orange_start
**Warning**

- Caches are per control, never a flattened page bitmap; mark content/state changes with `RequestRepaint`.
###block_orange_end

```cpp
class LayoutHost : public UIElement {
    std::shared_ptr<UIElement> GetLayout() const;  void SetLayout(...);
    std::shared_ptr<UIElement> GetContent() const; void SetContent(...);   // single-content alias
    void SetContentAlignment(LayoutAlignment h, LayoutAlignment v);        // default Stretch
};
class Card : public LayoutHost { DefaultPadding=12; DefaultCornerRadius=8; ... };
void SetHoverAnimationEnabled(bool);   bool IsHoverAnimationEnabled() const;   // default false
void SetClickEnabled(bool);   bool IsClickEnabled() const;   ZSignal<> Clicked;   // whole-card click
void SetPressedBackgroundColor(Color);
void SetPressAnimationSpeed(float);
void SetContent(const std::wstring& title, const std::wstring& description, std::shared_ptr<UIElement> action=nullptr);
class Page : public LayoutHost { DefaultPadding=10; ... };
void Page::SetScrollableContent(std::shared_ptr<UIElement> content);   // one line: wrap in ScrollViewer(fill)+8px
```
- `LayoutHost` is a single-content host; `Card` is a rounded/bordered static card with no hover animation by default; opt in with `SetHoverAnimationEnabled(true)` or by setting hover colors/speed. `Page` is the page container for `TabView`/`PageHost`.
- `LayoutHost::SetLayout` / `SetContent` and the single/multi-content replacement APIs of `PageHost`, `TabView`, `SplitView`, `Drawer`, `Expander`, etc. follow the same ownership rule: an invalid or cyclic subtree never replaces the current content, so the old subtree remains valid on failure.
- `SetClickEnabled(true)` makes the whole card a click target (hand cursor, Hover, Pressed, `Clicked`); defaults use theme `ControlHover` / `ControlPressed`, with continuous press/release animation. Suitable for navigation and feature cards.
- `SetContentAlignment(Center, Center)` centers Page/Card content; default `Stretch` keeps old behaviour.
- With no content, explicit `SetWidth/SetHeight` on `Card/Page` still applies; a `ScrollViewer` without content also returns its explicit/finite viewport size.
- `Card::UseCache()` defaults to false; setting a shadow does not implicitly enable caching. Opt in with `SetUseCache(true)`. `Page::UseCache()` = false.

---

# PageHost (page host / transitions)

```cpp
enum class TransitionDirection { Left, Right, Up, Down };
enum class TransitionEasing { Linear, EaseInOut, EaseOut };
void AddPage(std::shared_ptr<Page>);  void RemovePage(int);  void ClearPages();
void NavigateTo(int index);   void SetCurrentIndexInstant(int index);
void SetTransitionDirection(...);  void SetTransitionEasing(...);  void SetAnimationDuration(float);
int GetCurrentIndex() const;  std::shared_ptr<Page> GetCurrentPage() const;
```
- During a transition it returns **both** source and target pages as visible children; `UpdateAnimation` updates each page only once (otherwise double speed).
- Page visibility synchronizes with the navigation target immediately: during a transition the source and target are visible and the others are hidden; focus inside the source page is revoked at once. After the transition only the target page remains visible.

###block_red_start
**Pitfall**

- `NavigateTo` is **asynchronous** (switches after the animation); `GetCurrentPage()`/`GetCurrentIndex()` may still be old during it.
- show/hide page content with `SetVisible()` (it calls `InvalidateLayout()`); do not poke the internal visibility flag, or it will be neither re-measured nor repainted.
###block_red_end

- **`Version`**: easing `v1.8.1`; **delayed hidden-page cache release (~1.2 s, recursive)** = `v1.18.0`; `MeasureOverride` **measures every page** = `v1.23.1` — page content shown/hidden at runtime (e.g. an `Expander` card revealed after a combo-box selection) re-lays out and hit-tests immediately, with no need to resize the window.

---

# TabView

###block_green_start
**Recommended**

- Add pages with AddTab; theme providers own tab fills, indicators and corners.
###block_green_end

###block_orange_start
**Warning**

- On tab switch/close release device resources for content host and child controls, not only the root brush.
###block_orange_end

See the "Containers & Scrolling / Tabs" chapter.

---

# Nested public types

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

# Static configuration

```cpp
inline static Backdrop DefaultBackdrop = Backdrop::None;
inline static DWORD     DefaultBackdropColor = 0xFFFFFFFF;   // pure white default, v1.17.0
static void SetDefaultBackdrop(Backdrop, DWORD tint = 0);
static void SetBackgroundParams(Backdrop which, const BackgroundParams&);
static void SetBackgroundParams(Backdrop which, AcrylicPreset);
static void SetDefaultFrameRateLimit(int fps);   // v1.14.2
static void SetDefaultAppIcon(HICON big, HICON small = nullptr);
static void SetProcessAppUserModelID(const std::wstring& id);
```

---

# Render driver (v1.27.0)

```cpp
enum class RenderDriver { Auto, Hardware, WARP, Unknown };
void SetRenderDriver(RenderDriver);
RenderDriver GetRequestedRenderDriver();
RenderDriver GetActiveRenderDriver();
bool IsRenderDriverReady();
std::wstring GetRenderDeviceName();
```
- **Call before the first `Window::Create` / D3D device creation**; calling after the device exists only records an error and does not switch.
- `Auto`: hardware first, fall back to WARP on failure; `Hardware`: force hardware; `WARP`: force software rasterization.
- `GetActiveRenderDriver()` returns the driver that actually succeeded; `GetRenderDeviceName()` returns the DXGI adapter name.
- **`Note`**: WARP only changes ZufyUI's own D3D11/D2D content rendering. WinRT Compositor, DWM composition and the Acrylic effect chain may still use the GPU. GPU usage approaches zero on a GPU-less Windows 10 VM because DWM itself is software in that environment.
- The demo accepts `--warp` / `--gpu`; the home page also has a restart-based switcher.
- **`Version`**: `v1.27.0`.

---

# Window per-element render-cache budget (v2.3.8)

Window keeps a soft budget and offscreen reclamation policy for per-element bitmap caches. Caches used by the current visible frame are never evicted; Card's default cache-off policy, shadow quality and every Provider's paint semantics stay unchanged.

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
**Recommended**

- Configure the application default once with static `SetDefaultRenderCachePolicy`; every window without an override inherits it. A window needing its own tuning calls `SetRenderCachePolicy`; `ResetRenderCachePolicy` clears the override and resumes inheriting the application default.
- Set `byteBudget` when limiting GPU/Private peaks on long pages; under pressure only the oldest offscreen entries are evicted, and a visible working set above budget may temporarily exceed it instead of rebuilding every frame.
- `offscreenGraceMs` controls how long an offscreen cache may remain before reclamation; `TrimRenderCache()` immediately force-evicts all offscreen caches and returns released bytes. Stats count actual bitmap pixels `width × height × 4`, including bleed/shadow expansion.
###block_green_end

###block_orange_start
**Warning**

- This is a soft budget and cache-lifetime mechanism. It does not change `SetUseCache(false)`, Card's default cache-off choice or shadow quality; do not interpret it as visible-content degradation.
- The application default applies only to windows without an override; changing it never replaces an explicit window override. `IsRenderCachePolicyOverridden()` reports whether the current window has one.
- An evicted element rebuilds its cache in the same frame when it scrolls back into view. `peakBytes`, `evictedBytes` and `evictions` are monotonic until the Window is recreated.
- Hidden, minimized or DWM-cloaked windows (for example another virtual desktop) pause the frame clock and animation advancement, then resume when visible again; do not replace visibility with foreground-focus checks.
###block_orange_end

- **`Version`**: `v2.3.8` adds window-level cache policy, statistics, forced trimming and DWM cloak awareness.

---

# Window partial presentation and dirty rectangles (v2.4.1)

Before every presentation Window walks the complete PaintPlan and compares stable element IDs, revisions, cumulative matrices, clips and paint order with the previous frame. Changes in content, size, transforms, insertion/removal or overlap order produce multiple old-union-new damage candidates, planned together with independent ranges from external requests, focus, Tooltips and Overlays. Partial mode normalizes at most `maxDirtyRects` pairwise-disjoint physical-pixel rectangles, restores the background for each, replays the scene once, and submits the complete list through one `Present1` call. Frames with no visible change can skip Present.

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
**Recommended**

- Start with `FullFrame`; after verifying range-aware global overlays, normal Tooltip geometry and no non-blocking Present dependency, set the window to `PartialWhenSafe`. Configure the application default with static `SetDefaultPresentDamagePolicy`; without a window override it directly drives the presentation path, while `SetPresentDamagePolicy` overrides it for one window and `ResetPresentDamagePolicy` restores inheritance.
- Acrylic blur is an independent surface; foreground content may use partial presentation only when the window explicitly sets `allowAcrylicContentPartial = true`. Call `RequestFullRedraw()` whenever a full-window frame must be forced.
- A normal element's `bleed + shadow extent` enters PaintPlan whether or not offscreen caching is enabled. If `RenderContent()` bypasses the base element tree, it is forced to full frames after the first frame and counted in `fallbackCustomRender`. If the override still calls the base but adds direct drawing, report the old-union-new client-area DIP region through `RequestPresentDamage(Rect)` for every visual change; use `RequestFullRedraw()` when the region is unbounded or completeness cannot be proved.
- Self-painted composite controls may call `RequestRepaint(Rect)` for local changes in `GetArrangedRect()` coordinates; the window maps ancestor transforms/clips and keeps distinct local ranges on the same element. Ordinary controls keep using the argument-less `RequestRepaint()`. A whole-element request already pending in that frame cannot be narrowed by a later local hint. Repeated `RequestPresentDamage(Rect)` calls likewise keep their independent ranges.
- Inspect `GetPresentDamageStats()` for `framesFull`, `framesPartialAccepted`, `framesSkippedNoDamage`, `dirtyRectsPredicted`, `dirtyRectsSubmitted`, `pixelsComposed`, `pixelsDeclaredDirty` and each `fallback*` reason. In the Demo, “Window properties → Rendering and transitions” switches policies and the experimental purple overlay; it marks each region actually updated by the frame.
###block_green_end

###block_orange_start
**Warning**

- `maxDirtyRects` values below 1 are treated as 1. Each candidate becomes physical pixels with a 1px guard for anti-aliased edges. Overlapping ranges are coalesced; when candidates still exceed the budget, pairs are combined by final added area including any further intersections absorbed by the expanded box. When the final rectangles' total area reaches `fullRepaintAreaRatio` of the client area, presentation falls back to a full frame. Values `<= 0` or non-finite disable the threshold, values greater than `1` are treated as `1`, and hits increment `fallbackAreaRatio`. A frame with more than 64 independent candidates uses one conservative bounding rectangle instead of large combinatorial searches on the UI thread, so it may trigger the area fallback more readily.
- `dirtyRectsPredicted` accumulates the final planned rectangle count and `dirtyRectsSubmitted` the count actually presented successfully. `pixelsDeclaredDirty` and `pixelsComposed` accumulate declared/composed areas after a successful commit. `framesFull` and `framesPartialAccepted` count successfully presented frames only.
- First paint or an unconfirmed baseline after swap-chain recreation, the single full-frame transaction of a theme switch, an explicit full-redraw request, Present retries/device recovery, non-blocking Present, window move/size, an unbounded `DrawOverlay` and debug highlighting still submit a full frame. Unsubscribing or bounding an unknown overlay first erases its unknown pixels with a full frame. After the theme transaction, later updates return to partial presentation. Range-aware `DrawOverlay` and active Tooltips use their declared and previous ranges for partial presentation. Failure of `EnsureSwapBackBuffer`, `EndDraw` or `Present1` keeps a sticky full-frame requirement until a successful commit; retries, occlusion and device recreation must not clear it.
- `RequestPresentDamage(Rect)` records client-area DIP bounds; it does not redraw the scene for you. Direct drawing must honor the active clip and repaint complete content within each range. It affects only subsequent visual changes and cannot retroactively clear pixels already in the swap chain, so report old union new before committing a change. Multiple local rectangles replay through one geometry mask, so `RenderContent()` and `DrawOverlay` are still each called once per frame. Custom painting that calls `Clear`, reads prior destination pixels, or uses destination-dependent blending on the partial path should request full frames instead.
- `SkipUnchanged` is available only with `Backdrop::None`; `PartialWhenSafe` on Acrylic requires explicit opt-in. Turning the experimental overlay off triggers one full redraw to erase purple pixels already written into the swap chain.
###block_orange_end

- **`Version`**: `v2.4.1` adds PaintPlan/DamagePlan partial Present, unchanged-frame skipping, policy/statistics APIs, forced full redraw and the experimental dirty-region overlay; `v2.4.2` makes application defaults and the area threshold effective, covers uncached shadow/custom-paint bounds, completes Present failure recovery and adds `RequestPresentDamage()`; `v2.5.0` adds range-aware Overlay, old-union-new Tooltip/Combo damage, `RequestRepaint(Rect)`, leaf-only terminal animation frames and single-transaction theme switching; `v2.5.1` activates four multi-rectangle slots by default, one masked replay, multi-RECT `Present1`, final planned-area fallback and success-only statistics, and tightens swap-chain baselines, cache failure and transparent passive hover.

---

# Creation / lifecycle

```cpp
bool Create(int w, int h, const std::wstring& title, int x=CW_USEDEFAULT, int y=CW_USEDEFAULT);
bool IsValid() const;  HWND GetHwnd() const;  int GetId() const;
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
- `SetNonBlockingPresent` / `SetDisplayFramePacing` are off by default and on for menus by default; `SetFrameRateLimit` independently constrains default blocking and non-blocking Present and supports runtime changes back to 0 or to a new limit. `GetDisplayRefreshHz()` returns the current monitor refresh rate (60 when unknown).
- `SetAnimationsPaused(true)` preserves every animation's current phase, stops frame continuation and clears the active set; input and static repaints still work. On resume, the first frame consumes the normal clamped step without catching up wall-clock time.

###block_red_start
**Pitfall**

- `Create` does **not** auto-`Show` (since v1.8.0). `RunModal` disables the owner (`EnableWindow(FALSE)`) and deliberately does **not** use `IsDialogMessage`.
- `Create` requires the current UI thread to be an STA. If it was already initialized as MTA, creation fails with an error before any HWND is created. Layout, drawing, input, OLE and the UIA provider share this STA contract.
###block_red_end

---

# Window privacy and borderless fullscreen (v2.0.1)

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
- `ExcludeFromCapture` maps to `WDA_EXCLUDEFROMCAPTURE` and requires Windows 10 2004+; `MonitorOnly` maps to the compatible `WDA_MONITOR` protected-content behaviour. `Allow` restores capture.
- A per-window setting applies immediately to an existing HWND; if set before creation it is cached and applied during `Create` / first show. `SetApplicationDisplayAffinity` updates every current window and becomes the default for future windows.
- The setter return value reports whether the system accepted the policy; failure does not close the window. Inspect `IsDisplayAffinityApplied()` and `DisplayAffinityChanged` for the actual state.
- Fullscreen is a borderless cover of the current monitor; it does not change display resolution or take exclusive display ownership. Entering saves window style, placement and title-bar state; exiting restores them, and DPI/display changes refit the monitor.
- Fullscreen hides the custom title bar by default. Menu bars, status bars and page content remain application-controlled.

###block_red_start
**Pitfall**

- Capture protection is Win32 `SetWindowDisplayAffinity`, not a DWM corner/material attribute; support varies by Windows version and graphics capture backend, so always check the result.
- Fullscreen requires a created HWND. Do not call the same direction repeatedly from `FullscreenChanged`; query `IsFullscreen()` first.
###block_red_end

---

# Temporary key handlers (v1.25.0)

```cpp
using KeyHandler = std::function<bool(int)>;
int  AddKeyHandler(KeyHandler handler);
void RemoveKeyHandler(int id);
```
- Called after `OnWindowKeyDown` and before the focused element; returning true marks the key handled.
- Handlers run in registration order; `AddKeyHandler` returns an id and `RemoveKeyHandler(id)` unregisters it.
- For temporary Esc handling in drawers/popups; remove on close/detach/destruction.
- **`Version`**: `v1.25.0`.

###block_red_start
**Pitfall**

- every key press copies a handler snapshot first; calling `RemoveKeyHandler` inside a callback does not cancel the current pass, and a just-removed handler may still run once.
- returning true swallows the key: the focused element and later handlers never see it. Do not unconditionally consume Tab/Enter/Esc.
- handlers usually capture a raw `this`; the owner must remove them before destruction, otherwise a live window can call back into a dangling object (`Drawer` handles this automatically).
- handlers run on the UI thread; do not block for long and do not add/remove them from other threads.
###block_red_end

---

# Three ways to create a window (which to pick)

| Way | Code | Ownership | Message loop | Use for |
|---|---|---|---|---|
| Stack value | `Window w; w.Create(...); w.Show(); app.Run();` | You (scope) | shared `Run()` | single main window, simple lifetime |
| `shared_ptr` | `auto w = app.CreateWindow(...); w->Show(); app.Run();` | `shared_ptr` refcount | shared `Run()` | multiple windows, dynamic create/destroy |
| Modal | `int r = w->RunModal(owner);` | same as `shared_ptr` | **nested** loop, blocks until closed | dialogs / confirmations |

###block_red_start
**Pitfall**

- `Window` is **non-copyable**; the stack form must **outlive `Run()`** (otherwise the loop still references a destroyed window).
- the `shared_ptr` from `Application::CreateWindow` **is the ownership** — dropping it destroys the window; `Create` also does not auto-`Show`.
###block_red_end

---

# Ownership / multi-window / size

```cpp
void SetOwner(Window*);  Window* GetOwner() const;
std::vector<Window*> GetOwnedWindows() const;
void HideOwnedWindows(); void ShowOwnedWindows();
void SetPosition(int x, int y);  void SetSize(int w, int h);   // DIP
void SetMinSize(int w, int h);
void SetOwnedMinimizePolicy(OwnedMinimizePolicy);
```

###block_red_start
**Pitfall**

- set `SetOwner` **before** `Create`, or the window gets its own taskbar button and does not minimize with the owner.
- `SetMinSize` **overrides** the content-based minimum. Without it, the minimum can be blown up by long text/charts (internally `rootElement->Measure(Size(0,0))`; with width 0 a wrapping Label reports its full single-line width). **Chart-bearing debugger windows set `SetMinSize` explicitly.**
###block_red_end

---

# Root content / capture

```cpp
void SetRootLayout(std::shared_ptr<Layout>);
std::shared_ptr<ColumnBox> GetRootColumnBox() const;   // default root: ColumnBox margin(20) spacing 10
void SetContextMenu(std::shared_ptr<Menu>);  void CloseContextMenu();
UIElement* HitTestElement(float x, float y);
void CollectDragRegions();  bool PointInDragRegion(float,float) const;
void MarkRepaint(UIElement*);   // marks only; does NOT schedule a frame
float GetDpiScale() const;  float GetClientWidthDip/HeightDip() const;
```

###block_red_start
**Pitfall**

- `MarkRepaint` takes a **non-owning** element pointer; do not keep it as a long-lived external pointer.
- `RequestRepaint()` → `MarkRepaint` does **not** schedule a frame. Frames come from the 16 ms `WM_TIMER` (when busy) or animation continuation. Historical note: forcing a frame here once caused a continuous re-render loop (severe stutter) — **reverted**.
###block_red_end

---

# Appearance / backdrop

```cpp
void SetBackdrop(Backdrop, DWORD tint=0);  Backdrop GetBackdrop() const;
void SetBackgroundColor(Color);
void SetContentOpacity(float opacity);
void SetTitleBarColors(COLORREF caption, COLORREF text, COLORREF border);
void SetResizable(bool);   void SetTitle(const std::wstring&);
void SetIcon(HICON big, HICON small);   void SetAppIcon(HICON big, HICON small);
void SetSuspendAnimationsWhileResizing(bool);   bool GetSuspendAnimationsWhileResizing() const;
struct BackdropCacheStats { ... }; static BackdropCacheStats GetBackdropCacheStats();
```
- `SetIcon` sets this window's native icon and syncs the current custom title bar; `SetAppIcon` additionally updates the window-class icon for the taskbar/native frame. Both require `Create` first.
- Backdrop is **hand-rolled** (Acrylic = host backdrop + effect chain; Mica = cached wallpaper layer). Change params via `SetBackgroundParams` or `UIZSignals::ReloadAcrylic`.
- Mica uses process-level sharing: windows with the same wallpaper path/timestamp/size, virtual-screen bounds and Mica parameters share one baked surface, while each window retains only its SpriteVisual and offset. `GetBackdropCacheStats()` reports build/reuse/invalidation counts for diagnostics.
- Window corners are no longer a public API: Windows 10 keeps square corners to preserve DWM border/shadow, Windows 11 follows system rounding. Call Win32 DWM APIs yourself if you need custom corners, and handle Win10/Snap border/shadow risks yourself.
- **`Version`**: four-layer params `v1.8.1`; `SetContentOpacity` `v1.9.6`; process-level Mica cache statistics `v2.3.2`.

---

# Custom title bar

```cpp
void SetCustomTitleBar(std::shared_ptr<UIElement>);  std::shared_ptr<UIElement> GetCustomTitleBar() const;
bool HasCustomTitleBar() const;   void SetTitleBarVisible(bool);
CaptionMetrics QueryCaptionMetrics() const;
void Minimize(); void Maximize(); void Restore(); void MaximizeRestore();
bool IsMaximizedWindow() const;   void BeginSystemDrag();
// top menu bar / bottom status bar (window chrome, v1.19.2)
void SetMenuBar(std::shared_ptr<UIElement>);    std::shared_ptr<UIElement> GetMenuBar() const;
void SetStatusBar(std::shared_ptr<UIElement>);  std::shared_ptr<UIElement> GetStatusBar() const;
void SetMenuBarInTitleBar(bool on = true);      bool IsMenuBarInTitleBar() const;
void SetShowTitleText(bool on);                 bool IsShowTitleText() const;
```
- The custom title bar shows its icon and title text by default; a menu bar then sits at the top of the client area below the title bar. `SetShowTitleText(false)` hides the title and allows the menu bar to overlay the title bar; `SetMenuBarInTitleBar(false)` forces the menu bar to the client-area top. The status bar is pinned to the bottom and shrinks the root content height.

###block_red_start
**Pitfall**

- the custom title bar **does not participate in layout** — `Window` places it at `(0,0)` and shifts the root down by its measured height. Do not `AddChild` it manually.
###block_red_end

- **`Version`**: `v1.7.0`; `CaptionButton::Kind::Pin` = `v1.17.0`.

---

# Taskbar / thumbnails / jump list

```cpp
void SetTaskbarProgress(TaskbarProgress, ULONGLONG done=0, ULONGLONG total=0);  void ClearTaskbarProgress();
void SetTaskbarOverlayIcon(HICON, const std::wstring& = L"");  void ClearTaskbarOverlayIcon();
ZSignal<ThumbButtonId> ThumbButtonClicked;
void SetThumbButtons(...);  void UpdateThumbButton(ThumbButtonId, bool enabled);
void SetJumpList(...);  void Flash(int times=5, bool alsoTaskbar=true);  void FlashUntilForeground();
void SetAppUserModelID(const std::wstring&);
```
###block_orange_start

- **`Version`**: all `v1.9.6`.

---

# DPI

- Per-Monitor-v2 awareness set at static init (fallback `SetProcessDPIAware`).
- `WM_DPICHANGED` rebuilds the whole render chain and clears all caches.

###block_red_start
**Pitfall**

- element caches clear on DPI change, but child layout needs **no** manual re-measure.
###block_red_end

---

# Accessibility / signals

```cpp
void SetAccessibilityEnabled(bool);   bool IsAccessibilityEnabled() const;   // on by default, v1.17.0
UIElement* GetFocusedElement/HoveredElement/PressedElement() const;
void FocusElement(UIElement*);
ZSignal<> Activated, Deactivated;   ZSignal<bool*> Closing;   ZSignal<> Closed;
ZSignal<float, float> SizeChanged;   // client size in DIP
ZSignal<float> DpiChanged;           // DPI scale (96 = 1.0)
ZSignal<> BackdropUnsupported, DeviceLost;   ZSignal<HRESULT> RenderingError;
std::shared_ptr<Timer> CreateTimer(int intervalMs = 1000);
```
- `SizeChanged` fires on actual client-size changes in DIP (not when minimized); read the initial size with `GetClientWidthDip/HeightDip()`. `DpiChanged` fires first on a DPI change even if device rebuilding later fails; when the DIP client size changes, `SizeChanged` follows.

###block_orange_start

###block_red_start
**Pitfall**

- in `Closing`, set `*cancel = true` to veto the close. The parameter is `bool*` (not a reference).
- `FocusElement(e)` accepts only elements belonging to that window whose whole ancestor chain is visible and effectively enabled; hiding or disabling the current focus subtree clears focus. Window, page, and element transitions never retain a focus pointer in a hidden subtree.
###block_red_end

---

# Popup window behavior (v1.27.3)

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

- Center placement applies only when no explicit initial position was set; `SetPosition` marks it explicit.
- `FollowOwner` moves owned child windows with the owner; `MoveBounds` constrains drag and monitor/owner-client bounds.
- `CloseRequested` can veto; `ForceClose` bypasses veto but still performs normal HWND cleanup.
- The first `Show` advances a frame before showing, reducing blank first popup frames.

---

# Basic controls

> Shared pitfalls: text layout is globally cached by `(text, box, format)`; change internal strings via setters (or you bypass invalidation); `Color` components are [0,1]; `SetEnabled(false)` ≠ `SetVisible(false)`.

---

# Label

###block_green_start
**Recommended**

- Use Label for read-only text, rich content and icons; align with `SetAlignment`, size images with `SetImage` + `SetImageFit`.
###block_green_end

###block_orange_start
**Warning**

- Wrapping needs a finite available width; constrain the parent or Label before judging measured height.
###block_orange_end

```cpp
enum class TextOverflow { Wrap, Ellipsis };
enum class HAlign { Left, Center, Right };   enum class VAlign { Top, Center, Bottom };
Label(const std::wstring& text = L"");   // default empty; no automatic "Label" text
void SetText(const std::wstring&);   std::wstring GetText() const;
void SetTextFast(const std::wstring&);   // pool rebind only: self-dirty, no bubble, no repaint
struct LabelRun { std::wstring text; std::optional<FontSpec> font; Color color = Color(0,0,0,0); bool underline = false; };
void SetRichText(const std::vector<LabelRun>&);  void ClearRichText();  bool HasRichText() const;
enum class RichTextClip { None, Clip, Ellipsis };  void SetRichTextClip(RichTextClip);  RichTextClip GetRichTextClip() const;
void SetTextColor(Color);   void SetTextOverflow(TextOverflow);
void SetAlignment(HAlign, VAlign);   void SetPadding(const Thickness&);
void SetBackgroundColor(Color);  void SetBackgroundCornerRadius(float);
void SetLineSpacing(float);  void SetMaxLines(int);   // only meaningful with Wrap
void SetImage(std::shared_ptr<Image>);   void SetIcon(Icon, float size=0);
void AddChild(std::shared_ptr<UIElement>);
std::wstring GetToolTip() const override;   // auto full-text tooltip when ellipsized (v1.17.0)
```

###block_red_start
**Pitfall**

- `SetTextFast` does not repaint — pooled containers (ListView/TableView) use it plus their own repaint. Direct use may look "not updated".
- when both image and glyph are set, **image wins**.
- `GetDesiredSize()` is only the last `Measure` result; measuring with `FLT_MAX` gives the ideal size, not the parent-constrained size.
###block_red_end
- Ellipsis decisions use the same 0.5 DIP tolerance as Arrange, preventing valid text from being elided at fractional font sizes.

- **`Version`**: `SetIcon` family `v1.13.0`; auto tooltip `v1.17.0`.

---

# Button

###block_green_start
**Recommended**

- Connect `Clicked`, use `SetText` for captions and `SetIcon` for icon buttons; clickable cards use theme hover/pressed fills.
###block_green_end

###block_orange_start
**Warning**

- `Clicked` is synchronous and may hide, disable or destroy the button; do not assume it survives after the slot returns.
###block_orange_end

```cpp
ZSignal<> Clicked;   ZSignal<bool> Toggled;     // Toggled needs SetCheckable(true)
ZSignal<int> DropSelected;   ZSignal<> DropMenuOpened;   // selected index / menu opened
Button(const std::wstring& text = L"Button");
void SetText/SetIcon/SetIconColor(...);
void SetColors(Color normal, Color hover, Color pressed);   void SetTextColor(Color);
void SetCornerRadius(float);   void SetHoverAnimationSpeed(float);
void SetCheckable(bool);  void SetChecked(bool);  bool IsChecked() const;
void SetAutoRepeat(bool enable, float intervalMs=400);
void SetAutoSizeToText(bool);   inline static bool AutoSizeToText;   // default true: grow to fit text
std::shared_ptr<Label> GetLabel();  void SetContent(std::shared_ptr<UIElement>);  void ClearContent();
void SetDropWriteBack(bool);  void SetDropOpenOnClick(bool);   // two independent switches (2x2)
void SetDropItems(const std::vector<std::wstring>&, int selected=-1);  void SetDropMenu(std::shared_ptr<Menu>);  void ShowDropMenu();
```
- Default `120×36`; `Clicked` fires whenever press+release are both inside the button (**click always calls back**).
- **Rich content**: the internal `Label` is a real child now, so `GetLabel()->AddChild(...)` children are laid out/composited/drawn; `SetContent` replaces it with any `UIElement`.
- **Drop 2x2**: `SetDropWriteBack` controls whether a menu selection writes its text back to the button; `SetDropOpenOnClick` controls whether the button opens the menu after `Clicked`. The menu is **single-select** (the previous choice is marked); selecting fires `DropSelected(index)`, readable via `GetDropSelectedIndex/GetDropSelectedText`. `SetDropItems` is the text-list shortcut; use `SetDropMenu` for custom menus.
- **Main area / expand zone**: clicking the main area always fires `Clicked`; the right expand zone (separated by a short, theme-coloured divider) **only opens the menu and never fires `Clicked`**; clicking a menu item fires only `DropSelected`, never `Clicked`. With `DropOpenOnClick=false` the main area only calls back; the expand zone still opens the menu.
- Mouse, keyboard, and UIA `Invoke` share the same activation path; a repeated MouseDown within one press is ignored. If an activation or `Toggled` callback hides, disables, or destroys the button, later logic never accesses the dead button; `DropOpenOnClick` opens the menu only when the button is still alive and available.
- Auto-repeat stops on key release, pointer cancellation, keyboard focus loss, hiding, or window detachment. Dropdown selection tracks `MenuItem` object identity rather than a stale index: after reordering, `GetDropSelectedIndex()` returns the new position; after removing the item it returns `-1`; and callbacks are not dispatched after the button, menu, or item has been destroyed.

###block_red_start
**Pitfall**

- `IsChecked()` is meaningless unless checkable; `SetContent` lays out inside the rect left after `padding` and the right arrow.
###block_red_end

- **`Version`**: since `v1.21.0` a Button **grows to fit its own text by default**; `v1.23.3` adds rich content and the drop 2x2 combinations.

---

# TextBox (single-line)

###block_green_start
**Recommended**

- Use `SetText/GetText`, `TextChanged`, max length and filters as separate explicit options.
###block_green_end

###block_orange_start
**Warning**

- Text callbacks and dragging can change element/window lifetime; keep weak/window-id ownership and recheck after callbacks.
###block_orange_end

```cpp
ZSignal<const std::wstring&> TextChanged;   ZSignal<> ReturnPressed;
void SetText(const std::wstring&);   // strips \r\n, truncates to maxLength, clears undo
void SetPlaceholder(...);  void SetPasswordMode(bool);  void SetMaxLength(int);   // -1 = unlimited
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
**Pitfall**

- `SetImeEnabled(false)` suppresses IME/on-screen keyboard (`IsTextInput()` returns `imeEnabled_`).
- programmatic `SetText` does **not** create an undo step.
- `SetMaxLength` counts UTF-16 code units; when a length cut would split a surrogate pair, truncation backs up to before the high surrogate so the pair is never split. User typing and paste both pass through the input filter, length limit, and whole-surrogate-pair validation; when an insertion is rejected, the text remains unchanged.
- A read-only or disabled `TextBox`/`TextEdit` does not accept drop insertion. Detaching from a window (including the detach phase of a cross-window move) clears focus, hover, mouse capture, pending surrogates, and IME composition state so stale input state cannot enter another window.
###block_red_end

- **`Version`**: error/indicator/IME `v1.12.0`; `v1.18.0` fixes shift+click semantics.

Password mode is hidden by default; the eye button on the right toggles masked/plain text. Use `SetRevealPassword` / `TogglePasswordReveal` from code, and `SetPasswordRevealButtonVisible(false)` to hide the button.

---

# TextEdit (multi-line editor / viewer) — v1.18.0

###block_green_start
**Recommended**

- Use TextEdit for interactive editing or a read-only viewer; consume the wheel only inside its own scroll range.
- For long logs prefer `AppendPlainText()` or `ReplaceRange()` range updates; use `GetTextView()` for read-only scans/prefix checks instead of copying the whole document with `GetText()`.
###block_green_end

###block_orange_start
**Warning**

- At the local scroll boundary the wheel must return false to an outer ScrollViewer, otherwise page scrolling appears stuck.
###block_orange_end

```cpp
enum class WrapMode { NoWrap, WidgetWidth };
ZSignal<const std::wstring&> TextChanged;   ZSignal<int,int> CursorPositionChanged;  ZSignal<> SelectionChanged;
std::wstring ToPlainText() const;  void SetPlainText(const std::wstring&);   // clears undo
std::wstring_view GetTextView() const;   // zero-copy view valid until the next edit
void SetText(const std::wstring&);  void SetText(std::wstring&&);   // rvalue move avoids a full copy
void AppendPlainText(...);  void InsertPlainText(...);
bool ReplaceRange(int start, int length, const std::wstring& replacement);   // one undo step
void SetRichText(const std::vector<std::vector<TextRun>>&);   // forces read-only; TextRun{ text, font, color, underline }
void SetReadOnly(bool);  void SetShowLineNumbers(bool);  void SetShowNewlines(bool);
void SetWrapMode(WrapMode);  void SetTabSize(int);  void SetInsertSpaces(bool);
int GetCursorLine/Column() const;  void SetCursorLineColumn(int,int);   // 0-based
void SelectLine(int);  void SelectWordAt(int);  bool Find(const std::wstring&, bool fwd=true, bool matchCase=false);
void EnsureCursorVisible();  float GetScrollOffsetY() const;  void SetScrollOffsetY(float);
bool UseCache() const override { return false; }
bool AcceptsTab() const override { return !readOnly_; }
```
- Default `Consolas 14`, `320×160`, tabSize 4.
- Ordinary input, deletion, paste, drag, IME, `AppendPlainText`, range edits and undo/redo rebuild DWrite layouts only for affected lines; `SetPlainText` uses a common-prefix/suffix diff to reuse unchanged line cache entries.
- **`Version`**: `v2.3.3` adds `ReplaceRange` / `GetTextView`, rvalue setters, incremental line caching and local undo records.
- **`Version`**: since `v2.3.4`, full history stores lightweight `LineMetrics` only; DWrite layouts are lazily created for the current viewport and evicted through a 64–1024-entry LRU. Drawing, selection, gutter and hit-testing stay viewport-bounded. Unvisited lines use layout-free estimates that are measured and corrected when they enter the viewport.

Minimal example:
```cpp
auto edit = std::make_shared<TextEdit>();
edit->SetPlainText(L"hello\nworld");
edit->SetShowLineNumbers(true);
root->AddChild(edit);                 // give it a size or let the layout fill it
```

###block_red_start
**Pitfall**

- Changing wrap width clears all line metrics and cached layouts; the virtual viewport still recreates DWrite layouts only for visible lines instead of allocating 100k historical layouts up front.
- Global geometry changes such as font, wrap mode or tab size deliberately clear geometry caches; ordinary text edits do not.
- rich text is **read-only**; line/column APIs are **0-based**.
- because `AcceptsTab` is true, Tab **inserts an indent** (not focus navigation).
###block_red_end

---

# ComboBox

###block_green_start
**Recommended**

- Fill options with `SetDropItems` or index APIs; theme painting renders hover/selection as inset full-row rounded items.
###block_green_end

###block_orange_start
**Warning**

- Closed body width, dropdown geometry and layout share one contract; set FillWidth/explicit width under finite parents.
###block_orange_end

```cpp
ZSignal<int> SelectionChanged;   ZSignal<> DropDownOpened, DropDownClosed;
void AddItem/SetItems/InsertItem/RemoveItemAt/ClearItems(...);
void SetSelectedIndex(int);  int GetSelectedIndex() const;             // filtered/visible index
void SetSelectedSourceIndex(int);  int GetSelectedSourceIndex() const; // v1.15.0: source index
void SetItemDisabled(int visibleIndex, bool);   // persists by source index
void SetEditable(bool);  void SetFilterEnabled(bool);  void ApplyFilter();
void SetMaxPopupWidth(float);   float GetMaxPopupWidth() const;   // popup width cap
void SetAutoSizeToContent(bool);   bool IsAutoSizeToContent() const;   // default false
```

###block_red_start
**Pitfall**

- the dropdown draws on the global `DrawOverlay` and may exceed the control's bounds; the built-in panel and shadow use the same `OverlayDrawScope` DamagePlan rather than bypassing it.
- the popup defaults to a 360 px maximum width; long items ellipsize instead of stretching forever.
- the collapsed control keeps its configured width by default; opt into growth with `SetAutoSizeToContent(true)`.
- `GetSelectedIndex()` is the **filtered/visible** index; `SetItemDisabled` persists by **source** index (v1.15.0).
- `SetSelectedIndex` commits the internal selection, text, and collapsed state before emitting `SelectionChanged`; the callback may replace the data or destroy the control, and execution never touches the old data after it returns. Filtering preserves selection by source index first (stable even for duplicate text); insert/remove adjust the mapping, and automatic selection skips disabled items.
###block_red_end

- **`Version`**: dropdown geometry/state `v1.12.0`; source-index API `v1.15.0`; the dropdown arrow rotates with expansion progress (smoothstep, `v1.19.0`). Since `v1.31.0`, drawing, hover, click and width clamping share one animated geometry rectangle.

---

# Selection & input

> Several of these emit a "live" signal during the drag and a separate "commit" signal. The static `DrawBox` is shared with data views, so changing its look changes list/table/tree check rows too.

- State/value signals on `CheckBox`, `RadioButton`, `ToggleSwitch`, `Slider`, and `ProgressBar` are synchronous. Their state setters and mouse-down/drag/mouse-up paths check whether a callback destroyed the control and stop further access if so; callers must not assume the control still exists after a synchronous callback.

---

# CheckBox

###block_green_start
**Recommended**

- Drive business state through `SetChecked/IsChecked` and signals, not by guessing from colours.
###block_green_end

###block_orange_start
**Warning**

- Signals are synchronous; after a slot destroys the control, caller-owned raw pointers are invalid.
###block_orange_end

```cpp
enum class State { Unchecked, PartiallyChecked, Checked };
ZSignal<bool> Toggled;   ZSignal<State> StateChanged;
void SetChecked(bool);  void SetState(State);  void Toggle();  void SetTriState(bool);
void SetSize(float);  float GetBoxSize() const;  Rect GetBoxRect() const;
static void DrawBox(...);
```
- `SetSize()` sizes only the checkbox mark. With a label, the natural control width is mark + 6 px + text; use `SetWidth / SetHeight` to constrain the whole outer bounds.

---

# RadioButton / RadioGroup

###block_green_start
**Recommended**

- Put mutually exclusive choices in RadioGroup; a standalone RadioButton only expresses its own checked state.
###block_green_end

###block_orange_start
**Warning**

- Deactivating the old item and activating the new one happen in one synchronous call; listeners must not rely on intermediate order.
###block_orange_end

```cpp
class RadioButton { ZSignal<bool> CheckedChanged; ZSignal<> Clicked; void SetChecked(bool); };
class RadioGroup  { enum class Orientation { Vertical, Horizontal };
                    ZSignal<int> SelectionChanged;
                    std::function<bool(int newIdx, int oldIdx)> SelectionChanging;   // false vetoes
                    int AddItem(const std::wstring&);   int AddItemSelected(const std::wstring&, bool selected);
                    int AddButton(std::shared_ptr<RadioButton>);   int AddButtonSelected(std::shared_ptr<RadioButton>, bool selected);
                    std::shared_ptr<RadioButton> GetButton(int index) const; int GetItemCount() const; void SetSelectedIndex(int); ... };
```

###block_red_start
**Pitfall**

- a lone `RadioButton` does not enforce exclusion — `RadioGroup` does.
###block_red_end

- **`Version`**: `v1.11.0`.

---

# ToggleSwitch

###block_green_start
**Recommended**

- Use `SetOn/IsOn` and the toggle signal for binary state; the control owns drag gestures.
###block_green_end

###block_red_start
**Error**

- The pill track and round thumb have their own geometry and must not be squared off by the generic corner setting.
###block_red_end

```cpp
ZSignal<bool> Toggled;   void SetOn(bool);  bool IsOn() const;
void SetIndeterminate(bool);   // half-selected appearance
void SetSize(float w, float h);  void SetTrackSize(float w, float h);  Rect GetTrackRect() const;
inline static float DefaultAnimationDuration;   // full animation duration (s), default 0.18
```
- Default 50×24.
- `SetSize / SetWidth / SetHeight` define the whole control bounds; the track keeps its independent 50×24 size by default, adjustable with `SetTrackSize()`. A label uses the remaining width to the right of the track.
- Click toggles on **mouse up**; press and drag left/right makes the knob follow the pointer, and release commits based on drag progress >= 0.5. The track colour follows the drag progress.
- **`Version`**: since `v1.21.0` the knob/track/hover animation is **duration-driven ease-in-out**; `v1.26.0` adds WinUI3-style press-drag and changes the default duration to 0.18 s. `SetAnimationSpeed` still means "larger = faster" (converted to a duration multiplier).

---

# Slider

###block_green_start
**Recommended**

- Set min/max/value first, then step; let parent layout or FillWidth provide width instead of pinning it narrow.
###block_green_end

###block_orange_start
**Warning**

- Value signals fire continuously while dragging; throttle or defer expensive work to release.
###block_orange_end

```cpp
ZSignal<float> ValueChanged;   ZSignal<> SliderReleased;
void SetRange(float min,float max);  void SetValue(float);  void SetStep(float);  void SetSnapToStep(bool);
float GetDisplayValue() const;   // animated display value (thumb position); useful for debug/tests
```

###block_red_start
**Pitfall**

- `ValueChanged` fires **continuously** during a drag; commit with `SliderReleased`.
- Normal dragging is **immediate** (the thumb follows the pointer); only clicking the track or using `SetSnapToStep` eases the display value to the target/snap point.
###block_red_end

- **`Version`**: `v1.18.0` fixes the zero-width NaN path; `v1.26.0` distinguishes drag/click/snap easing and adds `GetDisplayValue()`.

---

# NumberBox (with internal SpinButton)

###block_green_start
**Recommended**

- Set range and step, then let NumberBox own validation and rejection of invalid commits.
###block_green_end

###block_orange_start
**Warning**

- Empty input, non-numeric text and out-of-range values are different cases; opt into empty values explicitly when needed.
###block_orange_end

```cpp
ZSignal<double> ValueChanged;   ZSignal<const std::wstring&> TextChanged;
void SetValue(double, bool fire=true);  void SetRange(double lo,double hi);
void SetStep(double);  void SetDecimals(int);  void SetWrap(bool);
void SetDefaultValue(double);  void ResetToDefault();
void SetReadOnly(bool);  bool IsReadOnly() const;
```

###block_red_start
**Pitfall**

- Numeric text accepts only an optional sign, decimal digits, and at most one decimal point; empty input, a bare sign, extra decimal points, whitespace, exponential notation, and `NaN`/`Inf` are invalid. Text outside `[min,max]` also shows the error state immediately. Invalid or out-of-range text keeps the previous valid value; blur or Enter neither commits it as 0 nor silently clamps it, while `Esc` restores the current valid value.
- `SetValue` accepts only finite values and clamps them to `[min,max]`; `SetRange` rejects non-finite values or `lo > hi`, `SetStep` falls back to 1 for non-finite/non-positive input, and `SetDecimals` is clamped to `0..12`. `SetDefaultValue` accepts finite values only.
- When editable, `Up`/`Down` step the value and `Esc` reverts uncommitted text; read-only mode blocks typing, step buttons, the clear button, the wheel, and arrow keys, and `SetEnabled` propagates to the inner text field. Step buttons commit the current valid edit first; if a `ValueChanged` callback re-enters and changes the value or destroys the control, the outer update stops immediately.
###block_red_end

- **`Version`**: `v1.12.0`; `ResetToDefault` error-clear `v1.12.2`.

---

# ProgressBar

```cpp
ZSignal<float> ValueChanged;
void SetValue(float);          // normalized to [0,1]
void SetRange(float min,float max);  void SetRangeValue(float);   // [min,max]
void SetIndeterminate(bool);   void SetIndeterminateBlockWidth(float);  void SetIndeterminateSpeed(float);
inline static float DefaultValueAnimDuration;   // value animation duration (s), default 0.22
```

###block_red_start
**Pitfall**

- `SetValue` is `[0,1]`, `SetRangeValue` is `[min,max]` — do not mix.
###block_red_end

- **`Version`**: since `v1.21.0` value changes are **eased** (internal `displayValue_`, duration-driven; the fill and the `%` text move together and stop on time). The same version fixes the **inner fill radius not matching the outer frame after stretching** (track/clip/border used the member `height_`; now all use `arrangedRect_.height / 2`).

---

# ProgressRing

###block_green_start
**Recommended**

- Drive the ring through Value/range APIs and size it from parent layout or explicit dimensions.
###block_green_end

###block_red_start
**Error**

- The ring and pill have dedicated geometry and must not be squared off by the generic corner token.
###block_red_end

```cpp
void SetValue(float);  void SetIndeterminate(bool);  void SetThickness(float);
bool UseCache() const override { return false; }
```
- **`Version`**: `v1.12.0`; `UseCache=false` `v1.12.2`; NaN/Inf guard `v1.14.0`.

---

# ScrollViewer

###block_green_start
**Recommended**

- Hand content to `SetScrollableContent` so the viewer owns viewport, scrollbars, clipping and wheel bubbling.
###block_green_end

###block_orange_start
**Warning**

- Content is measured against viewport width (twice when a vertical bar appears); avoid unbounded natural widths.
###block_orange_end

```cpp
enum class ScrollBarVisibility { Auto, Always, Hidden };
ZSignal<float,float> ScrollChanged;
void SetContent(std::shared_ptr<UIElement>);
void SetVertical/HorizontalScrollEnabled(bool);
void SetVertical/HorizontalScrollBarVisibility(ScrollBarVisibility);
void SetScrollBarWidth(float);  void SetScrollWheelStep(float);  void SetAnimationSpeed(float);
void ScrollTo(float x,float y,bool animated=true);  void ScrollBy(...);
float GetScrollOffsetX/Y() const;
```

###block_red_start
**Pitfall**

- `Hidden` still allows programmatic/wheel scrolling.
- Default wheel step is 42 DIP with `animationSpeed = 14` and frame-wise exponential smoothing; `SetScrollWheelStep` changes distance and `SetAnimationSpeed` changes convergence speed. High-frequency wheel/trackpad events no longer restart the animation origin.
###block_red_end

- **`Version`**: `v1.18.0` — `ScrollViewer::UseCache()==false`.

---

# ScrollBar (standalone, reusable)

```cpp
std::function<void(float value, bool animate)> ValueChanged;
explicit ScrollBar(bool vertical);
void SetRange(float value, float maxValue, float viewportSize);   // host pushes each frame
void SetBarWidth(float);  void SetMinLength(float);  void SetHitExtra(float);
void SetColors(D2D1_COLOR_F thumb, D2D1_COLOR_F hoverThumb, D2D1_COLOR_F track);
void SetIdleDelay(float);  void SetAutoShrink(bool);  void MarkActive();
inline static float ShrunkWidthRatio;   // default 0.30
```
- Drag → `animate=false`; track click → `animate=true`. Hover expands, idle shrinks; hosts reserve gutter space via `ShrunkWidthRatio`.

###block_red_start
**Pitfall**

- `ValueChanged` is a `std::function` (not `ZSignal`), signature `(float, bool)`.
- the idle-shrink countdown is **not** counted as an active animation — otherwise it put the whole window into animation mode and stopped data repaints from landing. Cost: idle shrink is **lazy** (triggered by the next frame).
###block_red_end

- **`Version`**: reusable since `v1.11.0`; `ShrunkWidthRatio` `v1.13.0`.

---

# SplitView

###block_green_start
**Recommended**

- Configure pane lengths and collapse state through the pane APIs; animated height/width participates in measure.
###block_green_end

###block_orange_start
**Warning**

- Collapse and expand share pane-side state; account for minimums and release easing when dragging.
###block_orange_end

```cpp
enum class Orientation { Vertical, Horizontal };   // Vertical = left/right panes + vertical splitter
ZSignal<float> SplitChanged;
void SetFirst/SetSecond(std::shared_ptr<UIElement>);
void SetSplitRatio(float);  void SetSplitterWidth(float);  void SetMinFirst/MinSecond(float);
void SetInsufficientSpaceDefaultSide(int);  int GetInsufficientSpaceDefaultSide() const;
void SetAutoCollapseOnInsufficientSpace(bool);  bool GetAutoCollapseOnInsufficientSpace() const;
ZSignal<int> CollapsedChanged;   // 0=expanded 1=first pane 2=second pane
void SetCollapseEnabled(bool);   bool IsCollapseEnabled() const;   void SetCollapseThreshold(float);
void CollapseFirst/CollapseSecond();   void Expand();   bool IsFirstCollapsed/IsSecondCollapsed() const;
void SetExpandButtonColors(Color,Color,Color);   void SetExpandButtonSize(float w,float h);
void SwitchToFirst/SwitchToSecond(bool animate = true);  void SwitchToPane(int side, bool animate = true);
void SetSwitchAnimationDuration(float);  void SetSwitchAnimationEasing(Easing);
bool IsSwitching() const;  float GetSwitchProgress() const;  int GetActivePane() const;
ZSignal<int> ActivePaneChanged;   // 1=first, 2=second
bool UseCache() const override { return false; }
```
- **Collapse (`v1.21.0`)**: dragging the splitter near an edge shows a translucent directional preview over that pane; release animates its size to zero. The edge then exposes an expand button that eases back to `SetMinFirst/MinSecond` (or the previous ratio). Disable the whole feature with `SetCollapseEnabled(false)`.
- **Full-pane switch (v1.28.0)**: `SwitchToFirst/Second` slides from one fully expanded pane to the other (PageHost-style) even when both panes cannot fit at once; duration/easing are configurable, and the collapse state is committed with `ActivePaneChanged` when the transition finishes.
- When the available space cannot fit `minFirst + minSecond`, the expand button stays visible but is greyed out and non-interactive; it becomes enabled again when enough space returns.

###block_red_start
**Pitfall**

- `Orientation` naming is counter-intuitive (`Vertical` = vertical splitter, horizontal arrangement).
- the overlay is an internal `Overlay` **child element placed last** (the framework draws children in order), which is why it naturally ends up above both panes; do not try to paint such decorations from `SplitView::Draw` (the children would cover them).
###block_red_end

- **`Version`**: `v1.12.0`; NaN/Inf guard `v1.14.0`; collapse + expand button `v1.21.0`.

---

# Drawer (v1.25.0)

###block_green_start
**Recommended**

- Choose Overlay/Push/Permanent and an edge first, then supply content; Esc and outside-click close are built in.
###block_green_end

###block_orange_start
**Warning**

- An Overlay drawer's hit region must follow the visible rounded panel; its transparent base must not block the page.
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

Rounded scrim over content; dismiss with outside click or Esc. Good for navigation and filters.
###block_item_end
###block_item_start
**Push**

Content yields while the panel is open and participates in layout; good for list + detail side by side.
###block_item_end
###block_item_start
**Permanent**

Always open, no animation/scrim, `Close` ignored; good for persistent navigation or settings.
###block_item_end
###block_list_end

###block_green_start
**Recommended**

Use `Drawer` as the root layout or a `GridLayout` cell; Overlay for temporary content, Push when content should shrink, Permanent for long-lived navigation. Put panel content in `SetPanel` and the main content in `SetContent`.
###block_green_end

###block_orange_start

###block_red_start
**Pitfall**

- `SetContent` is the main content (covered/yielded by the drawer); `SetPanel` is the drawer panel. Putting panel content in `SetContent` skips the panel background, padding, rounded corners and shadow.
- `SetPanelSize` is the **outer** panel size; the default 16 px padding is subtracted from the panel content (e.g. outer `200` leaves `168` for content). Increase `SetPanelSize` or reduce `SetPanelPadding` when the panel needs more room.
- `Drawer` is a layout control and covers only its own arranged rect (the root layout or one `GridLayout` cell), **not** the window title bar/menu bar. Put it at the outermost level of the area you want to dim.
- `Open()` sets the target state and raises `OpenChanged` immediately; `Opened`/`Closed` fire only after the animation ends. `IsOpen()` returns the target state, not the current progress; use `IsAnimating()` / `GetOpenProgress()` during a transition.
- `Permanent` forces open, progress 1, no animation/scrim; `Close()` / `SetOpen(false)` are ignored. Switching back to Overlay/Push **does not auto-close**; call `Close()` explicitly.
- the scrim exists only in Overlay; `SetDismissOnScrimClick` / `ScrimClicked` work only with `SetModal(true)` and progress > 0. With `SetModal(false)`, clicks reach the content and `ScrimClicked` never fires.
- `SetScrimOpacity(0)` makes the scrim visually transparent but keeps modal hit-testing (clicks are still blocked); use `SetModal(false)` for click-through.
- `SetContentBorder` is drawn only in Overlay; Push/Permanent have no content border. The inner layers of `SetPanelShadow` are covered by the opaque panel background; only the outer shadow remains, and the border is painted last.
- Esc handling and `SetFocusOnOpen` require the `Drawer` to be attached to a `Window`; before attach, no Esc handler is registered and focus is not applied.
###block_red_end

- **`Version`**: `v1.25.0`.

---

# TabView

###block_green_start
**Recommended**

- Add pages with AddTab; theme providers own tab fills, indicators and corners.
###block_green_end

###block_orange_start
**Warning**

- On tab switch/close release device resources for content host and child controls, not only the root brush.
###block_orange_end

```cpp
struct Tab { std::shared_ptr<Label> label; std::shared_ptr<Page> page; bool closable; ... };
ZSignal<int> SelectionChanged;   ZSignal<int> TabCloseRequested;
int  AddTab(const std::wstring&, std::shared_ptr<UIElement> content=nullptr, bool closable=false, int id=-1);
int  AddTab(std::shared_ptr<Label>, ...);  int FindTabById(int) const;  int GetTabId(int) const;  bool RemoveTabById(int);
void InsertTab(int, ...);  void RemoveTab(int);  void ClearTabs();
void SetTabTitle(int, const std::wstring&);  void SetTabLabel(int, std::shared_ptr<Label>);  void SetTabContent(int, ...);
void SetSelectedIndex(int);  int GetSelectedIndex() const;
void SetTransitionDirection(PageHost::TransitionDirection);  void SetAutoTransitionDirection(bool);
```

###block_red_start
**Pitfall**

- content is hosted by an internal `PageHost`; `AddTab` auto-selects the first tab and raises `SelectionChanged`.
- `SetSelectedIndex`/switching is **asynchronous** (settles after the transition); `GetSelectedContent()`/index may be stale during it.
###block_red_end

- **`Version`**: `v1.11.0`; Label-based titles + `SetTabLabel` `v1.13.0`; locking `v1.15.0`.

---

# MenuItem

###block_green_start
**Recommended**

- Use the supplied normal/check/radio/submenu/row factories and put actions in Clicked or menu callbacks.
###block_green_end

###block_orange_start
**Warning**

- Callbacks can open modal dialogs; dispatch is queued so code never re-enters a Menu while it is being destroyed.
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
**Recommended**

- Build a short-lived Menu with AddItem/AddCheckItem/AddSubmenu, then hand it to a Button, context menu or `ShowAt`.
- A `StatusBar`'s default `SurfaceAlt` fill is multiplied by the active large-surface `SurfaceOpacity` (Fluent default 0.40), so the Acrylic / Mica backdrop remains visible. A custom Provider should not make the status bar fully transparent with `None`; override `Surface.Opacity` when a lighter or stronger tint is required.
###block_green_end

###block_orange_start
**Warning**

- Menus are temporary top-level objects; do not synchronously walk a closed menu from its own callback.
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
std::function<void()> onClosed;   // fired after the popup closes
void ShowAt(int screenX, int screenY);   void ShowAtCursor();   // standalone popup (tray / right-click)
```
- `AddRow` creates a horizontal row (`Type::Row`); children keep independent icon/text/enabled/danger/shortcut/submenu state. Each cell has its own hover area; the Row itself is not a clickable command.
- `MenuRowLayout::IconTop` puts the icon above centered text; `ContentFit` measures content before distributing width, while `Equal` divides the row evenly. Insert a vertical divider inside a Row with `Menu::MakeSeparator()`.
- `MenuItem::icon` is an independent `UIElement`; `SetGlyphIcon` / `SetImageIcon` create their own `Label`. Do not reuse one visual element across menu items.
- Menu callbacks are still deferred to the UI frame; a Row child callback fires exactly once.
- `AddCheckItemCb` / `AddCheckItemRadio` observe the menu item through a weak reference; if the item is deleted before the callback runs, the old callback expires and never accesses the destroyed object.

###block_red_start
**Pitfall**

- item callbacks are deferred via `PostToUIThread` (they often open modal dialogs; closing the menu on the current WndProc stack would cause UAF).
###block_red_end

---

# MenuWindowBase / MenuWindow

###block_green_start
**Recommended**

- Build a short-lived Menu with AddItem/AddCheckItem/AddSubmenu, then hand it to a Button, context menu or `ShowAt`.
###block_green_end

###block_orange_start
**Warning**

- Menus are temporary top-level objects; do not synchronously walk a closed menu from its own callback.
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
- Popups use `WS_EX_NOACTIVATE|TOOLWINDOW|TOPMOST`, no DWM frame, return `MA_NOACTIVATE` so they never steal focus.
- An unconstrained menu measures every label, bold default item and shortcut column at full width instead of collapsing readable text to ellipses.

###block_red_start
**Pitfall**

- `CloseAll()` destroys HWNDs only; the object `shared_ptr`/`unique_ptr` destructs outside the message handler.
###block_red_end

---

# MenuBar / StatusBar (v1.19.2)

###block_green_start
**Recommended**

- Build a short-lived Menu with AddItem/AddCheckItem/AddSubmenu, then hand it to a Button, context menu or `ShowAt`.
###block_green_end

###block_orange_start
**Warning**

- Menus are temporary top-level objects; do not synchronously walk a closed menu from its own callback.
###block_orange_end

```cpp
class MenuBar : public UIElement {
    int AddMenu(const std::wstring& title, std::shared_ptr<Menu> menu = nullptr);   // auto-created if omitted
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
- `MenuBar` opens the entry's `Menu` on click (reusing the menu popup); hovering only highlights, it does **not** auto-expand; the open entry stays "pressed" until the menu closes.
- Attach to a window with `Window::SetMenuBar` / `SetStatusBar` (see "Custom title bar").
- **`Version`**: `v2.5.0` puts Fluent `SurfaceAlt × Opacity × SurfaceOpacity` into the actual `StatusBar::Draw()` paint multiplier, verified by an offscreen WIC pixel regression as neither opaque white nor fully transparent.

###block_orange_start

---

# MessageBox / FastButton

###block_green_start
**Recommended**

- Always pass an owner window so centring, taskbar grouping and focus restoration follow the modal contract.
###block_green_end

###block_orange_start
**Warning**

- The caller's mouse capture is released before the modal loop, so the very first click cannot pass through or get lost.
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
- Enter = leftmost; ESC = Cancel/Close (else leftmost).

###block_red_start
**Pitfall**

- `ZufyUIWindowTool.h` `#undef`s the Win32 `MessageBox` macro — call `MessageBoxW/A` for Win32.
- `blocking=true` runs the modal loop **inside the constructor**; after `SetUserContent` there are no preset buttons, so you must `EndDialog`.
###block_red_end

---

# Data views

```cpp
struct ViewLabelData { std::wstring text; std::vector<LabelRun> runs; Icon icon = Icon::None; float iconSize = 0; Color iconColor, textColor; };
struct AsyncLabelBatch { int first = 0; std::vector<ViewLabelData> rows; };
struct AsyncCellBatch { int first = 0; int cols = 0; std::vector<std::vector<ViewLabelData>> rows; };
using AsyncLabelFetcher = std::function<AsyncLabelBatch(int, int, AsyncCancelToken, AsyncProgress)>;
using AsyncCellFetcher = std::function<AsyncCellBatch(int, int, AsyncCancelToken, AsyncProgress)>;
```


###block_red_start
**Pitfall-heavy chapter**

- Since **v1.15.0** all three views are **viewport-virtualized + Label-pooled**.
- There are **two coordinate systems** — **source row index** (stable; legacy APIs/signals) and **visible order** (post hide/filter/sort). **Mixing them is the #1 bug source.**
- In virtual mode rows have no persistent `Label`; `SetTextFast` is the pool rebind path.
###block_red_end

---

# ListView

###block_green_start
**Recommended**

- Prefer `SetItemProvider` for large sets; bind item metadata to project objects instead of unstable indices.
###block_green_end

###block_orange_start
**Warning**

- When render-thread mode is enabled, sort/add/remove/swap operations must serialize with RenderGuard.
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
// virtualization (v1.15.0)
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
// check / per-item metadata
void SetCheckable(bool);  void SetItemChecked(int src,bool);  std::vector<int> GetCheckedIndices() const;
void SetItemDisabled(int src,bool=true);  void SetItemTextColor(int src,Color);  void SetItemToolTip(int src,const std::wstring&);
void SelectAll();  void ClearSelection();  void ClearMultiSelection();
std::vector<int> GetSelectedIndices() const;  std::vector<bool> GetSelectionStates() const;  bool IsIndexSelected(int) const;
```

###block_red_start
**Pitfall**

- `SortItems()` rearranges `items_` and **clears multi-selection/checks**; `SortView` only changes **visible order**.
- pooled text uses `SetTextFast`, and the container must re-measure on width change (`v1.18.0` adds `poolW_` to re-measure on width change, fixing stale ellipsis).
- `SetFilter` / `SetViewComparator` store the `std::function` **inside the control**; captures by reference can dangle. In virtual mode the comparator calls `GetItemText` for every comparison — snapshot text first for large tables to avoid repeated hash lookups.
- `SetItemHeight`, `SetRowHeight`, `SetItemHeightAt`, `SetRowHeightAt` and `SetNodeRowHeight` all clamp to ≥1; use the corresponding `Auto*` API for content sizing instead of passing 0.
- `ListView` button mode paints normal, hover and selected rows as inset rounded rectangles, and the Y-axis indicator eases between row centres.
###block_red_end

- **`Version`**: `BeginUpdate` `v1.9.6`; coords `v1.10.0`; virtualization/hide/filter/visible order `v1.15.0`.

---

# ListView arbitrary content (v2.3.0)

Each ListView row can host any unparented `UIElement` in addition to the normal text `Label`. Button mode, rounded hover/selection backgrounds, the indicator and the built-in checkbox remain owned by ListView; custom content is arranged inside the button's real inner content rect.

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
**Recommended**

- Use `AddItemContent` / `SetItemContent` for fixed rows; use `SetItemContentProvider` for large lists so content is created only when a row first becomes visible.
- Interactive children such as buttons, inputs and checkboxes should implement `IsFocusable()` (or override `IsPointerInteractive()`); interactive clicks are consumed by the child, while clicking empty space in the row still selects the row.
- The caller owns data refreshes: after provider content changes call `NotifyChanged(first, count)`, or `NotifyReset()` for a full reload.
###block_green_end

###block_orange_start
**Warning**

- One `UIElement` cannot be bound to multiple rows; call `ClearItemContent` or replace the old row before reusing it.
- `MoveItem` / swaps / sorting move row content together with normal text; `RemoveItem` / `Clear` detach custom content but never destroy a `shared_ptr` still held by the caller.
- Virtual provider content is cached and owned by ListView; `NotifyChanged` invalidates that range and detaches it, recreating content through the provider when it becomes visible again.
###block_orange_end

- **`Version`**: `v2.3.0` adds arbitrary content, lazy providers, unified button-mode content bounds and interactive routing.

---

# ListView auto row height and async failure (v2.3.7)

ListView supports fixed row height, per-source-row manual overrides and content-based auto measurement at the current width. Auto mode honors manual overrides; newly entering rows are measured lazily and compensated against the first visible row as a scroll anchor. Auto column/row caches never change their sample set because scrolling changed.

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
**Recommended**

- Enable `SetAutoItemHeight(true)` for rich-content rows or wrapping labels, then use `SetAutoItemHeightLimits` and `SetAutoItemHeightPadding` to bound height and vertical inset.
- When an async provider throws, supply explicit loading/failed text with `SetAsyncPlaceholder`, subscribe to `AsyncLoadFailed` or read `GetAsyncLoadError()`, and call `RetryAsyncLoad()` only from an explicit user action/backoff.
###block_green_end

###block_orange_start
**Warning**

- Previously loaded rows remain displayable after a failure; failure never enters an unbounded automatic retry loop. `RetryAsyncLoad()` returns `true` only in the failed state and schedules missing ranges again.
- Manual `SetItemHeightAt` / `SetAutoItemHeight(false)` changes the row-height policy. After content size changes call `NotifyChanged` or `RecalculateItemHeights`; do not rely on scrolling to trigger a hidden full re-measure.
- Async label/row batches must return exactly the requested `first` index and row count; a contract mismatch enters the failed state, emits `AsyncLoadFailed`, never writes bad rows into cache and never retries automatically.
###block_orange_end

- **`Version`**: `v2.3.7` adds per-source-row height overrides, auto item height and limits, async placeholders/failure state and retry queries.

---

# TableView

###block_green_start
**Recommended**

- Columns, rows and cells come from source/provider APIs; invalidate caches when widths or visibility change.
###block_green_end

###block_orange_start
**Warning**

- Rich cells and plain-text cells are separate paths; remap row/column metadata after sorting or deleting columns.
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
void SetHeaderLabel(int,const std::wstring&);  void SetColumnWidth(int,float);   // min 40
void SetColumnAlignment(int, TextHAlign);   void SetRowHeight(float);  void SetRowHeightAt(int,float);
void SetColumnVisible(int,bool);
void SetStretchLastColumn(bool);  bool GetStretchLastColumn() const;   // default true
// virtualization (v1.15.0; all by source row): SetItemHidden/SetFilter/SetViewComparator/SortView/VisibleCount/SourceOfVisible/VisibleOfSource
// selection / check / metadata
void SetSelectionMode(SelectionMode);  void SetCurrentCell(int,int);  void SelectRow/Column(int);
void SelectRowNoScroll(int);  void SetCurrentCellNoScroll(int,int);
struct CellHit { int row = -1, col = -1; explicit operator bool() const; };
CellHit HitTestCellAt(float x,float y);  float GetScrollOffsetY() const; void SetScrollOffsetY(float);
void SelectAll();  void ClearSelection();  std::vector<std::pair<int,int>> GetSelectedCells() const;  std::vector<int> GetSelectedRows() const;
void SetCheckable(bool);  void SetRowChecked(int,bool);  void SetRowDisabled(int,bool);
void SetCellTextColor(int,int,Color);   void SetCellToolTip(int,int,const std::wstring&);
void SetColumnComparator(int, std::function<bool(const std::wstring&,const std::wstring&)>);  void SortByColumn(int,bool=true);
```

`HitTestCellAt` uses the same header, scrollbar and row metrics as mouse routing. `SelectRowNoScroll` / `SetCurrentCellNoScroll` restore a selection identity without moving the viewport; `GetScrollOffsetY` / `SetScrollOffsetY` expose the current scroll position.

`SetStretchLastColumn(true)` (default) gives spare viewport width to the last visible column when the total visible column width is narrower than the viewport; `SetStretchLastColumn(false)` restores fixed widths. The stretch affects display width and hit geometry only: `GetColumnWidth` still returns the configured or auto-measured width, scroll ranges use the unstretched total, and hiding the last column transfers the remaining width to the previous visible column. `DataGrid` inherits the same policy.

###block_red_start
**Pitfall**

- default `Cell` selection; row/cell metadata **remaps** with insert/remove/sort; hidden columns don't hit-test.
- `SetRowHeight` and `SetRowHeightAt` both clamp to ≥1; enable `SetAutoRowHeight(true)` explicitly instead of passing 0.
- Auto column width samples the first 128 rows in current view order by default; scrolling does not change the sample set. Use `SetAutoColumnWidthSampleRows(0)` to scan every row.
###block_red_end

---

# TableView arbitrary content, auto sizing and async failure (v2.3.7)

Any `UIElement` can be hosted in a cell. Auto column width, auto row height, async failure state and retry are explicit APIs; provider content is bound on demand inside the visible area and detached from its parent when invalidated.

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
**Recommended**

- Interactive controls inside cells consume their own clicks; empty cell space still follows table row/cell hit rules. Use `SetCellContentProvider` for large tables instead of creating every cell up front.
- Auto column width uses a stable sample set (first 128 rows by default). If a column can exceed that window, configure `SetAutoColumnWidthSampleRows(n)` at startup or pass `0` to scan all rows; scrolling never changes the measured width.
- On async cell failure show the failed placeholder while retaining the last successful cache, subscribe to `AsyncLoadFailed`, read `GetAsyncLoadError()`, then explicitly call `RetryAsyncLoad()` / `RetryCells()`.
###block_green_end

###block_orange_start
**Warning**

- One `UIElement` cannot be bound to multiple cells; replacing content detaches the old parent but never destroys a `shared_ptr` still held by the caller.
- `SetColumnWidth` is a per-column manual override; only `ClearColumnWidth` returns that column to auto width. Manual row-height overrides take precedence over auto row height.
- TableView has no `NotifyChanged` / `NotifyReset`; after provider data changes call `RefreshCells()`, and refresh auto metrics explicitly with `RecalculateColumnWidths()` / `RecalculateRowHeights()`. Scrolling or repeated selection inside the view never invokes the provider again.
- Async cell batches must match the requested `first`, total `cols`, row count and per-row width exactly; a mismatch enters the failed state and emits `AsyncLoadFailed`, never writes into another row/column and never retries forever automatically.
###block_orange_end

- **`Version`**: `v2.3.7` adds arbitrary cell content, auto column/row sizing, stable sampling, async failure state and retry.

---

# TreeNode (plain struct)

```cpp
enum class CheckState { Unchecked, PartiallyChecked, Checked };
std::vector<std::shared_ptr<Label>> columns;   // one real Label per column; col0 = node text
std::weak_ptr<TreeNode> parent;                // weak! use .lock()
std::vector<std::shared_ptr<TreeNode>> children;
bool expanded;  int depth;  void* userData;
bool hasChildren;  bool hasChildrenHinted;
std::wstring icon;  bool checkable;  CheckState checkState;  bool selected;  bool enabled;
std::wstring tooltip;   Color bgColor = Color(0,0,0,0);   // row background, v1.17.0
```

###block_red_start
**Pitfall**

- `parent` is `weak_ptr`; row background is the **`node->bgColor`** field (**no** `SetNodeBackgroundColor`).
###block_red_end

- **`Version`**: `bgColor` `v1.17.0`.

---

# TreeView

###block_green_start
**Recommended**

- Normal mode keeps hierarchy/header support; NavigationView uses single-column button mode with theme-owned row backgrounds.
###block_green_end

###block_orange_start
**Warning**

- Indicator height ratio is global: same-level moves ease on Y; cross-level moves settle Y then enter/ease-out on X.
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
void BeginUpdate();  void EndUpdate();                       // v1.15.0: defer BuildVisibleList (avoids O(N^2))
void SetLazyLoader(std::function<void(std::shared_ptr<TreeNode>)>);   // called before expanding a node
void SetNodeText(node,int col,const std::wstring&);   void SetNodeTooltip(node, ...);   void SetNodeIcon(node, ...);   void SetNodeHasChildren(node, bool);
void ExpandNode(node,bool);  void ExpandAll();  void CollapseAll();  void ExpandToDepth(int);
void SetExpandAnimationDuration(float seconds);  float GetExpandAnimationDuration() const;
float GetNodeExpandProgress(node) const;  bool HasActiveExpandAnimation() const;
void SetDefaultExpandDepth(int);                             // affects only future inserts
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
**Pitfall**

- `Search` keeps a hit node **plus its ancestor chain**; `SetDefaultExpandDepth` affects only **future** inserts; `CheckMode::Linked` auto-computes `PartiallyChecked`.
- `GetVisibleNodeAt` indexes the **visible list rebuilt after the latest update**, not the source/tree order.
- `MoveNode` refuses to move a node into its own descendant (returns `false` and leaves the tree unchanged); ignoring the return value makes the move look successful.
- Node expansion/collapse uses a 0.18-second continuous, reversible animation by default: the subtree grows through its real height, child rows are revealed by ancestor clipping, and the chevron rotates with progress. Set the duration to 0 for immediate state changes.
- `SetButtonMode(true)` targets navigation: it forces one column, hides the header and grid, makes the root surface transparent without an outer border, disables marquee selection by default, and paints each normal, hover and selected row as an explicitly inset rounded button; `SetButtonSpacing` / `SetButtonCornerRadius` control spacing and corners.
- In button mode the rounded background covers the full row, including disclosure glyph, text and rounded indicator; the indicator's left edge aligns with the button's visible left edge. `NavigationView` starts with child pages collapsed and writes `ExpandChanged` back to its model, so rebuilding the visible list does not re-expand every page.
- The regular TreeView indicator is drawn independently of rows and uses two transitions: when old and new nodes have the same depth (or in button mode), X stays fixed and only Y eases like ListView; across depths, Y snaps to the target row while X holds briefly, then moves at a steady rate and decelerates smoothly into the target indentation. Vertical height keeps the same `IndicatorHeightRatio` convention as ListView and the rest of the library.
###block_red_end

- **`Version`**: `BeginUpdate`/`SetNodeText`/tooltip + concurrency `v1.15.0`; first-column ellipsis fix `v1.16.0`; `Get/SetScrollOffsetY` + `ScrollToNode` + `bgColor` `v1.17.0`; `SetStretchLastColumn` last-column fill `v1.27.2`.
- **v1.27.2 column fill**: `SetStretchLastColumn(true)` (default) gives the remaining width to the last column when total content is narrower than the viewport, preventing single-column Chinese labels from being truncated to `...` by the 40px minimum width; `SetStretchLastColumn(false)` restores fixed widths.

---

# TreeView arbitrary content, auto sizing and async failure (v2.3.7)

TreeView can host any `UIElement` in a node column, measure column width and node row height automatically, and expose separate failure text/state/retry paths for async node labels and on-demand child loading.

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
**Recommended**

- For switches, buttons or composite layouts hosted in tree cells, keep a stable node identity for provider content; provider cache entries outside the virtual viewport are pruned and recreated on demand when scrolled back.
- Auto row height handles wrapped multilingual labels and custom content. Auto column width samples only the first 128 rows in current view order by default; `SetAutoColumnWidthSampleRows(0)` scans all rows, and scrolling never triggers hidden resampling.
- For on-demand child loading, use `IsNodeLoading` / `IsNodeLoadFailed` and call `RetryAsyncNodeLoad(node)` for that node. For async node labels use `AsyncLoadFailed` / `HasAsyncLoadFailed` / `RetryAsyncLoad`.
###block_green_end

###block_orange_start
**Warning**

- One element passed to `SetNodeContent` can belong to only one node column; replacement, clearing, virtual-cache collapse and reset detach the old parent without destroying the caller's `shared_ptr`.
- Manual `SetColumnWidth` / `SetNodeRowHeight` overrides automatic measurement for that column or node; `ClearColumnWidth` / `ClearNodeRowHeight` restore auto policy. Resizes of already-bound visible content are re-measured from cached controls on the next layout pass; other data/content changes still require explicit recalculation instead of relying on scrolling.
- `RetryAsyncLoad()` retries only batched node labels; retry a failed individual child load with `RetryAsyncNodeLoad(node)`. Failures never retry forever automatically.
- Node-label batches must match the requested `first`, `cols`, row count and per-row width exactly; otherwise they enter the failed state and emit `AsyncLoadFailed` instead of binding wrong data to other nodes.
###block_orange_end

- **`Version`**: `v2.3.7` adds arbitrary TreeView node content, auto column/row sizing, stable sampling, per-node async loading failure state and retry.

---

# Data-control Flyout editing (v2.3.0)

ListView, TableView, DataGrid and TreeView use an **independent Flyout** for user editing instead of embedding an editor inside a cell. Double-click, F2 or configured Enter opens the Flyout anchored to the target row/cell/node. The library never mutates caller data; the commit callback writes it back.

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
**Recommended**

- Built-in `Text / Number / Choice / Boolean` editors provide a consistent Flyout panel with an error label and Cancel / Apply buttons. Labels default to English; applications can call `DataEditController::SetLanguage(DataEditController::Lang::Chinese)` for Chinese titles including Edit value / Edit item, Enabled, Cancel and Apply. The same language state also covers TreeView's default first header, DataGrid validation/commit errors and async-load fallback errors. When only the body matters, use `SetEditorFactory`.
- The factory's `content` is a completely caller-controlled `UIElement` (buttons, layouts, inputs, previews). Drive the session through `actions.commit()` / `actions.cancel()` / `actions.setError()`; provide `readValue`, or use `allowEmptyRead` with custom commit logic.
- To customize Flyout placement, alignment, size, arrow, shadow, dragging, Pin or background, use `SetEditorFlyout`; it receives the real `Flyout&` before every open.
###block_green_end

###block_orange_start
**Warning**

- The `content` returned by `DataEditorFactory` must be newly created and have no parent/window; the library adopts it as Flyout content and releases it on close.
- If `DataEditValidator` / `DataEditCommitter` returns `DataEditResult::Reject(message)`, the Flyout stays open and shows the error; only acceptance closes it and fires `EditCommitted`.
- Esc, outside click or `CancelEdit()` cancels and fires `EditCanceled` without calling the committer. Scrolling ordinary List/Table views cancels editing; DataGrid structural/source changes also cancel it.
- `DataGrid::SetEditor(sourceColumn, GridEditor::...)`, `EditCell`, `Undo` and `Redo` remain compatible; DataGrid continues to own its edit history.
###block_orange_end

- **`Version`**: `v2.3.0` adds Flyout editing, custom-content factories and Flyout configuration callbacks; `v2.4.2` adds baseline language switching through `DataEditController::SetLanguage()`; `v2.5.0` extends the same language state to list edit titles, TreeView's default first header, DataGrid validation/commit errors and async-load fallback errors.

---

# Charts

> Header `ZufyUICharts.h`. `ChartBase` centralizes plot geometry, "nice" ticks, category axis, grid, legend, palette, internal scrollbars, sticky axes, hover/hit, Ctrl-zoom, drag-pan, entrance animation; `BarChart`/`LineChart` implement only `DrawData`.

Minimal example:
```cpp
#include "ZufyUICharts.h"
auto chart = std::make_shared<BarChart>();
chart->AddSeries(L"Sales");
chart->AddCategory(L"Q1"); chart->AddCategory(L"Q2"); chart->AddCategory(L"Q3");
chart->SetSeriesValues(0, { 12.0, 30.0, 22.0 });
chart->SetWidth(420); chart->SetHeight(260);   // size comes from the chart itself — set it or give a layout weight
root->AddChild(chart);
```

---

# ChartBase

```cpp
enum class AText { Left, Center, Right };   enum class AVert { Top, Center };
struct Series { std::wstring name; std::vector<double> values; Color color; };
inline static std::vector<Color> DefaultPalette;   // 8 colors
ZSignal<int,int> PointClicked;    // (series, category)
ZSignal<int> CategoryClicked;     // (category)

// data
void AddCategory(const std::wstring&);
void AddSeries(const std::wstring& name, const std::vector<double>& v = {});
void SetValue(int s, int c, double);
void SetSeriesValues(int s, const std::vector<double>&);      // resets + replays entrance animation
void UpdateSeriesValues(int s, const std::vector<double>&);   // repaint only, no animation (live)
void ClearData();
int CategoryCount() const;   int SeriesCount() const;

// config
void SetPalette(const std::vector<Color>&);   void SetSeriesColor(int s, Color);
void SetValueAxisRange(double min, double max);   void SetValueAxisAutoRange();
void SetValueTickCount(int n);   void SetValueTickStep(double);
void SetValueFormat(int decimals, const std::wstring& prefix=L"", const std::wstring& suffix=L"");
void SetShowGrid(bool);  void SetShowVGrid(bool);  void SetShowLegend(bool);  void SetShowValues(bool);
void SetShowCategoryLabels(bool);  void SetLabelFont(const FontSpec&);   void SetColors(Color axis, Color grid, Color label);
void SetStickyAxes(bool);   // sticky axes (on by default)
void SetAnimationEnabled(bool);   void SetAnimationDuration(float);
void SetCategoryWidth(float);   void SetPlotHeight(float);   void SetFitPlotSize(bool);
void SetReferenceLine(double value, const std::wstring& label=L"", Color c=...);   void ClearReferenceLine();
void SetVReferenceLine(int category, const std::wstring& label=L"", Color c=...);  void ClearVReferenceLine();

// extension points
virtual void DrawData(ID2D1RenderTarget*) = 0;
virtual void ComputeValueRange(double& lo, double& hi);
virtual void UpdateHover(float,float);   virtual void OnDataClick(float,float);
virtual std::wstring HoveredText() const;
```

###block_red_start
**Pitfall**

- a custom `ChartBase` subclass **must call `InitScrollBars()`** (as BarChart/LineChart do) or the internal scrollbars stay null.
- for live data use `UpdateSeriesValues` (no animation replay), not `SetSeriesValues`.
- wheel = Ctrl-zoom (0.4..3) / Shift-horizontal scroll / else vertical; drag pans only after > 4 DIP.
- area-fill baseline is clamped into the visible axis range, so auto-ranged charts don't flood the plot with the bottom band. `LineChart` keeps this off by design.
###block_red_end

- **`Version`**: `SetFillWidth/Height(true)` fills the parent axis when the parent gives a constraint; with no constraint (`avail=FLT_MAX`) and no explicit size it **falls back to the default `420×260`** (since v1.19.4; no longer collapses to 0). Charts default to weight 0 — use `SetFillWidth/Height(true)` or a stretch weight to fill the layout.

---

# BarChart

###block_green_start
**Recommended**

- Populate series/data first, then configure value axis, grid, legend and labels; animation only affects visual progress.
###block_green_end

###block_orange_start
**Warning**

- Live value updates should not replay entry animation; set explicit min/max to prevent axis jumping.
###block_orange_end

```cpp
enum class Orientation { Vertical, Horizontal };   // Horizontal implemented v1.18.0
enum class StackMode { Grouped, Stacked, PercentStacked, Overlapped };
void SetOrientation(Orientation);  void SetStackMode(StackMode);
void SetBarGap(float);  void SetStackBarRatio(float);  void SetGroupGap(float);
void SetCornerRadius(float);  void SetBarOutline(float w, Color=...);
void SetBarColor(int s, int c, Color);  void SetSelectedCategory(int c);
```

---

# LineChart

###block_green_start
**Recommended**

- Combine series, markers, area fill and axes through explicit chart APIs; separate data updates from style updates.
###block_green_end

###block_orange_start
**Warning**

- Colours, markers and area alpha are explicit visual state; theme changes must not leave stale paint values inside Draw.
###block_orange_end

```cpp
enum class Marker { None, Circle, Square };
void SetLineWidth(float);  void SetSmooth(bool);  void SetDashed(bool);
void SetShowMarkers(bool);  void SetMarkerSize(float);  void SetMarker(Marker);
void SetAreaFill(bool on, float alpha=0.25f);
```

---

# PieChart (standalone UIElement)

###block_green_start
**Recommended**

- PieChart has zero default stretch weight; give it an explicit size or layout weight, then add slices.
###block_green_end

###block_orange_start
**Warning**

- Paint radius, hit radius and wheel zoom must share the same zoom value.
###block_orange_end

```cpp
enum class LabelMode { None, Percent, Value, LabelAndPercent };
ZSignal<int> SliceClicked;
void AddSlice(const std::wstring& label, double value, Color = auto);
void Clear();   int SliceCount() const;
void SetDonut(float ratio);   // 0=pie, 0.5=donut
void SetStartAngle(float deg);   void SetClockwise(bool);   void SetSliceGap(float deg);
void SetLabelMode(LabelMode);   void SetShowLegend(bool);   void SetPalette(...);
void SetZoom(float);   float GetZoom() const;   // v1.18.0: wheel zoom 0.4..4
bool OnMouseWheel(float,float) override;         // draw radius and hit-test share zoom_
void SetAnimationEnabled(bool);
```

###block_red_start
**Pitfall**

- `PieChart` default stretch weight is 0 — needs an explicit size or layout weight.
- labels use leader lines — on the right half, text is left-aligned just after the leader end; on the left half, right-aligned just before it.
###block_red_end

---

# Image / ImageManager / ImageDeviceCache

```cpp
class Image { int Width() const; int Height() const; bool IsNull() const; ... };
static std::shared_ptr<Image> Image::FromHBITMAP(HBITMAP, bool premultipliedAlpha = true);
class ImageDeviceCache { /* device bitmaps keyed by render target */ };
```

###block_red_start
**Pitfall**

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
- Same `id` re-`Add` becomes `NIM_MODIFY`; auto re-adds after Explorer restart.

###block_red_start
**Pitfall**

- with NOTIFYICON_VERSION_4 the right-click arrives as `WM_CONTEXTMENU` inside the callback and **double-click must be timed manually**. The custom callback message is `WM_APP+0x400`.
###block_red_end

- **`Version`**: `v1.16.0` fixed callback-message collision.

---

# System dialogs — FileDialog / ColorDialog (v1.16.0)

###block_green_start
**Recommended**

- Call the real Windows Shell file/colour dialogs and leave owner, filters, folder and multi-select policy to the caller.
###block_green_end

###block_orange_start
**Warning**

- Cancellation returns an empty optional, not an error; distinguish cancel, no selection and validation failure.
###block_orange_end

```cpp
struct FileFilter { std::wstring label; std::vector<std::wstring> patterns; };
struct FileDialogOptions {
    std::wstring title, initialDir, defaultFileName, defaultExtension;
    std::vector<FileFilter> filters; int filterIndex = 1;
    bool addAllFiles = true, pickFolders = false, multiSelect = false, save = false, forceFilesystem = true;
};
```
- Based on `IFileDialog`/`ChooseColor`; `forceFilesystem=true` forces a filesystem path.

---

# App registration — AppInfo / RegisterApp

###block_green_start
**Recommended**

- Register an AUMID only when taskbar identity or notification grouping requires it, with explicit app identity.
###block_green_end

###block_orange_start
**Warning**

- Registration writes per-user registry/icon cache; require the explicit authorization macro and clean up what you created.
###block_orange_end

```cpp
struct AppInfo { std::wstring displayName, aumid; std::shared_ptr<Image> icon; };
bool RegisterApp(const AppInfo&);    // or Application::Instance().RegisterApp(info)
```
- By default only sets the AUMID (zero file/registry side effects); defining `ZUFYUI_ALLOW_APP_REGISTRATION` writes `%LOCALAPPDATA%\ZufyUI\AppReg\...` and `HKCU\...\AppUserModelId` (so Win10/11 toasts show the app name/icon); auto-cleans on exit.

---

# Native window host — `HwndView` (v1.23.0)

> Header `ZufyUIHwndView.h` (auto-included at the end of `ZufyUIWindowTool.h`). Embeds a WebView2 HWND controller, camera/capture window, third-party native control, or an out-of-process window into the ZufyUI layout.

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

- Implementation: creates a **normal Win32 top-level owned popup** as the host; `SetContentHwnd` re-parents the external HWND as its `WS_CHILD` (cross-thread/cross-process allowed) and shows it explicitly. Moving/resizing the host moves the child natively; the host client clips it, plus `SetWindowRgn` (element rect ∩ window client ∩ every ancestor `GetClipRect`, incl. the `ScrollViewer` viewport).
- **`v2.3.5` lifetime and sizing fix**: before re-parenting, `SetContentHwnd` strips top-level `WS_POPUP / WS_CAPTION / WS_THICKFRAME / WS_MINIMIZEBOX / WS_MAXIMIZEBOX / WS_SYSMENU` chrome and immediately sizes the external HWND to the current host client rect. Detaching from a window unregisters the overlay sync callback; destruction closes owned content and cleans up the host. The `WebView` adapter in `ZufyUIProfessional.h` also exposes `Close()` / `IsAttached()` and closes its Controller in the destructor.
- **`Cross-process risk`**: cross-process `SetParent` is technically legal but not recommended: it couples the input queues (one stuck process can freeze the other), blocks some window messages, can be intermittently unstable, and the target process may not know its window was re-parented. **Prefer same-process**; use cross-process only as a last resort.
- **`Convention`**: for "content goes into composition, no airspace" (web/video) use `CreateExternalVisual` below / WebView2 `CompositionController`.

###block_red_start
**Pitfall**

- the main window is `WS_EX_NOREDIRECTIONBITMAP + DComp`, so **child HWNDs are not composited**; do not use a normal child control. `HwndView` is an **airspace overlay** — always above the window content; in-window dropdowns/tooltips cannot cover it (menus are separate top-level windows and are unaffected).
###block_red_end

---

# External visual attachment — `Window::CreateExternalVisual` (v1.23.0)

For WebView2 CompositionController, video/capture, or anything that **renders into DComp**.

```cpp
IUnknown* Window::CreateExternalVisual();
void Window::SetExternalVisualBounds(IUnknown* visual, float x, float y, float w, float h);
void Window::RemoveExternalVisual(IUnknown* visual);
int  Window::AddOverlaySync(std::function<void()>);
void Window::RemoveOverlaySync(int id);
void Window::SyncOverlays();
```

- Returns a WinRT `ContainerVisual` (inserted at the top of the root visual) to pass to `controller->put_RootVisualTarget(visual)`; set its position/size in `Arrange` via `SetExternalVisualBounds` (DIP, converted to physical pixels internally).
- `AddOverlaySync/RemoveOverlaySync/SyncOverlays` let external-window hosts (e.g. `HwndView`) register a sync callback; usually not called directly.

###block_red_start
**Pitfall**

- on device loss/rebuild the visual tree is recreated → listen to `Window::DeviceLost`, call `CreateExternalVisual` again and re-attach.
###block_red_end

---

# Drag & Drop

###block_green_start
**Recommended**

- Prefer element-level `SetDropTargetEnabled`/Drag signals; images can be drag sources and Expander exposes content/expanded APIs.
###block_green_end

###block_orange_start
**Warning**

- Every drag update rechecks visibility, enabled/read-only state and lifetime; hiding or destroying a target cancels the effect.
###block_orange_end

###block_red_start
**Error**

- Never reintroduce `IDragSourceHelper::InitializeFromWindow`; Shell can call `GlobalFree` on an error path and crash.
###block_red_end

> Drag & drop comes from `ZufyUIDragDrop.h` (already included at the end of `ZufyUI.h`). In-app default is MOVE, cross-app is COPY.

- Same-control text drag: the source deletes the original selection first, then inserts at the drop point (with left-shift fix); the target detects the private `ZufyUI.TextSource` format and skips the duplicate insert.
- `DragData` reads HGLOBAL payloads with `GlobalSize` bounds and never assumes termination: text missing `L'\0'` inside the buffer, an empty or malformed file list, or a format/storage mismatch yields an empty result; `GetFormatData` clears its output first.
- `DragDataBuilder` ignores text containing embedded NUL, empty file lists, path lists containing empty/NUL paths, and invalid custom format names; with no valid payload, `Window::BeginDrag` returns `DROPEFFECT_NONE`.
- Drop routing rechecks effective enabled state, visibility, read-only state, and object lifetime on every drag update; hiding, disabling, or destroying the target from a callback sends leave and cancels the effect. `IDataObject::SetData(..., fRelease=TRUE)` also releases `STGMEDIUM` on unsupported-format, storage-mismatch, and error paths.

###block_red_start
**Pitfall**

- `DragEventArgs.x/y` are **element-relative DIP** (not screen pixels).
- Drag routing never retains a raw target across callbacks; when a target/window is destroyed during `DragEnter`, `DragOver`, `DragLeave`, or `Drop`, its old hover and data object are cleared immediately. `BeginDrag` records the performed effect in an independent receipt, so destroying the source window during `DoDragDrop` never dereferences the dead window after the message loop returns.
- `Expander` drives its expanded height through `Measure`; it no longer writes the user-visible `height_`. The parent layout still shrinks/grows with the animation.
- The content is measured once even while initially collapsed; while expanded it always stays in `childrenView_`, so collapse/re-expand no longer loses the content.
- Content clipping keeps at least a 4 px bleed (plus the content's own bleed), so ComboBox borders/shadows/focus rings are not cut off.
###block_red_end

- **`Version`**: collapse/expand uses the same **smoothstep easing** as page transitions; the arrow **rotates** with that easing (collapsed points down → expanded points up). `v1.26.0` fixes first-expand measurement, lost content after collapse/re-expand, and content clipping.
- **`Version`**: the header **highlights** on hover (rounded); the `ComboBox` dropdown arrow is likewise a chevron that **rotates** with expansion.
- Image display uses `Label`: `SetImage` + `SetImageFit(true)` (scale to fully visible) + `SetDragSource` (drag-out).
- **`Version`**: whole-window receive — `Window::SetDropTargetEnabled(true)` + window-level `DragEnter/DragOver/DragLeave/Drop` (`x/y` = client-area DIP).
- **`Version`**: `Expander::SetIcon(Icon, size)` adds a leading icon; `TextEdit` undo/redo uses the standard scheme (both restore the selection and cursor of that point).

---

# Expander

###block_green_start
**Recommended**

- Supply collapsible content with `SetContent`, control state with `SetExpanded/Toggle`, and observe `ExpandedChanged`; `SetIcon` adds the title icon.
###block_green_end

```cpp
// ---- Expander: collapsible card ----
class Expander : public UIElement {
    Expander(const std::wstring& title = L"", const std::wstring& subtitle = L"");
    void SetTitle/SetSubtitle(const std::wstring&);   void SetContent(std::shared_ptr<UIElement>);
    std::shared_ptr<UIElement> GetContent() const;
    void SetExpanded(bool);   bool IsExpanded() const;   void Toggle();
    void SetIcon(Icon, float size = 22.0f);   // leading icon (None = none)
    ZSignal<bool> ExpandedChanged;
};

```

---

# SettingsList

###block_green_start
**Recommended**

- Give each row an icon, title, subtitle and click callback through `AddRow`; pass a stable id when needed and observe `RowClicked`.
###block_green_end

```cpp
// ---- SettingsList: settings row list ----
class SettingsList : public UIElement {
    void AddRow(Icon, const std::wstring& text, const std::wstring& subtitle, std::function<void()> onClick, const std::wstring& id = {});
    ZSignal<int> RowClicked;
};
```

---

# Theme system

###block_green_start
**Recommended**

- Prefer semantic ThemeRoles and keep large surfaces around 40% opacity so the window Acrylic/Mica can show through.
###block_green_end

###block_orange_start
**Warning**

- Calling any `Set*Color` locks that control against future theme changes; leave colours unset when theme switching is required.
###block_orange_end

###block_red_start
**Error**

- `Backdrop` is the window base colour; once tinted explicitly the theme will not restore it for you.
###block_red_end

```cpp
// semantic color roles (look colors up by ROLE, not by control)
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

// app level
void ThemeManager::SetAppTheme(const Theme&);   void ThemeManager::SetLight/DarkAppTheme();
Theme& ThemeManager::AppTheme();   bool ThemeManager::IsDark();
void ThemeManager::SetSurfaceOpacity(float);   float ThemeManager::GetSurfaceOpacity();
// follow system (registry AppsUseLightTheme + DWM AccentColor; auto re-resolve on WM_SETTINGCHANGE etc.)
void ThemeManager::SetFollowSystem(bool);   bool ThemeManager::IsFollowingSystem();
bool ThemeManager::SystemPrefersDark();   Color ThemeManager::SystemAccent();   Theme ThemeManager::SystemTheme();
// test hook: emulate the system theme (bypass the registry)
void ThemeManager::DebugForceSystemTheme(bool enable, bool dark, bool highContrast);
// color remap: any hard-coded color → theme color (exact table; passthrough + keeps alpha on miss)
void ThemeManager::SetColorMap(std::unordered_map<uint32_t, Color>);   Color ThemeManager::Map(Color);
// Hook registration: returns a RAII HookHandle (auto-disconnect on destruction); own fixed hooks use RegisterHookPermanent.
HookHandle ThemeManager::RegisterHook(std::function<void(const Theme&)>);
HookHandle ThemeManager::RegisterSubtreeApplier(std::function<void(UIElement*, const Theme&)>);
// debug: theme name + each Role as AARRGGBB (debug channel cmd 23 GetTheme)
std::wstring ThemeManager::Dump();

// window level
void Window::SetTheme(const Theme&);   const Theme& Window::GetTheme();
void Window::SetUseAppTheme(bool = true);   bool Window::IsUsingAppTheme();   void Window::RefreshTheme();
ZSignal<Window*> UIZSignals::ThemeChanged;   // nullptr = app-wide
ZSignal<Window*> UIZSignals::ThemeReapply;   // re-apply to visible subtree after page/tab switch
```
- Color priority: **explicit instance color > window theme > app theme**. Once a control's `Set*Color` is called explicitly it is flagged "user-colored" and the theme **no longer overrides it**; all other controls follow the theme.
- `Theme::surfaceOpacity` defaults to `0.40` for large surfaces (Card, List/Table/Tree, Tab content, Expander, Drawer), allowing the window Acrylic/Mica through; High Contrast defaults to `1.0`. Adjust globally with `ThemeManager::SetSurfaceOpacity()` or per element with `SetSurfaceOpacity()` / `StyleTokens::SurfaceOpacity`.

###block_red_start
**Pitfall**

- `Backdrop` is the **window/background base color** (white in light, black in dark); after an explicit `SetBackdrop/SetBackgroundColor` tint, the theme no longer changes it.
###block_red_end

- **`Version`**: introduced in `v1.19.0`; window periphery (caption buttons) follows the **system** theme, not the window theme; `WM_SETTINGCHANGE/WM_THEMECHANGED/WM_DWMCOLORIZATIONCOLORCHANGED/WM_SYSCOLORCHANGE` auto re-resolve.

---

# Style Provider

###block_green_start
**Recommended**

- Start from the default Fluent fast path and override only needed tokens; add gradients, bitmaps, custom brushes or PaintOverride when required.
###block_green_end

###block_orange_start
**Warning**

- Cascade: defaults → app provider → window provider → element → part. More specific rules win; later rules break ties.
###block_orange_end

###block_red_start
**Error**

- A provider must not expand rounded bounds, alter clipping/hit/layout, or create a two-stage brighten-then-darken state animation.
###block_red_end

> A theme does not rewrite a control. It connects the control's existing paint logic to replaceable visual values. Animation, hit-testing, layout, scrolling and clipping remain the control's responsibility; the provider decides colors, fills, corners, borders, fonts and part templates.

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

- **Cascade order**: the control's existing Fluent defaults → app provider → window provider → element values (`SetStyleValue`) → element part values (`SetStyleValueForPart`). A later write wins, so the built-in Fluent appearance remains the exact baseline.
- The generic StyleProvider cache key includes animation progress, backdrop type and DPI; continuous progress is not cached and settled states use a per-entry LRU (512 by default, adjustable or disabled with 0).
- **Rule order**: `AddResourceRule` runs before state rules. In the same layer, more `controlType`, `part` and class constraints become more specific, and more required state bits also become more specific. Equal specificity follows insertion order, with the later rule winning.
- `StyleTokens` covers colors, fills, fonts, borders, corners, opacity, rows, headers, indicators and scrollbars. Use `StyleFill::None()` to let the window Acrylic/Mica backdrop show through a control.
- Control types and parts are semantic names such as `Button/root`, `TextBox/root`, `ListView/row`, `ComboBox/dropdown.item`, `Menu/item` and `Tooltip/root`. Providers never receive layout internals; they receive a `StyleQuery`.
- `ControlTemplate` / `TemplateNode` replace part structure, spacing and indicator metrics. When no template is returned, the control keeps its Fluent template.
- With no provider, a window uses the default Fluent fast path and does not build rule queries. A custom provider changes paint values only and must not change animation, hit-testing, scrolling or clipping.
###block_red_start
**Pitfall**

- Do not use a provider to expand a rounded visual beyond the control rectangle. Rounded fills are inset from the control bounds and must stay inside parent/list geometry.
- State animation must not darken before it lightens. Blend directly from the current visual value to the target value; apply this to buttons, dropdown rows and caption buttons as well.
###block_red_end

- `ResolveResources/ResolveState` can return radial-gradient, bitmap or custom brushes; `PaintOverride` takes over arbitrary Direct2D drawing at `Background / Content / Overlay`. Returning `true` from `Background` replaces default background drawing without duplicate painting.
- Template `measure / arrange / paint` callbacks enter the real layout and composition paths. `StyleSnapshot` and elements separately track `Default / Provider / Element / Part` origins. Resolution caches invalidate by Provider revision, stable element identity and style revision, class, part, state, item and default-value fingerprint.
- `DrawSurface` is a standalone imperative C++ layer surface: rectangle, rounded rectangle, ellipse, line, polyline, polygon, path, text, image and custom callbacks share one state-transition and hit-test model. It is not JSON or a declarative node.
- **`Version`**: v2.0.0 introduced resource/template/state providers; v2.1.0 adds radial/bitmap/custom brushes, three-stage `PaintOverride`, template callbacks, origin tracking and caching. Control-internal Acrylic composition can be supplied through `StyleFill::Bitmap/Custom`; a provider never changes the control's clipping bounds behind its back.

---

# Flyout / RichToolTip

###block_green_start
**Recommended**

- Use `SetContent` plus Trigger/Placement for a normal Flyout, Pin for persistent panels, and the RichToolTip struct for rich hints.
###block_green_end

###block_orange_start
**Warning**

- Flyout windows and anchor elements can be destroyed in different message loops; manage them with shared_ptr/weak lifetime.
###block_orange_end

###block_red_start
**Error**

- Do not assume an old Flyout message stack has finished when its button callback returns; Window message keep-alive must unwind it safely.
###block_red_end

- `Flyout` is a small application popup ported from the community ordinary-window path. It supports `Hover / Click / RightClick / Manual`, edge flipping, nesting, dragging, Pin, outside clicks, layered Esc close and focus restoration.
- `FlyoutFrame` paints a complete opaque surface from `ThemeRole::Backdrop`; `SetBackgroundColor` is an explicit override. `RichToolTip` is itself a passive, click-through Flyout, defaulting to a 450 ms open delay and 6 s duration.
- `HoverTick` is the window-level 16 ms lifecycle beat. Inactive popups synchronize their timer from `WM_WINDOWPOSCHANGED`, because `WM_SHOWWINDOW` cannot be assumed to arrive.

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

# Input hit shapes and layers

###block_green_start
**Recommended**

- Use HitShape for non-rectangular regions and InputLayers to route hover/press/wheel/touch on a custom surface.
###block_green_end

###block_orange_start
**Warning**

- A Modal layer returns blocked even outside its regions; transparent pixels are not automatically pass-through.
###block_orange_end

###block_red_start
**Error**

- Invisible, disabled or clipped regions must not hit-test; painting and hit testing must share one geometry.
###block_red_end

- `HitShape` uses local DIP coordinates and supports rounded rectangles, ellipses, polygons, `ID2D1Geometry`, and alpha masks from transparent bitmaps. `SetHitShape({})` restores ordinary rectangle hit testing; `SetHitTestVisible(false)` removes an element from hit testing completely.
- `InputLayers` is a UI-thread input stack for custom-drawn surfaces. It can layer `Modal / NonModal / PassThrough / Shared / Observe / Custom` policies and route Hover, Press, Wheel, Drag, Capture, Focus, Keyboard, and Touch independently.
- `DrawSurface::SetInputLayers` integrates the router into layer Hover / Down / Up / Cancel handling. Coordinates become surface-local DIP and `Region::id` maps to the visual layer id. A `Modal` layer returns `blocked` even outside its regions, so lower layers cannot be selected; `InputRouted` exposes the press-time routing result.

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
**Recommended**

- Inject synchronous/asynchronous rows through ViewDataSource or an explicit provider; compose ordering, filtering and history at the data layer.
###block_green_end

###block_orange_start
**Warning**

- Check request revision and object lifetime before an async page returns; stale batches must never overwrite newer data.
###block_orange_end

###block_red_start
**Error**

- This is an imperative data source: it binds no ViewModel and parses no declarative column definition.
###block_red_end

- `ViewDataSource` or an explicit provider supplies rows; DataGrid adds column order, sorting/filtering, edit history, CSV import/export and Flyout cell editing.
- `DataGrid` inherits `TableView::SetStretchLastColumn(bool)` / `GetStretchLastColumn()`: by default the last visible display column absorbs spare viewport width; fixed-width demos can disable it explicitly.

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

# Common form and navigation controls

###block_green_start
**Recommended**

- Pick the control by name and set only the business properties it needs; all use imperative setters and signals.
###block_green_end

###block_orange_start
**Warning**

- Grids and channel rows obey finite parent width; constrain the container instead of widening the form into horizontal scrolling.
###block_orange_end

- Date/time, colour, shortcut, search, tag, pagination, rating, skeleton, stepper, navigation and form helpers all expose explicit setters and state signals, with no binding expressions.
- `SearchBox::SetPlaceholder` / `GetPlaceholder` delegate to the inner editor; the composite shrinks its input area to the assigned width while keeping submit and clear buttons inside its own bounds.

---

# InfoBar / Notification

###block_green_start
**Recommended**

- Call `ShowMessage` before showing content; keep or disable closable explicitly for the host workflow.
###block_green_end

###block_orange_start
**Warning**

- The close glyph closes on mouse-down; there is no separate pressed state, only transparent-to-deepened hover.
###block_orange_end

- Both start hidden and reveal content plus the optional close glyph only after `ShowMessage`; the control owns that glyph and never adds a second outer close button.

---

# Breadcrumb

###block_green_start
**Recommended**

- Use `SetPathCodec` to map any path language to segments; a filesystem is only one possible validator/codec.
###block_green_end

###block_orange_start
**Warning**

- Segment clicks navigate; only the blank trailing region begins editing, and the first edit must expose the full path.
###block_orange_end

###block_red_start
**Error**

- Never hard-wire the address bar to filesystem paths; missing/invalid errors must flow through the public validation hooks.
###block_red_end

- A leading icon/text, path segments, separators, overflow menu and trailing blank edit area are connected to any path language through codec and validator callbacks.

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
**Recommended**

- Choose Mode, dialog options, filters and multi-selection explicitly; call `SetAllowEmpty(true)` for business branches that accept blank.
###block_green_end

###block_orange_start
**Warning**

- Validation distinguishes Empty/InvalidCharacters/NotFound/TypeMismatch/IoError with specific text; input debounces 300 ms, programmatic/Shell changes validate immediately.
###block_orange_end

###block_red_start
**Error**

- The Shell owner must be the main window; hide the topmost Flyout first and restore it afterwards. Never replace the real Shell chooser with a fake.
###block_red_end

- The composition contains a title, path editor, Shell chooser button, validation text and optional Cancel/Apply; it accepts drops and owns a persistent drop Flyout.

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
**Recommended**

- Set SelectionPrecision and date bounds first; typical use only reads the date and connects DateChanged.
###block_green_end

###block_orange_start
**Warning**

- Day/month/year and year-input layers clip and transition independently; outgoing layers disable hit-testing.
###block_orange_end

###block_red_start
**Error**

- Never validate only visible text; boundary months/years must be rejected by both selection and commit paths.
###block_red_end

- The default button opens day/month/year layers; headings drill down, previous/next navigate and the year header opens numeric input.
- `SelectionPrecision` controls year/month/day commit granularity, while `SetDateLimits` constrains years, months, days and page navigation together.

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
**Recommended**

- Choose Hour/Minute/Second precision and min/max time; invalid fields enter error state and Apply disables.
###block_green_end

###block_orange_start
**Warning**

- Invalid drafts preview an explicit invalid-time state; fixing input restores validity immediately, never pretending the old value committed.
###block_orange_end

- The default button opens a Flyout with a large preview and hour/minute/second fields; Now, Cancel and Apply share one equal bottom row.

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
**Recommended**

- Use ColorPicker swatches/HEX/channels for colour and the TagInput grid for tags; observe explicit value signals.
###block_green_end

###block_orange_start
**Warning**

- Both must measure within finite parent width and must not expand the form or scroll area on X.
###block_orange_end

- `ColorPicker` swatches, HEX/channel rows and the `TagInput` grid obey finite parent width and never widen a form into horizontal scrolling.

---

# TextEdit / CodeEditor

###block_green_start
**Recommended**

- Reuse TextEdit/CodeEditor for multiline editing and code display; hand wheel scrolling to an outer ScrollViewer at the boundary.
###block_green_end

###block_orange_start
**Warning**

- Current line and selection must stay visibly distinct, syntax colours must follow theme changes, and code must not be painted one flat blue.
###block_orange_end

- TextEdit hands the wheel to an outer viewer at its scroll boundary; CodeEditor separates keywords, strings, numbers, comments, current line and selection.

---

# Professional data and document controls

###block_green_start
**Recommended**

- Include `ZufyUIProfessional.h` and choose only the needed LogViewer, CodeEditor, Hex/JsonViewer, Markdown, ImageViewer, Dock, Ribbon or Diagram.
###block_green_end

###block_red_start
**Error**

- PropertyGrid, VirtualTreeGrid, Timeline, DiffViewer, CommandPalette and CommandBar are outside the official API; FileExplorer is a separately planned extension.
###block_red_end

- `ZufyUIProfessional.h` supplies log, code, terminal, hex, JSON, Markdown, image, docking, Ribbon, diagram and WebView2 host adapters; private composite controls stay out of the main library.

---

# MarkdownView / DiagramCanvas

###block_green_start
**Recommended**

- Update MarkdownView through its text setter; tune DiagramCanvas node text with padding/alignment APIs.
###block_green_end

###block_orange_start
**Warning**

- Inline code is syntax-coloured only; embedding a read-only selectable control remains deferred.
###block_orange_end

- MarkdownView parses common inline/block syntax and fenced code; DiagramCanvas exposes node text padding and alignment APIs.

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
**Recommended**

- Create layers only through C++ structs/Add methods; drive visual state and attach InputLayers for interaction.
###block_green_end

###block_orange_start
**Warning**

- Paint and hit testing must share one shape, local DIP coordinates and state progress.
###block_orange_end

- C++ `Add*` calls create layers; each owns `VisualState` fills and paint/hit testing share one geometry.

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
**Recommended**

- Treat VectorGeometry as a scalable vector image resource: parse SVG path data, normalize coordinates, then query geometry/length.
###block_green_end

###block_orange_start
**Warning**

- It carries no UI structure or control logic; never treat path data as a declarative UI description.
###block_orange_end

- `ZufyUIVector.h` provides SVG path-data parsing, normalized paths, geometry combinations and length queries as vector image resources, never a UI tree.

---

# DSL

> This chapter starts with copy-ready examples, then gives the API summary. `ZufyUIDsl.h` is an optional layer and changes no control tree; when a name is uncertain, use the header and this chapter — do not guess from Qt habits.

---

# Minimal runnable example

```cpp
#include "ZufyUI.h"
#include "ZufyUIWidgets.h"
#include "ZufyUIDsl.h"

using namespace ZufyUI;
using namespace ZufyUI::dsl;

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    auto nameBox = ZTxt().placeholder(L"Type here...");
    auto greeting = ZLbl(L"Hello, waiting...");
    auto greetBtn = ZBtn(L"Greet");

    auto root = ZCol(
        ZRow(ZLbl(L"Your name:"), nameBox).spacing(12),
        greeting.vWeight(1),
        ZRow(greetBtn).spacing(12)
    ).spacing(10).margin(Thickness(20));

    greetBtn.on<&Button::Clicked>([nameBox, greeting] {
        auto name = nameBox->GetText();
        greeting->SetText(name.empty() ? L"Hello, stranger." : L"Hello, " + name + L"!");
    });

    return ZApp().title(L"ZufyUI DSL example").size(760, 520).root(root).run();
}
```

- `ZTxt()` / `ZLbl()` / `ZBtn()` return **handles to already-created controls**; `nameBox` is not an empty shell.
- You do not need to write `Ref<TextBox>()` first and wait for it to become a control.
- `ZApp().run()` already does `Create → apply options → Show → Run`; do not call `win->Show()` again.
- If the project uses a precompiled header, put `#include "pch.h"` first; that is project configuration, not a ZufyUI API.

###block_green_start
**Recommended**

Inline when possible: `ZRow(ZLbl(L"Name"), ZTxt().placeholder(L"..."))`. Keep `auto nameBox = ZTxt()` only when you need to read or modify that control later; do not use an empty `Ref<T>()` as a placeholder.
###block_green_end

---

# Variables, handles and `Ref<T>`

- `auto nameBox = ZTxt();` returns `Ref<TextBox>` holding a real `std::shared_ptr<TextBox>`; `auto` hides the type, and normal use never needs to spell `Ref`.
- `Ref<T>()` is an **empty handle**, not a factory: it creates no control, `ZRow` / `ZCol` ignore it, and dereferencing it gives a null pointer. Normal UI code does not need it.
- Only use a default-constructed `Ref` for a class member assigned later or for an explicitly nullable reference; even then `std::shared_ptr<T>` with a member initializer is usually clearer.
- If you do not want the `Ref` fluent sugar, DSL containers also accept `shared_ptr`; use the core `Connect` for events:

```cpp
auto nameBox = std::make_shared<TextBox>();
nameBox->SetPlaceholder(L"Type here...");

auto root = ZCol(
    ZRow(ZLbl(L"Your name:"), nameBox).spacing(12)
);

nameBox->Connect(nameBox->TextChanged, [](const std::wstring&) {});
```

- Class-member example (do not treat an empty Ref as ordinary construction):

```cpp
dsl::Ref<Label> status_;          // empty handle; wait for assignment
status_ = dsl::ZLbl(L"Ready");    // now points at a real control
```

---

# Event binding

- The DSL form is a signal member pointer: `.on<&Button::Clicked>(...)`, `.on<&ToggleSwitch::Toggled>(...)`.
- The core signal form also works: `btn->Connect(btn->Clicked, ...)`.
- There is no `Button::OnClicked` and no chained `.On(...)`. `Button::Clicked` is legal only in a member-pointer position such as `.on<&Button::Clicked>`.

---

# Two ways to use `WindowApp`

Chain directly into `.run()`:

```cpp
return ZApp()
    .title(L"ZufyUI DSL example")
    .size(760, 520)
    .root(ZCol(ZLbl(L"Hello")))
    .run();
```

To keep the builder, construct it first and call methods as statements:

```cpp
WindowApp app = ZApp();
app.title(L"ZufyUI DSL example");
app.size(760, 520);
app.root(ZCol(ZLbl(L"Hello")));
return app.run();
```

Do not write `auto app = ZApp().title(...)`: chain methods return `WindowApp&`, and `WindowApp` has a deleted copy constructor, so that fails to compile. `WindowApp` is movable but not copyable; chain directly into `.run()`, or start with `WindowApp app = ZApp();`.

---

# Common mistakes

| Wrong | Correct | Why |
|---|---|---|
| `ZufyUI::Dsl` | `ZufyUI::dsl` | the namespace is lowercase `dsl` |
| `Col(...)` / `Row(...)` | `ZCol(...)` / `ZRow(...)` | short factories use the `Z` prefix |
| `Ref<TextBox>()` | `ZTxt()` | a default Ref is an empty handle, not a factory |
| `SetPlaceholderText(...)` | `SetPlaceholder(...)` / `.placeholder(...)` | the actual API name differs |
| `ToggleSwitch(L"switch")` | `ZToggle(true)` plus a separate `ZLbl` | `ZToggle` takes only a bool, no label |
| `Button::OnClicked` / `.On(...)` | `.on<&Button::Clicked>(...)` or `Connect` | ZufyUI uses signals/slots |
| `auto app = ZApp().title(...)` | chain into `.run()`, or `WindowApp app = ZApp()` | chaining returns an lvalue reference and copying is deleted |
| `ZApp().root(Col(...))` | `ZApp().root(ZCol(...))` | root needs `Ref<Layout>`; the factory is `ZCol` |

> Using both `using namespace ZufyUI;` and `using namespace ZufyUI::dsl;` is allowed: every short factory has the `Z` prefix, so it does not collide with class names.

---

# API summary

```cpp
// header: ZufyUIDsl.h (optional, non-intrusive; changes no existing control)
namespace ZufyUI::dsl {
template<class T> class Ref {                      // wraps shared_ptr<T>
    T* operator->() const;   std::shared_ptr<T> shared() const;
    operator std::shared_ptr<T>() const;           // usable with AddChild/SetContent
    template<class C, class R, class...A0, class...A>
    Ref& with(R(C::*fn)(A0...), A&&... a);         // generic setter forwarding (incl. inherited setters)
    template<class F> Ref& apply(F&& f);           // escape hatch: multi-step/conditional logic via lambda
    template<class Sig, class F> Ref& on(Sig& sig, F&& f);
    template<auto SigMem, class F> Ref& on(F&& f);
    template<class...C> Ref& add(C&&... c);        // add children (dispatches on the container's real API)
    Ref& cell(int row, int col, child, int rowSpan=1, int colSpan=1);   // GridLayout only
    Ref& width(float); Ref& height(float); Ref& size(float,float); Ref& margin(Thickness);
    Ref& minWidth(float); Ref& minHeight(float); Ref& maxWidth(float); Ref& maxHeight(float);
    Ref& minSize(float,float); Ref& maxSize(float,float);
    Ref& weight(float h,float v); Ref& hWeight(float); Ref& vWeight(float);
    Ref& fill(bool w=true,bool h=true); Ref& visible(bool=true); Ref& enabled(bool=true);
    Ref& tooltip(const std::wstring&); Ref& cache(bool=true); Ref& bleed(float);
    Ref& clipRect(const Rect&); Ref& noClip(); Ref& cursor(HCURSOR);
    Ref& dropTarget(bool=true); Ref& contextMenuEnabled(bool=true); Ref& accessible(const std::wstring&);
    // SFINAE-gated sugar: exists only when the control has that method
    Ref& spacing(float); Ref& spacing(float,float); Ref& padding(const Thickness&);
    Ref& background(Color); Ref& textColor(Color); Ref& align(Alignment, Alignment);
    Ref& text(const std::wstring&); Ref& checked(bool=true); Ref& value(float);
    Ref& placeholder(const std::wstring&); Ref& image(std::shared_ptr<Image>); Ref& imageFit(bool=true);
    Ref& items({...}); Ref& rows(int); Ref& cols(int); Ref& header(int, const std::wstring&);
    Ref& cell(int row, int col, const std::wstring&);   // TableView cell
    Ref& root(const std::wstring&); Ref& separator(); Ref& submenu(const std::wstring&, Menu);
};
template<class T, class...A> Ref<T> ZMake(A&&... a);          // generic factory
template<class T> Ref<T> ZWrap(std::shared_ptr<T> p);         // wrap an existing shared_ptr into the chain
Ref<ColumnBox> ZCol(children...);   Ref<RowBox> ZRow(...);
Ref<GridLayout> ZGrid(children...);                          // also accepts ZCell(row,col,child)
CellSpec ZCell(int row, int col, child, int rowSpan=1, int colSpan=1);
using Align = GridLayout::Alignment;                        // used by Ref::align
// short factories all use a Z prefix: ZLbl ZBtn ZTxt ZEdit ZCombo ZCheck ZRadio ZToggle
//   ZSlider ZNum ZProgress ZRing ZScroll ZSplit ZTabs ZList ZTable ZTree
//   ZBar ZLine ZPie ZCard ZExpander ZPages ZPage ZMenu ZSettings
//   ZMenuBar ZStatusBar ZRadioGroup ZScrollBar ZGlyph
// This also avoids collisions with class names; no extra aliases are needed.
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
    template<auto SigMem, class F> WindowApp& on(F&& f);      // e.g. on<&Window::Closed>
    Window& window();   int run();                 // run(): Create -> apply config -> Show() -> Run()
};
WindowApp ZApp();
}
```
- Usage: `using namespace ZufyUI::dsl;` then `ZRow(ZBtn(L"OK").size(100,36).on<&Button::Clicked>([]{...}), ...)`. Every short factory uses a `Z` prefix, so combining it with `using namespace ZufyUI;` no longer collides with class names.
- **`add()` dispatches on the container's real API**: `ColumnBox`/`RowBox`/`Label` → `AddChild`; `PageHost` → `AddPage` (non-`Page` arguments are skipped); `GridLayout` needs coordinates, so use `.cell(row,col,child[,rowSpan,colSpan])` or `dsl::ZCell(...)`. Null children (`nullptr` / empty `Ref`) are always ignored — no null dereference.
- **ZGrid coordinates**: `ZGrid(ZCell(1,2,ZLbl(L"x")), ZCell(0,0,btn,1,2))` places cells explicitly; bare children are still accepted (old behaviour: `(i,0)` in order), so existing code is unaffected.
- **Window builder**: `dsl::ZApp()` → `WindowApp` (chain `size/title/resizable/corner/backdrop/minSize/position/frameRateLimit/theme/useAppTheme/dropTarget/icon/titleBarVisible/showTitleText/menuBarInTitleBar/fullscreen/displayAffinity/root/titleBar/menuBar/statusBar/hidden`; signals via `on<&Window::Closed>(...)`). `root()` accepts **any `Layout` subclass** (`ZCol`/`ZRow`/`ZGrid`), and `titleBar/menuBar/statusBar` take a `Ref<T>` directly.
- **Per-control sugar** (**SFINAE-gated**: exists only when the control has the method): `text/checked/value/placeholder/padding(float and Thickness)/category/series/slice/item/menu/separator/submenu/items/rows/cols/header/cell/root(s)/background/textColor/spacing(f and h,v)/align/image/imageFit`; extra short factories: `ZPage()`/`ZMenu()`/`ZSettings()`/`ZRadioGroup()`/`ZScrollBar()`/`ZGlyph()`.

###block_red_start
**Pitfall**

- `with(&T::Setter, args...)` takes a **member function pointer**; overloaded setters need `static_cast<...>(&T::SetX)`. A function with **default arguments** can't be used with `with` (the pointer carries every parameter → "too few arguments"); since **v1.22.0** such functions are split into **non-defaulted overloads** (e.g. `TreeView::SetCheckable(bool)` / `SetCheckableShallow(bool)`, `ListView::AddItem(text)` / `AddItemWidget(shared_ptr<Label>)`, `RadioGroup::AddItem` / `AddItemSelected`, `Menu::AddCheckItem` / `AddCheckItemCb` / `AddCheckItemRadio`).
- anything `with` can't express (multi-step, conditional, needs iteration) goes through `apply(lambda)` so the chain doesn't break. It also silences a conversion warning: `.with(&TextBox::SetWidth, 220)` passes an `int` and trips `C4244` — prefer `.width(220.0f)`.
- `Window::Create` **does not show the window** (the app decides when) — `WindowApp::run()` therefore calls `Show()`; use `.hidden()` to start hidden. `WindowApp` is movable but not copyable. `Window::Run()` returns `void`; `Window` has no public `SetContent`, so set the root via `root(...)`.
- `Image` is **not** a `UIElement` (it is a resource object), so there is no `Ref<Image>` factory — use `.image(Image::FromFile(...)).imageFit(true)` on a `Label`.
- `Ref<T>()` is an empty handle, not a factory; it never becomes a control and containers ignore it. Use `ZTxt()` / `ZLbl()` / `ZBtn()` / `ZMake<T>()` for normal UI.
- Bind events with `.on<&Button::Clicked>(...)` or the core `Connect`; there is no `OnClicked` / `OnToggled` / `.On(...)`.
- `auto app = ZApp().title(...)` fails because copying is deleted; chain directly into `.run()`, or start with `WindowApp app = ZApp();` and call methods as statements.
- The namespace is lowercase `ZufyUI::dsl`, and short factories are `ZCol` / `ZRow` / `ZLbl` / `ZBtn` / `ZTxt`; not `ZufyUI::Dsl` / `Col` / `Row`.
###block_red_end

---

# Accessibility (UIA)

###block_green_start
**Recommended**

- Give every interactive element an accessible name and stable automation id; actions recheck visibility/enabled/lifetime.
###block_green_end

###block_orange_start
**Warning**

- A Window can only be created on an STA UI thread. `ProviderOptions_UseComThreading` makes external STA/MTA calls marshal through COM back to that STA. Nested message-loop reentry also stays on the same UI thread; do not make the provider depend on arbitrary RPC threads accessing UIElement directly.
###block_orange_end

- The UI Automation provider is implemented in core `core/WindowAccessibility.inl`; element APIs are in the "Element base" chapter.
- Window APIs: `SetAccessibilityEnabled(bool)` (on by default), `FocusElement`, `GetFocused/Hovered/PressedElement`.

###block_red_start
**Pitfall**

- the library stores no history and does no file I/O; the provider reflects only the current frame. `WM_GETOBJECT` is handled only when enabled.
###block_red_end

---

# FrameStats performance snapshot (v2.3.2)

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
- `deltaTimeMs` is the clamped animation step; `frameIntervalMs` is the unclamped wall-clock interval between `AdvanceFrame` calls.
- `advanceMs` covers layout/animation/collection, `cacheMs` the cache pre-pass, `composeMs` the swap-chain target `BeginDraw → EndDraw`, `presentMs` includes blocking waits, and `frameMs` is the full `RenderFrame` wall time.
- Compatibility field `renderMs = cacheMs + composeMs` and no longer includes Present wait. All counts are current-frame snapshots; `visibleCount` is never accumulated across frames.
- `DumpFrameStats()` prints `interval / dt / advance / render / cache / compose / present / frameWall` plus element counts.

---

# Debug / automation channel

###block_green_start
**Recommended**

- Enable external inspection explicitly with `SetDebugEnabled(true)` and report failures through Error/log signals.
###block_green_end

###block_orange_start
**Warning**

- The debug channel is off by default and does no file IO; never treat it as production telemetry or a security boundary.
###block_orange_end

```cpp
inline void SetDebugEnabled(bool);   inline bool IsDebugEnabled();
```
- Off by default. When on, the target window handles `WM_COPYDATA` (`dwData` = command id; reply `0x5A554631`) and returns current-frame info only (no file I/O).

| Cmd | Action | Cmd | Action |
|---|---|---|---|
| 1 | Ping | 12 | ClearHighlight |
| 2 | ListWindows | 13 | GetErrors (unified log E/W/I/D, ≤500) |
| 3 | GetFrameStats | 14 | ClearErrors |
| 4 | GetElementTree | 15/16/17 | TopN repaint/layout/cache (`all` = all) |
| 5 | ForceRepaint | 18 | TopN draw |
| 6 | SetElementText("id\ttext") | 19 | ResetCounters |
| 7 | InvokeElement | 20 | SetVisible("id\t0/1") |
| 8 | FocusElement | 21 | SetMargin("id\tx\ty") |
| 9 | GetElementInfo | 22 | SetHighlightColor("RRGGBB") |
| 10 | GetElementAt("x,y" screen→AutomationId) | | |
| 11 | Highlight(id) | 23 | GetTheme (theme name + AARRGGBB per role) |

- Unified log: `detail::Log(level, tag, msg)` / `LogWarning/LogInfo/DebugLog` / `RecordError` (→ E level + fires `UIZSignals::Error`).

###block_red_start
**Pitfall**

- send commands with a timeout (`SendMessageTimeout` without `SMTO_BLOCK`), or the debugger hangs when the target is busy. `ZUFYUI_DEBUG` is a **compile-time** switch (logging); `SetDebugEnabled` is a **runtime** switch (channel/stats) — do not conflate.
###block_red_end

---

# Appendix information

---

# Version digest

> Only the changes that affect your code are listed.

- **v2.3.0**: user editing for data controls uses an independent Flyout (double-click / F2 / configured Enter) with built-in Text/Number/Choice/Boolean content or fully custom content/Flyout configuration; ListView supports arbitrary `UIElement` rows, button mode, lazy providers and interactive hits. Also bundles render-thread cleanup, message-loop error handling and cross-thread exception boundaries.
- **v2.2.0**: refactor-only modularization release; adds no business control and changes no public API or default Fluent appearance. Implementations move under `src/include/ZufyUI/<module>/` while legacy aggregate headers stay compatible; adds CMake `ZufyUI::*` targets, optional C++20 named modules, a five-TU link test, dependency checks and compile benchmarks. Focused consumers include only the module headers they use.
- **v2.1.2**: documentation-navigation-only release; engineering folders and every script are documented on a standalone Engineering page alongside README and Changelog. No API or runtime behavior change.
- **v2.1.1**: engineering and stability release. Public headers moved to `src/include/` (add it to the include path); `src/tests/` is split into shared PCH/harness plus eight module test EXEs, with `tools/run_tests.ps1` supporting incremental cache, parallel execution and separate logs; `src`, `build/{demo,debugger,obj,tests}` and `temp/test-cache` are separated. The `IDataObject::SetData` boundary fix that releases `STGMEDIUM` on failing paths when `fRelease=TRUE` references commit `dbd351c` from the **whrct22（gitee）** community fork (<https://gitee.com/whrct22/ZufyUI>); public API signatures and behavior remain compatible.
- **v1.15.0**: data-view virtualization (`SetItemCount` etc.) + hide/filter/visible-order sort (two coordinate systems); cross-thread/locking hardening; `ComboBox` source-index API; `TreeView::BeginUpdate/SetNodeText`.
- **v1.17.0**: **UIA accessibility** (on by default); **external debug/automation channel** (`SetDebugEnabled`, off by default, commands 1~22); **layout stretch weights** (`ColumnBox`/`RowBox`/`GridLayout` distribute leftover by weight); **automatic ellipsis tooltips** (Label/Button); `CaptionButton::Kind::Pin`; `TreeView` node `bgColor` / `Get/SetScrollOffsetY` / `ScrollToNode`; `Window::DefaultBackdropColor` pure white.
- **v1.18.0**:
  - New `ZufyUICharts.h`: `ChartBase` / `BarChart` / `LineChart` / `PieChart`; `BarChart` horizontal orientation; `PieChart` wheel zoom.
  - New `TextEdit` multi-line editor/viewer; `TextRun`; base `AcceptsTab()`.
  - `UIElement::ReleaseDeviceResourcesRecursive()`; `PageHost` delayed hidden-page cache release (~1.2 s); `ScrollViewer::UseCache()=false`; `SetUseCache(false)` frees immediately.
  - Library fixes: `Snap` DPI scale also set on the UI thread; `ZSignal::Fire` RAII exception safety; `TextBox` shift+click; `Slider` zero-width NaN guard; `ListView` pooled-label re-measure on width change (`poolW_`).
- **v1.19.0**:
  - New **drag & drop** (`ZufyUIDragDrop.h`): `Window::BeginDrag` + `DragDataBuilder`; element `SetDropTargetEnabled` / `OnDragEnter/Over/Leave/Drop` + signals; `Label`/`Button`/`TextBox`/`TextEdit`/`ComboBox` accept and start drags; drag files out to Explorer.
  - New `Expander` (collapsible card: smoothstep easing + rotating arrow + header hover highlight), `SettingsList` (settings rows); image display uses `Label::SetImage` + `SetImageFit` (scale to fully visible).
  - `ComboBox` dropdown arrow is now a chevron that rotates with expansion.
  - Text drag now has **move** semantics: the source deletes the original selection first, then inserts at the drop point (private format dedups same-control drags).
- **v1.19.1**:
  - `TextEdit` undo/redo switched to the **standard scheme** (stack top = current state): both undo and redo **restore the selection and cursor** of that point; Backspace/Delete/typing/paste are one step each; drop insert/move are undoable and redoable.
  - `ScrollViewer`: content is measured at the **viewport width** (fixes "clipped cards" and wrong scroll range from an infinite desired width for FillWidth/wrapping content); content is measured **twice** (re-measured at the narrower width once a vertical bar appears); the content element's own **`margin` is honored**; the clip gets a **1px bleed** so edge borders are not cut in half.
  - The drop caret now shows even when the target is **unfocused**; during a drag the **source selection is preserved** and a preview caret shows at the drop point; dropping inside the original selection is a no-op.
  - `Expander`: header hover highlight (no longer covering the card border), arrow rotates with the collapse easing, `SetIcon` leading icon.
  - Whole-window drag & drop: `Window::SetDropTargetEnabled` + window-level `DragEnter/DragOver/DragLeave/Drop`.
  - Image display merged into `Label` (new `SetImageFit`); the standalone `ImageView` is removed.
- **v1.19.2**:
  - New top **menu bar** `MenuBar` (VS-style: click opens the `Menu`; hovering only highlights, **no auto-expand**; the open entry stays **pressed** until the menu closes; overlaid on the custom title bar by default, empty areas pass through so the title bar stays draggable).
  - New bottom **status bar** `StatusBar` (left/right panels: optional icon + text).
  - `Window`: `SetMenuBar` / `SetStatusBar` / `SetMenuBarInTitleBar` / `SetShowTitleText` (title text and an on-title-bar menu are **mutually exclusive**).
  - `Menu` gains an `onClosed` callback; `MenuWindow::OnPopupClosed`.
- **v1.19.3**:
  - New **theme system** (`ThemeRole` / `Theme` / `ThemeManager`; `Light/Dark/HighContrast`; window-level `SetTheme`; `UIZSignals::ThemeChanged/ThemeReapply`) — one palette by role; re-applied to the visible subtree on page/tab switch.
  - **Follow system**: reads the registry light/dark + system accent, handles `WM_SETTINGCHANGE` / `WM_THEMECHANGED` / `WM_DWMCOLORIZATIONCOLORCHANGED` / `WM_SYSCOLORCHANGE`; `ThemeManager::SetFollowSystem(bool)`.
  - **Explicit instance color wins**: once a control's `Set*Color` is called it is flagged "user-colored" and the theme no longer overrides it; ListView items / TableView cells+rich cells / TreeView cells / headers / alternating rows / Tab selected+hover / radio / NumberBox hover / CheckBox hover all themed.
  - `Backdrop` token (window base white/black); window periphery (caption buttons) follows the **system** theme; `ThemeManager::Map` color remap.
  - Fixes: `ThemeReapply` connection leak (UAF); `SyncThemeBackdrop` swallowing user tint; ListView/TableView/TreeView theme overriding per-item colors.
- **v1.19.4**:
  - New **DSL** (`ZufyUIDsl.h`): `Ref<T>` (`with/on/add` + layout shortcuts), `Make<T>`, `Col/Row/Grid` and per-control short factories — fluent construction / subtree assembly / signal wiring; demo gains a "DSL" page.
  - Fix: `CheckBox` hard-coded `width_/height_` in its ctor → treated as a **fixed width** in `RowBox/ColumnBox` and the **label was clipped**.
  - `ListView/TableView` `RefreshChildren` cache criteria collapsed into a **single signature** `ChildrenSig()` (criteria in one place, harder to forget); consistent with `TreeView`.
  - `ChartBase::MeasureOverride`: falls back to `420×260` when `fill` but unconstrained/no size (no longer collapses to 0).
  - `Window::SetMinSize` default content measure gets a **600 DIP** width floor; `pch.h` `ZufyUI_DEBUG` now `#ifdef _DEBUG`; `Theme::HighContrast` role colors distinguished (no longer all-yellow).
- **v1.19.5**:
  - DSL enhancements: `dsl::App()` / `WindowApp` window builder (fluent config + `run()`); `Page()/Menu()/Settings()` short factories; **SFINAE-gated** per-control sugar (`text/checked/value/placeholder/padding/category/series/slice/item/menu`).
  - The demo "DSL" page uses the sugar and chart composition (`Pie().slice(...)`, `Bar().category(...).series(...)`, `Progress().value(...)`).
- **v1.19.6**:
  - Fix: `ListView` button mode checkbox **hit test was 4px off** (now aligned with the draw / child left edge).
  - Fix: `Label::MeasureOverride` wrap branch **ignored inline children width** (wrapping Labels with `AddChild` squeezed/overflowed text).
  - Docs: version is now a **single source** (`API.md`/`README.md` headers reference the `ZufyUI.h` macro; the generator `mdapi2html.py` injects `2.6.0`); cleaned stale items (`ImageView` default row, `Sort`→`SortItems`, `Menu::onClosed`, chart fill wording, README menu `+90MB` history entry); `mdapi2html.py` fixes `--theme auto` semantics and `c++`-style language names in the code-fence regex.
- **v1.19.7**:
  - Fixes: `ChartBase` swapped horizontal/vertical scrollbar allowance (`viewW` uses the vertical bar, `viewH` the horizontal) → rightmost/bottom content unreachable; `NumberBox` wheel focus check (focus is on the inner `TextBox`); `lastActiveAnimElements_` dangling (erased from the anim sets on destruction, prevents random crashes); `Menu::ShowAt` throwing `bad_weak_ptr` when not shared-owned; `ChildrenSig` missing `EnsureView`; `TreeView::SetDefaultExpandDepth` not applied by `AddRoot`/`AddChild`.
  - Fixes: `ColumnBox`/`RowBox` spacing counts only layout-participating children; `GridLayout` row/col count skips invisible; `Label` wrap ignored/duplicated spacing; `ListView`/`TableView` clear `childrenView_` before releasing labels and release pooled/rich/cell labels; `Window::defaultIMC_` via `ImmAssociateContext`; `DragData::GetFiles` buffer `len+1`; `TextEdit` fires `SelectionChanged` when clearing a selection; `MessageBox` default title localized.
  - Added `TODO.md` (merges the former `FEATURE_PLAN.md`/`OPTIMIZATION_PLAN.md`; the single authoritative backlog).
- **v1.20.0**:
  - **DSL**: `root()` now accepts **any `Layout` subclass** (previously only `Col` had a dedicated overload, so `Row`/`Grid` failed to compile because `Ref` → `shared_ptr<Layout>` needs **two user-defined conversions**); `titleBar/menuBar/statusBar` likewise take a `Ref<T>` directly.
  - **DSL**: `add()` dispatches on the container's real API (`ColumnBox`/`RowBox`/`Label` → `AddChild`; `PageHost` → `AddPage`, skipping non-`Page` arguments; `GridLayout` goes through the new coordinate API). Added `dsl::Cell(row,col,child[,rowSpan,colSpan])` and `Ref::cell`, the `apply()` escape hatch, and `Wrap()`.
  - **DSL**: more shortcuts — size limits (`minWidth/minHeight/maxWidth/maxHeight/minSize/maxSize`), stretch weights (`weight/hWeight/vWeight`), `cache/bleed/clipRect/noClip/cursor/dropTarget/contextMenuEnabled/accessible`, `spacing` (single-arg on `Col`/`Row`, two-arg on `GridLayout`), `padding(Thickness)`, `background/textColor`, `align` (GridLayout); per-control sugar gained `image/imageFit/items/rows/cols/header/cell/root(s)/separator/submenu`; new factories `RadioGroup()/ScrollBar()/Glyph()` (`Image` is a resource object, not a `UIElement`, so it has no factory — use the `Label::SetImage` sugar).
  - **DSL**: `WindowApp::run()` **now calls `Show()`** — `Window::Create` does not show the window, so the previous implementation ran a **message loop with no window** (looked like a hang); added `hidden/minSize/position/frameRateLimit/theme/useAppTheme/dropTarget/icon/titleBarVisible/showTitleText/menuBarInTitleBar` and the window signal hook `on<&Window::Closed>` (`Window`'s signals are plain members, there is no `Connect`); `WindowApp` is now **movable** (it holds a `unique_ptr<Window>`, because `Window` itself is neither copyable nor movable).
  - **Fix**: null guards in `ColumnBox`/`RowBox`/`GridLayout::AddChild` — the DSL's variadic forwarding can pass `nullptr`, which used to dereference a null pointer.
  - **Fix**: `ZufyUIWindowTool.h` was **not self-contained** — it used `Label`/`Button`/`ColumnBox::AddChild` without including `ZufyUIWidgets.h`, relying on the caller to include it first (`pch.h` happened to do so); the include is now present and the header can be included on its own.
  - **Tooling**: new `tools/build.ps1` (one shot: **auto-fix BOM before building** → kill processes holding files → build demo + `ZufyUIDebugger` → run self-tests), `tools/ensure_bom.ps1` (adds a UTF-8 BOM only to C++ sources that contain non-ASCII and lack one, preventing the GBK misparse behind `C2143/C2259/C2888/C4819`), and `tests/zufyui_tests.cpp` + `tools/run_tests.ps1` (47 compile-time/runtime assertions, no window created, runnable from a shell or CI).
- **v1.21.0**:
  - **Fix**: `Card` flashed a **blue hover border** — the theme applier set `SetHoverBorderColor(Accent)` on cards, a behaviour cards never had; removed (hover still changes the background).
  - **Fix**: `ProgressBar` **inner fill radius no longer matched the outer frame after stretching** — the track, the clip geometry and the border still used the member `height_` (construction-time height) while only the fill used the arranged height; all three now use `arrangedRect_.height / 2`.
  - **Fix**: `Button` captions were **ellipsized even with room to spare** — `MeasureOverride` returned a constant `width_` (set to `DefaultWidth = 120` in the constructor); it now grows to fit the text (`max(width_, textWidth + 2*padding)`), with `Button::AutoSizeToText` (static, default `true`) and `SetAutoSizeToText(false)`. **This is a layout behaviour change.**
  - **New**: `ToggleSwitch` uses **duration-driven ease-in-out** (`DefaultAnimationDuration = 0.25s`, stops exactly on time); also fixes mouse-click/keyboard paths that bypassed `SetOn` and therefore never started the animation (the "instant snap").
  - **New**: `ProgressBar` value **easing** (`DefaultValueAnimDuration = 0.22s`; fill and percentage text move together).
  - **New**: `SplitView` **collapse**: dragging within the edge threshold first shows an "about to collapse" overlay (translucent accent + direction arrow, alpha fade, **content untouched**); the pane collapses on release (size eases to 0); afterwards a small button is drawn **on top of the content** at that edge (rounded light grey + arrow pointing in the expand direction + hover easing), and clicking it eases that side from 0 to its minimum limit. `SetCollapseEnabled(false)` disables the whole feature. Public API: `SetCollapseEnabled/IsCollapseEnabled/SetCollapseThreshold/CollapseFirst/CollapseSecond/Expand/IsFirstCollapsed/IsSecondCollapsed/GetCollapsedSide/IsCollapsing/GetCollapseProgress/SetExpandButtonColors/SetExpandButtonSize` plus the `CollapsedChanged(int)` signal.
  - **New**: `detail::EaseOutCubic` / `detail::EaseInOutCubic` (duration-driven easing, one shared convention for in-library animations).
  - **New**: `ThemeRole::Shadow` (**appended at the end of the enum** so existing values keep their numbers) with Light/Dark/HighContrast values; `UIElement::DefaultShadowColor`/`SetDefaultShadowColor`; `Window::SetBackdrop(Backdrop)` follows the theme (the `tint` overload means "locked") plus the `ApplyThemeToBackdropParams` hook.
  - **Fix**: `PieChart` **Ctrl+wheel zoom did nothing** — `PieChart`'s own `zoom_` shadows `ChartBase::zoom_`, so delegating to the base only changed the base's copy; the pie now handles Ctrl itself via `SetZoom`. Semantics are explicit: **Ctrl+wheel = zoom / plain wheel = pan only**.
  - **Fix**: chart wheel panning "did not move" — the wheel path was missing `SyncScrollPositions()` (it changed `scrollX_/scrollY_` but never recomputed `baseX_/baseY_`).
  - **Fix**: documented that `ColumnBox` arranges a child **without an explicit width** at the available width (horizontal stretch ignores the weight) — so "make a card hug its content" means wrapping it in a `Row`; and that a `SettingsList` placed in a `Card`'s built-in `GridLayout` (auto columns pass `FLT_MAX`) degenerates to zero width — use `SetLayout(Col(...))` + `SetFillWidth(true)`.
  - **Tooling**: `tests/zufyui_tests.cpp` 62 → **85** assertions (regressions for this batch: button auto-size on/off, label width follows text, progress/toggle easing convergence, SplitView collapse and expand-to-minimum).
- **v1.22.0** (**contains breaking API changes**):
  - **Fix**: `MessageBox` (and any modal) **first click falling through to the window behind** — when a modal is opened from inside `Window::OnMouseUp`'s slot, that function's trailing `ReleaseCapture()` only runs after the modal loop ends, so the main window keeps `SetCapture` for the whole modal and Windows routes mouse input to the capture window; `Window::RunModal` now does `if (GetCapture()) ReleaseCapture();` before entering the loop.
  - **Fix**: `ScrollViewer` **scroll chaining** — it no longer swallows the wheel at the top/bottom (returns `false` to bubble up the parent chain when that axis can't scroll further), so the outer page keeps scrolling.
  - **Fix**: `SplitView` **expand had no easing + expand button jumped sides** — the old `Expand()` cleared the collapsed flags before starting the animation, but `PaneLengths` keyed off them; now a single `collapseSide_` drives both directions and is cleared only when the animation finishes.
  - **Breaking · P0-1**: member functions with **default arguments split into non-defaulted overloads** (so `.with()` works): `TreeView::SetCheckable(bool)` + `SetCheckableShallow(bool)`; `SetNodeCheckable(node,bool)` + `SetNodeCheckableRecursive`; `SetNodeEnabled(node,bool)` + `SetNodeEnabledRecursive`; `SetNodeCheckState(node,state)` + `SetNodeCheckStateFull(...,updateChildren,updateParent)`; `ListView::AddItem(text)` and rich-item **`AddItemWidget(shared_ptr<Label>)`** (old name dropped); `RadioGroup::AddItem` / **`AddItemSelected`** / `AddButton` / **`AddButtonSelected`**; `Menu::AddCheckItem(text,checked)` / **`AddCheckItemCb`** / **`AddCheckItemRadio`**.
  - **New · P0-2**: collision-free aliases `make_slider/make_card/make_page/make_menu/make_menu_bar/make_status_bar/make_radio_group/make_scroll_bar/make_expander`.
  - **New · P1-2**: `Page::SetScrollableContent(content)` — one line wraps the whole page in a `ScrollViewer` + margin.
  - **New · P1-4**: `ThemeManager::RegisterHook` / `RegisterSubtreeApplier` return a **RAII `HookHandle`** (auto-disconnect on destruction); the library's own fixed hooks use `RegisterHookPermanent` / `RegisterSubtreeApplierPermanent`.
  - **Docs · P3**: added `docs/pitfalls.md`; `AGENTS.md` gained a "chaining / API conventions" section.
- **v1.22.1**:
  - **Fix (layout)**: `RowBox` / `ColumnBox` `ArrangeOverride` did not clamp each child's `base` to its min/max before distributing leftover → a child with `SetMinWidth/Height` pushed its extra space onto a stretching sibling, **overflowing the row/column** (classic case: a `SetMinWidth` label + `SetFillWidth` slider → the slider grew too long and spilled outside its card). Now `base = clamp(base, min, max)` before computing leftover.
  - **Behaviour**: `ColumnBox` / `RowBox` / `GridLayout` **no longer shrink content** — insufficient space now **overflows** and is left to an outer `ScrollViewer` (desktop UI does not compress content). `GridLayout` dropped its proportional row/column compression on overflow.
  - **Fix (alignment)**: `GridLayout`'s `SetHorizontalAlignment/SetVerticalAlignment` never took effect because the test `colStretchWeights.empty()` was always false; now it checks "all zero", so `Center/End` work (only when no column/row stretch weight is set).
  - **Fix (text/IME)**: `TextBox` / `TextEdit` now merge **UTF-16 surrogate pairs** (emoji / beyond-BMP) and insert them as one unit; `←/→`, `Backspace`, `Delete` move/delete across the whole pair. **On losing focus** the control clears its own composition state and the `Window` cancels the IME composition (`ResetImeState()`) — both control and program IME state reset. `TextBox::SetImeEnabled(false)` also clears composition.
  - **Fix (accessibility)**: `GetAutomationIdOrAuto()` now uses a **per-window** counter (`Window::NextAccessibleAutoId()`), so multi-window/multi-root ids no longer collide; `ElementProviderFromPoint` descends **child-before-parent** to the deepest hit (e.g. a Button embedded in a Label).
  - **Fix**: data view item/cell placement `bleedY` is read from each element's `GetBleed()` (no longer a fixed `3.0f`), so shadows/bleed aren't clipped; `indicatorY_` is initialised to `-1` so the selection indicator snaps on the first frame.
  - **Fix (visual)**: the focus ring uses `ThemeRole::FocusRing` and `Theme::cornerRadius` (was a hard-coded blue + fixed 4); in `WM_NCHITTEST` the custom title-bar buttons take priority over the resize border (the maximize-button corner is no longer taken by `HTTOPRIGHT` → Win11 Snap Layouts can appear).
  - **Engineering**: `pch.h` no longer includes the library headers (editing a lib header no longer rebuilds the whole PCH); added `UIElement::MarkUserColor()` centralising 40+ "user colour" markers; removed dead code `ListView::FindEnabledFrom`.
- **v1.23.0**:
  - **New · `ZufyUIHwndView.h` (`HwndView`)**: native HWND content host. Because the main window is NRB+DComp (child HWNDs are not composited), it uses a **top-level owned popup** as the host; `SetContentHwnd` re-parents the external window as its `WS_CHILD` (cross-process allowed) and shows it. Moving the host moves the child natively; clipping = host client + `SetWindowRgn` (element rect ∩ window client ∩ ancestor `GetClipRect`, incl. the `ScrollViewer` viewport). Supports `SetObscured`, `SetOnBoundsChanged`, `SetFill*`.
  - **New · `Window` external-visual attachment**: `CreateExternalVisual()` (WinRT `ContainerVisual` inserted atop the root visual, for WebView2 `put_RootVisualTarget`), `SetExternalVisualBounds` (DIP→physical px), `RemoveExternalVisual`; `AddOverlaySync/RemoveOverlaySync/SyncOverlays` (unified overlay sync).
  - **Performance**: overlay sync is now a **single window-level point** (`WM_MOVE/WM_SIZE/WM_DPICHANGED` immediate + one shared 16ms fallback timer) instead of a per-instance timer; DPI/client cached; redundant `SetWindowPos` skipped and `SWP_NOSIZE/NOMOVE` used as appropriate; the demo's color pattern is cached into a DIB.
  - **Fix · `NumberBox`**: the empty-text error clears once the text becomes a **valid number**; `ResetToDefault` force-clears the error after notifying the app; step/clear buttons fire **on press** (no re-check against the moving rect; fixes staying red after the × button).
  - **Fix · data-view fill**: `ListView`/`TableView`/`TreeView` `MeasureOverride` honours `SetFillWidth/SetFillHeight` (like charts) instead of always returning the default 200/400.
  - **Demo**: new "Native HWND" page (GDI color pattern + Card/Grid/Column/ScrollViewer layouts + an out-of-process `--outproc` producer window hosted by `HwndView`).
- **v1.23.1**:
  - **Fix (layout / hit-testing)**: `PageHost::MeasureOverride` now **measures every page**. Previously `PageHost` only arranged pages while `Page::Arrange` re-measured solely on a size change, so page content made visible at runtime (e.g. an `Expander` card revealed after a combo-box selection) was never re-measured: the new element kept a zero `arrangedRect` (no border, `HitTest` failed) until the window was resized. Clean pages hit the `Measure` cache, so no duplicate work is added.
- **v1.23.2**:
  - **Build**: added `/bigobj` to the **Debug|Win32** / **Debug|x64** configurations of `ZufyUI.vcxproj` / `ZufyUIDebugger.vcxproj` (Release already had it); the full Release/Debug matrix passes.
- **v1.23.3**:
  - **Button**: the internal `Label` is a real child now (rich content via `GetLabel()->AddChild` / `SetContent`); added the drop 2x2 switches (`SetDropWriteBack` / `SetDropOpenOnClick`) and a single-select menu (`DropSelected` / `DropMenuOpened`).
  - **Fix ? drop-menu position**: `GetDpiScale()` returns 96/144 (not 1.0/1.5); the old multiplier sent the menu to the screen bottom-right. Dividing by 96 places it under the button, and the demo no longer shows a MessageBox.
  - **Fixes**: `SetBackdrop(Acrylic/Mica)` no longer covers the system material with opaque white when no tint is set; `ListView::SetItemHeight` is clamped to >=1px and Draw/hit-testing no longer divide by zero.
  - **Docs/cleanup**: documented `HwndView` cross-process risks; removed the redundant `WM_ACTIVATE` check, added `<cstring>`, removed the demo's empty callback.
- **v1.24.0** (**contains breaking changes**):
  - **Signal lifetime**: `ConnectionState::alive` is atomic; `Connection::disconnect` / receiver destruction logically cancels pending `UIThread` / `NewThread` tasks; `Fire` concurrent with signal destruction is explicitly UB.
  - **Receiver context**: `UIElement` / `Window` derive from `ConnectionOwner`; `elem->Connect(...)` / `Connect(elem, ...)` / `sig.connect(elem, ...)` disconnect with the receiver; added free `Connect` and `ConnectWeak`.
  - **Breaking**: `ZSignal` is neither copyable nor movable; member-function pointers use `Connect(elem, sig, &Class::Method)` / `ConnectWeak`; `elem->Connect(sig, &Class::Method)` is no longer supported.
  - **Notes**: `Menu` / `MenuItem` / `Timer` still use `signal.connect` and do not auto-disconnect; signal arguments are passed as lvalues.
- **v1.25.0**:
  - **New · `Drawer`**: left/right/top/bottom × Overlay / Push / Permanent; rounded scrim, rounded panel/border/outer shadow, Esc and outside-click dismiss.
  - **New · `Window::AddKeyHandler / RemoveKeyHandler`**: temporary window-level key handlers.
  - **Improvement**: `ScrollViewer` clip bleed follows the content `GetBleed()`; tests renamed to `zufyui_tests`, signal-focused and Drawer tests added (213 assertions).
- **v2.1.0**: absorbed the community edition's eight-layer imperative plan: three-stage `PaintOverride` plus bitmap/custom brushes, complete Flyout/RichToolTip, HitShape/InputLayers, DataGrid/ViewDataSource, date/colour/search/tag/notification controls, LogViewer/CodeEditor/HexView/JsonViewer and other professional controls, DrawSurface and VectorGeometry; added SystemTray/FormField/PathPicker/FileDropZone. Private composite controls PropertyGrid, VirtualTreeGrid, Timeline, DiffViewer, CommandPalette and CommandBar are excluded from the official API, and FileExplorer is deferred to a separate extension.
- **v2.0.1**: added per-window/app-wide `DisplayAffinity` capture protection, the app default, applied-state reporting and change signal; added borderless monitor fullscreen that restores style, placement and title-bar state, refits after DPI/display changes, and is demonstrated with F11 / Esc.
- **v2.0.0**: adds the resource/template/state three-layer `StyleProvider` with app, window, element and part cascades; the built-in Fluent baseline plus Gallery, vendor-gradient and compact examples; 40% translucent large surfaces with global/per-element overrides; whole-card interaction, no default card cache and `Filled/Outer/OuterInner` shadows; unified Row/ComboBox/ScrollViewer width constraints, scrollbar-axis routing, post-wheel Hover refresh and frame-wise exponential scrolling.
- **v1.31.0**: `TableView` gains precise cell hit-testing, no-scroll selection restore and scroll-offset access; `Label::SetText` invalidates its cache explicitly; `ComboBox` drawing, hit-testing, animation and width clamping share the final popup geometry; Home/End and in-row arrow navigation skip unusable menu items.
- **v1.30.0**: context menus support horizontal `MenuItem::Type::Row` rows (2–6 columns, Inline/IconTop, Equal/ContentFit, in-row dividers, independent states, glyph/image icons, shortcuts and submenus); menu-bar placement again honors the content root's margins.
- **v1.29.1**: fixed PageHost EaseOut reverse progress, animated hit-test transforms and page-removal indices; `OnPointerCancel` is wired to `WM_CANCELMODE/WM_CAPTURECHANGED` with an OLE drag-out exemption; `Opening`/`Opened` work again for menus and non-DWM windows.
- **v1.29.0**: pointer/focus/input feedback (cursor states, pointer cancel, TextBox focus styling/caret/password eye, ComboBox keyboard, Slider release, data-view/scrollbar/Expander cursors); window transitions (`SetTransitionDurations` / `PresentationState` / `DefaultWindowSetup`); menu `QueueToUIThread` and PageHost reverse navigation; Expander/SettingsList/chart font inheritance, MenuBar/Button/EnsureVisible fixes; API doc mojibake and chapter 8 title fixes.
- **v1.28.0**: nonblocking Present / high-refresh pacing (`SetNonBlockingPresent` / `SetDisplayFramePacing` / `GetDisplayRefreshHz`); private `IDWriteFontCollection`; UIA root/child provider teardown and `WM_DESTROY` event-map cleanup; menus opt into the same presentation policy by default.
- **v1.27.3**: popup window behavior. `Placement` (center owner/screen), `FollowOwner`, `MoveBounds` (owner client / monitor work area), `CloseReason`, `RequestClose/ForceClose` and close-veto signals; `SetMovable/SetCloseEnabled/SetCloseOnEscape`; custom title-bar buttons follow window policy; reliable popup first frame.
- **v1.27.2**:
  - Window raw-pointer/UIA lifetime: `Window::ForgetElement` centralizes focus/pressed/capture/hover/tooltip/pending-repaint/UIA provider cleanup; `SetParent` detaches before release and `UiaDisconnectProvider` prevents the CFG crash.
  - `TreeView::SetStretchLastColumn` (default on) fills the last column; SplitView button direction/disabled state, full-pane slide transition and collapse clamping; TrayIcon v3/v4 click fallbacks; Drawer close refresh; Card margins; password eye button; MessageBox sizing fix.
- **v1.27.1**: disabled the experimental independent render thread while preserving VBLANK frame sync; adapted context menus to non-DWM chrome; fixed stale menu-bar hover and menu placement after hiding the title bar or switching to the native frame; resize now submits a new frame immediately instead of leaving a transparent/stale picture.
- **v1.27.0**:
  - **Windows 10 Acrylic**: enable `ACCENT_ENABLE_HOSTBACKDROP` before creating the HostBackdropBrush on Win10, preserving the custom blur/tint/noise chain; stop writing Win11-only DWM attributes on Win10.
  - **DWM / Snap**: keep `DwmExtendFrameIntoClientArea({1,1,1,1})` for custom frames on both Win10 and Win11; reapply frame state after `WM_SIZE` / `WM_WINDOWPOSCHANGED`, fixing lost borders/shadows after Snap.
  - **Render driver**: added `RenderDriver` / `SetRenderDriver()` / `GetActiveRenderDriver()` / `GetRenderDeviceName()`; the demo supports `--warp` / `--gpu` and a restart-based home-page switcher. WARP changes only application content rendering; DWM/Compositor may still use the GPU.
  - **Breaking**: removed the public corner API `WindowCorner`, `SetWindowCorner()`, `GetWindowCorner()` and DSL `corner()`; Win10 stays square, Win11 follows DWM, and custom corners require calling Win32 DWM APIs directly.
  - **Controls/demo**: title-bar glyphs fall back correctly to `Segoe MDL2 Assets` on Win10; the maximize button refreshes after Snap/restore; UI animation updates pause during drag/resize.
- **v1.26.0**:
  - **Layout**: explicit Grid size constrains cell measurement; finite Row/Column main-axis allocation for Fill; Card/Page/ScrollViewer honour explicit sizes when empty; Button measures content with autoSize disabled; Label explicit width wraps; ScrollViewer no longer re-measures in Arrange.
  - **UIA**: provider cache/context lifetime synchronized with COM callback threads, fixing CFG `FAST_FAIL_GUARD_ICALL_CHECK_FAILURE`.
  - **Controls**: Expander first-expand/collapse-re-expand/clipping fixes; ToggleSwitch press-drag; Slider immediate drag, click/snap easing, `GetDisplayValue()`.

---

# Pitfall index

###block_red_start
**Pitfall index**

- **Color**: components are [0,1]; use `Color::FromArgb` for integers.
- **Size/layout**: `SetWidth/Height` = fixed size; `SetFill*` = fill parent axis; stretch weights distribute **leftover** space (v1.17.0); charts default to weight 0, `SetFill*` takes effect when the parent gives a constraint and falls back to `420×260` otherwise (v1.19.4).
- **Window min size**: set `SetMinSize` explicitly for windows with long text/charts, or the content measure blows it up.
- **Repaint**: `RequestRepaint()` marks only, **does not schedule a frame**; don't force a frame there (continuous re-render stutter). `InvalidateLayout()` bubbles; `InvalidateLayoutSelf()` does not (pool/virtual rebind).
- **Cache**: on by default; `SetUseCache(false)` for per-frame/heavy controls; release subtrees with `ReleaseDeviceResourcesRecursive()`.
- **Text**: `SetTextFast` doesn't repaint (pool only); `FontManager` layouts/formats are shared read-only; `GetFormat`'s shared format is `ParagraphAlignment=CENTER`, so multi-line custom drawing needs `NEAR` or `GetStyledLayout`.
- **Signals**: `Fire` iterates a snapshot (safe disconnect); `Connection` destructor doesn't disconnect; `DrawOverlay` must filter by window; avoid self-capturing `shared_ptr` lambdas; `AddKeyHandler` handlers run from a snapshot, so removal does not cancel the current pass.
- **Data views**: source-index vs. visible-order coordinates; `Sort` rearranges + clears multi-select, `SortView` only reorders; `parent` is `weak_ptr`; row background via `node->bgColor`; `SetFilter`/`SetViewComparator` store lambdas; row height must be > 0.
- **Multi-line editor**: Tab indents; rich text is read-only; wrap-width change rebuilds all line layouts.
- **Scrollbar**: hosts reserve a gutter via `ShrunkWidthRatio`; idle shrink is **lazy**.
- **Drawer**: `SetContent` is the main content and `SetPanel` is the drawer panel; `SetPanelSize` is the outer size and the default 16 px padding eats into content; Permanent ignores `Close`; the scrim only works in Overlay+Modal, and `SetScrimOpacity(0)` still blocks clicks.
- **Window extras**: `Window` has no size/DPI-change signal; `StatusBar::AddPanel` has no click callback; taskbar COM failures are silent, and `FLASHW_CAPTION` does nothing for a custom title bar.
- **Accessibility/debug**: role drives exposed UIA Patterns; send debug commands with a timeout.
- **DSL (`ZufyUIDsl.h`, optional)**: `root()` takes any `Layout` subclass; `add()` dispatches on the container's real API (`GridLayout` requires `.cell(row,col,child)` or `dsl::Cell(...)`); null children (`nullptr` / empty `Ref`) are always ignored; `with()` takes member function pointers only — use `apply(lambda)` for multi-step logic; `WindowApp::run()` calls `Show()` (`Window::Create` does not show the window), so use `.hidden()` to start hidden.
###block_red_end

---

# Common defaults

| Item | Value |
|---|---|
| Root layout | `ColumnBox`, margin 20, spacing 10 |
| `Color` default | `(0,0,0,1)` |
| `Button` size | 120×36 |
| `ToggleSwitch` | 50×24 |
| `ScrollBar` width / `ShrunkWidthRatio` | 8 / 0.30 |
| `TabView` tab height / indicator | 34 / 2.5 |
| `Card` padding / radius | 12 / 8 |
| `ChartBase` size / palette | 420×260 / 8 colors |
| `PieChart` size | 320×260 |
| `TextEdit` font / size / tab | Consolas 14 / 320×160 / 4 |
| `Expander` header height / radius | 66 / 8 |
| `Window::DefaultBackdropColor` | `0xFFFFFFFF` (white) |

---

# Signal index

- Element: `MouseEnter/MouseLeave/MouseMove/MouseDown/MouseUp/Focused/Blurred/KeyDown/KeyUp/Char`
- Button: `Clicked/Toggled`; TextBox: `TextChanged/ReturnPressed`; TextEdit: `TextChanged/CursorPositionChanged/SelectionChanged`
- ComboBox: `SelectionChanged/DropDownOpened/DropDownClosed`; CheckBox: `Toggled/StateChanged`
- RadioButton: `CheckedChanged/Clicked`; RadioGroup: `SelectionChanged`; ToggleSwitch: `Toggled`
- Slider: `ValueChanged/SliderReleased`; NumberBox: `ValueChanged/TextChanged`; ProgressBar: `ValueChanged`
- ScrollViewer: `ScrollChanged`; SplitView: `SplitChanged`; TabView: `SelectionChanged/TabCloseRequested`
- ListView/TableView/TreeView: `SelectionChanged/ItemClicked(CellClicked)/ItemDoubleClicked/ItemRightClicked/…CheckStateChanged`
- Chart: `PointClicked/CategoryClicked`; PieChart: `SliceClicked`
- Drag & drop: element `DragEnter/DragOver/DragLeave/Drop`; window-level `Window::DragEnter/DragOver/DragLeave/Drop`; Expander: `ExpandedChanged`; SettingsList: `RowClicked`
- Window: `Activated/Deactivated/Closing/Closed/DeviceLost/RenderingError`
- Global: `UIZSignals::DrawOverlay/GlobalMouseDown/WindowActivated/WindowDeactivated/DeviceReset/ReloadAcrylic/Error`

---

# Third-party contributions

> This section sincerely records the planning, API ideas, interaction models and engineering experience contributed by the ZufyUI community fork maintained by **whrct22（gitee）**.
> Community repository: <https://gitee.com/whrct22/ZufyUI>. It states what was referenced, how it was rebuilt, what the official edition improved, and what was intentionally not adopted.

---

# Contribution overview and audit baseline

> **Referenced project**: the ZufyUI community fork maintained by **whrct22（gitee）**, licensed under MIT.
> **Upstream relationship**: the community fork evolved from the official mainline; both share official v1.29.1 (`d41ed868`) as a common ancestor.
> **Difference-report baseline**: at the 2026-12-18 audit, the official repository was v2.0.1 (`127e8a90`) and the community repository self-reported 2.115.8 (`a014ac39`), roughly 628 commits beyond the common ancestor.

The deepest contribution is not one individual control. The author continuously decomposed real desktop UI scenarios into discussable API shapes and boundary cases: popups, input routing, paged data, form validation, complex controls, drawing surfaces, vector resources and Windows 7 fallback. The official edition selected the parts compatible with its imperative C++, single StyleProvider, stable compatibility entry points and clear module layering, then reviewed and rebuilt them.

---

# Early contribution: window popup behaviour (v1.27.3)

**Idea from the original author**: a window is more than `Create/Show`. Popups also need placement, move bounds, owner follow, close reasons, vetoable close, caption-button state sync and a stable first frame.

**What the official edition adopted**: `Placement`, `MoveBounds`, `CloseReason`, `CloseRequested` / `CloseAccepted`, owner move bounds, responsive maximize/close buttons, and first-frame `RenderNowSync`. These behaviours were manually adapted from early commit `33c9d7e`, not copied by replacing the community window class.

**What the official edition later improved**: real crash analysis led to a message-stack keep-alive (`enable_shared_from_this` plus a `WndProc`-local `shared_ptr`), unregistering windows before `Closed` callbacks, and releasing the owner's Win32 mouse capture before `RunModal`. The community idea therefore became safer for Shell dialogs and synchronous destruction.

---

# The eight-layer adoption plan

**Idea from the original author**: do not think only in terms of “add another control”. Decompose modern UI into reusable layers: visual resources, input hit testing, popups, data, forms, professional controls, drawing surfaces and vector resources.

**How the official edition used it**: the community eight-layer plan became an official imperative checklist: three-stage `PaintOverride` and brushes/bitmaps, Flyout/RichToolTip, HitShape/InputLayers, DataGrid/ViewDataSource, common/form controls, professional controls, DrawSurface, VectorGeometry and SystemTray.

**Key boundary**: the planning method was adopted, not the whole community architecture. Every item had to satisfy the official imperative API, reuse the existing `StyleProvider`, preserve default Fluent visuals and avoid implicit bindings or declarative semantics.

---

# Modular engineering direction (v2.2.0)

**Idea provided by the community**: a large UI library should decompose implementations into responsibility modules, expose clear compile boundaries and evaluate optional modern-standard build routes so one edit does not force every consumer to recompile a monolith.

**How the official edition used it**: starting from the official aggregate headers as the only source baseline, v2.2.0 splits them into 43 responsibility headers plus `WindowAccessibility.inl`, arranges six one-way layers, and adds CMake `ZufyUI::*` targets, a five-TU link acceptance test and four optional C++20 named modules. Legacy aggregates remain usable and header-only stays the default.

**What was not copied**: declarative UI, StyleManager, ViewModel and other private composite controls from the community modules do not enter the main library. The official edition also copied no community implementation blocks; it re-established Core ownership of UIA/debug code, minimal includes, module caching and Windows SDK header-unit bridges. Thank you to the community for the modular engineering direction.

---

# Flyout / RichToolTip: ideas and lifecycle improvements

**Idea provided by the community**: a popup should own triggers, edge flipping, nesting, outside click, layered Esc close, focus restoration, Pin and dragging instead of making every control invent another top-level HWND.

**Official implementation**: manual `Flyout`, `Hover/Click/RightClick/Manual`, four-way placement, edge flipping, nesting, Pin, dragging, focus restoration and a passive click-through `RichToolTip`. Its surface paints from theme `Backdrop`, with no JSON or declarative node description.

**Official improvements**: the interactive PathPicker Flyout disables fade-in so a second open cannot remain at 65% opacity; the clock connects before first show; blank-area drag is driven directly by `WM_MOUSEMOVE`. For the crash where a button opened a modal Shell dialog, the old Flyout was released inside the nested message loop and the returning `OnMouseUp` dereferenced a dead `this`, the official edition added message-stack keep-alive and early registry removal.

---

# HitShape / InputLayers: a more accurate input model

**Idea provided by the community**: hit testing is not just rectangles. Transparent pixels, rounded shapes, ellipses, polygons and stacked layers all participate; modal, observer and pass-through layers should not be guessed by callers.

**Official implementation**: `HitShape` supports rounded rectangles, ellipses, polygons, Direct2D geometry and alpha masks. `InputLayers` manages `Modal/NonModal/PassThrough/Observe/Custom` routing on the UI thread and feeds `DrawSurface` Hover/Down/Up/Cancel handling.

**Official improvements**: paint, clipping and hit testing share one local-DIP geometry; a modal layer remains blocked outside regions; invisible, disabled and outgoing transition layers do not participate. This turns the idea into one unified drawing/clipping/routing/lifetime contract instead of one extra shape class.

---

# DataGrid / ViewDataSource: data-layer adoption

**Idea provided by the community**: tables need synchronous/asynchronous fetch, pages, sorting/filtering, writable cells, edit history and export, and those policies should not be welded into one concrete control.

**Official implementation**: pure C++ `ViewDataSource` / `DataGrid`, with synchronous rows, async pages, source column order, sorting/filtering, edit history, CSV import/export and Flyout cell editing. ListView/TableView/TreeView connect through explicit providers or binding methods.

**Improvement and boundary**: the official edition adopted only the imperative data-source interface, not ViewModel, property binding or declarative row definitions. Async batches use revision/lifetime checks so stale work cannot overwrite newer data; mutations still follow the existing `RenderGuard` serialization rules.

---

# Theme ideas: from StyleManager to official StyleProvider

**Idea provided by the community**: a theme is not a colour table. It needs resources, rules, templates, visual states, scopes and state mapping so applications can define their own visual language.

**What the official edition did not copy**: v2 already has a unique three-layer `StyleProvider` with resource/template/state resolution at app, window, element and part scope. Community `StyleManager` is a second parallel rule/scope model, so adopting it would create two theme systems. It was intentionally not merged.

**What the official edition absorbed**: the principle that every visual layer must be replaceable. The existing provider gained radial gradients, bitmaps, custom brushes, template measure/arrange/paint callbacks, three-stage Background/Content/Overlay `PaintOverride`, value-origin tracking and stricter cache keys. Controls still own drawing, animation, hit testing, scrolling and clipping; providers change visual values only.

---

# Common and form controls: adopt scenarios, rebuild quality

**Idea provided by the community**: modern applications need InfoBar/Notification, date/time, colour, shortcut recorder, search, tags, pagination, rating, skeleton, stepper, NavigationView, FormField and related pieces instead of rebuilding them in every app.

**Official scope**: information notices, date/time/calendar/range, colour palette, shortcut, search/autocomplete, tags/badges, notifications, pagination, rating, skeleton, stepper, navigation, empty state, Toast/TeachingTip, FormField and SystemTray, while keeping official naming, signals and StyleProvider.

**Official improvements**: Notification close glyphs have no normal fill, deepen on hover and close on mouse-down; NavigationView uses a single-column rounded-button TreeView; form grids honour finite parent width so Date/Color/Tag/Search do not widen pages sideways. The community supplied scenarios and control inventory; the official edition rebuilt the visual details and default Fluent feel.

---

# PathPicker / FileDropZone: real Shell and specific validation

**Idea provided by the community**: path/file input is more than one TextBox. It needs file/folder/save modes, filters, multi-select, drops, error states and business validation.

**Official implementation**: `PathPicker` invokes the real `FileDialog` Shell API from its right-hand button, accepts drops and offers Cancel/Apply plus a persistent drop Flyout. `FileDropZone` returns extension, count limit and file/folder policy to the caller.

**Official improvements**: generic “invalid path” became structured `ValidationError` values for Empty, InvalidCharacters, NotFound, TypeMismatch and IoError, each with specific text. `SetAllowEmpty` supports workflows where blank is meaningful. The Shell owner is the main window; the topmost Flyout hides first, restores afterwards, and Cancel/Apply close it while bringing the main window back with `ShowActivate(All)`.

---

# Breadcrumb: a generic path language from the address-bar idea

**Idea provided by the original author**: an address bar needs segments, separators, long-path elision, an overflow menu and blank-area editing without forcing users to find a separate edit button.

**How the official edition transformed it**: while following the community Breadcrumb direction, the official edition also matched the ZExplorer address-bar shape and removed the filesystem dependency: `SetPathCodec` injects text ↔ logical-segment parsing/formatting and `SetPathValidator` injects arbitrary validation.

**Official improvements**: clicking a segment navigates; only the trailing blank area enters editing; the first edit exposes the full path instead of one letter; leading icon/text are replaceable; errors are queryable; non-filesystem paths such as `::` work. It borrows the generic-address-bar intent and produces an independent official API and interaction.

---

# DatePicker / TimePicker: from basic controls to complete interaction

**Idea provided by the community**: dates and times need dedicated year/month/day and hour/minute/second editing, ranges, precision and accessible display rather than concatenating TextBox strings.

**Official implementation**: DatePicker provides 6×7 days, 4×3 month previews, 12-year pages and numeric year input. TimePicker provides a large preview, equal-width time fields and a Now/Cancel/Apply row.

**Official improvements**: Year/Month/Day precision plus full date bounds; Hour/Minute/Second precision plus full time bounds; unavailable cells are blank, navigation disables at limits, invalid submits are rejected; layer switches clip, scale and slide with outgoing layers excluded from hit testing. The year snapshot later had to refresh `childrenView_` immediately for first-frame state, and deterministic animation-clock regressions were added.

---

# DrawSurface / VectorGeometry: drawing and vector resources

**Idea provided by the community**: self-drawn UI should not make every app repeat background/content/overlay layers, state transitions and hit testing; vector support also should not imply declarative UI.

**Official implementation**: `DrawSurface` offers imperative C++ layers, five `VisualState` fills, direct current-to-target blending, rectangle/rounded/ellipse/line/polyline/polygon/path/text/image/custom layers and shared hit geometry through `InputLayers`. `VectorGeometry` provides SVG path-data parsing, normalized paths, Boolean operations and length queries.

**Improvement and boundary**: the official edition did not import the complete community timeline, designer, SVG hot compiler or declarative node tree. It kept only the imperative drawing-surface and vector-resource core, while ensuring providers cannot change clipping, hit testing or state interpolation.

---

# Professional controls: keep general capabilities, remove private composites

**Idea provided by the community**: real desktop apps need logs, code, terminal, hex, JSON, Markdown, image viewing, docking, Ribbon, diagrams and a WebView host, with APIs as independent from one application as possible.

**Retained by the official edition**: `LogViewer`, `CodeEditor`, `TerminalView`, `HexView`, `JsonViewer`, Markdown/Editor, `ImageViewer`, `DockingManager`, `RibbonBar`, `DiagramCanvas` and the WebView2 host adapter.

**Removed or deferred**: PropertyGrid, VirtualTreeGrid, Timeline, DiffViewer, CommandPalette and CommandBar are private/highly composite strategies and are not official mainline API. FileExplorer became a separately planned ZExplorer-style extension. The official edition also fixed inline code, DiagramCanvas text padding/alignment, and CodeEditor current-line versus selection colours.

---

# Declarative companion and tools (v2.6.0)

Thank you to **whrct22（gitee）** for the [ZufyUI community fork](https://gitee.com/whrct22/ZufyUI) (MIT). The reference revision was `21dfaf833366f95c8a86f5a3da127eeb2be49b2e`. Earlier chapters describe the choices made for each historical release.

We ported and adapted the `zufyui.ui.v1` format, modules, tokens, responsive layout, ViewModel bindings, commands and hot reload. Community work also informed the editor, live preview, MCP inspection and the backup and migration model for settings. We integrated selected work through optional headers and separate tools, keeping the imperative widgets independently usable.

---

# Core and tooling boundaries

- **Windows 7/8/11 multi-backend fallback**: explicitly deferred; ordinary Direct2D, software DC and GDI/DIB routes are not mixed into the current modern composition mainline.
- **Community StyleManager / Design scopes**: the official edition keeps one three-layer StyleProvider rather than maintaining two style systems.
- **The full IDE/MCP/code-generation toolchain**: not merged as runtime library API.

---

# Quality improvements and giving back

The relationship is not one-way. While auditing what to adopt, confirmed community issues were recorded in `docs/community-feedback.md` for later upstream issue reports.

**Confirmed feedback item**: community `IDataObject::SetData` did not release `STGMEDIUM` when `fRelease=TRUE` on unsupported-format or `tymed`-mismatch error paths. That violates the Windows COM ownership contract and can leak HGLOBAL. The official port funnels every branch through release handling, including supported-format, storage mismatch, invalid handle and lock failure paths.

**v2.1.1 two-way fix**: after the official issue was reported, the community fork fixed this boundary in commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`. In v2.1.1 the official edition reviewed that fix, shaped it as function-scoped RAII and added independent assertions for null `FORMATETC`, `tymed` mismatch, undersized buffers, `fRelease=FALSE` and the success path. Thank you, **whrct22（gitee）**, for the quick fix and continued community feedback (<https://gitee.com/whrct22/ZufyUI>, MIT).

**Further hardening after adoption**: message-stack keep-alive fixes nested-modal UAF; windows leave the registry before destruction callbacks; Flyout connects its clock before showing, PathPicker disables fade-in and drives dragging directly; DatePicker refreshes snapshots immediately; every core fix comes with real regression assertions rather than “it compiles”.

---

# Sources, licence and acknowledgement

> **Referenced project**: ZufyUI community fork maintained by whrct22（gitee）: <https://gitee.com/whrct22/ZufyUI>.
>
> **Licence**: MIT. The community fork carries the upstream MIT licence (`Copyright (c) 2026 zhc9968`); this project preserves that licence and records sources in `LICENSE` and `THIRD_PARTY_NOTICES.md`.
>
> **Early commit**: the v1.27.3 popup work corresponds to `33c9d7e8c1608f850b6bb31da1692084a71a5721`; the v2.1.0 sync reviewed the community mainline at audit time rather than importing one monolithic commit.
>
> **Acknowledgement**: thank **whrct22（gitee）** for maintaining the community fork, mapping a large range of desktop UI scenarios and sharing the ideas publicly. The official edition keeps attribution; where this description and repository history differ, `THIRD_PARTY_NOTICES.md` and the community repository history are authoritative.
