#pragma once
#include "ZufyUI/platform/DragDrop.h"
#include "ZufyUI/drawing/Images.h"

namespace ZufyUI {

    enum class TextHAlign { Left, Center, Right };

    inline void DrawTextWithEllipsis(ID2D1RenderTarget* rt,
        const std::wstring& text,
        const D2D1_RECT_F& rect,
        const D2D1_COLOR_F& color,
        const FontSpec& spec,
        ComPtr<ID2D1SolidColorBrush>& textBrush,
        IDWriteTextFormat* textFormat = nullptr,
        bool forceNoWrap = false,
        TextHAlign align = TextHAlign::Left) {
        if (text.empty() || !rt) return;

        IDWriteTextFormat* fmt = textFormat;
        if (!fmt) fmt = FontManager::Instance().GetFormat(spec);
        if (!fmt) return;

        IDWriteFactory* dwriteFactory = FontManager::Instance().GetFactory();
        if (!dwriteFactory) return;

        float maxWidth = rect.right - rect.left;
        float maxHeight = rect.bottom - rect.top;
        if (maxWidth <= 0.0f || maxHeight <= 0.0f) return;

        FontManager& fm = FontManager::Instance();
        // 热路径：显示布局缓存命中（key=原文本+宽高+格式）→ 直接画，跳过整段"测量 + 二分截断"
        ComPtr<IDWriteTextLayout> finalLayout = fm.GetDisplayLayout(text, fmt, maxWidth, maxHeight, forceNoWrap);
        if (!finalLayout) {
            // 未命中：原始布局（也走缓存）测宽 → 超宽二分截断（中间 layout 不缓存）
            ComPtr<IDWriteTextLayout> measureLayout = fm.GetRawLayout(text, fmt, maxWidth, maxHeight, forceNoWrap);
            if (!measureLayout) return;
            DWRITE_TEXT_METRICS metrics;
            measureLayout->GetMetrics(&metrics);
            std::wstring displayText = text;
            if (metrics.width > maxWidth && displayText.length() > 3) {
                const std::wstring suffix = L"...";
                int len = (int)displayText.length();
                int lo = 0, hi = len - 1, best = -1;
                while (lo <= hi) {
                    int mid = (lo + hi) / 2;
                    std::wstring test;                       // reserve+assign 消掉 substr/+ 的临时分配
                    test.reserve((size_t)mid + suffix.size());
                    test.assign(displayText, 0, mid);
                    test += suffix;
                    ComPtr<IDWriteTextLayout> testLayout;
                    dwriteFactory->CreateTextLayout(test.c_str(), (UINT32)test.length(),
                        fmt, maxWidth, maxHeight, &testLayout);
                    if (!testLayout) break;
                    if (forceNoWrap) testLayout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                    DWRITE_TEXT_METRICS tm;
                    testLayout->GetMetrics(&tm);
                    if (tm.width <= maxWidth) { best = mid; lo = mid + 1; }
                    else hi = mid - 1;
                }
                displayText = (best >= 0) ? (displayText.substr(0, best) + suffix) : suffix;
                finalLayout = fm.GetRawLayout(displayText, fmt, maxWidth, maxHeight, forceNoWrap);
            }
            else {
                finalLayout = measureLayout;   // 未截断 → 复用原始布局
            }
            if (!finalLayout) return;
            fm.CacheDisplayLayout(text, fmt, maxWidth, maxHeight, forceNoWrap, finalLayout.Get());
        }

        if (!textBrush) rt->CreateSolidColorBrush(color, textBrush.GetAddressOf());
        else textBrush->SetColor(color);

        DWRITE_TEXT_METRICS fm2{};
        finalLayout->GetMetrics(&fm2);
        float drawX = rect.left;
        if (align == TextHAlign::Center) drawX = rect.left + (maxWidth - fm2.width) / 2.0f;
        else if (align == TextHAlign::Right) drawX = rect.left + (maxWidth - fm2.width);
        if (drawX < rect.left) drawX = rect.left;
        rt->DrawTextLayout(D2D1::Point2F(Snap(drawX), Snap(rect.top)), finalLayout.Get(), textBrush.Get());
    }

    // ============================================================================
    // 图标系统（字形图标）—— 下沉到核心，任何控件（尤其基于 Label 的）都能用
    // ----------------------------------------------------------------------------
    // 用系统图标字体的字形当图标：Win11 = "Segoe Fluent Icons"，Win10 = "Segoe MDL2 Assets"，
    // 两者码点基本一致。运行期探测可用性，缺前者自动回退后者。
    //   - Icon 枚举值**就是字体码点本身**（`Icon::Add = 0xE710`），不维护平行码点表 → 不会漂移。
    //   - FontIcon 只画一个字形；Label::SetIcon 给"带文本的标签"加前置字形图标。
    // ============================================================================

    // ---- 图标字体族（运行期探测一次）----
    inline const std::wstring& IconFontFamily() {
        static const std::wstring family = []() -> std::wstring {
            IDWriteFactory* factory = FontManager::Instance().GetFactory();
            if (factory) {
                ComPtr<IDWriteFontCollection> coll;
                if (SUCCEEDED(factory->GetSystemFontCollection(&coll)) && coll) {
                    UINT32 index = 0; BOOL exists = FALSE;
                    if (SUCCEEDED(coll->FindFamilyName(L"Segoe Fluent Icons", &index, &exists)) && exists)
                        return L"Segoe Fluent Icons";
                }
            }
            return L"Segoe MDL2 Assets";
        }();
        return family;
    }

    // ---- 图标枚举：枚举值 = 字体码点（括号内为 MDL2 Assets 名称，便于对照/查图）----
    enum class Icon : unsigned short {
        None = 0x0000,

        // 常规操作
        Add = 0xE710,          // Add
        Remove = 0xE738,       // Remove
        Delete = 0xE74D,       // Delete
        Edit = 0xE70F,         // Edit
        Save = 0xE74E,         // Save
        Open = 0xE8E5,         // OpenFile
        Copy = 0xE8C8,         // Copy
        Cut = 0xE8C6,          // Cut
        Paste = 0xE77F,        // Paste
        Undo = 0xE7A7,         // Undo
        Redo = 0xE7A6,         // Redo
        Refresh = 0xE72C,      // Refresh
        Search = 0xE721,       // Search
        Filter = 0xE71C,       // Filter
        Settings = 0xE713,     // Settings
        More = 0xE712,         // More
        Close = 0xE8BB,        // ChromeClose
        Cancel = 0xE711,       // Cancel
        Check = 0xE73E,        // CheckMark
        Share = 0xE72D,        // Share
        Download = 0xE896,     // Download
        Upload = 0xE898,       // Upload
        Link = 0xE71B,         // Link
        Attach = 0xE723,       // Attach
        Send = 0xE724,         // Send
        Pin = 0xE718,          // Pin
        Sort = 0xE8CB,         // Sort
        Sync = 0xE895,         // Sync

        // 导航
        Home = 0xE80F,         // Home
        Back = 0xE72B,         // Back
        Forward = 0xE72A,      // Forward
        ChevronDown = 0xE70D,  // ChevronDown
        ChevronUp = 0xE70E,    // ChevronUp
        ChevronLeft = 0xE76B,  // ChevronLeft
        ChevronRight = 0xE76C, // ChevronRight
        GlobalNav = 0xE700,    // GlobalNavButton（汉堡菜单）
        AllApps = 0xE71D,      // AllApps
        Zoom = 0xE71E,         // Zoom

        // 状态 / 提示
        Info = 0xE946,         // Info
        Warning = 0xE7BA,      // Warning
        Error = 0xE783,        // ErrorBadge
        Success = 0xE930,      // Completed
        Help = 0xE897,         // Help
        Lock = 0xE72E,         // Lock
        Unlock = 0xE785,       // Unlock
        View = 0xE890,         // View（眼睛）

        // 对象
        Person = 0xE77B,       // Contact
        Mail = 0xE715,         // Mail
        Phone = 0xE717,        // Phone
        Calendar = 0xE787,     // Calendar
        Clock = 0xE823,        // Clock
        Folder = 0xE8B7,       // Folder
        File = 0xE7C3,         // Page
        Image = 0xE8B9,        // Picture
        Favorite = 0xE734,     // FavoriteStar
        FavoriteFill = 0xE735, // FavoriteStarFill
        Play = 0xE768,         // Play
        Pause = 0xE769,        // Pause
        Stop = 0xE71A,         // Stop
        Volume = 0xE767,       // Volume
    };

    // 取字形字符串（单码点）
    inline std::wstring IconGlyph(Icon icon) {
        unsigned short code = (unsigned short)icon;
        if (code == 0) return std::wstring();
        return std::wstring(1, (wchar_t)code);
    }

    // ---------- 标签（支持对齐、换行/省略号，最终修正版） ----------
    struct LabelRun {
        std::wstring text;
        std::optional<FontSpec> font;
        Color color = Color(0.0f, 0.0f, 0.0f, 0.0f);
        bool underline = false;
    };


} // namespace ZufyUI
