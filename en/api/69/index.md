###block_green_start
**Recommended**

- Set range and step, then let NumberBox own validation and rejection of invalid commits.
###block_green_end

###block_orange_start
**Warning**

- Empty input, non-numeric text and out-of-range values are different cases; opt into empty values explicitly when needed.
###block_orange_end

```cpp
ZSignal<double> ValueChanged;   ZSignal<const std::wstring&> TextChanged;
void SetValue(double, bool fire=true);  void SetRange(double lo,double hi);
void SetStep(double);  void SetDecimals(int);  void SetWrap(bool);
void SetDefaultValue(double);  void ResetToDefault();
void SetReadOnly(bool);  bool IsReadOnly() const;
```

###block_red_start
**Pitfall**

- Numeric text accepts only an optional sign, decimal digits, and at most one decimal point; empty input, a bare sign, extra decimal points, whitespace, exponential notation, and `NaN`/`Inf` are invalid. Text outside `[min,max]` also shows the error state immediately. Invalid or out-of-range text keeps the previous valid value; blur or Enter neither commits it as 0 nor silently clamps it, while `Esc` restores the current valid value.
- `SetValue` accepts only finite values and clamps them to `[min,max]`; `SetRange` rejects non-finite values or `lo > hi`, `SetStep` falls back to 1 for non-finite/non-positive input, and `SetDecimals` is clamped to `0..12`. `SetDefaultValue` accepts finite values only.
- When editable, `Up`/`Down` step the value and `Esc` reverts uncommitted text; read-only mode blocks typing, step buttons, the clear button, the wheel, and arrow keys, and `SetEnabled` propagates to the inner text field. Step buttons commit the current valid edit first; if a `ValueChanged` callback re-enters and changes the value or destroys the control, the outer update stops immediately.
###block_red_end

- **`Version`**: `v1.12.0`; `ResetToDefault` error-clear `v1.12.2`.