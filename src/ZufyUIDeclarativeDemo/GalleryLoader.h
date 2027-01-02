#pragma once
#include <shlobj.h>
#include <cstring>

// Private to the gallery. Only the SDK loader bundled with this executable
// is eligible. JSON, environment overrides and the working directory never
// select executable code.
namespace ZufyUIDemo {
class GalleryLoader final {
    std::wstring folder_, file_;
    HANDLE pin_ = INVALID_HANDLE_VALUE;
    HMODULE module_ = nullptr;
    bool ownsFile_ = false, ownsFolder_ = false;
public:
    GalleryLoader() = default;
    GalleryLoader(const GalleryLoader&) = delete;
    GalleryLoader& operator=(const GalleryLoader&) = delete;
    ~GalleryLoader() { Reset(); }
    void Reset() noexcept {
        if (module_) FreeLibrary(module_);
        if (pin_ != INVALID_HANDLE_VALUE) CloseHandle(pin_);
        if (ownsFile_) DeleteFileW(file_.c_str());
        if (ownsFolder_) RemoveDirectoryW(folder_.c_str());
        module_ = nullptr;
        pin_ = INVALID_HANDLE_VALUE;
        ownsFile_ = ownsFolder_ = false;
    }
    HMODULE Open() {
        if (module_) return module_;
        Reset();
        const auto res = FindResourceW(nullptr, MAKEINTRESOURCEW(301), RT_RCDATA);
        if (!res) return nullptr;
        const auto handle = LoadResource(nullptr, res);
        const void* data = handle ? LockResource(handle) : nullptr;
        const DWORD size = SizeofResource(nullptr, res);
        if (!data || !size) return nullptr;

        GUID id{};
        wchar_t suffix[40]{};
        if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, suffix, 40)) return nullptr;
        PWSTR local = nullptr;
        if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) return nullptr;
        const std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> holder(local, CoTaskMemFree);
        folder_ = std::wstring(local) + L"\\ZufyUI-Gallery-" + suffix;
        file_ = folder_ + L"\\WebView2Loader.dll";
        if (!CreateDirectoryW(folder_.c_str(), nullptr)) return nullptr;
        ownsFolder_ = true;
        HANDLE output = CreateFileW(file_.c_str(), GENERIC_WRITE, 0, nullptr,
            CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (output == INVALID_HANDLE_VALUE) return nullptr;
        ownsFile_ = true;
        DWORD written = 0;
        const bool ok = WriteFile(output, data, size, &written, nullptr) && written == size;
        CloseHandle(output);
        if (!ok) return nullptr;

        // Re-open without sharing writes or deletion. Compare every byte before
        // asking Windows to load this absolute path, retaining the read handle.
        pin_ = CreateFileW(file_.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
            OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        LARGE_INTEGER length{};
        if (pin_ == INVALID_HANDLE_VALUE || !GetFileSizeEx(pin_, &length) || length.QuadPart != size)
            return nullptr;
        std::vector<unsigned char> check(size);
        DWORD read = 0;
        if (!ReadFile(pin_, check.data(), size, &read, nullptr) || read != size ||
            std::memcmp(check.data(), data, size) != 0) return nullptr;
        module_ = LoadLibraryExW(file_.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return module_;
    }
};
} // namespace ZufyUIDemo
