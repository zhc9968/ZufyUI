**社区提供的思路**：路径和文件输入不是单一文本框；需要文件、目录、另存、过滤器、多选、拖入、错误态和业务校验。

**官方版落地**：`PathPicker` 使用真实 `FileDialog` Shell API，右侧按钮打开系统选择器；支持拖入、取消/应用和常驻拖放 Flyout。`FileDropZone` 把文件扩展名、数量上限、文件/文件夹类型策略交还调用方。

**官方版改进**：社区式“通用路径输入”被细化为结构化 `ValidationError`：空值、非法字符、不存在、类型不匹配、IO 错误分别显示具体文案；新增 `SetAllowEmpty` 让特殊业务可以接受空路径。Shell owner 必须是主窗口，打开前隐藏置顶 Flyout，之后恢复；取消/应用直接关闭 Flyout 并调用 `ShowActivate(Window::ActivateMode::All)` 找回主窗口。