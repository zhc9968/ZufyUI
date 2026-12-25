###block_green_start
**Recommended**

- Give every interactive element an accessible name and stable automation id; actions recheck visibility/enabled/lifetime.
###block_green_end

###block_orange_start
**Warning**

- A Window can only be created on an STA UI thread. `ProviderOptions_UseComThreading` makes external STA/MTA calls marshal through COM back to that STA. Nested message-loop reentry also stays on the same UI thread; do not make the provider depend on arbitrary RPC threads accessing UIElement directly.
###block_orange_end

- The UI Automation provider is implemented in core `core/WindowAccessibility.inl`; element APIs are in the "Element base" chapter.
- Window APIs: `SetAccessibilityEnabled(bool)` (on by default), `FocusElement`, `GetFocused/Hovered/PressedElement`.

###block_red_start
**Pitfall**

- the library stores no history and does no file I/O; the provider reflects only the current frame. `WM_GETOBJECT` is handled only when enabled.
###block_red_end