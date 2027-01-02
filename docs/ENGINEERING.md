# 工程、脚本与项目结构

> 目标：打开仓库就能判断“源码在哪、产物去哪、缓存能不能删、改完到底跑哪个脚本”。`src/` 与 `docs/` 是权威源；`build/`、`temp/` 都是可重建产物且不入库。

### 目录职责

| 路径 | 作用 | 是否提交 |
|---|---|---|
| `src/include/` | 公共兼容聚合头（`ZufyUI.h`、`ZufyUIWidgets.h`、`ZDataViewer.h`、`ZufyUIWindowTool.h`、`ZufyUIProfessional.h`、`ZufyUIDsl.h` 等）；使用库时把此目录加入包含路径 | 是 |
| `src/include/ZufyUI/core/` | 基础类型、信号、样式桥、UIElement、布局、PageHost、菜单、Window、Application；`WindowAccessibility.inl` 是 `Window.h` 自带的 UIA/调试实现续篇 | 是 |
| `src/include/ZufyUI/style/`、`platform/`、`drawing/` | Style；拖放/输入/原生 HWND 宿主；图片、矢量与 DrawSurface（`Drawing` 目标只含低层图片/矢量，`Draw.h` 归 `Controls` 目标） | 是 |
| `src/include/ZufyUI/controls/` | 按控件族拆分的 12 个头：WidgetBase、基础控件、组合开关、输入滚动、导航分栏、抽屉文本设置、菜单面板、Flyout、反馈、日期时间、扩展表单、Icons | 是 |
| `src/include/ZufyUI/data/`、`charts/` | DataEditing、ViewCore、ListView、TableView、TreeView、DataGrid 与 Charts | 是 |
| `src/include/ZufyUI/services/`、`professional/`、`dsl/` | 窗口工具/标题栏/对话框、专业控件与指令式 DSL | 是 |
| `src/include/ZufyUI/modules/` | 可选 C++20 named modules（`ZufyUI.Core/Widgets/Data/Professional.ixx`）与 `ModuleData.h` 头单元聚合器；默认 header-only 构建不依赖它 | 是 |
| `src/include/ZufyUI/declarative/` | 可选的类型化节点、JSON 运行时、组件注册与绑定 | 是 |
| `src/ZufyUIDeclarativeDemo/` | 当前展厅的 C++ 宿主、JSON 页面与资源 | 是 |
| `src/demo/` | 已归档的命令式 Demo（仅维护），含 `ZufyUI.cpp`、`pch.h/cpp`、`resource.h`、`ZufyUI.rc`、`ZufyUI.ico`、`small.ico` | 是 |
| `src/tests/` | 测试公共设施 `test_pch.h/cpp`、`test_harness.h`，以及 CMake/命名模块冒烟源 | 是 |
| `src/tests/modules/` | 按模块拆分的 16 个完整自测源：core-layout、async、controls、style-safety、signals、flyout、input-controls、data-editing、professional、debugger-inspection、declarative、declarative-registry、declarative-runtime、designer 与 settings-store 等 | 是 |
| `src/tests/multi_tu/` | 五个独立编译单元（core/controls/data/professional/main），只包含各自最小模块头后链接，验证 ODR、内联状态与依赖闭合 | 是 |
| `src/tests/benchmarks/` | 聚焦 Core 与聚合 Widgets 的干净编译探针；仅供 `benchmark_build.ps1` 使用 | 是 |
| `src/ZufyUIDebugger/`、`src/ZufyUIDesigner/` | 官方自绘调试器 vNext 与设计器的工程与源码 | 是 |
| `src/ai/mcp/` | 标准库 Python 的只读优先 MCP 工作流与设计稿事务实验 | 可选开发工具 |
| `src/ZufyUI.slnx`、`src/ZufyUI.vcxproj` | MSBuild 解决方案与 Demo 工程入口 | 是 |
| `src/CMakeLists.txt`、`src/CMakePresets.json` | CMake 3.28+ 模块化 INTERFACE 目标、三个 smoke 与可选命名模块构建入口 | 是 |
| `tools/` | 构建、测试、诊断、文档和发布辅助脚本；脚本统一用 `$PSScriptRoot`/相对路径定位仓库 | 是 |
| `docs/src/` | API、附加信息、第三方贡献的 Markdown 源：`API*.md`、`APPENDIX*.md`、`CONTRIBUTORS*.md` | 是 |
| `docs/site/` | 由 `tools/build_docs.py` 生成的正式静态文档站，发布时整体同步到 gh-pages | 是 |
| `docs/snippets/` | 文档代码样例（如最小可运行程序 `minimal.cpp`） | 是 |
| `docs/images/` | README/文档使用的截图素材 | 是 |
| `docs/diagrams/` | 图表/截图源程序与说明 | 是 |
| `docs/dev/` | 历史交接文档与开发经验（`HANDOFF.md`，路径以当前 AGENTS 为准） | 是 |
| `docs/` 根文件 | `site.json` 站点配置、`README.md` 文档入口、`pitfalls.md` 易错点、`community-feedback.md` 反馈记录、站点图标 | 是 |
| `build/demo/<平台>/<配置>/` | Demo 构建结果：`ZufyUI.exe`、Debug PDB、`SystemDump/` | 否 |
| `build/debugger/<平台>/<配置>/`、`build/designer/<平台>/<配置>/` | Debugger / Designer EXE 及对应 Debug PDB | 否 |
| `build/obj/<项目>/<平台>/<配置>/` | MSBuild 生成的 `.obj/.tlog/.pch` 等中间文件 | 否 |
| `build/cmake/` | CMake 配置/构建目录、`bin/<配置>/` smoke 可执行文件、可选 C++20 modules 的 IFC/OBJ 缓存与编译基准 `benchmarks/latest.json` | 否 |
| `build/tests/bin/<平台>/<配置>/` | 16 个测试模块编译出的独立 EXE（按平台/配置分别输出） | 否 |
| `build/tests/symbols/<平台>/<配置>/` | 测试模块的 Debug PDB（与 EXE 分开放） | 否 |
| `build/tests/logs/<平台>/<配置>/<run-id>/` | 每次运行的逐模块 stdout/stderr 与 `compile/` 编译日志 | 否 |
| `build/tests/results/<平台>/<配置>/` | 每次运行的 `summary.txt`、`latest.txt`、`latest-log.txt` | 否 |
| `build/tests/helpers/` | 多 TU 等测试辅助程序，和主测试 EXE/日志/符号隔离 | 否 |
| `temp/test-cache/<平台>/<配置>/` | 共享测试 PCH、模块 `.obj`、哈希戳，供增量编译复用 | 否 |
| `temp/benchmarks/` | 编译基准的临时 OBJ 与日志 | 否 |
| `temp/ascii/` | `export_ascii.py` 默认生成的纯 ASCII 临时分发副本 | 否 |
| `.github/`、`.gitee/` | GitHub/Gitee 的 Issue/PR 模板、GitHub Actions CI 与 Release Demo 自动上传 workflow | 是 |
| 仓库根文件 | `AGENTS.md` 工程/协作硬规则、`TODO.md` 权威待办、`CHANGELOG*.md`、`README*.md`、`THIRD_PARTY_NOTICES.md`、`LICENSE` | 是 |

`build/` 只允许出现 `cmake/`、`demo/`、`debugger/`、`designer/`、`obj/`、`tests/` 六个顶层分类；缓存只放 `temp/`。旧实验目录、`final*`、`provider-test*`、源码和散落日志不进入 `build/`，`tools/check_repo.ps1` 会拦截违规顶层条目。

### 模块分层与兼容路线

默认构建仍是纯 header-only：旧聚合头继续作为兼容入口，所有既有 `#include`、签名、信号与默认 Fluent 行为不变。内部实现按依赖单向分层，`tools/check_modules.py` 会拒绝未分类头、向上依赖、兼容头反向包含、循环与缺失的命名模块接口：

| 层 | 目录 | 规则 |
|---|---|---|
| L0 | `core/`、`style/`、启动所需的 `FrameClock.h`/`Acrylic.h` | 不依赖控件或高层服务；UIA/调试桥属于 Window 核心契约 |
| L1 | `platform/`、`drawing/Images.h`、`drawing/Vector.h` | 依赖 L0 |
| L2 | `controls/`（含 `drawing/Draw.h`） | 依赖 L0-L1；每个控件族按实际使用包含下层头 |
| L3 | `data/`、`charts/` | 依赖 L0-L2 |
| L4 | `services/`、`professional/` | 依赖 L0-L3 |
| L5 | `dsl/` | 只提供指令式语法糖，依赖 L0-L4 |

CMake 对应提供 `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All`。可选 C++20 路线由 `src/include/ZufyUI/modules/*.ixx` 导出 `ZufyUI.Core / Widgets / Data / Professional`；Windows SDK 的 WRL inline static 由独立 bridge TU 补齐，`d2d1helper.h` 的内部链接常量由导入方普通包含处理，不强迫默认用户切换构建方式。

### 所有脚本与工具

| 文件 | 作用 |
|---|---|
| `tools/build.ps1` | 一键工程入口：BOM 检查 → 构建 Demo → Debugger → Designer → 调用测试脚本；支持 `-Configuration Release/Debug`、`-Platform x64/x86`、`-SkipDebugger`、`-SkipDesigner`、`-SkipTests`、`-ForceTestRebuild` |
| `tools/run_tests.ps1` | 多模块测试构建与运行器：共享 PCH 缓存、按模块增量编译、并行运行、失败隔离、日志/结果保留；支持 `-Suite`、`-ListSuites`、`-BuildOnly`、`-ForceRebuild`、`-MaxParallel`、`-BuildParallel` |
| `tools/check_repo.ps1` | 发布/提交前质量门禁：API 中英代码块 parity、BOM、目录布局、`build` 卫生、PowerShell ASCII/语法、Python 语法、diff 空白、`docs/site` 内部链接扫描；可加 `-SkipDocs` 快跑 |
| `tools/check_modules.py` | 静态校验 45 个模块头/续篇的归属层、引用目标、向上依赖、循环和可选 `.ixx` 接口声明；由 `check_repo.ps1` 调用 |
| `tools/clean_build.ps1` | 安全清理 `build/`（加 `-IncludeTemp` 同时清理 `temp/`）：确认进程未占用并校验删除路径均在目标目录内 |
| `tools/ensure_bom.ps1` | 给缺 BOM 且含非 ASCII 的 C++/PowerShell 源码补 UTF-8 BOM；`-Check` 只检查不写入，`-Root` 可指定根目录 |
| `tools/configure_dumps.ps1` | 管理员 PowerShell 下把 WER `LocalDumps\ZufyUI.exe` 的 `DumpFolder` 指到 `build/demo/<平台>/<配置>/SystemDump/`，保留既有 DumpCount/DumpType；非管理员会提示目标路径并退出 2 |
| `tools/vs_tools.ps1` | 供其他脚本 dot-source 的 VS 工具链定位函数：通过 vswhere / `VSINSTALLDIR` 解析 VS、MSBuild、CMake 与 `vcvars*.bat`，不写死安装路径 |
| `tools/run_multi_tu_test.ps1` | 无共享 PCH 地并行编译 5 个独立 TU，按 core/controls/data/professional 边界链接并运行 ODR/依赖闭合冒烟 |
| `tools/build_modules.ps1` | 可选 MSVC C++20 named modules：编译/缓存 header units 与四个模块 IFC，编译 WRL bridge，构建并运行 `module_smoke.exe`；支持 `-ForceRebuild` 与 x64/x86、Release/Debug |
| `tools/benchmark_build.ps1` | 记录热缓存测试准备、PCH 下单模块编译、干净 Core 探针与聚合 Widgets 探针耗时，输出 `build/cmake/benchmarks/latest.json` |
| `tools/build_docs.py` | 文档站包装器：读取 `src/include/ZufyUI/core/Foundation.h` 版本、选 `docs/site.json`、调用通用 md2html，并固定输出到 `docs/site/`；支持 `--lang zh/en/both` |
| `tools/package_demo.ps1` | 把已构建的 `Release | x64` Demo、`WebView2Loader.dll`、README、LICENSE、第三方声明与 WebView2 许可证打包到 `temp/release-demo/`，输出 zip 与 SHA256 路径；由 GitHub Release workflow 调用 |
| `tools/check_api_parity.py` | 校验 `docs/src/API.md` 与 `API.en.md` 各章节代码块的方法集合与行数一致 |
| `tools/export_ascii.py` | 生成纯 ASCII、无 BOM 的临时源码/文档导出（默认 `temp/ascii/`）；保留字符串转义并输出 `EXPORT_REPORT.txt` |
| `tools/make_icon.py` | 生成 `docs/icon.{png,ico,svg}` 与 `src/demo/{ZufyUI.ico,small.ico}` 草稿图标 |
| `tools/colorscan.py` | 扫描硬编码主题色分布，辅助审查颜色 token 覆盖 |
| `tools/ascii_map.json` | `export_ascii.py` 使用的中文字符串/字体名替换映射 |
| `tools/color_inventory.md` | 历史硬编码颜色审计快照（只读参考，不参与运行时） |

### 常用工程命令

```powershell
# 构建 + Debugger + 完整测试（Release x64）
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64

# 只跑某个 suite；脚本只启动匹配模块
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite flyout

# 打包 GitHub Release 使用的 x64 Demo（需先完成 Release|x64 构建）
powershell -ExecutionPolicy Bypass -File tools/package_demo.ps1 -Tag v2.3.5

# 列出全部 suite / 只编译不运行
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -ListSuites
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -BuildOnly

# 提交前快速门禁 / 彻底清理构建与缓存
powershell -ExecutionPolicy Bypass -File tools/check_repo.ps1 -SkipDocs
powershell -ExecutionPolicy Bypass -File tools/clean_build.ps1 -IncludeTemp

# CMake 目标与 smoke（使用 Visual Studio 生成器；也可通过 CMakePresets）
cmake -S src -B build/cmake/local-x64 -A x64
cmake --build build/cmake/local-x64 --config Release --parallel
.\build\cmake\bin\Release\zufyui_cmake_core_smoke.exe
.\build\cmake\bin\Release\zufyui_cmake_data_smoke.exe
.\build\cmake\bin\Release\zufyui_cmake_smoke.exe

# 多 TU 边界验证 / 可选 C++20 named modules / 编译基准
powershell -ExecutionPolicy Bypass -File tools/run_multi_tu_test.ps1 -Platform x64 -Configuration Release
powershell -ExecutionPolicy Bypass -File tools/build_modules.ps1 -Platform x64 -Configuration Release
powershell -ExecutionPolicy Bypass -File tools/benchmark_build.ps1 -Platform x64 -Configuration Release

# 重新生成文档站（固定写回 docs/site）
python tools/build_docs.py --out-dir docs/site --md2html ..\md2html\zufydocs.py
```
