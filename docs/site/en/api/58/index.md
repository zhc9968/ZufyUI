```cpp
void SetAccessibilityEnabled(bool);   bool IsAccessibilityEnabled() const;   // on by default, v1.17.0
UIElement* GetFocusedElement/HoveredElement/PressedElement() const;
void FocusElement(UIElement*);
ZSignal<> Activated, Deactivated;   ZSignal<bool*> Closing;   ZSignal<> Closed;
ZSignal<float, float> SizeChanged;   // client size in DIP
ZSignal<float> DpiChanged;           // DPI scale (96 = 1.0)
ZSignal<> BackdropUnsupported, DeviceLost;   ZSignal<HRESULT> RenderingError;
std::shared_ptr<Timer> CreateTimer(int intervalMs = 1000);
```
- `SizeChanged` fires on actual client-size changes in DIP (not when minimized); read the initial size with `GetClientWidthDip/HeightDip()`. `DpiChanged` fires first on a DPI change even if device rebuilding later fails; when the DIP client size changes, `SizeChanged` follows.

###block_orange_start

###block_red_start
**Pitfall**

- in `Closing`, set `*cancel = true` to veto the close. The parameter is `bool*` (not a reference).
- `FocusElement(e)` accepts only elements belonging to that window whose whole ancestor chain is visible and effectively enabled; hiding or disabling the current focus subtree clears focus. Window, page, and element transitions never retain a focus pointer in a hidden subtree.
###block_red_end