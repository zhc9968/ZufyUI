#pragma once
// Header-only reactive values for ZufyUI::decl. UI-thread affine, no dependencies.

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace ZufyUI::decl {

namespace detail {

template<class T>
struct ReactiveCell {
    using Listener = std::function<void(const T&)>;

    T value{};
    bool notifying = false;
    std::uint64_t nextId = 1;
    std::map<std::uint64_t, std::shared_ptr<Listener>> listeners;
    std::vector<std::function<void()>> owned;

    ~ReactiveCell() {
        for (auto it = owned.rbegin(); it != owned.rend(); ++it) {
            if (*it) (*it)();
        }
    }
};

template<class T>
inline std::function<void()> SubscribeReactive(
    const std::shared_ptr<ReactiveCell<T>>& state, std::function<void(const T&)> listener) {
    if (!state || !listener) return {};
    const std::uint64_t id = state->nextId++;
    auto entry = std::make_shared<std::function<void(const T&)>>(std::move(listener));
    state->listeners.emplace(id, entry);
    std::weak_ptr<ReactiveCell<T>> weak = state;
    return [weak, id]() {
        if (auto cell = weak.lock()) cell->listeners.erase(id);
    };
}

template<class T>
inline bool AssignReactive(const std::shared_ptr<ReactiveCell<T>>& state, T value) {
    if (!state || state->notifying || state->value == value) return false;
    state->value = std::move(value);
    state->notifying = true;
    struct Reset {
        ReactiveCell<T>* cell;
        ~Reset() { cell->notifying = false; }
    } reset{ state.get() };

    std::vector<std::shared_ptr<std::function<void(const T&)>>> snapshot;
    snapshot.reserve(state->listeners.size());
    for (const auto& entry : state->listeners) {
        if (entry.second) snapshot.push_back(entry.second);
    }
    for (const auto& listener : snapshot) {
        if (listener && *listener) (*listener)(state->value);
    }
    return true;
}

} // namespace detail

template<class T>
class Var {
public:
    using value_type = T;
    static constexpr bool kIsDerived = false;

    explicit Var(std::string name)
        : state_(std::make_shared<detail::ReactiveCell<T>>()), name_(std::move(name)) {}

    Var(std::string name, T initial)
        : state_(std::make_shared<detail::ReactiveCell<T>>()), name_(std::move(name)) {
        state_->value = std::move(initial);
    }

    Var(const Var&) = default;
    Var(Var&&) noexcept = default;
    Var& operator=(const Var&) = default;
    Var& operator=(Var&&) noexcept = default;

    const T& Get() const { return state_->value; }
    const std::string& Name() const { return name_; }
    bool Set(T value) const { return detail::AssignReactive(state_, std::move(value)); }

    std::function<void()> Subscribe(std::function<void(const T&)> listener) const {
        return detail::SubscribeReactive(state_, std::move(listener));
    }

private:
    std::shared_ptr<detail::ReactiveCell<T>> state_;
    std::string name_;
};

template<class T>
class Derived {
public:
    using value_type = T;
    static constexpr bool kIsDerived = true;

    explicit Derived(std::shared_ptr<detail::ReactiveCell<T>> state, std::string name = {})
        : state_(std::move(state)), name_(std::move(name)) {}

    explicit Derived(std::string name, T initial)
        : state_(std::make_shared<detail::ReactiveCell<T>>()), name_(std::move(name)) {
        state_->value = std::move(initial);
    }

    const T& Get() const { return state_->value; }
    const std::string& Name() const { return name_; }

    std::function<void()> Subscribe(std::function<void(const T&)> listener) const {
        return detail::SubscribeReactive(state_, std::move(listener));
    }

    // Internal factory helper: emit a derived value on the UI thread.
    bool Emit(T value) const {
        if (!state_ || state_->notifying || state_->value == value) return false;
        state_->value = std::move(value);
        state_->notifying = true;
        struct Reset {
            detail::ReactiveCell<T>* cell;
            ~Reset() { cell->notifying = false; }
        } reset{ state_.get() };
        std::vector<std::shared_ptr<std::function<void(const T&)>>> snapshot;
        for (const auto& entry : state_->listeners) {
            if (entry.second) snapshot.push_back(entry.second);
        }
        for (const auto& listener : snapshot) {
            if (listener && *listener) (*listener)(state_->value);
        }
        return true;
    }

    detail::ReactiveCell<T>* CellForFactory() const { return state_.get(); }

private:
    std::shared_ptr<detail::ReactiveCell<T>> state_;
    std::string name_;
};

template<class Source, class Fn>
auto derived(const Source& source, Fn fn) {
    using SourceValue = std::decay_t<decltype(source.Get())>;
    using Result = std::decay_t<std::invoke_result_t<Fn&, const SourceValue&>>;
    auto state = std::make_shared<detail::ReactiveCell<Result>>();
    state->value = fn(source.Get());
    state->owned.emplace_back([source]() { (void)source; });

    std::weak_ptr<detail::ReactiveCell<Result>> weak = state;
    std::shared_ptr<Fn> function = std::make_shared<Fn>(std::move(fn));
    auto cleanup = source.Subscribe([weak, function, source](const SourceValue&) {
        auto cell = weak.lock();
        if (!cell || cell->notifying) return;
        Result next = (*function)(source.Get());
        if (next == cell->value) return;
        cell->value = std::move(next);
        cell->notifying = true;
        struct Reset {
            detail::ReactiveCell<Result>* value;
            ~Reset() { value->notifying = false; }
        } reset{ cell.get() };
        std::vector<std::shared_ptr<std::function<void(const Result&)>>> snapshot;
        for (const auto& entry : cell->listeners) {
            if (entry.second) snapshot.push_back(entry.second);
        }
        for (const auto& listener : snapshot) {
            if (listener && *listener) (*listener)(cell->value);
        }
    });
    state->owned.push_back(std::move(cleanup));
    return Derived<Result>(std::move(state));
}

template<class SourceA, class SourceB, class Fn>
auto derived(const SourceA& sourceA, const SourceB& sourceB, Fn fn) {
    using A = std::decay_t<decltype(sourceA.Get())>;
    using B = std::decay_t<decltype(sourceB.Get())>;
    using Result = std::decay_t<std::invoke_result_t<Fn&, const A&, const B&>>;
    auto state = std::make_shared<detail::ReactiveCell<Result>>();
    state->value = fn(sourceA.Get(), sourceB.Get());
    state->owned.emplace_back([sourceA]() { (void)sourceA; });
    state->owned.emplace_back([sourceB]() { (void)sourceB; });

    auto function = std::make_shared<Fn>(std::move(fn));
    auto publish = [function](const std::shared_ptr<detail::ReactiveCell<Result>>& cell,
                              const A& a, const B& b) {
        if (!cell || cell->notifying) return;
        Result next = (*function)(a, b);
        if (next == cell->value) return;
        cell->value = std::move(next);
        cell->notifying = true;
        struct Reset {
            detail::ReactiveCell<Result>* value;
            ~Reset() { value->notifying = false; }
        } reset{ cell.get() };
        std::vector<std::shared_ptr<std::function<void(const Result&)>>> snapshot;
        for (const auto& entry : cell->listeners) {
            if (entry.second) snapshot.push_back(entry.second);
        }
        for (const auto& listener : snapshot) {
            if (listener && *listener) (*listener)(cell->value);
        }
    };

    std::weak_ptr<detail::ReactiveCell<Result>> weak = state;
    auto cleanupA = sourceA.Subscribe([weak, sourceB, publish](const A& a) {
        publish(weak.lock(), a, sourceB.Get());
    });
    auto cleanupB = sourceB.Subscribe([weak, sourceA, publish](const B& b) {
        publish(weak.lock(), sourceA.Get(), b);
    });
    state->owned.push_back(std::move(cleanupA));
    state->owned.push_back(std::move(cleanupB));
    return Derived<Result>(std::move(state));
}

} // namespace ZufyUI::decl
