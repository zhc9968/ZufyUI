#pragma once
// Deterministic zufyui.ui.v1 JSON formatting and atomic file IO for the
// designer workbench. Uses only the official runtime JSON DOM and Win32.

#include "DesignerDocument.h"
#include "ZufyUI/declarative/runtime/Json.h"

#include <charconv>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

namespace ZufyUI::Designer {

inline std::wstring EscapeJsonString(std::wstring_view text) {
    static constexpr wchar_t digits[] = L"0123456789abcdef";
    std::wstring out;
    out.reserve(text.size() + 2);
    out.push_back(L'"');
    for (wchar_t ch : text) {
        switch (ch) {
        case L'"': out += L"\\\""; break;
        case L'\\': out += L"\\\\"; break;
        case L'\b': out += L"\\b"; break;
        case L'\f': out += L"\\f"; break;
        case L'\n': out += L"\\n"; break;
        case L'\r': out += L"\\r"; break;
        case L'\t': out += L"\\t"; break;
        default:
            if (ch < 32) {
                out += L"\\u";
                out.push_back(digits[(ch >> 12) & 15]);
                out.push_back(digits[(ch >> 8) & 15]);
                out.push_back(digits[(ch >> 4) & 15]);
                out.push_back(digits[ch & 15]);
            } else {
                out.push_back(ch);
            }
        }
    }
    out.push_back(L'"');
    return out;
}

inline std::wstring FormatJsonNumber(float value) {
    if (!std::isfinite(value)) return L"0";
    if (value == 0.0f) value = 0.0f;
    char buffer[64]{};
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::general, 9);
    if (result.ec != std::errc{}) return L"0";
    return std::wstring(buffer, result.ptr);
}

inline std::wstring FormatJson(const Json& value, int depth = 0) {
    switch (value.kind) {
    case Json::String: return EscapeJsonString(value.text);
    case Json::Number: return FormatJsonNumber(value.number);
    case Json::Boolean: return value.number != 0.0f ? L"true" : L"false";
    case Json::Array:
    case Json::Object: break;
    }
    const bool array = value.kind == Json::Array;
    const std::size_t count = array ? value.items.size() : value.members.size();
    const std::wstring pad(static_cast<std::size_t>(depth) * 2u, L' ');
    if (count == 0) return array ? L"[]" : L"{}";
    std::wstring out = array ? L"[" : L"{";
    out += L"\n";
    bool first = true;
    auto add = [&](const std::wstring& prefix, const Json& child) {
        if (!first) out += L",\n";
        first = false;
        out += pad + L"  " + prefix + FormatJson(child, depth + 1);
    };
    if (array) {
        for (const auto& child : value.items) add(L"", child);
    } else {
        for (const auto& [key, child] : value.members) add(EscapeJsonString(key) + L": ", child);
    }
    out += L"\n" + pad + (array ? L"]" : L"}");
    return out;
}

inline std::wstring SerializeDocument(const DesignerDocument& document) {
    return FormatJson(document.Raw()) + L"\n";
}

inline std::wstring SerializeJsonValue(const Json& value) {
    return FormatJson(value) + L"\n";
}

inline bool WriteUtf8FileAtomic(const std::filesystem::path& path, std::wstring_view wide,
                                std::wstring* error = nullptr) {
    try {
        const std::string bytes = ZufyUI::decl::runtime_detail::WideToUtf8(wide);
        const std::filesystem::path temp = path.wstring() + L".tmp." + std::to_wstring(GetCurrentProcessId());
        HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) {
            if (error) *error = L"Cannot create temporary file (Win32 " + std::to_wstring(GetLastError()) + L")";
            return false;
        }
        DWORD written = 0;
        const bool writeOk = bytes.size() <= static_cast<std::size_t>(MAXDWORD) &&
            WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr) &&
            written == bytes.size();
        const bool flushOk = writeOk && FlushFileBuffers(file);
        CloseHandle(file);
        if (!flushOk) {
            DeleteFileW(temp.c_str());
            if (error) *error = L"Cannot write output file";
            return false;
        }
        if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            const DWORD code = GetLastError();
            DeleteFileW(temp.c_str());
            if (error) *error = L"Cannot replace output file (Win32 " + std::to_wstring(code) + L")";
            return false;
        }
        return true;
    } catch (const std::wstring& failure) {
        if (error) *error = failure;
        return false;
    } catch (const ZufyUI::decl::runtime_detail::RuntimeFailure& failure) {
        if (error) *error = failure.detail;
        return false;
    } catch (const std::exception& failure) {
        if (error) error->assign(failure.what(), failure.what() + std::char_traits<char>::length(failure.what()));
        return false;
    }
}

inline bool SaveDocumentFile(const std::filesystem::path& path, const DesignerDocument& document,
                             std::wstring* error = nullptr) {
    return WriteUtf8FileAtomic(path, SerializeDocument(document), error);
}

inline bool LoadDocumentFile(const std::filesystem::path& path, DesignerDocument& document,
                             std::wstring* error = nullptr, std::wstring* source = nullptr) {
    try {
        std::wstring text = ZufyUI::decl::runtime_detail::ReadTextFile(path, 4u * 1024u * 1024u);
        DesignerDocument candidate;
        std::wstring why;
        if (!candidate.LoadJson(text, &why)) {
            if (error) *error = why;
            return false;
        }
        document = std::move(candidate);
        if (source) *source = std::move(text);
        return true;
    } catch (const std::wstring& failure) {
        if (error) *error = failure;
        return false;
    } catch (const ZufyUI::decl::runtime_detail::RuntimeFailure& failure) {
        if (error) *error = failure.detail;
        return false;
    }
}

} // namespace ZufyUI::Designer
