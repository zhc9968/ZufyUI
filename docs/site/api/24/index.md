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
- `RepaintRequest`/`LayoutInvalidated`/capture 信号只对**未挂载**元素兜底；已挂载元素直接走 `Window`。
- `DeviceReset`：释放一切与渲染目标/设备绑定的缓存（如 `ImageDeviceCache`）。
- `DrawOverlay` 的范围式回调为 `(Window*, ID2D1RenderTarget*, OverlayDrawScope&)`。窗口先以 `rt == nullptr` 调用一次只做 DamagePlan 预检，正式绘制时再以非空 `rt` 调用；回调每次都要声明当前覆盖范围。库内下拉层也走同一个接口。

###block_red_start
**易错**

- `DrawOverlay` 带 `Window*`，subscriber **必须**按 `GetWindow()` 过滤；无关窗口调用 `DeclareNoDamage()`。回调若未声明、声明范围未覆盖真实绘制，或仍使用旧的两参数签名，窗口会保守回退整窗。
###block_red_end

- **`版本`**：`UIZSignals::Error` = `v1.16.0`；范围式 `OverlaySignal / OverlayDrawScope` 与旧两参数兜底 = `v2.5.0`。