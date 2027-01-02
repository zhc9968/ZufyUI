#pragma once
// Stable, serializable view descriptions and typed C++ builders.

#include "ZufyUI/declarative/Reactive.h"

#include <cmath>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ZufyUI {
class UIElement;
}

namespace ZufyUI::decl {

namespace detail {
struct MountState;
}

class Error : public std::runtime_error {
public:
    explicit Error(const std::string& message) : std::runtime_error(message) {}
};

class Value {
public:
    enum class Kind { Null, Bool, Number, String, Array, Object };

    Value() = default;
    explicit Value(bool value) : kind_(Kind::Bool), bool_(value) {}
    Value(int value) : kind_(Kind::Number), number_(static_cast<double>(value)) {}
    Value(double value) : kind_(Kind::Number), number_(value) {}
    Value(const wchar_t* value) : kind_(Kind::String), string_(value ? value : L"") {}
    Value(std::wstring value) : kind_(Kind::String), string_(std::move(value)) {}

    static Value Null() { return Value(); }
    static Value Bool(bool value) { return Value(value); }
    static Value Number(double value) { return Value(value); }
    static Value String(std::wstring value) { return Value(std::move(value)); }
    static Value Array(std::vector<Value> value) {
        Value out;
        out.kind_ = Kind::Array;
        out.array_ = std::move(value);
        return out;
    }
    static Value Array(std::initializer_list<Value> value) {
        return Array(std::vector<Value>(value));
    }
    static Value Object(std::map<std::string, Value> value) {
        Value out;
        out.kind_ = Kind::Object;
        out.object_ = std::move(value);
        return out;
    }

    Kind GetKind() const noexcept { return kind_; }
    bool IsNull() const noexcept { return kind_ == Kind::Null; }
    bool IsBool() const noexcept { return kind_ == Kind::Bool; }
    bool IsNumber() const noexcept { return kind_ == Kind::Number; }
    bool IsString() const noexcept { return kind_ == Kind::String; }
    bool IsArray() const noexcept { return kind_ == Kind::Array; }
    bool IsObject() const noexcept { return kind_ == Kind::Object; }

    bool AsBool() const {
        if (kind_ != Kind::Bool) throw Error("Value is not a boolean");
        return bool_;
    }
    double AsNumber() const {
        if (kind_ != Kind::Number) throw Error("Value is not a number");
        return number_;
    }
    const std::wstring& AsString() const {
        if (kind_ != Kind::String) throw Error("Value is not a string");
        return string_;
    }
    const std::vector<Value>& AsArray() const {
        if (kind_ != Kind::Array) throw Error("Value is not an array");
        return array_;
    }
    const std::map<std::string, Value>& AsObject() const {
        if (kind_ != Kind::Object) throw Error("Value is not an object");
        return object_;
    }

    bool operator==(const Value& other) const {
        if (kind_ != other.kind_) return false;
        switch (kind_) {
        case Kind::Null: return true;
        case Kind::Bool: return bool_ == other.bool_;
        case Kind::Number: return number_ == other.number_;
        case Kind::String: return string_ == other.string_;
        case Kind::Array: return array_ == other.array_;
        case Kind::Object: return object_ == other.object_;
        }
        return false;
    }
    bool operator!=(const Value& other) const { return !(*this == other); }

private:
    Kind kind_ = Kind::Null;
    bool bool_ = false;
    double number_ = 0.0;
    std::wstring string_;
    std::vector<Value> array_;
    std::map<std::string, Value> object_;
};

struct Props {
    using Map = std::map<std::string, Value>;
    using iterator = Map::iterator;
    using const_iterator = Map::const_iterator;

    Props& Set(std::string key, Value value) {
        values[std::move(key)] = std::move(value);
        return *this;
    }
    bool Has(const std::string& key) const { return values.find(key) != values.end(); }
    const Value* Find(const std::string& key) const {
        auto it = values.find(key);
        return it == values.end() ? nullptr : &it->second;
    }
    iterator begin() { return values.begin(); }
    iterator end() { return values.end(); }
    const_iterator begin() const { return values.begin(); }
    const_iterator end() const { return values.end(); }
    std::size_t size() const { return values.size(); }
    bool empty() const { return values.empty(); }
    bool operator==(const Props&) const = default;

    Map values;
};

enum class BindingMode { OneWay, TwoWay };

struct BindingSpec {
    std::string property;
    std::string source;
    std::string sourceType; // var | derived
    std::string valueType;  // string | bool | number
    BindingMode mode = BindingMode::OneWay;
    bool operator==(const BindingSpec&) const = default;
};

namespace detail {

struct TextBindingSource {
    std::function<std::wstring()> read;
    std::function<void(const std::wstring&)> write;
    std::function<std::function<void()>(std::function<void(const std::wstring&)>)> subscribe;
};

struct BoolBindingSource {
    std::function<bool()> read;
    std::function<void(bool)> write;
    std::function<std::function<void()>(std::function<void(bool)>)> subscribe;
};

struct NumberBindingSource {
    std::function<float()> read;
    std::function<void(float)> write;
    std::function<std::function<void()>(std::function<void(float)>)> subscribe;
};

void AttachTextBinding(UIElement& element, TextBindingSource source, BindingMode mode, MountState& state);
void AttachBoolBinding(UIElement& element, BoolBindingSource source, BindingMode mode, MountState& state);
void AttachNumberBinding(UIElement& element, NumberBindingSource source, BindingMode mode, MountState& state);
void AttachFlagBinding(UIElement& element, BoolBindingSource source, bool visible, MountState& state);

} // namespace detail

struct RuntimeHook {
    std::function<void(ZufyUI::UIElement&, detail::MountState&)> install;
};

struct Node {
    std::string id;
    std::string type;
    Props props;
    std::vector<Node> children;
    std::vector<BindingSpec> bindings;
    std::string actionName;
    std::vector<RuntimeHook> runtimeHooks;

    Node() = default;
    Node(std::string stableId, std::string componentType)
        : id(std::move(stableId)), type(std::move(componentType)) {}

    Node& set(std::string key, Value value) {
        props.Set(std::move(key), std::move(value));
        return *this;
    }
    Node& width(double value) { return set("width", Value(value)); }
    Node& height(double value) { return set("height", Value(value)); }
    Node& minWidth(double value) { return set("minWidth", Value(value)); }
    Node& minHeight(double value) { return set("minHeight", Value(value)); }
    Node& maxWidth(double value) { return set("maxWidth", Value(value)); }
    Node& maxHeight(double value) { return set("maxHeight", Value(value)); }
    Node& fillWidth(bool value = true) { return set("fillWidth", Value(value)); }
    Node& fillHeight(bool value = true) { return set("fillHeight", Value(value)); }
    Node& visible(bool value = true) { return set("visible", Value(value)); }
    Node& enabled(bool value = true) { return set("enabled", Value(value)); }
    Node& tooltip(std::wstring value) { return set("tooltip", Value(std::move(value))); }
    Node& margin(double left, double top, double right, double bottom) {
        return set("margin", Value::Array({ Value(left), Value(top), Value(right), Value(bottom) }));
    }
    Node& spacing(double value) { return set("spacing", Value(value)); }
    Node& padding(double value) { return set("padding", Value(value)); }
    Node& cornerRadius(double value) { return set("cornerRadius", Value(value)); }
    Node& text(std::wstring value) { return set("text", Value(std::move(value))); }
    Node& placeholder(std::wstring value) { return set("placeholder", Value(std::move(value))); }
    Node& label(std::wstring value) { return set("label", Value(std::move(value))); }
    Node& checked(bool value = true) { return set("checked", Value(value)); }
    Node& readOnly(bool value = true) { return set("readOnly", Value(value)); }
    Node& value(double value) { return set("value", Value(value)); }
    Node& minValue(double value) { return set("min", Value(value)); }
    Node& maxValue(double value) { return set("max", Value(value)); }
    Node& step(double value) { return set("step", Value(value)); }
    Node& snap(bool value = true) { return set("snap", Value(value)); }
    Node& selectedIndex(int value) { return set("selectedIndex", Value(value)); }
    Node& items(std::initializer_list<std::wstring> values) {
        std::vector<Value> list;
        list.reserve(values.size());
        for (const auto& value : values) list.emplace_back(value);
        return set("items", Value::Array(std::move(list)));
    }
    Node& items(const std::vector<std::wstring>& values) {
        std::vector<Value> list;
        list.reserve(values.size());
        for (const auto& value : values) list.emplace_back(value);
        return set("items", Value::Array(std::move(list)));
    }
    Node& action(std::string name) {
        actionName = std::move(name);
        return *this;
    }
    Node& add(Node child) {
        children.push_back(std::move(child));
        return *this;
    }

    Node& bindText(const Var<std::wstring>& source, BindingMode mode = BindingMode::OneWay) {
        detail::TextBindingSource binding;
        binding.read = [source]() { return source.Get(); };
        binding.write = [source](const std::wstring& value) { source.Set(value); };
        binding.subscribe = [source](std::function<void(const std::wstring&)> fn) {
            return source.Subscribe(std::move(fn));
        };
        return addBinding<Var<std::wstring>>("text", "string", mode, source, [binding, mode](auto& element, auto& state) {
            detail::AttachTextBinding(element, binding, mode, state);
        });
    }

    Node& bindText(const Derived<std::wstring>& source, BindingMode mode = BindingMode::OneWay) {
        if (mode == BindingMode::TwoWay) throw Error("A derived value cannot be bound two-way");
        detail::TextBindingSource binding;
        binding.read = [source]() { return source.Get(); };
        binding.subscribe = [source](std::function<void(const std::wstring&)> fn) {
            return source.Subscribe(std::move(fn));
        };
        return addBinding<Derived<std::wstring>>("text", "string", mode, source, [binding, mode](auto& element, auto& state) {
            detail::AttachTextBinding(element, binding, mode, state);
        });
    }

    Node& bindChecked(const Var<bool>& source, BindingMode mode = BindingMode::TwoWay) {
        detail::BoolBindingSource binding;
        binding.read = [source]() { return source.Get(); };
        binding.write = [source](bool value) { source.Set(value); };
        binding.subscribe = [source](std::function<void(bool)> fn) {
            return source.Subscribe(std::move(fn));
        };
        return addBinding<Var<bool>>("checked", "bool", mode, source, [binding, mode](auto& element, auto& state) {
            detail::AttachBoolBinding(element, binding, mode, state);
        });
    }

    Node& bindChecked(const Derived<bool>& source) {
        detail::BoolBindingSource binding;
        binding.read = [source]() { return source.Get(); };
        binding.subscribe = [source](std::function<void(bool)> fn) {
            return source.Subscribe(std::move(fn));
        };
        return addBinding<Derived<bool>>("checked", "bool", BindingMode::OneWay, source, [binding](auto& element, auto& state) {
            detail::AttachBoolBinding(element, binding, BindingMode::OneWay, state);
        });
    }

    Node& bindNumber(const Var<float>& source, BindingMode mode = BindingMode::TwoWay) {
        detail::NumberBindingSource binding;
        binding.read = [source]() { return source.Get(); };
        binding.write = [source](float value) { source.Set(value); };
        binding.subscribe = [source](std::function<void(float)> fn) {
            return source.Subscribe(std::move(fn));
        };
        return addBinding<Var<float>>("value", "number", mode, source, [binding, mode](auto& element, auto& state) {
            detail::AttachNumberBinding(element, binding, mode, state);
        });
    }

    Node& bindNumber(const Derived<float>& source) {
        detail::NumberBindingSource binding;
        binding.read = [source]() { return source.Get(); };
        binding.subscribe = [source](std::function<void(float)> fn) {
            return source.Subscribe(std::move(fn));
        };
        return addBinding<Derived<float>>("value", "number", BindingMode::OneWay, source, [binding](auto& element, auto& state) {
            detail::AttachNumberBinding(element, binding, BindingMode::OneWay, state);
        });
    }

    Node& bindEnabled(const Var<bool>& source) {
        return bindFlag(source, false);
    }
    Node& bindEnabled(const Derived<bool>& source) {
        return bindFlag(source, false);
    }
    Node& bindVisible(const Var<bool>& source) {
        return bindFlag(source, true);
    }
    Node& bindVisible(const Derived<bool>& source) {
        return bindFlag(source, true);
    }

    bool operator==(const Node& other) const {
        return id == other.id && type == other.type && props == other.props &&
            children == other.children && bindings == other.bindings && actionName == other.actionName;
    }

private:
    template<class Source>
    Node& bindFlag(const Source& source, bool visible) {
        detail::BoolBindingSource binding;
        binding.read = [source]() { return source.Get(); };
        if constexpr (!Source::kIsDerived) {
            binding.write = [source](bool value) { source.Set(value); };
        }
        binding.subscribe = [source](std::function<void(bool)> fn) {
            return source.Subscribe(std::move(fn));
        };
        const char* property = visible ? "visible" : "enabled";
        return addBinding<Source>(property, "bool", BindingMode::OneWay, source,
            [binding, visible](auto& element, auto& state) {
                detail::AttachFlagBinding(element, binding, visible, state);
            });
    }

    template<class Source, class Install>
    Node& addBinding(std::string property, std::string valueType, BindingMode mode,
                     const Source& source, Install install) {
        for (const auto& existing : bindings) {
            if (existing.property == property) throw Error("Duplicate binding for '" + property + "'");
        }
        std::string sourceName = source.Name();
        if (sourceName.empty()) sourceName = id + "_" + property + "_value";
        bindings.push_back(BindingSpec{
            property, std::move(sourceName), Source::kIsDerived ? "derived" : "var",
            std::move(valueType), mode
        });
        runtimeHooks.push_back(RuntimeHook{std::move(install)});
        return *this;
    }
};

inline Node Column(std::string id) { return Node(std::move(id), "Column"); }
inline Node Row(std::string id) { return Node(std::move(id), "Row"); }
inline Node Card(std::string id) { return Node(std::move(id), "Card"); }
inline Node Label(std::string id) { return Node(std::move(id), "Label"); }
inline Node Button(std::string id) { return Node(std::move(id), "Button"); }
inline Node TextBox(std::string id) { return Node(std::move(id), "TextBox"); }
inline Node CheckBox(std::string id) { return Node(std::move(id), "CheckBox"); }
inline Node ToggleSwitch(std::string id) { return Node(std::move(id), "ToggleSwitch"); }
inline Node Slider(std::string id) { return Node(std::move(id), "Slider"); }
inline Node ComboBox(std::string id) { return Node(std::move(id), "ComboBox"); }
inline Node ProgressBar(std::string id) { return Node(std::move(id), "ProgressBar"); }

} // namespace ZufyUI::decl
