# 版本敏感数据与发布复测清单

> 本文记录会随实现、优化、工具链和文档规模变化的数据。它不是“永远不变的规格”，而是每次版本更新必须重新测量的发布基线。README 中可以引用这些数字，但发布前必须以本版本的实测结果为准，同时更新中英文版本。

## 当前基线：v2.6.0

> v2.6.0 默认展厅改用声明式 JSON。构建环境为 Windows 11 26300、Visual Studio 18、MSVC、Windows SDK 10.0.26100.0。新增跨进程检查、原生 HWND 和 WebView2 加载路径，覆盖 x64 / x86 和 Release / Debug。

| 项目 | 当前记录 | 口径与说明 | 主要位置 |
| --- | --- | --- | --- |
| 当前版本号 | **2.6.0** | 唯一来源是 `src/include/ZufyUI/core/Foundation.h` 的 `ZufyUI_VERSION_STRING`。 | 中英文 README、CHANGELOG、文档站 |
| 声明式展厅 | 5,379.5 KiB (5,508,608 bytes) | 本机 Release x64 单文件，静态 CRT。GitHub 在 Windows runner 重新编译，字节数以对应的发布附件为准。 | ZufyUI.exe |
| 按需链接探针 | Core 36.5 KiB · Data 1,092.0 KiB · All 694.5 KiB · Companion 3,023.0 KiB | 四个 CMake 目标已分别编译并运行。 | CMake |
| WebView2Loader.dll | 159,112 bytes | 已计入单文件展厅。工具合集保留副本供归档示例使用，WebView2 Runtime 由系统提供。 | WebView2 SDK |
| 归档示例内存 | 工作集 155.80–168.60 MiB，均值 167.19 MiB。Private Bytes 均值 184.23 MiB。 | 命令式示例，Release x64，1000×700 DIP，175% DPI，1750×1225 像素，Acrylic，未打开 WebView2。启动 8 秒后每 0.75 秒采主进程，共 20 次。单文件版交由用户验收，未测内存。 | README |
| 任务管理器旧/新进度环实拍 | 旧 v2.3.8：DWM GPU **49.9%**、ZufyUI GPU **8.1%**、总 GPU **58%**、DWM 内存 **230.8 MB**、ZufyUI 内存 **144.1 MB**；新 v2.4.1：DWM GPU **12.1%**、ZufyUI GPU **4.9%**、总 GPU **17%**、DWM 内存 **190.2 MB**、ZufyUI 内存 **135.0 MB** | v2.4.1 建立当前局部呈现主路径时的 Windows 11 任务管理器同级进程列稳态实拍，同一进度环页、1000×700@200% Acrylic：DWM GPU **−75.8%**、总 GPU **−70.7%**、DWM 内存 **−17.6%**；ZufyUI GPU **−39.5%**、内存 **−6.3%**、CPU **0.8%→0.3%**。v2.5.1 延续该主路径并补齐多矩形/悬停范围，不重复宣称新的 GPU 降幅。 | README、本文、发布报告、用户现场截图 |
| 完整自测 | Release / Debug × x64 / x86，每配置 23,540 项，合计 94,160 项通过，0 失败。 | 每配置 17 个测试模块，资源专项 144 项。 | `build/tests/results/` |
| 专项验证 | 文件模式 30 页、1,703 节点、零诊断。单文件版静态核对 39 项 RCDATA。 | 五个翻译单元链接（x64 Release / Debug，x86 Release），x64 Release / Debug 命名模块，MCP 30 项通过。 | MSVC / Python |
| 编译基准 | 热缓存准备 2556 ms，PCH 单模块 17.341 s，Core 探针 13.519 s，Widgets 聚合探针 18.347 s | 2027-01-02 22:19 本地时间，MSVC x64 Release，与其他架构构建并行。仅供本机参考。 | `build/cmake/benchmarks/latest.json` |
| 文档站 | 332 个 HTML 页面 | 内部链接无缺失，双语 API 代码块一致。 | `tools/check_repo.ps1` |
| 功能截图 | 保留命令式展厅原图和解说。 | 截图用于说明主题、数据、窗口与图表。v2.6.0 的默认声明式页面布局有变化。 | `docs/images/` |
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
