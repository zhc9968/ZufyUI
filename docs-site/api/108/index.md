###block_green_start
**推荐**

- 用 `SetPathCodec` 把任意路径语言转成段；文件系统只是其中一种 validator/codec。
###block_green_end

###block_orange_start
**警告**

- 点路径段只导航，点右侧空白才进入编辑；首次编辑应显示完整路径而不是单个字符。
###block_orange_end

###block_red_start
**错误**

- 不要把地址栏焊死在文件系统；不存在路径/非法路径的错误态必须由开放校验接口表达。
###block_red_end

- 由前导图标/文字、路径段、分隔符、溢出菜单和右侧空白编辑区组成；通过 codec 与 validator 连接任意路径语言。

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