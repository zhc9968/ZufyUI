```cpp
enum class DisplayAffinity { Allow, ExcludeFromCapture, MonitorOnly };
inline static DisplayAffinity DefaultDisplayAffinity = DisplayAffinity::Allow;
bool Window::SetDisplayAffinity(DisplayAffinity);
Window::DisplayAffinity Window::GetDisplayAffinity() const;
bool Window::IsDisplayAffinityApplied() const;
bool Window::SetApplicationDisplayAffinity(DisplayAffinity);
bool Window::SetFullscreen(bool);   bool Window::EnterFullscreen();   bool Window::ExitFullscreen();
bool Window::ToggleFullscreen();    bool Window::IsFullscreen() const;
ZSignal<DisplayAffinity, bool> Window::DisplayAffinityChanged;
ZSignal<bool> Window::FullscreenChanged;
```
- `ExcludeFromCapture` 对应 `WDA_EXCLUDEFROMCAPTURE`，要求 Windows 10 2004+；`MonitorOnly` 对应兼容的 `WDA_MONITOR` 受保护内容语义。`Allow` 恢复捕获。
- 单窗口设置立即应用到已有 HWND；创建前设置会缓存，并在 `Create` / 首次显示时应用。`SetApplicationDisplayAffinity` 会同时覆盖所有当前窗口，并成为后续窗口默认值。
- `SetDisplayAffinity` 的返回值表示系统是否接受策略；失败不会关闭窗口，可通过 `IsDisplayAffinityApplied()` 与 `DisplayAffinityChanged` 查询实际状态。
- 全屏是当前显示器上的无边框覆盖，不修改显示分辨率、不独占显示设备。进入时保存窗口样式、位置和标题栏状态，退出时恢复；DPI/显示器变化时自动重新贴合。
- 全屏默认隐藏自定义标题栏，不隐藏菜单栏、状态栏或页面内容；这些仍由应用自行控制。

###block_red_start
**易错**

- 截屏保护是 Win32 `SetWindowDisplayAffinity`，不是 DWM 圆角/材质属性；不同 Windows 版本与图形捕获后端支持程度不同，必须检查返回值。
- 全屏 API 需要已创建的 HWND。不要在 `FullscreenChanged` 回调里重复调用同一个方向并假设不会重入；先查询 `IsFullscreen()`。
###block_red_end