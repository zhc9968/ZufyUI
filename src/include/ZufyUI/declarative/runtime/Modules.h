#pragma once
// File-backed zufyui.ui.v1 modules: local includes, components/templates,
// tokens/token themes and external materials/token files. Paths are confined
// to the entry document directory and symlink/reparse points are rejected.

#include "ZufyUI/declarative/runtime/Json.h"

#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#include <utility>

namespace ZufyUI::decl::runtime_detail {

struct Modules {
    Path entry;
    std::map<Path, Str> originals;
    std::map<Str, Str> refs;
    std::size_t units = 0;
    std::size_t expandedUnits = 0;
    std::map<Path, Json> templates;
    // Local image files referenced by props.src. Their bytes participate in
    // the watcher snapshot so replacing an image reloads the document too.
    std::map<Path, std::string> assets;

    static void Overlay(Json& target, const Json& value) {
        if (value.kind != Json::Object || target.kind != Json::Object) {
            target = value;
            return;
        }
        for (const auto& [key, child] : value.members) Overlay(target.members[key], child);
    }

    static Path Resolve(const Path& base, const Str& key) {
        Require(!key.empty() && key.ends_with(L".json") && key.front() != L'/' &&
            key.find_first_of(L"\\:") == Str::npos, L"Invalid module path " + key);
        const Path relative(key);
        for (const auto& part : relative) {
            Require(part != L"." && part != L"..", L"Expected local module " + key);
        }
        Path path = base;
        for (const auto& part : relative) {
            path /= part;
            const auto flags = GetFileAttributesW(path.c_str());
            Require(flags != INVALID_FILE_ATTRIBUTES && !(flags & FILE_ATTRIBUTE_REPARSE_POINT),
                L"Missing or linked module " + key);
        }
        return path;
    }

    Json Read(const Path& path) {
        Require(originals.size() < 128 && !originals.contains(path),
            L"Repeated or circular include " + path.wstring());
        auto text = ReadTextFile(path, 4u * 1024u * 1024u);
        units += text.size();
        Require(units <= 1048576u, L"Missing or oversized UI " + path.wstring());
        originals[path] = text;
        try {
            return Reader{ text }.Read();
        } catch (const RuntimeFailure& error) {
            throw RuntimeFailure(path.wstring() + L" " + error.detail);
        }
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

    void Expand(Json& node, int depth = 0) {
        Require(depth < 32, L"Module tree too deep");
        if (node.members.contains(L"include")) {
            node.Keys({ L"include" });
            auto key = node.At(L"include").StringValue();
            node = Read(Resolve(entry.parent_path(), key));
            auto id = node.At(L"id").StringValue();
            Require(refs.emplace(id, key).second, L"Duplicate module ID " + id);
        }
        if (node.members.contains(L"component")) {
            node.Keys({ L"component", L"id", L"args", L"overrides" });
            const auto path = Resolve(entry.parent_path(), node.At(L"component").StringValue());
            if (!templates.contains(path)) templates.emplace(path, Read(path));
            expandedUnits += originals.at(path).size();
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
        if (node.members.contains(L"children")) {
            for (auto& child : node.members.at(L"children").items) Expand(child, depth + 1);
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

    Json Load(const Path& path) {
        // Pin all module and image lookups to the same directory, including
        // when LoadFile is passed just "main.json" with no directory part.
        std::error_code error;
        entry = std::filesystem::absolute(path, error).lexically_normal();
        Require(!error && !path.empty(), L"Invalid UI entry path " + path.wstring());
        auto document = Read(entry);
        Require(document.members.contains(L"root"), L"Missing window root");
        if (document.members.contains(L"tokens") && document.At(L"tokens").kind == Json::String) {
            const auto& tokenPath = document.At(L"tokens").text;
            document.members.at(L"tokens") = Read(Resolve(entry.parent_path(), tokenPath));
        }
        if (document.members.contains(L"materials") && document.At(L"materials").kind == Json::String) {
            const auto& materialPath = document.At(L"materials").text;
            document.members.at(L"materials") = Read(Resolve(entry.parent_path(), materialPath));
        }
        Require(!document.members.contains(L"images"),
            L"images require Draw layer support, which is not available in the official companion runtime");
        Expand(document.members.at(L"root"));
        Tokens{}.Apply(document);
        CollectAssets(document);
        return document;
    }

    static std::string ReadBinary(const Path& path, std::size_t limit) {
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        if (!input) return {};
        const auto end = input.tellg();
        if (end <= 0 || static_cast<std::size_t>(end) > limit) return {};
        std::string bytes(static_cast<std::size_t>(end), '\0');
        input.seekg(0);
        if (!input.read(bytes.data(), static_cast<std::streamsize>(bytes.size()))) return {};
        return bytes;
    }

    void CollectAssets(const Json& document) {
        std::function<void(const Json&)> walk = [&](const Json& value) {
            if (value.kind == Json::Object) {
                const auto found = value.members.find(L"src");
                if (found != value.members.end() && found->second.kind == Json::String) {
                    const Str& source = found->second.text;
                    if (!source.empty() && source.size() <= 4096 && !source.starts_with(L"data:image/") &&
                        source.front() != L'/' && source.find_first_of(L"\\:") == Str::npos) {
                        const Path relative(source);
                        bool safe = true;
                        for (const auto& part : relative) {
                            if (part == L"." || part == L"..") { safe = false; break; }
                        }
                        const Str extension = relative.extension().wstring();
                        if (safe && (extension == L".png" || extension == L".jpg" || extension == L".jpeg" ||
                            extension == L".bmp" || extension == L".gif" || extension == L".tif" || extension == L".tiff")) {
                            const Path resolved = (entry.parent_path() / relative).lexically_normal();
                            if (!assets.contains(resolved)) {
                                auto bytes = ReadBinary(resolved, 8u * 1024u * 1024u);
                                if (!bytes.empty()) assets.emplace(resolved, std::move(bytes));
                            }
                        }
                    }
                }
                for (const auto& [key, child] : value.members) {
                    (void)key;
                    walk(child);
                }
            } else if (value.kind == Json::Array) {
                for (const auto& child : value.items) walk(child);
            }
        };
        walk(document);
    }
};

} // namespace ZufyUI::decl::runtime_detail
