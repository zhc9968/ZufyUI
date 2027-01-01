ListView supports fixed row height, per-source-row manual overrides and content-based auto measurement at the current width. Auto mode honors manual overrides; newly entering rows are measured lazily and compensated against the first visible row as a scroll anchor. Auto column/row caches never change their sample set because scrolling changed.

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
**Recommended**

- Enable `SetAutoItemHeight(true)` for rich-content rows or wrapping labels, then use `SetAutoItemHeightLimits` and `SetAutoItemHeightPadding` to bound height and vertical inset.
- When an async provider throws, supply explicit loading/failed text with `SetAsyncPlaceholder`, subscribe to `AsyncLoadFailed` or read `GetAsyncLoadError()`, and call `RetryAsyncLoad()` only from an explicit user action/backoff.
###block_green_end

###block_orange_start
**Warning**

- Previously loaded rows remain displayable after a failure; failure never enters an unbounded automatic retry loop. `RetryAsyncLoad()` returns `true` only in the failed state and schedules missing ranges again.
- Manual `SetItemHeightAt` / `SetAutoItemHeight(false)` changes the row-height policy. After content size changes call `NotifyChanged` or `RecalculateItemHeights`; do not rely on scrolling to trigger a hidden full re-measure.
- Async label/row batches must return exactly the requested `first` index and row count; a contract mismatch enters the failed state, emits `AsyncLoadFailed`, never writes bad rows into cache and never retries automatically.
###block_orange_end

- **`Version`**: `v2.3.7` adds per-source-row height overrides, auto item height and limits, async placeholders/failure state and retry queries.