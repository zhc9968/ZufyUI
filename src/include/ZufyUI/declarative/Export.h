#pragma once
// Deterministic C++ emission for the supported declarative vocabulary.

#include "ZufyUI/declarative/Validation.h"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ZufyUI::decl {

namespace detail {

inline std::string CppFloat(double input) {
    const float value = static_cast<float>(input);
    if (!std::isfinite(value)) throw Error("Cannot emit a non-finite float");
    if (value == 0.0f) return "0.0f";
    char buffer[64];
    const auto converted = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::general,
        std::numeric_limits<float>::max_digits10);
    if (converted.ec != std::errc()) throw Error("Cannot format float literal");
    std::string out(buffer, converted.ptr);
    if (out.find_first_of(".eE") == std::string::npos) out += ".0";
    out.push_back('f');
    return out;
}

inline std::string CppWideLiteral(const std::wstring& value) {
    static const wchar_t hex[] = L"0123456789ABCDEF";
    std::wstring escaped;
    escaped.push_back(L'"');
    for (std::size_t i = 0; i < value.size(); ++i) {
        const std::uint32_t unit = static_cast<std::uint16_t>(value[i]);
        switch (unit) {
        case L'"': escaped += L"\\\""; continue;
        case L'\\': escaped += L"\\\\"; continue;
        case L'\n': escaped += L"\\n"; continue;
        case L'\r': escaped += L"\\r"; continue;
        case L'\t': escaped += L"\\t"; continue;
        default: break;
        }
        if (unit >= 0x20u && unit <= 0x7Eu) {
            escaped.push_back(static_cast<wchar_t>(unit));
            continue;
        }
        if (unit < 0x20u || unit == 0x7Fu || (unit >= 0x80u && unit <= 0x9Fu)) {
            escaped.push_back(L'\\');
            escaped.push_back(static_cast<wchar_t>(L'0' + ((unit >> 6) & 7u)));
            escaped.push_back(static_cast<wchar_t>(L'0' + ((unit >> 3) & 7u)));
            escaped.push_back(static_cast<wchar_t>(L'0' + (unit & 7u)));
            continue;
        }
        if (unit >= 0xD800u && unit <= 0xDBFFu) {
            if (i + 1 >= value.size()) throw Error("Cannot emit unpaired UTF-16 high surrogate");
            const std::uint32_t low = static_cast<std::uint16_t>(value[++i]);
            if (low < 0xDC00u || low > 0xDFFFu) throw Error("Cannot emit unpaired UTF-16 high surrogate");
            const std::uint32_t cp = 0x10000u + ((unit - 0xD800u) << 10) + (low - 0xDC00u);
            escaped += L"\\U";
            for (int shift = 28; shift >= 0; shift -= 4) escaped.push_back(hex[(cp >> shift) & 0xFu]);
            continue;
        }
        if (unit >= 0xDC00u && unit <= 0xDFFFu) throw Error("Cannot emit unpaired UTF-16 low surrogate");
        escaped += L"\\u";
        for (int shift = 12; shift >= 0; shift -= 4) escaped.push_back(hex[(unit >> shift) & 0xFu]);
    }
    escaped.push_back(L'"');
    std::string out("L");
    out.reserve(escaped.size() + 1);
    for (wchar_t ch : escaped) out.push_back(static_cast<char>(ch));
    return out;
}

inline std::string CppStringLiteral(const std::string& value) {
    std::string out = "\"";
    for (unsigned char ch : value) {
        if (ch == '"' || ch == '\\') { out.push_back('\\'); out.push_back(static_cast<char>(ch)); }
        else if (ch >= 0x20u && ch <= 0x7Eu) out.push_back(static_cast<char>(ch));
        else throw Error("Generated identifiers and actions must be printable ASCII");
    }
    out.push_back('"');
    return out;
}

inline bool IsReservedIdentifier(const std::string& value) {
    static const std::set<std::string_view> reserved = {
        "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break",
        "case", "catch", "char", "char8_t", "char16_t", "char32_t", "class", "compl", "concept", "const",
        "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return", "co_yield",
        "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit",
        "export", "extern", "false", "float", "for", "friend", "goto", "if", "inline", "int", "long",
        "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq",
        "private", "protected", "public", "register", "reinterpret_cast", "requires", "return", "short",
        "signed", "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template", "this",
        "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned",
        "using", "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq"
    };
    return reserved.contains(value);
}

inline std::string ParameterType(const BindingSpec& binding) {
    const char* wrapper = binding.sourceType == "derived" ? "Derived" : "Var";
    const char* value = binding.valueType == "string" ? "std::wstring" :
        binding.valueType == "bool" ? "bool" : "float";
    return std::string(wrapper) + "<" + value + ">& " + binding.source;
}

inline std::string PropertyCall(const std::string& key, const Value& value) {
    auto number = [&]() { return CppFloat(value.AsNumber()); };
    if (key == "width" || key == "height" || key == "minWidth" || key == "minHeight" ||
        key == "maxWidth" || key == "maxHeight" || key == "spacing" || key == "padding" ||
        key == "cornerRadius" || key == "value" || key == "step") return "." + key + "(" + number() + ")";
    if (key == "min") return ".minValue(" + number() + ")";
    if (key == "max") return ".maxValue(" + number() + ")";
    if (key == "fillWidth" || key == "fillHeight" || key == "visible" || key == "enabled" || key == "checked" ||
        key == "readOnly" || key == "snap") {
        return "." + key + "(" + (value.AsBool() ? "true" : "false") + ")";
    }
    if (key == "tooltip" || key == "text" || key == "placeholder" || key == "label") {
        return "." + key + "(" + CppWideLiteral(value.AsString()) + ")";
    }
    if (key == "margin") {
        const auto& edge = value.AsArray();
        return ".margin(" + CppFloat(edge[0].AsNumber()) + ", " + CppFloat(edge[1].AsNumber()) + ", " +
            CppFloat(edge[2].AsNumber()) + ", " + CppFloat(edge[3].AsNumber()) + ")";
    }
    if (key == "selectedIndex") return ".selectedIndex(" + std::to_string(static_cast<int>(value.AsNumber())) + ")";
    if (key == "items") {
        const auto& values = value.AsArray();
        if (values.empty()) return ".items(std::vector<std::wstring>{})";
        std::string out = ".items({ ";
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (i) out += ", ";
            out += CppWideLiteral(values[i].AsString());
        }
        out += " })";
        return out;
    }
    throw Error("No C++ emitter for property '" + key + "'");
}

inline std::string BindingCall(const BindingSpec& binding) {
    std::string out;
    if (binding.property == "text") out = ".bindText(" + binding.source;
    else if (binding.property == "checked") out = ".bindChecked(" + binding.source;
    else if (binding.property == "value") out = ".bindNumber(" + binding.source;
    else if (binding.property == "enabled") return ".bindEnabled(" + binding.source + ")";
    else if (binding.property == "visible") return ".bindVisible(" + binding.source + ")";
    else throw Error("No C++ emitter for binding '" + binding.property + "'");

    if (binding.sourceType == "var") {
        out += binding.property == "checked" && binding.mode == BindingMode::TwoWay ? ", BindingMode::TwoWay" :
            std::string(", BindingMode::") + (binding.mode == BindingMode::TwoWay ? "TwoWay" : "OneWay");
    }
    out += ")";
    return out;
}

inline std::string Indent(int count) { return std::string(static_cast<std::size_t>(count), ' '); }

inline std::string RenderNode(const Node& node, int indent) {
    std::string out = node.type + "(" + CppStringLiteral(node.id) + ")";
    const std::string prefix = "\n" + Indent(indent + 4) + ".";
    for (const auto& [key, value] : node.props) out += prefix + PropertyCall(key, value).substr(1);
    for (const BindingSpec& binding : node.bindings) out += prefix + BindingCall(binding).substr(1);
    if (!node.actionName.empty()) out += prefix + "action(" + CppStringLiteral(node.actionName) + ")";
    for (const Node& child : node.children) {
        out += prefix + "add(" + RenderNode(child, indent + 4) + ")";
    }
    return out;
}

} // namespace detail

inline std::string exportCpp(const Node& root, std::string_view functionName = "GeneratedView") {
    requireValid(root);
    const std::string name(functionName);
    if (!detail::IsIdentifier(name) || detail::IsReservedIdentifier(name)) {
        throw Error("exportCpp function name must be a non-reserved C++ identifier");
    }

    std::vector<BindingSpec> parameters;
    std::map<std::string, BindingSpec> byName;
    auto collect = [&](const Node& node, auto&& self) -> void {
        for (const BindingSpec& binding : node.bindings) {
            if (detail::IsReservedIdentifier(binding.source)) {
                throw Error("Binding source '" + binding.source + "' is a reserved C++ keyword");
            }
            auto found = byName.find(binding.source);
            if (found == byName.end()) {
                byName.emplace(binding.source, binding);
                parameters.push_back(binding);
            } else if (found->second.sourceType != binding.sourceType || found->second.valueType != binding.valueType) {
                throw Error("Binding source '" + binding.source + "' is reused with a different type");
            }
        }
        for (const Node& child : node.children) self(child, self);
    };
    collect(root, collect);

    std::ostringstream out;
    out << "#pragma once\n";
    out << "// Generated by ZufyUI::decl::exportCpp. Do not edit.\n";
    out << "#include \"ZufyUIDeclarative.h\"\n\n";
    out << "namespace ZufyUI::decl::generated {\n";
    out << "inline Node " << name << "(";
    for (std::size_t i = 0; i < parameters.size(); ++i) {
        if (i) out << ", ";
        out << detail::ParameterType(parameters[i]);
    }
    out << ") {\n";
    out << "    return " << detail::RenderNode(root, 4) << ";\n";
    out << "}\n";
    out << "} // namespace ZufyUI::decl::generated\n";
    return out.str();
}

} // namespace ZufyUI::decl
