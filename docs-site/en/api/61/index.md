###block_green_start
**Recommended**

- Use `SetText/GetText`, `TextChanged`, max length and filters as separate explicit options.
###block_green_end

###block_orange_start
**Warning**

- Text callbacks and dragging can change element/window lifetime; keep weak/window-id ownership and recheck after callbacks.
###block_orange_end

```cpp
ZSignal<const std::wstring&> TextChanged;   ZSignal<> ReturnPressed;
void SetText(const std::wstring&);   // strips \r\n, truncates to maxLength, clears undo
void SetPlaceholder(...);  void SetPasswordMode(bool);  void SetMaxLength(int);   // -1 = unlimited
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
**Pitfall**

- `SetImeEnabled(false)` suppresses IME/on-screen keyboard (`IsTextInput()` returns `imeEnabled_`).
- programmatic `SetText` does **not** create an undo step.
- `SetMaxLength` counts UTF-16 code units; when a length cut would split a surrogate pair, truncation backs up to before the high surrogate so the pair is never split. User typing and paste both pass through the input filter, length limit, and whole-surrogate-pair validation; when an insertion is rejected, the text remains unchanged.
- A read-only or disabled `TextBox`/`TextEdit` does not accept drop insertion. Detaching from a window (including the detach phase of a cross-window move) clears focus, hover, mouse capture, pending surrogates, and IME composition state so stale input state cannot enter another window.
###block_red_end

- **`Version`**: error/indicator/IME `v1.12.0`; `v1.18.0` fixes shift+click semantics.

Password mode is hidden by default; the eye button on the right toggles masked/plain text. Use `SetRevealPassword` / `TogglePasswordReveal` from code, and `SetPasswordRevealButtonVisible(false)` to hide the button.