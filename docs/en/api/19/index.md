> A theme does not rewrite a control. It connects the control's existing paint logic to replaceable visual values. Animation, hit-testing, layout, scrolling and clipping remain the control's responsibility; the provider decides colors, fills, corners, borders, fonts and part templates.

```cpp
enum class StyleState : uint32_t {
    Normal, Hover, Pressed, Selected, Checked, Focused, Disabled,
    Expanded, Dragging, Indeterminate, Invalid
};
struct StyleFill {
    enum class Kind { Inherit, None, Solid, LinearGradient };
    static StyleFill None();
    static StyleFill Solid(Color);
    static StyleFill Linear(float x1, float y1, float x2, float y2,
                            std::vector<StyleGradientStop>);
};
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
```

- **Cascade order**: the control's existing Fluent defaults → app provider → window provider → element values (`SetStyleValue`) → element part values (`SetStyleValueForPart`). A later write wins, so the built-in Fluent appearance remains the exact baseline.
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

- **`Version`**: the three-layer provider system was introduced in `v2.0.0`. This phase does not expose arbitrary Direct2D `PaintOverride`, background images or per-control Acrylic composition; those belong to a later paint-plugin layer.