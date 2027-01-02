# ZufyUI 声明式组件展厅

从首页进入设备工作台，按连接状态筛选设备、翻页、查看单元格位置，再试着拖动拓扑节点。展厅共有 30 个页面。侧栏可以搜索页面或控件，首页保留最近访问的入口。本工程是 ZufyUI 的默认 Demo，也是 `src\ZufyUI.slnx` 的第一项。

## 在本地运行

从仓库根目录打开 Visual Studio x64 开发者命令提示符。

```bat
msbuild src\ZufyUIDeclarativeDemo\ZufyUIDeclarativeDemo.vcxproj /p:Configuration=Release /p:Platform=x64
build\demo\x64\Release\ZufyUI.exe
```

在仓库根目录运行 `tools\build.ps1 -Configuration Release -Platform x64` 时也会默认构建该主展厅。`tools\build.ps1` 只按调用者显式指定的 `-KillProcesses` 停止进程，不会默认结束正在运行的同名 Demo。

`build\demo\<平台>\<配置>\` 中的主展厅是单文件 `ZufyUI.exe`。Release 使用静态 CRT，`Gallery.rc` / `GalleryFiles.inc` 将 32 个 JSON、2 张 PNG 与按目标架构选择的 `WebView2Loader.dll` 以 RCDATA 内嵌到 EXE；默认无参数启动直接读取内嵌资源，不把页面释放到磁盘，不依赖 EXE 旁的 `ui/` 或 Loader，也不自动探测源码路径或启用文件 Watch。`build\declarative-demo\` 仅为兼容历史本地产物保留，当前默认输出路径是 `build\demo\`。

需要编辑磁盘上的 JSON 并热重载时，把入口文件路径作为第一个参数显式传入：

```bat
build\demo\x64\Release\ZufyUI.exe src\ZufyUIDeclarativeDemo\ui\main.zufyui.json
```

只有显式文件入口模式才从指定文件及其相对模块读取，并启动 `Runtime::Watch`。自定义页面使用自己的命令时，需要在宿主注册对应的 `Action`。

## 改一处，看结果

下表针对显式文件入口模式；请用上一节的入口路径参数启动，以便保存文件后触发 `Watch`。

| 想试什么 | 打开哪个文件 | 如何验证 |
| --- | --- | --- |
| 热重载 | [首页](ui/pages/01_home.json) | 改副标题并保存。再故意少写一个逗号，确认解析失败时旧界面仍可操作。修复后保存即可恢复。 |
| 数据与布局 | [表格](ui/pages/06_table_view.json) 和 [树](ui/pages/07_tree_view.json) | 拉宽、收窄窗口，检查末列和滚动条。编辑时观察浮窗与原数据的关系。 |
| 背景与主题 | [窗口与材质](ui/pages/11_window_props.json) | 选择亚克力，调整色调透明度，选定叠加色后切换主题。系统能力会影响最终效果。 |
| 图表与事件 | [折线图](ui/pages/16_line_chart.json) | 移动鼠标查看数值，刷新数据后比较曲线。 |
| 组合应用 | [设备工作台](ui/pages/30_overview.json) | 切换筛选、页码和工具页签，观察节点清单和状态提示。 |

## 从页面追到 C++

- [入口](ui/main.zufyui.json) 组合导航、页面、样式与 [设计令牌](ui/tokens.json)。这些源码文件经 `GalleryFiles.inc` 编入 EXE 的 RCDATA；页面的 `events` 将信号映射到命令名。
- [宿主](ZufyUIDeclarativeDemo.cpp) 创建窗口、初始化模型并注册命令；默认挂载内嵌资源，只有显式传入文件入口时才启动 `Runtime::Watch`。[交互实现](ExtendedActions.inc) 处理页面联动和设备数据。[GalleryArt.h](GalleryArt.h) 提供绘制内容。
- 数据源、富单元格、独立窗口、托盘与嵌入式 HWND 等需要 C++ 对象或系统句柄的功能由宿主接入。WebView2 宿主不会随程序启动创建，只在首次进入“原生窗口”页时初始化：内嵌的按架构 Loader 写入当前用户 `%LOCALAPPDATA%\ZufyUI-Gallery-<GUID>\WebView2Loader.dll` 独占目录，逐字节校验后加载，正常退出时尝试清理该文件与目录。WebView2 Runtime 仍必须由系统安装。
- RCDATA 单文件与按需提取私有 Loader 仅是 Demo 示例；没有通用打包器或 DLL 分发接口进入 ZufyUI UI 核心。

## 不显示窗口的校验

```bat
set "REPORT=C:\project\ZufyUI\build\declarative-validate.txt"
build\demo\x64\Release\ZufyUI.exe --validate --report "%REPORT%"
```

用 `--validate --report <path>` 可以在不显示主窗口的情况下校验展厅。相对路径基于当前工作目录。这条命令检查展厅结构、保留单元格、示例数据和设备操作。报告中应有 `ok=1`、`pages=30`、`diagnostics=0`。它针对展厅预设页面和 ID。检查自己的文档可使用 [Runtime](../../docs/DECLARATIVE.md) 的 `LoadFile`、`LastError` 与 `Diagnostics`。

## 归档与发布包布局

原 [命令式 Demo](../demo/) 与 `src\ZufyUI.vcxproj` 已作为归档保留，默认构建不再生成它。需要兼容性验证时显式运行 `tools\build.ps1 -Configuration Release -Platform x64 -IncludeImperativeDemo`，产物位于 `build\demo\<平台>\<配置>\archive\ZufyUIImperativeDemo.exe`，同目录带 `WebView2Loader.dll`。

发布时直接提供单文件主展厅 `ZufyUI.exe` 与其 SHA256，另提供工具合集 ZIP 与 SHA256。工具合集 ZIP 根目录布局为：

```text
ZufyUI.exe                 单文件声明式主展厅（默认 Demo）；无需外置 ui/ 或 Loader
ZufyUIDebugger.exe         官方调试器
ZufyUIDesigner.exe         官方设计器
ZufyUIImperativeDemo.exe   兼容性保留的命令式归档
WebView2Loader.dll         供命令式归档等原有组件使用；主展厅不读取这个外置文件
README.md / README.en.md / LICENSE / THIRD_PARTY_NOTICES.md / WebView2-LICENSE.txt / WebView2-NOTICE.txt
```

新增官方演示统一放在本工程。
