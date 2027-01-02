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
