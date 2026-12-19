**社区提供的思路**：桌面应用需要日志、代码、终端、Hex、JSON、Markdown、图像查看、停靠、Ribbon、节点图和 WebView 宿主等专业件；接口应尽量独立于具体应用。

**官方版保留**：`LogViewer`、`CodeEditor`、`TerminalView`、`HexView`、`JsonViewer`、Markdown/Editor、`ImageViewer`、`DockingManager`、`RibbonBar`、`DiagramCanvas` 和 WebView2 宿主适配。

**官方版删减/延后**：PropertyGrid、VirtualTreeGrid、Timeline、DiffViewer、CommandPalette、CommandBar 属于社区私有或高度组合策略，官方主线不提供；FileExplorer 改为 ZExplorer 风格独立扩展待办。官方还给 Markdown 行内代码、DiagramCanvas 文本边距/对齐、CodeEditor 当前行和选区颜色做了独立修正。