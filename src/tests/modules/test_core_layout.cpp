// ============================================================================
// src/tests/modules/test_core_layout.cpp -- core containers, DSL, layout and API feedback
// Shares test_pch.h and test_harness.h with the other module test executables.
// ============================================================================
#include "test_pch.h"
#include "test_harness.h"

static void test_containers() {
    std::printf("容器 / 加子 / 空值过滤\n");

    auto lbl = d::ZLbl(L"a");
    auto col = d::ZCol(lbl);
    col->RefreshChildren();   // GetChildren() 返回 RefreshChildren() 维护的视图缓冲
    CHECK(col->GetChildren().size() == 1);
    CHECK(col->GetChildren()[0] == lbl.ptr());
    CHECK(lbl->GetParent() == col.ptr());

    // A4：空子元素被容器过滤，不再解引用空指针
    auto col2 = d::ZCol(d::ZLbl(L"b"), nullptr, d::Ref<Label>{});
    col2->RefreshChildren();
    CHECK(col2->GetChildren().size() == 1);

    // A3：add() 按容器分派（ColumnBox → AddChild）
    auto col3 = d::ZCol().add(d::ZLbl(L"x")).add(d::ZLbl(L"y"));
    col3->RefreshChildren();
    CHECK(col3->GetChildren().size() == 2);

    // A3：Label 也是 AddChild 分支（内联子控件）——只验父子关系，Label 不维护 GetChildren 视图
    auto host = d::ZLbl(L"host");
    auto inlineChild = d::ZLbl(L"inline");
    host.add(inlineChild);
    CHECK(inlineChild->GetParent() == host.ptr());
    // Label::AddChild 自身也拒绝空值
    host.add(nullptr);
    CHECK(inlineChild->GetParent() == host.ptr());

    // A3：PageHost → AddPage
    auto ph = d::ZPages().add(d::ZPage()).add(d::ZPage());
    CHECK(ph->GetPageCount() == 2);
    // 非 Page 实参被跳过，不会塞空指针进去
    ph.add(d::ZLbl(L"不是页"));
    CHECK(ph->GetPageCount() == 2);

    // A3：add() 之后仍可继续链式调用
    auto row = d::ZRow().add(d::ZLbl(L"1")).spacing(6.0f);
    row->RefreshChildren();
    CHECK(row->GetChildren().size() == 1);
    CHECK(row->GetSpacing() == 6.0f);
}

// ---------------------------------------------------------------------------
// 3b) 运行期：Ref::apply 逃生口（B5）
// ---------------------------------------------------------------------------
static void test_apply() {
    std::printf("apply() 逃生口\n");

    int calls = 0;
    auto l = d::ZLbl(L"before").apply([&calls](Label& x) {
        ++calls;
        x.SetText(L"after");
        x.SetPadding(6.0f);
    });
    CHECK(calls == 1);
    CHECK(l->GetText() == L"after");

    // 空 Ref 不应调用回调（也不崩）
    int calls2 = 0;
    d::Ref<Label>{}.apply([&calls2](Label&) { ++calls2; });
    CHECK(calls2 == 0);

    // apply 之后仍可继续链式
    auto l2 = d::ZLbl(L"x").apply([](Label& x) { x.SetMinWidth(10.0f); }).minWidth(20.0f);
    CHECK(l2->GetMinWidth() == 20.0f);
}

// ---------------------------------------------------------------------------
// 4) 运行期：布局 / 尺寸 / 外观快捷（B2）
// ---------------------------------------------------------------------------
static void test_layout_sugar() {
    std::printf("布局 / 尺寸 / 外观快捷\n");

    auto col = d::ZCol().spacing(12.0f);
    CHECK(col->GetSpacing() == 12.0f);

    auto l = d::ZLbl(L"x").minWidth(40.0f).maxWidth(120.0f).bleed(2.0f).visible(false);
    CHECK(l->GetMinWidth() == 40.0f);
    CHECK(l->GetMaxWidth() == 120.0f);
    CHECK(l->GetBleed() == 2.0f);
    CHECK(!l->IsVisible());

    auto l2 = d::ZLbl(L"y").margin(Thickness(1, 2, 3, 4)).size(50.0f, 20.0f);
    CHECK(l2->GetMargin().left == 1.0f);
    CHECK(l2->GetWidth() == 50.0f);
    CHECK(l2->GetHeight() == 20.0f);

    auto l3 = d::ZLbl(L"z").enabled(false).hWeight(2.0f).vWeight(0.5f).weight(3.0f, 1.0f);
    CHECK(!l3->IsEnabled());

    // GridLayout：双参 spacing + align（对齐只有 GridLayout 有）
    auto g = d::ZGrid().spacing(4.0f, 6.0f).align(d::Align::Center, d::Align::End);
    CHECK(g.ptr() != nullptr);

    // UIElement 标准接口的其余快捷：只验“可调用、不崩、返回自身”
    auto l4 = d::ZLbl(L"w").cache(true).dropTarget(true).contextMenuEnabled(false).accessible(L"名字");
    CHECK(l4.ptr() != nullptr);
    l4.clipRect(Rect(0, 0, 10, 10)).noClip();
    CHECK(l4.ptr() != nullptr);
}

// ---------------------------------------------------------------------------
// 5) 运行期：Grid 坐标（A3 / B1）
// ---------------------------------------------------------------------------
static void test_grid_coords() {
    std::printf("Grid 坐标\n");

    auto a = d::ZLbl(L"A");
    auto b = d::ZLbl(L"B");
    auto g = d::ZGrid(d::ZCell(0, 0, a), d::ZCell(1, 2, b));
    g->RefreshChildren();
    CHECK(g->GetChildren().size() == 2);

    auto c = d::ZLbl(L"C");
    auto g2 = d::ZGrid().cell(0, 0, c).cell(1, 1, d::ZLbl(L"D"));
    g2->RefreshChildren();
    CHECK(g2->GetChildren().size() == 2);

    // 裸元素沿用旧行为（按出现顺序 (i,0)），不破坏既有代码
    auto g3 = d::ZGrid(d::ZLbl(L"x"), d::ZLbl(L"y"));
    g3->RefreshChildren();
    CHECK(g3->GetChildren().size() == 2);

    // Cell 的跨行跨列
    auto g4 = d::ZGrid(d::ZCell(0, 0, d::ZLbl(L"span"), 1, 2));
    g4->RefreshChildren();
    CHECK(g4->GetChildren().size() == 1);
}

// ---------------------------------------------------------------------------
// 6) 运行期：数据视图与菜单构建糖（B4）
// ---------------------------------------------------------------------------
static void test_data_views_and_menu() {
    std::printf("数据视图 / 菜单构建糖\n");

    auto lv = d::ZList().items({ L"a", L"b", L"c" });
    CHECK(lv->GetItemCount() == 3);

    std::vector<std::wstring> v{ L"d", L"e" };
    auto lv2 = d::ZList().items(v);
    CHECK(lv2->GetItemCount() == 2);

    auto tv = d::ZTable().rows(3).cols(2).header(0, L"列0").cell(0, 0, L"r0c0");
    CHECK(tv->GetRowCount() == 3);
    CHECK(tv->GetColumnCount() == 2);

    auto tree = d::ZTree().roots({ L"根1", L"根2" });
    CHECK(tree.ptr() != nullptr);

    auto m = d::ZMenu().item(L"打开").separator().item(L"退出");
    CHECK(m.ptr() != nullptr);

    auto sub = d::ZMenu().item(L"子项");
    auto m2 = d::ZMenu().item(L"顶层").submenu(L"更多", sub);
    CHECK(m2.ptr() != nullptr);
}

// ---------------------------------------------------------------------------
// 7) 运行期：新工厂 / Wrap / 图片糖（B3）
// ---------------------------------------------------------------------------
static void test_factories_and_wrap() {
    std::printf("新工厂 / Wrap / 图片糖\n");

    auto rg = d::ZRadioGroup();
    CHECK(rg.ptr() != nullptr);

    auto sb = d::ZScrollBar(false);
    CHECK(sb.ptr() != nullptr);

    auto g = d::ZGlyph(Icon::Save, 18.0f);
    CHECK(g.ptr() != nullptr);
    CHECK(g->GetIcon() == Icon::Save);
    CHECK(g->GetIconSize() == 18.0f);

    auto rg2 = d::ZMake<RadioGroup>();
    CHECK(rg2.ptr() != nullptr);

    auto existing = std::make_shared<Label>(L"已有");
    auto w = d::ZWrap(existing);
    CHECK(w.ptr() == existing.get());
    CHECK(w->GetText() == L"已有");

    // Image 是资源对象（不是 UIElement），只能由控件侧接收
    auto withImg = d::ZLbl(L"pic").image(nullptr).imageFit(true);
    CHECK(withImg.ptr() != nullptr);
}

// ---------------------------------------------------------------------------
// 8) 编译期：padding() 的适用范围（重排 demo 时踩到）
//    Ref::padding(float) 与 padding(Thickness) 都要求 T 有 SetPadding ——
//    ColumnBox / ScrollViewer 根本没有 SetPadding，所以两者都不可用，只能用 .margin(Thickness)。
// ---------------------------------------------------------------------------
template<class T, class = void> struct HasSetPaddingF : std::false_type {};
template<class T> struct HasSetPaddingF<T, std::void_t<decltype(std::declval<T&>().SetPadding(0.0f))>> : std::true_type {};
static_assert(HasSetPaddingF<Card>::value,          "Card 有 SetPadding(float) → .padding(float) 可用");
static_assert(!HasSetPaddingF<ColumnBox>::value,    "ColumnBox 没有 SetPadding → .padding(...) 不可用，请用 .margin(Thickness)");
static_assert(!HasSetPaddingF<ScrollViewer>::value, "ScrollViewer 没有 SetPadding → 同上");

// ---------------------------------------------------------------------------
// 9) 运行期：重排 demo 时踩到的 DSL 边界（固化防回归）
// ---------------------------------------------------------------------------
static void test_dsl_pitfalls() {
    std::printf("DSL 边界（默认参数 / 同名歧义 / padding / 尺寸工厂）\n");

    // a) Card 可用 padding(float)；Col/Scroll 只能用 margin(Thickness)（见上面的 static_assert）
    auto cardPad = d::ZCard().padding(6.0f);
    CHECK(cardPad.ptr() != nullptr);
    auto colPad = d::ZCol().margin(Thickness(4, 4, 4, 4));
    CHECK(colPad.ptr() != nullptr);

    // b) 单参、无默认参数的成员函数可安全用于 .with()。
    //    历史坑：带默认参数的成员函数（如旧的 SetCheckable(bool,bool)）成员指针含全部形参，
    //    .with 会按推导参数包调用 → 报"参数太少"。P0-1 已把这类函数拆成无默认参数的重载。
    auto treeCk = d::ZTree().with(&TreeView::SetCheckable, true);
    CHECK(treeCk.ptr() != nullptr);

    // c) 同名工厂当"表达式 / 类型实参"用必须全限定（::ZufyUI::dsl::ZSlider）；
    //    而 .with(&Slider::SetRange, ...) 这种"嵌套名限定符"位置不歧义。
    auto sl = ::ZufyUI::dsl::ZSlider()
                  .with(&Slider::SetRange, 0.0f, 100.0f)
                  .with(&Slider::SetStep, 5.0f)
                  .with(&Slider::SetSnapToStep, true)
                  .value(40.0f);
    CHECK(sl.ptr() != nullptr);
    CHECK(sl->GetValue() == 40.0f);

    // d) 花括号初始化列表过不了 .with()（转发引用推不出 braced-init-list）→ 用 .apply(...)
    auto tv = d::ZTree().with(&TreeView::SetColumnCount, 2)
                       .apply([](TreeView& t) { t.SetHeaderLabels({ L"名称", L"类型" }); });
    CHECK(tv.ptr() != nullptr);

    // e) Grid(Cell(...)) 声明式坐标
    auto grid = d::ZGrid(d::ZCell(0, 0, d::ZLbl(L"A")), d::ZCell(1, 1, d::ZLbl(L"B"))).spacing(4.0f, 4.0f);
    grid->RefreshChildren();
    CHECK(grid->GetChildren().size() == 2);

    // f) items() 批量加项
    auto combo = d::ZCombo().items({ L"一", L"二", L"三" });
    CHECK(combo->GetItemCount() == 3);

    // g) Table 行列 / 表头 / cell 快捷
    auto tbl = d::ZTable().rows(3).cols(2).header(0, L"列一").header(1, L"列二").cell(0, 0, L"x").cell(0, 1, L"y");
    CHECK(tbl->GetRowCount() == 3);
    CHECK(tbl->GetColumnCount() == 2);

    // h) Ring() 走默认尺寸（工厂无法传尺寸）；要自定义尺寸只能直接构造 ProgressRing(size)
    auto ring = d::ZRing();
    CHECK(ring.ptr() != nullptr);
    auto ring36 = std::make_shared<ProgressRing>(36.0f);
    CHECK(ring36 != nullptr);

    // i) 页面重排的固定写法：Col + add() 分派 + Scroll 包一层
    auto col = d::ZCol();
    col.add(d::ZLbl(L"1"));
    col->RefreshChildren();
    CHECK(col->GetChildren().size() == 1);
    col.add(d::ZRow(d::ZLbl(L"a"), d::ZLbl(L"b")).shared());
    col->RefreshChildren();
    CHECK(col->GetChildren().size() == 2);
    auto sc = d::ZScroll().fill(true).margin(Thickness(8, 8, 8, 8))
                         .with(&ScrollViewer::SetContent, col.shared());
    CHECK(sc.ptr() != nullptr);
}

// ---------------------------------------------------------------------------
// 10) 运行期：本批修复的行为回归（按钮自动撑宽 / 进度条与开关缓动 / SplitView 折叠）
// ---------------------------------------------------------------------------
static void test_fix_regressions() {
    std::printf("修复回归（Button 撑宽 / 进度条·开关缓动 / SplitView 折叠）\n");

    // ⑧ Button：文案超出默认宽度时应自动撑开，不再被省略号裁掉
    auto longBtn = d::ZBtn(L"这是一个非常非常非常非常非常非常非常长的按钮文案，远超默认宽度");
    longBtn->Measure(Size(1000.0f, 100.0f));
    CHECK(longBtn->GetDesiredSize().width > Button::DefaultWidth);

    // 关掉自动撑宽 → 回到固定宽度（给需要精确控制布局的场景留后路）
    auto fixedBtn = d::ZBtn(L"这是一个非常非常非常非常非常非常非常长的按钮文案，远超默认宽度")
                        .with(&Button::SetAutoSizeToText, false);
    fixedBtn->Measure(Size(1000.0f, 100.0f));
    CHECK(fixedBtn->GetDesiredSize().width == Button::DefaultWidth);

    // ⑥ Label：不设固定宽度时，宽度跟随文本 —— 这正是"后面还有空间却提前省略号"的修复点
    //    （旧代码是 .width(100.0f)，文本超过 100px 就被省略号裁掉；minWidth 只是给父容器的夹取下限）
    auto echoLbl = d::ZLbl(L"输入：一段不算短的回显文本内容");
    echoLbl->Measure(Size(1000.0f, 100.0f));
    CHECK(echoLbl->GetWidth() <= 0.0f);                            // 没有固定宽度
    CHECK(echoLbl->GetDesiredSize().width > 100.0f);               // 宽度跟随文本
    CHECK(d::ZLbl(L"短").minWidth(160.0f)->GetMinWidth() >= 160.0f); // 快捷方法写入 MinWidth（夹取由父容器负责）

    // ④ ProgressBar：SetValue 后进入"缓动中"，跑约 1 秒后收敛
    auto pb = d::ZProgress().value(0.0f);
    pb->SetValue(1.0f);
    CHECK(pb->HasActiveAnimation());
    for (int i = 0; i < 70; ++i) pb->UpdateAnimation(1.0f / 60.0f);
    CHECK(!pb->HasActiveAnimation());
    CHECK(pb->GetValue() == 1.0f);

    // 文本变化必须让该 Label 的离屏缓存失效；否则窗口 resize 前可能一直显示旧文字。
    auto cachedLabel = std::make_shared<Label>(L"0%");
    cachedLabel->SetWidth(56.0f);
    cachedLabel->Measure(Size(56.0f, 24.0f));
    cachedLabel->Arrange(Rect(0.0f, 0.0f, 56.0f, 24.0f));
    cachedLabel->cacheValid_ = true;
    cachedLabel->SetText(L"7%");
    CHECK(!cachedLabel->DebugCacheValid());
    CHECK(cachedLabel->GetText() == L"7%");

    // ③ ToggleSwitch：一帧走不完（缓动，不是瞬变），足够多帧后收敛到 1
    auto tg = d::ZToggle(false);
    tg->SetOn(true);
    tg->UpdateAnimation(1.0f / 60.0f);
    CHECK(tg->DebugAnimationProgress() > 0.0f);
    CHECK(tg->DebugAnimationProgress() < 0.5f);          // 若为线性瞬变这里会是 1.0
    for (int i = 0; i < 70; ++i) tg->UpdateAnimation(1.0f / 60.0f);
    CHECK(tg->DebugAnimationProgress() >= 0.999f);

    // ⑮⑯ SplitView：折叠后该栏长度为 0；展开回到"最小状态"；信号与开关都生效
    auto sv = d::ZSplit().size(400.0f, 200.0f);
    sv->SetMinFirst(100.0f);
    sv->SetMinSecond(100.0f);
    sv->SetFirst(d::ZLbl(L"左").shared());
    sv->SetSecond(d::ZLbl(L"右").shared());
    sv->Arrange(Rect(0.0f, 0.0f, 400.0f, 200.0f));
    CHECK(sv->GetFirst()->GetArrangedRect().width > 1.0f);      // 折叠前左栏有宽度

    int collapsedSignal = -1;
    sv->CollapsedChanged.connect([&collapsedSignal](int side) { collapsedSignal = side; });
    sv->CollapseFirst();
    CHECK(sv->IsFirstCollapsed());                       // 逻辑状态立即生效
    CHECK(collapsedSignal == 1);
    for (int i = 0; i < 30; ++i) sv->UpdateAnimation(1.0f / 60.0f);   // 折叠是**动画**的：先跑完 0.2s
    sv->Arrange(Rect(0.0f, 0.0f, 400.0f, 200.0f));
    CHECK(sv->GetFirst()->GetArrangedRect().width == 0.0f);     // 折叠后左栏占 0
    CHECK(sv->GetSecond()->GetArrangedRect().width > 300.0f);   // 右栏吃掉全部

    sv->Expand();                                                // 展开到"最小状态"（min = 100px）
    CHECK(!sv->IsFirstCollapsed());
    CHECK(collapsedSignal == 0);
    for (int i = 0; i < 30; ++i) sv->UpdateAnimation(1.0f / 60.0f);   // 展开同样是动画的
    sv->Arrange(Rect(0.0f, 0.0f, 400.0f, 200.0f));
    CHECK(sv->GetFirst()->GetArrangedRect().width >= 99.0f);
    CHECK(sv->GetFirst()->GetArrangedRect().width <= 101.0f);

    // 折叠功能可整体关闭（⑮ 的"这个东西可以关闭"）
    sv->SetCollapseEnabled(false);
    CHECK(!sv->IsCollapseEnabled());
    sv->SetCollapseEnabled(true);
    CHECK(sv->IsCollapseEnabled());
    CHECK(sv->GetCollapseThreshold() > 0.0f);

    {
        auto sw = d::ZSplit().size(400.0f, 200.0f);
        sw->SetMinFirst(300.0f);
        sw->SetMinSecond(300.0f);
        sw->SetFirst(d::ZLbl(L"first").shared());
        sw->SetSecond(d::ZLbl(L"second").shared());
        sw->Arrange(Rect(0.0f, 0.0f, 400.0f, 200.0f));
        sw->CollapseSecond();
        for (int i = 0; i < 30; ++i) sw->UpdateAnimation(1.0f / 60.0f);
        sw->Arrange(Rect(0.0f, 0.0f, 400.0f, 200.0f));
        CHECK(sw->GetActivePane() == 1);

        int active = 0;
        sw->ActivePaneChanged.connect([&active](int side) { active = side; });
        sw->SwitchToSecond();
        CHECK(sw->IsSwitching());
        CHECK(sw->GetSwitchProgress() == 0.0f);
        for (int i = 0; i < 30; ++i) sw->UpdateAnimation(1.0f / 60.0f);
        CHECK(!sw->IsSwitching());
        CHECK(sw->GetActivePane() == 2);
        CHECK(active == 2);
        CHECK(sw->IsFirstCollapsed());
        CHECK(!sw->IsSecondCollapsed());
    }
}

// ---------------------------------------------------------------------------
// 布局 RFC：显式轨道 / 对齐 / justify / 不重测
// ---------------------------------------------------------------------------
class CountingElement : public UIElement {
public:
    int measures = 0;
    Size MeasureOverride(const Size&) override { ++measures; return Size(20.0f, 20.0f); }
    void Draw(ID2D1RenderTarget*) override {}
};

class MeasureProbe : public UIElement {
public:
    float lastWidth = -1.0f;
    float lastHeight = -1.0f;
    Size MeasureOverride(const Size& availableSize) override {
        lastWidth = availableSize.width;
        lastHeight = availableSize.height;
        return Size(10.0f, 10.0f);
    }
    void Draw(ID2D1RenderTarget*) override {}
};

class ResponsiveProbe : public UIElement {
public:
    Size MeasureOverride(const Size& availableSize) override {
        float h = (availableSize.height != FLT_MAX && availableSize.height > 0.0f)
            ? min(availableSize.height, 200.0f) : 200.0f;
        return Size(20.0f, h);
    }
    void Draw(ID2D1RenderTarget*) override {}
};

static void test_api_feedback() {
    std::printf("API feedback: self-delete / incremental / ids / Card\n");

    {
        auto button = std::make_shared<Button>(L"self-delete");
        Button* raw = button.get();
        button->Clicked.connect([&button]() { button.reset(); });
        raw->OnMouseDown(1.0f, 1.0f);
        raw->OnMouseUp(1.0f, 1.0f);
        CHECK(button == nullptr);
    }

    {
        ColumnBox col;
        auto a = std::make_shared<Label>(L"a");
        auto b = std::make_shared<Label>(L"b");
        col.AddChild(a);
        col.AddChild(b);
        col.RemoveChild(a);
        CHECK(a->GetParent() == nullptr);
        CHECK(b->GetParent() == &col);
        col.InsertChild(0, a);
        CHECK(a->GetParent() == &col);
        col.RemoveChildAt(0);
        CHECK(a->GetParent() == nullptr);
    }

    {
        TableView tv;
        tv.BeginUpdate();
        tv.SetRowCount(4);
        tv.SetColumnCount(2);
        tv.SetItem(1, 1, L"updated");
        tv.EndUpdate();
        CHECK(tv.GetRowCount() == 4);
        CHECK(tv.GetItemText(1, 1) == L"updated");
    }

    {
        TabView tv;
        int first = tv.AddTab(L"first", nullptr, true, 101);
        int second = tv.AddTab(L"second", nullptr, true, 202);
        CHECK(first == 0 && second == 1);
        CHECK(tv.FindTabById(202) == 1);
        CHECK(tv.GetTabId(0) == 101);
        CHECK(tv.RemoveTabById(101));
        CHECK(tv.GetTabCount() == 1);
        CHECK(tv.FindTabById(101) == -1);
    }

    {
        Card card;
        auto action = std::make_shared<Button>(L"action");
        card.SetContent(L"Title", L"Description", action);
        CHECK(card.GetContent() != nullptr);
    }

    {
        Window w;
        CHECK(w.GetPlacement() == Window::Placement::SystemDefault);
        CHECK(w.GetMoveBounds() == Window::MoveBounds::Unrestricted);
        CHECK(w.IsMovable());
        CHECK(w.IsCloseEnabled());
        w.SetPlacement(Window::Placement::CenterOwner);
        w.SetMoveBounds(Window::MoveBounds::OwnerClient);
        w.SetMovable(false);
        w.SetCloseOnEscape(true);
        w.SetFollowOwner(true);
        w.SetCloseEnabled(false);
        CHECK(w.GetPlacement() == Window::Placement::CenterOwner);
        CHECK(w.GetMoveBounds() == Window::MoveBounds::OwnerClient);
        CHECK(!w.IsMovable());
        CHECK(w.GetCloseOnEscape());
        CHECK(w.GetFollowOwner());
        CHECK(!w.IsCloseEnabled());
        CHECK(w.IsShowTitleText());
        w.SetShowTitleText(false);
        CHECK(!w.IsShowTitleText());
        w.SetShowTitleText(true);
        CHECK(w.IsShowTitleText());
        CHECK(!w.GetNonBlockingPresent());
        CHECK(!w.GetDisplayFramePacing());
        w.SetNonBlockingPresent(true);
        w.SetDisplayFramePacing(true);
        CHECK(w.GetNonBlockingPresent());
        CHECK(w.GetDisplayFramePacing());
        CHECK(w.GetDisplayRefreshHz() > 0.0);
        w.SetDisplayFramePacing(false);
        w.SetNonBlockingPresent(false);
        CHECK(!w.GetNonBlockingPresent());
        CHECK(!w.GetDisplayFramePacing());
        CHECK(w.GetPresentationState() == Window::PresentationState::Hidden);
        w.SetTransitionDurations(120, 180);
        CHECK(!w.IsTransitionActive());
        CHECK(w.GetPresentationProgress() == 1.0f);
        Label pointerProbe;
        pointerProbe.SetPointerCursors(LoadCursor(nullptr, IDC_HAND), LoadCursor(nullptr, IDC_SIZEWE), nullptr);
        CHECK(pointerProbe.GetPointerCursor(false) != nullptr);
    }

    {
        ListView lv;
        lv.SetItemCount(5);
        lv.SetCheckable(true);
        lv.SetMarqueeCheckSync(true);
        lv.SetSelectionMode(ListView::SelectionMode::Multi);
        lv.SetSelectedIndex(1);
        CHECK(lv.GetCheckedIndices() == std::vector<int>{ 1 });
        lv.SetSelectedIndex(2);
        CHECK(lv.GetCheckedIndices() == std::vector<int>{ 2 });
        lv.SelectAll();
        CHECK(lv.GetCheckedIndices().size() == 5);
        lv.ClearSelection();
        CHECK(lv.GetCheckedIndices().empty());
    }

    {
        TableView tv;
        tv.SetRowCount(5);
        tv.SetColumnCount(2);
        tv.SetCheckable(true);
        tv.SetMarqueeCheckSync(true);
        tv.SetSelectionMode(TableView::SelectionMode::Row);
        tv.SelectRow(1);
        CHECK(tv.GetCheckedRows() == std::vector<int>{ 1 });
        tv.SelectAll();
        CHECK(tv.GetCheckedRows().size() == 5);
        tv.ClearSelection();
        CHECK(tv.GetCheckedRows().empty());
    }

    {
        TableView tv;
        tv.SetCellLabelProvider(100, 1, [](int, int, Label&) {});
        tv.Arrange(Rect(0, 0, 320.0f, 120.0f));
        tv.SetScrollOffsetY(300.0f);
        const float before = tv.GetScrollOffsetY();
        tv.SelectRowNoScroll(0);
        CHECK(tv.GetCurrentRow() == 0);
        CHECK(fabs(tv.GetScrollOffsetY() - before) < 0.01f);
        tv.SetCurrentCellNoScroll(50, 0);
        CHECK(tv.GetCurrentRow() == 50);
        CHECK(fabs(tv.GetScrollOffsetY() - before) < 0.01f);
    }

    {
        TableView tv;
        tv.SetCellLabelProvider(100, 1, [](int, int, Label&) {});
        tv.SetHeaderHeight(24.0f);
        tv.SetRowHeight(20.0f);
        tv.Arrange(Rect(0.0f, 0.0f, 320.0f, 120.0f));

        auto hit = tv.HitTestCellAt(5.0f, 29.0f);
        CHECK(hit && hit.row == 0 && hit.col == 0);
        CHECK(!tv.HitTestCellAt(5.0f, 10.0f));   // header
        CHECK(!tv.HitTestCellAt(319.0f, 29.0f)); // vertical scrollbar

        tv.SetScrollOffsetY(200.0f);
        hit = tv.HitTestCellAt(5.0f, 29.0f);
        CHECK(hit && hit.row == 10 && hit.col == 0);
    }

    {
        TreeView tv;
        tv.AddRoot(L"a");
        auto b = tv.AddRoot(L"b");
        tv.SetCheckable(true);
        tv.SetMarqueeCheckSync(true);
        tv.SetSelectedNode(b);
        CHECK(tv.GetNodeCheckState(b) == TreeNode::CheckState::Checked);
        tv.ClearSelection();
        CHECK(tv.GetNodeCheckState(b) == TreeNode::CheckState::Unchecked);
    }
}

static void test_layout_rfc() {
    std::printf("布局 RFC：轨道 / 对齐 / justify\n");

    // 3x3 只放中间：空轨道仍存在，中间元素居中
    {
        GridLayout grid;
        grid.SetFillWidth(true);
        grid.SetFillHeight(true);
        grid.SetColumnStretch(0, 1.0f);
        grid.SetColumnStretch(2, 1.0f);
        grid.SetRowStretch(0, 1.0f);
        grid.SetRowStretch(2, 1.0f);
        CHECK(grid.GetColumnCount() == 3);
        CHECK(grid.GetRowCount() == 3);

        auto center = std::make_shared<ColumnBox>();
        center->SetWidth(100.0f);
        center->SetHeight(50.0f);
        grid.AddChild(center, 1, 1);
        grid.Measure(Size(300.0f, 200.0f));
        grid.Arrange(Rect(0, 0, 300.0f, 200.0f));
        CHECK(fabs(center->GetArrangedRect().x - 100.0f) < 0.01f);
        CHECK(fabs(center->GetArrangedRect().y - 75.0f) < 0.01f);
    }

    // 1x1 + 内容对齐
    {
        GridLayout grid;
        grid.SetFillWidth(true);
        grid.SetFillHeight(true);
        grid.SetHorizontalAlignment(GridLayout::Alignment::Center);
        grid.SetVerticalAlignment(GridLayout::Alignment::Center);
        auto child = std::make_shared<ColumnBox>();
        child->SetWidth(100.0f);
        child->SetHeight(50.0f);
        child->SetHorizontalStretchWeight(0.0f);
        child->SetVerticalStretchWeight(0.0f);
        grid.AddChild(child, 0, 0);
        grid.Measure(Size(300.0f, 200.0f));
        grid.Arrange(Rect(0, 0, 300.0f, 200.0f));
        CHECK(fabs(child->GetArrangedRect().x - 100.0f) < 0.01f);
        CHECK(fabs(child->GetArrangedRect().y - 75.0f) < 0.01f);
    }

    // Grid cell 内对齐：ProgressRing 之类不被强制拉满
    {
        GridLayout grid;
        grid.SetFillWidth(true);
        grid.SetFillHeight(true);
        grid.SetColumnStretch(0, 1.0f);
        grid.SetRowStretch(0, 1.0f);
        auto child = std::make_shared<ColumnBox>();
        child->SetWidth(100.0f);
        child->SetHeight(50.0f);
        grid.AddChild(child, 0, 0);
        grid.SetCellAlignment(0, 0, GridLayout::Alignment::Center, GridLayout::Alignment::Center);
        grid.Measure(Size(300.0f, 200.0f));
        grid.Arrange(Rect(0, 0, 300.0f, 200.0f));
        CHECK(fabs(child->GetArrangedRect().x - 100.0f) < 0.01f);
        CHECK(fabs(child->GetArrangedRect().y - 75.0f) < 0.01f);
    }

    // Arrange 不再触发子元素 Measure（含 cell 内对齐）
    {
        GridLayout grid;
        grid.SetColumnStretch(0, 1.0f);
        grid.SetRowStretch(0, 1.0f);
        auto child = std::make_shared<CountingElement>();
        grid.AddChild(child, 0, 0);
        grid.SetCellAlignment(0, 0, GridLayout::Alignment::Center, GridLayout::Alignment::Center);
        grid.Measure(Size(100.0f, 100.0f));
        const int before = child->measures;
        grid.Arrange(Rect(0, 0, 100.0f, 100.0f));
        CHECK(child->measures == before);
        CHECK(fabs(child->GetArrangedRect().x - 40.0f) < 0.01f);
        CHECK(fabs(child->GetArrangedRect().y - 40.0f) < 0.01f);
    }

    // Grid cell 约束下 wrap 文本按 cell 宽度折行
    {
        GridLayout grid;
        grid.SetColumnStretch(0, 1.0f);
        auto label = std::make_shared<Label>(L"a very long line that must wrap inside the cell");
        label->SetTextOverflow(Label::TextOverflow::Wrap);
        grid.AddChild(label, 0, 0);
        grid.Measure(Size(100.0f, 200.0f));
        CHECK(label->GetDesiredSize().height > 20.0f);
    }

    // FillWidth 的数据控件放在等宽 Grid 里，不能把整张 Grid 撑到两倍宽
    {
        GridLayout grid;
        grid.SetFillWidth(true);
        grid.SetColumnCount(2);
        grid.SetColumnStretch(0, 1.0f);
        grid.SetColumnStretch(1, 1.0f);
        auto left = std::make_shared<TableView>();
        left->SetFillWidth(true);
        left->SetHeight(120.0f);
        auto right = std::make_shared<TreeView>();
        right->SetFillWidth(true);
        right->SetHeight(120.0f);
        grid.AddChild(left, 0, 0);
        grid.AddChild(right, 0, 1);
        grid.Measure(Size(400.0f, 300.0f));
        CHECK(grid.GetDesiredSize().width <= 400.01f);
        CHECK(left->GetDesiredSize().width <= 200.01f);
        CHECK(right->GetDesiredSize().width <= 200.01f);
    }

    // 4×4 + 跨列的数据控件混排：Grid 必须按 656 的上限收敛，而不是让数据控件默认宽撑开
    {
        GridLayout grid;
        grid.SetFillWidth(true);
        grid.SetColumnCount(4);
        grid.SetRowCount(4);
        for (int c = 0; c < 4; ++c) grid.SetColumnStretch(c, 1.0f);
        for (int r = 0; r < 4; ++r) grid.SetRowStretch(r, 1.0f);
        auto table = std::make_shared<TableView>();
        table->SetFillWidth(true);
        table->SetHeight(120.0f);
        auto tree = std::make_shared<TreeView>();
        tree->SetFillWidth(true);
        tree->SetHeight(120.0f);
        auto bar = std::make_shared<BarChart>();
        bar->SetWidth(180.0f);
        bar->SetHeight(100.0f);
        grid.AddChild(bar, 0, 0, 1, 2);
        grid.AddChild(table, 1, 0, 1, 3);
        grid.AddChild(tree, 1, 3, 2, 1);
        grid.Measure(Size(656.0f, 380.0f));
        CHECK(grid.GetDesiredSize().width <= 656.01f);
    }

    // RowBox 主轴 justify + 交叉轴对齐
    {
        RowBox row;
        auto child = std::make_shared<ColumnBox>();
        child->SetWidth(100.0f);
        child->SetHeight(50.0f);
        row.AddChild(child);
        row.SetJustify(Justify::End);
        row.SetCrossAlign(LayoutAlignment::Center);
        row.Measure(Size(300.0f, 100.0f));
        row.Arrange(Rect(0, 0, 300.0f, 100.0f));
        CHECK(fabs(child->GetArrangedRect().x - 200.0f) < 0.01f);
        CHECK(fabs(child->GetArrangedRect().y - 25.0f) < 0.01f);
    }

    // ColumnBox 交叉轴对齐
    {
        ColumnBox col;
        auto child = std::make_shared<ColumnBox>();
        child->SetWidth(100.0f);
        child->SetHeight(50.0f);
        col.AddChild(child);
        col.SetCrossAlign(LayoutAlignment::Center);
        col.Measure(Size(300.0f, 100.0f));
        col.Arrange(Rect(0, 0, 300.0f, 100.0f));
        CHECK(fabs(child->GetArrangedRect().x - 100.0f) < 0.01f);
    }

    // Page 内容居中
    {
        Page page;
        page.SetPadding(10.0f);
        page.SetContentAlignment(LayoutAlignment::Center, LayoutAlignment::Center);
        auto child = std::make_shared<ColumnBox>();
        child->SetWidth(100.0f);
        child->SetHeight(50.0f);
        page.SetContent(child);
        page.Measure(Size(300.0f, 200.0f));
        page.Arrange(Rect(0, 0, 300.0f, 200.0f));
        CHECK(fabs(child->GetArrangedRect().x - 100.0f) < 0.01f);
        CHECK(fabs(child->GetArrangedRect().y - 75.0f) < 0.01f);
    }

    // Label 不再默认显示 "Label"
    {
        Label label;
        CHECK(label.GetText().empty());
    }

    // Label 的显式宽度也必须参与 Wrap 折行（Row/Column 交叉轴可能传 FLT_MAX）
    {
        Label label(L"这是一个必须按显式宽度换行的长文本，不能只在父级给有限宽度时才折行。");
        label.SetTextOverflow(Label::TextOverflow::Wrap);
        label.SetWidth(220.0f);
        const Size s = label.Measure(Size(FLT_MAX, FLT_MAX));
        CHECK(fabs(s.width - 220.0f) < 0.01f);
        CHECK(s.height > 30.0f);
    }

    // 富内容按钮不开 autoSize 时也必须先测量内容，否则子元素尺寸为 0
    {
        Button button;
        button.SetAutoSizeToText(false);
        button.SetWidth(190.0f);
        auto rich = std::make_shared<RowBox>();
        auto badge = std::make_shared<Label>(L"富文本");
        rich->AddChild(badge);
        button.SetContent(rich);
        button.Measure(Size(300.0f, 36.0f));
        button.Arrange(Rect(0, 0, 190.0f, 36.0f));
        CHECK(badge->GetArrangedRect().width > 1.0f);
    }

    // 有界 Row/Column 必须把有限主轴尺寸传给 Fill 子元素
    {
        RowBox row;
        auto rowChild = std::make_shared<MeasureProbe>();
        rowChild->SetFillWidth(true);
        row.AddChild(rowChild);
        row.Measure(Size(300.0f, 100.0f));
        CHECK(fabs(rowChild->lastWidth - 300.0f) < 0.01f);

        ColumnBox col;
        auto colChild = std::make_shared<MeasureProbe>();
        colChild->SetFillHeight(true);
        col.AddChild(colChild);
        col.Measure(Size(300.0f, 100.0f));
        CHECK(fabs(colChild->lastHeight - 100.0f) < 0.01f);
    }

    // PageHost 放在 Row 里时，必须用剩余宽度测量页面；否则 Wrap 文本会按极窄宽度折行
    {
        RowBox row;
        auto host = std::make_shared<PageHost>();
        auto page = std::make_shared<Page>();
        auto text = std::make_shared<Label>(L"这是一个很长很长的段落，用来检查 PageHost 在 Row 中是否拿到有限宽度，而不是按最小宽度把每个字都拆成一行。");
        text->SetTextOverflow(Label::TextOverflow::Wrap);
        page->SetContent(text);
        host->AddPage(page);
        row.AddChild(host);
        row.Measure(Size(800.0f, 600.0f));
        CHECK(text->GetDesiredSize().height < 100.0f);
        row.Arrange(Rect(0, 0, 800.0f, 600.0f));
        CHECK(host->GetArrangedRect().width > 700.0f);
        CHECK(text->GetArrangedRect().width > 700.0f);

        ColumnBox col;
        auto host2 = std::make_shared<PageHost>();
        auto page2 = std::make_shared<Page>();
        auto text2 = std::make_shared<Label>(L"这是另一个很长很长的段落，用来检查 PageHost 在 Column 中是否拿到有限高度。");
        text2->SetTextOverflow(Label::TextOverflow::Wrap);
        page2->SetContent(text2);
        host2->AddPage(page2);
        col.AddChild(host2);
        col.Measure(Size(600.0f, 500.0f));
        CHECK(text2->GetDesiredSize().height < 100.0f);
        col.Arrange(Rect(0, 0, 600.0f, 500.0f));
        CHECK(host2->GetArrangedRect().height > 400.0f);
    }

    // 空 Grid 也必须尊重显式宽高（不能因为没有子元素就塌成 0）
    {
        GridLayout grid;
        grid.SetWidth(123.0f);
        grid.SetHeight(45.0f);
        const Size s = grid.Measure(Size(300.0f, 300.0f));
        CHECK(fabs(s.width - 123.0f) < 0.01f);
        CHECK(fabs(s.height - 45.0f) < 0.01f);
    }

    // Grid 显式高度必须作为 cell 测量范围，不能“返回 100、子项按 200 排”
    {
        GridLayout grid;
        grid.SetHeight(100.0f);
        auto child = std::make_shared<ResponsiveProbe>();
        grid.AddChild(child, 0, 0);
        const Size s = grid.Measure(Size(200.0f, 600.0f));
        CHECK(fabs(s.height - 100.0f) < 0.01f);
        grid.Arrange(Rect(0, 0, 200.0f, 100.0f));
        CHECK(child->GetArrangedRect().height <= 100.01f);
    }

    // ScrollViewer：Arrange 不得重测内容（滚动条可见性在 Measure 已算好）
    {
        ScrollViewer sv;
        auto content = std::make_shared<CountingElement>();
        sv.SetContent(content);
        sv.Measure(Size(200.0f, 100.0f));
        const int before = content->measures;
        sv.Arrange(Rect(0, 0, 200.0f, 100.0f));
        CHECK(content->measures == before);
    }

    // 空内容容器也必须尊重显式尺寸
    {
        Card card;
        card.SetWidth(120.0f);
        card.SetHeight(80.0f);
        const Size cs = card.Measure(Size(300.0f, 300.0f));
        CHECK(fabs(cs.width - 120.0f) < 0.01f);
        CHECK(fabs(cs.height - 80.0f) < 0.01f);

        ScrollViewer sv;
        sv.SetWidth(130.0f);
        sv.SetHeight(90.0f);
        const Size ss = sv.Measure(Size(300.0f, 300.0f));
        CHECK(fabs(ss.width - 130.0f) < 0.01f);
        CHECK(fabs(ss.height - 90.0f) < 0.01f);
    }

    {
        Card card;
        card.SetWidth(200.0f);
        card.SetHeight(300.0f);
        auto content = std::make_shared<ColumnBox>();
        content->SetMargin(Thickness(0.0f, 40.0f, 0.0f, 40.0f));
        card.SetContent(content);
        card.Measure(Size(200.0f, 300.0f));
        card.Arrange(Rect(0, 0, 200.0f, 300.0f));
        CHECK(fabs(content->GetArrangedRect().y - 52.0f) < 0.01f);
        CHECK(fabs(content->GetArrangedRect().height - 196.0f) < 0.01f);
    }

    {
        TextBox box;
        box.SetPasswordMode(true);
        box.SetText(L"secret");
        box.SetWidth(200.0f);
        box.SetHeight(30.0f);
        box.Arrange(Rect(0, 0, 200.0f, 30.0f));
        CHECK(!box.IsPasswordRevealed());
        box.OnMouseDown(180.0f, 15.0f);
        box.OnMouseUp(180.0f, 15.0f);
        CHECK(box.IsPasswordRevealed());
        box.OnMouseDown(180.0f, 15.0f);
        box.OnMouseUp(180.0f, 15.0f);
        CHECK(!box.IsPasswordRevealed());
        box.SetPasswordRevealButtonVisible(false);
        box.OnMouseDown(180.0f, 15.0f);
        box.OnMouseUp(180.0f, 15.0f);
        CHECK(!box.IsPasswordRevealed());
    }

    // RadioGroup / SettingsList 的显式宽高必须进入 Measure
    {
        RadioGroup rg;
        rg.AddItem(L"A");
        rg.SetWidth(180.0f);
        rg.SetHeight(90.0f);
        const Size rs = rg.Measure(Size(400.0f, 300.0f));
        CHECK(fabs(rs.width - 180.0f) < 0.01f);
        CHECK(fabs(rs.height - 90.0f) < 0.01f);

        SettingsList settings;
        settings.SetWidth(170.0f);
        settings.SetHeight(80.0f);
        const Size ss = settings.Measure(Size(400.0f, 300.0f));
        CHECK(fabs(ss.width - 170.0f) < 0.01f);
        CHECK(fabs(ss.height - 80.0f) < 0.01f);
    }

    // TabView 的页签 Label 在 Arrange 阶段就完成布局，不能等 Draw 才摆
    {
        TabView tv;
        tv.AddTab(L"Tab", nullptr);
        tv.Measure(Size(300.0f, 200.0f));
        tv.Arrange(Rect(0, 0, 300.0f, 200.0f));
        auto label = tv.GetTabLabel(0);
        CHECK(label && label->GetArrangedRect().width > 0.0f);
    }

    // 可关闭 Tab 的 × 命中区必须能触发 TabCloseRequested
    {
        TabView tv;
        int closed = -1;
        tv.TabCloseRequested.connect([&closed](int index) { closed = index; });
        tv.AddTab(L"A", nullptr, true);
        tv.Measure(Size(300.0f, 200.0f));
        tv.Arrange(Rect(0, 0, 300.0f, 200.0f));
        tv.OnMouseDown(42.0f, 17.0f);
        CHECK(closed == 0);
    }

    // Expander 的显式宽高必须优先（动画期间 height_ 由折叠动画驱动）
    {
        Expander ex;
        ex.SetWidth(150.0f);
        ex.SetHeight(210.0f);
        const Size s = ex.Measure(Size(300.0f, 300.0f));
        CHECK(fabs(s.width - 150.0f) < 0.01f);
        CHECK(fabs(s.height - 210.0f) < 0.01f);
    }

    // Expander 初始折叠时也要测量一次内容，避免首次展开使用未测量的子控件尺寸
    {
        Expander collapsed(L"Test");
        auto content = std::make_shared<Label>(L"collapsed content");
        content->SetHeight(60.0f);
        collapsed.SetExpanded(false);
        collapsed.SetContent(content);
        for (int i = 0; i < 30; ++i) collapsed.UpdateAnimation(0.016f);
        collapsed.Measure(Size(300.0f, FLT_MAX));
        CHECK(content->GetDesiredSize().height > 0.0f);
        CHECK(collapsed.GetDesiredSize().height < 100.0f);
    }

    // Expander 动画只改变动画进度，不再把当前高度写进用户 height_
    {
        Expander ex(L"Test");
        auto content = std::make_shared<Label>(L"content");
        content->SetHeight(80.0f);
        ex.SetContent(content);
        ex.Measure(Size(300.0f, FLT_MAX));
        const float expandedH = ex.GetDesiredSize().height;
        CHECK(expandedH > 80.0f);
        CHECK(fabs(ex.GetHeight()) < 0.01f);

        ex.SetExpanded(false);
        for (int i = 0; i < 30; ++i) { ex.UpdateAnimation(0.016f); ex.Measure(Size(300.0f, FLT_MAX)); }
        CHECK(ex.GetDesiredSize().height < expandedH);
        CHECK(fabs(ex.GetHeight()) < 0.01f);

        ex.SetExpanded(true);
        for (int i = 0; i < 30; ++i) { ex.UpdateAnimation(0.016f); ex.Measure(Size(300.0f, FLT_MAX)); }
        CHECK(fabs(ex.GetDesiredSize().height - expandedH) < 0.01f);
        CHECK(fabs(ex.GetHeight()) < 0.01f);
        ex.RefreshChildren();
        bool hasContent = false;
        for (UIElement* child : ex.GetChildren()) if (child == content.get()) hasContent = true;
        CHECK(hasContent);
    }

    {
        const Color oldBg = Expander::Bg, oldBorder = Expander::Border;
        Expander a(L"A");
        a.SetColors(Color::FromArgb(255, 10, 20, 30), Color::FromArgb(255, 40, 50, 60),
            Color::FromArgb(255, 70, 80, 90), Color::FromArgb(255, 100, 110, 120),
            Color::FromArgb(255, 130, 140, 150));
        CHECK(Expander::Bg.ToD2D().r == oldBg.ToD2D().r &&
            Expander::Bg.ToD2D().g == oldBg.ToD2D().g &&
            Expander::Border.ToD2D().b == oldBorder.ToD2D().b);
    }

    {
        Button b(L"Font");
        FontSpec f;
        f.size = 27.0f;
        b.SetFont(f);
        auto lb = b.GetLabel();
        CHECK(lb != nullptr);
        CHECK(!lb->HasFontOverride());
        CHECK(fabs(lb->GetEffectiveFontSpec().size - 27.0f) < 0.01f);
        lb->ClearFont();
        CHECK(!lb->HasFontOverride());
        CHECK(fabs(lb->GetEffectiveFontSpec().size - 27.0f) < 0.01f);
    }

    {
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = 10;
        bi.bmiHeader.biHeight = 10;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HDC dc = GetDC(nullptr);
        HBITMAP hbmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (dc) ReleaseDC(nullptr, dc);
        CHECK(hbmp != nullptr && bits != nullptr);
        if (hbmp && bits) {
            auto img = Image::FromHBITMAP(hbmp, false);
            Label lb(L"Image");
            lb.SetImage(img);
            lb.SetImageFit(true);
            const Size noIcon = lb.Measure(Size(500.0f, 500.0f));
            lb.SetIcon(Icon::Close);
            const Size withIcon = lb.Measure(Size(500.0f, 500.0f));
            CHECK(fabs(noIcon.width - withIcon.width) < 0.01f);
            DeleteObject(hbmp);
        }
    }

    // ToggleSwitch：点击切换；拖动时 knob 跟随鼠标，松开按阈值切换
    {
        ToggleSwitch sw(false);
        sw.SetSize(50.0f, 24.0f);
        sw.Arrange(Rect(0, 0, 50.0f, 24.0f));
        sw.OnMouseDown(10.0f, 12.0f);
        sw.OnMouseUp(10.0f, 12.0f);
        CHECK(sw.IsOn());

        sw.OnMouseDown(40.0f, 12.0f);
        sw.OnMouseMove(-20.0f, 12.0f);
        sw.OnMouseUp(-20.0f, 12.0f);
        CHECK(!sw.IsOn());
    }

    // Slider：普通拖动跟手；点击轨道缓动；开启吸附时缓动吸附
    {
        Slider s;
        s.SetRange(0.0f, 100.0f);
        s.SetWidth(100.0f);
        s.Arrange(Rect(0, 0, 100.0f, 24.0f));
        s.SetValue(20.0f);
        for (int i = 0; i < 30; ++i) s.UpdateAnimation(1.0f / 60.0f);

        s.OnMouseDown(50.0f, 12.0f);
        CHECK(fabs(s.GetValue() - 50.0f) < 0.01f);
        CHECK(fabs(s.GetDisplayValue() - 50.0f) > 0.1f);   // 点击不是瞬移
        s.OnMouseMove(80.0f, 12.0f);
        CHECK(fabs(s.GetValue() - 80.0f) < 0.01f);
        CHECK(fabs(s.GetDisplayValue() - 80.0f) < 0.01f);  // 普通拖动跟手

        Slider snapped;
        snapped.SetRange(0.0f, 100.0f);
        snapped.SetWidth(100.0f);
        snapped.SetStep(25.0f);
        snapped.SetSnapToStep(true);
        snapped.Arrange(Rect(0, 0, 100.0f, 24.0f));
        snapped.OnMouseDown(60.0f, 12.0f);
        CHECK(fabs(snapped.GetValue() - 50.0f) < 0.01f);   // 吸附到 50
        CHECK(fabs(snapped.GetDisplayValue() - 50.0f) > 0.1f);  // 吸附不是瞬移
    }

    // 显式 Card/Page 高度必须进入 Measure，不能只按内容高度排
    {
        Card card;
        card.SetHeight(200.0f);
        auto content = std::make_shared<ColumnBox>();
        content->SetHeight(50.0f);
        card.SetContent(content);
        card.Measure(Size(400.0f, 400.0f));
        CHECK(fabs(card.GetDesiredSize().height - 200.0f) < 0.01f);
    }

    // MinHeight 必须进入 DesiredSize，不能 Measure 按 36、Arrange 再按 42；
    // 否则 Card 会按偏小的高度分配，最后一行直接穿过卡片底边。
    {
        auto card = std::make_shared<Card>();
        card->SetFillWidth(true);
        card->SetPadding(18.0f);
        auto column = std::make_shared<ColumnBox>();
        column->SetSpacing(8.0f);

        auto title = std::make_shared<Label>(L"确认与单次能力策略");
        title->SetFontSize(17.0f);
        column->AddChild(title);

        std::vector<std::shared_ptr<RowBox>> rows;
        for (int i = 0; i < 5; ++i) {
            auto row = std::make_shared<RowBox>();
            row->SetSpacing(12.0f);
            row->SetMinHeight(42.0f);
            auto text = std::make_shared<ColumnBox>();
            text->SetSpacing(2.0f);
            text->SetFillWidth(true);
            auto name = std::make_shared<Label>(L"策略开关");
            name->SetFontSize(14.0f);
            auto description = std::make_shared<Label>(L"说明文字");
            description->SetFontSize(11.5f);
            text->AddChild(name);
            text->AddChild(description);
            row->AddChild(text);
            auto toggle = std::make_shared<ToggleSwitch>(false);
            toggle->SetSize(48.0f, 24.0f);
            row->AddChild(toggle);
            column->AddChild(row);
            rows.push_back(row);
        }
        card->SetContent(column);

        const Size desired = card->Measure(Size(900.0f, FLT_MAX));
        card->Arrange(Rect(0.0f, 0.0f, 900.0f, desired.height));
        for (const auto& row : rows) {
            CHECK(fabs(row->GetDesiredSize().height - 42.0f) < 0.01f);
            CHECK(fabs(row->GetArrangedRect().height - 42.0f) < 0.01f);
        }
        const Rect last = rows.back()->GetArrangedRect();
        const Rect cardBounds = card->GetArrangedRect();
        CHECK(last.y + last.height <= cardBounds.y + cardBounds.height - 18.0f + 0.01f);
        CHECK(fabs(card->GetDesiredSize().height - (column->GetDesiredSize().height + 36.0f)) < 0.01f);
    }

    // 带标签 ToggleSwitch：SetSize 定义整个控件的外框，轨道保持独立尺寸；
    // RowBox 不能把外框宽度误当轨道宽度，挤掉标签或覆盖后续状态文本。
    {
        auto actions = std::make_shared<RowBox>();
        actions->SetSpacing(8.0f);
        actions->SetHeight(36.0f);
        auto run = std::make_shared<Button>(L"以所选权限运行");
        run->SetWidth(152.0f);
        run->SetHeight(36.0f);
        run->SetHorizontalStretchWeight(0.0f);
        auto clear = std::make_shared<Button>(L"清空结果");
        clear->SetWidth(104.0f);
        clear->SetHeight(36.0f);
        clear->SetHorizontalStretchWeight(0.0f);
        auto capture = std::make_shared<ToggleSwitch>(false);
        capture->SetSize(156.0f, 28.0f);
        capture->SetLabel(L"捕获 stdout/stderr");
        auto console = std::make_shared<ToggleSwitch>(false);
        console->SetSize(126.0f, 28.0f);
        console->SetLabel(L"弹出控制台");
        auto status = std::make_shared<Label>(L"选择权限并输入命令。");
        status->SetFillWidth(true);
        actions->AddChild(run);
        actions->AddChild(clear);
        actions->AddChild(capture);
        actions->AddChild(console);
        actions->AddChild(status);

        actions->Measure(Size(1000.0f, 36.0f));
        actions->Arrange(Rect(0.0f, 0.0f, 1000.0f, 36.0f));
        CHECK(fabs(capture->GetDesiredSize().width - 156.0f) < 0.01f);
        CHECK(fabs(capture->GetArrangedRect().width - 156.0f) < 0.01f);
        CHECK(fabs(capture->GetTrackRect().width - 50.0f) < 0.01f);
        CHECK(fabs(capture->GetTrackRect().height - 24.0f) < 0.01f);
        CHECK(capture->GetTrackRect().x + capture->GetTrackRect().width + 6.0f <
            capture->GetArrangedRect().x + capture->GetArrangedRect().width - 1.0f);
        CHECK(fabs(console->GetDesiredSize().width - 126.0f) < 0.01f);
        CHECK(fabs(console->GetTrackRect().width - 50.0f) < 0.01f);
        CHECK(console->GetTrackRect().x + console->GetTrackRect().width + 6.0f <
            console->GetArrangedRect().x + console->GetArrangedRect().width - 1.0f);
        CHECK(console->GetArrangedRect().x + 0.01f >= capture->GetArrangedRect().x +
            capture->GetArrangedRect().width + actions->GetSpacing());
        CHECK(status->GetArrangedRect().x + 0.01f >= console->GetArrangedRect().x +
            console->GetArrangedRect().width + actions->GetSpacing());

        // 未显式指定总宽时，带标签开关按自然宽度进入 Row。
        auto naturalRow = std::make_shared<RowBox>();
        auto natural = std::make_shared<ToggleSwitch>(false);
        natural->SetLabel(L"捕获 stdout/stderr");
        naturalRow->AddChild(natural);
        naturalRow->Measure(Size(FLT_MAX, 36.0f));
        naturalRow->Arrange(Rect(0.0f, 0.0f, naturalRow->GetDesiredSize().width, 36.0f));
        CHECK(natural->GetDesiredSize().width > 56.0f);
        CHECK(natural->GetArrangedRect().width > 56.0f);
        CHECK(fabs(natural->GetTrackRect().width - 50.0f) < 0.01f);

        auto customTrack = std::make_shared<ToggleSwitch>(false);
        customTrack->SetTrackSize(72.0f, 20.0f);
        customTrack->SetLabel(L"自定义轨道");
        customTrack->Measure(Size(FLT_MAX, FLT_MAX));
        customTrack->Arrange(Rect(0.0f, 0.0f, customTrack->GetDesiredSize().width,
            customTrack->GetDesiredSize().height));
        CHECK(fabs(customTrack->GetTrackRect().width - 72.0f) < 0.01f);
        CHECK(fabs(customTrack->GetTrackRect().height - 20.0f) < 0.01f);
    }

    // CheckBox 的 SetSize 同样只定义勾选框，不能被父布局误当成带标签控件的外框宽度。
    {
        auto row = std::make_shared<RowBox>();
        row->SetSpacing(8.0f);
        auto check = std::make_shared<CheckBox>(false);
        check->SetSize(20.0f);
        check->SetLabel(L"启用严格校验");
        auto status = std::make_shared<Label>(L"状态");
        status->SetFillWidth(true);
        row->AddChild(check);
        row->AddChild(status);

        row->Measure(Size(600.0f, 36.0f));
        row->Arrange(Rect(0.0f, 0.0f, 600.0f, 36.0f));
        CHECK(check->GetDesiredSize().width > 26.0f);
        CHECK(check->GetArrangedRect().width > 26.0f);
        CHECK(fabs(check->GetBoxSize() - 20.0f) < 0.01f);
        CHECK(fabs(check->GetBoxRect().width - 20.0f) < 0.01f);
        CHECK(status->GetArrangedRect().x + 0.01f >= check->GetArrangedRect().x +
            check->GetArrangedRect().width + row->GetSpacing());

        auto sized = std::make_shared<CheckBox>(true);
        sized->SetSize(18.0f);
        sized->SetWidth(140.0f);
        sized->SetHeight(28.0f);
        sized->SetLabel(L"限定外框宽度");
        sized->Measure(Size(500.0f, 100.0f));
        sized->Arrange(Rect(0.0f, 0.0f, 140.0f, 28.0f));
        CHECK(fabs(sized->GetDesiredSize().width - 140.0f) < 0.01f);
        CHECK(fabs(sized->GetDesiredSize().height - 28.0f) < 0.01f);
        CHECK(fabs(sized->GetBoxRect().width - 18.0f) < 0.01f);
    }
}

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "containers", test_containers },
        { "apply", test_apply },
        { "layout-sugar", test_layout_sugar },
        { "grid", test_grid_coords },
        { "data-views-menu", test_data_views_and_menu },
        { "factories-wrap", test_factories_and_wrap },
        { "dsl-pitfalls", test_dsl_pitfalls },
        { "fix-regressions", test_fix_regressions },
        { "api-feedback", test_api_feedback },
        { "layout-rfc", test_layout_rfc },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "core-layout");
}
