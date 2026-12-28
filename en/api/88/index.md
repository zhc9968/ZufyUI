Any `UIElement` can be hosted in a cell. Auto column width, auto row height, async failure state and retry are explicit APIs; provider content is bound on demand inside the visible area and detached from its parent when invalidated.

```cpp
using CellContentProvider = std::function<std::shared_ptr<UIElement>(int row, int col)>;
bool SetCellContent(int row, int col, std::shared_ptr<UIElement> content);
bool ClearCellContent(int row, int col);
std::shared_ptr<UIElement> GetCellContent(int row, int col) const;
bool SetCellContentProvider(int rows, int cols, CellContentProvider provider);
void SetCellContentPadding(const Thickness& padding);
const Thickness& GetCellContentPadding() const;
size_t GetCachedCellContentCount() const;
void SetAutoColumnWidth(bool enable);
bool IsAutoColumnWidth() const;
void SetAutoColumnWidthLimits(float minimum, float maximum);
float GetAutoColumnWidthMin() const;
float GetAutoColumnWidthMax() const;
void SetAutoColumnWidthPadding(const Thickness& padding);
Thickness GetAutoColumnWidthPadding() const;
void SetAutoColumnWidthSampleRows(int maximumRows);
int GetAutoColumnWidthSampleRows() const;
void RecalculateColumnWidths();
void SetAutoRowHeight(bool enable);
bool IsAutoRowHeight() const;
void SetAutoRowHeightLimits(float minimum, float maximum);
float GetAutoRowHeightMin() const;
float GetAutoRowHeightMax() const;
void SetAutoRowHeightPadding(float verticalPadding);
float GetAutoRowHeightPadding() const;
void RecalculateRowHeights();
ZSignal<std::exception_ptr> AsyncLoadFailed;
void SetAsyncPlaceholder(std::wstring loading, std::wstring failed);
bool IsAsyncLoading() const;
bool HasAsyncLoadFailed() const;
bool AsyncCellsFailed() const;
const std::wstring& GetAsyncLoadError() const;
bool RetryAsyncLoad();
bool RetryCells();
```

###block_green_start
**Recommended**

- Interactive controls inside cells consume their own clicks; empty cell space still follows table row/cell hit rules. Use `SetCellContentProvider` for large tables instead of creating every cell up front.
- Auto column width uses a stable sample set (first 128 rows by default). If a column can exceed that window, configure `SetAutoColumnWidthSampleRows(n)` at startup or pass `0` to scan all rows; scrolling never changes the measured width.
- On async cell failure show the failed placeholder while retaining the last successful cache, subscribe to `AsyncLoadFailed`, read `GetAsyncLoadError()`, then explicitly call `RetryAsyncLoad()` / `RetryCells()`.
###block_green_end

###block_orange_start
**Warning**

- One `UIElement` cannot be bound to multiple cells; replacing content detaches the old parent but never destroys a `shared_ptr` still held by the caller.
- `SetColumnWidth` is a per-column manual override; only `ClearColumnWidth` returns that column to auto width. Manual row-height overrides take precedence over auto row height.
- TableView has no `NotifyChanged` / `NotifyReset`; after provider data changes call `RefreshCells()`, and refresh auto metrics explicitly with `RecalculateColumnWidths()` / `RecalculateRowHeights()`. Scrolling or repeated selection inside the view never invokes the provider again.
- Async cell batches must match the requested `first`, total `cols`, row count and per-row width exactly; a mismatch enters the failed state and emits `AsyncLoadFailed`, never writes into another row/column and never retries forever automatically.
###block_orange_end

- **`Version`**: `v2.3.7` adds arbitrary cell content, auto column/row sizing, stable sampling, async failure state and retry.