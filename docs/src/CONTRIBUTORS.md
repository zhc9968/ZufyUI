# 第三方贡献

> 本大类真诚记录 **whrct22（gitee）** 维护的 ZufyUI 社区分支为本项目提供的规划、API 思路、交互设计和工程经验。
> 社区仓库：<https://gitee.com/whrct22/ZufyUI>。这里写清“参考了什么、怎样落地、做了哪些改进、哪些没有吸收”，不是笼统致谢。

###chapter: 贡献概览与审计基线

> **参考项目**：**whrct22（gitee）** 维护的 ZufyUI 社区分支，采用 MIT 许可。
> **上游关系**：社区分支基于官方主线发展；双方共同祖先是官方 v1.29.1（`d41ed868`）。
> **差异报告基线**：2026-12-18 审计时，官方为 v2.0.1（`127e8a90`），社区为自报 2.115.8（`a014ac39`）；社区相对共同祖先累计约 628 个提交。

原作者最值得感谢的不是单独某个控件，而是持续把大量桌面 UI 场景拆成可讨论的 API 形状和边界案例：弹层、输入路由、数据分页、表单校验、复杂控件、绘制表面、矢量资源以及 Win7 降级路线。官方版从中选取适合“纯指令式、单一样式 Provider、稳定兼容入口与清晰模块分层”主线的部分，再重新审核和实现。

###chapter: 早期贡献：窗口弹窗行为（v1.27.3）

**原作者提供的思路**：窗口不能只有 `Create/Show`。弹窗还需要 placement、移动边界、owner 跟随、关闭原因、可拦截关闭、标题栏按钮状态同步，以及首帧稳定显示。

**官方版实际吸收**：`Placement`、`MoveBounds`、`CloseReason`、`CloseRequested` / `CloseAccepted`、owner 移动边界、`DefaultTitleBar` 最大化/关闭联动和弹窗首帧 `RenderNowSync`。这些行为参考社区早期提交 `33c9d7e` 后手工适配，不是覆盖社区窗口类。

**官方版的后续改进**：在真实崩溃中继续补强了窗口消息栈保活（`enable_shared_from_this` + `WndProc` 局部 `shared_ptr`）、窗口在 `Closed` 回调前退出全局登记表，以及 `RunModal` 进入模态循环前释放父窗口鼠标捕获。这样社区思路进入官方版后，更适合复杂的 Shell 模态框和同步析构场景。

###chapter: 八层吸收计划：原作者提供的结构思路

**原作者提供的思路**：不要只按“再加几个控件”思考，而要把现代桌面 UI 拆成资源/绘制、输入命中、弹层、数据、表单、专业控件、绘制表面与矢量资源等层，并明确每层提供什么。

**官方版怎样采用**：官方保留纯 C++ 指令式风格，把社区八层计划改成官方合并清单：三阶段 `PaintOverride` 与画笔/位图、Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、通用/表单控件、专业控件、DrawSurface、VectorGeometry/SystemTray。

**关键取舍**：社区计划里的规划方法被吸收，但社区整个代码架构没有整包搬入。每一项都要重新回答：是否符合官方指令式 API、是否复用现有 `StyleProvider`、是否保持默认 Fluent 外观、是否引入隐式绑定或声明式语义。

###chapter: 模块化工程方向（v2.2.0）

**社区提供的思路**：大型 UI 库应把实现按职责拆入模块目录，提供清晰的编译边界和可选的新标准构建路线，避免每次修改都让所有使用方重编译整个单体头。

**官方版怎样采用**：v2.2.0 以官方聚合头为唯一源码基线，拆成 43 个职责模块头 + `WindowAccessibility.inl`，按六层单向依赖归位，并提供 CMake `ZufyUI::*` 目标、5-TU 链接验收和可选的四个 C++20 named modules。旧聚合头仍原样可用，默认继续 header-only。

**没有照搬的部分**：社区模块里的声明式 UI、StyleManager、ViewModel 与其它私有组合控件均不进入主库；官方版也没有整段复制社区实现，而是重新梳理 Core 的 UIA/调试归属、最小包含、模块缓存和 Windows SDK header-unit 兼容桥。感谢社区在模块化工程方向上的启发。

###chapter: Flyout / RichToolTip：思路与生命周期改进

**社区提供的思路**：弹层应有独立的触发器、自动翻转、嵌套层级、外部点击关闭、Esc 逐层关闭、焦点恢复、Pin 与拖动，而不是每个控件各写一套顶层窗口。

**官方版落地**：实现手动 `Flyout`、`Hover/Click/RightClick/Manual`、四向 placement、边缘翻转、嵌套、Pin、拖动、焦点恢复，以及被动点击透明的 `RichToolTip`。表面按主题 `Backdrop` 绘制，不使用 JSON 或声明式节点描述弹层内容。

**官方版改进**：PathPicker 的交互 Flyout 明确关闭淡入，避免第二次打开停在 65% 半透明；时钟在首显前连接；空白区域拖动改由 `WM_MOUSEMOVE` 直接驱动。针对“按钮打开 Shell 模态框，嵌套消息循环释放旧 Flyout，返回后旧 `OnMouseUp` 访问悬空 `this`”的崩溃，加入了窗口消息栈保活和登记表提前注销。

###chapter: HitShape / InputLayers：更准确的输入模型

**社区提供的思路**：控件命中不应只有矩形。透明像素、圆角、椭圆、多边形以及叠加层都需要参与输入路由；模态层、观察层和穿透层不能由调用方临时猜。

**官方版落地**：`HitShape` 支持圆角、椭圆、多边形、Direct2D 几何与 alpha 蒙版；`InputLayers` 在 UI 线程管理 `Modal/NonModal/PassThrough/Observe/Custom` 等策略，并接入 `DrawSurface` 的 Hover/Down/Up/Cancel。

**官方版改进**：强调绘制与命中共享同一局部 DIP 几何和裁剪边界；模态层在区域外仍返回 blocked；不可见、禁用、退场页面不参与命中。这样不是只增加“形状类”，而是把绘制、裁剪、路由和生命周期统一到同一契约。

###chapter: DataGrid / ViewDataSource：数据层吸收

**社区提供的思路**：表格应支持同步/异步取数、行页、排序筛选、可写单元格、编辑历史和导出，而且这些策略不应焊进某个具体控件。

**官方版落地**：保留纯 C++ `ViewDataSource` / `DataGrid`，支持同步行、异步页、来源列顺序、排序筛选、编辑历史、CSV 导入导出和 Flyout 单元格编辑；ListView/TableView/TreeView 通过显式 provider 或绑定方法接入数据。

**改进与边界**：官方只吸收“数据源接口 + 显式指令式控制”，没有吸收社区 ViewModel、属性绑定或声明式行定义。异步批次必须用 revision/生命周期防止旧请求覆盖新数据；数据变更仍由调用方通过 `RenderGuard` 等现有规则串行化。

###chapter: 主题思路：从 StyleManager 到官方 StyleProvider

**社区提供的思路**：主题不应只是一组颜色常量；它需要资源、规则、模板、视觉状态、scope 和状态映射，才能让应用定义自己的视觉语言。

**官方版没有照搬**：官方 v2 主线已经有独一无二的三层 `StyleProvider`：资源、模板、状态，支持应用/窗口/元素/part 级联。社区 `StyleManager` 是另一套并行的规则和作用域模型，合入会造成两套主题系统冲突，因此没有采用。

**官方版吸收后做了什么**：从社区得到“所有可视图层都应可替换”的启发，给现有 Provider 增加径向渐变、位图、自定义 Brush、模板 measure/arrange/paint 回调、Background/Content/Overlay 三阶段 `PaintOverride`、值来源追踪和更严格的缓存键。核心绘制、动画、命中、滚动和裁剪仍由控件负责，Provider 只改视觉值。

###chapter: 通用与表单控件：按场景吸收、按美观重做

**社区提供的思路**：现代应用需要 InfoBar/Notification、日期时间、颜色、快捷键、搜索、标签、分页、评分、骨架、步骤、NavigationView、FormField 等常用件，而不是每个应用重复搭建。

**官方版落地范围**：信息提示、日期时间/日历/范围、颜色面板、快捷键、搜索/自动补全、标签/徽章、通知、分页、评分、骨架、步骤、导航、空状态、Toast/TeachingTip、FormField、SystemTray 等；同时保留官方控件命名、信号风格和主题 Provider。

**官方版改进**：Notification 关闭叉改为无常态背景、悬停向提示色加深、按下立即关闭；NavigationView 改用单列圆角按钮 TreeView；表单网格服从有限父宽，Date/Color/Tag/Search 不把页面横向撑爆。社区提供的是控件清单和场景，官方在此基础上重做了视觉细节与 Fluent 默认体验。

###chapter: PathPicker / FileDropZone：真实 Shell 与具体校验

**社区提供的思路**：路径和文件输入不是单一文本框；需要文件、目录、另存、过滤器、多选、拖入、错误态和业务校验。

**官方版落地**：`PathPicker` 使用真实 `FileDialog` Shell API，右侧按钮打开系统选择器；支持拖入、取消/应用和常驻拖放 Flyout。`FileDropZone` 把文件扩展名、数量上限、文件/文件夹类型策略交还调用方。

**官方版改进**：社区式“通用路径输入”被细化为结构化 `ValidationError`：空值、非法字符、不存在、类型不匹配、IO 错误分别显示具体文案；新增 `SetAllowEmpty` 让特殊业务可以接受空路径。Shell owner 必须是主窗口，打开前隐藏置顶 Flyout，之后恢复；取消/应用直接关闭 Flyout 并调用 `ShowActivate(Window::ActivateMode::All)` 找回主窗口。

###chapter: Breadcrumb：借助地址栏思路做通用路径语言

**原作者提供的思路**：地址栏应支持路径段、分隔符、长路径省略、溢出菜单和空白点击编辑；编辑不应强制用户先猜“编辑按钮”在哪。

**官方版怎样改造**：在参考社区 Breadcrumb 方向的同时，官方版进一步按 ZExplorer 地址栏形态重做，并把文件系统完全抽象掉：`SetPathCodec` 注入“路径文本 ↔ 逻辑段”的解析/格式化，`SetPathValidator` 注入任意业务校验。

**官方版改进**：点击路径段只导航，点击右侧空白区才进入编辑；首次编辑直接显示完整路径，修复只出现一个字母的问题；前导图标/文字可替换，错误态开放查询，任意 `::` 等非文件系统路径也能使用。它借鉴社区“通用地址栏”的意图，但最终 API 和交互是官方版独立设计。

###chapter: DatePicker / TimePicker：从基础控件到完整交互

**社区提供的思路**：日期和时间需要独立的年/月/日及时分秒编辑、范围限制、精度和无障碍显示，不能只靠文本框拼字符串。

**官方版落地**：DatePicker 提供 6×7 日期、4×3 月份、12 年分页和数字年份输入页；TimePicker 提供大号预览、等宽时分秒输入和“现在/取消/应用”操作行。

**官方版改进**：增加 Year/Month/Day 精度，时间增加 Hour/Minute/Second 精度与完整上下限；越界项留空、翻页禁用、非法提交拒绝；三层切换加入裁剪、缩放、左右滑动和退场层禁命中。后续修复了年份快照 `childrenView_` 未同步导致首帧状态错误的问题，并用确定性动画时钟完善回归。

###chapter: DrawSurface / VectorGeometry：自绘与矢量资源

**社区提供的思路**：自绘界面不应要求每个应用重复处理背景、内容、叠加层、状态切换和命中；矢量能力也不应等于声明式 UI。

**官方版落地**：`DrawSurface` 提供纯 C++ 多图层、五种 `VisualState`、状态直接混合、矩形/圆角/椭圆/线/折线/多边形/路径/文本/图片/自定义图层，并与 `InputLayers` 共用命中几何。`VectorGeometry` 提供 SVG path data 解析、归一化路径、布尔组合和长度查询。

**改进与边界**：官方版没有带入社区完整的动画时间线、设计器、SVG 热编译或声明式节点树；只吸收“可组合绘制表面 + 矢量资源”的纯指令式核心，并保持 Provider 不修改裁剪、命中与状态插值逻辑。

###chapter: 专业控件：保留通用能力，移除私有组合

**社区提供的思路**：桌面应用需要日志、代码、终端、Hex、JSON、Markdown、图像查看、停靠、Ribbon、节点图和 WebView 宿主等专业件；接口应尽量独立于具体应用。

**官方版保留**：`LogViewer`、`CodeEditor`、`TerminalView`、`HexView`、`JsonViewer`、Markdown/Editor、`ImageViewer`、`DockingManager`、`RibbonBar`、`DiagramCanvas` 和 WebView2 宿主适配。

**官方版删减/延后**：PropertyGrid、VirtualTreeGrid、Timeline、DiffViewer、CommandPalette、CommandBar 属于社区私有或高度组合策略，官方主线不提供；FileExplorer 改为 ZExplorer 风格独立扩展待办。官方还给 Markdown 行内代码、DiagramCanvas 文本边距/对齐、CodeEditor 当前行和选区颜色做了独立修正。

###chapter: 声明式伴随层与工具（v2.6.0）

感谢 **whrct22（gitee）** 维护的 [ZufyUI 社区分支](https://gitee.com/whrct22/ZufyUI)（MIT）。此次参考提交为 `21dfaf833366f95c8a86f5a3da127eeb2be49b2e`。上文记录各历史版本当时的取舍。

v2.6.0 移植并手工适配了 `zufyui.ui.v1`、模块与令牌、响应式布局、ViewModel 绑定、命令和热重载。设计器的编辑预览、MCP 检查流程和设置存储的备份迁移设计也参考了社区工作。官方版通过可选头文件和独立工具提供这些功能，没有整包引入社区工程。使用命令式核心的应用仍可只包含控件头文件。

###chapter: 核心与工具的边界

- **Win7/Win8/Win11 多渲染后端回退**：本轮明确暂缓；不把普通 Direct2D、软件 DC、GDI/DIB 三条路线混入当前现代合成主线。
- **社区 `StyleManager` / Design scope**：官方保留唯一三层 `StyleProvider`，不并行维护两套样式系统。
- **完整 IDE/MCP/代码生成工具链**：不作为运行库 API 合入。

###chapter: 质量改进与双向回馈

官方版不是单向获取。吸收过程中也审计了社区实现，并把确认的问题记入 `docs/community-feedback.md`，便于后续向社区提交 issue。

**已确认的回馈项**：社区 `IDataObject::SetData` 在“不支持的格式”或 `tymed` 不匹配等错误分支未在 `fRelease=TRUE` 时释放 `STGMEDIUM`，违反 Windows COM 所有权契约并可能泄漏 HGLOBAL。官方移植版本统一走释放收尾，在支持格式、存储介质不匹配、句柄无效和锁失败路径都正确释放。

**v2.1.1 双向修复落地**：官方提交问题后，社区分支在 commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd` 修复了该边界；官方版在 v2.1.1 对照该修复，将实现整理为函数作用域 RAII，并新增空 `FORMATETC`、`tymed` 不匹配、缓冲区不足、`fRelease=FALSE` 与成功路径的独立断言。感谢 **whrct22（gitee）** 快速修复并持续回馈社区（<https://gitee.com/whrct22/ZufyUI>，MIT）。

**官方版对吸收代码的进一步加固**：窗口消息栈保活修复嵌套模态循环 UAF；Window 析构/销毁回调前先退出登记表；Flyout 时钟提前连接，PathPicker Flyout 无淡入并直接驱动拖动；DatePicker 快照立即刷新；所有核心路径新增真实回归断言，而不是只验证“能编译”。

###chapter: 来源、许可证与致谢

> **参考项目**：whrct22（gitee）维护的 ZufyUI 社区分支：<https://gitee.com/whrct22/ZufyUI>。
>
> **许可证**：MIT。社区分支沿用上游 MIT 许可（`Copyright (c) 2026 zhc9968`）；本项目保留该许可，并在 `LICENSE`、`THIRD_PARTY_NOTICES.md` 记录来源。
>
> **早期 commit**：v1.27.3 弹窗行为对应的历史提交为 `33c9d7e8c1608f850b6bb31da1692084a71a5721`；v2.1.0 的社区能力同步参考审查时的社区主线，不是单一提交的整包代码。
>
> **致谢**：感谢 **whrct22（gitee）** 长期维护社区分支、梳理大量桌面 UI 场景并公开分享思路。官方版会继续保留署名；如发现本说明与事实不符，请以 `THIRD_PARTY_NOTICES.md` 和社区仓库历史为准。
