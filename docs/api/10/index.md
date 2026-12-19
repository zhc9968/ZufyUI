> 本类共性：多个控件会**同时**发“过程信号”和“提交信号”；静态 `DrawBox` 与数据视图共用，改外观会同时影响列表/表格/树的勾选行。

- `CheckBox`、`RadioButton`、`ToggleSwitch`、`Slider`、`ProgressBar` 的状态/数值信号都是同步派发的。对应的状态设置函数与鼠标按下、拖动、抬起路径在回调返回后会检查控件是否已被销毁，若是则停止后续访问；调用方不应假设同步回调之后控件仍然存在。

## CheckBox

```cpp
enum class State { Unchecked, PartiallyChecked, Checked };
ZSignal<bool> Toggled;   ZSignal<State> StateChanged;
void SetChecked(bool);  void SetState(State);  void Toggle();  void SetTriState(bool);
static void DrawBox(...);   // 可复用的勾选框绘制（数据视图也用）
```
- **`版本`**：早期加入（`1d886f5`，v1.6.0 之前）。

## RadioButton / RadioGroup

```cpp
class RadioButton { ZSignal<bool> CheckedChanged; ZSignal<> Clicked; void SetChecked(bool); ... };
class RadioGroup  { enum class Orientation { Vertical, Horizontal };
                    ZSignal<int> SelectionChanged;
                    std::function<bool(int newIdx, int oldIdx)> SelectionChanging;   // 返回 false 可否决
                    int AddItem(const std::wstring&);   int AddItemSelected(const std::wstring&, bool selected);
                    int AddButton(std::shared_ptr<RadioButton>);   int AddButtonSelected(std::shared_ptr<RadioButton>, bool selected);
                    std::shared_ptr<RadioButton> GetButton(int index) const; int GetItemCount() const; void SetSelectedIndex(int); ... };
```

###block_red_start
**易错**

- 单独一个 `RadioButton` 不做互斥；互斥由 `RadioGroup` 保证。
###block_red_end

- **`版本`**：`v1.11.0`。

## ToggleSwitch

```cpp
ZSignal<bool> Toggled;   void SetOn(bool);  bool IsOn() const;
void SetIndeterminate(bool);   // 半选外观
inline static float DefaultAnimationDuration;   // 一次完整动画时长(秒)，默认 0.18
```
- 默认 50×24。
- 点击在**松开时**切换；按住左右拖动时 knob 跟随鼠标，松开按拖动进度 >= 0.5 决定开/关。拖动期间轨道颜色同步变化。
- **`版本`**：`v1.21.0` 起滑块/底色/悬停改为**时长驱动 ease-in-out**；`v1.26.0` 支持 WinUI3 风格按住拖动，默认时长调为 0.18s。`SetAnimationSpeed` 仍保留"越大越快"（换算成时长倍率）。

## Slider

```cpp
ZSignal<float> ValueChanged;   ZSignal<> SliderReleased;
void SetRange(float min,float max);  void SetValue(float);  void SetStep(float);  void SetSnapToStep(bool);
float GetDisplayValue() const;   // 动画中的显示值（刻度位置），用于调试/测试
```

###block_red_start
**易错**

- `ValueChanged` 在拖动中**连续**触发；提交用 `SliderReleased`。
- 普通拖动**不做显示缓动**（跟手）；点击轨道和开启 `SetSnapToStep` 时才缓动到目标/吸附点。
###block_red_end

- **`版本`**：`v1.18.0` 修 0 宽时 0/0→NaN 静默把值设成 min/max；`v1.26.0` 区分拖动/点击/吸附缓动并新增 `GetDisplayValue()`。

## NumberBox（+ 内部 SpinButton）

```cpp
ZSignal<double> ValueChanged;   ZSignal<const std::wstring&> TextChanged;
void SetValue(double, bool fire=true);  void SetRange(double lo,double hi);
void SetStep(double);  void SetDecimals(int);  void SetWrap(bool);
void SetDefaultValue(double);  void ResetToDefault();
void SetReadOnly(bool);  bool IsReadOnly() const;
```

###block_red_start
**易错**

- 数字文本只接受可选正负号、十进制数字和至多一个小数点；空串、纯符号、多余小数点、空白、指数写法及 `NaN`/`Inf` 都视为非法。输入超过 `[min,max]` 也立即显示错误态；非法或越界文本保持上一次有效值，失焦或回车不会把它静默钳制后提交；`Esc` 恢复当前有效值。
- `SetValue` 只接受有限值并按 `[min,max]` 钳制；`SetRange` 拒绝非有限值或 `lo > hi`，`SetStep` 对非有限/非正值回退为 1，`SetDecimals` 限制到 `0..12`。`SetDefaultValue` 只接受有限值。
- 可编辑时 `Up`/`Down` 步进、`Esc` 撤销未提交文本；只读状态禁止键入、步进、清除键、滚轮和方向键改值，`SetEnabled` 会同步到内部输入框。步进按钮先提交当前合法编辑值；若 `ValueChanged` 回调重入修改值或销毁控件，外层更新会立即停止。
###block_red_end

- **`版本`**：`v1.12.0`；`ResetToDefault` 清错误 `v1.12.2`。