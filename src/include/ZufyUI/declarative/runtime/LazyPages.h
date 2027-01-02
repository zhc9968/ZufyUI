#pragma once
#include "ZufyUI/declarative/runtime/Runtime.h"

namespace ZufyUI::decl {

// Each route is a complete ui.v1 layout document with its own IDs and model.
// The outer host and all runtimes belong to Window's UI thread. Destroy the
// router before Window. No JSON is read until Navigate() enters that route.
class LazyPages {
public:
    using Setup = std::function<void(Runtime&)>;
    enum class Retention { Cache, ReleaseOnLeave };

    LazyPages(Window& window, std::shared_ptr<LayoutHost> outlet,
        std::shared_ptr<ResourceManager> resources = std::make_shared<ResourceManager>())
        : window_(window), outlet_(std::move(outlet)), resources_(std::move(resources)) {
        if (!outlet_ || !resources_) throw std::invalid_argument("Missing outlet or resources");
    }
    LazyPages(const LazyPages&) = delete;
    LazyPages& operator=(const LazyPages&) = delete;
    ~LazyPages() {
        busy_ = true;
        if (active_ && outlet_->GetContent() == active_->host) outlet_->SetContent(nullptr);
        pages_.clear();
    }

    bool Add(std::wstring name, std::filesystem::path file, Retention retention = Retention::Cache,
             Setup setup = {}, bool watch = false) {
        if (busy_ || name.empty() || file.empty()) return false;
        return routes_.emplace(std::move(name), Route{std::move(file), retention, std::move(setup), watch}).second;
    }
    ResourceManager& Resources() const { return *resources_; }
    Runtime* Current() const noexcept { return active_ ? &active_->ui : nullptr; }
    const std::wstring& CurrentName() const noexcept { return name_; }
    const std::wstring& LastError() const noexcept { return error_; }
    std::size_t ResidentCount() const noexcept { return pages_.size(); }
    // Capacity counts inactive pages only. Zero releases every outgoing page.
    void SetCacheLimit(std::size_t maxInactive) {
        if (busy_) return;
        Guard lock(busy_);
        limit_ = maxInactive;
        Trim();
    }
    bool Evict(const std::wstring& name) {
        if (busy_ || name == name_) return false;
        Guard lock(busy_);
        return pages_.erase(name) != 0;
    }
    bool Navigate(std::wstring name) {
        if (busy_) return false;
        Guard lock(busy_);
        error_.clear();
        auto it = routes_.find(name);
        if (it == routes_.end()) { error_ = L"Unknown page " + name; return false; }
        if (active_ && name == name_) return true;
        const Route& route = it->second;
        try {
            auto page = pages_.find(name);
            if (page == pages_.end()) {
                auto next = std::make_unique<Instance>(window_);
                next->ui.SetResources(resources_);
                if (route.setup) route.setup(next->ui);
                const bool loaded = route.watch ? next->ui.Watch(route.file) : next->ui.LoadFile(route.file);
                if (!loaded || !next->ui.Root()) {
                    error_ = next->ui.LastError();
                    return false;
                }
                next->generation = resources_->Revision();
                page = pages_.emplace(name, std::move(next)).first;
            } else if (route.watch || page->second->generation != resources_->Revision()) {
                auto& ui = page->second->ui;
                const bool loaded = route.watch ? ui.Watch(route.file) : ui.LoadFile(route.file);
                if (!loaded) { error_ = ui.LastError(); return false; }
                page->second->generation = resources_->Revision();
            }
            auto* target = page->second.get();
            outlet_->SetContent(target->host);
            if (outlet_->GetContent() != target->host) {
                target->ui.StopWatching();
                error_ = L"Cannot attach page " + name;
                return false;
            }
            if (active_) active_->ui.StopWatching();
            active_ = target;
            name_.swap(name);
            target->use = ++clock_;
            if (!name.empty() && routes_.at(name).retention == Retention::ReleaseOnLeave) pages_.erase(name);
            Trim();
            return true;
        } catch (...) { error_ = L"Failed to prepare page " + name; return false; }
    }
private:
    struct Guard {
        bool& busy;
        explicit Guard(bool& flag) : busy(flag) { busy = true; }
        ~Guard() { busy = false; }
    };
    struct Route { std::filesystem::path file; Retention retention; Setup setup; bool watch; };
    struct Instance {
        std::shared_ptr<LayoutHost> host = std::make_shared<runtime_detail::RuntimeLayoutHost>();
        Runtime ui;
        std::uint64_t use = 0, generation = 0;
        explicit Instance(Window& window) : ui(window, *host) {
            host->SetFillWidth(true);
            host->SetFillHeight(true);
        }
    };
    void Trim() {
        while (pages_.size() - (active_ ? 1 : 0) > limit_) {
            auto oldest = pages_.end();
            for (auto i = pages_.begin(); i != pages_.end(); ++i)
                if (i->second.get() != active_ && (oldest == pages_.end() || i->second->use < oldest->second->use))
                    oldest = i;
            pages_.erase(oldest);
        }
    }
    Window& window_;
    std::shared_ptr<LayoutHost> outlet_;
    std::shared_ptr<ResourceManager> resources_;
    std::map<std::wstring, Route> routes_;
    std::map<std::wstring, std::unique_ptr<Instance>> pages_;
    Instance* active_ = nullptr;
    std::wstring name_, error_;
    bool busy_ = false;
    std::uint64_t clock_ = 0;
    std::size_t limit_ = 3;
};

} // namespace ZufyUI::decl
