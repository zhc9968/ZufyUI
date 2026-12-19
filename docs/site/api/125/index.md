###block_green_start
**推荐**

- 每个可交互控件设可访问名和稳定 automation id；动作前框架会复查可见、启用与生命周期。
###block_green_end

###block_orange_start
**警告**

- UIA 回调可来自 COM/RPC 线程；provider/context/元素缓存必须锁保护，窗口释放前 detach。
###block_orange_end

- 由 `ZufyUIWindowTool.h` 提供 UI Automation 提供程序；元素侧 API 见「元素基类」。
- 窗口侧：`SetAccessibilityEnabled(bool)`（默认开）、`FocusElement`、`GetFocused/Hovered/PressedElement`。

###block_red_start
**易错**

- 库**不存历史、不读写文件**，提供程序只反映当前帧。`WM_GETOBJECT` 仅在开启时处理。
###block_red_end