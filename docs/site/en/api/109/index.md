###block_green_start
**Recommended**

- Choose Mode, dialog options, filters and multi-selection explicitly; call `SetAllowEmpty(true)` for business branches that accept blank.
###block_green_end

###block_orange_start
**Warning**

- Validation distinguishes Empty/InvalidCharacters/NotFound/TypeMismatch/IoError with specific text; input debounces 300 ms, programmatic/Shell changes validate immediately.
###block_orange_end

###block_red_start
**Error**

- The Shell owner must be the main window; hide the topmost Flyout first and restore it afterwards. Never replace the real Shell chooser with a fake.
###block_red_end

- The composition contains a title, path editor, Shell chooser button, validation text and optional Cancel/Apply; it accepts drops and owns a persistent drop Flyout.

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