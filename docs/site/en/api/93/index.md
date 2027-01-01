ListView, TableView, DataGrid and TreeView use an **independent Flyout** for user editing instead of embedding an editor inside a cell. Double-click, F2 or configured Enter opens the Flyout anchored to the target row/cell/node. The library never mutates caller data; the commit callback writes it back.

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
**Recommended**

- Built-in `Text / Number / Choice / Boolean` editors provide a consistent Flyout panel with an error label and Cancel / Apply buttons. Labels default to English; applications can call `DataEditController::SetLanguage(DataEditController::Lang::Chinese)` for Chinese titles including Edit value / Edit item, Enabled, Cancel and Apply. The same language state also covers TreeView's default first header, DataGrid validation/commit errors and async-load fallback errors. When only the body matters, use `SetEditorFactory`.
- The factory's `content` is a completely caller-controlled `UIElement` (buttons, layouts, inputs, previews). Drive the session through `actions.commit()` / `actions.cancel()` / `actions.setError()`; provide `readValue`, or use `allowEmptyRead` with custom commit logic.
- To customize Flyout placement, alignment, size, arrow, shadow, dragging, Pin or background, use `SetEditorFlyout`; it receives the real `Flyout&` before every open.
###block_green_end

###block_orange_start
**Warning**

- The `content` returned by `DataEditorFactory` must be newly created and have no parent/window; the library adopts it as Flyout content and releases it on close.
- If `DataEditValidator` / `DataEditCommitter` returns `DataEditResult::Reject(message)`, the Flyout stays open and shows the error; only acceptance closes it and fires `EditCommitted`.
- Esc, outside click or `CancelEdit()` cancels and fires `EditCanceled` without calling the committer. Scrolling ordinary List/Table views cancels editing; DataGrid structural/source changes also cancel it.
- `DataGrid::SetEditor(sourceColumn, GridEditor::...)`, `EditCell`, `Undo` and `Redo` remain compatible; DataGrid continues to own its edit history.
###block_orange_end

- **`Version`**: `v2.3.0` adds Flyout editing, custom-content factories and Flyout configuration callbacks; `v2.4.2` adds baseline language switching through `DataEditController::SetLanguage()`; `v2.5.0` extends the same language state to list edit titles, TreeView's default first header, DataGrid validation/commit errors and async-load fallback errors.