###block_green_start
**Recommended**

- Populate series/data first, then configure value axis, grid, legend and labels; animation only affects visual progress.
###block_green_end

###block_orange_start
**Warning**

- Live value updates should not replay entry animation; set explicit min/max to prevent axis jumping.
###block_orange_end

```cpp
enum class Orientation { Vertical, Horizontal };   // Horizontal implemented v1.18.0
enum class StackMode { Grouped, Stacked, PercentStacked, Overlapped };
void SetOrientation(Orientation);  void SetStackMode(StackMode);
void SetBarGap(float);  void SetStackBarRatio(float);  void SetGroupGap(float);
void SetCornerRadius(float);  void SetBarOutline(float w, Color=...);
void SetBarColor(int s, int c, Color);  void SetSelectedCategory(int c);
```