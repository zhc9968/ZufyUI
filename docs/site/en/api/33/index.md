```cpp
virtual UIElement* HitTest(float x, float y);
virtual void OnMouseEnter/Leave/Move/Down/Up(...);  virtual bool OnContextMenu(float,float);
virtual bool HoverPaintRequiresProvider() const;
virtual void OnKeyDown/Up(WPARAM,LPARAM);  virtual void OnChar(wchar_t);
virtual void OnFocus()/OnBlur();
virtual void UpdateAnimation(float dt);  virtual bool HasActiveAnimation() const;
void TickAnimation(float dt);  bool IsAnimationTickEligible() const;
virtual bool OnMouseWheel(float dx, float dy);
virtual bool OnMouseWheelAt(float x, float y, float dx, float dy);   // defaults to old virtual
virtual bool IsTextInput() const;  virtual bool AcceptsTab() const;  virtual bool IsFocusable() const;
virtual Rect GetImeCandidateRect() const;  virtual void SetCompositionText(...);
// element signals
ZSignal<> MouseEnter, MouseLeave, Focused, Blurred;
ZSignal<float,float> MouseMove, MouseDown, MouseUp;
ZSignal<WPARAM,LPARAM> KeyDown, KeyUp;   ZSignal<wchar_t> Char;
```
- The window prefers `OnMouseWheelAt`, passing the current DIP position; its default implementation forwards to the legacy `OnMouseWheel`. Scroll containers use it to force the bar's axis and return false at the limit so the wheel bubbles.
- `Label`, `Layout`, `LayoutHost`, `PageHost` and `ScrollViewer` have no default root-level hover appearance and override `HoverPaintRequiresProvider()`. The base implementation calls `RequestRepaint()` only when an explicit window/application `StyleProvider` may customize root hover. A custom passive subclass whose `Draw()` depends on `DebugHovered()` should override `OnMouseEnter/Leave` and register its real range; controls with intrinsic hover visuals or animations keep their own callbacks.
- Containers forwarding animation to children must call `TickAnimation(dt)`. The window excludes subtrees clipped by an ancestor or scrolled outside the viewport from both ticking and the active set for that frame. Without a window frame context it is equivalent to `UpdateAnimation(dt)`.

###block_red_start
**Pitfall**

- animated controls must make `HasActiveAnimation()` correct, or the frame loop stops and the animation freezes.
- when aggregating children in `HasActiveAnimation()`, check `IsAnimationTickEligible()`; do not let an offscreen child's active state keep a parent container alive.
- a multi-line editor must return true from `AcceptsTab()` to consume Tab for indent; otherwise Tab moves focus.
###block_red_end

- **`Version`**: `AcceptsTab()` = `v1.18.0`; `TickAnimation` / `IsAnimationTickEligible` = `v2.3.2`; `HoverPaintRequiresProvider()` and conditional root-hover repaint for passive transparent surfaces = `v2.5.1`.