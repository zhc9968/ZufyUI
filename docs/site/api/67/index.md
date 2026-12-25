###block_green_start
**推荐**

- 用 `SetOn/IsOn` 与 Toggled 信号表达二元状态；拖动手势由控件自己处理。
###block_green_end

###block_red_start
**错误**

- 开关轨道和圆形滑块有自己的几何，不应被通用圆角设置改成矩形。
###block_red_end

```cpp
ZSignal<bool> Toggled;   void SetOn(bool);  bool IsOn() const;
void SetIndeterminate(bool);   // 半选外观
void SetSize(float w, float h);  void SetTrackSize(float w, float h);  Rect GetTrackRect() const;
inline static float DefaultAnimationDuration;   // 一次完整动画时长(秒)，默认 0.18
```
- 默认 50×24。
- `SetSize / SetWidth / SetHeight` 定义整个控件外框；轨道默认保持 50×24，需要单独改轨道时用 `SetTrackSize()`。带标签时标签占用轨道右侧剩余宽度。
- 点击在**松开时**切换；按住左右拖动时 knob 跟随鼠标，松开按拖动进度 >= 0.5 决定开/关。拖动期间轨道颜色同步变化。
- **`版本`**：`v1.21.0` 起滑块/底色/悬停改为**时长驱动 ease-in-out**；`v1.26.0` 支持 WinUI3 风格按住拖动，默认时长调为 0.18s。`SetAnimationSpeed` 仍保留"越大越快"（换算成时长倍率）。