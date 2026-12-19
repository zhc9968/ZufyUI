###block_green_start
**推荐**

- 每个设置项通过 `AddRow` 提供图标、标题、副标题与点击回调；需要稳定定位时传显式 id，并连接 `RowClicked`。
###block_green_end

```cpp
// ---- SettingsList：设置行列表 ----
class SettingsList : public UIElement {
    void AddRow(Icon, const std::wstring& text, const std::wstring& subtitle, std::function<void()> onClick, const std::wstring& id = {});
    ZSignal<int> RowClicked;
};
```