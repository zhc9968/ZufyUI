# ZufyUI 待办清单（TODO）

> 单一权威待办，随主仓库跟踪、评审和发布。基线：`v2.3.0` 数据控件用户可编辑与任意内容之后。
> 规则：完成一项删一项；用户明确拒绝的条目也删除，并把约束写进 `AGENTS.md`。不为“看起来丰富”保留已过时审计项。

## v2.6.1 · 异步加载与自定义等待页

面向慢盘、远端数据和大型页面。直接使用 ZufyUI 即可，保留 v2.6.0 的同步 `LazyPages::Navigate`。数据来源由调用方注入，无需 ZufyApp 或内置网络客户端。

- [ ] 提供可替换的等待页和错误页。支持延迟显示、未知进度和可量化进度，快速完成时不闪屏。
- [ ] 支持取消、超时、重试。失败时保留原页和来源诊断，重试使用新请求，取消后忽略迟到的结果。
- [ ] 后台只准备允许跨线程的数据。控件创建、绑定和页面切换在 UI 线程完成。快速切页只提交最后一次请求，关窗后不得回调已销毁的对象。
- [ ] 用可控的慢读取和模拟远端来源验证进度、取消、超时、失败后重试、切页乱序、关窗及缓存命中。覆盖大页面和仅使用 UI 的独立工程，确认原同步路径仍通过。

## 模块化之后的版本（v2.3.0 起）：用户明确保留 / 延后的项目

| 级别 | 项目 | 目标与边界 | 落点 |
|---|---|---|---|
| 🔴 | **FileExplorer 独立扩展（参考 ZExplorer）** | 用户明确要求放入待办并亲自规划。做成独立扩展头，不进入官方主库头；吸收 ZExplorer 的目录模型、地址栏/面包屑、异步枚举、导航栈、导航历史、拖放、文件过滤/多选回调、常驻置顶文件选择体验与视觉密度。依赖可注入的数据源/文件系统接口，保持纯指令式，不复制私有组合控件。 | 独立扩展头（名称待用户确定） |
| 🟡 | **控件内部 Acrylic 合成** | 用户明确说“后面说”的延后项。目标是为控件/模块内部提供真正的 Acrylic 填充能力，可复用窗口现有 Acrylic 配方与合成，并开放给 StyleProvider/元素填充 API。当前过渡方案是大表面半透明（默认 `surfaceOpacity = 0.40`）+ `StyleFill::Bitmap/Custom`；Custom Brush 不能冒充完整内部 Acrylic。 | 主题/绘制模块（待定） |
| 🟢 | **MarkdownView 行内代码真实嵌入控件** | 当前行内代码仍以样式区分。按用户“太麻烦可延后”的要求保留：评估在 Layout 中嵌入只读单行 TextEdit 或无边框复制控件，保留选择、复制、主题背景，而不是只画强调文字。 | `src/include/ZufyUIProfessional.h` / 文本布局模块 |

### 已落地，不再列为待办

- v2.3.0 数据控件用户编辑已落地：ListView / TableView / DataGrid / TreeView 统一 Flyout 编辑，类型内容、校验、提交、取消、错误态和 Flyout 外观均可由指令式 API 注入；ListView 支持任意 `UIElement` 行内容、按钮模式与懒加载 provider。
- v2.2.0 模块化已完成：43 个职责模块头 + `core/WindowAccessibility.inl` 续篇 + 可选 `.ixx`，六层单向依赖、CMake 模块目标/smoke、5-TU 链接测试、依赖门禁与编译基准均落地；旧聚合头、API 与默认 Fluent 行为保持兼容。
- 控件渐变、纯色、透明度、圆角、边框、背景位图与自定义 Brush 已统一进入 `StyleProvider` / `StyleFill`；控件背景图片已有 `StyleFill::Bitmap`。
- `Command` 命令对象及 Ribbon 绑定、SystemTray、Flyout/RichToolTip、Breadcrumb 抽象、PathPicker/FileDropZone、Date/Time/DateTime/DateRange、Skeleton、InfoBar/Notification 等已在 v2.1.0 落地。
- PathPicker 的结构化校验、`SetAllowEmpty`、Flyout 无淡入、直接拖动、窗口消息栈保活均已实现并有回归断言；不要再把已完成修复重新加回待办。

## 仍需评估的工程与 API 项目

以下条目经过 v2.1.0 实现复核才保留；若后续确认在现有新架构中已无必要，应直接删除而不是继续挂着。

| 级别 | 项目 | 说明 |
|---|---|---|
| 🟡 | **应用级命令快捷键** | `Command` 已存在，但还没有“焦点 → 窗口 → 应用”的统一按键分发与集中注册；需与现有 `AddKeyHandler`、HotKeyBox 协调，保持指令式显式绑定。 |
| 🟡 | **Settings / LayoutStore** | 可选的持久化助手：窗口位置尺寸、SplitView 比例、列宽/列可见性、页面选中项与应用设置。必须由调用方显式选择存储路径/格式，不自动隐式绑定。 |
| 🟢 | **统一动画助手** | 评估以 RAII/回调式助手统一时长驱动动画；不能每帧写用户尺寸属性，不能破坏当前各控件既有手势与线性/缓动契约。 |
| 🟢 | **数据视图空状态任意元素** | 数据视图目前有 `SetEmptyText`；可选增加 `SetEmptyContent(shared_ptr<UIElement>)`，仍保持控件拥有子元素生命周期与缓存规则。 |
| 🟡 | **项目模板工程** | 基于现有 v2.2 CMake/MSBuild 双构建图提供最小指令式应用模板（header-only 与可选 modules 两种），不复制或替代现有发布脚本。 |

## 性能、并发与长尾

| 级别 | 项目 | 说明 |
|---|---|---|
| 🟢 | **缓存像素预算 / LRU** | 提供可选缓存预算与淘汰策略；Card 默认缓存必须保持关闭，不自动替用户降低阴影质量。 |
| 🟡 | **TreeView / TableView 视口虚拟化** | ListView 已按视口处理；评估 Tree/Table 大数据量是否也要虚拟化，注意展开动画、按钮模式、指示器与自定义富内容。 |
| 🟢 | **TreeView 增量索引** | 评估 `id→node` 映射与可见列表增量更新；不得破坏拖拽/排序/勾选级联。 |
| 🟢 | **安全拖拽影像** | `IDragSourceHelper::InitializeFromWindow` 已因 Shell 内部 `GlobalFree` 崩溃而彻底移除，禁止重新引入。若未来确需拖拽缩略图，用独立安全实现并做完整页堆回归。 |
| 🟢 | **TextBox Undo 合并与上限** | 评估合并连续小编辑并设置合理上限，不能破坏选区、IME、拖动出和撤销语义。 |
| 🟢 | **图标字形 / HICON 生命周期** | 核对高 DPI 图标缓存失效、`SetAppIcon/RegisterApp` 传入 HICON 的所有权与释放约定，并写进 API。 |
| 🟢 | **文件对话框本地化** | `FileDialog` 的“所有文件”等显示文本应允许调用方注入或跟随语言，不在核心硬编码单一语言。 |

## 待用户产品决策

| 级别 | 项目 | 说明 |
|---|---|---|
| 🟡 | `StatusBar::AddPanel` 点击回调 | 当前面板可显示但若仍需可点击动作，应提供显式 `onClick`/命令绑定，不能偷偷做成按钮外观。 |
| 🟢 | DSL 与类同名工厂的显式别名 | 是否继续保留必须限定命名空间的少数短工厂，或提供统一别名，待用户决定。 |
| 🟢 | 图表长尾几何 | PieChart 命中角归一化、百分比堆叠零和/NaN、饼图与 ChartBase 缩放区间等旧审计项，只有在当前代码复现后才保留；复现后按根因单独修。 |

---

## 维护备注

- 已删除 v2.0 时代大量过时条目：已被 StyleProvider 取代的主题令牌工作、已完成的 Date/Time/Skeleton/Flyout/数据层、已删除的私有组合控件、已由现代码修复的 Tree/List RenderGuard、滚动条除零、StatusBar/DPI 信号、ConnectWeak 等。
- 明确拒绝的设计（声明式 UI、ViewModel/绑定、Card 默认缓存、自动降低阴影质量、重新引入 `InitializeFromWindow`、把 FileExplorer 塞入主库等）不进入待办，统一由 `AGENTS.md` 约束。
