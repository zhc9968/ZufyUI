#pragma once
// Strict UTF-8 JSON reader/writer and the versioned zuffyui.decl.v1 document form.

#include "ZufyUI/declarative/Validation.h"

#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace ZufyUI::decl {

struct JsonError {
    std::size_t offset = 0;
    std::string message;
    bool ok() const noexcept { return message.empty(); }
};

struct JsonParseResult {
    bool ok = false;
    Value value;
    JsonError error;
};

struct NodeParseResult {
    bool ok = false;
    Node node;
    JsonError error;
    std::vector<Diagnostic> diagnostics;
};

namespace detail {

inline void AppendUtf16(std::wstring& out, std::uint32_t cp) {
    if (cp <= 0xFFFFu) {
        out.push_back(static_cast<wchar_t>(cp));
    } else {
        cp -= 0x10000u;
        out.push_back(static_cast<wchar_t>(0xD800u + (cp >> 10)));
        out.push_back(static_cast<wchar_t>(0xDC00u + (cp & 0x3FFu)));
    }
}

inline void AppendUtf8(std::string& out, std::uint32_t cp) {
    if (cp <= 0x7Fu) out.push_back(static_cast<char>(cp));
    else if (cp <= 0x7FFu) {
        out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else if (cp <= 0xFFFFu) {
        out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else {
        out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
}

inline std::string WideToUtf8(const std::wstring& value) {
    std::string out;
    out.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        std::uint32_t cp = static_cast<std::uint16_t>(value[i]);
        if (cp >= 0xD800u && cp <= 0xDBFFu) {
            if (i + 1 >= value.size()) throw Error("Unpaired UTF-16 high surrogate");
            const std::uint32_t low = static_cast<std::uint16_t>(value[i + 1]);
            if (low < 0xDC00u || low > 0xDFFFu) throw Error("Unpaired UTF-16 high surrogate");
            cp = 0x10000u + ((cp - 0xD800u) << 10) + (low - 0xDC00u);
            ++i;
        } else if (cp >= 0xDC00u && cp <= 0xDFFFu) {
            throw Error("Unpaired UTF-16 low surrogate");
        }
        AppendUtf8(out, cp);
    }
    return out;
}

inline void AppendJsonString(std::string& out, const std::wstring& value) {
    static const char hex[] = "0123456789abcdef";
    out.push_back('"');
    const std::string utf8 = WideToUtf8(value);
    for (unsigned char ch : utf8) {
        switch (ch) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (ch < 0x20u) {
                out += "\\u00";
                out.push_back(hex[(ch >> 4) & 0xFu]);
                out.push_back(hex[ch & 0xFu]);
            } else {
                out.push_back(static_cast<char>(ch));
            }
        }
    }
    out.push_back('"');
}

inline std::string FormatJsonNumber(double value) {
    if (!std::isfinite(value)) throw Error("JSON cannot encode a non-finite number");
    if (value == 0.0) return "0";
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::general,
        std::numeric_limits<double>::max_digits10);
    if (result.ec != std::errc()) throw Error("Cannot format JSON number");
    return std::string(buffer, result.ptr);
}

class JsonParser {
public:
    explicit JsonParser(std::string_view input) : input_(input) {}

    JsonParseResult Run() {
        JsonParseResult result;
        if (input_.size() > 1024u * 1024u) return Fail({}, "JSON input exceeds 1 MiB");
        try {
            SkipSpace();
            result.value = ParseValue(0);
            SkipSpace();
            if (pos_ != input_.size()) FailText("Unexpected trailing characters");
            result.ok = true;
            return result;
        } catch (const ParseFailure& failure) {
            result.error = { failure.offset, failure.message };
            return result;
        }
    }

private:
    struct ParseFailure {
        std::size_t offset;
        std::string message;
    };

    std::string_view input_;
    std::size_t pos_ = 0;
    std::size_t count_ = 0;

    JsonParseResult Fail(Value value, std::string message) {
        JsonParseResult result;
        result.value = std::move(value);
        result.error = { pos_, std::move(message) };
        return result;
    }

    [[noreturn]] void FailText(std::string message) const { throw ParseFailure{ pos_, std::move(message) }; }
    [[noreturn]] void FailAt(std::size_t offset, std::string message) const { throw ParseFailure{ offset, std::move(message) }; }

    void SkipSpace() {
        while (pos_ < input_.size()) {
            const char ch = input_[pos_];
            if (ch != ' ' && ch != '\t' && ch != '\n' && ch != '\r') break;
            ++pos_;
        }
    }

    bool Take(char expected) {
        if (pos_ < input_.size() && input_[pos_] == expected) { ++pos_; return true; }
        return false;
    }

    static int HexValue(char ch) {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
        if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
        return -1;
    }

    std::uint32_t ReadHex4() {
        if (pos_ + 4 > input_.size()) FailText("Incomplete Unicode escape");
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) {
            const int digit = HexValue(input_[pos_++]);
            if (digit < 0) FailText("Invalid Unicode escape");
            value = (value << 4) | static_cast<std::uint32_t>(digit);
        }
        return value;
    }

    std::uint32_t ReadUtf8(unsigned char first) {
        int trailing = 0;
        std::uint32_t cp = 0;
        std::uint32_t minimum = 0;
        if (first < 0x80u) return first;
        if (first >= 0xC2u && first <= 0xDFu) { trailing = 1; cp = first & 0x1Fu; minimum = 0x80u; }
        else if (first >= 0xE0u && first <= 0xEFu) { trailing = 2; cp = first & 0x0Fu; minimum = 0x800u; }
        else if (first >= 0xF0u && first <= 0xF4u) { trailing = 3; cp = first & 0x07u; minimum = 0x10000u; }
        else FailText("Invalid UTF-8 lead byte");
        if (pos_ + static_cast<std::size_t>(trailing) > input_.size()) FailText("Truncated UTF-8 sequence");
        for (int i = 0; i < trailing; ++i) {
            const unsigned char next = static_cast<unsigned char>(input_[pos_++]);
            if ((next & 0xC0u) != 0x80u) FailText("Invalid UTF-8 continuation byte");
            cp = (cp << 6) | (next & 0x3Fu);
        }
        if (cp < minimum || cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu)) FailText("Invalid UTF-8 scalar value");
        return cp;
    }

    std::wstring ParseString() {
        if (!Take('"')) FailText("Expected string");
        std::wstring out;
        while (pos_ < input_.size()) {
            const unsigned char ch = static_cast<unsigned char>(input_[pos_++]);
            if (ch == '"') return out;
            if (ch < 0x20u) FailText("Unescaped control character in string");
            if (ch != '\\') {
                AppendUtf16(out, ReadUtf8(ch));
                continue;
            }
            if (pos_ >= input_.size()) FailText("Incomplete string escape");
            const char escape = input_[pos_++];
            switch (escape) {
            case '"': out.push_back(L'"'); break;
            case '\\': out.push_back(L'\\'); break;
            case '/': out.push_back(L'/'); break;
            case 'b': out.push_back(L'\b'); break;
            case 'f': out.push_back(L'\f'); break;
            case 'n': out.push_back(L'\n'); break;
            case 'r': out.push_back(L'\r'); break;
            case 't': out.push_back(L'\t'); break;
            case 'u': {
                std::uint32_t cp = ReadHex4();
                if (cp >= 0xD800u && cp <= 0xDBFFu) {
                    if (pos_ + 2 > input_.size() || input_[pos_] != '\\' || input_[pos_ + 1] != 'u') {
                        FailText("High surrogate is not followed by a low surrogate");
                    }
                    pos_ += 2;
                    const std::uint32_t low = ReadHex4();
                    if (low < 0xDC00u || low > 0xDFFFu) FailText("Invalid low surrogate");
                    cp = 0x10000u + ((cp - 0xD800u) << 10) + (low - 0xDC00u);
                } else if (cp >= 0xDC00u && cp <= 0xDFFFu) {
                    FailText("Unpaired low surrogate");
                }
                AppendUtf16(out, cp);
                break;
            }
            default: FailText("Invalid string escape");
            }
        }
        FailText("Unterminated string");
    }

    Value ParseNumber() {
        const std::size_t start = pos_;
        Take('-');
        if (pos_ >= input_.size()) FailText("Incomplete number");
        if (input_[pos_] == '0') {
            ++pos_;
            if (pos_ < input_.size() && input_[pos_] >= '0' && input_[pos_] <= '9') FailText("Leading zero in number");
        } else if (input_[pos_] >= '1' && input_[pos_] <= '9') {
            while (pos_ < input_.size() && input_[pos_] >= '0' && input_[pos_] <= '9') ++pos_;
        } else {
            FailText("Expected digit in number");
        }
        if (Take('.')) {
            if (pos_ >= input_.size() || input_[pos_] < '0' || input_[pos_] > '9') FailText("Fraction requires digits");
            while (pos_ < input_.size() && input_[pos_] >= '0' && input_[pos_] <= '9') ++pos_;
        }
        if (pos_ < input_.size() && (input_[pos_] == 'e' || input_[pos_] == 'E')) {
            ++pos_;
            if (pos_ < input_.size() && (input_[pos_] == '+' || input_[pos_] == '-')) ++pos_;
            if (pos_ >= input_.size() || input_[pos_] < '0' || input_[pos_] > '9') FailText("Exponent requires digits");
            while (pos_ < input_.size() && input_[pos_] >= '0' && input_[pos_] <= '9') ++pos_;
        }
        double number = 0.0;
        const char* first = input_.data() + start;
        const char* last = input_.data() + pos_;
        const auto converted = std::from_chars(first, last, number, std::chars_format::general);
        if (converted.ec != std::errc() || converted.ptr != last || !std::isfinite(number)) {
            FailAt(start, "Number is outside finite double range");
        }
        return Value::Number(number);
    }

    bool Literal(std::string_view text) {
        if (input_.substr(pos_, text.size()) != text) return false;
        pos_ += text.size();
        return true;
    }

    Value ParseValue(int depth) {
        if (depth > 64) FailText("JSON nesting exceeds 64 levels");
        if (++count_ > 50000) FailText("JSON value count exceeds 50000");
        SkipSpace();
        if (pos_ >= input_.size()) FailText("Unexpected end of JSON");
        const char ch = input_[pos_];
        if (ch == '"') return Value::String(ParseString());
        if (ch == '{') {
            ++pos_;
            std::map<std::string, Value> object;
            SkipSpace();
            if (Take('}')) return Value::Object(std::move(object));
            for (;;) {
                SkipSpace();
                if (pos_ >= input_.size() || input_[pos_] != '"') FailText("Expected object key");
                std::wstring wideKey = ParseString();
                std::string key;
                for (wchar_t unit : wideKey) {
                    if (unit < 0 || unit > 0x7F) FailText("Object keys must be ASCII");
                    key.push_back(static_cast<char>(unit));
                }
                SkipSpace();
                if (!Take(':')) FailText("Expected ':' after object key");
                Value member = ParseValue(depth + 1);
                if (!object.emplace(std::move(key), std::move(member)).second) FailText("Duplicate JSON object key");
                SkipSpace();
                if (Take('}')) break;
                if (!Take(',')) FailText("Expected ',' or '}' in object");
            }
            return Value::Object(std::move(object));
        }
        if (ch == '[') {
            ++pos_;
            std::vector<Value> array;
            SkipSpace();
            if (Take(']')) return Value::Array(std::move(array));
            for (;;) {
                array.push_back(ParseValue(depth + 1));
                SkipSpace();
                if (Take(']')) break;
                if (!Take(',')) FailText("Expected ',' or ']' in array");
            }
            return Value::Array(std::move(array));
        }
        if (Literal("true")) return Value::Bool(true);
        if (Literal("false")) return Value::Bool(false);
        if (Literal("null")) return Value::Null();
        if (ch == '-' || (ch >= '0' && ch <= '9')) return ParseNumber();
        FailText("Unexpected JSON token");
    }
};

inline void StringifyValue(std::string& out, const Value& value, bool pretty, int depth) {
    const auto NewLine = [&](int level) {
        if (!pretty) return;
        out.push_back('\n');
        out.append(static_cast<std::size_t>(level) * 2u, ' ');
    };
    switch (value.GetKind()) {
    case Value::Kind::Null: out += "null"; break;
    case Value::Kind::Bool: out += value.AsBool() ? "true" : "false"; break;
    case Value::Kind::Number: out += FormatJsonNumber(value.AsNumber()); break;
    case Value::Kind::String: AppendJsonString(out, value.AsString()); break;
    case Value::Kind::Array: {
        const auto& array = value.AsArray();
        if (array.empty()) { out += "[]"; break; }
        out.push_back('[');
        for (std::size_t i = 0; i < array.size(); ++i) {
            if (i) out.push_back(',');
            NewLine(depth + 1);
            StringifyValue(out, array[i], pretty, depth + 1);
        }
        NewLine(depth);
        out.push_back(']');
        break;
    }
    case Value::Kind::Object: {
        const auto& object = value.AsObject();
        if (object.empty()) { out += "{}"; break; }
        out.push_back('{');
        bool first = true;
        for (const auto& [key, member] : object) {
            if (!first) out.push_back(',');
            first = false;
            NewLine(depth + 1);
            AppendJsonString(out, std::wstring(key.begin(), key.end()));
            out += pretty ? ": " : ":";
            StringifyValue(out, member, pretty, depth + 1);
        }
        NewLine(depth);
        out.push_back('}');
        break;
    }
    }
}

inline std::string Ascii(const std::wstring& value, const char* label) {
    std::string out;
    out.reserve(value.size());
    for (wchar_t unit : value) {
        if (unit <= 0 || unit > 0x7F) throw Error(std::string(label) + " must be ASCII");
        out.push_back(static_cast<char>(unit));
    }
    return out;
}

inline std::string ModeName(BindingMode mode) { return mode == BindingMode::TwoWay ? "twoWay" : "oneWay"; }

inline Value NodeValue(const Node& node) {
    std::map<std::string, Value> object;
    object.emplace("action", Value::String(std::wstring(node.actionName.begin(), node.actionName.end())));
    std::vector<Value> children;
    children.reserve(node.children.size());
    for (const Node& child : node.children) children.push_back(NodeValue(child));
    object.emplace("children", Value::Array(std::move(children)));
    object.emplace("id", Value::String(std::wstring(node.id.begin(), node.id.end())));

    std::map<std::string, Value> props;
    for (const auto& entry : node.props) props.emplace(entry.first, entry.second);
    object.emplace("props", Value::Object(std::move(props)));

    std::vector<Value> bindings;
    for (const BindingSpec& binding : node.bindings) {
        std::map<std::string, Value> item;
        auto text = [](const std::string& value) {
            return Value::String(std::wstring(value.begin(), value.end()));
        };
        item.emplace("mode", text(ModeName(binding.mode)));
        item.emplace("property", text(binding.property));
        item.emplace("source", text(binding.source));
        item.emplace("sourceType", text(binding.sourceType));
        item.emplace("valueType", text(binding.valueType));
        bindings.emplace_back(Value::Object(std::move(item)));
    }
    object.emplace("bindings", Value::Array(std::move(bindings)));
    object.emplace("type", Value::String(std::wstring(node.type.begin(), node.type.end())));
    return Value::Object(std::move(object));
}

inline void ExpectOnlyKeys(const std::map<std::string, Value>& object, std::initializer_list<const char*> allowed,
                           std::initializer_list<const char*> required, const char* label) {
    for (const auto& [key, ignored] : object) {
        bool ok = false;
        for (const char* name : allowed) if (key == name) { ok = true; break; }
        if (!ok) throw Error(std::string(label) + " has unknown field '" + key + "'");
    }
    for (const char* name : required) {
        if (!object.contains(name)) throw Error(std::string(label) + " is missing field '" + name + "'");
    }
}

inline const std::wstring& StringField(const std::map<std::string, Value>& object, const char* key) {
    auto found = object.find(key);
    if (found == object.end() || !found->second.IsString()) throw Error(std::string("Expected string field '") + key + "'");
    return found->second.AsString();
}

inline Node NodeFromValue(const Value& value) {
    if (!value.IsObject()) throw Error("Node must be an object");
    const auto& object = value.AsObject();
    ExpectOnlyKeys(object, { "id", "type", "props", "children", "bindings", "action" }, { "id", "type" }, "Node");
    Node node;
    node.id = Ascii(StringField(object, "id"), "id");
    node.type = Ascii(StringField(object, "type"), "type");

    if (auto found = object.find("props"); found != object.end()) {
        if (!found->second.IsObject()) throw Error("Node props must be an object");
        for (const auto& [key, member] : found->second.AsObject()) node.props.Set(key, member);
    }
    if (auto found = object.find("action"); found != object.end()) {
        if (!found->second.IsString()) throw Error("Node action must be a string");
        node.actionName = Ascii(found->second.AsString(), "action");
    }
    if (auto found = object.find("children"); found != object.end()) {
        if (!found->second.IsArray()) throw Error("Node children must be an array");
        for (const Value& child : found->second.AsArray()) node.children.push_back(NodeFromValue(child));
    }
    if (auto found = object.find("bindings"); found != object.end()) {
        if (!found->second.IsArray()) throw Error("Node bindings must be an array");
        for (const Value& entry : found->second.AsArray()) {
            if (!entry.IsObject()) throw Error("Binding must be an object");
            const auto& fields = entry.AsObject();
            ExpectOnlyKeys(fields, { "property", "source", "sourceType", "valueType", "mode" },
                { "property", "source", "sourceType", "valueType", "mode" }, "Binding");
            BindingSpec binding;
            binding.property = Ascii(StringField(fields, "property"), "binding property");
            binding.source = Ascii(StringField(fields, "source"), "binding source");
            binding.sourceType = Ascii(StringField(fields, "sourceType"), "binding sourceType");
            binding.valueType = Ascii(StringField(fields, "valueType"), "binding valueType");
            const std::string mode = Ascii(StringField(fields, "mode"), "binding mode");
            if (mode == "oneWay") binding.mode = BindingMode::OneWay;
            else if (mode == "twoWay") binding.mode = BindingMode::TwoWay;
            else throw Error("Binding mode must be oneWay or twoWay");
            node.bindings.push_back(std::move(binding));
        }
    }
    return node;
}

} // namespace detail

inline JsonParseResult parseJson(std::string_view input) { return detail::JsonParser(input).Run(); }

inline std::string stringify(const Value& value, bool pretty = true) {
    std::string out;
    detail::StringifyValue(out, value, pretty, 0);
    if (pretty) out.push_back('\n');
    return out;
}

inline NodeParseResult parseNode(std::string_view input) {
    NodeParseResult result;
    JsonParseResult parsed = parseJson(input);
    if (!parsed.ok) { result.error = parsed.error; return result; }
    if (!parsed.value.IsObject()) {
        result.error = { 0, "Document must be a JSON object" };
        return result;
    }
    try {
        const auto& object = parsed.value.AsObject();
        detail::ExpectOnlyKeys(object, { "schema", "root" }, { "schema", "root" }, "Document");
        if (detail::Ascii(detail::StringField(object, "schema"), "schema") != "zufyui.decl.v1") {
            throw Error("Unsupported schema; expected zuffyui.decl.v1");
        }
        result.node = detail::NodeFromValue(object.at("root"));
        result.diagnostics = validateNode(result.node);
        if (!result.diagnostics.empty()) {
            result.error = { 0, detail::FormatDiagnostic(result.diagnostics.front()) };
            return result;
        }
        result.ok = true;
        return result;
    } catch (const Error& error) {
        result.error = { 0, error.what() };
        return result;
    }
}

inline std::string toJson(const Node& node, bool pretty = true) {
    requireValid(node);
    std::map<std::string, Value> document;
    document.emplace("root", detail::NodeValue(node));
    document.emplace("schema", Value::String(L"zufyui.decl.v1"));
    return stringify(Value::Object(std::move(document)), pretty);
}

} // namespace ZufyUI::decl
