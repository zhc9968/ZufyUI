**社区提供的思路**：弹层应有独立的触发器、自动翻转、嵌套层级、外部点击关闭、Esc 逐层关闭、焦点恢复、Pin 与拖动，而不是每个控件各写一套顶层窗口。

**官方版落地**：实现手动 `Flyout`、`Hover/Click/RightClick/Manual`、四向 placement、边缘翻转、嵌套、Pin、拖动、焦点恢复，以及被动点击透明的 `RichToolTip`。表面按主题 `Backdrop` 绘制，不使用 JSON 或声明式节点描述弹层内容。

**官方版改进**：PathPicker 的交互 Flyout 明确关闭淡入，避免第二次打开停在 65% 半透明；时钟在首显前连接；空白区域拖动改由 `WM_MOUSEMOVE` 直接驱动。针对“按钮打开 Shell 模态框，嵌套消息循环释放旧 Flyout，返回后旧 `OnMouseUp` 访问悬空 `this`”的崩溃，加入了窗口消息栈保活和登记表提前注销。