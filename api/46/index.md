```cpp
bool Create(int w, int h, const std::wstring& title, int x=CW_USEDEFAULT, int y=CW_USEDEFAULT);
bool IsValid() const;   HWND GetHwnd() const;   int GetId() const;
void Show(); void ShowNoActivate(); void Hide(); void Raise(); void Close();
void Run();  int RunModal(Window* owner = nullptr);
void SetInputBlocked(bool);  bool IsInputBlocked() const;
std::unique_lock<std::recursive_mutex> LockRender();  void RenderNowSync();
void SetNonBlockingPresent(bool);   bool GetNonBlockingPresent() const;
void SetDisplayFramePacing(bool);   bool GetDisplayFramePacing() const;
void SetFrameRateLimit(int fps);    int GetFrameRateLimit() const;
void SetAnimationsPaused(bool);     bool AreAnimationsPaused() const;
double GetDisplayRefreshHz() const;
enum class PresentationState { Hidden, Opening, Open, Closing, Closed };
void SetTransitionDurations(int enterMs, int exitMs);
PresentationState GetPresentationState() const;  float GetPresentationProgress() const;  bool IsTransitionActive() const;
inline static std::function<void(Window&)> DefaultWindowSetup;
```
- `SetNonBlockingPresent` / `SetDisplayFramePacing` 默认关，菜单默认开；`SetFrameRateLimit` 独立约束默认阻塞与非阻塞 Present，并支持运行时切回 0 或重新限速。`GetDisplayRefreshHz()` 返回当前显示器刷新率（未知时为 60）。
- `SetAnimationsPaused(true)` 保持所有动画当前相位、停止续帧并清空活跃集合；交互和静态重绘仍可进行。恢复后首帧按正常钳制步长继续，不追赶暂停期间的墙钟。

###block_red_start
**易错**

- `Create` **不自动 `Show`**（v1.8.0 起）。`RunModal` 用 `EnableWindow(FALSE)` 禁用 owner、**不使用** `IsDialogMessage`。
- `Create` 要求当前 UI 线程为 STA；若线程已被初始化为 MTA，会在创建 HWND 前失败并记录错误。布局、绘制、输入、OLE 和 UIA provider 共享这一 STA 契约。
###block_red_end