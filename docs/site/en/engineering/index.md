# Engineering, scripts and project layout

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
