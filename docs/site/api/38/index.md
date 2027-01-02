###block_green_start
**推荐**

- 子类只实现 `MeasureOverride` / `ArrangeOverride`；尺寸和位置都用 DIP，并尊重父容器给的尺寸契约。
###block_green_end

###block_orange_start
**警告**

- 不要在 `ArrangeOverride` 里再次 `Measure` 子元素；需要压缩重测时交给基类 `Arrange` 包装器。
###block_orange_end

```cpp
class Layout : public UIElement { bool UseCache() const override { return false; } };
```
- 布局容器**一律不缓存**。