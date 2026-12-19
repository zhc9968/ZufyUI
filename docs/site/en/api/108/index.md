###block_green_start
**Recommended**

- Use `SetPathCodec` to map any path language to segments; a filesystem is only one possible validator/codec.
###block_green_end

###block_orange_start
**Warning**

- Segment clicks navigate; only the blank trailing region begins editing, and the first edit must expose the full path.
###block_orange_end

###block_red_start
**Error**

- Never hard-wire the address bar to filesystem paths; missing/invalid errors must flow through the public validation hooks.
###block_red_end

- A leading icon/text, path segments, separators, overflow menu and trailing blank edit area are connected to any path language through codec and validator callbacks.

```cpp
class Breadcrumb : public GridLayout {
public:
    using PathParser = std::function<std::vector<std::wstring>(const std::wstring&)>;
    using PathFormatter = std::function<std::wstring(const std::vector<std::wstring>&)>;
    ZSignal<int> Navigate;
    ZSignal<std::wstring> PathChanged, EditCommitted, ValidationFailed;
    void SetPath(const std::vector<std::wstring>&);
    void SetPathText(const std::wstring&);
    void SetPathString(const std::wstring&, wchar_t separator = L'\\');
    const std::wstring& GetPath() const; const std::wstring& GetPathText() const;
    void SetPathCodec(PathParser, PathFormatter);
    void SetLeadingIcon(Icon, float size = 14.0f); void SetLeadingText(std::wstring);
    void SetPathValidator(std::function<bool(const std::wstring&)>);
    void SetEditable(bool); bool IsEditable() const; bool IsEditing() const;
    void BeginEdit(); void CommitEdit(); void CancelEdit();
    bool IsError() const; bool ValidatePath(const std::wstring&) const;
    std::shared_ptr<TextBox> GetEditor() const;
    void NavigateTo(int index);
};
```