###block_green_start
**Recommended**

- Hand content to `SetScrollableContent` so the viewer owns viewport, scrollbars, clipping and wheel bubbling.
###block_green_end

###block_orange_start
**Warning**

- Content is measured against viewport width (twice when a vertical bar appears); avoid unbounded natural widths.
###block_orange_end

```cpp
enum class ScrollBarVisibility { Auto, Always, Hidden };
ZSignal<float,float> ScrollChanged;
void SetContent(std::shared_ptr<UIElement>);
void SetVertical/HorizontalScrollEnabled(bool);
void SetVertical/HorizontalScrollBarVisibility(ScrollBarVisibility);
void SetScrollBarWidth(float);  void SetScrollWheelStep(float);  void SetAnimationSpeed(float);
void ScrollTo(float x,float y,bool animated=true);  void ScrollBy(...);
float GetScrollOffsetX/Y() const;
```

###block_red_start
**Pitfall**

- `Hidden` still allows programmatic/wheel scrolling.
- Default wheel step is 42 DIP with `animationSpeed = 14` and frame-wise exponential smoothing; `SetScrollWheelStep` changes distance and `SetAnimationSpeed` changes convergence speed. High-frequency wheel/trackpad events no longer restart the animation origin.
###block_red_end

- **`Version`**: `v1.18.0` — `ScrollViewer::UseCache()==false`.