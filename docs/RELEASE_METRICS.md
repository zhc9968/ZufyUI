# 版本敏感数据与发布复测清单

> 本文记录会随实现、优化、工具链和文档规模变化的数据。它不是“永远不变的规格”，而是每次版本更新必须重新测量的发布基线。README 中可以引用这些数字，但发布前必须以本版本的实测结果为准，同时更新中英文版本。

## 当前基线：v2.3.7

> `v2.3.7` 修改了数据视图运行时与公开 API，按默认测试矩阵执行 `Release | x64` 完整构建、Demo/Debugger、10 个模块自测、页面构造验收、内存采样、编译基准与文档站重建。系统互操作、平台 ABI 与线程入口未变，因此不扩展 Debug/x86 矩阵。

| 项目 | 当前记录 | 口径与说明 | 主要位置 |
| --- | --- | --- | --- |
| 当前版本号 | **2.3.7** | 唯一来源是 `src/include/ZufyUI/core/Foundation.h` 的 `ZUFYUI_VERSION_STRING`。 | 中英文 README、CHANGELOG、文档站 |
| Demo Release 二进制 | **4,018.5 KiB**（4,114,944 bytes） | Windows 11、MSVC `Release / x64` 的当前 Demo `ZufyUI.exe`。Demo 基本覆盖全部公开控件与主要功能路径，作为当前版本接近完整链接的上界样本；正式资产由 GitHub Release 工作流从标签重新构建。 | README 的“体积、内存与实测数据” |
| 按需链接探针 | Core smoke **36.5 KiB**；All smoke **599 KiB** | 同一 `Release / x64` 工具链的 CMake 探针，仅用于展示 header-only 按需链接后的体积范围；不同探针的功能集合不同。 | README、本文 |
| Demo 可选外部依赖 | `WebView2Loader.dll` **159,112 bytes**（约 155.4 KiB） | 仅 Demo / Release 包需要，不计入主库或 3,791 KiB 的 `ZufyUI.exe`。SDK 与许可证见 `THIRD_PARTY_NOTICES.md`。 | Release 包、README、第三方声明 |
| Demo 平均内存 | **151.4–156.0 MB Working Set，均值 155.8 MB；Private Bytes 均值 177.9 MB** | Windows 11、`Release / x64` 主进程，默认 1000×700 逻辑窗口在 DPI 200% 下为 **2000×1400** 像素，启用 Acrylic，WebView2 未打开；启动 8 s 后每 0.75 s 采样一次，共 20 次。外部进程另计；单机单次样本不是最低内存保证。 | README、本文 |
| 完整自测规模 | **17,304 项 / 0 失败** | `v2.3.7` 的 10 个测试模块，在 Windows 11 上执行 `Release / x64`；`test_async` 7,127、`test_controls` 543、`test_core_layout` 266、`test_data_editing` 269、`test_flyout` 114、`test_input_controls` 279、`test_professional` 251、`test_signals` 55、`test_style_safety` 8,368、`test_uia_threading` 32。扩展矩阵因未改系统/平台/ABI 行为而未触发。 | README“质量与验证”、`build/tests/results/x64/Release/20261228-075104-35108/summary.txt` |
| 专项回归 | `--verify-lazy-pages` 30/30 页；`test_data_editing` 269 项、`test_async` 7,127 项 | 数据视图任意内容、自动尺寸、稳定采样、结构变更重映射、非法异步响应校验、异步失败重试与页面懒惰构造；`native-hwnd-host` 36 项仍包含在 `test_controls` 中但本版本未单独扩矩阵。 | README、测试结果 |
| 编译性能 | 热缓存准备 **614 ms**；PCH 单模块 **6.625 s**；Core 探针 **11.707 s**；Widgets 聚合探针 **17.028 s**（节省 31.2%） | `v2.3.7` 最终代码在当前机器与 MSVC `Release / x64` 工具链上的单次实测。 | README、`build/cmake/benchmarks/latest.json` |
| 文档站规模 | **324 个 HTML 页面 / 0 个内部链接缺失** | `tools/build_docs.py` 生成后由 `tools/check_repo.ps1` 扫描；新增三个 API 章节后为 324 个 HTML 文件。 | README、发布报告 |
| 功能截图与 Demo 描述 | Theme / Data / HWND / Charts 四张功能图 | 本版本数据页新增自动尺寸与失败态验收卡，四张功能图沿用 v2.3.6 实拍，未宣称新卡已入图；下一次视觉发布应重拍 Data 图。HWND 图保留用户提供的原始 PNG 裁切，不合成网页画面。 | `docs/images/promo-*`、中英文 README |
| 平台、依赖与边界 | Windows 10 / 11、C++20 MSVC；WebView2 仅 Demo | 新增平台回退、改变依赖、取消或增加重要限制时必须同步修改。 | README、API、已知限制 |

## 每次版本更新必须复测的项目

- [ ] **版本号和发布日期相关描述**：确认 README、CHANGELOG、API、文档站全部指向本版本。
- [ ] **Demo `Release / x64` 二进制大小**：重新构建后按字节读取 `ZufyUI.exe`；Windows 资源管理器口径用 KiB，同时保留字节数，避免 KB / KiB 混用。
- [ ] **可选外部 DLL 大小与 LICENSE**：升级 WebView2 SDK、Loader 或打包内容时更新大小、版本与第三方声明。
- [ ] **Demo 内存区间**：按同一场景采样并注明操作系统、配置、窗口像素、DPI、背景材质、是否加载 WebView2、采样指标和持续时间。如果范围变化，同时说明优化或回归原因。
- [ ] **编译性能**：运行 `tools/benchmark_build.ps1 -Platform x64 -Configuration Release`，记录本次 `latest.json`；不得复制旧版本数字。
- [ ] **测试规模与结果**：从本版本测试日志读取模块数、断言总数、失败数和扩展矩阵触发原因；只编译而未运行时必须明确写“仅编译”。
- [ ] **链接探针大小**：修改模块边界、聚合头或 CMake target 后重测 Core / All smoke；未重建时不要把旧探针写成当前值。
- [ ] **文档站页面数与链接扫描**：重建 `docs/site/` 后运行完整 `tools/check_repo.ps1`，同步中英文 README 与本清单中的页面数字。
- [ ] **截图、示例覆盖和措辞**：检查 Demo 是否新增/删减公开控件，更新功能图、alt 文本、API 覆盖描述和已知限制；删除不再存在的旧图。
- [ ] **第三方参考与许可证**：本版本若参考社区分支或更新第三方 SDK，同步 `THIRD_PARTY_NOTICES.md`、README 与文档站“第三方贡献”。

## 测量与记录规范

1. **二进制大小**：报告 `bytes` 与 `KiB`，注明平台、架构、配置、编译器和是否包含 Debug Symbols。默认比较发布用 `Release / x64` 的优化后 EXE，不用 PDB 或中间 OBJ。
2. **内存**：明确是主进程工作集、Private Bytes 还是 Commit Size，三者不可混写。外部 WebView2、Shell 或第三方进程单独统计。不得把某次峰值当作平均值。
3. **编译性能**：注明热缓存或冷启动、探针名称、工具链版本与本机环境；单次本机数据只用于纵向回归。
4. **体积结论**：ZufyUI 是 header-only，没有固定库文件体积。必须同时说明“按需链接范围”和“接近全量 Demo 上界”，避免把单个程序大小说成所有应用固定开销。
5. **过期处理**：若本版本未重新测量某项，应在发布报告里写“沿用上一版本基线，未复测”或直接省略，不能伪装成本版本实测。

## 发布报告最小字段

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

只要上表中的任一项发生改变，就同步更新本文件、`docs/RELEASE_METRICS.en.md`、中英文 README，并重新生成 `docs/site/`。
