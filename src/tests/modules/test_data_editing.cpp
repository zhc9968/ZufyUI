// ============================================================================
// src/tests/modules/test_data_editing.cpp
// User-editable data views (Flyout editing) and arbitrary ListView content.
// ============================================================================
#include "test_pch.h"
#include "test_harness.h"

template<class T>
static T* FindFirstOfType(UIElement* root) {
    if (!root) return nullptr;
    if (auto* found = dynamic_cast<T*>(root)) return found;
    root->RefreshChildren();
    for (UIElement* child : root->GetChildren())
        if (auto* found = FindFirstOfType<T>(child)) return found;
    return nullptr;
}

static Button* FindButtonByText(UIElement* root, const std::wstring& text) {
    if (!root) return nullptr;
    if (auto* button = dynamic_cast<Button*>(root))
        if (button->GetText() == text) return button;
    root->RefreshChildren();
    for (UIElement* child : root->GetChildren())
        if (auto* found = FindButtonByText(child, text)) return found;
    return nullptr;
}

static Label* FindLabelByText(UIElement* root, const std::wstring& text) {
    if (!root) return nullptr;
    if (auto* label = dynamic_cast<Label*>(root))
        if (label->GetText() == text) return label;
    root->RefreshChildren();
    for (UIElement* child : root->GetChildren())
        if (auto* found = FindLabelByText(child, text)) return found;
    return nullptr;
}

static bool ClickAt(Window* window, float x, float y) {
    if (!window || !window->GetHwnd()) return false;
    const float scale = window->GetDpiScale() / 96.0f;
    const LPARAM point = MAKELPARAM(lround(x * scale), lround(y * scale));
    SendMessageW(window->GetHwnd(), WM_MOUSEMOVE, 0, point);
    SendMessageW(window->GetHwnd(), WM_LBUTTONDOWN, MK_LBUTTON, point);
    SendMessageW(window->GetHwnd(), WM_LBUTTONUP, 0, point);
    return true;
}

static bool ClickElement(UIElement* element) {
    if (!element) return false;
    Window* window = element->GetWindow();
    Rect r = element->GetArrangedRect();
    return ClickAt(window, r.x + r.width * 0.5f, r.y + r.height * 0.5f);
}

static Flyout* ActiveEditFlyout(UIElement* view) {
    view->RefreshChildren();
    const auto& children = view->GetChildren();
    for (auto it = children.rbegin(); it != children.rend(); ++it) {
        if (auto* anchor = dynamic_cast<DataEditAnchor*>(*it))
            return anchor->GetFlyout().get();
    }
    return nullptr;
}

static void test_table_flyout_edit_validation_and_cancel() {
    std::printf("Flyout data editing: TableView validation / commit / cancel\n");
    Window window;
    CHECK(window.Create(760, 520, L"data-edit-table"));
    auto root = std::make_shared<ColumnBox>();
    root->SetMargin(Thickness(12.0f));
    window.SetRootLayout(root);

    auto table = std::make_shared<TableView>();
    table->SetCellLabelProvider(2, 2, [](int row, int col, Label& label) {
        label.SetTextFast(row == 0 ? (col == 0 ? L"A" : L"one") : (col == 0 ? L"B" : L"two"));
    });
    table->SetHeaderLabel(0, L"Key");
    table->SetHeaderLabel(1, L"Value");
    table->SetColumnWidth(0, 140.0f);
    table->SetColumnWidth(1, 180.0f);
    table->SetWidth(420.0f);
    table->SetHeight(170.0f);
    table->SetColumnEditor(1, DataEditKind::Text);
    root->AddChild(table);

    std::wstring model = L"one";
    int commits = 0;
    int cancels = 0;
    table->SetEditCommitter([&](const DataEditRequest& request, const std::wstring& value) {
        if (request.row != 0 || request.column != 1) return DataEditResult::Reject(L"wrong cell");
        model = value;
        ++commits;
        return DataEditResult::Accept();
    });
    table->SetEditValidator([](const DataEditRequest&, const std::wstring& value) {
        return value.empty() ? DataEditResult::Reject(L"Value is required") : DataEditResult::Accept();
    });
    table->EditCommitted.connect([&](const DataEditRequest&, const std::wstring&) {});
    table->EditCanceled.connect([&](const DataEditRequest&) { ++cancels; });

    window.Show();
    window.RenderNowSync();
    table->RefreshChildren();
    Label* valueCell = nullptr;
    for (UIElement* child : table->GetChildren()) {
        if (auto* label = dynamic_cast<Label*>(child))
            if (label->GetText() == L"one") { valueCell = label; break; }
    }
    CHECK(valueCell != nullptr);
    if (valueCell) {
        const Rect cellRect = valueCell->GetArrangedRect();
        ClickAt(&window, cellRect.x + cellRect.width * 0.5f, cellRect.y + cellRect.height * 0.5f);
        ClickAt(&window, cellRect.x + cellRect.width * 0.5f, cellRect.y + cellRect.height * 0.5f);
    }
    CHECK(table->IsEditing());
    auto current = table->CurrentEdit();
    CHECK(current && current->kind == DataEditRequest::Kind::TableCell);
    CHECK(current && current->row == 0 && current->column == 1 && current->text == L"one");
    CHECK(current && current->columnTitle == L"Value");

    Flyout* flyout = ActiveEditFlyout(table.get());
    CHECK(flyout && flyout->IsOpen());
    UIElement* anchor = table->GetChildren().back();
    CHECK(anchor && anchor->GetFlyout().get() == flyout);
    UIElement* content = flyout ? flyout->GetContent().get() : nullptr;
    auto* edit = FindFirstOfType<TextBox>(content);
    auto* apply = FindButtonByText(content, L"Apply");
    auto* cancel = FindButtonByText(content, L"Cancel");
    CHECK(edit && apply && cancel);

    edit->SetText(L"");
    CHECK(ClickElement(apply));
    CHECK(table->IsEditing());
    CHECK(model == L"one" && commits == 0);
    CHECK(table->GetEditError() == L"Value is required");
    CHECK(edit->IsError());
    CHECK(flyout && flyout->IsOpen());
    auto* error = dynamic_cast<Label*>(content->GetChildren()[2]);
    CHECK(error && error->IsVisible() && error->GetText() == L"Value is required");

    edit->SetText(L"changed");
    CHECK(ClickElement(apply));
    CHECK(!table->IsEditing());
    CHECK(model == L"changed" && commits == 1);
    CHECK(flyout && !flyout->IsOpen());

    CHECK(!table->IsEditing());
    SendMessageW(window.GetHwnd(), WM_KEYDOWN, VK_F2, 0);
    CHECK(table->IsEditing());
    flyout = ActiveEditFlyout(table.get());
    content = flyout ? flyout->GetContent().get() : nullptr;
    cancel = FindButtonByText(content, L"Cancel");
    CHECK(cancel != nullptr);
    CHECK(ClickElement(cancel));
    CHECK(!table->IsEditing());
    CHECK(cancels == 1 && commits == 1 && model == L"changed");

    CHECK(table->BeginEdit(0, 1));
    flyout = ActiveEditFlyout(table.get());
    CHECK(flyout && flyout->IsOpen());
    flyout->Hide();   // outside click/Escape eventually reaches the same Closed path
    CHECK(!table->IsEditing());
    CHECK(cancels == 2 && commits == 1);
}

static void test_data_edit_localization() {
    std::printf("Flyout data editing: built-in labels switch to Chinese\n");
    const DataEditController::Lang saved = DataEditController::GetLanguage();
    DataEditController::SetLanguage(DataEditController::Lang::Chinese);
    CHECK(DataEditController::GetLanguage() == DataEditController::Lang::Chinese);

    DataEditRequest request;
    request.text = L"abc";
    DataEditorSpec spec;
    spec.kind = DataEditKind::Text;
    DataEditActions actions;
    auto textSession = detail::MakeBuiltInDataEditor(request, spec, actions);
    CHECK(textSession.content != nullptr);
    if (textSession.content) {
        CHECK(FindLabelByText(textSession.content.get(), L"编辑值") != nullptr);
        CHECK(FindButtonByText(textSession.content.get(), L"取消") != nullptr);
        CHECK(FindButtonByText(textSession.content.get(), L"应用") != nullptr);
    }

    spec.kind = DataEditKind::Boolean;
    auto booleanSession = detail::MakeBuiltInDataEditor(request, spec, actions);
    CHECK(booleanSession.content != nullptr);
    if (booleanSession.content)
        CHECK(FindLabelByText(booleanSession.content.get(), L"启用") != nullptr);

    CHECK(viewcore::ExceptionMessage(
        std::make_exception_ptr(std::runtime_error(""))) == L"异步加载失败");

    {
        Window window;
        CHECK(window.Create(720, 420, L"data-edit-localization-list"));
        auto root = std::make_shared<ColumnBox>();
        root->SetMargin(Thickness(12.0f));
        auto list = std::make_shared<ListView>();
        list->SetWidth(320.0f);
        list->SetHeight(110.0f);
        list->AddItem(L"alpha");
        list->SetEditCommitter([](const DataEditRequest&, const std::wstring&) {
            return DataEditResult::Accept();
        });
        root->AddChild(list);

        auto tree = std::make_shared<TreeView>();
        tree->SetWidth(360.0f);
        tree->SetHeight(160.0f);
        auto node = tree->AddRoot(std::vector<std::wstring>{ L"Root" });
        tree->SetEditCommitter([](const DataEditRequest&, const std::wstring&) {
            return DataEditResult::Accept();
        });
        root->AddChild(tree);
        window.SetRootLayout(root);
        window.Show();
        window.RenderNowSync();

        CHECK(list->BeginEdit(0));
        auto listRequest = list->CurrentEdit();
        CHECK(listRequest && listRequest->columnTitle == L"编辑条目");
        Flyout* flyout = ActiveEditFlyout(list.get());
        UIElement* content = flyout ? flyout->GetContent().get() : nullptr;
        CHECK(FindLabelByText(content, L"编辑条目") != nullptr);
        list->CancelEdit();

        CHECK(tree->BeginEdit(node, 0));
        auto treeRequest = tree->CurrentEdit();
        CHECK(treeRequest && treeRequest->columnTitle == L"名称");
        tree->CancelEdit();
    }

    DataEditController::SetLanguage(saved);
    CHECK(DataEditController::GetLanguage() == saved);
}


static void test_custom_flyout_content_and_config() {
    std::printf("Flyout data editing: custom content and Flyout configuration\n");
    Window window;
    CHECK(window.Create(760, 520, L"data-edit-custom"));
    auto root = std::make_shared<ColumnBox>();
    root->SetMargin(Thickness(12.0f));
    window.SetRootLayout(root);

    auto table = std::make_shared<TableView>();
    table->SetCellLabelProvider(1, 1, [](int, int, Label& label) { label.SetTextFast(L"10"); });
    table->SetHeaderLabel(0, L"Amount");
    table->SetColumnWidth(0, 180.0f);
    table->SetHeight(120.0f);
    root->AddChild(table);

    std::shared_ptr<UIElement> customRoot;
    std::shared_ptr<TextBox> customInput;
    int configured = 0;
    int commits = 0;
    bool sawNodeKind = false;
    table->SetColumnEditorFactory(0, [&](const DataEditRequest& request,
                                         const DataEditActions& actions) {
        sawNodeKind = request.kind == DataEditRequest::Kind::TableCell &&
            request.row == 0 && request.column == 0;
        auto panel = std::make_shared<RowBox>();
        panel->SetSpacing(6.0f);
        customInput = std::make_shared<TextBox>();
        customInput->SetWidth(130.0f);
        customInput->SetText(request.text);
        auto apply = std::make_shared<Button>(L"Custom Apply");
        apply->SetWidth(120.0f);
        apply->Clicked.connect([actions] { if (actions.commit) actions.commit(); });
        panel->AddChild(customInput);
        panel->AddChild(apply);
        customRoot = panel;
        DataEditorSession session;
        session.content = panel;
        session.focusTarget = customInput;
        session.readValue = [box = customInput] { return box->GetText(); };
        session.setError = [box = customInput](const std::wstring& message) {
            box->SetError(!message.empty());
        };
        return session;
    });
    table->SetEditorFlyout([&](Flyout& flyout) {
        ++configured;
        flyout.SetPlacement(FlyoutPlacement::Top);
        flyout.SetArrowVisible(false);
        flyout.SetMaxSize(500.0f, 420.0f);
    });
    table->SetEditCommitter([&](const DataEditRequest&, const std::wstring& value) {
        ++commits;
        return DataEditResult(value == L"42", L"Only 42 is accepted");
    });

    window.Show();
    window.RenderNowSync();
    CHECK(table->BeginEdit(0, 0));
    CHECK(configured == 1 && sawNodeKind && customRoot && customInput);
    Flyout* flyout = ActiveEditFlyout(table.get());
    CHECK(flyout && flyout->IsOpen());
    CHECK(flyout && flyout->GetContent() == customRoot);
    customInput->SetText(L"41");
    auto* apply = FindButtonByText(customRoot.get(), L"Custom Apply");
    CHECK(apply && ClickElement(apply));
    CHECK(table->IsEditing() && commits == 1 && table->GetEditError() == L"Only 42 is accepted");
    CHECK(customInput->IsError());
    customInput->SetText(L"42");
    CHECK(ClickElement(apply));
    CHECK(!table->IsEditing() && commits == 2);
}

static void test_list_and_tree_flyout_editing() {
    std::printf("Flyout data editing: ListView / TreeView / DataGrid compatibility\n");
    Window window;
    CHECK(window.Create(820, 560, L"data-edit-list-tree"));
    auto root = std::make_shared<ColumnBox>();
    root->SetMargin(Thickness(12.0f));
    window.SetRootLayout(root);

    auto list = std::make_shared<ListView>();
    list->SetWidth(320.0f);
    list->SetHeight(110.0f);
    list->AddItem(L"alpha");
    list->AddItem(L"beta");
    root->AddChild(list);
    std::wstring listValue;
    int listCommits = 0;
    int listCancels = 0;
    list->EditCanceled.connect([&](const DataEditRequest&) { ++listCancels; });
    list->SetEditCommitter([&](const DataEditRequest& request, const std::wstring& value) {
        if (request.kind != DataEditRequest::Kind::ListItem || request.row != 0)
            return DataEditResult::Reject(L"bad target");
        listValue = value;
        list->SetItem(request.row, value);
        ++listCommits;
        return DataEditResult::Accept();
    });

    auto tree = std::make_shared<TreeView>();
    tree->SetWidth(380.0f);
    tree->SetHeight(160.0f);
    tree->SetColumnCount(2);
    tree->SetHeaderLabels({ L"Name", L"Role" });
    auto node = tree->AddRoot(std::vector<std::wstring>{ L"Root", L"admin" });
    root->AddChild(tree);
    std::wstring treeValue;
    std::shared_ptr<TreeNode> treeTarget;
    int treeCommits = 0;
    tree->SetEditCommitter([&](const DataEditRequest& request, const std::wstring& value) {
        if (request.kind != DataEditRequest::Kind::TreeNode || request.node != node ||
            request.column != 1) return DataEditResult::Reject(L"bad tree target");
        treeTarget = request.node;
        treeValue = value;
        ++treeCommits;
        return DataEditResult::Accept();
    });

    Window gridWindow;
    CHECK(gridWindow.Create(720, 440, L"data-edit-datagrid"));
    auto gridRoot = std::make_shared<ColumnBox>();
    gridRoot->SetMargin(Thickness(10.0f));
    gridWindow.SetRootLayout(gridRoot);
    auto backing = std::make_shared<std::vector<std::vector<std::wstring>>>(
        std::vector<std::vector<std::wstring>>{ { L"alpha", L"1" } });
    auto source = std::make_shared<ViewDataSource>();
    source->rows = 1;
    source->columns = 2;
    source->header = [](int col) { return col == 0 ? L"Name" : L"Rank"; };
    source->read = [backing](int row, int col) { return backing->at((size_t)row).at((size_t)col); };
    source->write = [backing](int row, int col, const std::wstring& value) {
        backing->at((size_t)row).at((size_t)col) = value;
    };
    auto grid = std::make_shared<DataGrid>();
    grid->SetHeight(140.0f);
    grid->SetSource(source);
    grid->SetEditor(1, GridEditor::Text);
    gridRoot->AddChild(grid);

    window.Show();
    gridWindow.Show();
    window.RenderNowSync();
    gridWindow.RenderNowSync();

    CHECK(list->BeginEdit(0));
    Flyout* flyout = ActiveEditFlyout(list.get());
    CHECK(flyout && flyout->IsOpen());
    UIElement* content = flyout ? flyout->GetContent().get() : nullptr;
    auto* edit = FindFirstOfType<TextBox>(content);
    auto* apply = FindButtonByText(content, L"Apply");
    CHECK(edit && apply);
    edit->SetText(L"alpha-edited");
    CHECK(ClickElement(apply));
    CHECK(listValue == L"alpha-edited" && listCommits == 1);
    CHECK(list->GetItemText(0) == L"alpha-edited");
    CHECK(listCancels == 0);

    CHECK(tree->BeginEdit(node, 1));
    flyout = ActiveEditFlyout(tree.get());
    CHECK(flyout && flyout->IsOpen());
    content = flyout ? flyout->GetContent().get() : nullptr;
    edit = FindFirstOfType<TextBox>(content);
    apply = FindButtonByText(content, L"Apply");
    CHECK(edit && apply);
    edit->SetText(L"owner");
    CHECK(ClickElement(apply));
    CHECK(treeValue == L"owner" && treeCommits == 1 && treeTarget == node);

    CHECK(grid->BeginEdit(0, 1));
    flyout = ActiveEditFlyout(grid.get());
    CHECK(flyout && flyout->IsOpen());
    content = flyout ? flyout->GetContent().get() : nullptr;
    edit = FindFirstOfType<TextBox>(content);
    apply = FindButtonByText(content, L"Apply");
    CHECK(edit && apply);
    edit->SetText(L"7");
    CHECK(ClickElement(apply));
    CHECK(backing->at(0)[1] == L"7");
    CHECK(grid->Undo() && backing->at(0)[1] == L"1");
    CHECK(grid->Redo() && backing->at(0)[1] == L"7");
}

static void test_list_arbitrary_content_and_button_mode() {
    std::printf("ListView arbitrary UIElement items and provider\n");
    Window window;
    CHECK(window.Create(760, 540, L"list-any-content"));
    auto root = std::make_shared<ColumnBox>();
    root->SetMargin(Thickness(12.0f));
    window.SetRootLayout(root);

    auto list = std::make_shared<ListView>();
    list->SetWidth(360.0f);
    list->SetHeight(170.0f);
    list->SetButtonMode(true);
    list->SetButtonSpacing(8.0f);
    list->SetItemHeight(38.0f);
    list->SetItemContentPadding(Thickness(2.0f));

    int buttonClicks = 0;
    auto row = std::make_shared<RowBox>();
    row->SetSpacing(6.0f);
    auto action = std::make_shared<Button>(L"Action");
    action->SetWidth(92.0f);
    action->SetHeight(24.0f);
    action->Clicked.connect([&] { ++buttonClicks; });
    auto caption = std::make_shared<Label>(L"Custom row");
    row->AddChild(action);
    row->AddChild(caption);
    CHECK(list->AddItemContent(row, L"custom"));
    list->AddItem(L"plain item");
    root->AddChild(list);

    window.Show();
    window.RenderNowSync();
    CHECK(list->GetItemContent(0) == row);
    CHECK(row->GetParent() == list.get());
    CHECK(list->GetItemCount() == 2);

    const Rect listRect = list->GetArrangedRect();
    const Rect rowRect = row->GetArrangedRect();
    CHECK(rowRect.x >= listRect.x + 4.0f);
    CHECK(rowRect.x + rowRect.width <= listRect.x + listRect.width - 4.0f);
    CHECK(rowRect.y >= listRect.y + 4.0f);
    CHECK(rowRect.y + rowRect.height <= listRect.y + 38.0f - 4.0f);

    CHECK(ClickElement(action.get()));
    CHECK(buttonClicks == 1);
    CHECK(list->GetSelectedIndex() == -1);   // interactive content consumes the click

    // Empty space in the same content row still behaves as row selection.
    const Rect rowR = row->GetArrangedRect();
    CHECK(ClickAt(&window, rowR.x + rowR.width - 6.0f, rowR.y + rowR.height * 0.5f));
    CHECK(list->GetSelectedIndex() == 0);

    // Hover over nested interactive content still highlights the owning row.
    const Rect actionRect = action->GetArrangedRect();
    const float scale = window.GetDpiScale() / 96.0f;
    int liveHoverTicks = 0;
    auto liveHoverConnection = window.HoverTick.connect([&] { ++liveHoverTicks; });
    CHECK(PumpUntil([&] { return liveHoverTicks > 0; }, 1500));
    liveHoverConnection.disconnect();
    int hoverTimerTicks = 0;
    auto hoverTimerConnection = window.HoverTick.connect([&] { ++hoverTimerTicks; });
    SendMessageW(window.GetHwnd(), WM_MOUSEMOVE, 0,
        MAKELPARAM(lround((actionRect.x + actionRect.width * 0.5f) * scale),
            lround((actionRect.y + actionRect.height * 0.5f) * scale)));
    // Drive the production WM_TIMER (id 1) handler synchronously. Waiting for the OS
    // timer here would first dispatch WM_MOUSELEAVE queued by TrackMouseEvent because a
    // synthetic WM_MOUSEMOVE does not move the desktop pointer.
    SendMessageW(window.GetHwnd(), WM_TIMER, 1, 0);
    CHECK(hoverTimerTicks > 0);
    CHECK(list->GetHoveredIndex() == 0);
    hoverTimerConnection.disconnect();

    CHECK(list->MoveItem(0, 1));
    CHECK(list->GetItemContent(0) == nullptr && list->GetItemContent(1) == row);
    window.RenderNowSync();
    const Rect moved = row->GetArrangedRect();
    CHECK(moved.y > rowRect.y);
    const Rect movedAction = action->GetArrangedRect();
    CHECK(movedAction.y > actionRect.y);
    CHECK(ClickElement(action.get()));
    CHECK(buttonClicks == 2);

    list->SetItemDisabled(1, true);
    CHECK(ClickElement(action.get()));
    CHECK(buttonClicks == 2);   // disabled row blocks interactive content too
    list->SetItemDisabled(1, false);

    CHECK(list->ClearItemContent(1));
    CHECK(row->GetParent() == nullptr);
    CHECK(list->GetItemContent(1) == nullptr);

    // Virtual lazy content provider: only visible rows are materialized.
    auto virtualList = std::make_shared<ListView>();
    virtualList->SetWidth(340.0f);
    virtualList->SetHeight(110.0f);
    virtualList->SetItemHeight(30.0f);
    virtualList->SetItemContentPadding(Thickness(1.0f));
    root->AddChild(virtualList);
    std::unordered_map<int, int> clicks;
    int created = 0;
    CHECK(virtualList->SetItemContentProvider(200, [&](int sourceRow) {
        ++created;
        auto widget = std::make_shared<RowBox>();
        widget->SetSpacing(4.0f);
        auto button = std::make_shared<Button>(L"#" + std::to_wstring(sourceRow));
        button->SetWidth(96.0f);
        button->SetHeight(24.0f);
        button->Clicked.connect([&clicks, sourceRow] { ++clicks[sourceRow]; });
        widget->AddChild(button);
        widget->AddChild(std::make_shared<Label>(L"provided"));
        return widget;
    }));
    window.RenderNowSync();
    CHECK(created > 0 && created < 20);
    CHECK(virtualList->GetItemContent(0) != nullptr);

    virtualList->ScrollToItem(150);
    virtualList->UpdateAnimation(100.0f);
    window.RenderNowSync();
    auto farContent = virtualList->GetItemContent(150);
    CHECK(farContent != nullptr);
    CHECK(farContent && farContent->GetParent() == virtualList.get());
    CHECK(created < 40);
    if (farContent) {
        auto* farButton = FindFirstOfType<Button>(farContent.get());
        CHECK(farButton && ClickElement(farButton));
        CHECK(clicks[150] == 1);
        const Rect vr = virtualList->GetArrangedRect();
        const Rect fr = farContent->GetArrangedRect();
        CHECK(fr.y >= vr.y - 0.5f && fr.y + fr.height <= vr.y + vr.height + 0.5f);
    }

    int resetCreatedBefore = created;
    virtualList->NotifyReset();
    window.RenderNowSync();
    CHECK(created > resetCreatedBefore);
    virtualList->Clear();
    CHECK(virtualList->GetItemCount() == 0);
}

static void test_table_arbitrary_control_cells() {
    std::printf("TableView arbitrary UIElement cells and bounded provider\n");
    Window window;
    CHECK(window.Create(760, 540, L"table-any-content"));
    auto root = std::make_shared<ColumnBox>();
    root->SetMargin(Thickness(12.0f));
    window.SetRootLayout(root);

    auto table = std::make_shared<TableView>();
    table->SetWidth(420.0f);
    table->SetHeight(150.0f);
    table->SetRowHeight(28.0f);
    table->SetColumnCount(2);
    table->SetRowCount(3);
    table->SetCellContentPadding(Thickness(2.0f));
    int clicks = 0;
    auto button = std::make_shared<Button>(L"CellAction");
    button->SetWidth(96.0f);
    button->SetHeight(22.0f);
    button->Clicked.connect([&] { ++clicks; });
    auto toggle = std::make_shared<ToggleSwitch>(false);
    toggle->SetLabel(L"CellToggle");
    CHECK(table->SetCellContent(0, 0, button));
    CHECK(table->SetCellContent(0, 0, button)); // idempotent same owner/key
    CHECK(table->SetCellContent(0, 1, toggle));
    table->SetItem(0, 1, L"b");
    table->SetItem(1, 1, L"a");
    table->SetItem(2, 1, L"c");
    table->SetRowHeight(28.0f);
    root->AddChild(table);
    window.Show();
    window.RenderNowSync();
    CHECK(table->GetCellContent(0, 0) == button);
    CHECK(button->GetParent() == table.get());
    const Rect tableR = table->GetArrangedRect();
    const Rect buttonR = button->GetArrangedRect();
    CHECK(buttonR.x >= tableR.x);
    CHECK(buttonR.x + buttonR.width <= tableR.x + tableR.width);
    CHECK(ClickElement(button.get()));
    CHECK(clicks == 1);
    CHECK(toggle->GetParent() == table.get());
    CHECK(ClickElement(toggle.get()));
    CHECK(toggle->IsOn());
    table->UpdateAnimation(0.06f);
    CHECK(toggle->DebugAnimationProgress() > 0.0f && toggle->DebugAnimationProgress() < 1.0f);
    table->UpdateAnimation(0.30f);
    CHECK(toggle->DebugAnimationProgress() >= 0.999f);

    // Sorting the model remaps pinned content with its source row.
    table->SortByColumn(1, true);
    CHECK(table->GetCellContent(1, 0) == button);
    CHECK(table->GetCellContent(0, 0) == nullptr);
    CHECK(table->GetCellContent(1, 1) == toggle);
    window.RenderNowSync();
    CHECK(ClickElement(button.get()));
    CHECK(clicks == 2);

    // Provider cells materialize only for the visible viewport and evict
    // previous rows after scrolling instead of growing with visited rows.
    auto providerTable = std::make_shared<TableView>();
    providerTable->SetWidth(420.0f);
    providerTable->SetHeight(126.0f);
    providerTable->SetRowHeight(26.0f);
    int created = 0;
    std::unordered_map<int, int> providerClicks;
    CHECK(providerTable->SetCellContentProvider(500, 2, [&](int row, int col) -> std::shared_ptr<UIElement> {
        if (col != 0) return nullptr;
        ++created;
        auto b = std::make_shared<Button>(L"#" + std::to_wstring(row));
        b->SetWidth(84.0f);
        b->SetHeight(20.0f);
        b->Clicked.connect([&providerClicks, row] { ++providerClicks[row]; });
        return b;
    }));
    root->AddChild(providerTable);
    window.RenderNowSync();
    CHECK(created > 0 && created < 20);
    CHECK(providerTable->GetCachedCellContentCount() == (size_t)created);
    auto firstContent = providerTable->GetCellContent(0, 0);
    CHECK(firstContent && firstContent->GetParent() == providerTable.get());
    providerTable->ScrollToCell(400, 0);
    providerTable->UpdateAnimation(100.0f);
    window.RenderNowSync();
    CHECK(providerTable->GetCachedCellContentCount() < 20);
    if (firstContent) CHECK(firstContent->GetParent() == nullptr);
    auto farContent = providerTable->GetCellContent(400, 0);
    CHECK(farContent && farContent->GetParent() == providerTable.get());
    if (auto* farButton = FindFirstOfType<Button>(farContent.get())) {
        CHECK(ClickElement(farButton));
        CHECK(providerClicks[400] == 1);
    } else {
        CHECK(false);
    }

    // Explicit clear detaches without touching external shared ownership.
    CHECK(table->ClearCellContent(1, 0));
    CHECK(button->GetParent() == nullptr);
    CHECK(table->GetCellContent(1, 0) == nullptr);
}

static void test_tree_arbitrary_control_nodes() {
    std::printf("TreeView arbitrary UIElement node content and lifecycle\n");
    Window window;
    CHECK(window.Create(820, 560, L"tree-any-content"));
    auto root = std::make_shared<ColumnBox>();
    root->SetMargin(Thickness(12.0f));
    window.SetRootLayout(root);

    auto tree = std::make_shared<TreeView>();
    tree->SetWidth(460.0f);
    tree->SetHeight(150.0f);
    tree->SetRowHeight(30.0f);
    tree->SetColumnCount(2);
    tree->SetHeaderLabels({ L"节点", L"控件" });
    tree->SetColumnWidth(0, 200.0f);
    tree->SetColumnWidth(1, 200.0f);
    tree->SetNodeContentPadding(Thickness(3.0f));
    tree->SetUseCache(false);
    for (int i = 0; i < 120; ++i)
        tree->AddRoot(std::vector<std::wstring>{ L"node " + std::to_wstring(i), L"" });

    int created = 0;
    std::unordered_map<int, int> toggles;
    tree->SetNodeContentProvider([&](const std::shared_ptr<TreeNode>& node, int col) -> std::shared_ptr<UIElement> {
        if (!node || col != 1) return nullptr;
        ++created;
        int id = std::stoi(node->columns[0]->GetText().substr(5));
        auto toggle = std::make_shared<ToggleSwitch>(false);
        toggle->SetLabel(L"En " + std::to_wstring(id));
        toggle->Connect(toggle->Toggled, [&toggles, id](bool) { ++toggles[id]; });
        return toggle;
    });
    root->AddChild(tree);
    window.Show();
    window.RenderNowSync();
    CHECK(created > 0 && created < 24);
    CHECK(tree->GetCachedNodeContentCount() == (size_t)created);
    auto firstNode = tree->GetRootAt(0);
    auto firstContent = tree->GetNodeContent(firstNode, 1);
    CHECK(firstContent && firstContent->GetParent() == tree.get());
    auto* firstToggle = FindFirstOfType<ToggleSwitch>(firstContent.get());
    CHECK(firstToggle != nullptr);
    if (firstToggle) {
        CHECK(ClickElement(firstToggle));
        CHECK(firstToggle->IsOn());
        CHECK(toggles[0] == 1);
        tree->UpdateAnimation(0.06f);
        CHECK(firstToggle->DebugAnimationProgress() > 0.0f &&
              firstToggle->DebugAnimationProgress() < 1.0f);
        tree->UpdateAnimation(0.30f);
        CHECK(firstToggle->DebugAnimationProgress() >= 0.999f);
    }

    // Scrolling far away evicts provider-created controls and clears parent.
    tree->ScrollToNode(tree->GetRootAt(110));
    tree->UpdateAnimation(100.0f);
    window.RenderNowSync();
    CHECK(tree->GetCachedNodeContentCount() < 24);
    if (firstContent) CHECK(firstContent->GetParent() == nullptr);
    auto farNode = tree->GetRootAt(110);
    auto farContent = tree->GetNodeContent(farNode, 1);
    CHECK(farContent && farContent->GetParent() == tree.get());

    // Explicit pinned content follows node lifetime and is detached on remove.
    auto pinned = std::make_shared<Button>(L"Pinned node action");
    CHECK(tree->SetNodeContent(firstNode, 0, pinned));
    CHECK(pinned->GetParent() == tree.get());
    tree->RemoveNode(firstNode);
    CHECK(pinned->GetParent() == nullptr);
    CHECK(tree->GetNodeContent(firstNode, 0) == nullptr);

    // Removing a subtree detaches provider content owned by descendants.
    auto parent = tree->AddRoot(std::vector<std::wstring>{ L"parent", L"" });
    auto child = tree->AddChild(parent, std::vector<std::wstring>{ L"child", L"" });
    tree->ExpandNode(parent, false);
    auto childToggle = std::make_shared<ToggleSwitch>(false);
    CHECK(tree->SetNodeContent(child, 1, childToggle));
    CHECK(childToggle->GetParent() == tree.get());
    tree->RemoveNode(parent);
    CHECK(childToggle->GetParent() == nullptr);
}

static bool Near(float a, float b, float epsilon = 0.75f) {
    return fabs(a - b) <= epsilon;
}

static void test_data_view_auto_sizing() {
    std::printf("Data views: variable size metrics, auto sizing, live updates and overrides\n");

    viewcore::RowMetrics metrics;
    metrics.ResetExtents({ 20.0f, 40.0f, 30.0f }, 20.0f);
    CHECK(Near(metrics.Top(1), 20.0f, 0.01f));
    CHECK(Near(metrics.Top(2), 60.0f, 0.01f));
    CHECK(metrics.RowAt(0.0f) == 0);
    CHECK(metrics.RowAt(20.0f) == 1);
    CHECK(metrics.RowAt(59.9f) == 1);
    CHECK(metrics.RowAt(60.0f) == 2);
    CHECK(metrics.FirstBottomAfter(20.0f) == 1);
    CHECK(metrics.LastTopBefore(60.0f) == 1);
    metrics.SetExtent(0, 50.0f);
    CHECK(Near(metrics.Top(2), 90.0f, 0.01f));
    CHECK(metrics.RowAt(45.0f) == 0);

    // ListView: content desired height, min/max clamp, per-source override,
    // live content resize, reverse sorting and filtering.
    {
        ListView list;
        list.SetWidth(280.0f);
        list.SetHeight(190.0f);
        list.SetItemContentPadding(Thickness(2.0f, 2.0f, 2.0f, 2.0f));
        CHECK(list.SetItemContentProvider(6, [](int row) -> std::shared_ptr<UIElement> {
            auto label = std::make_shared<Label>(L"row " + std::to_wstring(row));
            label->SetUseCache(false);
            label->SetWidth(80.0f);
            label->SetHeight(20.0f + row * 8.0f);
            return label;
        }));
        list.SetAutoItemHeightLimits(12.0f, 50.0f);
        list.SetAutoItemHeight(true);
        list.Arrange(Rect(0.0f, 0.0f, 280.0f, 190.0f));
        list.RefreshChildren();
        CHECK(Near(list.GetItemHeightAt(0), 24.0f));
        CHECK(Near(list.GetItemHeightAt(1), 32.0f));
        CHECK(Near(list.GetItemHeightAt(2), 40.0f));
        CHECK(Near(list.GetItemHeightAt(3), 48.0f));
        CHECK(Near(list.GetItemHeightAt(4), 50.0f));
        CHECK(Near(list.GetItemHeightAt(5), 50.0f));
        auto row0 = list.GetItemContent(0);
        auto row2 = list.GetItemContent(2);
        CHECK(row0 && row2);
        if (row0 && row2) {
            CHECK(Near(row2->GetArrangedRect().y - row0->GetArrangedRect().y, 56.0f));
            CHECK(Near(row0->GetArrangedRect().height, 20.0f));
        }

        list.SetItemHeightAt(1, 64.0f);
        list.Arrange(Rect(0.0f, 0.0f, 280.0f, 190.0f));
        list.RefreshChildren();
        CHECK(Near(list.GetItemHeightAt(1), 64.0f));
        CHECK(list.ClearItemHeightAt(1));
        list.Arrange(Rect(0.0f, 0.0f, 280.0f, 190.0f));
        list.RefreshChildren();
        CHECK(Near(list.GetItemHeightAt(1), 32.0f));

        row0 = list.GetItemContent(0);
        CHECK(row0);
        if (row0) {
            row0->SetHeight(42.0f);
            list.Arrange(Rect(0.0f, 0.0f, 280.0f, 190.0f));
            list.RefreshChildren();
            CHECK(Near(list.GetItemHeightAt(0), 46.0f));
        }

        list.SetAutoItemHeightLimits(10.0f, 38.0f);
        list.Arrange(Rect(0.0f, 0.0f, 280.0f, 190.0f));
        list.RefreshChildren();
        CHECK(Near(list.GetItemHeightAt(0), 38.0f));
        CHECK(Near(list.GetItemHeightAt(2), 38.0f));

        list.SetAutoItemHeightLimits(12.0f, 50.0f);
        list.SetViewComparator([](int a, int b) { return a < b; });
        list.SortView(false);
        list.SetFilter([](int source) { return (source & 1) == 0; });
        list.Arrange(Rect(0.0f, 0.0f, 280.0f, 190.0f));
        list.RefreshChildren();
        CHECK(list.VisibleCount() == 3);
        CHECK(list.SourceOfVisible(0) == 4);
        CHECK(list.SourceOfVisible(2) == 0);
        CHECK(Near(list.GetItemHeightAt(4), 50.0f));
        CHECK(Near(list.GetItemHeightAt(2), 40.0f));
        CHECK(Near(list.GetItemHeightAt(0), 46.0f));
        auto sortedFirst = list.GetItemContent(4);
        CHECK(sortedFirst && sortedFirst->GetArrangedRect().y >= list.GetArrangedRect().y - 0.5f);
    }

    // TableView: auto column width from arbitrary cell content + text/header,
    // auto row height, live resize, manual overrides and source-row remapping.
    {
        TableView table;
        table.SetColumnCount(2);
        table.SetRowCount(4);
        table.SetWidth(380.0f);
        table.SetHeight(200.0f);
        table.SetCellContentPadding(Thickness(1.0f, 1.0f, 1.0f, 1.0f));
        table.SetAutoColumnWidthPadding(Thickness(8.0f, 2.0f, 8.0f, 2.0f));
        table.SetAutoColumnWidthLimits(40.0f, 260.0f);
        table.SetAutoRowHeightLimits(10.0f, 80.0f);
        table.SetAutoRowHeightPadding(2.0f);
        const float widths[] = { 60.0f, 120.0f, 90.0f, 70.0f };
        const float heights[] = { 32.0f, 52.0f, 40.0f, 36.0f };
        CHECK(table.SetCellContentProvider(4, 2, [&](int row, int col) -> std::shared_ptr<UIElement> {
            if (col != 0) return nullptr;
            auto label = std::make_shared<Label>(L"cell " + std::to_wstring(row));
            label->SetUseCache(false);
            label->SetWidth(widths[row]);
            label->SetHeight(heights[row]);
            return label;
        }));
        for (int r = 0; r < 4; ++r) table.SetItem(r, 1, L"item " + std::to_wstring(r));
        table.SetHorizontalHeaderLabels({ L"Control", L"Description" });
        table.SetAutoColumnWidth(true);
        table.SetAutoRowHeight(true);
        table.Arrange(Rect(0.0f, 0.0f, 380.0f, 200.0f));
        table.RefreshChildren();
        CHECK(Near(table.GetColumnWidth(0), 138.0f));
        CHECK(table.GetColumnWidth(1) >= 40.0f);
        CHECK(Near(table.GetRowHeightAt(0), 38.0f));
        CHECK(Near(table.GetRowHeightAt(1), 58.0f));
        CHECK(Near(table.GetRowHeightAt(2), 46.0f));
        CHECK(Near(table.GetRowHeightAt(3), 42.0f));

        auto firstCell = table.GetCellContent(0, 0);
        auto secondCell = table.GetCellContent(1, 0);
        CHECK(firstCell && secondCell);
        if (firstCell && secondCell)
            CHECK(Near(secondCell->GetArrangedRect().y - firstCell->GetArrangedRect().y, 38.0f));

        table.SetRowHeightAt(1, 70.0f);
        table.Arrange(Rect(0.0f, 0.0f, 380.0f, 200.0f));
        table.RefreshChildren();
        CHECK(Near(table.GetRowHeightAt(1), 70.0f));
        CHECK(table.ClearRowHeightAt(1));
        table.Arrange(Rect(0.0f, 0.0f, 380.0f, 200.0f));
        table.RefreshChildren();
        CHECK(Near(table.GetRowHeightAt(1), 58.0f));

        table.SetColumnWidth(0, 100.0f);
        CHECK(Near(table.GetColumnWidth(0), 100.0f));
        table.ClearColumnWidth(0);
        table.Arrange(Rect(0.0f, 0.0f, 380.0f, 200.0f));
        table.RefreshChildren();
        CHECK(Near(table.GetColumnWidth(0), 138.0f));

        firstCell = table.GetCellContent(0, 0);
        CHECK(firstCell);
        if (firstCell) {
            firstCell->SetWidth(150.0f);
            firstCell->SetHeight(48.0f);
            table.Arrange(Rect(0.0f, 0.0f, 380.0f, 200.0f));
            table.RefreshChildren();
            CHECK(Near(table.GetColumnWidth(0), 168.0f));
            CHECK(Near(table.GetRowHeightAt(0), 54.0f));
        }

        table.SetRowHeightAt(1, 70.0f);
        table.SortByColumn(1, false);
        table.Arrange(Rect(0.0f, 0.0f, 380.0f, 200.0f));
        table.RefreshChildren();
        CHECK(table.GetCellContent(2, 0) != nullptr);
        CHECK(Near(table.GetRowHeightAt(2), 70.0f));
        CHECK(table.ClearRowHeightAt(2));
        table.Arrange(Rect(0.0f, 0.0f, 380.0f, 200.0f));
        table.RefreshChildren();
        CHECK(Near(table.GetRowHeightAt(2), 46.0f));
    }

    // TreeView: auto node height/column width, live resize, manual overrides,
    // collapse/expand animation and cached heights after visibility changes.
    {
        TreeView tree;
        tree.SetWidth(420.0f);
        tree.SetHeight(200.0f);
        tree.SetColumnCount(2);
        tree.SetHeaderLabels({ L"Node", L"Control" });
        tree.SetHeaderVisible(false);
        tree.SetNodeContentPadding(Thickness(1.0f, 1.0f, 1.0f, 1.0f));
        tree.SetAutoColumnWidthPadding(Thickness(8.0f, 2.0f, 8.0f, 2.0f));
        tree.SetAutoColumnWidthLimits(40.0f, 260.0f);
        tree.SetAutoRowHeightLimits(10.0f, 90.0f);
        tree.SetAutoRowHeightPadding(2.0f);
        tree.SetExpandAnimationDuration(0.0f);
        auto root = tree.AddRoot(std::vector<std::wstring>{ L"Root", L"" });
        auto child = tree.AddChild(root, std::vector<std::wstring>{ L"Child", L"" });
        auto leaf = tree.AddChild(child, std::vector<std::wstring>{ L"Leaf", L"" });
        auto addNodeControl = [](float width, float height) {
            auto label = std::make_shared<Label>(L"node control");
            label->SetUseCache(false);
            label->SetWidth(width);
            label->SetHeight(height);
            return label;
        };
        auto rootControl = addNodeControl(70.0f, 36.0f);
        auto childControl = addNodeControl(160.0f, 50.0f);
        auto leafControl = addNodeControl(90.0f, 30.0f);
        CHECK(tree.SetNodeContent(root, 1, rootControl));
        CHECK(tree.SetNodeContent(child, 1, childControl));
        CHECK(tree.SetNodeContent(leaf, 1, leafControl));
        tree.ExpandNode(root, true);
        tree.ExpandNode(child, true);
        tree.SetAutoColumnWidth(true);
        tree.SetAutoRowHeight(true);
        tree.Arrange(Rect(0.0f, 0.0f, 420.0f, 200.0f));
        tree.RefreshChildren();
        CHECK(tree.GetVisibleNodeCount() == 3);
        CHECK(Near(tree.GetColumnWidth(1), 178.0f));
        CHECK(Near(tree.GetNodeRowHeight(root), 42.0f));
        CHECK(Near(tree.GetNodeRowHeight(child), 56.0f));
        CHECK(Near(tree.GetNodeRowHeight(leaf), 36.0f));
        CHECK(tree.GetNodeAtY(1.0f) == root);
        CHECK(tree.GetNodeAtY(42.5f) == child);
        CHECK(tree.GetNodeAtY(42.0f + 56.0f + 1.0f) == leaf);

        tree.SetNodeRowHeight(child, 72.0f);
        tree.Arrange(Rect(0.0f, 0.0f, 420.0f, 200.0f));
        tree.RefreshChildren();
        CHECK(Near(tree.GetNodeRowHeight(child), 72.0f));
        CHECK(tree.GetNodeAtY(42.0f + 72.0f + 1.0f) == leaf);
        CHECK(tree.ClearNodeRowHeight(child));
        tree.Arrange(Rect(0.0f, 0.0f, 420.0f, 200.0f));
        tree.RefreshChildren();
        CHECK(Near(tree.GetNodeRowHeight(child), 56.0f));

        tree.SetColumnWidth(1, 120.0f);
        CHECK(Near(tree.GetColumnWidth(1), 120.0f));
        tree.ClearColumnWidth(1);
        tree.Arrange(Rect(0.0f, 0.0f, 420.0f, 200.0f));
        tree.RefreshChildren();
        CHECK(Near(tree.GetColumnWidth(1), 178.0f));

        childControl->SetWidth(220.0f);
        childControl->SetHeight(62.0f);
        rootControl->SetHeight(40.0f);
        tree.Arrange(Rect(0.0f, 0.0f, 420.0f, 200.0f));
        tree.RefreshChildren();
        CHECK(Near(tree.GetColumnWidth(1), 238.0f));
        CHECK(Near(tree.GetNodeRowHeight(child), 68.0f));
        CHECK(Near(tree.GetNodeRowHeight(root), 46.0f));

        tree.SetExpandAnimationDuration(0.16f);
        tree.ExpandNode(root, false);
        tree.UpdateAnimation(0.04f);
        tree.RefreshChildren();
        CHECK(tree.GetVisibleNodeCount() == 3);
        CHECK(Near(tree.GetNodeRowHeight(root), 46.0f));
        CHECK(Near(tree.GetNodeRowHeight(child), 68.0f));
        tree.UpdateAnimation(0.30f);
        tree.RefreshChildren();
        CHECK(tree.GetVisibleNodeCount() == 1);
        CHECK(Near(tree.GetNodeRowHeight(root), 46.0f));
        tree.ExpandNode(root, true);
        tree.UpdateAnimation(0.30f);
        tree.RefreshChildren();
        CHECK(tree.GetVisibleNodeCount() == 3);
        CHECK(Near(tree.GetNodeRowHeight(child), 68.0f));
        CHECK(Near(tree.GetNodeRowHeight(leaf), 36.0f));
    }

    // Regression: auto column widths must be independent of scroll position,
    // and a width recomputation must not evict row heights for offscreen rows.
    {
        TableView table;
        table.SetWidth(600.0f);
        table.SetHeight(150.0f);
        table.SetCellContentPadding(Thickness(3.0f, 3.0f, 3.0f, 3.0f));
        table.SetAutoColumnWidthPadding(Thickness(8.0f, 2.0f, 8.0f, 2.0f));
        table.SetAutoColumnWidthLimits(88.0f, 360.0f);
        table.SetAutoRowHeightLimits(34.0f, 86.0f);
        table.SetAutoRowHeightPadding(2.0f);
        table.SetAutoColumnWidth(true);
        table.SetAutoRowHeight(true);
        table.SetCellContentProvider(5, 2, [](int row, int col) -> std::shared_ptr<UIElement> {
            if (col != 0) return nullptr;
            auto label = std::make_shared<Label>(L"row " + std::to_wstring(row));
            label->SetUseCache(false);
            label->SetWidth(116.0f + row * 20.0f);
            label->SetHeight(28.0f + row * 8.0f);
            return label;
        });
        table.Arrange(Rect(0.0f, 0.0f, 600.0f, 150.0f));
        table.RefreshChildren();
        const float wideCol = table.GetColumnWidth(0);
        const float initialRow0 = table.GetRowHeightAt(0);

        table.SetAutoColumnWidthSampleRows(1);
        table.RefreshChildren();
        const float firstRowCol = table.GetColumnWidth(0);
        CHECK(firstRowCol < wideCol - 40.0f);
        table.SetAutoColumnWidthSampleRows(128);
        table.RefreshChildren();
        CHECK(Near(table.GetColumnWidth(0), wideCol));

        table.SetScrollOffsetY(100000.0f);
        table.RefreshChildren();
        CHECK(Near(table.GetColumnWidth(0), wideCol));
        CHECK(Near(table.GetRowHeightAt(0), initialRow0));
        table.SetScrollOffsetY(0.0f);
        table.RefreshChildren();
        CHECK(Near(table.GetColumnWidth(0), wideCol));
        CHECK(Near(table.GetRowHeightAt(0), initialRow0));

        auto first = table.GetCellContent(0, 0);
        CHECK(first != nullptr);
        if (first) {
            first->SetWidth(280.0f);
            first->SetHeight(44.0f);
            table.Arrange(Rect(0.0f, 0.0f, 600.0f, 150.0f));
            table.RefreshChildren();
            CHECK(table.GetColumnWidth(0) > wideCol + 50.0f);
            CHECK(table.GetRowHeightAt(0) > initialRow0);
        }
    }

    {
        TreeView tree;
        tree.SetWidth(420.0f);
        tree.SetHeight(96.0f);
        tree.SetColumnCount(2);
        tree.SetHeaderVisible(false);
        tree.SetNodeContentPadding(Thickness(1.0f, 1.0f, 1.0f, 1.0f));
        tree.SetAutoColumnWidthPadding(Thickness(8.0f, 2.0f, 8.0f, 2.0f));
        tree.SetAutoRowHeightPadding(2.0f);
        tree.SetAutoColumnWidth(true);
        tree.SetAutoRowHeight(true);
        std::vector<std::shared_ptr<Label>> controls;
        std::vector<std::shared_ptr<TreeNode>> nodes;
        for (int row = 0; row < 8; ++row) {
            auto node = tree.AddRoot(std::vector<std::wstring>{ L"node " + std::to_wstring(row), L"" });
            auto label = std::make_shared<Label>(L"control " + std::to_wstring(row));
            label->SetUseCache(false);
            label->SetWidth(40.0f + row * 10.0f);
            label->SetHeight(30.0f + row * 2.0f);
            tree.SetNodeContent(node, 1, label);
            controls.push_back(label);
            nodes.push_back(node);
        }
        tree.Arrange(Rect(0.0f, 0.0f, 420.0f, 96.0f));
        tree.RefreshChildren();
        const float stableCol = tree.GetColumnWidth(1);
        const float initialRoot = tree.GetNodeRowHeight(nodes[0]);
        tree.ScrollToNode(nodes.back());
        tree.UpdateAnimation(100.0f);
        tree.RefreshChildren();
        CHECK(Near(tree.GetColumnWidth(1), stableCol));
        CHECK(Near(tree.GetNodeRowHeight(nodes[0]), initialRoot));
        tree.SetScrollOffsetY(0.0f);
        tree.RefreshChildren();
        CHECK(Near(tree.GetColumnWidth(1), stableCol));

        controls[0]->SetWidth(240.0f);
        controls[0]->SetHeight(48.0f);
        tree.Arrange(Rect(0.0f, 0.0f, 420.0f, 96.0f));
        tree.RefreshChildren();
        CHECK(tree.GetColumnWidth(1) > stableCol + 80.0f);
        CHECK(tree.GetNodeRowHeight(nodes[0]) > initialRoot);
    }

    // Regression: structural edits must keep arbitrary/provider content and
    // async cell caches attached to the same source row and column.
    {
        TableView table;
        table.SetWidth(520.0f);
        table.SetHeight(140.0f);
        std::unordered_map<long long, std::shared_ptr<Label>> made;
        table.SetCellContentProvider(3, 2, [&](int row, int col) -> std::shared_ptr<UIElement> {
            auto label = std::make_shared<Label>(L"r" + std::to_wstring(row) + L"c" + std::to_wstring(col));
            label->SetUseCache(false);
            made[TableView::CellKey(row, col)] = label;
            return label;
        });
        table.Arrange(Rect(0.0f, 0.0f, 520.0f, 140.0f));
        table.RefreshChildren();
        auto old00 = table.GetCellContent(0, 0);
        auto old01 = table.GetCellContent(0, 1);
        CHECK(old00 && old01);
        table.InsertRow(0);
        table.Arrange(Rect(0.0f, 0.0f, 520.0f, 140.0f));
        table.RefreshChildren();
        CHECK(table.GetCellContent(1, 0) == old00);
        CHECK(table.GetCellContent(1, 1) == old01);
        CHECK(table.GetCellContent(0, 0) != old00);
        table.RemoveRow(0);
        table.Arrange(Rect(0.0f, 0.0f, 520.0f, 140.0f));
        table.RefreshChildren();
        CHECK(table.GetCellContent(0, 0) == old00);
        table.InsertColumn(0);
        table.Arrange(Rect(0.0f, 0.0f, 520.0f, 140.0f));
        table.RefreshChildren();
        CHECK(table.GetCellContent(0, 1) == old00);
        table.RemoveColumn(0);
        table.Arrange(Rect(0.0f, 0.0f, 520.0f, 140.0f));
        table.RefreshChildren();
        CHECK(table.GetCellContent(0, 0) == old00);
    }

    {
        // Auto width sampling is an invalidation-driven operation. Repeated
        // selection/layout must not re-run the content provider.
        TableView table;
        table.SetWidth(420.0f);
        table.SetHeight(120.0f);
        table.SetAutoColumnWidth(true);
        int providerCalls = 0;
        table.SetCellContentProvider(20, 2, [&](int row, int col) -> std::shared_ptr<UIElement> {
            ++providerCalls;
            auto label = std::make_shared<Label>(L"item " + std::to_wstring(row) + L":" + std::to_wstring(col));
            label->SetUseCache(false);
            return label;
        });
        table.Arrange(Rect(0.0f, 0.0f, 420.0f, 120.0f));
        table.RefreshChildren();
        const int afterFirstLayout = providerCalls;
        for (int i = 0; i < 20; ++i) {
            table.SetCurrentCell(i % 3, i % 2);
            table.RefreshChildren();
        }
        CHECK(providerCalls == afterFirstLayout);
    }

    {
        // A virtual ListView owns provider content. Removing a source row must
        // detach the removed control and move later cached controls down.
        ListView list;
        list.SetWidth(360.0f);
        list.SetHeight(120.0f);
        std::vector<std::shared_ptr<Label>> rows;
        list.SetItemContentProvider(3, [&](int row) -> std::shared_ptr<UIElement> {
            auto label = std::make_shared<Label>(L"virtual row " + std::to_wstring(row));
            label->SetUseCache(false);
            rows.push_back(label);
            return label;
        });
        list.Arrange(Rect(0.0f, 0.0f, 360.0f, 120.0f));
        list.RefreshChildren();
        auto first = list.GetItemContent(0);
        auto second = list.GetItemContent(1);
        CHECK(first && second);
        list.RemoveItem(0);
        CHECK(!first || first->GetParent() == nullptr);
        CHECK(list.GetItemCount() == 2);
        CHECK(list.GetItemContent(0) == second);
        CHECK(list.GetItemContent(1) != nullptr);

        auto box = std::make_shared<ColumnBox>();
        auto hosted = std::make_shared<Button>(L"hosted");
        box->AddChild(hosted);
        CHECK(!list.AddItemContent(hosted));
        CHECK(hosted->GetParent() == box.get());
    }

    {
        // Reducing TreeView columns discards controls for columns that no
        // longer exist; restoring columns must not resurrect stale controls.
        TreeView tree;
        tree.SetWidth(420.0f);
        tree.SetHeight(120.0f);
        tree.SetColumnCount(3);
        tree.SetHeaderVisible(false);
        std::vector<std::shared_ptr<TreeNode>> nodes;
        for (int i = 0; i < 3; ++i) nodes.push_back(tree.AddRoot(L"node " + std::to_wstring(i)));
        tree.SetNodeContentProvider([&](const std::shared_ptr<TreeNode>&, int col) -> std::shared_ptr<UIElement> {
            if (col == 0) return nullptr;
            auto label = std::make_shared<Label>(L"cell");
            label->SetUseCache(false);
            return label;
        });
        tree.Arrange(Rect(0.0f, 0.0f, 420.0f, 120.0f));
        tree.RefreshChildren();
        CHECK(tree.GetCachedNodeContentCount() >= 3);
        auto oldCol1 = tree.GetNodeContent(nodes[0], 1);
        CHECK(oldCol1 != nullptr);
        tree.SetColumnCount(1);
        CHECK(tree.GetCachedNodeContentCount() == 0);
        CHECK(!oldCol1 || oldCol1->GetParent() == nullptr);
        tree.SetColumnCount(3);
        tree.Arrange(Rect(0.0f, 0.0f, 420.0f, 120.0f));
        tree.RefreshChildren();
        CHECK(tree.GetNodeContent(nodes[0], 1) != oldCol1);
    }
}

static void test_view_columns_and_provider_lifetime() {
    TableView table;
    table.SetHeaderVisible(false);
    table.SetRowHeight(30.0f);
    table.SetColumnCount(3);
    table.SetRowCount(1);
    table.SetCheckable(true);
    table.SetColumnWidth(0, 80.0f);
    table.SetColumnWidth(1, 64.0f);
    table.SetColumnWidth(2, 52.0f);
    table.Arrange(Rect(0, 0, 400, 48));
    table.RefreshChildren();
    CHECK(table.GetStretchLastColumn());
    CHECK(table.HitTestCellAt(399, 12).col == 2);
    CHECK(Near(table.GetColumnWidth(2), 52));
    table.SetColumnVisible(2, false);
    CHECK(table.HitTestCellAt(399, 12).col == 1);
    table.SetStretchLastColumn(false);
    CHECK(!table.HitTestCellAt(399, 12));
    table.SetStretchLastColumn(true);
    table.SetColumnVisible(1, false);
    CHECK(table.HitTestCellAt(399, 12).col == 0);
    table.SetColumnVisible(0, false);
    CHECK(!table.HitTestCellAt(20, 12));
    table.SetColumnVisible(1, true);
    table.SetRowCount(20);
    CHECK(!table.HitTestCellAt(399, 12));
    CHECK(table.HitTestCellAt(366, 12).col == 1);
    table.SetColumnVisible(2, true);
    table.SetColumnWidth(1, 430);
    CHECK(table.HitTestCellAt(366, 12).col == 1);
    table.Arrange(Rect(0, 0, 600, 100));
    CHECK(table.HitTestCellAt(566, 12).col == 2);
    CHECK(Near(table.GetColumnWidth(1), 430));
    table.SetColumnCount(0);
    CHECK(!table.HitTestCellAt(30, 12));

    TableView cells;
    cells.SetColumnCount(2);
    cells.SetRowCount(1);
    cells.SetItem(0, 0, L"regular");
    cells.SetItem(0, 1, L"accent");
    cells.SetCellTextColor(0, 1, Color(0.2f, 0.3f, 0.4f, 1.0f));
    cells.Arrange(Rect(0, 0, 300, 100));
    cells.RefreshChildren();
    cells.SetTextColor(Color(0.9f, 0.8f, 0.7f, 1.0f));
    cells.RefreshChildren();
    auto* regular = FindLabelByText(&cells, L"regular");
    auto* accent = FindLabelByText(&cells, L"accent");
    CHECK(regular && Near(regular->GetTextColor().ToD2D().r, 0.9f, 0.01f));
    CHECK(accent && Near(accent->GetTextColor().ToD2D().r, 0.2f, 0.01f));
    std::weak_ptr<Label> old;
    auto provider = [&](int, int) {
        auto label = std::make_shared<Label>(L"old");
        old = label;
        return label;
    };
    CHECK(cells.SetCellContentProvider(1, 2, provider));
    cells.RefreshChildren();
    CHECK(!old.expired() && !cells.GetChildren().empty());
    CHECK(cells.SetCellContentProvider(1, 2, {}));
    CHECK(old.expired() && cells.GetChildren().empty());
    if (cells.GetChildren().empty()) cells.ReleaseDeviceResourcesRecursive();
    cells.RefreshChildren();
    CHECK(!cells.GetChildren().empty());

    DataGrid grid;
    grid.SetHeaderVisible(false);
    grid.SetRowHeight(30.0f);
    grid.SetColumnCount(2);
    grid.SetRowCount(1);
    grid.SetColumnWidth(0, 80.0f);
    grid.SetColumnWidth(1, 52.0f);
    grid.Arrange(Rect(0, 0, 400, 48));
    grid.RefreshChildren();
    CHECK(grid.GetStretchLastColumn());
    CHECK(grid.HitTestCellAt(399, 12).col == 1);
    CHECK(Near(grid.GetColumnWidth(1), 52));
    grid.SetStretchLastColumn(false);
    CHECK(!grid.GetStretchLastColumn() && !grid.HitTestCellAt(399, 12));
    grid.SetStretchLastColumn(true);
    CHECK(grid.HitTestCellAt(399, 12).col == 1);
    grid.SetColumnVisible(1, false);
    CHECK(grid.HitTestCellAt(399, 12).col == 0);

    TreeView tree;
    tree.SetColumnCount(2);
    auto root = tree.AddRoot(std::vector<std::wstring>{ L"src", L"folder" });
    tree.Arrange(Rect(0, 0, 360, 110));
    tree.RefreshChildren();
    auto* folder = FindLabelByText(&tree, L"folder");
    CHECK(tree.GetStretchLastColumn() && folder);
    const auto width = folder ? folder->GetArrangedRect().width : 0.0f;
    tree.SetStretchLastColumn(false);
    tree.RefreshChildren();
    folder = FindLabelByText(&tree, L"folder");
    CHECK(folder && folder->GetArrangedRect().width + 100 < width);
    tree.SetNodeContentProvider([&](const std::shared_ptr<TreeNode>&, int col) { return provider(0, col); });
    tree.RefreshChildren();
    CHECK(!old.expired() && !tree.GetChildren().empty());
    tree.SetNodeContentProvider({});
    CHECK(old.expired() && tree.GetChildren().empty());
    if (tree.GetChildren().empty()) tree.ReleaseDeviceResourcesRecursive();
    CHECK(tree.SetNodeContent(root, 1, std::make_shared<Label>(L"removed")));
    tree.RefreshChildren();
    tree.SetColumnCount(1);
    CHECK(tree.GetChildren().empty());
    tree.RefreshChildren();
    tree.RemoveNode(root);
    CHECK(tree.GetChildren().empty());
}

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "table-flyout-edit", test_table_flyout_edit_validation_and_cancel },
        { "custom-flyout-content", test_custom_flyout_content_and_config },
        { "list-tree-grid-edit", test_list_and_tree_flyout_editing },
        { "list-arbitrary-content", test_list_arbitrary_content_and_button_mode },
        { "table-arbitrary-content", test_table_arbitrary_control_cells },
        { "tree-arbitrary-content", test_tree_arbitrary_control_nodes },
        { "view-columns-and-provider-lifetime", test_view_columns_and_provider_lifetime },
        { "auto-sizing", test_data_view_auto_sizing },
        { "data-edit-localization", test_data_edit_localization },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "data-editing");
}
