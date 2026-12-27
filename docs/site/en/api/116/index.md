###block_green_start
**Recommended**

- Choose Hour/Minute/Second precision and min/max time; invalid fields enter error state and Apply disables.
###block_green_end

###block_orange_start
**Warning**

- Invalid drafts preview an explicit invalid-time state; fixing input restores validity immediately, never pretending the old value committed.
###block_orange_end

- The default button opens a Flyout with a large preview and hour/minute/second fields; Now, Cancel and Apply share one equal bottom row.

```cpp
class TimePicker : public RowBox {
public:
    enum class SelectionPrecision { Hour, Minute, Second };
    void SetTime(int hour, int minute, int second = 0, bool notify = true);
    SYSTEMTIME GetTime() const;
    void SetSelectionPrecision(SelectionPrecision); SelectionPrecision GetSelectionPrecision() const;
    bool SetTimeLimits(int minH, int minM, int minS, int maxH, int maxM, int maxS);
    bool SetMinTime(int hour, int minute = 0, int second = 0);
    bool SetMaxTime(int hour, int minute = 59, int second = 59);
    void ClearTimeLimits(); bool HasTimeLimits() const;
    SYSTEMTIME GetMinTime() const; SYSTEMTIME GetMaxTime() const;
    bool IsDraftValid() const;
    bool ShowPopup(); void HidePopup(); bool IsPopupOpen() const;
    std::wstring GetPreviewText() const;
    std::shared_ptr<Flyout> GetPopup() const;
};
```