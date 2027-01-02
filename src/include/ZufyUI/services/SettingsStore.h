#pragma once
// ============================================================================
// ZufyUI/services/SettingsStore.h -- explicit, header-only settings storage
// ----------------------------------------------------------------------------
// 低耦合设置存储：类型化内存值、确定性 JSON、可注入后端、文件原子替换、
// 备份回退与 schema 迁移。窗口/主题/页辅助只生成或读取普通数据结构，不会
// 修改 HWND、ThemeManager 或任何应用页面状态。
// ============================================================================

#include <atomic>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace ZufyUI {

namespace settings_detail {
inline constexpr std::size_t MaxDocumentBytes = 16u * 1024u * 1024u;

inline bool IsValidUtf8(std::string_view text) noexcept {
    const auto* bytes = reinterpret_cast<const unsigned char*>(text.data());
    std::size_t i = 0;
    while (i < text.size()) {
        const unsigned char lead = bytes[i++];
        if (lead <= 0x7Fu) continue;
        std::size_t tail = 0;
        unsigned int codePoint = 0;
        if (lead >= 0xC2u && lead <= 0xDFu) {
            tail = 1;
            codePoint = lead & 0x1Fu;
        } else if (lead >= 0xE0u && lead <= 0xEFu) {
            tail = 2;
            codePoint = lead & 0x0Fu;
        } else if (lead >= 0xF0u && lead <= 0xF4u) {
            tail = 3;
            codePoint = lead & 0x07u;
        } else {
            return false;
        }
        if (i + tail > text.size()) return false;
        for (std::size_t j = 0; j < tail; ++j) {
            const unsigned char next = bytes[i++];
            if ((next & 0xC0u) != 0x80u) return false;
            codePoint = (codePoint << 6) | (next & 0x3Fu);
        }
        if (tail == 2 && (codePoint < 0x800u ||
            (codePoint >= 0xD800u && codePoint <= 0xDFFFu))) return false;
        if (tail == 3 && (codePoint < 0x10000u || codePoint > 0x10FFFFu)) return false;
    }
    return true;
}
} // namespace settings_detail

// ----------------------------------------------------------------------------
// SettingsBackend：可注入的原始字节存储。SettingsStore 负责 JSON 校验、
// 迁移与备份策略；后端只负责持久化和原子替换。
// ----------------------------------------------------------------------------
class SettingsBackend {
public:
    virtual ~SettingsBackend() = default;
    virtual std::optional<std::string> ReadPrimary() = 0;
    virtual std::optional<std::string> ReadBackup() = 0;
    virtual bool WritePrimary(std::string_view bytes) = 0;
    virtual bool WriteBackup(std::string_view bytes) = 0;
    // 隔离损坏的主文件是尽力而为；即使后端不支持，也不影响从备份回退。
    virtual bool QuarantinePrimary(std::string_view) { return false; }
};

// 纯内存后端：可用于单元测试、预览配置，或由应用自行保存到其他介质。
class MemorySettingsBackend final : public SettingsBackend {
public:
    std::optional<std::string> ReadPrimary() override { return primary_; }
    std::optional<std::string> ReadBackup() override { return backup_; }

    bool WritePrimary(std::string_view bytes) override {
        if (bytes.size() > settings_detail::MaxDocumentBytes) return false;
        primary_ = std::string(bytes);
        return true;
    }

    bool WriteBackup(std::string_view bytes) override {
        if (bytes.size() > settings_detail::MaxDocumentBytes) return false;
        backup_ = std::string(bytes);
        return true;
    }

    bool QuarantinePrimary(std::string_view bytes) override {
        if (bytes.size() > settings_detail::MaxDocumentBytes) return false;
        corrupt_ = std::string(bytes);
        return true;
    }

    const std::optional<std::string>& PrimaryJson() const noexcept { return primary_; }
    const std::optional<std::string>& BackupJson() const noexcept { return backup_; }
    const std::optional<std::string>& QuarantinedJson() const noexcept { return corrupt_; }

private:
    std::optional<std::string> primary_;
    std::optional<std::string> backup_;
    std::optional<std::string> corrupt_;
};

// Windows 文件后端：主文件、<path>.bak、<path>.corrupt 位于同一目录。
// 每次写入都先写同目录唯一临时文件，FlushFileBuffers 后用 MoveFileExW
// 原子替换；任何失败都会删除临时文件并保留原目标文件。
class FileSettingsBackend final : public SettingsBackend {
public:
    explicit FileSettingsBackend(std::filesystem::path path)
        : path_(std::move(path)) {
        const std::wstring native = path_.wstring();
        backupPath_ = std::filesystem::path(native + L".bak");
        corruptPath_ = std::filesystem::path(native + L".corrupt");
    }

    std::optional<std::string> ReadPrimary() override { return ReadFile(path_); }
    std::optional<std::string> ReadBackup() override { return ReadFile(backupPath_); }
    bool WritePrimary(std::string_view bytes) override { return WriteAtomic(path_, bytes); }
    bool WriteBackup(std::string_view bytes) override { return WriteAtomic(backupPath_, bytes); }
    bool QuarantinePrimary(std::string_view bytes) override {
        return WriteAtomic(corruptPath_, bytes);
    }

    const std::filesystem::path& PrimaryPath() const noexcept { return path_; }
    const std::filesystem::path& BackupPath() const noexcept { return backupPath_; }
    const std::filesystem::path& QuarantinePath() const noexcept { return corruptPath_; }

private:
    static std::optional<std::string> ReadFile(const std::filesystem::path& path) {
#ifdef _WIN32
        HANDLE file = CreateFileW(path.c_str(), GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (file == INVALID_HANDLE_VALUE) return std::nullopt;
        LARGE_INTEGER size{};
        if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 ||
            static_cast<unsigned long long>(size.QuadPart) >
                static_cast<unsigned long long>(settings_detail::MaxDocumentBytes)) {
            CloseHandle(file);
            return std::nullopt;
        }
        std::string result(static_cast<std::size_t>(size.QuadPart), '\0');
        std::size_t offset = 0;
        while (offset < result.size()) {
            const std::size_t remaining = result.size() - offset;
            const DWORD chunk = static_cast<DWORD>(remaining > 0x7FFFFFFFu
                ? 0x7FFFFFFFu : remaining);
            DWORD read = 0;
            if (!::ReadFile(file, result.data() + offset, chunk, &read, nullptr) ||
                read == 0) {
                CloseHandle(file);
                return std::nullopt;
            }
            offset += static_cast<std::size_t>(read);
        }
        CloseHandle(file);
        return result;
#else
        (void)path;
        return std::nullopt;
#endif
    }

    static bool WriteAtomic(const std::filesystem::path& path, std::string_view bytes) {
#ifdef _WIN32
        if (path.empty() || path.filename().empty() ||
            bytes.size() > settings_detail::MaxDocumentBytes) return false;
        const std::filesystem::path parent = path.parent_path();
        if (!parent.empty()) {
            std::error_code ec;
            std::filesystem::create_directories(parent, ec);
            if (ec) return false;
        }

        static std::atomic<std::uint64_t> sequence{0};
        const unsigned long pid = GetCurrentProcessId();
        std::filesystem::path temporary;
        HANDLE file = INVALID_HANDLE_VALUE;
        for (int attempt = 0; attempt < 64 && file == INVALID_HANDLE_VALUE; ++attempt) {
            const std::uint64_t id =
                sequence.fetch_add(1, std::memory_order_relaxed);
            const std::wstring name = path.filename().wstring() + L"." +
                std::to_wstring(pid) + L"." + std::to_wstring(id) + L".tmp";
            temporary = parent / name;
            file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr,
                CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file == INVALID_HANDLE_VALUE &&
                GetLastError() != ERROR_FILE_EXISTS && GetLastError() != ERROR_ALREADY_EXISTS) {
                return false;
            }
        }
        if (file == INVALID_HANDLE_VALUE) return false;

        bool ok = true;
        std::size_t offset = 0;
        while (ok && offset < bytes.size()) {
            const std::size_t remaining = bytes.size() - offset;
            const DWORD chunk = static_cast<DWORD>(remaining > 0x7FFFFFFFu
                ? 0x7FFFFFFFu : remaining);
            DWORD written = 0;
            ok = WriteFile(file, bytes.data() + offset, chunk, &written, nullptr) != FALSE &&
                written > 0;
            if (ok) offset += static_cast<std::size_t>(written);
        }
        if (ok) ok = FlushFileBuffers(file) != FALSE;
        if (!CloseHandle(file)) ok = false;
        if (ok) {
            ok = MoveFileExW(temporary.c_str(), path.c_str(),
                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
        }
        if (!ok) DeleteFileW(temporary.c_str());
        return ok;
#else
        (void)path;
        (void)bytes;
        return false;
#endif
    }

    std::filesystem::path path_;
    std::filesystem::path backupPath_;
    std::filesystem::path corruptPath_;
};

class SettingsStore;

// 类型化值集合。整数统一为 int64_t，浮点统一为 double；不进行隐式
// 跨类型转换，因此整数键不会被 GetDouble 误读，反之亦然。
class SettingsValues {
public:
    bool SetString(std::string_view key, std::string_view value) {
        if (!ValidKey(key) || !settings_detail::IsValidUtf8(value)) return false;
        entries_.insert_or_assign(std::string(key),
            Storage(std::string(value)));
        return true;
    }

    bool SetInt(std::string_view key, std::int64_t value) {
        if (!ValidKey(key)) return false;
        entries_.insert_or_assign(std::string(key), Storage(value));
        return true;
    }

    bool SetDouble(std::string_view key, double value) {
        if (!ValidKey(key) || !std::isfinite(value)) return false;
        entries_.insert_or_assign(std::string(key), Storage(value));
        return true;
    }

    bool SetBool(std::string_view key, bool value) {
        if (!ValidKey(key)) return false;
        entries_.insert_or_assign(std::string(key), Storage(value));
        return true;
    }

    std::optional<std::string> GetString(std::string_view key) const {
        const auto* value = Find<std::string>(key);
        return value ? std::optional<std::string>(*value) : std::nullopt;
    }

    std::optional<std::int64_t> GetInt(std::string_view key) const {
        const auto* value = Find<std::int64_t>(key);
        return value ? std::optional<std::int64_t>(*value) : std::nullopt;
    }

    std::optional<double> GetDouble(std::string_view key) const {
        const auto* value = Find<double>(key);
        return value ? std::optional<double>(*value) : std::nullopt;
    }

    std::optional<bool> GetBool(std::string_view key) const {
        const auto* value = Find<bool>(key);
        return value ? std::optional<bool>(*value) : std::nullopt;
    }

    bool Contains(std::string_view key) const { return entries_.find(key) != entries_.end(); }
    std::size_t Size() const noexcept { return entries_.size(); }
    bool Empty() const noexcept { return entries_.empty(); }

    bool Remove(std::string_view key) {
        return entries_.erase(std::string(key)) != 0;
    }

    std::size_t Clear() noexcept {
        const std::size_t count = entries_.size();
        entries_.clear();
        return count;
    }

    std::vector<std::string> Keys() const {
        std::vector<std::string> keys;
        keys.reserve(entries_.size());
        for (const auto& entry : entries_) keys.push_back(entry.first);
        return keys;
    }

private:
    friend class SettingsStore;
    using Storage = std::variant<std::string, std::int64_t, double, bool>;

    static bool ValidKey(std::string_view key) noexcept {
        return !key.empty() && settings_detail::IsValidUtf8(key);
    }

    template <class T>
    const T* Find(std::string_view key) const {
        const auto it = entries_.find(key);
        if (it == entries_.end()) return nullptr;
        return std::get_if<T>(&it->second);
    }

    std::map<std::string, Storage, std::less<>> entries_;
};

// ----------------------------------------------------------------------------
// SettingsStore：显式加载/保存的强类型设置仓库。除 Load 外，所有 get/set/
// remove/clear 只操作内存；只有 Save 才会持久化。实例不承诺线程安全。
// ----------------------------------------------------------------------------
class SettingsStore {
public:
    using Migration = std::function<bool(std::int64_t fromVersion,
        std::int64_t toVersion, SettingsValues& values)>;

    enum class LayoutTheme { System, Light, Dark };

    struct WindowPlacement {
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
        bool maximized = false;

        bool operator==(const WindowPlacement&) const noexcept = default;
    };

    struct LayoutState {
        std::optional<WindowPlacement> window;
        std::optional<LayoutTheme> theme;
        std::optional<int> selectedPage;

        bool operator==(const LayoutState&) const noexcept = default;
    };

    static constexpr std::size_t MaxDocumentBytes =
        settings_detail::MaxDocumentBytes;

    explicit SettingsStore(SettingsBackend& backend,
        std::int64_t schemaVersion = 1, Migration migration = {})
        : backend_(backend),
          schemaVersion_(schemaVersion > 0 ? schemaVersion : 1),
          migration_(std::move(migration)) {}

    SettingsStore(const SettingsStore&) = delete;
    SettingsStore& operator=(const SettingsStore&) = delete;

    // ---- typed access ------------------------------------------------------
    std::optional<std::string> GetString(std::string_view key) const {
        return values_.GetString(key);
    }

    std::string GetString(std::string_view key, std::string fallback) const {
        auto value = values_.GetString(key);
        return value ? std::move(*value) : std::move(fallback);
    }

    std::optional<std::int64_t> GetInt(std::string_view key) const {
        return values_.GetInt(key);
    }

    std::int64_t GetInt(std::string_view key, std::int64_t fallback) const {
        auto value = values_.GetInt(key);
        return value ? *value : fallback;
    }

    std::optional<double> GetDouble(std::string_view key) const {
        return values_.GetDouble(key);
    }

    double GetDouble(std::string_view key, double fallback) const {
        auto value = values_.GetDouble(key);
        return value ? *value : fallback;
    }

    std::optional<bool> GetBool(std::string_view key) const {
        return values_.GetBool(key);
    }

    bool GetBool(std::string_view key, bool fallback) const {
        auto value = values_.GetBool(key);
        return value ? *value : fallback;
    }

    template <class T>
    std::optional<std::remove_cv_t<T>> Get(std::string_view key) const {
        using U = std::remove_cv_t<T>;
        if constexpr (std::is_same_v<U, std::string>) {
            return GetString(key);
        } else if constexpr (std::is_same_v<U, std::int64_t>) {
            return GetInt(key);
        } else if constexpr (std::is_same_v<U, int>) {
            const auto value = GetInt(key);
            if (!value || *value < (std::numeric_limits<int>::min)() ||
                *value > (std::numeric_limits<int>::max)()) return std::nullopt;
            return static_cast<int>(*value);
        } else if constexpr (std::is_same_v<U, double>) {
            return GetDouble(key);
        } else if constexpr (std::is_same_v<U, bool>) {
            return GetBool(key);
        } else {
            static_assert(AlwaysFalse<U>::value,
                "SettingsStore::Get supports string, int, int64_t, double or bool");
            return std::nullopt;
        }
    }

    template <class T>
    T Get(std::string_view key, T fallback) const {
        auto value = Get<T>(key);
        return value ? std::move(*value) : std::move(fallback);
    }

    bool SetString(std::string_view key, std::string_view value) {
        const auto previous = values_.GetString(key);
        if (!values_.SetString(key, value)) return false;
        if (!previous || std::string_view(*previous) != value) ++revision_;
        return true;
    }

    bool SetInt(std::string_view key, std::int64_t value) {
        const auto previous = values_.GetInt(key);
        if (!values_.SetInt(key, value)) return false;
        if (!previous || *previous != value) ++revision_;
        return true;
    }

    bool SetDouble(std::string_view key, double value) {
        const auto previous = values_.GetDouble(key);
        if (!values_.SetDouble(key, value)) return false;
        if (!previous || *previous != value) ++revision_;
        return true;
    }

    bool SetBool(std::string_view key, bool value) {
        const auto previous = values_.GetBool(key);
        if (!values_.SetBool(key, value)) return false;
        if (!previous || *previous != value) ++revision_;
        return true;
    }

    template <class T>
    bool Set(std::string_view key, T&& value) {
        using U = std::remove_cvref_t<T>;
        if constexpr (std::is_same_v<U, bool>) {
            return SetBool(key, value);
        } else if constexpr (std::is_same_v<U, std::string>) {
            return SetString(key, value);
        } else if constexpr (std::is_same_v<U, std::string_view>) {
            return SetString(key, value);
        } else if constexpr (std::is_convertible_v<T, std::string_view>) {
            if constexpr (std::is_pointer_v<std::decay_t<T>>) {
                if (value == nullptr) return false;
            }
            return SetString(key, std::string_view(value));
        } else if constexpr (std::is_integral_v<U>) {
            if constexpr (std::is_unsigned_v<U>) {
                if constexpr (sizeof(U) >= sizeof(std::int64_t)) {
                    if (static_cast<unsigned long long>(value) >
                        static_cast<unsigned long long>(
                            (std::numeric_limits<std::int64_t>::max)())) return false;
                }
            }
            return SetInt(key, static_cast<std::int64_t>(value));
        } else if constexpr (std::is_floating_point_v<U>) {
            return SetDouble(key, static_cast<double>(value));
        } else {
            static_assert(AlwaysFalse<U>::value,
                "SettingsStore::Set supports string, integer, floating point or bool");
            return false;
        }
    }

    bool Remove(std::string_view key) {
        if (!values_.Remove(key)) return false;
        ++revision_;
        return true;
    }

    std::size_t Clear() noexcept {
        const std::size_t removed = values_.Clear();
        if (removed != 0) ++revision_;
        return removed;
    }

    bool Contains(std::string_view key) const { return values_.Contains(key); }
    std::size_t Size() const noexcept { return values_.Size(); }
    bool Empty() const noexcept { return values_.Empty(); }
    std::vector<std::string> Keys() const { return values_.Keys(); }

    std::uint64_t Revision() const noexcept { return revision_; }
    std::int64_t SchemaVersion() const noexcept { return schemaVersion_; }
    bool WasRecovered() const noexcept { return recovered_; }
    bool WasMigrated() const noexcept { return migrated_; }
    const SettingsValues& Snapshot() const noexcept { return values_; }

    // 与键顺序、平台 locale 无关的确定性 JSON：schemaVersion 固定在前，
    // values 按 UTF-8 字节序排序；double 始终带小数点或指数。
    std::string ExportJson() const { return EncodeDocument(schemaVersion_, values_); }

    // 从主文件加载；主文件结构损坏时隔离并回退 .bak。未来版本或迁移失败
    // 会直接失败且不修改内存。成功后 revision 恰好递增一次。
    bool Load() {
        const auto primary = backend_.ReadPrimary();
        if (primary) {
            auto parsed = ParseDocument(*primary);
            if (parsed.status == ParseStatus::Ok) {
                if (parsed.document.schemaVersion > schemaVersion_) return false;
                bool migratedNow = false;
                if (!Migrate(parsed.document, migratedNow)) return false;
                Commit(std::move(parsed.document.values), false, migratedNow);
                return true;
            }
            backend_.QuarantinePrimary(*primary);
        }

        const auto backup = backend_.ReadBackup();
        if (!backup) return false;
        auto parsed = ParseDocument(*backup);
        if (parsed.status != ParseStatus::Ok ||
            parsed.document.schemaVersion > schemaVersion_) return false;
        bool migratedNow = false;
        if (!Migrate(parsed.document, migratedNow)) return false;
        Commit(std::move(parsed.document.values), true, migratedNow);
        return true;
    }

    // 保存前先把上一份结构有效的主文件原子轮换为 .bak。若主文件损坏，
    // 隔离它并保留原 .bak，直到新主文件写入成功。保存不改变 revision。
    bool Save() {
        const std::string document = ExportJson();
        if (document.empty() || document.size() > MaxDocumentBytes) return false;

        const auto existing = backend_.ReadPrimary();
        if (existing) {
            auto parsed = ParseDocument(*existing);
            if (parsed.status == ParseStatus::Ok) {
                if (parsed.document.schemaVersion > schemaVersion_) return false;
                if (!protectBackup_ && !backend_.WriteBackup(*existing)) return false;
            } else {
                backend_.QuarantinePrimary(*existing);
            }
        }
        if (!backend_.WritePrimary(document)) return false;
        protectBackup_ = false;
        return true;
    }

    // ---- optional layout snapshot helpers ---------------------------------
    // 仅把调用方给出的普通数据写入设置；width/height 必须为正，页号非负。
    // 缺失的可选项会清除对应旧键。此函数不读取或修改任何窗口/主题对象。
    bool CaptureLayout(const LayoutState& state) {
        if (state.window &&
            (state.window->width <= 0 || state.window->height <= 0)) return false;
        if (state.selectedPage && *state.selectedPage < 0) return false;
        if (state.theme && !ValidTheme(*state.theme)) return false;

        if (state.window) {
            if (!SetInt(kWindowX, state.window->x) ||
                !SetInt(kWindowY, state.window->y) ||
                !SetInt(kWindowWidth, state.window->width) ||
                !SetInt(kWindowHeight, state.window->height) ||
                !SetBool(kWindowMaximized, state.window->maximized)) return false;
        } else {
            Remove(kWindowX);
            Remove(kWindowY);
            Remove(kWindowWidth);
            Remove(kWindowHeight);
            Remove(kWindowMaximized);
        }

        if (state.theme) {
            if (!SetString(kLayoutTheme, ThemeName(*state.theme))) return false;
        } else {
            Remove(kLayoutTheme);
        }

        if (state.selectedPage) {
            if (!SetInt(kLayoutPage, *state.selectedPage)) return false;
        } else {
            Remove(kLayoutPage);
        }
        return true;
    }

    // 只读取设置并返回普通数据；调用方决定何时、如何应用到应用状态。
    // 任一布局键缺失、类型不符或越界时，仅忽略该子项。
    std::optional<LayoutState> RestoreLayout() const {
        LayoutState state;
        bool any = false;

        const auto x = GetInt(kWindowX);
        const auto y = GetInt(kWindowY);
        const auto width = GetInt(kWindowWidth);
        const auto height = GetInt(kWindowHeight);
        const auto maximized = GetBool(kWindowMaximized);
        if (x && y && width && height && maximized && *width > 0 && *height > 0) {
            const auto nx = ToInt(*x);
            const auto ny = ToInt(*y);
            const auto nw = ToInt(*width);
            const auto nh = ToInt(*height);
            if (nx && ny && nw && nh) {
                state.window = WindowPlacement{*nx, *ny, *nw, *nh, *maximized};
                any = true;
            }
        }

        if (const auto theme = GetString(kLayoutTheme)) {
            if (const auto parsed = ParseTheme(*theme)) {
                state.theme = *parsed;
                any = true;
            }
        }

        if (const auto page = GetInt(kLayoutPage)) {
            if (const auto parsed = ToInt(*page); parsed && *parsed >= 0) {
                state.selectedPage = *parsed;
                any = true;
            }
        }

        if (!any) return std::nullopt;
        return state;
    }

private:
    template <class>
    inline static constexpr bool AlwaysFalse = false;

    struct ParsedDocument {
        std::int64_t schemaVersion = 0;
        SettingsValues values;
    };

    enum class ParseStatus { Ok, Malformed };

    struct ParseResult {
        ParseStatus status = ParseStatus::Malformed;
        ParsedDocument document;
    };

    struct NumberToken {
        std::string_view text;
        bool floating = false;
    };

    class JsonParser {
    public:
        explicit JsonParser(std::string_view input) : input_(input) {}

        ParseResult ParseRoot() {
            ParsedDocument document;
            SkipWhitespace();
            if (!Consume('{')) return {};
            SkipWhitespace();
            if (Peek('}')) return {};

            bool sawVersion = false;
            bool sawValues = false;
            for (;;) {
                SkipWhitespace();
                std::string key;
                if (!ParseString(key)) return {};
                SkipWhitespace();
                if (!Consume(':')) return {};
                SkipWhitespace();

                if (key == "schemaVersion") {
                    if (sawVersion) return {};
                    NumberToken token;
                    if (!ParseNumberToken(token) || token.floating) return {};
                    if (!ParseInt64(token.text, document.schemaVersion) ||
                        document.schemaVersion < 1) return {};
                    sawVersion = true;
                } else if (key == "values") {
                    if (sawValues) return {};
                    if (!ParseValues(document.values)) return {};
                    sawValues = true;
                } else {
                    return {};
                }

                SkipWhitespace();
                if (Consume(',')) continue;
                if (Consume('}')) break;
                return {};
            }
            SkipWhitespace();
            if (position_ != input_.size() || !sawVersion || !sawValues) return {};
            ParseResult result;
            result.status = ParseStatus::Ok;
            result.document = std::move(document);
            return result;
        }

    private:
        static int HexDigit(char c) noexcept {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        }

        static bool JsonWhitespace(char c) noexcept {
            return c == ' ' || c == '\t' || c == '\n' || c == '\r';
        }

        static bool DecimalDigit(char c) noexcept {
            return c >= '0' && c <= '9';
        }

        static void AppendUtf8(std::string& output, std::uint32_t codePoint) {
            if (codePoint <= 0x7Fu) {
                output.push_back(static_cast<char>(codePoint));
            } else if (codePoint <= 0x7FFu) {
                output.push_back(static_cast<char>(0xC0u | (codePoint >> 6)));
                output.push_back(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            } else if (codePoint <= 0xFFFFu) {
                output.push_back(static_cast<char>(0xE0u | (codePoint >> 12)));
                output.push_back(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                output.push_back(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            } else {
                output.push_back(static_cast<char>(0xF0u | (codePoint >> 18)));
                output.push_back(static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu)));
                output.push_back(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                output.push_back(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            }
        }

        static bool ParseInt64(std::string_view text, std::int64_t& value) noexcept {
            const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
            return result.ec == std::errc{} && result.ptr == text.data() + text.size();
        }

        static bool ParseDouble(std::string_view text, double& value) noexcept {
            const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
            return result.ec == std::errc{} && result.ptr == text.data() + text.size() &&
                std::isfinite(value);
        }

        void SkipWhitespace() noexcept {
            while (position_ < input_.size() && JsonWhitespace(input_[position_])) {
                ++position_;
            }
        }

        bool Peek(char c) const noexcept {
            return position_ < input_.size() && input_[position_] == c;
        }

        bool Consume(char c) noexcept {
            if (!Peek(c)) return false;
            ++position_;
            return true;
        }

        bool ParseHex4(std::uint32_t& code) {
            if (position_ + 4 > input_.size()) return false;
            code = 0;
            for (int i = 0; i < 4; ++i) {
                const int digit = HexDigit(input_[position_++]);
                if (digit < 0) return false;
                code = (code << 4) | static_cast<std::uint32_t>(digit);
            }
            return true;
        }

        bool ParseString(std::string& output) {
            if (!Consume('"')) return false;
            while (position_ < input_.size()) {
                const unsigned char c =
                    static_cast<unsigned char>(input_[position_++]);
                if (c == '"') return true;
                if (c < 0x20u) return false;
                if (c != '\\') {
                    output.push_back(static_cast<char>(c));
                    continue;
                }
                if (position_ >= input_.size()) return false;
                const char escaped = input_[position_++];
                switch (escaped) {
                case '"': output.push_back('"'); break;
                case '\\': output.push_back('\\'); break;
                case '/': output.push_back('/'); break;
                case 'b': output.push_back('\b'); break;
                case 'f': output.push_back('\f'); break;
                case 'n': output.push_back('\n'); break;
                case 'r': output.push_back('\r'); break;
                case 't': output.push_back('\t'); break;
                case 'u': {
                    std::uint32_t code = 0;
                    if (!ParseHex4(code)) return false;
                    if (code >= 0xD800u && code <= 0xDBFFu) {
                        if (position_ + 2 > input_.size() ||
                            input_[position_] != '\\' || input_[position_ + 1] != 'u') {
                            return false;
                        }
                        position_ += 2;
                        std::uint32_t low = 0;
                        if (!ParseHex4(low) || low < 0xDC00u || low > 0xDFFFu) {
                            return false;
                        }
                        code = 0x10000u + ((code - 0xD800u) << 10) + (low - 0xDC00u);
                    } else if (code >= 0xDC00u && code <= 0xDFFFu) {
                        return false;
                    }
                    AppendUtf8(output, code);
                    break;
                }
                default:
                    return false;
                }
            }
            return false;
        }

        bool ParseNumberToken(NumberToken& token) {
            const std::size_t start = position_;
            if (Peek('-')) ++position_;
            if (position_ >= input_.size()) return false;
            const char first = input_[position_];
            if (first == '0') {
                ++position_;
                if (position_ < input_.size() && DecimalDigit(input_[position_])) {
                    return false;
                }
            } else if (first >= '1' && first <= '9') {
                ++position_;
                while (position_ < input_.size() && DecimalDigit(input_[position_])) {
                    ++position_;
                }
            } else {
                return false;
            }

            bool floating = false;
            if (Peek('.')) {
                floating = true;
                ++position_;
                if (position_ >= input_.size() || !DecimalDigit(input_[position_])) {
                    return false;
                }
                while (position_ < input_.size() && DecimalDigit(input_[position_])) {
                    ++position_;
                }
            }
            if (position_ < input_.size() &&
                (input_[position_] == 'e' || input_[position_] == 'E')) {
                floating = true;
                ++position_;
                if (position_ < input_.size() &&
                    (input_[position_] == '+' || input_[position_] == '-')) {
                    ++position_;
                }
                if (position_ >= input_.size() || !DecimalDigit(input_[position_])) {
                    return false;
                }
                while (position_ < input_.size() && DecimalDigit(input_[position_])) {
                    ++position_;
                }
            }
            token.text = input_.substr(start, position_ - start);
            token.floating = floating;
            return true;
        }

        bool ParseScalar(SettingsValues::Storage& output) {
            if (Peek('"')) {
                std::string text;
                if (!ParseString(text)) return false;
                output = SettingsValues::Storage(std::move(text));
                return true;
            }
            if (input_.substr(position_, 4) == "true") {
                position_ += 4;
                output = SettingsValues::Storage(true);
                return true;
            }
            if (input_.substr(position_, 5) == "false") {
                position_ += 5;
                output = SettingsValues::Storage(false);
                return true;
            }
            if (Peek('-') || (position_ < input_.size() &&
                DecimalDigit(input_[position_]))) {
                NumberToken token;
                if (!ParseNumberToken(token)) return false;
                if (token.floating) {
                    double value = 0.0;
                    if (!ParseDouble(token.text, value)) return false;
                    output = SettingsValues::Storage(value);
                    return true;
                }
                std::int64_t value = 0;
                if (!ParseInt64(token.text, value)) return false;
                output = SettingsValues::Storage(value);
                return true;
            }
            return false;
        }

        bool ParseValues(SettingsValues& values) {
            if (!Consume('{')) return false;
            SkipWhitespace();
            if (Consume('}')) return true;
            for (;;) {
                SkipWhitespace();
                std::string key;
                if (!ParseString(key) || key.empty()) return false;
                SkipWhitespace();
                if (!Consume(':')) return false;
                SkipWhitespace();
                SettingsValues::Storage storage;
                if (!ParseScalar(storage)) return false;
                if (!values.entries_.emplace(std::move(key), std::move(storage)).second) {
                    return false;
                }
                SkipWhitespace();
                if (Consume(',')) continue;
                if (Consume('}')) return true;
                return false;
            }
        }

        std::string_view input_;
        std::size_t position_ = 0;
    };

    static ParseResult ParseDocument(std::string_view input) {
        if (input.size() > MaxDocumentBytes) return {};
        if (input.size() >= 3 &&
            static_cast<unsigned char>(input[0]) == 0xEFu &&
            static_cast<unsigned char>(input[1]) == 0xBBu &&
            static_cast<unsigned char>(input[2]) == 0xBFu) {
            input.remove_prefix(3);
        }
        if (!settings_detail::IsValidUtf8(input)) return {};
        JsonParser parser(input);
        return parser.ParseRoot();
    }

    bool Migrate(ParsedDocument& document, bool& changed) {
        changed = false;
        if (document.schemaVersion == schemaVersion_) return true;
        if (!migration_) return false;
        bool ok = false;
        try {
            ok = migration_(document.schemaVersion, schemaVersion_, document.values);
        } catch (...) {
            return false;
        }
        if (!ok) return false;
        changed = true;
        return true;
    }

    void Commit(SettingsValues&& values, bool recovered, bool migrated) {
        values_ = std::move(values);
        ++revision_;
        recovered_ = recovered;
        migrated_ = migrated;
        protectBackup_ = recovered;
    }

    static void AppendJsonString(std::string& output, std::string_view value) {
        static constexpr char hex[] = "0123456789abcdef";
        output.push_back('"');
        for (const char raw : value) {
            const unsigned char c = static_cast<unsigned char>(raw);
            switch (c) {
            case '"': output += "\\\""; break;
            case '\\': output += "\\\\"; break;
            case '\b': output += "\\b"; break;
            case '\f': output += "\\f"; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;
            default:
                if (c < 0x20u) {
                    output += "\\u00";
                    output.push_back(hex[(c >> 4) & 0x0Fu]);
                    output.push_back(hex[c & 0x0Fu]);
                } else {
                    output.push_back(static_cast<char>(c));
                }
                break;
            }
        }
        output.push_back('"');
    }

    static void AppendInteger(std::string& output, std::int64_t value) {
        char buffer[32]{};
        const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
        output.append(buffer, result.ptr);
    }

    static void AppendDouble(std::string& output, double value) {
        char buffer[64]{};
        const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value,
            std::chars_format::general);
        const std::string_view text(buffer, static_cast<std::size_t>(result.ptr - buffer));
        output.append(text);
        if (text.find_first_of(".eE") == std::string_view::npos) {
            output += ".0";
        }
    }

    static void AppendJsonValue(std::string& output, const SettingsValues::Storage& value) {
        if (const auto* text = std::get_if<std::string>(&value)) {
            AppendJsonString(output, *text);
        } else if (const auto* integer = std::get_if<std::int64_t>(&value)) {
            AppendInteger(output, *integer);
        } else if (const auto* number = std::get_if<double>(&value)) {
            AppendDouble(output, *number);
        } else if (const auto* boolean = std::get_if<bool>(&value)) {
            output += *boolean ? "true" : "false";
        }
    }

    static std::string EncodeDocument(std::int64_t version, const SettingsValues& values) {
        std::string output;
        output += "{\n  \"schemaVersion\": ";
        AppendInteger(output, version);
        output += ",\n  \"values\": {";
        if (values.entries_.empty()) {
            output += "}\n}";
            return output;
        }
        output.push_back('\n');
        for (auto it = values.entries_.begin(); it != values.entries_.end(); ++it) {
            output += "    ";
            AppendJsonString(output, it->first);
            output += ": ";
            AppendJsonValue(output, it->second);
            if (std::next(it) != values.entries_.end()) output.push_back(',');
            output.push_back('\n');
        }
        output += "  }\n}";
        return output;
    }

    static bool ValidTheme(LayoutTheme theme) noexcept {
        return theme == LayoutTheme::System || theme == LayoutTheme::Light ||
            theme == LayoutTheme::Dark;
    }

    static std::string_view ThemeName(LayoutTheme theme) noexcept {
        switch (theme) {
        case LayoutTheme::Light: return "light";
        case LayoutTheme::Dark: return "dark";
        case LayoutTheme::System: return "system";
        }
        return {};
    }

    static std::optional<LayoutTheme> ParseTheme(std::string_view name) noexcept {
        if (name == "system") return LayoutTheme::System;
        if (name == "light") return LayoutTheme::Light;
        if (name == "dark") return LayoutTheme::Dark;
        return std::nullopt;
    }

    static std::optional<int> ToInt(std::int64_t value) noexcept {
        if (value < (std::numeric_limits<int>::min)() ||
            value > (std::numeric_limits<int>::max)()) return std::nullopt;
        return static_cast<int>(value);
    }

    inline static constexpr std::string_view kWindowX = "layout.window.x";
    inline static constexpr std::string_view kWindowY = "layout.window.y";
    inline static constexpr std::string_view kWindowWidth = "layout.window.width";
    inline static constexpr std::string_view kWindowHeight = "layout.window.height";
    inline static constexpr std::string_view kWindowMaximized = "layout.window.maximized";
    inline static constexpr std::string_view kLayoutTheme = "layout.theme";
    inline static constexpr std::string_view kLayoutPage = "layout.page";

    SettingsBackend& backend_;
    SettingsValues values_;
    std::int64_t schemaVersion_ = 1;
    Migration migration_;
    std::uint64_t revision_ = 0;
    bool recovered_ = false;
    bool migrated_ = false;
    bool protectBackup_ = false;
};

} // namespace ZufyUI
