#pragma once
// Same-window preview host used by ZufyUI Designer.
//
// PreviewDock is a real LayoutHost inside the designer's existing composition
// tree. ZufyUI::decl::Runtime mounts its declarative root directly through
// LayoutHost::SetContent(); no second Window, child HWND or extra
// DirectComposition surface is created. The dock draws the canvas grid and a
// paper sheet behind the active viewport, then the window paints the hosted
// controls as ordinary children of this element.

#include "ZufyUI.h"

#include <algorithm>
#include <cfloat>
#include <optional>

namespace ZufyUI::Designer {

class PreviewDock final : public LayoutHost {
public:
    PreviewDock() {
        contentHAlign_ = LayoutAlignment::Center;
        contentVAlign_ = LayoutAlignment::Center;
        useCache_ = false;
    }

    bool HoverPaintRequiresProvider() const override { return false; }

    Size MeasureOverride(const Size& availableSize) override {
        const float availW = width_ > 0.0f ? width_ : availableSize.width;
        const float availH = height_ > 0.0f ? height_ : availableSize.height;
        Size childSize(0.0f, 0.0f);
        if (layout_) childSize = layout_->Measure(Size(availW, availH));
        // The dock fills the center stage allocated by its parent. When a
        // dimension is offered as finite, consume it instead of collapsing to
        // the viewport paper size; the hosted root is centered during arrange.
        Size out(availW < FLT_MAX ? availW : childSize.width,
                 availH < FLT_MAX ? availH : childSize.height);
        return out;
    }

    void ArrangeOverride(const Rect& finalRect) override {
        UIElement::ArrangeOverride(finalRect);
        if (!layout_) return;
        const Size desired = layout_->GetDesiredSize();
        const float areaW = (std::max)(0.0f, finalRect.width);
        const float areaH = (std::max)(0.0f, finalRect.height);
        const float w = contentHAlign_ == LayoutAlignment::Stretch
            ? areaW : (std::min)(areaW, desired.width);
        const float h = contentVAlign_ == LayoutAlignment::Stretch
            ? areaH : (std::min)(areaH, desired.height);
        float x = finalRect.x;
        float y = finalRect.y;
        if (contentHAlign_ == LayoutAlignment::Center) x += (areaW - w) * 0.5f;
        else if (contentHAlign_ == LayoutAlignment::End) x += areaW - w;
        if (contentVAlign_ == LayoutAlignment::Center) y += (areaH - h) * 0.5f;
        else if (contentVAlign_ == LayoutAlignment::End) y += areaH - h;
        layout_->Arrange(Rect(x, y, w, h));
    }

    UIElement* HitTest(float x, float y) override {
        if (visible_ && arrangedRect_.Contains(x, y)) {
            if (layout_) {
                if (UIElement* hit = layout_->HitTest(x, y)) return hit;
            }
            return this;
        }
        return nullptr;
    }

    void Draw(ID2D1RenderTarget* rt) override {
        if (!visible_ || !rt) return;
        const Rect bounds = GetArrangedRect();
        if (bounds.width <= 0.0f || bounds.height <= 0.0f) return;
        ComPtr<ID2D1SolidColorBrush> brush;
        if (FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(0.914f, 0.933f, 0.965f, 1.0f), &brush))) return;
        rt->FillRectangle(bounds.ToD2D(), brush.Get());
        if (bounds.width > 40.0f && bounds.height > 40.0f) {
            brush->SetColor(D2D1::ColorF(0.82f, 0.86f, 0.92f, 0.65f));
            const float step = 24.0f;
            for (float x = bounds.x + step; x < bounds.x + bounds.width; x += step) {
                rt->DrawLine(D2D1::Point2F(x, bounds.y), D2D1::Point2F(x, bounds.y + bounds.height), brush.Get(), 1.0f);
            }
            for (float y = bounds.y + step; y < bounds.y + bounds.height; y += step) {
                rt->DrawLine(D2D1::Point2F(bounds.x, y), D2D1::Point2F(bounds.x + bounds.width, y), brush.Get(), 1.0f);
            }
        }
        if (layout_) {
            const Rect paper = layout_->GetArrangedRect();
            if (paper.width > 0.0f && paper.height > 0.0f) {
                const D2D1_ROUNDED_RECT sheet = D2D1::RoundedRect(paper.ToD2D(), 10.0f, 10.0f);
                brush->SetColor(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.97f));
                rt->FillRoundedRectangle(sheet, brush.Get());
                brush->SetColor(D2D1::ColorF(0.76f, 0.80f, 0.87f, 1.0f));
                rt->DrawRoundedRectangle(sheet, brush.Get(), 1.0f);
            }
        }
    }
};

} // namespace ZufyUI::Designer
