###block_green_start
**推荐**

- 用 `SetChecked/IsChecked` 与状态信号同步业务，不要通过绘制颜色猜状态。
###block_green_end

###block_orange_start
**警告**

- 状态信号同步派发；槽里销毁控件后，控件会停止后续访问，但调用方不应再保存裸指针。
###block_orange_end

```cpp
enum class State { Unchecked, PartiallyChecked, Checked };
ZSignal<bool> Toggled;   ZSignal<State> StateChanged;
void SetChecked(bool);  void SetState(State);  void Toggle();  void SetTriState(bool);
void SetSize(float);  float GetBoxSize() const;  Rect GetBoxRect() const;
static void DrawBox(...);   // 可复用的勾选框绘制（数据视图也用）
```
- `SetSize()` 只设置勾选框本体；带标签时整控件自然宽度为“本体 + 6px + 文本”，需要限制整块外框时使用 `SetWidth / SetHeight`。
- **`版本`**：早期加入（`1d886f5`，v1.6.0 之前）。