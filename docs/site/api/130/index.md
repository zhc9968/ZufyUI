###block_green_start
**推荐**

- 每个可交互控件设可访问名和稳定 automation id；动作前框架会复查可见、启用与生命周期。
###block_green_end

###block_orange_start
**警告**

- Window 只能在 STA UI 线程创建；`ProviderOptions_UseComThreading` 使外部 STA/MTA 客户端调用经 COM 封送回该 STA。嵌套消息循环重入仍发生在同一 UI 线程，不得把 provider 改成依赖任意 RPC 线程直接访问 UIElement。
###block_orange_end

- UI Automation 提供程序实现在核心 `core/WindowAccessibility.inl`；元素侧 API 见「元素基类」。
- 窗口侧：`SetAccessibilityEnabled(bool)`（默认开）、`FocusElement`、`GetFocused/Hovered/PressedElement`。

###block_red_start
**易错**

- 库**不存历史、不读写文件**，提供程序只反映当前帧。`WM_GETOBJECT` 仅在开启时处理。
###block_red_end