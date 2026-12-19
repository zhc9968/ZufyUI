###block_green_start
**推荐**

- 用 `SetText/GetText` 读写，`TextChanged` 做实时逻辑；限长、过滤和错误态分别用现成 setter。
###block_green_end

###block_orange_start
**警告**

- 文本回调和拖拽都可能触发窗口/控件生命周期变化；外层持有 weak/窗口 id，回调后先检查仍存活再继续。
###block_orange_end

```cpp
ZSignal<const std::wstring&> TextChanged;   ZSignal<> ReturnPressed;
void SetText(const std::wstring&);   // 会去掉 \r\n、截断到 maxLength、清撤销
void SetPlaceholder(...);  void SetPasswordMode(bool);  void SetMaxLength(int);   // -1 不限
void SetRevealPassword(bool);  bool IsPasswordRevealed() const;  void TogglePasswordReveal();
void SetPasswordRevealButtonVisible(bool);  bool IsPasswordRevealButtonVisible() const;
void SetReadOnly(bool);    void SetInputFilter(std::function<bool(wchar_t)>);
void SetError(bool);   void SetImeEnabled(bool);        // v1.12.0
void SetCursorBlinkInterval(float);  void SetCursorColor(Color);  void SetCursorThickness(float);
void SetFocusedBackgroundColor(Color);  void ClearFocusedBackgroundColor();
void SetFocusedBorderColor(Color);  void ClearFocusedBorderColor();  void SetIndicatorAlwaysVisible(bool);
void SelectAll/Copy/Cut/Paste/Undo/Redo();
int GetSelectionStart/End/CursorPosition() const;  void SetSelection(int,int);
```

###block_red_start
**易错**

- `SetImeEnabled(false)` 会抑制 IME/屏幕键盘（`IsTextInput()` 返回 `imeEnabled_`）。
- 程序化 `SetText` **不产生撤销步**。
- `SetMaxLength` 以 UTF-16 码元计数；限长截断正好切在代理对中间时会回退到高代理项之前，不会把一对拆开。用户键入与粘贴统一经过输入过滤器、限长和完整代理对校验，整次插入被拒绝时文本不变。
- 只读或禁用状态的 `TextBox`/`TextEdit` 不接受拖放插入。从窗口卸载（包括跨窗口迁移时的卸载阶段）会清理焦点、悬停、鼠标捕获、待组合代理项和 IME 组合状态，避免残留输入状态进入另一个窗口。
###block_red_end

- **`版本`**：error/indicator/IME `v1.12.0`；`v1.18.0` 修 shift+点击语义（无选区时也自锚点扩展）。

密码模式默认隐藏；右侧眼睛按钮可切换明文/密文。代码用 `SetRevealPassword` / `TogglePasswordReveal` 控制显示状态，`SetPasswordRevealButtonVisible(false)` 可隐藏按钮。