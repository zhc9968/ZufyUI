###block_green_start
**Recommended**

- Give every interactive element an accessible name and stable automation id; actions recheck visibility/enabled/lifetime.
###block_green_end

###block_orange_start
**Warning**

- UIA callbacks may enter from COM/RPC threads; protect provider/context/element caches and detach before window release.
###block_orange_end

- The provider comes from `ZufyUIWindowTool.h`; element APIs are in the "Element base" chapter.
- Window APIs: `SetAccessibilityEnabled(bool)` (on by default), `FocusElement`, `GetFocused/Hovered/PressedElement`.

###block_red_start
**Pitfall**

- the library stores no history and does no file I/O; the provider reflects only the current frame. `WM_GETOBJECT` is handled only when enabled.
###block_red_end