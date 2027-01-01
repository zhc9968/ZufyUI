###block_green_start
**推荐**

- 用 `SetDropItems`/索引 API 填选项；悬停和选中由主题统一成整行内缩圆角项。
###block_green_end

###block_orange_start
**警告**

- 本体宽度、下拉宽度和拉伸由同一几何契约决定；有限父宽下先设 FillWidth/显式宽度，避免下拉与布局脱节。
###block_orange_end

```cpp
ZSignal<int> SelectionChanged;   ZSignal<> DropDownOpened, DropDownClosed;
void AddItem/SetItems/InsertItem/RemoveItemAt/ClearItems(...);
void SetSelectedIndex(int);  int GetSelectedIndex() const;   // 过滤后“可见序”
void SetSelectedSourceIndex(int);  int GetSelectedSourceIndex() const;   // v1.15.0：源序
void SetItemDisabled(int visibleIndex, bool);   // 按源索引持久
void SetEditable(bool);  void SetFilterEnabled(bool);  void ApplyFilter();
void SetMaxPopupWidth(float);   float GetMaxPopupWidth() const;   // 下拉弹层宽度上限
void SetAutoSizeToContent(bool);   bool IsAutoSizeToContent() const;   // 默认 false
```

###block_red_start
**易错**

- 下拉画在全局 `DrawOverlay`，可超出控件边界；内置下拉层通过同一 `OverlayDrawScope` 报告展开面板及阴影范围，不能绕过 DamagePlan。
- 弹层默认最大宽度 360px；超长选项单行省略，不会把整个弹层无限撑宽。
- 收起态默认保持控件设定宽度，不随选项文本改变；需要自适应时显式启用 `SetAutoSizeToContent(true)`。
- `GetSelectedIndex()` 是**过滤后可见序**；`SetItemDisabled` 按**源索引**持久（v1.15.0 修）。
- `SetSelectedIndex` 先提交内部选择、文本与收起状态，再发出 `SelectionChanged`；回调可以替换数据或销毁控件，回调返回后不会再访问旧数据。过滤时优先按源索引保留选择（同名项也稳定），插入/删除会同步修正映射，自动选中会跳过禁用项。
###block_red_end

- **`版本`**：下拉几何/状态 `v1.12.0`；源索引 API `v1.15.0`；下拉箭头随展开进度旋转（smoothstep，`v1.19.0`）。自 `v1.31.0` 起，绘制、悬停、点击与宽度限制共用同一份动画几何矩形。