###block_green_start
**推荐**

- 内容交给 `SetScrollableContent`；优先让 ScrollViewer 管理视口、滚动条、裁剪和滚轮冒泡。
###block_green_end

###block_orange_start
**警告**

- 布局会按视口宽测内容，并在竖向滚动条出现后处理变窄宽度；子项不要用无限宽自然尺寸撑破它。
###block_orange_end

```cpp
enum class ScrollBarVisibility { Auto, Always, Hidden };
ZSignal<float,float> ScrollChanged;   // (offsetX, offsetY)，动画中也发
void SetContent(std::shared_ptr<UIElement>);
void SetVertical/HorizontalScrollEnabled(bool);
void SetVertical/HorizontalScrollBarVisibility(ScrollBarVisibility);
void SetScrollBarWidth(float);  void SetScrollWheelStep(float);  void SetAnimationSpeed(float);
void ScrollTo(float x,float y,bool animated=true);  void ScrollBy(...);
float GetScrollOffsetX/Y() const;
```

###block_red_start
**易错**

- `Hidden` 仍允许程序化/滚轮滚动（只是不显示条）。
- 默认滚轮步长 42 DIP、`animationSpeed = 14`，使用逐帧指数平滑；`SetScrollWheelStep` 调步长，`SetAnimationSpeed` 调逼近速度。高频滚轮/触控板不会反复重置动画起点。
###block_red_end

- **`版本`**：`v1.18.0` 起 `ScrollViewer::UseCache()==false`（内容常变/可滚动，缓存无益且占大位图）。