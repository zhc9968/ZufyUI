#pragma once
#include "ZufyUI/core/Application.h"
#include <span>

namespace ZufyUI {
// Compact normalized vector path resource ("ZVP1"). Rebuild when target or bounds changes.
inline ComPtr<ID2D1PathGeometry> VectorGeometry(
    ID2D1RenderTarget* target, std::span<const BYTE> bytes, D2D1_RECT_F bounds) {
    if (!target || bytes.size() < 5 || memcmp(bytes.data(), "ZVP1", 4) != 0) return {};
    ComPtr<ID2D1Factory> factory;
    target->GetFactory(&factory);
    ComPtr<ID2D1PathGeometry> path;
    ComPtr<ID2D1GeometrySink> sink;
    if (!factory || FAILED(factory->CreatePathGeometry(&path)) ||
        FAILED(path->Open(&sink)))
        return {};
    sink->SetFillMode(D2D1_FILL_MODE_WINDING);
    bool open = false;
    for (size_t i = 4; i < bytes.size();) {
        const BYTE op = bytes[i++];
        if (op < 1 || op > 5 || (op == 1) == open) return {};
        const unsigned count = op == 5 ? 0 : op == 1 ? 1 : op - 1;
        if (bytes.size() - i < (size_t)count * 8) return {};
        D2D1_POINT_2F points[3]{};
        for (unsigned n = 0; n < count; ++n) {
            memcpy(&points[n], bytes.data() + i, 8);
            i += 8;
            points[n].x = bounds.left + points[n].x * (bounds.right - bounds.left);
            points[n].y = bounds.top + points[n].y * (bounds.bottom - bounds.top);
            if (!std::isfinite(points[n].x) || !std::isfinite(points[n].y)) return {};
        }
        switch (op) {
        case 1: sink->BeginFigure(points[0], D2D1_FIGURE_BEGIN_FILLED); open = true; break;
        case 2: sink->AddLine(points[0]); break;
        case 3: sink->AddQuadraticBezier({ points[0], points[1] }); break;
        case 4: sink->AddBezier({ points[0], points[1], points[2] }); break;
        case 5: sink->EndFigure(D2D1_FIGURE_END_CLOSED); open = false; break;
        }
    }
    if (open || FAILED(sink->Close())) return {};
    return path;
}

// Parses SVG path data into a Direct2D geometry. This is a vector-resource
// importer only: it does not parse UI trees or create declarative controls.
inline ComPtr<ID2D1PathGeometry> SvgPathGeometry(
    ID2D1RenderTarget* target, const std::wstring& data,
    D2D1_RECT_F sourceBounds, D2D1_RECT_F destinationBounds) {
    if (!target || data.empty() || sourceBounds.right <= sourceBounds.left ||
        sourceBounds.bottom <= sourceBounds.top)
        return {};
    ComPtr<ID2D1Factory> factory;
    target->GetFactory(&factory);
    ComPtr<ID2D1PathGeometry> geometry;
    ComPtr<ID2D1GeometrySink> sink;
    if (!factory || FAILED(factory->CreatePathGeometry(&geometry)) ||
        FAILED(geometry->Open(&sink)))
        return {};
    sink->SetFillMode(D2D1_FILL_MODE_WINDING);
    auto mapX = [&](float x) {
        return destinationBounds.left + (x - sourceBounds.left) /
            (sourceBounds.right - sourceBounds.left) *
            (destinationBounds.right - destinationBounds.left);
    };
    auto mapY = [&](float y) {
        return destinationBounds.top + (y - sourceBounds.top) /
            (sourceBounds.bottom - sourceBounds.top) *
            (destinationBounds.bottom - destinationBounds.top);
    };
    auto point = [&](float x, float y) { return D2D1::Point2F(mapX(x), mapY(y)); };
    const wchar_t* text = data.c_str();
    size_t at = 0, length = data.size();
    wchar_t command = 0, previous = 0;
    float x = 0.0f, y = 0.0f, startX = 0.0f, startY = 0.0f;
    float controlX = 0.0f, controlY = 0.0f;
    bool open = false;
    auto skip = [&] {
        while (at < length && (iswspace(text[at]) || text[at] == L',')) ++at;
    };
    auto number = [&](float& value) {
        skip();
        if (at >= length) return false;
        wchar_t* end = nullptr;
        value = wcstof(text + at, &end);
        if (!end || end == text + at || !std::isfinite(value)) return false;
        at = (size_t)(end - text);
        return true;
    };
    auto flag = [&](bool& value) {
        skip();
        if (at >= length || (text[at] != L'0' && text[at] != L'1')) return false;
        value = text[at++] == L'1';
        return true;
    };
    auto reflect = [](float end, float control) { return 2.0f * end - control; };
    while (true) {
        skip();
        if (at >= length) break;
        if (iswalpha(text[at])) command = text[at++];
        else if (!command) return {};
        const wchar_t original = command;
        const wchar_t upper = (wchar_t)towupper(command);
        const bool relative = iswlower(command) != 0;
        if (upper == L'Z') {
            if (open) {
                sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                open = false;
            }
            x = startX;
            y = startY;
            previous = L'Z';
            command = 0;
            continue;
        }
        if (upper == L'M') {
            float px, py;
            if (!number(px) || !number(py)) return {};
            if (relative) { px += x; py += y; }
            if (open) sink->EndFigure(D2D1_FIGURE_END_OPEN);
            sink->BeginFigure(point(px, py), D2D1_FIGURE_BEGIN_FILLED);
            open = true;
            x = startX = px;
            y = startY = py;
            previous = original;
            command = relative ? L'l' : L'L';
            continue;
        }
        if (!open) return {};
        if (upper == L'L') {
            float px, py;
            if (!number(px) || !number(py)) return {};
            if (relative) { px += x; py += y; }
            sink->AddLine(point(px, py));
            x = px; y = py;
        }
        else if (upper == L'H') {
            float px;
            if (!number(px)) return {};
            if (relative) px += x;
            sink->AddLine(point(px, y));
            x = px;
        }
        else if (upper == L'V') {
            float py;
            if (!number(py)) return {};
            if (relative) py += y;
            sink->AddLine(point(x, py));
            y = py;
        }
        else if (upper == L'C' || upper == L'S') {
            float px1, py1, px2, py2, px, py;
            if (upper == L'C') {
                if (!number(px1) || !number(py1)) return {};
                if (relative) { px1 += x; py1 += y; }
            }
            else {
                px1 = (previous == L'C' || previous == L'S' || previous == L'c' || previous == L's')
                    ? reflect(x, controlX) : x;
                py1 = (previous == L'C' || previous == L'S' || previous == L'c' || previous == L's')
                    ? reflect(y, controlY) : y;
            }
            if (!number(px2) || !number(py2) || !number(px) || !number(py)) return {};
            if (relative) { px2 += x; py2 += y; px += x; py += y; }
            sink->AddBezier({ point(px1, py1), point(px2, py2), point(px, py) });
            controlX = px2; controlY = py2; x = px; y = py;
        }
        else if (upper == L'Q' || upper == L'T') {
            float px1, py1, px, py;
            if (upper == L'Q') {
                if (!number(px1) || !number(py1)) return {};
                if (relative) { px1 += x; py1 += y; }
            }
            else {
                px1 = (previous == L'Q' || previous == L'T' || previous == L'q' || previous == L't')
                    ? reflect(x, controlX) : x;
                py1 = (previous == L'Q' || previous == L'T' || previous == L'q' || previous == L't')
                    ? reflect(y, controlY) : y;
            }
            if (!number(px) || !number(py)) return {};
            if (relative) { px += x; py += y; }
            sink->AddQuadraticBezier({ point(px1, py1), point(px, py) });
            controlX = px1; controlY = py1; x = px; y = py;
        }
        else if (upper == L'A') {
            float rx, ry, rotation, px, py;
            bool large = false, sweep = false;
            if (!number(rx) || !number(ry) || !number(rotation)) return {};
            if (!flag(large) || !flag(sweep) || !number(px) || !number(py)) return {};
            if (relative) { px += x; py += y; }
            rx = fabs(rx); ry = fabs(ry);
            if (rx <= 0.0f || ry <= 0.0f || (px == x && py == y)) {
                sink->AddLine(point(px, py));
            }
            else {
                const float phi = rotation * 3.14159265358979323846f / 180.0f;
                const float cosPhi = cosf(phi), sinPhi = sinf(phi);
                const float dx = (x - px) * 0.5f, dy = (y - py) * 0.5f;
                const float x1 = cosPhi * dx + sinPhi * dy;
                const float y1 = -sinPhi * dx + cosPhi * dy;
                const float lambda = x1 * x1 / (rx * rx) + y1 * y1 / (ry * ry);
                if (lambda > 1.0f) { const float s = sqrtf(lambda); rx *= s; ry *= s; }
                const float numerator = max(0.0f, rx * rx * ry * ry -
                    rx * rx * y1 * y1 - ry * ry * x1 * x1);
                const float denominator = rx * rx * y1 * y1 + ry * ry * x1 * x1;
                float coefficient = denominator > 0.0f ? sqrtf(numerator / denominator) : 0.0f;
                if (large == sweep) coefficient = -coefficient;
                const float cxp = coefficient * rx * y1 / ry;
                const float cyp = coefficient * -ry * x1 / rx;
                const float cx = cosPhi * cxp - sinPhi * cyp + (x + px) * 0.5f;
                const float cy = sinPhi * cxp + cosPhi * cyp + (y + py) * 0.5f;
                auto angle = [](float ux, float uy, float vx, float vy) {
                    const float dot = ux * vx + uy * vy;
                    const float mag = sqrtf((ux * ux + uy * uy) * (vx * vx + vy * vy));
                    return mag > 0.0f ? acosf(clamp(dot / mag, -1.0f, 1.0f)) : 0.0f;
                };
                const float vx1 = (x1 - cxp) / rx, vy1 = (y1 - cyp) / ry;
                const float vx2 = (-x1 - cxp) / rx, vy2 = (-y1 - cyp) / ry;
                float sweepAngle = angle(vx1, vy1, vx2, vy2);
                if (!sweep && sweepAngle > 0.0f) sweepAngle -= 6.283185307f;
                if (sweep && sweepAngle < 0.0f) sweepAngle += 6.283185307f;
                D2D1_ARC_SEGMENT segment{};
                segment.point = point(px, py);
                const float sx = (destinationBounds.right - destinationBounds.left) /
                    (sourceBounds.right - sourceBounds.left);
                const float sy = (destinationBounds.bottom - destinationBounds.top) /
                    (sourceBounds.bottom - sourceBounds.top);
                segment.size = D2D1::SizeF(rx * sx, ry * sy);
                segment.rotationAngle = rotation;
                segment.sweepDirection = sweepAngle >= 0.0f
                    ? D2D1_SWEEP_DIRECTION_CLOCKWISE : D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE;
                segment.arcSize = large ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL;
                sink->AddArc(segment);
            }
            x = px; y = py;
        }
        else return {};
        previous = original;
    }
    if (open) sink->EndFigure(D2D1_FIGURE_END_OPEN);
    if (FAILED(sink->Close())) return {};
    return geometry;
}

inline ComPtr<ID2D1PathGeometry> CombineVectorGeometry(
    ID2D1RenderTarget* target, ID2D1Geometry* first, ID2D1Geometry* second,
    D2D1_COMBINE_MODE mode, const D2D1_MATRIX_3X2_F* secondTransform = nullptr) {
    if (!target || !first || !second) return {};
    ComPtr<ID2D1Factory> factory;
    target->GetFactory(&factory);
    ComPtr<ID2D1PathGeometry> path;
    ComPtr<ID2D1GeometrySink> sink;
    if (!factory || FAILED(factory->CreatePathGeometry(&path)) ||
        FAILED(path->Open(&sink)) ||
        FAILED(first->CombineWithGeometry(second, mode,
            secondTransform ? *secondTransform : D2D1::Matrix3x2F::Identity(),
            sink.Get())) || FAILED(sink->Close()))
        return {};
    return path;
}

inline float VectorGeometryLength(ID2D1Geometry* geometry, const D2D1_MATRIX_3X2_F& transform = D2D1::Matrix3x2F::Identity()) {
    float length = 0.0f;
    return geometry && SUCCEEDED(geometry->ComputeLength(transform, &length)) ? length : 0.0f;
}
}
