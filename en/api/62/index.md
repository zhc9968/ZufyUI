###block_green_start
**Recommended**

- Use TextEdit for interactive editing or a read-only viewer; consume the wheel only inside its own scroll range.
###block_green_end

###block_orange_start
**Warning**

- At the local scroll boundary the wheel must return false to an outer ScrollViewer, otherwise page scrolling appears stuck.
###block_orange_end

```cpp
enum class WrapMode { NoWrap, WidgetWidth };
ZSignal<const std::wstring&> TextChanged;   ZSignal<int,int> CursorPositionChanged;  ZSignal<> SelectionChanged;
std::wstring ToPlainText() const;  void SetPlainText(const std::wstring&);   // clears undo
void AppendPlainText(...);  void InsertPlainText(...);
void SetRichText(const std::vector<std::vector<TextRun>>&);   // forces read-only; TextRun{ text, font, color, underline }
void SetReadOnly(bool);  void SetShowLineNumbers(bool);  void SetShowNewlines(bool);
void SetWrapMode(WrapMode);  void SetTabSize(int);  void SetInsertSpaces(bool);
int GetCursorLine/Column() const;  void SetCursorLineColumn(int,int);   // 0-based
void SelectLine(int);  void SelectWordAt(int);  bool Find(const std::wstring&, bool fwd=true, bool matchCase=false);
void EnsureCursorVisible();  float GetScrollOffsetY() const;  void SetScrollOffsetY(float);
bool UseCache() const override { return false; }
bool AcceptsTab() const override { return !readOnly_; }
```
- Default `Consolas 14`, `320×160`, tabSize 4.

Minimal example:
```cpp
auto edit = std::make_shared<TextEdit>();
edit->SetPlainText(L"hello\nworld");
edit->SetShowLineNumbers(true);
root->AddChild(edit);                 // give it a size or let the layout fill it
```

###block_red_start
**Pitfall**

- changing wrap width **rebuilds every line layout**.
- rich text is **read-only**; line/column APIs are **0-based**.
- because `AcceptsTab` is true, Tab **inserts an indent** (not focus navigation).
###block_red_end