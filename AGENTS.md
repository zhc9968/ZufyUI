# AGENTS / 开发原则

本文件是后续人类开发者和 AI 代理必须遵守的仓库级硬规则。改库前先读完本文件和 `docs/pitfalls.md`。

## 协作与边界

- **不要自动 `git commit` / `git push`**：含 Gitee、GitHub、gh-pages，必须等用户明确要求。
- **修改一律直接在 `master` 分支进行**：源码、测试、文档和工程配置都在 `master` 上修改；除非用户明确要求切换或创建分支，否则不得先放到其他分支再合并。
- **不要顺手更新文档**：API、README、CHANGELOG 等只在用户明确指定时改。
- **多事项请求先列待办**：用户一次提出多项问题时，先逐条列成清单；完成一项勾一项，不能只听前半句。复杂修复要把“代码、回归测试、文档、编译验证”分别列项。
- **不要做未被要求的重构或视觉改造**：先理解现有代码与用户已经验收过的外观，最小化修改。发现旁支问题先记录并说明，不要借修 bug 顺手大改。
- **不要中途停摆**：用户授权持续推进时，自己完成定位、实现、回归测试、编译和静态检查；只有缺产品决策、外部权限或需要用户实机操作时才暂停。
- **工作区可能有很多用户改动**：保留所有无关改动，不重置、不覆盖、不清理。
- **坚持纯指令式 API**：不引入声明式 UI、JSON UI、节点树 DSL、ViewModel、绑定表达式或响应式布局。Provider 只能改变视觉绘制，不能改变控件逻辑。
- **不恢复已删除的私有组合控件**：`PropertyGrid`、`VirtualTreeGrid`、`Timeline`、`DiffViewer`、`CommandPalette`、`CommandBar` 不进入官方 API。`FileExplorer` 是独立扩展待办，不能塞回主头文件。

## Bug 处理原则（最高优先级）

遇到 bug 先找根源，再修根源：

1. 不接受“换个机制让路径绕开”来掩盖内部 bug。
2. 只有确认根因在 Windows API / 系统 / 第三方库时，才做显式规避；代码注释、API 文档和 CHANGELOG 要写明这是外部问题规避。
3. 找不到根因就如实写“未定位”，不要猜“最可疑”，不要用延时、限幅、try/catch 或关闭功能掩盖。
4. 修复要包含能复现同一根因的回归测试；不能只凭“看起来好了”。

### 崩溃现场与符号

- 先看当前可执行文件同目录下的 `SystemDump/`（即 `build/demo/<平台>/<配置>/SystemDump/`）中**时间最新的真实 dump**，不要拿旧 dump 的结论套新崩溃。Demo 自带本地 minidump 处理；在管理员 PowerShell 运行 `tools/configure_dumps.ps1` 可把 HKLM 的 WER LocalDumps 也指到同一目录，避免在仓库根目录生成重复转储。
- Release 项目默认 `/DebugSymbols=false /DebugType=None`；目录里遗留的旧 `ZufyUI.pdb` 可能和当前 exe 不匹配。**绝不信任无匹配 PDB 的函数名**。
- 需要精确源码定位时，用当前源码单独构建一份带 `/DEBUG:FULL` 的临时二进制与 PDB，确认 PE 的 Debug Directory、PDB GUID/时间戳确实匹配，再映射地址；也可用字节序列把旧现场映射到当前同构函数。只读反汇编可以，不能为了看符号改发布产物。
- 常用命令：`cdb -z dump -c ".ecxr; kn 40; !analyze -v; q"`；优先看 `.ecxr`、调用栈、寄存器和可疑内存，不盲目遍历所有线程导致长时间卡顿。
- 区分异常码含义：`c0000409` 要读 FAST_FAIL subcode；`c0000005` 要判断是无效地址、UAF 还是对象成员被覆盖。曾出现“崩溃地址对应旧 PDB 的 CloseAllOpenMenus，实际真实热路径却是 `HitTestElement`”的教训。
- **完整页堆只用于抓现场**：它会让程序明显变慢，抓到后要关闭；检查 IFEO `ZufyUI.exe` 不应残留 `GlobalFlag/PageHeapFlags`，空键无影响。
- 开发阶段按用户要求可只编译测试源、不运行会弹窗的自测。不要反复自动拖拽尝试复现已知崩溃；用户会实机复现并提供最新 dump。只有用户要求运行自测或进入发布流程时才执行。

## Window / Flyout 生命周期（最新事故教训）

- **`Window::WndProc` 必须在整个消息处理栈持有 `shared_ptr<Window>`**（`enable_shared_from_this<Window>` + `messageKeepAlive`）。只在 `QueueToUIThread([keepAlive = popup]{})` 里保活不够：按钮回调打开 Shell / MessageBox 等嵌套模态循环时，队列任务会被提前抽干，旧 `Window` 可在 `OnMouseUp` 尚未返回时就析构，返回后访问悬垂 `this`。
- 真实事故链：PathPicker Flyout 的“浏览”按钮 → 打开模态 Shell 文件框 → Flyout `Hide()` 异步关闭旧 popup → 嵌套消息循环执行 keepAlive 队列并释放旧窗口 → Shell 返回 → 旧 `OnMouseUp` 继续 `RefreshPointerCursor → HitTestElement` → 访问被环境字符串复用的堆内存崩溃。修复点必须是消息栈保活，不是禁用按钮或延时关闭。
- **窗口登记表不能暴露半析构对象**：`~Window()` 开始和 `WM_DESTROY` 触发任何 `Closed` 回调前先 `UnregisterWindow` 并清 `id_`，避免重入 `CloseAllOpenMenus/ShowAt` 遍历已释放 `Window*`。
- `Closed`、`OnMouseUp`、信号槽里都可能释放最后一份外部 `shared_ptr`；不要假定同步回调返回后 `this` 还由调用者外部持有。
- **模态框首次点击穿透**：进入嵌套模态循环前释放父窗口的 Win32 鼠标捕获（`Window::RunModal` 已有修复）；不要靠额外遮罩或延迟激活掩盖。
- **Shell 文件选择器**：只使用真实 `FileDialog` / Shell API，禁止假选择器。owner 必须是主窗口而非置顶 Flyout；打开前隐藏 Flyout、激活主窗口，返回后经 UI 队列恢复 Flyout 并按原设置 Pin。取消/应用关闭 Flyout 时必须把主窗口恢复到前台。
- **Flyout 时钟**：`HoverTick` 必须在 `ShowNoActivate` 之前连接并配好回调；否则第二次创建窗口时首轮 `WM_WINDOWPOSCHANGED` 启动的定时器可能错过连接，淡入永远停在 65%。
- **交互浮层不要无意义淡入**：PathPicker Flyout 明确 `SetAnimationDuration(0)`，第二次打开不能停半透明。不会用“慢一点过渡”掩盖状态机错误。
- **Flyout 拖动要跟手**：空白区域拖动由 `WM_MOUSEMOVE` 直接驱动，不靠 16ms 轮询追赶鼠标；`WM_LBUTTONUP` 仍交回正常 `OnMouseUp` 来清 `pressedElement_` 并 `ReleaseMouseCapture`。输入框、按钮等交互区域不能当拖动把手。
- Flyout / 弹窗外层空白命中必须尊重可见形状与模态层；关闭后不能留下仍能命中或挡焦点的底层窗口。
- **脱离窗口的子树必须递归注销**：`ClearChildren()` / `SetRootLayout()` 销毁或换下子树前，每个后代都必须在 `windowId_` 清零前调用 `Window::ForgetElement`。只注销顶层会让嵌套 Apply/Cancel 按钮在同步关闭 Flyout 时留下 `currentHovered_`，返回 `OnMouseUp` 后 `UpdateHover` 直接 UAF；已经挂到窗口的捕获元素回调前也要确认 `mouseCaptureElement_` 仍指向它，防止同步销毁后的裸指针继续派发。

## 主题系统与 Provider

- **默认 Fluent Provider 必须 100% 复现原有 Fluent 外观**，包括列表悬停圆角、输入框、下拉、指示器、标题栏和动画节奏。内置 Fluent 只是 Provider 的一种实现，不是库行为本身。
- **Provider 只决定“长什么样”**：边框、填充、文字、图标、渐变、图片、自定义 Brush、各状态颜色、动画视觉插值。控件逻辑、布局、命中测试、裁剪、拖拽、动画时钟、展开/收起、滚动、弹层行为属于库，不交给厂商重写。
- 所有控件、所有状态、所有可视图层都必须能从 Provider 或元素 Style 覆盖；不能只有卡片/按钮支持。渐变、位图背景、自定义 Brush、三阶段 `PaintOverride` 和模板回调均已具备，新增控件也必须接同一套 Style。
- **背景填充不要杀死亚克力**：大表面（Card、数据视图、Tab 内容、Expander、Drawer 等）默认使用可调半透明表面（`surfaceOpacity = 0.40`），在内容下方铺背景层，让窗口 Acrylic/Mica 透出来；不能改成不透明纯色或厚重底色压住边框层次。
- **状态栏也必须透出背景**：`StatusBar` 使用 Fluent `SurfaceAlt` 背景并乘大表面 `SurfaceOpacity`，不能恢复成不透明底；Demo 的自定义 Provider 也不能把 StatusBar 默认改写成 `StyleFill::None()`，否则会绕过 Fluent 背景色。内置数据编辑 Flyout 的标题/按钮/默认错误文案由 `DataEditController::SetLanguage()` 统一切换，Demo 中文界面必须同步设置。
- **控件内部 Acrylic 合成**仍是明确延后的独立模块任务：以后要复用窗口 Acrylic 能力做成可直接设置的控件填充 API；当前先由半透明表面 + `StyleFill::Bitmap/Custom` 过渡，不能把 Custom Brush 冒充完整内部 Acrylic。
- **圆角必须内缩**：所有列表项、下拉项、按钮、卡片等圆角矩形都必须在父容器/视口矩形内，不能卡边或外扩到 Flyout/Dropdown 本体之外。标题栏三件套是特殊例外，保持直角。
- **指示器不要被乱改**：各类选中指示器的纵向高度比例全库统一，且与左边界对齐；只改用户指定的圆角/位置/动画问题，不擅自缩小或换样式。
- **状态动画直接由当前值混合到目标值**：悬停、按下、选中一步从当前绘制值到目标颜色，禁止“先变亮再变暗”或两次过渡。标题栏按钮悬停按要求线性；其它控件使用既定缓动。
- TreeView 指示器两套规则：层级不变时 X 固定、Y 用 ListView 同款缓动；跨层级时 Y 先到位，X 起始停留后匀速移动、末段减速。ListView 按钮模式不得新增圆角半径 API；圆角策略统一在主题/默认控件行为中。
- **Dropdown / ComboBox**：悬停和选中是整行覆盖的圆角项，不画白色独立方块，不做一半透明一半实色的割裂效果，不出现独立大边框；本体悬停/按下必须仍有效。指示器不能越界。
- **裁剪是绘制逻辑**：PageHost、日期选择、TreeView 展开、Flyout 转场等必须裁到内边界，不能因 Provider、缩放矩阵或状态切换把文字画到阴影上。Provider 不得改裁剪边界。
- **阴影三模式必须保留 API 可选**：①重工业填充实心阴影、②仅外部边缘无中心填充、③外阴影+同参数内阴影；默认只画向外阴影。阴影必须严格对齐元素真实 arranged bounds，尤其 Y 轴不能偏；不要擅自给未缓存 Card 降低阴影层级、禁用阴影或改变质量，库不替用户做性能取舍。
- **Card 默认缓存关闭**：不要为“优化”重新默认开启 Card 缓存；内存/CPU/GPU 选择权留给用户 API。
- ThemeProvider 的 `ThemeManager::Map`、来源追踪、缓存 key 必须包含 Provider 版本/元素 revision/状态与 DPI 等会改变结果的维度；缓存失效后要标脏并正确排帧。

## 布局、命中、滚动与输入

- **显式尺寸是测量契约**：给定宽高必须真的在内部按该尺寸排。禁止“测 260、排 274、再裁剪掩盖溢出”。文本框、下拉文本、过滤框等单行控件要服从父容器边距和可用宽度，不能把横向滚动区撑大。
- **动画不改用户尺寸属性**：不要在 `UpdateAnimation` 每帧 `SetHeight`/重复 `InvalidateLayout`；用独立动画状态参与 Measure，每帧最多一次布局失效。初始折叠也要测一次，展开容器内容要按目标展开状态进入 `childrenView_`，不能只看进度值。
- **命中必须和绘制/裁剪一致**：HitShape、圆角、模态矩阵、不可见层、已禁用元素都要在命中前判断；转场退场层不能挡新层点击。外层透明区域不能命中底层基座造成穿透。
- **滚动条归属**：鼠标在滚动条上时，滚轮强制滚动该滚动条所属滚动区域；到极限才向外层冒泡。悬停/滚动后即使鼠标不移动也要重新评估悬停，避免滚走仍保持旧 hover。滚动恢复用户认可的原模式、平滑且跟手；默认速度和参数通过 API 可调，不擅自加会改变手感的惯性机制。
- **Switch / Toggle / ProgressRing 等几何不能受通用圆角 token 影响**：它们的椭圆、胶囊、环有自身几何契约。
- 输入/按钮回调可能同步销毁控件：回调后继续访问元素前要检查 lifetime；`Window` 级保活见上文。
- 缓存粒度和失效：缓存逐控件；尺寸变化/布局变化才使自身缓存失效；内容/颜色/状态改变要 `RequestRepaint`；子变化不要去作废父缓存（父缓存不包含子树）。

## 路径、文件与通用控件

- **PathPicker 校验不能只有一句“路径无效”**：必须返回结构化 `ValidationError::{None, Empty, InvalidCharacters, NotFound, TypeMismatch, IoError}`，并给具体文案：路径不能为空 / 路径包含非法字符 / 路径不存在 / 目标不是文件或文件夹 / 无法访问该路径。
- **空值是否允许由调用方决定**：`SetAllowEmpty(bool)` 是公开且默认 false 的 API；允许为空时编辑器不报错、应用可用，业务可走自己的特殊分支。主 PathPicker 与独立 Flyout 必须同步该选项。
- `ValidatePath`、`DescribeValidationError`、`GetValidationError`、`GetValidationMessage` 要区分候选值和当前值；文本输入 300ms 防抖，程序化设置/Shell 选择/拖入立即校验。Win32 `ERROR_FILE_NOT_FOUND/PATH_NOT_FOUND/INVALID_NAME` 要正确归类，不能都塞到 IoError。
- **Breadcrumb 要忠实移植 ZExplorer 地址栏逻辑**：路径语言文本 ↔ 逻辑路径段通过用户注入 codec 转换，不绑定文件系统；可关闭/替换编辑；校验器、错误态、前导图标/文字都开放 API。当前段只导航，点击空白区域才进入编辑，首次编辑不能只显示一个字母。
- 文件选择卡包含标题、路径输入、右侧原生 Shell 选择按钮、错误信息、取消/应用；文件/文件夹/类型/多选/过滤策略全部由调用方配置。常驻 Flyout 不加额外 Card 外壳，整块支持拖入，空白可拖动，输入和按钮优先交互。
- InfoBar / Notification 关闭按钮无常态背景、悬停向提示色加深渐变、点击按下即关闭，不能只有按下无悬停；关闭图形按按钮矩形中心绘制，不能偏。
- TreeView / ListView 按钮模式：单列、无表头/外边框/分割线，默认关闭框选，悬停/选中为内缩圆角整行，指示器有动画且与行比例统一。
- 数据控件用户编辑统一走独立 **Flyout**，禁止重新引入单元格内联编辑。`DataEditorFactory` 可返回任意 `UIElement` 内容，`DataEditFlyoutFactory` 可改 Flyout 外观；校验/提交失败必须保持 Flyout 并显示错误，只有接受后才关闭；库不隐式改调用方模型。`DataGrid::SetEditor/EditCell/Undo/Redo` 保持兼容。
- ListView 任意内容必须支持普通与按钮模式：ListView 继续拥有圆角行背景、悬停/选中、指示器和内置勾选框；自定义内容排在按钮真实内区并裁剪到视口。交互控件消费点击，空白区域仍选择行；移动/排序同步搬运行内容，禁用行阻止交互；provider 只缓存可见/已访问行，并由 `NotifyChanged/NotifyReset` 失效。

## 代码与对象契约

- `UIElement::GetChildren()` 返回内部缓冲引用；同一次遍历期间不要对同一元素再次 `GetChildren()`。容器递归子节点各自缓冲安全。
- 元素只保存窗口 id，不保存裸 `Window*`；窗口销毁后 `GetWindow()` 返回空。数据视图元数据避免使用会因排序/增删失效的下标或裸指针。
- `UIElement` / `Window` 继承 `ConnectionOwner`，连接随接收者析构自动断开；成员函数槽用自由 `Connect(receiver, signal, &Class::Method)` 或 `ConnectWeak`，不要写 `elem->Connect(sig, &Class::Member)`。
- 全局 `UIZSignals::*` 订阅者按 `GetWindow()` 或传入 `Window*` 过滤，禁止跨窗口误处理。
- UIA 可在 COM/RPC 线程进入：context、元素 provider、映射表必须锁保护或持有稳定生命周期，窗口释放前 detach provider；不得留下可被 UIA 回调的悬垂对象。
- 多线程渲染涉及的控件数据修改必须用 `RenderGuard()` / `LockRender()`，尤其 Tree/List/Table 的数据修改与渲染遍历。
- **named-module header-unit 兼容**：MSVC 14.52 会把模块导入可见内联函数里的可析构 `thread_local` 发射成 C++ 修饰的 `__tlregdtor`，与 CRT 的 C 符号不匹配而链接失败。库只支持单一 UI 线程，模块可见的活动 Flyout 等 UI 栈不得重新改成可析构 `thread_local`；`module_smoke.cpp` 必须同时实际触发 `ZSignal::Fire`，防止只编译不实例化漏掉同类模板问题。
- **PaintPlan 必须覆盖真实绘制溢出与窗口自绘**：元素 `bleed + shadow extent` 是其声明过的自身绘制边界，不能只在启用离屏缓存时才计入 damage；未缓存的阴影、自绘同样必须完整清除旧范围并更新新范围。重写 `RenderContent()` 且绕过基类元素树时自动固定整窗；仍调用基类但额外直接绘制时，调用方必须通过 `RequestPresentDamage()` 报告实际改动的客户区 DIP 范围，无界或无法证明安全的直接绘制必须调用 `RequestFullRedraw()`。
- **后绘制层必须声明 DamagePlan 范围**：`UIZSignals::DrawOverlay` 的范围式回调签名为 `(Window*, ID2D1RenderTarget*, OverlayDrawScope&)`；`rt == nullptr` 是只报范围的预检，非空才绘制。每次调用都要 `DeclareDamage()`、`DeclareNoDamage()` 或 `DeclareFullWindow()`；旧两参数订阅和遗漏声明默认整窗。库内 Dropdown 必须走同一接口，禁止另开按控件类型硬编码的局部呈现通道。
- **局部重绘必须按元素作用域提交**：复合自绘控件的行/页签/分隔条/滚动条悬停使用 `RequestRepaint(Rect)`，范围与 `GetArrangedRect()` 同坐标系，并包含旧范围 ∪ 新范围；窗口负责累计变换与裁剪，同一元素的不同局部范围在同一帧内保留为多个候选。普通整元素状态才用无参 `RequestRepaint()`。任何在局部提示之后调用的无参 `RequestRepaint()` 都会扩大回元素自身；反过来，同帧已挂起的整元素请求不能被后来的局部 `RequestRepaint(Rect)` 缩小，延期重绘也按整元素处理。ListView/TableView/TreeView/TabView/MenuBar/SplitView/SettingsList 这类容器的内部条目悬停不得再伪装成整控件根 `StyleState::Hover`，条目状态通过对应 `row` / `header.item` / `splitter` 等 part 的显式状态解析。
- **多脏矩形必须一次规划、一次提交**：`maxDirtyRects` 默认 4；大于 1 时保留独立范围，转物理像素、外扩抗锯齿保护并规范化为互不重叠矩形，超限时按包含后续相交吸收的最终增面积合并。多矩形局部帧逐块恢复背景，用单个几何遮罩重放一次场景，`RenderContent` / `DrawOverlay` 仍每帧各调用一次，再由一次 `Present1` 提交全部 RECT；`fullRepaintAreaRatio` 看最终规划总面积。统计 `framesFull` / `framesPartialAccepted` / `dirtyRectsSubmitted` / `pixelsDeclaredDirty` / `pixelsComposed` 只在成功 Present 后累计；无变化跳过不改变基线。创建、Resize 或设备重建后没有已确认基线，首个成功帧必须完整。
- **透明被动表面的 hover 只随 Provider 重绘根**：`Label`、`Layout`、`LayoutHost`、`PageHost`、`ScrollViewer` 默认没有根级 hover 外观，通过 `HoverPaintRequiresProvider()` 让基类仅在存在显式窗口/应用 `StyleProvider` 时 `RequestRepaint()`；有真实 hover 动画或状态绘制的控件必须自行重写 `OnMouseEnter/Leave` 并只登记实际范围。`ScrollViewer` 不得向内容根伪造 `OnMouseLeave()`，也不得二次转发 `OnMouseMove()`，事件命中统一由 Window 负责；否则被拉伸到视口的透明内容根会把空白边距 hover 放大成整窗。
- **动画末帧只登记实际活动叶子**：容器 `HasActiveAnimation()` 会聚合子元素，不得把这类祖先放进 `lastActiveAnimElements_` 的最终补绘集合，否则悬停/展开结束会把占满窗口的根容器标脏。主题切换也只允许一次整窗事务，`ThemeManager::IsApplying()` 期间的逐元素 setter 不得再排队后续整窗。
- `.with(&T::Method, args...)` 只用于无默认参数、无重载、非初始化列表的成员函数；可选行为拆成两个无默认参数的具名重载。`apply` 只作逃生舱；DSL 短工厂统一 `Z` 前缀。

## 测试、文档与构建

- **测试拒绝形式化**：新增修复必须有真实断言能命中根因。生命周期 bug 要构造嵌套消息/销毁场景；Flyout 要覆盖第二次打开、连续开合、真实输入路由与拖动；PathPicker 要覆盖每个 `ValidationError` 和 AllowEmpty；主题/裁剪要覆盖默认 Fluent 几何与各 Provider 状态。
- **动画中间帧测试要控制时钟**：验证精确位移/缩放/中间态时，直接调用生产的 `UpdateAnimation(dt)` 并同步出帧，不能依赖 `PeekMessage + sleep` 恰好抓到某个 20–30ms 窗口；真实 `WM_TIMER/HoverTick` 续帧另设独立等待用例。复杂页动画切换后 `AddChild` 的 `childrenView_` 必须同步刷新，避免同一调用栈内立即遍历子项时读到旧空列表。
- Demo 是可视化验收入口：控件要有意义、能真实操作、布局清楚，不能堆“新控件 A”或把页面撑爆。新增功能与回归测试要整理进已有分类页面，不无限追加杂乱卡片。
- 开发期不要运行会弹窗打断用户的完整自测；用户要求“提交时再跑测试”就只编译测试源。报告要如实区分“已编译”与“已运行通过”，不能把编译成功说成运行通过。
- 文档编码：`.md/.tex` UTF-8 无 BOM；含中文的 `.h/.cpp` UTF-8 带 BOM；`tools/*.ps1` 纯 ASCII 无 BOM。运行：
  ```powershell
  python tools/check_api_parity.py
  powershell -ExecutionPolicy Bypass -File tools/ensure_bom.ps1 -Root . -Check
  git diff --check
  ```
- **版本敏感数据复核**：每次版本更新（包括补丁版本）必须逐项检查 `docs/RELEASE_METRICS.md` 与 `docs/RELEASE_METRICS.en.md`，重新核对当前版本、Demo `Release | x64` EXE 的 bytes / KiB、可选外部 DLL、Demo 平均内存及其运行条件、完整自测模块/断言数、编译基准、链接探针、文档站页面/链接数和功能截图描述。内存数据必须带 Windows 版本、窗口尺寸、DPI、背景材质、采样口径与外部进程范围；不得把单次或旧版测量写成普遍保证。发生变化的数字同步更新中英文 README、指标文档与 `docs/site/`；未复测的项目在发布报告中明确标注“沿用上一版基线，未复测”或省略。
- 中英文 API 同一章代码块必须行数与顺序完全一致。用户没让构建文档站点时不要跑 `tools/build_docs.py`。
- **社区参考必须明确署名**：更新 README、API 文档、CHANGELOG 或第三方声明时，只要最近一次改动参考、吸收、适配或对照了社区版的设计、API、代码，就必须写出：
  - 参考自：`whrct22（gitee）` 维护的 ZufyUI 社区分支；
  - 地址：<https://gitee.com/whrct22/ZufyUI>；
  - 感谢贡献，并说明是参考/手工适配而非整包照搬；
  - 明确列出参考范围（例如最近一次 v2.1.0 八层指令式同步，或早期弹窗行为）。
  不能只含糊写“社区版”。README 的“第三方代码与致谢”、文档站点独立的“第三方贡献”一级大章节和 `THIRD_PARTY_NOTICES.md` 要同步更新；第三方贡献是站点一级导航，不是塞在 API 手册末尾的普通小节。没有涉及社区参考的后续改动无需强行添加，也不得删除既有署名。
- 开发期推荐只编译不弹窗：
  ```powershell
  powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64 -SkipDebugger -SkipTests
  ```
  注意 build 脚本会停止正在运行的 `ZufyUI`/调试器进程。完整发布才跑默认 build（含 debugger 与完整自测），并在用户明确要求后推送。
- **默认测试矩阵**：除非用户明确要求扩大范围，或本次改动涉及系统/平台行为，否则日常验证和正式发布默认只构建并测试 **`Release | x64`**，不要习惯性补 Debug、x86、Win32、四配置或额外平台矩阵。只有涉及以下内容时才追加相关配置：Win32 窗口/消息/输入/IME/拖放/剪贴板、DWM/Direct2D/DirectComposition/Acrylic/Mica、UIA/COM/OLE、线程/跨线程渲染、进程/句柄/Shell、HWND/WebView2 等原生互操作、x86/x64 ABI 或工具链差异。非系统类控件、布局、主题 Provider、文档和测试改动不触发扩展矩阵。
- **快速自测与工程门禁**：
  - `tools/run_tests.ps1` 支持 `-Platform x64|x86`、`-Configuration Release|Debug`、`-Suite <名称或子串>`、`-ListSuites`、`-BuildOnly`、`-ForceRebuild`、`-MaxParallel`（并行运行测试）、`-BuildParallel`（并行编译模块，默认 `min(4, CPU)`）；只改某个领域时可先跑定向 suite；完整 `Release | x64` 自测是默认发布基线，扩展配置只在具备上述系统相关理由时执行。
  - 自测采用 `src/tests/test_pch.h` 共享 PCH + `src/tests/modules/test_*.cpp` 多模块独立 EXE：库/PCH 变更才重建共享 PCH，模块 `.cpp` 或 `test_harness.h` 变更只重建对应模块。编译缓存（PCH/OBJ/哈希）位于根目录 `temp\test-cache\<platform>\<configuration>`（已 gitignore）；测试 EXE 在 `build\tests\bin\<platform>\<configuration>`，Debug PDB 在 `build\tests\symbols\<platform>\<configuration>`，每次运行的逐模块 stdout/stderr 与编译日志在 `build\tests\logs\<platform>\<configuration>\<run-id>`，`summary.txt` 与 `latest.txt` 在 `build\tests\results\<platform>\<configuration>`，测试辅助程序预留 `build\tests\helpers`，不得覆盖旧日志；不要绕过哈希手工复用旧 EXE。`-BuildOnly` 只能报告“已编译”，不能报告“测试通过”。
  - `tools/check_repo.ps1` 聚合 API 双语 parity、BOM、目录布局、模块依赖图（`check_modules.py`）、PowerShell 纯 ASCII/语法解析、Python 工具语法、工作区 diff 检查和 `docs/site` 内部链接扫描（`-SkipDocs` 可临时跳过较慢的链接扫描）。
  - 模块化专项验收：`tools/run_multi_tu_test.ps1` 用 5 个无共享 PCH 的独立 TU 验证 core/controls/data/professional 具体模块头与链接；`src/CMakeLists.txt` 提供 `ZufyUI::Core/Platform/Drawing/Controls/Data/Charts/Services/Professional/Dsl/All` 与 Core/Data/All 三个 smoke；`tools/build_modules.ps1` 是可选的 MSVC C++20 `ZufyUI.Core/Widgets/Data/Professional` 四模块验收。默认只验证 `Release | x64`；涉及模块边界、头单元、ODR、平台宏或系统互操作时再追加对应的 multi-TU / named-module / Debug / x86 专项。
  - `.github/workflows/ci.yml` 云端仍包含 x64/x86 和模块专项；这只是远端兜底，不改变代理本地“默认只测 `Release | x64`，系统相关改动才扩展”的规则。CI 不能替代本地针对性验证。
  - `tools/*.ps1` 必须保持纯 ASCII 且可被 Windows PowerShell 5.1 解析；`tools/check_repo.ps1` 会拦截非 ASCII 字符和语法错误。
  - 需要彻底清理本机构建/缓存时使用 `powershell -ExecutionPolicy Bypass -File tools/clean_build.ps1 -IncludeTemp`；脚本只清空并重建仓库内 `build/` 与 `temp/`，会先确认 ZufyUI/调试器未运行并校验每个删除目标都在目标目录内。
- **源码目录边界**：仓库根目录只保留标准元数据、`src/`、`build/`、`docs/` 以及独立的 `tools/` 脚本目录和 gitignore 的 `temp/` 缓存/临时目录。`src/include/` 保存公共兼容聚合头（外部包含路径统一加入 `src/include`）；真实实现位于 `src/include/ZufyUI/{core,style,platform,drawing,controls,data,charts,services,professional,dsl}/`，模块依赖只能用 `ZufyUI/<模块>/<头>` 直接包含，不得让内部头反向包含聚合 facade。`core/WindowAccessibility.inl` 是 `Window.h` 的续篇，UIA/调试实现属于 Core，不能重新移回 `WindowTool.h`。`src/include/ZufyUI/modules/` 只放可选 C++20 named-module 接口，默认 header-only 构建不得依赖它。`src/demo/` 保存 Gallery 的 `ZufyUI.cpp`、`pch.h`、`pch.cpp`、`resource.h`、`ZufyUI.rc` 与应用图标；`src/tests/`（含 `modules/`、`multi_tu/`、`benchmarks/` 与 smoke 源）、`src/ZufyUIDebugger/` 以及 `src/ZufyUI.slnx`、`src/ZufyUI.vcxproj`、`src/CMakeLists.txt`、`src/CMakePresets.json` 全部位于 `src/`。`build/` 只允许分类目录：`cmake/`（CMake/MSVC 模块构建、smoke EXE、benchmark JSON）、`demo/`（Demo EXE/PDB/SystemDump）、`debugger/`（Debugger EXE/PDB）、`obj/`（MSBuild 中间文件）、`tests/`（`bin/symbols/logs/results/helpers`）；不得把源码、旧实验目录、`final*`、`provider-test*` 或缓存塞进 `build/`。所有站点源、文档资产、`site.json` 与正式生成站 `docs/site/` 统一位于 `docs/`。脚本只放根目录 `tools/`，必须通过 `$PSScriptRoot` / 相对路径定位仓库，不写死工作区绝对路径。新增控件不得放仓库根目录，按领域加入既有模块目录并更新 `check_modules.py` 的层规则。
- **待办维护**：`TODO.md` 是官方权威待办，随主仓库跟踪和推送，不再放入 `.gitignore`。只保留当前真实未完成项和用户明确要求延后的项目；已完成或被用户明确拒绝的条目直接删除，拒绝理由沉淀到本文件。当前用户指定保留：FileExplorer 独立扩展、属性编辑抽象到所有视图；另记录延后的控件内部 Acrylic 与 Markdown 行内代码真实嵌入控件。
- **正式静态站点产物**：`docs/site/` 是仓库内唯一权威站点生成目录，必须随文档改动一起提交、推送并纳入发布；以后所有站点构建结果都直接输出到这里，不再只保存在临时目录。gh-pages 从已提交的 `docs/site/` 同步，保证主分支与在线站点一致。

## 正式发布流程（用户明确要求发布后执行）

完整发布按以下顺序执行，不能跳步，也不能把“只编译”说成“测试通过”：

1. **冻结范围与版本**
   - 必须先获得用户明确的发布授权；保留工作区内无关的用户改动，不覆盖、不重置。
   - 检查 `src/include/ZufyUI/core/Foundation.h` 的 `ZufyUI_VERSION_MAJOR/MINOR/PATCH` 与 `ZufyUI_VERSION_STRING` 为单一版本来源（聚合头 `ZufyUI.h` 不再重复定义宏）。
   - 同步 `CHANGELOG.md` / `CHANGELOG.en.md`、`README.md` / `README.en.md`、`docs/src/API.md` / `docs/src/API.en.md` 的版本、摘要、API 变动与最近修复。
   - 按 `docs/RELEASE_METRICS.md` / `docs/RELEASE_METRICS.en.md` 复核本版本会变化的体积、内存、测试规模、编译基准、文档页数与截图，更新中英文基线。
   - 最近改动若参考社区版，按上文规则在双语 README、文档站点独立“第三方贡献”一级大章节、双语 CHANGELOG 与 `THIRD_PARTY_NOTICES.md` 写出 **whrct22（gitee）**、社区地址、参考范围和感谢贡献。

2. **发布前静态检查**
   ```powershell
   powershell -ExecutionPolicy Bypass -File tools/check_repo.ps1
   python tools/check_api_parity.py
   powershell -ExecutionPolicy Bypass -File tools/ensure_bom.ps1 -Root . -Check
   git diff --check
   ```
   中英文 API 代码块不一致时必须先补齐；同时确认 `build/` 与 `temp/` 全部保持 ignored，且 `build/` 顶层仅有 `cmake/demo/debugger/obj/tests` 这些分类目录。

3. **默认 `Release | x64` 完整构建 + Debugger + 完整自测**
   默认只执行：
   ```powershell
   powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x64
   ```
   该配置必须完成：BOM 校验 → Demo 构建 → `ZufyUIDebugger` 构建 → 编译并实际运行 `src/tests/modules/test_*.cpp` 全部模块测试。Demo 产物在 `build/demo/x64/Release/`，Debugger 在 `build/debugger/x64/Release/`，中间文件在 `build/obj/`；测试编译缓存在 `temp/test-cache/`，EXE/PDB/日志/结果/辅助程序分别位于 `build/tests/{bin,symbols,logs,results,helpers}/`。记录真实通过/失败数；失败就停止发布并定位。

   只有本版本涉及上面“默认测试矩阵”列出的系统/平台/ABI相关内容，或用户明确要求时，才依次追加：
   ```powershell
   powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Debug   -Platform x64
   powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release -Platform x86
   powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Debug   -Platform x86
   ```
   扩展理由必须写进发布报告，不能无差别跑四配置。

   如果测试或 Demo 崩溃，先看 `build/demo/<平台>/<配置>/SystemDump/` 中本次最新的 dump，按本文件崩溃规则定位，禁止无证据归因于环境。

4. **按改动触发的模块化专项验收**
   - 普通控件、主题、布局、文档和纯测试改动默认不重复跑模块专项；只有修改公共/模块头边界、CMake target、头单元、ODR、平台宏或系统互操作相关代码时，才执行 CMake 目标 smoke、multi-TU 链接与 x64 Release 可选 C++20 named modules：
     ```powershell
     cmake -S src -B build/cmake/release-x64 -A x64
     cmake --build build/cmake/release-x64 --config Release --parallel
     .\build\cmake\bin\Release\zufyui_cmake_core_smoke.exe
     .\build\cmake\bin\Release\zufyui_cmake_data_smoke.exe
     .\build\cmake\bin\Release\zufyui_cmake_smoke.exe
     powershell -ExecutionPolicy Bypass -File tools/run_multi_tu_test.ps1 -Platform x64 -Configuration Release
     powershell -ExecutionPolicy Bypass -File tools/build_modules.ps1 -Platform x64 -Configuration Release
     ```
   - 需要模块专项时运行 `tools/benchmark_build.ps1` 记录本次实际编译数据到 `build/cmake/benchmarks/latest.json`；该文件是 ignored 报告，不提交。只有涉及系统/平台/ABI或模块接口状态变化时，才再补 x64 Debug multi-TU/modules 与 x86 Release multi-TU。
   - CMake 目标边界改动的验收必须覆盖 Core、Data、All 三个 smoke；新增模块目录要同步 CMake target、模块检查层图和工程文档。

5. **API 文档站点（固定输出到仓库内 `docs/site/`）**
   - `tools/build_docs.py` 从 `src/include/ZufyUI/core/Foundation.h` 读取版本，固定输出到 `docs/site/`：
     ```powershell
     python tools/build_docs.py --out-dir docs/site --md2html ..\md2html\zufydocs.py
     ```
   - `docs/site/` 是权威站点产物，随文档源一起提交到主仓库并推送；不要只把最新站点留在临时目录。检查生成文件、导航分组与内部链接后再提交。
   - gh-pages 只是 `docs/site/` 的远程部署副本：在临时 gh-pages 工作副本中同步已提交的 `docs/site/` 以及必要的 README/许可证说明，再提交并推送两个远端，确保在线页面与主仓库产物一致。

6. **本地提交与标签（仅在用户明确要求时）**
   - 检查 `git status` / `git diff --stat`，排除构建产物、dump、临时目录。
   - `git add -A` 后 commit，提交信息如实概括本版本；创建指向本次 release commit 的版本 tag。

7. **推送（仅在用户明确要求时）**
   - `origin` = Gitee `zhc9968/ZufyUI`，`github` = GitHub `zhc9968/ZufyUI`。
   - 先推 `origin` 的当前分支与 tag，再推 `github`；GitHub 网络失败时按用户要求启用或使用系统代理重试并检查实际 exit code。不能把“执行过推送”当作远端成功，需核对远端分支/tag。
   - 更新 gh-pages 时在临时目录独立提交并同时推送两个远端，确认在线页面版本不是旧页面。
   - **每次 GitHub Release 必须附带 Demo 资产**：`.github/workflows/release.yml` 会在 Release published 后构建 `Release | x64`，上传 `ZufyUI-<tag>-win64.zip` 与同名 `.sha256`。压缩包必须包含 `ZufyUI.exe`、同目录 `WebView2Loader.dll`、README、`LICENSE`、`THIRD_PARTY_NOTICES.md` 以及 WebView2 原始 `LICENSE/NOTICE`。发布完成后必须核对 GitHub Release 资产确实存在且 workflow 成功；若 Release 由 `GITHUB_TOKEN` 创建导致 `release` 事件未触发，必须手工 `workflow_dispatch` 该 workflow 并按同名 `--clobber` 补传。

8. **发布报告**
   - 汇总默认 `Release | x64` 构建与完整自测结果、静态检查结果；报告本版本 Demo EXE 的 bytes / KiB、内存区间及测试条件、编译基准、文档页数，以及 `RELEASE_METRICS` 是否已同步；若因系统相关改动触发扩展矩阵或模块专项，要逐项列出触发原因与实测结果。同时报告 commit hash、tag、两个远端推送状态、gh-pages 状态，以及 GitHub Release 的 Demo zip / sha256 资产与对应 workflow 状态。
   - 任一项失败或未执行都要明确写出，不能用“完成”掩盖。
