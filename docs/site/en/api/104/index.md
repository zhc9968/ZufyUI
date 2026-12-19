###block_green_start
**Recommended**

- Use HitShape for non-rectangular regions and InputLayers to route hover/press/wheel/touch on a custom surface.
###block_green_end

###block_orange_start
**Warning**

- A Modal layer returns blocked even outside its regions; transparent pixels are not automatically pass-through.
###block_orange_end

###block_red_start
**Error**

- Invisible, disabled or clipped regions must not hit-test; painting and hit testing must share one geometry.
###block_red_end

- `HitShape` uses local DIP coordinates and supports rounded rectangles, ellipses, polygons, `ID2D1Geometry`, and alpha masks from transparent bitmaps. `SetHitShape({})` restores ordinary rectangle hit testing; `SetHitTestVisible(false)` removes an element from hit testing completely.
- `InputLayers` is a UI-thread input stack for custom-drawn surfaces. It can layer `Modal / NonModal / PassThrough / Shared / Observe / Custom` policies and route Hover, Press, Wheel, Drag, Capture, Focus, Keyboard, and Touch independently.
- `DrawSurface::SetInputLayers` integrates the router into layer Hover / Down / Up / Cancel handling. Coordinates become surface-local DIP and `Region::id` maps to the visual layer id. A `Modal` layer returns `blocked` even outside its regions, so lower layers cannot be selected; `InputRouted` exposes the press-time routing result.

```cpp
struct HitShape {
    using Test = std::function<bool(float x, float y, float w, float h)>;
    static Test Rounded(float radius);
    static Test Ellipse(bool circle = false);
    static Test Polygon(std::vector<D2D1_POINT_2F>);
    static Test Geometry(ComPtr<ID2D1Geometry>);
    static Test AlphaMask(UINT width, UINT height, std::vector<BYTE> alpha, BYTE threshold = 1);
};
void UIElement::SetHitShape(HitShape::Test);
void UIElement::SetHitTestVisible(bool);
class InputLayers {
public:
    enum class Policy { Auto, Modal, NonModal, PassThrough, Shared, Observe, Custom };
    enum class Channel { Hover, Press, Wheel, Drag, Capture, Focus, Keyboard, Touch, Count };
    bool Push(Layer); bool Pop(uint64_t layer); bool Replace(uint64_t layer, std::vector<Region>);
    Result Route(Channel, float x, float y) const;
    const Result& Move(float x, float y); void Leave();
    Result Down(float x, float y); Key Up(float x, float y); void Cancel();
    Key Pressed() const; Key Captured() const; Key Focused() const; Key KeyboardTarget() const;
    bool Focus(Key); bool Tab(bool backward = false);
};
void DrawSurface::SetInputLayers(std::shared_ptr<InputLayers>);
ZSignal<InputLayers::Result> DrawSurface::InputRouted;
```