###block_green_start
**推荐**

- 先设 SelectionPrecision 与日期上下限；普通用例只读日期/连接 DateChanged。
###block_green_end

###block_orange_start
**警告**

- 年/月/日三层和年份输入页会裁剪并做独立转场；退场层禁用命中，不能让旧页挡新页。
###block_orange_end

###block_red_start
**错误**

- 不要只检查当前显示文字；边界月份/年份必须同样从可选项和提交路径中拒绝。
###block_red_end

- 默认按钮打开日/月/年三层选择器；点击标题逐层切换，左右按钮翻页，年份页可进入数字输入。
- 通过 `SelectionPrecision` 控制年/月/日提交粒度，通过 `SetDateLimits` 同时约束年、月、日和翻页边界。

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