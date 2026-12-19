#pragma once
#include "ZufyUI/core/Signals.h"

namespace ZufyUI {

    // ========== 字体管理 ==========
    struct FontSpec {
        std::wstring familyName = L"Segoe UI";
        float size = 14.0f;
        DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL;
        DWRITE_FONT_STYLE style = DWRITE_FONT_STYLE_NORMAL;
        DWRITE_FONT_STRETCH stretch = DWRITE_FONT_STRETCH_NORMAL;
        std::wstring locale = L"en-us";

        bool operator==(const FontSpec& other) const {
            return familyName == other.familyName &&
                size == other.size &&
                weight == other.weight &&
                style == other.style &&
                stretch == other.stretch &&
                locale == other.locale;
        }
        bool operator!=(const FontSpec& other) const { return !(*this == other); }
    };

    // ============================ 主题（语义色板 + 字体） ============================
    // 按“角色”而非控件命名：换肤/深色/高对比度只需换一套 Theme，控件取色走 Role。
    enum class ThemeRole : int {
        Text, TextSecondary, TextDisabled, TextOnAccent,
        Surface, SurfaceAlt, SurfaceRaised, Backdrop, Overlay,
        Control, ControlHover, ControlPressed, ControlDisabled,
        Accent, AccentHover, AccentPressed,
        Border, Divider, FocusRing, Selection,
        ScrollTrack, ScrollThumb, ScrollThumbHover,
        Danger, Warning, Success, Info,
        Shadow,
        Count
    };

    struct Theme {
        Color colors[(int)ThemeRole::Count];
        FontSpec font, fontCaption, fontMono;
        float cornerRadius = 8.0f;
        float surfaceOpacity = 0.40f;
        bool  isDark = false;
        std::wstring name;

        Theme() { for (int i = 0; i < (int)ThemeRole::Count; ++i) colors[i] = Color(0, 0, 0, 1); }
        Color Get(ThemeRole r) const { return colors[(int)r]; }
        void  Set(ThemeRole r, Color c) { colors[(int)r] = c; }

        static Theme Light();
        static Theme Dark();
        static Theme HighContrast();
    };

    inline Theme Theme::Light() {
        Theme t; t.isDark = false; t.name = L"Light";
        // 基准 = ListView 调色（调得最好的一套）；相近同义色已合并
        t.Set(ThemeRole::Text,           Color::FromArgb(255, 0, 0, 0));        // list text #000000
        t.Set(ThemeRole::TextSecondary,  Color::FromArgb(255, 90, 90, 90));     // #5A5A5A（合并 #5C5C5C/#737373）
        t.Set(ThemeRole::TextDisabled,   Color::FromArgb(255, 150, 150, 150));  // #969696（合并 #999999 文字/#A0A0A0）
        t.Set(ThemeRole::TextOnAccent,   Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::Surface,        Color::FromArgb(255, 255, 255, 255));  // list bg #FFFFFF
        t.Set(ThemeRole::SurfaceAlt,     Color::FromArgb(255, 243, 243, 243));  // 控件底（合并 #F5F5F5/#F3F3F3）
        t.Set(ThemeRole::SurfaceRaised,  Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::Backdrop,       Color::FromArgb(255, 255, 255, 255));  // 窗口/背景基色：浅色=纯白
        t.Set(ThemeRole::Overlay,        Color::FromArgb(60, 0, 0, 0));
        t.Set(ThemeRole::Control,        Color::FromArgb(255, 243, 243, 243));  // #F3F3F3（合并 #F2F2F2）
        t.Set(ThemeRole::ControlHover,   Color::FromArgb(255, 230, 230, 230));  // list hover #E6E6E6
        t.Set(ThemeRole::ControlPressed, Color::FromArgb(255, 214, 214, 214));  // #D6D6D6（合并 #D2D2D2/#D9D9D9）
        t.Set(ThemeRole::ControlDisabled,Color::FromArgb(255, 237, 237, 237));  // #EDEDED（合并 #E0E0E0/#EEEEEE）
        t.Set(ThemeRole::Accent,         Color::FromArgb(255, 0, 120, 214));    // list indicator #0078D6（合并 #0078D4/#0078D7）
        t.Set(ThemeRole::AccentHover,    Color::FromArgb(255, 26, 140, 228));   // #1A8CE4
        t.Set(ThemeRole::AccentPressed,  Color::FromArgb(255, 0, 90, 170));     // #005AAA（合并 #0064B4）
        t.Set(ThemeRole::Border,         Color::FromArgb(255, 153, 153, 153));  // list border #999999（合并 #9E9E9E/#8C8C8C）
        t.Set(ThemeRole::Divider,        Color::FromArgb(255, 204, 204, 204));  // #CCCCCC（网格/分隔，合并 #C8C8C8/#D1D1D1）
        t.Set(ThemeRole::FocusRing,      Color::FromArgb(255, 0, 120, 214));
        t.Set(ThemeRole::Selection,      Color::FromArgb(255, 178, 217, 255));  // list selected #B2D9FF
        t.Set(ThemeRole::ScrollTrack,    Color::FromArgb(204, 230, 230, 230));  // list scroll track #E6E6E6 a204
        t.Set(ThemeRole::ScrollThumb,    Color::FromArgb(230, 128, 128, 128));  // list thumb #808080 a230
        t.Set(ThemeRole::ScrollThumbHover, Color::FromArgb(255, 76, 76, 76));   // #4C4C4C
        t.Set(ThemeRole::Danger,         Color::FromArgb(255, 196, 43, 28));    // #C42B1C（合并 #CC2121/#DB3333/#DC2828）
        t.Set(ThemeRole::Warning,        Color::FromArgb(255, 224, 152, 20));   // #E09814
        t.Set(ThemeRole::Success,        Color::FromArgb(255, 16, 124, 16));    // #107C10
        t.Set(ThemeRole::Info,           Color::FromArgb(255, 0, 120, 214));
        t.Set(ThemeRole::Shadow,         Color::FromArgb(56, 0, 0, 0));       // 浅色：淡黑影
        return t;
    }

    inline Theme Theme::Dark() {
        Theme t; t.isDark = true; t.name = L"Dark";
        t.Set(ThemeRole::Text, Color::FromArgb(255, 235, 235, 235));
        t.Set(ThemeRole::TextSecondary, Color::FromArgb(255, 178, 178, 178));
        t.Set(ThemeRole::TextDisabled, Color::FromArgb(255, 120, 120, 120));
        t.Set(ThemeRole::TextOnAccent, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::Surface, Color::FromArgb(255, 32, 32, 32));
        t.Set(ThemeRole::SurfaceAlt, Color::FromArgb(255, 43, 43, 43));
        t.Set(ThemeRole::SurfaceRaised, Color::FromArgb(255, 50, 50, 50));
        t.Set(ThemeRole::Backdrop, Color::FromArgb(255, 0, 0, 0));   // 深色=纯黑
        t.Set(ThemeRole::Overlay, Color::FromArgb(120, 0, 0, 0));
        t.Set(ThemeRole::Control, Color::FromArgb(255, 58, 58, 58));
        t.Set(ThemeRole::ControlHover, Color::FromArgb(255, 74, 74, 74));
        t.Set(ThemeRole::ControlPressed, Color::FromArgb(255, 90, 90, 90));
        t.Set(ThemeRole::ControlDisabled, Color::FromArgb(255, 48, 48, 48));
        t.Set(ThemeRole::Accent, Color::FromArgb(255, 76, 194, 255));
        t.Set(ThemeRole::AccentHover, Color::FromArgb(255, 110, 205, 255));
        t.Set(ThemeRole::AccentPressed, Color::FromArgb(255, 40, 160, 220));
        t.Set(ThemeRole::Border, Color::FromArgb(255, 90, 90, 90));
        t.Set(ThemeRole::Divider, Color::FromArgb(255, 70, 70, 70));
        t.Set(ThemeRole::FocusRing, Color::FromArgb(255, 76, 194, 255));
        t.Set(ThemeRole::Selection, Color::FromArgb(255, 38, 79, 120));
        t.Set(ThemeRole::ScrollTrack, Color::FromArgb(200, 60, 60, 60));
        t.Set(ThemeRole::ScrollThumb, Color::FromArgb(230, 130, 130, 130));
        t.Set(ThemeRole::ScrollThumbHover, Color::FromArgb(255, 180, 180, 180));
        t.Set(ThemeRole::Danger, Color::FromArgb(255, 255, 99, 71));
        t.Set(ThemeRole::Warning, Color::FromArgb(255, 255, 185, 0));
        t.Set(ThemeRole::Success, Color::FromArgb(255, 108, 203, 95));
        t.Set(ThemeRole::Info, Color::FromArgb(255, 76, 194, 255));
        t.Set(ThemeRole::Shadow, Color::FromArgb(150, 0, 0, 0));   // 深色：黑影更重才有层次
        return t;
    }

    inline Theme Theme::HighContrast() {
        Theme t; t.isDark = true; t.name = L"HighContrast"; t.cornerRadius = 0.0f; t.surfaceOpacity = 1.0f;   // 扁平、不透明
        t.Set(ThemeRole::Text, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::TextSecondary, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::TextDisabled, Color::FromArgb(255, 160, 160, 160));
        t.Set(ThemeRole::TextOnAccent, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::Surface, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::SurfaceAlt, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::SurfaceRaised, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::Backdrop, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::Overlay, Color::FromArgb(160, 0, 0, 0));
        t.Set(ThemeRole::Control, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::ControlHover, Color::FromArgb(255, 40, 40, 40));
        t.Set(ThemeRole::ControlPressed, Color::FromArgb(255, 60, 60, 60));
        t.Set(ThemeRole::ControlDisabled, Color::FromArgb(255, 20, 20, 20));
        t.Set(ThemeRole::Accent, Color::FromArgb(255, 255, 255, 0));
        t.Set(ThemeRole::AccentHover, Color::FromArgb(255, 255, 255, 0));
        t.Set(ThemeRole::AccentPressed, Color::FromArgb(255, 220, 220, 0));
        t.Set(ThemeRole::Border, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::Divider, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::FocusRing, Color::FromArgb(255, 255, 255, 0));
        t.Set(ThemeRole::Selection, Color::FromArgb(255, 255, 255, 0));
        t.Set(ThemeRole::ScrollTrack, Color::FromArgb(255, 0, 0, 0));
        t.Set(ThemeRole::ScrollThumb, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::ScrollThumbHover, Color::FromArgb(255, 255, 255, 255));
        t.Set(ThemeRole::Danger, Color::FromArgb(255, 255, 120, 120));   // 亮红（黑底可读）
        t.Set(ThemeRole::Warning, Color::FromArgb(255, 255, 255, 0));    // 黄
        t.Set(ThemeRole::Success, Color::FromArgb(255, 128, 255, 128));  // 亮绿
        t.Set(ThemeRole::Info, Color::FromArgb(255, 128, 192, 255));     // 亮蓝
        t.Set(ThemeRole::Shadow, Color::FromArgb(255, 0, 0, 0));         // 高对比：纯黑实影
        return t;
    }

    struct FontSpecHash {
        size_t operator()(const FontSpec& spec) const {
            size_t h = std::hash<std::wstring>()(spec.familyName);
            h ^= std::hash<float>()(spec.size) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<int>()((int)spec.weight) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<int>()((int)spec.style) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<int>()((int)spec.stretch) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<std::wstring>()(spec.locale) + 0x9e3779b9 + (h << 6) + (h >> 2);
            return h;
        }
    };

    // 全局字体管理器：单例，持有唯一的 DWriteFactory 和 IDWriteTextFormat 缓存
    // 全局文本布局缓存 key：文本 + 格式 + 量化后的宽高（0.5 DIP）+ noWrap + mode(0=原始,1=显示)
    struct TextLayoutKey {
        std::wstring text; const void* fmt; int w2, h2; bool noWrap; int mode;
        int hAlign = 0, vAlign = 0, ls2 = 0, maxLines = 0;   // mode=2（带对齐/行距/多行装饰）用
        bool operator==(const TextLayoutKey& o) const {
            return fmt == o.fmt && w2 == o.w2 && h2 == o.h2 && noWrap == o.noWrap && mode == o.mode &&
                hAlign == o.hAlign && vAlign == o.vAlign && ls2 == o.ls2 && maxLines == o.maxLines && text == o.text;
        }
    };
    struct TextLayoutKeyHash {
        size_t operator()(const TextLayoutKey& k) const {
            size_t h = std::hash<std::wstring>{}(k.text);
            h ^= std::hash<const void*>{}(k.fmt) + 0x9e3779b9u + (h << 6) + (h >> 2);
            h ^= (size_t)(k.w2 * 73856093) ^ (size_t)(k.h2 * 19349663) ^ (size_t)(k.noWrap ? 1 : 0) ^ (size_t)(k.mode * 83492791);
            h ^= (size_t)(k.hAlign * 2654435761u) ^ (size_t)(k.vAlign * 40503)
               ^ (size_t)(k.ls2 * 2246822519u) ^ (size_t)(k.maxLines * 3266489917u);
            return h;
        }
    };

    class FontManager {
    public:
        static FontManager& Instance() {
            static FontManager instance;
            return instance;
        }

        IDWriteFactory* GetFactory() {
            std::call_once(factoryOnce_, [this]() {
                DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), &dwriteFactory_);
            });
            return dwriteFactory_.Get();
        }

        // 按 spec 获取共享的 IDWriteTextFormat（带缓存）
        // Install an application-owned DirectWrite collection once, before any
        // format/layout is created. The collection is AddRef'ed internally.
        // Returns false if a cache already exists or a collection is installed.
        bool SetAppFontCollection(IDWriteFontCollection* collection) {
            if (!collection) return false;
            std::lock_guard<std::mutex> lock(mtx_);
            if (appFontCollection_ || !formatCache_.empty() || !layoutCache_.empty()) return false;
            appFontCollection_ = collection;
            return true;
        }

        IDWriteTextFormat* GetFormat(const FontSpec& spec) {
            ComPtr<IDWriteFontCollection> appCollection;
            {
                std::lock_guard<std::mutex> lock(mtx_);
                auto it = formatCache_.find(spec);
                if (it != formatCache_.end()) return it->second.Get();
                if (appFontCollection_) {
                    UINT32 index = 0; BOOL exists = FALSE;
                    if (SUCCEEDED(appFontCollection_->FindFamilyName(spec.familyName.c_str(), &index, &exists)) && exists)
                        appCollection = appFontCollection_;
                }
            }
            IDWriteFactory* factory = GetFactory();
            if (!factory) return nullptr;

            ComPtr<IDWriteTextFormat> fmt;
            HRESULT hr = factory->CreateTextFormat(
                spec.familyName.c_str(), appCollection.Get(),
                spec.weight, spec.style, spec.stretch,
                spec.size, spec.locale.c_str(), &fmt);
            if (FAILED(hr) || !fmt) return nullptr;

            fmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

            std::lock_guard<std::mutex> lock(mtx_);
            auto ins = formatCache_.emplace(spec, std::move(fmt));   // 并发下保留先到的
            return ins.first->second.Get();
        }

        // ---- 全局文本布局缓存（跨所有控件共享，避免每帧每单元格 CreateTextLayout）----
        // 返回值是**强引用 ComPtr**：调用方持有期间，即使该条目随后被 FIFO 淘汰，layout 对象也不会失效
        //（裸借用 + 有界淘汰 = 悬垂；这是之前崩溃的根因，返回值类型已从裸指针改为 ComPtr）。
        // 缓存对象**只读**：调用方不得再对返回的 layout 做 SetTextAlignment/SetLineSpacing/SetTrimming。
        // formatCache_ 永不淘汰 → 同一 FontSpec 永远返回同一 IDWriteTextFormat*。
        ComPtr<IDWriteTextLayout> GetRawLayout(const std::wstring& text, IDWriteTextFormat* fmt,
            float maxWidth, float maxHeight, bool noWrap) {
            return GetOrCreate(text, fmt, maxWidth, maxHeight, noWrap, 0);
        }
        // 显示布局：按【原文本】缓存截断后的最终 layout（命中即跳过整段截断计算）
        ComPtr<IDWriteTextLayout> GetDisplayLayout(const std::wstring& origText, IDWriteTextFormat* fmt,
            float maxWidth, float maxHeight, bool noWrap) {
            if (!fmt || origText.empty() || maxWidth <= 0.0f || maxHeight <= 0.0f) return nullptr;
            std::lock_guard<std::mutex> lock(mtx_);
            auto it = layoutCache_.find(Key(origText, fmt, maxWidth, maxHeight, noWrap, 1));
            return (it != layoutCache_.end()) ? it->second : nullptr;
        }
        void CacheDisplayLayout(const std::wstring& origText, IDWriteTextFormat* fmt,
            float maxWidth, float maxHeight, bool noWrap, IDWriteTextLayout* layout) {
            if (!fmt || origText.empty() || !layout) return;
            Store(Key(origText, fmt, maxWidth, maxHeight, noWrap, 1), layout);
        }

        // ---- 带装饰参数的布局缓存（对齐/行距/最大行数都进 key；Label 等走这条）----
        // 返回**共享** layout，调用方不得再 SetTextAlignment/SetLineSpacing/SetTrimming 修改它。
        // 装饰参数用 int 传（调用方枚举值直接转 int：HAlign/VAlign 0=起始、1=中、2=末）。
        ComPtr<IDWriteTextLayout> GetStyledLayout(const std::wstring& text, IDWriteTextFormat* fmt,
            float w, float h, bool noWrap, int hAlign, int vAlign, float lineSpacing, int maxLines) {
            if (!fmt || text.empty() || w <= 0.0f || h <= 0.0f) return nullptr;
            TextLayoutKey key = StyledKey(text, fmt, w, h, noWrap, 2, hAlign, vAlign, lineSpacing, maxLines);
            {
                std::lock_guard<std::mutex> lock(mtx_);
                auto it = layoutCache_.find(key);
                if (it != layoutCache_.end() && it->second) return it->second;
            }
            IDWriteFactory* factory = GetFactory();
            if (!factory) return nullptr;
            ComPtr<IDWriteTextLayout> layout;
            if (FAILED(factory->CreateTextLayout(text.c_str(), (UINT32)text.length(), fmt, w, h, &layout)) || !layout) return nullptr;
            ApplyDecorations(layout.Get(), factory, fmt, noWrap, hAlign, vAlign, lineSpacing, maxLines);
            Store(std::move(key), layout.Get());
            return layout;
        }
        // 显示布局（按【原文本】缓存截断后的结果，含装饰）：命中即跳过整段截断计算
        ComPtr<IDWriteTextLayout> GetStyledDisplayLayout(const std::wstring& origText, IDWriteTextFormat* fmt,
            float w, float h, bool noWrap, int hAlign, int vAlign, float lineSpacing, int maxLines) {
            if (!fmt || origText.empty() || w <= 0.0f || h <= 0.0f) return nullptr;
            std::lock_guard<std::mutex> lock(mtx_);
            auto it = layoutCache_.find(StyledKey(origText, fmt, w, h, noWrap, 3, hAlign, vAlign, lineSpacing, maxLines));
            return (it != layoutCache_.end()) ? it->second : nullptr;
        }
        void CacheStyledDisplayLayout(const std::wstring& origText, IDWriteTextFormat* fmt,
            float w, float h, bool noWrap, int hAlign, int vAlign, float lineSpacing, int maxLines,
            IDWriteTextLayout* layout) {
            if (!fmt || origText.empty() || !layout) return;
            Store(StyledKey(origText, fmt, w, h, noWrap, 3, hAlign, vAlign, lineSpacing, maxLines), layout);
        }

        // 设置全局默认字体，触发 GlobalFontChanged 让所有未覆盖的控件重建
        void SetGlobalFont(const FontSpec& spec) {
            globalFont_ = spec;
            GlobalFontChanged();
        }

        const FontSpec& GetGlobalFont() const { return globalFont_; }

        ZSignal<> GlobalFontChanged;

    private:
        FontManager() = default;
        FontManager(const FontManager&) = delete;
        FontManager& operator=(const FontManager&) = delete;

        TextLayoutKey Key(const std::wstring& text, IDWriteTextFormat* fmt, float w, float h, bool noWrap, int mode) {
            return TextLayoutKey{ text, fmt, (int)std::lround(w * 2.0f), (int)std::lround(h * 2.0f), noWrap, mode };
        }
        TextLayoutKey StyledKey(const std::wstring& text, IDWriteTextFormat* fmt, float w, float h,
            bool noWrap, int mode, int hAlign, int vAlign, float lineSpacing, int maxLines) {
            return TextLayoutKey{ text, fmt, (int)std::lround(w * 2.0f), (int)std::lround(h * 2.0f), noWrap, mode,
                                  hAlign, vAlign, (int)std::lround(lineSpacing * 100.0f), maxLines };
        }
        static void ApplyDecorations(IDWriteTextLayout* layout, IDWriteFactory* factory, IDWriteTextFormat* fmt,
            bool noWrap, int hAlign, int vAlign, float lineSpacing, int maxLines) {
            if (!layout) return;
            layout->SetWordWrapping(noWrap ? DWRITE_WORD_WRAPPING_NO_WRAP : DWRITE_WORD_WRAPPING_WRAP);
            if (lineSpacing > 0.0f)
                layout->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, lineSpacing, lineSpacing * 0.8f);
            if (maxLines > 0) {
                DWRITE_LINE_METRICS lm{};
                UINT32 lc = 0;
                layout->GetLineMetrics(&lm, 1, &lc);
                float lh = lm.height > 0 ? lm.height : layout->GetFontSize() * 1.4f;
                layout->SetMaxHeight(maxLines * lh);
                ComPtr<IDWriteInlineObject> trimmingSign;
                if (SUCCEEDED(factory->CreateEllipsisTrimmingSign(fmt, &trimmingSign))) {
                    DWRITE_TRIMMING trimming{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                    layout->SetTrimming(&trimming, trimmingSign.Get());
                }
            }
            switch (hAlign) {
            case 1:  layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);   break;
            case 2:  layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING); break;
            default: layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);  break;
            }
            switch (vAlign) {
            case 1:  layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); break;
            case 2:  layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);    break;
            default: layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);   break;
            }
        }
        void Store(TextLayoutKey key, IDWriteTextLayout* layout) {
            if (!layout) return;
            std::lock_guard<std::mutex> lock(mtx_);
            auto exist = layoutCache_.find(key);
            if (exist != layoutCache_.end()) { exist->second = layout; return; }   // 已存在：覆盖，不 push fifo（防 map/fifo 不同步）
            if (layoutCache_.size() >= kLayoutCacheMax) {   // 有界：一次淘汰最旧的 1/4
                size_t toDrop = layoutCache_.size() / 4 + 1;
                for (size_t i = 0; i < toDrop && !layoutFifo_.empty(); ++i) {
                    layoutCache_.erase(layoutFifo_.front());
                    layoutFifo_.pop_front();
                }
            }
            layoutCache_[key] = layout;              // ComPtr 赋值会 AddRef
            layoutFifo_.push_back(std::move(key));
        }
        ComPtr<IDWriteTextLayout> GetOrCreate(const std::wstring& text, IDWriteTextFormat* fmt,
            float w, float h, bool noWrap, int mode) {
            if (!fmt || text.empty() || w <= 0.0f || h <= 0.0f) return nullptr;
            TextLayoutKey key = Key(text, fmt, w, h, noWrap, mode);
            {
                std::lock_guard<std::mutex> lock(mtx_);
                auto it = layoutCache_.find(key);
                if (it != layoutCache_.end() && it->second) return it->second;
            }
            IDWriteFactory* factory = GetFactory();
            if (!factory) return nullptr;
            ComPtr<IDWriteTextLayout> layout;
            if (FAILED(factory->CreateTextLayout(text.c_str(), (UINT32)text.length(), fmt, w, h, &layout)) || !layout) return nullptr;
            if (noWrap) layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            Store(std::move(key), layout.Get());
            return layout;
        }

        ComPtr<IDWriteFactory> dwriteFactory_;
        ComPtr<IDWriteFontCollection> appFontCollection_;
        std::once_flag factoryOnce_;
        mutable std::mutex mtx_;   // 保护 formatCache_ / layoutCache_ / layoutFifo_（防未来跨线程调用）
        std::unordered_map<FontSpec, ComPtr<IDWriteTextFormat>, FontSpecHash> formatCache_;   // 契约：永不淘汰
        // 全局文本布局缓存（跨控件共享；有界 FIFO）
        static constexpr size_t kLayoutCacheMax = 400;
        std::unordered_map<TextLayoutKey, ComPtr<IDWriteTextLayout>, TextLayoutKeyHash> layoutCache_;
        std::deque<TextLayoutKey> layoutFifo_;
        FontSpec globalFont_;
    };

} // namespace ZufyUI
