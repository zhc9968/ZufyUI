<div class="zf-readme-hero" align="center">
  <h1 class="zf-readme-name" align="center">ZufyUI</h1>
  <p class="zf-readme-lead"><strong>What other UI libraries wouldn't dare to build — in a handful of headers.</strong><br>Header-only · no custom runtime · native Direct2D + DirectComposition · two-level caching and dirty-rect presentation</p>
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
      <li><img class="zf-readme-point-icon" src="docs/images/icons/header-only.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>A handful of headers, ready to draw:</strong><span>no library <code>.cpp</code>, no custom runtime, no third-party UI dependency.</span></div></li>
      <li><img class="zf-readme-point-icon" src="docs/images/icons/provider-layers.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>Your brand doesn't have to look like someone else's:</strong><span>rewrite corners, borders, gradients, backgrounds and painting; interactions and motion stay intact.</span></div></li>
      <li><img class="zf-readme-point-icon" src="docs/images/icons/native-window.svg" alt="" width="40" height="40"><div class="zf-readme-point-copy"><strong>Web pages, cameras and external apps, seated at the same desktop:</strong><span>WebView2, third-party controls and out-of-process windows become part of layout.</span></div></li>
    </ul>
  </div>
  <blockquote class="zf-readme-claim">
    <p><strong>It doesn't imitate WinUI; it puts native Windows capabilities to work.</strong></p>
  </blockquote>
</div>

## Project scope

ZufyUI is a **C++20, header-only desktop UI framework for Windows 10 and 11**. Controls and windows are built directly on Direct2D 1.1, DirectWrite and DirectComposition, with no Qt, MFC, WebView or third-party UI library dependency.

- **Distribution**: add `src/include` to the include path and include the headers. The main library has no `.cpp` to compile, no custom runtime and no third-party dependency. Windows libraries are auto-linked by `#pragma comment(lib, ...)` in the headers.
- **Programming model**: imperative C++ APIs. Controls are owned by `std::shared_ptr<T>`, mounted through `AddChild`, and connected through signals. Windows, layout, painting and input follow one UI-thread contract. The optional DSL is construction sugar only: no bindings, ViewModel or declarative node tree.
- **Boundary between appearance and behaviour**: Fluent is the default. `StyleProvider` can replace resources, templates, state styles, gradients, bitmaps, custom brushes and three-stage custom painting, while layout, hit-testing, dragging, animation, scrolling and clipping remain owned by the control logic.
- **Native Windows capabilities**: Acrylic / Mica, Per-Monitor V2 DPI, title bars, menus, tray, taskbar, system dialogs, OLE drag-and-drop, UIA, capture protection and borderless fullscreen are implemented in the library.

## Core capabilities

> ZufyUI's default theme is **Fluent Design**. **Gallery** is the name of the repository's demo application, not a theme. The feature images below come from real Demo captures, with only explanatory typography, frames and necessary scaling added; controls are not redrawn. Some captures disable the window backdrop to isolate desktop wallpaper, while the Demo still enables Acrylic by default. Interface text inside the Demo captures is currently Simplified Chinese.

| Area | Implemented capabilities |
| --- | --- |
| **Rendering and layout** | Direct2D 1.1 + DirectWrite + DirectComposition; Per-Monitor V2 DPI; `ColumnBox` / `RowBox` / `GridLayout`, explicit sizing and Fill, `ScrollViewer` scroll chaining and `PageHost` transitions; **two-level caching across per-element offscreen bitmaps and retained swap-chain/DWM composition**, PaintPlan metadata diffs, clip/transform-aware damage rectangles, unchanged-frame skipping, clip-aware animation, GPU / WARP selection and FrameStats. |
| **Basic and input controls** | `Label`, `Button` (icons, arbitrary content, drop modes), `TextBox` (selection, clipboard, undo, IME, password, drag-and-drop), `TextEdit` (incremental editing and viewport virtualization), `ComboBox`, `CheckBox`, `RadioButton`, `ToggleSwitch`, `Slider`, `NumberBox`, `ProgressBar` / `ProgressRing`, `ScrollViewer` / `ScrollBar`. |
| **Containers and overlays** | `Card`, `LayoutHost`, `Page`, `PageHost`, `TabView`, `SplitView`, `Drawer`, `Expander`, `SettingsList`, `Flyout`, `ToolTip` / `RichToolTip`, `Menu`, `MessageBox`, `InfoBar` and `Notification`. |
| **Images, text and documents** | `Image` / `ImageManager` and WIC device cache; `TextEdit` / `CodeEditor` (incremental editing and viewport virtualization), `MarkdownView`, `JsonViewer`, `ImageViewer` and `DiagramCanvas`. |
| **Input, accessibility and diagnostics** | Mouse, keyboard, IME and drag-and-drop input; UIA roles and patterns; `AutomationId`; debug channel, element-tree dump, FrameStats and out-of-process `ZufyUIDebugger` with error logs. |
| **Engineering** | One-way module layers, compatible aggregate headers, CMake `INTERFACE` targets, five-TU cross-module link validation and optional MSVC C++20 named modules; ten independent test modules, shared PCH, parallel test scripts and a static documentation generator. |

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

> These are snapshots for `v2.5.1` on Windows 11 with the local MSVC Release toolchain. Binary size, memory, test counts, compile times and documentation page counts change between releases; re-measure them and update the [version-sensitive data and release recheck checklist](docs/RELEASE_METRICS.en.md) for every release. The Task Manager comparison remains the same-scope capture from the `v2.4.1` presentation architecture release; `v2.5.1` continues that main path and completes multi-rectangle planning, masked replay and transparent-hover boundaries.

| Metric | Observed | Measurement scope |
| --- | --- | --- |
| **Demo Release binary** | **4,091.0 KiB** (4,189,184 bytes, about 3.995 MiB) | `ZufyUI.exe` from `Release / x64`. The Demo exercises virtually all public controls and major feature paths, so it is the practical near-full-linkage upper-bound sample for this release. |
| **Selective-linkage range** | Core smoke **36.5 KiB**; All smoke **643.5 KiB** | CMake link probes built with the same `Release / x64` toolchain. ZufyUI is header-only and has no fixed `ZufyUI.dll` or `.lib` footprint; the resulting EXE depends on the used modules plus CRT and Windows imports. The executable includes system import thunks and a small program entry point. |
| **Demo mean memory** | **147.76–152.43 MB Working Set** (20-sample mean **151.73 MB**) | Main `ZufyUI.exe` process in its default 1000×700 logical window, which is **2000×1400** pixels at **DPI 200%**, with Acrylic enabled and WebView2 closed. Private Bytes averaged 178.70 MB over the same samples; external processes such as WebView2 are excluded. At 200% scaling, the same logical surface has four times the raster pixel count of 100%, increasing Direct2D / DirectComposition surface and offscreen-cache pressure. This is not a minimum-memory guarantee. |
| **Task Manager old/new progress-ring snapshots** | Old `v2.3.8`: DWM GPU **49.9%**, ZufyUI GPU **8.1%**, total GPU **58%**, DWM memory **230.8 MB**, ZufyUI memory **144.1 MB**, CPU **1.1% / 0.8%**; new `v2.4.1`: DWM GPU **12.1%**, ZufyUI GPU **4.9%**, total GPU **17%**, DWM memory **190.2 MB**, ZufyUI memory **135.0 MB**, CPU **1.1% / 0.3%** | Same-level Windows 11 Task Manager process-column captures on the progress-ring page, 1000×700 logical window, DPI 200%, Acrylic: DWM GPU **−75.8%**, total GPU **−70.7%**, DWM memory **−17.6%**; ZufyUI GPU **−39.5%**, memory **−6.3%**, CPU **−62.5%**. An earlier generic performance-counter result that reported DWM GPU as 73%→72% did not match Task Manager’s per-process scope and is withdrawn. |

Task Manager’s per-process GPU columns expose the compositor and application cost directly, which is the clearest acceptance view for this render optimization: partial dirty-rect Present substantially reduces both app rendering and DWM composition pressure. These are steady-state readings on the same machine, page, window geometry, backdrop and comparable desktop load, not minimum-footprint guarantees across hardware.

This release's compile benchmark on the same toolchain: 671 ms warm test-cache preparation, 11.550 s PCH-backed single-module compile, 13.502 s clean Core probe and 19.191 s aggregate Widgets probe (29.6% reduction in Core-focused inclusion time). All figures are regression baselines for this version, not universal guarantees across hardware.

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
```

Build Demo, Debugger and tests in one command:

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64
```

Build only the Demo:

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64 -SkipDebugger -SkipTests
```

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
- **CMake**: exposes `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All` interface targets without requiring a prebuilt library.
- **Optional named modules**: `tools/build_modules.ps1` builds `ZufyUI.Core / Widgets / Data / Professional` header units on MSVC; the default header-only route does not depend on them.
- **Project scripts**: `tools/build.ps1` runs BOM checks, Demo, Debugger and tests; `tools/run_tests.ps1` builds and runs ten modules in parallel; `tools/check_repo.ps1` runs static gates; `tools/package_demo.ps1` packages the GitHub Release Demo.
- **Directory guide**: full folder responsibilities, script arguments and build/test/cache layout are in [Engineering, scripts and project layout](docs/ENGINEERING.en.md).

ASCII-only export for non-BOM environments:

```powershell
python tools/export_ascii.py --force
```

Output is written to ignored `temp/ascii/`, preserving runtime strings with escapes.

## Quality and verification

`v2.5.1` makes multiple dirty rectangles active in partial presentation: up to four disjoint physical rectangles are planned by default, replayed once through a geometry mask and submitted through one `Present1`. Whole-request priority, unknown Overlay unsubscription, swap-chain baselines and cache-failure recovery are tightened as well. Transparent `Label / Layout / PageHost / ScrollViewer` roots no longer become full-view damage when the pointer crosses blank margins, fixing the area fallback between navigation and content on the Window properties page.

| Check | Result |
| --- | --- |
| `Release / x64` | Demo + `ZufyUIDebugger` built; ten modules, **17,685 assertions / 0 failures** (`test_async` 7,127, `test_controls` 898, `test_data_editing` 284, `test_style_safety` 8,379) |
| Demo page check | `--verify-lazy-pages` passed 30/30 pages |
| Extended matrix | `Release/Debug × x64/x86` all built and ran the complete tests, passing **17,685 assertions / 0 failures** per configuration, **70,740 total** |
| Module/system specials | Multi-RECT `Present1`, Direct2D geometry masks, swap-chain resize and hover routing touched system and public-header boundaries, triggering the full four-configuration matrix; CMake Core/Data/All smoke, five-TU multi-TU and x64 Release C++20 named modules all passed |
| Documentation gate | 328 HTML pages and 0 broken internal links; bilingual API block parity, BOM, dependency graph and script syntax pass |

This release's x64 Release compile benchmark: 671 ms warm test-cache preparation, 11.550 s PCH-backed single-module compile, 13.502 s clean Core probe and 19.191 s aggregate Widgets probe (29.6% reduction in Core-focused inclusion time).

These are automated results for the current repository and toolchain. They are not exhaustive coverage of every GPU, DPI, Windows build, IME, touch/pen device or long-running scenario.

## Known limitations and fit

| Good fit | Less suitable |
| --- | --- |
| Native Windows tools that need custom painting, rich data views or charts | Cross-platform applications targeting macOS / Linux |
| Products that need consistent control behaviour with per-brand or per-product visual re-theming | Declarative MVVM, responsive layout or Web DOM/CSS semantics |
| Distribution as source with no custom framework runtime or third-party UI dependency | Official builds requiring Windows 7 / 8 fallback rendering |
| Embedding WebView2, cameras, third-party HWNDs or out-of-process windows in one layout | Arbitrary layering of external HWNDs under in-window overlays, or non-rectangular clipping |

### Boundaries

- **Platform and toolchain**: the official mainline targets Windows 10 / 11 and C++20 MSVC. Windows 7 / 8 compatibility is maintained separately by the community fork and is not part of the official mainline.
- **Threading**: ZufyUI is a single-UI-thread imperative framework. Background threads submit updates through signals or UI queues; they do not mutate the window tree directly.
- **Provider boundary**: `StyleProvider` owns visual resources, templates, states and paint passes. It cannot replace layout, hit-testing, animation state machines, scrolling or clipping logic.
- **HwndView / airspace**: `HwndView` uses an owned top-level host, so it sits above ZufyUI content and cannot be covered by in-window dropdowns or tooltips. Clipping uses a window region, not arbitrary alpha or path clipping. Cross-process `SetParent` couples input queues and should be used only when necessary.
- **WebView2 sample dependency**: the WebView2 sample requires an installed WebView2 Runtime and carries `WebView2Loader.dll` in the Demo / Release package. If the runtime is missing or Controller creation fails, the Demo shows its fallback. The main library does not link WebView2.
- **Text and rich content**: `TextEdit` targets large plain-text editing and read-only CodeEditor workloads with incremental edits and viewport virtualization; it is not a full rich-text layout engine. Markdown and syntax highlighting are separate controls.
- **Accessibility and validation scope**: core controls expose UIA patterns, while custom controls and third-party HWNDs own their accessibility semantics. The automated matrix does not cover every hardware or system combination.

## Versions and releases

> Current version: **2.5.1**. The single source of truth is `ZufyUI_VERSION_STRING` in `src/include/ZufyUI/core/Foundation.h`. Full history: [CHANGELOG.en.md](CHANGELOG.en.md).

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

- `ZufyUI-v<version>-win64.zip`: `ZufyUI.exe`, `WebView2Loader.dll`, README, `LICENSE`, `THIRD_PARTY_NOTICES.md` and WebView2 `LICENSE` / `NOTICE`.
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

## Third-party code and acknowledgements

- **Microsoft WebView2 SDK (Demo only)**: the Demo bundles the official `WebView2.h` and x64/x86 `WebView2Loader.dll` from Microsoft.Web.WebView2 `1.0.3967.48` under `src/demo/third_party/webview2/`. The main library headers and user static/dynamic builds do not depend on this SDK. See [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md) and the SDK's `LICENSE.txt` / `NOTICE.txt`.
- **Modularization direction**: the v2.2.0 responsibility split, compatibility aggregates and optional C++20 modules evaluation were informed by the ZufyUI community fork maintained by **whrct22（gitee）** (<https://gitee.com/whrct22/ZufyUI>, MIT). The official edition split and verified its own source and introduced no declarative UI, StyleManager, ViewModel or responsive-layout route. **Thank you, whrct22（gitee）, for the engineering contribution.**
- **Drag-and-drop boundary fix**: v2.1.1's `IDataObject::SetData` error-path `STGMEDIUM` release was referenced from community commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`, then rewritten as function-scoped RAII with independent regression assertions.
- **v2.1.0 community capability sync**: the API shapes and interaction design for Flyout / RichToolTip, HitShape / InputLayers, DataGrid / ViewDataSource, form/common/professional controls, DrawSurface / VectorGeometry, SystemTray and PathPicker / FileDropZone were manually adapted from ideas in **whrct22（gitee）**'s community fork. No community code was imported wholesale, and the official mainline retained its imperative structure and Provider architecture.

Full sources, authors, licences and adaptation scope are recorded in [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md).

## License

ZufyUI was originally named `ZUI` and is released under the **MIT License**. See [LICENSE](https://github.com/zhc9968/ZufyUI/blob/master/LICENSE).
