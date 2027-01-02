#pragma once

#include "ZufyUI/declarative/runtime/BuiltinComponents.h"
#include "ZufyUI/core/Signals.h"
#include "ZufyUI/declarative/runtime/Json.h"
#include "ZufyUI/declarative/runtime/ViewModel.h"

#include <any>
#include <iterator>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <type_traits>

namespace ZufyUI::decl {

using ComponentJson = runtime_detail::Json;
using ComponentProps = std::map<std::wstring, ComponentJson>;
using ComponentElement = std::shared_ptr<UIElement>;
using ComponentConnections = std::shared_ptr<ConnectionGroup>;

enum class ChildPolicy { Leaf, OptionalOne, RequiredOne, Many };
enum class RegistrationMode { Unique, ScopedOverride };

struct PropertySchema {
    std::wstring kind;
    float low = 0;
    float high = 0;
};

struct PropertyAdapter {
    PropertySchema schema;
    std::function<void(UIElement&, const ComponentJson&)> set;
    std::function<std::any(const UIElement&)> get;
    std::function<void(UIElement&)> reset;
    std::function<void(const ComponentJson&)> validate;
};

// A connection owns its command identity, never the Runtime or a NodeSpec.
// Custom Bind callbacks must copy the binding, use binding.group and fire on the UI thread.
struct EventBinding {
    std::weak_ptr<ViewModel> model;
    EventContext context;
    ComponentConnections group;

    void Emit(EventContext payload = {}) const {
        if (auto owner = model.lock()) {
            payload.id = context.id;
            payload.type = context.type;
            payload.event = context.event;
            payload.command = context.command;
            owner->Invoke(payload);
        }
    }

    template<class Signal>
    void Connect(Signal& signal) const {
        // Do not capture the owning ConnectionGroup in its own slot.
        signal.connect([weak = model, base = context](const auto&... args) {
            if (auto owner = weak.lock()) {
                auto payload = base;
                (ReadArgument(payload, args), ...);
                owner->Invoke(payload);
            }
        }, ConnectionThread::CurrentThread, group);
    }

private:
    template<class V>
    static void ReadArgument(EventContext& out, const V& v) {
        using U = std::remove_cvref_t<V>;
        if constexpr (std::is_same_v<U, bool>) {
            if (!out.boolean) out.boolean = v;
        } else if constexpr (std::is_arithmetic_v<U>) {
            if (!out.number) {
                out.number = static_cast<double>(v);
                if constexpr (std::is_integral_v<U>) {
                    if (!out.index && static_cast<double>(v) >= (std::numeric_limits<int>::min)() &&
                        static_cast<double>(v) <= (std::numeric_limits<int>::max)()) out.index = static_cast<int>(v);
                }
            } else if (!out.secondNumber) {
                out.secondNumber = static_cast<double>(v);
            }
        } else if constexpr (std::is_same_v<U, std::wstring> || std::is_same_v<U, std::wstring_view>) {
            if (!out.text) out.text.emplace(v);
        } else if constexpr (std::is_same_v<U, SYSTEMTIME>) {
            if (!out.dateTime) out.dateTime = v;
            else if (!out.secondDateTime) out.secondDateTime = v;
        } else if constexpr (std::is_same_v<U, KeyChord>) {
            out.chord = v;
        } else if constexpr (std::is_same_v<U, std::vector<std::wstring>>) {
            out.tags = v;
        } else if constexpr (std::is_same_v<U, std::shared_ptr<TreeNode>>) {
            if (v) {
                out.nodeDepth = v->depth;
                if (!v->columns.empty() && v->columns.front()) out.nodeText = v->columns.front()->GetText();
                if (!out.number) out.number = static_cast<double>(v->depth);
            }
        }
    }
};

using EventAdapter = std::function<void(UIElement&, const EventBinding&)>;

struct ComponentDefinition {
    std::wstring type, group = L"custom";
    bool root = false;
    ChildPolicy children = ChildPolicy::Leaf;
    std::function<ComponentElement()> create;
    std::map<std::wstring, PropertyAdapter> properties;
    std::map<std::wstring, EventAdapter> events;
    std::function<void(UIElement&, const ComponentElement&, std::size_t)> attach;
    // Detach all owned children before reparenting. Preserve unrelated internal visuals.
    std::function<void(UIElement&)> clear;
    std::function<void(UIElement&, const ComponentProps&)> hydrate;
    std::function<void(UIElement&)> mount, unmount;

    ComponentElement Create() const {
        auto element = create();
        runtime_detail::Require(element && (!root || dynamic_cast<::ZufyUI::Layout*>(element.get())),
            L"Invalid factory result for " + type);
        return element;
    }
};

using ComponentHandle = std::shared_ptr<const ComponentDefinition>;

namespace runtime_detail {

// Compatibility view for the original designer manifest. The snapshot owns
// the backing strings and the exact factory generation.
struct ComponentDef {
    const wchar_t* type;
    const wchar_t* group;
    bool acceptsChildren;
    bool singleChild;
    bool root;
    std::function<ComponentElement()> create;
    ComponentHandle definition;
    bool builtin;
};

struct RegistryState {
    std::mutex mutex;
    std::vector<ComponentHandle> entries;
    std::size_t builtinCount = 0;
    std::shared_ptr<const std::vector<ComponentDef>> cache;
};

} // namespace runtime_detail

class ComponentRegistry;

class RegistrationToken {
    friend class ComponentRegistry;
    std::weak_ptr<runtime_detail::RegistryState> state_;
    ComponentHandle entry_;

    RegistrationToken(const std::shared_ptr<runtime_detail::RegistryState>& state, ComponentHandle entry)
        : state_(state), entry_(std::move(entry)) {}
public:
    RegistrationToken() = default;
    RegistrationToken(const RegistrationToken&) = delete;
    RegistrationToken& operator=(const RegistrationToken&) = delete;
    RegistrationToken(RegistrationToken&&) noexcept = default;
    RegistrationToken& operator=(RegistrationToken&& other) noexcept {
        if (this != &other) {
            Reset();
            state_ = std::move(other.state_);
            entry_ = std::move(other.entry_);
        }
        return *this;
    }
    ~RegistrationToken() { Reset(); }
    void Reset() noexcept {
        auto retired = std::move(entry_);
        if (!retired) return;
        if (auto state = state_.lock()) {
            std::lock_guard lock(state->mutex);
            std::erase(state->entries, retired);
            state->cache.reset();
        }
        // Release captured user state only after dropping the registry lock.
    }
};

class ComponentRegistry {
    std::shared_ptr<runtime_detail::RegistryState> state_ = std::make_shared<runtime_detail::RegistryState>();
public:
    using Manifest = std::vector<runtime_detail::ComponentDef>;
    using Snapshot = std::shared_ptr<const Manifest>;

    ComponentRegistry() = default;
private:
    explicit ComponentRegistry(std::vector<ComponentDefinition> builtins) {
        for (auto& item : builtins)
            state_->entries.push_back(std::make_shared<const ComponentDefinition>(std::move(item)));
        state_->builtinCount = state_->entries.size();
    }
public:
    ComponentRegistry(const ComponentRegistry&) = delete;
    ComponentRegistry& operator=(const ComponentRegistry&) = delete;
    static ComponentRegistry& Default();

    // Registrations are metadata only. Factories, setters and hooks are UI-thread operations.
    // A scoped override shadows a custom generation until its own token is released.
    [[nodiscard]] RegistrationToken Register(ComponentDefinition definition,
        RegistrationMode mode = RegistrationMode::Unique) {
        using runtime_detail::Require;
        using runtime_detail::Name;
        Require(Name(definition.type) && definition.type != L"Draw" && definition.type != L"Native" &&
            !definition.group.empty() && definition.create, L"Invalid component " + definition.type);
        const bool leaf = definition.children == ChildPolicy::Leaf;
        Require(leaf ? !definition.attach && !definition.clear : definition.attach && definition.clear,
            L"Container needs both attach and clear on " + definition.type);
        for (const auto& [key, adapter] : definition.properties) {
            const auto& schema = adapter.schema;
            Require(Name(key) && adapter.set && std::isfinite(schema.low) && std::isfinite(schema.high) &&
                schema.low <= schema.high && (schema.kind != L"string" ||
                (schema.low >= 0 && schema.high <= 16777216)), L"Invalid property " + key);
            constexpr std::wstring_view kinds[] = { L"number", L"integer", L"boolean", L"string", L"color",
                L"stringList", L"numberList", L"edges", L"json", L"date", L"time", L"dateTime" };
            Require(std::find(std::begin(kinds), std::end(kinds), schema.kind) != std::end(kinds),
                L"Unknown property kind " + schema.kind);
        }
        for (const auto& [key, adapter] : definition.events)
            Require(Name(key) && adapter, L"Invalid event " + key);

        auto entry = std::make_shared<const ComponentDefinition>(std::move(definition));
        std::lock_guard lock(state_->mutex);
        for (std::size_t i = 0; i < state_->entries.size(); ++i) {
            if (state_->entries[i]->type == entry->type)
                Require(i >= state_->builtinCount && mode == RegistrationMode::ScopedOverride,
                    L"Component already registered " + entry->type);
        }
        state_->entries.push_back(entry);
        state_->cache.reset();
        return RegistrationToken(state_, std::move(entry));
    }

    Snapshot Capture() const {
        std::lock_guard lock(state_->mutex);
        if (state_->cache) return state_->cache;
        auto result = std::make_shared<Manifest>();
        std::map<std::wstring_view, std::size_t> positions;
        std::size_t ordinal = 0;
        for (const auto& entry : state_->entries) {
            auto [where, added] = positions.emplace(entry->type, result->size());
            if (added) result->emplace_back();
            const auto policy = entry->children;
            result->at(where->second) = {entry->type.c_str(), entry->group.c_str(), policy != ChildPolicy::Leaf,
                policy == ChildPolicy::RequiredOne || policy == ChildPolicy::OptionalOne, entry->root,
                [entry] { return entry->Create(); }, entry, ordinal++ < state_->builtinCount};
        }
        state_->cache = result;
        return result;
    }

    static ComponentHandle Find(const Snapshot& snapshot, std::wstring_view type) {
        if (snapshot) for (const auto& item : *snapshot) if (type == item.type) return item.definition;
        return {};
    }
    ComponentHandle Find(std::wstring_view type) const { return Find(Capture(), type); }
};

namespace runtime_detail {
inline Color DecodeColor(const Str& text) {
    Require(text.size() == 7 || text.size() == 9, L"Expected #RRGGBB or #AARRGGBB");
    Require(text.front() == L'#', L"Expected #RRGGBB or #AARRGGBB");
    auto digit = [](wchar_t c) -> int {
        if (c >= L'0' && c <= L'9') return c - L'0';
        if (c >= L'a' && c <= L'f') return c - L'a' + 10;
        if (c >= L'A' && c <= L'F') return c - L'A' + 10;
        return -1;
    };
    auto byte = [&](std::size_t offset) {
        const int high = digit(text[offset]);
        const int low = digit(text[offset + 1]);
        Require(high >= 0 && low >= 0, L"Expected #RRGGBB or #AARRGGBB");
        return static_cast<std::uint8_t>(high * 16 + low);
    };
    if (text.size() == 7) return Color::FromArgb(255, byte(1), byte(3), byte(5));
    return Color::FromArgb(byte(1), byte(3), byte(5), byte(7));
}

template<class V>
inline PropertySchema ComponentSchema() {
    if constexpr (std::is_same_v<V, float>) return {L"number", -1e30f, 1e30f};
    else if constexpr (std::is_same_v<V, int>) return {L"integer", -16777216, 16777216};
    else if constexpr (std::is_same_v<V, bool>) return {L"boolean"};
    else if constexpr (std::is_same_v<V, Str>) return {L"string", 0, 65536};
    else if constexpr (std::is_same_v<V, Color>) return {L"color"};
    else if constexpr (std::is_same_v<V, Thickness>) return {L"edges", -4096, 4096};
    else if constexpr (std::is_same_v<V, std::vector<Str>>) return {L"stringList"};
    else if constexpr (std::is_same_v<V, std::vector<float>>) return {L"numberList", -1e30f, 1e30f};
    else {
        static_assert(std::is_same_v<V, Json>, "Unsupported property type, use ComponentJson with a custom validator");
        return {L"json"};
    }
}

template<class V>
inline V ComponentValue(const Json& value) {
    if constexpr (std::is_same_v<V, float>) return value.number;
    else if constexpr (std::is_same_v<V, int>) {
        Require(value.number >= -16777216 && value.number <= 16777216 &&
            std::trunc(value.number) == value.number, L"Invalid integer property");
        return static_cast<int>(value.number);
    } else if constexpr (std::is_same_v<V, bool>) return value.number != 0;
    else if constexpr (std::is_same_v<V, Str>) return value.StringValue();
    else if constexpr (std::is_same_v<V, Color>) return DecodeColor(value.StringValue());
    else if constexpr (std::is_same_v<V, Thickness>) {
        return Thickness(value.items.at(0).number, value.items.at(1).number,
            value.items.at(2).number, value.items.at(3).number);
    } else if constexpr (std::is_same_v<V, Json>) return value;
    else {
        V result;
        result.reserve(value.items.size());
        for (const auto& item : value.items) result.push_back(ComponentValue<typename V::value_type>(item));
        return result;
    }
}

} // namespace runtime_detail

template<class T>
class ComponentBuilder {
    static_assert(std::is_base_of_v<UIElement, T>);
    ComponentDefinition def_;
public:
    ComponentBuilder(std::wstring name, std::function<std::shared_ptr<T>()> factory) {
        runtime_detail::Require(bool(factory), L"Missing factory " + name);
        def_.type = std::move(name);
        def_.create = std::move(factory);
    }
    ComponentBuilder& Group(std::wstring group) { def_.group = std::move(group); return *this; }
    ComponentBuilder& Root() {
        static_assert(std::is_base_of_v<::ZufyUI::Layout, T>);
        def_.root = true;
        return *this;
    }
    template<class Attach, class Clear>
    ComponentBuilder& Children(ChildPolicy policy, Attach attach, Clear clear) {
        def_.children = policy;
        def_.attach = [attach](UIElement& e, const ComponentElement& child, std::size_t index) {
            if constexpr (std::is_same_v<std::invoke_result_t<const Attach&, T&, const ComponentElement&, std::size_t>, bool>) {
                runtime_detail::Require(std::invoke(attach, dynamic_cast<T&>(e), child, index),
                    L"Container rejected child " + child->GetAutomationId());
            } else {
                std::invoke(attach, dynamic_cast<T&>(e), child, index);
            }
        };
        def_.clear = [clear](UIElement& e) { std::invoke(clear, dynamic_cast<T&>(e)); };
        return *this;
    }

    template<class V, class Setter>
    ComponentBuilder& Property(std::wstring key, Setter setter,
        PropertySchema schema = runtime_detail::ComponentSchema<V>(),
        std::function<V(const T&)> get = {}, std::function<void(T&)> reset = {},
        std::function<void(const ComponentJson&)> validate = {}) {
        const auto expected = runtime_detail::ComponentSchema<V>().kind;
        runtime_detail::Require(schema.kind == expected || (expected == L"string" &&
            (schema.kind == L"date" || schema.kind == L"time" || schema.kind == L"dateTime")),
            L"Incompatible schema for " + key);
        if constexpr (std::is_same_v<V, int>)
            runtime_detail::Require(schema.low >= -16777216 && schema.high <= 16777216,
                L"Integer schema exceeds JSON float precision on " + key);
        PropertyAdapter adapter;
        adapter.schema = std::move(schema);
        adapter.validate = std::move(validate);
        adapter.set = [setter](UIElement& e, const ComponentJson& value) {
            std::invoke(setter, dynamic_cast<T&>(e), runtime_detail::ComponentValue<V>(value));
        };
        if (get) adapter.get = [get](const UIElement& e) -> std::any { return get(dynamic_cast<const T&>(e)); };
        if (reset) adapter.reset = [reset](UIElement& e) { reset(dynamic_cast<T&>(e)); };
        runtime_detail::Require(def_.properties.emplace(key, std::move(adapter)).second, L"Duplicate property " + key);
        return *this;
    }

    template<class Owner, class... Args>
    ComponentBuilder& Event(std::wstring key, ZSignal<Args...> Owner::* signal) {
        runtime_detail::Require(signal != nullptr, L"Missing signal " + key);
        return Bind(std::move(key), [signal](T& target, const EventBinding& binding) {
            binding.Connect(target.*signal);
        });
    }
    template<class Binder>
    ComponentBuilder& Bind(std::wstring key, Binder bind) {
        runtime_detail::Require(def_.events.emplace(key, [bind](UIElement& e, const EventBinding& binding) {
            std::invoke(bind, dynamic_cast<T&>(e), binding);
        }).second, L"Duplicate event " + key);
        return *this;
    }
    template<class F>
    ComponentBuilder& Hydrate(F fn) {
        def_.hydrate = [fn](UIElement& e, const ComponentProps& props) { std::invoke(fn, dynamic_cast<T&>(e), props); };
        return *this;
    }
    template<class Mount, class Unmount>
    ComponentBuilder& Lifecycle(Mount mount, Unmount unmount) {
        def_.mount = [mount](UIElement& e) { std::invoke(mount, dynamic_cast<T&>(e)); };
        def_.unmount = [unmount](UIElement& e) { std::invoke(unmount, dynamic_cast<T&>(e)); };
        return *this;
    }
    ComponentDefinition Build() { return std::move(def_); }
    [[nodiscard]] RegistrationToken Commit(RegistrationMode mode = RegistrationMode::Unique) {
        return ComponentRegistry::Default().Register(Build(), mode);
    }
};

template<class T>
[[nodiscard]] ComponentBuilder<T> RegisterComponent(std::wstring name,
    std::function<std::shared_ptr<T>()> factory = [] { return std::make_shared<T>(); }) {
    return ComponentBuilder<T>(std::move(name), std::move(factory));
}

inline ComponentRegistry& ComponentRegistry::Default() {
    static ComponentRegistry registry([] {
        std::vector<ComponentDefinition> result;
        for (const auto& builtin : runtime_detail::BuiltinComponents()) {
            ComponentDefinition entry;
            entry.type = builtin.type;
            entry.group = builtin.group;
            entry.root = builtin.root;
            entry.create = builtin.create;
            if (builtin.singleChild) entry.children = entry.type == L"Expander"
                ? ChildPolicy::OptionalOne : ChildPolicy::RequiredOne;
            else if (builtin.acceptsChildren) entry.children = ChildPolicy::Many;
            result.push_back(std::move(entry));
        }
        return result;
    }());
    return registry;
}

} // namespace ZufyUI::decl
