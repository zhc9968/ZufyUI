// ============================================================================
// src/tests/modules/test_input_controls.cpp -- community input/data layers and modern form controls
// Shares test_pch.h and test_harness.h with the other module test executables.
// ============================================================================
#include "test_pch.h"
#include "test_harness.h"

static void test_community_input_and_data_layers() {
    std::printf("Community L4/L5：命中形状 / InputLayers / TextEdit 语法色 / ViewDataSource / DataGrid\n");

    SystemTray tray;
    CHECK(tray.Count() == 0 && tray.Find(0) == nullptr);
    CHECK(!tray.AddResource(0, 1, L"bad"));
    CHECK(!tray.AddResource(65536, 1, L"bad"));
    CHECK(!tray.Remove(1));

    auto rounded = HitShape::Rounded(20.0f);
    CHECK(!rounded(1.0f, 1.0f, 100.0f, 100.0f));
    CHECK(rounded(50.0f, 50.0f, 100.0f, 100.0f));
    auto ellipse = HitShape::Ellipse();
    CHECK(ellipse(50.0f, 50.0f, 100.0f, 60.0f));
    CHECK(!ellipse(1.0f, 1.0f, 100.0f, 60.0f));
    auto polygon = HitShape::Polygon({
        D2D1::Point2F(0.0f, 0.0f), D2D1::Point2F(50.0f, 0.0f),
        D2D1::Point2F(0.0f, 50.0f) });
    CHECK(polygon(10.0f, 10.0f, 50.0f, 50.0f));
    CHECK(!polygon(45.0f, 45.0f, 50.0f, 50.0f));
    auto mask = HitShape::AlphaMask(2, 2, { 0, 255, 0, 0 }, 128);
    CHECK(!mask(0.2f, 0.2f, 2.0f, 2.0f));
    CHECK(mask(1.2f, 0.2f, 2.0f, 2.0f));

    ComPtr<ID2D1Factory> factory;
    CHECK(SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
        factory.GetAddressOf())));
    ComPtr<ID2D1EllipseGeometry> ellipseGeometry;
    if (factory) {
        CHECK(SUCCEEDED(factory->CreateEllipseGeometry(
            D2D1::Ellipse(D2D1::Point2F(50.0f, 50.0f), 50.0f, 50.0f),
            ellipseGeometry.GetAddressOf())));
    }
    Button hitButton(L"shape");
    hitButton.Arrange(Rect(0.0f, 0.0f, 100.0f, 100.0f));
    hitButton.SetHitShape(HitShape::Rounded(20.0f));
    CHECK(hitButton.HitTest(50.0f, 50.0f) == &hitButton);
    CHECK(hitButton.HitTest(1.0f, 1.0f) == nullptr);
    hitButton.SetHitShape(HitShape::Geometry(ellipseGeometry));
    CHECK(hitButton.HitTest(50.0f, 50.0f) == &hitButton);
    CHECK(hitButton.HitTest(1.0f, 1.0f) == nullptr);
    hitButton.SetHitTestVisible(false);
    CHECK(hitButton.HitTest(50.0f, 50.0f) == nullptr);
    hitButton.SetHitTestVisible(true);
    hitButton.SetHitShape({});

    InputLayers layers;
    InputLayers::Layer base;
    base.id = 1;
    base.policy = InputLayers::Policy::Shared;
    base.regions.push_back({ 10, Rect(0.0f, 0.0f, 200.0f, 100.0f), HitShape::Rounded(8.0f) });
    CHECK(layers.Push(base));
    InputLayers::Layer modal;
    modal.id = 2;
    modal.policy = InputLayers::Policy::Modal;
    modal.regions.push_back({ 20, Rect(20.0f, 20.0f, 80.0f, 40.0f), HitShape::Ellipse() });
    CHECK(layers.Push(modal));
    CHECK(!layers.Push(modal));
    auto modalHit = layers.Down(60.0f, 40.0f);
    CHECK(modalHit.target == (InputLayers::Key{ 2, 20 }));
    CHECK(layers.Focused() == (InputLayers::Key{ 2, 20 }));
    CHECK(layers.Captured() == (InputLayers::Key{ 2, 20 }));
    CHECK(layers.Up(60.0f, 40.0f) == (InputLayers::Key{ 2, 20 }));
    CHECK(layers.Route(InputLayers::Channel::Press, 1.0f, 1.0f).blocked);
    CHECK(layers.Tab());
    CHECK(layers.Pop(2));
    CHECK(layers.Replace(1, { { 11, Rect(0.0f, 0.0f, 40.0f, 40.0f), {}, true } }));
    CHECK(!layers.Replace(1, { { 0, Rect() }, { 0, Rect() } }));
    CHECK(layers.Pop(1));
    CHECK(!layers.Pop(1));

    TextEdit syntax;
    syntax.SetPlainText(L"int x = 42;\nreturn x;");
    syntax.SetSyntaxSpans({
        { -5, 3, Color(1.0f, 0.2f, 0.2f, 1.0f) },
        { 0, 3, Color(1.0f, 0.2f, 0.2f, 1.0f) },
        { 4, 1, Color(0.2f, 0.4f, 1.0f, 1.0f) },
        { 100, 2, Color(1.0f, 1.0f, 1.0f, 1.0f) },
        { 8, 0, Color(1.0f, 1.0f, 1.0f, 1.0f) } });
    CHECK(syntax.GetSyntaxSpans().size() == 3);
    CHECK(syntax.GetSyntaxSpans()[0].start == 0 && syntax.GetSyntaxSpans()[0].length == 3);
    Window syntaxWindow;
    CHECK(syntaxWindow.Create(420, 260, L"syntax paint"));
    syntaxWindow.SetRootLayout(std::make_shared<ColumnBox>());
    syntaxWindow.GetRootColumnBox()->AddChild(std::make_shared<TextEdit>());
    auto paintedEditor = std::make_shared<TextEdit>();
    paintedEditor->SetPlainText(L"void draw() { return; }");
    paintedEditor->SetSyntaxSpans({
        { 0, 4, Color(0.1f, 0.4f, 0.9f, 1.0f) },
        { 5, 4, Color(0.8f, 0.2f, 0.5f, 1.0f) },
        { 12, 6, Color(0.1f, 0.7f, 0.3f, 1.0f) } });
    syntaxWindow.GetRootColumnBox()->AddChild(paintedEditor);
    syntaxWindow.Show();
    syntaxWindow.RenderNowSync();
    CHECK(paintedEditor->GetWindow() == &syntaxWindow);
    paintedEditor->ClearSyntaxSpans();
    CHECK(paintedEditor->GetSyntaxSpans().empty());
    syntax.ClearSyntaxSpans();
    syntaxWindow.ForceClose();

    auto backing = std::make_shared<std::vector<std::vector<std::wstring>>>();
    *backing = { { L"alpha", L"2" }, { L"beta", L"1" } };
    auto source = std::make_shared<ViewDataSource>();
    source->rows = 2;
    source->columns = 2;
    source->header = [](int col) { return col == 0 ? L"Name" : L"Rank"; };
    source->read = [backing](int row, int col) { return backing->at(row).at(col); };
    source->write = [backing](int row, int col, const std::wstring& value) {
        backing->at(row).at(col) = value;
    };

    ListView list;
    TableView table;
    TreeView tree;
    BindSource(list, source);
    BindSource(table, source);
    BindSource(tree, source);
    CHECK(list.GetItemCount() == 2 && list.GetItemText(1) == L"beta");
    CHECK(table.GetRowCount() == 2 && table.GetColumnCount() == 2);
    CHECK(tree.GetRootCount() == 2);
    tree.SetColumnCount(2);
    tree.SetButtonMode(true);
    CHECK(tree.GetColumnCount() == 1 && !tree.IsHeaderVisible() &&
        !tree.IsGridVisible() && tree.IsButtonMode() && !tree.IsMarqueeEnabled());
    {
        TreeView emptyTree;
        CHECK(!emptyTree.HasActiveAnimation());
        emptyTree.Measure(Size(300.0f, 200.0f));
        emptyTree.Arrange(Rect(0.0f, 0.0f, 300.0f, 200.0f));
        emptyTree.UpdateAnimation(0.016f);
        CHECK(!emptyTree.HasActiveAnimation());

        TreeView indicatorTree;
        auto first = indicatorTree.AddRoot(L"First");
        auto second = indicatorTree.AddRoot(L"Second");
        first->expanded = true;
        auto child = indicatorTree.AddChild(first, L"Child");
        indicatorTree.SetSelectedNode(first);
        indicatorTree.UpdateAnimation(1.0f);
        indicatorTree.SetSelectedNode(second);                 // 同层级：只走 Y 轴缓动
        CHECK(indicatorTree.HasActiveAnimation());
        indicatorTree.UpdateAnimation(1.0f);
        CHECK(!indicatorTree.HasActiveAnimation());
        indicatorTree.SetSelectedNode(child);                  // 跨层级：Y 对齐，X 从左侧进入
        CHECK(indicatorTree.HasActiveAnimation());
        indicatorTree.UpdateAnimation(1.0f);
        CHECK(!indicatorTree.HasActiveAnimation());
        indicatorTree.RemoveNode(child);
        CHECK(!indicatorTree.HasActiveAnimation());
        indicatorTree.Clear();
        CHECK(!indicatorTree.HasActiveAnimation());
    }
    BindSource(list, nullptr);
    CHECK(list.GetItemCount() == 0);

    DataGrid grid;
    grid.SetSource(source);
    CHECK(grid.GetColumnWidth(0) >= 120.0f && grid.GetColumnWidth(1) >= 120.0f);
    grid.SetEditor(1, GridEditor::Text);
    CHECK(grid.GetRowCount() == 2);
    CHECK(grid.GetHeaderLabel(0) == L"Name");
    grid.MoveColumn(0, 1);
    CHECK(grid.GetHeaderLabel(0) == L"Rank" && grid.GetHeaderLabel(1) == L"Name");
    grid.SortColumn(0, true);
    CHECK(grid.VisibleCount() == 2);
    CHECK(grid.SourceOfVisible(0) == 1);
    CHECK(grid.EditCell(0, 1, L"gamma"));
    CHECK((*backing)[0][0] == L"gamma");
    CHECK(grid.Undo() && (*backing)[0][0] == L"alpha");
    CHECK(grid.Redo() && (*backing)[0][0] == L"gamma");
    grid.ValidateCell = [](int, int, const std::wstring& value) { return value != L"bad"; };
    CHECK(!grid.EditCell(0, 1, L"bad"));
    CHECK((*backing)[0][0] == L"gamma");
    CHECK(grid.SetColumnFilter(0, [](const std::wstring& value) { return value == L"1"; }));
    CHECK(grid.VisibleCount() == 1 &&
        grid.GetCellText(grid.SourceOfVisible(0), 1) == L"beta");
    CHECK(grid.SetColumnFilter(0, {}));
    std::wstring exported = grid.Export();
    CHECK(exported.find(L"gamma") != std::wstring::npos);
    CHECK(exported.find(L"beta") != std::wstring::npos);
    grid.MoveColumn(1, 0);
    CHECK(grid.Import(L"one,\"two,three\"\r\n"));
    CHECK((*backing)[0][0] == L"one" && (*backing)[0][1] == L"two,three");
    CHECK(grid.Undo());
    CHECK((*backing)[0][1] == L"2");
    CHECK(grid.Redo());
    CHECK((*backing)[0][1] == L"two,three");

    int pageLoaded = 0;
    grid.PageLoaded.connect([&](int offset, int total) {
        if (offset == 0 && total == 3) ++pageLoaded;
    });
    CHECK(grid.SetServerSource([](const GridQuery& query, AsyncCancelToken token) {
        token.ThrowIfCancellationRequested();
        GridPage page;
        page.total = 3;
        page.headers = { L"Key", L"Value" };
        for (int row = 0; row < 3; ++row)
            page.rows.push_back({ std::to_wstring(query.offset + row), L"v" });
        return page;
    }));
    CHECK(PumpUntil([&] { return pageLoaded == 1 && !grid.Loading(); }));
    CHECK(grid.TotalRows() == 3 && grid.GetRowCount() == 3);
}

static void test_community_modern_controls() {
    std::printf("Community L6：日期/颜色/输入/通知/导航/表单控件\n");

    InfoBar info;
    CHECK(!info.IsVisible());
    info.ShowMessage(L"ok", InfoLevel::Success);
    CHECK(info.Level() == InfoLevel::Success && info.IsVisible());
    CHECK(info.GetCloseButton() && info.GetCloseButton()->IsVisible());
    info.SetClosable(false);
    CHECK(!info.IsClosable() && !info.GetCloseButton()->IsVisible());
    info.SetClosable(true);
    CHECK(info.IsClosable() && info.GetCloseButton()->IsVisible());
    info.GetCloseButton()->OnMouseEnter();
    info.GetCloseButton()->UpdateAnimation(0.2f);
    CHECK(info.GetCloseButton()->DebugAnimationProgress() > 0.9f);
    info.Arrange(Rect(0.0f, 0.0f, 320.0f, 40.0f));
    const Rect closeRect = info.GetCloseButton()->GetArrangedRect();
    info.GetCloseButton()->OnMouseDown(closeRect.x + 1.0f, closeRect.y + 1.0f);
    CHECK(!info.IsVisible() && !info.GetCloseButton()->IsVisible());

    Notification notice;
    notice.SetHistoryLimit(2);
    notice.EnqueueKey(L"save", L"saved", InfoLevel::Success, 100);
    notice.EnqueueKey(L"save", L"saved again", InfoLevel::Success, 100);
    CHECK(notice.Count() == 1 && notice.History().empty());
    notice.Next();
    CHECK(notice.Count() == 0 && notice.History().size() == 1 &&
        notice.History()[0].repeats == 2);
    notice.SetDoNotDisturb(true);
    notice.Enqueue(L"queued");
    CHECK(notice.Count() == 0 && notice.History().size() == 2);

    int navigated = -1;
    std::wstring breadcrumbPath;
    Breadcrumb crumbs;
    crumbs.Navigate.connect([&](int index) { navigated = index; });
    crumbs.SetEditable(true);
    crumbs.SetPathValidator([](const std::wstring& value) { return !value.empty(); });
    crumbs.SetPathString(L"C:\\project\\ZufyUI\\docs");
    crumbs.NavigateTo(1);
    CHECK(navigated == 1 && crumbs.GetPath() == L"C:\\project");
    crumbs.BeginEdit();
    CHECK(crumbs.IsEditing());
    crumbs.GetEditor()->SetText(L"C:\\work\\demo");
    crumbs.CommitEdit();
    CHECK(!crumbs.IsEditing() && crumbs.GetPath() == L"C:\\work\\demo");
    crumbs.SetPathValidator([](const std::wstring&) { return false; });
    crumbs.BeginEdit();
    crumbs.GetEditor()->SetText(L"invalid");
    crumbs.CommitEdit();
    CHECK(crumbs.IsEditing() && crumbs.IsError() && !crumbs.ValidatePath(L"still-invalid"));
    crumbs.CancelEdit();
    CHECK(!crumbs.IsEditing() && !crumbs.IsError() && crumbs.GetPath() == L"C:\\work\\demo");
    Breadcrumb customCrumbs;
    customCrumbs.SetPathCodec(
        [](const std::wstring& text) {
            std::vector<std::wstring> parts;
            size_t start = 0;
            while (start <= text.size()) {
                const size_t next = text.find(L"::", start);
                parts.push_back(text.substr(start, next == std::wstring::npos ? next : next - start));
                if (next == std::wstring::npos) break;
                start = next + 2;
            }
            return parts;
        },
        [](const std::vector<std::wstring>& parts) {
            std::wstring text;
            for (size_t i = 0; i < parts.size(); ++i) {
                if (i) text += L"::";
                text += parts[i];
            }
            return text;
        });
    customCrumbs.SetLeadingText(L"根");
    customCrumbs.SetPathText(L"root::leaf::node");
    CHECK(customCrumbs.GetPathText() == L"root::leaf::node");
    customCrumbs.NavigateTo(1);
    CHECK(customCrumbs.GetPathText() == L"root::leaf");
    customCrumbs.SetLeadingIcon(Icon::Folder, 16.0f);
    Breadcrumb sizedCrumbs;
    sizedCrumbs.SetEditable(true);
    sizedCrumbs.SetPathString(L"C:\\project\\ZufyUI\\docs");
    sizedCrumbs.Measure(Size(320.0f, 32.0f));
    sizedCrumbs.Arrange(Rect(0.0f, 0.0f, 320.0f, 32.0f));
    sizedCrumbs.BeginEdit();
    CHECK(sizedCrumbs.GetEditor()->GetText() == L"C:\\project\\ZufyUI\\docs");
    CHECK(sizedCrumbs.GetEditor()->GetArrangedRect().width >= 319.0f);

    Badge badge;
    badge.SetCount(0);
    CHECK(!badge.IsVisible());
    badge.SetCount(120);
    CHECK(badge.IsVisible() && badge.GetText() == L"99+");
    badge.SetStatus(L"NEW", Color(0.2f, 0.5f, 1.0f, 1.0f));
    CHECK(badge.GetText() == L"NEW");

    Tag tag(L"beta");
    int tagRemoved = 0;
    tag.Removed.connect([&] { ++tagRemoved; });
    tag.SetSelected(true);
    CHECK(tag.IsSelected());
    tag.RefreshChildren();
    if (tag.GetChildren().size() == 2) {
        auto remove = dynamic_cast<Button*>(tag.GetChildren()[1]);
        if (remove) remove->Clicked.Fire();
    }
    CHECK(tagRemoved == 1 && !tag.IsVisible());

    Pagination pager(5);
    int page = 0;
    pager.PageChanged.connect([&](int value) { page = value; });
    pager.GoTo(3);
    CHECK(pager.CurrentPage() == 3 && page == 3);
    pager.GoTo(99);
    CHECK(pager.CurrentPage() == 5 && page == 5);
    pager.SetPageCount(2);
    CHECK(pager.CurrentPage() == 2);

    SegmentedControl segments;
    int segment = -1;
    segments.SelectionChanged.connect([&](int value) { segment = value; });
    segments.SetItems({ L"A", L"B", L"C" });
    segments.Select(2);
    CHECK(segments.Selected() == 2 && segment == 2);

    Rating rating(5);
    int ratingValue = -1;
    rating.ValueChanged.connect([&](int value) { ratingValue = value; });
    rating.SetValue(3);
    rating.SetValue(99);
    CHECK(rating.GetValue() == 5 && ratingValue == 5);
    Skeleton skeleton;
    skeleton.UpdateAnimation(0.1f);
    CHECK(skeleton.HasActiveAnimation());

    DatePicker date;
    int dateNotifications = 0;
    date.DateChanged.connect([&](SYSTEMTIME) { ++dateNotifications; });
    date.SetDate(2024, 2, 31);
    CHECK(date.GetDate().wYear == 2024 && date.GetDate().wMonth == 2 &&
        date.GetDate().wDay == 29 && dateNotifications == 1);
    date.SetDate(2023, 2, 29);
    CHECK(date.GetDate().wDay == 28 && dateNotifications == 2);
    date.SetDate(2023, 2, 28);
    CHECK(dateNotifications == 2);
    date.SetDate(12020, 15, 99);
    CHECK(date.GetDate().wYear == 9999 && date.GetDate().wMonth == 12);
    DatePicker limitedDate;
    limitedDate.SetSelectionPrecision(DatePicker::SelectionPrecision::Month);
    limitedDate.SetDate(2024, 6, 18, false);
    CHECK(limitedDate.GetDate().wDay == 1);
    CHECK(limitedDate.SetDateLimits(2024, 3, 15, 2025, 9, 20));
    CHECK(!limitedDate.SetMinDate(2026, 1, 1));
    limitedDate.SetDate(2020, 1, 1, false);
    CHECK(limitedDate.GetDate().wYear == 2024 && limitedDate.GetDate().wMonth == 3 &&
        limitedDate.GetDate().wDay == 15);
    limitedDate.SetDate(2030, 12, 31, false);
    CHECK(limitedDate.GetDate().wYear == 2025 && limitedDate.GetDate().wMonth == 9 &&
        limitedDate.GetDate().wDay == 20);
    limitedDate.SetSelectionPrecision(DatePicker::SelectionPrecision::Year);
    CHECK(limitedDate.GetDate().wYear == 2025);
    limitedDate.ClearDateLimits();
    CHECK(!limitedDate.HasDateLimits());

    TimePicker time;
    time.SetTime(23, 59, 59, false);
    CHECK(time.GetTime().wHour == 23 && time.GetTime().wSecond == 59);
    CHECK(time.GetPreviewText() == L"23:59:59");
    time.SetTime(99, 99, 99, false);
    CHECK(time.GetTime().wHour == 23 && time.GetTime().wMinute == 59);
    TimePicker limitedTime;
    limitedTime.SetSelectionPrecision(TimePicker::SelectionPrecision::Minute);
    CHECK(limitedTime.SetTimeLimits(8, 30, 15, 18, 45, 30));
    CHECK(!limitedTime.SetTimeLimits(20, 0, 0, 10, 0, 0));
    limitedTime.SetTime(7, 0, 0, false);
    CHECK(limitedTime.GetTime().wHour == 8 && limitedTime.GetTime().wMinute == 30 &&
        limitedTime.GetTime().wSecond == 15);
    CHECK(limitedTime.GetPreviewText() == L"08:30");
    limitedTime.SetSelectionPrecision(TimePicker::SelectionPrecision::Hour);
    limitedTime.SetTime(18, 59, 59, false);
    CHECK(limitedTime.GetTime().wHour == 18);
    CHECK(limitedTime.GetPreviewText() == L"18时");
    limitedTime.ClearTimeLimits();
    CHECK(!limitedTime.HasTimeLimits());

    DateTimePicker dateTime;
    SYSTEMTIME combo{};
    combo.wYear = 2025; combo.wMonth = 4; combo.wDay = 5;
    combo.wHour = 6; combo.wMinute = 7; combo.wSecond = 8;
    dateTime.SetValue(combo);
    CHECK(dateTime.GetValue().wDay == 5 && dateTime.GetValue().wHour == 6);

    DateRangePicker range;
    SYSTEMTIME start{};
    start.wYear = 2025; start.wMonth = 6; start.wDay = 10;
    SYSTEMTIME end = start;
    end.wDay = 20;
    int invalidRanges = 0, validRanges = 0;
    range.InvalidRange.connect([&] { ++invalidRanges; });
    range.RangeChanged.connect([&](SYSTEMTIME, SYSTEMTIME) { ++validRanges; });
    CHECK(range.SetRange(start, end) && validRanges == 1);
    CHECK(!range.SetRange(end, start) && invalidRanges == 1);
    CHECK(range.GetRange().first.wDay == 10 && range.GetRange().second.wDay == 20);

    Calendar calendar;
    calendar.SetDate(2025, 1, 15);
    CHECK(calendar.GetDate().wDay == 15);

    ColorPicker picker;
    const Size constrainedPicker = picker.Measure(Size(240.0f, FLT_MAX));
    CHECK(constrainedPicker.width <= 240.5f);
    CHECK(picker.SetHex(L"#112233CC"));
    CHECK(picker.GetHex() == L"#112233CC");
    CHECK(!picker.SetHex(L"#xyz"));
    Color picked;
    picker.ColorChanged.connect([&](Color value) { picked = value; });
    picker.SetHSV(180.0f, 1.0f, 1.0f);
    CHECK(std::fabs(picked.g - 1.0f) < 0.01f && std::fabs(picked.b - 1.0f) < 0.01f);

    HotKeyBox hotkey;
    hotkey.SetChord({ 'S', true, false, true });
    CHECK(hotkey.GetChord().key == 'S' && hotkey.GetChord().ctrl && hotkey.GetChord().shift);
    hotkey.BeginRecording();
    CHECK(hotkey.Recording() && hotkey.GetText() == L"...");
    hotkey.CancelRecording();
    CHECK(!hotkey.Recording() && hotkey.GetText().find(L"S") != std::wstring::npos);
    ShortcutRecorder recorder;
    recorder.SetChord({ 'A', true, false, false });
    recorder.BeginRecording();
    CHECK(recorder.Recording());
    recorder.CancelRecording();
    CHECK(!recorder.Recording() && recorder.GetChord().key == 'A');
    recorder.Accept = [](KeyChord chord) { return chord.key == 'B'; };
    recorder.BeginRecording();
    recorder.OnKeyDown('B', 0);
    CHECK(!recorder.Recording() && recorder.GetChord().key == 'B');

    AutoCompleteBox autoComplete;
    autoComplete.SetEditText(L"typed");
    autoComplete.SetSuggestions({ L"alpha", L"beta" });
    CHECK(autoComplete.GetEditText() == L"typed");
    SearchBox search;
    for (float width : { 180.0f, 320.0f }) {
        search.Measure(Size(width, 36));
        search.Arrange(Rect(10, 0, width, 36));
        search.RefreshChildren();
        CHECK(search.GetChildren().size() == 3);
        float right = 10.0f;
        for (auto* child : search.GetChildren()) {
            const auto& bounds = child->GetArrangedRect();
            CHECK(bounds.x >= right - 0.01f && bounds.width > 0);
            right = bounds.x + bounds.width;
        }
        CHECK(right <= width + 10.01f);
    }
    int searches = 0;
    search.Search.connect([&](const std::wstring&) { ++searches; });
    search.SetQuery(L"needle");
    search.Submit();
    CHECK(searches == 1 && search.History().size() == 1);
    search.SetQuery(L"needle");
    search.Submit();
    CHECK(searches == 2 && search.History().size() == 1);
    search.Clear();
    CHECK(search.GetQuery().empty());

    ColorPalette palette;
    palette.SetColors({ Color(1, 0, 0, 1), Color(0, 1, 0, 1) }, { L"red", L"green" });
    int paletteSelected = -1;
    palette.ColorChanged.connect([&](Color) { paletteSelected = palette.Selected(); });
    palette.Select(1);
    CHECK(palette.Selected() == 1 && paletteSelected == 1);

    TagInput tags;
    CHECK(tags.AddTag(L" one "));
    CHECK(!tags.AddTag(L"one"));
    CHECK(tags.SetMaxTags(3));
    CHECK(tags.AddTag(L"two"));
    CHECK(tags.GetTags().size() == 2);
    CHECK(tags.RemoveTag(L"one") && tags.GetTags().size() == 1);
    tags.GetEditor()->SetText(L"three");
    tags.GetEditor()->ReturnPressed.Fire();
    CHECK(tags.GetTags().size() == 2 && tags.GetTags()[1] == L"three");
    CHECK(tags.SetTags({ L"x", L"y" }) && tags.GetTags().size() == 2);
    CHECK(!tags.SetTags({ L"x", L"x" }));
    const Size constrainedTags = tags.Measure(Size(240.0f, FLT_MAX));
    CHECK(constrainedTags.width <= 240.5f && constrainedTags.height >= 72.0f);

    EmptyState empty(L"No data", L"Try another filter", L"Retry", [] {});
    empty.RefreshChildren();
    CHECK(empty.GetChildren().size() == 3);
    Stepper stepper({ L"One", L"Two", L"Three" });
    CHECK(stepper.Current() == 0 && stepper.Next() && stepper.Current() == 1);
    CHECK(stepper.Back() && stepper.Current() == 0);

    ToastStack toasts;
    toasts.Push(L"hello", InfoLevel::Info, 10000);
    CHECK(toasts.Count() == 1);
    toasts.ReportProgress(L"job", L"working", 0.5f);
    CHECK(toasts.Count() == 2);
    toasts.ReportProgress(L"job", L"done", 1.0f);
    CHECK(toasts.Count() == 2);

    auto pageA = std::make_shared<Label>(L"A");
    auto pageB = std::make_shared<Label>(L"B");
    auto pageC = std::make_shared<Label>(L"C");
    NavigationView navigation;
    int navChanged = -1;
    navigation.Changed.connect([&](int index) { navChanged = index; });
    navigation.AddPage(L"Home", pageA);
    CHECK(navigation.AddChildPage(0, L"Child", pageB));
    navigation.AddPage(L"Settings", pageC);
    navigation.RefreshChildren();
    CHECK(!navigation.GetChildren().empty());
    if (!navigation.GetChildren().empty()) {
        auto* rail = dynamic_cast<TreeView*>(navigation.GetChildren()[0]);
        CHECK(rail && rail->IsButtonMode());
        if (rail) {
            CHECK(rail->GetVisibleNodeCount() == 2);
            CHECK(rail->GetVisibleNodeAt(0) && rail->GetNodeText(rail->GetVisibleNodeAt(0), 0) == L"Home");
            CHECK(rail->GetVisibleNodeAt(1) && rail->GetNodeText(rail->GetVisibleNodeAt(1), 0) == L"Settings");
        }
    }
    navigation.SetExpanded(0, true);
    navigation.RefreshChildren();
    if (!navigation.GetChildren().empty()) {
        auto* rail = dynamic_cast<TreeView*>(navigation.GetChildren()[0]);
        if (rail) {
            CHECK(rail->GetVisibleNodeCount() == 3);
            CHECK(rail->GetVisibleNodeAt(0) && rail->GetNodeText(rail->GetVisibleNodeAt(0), 0) == L"Home");
            CHECK(rail->GetVisibleNodeAt(1) && rail->GetNodeText(rail->GetVisibleNodeAt(1), 0) == L"Child");
            CHECK(rail->GetVisibleNodeAt(2) && rail->GetNodeText(rail->GetVisibleNodeAt(2), 0) == L"Settings");
            rail->ExpandNode(rail->GetRootAt(0), false);
            CHECK(!navigation.IsPageVisible(1));
            rail->ExpandNode(rail->GetRootAt(0), true);
            CHECK(navigation.IsPageVisible(1));
        }
    }
    navigation.Select(2);
    CHECK(navigation.Selected() == 2 && navChanged == 2);
    navigation.RefreshChildren();
    if (!navigation.GetChildren().empty()) {
        auto* rail = dynamic_cast<TreeView*>(navigation.GetChildren()[0]);
        CHECK(rail && rail->HasActiveAnimation());
    }
    navigation.SetExpanded(0, false);
    CHECK(!navigation.IsPageVisible(1));
    navigation.Select(1);
    CHECK(navigation.Selected() == 1 && navigation.IsPageVisible(1));
    navigation.RemovePage(2);
    CHECK(navigation.PageCount() == 2 && navigation.Selected() == 1);

    Button tipAnchor(L"Anchor");
    auto tip = TeachingTip(tipAnchor, L"Title", L"Message");
    CHECK(tip && tipAnchor.GetFlyout() == tip);
    tipAnchor.SetFlyout(nullptr);

    TextBox validated;
    validated.SetError(true);
    CHECK(validated.IsError());
    FormField form(L"form.name", L"Name", L"Required");
    CHECK(!form.Validate());
    CHECK(form.GetEditor()->IsError());
    form.SetValidator([](const std::wstring& value) {
        return value == L"ok" ? L"" : L"Must be ok";
    });
    form.GetEditor()->SetText(L"bad");
    CHECK(!form.Validate() && form.GetEditor()->IsError());
    form.GetEditor()->SetText(L"ok");
    CHECK(form.Validate() && !form.GetEditor()->IsError());

    PathPicker path(L"path", PathPicker::Mode::OpenFile, L"Path");
    CHECK(path.GetValidationError() == PathPicker::ValidationError::Empty);
    CHECK(path.GetValidationMessage() == L"路径不能为空");
    CHECK(!path.IsValid() && path.GetEditor()->IsError());
    path.SetAllowEmpty(true);
    CHECK(path.AllowsEmpty() && path.IsValid() && !path.GetEditor()->IsError());
    CHECK(path.GetValidationMessage().empty());
    path.SetAllowEmpty(false);
    CHECK(!path.IsValid() && path.GetValidationError() == PathPicker::ValidationError::Empty);
    CHECK(path.ValidatePath(L"bad|name.txt") == PathPicker::ValidationError::InvalidCharacters);
    CHECK(path.SetPath(L"bad|name.txt"));
    CHECK(path.GetValidationError() == PathPicker::ValidationError::InvalidCharacters);
    CHECK(path.GetValidationMessage() == L"路径包含非法字符" && path.GetEditor()->IsError());
    CHECK(path.DescribeValidationError(PathPicker::ValidationError::InvalidCharacters) ==
        L"路径包含非法字符");
    CHECK(path.ValidatePath(L"\\\\?\\C:\\long\\name.txt") !=
        PathPicker::ValidationError::InvalidCharacters);
    path.SetFilesystemValidation(false);
    int pathSignals = 0;
    path.PathChanged.connect([&](const std::wstring&) { ++pathSignals; });
    path.SetPicker([](HWND, const FileDialogOptions&) {
        return std::optional<std::wstring>(L"C:\\demo.txt");
    });
    CHECK(path.Browse());
    CHECK(path.GetPath() == L"C:\\demo.txt" && path.IsValid() && pathSignals == 1);
    path.GetEditor()->SetReadOnly(true);
    CHECK(!path.GetBrowseButton()->IsEffectivelyEnabled());

    // 测试临时文件放在测试 EXE 同目录（build/tests/bin/...）下，
    // 不依赖宿主对 %TEMP% 的写入策略，也避免散落到用户临时目录。
    wchar_t modulePath[MAX_PATH]{};
    CHECK(GetModuleFileNameW(nullptr, modulePath, MAX_PATH) > 0);
    std::wstring tempDir(modulePath);
    const size_t slash = tempDir.find_last_of(L"\\/");
    if (slash != std::wstring::npos) tempDir.resize(slash + 1);
    tempDir += L"zufyui_pathpicker_" + std::to_wstring(GetCurrentProcessId()) + L"_" +
        std::to_wstring(GetTickCount64());
    CHECK(CreateDirectoryW(tempDir.c_str(), nullptr) != 0);
    const std::wstring tempFile = tempDir + L"\\sample.txt";
    const std::wstring missingPath = tempDir + L"\\zufyui_missing_path_404.txt";
    path.SetFilesystemValidation(true);
    path.SetPath(missingPath);
    CHECK(path.GetValidationError() == PathPicker::ValidationError::NotFound);
    CHECK(path.GetValidationMessage() == L"路径不存在");
    path.SetPath(tempDir);
    CHECK(path.GetValidationError() == PathPicker::ValidationError::TypeMismatch);
    CHECK(path.GetValidationMessage() == L"目标不是文件");
    path.SetMode(PathPicker::Mode::Folder);
    CHECK(path.IsValid() && path.GetValidationMessage().empty());
    HANDLE file = CreateFileW(tempFile.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(file != INVALID_HANDLE_VALUE);
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    path.SetPath(tempFile);
    CHECK(path.GetValidationError() == PathPicker::ValidationError::TypeMismatch);
    CHECK(path.GetValidationMessage() == L"目标不是文件夹");
    path.SetMode(PathPicker::Mode::OpenFile);
    CHECK(path.IsValid() && path.GetPath() == tempFile);

    // 消息处理期间释放窗口最后一份外部 shared_ptr：WndProc 必须保活到
    // OnMouseUp 返回，不能在嵌套模态/按钮回调返回后访问已释放的 this。
    {
        auto victim = std::make_shared<Window>();
        CHECK(victim->Create(360, 220, L"Message lifetime"));
        victim->SetRootLayout(std::make_shared<ColumnBox>());
        auto button = std::make_shared<Button>(L"Release");
        button->SetWidth(120.0f);
        button->SetHeight(36.0f);
        victim->GetRootColumnBox()->AddChild(button);
        victim->Show();
        victim->RenderNowSync();
        std::weak_ptr<Window> victimWeak = victim;
        button->Clicked.connect([&] { victim.reset(); });
        const Rect r = button->GetArrangedRect();
        const float scale = victim->GetDpiScale() / 96.0f;
        const LPARAM point = MAKELPARAM(
            lround((r.x + r.width * 0.5f) * scale),
            lround((r.y + r.height * 0.5f) * scale));
        SendMessageW(victim->GetHwnd(), WM_MOUSEMOVE, 0, point);
        SendMessageW(victim->GetHwnd(), WM_LBUTTONDOWN, MK_LBUTTON, point);
        SendMessageW(victim->GetHwnd(), WM_LBUTTONUP, 0, point);
        CHECK(victimWeak.expired());
    }
    FileDropZone zone(L"drop", L"Drop files");
    CHECK(zone.SetExtensions({ L".txt", L".tmp" }));
    CHECK(zone.SetFiles({ tempFile }));
    CHECK(zone.GetFiles().size() == 1);
    CHECK(!zone.SetFiles({ L"not-a-file" }));
    CHECK(zone.SetMaxFiles(1));
    CHECK(!zone.SetFiles({ tempFile, tempFile }));
    DeleteFileW(tempFile.c_str());
    RemoveDirectoryW(tempDir.c_str());
}

struct OffscreenTextPaint {
    HDC dc = nullptr;
    HBITMAP bmp = nullptr;
    HGDIOBJ old = nullptr;
    ComPtr<ID2D1DCRenderTarget> rt;
    int width = 0, height = 0;

    OffscreenTextPaint(int w, int h) : width(w), height(h) {
        dc = CreateCompatibleDC(nullptr);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        old = SelectObject(dc, bmp);
        ComPtr<ID2D1Factory> factory;
        D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory.GetAddressOf());
        D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_SOFTWARE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                D2D1_ALPHA_MODE_PREMULTIPLIED),
            96.0f, 96.0f);
        if (factory) factory->CreateDCRenderTarget(&props, rt.GetAddressOf());
    }
    ~OffscreenTextPaint() {
        if (old) SelectObject(dc, old);
        if (bmp) DeleteObject(bmp);
        if (dc) DeleteDC(dc);
    }
    void Draw(TextEdit& edit) {
        if (!rt) return;
        RECT rc{ 0, 0, width, height };
        rt->BindDC(dc, &rc);
        edit.Draw(rt.Get());
    }
};

static void test_textedit_incremental_editing() {
    std::printf("TextEdit：增量行缓存 / 虚拟视口 / Range 编辑 / 增量撤销\n");

    auto doLayout = [](TextEdit& edit, float width = 420.0f, float height = 240.0f) {
        edit.Measure(Size(width, height));
        edit.Arrange(Rect(0.0f, 0.0f, width, height));
    };
    OffscreenTextPaint paint(420, 240);
    CHECK(paint.rt != nullptr);

    // 短文档所有行都落在视口内：编辑只应淘汰并重建真正受影响的行。
    TextEdit edit;
    std::wstring initial;
    for (int i = 0; i < 10; ++i)
        initial += L"line-" + std::to_wstring(i) + L"\n";
    edit.SetPlainText(initial);
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.LineCount() == 11);
    CHECK(edit.DebugLineLayoutCreations() == 11);
    CHECK(edit.DebugCachedLineLayouts() == 11);
    const unsigned long long steadyBuilds = edit.DebugLineLayoutCreations();

    edit.AppendPlainText(L"tail\n");
    CHECK(edit.DebugMetricsDirtyFrom() == 10);
    CHECK(edit.DebugCachedLineLayouts() == 10);
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.LineCount() == 12);
    CHECK(edit.DebugLineLayoutCreations() - steadyBuilds == 2);
    CHECK(edit.GetTextView().ends_with(L"line-9\ntail\n"));

    const unsigned long long beforeSetDiff = edit.DebugLineLayoutCreations();
    std::wstring next = edit.GetText();
    next += L"more\n";
    edit.SetText(std::move(next));
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.LineCount() == 13);
    CHECK(edit.DebugLineLayoutCreations() - beforeSetDiff == 2);

    std::wstring same = edit.GetText();
    const unsigned long long beforeSame = edit.DebugLineLayoutCreations();
    edit.SetText(std::move(same));
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.DebugLineLayoutCreations() == beforeSame);

    const int at = (int)edit.GetTextView().find(L"line-3");
    CHECK(at >= 0);
    edit.SetSelection(at, at + 4);
    const std::wstring beforeEdit = edit.GetText();
    const unsigned long long beforeMiddle = edit.DebugLineLayoutCreations();
    CHECK(edit.ReplaceRange(at, 4, L"LINE"));
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.GetTextView().substr((size_t)at, 6) == L"LINE-3");
    CHECK(edit.DebugLineLayoutCreations() - beforeMiddle == 1);
    CHECK(edit.GetCursorPosition() == at + 4);

    const unsigned long long beforeUndo = edit.DebugLineLayoutCreations();
    edit.Undo();
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.GetText() == beforeEdit);
    CHECK(edit.GetCursorPosition() == at + 4);
    CHECK(edit.DebugLineLayoutCreations() - beforeUndo == 1);
    const unsigned long long beforeRedo = edit.DebugLineLayoutCreations();
    edit.Redo();
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.GetTextView().substr((size_t)at, 6) == L"LINE-3");
    CHECK(edit.GetCursorPosition() == at + 4);
    CHECK(edit.DebugLineLayoutCreations() - beforeRedo == 1);

    // 删除换行会合并两行：只重建合并后的新行。
    const int beforeMergeLines = edit.LineCount();
    const int newline = (int)edit.GetTextView().find(L"\nline-4");
    CHECK(newline >= 0);
    const unsigned long long beforeMerge = edit.DebugLineLayoutCreations();
    CHECK(edit.ReplaceRange(newline, 1, L""));
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.LineCount() == beforeMergeLines - 1);
    CHECK(edit.DebugLineLayoutCreations() - beforeMerge == 1);
    edit.Undo();
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.LineCount() == beforeMergeLines);

    // 选区替换/普通键入只重建当前行；撤销恢复选区与文本。
    int line2 = 0;
    for (int i = 0; i < 2; ++i)
        line2 = (int)edit.GetTextView().find(L'\n', (size_t)line2) + 1;
    edit.SetSelection(line2, line2 + 4);
    const unsigned long long beforeTyping = edit.DebugLineLayoutCreations();
    edit.OnChar(L'Z');
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.GetTextView().substr((size_t)line2, 3) == L"Z-2");
    CHECK(edit.DebugLineLayoutCreations() - beforeTyping == 1);
    edit.Undo();
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.GetTextView().substr((size_t)line2, 6) == L"line-2");

    // CRLF 归一化与只读拒绝保持原语义。
    edit.ReplaceRange(0, (int)edit.GetText().size(), L"a\rb\r\nc");
    doLayout(edit);
    paint.Draw(edit);
    CHECK(edit.GetTextView() == L"ab\nc");
    CHECK(edit.LineCount() == 2);
    edit.SetReadOnly(true);
    CHECK(!edit.ReplaceRange(0, 1, L"x"));
    edit.SetReadOnly(false);

    // 全局几何变化必须清空布局缓存，但仍只重建当前可见行。
    edit.SetWrapMode(TextEdit::WrapMode::WidgetWidth);
    CHECK(edit.DebugCachedLineLayouts() == 0);
    const unsigned long long beforeWrap = edit.DebugLineLayoutCreations();
    doLayout(edit, 180.0f, 240.0f);
    paint.Draw(edit);
    CHECK(edit.DebugLineLayoutCreations() - beforeWrap ==
        (unsigned long long)edit.DebugCachedLineLayouts());
    CHECK(edit.DebugCachedLineLayouts() <= 64);
    edit.SetTabSize(8);
    CHECK(edit.DebugCachedLineLayouts() == 0);
    doLayout(edit, 180.0f, 240.0f);
    paint.Draw(edit);
    CHECK(edit.DebugCachedLineLayouts() <= 64);

    // 10000 行历史：常驻 DWrite 布局必须受视口容量约束，而不是随行数增长。
    TextEdit huge;
    std::wstring history;
    history.reserve(180000);
    for (int i = 0; i < 10000; ++i)
        history += L"history line " + std::to_wstring(i) + L"\n";
    huge.SetPlainText(std::move(history));
    doLayout(huge);
    paint.Draw(huge);
    CHECK(huge.LineCount() == 10001);
    const unsigned long long initialHugeBuilds = huge.DebugLineLayoutCreations();
    const int initialHugeCached = huge.DebugCachedLineLayouts();
    CHECK(initialHugeBuilds < 128);
    CHECK(initialHugeCached < 128);
    CHECK(initialHugeCached == (int)initialHugeBuilds);

    const unsigned long long beforeScroll = huge.DebugLineLayoutCreations();
    huge.SetCursorPosition((int)huge.GetText().size());
    for (int i = 0; i < 40; ++i) huge.UpdateAnimation(0.016f);
    doLayout(huge);
    paint.Draw(huge);
    CHECK(huge.DebugLineLayoutCreations() - beforeScroll < 128);
    CHECK(huge.DebugCachedLineLayouts() < 256);

    // 多次跨区跳转后 LRU 淘汰必须生效，总缓存仍保持常量级。
    for (int step = 1; step <= 5; ++step) {
        huge.SetCursorPosition((int)(huge.GetText().size() * (size_t)step / 6));
        for (int i = 0; i < 40; ++i) huge.UpdateAnimation(0.016f);
        paint.Draw(huge);
    }
    CHECK(huge.DebugCachedLineLayouts() <= 1024);
    CHECK(huge.DebugLineLayoutCreations() < 1024);

    // 回到顶部后修改远端行：不应为不可见行创建任何 layout。
    huge.SetCursorPosition(0);
    huge.SetScrollOffsetY(0.0f);
    doLayout(huge);
    paint.Draw(huge);
    const unsigned long long beforeOffscreenEdit = huge.DebugLineLayoutCreations();
    const int farLine = (int)huge.GetTextView().find(L"history line 5000");
    CHECK(farLine >= 0);
    CHECK(huge.ReplaceRange(farLine, 7, L"HISTORY"));
    doLayout(huge);
    paint.Draw(huge);
    CHECK(huge.DebugLineLayoutCreations() == beforeOffscreenEdit);

    // 滚到该行后才创建少量新布局；释放设备资源后常驻布局归零并可重新懒建。
    huge.SetCursorPosition(farLine + 7);
    for (int i = 0; i < 40; ++i) huge.UpdateAnimation(0.016f);
    paint.Draw(huge);
    CHECK(huge.DebugLineLayoutCreations() - beforeOffscreenEdit < 128);

    // 换行模式在 10000 行历史上同样只构建当前视口，不因全量度量失效而常驻布局。
    huge.SetWrapMode(TextEdit::WrapMode::WidgetWidth);
    CHECK(huge.DebugCachedLineLayouts() == 0);
    const unsigned long long beforeHugeWrap = huge.DebugLineLayoutCreations();
    doLayout(huge);
    paint.Draw(huge);
    CHECK(huge.DebugLineLayoutCreations() - beforeHugeWrap < 128);
    CHECK(huge.DebugCachedLineLayouts() < 128);

    huge.ReleaseDeviceResources();
    CHECK(huge.DebugCachedLineLayouts() == 0);
    paint.Draw(huge);
    CHECK(huge.DebugCachedLineLayouts() > 0 && huge.DebugCachedLineLayouts() < 128);

    // 随机区间编辑 + 撤销/重做对照：覆盖跨行删除、拆分、空替换和前缀/后缀迁移。
    TextEdit fuzz;
    std::wstring ref = L"alpha\nbeta\ngamma\ndelta\n";
    fuzz.SetPlainText(ref);
    std::mt19937 rng(0x5A17u);
    bool fuzzOk = true;
    for (int it = 0; it < 400 && fuzzOk; ++it) {
        const int oldSize = (int)ref.size();
        int pos = oldSize == 0 ? 0 : (int)(rng() % (unsigned)(oldSize + 1));
        if ((rng() & 7u) == 0 && oldSize > 0) {
            const size_t nl = ref.find(L'\n');
            if (nl != std::wstring::npos) pos = (int)nl;
        }
        int len = oldSize == 0 ? 0
            : (int)(rng() % (unsigned)min(12, oldSize - pos + 1));
        if ((rng() & 5u) == 0) len = 0;
        std::wstring ins;
        switch (rng() % 6u) {
        case 0: ins = L""; break;
        case 1: ins = L"x"; break;
        case 2: ins = L"\n"; break;
        case 3: ins = L"ab\ncd\n"; break;
        case 4: ins = L"\n\n"; break;
        default: ins = L"Z"; break;
        }
        const std::wstring before = ref;
        const int beforeLines = fuzz.LineCount();
        const bool expectChange = len > 0 || !ins.empty();
        const bool changed = fuzz.ReplaceRange(pos, len, ins);
        if (changed) ref.replace((size_t)pos, (size_t)len, ins);
        int expectedLines = 1;
        for (wchar_t ch : ref) if (ch == L'\n') ++expectedLines;
        if (changed != expectChange || fuzz.GetTextView() != ref ||
            fuzz.LineCount() != expectedLines) {
            fuzzOk = false;
            break;
        }
        if (changed) {
            if (fuzz.GetCursorPosition() !=
                min((int)ref.size(), pos + (int)ins.size())) {
                fuzzOk = false;
                break;
            }
            fuzz.Undo();
            if (fuzz.GetTextView() != before || fuzz.LineCount() != beforeLines) {
                fuzzOk = false;
                break;
            }
            fuzz.Redo();
            if (fuzz.GetTextView() != ref || fuzz.LineCount() != expectedLines) {
                fuzzOk = false;
                break;
            }
        }
        if (ref.size() > 1200) {
            ref.erase(0, 400);
            fuzz.SetPlainText(ref);
        }
    }
    CHECK(fuzzOk);
}

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "input-data", test_community_input_and_data_layers },
        { "modern-controls", test_community_modern_controls },
        { "textedit-incremental", test_textedit_incremental_editing },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "input-controls");
}
