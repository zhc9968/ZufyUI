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
