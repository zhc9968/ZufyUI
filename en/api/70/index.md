###block_green_start
**Recommended**

- Use `SetOn/IsOn` and the toggle signal for binary state; the control owns drag gestures.
###block_green_end

###block_red_start
**Error**

- The pill track and round thumb have their own geometry and must not be squared off by the generic corner setting.
###block_red_end

```cpp
ZSignal<bool> Toggled;   void SetOn(bool);  bool IsOn() const;
void SetIndeterminate(bool);   // half-selected appearance
void SetSize(float w, float h);  void SetTrackSize(float w, float h);  Rect GetTrackRect() const;
inline static float DefaultAnimationDuration;   // full animation duration (s), default 0.18
```
- Default 50×24.
- `SetSize / SetWidth / SetHeight` define the whole control bounds; the track keeps its independent 50×24 size by default, adjustable with `SetTrackSize()`. A label uses the remaining width to the right of the track.
- Click toggles on **mouse up**; press and drag left/right makes the knob follow the pointer, and release commits based on drag progress >= 0.5. The track colour follows the drag progress.
- **`Version`**: since `v1.21.0` the knob/track/hover animation is **duration-driven ease-in-out**; `v1.26.0` adds WinUI3-style press-drag and changes the default duration to 0.18 s. `SetAnimationSpeed` still means "larger = faster" (converted to a duration multiplier).