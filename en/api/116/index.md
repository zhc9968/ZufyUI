###block_green_start
**Recommended**

- Set SelectionPrecision and date bounds first; typical use only reads the date and connects DateChanged.
###block_green_end

###block_orange_start
**Warning**

- Day/month/year and year-input layers clip and transition independently; outgoing layers disable hit-testing.
###block_orange_end

###block_red_start
**Error**

- Never validate only visible text; boundary months/years must be rejected by both selection and commit paths.
###block_red_end

- The default button opens day/month/year layers; headings drill down, previous/next navigate and the year header opens numeric input.
- `SelectionPrecision` controls year/month/day commit granularity, while `SetDateLimits` constrains years, months, days and page navigation together.

```cpp
class DatePicker : public RowBox {
public:
    enum class ViewMode { Days, Months, Years };
    enum class SelectionPrecision { Year, Month, Day };
    void SetDate(int year, int month, int day, bool notify = true);
    SYSTEMTIME GetDate() const;
    void SetSelectionPrecision(SelectionPrecision); SelectionPrecision GetSelectionPrecision() const;
    bool SetDateLimits(int minY, int minM, int minD, int maxY, int maxM, int maxD);
    bool SetMinDate(int year, int month = 1, int day = 1);
    bool SetMaxDate(int year, int month = 12, int day = 31);
    void ClearDateLimits(); bool HasDateLimits() const;
    SYSTEMTIME GetMinDate() const; SYSTEMTIME GetMaxDate() const;
    ViewMode GetViewMode() const; std::wstring GetHeaderText() const;
    void SetViewAnimationDuration(float seconds); float GetViewAnimationDuration() const;
    bool IsViewAnimating() const;
    void ShowMonthView(); void ShowYearView();
    bool ShowPopup(); void HidePopup(); bool IsPopupOpen() const;
    std::shared_ptr<Flyout> GetPopup() const;
};
```