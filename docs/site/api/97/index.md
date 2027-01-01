###block_green_start
**推荐**

- 用系列数据、标记、面积填充与坐标轴 API 组合折线图；数据更新和样式更新分开。
###block_green_end

###block_orange_start
**警告**

- 颜色/标记/面积 alpha 都是显式状态，主题切换后不要在绘制内部保留旧颜色。
###block_orange_end

```cpp
enum class Marker { None, Circle, Square };
void SetLineWidth(float);  void SetSmooth(bool);  void SetDashed(bool);
void SetShowMarkers(bool);  void SetMarkerSize(float);  void SetMarker(Marker);
void SetAreaFill(bool on, float alpha=0.25f);
```