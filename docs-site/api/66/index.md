###block_green_start
**推荐**

- 互斥选项放进 RadioGroup，用组管理当前项；单体 RadioButton 只表达自身选中。
###block_green_end

###block_orange_start
**警告**

- 切换组时旧项失活和新项激活都属于同一同步调用，监听器不要依赖中间态顺序。
###block_orange_end

```cpp
class RadioButton { ZSignal<bool> CheckedChanged; ZSignal<> Clicked; void SetChecked(bool); ... };
class RadioGroup  { enum class Orientation { Vertical, Horizontal };
                    ZSignal<int> SelectionChanged;
                    std::function<bool(int newIdx, int oldIdx)> SelectionChanging;   // 返回 false 可否决
                    int AddItem(const std::wstring&);   int AddItemSelected(const std::wstring&, bool selected);
                    int AddButton(std::shared_ptr<RadioButton>);   int AddButtonSelected(std::shared_ptr<RadioButton>, bool selected);
                    std::shared_ptr<RadioButton> GetButton(int index) const; int GetItemCount() const; void SetSelectedIndex(int); ... };
```

###block_red_start
**易错**

- 单独一个 `RadioButton` 不做互斥；互斥由 `RadioGroup` 保证。
###block_red_end

- **`版本`**：`v1.11.0`。