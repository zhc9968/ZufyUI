// ============================================================================
// tests/zufyui_tests.cpp —— ZufyUI 自检（编译期断言 + 运行期断言）
//
//   构建并运行：
//       powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1
//   退出码 0 = 全部通过；非 0 = 有断言失败（失败项会打印到 stdout）。
//
//   本测试默认**不创建可见窗口**（不需要 D2D / DComp / 消息循环），所以能在命令行 / CI 里直接跑。
//   UIThread 取消测试会创建一个**隐藏 dispatcher 窗口**；没有桌面会话时自动跳过。
//   覆盖：容器加子分派、空值过滤、布局快捷、Grid 坐标、数据视图与菜单构建糖、新工厂、Wrap、信号生命周期。
// ============================================================================
// 包含顺序刻意保持“WindowTool 在前”：它自己会 include ZufyUIWidgets.h，
// 所以这里不再手动包含 —— 这个测试同时验证 WindowTool 是否自洽。
#include "ZufyUIWindowTool.h"   // 无障碍提供程序：UIElement 析构要用其中的定义（ForgetAccessibleElement 等）
#include "ZufyUIDsl.h"
#include "ZufyUIInput.h"
#include "ZufyUIProfessional.h"
#include "ZufyUIDraw.h"
#include "ZufyUIVector.h"
#include <chrono>
#include <cstdio>
#include <future>
#include <latch>
#include <random>
#include <stdexcept>
#include <thread>

namespace d = ZufyUI::dsl;
using namespace ZufyUI;

static int g_pass = 0, g_fail = 0;

#define CHECK(expr)                                                              \
    do {                                                                         \
        if (expr) { ++g_pass; }                                                  \
        else { ++g_fail; std::printf("  [FAIL] %s:%d  %s\n", __FILE__, __LINE__, #expr); } \
    } while (0)

// ---------------------------------------------------------------------------
// 1) 编译期：容器能力探测（决定 Ref::add() / Ref::cell() 怎么分派）
// ---------------------------------------------------------------------------
static_assert(d::HasAddChild1<ColumnBox>::value,     "ColumnBox 应有单参 AddChild");
static_assert(d::HasAddChild1<RowBox>::value,        "RowBox 应有单参 AddChild");
static_assert(!d::HasAddChild1<GridLayout>::value,   "GridLayout 没有单参 AddChild");
static_assert(d::HasGridAddChild<GridLayout>::value, "GridLayout 应有带坐标 AddChild");
static_assert(!d::HasGridAddChild<ColumnBox>::value, "ColumnBox 不是网格容器");
static_assert(d::HasAddPage<PageHost>::value,        "PageHost 应有 AddPage");
static_assert(!d::HasAddChild1<PageHost>::value,     "PageHost 没有 AddChild");
static_assert(d::HasAddChild1<Label>::value,         "Label 有单参 AddChild（内联子控件）");
static_assert(!d::HasAddChild1<TableView>::value,    "TableView 没有单参 AddChild");

// ---------------------------------------------------------------------------
// 2) 编译期：WindowApp 的 root() 泛化（A1）与 chrome / hidden（A2）
// ---------------------------------------------------------------------------
template<class T> using RootRet = decltype(std::declval<d::WindowApp&>().root(std::declval<d::Ref<T>>()));
static_assert(std::is_same_v<RootRet<ColumnBox>,  d::WindowApp&>, "root(Col) 应可用");
static_assert(std::is_same_v<RootRet<RowBox>,     d::WindowApp&>, "root(Row) 应可用");
static_assert(std::is_same_v<RootRet<GridLayout>, d::WindowApp&>, "root(Grid) 应可用");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().hidden()), d::WindowApp&>,
              "hidden() 应存在");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().titleBar(std::declval<d::Ref<Label>>())), d::WindowApp&>,
              "titleBar(Ref<T>) 应可用");

// Ref<Derived> 不能一步隐式转成 shared_ptr<Base> —— 这正是 A1 的根因，锁死它防止回归。
static_assert(!std::is_convertible_v<d::Ref<RowBox>, std::shared_ptr<Layout>>,
              "Ref<Derived> → shared_ptr<Base> 需要两次用户定义转换，必须由专门重载解决");

// ---------------------------------------------------------------------------
// 2b) 编译期：WindowApp 扩面（B6）与可移动（A5）、Ref::apply（B5）
// ---------------------------------------------------------------------------
static_assert(std::is_move_constructible_v<d::WindowApp>,    "WindowApp 应可移动（A5）");
static_assert(std::is_move_assignable_v<d::WindowApp>,       "WindowApp 应可移动赋值（A5）");
static_assert(!std::is_copy_constructible_v<d::WindowApp>,   "WindowApp 仍不可拷贝");

static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().minSize(1, 1)), d::WindowApp&>,     "minSize");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().position(1, 1)), d::WindowApp&>,    "position");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().frameRateLimit(60)), d::WindowApp&>, "frameRateLimit");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().useAppTheme(true)), d::WindowApp&>, "useAppTheme");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().dropTarget(true)), d::WindowApp&>,  "dropTarget");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().titleBarVisible(true)), d::WindowApp&>, "titleBarVisible");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().showTitleText(true)), d::WindowApp&>, "showTitleText");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().menuBarInTitleBar(true)), d::WindowApp&>, "menuBarInTitleBar");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().icon(nullptr, nullptr)), d::WindowApp&>, "icon");
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().theme(std::declval<const Theme&>())), d::WindowApp&>, "theme");
// 窗口信号（成员指针形式，覆盖 Window::Closed 等 8 个裸信号成员）
static_assert(std::is_same_v<decltype(std::declval<d::WindowApp&>().on<&Window::Closed>([]{})), d::WindowApp&>, "on<&Window::Closed>");

// ---------------------------------------------------------------------------
// 3) 运行期：容器 / 加子 / 空值过滤
// ---------------------------------------------------------------------------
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

template<class Pred>
static bool PumpUntil(Pred pred, int timeoutMs = 3000) {
    const DWORD start = GetTickCount();
    while ((int)(GetTickCount() - start) < timeoutMs) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (pred()) return true;
        const int elapsed = (int)(GetTickCount() - start);
        const DWORD wait = (DWORD)max(1, min(5, timeoutMs - elapsed));
        MsgWaitForMultipleObjects(0, nullptr, FALSE, wait, QS_ALLINPUT);
    }
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return pred();
}

static void PumpFor(int milliseconds) {
    const DWORD start = GetTickCount();
    for (;;) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        const int elapsed = (int)(GetTickCount() - start);
        if (elapsed >= milliseconds) break;
        const DWORD wait = (DWORD)max(1, min(5, milliseconds - elapsed));
        MsgWaitForMultipleObjects(0, nullptr, FALSE, wait, QS_ALLINPUT);
    }
}

static void test_async_edge_cases() {
    std::printf("Async edge cases: no dispatcher / throwing callbacks\n");
    const HWND savedWindow = detail::g_uiDispatcherWindow;
    const std::thread::id savedThread = detail::g_uiThreadId;
    detail::g_uiDispatcherWindow = nullptr;
    detail::g_uiThreadId = std::thread::id();

    {
        std::atomic<int> progressCalls{ 0 };
        std::atomic<bool> completed{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress progress) {
                for (int i = 0; i < 100; ++i) progress.Report((float)i / 100.0f);
                return 1;
            },
            [&](int) { completed = true; },
            {},
            [&](float, const std::wstring&) { progressCalls.fetch_add(1); });
        CHECK(task->Wait());
        CHECK(!completed.load());
        CHECK(progressCalls.load() == 0);
    }

    detail::g_uiDispatcherWindow = savedWindow;
    detail::g_uiThreadId = savedThread;
    detail::InitializeUIThread();

    {
        std::atomic<bool> callbackEntered{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress) { return 2; },
            [&](int) {
                callbackEntered = true;
                throw std::runtime_error("callback");
            });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return callbackEntered.load(); }));
        CHECK(task->GetStatus() == AsyncTaskStatus::Completed);
    }

    {
        std::atomic<bool> progressEntered{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress progress) { progress.Report(0.5f); return 3; },
            [](int) {},
            {},
            [&](float, const std::wstring&) {
                progressEntered = true;
                throw std::runtime_error("progress");
            });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return progressEntered.load(); }));
        CHECK(task->GetStatus() == AsyncTaskStatus::Completed);
    }
}

static void test_viewcore_list_example() {
    std::printf("ViewCore: scroll axis / recycle pool / fetch flow\n");

    {
        viewcore::ScrollAxis axis;
        axis.SetMetrics(400.0f, 1000.0f * 20.0f);
        axis.ScrollTo(2000.0f);
        axis.offset = axis.target;
        auto range = axis.VisibleRange(20.0f, 20.0f, 1000);
        CHECK(!range.empty());
        CHECK(range.first == 99);
        CHECK(range.last == 121);
        axis.EnsureVisible(0.0f, 20.0f);
        CHECK(axis.target == 0.0f);
        axis.SetMetrics(400.0f, 100.0f);
        CHECK(axis.maxOffset == 0.0f);
        CHECK(axis.offset == 0.0f);
    }

    {
        int created = 0, released = 0;
        viewcore::RecyclePool<Label> pool(
            [&]() { ++created; return std::make_shared<Label>(L"row"); },
            [&](Label* label) { ++released; label->SetParent(nullptr); },
            2);
        auto a = pool.Acquire();
        auto b = pool.Acquire();
        CHECK(created == 2);
        pool.Release(a);
        pool.Release(b);
        CHECK(released == 2);
        auto c = pool.Acquire();
        CHECK(created == 2);
        pool.Release(c);
        pool.Trim(0);
        CHECK(pool.IdleCount() == 0);
        CHECK(released == 3);
    }

    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }
    {
        viewcore::FetchFlow<std::vector<int>> flow;
        std::atomic<bool> ready{ false };
        flow.Start(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress) {
                return std::vector<int>{ 10, 20, 30 };
            },
            [&](std::vector<int> rows) {
                CHECK(rows.size() == 3);
                CHECK(rows[1] == 20);
                ready = true;
            });
        CHECK(flow.Wait());
        CHECK(PumpUntil([&]() { return ready.load(); }));
        CHECK(flow.GetState() == viewcore::FetchState::Ready);
    }

    {
        ListView lv;
        lv.SetItemCount(10);
        lv.AddItem(L"virtual-add");
        CHECK(lv.GetItemCount() == 11);
        CHECK(lv.GetItemText(10) == L"virtual-add");
        lv.RemoveItem(10);
        CHECK(lv.GetItemCount() == 10);

        lv.SetItemProvider(200000, [](int i) { return L"??? " + std::to_wstring(i); });
        CHECK(lv.GetItemCount() == 200000);
        CHECK(lv.GetItemText(1234) == L"??? 1234");
        detail::InitializeUIThread();
        ListView asyncList;
        asyncList.SetWidth(300.0f); asyncList.SetHeight(200.0f);
        asyncList.Arrange(Rect(0, 0, 300.0f, 200.0f));
        asyncList.SetAsyncItemProvider(1000, [](int first, int count, AsyncCancelToken, AsyncProgress) {
            ListView::AsyncRowBatch batch;
            batch.first = first;
            for (int i = first; i < first + count; ++i) {
                wchar_t buf[64]; swprintf(buf, 64, L"async %d", i); batch.rows.push_back(buf);
            }
            return batch;
        });
        asyncList.RefreshChildren();
        CHECK(PumpUntil([&]() { return asyncList.GetItemText(0) == L"async 0"; }));

        ListView asyncRich;
        asyncRich.SetWidth(300.0f); asyncRich.SetHeight(200.0f);
        asyncRich.Arrange(Rect(0, 0, 300.0f, 200.0f));
        asyncRich.SetAsyncLabelProvider(1000, [](int first, int count, AsyncCancelToken, AsyncProgress) {
            AsyncLabelBatch batch;
            batch.first = first;
            for (int i = first; i < first + count; ++i) {
                ViewLabelData d;
                LabelRun r; r.text = L"rich " + std::to_wstring(i);
                r.color = Color::FromArgb(255, 255, 0, 0);
                d.runs.push_back(r);
                d.icon = Icon::Close;
                batch.rows.push_back(std::move(d));
            }
            return batch;
        });
        asyncRich.RefreshChildren();
        CHECK(PumpUntil([&]() { return asyncRich.GetItemText(0) == L"rich 0"; }));
        asyncRich.RefreshChildren();
        bool asyncRichFound = false;
        for (UIElement* e : asyncRich.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"rich 0" && lb->HasRichText() && lb->GetIcon() == Icon::Close)
                asyncRichFound = lb->GetDesiredSize().width > 0.0f && lb->GetDesiredSize().height > 0.0f;
        }
        CHECK(asyncRichFound);

        TableView asyncTable;
        asyncTable.SetWidth(400.0f); asyncTable.SetHeight(200.0f);
        asyncTable.SetAsyncCellLabelProvider(1000, 2, [](int first, int count, AsyncCancelToken, AsyncProgress) {
            AsyncCellBatch batch;
            batch.first = first; batch.cols = 2;
            for (int r = first; r < first + count; ++r) {
                std::vector<ViewLabelData> row;
                for (int c = 0; c < 2; ++c) {
                    ViewLabelData d;
                    LabelRun run; run.text = L"cell " + std::to_wstring(r) + L"," + std::to_wstring(c);
                    d.runs.push_back(run);
                    d.icon = Icon::Close;
                    row.push_back(std::move(d));
                }
                batch.rows.push_back(std::move(row));
            }
            return batch;
        });
        asyncTable.Arrange(Rect(0, 0, 400.0f, 200.0f));
        asyncTable.RefreshChildren();
        CHECK(PumpUntil([&]() { return asyncTable.GetItemText(0, 0) == L"cell 0,0"; }));
        asyncTable.RefreshChildren();
        bool asyncCellFound = false;
        for (UIElement* e : asyncTable.GetChildren()) {
            auto* lb = dynamic_cast<Label*>(e);
            if (lb && lb->GetText() == L"cell 0,0" && lb->HasRichText() && lb->GetIcon() == Icon::Close)
                asyncCellFound = lb->GetDesiredSize().width > 0.0f && lb->GetDesiredSize().height > 0.0f;
        }
        CHECK(asyncCellFound);

        TreeView asyncTree;
        asyncTree.SetColumnCount(1);
        asyncTree.AddRoot(L"raw");
        asyncTree.SetAsyncNodeLabelProvider([](int first, int count, AsyncCancelToken, AsyncProgress) {
            AsyncCellBatch batch;
            batch.first = first; batch.cols = 1;
            for (int i = first; i < first + count; ++i) {
                ViewLabelData d;
                LabelRun run; run.text = L"node " + std::to_wstring(i);
                d.runs.push_back(run);
                d.icon = Icon::Close;
                batch.rows.push_back({ std::move(d) });
            }
            return batch;
        });
        asyncTree.Arrange(Rect(0, 0, 300.0f, 200.0f));
        asyncTree.RefreshChildren();
        bool asyncNodeFound = false;
        CHECK(PumpUntil([&]() {
            asyncTree.RefreshChildren();
            for (UIElement* e : asyncTree.GetChildren()) {
                auto* lb = dynamic_cast<Label*>(e);
                if (lb && lb->GetText() == L"node 0" && lb->HasRichText() && lb->GetIcon() == Icon::Close) {
                    asyncNodeFound = lb->GetDesiredSize().width > 0.0f && lb->GetDesiredSize().height > 0.0f;
                    return true;
                }
            }
            return false;
        }));
        CHECK(asyncNodeFound);

        lv.SetItemCount(1000);
        CHECK(lv.GetItemCount() == 1000);
        CHECK(lv.GetItemCount() == 1000);
    }
}

static void test_virtual_label_stress() {
    std::printf("Virtual label providers: sync / async stress\n");
    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }
    const int rounds = 24;

    {
        ListView lv;
        lv.SetWidth(360.0f); lv.SetHeight(240.0f);
        lv.Arrange(Rect(0, 0, 360.0f, 240.0f));
        lv.SetItemLabelProvider(200000, [](int i, Label& lb) {
            LabelRun a; a.text = L"row "; a.color = Color::FromArgb(255, 0, 120, 212);
            LabelRun b; b.text = std::to_wstring(i); b.color = Color::FromArgb(255, 220, 40, 40);
            lb.SetRichText({ a, b });
            lb.SetIcon((i & 1) ? Icon::Folder : Icon::Save);
        });
        for (int i = 0; i < rounds; ++i) {
            lv.ScrollToItem((i * 7919) % 200000);
            lv.UpdateAnimation(1.0f);
            lv.RefreshChildren();
            CHECK(!lv.GetChildren().empty());
        }
    }

    {
        ListView lv;
        lv.SetWidth(360.0f); lv.SetHeight(240.0f);
        lv.Arrange(Rect(0, 0, 360.0f, 240.0f));
        lv.SetAsyncLabelProvider(50000, [](int first, int count, AsyncCancelToken token, AsyncProgress) {
            AsyncLabelBatch batch;
            batch.first = first;
            for (int i = first; i < first + count; ++i) {
                if (token.IsCancellationRequested()) break;
                ViewLabelData d;
                LabelRun a; a.text = L"async "; a.color = Color::FromArgb(255, 0, 120, 212);
                LabelRun b; b.text = std::to_wstring(i);
                d.runs = { a, b };
                d.icon = (i & 1) ? Icon::Folder : Icon::Save;
                batch.rows.push_back(std::move(d));
            }
            return batch;
        });
        for (int i = 0; i < rounds; ++i) {
            const int target = (i * 997) % 50000;
            lv.ScrollToItem(target);
            lv.UpdateAnimation(1.0f);
            lv.RefreshChildren();
            CHECK(PumpUntil([&]() {
                lv.RefreshChildren();
                return lv.GetItemText(target).rfind(L"async ", 0) == 0;
            }));
        }
    }

    {
        TableView tv;
        tv.SetWidth(420.0f); tv.SetHeight(220.0f);
        tv.SetCellLabelProvider(100000, 4, [](int r, int c, Label& lb) {
            LabelRun a; a.text = L"c" + std::to_wstring(c) + L" ";
            a.color = Color::FromArgb(255, 0, 120, 212);
            LabelRun b; b.text = std::to_wstring(r);
            b.color = Color::FromArgb(255, 220, 40, 40);
            lb.SetRichText({ a, b });
            lb.SetIcon((c & 1) ? Icon::Folder : Icon::Save);
        });
        tv.Arrange(Rect(0, 0, 420.0f, 220.0f));
        for (int i = 0; i < rounds; ++i) {
            tv.ScrollToCell((i * 7919) % 100000, i & 3);
            tv.UpdateAnimation(1.0f);
            tv.RefreshChildren();
            CHECK(!tv.GetChildren().empty());
        }
    }

    {
        TableView tv;
        tv.SetWidth(420.0f); tv.SetHeight(220.0f);
        tv.SetAsyncCellLabelProvider(50000, 4, [](int first, int count, AsyncCancelToken token, AsyncProgress) {
            AsyncCellBatch batch;
            batch.first = first; batch.cols = 4;
            for (int r = first; r < first + count; ++r) {
                if (token.IsCancellationRequested()) break;
                std::vector<ViewLabelData> row;
                for (int c = 0; c < 4; ++c) {
                    ViewLabelData d;
                    LabelRun a; a.text = L"a" + std::to_wstring(c) + L" ";
                    LabelRun b; b.text = std::to_wstring(r);
                    d.runs = { a, b };
                    d.icon = (c & 1) ? Icon::Folder : Icon::Save;
                    row.push_back(std::move(d));
                }
                batch.rows.push_back(std::move(row));
            }
            return batch;
        });
        tv.Arrange(Rect(0, 0, 420.0f, 220.0f));
        for (int i = 0; i < rounds; ++i) {
            const int target = (i * 997) % 50000;
            tv.ScrollToCell(target, 0);
            tv.UpdateAnimation(1.0f);
            tv.RefreshChildren();
            CHECK(PumpUntil([&]() {
                tv.RefreshChildren();
                return tv.GetItemText(target, 0).rfind(L"a0 ", 0) == 0;
            }));
        }
    }

    {
        TreeView tv;
        tv.SetColumnCount(2);
        for (int i = 0; i < 400; ++i) tv.AddRoot(L"root " + std::to_wstring(i));
        tv.SetNodeLabelProvider([](const std::shared_ptr<TreeNode>& node, int c, Label& lb) {
            if (c == 0 && node && !node->children.empty()) lb.SetIcon(Icon::Folder);
            else lb.SetIcon(Icon::Save);
        });
        tv.SetWidth(420.0f); tv.SetHeight(220.0f);
        tv.Arrange(Rect(0, 0, 420.0f, 220.0f));
        for (int i = 0; i < rounds; ++i) {
            tv.ScrollToNode(tv.GetRootAt(i % 400));
            tv.UpdateAnimation(1.0f);
            tv.RefreshNodeLabels();
            tv.RefreshChildren();
            CHECK(!tv.GetChildren().empty());
        }
    }

    {
        TreeView tv;
        tv.SetColumnCount(1);
        for (int i = 0; i < 400; ++i) tv.AddRoot(L"root " + std::to_wstring(i));
        tv.SetAsyncNodeLabelProvider([](int first, int count, AsyncCancelToken token, AsyncProgress) {
            AsyncCellBatch batch;
            batch.first = first; batch.cols = 1;
            for (int i = first; i < first + count; ++i) {
                if (token.IsCancellationRequested()) break;
                ViewLabelData d;
                LabelRun a; a.text = L"n"; a.color = Color::FromArgb(255, 0, 120, 212);
                LabelRun b; b.text = std::to_wstring(i);
                d.runs = { a, b };
                d.icon = Icon::Save;
                batch.rows.push_back({ std::move(d) });
            }
            return batch;
        });
        tv.SetWidth(420.0f); tv.SetHeight(220.0f);
        tv.Arrange(Rect(0, 0, 420.0f, 220.0f));
        for (int i = 0; i < rounds; ++i) {
            tv.RefreshChildren();
            CHECK(PumpUntil([&]() {
                tv.RefreshChildren();
                for (UIElement* e : tv.GetChildren()) {
                    auto* lb = dynamic_cast<Label*>(e);
                    if (lb && lb->HasRichText()) return true;
                }
                return false;
            }));
        }
    }
}

static void test_async_runtime() {
    std::printf("Async runtime / cancel / progress / lifetime\n");
    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }
    const auto uiThread = std::this_thread::get_id();

    {
        std::promise<int> result;
        auto done = result.get_future();
        std::mutex orderMutex;
        std::vector<int> order;
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress progress) {
                progress.Report(0.25f, L"quarter");
                progress.Report(0.75f, L"three quarters");
                return 42;
            },
            [&](int value) {
                std::lock_guard<std::mutex> lock(orderMutex);
                order.push_back(2);
                CHECK(std::this_thread::get_id() == uiThread);
                result.set_value(value);
            },
            [](std::exception_ptr) { CHECK(false); },
            [&](float, const std::wstring&) {
                std::lock_guard<std::mutex> lock(orderMutex);
                order.push_back(1);
                CHECK(std::this_thread::get_id() == uiThread);
            });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return done.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready; }));
        CHECK(done.get() == 42);
        CHECK(task->GetStatus() == AsyncTaskStatus::Completed);
        std::lock_guard<std::mutex> lock(orderMutex);
        CHECK(!order.empty() && order.back() == 2);
        CHECK(std::is_sorted(order.begin(), order.end()));
    }

    {
        std::shared_ptr<int> owner = std::make_shared<int>(1);
        std::atomic<bool> progressSeen{ false };
        std::atomic<bool> completed{ false };
        auto task = RunAsync<int>(AsyncOwner(owner),
            [](AsyncCancelToken, AsyncProgress progress) {
                progress.Report(0.5f, L"owner-drop");
                return 5;
            },
            [&](int) { completed = true; },
            {},
            [&](float, const std::wstring&) {
                progressSeen = true;
                owner.reset();
            });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return progressSeen.load(); }));
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        CHECK(progressSeen.load());
        CHECK(!completed.load());
    }

    {
        std::atomic<bool> called{ false };
        auto task = RunAsync<int>(
            [](AsyncCancelToken, AsyncProgress) { return 3; },
            [&](int value) { called = (value == 3); });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return called.load(); }));
        CHECK(task->GetStatus() == AsyncTaskStatus::Completed);
    }

    {
        std::latch started(1);
        std::atomic<bool> success{ false }, failed{ false }, canceled{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [&](AsyncCancelToken token, AsyncProgress) {
                started.count_down();
                const DWORD begin = GetTickCount();
                while ((GetTickCount() - begin) < 2000) {
                    if (token.IsCancellationRequested()) return 0;
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                return 7;
            },
            [&](int) { success = true; },
            [&](std::exception_ptr) { failed = true; },
            {},
            [&]() { canceled = true; });
        started.wait();
        CHECK(task->Cancel());
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return canceled.load() || failed.load() || success.load(); }));
        CHECK(canceled.load());
        CHECK(!success.load());
        CHECK(!failed.load());
        CHECK(task->GetStatus() == AsyncTaskStatus::Canceled);
    }

    {
        std::atomic<bool> failed{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress) -> int { throw std::runtime_error("boom"); },
            [](int) { CHECK(false); },
            [&](std::exception_ptr error) {
                CHECK(error != nullptr);
                failed = true;
            });
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return failed.load(); }));
        CHECK(task->GetStatus() == AsyncTaskStatus::Failed);
    }

    {
        std::latch started(1);
        std::latch release(1);
        std::atomic<bool> completed{ false };
        auto owner = std::make_shared<int>(1);
        auto task = RunAsync<int>(AsyncOwner(owner),
            [&](AsyncCancelToken, AsyncProgress) {
                started.count_down();
                release.wait();
                return 99;
            },
            [&](int) { completed = true; });
        started.wait();
        owner.reset();
        release.count_down();
        CHECK(task->Wait());
        PumpUntil([&]() { return task->GetStatus() != AsyncTaskStatus::Running; });
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        CHECK(!completed.load());
        CHECK(task->GetStatus() == AsyncTaskStatus::Completed);
    }

    {
        std::latch gate(1);
        std::mt19937 rng((unsigned)GetTickCount64() ^ (unsigned)(uintptr_t)&rng);
        std::vector<std::shared_ptr<AsyncTask<int>>> tasks;
        std::array<std::atomic<int>, 20> calls{};
        std::vector<bool> canceled(20);
        for (int i = 0; i < 20; ++i) {
            calls[i].store(0);
            canceled[i] = (rng() & 1u) != 0;
            tasks.push_back(RunAsync<int>(AsyncOwner{},
                [&, i](AsyncCancelToken token, AsyncProgress progress) {
                    gate.wait();
                    for (int step = 0; step < 20; ++step) {
                        if (token.IsCancellationRequested()) return i;
                        progress.Report((float)step / 20.0f);
                        std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    }
                    return i;
                },
                [&, i](int value) { CHECK(value == i); calls[i].fetch_add(1); },
                [&](std::exception_ptr) { CHECK(false); },
                {},
                [&, i]() { calls[i].fetch_add(100); }));
        }
        for (int i = 0; i < 20; ++i) if (canceled[i]) tasks[i]->Cancel();
        gate.count_down();
        for (auto& task : tasks) CHECK(task->Wait());
        CHECK(PumpUntil([&]() {
            for (int i = 0; i < 20; ++i) {
                const int expected = canceled[i] ? 100 : 1;
                if (calls[i].load() != expected) return false;
            }
            return true;
        }));
        for (int i = 0; i < 20; ++i) {
            CHECK(tasks[i]->GetStatus() == (canceled[i] ? AsyncTaskStatus::Canceled : AsyncTaskStatus::Completed));
            CHECK(calls[i].load() == (canceled[i] ? 100 : 1));
        }
    }
}

static void test_async_randomized() {
    std::printf("Async randomized callbacks / cancellation / owners\n");
    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }

    constexpr int kTasks = 40;
    std::latch gate(1);
    std::mt19937 rng((unsigned)GetTickCount64() ^ (unsigned)(uintptr_t)&rng ^ 0xA5A5F00Du);
    std::array<std::shared_ptr<AsyncTask<int>>, kTasks> tasks;
    std::array<std::shared_ptr<int>, kTasks> owners;
    std::array<std::atomic<int>, kTasks> success{};
    std::array<std::atomic<int>, kTasks> canceled{};
    std::array<std::atomic<int>, kTasks> failed{};
    std::array<bool, kTasks> wasCanceled{};
    std::array<bool, kTasks> ownerAlive{};

    for (int i = 0; i < kTasks; ++i) {
        success[i].store(0);
        canceled[i].store(0);
        failed[i].store(0);
        wasCanceled[i] = (rng() & 1u) != 0;
        ownerAlive[i] = (rng() % 4u) != 0;
        owners[i] = std::make_shared<int>(i);
        tasks[i] = RunAsync<int>(AsyncOwner(owners[i]),
            [&, i](AsyncCancelToken token, AsyncProgress progress) {
                gate.wait();
                for (int step = 0; step < 8; ++step) {
                    if (token.IsCancellationRequested()) return i;
                    progress.Report((float)step / 8.0f, std::to_wstring(i));
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                return i;
            },
            [&, i](int value) { CHECK(value == i); success[i].fetch_add(1); },
            [&, i](std::exception_ptr) { failed[i].fetch_add(1); CHECK(false); },
            {},
            [&, i]() { canceled[i].fetch_add(1); });
        if (wasCanceled[i]) tasks[i]->Cancel();
        if (!ownerAlive[i]) owners[i].reset();
    }
    gate.count_down();
    for (auto& task : tasks) CHECK(task->Wait());

    CHECK(PumpUntil([&]() {
        for (int i = 0; i < kTasks; ++i) {
            const int expectedSuccess = (!wasCanceled[i] && ownerAlive[i]) ? 1 : 0;
            const int expectedCanceled = (wasCanceled[i] && ownerAlive[i]) ? 1 : 0;
            if (success[i].load() != expectedSuccess) return false;
            if (canceled[i].load() != expectedCanceled) return false;
            if (failed[i].load() != 0) return false;
        }
        return true;
    }));
    for (int i = 0; i < kTasks; ++i) {
        CHECK(tasks[i]->GetStatus() == (wasCanceled[i] ? AsyncTaskStatus::Canceled : AsyncTaskStatus::Completed));
        CHECK(success[i].load() == ((!wasCanceled[i] && ownerAlive[i]) ? 1 : 0));
        CHECK(canceled[i].load() == ((wasCanceled[i] && ownerAlive[i]) ? 1 : 0));
        CHECK(failed[i].load() == 0);
    }
}

static void test_async_stress() {
    std::printf("Async stress: 1000 randomized tasks / 20 waves\n");
    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }

    constexpr int kBatch = 50;
    constexpr int kWaves = 20;
    std::mt19937 rng((unsigned)GetTickCount64() ^ (unsigned)(uintptr_t)&rng ^ 0xC0FFEEu);
    for (int wave = 0; wave < kWaves; ++wave) {
        std::latch gate(1);
        std::array<std::shared_ptr<AsyncTask<int>>, kBatch> tasks;
        std::array<std::shared_ptr<int>, kBatch> owners;
        std::array<std::atomic<int>, kBatch> success{};
        std::array<std::atomic<int>, kBatch> canceled{};
        std::array<std::atomic<int>, kBatch> failed{};
        std::array<bool, kBatch> cancelIt{};
        std::array<bool, kBatch> throwIt{};
        std::array<bool, kBatch> ownerAlive{};
        std::array<int, kBatch> steps{};

        for (int i = 0; i < kBatch; ++i) {
            success[i].store(0);
            canceled[i].store(0);
            failed[i].store(0);
            cancelIt[i] = (rng() % 4u) == 0;
            throwIt[i] = (rng() % 7u) == 0;
            ownerAlive[i] = (rng() % 5u) != 0;
            steps[i] = 1 + (int)(rng() % 8u);
            owners[i] = std::make_shared<int>(wave * kBatch + i);
            tasks[i] = RunAsync<int>(AsyncOwner(owners[i]),
                [&, i](AsyncCancelToken token, AsyncProgress progress) {
                    gate.wait();
                    if (throwIt[i]) throw std::runtime_error("stress");
                    for (int step = 0; step < steps[i]; ++step) {
                        if (token.IsCancellationRequested()) return i;
                        progress.Report((float)step / (float)steps[i], std::to_wstring(i));
                        std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    }
                    return i;
                },
                [&, i](int value) { CHECK(value == i); success[i].fetch_add(1); },
                [&, i](std::exception_ptr) { failed[i].fetch_add(1); },
                {},
                [&, i]() { canceled[i].fetch_add(1); });
            if (cancelIt[i]) tasks[i]->Cancel();
            if (!ownerAlive[i]) owners[i].reset();
        }
        gate.count_down();
        for (auto& task : tasks) CHECK(task->Wait());
        CHECK(PumpUntil([&]() {
            for (int i = 0; i < kBatch; ++i) {
                const int expectedSuccess = (!cancelIt[i] && !throwIt[i] && ownerAlive[i]) ? 1 : 0;
                const int expectedCanceled = (cancelIt[i] && ownerAlive[i]) ? 1 : 0;
                const int expectedFailed = (!cancelIt[i] && throwIt[i] && ownerAlive[i]) ? 1 : 0;
                if (success[i].load() != expectedSuccess) return false;
                if (canceled[i].load() != expectedCanceled) return false;
                if (failed[i].load() != expectedFailed) return false;
            }
            return true;
        }));
        for (int i = 0; i < kBatch; ++i) {
            const AsyncTaskStatus expected = cancelIt[i] ? AsyncTaskStatus::Canceled
                : (throwIt[i] ? AsyncTaskStatus::Failed : AsyncTaskStatus::Completed);
            CHECK(tasks[i]->GetStatus() == expected);
        }
    }
}

static void test_async_cancel_race() {
    std::printf("Async cancel/completion race (1000)\n");
    detail::InitializeUIThread();
    if (!detail::g_uiDispatcherWindow) {
        std::printf("  [skip] UI dispatcher unavailable\n");
        return;
    }
    int races = 0;
    for (int i = 0; i < 1000; ++i) {
        std::atomic<bool> success{ false };
        std::atomic<bool> canceled{ false };
        auto task = RunAsync<int>(AsyncOwner{},
            [](AsyncCancelToken, AsyncProgress) { return 1; },
            [&](int) { success = true; },
            [](std::exception_ptr) { CHECK(false); },
            {},
            [&]() { canceled = true; });
        const bool requested = task->Cancel();
        CHECK(task->Wait());
        CHECK(PumpUntil([&]() { return success.load() || canceled.load(); }));
        if (requested && success.load()) ++races;
        CHECK(!(requested && success.load()));
        CHECK(success.load() != canceled.load());
    }
    CHECK(races == 0);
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
    }
}

struct SignalProbe : Label {
    int total = 0;
    SignalProbe() : Label(L"signal-probe") {}
    void Add(int v) { total += v; }
};

static void test_signal_lifetime() {
    std::printf("信号生命周期 / ConnectWeak\n");

    static_assert(!std::is_copy_constructible_v<ZSignal<>>, "ZSignal must not be copyable");
    static_assert(!std::is_move_constructible_v<ZSignal<>>, "ZSignal must not be movable");
    static_assert(std::is_base_of_v<ConnectionOwner, Button>, "Button must be a ConnectionOwner");
    static_assert(std::is_base_of_v<ConnectionOwner, Window>, "Window must be a ConnectionOwner");

    {
        ZSignal<> sig;
        int calls = 0;
        auto b = std::make_shared<Button>();
        b->Connect(sig, [&calls]() { ++calls; });
        sig.Fire();
        CHECK(calls == 1);
        b.reset();
        sig.Fire();
        CHECK(calls == 1);
    }

    {
        ZSignal<int> sig;
        auto p = std::make_shared<SignalProbe>();
        auto weakConn = ConnectWeak(p, sig, &SignalProbe::Add);
        sig.Fire(2);
        CHECK(p->total == 2);

        auto freeConn = Connect(p.get(), sig, &SignalProbe::Add);
        sig.Fire(3);
        CHECK(p->total == 8);
        freeConn.disconnect();
        CHECK(!freeConn.isConnected());
        sig.Fire(4);
        CHECK(p->total == 12);

        weakConn.disconnect();
        CHECK(!weakConn.isConnected());
        sig.Fire(5);
        CHECK(p->total == 12);

        auto weakRef = ConnectWeak(p, sig, [](SignalProbe& self, int v) { self.total += v; });
        sig.Fire(6);
        CHECK(p->total == 18);
        auto moved = std::move(weakRef);
        CHECK(!weakRef.isConnected());
        CHECK(moved.isConnected());
        moved.disconnect();
        sig.Fire(7);
        CHECK(p->total == 18);

        p.reset();
        sig.Fire(8);
        CHECK(!p);
    }

    {
        ZSignal<int> sig;
        auto p = std::make_shared<SignalProbe>();
        int observed = 0;
        auto conn = Connect(p.get(), sig, [&observed](int v) { observed += v; });
        sig.Fire(2);
        CHECK(observed == 2);
        auto copy = conn;
        conn.disconnect();
        CHECK(!copy.isConnected());
        sig.Fire(3);
        CHECK(observed == 2);
        p.reset();
    }

    {
        Connection dangling;
        {
            ZSignal<int> sig;
            dangling = sig.connect([](int) {});
            CHECK(dangling.isConnected());
        }
        CHECK(!dangling.isConnected());
        dangling.disconnect();
    }

    {
        Window w;
        ZSignal<> sig;
        int calls = 0;
        w.Connect(sig, [&calls]() { ++calls; });
        sig.Fire();
        CHECK(calls == 1);
    }

    {
        auto btn = d::ZBtn(L"dsl-signal");
        int calls = 0;
        btn.on(btn->Clicked, [&calls]() { ++calls; });
        btn->Clicked.Fire();
        CHECK(calls == 1);
    }

    {
        auto app = d::ZApp();
        int closed = 0;
        app.on<&Window::Closed>([&closed]() { ++closed; });
        app.window().Closed.Fire();
        CHECK(closed == 1);
    }
}

static void test_signal_reentrancy_and_exception() {
    std::printf("信号重入 / 槽异常\n");

    {
        ZSignal<int> sig;
        std::vector<int> order;
        sig.connect([&](int v) {
            order.push_back(v);
            if (v == 1) sig.Fire(2);
        });
        sig.connect([&](int v) {
            order.push_back(v * 10);
        });
        sig.Fire(1);
        CHECK(order.size() == 4);
        CHECK(order[0] == 1);
        CHECK(order[1] == 2);
        CHECK(order[2] == 20);
        CHECK(order[3] == 10);
    }

    {
        ZSignal<> sig;
        int after = 0;
        bool caught = false;
        auto throwing = sig.connect([]() { throw std::runtime_error("slot"); });
        sig.connect([&]() { ++after; });
        try {
            sig.Fire();
        } catch (const std::runtime_error&) {
            caught = true;
        }
        CHECK(caught);
        CHECK(after == 0);                 // exception stops later slots
        throwing.disconnect();
        sig.Fire();                        // depth guard restored
        CHECK(after == 1);
    }
}

static void test_signal_threading() {
    std::printf("信号线程 / 取消 / 弱引用保活\n");

    {
        ZSignal<int> sig;
        auto p = std::make_shared<SignalProbe>();
        std::promise<int> got;
        auto future = got.get_future();
        ConnectWeak(p, sig, [&](SignalProbe*, int v) {
            got.set_value(v);
        }, ConnectionThread::NewThread);
        sig.Fire(5);
        CHECK(future.wait_for(std::chrono::seconds(2)) == std::future_status::ready);
        CHECK(future.get() == 5);

        p.reset();
        sig.Fire(6);   // weak receiver gone; detached task must no-op
    }

    {
        ZSignal<int> sig;
        auto p = std::make_shared<SignalProbe>();
        std::latch started(1);
        std::latch release(1);
        std::promise<void> finished;
        auto done = finished.get_future();
        ConnectWeak(p, sig, [&](SignalProbe*, int) {
            started.count_down();
            release.wait();
            finished.set_value();
        }, ConnectionThread::NewThread);
        sig.Fire(1);
        started.wait();

        std::weak_ptr<SignalProbe> weak = p;
        p.reset();
        CHECK(!weak.expired());            // slot holds a shared_ptr while running
        release.count_down();
        CHECK(done.wait_for(std::chrono::seconds(2)) == std::future_status::ready);
        for (int i = 0; i < 200 && !weak.expired(); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        CHECK(weak.expired());
    }

    {
        detail::InitializeUIThread();
        if (!detail::g_uiDispatcherWindow) {
            std::printf("  [skip] UI dispatcher unavailable\n");
            return;
        }

        ZSignal<> sig;
        auto p = std::make_shared<Button>();
        int calls = 0;
        auto conn = p->Connect(sig, [&]() { ++calls; }, ConnectionThread::UIThread);

        std::promise<void> posted;
        auto postedFuture = posted.get_future();
        std::thread worker([&]() {
            sig.Fire();
            posted.set_value();
        });
        postedFuture.wait();
        worker.join();

        conn.disconnect();
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        CHECK(calls == 0);                 // queued task sees alive == false
    }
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

static void test_style_layers_v2() {
    std::printf("StyleProvider v2：资源 / 模板 / 状态三层\n");
    CHECK(std::fabs(Theme::Light().surfaceOpacity - 0.40f) < 0.001f);
    CHECK(std::fabs(Theme::Dark().surfaceOpacity - 0.40f) < 0.001f);
    CHECK(std::fabs(Theme::HighContrast().surfaceOpacity - 1.0f) < 0.001f);
    ThemeManager::SetLightAppTheme();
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

static void test_community_flyout() {
    std::printf("Community Flyout：定位 / 输入路由 / 嵌套 / Pin / 生命周期 / 富提示\n");
    RECT work{ -1200, 0, 0, 900 };
    RECT anchor{ -100, 800, -40, 840 };
    FlyoutPlacement side = FlyoutPlacement::Bottom;
    RECT placed = detail::PlaceFlyout(
        anchor, SIZE{ 320, 240 }, work, side, FlyoutAlignment::Center, 6);
    CHECK(placed.left >= work.left && placed.top >= work.top &&
        placed.right <= work.right && placed.bottom <= work.bottom);
    CHECK(side == FlyoutPlacement::Top);
    side = FlyoutPlacement::Right;
    placed = detail::PlaceFlyout(
        anchor, SIZE{ 1500, 1200 }, work, side, FlyoutAlignment::End, 0);
    CHECK(EqualRect(&placed, &work));

    Window owner;
    CHECK(owner.Create(640, 400, L"Flyout test"));
    owner.SetRootLayout(std::make_shared<ColumnBox>());
    auto anchorButton = std::make_shared<Button>(L"Open");
    anchorButton->SetWidth(120.0f);
    anchorButton->SetHeight(36.0f);
    owner.GetRootColumnBox()->AddChild(anchorButton);
    owner.Show();
    owner.RenderNowSync();
    int ownerTicks = 0;
    auto ownerTick = owner.HoverTick.connect([&] { ++ownerTicks; });
    CHECK(PumpUntil([&] { return ownerTicks > 0; }, 1500));
    ownerTick.disconnect();

    auto clickAnchor = [&](bool right = false) {
        const Rect r = anchorButton->GetArrangedRect();
        const float scale = owner.GetDpiScale() / 96.0f;
        const LPARAM point = MAKELPARAM(
            lround((r.x + r.width * 0.5f) * scale),
            lround((r.y + r.height * 0.5f) * scale));
        SendMessageW(owner.GetHwnd(), WM_MOUSEMOVE,
            right ? MK_RBUTTON : MK_LBUTTON, point);
        SendMessageW(owner.GetHwnd(),
            right ? WM_RBUTTONDOWN : WM_LBUTTONDOWN,
            right ? MK_RBUTTON : MK_LBUTTON, point);
        SendMessageW(owner.GetHwnd(),
            right ? WM_RBUTTONUP : WM_LBUTTONUP, 0, point);
    };
    auto clickOwnerAt = [&](float x, float y) {
        const float scale = owner.GetDpiScale() / 96.0f;
        const LPARAM point = MAKELPARAM(lround(x * scale), lround(y * scale));
        SendMessageW(owner.GetHwnd(), WM_MOUSEMOVE, 0, point);
        SendMessageW(owner.GetHwnd(), WM_LBUTTONDOWN, MK_LBUTTON, point);
        SendMessageW(owner.GetHwnd(), WM_LBUTTONUP, 0, point);
    };

    auto panel = std::make_shared<Flyout>();
    auto inside = std::make_shared<TextBox>();
    inside->SetText(L"value");
    inside->SetWidth(180.0f);
    panel->SetContent(inside);
    panel->SetTrigger(FlyoutTrigger::Manual);
    panel->SetAnimationDuration(0);
    panel->SetPinnable(true);
    anchorButton->SetFlyout(panel);
    CHECK(anchorButton->GetFlyout() == panel);

    CHECK(panel->Show());
    CHECK(panel->IsOpen());
    HWND first = panel->GetHwnd();
    CHECK(first && IsWindowVisible(first));
    CHECK(GetWindow(first, GW_OWNER) == owner.GetHwnd());
    CHECK(inside->GetWindow() != nullptr);
    CHECK(inside->GetWindow() && inside->GetWindow()->GetHwnd() == first);
    CHECK(inside->GetArrangedRect().width > 0.0f);

    panel->SetPinned(true);
    CHECK(panel->IsPinned());
    CHECK(GetWindow(first, GW_OWNER) == nullptr);
    CHECK((GetWindowLongPtrW(first, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0);
    panel->SetPinned(false);
    CHECK(!panel->IsPinned());
    CHECK(GetWindow(first, GW_OWNER) == owner.GetHwnd());
    CHECK((GetWindowLongPtrW(first, GWL_EXSTYLE) & WS_EX_TOPMOST) == 0);
    panel->Hide();
    CHECK(!panel->IsOpen());
    CHECK(panel->Show());
    CHECK(panel->IsOpen() && panel->GetHwnd() != nullptr);
    CHECK(inside->GetWindow() != nullptr);
    CHECK(inside->GetArrangedRect().width > 0.0f);
    panel->Hide();
    CHECK(PumpUntil([&] { return !IsWindow(first); }));

    // 外部点击关闭必须真正经过 GlobalMouseDown；Pin 后外部点击不得误关。
    CHECK(panel->Show());
    clickOwnerAt(560.0f, 260.0f);
    CHECK(PumpUntil([&] { return !panel->IsOpen(); }));
    CHECK(panel->Show());
    panel->SetPinned(true);
    clickOwnerAt(560.0f, 260.0f);
    PumpFor(40);
    CHECK(panel->IsOpen() && panel->IsPinned());
    // 标题栏关闭按钮即使已 Pin 也必须关闭面板。
    if (HWND popupHwnd = panel->GetHwnd()) {
        RECT client{};
        CHECK(GetClientRect(popupHwnd, &client));
        const float scale = owner.GetDpiScale() / 96.0f;
        const LPARAM closePoint = MAKELPARAM(
            client.right - lround(37.0f * scale), lround(35.0f * scale));
        SendMessageW(popupHwnd, WM_MOUSEMOVE, 0, closePoint);
        SendMessageW(popupHwnd, WM_LBUTTONDOWN, MK_LBUTTON, closePoint);
        SendMessageW(popupHwnd, WM_LBUTTONUP, 0, closePoint);
        CHECK(PumpUntil([&] { return !panel->IsOpen(); }));
        CHECK(!panel->IsPinned());
    }
    panel->Hide();

    // Click / RightClick 必须经过主窗口真实输入路由，而不是只测 Show()。
    panel->SetTrigger(FlyoutTrigger::Click);
    clickAnchor();
    CHECK(PumpUntil([&] { return panel->IsOpen(); }));
    clickAnchor();
    CHECK(PumpUntil([&] { return !panel->IsOpen(); }));
    panel->SetTrigger(FlyoutTrigger::RightClick);
    clickAnchor(true);
    CHECK(PumpUntil([&] { return panel->IsOpen(); }));
    panel->Hide();

    // Hover 延迟打开；鼠标移走后必须关闭；点击只确认预览，不应立刻反向关闭。
    {
        auto& probe = detail::GetInputTestProbe();
        probe = { true, {}, owner.GetHwnd(), false };
        const Rect r = anchorButton->GetArrangedRect();
        const float scale = owner.GetDpiScale() / 96.0f;
        POINT clientPoint{
            lround((r.x + r.width * 0.5f) * scale),
            lround((r.y + r.height * 0.5f) * scale) };
        ClientToScreen(owner.GetHwnd(), &clientPoint);
        probe.cursor = clientPoint;
        panel->SetTrigger(FlyoutTrigger::Hover);
        panel->SetOpenDelay(50);
        panel->SetCloseDelay(40);
        panel->SetOpenOnClick(false);
        POINT local = clientPoint;
        ScreenToClient(owner.GetHwnd(), &local);
        UIElement* hoverHit = owner.HitTestElementDIP(
            owner.ScreenPxToDipX(local.x), owner.ScreenPxToDipY(local.y));
        while (hoverHit && hoverHit != anchorButton.get()) hoverHit = hoverHit->GetParent();
        CHECK(hoverHit == anchorButton.get());
        SendMessageW(owner.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(local.x, local.y));
        CHECK(PumpUntil([&] { return panel->IsOpen(); }, 1200));

        RECT ownerClient{};
        GetClientRect(owner.GetHwnd(), &ownerClient);
        POINT away{ ownerClient.right - 30, ownerClient.bottom - 30 };
        ClientToScreen(owner.GetHwnd(), &away);
        probe.cursor = away;
        ScreenToClient(owner.GetHwnd(), &away);
        SendMessageW(owner.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(away.x, away.y));
        CHECK(PumpUntil([&] { return !panel->IsOpen(); }, 1200));

        panel->SetOpenDelay(500);
        panel->SetOpenOnClick(true);
        clickAnchor();
        CHECK(PumpUntil([&] { return panel->IsOpen(); }, 1200));
        HWND preview = panel->GetHwnd();
        clickAnchor();
        PumpFor(40);
        CHECK(panel->IsOpen() && panel->GetHwnd() == preview);
        panel->Hide();
        panel->SetOpenOnClick(false);
        panel->SetOpenDelay(300);
        panel->SetCloseDelay(400);
        probe.enabled = false;
    }

    // 真实鼠标按下标题区：越过拖拽阈值后自动 Pin，并随鼠标移动窗口。
    {
        auto& probe = detail::GetInputTestProbe();
        panel->SetTrigger(FlyoutTrigger::Manual);
        panel->SetDraggable(true);
        CHECK(panel->Show());
        HWND dragHwnd = panel->GetHwnd();
        RECT before{};
        CHECK(dragHwnd && GetWindowRect(dragHwnd, &before));
        const float scale = owner.GetDpiScale() / 96.0f;
        POINT from{
            before.left + lround(55.0f * scale),
            before.top + lround(35.0f * scale) };
        probe = { true, from, owner.GetHwnd(), false };
        const int downX = lround(55.0f * scale), downY = lround(35.0f * scale);
        SendMessageW(dragHwnd, WM_MOUSEMOVE, 0, MAKELPARAM(downX, downY));
        SendMessageW(dragHwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(downX, downY));
        probe.leftDown = true;
        probe.cursor = { from.x + lround(18.0f * scale),
            from.y + lround(14.0f * scale) };
        // 拖动由鼠标消息直接驱动：不等待 16ms 定时器也必须立即移动。
        SendMessageW(dragHwnd, WM_MOUSEMOVE, MK_LBUTTON,
            MAKELPARAM(downX + lround(18.0f * scale), downY + lround(14.0f * scale)));
        RECT immediate{};
        CHECK(GetWindowRect(dragHwnd, &immediate));
        CHECK(immediate.left != before.left || immediate.top != before.top);
        PumpFor(45);
        probe.cursor = { from.x + lround(48.0f * scale),
            from.y + lround(32.0f * scale) };
        PumpFor(55);
        SendMessageW(dragHwnd, WM_LBUTTONUP, 0, MAKELPARAM(downX, downY));
        probe.leftDown = false;
        PumpFor(35);
        RECT after{};
        CHECK(GetWindowRect(dragHwnd, &after));
        CHECK(panel->IsOpen() && panel->IsPinned());
        CHECK(after.left != before.left || after.top != before.top);
        if (panel->IsOpen()) panel->Hide();
        probe.enabled = false;
    }
    panel->SetTrigger(FlyoutTrigger::Manual);

    RichToolTip rich;
    rich.title = L"Connection";
    rich.description = L"Edit the address";
    rich.shortcut = L"F4";
    rich.openDelay = 60;
    rich.closeDelay = 40;
    rich.fadeDuration = 0;
    anchorButton->SetToolTip(L"Fallback");
    anchorButton->SetRichToolTip(rich);
    CHECK(anchorButton->HasRichToolTip());
    {
        auto& probe = detail::GetInputTestProbe();
        probe = { true, {}, owner.GetHwnd(), false };
        const Rect r = anchorButton->GetArrangedRect();
        const float scale = owner.GetDpiScale() / 96.0f;
        POINT anchorPoint{
            lround((r.x + r.width * 0.5f) * scale),
            lround((r.y + r.height * 0.5f) * scale) };
        ClientToScreen(owner.GetHwnd(), &anchorPoint);
        probe.cursor = anchorPoint;
        POINT local = anchorPoint;
        ScreenToClient(owner.GetHwnd(), &local);
        SendMessageW(owner.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(local.x, local.y));
        CHECK(PumpUntil([&] { return !owner.GetOwnedWindows().empty(); }, 1200));
        const auto owned = owner.GetOwnedWindows();
        CHECK(owned.size() == 1);
        if (owned.size() == 1) {
            const HWND tip = owned[0]->GetHwnd();
            CHECK(tip && IsWindowVisible(tip));
            CHECK((GetWindowLongPtrW(tip, GWL_EXSTYLE) &
                (WS_EX_NOACTIVATE | WS_EX_TRANSPARENT)) ==
                (WS_EX_NOACTIVATE | WS_EX_TRANSPARENT));
        }
        RECT client{};
        GetClientRect(owner.GetHwnd(), &client);
        POINT away{ client.right - 30, client.bottom - 30 };
        ClientToScreen(owner.GetHwnd(), &away);
        probe.cursor = away;
        ScreenToClient(owner.GetHwnd(), &away);
        SendMessageW(owner.GetHwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(away.x, away.y));
        CHECK(PumpUntil([&] { return owner.GetOwnedWindows().empty(); }, 1200));
        probe.enabled = false;
    }
    anchorButton->ClearRichToolTip();
    CHECK(!anchorButton->HasRichToolTip());
    CHECK(anchorButton->GetToolTip() == L"Fallback");
    anchorButton->SetFlyout(nullptr);
    CHECK(anchorButton->GetFlyout() == nullptr);

    // PathPicker 的常量透明度交互浮层连续开合：每次都是新的可见窗口，
    // 关闭后不残留旧 HWND，也不存在第二次打开停在淡入态的状态。
    {
        auto picker = std::make_shared<PathPicker>(
            L"flyout.pathpicker", PathPicker::Mode::OpenFile, L"选择文件");
        owner.GetRootColumnBox()->AddChild(picker);
        owner.RenderNowSync();
        picker->ShowDropFlyout();
        CHECK(picker->IsDropFlyoutOpen());
        HWND firstPicker = picker->GetDropFlyout() ? picker->GetDropFlyout()->GetHwnd() : nullptr;
        CHECK(firstPicker && IsWindowVisible(firstPicker));
        picker->HideDropFlyout();
        CHECK(PumpUntil([&] { return !picker->IsDropFlyoutOpen() && !IsWindow(firstPicker); }));
        picker->ShowDropFlyout();
        CHECK(picker->IsDropFlyoutOpen());
        HWND secondPicker = picker->GetDropFlyout() ? picker->GetDropFlyout()->GetHwnd() : nullptr;
        CHECK(secondPicker && secondPicker != firstPicker && IsWindowVisible(secondPicker));
        picker->HideDropFlyout();
        CHECK(PumpUntil([&] { return !picker->IsDropFlyoutOpen() && !IsWindow(secondPicker); }));
        owner.GetRootColumnBox()->RemoveChild(picker);
    }
    owner.ForceClose();
    PumpFor(20);

    // 嵌套 Flyout：Esc 逐层关闭、关闭后恢复焦点、反复重开不残留旧窗口。
    {
        Window parent;
        CHECK(parent.Create(640, 400, L"Flyout lifecycle"));
        parent.SetRootLayout(std::make_shared<ColumnBox>());
        auto trigger = std::make_shared<Button>(L"Open");
        trigger->SetWidth(120.0f);
        trigger->SetHeight(36.0f);
        parent.GetRootColumnBox()->AddChild(trigger);
        parent.Show();
        parent.RenderNowSync();
        parent.FocusElement(trigger.get());

        auto outer = std::make_shared<Flyout>();
        auto inner = std::make_shared<Flyout>();
        auto next = std::make_shared<Button>(L"Next");
        auto editor = std::make_shared<TextBox>();
        outer->SetContent(next);
        trigger->SetFlyout(outer);
        next->SetFlyout(inner);
        inner->SetContent(editor);
        inner->SetPinnable(true);
        outer->SetAnimationDuration(0);
        inner->SetAnimationDuration(0);

        CHECK(outer->Show());
        if (auto popup = next->GetWindow()) popup->FocusElement(next.get());
        CHECK(inner->Show());
        HWND child = inner->GetHwnd();
        CHECK(child && GetWindow(child, GW_OWNER) == outer->GetHwnd());
        CHECK(editor->GetWindow() && editor->GetWindow()->GetHwnd() == child);
        SendMessageW(child, WM_KEYDOWN, VK_ESCAPE, 0);
        CHECK(PumpUntil([&] { return !inner->IsOpen(); }));
        CHECK(outer->IsOpen());
        CHECK(next->GetWindow() && next->GetWindow()->GetFocusedElement() == next.get());
        SendMessageW(outer->GetHwnd(), WM_KEYDOWN, VK_ESCAPE, 0);
        CHECK(PumpUntil([&] { return !outer->IsOpen(); }));
        CHECK(parent.GetFocusedElement() == trigger.get());
        PumpFor(20);
        CHECK(!IsWindow(child));

        int closedCount = 0;
        auto closed = inner->Closed.connect([&] { ++closedCount; });
        for (int round = 1; round <= 3; ++round) {
            CHECK(outer->Show());
            CHECK(inner->Show());
            HWND h = inner->GetHwnd();
            CHECK(h && GetWindow(h, GW_OWNER) == outer->GetHwnd());
            inner->SetPinned(true);
            CHECK(inner->IsPinned() && GetWindow(h, GW_OWNER) == nullptr);
            CHECK((GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0);
            inner->SetPinned(false);
            CHECK(!inner->IsPinned() && GetWindow(h, GW_OWNER) == outer->GetHwnd());
            CHECK((GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOPMOST) == 0);
            outer->Hide();
            inner->Hide();
            PumpFor(20);
            CHECK(closedCount == round && !IsWindow(h));
            CHECK(!editor->GetWindow() && !editor->GetParent());
        }

        CHECK(outer->Show());
        CHECK(inner->Show());
        inner->SetPinned(true);
        HWND pinned = inner->GetHwnd();
        CHECK(inner->IsPinned() && GetWindow(pinned, GW_OWNER) == nullptr);
        outer->Hide();
        CHECK(inner->IsOpen());
        parent.Minimize();
        PumpFor(40);
        CHECK(IsWindowVisible(pinned));
        parent.ForceClose();
        CHECK(PumpUntil([&] { return !inner->IsOpen() && !IsWindow(pinned); }));
        CHECK(closedCount == 4 && !inner->IsPinned());
        CHECK(!editor->GetWindow() && !editor->GetParent());
        closed.disconnect();
    }

    // 锚点被移出树并销毁后，已打开面板必须自行失效，不得保留悬垂 anchor。
    {
        Window orphanOwner;
        CHECK(orphanOwner.Create(480, 300, L"Flyout orphan"));
        orphanOwner.SetRootLayout(std::make_shared<ColumnBox>());
        auto trigger = std::make_shared<Button>(L"Temporary");
        trigger->SetWidth(120.0f);
        trigger->SetHeight(36.0f);
        orphanOwner.GetRootColumnBox()->AddChild(trigger);
        auto orphan = std::make_shared<Flyout>();
        auto orphanContent = std::make_shared<Label>(L"Panel");
        orphan->SetContent(orphanContent);
        orphan->SetTrigger(FlyoutTrigger::Manual);
        orphan->SetAnimationDuration(0);
        trigger->SetFlyout(orphan);
        orphanOwner.Show();
        orphanOwner.RenderNowSync();
        CHECK(orphan->Show());
        int orphanTicks = 0;
        auto orphanTick = orphanContent->GetWindow()
            ? orphanContent->GetWindow()->HoverTick.connect([&] { ++orphanTicks; })
            : Connection{};
        PumpFor(50);
        CHECK(orphanTicks > 0);
        orphanOwner.GetRootColumnBox()->RemoveChild(trigger);
        CHECK(trigger.use_count() == 1);
        std::weak_ptr<Button> triggerWeak = trigger;
        trigger.reset();
        CHECK(triggerWeak.expired());
        CHECK(PumpUntil([&] { return !orphan->IsOpen(); }));
        orphanTick.disconnect();
        orphanOwner.ForceClose();
        PumpFor(20);
    }
}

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

    wchar_t tempDir[MAX_PATH]{};
    wchar_t tempFile[MAX_PATH]{};
    CHECK(GetTempPathW(MAX_PATH, tempDir) > 0);
    CHECK(GetTempFileNameW(tempDir, L"zui", 0, tempFile) != 0);
    const std::wstring missingPath = std::wstring(tempDir) + L"zufyui_missing_path_404.txt";
    path.SetFilesystemValidation(true);
    path.SetPath(missingPath);
    CHECK(path.GetValidationError() == PathPicker::ValidationError::NotFound);
    CHECK(path.GetValidationMessage() == L"路径不存在");
    path.SetPath(tempDir);
    CHECK(path.GetValidationError() == PathPicker::ValidationError::TypeMismatch);
    CHECK(path.GetValidationMessage() == L"目标不是文件");
    path.SetMode(PathPicker::Mode::Folder);
    CHECK(path.IsValid() && path.GetValidationMessage().empty());
    HANDLE file = CreateFileW(tempFile, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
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
    DeleteFileW(tempFile);
}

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
    datePicker->SetViewAnimationDuration(0.2f);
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
            content->UpdateAnimation(1.0f);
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
    UpdateWindow(datePicker->GetPopup()->GetHwnd());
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

int main() {
    SetConsoleOutputCP(CP_UTF8);   // 源码是 UTF-8：不改代码页的话中文断言输出在 cmd 里是乱码
    std::printf("=== ZufyUI 自检 ===\n");
    test_containers();
    test_apply();
    test_layout_sugar();
    test_grid_coords();
    test_data_views_and_menu();
    test_factories_and_wrap();
    test_dsl_pitfalls();
    test_fix_regressions();
    test_button_and_listview_regressions();
    test_quick_patches();
    test_async_edge_cases();
    test_viewcore_list_example();
    test_virtual_label_stress();
    test_async_runtime();
    test_async_randomized();
    test_async_cancel_race();
    test_async_stress();
    test_animation_primitives();
    test_button_animations();
    test_drawer();
    test_api_feedback();
    test_layout_rfc();
    test_overlay_and_card_hover();
    test_tableview_column_resize();
    test_file_lock_dialog_layout();
    test_menu_rows_api();
    test_combo_dropdown_geometry();
    test_pagehost_animation();
    test_backdrop_defaults();
    test_window_platform_features();
    test_community_safety_layer();
    test_style_layers_v2();
    test_community_flyout();
    test_community_input_and_data_layers();
    test_community_modern_controls();
    test_community_professional_and_draw();
    test_signal_lifetime();
    test_signal_reentrancy_and_exception();
    test_signal_threading();
    std::printf("\n通过 %d 项，失败 %d 项\n", g_pass, g_fail);
    if (g_fail) { std::printf("结果：FAILED\n"); return 1; }
    std::printf("结果：OK\n");
    return 0;
}
