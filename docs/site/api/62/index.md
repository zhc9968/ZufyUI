###block_green_start
**推荐**

- 交互编辑用 TextEdit，只读日志/查看用只读模式；滚轮先在自身滚动范围消费。
###block_green_end

###block_orange_start
**警告**

- 到达本地滚动边界后滚轮必须返回 false 给外层 ScrollViewer，否则页面会突然滚不动。
###block_orange_end

> `QPlainTextEdit` 风格：行号、换行、Tab 缩进、跨行选择、剪贴板、撤销/重做、查找、只读富文本。

```cpp
enum class WrapMode { NoWrap, WidgetWidth };
ZSignal<const std::wstring&> TextChanged;   ZSignal<int,int> CursorPositionChanged;  ZSignal<> SelectionChanged;
std::wstring ToPlainText() const;  void SetPlainText(const std::wstring&);   // 清撤销
void AppendPlainText(const std::wstring&);  void InsertPlainText(const std::wstring&);
void SetRichText(const std::vector<std::vector<TextRun>>&);   // 强制只读；TextRun{ text, font, color, underline }
void SetReadOnly(bool);  void SetShowLineNumbers(bool);  void SetShowNewlines(bool);
void SetWrapMode(WrapMode);  void SetTabSize(int);  void SetInsertSpaces(bool);
int GetCursorLine/Column() const;  void SetCursorLineColumn(int,int);   // 0 基
void SelectLine(int);  void SelectWordAt(int);  bool Find(const std::wstring&, bool fwd=true, bool matchCase=false);
void EnsureCursorVisible();  float GetScrollOffsetY() const;  void SetScrollOffsetY(float);
bool UseCache() const override { return false; }
bool AcceptsTab() const override { return !readOnly_; }   // 依赖基类新虚函数
```
- 默认 `Consolas 14`、`320×160`、tabSize 4。

最小示例：
```cpp
auto edit = std::make_shared<TextEdit>();
edit->SetPlainText(L"hello\nworld");
edit->SetShowLineNumbers(true);
root->AddChild(edit);                 // 记得给尺寸或让它随布局铺满
```

###block_red_start
**易错**

- 换行宽度变化会**重建每一行的 layout**（`ArrangeOverride` 检测 `wrapWidth_`）。
- 富文本**构造即只读**。行/列 API 是 **0 基**。
- 因 `AcceptsTab` 为真，Tab 是**插入缩进**而非切换焦点。
###block_red_end