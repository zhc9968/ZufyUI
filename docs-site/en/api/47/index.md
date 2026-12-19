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
- `ExcludeFromCapture` maps to `WDA_EXCLUDEFROMCAPTURE` and requires Windows 10 2004+; `MonitorOnly` maps to the compatible `WDA_MONITOR` protected-content behaviour. `Allow` restores capture.
- A per-window setting applies immediately to an existing HWND; if set before creation it is cached and applied during `Create` / first show. `SetApplicationDisplayAffinity` updates every current window and becomes the default for future windows.
- The setter return value reports whether the system accepted the policy; failure does not close the window. Inspect `IsDisplayAffinityApplied()` and `DisplayAffinityChanged` for the actual state.
- Fullscreen is a borderless cover of the current monitor; it does not change display resolution or take exclusive display ownership. Entering saves window style, placement and title-bar state; exiting restores them, and DPI/display changes refit the monitor.
- Fullscreen hides the custom title bar by default. Menu bars, status bars and page content remain application-controlled.

###block_red_start
**Pitfall**

- Capture protection is Win32 `SetWindowDisplayAffinity`, not a DWM corner/material attribute; support varies by Windows version and graphics capture backend, so always check the result.
- Fullscreen requires a created HWND. Do not call the same direction repeatedly from `FullscreenChanged`; query `IsFullscreen()` first.
###block_red_end