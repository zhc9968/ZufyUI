# ZufyUI 声明式组件展厅

从首页进入设备工作台，按连接状态筛选设备、翻页、查看单元格位置，再试着拖动拓扑节点。展厅共有 30 个页面。侧栏可以搜索页面或控件，首页保留最近访问的入口。

## 在本地运行

从仓库根目录打开 Visual Studio x64 开发者命令提示符。

```bat
msbuild src\ZufyUIDeclarativeDemo\ZufyUIDeclarativeDemo.vcxproj /p:Configuration=Release /p:Platform=x64
build\declarative-demo\x64\Release\ZufyUIDeclarativeDemo.exe
```

从仓库构建目录启动时，宿主优先打开 [ui/main.zufyui.json](ui/main.zufyui.json)。发布到其他目录时要保留 EXE 旁的整个 `ui/`。也可以把入口文件路径作为第一个参数传给 EXE。自定义页面使用自己的命令时，需要在宿主注册对应的 `Action`。

## 改一处，看结果

| 想试什么 | 打开哪个文件 | 如何验证 |
| --- | --- | --- |
| 热重载 | [首页](ui/pages/01_home.json) | 改副标题并保存。再故意少写一个逗号，确认解析失败时旧界面仍可操作。修复后保存即可恢复。 |
| 数据与布局 | [表格](ui/pages/06_table_view.json) 和 [树](ui/pages/07_tree_view.json) | 拉宽、收窄窗口，检查末列和滚动条。编辑时观察浮窗与原数据的关系。 |
| 背景与主题 | [窗口与材质](ui/pages/11_window_props.json) | 选择亚克力，调整色调透明度，选定叠加色后切换主题。系统能力会影响最终效果。 |
| 图表与事件 | [折线图](ui/pages/16_line_chart.json) | 移动鼠标查看数值，刷新数据后比较曲线。 |
| 组合应用 | [设备工作台](ui/pages/30_overview.json) | 切换筛选、页码和工具页签，观察节点清单和状态提示。 |

## 从页面追到 C++

- [入口](ui/main.zufyui.json) 组合导航、页面、样式与 [设计令牌](ui/tokens.json)。页面的 `events` 将信号映射到命令名。
- [宿主](ZufyUIDeclarativeDemo.cpp) 创建窗口，初始化模型、注册命令并启动 `Runtime::Watch`。[交互实现](ExtendedActions.inc) 处理页面联动和设备数据。[GalleryArt.h](GalleryArt.h) 提供绘制内容。
- 数据源、富单元格、独立窗口、托盘、嵌入式 HWND 和 WebView2 等需要 C++ 对象或系统句柄的功能由宿主接入。WebView2 页面另需对应的 Loader 和运行时。

## 不显示窗口的校验

```bat
build\declarative-demo\x64\Release\ZufyUIDeclarativeDemo.exe --validate --report validate.txt
```

这条命令检查展厅结构、保留单元格、示例数据和设备操作。报告中应有 `ok=1`、`pages=30`、`diagnostics=0`。它针对展厅预设页面和 ID。检查自己的文档可使用 [Runtime](../../docs/DECLARATIVE.md) 的 `LoadFile`、`LastError` 与 `Diagnostics`。

原 [命令式 Demo](../demo/) 保留构建入口，进入维护状态。新增演示统一放在这里。
