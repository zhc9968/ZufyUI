#pragma once
#include <functional>
#include <memory>
#include <string>
#include <string_view>

namespace ZufyUI {
class WebView;
}

namespace ZufyUIDemo {

inline constexpr wchar_t DefaultWebView2Url[] = L"https://www.example.com/";

class WebView2Host final {
public:
    using StatusCallback = std::function<void(std::wstring_view, bool)>;

    explicit WebView2Host(std::shared_ptr<ZufyUI::WebView> view);
    ~WebView2Host();

    WebView2Host(const WebView2Host&) = delete;
    WebView2Host& operator=(const WebView2Host&) = delete;

    void SetStatusCallback(StatusCallback callback);
    void Initialize(std::wstring initialUrl);
    bool Navigate(std::wstring url);
    void Close();

    bool IsReady() const;
    bool IsNavigationCompleted() const;
    bool NavigationSucceeded() const;
    std::wstring NavigationSource() const;
    std::wstring GetStatus() const;

private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

// Runs a hidden, real WebView2 environment/controller creation and navigates
// DefaultWebView2Url. Returns 0 only after NavigationCompleted reports success
// and the final source still belongs to example.com.
int RunWebView2Smoke(int timeoutMs = 30000);

} // namespace ZufyUIDemo
