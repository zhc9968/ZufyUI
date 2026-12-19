# ZufyUI

**A few MB light, native-composition fast.** A header-only, zero-dependency C++20 Windows UI framework built directly on Direct2D 1.1 + DirectComposition.

- **No Qt packaging baggage, no Electron memory tax.** A handful of headers; `#include` and go — application projects link no third-party libraries.
- **WinUI 3 / Fluent Design language.** Acrylic / Mica, rounded corners, layered shadows, accent colour and motion for a native Windows 11 look.
- **Not limited to Fluent.** A three-layer resource/template/state `StyleProvider` can replace colours, gradients, corners, borders, fonts and templates at app, window, control and part scope while preserving the original animation, hit-testing, layout, scrolling and clipping logic.
- **Embed native content.** `HwndView` hosts WebView2, cameras, third-party controls and even out-of-process HWNDs inside the layout (cross-process, region-clipped, moves with the window).
- **Native window capabilities.** App-wide or per-window capture protection, plus restored borderless monitor fullscreen.


**👉 [Download the release demo](https://github.com/zhc9968/ZufyUI/releases)** · [Gitee Releases](https://gitee.com/zhc9968/ZufyUI/releases) · [Online API](https://zhc9968.github.io/ZufyUI/docs/en/api/) · [简体中文](README.md) · MIT

![ZufyUI Demo](docs/images/demo-main.png)


## Quick start

> Goal: **get your first window on screen within 10 minutes** and know which chapter to read next. Follow the steps below.

**Step 0: setup (header-only, zero build config)**
- Add `src/include` to your **include path** (all public headers such as `ZufyUI.h`, `ZufyUIWidgets.h`, `ZDataViewer.h`, `ZufyUICharts.h`, `ZufyUIWindowTool.h`, `ZufyUIDragDrop.h` live there); **nothing to compile**, no third-party deps.
- All required system libs are auto-linked via `#pragma comment(lib, ...)` (complete list under Requirements).
- GUI entry point: **`wWinMain` + `/SUBSYSTEM:WINDOWS`**.
- If your environment dislikes BOM / non-ASCII sources, run the [ASCII-only export](#ascii-only-export) and use the headers in `temp/ascii`.
- **⚠ Entry point pitfall**: if you insist on `int main()`, set `/SUBSYSTEM:CONSOLE`, or add `#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")`, otherwise the linker won't find an entry point.

**Step 1: minimal window + a button + a toggle**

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

    auto btn = std::make_shared<Button>(L"Click me");
    btn->Connect(btn->Clicked, []() {
        MessageBoxW(nullptr, L"Hello ZufyUI!", L"Info", MB_OK);
    });

    auto toggle = std::make_shared<ToggleSwitch>(false);
    auto state = std::make_shared<Label>(L"Switch: off");
    toggle->Connect(toggle->Toggled, [state](bool on) {
        state->SetText(on ? L"Switch: on" : L"Switch: off");
    });

    row->AddChild(btn);
    row->AddChild(toggle);
    row->AddChild(state);
    root->AddChild(row);

    win.Run();
    return 0;
}
```

Key points (what each step does):

- `Window::Create` creates the window, initializes Direct2D, applies the background, and generates a default root `ColumnBox` (margin 20, spacing 10);
- Create controls with `std::make_shared<T>()` and attach them with `AddChild`; **a parent owns its children via `shared_ptr`**;
- Bind events with `Connect(signal, slot)`; connections auto-disconnect when the receiver (control/window) is destroyed; use `ConnectWeak` when the receiver needs weak lifetime;
- `win.Run()` enters the message loop; all windows/controls live on the **same UI thread**.
- **⚠ Units**: coordinates/sizes are **DIP** (not physical pixels); the framework handles DPI snapping, so you don't.

Result (that exact code above):

![Quick start: a window + a button + a toggle](docs/images/quickstart.png)

**Steps 2 / 3: change the background, change the title bar**

**Step 2: change the background.** Only three backdrop layers exist — `None / Acrylic / Mica` — with an ARGB tint composited on top:

```cpp
win.SetBackdrop(Backdrop::Mica, 0x00000000);   // Mica + fully transparent tint
```

![Backdrop: manual Mica](docs/images/backdrop-mica.png)

**Step 3: a custom title bar.** Swap the title bar (plus switch to Mica so it stands out):

```cpp
#include "ZufyUIWindowTool.h"   // DefaultTitleBar lives here

auto bar = std::make_shared<DefaultTitleBar>();
win.SetCustomTitleBar(bar);
win.SetBackdrop(Backdrop::Mica, 0x00000000);   // also switch to Mica
```

![Custom title bar](docs/images/custom-titlebar.png)

**Step 4: what to read next**
- Layout & controls overview: [API Reference · Layout / Basic controls](https://zhc9968.github.io/ZufyUI/docs/en/api/)
- Data UI (list / table / tree): the "Data views" chapter
- Charts: the "Charts" chapter (`BarChart` / `LineChart` / `PieChart`)
- Window extras (title bar / tray / system dialogs): the "Window extras" chapter
- Accessibility & debug/automation: the "Accessibility & Debug Channel" chapter

**Three things to always remember**
1. **DIP**: all sizes/coordinates are DIP — no manual DPI math.
2. **`shared_ptr` = ownership**: own controls with `make_shared`, attach with `AddChild`; dropping the only `shared_ptr` destroys it.
3. **Entry point / subsystem**: `wWinMain` + `/SUBSYSTEM:WINDOWS` (or the "Entry point pitfall" above).


## Feature overview

> Every major capability currently implemented, grouped by module. API details, defaults and pitfalls are in the [online API reference](https://zhc9968.github.io/ZufyUI/docs/en/api/) ([source](docs/src/API.en.md)); per-item changes are in [CHANGELOG.en.md](CHANGELOG.en.md).

<details>
<summary>Show the full module list (layout / controls / data views / charts / theme / native embedding ...)</summary>

### Framework & rendering

- **Header-only / zero third-party dependencies**: just include the `.h` files — no library `.cpp` to build, no Qt / MFC / third-party dependency; all system libraries are linked via in-library `#pragma comment(lib, ...)` (complete list under Requirements).
- **Direct2D 1.1 + DirectWrite + DirectComposition**: DXGI flip-model composition; the main window uses `WS_EX_NOREDIRECTIONBITMAP`; geometry, text and images are drawn on the GPU.
- **Selectable render driver**: `Auto` (hardware first, fall back to WARP) / `Hardware` / `WARP`, chosen before device creation. WARP reduces application-side driver memory, but DWM/Compositor may still use the GPU.
- **Backdrops**: none / **Acrylic** (several presets, with adjustable blur/saturation/brightness/noise) / **Mica**, with optional `tint`; window corners follow the system (DWM rounding on Windows 11, square on Windows 10), with no public corner API.
- **Per-element offscreen caching**: on by default, can be disabled per element; bleed keeps shadows/borders from being clipped; `ReleaseDeviceResourcesRecursive()` releases a whole subtree; automatic recovery after device loss.
- **High DPI**: Per-Monitor V2, `WM_DPICHANGED`, DIP coordinates, `Snap()` to physical pixels; cursor/hover/IME candidate geometry use the same scale.
- **Frame-rate limit**: per-window `SetFrameRateLimit` plus a global default.

- **Nonblocking Present / high-refresh pacing**: `SetNonBlockingPresent` + `SetDisplayFramePacing`; off by default, on for menus by default.
- **Private fonts**: `FontManager::SetAppFontCollection` installs a DirectWrite collection before any format/layout is created.
- **Built-in diagnostics**: frame stats, repaint / layout / cache / draw TopN, unified `detail::Log`, `UIZSignals::Error`.

### Layout

- **Three layout containers**: `ColumnBox` (vertical), `RowBox` (horizontal), `GridLayout` (rows/columns, row/column spans, row/column stretch weights, alignment).
- **Sizing semantics**: explicit `SetWidth/Height`, `min/max`, `SetFillWidth/SetFillHeight`, horizontal/vertical stretch weights (distribute leftover), `margin` / `padding` / `spacing`; an explicit Grid width/height also constrains cell measurement.
- **Overflow scrolls**: content is **not shrunk** when space runs out — the outer `ScrollViewer` scrolls (desktop-UI semantics).
- **Dynamic layout**: `InvalidateLayout()` bubbles, Measure/Arrange dirty flags, visibility changes re-layout automatically; `LayoutParticipation` lets an element opt out of layout.
- **Container controls**: `Card` (rounded corners/border/hover/optional shadow), `LayoutHost` (single-slot), `Page` (`SetScrollableContent` makes a whole page scrollable in one line), `PageHost` (page transitions: four directions, three easings, configurable duration; delayed hidden-page cache release).
- **Clipping**: `SetClipRect` / `GetClipRect`; `ScrollViewer` viewport and nested ancestor clips compose.

### Basic controls

- **Label**: multi-line/wrap/ellipsis/max lines, horizontal & vertical alignment, font and colours, inline child controls, leading icon, image + `SetImageFit`, automatic tooltip when elided. Ellipsis decisions use a 0.5 DIP tolerance.
- **Button**: text/icon, hover/pressed/disabled, `Clicked`; auto-widens to its text (can be disabled); rich/arbitrary content (`GetLabel()->AddChild` / `SetContent`); drop 2x2 (`SetDropWriteBack` x `SetDropOpenOnClick`, single-select menu, `DropSelected` / `DropMenuOpened`); `CaptionButton` for minimize/maximize/close/Pin.
- **TextBox**: placeholder, password mode, max length, read-only, selection/caret, copy/cut/paste, undo, IME composition & candidate positioning, UTF-16 surrogate pairs, drag & drop, shift+click.
- **TextEdit**: multi-line editor / read-only viewer, standard undo/redo (restores selection and caret), Tab indentation, scrolling, read-only rich text `TextRun`.
- **ComboBox**: editable, filtering (`SetFilterEnabled`), source vs visible index, max visible items, disabled items, keyboard navigation, chevron expand animation, lazily connected global `DrawOverlay`.
- **CheckBox / RadioButton / RadioGroup**: checked, indeterminate, labels, radio groups, button style.
- **ToggleSwitch**: click toggles on mouse-up; press-drag left/right makes the knob follow the pointer and commits by drag progress; duration-driven ease-in-out (0.18 s default); mouse, keyboard and code paths behave consistently.
- **Slider**: range/step/snap, track/fill/thumb colours, dragging, UIA `RangeValue`; normal dragging is immediate, click/snap eases the display value; `GetDisplayValue()` exposes the animated value.
- **NumberBox**: range/step/decimals, invalid-text error state, mouse-wheel adjustment, step/clear buttons (fire on press), `ResetToDefault`.
- **ProgressBar / ProgressRing**: determinate/indeterminate, percentage text, value animation, theme colours.
- **ScrollViewer / ScrollBar**: horizontal/vertical scrolling, smooth scrolling, scroll chaining (hands the wheel back to the parent at the edge), scrollbar `Auto/Visible/Hidden`, content margin, two-pass measure, lazy idle shrinking.
- **SplitView**: draggable split, edge-threshold collapse/expand (overlay hint + easing), collapse button, minimum extent.
- **Drawer**: left/right/top/bottom; Overlay (rounded scrim) / Push (content yields) / Permanent (always open); rounded panel, border, real shadow; Esc/outside-click dismiss (`Window::AddKeyHandler`).
- **TabView**: tabs can be any `Label` (with icon), closable tabs + `TabCloseRequested`, animated indicator, internal `PageHost` transition.
- **Expander**: collapsible card (title/subtitle/icon), smoothstep height animation, rotating arrow, header hover highlight; content is pre-measured before the first expand, survives collapse/re-expand, and clips with bleed.
- **SettingsList**: settings rows (title/description/right-hand control).
- **MenuBar / StatusBar**: VS-style top menu bar, bottom left/right status panels (icon + text).
- **ToolTip / ContextMenu**: automatic tooltip for elided text; element-level and window-level context menus (fixed or factory-built).

### Images & icons

- **Image / ImageManager**: load from file / memory / resource / `HICON` (WIC decode), cached per render device and rebuilt after device loss.
- **Image display**: `Label::SetImage` + `SetImageFit` (fully visible / uniform scale), draggable out to Explorer; the same `Image` can be used for window and tray icons.
- **FontIcon / Icon**: icon-font glyph control with a built-in `Icon` enum, configurable size and colour.

### Data views

- **ListView**: viewport virtualization + Label pooling; `SelectionMode` (Single / Extended / Multi / None) and a multi-selection signal; checkboxes; rich items via `AddItemWidget`; hide/filter/sort (source index vs visible order); `ScrollToItem`; empty-state text; row/item tooltips; double-click signal.
- **TableView**: multiple columns, header (visibility/height/colours), cell colours and rich cells, checkboxes, row height/column width, scrolling; cell double-click signal.
- **TreeView**: hierarchy, multiple columns, expand/collapse, checkboxes (recursive/shallow/three-state `Unchecked / PartiallyChecked / Checked`), filter/search, sort, `ScrollToNode`, node background/tooltip, `BeginUpdate/EndUpdate` batching, default expand depth, double-click signal; `SetButtonMode(true)` switches to a single-column rounded-button tree with no header, grid or outer border for navigation surfaces such as NavigationView.

### Charts

- **ChartBase**: multiple series/categories, palette, automatic or fixed value-axis range, tick count/step, value format (decimals/prefix/suffix), horizontal/vertical grid, legend, value/category labels, sticky axes, horizontal/vertical reference lines, entrance animation, pan/zoom, scrollbars, selected category.
- **BarChart**: vertical/horizontal, grouped/stacked/percent-stacked/overlapped, bar/group gaps, rounded corners, outline, per-bar colours.
- **LineChart**: lines, smoothing, dashed lines, markers (shape/size), area fill (alpha), multiple series.
- **PieChart**: pie/donut (`SetDonut`), start angle/clockwise/slice gap, label modes, legend, zoom, slice hit-testing.
- All charts honour `SetFillWidth/Height`; without constraints they fall back to `420×260` (`320×260` for pie).

### Menus & popups

- **Menu / MenuItem / MenuWindow**: normal items, check items, radio check items, separators, submenus, callback/toggle callbacks, `onClosed`; separate top-level windows that are not clipped by the main window and may extend outside it.
- **MenuBar**: click to open, hover only highlights, stays pressed while open, can overlay the custom title bar.
- **MessageBox**: built-in modal message box (button combinations, localized title).
- **Element-level/window-level context menus**, **automatic tooltips**.

### Window & system integration

- **Window**: create/show/hide/topmost/raise/flash, title/icon, minimum size, position/size, resizable, minimize/maximize/restore, content opacity, `Run` / `RunModal`.
- **Custom title bar**: `TitleBar` / `DefaultTitleBar` / `CaptionButton` (minimize/maximize/close/Pin), title-bar colours, title text vs menu exclusivity, drag regions, Win11 Snap Layouts.
- **Multi-window**: `Application` (`CreateWindow`, owner/owned, `Run`, `Quit`, `CloseAllWindows`, `WindowCount`); owned-window minimize policy (None / Hide / DisableMinimize).
- **Timer**: window/framework timers with a `Tick` signal, destroyed with the window.
- **Taskbar**: progress (normal/error/paused/indeterminate), overlay icon, thumbnail toolbar buttons, jump lists.
- **Tray**: icon/tooltip/menu/badge/balloon notifications (custom icon and click signals).
- **App identity**: `AppInfo` / AUMID registration, app icons (HICON/resource/`Image`).
- **System dialogs**: `FileDialog` (open/save/multi-select/filters), `ColorDialog`.
- **Drag & drop**: OLE drop in/out with text/files/custom formats, element-level and whole-window (`SetDropTargetEnabled`), drag out to Explorer, drag image.
- **Native HWND host**: `HwndView` (`ZufyUIHwndView.h`) embeds WebView2 / camera / third-party controls / out-of-process windows into the layout; top-level owned popup host, `WS_CHILD` re-parenting (cross-process), `SetWindowRgn` region clipping, `SetObscured`, `SetOnBoundsChanged`, `SetFill*`.
- **External visuals**: `Window::CreateExternalVisual` / `SetExternalVisualBounds` / `RemoveExternalVisual` (WinRT `ContainerVisual`, for WebView2 CompositionController / video); `AddOverlaySync` / `SyncOverlays` for unified overlay sync.

### Theming

- **Theme / ThemeRole / ThemeManager**: semantic palette; Light / Dark / HighContrast; app-level and window-level switching.
- **StyleProvider v2**: app/window stylesheets, class and state matching, linear gradients, element and part overrides, and ComboBox item templates; the default `FluentStyleProvider` returns the original values unchanged.
- **Large-surface opacity**: Card, List/Table/Tree, Tab content, Expander and Drawer use theme `surfaceOpacity = 0.40` by default so window Acrylic shows through; adjust globally with `ThemeManager::SetSurfaceOpacity()` or per element with `SetSurfaceOpacity()` / `Surface.Opacity`.
- **Follow system**: light/dark + accent colour, listening to `WM_SETTINGCHANGE` / `WM_THEMECHANGED` / `WM_DWMCOLORIZATIONCOLORCHANGED` / `WM_SYSCOLORCHANGE`.
- **Explicit colours win**: `MarkUserColor` prevents later theme overrides; `ThemeManager::Map` remaps colour differences.
- **RAII hooks**: `RegisterHook` / `RegisterSubtreeApplier` return a `HookHandle` (auto-disconnect on destruction); page/tab switches re-apply the theme to the visible subtree.

### Input, text & accessibility

- **Input**: hover/press/capture, mouse wheel, double-click (data views/tray), keyboard focus, Tab / Shift+Tab focus navigation, Enter/Space, Esc closes popups, Shift selection.
- **Text**: UTF-16 surrogate pairs, IME composition and candidate positioning, reset on focus loss, clipboard, undo/redo, drag selection.
- **UIA accessibility**: `AutomationId` (automatic/explicit, unique per window), role-driven Patterns, `ElementProviderFromPoint` (children before parents), `RangeValue`, etc.; provider cache/context lifetime is synchronized with COM callback threads.
- **Debug/automation channel**: `SetDebugEnabled`, commands 1–23 (windows/element tree/text/focus/highlight/stats/theme), unified logging, `UIZSignals::Error`, companion `ZufyUIDebugger`.

### Animation

- `detail::EaseOutCubic` / `EaseInOutCubic`, duration-driven, exact end.
- Hover, expand, indicator, page transitions, smooth scrolling, switch, progress, slider, SplitView collapse/expand.
- Animated-element set management: removed on destruction to avoid dangling entries.

### Signals & threading

- **ZSignal / Connection / ConnectionGroup**: `Connect` auto-disconnect, snapshot `Fire`, exception-safe.
- **Three dispatch strategies**: current thread / new thread / UI thread.
- **Global signals**: `UIZSignals::ThemeChanged` / `ThemeReapply` / `LayoutInvalidated` / `DrawOverlay` / `ElementCaptureRequest` / `Error`, etc.

### Fluent construction DSL (optional)

- `Ref<T>`: `with / on / add / apply`; `Make / Wrap / Col / Row / Grid`; `Cell(row,col,...)`.
- All short factories use a `Z` prefix (`ZLbl` / `ZBtn` / `ZSlider` / `ZCard` / `ZPage` ...), so they no longer collide with class names; SFINAE-gated sugar for size/weights/colours/spacing/alignment/data views/menus.
- `dsl::ZApp()` / `WindowApp`: fluent configuration, `hidden`, window signals, automatic `Show()`, `run()`.
- `src/tests/modules/`: eight independent test executables split by core layout, async, controls, style/safety, signals, Flyout, input controls and professional drawing. They share `test_pch.h`, compile only their own `.cpp` after the PCH is cached, run in parallel and keep separate logs. The current x64/x86 Release/Debug matrix executes 16,468 checks per configuration; no visible windows are shown (UIThread and window-platform tests use hidden windows).

### Engineering, tools & demo

- Visual Studio solution/project; any toolset, C++20; x64 / x86.
- `tools/build.ps1` (BOM → build demo + Debugger → run self-tests), `run_tests.ps1`, `check_repo.ps1`, `clean_build.ps1`, `check_api_parity.py`, `colorscan.py`.
- `src/ZufyUIDebugger`: out-of-process debugger (UIA + debug channel).
- `src/demo/ZufyUI.cpp`: 28-page demo (layout/controls/data views/charts/theme/multi-window/native HWND/out-of-process producer/DSL/all-controls overview…), also serving as a smoke test.
- Bilingual documentation with 126 short API chapters (per-control/theme chapters with Recommended / Warning / Error guides), independent Appendix and Third-party contributions sections, plus the full CHANGELOG.

</details>

> Keywords: WinUI 3, Fluent Design, Windows 11, Win32, Direct2D, DirectComposition, C++20, header-only, custom-drawn UI.

## Requirements

| Item | Requirement |
| --- | --- |
| Operating system | Windows 10 / 11 |
| Compiler | Visual Studio (**any toolset works**; requires **C++20** or later) |
| Windows SDK | 10.0 or later |
| Source encoding | Repository sources are **UTF-8 with BOM** (Chinese comments / wide literals); use the [ASCII-only export](#ascii-only-export) below when BOM-free sources are required |
| Runtime libraries | All system-provided (full list below); no additional installation required |
| Third-party dependencies | None |

> **Linked system libraries (complete list)**:
> - MSVC defaults: `kernel32` / `user32` / `gdi32` / `winspool` / `comdlg32` / `advapi32` / `shell32` / `ole32` / `oleaut32` / `uuid` / `odbccp32`
> - In-library `#pragma comment(lib, ...)`: `comctl32` / `imm32` / `winmm` / `d2d1` / `dwrite` / `dwmapi` / `d3d11` / `dxgi` / `dcomp` / `dxguid` / `shlwapi` / `windowscodecs` / `uiautomationcore` / `windowsapp`
>
> All ship with Windows; the library links them automatically, so application projects need no extra `#pragma` or `.lib`.

## Build

1. Open the solution `src/ZufyUI.slnx` with Visual Studio;
2. Select the **Release | x64** configuration;
3. Build the solution (Build Solution);
4. The output is located at `build\demo\x64\Release\ZufyUI.exe`; run it directly.

Command-line build (requires MSBuild on PATH):

```bash
msbuild src/ZufyUI.slnx /p:Configuration=Release /p:Platform=x64
```

> `src/demo/ZufyUI.cpp` is a comprehensive demo program (left-side navigation + multiple test pages) that also serves as the framework's "smoke test". When building your own application, you only need to include the headers and write your own `WinMain`.

### ASCII-only export

If your environment dislikes UTF-8 BOMs or non-ASCII sources (CI, older toolchains, code review, some editors), generate an ASCII-only copy:

```powershell
python tools/export_ascii.py --force
```

- Output goes to `temp/ascii/` (the whole `temp/` tree is excluded by `.gitignore`, never committed).
- Every source file is plain ASCII with no BOM; non-ASCII comments become spaces.
- Non-ASCII string/font text is preserved with `\uXXXX` (wide) or UTF-8 octal escapes (narrow), so runtime text is unchanged.
- Add translations in `tools/ascii_map.json`; `--strings ascii` replaces unmapped text with `?`.
- See the generated `README.md` and `EXPORT_REPORT.txt` for details.

## Engineering, scripts and project layout

> Goal: after opening the repository, you should immediately know where sources live, where outputs go, what is safe to delete and which script to run. `src/` and `docs/` are authoritative sources; `build/` and `temp/` are reproducible generated trees and are not committed.

### Folder responsibilities

| Path | Purpose | Committed |
|---|---|---|
| `src/include/` | All public headers (`ZufyUI.h`, `ZufyUIWidgets.h`, `ZDataViewer.h`, …). Add this directory to your include path. | Yes |
| `src/demo/` | Gallery demo `ZufyUI.cpp`, `pch.h/cpp`, `resource.h`, `ZufyUI.rc`, `ZufyUI.ico`, `small.ico`. | Yes |
| `src/tests/` | Shared test infrastructure: `test_pch.h/cpp` and `test_harness.h` (CHECK, PumpUntil, standalone runner). | Yes |
| `src/tests/modules/` | Eight split test sources: core-layout, async, controls, style-safety, signals, flyout, input-controls and professional. | Yes |
| `src/ZufyUIDebugger/` | Out-of-process debugger project and source (UIA + debug channel). | Yes |
| `src/ZufyUI.slnx`, `src/ZufyUI.vcxproj` | Solution and demo project entry points. | Yes |
| `tools/` | Build, test, diagnostics, documentation and release helper scripts; scripts locate the repo through `$PSScriptRoot`/relative paths. | Yes |
| `docs/src/` | Markdown sources for `API*.md`, `APPENDIX*.md` and `CONTRIBUTORS*.md`. | Yes |
| `docs/site/` | Generated static documentation site, copied as a whole to gh-pages on release. | Yes |
| `docs/snippets/` | Documentation code samples (including `minimal.cpp`). | Yes |
| `docs/images/` | README/documentation screenshots. | Yes |
| `docs/diagrams/` | Screenshot/diagram source program and notes. | Yes |
| `docs/dev/` | Historical handoff notes (`HANDOFF.md`; current engineering rules live in AGENTS). | Yes |
| `docs/` root files | `site.json`, documentation entry `README.md`, `pitfalls.md`, `community-feedback.md` and site icons. | Yes |
| `build/demo/<platform>/<config>/` | Demo output: `ZufyUI.exe`, Debug PDB and `SystemDump/`. | No |
| `build/debugger/<platform>/<config>/` | `ZufyUIDebugger.exe` and its Debug PDB. | No |
| `build/obj/<project>/<platform>/<config>/` | MSBuild intermediates (`.obj`, `.tlog`, `.pch`, …). | No |
| `build/tests/bin/<platform>/<config>/` | Eight independent module test EXEs (32 files across four configurations). | No |
| `build/tests/symbols/<platform>/<config>/` | Debug PDBs for test modules, separated from executables. | No |
| `build/tests/logs/<platform>/<config>/<run-id>/` | Per-run, per-module stdout/stderr and `compile/` compiler logs. | No |
| `build/tests/results/<platform>/<config>/` | Per-run `summary.txt`, `latest.txt` and `latest-log.txt`. | No |
| `build/tests/helpers/` | Reserved for test helper programs, isolated from test EXEs/logs/symbols. | No |
| `temp/test-cache/<platform>/<config>/` | Shared test PCH, module `.obj` and hash stamps for incremental builds. | No |
| `temp/ascii/` | Default output of `export_ascii.py` for ASCII-only temporary distribution. | No |
| `.github/`, `.gitee/` | Issue/PR templates and GitHub Actions CI. | Yes |
| Repository root files | `AGENTS.md`, `TODO.md`, `CHANGELOG*.md`, `README*.md`, `THIRD_PARTY_NOTICES.md` and `LICENSE`. | Yes |

The only allowed top-level directories in `build/` are `demo/`, `debugger/`, `obj/` and `tests/`; all caches live under `temp/`. Old experiments, `final*`, `provider-test*`, source files and loose logs must not be placed in `build/`; `tools/check_repo.ps1` rejects unexpected top-level entries.

### Every script and tool

| File | Purpose |
|---|---|
| `tools/build.ps1` | One-shot entry point: BOM guard → build Demo → build ZufyUIDebugger → run tests. Supports `-Configuration Release/Debug`, `-Platform x64/x86`, `-SkipDebugger`, `-SkipTests` and `-ForceTestRebuild`. |
| `tools/run_tests.ps1` | Multi-module test builder/runner: shared PCH cache, per-module incremental builds, parallel execution, failure isolation and preserved logs/results. Supports `-Suite`, `-ListSuites`, `-BuildOnly`, `-ForceRebuild`, `-MaxParallel` and `-BuildParallel`. |
| `tools/check_repo.ps1` | Pre-commit/release quality gate: API zh/en code-block parity, BOM, folder layout, `build/` hygiene, pure-ASCII/PowerShell syntax, Python syntax, diff whitespace and `docs/site` internal links. Use `-SkipDocs` for a fast pass. |
| `tools/clean_build.ps1` | Safely clears `build/` (and `temp/` with `-IncludeTemp`): verifies no process holds outputs and every removal stays within the target directory. |
| `tools/ensure_bom.ps1` | Adds a UTF-8 BOM to C++/PowerShell sources that contain non-ASCII and lack one; `-Check` is read-only and `-Root` overrides the repository root. |
| `tools/configure_dumps.ps1` | From an elevated PowerShell, points WER `LocalDumps\ZufyUI.exe` at `build/demo/<platform>/<config>/SystemDump/` while preserving DumpCount/DumpType; non-elevated runs print the target and exit 2. |
| `tools/vs_tools.ps1` | Dot-sourced VS toolchain resolver: finds Visual Studio, MSBuild and `vcvars*.bat` via vswhere/`VSINSTALLDIR` without hard-coded paths. |
| `tools/build_docs.py` | Documentation site wrapper: reads the version from `src/include/ZufyUI.h`, selects `docs/site.json`, invokes generic md2html and writes to `docs/site/`; supports `--lang zh/en/both`. |
| `tools/check_api_parity.py` | Verifies that method sets and code-block line counts match chapter by chapter between `docs/src/API.md` and `API.en.md`. |
| `tools/export_ascii.py` | Produces a plain-ASCII, BOM-free temporary export under `temp/ascii/`, preserving runtime text via escapes and writing `EXPORT_REPORT.txt`. |
| `tools/make_icon.py` | Generates `docs/icon.{png,ico,svg}` and `src/demo/{ZufyUI.ico,small.ico}` draft icons. |
| `tools/colorscan.py` | Scans hard-coded colour literal distribution to audit theme-token coverage. |
| `tools/ascii_map.json` | String/font translation map used by `export_ascii.py`. |
| `tools/color_inventory.md` | Historical read-only colour audit snapshot, not part of runtime. |

### Common engineering commands

```powershell
# Build + debugger + full tests (Release x64)
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64

# Run one suite; only matching modules launch
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite flyout

# List all 39 suites / compile without running
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -ListSuites
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -BuildOnly

# Fast pre-commit gate / full local cleanup
powershell -ExecutionPolicy Bypass -File tools/check_repo.ps1 -SkipDocs
powershell -ExecutionPolicy Bypass -File tools/clean_build.ps1 -IncludeTemp

# Rebuild documentation site in place
python tools/build_docs.py --out-dir docs/site --md2html ..\md2html\zufydocs.py
```

## Version history

> Current version: **2.1.1** (source of truth: `ZufyUI_VERSION_STRING` in `src/include/ZufyUI.h`).
> Only "roughly what changed/fixed" (noun level); full per-item details are in [CHANGELOG.en.md](CHANGELOG.en.md).

- **2.1.1**: engineering and stability release. Public headers moved to `src/include/`; the repository is organized around `src/`, `build/`, `docs/`, `tools/` and the ignored `temp/` cache; demo/debugger/objects/test EXEs/PDBs/logs/results have separate folders; 39 suites split into eight module test EXEs with a shared PCH, incremental cache, parallel execution and per-module logs; fixed `SetData` ownership boundaries (referencing commit `dbd351c` from the **whrct22（gitee）** community fork), executable-local dumps, the repository quality gate and CI.
- **2.1.0**: the latest community capability sync was adapted from the ZufyUI community fork maintained by **whrct22（gitee）** (<https://gitee.com/whrct22/ZufyUI>) and completes its imperative eight-layer plan: three-stage `PaintOverride`, radial/bitmap/custom brushes, Flyout/RichToolTip, HitShape/InputLayers, DataGrid/ViewDataSource, form/common controls, professional data/document controls, DrawSurface/VectorGeometry, SystemTray and standalone file controls. Thank you, whrct22（gitee）, for the contribution. The official mainline introduces no declarative UI, bindings, responsive layout or legacy rendering fallback.
- **2.0.1**: adds app-wide/per-window capture protection (`DisplayAffinity`) and restore-aware borderless fullscreen; the demo includes three-state privacy selectors, a fullscreen button, F11 and Esc.
- **2.0.0**: adds the three-layer resource/template/state `StyleProvider` with Fluent/Gallery/vendor-gradient examples; Card supports whole-card interaction, no default cache, and `Filled/Outer/OuterInner` shadows; large surfaces default to 40% opacity; Row/ComboBox/ScrollViewer width constraints, scrollbar routing, post-wheel Hover refresh and legacy exponential scrolling are unified.
- **1.31.0**: TableView precise cell hit-testing, no-scroll selection restore and scroll-offset access; Label dynamic-text cache invalidation; unified ComboBox dropdown geometry/hit-testing/width; menu Home/End and in-row arrow navigation skip unusable items.
- **1.30.0**: context menus support Row layouts (2–6 columns, Inline/IconTop, Equal/ContentFit, independent icon/disabled/danger/shortcut/submenu), plus a "Menu Rows" stress-test page.
- **1.29.2**: custom title bars now show title text and icon by default (`SetIcon` syncs the custom bar; `SetAppIcon` also updates the class icon); Card no longer animates on hover by default (opt in explicitly); ComboBox dropdown lists hit-test as overlays; normal `ReleaseCapture` no longer fires a spurious pointer cancel; data-view column-width changes invalidate the element cache.
- **1.29.1**: fixed PageHost EaseOut reverse jump, animated hit-test offsets and stale indices after page removal; wired `OnPointerCancel` with an OLE drag-out exemption; restored `Opening/Opened` for menus and other non-DWM windows.
- **1.29.0**: window transitions and pointer/focus feedback (cursor states, TextBox/ComboBox/Slider, data-view scrollbars), menu callback queueing and PageHost reverse navigation, font inheritance/layout fixes; API doc chapter 8 title and mojibake cleanup.
- **1.28.0**: opt-in nonblocking Present / high-refresh frame pacing, private DirectWrite font collections, UIA provider lifecycle hardening (root disconnect + WM_DESTROY event-map cleanup), and menus using the same presentation policy by default.
- **1.27.3**: popup window behavior (center on owner/screen, follow owner movement, move bounds, close reasons/veto, title-bar button sync, reliable first frame).
- **1.27.2**: window raw-pointer/UIA crash fixes; TreeView last-column auto-stretch; SplitView button direction/disabled state and full-pane slide transition; TrayIcon click fallbacks; Drawer close refresh; Card margins; password eye button; MessageBox height fix.
- **1.27.1**: disabled the experimental independent render thread; adapted the context menu to non-DWM chrome; fixed stale menu-bar hover and menu placement after title-bar hide/native-frame switches; resize now presents a frame immediately instead of leaving stale/transparent content; docs cleanup.
- **1.27.0**: Windows 10 Acrylic host backdrop; custom-frame/Snap shadow fixes on Windows 10/11; `RenderDriver` / WARP switching with status-bar device reporting; public corner API removed; title-bar glyph/maximize-state/drag-animation fixes.
- **1.26.0**: layout measurement contract (Grid/Row/Column/Card/Page/ScrollViewer, explicit sizing and Fill); ToggleSwitch press-drag; Slider immediate drag/snap easing; Expander first-expand and collapse/re-expand fixes; UIA provider lifetime/CFG crash fix; all-controls overlay page and 280 self-tests.
- **1.25.0**: `Drawer` side panel (Overlay / Push / Permanent, four sides, rounded scrim, panel shadow, Esc); `Window::AddKeyHandler`; signal-focused tests and test rename; `ScrollViewer` bleed follows content bleed.
- **1.24.0**: signal lifetime (atomic liveness, queued-task cancellation, non-movable `ZSignal`); receiver context (`ConnectionOwner`, `UIElement/Window::Connect`); `ConnectWeak`; member-function pointers now use free `Connect`.
- **1.23.3**: Button rich content / custom content + drop 2x2 (write-back x open-menu); `SetBackdrop` no longer covers Acrylic/Mica by default; ListView row-height division fix.
- **1.23.2**: Debug builds now use `/bigobj` (x64/x86); full Release/Debug build matrix passes.
- **1.23.1**: `PageHost` measures its pages; README/docs layering; Debugger in-repo; build scripts without absolute paths; ASCII export; WinUI 3 / Fluent Design icon and docs.
- **1.23.0**: `HwndView` native window host; `Window` external visual attachment; overlay sync/performance; `NumberBox` error state; data-view fill.
- **1.22.1**: layout overflow/alignment; IME/surrogate pairs; accessibility id/hit; focus-ring theme; pch/MarkUserColor.
- **1.22.0**: API debt (default-arg overloads, `make_*`, `SetScrollableContent`, `HookHandle`); MessageBox first click; ScrollViewer scroll chaining; SplitView expand easing.
- **1.21.0**: SplitView collapse; render/layout/chart fixes; demo home/menu/status bar; unified animation.
- **1.20.0**: DSL `root`/`add`/`Cell`/`apply`/`Wrap`; `WindowApp`; `build.ps1`; DSL tests.
- **1.19.7**: chart scrollbars; NumberBox wheel; anim-set dangling; `Menu::ShowAt`; layout spacing; data-view release; IME; `TODO.md`.
- **1.19.6**: ListView checkbox hit; Label wrap width; single-source version.
- **1.19.5**: DSL `App`/`WindowApp` + SFINAE sugar + chart composition.
- **1.19.4**: DSL chaining; CheckBox label clipping; data-view cache signature; chart fill fallback.
- **1.19.3**: theme system + follow system + explicit instance colours.
- **1.19.2**: MenuBar / StatusBar; Menu `onClosed`.
- **1.19.1**: TextEdit undo/redo; drag & drop; ScrollViewer viewport measure; `Label::SetImageFit`.
- **1.19.0**: drag & drop; `Expander`/`SettingsList`; ComboBox arrow; charts.
- **1.18.1**: docs/screenshots update.
- **1.18.0**: charts `ZufyUICharts.h`; `TextEdit`; `PageHost` deferred release; docs rewrite.
- **1.17.0**: UIA; debug channel; layout weights; Label/Button auto ToolTip; TreeView bg/scroll; title-bar Pin.
- **1.15.0**: data-view virtualization; cross-thread cleanup; ComboBox source index.

> Older versions (≤ 1.14) are in [CHANGELOG.en.md](CHANGELOG.en.md).

## Roadmap

If you need something (a control, platform integration, performance/compatibility), please open an [issue](https://github.com/zhc9968/ZufyUI/issues) ([Gitee](https://gitee.com/zhc9968/ZufyUI/issues)); the author usually responds within 3–4 days.

## Documentation

- Repository: GitHub <https://github.com/zhc9968/ZufyUI> · Gitee <https://gitee.com/zhc9968/ZufyUI>
- Online documentation: <https://zhc9968.github.io/ZufyUI/>
- API Reference (English, 126 short chapters): <https://zhc9968.github.io/ZufyUI/docs/en/api/>
- API 参考（中文）: <https://zhc9968.github.io/ZufyUI/docs/api/>
- Sources: [docs/src/API.en.md](docs/src/API.en.md) / [docs/src/API.md](docs/src/API.md) (site entry: <https://zhc9968.github.io/ZufyUI/docs/en/>)

## Third-party code and acknowledgements

- **v2.1.1 drag-and-drop ownership boundary fix**: handling `IDataObject::SetData` so a failing path still releases `STGMEDIUM` when `fRelease=TRUE` was referenced from commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd` in the ZufyUI community fork maintained by **whrct22（gitee）** (<https://gitee.com/whrct22/ZufyUI>, MIT). The official adaptation uses function-scoped RAII and adds independent regression assertions for null `FORMATETC`, `tymed` mismatch, undersized buffer and `fRelease=TRUE/FALSE`. **Thank you, whrct22（gitee）, for the contribution!**
- **Latest v2.1.0 community capability sync**: the plan, API shapes and interaction design for the imperative eight-layer work — Flyout/RichToolTip, HitShape/InputLayers, DataGrid/ViewDataSource, form/common/professional controls, DrawSurface/VectorGeometry, SystemTray and PathPicker/FileDropZone — were referenced and manually adapted from the ZufyUI community fork maintained by **whrct22（gitee）**: <https://gitee.com/whrct22/ZufyUI> (MIT). No code was imported wholesale; every adaptation was reviewed and rebuilt around the official imperative mainline and StyleProvider architecture. **Thank you, whrct22（gitee）, for the contribution!**
- The window popup behavior (`Placement` / `MoveBounds` / `CloseReason`, owner following and move bounds, close veto, `DefaultTitleBar` button sync, popup first frame) was adapted from **whrct22（gitee）**'s ZufyUI fork (MIT, earlier commit `33c9d7e`, <https://gitee.com/whrct22/ZufyUI>).
- See [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md) for the source, author, and license details.

## About

ZufyUI was originally named `ZUI` (to avoid clashes with other projects of the same name).



## License

This project is licensed under the **MIT** License; see [LICENSE](https://github.com/zhc9968/ZufyUI/blob/master/LICENSE) for details.
