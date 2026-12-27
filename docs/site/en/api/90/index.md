TreeView can host any `UIElement` in a node column, measure column width and node row height automatically, and expose separate failure text/state/retry paths for async node labels and on-demand child loading.

```cpp
using NodeContentProvider = std::function<std::shared_ptr<UIElement>(const std::shared_ptr<TreeNode>& node, int column)>;
bool SetNodeContent(const std::shared_ptr<TreeNode>& node, int column, std::shared_ptr<UIElement> content);
bool ClearNodeContent(const std::shared_ptr<TreeNode>& node, int column);
std::shared_ptr<UIElement> GetNodeContent(const std::shared_ptr<TreeNode>& node, int column) const;
void SetNodeContentProvider(NodeContentProvider provider);
void SetNodeContentPadding(const Thickness& padding);
const Thickness& GetNodeContentPadding() const;
size_t GetCachedNodeContentCount() const;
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
void SetAsyncLazyLoader(AsyncTreeChildrenFetcher fetcher);
bool IsNodeLoading(const std::shared_ptr<TreeNode>& node) const;
bool IsNodeLoadFailed(const std::shared_ptr<TreeNode>& node) const;
bool RetryAsyncNodeLoad(const std::shared_ptr<TreeNode>& node);
ZSignal<std::exception_ptr> AsyncLoadFailed;
void SetAsyncPlaceholder(std::wstring loading, std::wstring failed);
bool IsAsyncLoading() const;
bool HasAsyncLoadFailed() const;
const std::wstring& GetAsyncLoadError() const;
bool RetryAsyncLoad();
```

###block_green_start
**Recommended**

- For switches, buttons or composite layouts hosted in tree cells, keep a stable node identity for provider content; provider cache entries outside the virtual viewport are pruned and recreated on demand when scrolled back.
- Auto row height handles wrapped multilingual labels and custom content. Auto column width samples only the first 128 rows in current view order by default; `SetAutoColumnWidthSampleRows(0)` scans all rows, and scrolling never triggers hidden resampling.
- For on-demand child loading, use `IsNodeLoading` / `IsNodeLoadFailed` and call `RetryAsyncNodeLoad(node)` for that node. For async node labels use `AsyncLoadFailed` / `HasAsyncLoadFailed` / `RetryAsyncLoad`.
###block_green_end

###block_orange_start
**Warning**

- One element passed to `SetNodeContent` can belong to only one node column; replacement, clearing, virtual-cache collapse and reset detach the old parent without destroying the caller's `shared_ptr`.
- Manual `SetColumnWidth` / `SetNodeRowHeight` overrides automatic measurement for that column or node; `ClearColumnWidth` / `ClearNodeRowHeight` restore auto policy. Resizes of already-bound visible content are re-measured from cached controls on the next layout pass; other data/content changes still require explicit recalculation instead of relying on scrolling.
- `RetryAsyncLoad()` retries only batched node labels; retry a failed individual child load with `RetryAsyncNodeLoad(node)`. Failures never retry forever automatically.
- Node-label batches must match the requested `first`, `cols`, row count and per-row width exactly; otherwise they enter the failed state and emit `AsyncLoadFailed` instead of binding wrong data to other nodes.
###block_orange_end

- **`Version`**: `v2.3.7` adds arbitrary TreeView node content, auto column/row sizing, stable sampling, per-node async loading failure state and retry.