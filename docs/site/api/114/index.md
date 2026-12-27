###block_green_start
**推荐**

- 文件/目录策略通过 Mode、FileDialogOptions、文件过滤与多选控制；某些业务允许空路径时调用 `SetAllowEmpty(true)`。
###block_green_end

###block_orange_start
**警告**

- 校验细分 Empty/InvalidCharacters/NotFound/TypeMismatch/IoError，并显示具体文案；输入防抖 300ms，程序化/Shell 立即校验。
###block_orange_end

###block_red_start
**错误**

- Shell owner 必须是主窗口；打开前隐藏置顶 Flyout，返回后恢复。禁止用假文件选择器替代真实 Shell。
###block_red_end

- 由标题、路径输入框、Shell 选择按钮、错误文案与可选取消/应用组成；支持文件拖入和独立常驻 Flyout。

```cpp
class PathPicker : public Card {
public:
    enum class Mode { OpenFile, SaveFile, Folder };
    enum class ValidationError { None, Empty, InvalidCharacters, NotFound, TypeMismatch, IoError };
    ZSignal<std::wstring> PathChanged, PathApplied; ZSignal<> Cancelled;
    void SetTitle(const std::wstring&); std::wstring GetTitle() const;
    void SetActionsVisible(bool); bool AreActionsVisible() const;
    void SetFilesystemValidation(bool); void SetAllowEmpty(bool); bool AllowsEmpty() const;
    bool IsValid() const;
    ValidationError ValidatePath(const std::wstring&) const;
    std::wstring DescribeValidationError(ValidationError) const;
    ValidationError GetValidationError() const; std::wstring GetValidationMessage() const;
    void SetDropFlyoutPinned(bool);
    void SetMode(Mode); Mode GetMode() const;
    void ShowDropFlyout(); void HideDropFlyout();
    bool IsDropFlyoutOpen() const; std::shared_ptr<Flyout> GetDropFlyout() const;
    bool SetPath(const std::wstring&); const std::wstring& GetPath() const;
    void SetOptions(FileDialogOptions); const FileDialogOptions& GetOptions() const;
    void SetPicker(std::function<std::optional<std::wstring>(HWND, const FileDialogOptions&)>);
    bool Browse(); std::shared_ptr<TextBox> GetEditor() const;
    std::shared_ptr<Button> GetBrowseButton() const;
};
```