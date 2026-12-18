> 主题不是重写控件，而是把“已经存在的绘制逻辑”接到可替换的视觉值上。动画、命中、布局、滚动和裁剪仍由控件自己负责；Provider 只决定颜色、填充、圆角、边框、字体和 part 模板。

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

- **级联顺序**：控件原有 Fluent 默认值 → 应用 Provider → 窗口 Provider → 元素值（`SetStyleValue`）→ 元素 part 值（`SetStyleValueForPart`）。后写入者覆盖前写入者；这保证默认 Fluent 始终可原样返回。
- **规则顺序**：`AddResourceRule` 先于状态规则；同一层中 `controlType`、`part`、class 越多越具体，状态位越多越具体，相同具体度按添加顺序后者覆盖前者。
- `StyleTokens` 提供颜色、填充、字体、边框、圆角、透明度、行/表头/指示器/滚动条等 token。`StyleFill::None()` 可用于让控件透出窗口的 Acrylic/Mica 背景。
- 控件类型和 part 是语义名，例如 `Button/root`、`TextBox/root`、`ListView/row`、`ComboBox/dropdown.item`、`Menu/item`、`Tooltip/root`。Provider 不知道控件内部指针或布局，只接收 `StyleQuery`。
- `ControlTemplate` / `TemplateNode` 负责可替换的 part 结构、间距和指示器尺寸；未提供模板时沿用控件 Fluent 模板。
- 没有 Provider 时窗口走默认 Fluent 快路径，不构造规则查询；自定义 Provider 的视觉效果只改变绘制值，不应修改动画、命中、滚动或裁剪逻辑。
###block_red_start
**易错**

- 不要用 Provider 覆盖圆角的几何边界；圆角填充会向控件矩形内部收，禁止扩大到父容器或下拉框外面。
- 动画禁止“先变暗再变亮”。状态过渡应从当前视觉值直接混合到目标值；按钮、下拉项、标题栏按钮也应遵守。
###block_red_end

- **`版本`**：`v2.0.0` 引入三层 Provider；当前阶段不包含任意 Direct2D `PaintOverride`、背景图片和控件内部 Acrylic 合成，这些属于后续绘制插件层。