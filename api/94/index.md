ListView、TableView、DataGrid、TreeView 的用户编辑统一使用 **独立 Flyout**，不在单元格内塞编辑控件。双击、F2 或配置后的 Enter 打开 Flyout；目标行/单元格/节点只作为锚点。库不修改数据模型，提交回调负责写回。

```cpp
enum class DataEditKind { Text, Number, Choice, Boolean, Custom };
enum class DataEditTriggers : unsigned { None, DoubleClick, F2, Enter, Default };
enum class DataEditLanguage { English, Chinese };
class DataEditController {
public:
    using Lang = DataEditLanguage;
    static void SetLanguage(Lang language);  static Lang GetLanguage();
    // editing / commit / cancel API omitted
};
struct DataEditRequest { /* row, column, TreeNode, text, columnTitle, bounds, view */ };
struct DataEditActions { std::function<void()> commit, cancel; std::function<void(const std::wstring&)> setError; };
struct DataEditorSession {
    std::shared_ptr<UIElement> content;
    std::shared_ptr<UIElement> focusTarget;
    std::function<std::wstring()> readValue;
    std::function<void(const std::wstring&)> setError;
    std::function<void()> activate;
    bool allowEmptyRead = false;
};
using DataEditorFactory = std::function<DataEditorSession(const DataEditRequest&, const DataEditActions&)>;
using DataEditValidator = std::function<DataEditResult(const DataEditRequest&, const std::wstring&)>;
using DataEditCommitter = std::function<DataEditResult(const DataEditRequest&, const std::wstring&)>;
using DataEditFlyoutFactory = std::function<void(Flyout&)>;
// Shared by ListView / TableView / DataGrid / TreeView:
void SetEditor(DataEditKind kind, std::vector<std::wstring> choices = {});
void SetEditorFactory(DataEditorFactory factory);
void SetEditValidator(DataEditValidator validator);
void SetEditCommitter(DataEditCommitter committer);
void SetEditorFlyout(DataEditFlyoutFactory factory);
void SetEditTriggers(DataEditTriggers triggers);
bool BeginEdit(int row, int column = 0);  bool CommitEdit();  void CancelEdit();
bool IsEditing() const;  std::optional<DataEditRequest> CurrentEdit() const;
const std::wstring& GetEditError() const;
```

###block_green_start
**推荐**

- 内置 `Text / Number / Choice / Boolean` 提供统一 Flyout 面板、错误标签、Cancel / Apply 按钮，文案默认英文；应用可调用 `DataEditController::SetLanguage(DataEditController::Lang::Chinese)` 切换为“编辑值 / 编辑条目 / 启用 / 取消 / 应用”等中文文案。同一语言状态也覆盖 TreeView 默认首列、DataGrid 校验/提交错误和异步加载兜底错误。只需要改内容时优先使用 `SetEditorFactory`。
- 工厂返回的 `content` 是完全由用户控制的 `UIElement`（可包含任意按钮、布局、输入控件、预览）。用提供的 `actions.commit()` / `actions.cancel()` / `actions.setError()` 驱动会话；自己提供 `readValue` 或用 `allowEmptyRead` + 自定义提交逻辑。
- 需要改 Flyout 本身（Placement、Alignment、最大尺寸、箭头、阴影、拖动、Pin、背景等）时使用 `SetEditorFlyout`，它在每次打开前收到原始 `Flyout&`。
###block_green_end

###block_orange_start
**警告**

- `DataEditorFactory` 返回的 `content` 必须是新建且未挂载父级/窗口的元素；库把它作为 Flyout 内容拥有并在关闭时释放。
- `DataEditValidator` / `DataEditCommitter` 返回 `DataEditResult::Reject(message)` 时 Flyout 保持打开并显示错误；只有接受后才关闭并发出 `EditCommitted`。
- Esc、点击外部或调用 `CancelEdit()` 会取消并发出 `EditCanceled`，不会调用提交回调。普通列表/表格视图滚动会取消编辑；DataGrid 的结构/数据源变化也会取消。
- `DataGrid::SetEditor(sourceColumn, GridEditor::...)`、`EditCell`、`Undo` / `Redo` 保持兼容；`DataGrid` 的编辑历史仍由它自己维护。
###block_orange_end

- **`版本`**：`v2.3.0` 新增 Flyout 编辑、自定义内容工厂和 Flyout 配置回调；`v2.4.2` 增加 `DataEditController::SetLanguage()` 基础文案切换；`v2.5.0` 将语言状态补齐到列表编辑标题、TreeView 默认首列、DataGrid 校验/提交错误与异步加载兜底错误。