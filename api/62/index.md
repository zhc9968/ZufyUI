###block_green_start
**推荐**

- 交互编辑用 TextEdit，只读日志/查看用只读模式；滚轮先在自身滚动范围消费。
- 长日志优先用 `AppendPlainText()` 或 `ReplaceRange()` 做区间更新；只读扫描/前缀检查用 `GetTextView()`，避免反复 `GetText()` 复制全文。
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
std::wstring_view GetTextView() const;   // 只读零拷贝视图，下次修改前有效
void SetText(const std::wstring&);  void SetText(std::wstring&&);   // 右值可移动，少一次整文复制
void AppendPlainText(const std::wstring&);  void InsertPlainText(const std::wstring&);
bool ReplaceRange(int start, int length, const std::wstring& replacement);   // 一个撤销步骤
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
- 普通输入、删除、粘贴、拖拽、IME、`AppendPlainText`、Range 编辑和撤销/重做只重建受影响行的 DWrite 布局；`SetPlainText` 用公共前后缀 diff 复用未修改行的缓存。
- **`版本`**：`v2.3.3` 新增 `ReplaceRange` / `GetTextView`、右值设置、增量行缓存和局部撤销记录。
- **`版本`**：`v2.3.4` 起完整历史只保留轻量 `LineMetrics`，DWrite layout 按当前视口懒建并进入 64～1024 容量 LRU；正文、选区、行号和命中也只遍历可视行。未访问行只做不创建 layout 的轻量估算，进入视口后再实测修正。

最小示例：
```cpp
auto edit = std::make_shared<TextEdit>();
edit->SetPlainText(L"hello\nworld");
edit->SetShowLineNumbers(true);
root->AddChild(edit);                 // 记得给尺寸或让它随布局铺满
```

###block_red_start
**易错**

- 换行宽度变化会清空全部行度量与旧 layout 缓存；虚拟视口仍只为当前可见行重新创建 DWrite layout，不会为 10 万行历史一次性建满。
- 字体、换行模式、制表位等全局几何变化会主动清空几何缓存；普通文本编辑不会。
- 富文本**构造即只读**。行/列 API 是 **0 基**。
- 因 `AcceptsTab` 为真，Tab 是**插入缩进**而非切换焦点。
###block_red_end