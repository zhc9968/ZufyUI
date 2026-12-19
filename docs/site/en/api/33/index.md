###block_green_start
**Recommended**

- Give every interactive element an accessible name and stable automation id; actions recheck visibility/enabled/lifetime.
###block_green_end

###block_orange_start
**Warning**

- UIA callbacks may enter from COM/RPC threads; protect provider/context/element caches and detach before window release.
###block_orange_end

```cpp
void SetAccessibleName(const std::wstring&);  std::wstring GetAccessibleName() const;
void SetAccessibleDescription(const std::wstring&);
void SetAutomationId(const std::wstring&);     std::wstring GetAutomationIdOrAuto() const;   // auto e{n}
void SetAccessibleRole(AccessibleRole);  virtual AccessibleRole GetAccessibleRole() const;
virtual std::wstring DefaultAccessibleName() const;  virtual bool IsAccessibilityIgnored() const;
std::vector<UIElement*> GetAccessibleChildren() const;
// Pattern virtuals (dispatched by role)
virtual void AccessibilityInvoke();
virtual std::wstring GetAccessibleValue() const;  virtual void SetAccessibleValue(const std::wstring&);
virtual bool IsAccessibleReadOnly() const;
virtual int  GetAccessibleToggleState() const;   virtual void AccessibilityToggle();
virtual int  GetAccessibleExpandState() const;   virtual void AccessibilityExpand/Collapse();
virtual double GetAccessibleRangeValue() const;  virtual void SetAccessibleRangeValue(double);
virtual double GetAccessibleRangeMin/Max/Step() const;
void AccessibilityNotifyFocus/PropertyChanged/StructureChanged();
```

###block_red_start
**Pitfall**

- the role decides which UIA Patterns are exposed (Button/MenuItem→Invoke; Edit/Document→Value; Slider/ProgressBar→RangeValue; toggle state ≥0→Toggle; expand state ≥0→ExpandCollapse). Hidden nodes are not exposed by default.
- UIA actions first verify that the element is still in a window, its whole ancestor chain is visible, and it is effectively enabled. An unavailable element returns `UIA_E_ELEMENTNOTAVAILABLE`, a disabled one returns `UIA_E_ELEMENTNOTENABLED`, and hidden targets, read-only writes, or elements without the corresponding Toggle/Expand/Collapse state return `UIA_E_INVALIDOPERATION`; a request for the already-current expand state succeeds idempotently. RangeValue must be finite and inside the control's range or the call returns `E_INVALIDARG`.
###block_red_end

- **`Version`**: UIA provider since `v1.17.0`. `v1.26.0` synchronizes the provider cache/context lifetime with COM callback threads, preventing UIA from invoking a released provider.