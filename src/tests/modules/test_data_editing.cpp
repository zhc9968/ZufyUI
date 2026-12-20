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

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "table-flyout-edit", test_table_flyout_edit_validation_and_cancel },
        { "custom-flyout-content", test_custom_flyout_content_and_config },
        { "list-tree-grid-edit", test_list_and_tree_flyout_editing },
        { "list-arbitrary-content", test_list_arbitrary_content_and_button_mode },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "data-editing");
}
