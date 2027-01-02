#pragma once
// Standalone, synchronous resource lookup. Confine each manager (including
// callbacks) to its owning thread. Immutable results may outlive the manager.
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ZufyUI {

enum class ResourcePolicy { FileOnly, EmbeddedOnly, FileFirst, EmbeddedFirst, MountOrder };
enum class ResourceKind { Entry, Include, Component, Tokens, Materials, Image, Binary };
struct ResourceRequest {
    std::wstring name;
    ResourceKind kind = ResourceKind::Binary;
    std::wstring entry, requester;
    std::filesystem::path baseDirectory;
    bool isReload = false;
};
struct ResourceError : std::runtime_error {
    std::wstring detail;
    explicit ResourceError(std::wstring text) : std::runtime_error("Resource lookup failed"), detail(std::move(text)) {}
};
struct ResourceData {
    std::shared_ptr<const void> owner;
    std::string_view bytes;
    std::wstring name, identity;
    std::filesystem::path file;
    static ResourceData Copy(std::string bytes) {
        auto storage = std::make_shared<const std::string>(std::move(bytes));
        return {storage, *storage};
    }
};
struct EmbeddedResource {
    const wchar_t* name;
    const unsigned char* data;
    std::size_t size;
};
struct ResolveResult {
    enum class Type { Pass, File, Bytes, Error } type = Type::Pass;
    std::filesystem::path path;
    ResourceData data;
    std::wstring error;
    static ResolveResult Pass() { return {}; }
    static ResolveResult File(std::filesystem::path path) { return {Type::File, std::move(path)}; }
    static ResolveResult Bytes(std::string bytes) { return {Type::Bytes, {}, ResourceData::Copy(std::move(bytes))}; }
    static ResolveResult Fail(std::wstring text) { return {Type::Error, {}, {}, std::move(text)}; }
};
struct ResourceStats {
    std::size_t cachedBytes = 0, budget = 0, cachedFiles = 0, memoryFiles = 0;
    std::uint64_t hits = 0, reads = 0, misses = 0, failures = 0;
};
struct ResourceFileStamp {
    std::uint64_t time = 0, size = 0;
    bool exists = false;
    bool operator==(const ResourceFileStamp&) const = default;
};

class ResourceManager {
public:
    using Path = std::filesystem::path;
    using Name = std::wstring;
    using Resolver = std::function<ResolveResult(const ResourceRequest&)>;
    // Missing probes matter too: creating a disk override changes resolution.
    struct Probe {
        Path root;
        ResourceFileStamp stamp;
        std::size_t limit;
        ResourceData pending; // released immediately after validating the read set
    };
    using Probes = std::map<Path, Probe>;
    using MountId = std::uint64_t;
    ResourceManager() = default;
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;
    void SetResourceRoot(const Path& path) { Mutable(); root_ = path.empty() ? Path{} : Absolute(path); Changed(); }
    bool HasLocations() const { return !root_.empty() || !mounts_.empty() || !injected_.empty(); }
    const Path& Root() const { return root_; }
    void SetRelativeToRequester(bool value) { Mutable(); local_ = value; Changed(); }
    void SetPolicy(ResourcePolicy policy) { Mutable(); policy_ = policy; Changed(); }
    // An exact name or a directory followed by /**. More specific rules win.
    void SetPolicy(Name key, ResourcePolicy policy) {
        Mutable();
        CheckName(key.ends_with(L"/**") ? key.substr(0, key.size()-3) : key);
        rules_[key] = policy;
        Changed();
    }
    void ClearPolicies() { Mutable(); rules_.clear(); Changed(); }
    void SetFileResolver(Resolver fn) { Mutable(); resolver_ = std::move(fn); Changed(); }
    void OnResourceMissing(Resolver fn) { Mutable(); missing_ = std::move(fn); Changed(); }
    void NotifyResourceChanged() { Mutable(); ClearCache(); Changed(); }
    void NotifyResourceChanged(const Name& key) { Mutable(); CheckName(key); Evict(key); Changed(); }
    std::uint64_t Revision() const noexcept { return revision_; }

    MountId MountDirectory(const Path& dir) { return MountDirectory(L"", dir); }
    MountId AddSearchPath(const Path& dir) { return MountDirectory(dir); }
    MountId MountDirectory(Name alias, const Path& dir) {
        Mutable();
        if (!alias.empty()) {
            CheckName(alias);
            if (!alias.starts_with(L"@") || alias.size() == 1 || alias.find(L'/') != Name::npos)
                throw ResourceError(L"Expected @alias");
        }
        mounts_.push_back({++id_, std::move(alias), Absolute(dir), {}});
        Changed();
        return id_;
    }
    // The generated table has static storage. For a DLL pass a module pin as owner.
    template<std::size_t N>
    MountId MountEmbedded(const EmbeddedResource (&entries)[N], std::shared_ptr<const void> owner = {}) {
        Mutable();
        Mount m{++id_};
        for (const auto& item : entries) {
            if (!item.name || !item.data) throw ResourceError(L"Invalid embedded entry");
            CheckName(item.name);
            ResourceData data{owner, {reinterpret_cast<const char*>(item.data), item.size}};
            if (!m.items.emplace(item.name, std::move(data)).second)
                throw ResourceError(L"Duplicate embedded entry " + Name(item.name));
        }
        mounts_.push_back(std::move(m));
        Changed();
        return id_;
    }
    bool Unmount(MountId id) {
        Mutable();
        const auto removed = std::erase_if(mounts_, [id](const Mount& m) { return m.id == id; });
        if (removed) NotifyResourceChanged();
        return removed != 0;
    }
    void PutBytes(const Name& key, std::string bytes) {
        Mutable(); CheckName(key);
        injected_[key] = ResourceData::Copy(std::move(bytes));
        Changed();
    }
    void PutText(const Name& key, std::string utf8) { PutBytes(key, std::move(utf8)); }
    void PutText(const Name& key, std::wstring_view text) {
        if (text.empty()) return PutBytes(key, {});
        if (text.size() > INT_MAX) throw ResourceError(L"Oversized text");
        const int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
            static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
        if (!n) throw ResourceError(L"Invalid UTF-16");
        std::string bytes(n, '\0');
        if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
            static_cast<int>(text.size()), bytes.data(), n, nullptr, nullptr)) throw ResourceError(L"Invalid UTF-16");
        PutBytes(key, std::move(bytes));
    }
    void MountMemory(const Name& key, std::string_view bytes, std::shared_ptr<const void> owner) {
        Mutable(); CheckName(key);
        if (!owner) throw ResourceError(L"External memory requires an owner");
        injected_[key] = {std::move(owner), bytes};
        Changed();
    }
    bool Remove(const Name& key) {
        Mutable();
        if (!injected_.erase(key)) return false;
        Changed(); return true;
    }
    void SetCacheBudget(std::size_t bytes) { stats_.budget = bytes; TrimCache(); }
    void TrimCache() {
        while (!cache_.empty() && stats_.cachedBytes > stats_.budget) {
            auto it = std::min_element(cache_.begin(), cache_.end(),
                [](const auto& a, const auto& b) { return a.second.use < b.second.use; });
            stats_.cachedBytes -= it->second.data.bytes.size();
            cache_.erase(it);
        }
    }
    void ClearCache() { cache_.clear(); stats_.cachedBytes = 0; }
    void Evict(const Name& key) {
        std::erase_if(cache_, [&](const auto& pair) {
            if (pair.second.data.name != key) return false;
            stats_.cachedBytes -= pair.second.data.bytes.size();
            return true;
        });
    }
    ResourceStats GetStats() const {
        ResourceStats s = stats_;
        s.cachedFiles = cache_.size();
        s.memoryFiles = injected_.size();
        for (const auto& m : mounts_) s.memoryFiles += m.items.size();
        return s;
    }
    void Preload(const Name& key) { (void)Open(key); }
    ResourceData Open(const Name& key) { return Open(ResourceRequest{key}); }
    ResourceData Open(const ResourceRequest& req, std::size_t limit = 64u << 20,
        Probes* probes = nullptr, bool fresh = false) {
        Mutable();
        struct Guard { bool& flag; ~Guard() { flag = false; } } guard{busy_};
        busy_ = true;
        try {
            CheckName(req.name);
            if (!req.requester.empty()) CheckName(req.requester);
            return Find(req, limit, probes, fresh);
        } catch (const ResourceError& error) {
            ++stats_.failures;
            throw ResourceError(error.detail + L"\nRequested " + req.name + L" from " + req.requester);
        } catch (...) {
            ++stats_.failures;
            throw ResourceError(L"Resource callback or I/O failed for " + req.name + L" from " + req.requester);
        }
    }
    static void CheckName(const Name& name) {
        if (name.empty() || name.size() > 4096 || name.find_first_of(L"\\:*?\"<>|") != Name::npos ||
            std::any_of(name.begin(), name.end(), [](wchar_t c) { return c < 32; }))
            throw ResourceError(L"Invalid resource name " + name);
        for (std::size_t i = 0;;) {
            auto end = name.find(L'/', i);
            auto part = name.substr(i, end-i);
            if (part.empty() || part.back() == L'.' || part.back() == L' ')
                throw ResourceError(L"Invalid resource segment " + name);
            auto stem = part.substr(0, part.find(L'.'));
            for (auto& c : stem) if (c >= 'a' && c <= 'z') c -= 32;
            if (stem == L"CON" || stem == L"PRN" || stem == L"AUX" || stem == L"NUL" ||
                (stem.size() == 4 && (stem.starts_with(L"COM") || stem.starts_with(L"LPT")) &&
                    stem[3] >= '0' && stem[3] <= '9')) throw ResourceError(L"Device name " + name);
            if (end == Name::npos) break;
            i = end+1;
        }
    }
    static ResourceFileStamp Inspect(const Path& root, const Path& file) {
        Path part = root;
        if (root.empty() || !root.is_absolute()) throw ResourceError(L"Missing resource root");
        const Path relative = file.lexically_relative(root);
        CheckName(relative.generic_wstring());
        for (const auto& segment : relative) {
            part /= segment;
            const auto attr = GetFileAttributesW(part.c_str());
            if (attr == INVALID_FILE_ATTRIBUTES) {
                const DWORD code = GetLastError();
                if (code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND) return {};
                throw ResourceError(L"Cannot access " + part.wstring() + L" (Win32 " + std::to_wstring(code) + L")");
            }
            if (attr & FILE_ATTRIBUTE_REPARSE_POINT) throw ResourceError(L"Linked resource " + part.wstring());
        }
        WIN32_FILE_ATTRIBUTE_DATA info{};
        if (!GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &info) ||
            (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) throw ResourceError(L"Invalid file " + file.wstring());
        return {(std::uint64_t(info.ftLastWriteTime.dwHighDateTime) << 32) | info.ftLastWriteTime.dwLowDateTime,
            (std::uint64_t(info.nFileSizeHigh) << 32) | info.nFileSizeLow, true};
    }
    static ResourceData Read(const Path& path, ResourceFileStamp stamp, std::size_t limit) {
        if (!stamp.exists || stamp.size > limit) throw ResourceError(L"Missing or oversized file " + path.wstring());
        std::ifstream stream(path, std::ios::binary);
        std::string bytes(static_cast<std::size_t>(stamp.size), '\0');
        if (!stream.read(bytes.data(), static_cast<std::streamsize>(bytes.size())) ||
            stream.peek() != std::ifstream::traits_type::eof()) throw ResourceError(L"Cannot read " + path.wstring());
        auto data = ResourceData::Copy(std::move(bytes));
        data.file = path;
        return data;
    }
private:
    struct Mount {
        MountId id;
        Name alias;
        Path dir;
        std::map<Name, ResourceData> items;
    };
    struct Cached { ResourceData data; ResourceFileStamp stamp; std::uint64_t use; };
    static Path Absolute(const Path& path) {
        if (path.empty()) throw ResourceError(L"Empty resource path");
        return std::filesystem::absolute(path).lexically_normal();
    }
    void Mutable() const { if (busy_) throw ResourceError(L"Reentrant resource lookup or mutation"); }
    void Changed() { ++revision_; }
    ResourcePolicy Policy(const Name& name) const {
        if (auto exact = rules_.find(name); exact != rules_.end()) return exact->second;
        auto result = policy_;
        std::size_t best = 0;
        for (const auto& [key, val] : rules_) {
            if (key.ends_with(L"/**") && key.size() > best && name.starts_with(key.substr(0, key.size()-2))) {
                result = val; best = key.size();
            }
        }
        return result;
    }
    ResourceData Find(const ResourceRequest& req, std::size_t limit, Probes* probes, bool fresh) {
        using P = ResourcePolicy;
        using Result = std::optional<ResourceData>;
        Name tried;
        auto finish = [&](ResourceData data, const Name& key, Name identity) {
            if (data.bytes.size() > limit) throw ResourceError(L"Oversized resource " + key);
            data.name = key;
            data.identity = std::move(identity);
            return data;
        };
        auto disk = [&](const Path& base, const Path& path, const Name& key) -> Result {
            if (probes) {
                auto known = probes->find(path);
                if (known != probes->end() && known->second.pending.owner) {
                    auto data = known->second.pending;
                    if (data.bytes.size() > limit) throw ResourceError(L"Oversized file " + path.wstring());
                    data.name = key;
                    return data;
                }
            }
            auto stamp = Inspect(base, path);
            if (probes) (*probes)[path] = {base, stamp, limit};
            if (!stamp.exists) { tried += L"\n  " + path.wstring(); return {}; }
            if (stamp.size > limit) throw ResourceError(L"Oversized file " + path.wstring());
            auto hit = cache_.find(path);
            if (hit != cache_.end()) {
                if (!fresh && hit->second.stamp == stamp) {
                    ++stats_.hits; hit->second.use = ++clock_;
                    auto data = hit->second.data;
                    data.name = key;
                    return data;
                }
                stats_.cachedBytes -= hit->second.data.bytes.size();
                cache_.erase(hit);
            }
            ++stats_.reads;
            auto data = finish(Read(path, stamp, limit), key, L"file:" + path.wstring());
            if (probes) probes->at(path).pending = data;
            if (stats_.budget && stamp.size && stamp.size <= stats_.budget) {
                cache_.emplace(path, Cached{data, stamp, ++clock_});
                stats_.cachedBytes += data.bytes.size();
                TrimCache();
            }
            return data;
        };
        auto callback = [&](const Resolver& fn, const Name& key) -> Result {
            if (!fn) return {};
            auto result = fn(req);
            using T = ResolveResult::Type;
            if (result.type == T::Error) throw ResourceError(result.error);
            if (result.type == T::Pass) return {};
            const auto policy = Policy(key);
            if (result.type == T::File) {
                if (policy == P::EmbeddedOnly) return {};
                auto file = Absolute(result.path);
                return disk(file.parent_path(), file, key);
            }
            if (policy == P::FileOnly) return {};
            return finish(std::move(result.data), key, L"custom:" + req.requester + L":" + key);
        };
        std::vector<Name> keys;
        auto relative = [&](const Name& from) {
            const auto slash = from.rfind(L'/');
            if (slash != Name::npos) {
                auto k = from.substr(0, slash+1) + req.name;
                CheckName(k);
                if (keys.empty() || keys.back() != k) keys.push_back(std::move(k));
            }
        };
        if (req.kind != ResourceKind::Entry && req.name.front() != L'@') {
            if (local_) relative(req.requester);
            if (keys.empty() || keys.front().front() != L'@') relative(req.entry);
        }
        // A path inside an explicit alias must not leak to an unrelated
        // directory when the named mount is incomplete.
        if (keys.empty() || keys.front().front() != L'@') keys.push_back(req.name);
        if (auto custom = callback(resolver_, keys.front())) return *custom;
        for (const auto& key : keys) {
            const auto policy = Policy(key);
            const auto sep = key.find(L'/');
            Name alias;
            if (key.front() == L'@') {
                if (sep == Name::npos) throw ResourceError(L"Alias requires a path");
                alias = key.substr(0, sep);
            }
            const auto rel = alias.empty() ? key : key.substr(sep+1);
            auto lookup = [&](bool files, bool memory) -> Result {
                if (memory) {
                    if (auto i = injected_.find(key); i != injected_.end())
                        return finish(i->second, key, L"memory:" + key);
                }
                if (files && alias.empty()) {
                    const auto& base = req.baseDirectory.empty() ? root_ : req.baseDirectory;
                    if (!base.empty()) if (auto found = disk(base, base / rel, key)) return found;
                }
                for (const auto& m : mounts_) {
                    if (files && !m.dir.empty() && m.alias == alias) {
                        if (auto found = disk(m.dir, m.dir / rel, key)) return found;
                    } else if (memory && m.dir.empty()) {
                        if (auto i = m.items.find(key); i != m.items.end())
                            return finish(i->second, key, L"pack:" + std::to_wstring(m.id) + L":" + key);
                    }
                }
                return {};
            };
            if (policy == P::MountOrder) {
                if (auto data = lookup(true, true)) return *data;
            } else {
                const bool files = policy == P::FileFirst || policy == P::FileOnly;
                if (auto data = lookup(files, !files)) return *data;
                if (policy == P::FileFirst || policy == P::EmbeddedFirst)
                    if (auto data = lookup(!files, files)) return *data;
            }
        }
        ++stats_.misses;
        if (auto custom = callback(missing_, keys.front())) return *custom;
        throw ResourceError(L"Missing resource " + req.name + tried);
    }
    Path root_;
    std::vector<Mount> mounts_;
    std::map<Name, ResourceData> injected_;
    std::map<Name, ResourcePolicy> rules_;
    std::map<Path, Cached> cache_;
    ResourceStats stats_;
    std::uint64_t revision_ = 1, clock_ = 0, id_ = 0;
    ResourcePolicy policy_ = ResourcePolicy::FileFirst;
    Resolver resolver_, missing_;
    bool busy_ = false, local_ = false;
};

} // namespace ZufyUI
