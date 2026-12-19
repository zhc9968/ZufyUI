#pragma once
#include "ZufyUI/controls/BasicControls.h"
#include "ZufyUI/platform/Input.h"
#include <array>

namespace ZufyUI {
enum class VisualState { Normal, Hover, Pressed, Selected, Disabled };

// Imperative multi-layer drawing surface. Shapes are ordinary C++ data plus
// custom Direct2D callbacks; there is no JSON UI, expression language, or binding.
class DrawSurface : public UIElement {
public:
    struct PointF { float x = 0.0f, y = 0.0f; };
    struct Layer {
        enum class Kind { Rectangle, RoundedRectangle, Ellipse, Line, Polyline, Polygon, Path, Text, Image, Custom };
        uint64_t id = 0;
        Kind kind = Kind::Rectangle;
        Rect bounds;
        float radius = 0.0f;
        std::array<StyleFill, 5> fills{
            StyleFill::None(), StyleFill::None(), StyleFill::None(),
            StyleFill::None(), StyleFill::None() };
        std::optional<Color> stroke;
        float strokeWidth = 1.0f;
        std::vector<PointF> points;
        D2D1_POINT_2F lineStart{}, lineEnd{};
        std::function<ComPtr<ID2D1PathGeometry>(ID2D1RenderTarget*)> pathFactory;
        std::wstring text;
        FontSpec font;
        Color textColor = Color(1.0f, 1.0f, 1.0f, 1.0f);
        std::shared_ptr<Image> image;
        std::function<void(ID2D1RenderTarget*, const Rect&)> custom;
        HitShape::Test hitShape;
        bool interactive = true;
        bool visible = true;
        bool clipToBounds = false;
        VisualState transitionFrom = VisualState::Normal;
        VisualState transitionTo = VisualState::Normal;
        float transitionProgress = 1.0f;
    };
private:
    std::vector<Layer> layers_;
    uint64_t nextId_ = 1;
    uint64_t hovered_ = 0, pressed_ = 0, selected_ = 0;
    VisualState state_ = VisualState::Normal, previousState_ = VisualState::Normal;
    float transition_ = 1.0f, transitionDuration_ = 0.14f;
    std::shared_ptr<InputLayers> inputLayers_;

    static void TransitionLayer(Layer& layer, VisualState target, float duration) {
        if (layer.transitionTo == target && layer.transitionProgress >= 1.0f) return;
        layer.transitionFrom = layer.transitionProgress >= 0.5f
            ? layer.transitionTo : layer.transitionFrom;
        layer.transitionTo = target;
        layer.transitionProgress = duration > 0.0f ? 0.0f : 1.0f;
    }

    Layer* Find(uint64_t id) {
        auto it = std::find_if(layers_.begin(), layers_.end(),
            [id](const Layer& layer) { return layer.id == id; });
        return it == layers_.end() ? nullptr : &*it;
    }
    const Layer* Find(uint64_t id) const {
        auto it = std::find_if(layers_.begin(), layers_.end(),
            [id](const Layer& layer) { return layer.id == id; });
        return it == layers_.end() ? nullptr : &*it;
    }
    static size_t StateIndex(VisualState state) {
        return (size_t)clamp((int)state, 0, 4);
    }
    static StyleFill EffectiveFill(const Layer& layer, VisualState state) {
        const size_t index = StateIndex(state);
        if (layer.fills[index].kind != StyleFill::Kind::Inherit &&
            layer.fills[index].kind != StyleFill::Kind::None)
            return layer.fills[index];
        if (state == VisualState::Selected && layer.fills[1].kind != StyleFill::Kind::Inherit)
            return layer.fills[1];
        if (state == VisualState::Pressed && layer.fills[1].kind != StyleFill::Kind::Inherit)
            return layer.fills[1];
        return layer.fills[0];
    }
    bool GeometryHit(const Layer& layer, float x, float y) const {
        const Rect& r = layer.bounds;
        if (r.width <= 0.0f || r.height <= 0.0f || !r.Contains(x, y)) return false;
        if (layer.hitShape)
            return layer.hitShape(x - r.x, y - r.y, r.width, r.height);
        switch (layer.kind) {
        case Layer::Kind::Ellipse:
            return HitShape::Ellipse()(x - r.x, y - r.y, r.width, r.height);
        case Layer::Kind::RoundedRectangle:
            return HitShape::Rounded(layer.radius)(x - r.x, y - r.y, r.width, r.height);
        case Layer::Kind::Polygon: {
            std::vector<D2D1_POINT_2F> points;
            points.reserve(layer.points.size());
            for (const auto& point : layer.points)
                points.push_back(D2D1::Point2F(r.x + point.x, r.y + point.y));
            return HitShape::Polygon(std::move(points))(x, y, r.width, r.height);
        }
        default:
            return true;
        }
    }
    uint64_t Hit(float x, float y) const {
        if (!IsEffectivelyEnabled() || !visible_) return 0;
        const float localX = x - arrangedRect_.x;
        const float localY = y - arrangedRect_.y;
        for (auto it = layers_.rbegin(); it != layers_.rend(); ++it)
            if (it->visible && it->interactive && GeometryHit(*it, localX, localY)) return it->id;
        return 0;
    }
    static ComPtr<ID2D1PathGeometry> PolygonGeometry(
        ID2D1RenderTarget* rt, const Rect& bounds, const std::vector<PointF>& input) {
        if (!rt || input.size() < 2) return {};
        ComPtr<ID2D1Factory> factory;
        rt->GetFactory(&factory);
        ComPtr<ID2D1PathGeometry> path;
        ComPtr<ID2D1GeometrySink> sink;
        if (!factory || FAILED(factory->CreatePathGeometry(&path)) ||
            FAILED(path->Open(&sink)))
            return {};
        sink->BeginFigure(D2D1::Point2F(bounds.x + input[0].x, bounds.y + input[0].y),
            D2D1_FIGURE_BEGIN_FILLED);
        for (size_t i = 1; i < input.size(); ++i)
            sink->AddLine(D2D1::Point2F(bounds.x + input[i].x, bounds.y + input[i].y));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        if (FAILED(sink->Close())) return {};
        return path;
    }
    void DrawGeometryFill(ID2D1RenderTarget* rt, ID2D1Geometry* geometry,
                          const Rect& bounds, const StyleFill& fill,
                          float translateX = 0.0f, float translateY = 0.0f) {
        if (!geometry || fill.kind == StyleFill::Kind::None) return;
        D2D1_LAYER_PARAMETERS parameters = D2D1::LayerParameters(
            D2D1::InfiniteRect(), geometry, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
            D2D1::Matrix3x2F::Translation(translateX, translateY));
        rt->PushLayer(&parameters, nullptr);
        PaintStyleFill(rt, bounds, StyleCorners(0.0f), fill, 1.0f);
        rt->PopLayer();
    }
    void AppendLayer(Layer layer) {
        layer.id = nextId_++;
        layers_.push_back(std::move(layer));
        InvalidateLayout();
        RequestRepaint();
    }
public:
    ZSignal<uint64_t> LayerClicked;
    ZSignal<VisualState> VisualStateChanged;
    ZSignal<InputLayers::Result> InputRouted;

    DrawSurface() {
        fillsVisualState();
        width_ = 240.0f;
        height_ = 120.0f;
    }
    void fillsVisualState() { SetUseCache(false); }
    void SetInputLayers(std::shared_ptr<InputLayers> layers) {
        if (inputLayers_ == layers) return;
        if (inputLayers_) inputLayers_->Cancel();
        inputLayers_ = std::move(layers);
        pressed_ = 0;
        RequestRepaint();
    }
    std::shared_ptr<InputLayers> GetInputLayers() const { return inputLayers_; }

    uint64_t AddRectangle(const Rect& bounds, StyleFill fill) {
        Layer layer;
        layer.kind = Layer::Kind::Rectangle;
        layer.bounds = bounds;
        layer.fills[0] = std::move(fill);
        const uint64_t id = nextId_;
        AppendLayer(std::move(layer));
        return id;
    }
    uint64_t AddRoundedRectangle(const Rect& bounds, float radius, StyleFill fill) {
        Layer layer;
        layer.kind = Layer::Kind::RoundedRectangle;
        layer.bounds = bounds;
        layer.radius = max(0.0f, radius);
        layer.fills[0] = std::move(fill);
        const uint64_t id = nextId_;
        AppendLayer(std::move(layer));
        return id;
    }
    uint64_t AddEllipse(const Rect& bounds, StyleFill fill) {
        Layer layer;
        layer.kind = Layer::Kind::Ellipse;
        layer.bounds = bounds;
        layer.fills[0] = std::move(fill);
        const uint64_t id = nextId_;
        AppendLayer(std::move(layer));
        return id;
    }
    uint64_t AddLine(D2D1_POINT_2F from, D2D1_POINT_2F to, Color color, float width = 1.0f) {
        Layer layer;
        layer.kind = Layer::Kind::Line;
        layer.lineStart = from;
        layer.lineEnd = to;
        layer.stroke = color;
        layer.strokeWidth = max(0.25f, width);
        layer.bounds = Rect(min(from.x, to.x) - width, min(from.y, to.y) - width,
            fabs(to.x - from.x) + width * 2.0f, fabs(to.y - from.y) + width * 2.0f);
        layer.interactive = false;
        const uint64_t id = nextId_;
        AppendLayer(std::move(layer));
        return id;
    }
    uint64_t AddPolyline(std::vector<PointF> points, Color stroke, float width = 1.0f) {
        Layer layer;
        layer.kind = Layer::Kind::Polyline;
        layer.points = std::move(points);
        layer.stroke = stroke;
        layer.strokeWidth = max(0.25f, width);
        float left = FLT_MAX, top = FLT_MAX, right = -FLT_MAX, bottom = -FLT_MAX;
        for (const auto& p : layer.points) {
            left = min(left, p.x); top = min(top, p.y);
            right = max(right, p.x); bottom = max(bottom, p.y);
        }
        layer.bounds = Rect(left, top, max(1.0f, right - left), max(1.0f, bottom - top));
        layer.interactive = false;
        const uint64_t id = nextId_;
        AppendLayer(std::move(layer));
        return id;
    }
    uint64_t AddPolygon(const Rect& bounds, std::vector<PointF> points, StyleFill fill) {
        Layer layer;
        layer.kind = Layer::Kind::Polygon;
        layer.bounds = bounds;
        layer.points = std::move(points);
        layer.fills[0] = std::move(fill);
        const uint64_t id = nextId_;
        AppendLayer(std::move(layer));
        return id;
    }
    uint64_t AddPath(const Rect& bounds,
                     std::function<ComPtr<ID2D1PathGeometry>(ID2D1RenderTarget*)> factory,
                     StyleFill fill) {
        Layer layer;
        layer.kind = Layer::Kind::Path;
        layer.bounds = bounds;
        layer.pathFactory = std::move(factory);
        layer.fills[0] = std::move(fill);
        layer.interactive = false;
        const uint64_t id = nextId_;
        AppendLayer(std::move(layer));
        return id;
    }
    uint64_t AddText(const Rect& bounds, std::wstring text, FontSpec font, Color color) {
        Layer layer;
        layer.kind = Layer::Kind::Text;
        layer.bounds = bounds;
        layer.text = std::move(text);
        layer.font = font.familyName.empty() ? GetEffectiveFontSpec() : std::move(font);
        layer.textColor = color;
        layer.interactive = false;
        const uint64_t id = nextId_;
        AppendLayer(std::move(layer));
        return id;
    }
    uint64_t AddImage(const Rect& bounds, std::shared_ptr<Image> image) {
        Layer layer;
        layer.kind = Layer::Kind::Image;
        layer.bounds = bounds;
        layer.image = std::move(image);
        layer.interactive = false;
        const uint64_t id = nextId_;
        AppendLayer(std::move(layer));
        return id;
    }
    uint64_t AddCustom(const Rect& bounds,
                       std::function<void(ID2D1RenderTarget*, const Rect&)> draw) {
        Layer layer;
        layer.kind = Layer::Kind::Custom;
        layer.bounds = bounds;
        layer.custom = std::move(draw);
        layer.interactive = false;
        const uint64_t id = nextId_;
        AppendLayer(std::move(layer));
        return id;
    }
    bool SetLayerFill(uint64_t id, VisualState state, StyleFill fill) {
        Layer* layer = Find(id);
        if (!layer) return false;
        layer->fills[StateIndex(state)] = std::move(fill);
        RequestRepaint();
        return true;
    }
    bool SetLayerStroke(uint64_t id, Color color, float width = 1.0f) {
        Layer* layer = Find(id);
        if (!layer) return false;
        layer->stroke = color;
        layer->strokeWidth = max(0.25f, width);
        RequestRepaint();
        return true;
    }
    bool SetLayerVisible(uint64_t id, bool visible) {
        Layer* layer = Find(id);
        if (!layer) return false;
        layer->visible = visible;
        RequestRepaint();
        return true;
    }
    bool SetLayerInteractive(uint64_t id, bool interactive) {
        Layer* layer = Find(id);
        if (!layer) return false;
        layer->interactive = interactive;
        return true;
    }
    bool SetLayerHitShape(uint64_t id, HitShape::Test test) {
        Layer* layer = Find(id);
        if (!layer) return false;
        layer->hitShape = std::move(test);
        return true;
    }
    bool RemoveLayer(uint64_t id) {
        auto it = std::find_if(layers_.begin(), layers_.end(),
            [id](const Layer& layer) { return layer.id == id; });
        if (it == layers_.end()) return false;
        layers_.erase(it);
        if (hovered_ == id) hovered_ = 0;
        if (pressed_ == id) pressed_ = 0;
        if (selected_ == id) selected_ = 0;
        RequestRepaint();
        return true;
    }
    void ClearLayers() {
        layers_.clear();
        hovered_ = pressed_ = selected_ = 0;
        RequestRepaint();
    }
    size_t LayerCount() const { return layers_.size(); }
    uint64_t HoveredLayer() const { return hovered_; }
    uint64_t PressedLayer() const { return pressed_; }
    uint64_t SelectedLayer() const { return selected_; }
    std::optional<VisualState> GetLayerVisualState(uint64_t id) const {
        return Find(id) ? std::optional<VisualState>(Find(id)->transitionTo) : std::nullopt;
    }
    VisualState GetVisualState() const { return state_; }
    void SetVisualState(VisualState state, float durationSeconds = 0.14f) {
        if (state == state_) return;
        previousState_ = VisualState((int)previousState_ +
            (int)lround((float)((int)state_ - (int)previousState_) * transition_));
        state_ = state;
        transitionDuration_ = max(0.0f, durationSeconds);
        transition_ = transitionDuration_ > 0.0f ? 0.0f : 1.0f;
        for (auto& layer : layers_)
            TransitionLayer(layer, state, transitionDuration_);
        VisualStateChanged.Fire(state);
        RequestRepaint();
    }
    bool HasActiveAnimation() const override {
        if (transition_ < 1.0f) return true;
        return std::any_of(layers_.begin(), layers_.end(),
            [](const Layer& layer) { return layer.transitionProgress < 1.0f; });
    }
    void UpdateAnimation(float deltaTime) override {
        bool changed = false;
        if (transition_ < 1.0f) {
            transition_ = min(1.0f, transition_ + deltaTime / max(0.0001f, transitionDuration_));
            changed = true;
        }
        for (auto& layer : layers_) {
            if (layer.transitionProgress >= 1.0f) continue;
            layer.transitionProgress = min(1.0f,
                layer.transitionProgress + deltaTime / max(0.0001f, transitionDuration_));
            changed = true;
        }
        if (changed) RequestRepaint();
    }
    void OnMouseMove(float x, float y) override {
        uint64_t next = Hit(x, y);
        if (inputLayers_) {
            const auto routed = inputLayers_->Move(x - arrangedRect_.x, y - arrangedRect_.y);
            next = routed.target ? routed.target.id : 0;
        }
        if (hovered_ == next) return;
        if (auto* old = Find(hovered_))
            TransitionLayer(*old,
                selected_ == hovered_ ? VisualState::Selected : VisualState::Normal,
                transitionDuration_);
        hovered_ = next;
        VisualState nextState = VisualState::Normal;
        if (hovered_) {
            nextState = VisualState::Hover;
            if (auto* layer = Find(hovered_))
                TransitionLayer(*layer, nextState, transitionDuration_);
        }
        if (state_ != nextState) {
            previousState_ = state_;
            state_ = nextState;
            VisualStateChanged.Fire(state_);
        }
        RequestRepaint();
    }
    void OnMouseLeave() override {
        if (inputLayers_) inputLayers_->Leave();
        if (auto* old = Find(hovered_))
            TransitionLayer(*old,
                selected_ == hovered_ ? VisualState::Selected : VisualState::Normal,
                transitionDuration_);
        hovered_ = 0;
        if (!pressed_) {
            previousState_ = state_;
            state_ = selected_ ? VisualState::Selected : VisualState::Normal;
            if (auto* layer = Find(selected_))
                TransitionLayer(*layer, VisualState::Selected, transitionDuration_);
            VisualStateChanged.Fire(state_);
            RequestRepaint();
        }
    }
    void OnMouseDown(float x, float y) override {
        if (inputLayers_) {
            const auto routed = inputLayers_->Down(
                x - arrangedRect_.x, y - arrangedRect_.y);
            pressed_ = routed.target ? routed.target.id : 0;
            InputRouted.Fire(routed);
        }
        else {
            pressed_ = Hit(x, y);
        }
        if (pressed_) {
            if (auto* layer = Find(pressed_))
                TransitionLayer(*layer, VisualState::Pressed, 0.04f);
            previousState_ = state_;
            state_ = VisualState::Pressed;
            VisualStateChanged.Fire(state_);
            RequestRepaint();
        }
    }
    void OnMouseUp(float x, float y) override {
        const uint64_t released = inputLayers_
            ? [&] {
                const InputLayers::Key key = inputLayers_->Up(
                    x - arrangedRect_.x, y - arrangedRect_.y);
                return key ? key.id : uint64_t(0);
            }()
            : pressed_;
        pressed_ = 0;
        const bool hit = inputLayers_ ? released != 0 : released && Hit(x, y) == released;
        if (released && hit) {
            if (auto* old = Find(selected_); old && selected_ != released)
                TransitionLayer(*old, VisualState::Normal, transitionDuration_);
            selected_ = released;
            if (auto* layer = Find(released))
                TransitionLayer(*layer, VisualState::Selected, 0.10f);
            previousState_ = state_;
            state_ = VisualState::Selected;
            LayerClicked.Fire(released);
        }
        else {
            if (auto* layer = Find(released))
                TransitionLayer(*layer,
                    hovered_ == released ? VisualState::Hover : VisualState::Normal,
                    transitionDuration_);
            previousState_ = state_;
            state_ = hovered_ ? VisualState::Hover : VisualState::Normal;
        }
        VisualStateChanged.Fire(state_);
        RequestRepaint();
    }
    void OnPointerCancel() override {
        if (inputLayers_) inputLayers_->Cancel();
        if (auto* layer = Find(pressed_))
            TransitionLayer(*layer, VisualState::Normal, transitionDuration_);
        pressed_ = 0;
        hovered_ = 0;
        previousState_ = state_;
        state_ = VisualState::Normal;
        VisualStateChanged.Fire(state_);
        RequestRepaint();
    }
    Size MeasureOverride(const Size& available) override {
        return Size(width_ > 0.0f ? width_ : min(240.0f, available.width),
            height_ > 0.0f ? height_ : min(120.0f, available.height));
    }
    void Draw(ID2D1RenderTarget* rt) override {
        if (!rt || !visible_) return;
        for (const auto& layer : layers_) {
            if (!layer.visible) continue;
            const Rect bounds(arrangedRect_.x + layer.bounds.x, arrangedRect_.y + layer.bounds.y,
                layer.bounds.width, layer.bounds.height);
            const float eased = 1.0f - (1.0f - layer.transitionProgress) *
                (1.0f - layer.transitionProgress) *
                (1.0f - layer.transitionProgress);
            const StyleFill fill = BlendStyleFill(
                EffectiveFill(layer, layer.transitionFrom),
                EffectiveFill(layer, layer.transitionTo), eased);
            if (layer.clipToBounds && layer.kind != Layer::Kind::Custom) {
                rt->PushAxisAlignedClip(bounds.ToD2D(), D2D1_ANTIALIAS_MODE_ALIASED);
            }
            switch (layer.kind) {
            case Layer::Kind::Rectangle:
                PaintStyleFill(rt, bounds, StyleCorners(0.0f), fill, 1.0f);
                break;
            case Layer::Kind::RoundedRectangle:
                PaintStyleFill(rt, bounds, StyleCorners(layer.radius), fill, 1.0f);
                break;
            case Layer::Kind::Ellipse: {
                ComPtr<ID2D1Factory> factory;
                rt->GetFactory(&factory);
                ComPtr<ID2D1EllipseGeometry> geometry;
                if (factory && SUCCEEDED(factory->CreateEllipseGeometry(
                    D2D1::Ellipse(D2D1::Point2F(bounds.x + bounds.width * 0.5f,
                        bounds.y + bounds.height * 0.5f), bounds.width * 0.5f, bounds.height * 0.5f),
                    &geometry)))
                    DrawGeometryFill(rt, geometry.Get(), bounds, fill);
                break;
            }
            case Layer::Kind::Polygon:
                if (auto geometry = PolygonGeometry(rt, bounds, layer.points))
                    DrawGeometryFill(rt, geometry.Get(), bounds, fill);
                break;
            case Layer::Kind::Path:
                if (layer.pathFactory) {
                    auto geometry = layer.pathFactory(rt);
                    // Path factories return local coordinates (for example
                    // SvgPathGeometry with destination origin 0,0); translate
                    // the geometric mask with the layer's arranged offset.
                    DrawGeometryFill(rt, geometry.Get(), bounds, fill, bounds.x, bounds.y);
                }
                break;
            case Layer::Kind::Line:
            case Layer::Kind::Polyline: {
                if (!layer.stroke) break;
                ComPtr<ID2D1SolidColorBrush> brush;
                if (FAILED(rt->CreateSolidColorBrush(layer.stroke->ToD2D(), &brush))) break;
                if (layer.kind == Layer::Kind::Line)
                    rt->DrawLine(D2D1::Point2F(arrangedRect_.x + layer.lineStart.x,
                        arrangedRect_.y + layer.lineStart.y),
                        D2D1::Point2F(arrangedRect_.x + layer.lineEnd.x,
                        arrangedRect_.y + layer.lineEnd.y),
                        brush.Get(), layer.strokeWidth);
                else for (size_t i = 1; i < layer.points.size(); ++i)
                    rt->DrawLine(D2D1::Point2F(arrangedRect_.x + layer.points[i - 1].x,
                        arrangedRect_.y + layer.points[i - 1].y),
                        D2D1::Point2F(arrangedRect_.x + layer.points[i].x,
                        arrangedRect_.y + layer.points[i].y),
                        brush.Get(), layer.strokeWidth);
                break;
            }
            case Layer::Kind::Text:
                if (IDWriteTextFormat* format = FontManager::Instance().GetFormat(layer.font)) {
                    ComPtr<ID2D1SolidColorBrush> brush;
                    if (SUCCEEDED(rt->CreateSolidColorBrush(layer.textColor.ToD2D(), &brush)))
                        rt->DrawText(layer.text.c_str(), (UINT32)layer.text.size(), format,
                            bounds.ToD2D(), brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
                }
                break;
            case Layer::Kind::Image:
                if (layer.image && !layer.image->IsNull()) layer.image->Draw(rt, bounds);
                break;
            case Layer::Kind::Custom:
                if (layer.custom) layer.custom(rt, bounds);
                break;
            }
            if (layer.stroke && layer.kind != Layer::Kind::Line &&
                layer.kind != Layer::Kind::Polyline &&
                (layer.kind == Layer::Kind::Rectangle ||
                 layer.kind == Layer::Kind::RoundedRectangle)) {
                const StyleCorners corners(layer.kind == Layer::Kind::RoundedRectangle
                    ? layer.radius : 0.0f);
                StrokeStyleBorder(rt, bounds, corners, *layer.stroke, layer.strokeWidth, 1.0f);
            }
            if (layer.clipToBounds && layer.kind != Layer::Kind::Custom) rt->PopAxisAlignedClip();
        }
    }
};
}
