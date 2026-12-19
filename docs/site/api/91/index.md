###block_green_start
**推荐**

- PieChart 默认拉伸权为 0，给它显式尺寸或布局权值，再由 `AddSlice` 加数据。
###block_green_end

###block_orange_start
**警告**

- 绘制半径、命中半径与滚轮缩放共用同一 zoom；改缩放不要只改绘制。
###block_orange_end

```cpp
enum class LabelMode { None, Percent, Value, LabelAndPercent };
ZSignal<int> SliceClicked;
void AddSlice(const std::wstring& label, double value, Color = auto);
void Clear();   int SliceCount() const;
void SetDonut(float ratio);   // 0=饼图，0.5=环形
void SetStartAngle(float deg);   void SetClockwise(bool);   void SetSliceGap(float deg);
void SetLabelMode(LabelMode);   void SetShowLegend(bool);   void SetPalette(...);
void SetZoom(float);   float GetZoom() const;   // v1.18.0：滚轮缩放 0.4..4
bool OnMouseWheel(float,float) override;   // 滚轮缩放；绘制半径与命中检测同用 zoom_
void SetAnimationEnabled(bool);
```

###block_red_start
**易错**

- `PieChart` 默认拉伸权值为 0，需要显式尺寸或布局权值。
- 标签带引导线，**右半边文字左对齐接在引线末端右边、左半边右对齐贴在末端左边**。
###block_red_end