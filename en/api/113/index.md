###block_green_start
**Recommended**

- Inject synchronous/asynchronous rows through ViewDataSource or an explicit provider; compose ordering, filtering and history at the data layer.
###block_green_end

###block_orange_start
**Warning**

- Check request revision and object lifetime before an async page returns; stale batches must never overwrite newer data.
###block_orange_end

###block_red_start
**Error**

- This is an imperative data source: it binds no ViewModel and parses no declarative column definition.
###block_red_end

- `ViewDataSource` or an explicit provider supplies rows; DataGrid adds column order, sorting/filtering, edit history, CSV import/export and Flyout cell editing.
- `DataGrid` inherits `TableView::SetStretchLastColumn(bool)` / `GetStretchLastColumn()`: by default the last visible display column absorbs spare viewport width; fixed-width demos can disable it explicitly.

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