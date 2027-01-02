#pragma once
// Independent responsive layout container. This is a close port of the
// community ZufyUI::Responsive layout rules (breakpoints, orientation, percent,
// calc(), grid, flex/wrap, anchors and relativeTo) lowered onto the official
// ColumnBox base class. It never changes core layout semantics.

#include "ZufyUI/core/Layouts.h"
#include "ZufyUI/core/Window.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace ZufyUI::decl::runtime_detail {

class ResponsiveBox : public ColumnBox {
public:
    using Key = std::wstring;

    struct Length {
        double w = 0.0;
        double h = 0.0;
        double n = 0.0;

        float Evaluate(Rect box) const {
            return static_cast<float>((std::clamp)(w * box.width + h * box.height + n, -65535.0, 65535.0));
        }
    };

    struct Rule {
        float minWidth = 0.0f;
        float maxWidth = FLT_MAX;
        float minHeight = 0.0f;
        float maxHeight = FLT_MAX;
        int orientation = 0;
        Key relativeTo;
        std::map<Key, float> values;
        std::map<Key, float> percent;
        std::map<Key, Length> formulas;

        bool Matches(Rect box) const {
            return (!orientation || orientation == (box.width >= box.height ? 1 : 2)) &&
                box.width >= minWidth && box.width <= maxWidth &&
                box.height >= minHeight && box.height <= maxHeight;
        }
    };

    using Rules = std::vector<Rule>;
    std::map<Key, Rules> rules;

    void RestoreFonts() {
        RefreshChildren();
        for (UIElement* child : GetChildren()) Restore(*child);
    }

    void InvalidateRules() {
        InvalidateLayout();
        RequestRepaint();
    }

private:
    std::map<UIElement*, std::optional<FontSpec>> fonts_;

    void Restore(UIElement& child) {
        auto node = fonts_.extract(&child);
        if (node.empty()) return;
        if (node.mapped()) child.SetFont(*node.mapped());
        else child.ClearFont();
    }

    struct Values {
        Key relativeTo;
        std::map<Key, float> fields;

        float Get(const Key& key, float fallback = 0.0f) const {
            auto it = fields.find(key);
            return it == fields.end() ? fallback : it->second;
        }
    };

    void Typography(UIElement& child, const Values& values, float width, float height) {
        (void)height;
        if (!values.fields.contains(L"fontSize") && !values.fields.contains(L"minFontSize") &&
            !values.fields.contains(L"maxFontSize") && !values.fields.contains(L"textScale")) {
            Restore(child);
            return;
        }
        const auto spec = child.GetEffectiveFontSpec();
        auto& initial = fonts_.try_emplace(&child,
            child.HasFontOverride() ? std::optional<FontSpec>(spec) : std::nullopt).first->second;
        const float base = initial
            ? initial->size
            : child.GetTypeDefaultFont().value_or(FontManager::Instance().GetGlobalFont()).size;
        const float low = values.Get(L"minFontSize", 1.0f);
        const float high = (std::max)(low, values.Get(L"maxFontSize", 512.0f));
        const float size = (std::clamp)(values.Get(L"fontSize", base) * values.Get(L"textScale", 1.0f), low, high);
        if (std::fabs(spec.size - size) > 0.001f) child.SetFontSize(size);
        (void)width;
    }

    Values Resolve(const Key& key, Rect box) const {
        Values result;
        auto it = rules.find(key);
        if (it != rules.end()) {
            for (const auto& rule : it->second) {
                if (!rule.Matches(box)) continue;
                if (!rule.relativeTo.empty()) result.relativeTo = rule.relativeTo;
                for (const auto& [name, value] : rule.values) result.fields[name] = value;
                for (const auto& [name, value] : rule.percent) {
                    result.fields[name] = value * (name == L"width" ? box.width : box.height) / 100.0f;
                }
                for (const auto& [name, formula] : rule.formulas) result.fields[name] = formula.Evaluate(box);
            }
        }
        return result;
    }

public:
    void ArrangeOverride(const Rect& bounds) override {
        UIElement::ArrangeOverride(bounds);
        RefreshChildren();
        const auto layout = Resolve(L"", bounds);
        float y = bounds.y;
        const float colGap = layout.Get(L"columnGap", layout.Get(L"gap"));
        const float rowGap = layout.Get(L"rowGap", layout.Get(L"gap"));
        int column = 0;
        const int columns = static_cast<int>(layout.Get(L"columns", 1.0f));
        const float cell = (std::max)(0.0f, (bounds.width - (columns - 1) * colGap) / columns);
        float rowHeight = 0.0f;

        struct Item {
            UIElement* child = nullptr;
            Values style;
            Rect rect;
            float lo = 0.0f;
            float hi = 0.0f;
            float minH = 0.0f;
            float maxH = 0.0f;
            bool resolved = false;
        };

        std::map<Key, Item> items;
        std::vector<Item*> line;
        float used = 0.0f;

        auto flush = [&]() {
            if (line.empty()) return;
            float spare = bounds.width - used;
            const bool growing = spare > 0.0f;
            auto weight = [&](Item& item) {
                if (growing) return item.rect.width < item.hi ? item.style.Get(L"grow") : 0.0f;
                return item.rect.width > item.lo ? item.style.Get(L"shrink", 1.0f) * item.rect.width : 0.0f;
            };
            for (std::size_t pass = 0; pass < line.size() && std::fabs(spare) > 0.001f; ++pass) {
                float total = 0.0f;
                for (Item* item : line) total += weight(*item);
                if (total == 0.0f) break;
                const float budget = spare;
                for (Item* item : line) {
                    float& width = item->rect.width;
                    const float adjusted = (std::clamp)(width + budget * weight(*item) / total, item->lo, item->hi);
                    spare -= adjusted - width;
                    width = adjusted;
                }
            }
            float cross = 0.0f;
            for (Item* item : line) {
                const Thickness margin = item->child->GetMargin();
                // Typography is an input to measurement, not a post-pass after
                // the row height has already been derived from the old font.
                Typography(*item->child, item->style, item->rect.width, bounds.height);
                const Size measured = item->child->Measure(Size(item->rect.width, bounds.height));
                if (!item->style.fields.contains(L"height") && item->child->GetHeight() <= 0.0f) {
                    item->rect.height = (std::clamp)(measured.height * item->style.Get(L"scale", 1.0f),
                        item->minH, item->maxH);
                }
                cross = (std::max)(cross, item->rect.height + margin.top + margin.bottom);
            }
            const int justify = static_cast<int>(layout.Get(L"justify"));
            const int align = static_cast<int>(layout.Get(L"align"));
            spare = (std::max)(0.0f, spare);
            float x = bounds.x + (justify == 1 ? spare * 0.5f : justify == 2 ? spare : 0.0f);
            const float gap = colGap + (justify == 3 && line.size() > 1
                ? spare / static_cast<float>(line.size() - 1) : 0.0f);
            for (Item* item : line) {
                const Thickness margin = item->child->GetMargin();
                auto& rect = item->rect;
                const float space = cross - margin.top - margin.bottom;
                if (align == 3) rect.height = (std::clamp)(space, item->minH, item->maxH);
                rect.x = x + margin.left + item->style.Get(L"x");
                rect.y = y + margin.top + item->style.Get(L"y") +
                    (space - rect.height) * (align == 3 ? 0.0f : static_cast<float>(align)) * 0.5f;
                x += margin.left + rect.width + margin.right + gap;
            }
            y += cross + rowGap;
            line.clear();
            used = 0.0f;
        };

        for (UIElement* child : GetChildren()) {
            if (!child || !child->IsVisible() || !child->ParticipatesInLayout()) continue;
            const Key id = child->GetAutomationId();
            auto values = Resolve(id, bounds);
            const Thickness margin = child->GetMargin();
            const bool absolute = values.Get(L"position") != 0.0f || values.fields.contains(L"anchor") ||
                !values.relativeTo.empty();
            const bool grid = !absolute && layout.Get(L"mode") == 1.0f;
            const float available = grid ? cell : bounds.width;
            float width = values.Get(L"width",
                !grid && child->GetWidth() > 0.0f ? child->GetWidth() : available - margin.left - margin.right);
            const float minWidth = (std::clamp)(values.Get(L"minWidth"), child->GetMinWidth(), child->GetMaxWidth());
            const float maxWidth = (std::clamp)(values.Get(L"maxWidth", FLT_MAX), minWidth, child->GetMaxWidth());
            width = (std::clamp)(width * values.Get(L"scale", 1.0f), minWidth, maxWidth);
            Typography(*child, values, width, bounds.height);
            const Size desired = child->Measure(Size(width, bounds.height));
            float height = values.Get(L"height", child->GetHeight() > 0.0f ? child->GetHeight() : desired.height);
            const float minHeight = (std::clamp)(values.Get(L"minHeight"), child->GetMinHeight(), child->GetMaxHeight());
            const float maxHeight = (std::clamp)(values.Get(L"maxHeight", FLT_MAX), minHeight, child->GetMaxHeight());
            height = (std::clamp)(height * values.Get(L"scale", 1.0f), minHeight, maxHeight);
            const int anchor = static_cast<int>(values.Get(L"anchor"));
            Rect rect(bounds.x + margin.left + values.Get(L"x"),
                (absolute ? bounds.y : y) + margin.top + values.Get(L"y"), width, height);
            rect.x += (bounds.width - width - margin.left - margin.right) * (anchor % 3) * 0.5f;
            rect.y += (bounds.height - height - margin.top - margin.bottom) * (anchor / 3) * 0.5f;
            auto [it, inserted] = items.emplace(id, Item{ child, values, rect, minWidth, maxWidth, minHeight, maxHeight, false });
            (void)inserted;
            if (!absolute && layout.Get(L"mode") == 2.0f) {
                const float basis = margin.left + width + margin.right;
                if (!line.empty() && layout.Get(L"wrap") != 0.0f && used + colGap + basis > bounds.width) flush();
                used += basis + (line.empty() ? 0.0f : colGap);
                line.push_back(&it->second);
            } else if (grid) {
                it->second.rect.x += column * (cell + colGap);
                rowHeight = (std::max)(rowHeight, margin.top + height + margin.bottom);
                if (++column == columns) {
                    y += layout.Get(L"rowHeight", rowHeight) + rowGap;
                    column = 0;
                    rowHeight = 0.0f;
                }
            } else if (!absolute) {
                y += margin.top + height + margin.bottom + rowGap;
            }
        }
        flush();

        for (auto& [id, item] : items) {
            std::vector<Item*> path;
            Item* next = &item;
            while (next && !next->resolved && path.size() < items.size()) {
                path.push_back(next);
                auto ref = items.find(next->style.relativeTo);
                next = ref == items.end() ? nullptr : &ref->second;
            }
            while (!path.empty()) {
                Item& current = *path.back();
                path.pop_back();
                auto& rect = current.rect;
                if (next && next->resolved) {
                    const Rect& target = next->rect;
                    const int side = static_cast<int>(current.style.Get(L"side"));
                    rect.x += target.x - bounds.x + (side == 1 ? target.width : side == 3 ? -rect.width : 0.0f);
                    rect.y += target.y - bounds.y + (side == 0 ? target.height : side == 2 ? -rect.height : 0.0f);
                }
                current.resolved = true;
                Typography(*current.child, current.style, rect.width, rect.height);
                current.child->Arrange(rect);
                next = &current;
            }
        }
    }
};

} // namespace ZufyUI::decl::runtime_detail
