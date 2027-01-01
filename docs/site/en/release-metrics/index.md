# Version-sensitive data and release recheck checklist

> This document records figures that change with implementation, optimization, toolchain and documentation size. They are release baselines to re-measure, not permanent specifications. README may quote these figures, but every release must refresh both language versions from that release's measurements.

## Current baseline: v2.5.1

> `v2.5.1` activates multi-rectangle partial presentation: up to four disjoint physical rectangles are planned by default, expanded with a 1px anti-aliasing guard, coalesced/merged when needed, replayed once through a geometry mask and submitted through one multi-RECT `Present1`. Whole-request priority, unknown Overlay unsubscription, swap-chain baselines and cache-failure recovery are tightened. Blank hover on transparent `Label / Layout / LayoutHost / PageHost / ScrollViewer` roots repaints only under an explicit StyleProvider, fixing the roughly 60% area fallback between navigation and content on the Window properties page. Because the change touches Direct2D geometry masks, DXGI multi-RECT Present, swap-chain resize and system mouse messages, this release runs the full Release/Debug × x64/x86 tests and related module checks.

| Item | Current record | Scope and interpretation | Main location |
| --- | --- | --- | --- |
| Current version | **2.5.1** | Single source of truth: `ZufyUI_VERSION_STRING` in `src/include/ZufyUI/core/Foundation.h`. | Chinese/English README, CHANGELOG, documentation site |
| Demo Release binary | **4,091.0 KiB** (4,189,184 bytes) | Current Demo `ZufyUI.exe` built with MSVC `Release / x64` on Windows 11. The Demo exercises virtually all public controls and major feature paths, so it serves as the practical near-full-linkage upper-bound sample; the published asset is rebuilt by the GitHub Release workflow from the tag. | README section “Size, memory and measured data” |
| Selective-linkage probes | Core smoke **36.5 KiB** (37,376 bytes); Data smoke **1,042.5 KiB** (1,067,520 bytes); All smoke **643.5 KiB** (658,944 bytes) | Final v2.5.1 public headers rebuilt and ran with the same MSVC `Release / x64` toolchain; all three CMake smoke targets passed. | README, this document, CMake smoke |
| Optional Demo dependency | `WebView2Loader.dll` **159,112 bytes** (about 155.4 KiB) | Required only by the Demo and Release package; excluded from the main library and the 4,091.0 KiB `ZufyUI.exe`. SDK and licences are recorded in `THIRD_PARTY_NOTICES.md`. | Release package, README, third-party notices |
| Demo mean memory | **147.76–152.43 MB Working Set, mean 151.73 MB; Private Bytes mean 178.70 MB** | Windows 11, `Release / x64` main process, default 1000×700 logical window (**2000×1400** pixels at DPI 200%), Acrylic enabled, WebView2 closed. Samples were taken 8 s after launch, every 0.75 s, 20 samples. External processes are excluded; a single-machine sample is not a minimum-memory guarantee. | README, this document |
| Task Manager old/new progress-ring captures | Old v2.3.8: DWM GPU **49.9%**, ZufyUI GPU **8.1%**, total GPU **58%**, DWM memory **230.8 MB**, ZufyUI memory **144.1 MB**; new v2.4.1: DWM GPU **12.1%**, ZufyUI GPU **4.9%**, total GPU **17%**, DWM memory **190.2 MB**, ZufyUI memory **135.0 MB** | Same-scope Windows 11 Task Manager process-column captures from the v2.4.1 that established the current partial-presentation path: 1000×700@200% Acrylic, DWM GPU **−75.8%**, total GPU **−70.7%**, DWM memory **−17.6%**; ZufyUI GPU **−39.5%**, memory **−6.3%**, CPU **0.8%→0.3%**. v2.5.1 continues that path with tighter multi-rect/hover scope without claiming a new GPU reduction. | README, this document, release report, user-provided captures |
| Full self-test size | **17,685 assertions / 0 failures per configuration; 70,740 total over four configurations** | Ten test modules for the final functional code on Windows 11 under Release/Debug × x64/x86: `test_async` 7,127, `test_controls` 898, `test_core_layout` 266, `test_data_editing` 284, `test_flyout` 114, `test_input_controls` 279, `test_professional` 251, `test_signals` 55, `test_style_safety` 8,379, `test_uia_threading` 32. | README “Quality and verification”, four-configuration test results |
| Focused regression | `test_controls` 898 (includes new multi-rectangle and hover boundaries); `test_style_safety` 8,379; CMake Core/Data/All smoke, five-TU, x64 Release named modules | Adds two distant controls changing in one frame, multiple local hints on one element, whole-request dominance, external damage plus multi-range Overlay drawn once, unknown Overlay unsubscription cleanup, the 743px absorption-cost counterexample, final-area ratio, success-only statistics, resize full-frame baseline, and bidirectional hover between a blank ScrollViewer margin and a small Button. | README, test results |
| Compile performance | Warm test-cache preparation **671 ms**; PCH single module **11.550 s**; Core probe **13.502 s**; aggregate Widgets probe **19.191 s** (29.6% reduction in Core-focused inclusion time) | Warm-cache run of the final v2.5.1 source on the current machine and MSVC `Release / x64` toolchain. | README, `build/cmake/benchmarks/latest.json` |
| Documentation size | **328 HTML pages / 0 broken internal links** | Generated by `tools/build_docs.py` with version injection from v2.5.1, then scanned by `tools/check_repo.ps1`. | README, release report |
| Feature captures and Demo claims | Feature art reuses v2.4.2 captures; README hero keeps the v2.5.0 large brand title | Theme / Data / Charts poster content is unchanged. Originals stay in `docs/images/originals/`; the lossless top-68 px crops are 2000×1332 `docs/images/gallery-*.png`; final posters are 1920×1080 `docs/images/promo-*.png`. v2.5.1 only updates rendering diagnostics and does not change public control coverage, feature art or known limitations. | `docs/images/`, `docs/readme-hero.css`, Chinese/English README |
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
