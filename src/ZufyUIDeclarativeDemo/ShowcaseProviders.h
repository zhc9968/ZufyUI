#pragma once
// Showcase StyleProvider implementations ported verbatim from src/demo/ZufyUI.cpp
// so the declarative demo exercises the same Vendor / Gallery paint resources.

    inline Color WithAlpha(Color color, float alpha) {
        color.a = alpha;
        return color;
    }

    enum class ShowcaseMode { Gallery, Vendor };

    struct ShowcasePalette {
        Color text;
        Color textSecondary;
        Color textDisabled;
        Color onAccent;
        Color surface;
        Color surfaceRaised;
        Color surfaceAlt;
        Color control;
        Color controlHover;
        Color controlPressed;
        Color controlDisabled;
        Color accent;
        Color accentHover;
        Color accentPressed;
        Color selection;
        Color border;
        Color divider;
        Color gradientA;
        Color gradientB;

        static ShowcasePalette Get(ShowcaseMode mode, bool dark) {
            ShowcasePalette p{};
            if (mode == ShowcaseMode::Gallery && !dark) {
                p.text = Color::FromArgb(255, 24, 35, 45);
                p.textSecondary = Color::FromArgb(255, 70, 82, 94);
                p.textDisabled = Color::FromArgb(255, 128, 143, 156);
                p.onAccent = Color::FromArgb(255, 255, 255, 255);
                p.surface = Color::FromArgb(132, 255, 255, 255);
                p.surfaceRaised = Color::FromArgb(142, 255, 255, 255);
                p.surfaceAlt = Color::FromArgb(136, 232, 238, 243);
                p.control = Color::FromArgb(156, 229, 236, 242);
                p.controlHover = Color::FromArgb(188, 211, 225, 236);
                p.controlPressed = Color::FromArgb(226, 184, 206, 223);
                p.controlDisabled = Color::FromArgb(164, 229, 236, 242);
                p.accent = Color::FromArgb(255, 0, 85, 104);
                p.accentHover = Color::FromArgb(255, 0, 103, 121);
                p.accentPressed = Color::FromArgb(255, 0, 62, 80);
                p.selection = Color::FromArgb(235, 197, 226, 235);
                p.border = Color::FromArgb(112, 111, 133, 149);
                p.divider = Color::FromArgb(180, 209, 220, 228);
                p.gradientA = p.accent;
                p.gradientB = p.accentHover;
            }
            else if (mode == ShowcaseMode::Gallery) {
                p.text = Color::FromArgb(255, 243, 245, 247);
                p.textSecondary = Color::FromArgb(255, 197, 206, 215);
                p.textDisabled = Color::FromArgb(255, 126, 143, 156);
                p.onAccent = Color::FromArgb(255, 8, 37, 47);
                p.surface = Color::FromArgb(130, 37, 49, 60);
                p.surfaceRaised = Color::FromArgb(142, 38, 51, 63);
                p.surfaceAlt = Color::FromArgb(136, 55, 70, 83);
                p.control = Color::FromArgb(156, 56, 72, 86);
                p.controlHover = Color::FromArgb(188, 72, 94, 112);
                p.controlPressed = Color::FromArgb(228, 50, 68, 82);
                p.controlDisabled = Color::FromArgb(150, 55, 70, 83);
                p.accent = Color::FromArgb(255, 121, 213, 238);
                p.accentHover = Color::FromArgb(255, 158, 231, 248);
                p.accentPressed = Color::FromArgb(255, 83, 184, 210);
                p.selection = Color::FromArgb(228, 60, 99, 115);
                p.border = Color::FromArgb(105, 107, 131, 149);
                p.divider = Color::FromArgb(170, 71, 87, 100);
                p.gradientA = p.accent;
                p.gradientB = p.accentHover;
            }
            else if (!dark) {
                p.text = Color::FromArgb(255, 27, 35, 84);
                p.textSecondary = Color::FromArgb(255, 71, 85, 105);
                p.textDisabled = Color::FromArgb(255, 128, 143, 166);
                p.onAccent = Color::FromArgb(255, 255, 255, 255);
                p.surface = Color::FromArgb(136, 255, 255, 255);
                p.surfaceRaised = Color::FromArgb(148, 255, 255, 255);
                p.surfaceAlt = Color::FromArgb(142, 238, 244, 255);
                p.control = Color::FromArgb(160, 228, 237, 252);
                p.controlHover = Color::FromArgb(190, 218, 231, 250);
                p.controlPressed = Color::FromArgb(225, 196, 215, 247);
                p.controlDisabled = Color::FromArgb(150, 228, 237, 252);
                p.accent = Color::FromArgb(255, 79, 70, 229);
                p.accentHover = Color::FromArgb(255, 99, 92, 238);
                p.accentPressed = Color::FromArgb(255, 63, 55, 201);
                p.selection = Color::FromArgb(226, 224, 231, 255);
                p.border = Color::FromArgb(132, 118, 105, 240);
                p.divider = Color::FromArgb(176, 214, 222, 239);
                p.gradientA = Color::FromArgb(255, 79, 70, 229);
                p.gradientB = Color::FromArgb(255, 14, 165, 233);
            }
            else {
                p.text = Color::FromArgb(255, 238, 242, 255);
                p.textSecondary = Color::FromArgb(255, 190, 203, 225);
                p.textDisabled = Color::FromArgb(255, 118, 133, 158);
                p.onAccent = Color::FromArgb(255, 255, 255, 255);
                p.surface = Color::FromArgb(136, 28, 37, 58);
                p.surfaceRaised = Color::FromArgb(148, 32, 43, 66);
                p.surfaceAlt = Color::FromArgb(144, 45, 59, 84);
                p.control = Color::FromArgb(162, 52, 68, 96);
                p.controlHover = Color::FromArgb(192, 68, 88, 122);
                p.controlPressed = Color::FromArgb(225, 46, 61, 88);
                p.controlDisabled = Color::FromArgb(148, 52, 68, 96);
                p.accent = Color::FromArgb(255, 129, 140, 248);
                p.accentHover = Color::FromArgb(255, 160, 169, 255);
                p.accentPressed = Color::FromArgb(255, 102, 113, 226);
                p.selection = Color::FromArgb(226, 58, 72, 113);
                p.border = Color::FromArgb(110, 128, 144, 255);
                p.divider = Color::FromArgb(170, 68, 83, 113);
                p.gradientA = Color::FromArgb(255, 129, 140, 248);
                p.gradientB = Color::FromArgb(255, 56, 189, 248);
            }
            return p;
        }
    };

    class ShowcaseStyleProvider final : public StyleProvider {
    public:
        explicit ShowcaseStyleProvider(ShowcaseMode mode) : mode_(mode) {}

        std::wstring Name() const override {
            return mode_ == ShowcaseMode::Gallery
                ? L"ZufyUI.Gallery"
                : L"ZufyUI.VendorGradient";
        }

        StyleSnapshot ResolveResources(const StyleQuery& query) const override {
            const auto p = ShowcasePalette::Get(mode_, query.dark);
            StyleSnapshot style;
            style.name = Name();
            const auto fill = [&](Color color) { return StyleFill::Solid(color); };
            const auto emphasis = [&](bool hover = false, bool pressed = false) {
                if (mode_ == ShowcaseMode::Gallery)
                    return StyleFill::Solid(pressed ? p.accentPressed
                        : (hover ? p.accentHover : p.accent));
                const Color a = pressed ? WithAlpha(p.gradientA, 1.0f)
                    : (hover ? p.accentHover : p.gradientA);
                const Color b = pressed ? WithAlpha(p.gradientB, 0.84f)
                    : (hover ? Color::FromArgb(255, 56, 189, 248) : p.gradientB);
                return StyleFill::Linear(0.0f, 0.0f, 1.0f, 1.0f,
                    { { 0.0f, a }, { 1.0f, b } });
            };
            const auto set = [&](uint64_t key, StyleValue value) {
                style.values[key] = std::move(value);
            };

            // Shared typography and state colors. Structure backgrounds are
            // deliberately not assigned here: every meaningful background is
            // opt-in below so Page/Shell can reveal the window backdrop.
            set(StyleTokens::TextColor, p.text);
            set(StyleTokens::TextColorSecondary, p.textSecondary);
            set(StyleTokens::TextColorDisabled, p.textDisabled);
            set(StyleTokens::TextColorHover, p.text);
            set(StyleTokens::TextColorSelected, p.text);
            set(StyleTokens::BorderColor, p.border);
            set(StyleTokens::BorderColorHover, p.accent);
            set(StyleTokens::BorderColorFocus, p.accent);
            set(StyleTokens::BorderWidth, 0.0f);
            set(StyleTokens::Opacity, 1.0f);
            set(StyleTokens::RowHoverFill, fill(p.controlHover));
            set(StyleTokens::RowSelectedFill, fill(p.selection));
            set(StyleTokens::RowBackgroundFill, StyleFill::None());
            set(StyleTokens::HeaderBackgroundFill, fill(p.surfaceAlt));
            set(StyleTokens::GridLineColor, p.divider);
            set(StyleTokens::IndicatorFill, p.accent);
            set(StyleTokens::CaretColor, p.text);
            set(StyleTokens::ScrollTrackFill, fill(WithAlpha(p.textSecondary, 0.16f)));
            set(StyleTokens::ScrollThumbFill, WithAlpha(p.textSecondary, 0.72f));
            set(StyleTokens::ScrollThumbFillHover, p.accent);

            const auto type = query.controlType;
            if (type == L"Page" || type == L"Container" || type == L"ScrollViewer" ||
                type == L"SplitView" || type == L"HwndView") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::CornerRadius, StyleCorners(0.0f));
            }
            else if (type == L"Button") {
                set(StyleTokens::BackgroundFill, emphasis());
                set(StyleTokens::BackgroundFillHover, emphasis(true));
                set(StyleTokens::BackgroundFillPressed, emphasis(false, true));
                set(StyleTokens::BackgroundFillSelected, emphasis(false, true));
                set(StyleTokens::BackgroundFillDisabled, fill(p.controlDisabled));
                set(StyleTokens::TextColor, p.onAccent);
                set(StyleTokens::TextColorDisabled, p.textDisabled);
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
            }
            else if (type == L"TextBox" || type == L"ComboBox") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceAlt));
                set(StyleTokens::BackgroundFillHover, fill(p.controlHover));
                set(StyleTokens::BackgroundFillPressed, fill(p.controlPressed));
                Color textSelection = p.accent;
                textSelection.a = 0.28f;
                set(StyleTokens::BackgroundFillSelected, fill(textSelection));
                set(StyleTokens::BackgroundFillFocus, fill(p.surfaceRaised));
                Color invalid = Theme::Light().Get(ThemeRole::Danger);
                invalid.a = 0.14f;
                set(StyleTokens::BackgroundFillInvalid, fill(invalid));
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
                set(StyleTokens::TextColor, p.text);
                set(StyleTokens::TextColorSecondary, p.textSecondary);
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"TextEdit") {
                set(StyleTokens::BackgroundFill, fill(p.surface));
                set(StyleTokens::BorderColor, p.border);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
            }
            else if (type == L"SettingsList") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BorderWidth, 0.0f);
            }
            else if (type == L"Card") {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surfaceRaised, 1.0f)));
                set(StyleTokens::BackgroundFillHover, fill(WithAlpha(p.controlHover, 0.92f)));
                set(StyleTokens::BackgroundFillPressed, fill(p.controlPressed));
                set(StyleTokens::BorderColor, WithAlpha(p.divider, 0.42f));
                set(StyleTokens::BorderColorHover, p.accent);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(12.0f));
            }
            else if (type == L"ListView") {
                const bool navigation = std::find(query.classes.begin(), query.classes.end(),
                    L"navigation") != query.classes.end();
                set(StyleTokens::BackgroundFill,
                    navigation ? StyleFill::None() : fill(WithAlpha(p.surface, 1.0f)));
                set(StyleTokens::BorderColor, p.border);
                set(StyleTokens::BorderWidth, navigation ? 0.0f : 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(navigation ? 0.0f : 8.0f));
                set(StyleTokens::RowHoverFill, fill(navigation
                    ? WithAlpha(p.controlHover, 0.54f) : p.controlHover));
                set(StyleTokens::RowSelectedFill, fill(navigation ? p.selection
                    : WithAlpha(p.selection, 0.82f)));
                set(StyleTokens::RowAlternateFill, fill(WithAlpha(p.surfaceAlt, 0.42f)));
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"TableView" || type == L"TreeView") {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surface, 1.0f)));
                set(StyleTokens::BorderColor, p.border);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(8.0f));
                set(StyleTokens::RowHoverFill, fill(p.controlHover));
                set(StyleTokens::RowSelectedFill, fill(WithAlpha(p.selection, 0.82f)));
                set(StyleTokens::RowAlternateFill, fill(WithAlpha(p.surfaceAlt, 0.42f)));
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"ToggleSwitch") {
                set(StyleTokens::BackgroundFill, fill(p.control));
                set(StyleTokens::BackgroundFillHover, fill(p.controlHover));
                set(StyleTokens::BackgroundFillSelected, emphasis());
                set(StyleTokens::BackgroundFillDisabled, fill(p.controlDisabled));
                set(StyleTokens::ThumbFill, fill(p.surfaceRaised));
                set(StyleTokens::ThumbFillHover, fill(p.surfaceRaised));
            }
            else if (type == L"ProgressBar" || type == L"Slider") {
                set(StyleTokens::TrackFill, fill(p.surfaceAlt));
                set(StyleTokens::FillFill, emphasis());
                set(StyleTokens::ThumbFill, fill(p.surfaceRaised));
                set(StyleTokens::ThumbFillHover, fill(p.surfaceRaised));
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"ProgressRing") {
                set(StyleTokens::IndicatorFill, emphasis());
                set(StyleTokens::TrackFill, fill(p.surfaceAlt));
            }
            else if (type == L"CheckBox") {
                set(StyleTokens::CheckFill, p.accent);
                set(StyleTokens::CheckMarkColor, p.onAccent);
                set(StyleTokens::BackgroundFillHover, fill(p.controlHover));
            }
            else if (type == L"RadioButton") {
                set(StyleTokens::IndicatorFill, p.accent);
                set(StyleTokens::BackgroundFillHover, fill(p.controlHover));
                set(StyleTokens::BackgroundFillSelected, StyleFill::None());
            }
            else if (type == L"NumberBox") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceAlt));
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"TabView") {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surface, 1.0f)));
                set(StyleTokens::BorderColor, p.divider);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
                set(StyleTokens::BackgroundFillHover, fill(p.controlHover));
                set(StyleTokens::BackgroundFillSelected, fill(p.selection));
                set(StyleTokens::IndicatorFill, p.accent);
            }
            else if (type == L"Expander") {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surface, 1.0f)));
                set(StyleTokens::BorderColor, p.divider);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(12.0f));
            }
            else if (type == L"ExpanderHeader") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BackgroundFillHover, fill(WithAlpha(p.controlHover, 0.54f)));
                set(StyleTokens::CornerRadius, StyleCorners(10.0f));
            }
            else if (type == L"Drawer") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BorderWidth, 0.0f);
            }
            else if (type == L"MenuBar") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::TextColor, p.text);
                set(StyleTokens::RowHoverFill, fill(WithAlpha(p.controlHover, 0.62f)));
                set(StyleTokens::RowSelectedFill, fill(WithAlpha(p.selection, 0.82f)));
                set(StyleTokens::CornerRadius, StyleCorners(5.0f));
            }
            else if (type == L"StatusBar") {
                // Keep the Fluent surface fill: StatusBar Draw multiplies it
                // by the active large-surface opacity so Acrylic remains visible.
                set(StyleTokens::TextColor, p.textSecondary);
                set(StyleTokens::GridLineColor, p.divider);
            }
            else if (type == L"TitleBar") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BorderWidth, 0.0f);
                set(StyleTokens::CornerRadius, StyleCorners(0.0f));
                set(StyleTokens::TextColor, p.text);
            }
            else if (type == L"CaptionButton") {
                const auto* caption = dynamic_cast<const CaptionButton*>(query.element);
                const bool close = caption && caption->GetKind() == CaptionButton::Kind::Close;
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::BackgroundFillHover, fill(close
                    ? Color::FromArgb(255, 196, 43, 28) : WithAlpha(p.controlHover, 0.72f)));
                set(StyleTokens::BackgroundFillPressed, fill(close
                    ? Color::FromArgb(255, 177, 36, 24) : p.controlPressed));
                set(StyleTokens::BackgroundFillSelected, fill(WithAlpha(p.controlHover, 0.72f)));
                set(StyleTokens::TextColor, p.text);
                set(StyleTokens::TextColorHover, close ? p.onAccent : p.text);
                set(StyleTokens::TextColorDisabled, p.textDisabled);
            }
            else if (type == L"Menu" || type == L"Tooltip") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceRaised));
                set(StyleTokens::BorderColor, p.border);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(type == L"Menu" ? 10.0f : 8.0f));
                set(StyleTokens::RowHoverFill, fill(p.controlHover));
                set(StyleTokens::RowSelectedFill, fill(p.selection));
                set(StyleTokens::GridLineColor, p.divider);
            }
            else if (type == L"MessageBox") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceRaised));
                set(StyleTokens::BorderColor, p.divider);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(0.0f));
            }
            else if (type == L"Chart") {
                set(StyleTokens::AxisColor, p.border);
                set(StyleTokens::GridLineColor, WithAlpha(p.divider, 0.56f));
                set(StyleTokens::ChartLabelColor, p.textSecondary);
                set(StyleTokens::ChartValueColor, p.textSecondary);
                set(StyleTokens::ReferenceLineColor, p.accent);
                set(StyleTokens::ReferenceLineColorSecondary, p.textSecondary);
            }

            if (type == L"ListView" &&
                (query.part == L"row" || query.part == L"row.alternate")) {
                // 导航外框透明且无圆角，但行是高亮部件，必须保留内收圆角。
                set(StyleTokens::CornerRadius, StyleCorners(7.0f));
            }
            else if (type == L"CheckBox" && query.part == L"root") {
                set(StyleTokens::CornerRadius, StyleCorners(4.0f));
            }
            else if (type == L"ComboBox" && query.part == L"dropdown") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceRaised));
                set(StyleTokens::BorderColor, p.border);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(11.0f));
            }
            else if (type == L"ComboBox" && query.part == L"dropdown.item") {
                set(StyleTokens::BackgroundFill, StyleFill::None());
                set(StyleTokens::RowHoverFill, fill(WithAlpha(p.controlHover, 0.76f)));
                set(StyleTokens::RowSelectedFill, fill(p.selection));
                set(StyleTokens::CornerRadius, StyleCorners(6.0f));
            }
            else if (type == L"TextEdit" && query.part == L"gutter") {
                set(StyleTokens::BackgroundFill, fill(p.surfaceAlt));
            }
            else if (type == L"TextEdit" && query.part == L"selection") {
                set(StyleTokens::BackgroundFillSelected, fill(p.selection));
            }
            else if (type == L"TextEdit" && query.part == L"current-line") {
                set(StyleTokens::BackgroundFillHover, fill(WithAlpha(p.controlHover, 0.46f)));
            }
            else if (type == L"TabView" && query.part == L"header") {
                set(StyleTokens::HeaderBackgroundFill, StyleFill::None());
                set(StyleTokens::CornerRadius, StyleCorners(0.0f));
            }
            else if (type == L"TabView" && query.part == L"content") {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surface, 1.0f)));
            }
            else if (type == L"Drawer" && (query.part == L"panel" || query.part == L"content-border")) {
                set(StyleTokens::BackgroundFill, fill(WithAlpha(p.surfaceRaised, 1.0f)));
                set(StyleTokens::BorderColor, p.divider);
                set(StyleTokens::BorderWidth, 1.0f);
                set(StyleTokens::CornerRadius, StyleCorners(12.0f));
            }
            else if (type == L"Menu" && query.part == L"separator") {
                set(StyleTokens::GridLineColor, p.divider);
            }
            else if (type == L"Menu" && query.part == L"item") {
                set(StyleTokens::CornerRadius, StyleCorners(6.0f));
            }

            return style;
        }

        StyleSnapshot ResolveState(const StyleQuery& query) const override {
            const auto p = ShowcasePalette::Get(mode_, query.dark);
            StyleSnapshot style;
            style.name = Name();
            if ((query.controlType == L"TextBox" || query.controlType == L"TextEdit") &&
                HasStyleState(query.state, StyleState::Focused)) {
                style.values[StyleTokens::BorderColor] = p.accent;
                style.values[StyleTokens::BorderWidth] = 1.0f;
            }
            if (HasStyleState(query.state, StyleState::Invalid)) {
                style.values[StyleTokens::BorderColor] = Theme::Light().Get(ThemeRole::Danger);
                style.values[StyleTokens::BorderWidth] = 1.0f;
            }
            return style;
        }

    private:
        ShowcaseMode mode_;
    };

    inline std::shared_ptr<StyleProvider> MakeShowcaseProvider(bool gallery) {
        return std::make_shared<ShowcaseStyleProvider>(
            gallery ? ShowcaseMode::Gallery : ShowcaseMode::Vendor);
    }
