#pragma once
// UI-thread-affine observable values and command table for the declarative
// JSON runtime. Mirrors the community ViewModel/ViewBindings model without
// touching the rendering core or the typed ZufyUI::decl::Var layer.

#include "ZufyUI/core/Foundation.h"

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace ZufyUI::decl {

template<class T>
class Observable {
public:
    using Listener = std::function<void(const T&)>;

    Observable() : cell_(std::make_shared<Cell>()) {}
    explicit Observable(T initial) : cell_(std::make_shared<Cell>()) { cell_->value = std::move(initial); }

    const T& Get() const noexcept { return cell_->value; }

    bool Set(T value) {
        // A listener may synchronously release the final external owner. Keep
        // the cell alive until notification unwinds and notifying is reset.
        auto keepAlive = cell_;
        auto& cell = *keepAlive;
        if (cell.notifying || cell.value == value) return false;
        cell.value = std::move(value);
        cell.notifying = true;
        struct Reset {
            Cell& cell;
            ~Reset() { cell.notifying = false; }
        } reset{ cell };
        std::vector<std::shared_ptr<Entry>> snapshot;
        snapshot.reserve(cell.listeners.size());
        for (const auto& [id, listener] : cell.listeners) {
            (void)id;
            if (listener) snapshot.push_back(listener);
        }
        for (const auto& listener : snapshot) {
            // A listener may unsubscribe itself or a later listener while this
            // notification is in flight. The snapshot keeps entries alive, but
            // only entries still active at their turn may run.
            if (listener && listener->active && listener->function) listener->function(cell.value);
        }
        return true;
    }

    std::function<void()> Subscribe(Listener listener) {
        if (!listener) return {};
        const std::uint64_t id = cell_->nextId++;
        auto entry = std::make_shared<Entry>(Entry{ std::move(listener), true });
        cell_->listeners.emplace(id, entry);
        std::weak_ptr<Cell> weak = cell_;
        return [weak, id, entry]() {
            entry->active = false;
            if (auto cell = weak.lock()) cell->listeners.erase(id);
        };
    }

    std::size_t ListenerCount() const noexcept { return cell_->listeners.size(); }

private:
    struct Entry {
        Listener function;
        bool active = true;
    };

    struct Cell {
        T value{};
        bool notifying = false;
        std::uint64_t nextId = 1;
        std::map<std::uint64_t, std::shared_ptr<Entry>> listeners;
    };

    std::shared_ptr<Cell> cell_;
};

struct EventContext {
    std::wstring id, type, event, command;
    std::optional<bool> boolean;
    std::optional<double> number;
    std::optional<double> secondNumber;
    std::optional<int> index;
    std::optional<std::wstring> text;
    std::optional<SYSTEMTIME> dateTime;
    std::optional<SYSTEMTIME> secondDateTime;
    std::optional<KeyChord> chord;
    std::optional<std::wstring> nodeText;
    std::optional<int> nodeDepth;
    std::vector<std::wstring> tags;
};

class ViewModel {
public:
    using Str = std::wstring;

    std::shared_ptr<Observable<Str>> Text(const Str& key) { return Field(text_, key); }
    std::shared_ptr<Observable<bool>> Flag(const Str& key) { return Field(flags_, key); }
    std::shared_ptr<Observable<float>> Number(const Str& key) { return Field(numbers_, key); }
    std::shared_ptr<Observable<Color>> Tint(const Str& key) { return Field(colors_, key); }

    using EventHandler = std::function<void(const EventContext&)>;

    void OnEvent(const Str& key, EventHandler function) {
        if (function) handlers_[key] = std::move(function);
        else handlers_.erase(key);
    }

    void OnCommand(const Str& key, std::function<void()> function) {
        if (!function) return OnEvent(key, {});
        OnEvent(key, [fn = std::move(function)](const EventContext&) { fn(); });
    }

    void Invoke(const EventContext& context) const {
        auto it = handlers_.find(context.command);
        if (it == handlers_.end()) return;
        auto function = it->second;
        function(context);
    }

    void Invoke(const Str& key) const {
        EventContext context;
        context.command = key;
        Invoke(context);
    }

    bool HasCommand(const Str& key) const { return handlers_.find(key) != handlers_.end(); }
    std::size_t CommandCount() const noexcept { return handlers_.size(); }
    void ClearCommands() { handlers_.clear(); }

private:
    template<class T>
    using Fields = std::map<Str, std::shared_ptr<Observable<T>>>;

    template<class T>
    static std::shared_ptr<Observable<T>> Field(Fields<T>& fields, const Str& key) {
        auto& cell = fields[key];
        if (!cell) cell = std::make_shared<Observable<T>>();
        return cell;
    }

    Fields<Str> text_;
    Fields<bool> flags_;
    Fields<float> numbers_;
    Fields<Color> colors_;
    std::map<Str, EventHandler> handlers_;
};

} // namespace ZufyUI::decl
