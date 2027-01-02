#pragma once
// Strict validation for the deliberately small serializable component vocabulary.

#include "ZufyUI/declarative/Node.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace ZufyUI::decl {

struct Diagnostic {
    std::string code;
    std::string path;
    std::string message;
    bool operator==(const Diagnostic&) const = default;
};

namespace detail {

inline bool IsIdentifier(const std::string& value, bool allowDashAndDot = false) {
    if (value.empty() || value.size() > 128) return false;
    const unsigned char first = static_cast<unsigned char>(value[0]);
    if (!(std::isalpha(first) || first == '_')) return false;
    for (std::size_t i = 1; i < value.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(value[i]);
        const bool ok = std::isalnum(ch) || ch == '_' || (allowDashAndDot && (ch == '-' || ch == '.'));
        if (!ok) return false;
    }
    return true;
}

inline bool IsKnownType(const std::string& type) {
    return type == "Column" || type == "Row" || type == "Card" || type == "Label" ||
        type == "Button" || type == "TextBox" || type == "CheckBox" || type == "ToggleSwitch" ||
        type == "Slider" || type == "ComboBox" || type == "ProgressBar";
}

inline bool IsContainerList(const std::string& type) { return type == "Column" || type == "Row"; }

class Validator {
public:
    std::vector<Diagnostic> diagnostics;

    void Add(std::string code, std::string path, std::string message) {
        diagnostics.push_back(Diagnostic{ std::move(code), std::move(path), std::move(message) });
    }

    void CheckNode(const Node& node, const std::string& path, int depth, bool root) {
        if (depth > 64) {
            Add("E_DEPTH", path, "node nesting exceeds 64 levels");
            return;
        }
        if (++count > 4096) {
            Add("E_SIZE", path, "document exceeds 4096 nodes");
            return;
        }
        if (!IsIdentifier(node.id, true)) {
            Add("E_ID", path + ".id", "id must match [A-Za-z_][A-Za-z0-9_.-]{0,127}");
        } else if (!ids.insert(node.id).second) {
            Add("E_DUPLICATE_ID", path + ".id", "duplicate stable id '" + node.id + "'");
        }
        if (!IsKnownType(node.type)) {
            Add("E_TYPE", path + ".type", "unknown component '" + node.type + "'");
            return;
        }
        if (root && !IsContainerList(node.type)) {
            Add("E_ROOT", path + ".type", "root must be Column or Row");
        }
        for (const auto& entry : node.props) ValidateProp(node.type, entry.first, entry.second, path + ".props." + entry.first);
        ValidateRanges(node, path);

        if (!node.actionName.empty()) {
            if (node.type != "Button") Add("E_ACTION", path + ".action", "actions are only supported on Button");
            if (!IsIdentifier(node.actionName, true)) Add("E_ACTION_NAME", path + ".action", "invalid action name");
        }

        if (node.type == "Column" || node.type == "Row") {
            if (node.children.size() > 4096) Add("E_SIZE", path + ".children", "too many children");
        } else if (node.type == "Card") {
            if (node.children.size() > 1) Add("E_CHILDREN", path + ".children", "Card accepts at most one child");
        } else if (!node.children.empty()) {
            Add("E_CHILDREN", path + ".children", node.type + " does not accept children");
        }

        ValidateBindings(node, path);
        for (std::size_t i = 0; i < node.children.size(); ++i) {
            CheckNode(node.children[i], path + ".children[" + std::to_string(i) + "]", depth + 1, false);
        }
    }

private:
    std::set<std::string> ids;
    std::size_t count = 0;

    static bool InRange(const Value& value, double low, double high) {
        return value.IsNumber() && std::isfinite(value.AsNumber()) && value.AsNumber() >= low && value.AsNumber() <= high;
    }

    static bool Integer(const Value& value) {
        if (!value.IsNumber() || !std::isfinite(value.AsNumber())) return false;
        const double n = value.AsNumber();
        return std::trunc(n) == n && n >= static_cast<double>((std::numeric_limits<int>::min)()) &&
            n <= static_cast<double>((std::numeric_limits<int>::max)());
    }

    static std::size_t WideLength(const std::wstring& value) { return value.size(); }

    bool Text(const Value& value, std::size_t maximum, const std::string& path, const char* label) {
        if (!value.IsString()) {
            Add("E_PROP_TYPE", path, std::string(label) + " must be a string");
            return false;
        }
        const auto& text = value.AsString();
        if (text.find(L'\0') != std::wstring::npos) {
            Add("E_TEXT_NUL", path, std::string(label) + " contains NUL");
            return false;
        }
        if (WideLength(text) > maximum) {
            Add("E_PROP_RANGE", path, std::string(label) + " is too long");
            return false;
        }
        return true;
    }

    void Number(const Value& value, double low, double high, const std::string& path, const char* label) {
        if (!InRange(value, low, high)) {
            Add("E_PROP_RANGE", path, std::string(label) + " must be a finite number in range");
        }
    }

    void Boolean(const Value& value, const std::string& path, const char* label) {
        if (!value.IsBool()) Add("E_PROP_TYPE", path, std::string(label) + " must be boolean");
    }

    void ValidateProp(const std::string& type, const std::string& key, const Value& value, const std::string& path) {
        if (key == "width" || key == "height" || key == "minWidth" || key == "minHeight" ||
            key == "maxWidth" || key == "maxHeight") {
            Number(value, 0.0, 16384.0, path, key.c_str());
            return;
        }
        if (key == "fillWidth" || key == "fillHeight" || key == "visible" || key == "enabled") {
            Boolean(value, path, key.c_str());
            return;
        }
        if (key == "tooltip") {
            Text(value, 4096, path, "tooltip");
            return;
        }
        if (key == "margin") {
            if (!value.IsArray() || value.AsArray().size() != 4) {
                Add("E_PROP_TYPE", path, "margin must be [left, top, right, bottom]");
                return;
            }
            for (const auto& edge : value.AsArray()) Number(edge, -16384.0, 16384.0, path, "margin edge");
            return;
        }

        const bool columnOrRow = type == "Column" || type == "Row";
        if (key == "spacing" && columnOrRow) { Number(value, 0.0, 2048.0, path, "spacing"); return; }
        if (key == "padding" && (type == "Card" || type == "Button")) {
            Number(value, 0.0, 2048.0, path, "padding"); return;
        }
        if (key == "cornerRadius" && (type == "Card" || type == "Button")) {
            Number(value, 0.0, 512.0, path, "cornerRadius"); return;
        }
        if (key == "text" && (type == "Label" || type == "Button" || type == "TextBox")) {
            Text(value, 65536, path, "text"); return;
        }
        if (key == "placeholder" && type == "TextBox") { Text(value, 4096, path, "placeholder"); return; }
        if (key == "readOnly" && type == "TextBox") { Boolean(value, path, "readOnly"); return; }
        if (key == "label" && (type == "CheckBox" || type == "ToggleSwitch")) {
            Text(value, 4096, path, "label"); return;
        }
        if (key == "checked" && (type == "CheckBox" || type == "ToggleSwitch")) {
            Boolean(value, path, "checked"); return;
        }
        if (type == "Slider" && (key == "min" || key == "max" || key == "value")) {
            Number(value, -1000000.0, 1000000.0, path, key.c_str()); return;
        }
        if (type == "Slider" && key == "step") { Number(value, 0.0001, 1000000.0, path, "step"); return; }
        if (type == "Slider" && key == "snap") { Boolean(value, path, "snap"); return; }
        if (type == "ProgressBar" && key == "value") { Number(value, 0.0, 1.0, path, "value"); return; }
        if (type == "ComboBox" && key == "items") {
            if (!value.IsArray()) {
                Add("E_PROP_TYPE", path, "items must be an array of strings");
            } else if (value.AsArray().size() > 4096) {
                Add("E_PROP_RANGE", path, "items exceeds 4096 entries");
            } else {
                for (const auto& item : value.AsArray()) {
                    if (!Text(item, 4096, path, "item")) continue;
                }
            }
            return;
        }
        if (type == "ComboBox" && key == "selectedIndex") {
            if (!Integer(value) || value.AsNumber() < -1 || value.AsNumber() > 65535) {
                Add("E_PROP_RANGE", path, "selectedIndex must be an integer in [-1, 65535]");
            }
            return;
        }
        Add("E_UNKNOWN_PROP", path, "property '" + key + "' is not valid for " + type);
    }

    void ValidateRanges(const Node& node, const std::string& path) {
        auto number = [&](const char* key) -> const Value* { return node.props.Find(key); };
        auto pairValid = [&](const char* lowKey, const char* highKey) {
            const Value* low = number(lowKey);
            const Value* high = number(highKey);
            if (low && high && low->IsNumber() && high->IsNumber() && low->AsNumber() > high->AsNumber()) {
                Add("E_RANGE_ORDER", path + ".props", std::string(lowKey) + " exceeds " + highKey);
            }
        };
        pairValid("minWidth", "maxWidth");
        pairValid("minHeight", "maxHeight");

        if (node.type == "Slider") {
            const Value* minProp = node.props.Find("min");
            const Value* maxProp = node.props.Find("max");
            if ((minProp && !minProp->IsNumber()) || (maxProp && !maxProp->IsNumber())) return;
            const double lowValue = minProp ? minProp->AsNumber() : 0.0;
            const double highValue = maxProp ? maxProp->AsNumber() : 100.0;
            if (lowValue >= highValue) Add("E_RANGE_ORDER", path + ".props", "Slider min must be less than max");
            if (const Value* value = node.props.Find("value")) {
                if (value->IsNumber() && (value->AsNumber() < lowValue || value->AsNumber() > highValue)) {
                    Add("E_VALUE_RANGE", path + ".props.value", "Slider value is outside [min, max]");
                }
            }
        }
        if (node.type == "ComboBox") {
            if (const Value* selected = node.props.Find("selectedIndex")) {
                if (!Integer(*selected)) return;
                const int index = static_cast<int>(selected->AsNumber());
                if (index >= 0) {
                    const Value* items = node.props.Find("items");
                    if (!items || !items->IsArray()) {
                        Add("E_SELECTION", path + ".props.selectedIndex", "a non-empty selection requires items");
                    } else if (static_cast<std::size_t>(index) >= items->AsArray().size()) {
                        Add("E_SELECTION", path + ".props.selectedIndex", "selectedIndex is outside items");
                    }
                }
            }
        }
    }

    void ValidateBindings(const Node& node, const std::string& path) {
        std::set<std::string> properties;
        for (std::size_t i = 0; i < node.bindings.size(); ++i) {
            const BindingSpec& binding = node.bindings[i];
            const std::string at = path + ".bindings[" + std::to_string(i) + "]";
            if (!properties.insert(binding.property).second) {
                Add("E_BINDING_DUPLICATE", at + ".property", "duplicate binding for '" + binding.property + "'");
            }
            if (!IsIdentifier(binding.source)) {
                Add("E_BINDING_SOURCE", at + ".source", "binding source must be a C++ identifier");
            }
            if (binding.sourceType != "var" && binding.sourceType != "derived") {
                Add("E_BINDING_KIND", at + ".sourceType", "expected var or derived");
            }
            if (binding.mode != BindingMode::OneWay && binding.mode != BindingMode::TwoWay) {
                Add("E_BINDING_MODE", at + ".mode", "invalid binding mode");
            }
            if (binding.mode == BindingMode::TwoWay && binding.sourceType == "derived") {
                Add("E_BINDING_MODE", at + ".mode", "derived values are read-only");
            }

            if (binding.property == "text") {
                if (node.type != "Label" && node.type != "Button" && node.type != "TextBox") {
                    Add("E_BINDING_TARGET", at + ".property", "text binding requires Label, Button or TextBox");
                }
                if (binding.valueType != "string") Add("E_BINDING_TYPE", at + ".valueType", "text binding requires string");
                if (binding.mode == BindingMode::TwoWay && node.type != "TextBox") {
                    Add("E_BINDING_MODE", at + ".mode", "only TextBox supports two-way text binding");
                }
                if (node.props.Has("text")) Add("E_BINDING_CONFLICT", at, "text cannot be both static and bound");
            } else if (binding.property == "checked") {
                if (node.type != "CheckBox" && node.type != "ToggleSwitch") {
                    Add("E_BINDING_TARGET", at + ".property", "checked binding requires CheckBox or ToggleSwitch");
                }
                if (binding.valueType != "bool") Add("E_BINDING_TYPE", at + ".valueType", "checked binding requires bool");
                if (node.props.Has("checked")) Add("E_BINDING_CONFLICT", at, "checked cannot be both static and bound");
            } else if (binding.property == "value") {
                if (node.type != "Slider" && node.type != "ProgressBar") {
                    Add("E_BINDING_TARGET", at + ".property", "value binding requires Slider or ProgressBar");
                }
                if (binding.valueType != "number") Add("E_BINDING_TYPE", at + ".valueType", "value binding requires number");
                if (binding.mode == BindingMode::TwoWay && node.type != "Slider") {
                    Add("E_BINDING_MODE", at + ".mode", "only Slider supports two-way numeric binding");
                }
                if (node.props.Has("value")) Add("E_BINDING_CONFLICT", at, "value cannot be both static and bound");
            } else if (binding.property == "enabled" || binding.property == "visible") {
                if (binding.valueType != "bool") Add("E_BINDING_TYPE", at + ".valueType", "flag binding requires bool");
                if (binding.mode == BindingMode::TwoWay) Add("E_BINDING_MODE", at + ".mode", "flag binding is one-way");
                if (node.props.Has(binding.property)) Add("E_BINDING_CONFLICT", at, "flag cannot be both static and bound");
            } else {
                Add("E_BINDING_TARGET", at + ".property", "unknown binding property '" + binding.property + "'");
            }
        }
    }
};

inline std::vector<Diagnostic> ValidateNodeImpl(const Node& node) {
    Validator validator;
    validator.CheckNode(node, "root", 0, true);
    return validator.diagnostics;
}

inline std::string FormatDiagnostic(const Diagnostic& diagnostic) {
    return diagnostic.code + " at " + diagnostic.path + ": " + diagnostic.message;
}

inline void RequireValidForMount(const Node& node) {
    const auto diagnostics = ValidateNodeImpl(node);
    if (!diagnostics.empty()) throw Error(FormatDiagnostic(diagnostics.front()));
    if (node.bindings.size() != node.runtimeHooks.size()) {
        throw Error("JSON binding descriptors are export-only; mount a C++ Var/Derived bound node instead");
    }
}

} // namespace detail

inline std::vector<Diagnostic> validateNode(const Node& node) { return detail::ValidateNodeImpl(node); }

inline void requireValid(const Node& node) {
    const auto diagnostics = detail::ValidateNodeImpl(node);
    if (!diagnostics.empty()) throw Error(detail::FormatDiagnostic(diagnostics.front()));
}

} // namespace ZufyUI::decl
