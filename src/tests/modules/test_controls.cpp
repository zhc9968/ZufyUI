// ============================================================================
// src/tests/modules/test_controls.cpp -- control regressions, animation, layout hosts and platform behavior
// Shares test_pch.h and test_harness.h with the other module test executables.
// ============================================================================
#include "test_pch.h"
#include "test_harness.h"

class ClipTransformProbe final : public ColumnBox {
public:
    explicit ClipTransformProbe(std::shared_ptr<UIElement> child)
        : child_(std::move(child)) {
        AddChild(child_);
    }

    Size MeasureOverride(const Size& availableSize) override {
        if (child_) child_->Measure(availableSize);
        return Size(min(200.0f, availableSize.width), min(120.0f, availableSize.height));
    }
    void ArrangeOverride(const Rect& finalRect) override {
        UIElement::ArrangeOverride(finalRect);
        if (child_) child_->Arrange(childBounds);
    }
    std::optional<D2D1_RECT_F> GetClipRect() const override {
        return localClip.ToD2D();
    }
    D2D1::Matrix3x2F GetChildRenderTransform(UIElement*) const override {
        return childTransform;
    }

    std::shared_ptr<UIElement> child_;
    Rect childBounds{ 20.0f, 20.0f, 120.0f, 32.0f };
    Rect localClip{ 20.0f, 20.0f, 180.0f, 80.0f };
    D2D1::Matrix3x2F childTransform = D2D1::Matrix3x2F::Identity();
};

class AnimatedTransformProbe final : public ColumnBox {
public:
    AnimatedTransformProbe() {
        child_ = std::make_shared<Label>(L"implicit transform");
        child_->SetWidth(80.0f);
        child_->SetHeight(32.0f);
        AddChild(child_);
    }
    void Begin() { moving_ = true; }
    void UpdateAnimation(float deltaTime) override {
        if (moving_) {
            shiftX_ += max(0.0f, deltaTime) * 120.0f;
            if (shiftX_ >= 60.0f) {
                shiftX_ = 60.0f;
                moving_ = false;
            }
        }
        ColumnBox::UpdateAnimation(deltaTime);
    }
    bool HasActiveAnimation() const override {
        return moving_ || ColumnBox::HasActiveAnimation();
    }
    D2D1::Matrix3x2F GetChildRenderTransform(UIElement*) const override {
        return D2D1::Matrix3x2F::Translation(shiftX_, 0.0f);
    }

private:
    std::shared_ptr<Label> child_;
    bool moving_ = false;
    float shiftX_ = 0.0f;
};

class CustomRenderBypassWindow final : public Window {
public:
    int drawCalls = 0;

    void RenderContent(ID2D1DeviceContext* rt) override {
        (void)rt;
        ++drawCalls;
    }
};

class CustomRenderBaseWindow final : public Window {
public:
    int drawCalls = 0;
    void RenderContent(ID2D1DeviceContext* rt) override {
        ++drawCalls;
        Window::RenderContent(rt);
    }
};

class HwndViewBoundaryProbe final : public ColumnBox {
public:
    explicit HwndViewBoundaryProbe(std::shared_ptr<HwndView> child)
        : child_(std::move(child)) {
        if (child_) AddChild(child_);
    }

    void SetChild(std::shared_ptr<HwndView> child) {
        ClearChildren();
        child_ = std::move(child);
        if (child_) AddChild(child_);
    }

    Size MeasureOverride(const Size& availableSize) override {
        if (child_) child_->Measure(availableSize);
        return Size(min(480.0f, availableSize.width),
                    min(320.0f, availableSize.height));
    }

    void ArrangeOverride(const Rect& finalRect) override {
        UIElement::ArrangeOverride(finalRect);
        if (child_) child_->Arrange(childRect);
    }

    std::optional<D2D1_RECT_F> GetClipRect() const override { return clip; }

    std::shared_ptr<HwndView> child_;
    Rect childRect{ 40.0f, 30.0f, 200.0f, 100.0f };
    std::optional<D2D1_RECT_F> clip = D2D1::RectF(50.0f, 50.0f, 160.0f, 90.0f);
};

struct HwndDestroyProbe {
    int destroyed = 0;
};

LRESULT CALLBACK HwndDestroyProbeProc(
    HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto* probe = reinterpret_cast<HwndDestroyProbe*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_NCDESTROY && probe) ++probe->destroyed;
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

static void test_button_and_listview_regressions() {
    Button b(L"x");
    b.RefreshChildren();
    CHECK(b.GetChildren().size() == 1);
    CHECK(b.GetChildren()[0] == b.GetLabel().get());

    auto inlineChild = std::make_shared<Label>(L"inline");
    b.GetLabel()->AddChild(inlineChild);
    b.GetLabel()->RefreshChildren();
    CHECK(b.GetLabel()->GetChildren().size() == 1);
    CHECK(b.GetLabel()->GetChildren()[0] == inlineChild.get());

    auto content = std::make_shared<Label>(L"content");
    b.SetContent(content);
    b.RefreshChildren();
    CHECK(b.GetChildren().size() == 1);
    CHECK(b.GetChildren()[0] == content.get());

    b.ClearContent();
    b.RefreshChildren();
    CHECK(b.GetChildren().size() == 1);
    CHECK(b.GetChildren()[0] == b.GetLabel().get());

    b.SetDropWriteBack(true);
    CHECK(b.GetDropWriteBack());
    b.SetDropOpenOnClick(true);
    CHECK(b.GetDropOpenOnClick());
    b.SetDropItems({ L"one", L"two" }, 1);
    CHECK(b.GetDropSelectedIndex() == 1);
    CHECK(b.GetText() == L"two");
    CHECK(b.GetDropSelectedText() == L"two");

    b.SetDropWriteBack(false);
    b.SetDropOpenOnClick(false);
    CHECK(!b.GetDropWriteBack());
    CHECK(!b.GetDropOpenOnClick());
    b.SetDropItems({ L"alpha", L"beta" }, 0);
    CHECK(b.GetDropSelectedIndex() == 0);
    CHECK(b.GetText() == L"two");   // no write-back
    CHECK(b.GetDropSelectedText() == L"alpha");
    b.SetDropWriteBack(true);
    CHECK(b.GetText() == L"alpha");

    Button split;
    split.Arrange(Rect(0, 0, 120, 36));
    split.SetDropItems({ L"A", L"B" });
    int clicks = 0;
    split.Clicked.connect([&clicks]() { ++clicks; });
    split.OnMouseDown(10, 18);
    split.OnMouseUp(10, 18);
    CHECK(clicks == 1);                       // main button -> Clicked
    split.OnMouseDown(110, 18);
    split.OnMouseUp(110, 18);
    CHECK(clicks == 1);                       // expand arrow -> no Clicked
    split.SetDropOpenOnClick(false);
    split.OnMouseDown(10, 18);
    split.OnMouseUp(10, 18);
    CHECK(clicks == 2);                       // main button still Clicked
    split.OnMouseDown(110, 18);
    split.OnMouseUp(110, 18);
    CHECK(clicks == 2);                       // arrow never Clicked

    ListView lv;
    lv.SetItemHeight(0.0f);
    CHECK(lv.GetItemHeight() >= 1.0f);
    lv.SetItemHeight(-5.0f);
    CHECK(lv.GetItemHeight() >= 1.0f);

    SettingsList settings;
    CHECK(settings.Measure(Size(FLT_MAX, FLT_MAX)).width >= SettingsList::DefaultWidth);
}

static void test_quick_patches() {
    std::printf("Quick patches: selection / HBITMAP alpha\n");

    {
        ListView lv;
        lv.AddItem(L"A");
        lv.AddItem(L"B");
        lv.AddItem(L"C");
        lv.SetSelectionMode(ListView::SelectionMode::Multi);
        lv.ToggleIndexSelection(0);
        lv.ToggleIndexSelection(2);
        auto sel = lv.GetSelectedIndices();
        CHECK(sel.size() == 2);
        CHECK(sel[0] == 0 && sel[1] == 2);
        lv.SelectAll();
        CHECK(lv.GetSelectedIndices().size() == 3);
        lv.ClearMultiSelection();
        CHECK(lv.GetSelectedIndices().empty());
        CHECK(lv.IsMarqueeEnabled());
        lv.SetMarqueeEnabled(false);
        CHECK(!lv.IsMarqueeEnabled());
    {
        ListView lv;
        lv.AddItem(L"A"); lv.AddItem(L"B"); lv.AddItem(L"C");
        lv.SetSelectionMode(ListView::SelectionMode::Extended);
        lv.SetSelectedIndex(1);
        auto selected = lv.GetSelectedIndices();
        CHECK(selected.size() == 1 && selected[0] == 1);
        int multiSignals = 0;
        lv.SelectionChangedMulti.connect([&](const std::vector<int>&) { ++multiSignals; });
        lv.ToggleIndexSelection(2);
        CHECK(multiSignals > 0);
        lv.ClearSelection();
        CHECK(lv.GetSelectedIndices().empty());
    }

    {
        TableView tv;
        tv.SetRowCount(2);
        tv.SetColumnCount(2);
        int cellSignals = 0;
        tv.SelectionChangedCells.connect([&](const std::vector<std::pair<int, int>>&) { ++cellSignals; });
        tv.SetSelectionMode(TableView::SelectionMode::Cell);
        tv.SetCurrentCell(1, 1);
        auto cells = tv.GetSelectedCells();
        CHECK(cells.size() == 1 && cells[0].first == 1 && cells[0].second == 1);
        tv.SelectAll();
        CHECK(tv.GetSelectedCells().size() == 4);
        CHECK(cellSignals > 0);
        tv.ClearSelection();
        CHECK(tv.GetSelectedCells().empty());
        CHECK(cellSignals > 1);
        tv.SelectRow(0);
        auto rows = tv.GetSelectedRows();
        CHECK(rows.size() == 1 && rows[0] == 0);
    }

    {
        TreeView tv;
        auto a = tv.AddRoot(L"A");
        auto b = tv.AddRoot(L"B");
        tv.SetSelectionMode(TreeView::SelectionMode::Multi);
        tv.SetSelectedNode(a);
        tv.SetSelectedNode(b);
        auto nodes = tv.GetSelectedNodes();
        CHECK(nodes.size() == 1);
        CHECK(nodes[0] == b);
    }

    {
        ListView lv;
        lv.SetItemLabelProvider(1000, [](int i, Label& lb) {
            lb.SetText(L"row " + std::to_wstring(i));
            lb.SetIcon(Icon::Close);
        });
        lv.Measure(Size(300.0f, 120.0f));
        lv.Arrange(Rect(0, 0, 300.0f, 120.0f));
        lv.RefreshChildren();
        bool listRich = false;
        for (UIElement* e : lv.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText().rfind(L"row ", 0) == 0) {
                listRich = lb->GetIcon() == Icon::Close;
                break;
            }
        }
        CHECK(listRich);
    }

    {
        TableView tv;
        tv.SetCellLabelProvider(1000, 2, [](int r, int c, Label& lb) {
            lb.SetText(L"cell " + std::to_wstring(r) + L"," + std::to_wstring(c));
            lb.SetIcon(Icon::Close);
        });
        tv.Measure(Size(300.0f, 120.0f));
        tv.Arrange(Rect(0, 0, 300.0f, 120.0f));
        tv.RefreshChildren();
        bool tableRich = false;
        for (UIElement* e : tv.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText().rfind(L"cell ", 0) == 0) {
                tableRich = lb->GetIcon() == Icon::Close;
                break;
            }
        }
        CHECK(tableRich);
    }

    {
        TreeView tv;
        tv.SetColumnCount(1);
        tv.AddRoot(L"raw");
        tv.SetNodeLabelProvider([](const std::shared_ptr<TreeNode>&, int, Label& lb) {
            lb.SetText(L"rich node");
            lb.SetIcon(Icon::Close);
        });
        tv.Measure(Size(300.0f, 120.0f));
        tv.Arrange(Rect(0, 0, 300.0f, 120.0f));
        tv.RefreshChildren();
        bool treeRich = false;
        for (UIElement* e : tv.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"rich node") {
                treeRich = lb->GetIcon() == Icon::Close;
                break;
            }
        }
        CHECK(treeRich);
    }

    {
        ListView lv;
        int mode = 0;
        lv.SetItemLabelProvider(100, [&mode](int i, Label& lb) {
            lb.SetText(L"row " + std::to_wstring(i));
            if (mode == 0) lb.SetIcon(Icon::Close);
        });
        lv.Measure(Size(300.0f, 120.0f));
        lv.Arrange(Rect(0, 0, 300.0f, 120.0f));
        lv.RefreshChildren();
        bool icon0 = false;
        for (UIElement* e : lv.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"row 0") icon0 = lb->GetIcon() == Icon::Close;
        }
        CHECK(icon0);
        mode = 1;
        lv.NotifyChanged(0, 1);
        lv.RefreshChildren();
        bool iconCleared = false;
        for (UIElement* e : lv.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"row 0") iconCleared = lb->GetIcon() == Icon::None;
        }
        CHECK(iconCleared);
    }

    {
        TableView tv;
        int mode = 0;
        tv.SetCellLabelProvider(20, 2, [&mode](int r, int c, Label& lb) {
            lb.SetText(L"cell " + std::to_wstring(r) + L"," + std::to_wstring(c));
            if (mode == 0) lb.SetIcon(Icon::Close);
        });
        tv.Measure(Size(300.0f, 120.0f));
        tv.Arrange(Rect(0, 0, 300.0f, 120.0f));
        tv.RefreshChildren();
        bool icon0 = false;
        for (UIElement* e : tv.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"cell 0,0") icon0 = lb->GetIcon() == Icon::Close;
        }
        CHECK(icon0);
        mode = 1;
        tv.SetRowCount(20);
        tv.RefreshChildren();
        bool iconCleared = false;
        for (UIElement* e : tv.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"cell 0,0") iconCleared = lb->GetIcon() == Icon::None;
        }
        CHECK(iconCleared);
    }

    {
        TreeView tv;
        tv.SetColumnCount(1);
        tv.AddRoot(L"raw");
        int mode = 0;
        tv.SetNodeLabelProvider([&mode](const std::shared_ptr<TreeNode>&, int, Label& lb) {
            if (mode == 0) lb.SetIcon(Icon::Close);
        });
        tv.Measure(Size(300.0f, 120.0f));
        tv.Arrange(Rect(0, 0, 300.0f, 120.0f));
        tv.RefreshChildren();
        bool icon0 = false;
        for (UIElement* e : tv.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"raw") icon0 = lb->GetIcon() == Icon::Close;
        }
        CHECK(icon0);
        mode = 1;
        tv.RefreshNodeLabels();
        tv.RefreshChildren();
        bool iconCleared = false;
        for (UIElement* e : tv.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"raw") iconCleared = lb->GetIcon() == Icon::None;
        }
        CHECK(iconCleared);
    }

    {
        TreeView tv;
        auto root = tv.AddRoot(L"lazy-root");
        int loads = 0;
        tv.SetLazyLoader([&](std::shared_ptr<TreeNode> node) {
            if (++loads == 1) tv.AddChild(node, L"lazy-child");
        });
        tv.ExpandNode(root, true);
        CHECK(loads == 1);
        CHECK(tv.GetVisibleNodes().size() == 2);
    }

    {
        TreeView tv;
        tv.SetExpandAnimationDuration(0.2f);
        auto root = tv.AddRoot(L"animated-root");
        auto first = tv.AddChild(root, L"first-child");
        tv.AddChild(root, L"second-child");
        tv.Measure(Size(300.0f, 200.0f));
        tv.Arrange(Rect(0.0f, 0.0f, 300.0f, 200.0f));
        tv.RefreshChildren();
        CHECK(!tv.HasActiveExpandAnimation() && tv.GetVisibleNodeCount() == 1);

        tv.ExpandNode(root, true);
        CHECK(tv.HasActiveExpandAnimation() && tv.GetNodeExpandProgress(root) == 0.0f);
        CHECK(tv.GetVisibleNodeCount() == 3);
        CHECK(tv.GetNodeAtY(0.0f + TreeView::DefaultHeaderHeight + 2.0f) == root);
        tv.UpdateAnimation(0.1f);
        const float opening = tv.GetNodeExpandProgress(root);
        CHECK(opening > 0.2f && opening < 0.8f);
        CHECK(tv.GetNodeAtY(TreeView::DefaultHeaderHeight + 26.0f) == first);
        tv.RefreshChildren();
        tv.UpdateAnimation(0.2f);
        CHECK(!tv.HasActiveExpandAnimation() && tv.GetNodeExpandProgress(root) == 1.0f);
        CHECK(tv.GetVisibleNodeCount() == 3);

        tv.ExpandNode(root, false);
        CHECK(tv.HasActiveExpandAnimation() && tv.GetVisibleNodeCount() == 3);
        tv.UpdateAnimation(0.1f);
        const float closing = tv.GetNodeExpandProgress(root);
        CHECK(closing > 0.2f && closing < 0.8f);
        CHECK(tv.GetNodeAtY(TreeView::DefaultHeaderHeight + 26.0f) == first);
        tv.UpdateAnimation(0.2f);
        CHECK(!tv.HasActiveExpandAnimation() && tv.GetNodeExpandProgress(root) == 0.0f);
        CHECK(tv.GetVisibleNodeCount() == 1);

        tv.SetExpandAnimationDuration(0.0f);
        tv.ExpandNode(root, true);
        CHECK(!tv.HasActiveExpandAnimation() && tv.GetNodeExpandProgress(root) == 1.0f);
        CHECK(tv.GetVisibleNodeCount() == 3);
    }

    {
        Label lb(L"0123456789");
        const Size natural = lb.Measure(Size(FLT_MAX, FLT_MAX));
        lb.SetWidth(natural.width - 0.2f);
        lb.Measure(Size(natural.width, natural.height));
        lb.Arrange(Rect(0.0f, 0.0f, natural.width - 0.2f, natural.height));
        CHECK(lb.GetToolTip().empty());
    }

    {
        Label lb;
        LabelRun r1; r1.text = L"red"; r1.color = Color::FromArgb(255, 255, 0, 0);
        LabelRun r2; r2.text = L"blue"; r2.color = Color::FromArgb(255, 0, 0, 255);
        lb.SetRichText({ r1, r2 });
        CHECK(lb.HasRichText());
        CHECK(lb.GetText() == L"redblue");
        CHECK(lb.GetRichTextClip() == Label::RichTextClip::Clip);
        lb.SetRichTextClip(Label::RichTextClip::Ellipsis);
        CHECK(lb.GetRichTextClip() == Label::RichTextClip::Ellipsis);
        lb.SetRichTextClip(Label::RichTextClip::None);
        CHECK(lb.GetRichTextClip() == Label::RichTextClip::None);
        CHECK(lb.Measure(Size(500.0f, 100.0f)).width > 0.0f);
        lb.SetText(L"plain");
        CHECK(!lb.HasRichText());
        CHECK(lb.GetText() == L"plain");
    }

    {
        ListView lv;
        lv.SetItemLabelProvider(10, [](int i, Label& lb) {
            LabelRun a; a.text = L"row "; a.color = Color::FromArgb(255, 255, 0, 0);
            LabelRun b; b.text = std::to_wstring(i); b.color = Color::FromArgb(255, 0, 0, 255);
            lb.SetRichText({ a, b });
            lb.SetIcon(Icon::Close);
        });
        lv.Measure(Size(300.0f, 120.0f));
        lv.Arrange(Rect(0, 0, 300.0f, 120.0f));
        lv.RefreshChildren();
        bool rich = false;
        for (UIElement* e : lv.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->HasRichText() && lb->GetText() == L"row 0") rich = lb->GetIcon() == Icon::Close;
        }
        CHECK(rich);
    }

    }

    {
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = 2;
        bi.bmiHeader.biHeight = -1;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HDC dc = GetDC(nullptr);
        HBITMAP hbmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (dc) ReleaseDC(nullptr, dc);
        CHECK(hbmp != nullptr && bits != nullptr);
        if (hbmp && bits) {
            BYTE* px = static_cast<BYTE*>(bits);
            px[0] = 50; px[1] = 100; px[2] = 200; px[3] = 128;
            px[4] = 10; px[5] = 20;  px[6] = 30;  px[7] = 255;
            auto img = Image::FromHBITMAP(hbmp, false);
            CHECK(img && !img->IsNull());
            std::vector<BYTE> out;
            int w = 0, h = 0;
            CHECK(img && img->CopyPixelsBgra(out, w, h));
            CHECK(w == 2 && h == 1);
            if (out.size() >= 8) {
                CHECK(out[3] == 128);
                CHECK(out[7] == 255);
                CHECK(abs((int)out[0] - 50) <= 1);
                CHECK(abs((int)out[1] - 100) <= 1);
                CHECK(abs((int)out[2] - 200) <= 1);
            }
            DeleteObject(hbmp);
        }
    }
}




static void test_overlay_and_card_hover() {
    {
        Window w;
        auto combo = std::make_shared<ComboBox>();
        combo->SetItems({ L"one", L"two", L"three" });
        auto card = std::make_shared<Card>();
        card->SetHeight(100.0f);
        auto col = std::make_shared<ColumnBox>();
        col->AddChild(combo);
        col->AddChild(card);
        w.SetRootLayout(col);
        col->Measure(Size(240.0f, 240.0f));
        col->Arrange(Rect(0.0f, 0.0f, 240.0f, 240.0f));
        col->RefreshChildren();
        combo->Expand();
        combo->UpdateAnimation(1.0f);
        CHECK(combo->IsExpanded());
        CHECK(combo->HitTestOverlay(10.0f, 40.0f) == combo.get());
        CHECK(w.HitTestElementDIP(10.0f, 40.0f) == combo.get());
    }
    {
        Card card;
        card.OnMouseEnter();
        card.UpdateAnimation(0.1f);
        CHECK(!card.HasActiveAnimation());
        ApplyThemeToWidgetTree(&card, Theme::Dark());
        CHECK(!card.IsHoverAnimationEnabled());
        card.OnMouseEnter();
        card.UpdateAnimation(0.1f);
        CHECK(!card.HasActiveAnimation());
        card.SetHoverAnimationEnabled(true);
        card.UpdateAnimation(0.1f);
        CHECK(card.HasActiveAnimation());
    }
}

static void test_detached_subtree_window_references() {
    Window w;
    CHECK(w.Create(520, 360, L"detached-subtree-references"));
    auto root = std::make_shared<ColumnBox>();
    auto row = std::make_shared<RowBox>();
    auto button = std::make_shared<Button>(L"Nested");
    button->SetWidth(120.0f);
    button->SetHeight(36.0f);
    row->AddChild(button);
    root->AddChild(row);
    w.SetRootLayout(root);
    w.Show();
    w.RenderNowSync();

    const Rect r = button->GetArrangedRect();
    const float scale = w.GetDpiScale() / 96.0f;
    SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0,
        MAKELPARAM(lround((r.x + r.width * 0.5f) * scale),
            lround((r.y + r.height * 0.5f) * scale)));
    CHECK(w.GetHoveredElement() == button.get());

    // Clearing a container detaches the top-level row first and releases the nested
    // button afterwards. Every descendant must lose its window references before
    // windowId_ is cleared, otherwise currentHovered_ stays dangling.
    root->ClearChildren();
    CHECK(w.GetHoveredElement() == nullptr);
    CHECK(button->GetWindow() == nullptr);
    row.reset();
    button.reset();
    SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(0, 0));
    w.RenderNowSync();

    auto oldRoot = std::make_shared<ColumnBox>();
    auto oldButton = std::make_shared<Button>(L"Old root");
    oldButton->SetWidth(120.0f);
    oldButton->SetHeight(36.0f);
    oldRoot->AddChild(oldButton);
    w.SetRootLayout(oldRoot);
    w.RenderNowSync();
    const Rect oldR = oldButton->GetArrangedRect();
    SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0,
        MAKELPARAM(lround((oldR.x + oldR.width * 0.5f) * scale),
            lround((oldR.y + oldR.height * 0.5f) * scale)));
    CHECK(w.GetHoveredElement() == oldButton.get());

    auto replacement = std::make_shared<ColumnBox>();
    w.SetRootLayout(replacement);
    CHECK(w.GetHoveredElement() == nullptr);
    CHECK(oldButton->GetWindow() == nullptr);
    w.RenderNowSync();
    oldRoot.reset();
    oldButton.reset();
    SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(0, 0));
    w.RenderNowSync();
}

static void test_frame_rate_limit_pacing() {
    std::printf("Frame rate limit: blocking and non-blocking paths are paced\n");
    const bool oldDebug = IsDebugEnabled();
    SetDebugEnabled(true);

    Window w;
    CHECK(w.Create(420, 260, L"frame-rate-limit-pacing"));
    auto root = std::make_shared<ColumnBox>();
    auto ring = std::make_shared<ProgressRing>(32.0f);
    ring->SetIndeterminate(true);
    root->AddChild(ring);
    w.SetRootLayout(root);
    w.SetFrameRateLimit(10);
    auto heartbeat = w.CreateTimer(50);
    int heartbeatTicks = 0;
    heartbeat->Tick.connect([&] { ++heartbeatTicks; });
    w.Show();
    // The runner executes modules in parallel. Keep this timing probe above other test
    // windows; DWM throttles occluded flip-model windows and would masquerade as UI pacing.
    SetWindowPos(w.GetHwnd(), HWND_TOPMOST, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    w.RenderNowSync();
    PumpFor(180);

    auto measureRate = [&](int milliseconds) {
        const unsigned long long first = w.DebugStats().frame;
        const ULONGLONG start = GetTickCount64();
        PumpFor(milliseconds);
        const unsigned long long frames = w.DebugStats().frame - first;
        const ULONGLONG rawElapsed = GetTickCount64() - start;
        const double elapsed = static_cast<double>(rawElapsed ? rawElapsed : 1);
        return static_cast<double>(frames) * 1000.0 / elapsed;
    };

    const double blockingRate = measureRate(1250);
    std::printf("frame pacing rates: blocking10=%.2f", blockingRate);
    CHECK(blockingRate >= 5.0);     // slow CI machines may miss a few ticks
    CHECK(blockingRate <= 18.0);    // old code ignored 10 FPS and ran at 60/120 Hz

    w.SetFrameRateLimit(20);
    PumpFor(180);
    const double blocking20 = measureRate(1000);
    std::printf(" blocking20=%.2f", blocking20);
    CHECK(blocking20 >= 9.0);
    CHECK(blocking20 <= 32.0);

    // Runtime reset must drop back to the present/vblank path and must not starve
    // framework timers behind an immediately re-armed WM_APP pacing loop.
    w.SetFrameRateLimit(0);
    const int heartbeatBeforeUnlimited = heartbeatTicks;
    const double unlimitedRate = measureRate(650);
    std::printf(" unlimited=%.2f", unlimitedRate);
    CHECK(unlimitedRate >= 14.0);   // topmost isolation still tolerates slow CI machines
    CHECK(heartbeatTicks > heartbeatBeforeUnlimited + 4);

    // Use 10 FPS as the low-rate reference for runtime reset. A 30 FPS limit
    // can be capped by DWM when parallel test windows occlude each other.
    w.SetFrameRateLimit(10);
    PumpFor(180);
    const double blocking10Again = measureRate(750);
    std::printf(" blocking10again=%.2f", blocking10Again);
    CHECK(blocking10Again >= 5.0);
    CHECK(blocking10Again <= 15.0);

    const int heartbeatBeforeReset = heartbeatTicks;
    w.SetFrameRateLimit(0);
    const double resetRate = measureRate(650);
    std::printf(" reset0=%.2f", resetRate);
    CHECK(resetRate >= 14.0);
    CHECK(resetRate > blocking10Again * 1.4);
    CHECK(heartbeatTicks > heartbeatBeforeReset + 4);

    w.SetNonBlockingPresent(true);
    w.SetFrameRateLimit(10);
    PumpFor(180);
    const double nonBlockingRate = measureRate(1250);
    std::printf(" nonblocking10=%.2f\n", nonBlockingRate);
    CHECK(nonBlockingRate >= 5.0);
    CHECK(nonBlockingRate <= 18.0);

    SetDebugEnabled(oldDebug);
}

static void test_frame_stats_semantics() {
    std::printf("Frame stats: per-frame counts and phase timings stay separated\n");
    const bool oldDebug = IsDebugEnabled();
    SetDebugEnabled(true);

    Window w;
    CHECK(w.Create(420, 260, L"frame-stats-semantics"));
    auto root = std::make_shared<ColumnBox>();
    for (int i = 0; i < 4; ++i) {
        root->AddChild(std::make_shared<Label>(L"frame-stat-child"));
    }
    w.SetRootLayout(root);

    const unsigned long long firstFrame = w.DebugStats().frame;
    for (int pass = 0; pass < 2; ++pass) {
        w.SetNonBlockingPresent(pass != 0);
        for (int i = 0; i < 6; ++i) {
            Sleep(2);
            w.RenderNowSync();
            const detail::FrameStats& s = w.DebugStats();
            CHECK(s.frame > firstFrame);
            CHECK(s.elementCount == 5);
            CHECK(s.visibleCount == 5);   // old code accumulated 5 per frame
            CHECK(s.visibleCount <= s.elementCount);
            CHECK(s.deltaTimeMs >= 0.0);
            CHECK(s.frameIntervalMs + 0.01 >= s.deltaTimeMs);
            CHECK(s.advanceMs >= 0.0);
            CHECK(s.cacheMs >= 0.0);
            CHECK(s.composeMs >= 0.0);
            CHECK(s.presentMs >= 0.0);
            CHECK(std::fabs(s.renderMs - (s.cacheMs + s.composeMs)) < 0.0001);
            CHECK(s.frameMs + 0.0001 >= s.renderMs + s.presentMs);
            CHECK(s.frameMs > 0.0);
            CHECK(s.composeMs > 0.0);
        }
    }
    const std::wstring dump = detail::DumpFrameStats(&w);
    CHECK(dump.find(L"interval=") != std::wstring::npos);
    CHECK(dump.find(L"cache=") != std::wstring::npos);
    CHECK(dump.find(L"compose=") != std::wstring::npos);
    CHECK(dump.find(L"present=") != std::wstring::npos);
    CHECK(dump.find(L"frameWall=") != std::wstring::npos);

    SetDebugEnabled(oldDebug);
}

static void test_offscreen_cache_culling() {
    std::printf("Cache pre-pass: viewport and transform clipping avoids offscreen GPU bitmaps\n");
    const bool oldDebug = IsDebugEnabled();
    SetDebugEnabled(true);
    {
        Window w;
        CHECK(w.Create(480, 300, L"offscreen-cache-scroll"));
        auto viewer = std::make_shared<ScrollViewer>();
        viewer->SetVerticalScrollBarVisibility(ScrollViewer::ScrollBarVisibility::Always);
        viewer->SetVerticalStretchWeight(1.0f);
        auto content = std::make_shared<ColumnBox>();
        std::vector<std::shared_ptr<Label>> labels;
        for (int i = 0; i < 500; ++i) {
            auto label = std::make_shared<Label>(L"offscreen cache probe " + std::to_wstring(i));
            label->SetHeight(36.0f);
            content->AddChild(label);
            labels.push_back(label);
        }
        viewer->SetContent(content);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(viewer);
        w.SetRootLayout(root);
        w.RenderNowSync();

        auto farLabel = labels[450];
        int validCaches = 0;
        for (const auto& label : labels) {
            if (label->DebugCacheValid()) ++validCaches;
        }
        CHECK(labels.front()->DebugCacheValid());
        CHECK(labels.front()->DebugCacheBytes() > 0);
        CHECK(validCaches > 0 && validCaches < 20);   // old eager pre-pass allocated all 500
        CHECK(!farLabel->DebugCacheValid());     // old DrawDirtyCaches allocated this offscreen bitmap
        CHECK(farLabel->DebugCacheBytes() == 0);

        const float farOffset = max(0.0f, farLabel->GetArrangedRect().y - 80.0f);
        viewer->ScrollTo(0.0f, farOffset, false);
        w.RenderNowSync();
        CHECK(farLabel->DebugCacheValid());
        CHECK(farLabel->DebugCacheBytes() > 0);

        // A valid cached element that is dirtied while offscreen must keep its pending
        // repaint, but must not rebuild until it is visible again.
        viewer->ScrollTo(0.0f, 0.0f, false);
        w.RenderNowSync();
        const unsigned long long drawsBefore = farLabel->DebugDrawCount();
        farLabel->SetTextColor(Color::FromArgb(255, 220, 40, 40));
        w.RenderNowSync();
        CHECK(farLabel->DebugDrawCount() == drawsBefore);
        viewer->ScrollTo(0.0f, farOffset, false);
        w.RenderNowSync();
        CHECK(farLabel->DebugDrawCount() > drawsBefore);
        CHECK(farLabel->DebugCacheValid());
    }
    {
        Window w;
        CHECK(w.Create(360, 220, L"offscreen-cache-transform"));
        auto child = std::make_shared<Label>(L"transformed cache probe");
        child->SetHeight(32.0f);
        auto host = std::make_shared<ClipTransformProbe>(child);
        host->childBounds = Rect(20.0f, 20.0f, 120.0f, 32.0f);
        host->localClip = Rect(20.0f, 20.0f, 180.0f, 80.0f);
        host->childTransform = D2D1::Matrix3x2F::Translation(600.0f, 0.0f);
        w.SetRootLayout(host);
        w.RenderNowSync();
        CHECK(!child->DebugCacheValid());         // raw rect intersects clip, transformed rect does not

        // Conversely, a raw offscreen rect transformed into the clip must be rasterized.
        child->SetTextColor(Color::FromArgb(255, 20, 120, 220));
        host->childBounds = Rect(700.0f, 20.0f, 120.0f, 32.0f);
        host->childTransform = D2D1::Matrix3x2F::Translation(-650.0f, 0.0f);
        host->InvalidateLayout();
        w.RenderNowSync();
        CHECK(child->DebugCacheValid());
        CHECK(child->DebugCacheBytes() > 0);
    }
    {
        Window w;
        CHECK(w.Create(360, 220, L"offscreen-cache-shadow-bleed"));
        auto child = std::make_shared<Label>(L"shadow bleed probe");
        child->SetHeight(32.0f);
        child->SetShadow(true);
        child->SetShadowBlur(6.0f);
        auto host = std::make_shared<ClipTransformProbe>(child);
        host->childBounds = Rect(40.0f, 60.0f, 120.0f, 32.0f);
        host->localClip = Rect(20.0f, 100.0f, 180.0f, 20.0f);
        w.SetRootLayout(host);
        w.RenderNowSync();
        CHECK(child->DebugCacheValid());          // shadow bleed reaches y=108 into clip starting at y=100

        child->SetShadow(false);
        w.RenderNowSync();
        CHECK(!child->DebugCacheValid());         // no bleed reaches the clip anymore
    }
    {
        // Window-level budget/LRU: evict offscreen entry bitmaps, never evict
        // the visible working set, and report live byte accounting.
        const Window::RenderCachePolicy savedDefault = Window::GetDefaultRenderCachePolicy();
        Window::RenderCachePolicy policy;
        policy.enabled = true;
        policy.byteBudget = 300ull * 1024ull;
        policy.offscreenGraceMs = 0;
        Window::RenderCachePolicy appPolicy = policy;
        appPolicy.byteBudget = 600ull * 1024ull;
        Window::SetDefaultRenderCachePolicy(appPolicy);
        Window w;
        CHECK(w.Create(480, 300, L"offscreen-cache-budget"));
        CHECK(!w.IsRenderCachePolicyOverridden());
        CHECK(w.GetRenderCachePolicy().byteBudget == appPolicy.byteBudget);
        w.SetRenderCachePolicy(policy);
        CHECK(w.IsRenderCachePolicyOverridden());
        CHECK(w.GetRenderCachePolicy().byteBudget == policy.byteBudget);
        CHECK(w.GetRenderCachePolicy().offscreenGraceMs == 0);
        Window::RenderCachePolicy changedDefault = appPolicy;
        changedDefault.byteBudget = 700ull * 1024ull;
        Window::SetDefaultRenderCachePolicy(changedDefault);
        CHECK(w.GetRenderCachePolicy().byteBudget == policy.byteBudget);   // window override wins
        w.ResetRenderCachePolicy();
        CHECK(!w.IsRenderCachePolicyOverridden());
        CHECK(w.GetRenderCachePolicy().byteBudget == changedDefault.byteBudget);
        w.SetRenderCachePolicy(policy);   // restore the tight policy used below
        auto viewer = std::make_shared<ScrollViewer>();
        viewer->SetVerticalScrollBarVisibility(ScrollViewer::ScrollBarVisibility::Always);
        viewer->SetVerticalStretchWeight(1.0f);
        auto content = std::make_shared<ColumnBox>();
        std::vector<std::shared_ptr<Label>> labels;
        for (int i = 0; i < 80; ++i) {
            auto label = std::make_shared<Label>(L"budget cache probe " + std::to_wstring(i));
            label->SetWidth(420.0f);
            label->SetHeight(84.0f);
            content->AddChild(label);
            labels.push_back(label);
        }
        viewer->SetContent(content);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(viewer);
        w.SetRootLayout(root);
        w.RenderNowSync();
        auto stats = w.GetRenderCacheStats();
        CHECK(stats.entries > 0 && stats.visibleEntries > 0);
        CHECK(stats.bytes == stats.visibleBytes + stats.offscreenBytes);
        CHECK(labels.front()->DebugCacheBytes() > 0);
        const float bottomOffset = max(0.0f, labels.back()->GetArrangedRect().y - 60.0f);
        viewer->ScrollTo(0.0f, bottomOffset, false);
        Sleep(2);
        w.RenderNowSync();
        CHECK(labels.front()->DebugCacheBytes() == 0);
        CHECK(labels.back()->DebugCacheValid());
        stats = w.GetRenderCacheStats();
        CHECK(stats.entries > 0 && stats.visibleEntries > 0);
        CHECK(stats.bytes == stats.visibleBytes);   // soft budget never evicts visible entries
        CHECK(stats.offscreenEntries == 0);
        const uint64_t trimmed = w.TrimRenderCache();
        (void)trimmed;
        stats = w.GetRenderCacheStats();
        CHECK(stats.offscreenEntries == 0);
        Window::SetDefaultRenderCachePolicy(savedDefault);
    }
    {
        // Present-damage policy defaults/overrides and full-redraw request are
        // foundation APIs; TrackOnly must keep pixel behavior on the full path.
        const Window::PresentDamagePolicy savedPresent = Window::GetDefaultPresentDamagePolicy();
        Window::PresentDamagePolicy appDefault;
        appDefault.mode = Window::PresentDamageMode::TrackOnly;
        Window::SetDefaultPresentDamagePolicy(appDefault);
        Window w;
        CHECK(w.Create(320, 180, L"present-damage-foundation"));
        CHECK(!w.IsPresentDamagePolicyOverridden());
        CHECK(w.GetPresentDamagePolicy().mode == Window::PresentDamageMode::TrackOnly);
        Window::PresentDamagePolicy windowPolicy;
        windowPolicy.mode = Window::PresentDamageMode::FullFrame;
        w.SetPresentDamagePolicy(windowPolicy);
        CHECK(w.IsPresentDamagePolicyOverridden());
        CHECK(w.GetPresentDamagePolicy().mode == Window::PresentDamageMode::FullFrame);
        w.ResetPresentDamagePolicy();
        CHECK(!w.IsPresentDamagePolicyOverridden());
        CHECK(w.GetPresentDamagePolicy().mode == Window::PresentDamageMode::TrackOnly);
        auto label = std::make_shared<Label>(L"damage foundation");
        label->SetWidth(120.0f);
        label->SetHeight(32.0f);
        auto damageRoot = std::make_shared<ColumnBox>();
        damageRoot->AddChild(label);
        w.SetRootLayout(damageRoot);
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        auto stats = w.GetPresentDamageStats();
        CHECK(stats.framesScheduled >= 1);
        CHECK(stats.framesFull >= 1);
        const uint64_t before = stats.framesScheduled;
        w.RequestFullRedraw();
        w.RenderNowSync();
        stats = w.GetPresentDamageStats();
        CHECK(stats.framesScheduled > before);
        CHECK(stats.framesFull >= 2);
        uint64_t oldId = 0;
        { auto temp = std::make_shared<Label>(L"id probe"); oldId = temp->GetElementId(); }
        auto fresh = std::make_shared<Label>(L"id probe 2");
        CHECK(oldId != 0 && fresh->GetElementId() != oldId);
        Window::SetDefaultPresentDamagePolicy(savedPresent);
    }
    {
        Window w;
        CHECK(w.Create(320, 180, L"present-damage-direct-partial"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto label = std::make_shared<Label>(L"partial damage probe");
        label->SetWidth(160.0f);
        label->SetHeight(32.0f);
        root->AddChild(label);
        w.SetRootLayout(root);
        w.RenderNowSync();   // establish first confirmed paint plan
        w.ResetPresentDamageStats();
        label->SetTextColor(Color::FromArgb(255, 220, 40, 40));   // visual only, no layout
        w.RenderNowSync();
        const auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesScheduled >= 1);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.dirtyRectsSubmitted >= 1);
        CHECK(ps.pixelsComposed < 320ull * 180ull);
        CHECK(ps.pixelsComposed > 0);
    }
    {
        // A parent container aggregates HasActiveAnimation() from descendants.
        // That must not turn a self-repainting child's small animation into a
        // full-window fallback.
        Window w;
        CHECK(w.Create(400, 240, L"present-damage-aggregate-animation"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto ring = std::make_shared<ProgressRing>(36.0f);
        ring->SetIndeterminate(true);
        root->AddChild(ring);
        root->AddChild(std::make_shared<Label>(L"static sibling"));
        w.SetRootLayout(root);
        w.RenderNowSync();
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        const auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAnimation == 0);
        CHECK(ps.pixelsComposed < 400ull * 240ull);
        CHECK(ps.pixelsComposed > 0);
    }
    {
        // Implicit render-transform animation does not call RequestRepaint.
        // PaintPlan matrix diff (old + new world bounds) must localize it.
        Window w;
        CHECK(w.Create(400, 240, L"present-damage-transform-animation"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto host = std::make_shared<AnimatedTransformProbe>();
        w.SetRootLayout(host);
        w.RenderNowSync();
        w.ResetPresentDamageStats();
        host->Begin();
        w.RenderNowSync();
        const auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAnimation == 0);
        CHECK(ps.pixelsComposed < 400ull * 240ull);
        CHECK(ps.pixelsComposed > 0);
    }
    {
        // Scrolling inserts/removes virtual rows before the sibling content.
        // That shifts global paint indices but not relative order of surviving
        // siblings, so it must not mark the right-hand static pane dirty.
        Window w;
        CHECK(w.Create(420, 220, L"present-damage-order-stability"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<RowBox>();
        auto list = std::make_shared<ListView>();
        list->SetWidth(140.0f);
        list->SetHeight(220.0f);
        list->SetHorizontalStretchWeight(0.0f);
        for (int i = 0; i < 60; ++i) list->AddItem(L"row " + std::to_wstring(i));
        auto staticPane = std::make_shared<Label>(L"static right pane");
        staticPane->SetWidth(220.0f);
        staticPane->SetHeight(60.0f);
        staticPane->SetHorizontalStretchWeight(0.0f);
        root->AddChild(list);
        root->AddChild(staticPane);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        w.ResetPresentDamageStats();
        list->SetScrollAnimationSpeed(20.0f);
        for (int i = 0; i < 12; ++i) list->OnMouseWheel(0.0f, -1.0f);
        Sleep(5);
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        const double scale = w.GetDpiScale() / 96.0;
        const uint64_t fullPx = (uint64_t)ceil(420.0 * scale) * (uint64_t)ceil(220.0 * scale);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAnimation == 0);
        CHECK(ps.pixelsComposed < fullPx * 3ull / 4ull);
        // Second animation frame exercises both parent animation aggregation
        // and stable-relative-order metadata diff while rows keep sliding.
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAnimation == 0);
        CHECK(ps.pixelsComposed < fullPx * 3ull / 4ull);
    }
    {
        // A live off-viewport label may request repaint every timer tick. It
        // has an empty effective clip, so no pixels are dirty and the window
        // must skip presentation instead of converting the raw offscreen local
        // rectangle into a full-window fallback.
        Window w;
        CHECK(w.Create(340, 200, L"present-damage-offscreen-pending"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto scroll = std::make_shared<ScrollViewer>();
        auto content = std::make_shared<ColumnBox>();
        auto top = std::make_shared<Label>(L"top visible");
        top->SetHeight(40.0f);
        auto bottom = std::make_shared<Label>(L"bottom offscreen");
        bottom->SetHeight(36.0f);
        bottom->SetMargin(Thickness(0.0f, 300.0f, 0.0f, 0.0f));
        content->AddChild(top);
        content->AddChild(bottom);
        scroll->SetContent(content);
        scroll->SetFillWidth(true);
        scroll->SetFillHeight(true);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(scroll);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        w.ResetPresentDamageStats();
        bottom->SetTextFast(L"bottom offscreen updated");
        bottom->RequestRepaint();
        w.RenderNowSync();
        const auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesScheduled >= 1);
        CHECK(ps.framesSkippedNoDamage >= 1);
        CHECK(ps.framesFull == 0);
        CHECK(ps.pixelsComposed == 0);
        CHECK(ps.fallbackAnimation == 0);
    }
    {
        // Focus changes, typing layout invalidation and IME composition are
        // all bounded by the focused control. None of them may escalate to a
        // whole-window frame.
        Window w;
        CHECK(w.Create(420, 220, L"present-damage-text-input"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto caption = std::make_shared<Label>(L"static caption");
        caption->SetHeight(28.0f);
        auto input = std::make_shared<TextBox>();
        input->SetWidth(180.0f);
        input->SetHeight(34.0f);
        input->SetHorizontalStretchWeight(0.0f);
        root->AddChild(caption);
        root->AddChild(input);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        const double scale = w.GetDpiScale() / 96.0;
        const uint64_t fullPx = (uint64_t)ceil(420.0 * scale) * (uint64_t)ceil(220.0 * scale);

        w.ResetPresentDamageStats();
        w.FocusElement(input.get());
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackFocus == 0);
        CHECK(ps.pixelsComposed < fullPx / 2ull);

        w.ResetPresentDamageStats();
        input->OnChar(L'A');
        Sleep(2);
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackLayout == 0);
        CHECK(ps.pixelsComposed < fullPx / 2ull);

        w.ResetPresentDamageStats();
        input->SetCompositionText(L"ni", true, 2);
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.pixelsComposed < fullPx / 2ull);
    }
    {
        // Caret blink is an 80 ms discrete deadline in this probe. It must
        // produce a few bounded partial frames, not a 60 Hz empty animation
        // loop or full-window fallback while the caret simply waits.
        Window w;
        CHECK(w.Create(360, 180, L"cursor-blink-deadline"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto input = std::make_shared<TextBox>();
        input->SetWidth(160.0f);
        input->SetHeight(34.0f);
        input->SetHorizontalStretchWeight(0.0f);
        input->SetCursorBlinkInterval(0.08f);
        root->AddChild(input);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        w.Show();
        PumpFor(20);
        w.FocusElement(input.get());
        w.RenderNowSync();
        w.ResetPresentDamageStats();
        PumpFor(320);
        const auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 2);
        CHECK(ps.framesPartialAccepted <= 6);
        CHECK(ps.framesScheduled <= 8);
        CHECK(ps.fallbackAnimation == 0);
    }
    {
        Window w;
        CHECK(w.Create(600, 300, L"textedit-blink-deadline"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto input = std::make_shared<TextEdit>();
        input->SetWidth(220.0f);
        input->SetHeight(100.0f);
        input->SetHorizontalStretchWeight(0.0f);
        input->SetCursorBlinkInterval(0.08f);
        input->SetPlainText(L"alpha\nbeta");
        root->AddChild(input);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        w.Show();
        PumpFor(20);
        w.FocusElement(input.get());
        w.RenderNowSync();
        w.ResetPresentDamageStats();
        PumpFor(320);
        const auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 2);
        CHECK(ps.framesPartialAccepted <= 6);
        CHECK(ps.framesScheduled <= 8);
        CHECK(ps.fallbackAnimation == 0);
    }
    {
        Window w;
        CHECK(w.Create(320, 180, L"present-damage-skip-unchanged"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::SkipUnchanged;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(std::make_shared<Label>(L"skip unchanged probe"));
        w.SetRootLayout(root);
        w.RenderNowSync();   // first coherent frame
        w.ResetPresentDamageStats();
        w.RenderNowSync();   // no layout/theme/animation/pending work
        const auto sk = w.GetPresentDamageStats();
        CHECK(sk.framesScheduled == 1);
        CHECK(sk.framesSkippedNoDamage == 1);
        CHECK(sk.framesFull == 0);
        CHECK(sk.pixelsComposed == 0);
        w.RequestFullRedraw();
        w.RenderNowSync();
        const auto forced = w.GetPresentDamageStats();
        CHECK(forced.framesSkippedNoDamage == 1);
        CHECK(forced.framesFull >= 1);
    }
    {
        // Present recovery is a sticky full-frame contract. The same pure
        // classifier drives EnsureSwapBackBuffer, EndDraw and Present1 in
        // production, including hardware-loss and D2D target recreation.
        const auto ok = detail::ClassifyPresentResult(S_OK, false);
        CHECK(ok.state == detail::PresentTransactionState::Idle);
        CHECK(ok.presented);
        CHECK(!ok.retryPending && !ok.fullRedrawRequired);

        const auto retry = detail::ClassifyPresentResult(
            DXGI_ERROR_WAS_STILL_DRAWING, true);
        CHECK(retry.state == detail::PresentTransactionState::RetryPending);
        CHECK(retry.retryPending && !retry.presented);
        CHECK(!retry.fullRedrawRequired);

        const auto blockingBusy = detail::ClassifyPresentResult(
            DXGI_ERROR_WAS_STILL_DRAWING, false);
        CHECK(blockingBusy.state == detail::PresentTransactionState::FullRequired);
        CHECK(blockingBusy.fullRedrawRequired && !blockingBusy.presented);

        const auto occluded = detail::ClassifyPresentResult(DXGI_STATUS_OCCLUDED, false);
        CHECK(occluded.state == detail::PresentTransactionState::Occluded);
        CHECK(occluded.fullRedrawRequired && !occluded.presented);

        const auto removed = detail::ClassifyPresentResult(DXGI_ERROR_DEVICE_REMOVED, false);
        const auto reset = detail::ClassifyPresentResult(DXGI_ERROR_DEVICE_RESET, false);
        CHECK(removed.state == detail::PresentTransactionState::DeviceLost);
        CHECK(reset.state == detail::PresentTransactionState::DeviceLost);
        CHECK(removed.fullRedrawRequired && reset.fullRedrawRequired);

        const auto presentFailed = detail::ClassifyPresentResult(E_FAIL, false);
        CHECK(presentFailed.state == detail::PresentTransactionState::FullRequired);
        CHECK(presentFailed.fullRedrawRequired && !presentFailed.presented);
        const auto drawFailed = detail::ClassifyRenderCommitResult(D2DERR_RECREATE_TARGET);
        CHECK(drawFailed.state == detail::PresentTransactionState::FullRequired);
        CHECK(drawFailed.fullRedrawRequired);
        const auto drawOk = detail::ClassifyRenderCommitResult(S_OK);
        CHECK(drawOk.state == detail::PresentTransactionState::Idle);
        CHECK(!drawOk.fullRedrawRequired);

        CHECK(detail::FailureRequiresDeviceRecreate(DXGI_ERROR_DEVICE_REMOVED));
        CHECK(detail::FailureRequiresDeviceRecreate(DXGI_ERROR_DEVICE_RESET));
        CHECK(detail::FailureRequiresDeviceRecreate(D2DERR_RECREATE_TARGET));
        CHECK(!detail::FailureRequiresDeviceRecreate(E_FAIL));

        CHECK(!detail::DirtyAreaRequiresFullRepaint(0.60f, 59, 100));
        CHECK(detail::DirtyAreaRequiresFullRepaint(0.60f, 60, 100));
        CHECK(!detail::DirtyAreaRequiresFullRepaint(0.0f, 100, 100));
        CHECK(!detail::DirtyAreaRequiresFullRepaint(-1.0f, 100, 100));
        CHECK(!detail::DirtyAreaRequiresFullRepaint(
            std::numeric_limits<float>::quiet_NaN(), 100, 100));
        CHECK(!detail::DirtyAreaRequiresFullRepaint(2.0f, 99, 100));
        CHECK(detail::DirtyAreaRequiresFullRepaint(2.0f, 100, 100));
    }
    {
        // An application default is the effective policy when the window has
        // no override; it must enter the real partial path, not merely appear
        // in GetPresentDamagePolicy().
        const Window::PresentDamagePolicy saved = Window::GetDefaultPresentDamagePolicy();
        Window::PresentDamagePolicy appDefault;
        appDefault.mode = Window::PresentDamageMode::PartialWhenSafe;
        Window::SetDefaultPresentDamagePolicy(appDefault);
        {
            Window w;
            CHECK(w.Create(360, 200, L"present-default-partial-effective"));
            w.SetBackdrop(Backdrop::None);
            auto root = std::make_shared<ColumnBox>();
            auto label = std::make_shared<Label>(L"default partial probe");
            label->SetWidth(160.0f);
            label->SetHeight(32.0f);
            root->AddChild(label);
            w.SetRootLayout(root);
            CHECK(!w.IsPresentDamagePolicyOverridden());
            CHECK(w.GetPresentDamagePolicy().mode == Window::PresentDamageMode::PartialWhenSafe);
            w.RenderNowSync();
            w.ResetPresentDamageStats();
            label->SetTextColor(Color::FromArgb(255, 30, 120, 220));
            w.RenderNowSync();
            const auto ps = w.GetPresentDamageStats();
            CHECK(ps.framesPartialAccepted >= 1);
            CHECK(ps.framesFull == 0);
            CHECK(ps.dirtyRectsSubmitted >= 1);
        }
        Window::SetDefaultPresentDamagePolicy(saved);
    }
    {
        // SkipUnchanged has the same inheritance rule: no per-window override
        // is required when the application default explicitly enables it.
        const Window::PresentDamagePolicy saved = Window::GetDefaultPresentDamagePolicy();
        Window::PresentDamagePolicy appDefault;
        appDefault.mode = Window::PresentDamageMode::SkipUnchanged;
        Window::SetDefaultPresentDamagePolicy(appDefault);
        {
            Window w;
            CHECK(w.Create(320, 180, L"present-default-skip-effective"));
            w.SetBackdrop(Backdrop::None);
            auto root = std::make_shared<ColumnBox>();
            root->AddChild(std::make_shared<Label>(L"default skip probe"));
            w.SetRootLayout(root);
            CHECK(!w.IsPresentDamagePolicyOverridden());
            w.RenderNowSync();
            w.ResetPresentDamageStats();
            w.RenderNowSync();
            const auto ps = w.GetPresentDamageStats();
            CHECK(ps.framesScheduled == 1);
            CHECK(ps.framesSkippedNoDamage == 1);
            CHECK(ps.framesFull == 0);
            CHECK(ps.pixelsComposed == 0);
        }
        Window::SetDefaultPresentDamagePolicy(saved);
    }
    {
        // A merged damage rectangle over the configured area ratio must
        // escalate to a full frame and leave an observable reason counter.
        Window w;
        CHECK(w.Create(360, 200, L"present-damage-area-ratio"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        p.fullRepaintAreaRatio = 0.01f;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto label = std::make_shared<Label>(L"area ratio probe");
        label->SetWidth(160.0f);
        label->SetHeight(32.0f);
        root->AddChild(label);
        w.SetRootLayout(root);
        w.RenderNowSync();
        w.ResetPresentDamageStats();
        label->SetTextColor(Color::FromArgb(255, 210, 60, 50));
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull >= 1);
        CHECK(ps.framesPartialAccepted == 0);
        CHECK(ps.fallbackAreaRatio >= 1);
        CHECK(ps.fullFallbacks >= 1);

        // Zero disables only the area threshold; safe partial presentation
        // remains available and the fallback counter must stop increasing.
        p.fullRepaintAreaRatio = 0.0f;
        w.SetPresentDamagePolicy(p);
        w.ResetPresentDamageStats();
        label->SetTextColor(Color::FromArgb(255, 40, 180, 110));
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAreaRatio == 0);
    }
    {
        // The experimental purple overlay is observability, not real damage.
        // Clearing a full-frame purple marker must not feed back into the
        // area-ratio trigger and lock the window to full frames forever.
        Window w;
        CHECK(w.Create(400, 240, L"present-overlay-no-full-loop"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        w.SetPresentDamageDebugOverlay(true);
        auto root = std::make_shared<RowBox>();
        auto label = std::make_shared<Label>(L"overlay loop probe");
        label->SetWidth(80.0f);
        label->SetHeight(24.0f);
        label->SetHorizontalStretchWeight(0.0f);
        root->AddChild(label);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();   // full frame leaves a full-window purple marker
        w.ResetPresentDamageStats();
        label->SetTextColor(Color::FromArgb(255, 200, 40, 40));
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAreaRatio == 0);

        // The cleanup frame shrank the marker back to the real label damage;
        // the next update should be a normal small partial frame again.
        w.ResetPresentDamageStats();
        label->SetTextColor(Color::FromArgb(255, 40, 160, 80));
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        const double scale = w.GetDpiScale() / 96.0;
        const uint64_t fullPixels =
            (uint64_t)ceil(400.0 * scale) * (uint64_t)ceil(240.0 * scale);
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAreaRatio == 0);
        CHECK(ps.pixelsComposed < fullPixels / 3ull);
    }
    {
        // Scrollbar hover expansion is bounded by the bar's own bleed. It must
        // not invalidate the whole parent ScrollViewer and then trip the
        // area-ratio fallback into full-window frames.
        Window w;
        CHECK(w.Create(600, 300, L"present-scrollbar-hover-bounded"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto scroll = std::make_shared<ScrollViewer>();
        scroll->SetVerticalScrollBarVisibility(ScrollViewer::ScrollBarVisibility::Always);
        auto content = std::make_shared<ColumnBox>();
        for (int i = 0; i < 18; ++i) {
            auto row = std::make_shared<Label>(L"scrollbar hover row " + std::to_wstring(i));
            row->SetHeight(32.0f);
            content->AddChild(row);
        }
        scroll->SetContent(content);
        scroll->SetFillWidth(true);
        scroll->SetFillHeight(true);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(scroll);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        scroll->RefreshChildren();
        ScrollBar* bar = nullptr;
        for (UIElement* child : scroll->GetChildren())
            if (auto* candidate = dynamic_cast<ScrollBar*>(child)) { bar = candidate; break; }
        CHECK(bar != nullptr && bar->IsVisible());
        if (bar) {
            const Rect br = bar->GetArrangedRect();
            const float scale = w.GetDpiScale() / 96.0f;
            const LPARAM point = MAKELPARAM(
                lround((br.x + br.width * 0.5f) * scale),
                lround((br.y + br.height * 0.5f) * scale));
            w.ResetPresentDamageStats();
            SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, point);
            w.RenderNowSync();
            const auto ps = w.GetPresentDamageStats();
            const uint64_t fullPixels =
                (uint64_t)ceil(600.0 * scale) * (uint64_t)ceil(300.0 * scale);
            CHECK(ps.framesFull == 0);
            CHECK(ps.framesPartialAccepted >= 1);
            CHECK(ps.fallbackAreaRatio == 0);
            CHECK(ps.pixelsComposed < fullPixels / 4ull);
        }
    }
    {
        // ScrollViewer is a transparent viewport. Entering its blank margin must
        // not repaint the whole viewport through the base hover implementation,
        // and leaving it must not fabricate a content-root mouse-leave either.
        // The large viewport area here intentionally exceeds the 60% threshold
        // once expanded to physical damage pixels, reproducing the real Demo.
        Window w;
        CHECK(w.Create(600, 300, L"present-scrollviewer-blank-hover"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto scroll = std::make_shared<ScrollViewer>();
        auto content = std::make_shared<ColumnBox>();
        auto hoverButton = std::make_shared<Button>(L"small hover target");
        hoverButton->SetWidth(110.0f);
        hoverButton->SetHeight(28.0f);
        hoverButton->SetHorizontalStretchWeight(0.0f);
        hoverButton->SetAutoSizeToText(false);
        hoverButton->SetUseCache(false);
        content->AddChild(hoverButton);
        scroll->SetContent(content);
        // Match the Demo's observable geometry: the stretched page content is
        // inset from the viewport edge, leaving a blank ScrollViewer margin.
        scroll->SetContentMargin(Thickness(100.0f, 20.0f, 0.0f, 0.0f));
        scroll->SetFillWidth(true);
        scroll->SetFillHeight(true);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(scroll);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        w.RenderNowSync();   // settle any first-layout / scrollbar-range work
        const float scale = w.GetDpiScale() / 96.0f;
        const uint64_t fullPixels =
            (uint64_t)ceil(600.0 * scale) * (uint64_t)ceil(300.0 * scale);
        const LPARAM blankPoint = MAKELPARAM(
            (int)std::lround(30.0f * scale), (int)std::lround(100.0f * scale));
        const Rect cr = hoverButton->GetArrangedRect();
        const LPARAM contentPoint = MAKELPARAM(
            (int)std::lround((cr.x + cr.width * 0.5f) * scale),
            (int)std::lround((cr.y + cr.height * 0.5f) * scale));

        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, blankPoint);
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.fallbackAreaRatio == 0);
        CHECK(ps.pixelsComposed == 0);
        CHECK(ps.framesSkippedNoDamage == 1);

        // ScrollViewer -> content: only the content hover may be dirty.
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, contentPoint);
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.fallbackAreaRatio == 0);
        CHECK(ps.framesPartialAccepted == 1);
        CHECK(ps.pixelsComposed < fullPixels / 4ull);

        // content -> ScrollViewer blank margin: leaving the content stays local;
        // entering the transparent viewport itself must not schedule a new full
        // damage region.
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, blankPoint);
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.fallbackAreaRatio == 0);
        CHECK(ps.framesPartialAccepted == 1);
        CHECK(ps.pixelsComposed < fullPixels / 4ull);
    }
    {
        // Moving onto a normal small control must not invalidate a full window.
        Window w;
        CHECK(w.Create(400, 240, L"present-button-hover-bounded"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto button = std::make_shared<Button>(L"hover me");
        button->SetWidth(96.0f);
        button->SetHeight(34.0f);
        button->SetHorizontalStretchWeight(0.0f);
        root->AddChild(button);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        button->RefreshChildren();
        const Rect br = button->GetArrangedRect();
        const float scale = w.GetDpiScale() / 96.0f;
        const LPARAM point = MAKELPARAM(
            lround((br.x + br.width * 0.5f) * scale),
            lround((br.y + br.height * 0.5f) * scale));
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, point);
        w.RenderNowSync();
        const auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAreaRatio == 0);

        // Finish the hover-in animation. Containers aggregate
        // HasActiveAnimation() from children; the final cleanup frame must not
        // put the full-window root into pendingRepaint_.
        w.ResetPresentDamageStats();
        bool hoverInFull = false;
        for (int i = 0; i < 30; ++i) {
            Sleep(6);
            w.RenderNowSync();
            hoverInFull |= w.GetPresentDamageStats().framesFull != 0;
        }
        CHECK(!hoverInFull);

        // The hover-out animation has the same terminal-frame contract.
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSELEAVE, 0, 0);
        bool hoverOutFull = false;
        for (int i = 0; i < 30; ++i) {
            Sleep(6);
            w.RenderNowSync();
            hoverOutFull |= w.GetPresentDamageStats().framesFull != 0;
        }
        CHECK(!hoverOutFull);
    }
    {
        // DrawOverlay is range-aware. A bounded subscriber updates only its
        // declared rectangle; omitting the declaration and legacy two-argument
        // callbacks deliberately keep the full-window safety fallback.
        Window w;
        CHECK(w.Create(520, 300, L"present-overlay-range"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto label = std::make_shared<Label>(L"overlay base");
        label->SetWidth(120.0f);
        label->SetHeight(28.0f);
        root->AddChild(label);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();

        Window* overlayWindow = &w;
        struct OverlayOwner : ConnectionOwner {
            int planning = 0, drawing = 0;
            void OnOverlay(Window*, ID2D1RenderTarget* rt, OverlayDrawScope& scope) {
                scope.DeclareNoDamage();
                if (rt) ++drawing; else ++planning;
            }
        };
        OverlayOwner owner;
        Connection owned = Connect(&owner, UIZSignals::DrawOverlay, &OverlayOwner::OnOverlay);
        w.RenderNowSync();
        CHECK(owner.planning >= 1);
        owned.disconnect();

        int planningCalls = 0, drawingCalls = 0;
        Connection bounded = UIZSignals::DrawOverlay.connect(
            [overlayWindow, &planningCalls, &drawingCalls](
                Window* win, ID2D1RenderTarget* rt, OverlayDrawScope& scope) {
                if (win != overlayWindow) { scope.DeclareNoDamage(); return; }
                scope.DeclareDamage(Rect(40.0f, 50.0f, 72.0f, 24.0f));
                if (rt) ++drawingCalls;
                else ++planningCalls;
            });
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        const double scale = w.GetDpiScale() / 96.0;
        const uint64_t fullPixels =
            (uint64_t)ceil(520.0 * scale) * (uint64_t)ceil(300.0 * scale);
        CHECK(planningCalls >= 1);
        CHECK(drawingCalls >= 1);
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackOverlay == 0);
        CHECK(ps.pixelsComposed < fullPixels / 4ull);
        bounded.disconnect();

        // With the last bounded range gone, one partial clear removes its
        // pixels; a second unchanged frame can be skipped.
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesSkippedNoDamage >= 1);

        Connection undeclared = UIZSignals::DrawOverlay.connect(
            [overlayWindow](Window* win, ID2D1RenderTarget*,
                            OverlayDrawScope& scope) {
                if (win != overlayWindow) scope.DeclareNoDamage();
                // Intentionally omit any declaration for overlayWindow.
            });
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull >= 1);
        CHECK(ps.fallbackOverlay >= 1);
        undeclared.disconnect();
        w.RenderNowSync();   // erase the legacy/undeclared unknown region

        Connection legacy = UIZSignals::DrawOverlay.connect(
            [overlayWindow](Window* win, ID2D1RenderTarget*) {
                (void)win;
            });
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull >= 1);
        CHECK(ps.fallbackOverlay >= 1);
        legacy.disconnect();
    }
    {
        // Tooltip fade-in/out has deterministic geometry and must use partial
        // presentation rather than disqualifying every frame.
        Window w;
        CHECK(w.Create(520, 300, L"present-tooltip-partial"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto target = std::make_shared<Label>(L"tooltip target");
        target->SetWidth(120.0f);
        target->SetHeight(30.0f);
        target->SetMargin(Thickness(80.0f, 90.0f, 0.0f, 0.0f));
        target->SetToolTip(L"bounded tooltip text");
        root->AddChild(target);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.Show();
        w.RenderNowSync();
        PumpFor(30);
        const Rect tr = target->GetArrangedRect();
        const float scale = w.GetDpiScale() / 96.0f;
        const LPARAM inside = MAKELPARAM(
            lround((tr.x + tr.width * 0.5f) * scale),
            lround((tr.y + tr.height * 0.5f) * scale));
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, inside);
        // Drive the production timer path deterministically instead of
        // depending on how many wall-clock timer ticks land inside PumpFor.
        Sleep(520);
        bool tooltipAnyFull = false;
        bool tooltipAnyNoDamage = false;
        int tooltipPartialFrames = 0;
        uint64_t tooltipMaxPixels = 0;
        for (int i = 0; i < 10; ++i) {
            w.ResetPresentDamageStats();
            SendMessageW(w.GetHwnd(), WM_TIMER, 1, 0);
            w.RenderNowSync();
            const auto step = w.GetPresentDamageStats();
            tooltipAnyFull |= step.framesFull != 0;
            tooltipAnyNoDamage |= step.fallbackNoDamage != 0;
            if (step.framesPartialAccepted)
                ++tooltipPartialFrames;
            tooltipMaxPixels = max(tooltipMaxPixels, step.pixelsComposed);
        }
        const uint64_t fullPixels =
            (uint64_t)ceil(520.0 * scale) * (uint64_t)ceil(300.0 * scale);
        CHECK(!tooltipAnyFull);
        CHECK(tooltipPartialFrames >= 2);
        CHECK(!tooltipAnyNoDamage);
        CHECK(tooltipMaxPixels < fullPixels / 2ull);

        const LPARAM outside = MAKELPARAM(
            lround(510.0f * scale), lround(290.0f * scale));
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, outside);
        SendMessageW(w.GetHwnd(), WM_TIMER, 1, 0);
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
    }
    {
        // Theme application is one full-frame transaction. Per-element setters
        // must not queue a wake of extra full frames afterwards.
        const Theme savedTheme = ThemeManager::AppTheme();
        Window w;
        CHECK(w.Create(560, 320, L"present-theme-single-full"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(std::make_shared<Label>(L"themed label"));
        auto button = std::make_shared<Button>(L"themed button");
        root->AddChild(button);
        auto input = std::make_shared<TextBox>();
        input->SetWidth(180.0f);
        input->SetHeight(34.0f);
        root->AddChild(input);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        ThemeManager::SetDarkAppTheme();
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull >= 1);
        CHECK(ps.fallbackTheme >= 1);
        w.ResetPresentDamageStats();
        for (int i = 0; i < 6; ++i) {
            w.RenderNowSync();
        }
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.fallbackTheme == 0);
        ThemeManager::SetAppTheme(savedTheme);
    }
    {
        // A full-viewport ListView used to invalidate its whole element on row
        // hover, immediately tripping the 60% area fallback. The row-only hint
        // keeps both row transitions partial.
        Window w;
        CHECK(w.Create(720, 440, L"present-list-row-hover"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto list = std::make_shared<ListView>();
        list->SetItemHeight(32.0f);
        list->SetFillWidth(true);
        list->SetFillHeight(true);
        for (int i = 0; i < 12; ++i)
            list->AddItem(L"row hover " + std::to_wstring(i));
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(list);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        const Rect lr = list->GetArrangedRect();
        const float scale = w.GetDpiScale() / 96.0f;
        auto pointAt = [&](float y) {
            return MAKELPARAM(lround((lr.x + 90.0f) * scale),
                              lround(y * scale));
        };
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, pointAt(lr.y + 16.0f));
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        const uint64_t fullPixels =
            (uint64_t)ceil(720.0 * scale) * (uint64_t)ceil(440.0 * scale);
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAreaRatio == 0);
        CHECK(ps.pixelsComposed < fullPixels / 5ull);
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, pointAt(lr.y + 48.0f));
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.pixelsComposed < fullPixels / 5ull);
    }
    {
        // Table/Tree share the same precise row/cell damage path. Their
        // viewports occupy most of this window, so a regressed whole-element
        // hint would be caught by the area-ratio fallback.
        Window w;
        CHECK(w.Create(720, 440, L"present-data-row-hover"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto table = std::make_shared<TableView>();
        table->SetCellLabelProvider(8, 3, [](int row, int col, Label& label) {
            label.SetTextFast(L"r" + std::to_wstring(row) + L"c" + std::to_wstring(col));
        });
        table->SetColumnWidth(0, 180.0f);
        table->SetColumnWidth(1, 180.0f);
        table->SetColumnWidth(2, 180.0f);
        table->SetRowHeight(34.0f);
        table->SetFillWidth(true);
        table->SetFillHeight(true);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(table);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        const Rect ar = table->GetArrangedRect();
        const float scale = w.GetDpiScale() / 96.0f;
        const LPARAM cellPoint = MAKELPARAM(
            lround((ar.x + 70.0f) * scale),
            lround((ar.y + TableView::DefaultHeaderHeight + 16.0f) * scale));
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, cellPoint);
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAreaRatio == 0);
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(
            lround((ar.x + 250.0f) * scale),
            lround((ar.y + TableView::DefaultHeaderHeight + 50.0f) * scale)));
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
    }
    {
        // Expanded ComboBox is an overlay subscriber, not a full-window gate.
        Window w;
        CHECK(w.Create(720, 460, L"present-combobox-overlay"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto combo = std::make_shared<ComboBox>();
        combo->SetWidth(220.0f);
        combo->SetHeight(36.0f);
        combo->SetHorizontalStretchWeight(0.0f);
        for (int i = 0; i < 7; ++i)
            combo->AddItem(L"dropdown item " + std::to_wstring(i));
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(combo);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        combo->Expand();
        bool sawPartial = false;
        for (int i = 0; i < 8; ++i) {
            Sleep(8);
            w.ResetPresentDamageStats();
            w.RenderNowSync();
            const auto ps = w.GetPresentDamageStats();
            CHECK(ps.framesFull == 0);
            CHECK(ps.fallbackOverlay == 0);
            sawPartial |= ps.framesPartialAccepted >= 1;
        }
        CHECK(sawPartial);
        combo->Collapse();
        for (int i = 0; i < 14; ++i) {
            Sleep(8);
            w.ResetPresentDamageStats();
            w.RenderNowSync();
            const auto ps = w.GetPresentDamageStats();
            CHECK(ps.framesFull == 0);
            CHECK(ps.fallbackOverlay == 0);
        }
    }
    {
        // TreeView uses the same row-local hover range as List/Table.
        Window w;
        CHECK(w.Create(720, 440, L"present-tree-row-hover"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto tree = std::make_shared<TreeView>();
        tree->SetColumnCount(2);
        for (int i = 0; i < 8; ++i)
            tree->AddRoot(std::vector<std::wstring>{
                L"tree row " + std::to_wstring(i), L"value" });
        tree->SetFillWidth(true);
        tree->SetFillHeight(true);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(tree);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        const Rect ar = tree->GetArrangedRect();
        const float scale = w.GetDpiScale() / 96.0f;
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(
            lround((ar.x + 120.0f) * scale),
            lround((ar.y + TreeView::DefaultHeaderHeight + 18.0f) * scale)));
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAreaRatio == 0);
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(
            lround((ar.x + 120.0f) * scale),
            lround((ar.y + TreeView::DefaultHeaderHeight + 52.0f) * scale)));
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
    }
    {
        // TabView hover belongs to the tab strip/row, not the whole tab host.
        Window w;
        CHECK(w.Create(760, 460, L"present-tab-hover"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto tabs = std::make_shared<TabView>();
        for (int i = 0; i < 5; ++i)
            tabs->AddTab(L"tab " + std::to_wstring(i), nullptr, true);
        tabs->SetFillWidth(true);
        tabs->SetFillHeight(true);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(tabs);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        const Rect ar = tabs->GetArrangedRect();
        const float scale = w.GetDpiScale() / 96.0f;
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(
            lround((ar.x + 30.0f) * scale), lround((ar.y + 15.0f) * scale)));
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        const uint64_t fullPixels =
            (uint64_t)ceil(760.0 * scale) * (uint64_t)ceil(460.0 * scale);
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.pixelsComposed < fullPixels / 8ull);
    }
    {
        // SplitView splitter hover must stay inside the splitter handle even
        // though both panes cover the complete window.
        Window w;
        CHECK(w.Create(720, 440, L"present-splitter-hover"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto split = std::make_shared<SplitView>();
        split->SetFirst(std::make_shared<Label>(L"left pane"));
        split->SetSecond(std::make_shared<Label>(L"right pane"));
        split->SetSplitRatio(0.5f);
        split->SetFillWidth(true);
        split->SetFillHeight(true);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(split);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        const Rect ar = split->GetArrangedRect();
        const float scale = w.GetDpiScale() / 96.0f;
        const float splitterX = ar.x + (ar.width - split->GetSplitterWidth()) * 0.5f +
            split->GetSplitterWidth() * 0.5f;
        w.ResetPresentDamageStats();
        SendMessageW(w.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(
            lround(splitterX * scale),
            lround((ar.y + ar.height * 0.5f) * scale)));
        w.RenderNowSync();
        const auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.fallbackAreaRatio == 0);
    }
    {
        // Shadow/bleed belong to an element's real self-painted bounds even
        // when caching is disabled. A label change must clear and repaint the
        // complete shadow extent, not only its arranged rectangle.
        Window w;
        CHECK(w.Create(600, 300, L"present-damage-uncached-shadow"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<RowBox>();
        auto label = std::make_shared<Label>(L"uncached shadow probe");
        label->SetWidth(80.0f);
        label->SetHeight(40.0f);
        label->SetHorizontalStretchWeight(0.0f);
        label->SetMargin(Thickness(100.0f, 80.0f, 0.0f, 0.0f));
        label->SetUseCache(false);
        label->SetShadow(true);
        label->SetShadowBlur(10.0f);
        label->SetShadowOffset(20.0f, 20.0f);
        root->AddChild(label);
        root->SetFillWidth(true);
        root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        w.ResetPresentDamageStats();
        label->SetTextColor(Color::FromArgb(255, 180, 50, 70));
        w.RenderNowSync();
        const auto ps = w.GetPresentDamageStats();
        const double scale = w.GetDpiScale() / 96.0;
        const uint64_t paddedLabelPixels = (uint64_t)(8000.0 * scale * scale);
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.pixelsComposed > paddedLabelPixels);
    }
    {
        // A custom RenderContent() that bypasses the base element tree cannot
        // be covered by PaintPlan. The first full frame detects it and all
        // later scheduled frames remain full until the contract changes.
        CustomRenderBypassWindow w;
        CHECK(w.Create(360, 200, L"present-custom-render-bypass"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        w.RenderNowSync();
        CHECK(w.drawCalls >= 1);
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        const auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull >= 1);
        CHECK(ps.framesPartialAccepted == 0);
        CHECK(ps.fallbackCustomRender >= 1);
        CHECK(ps.pixelsComposed > 0);
    }
    {
        // A custom override that still delegates to the base tree can report
        // its additional direct-paint region in client DIPs for a safe partial
        // update without forcing the whole window.
        CustomRenderBaseWindow w;
        CHECK(w.Create(360, 200, L"present-custom-external-damage"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(std::make_shared<Label>(L"base tree under custom paint"));
        w.SetRootLayout(root);
        w.RenderNowSync();
        w.ResetPresentDamageStats();
        w.RequestPresentDamage(Rect(30.0f, 40.0f, 50.0f, 30.0f));
        w.RenderNowSync();
        const auto ps = w.GetPresentDamageStats();
        const double scale = w.GetDpiScale() / 96.0;
        const uint64_t expectedPixels = (uint64_t)(1500.0 * scale * scale);
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted >= 1);
        CHECK(ps.pixelsComposed >= expectedPixels);
        CHECK(ps.fallbackCustomRender == 0);
    }
    {
        // Multi-rectangle planner: overlap coalescing, clipping, final-cost
        // merging (including cascaded absorption), coverage and bounded work.
        auto overlapPlan = detail::PlanPhysicalDirtyRects(
            { RECT{ 0, 0, 20, 20 }, RECT{ 10, 10, 30, 30 },
              RECT{ 45, 90, 60, 110 }, RECT{ -5, -5, 0, 4 } },
            50, 100, 4);
        CHECK(overlapPlan.size() == 2);
        uint64_t overlapArea = 0;
        for (const RECT& r : overlapPlan) overlapArea += detail::PhysicalDirtyRectArea(r);
        CHECK(overlapArea == 950);

        // If A+B would absorb the thin C, its real final cost is much larger
        // than merging B+D. The planner must compare final covered area rather
        // than only the immediate bounding box of each candidate pair.
        auto cascadePlan = detail::PlanPhysicalDirtyRects(
            { RECT{ 0, 0, 10, 10 }, RECT{ 13, 0, 23, 10 },
              RECT{ 10, 9, 13, 100 }, RECT{ 40, 0, 50, 10 } },
            50, 100, 3);
        CHECK(cascadePlan.size() == 3);
        uint64_t cascadeArea = 0;
        for (const RECT& r : cascadePlan) cascadeArea += detail::PhysicalDirtyRectArea(r);
        CHECK(cascadeArea == 743);
        bool pairwiseDisjoint = true;
        for (size_t i = 0; i < cascadePlan.size(); ++i)
            for (size_t j = i + 1; j < cascadePlan.size(); ++j)
                pairwiseDisjoint &= !detail::PhysicalDirtyRectsOverlap(
                    cascadePlan[i], cascadePlan[j]);
        CHECK(pairwiseDisjoint);

        std::vector<RECT> manySeeds;
        manySeeds.reserve(800);
        for (int i = 0; i < 800; ++i) manySeeds.push_back(RECT{ i, 0, i + 1, 1 });
        const auto planStart = std::chrono::steady_clock::now();
        auto boundedPlan = detail::PlanPhysicalDirtyRects(manySeeds, 1000, 200, 4);
        const double planMs = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - planStart).count();
        CHECK(boundedPlan.size() == 1);
        CHECK(boundedPlan[0].left == 0 && boundedPlan[0].right == 800);
        CHECK(planMs < 250.0);
    }
    {
        // Two distant controls changing in one frame must be submitted as two
        // real dirty rects. The base RenderContent override also proves the
        // multi-rect masked replay happens once per frame.
        CustomRenderBaseWindow w;
        CHECK(w.Create(400, 200, L"present-damage-multi-rects"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        p.maxDirtyRects = 4;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<RowBox>();
        auto left = std::make_shared<Label>(L"left");
        left->SetWidth(48.0f); left->SetHeight(28.0f); left->SetHorizontalStretchWeight(0.0f);
        auto gap = std::make_shared<Label>(L"");
        gap->SetWidth(200.0f); gap->SetHeight(28.0f); gap->SetHorizontalStretchWeight(0.0f);
        auto right = std::make_shared<Label>(L"right");
        right->SetWidth(48.0f); right->SetHeight(28.0f); right->SetHorizontalStretchWeight(0.0f);
        root->AddChild(left); root->AddChild(gap); root->AddChild(right);
        root->SetFillWidth(true); root->SetFillHeight(true);
        w.SetRootLayout(root);
        w.RenderNowSync();
        const double scale = w.GetDpiScale() / 96.0;
        const uint64_t fullPixels = (uint64_t)ceil(400.0 * scale) * (uint64_t)ceil(200.0 * scale);

        int overlayPlanning = 0, overlayDrawing = 0;
        Window* overlayWindow = &w;
        Connection noDamageOverlay = UIZSignals::DrawOverlay.connect(
            [&](Window* win, ID2D1RenderTarget* rt, OverlayDrawScope& scope) {
                if (win != overlayWindow) { scope.DeclareNoDamage(); return; }
                scope.DeclareNoDamage();
                if (rt) ++overlayDrawing; else ++overlayPlanning;
            });
        const int drawsBefore = w.drawCalls;
        w.ResetPresentDamageStats();
        left->SetTextColor(Color::FromArgb(255, 210, 50, 50));
        right->SetTextColor(Color::FromArgb(255, 40, 110, 220));
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted == 1);
        CHECK(ps.dirtyRectsPredicted == 2);
        CHECK(ps.dirtyRectsSubmitted == 2);
        CHECK(ps.pixelsComposed > 0 && ps.pixelsComposed < fullPixels / 2ull);
        CHECK(ps.pixelsDeclaredDirty == ps.pixelsComposed);
        CHECK(ps.fallbackAreaRatio == 0);
        CHECK(w.drawCalls == drawsBefore + 1);
        CHECK(overlayPlanning == 1 && overlayDrawing == 1);
        const uint64_t twoIslandPixels = ps.pixelsComposed;

        // Three more successful partial frames with different pixel lists
        // must accumulate submitted counts and declared/composed areas.
        w.ResetPresentDamageStats();
        for (int i = 0; i < 3; ++i) {
            left->SetTextColor(Color::FromArgb(255, 80 + i * 40, 50, 50));
            right->SetTextColor(Color::FromArgb(255, 40, 140 + i * 30, 220));
            w.RenderNowSync();
        }
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesPartialAccepted == 3);
        CHECK(ps.dirtyRectsPredicted == 6);
        CHECK(ps.dirtyRectsSubmitted == 6);
        CHECK(ps.pixelsDeclaredDirty == ps.pixelsComposed && ps.pixelsComposed > 0);

        // Measure the two-island coverage and the maxDirtyRects=1 bounding box
        // with the ratio disabled, then choose a threshold strictly between
        // them. The same threshold must fall back for the padded merged box and
        // stay partial when two real islands are allowed.
        RECT measuredClient{};
        GetClientRect(w.GetHwnd(), &measuredClient);
        const uint64_t clientPixelArea = (uint64_t)max(0L, measuredClient.right - measuredClient.left) *
            (uint64_t)max(0L, measuredClient.bottom - measuredClient.top);
        p.maxDirtyRects = 1;
        p.fullRepaintAreaRatio = 0.0f;
        w.SetPresentDamagePolicy(p);
        w.ResetPresentDamageStats();
        left->SetTextColor(Color::FromArgb(255, 170, 70, 50));
        right->SetTextColor(Color::FromArgb(255, 60, 160, 210));
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0 && ps.framesPartialAccepted == 1);
        CHECK(ps.dirtyRectsPredicted == 1 && ps.dirtyRectsSubmitted == 1);
        const uint64_t mergedBoxPixels = ps.pixelsComposed;
        CHECK(mergedBoxPixels > twoIslandPixels);
        const float thresholdBetween = (float)(
            (((double)twoIslandPixels / (double)clientPixelArea) +
             ((double)mergedBoxPixels / (double)clientPixelArea)) * 0.5);

        p.maxDirtyRects = 1;
        p.fullRepaintAreaRatio = thresholdBetween;
        w.SetPresentDamagePolicy(p);
        w.ResetPresentDamageStats();
        left->SetTextColor(Color::FromArgb(255, 190, 80, 40));
        right->SetTextColor(Color::FromArgb(255, 40, 180, 150));
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 1 && ps.framesPartialAccepted == 0);
        CHECK(ps.fallbackAreaRatio == 1);
        CHECK(ps.dirtyRectsPredicted == 1);

        p.maxDirtyRects = 2;
        p.fullRepaintAreaRatio = thresholdBetween;
        w.SetPresentDamagePolicy(p);
        w.ResetPresentDamageStats();
        left->SetTextColor(Color::FromArgb(255, 60, 190, 80));
        right->SetTextColor(Color::FromArgb(255, 190, 80, 190));
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted == 1);
        CHECK(ps.dirtyRectsPredicted == 2 && ps.dirtyRectsSubmitted == 2);
        CHECK(ps.fallbackAreaRatio == 0);
        CHECK(ps.pixelsComposed < mergedBoxPixels);
        noDamageOverlay.disconnect();
    }
    {
        // Multiple bounded hints on one element stay separate; a wider whole-
        // element request made first must dominate a later small hint.
        Window w;
        CHECK(w.Create(360, 200, L"present-damage-local-priority"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        p.maxDirtyRects = 4;
        p.fullRepaintAreaRatio = 0.0f;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto body = std::make_shared<Label>(L"large locally damaged surface");
        body->SetWidth(300.0f); body->SetHeight(120.0f); body->SetUseCache(false);
        root->AddChild(body);
        w.SetRootLayout(root);
        w.RenderNowSync();
        w.ResetPresentDamageStats();
        body->RequestRepaint(Rect(12.0f, 10.0f, 20.0f, 18.0f));
        body->RequestRepaint(Rect(220.0f, 80.0f, 28.0f, 22.0f));
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesPartialAccepted == 1);
        CHECK(ps.dirtyRectsPredicted == 2 && ps.dirtyRectsSubmitted == 2);

        w.ResetPresentDamageStats();
        body->RequestRepaint();
        body->RequestRepaint(Rect(12.0f, 10.0f, 20.0f, 18.0f));
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        const double scale = w.GetDpiScale() / 96.0;
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted == 1);
        CHECK(ps.dirtyRectsPredicted == 1 && ps.dirtyRectsSubmitted == 1);
        CHECK(ps.pixelsComposed > (uint64_t)(10000.0 * scale * scale));
    }
    {
        // RequestPresentDamage keeps separate caller ranges, and an Overlay
        // declaring several ranges is planned once and painted exactly once.
        CustomRenderBaseWindow w;
        CHECK(w.Create(420, 220, L"present-damage-external-and-overlay"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        p.maxDirtyRects = 4;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(std::make_shared<Label>(L"static base"));
        w.SetRootLayout(root);
        w.RenderNowSync();
        int drawsBefore = w.drawCalls;
        w.ResetPresentDamageStats();
        w.RequestPresentDamage(Rect(24.0f, 30.0f, 20.0f, 20.0f));
        w.RequestPresentDamage(Rect(320.0f, 140.0f, 30.0f, 24.0f));
        w.RenderNowSync();
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesPartialAccepted == 1);
        CHECK(ps.dirtyRectsPredicted == 2 && ps.dirtyRectsSubmitted == 2);
        CHECK(w.drawCalls == drawsBefore + 1);

        Window* overlayWindow = &w;
        int planning = 0, drawing = 0;
        Connection multiOverlay = UIZSignals::DrawOverlay.connect(
            [&](Window* win, ID2D1RenderTarget* rt, OverlayDrawScope& scope) {
                if (win != overlayWindow) { scope.DeclareNoDamage(); return; }
                scope.DeclareDamage(Rect(48.0f, 80.0f, 24.0f, 18.0f));
                scope.DeclareDamage(Rect(330.0f, 50.0f, 40.0f, 24.0f));
                if (rt) ++drawing; else ++planning;
            });
        drawsBefore = w.drawCalls;
        w.ResetPresentDamageStats();
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(planning == 1 && drawing == 1);
        CHECK(ps.framesFull == 0 && ps.framesPartialAccepted == 1);
        CHECK(ps.dirtyRectsPredicted == 2 && ps.dirtyRectsSubmitted == 2);
        CHECK(w.drawCalls == drawsBefore + 1);
        multiOverlay.disconnect();

        w.ResetPresentDamageStats();
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0 && ps.framesPartialAccepted == 1);
        CHECK(ps.dirtyRectsSubmitted == 2);
    }
    {
        // When an unbounded legacy overlay leaves while a bounded one remains,
        // erase the unknown pixels with one full frame, then resume partial.
        Window w;
        CHECK(w.Create(420, 220, L"present-overlay-unbounded-unsubscribe"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(std::make_shared<Label>(L"overlay erase base"));
        w.SetRootLayout(root);
        w.RenderNowSync();
        Window* overlayWindow = &w;
        int boundedDraws = 0;
        Connection legacy = UIZSignals::DrawOverlay.connect(
            [overlayWindow](Window* win, ID2D1RenderTarget* rt) {
                if (win == overlayWindow && rt) { /* unknown destination writes */ }
            });
        Connection bounded = UIZSignals::DrawOverlay.connect(
            [&](Window* win, ID2D1RenderTarget* rt, OverlayDrawScope& scope) {
                if (win != overlayWindow) { scope.DeclareNoDamage(); return; }
                scope.DeclareDamage(Rect(40.0f, 50.0f, 72.0f, 24.0f));
                if (rt) ++boundedDraws;
            });
        w.RenderNowSync();   // unbounded subscriber present
        legacy.disconnect();
        w.ResetPresentDamageStats();
        w.RenderNowSync();   // must erase unknown output even though bounded remains
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull >= 1);
        CHECK(ps.fallbackOverlay >= 1);
        CHECK(ps.framesPartialAccepted == 0);

        w.ResetPresentDamageStats();
        w.RenderNowSync();   // bounded overlay is usable again
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted == 1);
        CHECK(ps.dirtyRectsSubmitted == 1);
        CHECK(ps.fallbackOverlay == 0);
        CHECK(boundedDraws >= 3);
        bounded.disconnect();
        w.RenderNowSync();
    }
    {
        // ResizeBuffers creates a new surface with no trusted baseline. The
        // first accepted frame after resize is full; later small edits resume
        // partial presentation against that new baseline.
        Window w;
        CHECK(w.Create(360, 200, L"present-baseline-after-resize"));
        w.SetBackdrop(Backdrop::None);
        Window::PresentDamagePolicy p;
        p.mode = Window::PresentDamageMode::PartialWhenSafe;
        w.SetPresentDamagePolicy(p);
        auto root = std::make_shared<ColumnBox>();
        auto label = std::make_shared<Label>(L"resize baseline");
        label->SetWidth(90.0f); label->SetHeight(26.0f); label->SetUseCache(false);
        root->AddChild(label);
        w.SetRootLayout(root);
        w.RenderNowSync();
        RECT before{};
        RECT outerBefore{};
        GetClientRect(w.GetHwnd(), &before);
        GetWindowRect(w.GetHwnd(), &outerBefore);
        const float dpiScale = w.GetDpiScale() / 96.0f;
        const int grownWidth = (outerBefore.right - outerBefore.left) +
            (int)std::lround(160.0f * dpiScale);
        const int grownHeight = (outerBefore.bottom - outerBefore.top) +
            (int)std::lround(120.0f * dpiScale);
        w.ResetPresentDamageStats();
        SetWindowPos(w.GetHwnd(), nullptr, 0, 0, grownWidth, grownHeight,
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        w.RenderNowSync();
        RECT after{};
        GetClientRect(w.GetHwnd(), &after);
        CHECK(after.right - after.left > before.right - before.left);
        auto ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull >= 1);
        CHECK(ps.framesPartialAccepted == 0);
        w.ResetPresentDamageStats();
        label->SetTextColor(Color::FromArgb(255, 190, 60, 80));
        w.RenderNowSync();
        ps = w.GetPresentDamageStats();
        CHECK(ps.framesFull == 0);
        CHECK(ps.framesPartialAccepted == 1);
        CHECK(ps.dirtyRectsSubmitted == 1);
    }
    SetDebugEnabled(oldDebug);
}

static void test_clip_aware_animation() {
    std::printf("Animation tick: offscreen perpetual controls pause and reuse D2D resources\n");
    const bool oldDebug = IsDebugEnabled();
    SetDebugEnabled(true);
    {
        Window w;
        CHECK(w.Create(360, 220, L"visible-ring-resource-reuse"));
        auto root = std::make_shared<ColumnBox>();
        auto ring = std::make_shared<ProgressRing>(40.0f);
        ring->SetIndeterminate(true);
        ring->SetAnimationSpeed(0.1f);
        root->AddChild(ring);
        w.SetRootLayout(root);
        w.RenderNowSync();
        CHECK(ring->DebugArcGeometryCreations() == 1);
        CHECK(w.DebugStats().activeAnims > 0);
        for (int i = 0; i < 8; ++i) {
            Sleep(2);
            w.RenderNowSync();
        }
        CHECK(ring->DebugArcGeometryCreations() == 1);
        CHECK(ring->DebugIndeterminateT() > 0.0f);
    }
    {
        Window w;
        CHECK(w.Create(480, 300, L"offscreen-perpetual-animation"));
        auto viewer = std::make_shared<ScrollViewer>();
        viewer->SetVerticalScrollBarVisibility(ScrollViewer::ScrollBarVisibility::Always);
        viewer->SetVerticalStretchWeight(1.0f);
        auto content = std::make_shared<ColumnBox>();
        for (int i = 0; i < 100; ++i) {
            auto label = std::make_shared<Label>(L"filler " + std::to_wstring(i));
            label->SetHeight(36.0f);
            content->AddChild(label);
        }
        auto ring = std::make_shared<ProgressRing>(40.0f);
        ring->SetIndeterminate(true);
        ring->SetAnimationSpeed(0.1f);
        auto skeleton = std::make_shared<Skeleton>();
        CHECK(!skeleton->UseCache());
        const Color skeletonInitial = skeleton->GetBackgroundColor();
        content->AddChild(ring);
        content->AddChild(skeleton);
        for (int i = 0; i < 40; ++i) {
            auto label = std::make_shared<Label>(L"tail " + std::to_wstring(i));
            label->SetHeight(36.0f);
            content->AddChild(label);
        }
        viewer->SetContent(content);
        auto root = std::make_shared<ColumnBox>();
        root->AddChild(viewer);
        w.SetRootLayout(root);
        w.RenderNowSync();
        CHECK(ring->DebugIndeterminateT() == 0.0f);
        CHECK(ring->DebugArcGeometryCreations() == 0);
        CHECK(w.DebugStats().activeAnims == 0);
        CHECK(skeleton->GetBackgroundColor().a == skeletonInitial.a);

        Sleep(120);
        w.RenderNowSync();
        CHECK(ring->DebugIndeterminateT() == 0.0f);   // paused, not wall-clock catch-up
        CHECK(w.DebugStats().activeAnims == 0);
        CHECK(skeleton->GetBackgroundColor().a == skeletonInitial.a);

        const float ringOffset = max(0.0f, ring->GetArrangedRect().y - 80.0f);
        viewer->ScrollTo(0.0f, ringOffset, false);
        Sleep(10);
        w.RenderNowSync();
        CHECK(ring->DebugIndeterminateT() > 0.0f);
        CHECK(ring->DebugIndeterminateT() < 0.03f);   // clamped resume step, no jump
        CHECK(ring->DebugArcGeometryCreations() == 1);
        CHECK(w.DebugStats().activeAnims > 0);
        for (int i = 0; i < 10; ++i) {
            Sleep(8);
            w.RenderNowSync();
        }
        CHECK(skeleton->GetBackgroundColor().a != skeletonInitial.a);
        CHECK(skeleton->DebugCacheBytes() == 0);      // dedicated direct path, never a Label cache
        CHECK(ring->DebugArcGeometryCreations() == 1);
    }
    SetDebugEnabled(oldDebug);
}

static void test_mica_process_cache_reuse() {
    std::printf("Mica: process-level wallpaper surface is shared across windows\n");
    const Window::BackgroundParams oldMica = Window::MicaParams;
    {
        Window first, second;
        CHECK(first.Create(320, 220, L"mica-cache-one"));
        CHECK(second.Create(320, 220, L"mica-cache-two"));
        const Window::BackdropCacheStats before = Window::GetBackdropCacheStats();
        first.SetBackdrop(Backdrop::Mica);
        const Window::BackdropCacheStats afterFirst = Window::GetBackdropCacheStats();
        if (afterFirst.micaBuilds == before.micaBuilds) {
            std::printf("  system wallpaper/Composition unavailable; cache build skipped\n");
        }
        else {
            CHECK(afterFirst.micaBuilds == before.micaBuilds + 1);
            second.SetBackdrop(Backdrop::Mica);
            const Window::BackdropCacheStats afterSecond = Window::GetBackdropCacheStats();
            CHECK(afterSecond.micaBuilds == afterFirst.micaBuilds);
            CHECK(afterSecond.micaReuses == afterFirst.micaReuses + 1);

            // Switching one window away and back reuses the process cache.
            second.SetBackdrop(Backdrop::None);
            second.SetBackdrop(Backdrop::Mica);
            const Window::BackdropCacheStats afterSwitch = Window::GetBackdropCacheStats();
            CHECK(afterSwitch.micaBuilds == afterSecond.micaBuilds);
            CHECK(afterSwitch.micaReuses == afterSecond.micaReuses + 1);

            // A real parameter change invalidates once; the other window reuses the rebuilt surface.
            Window::BackgroundParams changed = oldMica;
            changed.blurAmount = max(1.0f, oldMica.blurAmount * 0.85f);
            Window::SetBackgroundParams(Backdrop::Mica, changed);
            const Window::BackdropCacheStats afterChange = Window::GetBackdropCacheStats();
            CHECK(afterChange.micaBuilds == afterSwitch.micaBuilds + 1);
            CHECK(afterChange.micaInvalidations == afterSwitch.micaInvalidations + 1);
            CHECK(afterChange.micaReuses == afterSwitch.micaReuses + 1);
        }
    }
    Window::MicaParams = oldMica;
}

static void test_window_animation_pause_api() {
    std::printf("Window animation pause: stable phase, zero active work, clamped resume\n");
    const bool oldDebug = IsDebugEnabled();
    SetDebugEnabled(true);
    Window w;
    CHECK(w.Create(320, 200, L"animation-pause-api"));
    auto root = std::make_shared<ColumnBox>();
    auto ring = std::make_shared<ProgressRing>(40.0f);
    ring->SetIndeterminate(true);
    ring->SetAnimationSpeed(0.1f);
    root->AddChild(ring);
    w.SetRootLayout(root);
    w.RenderNowSync();
    const float beforePause = ring->DebugIndeterminateT();
    CHECK(!w.AreAnimationsPaused());
    w.SetAnimationsPaused(true);
    CHECK(w.AreAnimationsPaused());
    Sleep(120);
    w.RenderNowSync();
    CHECK(ring->DebugIndeterminateT() == beforePause);
    CHECK(w.DebugStats().activeAnims == 0);
    w.SetAnimationsPaused(false);
    CHECK(!w.AreAnimationsPaused());
    Sleep(10);
    w.RenderNowSync();
    CHECK(ring->DebugIndeterminateT() > beforePause);
    CHECK(ring->DebugIndeterminateT() - beforePause < 0.0019f);  // 0.1x speed, one clamped frame, no catch-up
    SetDebugEnabled(oldDebug);
}

static void test_menu_intrinsic_sizing() {
    std::printf("MenuBar: intrinsic width is not collapsed by parent constraints\n");
    MenuBar bar;
    bar.AddMenu(L"文件(F)");
    bar.AddMenu(L"编辑(E)");
    bar.AddMenu(L"视图(V)");
    bar.AddMenu(L"主题(T)");
    bar.AddMenu(L"工具(O)");
    bar.AddMenu(L"帮助(H)");

    const Size unbounded = bar.Measure(Size(FLT_MAX, FLT_MAX));
    CHECK(unbounded.width > 240.0f);
    CHECK(unbounded.width < 600.0f);
    CHECK(std::fabs(unbounded.height - MenuBar::DefaultHeight) < 0.01f);

    // A finite but generous offer must not make the menu claim the entire
    // parent width; otherwise Row layouts either shrink it to zero or give it
    // disproportionate remaining-width allocation.
    const Size generous = bar.Measure(Size(1200.0f, FLT_MAX));
    CHECK(std::fabs(generous.width - unbounded.width) < 0.01f);

    bar.Arrange(Rect(0.0f, 0.0f, 1000.0f, unbounded.height));
    int first = -1, last = -1;
    for (int x = 0; x <= 1000; ++x) {
        if (bar.HitTest((float)x + 0.25f, unbounded.height * 0.5f) == &bar) {
            if (first < 0) first = x;
            last = x;
        }
    }
    CHECK(first == 0);
    CHECK(last >= 0);
    CHECK(std::fabs((float)(last + 1) - unbounded.width) < 1.5f);

    auto row = std::make_shared<RowBox>();
    auto barRef = std::make_shared<MenuBar>();
    barRef->AddMenu(L"文件(F)");
    barRef->AddMenu(L"编辑(E)");
    auto spacer = std::make_shared<Label>(L"spacer");
    spacer->SetWidth(180.0f);
    row->AddChild(spacer);
    row->AddChild(barRef);
    const Size rowMeasured = row->Measure(Size(800.0f, FLT_MAX));
    CHECK(rowMeasured.width > 240.0f);   // 180 spacer + menu intrinsic width

    FontSpec larger = MenuBar::DefaultFont;
    larger.size = 22.0f;
    bar.SetFont(larger);
    const Size largerWidth = bar.Measure(Size(FLT_MAX, FLT_MAX));
    CHECK(largerWidth.width > unbounded.width + 30.0f);

    auto menu = std::make_shared<Menu>();
    menu->AddItem(L"新建");
    menu->AddItem(L"打开…");
    menu->AddItem(L"保存");
    struct MenuWidthProbe final : MenuWindow {
        using MenuWindow::MenuWindow;
        int ContentWidth() const { return ContentWidthDip(); }
    };
    auto popup = std::make_unique<MenuWidthProbe>(menu, nullptr, 100, 100);
    CHECK(popup->WasCreated());
    RECT popupRect{};
    CHECK(popup->GetHwnd() && GetWindowRect(popup->GetHwnd(), &popupRect));
    DWRITE_TEXT_METRICS menuMetrics{};
    if (IDWriteFactory* factory = FontManager::Instance().GetFactory()) {
        IDWriteTextFormat* fmt = FontManager::Instance().GetFormat(Menu::DefaultFont);
        ComPtr<IDWriteTextLayout> layout;
        const std::wstring longest = L"打开…";
        if (fmt && SUCCEEDED(factory->CreateTextLayout(longest.c_str(), (UINT32)longest.size(),
                fmt, 10000.0f, 10000.0f, &layout)) && layout)
            layout->GetMetrics(&menuMetrics);
    }
    const int measuredContent = (int)ceilf(menuMetrics.width) + 40;
    CHECK(popup->ContentWidth() >= measuredContent);
    CHECK(popup->ContentWidth() > 60);   // not the old 60 DIP fallback
    // The outer window must contain the computed content regardless of the
    // runner's locale/font metrics; do not hard-code an English-width pixel
    // threshold that varies across hosted Windows images.
    CHECK(popupRect.right - popupRect.left >= popup->ContentWidth());

    auto shortcutMenu = std::make_shared<Menu>();
    shortcutMenu->AddItem(L"打开一个很长的测试菜单项目");
    shortcutMenu->items.back()->shortcut = L"F5";
    auto shortcutPopup = std::make_unique<MenuWidthProbe>(shortcutMenu, nullptr, 100, 100);
    CHECK(shortcutPopup->WasCreated());
    CHECK(shortcutPopup->ContentWidth() >= 220);
}

static void test_tableview_column_resize() {
    TableView tv;
    tv.SetColumnCount(3);
    tv.SetRowCount(2);
    tv.SetColumnWidth(0, 100.0f);
    tv.SetColumnWidth(1, 80.0f);
    tv.SetColumnWidth(2, 120.0f);
    tv.Measure(Size(400.0f, 200.0f));
    tv.Arrange(Rect(0.0f, 0.0f, 400.0f, 200.0f));
    tv.OnMouseDown(100.0f, 10.0f);
    tv.OnMouseMove(160.0f, 10.0f);
    CHECK(tv.GetColumnWidth(0) == 160.0f);
    tv.OnMouseUp(160.0f, 10.0f);
    tv.Measure(Size(400.0f, 200.0f));
    tv.Arrange(Rect(0.0f, 0.0f, 400.0f, 200.0f));
    CHECK(tv.GetColumnWidth(0) == 160.0f);
}

static void test_file_lock_dialog_layout() {
    auto makeRoot = [] {
        auto root = std::make_shared<ColumnBox>();
        root->SetMargin(Thickness(18, 16, 18, 16));
        root->SetSpacing(10.0f);
        auto path = std::make_shared<Label>(L"C:\\temp\\locked.bin");
        path->SetTextOverflow(Label::TextOverflow::Ellipsis);
        root->AddChild(path);
        auto status = std::make_shared<Label>(L"full-system handle scan: 2 processes / 3 handles / Restart Manager checked / delete probe: sharing violation");
        status->SetTextOverflow(Label::TextOverflow::Wrap);
        status->SetMaxLines(3);
        root->AddChild(status);
        auto list = std::make_shared<ListView>();
        list->SetFillHeight(true);
        list->SetItemHeight(28.0f);
        root->AddChild(list);
        auto selection = std::make_shared<Label>(L"selected: explorer.exe PID 1234, 2 handles");
        root->AddChild(selection);
        auto actions = std::make_shared<RowBox>();
        actions->SetHeight(30.0f);
        root->AddChild(actions);
        return root;
    };
    for (float width : { 620.0f, 760.0f, 1200.0f, 1400.0f, 2000.0f }) {
        auto root = makeRoot();
        root->Measure(Size(width, 520.0f));
        root->Arrange(Rect(18.0f, 16.0f, width, 488.0f));
        root->RefreshChildren();
        const auto& kids = root->GetChildren();
        std::printf("lock status width=%g h=%g\n", width, kids[1]->GetArrangedRect().height);
    }
    {
        // Wrapped labels must get the height for the final Arrange width, not a stale
        // Measure width from the previous window size.
        auto root = makeRoot();
        root->Measure(Size(1200.0f, 520.0f));
        root->Arrange(Rect(18.0f, 16.0f, 620.0f, 488.0f));
        root->RefreshChildren();
        const auto& kids = root->GetChildren();
        CHECK(kids[1]->GetArrangedRect().height > 30.0f);
        CHECK(kids[3]->GetArrangedRect().y >=
              kids[2]->GetArrangedRect().y + kids[2]->GetArrangedRect().height);
    }
    for (float height : { 300.0f, 400.0f, 520.0f, 1000.0f }) {
        auto root = makeRoot();
        root->Measure(Size(760.0f, height));
        root->Arrange(Rect(18.0f, 16.0f, 760.0f, height - 32.0f));
        root->RefreshChildren();
        const auto& kids = root->GetChildren();
        std::printf("lock dialog h=%g path=%g..%g status=%g..%g list=%g..%g sel=%g..%g act=%g..%g\n",
            height,
            kids[0]->GetArrangedRect().y, kids[0]->GetArrangedRect().y + kids[0]->GetArrangedRect().height,
            kids[1]->GetArrangedRect().y, kids[1]->GetArrangedRect().y + kids[1]->GetArrangedRect().height,
            kids[2]->GetArrangedRect().y, kids[2]->GetArrangedRect().y + kids[2]->GetArrangedRect().height,
            kids[3]->GetArrangedRect().y, kids[3]->GetArrangedRect().y + kids[3]->GetArrangedRect().height,
            kids[4]->GetArrangedRect().y, kids[4]->GetArrangedRect().y + kids[4]->GetArrangedRect().height);
        CHECK(kids[1]->GetArrangedRect().height > 0.0f);
        CHECK(kids[3]->GetArrangedRect().y >=
              kids[2]->GetArrangedRect().y + kids[2]->GetArrangedRect().height);
    }
}

static void test_menu_rows_api() {
    Menu menu;
    auto a = Menu::MakeItem(L"A", []() {});
    a->SetGlyphIcon(Icon::Add, 18.0f);
    auto b = Menu::MakeItem(L"B", []() {});
    b->danger = true;
    b->enabled = false;
    MenuRowOptions options;
    options.columns = 2;
    options.layout = MenuRowLayout::IconTop;
    options.width = MenuRowWidth::ContentFit;
    menu.AddRow({ a, b }, options);
    menu.AddRow({}, options);
    CHECK(menu.items.size() == 1);
    CHECK(menu.items[0]->type == MenuItem::Type::Row);
    CHECK(menu.items[0]->children.size() == 2);
    CHECK(menu.items[0]->children[0] == a);
    CHECK(menu.items[0]->children[0]->icon != nullptr);
    CHECK(menu.items[0]->rowOptions.columns == 2);
    CHECK(menu.items[0]->rowOptions.layout == MenuRowLayout::IconTop);
    CHECK(menu.items[0]->rowOptions.width == MenuRowWidth::ContentFit);
    CHECK(menu.items[0]->children[1]->danger);
    CHECK(!menu.items[0]->children[1]->enabled);
}

static void test_combo_dropdown_geometry() {
    ComboBox longCombo;
    longCombo.SetWidth(180.0f);
    longCombo.SetMaxPopupWidth(240.0f);
    longCombo.SetItems({
        L"这是一个非常非常长的下拉文本，用于验证收起态不会把整个控件和页面一起撑出视口",
        L"第二项" });
    const Size longSize = longCombo.Measure(Size(200.0f, 32.0f));
    CHECK(longSize.width <= 200.0f + 0.001f);
    longCombo.InvalidateLayout();
    CHECK(std::fabs(longCombo.Measure(Size(FLT_MAX, 32.0f)).width - 180.0f) < 0.001f);
    longCombo.SetAutoSizeToContent(true);
    CHECK(longCombo.Measure(Size(FLT_MAX, 32.0f)).width > 180.0f);
    CHECK(longCombo.ListWidth() <= 240.0f + 0.001f);

    ComboBox combo;
    combo.SetItems({ L"0", L"1", L"2", L"3", L"4", L"5", L"6", L"7" });
    combo.SetListItemHeight(20.0f);
    combo.SetMaxVisibleItems(5);
    combo.Measure(Size(160.0f, 32.0f));
    combo.Arrange(Rect(10.0f, 20.0f, 160.0f, 32.0f));
    combo.SetSelectedIndex(-1);

    combo.OnKeyDown(VK_F4, 0);   // programmatic open without the click-to-open guard
    CHECK(combo.IsExpanded());
    CHECK(!combo.IsPointInExpandedList(12.0f, 54.0f));   // animation has not opened a hit area yet
    combo.UpdateAnimation(0.05f);
    CHECK(combo.IsPointInExpandedList(12.0f, 54.0f));    // hit area follows the drawn height
    CHECK(!combo.IsPointInExpandedList(12.0f, 90.0f));   // not the full target height yet

    combo.UpdateAnimation(1.0f);
    CHECK(combo.IsPointInExpandedList(12.0f, 150.0f));
    CHECK(!combo.IsPointInExpandedList(12.0f, 153.0f));
    combo.OnMouseDown(12.0f, 54.0f);
    combo.OnMouseUp(12.0f, 54.0f);
    CHECK(combo.GetSelectedIndex() == 0);

    combo.Expand();
    combo.UpdateAnimation(1.0f);
    combo.SetMaxVisibleItems(3);
    CHECK(combo.IsPointInExpandedList(12.0f, 110.0f));
    CHECK(!combo.IsPointInExpandedList(12.0f, 113.0f));

    combo.SetEnabled(false);
    CHECK(!combo.IsPointInExpandedList(12.0f, 54.0f));
    combo.SetEnabled(true);
    combo.SetVisible(false);
    CHECK(!combo.IsExpanded());
    combo.SetVisible(true);
    combo.Expand();
    combo.UpdateAnimation(1.0f);
    combo.ClearItems();
    CHECK(!combo.IsExpanded());
    CHECK(!combo.IsPointInExpandedList(12.0f, 54.0f));
}

static void test_pagehost_animation() {
    PageHost host;
    auto a = std::make_shared<Page>();
    auto b = std::make_shared<Page>();
    host.AddPage(a);
    host.AddPage(b);
    host.SetAnimationDuration(1.0f);
    host.SetTransitionDirection(PageHost::TransitionDirection::Left);
    host.SetTransitionEasing(PageHost::TransitionEasing::EaseOut);
    host.Measure(Size(400.0f, 300.0f));
    host.Arrange(Rect(0.0f, 0.0f, 400.0f, 300.0f));
    host.SetCurrentIndexInstant(0);
    host.NavigateTo(1);
    host.UpdateAnimation(0.5f);
    // At EaseOut 0.5s the incoming page is visually at x=50; x=10 must
    // still hit the outgoing page, not the incoming page's original rect.
    CHECK(host.HitTest(10.0f, 10.0f) == a.get());
    host.NavigateTo(0);
    host.UpdateAnimation(0.1f);
    CHECK(host.GetPageCount() == 2);
    host.RemovePage(0);
    CHECK(host.GetPageCount() == 1);
    CHECK(host.GetCurrentIndex() == 0);
    host.UpdateAnimation(0.2f);
    CHECK(host.GetCurrentIndex() == 0);
}

static void test_pagehost_hidden_release_deadline() {
    struct ReleaseProbePage final : Page {
        int releases = 0;
        void ReleaseDeviceResources() override {
            ++releases;
            Page::ReleaseDeviceResources();
        }
    };

    Window w;
    CHECK(w.Create(420, 260, L"pagehost-release-deadline"));
    auto root = std::make_shared<ColumnBox>();
    auto host = std::make_shared<PageHost>();
    host->SetAnimationDuration(0.05f);
    auto first = std::make_shared<ReleaseProbePage>();
    auto second = std::make_shared<ReleaseProbePage>();
    first->SetContent(std::make_shared<Label>(L"heavy"));
    second->SetContent(std::make_shared<Label>(L"empty"));
    host->AddPage(first);
    host->AddPage(second);
    root->AddChild(host);
    w.SetRootLayout(root);
    w.Show();
    w.RenderNowSync();

    host->NavigateTo(1);
    PumpFor(300);   // transition completes; first page becomes hidden and arms a deadline
    const int beforeDeadline = first->releases;
    PumpFor(1350);  // no input/animation: the window timer must still wake the deadline
    CHECK(first->releases > beforeDeadline);
    CHECK(second->releases == 0);

    // Re-entering within grace cancels the pending release and keeps the page resources.
    host->NavigateTo(0);
    PumpFor(250);
    host->NavigateTo(1);
    PumpFor(250);
    const int secondBeforeGrace = second->releases;
    host->NavigateTo(0);       // second is hidden for <1200 ms, then shown again
    PumpFor(300);
    CHECK(second->releases == secondBeforeGrace);
    host->NavigateTo(1);
    PumpFor(300);
    const int firstBeforeSecondGrace = first->releases;
    PumpFor(1350);
    CHECK(first->releases > firstBeforeSecondGrace);
}

static void test_animation_primitives() {
    FloatAnimation to;
    to.Snap(0.0f);
    CHECK(to.To(10.0f, 1.0f, Easing::EaseOut));
    CHECK(to.Active());
    CHECK(to.Update(0.5f));
    CHECK(to.Value() > 0.0f && to.Value() < 10.0f);
    CHECK(to.Update(0.5f));                  // final frame still reports moved
    CHECK(to.Value() == 10.0f);
    CHECK(!to.Active());
    CHECK(!to.Update(0.016f));

    FloatAnimation same;
    same.Snap(0.0f);
    same.To(1.0f, 1.0f);
    same.Update(0.2f);
    CHECK(!same.To(1.0f, 1.0f));             // same target while active -> no restart

    FloatAnimation spring;
    spring.Snap(0.0f);
    spring.Spring(1.0f, 12.0f, 0.001f);
    float prev = 0.0f;
    bool monotonic = true;
    for (int i = 0; i < 300 && spring.Active(); ++i) {
        spring.Update(1.0f / 60.0f);
        if (spring.Value() < prev) monotonic = false;
        prev = spring.Value();
    }
    CHECK(!spring.Active());
    CHECK(spring.Value() == 1.0f);
    CHECK(monotonic);

    FloatAnimation retarget;
    retarget.Snap(0.0f);
    retarget.Spring(1.0f, 12.0f, 0.001f);
    for (int i = 0; i < 5; ++i) retarget.Update(1.0f / 60.0f);
    float before = retarget.Value();
    retarget.Spring(0.0f, 12.0f, 0.001f);
    retarget.Update(1.0f / 60.0f);
    CHECK(retarget.Value() <= before + 1e-5f);
    CHECK(retarget.Value() >= 0.0f);

    ColorAnimation color;
    color.Snap(Color(0, 0, 0, 1));
    CHECK(color.To(Color(1, 1, 1, 1), 0.1f, Easing::Linear));
    color.Update(0.05f);
    CHECK(color.Value().r > 0.4f && color.Value().r < 0.6f);
    color.Update(0.05f);
    CHECK(color.Value().r == 1.0f);

    AnimationGroup group;
    FloatAnimation a, b;
    group.Add(&a); group.Add(&b); group.Add(&a);
    CHECK(group.Size() == 2);
    a.To(1.0f, 1.0f);
    b.Spring(1.0f);
    CHECK(group.Active());
    CHECK(group.Update(0.5f));
    group.Update(2.0f);
    CHECK(!group.Active());
}

static void test_drawer() {
    std::printf("Drawer 抽屉\n");

    {
        Drawer d;
        auto content = std::make_shared<Label>(L"content");
        auto panel = std::make_shared<Label>(L"panel");
        d.SetContent(content);
        d.SetPanel(panel);
        d.SetPanelSize(200.0f);
        d.Arrange(Rect(0, 0, 800, 600));
        CHECK(content->GetArrangedRect().width == 800.0f);

        int opened = 0, closed = 0, changes = 0;
        d.Opened.connect([&]() { ++opened; });
        d.Closed.connect([&]() { ++closed; });
        d.OpenChanged.connect([&](bool) { ++changes; });

        d.Open();
        CHECK(d.IsOpen());
        CHECK(d.IsAnimating());
        CHECK(changes == 1);
        CHECK(opened == 0);
        d.UpdateAnimation(1.0f);
        CHECK(d.GetOpenProgress() == 1.0f);
        CHECK(!d.IsAnimating());
        CHECK(opened == 1);
        CHECK(content->GetArrangedRect().width == 800.0f);   // Overlay keeps content full
        CHECK(panel->GetArrangedRect().width == 168.0f);     // default 16px panel padding
        CHECK(panel->GetArrangedRect().x == 16.0f);

        d.Close();
        CHECK(!d.IsOpen());
        d.UpdateAnimation(1.0f);
        CHECK(closed == 1);
        CHECK(content->GetArrangedRect().width == 800.0f);
        CHECK(changes == 2);
    }

    {
        Drawer d;
        auto content = std::make_shared<Label>(L"content");
        auto panel = std::make_shared<Label>(L"panel");
        d.SetContent(content);
        d.SetPanel(panel);
        d.SetMode(DrawerMode::Push);
        d.SetPanelSize(200.0f);
        d.Arrange(Rect(0, 0, 800, 600));
        d.SetOpen(true, false);
        CHECK(content->GetArrangedRect().x == 200.0f);        // left Push shifts content right
        CHECK(content->GetArrangedRect().width == 600.0f);
        CHECK(panel->GetArrangedRect().width == 168.0f);

        d.SetSide(DrawerSide::Right);
        CHECK(content->GetArrangedRect().x == 0.0f);
        CHECK(panel->GetArrangedRect().x == 616.0f);
        d.SetSide(DrawerSide::Top);
        CHECK(content->GetArrangedRect().y == 200.0f);        // top Push shifts content down
        CHECK(content->GetArrangedRect().height == 400.0f);
        CHECK(panel->GetArrangedRect().height == 168.0f);
        d.SetSide(DrawerSide::Bottom);
        CHECK(content->GetArrangedRect().y == 0.0f);
        CHECK(content->GetArrangedRect().height == 400.0f);
        CHECK(panel->GetArrangedRect().height == 168.0f);
    }

    {
        Drawer d;
        auto content = std::make_shared<ColumnBox>();
        auto child = std::make_shared<Label>(L"child");
        content->AddChild(child);
        d.SetContent(content);
        d.SetMode(DrawerMode::Push);
        d.SetPanelSize(200.0f);
        d.Measure(Size(800, 600));
        d.Arrange(Rect(0, 0, 800, 600));
        d.SetOpen(true, false);
        d.Measure(Size(800, 600));
        d.Arrange(Rect(0, 0, 800, 600));

        d.Close();
        d.UpdateAnimation(1.0f);
        CHECK(content->NeedsLayout());
        CHECK(child->NeedsLayout());
        d.Measure(Size(800, 600));
        d.Arrange(Rect(0, 0, 800, 600));
        CHECK(child->GetArrangedRect().width == 800.0f);
    }

    {
        Drawer d;
        auto content = std::make_shared<Label>(L"content");
        d.SetContent(content);
        d.SetMode(DrawerMode::Permanent);
        d.SetPanelSize(200.0f);
        d.Arrange(Rect(0, 0, 800, 600));
        CHECK(d.IsOpen());
        CHECK(d.GetOpenProgress() == 1.0f);
        CHECK(content->GetArrangedRect().x == 200.0f);
        CHECK(content->GetArrangedRect().width == 600.0f);    // permanent reserves panel width
        d.SetSide(DrawerSide::Left);
        d.SetPanel(std::make_shared<Label>(L"side"));
        d.Arrange(Rect(0, 0, 800, 600));
        CHECK(content->GetArrangedRect().width == 600.0f);
        d.Close();
        CHECK(d.IsOpen());
    }

    {
        Drawer d;
        auto content = std::make_shared<Label>(L"content");
        auto panel = std::make_shared<Label>(L"panel");
        d.SetContent(content);
        d.SetPanel(panel);
        d.SetPanelSize(200.0f);
        d.Arrange(Rect(0, 0, 800, 600));
        d.Open();
        d.UpdateAnimation(1.0f);
        UIElement* scrim = d.HitTest(500.0f, 100.0f);
        CHECK(scrim != nullptr);
        CHECK(scrim != content.get());
        scrim->OnMouseDown(500.0f, 100.0f);
        CHECK(!d.IsOpen());
        d.UpdateAnimation(1.0f);

        d.SetModal(false);
        d.Open();
        d.UpdateAnimation(1.0f);
        CHECK(d.HitTest(500.0f, 100.0f) == content.get());
    }

    {
        auto drawer = d::ZDrawer(d::ZLbl(L"content"), d::ZLbl(L"panel"));
        CHECK(drawer->GetContent() != nullptr);
        CHECK(drawer->GetPanel() != nullptr);
    }
}

static void test_button_animations() {
    Button b;
    b.OnMouseEnter();
    b.UpdateAnimation(0.2f);
    CHECK(b.DebugAnimationProgress() == 1.0f);
    b.OnMouseLeave();
    b.UpdateAnimation(0.2f);
    CHECK(b.DebugAnimationProgress() == 0.0f);
    CHECK(!b.HasActiveAnimation());
}

static void test_backdrop_defaults() {
    Window w;
    CHECK(w.GetDisplayAffinity() == Window::DisplayAffinity::Allow);
    CHECK(w.SetDisplayAffinity(Window::DisplayAffinity::ExcludeFromCapture));
    CHECK(w.GetDisplayAffinity() == Window::DisplayAffinity::ExcludeFromCapture);
    CHECK(!w.IsDisplayAffinityApplied());   // no HWND yet: cached for Create
    CHECK(!w.SetFullscreen(true));          // fullscreen requires a created HWND
    CHECK(!w.IsFullscreen());
    w.SetBackdrop(Backdrop::Acrylic);
    CHECK(((w.GetBackdropColor() >> 24) & 0xFF) == 0);
    w.SetBackdrop(Backdrop::Mica);
    CHECK(((w.GetBackdropColor() >> 24) & 0xFF) == 0);
    w.SetBackdrop(Backdrop::None);
    CHECK(((w.GetBackdropColor() >> 24) & 0xFF) == 0xFF);
    w.SetBackdrop(Backdrop::Acrylic, 0x80FFFFFF);
    CHECK(((w.GetBackdropColor() >> 24) & 0xFF) == 0x80);
    w.SetBackdrop(Backdrop::Mica);
    CHECK(((w.GetBackdropColor() >> 24) & 0xFF) == 0x80);
}

static void test_window_platform_features() {
    Window w;
    if (!w.Create(320, 200, L"window-platform-test")) {
        std::printf("窗口平台功能：当前桌面不支持隐藏 HWND，跳过\n");
        return;
    }
    auto titleBar = std::make_shared<Label>(L"test-title");
    w.SetCustomTitleBar(titleBar);
    CHECK(w.IsTitleBarVisible());
    CHECK(w.SetDisplayAffinity(Window::DisplayAffinity::Allow));
    CHECK(w.IsDisplayAffinityApplied());
    if (w.SetDisplayAffinity(Window::DisplayAffinity::ExcludeFromCapture))
        CHECK(w.IsDisplayAffinityApplied());
    else
        std::printf("窗口截屏保护：当前系统/后端不支持 WDA_EXCLUDEFROMCAPTURE\n");
    CHECK(w.SetDisplayAffinity(Window::DisplayAffinity::Allow));

    const LONG_PTR originalStyle = (LONG_PTR)w.GetStyle();
    CHECK(w.EnterFullscreen());
    CHECK(w.IsFullscreen());
    CHECK((w.GetStyle() & WS_POPUP) != 0);
    CHECK(!w.IsTitleBarVisible());
    CHECK(w.ExitFullscreen());
    CHECK(!w.IsFullscreen());
    CHECK((LONG_PTR)w.GetStyle() == originalStyle);
    CHECK(w.IsTitleBarVisible());

    auto root = std::make_shared<ColumnBox>();
    auto focusButton = std::make_shared<Button>(L"focus");
    root->AddChild(focusButton);
    w.SetRootLayout(root);
    w.FocusElement(focusButton.get());
    CHECK(w.GetFocusedElement() == focusButton.get());
    focusButton->SetVisible(false);
    CHECK(w.GetFocusedElement() == nullptr);
    focusButton->SetVisible(true);
    focusButton->SetEnabled(false);
    w.FocusElement(focusButton.get());
    CHECK(w.GetFocusedElement() == nullptr);

    auto pageHost = std::make_shared<PageHost>();
    auto firstPage = std::make_shared<Page>();
    auto secondPage = std::make_shared<Page>();
    auto firstColumn = std::make_shared<ColumnBox>();
    auto secondColumn = std::make_shared<ColumnBox>();
    auto firstFocus = std::make_shared<Button>(L"first");
    auto secondFocus = std::make_shared<Button>(L"second");
    firstColumn->AddChild(firstFocus);
    secondColumn->AddChild(secondFocus);
    firstPage->SetContent(firstColumn);
    secondPage->SetContent(secondColumn);
    pageHost->AddPage(firstPage);
    pageHost->AddPage(secondPage);
    auto pageRoot = std::make_shared<ColumnBox>();
    pageRoot->AddChild(pageHost);
    w.SetRootLayout(pageRoot);
    w.FocusElement(firstFocus.get());
    CHECK(w.GetFocusedElement() == firstFocus.get());
    pageHost->SetCurrentIndexInstant(1);
    CHECK(w.GetFocusedElement() == nullptr);
    w.FocusElement(secondFocus.get());
    CHECK(w.GetFocusedElement() == secondFocus.get());
    pageHost->NavigateTo(0);
    CHECK(w.GetFocusedElement() == nullptr);
}

static void test_native_hwnd_host() {
    std::printf("Native HWND host: bounds / clip / visibility / lifetime\n");

    Window w;
    if (!w.Create(480, 320, L"native-hwnd-host-test", -30000, -30000)) {
        CHECK(false);
        return;
    }

    auto view = std::make_shared<HwndView>(w.GetHwnd());
    auto root = std::make_shared<HwndViewBoundaryProbe>(view);
    w.SetRootLayout(root);
    w.RenderNowSync();
    w.SyncOverlays();

    HWND host = view->GetHostHwnd();
    CHECK(host && IsWindow(host));
    CHECK(GetWindow(host, GW_OWNER) == w.GetHwnd());
    CHECK(view->GetContentHwnd() == host);
    const Rect arranged = view->GetArrangedRect();
    CHECK(std::fabs(arranged.x - 40.0f) < 0.001f);
    CHECK(std::fabs(arranged.y - 30.0f) < 0.001f);
    CHECK(std::fabs(arranged.width - 200.0f) < 0.001f);
    CHECK(std::fabs(arranged.height - 100.0f) < 0.001f);

    float dpi = static_cast<float>(GetDpiForWindow(w.GetHwnd()));
    if (dpi <= 0.0f) dpi = 96.0f;
    const float scale = dpi / 96.0f;
    POINT origin{};
    ClientToScreen(w.GetHwnd(), &origin);
    RECT hostRect{};
    CHECK(GetWindowRect(host, &hostRect) != FALSE);
    const int expectX = (int)std::lround(40.0f * scale);
    const int expectY = (int)std::lround(30.0f * scale);
    const int expectW = (int)std::lround(200.0f * scale);
    const int expectH = (int)std::lround(100.0f * scale);
    CHECK(abs(hostRect.left - origin.x - expectX) <= 2);
    CHECK(abs(hostRect.top - origin.y - expectY) <= 2);
    CHECK(abs((int)(hostRect.right - hostRect.left) - expectW) <= 2);
    CHECK(abs((int)(hostRect.bottom - hostRect.top) - expectH) <= 2);

    // Ancestor clip is mapped into the top-level overlay window region.
    HRGN region = CreateRectRgn(0, 0, 0, 0);
    const int regionType = GetWindowRgn(host, region);
    CHECK(regionType == SIMPLEREGION || regionType == COMPLEXREGION);
    RECT regionBox{};
    GetRgnBox(region, &regionBox);
    const int clipL = max(expectX, (int)std::lround(50.0f * scale));
    const int clipT = max(expectY, (int)std::lround(50.0f * scale));
    const int clipR = min(expectX + expectW, (int)std::lround(160.0f * scale));
    const int clipB = min(expectY + expectH, (int)std::lround(90.0f * scale));
    CHECK(abs(regionBox.left - (clipL - expectX)) <= 2);
    CHECK(abs(regionBox.top - (clipT - expectY)) <= 2);
    CHECK(abs(regionBox.right - (clipR - expectX)) <= 2);
    CHECK(abs(regionBox.bottom - (clipB - expectY)) <= 2);
    DeleteObject(region);

    // Fully clipped-out view hides the overlay; restoring the clip shows it again.
    root->clip = D2D1::RectF(0.0f, 0.0f, 10.0f, 10.0f);
    w.SyncOverlays();
    CHECK((GetWindowLongPtrW(host, GWL_STYLE) & WS_VISIBLE) == 0);
    root->clip = D2D1::RectF(50.0f, 50.0f, 160.0f, 90.0f);
    w.SyncOverlays();
    CHECK((GetWindowLongPtrW(host, GWL_STYLE) & WS_VISIBLE) != 0);

    view->SetObscured(true);
    CHECK(view->IsObscured());
    CHECK((GetWindowLongPtrW(host, GWL_STYLE) & WS_VISIBLE) == 0);
    view->SetObscured(false);
    CHECK(!view->IsObscured());
    CHECK((GetWindowLongPtrW(host, GWL_STYLE) & WS_VISIBLE) != 0);

    // Reparent a real external HWND, normalize its style, and fill the host client.
    const wchar_t* externalClass = L"ZufyUIHwndViewTestExternal";
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc = HwndDestroyProbeProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = externalClass;
    RegisterClassExW(&wc);
    HwndDestroyProbe destroyed;
    HWND external = CreateWindowExW(
        WS_EX_TOOLWINDOW, externalClass, L"", WS_POPUP | WS_VISIBLE,
        20, 20, 90, 50, w.GetHwnd(), nullptr, GetModuleHandleW(nullptr), nullptr);
    CHECK(external && IsWindow(external));
    if (external) {
        SetWindowLongPtrW(external, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&destroyed));
        view->SetContentHwnd(external, true);
        CHECK(GetParent(external) == host);
        const LONG_PTR style = GetWindowLongPtrW(external, GWL_STYLE);
        CHECK((style & WS_CHILD) != 0);
        CHECK((style & WS_POPUP) == 0);
        CHECK((style & WS_CAPTION) == 0);
        RECT hostClient{}, externalRect{};
        GetClientRect(host, &hostClient);
        GetWindowRect(external, &externalRect);
        CHECK(abs((int)(externalRect.right - externalRect.left) -
                  (int)(hostClient.right - hostClient.left)) <= 2);
        CHECK(abs((int)(externalRect.bottom - externalRect.top) -
                  (int)(hostClient.bottom - hostClient.top)) <= 2);

        root->childRect = Rect(40.0f, 30.0f, 180.0f, 80.0f);
        root->InvalidateLayout();
        w.RenderNowSync();
        w.SyncOverlays();
        GetClientRect(host, &hostClient);
        GetWindowRect(external, &externalRect);
        CHECK(abs((int)(externalRect.right - externalRect.left) -
                  (int)(hostClient.right - hostClient.left)) <= 2);
        CHECK(abs((int)(externalRect.bottom - externalRect.top) -
                  (int)(hostClient.bottom - hostClient.top)) <= 2);
    }

    // Detaching unregisters the overlay sync callback before the window disappears.
    root->SetChild(nullptr);
    w.SyncOverlays();
    CHECK(IsWindow(host));
    view.reset();
    CHECK(!IsWindow(host));
    if (external) CHECK(!IsWindow(external));
    CHECK(destroyed.destroyed == 1);
}

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "button-listview", test_button_and_listview_regressions },
        { "quick-patches", test_quick_patches },
        { "overlay-card", test_overlay_and_card_hover },
        { "detached-subtree-references", test_detached_subtree_window_references },
        { "frame-rate-limit", test_frame_rate_limit_pacing },
        { "frame-stats", test_frame_stats_semantics },
        { "offscreen-cache-culling", test_offscreen_cache_culling },
        { "clip-aware-animation", test_clip_aware_animation },
        { "mica-process-cache", test_mica_process_cache_reuse },
        { "animation-pause-api", test_window_animation_pause_api },
        { "menu-intrinsic-sizing", test_menu_intrinsic_sizing },
        { "table-resize", test_tableview_column_resize },
        { "file-lock-dialog", test_file_lock_dialog_layout },
        { "menu-rows", test_menu_rows_api },
        { "combo-geometry", test_combo_dropdown_geometry },
        { "pagehost", test_pagehost_animation },
        { "pagehost-release-deadline", test_pagehost_hidden_release_deadline },
        { "animation-primitives", test_animation_primitives },
        { "button-animations", test_button_animations },
        { "drawer", test_drawer },
        { "backdrop", test_backdrop_defaults },
        { "platform", test_window_platform_features },
        { "native-hwnd-host", test_native_hwnd_host },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "controls");
}
