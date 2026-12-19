# 工程、脚本与项目结构

> 目标：打开仓库就能判断“源码在哪、产物去哪、缓存能不能删、改完到底跑哪个脚本”。`src/` 与 `docs/` 是权威源；`build/`、`temp/` 都是可重建产物且不入库。

### 目录职责

| 路径 | 作用 | 是否提交 |
|---|---|---|
| `src/include/` | 全部公共头文件（`ZufyUI.h`、`ZufyUIWidgets.h`、`ZDataViewer.h` 等）；使用库时把此目录加入包含路径 | 是 |
| `src/demo/` | Gallery Demo 的 `ZufyUI.cpp`、`pch.h/cpp`、`resource.h`、`ZufyUI.rc`、`ZufyUI.ico`、`small.ico` | 是 |
| `src/tests/` | 测试公共设施：`test_pch.h/cpp`（共享 PCH）、`test_harness.h`（CHECK / PumpUntil / 独立运行入口） | 是 |
| `src/tests/modules/` | 按模块拆分的 8 个测试源：core-layout、async、controls、style-safety、signals、flyout、input-controls、professional | 是 |
| `src/ZufyUIDebugger/` | 进程外调试器（UIA + 调试通道）的工程与源码 | 是 |
| `src/ZufyUI.slnx`、`src/ZufyUI.vcxproj` | 解决方案与 Demo 工程入口 | 是 |
| `tools/` | 构建、测试、诊断、文档和发布辅助脚本；脚本统一用 `$PSScriptRoot`/相对路径定位仓库 | 是 |
| `docs/src/` | API、附加信息、第三方贡献的 Markdown 源：`API*.md`、`APPENDIX*.md`、`CONTRIBUTORS*.md` | 是 |
| `docs/site/` | 由 `tools/build_docs.py` 生成的正式静态文档站，发布时整体同步到 gh-pages | 是 |
| `docs/snippets/` | 文档代码样例（如最小可运行程序 `minimal.cpp`） | 是 |
| `docs/images/` | README/文档使用的截图素材 | 是 |
| `docs/diagrams/` | 图表/截图源程序与说明 | 是 |
| `docs/dev/` | 历史交接文档与开发经验（`HANDOFF.md`，路径以当前 AGENTS 为准） | 是 |
| `docs/` 根文件 | `site.json` 站点配置、`README.md` 文档入口、`pitfalls.md` 易错点、`community-feedback.md` 反馈记录、站点图标 | 是 |
| `build/demo/<平台>/<配置>/` | Demo 构建结果：`ZufyUI.exe`、Debug PDB、`SystemDump/` | 否 |
| `build/debugger/<平台>/<配置>/` | `ZufyUIDebugger.exe` 及其 Debug PDB | 否 |
| `build/obj/<项目>/<平台>/<配置>/` | MSBuild 生成的 `.obj/.tlog/.pch` 等中间文件 | 否 |
| `build/tests/bin/<平台>/<配置>/` | 8 个测试模块编译出的独立 EXE（四配置共 32 个） | 否 |
| `build/tests/symbols/<平台>/<配置>/` | 测试模块的 Debug PDB（与 EXE 分开放） | 否 |
| `build/tests/logs/<平台>/<配置>/<run-id>/` | 每次运行的逐模块 stdout/stderr 与 `compile/` 编译日志 | 否 |
| `build/tests/results/<平台>/<配置>/` | 每次运行的 `summary.txt`、`latest.txt`、`latest-log.txt` | 否 |
| `build/tests/helpers/` | 预留给测试辅助程序，和测试 EXE/日志/符号隔离 | 否 |
| `temp/test-cache/<平台>/<配置>/` | 共享测试 PCH、模块 `.obj`、哈希戳，供增量编译复用 | 否 |
| `temp/ascii/` | `export_ascii.py` 默认生成的纯 ASCII 临时分发副本 | 否 |
| `.github/`、`.gitee/` | GitHub/Gitee 的 Issue/PR 模板与 GitHub Actions CI | 是 |
| 仓库根文件 | `AGENTS.md` 工程/协作硬规则、`TODO.md` 权威待办、`CHANGELOG*.md`、`README*.md`、`THIRD_PARTY_NOTICES.md`、`LICENSE` | 是 |

`build/` 只允许出现 `demo/`、`debugger/`、`obj/`、`tests/` 四个顶层分类；缓存只放 `temp/`。旧实验目录、`final*`、`provider-test*`、源码和散落日志不进入 `build/`，`tools/check_repo.ps1` 会拦截违规顶层条目。

### 所有脚本与工具

| 文件 | 作用 |
|---|---|
| `tools/build.ps1` | 一键工程入口：BOM 检查 → 构建 Demo → 构建 ZufyUIDebugger → 调用测试脚本；支持 `-Configuration Release/Debug`、`-Platform x64/x86`、`-SkipDebugger`、`-SkipTests`、`-ForceTestRebuild` |
| `tools/run_tests.ps1` | 多模块测试构建与运行器：共享 PCH 缓存、按模块增量编译、并行运行、失败隔离、日志/结果保留；支持 `-Suite`、`-ListSuites`、`-BuildOnly`、`-ForceRebuild`、`-MaxParallel`、`-BuildParallel` |
| `tools/check_repo.ps1` | 发布/提交前质量门禁：API 中英代码块 parity、BOM、目录布局、`build` 卫生、PowerShell ASCII/语法、Python 语法、diff 空白、`docs/site` 内部链接扫描；可加 `-SkipDocs` 快跑 |
| `tools/clean_build.ps1` | 安全清理 `build/`（加 `-IncludeTemp` 同时清理 `temp/`）：确认进程未占用并校验删除路径均在目标目录内 |
| `tools/ensure_bom.ps1` | 给缺 BOM 且含非 ASCII 的 C++/PowerShell 源码补 UTF-8 BOM；`-Check` 只检查不写入，`-Root` 可指定根目录 |
| `tools/configure_dumps.ps1` | 管理员 PowerShell 下把 WER `LocalDumps\ZufyUI.exe` 的 `DumpFolder` 指到 `build/demo/<平台>/<配置>/SystemDump/`，保留既有 DumpCount/DumpType；非管理员会提示目标路径并退出 2 |
| `tools/vs_tools.ps1` | 供其他脚本 dot-source 的 VS 工具链定位函数：通过 vswhere / `VSINSTALLDIR` 解析 VS、MSBuild 与 `vcvars*.bat`，不写死安装路径 |
| `tools/build_docs.py` | 文档站包装器：读取 `src/include/ZufyUI.h` 版本、选 `docs/site.json`、调用通用 md2html，并固定输出到 `docs/site/`；支持 `--lang zh/en/both` |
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

# 列出全部 39 个 suite / 只编译不运行
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -ListSuites
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -BuildOnly

# 提交前快速门禁 / 彻底清理构建与缓存
powershell -ExecutionPolicy Bypass -File tools/check_repo.ps1 -SkipDocs
powershell -ExecutionPolicy Bypass -File tools/clean_build.ps1 -IncludeTemp

# 重新生成文档站（固定写回 docs/site）
python tools/build_docs.py --out-dir docs/site --md2html ..\md2html\zufydocs.py
```
