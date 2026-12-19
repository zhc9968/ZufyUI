###block_green_start
**Recommended**

- Drive the ring through Value/range APIs and size it from parent layout or explicit dimensions.
###block_green_end

###block_red_start
**Error**

- The ring and pill have dedicated geometry and must not be squared off by the generic corner token.
###block_red_end

```cpp
void SetValue(float);  void SetIndeterminate(bool);  void SetThickness(float);
bool UseCache() const override { return false; }
```
- **`Version`**: `v1.12.0`; `UseCache=false` `v1.12.2`; NaN/Inf guard `v1.14.0`.