// ============================================================================
// src/tests/modules/test_professional.cpp -- professional controls, documents, drawing and vector geometry
// Shares test_pch.h and test_harness.h with the other module test executables.
// ============================================================================
#include "test_pch.h"
#include "test_harness.h"

static void test_community_professional_and_draw() {
    std::printf("Community L7：专业控件 / 数据文档 / 图层绘制 / 矢量路径\n");

    int commandRuns = 0;
    auto command = std::make_shared<Command>(L"Run", [&] { ++commandRuns; });
    CHECK(command->Run() && commandRuns == 1);
    command->SetText(L"Run again");
    CHECK(command->Text() == L"Run again");

    LogViewer log;
    log.SetRetention(2);
    log.Append(L"info one", InfoLevel::Info);
    log.Append(L"warning", InfoLevel::Warning);
    log.Append(L"error", InfoLevel::Error);
    CHECK(log.Count() == 2 && log.VisibleCount() == 2);
    log.Filter(L"err", InfoLevel::Error);
    CHECK(log.VisibleCount() == 1 && log.SourceOfVisible(0) == 1);
    log.Filter({}, {});
    log.SetFollowTail(false);
    log.Clear();
    CHECK(log.Count() == 0 && log.VisibleCount() == 0);

    CodeEditor code;
    code.SetPlainText(L"int value = 42; // answer\nreturn value;");
    CHECK(code.GetSyntaxSpans().size() >= 4 && code.LinesScanned() >= 1);
    code.Preview(0, 1);
    CHECK(code.IsPreviewing() && code.GetText().find(L"...") != std::wstring::npos);
    code.ResumeEditing();
    CHECK(!code.IsPreviewing() && code.GetText().find(L"answer") != std::wstring::npos);
    TerminalView terminal;
    terminal.WriteLine(L"ready");
    CHECK(terminal.GetText() == L"ready\n" && terminal.IsReadOnly());
    HexView hex;
    hex.SetBytes({ 0x41, 0x42, 0x00, 0x7f, 0x10, 0x20, 0x30 });
    CHECK(hex.GetItemCount() == 1);
    CHECK(hex.GetItemText(0).find(L"41 42 00 7F") != std::wstring::npos);
    JsonViewer json;
    CHECK(json.SetJson(L"{\"name\":\"z\",\"items\":[1,true,null]}"));
    CHECK(json.GetRootCount() == 1);
    CHECK(json.GetNodeText(json.GetRootAt(0), 0) == L"{}");
    CHECK(!json.SetJson(L"{bad json"));
    CHECK(json.GetRootCount() == 1);

    MarkdownView markdown;
    markdown.SetMarkdown(L"# Heading\n- item\n`code`");
    CHECK(markdown.IsRich() && markdown.LineCount() == 3);
    CHECK(markdown.ToPlainText().find(L"`code`") == std::wstring::npos);
    CHECK(markdown.ToPlainText().find(L"code") != std::wstring::npos);
    MarkdownView escapedMarkdown;
    escapedMarkdown.SetMarkdown(L"`DrawSurface` and \\`literal\\`");
    CHECK(escapedMarkdown.ToPlainText() == L"DrawSurface and `literal`");
    MarkdownEditor editor;
    editor.SetMarkdown(L"# Title");
    CHECK(editor.GetMarkdown() == L"# Title" && editor.Preview()->IsRich());
    ImageViewer viewer;
    viewer.SetWidth(320.0f);
    viewer.SetHeight(200.0f);
    viewer.SetZoom(2.0f);
    viewer.Rotate(15.0f);
    CHECK(std::fabs(viewer.Zoom() - 2.0f) < 0.001f);
    viewer.ResetView();
    CHECK(std::fabs(viewer.Zoom() - 1.0f) < 0.001f);

    CodeEditor coloredCode;
    coloredCode.SetPlainText(
        L"int value = 42; // comment\nconst char* text = \"hello\";");
    std::unordered_set<uint32_t> tokenColors;
    for (const auto& span : coloredCode.GetSyntaxSpans()) {
        tokenColors.insert((uint32_t)lround(span.color.a * 255.0f) << 24 |
            (uint32_t)lround(span.color.r * 255.0f) << 16 |
            (uint32_t)lround(span.color.g * 255.0f) << 8 |
            (uint32_t)lround(span.color.b * 255.0f));
    }
    CHECK(tokenColors.size() >= 4);
    CHECK(coloredCode.GetCurrentLineColor().a <= 0.12f);
    CHECK(coloredCode.GetSelectionColor().a >= 0.28f);
    CHECK(coloredCode.GetSelectionColor().a > coloredCode.GetCurrentLineColor().a);

    TextEdit bubbling;
    std::wstring manyLines;
    for (int i = 0; i < 40; ++i)
        manyLines += L"line " + std::to_wstring(i) + L"\n";
    bubbling.SetWidth(180.0f);
    bubbling.SetHeight(60.0f);
    bubbling.SetPlainText(manyLines);
    bubbling.Measure(Size(180.0f, 60.0f));
    bubbling.Arrange(Rect(0.0f, 0.0f, 180.0f, 60.0f));
    bubbling.UpdateAnimation(0.016f);
    CHECK(!bubbling.OnMouseWheel(0.0f, 1.0f));
    CHECK(bubbling.OnMouseWheel(0.0f, -1000.0f));
    CHECK(!bubbling.OnMouseWheel(0.0f, -1000.0f));

    auto workspace = std::make_shared<Label>(L"Workspace");
    auto sidePane = std::make_shared<Label>(L"Side");
    DockingManager docking;
    docking.SetWorkspace(workspace);
    CHECK(docking.AddPane(L"side", DockSide::Left, 0.25f, sidePane));
    CHECK(docking.PaneCount() == 1);
    CHECK(docking.DockPane(L"side", DockSide::Right));
    CHECK(docking.SetPaneVisible(L"side", false));
    CHECK(docking.SetPaneVisible(L"side", true));
    CHECK(docking.RemovePane(L"side") == sidePane && docking.PaneCount() == 0);

    auto run = std::make_shared<Command>(L"Run", [&] { ++commandRuns; });
    RibbonBar ribbon;
    CHECK(ribbon.AddGroup(L"Home", { run }) == 0);
    CHECK(run->Run() && commandRuns == 2);

    DiagramCanvas diagram;
    const int a = diagram.AddNode(L"A", 20.0f, 20.0f);
    const int b = diagram.AddNode(L"B", 220.0f, 60.0f);
    diagram.PreventCycles = true;
    CHECK(diagram.Link(a, b));
    CHECK(!diagram.Link(b, a));
    CHECK(!diagram.Link(a, a));
    diagram.Select(a);
    CHECK(diagram.Selected(a) && diagram.NodeCount() == 2 && diagram.EdgeCount() == 1);
    CHECK(diagram.GetNodeTextPadding() >= 8.0f &&
        diagram.GetNodeTextAlignment() == Label::HAlign::Center);

    DrawSurface surface;
    surface.SetWidth(260.0f);
    surface.SetHeight(150.0f);
    uint64_t layerClicked = 0;
    surface.LayerClicked.connect([&](uint64_t id) { layerClicked = id; });
    const uint64_t background = surface.AddRoundedRectangle(
        Rect(0.0f, 0.0f, 260.0f, 150.0f), 12.0f,
        StyleFill::Linear(0.0f, 0.0f, 1.0f, 1.0f,
            { { 0.0f, Color(0.1f, 0.35f, 0.8f, 1.0f) },
              { 1.0f, Color(0.6f, 0.2f, 0.7f, 1.0f) } }));
    const uint64_t buttonLayer = surface.AddRoundedRectangle(
        Rect(30.0f, 34.0f, 110.0f, 38.0f), 8.0f,
        StyleFill::Solid(Color(0.9f, 0.9f, 0.9f, 1.0f)));
    surface.SetLayerFill(buttonLayer, VisualState::Hover,
        StyleFill::Solid(Color(1.0f, 0.7f, 0.2f, 1.0f)));
    surface.SetLayerStroke(buttonLayer, Color(0.15f, 0.15f, 0.15f, 1.0f), 1.5f);
    surface.AddEllipse(Rect(170.0f, 26.0f, 50.0f, 50.0f),
        StyleFill::Radial(0.5f, 0.5f, 0.5f, 0.5f,
            { { 0.0f, Color(1, 1, 1, 1) }, { 1.0f, Color(0, 0, 0, 1) } }));
    surface.AddPolygon(Rect(170.0f, 90.0f, 52.0f, 40.0f),
        { { 26.0f, 0.0f }, { 52.0f, 40.0f }, { 0.0f, 40.0f } },
        StyleFill::Solid(Color(0.2f, 0.8f, 0.45f, 1.0f)));
    surface.AddLine({ 20.0f, 110.0f }, { 140.0f, 110.0f },
        Color(1.0f, 1.0f, 1.0f, 1.0f), 2.0f);
    surface.AddPath(Rect(20.0f, 122.0f, 80.0f, 20.0f),
        [](ID2D1RenderTarget* rt) {
            ComPtr<ID2D1Factory> factory;
            rt->GetFactory(&factory);
            ComPtr<ID2D1PathGeometry> path;
            ComPtr<ID2D1GeometrySink> sink;
            if (!factory || FAILED(factory->CreatePathGeometry(&path)) ||
                FAILED(path->Open(&sink))) return path;
            sink->BeginFigure(D2D1::Point2F(0.0f, 20.0f), D2D1_FIGURE_BEGIN_FILLED);
            sink->AddLine(D2D1::Point2F(40.0f, 0.0f));
            sink->AddLine(D2D1::Point2F(80.0f, 20.0f));
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            sink->Close();
            return path;
        }, StyleFill::Solid(Color(0.9f, 0.25f, 0.3f, 1.0f)));
    surface.AddText(Rect(30.0f, 76.0f, 180.0f, 30.0f), L"DrawSurface",
        FontSpec{}, Color(1.0f, 1.0f, 1.0f, 1.0f));
    surface.AddCustom(Rect(0.0f, 0.0f, 260.0f, 150.0f),
        [](ID2D1RenderTarget*, const Rect&) {});
    surface.Arrange(Rect(0.0f, 0.0f, 260.0f, 150.0f));
    surface.OnMouseMove(60.0f, 50.0f);
    CHECK(surface.HoveredLayer() == buttonLayer &&
        surface.GetVisualState() == VisualState::Hover);
    CHECK(surface.GetLayerVisualState(buttonLayer) == VisualState::Hover);
    surface.OnMouseMove(10.0f, 10.0f);
    CHECK(surface.GetLayerVisualState(buttonLayer) == VisualState::Normal);
    surface.OnMouseMove(60.0f, 50.0f);
    CHECK(surface.GetLayerVisualState(buttonLayer) == VisualState::Hover);
    surface.OnMouseDown(60.0f, 50.0f);
    CHECK(surface.PressedLayer() == buttonLayer);
    surface.OnMouseUp(60.0f, 50.0f);
    CHECK(layerClicked == buttonLayer && surface.SelectedLayer() == buttonLayer);
    surface.UpdateAnimation(1.0f);
    CHECK(!surface.HasActiveAnimation());
    for (float dt : { 0.016f, 0.016f, 0.016f, 0.1f }) surface.UpdateAnimation(dt);
    surface.SetVisualState(VisualState::Normal, 0.1f);
    CHECK(surface.HasActiveAnimation());
    surface.UpdateAnimation(0.2f);
    CHECK(!surface.HasActiveAnimation());
    CHECK(surface.LayerCount() == 8);
    CHECK(surface.SetLayerVisible(background, true));
    CHECK(surface.RemoveLayer(background));
    CHECK(surface.LayerCount() == 7);
    surface.ClearLayers();
    CHECK(surface.LayerCount() == 0);

    auto routedLayers = std::make_shared<InputLayers>();
    InputLayers::Layer routedBase;
    routedBase.id = 1;
    routedBase.policy = InputLayers::Policy::Shared;
    routedBase.regions.push_back({ 1, Rect(0.0f, 0.0f, 280.0f, 120.0f), HitShape::Rounded(18.0f) });
    InputLayers::Layer routedModal;
    routedModal.id = 2;
    routedModal.policy = InputLayers::Policy::Modal;
    routedModal.regions.push_back({ 2, Rect(70.0f, 14.0f, 140.0f, 92.0f), HitShape::Ellipse() });
    CHECK(routedLayers->Push(routedBase) && routedLayers->Push(routedModal));
    DrawSurface routed;
    routed.SetWidth(280.0f);
    routed.SetHeight(120.0f);
    const uint64_t routedBaseLayer = routed.AddRoundedRectangle(
        Rect(0.0f, 0.0f, 280.0f, 120.0f), 18.0f,
        StyleFill::Solid(Color(0.3f, 0.5f, 0.8f, 1.0f)));
    const uint64_t routedModalLayer = routed.AddEllipse(
        Rect(70.0f, 14.0f, 140.0f, 92.0f),
        StyleFill::Solid(Color(0.1f, 0.4f, 0.9f, 1.0f)));
    routed.SetInputLayers(routedLayers);
    bool sawBlocked = false;
    InputLayers::Key routedHit{};
    routed.InputRouted.connect([&](const InputLayers::Result& result) {
        sawBlocked = result.blocked && !result.target;
        routedHit = result.target;
    });
    routed.Arrange(Rect(100.0f, 50.0f, 280.0f, 120.0f));
    routed.OnMouseDown(110.0f, 60.0f);
    CHECK(sawBlocked && routed.PressedLayer() == 0 && routed.SelectedLayer() == 0);
    routed.OnMouseUp(110.0f, 60.0f);
    routed.OnMouseDown(240.0f, 110.0f);
    CHECK(routedHit == (InputLayers::Key{ 2, 2 }) && routed.PressedLayer() == routedModalLayer);
    routed.OnMouseUp(240.0f, 110.0f);
    CHECK(routed.SelectedLayer() == routedModalLayer && routedBaseLayer != routedModalLayer);

    Window drawWindow;
    CHECK(drawWindow.Create(360, 240, L"DrawSurface paint"));
    drawWindow.SetRootLayout(std::make_shared<ColumnBox>());
    auto paint = std::make_shared<DrawSurface>();
    paint->SetWidth(260.0f);
    paint->SetHeight(150.0f);
    paint->AddRoundedRectangle(Rect(0.0f, 0.0f, 260.0f, 150.0f), 12.0f,
        StyleFill::Linear(0.0f, 0.0f, 1.0f, 1.0f,
            { { 0.0f, Color(0.1f, 0.35f, 0.8f, 1.0f) },
              { 1.0f, Color(0.6f, 0.2f, 0.7f, 1.0f) } }));
    const uint64_t routedButton = paint->AddRoundedRectangle(
        Rect(20.0f, 84.0f, 100.0f, 38.0f), 8.0f,
        StyleFill::Solid(Color(1.0f, 1.0f, 1.0f, 1.0f)));
    paint->SetLayerFill(routedButton, VisualState::Hover,
        StyleFill::Solid(Color(1.0f, 0.7f, 0.2f, 1.0f)));
    uint64_t routedClick = 0;
    paint->LayerClicked.connect([&](uint64_t id) { routedClick = id; });
    paint->AddEllipse(Rect(20.0f, 20.0f, 60.0f, 60.0f),
        StyleFill::Solid(Color(1.0f, 0.7f, 0.2f, 1.0f)));
    paint->AddText(Rect(100.0f, 30.0f, 140.0f, 36.0f), L"Custom",
        FontSpec{}, Color(1.0f, 1.0f, 1.0f, 1.0f));
    bool vectorPathBuilt = false;
    paint->AddPath(Rect(188.0f, 24.0f, 48.0f, 48.0f),
        [&](ID2D1RenderTarget* rt) {
            vectorPathBuilt = true;
            return SvgPathGeometry(rt, L"M 50 0 L 100 100 L 0 100 Z",
                D2D1::RectF(0, 0, 100, 100), D2D1::RectF(0, 0, 48, 48));
        }, StyleFill::Solid(Color(1.0f, 0.8f, 0.2f, 1.0f)));
    drawWindow.GetRootColumnBox()->AddChild(paint);
    drawWindow.Show();
    drawWindow.RenderNowSync();
    CHECK(paint->GetWindow() == &drawWindow);
    CHECK(vectorPathBuilt);
    const Rect paintRect = paint->GetArrangedRect();
    CHECK(paintRect.width > 0.0f && paintRect.height > 0.0f);
    CHECK(drawWindow.HitTestElementDIP(paintRect.x + 60.0f, paintRect.y + 100.0f) == paint.get());
    const float scale = drawWindow.GetDpiScale() / 96.0f;
    const LPARAM paintPoint = MAKELPARAM(
        lround((paintRect.x + 60.0f) * scale),
        lround((paintRect.y + 100.0f) * scale));
    paint->OnMouseMove(paintRect.x + 60.0f, paintRect.y + 100.0f);
    CHECK(paint->HoveredLayer() == routedButton &&
        paint->GetVisualState() == VisualState::Hover);
    paint->OnMouseLeave();
    paint->SetVisualState(VisualState::Normal, 0.0f);
    SendMessageW(drawWindow.GetHwnd(), WM_MOUSEMOVE, 0, paintPoint);
    CHECK(drawWindow.GetHoveredElement() == paint.get());
    CHECK(paint->HoveredLayer() == routedButton &&
        paint->GetVisualState() == VisualState::Hover);
    SendMessageW(drawWindow.GetHwnd(), WM_LBUTTONDOWN, MK_LBUTTON, paintPoint);
    SendMessageW(drawWindow.GetHwnd(), WM_LBUTTONUP, 0, paintPoint);
    CHECK(routedClick == routedButton &&
        paint->GetVisualState() == VisualState::Selected);
    drawWindow.ForceClose();

    Window timeWindow;
    CHECK(timeWindow.Create(340, 220, L"TimePicker preview"));
    timeWindow.SetRootLayout(std::make_shared<ColumnBox>());
    auto timePicker = std::make_shared<TimePicker>();
    timePicker->SetTime(8, 30, 15, false);
    timeWindow.GetRootColumnBox()->AddChild(timePicker);
    timeWindow.Show();
    timeWindow.RenderNowSync();
    CHECK(timePicker->GetPreviewText() == L"08:30:15");
    for (int round = 0; round < 5; ++round) {
        CHECK(timePicker->ShowPopup() && timePicker->IsPopupOpen());
        HWND previewHwnd = timePicker->GetPopup()->GetHwnd();
        CHECK(previewHwnd && IsWindowVisible(previewHwnd));
        CHECK(timePicker->GetPreviewText() == L"08:30:15");
        if (round == 0) {
            auto body = dynamic_cast<ColumnBox*>(
                timePicker->GetPopup()->GetContent().get());
            CHECK(body != nullptr && body->GetChildren().size() == 3);
            auto fields = body ? dynamic_cast<GridLayout*>(body->GetChildren()[1]) : nullptr;
            auto actions = body ? dynamic_cast<GridLayout*>(body->GetChildren()[2]) : nullptr;
            CHECK(fields != nullptr && fields->GetChildren().size() == 3);
            CHECK(actions != nullptr && actions->GetChildren().size() == 3);
            if (fields && actions) {
                const float fieldZero = fields->GetChildren()[0]->GetArrangedRect().width;
                const float fieldOne = fields->GetChildren()[1]->GetArrangedRect().width;
                const float fieldTwo = fields->GetChildren()[2]->GetArrangedRect().width;
                CHECK(fieldZero > 40.0f && std::fabs(fieldZero - fieldOne) < 0.6f &&
                    std::fabs(fieldOne - fieldTwo) < 0.6f);
                const auto nowButton = dynamic_cast<Button*>(actions->GetChildren()[0]);
                const auto cancelButton = dynamic_cast<Button*>(actions->GetChildren()[1]);
                const auto applyButton = dynamic_cast<Button*>(actions->GetChildren()[2]);
                CHECK(nowButton && cancelButton && applyButton);
                if (nowButton && cancelButton && applyButton) {
                    const float buttonZero = nowButton->GetArrangedRect().width;
                    const float buttonOne = cancelButton->GetArrangedRect().width;
                    const float buttonTwo = applyButton->GetArrangedRect().width;
                    CHECK(buttonZero > 50.0f && std::fabs(buttonZero - buttonOne) < 0.6f &&
                        std::fabs(buttonOne - buttonTwo) < 0.6f);
                    CHECK(nowButton->GetText() == L"现在" &&
                        cancelButton->GetText() == L"取消" &&
                        applyButton->GetText() == L"应用");
                    const Theme& theme = ThemeManager::AppTheme();
                    CHECK(std::fabs(nowButton->GetNormalColor().a - 0.55f) < 0.02f);
                    CHECK(std::fabs(cancelButton->GetNormalColor().a - 0.55f) < 0.02f);
                    const Color accent = theme.Get(ThemeRole::Accent);
                    const Color applied = applyButton->GetNormalColor();
                    CHECK(std::fabs(applied.r - accent.r) < 0.02f &&
                        std::fabs(applied.g - accent.g) < 0.02f &&
                        std::fabs(applied.b - accent.b) < 0.02f);
                }
                auto hourColumn = dynamic_cast<ColumnBox*>(fields->GetChildren()[0]);
                auto minuteColumn = dynamic_cast<ColumnBox*>(fields->GetChildren()[1]);
                auto secondColumn = dynamic_cast<ColumnBox*>(fields->GetChildren()[2]);
                auto hourBox = hourColumn && hourColumn->GetChildren().size() == 2
                    ? dynamic_cast<NumberBox*>(hourColumn->GetChildren()[1]) : nullptr;
                auto minuteBox = minuteColumn && minuteColumn->GetChildren().size() == 2
                    ? dynamic_cast<NumberBox*>(minuteColumn->GetChildren()[1]) : nullptr;
                auto secondBox = secondColumn && secondColumn->GetChildren().size() == 2
                    ? dynamic_cast<NumberBox*>(secondColumn->GetChildren()[1]) : nullptr;
                CHECK(hourBox && minuteBox && secondBox);
                if (hourBox && minuteBox && secondBox) {
                    hourBox->GetTextBox()->SetText(L"99");
                    CHECK(hourBox->IsError() && !timePicker->IsDraftValid());
                    CHECK(timePicker->GetPreviewText() == L"无效时间");
                    CHECK(applyButton && !applyButton->IsEnabled());
                    if (applyButton) applyButton->Clicked.Fire();
                    CHECK(timePicker->IsPopupOpen() && timePicker->GetTime().wHour == 8);

                    hourBox->GetTextBox()->SetText(L"23");
                    CHECK(!hourBox->IsError() && timePicker->IsDraftValid());
                    CHECK(timePicker->GetPreviewText() == L"23:30:15");

                    minuteBox->GetTextBox()->SetText(L"60");
                    CHECK(minuteBox->IsError() && !timePicker->IsDraftValid());
                    minuteBox->GetTextBox()->SetText(L"30");
                    CHECK(!minuteBox->IsError() && timePicker->IsDraftValid());

                    secondBox->GetTextBox()->SetText(L"1.5");
                    CHECK(secondBox->IsError() && !timePicker->IsDraftValid());
                    secondBox->GetTextBox()->SetText(L"15");
                    CHECK(!secondBox->IsError() && timePicker->IsDraftValid());
                    CHECK(timePicker->GetPreviewText() == L"23:30:15");
                }
            }
        }
        timePicker->HidePopup();
        CHECK(!timePicker->IsPopupOpen());
        CHECK(PumpUntil([&] { return !IsWindow(previewHwnd); }));
    }
    timeWindow.ForceClose();

    Window dateWindow;
    CHECK(dateWindow.Create(380, 180, L"DatePicker views"));
    dateWindow.SetRootLayout(std::make_shared<ColumnBox>());
    auto datePicker = std::make_shared<DatePicker>();
    // ShowInteractive 在返回前可能同步绘制并推进一帧。为开场缩放留出
    // 足够的采样窗口，读完初始矩阵后恢复 200 ms 的实际翻页时长。
    datePicker->SetViewAnimationDuration(2.0f);
    datePicker->SetDate(2025, 2, 14, false);
    dateWindow.GetRootColumnBox()->AddChild(datePicker);
    int selectedDates = 0;
    datePicker->DateChanged.connect([&](SYSTEMTIME) { ++selectedDates; });
    dateWindow.Show();
    dateWindow.RenderNowSync();

    auto getPopupBody = [&]() -> ColumnBox* {
        return dynamic_cast<ColumnBox*>(datePicker->GetPopup()->GetContent().get());
    };
    auto getVisibleCalendarGrid = [&]() -> GridLayout* {
        ColumnBox* body = getPopupBody();
        if (!body) return nullptr;
        const auto& children = body->GetChildren();
        const size_t index = datePicker->GetViewMode() == DatePicker::ViewMode::Days
            ? 1u : datePicker->GetViewMode() == DatePicker::ViewMode::Months ? 2u : 3u;
        return index < children.size()
            ? dynamic_cast<GridLayout*>(children[index]) : nullptr;
    };
    auto fireTextButton = [](GridLayout* grid, const std::wstring& text) {
        if (!grid) return false;
        for (UIElement* child : grid->GetChildren()) {
            auto button = dynamic_cast<Button*>(child);
            if (button && button->IsEnabled() && button->GetText() == text) {
                button->Clicked.Fire();
                return true;
            }
        }
        return false;
    };
    auto gridButtonsFit = [](GridLayout* grid, int expected) {
        if (!grid) return false;
        const Rect bounds = grid->GetArrangedRect();
        int count = 0;
        for (UIElement* child : grid->GetChildren()) {
            auto button = dynamic_cast<Button*>(child);
            if (!button) continue;
            const Rect cell = button->GetArrangedRect();
            if (cell.width <= 20.0f ||
                cell.x < bounds.x - 0.6f ||
                cell.x + cell.width > bounds.x + bounds.width + 0.6f) return false;
            ++count;
        }
        return count == expected;
    };
    // 日期选择器的转场测试显式推进生产 UpdateAnimation 时钟，避免
    // 32 位 WOW64 下 WM_TIMER 调度抖动让断言偶发错过 200ms 动画。
    // 实际 Flyout/WM_TIMER 驱动由上方 Community Flyout 用例覆盖。
    auto finishPickerAnimation = [&] {
        if (auto content = datePicker->GetPopup()->GetContent()) {
            content->UpdateAnimation(datePicker->GetViewAnimationDuration());
            if (Window* popupWindow = content->GetWindow())
                popupWindow->RenderNowSync();
        }
    };

    GridLayout* days = nullptr;
    for (int round = 0; round < 5; ++round) {
        CHECK(datePicker->ShowPopup() && datePicker->IsPopupOpen());
        CHECK(datePicker->IsViewAnimating());
        finishPickerAnimation();
        CHECK(!datePicker->IsViewAnimating());
        HWND popupHwnd = datePicker->GetPopup()->GetHwnd();
        CHECK(popupHwnd && IsWindowVisible(popupHwnd));
        UpdateWindow(popupHwnd);
        CHECK(datePicker->GetViewMode() == DatePicker::ViewMode::Days);
        CHECK(datePicker->GetHeaderText() == L"2025年2月 ▾");
        days = getVisibleCalendarGrid();
        CHECK(days && days->GetColumnCount() == 7 && days->GetRowCount() == 7);
        CHECK(days && days->GetChildren().size() == 49);
        CHECK(PumpUntil([&] { return gridButtonsFit(days, 42); }, 1000));
        bool found14 = false;
        if (days) {
            for (UIElement* child : days->GetChildren()) {
                auto button = dynamic_cast<Button*>(child);
                if (button && button->IsEnabled() && button->GetText() == L"14")
                    found14 = true;
            }
        }
        CHECK(found14);
        datePicker->HidePopup();
        CHECK(!datePicker->IsPopupOpen());
        CHECK(PumpUntil([&] { return !IsWindow(popupHwnd); }));
    }

    CHECK(datePicker->ShowPopup());
    ColumnBox* body = getPopupBody();
    CHECK(body != nullptr && body->GetChildren().size() == 5);
    GridLayout* toolbar = body ? dynamic_cast<GridLayout*>(body->GetChildren()[0]) : nullptr;
    CHECK(toolbar && toolbar->GetChildren().size() == 3);
    GridLayout* openingGrid = body ? dynamic_cast<GridLayout*>(body->GetChildren()[1]) : nullptr;
    UIElement* openingCell = openingGrid && openingGrid->GetChildren().size() > 7
        ? openingGrid->GetChildren()[7] : nullptr;
    CHECK(openingGrid && openingCell);
    if (openingGrid && openingCell) {
        const D2D1::Matrix3x2F transform = openingGrid->GetChildRenderTransform(openingCell);
        CHECK(transform._11 > 0.90f && transform._11 < 0.94f);
    }
    datePicker->SetViewAnimationDuration(0.2f);
    UpdateWindow(datePicker->GetPopup()->GetHwnd());
    finishPickerAnimation();
    CHECK(!datePicker->IsViewAnimating());
    if (openingGrid && openingCell) {
        const D2D1::Matrix3x2F transform = openingGrid->GetChildRenderTransform(openingCell);
        CHECK(fabs(transform._11 - 1.0f) < 0.001f && fabs(transform._31) < 0.001f);
    }
    CHECK(fireTextButton(toolbar, L"2025年2月 ▾"));
    CHECK(datePicker->IsViewAnimating());
    GridLayout* months = getVisibleCalendarGrid();
    CHECK(months && !months->GetChildren().empty());
    if (months && !months->GetChildren().empty()) {
        const D2D1::Matrix3x2F transform =
            months->GetChildRenderTransform(months->GetChildren()[0]);
        CHECK(transform._11 > 1.13f && transform._11 < 1.19f);
    }
    PumpFor(16);
    UpdateWindow(datePicker->GetPopup()->GetHwnd());
    finishPickerAnimation();
    CHECK(!datePicker->IsViewAnimating());
    CHECK(datePicker->GetViewMode() == DatePicker::ViewMode::Months);
    CHECK(datePicker->GetHeaderText() == L"2025年 ▾");
    PumpFor(40);
    UpdateWindow(datePicker->GetPopup()->GetHwnd());
    months = getVisibleCalendarGrid();
    CHECK(months && months->GetColumnCount() == 4 && months->GetRowCount() == 3);
    CHECK(months && months->GetChildren().size() == 12);
    CHECK(PumpUntil([&] { return gridButtonsFit(months, 12); }, 1000));

    CHECK(fireTextButton(toolbar, L"2025年 ▾"));
    CHECK(datePicker->IsViewAnimating());
    PumpFor(16);
    UpdateWindow(datePicker->GetPopup()->GetHwnd());
    finishPickerAnimation();
    CHECK(!datePicker->IsViewAnimating());
    CHECK(datePicker->GetViewMode() == DatePicker::ViewMode::Years);
    CHECK(datePicker->GetHeaderText() == L"2016 - 2027");
    PumpFor(40);
    UpdateWindow(datePicker->GetPopup()->GetHwnd());
    GridLayout* years = getVisibleCalendarGrid();
    CHECK(years && years->GetChildren().size() == 12);
    CHECK(PumpUntil([&] { return gridButtonsFit(years, 12); }, 1000));
    CHECK(fireTextButton(toolbar, L">"));
    CHECK(datePicker->IsViewAnimating());
    CHECK(datePicker->GetHeaderText() == L"2028 - 2039");
    if (body) body->RefreshChildren();
    CHECK(body && body->GetChildren().size() == 6);
    if (body && body->GetChildren().size() == 6) {
        auto oldYearPage = dynamic_cast<GridLayout*>(body->GetChildren().back());
        auto newYearPage = getVisibleCalendarGrid();
        CHECK(oldYearPage && newYearPage &&
            !oldYearPage->GetChildren().empty() &&
            !newYearPage->GetChildren().empty());
        if (oldYearPage && newYearPage &&
            !oldYearPage->GetChildren().empty() &&
            !newYearPage->GetChildren().empty()) {
            UIElement* oldCell = oldYearPage->GetChildren()[0];
            UIElement* newCell = newYearPage->GetChildren()[0];
            // 不依赖系统定时器恰好在中间帧被 PeekMessage 抓到：直接推进
            // 同一生产 UpdateAnimation 路径到 0.2s 转场的正中点，验证
            // 旧页向左滑、新页向右滑，二者并行且方向相反。
            if (body) body->UpdateAnimation(0.1f);
            const auto oldTransform = oldYearPage->GetChildRenderTransform(oldCell);
            const auto newTransform = newYearPage->GetChildRenderTransform(newCell);
            CHECK(oldTransform._31 < -120.0f && newTransform._31 > 120.0f);
        }
    }
    finishPickerAnimation();
    CHECK(!datePicker->IsViewAnimating());
    if (body) body->RefreshChildren();
    CHECK(body && body->GetChildren().size() == 5);
    CHECK(fireTextButton(toolbar, L"<"));
    finishPickerAnimation();
    CHECK(!datePicker->IsViewAnimating());
    CHECK(datePicker->GetHeaderText() == L"2016 - 2027");
    years = getVisibleCalendarGrid();
    CHECK(fireTextButton(years, L"2024"));
    CHECK(datePicker->GetViewMode() == DatePicker::ViewMode::Months);
    CHECK(datePicker->GetHeaderText() == L"2024年 ▾");
    months = getVisibleCalendarGrid();
    if (years && !years->GetChildren().empty()) {
        auto outgoingYear = dynamic_cast<Button*>(years->GetChildren()[0]);
        CHECK(outgoingYear && !outgoingYear->IsHitTestVisible());
    }
    if (months && !months->GetChildren().empty()) {
        auto incomingMonth = dynamic_cast<Button*>(months->GetChildren()[0]);
        CHECK(incomingMonth && incomingMonth->IsHitTestVisible());
        const D2D1::Matrix3x2F transform =
            months->GetChildRenderTransform(months->GetChildren()[0]);
        CHECK(transform._11 > 0.80f && transform._11 < 0.84f);
    }
    PumpFor(16);
    UpdateWindow(datePicker->GetPopup()->GetHwnd());
    finishPickerAnimation();
    CHECK(!datePicker->IsViewAnimating());
    PumpFor(40);
    UpdateWindow(datePicker->GetPopup()->GetHwnd());
    months = getVisibleCalendarGrid();
    CHECK(fireTextButton(months, L"2月"));
    CHECK(datePicker->GetViewMode() == DatePicker::ViewMode::Days);
    CHECK(datePicker->GetHeaderText() == L"2024年2月 ▾");
    PumpFor(16);
    UpdateWindow(datePicker->GetPopup()->GetHwnd());
    finishPickerAnimation();
    CHECK(!datePicker->IsViewAnimating());
    PumpFor(40);
    UpdateWindow(datePicker->GetPopup()->GetHwnd());
    days = getVisibleCalendarGrid();
    CHECK(fireTextButton(days, L"29"));
    CHECK(!datePicker->IsPopupOpen());
    CHECK(datePicker->GetDate().wYear == 2024 &&
        datePicker->GetDate().wMonth == 2 && datePicker->GetDate().wDay == 29);
    CHECK(selectedDates == 1);

    CHECK(datePicker->ShowPopup());
    finishPickerAnimation();
    CHECK(!datePicker->IsViewAnimating());
    CHECK(fireTextButton(toolbar, L">"));
    days = getVisibleCalendarGrid();
    CHECK(days && days->GetChildren().size() > 7);
    if (days && days->GetChildren().size() > 7) {
        const D2D1::Matrix3x2F transform =
            days->GetChildRenderTransform(days->GetChildren()[7]);
        CHECK(transform._31 > 25.0f);
    }
    finishPickerAnimation();
    CHECK(!datePicker->IsViewAnimating());
    CHECK(datePicker->GetHeaderText() == L"2024年3月 ▾");
    CHECK(fireTextButton(toolbar, L"<"));
    CHECK(datePicker->GetHeaderText() == L"2024年2月 ▾");
    days = getVisibleCalendarGrid();
    CHECK(days && days->GetChildren().size() > 7);
    if (days && days->GetChildren().size() > 7) {
        const D2D1::Matrix3x2F transform =
            days->GetChildRenderTransform(days->GetChildren()[7]);
        CHECK(transform._31 < -25.0f);
    }
    finishPickerAnimation();
    CHECK(!datePicker->IsViewAnimating());
    datePicker->HidePopup();

    datePicker->SetDate(9999, 12, 31, false);
    datePicker->ShowYearView();
    CHECK(datePicker->GetViewMode() == DatePicker::ViewMode::Years);
    CHECK(datePicker->GetHeaderText() == L"9988 - 9999");
    years = getVisibleCalendarGrid();
    CHECK(years && years->GetChildren().back() &&
        dynamic_cast<Button*>(years->GetChildren().back()) != nullptr &&
        dynamic_cast<Button*>(years->GetChildren().back())->GetText() == L"9999");
    dateWindow.ForceClose();

    std::vector<BYTE> invalidVector{ 'Z', 'V', 'P', '1', 1 };
    CHECK(!VectorGeometry(nullptr, invalidVector, D2D1::RectF(0.0f, 0.0f, 100.0f, 100.0f)));
    ComPtr<ID2D1Factory> vectorFactory;
    CHECK(SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
        vectorFactory.GetAddressOf())));
    ComPtr<ID2D1DCRenderTarget> vectorTarget;
    if (vectorFactory) {
        const D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_DEFAULT,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                D2D1_ALPHA_MODE_PREMULTIPLIED));
        CHECK(SUCCEEDED(vectorFactory->CreateDCRenderTarget(
            &properties, vectorTarget.GetAddressOf())));
    }
    if (vectorTarget) {
        auto pathA = SvgPathGeometry(vectorTarget.Get(),
            L"M 10 10 L 90 10 L 90 40 L 10 40 Z", D2D1::RectF(0, 0, 100, 100),
            D2D1::RectF(0, 0, 100, 100));
        auto pathB = SvgPathGeometry(vectorTarget.Get(),
            L"M 30 20 Q 60 0 80 25 A 20 20 0 0 1 20 40 Z",
            D2D1::RectF(0, 0, 100, 100), D2D1::RectF(0, 0, 100, 100));
        CHECK(pathA && pathB && VectorGeometryLength(pathA.Get()) > 100.0f);
        auto combined = CombineVectorGeometry(vectorTarget.Get(), pathA.Get(),
            pathB.Get(), D2D1_COMBINE_MODE_UNION);
        CHECK(combined && VectorGeometryLength(combined.Get()) > 0.0f);
        CHECK(!SvgPathGeometry(vectorTarget.Get(), L"M 0 0 L", D2D1::RectF(0, 0, 10, 10),
            D2D1::RectF(0, 0, 10, 10)));
    }
}

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "professional-draw", test_community_professional_and_draw },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "professional");
}
