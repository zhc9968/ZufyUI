###block_green_start
**Recommended**

- Use TextEdit for interactive editing or a read-only viewer; consume the wheel only inside its own scroll range.
- For long logs prefer `AppendPlainText()` or `ReplaceRange()` range updates; use `GetTextView()` for read-only scans/prefix checks instead of copying the whole document with `GetText()`.
###block_green_end

###block_orange_start
**Warning**

- At the local scroll boundary the wheel must return false to an outer ScrollViewer, otherwise page scrolling appears stuck.
###block_orange_end

```cpp
enum class WrapMode { NoWrap, WidgetWidth };
ZSignal<const std::wstring&> TextChanged;   ZSignal<int,int> CursorPositionChanged;  ZSignal<> SelectionChanged;
std::wstring ToPlainText() const;  void SetPlainText(const std::wstring&);   // clears undo
std::wstring_view GetTextView() const;   // zero-copy view valid until the next edit
void SetText(const std::wstring&);  void SetText(std::wstring&&);   // rvalue move avoids a full copy
void AppendPlainText(...);  void InsertPlainText(...);
bool ReplaceRange(int start, int length, const std::wstring& replacement);   // one undo step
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
- Ordinary input, deletion, paste, drag, IME, `AppendPlainText`, range edits and undo/redo rebuild DWrite layouts only for affected lines; `SetPlainText` uses a common-prefix/suffix diff to reuse unchanged line cache entries.
- **`Version`**: `v2.3.3` adds `ReplaceRange` / `GetTextView`, rvalue setters, incremental line caching and local undo records.
- **`Version`**: since `v2.3.4`, full history stores lightweight `LineMetrics` only; DWrite layouts are lazily created for the current viewport and evicted through a 64–1024-entry LRU. Drawing, selection, gutter and hit-testing stay viewport-bounded. Unvisited lines use layout-free estimates that are measured and corrected when they enter the viewport.

Minimal example:
```cpp
auto edit = std::make_shared<TextEdit>();
edit->SetPlainText(L"hello\nworld");
edit->SetShowLineNumbers(true);
root->AddChild(edit);                 // give it a size or let the layout fill it
```

###block_red_start
**Pitfall**

- Changing wrap width clears all line metrics and cached layouts; the virtual viewport still recreates DWrite layouts only for visible lines instead of allocating 100k historical layouts up front.
- Global geometry changes such as font, wrap mode or tab size deliberately clear geometry caches; ordinary text edits do not.
- rich text is **read-only**; line/column APIs are **0-based**.
- because `AcceptsTab` is true, Tab **inserts an indent** (not focus navigation).
###block_red_end