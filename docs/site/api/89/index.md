任意 `UIElement` 可作为单元格内容；自动列宽、自动行高、异步加载失败状态与重试均提供显式 API，provider 内容按需绑定到可见区域并在失效时释放父级。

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
**推荐**

- 单元格里放按钮、开关、输入框等交互控件时，控件的点击由自身消费；空白区域仍按表格行/单元格规则命中。大表优先 `SetCellContentProvider`，不要一次性创建所有单元格。
- 自动列宽使用固定采样集合，默认 128 行；如果数据列可能超过采样范围，启动时调用 `SetAutoColumnWidthSampleRows(n)` 或设 `0` 全量扫描，之后滚动不会改变列宽。
- 异步单元格加载失败后显示失败占位并保持最后一次成功缓存，调用者订阅 `AsyncLoadFailed`，读取 `GetAsyncLoadError()`，再显式 `RetryAsyncLoad()` / `RetryCells()`。
###block_green_end

###block_orange_start
**警告**

- 同一个 `UIElement` 不能绑定多个单元格；替换内容会解除旧内容父级但不会销毁调用方仍持有的 `shared_ptr`。
- `SetColumnWidth` 为单列设置手动覆盖；`ClearColumnWidth` 才把该列交还给自动列宽。手动行高覆盖优先于自动行高。
- TableView 没有 `NotifyChanged` / `NotifyReset`；provider 数据变化后调用 `RefreshCells()`，需要刷新自动尺寸时显式 `RecalculateColumnWidths()` / `RecalculateRowHeights()`。View 内滚动或重复选中不会重新调用 provider。
- 异步单元格 batch 的 `first`、总列数 `cols`、行数与每行宽度必须严格匹配请求；不匹配会进入失败态并发出 `AsyncLoadFailed`，不会写到别的行/列，也不会自动无限重试。
###block_orange_end

- **`版本`**：`v2.3.7` 新增任意单元格内容、自动列宽/行高、固定采样集合、异步失败状态与重试。