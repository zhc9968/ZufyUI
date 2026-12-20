###block_green_start
**推荐**

- 先从默认 Fluent 快路径开始，只覆盖需要的 token；复杂视觉再上渐变、位图、Custom Brush 或 PaintOverride。
###block_green_end

###block_orange_start
**警告**

- 级联顺序是默认值 → 应用 Provider → 窗口 Provider → 元素值 → part 值；规则越具体优先，同具体度后加覆盖。
###block_orange_end

###block_red_start
**错误**

- Provider 不能外扩圆角边界、改裁剪边界、改命中/布局，也不能做成“先变亮再变暗”的状态动画。
###block_red_end

> 主题不是重写控件，而是把“已经存在的绘制逻辑”接到可替换的视觉值上。动画、命中、布局、滚动和裁剪仍由控件自己负责；Provider 只决定颜色、填充、圆角、边框、字体和 part 模板。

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

- **级联顺序**：控件原有 Fluent 默认值 → 应用 Provider → 窗口 Provider → 元素值（`SetStyleValue`）→ 元素 part 值（`SetStyleValueForPart`）。后写入者覆盖前写入者；这保证默认 Fluent 始终可原样返回。
- StyleProvider 通用缓存键包含动画进度、背景类型与 DPI；连续动画进度不缓存，静止态进入逐项 LRU（默认 512，可设 0 禁用或调整容量）。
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

- `ResolveResources/ResolveState` 可返回径向渐变、位图或自定义 Brush；`PaintOverride` 在 `Background / Content / Overlay` 三个阶段接管任意 Direct2D 绘制。`Background` 返回 `true` 时完全接管背景，默认控件绘制不会重复。
- 模板的 `measure / arrange / paint` 回调进入实际布局/绘制路径；`StyleSnapshot` 与元素分别记录 `Default / Provider / Element / Part` 来源。解析缓存按 Provider revision、元素稳定身份与样式 revision、class、part、state、item 和默认值指纹失效。
- `DrawSurface` 是独立于 Provider 的纯 C++ 图层表面：矩形、圆角矩形、椭圆、线、折线、多边形、路径、文本、图片和自定义回调共用 state 过渡与命中模型；它不是 JSON 或声明式节点。
- **`版本`**：`v2.0.0` 引入三层 Provider；`v2.1.0` 增加径向/位图/自定义 Brush、三阶段 `PaintOverride`、模板回调、来源追踪与缓存。控件内部 Acrylic 合成可通过 `StyleFill::Bitmap/Custom` 接管，Provider 不修改控件裁剪边界。