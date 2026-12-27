###block_green_start
**Recommended**

- Start from the default Fluent fast path and override only needed tokens; add gradients, bitmaps, custom brushes or PaintOverride when required.
###block_green_end

###block_orange_start
**Warning**

- Cascade: defaults → app provider → window provider → element → part. More specific rules win; later rules break ties.
###block_orange_end

###block_red_start
**Error**

- A provider must not expand rounded bounds, alter clipping/hit/layout, or create a two-stage brighten-then-darken state animation.
###block_red_end

> A theme does not rewrite a control. It connects the control's existing paint logic to replaceable visual values. Animation, hit-testing, layout, scrolling and clipping remain the control's responsibility; the provider decides colors, fills, corners, borders, fonts and part templates.

```cpp
enum class StyleState : uint32_t {
    Normal, Hover, Pressed, Selected, Checked, Focused, Disabled,
    Expanded, Dragging, Indeterminate, Invalid
};
struct StyleFill {
    enum class Kind { Inherit, None, Solid, LinearGradient,
                      RadialGradient, Bitmap, Custom };
    static StyleFill None();
    static StyleFill Solid(Color);
    static StyleFill Linear(float x1, float y1, float x2, float y2,
                            std::vector<StyleGradientStop>);
    static StyleFill Radial(float cx, float cy, float rx, float ry,
                            std::vector<StyleGradientStop>);
    static StyleFill Bitmap(std::function<ComPtr<ID2D1Bitmap>(ID2D1RenderTarget*)>,
                            D2D1_BITMAP_BRUSH_PROPERTIES, D2D1_EXTEND_MODE = D2D1_EXTEND_MODE_CLAMP);
    static StyleFill Custom(std::function<ComPtr<ID2D1Brush>(ID2D1RenderTarget*, const Rect&)>);
};
enum class StylePaintLayer { Background, Content, Overlay };
struct StylePaintContext {
    StyleQuery query;
    ID2D1RenderTarget* renderTarget;
    Rect bounds;
    StyleCorners corners;
};
enum class StyleValueOrigin { Default, Provider, Element, Part };
struct StyleCorners {
    StyleCorners(); explicit StyleCorners(float uniform);
    StyleCorners(float tl, float tr, float br, float bl);
};
using StyleValue = std::variant<Color, float, bool, Thickness,
                                FontSpec, StyleFill, StyleCorners>;

class StyleProvider {
public:
    virtual StyleSnapshot ResolveBase(const StyleQuery&, const StyleSnapshot&);
    virtual StyleSnapshot ResolveResources(const StyleQuery&) const;
    virtual StyleSnapshot ResolveState(const StyleQuery&) const;
    virtual bool PaintOverride(const StylePaintContext&, StylePaintLayer) const;
    virtual std::shared_ptr<const ControlTemplate>
        ResolveTemplate(const TemplateQuery&) const;
};
class StyleSheetProvider : public StyleProvider {
public:
    StyleRule& AddRule(std::wstring controlType = {});
    StyleRule& AddResourceRule(std::wstring controlType = {});
    void Clear();
};
void Window::SetStyleProvider(std::shared_ptr<const StyleProvider>);
void Window::ClearStyleProvider();
void Window::RefreshStyle();
void Window::SetUseAppStyleProvider(bool = true);
void Window::SetStyleCacheCapacity(size_t capacity);
size_t Window::GetStyleCacheCapacity() const;
size_t Window::GetStyleCacheSize() const;
StyleSnapshot Window::ResolveStyle(const UIElement*, std::wstring_view part,
    StyleState, const StyleSnapshot& fluentDefaults, int item = -1,
    int subItem = -1, std::wstring_view controlType = {});
std::shared_ptr<const ControlTemplate> Window::ResolveTemplate(
    const UIElement*, std::wstring_view region, StyleState,
    std::shared_ptr<const ControlTemplate> fluentDefault = nullptr,
    int item = -1, int subItem = -1,
    std::wstring_view controlType = {});
void StyleManager::SetAppProvider(std::shared_ptr<const StyleProvider>);
void StyleManager::ClearAppProvider();   void StyleManager::Invalidate();
void UIElement::AddStyleClass(const std::wstring&);
void UIElement::SetStyleValue(uint64_t, StyleValue);
void UIElement::SetStyleValueForPart(const std::wstring&, uint64_t, StyleValue);
void UIElement::ResetStyle();
StyleValueOrigin StyleSnapshot::GetOrigin(uint64_t key) const;
StyleValueOrigin UIElement::GetStyleValueOrigin(uint64_t key) const;
void UIElement::SetHitShape(HitShape::Test);
void UIElement::SetHitTestVisible(bool);
```

- **Cascade order**: the control's existing Fluent defaults → app provider → window provider → element values (`SetStyleValue`) → element part values (`SetStyleValueForPart`). A later write wins, so the built-in Fluent appearance remains the exact baseline.
- The generic StyleProvider cache key includes animation progress, backdrop type and DPI; continuous progress is not cached and settled states use a per-entry LRU (512 by default, adjustable or disabled with 0).
- **Rule order**: `AddResourceRule` runs before state rules. In the same layer, more `controlType`, `part` and class constraints become more specific, and more required state bits also become more specific. Equal specificity follows insertion order, with the later rule winning.
- `StyleTokens` covers colors, fills, fonts, borders, corners, opacity, rows, headers, indicators and scrollbars. Use `StyleFill::None()` to let the window Acrylic/Mica backdrop show through a control.
- Control types and parts are semantic names such as `Button/root`, `TextBox/root`, `ListView/row`, `ComboBox/dropdown.item`, `Menu/item` and `Tooltip/root`. Providers never receive layout internals; they receive a `StyleQuery`.
- `ControlTemplate` / `TemplateNode` replace part structure, spacing and indicator metrics. When no template is returned, the control keeps its Fluent template.
- With no provider, a window uses the default Fluent fast path and does not build rule queries. A custom provider changes paint values only and must not change animation, hit-testing, scrolling or clipping.
###block_red_start
**Pitfall**

- Do not use a provider to expand a rounded visual beyond the control rectangle. Rounded fills are inset from the control bounds and must stay inside parent/list geometry.
- State animation must not darken before it lightens. Blend directly from the current visual value to the target value; apply this to buttons, dropdown rows and caption buttons as well.
###block_red_end

- `ResolveResources/ResolveState` can return radial-gradient, bitmap or custom brushes; `PaintOverride` takes over arbitrary Direct2D drawing at `Background / Content / Overlay`. Returning `true` from `Background` replaces default background drawing without duplicate painting.
- Template `measure / arrange / paint` callbacks enter the real layout and composition paths. `StyleSnapshot` and elements separately track `Default / Provider / Element / Part` origins. Resolution caches invalidate by Provider revision, stable element identity and style revision, class, part, state, item and default-value fingerprint.
- `DrawSurface` is a standalone imperative C++ layer surface: rectangle, rounded rectangle, ellipse, line, polyline, polygon, path, text, image and custom callbacks share one state-transition and hit-test model. It is not JSON or a declarative node.
- **`Version`**: v2.0.0 introduced resource/template/state providers; v2.1.0 adds radial/bitmap/custom brushes, three-stage `PaintOverride`, template callbacks, origin tracking and caching. Control-internal Acrylic composition can be supplied through `StyleFill::Bitmap/Custom`; a provider never changes the control's clipping bounds behind its back.