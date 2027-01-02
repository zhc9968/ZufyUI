###block_green_start
**推荐**

- 列、行、单元格数据由 source 或 provider 提供；列宽和可见性变化显式失效缓存。
###block_green_end

###block_orange_start
**警告**

- 富单元格与纯文本单元格是两条路径；排序/删列后必须重映射按行列的元数据。
###block_orange_end

```cpp
enum class SelectionMode { Cell, Row, Column, None };
static long long CellKey(int r,int c); static int CellKeyRow(long long); static int CellKeyCol(long long);
ZSignal<int,int> CellClicked, CellDoubleClicked, CurrentCellChanged, CellRightClicked;
ZSignal<int> HeaderClicked;  ZSignal<std::vector<std::pair<int,int>>> SelectionChangedCells;
void SetRowCount(int);  void SetColumnCount(int);  void BeginUpdate();  void EndUpdate();  void AppendRow/Column(); InsertRow/Column(int); RemoveRow/Column(int);
void SetItem(int row,int col,const std::wstring&);  std::wstring GetItemText(int r,int c) const;
using CellLabelProvider = std::function<void(int,int, Label&)>;   void SetCellLabelProvider(int rows,int cols,CellLabelProvider);
void SetAsyncCellLabelProvider(int rows, int cols, AsyncCellFetcher);
void SetRichTextClip(Label::RichTextClip);
void SetHeaderLabel(int,const std::wstring&);  void SetColumnWidth(int,float);   // 最小 40
void SetColumnAlignment(int, TextHAlign);   void SetRowHeight(float);  void SetRowHeightAt(int,float);
void SetColumnVisible(int,bool);
void SetStretchLastColumn(bool);  bool GetStretchLastColumn() const;   // 默认 true
// 虚拟化（v1.15.0，全部按“源行”）：SetItemHidden/SetFilter/SetViewComparator/SortView/VisibleCount/SourceOfVisible/VisibleOfSource
// 选中 / 勾选 / 元数据
void SetSelectionMode(SelectionMode);  void SetCurrentCell(int,int);  void SelectRow/Column(int);
void SelectRowNoScroll(int);  void SetCurrentCellNoScroll(int,int);
struct CellHit { int row = -1, col = -1; explicit operator bool() const; };
CellHit HitTestCellAt(float x,float y);  float GetScrollOffsetY() const; void SetScrollOffsetY(float);
void SelectAll();  void ClearSelection();  std::vector<std::pair<int,int>> GetSelectedCells() const;  std::vector<int> GetSelectedRows() const;
void SetCheckable(bool);  void SetRowChecked(int,bool);  void SetRowDisabled(int,bool);
void SetCellTextColor(int,int,Color);   void SetCellToolTip(int,int,const std::wstring&);
void SetColumnComparator(int, std::function<bool(const std::wstring&,const std::wstring&)>);  void SortByColumn(int,bool=true);
```

`HitTestCellAt` 与鼠标路由使用同一套表头、滚动条和行高几何。`SelectRowNoScroll` / `SetCurrentCellNoScroll` 用于程序化恢复选择但不移动视口；`GetScrollOffsetY` / `SetScrollOffsetY` 读写当前滚动位置。

`SetStretchLastColumn(true)`（默认）在可见列总宽小于视口时把剩余宽度补给最后一个可见列；`SetStretchLastColumn(false)` 恢复固定列宽。补宽只影响显示宽度与命中几何：`GetColumnWidth` 仍返回配置/自动测量宽度，滚动范围按未拉伸总宽计算，隐藏最后一列时自动改由前一个可见列补宽。`DataGrid` 继承同一策略。

###block_red_start
**易错**

- 默认 `Cell` 选择；行/单元格元数据随插入/删除/排序**重映射**；隐藏列不参与命中。
- `SetRowHeight` 与 `SetRowHeightAt` 都夹到 ≥1；自动行高需显式 `SetAutoRowHeight(true)`，不要靠传 0。
- 自动列宽默认只采样当前视图顺序的前 128 行；滚动不会改变采样集合。需要完整扫描时设 `SetAutoColumnWidthSampleRows(0)`。
###block_red_end