#pragma once

// ZufyUIStyle.h is included by ZufyUI.h after the base value types
// (Color / Rect / Thickness / FontSpec / Backdrop) are available.
// This phase implements the resource, template and visual-state layers.
// Arbitrary Direct2D paint overrides deliberately do not exist yet.

#include <variant>
#include <unordered_map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <algorithm>
#include <deque>

namespace ZufyUI {

class UIElement;
class Window;

enum class StyleState : uint32_t {
    Normal = 0,
    Hover = 1u << 0,
    Pressed = 1u << 1,
    Selected = 1u << 2,
    Checked = 1u << 3,
    Focused = 1u << 4,
    Disabled = 1u << 5,
    Expanded = 1u << 6,
    Dragging = 1u << 7,
    Indeterminate = 1u << 8,
    Invalid = 1u << 9
};

inline StyleState operator|(StyleState a, StyleState b) {
    return static_cast<StyleState>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}
inline StyleState operator&(StyleState a, StyleState b) {
    return static_cast<StyleState>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
}
inline StyleState& operator|=(StyleState& a, StyleState b) {
    a = a | b;
    return a;
}
inline bool HasStyleState(StyleState value, StyleState bit) {
    return (static_cast<uint32_t>(value) & static_cast<uint32_t>(bit)) != 0;
}

struct StyleGradientStop {
    float offset = 0.0f;
    Color color{};
};

struct StyleFill {
    enum class Kind { Inherit, None, Solid, LinearGradient };
    Kind kind = Kind::Inherit;
    Color color{};
    float startX = 0.0f, startY = 0.0f;
    float endX = 1.0f, endY = 1.0f;
    std::vector<StyleGradientStop> stops;

    static StyleFill Inherit() { return StyleFill{}; }
    static StyleFill None() {
        StyleFill value;
        value.kind = Kind::None;
        return value;
    }
    static StyleFill Solid(Color value) {
        StyleFill fill;
        fill.kind = Kind::Solid;
        fill.color = value;
        return fill;
    }
    static StyleFill Linear(float x1, float y1, float x2, float y2,
                            std::vector<StyleGradientStop> value) {
        StyleFill fill;
        fill.kind = Kind::LinearGradient;
        fill.startX = x1;
        fill.startY = y1;
        fill.endX = x2;
        fill.endY = y2;
        fill.stops = std::move(value);
        return fill;
    }
};

struct StyleCorners {
    float topLeft = 0.0f;
    float topRight = 0.0f;
    float bottomRight = 0.0f;
    float bottomLeft = 0.0f;

    StyleCorners() = default;
    explicit StyleCorners(float uniform)
        : topLeft(uniform), topRight(uniform), bottomRight(uniform), bottomLeft(uniform) {}
    StyleCorners(float tl, float tr, float br, float bl)
        : topLeft(tl), topRight(tr), bottomRight(br), bottomLeft(bl) {}

    float Maximum() const {
        return max(max(topLeft, topRight), max(bottomRight, bottomLeft));
    }
    bool IsUniform() const {
        return topLeft == topRight && topLeft == bottomRight && topLeft == bottomLeft;
    }
};

using StyleValue = std::variant<Color, float, bool, Thickness, FontSpec, StyleFill, StyleCorners>;

inline ComPtr<ID2D1PathGeometry> CreateStyleRoundedGeometry(
    ID2D1RenderTarget* rt, const Rect& bounds, const StyleCorners& corners) {
    ComPtr<ID2D1PathGeometry> geometry;
    ComPtr<ID2D1GeometrySink> sink;
    ComPtr<ID2D1Factory> factory;
    if (!rt || bounds.width <= 0.0f || bounds.height <= 0.0f) return nullptr;
    rt->GetFactory(&factory);
    if (!factory || FAILED(factory->CreatePathGeometry(&geometry)) || !geometry) return nullptr;
    if (FAILED(geometry->Open(&sink)) || !sink) return nullptr;

    const float maxRadius = min(bounds.width, bounds.height) * 0.5f;
    const float tl = clamp(corners.topLeft, 0.0f, maxRadius);
    const float tr = clamp(corners.topRight, 0.0f, maxRadius);
    const float br = clamp(corners.bottomRight, 0.0f, maxRadius);
    const float bl = clamp(corners.bottomLeft, 0.0f, maxRadius);
    const float l = bounds.x;
    const float t = bounds.y;
    const float r = bounds.x + bounds.width;
    const float b = bounds.y + bounds.height;

    sink->BeginFigure(D2D1::Point2F(l + tl, t), D2D1_FIGURE_BEGIN_FILLED);
    sink->AddLine(D2D1::Point2F(r - tr, t));
    if (tr > 0.0f)
        sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(r, t + tr), D2D1::SizeF(tr, tr), 0.0f,
            D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
    sink->AddLine(D2D1::Point2F(r, b - br));
    if (br > 0.0f)
        sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(r - br, b), D2D1::SizeF(br, br), 0.0f,
            D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
    sink->AddLine(D2D1::Point2F(l + bl, b));
    if (bl > 0.0f)
        sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(l, b - bl), D2D1::SizeF(bl, bl), 0.0f,
            D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
    sink->AddLine(D2D1::Point2F(l, t + tl));
    if (tl > 0.0f)
        sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(l + tl, t), D2D1::SizeF(tl, tl), 0.0f,
            D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    if (FAILED(sink->Close())) return nullptr;
    return geometry;
}

inline Rect InsetRoundedStyleBounds(const Rect& bounds, const StyleCorners& corners) {
    if (corners.Maximum() <= 0.0f) return bounds;
    const float inset = min(0.5f, min(bounds.width, bounds.height) * 0.25f);
    return Rect(bounds.x + inset, bounds.y + inset,
        max(0.0f, bounds.width - inset * 2.0f),
        max(0.0f, bounds.height - inset * 2.0f));
}

inline StyleCorners ClampStyleCorners(const Rect& bounds, const StyleCorners& corners) {
    const float maxRadius = min(bounds.width, bounds.height) * 0.5f;
    return StyleCorners(
        clamp(corners.topLeft, 0.0f, maxRadius),
        clamp(corners.topRight, 0.0f, maxRadius),
        clamp(corners.bottomRight, 0.0f, maxRadius),
        clamp(corners.bottomLeft, 0.0f, maxRadius));
}

inline bool PaintStyleFill(ID2D1RenderTarget* rt, const Rect& bounds,
                           const StyleCorners& corners, const StyleFill& fill,
                           float opacity = 1.0f) {
    if (!rt || bounds.width <= 0.0f || bounds.height <= 0.0f) return false;
    if (fill.kind == StyleFill::Kind::None || fill.kind == StyleFill::Kind::Inherit) return false;
    opacity = clamp(opacity, 0.0f, 1.0f);
    const Rect paintedBounds = InsetRoundedStyleBounds(bounds, corners);
    if (paintedBounds.width <= 0.0f || paintedBounds.height <= 0.0f) return false;
    const StyleCorners paintedCorners = ClampStyleCorners(paintedBounds, corners);

    ComPtr<ID2D1Brush> brush;
    if (fill.kind == StyleFill::Kind::Solid) {
        Color color = fill.color;
        color.a *= opacity;
        ComPtr<ID2D1SolidColorBrush> solid;
        if (FAILED(rt->CreateSolidColorBrush(color.ToD2D(), &solid)) || !solid) return false;
        brush = solid;
    }
    else if (fill.kind == StyleFill::Kind::LinearGradient && fill.stops.size() >= 2) {
        std::vector<D2D1_GRADIENT_STOP> stops;
        stops.reserve(fill.stops.size());
        for (const auto& stop : fill.stops) {
            Color color = stop.color;
            color.a *= opacity;
            stops.push_back({ stop.offset, color.ToD2D() });
        }
        ComPtr<ID2D1GradientStopCollection> collection;
        if (FAILED(rt->CreateGradientStopCollection(
            stops.data(), static_cast<UINT32>(stops.size()), &collection)) || !collection) return false;
        D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES properties{};
        properties.startPoint = D2D1::Point2F(
            paintedBounds.x + paintedBounds.width * fill.startX,
            paintedBounds.y + paintedBounds.height * fill.startY);
        properties.endPoint = D2D1::Point2F(
            paintedBounds.x + paintedBounds.width * fill.endX,
            paintedBounds.y + paintedBounds.height * fill.endY);
        ComPtr<ID2D1LinearGradientBrush> gradient;
        if (FAILED(rt->CreateLinearGradientBrush(properties, collection.Get(), &gradient)) || !gradient)
            return false;
        brush = gradient;
    }
    if (!brush) return false;

    if (paintedCorners.Maximum() <= 0.0f) {
        rt->FillRectangle(paintedBounds.ToD2D(), brush.Get());
        return true;
    }
    if (paintedCorners.IsUniform()) {
        rt->FillRoundedRectangle(
            D2D1::RoundedRect(paintedBounds.ToD2D(),
                paintedCorners.topLeft, paintedCorners.topLeft),
            brush.Get());
        return true;
    }
    auto geometry = CreateStyleRoundedGeometry(rt, paintedBounds, paintedCorners);
    if (!geometry) return false;
    rt->FillGeometry(geometry.Get(), brush.Get());
    return true;
}

inline bool StrokeStyleBorder(ID2D1RenderTarget* rt, const Rect& bounds,
                              const StyleCorners& corners, Color color,
                              float width, float opacity = 1.0f) {
    if (!rt || width <= 0.0f || color.a <= 0.0f) return false;
    color.a *= clamp(opacity, 0.0f, 1.0f);
    Rect strokedBounds = bounds;
    if (corners.Maximum() > 0.0f) {
        const float inset = min(max(0.5f, width * 0.5f),
            min(bounds.width, bounds.height) * 0.25f);
        strokedBounds = Rect(bounds.x + inset, bounds.y + inset,
            max(0.0f, bounds.width - inset * 2.0f),
            max(0.0f, bounds.height - inset * 2.0f));
    }
    if (strokedBounds.width <= 0.0f || strokedBounds.height <= 0.0f) return false;
    const StyleCorners strokedCorners = ClampStyleCorners(strokedBounds, corners);
    ComPtr<ID2D1SolidColorBrush> brush;
    if (FAILED(rt->CreateSolidColorBrush(color.ToD2D(), &brush)) || !brush) return false;
    if (strokedCorners.IsUniform()) {
        rt->DrawRoundedRectangle(
            D2D1::RoundedRect(strokedBounds.ToD2D(),
                strokedCorners.topLeft, strokedCorners.topLeft),
            brush.Get(), width);
        return true;
    }
    auto geometry = CreateStyleRoundedGeometry(rt, strokedBounds, strokedCorners);
    if (!geometry) return false;
    rt->DrawGeometry(geometry.Get(), brush.Get(), width);
    return true;
}

inline Color BlendStyleColor(Color begin, Color end, float progress) {
    progress = clamp(progress, 0.0f, 1.0f);
    const float alpha = begin.a + (end.a - begin.a) * progress;
    if (alpha <= 0.0001f) return Color(0, 0, 0, 0);
    const float beginWeight = begin.a * (1.0f - progress);
    const float endWeight = end.a * progress;
    const float denominator = beginWeight + endWeight;
    if (denominator <= 0.0001f) return Color(end.r, end.g, end.b, alpha);
    return Color(
        (begin.r * beginWeight + end.r * endWeight) / denominator,
        (begin.g * beginWeight + end.g * endWeight) / denominator,
        (begin.b * beginWeight + end.b * endWeight) / denominator,
        alpha);
}

inline StyleFill BlendStyleFill(const StyleFill& begin, const StyleFill& end, float progress) {
    progress = clamp(progress, 0.0f, 1.0f);
    if (end.kind == StyleFill::Kind::Inherit) return begin;
    if (begin.kind == StyleFill::Kind::Inherit) return end;
    if (progress <= 0.0f) return begin;
    if (progress >= 1.0f) return end;

    if (begin.kind == StyleFill::Kind::None && end.kind == StyleFill::Kind::Solid) {
        Color color = end.color;
        color.a *= progress;
        return StyleFill::Solid(color);
    }
    if (begin.kind == StyleFill::Kind::Solid && end.kind == StyleFill::Kind::None) {
        Color color = begin.color;
        color.a *= 1.0f - progress;
        return StyleFill::Solid(color);
    }
    if (begin.kind == StyleFill::Kind::Solid && end.kind == StyleFill::Kind::Solid)
        return StyleFill::Solid(BlendStyleColor(begin.color, end.color, progress));

    // Gradients are sampled at the union of stop positions. This keeps state
    // transitions smooth even when the two providers use different stop lists.
    std::vector<float> offsets;
    if (begin.kind == StyleFill::Kind::LinearGradient)
        for (const auto& stop : begin.stops) offsets.push_back(stop.offset);
    if (end.kind == StyleFill::Kind::LinearGradient)
        for (const auto& stop : end.stops) offsets.push_back(stop.offset);
    if (offsets.empty()) offsets = { 0.0f, 1.0f };
    std::sort(offsets.begin(), offsets.end());
    offsets.erase(std::unique(offsets.begin(), offsets.end()), offsets.end());
    if (offsets.size() == 1) {
        offsets.insert(offsets.begin(), 0.0f);
        offsets.push_back(1.0f);
    }

    auto sample = [](const StyleFill& fill, float offset) {
        if (fill.kind == StyleFill::Kind::None) return Color(0, 0, 0, 0);
        if (fill.kind == StyleFill::Kind::Solid) return fill.color;
        if (fill.stops.empty()) return fill.color;
        if (offset <= fill.stops.front().offset) return fill.stops.front().color;
        if (offset >= fill.stops.back().offset) return fill.stops.back().color;
        for (size_t i = 1; i < fill.stops.size(); ++i) {
            if (offset > fill.stops[i].offset) continue;
            const auto& a = fill.stops[i - 1];
            const auto& b = fill.stops[i];
            const float span = b.offset - a.offset;
            const float t = span > 0.0001f ? (offset - a.offset) / span : 0.0f;
            return BlendStyleColor(a.color, b.color, t);
        }
        return fill.stops.back().color;
    };

    StyleFill result;
    result.kind = StyleFill::Kind::LinearGradient;
    const bool beginGradient = begin.kind == StyleFill::Kind::LinearGradient;
    const bool endGradient = end.kind == StyleFill::Kind::LinearGradient;
    result.startX = beginGradient && endGradient ? begin.startX + (end.startX - begin.startX) * progress : 0.0f;
    result.startY = beginGradient && endGradient ? begin.startY + (end.startY - begin.startY) * progress : 0.0f;
    result.endX = beginGradient && endGradient ? begin.endX + (end.endX - begin.endX) * progress : 1.0f;
    result.endY = beginGradient && endGradient ? begin.endY + (end.endY - begin.endY) * progress : 0.0f;
    result.stops.reserve(offsets.size());
    for (float offset : offsets) {
        result.stops.push_back({
            offset,
            BlendStyleColor(sample(begin, offset), sample(end, offset), progress)
        });
    }
    return result;
}

inline constexpr uint64_t StyleKey(std::string_view name) {
    uint64_t hash = 1469598103934665603ull;
    for (unsigned char c : name) {
        hash ^= static_cast<uint64_t>(c);
        hash *= 1099511628211ull;
    }
    return hash;
}

namespace StyleTokens {
    // Resource layer.
    inline constexpr uint64_t BackgroundFill = StyleKey("Background.Fill");
    inline constexpr uint64_t BackgroundFillHover = StyleKey("Background.Fill.Hover");
    inline constexpr uint64_t BackgroundFillPressed = StyleKey("Background.Fill.Pressed");
    inline constexpr uint64_t BackgroundFillSelected = StyleKey("Background.Fill.Selected");
    inline constexpr uint64_t BackgroundFillDisabled = StyleKey("Background.Fill.Disabled");
    inline constexpr uint64_t BackgroundFillFocus = StyleKey("Background.Fill.Focus");
    inline constexpr uint64_t TrackFill = StyleKey("Track.Fill");
    inline constexpr uint64_t FillFill = StyleKey("Fill.Fill");
    inline constexpr uint64_t ThumbFill = StyleKey("Thumb.Fill");
    inline constexpr uint64_t ThumbFillHover = StyleKey("Thumb.Fill.Hover");
    inline constexpr uint64_t CheckFill = StyleKey("Check.Fill");
    inline constexpr uint64_t CheckMarkColor = StyleKey("Check.Mark.Color");
    inline constexpr uint64_t BorderColor = StyleKey("Border.Color");
    inline constexpr uint64_t BorderColorHover = StyleKey("Border.Color.Hover");
    inline constexpr uint64_t BorderColorFocus = StyleKey("Border.Color.Focus");
    inline constexpr uint64_t BorderWidth = StyleKey("Border.Width");
    inline constexpr uint64_t CornerRadius = StyleKey("Corner.Radius");
    inline constexpr uint64_t Padding = StyleKey("Padding");
    inline constexpr uint64_t TextColor = StyleKey("Text.Color");
    inline constexpr uint64_t TextColorHover = StyleKey("Text.Color.Hover");
    inline constexpr uint64_t TextColorSecondary = StyleKey("Text.Color.Secondary");
    inline constexpr uint64_t TextColorSelected = StyleKey("Text.Color.Selected");
    inline constexpr uint64_t TextColorDisabled = StyleKey("Text.Color.Disabled");
    inline constexpr uint64_t Font = StyleKey("Font");
    inline constexpr uint64_t Opacity = StyleKey("Opacity");
    inline constexpr uint64_t SurfaceOpacity = StyleKey("Surface.Opacity");
    inline constexpr uint64_t ShadowColor = StyleKey("Shadow.Color");
    inline constexpr uint64_t ShadowBlur = StyleKey("Shadow.Blur");
    inline constexpr uint64_t IndicatorFill = StyleKey("Indicator.Fill");
    inline constexpr uint64_t HeaderBackgroundFill = StyleKey("Header.Background.Fill");
    inline constexpr uint64_t RowBackgroundFill = StyleKey("Row.Background.Fill");
    inline constexpr uint64_t RowAlternateFill = StyleKey("Row.Background.Fill.Alternate");
    inline constexpr uint64_t RowHoverFill = StyleKey("Row.Background.Fill.Hover");
    inline constexpr uint64_t RowSelectedFill = StyleKey("Row.Background.Fill.Selected");
    inline constexpr uint64_t RowSelectedTextColor = StyleKey("Row.Text.Color.Selected");
    inline constexpr uint64_t GridLineColor = StyleKey("Grid.Line.Color");
    inline constexpr uint64_t GridLineWidth = StyleKey("Grid.Line.Width");
    inline constexpr uint64_t AxisColor = StyleKey("Axis.Color");
    inline constexpr uint64_t ChartLabelColor = StyleKey("Chart.Label.Color");
    inline constexpr uint64_t ChartValueColor = StyleKey("Chart.Value.Color");
    inline constexpr uint64_t ReferenceLineColor = StyleKey("Reference.Line.Color");
    inline constexpr uint64_t ReferenceLineColorSecondary = StyleKey("Reference.Line.Color.Secondary");
    inline constexpr uint64_t CaretColor = StyleKey("Caret.Color");
    inline constexpr uint64_t ErrorColor = StyleKey("Error.Color");
    inline constexpr uint64_t BackgroundFillInvalid = StyleKey("Background.Fill.Invalid");
    inline constexpr uint64_t ScrollTrackFill = StyleKey("Scroll.Track.Fill");
    inline constexpr uint64_t ScrollThumbFill = StyleKey("Scroll.Thumb.Fill");
    inline constexpr uint64_t ScrollThumbFillHover = StyleKey("Scroll.Thumb.Fill.Hover");

    // Template metrics.
    inline constexpr uint64_t ItemHeight = StyleKey("Item.Height");
    inline constexpr uint64_t ItemSpacing = StyleKey("Item.Spacing");
    inline constexpr uint64_t HeaderHeight = StyleKey("Header.Height");
    inline constexpr uint64_t IndicatorWidth = StyleKey("Indicator.Width");
    inline constexpr uint64_t IndicatorHeight = StyleKey("Indicator.Height");

    // Visual-state layer.
    inline constexpr uint64_t HoverDuration = StyleKey("Animation.Hover.Duration");
    inline constexpr uint64_t PressDuration = StyleKey("Animation.Press.Duration");
    inline constexpr uint64_t ExpandDuration = StyleKey("Animation.Expand.Duration");
}

struct StyleSnapshot {
    std::unordered_map<uint64_t, StyleValue> values;
    std::wstring name;
    uint64_t revision = 0;

    void Merge(const StyleSnapshot& other) {
        for (const auto& [key, value] : other.values) values[key] = value;
        if (!other.name.empty()) name = other.name;
        revision = max(revision, other.revision);
    }

    template<typename T>
    const T* Find(uint64_t key) const {
        auto it = values.find(key);
        if (it == values.end()) return nullptr;
        return std::get_if<T>(&it->second);
    }

    Color GetColor(uint64_t key, Color fallback) const {
        if (const Color* value = Find<Color>(key)) return *value;
        return fallback;
    }
    float GetFloat(uint64_t key, float fallback) const {
        if (const float* value = Find<float>(key)) return *value;
        return fallback;
    }
    bool GetBool(uint64_t key, bool fallback) const {
        if (const bool* value = Find<bool>(key)) return *value;
        return fallback;
    }
    Thickness GetThickness(uint64_t key, Thickness fallback) const {
        if (const Thickness* value = Find<Thickness>(key)) return *value;
        return fallback;
    }
    FontSpec GetFont(uint64_t key, FontSpec fallback) const {
        if (const FontSpec* value = Find<FontSpec>(key)) return *value;
        return fallback;
    }
    StyleFill GetFill(uint64_t key, StyleFill fallback) const {
        if (const StyleFill* value = Find<StyleFill>(key)) return *value;
        return fallback;
    }
    StyleCorners GetCorners(uint64_t key, StyleCorners fallback) const {
        if (const StyleCorners* value = Find<StyleCorners>(key)) return *value;
        return fallback;
    }
};

inline StyleFill GetStyleFillOrSolid(const StyleSnapshot& style, uint64_t key,
                                     Color fallback) {
    if (const StyleFill* fill = style.Find<StyleFill>(key)) return *fill;
    if (const Color* color = style.Find<Color>(key)) return StyleFill::Solid(*color);
    return StyleFill::Solid(fallback);
}

struct StyleQuery {
    const Window* window = nullptr;
    const UIElement* element = nullptr;
    std::wstring_view controlType;
    std::wstring_view part;
    std::vector<std::wstring_view> classes;
    StyleState state = StyleState::Normal;
    float stateProgress = 0.0f;
    int itemIndex = -1;
    int subItemIndex = -1;
    bool dark = false;
    Backdrop backdrop = Backdrop::None;
    float dpi = 96.0f;
    const StyleSnapshot* parent = nullptr;
};

enum class TemplateNodeKind {
    Panel,
    Text,
    Icon,
    Indicator,
    CheckMark,
    Separator,
    Custom
};

enum class TemplateLayoutKind {
    Overlay,
    Horizontal,
    Vertical
};

struct TemplateNode {
    std::wstring id;
    std::wstring stylePart;
    TemplateNodeKind kind = TemplateNodeKind::Panel;
    TemplateLayoutKind layout = TemplateLayoutKind::Overlay;
    Thickness margin{};
    float width = 0.0f;
    float height = 0.0f;
    float weight = 0.0f;
    std::vector<TemplateNode> children;

    const TemplateNode* Find(std::wstring_view wantedId) const {
        if (id == wantedId) return this;
        for (const auto& child : children) {
            if (const TemplateNode* found = child.Find(wantedId)) return found;
        }
        return nullptr;
    }

    const TemplateNode* FindByPart(std::wstring_view wantedPart) const {
        if (stylePart == wantedPart) return this;
        for (const auto& child : children) {
            if (const TemplateNode* found = child.FindByPart(wantedPart)) return found;
        }
        return nullptr;
    }
};

struct ControlTemplate {
    std::wstring name;
    TemplateNode root;
};

struct TemplateQuery {
    const Window* window = nullptr;
    const UIElement* element = nullptr;
    std::wstring_view controlType;
    std::wstring_view region;
    std::vector<std::wstring_view> classes;
    StyleState state = StyleState::Normal;
    int itemIndex = -1;
    int subItemIndex = -1;
};

class StyleProvider {
public:
    virtual ~StyleProvider() = default;

    // Base providers return a complete baseline. The built-in Fluent provider
    // returns the defaults supplied by the existing control paint code.
    virtual StyleSnapshot ResolveBase(const StyleQuery&,
                                      const StyleSnapshot& fluentDefaults) const {
        return fluentDefaults;
    }

    // Resource rules run before state rules.
    virtual StyleSnapshot ResolveResources(const StyleQuery&) const {
        return StyleSnapshot{};
    }
    virtual StyleSnapshot ResolveState(const StyleQuery&) const {
        return StyleSnapshot{};
    }

    // Higher-priority providers may replace a template. Returning nullptr keeps
    // the next template in the cascade.
    virtual std::shared_ptr<const ControlTemplate> ResolveTemplate(const TemplateQuery&) const {
        return nullptr;
    }

    virtual std::wstring Name() const { return L"CustomStyleProvider"; }
};

using ThemeProvider = StyleProvider;

class FluentStyleProvider final : public StyleProvider {
public:
    std::wstring Name() const override { return L"ZufyUI.Fluent"; }
};

inline std::shared_ptr<const StyleProvider> BuiltinFluentStyleProvider() {
    static const auto provider = std::make_shared<FluentStyleProvider>();
    return provider;
}

struct StyleRule {
    std::wstring controlType;
    std::wstring part;
    std::vector<std::wstring> classes;
    StyleState requiredState = StyleState::Normal;
    bool resourceRule = false;
    StyleSnapshot values;
    std::shared_ptr<const ControlTemplate> controlTemplate;
    std::wstring templateRegion;

    StyleRule& Set(uint64_t key, StyleValue value) {
        values.values[key] = std::move(value);
        return *this;
    }
    StyleRule& SetColor(uint64_t key, Color value) { return Set(key, value); }
    StyleRule& SetFloat(uint64_t key, float value) { return Set(key, value); }
    StyleRule& SetBool(uint64_t key, bool value) { return Set(key, value); }
    StyleRule& SetFill(uint64_t key, StyleFill value) { return Set(key, value); }
    StyleRule& SetCorners(uint64_t key, StyleCorners value) { return Set(key, value); }
    StyleRule& SetFont(uint64_t key, FontSpec value) { return Set(key, value); }
    StyleRule& SetTemplate(std::wstring region,
                           std::shared_ptr<const ControlTemplate> value) {
        templateRegion = std::move(region);
        controlTemplate = std::move(value);
        return *this;
    }

    bool Matches(std::wstring_view actualType, std::wstring_view actualPart,
                 const std::vector<std::wstring_view>& actualClasses,
                 StyleState state) const {
        if (!controlType.empty() && controlType != actualType) return false;
        if (!part.empty() && part != actualPart) return false;
        for (const auto& required : classes) {
            bool found = false;
            for (const auto actual : actualClasses) {
                if (actual == required) {
                    found = true;
                    break;
                }
            }
            if (!found) return false;
        }
        const uint32_t requiredBits = static_cast<uint32_t>(requiredState);
        const uint32_t actualBits = static_cast<uint32_t>(state);
        return (actualBits & requiredBits) == requiredBits;
    }

    int Specificity() const {
        int score = controlType.empty() ? 0 : 100;
        score += part.empty() ? 0 : 50;
        score += static_cast<int>(classes.size()) * 20;
        uint32_t bits = static_cast<uint32_t>(requiredState);
        int stateCount = 0;
        while (bits) {
            stateCount += static_cast<int>(bits & 1u);
            bits >>= 1;
        }
        score += stateCount * 20;
        return score;
    }
};

class StyleSheetProvider : public StyleProvider {
public:
    StyleRule& AddRule() {
        rules_.push_back(StyleRule{});
        return rules_.back();
    }
    StyleRule& AddResourceRule() {
        auto& rule = AddRule();
        rule.resourceRule = true;
        return rule;
    }
    StyleRule& AddRule(std::wstring controlType) {
        auto& rule = AddRule();
        rule.controlType = std::move(controlType);
        return rule;
    }
    StyleRule& AddResourceRule(std::wstring controlType) {
        auto& rule = AddResourceRule();
        rule.controlType = std::move(controlType);
        return rule;
    }
    void Clear() { rules_.clear(); }

    StyleSnapshot ResolveResources(const StyleQuery& query) const override {
        return ResolveRules(query, true);
    }
    StyleSnapshot ResolveState(const StyleQuery& query) const override {
        return ResolveRules(query, false);
    }
    std::shared_ptr<const ControlTemplate> ResolveTemplate(const TemplateQuery& query) const override {
        std::vector<const StyleRule*> matches;
        for (const auto& rule : rules_) {
            if (!rule.controlTemplate || !rule.templateRegion.empty() &&
                rule.templateRegion != query.region) continue;
            if (rule.Matches(query.controlType, query.region, query.classes, query.state))
                matches.push_back(&rule);
        }
        std::stable_sort(matches.begin(), matches.end(), [](const StyleRule* a, const StyleRule* b) {
            return a->Specificity() < b->Specificity();
        });
        return matches.empty() ? nullptr : matches.back()->controlTemplate;
    }
    std::wstring Name() const override { return L"StyleSheetProvider"; }

private:
    StyleSnapshot ResolveRules(const StyleQuery& query, bool resources) const {
        StyleSnapshot out;
        out.name = Name();
        std::vector<const StyleRule*> matches;
        for (const auto& rule : rules_) {
            if (rule.resourceRule != resources) continue;
            if (rule.Matches(query.controlType, query.part, query.classes, query.state))
                matches.push_back(&rule);
        }
        std::stable_sort(matches.begin(), matches.end(), [](const StyleRule* a, const StyleRule* b) {
            return a->Specificity() < b->Specificity();
        });
        for (const StyleRule* rule : matches) out.Merge(rule->values);
        return out;
    }

    std::deque<StyleRule> rules_;
};

class StyleManager {
public:
    static void SetAppProvider(std::shared_ptr<const StyleProvider> provider) {
        {
            std::lock_guard<std::mutex> lock(Mutex());
            Provider() = std::move(provider);
            RevisionValue().fetch_add(1, std::memory_order_acq_rel);
        }
        UIZSignals::StyleChanged.Fire(nullptr);
    }
    static void ClearAppProvider() { SetAppProvider(nullptr); }
    static std::shared_ptr<const StyleProvider> AppProvider() {
        std::lock_guard<std::mutex> lock(Mutex());
        return Provider();
    }
    static uint64_t Revision() {
        return RevisionValue().load(std::memory_order_acquire);
    }
    static void Invalidate() {
        RevisionValue().fetch_add(1, std::memory_order_acq_rel);
        UIZSignals::StyleChanged.Fire(nullptr);
    }

private:
    static std::mutex& Mutex() {
        static std::mutex value;
        return value;
    }
    static std::shared_ptr<const StyleProvider>& Provider() {
        static std::shared_ptr<const StyleProvider> value;
        return value;
    }
    static std::atomic<uint64_t>& RevisionValue() {
        static std::atomic<uint64_t> value{ 1 };
        return value;
    }
};

} // namespace ZufyUI
