// ============================================================================
// src/tests/modules/test_style_safety.cpp -- StyleProvider v2 and community safety boundaries
// Shares test_pch.h and test_harness.h with the other module test executables.
// ============================================================================
#include "test_pch.h"
#include "test_harness.h"

static void test_community_safety_layer() {
    {
        auto first = std::make_shared<ColumnBox>();
        auto second = std::make_shared<ColumnBox>();
        auto child = std::make_shared<Label>(L"owned");
        first->AddChild(child);
        first->AddChild(child);
        second->AddChild(child);
        first->RefreshChildren();
        second->RefreshChildren();
        CHECK(first->GetChildren().size() == 1);
        CHECK(second->GetChildren().empty());
        CHECK(child->GetParent() == first.get());
        auto left = std::make_shared<ColumnBox>();
        auto right = std::make_shared<ColumnBox>();
        left->AddChild(right);
        right->AddChild(left);
        CHECK(left->GetParent() == nullptr);
        CHECK(right->GetChildren().empty());

        first->AddChild(second);
        second->AddChild(first);
        CHECK(first->GetParent() == nullptr);
        CHECK(second->GetChildren().empty());

        auto host = std::make_shared<Label>(L"host");
        auto a = std::make_shared<Label>(L"a");
        auto b = std::make_shared<Label>(L"b");
        host->AddChild(a);
        host->AddChild(a);
        CHECK(a->GetParent() == host.get());
        CHECK(b->GetParent() == nullptr);
        host->AddChild(host);
        CHECK(host->GetChildCount() == 1);

        auto container = std::make_shared<Card>();
        auto oldContent = std::make_shared<Label>(L"old");
        auto newContent = std::make_shared<Label>(L"new");
        container->SetContent(oldContent);
        first->AddChild(newContent);
        container->SetContent(newContent);
        CHECK(container->GetContent() == oldContent);
        CHECK(oldContent->GetParent() == container.get());
        CHECK(newContent->GetParent() == first.get());
    }

    {
        auto button = std::make_shared<Button>(L"delete");
        Button* raw = button.get();
        int clicks = 0;
        button->Clicked.connect([&]() {
            ++clicks;
            button.reset();
        });
        raw->OnMouseDown(4.0f, 4.0f);
        raw->OnMouseUp(4.0f, 4.0f);
        CHECK(clicks == 1);
        CHECK(button == nullptr);
    }
    {
        Button button(L"once");
        int clicks = 0;
        button.Clicked.connect([&clicks]() { ++clicks; });
        button.OnMouseDown(4.0f, 4.0f);
        button.OnMouseDown(4.0f, 4.0f);
        button.OnMouseUp(4.0f, 4.0f);
        CHECK(clicks == 1);
        button.SetCheckable(true);
        button.AccessibilityInvoke();
        CHECK(button.IsChecked());
        CHECK(clicks == 2);
    }
    {
        Button button(L"repeat");
        int clicks = 0;
        button.Clicked.connect([&clicks]() { ++clicks; });
        button.SetAutoRepeat(true, 1.0f);
        button.OnMouseDown(4.0f, 4.0f);
        CHECK(button.HasActiveAnimation());
        Sleep(20);
        button.UpdateAnimation(0.01f);
        CHECK(clicks == 1);
        button.OnMouseUp(4.0f, 4.0f);
        Sleep(20);
        button.UpdateAnimation(0.01f);
        CHECK(clicks == 2);
        CHECK(!button.HasActiveAnimation());
    }

    {
        auto menu = std::make_shared<Menu>();
        int toggles = 0;
        menu->AddCheckItemCb(L"weak", false, [&toggles](bool value) { if (value) ++toggles; });
        std::weak_ptr<MenuItem> weakItem = menu->items.front();
        menu->items.front()->checked = true;
        menu->items.front()->Clicked.Fire();
        CHECK(toggles == 1);
        menu->items.clear();
        menu.reset();
        CHECK(weakItem.expired());
    }
    {
        auto check = std::make_shared<CheckBox>();
        check->Toggled.connect([&check](bool) { check.reset(); });
        check->SetChecked(true);
        CHECK(check == nullptr);

        auto slider = std::make_shared<Slider>();
        slider->ValueChanged.connect([&slider](float) { slider.reset(); });
        slider->SetValue(42.0f);
        CHECK(slider == nullptr);

        auto combo = std::make_shared<ComboBox>();
        combo->SetItems({ L"one", L"two" });
        combo->SelectionChanged.connect([&combo](int) {
            combo->SetItems({ L"replacement" });
            combo.reset();
        });
        combo->SetSelectedIndex(1);
        CHECK(combo == nullptr);
    }
    {
        Button button;
        button.SetDropItems({ L"one", L"two" }, 1);
        CHECK(button.GetDropSelectedIndex() == 1);
        CHECK(button.GetDropSelectedText() == L"two");
        CHECK(button.GetText() == L"two");
        button.GetDropMenu()->items.erase(button.GetDropMenu()->items.begin());
        CHECK(button.GetDropSelectedIndex() == 0);
        CHECK(button.GetDropSelectedText() == L"two");
        int selected = -1;
        button.DropSelected.connect([&selected](int index) { selected = index; });
        auto item = button.GetDropMenu()->items[0];
        item->checked = true;
        item->Clicked.Fire();
        CHECK(selected == 0);
        CHECK(button.GetText() == L"two");
    }

    {
        NumberBox box;
        std::weak_ptr<TextBox> weakText = box.GetTextBox();
        box.GetTextBox()->SetText(L"not-a-number");
        box.GetTextBox()->Blur();
        CHECK(box.IsError());
        CHECK(box.GetValue() == 0.0);
        auto text = box.GetTextBox();
        box.ResetToDefault();
        CHECK(!box.IsError());
        CHECK(text->GetText() == L"0");
        box.SetRange(0.0, 23.0);
        text->SetText(L"99");
        CHECK(box.IsError());
        text->Blur();
        CHECK(box.IsError() && box.GetValue() == 0.0 && text->GetText() == L"99");
        text->SetText(L"23");
        CHECK(!box.IsError());
        text->Blur();
        CHECK(!box.IsError() && box.GetValue() == 23.0 && text->GetText() == L"23");
    }
    {
        std::weak_ptr<TextBox> weakText;
        auto box = std::make_shared<NumberBox>();
        auto keptText = box->GetTextBox();
        weakText = keptText;
        box.reset();
        CHECK(!weakText.expired());
        CHECK(keptText->GetParent() == nullptr);
        keptText->SetText(L"123");
    }
    {
        TextBox text;
        std::wstring value(L"a");
        value.push_back(0xD83D);
        value.push_back(0xDE00);
        value.push_back(L'b');
        text.SetMaxLength(2);
        text.SetText(value);
        CHECK(text.GetText() == L"a");
        text.SetMaxLength(3);
        text.SetText(value);
        CHECK(text.GetText().size() == 3);
        CHECK(text.GetText()[1] == 0xD83D);
        CHECK(text.GetText()[2] == 0xDE00);
    }

    {
        DragDataBuilder invalid;
        invalid.AddText(std::wstring(L"a\0b", 3));
        invalid.AddFiles({});
        invalid.AddFiles({ L"" });
        invalid.AddFiles({ std::wstring(L"a\0b", 3) });
        CHECK(invalid.Empty());

        DragDataBuilder valid;
        valid.AddText(L"hello");
        auto object = valid.Build();
        DragData data(object.Get());
        CHECK(data.HasText());
        CHECK(data.GetText() == L"hello");
    }

    {
        PageHost host;
        auto p0 = std::make_shared<Page>();
        auto p1 = std::make_shared<Page>();
        host.AddPage(p0);
        host.AddPage(p1);
        CHECK(p0->IsVisible());
        CHECK(!p1->IsVisible());
        host.SetCurrentIndexInstant(1);
        CHECK(!p0->IsVisible());
        CHECK(p1->IsVisible());
        host.NavigateTo(0);
        CHECK(p0->IsVisible());
        CHECK(p1->IsVisible());
        host.UpdateAnimation(10.0f);
        CHECK(p0->IsVisible());
        CHECK(!p1->IsVisible());
    }
    {
        // Randomized ownership pressure: every operation must preserve a single-parent,
        // acyclic forest and no parent may contain duplicate child entries.
        std::mt19937 rng(0xC0FFEEu);
        std::vector<std::shared_ptr<ColumnBox>> boxes;
        for (int i = 0; i < 48; ++i) boxes.push_back(std::make_shared<ColumnBox>());
        int accepted = 0, rejected = 0;
        for (int step = 0; step < 1500; ++step) {
            size_t p = rng() % boxes.size();
            size_t c = rng() % boxes.size();
            if (p == c) continue;
            bool createsCycle = false;
            for (UIElement* ancestor = boxes[p].get(); ancestor; ancestor = ancestor->GetParent())
                if (ancestor == boxes[c].get()) { createsCycle = true; break; }
            const bool canAttach = boxes[c]->GetParent() == nullptr &&
                boxes[c]->GetWindow() == nullptr && !createsCycle;
            UIElement* parentBefore = boxes[c]->GetParent();
            boxes[p]->AddChild(boxes[c]);
            if (canAttach) ++accepted; else ++rejected;
            if (canAttach) CHECK(boxes[c]->GetParent() == boxes[p].get());
            else CHECK(boxes[c]->GetParent() == parentBefore);
            if ((step % 7) == 0 && boxes[c]->GetParent() == boxes[p].get()) {
                boxes[p]->RemoveChild(boxes[c]);
                CHECK(boxes[c]->GetParent() == nullptr);
            }
            UIElement* cursor = boxes[c].get();
            for (int depth = 0; cursor && depth <= (int)boxes.size(); ++depth)
                cursor = cursor->GetParent();
            CHECK(cursor == nullptr);
        }
        CHECK(accepted > 0);
        CHECK(rejected > 0);
        for (auto& box : boxes) box->RefreshChildren();
        for (auto& box : boxes) {
            std::unordered_set<UIElement*> members;
            for (UIElement* child : box->GetChildren())
                CHECK(members.insert(child).second);
        }
    }
    {
        // Button callback stress: delete the button from every third activation.
        for (int i = 0; i < 500; ++i) {
            auto button = std::make_shared<Button>(L"stress");
            Button* raw = button.get();
            int clicks = 0;
            button->Clicked.connect([&]() {
                ++clicks;
                if (i % 3 == 0) button.reset();
            });
            raw->OnMouseDown(4.0f, 4.0f);
            raw->OnMouseUp(4.0f, 4.0f);
            CHECK(clicks == 1);
            CHECK((button == nullptr) == (i % 3 == 0));
        }
    }
    {
        // Menu callback graph stress: weak item capture must not keep 500 menus alive.
        std::vector<std::weak_ptr<MenuItem>> weakItems;
        for (int i = 0; i < 500; ++i) {
            auto menu = std::make_shared<Menu>();
            menu->AddCheckItemCb(L"item", false, [](bool) {});
            weakItems.push_back(menu->items.front());
        }
        for (const auto& item : weakItems) CHECK(item.expired());
    }
    {
        // TextBox limits must never leave an unpaired UTF-16 surrogate at either edge.
        std::mt19937 rng(0x51A7u);
        auto wellFormed = [](const std::wstring& s) {
            for (size_t i = 0; i < s.size(); ++i) {
                if (detail::IsHighSurrogate(s[i])) {
                    if (i + 1 >= s.size() || !detail::IsLowSurrogate(s[i + 1])) return false;
                    ++i;
                }
                else if (detail::IsLowSurrogate(s[i])) return false;
            }
            return true;
        };
        for (int i = 0; i < 600; ++i) {
            std::wstring value;
            const int n = (int)(rng() % 14);
            for (int k = 0; k < n; ++k) {
                switch (rng() % 6) {
                case 0: value.push_back(0xD83D); value.push_back(0xDE00); break;
                case 1: value.push_back((wchar_t)(L'A' + rng() % 26)); break;
                case 2: value.push_back(L'\r'); break;
                case 3: value.push_back(L'\n'); break;
                case 4: value.push_back((wchar_t)(L'a' + rng() % 26)); break;
                default: value.push_back((wchar_t)(L'0' + rng() % 10)); break;
                }
            }
            TextBox box;
            box.SetMaxLength((int)(rng() % 12));
            box.SetText(value);
            CHECK(wellFormed(box.GetText()));
            CHECK(box.GetMaxLength() < 0 || box.GetText().size() <= (size_t)box.GetMaxLength());
        }
    }
    {
        // NumberBox parser pressure: malformed strings retain the previous valid value.
        NumberBox box(7.0);
        box.SetRange(-10.0, 10.0);
        const std::vector<std::wstring> invalid = {
            L"", L"-", L"+", L".", L"1.2.3", L" 1", L"1 ", L"nan", L"inf", L"1e2"
        };
        for (const auto& text : invalid) {
            const double before = box.GetValue();
            box.GetTextBox()->SetText(text);
            box.GetTextBox()->Blur();
            CHECK(box.IsError());
            CHECK(box.GetValue() == before);
        }
        for (const auto& text : { L"3", L"-2.5", L"+4.25" }) {
            box.GetTextBox()->SetText(text);
            box.GetTextBox()->Blur();
            CHECK(!box.IsError());
            CHECK(std::isfinite(box.GetValue()));
            CHECK(box.GetValue() >= -10.0 && box.GetValue() <= 10.0);
        }
        std::mt19937 rng(0xBADF00Du);
        const wchar_t alphabet[] = L"0123456789+-.eEnNaAiIfF ";
        for (int i = 0; i < 1200; ++i) {
            std::wstring text;
            const int n = (int)(rng() % 10);
            for (int k = 0; k < n; ++k) text.push_back(alphabet[rng() % (sizeof(alphabet) / sizeof(alphabet[0]) - 1)]);
            box.GetTextBox()->SetText(text);
            box.GetTextBox()->Blur();
            CHECK(std::isfinite(box.GetValue()));
            CHECK(box.GetValue() >= -10.0 && box.GetValue() <= 10.0);
        }
    }
    {
        // COM SetData(..., fRelease=TRUE): even unsupported-format errors transfer and release ownership.
        struct ReleaseProbe final : IUnknown {
            std::atomic<ULONG> refs{ 1 };
            std::atomic<bool>* released;
            HGLOBAL handle;
            ReleaseProbe(std::atomic<bool>* flag, HGLOBAL h) : released(flag), handle(h) {}
            ~ReleaseProbe() { if (handle) GlobalFree(handle); }
            HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void** out) override {
                if (out) *out = nullptr;
                return E_NOINTERFACE;
            }
            ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
            ULONG STDMETHODCALLTYPE Release() override {
                ULONG left = --refs;
                if (!left) {
                    released->store(true, std::memory_order_release);
                    delete this;
                }
                return left;
            }
        };
        DragDataBuilder builder;
        builder.AddText(L"payload");
        ComPtr<IDataObject> object = builder.Build();
        CHECK(object != nullptr);
        std::atomic<bool> released{ false };
        HGLOBAL handle = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(DWORD));
        CHECK(handle != nullptr);
        auto* probe = new ReleaseProbe(&released, handle);
        STGMEDIUM medium{};
        medium.tymed = TYMED_HGLOBAL;
        medium.hGlobal = handle;
        medium.pUnkForRelease = probe;
        FORMATETC unsupported{ (CLIPFORMAT)RegisterClipboardFormatW(L"ZufyUI.UnsupportedTestFormat"),
            nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
        CHECK(object->SetData(&unsupported, &medium, TRUE) == E_NOTIMPL);
        CHECK(released.load(std::memory_order_acquire));
        CHECK(object->SetData(&unsupported, nullptr, TRUE) == E_INVALIDARG);

        auto rejected = [&](FORMATETC* format, TYMED storageType, SIZE_T bytes) {
            released.store(false, std::memory_order_release);
            handle = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, bytes);
            CHECK(handle != nullptr);
            probe = new ReleaseProbe(&released, handle);
            medium = {};
            medium.tymed = storageType;
            medium.hGlobal = handle;
            medium.pUnkForRelease = probe;
            const HRESULT hr = object->SetData(format, &medium, TRUE);
            CHECK(FAILED(hr));
            CHECK(released.load(std::memory_order_acquire));
        };
        rejected(nullptr, TYMED_HGLOBAL, sizeof(DWORD));
        FORMATETC wrongTymed = unsupported;
        wrongTymed.tymed = TYMED_ISTREAM;
        rejected(&wrongTymed, TYMED_HGLOBAL, sizeof(DWORD));
        rejected(&unsupported, TYMED_HGLOBAL, sizeof(BYTE));

        released.store(false, std::memory_order_release);
        handle = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(DWORD));
        CHECK(handle != nullptr);
        probe = new ReleaseProbe(&released, handle);
        medium = {};
        medium.tymed = TYMED_HGLOBAL;
        medium.hGlobal = handle;
        medium.pUnkForRelease = probe;
        CHECK(object->SetData(&unsupported, &medium, FALSE) == E_NOTIMPL);
        CHECK(!released.load(std::memory_order_acquire));
        ReleaseStgMedium(&medium);
        CHECK(released.load(std::memory_order_acquire));

        released.store(false, std::memory_order_release);
        handle = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(DWORD));
        CHECK(handle != nullptr);
        if (DWORD* value = static_cast<DWORD*>(GlobalLock(handle))) {
            *value = DROPEFFECT_MOVE;
            GlobalUnlock(handle);
        }
        probe = new ReleaseProbe(&released, handle);
        medium = {};
        medium.tymed = TYMED_HGLOBAL;
        medium.hGlobal = handle;
        medium.pUnkForRelease = probe;
        FORMATETC performed{ (CLIPFORMAT)RegisterClipboardFormatW(CFSTR_PERFORMEDDROPEFFECT),
            nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
        CHECK(object->SetData(&performed, &medium, TRUE) == S_OK);
        CHECK(released.load(std::memory_order_acquire));
        CHECK(builder.PerformedEffect() == DROPEFFECT_MOVE);

        released.store(false, std::memory_order_release);
        handle = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(DWORD));
        CHECK(handle != nullptr);
        probe = new ReleaseProbe(&released, handle);
        medium = {};
        medium.tymed = TYMED_HGLOBAL;
        medium.hGlobal = handle;
        medium.pUnkForRelease = probe;
        CHECK(object->SetData(&performed, &medium, FALSE) == S_OK);
        CHECK(!released.load(std::memory_order_acquire));
        ReleaseStgMedium(&medium);
        CHECK(released.load(std::memory_order_acquire));
    }
}

static void test_style_layers_v2() {
    std::printf("StyleProvider v2：资源 / 模板 / 状态三层\n");
    CHECK(std::fabs(Theme::Light().surfaceOpacity - 0.40f) < 0.001f);
    CHECK(std::fabs(Theme::Dark().surfaceOpacity - 0.40f) < 0.001f);
    CHECK(std::fabs(Theme::HighContrast().surfaceOpacity - 1.0f) < 0.001f);
    ThemeManager::SetLightAppTheme();
    {
        StyleSnapshot surfaceStyle;
        surfaceStyle.values[StyleTokens::Opacity] = 0.75f;
        ThemeManager::SetSurfaceOpacity(0.40f);
        CHECK(std::fabs(GetEffectiveSurfacePaintOpacity(surfaceStyle) - 0.30f) < 0.001f);
        surfaceStyle.values[StyleTokens::SurfaceOpacity] = 0.80f;
        CHECK(std::fabs(GetEffectiveSurfacePaintOpacity(surfaceStyle) - 0.60f) < 0.001f);
    }
    ThemeManager::SetSurfaceOpacity(0.65f);
    CHECK(std::fabs(ThemeManager::GetSurfaceOpacity() - 0.65f) < 0.001f);
    ThemeManager::SetLightAppTheme();

    StyleSnapshot defaults;
    defaults.values[StyleTokens::BackgroundFill] =
        StyleFill::Solid(Color::FromArgb(255, 10, 20, 30));
    defaults.values[StyleTokens::BackgroundFillHover] =
        StyleFill::Solid(Color::FromArgb(255, 20, 30, 40));
    defaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
    defaults.values[StyleTokens::TextColor] = Color::FromArgb(255, 240, 240, 240);

    Window window;
    Button button;
    auto fluent = window.ResolveStyle(&button, L"root", StyleState::Normal, defaults);
    CHECK(fluent.name == L"ZufyUI.Fluent");
    CHECK(fluent.GetFill(StyleTokens::BackgroundFill, StyleFill::None()).kind == StyleFill::Kind::Solid);
    CHECK(std::fabs(fluent.GetCorners(StyleTokens::CornerRadius, StyleCorners(0.0f)).topLeft - 4.0f) < 0.001f);
    CHECK(fluent.GetColor(StyleTokens::TextColor, Color(0, 0, 0, 0)).a > 0.99f);

    auto provider = std::make_shared<StyleSheetProvider>();
    auto& resource = provider->AddResourceRule(L"Button");
    resource.classes = { L"vendor" };
    resource.SetCorners(StyleTokens::CornerRadius, StyleCorners(11.0f));

    auto& hover = provider->AddRule(L"Button");
    hover.classes = { L"vendor" };
    hover.requiredState = StyleState::Hover;
    hover.SetFill(StyleTokens::BackgroundFillHover,
        StyleFill::Solid(Color::FromArgb(255, 200, 40, 50)));

    button.AddStyleClass(L"vendor");
    window.SetStyleProvider(provider);

    auto normal = window.ResolveStyle(&button, L"root", StyleState::Normal, defaults);
    CHECK(std::fabs(normal.GetCorners(StyleTokens::CornerRadius, StyleCorners(0.0f)).topLeft - 11.0f) < 0.001f);
    auto normalFill = normal.GetFill(StyleTokens::BackgroundFill, StyleFill::None());
    CHECK(normalFill.kind == StyleFill::Kind::Solid);
    CHECK(std::fabs(normalFill.color.r - (10.0f / 255.0f)) < 0.002f);

    auto hoverStyle = window.ResolveStyle(&button, L"root", StyleState::Hover, defaults);
    auto hoverFill = hoverStyle.GetFill(StyleTokens::BackgroundFillHover, StyleFill::None());
    CHECK(hoverFill.kind == StyleFill::Kind::Solid);
    CHECK(std::fabs(hoverFill.color.g - (40.0f / 255.0f)) < 0.002f);
    CHECK(std::fabs(hoverStyle.GetCorners(StyleTokens::CornerRadius, StyleCorners(0.0f)).topLeft - 11.0f) < 0.001f);

    button.SetStyleValue(StyleTokens::TextColor, Color::FromArgb(255, 1, 2, 3));
    auto local = window.ResolveStyle(&button, L"root", StyleState::Normal, defaults);
    auto localText = local.GetColor(StyleTokens::TextColor, Color(0, 0, 0, 0));
    CHECK(std::fabs(localText.r - (1.0f / 255.0f)) < 0.002f);
    CHECK(normal.GetOrigin(StyleTokens::CornerRadius) == StyleValueOrigin::Provider);
    CHECK(local.GetOrigin(StyleTokens::TextColor) == StyleValueOrigin::Element);
    button.SetStyleValueForPart(L"thumb", StyleTokens::TextColor, Color::FromArgb(255, 4, 5, 6));
    auto partOrigin = window.ResolveStyle(&button, L"root", StyleState::Normal, defaults);
    CHECK(partOrigin.GetOrigin(StyleTokens::TextColor) == StyleValueOrigin::Element);
    button.ClearStyleValuesForPart(L"thumb");

    const StyleFill radial = StyleFill::Radial(0.5f, 0.5f, 0.5f, 0.5f, {
        { 0.0f, Color::FromArgb(255, 255, 255, 255) },
        { 1.0f, Color::FromArgb(0, 255, 255, 255) }
    });
    CHECK(radial.kind == StyleFill::Kind::RadialGradient);
    const StyleFill radialHalf = BlendStyleFill(radial, radial, 0.5f);
    CHECK(radialHalf.kind == StyleFill::Kind::RadialGradient);
    CHECK(std::fabs(radialHalf.centerX - 0.5f) < 0.001f);
    auto bitmapFill = StyleFill::Bitmap([](ID2D1RenderTarget*) {
        return ComPtr<ID2D1Bitmap>{};
    });
    CHECK(bitmapFill.kind == StyleFill::Kind::Bitmap);
    auto customFill = StyleFill::Custom([](ID2D1RenderTarget*, const Rect&) {
        return ComPtr<ID2D1Brush>{};
    });
    CHECK(customFill.kind == StyleFill::Kind::Custom);
    auto blendBitmap = BlendStyleFill(bitmapFill, customFill, 0.25f);
    CHECK(blendBitmap.kind == StyleFill::Kind::Bitmap);

    struct CountingProvider final : StyleProvider {
        mutable int resources = 0;
        StyleSnapshot ResolveResources(const StyleQuery&) const override {
            ++resources;
            StyleSnapshot out;
            out.Set(StyleTokens::TextColor, Color::FromArgb(255, 9, 8, 7));
            return out;
        }
    };
    auto counting = std::make_shared<CountingProvider>();
    Window cacheWindow;
    cacheWindow.SetStyleProvider(counting);
    auto cacheA = cacheWindow.ResolveStyle(&button, L"root", StyleState::Normal, defaults);
    auto cacheB = cacheWindow.ResolveStyle(&button, L"root", StyleState::Normal, defaults);
    CHECK(counting->resources == 1);
    CHECK(cacheA.GetColor(StyleTokens::TextColor, Color(0,0,0,0)).r ==
        cacheB.GetColor(StyleTokens::TextColor, Color(0,0,0,0)).r);
    cacheWindow.ResolveStyle(&button, L"root", StyleState::Hover, defaults);
    CHECK(counting->resources == 2);
    button.AddStyleClass(L"cache-key-change");
    cacheWindow.ResolveStyle(&button, L"root", StyleState::Hover, defaults);
    CHECK(counting->resources == 3);
    button.RemoveStyleClass(L"cache-key-change");

    // 第三层：模板 measure / arrange 回调真正进入布局包装器。
    auto callbackTemplate = std::make_shared<ControlTemplate>();
    callbackTemplate->name = L"Callback.Template";
    callbackTemplate->root.measure = [](const TemplateMeasureContext& ctx) {
        return Size(ctx.proposed.width + 17.0f, ctx.proposed.height + 5.0f);
    };
    callbackTemplate->root.arrange = [](const TemplateArrangeContext& ctx) {
        return Rect(ctx.proposed.x + 2.0f, ctx.proposed.y + 3.0f,
            max(0.0f, ctx.proposed.width - 4.0f), max(0.0f, ctx.proposed.height - 6.0f));
    };
    struct TemplateProvider final : StyleProvider {
        std::shared_ptr<const ControlTemplate> value;
        std::shared_ptr<const ControlTemplate> ResolveTemplate(const TemplateQuery&) const override {
            return value;
        }
    };
    auto callbackProvider = std::make_shared<TemplateProvider>();
    callbackProvider->value = callbackTemplate;
    Window callbackWindow;
    callbackWindow.SetStyleProvider(callbackProvider);
    Label callbackElement(L"template");
    Size templateMeasured = ApplyStyleTemplateMeasure(
        &callbackWindow, &callbackElement, Size(80.0f, 30.0f), Size(80.0f, 30.0f));
    CHECK(std::fabs(templateMeasured.width - 97.0f) < 0.001f);
    CHECK(std::fabs(templateMeasured.height - 35.0f) < 0.001f);
    Rect templateProposal =
        ApplyStyleTemplateArrange(&callbackWindow, &callbackElement,
            Size(80.0f, 30.0f), Rect(10.0f, 20.0f, 80.0f, 30.0f));
    CHECK(std::fabs(templateProposal.x - 12.0f) < 0.001f);
    CHECK(std::fabs(templateProposal.width - 76.0f) < 0.001f);

    SplitButton split(L"Save");
    CHECK(!split.GetDropOpenOnClick());
    CHECK(!split.GetDropWriteBack());
    TextBox clearBox;
    clearBox.SetText(L"clear me");
    clearBox.SetClearButtonEnabled(true);
    CHECK(clearBox.IsClearButtonEnabled());
    RangeSlider range(70.0f, 20.0f);
    CHECK(std::fabs(range.GetLowValue() - 20.0f) < 0.001f);
    CHECK(std::fabs(range.GetHighValue() - 70.0f) < 0.001f);
    int rangeChanges = 0;
    range.RangeChanged.connect([&](float, float) { ++rangeChanges; });
    range.SetValue(10.0f, 90.0f);
    CHECK(std::fabs(range.GetLowValue() - 10.0f) < 0.001f);
    CHECK(std::fabs(range.GetHighValue() - 90.0f) < 0.001f);
    CHECK(rangeChanges == 1);
    RangeSlider reversed;
    reversed.SetValue(90.0f, 10.0f);
    CHECK(reversed.GetLowValue() <= reversed.GetHighValue());
    ComboBox previewCombo;
    previewCombo.SetItems({ L"a", L"b", L"c" });
    previewCombo.SetSelectedIndex(0);
    previewCombo.SetPreviewSelection(true);
    int previewChanges = 0;
    previewCombo.SelectionChanged.connect([&](int) { ++previewChanges; });
    previewCombo.SetOpen(true);
    previewCombo.OnKeyDown(VK_DOWN, 0);
    CHECK(previewCombo.GetSelectedIndex() == 1);
    CHECK(previewChanges == 0);
    previewCombo.OnKeyDown(VK_ESCAPE, 0);
    CHECK(previewCombo.GetSelectedIndex() == 0);
    CHECK(!previewCombo.IsExpanded());
    previewCombo.SetOpen(true);
    previewCombo.OnKeyDown(VK_DOWN, 0);
    previewCombo.OnKeyDown(VK_RETURN, 0);
    CHECK(previewCombo.GetSelectedIndex() == 1);
    CHECK(previewChanges == 1);
    CHECK(!previewCombo.IsExpanded());
    ScrollBarStyle barStyle;
    barStyle.width = 13.0f;
    barStyle.minLength = 31.0f;
    barStyle.thumbInset = 2.0f;
    barStyle.cornerRadius = 3.0f;
    ScrollBar styledBar(true);
    styledBar.SetStyle(barStyle);
    CHECK(std::fabs(styledBar.GetStyle().width - 13.0f) < 0.001f);
    CHECK(std::fabs(styledBar.GetStyle().minLength - 31.0f) < 0.001f);
    CHECK(std::fabs(styledBar.GetStyle().thumbInset - 2.0f) < 0.001f);
    ScrollViewer styledViewer;
    styledViewer.SetScrollBarStyle(barStyle);
    CHECK(std::fabs(styledViewer.GetScrollBarStyle().width - 13.0f) < 0.001f);
    button.SetTabIndex(7);
    button.SetTabStop(false);
    button.SetFocusScope(42);
    CHECK(button.GetTabIndex() == 7);
    CHECK(!button.IsTabStop());
    CHECK(button.GetFocusScope() == 42);
    button.SetTabStop(true);
    button.SetFocusScope(0);
    Label richTip(L"tip");
    richTip.SetRichToolTip(L"Title", L"Description");
    CHECK(richTip.GetToolTip() == L"Title");
    CHECK(richTip.GetToolTipDescription() == L"Description");
    TaskbarProgress taskbar;
    CHECK(!taskbar.SetNormal());
    CHECK(!taskbar.SetValue(1, 2));
    CHECK(!taskbar.Clear());
    Card clickCard;
    CHECK(clickCard.DrawsOwnShadow());
    CHECK(clickCard.GetShadowMode() == ShadowMode::Outer);
    Button defaultShadowButton;
    CHECK(defaultShadowButton.GetShadowMode() == ShadowMode::Outer);
    clickCard.SetShadowMode(ShadowMode::OuterInner);
    CHECK(clickCard.GetShadowMode() == ShadowMode::OuterInner);
    CHECK(!clickCard.UseCache());
    clickCard.SetShadow(true);
    CHECK(!clickCard.UseCache());
    clickCard.SetUseCache(true);
    CHECK(clickCard.UseCache());
    clickCard.SetUseCache(false);
    clickCard.SetShadow(false);
    clickCard.SetClickEnabled(true);
    clickCard.Arrange(Rect(0.0f, 0.0f, 180.0f, 100.0f));
    int cardClicks = 0;
    auto cardClick = clickCard.Clicked.connect([&]() { ++cardClicks; });
    CHECK(clickCard.HitTest(30.0f, 20.0f) == &clickCard);
    clickCard.OnMouseEnter();
    clickCard.UpdateAnimation(0.05f);
    CHECK(clickCard.DebugAnimationProgress() > 0.3f);
    clickCard.OnMouseDown(30.0f, 20.0f);
    clickCard.UpdateAnimation(0.01f);
    CHECK(clickCard.DebugPressAnimationProgress() > 0.0f);
    CHECK(clickCard.DebugPressAnimationProgress() < 1.0f);
    clickCard.UpdateAnimation(1.0f);
    CHECK(clickCard.DebugPressAnimationProgress() >= 0.999f);
    clickCard.OnMouseUp(30.0f, 20.0f);
    clickCard.UpdateAnimation(0.01f);
    CHECK(clickCard.DebugPressAnimationProgress() < 1.0f);
    CHECK(cardClicks == 1);
    clickCard.OnMouseDown(30.0f, 20.0f);
    clickCard.OnMouseUp(300.0f, 20.0f);
    CHECK(cardClicks == 1);

    RowBox fittedRow;
    fittedRow.SetFitToAvailable(true);
    fittedRow.SetSpacing(10.0f);
    auto wideA = std::make_shared<Label>(L"A");
    auto wideB = std::make_shared<Label>(L"B");
    wideA->SetWidth(250.0f);
    wideB->SetWidth(250.0f);
    fittedRow.AddChild(wideA);
    fittedRow.AddChild(wideB);
    CHECK(fittedRow.Measure(Size(300.0f, 40.0f)).width <= 300.0f + 0.001f);
    fittedRow.Arrange(Rect(0.0f, 0.0f, 300.0f, 40.0f));
    CHECK(wideA->GetArrangedRect().width + wideB->GetArrangedRect().width <= 290.0f + 0.001f);

    auto fluentTemplate = std::make_shared<ControlTemplate>();
    fluentTemplate->name = L"Fluent.Template";
    fluentTemplate->root.id = L"root";
    auto customTemplate = std::make_shared<ControlTemplate>();
    customTemplate->name = L"Vendor.Template";
    customTemplate->root.id = L"root";
    auto& templateRule = provider->AddRule(L"Button");
    templateRule.classes = { L"vendor" };
    templateRule.part = L"item";
    templateRule.SetTemplate(L"item", customTemplate);

    auto resolvedTemplate = window.ResolveTemplate(
        &button, L"item", StyleState::Normal, fluentTemplate);
    CHECK(resolvedTemplate == customTemplate);
    auto fallbackTemplate = window.ResolveTemplate(
        &button, L"header", StyleState::Normal, fluentTemplate);
    CHECK(fallbackTemplate == fluentTemplate);

    window.ClearStyleProvider();
    auto afterClear = window.ResolveStyle(&button, L"root", StyleState::Normal, defaults);
    auto clearedFill = afterClear.GetFill(StyleTokens::BackgroundFill, StyleFill::None());
    CHECK(clearedFill.kind == StyleFill::Kind::Solid);
    CHECK(std::fabs(clearedFill.color.r - (10.0f / 255.0f)) < 0.002f);

    auto appProvider = std::make_shared<StyleSheetProvider>();
    auto& appResource = appProvider->AddResourceRule(L"Button");
    appResource.SetColor(StyleTokens::TextColor, Color::FromArgb(255, 7, 8, 9));
    button.ClearStyleValue(StyleTokens::TextColor);
    int styleEvents = 0;
    auto styleConnection = UIZSignals::StyleChanged.connect(
        [&](Window*) { ++styleEvents; });
    StyleManager::SetAppProvider(appProvider);
    CHECK(styleEvents == 1);
    auto appStyle = window.ResolveStyle(&button, L"root", StyleState::Normal, defaults);
    auto appText = appStyle.GetColor(StyleTokens::TextColor, Color(0, 0, 0, 0));
    CHECK(std::fabs(appText.g - (8.0f / 255.0f)) < 0.002f);

    window.SetUseAppStyleProvider(false);
    auto noAppStyle = window.ResolveStyle(&button, L"root", StyleState::Normal, defaults);
    auto noAppText = noAppStyle.GetColor(StyleTokens::TextColor, Color(0, 0, 0, 0));
    CHECK(std::fabs(noAppText.g - (8.0f / 255.0f)) > 0.002f);
    window.SetUseAppStyleProvider(true);
    styleConnection.disconnect();
    StyleManager::ClearAppProvider();

    Card card;
    ListView list;
    TableView table;
    TreeView tree;
    CHECK(card.GetStyleControlType() == L"Card");
    CHECK(list.GetStyleControlType() == L"ListView");
    CHECK(table.GetStyleControlType() == L"TableView");
    CHECK(tree.GetStyleControlType() == L"TreeView");

    auto surfaceProvider = std::make_shared<StyleSheetProvider>();
    auto& rowRule = surfaceProvider->AddRule(L"ListView");
    rowRule.part = L"row";
    rowRule.requiredState = StyleState::Hover;
    rowRule.SetFill(StyleTokens::RowHoverFill,
        StyleFill::Solid(Color::FromArgb(255, 33, 44, 55)));
    ListView navigationList;
    navigationList.AddStyleClass(L"navigation");
    auto& navRootRule = surfaceProvider->AddResourceRule(L"ListView");
    navRootRule.classes = { L"navigation" };
    navRootRule.part = L"root";
    navRootRule.SetCorners(StyleTokens::CornerRadius, StyleCorners(0.0f));
    auto& navRowRule = surfaceProvider->AddResourceRule(L"ListView");
    navRowRule.classes = { L"navigation" };
    navRowRule.part = L"row";
    navRowRule.SetCorners(StyleTokens::CornerRadius, StyleCorners(7.0f));

    StyleSnapshot rowDefaults;
    rowDefaults.values[StyleTokens::RowHoverFill] =
        StyleFill::Solid(Color::FromArgb(255, 10, 20, 30));
    rowDefaults.values[StyleTokens::CornerRadius] = StyleCorners(4.0f);
    Window surfaceWindow;
    surfaceWindow.SetStyleProvider(surfaceProvider);
    auto rowStyle = surfaceWindow.ResolveStyle(
        &list, L"row", StyleState::Hover, rowDefaults, 3, -1);
    auto rowFill = rowStyle.GetFill(StyleTokens::RowHoverFill, StyleFill::None());
    CHECK(rowFill.kind == StyleFill::Kind::Solid);
    CHECK(std::fabs(rowFill.color.g - (44.0f / 255.0f)) < 0.002f);
    CHECK(std::fabs(rowStyle.GetCorners(
        StyleTokens::CornerRadius, StyleCorners(0.0f)).topLeft - 4.0f) < 0.001f);
    auto navRowStyle = surfaceWindow.ResolveStyle(
        &navigationList, L"row", StyleState::Hover, rowDefaults, 3, -1);
    CHECK(std::fabs(navRowStyle.GetCorners(
        StyleTokens::CornerRadius, StyleCorners(0.0f)).topLeft - 7.0f) < 0.001f);

    // 圆角背景和边框向元素内部收，不扩大到父容器命中矩形之外。
    const Rect outer(10.0f, 20.0f, 100.0f, 40.0f);
    const Rect inset = InsetRoundedStyleBounds(outer, StyleCorners(8.0f));
    CHECK(std::fabs(inset.x - 10.5f) < 0.001f);
    CHECK(std::fabs(inset.y - 20.5f) < 0.001f);
    CHECK(std::fabs(inset.width - 99.0f) < 0.001f);
    CHECK(std::fabs(inset.height - 39.0f) < 0.001f);
    CHECK(InsetRoundedStyleBounds(outer, StyleCorners(0.0f)).x == outer.x);
    // 胶囊/圆形几何传入大半径时必须在绘制前夹到短边的一半，不能让
    // Direct2D RoundedRect 收到超界半径后产生尖角或透镜形。
    const StyleCorners pill = ClampStyleCorners(
        Rect(0.0f, 0.0f, 80.0f, 6.0f), StyleCorners(999.0f));
    CHECK(std::fabs(pill.topLeft - 3.0f) < 0.001f);
    CHECK(std::fabs(pill.bottomRight - 3.0f) < 0.001f);

    // 弹层没有 UIElement 时也能选择语义化的 Menu / Tooltip 类型。
    auto popupProvider = std::make_shared<StyleSheetProvider>();
    auto& menuItem = popupProvider->AddRule(L"Menu");
    menuItem.part = L"item";
    menuItem.requiredState = StyleState::Hover | StyleState::Selected;
    menuItem.SetFill(StyleTokens::RowHoverFill,
        StyleFill::Solid(Color::FromArgb(255, 12, 34, 56)));
    StyleSnapshot popupDefaults;
    popupDefaults.values[StyleTokens::RowHoverFill] =
        StyleFill::Solid(Color::FromArgb(255, 1, 2, 3));
    Window popupWindow;
    popupWindow.SetStyleProvider(popupProvider);
    auto popupStyle = popupWindow.ResolveStyle(
        nullptr, L"item", StyleState::Hover | StyleState::Selected,
        popupDefaults, 2, -1, L"Menu");
    CHECK(std::fabs(popupStyle.GetFill(
        StyleTokens::RowHoverFill, StyleFill::None()).color.g -
        (34.0f / 255.0f)) < 0.002f);
    auto wrongType = popupWindow.ResolveStyle(
        nullptr, L"item", StyleState::Hover | StyleState::Selected,
        popupDefaults, 2, -1, L"Tooltip");
    CHECK(std::fabs(wrongType.GetFill(
        StyleTokens::RowHoverFill, StyleFill::None()).color.g -
        (2.0f / 255.0f)) < 0.002f);
    // Tooltip 的样式目标可能已在下一帧前脱离窗口；没有有效 Window 时必须
    // 原样回退到控件提供的 Fluent 默认值，不能解引用失效窗口。
    auto detachedTooltipStyle = ResolveElementStyle(
        nullptr, L"root", StyleState::Hover, popupDefaults,
        -1, -1, L"Tooltip");
    CHECK(detachedTooltipStyle.GetFill(
        StyleTokens::RowHoverFill, StyleFill::None()).color.g ==
        popupDefaults.GetFill(StyleTokens::RowHoverFill,
            StyleFill::None()).color.g);

    // 窗口 Provider 覆盖应用 Provider；元素本地值最后覆盖窗口 Provider。
    auto priorityApp = std::make_shared<StyleSheetProvider>();
    priorityApp->AddResourceRule(L"Button").SetColor(
        StyleTokens::TextColor, Color::FromArgb(255, 10, 11, 12));
    auto priorityWindow = std::make_shared<StyleSheetProvider>();
    priorityWindow->AddResourceRule(L"Button").SetColor(
        StyleTokens::TextColor, Color::FromArgb(255, 20, 21, 22));
    StyleManager::SetAppProvider(priorityApp);
    Window priority;
    priority.SetStyleProvider(priorityWindow);
    auto priorityStyle = priority.ResolveStyle(
        &button, L"root", StyleState::Normal, defaults);
    CHECK(std::fabs(priorityStyle.GetColor(
        StyleTokens::TextColor, Color(0, 0, 0, 0)).r -
        (20.0f / 255.0f)) < 0.002f);
    button.SetStyleValue(StyleTokens::TextColor,
        Color::FromArgb(255, 30, 31, 32));
    auto localPriority = priority.ResolveStyle(
        &button, L"root", StyleState::Normal, defaults);
    CHECK(std::fabs(localPriority.GetColor(
        StyleTokens::TextColor, Color(0, 0, 0, 0)).r -
        (30.0f / 255.0f)) < 0.002f);
    button.ClearStyleValue(StyleTokens::TextColor);
    StyleManager::ClearAppProvider();

    // 空 Provider 与内建 Fluent 的基线输出完全等价。
    auto emptyProvider = std::make_shared<StyleSheetProvider>();
    Window emptyWindow;
    emptyWindow.SetStyleProvider(emptyProvider);
    auto emptyStyle = emptyWindow.ResolveStyle(
        &button, L"root", StyleState::Normal, defaults);
    CHECK(emptyStyle.GetFill(StyleTokens::BackgroundFill,
        StyleFill::None()).color.r ==
        fluent.GetFill(StyleTokens::BackgroundFill,
            StyleFill::None()).color.r);
    CHECK(emptyStyle.GetCorners(StyleTokens::CornerRadius,
        StyleCorners(0.0f)).topLeft ==
        fluent.GetCorners(StyleTokens::CornerRadius,
            StyleCorners(0.0f)).topLeft);

    TextBox textBox;
    ComboBox comboBox;
    ToggleSwitch toggle;
    ScrollBar scrollBar(true);
    ScrollViewer scrollViewer;
    ProgressBar progressBar;
    Slider slider;
    CheckBox checkBox;
    RadioButton radioButton;
    TabView tabView;
    ProgressRing ring;
    NumberBox numberBox;
    SplitView splitView;
    Drawer drawer;
    TextEdit textEdit;
    SettingsList settings;
    MenuBar menuBar;
    StatusBar statusBar;
    Page page;
    BarChart barChart;
    PieChart pieChart;
    CHECK(textBox.GetStyleControlType() == L"TextBox");
    CHECK(comboBox.GetStyleControlType() == L"ComboBox");
    CHECK(toggle.GetStyleControlType() == L"ToggleSwitch");
    CHECK(scrollBar.GetStyleControlType() == L"ScrollBar");
    CHECK(scrollViewer.GetStyleControlType() == L"ScrollViewer");
    CHECK(progressBar.GetStyleControlType() == L"ProgressBar");
    CHECK(slider.GetStyleControlType() == L"Slider");
    CHECK(checkBox.GetStyleControlType() == L"CheckBox");
    CHECK(radioButton.GetStyleControlType() == L"RadioButton");
    CHECK(tabView.GetStyleControlType() == L"TabView");
    CHECK(ring.GetStyleControlType() == L"ProgressRing");
    CHECK(numberBox.GetStyleControlType() == L"NumberBox");
    CHECK(splitView.GetStyleControlType() == L"SplitView");
    CHECK(drawer.GetStyleControlType() == L"Drawer");
    CHECK(textEdit.GetStyleControlType() == L"TextEdit");
    CHECK(settings.GetStyleControlType() == L"SettingsList");
    CHECK(menuBar.GetStyleControlType() == L"MenuBar");
    CHECK(statusBar.GetStyleControlType() == L"StatusBar");
    CHECK(page.GetStyleControlType() == L"Page");
    CHECK(barChart.GetStyleControlType() == L"Chart");
    CHECK(pieChart.GetStyleControlType() == L"Chart");

    // ScrollViewer 必须扣除内容自身 Margin；否则带页边距的整页 Column
    // 会稳定多出几十 DIP 的横向滚动范围。
    ScrollViewer marginScroll;
    auto marginBody = std::make_shared<ColumnBox>();
    marginBody->SetMargin(Thickness(20.0f));
    auto wrapped = std::make_shared<Label>(
        L"这是一段会在父容器可用宽度内换行的文本，用来验证内容自身 Margin 不参与横向溢出");
    wrapped->SetTextOverflow(Label::TextOverflow::Wrap);
    wrapped->SetFillWidth(true);
    marginBody->AddChild(wrapped);
    marginScroll.SetContent(marginBody);
    marginScroll.Measure(Size(300.0f, 200.0f));
    marginScroll.Arrange(Rect(0.0f, 0.0f, 300.0f, 200.0f));
    CHECK(!marginScroll.IsHorizontalScrollBarVisible());

    ScrollViewer wideScroll;
    auto wideLabel = std::make_shared<Label>(L"wide");
    wideLabel->SetWidth(500.0f);
    wideScroll.SetContent(wideLabel);
    wideScroll.Measure(Size(300.0f, 200.0f));
    wideScroll.Arrange(Rect(0.0f, 0.0f, 300.0f, 200.0f));
    CHECK(wideScroll.IsHorizontalScrollBarVisible());

    // 指针在滚动条上时，即使父 ScrollViewer 没收到 MouseMove，也必须按
    // 当前滚轮坐标强制滚动对应轴；到达边界返回 false 供窗口继续冒泡。
    ScrollViewer wheelVertical;
    auto tallWheelContent = std::make_shared<Label>(L"tall");
    tallWheelContent->SetWidth(100.0f);
    tallWheelContent->SetHeight(500.0f);
    wheelVertical.SetContent(tallWheelContent);
    wheelVertical.Measure(Size(200.0f, 100.0f));
    wheelVertical.Arrange(Rect(0.0f, 0.0f, 200.0f, 100.0f));
    CHECK(wheelVertical.IsVerticalScrollBarVisible());
    CHECK(wheelVertical.OnMouseWheelAt(198.0f, 50.0f, 0.0f, -1.0f));
    wheelVertical.UpdateAnimation(0.2f);
    CHECK(wheelVertical.GetScrollOffsetY() > 0.0f);
    for (int step = 0; step < 80; ++step) {
        const bool handled = wheelVertical.OnMouseWheelAt(198.0f, 50.0f, 0.0f, -1.0f);
        wheelVertical.UpdateAnimation(1.0f);
        if (!handled) break;
    }
    CHECK(!wheelVertical.OnMouseWheelAt(198.0f, 50.0f, 0.0f, -1.0f));

    ScrollViewer wheelHorizontal;
    auto wideWheelContent = std::make_shared<Label>(L"wide");
    wideWheelContent->SetWidth(500.0f);
    wideWheelContent->SetHeight(40.0f);
    wheelHorizontal.SetVerticalScrollEnabled(false);
    wheelHorizontal.SetHorizontalScrollEnabled(true);
    wheelHorizontal.SetContent(wideWheelContent);
    wheelHorizontal.Measure(Size(200.0f, 100.0f));
    wheelHorizontal.Arrange(Rect(0.0f, 0.0f, 200.0f, 100.0f));
    CHECK(wheelHorizontal.IsHorizontalScrollBarVisible());
    CHECK(wheelHorizontal.OnMouseWheelAt(100.0f, 98.0f, 0.0f, -1.0f));
    wheelHorizontal.UpdateAnimation(0.2f);
    CHECK(wheelHorizontal.GetScrollOffsetX() > 0.0f);

    // 标题栏三件套使用线性进度，圆角固定为 0（绘制路径不向矩形外扩）。
    CaptionButton caption(CaptionButton::Kind::Minimize);
    caption.OnMouseEnter();
    caption.UpdateAnimation(0.01f);
    CHECK(std::fabs(caption.DebugAnimationProgress() - 0.24f) < 0.002f);
    caption.UpdateAnimation(0.01f);
    CHECK(std::fabs(caption.DebugAnimationProgress() - 0.48f) < 0.002f);
}

static void test_status_bar_surface_opacity() {
    std::printf("StatusBar：Fluent fill × large-surface opacity\n");
    const Theme savedTheme = ThemeManager::AppTheme();
    const HRESULT comHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool comOwned = SUCCEEDED(comHr);

    ComPtr<IWICImagingFactory> wic;
    ComPtr<IWICBitmap> bitmap;
    ComPtr<ID2D1Factory> d2d;
    ComPtr<ID2D1RenderTarget> rt;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    CHECK(SUCCEEDED(hr) && wic);
    if (wic) {
        hr = wic->CreateBitmap(96, 28, GUID_WICPixelFormat32bppPBGRA,
            WICBitmapCacheOnLoad, &bitmap);
        CHECK(SUCCEEDED(hr) && bitmap);
    }
    hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
        IID_PPV_ARGS(&d2d));
    CHECK(SUCCEEDED(hr) && d2d);
    if (d2d && bitmap) {
        D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties();
        props.type = D2D1_RENDER_TARGET_TYPE_SOFTWARE;
        props.pixelFormat = D2D1::PixelFormat(
            DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);
        props.dpiX = 96.0f;
        props.dpiY = 96.0f;
        hr = d2d->CreateWicBitmapRenderTarget(bitmap.Get(), props, &rt);
        CHECK(SUCCEEDED(hr) && rt);
    }

    ThemeManager::SetSurfaceOpacity(0.40f);
    bool rendered = false;
    if (rt) {
        StatusBar bar;
        bar.SetWidth(96.0f);
        bar.SetHeight(28.0f);
        bar.SetColors(Color::FromArgb(255, 255, 255, 255),
            Color(0.0f, 0.0f, 0.0f, 0.0f),
            Color(0.0f, 0.0f, 0.0f, 0.0f));
        bar.Measure(Size(96.0f, 28.0f));
        bar.Arrange(Rect(0.0f, 0.0f, 96.0f, 28.0f));
        rt->SetDpi(96.0f, 96.0f);
        rt->BeginDraw();
        rt->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));
        bar.Draw(rt.Get());
        const HRESULT drawHr = rt->EndDraw();
        rendered = SUCCEEDED(drawHr);
    }
    CHECK(rendered);

    BYTE b = 0, g = 0, r = 0, a = 0;
    if (rendered && bitmap) {
        WICRect one{ 48, 14, 1, 1 };
        ComPtr<IWICBitmapLock> lock;
        if (SUCCEEDED(bitmap->Lock(&one, WICBitmapLockRead, &lock)) && lock) {
            UINT stride = 0, size = 0;
            BYTE* data = nullptr;
            lock->GetStride(&stride);
            lock->GetDataPointer(&size, &data);
            if (data && size >= 4) {
                b = data[0]; g = data[1]; r = data[2]; a = data[3];
            }
        }
    }
    // 255 × 0.40 ≈ 102. The status bar must neither stay opaque (255) nor
    // collapse to fully transparent (0). PBGRA stores premultiplied channels.
    CHECK(a >= 96 && a <= 108);
    CHECK(abs((int)b - (int)a) <= 3);
    CHECK(abs((int)g - (int)a) <= 3);
    CHECK(abs((int)r - (int)a) <= 3);

    ThemeManager::SetAppTheme(savedTheme);
    rt.Reset();
    bitmap.Reset();
    d2d.Reset();
    wic.Reset();
    if (comOwned) CoUninitialize();
}

static void test_style_cache_correctness_and_lru() {
    std::printf("StyleProvider cache: progress / backdrop / LRU correctness\n");

    struct ProgressElement final : Label {
        float progress = 0.0f;
        float DebugAnimationProgress() const override { return progress; }
    };
    struct DynamicProvider final : StyleProvider {
        mutable int resources = 0;
        StyleSnapshot ResolveResources(const StyleQuery& query) const override {
            ++resources;
            StyleSnapshot out;
            const float progress = std::isfinite(query.stateProgress)
                ? clamp(query.stateProgress, 0.0f, 1.0f) : 0.0f;
            const float backdrop = static_cast<float>(
                static_cast<unsigned>(query.backdrop) % 16u) / 16.0f;
            out.Set(StyleTokens::TextColor,
                Color(progress, backdrop, query.dpi / 1000.0f, 1.0f));
            return out;
        }
    };

    StyleSnapshot defaults;
    defaults.Set(StyleTokens::TextColor, Color(0, 0, 0, 1));

    auto dynamicProvider = std::make_shared<DynamicProvider>();
    Window animatedWindow;
    animatedWindow.SetStyleProvider(dynamicProvider);
    ProgressElement animated;
    animated.progress = 0.1f;
    auto low = animatedWindow.ResolveStyle(&animated, L"root", StyleState::Hover, defaults);
    CHECK(dynamicProvider->resources == 1);
    CHECK(std::fabs(low.GetColor(StyleTokens::TextColor, Color()).r - 0.1f) < 0.002f);
    CHECK(animatedWindow.GetStyleCacheSize() == 0);   // continuous progress is never cached

    animated.progress = 0.8f;
    auto high = animatedWindow.ResolveStyle(&animated, L"root", StyleState::Hover, defaults);
    CHECK(dynamicProvider->resources == 2);
    CHECK(std::fabs(high.GetColor(StyleTokens::TextColor, Color()).r - 0.8f) < 0.002f);

    animated.progress = 1.0f;
    auto settledA = animatedWindow.ResolveStyle(&animated, L"root", StyleState::Normal, defaults);
    auto settledB = animatedWindow.ResolveStyle(&animated, L"root", StyleState::Normal, defaults);
    CHECK(dynamicProvider->resources == 3);
    CHECK(animatedWindow.GetStyleCacheSize() == 1);
    CHECK(settledA.GetColor(StyleTokens::TextColor, Color()).r ==
        settledB.GetColor(StyleTokens::TextColor, Color()).r);

    animatedWindow.SetBackdrop(Backdrop::Mica, 0x80FFFFFF);
    auto mica = animatedWindow.ResolveStyle(&animated, L"root", StyleState::Normal, defaults);
    CHECK(dynamicProvider->resources == 4);   // backdrop is part of the cache key
    CHECK(std::fabs(mica.GetColor(StyleTokens::TextColor, Color()).g -
        settledA.GetColor(StyleTokens::TextColor, Color()).g) > 0.001f);

    StyleCacheKey keyA;
    StyleCacheKey keyB;
    keyB.dpi = 144;
    CHECK(!(keyA == keyB));
    CHECK(StyleCacheKeyHash{}(keyA) != StyleCacheKeyHash{}(keyB));
    keyB = keyA;
    keyB.stateProgressBits = 0x3F000000u;   // 0.5f
    CHECK(!(keyA == keyB));
    keyB = keyA;
    keyB.backdrop = static_cast<uint32_t>(Backdrop::Acrylic);
    CHECK(!(keyA == keyB));

    auto dpiProvider = std::make_shared<DynamicProvider>();
    Window dpiWindow;
    const bool dpiCreated = dpiWindow.Create(220, 140, L"style-cache-dpi");
    CHECK(dpiCreated);
    if (dpiCreated) {
        dpiWindow.SetStyleProvider(dpiProvider);
        Label dpiElement(L"dpi");
        auto firstDpi = dpiWindow.ResolveStyle(&dpiElement, L"root", StyleState::Normal, defaults);
        const int callsAtFirstDpi = dpiProvider->resources;
        const int oldDpi = lround(firstDpi.GetColor(StyleTokens::TextColor, Color()).b * 1000.0f);
        const UINT newDpi = (abs(oldDpi - 144) < 2) ? 192u : 144u;
        SendMessageW(dpiWindow.GetHwnd(), WM_DPICHANGED,
            MAKEWPARAM(newDpi, newDpi), 0);
        auto secondDpi = dpiWindow.ResolveStyle(&dpiElement, L"root", StyleState::Normal, defaults);
        CHECK(dpiProvider->resources == callsAtFirstDpi + 1);
        CHECK(lround(secondDpi.GetColor(StyleTokens::TextColor, Color()).b * 1000.0f) ==
            static_cast<int>(newDpi));
    }

    struct CountingProvider final : StyleProvider {
        mutable int resources = 0;
        StyleSnapshot ResolveResources(const StyleQuery&) const override {
            ++resources;
            StyleSnapshot out;
            out.Set(StyleTokens::TextColor, Color(0.2f, 0.3f, 0.4f, 1.0f));
            return out;
        }
    };

    auto lruProvider = std::make_shared<CountingProvider>();
    Window lruWindow;
    lruWindow.SetStyleProvider(lruProvider);
    std::vector<std::unique_ptr<Label>> items;
    items.reserve(513);
    for (int i = 0; i < 513; ++i) {
        items.push_back(std::make_unique<Label>(L"cache item"));
        lruWindow.ResolveStyle(items.back().get(), L"root", StyleState::Normal, defaults);
    }
    CHECK(lruProvider->resources == 513);
    CHECK(lruWindow.GetStyleCacheSize() == 512);
    lruWindow.ResolveStyle(items[1].get(), L"root", StyleState::Normal, defaults);
    CHECK(lruProvider->resources == 513);   // near-recent item survived the 512 threshold

    lruWindow.ResolveStyle(items[0].get(), L"root", StyleState::Normal, defaults);
    CHECK(lruProvider->resources == 514);   // only the LRU item was evicted
    CHECK(lruWindow.GetStyleCacheSize() == 512);

    auto smallProvider = std::make_shared<CountingProvider>();
    Window smallWindow;
    smallWindow.SetStyleProvider(smallProvider);
    smallWindow.SetStyleCacheCapacity(2);
    Label a(L"a"), b(L"b"), c(L"c");
    smallWindow.ResolveStyle(&a, L"root", StyleState::Normal, defaults);
    smallWindow.ResolveStyle(&b, L"root", StyleState::Normal, defaults);
    smallWindow.ResolveStyle(&a, L"root", StyleState::Normal, defaults);
    CHECK(smallProvider->resources == 2);
    smallWindow.ResolveStyle(&c, L"root", StyleState::Normal, defaults);
    CHECK(smallProvider->resources == 3);
    smallWindow.ResolveStyle(&a, L"root", StyleState::Normal, defaults);
    CHECK(smallProvider->resources == 3);
    smallWindow.ResolveStyle(&b, L"root", StyleState::Normal, defaults);
    CHECK(smallProvider->resources == 4);
    CHECK(smallWindow.GetStyleCacheSize() == 2);

    smallWindow.SetStyleCacheCapacity(0);
    smallWindow.ResolveStyle(&a, L"root", StyleState::Normal, defaults);
    smallWindow.ResolveStyle(&a, L"root", StyleState::Normal, defaults);
    CHECK(smallWindow.GetStyleCacheSize() == 0);

    Window fluentWindow;
    Label fluentElement(L"fluent");
    fluentWindow.ResolveStyle(&fluentElement, L"root", StyleState::Normal, defaults);
    fluentWindow.ResolveStyle(&fluentElement, L"root", StyleState::Normal, defaults);
    CHECK(fluentWindow.GetStyleCacheSize() == 0);   // default Fluent fast path
}

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "community-safety", test_community_safety_layer },
        { "style-v2", test_style_layers_v2 },
        { "status-bar-surface", test_status_bar_surface_opacity },
        { "style-cache-correctness", test_style_cache_correctness_and_lru },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "style-safety");
}
