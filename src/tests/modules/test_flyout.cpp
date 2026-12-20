// ============================================================================
// src/tests/modules/test_flyout.cpp -- flyout and rich tooltip lifecycle
// Shares test_pch.h and test_harness.h with the other module test executables.
// ============================================================================
#include "test_pch.h"
#include "test_harness.h"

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
        CHECK(PumpUntil([&] { return orphanTicks > 0; }, 500));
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

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        { "flyout", test_community_flyout },
    };
    return ztest::RunSuites(argc, argv, suites, sizeof(suites) / sizeof(suites[0]), "flyout");
}
