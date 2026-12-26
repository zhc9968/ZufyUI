# 版本敏感数据与发布复测清单

> 本文记录会随实现、优化、工具链和文档规模变化的数据。它不是“永远不变的规格”，而是每次版本更新必须重新测量的发布基线。README 中可以引用这些数字，但发布前必须以本版本的实测结果为准，同时更新中英文版本。

## 当前基线：v2.3.6

> `v2.3.6` 未修改主库运行时或公开 API；完整自测与编译基准沿用 `v2.3.5` 的最后一次完整基线，本次按用户授权未重跑。Demo 二进制与文档页数为当前工作树实测。

| 项目 | 当前记录 | 口径与说明 | 主要位置 |
| --- | --- | --- | --- |
| 当前版本号 | **2.3.6** | 唯一来源是 `src/include/ZufyUI/core/Foundation.h` 的 `ZUFYUI_VERSION_STRING`。 | 中英文 README、CHANGELOG、文档站 |
| Demo Release 二进制 | **3,791 KiB**（3,881,984 bytes） | Windows 11、MSVC `Release / x64` 的当前 Demo `ZufyUI.exe`。Demo 基本覆盖全部公开控件与主要功能路径，作为当前版本接近完整链接的上界样本；正式资产由 GitHub Release 工作流从标签重新构建。 | README 的“体积、内存与实测数据” |
| 按需链接探针 | Core smoke **36.5 KiB**；All smoke **599 KiB** | 同一 `Release / x64` 工具链的 CMake 探针，仅用于展示 header-only 按需链接后的体积范围；不同探针的功能集合不同。 | README、本文 |
| Demo 可选外部依赖 | `WebView2Loader.dll` **159,112 bytes**（约 155.4 KiB） | 仅 Demo / Release 包需要，不计入主库或 3,791 KiB 的 `ZufyUI.exe`。SDK 与许可证见 `THIRD_PARTY_NOTICES.md`。 | Release 包、README、第三方声明 |
| Demo 平均内存 | **约 120–160 MB** | `ZufyUI.exe` 主进程日常交互观测；窗口 **2000×1400**、**DPI 200%**、启用 Acrylic。DPI 200% 使同逻辑尺寸的光栅像素数达到 100% 时的 4 倍，并提高 Direct2D / DirectComposition 表面与离屏缓存占用。WebView2 等外部进程另计。 | README、本文 |
| 完整自测规模 | 每套配置 **17,053 项 / 0 失败** | 最近一次完整运行时基线来自 `v2.3.5` 的 10 个测试模块，覆盖 Release/Debug × x64/x86；`v2.3.6` 无运行时改动且未重跑，沿用该基线。 | README“质量与验证”、测试日志 |
| 专项回归 | `native-hwnd-host` **36 项断言** | 覆盖外部 HWND 重父化、样式、尺寸、区域裁剪、显隐、脱离与销毁。 | README、测试结果 |
| 编译性能 | 热缓存准备 **644 ms**；PCH 单模块 **10.41 s**；Core 探针 **9.06 s**；Widgets 聚合探针 **12.89 s** | `v2.3.5` 在当前机器与 MSVC 工具链上的最后一次完整单次测量；`v2.3.6` 未重跑，沿用为上一版库层回归基线。 | README、`build/cmake/benchmarks/latest.json` |
| 文档站规模 | **318 个 HTML 页面 / 0 个内部链接缺失** | `tools/build_docs.py` 生成后由 `tools/check_repo.ps1` 扫描；新增文档或导航页面后数字会变化。 | README、发布报告 |
| 功能截图与 Demo 描述 | Theme / Data / HWND / Charts 四张功能图 | 截图必须取自当前 Demo；控件布局、示例按钮、主题渲染或界面语言变化后应重拍。HWND 图保留用户提供的原始 PNG 裁切，不合成网页画面。 | `docs/images/promo-*`、中英文 README |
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
