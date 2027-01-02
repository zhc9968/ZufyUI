#pragma once
// Expand a document through the same resource namespace used for images.
// Keep the read set (including absent candidates) for transactional watching.
#include "ZufyUI/services/Resources.h"
#include "ZufyUI/declarative/runtime/Json.h"

#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#include <utility>

namespace ZufyUI::decl::runtime_detail {

struct Modules {
    Path entry, base;
    Str logical;
    ResourceManager::Probes probes;
    std::map<Path, Str> fileDigests;
    std::map<Str, Str> digests, origins, imageSources;
    std::map<Str, std::size_t> originals;
    std::size_t units = 0, expandedUnits = 0;
    std::map<Str, Json> templates;
    std::uint64_t generation = 0;
    bool reload = false;

    ResourceData Open(ResourceManager& manager, const Str& key, ResourceKind kind, const Str& requester) {
        const auto limit = kind == ResourceKind::Image ? 8u << 20 : 4u << 20;
        if (kind != ResourceKind::Image && kind != ResourceKind::Entry)
            Require(key.ends_with(L".json"), L"Invalid module path " + key);
        auto resource = manager.Open({key, kind, logical, requester, base, reload}, limit, &probes, true);
        Require(!resource.bytes.empty(), L"Empty UI resource " + key);
        if (!resource.file.empty() && fileDigests.contains(resource.file)) return resource;
        const Str hash = Digest(resource.bytes);
        Require(!hash.empty(), L"Cannot hash " + key);
        const auto [it, added] = digests.emplace(resource.identity, hash);
        Require(added || it->second == hash, L"Inconsistent resource " + key);
        if (!resource.file.empty()) fileDigests[resource.file] = hash;
        return resource;
    }

    static void Overlay(Json& target, const Json& value) {
        if (value.kind != Json::Object || target.kind != Json::Object) {
            target = value;
            return;
        }
        for (const auto& [key, child] : value.members) Overlay(target.members[key], child);
    }

    Json Read(const ResourceData& file) {
        Require(originals.size() < 128, L"Too many modules");
        Require(!originals.contains(file.identity), L"Repeated or circular include " + file.identity);
        auto bytes = file.bytes;
        if (bytes.starts_with("\xef\xbb\xbf")) bytes.remove_prefix(3);
        const auto text = Utf8ToWide(bytes);
        units += text.size();
        Require(units <= 1048576u, L"Oversized UI " + file.name);
        originals[file.identity] = text.size();
        try { return Reader{ text }.Read(); }
        catch (const RuntimeFailure& error) { throw RuntimeFailure(file.identity + L" " + error.detail); }
    }

    static void AssignIds(Json& item, const Str& prefix, bool root, std::map<Str, Json>& patches) {
        Require(item.kind == Json::Object && !item.members.contains(L"include") &&
            !item.members.contains(L"component"), L"Expected inline component tree");
        Json id;
        id.kind = Json::String;
        id.text = root ? prefix : prefix + L"." + item.At(L"id").StringValue();
        Require(Name(id.text), L"Invalid component ID");
        item.members[L"id"] = std::move(id);
        auto apply = [&](Json& target, const Str& key) {
            auto it = patches.find(key);
            if (it == patches.end()) return;
            it->second.ObjectValue();
            for (auto reserved : { L"type", L"id", L"children", L"layers", L"component", L"include", L"template" }) {
                Require(!it->second.members.contains(reserved), L"Cannot override component structure");
            }
            Overlay(target, it->second);
            patches.erase(it);
        };
        const auto localId = item.At(L"id").StringValue();
        apply(item, localId);
        if (item.members.contains(L"layers")) {
            for (auto& layer : item.members.at(L"layers").items) {
                apply(layer, localId + L":" + layer.At(L"id").StringValue());
            }
        }
        if (item.members.contains(L"children")) {
            for (auto& child : item.members.at(L"children").items) AssignIds(child, prefix, false, patches);
        }
    }

    void Expand(ResourceManager& manager, Json& node, Str origin, int depth = 0) {
        Require(depth < 32, L"Module tree too deep");
        if (node.members.contains(L"include")) {
            node.Keys({ L"include" });
            auto key = node.At(L"include").StringValue();
            auto file = Open(manager, key, ResourceKind::Include, origin);
            node = Read(file);
            Expand(manager, node, file.name, depth + 1);
            return;
        }
        if (node.members.contains(L"component")) {
            node.Keys({ L"component", L"id", L"args", L"overrides" });
            auto file = Open(manager, node.At(L"component").StringValue(), ResourceKind::Component, origin);
            origin = file.name;
            const auto& path = file.identity;
            if (!templates.contains(path)) templates.emplace(path, Read(file));
            expandedUnits += originals.at(path);
            Require(expandedUnits <= 1048576u, L"Expanded components too large");
            Json base = templates.at(path);
            std::map<Str, Json> patches;
            if (node.members.contains(L"overrides")) patches = node.At(L"overrides").ObjectValue();
            AssignIds(base, node.At(L"id").StringValue(), true, patches);
            Require(patches.empty(), L"Unknown instance override");
            auto& local = base.members[L"tokenOverrides"];
            local.ObjectValue();
            if (node.members.contains(L"args")) {
                for (const auto& [key, value] : node.At(L"args").ObjectValue()) local.members[key] = value;
            }
            node = std::move(base);
        }
        if (node.members.contains(L"id")) origins[node.At(L"id").StringValue()] = origin;
        if (node.members.contains(L"children")) {
            for (auto& child : node.members.at(L"children").items) Expand(manager, child, origin, depth + 1);
        }
    }

    struct Tokens {
        std::size_t remaining = 1048576u;

        Json ResolveValue(const Json& value, const std::map<Str, Json>& scope, int depth = 0) {
            if (value.members.contains(L"$token")) {
                value.Keys({ L"$token" });
                const auto& key = value.At(L"$token").StringValue();
                Require(Name(key) && depth < 32 && scope.contains(key), L"Missing or cyclic token " + key);
                return ResolveValue(scope.at(key), scope, depth + 1);
            }
            Require(value.kind != Json::Object && value.kind != Json::Array, L"Expected scalar token");
            Require(value.text.size() <= remaining, L"Expanded tokens too large");
            remaining -= value.text.size();
            return value;
        }

        void Walk(Json& value, const std::map<Str, Json>& scope) {
            if (value.kind == Json::Object && value.members.contains(L"$token")) {
                value = ResolveValue(value, scope);
                return;
            }
            if (value.kind == Json::Object && value.members.contains(L"tokenOverrides") &&
                value.members.contains(L"type") && value.members.contains(L"id")) {
                auto local = scope;
                const auto changes = value.At(L"tokenOverrides").ObjectValue();
                for (const auto& [key, token] : changes) local[key] = token;
                for (const auto& [key, token] : changes) {
                    Require(Name(key), L"Invalid token name");
                    ResolveValue(token, local);
                }
                value.members.erase(L"tokenOverrides");
                Walk(value, local);
                return;
            }
            for (auto& child : value.items) Walk(child, scope);
            for (auto& [key, child] : value.members) {
                (void)key;
                Walk(child, scope);
            }
        }

        void Apply(Json& document) {
            std::map<Str, Json> scope;
            if (document.members.contains(L"tokens")) {
                scope = document.At(L"tokens").ObjectValue();
                document.members.erase(L"tokens");
            }
            if (document.members.contains(L"tokenThemes") || document.members.contains(L"tokenTheme")) {
                const auto& active = document.At(L"tokenTheme").StringValue();
                Require(Name(active), L"Invalid token theme");
                for (const auto& [key, value] : document.At(L"tokenThemes").At(active).ObjectValue()) {
                    scope[key] = value;
                }
                document.members.erase(L"tokenThemes");
                document.members.erase(L"tokenTheme");
            }
            for (const auto& [key, value] : scope) {
                Require(Name(key), L"Invalid token name");
                ResolveValue(value, scope);
            }
            Walk(document, scope);
        }
    };

    Json Load(ResourceManager& manager, const Path& path, bool isReload) {
        generation = manager.Revision();
        reload = isReload;
        Require(!path.empty(), L"Invalid UI entry path");
        entry = path;
        if (path.is_absolute()) {
            base = path.parent_path();
            logical = path.filename().wstring();
        } else {
            base = manager.Root();
            logical = path.generic_wstring();
        }
        auto main = Open(manager, logical, ResourceKind::Entry, {});
        auto document = Read(main);
        Require(document.members.contains(L"root"), L"Missing window root");
        if (document.members.contains(L"tokens") && document.At(L"tokens").kind == Json::String) {
            const auto& tokenPath = document.At(L"tokens").text;
            document.members.at(L"tokens") = Read(Open(manager, tokenPath, ResourceKind::Tokens, logical));
        }
        if (document.members.contains(L"materials") && document.At(L"materials").kind == Json::String) {
            const auto& materialPath = document.At(L"materials").text;
            document.members.at(L"materials") = Read(Open(manager, materialPath, ResourceKind::Materials, logical));
        }
        Require(!document.members.contains(L"images"),
            L"images require Draw layer support, which is not available in the official companion runtime");
        Expand(manager, document.members.at(L"root"), logical);
        Tokens{}.Apply(document);
        templates.clear();
        originals.clear();
        return document;
    }
};

} // namespace ZufyUI::decl::runtime_detail
