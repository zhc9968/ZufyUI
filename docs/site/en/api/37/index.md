###block_green_start
**Recommended**

- Subclasses implement only `MeasureOverride` / `ArrangeOverride`; use DIP sizes and honour the parent's measure contract.
###block_green_end

###block_orange_start
**Warning**

- Never measure children again from `ArrangeOverride`; leave compressed remeasure to the base `Arrange` wrapper.
###block_orange_end

```cpp
class Layout : public UIElement { bool UseCache() const override { return false; } };
```
- Layout containers **never cache**.