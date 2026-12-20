###block_green_start
**推荐**

- 通过系列/数据 API 填值，再设值轴、网格、图例与标签；动画只作用于视觉进度。
###block_green_end

###block_orange_start
**警告**

- 实时更新值不应重播整段进场动画；固定范围时明确设置 min/max 防止坐标跳动。
###block_orange_end

```cpp
enum class Orientation { Vertical, Horizontal };   // v1.18.0补全 Horizontal 实现
enum class StackMode { Grouped, Stacked, PercentStacked, Overlapped };
void SetOrientation(Orientation);  void SetStackMode(StackMode);
void SetBarGap(float 0..0.9);  void SetStackBarRatio(float 0.1..1);  void SetGroupGap(float 0..0.9);
void SetCornerRadius(float);  void SetBarOutline(float w, Color c=...);
void SetBarColor(int s, int c, Color);  void SetSelectedCategory(int c);
```