# ZufyUI MCP 实验服务

独立的标准库 Python 进程。默认使用合成快照和随附的声明式样例，只读。没有联网、自动发现进程、修改窗口或把声明式构造嵌入渲染层的逻辑。Windows 实测 Python 3.14.4，建议 Python 3.11 或更高。

## 运行

```powershell
Set-Location C:\project\ZufyUI\src\ai\mcp
py -3 -B -m unittest discover -v
py -3 -B zufyui_mcp.py
```

最后一条命令等待标准输入。编辑器中将 vscode.mcp.json 的 servers 项合入 .vscode/mcp.json，Claude Desktop 将 claude_desktop_config.example.json 的 mcpServers 项合入现有配置。两个模板只读，保留其他服务。安装位置改变时同步调整绝对路径。没有 py 启动器时把 command 改为解释器绝对路径并删掉 -3。只启用可信目录中的程序。

可选启动参数如下，文件和进程输入源二选一。设计稿目录独立指定。

```powershell
py -3 -B zufyui_mcp.py --snapshot "C:\captures\snap_001.txt"
py -3 -B zufyui_mcp.py --workspace "C:\drafts\sample"
py -3 -B zufyui_mcp.py --workspace "C:\drafts\sample" --allow-write
py -3 -B zufyui_mcp.py --timeout 2 --bridge py -3 -B file_bridge.py snapshot.json
```

## 协议

stdio，UTF-8，按 LF 分隔的 JSON-RPC 2.0 对象。单请求至多 1 MiB，不支持批处理。先 initialize，再 notifications/initialized。支持 2025-11-25 和 2025-06-18，遇到其他版本返回前者供客户端决定。ping 随时可用。工具目录单页，只有 tools 能力。以下每行是一条输入。通知无响应。

```jsonl
{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"local","version":"1"}}}
{"jsonrpc":"2.0","method":"notifications/initialized"}
{"jsonrpc":"2.0","id":2,"method":"tools/list"}
{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"inspect_elements","arguments":{"id":"save"}}}
{"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"design_read"}}
```

工具返回 result.structuredContent 和同内容的 text JSON，结构化值上限 2 MiB，双份编码后整条响应会更大。工具执行错误用 isError=true，含 code、message。解析失败 -32700，请求结构错误 -32600，未知方法 -32601，未知工具与参数错误 -32602，未完成握手 -32002，内部错误 -32603。通知不会触发工具，非法输入不会终止下一请求。串行执行，无异步取消和进度通知。

## 调试适配器

- 直接读取 ZufyUIDebugger 的“保存快照”文件，支持带 BOM 的 UTF-16 或 UTF-8。请用包含 cmd 段落的快照。“导出调试树”平铺 TSV 没有完整层级，不能恢复树。忽略 cmd 13 错误日志。
- 可传 JSON，参照 snapshot.json。meta 用于标记来源、时间及修订。每个工具读取一次，跨调用不保证同帧。直接提供 tree、frame_stats、present_damage、paint_plan、cache 中的任意对象或数组即可，缺失项返回 unavailable。也可放入 zuf1_tree、zuf1_frame 原始文本以及 inspection 对象，键为 "24"、"25"、"26"，值为带 OK 首行的完整回包。显式 JSON 分区优先。
- v2.5.1 的 cmd 3/4 可能包含进程内多个窗口，树只覆盖可见的辅助功能子树，名称含制表符或换行可能使文本不可解析。vNext 命令按目标窗口返回，保留原始键值字符串，包括 trace.valid、截断标志和原始记录。不能从截断的 paint.op 字符串推定完整几何。检查 window.hwnd、frame.number、trace.renderSerial 后再比较。调试快照可能含用户文本，作为数据处理，分享前脱敏。
- 进程模式每次读取启动一次配置好的可信命令，--bridge 必须最后给出，后续参数全部传给子进程。stdin 发送单行 `{"op":"snapshot","section":"tree"}` 随后关闭，stdout 只允许一个 UTF-8 JSON 快照对象，退出码 0。file_bridge.py 是可运行的参考实现。超时默认 2 秒，可设 0.05 至 30 秒，限制 stdout 1 MiB，丢弃 stderr。超时终止直接子进程，禁止适配器派生持有管道的后台进程。启动、系统文件 I/O 和子孙进程没有沙箱或硬实时保证，使用本地文件和可信可执行文件绝对路径。RPC 不接受命令或路径。

|工具|参数与含义|
|---|---|
|inspect_elements|id、type 精确匹配，query 在名称、类型和 ID 中忽略大小写搜索。offset 从 0 起，limit 1–200，默认 50。path 是窗口根开始的索引数组|
|tree|完整根列表，ZUF1 的 rectDIP 为 x、y、宽、高|
|frame_stats|优先 cmd 24，其次 25 或 3。旧格式时间转为 Ms 数值|
|present_damage|优先 25，其次 24。区分策略、累计值、当前帧。物理 RECT 为左上右下，DIP 种子另列|
|paint_plan|cmd 25。没有调试帧时不补造操作|
|cache|cmd 26 或 24 摘要|
|design_read|返回固定 design.json 的 document、sha256 和 writable。不存在时哈希为 missing|
|design_validate|校验可选 document 或当前文件，返回节点数或首个错误|
|design_preview|同样接受可选 document，返回转义后的 SVG 字符串。只模拟行列和尺寸，省略实际字体测量、主题、卡片内边距和交互|
|design_export|可选 document，format 默认 json，可选 cpp。仅返回内容，不写文件|
|design_write|expected 加完整 document，仅创建候选|
|dry_run|expected 加完整 document 或 id 加非空 props 局部补丁，仅创建候选|
|apply|token 加 confirm，确认预检的 after 哈希|
|undo|receipt 加 confirm，确认当前文件哈希，恢复原始字节或撤回首次创建|

## 设计稿范围

- 默认 design.json 使用官方工作区的 zufyui.decl.v1，根为 Column 或 Row，叶为 Label 或 Button。兼容社区 zufyui.ui.v1 的对应 ColumnBox、RowBox 子集。每个节点 type、id 必填，props、children 可选，支持 width、height，容器 spacing，叶 text。ID 唯一。拒绝未支持的 action、binding、include 和扩展属性。两者均可导出 Windows C++ 的 InstallDesign 函数，调用方提供 Window 并使用 /utf-8。
- 原生 zufyui.designer.v1 使用 nextId、根 Column、平铺属性，支持 Column、Row、Card、Label、Button、TextBox、CheckBox、Toggle、Progress。参见 native.py 的 DEFAULTS 和 RANGES。预检补丁会直接修改同名平铺属性。JSON 输出使用 ASCII Unicode 转义以适配 DesignerSerialization.h。原生稿的 C++ 导出请走 DesignerCodegen.h，服务返回 unsupported 以避免丢字段。
- 实验上限为 128 KiB、512 节点、24 层子节点、每段文本 2048 字符。子集校验不替代官方校验。更大文件或未知字段必须在源工具处理，不能靠预检绕过。提交会重新序列化 JSON，撤销按字节还原。

## 写入与恢复

1. 默认没有写入权限。主机显式传入 --allow-write 和已存在的专用 --workspace。只使用该目录下的 design.json、.zufy.lock、临时文件和 .zufy-undo-*.json。避免网络盘、重定向路径和其他用户可改写的目录。
2. design_read 取原始 SHA-256。调用 dry_run，例如 `{"expected":"<当前哈希>","id":"save","props":{"text":"保存副本"}}`。首次创建用 design_write，expected 为 missing。检查 document、added、removed、changed、before 和 after。列表只描述局部节点差异，核对完整候选才能发现顶层元数据或格式变化。
3. 客户端必须另行向用户展示并确认操作。apply 参数为 `{"token":"<候选令牌>","confirm":"<after>"}`。令牌绑定当前进程、原哈希和固定候选，保留最近 16 份，300 秒过期，使用后重新预检。哈希防止误提交，不证明有人审批。建议客户端对 apply 和 undo 强制人工授权。
4. 成功后保存 receipt 与 sha256。undo 参数为 `{"receipt":"<收据>","confirm":"<sha256>"}`，可跨重启。文件已改变则停止。收据含原稿明文的 Base64 编码，按敏感文件保管。回执只证明磁盘提交，不能推断应用已加载或成功显示。
5. 同目录临时文件写入并 fsync，合作进程使用系统锁，替换前重新核对版本。外部编辑器不遵守锁时仍有竞态。禁止并行手改、替换目录或恢复旧收据。崩溃后查 RECOVERY.md。

## 集成

一起迁移 zufyui_mcp.py、common.py、inspector.py、native.py、design.py、workspace.py 和两个样例到独立工具目录。把样例输入换成官方 --snapshot 或固定只读进程。不要把 Python 加进生产 UI 构建。file_bridge.py 为进程适配示例，test_lab.py 为标准库测试，check_native.py 为可选的 MSVC 互操作验证，迁移后调整其中的 SOURCE。可在当前目录的 x64 Developer PowerShell 运行 `py -3 -B check_native.py`，需要工作区内的 vNext 头文件。该脚本只在本目录临时编译探针，不构建正式项目。

对接参考 [MCP 生命周期](https://modelcontextprotocol.io/specification/2025-11-25/basic/lifecycle)、[工具协议](https://modelcontextprotocol.io/specification/2025-11-25/server/tools)、[VS Code 配置](https://code.visualstudio.com/docs/copilot/reference/mcp-configuration)、[Claude Desktop 本地服务](https://modelcontextprotocol.io/docs/develop/connect-local-servers)。

