###block_green_start
**推荐**

- 默认只画向外阴影；需要内部层次时显式选择外阴影+内阴影，真实填充模式按 API 开启。
###block_green_end

###block_orange_start
**警告**

- 阴影必须按元素真实 arranged bounds 对齐；不要给未缓存 Card 偷偷降低阴影层级或质量。
###block_orange_end

```cpp
void SetShadow(bool);  bool HasShadow() const;
enum class ShadowMode { Filled, Outer, OuterInner };
void SetShadowMode(ShadowMode);   ShadowMode GetShadowMode() const;
void SetShadowColor(Color); SetShadowBlur(float); SetShadowOffset(float,float); SetShadowCornerRadius(float);
float GetShadowExtent() const;
```
- 未缓存元素在正常合成阶段直接绘制阴影；显式开启缓存的元素会把阴影烘进位图。`Card` 默认不缓存。
- `Filled` 保留旧重填充；`Outer` 挖空对象内部，只保留外阴影；`OuterInner` 再叠加向内渐隐的边缘阴影。所有元素默认 `Outer`，其余模式显式选择。
- `Card` 自己按最终 Provider 圆角和内收后的可见背景边界绘制阴影，Window 不再代画，避免阴影与卡片错位。