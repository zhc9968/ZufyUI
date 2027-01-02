#pragma once
// zufyui.ui.v1 component factory, official widget property adapter, keyed patch
// helpers and ViewModel binding bridge. All mutations go through public
// ZufyUI control APIs; no UIElement/Window internals are touched.

#include "ZufyUI/declarative/runtime/Document.h"
#include "ZufyUI/declarative/runtime/Registry.h"
#include "ZufyUI/declarative/runtime/Responsive.h"
#include "ZufyUI/declarative/runtime/ViewModel.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace ZufyUI::decl::runtime_detail {

// The typed Node builder in namespace ZufyUI::decl also defines free functions
// named Card/Label/Button/etc. Import the official widget types explicitly so
// unqualified lookup in this namespace resolves to the controls.
using ::ZufyUI::Card;
using ::ZufyUI::Label;
using ::ZufyUI::Button;
using ::ZufyUI::TextBox;
using ::ZufyUI::CheckBox;
using ::ZufyUI::ToggleSwitch;
using ::ZufyUI::Slider;
using ::ZufyUI::ComboBox;
using ::ZufyUI::ProgressBar;

using Element = std::shared_ptr<UIElement>;

inline Element CreateElement(const Str& type) {
    // The manifest is the single source of truth: adding a control there makes
    // it valid in JSON, instantiable, and part of the automatic coverage test.
    if (auto def = ComponentRegistry::Default().Find(type)) return def->Create();
    throw RuntimeFailure(L"Unknown component " + type);
}

struct NativeDefaults {
    float width = 0.0f;
    float height = 0.0f;
    float minWidth = 0.0f;
    float minHeight = 0.0f;
    float maxWidth = FLT_MAX;
    float maxHeight = FLT_MAX;
    float weightX = -1.0f;
    float weightY = -1.0f;
    bool fillWidth = false;
    bool fillHeight = false;
    bool visible = true;
    bool enabled = true;
    Thickness margin{};
    Str tooltip;
    std::optional<FontSpec> font;

    explicit NativeDefaults(UIElement& element)
        : width(element.GetWidth()), height(element.GetHeight()),
          minWidth(element.GetMinWidth()), minHeight(element.GetMinHeight()),
          maxWidth(element.GetMaxWidth()), maxHeight(element.GetMaxHeight()),
          weightX(element.HasHorizontalStretchWeight() ? element.GetHorizontalStretchWeightRaw() : -1.0f),
          weightY(element.HasVerticalStretchWeight() ? element.GetVerticalStretchWeightRaw() : -1.0f),
          fillWidth(element.GetFillWidth()), fillHeight(element.GetFillHeight()),
          visible(element.IsVisible()), enabled(element.IsEnabled()),
          margin(element.GetMargin()), tooltip(element.GetToolTip()) {
        if (element.HasFontOverride()) font = element.GetEffectiveFontSpec();
    }

    bool Restore(UIElement& element, const Str& key) const {
        if (key == L"width") { element.SetWidth(width); return true; }
        if (key == L"height") { element.SetHeight(height); return true; }
        if (key == L"minWidth") { element.SetMinWidth(minWidth); return true; }
        if (key == L"minHeight") { element.SetMinHeight(minHeight); return true; }
        if (key == L"maxWidth") { element.SetMaxWidth(maxWidth); return true; }
        if (key == L"maxHeight") { element.SetMaxHeight(maxHeight); return true; }
        if (key == L"weightX") { element.SetHorizontalStretchWeight(weightX >= 0.0f ? weightX : element.GetDefaultHorizontalStretchWeight()); return true; }
        if (key == L"weightY") { element.SetVerticalStretchWeight(weightY >= 0.0f ? weightY : element.GetDefaultVerticalStretchWeight()); return true; }
        if (key == L"fillWidth") { element.SetFillWidth(fillWidth); return true; }
        if (key == L"fillHeight") { element.SetFillHeight(fillHeight); return true; }
        if (key == L"visible") { element.SetVisible(visible); return true; }
        if (key == L"enabled") { element.SetEnabled(enabled); return true; }
        if (key == L"margin") { element.SetMargin(margin); return true; }
        if (key == L"tooltip") { element.SetToolTip(tooltip); return true; }
        return false;
    }
};

inline void ApplyRadius(UIElement& element, float radius) {
    if (auto* card = dynamic_cast<Card*>(&element)) { card->SetCornerRadius(radius); return; }
    if (auto* page = dynamic_cast<Page*>(&element)) { page->SetCornerRadius(radius); return; }
    if (auto* button = dynamic_cast<Button*>(&element)) { button->SetCornerRadius(radius); return; }
    if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) { scroll->SetCornerRadius(radius); return; }
    if (auto* edit = dynamic_cast<TextEdit*>(&element)) { edit->SetCornerRadius(radius); return; }
    if (auto* check = dynamic_cast<CheckBox*>(&element)) { check->SetCornerRadius(radius); return; }
    if (auto* tab = dynamic_cast<TabView*>(&element)) { tab->SetCornerRadius(radius); return; }
    if (auto* label = dynamic_cast<Label*>(&element)) { label->SetBackgroundCornerRadius(radius); return; }
    element.SetStyleValue(StyleTokens::CornerRadius, StyleCorners(radius));
}

inline ScrollBarStyle& ScrollStyleFor(ScrollViewer& scroll) {
    static thread_local ScrollBarStyle scratch;
    scratch = scroll.GetScrollBarStyle();
    return scratch;
}

inline bool ApplyOneLegacy(UIElement& element, const Str& type, const Str& key, const Json& value) {
    (void)type;
    if (key == L"width") { element.SetWidth(value.number); return true; }
    if (key == L"height") { element.SetHeight(value.number); return true; }
    if (key == L"minWidth") { element.SetMinWidth(value.number); return true; }
    if (key == L"minHeight") { element.SetMinHeight(value.number); return true; }
    if (key == L"maxWidth") { element.SetMaxWidth(value.number); return true; }
    if (key == L"maxHeight") { element.SetMaxHeight(value.number); return true; }
    if (key == L"weightX") { element.SetHorizontalStretchWeight(value.number); return true; }
    if (key == L"weightY") { element.SetVerticalStretchWeight(value.number); return true; }
    if (key == L"fillWidth") { element.SetFillWidth(value.number != 0.0f); return true; }
    if (key == L"fillHeight") { element.SetFillHeight(value.number != 0.0f); return true; }
    if (key == L"visible") { element.SetVisible(value.number != 0.0f); return true; }
    if (key == L"enabled") { element.SetEnabled(value.number != 0.0f); return true; }
    if (key == L"clickEnabled") {
        if (auto* card = dynamic_cast<Card*>(&element)) card->SetClickEnabled(value.number != 0.0f);
        return true;
    }
    if (key == L"tooltip") { element.SetToolTip(value.text); return true; }
    if (key == L"margin") {
        element.SetMargin(Thickness(value.items[0].number, value.items[1].number,
            value.items[2].number, value.items[3].number));
        return true;
    }
    if (key == L"fontSize") { element.SetFontSize(value.number); return true; }
    if (key == L"fontWeight") { element.SetFontWeight(static_cast<DWRITE_FONT_WEIGHT>(static_cast<int>(value.number))); return true; }
    if (key == L"fontFamily") { element.SetFontFamily(value.text); return true; }
    if (key == L"spacing") {
        if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->SetSpacing(value.number);
        else if (auto* row = dynamic_cast<RowBox*>(&element)) row->SetSpacing(value.number);
        return true;
    }
    if (key == L"crossAlign") {
        const auto align = static_cast<LayoutAlignment>(static_cast<int>(value.number));
        if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->SetCrossAlign(align);
        else if (auto* row = dynamic_cast<RowBox*>(&element)) row->SetCrossAlign(align);
        return true;
    }
    if (key == L"justify") {
        const auto justify = static_cast<Justify>(static_cast<int>(value.number));
        if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->SetJustify(justify);
        else if (auto* row = dynamic_cast<RowBox*>(&element)) row->SetJustify(justify);
        return true;
    }
    if (key == L"padding") {
        if (auto* card = dynamic_cast<Card*>(&element)) card->SetPadding(value.number);
        else if (auto* page = dynamic_cast<Page*>(&element)) page->SetPadding(value.number);
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetPadding(value.number);
        return true;
    }
    if (key == L"clickEnabled") {
        if (auto* card = dynamic_cast<Card*>(&element)) card->SetClickEnabled(value.number != 0.0f);
        return true;
    }
    if (key == L"radius") { ApplyRadius(element, value.number); return true; }
    if (key == L"text") {
        if (auto* label = dynamic_cast<Label*>(&element)) label->SetText(value.text);
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetText(value.text);
        return true;
    }
    if (key == L"label") {
        if (auto* check = dynamic_cast<CheckBox*>(&element)) check->SetLabel(value.text);
        else if (auto* toggle = dynamic_cast<ToggleSwitch*>(&element)) toggle->SetLabel(value.text);
        return true;
    }
    if (key == L"placeholder") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetPlaceholder(value.text);
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetPlaceholder(value.text);
        return true;
    }
    if (key == L"checked") {
        if (auto* check = dynamic_cast<CheckBox*>(&element)) check->SetChecked(value.number != 0.0f);
        else if (auto* toggle = dynamic_cast<ToggleSwitch*>(&element)) toggle->SetOn(value.number != 0.0f);
        return true;
    }
    if (key == L"foreground") {
        const Color color = DecodeColor(value.text);
        if (auto* label = dynamic_cast<Label*>(&element)) label->SetTextColor(color);
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetTextColor(color);
        else if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetTextColor(color);
        return true;
    }
    if (key == L"background") {
        const Color color = DecodeColor(value.text);
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetColors(color, button->GetHoverColor(), button->GetPressedColor());
        else if (auto* label = dynamic_cast<Label*>(&element)) label->SetBackgroundColor(color);
        else if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetBackgroundColor(color);
        else if (auto* card = dynamic_cast<Card*>(&element)) card->SetBackgroundColor(color);
        else if (auto* page = dynamic_cast<Page*>(&element)) page->SetBackgroundColor(color);
        return true;
    }
    if (key == L"hoverBackground") {
        const Color color = DecodeColor(value.text);
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetColors(button->GetNormalColor(), color, button->GetPressedColor());
        else if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetHoverBackgroundColor(color);
        else if (auto* card = dynamic_cast<Card*>(&element)) card->SetHoverBackgroundColor(color);
        return true;
    }
    if (key == L"pressedBackground") {
        const Color color = DecodeColor(value.text);
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetColors(button->GetNormalColor(), button->GetHoverColor(), color);
        return true;
    }
    if (key == L"borderColor") {
        const Color color = DecodeColor(value.text);
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetBorderColor(color);
        else if (auto* card = dynamic_cast<Card*>(&element)) card->SetBorderColor(color);
        return true;
    }
    if (key == L"focusBorder") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetFocusedBorderColor(DecodeColor(value.text));
        return true;
    }
    if (key == L"focusBackground") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetFocusedBackgroundColor(DecodeColor(value.text));
        return true;
    }
    if (key == L"hoverSeconds") {
        if (auto* button = dynamic_cast<Button*>(&element)) {
            button->SetHoverAnimationSpeed(value.number > 0.0f ? 1.0f / value.number : 1000.0f);
        }
        return true;
    }
    if (key == L"dropWriteBack") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetDropWriteBack(value.number != 0.0f);
        return true;
    }
    if (key == L"dropOpenOnClick") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetDropOpenOnClick(value.number != 0.0f);
        return true;
    }
    if (key == L"dropArrowWidth") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetDropArrowWidth(value.number);
        return true;
    }
    if (key == L"dropItems" || key == L"dropSelectedIndex") return true;
    if (key == L"animationSeconds") return true; // Explicitly diagnosed as degraded by Document.
    if (key == L"transitionSeconds") {
        if (auto* host = dynamic_cast<PageHost*>(&element)) host->SetAnimationDuration(value.number);
        return true;
    }
    if (key == L"value") {
        if (auto* progress = dynamic_cast<ProgressBar*>(&element)) progress->SetValue(value.number);
        else if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetValue(value.number);
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetValue(value.number);
        return true;
    }
    if (auto* scroll = dynamic_cast<ScrollViewer*>(&element); scroll && key.starts_with(L"bar")) {
        auto& style = ScrollStyleFor(*scroll);
        bool styleChanged = true;
        if (key == L"barWidth") style.width = value.number;
        else if (key == L"barMinLength") style.minLength = value.number;
        else if (key == L"barHitExtra") style.hitExtra = value.number;
        else if (key == L"barIdleSeconds") style.idleDelay = value.number;
        else if (key == L"barAutoShrink") style.autoShrink = value.number != 0.0f;
        else if (key == L"barShrunkRatio") style.shrinkRatio = value.number;
        else if (key == L"barThumbInset") style.thumbInset = value.number;
        else if (key == L"barThumbRadius" || key == L"barTrackRadius") style.cornerRadius = value.number;
        else if (key == L"barTrack") style.track = DecodeColor(value.text);
        else if (key == L"barThumb") style.thumb = DecodeColor(value.text);
        else if (key == L"barHoverThumb") style.hoverThumb = DecodeColor(value.text);
        else styleChanged = false;
        if (styleChanged) {
            scroll->SetScrollBarStyle(style);
            return true;
        }
        if (key == L"barHoverSpeed") { scroll->SetHoverAnimationSpeed(value.number); return true; }
        // edgeBounce/barHoverScale/barHoverTrack/barDragTrack/barDragThumb are
        // diagnosed by Document and intentionally degrade to no-ops here.
        if (key == L"edgeBounce" || key == L"barHoverScale" || key == L"barHoverTrack" ||
            key == L"barDragTrack" || key == L"barDragThumb") return true;
    }
    if (key == L"wheelStep") {
        if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) scroll->SetScrollWheelStep(value.number);
        return true;
    }
    if (key == L"scrollHorizontal") {
        if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) scroll->SetHorizontalScrollEnabled(value.number != 0.0f);
        return true;
    }
    if (key == L"scrollVertical") {
        if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) scroll->SetVerticalScrollEnabled(value.number != 0.0f);
        return true;
    }
    if (key == L"step") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetStep(value.number);
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetStep(value.number);
        return true;
    }
    if (key == L"snap") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetSnapToStep(value.number != 0.0f);
        return true;
    }
    if (key == L"thumbSize") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetThumbSize(value.number);
        return true;
    }
    if (key == L"trackHeight") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetTrackHeight(value.number);
        return true;
    }
    if (key == L"decimals") {
        if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetDecimals(static_cast<int>(value.number));
        return true;
    }
    if (key == L"spinButtons") {
        if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetSpinButtons(value.number != 0.0f);
        return true;
    }
    if (key == L"spinWidth") {
        if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetSpinWidth(value.number);
        return true;
    }
    if (key == L"wrap") {
        if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetWrap(value.number != 0.0f);
        return true;
    }
    if (key == L"itemHeight") {
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetListItemHeight(value.number);
        return true;
    }
    if (key == L"indicatorWidth") {
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetIndicatorWidth(value.number);
        return true;
    }
    if (key == L"selectedIndex") {
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetSelectedIndex(static_cast<int>(value.number));
        return true;
    }
    return false;
}

inline int ParseFixedDigits(const Str& text, std::size_t offset, std::size_t count, const wchar_t* what) {
    Require(text.size() >= offset + count, Str(L"Invalid ") + what + L" " + text);
    int value = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const wchar_t ch = text[offset + i];
        Require(ch >= L'0' && ch <= L'9', Str(L"Invalid ") + what + L" " + text);
        value = value * 10 + (ch - L'0');
    }
    return value;
}

inline SYSTEMTIME ParseDateText(const Str& text) {
    Require(text.size() == 10 && text[4] == L'-' && text[7] == L'-', L"Invalid date " + text);
    const int year = ParseFixedDigits(text, 0, 4, L"date");
    const int month = ParseFixedDigits(text, 5, 2, L"date");
    const int day = ParseFixedDigits(text, 8, 2, L"date");
    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    static constexpr int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    Require(year >= 1 && year <= 9999 && month >= 1 && month <= 12,
        L"Invalid date " + text);
    const int limit = month == 2 && leap ? 29 : days[month - 1];
    Require(day >= 1 && day <= limit, L"Invalid date " + text);
    SYSTEMTIME value{};
    value.wYear = static_cast<WORD>(year);
    value.wMonth = static_cast<WORD>(month);
    value.wDay = static_cast<WORD>(day);
    return value;
}

inline SYSTEMTIME ParseTimeText(const Str& text) {
    Require((text.size() == 5 || text.size() == 8) && text[2] == L':' &&
        (text.size() == 5 || text[5] == L':'), L"Invalid time " + text);
    const int hour = ParseFixedDigits(text, 0, 2, L"time");
    const int minute = ParseFixedDigits(text, 3, 2, L"time");
    const int second = text.size() == 8 ? ParseFixedDigits(text, 6, 2, L"time") : 0;
    Require(hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59 && second >= 0 && second <= 59,
        L"Invalid time " + text);
    SYSTEMTIME value{};
    value.wHour = static_cast<WORD>(hour);
    value.wMinute = static_cast<WORD>(minute);
    value.wSecond = static_cast<WORD>(second);
    return value;
}

inline SYSTEMTIME ParseDateTimeText(const Str& text) {
    Require(text.size() == 19 && (text[10] == L'T' || text[10] == L' '), L"Invalid date-time " + text);
    SYSTEMTIME value = ParseDateText(text.substr(0, 10));
    const SYSTEMTIME time = ParseTimeText(text.substr(11, 8));
    value.wHour = time.wHour;
    value.wMinute = time.wMinute;
    value.wSecond = time.wSecond;
    return value;
}

inline std::vector<Str> ReadStringList(const Json& value) {
    Require(value.kind == Json::Array, L"Expected string array");
    std::vector<Str> out;
    out.reserve(value.items.size());
    for (const auto& item : value.items) out.push_back(item.StringValue());
    return out;
}

inline std::vector<double> ReadNumberList(const Json& value) {
    Require(value.kind == Json::Array, L"Expected number array");
    std::vector<double> out;
    out.reserve(value.items.size());
    for (const auto& item : value.items) {
        Require(item.kind == Json::Number, L"Expected number array");
        out.push_back(static_cast<double>(item.number));
    }
    return out;
}

inline KeyChord ParseKeyChordText(const Str& text) {
    KeyChord chord{};
    if (text.empty()) return chord;
    auto upper = [](Str value) {
        for (auto& ch : value) if (ch >= L'a' && ch <= L'z') ch = static_cast<wchar_t>(ch - L'a' + L'A');
        return value;
    };
    auto trim = [](Str value) {
        const auto first = value.find_first_not_of(L" \t");
        if (first == Str::npos) return Str{};
        const auto last = value.find_last_not_of(L" \t");
        return value.substr(first, last - first + 1);
    };
    std::vector<Str> tokens;
    std::size_t start = 0;
    for (;;) {
        const auto plus = text.find(L'+', start);
        tokens.push_back(trim(text.substr(start, plus == Str::npos ? Str::npos : plus - start)));
        if (plus == Str::npos) break;
        start = plus + 1;
    }
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const Str token = upper(tokens[i]);
        Require(!token.empty(), L"Invalid key chord " + text);
        if (token == L"CTRL" || token == L"CONTROL") { chord.ctrl = true; continue; }
        if (token == L"ALT") { chord.alt = true; continue; }
        if (token == L"SHIFT") { chord.shift = true; continue; }
        Require(i + 1 == tokens.size(), L"Key chord modifier must precede key: " + text);
        Require(chord.key == 0, L"Key chord contains more than one key: " + text);
        if (token.size() == 1 && ((token[0] >= L'A' && token[0] <= L'Z') || (token[0] >= L'0' && token[0] <= L'9'))) {
            chord.key = static_cast<int>(token[0]);
        } else if (token.size() >= 2 && token[0] == L'F') {
            int number = 0;
            bool digits = true;
            for (std::size_t k = 1; k < token.size(); ++k) {
                if (token[k] < L'0' || token[k] > L'9') { digits = false; break; }
                number = number * 10 + static_cast<int>(token[k] - L'0');
            }
            Require(digits && number >= 1 && number <= 24, L"Unknown function key in chord " + text);
            chord.key = VK_F1 + number - 1;
        } else {
            static const std::pair<const wchar_t*, int> names[] = {
                { L"SPACE", VK_SPACE }, { L"ENTER", VK_RETURN }, { L"RETURN", VK_RETURN },
                { L"TAB", VK_TAB }, { L"ESC", VK_ESCAPE }, { L"ESCAPE", VK_ESCAPE },
                { L"BACKSPACE", VK_BACK }, { L"DELETE", VK_DELETE }, { L"DEL", VK_DELETE },
                { L"INSERT", VK_INSERT }, { L"INS", VK_INSERT }, { L"HOME", VK_HOME }, { L"END", VK_END },
                { L"PAGEUP", VK_PRIOR }, { L"PGUP", VK_PRIOR }, { L"PAGEDOWN", VK_NEXT }, { L"PGDN", VK_NEXT },
                { L"UP", VK_UP }, { L"DOWN", VK_DOWN }, { L"LEFT", VK_LEFT }, { L"RIGHT", VK_RIGHT },
                { L"COMMA", VK_OEM_COMMA }, { L"PERIOD", VK_OEM_PERIOD }, { L"SLASH", VK_OEM_2 },
                { L"BACKSLASH", VK_OEM_5 }, { L"MINUS", VK_OEM_MINUS }, { L"EQUALS", VK_OEM_PLUS }
            };
            bool found = false;
            for (const auto& [name, key] : names) {
                if (token == name) { chord.key = key; found = true; break; }
            }
            Require(found, L"Unknown key in chord " + text);
        }
    }
    Require(chord.key != 0, L"Key chord requires a key " + text);
    return chord;
}

// Full official widget adapter. Geometry, typography and generic style
// tokens apply to every UIElement; type-specific branches use only public
// setters of the concrete controls.
inline bool ApplyOne(UIElement& element, const Str& type, const Str& key, const Json& value) {
    // Geometry and visibility (all elements).
    if (key == L"width") { element.SetWidth(value.number); return true; }
    if (key == L"height") { element.SetHeight(value.number); return true; }
    if (key == L"minWidth") { element.SetMinWidth(value.number); return true; }
    if (key == L"minHeight") { element.SetMinHeight(value.number); return true; }
    if (key == L"maxWidth") { element.SetMaxWidth(value.number); return true; }
    if (key == L"maxHeight") { element.SetMaxHeight(value.number); return true; }
    if (key == L"weightX") { element.SetHorizontalStretchWeight(value.number); return true; }
    if (key == L"weightY") { element.SetVerticalStretchWeight(value.number); return true; }
    if (key == L"fillWidth") { element.SetFillWidth(value.number != 0.0f); return true; }
    if (key == L"fillHeight") { element.SetFillHeight(value.number != 0.0f); return true; }
    if (key == L"visible") { element.SetVisible(value.number != 0.0f); return true; }
    if (key == L"enabled") { element.SetEnabled(value.number != 0.0f); return true; }
    if (key == L"tooltip") { element.SetToolTip(value.text); return true; }
    if (key == L"margin") {
        element.SetMargin(Thickness(value.items[0].number, value.items[1].number,
            value.items[2].number, value.items[3].number));
        return true;
    }
    if (key == L"fontSize") { element.SetFontSize(value.number); return true; }
    if (key == L"fontWeight") { element.SetFontWeight(static_cast<DWRITE_FONT_WEIGHT>(static_cast<int>(value.number))); return true; }
    if (key == L"fontFamily") { element.SetFontFamily(value.text); return true; }

    // Layout containers.
    if (key == L"spacing") {
        if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->SetSpacing(value.number);
        else if (auto* row = dynamic_cast<RowBox*>(&element)) row->SetSpacing(value.number);
        else if (auto* grid = dynamic_cast<GridLayout*>(&element)) grid->SetSpacing(value.number, value.number);
        return true;
    }
    if (key == L"rowGap" || key == L"columnGap") return true; // Applied together in FinalizeStructured.
    if (key == L"rows") {
        if (auto* grid = dynamic_cast<GridLayout*>(&element)) { grid->SetRowCount(static_cast<int>(value.number)); return true; }
        return true; // TableView/DataGrid rows are hydrated by FinalizeStructured.
    }
    if (key == L"columns") {
        if (auto* grid = dynamic_cast<GridLayout*>(&element)) { grid->SetColumnCount(static_cast<int>(value.number)); return true; }
        return true;
    }
    if (key == L"crossAlign") {
        const auto align = static_cast<LayoutAlignment>(static_cast<int>(value.number));
        if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->SetCrossAlign(align);
        else if (auto* row = dynamic_cast<RowBox*>(&element)) row->SetCrossAlign(align);
        return true;
    }
    if (key == L"justify") {
        const auto justify = static_cast<Justify>(static_cast<int>(value.number));
        if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->SetJustify(justify);
        else if (auto* row = dynamic_cast<RowBox*>(&element)) row->SetJustify(justify);
        return true;
    }
    if (key == L"padding") {
        if (auto* card = dynamic_cast<Card*>(&element)) card->SetPadding(value.number);
        else if (auto* page = dynamic_cast<Page*>(&element)) page->SetPadding(value.number);
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetPadding(value.number);
        else if (auto* label = dynamic_cast<Label*>(&element)) label->SetPadding(value.number);
        return true;
    }
    if (key == L"radius") { ApplyRadius(element, value.number); return true; }

    // Labels and editable text.
    if (key == L"text") {
        if (auto* markdownEditor = dynamic_cast<MarkdownEditor*>(&element)) { markdownEditor->SetMarkdown(value.text); return true; }
        if (auto* markdownView = dynamic_cast<MarkdownView*>(&element)) { markdownView->SetMarkdown(value.text); return true; }
        if (auto* jsonViewer = dynamic_cast<JsonViewer*>(&element)) { (void)jsonViewer->SetJson(value.text); return true; }
        if (auto* label = dynamic_cast<Label*>(&element)) { label->SetText(value.text); return true; }
        if (auto* button = dynamic_cast<Button*>(&element)) { button->SetText(value.text); return true; }
        if (auto* textBox = dynamic_cast<TextBox*>(&element)) { textBox->SetText(value.text); return true; }
        if (auto* edit = dynamic_cast<TextEdit*>(&element)) { edit->SetText(value.text); return true; }
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) { combo->SetEditText(value.text); return true; }
        if (auto* form = dynamic_cast<FormField*>(&element)) { form->GetEditor()->SetText(value.text); return true; }
        if (auto* picker = dynamic_cast<PathPicker*>(&element)) { (void)picker->SetPath(value.text); return true; }
        if (auto* tag = dynamic_cast<Tag*>(&element)) {
            for (auto* child : tag->GetChildren()) if (auto* b = dynamic_cast<Button*>(child)) { b->SetText(value.text); return true; }
            return true;
        }
        if (auto* log = dynamic_cast<LogViewer*>(&element)) {
            log->Clear(); if (!value.text.empty()) log->Append(value.text); return true;
        }
        if (dynamic_cast<InfoBar*>(&element) || dynamic_cast<EmptyState*>(&element)) return true; // FinalizeStructured applies the complete composite state.
        return true;
    }
    if (key == L"label") {
        if (auto* check = dynamic_cast<CheckBox*>(&element)) check->SetLabel(value.text);
        else if (auto* toggle = dynamic_cast<ToggleSwitch*>(&element)) toggle->SetLabel(value.text);
        else if (auto* radio = dynamic_cast<RadioButton*>(&element)) radio->SetLabel(value.text);
        return true;
    }
    if (key == L"placeholder") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetPlaceholder(value.text);
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetPlaceholder(value.text);
        else if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetPlaceholder(value.text);
        else if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetPlaceholder(value.text);
        else if (auto* form = dynamic_cast<FormField*>(&element)) form->GetEditor()->SetPlaceholder(value.text);
        else if (auto* search = dynamic_cast<SearchBox*>(&element)) search->SetPlaceholder(value.text);
        else if (auto* tags = dynamic_cast<TagInput*>(&element)) tags->GetEditor()->SetPlaceholder(value.text);
        return true;
    }
    if (key == L"maxLength") { if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetMaxLength(static_cast<int>(value.number)); return true; }
    if (key == L"password") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetPasswordMode(value.number != 0.0f);
        else if (auto* form = dynamic_cast<FormField*>(&element)) form->GetEditor()->SetPasswordMode(value.number != 0.0f);
        return true;
    }
    if (key == L"clearButton") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetClearButtonEnabled(value.number != 0.0f);
        else if (auto* form = dynamic_cast<FormField*>(&element)) form->GetEditor()->SetClearButtonEnabled(value.number != 0.0f);
        return true;
    }
    if (key == L"readOnly") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetReadOnly(value.number != 0.0f);
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetReadOnly(value.number != 0.0f);
        else if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetReadOnly(value.number != 0.0f);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetReadOnly(value.number != 0.0f);
        return true;
    }
    if (key == L"multiline") return true; // TextEdit is natively multi-line; layout wrapping is controlled by wrapMode.
    if (key == L"showLineNumbers") { if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetShowLineNumbers(value.number != 0.0f); return true; }
    if (key == L"showCurrentLine") { if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetShowCurrentLine(value.number != 0.0f); return true; }
    if (key == L"wrapMode") { if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetWrapMode(value.number != 0.0f ? TextEdit::WrapMode::WidgetWidth : TextEdit::WrapMode::NoWrap); return true; }
    if (key == L"tabSize") { if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetTabSize(static_cast<int>(value.number)); return true; }

    // Toggles, ranges and numeric values.
    if (key == L"checked") {
        if (auto* check = dynamic_cast<CheckBox*>(&element)) check->SetChecked(value.number != 0.0f);
        else if (auto* toggle = dynamic_cast<ToggleSwitch*>(&element)) toggle->SetOn(value.number != 0.0f);
        else if (auto* radio = dynamic_cast<RadioButton*>(&element)) radio->SetChecked(value.number != 0.0f);
        return true;
    }
    if (key == L"triState") { if (auto* check = dynamic_cast<CheckBox*>(&element)) check->SetTriState(value.number != 0.0f); return true; }
    if (key == L"value") {
        if (auto* progress = dynamic_cast<ProgressBar*>(&element)) progress->SetValue(value.number);
        else if (auto* ring = dynamic_cast<ProgressRing*>(&element)) ring->SetValue(value.number);
        else if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetValue(value.number);
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetValue(value.number);
        else if (auto* rating = dynamic_cast<Rating*>(&element)) rating->SetValue(static_cast<int>(value.number));
        return true;
    }
    if (key == L"low") { if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetValue(value.number, range->GetHighValue(), false); return true; }
    if (key == L"high") { if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetValue(range->GetLowValue(), value.number, false); return true; }
    if (key == L"indeterminate") {
        if (auto* bar = dynamic_cast<ProgressBar*>(&element)) bar->SetIndeterminate(value.number != 0.0f);
        else if (auto* ring = dynamic_cast<ProgressRing*>(&element)) ring->SetIndeterminate(value.number != 0.0f);
        return true;
    }
    if (key == L"showText") { if (auto* bar = dynamic_cast<ProgressBar*>(&element)) bar->SetShowText(value.number != 0.0f); return true; }
    if (key == L"wheelStep") { if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) scroll->SetScrollWheelStep(value.number); return true; }
    if (key == L"scrollHorizontal") { if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) scroll->SetHorizontalScrollEnabled(value.number != 0.0f); return true; }
    if (key == L"scrollVertical") { if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) scroll->SetVerticalScrollEnabled(value.number != 0.0f); return true; }
    if (key == L"step") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetStep(value.number);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetStep(value.number);
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetStep(value.number);
        return true;
    }
    if (key == L"snap") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetSnapToStep(value.number != 0.0f);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetSnapToStep(value.number != 0.0f);
        return true;
    }
    if (key == L"thumbSize") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetThumbSize(value.number);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetThumbSize(value.number);
        return true;
    }
    if (key == L"trackHeight") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetTrackHeight(value.number);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetTrackHeight(value.number);
        return true;
    }
    if (key == L"decimals") { if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetDecimals(static_cast<int>(value.number)); return true; }
    if (key == L"spinButtons") { if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetSpinButtons(value.number != 0.0f); return true; }
    if (key == L"spinWidth") { if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetSpinWidth(value.number); return true; }
    if (key == L"wrap") { if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetWrap(value.number != 0.0f); return true; }
    if (key == L"editable") {
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetEditable(value.number != 0.0f);
        else if (auto* crumb = dynamic_cast<Breadcrumb*>(&element)) crumb->SetEditable(value.number != 0.0f);
        return true;
    }
    if (key == L"filterEnabled") { if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetFilterEnabled(value.number != 0.0f); return true; }
    if (key == L"open") {
        if (auto* drawer = dynamic_cast<Drawer*>(&element)) drawer->SetOpen(value.number != 0.0f, false);
        else if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetOpen(value.number != 0.0f);
        return true;
    }
    if (key == L"maxVisibleItems") { if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetMaxVisibleItems(static_cast<int>(value.number)); return true; }
    if (key == L"editText") { if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetEditText(value.text); return true; }
    if (key == L"query") { if (auto* search = dynamic_cast<SearchBox*>(&element)) search->SetQuery(value.text); return true; }
    if (key == L"itemHeight") {
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetListItemHeight(value.number);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetRowHeight(value.number);
        else if (auto* table = dynamic_cast<TableView*>(&element)) table->SetRowHeight(value.number);
        else if (auto* list = dynamic_cast<ListView*>(&element)) list->SetItemHeight(value.number);
        return true;
    }
    if (key == L"indicatorWidth") {
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetIndicatorWidth(value.number);
        else if (auto* list = dynamic_cast<ListView*>(&element)) list->SetIndicatorWidth(value.number);
        else if (auto* table = dynamic_cast<TableView*>(&element)) table->SetIndicatorWidth(value.number);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetIndicatorWidth(value.number);
        return true;
    }
    if (key == L"selectedIndex") {
        const int index = static_cast<int>(value.number);
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetSelectedIndex(index);
        else if (auto* tab = dynamic_cast<TabView*>(&element)) tab->SetSelectedIndex(index);
        else if (auto* list = dynamic_cast<ListView*>(&element)) list->SetSelectedIndex(index);
        else if (auto* radio = dynamic_cast<RadioGroup*>(&element)) radio->SetSelectedIndex(index);
        else if (auto* palette = dynamic_cast<ColorPalette*>(&element)) palette->Select(index);
        else if (auto* segmented = dynamic_cast<SegmentedControl*>(&element)) segmented->Select(index);
        else if (auto* pages = dynamic_cast<PageHost*>(&element)) pages->NavigateTo(index);
        else if (auto* navigation = dynamic_cast<NavigationView*>(&element)) {
            if (index >= 0 && index < static_cast<int>(navigation->PageCount())) navigation->Select(static_cast<std::size_t>(index));
        }
        return true;
    }
    if (key == L"scrollbar") return false;
    if (auto* scroll = dynamic_cast<ScrollViewer*>(&element); scroll && key.starts_with(L"bar")) {
        auto& style = ScrollStyleFor(*scroll);
        bool styleChanged = true;
        if (key == L"barWidth") style.width = value.number;
        else if (key == L"barMinLength") style.minLength = value.number;
        else if (key == L"barHitExtra") style.hitExtra = value.number;
        else if (key == L"barIdleSeconds") style.idleDelay = value.number;
        else if (key == L"barAutoShrink") style.autoShrink = value.number != 0.0f;
        else if (key == L"barShrunkRatio") style.shrinkRatio = value.number;
        else if (key == L"barThumbInset") style.thumbInset = value.number;
        else if (key == L"barThumbRadius" || key == L"barTrackRadius") style.cornerRadius = value.number;
        else if (key == L"barTrack") style.track = DecodeColor(value.text);
        else if (key == L"barThumb") style.thumb = DecodeColor(value.text);
        else if (key == L"barHoverThumb") style.hoverThumb = DecodeColor(value.text);
        else styleChanged = false;
        if (styleChanged) { scroll->SetScrollBarStyle(style); return true; }
        if (key == L"barHoverSpeed") { scroll->SetHoverAnimationSpeed(value.number); return true; }
        if (key == L"edgeBounce" || key == L"barHoverScale" || key == L"barHoverTrack" ||
            key == L"barDragTrack" || key == L"barDragThumb") return true;
    }
    if (key == L"hoverSeconds") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetHoverAnimationSpeed(value.number > 0.0f ? 1.0f / value.number : 1000.0f);
        return true;
    }
    if (key == L"animationSeconds") {
        if (auto* ring = dynamic_cast<ProgressRing*>(&element)) ring->SetAnimationSpeed(value.number > 0.0f ? 1.0f / value.number : 1.0f);
        else if (auto* chart = dynamic_cast<ChartBase*>(&element)) chart->SetAnimationDuration(value.number);
        return true;
    }
    if (key == L"transitionSeconds") { if (auto* host = dynamic_cast<PageHost*>(&element)) host->SetAnimationDuration(value.number); return true; }

    // Colours. Existing typed setters win; otherwise the public style-token
    // bridge keeps generic foreground/background/border overrides consistent.
    if (key == L"foreground") {
        const Color color = DecodeColor(value.text);
        if (auto* label = dynamic_cast<Label*>(&element)) label->SetTextColor(color);
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetTextColor(color);
        else if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetTextColor(color);
        else if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetTextColor(color);
        else if (auto* check = dynamic_cast<CheckBox*>(&element)) check->SetLabelColor(color);
        else if (auto* radio = dynamic_cast<RadioButton*>(&element)) radio->SetLabelColor(color);
        else if (auto* toggle = dynamic_cast<ToggleSwitch*>(&element)) toggle->SetLabelColor(color);
        else if (auto* icon = dynamic_cast<FontIcon*>(&element)) icon->SetColor(color);
        else if (auto* bar = dynamic_cast<ProgressBar*>(&element)) bar->SetTextColor(color);
        else if (auto* chart = dynamic_cast<ChartBase*>(&element)) chart->SetColors(color, color, color);
        else element.SetStyleValue(StyleTokens::TextColor, color);
        return true;
    }
    if (key == L"background") {
        const Color color = DecodeColor(value.text);
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetColors(color, button->GetHoverColor(), button->GetPressedColor());
        else if (auto* label = dynamic_cast<Label*>(&element)) label->SetBackgroundColor(color);
        else if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetBackgroundColor(color);
        else if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetBackgroundColor(color);
        else if (auto* card = dynamic_cast<Card*>(&element)) card->SetBackgroundColor(color);
        else if (auto* page = dynamic_cast<Page*>(&element)) page->SetBackgroundColor(color);
        else if (auto* chart = dynamic_cast<ChartBase*>(&element)) chart->SetBackgroundColor(color);
        else if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetNormalBgColor(color.ToD2D());
        else element.SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Solid(color));
        return true;
    }
    if (key == L"hoverBackground") {
        const Color color = DecodeColor(value.text);
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetColors(button->GetNormalColor(), color, button->GetPressedColor());
        else if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetHoverBackgroundColor(color);
        else if (auto* card = dynamic_cast<Card*>(&element)) card->SetHoverBackgroundColor(color);
        else if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetHoverBgColor(color.ToD2D());
        else element.SetStyleValue(StyleTokens::BackgroundFillHover, StyleFill::Solid(color));
        return true;
    }
    if (key == L"pressedBackground") {
        const Color color = DecodeColor(value.text);
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetColors(button->GetNormalColor(), button->GetHoverColor(), color);
        else element.SetStyleValue(StyleTokens::BackgroundFillPressed, StyleFill::Solid(color));
        return true;
    }
    if (key == L"borderColor") {
        const Color color = DecodeColor(value.text);
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetBorderColor(color);
        else if (auto* card = dynamic_cast<Card*>(&element)) card->SetBorderColor(color);
        else if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetBorderColor(color);
        else element.SetStyleValue(StyleTokens::BorderColor, color);
        return true;
    }
    if (key == L"focusBorder") { if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetFocusedBorderColor(DecodeColor(value.text)); return true; }
    if (key == L"focusBackground") { if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetFocusedBackgroundColor(DecodeColor(value.text)); return true; }
    if (key == L"accent") {
        const Color color = DecodeColor(value.text);
        if (auto* ring = dynamic_cast<ProgressRing*>(&element)) ring->SetColor(color);
        else if (auto* radio = dynamic_cast<RadioButton*>(&element)) radio->SetAccentColor(color);
        else if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetAccentColor(color);
        else if (auto* check = dynamic_cast<CheckBox*>(&element)) check->SetCheckColor(color);
        else if (auto* toggle = dynamic_cast<ToggleSwitch*>(&element)) toggle->SetColors(color, ToggleSwitch::DefaultOffColor, ToggleSwitch::DefaultKnobColor);
        else if (auto* tab = dynamic_cast<TabView*>(&element)) tab->SetIndicatorColor(color);
        else element.SetStyleValue(StyleTokens::IndicatorFill, color);
        return true;
    }
    if (key == L"fillColor") {
        const Color color = DecodeColor(value.text);
        if (auto* bar = dynamic_cast<ProgressBar*>(&element)) bar->SetFillColor(color);
        else if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetFillColor(color);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetFillColor(color);
        return true;
    }
    if (key == L"trackColor") {
        const Color color = DecodeColor(value.text);
        if (auto* bar = dynamic_cast<ProgressBar*>(&element)) bar->SetTrackColor(color);
        else if (auto* ring = dynamic_cast<ProgressRing*>(&element)) ring->SetTrackColor(color);
        else if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetTrackColor(color);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetTrackColor(color);
        return true;
    }
    if (key == L"thumbColor") {
        const Color color = DecodeColor(value.text);
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetThumbColor(color);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetThumbColor(color, color);
        return true;
    }
    if (key == L"icon") {
        const auto icon = static_cast<Icon>(static_cast<unsigned short>(value.number));
        if (auto* label = dynamic_cast<Label*>(&element)) label->SetIcon(icon);
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetIcon(icon);
        else if (auto* fontIcon = dynamic_cast<FontIcon*>(&element)) fontIcon->SetIcon(icon);
        else if (auto* expander = dynamic_cast<Expander*>(&element)) expander->SetIcon(icon);
        else if (auto* header = dynamic_cast<ExpanderHeader*>(&element)) header->icon = icon;
        return true;
    }
    if (key == L"iconSize") {
        if (auto* label = dynamic_cast<Label*>(&element)) label->SetIcon(label->GetIcon(), value.number);
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetIcon(button->GetIcon(), value.number);
        else if (auto* fontIcon = dynamic_cast<FontIcon*>(&element)) fontIcon->SetIconSize(value.number);
        else if (auto* expander = dynamic_cast<Expander*>(&element)) expander->SetIcon(expander->GetIcon(), value.number);
        else if (auto* header = dynamic_cast<ExpanderHeader*>(&element)) header->iconSize = value.number;
        return true;
    }
    if (key == L"iconColor") {
        const Color color = DecodeColor(value.text);
        if (auto* label = dynamic_cast<Label*>(&element)) label->SetIconColor(color);
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetIconColor(color);
        else if (auto* fontIcon = dynamic_cast<FontIcon*>(&element)) fontIcon->SetColor(color);
        return true;
    }
    if (key == L"imageFit") {
        if (auto* label = dynamic_cast<Label*>(&element)) label->SetImageFit(value.number != 0.0f);
        return true;
    }
    if (key == L"src") return true; // Resolved against the entry document by Runtime::ApplyResources.

    // Composite controls.
    if (key == L"title") {
        if (auto* expander = dynamic_cast<Expander*>(&element)) expander->SetTitle(value.text);
        else if (auto* header = dynamic_cast<ExpanderHeader*>(&element)) header->title = value.text;
        else if (auto* titleBar = dynamic_cast<TitleBar*>(&element)) titleBar->SetTitle(value.text);
        else if (auto* picker = dynamic_cast<PathPicker*>(&element)) picker->SetTitle(value.text);
        return true; // InfoBar/Notification/EmptyState are finalised together below.
    }
    if (key == L"subtitle") {
        if (auto* expander = dynamic_cast<Expander*>(&element)) expander->SetSubtitle(value.text);
        else if (auto* header = dynamic_cast<ExpanderHeader*>(&element)) header->subtitle = value.text;
        return true;
    }
    if (key == L"expanded") {
        if (auto* expander = dynamic_cast<Expander*>(&element)) expander->SetExpanded(value.number != 0.0f);
        else if (auto* header = dynamic_cast<ExpanderHeader*>(&element)) header->expanded = value.number != 0.0f;
        return true;
    }
    if (key == L"message" || key == L"action" || key == L"level" || key == L"durationMs") return true;
    if (key == L"closable") { if (auto* bar = dynamic_cast<InfoBar*>(&element)) bar->SetClosable(value.number != 0.0f); return true; }
    if (key == L"count") { if (auto* badge = dynamic_cast<Badge*>(&element)) badge->SetCount(static_cast<int>(value.number)); return true; }
    if (key == L"pageCount") { if (auto* pagination = dynamic_cast<Pagination*>(&element)) pagination->SetPageCount(static_cast<int>(value.number)); return true; }
    if (key == L"page") { if (auto* pagination = dynamic_cast<Pagination*>(&element)) pagination->GoTo(static_cast<int>(value.number)); return true; }
    if (key == L"path") {
        if (auto* crumb = dynamic_cast<Breadcrumb*>(&element)) crumb->SetPathText(value.text);
        else if (auto* picker = dynamic_cast<PathPicker*>(&element)) (void)picker->SetPath(value.text);
        return true;
    }
    if (key == L"mode") {
        if (auto* picker = dynamic_cast<PathPicker*>(&element)) {
            picker->SetMode(value.text == L"saveFile" ? PathPicker::Mode::SaveFile :
                (value.text == L"folder" ? PathPicker::Mode::Folder : PathPicker::Mode::OpenFile));
        }
        return true;
    }
    if (key == L"selected") { if (auto* tag = dynamic_cast<Tag*>(&element)) tag->SetSelected(value.number != 0.0f); return true; }
    if (key == L"caption") { if (auto* form = dynamic_cast<FormField*>(&element)) form->SetCaption(value.text); return true; }
    if (key == L"helpText") { if (auto* form = dynamic_cast<FormField*>(&element)) form->SetHelpText(value.text); return true; }
    if (key == L"orientation") {
        const int v = static_cast<int>(value.number);
        if (auto* radio = dynamic_cast<RadioGroup*>(&element)) radio->SetOrientation(v == 0 ? RadioGroup::Orientation::Vertical : RadioGroup::Orientation::Horizontal);
        else if (auto* split = dynamic_cast<SplitView*>(&element)) split->SetOrientation(v == 0 ? SplitView::Orientation::Vertical : SplitView::Orientation::Horizontal);
        else if (auto* bars = dynamic_cast<BarChart*>(&element)) bars->SetOrientation(v == 0 ? BarChart::Orientation::Vertical : BarChart::Orientation::Horizontal);
        return true;
    }
    if (key == L"itemSpacing") { if (auto* radio = dynamic_cast<RadioGroup*>(&element)) radio->SetItemSpacing(value.number); return true; }
    if (key == L"splitRatio") { if (auto* split = dynamic_cast<SplitView*>(&element)) split->SetSplitRatio(value.number); return true; }
    if (key == L"splitterWidth") { if (auto* split = dynamic_cast<SplitView*>(&element)) split->SetSplitterWidth(value.number); return true; }
    if (key == L"firstText") { if (auto* split = dynamic_cast<SplitView*>(&element)) split->SetFirst(std::make_shared<Label>(value.text)); return true; }
    if (key == L"secondText") { if (auto* split = dynamic_cast<SplitView*>(&element)) split->SetSecond(std::make_shared<Label>(value.text)); return true; }
    if (key == L"side") { if (auto* drawer = dynamic_cast<Drawer*>(&element)) drawer->SetSide(static_cast<DrawerSide>(static_cast<int>(value.number))); return true; }
    if (key == L"drawerMode") { if (auto* drawer = dynamic_cast<Drawer*>(&element)) drawer->SetMode(static_cast<DrawerMode>(static_cast<int>(value.number))); return true; }
    if (key == L"panelSize") { if (auto* drawer = dynamic_cast<Drawer*>(&element)) drawer->SetPanelSize(value.number); return true; }
    if (key == L"modal") { if (auto* drawer = dynamic_cast<Drawer*>(&element)) drawer->SetModal(value.number != 0.0f); return true; }

    // Date and time.
    if (key == L"date") {
        const SYSTEMTIME d = ParseDateText(value.text);
        if (auto* picker = dynamic_cast<DatePicker*>(&element)) picker->SetDate(d.wYear, d.wMonth, d.wDay);
        else if (auto* calendar = dynamic_cast<Calendar*>(&element)) calendar->SetDate(d.wYear, d.wMonth, d.wDay);
        return true;
    }
    if (key == L"time") { if (auto* picker = dynamic_cast<TimePicker*>(&element)) { const SYSTEMTIME t = ParseTimeText(value.text); picker->SetTime(t.wHour, t.wMinute, t.wSecond); } return true; }
    if (key == L"dateTime") { if (auto* picker = dynamic_cast<DateTimePicker*>(&element)) picker->SetValue(ParseDateTimeText(value.text)); return true; }
    if (key == L"minDate" || key == L"maxDate") {
        const SYSTEMTIME date = ParseDateText(value.text);
        if (auto* picker = dynamic_cast<DatePicker*>(&element)) {
            const bool applied = key == L"minDate"
                ? picker->SetMinDate(date.wYear, date.wMonth, date.wDay)
                : picker->SetMaxDate(date.wYear, date.wMonth, date.wDay);
            Require(applied, L"Invalid DatePicker limits");
        }
        return true;
    }
    if (key == L"minTime" || key == L"maxTime") {
        const SYSTEMTIME time = ParseTimeText(value.text);
        if (auto* picker = dynamic_cast<TimePicker*>(&element)) {
            const bool applied = key == L"minTime"
                ? picker->SetMinTime(time.wHour, time.wMinute, time.wSecond)
                : picker->SetMaxTime(time.wHour, time.wMinute, time.wSecond);
            Require(applied, L"Invalid TimePicker limits");
        }
        return true;
    }
    if (key == L"precision") {
        if (auto* picker = dynamic_cast<DatePicker*>(&element)) {
            if (value.text == L"year") picker->SetSelectionPrecision(DatePicker::SelectionPrecision::Year);
            else if (value.text == L"month") picker->SetSelectionPrecision(DatePicker::SelectionPrecision::Month);
            else if (value.text == L"day") picker->SetSelectionPrecision(DatePicker::SelectionPrecision::Day);
            else throw RuntimeFailure(L"Invalid DatePicker precision " + value.text);
        } else if (auto* picker = dynamic_cast<TimePicker*>(&element)) {
            if (value.text == L"hour") picker->SetSelectionPrecision(TimePicker::SelectionPrecision::Hour);
            else if (value.text == L"minute") picker->SetSelectionPrecision(TimePicker::SelectionPrecision::Minute);
            else if (value.text == L"second") picker->SetSelectionPrecision(TimePicker::SelectionPrecision::Second);
            else throw RuntimeFailure(L"Invalid TimePicker precision " + value.text);
        }
        return true;
    }
    if (key == L"startDate" || key == L"endDate") return true; // Both bounds are applied together below.

    // Data widgets: scalar switches; arrays and matrices are hydrated below.
    if (key == L"emptyText") { if (auto* list = dynamic_cast<ListView*>(&element)) list->SetEmptyText(value.text); return true; }
    if (key == L"checkable") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetCheckable(value.number != 0.0f);
        else if (auto* list = dynamic_cast<ListView*>(&element)) list->SetCheckable(value.number != 0.0f);
        else if (auto* table = dynamic_cast<TableView*>(&element)) table->SetCheckable(value.number != 0.0f);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetCheckable(value.number != 0.0f);
        return true;
    }
    if (key == L"gridVisible") {
        if (auto* table = dynamic_cast<TableView*>(&element)) table->SetGridVisible(value.number != 0.0f);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetGridVisible(value.number != 0.0f);
        return true;
    }
    if (key == L"stretchLastColumn") {
        if (auto* table = dynamic_cast<TableView*>(&element)) table->SetStretchLastColumn(value.number != 0.0f);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetStretchLastColumn(value.number != 0.0f);
        return true;
    }
    if (key == L"headerVisible") {
        if (auto* table = dynamic_cast<TableView*>(&element)) table->SetHeaderVisible(value.number != 0.0f);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetHeaderVisible(value.number != 0.0f);
        return true;
    }
    if (key == L"alternatingRows") {
        if (auto* list = dynamic_cast<ListView*>(&element)) list->SetAlternatingRowColors(value.number != 0.0f);
        else if (auto* table = dynamic_cast<TableView*>(&element)) table->SetAlternatingRowColors(value.number != 0.0f);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetAlternatingRowColors(value.number != 0.0f);
        return true;
    }

    // Charts and remaining professional widgets.
    if (key == L"donut") { if (auto* pie = dynamic_cast<PieChart*>(&element)) pie->SetDonut(value.number); return true; }
    if (key == L"lineWidth") { if (auto* line = dynamic_cast<LineChart*>(&element)) line->SetLineWidth(value.number); return true; }
    if (key == L"smooth") { if (auto* line = dynamic_cast<LineChart*>(&element)) line->SetSmooth(value.number != 0.0f); return true; }
    if (key == L"dashed") { if (auto* line = dynamic_cast<LineChart*>(&element)) line->SetDashed(value.number != 0.0f); return true; }
    if (key == L"showMarkers") { if (auto* line = dynamic_cast<LineChart*>(&element)) line->SetShowMarkers(value.number != 0.0f); return true; }
    if (key == L"areaFill") { if (auto* line = dynamic_cast<LineChart*>(&element)) line->SetAreaFill(value.number != 0.0f); return true; }
    if (key == L"showLegend") {
        if (auto* pie = dynamic_cast<PieChart*>(&element)) pie->SetShowLegend(value.number != 0.0f);
        else if (auto* chart = dynamic_cast<ChartBase*>(&element)) chart->SetShowLegend(value.number != 0.0f);
        return true;
    }
    if (key == L"showValues") { if (auto* chart = dynamic_cast<ChartBase*>(&element)) chart->SetShowValues(value.number != 0.0f); return true; }
    if (key == L"showGrid") { if (auto* chart = dynamic_cast<ChartBase*>(&element)) chart->SetShowGrid(value.number != 0.0f); return true; }
    if (key == L"animate") { if (auto* chart = dynamic_cast<ChartBase*>(&element)) chart->SetAnimationEnabled(value.number != 0.0f); return true; }
    if (key == L"zoom") {
        if (auto* image = dynamic_cast<ImageViewer*>(&element)) image->SetZoom(value.number);
        else if (auto* pie = dynamic_cast<PieChart*>(&element)) pie->SetZoom(value.number);
        return true;
    }
    if (key == L"fallback") { if (auto* web = dynamic_cast<WebView*>(&element)) web->SetFallback(value.text); return true; }
    if (key == L"extensions") {
        if (auto* drop = dynamic_cast<FileDropZone*>(&element)) {
            Require(drop->SetExtensions(ReadStringList(value)),
                L"FileDropZone extensions must start with a dot (for example .png)");
        }
        return true;
    }
    if (key == L"kind") { if (auto* caption = dynamic_cast<CaptionButton*>(&element)) caption->SetKind(static_cast<CaptionButton::Kind>(static_cast<int>(value.number))); return true; }
    if (key == L"chord") {
        if (auto* hotkey = dynamic_cast<HotKeyBox*>(&element)) hotkey->SetChord(ParseKeyChordText(value.text));
        return true;
    }

    // Structured keys are intentionally handled at document-finalisation time.
    if (key == L"items" || key == L"subtitles" || key == L"headers" || key == L"rows" ||
        key == L"columns" || key == L"nodes" || key == L"links" || key == L"categories" ||
        key == L"values" || key == L"series" || key == L"labels" || key == L"bytes" || key == L"shapes" ||
        key == L"buttonMode" || key == L"buttonSpacing" || key == L"itemIcons" ||
        key == L"itemDisabled" || key == L"itemHeights" || key == L"itemValues" ||
        key == L"valueMin" || key == L"valueMax") return true;
    return false;
}

inline const Json* PropPtr(const NodeSpec& node, const Str& key) {
    auto it = node.props.find(key);
    return it == node.props.end() ? nullptr : &it->second;
}

inline Str JsonCellText(const Json& value) {
    if (value.kind == Json::String) return value.text;
    if (value.kind == Json::Boolean) return value.number != 0.0f ? L"true" : L"false";
    if (value.kind == Json::Number) {
        wchar_t buffer[64]{};
        swprintf_s(buffer, L"%.12g", static_cast<double>(value.number));
        return buffer;
    }
    return L"";
}

inline bool IsStructuredKey(const Str& key) {
    return key == L"items" || key == L"subtitles" || key == L"headers" || key == L"rows" ||
        key == L"columns" || key == L"nodes" || key == L"links" || key == L"categories" ||
        key == L"values" || key == L"series" || key == L"labels" || key == L"bytes" ||
        key == L"shapes" || key == L"colors" || key == L"color" || key == L"low" ||
        key == L"high" || key == L"rowGap" || key == L"columnGap" || key == L"spacing" ||
        key == L"valueMin" || key == L"valueMax" || key == L"page" || key == L"pageCount" ||
        key == L"startDate" || key == L"endDate" || key == L"message" || key == L"title" ||
        key == L"text" || key == L"level" || key == L"closable" || key == L"durationMs" ||
        key == L"action" || key == L"selectedIndex" || key == L"item" || key == L"selected" ||
        key == L"buttonMode" || key == L"buttonSpacing" || key == L"itemIcons" ||
        key == L"itemDisabled" || key == L"itemHeights" || key == L"itemValues" ||
        key == L"dropItems" || key == L"dropSelectedIndex" || key == L"chord";
}

// Structured JSON hydration runs after scalar props so order is deterministic
// (for example a TabView's items are created before selectedIndex is applied).
inline void FinalizeStructured(UIElement& element, const NodeSpec& node, const NodeSpec* previous = nullptr) {
    if (auto* hotkey = dynamic_cast<HotKeyBox*>(&element)) {
        if (const Json* chord = PropPtr(node, L"chord")) hotkey->SetChord(ParseKeyChordText(chord->text));
    }
    if (auto* button = dynamic_cast<Button*>(&element)) {
        if (const Json* drop = PropPtr(node, L"dropItems")) {
            const int selected = PropPtr(node, L"dropSelectedIndex")
                ? static_cast<int>(PropPtr(node, L"dropSelectedIndex")->number) : -1;
            button->SetDropItems(ReadStringList(*drop), selected);
            if (const Json* writeBack = PropPtr(node, L"dropWriteBack")) button->SetDropWriteBack(writeBack->number != 0.0f);
            if (const Json* open = PropPtr(node, L"dropOpenOnClick")) button->SetDropOpenOnClick(open->number != 0.0f);
            if (const Json* width = PropPtr(node, L"dropArrowWidth")) button->SetDropArrowWidth(width->number);
        }
    }
    // Grid gap pair.
    if (auto* grid = dynamic_cast<GridLayout*>(&element)) {
        const Json* spacing = PropPtr(node, L"spacing");
        const Json* columnGap = PropPtr(node, L"columnGap");
        const Json* rowGap = PropPtr(node, L"rowGap");
        if (columnGap || rowGap) {
            const float base = spacing ? spacing->number : 0.0f;
            grid->SetSpacing(columnGap ? columnGap->number : base, rowGap ? rowGap->number : base);
        }
    }

    // RangeSlider: range sets the bounds, low/high set the selected interval.
    if (auto* range = dynamic_cast<RangeSlider*>(&element)) {
        range->SetRange(node.low, node.high);
        const float low = PropPtr(node, L"low") ? PropPtr(node, L"low")->number :
            node.low + (node.high - node.low) * 0.25f;
        const float high = PropPtr(node, L"high") ? PropPtr(node, L"high")->number :
            node.low + (node.high - node.low) * 0.75f;
        range->SetValue(low, high, false);
    }

    const Json* itemsValue = PropPtr(node, L"items");
    // Item-backed controls are patched in place. Only rebuild their native
    // item list when the declarative list actually changed: unrelated edits
    // (selection, width, enabled, ...) must preserve live rows, selection and
    // any content the host attached.
    const Json* previousItems = previous ? PropPtr(*previous, L"items") : nullptr;
    bool itemsChanged = previous == nullptr || previous->items != node.items;
    if (!itemsChanged) {
        if ((previousItems == nullptr) != (itemsValue == nullptr)) itemsChanged = true;
        else if (previousItems && *previousItems != *itemsValue) itemsChanged = true;
    }
    std::vector<Str> items;
    if (itemsValue) items = ReadStringList(*itemsValue);
    else items = node.items;

    if (itemsChanged) {
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) {
            if (node.type != L"ComboBox" && node.type != L"AutoCompleteBox") { /* other combo-derived types are not list-backed */ }
            else {
                const Str keepText = combo->GetSelectedText();
                const int keepIndex = combo->GetSelectedIndex();
                combo->SetItems(items);
                if (const Json* selected = PropPtr(node, L"selectedIndex")) combo->SetSelectedIndex(static_cast<int>(selected->number));
                else if (previous && keepIndex >= 0) {
                    auto found = std::find(items.begin(), items.end(), keepText);
                    combo->SetSelectedIndex(found == items.end() ? -1 : static_cast<int>(found - items.begin()));
                }
            }
        }
        if (node.type == L"SegmentedControl") {
            auto& segmented = static_cast<SegmentedControl&>(element);
            segmented.SetItems(items);
            if (const Json* selected = PropPtr(node, L"selectedIndex")) segmented.Select(static_cast<int>(selected->number));
        } else if ((node.type == L"TabView" || node.type == L"RibbonBar") && node.children.empty()) {
            auto& tabs = static_cast<TabView&>(element);
            tabs.ClearTabs();
            for (const auto& name : items) {
                tabs.AddTab(name, std::make_shared<Label>(name + L" content"));
            }
            if (const Json* selected = PropPtr(node, L"selectedIndex")) tabs.SetSelectedIndex(static_cast<int>(selected->number));
        } else if (node.type == L"ListView") {
            auto& list = static_cast<ListView&>(element);
            if (const Json* buttonMode = PropPtr(node, L"buttonMode")) list.SetButtonMode(buttonMode->number != 0.0f);
            if (const Json* spacing = PropPtr(node, L"buttonSpacing")) list.SetButtonSpacing(spacing->number);
            list.BeginUpdate();
            list.Clear();
            const Json* iconsJson = PropPtr(node, L"itemIcons");
            const Json* disabledJson = PropPtr(node, L"itemDisabled");
            const Json* heightsJson = PropPtr(node, L"itemHeights");
            const Json* valuesJson = PropPtr(node, L"itemValues");
            const auto icons = iconsJson ? ReadNumberList(*iconsJson) : std::vector<double>{};
            const auto disabled = disabledJson ? ReadNumberList(*disabledJson) : std::vector<double>{};
            const auto heights = heightsJson ? ReadNumberList(*heightsJson) : std::vector<double>{};
            const auto values = valuesJson ? ReadNumberList(*valuesJson) : std::vector<double>{};
            const bool richRows = !icons.empty() || !disabled.empty() || !heights.empty();
            if (!richRows) for (const auto& item : items) list.AddItem(item);
            for (std::size_t i = 0; i < items.size(); ++i) {
                const bool group = i < disabled.size() && disabled[i] != 0.0;
                if (richRows) {
                    auto label = std::make_shared<Label>(items[i]);
                    if (i < icons.size() && icons[i] > 0.0) {
                        label->SetIcon(static_cast<Icon>(static_cast<unsigned short>(icons[i])), group ? 10.0f : 16.0f);
                    }
                    label->SetIconSpacing(group ? 6.0f : 9.0f);
                    label->SetFontSize(group ? 11.0f : 13.5f);
                    if (group) label->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
                    label->SetPadding(group ? Thickness(5.0f, 0.0f, 4.0f, 0.0f)
                        : Thickness(12.0f, 0.0f, 4.0f, 0.0f));
                    list.AddItemWidget(label);
                }
                if (group) list.SetItemDisabled(static_cast<int>(i), true);
                if (i < heights.size()) list.SetItemHeightAt(static_cast<int>(i), static_cast<float>(heights[i]));
            }
            list.EndUpdate();
            if (const Json* selected = PropPtr(node, L"selectedIndex")) {
                const int wanted = static_cast<int>(selected->number);
                int row = wanted;
                if (!values.empty()) {
                    row = -1;
                    for (std::size_t i = 0; i < values.size(); ++i) {
                        if (static_cast<int>(values[i]) == wanted) { row = static_cast<int>(i); break; }
                    }
                }
                list.SetSelectedIndex(row);
            }
        } else if (node.type == L"SettingsList") {
            auto& list = static_cast<SettingsList&>(element);
            list.ClearRows();
            const Json* subtitles = PropPtr(node, L"subtitles");
            std::vector<Str> sub = subtitles ? ReadStringList(*subtitles) : std::vector<Str>{};
            for (std::size_t i = 0; i < items.size(); ++i) {
                list.AddRow(Icon::None, items[i], i < sub.size() ? sub[i] : L"");
            }
        } else if (node.type == L"TagInput") {
            auto& tags = static_cast<TagInput&>(element);
            (void)tags.SetTags(items);
        } else if (node.type == L"NavigationView" && node.children.empty()) {
            auto& navigation = static_cast<NavigationView&>(element);
            while (navigation.PageCount() > 0) navigation.RemovePage(navigation.PageCount() - 1);
            for (const auto& name : items) navigation.AddPage(name, std::make_shared<Label>(name + L" page"));
            if (const Json* selected = PropPtr(node, L"selectedIndex")) {
                if (selected->number >= 0.0f && selected->number < static_cast<float>(items.size())) navigation.Select(static_cast<std::size_t>(selected->number));
            }
        } else if (node.type == L"RadioGroup") {
            // RadioGroup keeps its radio buttons in a private vector and exposes
            // append/select only, so hydrate the initial declarative sequence.
            auto& group = static_cast<RadioGroup&>(element);
            if (group.GetItemCount() == 0) {
                const int selected = PropPtr(node, L"selectedIndex") ? static_cast<int>(PropPtr(node, L"selectedIndex")->number) : -1;
                for (int i = 0; i < static_cast<int>(items.size()); ++i) {
                    group.AddItemSelected(items[static_cast<std::size_t>(i)], i == selected);
                }
                if (selected >= 0 && selected < static_cast<int>(items.size())) group.SetSelectedIndex(selected);
            }
        } else if (node.type == L"MenuBar") {
            auto& bar = static_cast<MenuBar&>(element);
            if (bar.MenuCount() == 0) for (const auto& name : items) (void)bar.AddMenu(name);
        } else if (node.type == L"StatusBar") {
            auto& bar = static_cast<StatusBar&>(element);
            if (bar.PanelCount() == 0) for (const auto& name : items) (void)bar.AddPanel(name, false);
        }
    }

    // EmptyState: rebuild its visible title/message/action from public ColumnBox APIs.
    if (auto* empty = dynamic_cast<EmptyState*>(&element)) {
        const Json* title = PropPtr(node, L"title");
        const Json* message = PropPtr(node, L"message");
        const Json* action = PropPtr(node, L"action");
        if (title || message || action) {
            empty->ClearChildren();
            auto heading = std::make_shared<Label>(title ? title->text : L"");
            heading->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            empty->AddChild(heading);
            if (message) {
                auto detail = std::make_shared<Label>(message->text);
                detail->SetTextOverflow(Label::TextOverflow::Wrap);
                empty->AddChild(detail);
            }
            if (action && !action->text.empty()) empty->AddChild(std::make_shared<Button>(action->text));
        }
    }

    // InfoBar and Notification need their complete message + level combination.
    const bool compositeMessage = PropPtr(node, L"message") || PropPtr(node, L"title") ||
        PropPtr(node, L"level") || PropPtr(node, L"closable") || PropPtr(node, L"durationMs") ||
        (node.type == L"Notification" && PropPtr(node, L"text"));
    if (compositeMessage && (node.type == L"InfoBar" || node.type == L"Notification")) {
        const Json* textProp = PropPtr(node, L"message");
        if (!textProp) textProp = PropPtr(node, L"title");
        if (!textProp) textProp = PropPtr(node, L"text");
        const Str text = textProp ? textProp->text : L"";
        const InfoLevel level = static_cast<InfoLevel>(PropPtr(node, L"level") ? static_cast<int>(PropPtr(node, L"level")->number) : 0);
        auto* bar = dynamic_cast<InfoBar*>(&element);
        if (auto* notification = dynamic_cast<Notification*>(&element)) {
            while (notification->Count() > 0) notification->Next();
            notification->ClearHistory();
            const int duration = PropPtr(node, L"durationMs") ? static_cast<int>(PropPtr(node, L"durationMs")->number) : 3000;
            if (!text.empty()) notification->Enqueue(text, level, duration);
        } else if (bar) {
            bar->ShowMessage(text, level);
        }
        if (bar && PropPtr(node, L"closable")) bar->SetClosable(PropPtr(node, L"closable")->number != 0.0f);
    }

    if (auto* toasts = dynamic_cast<ToastStack*>(&element)) {
        if (itemsValue && toasts->Count() == 0) {
            for (const auto& item : ReadStringList(*itemsValue)) toasts->Push(item, InfoLevel::Info, 0);
        }
    }

    // Pagination: count first so page can be clamped against the final count.
    if (auto* pagination = dynamic_cast<Pagination*>(&element)) {
        if (const Json* count = PropPtr(node, L"pageCount")) pagination->SetPageCount(static_cast<int>(count->number));
        if (const Json* page = PropPtr(node, L"page")) pagination->GoTo(static_cast<int>(page->number));
    }

    // DateRangePicker: one atomic range update.
    if (auto* range = dynamic_cast<DateRangePicker*>(&element)) {
        const Json* start = PropPtr(node, L"startDate");
        const Json* end = PropPtr(node, L"endDate");
        if (start || end) {
            const auto current = range->GetRange();
            const SYSTEMTIME first = start ? ParseDateText(start->text) : current.first;
            const SYSTEMTIME last = end ? ParseDateText(end->text) : current.second;
            Require(range->SetRange(first, last), L"Invalid date range on " + node.type);
        }
    }

    // Colour palette / picker.
    if (node.type == L"ColorPalette") {
        if (const Json* colors = PropPtr(node, L"colors")) {
            std::vector<Color> palette;
            for (const auto& text : ReadStringList(*colors)) palette.push_back(DecodeColor(text));
            static_cast<ColorPalette&>(element).SetColors(std::move(palette));
        }
        if (const Json* selected = PropPtr(node, L"selectedIndex")) {
            static_cast<ColorPalette&>(element).Select(static_cast<int>(selected->number));
        }
    } else if (node.type == L"ColorPicker") {
        if (const Json* color = PropPtr(node, L"color")) static_cast<ColorPicker&>(element).SetColor(DecodeColor(color->text));
    }

    // HexView bytes.
    if (auto* hex = dynamic_cast<HexView*>(&element)) {
        if (const Json* bytes = PropPtr(node, L"bytes")) {
            std::vector<unsigned char> data;
            for (double value : ReadNumberList(*bytes)) {
                Require(std::floor(value) == value, L"HexView bytes must be integers");
                data.push_back(static_cast<unsigned char>(value));
            }
            hex->SetBytes(std::move(data));
        } else if (previous && previous->props.contains(L"bytes")) {
            hex->SetBytes({});
        }
    }

    // ListView (exact type; LogViewer/HexView inherit but own their models).
    if (auto* log = dynamic_cast<LogViewer*>(&element)) {
        if (itemsValue || previous && previous->props.contains(L"items")) {
            log->Clear();
            for (const auto& item : items) log->Append(item, InfoLevel::Info);
        }
    }

    // TableView and DataGrid matrix hydration.
    if ((node.type == L"TableView" || node.type == L"DataGrid") && [&] {
            return PropPtr(node, L"rows") || PropPtr(node, L"columns") || PropPtr(node, L"headers") ||
                (previous && (previous->props.contains(L"rows") || previous->props.contains(L"columns") || previous->props.contains(L"headers")));
        }()) {
        auto& table = static_cast<TableView&>(element);
        const Json* columns = PropPtr(node, L"columns");
        if (!columns) columns = PropPtr(node, L"headers");
        std::vector<Str> headers = columns ? ReadStringList(*columns) : std::vector<Str>{};
        const Json* rows = PropPtr(node, L"rows");
        int columnsCount = static_cast<int>(headers.size());
        if (rows) {
            Require(rows->kind == Json::Array, L"rows must be an array");
            for (const auto& row : rows->items) {
                Require(row.kind == Json::Array, L"TableView row must be an array");
                columnsCount = (std::max)(columnsCount, static_cast<int>(row.items.size()));
            }
        }
        // TableView stores a dense row x column matrix. Reject documents that
        // would turn a tiny sparse JSON object into an unbounded native
        // allocation before any SetRowCount/SetColumnCount call is made.
        constexpr std::size_t kMaxDeclarativeRows = 100000;
        constexpr std::size_t kMaxDeclarativeColumns = 4096;
        constexpr std::size_t kMaxDeclarativeCells = 500000;
        const std::size_t rowCount = rows ? rows->items.size() : 0;
        Require(rowCount <= kMaxDeclarativeRows, L"TableView row count exceeds declarative budget");
        Require(static_cast<std::size_t>((std::max)(0, columnsCount)) <= kMaxDeclarativeColumns,
            L"TableView column count exceeds declarative budget");
        Require(rowCount == 0 || columnsCount <= 0 ||
            rowCount <= kMaxDeclarativeCells / static_cast<std::size_t>(columnsCount),
            L"TableView cell count exceeds declarative budget");
        if (columns || rows || previous) {
            // Do not resize the old rows to the new width: two valid documents
            // can have an old-row-count x new-column-count far over budget.
            table.BeginUpdate();
            try {
                table.SetRowCount(0);
                table.SetColumnCount(columnsCount);
                table.SetHorizontalHeaderLabels(headers);
                if (rows) {
                    table.SetRowCount(static_cast<int>(rowCount));
                    for (int r = 0; r < static_cast<int>(rowCount); ++r) {
                        const auto& row = rows->items[r].items;
                        for (int c = 0; c < static_cast<int>(row.size()); ++c) table.SetItem(r, c, JsonCellText(row[c]));
                    }
                }
            } catch (...) {
                table.EndUpdate();
                throw;
            }
            table.EndUpdate();
        }
    }

    // TreeView hierarchical or flat nodes.
    if (auto* tree = dynamic_cast<TreeView*>(&element)) {
        if (node.type == L"TreeView" && (PropPtr(node, L"nodes") || PropPtr(node, L"headers") ||
            previous && (previous->props.contains(L"nodes") || previous->props.contains(L"headers")))) {
            // TreeView resizes every row to columnCount on insertion. Resolve
            // the widest descendant before touching the live tree on reload.
            const Json* labels = PropPtr(node, L"headers");
            const auto headers = labels ? ReadStringList(*labels) : std::vector<Str>{};
            std::size_t width = (std::max)(std::size_t{1}, headers.size());
            struct Row {
                std::vector<Str> cells;
                int depth;
                const Json* expanded;
            };
            std::vector<Row> rows;
            auto read = [&](auto&& self, const Json& raw, int depth) -> void {
                Require(depth < 64, L"TreeView nodes too deep");
                Row row{ {}, depth, nullptr };
                const Json* children = nullptr;
                if (raw.kind == Json::String) row.cells.push_back(raw.text);
                else {
                    Require(raw.kind == Json::Object, L"TreeView node must be string or object");
                    raw.Keys({ L"text", L"title", L"columns", L"expanded", L"children" });
                    if (raw.members.contains(L"columns")) row.cells = ReadStringList(raw.At(L"columns"));
                    else row.cells.push_back(raw.At(raw.members.contains(L"text") ? L"text" : L"title").StringValue());
                    if (raw.members.contains(L"expanded")) {
                        row.expanded = &raw.At(L"expanded");
                        Require(row.expanded->kind == Json::Boolean, L"TreeView expanded must be boolean");
                    }
                    if (raw.members.contains(L"children")) children = &raw.At(L"children");
                }
                width = (std::max)(width, row.cells.size());
                Require(width <= 4096 && rows.size() < 100000 && rows.size() < 500000 / width,
                    L"TreeView rows or columns exceed declarative budget");
                rows.push_back(std::move(row));
                if (children) {
                    Require(children->kind == Json::Array, L"TreeView children must be an array");
                    for (const auto& child : children->items) self(self, child, depth + 1);
                }
            };
            if (const Json* roots = PropPtr(node, L"nodes")) {
                Require(roots->kind == Json::Array, L"TreeView nodes must be an array");
                for (const auto& root : roots->items) read(read, root, 0);
            }
            Require(width <= 4096, L"TreeView column count exceeds declarative budget");
            tree->Clear();
            if (tree->GetColumnCount() != static_cast<int>(width)) tree->SetColumnCount(static_cast<int>(width));
            tree->SetHeaderLabels(headers);
            std::shared_ptr<TreeNode> path[64];
            tree->BeginBatch();
            try {
                for (const auto& row : rows) {
                    auto& current = path[row.depth];
                    current = row.depth ? tree->AddChild(path[row.depth - 1], row.cells) : tree->AddRoot(row.cells);
                    if (row.expanded) current->expanded = row.expanded->number != 0.0f;
                }
            } catch (...) {
                tree->EndBatch();
                throw;
            }
            tree->EndBatch();
        }
    }

    // DiagramCanvas nodes/links (constructor has no Clear API; hydrate the initial empty canvas).
    if (auto* diagram = dynamic_cast<DiagramCanvas*>(&element)) {
        if (const Json* nodes = PropPtr(node, L"nodes"); nodes && diagram->NodeCount() == 0) {
            Require(nodes->kind == Json::Array, L"DiagramCanvas nodes must be an array");
            for (const auto& raw : nodes->items) {
                Require(raw.kind == Json::Object, L"DiagramCanvas node must be an object");
                raw.Keys({ L"title", L"text", L"x", L"y" });
                const Json& title = raw.members.contains(L"title") ? raw.At(L"title") : raw.At(L"text");
                const float x = raw.members.contains(L"x") ? raw.At(L"x").number : 24.0f;
                const float y = raw.members.contains(L"y") ? raw.At(L"y").number : 24.0f;
                (void)diagram->AddNode(title.StringValue(), x, y);
            }
        }
        if (const Json* links = PropPtr(node, L"links"); links && diagram->EdgeCount() == 0) {
            Require(links->kind == Json::Array, L"DiagramCanvas links must be an array");
            for (const auto& link : links->items) {
                Require(link.kind == Json::Array && link.items.size() == 2, L"DiagramCanvas link must be [from,to]");
                Require(link.items[0].kind == Json::Number && link.items[1].kind == Json::Number,
                    L"DiagramCanvas link must be [from,to]");
                const float fromValue = link.items[0].number;
                const float toValue = link.items[1].number;
                Require(std::floor(fromValue) == fromValue && std::floor(toValue) == toValue,
                    L"DiagramCanvas link indices must be integers");
                const int from = static_cast<int>(fromValue);
                const int to = static_cast<int>(toValue);
                Require(from != to, L"DiagramCanvas link cannot form a self-loop");
                Require(diagram->Link(from, to), L"DiagramCanvas link is invalid or duplicated");
            }
        }
    }

    // Chart data. Axes use valueMin/valueMax as a pair.
    if (auto* chart = dynamic_cast<ChartBase*>(&element)) {
        const Json* minValue = PropPtr(node, L"valueMin");
        const Json* maxValue = PropPtr(node, L"valueMax");
        if (minValue && maxValue) Require(maxValue->number > minValue->number, L"valueMax must exceed valueMin");
        if (auto* pie = dynamic_cast<PieChart*>(&element)) {
            const Json* labels = PropPtr(node, L"labels");
            const Json* values = PropPtr(node, L"values");
            if (labels || values || previous && (previous->props.contains(L"labels") || previous->props.contains(L"values"))) {
                pie->Clear();
                std::vector<Str> names = labels ? ReadStringList(*labels) : std::vector<Str>{};
                std::vector<double> slices = values ? ReadNumberList(*values) : std::vector<double>{};
                if (labels && values) Require(names.size() == slices.size(), L"PieChart labels and values must have equal length");
                const std::size_t count = labels ? names.size() : slices.size();
                for (std::size_t i = 0; i < count; ++i) {
                    pie->AddSlice(labels ? names[i] : (L"Slice " + std::to_wstring(i + 1)),
                        values ? slices[i] : 0.0);
                }
            }
        } else if (node.type == L"BarChart" || node.type == L"LineChart") {
            const Json* categories = PropPtr(node, L"categories");
            const Json* values = PropPtr(node, L"values");
            const Json* series = PropPtr(node, L"series");
            if (categories || values || series || previous && (previous->props.contains(L"categories") || previous->props.contains(L"values") || previous->props.contains(L"series"))) {
                chart->ClearData();
                std::vector<Str> names = categories ? ReadStringList(*categories) : std::vector<Str>{};
                struct ParsedSeries { Str name; std::vector<double> values; Color color; bool hasColor = false; };
                std::vector<ParsedSeries> parsed;
                if (series) {
                    Require(series->kind == Json::Array, L"Chart series must be an array");
                    for (const auto& raw : series->items) {
                        Require(raw.kind == Json::Object, L"Chart series entry must be an object");
                        raw.Keys({ L"name", L"values", L"color" });
                        ParsedSeries entry;
                        entry.name = raw.members.contains(L"name") ? raw.At(L"name").StringValue() : L"Series " + std::to_wstring(parsed.size() + 1);
                        entry.values = ReadNumberList(raw.At(L"values"));
                        if (raw.members.contains(L"color")) { entry.color = DecodeColor(raw.At(L"color").StringValue()); entry.hasColor = true; }
                        parsed.push_back(std::move(entry));
                    }
                } else if (values) {
                    parsed.push_back({ L"Series 1", ReadNumberList(*values), {}, false });
                }
                std::size_t width = names.size();
                for (const auto& entry : parsed) width = (std::max)(width, entry.values.size());
                while (names.size() < width) names.push_back(L"C" + std::to_wstring(names.size() + 1));
                for (const auto& name : names) chart->AddCategory(name);
                for (std::size_t s = 0; s < parsed.size(); ++s) {
                    chart->AddSeries(parsed[s].name, parsed[s].values);
                    if (parsed[s].hasColor) chart->SetSeriesColor(static_cast<int>(s), parsed[s].color);
                }
            }
        }
        if (minValue && maxValue) chart->SetValueAxisRange(minValue->number, maxValue->number);
    }

    // DrawSurface JSON layers: practical declarative shapes without embedding
    // the imperative Lua/JS layer interpreter. Native callbacks stay in C++.
    if (auto* surface = dynamic_cast<DrawSurface*>(&element)) {
        const Json* shapes = PropPtr(node, L"shapes");
        if (shapes || previous && previous->props.contains(L"shapes")) {
            surface->ClearLayers();
            if (shapes) {
                Require(shapes->kind == Json::Array, L"DrawSurface shapes must be an array");
                for (const auto& raw : shapes->items) {
                    Require(raw.kind == Json::Object, L"DrawSurface shape must be an object");
                    raw.Keys({ L"kind", L"x", L"y", L"width", L"height", L"radius", L"color", L"stroke", L"strokeWidth", L"text", L"fontSize", L"fromX", L"fromY", L"toX", L"toY" });
                    const Str kind = raw.members.contains(L"kind") ? raw.At(L"kind").StringValue() : L"rect";
                    const Color color = raw.members.contains(L"color") ? DecodeColor(raw.At(L"color").StringValue()) : Color::FromArgb(255, 0, 120, 215);
                    const float x = raw.members.contains(L"x") ? raw.At(L"x").number : 0.0f;
                    const float y = raw.members.contains(L"y") ? raw.At(L"y").number : 0.0f;
                    const float w = raw.members.contains(L"width") ? raw.At(L"width").number : 100.0f;
                    const float h = raw.members.contains(L"height") ? raw.At(L"height").number : 40.0f;
                    if (kind == L"rect") (void)surface->AddRectangle(Rect(x, y, w, h), StyleFill::Solid(color));
                    else if (kind == L"roundedRect") (void)surface->AddRoundedRectangle(Rect(x, y, w, h), raw.members.contains(L"radius") ? raw.At(L"radius").number : 8.0f, StyleFill::Solid(color));
                    else if (kind == L"ellipse") (void)surface->AddEllipse(Rect(x, y, w, h), StyleFill::Solid(color));
                    else if (kind == L"line") {
                        const float fx = raw.members.contains(L"fromX") ? raw.At(L"fromX").number : x;
                        const float fy = raw.members.contains(L"fromY") ? raw.At(L"fromY").number : y;
                        const float tx = raw.members.contains(L"toX") ? raw.At(L"toX").number : x + w;
                        const float ty = raw.members.contains(L"toY") ? raw.At(L"toY").number : y + h;
                        (void)surface->AddLine(D2D1::Point2F(fx, fy), D2D1::Point2F(tx, ty), color, raw.members.contains(L"strokeWidth") ? raw.At(L"strokeWidth").number : 1.0f);
                    } else if (kind == L"text") {
                        FontSpec font = element.GetEffectiveFontSpec();
                        if (raw.members.contains(L"fontSize")) font.size = raw.At(L"fontSize").number;
                        (void)surface->AddText(Rect(x, y, w, h), raw.members.contains(L"text") ? raw.At(L"text").StringValue() : L"Text", font, color);
                    } else Require(false, L"Unknown DrawSurface shape kind " + kind);
                }
            }
        }
    }
}

inline void ApplyNodeProperty(UIElement& element, const NodeSpec& node, const Str& key, const Json& value) {
    if (const auto* adapter = node.Adapter(key)) adapter->set(element, value);
    else (void)ApplyOne(element, node.type, key, value);
}

inline void ApplyProps(UIElement& element, const NodeSpec& node) {
    for (const auto& [key, value] : node.props) ApplyNodeProperty(element, node, key, value);
    if (node.builtin) FinalizeStructured(element, node);
    if (node.definition->hydrate) node.definition->hydrate(element, node.props);
    element.InvalidateLayout();
    element.RequestRepaint();
}

inline Path ResolveImagePath(const Path& base, const Str& source) {
    Require(!base.empty(), L"Image src requires LoadFile/Watch or a data:image/...;base64 URI");
    Require(!source.empty() && source.size() <= 4096 && source.front() != L'/' &&
        source.find_first_of(L"\\:") == Str::npos, L"Invalid image src " + source);
    const Path relative(source);
    for (const auto& part : relative) {
        Require(part != L"." && part != L"..", L"Expected local image " + source);
    }
    const Str extension = relative.extension().wstring();
    Require(extension == L".png" || extension == L".jpg" || extension == L".jpeg" ||
        extension == L".bmp" || extension == L".gif" || extension == L".tif" || extension == L".tiff",
        L"Unsupported image type " + source);
    // Walk the validated relative components. Walking parents toward an
    // unnormalized base can get stuck at the drive root (e.g. C:/ui/./).
    Path path = base;
    for (const auto& part : relative) {
        path /= part;
        const DWORD flags = GetFileAttributesW(path.c_str());
        Require(flags != INVALID_FILE_ATTRIBUTES && !(flags & FILE_ATTRIBUTE_REPARSE_POINT),
            L"Missing or linked image " + source);
    }
    WIN32_FILE_ATTRIBUTE_DATA info{};
    Require(GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &info) &&
        info.nFileSizeHigh == 0 && info.nFileSizeLow <= 8u * 1024u * 1024u,
        L"Invalid or oversized image " + source);
    return path;
}

inline void ApplyResource(UIElement& element, const NodeSpec& node, const Path& baseDirectory) {
    if (!node.builtin) return;
    const auto found = node.props.find(L"src");
    if (found == node.props.end()) return;
    const Str& source = found->second.StringValue();
    std::shared_ptr<Image> image;
    if (source.starts_with(L"data:image/")) {
        image = Image::FromBase64(WideToUtf8(source));
    } else {
        image = Image::FromFile(ResolveImagePath(baseDirectory, source).wstring());
    }
    Require(image != nullptr && !image->IsNull() && image->Width() > 0 && image->Height() > 0,
        L"Cannot decode image source on " + node.type);
    if (auto* label = dynamic_cast<Label*>(&element)) {
        label->SetImage(image);
    } else if (auto* viewer = dynamic_cast<ImageViewer*>(&element)) {
        viewer->SetImage(image);
        if (const auto zoom = node.props.find(L"zoom"); zoom != node.props.end()) viewer->SetZoom(zoom->second.number);
    } else {
        throw RuntimeFailure(L"src is not supported on " + node.type);
    }
}

inline void ConfigureInput(UIElement& element, const NodeSpec& node, const NodeSpec* old) {
    if (!node.builtin) return;
    if (!old || node.low != old->low || node.high != old->high) {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetRange(node.low, node.high);
        if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetRange(node.low, node.high);
    }
    if (node.type == L"ComboBox" && (!old || node.items != old->items)) {
        auto& combo = static_cast<ComboBox&>(element);
        const auto text = combo.GetSelectedText();
        const int index = combo.GetSelectedIndex();
        combo.SetItems(node.items);
        if (node.props.contains(L"selectedIndex")) {
            combo.SetSelectedIndex(static_cast<int>(node.props.at(L"selectedIndex").number));
        } else if (old && index >= 0) {
            const auto found = std::find(node.items.begin(), node.items.end(), text);
            combo.SetSelectedIndex(found == node.items.end() ? -1 : static_cast<int>(found - node.items.begin()));
        }
    }
}

inline void ResetColor(UIElement& element, const Str& key) {
    if (key == L"foreground") {
        element.ClearStyleValue(StyleTokens::TextColor);
        element.SetThemeManaged(true);
    } else if (key == L"background") {
        element.ClearStyleValue(StyleTokens::BackgroundFill);
        element.SetThemeManaged(true);
    } else if (key == L"hoverBackground") {
        element.ClearStyleValue(StyleTokens::BackgroundFillHover);
        element.SetThemeManaged(true);
    } else if (key == L"pressedBackground") {
        element.ClearStyleValue(StyleTokens::BackgroundFillPressed);
        element.SetThemeManaged(true);
    } else if (key == L"borderColor") {
        element.ClearStyleValue(StyleTokens::BorderColor);
        element.SetThemeManaged(true);
    } else if (key == L"focusBorder") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->ClearFocusedBorderColor();
    } else if (key == L"focusBackground") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->ClearFocusedBackgroundColor();
    }
}

inline void ResetProperty(UIElement& element, const Str& type, const Str& key) {
    if (key == L"foreground" || key == L"background" || key == L"hoverBackground" ||
        key == L"pressedBackground" || key == L"borderColor" || key == L"focusBorder" ||
        key == L"focusBackground") {
        ResetColor(element, key);
    } else if (key == L"spacing") {
        if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->SetSpacing(0.0f);
        else if (auto* row = dynamic_cast<RowBox*>(&element)) row->SetSpacing(0.0f);
        else if (auto* grid = dynamic_cast<GridLayout*>(&element)) grid->SetSpacing(0.0f, 0.0f);
    } else if (key == L"crossAlign") {
        if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->SetCrossAlign(LayoutAlignment::Stretch);
        else if (auto* row = dynamic_cast<RowBox*>(&element)) row->SetCrossAlign(LayoutAlignment::Stretch);
    } else if (key == L"justify") {
        if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->SetJustify(Justify::Start);
        else if (auto* row = dynamic_cast<RowBox*>(&element)) row->SetJustify(Justify::Start);
    } else if (key == L"padding") {
        if (auto* card = dynamic_cast<Card*>(&element)) card->SetPadding(Card::DefaultPadding);
        else if (auto* page = dynamic_cast<Page*>(&element)) page->SetPadding(Page::DefaultPadding);
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetPadding(5.0f);
    } else if (key == L"radius") {
        if (auto* card = dynamic_cast<Card*>(&element)) card->SetCornerRadius(Card::DefaultCornerRadius);
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetCornerRadius(Button::DefaultCornerRadius);
        else if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetCornerRadius(0.0f);
        else if (auto* check = dynamic_cast<CheckBox*>(&element)) check->SetCornerRadius(0.0f);
        else if (auto* tab = dynamic_cast<TabView*>(&element)) tab->SetCornerRadius(0.0f);
        else if (auto* label = dynamic_cast<Label*>(&element)) label->SetBackgroundCornerRadius(0.0f);
        else element.ClearStyleValue(StyleTokens::CornerRadius);
    } else if (key == L"clickEnabled") {
        if (auto* card = dynamic_cast<Card*>(&element)) card->SetClickEnabled(false);
    } else if (key == L"maxLength") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetMaxLength(-1);
    } else if (key == L"password") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetPasswordMode(false);
        else if (auto* form = dynamic_cast<FormField*>(&element)) form->GetEditor()->SetPasswordMode(false);
    } else if (key == L"readOnly") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetReadOnly(false);
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetReadOnly(false);
        else if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetReadOnly(false);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetReadOnly(false);
    } else if (key == L"wrapMode") {
        if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetWrapMode(TextEdit::WrapMode::NoWrap);
    } else if (key == L"tabSize") {
        if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetTabSize(4);
    } else if (key == L"showLineNumbers") {
        if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetShowLineNumbers(false);
    } else if (key == L"showCurrentLine") {
        if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetShowCurrentLine(false);
    } else if (key == L"dropItems") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetDropItems({}, -1);
    } else if (key == L"dropWriteBack") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetDropWriteBack(true);
    } else if (key == L"dropOpenOnClick") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetDropOpenOnClick(true);
    } else if (key == L"dropArrowWidth") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetDropArrowWidth(Button::DefaultDropArrowWidth);
    } else if (key == L"chord") {
        if (auto* hotkey = dynamic_cast<HotKeyBox*>(&element)) hotkey->SetChord({});
    } else if (key == L"text") {
        if (auto* label = dynamic_cast<Label*>(&element)) label->SetText(L"");
        else if (auto* button = dynamic_cast<Button*>(&element)) button->SetText(L"");
        else if (auto* markdownEditor = dynamic_cast<MarkdownEditor*>(&element)) markdownEditor->SetMarkdown(L"");
        else if (auto* jsonViewer = dynamic_cast<JsonViewer*>(&element)) (void)jsonViewer->SetJson(L"{}");
        else if (auto* textBox = dynamic_cast<TextBox*>(&element)) textBox->SetText(L"");
        else if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetText(L"");
    } else if (key == L"label") {
        if (auto* check = dynamic_cast<CheckBox*>(&element)) check->SetLabel(L"");
        else if (auto* toggle = dynamic_cast<ToggleSwitch*>(&element)) toggle->SetLabel(L"");
        else if (auto* radio = dynamic_cast<RadioButton*>(&element)) radio->SetLabel(L"");
    } else if (key == L"placeholder") {
        if (auto* box = dynamic_cast<TextBox*>(&element)) box->SetPlaceholder(L"");
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetPlaceholder(L"");
        else if (auto* edit = dynamic_cast<TextEdit*>(&element)) edit->SetPlaceholder(L"");
        else if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetPlaceholder(L"");
        else if (auto* search = dynamic_cast<SearchBox*>(&element)) search->SetPlaceholder(L"搜索");
    } else if (key == L"checked") {
        if (auto* check = dynamic_cast<CheckBox*>(&element)) check->SetChecked(false);
        else if (auto* toggle = dynamic_cast<ToggleSwitch*>(&element)) toggle->SetOn(false);
        else if (auto* radio = dynamic_cast<RadioButton*>(&element)) radio->SetChecked(false);
    } else if (key == L"hoverSeconds") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetHoverAnimationSpeed(Button::DefaultHoverAnimationSpeed);
    } else if (key == L"transitionSeconds") {
        if (auto* host = dynamic_cast<PageHost*>(&element)) host->SetAnimationDuration(0.3f);
    } else if (key == L"value") {
        if (auto* progress = dynamic_cast<ProgressBar*>(&element)) progress->SetValue(0.0f);
        else if (auto* ring = dynamic_cast<ProgressRing*>(&element)) ring->SetValue(0.0f);
        else if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetValue(0.0f);
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetValue(0.0);
        else if (auto* rating = dynamic_cast<Rating*>(&element)) rating->SetValue(0);
    } else if (key == L"wheelStep") {
        if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) scroll->SetScrollWheelStep(ScrollViewer::DefaultScrollWheelStep);
    } else if (auto* scroll = dynamic_cast<ScrollViewer*>(&element); scroll && key.starts_with(L"bar")) {
        ScrollBarStyle defaults;
        auto style = scroll->GetScrollBarStyle();
        if (key == L"barWidth") style.width = defaults.width;
        else if (key == L"barMinLength") style.minLength = defaults.minLength;
        else if (key == L"barHitExtra") style.hitExtra = defaults.hitExtra;
        else if (key == L"barIdleSeconds") style.idleDelay = defaults.idleDelay;
        else if (key == L"barAutoShrink") style.autoShrink = defaults.autoShrink;
        else if (key == L"barShrunkRatio") style.shrinkRatio = defaults.shrinkRatio;
        else if (key == L"barThumbInset") style.thumbInset = defaults.thumbInset;
        else if (key == L"barThumbRadius" || key == L"barTrackRadius") style.cornerRadius = defaults.cornerRadius;
        else if (key == L"barTrack") style.track = defaults.track;
        else if (key == L"barThumb") style.thumb = defaults.thumb;
        else if (key == L"barHoverThumb") style.hoverThumb = defaults.hoverThumb;
        if (key == L"barHoverSpeed") scroll->SetHoverAnimationSpeed(ScrollViewer::DefaultHoverAnimationSpeed);
        else scroll->SetScrollBarStyle(style);
    } else if (key == L"scrollHorizontal") {
        if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) scroll->SetHorizontalScrollEnabled(true);
    } else if (key == L"scrollVertical") {
        if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) scroll->SetVerticalScrollEnabled(true);
    } else if (key == L"step") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetStep(1.0f);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetStep(1.0f);
        else if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetStep(1.0);
    } else if (key == L"snap") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetSnapToStep(false);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetSnapToStep(false);
    } else if (key == L"thumbSize") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetThumbSize(Slider::DefaultThumbSize);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetThumbSize(RangeSlider::DefaultThumbSize);
    } else if (key == L"trackHeight") {
        if (auto* slider = dynamic_cast<Slider*>(&element)) slider->SetTrackHeight(Slider::DefaultTrackHeight);
        else if (auto* range = dynamic_cast<RangeSlider*>(&element)) range->SetTrackHeight(RangeSlider::DefaultTrackHeight);
    } else if (key == L"decimals") {
        if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetDecimals(0);
    } else if (key == L"spinButtons") {
        if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetSpinButtons(true);
    } else if (key == L"spinWidth") {
        if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetSpinWidth(NumberBox::DefaultSpinWidth);
    } else if (key == L"wrap") {
        if (auto* number = dynamic_cast<NumberBox*>(&element)) number->SetWrap(false);
    } else if (key == L"itemHeight") {
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetListItemHeight(ComboBox::DefaultListItemHeight);
    } else if (key == L"indicatorWidth") {
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetIndicatorWidth(ComboBox::DefaultIndicatorWidth);
    } else if (key == L"selectedIndex") {
        if (auto* combo = dynamic_cast<ComboBox*>(&element)) combo->SetSelectedIndex(-1);
        else if (auto* tab = dynamic_cast<TabView*>(&element)) { if (tab->GetTabCount() > 0) tab->SetSelectedIndex(0); }
        else if (auto* list = dynamic_cast<ListView*>(&element)) list->SetSelectedIndex(-1);
        else if (auto* pages = dynamic_cast<PageHost*>(&element)) pages->SetCurrentIndexInstant(0);
        else if (auto* navigation = dynamic_cast<NavigationView*>(&element)) { if (navigation->PageCount() > 0) navigation->Select(0); }
    } else if (key == L"buttonMode") {
        if (auto* list = dynamic_cast<ListView*>(&element)) list->SetButtonMode(false);
    } else if (key == L"buttonSpacing") {
        if (auto* list = dynamic_cast<ListView*>(&element)) list->SetButtonSpacing(0.0f);
    } else if (key == L"title") {
        if (auto* expander = dynamic_cast<Expander*>(&element)) expander->SetTitle(L"");
        else if (auto* header = dynamic_cast<ExpanderHeader*>(&element)) header->title.clear();
        else if (auto* titleBar = dynamic_cast<TitleBar*>(&element)) titleBar->SetTitle(L"");
        else if (auto* picker = dynamic_cast<PathPicker*>(&element)) picker->SetTitle(L"选择文件");
    } else if (key == L"subtitle") {
        if (auto* expander = dynamic_cast<Expander*>(&element)) expander->SetSubtitle(L"");
        else if (auto* header = dynamic_cast<ExpanderHeader*>(&element)) header->subtitle.clear();
    } else if (key == L"expanded") {
        if (auto* expander = dynamic_cast<Expander*>(&element)) expander->SetExpanded(true);
        else if (auto* header = dynamic_cast<ExpanderHeader*>(&element)) header->expanded = true;
    } else if (key == L"closable") {
        if (auto* bar = dynamic_cast<InfoBar*>(&element)) bar->SetClosable(true);
    } else if (key == L"count") {
        if (auto* badge = dynamic_cast<Badge*>(&element)) badge->SetCount(0);
    } else if (key == L"pageCount") {
        if (auto* pagination = dynamic_cast<Pagination*>(&element)) pagination->SetPageCount(1);
    } else if (key == L"page") {
        if (auto* pagination = dynamic_cast<Pagination*>(&element)) pagination->GoTo(1);
    } else if (key == L"path") {
        if (auto* crumb = dynamic_cast<Breadcrumb*>(&element)) crumb->SetPathText(L"");
        else if (auto* picker = dynamic_cast<PathPicker*>(&element)) (void)picker->SetPath(L"");
    } else if (key == L"mode") {
        if (auto* picker = dynamic_cast<PathPicker*>(&element)) picker->SetMode(PathPicker::Mode::OpenFile);
    } else if (key == L"selected") {
        if (auto* tag = dynamic_cast<Tag*>(&element)) tag->SetSelected(false);
    } else if (key == L"caption") {
        if (auto* form = dynamic_cast<FormField*>(&element)) form->SetCaption(L"");
    } else if (key == L"helpText") {
        if (auto* form = dynamic_cast<FormField*>(&element)) form->SetHelpText(L"");
    } else if (key == L"orientation") {
        if (auto* radio = dynamic_cast<RadioGroup*>(&element)) radio->SetOrientation(RadioGroup::Orientation::Vertical);
        else if (auto* split = dynamic_cast<SplitView*>(&element)) split->SetOrientation(SplitView::Orientation::Vertical);
        else if (auto* bars = dynamic_cast<BarChart*>(&element)) bars->SetOrientation(BarChart::Orientation::Vertical);
    } else if (key == L"splitRatio") {
        if (auto* split = dynamic_cast<SplitView*>(&element)) split->SetSplitRatio(0.5f);
    } else if (key == L"splitterWidth") {
        if (auto* split = dynamic_cast<SplitView*>(&element)) split->SetSplitterWidth(SplitView::DefaultSplitterWidth);
    } else if (key == L"firstText") {
        if (auto* split = dynamic_cast<SplitView*>(&element)) split->SetFirst(nullptr);
    } else if (key == L"secondText") {
        if (auto* split = dynamic_cast<SplitView*>(&element)) split->SetSecond(nullptr);
    } else if (key == L"side") {
        if (auto* drawer = dynamic_cast<Drawer*>(&element)) drawer->SetSide(DrawerSide::Left);
    } else if (key == L"drawerMode") {
        if (auto* drawer = dynamic_cast<Drawer*>(&element)) drawer->SetMode(DrawerMode::Overlay);
    } else if (key == L"panelSize") {
        if (auto* drawer = dynamic_cast<Drawer*>(&element)) drawer->SetPanelSize(0.0f);
    } else if (key == L"modal") {
        if (auto* drawer = dynamic_cast<Drawer*>(&element)) drawer->SetModal(false);
    } else if (key == L"headerVisible") {
        if (auto* table = dynamic_cast<TableView*>(&element)) table->SetHeaderVisible(true);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetHeaderVisible(true);
    } else if (key == L"gridVisible") {
        if (auto* table = dynamic_cast<TableView*>(&element)) table->SetGridVisible(true);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetGridVisible(true);
    } else if (key == L"alternatingRows") {
        if (auto* table = dynamic_cast<TableView*>(&element)) table->SetAlternatingRowColors(false);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetAlternatingRowColors(false);
        else if (auto* list = dynamic_cast<ListView*>(&element)) list->SetAlternatingRowColors(false);
    } else if (key == L"stretchLastColumn") {
        if (auto* table = dynamic_cast<TableView*>(&element)) table->SetStretchLastColumn(true);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetStretchLastColumn(true);
    } else if (key == L"emptyText") {
        if (auto* list = dynamic_cast<ListView*>(&element)) list->SetEmptyText(L"");
    } else if (key == L"checkable") {
        if (auto* button = dynamic_cast<Button*>(&element)) button->SetCheckable(false);
        else if (auto* list = dynamic_cast<ListView*>(&element)) list->SetCheckable(false);
        else if (auto* table = dynamic_cast<TableView*>(&element)) table->SetCheckable(false);
        else if (auto* tree = dynamic_cast<TreeView*>(&element)) tree->SetCheckable(false);
    } else if (key == L"indeterminate") {
        if (auto* bar = dynamic_cast<ProgressBar*>(&element)) bar->SetIndeterminate(false);
        else if (auto* ring = dynamic_cast<ProgressRing*>(&element)) ring->SetIndeterminate(false);
    } else if (key == L"donut") {
        if (auto* pie = dynamic_cast<PieChart*>(&element)) pie->SetDonut(0.0f);
    } else if (key == L"lineWidth") {
        if (auto* line = dynamic_cast<LineChart*>(&element)) line->SetLineWidth(2.0f);
    } else if (key == L"smooth") {
        if (auto* line = dynamic_cast<LineChart*>(&element)) line->SetSmooth(false);
    } else if (key == L"dashed") {
        if (auto* line = dynamic_cast<LineChart*>(&element)) line->SetDashed(false);
    } else if (key == L"showMarkers") {
        if (auto* line = dynamic_cast<LineChart*>(&element)) line->SetShowMarkers(true);
    } else if (key == L"areaFill") {
        if (auto* line = dynamic_cast<LineChart*>(&element)) line->SetAreaFill(false);
    } else if (key == L"zoom") {
        if (auto* image = dynamic_cast<ImageViewer*>(&element)) image->SetZoom(1.0f);
        else if (auto* pie = dynamic_cast<PieChart*>(&element)) pie->SetZoom(1.0f);
    } else if (key == L"fallback") {
        if (auto* web = dynamic_cast<WebView*>(&element)) web->SetFallback(L"");
    } else if (key == L"colors") {
        if (auto* palette = dynamic_cast<ColorPalette*>(&element)) palette->SetColors({});
    } else if (key == L"rows") {
        if (auto* grid = dynamic_cast<GridLayout*>(&element)) grid->SetRowCount(0);
    } else if (key == L"columns") {
        if (auto* grid = dynamic_cast<GridLayout*>(&element)) grid->SetColumnCount(0);
    } else if (key == L"minDate" || key == L"maxDate") {
        if (auto* picker = dynamic_cast<DatePicker*>(&element)) picker->ClearDateLimits();
    } else if (key == L"minTime" || key == L"maxTime") {
        if (auto* picker = dynamic_cast<TimePicker*>(&element)) picker->ClearTimeLimits();
    } else if (key == L"precision") {
        if (auto* picker = dynamic_cast<DatePicker*>(&element)) picker->SetSelectionPrecision(DatePicker::SelectionPrecision::Day);
        else if (auto* picker = dynamic_cast<TimePicker*>(&element)) picker->SetSelectionPrecision(TimePicker::SelectionPrecision::Second);
    } else if (key == L"src") {
        if (auto* label = dynamic_cast<Label*>(&element)) label->SetImage(nullptr);
        else if (auto* viewer = dynamic_cast<ImageViewer*>(&element)) viewer->SetImage(nullptr);
    } else if (key == L"imageFit") {
        if (auto* label = dynamic_cast<Label*>(&element)) label->SetImageFit(false);
    }
    (void)type;
}

inline void Patch(UIElement& element, const NodeSpec& old, const NodeSpec& node,
    const NativeDefaults& defaults) {
    ConfigureInput(element, node, &old);
    bool structured = old.low != node.low || old.high != node.high || old.items != node.items;
    if (old.props != node.props) {
    bool resetFont = false;
    for (const auto& [key, value] : old.props) {
        (void)value;
        if (node.props.contains(key)) continue;
        if (const auto* adapter = old.Adapter(key)) {
            adapter->reset(element); // NeedsFreshInstance guards missing resets.
            continue;
        }
        if (key.starts_with(L"font")) { resetFont = true; continue; }
        if (defaults.Restore(element, key)) continue;
        if (IsStructuredKey(key)) structured = true;
        ResetProperty(element, old.type, key);
    }
    if (resetFont) {
        if (defaults.font) element.SetFont(*defaults.font);
        else element.ClearFont();
    }
    for (const auto& [key, value] : node.props) {
        const auto previous = old.props.find(key);
        if (key.starts_with(L"font") || previous == old.props.end() || previous->second != value) {
            ApplyNodeProperty(element, node, key, value);
            if (IsStructuredKey(key)) structured = true;
        }
    }
    }
    if (node.builtin && structured) FinalizeStructured(element, node, &old);
    if (node.definition->hydrate && old.props != node.props)
        node.definition->hydrate(element, node.props);
    element.InvalidateLayout();
    element.RequestRepaint();
}

struct BindingGuard {
    std::shared_ptr<bool> flag;
    bool previous = false;
    explicit BindingGuard(std::shared_ptr<bool> value) : flag(std::move(value)), previous(*flag) { *flag = true; }
    ~BindingGuard() { *flag = previous; }
};

template<class T, class Setter>
inline void Observe(const std::shared_ptr<Observable<T>>& cell, const Element& element,
    const std::shared_ptr<bool>& guard, Setter setter,
    std::vector<std::function<void()>>& releases) {
    std::weak_ptr<UIElement> weak = element;
    auto update = [weak, guard, setter](const T& value) {
        auto target = weak.lock();
        if (!target) return;
        BindingGuard active(guard);
        setter(*target, value);
    };
    auto release = cell->Subscribe(update);
    Require(static_cast<bool>(release), L"Binding subscription failed");
    releases.push_back(std::move(release));
    update(cell->Get());
}

inline void AttachBindings(const Element& element, const NodeSpec& node, ViewModel& model,
    const std::shared_ptr<ConnectionGroup>& group, std::vector<std::function<void()>>& releases) {
    if (!node.builtin && !node.bind.empty()) {
        for (const auto& [prop, key] : node.bind) {
            const auto found = node.definition->properties.find(prop);
            Require(found != node.definition->properties.end() && static_cast<bool>(found->second.set),
                L"Unsupported custom binding property " + prop + L" on " + node.type);
            auto guard = std::make_shared<bool>(false);
            const auto setter = found->second.set;
            const Str& kind = found->second.schema.kind;
            if (kind == L"boolean") {
                auto cell = model.Flag(key);
                Observe(cell, element, guard, [setter](UIElement& target, bool value) {
                    ComponentJson json;
                    json.kind = ComponentJson::Boolean;
                    json.number = value ? 1.0f : 0.0f;
                    setter(target, json);
                }, releases);
            } else if (kind == L"number" || kind == L"integer") {
                auto cell = model.Number(key);
                Observe(cell, element, guard, [setter](UIElement& target, float value) {
                    ComponentJson json;
                    json.kind = ComponentJson::Number;
                    json.number = value;
                    setter(target, json);
                }, releases);
            } else if (kind == L"string") {
                auto cell = model.Text(key);
                Observe(cell, element, guard, [setter](UIElement& target, const Str& value) {
                    ComponentJson json;
                    json.kind = ComponentJson::String;
                    json.text = value;
                    setter(target, json);
                }, releases);
            } else {
                throw RuntimeFailure(L"Custom binding kind not supported for " + prop + L" on " + node.type);
            }
        }
        return;
    }
    // RangeSlider exposes two writable endpoints. Handling them independently
    // makes initialization order observable: setting the high endpoint first
    // can get swapped against the native default low and corrupt the initial
    // interval. Build one shared adapter that applies both cells atomically.
    if (auto* range = dynamic_cast<RangeSlider*>(element.get())) {
        const auto lowBinding = node.bind.find(L"low");
        const auto highBinding = node.bind.find(L"high");
        if (lowBinding != node.bind.end() || highBinding != node.bind.end()) {
            auto guard = std::make_shared<bool>(false);
            auto lowCell = lowBinding != node.bind.end() ? model.Number(lowBinding->second) : nullptr;
            auto highCell = highBinding != node.bind.end() ? model.Number(highBinding->second) : nullptr;
            std::weak_ptr<UIElement> weak = element;
            auto apply = [weak, range, guard, lowCell, highCell]() {
                if (*guard) return;
                if (!weak.lock()) return;
                BindingGuard active(guard);
                const float low = lowCell ? lowCell->Get() : range->GetLowValue();
                const float high = highCell ? highCell->Get() : range->GetHighValue();
                range->SetValue(low, high, false);
            };
            if (lowCell) {
                auto release = lowCell->Subscribe([apply](const float&) { apply(); });
                Require(static_cast<bool>(release), L"Binding subscription failed");
                releases.push_back(std::move(release));
            }
            if (highCell) {
                auto release = highCell->Subscribe([apply](const float&) { apply(); });
                Require(static_cast<bool>(release), L"Binding subscription failed");
                releases.push_back(std::move(release));
            }
            const float initialLow = lowCell ? lowCell->Get() : range->GetLowValue();
            const float initialHigh = highCell ? highCell->Get() : range->GetHighValue();
            range->SetValue(initialLow, initialHigh, false);
            range->RangeChanged.connect([guard, lowCell, highCell](float low, float high) {
                if (*guard) return;
                BindingGuard active(guard);
                if (lowCell && lowCell->Get() != low) lowCell->Set(low);
                if (highCell && highCell->Get() != high) highCell->Set(high);
            }, ConnectionThread::CurrentThread, group);
        }
    }
    for (const auto& [prop, key] : node.bind) {
        if (prop == L"low" || prop == L"high") continue; // Shared RangeSlider adapter above.
        auto guard = std::make_shared<bool>(false);
        if (prop == L"enabled" || prop == L"visible") {
            auto cell = model.Flag(key);
            const bool visible = prop == L"visible";
            Observe(cell, element, guard, [visible](UIElement& target, bool value) {
                if (visible) target.SetVisible(value);
                else target.SetEnabled(value);
            }, releases);
            continue;
        }
        if (prop == L"tooltip") {
            auto cell = model.Text(key);
            Observe(cell, element, guard, [](UIElement& target, const Str& value) {
                if (target.GetToolTip() != value) target.SetToolTip(value);
            }, releases);
            continue;
        }
        if (prop == L"placeholder") {
            auto cell = model.Text(key);
            Observe(cell, element, guard, [](UIElement& target, const Str& value) {
                if (auto* box = dynamic_cast<TextBox*>(&target)) box->SetPlaceholder(value);
                else if (auto* edit = dynamic_cast<TextEdit*>(&target)) edit->SetPlaceholder(value);
                else if (auto* number = dynamic_cast<NumberBox*>(&target)) number->SetPlaceholder(value);
                else if (auto* combo = dynamic_cast<ComboBox*>(&target)) combo->SetPlaceholder(value);
                else if (auto* form = dynamic_cast<FormField*>(&target)) form->GetEditor()->SetPlaceholder(value);
                else if (auto* tags = dynamic_cast<TagInput*>(&target)) tags->GetEditor()->SetPlaceholder(value);
                else if (auto* search = dynamic_cast<SearchBox*>(&target)) search->SetPlaceholder(value);
            }, releases);
            continue;
        }
        if (prop == L"label") {
            auto cell = model.Text(key);
            Observe(cell, element, guard, [](UIElement& target, const Str& value) {
                if (auto* check = dynamic_cast<CheckBox*>(&target)) check->SetLabel(value);
                else if (auto* toggle = dynamic_cast<ToggleSwitch*>(&target)) toggle->SetLabel(value);
                else if (auto* radio = dynamic_cast<RadioButton*>(&target)) radio->SetLabel(value);
            }, releases);
            continue;
        }
        if (prop == L"text") {
            auto cell = model.Text(key);
            auto* box = dynamic_cast<TextBox*>(element.get());
            auto* edit = dynamic_cast<TextEdit*>(element.get());
            auto* markdown = dynamic_cast<MarkdownEditor*>(element.get());
            auto* label = dynamic_cast<Label*>(element.get());
            auto* button = dynamic_cast<Button*>(element.get());
            Require(box || edit || markdown || label || button, L"Text binding target mismatch on " + node.type);
            Observe(cell, element, guard, [box, edit, markdown, label, button](UIElement& target, const Str& value) {
                (void)target;
                if (box) { if (box->GetText() != value) box->SetText(value); }
                else if (edit) { if (edit->GetText() != value) edit->SetText(value); }
                else if (markdown && markdown->GetMarkdown() != value) markdown->SetMarkdown(value);
                else if (label) { if (label->GetText() != value) label->SetText(value); }
                else if (button && button->GetText() != value) button->SetText(value);
            }, releases);
            if (box || edit) {
                std::weak_ptr<Observable<Str>> weakCell = cell;
                const auto input = [weakCell, guard](const Str& value) {
                    if (*guard) return;
                    if (auto source = weakCell.lock()) source->Set(value);
                };
                if (box) box->TextChanged.connect(input, ConnectionThread::CurrentThread, group);
                else edit->TextChanged.connect(input, ConnectionThread::CurrentThread, group);
            }
            continue;
        }
        if (prop == L"checked") {
            auto cell = model.Flag(key);
            auto* check = dynamic_cast<CheckBox*>(element.get());
            auto* toggle = dynamic_cast<ToggleSwitch*>(element.get());
            auto* radio = dynamic_cast<RadioButton*>(element.get());
            Require(check || toggle || radio, L"Checked binding target mismatch on " + node.type);
            Observe(cell, element, guard, [check, toggle, radio](UIElement& target, bool value) {
                (void)target;
                if (check) { if (check->IsChecked() != value) check->SetChecked(value); }
                else if (toggle && toggle->IsOn() != value) toggle->SetOn(value);
                else if (radio && radio->IsChecked() != value) radio->SetChecked(value);
            }, releases);
            std::weak_ptr<Observable<bool>> weakCell = cell;
            const auto input = [weakCell, guard](bool value) {
                if (*guard) return;
                if (auto source = weakCell.lock()) source->Set(value);
            };
            if (check) check->Toggled.connect(input, ConnectionThread::CurrentThread, group);
            else if (toggle) toggle->Toggled.connect(input, ConnectionThread::CurrentThread, group);
            else radio->CheckedChanged.connect(input, ConnectionThread::CurrentThread, group);
            continue;
        }
        if (prop == L"value") {
            auto cell = model.Number(key);
            auto* slider = dynamic_cast<Slider*>(element.get());
            auto* progress = dynamic_cast<ProgressBar*>(element.get());
            auto* ring = dynamic_cast<ProgressRing*>(element.get());
            auto* number = dynamic_cast<NumberBox*>(element.get());
            auto* rating = dynamic_cast<Rating*>(element.get());
            Require(slider || progress || ring || number || rating, L"Value binding target mismatch on " + node.type);
            Observe(cell, element, guard, [slider, progress, ring, number, rating](UIElement& target, float value) {
                (void)target;
                if (slider) { if (slider->GetValue() != value) slider->SetValue(value); }
                else if (progress) progress->SetValue((std::clamp)(value, 0.0f, 1.0f));
                else if (ring) ring->SetValue((std::clamp)(value, 0.0f, 1.0f));
                else if (number && number->GetValue() != static_cast<double>(value)) number->SetValue(static_cast<double>(value));
                else if (rating) {
                    const int stars = (std::clamp)(static_cast<int>(std::lround(value)), 0, 5);
                    if (rating->GetValue() != stars) rating->SetValue(stars);
                }
            }, releases);
            std::weak_ptr<Observable<float>> weakCell = cell;
            if (slider) {
                slider->ValueChanged.connect([weakCell, guard](float value) {
                    if (*guard) return;
                    if (auto source = weakCell.lock()) source->Set(value);
                }, ConnectionThread::CurrentThread, group);
            } else if (number) {
                number->ValueChanged.connect([weakCell, guard](double value) {
                    if (*guard) return;
                    if (auto source = weakCell.lock()) source->Set(static_cast<float>(value));
                }, ConnectionThread::CurrentThread, group);
            } else if (rating) {
                rating->ValueChanged.connect([weakCell, guard](int value) {
                    if (*guard) return;
                    if (auto source = weakCell.lock()) source->Set(static_cast<float>(value));
                }, ConnectionThread::CurrentThread, group);
            }
            continue;
        }
        if (prop == L"selectedIndex") {
            auto cell = model.Number(key);
            auto* combo = dynamic_cast<ComboBox*>(element.get());
            auto* list = dynamic_cast<ListView*>(element.get());
            auto* tabs = dynamic_cast<TabView*>(element.get());
            auto* radioGroup = dynamic_cast<RadioGroup*>(element.get());
            auto* segmented = dynamic_cast<SegmentedControl*>(element.get());
            auto* pages = dynamic_cast<PageHost*>(element.get());
            Require(combo || list || tabs || radioGroup || segmented || pages,
                L"selectedIndex binding target mismatch on " + node.type);
            if (pages) {
                // Initial binding restores the requested page without playing a
                // startup transition; every later model change uses NavigateTo
                // so sidebar/button navigation gets the real PageHost slide.
                auto first = std::make_shared<bool>(true);
                Observe(cell, element, guard, [pages, first](UIElement& target, float value) {
                    (void)target;
                    if (std::floor(value) != value) return;
                    const int index = static_cast<int>(value);
                    if (value < 0.0f || value >= static_cast<float>(pages->GetPageCount())) return;
                    if (*first) {
                        *first = false;
                        if (pages->GetCurrentIndex() != index) pages->SetCurrentIndexInstant(index);
                    } else if (pages->GetCurrentIndex() != index) {
                        pages->NavigateTo(index);
                    }
                }, releases);
                continue;
            }
            if (list) {
                auto rowValues = std::make_shared<std::vector<int>>();
                if (const Json* mapped = PropPtr(node, L"itemValues")) {
                    for (double value : ReadNumberList(*mapped)) rowValues->push_back(static_cast<int>(value));
                }
                Observe(cell, element, guard, [list, rowValues](UIElement& target, float value) {
                    (void)target;
                    if (std::floor(value) != value) return;
                    const int wanted = static_cast<int>(value);
                    int row = wanted;
                    if (!rowValues->empty()) {
                        row = -1;
                        for (std::size_t i = 0; i < rowValues->size(); ++i) {
                            if ((*rowValues)[i] == wanted) { row = static_cast<int>(i); break; }
                        }
                    }
                    if (row < -1 || row >= list->GetItemCount()) return;
                    if (list->GetSelectedIndex() != row) list->SetSelectedIndex(row);
                }, releases);
                std::weak_ptr<Observable<float>> weakCell = cell;
                list->SelectionChanged.connect([weakCell, guard, rowValues](int row) {
                    if (*guard) return;
                    int mapped = row;
                    if (!rowValues->empty()) {
                        if (row < 0 || row >= static_cast<int>(rowValues->size())) return;
                        mapped = (*rowValues)[static_cast<std::size_t>(row)];
                        if (mapped < 0) return;
                    }
                    if (auto source = weakCell.lock()) source->Set(static_cast<float>(mapped));
                }, ConnectionThread::CurrentThread, group);
                continue;
            }
            Observe(cell, element, guard, [combo, tabs, radioGroup, segmented](UIElement& target, float value) {
                (void)target;
                if (std::floor(value) != value) return;
                const int index = static_cast<int>(value);
                if (combo) {
                    if (value < -1.0f || value >= static_cast<float>(combo->GetItemCount())) return;
                    if (combo->GetSelectedIndex() != index) combo->SetSelectedIndex(index);
                } else if (tabs) {
                    if (value < 0.0f || value >= static_cast<float>(tabs->GetTabCount())) return;
                    if (tabs->GetSelectedIndex() != index) tabs->SetSelectedIndex(index);
                } else if (radioGroup) {
                    if (value < 0.0f || value >= static_cast<float>(radioGroup->GetItemCount())) return;
                    if (radioGroup->GetSelectedIndex() != index) radioGroup->SetSelectedIndex(index);
                } else if (segmented) {
                    if (value < 0.0f || value >= static_cast<float>(segmented->GetChildren().size())) return;
                    if (segmented->Selected() != index) segmented->Select(index);
                }
            }, releases);
            std::weak_ptr<Observable<float>> weakCell = cell;
            const auto input = [weakCell, guard](int value) {
                if (*guard) return;
                if (auto source = weakCell.lock()) source->Set(static_cast<float>(value));
            };
            if (combo) combo->SelectionChanged.connect(input, ConnectionThread::CurrentThread, group);
            else if (tabs) tabs->SelectionChanged.connect(input, ConnectionThread::CurrentThread, group);
            else if (radioGroup) radioGroup->SelectionChanged.connect(input, ConnectionThread::CurrentThread, group);
            else if (segmented) segmented->SelectionChanged.connect(input, ConnectionThread::CurrentThread, group);
            continue;
        }
        if (prop == L"expanded") {
            auto cell = model.Flag(key);
            auto* expander = dynamic_cast<Expander*>(element.get());
            Require(expander != nullptr, L"expanded binding target mismatch on " + node.type);
            Observe(cell, element, guard, [expander](UIElement& target, bool value) {
                (void)target;
                if (expander->IsExpanded() != value) expander->SetExpanded(value);
            }, releases);
            std::weak_ptr<Observable<bool>> weakCell = cell;
            expander->ExpandedChanged.connect([weakCell, guard](bool value) {
                if (*guard) return;
                if (auto source = weakCell.lock()) source->Set(value);
            }, ConnectionThread::CurrentThread, group);
            continue;
        }
        if (prop == L"open") {
            auto cell = model.Flag(key);
            auto* drawer = dynamic_cast<Drawer*>(element.get());
            Require(drawer != nullptr, L"open binding target mismatch on " + node.type);
            Observe(cell, element, guard, [drawer](UIElement& target, bool value) {
                (void)target;
                if (drawer->IsOpen() != value) drawer->SetOpen(value, false);
            }, releases);
            std::weak_ptr<Observable<bool>> weakCell = cell;
            drawer->OpenChanged.connect([weakCell, guard](bool value) {
                if (*guard) return;
                if (auto source = weakCell.lock()) source->Set(value);
            }, ConnectionThread::CurrentThread, group);
            continue;
        }
        if (prop == L"query") {
            auto cell = model.Text(key);
            auto* search = dynamic_cast<SearchBox*>(element.get());
            Require(search != nullptr, L"query binding target mismatch on " + node.type);
            Observe(cell, element, guard, [search](UIElement& target, const Str& value) {
                (void)target;
                if (search->GetQuery() != value) search->SetQuery(value);
            }, releases);
            std::weak_ptr<Observable<Str>> weakCell = cell;
            search->Search.connect([weakCell, guard](const std::wstring& value) {
                if (*guard) return;
                if (auto source = weakCell.lock()) source->Set(value);
            }, ConnectionThread::CurrentThread, group);
            search->Cleared.connect([weakCell, guard]() {
                if (*guard) return;
                if (auto source = weakCell.lock()) source->Set(L"");
            }, ConnectionThread::CurrentThread, group);
            continue;
        }
        if (prop == L"path") {
            auto cell = model.Text(key);
            auto* crumb = dynamic_cast<Breadcrumb*>(element.get());
            auto* picker = dynamic_cast<PathPicker*>(element.get());
            Require(crumb || picker, L"path binding target mismatch on " + node.type);
            Observe(cell, element, guard, [crumb, picker](UIElement& target, const Str& value) {
                (void)target;
                if (crumb) crumb->SetPathText(value);
                else if (picker && picker->GetPath() != value) (void)picker->SetPath(value);
            }, releases);
            std::weak_ptr<Observable<Str>> weakCell = cell;
            const auto input = [weakCell, guard](const Str& value) {
                if (*guard) return;
                if (auto source = weakCell.lock()) source->Set(value);
            };
            if (crumb) crumb->PathChanged.connect(input, ConnectionThread::CurrentThread, group);
            else picker->PathChanged.connect(input, ConnectionThread::CurrentThread, group);
            continue;
        }
        throw RuntimeFailure(L"Unsupported binding property " + prop);
    }
}

inline void AttachCommand(const Element& element, const NodeSpec& node, const std::shared_ptr<ViewModel>& model,
    const std::shared_ptr<ConnectionGroup>& group) {
    if (node.command.empty()) return;
    auto* button = dynamic_cast<Button*>(element.get());
    Require(button != nullptr, L"Command requires Button on " + node.type);
    EventBinding{model, {element->GetAutomationId(), node.type, L"clicked", node.command}, group}
        .Connect(button->Clicked);
}

inline void AttachEvents(const Element& element, const NodeSpec& node, const std::shared_ptr<ViewModel>& model,
    const std::shared_ptr<ConnectionGroup>& group) {
    if (node.events.empty()) return;
    auto binding = [&](const Str& event, const Str& command) {
        return EventBinding{model, {element->GetAutomationId(), node.type, event, command}, group};
    };
    for (const auto& [event, command] : node.events) {
        auto adapter = node.definition->events.find(event);
        if (adapter != node.definition->events.end()) adapter->second(*element, binding(event, command));
    }
    if (!node.builtin) return;
    auto wire = [&](const wchar_t* event, auto& signal) {
        const auto found = node.events.find(event);
        if (found == node.events.end() || node.definition->events.contains(event)) return;
        binding(event, found->second).Connect(signal);
    };

    if (auto* button = dynamic_cast<Button*>(element.get())) {
        wire(L"clicked", button->Clicked);
        wire(L"toggled", button->Toggled);
        wire(L"dropSelected", button->DropSelected);
        wire(L"dropMenuOpened", button->DropMenuOpened);
        wire(L"dropDownOpened", button->DropMenuOpened);
    }
    if (auto* card = dynamic_cast<Card*>(element.get())) wire(L"clicked", card->Clicked);
    if (auto* check = dynamic_cast<CheckBox*>(element.get())) {
        wire(L"toggled", check->Toggled);
    }
    if (auto* toggle = dynamic_cast<ToggleSwitch*>(element.get())) {
        wire(L"toggled", toggle->Toggled);
    }
    if (auto* radio = dynamic_cast<RadioButton*>(element.get())) {
        wire(L"toggled", radio->CheckedChanged);
    }
    if (auto* box = dynamic_cast<TextBox*>(element.get())) {
        wire(L"textChanged", box->TextChanged);
        wire(L"returnPressed", box->ReturnPressed);
    }
    if (auto* edit = dynamic_cast<TextEdit*>(element.get())) {
        wire(L"textChanged", edit->TextChanged);
    }
    if (auto* number = dynamic_cast<NumberBox*>(element.get())) {
        wire(L"valueChanged", number->ValueChanged);
        wire(L"textChanged", number->TextChanged);
    }
    if (auto* slider = dynamic_cast<Slider*>(element.get())) {
        wire(L"valueChanged", slider->ValueChanged);
        wire(L"released", slider->SliderReleased);
    }
    if (auto* range = dynamic_cast<RangeSlider*>(element.get())) {
        wire(L"rangeChanged", range->RangeChanged);
        wire(L"released", range->RangeReleased);
    }
    if (auto* progress = dynamic_cast<ProgressBar*>(element.get())) {
        wire(L"valueChanged", progress->ValueChanged);
    }
    if (auto* combo = dynamic_cast<ComboBox*>(element.get())) {
        wire(L"selectionChanged", combo->SelectionChanged);
        wire(L"dropSelected", combo->SelectionChanged);
        wire(L"dropDownOpened", combo->DropDownOpened);
        wire(L"dropMenuOpened", combo->DropDownOpened);
        wire(L"dropDownClosed", combo->DropDownClosed);
    }
    if (auto* complete = dynamic_cast<AutoCompleteBox*>(element.get())) {
        wire(L"submitted", complete->Submitted);
    }
    if (auto* tabs = dynamic_cast<TabView*>(element.get())) {
        wire(L"selectionChanged", tabs->SelectionChanged);
    }
    if (auto* radioGroup = dynamic_cast<RadioGroup*>(element.get())) {
        wire(L"selectionChanged", radioGroup->SelectionChanged);
    }
    if (auto* segmented = dynamic_cast<SegmentedControl*>(element.get())) {
        wire(L"selectionChanged", segmented->SelectionChanged);
    }
    if (auto* list = dynamic_cast<ListView*>(element.get())) {
        wire(L"selectionChanged", list->SelectionChanged);
        wire(L"itemClicked", list->ItemClicked);
        wire(L"itemDoubleClicked", list->ItemDoubleClicked);
    }
    if (auto* table = dynamic_cast<TableView*>(element.get())) {
        wire(L"selectionChanged", table->SelectionChanged);
        wire(L"cellClicked", table->CellClicked);
        wire(L"cellDoubleClicked", table->CellDoubleClicked);
    }
    if (auto* tree = dynamic_cast<TreeView*>(element.get())) {
        wire(L"selectionChanged", tree->SelectionChanged);
        wire(L"nodeClicked", tree->NodeClicked);
        wire(L"expandChanged", tree->ExpandChanged);
    }
    if (auto* expander = dynamic_cast<Expander*>(element.get())) {
        wire(L"expandedChanged", expander->ExpandedChanged);
    }
    if (auto* drawer = dynamic_cast<Drawer*>(element.get())) {
        wire(L"openChanged", drawer->OpenChanged);
        wire(L"opened", drawer->Opened);
        wire(L"closed", drawer->Closed);
    }
    if (auto* split = dynamic_cast<SplitView*>(element.get())) {
        wire(L"splitChanged", split->SplitChanged);
        wire(L"collapsedChanged", split->CollapsedChanged);
        wire(L"activePaneChanged", split->ActivePaneChanged);
    }
    if (auto* caption = dynamic_cast<CaptionButton*>(element.get())) wire(L"clicked", caption->Clicked);
    if (auto* settings = dynamic_cast<SettingsList*>(element.get())) {
        wire(L"rowClicked", settings->RowClicked);
    }
    if (auto* search = dynamic_cast<SearchBox*>(element.get())) {
        wire(L"search", search->Search);
        wire(L"cleared", search->Cleared);
    }
    if (auto* color = dynamic_cast<ColorPicker*>(element.get())) wire(L"colorChanged", color->ColorChanged);
    if (auto* palette = dynamic_cast<ColorPalette*>(element.get())) wire(L"colorChanged", palette->ColorChanged);
    if (auto* hotkey = dynamic_cast<HotKeyBox*>(element.get())) wire(L"chordChanged", hotkey->ChordChanged);
    if (auto* shortcut = dynamic_cast<ShortcutRecorder*>(element.get())) wire(L"rejected", shortcut->Rejected);
    if (auto* tags = dynamic_cast<TagInput*>(element.get())) wire(L"tagsChanged", tags->TagsChanged);
    if (auto* pagination = dynamic_cast<Pagination*>(element.get())) wire(L"pageChanged", pagination->PageChanged);
    if (auto* navigation = dynamic_cast<NavigationView*>(element.get())) wire(L"pageChanged", navigation->Changed);
    if (auto* date = dynamic_cast<DatePicker*>(element.get())) wire(L"dateChanged", date->DateChanged);
    if (auto* time = dynamic_cast<TimePicker*>(element.get())) wire(L"timeChanged", time->TimeChanged);
    if (auto* datetime = dynamic_cast<DateTimePicker*>(element.get())) wire(L"valueChanged", datetime->ValueChanged);
    if (auto* dateRange = dynamic_cast<DateRangePicker*>(element.get())) wire(L"rangeChanged", dateRange->RangeChanged);
    if (auto* calendar = dynamic_cast<Calendar*>(element.get())) wire(L"dateChanged", calendar->DateChanged);
    if (auto* rating = dynamic_cast<Rating*>(element.get())) wire(L"valueChanged", rating->ValueChanged);
    if (auto* diagram = dynamic_cast<DiagramCanvas*>(element.get())) wire(L"selectionChanged", diagram->SelectionChanged);
    if (auto* scroll = dynamic_cast<ScrollViewer*>(element.get())) wire(L"scrollChanged", scroll->ScrollChanged);
}

} // namespace ZufyUI::decl::runtime_detail
