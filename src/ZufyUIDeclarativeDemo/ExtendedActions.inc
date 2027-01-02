    void SetModelText(const wchar_t* key, const std::wstring& text) {
        runtime_->Model().Text(key)->Set(text);
    }

    // A keyed reload retains native controls, including their live item views.
    // Install host providers and signal handlers once per native instance.
    bool ShouldHookHostSignal(const std::shared_ptr<UIElement>& control) {
        if (!control) return false;
        auto found = hookedControls_.find(control.get());
        if (found != hookedControls_.end() && found->second.lock() == control) return false;
        if (hookedControls_.size() > 256) {
            for (auto it = hookedControls_.begin(); it != hookedControls_.end(); )
                it = it->second.expired() ? hookedControls_.erase(it) : std::next(it);
        }
        hookedControls_[control.get()] = control;
        return true;
    }

    void RegisterExtendedActions() {

        // ----- 基础控件 -----
        runtime_->Action(L"basicsLongButton", [this]() {
            ++basicsLongClicks_;
            const std::wstring text = L"已触发主操作 · 第 " + std::to_wstring(basicsLongClicks_) + L" 次";
            SetStatus(text);
        });
        runtime_->Action(L"basicsColorButton", [this]() {
            const Color colors[] = {
                Color::FromArgb(255, 180, 60, 60), Color::FromArgb(255, 40, 130, 210),
                Color::FromArgb(255, 36, 156, 112), Color::FromArgb(255, 128, 72, 196)
            };
            const wchar_t* names[] = { L"红色", L"蓝色", L"绿色", L"紫色" };
            ++colorButtonStep_;
            const int i = colorButtonStep_ % 4;
            Color normal = colors[i];
            auto hover = normal; hover.r = (std::min)(1.0f, hover.r + 0.08f); hover.g = (std::min)(1.0f, hover.g + 0.08f); hover.b = (std::min)(1.0f, hover.b + 0.08f);
            auto pressed = normal; pressed.r *= 0.86f; pressed.g *= 0.86f; pressed.b *= 0.86f;
            if (auto button = runtime_->Native<Button>(L"p01_btnColor")) button->SetColors(normal, hover, pressed);
            SetStatus(std::wstring(L"彩色按钮已切换为") + names[i] + L"（按钮自身配色真实改变）");
        });
        runtime_->Action(L"basicsToggleButton", [this]() {
            bool checked = false;
            if (auto button = runtime_->Native<Button>(L"p01_btnToggle")) checked = button->IsChecked();
            SetStatus(checked ? L"可切换按钮：已选中（Toggled 状态由控件自身维护）" : L"可切换按钮：已取消选中");
        });
        runtime_->Action(L"basicsRichButton", [this]() {
            ++richButtonClicks_;
            if (auto button = runtime_->Native<Button>(L"p01_richPreview")) {
                button->SetText(L"富文本按钮 · 点击 " + std::to_wstring(richButtonClicks_));
            }
            SetStatus(L"富文本按钮回调已执行：" + std::to_wstring(richButtonClicks_) + L" 次");
        });

        // ----- 嵌套联动 -----
        auto colorAction = [this](const wchar_t* name, Color color) {
            SetModelText(L"nestedColorReadout", std::wstring(L"当前颜色：") + name);
            if (auto button = runtime_->Native<Button>(L"p03_pageARed")) button->SetColors(color, color, color);
            SetStatus(std::wstring(L"嵌套子页 A：已选择") + name + L"，上方标签与进度联动已同步");
        };
        runtime_->Action(L"nestedColorRed", [colorAction]() { colorAction(L"红色", Color::FromArgb(255, 210, 54, 54)); });
        runtime_->Action(L"nestedColorGreen", [colorAction]() { colorAction(L"绿色", Color::FromArgb(255, 40, 166, 100)); });
        runtime_->Action(L"nestedColorBlue", [colorAction]() { colorAction(L"蓝色", Color::FromArgb(255, 34, 116, 214)); });
        auto nestedPageButton = [this](const wchar_t* name) {
            ++nestedButtonClicks_;
            SetStatus(std::wstring(L"嵌套子页 B：") + name + L" 已执行，累计 " + std::to_wstring(nestedButtonClicks_) + L" 次回调");
        };
        runtime_->Action(L"nestedPageBA", [nestedPageButton]() { nestedPageButton(L"按钮A"); });
        runtime_->Action(L"nestedPageBB", [nestedPageButton]() { nestedPageButton(L"按钮B"); });
        runtime_->Action(L"nestedPageBC", [nestedPageButton]() { nestedPageButton(L"按钮C"); });
        runtime_->Action(L"nestedPageBD", [nestedPageButton]() { nestedPageButton(L"按钮D"); });
        auto denseAction = [this](int slot, const wchar_t* name) {
            const int count = ++denseButtonClicks_[static_cast<std::size_t>(slot)];
            const std::wstring text = std::wstring(L"状态：") + name + L" 已点击 " + std::to_wstring(count) + L" 次";
            SetModelText(L"nestedDenseStatus", text);
            SetStatus(L"嵌套子页 C：密集矩阵 " + text);
        };
        runtime_->Action(L"nestedDenseA", [denseAction]() { denseAction(0, L"按钮A"); });
        runtime_->Action(L"nestedDenseB", [denseAction]() { denseAction(1, L"按钮B"); });
        runtime_->Action(L"nestedDenseC", [denseAction]() { denseAction(2, L"按钮C"); });
        runtime_->Action(L"nestedDenseD", [denseAction]() { denseAction(3, L"按钮D"); });

        // ----- 列表视图 -----
        runtime_->Action(L"listSelectionChanged", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) {
                const int index = list->GetSelectedIndex();
                const int source = list->SourceOfVisible(index);
                const std::wstring text = source >= 0
                    ? L"可见行 " + std::to_wstring(index) + L"，源行 " + std::to_wstring(source) + L"「" + list->GetItemText(source) + L"」"
                    : L"选择一个项目，查看它在原始列表中的位置。";
                runtime_->Model().Text(L"listReadout")->Set(text);
                SetStatus(text);
            }
        });
        runtime_->Action(L"listVirtual200k", [this]() {
            auto list = runtime_->Native<ListView>(L"demoList");
            if (!list) return;
            list->SetAsyncItemProvider(200000, [](int first, int count, AsyncCancelToken, AsyncProgress) {
                ListView::AsyncRowBatch batch;
                batch.first = first;
                batch.rows.reserve(static_cast<std::size_t>((std::max)(0, count)));
                for (int i = first; i < first + count; ++i) {
                    wchar_t buffer[96]{};
                    const unsigned hash = static_cast<unsigned>(i) * 2654435761u;
                    swprintf(buffer, 96, L"虚拟行 %d  ·  随机 %08X", i, hash);
                    batch.rows.emplace_back(buffer);
                }
                return batch;
            });
            SetStatus(L"ListView：已安装 200,000 行异步 Provider，当前仅按视口取批");
        });
        runtime_->Action(L"listVirtualRich", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) {
                list->SetItemLabelProvider(100000, [](int index, Label& label) {
                    LabelRun a; a.text = L"Rich "; a.color = Color::FromArgb(255, 0, 120, 212);
                    LabelRun b; b.text = std::to_wstring(index); b.color = Color::FromArgb(255, 220, 40, 40);
                    label.SetRichText({ a, b });
                    label.SetIcon((index & 1) ? Icon::Folder : Icon::Save);
                });
            }
            SetStatus(L"ListView：100,000 行同步富 Label Provider 已运行");
        });
        runtime_->Action(L"listAsyncRich", [this]() {
            if (auto list = runtime_->Native<ListView>(L"demoList")) {
                list->SetAsyncLabelProvider(100000, [](int first, int count, AsyncCancelToken, AsyncProgress) {
                    AsyncLabelBatch batch;
                    batch.first = first;
                    batch.rows.reserve(static_cast<std::size_t>((std::max)(0, count)));
                    for (int i = first; i < first + count; ++i) {
                        ViewLabelData data;
                        LabelRun a; a.text = L"Async "; a.color = Color::FromArgb(255, 0, 120, 212);
                        LabelRun b; b.text = std::to_wstring(i); b.color = Color::FromArgb(255, 220, 40, 40);
                        data.runs = { a, b };
                        data.icon = (i & 1) ? Icon::Folder : Icon::Save;
                        batch.rows.push_back(std::move(data));
                    }
                    return batch;
                });
            }
            SetStatus(L"ListView：100,000 行异步富 Label Provider 已运行");
        });

        // ----- 表格视图 -----
        runtime_->Action(L"tableBig10k", [this]() {
            auto table = runtime_->Native<TableView>(L"demoTable");
            if (!table) return;
            table->SetRowCount(10000);
            for (int row = 0; row < 10000; ++row) {
                table->SetItem(row, 0, L"用户 " + std::to_wstring(row + 1));
                table->SetItem(row, 1, std::to_wstring(18 + row % 40));
                table->SetItem(row, 2, row % 3 == 0 ? L"北京" : (row % 3 == 1 ? L"上海" : L"广州"));
                table->SetItem(row, 3, L"备注 " + std::to_wstring(row));
            }
            SetModelText(L"tableReadout", L"表格已重建为 10,000 行 × 4 列（虚拟化滚动）");
            SetStatus(L"TableView：10,000 行数据源已写入");
        });
        runtime_->Action(L"tableRichCells", [this]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) {
                table->SetCellLabelProvider(100000, 4, [](int row, int col, Label& label) {
                    LabelRun a; a.text = L"Cell "; a.color = Color::FromArgb(255, 0, 120, 212);
                    LabelRun b; b.text = std::to_wstring(row) + L"," + std::to_wstring(col); b.color = Color::FromArgb(255, 220, 40, 40);
                    label.SetRichText({ a, b });
                    label.SetIcon((col & 1) ? Icon::Folder : Icon::Save);
                });
            }
            SetModelText(L"tableReadout", L"100,000 行 × 4 列虚拟富 Label 单元已启用");
            SetStatus(L"TableView：同步富单元 Provider 已运行");
        });
        runtime_->Action(L"tableAsyncCells", [this]() {
            if (auto table = runtime_->Native<TableView>(L"demoTable")) {
                table->SetAsyncCellLabelProvider(100000, 4, [](int first, int count, AsyncCancelToken, AsyncProgress) {
                    AsyncCellBatch batch;
                    batch.first = first;
                    batch.cols = 4;
                    batch.rows.reserve(static_cast<std::size_t>((std::max)(0, count)));
                    for (int row = first; row < first + count; ++row) {
                        std::vector<ViewLabelData> cells;
                        cells.reserve(4);
                        for (int col = 0; col < 4; ++col) {
                            ViewLabelData data;
                            LabelRun a; a.text = L"Cell "; a.color = Color::FromArgb(255, 0, 120, 212);
                            LabelRun b; b.text = std::to_wstring(row) + L"," + std::to_wstring(col); b.color = Color::FromArgb(255, 220, 40, 40);
                            data.runs = { a, b };
                            data.icon = (col & 1) ? Icon::Folder : Icon::Save;
                            cells.push_back(std::move(data));
                        }
                        batch.rows.push_back(std::move(cells));
                    }
                    return batch;
                });
            }
            SetModelText(L"tableReadout", L"100,000 行 × 4 列异步富单元 Provider 已启用");
            SetStatus(L"TableView：异步富单元 Provider 已运行");
        });
        runtime_->Action(L"tableClipCycle", [this]() {
            auto table = runtime_->Native<TableView>(L"demoTable");
            auto button = runtime_->Native<Button>(L"p05_clip");
            if (!table || !button) return;
            tableClipMode_ = (tableClipMode_ + 1) % 3;
            const Label::RichTextClip modes[] = { Label::RichTextClip::Clip, Label::RichTextClip::Ellipsis, Label::RichTextClip::None };
            const wchar_t* names[] = { L"裁剪：Clip", L"裁剪：Ellipsis", L"裁剪：None" };
            table->SetRichTextClip(modes[tableClipMode_]);
            button->SetText(names[tableClipMode_]);
            SetStatus(std::wstring(L"TableView 富文本裁剪模式：") + names[tableClipMode_]);
        });

        auto mapOrder = std::make_shared<std::vector<int>>(std::initializer_list<int>{ 10, 2, 8, 0, 11, 5, 7, 3, 9, 1, 6, 4 });
        auto setMapStatus = [this](const std::wstring& text, bool statusBar = true) {
            SetModelText(L"tableMapStatus", text);
            if (statusBar) SetStatus(text);
        };
        runtime_->Action(L"tableMapReverse", [this, setMapStatus]() {
            if (auto table = runtime_->Native<TableView>(L"p05_mapTable")) {
                table->ClearFilter();
                table->SetViewComparator([](int a, int b) { return a < b; });
                table->SortView(false);
            }
            setMapStatus(L"模式：倒序（源行 11 → 0）；异步映射仍按源行加载");
        });
        runtime_->Action(L"tableMapRandom", [this, setMapStatus, mapOrder]() {
            if (auto table = runtime_->Native<TableView>(L"p05_mapTable")) {
                table->ClearFilter();
                table->SetViewComparator([mapOrder](int a, int b) {
                    if (a < 0 || b < 0 || a >= static_cast<int>(mapOrder->size()) || b >= static_cast<int>(mapOrder->size())) return a < b;
                    return (*mapOrder)[static_cast<std::size_t>(a)] < (*mapOrder)[static_cast<std::size_t>(b)];
                });
                table->SortView(true);
            }
            setMapStatus(L"模式：随机排列（视图序与源行不连续）");
        });
        runtime_->Action(L"tableMapEven", [this, setMapStatus]() {
            if (auto table = runtime_->Native<TableView>(L"p05_mapTable")) {
                table->ClearViewSort();
                table->SetFilter([](int source) { return (source & 1) == 0; });
            }
            setMapStatus(L"模式：仅偶数源行（稀疏映射）");
        });
        runtime_->Action(L"tableMapFail", [this, setMapStatus]() {
            tableMapFailMode_->store(true);
            if (auto table = runtime_->Native<TableView>(L"p05_mapTable")) table->RefreshCells();
            setMapStatus(L"正在触发异步映射失败…", false);
            SetStatus(L"TableView 异步映射：已请求失败路径");
        });
        runtime_->Action(L"tableMapRetry", [this, setMapStatus]() {
            tableMapFailMode_->store(false);
            if (auto table = runtime_->Native<TableView>(L"p05_mapTable")) {
                if (!table->RetryCells()) table->RefreshCells();
            }
            setMapStatus(L"已发起重试，成功后恢复异步单元格。");
        });

        auto updateCellStatus = [this](const std::wstring& text) {
            SetModelText(L"tableCellStatus", text);
            SetStatus(text);
        };
        runtime_->Action(L"tableCellAction", [this, updateCellStatus]() {
            const int count = ++tableCellClicks_;
            updateCellStatus(L"按钮回调：数据行 1，累计 " + std::to_wstring(count) + L" 次");
        });
        runtime_->Action(L"tableCellToggle", [this, updateCellStatus]() {
            bool on = false;
            if (auto toggle = runtime_->Native<ToggleSwitch>(L"p05_cellToggle")) on = toggle->IsOn();
            updateCellStatus(std::wstring(L"开关回调：启用行 1 ") + (on ? L"已启用" : L"已停用"));
        });
        runtime_->Action(L"tableCellFixed", [this, updateCellStatus]() {
            if (auto table = runtime_->Native<TableView>(L"p05_controlCells")) {
                table->SetAutoRowHeight(false);
                table->SetAutoColumnWidth(false);
                table->SetRowHeight(44.0f);
                table->SetColumnWidth(0, 190.0f);
                table->SetColumnWidth(1, 220.0f);
            }
            updateCellStatus(L"固定尺寸：行高 44 px，列宽 190 / 220 px");
        });
        runtime_->Action(L"tableCellAuto", [this, updateCellStatus]() {
            if (auto table = runtime_->Native<TableView>(L"p05_controlCells")) {
                for (int row = 0; row < 5; ++row) table->ClearRowHeightAt(row);
                table->ClearColumnWidth(0);
                table->ClearColumnWidth(1);
                table->SetAutoRowHeight(true);
                table->SetAutoColumnWidth(true);
                table->RefreshChildren();
            }
            updateCellStatus(L"自动尺寸：已清除覆盖并重新测量真实单元格控件");
        });
        runtime_->Action(L"tableCellRecalc", [this, updateCellStatus]() {
            if (auto table = runtime_->Native<TableView>(L"p05_controlCells")) {
                table->RecalculateColumnWidths();
                table->RecalculateRowHeights();
            }
            updateCellStatus(L"Recalculate 行列：已完成重新测量");
        });
        runtime_->Action(L"tableCellOverride", [this, updateCellStatus]() {
            if (auto table = runtime_->Native<TableView>(L"p05_controlCells")) {
                table->SetAutoRowHeight(true);
                table->SetAutoColumnWidth(true);
                table->SetRowHeightAt(2, 82.0f);
                table->SetColumnWidth(1, 142.0f);
            }
            updateCellStatus(L"手动覆盖：第 3 行 = 82 px，第 2 列 = 142 px");
        });
        runtime_->Action(L"tableCellPadding", [this, updateCellStatus]() {
            tableCellWidePadding_ = !tableCellWidePadding_;
            if (auto table = runtime_->Native<TableView>(L"p05_controlCells")) {
                const float h = tableCellWidePadding_ ? 16.0f : 8.0f;
                const float v = tableCellWidePadding_ ? 8.0f : 2.0f;
                table->SetAutoColumnWidthPadding(Thickness(h, 2.0f, h, 2.0f));
                table->SetAutoRowHeightPadding(v);
                table->RecalculateColumnWidths();
                table->RecalculateRowHeights();
            }
            updateCellStatus(tableCellWidePadding_ ? L"加大留白：列 16 px / 行 8 px" : L"恢复默认留白：列 8 px / 行 2 px");
        });

        // ----- 树形视图 -----
        runtime_->Action(L"treeRichNodes", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeBasic")) {
                tree->SetNodeLabelProvider([](const std::shared_ptr<TreeNode>& node, int column, Label& label) {
                    const std::wstring text = (node && column < static_cast<int>(node->columns.size()) && node->columns[static_cast<std::size_t>(column)])
                        ? node->columns[static_cast<std::size_t>(column)]->GetText() : L"";
                    LabelRun run; run.text = text; run.color = Color::FromArgb(255, 0, 120, 212);
                    label.SetRichText({ run });
                    label.SetIcon(column == 0 && node && !node->children.empty() ? Icon::Folder : Icon::Save);
                });
            }
            SetStatus(L"TreeView：同步富节点 Provider 已运行（当前树节点已重新配色）");
        });
        runtime_->Action(L"treeAsyncNodes", [this]() {
            if (auto tree = runtime_->Native<TreeView>(L"treeBasic")) {
                tree->SetAsyncNodeLabelProvider([](int first, int count, AsyncCancelToken, AsyncProgress) {
                    AsyncCellBatch batch;
                    batch.first = first;
                    batch.cols = 1;
                    for (int i = first; i < first + count; ++i) {
                        ViewLabelData data;
                        LabelRun run; run.text = L"Node " + std::to_wstring(i); run.color = Color::FromArgb(255, 0, 120, 212);
                        data.runs.push_back(run);
                        data.icon = Icon::Save;
                        batch.rows.push_back({ std::move(data) });
                    }
                    return batch;
                });
            }
            SetStatus(L"TreeView：异步富节点 Provider 已运行");
        });
        auto treeSize = [this](const std::wstring& prefix) {
            std::wstring text = prefix;
            if (auto tree = runtime_->Native<TreeView>(L"p06_controlTree")) {
                tree->RefreshChildren();
                const auto nodes = tree->GetVisibleNodes();
                text += L" 列 2=" + std::to_wstring(static_cast<int>(tree->GetColumnWidth(1)));
                if (nodes.size() >= 3) {
                    text += L", 节点 1=" + std::to_wstring(static_cast<int>(tree->GetNodeRowHeight(nodes[0])))
                        + L", 节点 2=" + std::to_wstring(static_cast<int>(tree->GetNodeRowHeight(nodes[1])))
                        + L", 节点 3=" + std::to_wstring(static_cast<int>(tree->GetNodeRowHeight(nodes[2])));
                }
                text += L" px";
            }
            SetModelText(L"treeControlStatus", text);
            SetStatus(text);
        };
        runtime_->Action(L"treeControlFixed", [this, treeSize]() {
            if (auto tree = runtime_->Native<TreeView>(L"p06_controlTree")) {
                tree->SetAutoRowHeight(false);
                tree->SetAutoColumnWidth(false);
                tree->SetRowHeight(36.0f);
                tree->SetColumnWidth(0, 190.0f);
                tree->SetColumnWidth(1, 240.0f);
            }
            treeSize(L"固定尺寸：36 px；");
        });
        runtime_->Action(L"treeControlAuto", [this, treeSize]() {
            if (auto tree = runtime_->Native<TreeView>(L"p06_controlTree")) {
                for (const auto& node : tree->GetVisibleNodes()) tree->ClearNodeRowHeight(node);
                tree->ClearColumnWidth(0);
                tree->ClearColumnWidth(1);
                tree->SetAutoRowHeight(true);
                tree->SetAutoColumnWidth(true);
                tree->RecalculateColumnWidths();
                tree->RecalculateRowHeights();
            }
            treeSize(L"自动尺寸：");
        });
        runtime_->Action(L"treeControlPadding", [this, treeSize]() {
            treeWidePadding_ = !treeWidePadding_;
            if (auto tree = runtime_->Native<TreeView>(L"p06_controlTree")) {
                const float horizontal = treeWidePadding_ ? 16.0f : 8.0f;
                const float vertical = treeWidePadding_ ? 8.0f : 2.0f;
                tree->SetAutoColumnWidthPadding(Thickness(horizontal, 2.0f, horizontal, 2.0f));
                tree->SetAutoRowHeightPadding(vertical);
                tree->RecalculateColumnWidths();
                tree->RecalculateRowHeights();
            }
            treeSize(treeWidePadding_ ? L"加大留白：" : L"恢复默认留白：");
        });
        runtime_->Action(L"treeControlRecalc", [this, treeSize]() {
            if (auto tree = runtime_->Native<TreeView>(L"p06_controlTree")) {
                tree->RecalculateColumnWidths();
                tree->RecalculateRowHeights();
            }
            treeSize(L"Recalculate 行列：");
        });
        runtime_->Action(L"treeControlOverride", [this, treeSize]() {
            if (auto tree = runtime_->Native<TreeView>(L"p06_controlTree")) {
                const auto nodes = tree->GetVisibleNodes();
                if (nodes.size() > 2) tree->SetNodeRowHeight(nodes[2], 84.0f);
                tree->SetColumnWidth(1, 168.0f);
                tree->RecalculateColumnWidths();
                tree->RecalculateRowHeights();
            }
            treeSize(L"手动覆盖：节点 3 / 列 2 = 84 px / 168 px；");
        });
        runtime_->Action(L"treeLazyRetry", [this]() {
            treeLazyFailMode_->store(false);
            if (auto tree = runtime_->Native<TreeView>(L"p06_lazyTree")) {
                const auto nodes = tree->GetVisibleNodes();
                if (!nodes.empty()) {
                    auto root = nodes.front();
                    if (tree->IsNodeLoadFailed(root)) tree->RetryAsyncNodeLoad(root);
                    else if (root->children.empty()) { root->expanded = false; tree->ExpandNode(root, true); }
                }
            }
            const std::wstring text = L"正在重新加载节点…";
            SetModelText(L"treeLazyStatus", text);
            SetStatus(L"TreeView 异步懒加载：" + text);
        });
        runtime_->Action(L"treeLabelRetry", [this]() {
            treeLabelFailMode_->store(false);
            if (auto tree = runtime_->Native<TreeView>(L"p06_labelTree")) {
                if (!tree->RetryAsyncLoad()) tree->RefreshNodeLabels();
            }
            const std::wstring text = L"已重试节点标签；恢复后应显示“节点标签已恢复 0”。";
            SetModelText(L"treeLabelStatus", text);
            SetStatus(L"TreeView 异步节点标签：" + text);
        });
        runtime_->Action(L"treeStressSync", [this]() {
            EnsureTreeStress();
            if (auto tree = runtime_->Native<TreeView>(L"p06_stressTree")) {
                tree->SetNodeLabelProvider([](const std::shared_ptr<TreeNode>& node, int, Label& label) {
                    const std::wstring text = node && !node->tooltip.empty() ? node->tooltip : L"node";
                    LabelRun a; a.text = L"sync "; a.color = Color::FromArgb(255, 0, 120, 212);
                    LabelRun b; b.text = text; b.color = Color::FromArgb(255, 220, 40, 40);
                    label.SetRichText({ a, b });
                    label.SetIcon(Icon::Save);
                });
            }
            if (treeStressTimer_) treeStressTimer_->Start();
            SetModelText(L"treeStressStatus", L"Tree stress: sync provider running");
            SetStatus(L"TreeView：同步惰性压力已启动");
        });
        runtime_->Action(L"treeStressAsync", [this]() {
            EnsureTreeStress();
            if (auto tree = runtime_->Native<TreeView>(L"p06_stressTree")) {
                tree->SetAsyncNodeLabelProvider([](int first, int count, AsyncCancelToken token, AsyncProgress) {
                    AsyncCellBatch batch;
                    batch.first = first;
                    batch.cols = 1;
                    for (int i = first; i < first + count; ++i) {
                        if (token.IsCancellationRequested()) break;
                        ViewLabelData data;
                        LabelRun a; a.text = L"async "; a.color = Color::FromArgb(255, 0, 120, 212);
                        LabelRun b; b.text = L"node " + std::to_wstring(i); b.color = Color::FromArgb(255, 220, 40, 40);
                        data.runs = { a, b };
                        data.icon = Icon::Folder;
                        batch.rows.push_back({ std::move(data) });
                    }
                    return batch;
                });
            }
            if (treeStressTimer_) treeStressTimer_->Start();
            SetModelText(L"treeStressStatus", L"Tree stress: async provider running");
            SetStatus(L"TreeView：异步惰性压力已启动");
        });
        runtime_->Action(L"treeStressStop", [this]() {
            if (treeStressTimer_) treeStressTimer_->Stop();
            SetModelText(L"treeStressStatus", L"Tree stress: stopped");
            SetStatus(L"TreeView：压力定时器已停止");
        });

        // ----- 图像工具条 -----
        auto imageAsset = [this]() -> std::shared_ptr<Image> {
            return Image::FromFile((entryPath_.parent_path() / L"assets" / L"zufyui-demo.png").wstring());
        };
        runtime_->Action(L"imageActionNew", [this, imageAsset]() {
            if (auto viewer = runtime_->Native<ImageViewer>(L"p08_viewer")) {
                viewer->SetVisible(true);
                auto image = imageAsset();
                if (image) viewer->SetImage(image);
                viewer->ResetView();
                imageZoom_ = 1.0f;
            }
            SetStatus(L"图像：已新建文档并重置为 100% 缩放");
        });
        runtime_->Action(L"imageActionRefresh", [this, imageAsset]() {
            if (auto viewer = runtime_->Native<ImageViewer>(L"p08_viewer")) {
                viewer->SetVisible(true);
                auto image = imageAsset();
                if (image) viewer->SetImage(image);
                viewer->SetZoom(imageZoom_);
            }
            SetStatus(L"图像：已从 assets/zufyui-demo.png 重新解码刷新");
        });
        runtime_->Action(L"imageActionDelete", [this]() {
            if (auto viewer = runtime_->Native<ImageViewer>(L"p08_viewer")) viewer->SetImage(nullptr);
            SetStatus(L"图像：文档已清空（点击“刷新”可重新载入素材）");
        });
        runtime_->Action(L"imageActionClose", [this]() {
            if (auto viewer = runtime_->Native<ImageViewer>(L"p08_viewer")) viewer->SetVisible(false);
            SetStatus(L"图像：查看器已关闭（点击“刷新”可重新打开）");
        });

        auto setLifecycleStatus = [this](const std::wstring& text) {
            SetModelText(L"windowLifecycleStatus", text);
            SetStatus(text);
        };
        auto pruneWindows = [this]() {
            extraWindows_.erase(std::remove_if(extraWindows_.begin(), extraWindows_.end(),
                [](const std::shared_ptr<Window>& window) { return !window || !window->IsValid(); }), extraWindows_.end());
        };
        runtime_->Action(L"createIndependentWindow", [this, pruneWindows, setLifecycleStatus]() {
            pruneWindows();
            ++dynamicWindowCount_;
            auto created = Application::Instance().CreateWindow(360, 240, L"动态窗口");
            if (!created) { setLifecycleStatus(L"独立窗口创建失败"); return; }
            auto root = created->GetRootColumnBox();
            if (root) {
                auto label = std::make_shared<Label>(L"动态创建的独立窗口 " + std::to_wstring(dynamicWindowCount_));
                label->SetMargin(Thickness(18, 18, 18, 6));
                root->AddChild(label);
                auto hint = std::make_shared<Label>(L"这是宿主 C++ 创建的顶层独立窗口，不嵌入主窗口 DComp。");
                hint->SetMargin(Thickness(18, 6, 18, 6));
                hint->SetTextOverflow(Label::TextOverflow::Wrap);
                root->AddChild(hint);
            }
            extraWindows_.push_back(created);
            created->Show();
            setLifecycleStatus(L"已创建独立窗口 #" + std::to_wstring(dynamicWindowCount_) + L"；当前宿主窗口数 " + std::to_wstring(Application::Instance().WindowCount()));
        });
        runtime_->Action(L"createOwnedWindow", [this, pruneWindows, setLifecycleStatus]() {
            pruneWindows();
            ++ownedWindowCount_;
            auto created = Application::Instance().CreateWindow(360, 240, L"子窗口 (owned)", &window_);
            if (!created) { setLifecycleStatus(L"owned 子窗口创建失败"); return; }
            created->SetOwnedMinimizePolicy(static_cast<Window::OwnedMinimizePolicy>(ownedMinimizePolicy_));
            if (auto root = created->GetRootColumnBox()) {
                auto label = std::make_shared<Label>(L"这是主窗口的 owned 子窗口 #" + std::to_wstring(ownedWindowCount_));
                label->SetMargin(Thickness(18, 18, 18, 6));
                label->SetTextOverflow(Label::TextOverflow::Wrap);
                root->AddChild(label);
                auto hint = std::make_shared<Label>(L"最小化主窗口或本窗口时，将按 owned 策略处理。");
                hint->SetMargin(Thickness(18, 6, 18, 6));
                hint->SetTextOverflow(Label::TextOverflow::Wrap);
                root->AddChild(hint);
            }
            extraWindows_.push_back(created);
            created->Show();
            setLifecycleStatus(L"已创建 owned 子窗口 #" + std::to_wstring(ownedWindowCount_));
        });
        runtime_->Action(L"showOwnedWindows", [this, setLifecycleStatus]() {
            const auto owned = window_.GetOwnedWindows();
            for (Window* child : owned) if (child) { child->Show(); child->Raise(); }
            setLifecycleStatus(owned.empty() ? L"当前没有 owned 子窗口；请先点击“子窗口 (owned)”"
                : L"已显示并置顶 " + std::to_wstring(owned.size()) + L" 个 owned 子窗口");
        });
        runtime_->Action(L"closeOwnedWindows", [this, setLifecycleStatus]() {
            const auto owned = window_.GetOwnedWindows();
            int count = 0;
            for (Window* child : owned) if (child && child->IsValid()) { child->Close(); ++count; }
            setLifecycleStatus(count ? L"已请求关闭 " + std::to_wstring(count) + L" 个 owned 子窗口"
                : L"没有需要关闭的 owned 子窗口");
        });
        runtime_->Action(L"openModalWindow", [this, pruneWindows, setLifecycleStatus]() {
            pruneWindows();
            auto modal = Application::Instance().CreateWindow(360, 220, L"模态窗口", &window_);
            if (!modal) { setLifecycleStatus(L"模态窗口创建失败"); return; }
            if (auto root = modal->GetRootColumnBox()) {
                auto label = std::make_shared<Label>(L"模态窗口：所有者被禁用，关闭后恢复。");
                label->SetMargin(Thickness(18, 18, 18, 8));
                label->SetTextOverflow(Label::TextOverflow::Wrap);
                root->AddChild(label);
                auto close = std::make_shared<Button>(L"关闭模态窗口");
                close->SetMargin(Thickness(18, 8, 18, 8));
                close->Clicked.connect([raw = modal.get()]() { if (raw && raw->IsValid()) raw->Close(); });
                root->AddChild(close);
            }
            extraWindows_.push_back(modal);
            modal->Show();
            setLifecycleStatus(L"模态窗口已打开；关闭后恢复主窗口交互");
            modal->RunModal(&window_);
            setLifecycleStatus(L"模态窗口已关闭；主窗口恢复输入");
        });

        runtime_->Action(L"showPresetMessageBox", [this, setLifecycleStatus]() {
            ZufyUI::MessageBox::SetLanguage(ZufyUI::MessageBox::Lang::Chinese);
            ZufyUI::MessageBox box(&window_, L"提示",
                L"这是一个 ZufyUI 消息框：图标 + 文字 + 按钮。\n按钮用 FastButton 位组合，结果可按位判定。",
                ZufyUI::MessageBox::Icon::Info, FastButton::Yes | FastButton::No | FastButton::Cancel);
            const FastButton result = box.GetResult();
            setLifecycleStatus(L"预设弹窗：你点了「" + ZufyUI::MessageBox::ButtonLabel(result) + L"」");
        });
        runtime_->Action(L"showInputMessageBox", [this, setLifecycleStatus]() {
            auto edit = std::make_shared<TextBox>();
            edit->SetPlaceholder(L"请输入名称…");
            edit->SetWidth(320.0f);
            ZufyUI::MessageBox box(&window_, L"输入", edit, ZufyUI::MessageBox::Icon::None, FastButton::OK | FastButton::Cancel);
            setLifecycleStatus(L"输入框弹窗：你点了「" + ZufyUI::MessageBox::ButtonLabel(box.GetResult()) + L"」，输入内容「" + edit->GetText() + L"」");
        });
        runtime_->Action(L"showSwitchesMessageBox", [this, setLifecycleStatus]() {
            auto switches = std::make_shared<ColumnBox>();
            switches->SetSpacing(8.0f);
            auto first = std::make_shared<ToggleSwitch>(true);
            auto second = std::make_shared<ToggleSwitch>(false);
            auto third = std::make_shared<ToggleSwitch>(true);
            switches->AddChild(first); switches->AddChild(second); switches->AddChild(third);
            ZufyUI::MessageBox box(&window_, L"三个开关", switches, ZufyUI::MessageBox::Icon::None, FastButton::OK | FastButton::Cancel);
            setLifecycleStatus(std::wstring(L"开关弹窗：") + (first->IsOn() ? L"开" : L"关") + L"/" +
                (second->IsOn() ? L"开" : L"关") + L"/" + (third->IsOn() ? L"开" : L"关") +
                L"，你点了「" + ZufyUI::MessageBox::ButtonLabel(box.GetResult()) + L"」");
        });
        runtime_->Action(L"showDenseMessageBox", [this, setLifecycleStatus]() {
            auto grid = std::make_shared<GridLayout>();
            grid->SetSpacing(6.0f, 6.0f);
            auto title = std::make_shared<Label>(L"密集交叉测试：多个控件混合");
            grid->AddChild(title, 0, 0, 1, 3);
            auto combo = std::make_shared<ComboBox>();
            combo->AddItem(L"选项1-A"); combo->AddItem(L"选项1-B"); combo->AddItem(L"选项1-C");
            grid->AddChild(combo, 1, 0);
            auto slider = std::make_shared<::ZufyUI::Slider>();
            slider->SetRange(0.0f, 100.0f); slider->SetValue(42.0f);
            grid->AddChild(slider, 1, 1);
            auto button = std::make_shared<Button>(L"弹窗内按钮");
            grid->AddChild(button, 1, 2);
            ZufyUI::MessageBox box(&window_, L"密集交叉测试", grid, ZufyUI::MessageBox::Icon::None, FastButton::OK | FastButton::Cancel);
            setLifecycleStatus(L"密集弹窗：你点了「" + ZufyUI::MessageBox::ButtonLabel(box.GetResult()) + L"」");
        });
        runtime_->Action(L"showStandaloneMenu", [this, setLifecycleStatus]() {
            if (auto menu = BuildContextMenu(5)) menu->ShowAtCursor();
            setLifecycleStatus(L"独立菜单已通过 ShowAtCursor 在当前鼠标位置弹出");
        });

        auto setPrivacy = [this](Window::DisplayAffinity affinity, const std::wstring& name) {
            const bool ok = window_.SetDisplayAffinity(affinity);
            const std::wstring text = ok ? L"隐私策略已应用：" + name : L"当前系统不支持隐私策略：" + name;
            SetModelText(L"privacyStatus", text);
            SetStatus(text);
        };
        runtime_->Action(L"privacyExclude", [setPrivacy]() { setPrivacy(Window::DisplayAffinity::ExcludeFromCapture, L"排除截屏 WDA_EXCLUDEFROMCAPTURE"); });
        runtime_->Action(L"privacyMonitor", [setPrivacy]() { setPrivacy(Window::DisplayAffinity::MonitorOnly, L"受保护监视器 WDA_MONITOR"); });
        runtime_->Action(L"privacyReset", [setPrivacy]() { setPrivacy(Window::DisplayAffinity::Allow, L"允许捕获"); });
        runtime_->Action(L"toggleFullscreen", [this]() {
            const bool entered = window_.ToggleFullscreen();
            const std::wstring text = entered ? L"当前窗口已覆盖显示器；按 F11 / Esc 退出全屏。" : L"已恢复窗口位置、样式和标题栏。";
            SetModelText(L"privacyStatus", text);
            SetStatus(text);
        });

        auto setShellStatus = [this](const std::wstring& text) {
            SetModelText(L"shellStatus", text);
            SetStatus(text);
        };
        runtime_->Action(L"trayCreate", [this, setShellStatus]() {
            const bool ok = EnsureTray(true);
            setShellStatus(ok ? L"托盘：已创建（左键/气泡可交互，右键打开真实菜单）" : L"托盘：创建失败：" + (tray_ ? tray_->GetLastErrorText() : L"无法加载图标"));
        });
        runtime_->Action(L"trayBalloon", [this, setShellStatus]() {
            if (!EnsureTray(true)) { setShellStatus(L"托盘气泡发送失败：托盘尚未创建"); return; }
            static const TrayIcon::BalloonIcon kinds[] = { TrayIcon::BalloonIcon::Custom, TrayIcon::BalloonIcon::Info,
                TrayIcon::BalloonIcon::Warning, TrayIcon::BalloonIcon::Error, TrayIcon::BalloonIcon::None };
            static const wchar_t* names[] = { L"自定义（应用图标）", L"信息", L"警告", L"错误", L"不显示" };
            const int index = trayBalloonStep_++ % 5;
            tray_->ShowBalloon(L"ZufyUI", std::wstring(L"主图标 = ") + names[index] + L"，Win10/11 会显示成 toast。", kinds[index]);
            setShellStatus(std::wstring(L"已发送托盘气泡，主图标 = ") + names[index]);
        });
        runtime_->Action(L"trayRemove", [this, setShellStatus]() {
            if (tray_) tray_->Remove();
            setShellStatus(L"托盘：已移除");
        });
        runtime_->Action(L"taskbarNormal", [this, setShellStatus]() {
            window_.SetTaskbarProgress(Window::TaskbarProgress::Normal, 60, 100);
            setShellStatus(L"任务栏进度：Normal 60 / 100");
        });
        runtime_->Action(L"taskbarError", [this, setShellStatus]() {
            window_.SetTaskbarProgress(Window::TaskbarProgress::Error, 60, 100);
            setShellStatus(L"任务栏进度：Error 60 / 100（任务栏按钮显示红色错误态）");
        });

        // ----- 窗口属性、呈现策略与材质 -----
        runtime_->Action(L"materialChanged", [this]() {
            auto combo = runtime_->Native<ComboBox>(L"p10_materialChoice");
            if (!combo) return;
            const wchar_t* actions[] = { L"backdropNone", L"backdropAcrylic", L"backdropMica" };
            const int index = combo->GetSelectedIndex();
            if (index >= 0 && index < 3) runtime_->Model().Invoke(actions[index]);
        });
        runtime_->Action(L"overlayChanged", [this]() {
            auto combo = runtime_->Native<ComboBox>(L"p10_overlayChoice");
            if (!combo) return;
            const int index = combo->GetSelectedIndex();
            if (index < 0 || index > 5) return;
            backdropTintFollow_ = index == 0;
            if (!backdropTintFollow_) backdropTint_ = tintChoices_[index - 1];
            ApplyBackdropChoice(backdropChoice_);
            window_.RequestThemeReapply();
            SetStatus(L"叠加色已切换为 " + combo->GetSelectedText());
        });
        auto applyDamage = [this](Window::PresentDamageMode mode, const wchar_t* name) {
            Window::PresentDamagePolicy policy;
            policy.mode = mode;
            policy.allowAcrylicContentPartial = true;
            window_.SetPresentDamagePolicy(policy);
            window_.ResetPresentDamageStats();
            const std::wstring text = std::wstring(L"呈现策略：") + name + L"｜已应用，等待下一帧统计";
            SetModelText(L"damageStatus", text);
            SetStatus(text);
        };
        runtime_->Action(L"damageFull", [applyDamage]() { applyDamage(Window::PresentDamageMode::FullFrame, L"FullFrame（整窗）"); });
        runtime_->Action(L"damageTrack", [applyDamage]() { applyDamage(Window::PresentDamageMode::TrackOnly, L"TrackOnly（只统计）"); });
        runtime_->Action(L"damageSkip", [applyDamage]() { applyDamage(Window::PresentDamageMode::SkipUnchanged, L"SkipUnchanged（无变化跳过）"); });
        runtime_->Action(L"damagePartial", [applyDamage]() { applyDamage(Window::PresentDamageMode::PartialWhenSafe, L"PartialWhenSafe（安全局部）"); });
        runtime_->Action(L"easingLinear", [this]() {
            if (auto host = runtime_->Native<PageHost>(L"pageHost")) host->SetTransitionEasing(PageHost::TransitionEasing::Linear);
            SetStatus(L"页面切换缓动：Linear（匀速）");
        });
        runtime_->Action(L"easingEaseInOut", [this]() {
            if (auto host = runtime_->Native<PageHost>(L"pageHost")) host->SetTransitionEasing(PageHost::TransitionEasing::EaseInOut);
            SetStatus(L"页面切换缓动：EaseInOut（平滑）");
        });
        runtime_->Action(L"easingEaseOut", [this]() {
            if (auto host = runtime_->Native<PageHost>(L"pageHost")) host->SetTransitionEasing(PageHost::TransitionEasing::EaseOut);
            SetStatus(L"页面切换缓动：EaseOut（缓出）");
        });
        runtime_->Action(L"damagePulse", [this]() {
            ++damagePulseState_;
            if (auto button = runtime_->Native<Button>(L"p10_pulse")) {
                const bool red = (damagePulseState_ & 1) != 0;
                button->SetColors(red ? Color::FromArgb(255, 198, 62, 62) : Color::FromArgb(255, 36, 118, 208),
                    red ? Color::FromArgb(255, 220, 82, 82) : Color::FromArgb(255, 58, 140, 228),
                    red ? Color::FromArgb(255, 166, 44, 44) : Color::FromArgb(255, 24, 96, 178));
            }
            UpdateDamageStatus(L"局部脉冲 #" + std::to_wstring(damagePulseState_));
        });
        runtime_->Action(L"damageForceFull", [this]() {
            window_.RequestFullRedraw();
            window_.RenderNowSync();
            UpdateDamageStatus(L"已强制整窗并同步呈现");
        });
        runtime_->Action(L"frameCustomTitleChanged", [this]() {
            bool on = false;
            if (auto check = runtime_->Native<CheckBox>(L"p10_frameTitle")) on = check->IsChecked();
            else on = runtime_->Model().Flag(L"frameCustomTitle")->Get();
            window_.SetCustomTitleBar(on ? EnsureCustomTitleBar() : nullptr);
            SetStatus(on ? L"窗口外框：已启用自定义标题栏" : L"窗口外框：已恢复系统标题栏");
        });
        runtime_->Action(L"frameTitleVisibleChanged", [this]() {
            bool on = true;
            if (auto check = runtime_->Native<CheckBox>(L"p10_frameVisible")) on = check->IsChecked();
            else on = runtime_->Model().Flag(L"frameTitleVisible")->Get();
            window_.SetTitleBarVisible(on);
            SetStatus(on ? L"窗口外框：标题栏可见" : L"窗口外框：标题栏已隐藏");
        });
        runtime_->Action(L"frameResizableChanged", [this]() {
            bool on = true;
            if (auto check = runtime_->Native<CheckBox>(L"p10_frameResize")) on = check->IsChecked();
            else on = runtime_->Model().Flag(L"frameResizable")->Get();
            window_.SetResizable(on);
            SetStatus(on ? L"窗口外框：允许调整大小" : L"窗口外框：已禁止调整大小");
        });
        runtime_->Action(L"presentAsyncChanged", [this]() {
            bool on = false;
            if (auto check = runtime_->Native<CheckBox>(L"p10_presentAsync")) on = check->IsChecked();
            window_.SetNonBlockingPresent(on);
            SetStatus(on ? L"渲染：非阻塞 Present 已开启" : L"渲染：非阻塞 Present 已关闭");
        });
        runtime_->Action(L"presentPacedChanged", [this]() {
            bool on = false;
            if (auto check = runtime_->Native<CheckBox>(L"p10_presentPaced")) on = check->IsChecked();
            window_.SetDisplayFramePacing(on);
            SetStatus(on ? L"渲染：高刷新帧节拍已开启" : L"渲染：高刷新帧节拍已关闭");
        });
        runtime_->Action(L"acrylicBlurChanged", [this]() {
            if (auto slider = runtime_->Native<Slider>(L"p10_blurSlider")) Window::AcrylicParams.blurAmount = slider->GetValue();
            Window::SetBackgroundParams(Backdrop::Acrylic, Window::AcrylicParams);
            SetStatus(L"亚克力模糊量：" + FormatFloat(Window::AcrylicParams.blurAmount, 1));
        });
        runtime_->Action(L"acrylicSaturationChanged", [this]() {
            if (auto slider = runtime_->Native<Slider>(L"p10_satSlider")) Window::AcrylicParams.saturation = slider->GetValue();
            Window::SetBackgroundParams(Backdrop::Acrylic, Window::AcrylicParams);
            SetStatus(L"亚克力饱和度：" + FormatFloat(Window::AcrylicParams.saturation, 2));
        });
        runtime_->Action(L"acrylicTintAlphaChanged", [this]() {
            if (auto slider = runtime_->Native<Slider>(L"p10_tintSlider")) Window::AcrylicParams.tint.a = slider->GetValue();
            Window::SetBackgroundParams(Backdrop::Acrylic, Window::AcrylicParams);
            SetStatus(L"亚克力色调 alpha：" + FormatFloat(Window::AcrylicParams.tint.a, 2));
        });
        runtime_->Action(L"acrylicNoiseChanged", [this]() {
            if (auto slider = runtime_->Native<Slider>(L"p10_noiseSlider")) Window::AcrylicParams.noiseOpacity = slider->GetValue();
            Window::SetBackgroundParams(Backdrop::Acrylic, Window::AcrylicParams);
            SetStatus(L"亚克力噪点：" + FormatFloat(Window::AcrylicParams.noiseOpacity, 3));
        });

        // ----- 选择、分割、拖放与设置 -----
        runtime_->Action(L"radioChoiceChanged", [this]() {
            int index = 0;
            if (auto radio = runtime_->Native<RadioGroup>(L"p11_radioV")) index = radio->GetSelectedIndex();
            const wchar_t* names[] = { L"单选 A", L"单选 B", L"单选 C", L"单选 D（禁用）" };
            const std::wstring text = std::wstring(L"RadioGroup 已选择：") + names[std::clamp(index, 0, 3)];
            SetStatus(text);
        });
        runtime_->Action(L"splitChanged", [this]() {
            if (auto split = runtime_->Native<SplitView>(L"demoSplit")) {
                const int percent = static_cast<int>(std::lround(split->GetSplitRatio() * 100.0f));
                const std::wstring text = L"SplitView SplitChanged：左栏 " + std::to_wstring(percent) + L"% / 右栏 " + std::to_wstring(100 - percent) + L"%";
                SetModelText(L"splitViewStatus", text);
                SetStatus(text);
            }
        });
        runtime_->Action(L"splitCollapseToggled", [this]() {
            bool on = true;
            if (auto check = runtime_->Native<CheckBox>(L"p12_collapseEnable")) on = check->IsChecked();
            if (auto split = runtime_->Native<SplitView>(L"demoSplit")) split->SetCollapseEnabled(on);
            const std::wstring text = on ? L"SplitView 折叠功能：已启用" : L"SplitView 折叠功能：已关闭";
            SetModelText(L"splitViewStatus", text);
            SetStatus(text);
        });
        runtime_->Action(L"splitThresholdChanged", [this]() {
            float threshold = 28.0f;
            if (auto number = runtime_->Native<NumberBox>(L"p12_threshold")) threshold = static_cast<float>(number->GetValue());
            if (auto split = runtime_->Native<SplitView>(L"demoSplit")) split->SetCollapseThreshold(threshold);
            const std::wstring text = L"SplitView 折叠阈值：" + FormatFloat(threshold, 0) + L" px";
            SetModelText(L"splitViewStatus", text);
            SetStatus(text);
        });

        runtime_->Action(L"dragTextSourceClick", [this]() {
            const std::wstring text = L"文本拖源已按下：按住并拖动即可把“ZufyUI 拖放示例文本”拖到其他应用。";
            SetModelText(L"actionNote", text);
            SetStatus(text);
        });
        runtime_->Action(L"dragFileSourceClick", [this]() {
            const std::wstring text = L"文件拖源已按下：按住并拖动即可把当前可执行文件拖到资源管理器或桌面。";
            SetModelText(L"actionNote", text);
            SetStatus(text);
        });
        runtime_->Action(L"nestedAnyA", [this]() {
            const std::wstring text = L"SettingsList 任意内容：按钮 A 已触发 Runtime::Action，嵌套 Expander 内容保持可交互。";
            SetModelText(L"actionNote", text);
            SetStatus(text);
        });
        runtime_->Action(L"nestedAnyB", [this]() {
            const std::wstring text = L"SettingsList 任意内容：按钮 B 已触发 Runtime::Action，并更新宿主状态。";
            SetModelText(L"actionNote", text);
            SetStatus(text);
        });

        // ----- 主题与 StyleProvider -----
        runtime_->Action(L"providerFluent", [this]() {
            window_.ClearStyleProvider();
            styleProviderName_ = L"默认 Fluent";
            SetStatus(L"StyleProvider：已恢复默认 Fluent（窗口重绘并重新解析全部资源规则）");
        });
        runtime_->Action(L"providerVendor", [this]() {
            window_.SetStyleProvider(EnsureVendorProvider());
            styleProviderName_ = L"厂商渐变";
            SetStatus(L"StyleProvider：厂商渐变已应用到 Button / Card / TabView / ListView");
        });
        runtime_->Action(L"providerGallery", [this]() {
            window_.SetStyleProvider(EnsureGalleryProvider());
            styleProviderName_ = L"Gallery 全控件";
            SetStatus(L"已应用 Gallery 样式，可在下方切换预览内容。");
        });
        runtime_->Action(L"providerCompact", [this]() {
            window_.SetStyleProvider(EnsureCompactProvider());
            styleProviderName_ = L"紧凑黑色";
            SetStatus(L"StyleProvider：紧凑黑色已应用（圆角收紧、深色按钮与列表悬停）");
        });
        runtime_->Action(L"providerCustom", [this]() {
            struct PaintDemoProvider final : StyleProvider {
                StyleSnapshot ResolveResources(const StyleQuery& query) const override {
                    StyleSnapshot out;
                    if (query.element && query.element->HasStyleClass(L"paint-demo-text"))
                        out.Set(StyleTokens::TextColor, Color::FromArgb(255, 255, 255, 255));
                    return out;
                }
                bool PaintOverride(const StylePaintContext& context,
                                   StylePaintLayer layer) const override {
                    if (layer != StylePaintLayer::Background || !context.query.element ||
                        !context.query.element->HasStyleClass(L"paint-demo"))
                        return false;
                    StyleFill fill = StyleFill::Radial(0.35f, 0.25f, 0.85f, 0.85f, {
                        { 0.0f, Color::FromArgb(235, 48, 145, 220) },
                        { 0.55f, Color::FromArgb(225, 82, 74, 190) },
                        { 1.0f, Color::FromArgb(230, 20, 28, 56) }
                    });
                    PaintStyleFill(context.renderTarget, context.bounds,
                        StyleCorners(14.0f), fill, 1.0f);
                    StrokeStyleBorder(context.renderTarget, context.bounds,
                        StyleCorners(14.0f), Color::FromArgb(180, 255, 255, 255), 1.5f);
                    return true;
                }
            };
            window_.SetStyleProvider(std::make_shared<PaintDemoProvider>());
            styleProviderName_ = L"径向自定义绘制";
            SetStatus(L"StyleProvider：第三层 PaintOverride 径向渐变 + 自定义背景绘制已应用");
        });
        runtime_->Action(L"themeWallButton", [this]() {
            SetStatus(L"Theme 控件墙按钮已点击；当前 Provider：" + styleProviderName_);
        });
        runtime_->Action(L"dslCardButton", [this]() {
            auto cell = runtime_->Model().Number(L"dslClickCount");
            cell->Set(cell->Get() + 1.0f);
            SetStatus(L"DSL 折叠卡片内按钮已执行，计数器已 +1");
        });

        auto applyEnvCombo = [this](int requested) {
            envComboIndex_ = ((requested % 9) + 9) % 9;
            const int themeIndex = envComboIndex_ / 3;
            const int backdropIndex = envComboIndex_ % 3;
            if (themeIndex == 0) {
                highContrastTheme_ = false;
                ThemeManager::SetLightAppTheme();
                window_.SetTheme(Theme::Light());
                runtime_->Model().Flag(L"darkMode")->Set(false);
                SetModelText(L"themeLabel", L"浅色");
            } else if (themeIndex == 1) {
                highContrastTheme_ = false;
                ThemeManager::SetDarkAppTheme();
                window_.SetTheme(Theme::Dark());
                runtime_->Model().Flag(L"darkMode")->Set(true);
                SetModelText(L"themeLabel", L"深色");
            } else {
                highContrastTheme_ = true;
                ThemeManager::SetAppTheme(Theme::HighContrast());
                window_.SetTheme(Theme::HighContrast());
                runtime_->Model().Flag(L"darkMode")->Set(false);
                SetModelText(L"themeLabel", L"高对比度");
            }
            backdropChoice_ = backdropIndex == 0 ? BackdropChoice::None : backdropIndex == 1 ? BackdropChoice::Acrylic : BackdropChoice::Mica;
            backdropTintFollow_ = true;
            ApplyBackdropChoice(backdropChoice_);
            window_.RequestThemeReapply();
            static const wchar_t* themes[] = { L"浅色", L"深色", L"高对比度" };
            static const wchar_t* backdrops[] = { L"无背景", L"亚克力", L"云母" };
            const std::wstring text = L"当前组合：" + std::to_wstring(envComboIndex_ + 1) + L"/9  →  " + themes[themeIndex] + L" + " + backdrops[backdropIndex];
            SetModelText(L"envComboLabel", text);
            SetStatus(text);
            RefreshStatus();
        };
        runtime_->Action(L"envPrev", [this, applyEnvCombo]() { applyEnvCombo(envComboIndex_ - 1); });
        runtime_->Action(L"envNext", [this, applyEnvCombo]() { applyEnvCombo(envComboIndex_ + 1); });
        runtime_->Action(L"envNestedButton", [this]() {
            const std::wstring text = L"PageHost 页中页按钮已点击：嵌套页仍由同一 Runtime 文档与同一 DComp 表面驱动。";
            SetModelText(L"actionNote", text);
            SetStatus(text);
        });
        runtime_->Action(L"envWallButton", [this]() {
            const std::wstring text = L"主题巡检控件墙按钮已点击；当前主题：" + runtime_->Model().Text(L"themeLabel")->Get();
            SetModelText(L"actionNote", text);
            SetStatus(text);
        });

        // ----- 原生 HWND 宿主边界与抽屉、布局实验室 -----
        auto setNativeStatus = [this](const std::wstring& text) {
            SetModelText(L"nativeStatus", text);
            SetStatus(text);
        };
        runtime_->Action(L"nativeWebLoad", [this, setNativeStatus]() {
            NavigateWebView();
        });
        runtime_->Action(L"nativeHideAll", [this, setNativeStatus]() {
            EnsureNativeViews();
            for (const auto& view : nativeViews_) if (view) view->SetVisible(false);
            if (webView_) webView_->SetVisible(false);
            setNativeStatus(L"已隐藏 " + std::to_wstring(nativeViews_.size()) + L" 个 HwndView（顶层浮窗立即隐藏）");
        });
        runtime_->Action(L"nativeShowAll", [this, setNativeStatus]() {
            EnsureNativeViews();
            for (const auto& view : nativeViews_) if (view) { view->SetObscured(false); view->SetVisible(true); }
            if (webView_) { webView_->SetVisible(true); if (!webHost_ || !webHost_->IsReady()) webView_->SetObscured(false); }
            setNativeStatus(L"已显示 " + std::to_wstring(nativeViews_.size()) + L" 个 HwndView");
        });
        runtime_->Action(L"nativeObscure", [this, setNativeStatus]() {
            EnsureNativeViews();
            for (const auto& view : nativeViews_) if (view) view->SetObscured(true);
            if (webView_) webView_->SetObscured(true);
            setNativeStatus(L"SetObscured(true)：HwndView 内容已让位给主窗口合成内容");
        });
        runtime_->Action(L"nativeUnobscure", [this, setNativeStatus]() {
            EnsureNativeViews();
            for (const auto& view : nativeViews_) if (view) view->SetObscured(false);
            if (webView_ && (!webHost_ || webHost_->IsReady())) webView_->SetObscured(false);
            setNativeStatus(L"SetObscured(false)：HwndView 已恢复可见");
        });

        runtime_->Action(L"drawerReset", [this]() {
            for (auto key : { L"drawerDevice", L"drawerAlarm", L"drawerUser" })
                runtime_->Model().Flag(key)->Set(true);
            if (auto active = runtime_->Native<CheckBox>(L"p23_activeOnly")) active->SetChecked(false);
            if (auto search = runtime_->Native<SearchBox>(L"p23_search")) search->SetQuery(L"");
            ApplyDrawerFilter(true);
        });
        runtime_->Action(L"drawerMarkersChanged", [this]() {
            if (auto chart = runtime_->Native<LineChart>(L"p23_line"))
                chart->SetShowMarkers(runtime_->Model().Flag(L"drawerMarkers")->Get());
        });
        runtime_->Action(L"drawerFilterChanged", [this]() { ApplyDrawerFilter(false); });

        auto layoutStatus = [this](const std::wstring& text) {
            SetModelText(L"actionNote", L"最近操作：" + text);
            SetStatus(L"布局实验室：最近操作 → " + text);
        };
        runtime_->Action(L"layoutLogin", [this, layoutStatus]() {
            std::wstring user = L"（未填写）";
            if (auto edit = runtime_->Native<TextBox>(L"p24_loginUser")) {
                if (!edit->GetText().empty()) user = edit->GetText();
            }
            bool hasPassword = false;
            if (auto pass = runtime_->Native<TextBox>(L"p24_loginPass")) hasPassword = !pass->GetText().empty();
            layoutStatus(std::wstring(L"登录：用户名「") + user + L"」，密码" + (hasPassword ? L"已填写" : L"为空"));
        });
        runtime_->Action(L"layoutQuery", [this, layoutStatus]() {
            std::wstring query, category = L"全部";
            if (auto edit = runtime_->Native<TextBox>(L"p24_toolSearch")) query = edit->GetText();
            if (auto combo = runtime_->Native<ComboBox>(L"p24_toolCombo")) category = combo->GetSelectedText();
            layoutStatus(L"查询：关键词「" + query + L"」，分类「" + category + L"」");
        });
        runtime_->Action(L"layoutReset", [this, layoutStatus]() {
            if (auto edit = runtime_->Native<TextBox>(L"p24_toolSearch")) edit->SetText(L"");
            if (auto combo = runtime_->Native<ComboBox>(L"p24_toolCombo")) combo->SetSelectedIndex(0);
            layoutStatus(L"已清空搜索并恢复分类为「全部」");
        });
        runtime_->Action(L"layoutSpaceButton", [this, layoutStatus]() {
            layoutStatus(L"右侧按钮（SpaceBetween 布局末端）已执行");
        });
        runtime_->Action(L"layoutGridSpan", [this, layoutStatus]() {
            if (auto button = runtime_->Native<Button>(L"p24_gridSpan")) button->SetText(L"跨两列 · 已点击");
            layoutStatus(L"Grid 跨两列按钮：已执行并更新按钮文案");
        });
        runtime_->Action(L"layoutGridRight", [this, layoutStatus]() {
            layoutStatus(L"Grid 第 2 行第 2 列按钮已执行（跨格坐标保持不变）");
        });
        auto filterShell = [this, layoutStatus]() {
            auto table = runtime_->Native<TableView>(L"p24_shellTable");
            auto search = runtime_->Native<SearchBox>(L"p24_shellSearch");
            auto side = runtime_->Native<ListView>(L"p24_shellSide");
            if (!table || !search || !side) return;
            const int selected = side->GetSelectedIndex();
            const auto query = search->GetQuery();
            table->SetFilter([view = table.get(), selected, query](int row) {
                if (selected == 1 && view->GetItemText(row, 1) != L"在线") return false;
                if (selected == 2 && view->GetItemText(row, 1) != L"离线") return false;
                for (int col = 0; col < view->GetColumnCount(); ++col)
                    if (view->GetItemText(row, col).find(query) != std::wstring::npos) return true;
                return false;
            });
            const int count = table->VisibleCount();
            int online = 0;
            for (int i = 0; i < count; ++i)
                if (table->GetItemText(table->SourceOfVisible(i), 1) == L"在线") ++online;
            const auto summary = L"共 " + std::to_wstring(count) + L" 个节点    ·    在线 " +
                std::to_wstring(online) + L"    ·    离线 " + std::to_wstring(count - online);
            if (auto label = runtime_->Native<Label>(L"p24_st1")) label->SetText(summary);
            layoutStatus(summary);
        };
        runtime_->Action(L"layoutShellFilter", filterShell);
        runtime_->Action(L"layoutShellRefresh", [this, filterShell]() {
            if (auto search = runtime_->Native<SearchBox>(L"p24_shellSearch")) search->SetQuery(L"");
            if (auto side = runtime_->Native<ListView>(L"p24_shellSide")) side->SetSelectedIndex(0);
            filterShell();
        });
        runtime_->Action(L"layoutShellCopy", [this, layoutStatus]() {
            auto table = runtime_->Native<TableView>(L"p24_shellTable");
            if (!table) return;
            std::wstring data;
            const int count = table->VisibleCount();
            for (int i = -1; i < count; ++i) {
                const int row = i < 0 ? -1 : table->SourceOfVisible(i);
                for (int col = 0; col < table->GetColumnCount(); ++col) {
                    if (col) data += L'\t';
                    data += row < 0 ? table->GetHeaderLabel(col) : table->GetItemText(row, col);
                }
                data += L"\r\n";
            }
            const std::wstring result = CopyToClipboard(data) ? L"已复制表头和 " +
                std::to_wstring(count) + L" 行数据" : L"剪贴板不可用，请重试";
            if (auto label = runtime_->Native<Label>(L"p24_shellDesc")) label->SetText(result);
            layoutStatus(result);
        });
        runtime_->Action(L"layoutFinalCancel", [this, layoutStatus]() {
            if (auto edit = runtime_->Native<TextBox>(L"p24_finalInput")) edit->SetText(L"");
            layoutStatus(L"取消：最后一行输入已清空");
        });
        runtime_->Action(L"layoutFinalSave", [this, layoutStatus]() {
            std::wstring value = L"（空）";
            if (auto edit = runtime_->Native<TextBox>(L"p24_finalInput")) if (!edit->GetText().empty()) value = edit->GetText();
            layoutStatus(L"保存：最后一行输入「" + value + L"」");
        });

        // ----- 弹窗行为页 -----
        runtime_->Action(L"popupPlacementChanged", [this]() {
            if (popup_ && popup_->IsValid()) {
                const int index = std::clamp(static_cast<int>(runtime_->Model().Number(L"popupPlacementIndex")->Get()), 0, 2);
                popup_->SetPlacement(static_cast<Window::Placement>(index));
            }
            RefreshPopupNote();
        });
        runtime_->Action(L"popupBoundsChanged", [this]() {
            if (popup_ && popup_->IsValid()) {
                const int index = std::clamp(static_cast<int>(runtime_->Model().Number(L"popupBoundsIndex")->Get()), 0, 2);
                popup_->SetMoveBounds(static_cast<Window::MoveBounds>(index));
            }
            RefreshPopupNote();
        });
        runtime_->Action(L"popupOpenTest", [this]() {
            if (popup_ && popup_->IsValid()) {
                popup_->Show();
                popup_->Raise();
                AppendPopupLog(L"已有测试弹窗：已显示并置顶");
                RefreshPopupNote();
                SetStatus(L"测试弹窗已显示并置顶");
                return;
            }
            popup_ = CreateBehaviorPopup(false);
            RefreshPopupNote();
            SetStatus(L"测试弹窗已打开：拖动主窗口验证 FollowOwner，拖动弹窗验证 MoveBounds");
        });
        runtime_->Action(L"popupRequestClose", [this]() {
            if (popup_ && popup_->IsValid()) {
                AppendPopupLog(L"调用 RequestClose(Programmatic)");
                popup_->RequestClose();
            } else {
                AppendPopupLog(L"没有可关闭的测试弹窗");
            }
            SetStatus(L"弹窗 RequestClose：若拦截开启则会被 CloseRequested 阻止");
        });
        runtime_->Action(L"popupForceClose", [this]() {
            if (popup_ && popup_->IsValid()) {
                AppendPopupLog(L"调用 ForceClose：绕过 CloseRequested 拦截");
                popup_->ForceClose();
            } else {
                AppendPopupLog(L"没有可强制关闭的测试弹窗");
            }
            SetStatus(L"已强制关闭测试弹窗");
        });
        runtime_->Action(L"popupCenterOwner", [this]() {
            runtime_->Model().Number(L"popupPlacementIndex")->Set(1.0f);
            if (popup_ && popup_->IsValid()) { popup_->SetPlacement(Window::Placement::CenterOwner); popup_->CenterOnOwner(); AppendPopupLog(L"已居中到 owner"); }
            RefreshPopupNote();
            SetStatus(L"弹窗位置：CenterOnOwner()");
        });
        runtime_->Action(L"popupCenterScreen", [this]() {
            runtime_->Model().Number(L"popupPlacementIndex")->Set(2.0f);
            if (popup_ && popup_->IsValid()) { popup_->SetPlacement(Window::Placement::CenterScreen); popup_->CenterOnScreen(); AppendPopupLog(L"已居中到当前屏幕"); }
            RefreshPopupNote();
            SetStatus(L"弹窗位置：CenterOnScreen()");
        });
        runtime_->Action(L"popupToggleFollow", [this]() {
            const bool next = !runtime_->Model().Flag(L"popupFollow")->Get();
            runtime_->Model().Flag(L"popupFollow")->Set(next);
            if (popup_ && popup_->IsValid()) popup_->SetFollowOwner(next);
            AppendPopupLog(std::wstring(L"FollowOwner = ") + (next ? L"开" : L"关"));
            RefreshPopupNote();
            SetStatus(next ? L"FollowOwner：开（拖动主窗口时子窗跟随）" : L"FollowOwner：关");
        });
        runtime_->Action(L"popupToggleBounds", [this]() {
            const int next = (std::clamp(static_cast<int>(runtime_->Model().Number(L"popupBoundsIndex")->Get()), 0, 2) + 1) % 3;
            runtime_->Model().Number(L"popupBoundsIndex")->Set(static_cast<float>(next));
            if (popup_ && popup_->IsValid()) popup_->SetMoveBounds(static_cast<Window::MoveBounds>(next));
            static const wchar_t* names[] = { L"无限制", L"限制在 owner 客户区", L"限制在当前显示器工作区" };
            AppendPopupLog(std::wstring(L"MoveBounds = ") + names[next]);
            RefreshPopupNote();
            SetStatus(std::wstring(L"MoveBounds：") + names[next]);
        });
        runtime_->Action(L"popupToggleClose", [this]() {
            const bool next = !runtime_->Model().Flag(L"popupCloseEnabled")->Get();
            runtime_->Model().Flag(L"popupCloseEnabled")->Set(next);
            if (popup_ && popup_->IsValid()) popup_->SetCloseEnabled(next);
            AppendPopupLog(std::wstring(L"CloseEnabled = ") + (next ? L"开" : L"关"));
            RefreshPopupNote();
            SetStatus(next ? L"弹窗关闭能力：允许" : L"弹窗关闭能力：禁止（仍可用 ForceClose）");
        });
        runtime_->Action(L"popupAddFollow", [this]() {
            Window* owner = popup_ && popup_->IsValid() ? popup_.get() : &window_;
            auto child = Application::Instance().CreateWindow(300, 170, L"FollowOwner 子窗", owner);
            if (!child) { AppendPopupLog(L"创建 FollowOwner 子窗失败"); return; }
            child->SetFollowOwner(true);
            child->SetMoveBounds(Window::MoveBounds::OwnerClient);
            if (auto root = child->GetRootColumnBox()) {
                auto label = std::make_shared<Label>(L"此子窗已启用 FollowOwner；拖动主窗口可观察跟随。");
                label->SetMargin(Thickness(16));
                label->SetTextOverflow(Label::TextOverflow::Wrap);
                root->AddChild(label);
            }
            extraWindows_.push_back(child);
            child->Show();
            child->CenterOnOwner();
            AppendPopupLog(L"已添加 FollowOwner 子窗");
            SetStatus(L"已创建并显示 FollowOwner 子窗");
        });
        runtime_->Action(L"popupInlineOpen", [this]() {
            if (auto anchor = runtime_->Native<Button>(L"p25_inlineBtn")) {
                if (auto flyout = anchor->GetFlyout()) {
                    if (flyout->ShowInteractive()) {
                        SetStatus(L"应用内连接设置 Flyout 已通过 ShowInteractive 打开");
                        return;
                    }
                }
            }
            SetStatus(L"应用内连接设置浮层不可用");
        });
        runtime_->Action(L"popupInlineApply", [this]() {
            AppendPopupLog(L"连接设置由 Flyout 内容里的“应用”按钮提交");
        });

        // ----- 扩展控件验收 -----
        runtime_->Action(L"extendedShowInfo", [this]() {
            if (auto bar = runtime_->Native<InfoBar>(L"p28_infoBar")) {
                static const InfoLevel levels[] = { InfoLevel::Info, InfoLevel::Success, InfoLevel::Warning, InfoLevel::Error };
                const int index = infoBarStep_++ % 4;
                static const wchar_t* names[] = { L"信息", L"成功", L"警告", L"错误" };
                bar->ShowMessage(std::wstring(L"InfoBar：") + names[index] + L"级别提示，点击右侧叉可关闭。", levels[index]);
                SetStatus(std::wstring(L"InfoBar 已显示：") + names[index]);
            }
        });
        runtime_->Action(L"extendedToggleClosable", [this]() {
            if (auto bar = runtime_->Native<InfoBar>(L"p28_infoBar")) {
                const bool next = !bar->IsClosable();
                bar->SetClosable(next);
                if (!bar->IsVisible()) bar->ShowMessage(L"InfoBar：已重新显示并更新关闭能力。", InfoLevel::Info);
                SetStatus(next ? L"InfoBar：关闭按钮已启用" : L"InfoBar：关闭按钮已禁用");
            }
        });
        runtime_->Action(L"extendedNavChanged", [this]() {
            if (auto nav = runtime_->Native<NavigationView>(L"p28_navView")) {
                SetStatus(L"NavigationView.pageChanged：当前页索引 " + std::to_wstring(nav->Selected()));
            }
        });
        runtime_->Action(L"extendedTeachingTip", [this]() {
            if (auto anchor = runtime_->Native<Button>(L"p28_tipBtn")) {
                if (!teachingTip_) {
                    teachingTip_ = TeachingTip(*anchor, L"TeachingTip", L"锚定在当前按钮下方的轻量引导，可用“知道了”关闭。");
                    teachingTip_->Opened.connect([] {});
                }
                if (teachingTip_->IsOpen()) teachingTip_->Hide();
                else teachingTip_->Show();
                SetStatus(teachingTip_->IsOpen() ? L"TeachingTip 已贴近按钮显示" : L"TeachingTip 已关闭");
            } else {
                SetStatus(L"TeachingTip 锚点按钮不存在");
            }
        });
        runtime_->Action(L"extendedTooltipClick", [this]() {
            SetStatus(L"RichToolTip 按钮已点击；悬停可查看标题、说明、快捷键与图片提示");
        });
        runtime_->Action(L"extendedHit", [this]() {
            ++extendedHitCount_;
            const std::wstring text = L"圆角命中：点击次数 " + std::to_wstring(extendedHitCount_);
            SetModelText(L"hitText", text);
            SetStatus(text + L"（命中区域严格按圆角半径裁剪）");
        });
        runtime_->Action(L"extendedInputLayers", [this]() {
            SetStatus(L"InputLayers：底层窗口接收输入，顶层可交互浮层优先命中；当前弹窗遵循同一分层规则");
        });
        runtime_->Action(L"extendedHotkeyChanged", [this]() {
            std::wstring chord = L"";
            if (auto hotkey = runtime_->Native<HotKeyBox>(L"p28_hotkey")) chord = hotkey->GetText();
            SetStatus(L"HotKeyBox.chordChanged：已记录快捷键「" + chord + L"」");
        });
        runtime_->Action(L"extendedAutoCompleteSubmitted", [this](const zd::EventContext& context) {
            std::wstring value = context.text.value_or(L"");
            if (value.empty()) {
                if (auto box = runtime_->Native<AutoCompleteBox>(L"p28_autoComplete")) value = box->GetSelectedText();
            }
            const std::wstring text = L"AutoCompleteBox.submitted：已提交「" + value + L"」";
            SetModelText(L"actionNote", text);
            SetStatus(text);
        });

        runtime_->Action(L"treeInlineToggleChanged", [this]() {
            bool on = false;
            if (auto toggle = runtime_->Native<ToggleSwitch>(L"p06_ctrlToggle")) on = toggle->IsOn();
            SetStatus(on ? L"TreeView 节点内控件：配置节点 1 已启用" : L"TreeView 节点内控件：配置节点 1 已停用");
        });
        runtime_->Action(L"treeCheckLinkedChanged", [this]() {
            if (syncingTreeMode_) return;
            syncingTreeMode_ = true;
            bool on = false;
            if (auto toggle = runtime_->Native<ToggleSwitch>(L"p07_checkLinked")) on = toggle->IsOn();
            if (!on) {
                on = true;
                if (auto toggle = runtime_->Native<ToggleSwitch>(L"p07_checkLinked")) toggle->SetOn(true);
            }
            runtime_->Model().Flag(L"treeCheckLinked")->Set(true);
            runtime_->Model().Flag(L"treeCheckIndependent")->Set(false);
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) tree->SetCheckMode(TreeView::CheckMode::Linked);
            SetStatus(L"TreeView 三态勾选：父子联动模式");
            syncingTreeMode_ = false;
        });
        runtime_->Action(L"treeCheckIndependentChanged", [this]() {
            if (syncingTreeMode_) return;
            syncingTreeMode_ = true;
            bool on = false;
            if (auto toggle = runtime_->Native<ToggleSwitch>(L"p07_checkIndependent")) on = toggle->IsOn();
            if (!on) {
                on = true;
                if (auto toggle = runtime_->Native<ToggleSwitch>(L"p07_checkIndependent")) toggle->SetOn(true);
            }
            runtime_->Model().Flag(L"treeCheckIndependent")->Set(true);
            runtime_->Model().Flag(L"treeCheckLinked")->Set(false);
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) tree->SetCheckMode(TreeView::CheckMode::Independent);
            SetStatus(L"TreeView 三态勾选：节点独立模式");
            syncingTreeMode_ = false;
        });
        runtime_->Action(L"treeMarqueeChanged", [this]() {
            bool on = true;
            if (auto check = runtime_->Native<CheckBox>(L"p07_boxToggle")) on = check->IsChecked();
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) tree->SetMarqueeEnabled(on);
            if (auto check = runtime_->Native<CheckBox>(L"p07_boxToggle")) check->SetLabel(on ? L"框选:开" : L"框选:关");
            SetStatus(on ? L"TreeView 框选：开" : L"TreeView 框选：关");
        });
        runtime_->Action(L"treeMarqueeSyncChanged", [this]() {
            bool on = true;
            if (auto check = runtime_->Native<CheckBox>(L"p07_boxSync")) on = check->IsChecked();
            if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) tree->SetMarqueeCheckSync(on);
            if (auto check = runtime_->Native<CheckBox>(L"p07_boxSync")) check->SetLabel(on ? L"框选同步勾选:开" : L"框选同步勾选:关");
            SetStatus(on ? L"TreeView 框选同步勾选：开" : L"TreeView 框选同步勾选：关");
        });
        runtime_->Action(L"textFontChanged", [this]() {
            std::wstring family;
            if (auto combo = runtime_->Native<ComboBox>(L"p13_fontCombo")) family = combo->GetSelectedText();
            if (auto edit = runtime_->Native<TextEdit>(L"p13_codeEditor")) edit->SetFontFamily(family);
            if (auto editor = runtime_->Native<CodeEditor>(L"p13_proCode")) editor->SetFontFamily(family);
            SetStatus(family.empty() ? L"TextEdit 字体：未选择" : L"TextEdit 字体已切换为「" + family + L"」");
        });

        // ----- 设备工作台 -----
        auto overviewExt = [this](const std::wstring& text) {
            runtime_->Model().Text(L"overviewExtStatus")->Set(text);
            SetStatus(L"设备工作台 · " + text);
        };
        auto describeChord = [](const KeyChord& chord) {
            std::wstring text;
            if (chord.ctrl) text += L"Ctrl + ";
            if (chord.alt) text += L"Alt + ";
            if (chord.shift) text += L"Shift + ";
            if (chord.key >= 32 && chord.key < 127) text.push_back(static_cast<wchar_t>(chord.key));
            else text += L"VK_" + std::to_wstring(chord.key);
            return text;
        };
        runtime_->Action(L"overviewShortcutChanged", [overviewExt, describeChord](const zd::EventContext& context) {
            const KeyChord chord = context.chord.value_or(KeyChord{});
            overviewExt(L"ShortcutRecorder 已录制「" + describeChord(chord) + L"」");
        });
        runtime_->Action(L"overviewShortcutRejected", [overviewExt, describeChord](const zd::EventContext& context) {
            const KeyChord chord = context.chord.value_or(KeyChord{});
            overviewExt(L"ShortcutRecorder 拒绝「" + describeChord(chord) + L"」：快捷键必须包含 Ctrl");
        });
        runtime_->Action(L"overviewRatingChanged", [overviewExt](const zd::EventContext& context) {
            overviewExt(L"Rating.valueChanged → " + std::to_wstring(context.index.value_or(0)) + L" 星");
        });
        runtime_->Action(L"overviewSegmentChanged", [this]() {
            if (auto pages = runtime_->Native<Pagination>(L"p29_pagination")) pages->GoTo(1);
            ShowDevicePage();
        });
        runtime_->Action(L"overviewPageChanged", [this]() { ShowDevicePage(); });
        runtime_->Action(L"overviewTagsChanged", [overviewExt](const zd::EventContext& context) {
            std::wstring joined;
            for (const auto& tag : context.tags) {
                if (!joined.empty()) joined += L"、";
                joined += tag;
            }
            overviewExt(L"TagInput.tagsChanged → " + std::to_wstring(context.tags.size()) + L" 个标签：" + joined);
        });
        runtime_->Action(L"overviewDataGridDoubleClick", [overviewExt](const zd::EventContext& context) {
            const int row = context.index.value_or(static_cast<int>(context.number.value_or(-1.0)));
            const int column = static_cast<int>(context.secondNumber.value_or(-1.0));
            overviewExt(L"DataGrid.cellDoubleClicked → 行 " + std::to_wstring(row + 1) + L" / 列 " + std::to_wstring(column + 1));
        });
        runtime_->Action(L"overviewDiagramSelection", [overviewExt](const zd::EventContext& context) {
            const int index = context.index.value_or(-1);
            overviewExt(index >= 0 ? L"DiagramCanvas 已选中节点 " + std::to_wstring(index) : L"DiagramCanvas 已清除选择");
        });
    }

    void ApplyDrawerFilter(bool announce) {
        auto list = runtime_->Native<ListView>(L"p23_deviceList");
        bool device = true, alarm = true, user = true;
        if (auto check = runtime_->Native<CheckBox>(L"p23_panelDevice")) device = check->IsChecked();
        if (auto check = runtime_->Native<CheckBox>(L"p23_panelAlarm")) alarm = check->IsChecked();
        if (auto check = runtime_->Native<CheckBox>(L"p23_panelUser")) user = check->IsChecked();
        std::wstring query;
        if (auto search = runtime_->Native<SearchBox>(L"p23_search")) query = search->GetQuery();
        bool activeOnly = false;
        if (auto active = runtime_->Native<CheckBox>(L"p23_activeOnly")) activeOnly = active->IsChecked();
        int shown = 0;
        if (list) {
            ListView* raw = list.get();
            list->SetFilter([raw, device, alarm, user, query, activeOnly](int source) {
                const std::wstring text = raw->GetItemText(source);
                const bool isAlarm = text.find(L"告警") != std::wstring::npos;
                const bool isUser = text.find(L"用户") != std::wstring::npos;
                const bool isDevice = !isAlarm && !isUser;
                if (isAlarm && !alarm) return false;
                if (isUser && !user) return false;
                if (isDevice && !device) return false;
                if (activeOnly && (text.find(L"B-07") != std::wstring::npos ||
                    text.find(L"离线") != std::wstring::npos || text.find(L"李工") != std::wstring::npos)) return false;
                if (!query.empty() && text.find(query) == std::wstring::npos) return false;
                return true;
            });
            shown = list->VisibleCount();
        }
        if (auto label = runtime_->Native<Label>(L"p23_resultCount")) label->SetText(L"共 " + std::to_wstring(shown) + L" 项");
        if (announce) SetStatus(L"筛选已重置");
    }

    void ConfigureExtendedRuntime() {
        if (IsNativePage()) ConfigureWebViewHost();
        ConfigureControlDefaults();
        gallery::Decorate(*runtime_);
        for (const wchar_t* id : { L"p13_stressInfo", L"p25_openNote", L"p03_pageBReadout",
                 L"p01_previewComboStatus", L"p01_splitStatus", L"p03_pageAColor",
                 L"p04_listInfo", L"p00_runtimeCurrent", L"p04_asyncStatus", L"p06_lazyStatus", L"p06_labelHint" }) {
            if (auto label = runtime_->Native<Label>(id)) label->SetTextOverflow(Label::TextOverflow::Wrap);
        }
        ConfigureVisualDefaults();
        ConfigureDataEditors();
        ConfigureExtendedWidgets();
        ConfigureMultiWindowExtras();
        ConfigureListProviders();
        ConfigureTableProviders();
        ConfigureTreeProviders();
        ConfigureDragAndDrop();
        ConfigureProviderDemo();
        ConfigureTextStressDemo();
        ConfigureInlineFlyout();
        ConfigureBreadcrumbDemo();
        ConfigureOverviewExtendedControls();
        ConfigureRuntimeEnvironment();
    }

    void ConfigureRuntimeEnvironment() {
        const bool warp = GetActiveRenderDriver() == RenderDriver::WARP;
        std::wstring device = GetRenderDeviceName();
        std::wstring text = warp ? L"WARP（软件渲染）" : L"GPU（硬件渲染）";
        if (!device.empty()) text += L" — " + device;
        if (auto current = runtime_->Native<Label>(L"p00_runtimeCurrent")) current->SetText(text);
        if (auto button = runtime_->Native<Button>(L"p00_runtimeButton")) button->SetText(warp ? L"使用 GPU" : L"使用 WARP");
    }

    // The device samples are deterministic. A filter always selects a subset
    // of the same twelve records, and page numbers are one-based.
    void ShowDevicePage() {
        auto filter = runtime_->Native<SegmentedControl>(L"p29_segment");
        auto pages = runtime_->Native<Pagination>(L"p29_pagination");
        auto grid = runtime_->Native<DataGrid>(L"p29_dataGrid");
        if (!filter || !pages || !grid || grid->GetColumnCount() < 4) return;
        const int mode = std::clamp(filter->Selected(), 0, 2);
        const int count = mode == 0 ? 12 : 6;
        pages->SetPageCount(count / 3);
        const int first = (pages->CurrentPage() - 1) * 3;
        auto guard = grid->RenderGuard();
        grid->SetRowCount(3);
        if (lastGridColumn_ == 0) {
            for (int col = 0; col < 4; ++col) grid->SetColumnWidth(col, 112.0f);
        }
        const wchar_t* zones[] = {L"上海", L"杭州", L"深圳"};
        for (int r = 0; r < 3; ++r) {
            const int id = mode == 0 ? first + r : (first + r) * 2 + mode - 1;
            grid->SetItem(r, 0, L"EDGE-" + std::to_wstring(101 + id));
            grid->SetItem(r, 1, zones[id % 3]);
            grid->SetItem(r, 2, id % 2 ? L"维护" : L"在线");
            grid->SetItem(r, 3, id % 2 ? L"—" : std::to_wstring(9 + id * 3) + L" ms");
        }
        StyleDeviceRows(*grid);
        runtime_->Model().Text(L"overviewExtStatus")->Set(
            L"第 " + std::to_wstring(first + 1) + L" – " + std::to_wstring(first + 3) +
            L" 台，共 " + std::to_wstring(count) + L" 台    ·    双击单元格查看位置");
    }

    void ConfigureOverviewExtendedControls() {
        ShowDevicePage();
        if (auto recorder = runtime_->Native<ShortcutRecorder>(L"p29_shortcut")) {
            recorder->Accept = [](KeyChord chord) { return chord.ctrl && chord.key != 0; };
        }
        if (auto rating = runtime_->Native<Rating>(L"p29_rating")) {
            if (rating->GetValue() < 0 || rating->GetValue() > 5) rating->SetValue(4);
        }
    }

    void ConfigureBreadcrumbDemo() {
        auto crumb = runtime_->Native<Breadcrumb>(L"p28_breadcrumb");
        if (!crumb) return;
        if (crumb->GetPath().empty()) crumb->SetPathText(entryPath_.parent_path().wstring());
        crumb->SetEditable(true);
        crumb->SetPathValidator([](const std::wstring& path) {
            if (path.empty()) return false;
            const DWORD attributes = GetFileAttributesW(path.c_str());
            return attributes != INVALID_FILE_ATTRIBUTES;
        });
        if (!ShouldHookHostSignal(crumb)) return;
        crumb->PathChanged.connect([this](const std::wstring& path) {
            SetModelText(L"breadcrumbStatus", L"Breadcrumb 路径已更新：" + path);
        });
        crumb->EditCommitted.connect([this](const std::wstring& path) {
            const std::wstring text = L"Breadcrumb 已提交地址：" + path;
            SetModelText(L"breadcrumbStatus", text);
            SetStatus(text);
        });
        crumb->ValidationFailed.connect([this](const std::wstring& path) {
            const std::wstring text = L"Breadcrumb 校验失败：路径不存在或不可访问 · " + path;
            SetModelText(L"breadcrumbStatus", text);
            SetStatus(text);
        });
        crumb->Navigate.connect([this](int index) {
            SetModelText(L"breadcrumbStatus", L"Breadcrumb 导航到第 " + std::to_wstring(index + 1) + L" 段");
        });
    }

    void ConfigureInlineFlyout() {
        auto anchor = runtime_->Native<Button>(L"p25_inlineBtn");
        if (!anchor) return;
        auto existing = anchor->GetFlyout();
        if (existing && existing->GetContent()) return;
        auto flyout = std::make_shared<Flyout>();
        auto body = std::make_shared<ColumnBox>();
        body->SetSpacing(8.0f);
        body->AddChild(std::make_shared<Label>(L"连接设置"));
        auto address = std::make_shared<TextBox>();
        address->SetText(L"localhost");
        address->SetPlaceholder(L"主机地址");
        address->SetFillWidth(true);
        body->AddChild(address);
        auto apply = std::make_shared<Button>(L"应用");
        apply->SetAutoSizeToText(false);
        apply->SetWidth(76.0f);
        apply->Clicked.connect([this, address]() {
            const std::wstring text = L"连接地址：" + address->GetText();
            SetModelText(L"inlineConnectionStatus", L"已应用连接地址：" + address->GetText());
            AppendPopupLog(text);
            SetStatus(text);
        });
        body->AddChild(apply);
        flyout->SetContent(body);
        flyout->SetTrigger(FlyoutTrigger::Click);
        flyout->SetPlacement(FlyoutPlacement::Bottom);
        flyout->SetAlignment(FlyoutAlignment::Start);
        flyout->SetPinnable(true);
        flyout->SetDraggable(true);
        flyout->Opened.connect([this]() {
            SetModelText(L"inlineConnectionStatus", L"连接设置浮层已打开：可编辑主机地址、置顶或拖动。");
            AppendPopupLog(L"Flyout Opened");
        });
        flyout->Closed.connect([this]() {
            AppendPopupLog(L"Flyout Closed");
        });
        anchor->SetFlyout(flyout);
    }

    void ConfigureTextStressDemo() {
        // The original demo opens the stress page with 100000 lines already
        // populated. Keep JSON light and hydrate once through the same public
        // action the rebuild button uses. Reused controls survive hot reload.
        if (auto edit = runtime_->Native<TextEdit>(L"p13_stressView")) {
            if (edit->LineCount() < 1000) runtime_->Invoke(L"textStressRebuild");
        }
    }

    void ConfigureProviderDemo() {
        if (auto card = runtime_->Native<Card>(L"p19_paintCard")) {
            if (!card->HasStyleClass(L"paint-demo")) card->AddStyleClass(L"paint-demo");
            card->SetUseCache(false);
        }
        if (auto label = runtime_->Native<Label>(L"p19_paintLabel")) {
            if (!label->HasStyleClass(L"paint-demo-text")) label->AddStyleClass(L"paint-demo-text");
        }
    }

    void ConfigureWebViewHost() {
        auto card = runtime_->Native<Card>(L"p22_webCard");
        if (!card) return;
        if (webHost_ && webBody_ && card->GetContent() == webBody_) {
            if (!webHost_->IsReady()) webHost_->Initialize(ZufyUIDemo::DefaultWebView2Url);
            return;
        }
        if (webHost_) {
            webHost_->Close();
            webHost_.reset();
        }
        auto body = std::make_shared<ColumnBox>();
        body->SetFillWidth(true);
        body->SetSpacing(8.0f);
        auto heading = std::make_shared<Label>(L"WebView2 / HwndView");
        heading->SetFontSize(16.0f);
        heading->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
        body->AddChild(heading);
        auto urlRow = std::make_shared<RowBox>();
        urlRow->SetFillWidth(true);
        urlRow->SetSpacing(8.0f);
        urlRow->SetCrossAlign(LayoutAlignment::Center);
        auto url = std::make_shared<TextBox>();
        url->SetAutomationId(L"p22_webUrl");
        url->SetFillWidth(true);
        url->SetHeight(34.0f);
        url->SetText(ZufyUIDemo::DefaultWebView2Url);
        urlRow->AddChild(url);
        auto load = std::make_shared<Button>(L"加载");
        load->SetAutomationId(L"p22_webLoadReal");
        load->SetWidth(92.0f);
        load->Clicked.connect([this]() { NavigateWebView(); });
        urlRow->AddChild(load);
        body->AddChild(urlRow);
        auto status = std::make_shared<Label>(L"准备初始化 WebView2…");
        status->SetFillWidth(true);
        status->SetTextOverflow(Label::TextOverflow::Wrap);
        body->AddChild(status);
        auto view = std::make_shared<WebView>(window_.GetHwnd());
        view->SetFillWidth(true);
        view->SetHeight(340.0f);
        body->AddChild(view);
        webUrlInput_ = url;
        webViewStatus_ = status;
        webView_ = view;
        webHost_ = std::make_shared<ZufyUIDemo::WebView2Host>(view);
        webHost_->SetStatusCallback([this](std::wstring_view text, bool error) {
            const std::wstring value(text);
            if (webViewStatus_) {
                webViewStatus_->SetText(value);
                webViewStatus_->SetTextColor(ThemeManager::AppTheme().Get(error ? ThemeRole::Danger : ThemeRole::TextSecondary));
            }
            runtime_->Model().Text(L"nativeStatus")->Set(value);
            if (error) SetStatus(value);
        });
        card->SetContent(body);
        webBody_ = body;
        if (!webClosedHooked_) {
            webClosedHooked_ = true;
            window_.Closed.connect([this]() { if (webHost_) webHost_->Close(); });
        }
        std::weak_ptr<ZufyUIDemo::WebView2Host> pending = webHost_;
        detail::QueueToUIThread([pending]() {
            if (auto host = pending.lock()) host->Initialize(ZufyUIDemo::DefaultWebView2Url);
        });
    }

    void NavigateWebView() {
        if (!webHost_) {
            const std::wstring text = L"WebView2 宿主尚未初始化";
            runtime_->Model().Text(L"nativeStatus")->Set(text);
            SetStatus(text);
            return;
        }
        const std::wstring url = webUrlInput_ ? webUrlInput_->GetText() : std::wstring(ZufyUIDemo::DefaultWebView2Url);
        if (!webHost_->Navigate(url)) {
            const std::wstring text = L"WebView2 导航失败：" + webHost_->GetStatus();
            runtime_->Model().Text(L"nativeStatus")->Set(text);
            SetStatus(text);
        } else {
            SetStatus(L"WebView2：正在加载 " + url);
        }
    }

    void ConfigureControlDefaults() {
        if (auto button = runtime_->Native<Button>(L"p01_richPreview")) {
            if (!button->HasContent()) {
                auto rich = std::make_shared<RowBox>();
                rich->SetSpacing(6.0f);
                rich->SetCrossAlign(LayoutAlignment::Center);
                rich->AddChild(std::make_shared<Label>(L"富文本"));
                auto badge = std::make_shared<Label>(L"NEW");
                badge->SetTextColor(Color::FromArgb(255, 255, 255, 255));
                badge->SetBackgroundColor(Color::FromArgb(255, 210, 60, 60));
                badge->SetBackgroundCornerRadius(4.0f);
                badge->SetPadding(Thickness(5, 1, 5, 1));
                rich->AddChild(badge);
                button->SetContent(rich);
            }
        }
        for (const wchar_t* id : { L"p02_pathPicker", L"p28_pathPicker" }) {
            if (auto picker = runtime_->Native<PathPicker>(id)) {
                picker->SetTitle(L"选择文件（右侧按钮打开 Shell 文件选择）");
                picker->SetMode(PathPicker::Mode::OpenFile);
                if (picker->GetPath().empty()) (void)picker->SetPath(entryPath_.wstring());
                picker->GetEditor()->SetAccessibleName(L"选择文件");
                picker->GetBrowseButton()->SetAccessibleName(L"浏览文件");
                picker->GetBrowseButton()->SetToolTip(L"浏览文件");
            }
        }
        if (auto tree = runtime_->Native<TreeView>(L"treeAdvanced")) {
            tree->SetSelectionMode(TreeView::SelectionMode::Extended);
            tree->SetColumnWidth(0, 244.0f);
            tree->SetColumnWidth(1, 100.0f);
            tree->SetColumnWidth(2, 120.0f);
            tree->SetCheckMode(runtime_->Model().Flag(L"treeCheckLinked")->Get()
                ? TreeView::CheckMode::Linked : TreeView::CheckMode::Independent);
            tree->SetMarqueeEnabled(runtime_->Model().Flag(L"treeMarqueeEnabled")->Get());
            tree->SetMarqueeCheckSync(runtime_->Model().Flag(L"treeMarqueeSync")->Get());
            if (treeAdvancedHooksOwner_.lock().get() != tree.get()) {
                treeAdvancedHooksOwner_ = tree;
                tree->SelectionChangedMulti.connect([this](std::vector<std::shared_ptr<TreeNode>> nodes) {
                    const std::wstring text = L"选中 " + std::to_wstring(nodes.size()) + L" 个节点";
                    runtime_->Model().Text(L"treeSelected")->Set(text);
                    SetStatus(L"TreeView：" + text);
                });
                tree->ItemCheckStateChanged.connect([this](std::shared_ptr<TreeNode> node, TreeNode::CheckState state) {
                    const std::wstring name = node && !node->columns.empty() && node->columns[0] ? node->columns[0]->GetText() : L"节点";
                    const std::wstring text = name + (state == TreeNode::CheckState::Checked ? L" 已勾选" :
                        (state == TreeNode::CheckState::PartiallyChecked ? L" 部分勾选" : L" 取消勾选"));
                    runtime_->Model().Text(L"treeSelected")->Set(text);
                    SetStatus(L"TreeView：" + text);
                });
                tree->ItemDoubleClicked.connect([this](std::shared_ptr<TreeNode> node) {
                    const std::wstring name = node && !node->columns.empty() && node->columns[0] ? node->columns[0]->GetText() : L"节点";
                    const std::wstring text = L"双击节点：" + name;
                    runtime_->Model().Text(L"actionNote")->Set(text);
                    SetStatus(text);
                });
            }
            const auto nodes = tree->GetVisibleNodes();
            std::shared_ptr<TreeNode> project;
            for (const auto& node : nodes) {
                if (!node || node->columns.empty() || !node->columns[0]) continue;
                const std::wstring name = node->columns[0]->GetText();
                const bool folder = name == L"我的项目" || name == L"src" || name == L"docs" || name == L"build";
                node->icon = folder ? L"\u25A0" : L"\u2022";
                if (name == L"我的项目" || name == L"src" || name == L"main.cpp" || name == L"ui.cpp" || name == L"docs") {
                    node->checkable = true;
                    node->checkState = (name == L"我的项目" || name == L"src")
                        ? TreeNode::CheckState::PartiallyChecked
                        : (name == L"main.cpp" ? TreeNode::CheckState::Checked : TreeNode::CheckState::Unchecked);
                }
                if (name == L"我的项目") project = node;
            }
            if (project) tree->SetSelectedNode(project);
            tree->RefreshNodeLabels();
        }
        if (auto drawer = runtime_->Native<Drawer>(L"mainDrawer")) {
            const int mode = std::clamp(static_cast<int>(std::lround(runtime_->Model().Number(L"drawerModeIndex")->Get())), 0, 2);
            drawer->SetSurfaceOpacity(0.97f);
            drawer->SetMode(static_cast<DrawerMode>(mode));
            drawer->SetModal(mode == 0);
        }
        if (auto split = runtime_->Native<SplitView>(L"demoSplit")) {
            split->SetMinFirst(120.0f);
            split->SetMinSecond(120.0f);
            if (splitHooksOwner_.lock().get() != split.get()) {
                splitHooksOwner_ = split;
                split->CollapsedChanged.connect([this](int side) {
                    const std::wstring text = side == 1 ? L"状态：左栏已折叠" : (side == 2 ? L"状态：右栏已折叠" : L"状态：两栏均已展开");
                    runtime_->Model().Text(L"splitViewStatus")->Set(text);
                    SetStatus(L"SplitView：" + text);
                });
            }
        }
        if (auto tabs = runtime_->Native<TabView>(L"demoTabs")) {
            if (tabHooksOwner_.lock().get() != tabs.get()) {
                tabHooksOwner_ = tabs;
                tabs->TabCloseRequested.connect([this, tabs = tabs.get()](int index) {
                    const int countBefore = tabs->GetTabCount();
                    tabs->RemoveTab(index);
                    SetStatus(L"TabView：已关闭页签 #" + std::to_wstring(index + 1) + L"（" +
                        std::to_wstring(countBefore) + L" → " + std::to_wstring(tabs->GetTabCount()) + L"）");
                });
            }
        }
        if (auto radio = runtime_->Native<RadioGroup>(L"p11_radioV")) {
            if (auto button = radio->GetButton(3)) button->SetEnabled(false);
        }
        ZufyUI::MessageBox::SetLanguage(ZufyUI::MessageBox::Lang::Chinese);
        DataEditController::SetLanguage(DataEditController::Lang::Chinese);
        ApplyDrawerFilter(false);
        RefreshPopupNote();
    }

    void StyleDeviceRows(DataGrid& grid) {
        const auto& theme = ThemeManager::AppTheme();
        auto batch = grid.RenderGuard();
        for (int r = 0; r < grid.GetRowCount() && r < 3; ++r) {
            const bool online = grid.GetItemText(r, 2) == L"在线";
            grid.SetCellTextColor(r, 2, gallery::Ink(theme.isDark
                ? (online ? 0x7CEBD2 : 0xFFCA83) : (online ? 0x006754 : 0x8B5000)));
        }
    }

    void ConfigureVisualDefaults() {
        const Theme& active = ThemeManager::AppTheme();
        if (auto grid = runtime_->Native<DataGrid>(L"p29_dataGrid")) {
            grid->SetGridVisible(false);
            grid->SetHeaderHeight(34.0f);
            grid->SetRowHeight(36.0f);
            StyleDeviceRows(*grid);
        }
        if (auto list = runtime_->Native<ListView>(L"demoList"))
            list->SetItemTextColor(3, gallery::Ink(active.isDark ? 0xFFA894 : 0xA63319));
        // Square brand icon for the 48x48 original/rotated/mirrored samples;
        // the wide product banner is only for the large ImageViewer preview.
        const auto assetPath = entryPath_.parent_path() / L"assets" / L"app-icon.png";
        if (auto base = Image::FromFile(assetPath.wstring())) {
            if (auto label = runtime_->Native<Label>(L"p08_imgOrig")) {
                label->SetImage(base->Scaled(48, 48));
                label->SetIconSize(48.0f, 48.0f);
            }
            if (auto label = runtime_->Native<Label>(L"p08_imgRot")) {
                label->SetImage(base->Scaled(48, 48)->Rotated(45));
                label->SetIconSize(48.0f, 48.0f);
            }
            if (auto label = runtime_->Native<Label>(L"p08_imgMirror")) {
                label->SetImage(base->Scaled(48, 48)->Mirrored(true, false));
                label->SetIconSize(48.0f, 48.0f);
            }
        }
        if (auto row = runtime_->Native<RowBox>(L"p08_iconRow")) {
            const Theme& theme = ThemeManager::AppTheme();
            const Color text = theme.Get(ThemeRole::Text);
            const Color accent = theme.Get(ThemeRole::Accent);
            const Color danger = theme.Get(ThemeRole::Danger);
            const Color success = theme.Get(ThemeRole::Success);
            const Color warning = theme.Get(ThemeRole::Warning);
            row->ClearChildren();
            const std::pair<Icon, Color> icons[] = {
                { Icon::Home, text }, { Icon::Search, accent }, { Icon::Settings, text }, { Icon::Favorite, danger },
                { Icon::Add, success }, { Icon::Delete, danger }, { Icon::Edit, text }, { Icon::Copy, text },
                { Icon::Info, accent }, { Icon::Warning, warning }, { Icon::Error, danger }, { Icon::Success, success },
                { Icon::Person, text }, { Icon::Folder, warning }, { Icon::Image, accent }, { Icon::ChevronRight, text }
            };
            for (const auto& [icon, color] : icons) row->AddChild(std::make_shared<FontIcon>(icon, 16.0f, color));
        }
        if (auto row = runtime_->Native<RowBox>(L"p08_sizeRow")) {
            const Color accent = ThemeManager::AppTheme().Get(ThemeRole::Accent);
            row->ClearChildren();
            for (float size : { 14.0f, 20.0f, 28.0f, 40.0f }) {
                row->AddChild(std::make_shared<FontIcon>(Icon::Settings, size, accent));
            }
        }
    }

    void ConfigureDataEditors() {
        if (auto list = runtime_->Native<ListView>(L"demoList")) {
            ListView* raw = list.get();
            list->SetUseCache(false);
            list->SetSelectionMode(ListView::SelectionMode::Extended);
            list->SetItemDisabled(2, true);
            list->SetItemToolTip(1, L"这是第 2 项的提示");
            list->SetSortComparator([](const std::wstring& a, const std::wstring& b) { return a < b; });
            list->SetShowSortIndicator(true);
            list->SetEditValidator([](const DataEditRequest&, const std::wstring& value) {
                return value.empty() ? DataEditResult::Reject(L"列表内容不能为空") : DataEditResult::Accept();
            });
            list->SetEditCommitter([this, raw](const DataEditRequest& request, const std::wstring& value) {
                raw->SetItem(request.row, value);
                runtime_->Model().Text(L"listReadout")->Set(L"已编辑：" + value);
                return DataEditResult::Accept();
            });
        }
        if (auto table = runtime_->Native<TableView>(L"demoTable")) {
            TableView* raw = table.get();
            table->SetSelectionMode(TableView::SelectionMode::Row);
            table->SetCurrentCellNoScroll(0, 0);
            table->SetColumnWidth(0, 120.0f);
            table->SetColumnWidth(1, 80.0f);
            table->SetColumnWidth(2, 120.0f);
            table->SetColumnWidth(3, 156.0f);
            table->SetShowSortIndicator(true);
            table->SetGridVisible(false);
            table->SetRowHeight(32.0f);
            table->SetCellToolTip(0, 0, L"第一行的提示");
            table->SetColumnAlignment(1, TextHAlign::Center);
            table->SetColumnAlignment(2, TextHAlign::Center);
            table->SetRowHeightAt(3, 44.0f);
            table->SetRowDisabled(5, true);
            table->SetEditor(DataEditKind::Text);
            table->SetColumnEditor(1, DataEditKind::Number);
            table->SetColumnEditor(2, DataEditKind::Choice, { L"北京", L"上海", L"广州" });
            table->SetEditValidator([](const DataEditRequest&, const std::wstring& value) {
                return value.empty() ? DataEditResult::Reject(L"单元格不能为空") : DataEditResult::Accept();
            });
            table->SetEditCommitter([this, raw](const DataEditRequest& request, const std::wstring& value) {
                raw->SetItem(request.row, request.column, value);
                const std::wstring text = L"已编辑单元格：行 " + std::to_wstring(request.row + 1) +
                    L" / 列 " + std::to_wstring(request.column + 1) + L" = " + value;
                runtime_->Model().Text(L"tableReadout")->Set(text);
                SetStatus(text);
                return DataEditResult::Accept();
            });
        }
        if (auto tree = runtime_->Native<TreeView>(L"treeBasic")) {
            TreeView* raw = tree.get();
            tree->SetUseCache(false);
            tree->SetGridVisible(false);
            tree->SetColumnWidth(0, 250.0f);
            tree->SetColumnWidth(1, 150.0f);
            if (tree->GetRootCount() > 0) {
                auto root = tree->GetRootAt(0);
                tree->SetSelectedNode(root);
                auto visible = tree->GetVisibleNodes();
                if (visible.size() > 2 && visible[2]) visible[2]->tooltip = L"这是一个可展开的文件夹节点";
            }
            tree->SetEditor(DataEditKind::Text);
            tree->SetColumnEditor(1, DataEditKind::Choice, { L"文件夹", L"文件" });
            tree->SetEditValidator([](const DataEditRequest&, const std::wstring& value) {
                return value.empty() ? DataEditResult::Reject(L"节点内容不能为空") : DataEditResult::Accept();
            });
            tree->SetEditCommitter([this, raw](const DataEditRequest& request, const std::wstring& value) {
                if (!request.node || request.column < 0 ||
                    request.column >= static_cast<int>(request.node->columns.size()))
                    return DataEditResult::Reject(L"节点已失效");
                if (auto& label = request.node->columns[static_cast<std::size_t>(request.column)]) label->SetText(value);
                raw->RefreshNodeLabels();
                const std::wstring text = L"已编辑树节点：第 " + std::to_wstring(request.column + 1) + L" 列 = " + value;
                runtime_->Model().Text(L"actionNote")->Set(text);
                SetStatus(text);
                return DataEditResult::Accept();
            });
            if (treeBasicHooksOwner_.lock().get() != tree.get()) {
                treeBasicHooksOwner_ = tree;
                tree->SelectionChanged.connect([this](std::shared_ptr<TreeNode> node) {
                    const std::wstring text = node && !node->columns.empty() && node->columns[0]
                        ? L"选中节点：" + node->columns[0]->GetText() : L"无选中节点";
                    runtime_->Model().Text(L"actionNote")->Set(text);
                    SetStatus(L"TreeView：" + text);
                });
                tree->NodeClicked.connect([this, raw](std::shared_ptr<TreeNode> node) {
                    const std::wstring text = node ? L"路径：" + raw->GetNodePath(node) : L"无选中节点";
                    runtime_->Model().Text(L"actionNote")->Set(text);
                    SetStatus(L"TreeView：" + text);
                });
            }
        }
        if (auto table = runtime_->Native<TableView>(L"p24_shellTable")) {
            table->SetColumnWidth(0, 128.0f);
            table->SetColumnWidth(1, 94.0f);
            table->SetRowHeight(32.0f);
            table->SetGridVisible(false);
        }
        if (auto table = runtime_->Native<TableView>(L"p19_extTable")) {
            table->SetColumnWidth(0, 110.0f);
            table->SetColumnWidth(1, 92.0f);
            table->SetColumnWidth(2, 92.0f);
            TableView* raw = table.get();
            table->SetEditor(DataEditKind::Text);
            table->SetColumnEditor(1, DataEditKind::Choice, { L"已就绪", L"刷新中", L"正常", L"待命" });
            table->SetEditValidator([](const DataEditRequest&, const std::wstring& value) {
                return value.empty() ? DataEditResult::Reject(L"状态不能为空") : DataEditResult::Accept();
            });
            table->SetEditCommitter([this, raw](const DataEditRequest& request, const std::wstring& value) {
                raw->SetItem(request.row, request.column, value);
                SetStatus(L"Theme 扩展表格已编辑并提交：" + value);
                return DataEditResult::Accept();
            });
        }
        if (auto tree = runtime_->Native<TreeView>(L"p19_extTree")) {
            TreeView* raw = tree.get();
            tree->SetEditor(DataEditKind::Text);
            tree->SetColumnEditor(1, DataEditKind::Choice, { L"Enabled", L"Paused" });
            tree->SetEditValidator([](const DataEditRequest&, const std::wstring& value) {
                return value.empty() ? DataEditResult::Reject(L"节点内容不能为空") : DataEditResult::Accept();
            });
            tree->SetEditCommitter([this, raw](const DataEditRequest& request, const std::wstring& value) {
                if (!request.node || request.column < 0 ||
                    request.column >= static_cast<int>(request.node->columns.size()))
                    return DataEditResult::Reject(L"节点已失效");
                if (auto label = request.node->columns[static_cast<std::size_t>(request.column)]) label->SetText(value);
                raw->RefreshNodeLabels();
                SetStatus(L"Theme 扩展树节点已编辑并提交：" + value);
                return DataEditResult::Accept();
            });
        }
    }

    void ConfigureExtendedWidgets() {
        if (auto empty = runtime_->Native<EmptyState>(L"p28_empty")) {
            for (UIElement* child : empty->GetChildren()) {
                if (auto button = dynamic_cast<Button*>(child)) {
                    button->Clicked.connect([this]() {
                        const std::wstring text = L"EmptyState 重试操作已执行：重新扫描结果集，仍为空时保持引导。";
                        runtime_->Model().Text(L"pageFeedback")->Set(text);
                        SetStatus(text);
                    });
                }
            }
        }
        if (auto stepper = runtime_->Native<Stepper>(L"p28_stepper")) {
            const wchar_t* names[] = { L"1. 选择设备", L"2. 配置参数", L"3. 完成" };
            const auto& children = stepper->GetChildren();
            for (int index = 0; index < static_cast<int>(children.size()) && index < 3; ++index) {
                if (auto button = dynamic_cast<Button*>(children[static_cast<std::size_t>(index)])) button->SetText(names[index]);
            }
            if (ShouldHookHostSignal(stepper)) stepper->Changed.connect([this](int index) {
                const std::wstring text = L"当前步骤：" + std::to_wstring(index + 1);
                runtime_->Model().Text(L"extendedStepStatus")->Set(text);
                SetStatus(L"Stepper 已切换到步骤 " + std::to_wstring(index + 1));
            });
        }
        if (auto hex = runtime_->Native<HexView>(L"p28_hex")) {
            hex->SetBytes({ 0x5A, 0x75, 0x66, 0x79, 0x55, 0x49, 0x20, 0x76, 0x32, 0x2E, 0x35, 0x2E, 0x31, 0x0D, 0x0A, 0x00,
                0x7B, 0x22, 0x63, 0x6F, 0x6D, 0x70, 0x6F, 0x6E, 0x65, 0x6E, 0x74, 0x73, 0x22, 0x3A, 0x38, 0x36, 0x7D });
        }
        if (auto target = runtime_->Native<Button>(L"p28_tipTarget")) {
            RichToolTip tip;
            tip.title = L"富提示";
            tip.description = L"支持标题、说明、快捷键与图片。";
            tip.shortcut = L"Ctrl+K";
            tip.openDelay = 100; tip.closeDelay = 120; tip.fadeDuration = 100;
            target->SetRichToolTip(tip);
        }
        if (auto hit = runtime_->Native<Button>(L"p28_hitBtn")) hit->SetHitShape(HitShape::Rounded(18.0f));
        if (auto palette = runtime_->Native<ColorPalette>(L"p28_colorPalette")) {
            if (ShouldHookHostSignal(palette)) palette->ColorChanged.connect([this](Color color) {
                wchar_t buffer[32]{};
                swprintf_s(buffer, L"#%02X%02X%02X%02X", static_cast<int>(color.a * 255.0f + 0.5f),
                    static_cast<int>(color.r * 255.0f + 0.5f), static_cast<int>(color.g * 255.0f + 0.5f),
                    static_cast<int>(color.b * 255.0f + 0.5f));
                SetStatus(std::wstring(L"ColorPalette 已选择：") + buffer);
            });
        }
        if (auto dock = runtime_->Native<DockingManager>(L"p28_dock")) {
            if (dock->PaneCount() == 0) {
                auto workspace = std::make_shared<ColumnBox>();
                workspace->SetSpacing(6.0f);
                workspace->SetMargin(Thickness(10));
                workspace->AddChild(std::make_shared<Label>(L"交接记录"));
                auto edit = std::make_shared<TextEdit>();
                edit->SetPlainText(L"09:00　上海节点已连接\n09:12　延迟正常，等待交接\n");
                edit->SetHeight(94.0f);
                workspace->AddChild(edit);
                dock->SetWorkspace(workspace);
                auto explorer = std::make_shared<ColumnBox>();
                explorer->SetSpacing(4.0f);
                explorer->SetMargin(Thickness(8));
                explorer->AddChild(std::make_shared<Label>(L"区域"));
                explorer->AddChild(std::make_shared<Label>(L"上海"));
                explorer->AddChild(std::make_shared<Label>(L"杭州"));
                dock->AddPane(L"explorer", DockSide::Left, 0.26f, explorer);
                auto properties = std::make_shared<ColumnBox>();
                properties->SetSpacing(4.0f);
                properties->SetMargin(Thickness(8));
                properties->AddChild(std::make_shared<Label>(L"属性"));
                properties->AddChild(std::make_shared<Label>(L"EDGE-101"));
                properties->AddChild(std::make_shared<Label>(L"在线 · 9 ms"));
                dock->AddPane(L"properties", DockSide::Right, 0.24f, properties);
            }
        }
        if (auto ribbon = runtime_->Native<RibbonBar>(L"p28_ribbon"); ShouldHookHostSignal(ribbon)) {
            ribbon->ClearTabs();
            ribbonCommands_.clear();
            auto command = [this](const wchar_t* text, int mode, std::wstring destination = {}) {
                auto action = std::make_shared<Command>(text, [this, mode, destination, label = std::wstring(text)] {
                    if (!destination.empty()) {
                        runtime_->Model().Invoke(destination);
                        return;
                    }
                    if (auto filter = runtime_->Native<SegmentedControl>(L"p29_segment")) filter->Select(mode);
                    if (auto pages = runtime_->Native<Pagination>(L"p29_pagination")) pages->GoTo(1);
                    ShowDevicePage();
                    runtime_->Model().Text(L"pageFeedback")->Set(L"已筛选 · " + label);
                });
                ribbonCommands_.push_back(action);
                return action;
            };
            ribbon->AddGroup(L"连接状态", { command(L"全部设备", 0), command(L"在线", 1), command(L"维护", 2) });
            ribbon->AddGroup(L"相关演示", { command(L"表格", 0, L"go_tables"), command(L"树形", 0, L"go_trees"),
                command(L"折线图", 0, L"go_line") });
        }
    }

    void ConfigureMultiWindowExtras() {
        if (auto col = runtime_->Native<ColumnBox>(L"p09_exp1Col")) {
            bool exists = false;
            for (UIElement* child : col->GetChildren()) if (child && child->GetAutomationId() == L"p09_policyCombo") exists = true;
            if (!exists) {
                auto combo = std::make_shared<ComboBox>();
                combo->SetAutomationId(L"p09_policyCombo");
                combo->SetWidth(220.0f);
                combo->AddItem(L"方案1：不处理");
                combo->AddItem(L"方案2：最小化则隐藏");
                combo->AddItem(L"方案3：禁用最小化");
                combo->SetPlaceholder(L"选择 owned 子窗口的最小化方案");
                combo->SetSelectedIndex(1);
                combo->SelectionChanged.connect([this](int index) {
                    if (index < 0) return;
                    ownedMinimizePolicy_ = index;
                    const auto policy = static_cast<Window::OwnedMinimizePolicy>(ownedMinimizePolicy_);
                    for (Window* child : window_.GetOwnedWindows()) if (child) child->SetOwnedMinimizePolicy(policy);
                    SetStatus(L"owned 子窗口最小化策略 → 方案 " + std::to_wstring(ownedMinimizePolicy_ + 1));
                });
                col->AddChild(combo);
            }
        }
        if (auto shell = runtime_->Native<ColumnBox>(L"p09_shellCol")) {
            bool exists = false;
            for (UIElement* child : shell->GetChildren()) if (child && child->GetAutomationId() == L"p09_cppExtras") exists = true;
            if (exists) return;
            auto extras = std::make_shared<ColumnBox>();
            extras->SetAutomationId(L"p09_cppExtras");
            extras->SetSpacing(8.0f);

            auto row1 = std::make_shared<RowBox>();
            row1->SetSpacing(10.0f);
            row1->SetCrossAlign(LayoutAlignment::Center);
            auto badgeLabel = std::make_shared<Label>(L"托盘徽章");
            auto badgeToggle = std::make_shared<ToggleSwitch>(false);
            badgeToggle->SetAutomationId(L"p09_trayBadge");
            badgeToggle->Toggled.connect([this](bool on) {
                if (!EnsureTray(true)) return;
                if (on) tray_->SetBadge(); else tray_->ClearBadge();
                const std::wstring text = on ? L"托盘徽章：开（右下角红点）" : L"托盘徽章：关";
                runtime_->Model().Text(L"shellStatus")->Set(text);
                SetStatus(text);
            });
            auto progressLabel = std::make_shared<Label>(L"任务栏进度");
            auto progress = std::make_shared<Slider>();
            progress->SetAutomationId(L"p09_taskProgress");
            progress->SetWidth(200.0f);
            progress->SetRange(0.0f, 100.0f);
            progress->SetStep(1.0f);
            progress->SetSnapToStep(true);
            progress->SetValue(50.0f);
            progress->ValueChanged.connect([this](float value) {
                const int percent = static_cast<int>(std::lround(value));
                if (percent <= 0) window_.SetTaskbarProgress(Window::TaskbarProgress::None);
                else window_.SetTaskbarProgress(Window::TaskbarProgress::Normal, percent, 100);
                const std::wstring text = L"任务栏进度：" + std::to_wstring(percent) + L"%";
                runtime_->Model().Text(L"shellStatus")->Set(text);
                SetStatus(text);
            });
            row1->AddChild(badgeLabel); row1->AddChild(badgeToggle);
            row1->AddChild(progressLabel); row1->AddChild(progress);
            extras->AddChild(row1);

            auto row2 = std::make_shared<RowBox>();
            row2->SetSpacing(8.0f);
            row2->SetCrossAlign(LayoutAlignment::Center);
            auto iconButton = std::make_shared<Button>(L"统一应用图标");
            iconButton->SetAutomationId(L"p09_applyIcon");
            iconButton->Clicked.connect([this]() {
                if (auto image = Image::FromFile((entryPath_.parent_path() / L"assets" / L"zufyui-demo.png").wstring())) {
                    window_.SetAppIcon(image);
                    runtime_->Model().Text(L"shellStatus")->Set(L"已统一设置应用图标");
                    SetStatus(L"已统一设置应用图标（原生任务栏与窗口）");
                }
            });
            auto overlay = std::make_shared<ToggleSwitch>(false);
            overlay->SetLabel(L"任务栏覆盖徽章");
            overlay->SetAutomationId(L"p09_taskOverlay");
            overlay->Toggled.connect([this](bool on) {
                auto image = Image::FromFile((entryPath_.parent_path() / L"assets" / L"zufyui-demo.png").wstring());
                if (on && image) window_.SetTaskbarOverlayIcon(image, L"徽章");
                else window_.ClearTaskbarOverlayIcon();
                const std::wstring text = on ? L"任务栏覆盖徽章：开" : L"任务栏覆盖徽章：关";
                runtime_->Model().Text(L"shellStatus")->Set(text);
                SetStatus(text);
            });
            auto thumbs = std::make_shared<Button>(L"缩略图工具栏");
            thumbs->SetAutomationId(L"p09_thumbButtons");
            thumbs->Clicked.connect([this]() {
                auto image = Image::FromFile((entryPath_.parent_path() / L"assets" / L"zufyui-demo.png").wstring());
                if (!image) return;
                std::vector<std::pair<Window::ThumbButtonId, std::wstring>> buttons = {
                    { Window::ThumbButtonId::Prev, L"上一个" }, { Window::ThumbButtonId::Play, L"播放" },
                    { Window::ThumbButtonId::Pause, L"暂停" }, { Window::ThumbButtonId::Next, L"下一个" } };
                std::vector<std::shared_ptr<Image>> images(4, image);
                window_.SetThumbButtons(buttons, images);
                runtime_->Model().Text(L"shellStatus")->Set(L"已设置缩略图工具栏（悬停任务栏按钮查看）");
                SetStatus(L"已设置任务栏缩略图工具栏");
            });
            auto jump = std::make_shared<Button>(L"跳转列表");
            jump->SetWidth(88.0f);
            jump->SetAutomationId(L"p09_jumpList");
            jump->Clicked.connect([this]() {
                std::vector<Window::JumpListItem> tasks = {
                    { L"新建窗口", L"--new-window" }, { L"打开设置", L"--settings" }, { L"关于", L"--about" } };
                std::vector<std::pair<std::wstring, std::vector<Window::JumpListItem>>> categories = {
                    { L"常用操作", { { L"打开项目 A", L"--open A" }, { L"打开项目 B", L"--open B" } } } };
                window_.SetJumpList(tasks, categories, true);
                runtime_->Model().Text(L"shellStatus")->Set(L"已写入任务栏跳转列表");
                SetStatus(L"已写入任务栏跳转列表");
            });
            row2->AddChild(iconButton); row2->AddChild(overlay); row2->AddChild(thumbs); row2->AddChild(jump);
            extras->AddChild(row2);
            shell->AddChild(extras);
        }
    }

    void ConfigureListProviders() {
        if (auto list = runtime_->Native<ListView>(L"p04_autoList"); ShouldHookHostSignal(list)) {
            ListView* raw = list.get();
            list->SetUseCache(false);
            list->SetItemContentPadding(Thickness(8.0f, 3.0f, 8.0f, 3.0f));
            list->SetAutoItemHeightPadding(2.0f);
            list->SetAutoItemHeightLimits(32.0f, 84.0f);
            list->SetAutoItemHeight(true);
            list->SetItemContentProvider(6, [this, raw](int row) -> std::shared_ptr<UIElement> {
                auto rowBox = std::make_shared<RowBox>();
                rowBox->SetSpacing(10.0f);
                auto title = std::make_shared<Label>(L"可调内容行 " + std::to_wstring(row + 1));
                title->SetUseCache(false);
                title->SetWidth(176.0f);
                title->SetHeight(24.0f + row * 7.0f);
                auto note = std::make_shared<Label>(L"内容 DesiredSize 改变后，下一次布局自动重算行高。");
                note->SetUseCache(false);
                note->SetWidth(190.0f);
                note->SetHeight(22.0f);
                note->SetTextOverflow(Label::TextOverflow::Ellipsis);
                auto grow = std::make_shared<Button>(L"增高此行");
                grow->SetAutoSizeToText(false);
                grow->SetWidth(96.0f);
                grow->SetHeight(28.0f);
                grow->Clicked.connect([this, title, raw, row]() {
                    const float next = (std::min)(72.0f, title->GetHeight() + 18.0f);
                    title->SetHeight(next);
                    raw->RefreshChildren();
                    const std::wstring text = L"第 " + std::to_wstring(row + 1) +
                        L" 行内容高度 -> " + std::to_wstring(static_cast<int>(next)) +
                        L" px，实际行高 = " + std::to_wstring(static_cast<int>(raw->GetItemHeightAt(row))) +
                        L" px（无需手动重算）。";
                    runtime_->Model().Text(L"listHeightStatus")->Set(text);
                    SetStatus(text);
                });
                rowBox->AddChild(title);
                rowBox->AddChild(note);
                rowBox->AddChild(grow);
                return rowBox;
            });
        }
        if (auto list = runtime_->Native<ListView>(L"p04_asyncList")) {
            auto fail = listAsyncFailMode_;
            list->SetUseCache(false);
            list->SetAsyncPlaceholder(L"加载中…", L"加载失败");
            list->SetAsyncItemProvider(40, [fail](int first, int count, AsyncCancelToken token, AsyncProgress) {
                if (fail->load()) throw std::runtime_error("demo list async failure");
                ListView::AsyncRowBatch batch;
                batch.first = first;
                batch.rows.reserve(static_cast<std::size_t>((std::max)(0, count)));
                for (int index = first; index < first + count; ++index) {
                    if (token.IsCancellationRequested()) break;
                    batch.rows.push_back(L"恢复加载：数据行 " + std::to_wstring(index));
                }
                return batch;
            });
            if (ShouldHookHostSignal(list)) list->AsyncLoadFailed.connect([this](std::exception_ptr error) {
                const auto reason = viewcore::ExceptionMessage(error);
                runtime_->Model().Text(L"listAsyncStatus")->Set(reason == L"demo list async failure"
                    ? L"模拟连接失败。点击“重试”重新加载列表。"
                    : L"加载失败：" + reason);
            });
        }
    }

    void ConfigureTableProviders() {
        if (auto table = runtime_->Native<TableView>(L"p05_mapTable")) {
            auto fail = tableMapFailMode_;
            table->SetAsyncPlaceholder(L"加载中…", L"加载失败");
            table->SetAsyncCellLabelProvider(12, 2,
                [fail](int first, int count, AsyncCancelToken token, AsyncProgress) {
                    if (fail->load()) throw std::runtime_error("demo table async failure");
                    AsyncCellBatch batch;
                    batch.first = first;
                    batch.cols = 2;
                    batch.rows.reserve(static_cast<std::size_t>((std::max)(0, count)));
                    for (int row = first; row < first + count; ++row) {
                        if (token.IsCancellationRequested()) break;
                        std::vector<ViewLabelData> cells;
                        cells.reserve(2);
                        for (int column = 0; column < 2; ++column) {
                            ViewLabelData data;
                            data.text = L"源行 " + std::to_wstring(row) + L" · 列 " + std::to_wstring(column);
                            cells.push_back(std::move(data));
                        }
                        batch.rows.push_back(std::move(cells));
                    }
                    return batch;
                });
            if (ShouldHookHostSignal(table)) table->AsyncLoadFailed.connect([this](std::exception_ptr error) {
                const std::wstring text = L"异步失败：" + viewcore::ExceptionMessage(error) + L"；失败占位保留，点击“重试单元格”。";
                runtime_->Model().Text(L"tableMapStatus")->Set(text);
                SetStatus(text);
            });
            table->SetColumnWidth(0, 150.0f);
            table->SetColumnWidth(1, 300.0f);
            table->SetViewComparator([](int a, int b) { return a < b; });
            table->SortView(false);
            runtime_->Model().Text(L"tableMapStatus")->Set(L"模式：倒序（源行 11 → 0）；异步映射仍按源行加载");
        }

        ConfigureEmbeddedCells();
    }

    void ConfigureEmbeddedCells() {
        if (auto cells = runtime_->Native<TableView>(L"p05_controlCells"); ShouldHookHostSignal(cells)) {
            cells->SetCellContentPadding(Thickness(3.0f, 3.0f, 3.0f, 3.0f));
            cells->SetAutoColumnWidthPadding(Thickness(8.0f, 2.0f, 8.0f, 2.0f));
            cells->SetAutoColumnWidthLimits(88.0f, 360.0f);
            cells->SetAutoRowHeightLimits(34.0f, 86.0f);
            cells->SetAutoRowHeightPadding(2.0f);
            cells->SetAutoColumnWidth(true);
            cells->SetAutoRowHeight(true);
            cells->SetCellContentProvider(5, 2, [this](int row, int column) -> std::shared_ptr<UIElement> {
                if (column == 0) {
                    auto action = std::make_shared<Button>(L"操作数据行 " + std::to_wstring(row + 1));
                    action->SetAutoSizeToText(false);
                    action->SetWidth(116.0f + row * 20.0f);
                    action->SetHeight(28.0f + row * 8.0f);
                    action->Clicked.connect([this, row]() {
                        const int count = ++tableCellClicks_;
                        const std::wstring text = L"按钮回调：数据行 " + std::to_wstring(row + 1) + L"，累计 " + std::to_wstring(count) + L" 次";
                        runtime_->Model().Text(L"tableCellStatus")->Set(text);
                        SetStatus(text);
                    });
                    return action;
                }
                if (column == 1) {
                    auto toggle = std::make_shared<ToggleSwitch>(false);
                    toggle->SetLabel(L"启用行 " + std::to_wstring(row + 1));
                    toggle->Toggled.connect([this, row](bool on) {
                        const std::wstring text = L"开关回调：数据行 " + std::to_wstring(row + 1) + (on ? L" 已启用" : L" 已停用");
                        runtime_->Model().Text(L"tableCellStatus")->Set(text);
                        SetStatus(text);
                    });
                    return toggle;
                }
                return nullptr;
            });
        }
    }

    void ConfigureTreeProviders() {
        if (auto tree = runtime_->Native<TreeView>(L"p06_lazyTree")) {
            auto fail = treeLazyFailMode_;
            tree->SetColumnCount(1);
            tree->SetHeaderVisible(false);
            tree->SetAsyncPlaceholder(L"加载中…", L"加载失败");
            tree->SetAsyncLazyLoader([fail](void*, AsyncCancelToken token) {
                token.ThrowIfCancellationRequested();
                if (fail->load()) throw std::runtime_error("demo tree lazy-loader failure");
                std::vector<AsyncTreeNodeData> children(2);
                children[0].columns = { L"远程子节点 A" };
                children[1].columns = { L"远程子节点 B（带下级）" };
                children[1].hasChildren = true;
                return children;
            });
            if (ShouldHookHostSignal(tree)) {
            tree->NodeChildrenFailed.connect([this](std::shared_ptr<TreeNode>, std::exception_ptr error) {
                const auto reason = viewcore::ExceptionMessage(error);
                SetModelText(L"treeLazyStatus", reason == L"demo tree lazy-loader failure"
                    ? L"模拟连接失败，请重试。" : L"节点加载失败：" + reason);
            });
            tree->NodeChildrenLoaded.connect([this](std::shared_ptr<TreeNode>) {
                const std::wstring text = L"已加载两个节点，展开第二项继续浏览。";
                runtime_->Model().Text(L"treeLazyStatus")->Set(text);
                SetStatus(text);
            });
            }
            const auto nodes = tree->GetVisibleNodes();
            if (!nodes.empty()) {
                auto root = nodes.front();
                root->userData = reinterpret_cast<void*>(static_cast<intptr_t>(0x7A11));
                root->expanded = false;
                tree->ExpandNode(root, true);
            }
        }

        if (auto tree = runtime_->Native<TreeView>(L"p06_labelTree")) {
            auto fail = treeLabelFailMode_;
            tree->SetColumnCount(1);
            tree->SetHeaderVisible(false);
            tree->SetAsyncPlaceholder(L"节点加载中…", L"节点标签加载失败");
            tree->SetAsyncNodeLabelProvider([fail](int first, int count, AsyncCancelToken token, AsyncProgress) {
                if (fail->load()) throw std::runtime_error("demo tree node-label failure");
                token.ThrowIfCancellationRequested();
                AsyncCellBatch batch;
                batch.first = first;
                batch.cols = 1;
                for (int index = first; index < first + count; ++index) {
                    ViewLabelData data;
                    data.text = L"节点标签已恢复 " + std::to_wstring(index);
                    batch.rows.push_back({ std::move(data) });
                }
                return batch;
            });
            if (ShouldHookHostSignal(tree)) tree->AsyncLoadFailed.connect([this](std::exception_ptr error) {
                const auto reason = viewcore::ExceptionMessage(error);
                SetModelText(L"treeLabelStatus", reason == L"demo tree node-label failure"
                    ? L"首次请求模拟超时，点击下方按钮重新获取标签。" : L"节点标签加载失败：" + reason);
            });
        }
        if (auto tree = runtime_->Native<TreeView>(L"p06_controlTree"); ShouldHookHostSignal(tree)) {
            tree->SetUseCache(false);
            tree->SetAutoColumnWidthPadding(Thickness(8.0f, 2.0f, 8.0f, 2.0f));
            tree->SetAutoColumnWidthLimits(96.0f, 360.0f);
            tree->SetAutoRowHeightLimits(34.0f, 88.0f);
            tree->SetAutoRowHeightPadding(2.0f);
            tree->SetNodeContentPadding(Thickness(3.0f, 3.0f, 3.0f, 3.0f));
            int id = 0;
            for (const auto& node : tree->GetVisibleNodes()) {
                if (node) node->userData = reinterpret_cast<void*>(static_cast<intptr_t>(id++));
            }
            tree->SetNodeContentProvider([this](const std::shared_ptr<TreeNode>& node, int column) -> std::shared_ptr<UIElement> {
                if (!node || column != 1) return nullptr;
                auto body = std::make_shared<ColumnBox>();
                body->SetSpacing(2.0f);
                auto toggle = std::make_shared<ToggleSwitch>(false);
                const std::wstring name = !node->columns.empty() && node->columns[0] ? node->columns[0]->GetText() : L"节点";
                toggle->SetLabel(L"启用" + name);
                toggle->Toggled.connect([this, name](bool on) {
                    const std::wstring text = L"TreeView 节点内控件：" + name + (on ? L" 已启用" : L" 已停用");
                    runtime_->Model().Text(L"treeControlStatus")->Set(text);
                    SetStatus(text);
                });
                body->AddChild(toggle);
                const int row = static_cast<int>(reinterpret_cast<intptr_t>(node->userData));
                if (row & 1) {
                    auto detail = std::make_shared<Label>(L"含附加说明的节点会自动增高。");
                    detail->SetUseCache(false);
                    detail->SetHeight(23.0f);
                    body->AddChild(detail);
                }
                return body;
            });
            tree->SetAutoColumnWidth(true);
            tree->SetAutoRowHeight(true);
        }
        EnsureTreeStress();
    }

    void EnsureTreeStress() {
        auto tree = runtime_->Native<TreeView>(L"p06_stressTree");
        if (!tree) return;
        TreeView* raw = tree.get();
        if (tree->GetRootCount() == 0) {
            tree->BeginBatch();
            for (int index = 0; index < 10; ++index) {
                auto root = tree->AddRoot(L"root " + std::to_wstring(index));
                root->userData = reinterpret_cast<void*>(static_cast<intptr_t>(1));
                root->tooltip = L"root " + std::to_wstring(index);
                tree->SetNodeHasChildren(root, true);
            }
            tree->EndBatch();
        }
        tree->SetLazyLoader([raw](const std::shared_ptr<TreeNode>& node) {
            if (!node || node->userData != reinterpret_cast<void*>(static_cast<intptr_t>(1))) return;
            node->userData = reinterpret_cast<void*>(static_cast<intptr_t>(2));
            raw->BeginBatch();
            raw->RemoveChildren(node);
            if (node->depth < 4) {
                for (int childIndex = 0; childIndex < 6; ++childIndex) {
                    auto child = raw->AddChild(node, L"L" + std::to_wstring(node->depth + 1) + L"." + std::to_wstring(childIndex));
                    child->userData = reinterpret_cast<void*>(static_cast<intptr_t>(1));
                    child->tooltip = L"L" + std::to_wstring(node->depth + 1) + L"." + std::to_wstring(childIndex);
                    raw->SetNodeHasChildren(child, node->depth + 1 < 4);
                }
            }
            raw->EndBatch();
        });
        if (!treeStressTimer_) {
            treeStressTimer_ = window_.CreateTimer(16);
            treeStressTimer_->Stop();
            treeStressTimer_->Tick.connect([this]() {
                auto live = runtime_ ? runtime_->Native<TreeView>(L"p06_stressTree") : nullptr;
                if (!live) return;
                const auto nodes = live->GetVisibleNodes();
                if (nodes.empty()) return;
                const int index = (treeStressTick_ * 37) % static_cast<int>(nodes.size());
                auto node = nodes[static_cast<std::size_t>(index)];
                if ((treeStressTick_ % 3) == 0 && node) live->ExpandNode(node, !node->expanded);
                live->ScrollToNode(node);
                if ((treeStressTick_ & 7) == 0) live->RefreshNodeLabels();
                const std::wstring text = L"Tree stress: tick " + std::to_wstring(treeStressTick_) +
                    L" / visible " + std::to_wstring(nodes.size()) + L" / node " + std::to_wstring(index);
                runtime_->Model().Text(L"treeStressStatus")->Set(text);
                ++treeStressTick_;
            });
            // Manual pressure buttons start this timer; loading the page must stay idle.
        }
    }

    void ConfigureDragAndDrop() {
        auto preview = runtime_->Native<Label>(L"p17_imagePreview");
        if (preview) {
            preview->SetDragSource([this](DragDataBuilder& builder) {
                if (!lastDroppedImage_.empty()) builder.AddFile(lastDroppedImage_);
            }, DROPEFFECT_COPY | DROPEFFECT_MOVE);
        }
        if (auto button = runtime_->Native<Button>(L"p17_sourceTextBtn")) {
            button->SetDragSource([](DragDataBuilder& builder) {
                builder.AddText(L"ZufyUI 拖放示例文本");
            }, DROPEFFECT_COPY | DROPEFFECT_MOVE);
        }
        if (auto button = runtime_->Native<Button>(L"p17_sourceFileBtn")) {
            button->SetDragSource([](DragDataBuilder& builder) {
                wchar_t exe[MAX_PATH]{};
                GetModuleFileNameW(nullptr, exe, MAX_PATH);
                builder.AddFile(exe);
                builder.SetPreferredEffect(DROPEFFECT_COPY);
            }, DROPEFFECT_COPY | DROPEFFECT_MOVE);
        }
        auto attachZone = [this](const wchar_t* id) {
            if (auto zone = runtime_->Native<FileDropZone>(id)) {
                if (ShouldHookHostSignal(zone)) {
                zone->FilesChanged.connect([this](const FileDropZone::Files& files) {
                    const std::wstring text = files.empty() ? L"FileDropZone：已清空"
                        : L"FileDropZone：收到 " + std::to_wstring(files.size()) + L" 个文件，第一个：" + files.front();
                    runtime_->Model().Text(L"actionNote")->Set(text);
                    runtime_->Model().Text(L"filesStatus")->Set(text);
                    if (!files.empty()) {
                        if (auto image = Image::FromFile(files.front()); image && !image->IsNull()) {
                            lastDroppedImage_ = files.front();
                            if (auto viewer = runtime_->Native<Label>(L"p17_imagePreview")) viewer->SetImage(image);
                        }
                    } else {
                        lastDroppedImage_.clear();
                        if (auto viewer = runtime_->Native<Label>(L"p17_imagePreview")) viewer->SetImage(nullptr);
                    }
                    SetStatus(text);
                });
                zone->Rejected.connect([this](FileDropZone::Rejection reason) {
                    const wchar_t* name = reason == FileDropZone::Rejection::Extension ? L"扩展名不匹配"
                        : reason == FileDropZone::Rejection::Limit ? L"超过文件数量限制" : L"不是有效文件";
                    const std::wstring text = std::wstring(L"FileDropZone 已拒绝：") + name;
                    runtime_->Model().Text(L"filesStatus")->Set(text);
                    SetStatus(text);
                });
                }
            }
        };
        attachZone(L"p17_dropZone");
        attachZone(L"p28_dropZone");
    }

    void UpdateDamageStatus(const std::wstring& action) {
        const auto policy = window_.GetPresentDamagePolicy();
        const auto stats = window_.GetPresentDamageStats();
        const wchar_t* mode = policy.mode == Window::PresentDamageMode::FullFrame ? L"FullFrame" :
            policy.mode == Window::PresentDamageMode::TrackOnly ? L"TrackOnly" :
            policy.mode == Window::PresentDamageMode::SkipUnchanged ? L"SkipUnchanged" : L"PartialWhenSafe";
        std::wstring text = action + L"｜策略 " + mode +
            L"｜scheduled=" + std::to_wstring(stats.framesScheduled) +
            L" full=" + std::to_wstring(stats.framesFull) +
            L" partial=" + std::to_wstring(stats.framesPartialAccepted) +
            L" skipped=" + std::to_wstring(stats.framesSkippedNoDamage) +
            L" rects=" + std::to_wstring(stats.dirtyRectsSubmitted) + L"/" + std::to_wstring(stats.dirtyRectsPredicted) +
            L" composedPx=" + std::to_wstring(stats.pixelsComposed);
        runtime_->Model().Text(L"damageStatus")->Set(text);
        SetStatus(text);
    }

    std::shared_ptr<UIElement> EnsureCustomTitleBar() {
        if (!customTitleBar_) {
            auto bar = std::make_shared<DefaultTitleBar>();
            bar->SetTitle(L"ZufyUI   /   声明式组件展厅");
            bar->SetHeight(34.0f);
            const auto iconPath = entryPath_.parent_path() / L"assets" / L"app-icon.png";
            if (auto icon = Image::FromFile(iconPath.wstring()); icon && !icon->IsNull()) bar->SetIcon(icon);
            customTitleBar_ = bar;
        }
        return customTitleBar_;
    }

    bool EnsureTray(bool addIfMissing) {
        if (!tray_) {
            tray_ = std::make_unique<TrayIcon>();
            tray_->SetMenu(BuildContextMenu(6));
            tray_->Clicked.connect([this]() {
                SetStatus(L"托盘图标被左键单击；右键可打开真实菜单");
            });
            tray_->BalloonClicked.connect([this]() {
                SetStatus(L"托盘气泡被点击");
            });
        }
        if (addIfMissing && !tray_->IsAdded()) {
            auto image = Image::FromFile((entryPath_.parent_path() / L"assets" / L"zufyui-demo.png").wstring());
            if (!image) return false;
            return tray_->Add(image, L"ZufyUI 声明式 Demo");
        }
        return tray_->IsAdded();
    }

    std::shared_ptr<StyleProvider> EnsureVendorProvider() {
        if (!vendorProvider_) vendorProvider_ = MakeShowcaseProvider(false);
        return vendorProvider_;
    }

    std::shared_ptr<StyleProvider> BuildSimpleVendorProvider() {
        if (!vendorProvider_) {
            auto provider = std::make_shared<StyleSheetProvider>();
            auto& button = provider->AddResourceRule(L"Button");
            button.SetFill(StyleTokens::BackgroundFill, StyleFill::Linear(0.0f, 0.0f, 1.0f, 1.0f, {
                { 0.0f, Color::FromArgb(255, 32, 116, 218) }, { 0.55f, Color::FromArgb(255, 108, 68, 202) },
                { 1.0f, Color::FromArgb(255, 188, 66, 148) } }));
            button.SetFill(StyleTokens::BackgroundFillHover, StyleFill::Solid(Color::FromArgb(255, 72, 92, 220)));
            button.SetFill(StyleTokens::BackgroundFillPressed, StyleFill::Solid(Color::FromArgb(255, 44, 68, 166)));
            button.SetColor(StyleTokens::TextColor, Color::FromArgb(255, 255, 255, 255));
            button.SetCorners(StyleTokens::CornerRadius, StyleCorners(7.0f));
            auto& card = provider->AddResourceRule(L"Card");
            card.SetFill(StyleTokens::BackgroundFill, StyleFill::Linear(0.0f, 0.0f, 0.0f, 1.0f, {
                { 0.0f, Color::FromArgb(245, 246, 249, 255) }, { 1.0f, Color::FromArgb(245, 232, 237, 250) } }));
            card.SetColor(StyleTokens::BorderColor, Color::FromArgb(255, 142, 126, 208));
            card.SetCorners(StyleTokens::CornerRadius, StyleCorners(12.0f));
            auto& list = provider->AddResourceRule(L"ListView");
            list.SetFill(StyleTokens::RowHoverFill, StyleFill::Solid(Color::FromArgb(58, 86, 110, 224)));
            vendorProvider_ = provider;
        }
        return vendorProvider_;
    }

    std::shared_ptr<StyleProvider> EnsureGalleryProvider() {
        if (!galleryProvider_) galleryProvider_ = MakeShowcaseProvider(true);
        return galleryProvider_;
    }

    std::shared_ptr<StyleProvider> BuildSimpleGalleryProvider() {
        if (!galleryProvider_) {
            auto provider = std::make_shared<StyleSheetProvider>();
            auto& button = provider->AddResourceRule(L"Button");
            button.SetFill(StyleTokens::BackgroundFill, StyleFill::Linear(0.0f, 0.0f, 1.0f, 0.0f, {
                { 0.0f, Color::FromArgb(255, 12, 132, 116) }, { 1.0f, Color::FromArgb(255, 26, 92, 188) } }));
            button.SetFill(StyleTokens::BackgroundFillHover, StyleFill::Solid(Color::FromArgb(255, 18, 150, 134)));
            button.SetFill(StyleTokens::BackgroundFillPressed, StyleFill::Solid(Color::FromArgb(255, 12, 102, 96)));
            button.SetColor(StyleTokens::TextColor, Color::FromArgb(255, 255, 255, 255));
            button.SetCorners(StyleTokens::CornerRadius, StyleCorners(7.0f));
            auto& card = provider->AddResourceRule(L"Card");
            card.SetFill(StyleTokens::BackgroundFill, StyleFill::Solid(Color::FromArgb(242, 244, 249, 247)));
            card.SetColor(StyleTokens::BorderColor, Color::FromArgb(255, 58, 160, 144));
            card.SetCorners(StyleTokens::CornerRadius, StyleCorners(16.0f));
            auto& list = provider->AddResourceRule(L"ListView");
            list.SetFill(StyleTokens::RowHoverFill, StyleFill::Solid(Color::FromArgb(50, 16, 146, 124)));
            list.SetCorners(StyleTokens::CornerRadius, StyleCorners(10.0f));
            auto& tabs = provider->AddResourceRule(L"TabView");
            tabs.SetColor(StyleTokens::BorderColorFocus, Color::FromArgb(255, 12, 132, 116));
            galleryProvider_ = provider;
        }
        return galleryProvider_;
    }

    std::shared_ptr<StyleProvider> EnsureCompactProvider() {
        if (!compactProvider_) {
            auto provider = std::make_shared<StyleSheetProvider>();
            auto& button = provider->AddResourceRule(L"Button");
            button.SetCorners(StyleTokens::CornerRadius, StyleCorners(2.0f));
            button.SetFill(StyleTokens::BackgroundFill, StyleFill::Solid(Color::FromArgb(255, 24, 24, 27)));
            button.SetColor(StyleTokens::TextColor, Color::FromArgb(255, 245, 245, 245));
            auto& card = provider->AddResourceRule(L"Card");
            card.SetCorners(StyleTokens::CornerRadius, StyleCorners(2.0f));
            card.SetColor(StyleTokens::BorderColor, Color::FromArgb(255, 64, 64, 70));
            auto& list = provider->AddResourceRule(L"ListView");
            list.SetCorners(StyleTokens::CornerRadius, StyleCorners(2.0f));
            list.SetFill(StyleTokens::RowHoverFill, StyleFill::Solid(Color::FromArgb(70, 255, 255, 255)));
            compactProvider_ = provider;
        }
        return compactProvider_;
    }

    static const wchar_t* PopupCloseReasonName(Window::CloseReason reason) {
        switch (reason) {
        case Window::CloseReason::Programmatic: return L"Programmatic";
        case Window::CloseReason::Caption: return L"Caption";
        case Window::CloseReason::Escape: return L"Escape";
        case Window::CloseReason::System: return L"System";
        case Window::CloseReason::Forced: return L"Forced";
        }
        return L"Unknown";
    }

    void AppendPopupLog(const std::wstring& line) {
        if (auto log = runtime_->Native<LogViewer>(L"p25_logViewer")) log->Append(L"事件日志：" + line, InfoLevel::Info);
    }

    void RefreshPopupNote() {
        if (!runtime_) return;
        auto& m = runtime_->Model();
        static const wchar_t* placements[] = { L"系统默认", L"父窗居中", L"屏幕居中" };
        static const wchar_t* bounds[] = { L"不限制", L"父窗内", L"工作区" };
        const int p = std::clamp(static_cast<int>(std::lround(m.Number(L"popupPlacementIndex")->Get())), 0, 2);
        const int b = std::clamp(static_cast<int>(std::lround(m.Number(L"popupBoundsIndex")->Get())), 0, 2);
        const std::wstring text = std::wstring(L"位置 · ") + placements[p] + L"    边界 · " + bounds[b] +
            L"    跟随 · " + (m.Flag(L"popupFollow")->Get() ? L"开" : L"关") +
            L"    关闭 · " + (m.Flag(L"popupCloseEnabled")->Get() ? L"开" : L"关") +
            L"    拦截 · " + (m.Flag(L"popupIntercept")->Get() ? L"开" : L"关");
        m.Text(L"popupNote")->Set(text);
    }

    std::shared_ptr<Window> CreateBehaviorPopup(bool followOnly) {
        auto popup = Application::Instance().CreateWindow(followOnly ? 320 : 480, followOnly ? 190 : 380, L"弹窗行为测试", &window_);
        if (!popup) { AppendPopupLog(L"CreateWindow 失败"); return nullptr; }
        popup->SetMinSize(300, 170);
        auto& m = runtime_->Model();
        const int placement = std::clamp(static_cast<int>(std::lround(m.Number(L"popupPlacementIndex")->Get())), 0, 2);
        const int bounds = std::clamp(static_cast<int>(std::lround(m.Number(L"popupBoundsIndex")->Get())), 0, 2);
        popup->SetPlacement(static_cast<Window::Placement>(placement));
        popup->SetMoveBounds(static_cast<Window::MoveBounds>(bounds));
        popup->SetMovable(m.Flag(L"popupMovable")->Get());
        popup->SetFollowOwner(followOnly || m.Flag(L"popupFollow")->Get());
        popup->SetCloseOnEscape(m.Flag(L"popupCloseOnEscape")->Get());
        popup->SetCloseEnabled(m.Flag(L"popupCloseEnabled")->Get());
        if (auto root = popup->GetRootColumnBox()) {
            root->SetSpacing(10.0f);
            root->SetMargin(Thickness(16));
            auto summary = std::make_shared<Label>(followOnly ? L"FollowOwner 子窗：拖动主窗口观察自动跟随。"
                : L"拖动主窗口验证 FollowOwner；拖动本窗口到边界验证 MoveBounds。");
            summary->SetTextOverflow(Label::TextOverflow::Wrap);
            root->AddChild(summary);
            if (!followOnly) {
                auto edit = std::make_shared<TextBox>();
                edit->SetPlaceholder(L"输入内容，测试弹窗内输入与焦点");
                edit->SetFillWidth(true);
                root->AddChild(edit);
                auto buttons = std::make_shared<RowBox>();
                buttons->SetSpacing(8.0f);
                auto request = std::make_shared<Button>(L"RequestClose");
                request->Clicked.connect([raw = popup.get()]() { if (raw && raw->IsValid()) raw->RequestClose(); });
                auto force = std::make_shared<Button>(L"ForceClose");
                force->Clicked.connect([raw = popup.get()]() { if (raw && raw->IsValid()) raw->ForceClose(); });
                buttons->AddChild(request); buttons->AddChild(force);
                root->AddChild(buttons);
            }
        }
        popupConnections_.clear();
        popupConnections_.push_back(popup->CloseRequested.connect([this](Window::CloseReason reason, bool* cancel) {
            const bool intercept = runtime_ && runtime_->Model().Flag(L"popupIntercept")->Get();
            if (intercept && reason != Window::CloseReason::Forced) {
                if (cancel) *cancel = true;
                AppendPopupLog(std::wstring(L"CloseRequested(") + PopupCloseReasonName(reason) + L") 被拦截");
                SetStatus(std::wstring(L"CloseRequested 已拦截：") + PopupCloseReasonName(reason));
            } else {
                AppendPopupLog(std::wstring(L"CloseRequested(") + PopupCloseReasonName(reason) + L") 已允许");
            }
        }));
        popupConnections_.push_back(popup->CloseAccepted.connect([this](Window::CloseReason reason) {
            AppendPopupLog(std::wstring(L"CloseAccepted：") + PopupCloseReasonName(reason));
        }));
        popupConnections_.push_back(popup->Closed.connect([this]() {
            AppendPopupLog(L"Closed：窗口已销毁，所有者交互已恢复");
            if (runtime_) SetStatus(L"测试弹窗已关闭");
        }));
        popup->Show();
        if (placement == 1) popup->CenterOnOwner();
        else if (placement == 2) popup->CenterOnScreen();
        AppendPopupLog(L"创建并显示测试弹窗");
        return popup;
    }

    void EnsureNativeViews() {
        auto ensure = [this](std::size_t slot, int seed, const wchar_t* id) -> std::shared_ptr<HwndView> {
            while (nativeViews_.size() <= slot) nativeViews_.push_back(nullptr);
            if (nativeViews_[slot]) return nativeViews_[slot];
            auto view = std::make_shared<HwndView>(window_.GetHwnd());
            view->SetAutomationId(id);
            view->SetFillWidth(true);
            view->SetFillHeight(true);
            if (HWND content = CreateDeclarativeNativeWindow(window_.GetHwnd(), seed)) view->SetContentHwnd(content, true);
            nativeViews_[slot] = view;
            return view;
        };
        if (auto card = runtime_->Native<Card>(L"p22_cardA")) {
            auto view = ensure(0, 0, L"p22_hwndViewA");
            if (card->GetContent() != view) card->SetContent(view);
        }
        if (auto card = runtime_->Native<Card>(L"p22_cardB")) {
            auto view = ensure(1, 1, L"p22_hwndViewB");
            if (card->GetContent() != view) card->SetContent(view);
        }
        auto addToColumn = [this, &ensure](const wchar_t* columnId, std::size_t slot, int seed, const wchar_t* viewId) {
            auto col = runtime_->Native<ColumnBox>(columnId);
            if (!col) return;
            auto view = ensure(slot, seed, viewId);
            bool attached = false;
            for (UIElement* child : col->GetChildren()) if (child == view.get()) attached = true;
            if (!attached) {
                if (view->GetParent() && view->GetParent() != col.get()) view->SetParent(nullptr);
                col->AddChild(view);
            }
        };
        addToColumn(L"p22_hwndCol", 2, 2, L"p22_hwndViewC");
        addToColumn(L"p22_hwndScrollCol", 3, 3, L"p22_hwndViewD");
        if (!outProcView_) {
            outProcView_ = std::make_shared<HwndView>(window_.GetHwnd());
            outProcView_->SetAutomationId(L"p22_hwndOutProc");
            outProcView_->SetFillWidth(true);
            outProcView_->SetFillHeight(false);
            outProcView_->SetHeight(150.0f);
            wchar_t exe[32768]{};
            const DWORD length = GetModuleFileNameW(nullptr, exe, static_cast<DWORD>(std::size(exe)));
            std::wstring command = std::wstring(L"\"") + exe + L"\" --outproc " + std::to_wstring(GetCurrentProcessId()) +
                L" " + std::to_wstring(reinterpret_cast<std::uintptr_t>(window_.GetHwnd()));
            std::vector<wchar_t> buffer(command.begin(), command.end());
            buffer.push_back(0);
            STARTUPINFOW startup{ sizeof(startup) };
            PROCESS_INFORMATION process{};
            if (length > 0 && CreateProcessW(exe, buffer.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                nullptr, nullptr, &startup, &process)) {
                CloseHandle(process.hThread);
                outProcProcess_ = process.hProcess;
                HWND producer = nullptr;
                for (int attempt = 0; attempt < 150 && !producer; ++attempt) {
                    producer = FindWindowW(L"ZufyUI_OutProcProducer", nullptr);
                    if (!producer) Sleep(20);
                }
                if (producer) outProcView_->SetContentHwnd(producer, true);
            }
            while (nativeViews_.size() <= 4) nativeViews_.push_back(nullptr);
            nativeViews_[4] = outProcView_;
        }
        if (auto col = runtime_->Native<ColumnBox>(L"p22_hwndCol")) {
            bool attached = false;
            for (UIElement* child : col->GetChildren()) if (child == outProcView_.get()) attached = true;
            if (!attached) {
                if (outProcView_->GetParent() && outProcView_->GetParent() != col.get()) outProcView_->SetParent(nullptr);
                col->AddChild(outProcView_);
            }
        }
        for (const auto& view : nativeViews_) {
            if (!view) continue;
            if (view->GetAutomationId() == L"p22_hwndViewC" || view->GetAutomationId() == L"p22_hwndViewD") {
                view->SetFillHeight(false);
                view->SetHeight(view->GetAutomationId() == L"p22_hwndViewC" ? 110.0f : 150.0f);
            }
        }
        if (!nativeViews_.empty()) {
            runtime_->Model().Text(L"nativeStatus")->Set(L"已挂载 4 个同进程 GDI HwndView（Card/Grid/Column/ScrollViewer）和 1 个 --outproc 独立进程 HwndView；隐藏、显示与遮挡按钮直接操作顶层浮窗。");
        }
    }
