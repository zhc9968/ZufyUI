#pragma once
#include "ZufyUI/declarative/runtime/ComponentRegistry.h"

namespace ZufyUI::decl::runtime_detail {

// Borrowed legacy views expire on the next call to the same accessor
// following a registration change on any thread. Long-lived readers use Capture().
inline const ComponentRegistry::Manifest& Components() {
    thread_local ComponentRegistry::Snapshot snapshot;
    snapshot = ComponentRegistry::Default().Capture();
    return *snapshot;
}

inline const ComponentDef* FindComponent(std::wstring_view type) {
    thread_local ComponentRegistry::Snapshot snapshot;
    auto current = ComponentRegistry::Default().Capture();
    const auto it = std::find_if(current->begin(), current->end(),
        [&](const ComponentDef& item) { return type == item.type; });
    snapshot = current;
    return it == current->end() ? nullptr : &*it;
}

inline bool KnownComponent(const std::wstring& type) {
    return static_cast<bool>(ComponentRegistry::Default().Find(type));
}

inline std::vector<std::wstring> ComponentNames() {
    const auto snapshot = ComponentRegistry::Default().Capture();
    std::vector<std::wstring> names;
    names.reserve(snapshot->size());
    for (const auto& def : *snapshot) names.emplace_back(def.type);
    return names;
}

} // namespace ZufyUI::decl::runtime_detail
