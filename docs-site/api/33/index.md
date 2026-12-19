###block_green_start
**推荐**

- 每个可交互控件设可访问名和稳定 automation id；动作前框架会复查可见、启用与生命周期。
###block_green_end

###block_orange_start
**警告**

- UIA 回调可来自 COM/RPC 线程；provider/context/元素缓存必须锁保护，窗口释放前 detach。
###block_orange_end

```cpp
void SetAccessibleName(const std::wstring&);  std::wstring GetAccessibleName() const;
void SetAccessibleDescription(const std::wstring&);
void SetAutomationId(const std::wstring&);     std::wstring GetAutomationIdOrAuto() const;  // 自动 e{n}
void SetAccessibleRole(AccessibleRole);  virtual AccessibleRole GetAccessibleRole() const;
virtual std::wstring DefaultAccessibleName() const;  virtual bool IsAccessibilityIgnored() const;
std::vector<UIElement*> GetAccessibleChildren() const;
// Pattern 虚函数（按角色分派）
virtual void AccessibilityInvoke();
virtual std::wstring GetAccessibleValue() const;  virtual void SetAccessibleValue(const std::wstring&);
virtual bool IsAccessibleReadOnly() const;
virtual int  GetAccessibleToggleState() const;  virtual void AccessibilityToggle();
virtual int  GetAccessibleExpandState() const;  virtual void AccessibilityExpand/Collapse();
virtual double GetAccessibleRangeValue() const; virtual void SetAccessibleRangeValue(double);
virtual double GetAccessibleRangeMin/Max/Step() const;
void AccessibilityNotifyFocus/PropertyChanged/StructureChanged();
```

###block_red_start
**易错**

- 角色决定暴露哪些 UIA Pattern：Button/MenuItem→Invoke；Edit/Document→Value；Slider/ProgressBar→RangeValue；toggle 状态 ≥0→Toggle；expand 状态 ≥0→ExpandCollapse。隐藏节点默认不暴露。
- UIA 动作会先校验元素仍在窗口、整条父链可见且有效启用。元素不可用时返回 `UIA_E_ELEMENTNOTAVAILABLE`，禁用时返回 `UIA_E_ELEMENTNOTENABLED`，隐藏、只读写入或元素不具备对应 Toggle/Expand/Collapse 状态时返回 `UIA_E_INVALIDOPERATION`；已处于目标展开状态时是幂等成功，RangeValue 必须是有限值且位于控件范围内，否则返回 `E_INVALIDARG`。
###block_red_end

- **`版本`**：整套 = `v1.17.0`（对应 `Window::SetAccessibilityEnabled`，默认开）。`v1.26.0` 起 UIA provider 缓存/context 生命周期与 COM 回调线程同步，避免 provider 已释放后仍被 UIA 调用。