#pragma once
// Runtime JSON/file support for the zufyui.ui.v1 companion runtime.
// This is intentionally independent from ZufyUI's rendering core and from
// the small ZufyUI::decl::Node authoring model.

#include <windows.h>
#include <wincrypt.h>
#ifdef _MSC_VER
#pragma comment(lib, "advapi32.lib")
#endif

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace ZufyUI::decl {

enum class RuntimeDiagnosticSeverity { Info, Warning, Error };

struct RuntimeDiagnostic {
    RuntimeDiagnosticSeverity severity = RuntimeDiagnosticSeverity::Info;
    std::wstring code;
    std::wstring path;
    std::wstring message;
};

struct RuntimeStatus {
    std::uint64_t revision = 0;
    std::uint64_t applied = 0;
    std::uint64_t attempts = 0;
    std::size_t nodes = 0;
    bool watching = false;
    bool degraded = false;
    std::wstring contentHash;
    std::wstring lastError;
    std::vector<RuntimeDiagnostic> diagnostics;
};

namespace runtime_detail {

using Str = std::wstring;
using Path = std::filesystem::path;

struct RuntimeFailure : std::runtime_error {
    std::wstring detail;
    explicit RuntimeFailure(std::wstring message)
        : std::runtime_error("ZufyUI declarative runtime failure"), detail(std::move(message)) {}
};

inline void Require(bool ok, const Str& message) {
    if (!ok) throw RuntimeFailure(message);
}

inline std::wstring Wide(std::string_view value) {
    return std::wstring(value.begin(), value.end());
}

inline Str Utf8ToWide(std::string_view bytes) {
    if (bytes.empty()) return {};
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        bytes.data(), static_cast<int>(bytes.size()), nullptr, 0);
    Require(count > 0, L"Invalid UTF-8 text");
    std::wstring out(static_cast<std::size_t>(count), L'\0');
    Require(MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        bytes.data(), static_cast<int>(bytes.size()), out.data(), count) == count,
        L"Invalid UTF-8 text");
    return out;
}

inline std::string WideToUtf8(std::wstring_view text) {
    if (text.empty()) return {};
    const int count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    Require(count > 0, L"Invalid UTF-16 text");
    std::string out(static_cast<std::size_t>(count), '\0');
    Require(WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        text.data(), static_cast<int>(text.size()), out.data(), count, nullptr, nullptr) == count,
        L"Invalid UTF-16 text");
    return out;
}

inline Str ReadTextFile(const Path& path, std::size_t limit) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) throw RuntimeFailure(L"Missing UI file " + path.wstring());
    const auto end = input.tellg();
    Require(end > 0 && static_cast<std::size_t>(end) <= limit,
        L"Missing or oversized UI file " + path.wstring());
    std::string bytes(static_cast<std::size_t>(end), '\0');
    input.seekg(0);
    Require(static_cast<bool>(input.read(bytes.data(), static_cast<std::streamsize>(bytes.size()))) &&
        input.peek() == std::ifstream::traits_type::eof(), L"Cannot read UI file " + path.wstring());
    if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF &&
        static_cast<unsigned char>(bytes[1]) == 0xBB && static_cast<unsigned char>(bytes[2]) == 0xBF) {
        bytes.erase(0, 3);
    }
    return Utf8ToWide(bytes);
}

inline Str Digest(const std::string& bytes) {
    HCRYPTPROV provider{};
    HCRYPTHASH hash{};
    Str out;
    out.reserve(64);
    if (CryptAcquireContextW(&provider, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) {
        if (CryptCreateHash(provider, CALG_SHA_256, 0, 0, &hash)) {
            BYTE digest[32]{};
            DWORD length = sizeof(digest);
            const DWORD inputLength = bytes.size() > 0xFFFFFFFFull
                ? 0u : static_cast<DWORD>(bytes.size());
            if (bytes.size() <= 0xFFFFFFFFull &&
                CryptHashData(hash, reinterpret_cast<const BYTE*>(bytes.data()), inputLength, 0) &&
                CryptGetHashParam(hash, HP_HASHVAL, digest, &length, 0)) {
                constexpr wchar_t digits[] = L"0123456789abcdef";
                for (BYTE b : digest) {
                    out.push_back(digits[b >> 4]);
                    out.push_back(digits[b & 15]);
                }
            }
            CryptDestroyHash(hash);
        }
        CryptReleaseContext(provider, 0);
    }
    return out;
}

inline bool Name(const Str& text) {
    return !text.empty() && text.size() <= 128 &&
        text.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-") == Str::npos;
}

// Minimal DOM used by zufyui.ui.v1 documents. Mirrors the community runtime
// reader (strict UTF-16 strings, no duplicate members, no trailing text).
struct Json {
    enum Kind { Object, Array, String, Number, Boolean } kind = Object;
    std::map<Str, Json> members;
    std::vector<Json> items;
    Str text;
    float number = 0.0f;

    bool operator==(const Json&) const = default;

    const auto& ObjectValue() const {
        Require(kind == Object, L"Expected object");
        return members;
    }
    const Json& At(const Str& key) const {
        const auto& object = ObjectValue();
        auto it = object.find(key);
        Require(it != object.end(), L"Missing " + key);
        return it->second;
    }
    const Str& StringValue() const {
        Require(kind == String, L"Expected string");
        return text;
    }
    void Keys(std::initializer_list<const wchar_t*> allowed) const {
        for (const auto& [key, value] : ObjectValue()) {
            (void)value;
            Require(std::find_if(allowed.begin(), allowed.end(),
                    [&](const wchar_t* item) { return key == item; }) != allowed.end(),
                L"Unknown field " + key);
        }
    }
};

struct Reader {
    std::wstring_view s;
    std::size_t pos = 0;
    std::size_t count = 0;

    [[noreturn]] void Fail() const {
        throw RuntimeFailure(L"Invalid JSON at offset " + std::to_wstring(pos));
    }
    void Check(bool ok) const { if (!ok) Fail(); }
    wchar_t Peek() const { return pos < s.size() ? s[pos] : 0; }
    bool Take(wchar_t c) {
        if (Peek() != c) return false;
        ++pos;
        return true;
    }
    void Space() { while (Take(L' ') || Take(L'\r') || Take(L'\n') || Take(L'\t')) {} }

    Str String() {
        Check(Take(L'"'));
        Str out;
        while (!Take(L'"')) {
            Check(Peek() >= 32 && out.size() < 65536);
            wchar_t c = s[pos++];
            if (c == L'\\') {
                if (Take(L'u')) {
                    unsigned n = 0;
                    for (int j = 0; j < 4; ++j) {
                        const wchar_t d = Peek();
                        Check((d >= L'0' && d <= L'9') || ((d | 32) >= L'a' && (d | 32) <= L'f'));
                        ++pos;
                        n = n * 16 + static_cast<unsigned>(d <= L'9' ? d - L'0' : (d | 32) - L'a' + 10);
                    }
                    Check(n != 0);
                    c = static_cast<wchar_t>(n);
                } else {
                    const auto index = std::wstring_view(L"\"\\/bfnrt").find(Peek());
                    Check(index != std::wstring_view::npos);
                    ++pos;
                    c = L"\"\\/\b\f\n\r\t"[index];
                }
            }
            const bool pending = !out.empty() && (out.back() & 0xfc00) == 0xd800;
            Check(pending == ((c & 0xfc00) == 0xdc00));
            out.push_back(c);
        }
        Check(out.empty() || (out.back() & 0xfc00) != 0xd800);
        return out;
    }

    void Digits() {
        const std::size_t start = pos;
        while (Peek() >= L'0' && Peek() <= L'9') ++pos;
        Check(pos != start);
    }

    Json Value(int depth = 0) {
        Check(depth <= 64 && ++count <= 50000);
        Space();
        Json v;
        if (Take(L'{')) {
            Space();
            if (Take(L'}')) return v;
            do {
                Space();
                auto key = String();
                Space();
                Check(Take(L':'));
                Require(v.members.emplace(key, Value(depth + 1)).second, L"Duplicate field " + key);
                Space();
            } while (Take(L','));
            Check(Take(L'}'));
        } else if (Take(L'[')) {
            v.kind = Json::Array;
            Space();
            if (Take(L']')) return v;
            do {
                v.items.push_back(Value(depth + 1));
                Space();
            } while (Take(L','));
            Check(Take(L']'));
        } else if (Peek() == L'"') {
            v.kind = Json::String;
            v.text = String();
        } else if (s.substr(pos, 4) == L"true") {
            pos += 4;
            v.kind = Json::Boolean;
            v.number = 1.0f;
        } else if (s.substr(pos, 5) == L"false") {
            pos += 5;
            v.kind = Json::Boolean;
        } else {
            const auto start = pos;
            Take(L'-');
            if (!Take(L'0')) Digits();
            if (Take(L'.')) Digits();
            if (Take(L'e') || Take(L'E')) {
                if (!Take(L'+')) Take(L'-');
                Digits();
            }
            Check(pos - start <= 64);
            char buffer[64];
            for (std::size_t i = start; i < pos; ++i) buffer[i - start] = static_cast<char>(s[i]);
            auto end = buffer + (pos - start);
            const auto result = std::from_chars(buffer, end, v.number);
            Check(result.ec == std::errc{} && result.ptr == end && std::isfinite(v.number));
            v.kind = Json::Number;
        }
        return v;
    }

    Json Read() {
        Check(s.size() <= 1024u * 1024u);
        auto v = Value();
        Space();
        Check(pos == s.size());
        return v;
    }
};

inline bool IsUpdating(const Path& path) {
    const auto marker = path.wstring() + L".updating";
    if (GetFileAttributesW(marker.c_str()) != INVALID_FILE_ATTRIBUTES) return true;
    return GetLastError() == ERROR_ACCESS_DENIED || GetLastError() == ERROR_SHARING_VIOLATION;
}

} // namespace runtime_detail
} // namespace ZufyUI::decl
