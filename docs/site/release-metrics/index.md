# 版本敏感数据与发布复测清单

> 本文记录会随实现、优化、工具链和文档规模变化的数据。它不是“永远不变的规格”，而是每次版本更新必须重新测量的发布基线。README 中可以引用这些数字，但发布前必须以本版本的实测结果为准，同时更新中英文版本。

## 当前基线：v2.4.2

> `v2.4.2` 对局部呈现做正确性收尾：应用默认策略与面积阈值生效、所有提交阶段失败后持久整窗恢复、未缓存阴影与自定义绘制边界补齐；同时修正状态栏大表面透明度、数据编辑 Flyout 中文文案，并改用用户提供的 2000×1400 原图重制 README 功能图。由于改动触及 Direct2D Present 故障恢复与系统窗口行为，本版执行 Release/Debug × x64/x86 完整构建与测试。

| 项目 | 当前记录 | 口径与说明 | 主要位置 |
| --- | --- | --- | --- |
| 当前版本号 | **2.4.2** | 唯一来源是 `src/include/ZufyUI/core/Foundation.h` 的 `ZufyUI_VERSION_STRING`。 | 中英文 README、CHANGELOG、文档站 |
| Demo Release 二进制 | **4,050.0 KiB**（4,147,200 bytes） | Windows 11、MSVC `Release / x64` 的当前 Demo `ZufyUI.exe`。Demo 基本覆盖全部公开控件与主要功能路径，作为当前版本接近完整链接的上界样本；正式资产由 GitHub Release 工作流从标签重新构建。 | README 的“体积、内存与实测数据” |
| 按需链接探针 | Core smoke **36.5 KiB**；All smoke **599 KiB**（沿用 v2.3.8 基线，未复测） | 本版未修改模块边界、聚合入口或 CMake target；该行仅保留历史参考，不冒充 v2.4.2 重测结果。 | README、本文 |
| Demo 可选外部依赖 | `WebView2Loader.dll` **159,112 bytes**（约 155.4 KiB） | 仅 Demo / Release 包需要，不计入主库或 4,050.0 KiB 的 `ZufyUI.exe`。SDK 与许可证见 `THIRD_PARTY_NOTICES.md`。 | Release 包、README、第三方声明 |
| Demo 平均内存 | **153.2–157.9 MB Working Set，均值 157.2 MB；Private Bytes 均值 177.7 MB** | Windows 11、`Release / x64` 主进程，默认 1000×700 逻辑窗口在 DPI 200% 下为 **2000×1400** 像素，启用 Acrylic，WebView2 未打开；启动 8 s 后每 0.75 s 采样一次，共 20 次。外部进程另计；单机单次样本不是最低内存保证。 | README、本文 |
| 任务管理器旧/新进度环实拍 | 旧 v2.3.8：DWM GPU **49.9%**、ZufyUI GPU **8.1%**、总 GPU **58%**、DWM 内存 **230.8 MB**、ZufyUI 内存 **144.1 MB**；新 v2.4.1：DWM GPU **12.1%**、ZufyUI GPU **4.9%**、总 GPU **17%**、DWM 内存 **190.2 MB**、ZufyUI 内存 **135.0 MB** | v2.4.1 建立当前局部呈现主路径时的 Windows 11 任务管理器同级进程列稳态实拍，同一进度环页、1000×700@200% Acrylic：DWM GPU **−75.8%**、总 GPU **−70.7%**、DWM 内存 **−17.6%**；ZufyUI GPU **−39.5%**、内存 **−6.3%**、CPU **0.8%→0.3%**。v2.4.2 保持该主路径并补齐正确性边界，不重复宣称新的 GPU 降幅。 | README、本文、发布报告、用户现场截图 |
| 完整自测规模 | **17,469 项 / 0 失败（每配置；四配置合计 69,876 项）** | 本版最终功能代码的 10 个测试模块，在 Windows 11 上执行 Release/Debug × x64/x86；`test_async` 7,127、`test_controls` 698、`test_core_layout` 266、`test_data_editing` 277、`test_flyout` 114、`test_input_controls` 279、`test_professional` 251、`test_signals` 55、`test_style_safety` 8,370、`test_uia_threading` 32。 | README“质量与验证”、四配置测试结果 |
| 专项回归 | `--verify-lazy-pages` 30/30 页；`test_controls` 698 项；`test_input_controls` 279 项；`test_data_editing` 277 项 | 新增：应用默认策略实路径、面积阈值边界、Present 事务失败恢复分类、未缓存阴影伤害、自定义直接绘制 damage 上报、状态栏 SurfaceOpacity 与中文编辑 Flyout。 | README、测试结果 |
| 编译性能 | 热缓存准备 **638 ms**；PCH 单模块 **7.860 s**；Core 探针 **9.568 s**；Widgets 聚合探针 **13.215 s**（Core 聚焦包含耗时降低 27.6%） | 本版最终功能代码在当前机器与 MSVC `Release / x64` 工具链上的热缓存实测。 | README、`build/cmake/benchmarks/latest.json` |
| 文档站规模 | **328 个 HTML 页面 / 0 个内部链接缺失** | `tools/build_docs.py` 生成后由 `tools/check_repo.ps1` 扫描；新增中英文窗口局部呈现与脏矩形章节后为 328 个 HTML 文件。 | README、发布报告 |
| 功能截图与 Demo 描述 | Theme / Data / Charts 三张中英文功能图已按 **v2.4.2** 重制；HWND 图保持原样 | 原图为用户提供的 2000×1400 Windows 11 浅色 Bloom + Acrylic 实拍；Theme 展示 Fluent / 厂商渐变 / Gallery 三套 Provider，Data 展示打开的姓名 Flyout，Charts 展示平滑曲线、面积填充、标记与阴影。原图保存在 `docs/images/originals/`，顶部 68 px 无损裁切源为 `docs/images/gallery-*.png`（2000×1332），成品为 1920×1080 `docs/images/promo-*.png`。HWND 图按要求保留用户原始 PNG 裁切，不合成网页画面。 | `docs/images/originals/`、`docs/images/gallery-*.png`、`docs/images/promo-*`、中英文 README |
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
