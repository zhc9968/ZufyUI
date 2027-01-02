#pragma once

#include <string>
#include <unordered_map>

namespace ZufyUIDebuggerProtocol {

struct InspectionReply {
    bool transportOk = false;
    bool ok = false;
    std::wstring text;
    std::wstring error;
    std::unordered_map<std::wstring, std::wstring> fields;
};

// Pure parser for the vNext read-only reply envelope. Legacy text commands are
// handled by the caller and are deliberately not interpreted here.
inline InspectionReply ParseInspectionReply(std::wstring text) {
    InspectionReply out;
    out.transportOk = true;
    out.text = std::move(text);
    if (out.text.rfind(L"OK\n", 0) == 0) {
        out.ok = true;
        size_t pos = 3;
        while (pos < out.text.size()) {
            size_t end = out.text.find(L'\n', pos);
            if (end == std::wstring::npos) end = out.text.size();
            if (end > pos) {
                std::wstring line = out.text.substr(pos, end - pos);
                size_t eq = line.find(L'=');
                if (eq != std::wstring::npos) out.fields[line.substr(0, eq)] = line.substr(eq + 1);
            }
            pos = end + 1;
        }
        return out;
    }
    if (out.text.rfind(L"ERR ", 0) == 0) {
        out.error = L"target rejected request: " + out.text.substr(4);
        while (!out.error.empty() && (out.error.back() == L'\n' || out.error.back() == L'\r')) out.error.pop_back();
    }
    else if (out.text.empty()) out.error = L"target returned an empty response";
    else out.error = L"unparseable target response: " + out.text.substr(0, 80);
    return out;
}

} // namespace ZufyUIDebuggerProtocol
