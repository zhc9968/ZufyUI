```cpp
struct OverlayDrawScope {
    void DeclareDamage(const Rect& rect);
    void DeclareNoDamage();
    void DeclareFullWindow();
};
class OverlaySignal {
public:
    template<class Slot> Connection connect(Slot&& slot, ...);
    size_t size() const;
    void Fire(Window*, ID2D1RenderTarget*) const;
};
namespace UIZSignals {
    inline OverlaySignal DrawOverlay;
    inline ZSignal<Window*, float, float> GlobalMouseDown;
    inline ZSignal<Window*> WindowActivated, WindowDeactivated;
    inline ZSignal<Window*, UIElement*> ElementCaptureRequest, ElementCaptureRelease, RepaintRequest;
    inline ZSignal<Window*> LayoutInvalidated;
    inline ZSignal<> DeviceReset, ReloadAcrylic;
    inline ZSignal<const std::wstring&> Error;         // v1.16.0
}
```
- `RepaintRequest`/`LayoutInvalidated`/capture signals only fall back for **unmounted** elements; mounted ones route directly via `Window`.
- `DeviceReset`: release all caches keyed to the render target/device (e.g. `ImageDeviceCache`).
- `DrawOverlay` range-aware callbacks use `(Window*, ID2D1RenderTarget*, OverlayDrawScope&)`. The window first calls with `rt == nullptr` for a DamagePlan-only prepass, then calls with the real render target to draw; every call declares the current coverage. Built-in dropdown overlays use the same interface.

###block_red_start
**Pitfall**

- `DrawOverlay` carries a `Window*`; subscribers **must** filter by `GetWindow()` and call `DeclareNoDamage()` for unrelated windows. An omitted declaration, a range that does not cover the real drawing, or the legacy two-argument callback conservatively falls back to a full frame.
###block_red_end

- **`Version`**: `UIZSignals::Error` = `v1.16.0`; range-aware `OverlaySignal / OverlayDrawScope` and legacy two-argument full-frame fallback = `v2.5.0`.