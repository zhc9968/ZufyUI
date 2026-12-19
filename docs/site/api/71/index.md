###block_green_start
**推荐**

- 用 Value/范围 API 驱动进度环，尺寸由父布局或显式宽高决定。
###block_green_end

###block_red_start
**错误**

- 圆环和胶囊有自己的几何，不能被通用圆角 token 改成圆角矩形。
###block_red_end

```cpp
void SetValue(float);  void SetIndeterminate(bool);  void SetThickness(float);
bool UseCache() const override { return false; }   // 每帧重绘
```
- **`版本`**：`v1.12.0`；`UseCache=false` `v1.12.2`；NaN/Inf 守卫 `v1.14.0`。