**原作者提供的思路**：窗口不能只有 `Create/Show`。弹窗还需要 placement、移动边界、owner 跟随、关闭原因、可拦截关闭、标题栏按钮状态同步，以及首帧稳定显示。

**官方版实际吸收**：`Placement`、`MoveBounds`、`CloseReason`、`CloseRequested` / `CloseAccepted`、owner 移动边界、`DefaultTitleBar` 最大化/关闭联动和弹窗首帧 `RenderNowSync`。这些行为参考社区早期提交 `33c9d7e` 后手工适配，不是覆盖社区窗口类。

**官方版的后续改进**：在真实崩溃中继续补强了窗口消息栈保活（`enable_shared_from_this` + `WndProc` 局部 `shared_ptr`）、窗口在 `Closed` 回调前退出全局登记表，以及 `RunModal` 进入模态循环前释放父窗口鼠标捕获。这样社区思路进入官方版后，更适合复杂的 Shell 模态框和同步析构场景。