ListView 支持固定行高、按源行手动覆盖、按当前宽度自动测量三种模式。自动模式优先服从手动行高覆盖；新行滚入视口时补测，并用首个可见行做滚动锚点补偿。自动列宽与行高缓存不会因滚动位置改变采样集合。

```cpp
inline static float DefaultAutoItemHeightMin = 8.0f;
inline static float DefaultAutoItemHeightMax = 4096.0f;
void SetItemHeightAt(int sourceRow, float height);
bool ClearItemHeightAt(int sourceRow);
float GetItemHeightAt(int sourceRow) const;
void SetAutoItemHeight(bool enable);
bool IsAutoItemHeight() const;
void SetAutoItemHeightLimits(float minimum, float maximum);
float GetAutoItemHeightMin() const;
float GetAutoItemHeightMax() const;
void SetAutoItemHeightPadding(float verticalPadding);
float GetAutoItemHeightPadding() const;
void RecalculateItemHeights();
ZSignal<std::exception_ptr> AsyncLoadFailed;
void SetAsyncPlaceholder(std::wstring loading, std::wstring failed);
bool IsAsyncLoading() const;
bool HasAsyncLoadFailed() const;
const std::wstring& GetAsyncLoadError() const;
bool RetryAsyncLoad();
```

###block_green_start
**推荐**

- 富内容行或需要随可用宽度换行的行启用 `SetAutoItemHeight(true)`，再用 `SetAutoItemHeightLimits` 和 `SetAutoItemHeightPadding` 限定上下界与上下留白。
- 异步 provider 抛异常时，用 `SetAsyncPlaceholder` 给出明确的加载/失败文案，并订阅 `AsyncLoadFailed` 或读取 `GetAsyncLoadError()`；由用户点击后退避调用 `RetryAsyncLoad()`。
###block_green_end

###block_orange_start
**警告**

- 旧的成功缓存行在失败后仍可继续显示；失败状态不会自动无限重试，`RetryAsyncLoad()` 只在失败态返回 `true` 并重新调度缺失范围。
- 手动 `SetItemHeightAt` / `SetAutoItemHeight(false)` 会改变后续行高策略；富内容内容尺寸变化后应调用 `NotifyChanged` 或 `RecalculateItemHeights`，不要依赖滚动触发隐式全量重测。
- 异步 label/row batch 的 `first` 与行数必须严格等于请求范围；响应契约不匹配会进入失败态并发出 `AsyncLoadFailed`，错误响应不会写入缓存，也不会自动重试。
###block_orange_end

- **`版本`**：`v2.3.7` 新增按源行高度覆盖、自动行高与限制、异步加载/失败占位和重试查询。