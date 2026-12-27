###block_green_start
**Recommended**

- Give each row an icon, title, subtitle and click callback through `AddRow`; pass a stable id when needed and observe `RowClicked`.
###block_green_end

```cpp
// ---- SettingsList: settings row list ----
class SettingsList : public UIElement {
    void AddRow(Icon, const std::wstring& text, const std::wstring& subtitle, std::function<void()> onClick, const std::wstring& id = {});
    ZSignal<int> RowClicked;
};
```