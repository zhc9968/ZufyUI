###block_green_start
**Recommended**

- Drive business state through `SetChecked/IsChecked` and signals, not by guessing from colours.
###block_green_end

###block_orange_start
**Warning**

- Signals are synchronous; after a slot destroys the control, caller-owned raw pointers are invalid.
###block_orange_end

```cpp
enum class State { Unchecked, PartiallyChecked, Checked };
ZSignal<bool> Toggled;   ZSignal<State> StateChanged;
void SetChecked(bool);  void SetState(State);  void Toggle();  void SetTriState(bool);
static void DrawBox(...);
```