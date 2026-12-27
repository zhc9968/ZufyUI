###block_green_start
**推荐**

- 选择 Hour/Minute/Second 精度并设置上下限；无效字段由控件进入错误态并禁用应用。
###block_green_end

###block_orange_start
**警告**

- 错误态下预览明确显示无效时间；修正输入后立即恢复，不保留旧合法值伪装成功。
###block_orange_end

- 默认按钮打开带大号预览和时分秒编辑器的 Flyout；底部“现在 / 取消 / 应用”等宽排列。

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