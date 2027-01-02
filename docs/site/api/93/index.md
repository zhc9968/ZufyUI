TreeView 可以把任意 `UIElement` 放入节点列，自动测量列宽与节点行高，并对节点标签和按需子节点加载分别提供失败状态、错误文本与重试入口。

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
**推荐**

- 树节点承载开关、按钮或复合布局时，为 provider 返回的节点内容保持稳定节点身份；虚拟化区域离开视口后 provider 缓存会被裁剪，滚回时按需重建。
- 自动行高适用于中英文换行和自定义内容；自动列宽默认只采样当前视图顺序前 128 行，设 `SetAutoColumnWidthSampleRows(0)` 可改为全量扫描，滚动不会触发隐式重采样。
- 按需子节点加载用 `IsNodeLoading` / `IsNodeLoadFailed` 显示当前节点状态并调用 `RetryAsyncNodeLoad(node)`；节点标签异步加载则用 `AsyncLoadFailed` / `HasAsyncLoadFailed` / `RetryAsyncLoad`。
###block_green_end

###block_orange_start
**警告**

- `SetNodeContent` 的同一元素只能属于一个节点列；替换、清除、折叠虚拟缓存和重置会解除旧父级，但不会替调用方销毁其仍持有的 `shared_ptr`。
- 手动 `SetColumnWidth` / `SetNodeRowHeight` 会覆盖对应列或节点的自动测量；`ClearColumnWidth` / `ClearNodeRowHeight` 恢复自动策略。已绑定的可见内容尺寸变化会在下一次布局中基于已缓存控件重新测量；其他数据/内容变化后仍需显式重算，不要依赖滚动。
- `RetryAsyncLoad()` 只重试节点标签批量加载；单个子节点失败必须调用 `RetryAsyncNodeLoad(node)`。失败不会自动无限重试。
- 节点标签 batch 的 `first`、`cols`、行数与每行宽度必须严格匹配请求，否则进入失败态并发出 `AsyncLoadFailed`，不会把错误数据绑定到其他节点。
###block_orange_end

- **`版本`**：`v2.3.7` 新增 TreeView 任意节点内容、自动列宽/行高、固定采样集合、节点异步加载失败态与重试。