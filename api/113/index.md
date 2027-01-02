###block_green_start
**推荐**

- 同步/异步行都通过 ViewDataSource 或显式 provider 注入；列顺序、筛选、编辑历史由数据层组合。
###block_green_end

###block_orange_start
**警告**

- 异步页返回前检查请求 revision/对象生命周期；过期批次不能覆盖新数据。
###block_orange_end

###block_red_start
**错误**

- 这是纯指令式数据源，不绑定 ViewModel，也不解析声明式列定义。
###block_red_end

- 数据层以 `ViewDataSource` 或显式 provider 提供行；DataGrid 提供列顺序、排序筛选、编辑历史、CSV 导入导出与 Flyout 单元格编辑。
- `DataGrid` 继承 `TableView` 的 `SetStretchLastColumn(bool)` / `GetStretchLastColumn()`：默认由最后一个可见显示列吸收剩余视口宽度，固定列宽演示可显式关闭。

```cpp
struct ViewDataSource {
    int rows = 0, columns = 1;
    std::function<std::wstring(int,int)> read;
    std::function<void(int,int,const std::wstring&)> write;
    std::function<int(int)> parent;
    std::function<std::wstring(int)> header;
};
class DataGrid : public TableView {
public:
    void SetSource(std::shared_ptr<ViewDataSource>);
    bool SetServerSource(GridFetcher, GridQuery = {});
    bool LoadPage(GridQuery); void CancelPage(); bool Loading() const;
    int TotalRows() const; int GetCellText(int row, int displayColumn) const;
    bool SetColumnFilter(int, std::function<bool(const std::wstring&)>);
    void SortColumn(int, bool ascending = true); void MoveColumn(int from, int to);
    void SetEditor(int sourceColumn, GridEditor, std::vector<std::wstring> choices = {});
    bool EditCell(int row, int column, const std::wstring&);
    bool BeginEdit(int row, int column); bool Undo(); bool Redo();
    std::wstring Export(wchar_t separator = L',', bool selectedOnly = false) const;
    bool Import(const std::wstring&, int row = 0, int col = 0, wchar_t separator = L',');
};
```