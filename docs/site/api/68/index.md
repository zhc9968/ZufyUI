###block_green_start
**推荐**

- 先设 min/max/value，再按需要设置步长；宽度交给父布局或用 FillWidth，不要写死小宽度。
###block_green_end

###block_orange_start
**警告**

- 拖动期间的数值信号会连续派发；重计算放到松手回调或自己做节流。
###block_orange_end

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