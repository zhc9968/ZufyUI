###block_green_start
**推荐**

- 设置范围和步长后交给 NumberBox 校验；非法/越界输入进入错误态并拒绝提交。
###block_green_end

###block_orange_start
**警告**

- 空文本、非数字和越界不是同一件事；需要允许空值时必须由调用方明确处理分支。
###block_orange_end

```cpp
ZSignal<double> ValueChanged;   ZSignal<const std::wstring&> TextChanged;
void SetValue(double, bool fire=true);  void SetRange(double lo,double hi);
void SetStep(double);  void SetDecimals(int);  void SetWrap(bool);
void SetDefaultValue(double);  void ResetToDefault();
void SetReadOnly(bool);  bool IsReadOnly() const;
```

###block_red_start
**易错**

- 数字文本只接受可选正负号、十进制数字和至多一个小数点；空串、纯符号、多余小数点、空白、指数写法及 `NaN`/`Inf` 都视为非法。输入超过 `[min,max]` 也立即显示错误态；非法或越界文本保持上一次有效值，失焦或回车不会把它静默钳制后提交；`Esc` 恢复当前有效值。
- `SetValue` 只接受有限值并按 `[min,max]` 钳制；`SetRange` 拒绝非有限值或 `lo > hi`，`SetStep` 对非有限/非正值回退为 1，`SetDecimals` 限制到 `0..12`。`SetDefaultValue` 只接受有限值。
- 可编辑时 `Up`/`Down` 步进、`Esc` 撤销未提交文本；只读状态禁止键入、步进、清除键、滚轮和方向键改值，`SetEnabled` 会同步到内部输入框。步进按钮先提交当前合法编辑值；若 `ValueChanged` 回调重入修改值或销毁控件，外层更新会立即停止。
###block_red_end

- **`版本`**：`v1.12.0`；`ResetToDefault` 清错误 `v1.12.2`。