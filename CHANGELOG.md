# 更新日志（CHANGELOG）

> 完整历史与逐项说明。README 只保留简略版本历史。

> 当前版本：**2.6.0**（以 `src/include/ZufyUI/core/Foundation.h` 的 `ZufyUI_VERSION_STRING` 为准；本日志与 API 文档顶部版本号均以该宏为单一来源）。

### 2027-01-02 — 声明式伴随层、官方声明式工具与工程链扩展（v2.6.0）
- **声明式伴随层正式落地**：新增可选、纯头文件、C++20 的 `ZufyUIDeclarative.h`（命名空间 `ZufyUI::decl`），包含类型化 `Node` / `Value` / `Props` / `Var` / `Derived` / `mount` / 校验与确定性导出，以及直接加载 `zufyui.ui.v1` 的 `Runtime`。声明层不进入 `ZufyUI.h`、`Window`、`UIElement`、样式 Provider、测量、布局、绘制或命中路径；节点只通过公开 setter、子节点 API 与信号降为官方控件。
- **公开组件注册与 JSON 运行时**：`ComponentRegistry` 统一登记 86 个官方内置组件与第三方组件；`RegisterComponent<T>()` 支持属性适配器、事件、子节点策略、复合水合、挂载/卸载生命周期与 RAII 作用域覆盖。Runtime 支持键控复用、`ViewModel` 单/双向绑定、命令与结构化 `EventContext`、覆盖布局/输入/数据/图表/日期/窗口等公开属性面、Responsive 断点/flex/grid/锚点/相对定位、模块 `include`、组件模板、令牌主题与外部文件。
- **热重载、Watch 所有权与失败回滚**：`Watch` 覆盖入口、include/component、tokens/materials、图片与缺失覆盖探针，采用稳定快照确认、时间戳/大小快速路径、周期内容复核与资源版本；内置控件先做脱离窗口的影子验证，第三方 setter/reset/attach 在提交阶段失败时回滚到最近成功文档并恢复绑定。窗口块按字段差异重载，资产变化刷新复用的 `Label` / `ImageViewer`，`Load` 或跨入口 `LoadFile` 会释放旧 Watch；Tab/Nav 结构编辑保留无显式覆盖时的选择，迟到注册命令会刷新 `D_UNBOUND_COMMAND`。
- **JSON 查找器、文件/内存混合来源与同步懒加载**：新增可单独包含的 `ZufyUIResources.h` / `ResourceManager`，统一目录根、搜索路径、`@alias` 挂载、嵌入表、内存 `PutText/PutBytes/MountMemory`、`SetFileResolver` 与 `OnResourceMissing` 回调；全局及按名称/`**` 的 `FileOnly / EmbeddedOnly / FileFirst / EmbeddedFirst / MountOrder` 策略控制覆盖优先级，并提供版本、缓存预算、命中/读取/失败统计、预加载与回收。`Runtime::Resources()` / `SetResources()` 用于多文档共享来源，`ResourceDigests()` 暴露已提交依赖摘要。`LazyPages` 为每个路由创建独立 Runtime、ID 与 ViewModel，支持同步 `Navigate`、最近使用缓存上限、`Cache / ReleaseOnLeave` 与活动页 Watch；打包、落盘、DLL 分发与自定义异步加载页不在 UI 库内。
- **SettingsStore**：新增 header-only、核心无关的 `ZufyUISettings.h` / `Services/SettingsStore.h`。提供严格类型化标量、确定性 UTF-8 JSON、可注入 `SettingsBackend`、`MemorySettingsBackend` 与原子 `FileSettingsBackend`、主/备轮换、损坏隔离与 `.bak` 回退、schema 迁移回滚及不触碰窗口/主题的普通数据布局快照；失败加载不修改内存或 revision。
- **声明式组件展厅升级为默认单文件 Demo**：`src/ZufyUIDeclarativeDemo/ZufyUIDeclarativeDemo.vcxproj` 成为解决方案第一项，默认输出 `build/demo/<平台>/<配置>/ZufyUI.exe`。Release 链接静态 CRT，`Gallery.rc` / `GalleryFiles.inc` 以 RCDATA 内嵌 32 个 JSON、2 张 PNG 和按目标架构选择的 `WebView2Loader.dll`；默认无参启动直接从内嵌资源加载，不写盘释放页面资源，不自动探测源码路径，也不启用文件 Watch。只有显式传入入口文件路径时才按文件来源读取并以 `Watch` 热重载。入口与 30 个页面含侧栏搜索/分组导航、页面转场、自定义标题栏、主题 Provider、官方 FileDialog / 拖放 / Flyout / 日期时间 / 图表 / 数据视图 / 原生 HWND 与 WebView2；首次进入“原生窗口”页才创建 WebView2 宿主，按架构将内嵌 Loader 写入本用户 `LocalAppData` 下的 GUID 独占子目录，逐字节校验后加载，正常退出时尝试清理，WebView2 Runtime 仍须系统安装。其余宿主能力、WARP/GPU 重启切换与跨进程 `--outproc` HwndView 保持可用；宿主边界与 30 页结构均有文档说明。`tools/build.ps1` 默认构建主展厅、Debugger、Designer 与测试，`-SkipDeclarativeDemo` 可跳过主展厅；无窗口校验使用 `ZufyUI.exe --validate --report <绝对路径>`。
- **命令式 Demo 归档与发布布局**：原 `src/ZufyUI.vcxproj` / `src/demo/` 作为归档保留，只有 `tools/build.ps1 -IncludeImperativeDemo` 才额外生成 `build/demo/<平台>/<配置>/archive/ZufyUIImperativeDemo.exe` 与同目录 `WebView2Loader.dll`；`build/declarative-demo/` 仅兼容历史本地产物。发布直接附单文件主展厅 `ZufyUI.exe` 与 SHA256，另附工具合集 ZIP 与 SHA256：ZIP 根目录包含同一单文件 `ZufyUI.exe`（无外置 `ui/`，主展厅无需外置 Loader）、`ZufyUIDebugger.exe`、`ZufyUIDesigner.exe`、兼容用 `ZufyUIImperativeDemo.exe` 及其 `WebView2Loader.dll` 等原有文件，不再把旧命令式程序作为默认 `ZufyUI.exe`。`tools/build.ps1` 只按调用者显式指定的 `-KillProcesses` 停止进程。单文件内嵌与按需 Loader 是 Demo 私有示例，没有通用打包器或 DLL 分发接口进入 UI 核心。
- **官方设计器重建**：新增 `src/ZufyUIDesigner/`（`build/designer/x64/Release/ZufyUIDesigner.exe`），以完整 `zufyui.ui.v1` JSON 为唯一文档模型，组件库直接消费运行时清单，支持层级/属性/原始 JSON 检查、类型化约束、合并撤销、原子保存、外部 Hot reload 与 Runtime C++ 导出。预览由 `Runtime(window, LayoutHost&)` 直接挂入主窗 `PreviewDock`，在 390×720 / 720×700 / 960×680 视口真实响应式重排，不创建嵌套预览 Window 或第二张 DirectComposition 表面。
- **调试器只读检查**：`Window::QueryInspection` 新增按目标窗口返回的只读命令 24–29；官方调试器增加总览、最后帧损伤/PaintPlan、缓存、主题、Overlay/Tooltip/Focus 与进程窗口清单页面，并扩展快照格式、回复魔数/长度校验、超时与错误区分、排除自身进程；持久化/视觉项不可用或规范不允许时仍由 Runtime 诊断明确降级或拒绝。
- **MCP 实验服务**：新增 `src/ai/mcp/` 标准库 Python 本地 stdio JSON-RPC 2.0 实验服务，默认只读，支持调试器快照/工作区输入、可信进程快照桥接，以及设计稿读取、校验、SVG 预览、JSON/C++ 导出、候选预检、显式确认提交与按收据撤销；不联网、不自动发现进程、不是 C++ 主库依赖。
- **数据与表单修正**：`TableView`、仅继承 `TableView` 的 `DataGrid` 与独立的 `TreeView` 统一 `SetStretchLastColumn / GetStretchLastColumn`；补宽只影响显示宽度与命中，`GetColumnWidth` 保留配置/自动测量值，滚动范围按未拉伸宽度计算，隐藏末列自动改由前一个可见列吸收剩余宽度，列拖拽边界只遍历可见列。同步修复 Provider 内容释放/父级回收、富单元格替换、纯文本覆盖、文本色缓存、行高/列宽有效宽度与隐藏表头滚动几何；`SearchBox` 在有限宽度下压缩输入区以保持提交/清除按钮在 bounds 内，并补充 `SetPlaceholder / GetPlaceholder`。
- **ZufyApp 独立路线**：应用框架 [ZufyApp](https://github.com/zhc9968/ZufyApp) 是独立规划仓库，负责建立工程到发布应用的流程、通用资源/虚拟文件系统、打包器、外部文件落盘、DLL 管理及自定义异步加载；这些职责不进入 ZufyUI 的 UI 核心或声明式层。ZufyUI 保留 JSON、页面图片、可选文件/内存同步读取、查找回调与 `LazyPages`，只取头文件或只使用伴随层的用户不受影响；详见 `app_todo.md`。
- **社区参考与致谢**：感谢 **whrct22（gitee）** 维护的 [ZufyUI 社区分支](https://gitee.com/whrct22/ZufyUI)（MIT，本次对照提交 `21dfaf833366f95c8a86f5a3da127eeb2be49b2e`）。官方版参考并手工适配了社区 `zufyui.ui.v1` 文档与模块、响应式布局、ViewModel 绑定、命令与热重载，以及设计器编辑预览、检查工具、MCP 工作流和 Settings 可注入后端/备份迁移/布局快照的设计；适配范围限于可选伴随层与独立工具，未整包引入社区工程，控件实例、布局挂载、绘制与事件始终使用官方 C++ API。
- **发布验证**　x64 / x86 × Release / Debug 四个配置各执行 17 个模块，合计 94,160 项通过，零失败。每个配置包含 144 项资源检查。四个 CMake 示例、多文件链接、命名模块和 30 项 MCP 测试通过。展厅验证覆盖文件模式，单文件版逐字节核对了 39 项内嵌资源。

### 2027-01-01 — 多脏矩形局部呈现落地与透明容器 hover 整窗回归修复（v2.5.1）
- **多脏矩形真正进入呈现路径**：`PresentDamagePolicy::maxDirtyRects` 默认提升为 `4` 并实际生效。PaintPlan diff、`RequestRepaint(Rect)`、`RequestPresentDamage(Rect)`、焦点、Tooltip 与 `DrawOverlay` 的多范围声明保留为独立候选；候选转物理像素并外扩 1px 抗锯齿保护，重叠范围合并，超限时按包含后续相交吸收的最终增面积合并，最多 64 个候选执行详细搜索，更大集合保守折叠为包围矩形。
- **一次遮罩重放与一次多 RECT Present**：单矩形继续使用轴裁剪；多矩形逐块恢复背景后，用单个 `WINDING` 路径几何遮罩重放完整场景一次，`RenderContent()` 与 `DrawOverlay()` 仍每帧各调用一次，再由一次 `Present1` 提交全部物理 RECT。`fullRepaintAreaRatio` 改按最终规划矩形（包含必要过绘）的总面积判断，紫色叠层也分别标记真实矩形。
- **呈现事务和缓存正确性收紧**：同帧已挂起的整元素重绘不再被后来的局部 hint 缩小；无界 Overlay 退订或变为有界时先整窗清除未知旧像素；主帧绘制前恢复 `Identity / DIPS / SOURCE_OVER`；缓存重建前失效，`EndDraw` 失败时退回直接绘制；交换链创建、Resize、Present 失败和设备重建后重新建立完整帧基线，Resize 失败可在安全时机重试且新后缓冲必须匹配客户区物理尺寸。`framesFull / framesPartialAccepted / dirtyRectsSubmitted / pixelsDeclaredDirty / pixelsComposed` 只在成功呈现后累计。
- **透明容器 hover 不再放大为整窗**：`Label`、`Layout`、`LayoutHost`、`PageHost` 与 `ScrollViewer` 默认没有根级 hover 外观，新增 `HoverPaintRequiresProvider()` 让基类只在显式窗口/应用 `StyleProvider` 可能定制根 hover 时重绘。修复窗口属性页中指针进入导航栏与内容之间空白视口、触发约 60% 面积回退的问题；`Button`、`Card`、`ScrollBar`、`Slider` 等真实 hover 状态机保持原路径，并删除 `ScrollViewer` 向内容根伪造的 `OnMouseLeave` 和重复 `OnMouseMove` 转发。
- **发布验证**：最终 `Release | x64` 重新构建 Demo、`ZufyUIDebugger` 并通过 10 个模块 **17,685 项 / 0 失败**；`Release/Debug × x64/x86` 四配置均为 **17,685 项 / 0 失败**，合计 **70,740 项**（扩展矩阵用于覆盖 Direct2D 几何遮罩、DXGI 多 RECT Present、交换链 Resize 与 hover 消息路由）。CMake Core/Data/All smoke、5-TU multi-TU 与 x64 Release C++20 named modules 全部通过。Demo `ZufyUI.exe` **4,091.0 KiB（4,189,184 bytes）**；默认首页 20 次采样 Working Set **147.76–152.43 MB**、均值 **151.73 MB**，Private Bytes 均值 **178.70 MB**。编译基准：热测试缓存准备 **671 ms**、PCH 单模块 **11.550 s**、干净 Core **13.502 s**、聚合 Widgets **19.191 s**（Core 聚焦包含耗时降低 **29.6%**）。文档站 **328 个 HTML 页面**、0 个内部链接缺失。

### 2027-01-01 — 范围式 Overlay、精确 DamagePlan 与全库局部呈现收尾（v2.5.0）
- **范围式全局 Overlay API**：`UIZSignals::DrawOverlay` 改为 `OverlaySignal`，范围回调收到 `OverlayDrawScope`，通过 `DeclareDamage / DeclareNoDamage / DeclareFullWindow` 声明覆盖区域；窗口先以 `rt == nullptr` 做 DamagePlan 预检，再正式绘制。旧两参数订阅、遗漏声明和范围不足仍保守回退整窗；`ConnectionOwner::Connect`、自由 `Connect` 与 `ConnectWeak` 均可连接新信号。
- **DropDown / Tooltip 不再封锁局部呈现**：内置 ComboBox 下拉面板及阴影接入同一个 Overlay 范围接口；Tooltip 复用同一套圆角几何计算，把旧范围 ∪ 新范围纳入 DamagePlan。已经通过范围证明安全的 `PartialWhenSafe` 与 `SkipUnchanged` 不再因为“存在 Overlay / Tooltip”而整窗。
- **复合控件与动画末帧精确化**：新增公开 `UIElement::RequestRepaint(Rect)`；ListView/TableView/TreeView、TabView、SplitView、MenuBar、SettingsList 与 ScrollBar 的行、单元格、页签、分隔条、滚动条变化只提交对应局部范围，相关容器根不再把内部条目悬停伪装成整控件 `Hover`。活跃动画集合只登记最末端实际活动元素，不再把根容器带进最终补绘集合。
- **主题切换单事务**：主题应用现在只产生一次必要的整窗提交；主题套用期间逐元素 setter 不再排队后续整窗。桌面背景、文字、缓存和 Provider 全部重套完成后，下一帧即恢复局部呈现。
- **状态栏透明度真正进入绘制路径**：修复 v2.4.2 文档已说明但 `StatusBar::Draw()` 漏乘透明度的问题；背景现在实际使用 `Fluent background × Opacity × SurfaceOpacity`。新增离屏 WIC 像素回归，默认 0.40 时要求 Alpha 约 102，既非不透明 255 也非全透明 0。
- **数据控件本地化补齐**：ListView 编辑标题改为 `Edit item / 编辑条目`，TreeView 默认首列跟随 `DataEditController::SetLanguage()` 切换，DataGrid 的数据源/列/校验/只读/提交错误与异步加载兜底错误也使用同一语言状态。
- **README 首屏调整**：品牌名 `ZufyUI` 放大并成为主视觉；删除旧副标题，把“把别人不敢想的，做成几个头文件。”移到原副标题位置，中文与英文 README 同步。
- **发布验证**：`Release/Debug × x64/x86` 四配置均重新构建 Demo、ZufyUIDebugger 并通过 10 个模块每配置 **17,606 项 / 0 失败**（四配置合计 **70,424 项**）；`--verify-lazy-pages` 30/30 页通过，`--resource-audit` 完成 30 页采样。CMake Core/Data/All smoke、5-TU multi-TU 与 x64 Release C++20 named modules 全部通过。Demo `ZufyUI.exe` **4,074.5 KiB（4,172,288 bytes）**；默认首页 20 次采样 Working Set 151.64–156.32 MB、均值 154.67 MB，Private Bytes 均值 178.44 MB。编译基准：热缓存准备 613 ms、PCH 单模块 12.339 s、干净 Core 12.433 s、聚合 Widgets 18.189 s（Core 聚焦包含耗时降低 31.6%）。文档站 328 个 HTML 页面、0 个内部链接缺失。

### 2027-01-01 — 局部呈现收尾、状态栏材质与编辑本地化（v2.4.2）
- **Present 策略真正生效**：应用默认的 `PartialWhenSafe / SkipUnchanged` 在没有窗口 override 时会直接进入实际渲染路径；`fullRepaintAreaRatio` 按合并后的物理脏区面积决定是否回退整窗，新增 `fallbackAreaRatio` 统计。`maxDirtyRects` 仍明确保留为后续多矩形规划。
- **失败恢复契约收紧**：`EnsureSwapBackBuffer`、`EndDraw`、`Present1` 共用失败分类并保留“下一次成功提交前必须整窗”的持久恢复需求；覆盖 `DXGI_ERROR_WAS_STILL_DRAWING`、遮挡、设备移除/重置、`D2DERR_RECREATE_TARGET` 和普通 Present 失败。
- **PaintPlan 边界补齐**：`bleed + shadow extent` 不再取决于是否启用离屏缓存；绕过基类的自定义 `RenderContent()` 自动固定整窗，保留基类并追加直接绘制时可使用新的 `RequestPresentDamage(Rect)` 报告客户区 DIP 范围，并新增 `fallbackCustomRender` 统计。
- **状态栏恢复统一表面语义**：`StatusBar` 使用 Fluent `SurfaceAlt` 背景并乘 `Opacity × SurfaceOpacity`，Acrylic / Mica 可以透出；Demo 的厂商渐变与 Gallery Provider 不再将状态栏默认写成全透明。
- **数据编辑 Flyout 本地化**：新增 `DataEditController::SetLanguage(English / Chinese)`，内置编辑器的标题、Enabled、Cancel、Apply 与默认错误文案可切换中文；Demo 中文界面已启用。
- **README 图片重制**：Theme / Data / Charts 中英文海报由用户提供的 2000×1400 原图重排；原图保存在 `docs/images/originals/`，顶部 68 px 无损裁切为 2000×1332 并保存在 `docs/images/gallery-*.png`，成品为 1920×1080 `docs/images/promo-*.png`。HWND 网页图按约定不改。
- **发布验证**：Release/Debug × x64/x86 四配置均构建 Demo 与 ZufyUIDebugger，并通过 10 个模块每配置 **17,469 项 / 0 失败**（合计 69,876 项）；`--verify-lazy-pages` 30/30 页通过。Demo `ZufyUI.exe` **4,050.0 KiB（4,147,200 bytes）**；默认首页 20 次采样 Working Set 153.2–157.9 MB、均值 157.2 MB，Private Bytes 均值 177.7 MB。编译基准：热缓存准备 638 ms、PCH 单模块 7.860 s、干净 Core 9.568 s、聚合 Widgets 13.215 s（Core 聚焦包含耗时降低 27.6%）。文档站 328 个 HTML 页面、0 个内部链接缺失。

### 2027-01-01 — 双级缓存 × 脏矩形局部呈现（v2.4.1）
- **双级缓存渲染架构**：第一级按需把静态外观缓存进逐元素离屏位图，并由软预算/离屏 LRU 管理；第二级利用交换链与 DWM 持久合成表面保留未变区域。新增完整 PaintPlan 预遍历、稳定元素 ID/generation/revision、累计矩阵/裁剪/绘制顺序元数据和 `PresentDamagePolicy / PresentDamageStats`，支持 `FullFrame / TrackOnly / SkipUnchanged / PartialWhenSafe`。
- **正确性优先的 DamagePlan**：内容、尺寸、缓存、变换、裁剪、顺序变化与增删均采用旧投影范围 ∪ 新投影范围；虚拟列表插入/删除只比较存活元素相对顺序，不再因全局索引移动把后续兄弟控件误判为脏。无法由 PaintPlan 证明的全局 Overlay、活动 Tooltip、主题重排、非阻塞 Present、窗口大小移动、设备恢复与 Present 重试仍整窗提交，`RequestFullRedraw()` 作为显式整窗逃生舱。
- **输入路径不再误触整窗**：焦点新旧目标只更新局部焦点范围；布局失效由 PaintPlan 旧/新矩形决定，而非一律整窗；等待下一次触发的活跃动画不再视为本帧视觉变化；IME 组合更新只 `RequestRepaint` 当前输入控件。`TextBox` / `TextEdit` 光标闪烁改为窗口 deadline 驱动的离散事件，不再为等待闪烁维持 60Hz 空动画循环。
- **可验证的真实脏区**：Demo“窗口属性 → 渲染与转场”新增“实验：显示真实脏区（半透明紫色）”，默认关闭，开启时只给本帧真实更新区域叠色，关闭时整窗重绘清除旧紫色。诊断文本改为不自失效页面布局的局部刷新，并显示整窗回退分项计数。
- **任务管理器旧/新实拍**：同一进度环页、1000×700@DPI 200% Acrylic 下，旧 v2.3.8 → 新 v2.4.1：DWM GPU 49.9% → **12.1%**（−75.8%）、总 GPU 58% → **17%**（−70.7%）、ZufyUI GPU 8.1% → **4.9%**（−39.5%）、DWM 内存 230.8 → **190.2 MB**（−17.6%）、ZufyUI 内存 144.1 → **135.0 MB**（−6.3%）、ZufyUI CPU 0.8% → **0.3%**。通用性能计数器此前把 DWM GPU 采成 73%→72%，与任务管理器进程列口径不一致，已撤回该错误结论。
- **发布验证**：Release/Debug × x64/x86 四配置均构建 Demo 与 ZufyUIDebugger，并通过 10 个模块每配置 **17,395 项 / 0 失败**（四配置合计 69,580 项）；`test_controls` 634 项。Demo `ZufyUI.exe` **4,049.0 KiB（4,146,176 bytes）**；默认首页 20 次采样 Working Set 155.5–161.2 MB、均值 159.5 MB，Private Bytes 均值 178.7 MB。编译基准：热缓存准备 617 ms、PCH 单模块 8.003 s、干净 Core 9.350 s、聚合 Widgets 12.963 s（Core 聚焦包含耗时降低 27.9%）。文档站 328 个 HTML 页面、0 内部链接缺失。

### 2026-12-28 — 窗口渲染缓存预算与 DWM 可见性节能（v2.3.8）
- **窗口级逐元素缓存预算**：新增 `Window::RenderCachePolicy`、`RenderCacheStats`、`Set/GetRenderCachePolicy`、`GetRenderCacheStats` 与 `TrimRenderCache()`。默认 64 MiB 软预算、1200 ms 离屏宽限；预算压力下只按最近可见时间淘汰离屏位图，当前可见工作集永不强制淘汰，滚回视口时同帧重建。Card 默认缓存关闭、阴影质量与 Provider 绘制语义保持不变。
- **可观测与可控回收**：统计实时记录缓存总字节、可见/离屏字节与条目、峰值及累计淘汰；`SetRenderCachePolicy` 会立即按新策略回收，`TrimRenderCache()` 强制释放所有当前不可见缓存并返回释放字节。缓存活跃时间保存在元素自身，不维护容易悬垂的裸指针注册表。
- **DWM cloak 节能**：`MarkRepaint`、节拍续帧与 `UpdateTimerState` 统一使用可见性判定，除最小化/隐藏外还读取 `DWMWA_CLOAKED`；虚拟桌面切换等被 DWM cloak 的窗口暂停帧时钟与动画推进，恢复可见后继续。
- **文档与验证**：中英文 API 参考新增“窗口逐元素渲染缓存预算”章节。最终 `Release | x64` 重建 Demo、ZufyUIDebugger 并通过 10 个模块 **17,316 项 / 0 失败**（`test_controls` 增至 555 项，含真实滚动后离屏缓存淘汰、可见缓存保留与字节统计断言）；`--verify-lazy-pages` 30/30 页通过。Demo `ZufyUI.exe` **4,025.5 KiB（4,122,112 bytes）**；默认 1000×700 逻辑窗口（DPI 200%，2000×1400 像素）Acrylic 下 20 次采样 Working Set 151.4–156.1 MB、均值 153.9 MB，Private Bytes 均值 177.9 MB。编译基准：热缓存 620 ms、PCH 单模块 6.840 s、干净 Core 11.284 s、聚合 Widgets 16.628 s（节省 32.1%）。文档站重建为 **326 个 HTML 页面**。

### 2026-12-28 — 数据视图自动尺寸、任意内容与异步失败态（v2.3.7）
- **ListView / TableView / TreeView 自动尺寸**：ListView 支持按源行高度覆盖、按可用宽度自动测量行高、上下界与垂直留白；TableView / TreeView 支持自动列宽、自动行高、限制、padding 与显式重算。手动列宽或行/节点高度覆盖优先于自动测量，清除覆盖后恢复自动策略。
- **稳定采样，不再随滚动漂移**：TableView / TreeView 的自动列宽改为固定采样当前视图顺序的前 N 行（默认 128，`0` 为全量），滚动不会改变采样集；宽度变化不再清空已测量的离屏行高度。修复 Demo 最后一个表格滚动时首列在 198 / 218 px 间跳动、行高回落导致可视区抖动的问题。
- **任意单元格与节点内容**：TableView 新增 `SetCellContent` / `ClearCellContent` / `SetCellContentProvider` 等 API，TreeView 新增 `SetNodeContent` / `ClearNodeContent` / `SetNodeContentProvider` 等 API，与 ListView 的任意内容模型一致；可见区域内按需绑定、交互控件消费点击、排序与重置同步生命周期，离屏 provider 缓存会裁剪并解除父级。
- **异步加载失败与重试**：三个视图的异步 provider 失败时不再只静默留空，而是保存错误信息、显示可定制的加载/失败占位、发出 `AsyncLoadFailed(std::exception_ptr)`，并提供 `IsAsyncLoading` / `HasAsyncLoadFailed` / `GetAsyncLoadError` / `RetryAsyncLoad`；TreeView 的按需子节点另有 `IsNodeLoading` / `IsNodeLoadFailed` / `RetryAsyncNodeLoad(node)`。重试只能由调用方显式发起，不会无限自动重试。
- **范围调度与缓存**：异步抓取改为缺失范围规划与顺序调度，滚动/筛选变化只请求当前需要的范围；自定义内容与异步缓存随源行移动、插入、删除、排序与重置同步失效，避免陈旧行或悬空父级。
- **Demo 与文档**：Demo 数据页整理为同一套可视化验收，可操作自动行高/列宽、稳定采样、表格/树形任意内容与异步失败重试；中英文 API 参考新增三个 v2.3.7 章节，标记推荐、警告与版本。
- **独立审核加固**：DSH 只读审查后补上自动行高滚动锚点与定位重算、结构增删/物理排序时 TableView 内容与异步缓存重映射、TreeView 减列清理陈旧节点内容、ListView 虚拟删行内容迁移与既有父级拒绝、设备资源递归释放；异步 batch 现在严格校验 `first`、行数、列数与每行列数，非法响应进入失败态而非错行或请求风暴。稀疏源键规划也修复了步长等于合并阈值时退化成巨大区间的问题。
- **验证**：默认 `Release | x64` 完整重建 Demo 与 ZufyUIDebugger，10 个测试模块 **17,304 项 / 0 失败**（Release x64 单配置，系统互操作未变不扩矩阵）；`--verify-lazy-pages` 30/30 页通过。Demo `ZufyUI.exe` **4,018.5 KiB（4,114,944 bytes）**；默认 1000×700 逻辑窗口（DPI 200%，即 2000×1400 像素）Acrylic 下 20 次采样 Working Set 151.4–156.0 MB、均值 155.8 MB，Private Bytes 均值 177.9 MB。编译基准：热缓存准备 614 ms、PCH 单模块 6.625 s、干净 Core 11.707 s、聚合 Widgets 17.028 s（节省 31.2%）。文档站重建为 **324 个 HTML 页面**。

### 2026-12-26 — README 门面、文档站与 Gallery 展示整理（v2.3.6）
- **README 与双语文档门面**：重写中英文 README 的定位、核心能力、快速开始、质量验证与已知边界；首屏采用 Fluent 蓝白 HTML 结构与三张黑白 SVG 图标，中段四张功能图分别展示 StyleProvider 多主题真实渲染、带 Flyout 的 TableView、真实 WebView2 打开 Bilibili / YouTube / Google，以及启用 Bézier 平滑、面积填充、标记与阴影的 LineChart。README 图片移除手工跳转链接，交由文档站统一图片预览处理。
- **实测数据与版本敏感清单**：新增“体积、内存与实测数据”和独立 [`docs/RELEASE_METRICS.md`](docs/RELEASE_METRICS.md) / [`docs/RELEASE_METRICS.en.md`](docs/RELEASE_METRICS.en.md)，记录 Demo `Release | x64` EXE 3,791 KiB（3,881,984 bytes）、Core / All 链接探针 36.5 / 599 KiB、Demo 平均内存约 120–160 MB（Windows 11、2000×1400、DPI 200%、Acrylic），并说明 DPI 200% 的表面与离屏缓存成本、后续继续优化。每次版本更新必须复测并同步该清单；相关规则写入 `AGENTS.md`。
- **Gallery 展示整理**：TableView 操作按钮按“选择与列 / 排序与筛选 / 规模与富内容”分组为卡片，缩短超长按钮文案；BarChart 与 LineChart 操作区按功能分组，LineChart 示例默认启用平滑、面积填充、标记与阴影。此次只调整 Demo 展示层，不修改主库公开 API、控件运行时行为或默认 Fluent Provider。
- **文档站与发布**：增加“版本敏感数据”中英文页面与工程 / 指标 / 更新日志入口卡片；重建 `docs/site/`，最终门禁覆盖 **318 个 HTML 页面、0 个失效内部链接**。本版本核心运行时未变，按用户授权不重复执行本地完整构建与弹窗自测；v2.3.5 的 Release x64 与四配置完整自测基线继续作为库层回归参考，GitHub Release 工作流仍会从本标签重新构建并打包 Demo。

### 2026-12-26 — 外部 HWND 宿主与真实 WebView2 集成（v2.3.5）
- **HWND 重父化与填充**：`HwndView::SetContentHwnd` 在 `SetParent` 前清理 `WS_POPUP / WS_CAPTION / WS_THICKFRAME` 等顶层边框样式并设置 `WS_CHILD`，随后立即把外部窗口调整到宿主当前客户区尺寸；解决外部 HWND 原先保持旧尺寸、需要等待一次宿主 resize 才填满的问题。
- **宿主脱离与生命周期**：`HwndView` 在元素脱离窗口时注销 overlay 同步回调，避免窗口继续同步已移除控件；销毁时关闭 owned 内容、销毁宿主并清理区域状态。`WebView` 适配器新增 `Close()` / `IsAttached()`，析构时关闭 Controller，重新 `Attach` 前释放旧连接。
- **真实 WebView2 Demo**：Demo“原生HWND”页使用 Demo-only Microsoft WebView2 SDK `1.0.3967.48` 动态加载 `WebView2Loader.dll`，创建真实 Environment/Controller 并挂到 `HwndView` 顶层宿主；默认加载 `https://www.example.com/`，支持 URL 输入、加载按钮、Runtime/导航状态与 Loader/Runtime 缺失回退。修复 WebView2 在隐藏宿主上创建时 Chrome 子窗口保持隐藏的问题：显示宿主后显式切换 Controller `IsVisible`。
- **可视化验收与 Smoke**：Demo 页面整理为纵向滚动布局，真实 WebView2 卡片放在原生 HWND 页顶部；`--webview2-smoke` 会真实创建 Controller、导航 `example.com`、验证可见子 HWND 与窗口正常关闭生命周期，并由 x64/x86 Release 输出 `ready/completed/succeeded/visibleChild/lifecycle` 报告。
- **自动化与发布工程**：新增 `native-hwnd-host` 回归 suite，覆盖外部 HWND 重父化、样式、尺寸、区域裁剪、显隐、脱离与销毁；Demo 依赖只放 `src/demo/third_party/webview2/` 并在 `THIRD_PARTY_NOTICES.md` 加 Microsoft 许可声明。新增 `tools/package_demo.ps1` 与 `.github/workflows/release.yml`，每次 GitHub Release 自动打包 `ZufyUI.exe + WebView2Loader.dll + README/License/Notices` 为 `ZufyUI-<tag>-win64.zip` 并上传 `.sha256`。同时把默认测试规则记录为 `Release | x64` 基线，系统/平台相关改动才扩展矩阵。
- **验证**：因本版本涉及 HWND/WebView2 系统互操作，按规则扩展执行 x64/x86 × Release/Debug 四配置。四配置均重新构建 Demo、ZufyUIDebugger，并通过 10 个模块每配置 **17,053 项自测 / 0 失败**（四配置合计 **68,212 项**）；`test_controls` 543（含新增 `native-hwnd-host` 36 项）、`test_async` 7,045、`test_style_safety` 8,368。x64/x86 Release 的 `--webview2-smoke` 均返回 `ready=1 / completed=1 / succeeded=1 / visibleChild=1 / lifecycle=1`、最终来源 `https://www.example.com/`。CMake Core/Data/All 三个 smoke、multi-TU x64 Release/Debug 与 x86 Release、x64 C++20 named modules Release/Debug 全部通过；x64 Release 编译基准为热缓存准备 644 ms、PCH 单模块 10.41 s、干净 Core 9.06 s、聚合 Widgets 12.89 s（聚焦包含耗时降低 29.8%）。

### 2026-12-26 — TextEdit 真正的视口虚拟化与 10 万行压力测试（v2.3.4）
- **DWrite layout 视口虚拟化**：`TextEdit` 把完整历史的轻量 `LineMetrics`（高度/宽度/单视觉行高/是否实测）与 DWrite `LineEntry` 分离；布局移入按视口行数计算容量的 LRU 缓存，上限 1024，只创建当前可见行，滚出后自动淘汰。
- **离屏轻量度量**：未访问行只保存估算度量，不创建 DWrite layout；行进入视口后才实测并修正高度/宽度。`NoWrap` 使用精确统一行高，`WidgetWidth` 在显示时用真实测量收敛换行高度。
- **可视区收口**：正文、选区、行号、光标与命中测试只遍历可视行；远端编辑与远端追加不创建不可见行布局；全局字体/换行/制表位变化清空几何缓存后仍按视口懒建。
- **Demo 压力测试**：多行文本页新增 10 万行虚拟视口卡片，可重建、追加 100 行、跳顶/跳尾、定位并编辑第 50000 行、切换自动换行，并显示行数、常驻 layout、累计创建数和 1024 上限。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并通过 10 个模块的 **17,017 项自测 / 0 失败**（四配置合计 68,068 项）；其中 `test_input_controls` 279、`test_core_layout` 266、`test_controls` 507、`test_style_safety` 8,368、`test_uia_threading` 32。Demo `--verify-lazy-pages` 30/30 页通过（页面 13 含 10 万行虚拟视口压测卡片，总计 1,985 个元素）。CMake Core/Data/All 三个 smoke、multi-TU x64 Release、x64 Release C++20 named modules 全部通过；x64 Release 编译基准为热测试缓存准备 707 ms、共享 PCH 单模块 7.43 s、干净 Core 10.04 s、聚合 Widgets 13.71 s（聚焦包含耗时降低 26.8%）。

### 2026-12-26 — TextEdit 增量编辑与行布局缓存复用（v2.3.3）
- **增量编辑事务**：`TextEdit` 的输入、删除、粘贴、选区替换、拖拽、IME、撤销和重做统一通过区间编辑路径；只重建受影响行的行索引与 DWrite 行布局，未修改行直接复用原缓存。
- **追加与整文更新**：`AppendPlainText()` 走纯追加快速路径；`SetPlainText()` / `SetText()` 支持右值移动，并通过公共前后缀 diff 找出最小修改区间，整篇日志只追加末尾时不再重建全部历史行。
- **公开增量 API**：新增 `TextEdit::ReplaceRange(start, length, replacement)` 与零拷贝只读视图 `GetTextView()`；单行日志/终端类控件可用 Range API 把每次更新限制在修改区间内。
- **增量撤销与度量**：撤销栈由完整文本快照改为局部删除/插入记录，最多 200 步不再复制整篇文档；`EnsureMetrics()` 从首个脏行开始更新。换行模式、字体、字号、制表位等全局几何变化仍会主动全量失效。
- **正确性修复与回归**：同步修正字体/制表位变化未清理旧行布局的问题；新增 400 轮随机跨行编辑对照、撤销/重做、选区输入、换行合并、CRLF 与只读拒绝测试，并用真实布局创建计数断言仅重建受影响行。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并通过 10 个模块的 **16,994 项自测 / 0 失败**（四配置合计 67,976 项）；其中 `test_input_controls` 256、`test_core_layout` 266、`test_controls` 507、`test_style_safety` 8,368、`test_uia_threading` 32。Demo `--verify-lazy-pages` 30/30 页通过（启动仅首页 96 个元素，全量 1,985 个元素）。CMake Core/Data/All 三个 smoke、multi-TU x64 Release、x64 Release C++20 named modules 全部通过；x64 Release 编译基准为热测试缓存准备 656 ms、共享 PCH 单模块 7.25 s、干净 Core 11.86 s、聚合 Widgets 17.32 s（聚焦包含耗时降低 31.5%）。

### 2026-12-25 — 缓存/动画/背景资源与诊断稳定性补丁（v2.3.2）
- **视口感知的离屏缓存**：缓存预通道与正式合成共用 `PaintTraversal`（累计裁剪与子元素变换）；完全离屏元素不再分配逐元素 GPU 位图。未消费脏标记转入延迟队列，不驱动空帧，滚回/重新可见时同帧重建；阴影 bleed、变换入屏与离屏改色均有真实分配/重绘断言。
- **裁剪感知动画**：`UIElement::TickAnimation()` / `IsAnimationTickEligible()` 统一容器转发；被祖先裁剪或滚出视口的动画子树不推进、不计入活跃集，重新进入时只恢复一个钳制帧步长。新增 `Window::SetAnimationsPaused()` 暂停整个窗口动画且不丢失交互/静态绘制。
- **永动控件与隐藏页成本**：`ProgressRing` 按半径与 1° sweep 桶复用不可变 D2D 几何并旋转摆放；`Skeleton` 关闭静态 Label 位图缓存改走直绘；空 TreeView 指示器重置后不再假活跃；PageHost 通过窗口 deadline 在隐藏 grace 到期时主动释放资源。
- **FrameStats 与性能诊断**：FrameStats 分项记录 `frameIntervalMs / advanceMs / cacheMs / composeMs / presentMs / frameMs`，兼容 `renderMs = cacheMs + composeMs` 且不含阻塞 Present；每帧重置 `visibleCount`。Debugger 分开采样 App GPU、DWM GPU、System GPU、Working Set、Private、GPU Dedicated/Shared。
- **进程级 Mica 共享**：同进程多个 Mica 窗口共享一份烘焙壁纸交换链/合成表面，每窗口只保留 SpriteVisual 与偏移；壁纸文件时间戳/大小、虚拟屏范围或 Mica 参数变化时只重建一次。Acrylic 仍使用共享系统噪点 brush 与各窗口独立的 HostBackdrop 效果链。
- **UIA STA 契约**：`Window::Create` 在创建 HWND 前明确拒绝 MTA 线程；跨进程 STA/MTA 客户端回归覆盖 Invoke、Toggle、Value、RangeValue、SetFocus、并发 UI 修改与嵌套消息循环重入，实测 provider 回调回到 STA UI 线程。修正 Slider / ScrollBar 的 RangeValue 只读错误。
- **Demo 资源基线**：30 个页面槽位保持稳定索引，仅首页启动预构造，其余页面首次访问时运行原 builder；状态栏显示元素/可缓存/永动叶子计数；新增 `--verify-lazy-pages` 验收入口。视图菜单新增“暂停演示动画”。
- **布局测量契约收口**：`MinWidth / MinHeight / MaxWidth / MaxHeight` 现在统一夹取 `UIElement::Measure()` 的最终 `DesiredSize`，父容器与 `Arrange` 不再分别使用不同尺寸。修复 `RowBox::SetMinHeight()` 在 `ColumnBox → Card` 中只影响排列高度、却未计入 Card 测量，导致卡片底边穿过最后一行的问题。
- **带标签选择控件尺寸**：`ToggleSwitch` 与 `CheckBox` 的 `SetSize()` 只定义轨道/勾选框本体，整控件外框由自然内容或 `SetWidth / SetHeight` 控制；新增 `SetTrackSize / GetTrackRect`（ToggleSwitch）与 `GetBoxSize / GetBoxRect`（CheckBox）。修复二者带标签进入 `RowBox` 时把本体宽度误当整控件宽度、标签空间归零、后续文本被覆盖的问题。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并通过 10 个模块的 **16,960 项自测 / 0 失败**（四配置合计 67,840 项）；其中 `test_controls` 507、`test_core_layout` 266、`test_style_safety` 8,368、`test_uia_threading` 32。Demo `--verify-lazy-pages` 30/30 页通过（启动仅首页 96 个元素，全量 1,985 个元素）。CMake Core/Data/All 三个 smoke、multi-TU x64 Release/Debug 与 x86 Release、x64 Release C++20 named modules 全部通过；x64 Release 编译基准为热测试缓存准备 677 ms、共享 PCH 单模块 9.16 s、干净 Core 12.08 s、聚合 Widgets 20.85 s（聚焦包含耗时降低 42.1%）。

### 2026-12-20 — StyleProvider 缓存正确性、统一帧率节拍与菜单完整量宽（v2.3.1）
- **StyleProvider 缓存正确性与 LRU**：`StyleCacheKey` 现在包含 `stateProgress`、`backdrop` 与 `dpi`；连续动画进度不进入通用缓存，静止态仍命中。达到容量后由整表清空改为逐项 LRU 淘汰，并新增 `Window::SetStyleCacheCapacity / GetStyleCacheCapacity / GetStyleCacheSize`。
- **统一帧率上限**：`SetFrameRateLimit` 在默认阻塞 Present、非阻塞 Present 和运行时切换中都真正生效；修正 `DisplayFrameClock` 停用状态与旧 deadline 残留，运行时 `limit → 0 → limit` 不再停摆或饿死框架 Timer，低帧率下 `deltaTime` 上限不再拖慢动画。
- **菜单完整量宽**：`MenuBar` 按真实条目内容计算自身期望宽度，不再把父级可用宽度误作内容宽度；`MenuWindow` 使用保守测量兜底、按实际快捷键宽度预留并增加安全水平空间，未限宽菜单不再把“打开… / 撤销 / 重做”等错误截成省略号。
- **回归测试**：新增缓存 key/LRU/动态进度/DPI 回归、真实消息循环阻塞/非阻塞帧率与运行时 reset/心跳回归、菜单自然宽度与弹窗宽度回归；完整发布矩阵结果见本版本末尾。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并通过 9 个模块的 **16,653 项自测 / 0 失败**（四配置合计 66,612 项）；`test_controls` 271 项、`test_style_safety` 8,368 项。CMake Core/Data/All 三个 smoke、multi-TU x64 Release/Debug 与 x86 Release、x64 Release C++20 named modules 均通过。x64 Release 编译基准：热测试缓存准备 825 ms、共享 PCH 单模块 11.29 s、干净 Core 19.65 s、聚合 Widgets 30.12 s（聚焦包含耗时降低 34.8%）。

### 2026-12-20 — 可编辑数据控件、Flyout 内容定制与 ListView 任意内容（v2.3.0）
- **数据控件 Flyout 编辑**：新增共享 `DataEditing.h` 指令式编辑层，ListView / TableView / DataGrid / TreeView 统一双击、F2 或配置后的 Enter 打开独立 Flyout 编辑；库只提供定位、生命周期、校验、错误态、提交/取消与默认 Text/Number/Choice/Boolean 面板，不修改调用方数据模型。
- **完全自定义编辑内容**：`SetEditorFactory` 接收 `DataEditRequest` 与 `DataEditActions`，返回任意 `UIElement` 内容和可选读取值/错误态/聚焦回调；`SetEditorFlyout` 可调整 Flyout placement、尺寸、箭头、阴影、拖动、Pin、背景等。校验或提交返回 `Reject(message)` 时 Flyout 保持打开并显示错误。
- **DataGrid 兼容**：`SetEditor(sourceColumn, GridEditor::...)`、`EditCell`、`ValidateCell`、`Undo` / `Redo` 保持兼容；原 Flyout 表单改为共享 Flyout 编辑层，列重排后编辑规则跟随来源列，数据源/结构变化会取消旧编辑会话。
- **ListView 任意内容**：新增 `AddItemContent` / `SetItemContent` / `ClearItemContent`、懒加载 `SetItemContentProvider`、`SetItemContentPadding`、`GetItemContent` 等 API。每行可放 Button、Label、输入框或任意组合布局；按钮模式继续由 ListView 绘制内缩圆角悬停/选中背景和指示器，自定义内容排在按钮内部真实内容区并裁剪到视口。
- **任意内容交互与数据联动**：交互控件通过 `IsFocusable()` / 新 `IsPointerInteractive()` 命中并消费点击，空白区仍选择行；嵌套按钮悬停会通过 HoverTick 反向更新所属行 hover。移动、交换、排序会同步搬运行内容；禁用行阻止内容交互；provider 仅为已访问可见行创建并缓存，`NotifyChanged` / `NotifyReset` 按范围失效缓存；移除/清空解除内容父级但不替调用方销毁 `shared_ptr`。
- **Demo 与 API 文档**：数据页加入可编辑 DataGrid、TreeView Flyout 编辑说明和按钮模式任意内容 ListView；API 新增“ListView 任意内容”和“数据控件 Flyout 编辑”双语章节。
- **渲染模型收口**：彻底删除 v1.27.1 已停用但残留在 `Window.h` 的 `RenderHost`、渲染线程唤醒/生存令牌与 `RenderOnThread` 路径；唯一正式路径固定为 UI 线程布局、动画、绘制和 Present。`OnPaint` 现在与 `RenderNowSync` 一样持有 `renderLock_`，并补上 `uiAnimating_` 的帧末状态发布，避免计时器与 present 自驱重复提交动画帧。
- **消息循环健壮性**：`AppCore::Run` 与 `Window::RunModal` 只在 `GetMessage > 0` 时派发；返回 `-1` 时捕获 `GetLastError()`、写入 `MessageLoop` 错误日志并返回 `-1`。`RunModal` 消费 `WM_QUIT` 后会重新投递给外层循环；Demo 外部进程消息循环同步修正。
- **异常屏障**：`ZSignal` 的 `NewThread` 槽、`UIThread` 同步直调及 `WM_UI_TASK` 派发统一经过 `detail::InvokeGuarded`，C++ 异常写入 `RecordError()`（`Signal` / `UIThread` 标签）且不穿过 detached 线程或 `WndProc`；`CurrentThread` 同步异常传播语义保持不变。`RunAsync` 既有任务/回调边界保留。
- **回归测试**：新增 `test_data_editing` 模块覆盖真实双击/F2、校验失败、Apply/Cancel/外部关闭、完全自定义内容、Flyout 配置、List/Tree/DataGrid 编辑、按钮模式任意内容点击、行悬停、禁用、移动、provider 懒加载与重置；`test_signals` 保留 20 项消息循环/跨线程异常边界断言。最终全量验证结果见本版本末尾。
- **Flyout 同步关闭悬停生命周期**：修复点击 Apply 提交后 Flyout 清空内容时只注销顶层元素、嵌套按钮仍留在 `Window::currentHovered_`，返回 `OnMouseUp` 后在 `UpdateHover` 解引用已释放内存的 UAF。`UIElement::SetParent` 脱离窗口时递归注销整棵子树的焦点/悬停/按下/捕获指针，`SetRootLayout` 改走同一路径；`OnMouseUp` 只在捕获元素仍登记时继续派发。新增嵌套 `ClearChildren`、根布局替换与同步销毁回归，以及真实 `WM_TIMER(id=1) → HoverTick` 的任意内容行悬停验证。
- **可选 C++20 named modules 链接兼容**：MSVC 14.52 的 header-unit 导入会把 `Flyout::Active()` 内可析构 `thread_local` 克隆进模块 TU 并发射 CRT 无匹配的 C++ 修饰 `__tlregdtor`；官方库仅支持单一 UI 线程，因此把活动 Flyout 栈收口为进程级 UI 状态，并在 `module_smoke` 中实际触发 `ZSignal::Fire` 验证模块导入链接与运行。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger，并通过 9 个模块的 **16595 项自测 / 0 失败**（四配置合计 66,380 项）；其中 `test_data_editing` 100 项、`test_controls` 242 项。静态门禁确认 17 个公共 facade、45 个模块头/续篇、六层无环且 API 双语代码块一致。CMake Core/Data/All 三个 smoke、multi-TU 的 x64 Release/Debug 与 x86 Release、C++20 named modules 的 x64 Release/Debug 与 x86 Release 均通过。x64 Release 编译基准：热测试缓存准备 818 ms、共享 PCH 单模块 9.56 s、干净 Core 10.77 s、聚合 Widgets 16.41 s（聚焦包含耗时降低 34.4%）。

### 2026-12-20 — 模块化源码分层、CMake 与可选 C++20 模块（v2.2.0）
- **社区参考与致谢**：v2.2.0 的“按职责把单体实现拆入模块目录、保留公共聚合入口并评估可选 C++20 modules”的方向参考自 **whrct22（gitee）** 维护的 ZufyUI 社区分支（<https://gitee.com/whrct22/ZufyUI>，MIT）及其整合分支的模块化思路。官方版没有复制社区代码或引入其声明式 UI、StyleManager、ViewModel 与响应式路线，而是以官方聚合头源码为唯一基线手工拆分、审核和验证；感谢 whrct22（gitee）持续提供工程思路。
- **源码分层**：原 11,488 行 `ZufyUI.h`、15,520 行 `ZufyUIWidgets.h`、7,276 行 `ZDataViewer.h` 等单体拆入 `src/include/ZufyUI/{core,style,platform,drawing,controls,data,charts,services,professional,dsl}/`，形成 43 个职责模块头 + `core/WindowAccessibility.inl` 续篇；所有旧公共头保留为兼容聚合入口，位置、包含路径、公开签名、信号和默认 Fluent 行为不变。
- **最小依赖与根因修正**：`ViewCore.h` 不再为 `Label` 整包拉入扩展表单；`ListView.h` 按实际使用包含 `InputScrollingControls.h`（`CheckBox`），`DataGrid.h` 包含 `ExtraFormControls.h`（`NavigationView`）；`WidgetBase.h` 只保留图片基础，`BasicControls.h` 自己包含拖放实现。UIA/调试通道原本只在高层 `WindowTool.h` 定义，导致真实分模块链接缺符号；现下沉为 Core 自己的 `WindowAccessibility.inl`，由 `Window.h` 收口，彻底闭合 Core 依赖。
- **CMake 双构建图**：新增 `src/CMakeLists.txt`、`src/CMakePresets.json` 与 `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All` INTERFACE 目标；新增 Core、Data、All 三个可执行 smoke。`Drawing` 只承载低层 Images/Vector；依赖输入与控件的 `Draw.h` 归 `Controls` 目标，避免目标循环。MSBuild 发布脚本保持原入口。
- **多 TU 与依赖门禁**：`src/tests/multi_tu/` 改为五个独立编译单元，分别只包含 `core/Application.h`、`controls/BasicControls.h`、`data/ListView.h`、`professional/Professional.h` 与 `core/StyleBridge.h`，不经过聚合头、无共享 PCH，验证 inline 主题状态与跨模块链接。新增 `tools/check_modules.py` 校验 44 个模块头/续篇的层归属、向上依赖、兼容头反向包含、循环和 `.ixx` 声明，并接入 `check_repo.ps1`。
- **可选 C++20 named modules**：`modules/` 提供 `ZufyUI.Core / Widgets / Data / Professional` 与 `ModuleData.h` 头单元聚合器；`tools/build_modules.ps1` 编译并缓存 header units 与模块 IFC，按内容哈希增量失效，处理 Windows SDK WRL inline static 的独立 bridge TU，并分别导入四个模块运行 `module_smoke.exe`。默认 header-only 路线完全不依赖此功能。
- **编译基准与工具链**：新增 `tools/benchmark_build.ps1` 与干净编译探针，记录热测试缓存准备、共享 PCH 下单测试模块、聚焦 Core 与聚合 Widgets 的耗时，结果写入 ignore 的 `build/cmake/benchmarks/latest.json`；`vs_tools.ps1` 增加 `Resolve-CMake`，CI 增加 CMake smoke、multi-TU 与 x64 named-module 验证。
- **文档与版本**：工程、脚本、目录页面同步模块六层图、CMake/module 命令与 `build/cmake`/`temp/benchmarks` 布局；README、API 头文件章节、APPENDIX、AGENTS、TODO 同步。版本唯一来源随实现迁至 `src/include/ZufyUI/core/Foundation.h`，`build_docs.py`/`export_ascii.py` 同步读取该路径；ASCII 导出递归收录 `.h/.inl/.ixx`、新测试、CMake 与脚本。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并通过 8 个模块的 16468 项自测（每配置 0 失败，四配置合计 65,872 项）；静态门禁确认 17 个公共 facade、44 个模块头/续篇、六层无环且 API 双语代码块一致。CMake 的 Core/Data/All 三个 smoke、multi-TU 的 x64 Release/Debug 与 x86 Release、x64 Release/Debug 的四个 C++20 named modules 均通过；Release 模块缓存复跑全部 header-unit/interface cache hit。基准实测 x64 Release：热测试缓存准备 615 ms、共享 PCH 下单模块 6.77 s、干净 Core 探针 10.32 s、聚合 Widgets 探针 14.63 s（聚焦包含耗时降低 29.5%，对应同一机器同轮测试）。

### 2026-12-19 — 工程说明独立成章（v2.1.2）
- **文档导航**：将工程目录、全部 `tools/` 脚本说明、构建/测试产物与缓存布局、常用命令从 README 正文拆为独立文档 [`docs/ENGINEERING.md`](docs/ENGINEERING.md) / [`docs/ENGINEERING.en.md`](docs/ENGINEERING.en.md)，在文档站“项目文档”下新增与 README、更新日志同级的“工程 / Engineering”入口；README 保留简短入口链接。
- **范围**：纯文档导航调整，不修改运行库代码、公共 API 或默认 Fluent 行为；`docs/site/` 重新生成。

### 2026-12-19 — 工程化整理、目录分层与模块测试（v2.1.1）
- **社区参考与致谢**：`IDataObject::SetData` 在 `fRelease=TRUE` 的失败路径仍按 COM 所有权契约释放 `STGMEDIUM` 的边界处理参考自 **whrct22（gitee）** 维护的 ZufyUI 社区分支（<https://gitee.com/whrct22/ZufyUI>，MIT）commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`。官方版没有整包照搬，而是手工改为函数作用域 RAII，保留既有效果解析逻辑，并新补空 `FORMATETC`、`tymed` 不匹配、缓冲区不足、`fRelease=FALSE` 与成功路径的回归断言；感谢 whrct22（gitee）的贡献。
- **仓库目录收口**：根目录只保留标准元数据与 `src/`、`build/`、`docs/`、`tools/`（外加忽略的 `temp/` 缓存）；全部公共头迁入 `src/include/`，Demo 源码/PCH/资源/图标迁入 `src/demo/`，测试与工程文件归位 `src/tests/`、`src/ZufyUIDebugger/`、`src/ZufyUI.slnx` 与 `src/ZufyUI.vcxproj`。外部集成改为把 `src/include` 加入包含路径，公共头名称与 API 签名保持不变。
- **构建产物与缓存分离**：`build/` 只允许 `demo/`（EXE/PDB/SystemDump）、`debugger/`（EXE/PDB）、`obj/`（MSBuild 中间文件）和 `tests/`（`bin/symbols/logs/results/helpers`）；测试 PCH/OBJ/哈希与 ASCII 临时导出统一进 gitignore 的 `temp/`。旧的 `final*`、`provider-test*`、`fork-review`、`docs-*`、`legacy-*` 与散落日志全部清除；新增 `tools/clean_build.ps1` 做受边界校验的清理。
- **模块测试与运行器**：原单体 `zufyui_tests.cpp` 拆为共享 `test_pch.h`/`test_harness.h` + 8 个独立模块 EXE（core-layout、async、controls、style-safety、signals、flyout、input-controls、professional），仍覆盖全部 39 个 suite 与 16468 项断言。`tools/run_tests.ps1` 支持共享 PCH 增量缓存、按模块哈希失效、并行编译/并行运行、失败隔离；逐模块 stdout/stderr、编译日志、`summary.txt`、`latest.txt` 全部保留，支持旧的 `-Suite`/`-ListSuites`/`-BuildOnly`/`-ForceRebuild` 并新增 `-MaxParallel`/`-BuildParallel`。
- **工程脚本与 CI**：新增 `tools/check_repo.ps1` 聚合 API 双语 parity、BOM、目录/构建卫生、PowerShell 纯 ASCII/语法、Python 语法、diff 空白与 `docs/site` 内部链接检查；新增 GitHub Actions CI；`tools/export_ascii.py` 修复逐字符对剩余字符串做正则的 O(n²) 扫描，默认输出改到 `temp/ascii/`；`tools/configure_dumps.ps1` 将 WER LocalDumps 指向新可执行文件目录；Demo 在可执行文件旁直接写本地 minidump。
- **文档整理**：README 中英新增“工程、脚本与项目结构”章节，逐目录说明职责并列出每个脚本、JSON 与审计快照的用途和常用工程命令；API 头文件章节同步 `src/include`、`temp/ascii` 与版本信息；AGENTS、TODO、CI 缓存键与中英 CHANGELOG 同步。
- **验证**：x64/x86 × Release/Debug 四配置均重新构建 Demo、ZufyUIDebugger 并运行全部 8 个模块测试，每配置 **16468 项通过、0 失败**；`tools/check_repo.ps1` 全项通过（306 个站点 HTML 页面、0 缺失链接）；`docs/site/` 已按 v2.1.1 重建。

### 2026-12-19 — 社区八层指令式同步完成（v2.1.0）
- **社区参考与致谢**：本版本最近一次社区能力同步参考并手工适配自 **whrct22（gitee）** 维护的 ZufyUI 社区分支（<https://gitee.com/whrct22/ZufyUI>，MIT）的八层指令式规划、API 形状与交互，包括 Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、表单/通用/专业控件、DrawSurface/VectorGeometry、SystemTray、PathPicker/FileDropZone 等。没有整包照搬，均按官方主线的纯指令式结构和 StyleProvider 重新审核实现。感谢 whrct22（gitee）的贡献；详见 `THIRD_PARTY_NOTICES.md`。
- **合并边界**：继续保留 v2.0.1 主线、唯一 `StyleProvider`、指令式 C++ API 和聚合头结构；未引入社区版 `StyleManager`、声明式 JSON UI、ViewModel、绑定表达式、设计器、响应式布局或 Win7/Win8/Win11 渲染回退。
- **第 4 层收尾**：新增纯 C++ `SystemTray` 多图标控制器、`HitShape`（圆角/椭圆/多边形/几何/alpha 蒙版）、`InputLayers` 输入栈、TextEdit 可编辑语法色和结构化 `KeyChord`；TextBox 提供验证与只读回调基础。
- **第 5 层数据**：新增 `ViewDataSource`、同步/异步分页 `DataGrid`、列映射、排序筛选、编辑历史、CSV 导入导出和 Flyout 单元格编辑；ListView/TableView/TreeView 可直接用 `BindSource`。
- **第 6 层控件**：新增 InfoBar/Notification、Badge/Tag/TagInput、Breadcrumb/Pagination/SegmentedControl/Rating/Skeleton、Date/Time/DateTime/DateRange/Calendar、ColorPicker/ColorPalette、HotKeyBox/ShortcutRecorder、AutoCompleteBox/SearchBox、NavigationView/EmptyState/Stepper/ToastStack/TeachingTip、FormField/PathPicker/FileDropZone；InfoBar/Notification 关闭能力与悬停态收敛，Breadcrumb 抽象为可校验地址栏，PathPicker 右侧按钮直接打开 Shell 选择器并提供独立常驻拖放 Flyout，NavigationView 使用 TreeView 单列圆角按钮模式。
- **第 7 层专业与绘制**：新增 LogViewer、CodeEditor、TerminalView、HexView、JsonViewer、MarkdownView/Editor、ImageViewer、DockingManager、RibbonBar、DiagramCanvas、WebView 宿主适配；新增纯 C++ 多图层 `DrawSurface` / `VisualState`、SVG path data 与 `VectorGeometry`。PropertyGrid、VirtualTreeGrid、Timeline、DiffViewer、CommandPalette、CommandBar 已从官方库移除，FileExplorer 转为 ZExplorer 风格独立扩展 TODO，不在 Demo 保留已删除控件卡片。
- **实点验收修复**：DataGrid 默认列宽改为可读等宽，避免 40 DIP 最小列把文字挤成省略号；DrawSurface 命中坐标改为元素局部坐标，SVG path 几何按图层偏移绘制；交互状态改为逐图层独立过渡，移出后旧 Hover 立即回到 Normal/Selected；ColorPicker/ColorPalette 色块清除默认按钮文字；SearchBox 在有限父宽度内收束编辑区，分页与评分分行避免 Demo 横向溢出。
- **表单与文本视觉复核**：表单页改为双卡片布局并放入独立纵向 ScrollViewer，右侧评分/分段/分页/颜色/搜索/标签各占自然行，不再重叠；DatePicker 改为完整三层选择器（6×7 日期、4×3 月份、12 年分页），修正 Grid 行列坐标与格子宽度，年月标题、左右翻页和选日提交均可实际操作，三层由 DatePicker 自己维护，年视图左右切 12 年页时仿照 PageHost 用旧页快照与新页并行整页滑入滑出，年标题再次点击进入数字年份输入页（标题在顶、输入框整行且垂直居中、取消/应用在底部右侧，中性取消/强调应用），其余层级切换使用新旧双层缩放交叉转场，所有转场裁剪到层内边界，Label/Button 背景与文字共享真实透明度，退场层禁用命中且由 Flyout 自身时钟驱动；日期新增 Year/Month/Day 选择精度与年月日最小/最大范围，越界项留空、边界翻页禁用、输入与 SetDate 自动钳制；TreeView 展开/收起使用可反向中断的子树高度、裁剪揭示和箭头旋转动画；TimePicker 使用紧凑按钮 + Flyout 大号实时预览，时/分/秒与底部三按钮等宽，“应用”是强调色，“现在/取消”是普通半透明中性色，新增 Hour/Minute/Second 精度与完整时分秒上下限，草稿整数与范围错误都会进入错误态并禁用应用；Demo 新增独立“日期时间选择”页集中展示日/月/年精度和时/分/秒精度、范围限位与输入交互，并新增“扩展控件验收”页，将 Notification、Breadcrumb、Skeleton、DateTime/DateRange、ColorPalette、HotKeyBox、AutoCompleteBox、CommandBar、NavigationView、EmptyState、Stepper、TeachingTip、PathPicker、FileDropZone、SystemTray、HitShape、InputLayers、PropertyGrid、VirtualTreeGrid、TerminalView、FileExplorer、HexView、Timeline、DiffViewer、CommandPalette、MarkdownView、ImageViewer、DockingManager、RibbonBar 与 WebView 回退集中到三个可操作页签；ColorPicker 与 TagInput 服从有限父宽，避免表单横向溢出；TextEdit 滚轮到边界时向外层 ScrollViewer 冒泡；DiagramCanvas 节点文字增加内边距并支持水平/垂直居中；MarkdownView 正确解析行内代码、反引号转义、强调、链接和代码围栏；CodeEditor 对关键字/字符串/数字/注释分色，并将当前行与选区亮度正确区分。
- **绘制修复**：无激活弹出层在 `WM_WINDOWPOSCHANGED` 同步定时器；Tooltip 关闭后立即标脏；Flyout 表面使用主题 Backdrop；状态动画从当前绘制值直接混合到目标值。
- **PathPicker 与浮层稳定性**：PathPicker 校验细分为空值/非法字符/不存在/文件类型不匹配/无法访问，新增 `SetAllowEmpty`、`ValidationError` 与候选值校验 API，并在构造完成时立即应用初始错误态与按钮启用状态；PathPicker Flyout 取消淡入并改为鼠标消息直接拖动，避免第二次打开停在半透明。Window 消息处理栈现在持有自身生命周期，修复按钮打开 Shell 模态框期间旧浮层在嵌套消息循环中被释放、返回后 `OnMouseUp` 访问悬垂 `this` 的崩溃；窗口在析构回调前退出全局登记表。DatePicker 年份分页在创建转场快照后立即同步 `childrenView_`，确保快照按钮的透明度与命中状态在首帧前生效；完整自测改用确定性动画时钟验证中间帧，消除 WOW64 下固定等待的偶发超时。
- **Demo 与测试**：现有“主题与样式”页加入四页签社区扩展区；自检覆盖 Flyout 输入路由/嵌套/Pin/拖动、命中与输入层、DataGrid 同步/异步、全部新增控件、专业控件和 DrawSurface 实际 Direct2D 绘制，并新增日期月/年预览切换、弹层时钟驱动的滑动/缩放过渡完成、TreeView 展开/收起中间态与反向接续、选中提交、反复开合、时间按钮等宽/主次色、数值错误态与拒绝提交及有限宽度表单测量回归。Release/Debug × x64/x86 四配置构建与自检均须通过。

### 2026-12-11 — 窗口隐私与无边框全屏（v2.0.1）
- **截屏保护**：新增 `Window::DisplayAffinity::{Allow, ExcludeFromCapture, MonitorOnly}`；`SetDisplayAffinity()` 控制当前窗口，`SetApplicationDisplayAffinity()` 覆盖现有全部窗口并成为后续窗口默认值。
- **隐私状态**：新增 `DisplayAffinityChanged`；`SetDisplayAffinity` 返回系统是否接受该策略，`IsDisplayAffinityApplied()` 可查询实际应用状态。`ExcludeFromCapture` 依赖 Windows 10 2004+，不支持时明确返回 false。
- **无边框全屏**：新增 `SetFullscreen / EnterFullscreen / ExitFullscreen / ToggleFullscreen / IsFullscreen`；进入时保存窗口样式、位置和标题栏状态，覆盖当前显示器，退出时完整恢复；DPI/显示器变化时重新贴合。
- **输入与演示**：全屏期间不暴露缩放边；演示“多窗口”页新增应用级/窗口级隐私三态选择和无边框全屏按钮，F11 切换、Esc 退出。
- **DSL**：`WindowApp` 新增 `fullscreen(bool)` 与 `displayAffinity(...)`。
- **验证**：x64/x86 的 Release 与 Debug、ZufyUIDebugger、API 中英一致性全部通过；隐藏 HWND 集成测试实际切换捕获策略与全屏样式并验证恢复；x64 Release 7631 项、x86 Release 7593 项，0 失败。

### 2026-12-11 — 三层 StyleProvider 与默认 Fluent 保真（v2.0.0）
- **Provider 架构**：新增 `ZufyUIStyle.h`，提供资源层、模板层、状态层；控件行为、动画、命中、布局、滚动和裁剪保持原逻辑，绘制时只向 Provider 查询可替换视觉值。
- **级联与 API**：支持应用级、窗口级、元素级和 part 级覆盖；支持 class/controlType/part/复合状态匹配；新增 `StyleManager`、`StyleSheetProvider`、线性渐变、圆角、字体、样式 token 和语义化弹层类型。
- **控件接入**：Button、TextBox、ComboBox、Card、List/Table/Tree、滚动、选择、进度、容器、Tab/Split/Drawer、NumberBox、TextEdit、SettingsList、MenuBar/StatusBar/Expander、TitleBar、Tooltip、Menu、Chart、HwndView 均以原 Fluent 值为基线接入。
- **交互修复**：模态窗口现在释放真正持有捕获的 owner，并在模态期间阻塞父窗口输入；修复弹窗首次点击穿透和初次 Hover 被父窗口接收。
- **视觉修复**：Tooltip 恢复文字与紧凑 Fluent 外观；ComboBox 普通项不再重复铺不透明表面；圆角统一内收；标题栏按钮保持直角和线性过渡。
- **大表面材质**：新增 `Theme::surfaceOpacity`（默认 0.40，高对比度 1.0），Card、列表/表格/树、Tab 内容、Expander、Drawer 透出窗口 Acrylic/Mica；支持全局、元素与 Provider 级覆盖。
- **性能与稳定性**：无 Provider 时走 Fluent 快路径；Tooltip 样式绑定存活目标并在脱离窗口时安全回退；修复 Provider 路径的 Tooltip 崩溃。
- **渲染管线**：`Card` 默认关闭离屏缓存，阴影在正常合成阶段直接绘制；显式 `SetUseCache(true)` 仍可启用缓存，避免 Hover/Pressed 动画反复重建大位图。
- **阴影模式**：新增 `ShadowMode::Filled / Outer / OuterInner`；默认仅绘制外轮廓阴影，不再从半透明表面下透出灰块；`OuterInner` 可显式叠加向内渐隐的边缘阴影。
- **阴影几何**：Card 改为自行按最终 Provider 圆角和内收后的可见表面边界绘制阴影，避免 Window 使用默认尺寸导致的错位。
- **布局与输入**：`RowBox` 可约束到有限父宽度；ComboBox 收起态默认保持设定宽度、弹层限宽并省略超长文本；滚轮导致内容移动时立即刷新 Hover 命中；指针位于滚动条上时按当前坐标强制滚动对应轴，到极限后向外层冒泡；ScrollViewer 正确扣除内容 Margin，并恢复高频滚轮下更连续的逐帧指数平滑。
- **演示与文档**：主题页提供 Fluent / Gallery / 厂商渐变 / 紧凑主题；演示首页和 28 个页面加入统一分类、用途说明与卡片导航；API 中英新增样式 Provider 章节；README、版本号与日志同步到 2.0.0。
- **验证**：x64/x86 的 Release 与 Debug、ZufyUIDebugger、API 中英文一致性、控件总览和交互回归均通过；x64 Release 自检 7582 项、x86 Release 7586 项，0 失败。

### 2026-11-22 — 表格命中/无滚动选择、Label 缓存和 ComboBox 下拉修复（v1.31.0）
- **TableView 精确命中**：新增 `TableView::CellHit` / `HitTestCellAt()`，按表头、滚动条、滚动偏移和行高命中真实行列；表头、滚动条和空白区返回无效。
- **TableView 选择与视口**：新增 `SelectRowNoScroll` / `SetCurrentCellNoScroll`，程序化恢复选择不改变滚动位置；新增 `GetScrollOffsetY` / `SetScrollOffsetY`。
- **Label 缓存**：`SetText` 改变文本时显式 `InvalidateCache()`，固定尺寸动态文本不再复用旧位图。
- **ComboBox 下拉几何**：绘制、悬停、点击和宽度限制统一使用 `ExpandedListRect()`；展开动画期间命中区域与实际绘制高度一致；`Arrange`、项目/可见数量/行高变化时刷新几何；宽下拉框限制在窗口内；禁用、隐藏或清空后不再保留可交互覆盖层。
- **菜单键盘导航**：Home/End 正确定位首个/末个可用项；行内左右移动跳过禁用项和分隔符。
- **验证**：x64 / x86 Release + ZufyUIDebugger 构建与全量自检通过。

### 2026-11-20 — 右键菜单横向行（v1.30.0）
- **横向菜单行**：`MenuItem::Type::Row` + `MenuRowLayout/MenuRowWidth/MenuRowOptions`；`Menu::AddRow` / `MakeItem` / `MakeSeparator`，`SetGlyphIcon` / `SetImageIcon`。支持 2–6 列、Inline/IconTop、Equal/ContentFit、行内竖向分割线、独立 hover/pressed/disabled/danger/快捷键/子菜单；MenuWindow 的测量、命中、键盘、子菜单锚点同步升级。IconTop 文字居中，单元格文本/快捷键/箭头按单元格裁剪并省略，禁用项的图标/图片使用禁用色或透明度，省略项悬停显示完整 tooltip。
- **菜单栏位置**：菜单栏保留内容根布局的左右 margin，并紧接标题栏，不再被根布局顶部 margin 撑开。
- **演示与验证**：新增“右键菜单行”页面，覆盖 2/3/4/5/6 列、图标在上、ContentFit、混合分组、空行、禁用/danger、动态右键菜单与 30 行压力菜单；新增 API 回归检查。

### 2026-11-20 — Card 悬停与 ComboBox 展开层命中修复（v1.29.2）
- **Card 默认静态**：`Card` 不再默认播放悬停动画；主题只更新背景/边框，不再强制注入悬停背景。需要悬停效果的卡片可显式调用 `SetHoverAnimationEnabled(true)`、`SetHoverBackgroundColor`、`SetHoverBorderColor` 或 `SetHoverAnimationSpeed`。
- **ComboBox 展开层命中**：新增 `UIElement::HitTestOverlay`；窗口命中测试先检查展开的下拉列表覆盖层，再走普通布局树。下拉列表覆盖在后续兄弟控件（如 Card）之上时，鼠标点击/悬停归属于 ComboBox，不再落到下面的卡片。
- **捕获丢失修复**：正常 `ReleaseCapture` 不再被当作指针取消；新增 `ReleaseMouseCapture()` 抑制自身释放触发的 `WM_CAPTURECHANGED`。ComboBox 展开后保留元素捕获，避免第一次点击后下拉列表失联。
- **标题栏默认显示**：`Window::showTitleText_` 默认改为 true；`SetIcon` 现在同时同步原生窗口和当前自定义标题栏，`SetCustomTitleBar` 会继承创建时已有的窗口图标；`SetAppIcon` 复用 `SetIcon` 后再补窗口类图标。自定义图标/标题不再需要应用额外调用可见性开关。
- **菜单栏默认位置**：`menuBarInTitleBar_` 默认改为 false；标题默认可见时菜单栏默认在标题栏下方，只有显式请求且隐藏标题文字时才叠加到标题栏。
- **数据视图列宽缓存**：`TableView`/`TreeView` 的 `SetColumnWidth` 现在同时 `InvalidateCache()`，避免列宽变化后重画旧表头缓存。
- **ColumnBox 弹性高度 / 换行标签**：`FillHeight`/权重子元素在 Arrange 阶段改用 Measure 分配后的高度，而不是控件默认 `height_`（如 `ListView` 默认 200）；固定宽度的换行 `Label` 在 Arrange 时按最终宽度计算高度（新增 `UIElement::MeasureHeightForWidth`，`Label` 覆盖），避免窗口改变宽度后状态行按旧行数分配、被下方列表裁掉。缩小文件占用/流管理对话框时，列表也不会用默认高度压住上方的状态标签和下方的选择信息。
- **回归测试**：新增 headless 覆盖层命中、Card 默认无悬停动画、TableView 列宽调整和标题文字默认值检查；x64 / x86 Release + ZufyUIDebugger 构建与全量自检通过。

### 2026-11-20 — PageHost 动画与指针取消修复（v1.29.1）
- **PageHost 反向过渡**：EaseOut 反向进度改回 `1 - cbrt(EasedProgress())`，修复反向瞬间跳动。
- **PageHost 命中测试**：动画期间先按页面的 `GetChildRenderTransform` 反向平移坐标再命中，悬停/点击/右键不再落到未移动的旧位置。
- **PageHost 删除页**：`RemovePage` 在动画中会调整/取消 `fromIndex_`、`toIndex_`，不留下旧索引。
- **OnPointerCancel 接线**：`WM_CANCELMODE` / `WM_CAPTURECHANGED` 现在会取消 `pressedElement_`/`mouseCaptureElement_` 并清理捕获；OLE 拖出期间跳过，避免再次破坏文件拖出。
- **显示事件**：`Opening` / `Opened` 对菜单等 `WantDwmChrome()==false` 的窗口也会触发，`PresentationState` 正确进入 `Open`。
- **回归测试**：新增 PageHost 动画反向、动画中命中、动画中删除页的 headless 自检；`TODO.md` 基线更新到 `1.29.1`。
- **验证**：x64 / x86 Release + ZufyUIDebugger 构建与全量自检通过。

### 2026-11-20 — 指针/焦点反馈、窗口过渡与文档修复（v1.29.0）
- **指针 / 焦点 / 输入反馈**：新增 `SetPointerCursors` / `GetPointerCursorAt` / `OnPointerCancel`；完善 TextBox 焦点背景/边框、光标颜色/粗细、指示条和密码眼睛；ComboBox 支持键盘展开与上下选择；Slider 松手补齐最终坐标；ListView/TableView/TreeView、ScrollBar、Expander、SettingsList、NumberBox 补光标与取消状态。
- **布局 / 字体修正**：Expander、SettingsList、ChartBase/PieChart 继承有效字体；MenuBar 增加分数字形宽度余量；Button `FillWidth` Measure 修正；ListView 首次 Arrange 前的 `EnsureVisible` 延迟处理；标题栏激活标题色修正。
- **窗口过渡**：新增 `PresentationState`、`SetTransitionDurations`、`GetPresentationState`、`GetPresentationProgress`、`IsTransitionActive` 和 `DefaultWindowSetup`；普通窗口支持 DComp 淡入淡出，默认时长仍为 0，菜单自身的透明度动画不受影响。
- **菜单 / PageHost**：菜单点击回调改用 `QueueToUIThread`，避免在 WndProc 栈上析构菜单；PageHost 支持切换中途反向导航，并修正 EaseOut 反向进度计算。
- **文档**：修复第 8 章标题乱码、配套 README 链接和 4 处 API 文档乱码，重新生成中英文 API 文档。
- **验证**：x64 / x86 Release + ZufyUIDebugger 构建与全量自检通过。

### 2026-11-19 — 非阻塞 Present、高刷新帧节拍、私有字体与 UIA 生命周期（v1.28.0）
- **非阻塞 Present**：新增 `Window::SetNonBlockingPresent`（opt-in）。开启后 `Present1(0, DXGI_PRESENT_DO_NOT_WAIT)`；队列忙时由现有定时器/帧时钟重试最新帧，不阻塞 UI 线程、不空转。
- **高刷新帧节拍**：新增 `SetDisplayFramePacing` / `GetDisplayRefreshHz` 与 `ZufyUIFrameClock.h`。后台线程只做定时器 + `PostMessage`，布局、绘制、Present 仍在 UI 线程；默认关，菜单默认开。
- **菜单同步**：`MenuWindowBase` 默认同步非阻塞 Present 与帧节拍；`UseNonBlockingPresent` / `UseFramePacing` 是静态退避开关；隐藏、关闭、`WM_DESTROY` 与析构都会 `Stop()` 帧时钟。
- **私有字体**：`FontManager::SetAppFontCollection`；必须在任何 format/layout 之前安装，内部持有集合引用；菜单直接 `CreateTextFormat` 路径仍用系统字体。
- **UIA 生命周期**：根 provider 与子 provider 统一 `DetachElement + UiaDisconnectProvider`；`WM_DESTROY` 调用 `UiaReturnRawElementProvider(hwnd,0,0,nullptr)`；`UiaDisconnectProvider` 移出 `UiaMutex` 锁外；`SetRootLayout` / `SetAccessibilityEnabled(false)` 也统一回收。
- **Demo**：“窗口属性”页新增非阻塞 Present / 高刷新帧节拍开关；“弹窗行为”页覆盖位置、跟随、边界、关闭策略与事件日志。
- **验证**：x64 `7408` / x86 `7425` 自检通过。

### 2026-11-19 — 弹窗窗口行为（v1.27.3）
- **窗口位置**：新增 `Window::Placement`（系统默认 / 居中于 owner / 居中于屏幕），以及 `CenterOnOwner/CenterOnScreen`。
- **owner 跟随与移动边界**：新增 `SetFollowOwner` 和 `MoveBounds`（无限制 / owner 客户区 / 显示器工作区）。owner 移动时 owned 子窗口跟随并裁剪。
- **关闭策略**：新增 `CloseReason`、`RequestClose`、`ForceClose`、`Opening/Opened/CloseRequested/CloseAccepted/CloseCancelled`。支持禁用关闭、Esc 关闭、关闭拦截和强制关闭。
- **标题栏联动**：自定义标题栏的关闭按钮使用 `RequestClose(Caption)`；`BehaviorChanged` 同步 owner-client 下的最大化不可用状态。
- **弹窗首帧**：`RenderNowSync` 在首次 `Show` 时先推进布局并合成帧，减少弹窗首次显示空白。
- **知识产权**：弹窗行为适配自 **whrct22** 的 ZufyUI 分支（MIT，commit `33c9d7e`），详见 [THIRD_PARTY_NOTICES.md](https://github.com/zhc9968/ZufyUI/blob/master/THIRD_PARTY_NOTICES.md)。
- **验证**：x64/x86 Release + ZufyUIDebugger 构建通过，自检通过。

### 2026-11-14 — 稳定性、控件交互与全页面切换补丁（v1.27.2）
- **窗口裸指针/UIA 崩溃**：新增 `Window::ForgetElement`，统一清焦点、按下、捕获、悬停、tooltip、待重绘与 UIA provider 缓存；`UIElement::SetParent` 在脱离窗口时提前注销，`~UIElement` 继续兜底。UIA provider 释放前调用 `UiaDisconnectProvider`，修复 `ClearChildren()`/成员操作后的 AV 与 CFG `FAST_FAIL_GUARD_ICALL_CHECK_FAILURE`。
- **TreeView 列宽**：新增 `SetStretchLastColumn(bool)` / `GetStretchLastColumn()`（默认开）；内容总宽小于视口时把剩余宽度补给最后一列，修复单列树中文标签被 40px 最小列宽截成 `...`。
- **R7 选择一致性**：ListView `GetSelectedIndices` 现在包含 `selectedIndex_`；`SelectAll`/切换/Shift/框选都会发出多选信号；清空 API 会清理当前状态。TableView 新增 `SelectAll`，`GetSelected*` 包含当前单元格，清空/框选也会发信号。TreeView 多选模式下 `SetSelectedNode` 改为替换而不是累积。
- **ViewCore 脚手架**：新增 `viewcore::ScrollAxis/ScrollViewport`、`RecyclePool<T>` 和 `FetchFlow<Result>`；ListView 使用 `ScrollAxis` 管理垂直滚动状态，并支持 `SetItemProvider(count, fetch)` / `SetAsyncItemProvider(count, fetcher)` 虚拟文本；demo 用 20 万条伪随机数据做异步压力。
- **SplitView**：左右/上下分栏的展开按钮按分隔条方向自适应；空间不足时按钮仍显示但灰化、不可悬停/点击；新增 `SwitchToFirst/Second/Pane` 全页面滑动过渡（复用 PageHost 风格缓动），即使两侧最小尺寸放不下也完整播放，结束后提交折叠状态并发出 `ActivePaneChanged`。
- **异步任务**：新增 `RunAsync<T>` / `AsyncTask` / `AsyncCancelToken` / `AsyncProgress` / `AsyncOwner`；后台执行、协作取消、合并 UI 进度、UI 线程上的完成/失败/取消回调，以及弱 owner 过期后丢弃回调；补充基础、异常、取消、生命周期、1000 次取消/完成竞态和 1000 任务随机压力自检。
- **图像 / 窗口事件**：`Image::FromHBITMAP` 读取 32bpp DIB 像素并保留 alpha（可选预乘标志）；新增 `Window::SizeChanged` / `DpiChanged`；补多选和 HBITMAP alpha 自检。
- **SplitView 折叠/拖动**：统一 `ClampFirstLen`，修复最小宽度冲突、反向拖动与首尾空间不足展开；新增不足空间默认侧/自动折叠配置。
- **TrayIcon**：同时处理 NOTIFYICON_VERSION_4 与 v3 的 `WM_LBUTTONUP`/`WM_RBUTTONUP`/`WM_LBUTTONDBLCLK` 回退，修复托盘左键、右键、悬停无响应；新增 `SetClickImmediate`。
- **Drawer**：关闭完成时递归失效内容区布局并重绘，修复 overlay 外点击关闭后内容不刷新。
- **Card**：内容布局测量/摆放纳入子布局 margin，修复 Card → ColumnBox 首尾 margin 被忽略。
- **TextBox 密码框**：密码模式右侧增加矢量眼睛按钮，默认隐藏，点击切换明文/密文；新增 `TogglePasswordReveal`、`SetPasswordRevealButtonVisible` 等控制接口。
- **MessageBox**：先按内容计算尺寸并 `SetSize`，再禁用缩放，避免 `WM_GETMINMAXINFO` 把高度截断导致底部按钮被裁；测量宽度扣除 root margin。
- **验证**：x64 Release + ZufyUIDebugger 构建通过；297 项自检通过。

### 2026-10-31 — 菜单/标题栏/resize 修复与独立渲染线程停用（v1.27.1）
- **独立渲染线程**：停用并清理实验性 `ZUFYUI_RENDER_THREAD` 路径，保留稳定的单线程渲染与 VBLANK 帧同步代码；README/API 不再公开该实验特性。
- **右键菜单**：非 DWM chrome 弹出层跳过 DWM frame/圆角处理，设置为不圆角、无 DWM 边框，修复菜单周围多余边框。
- **顶部菜单栏**：菜单关闭时同时清理 `openIndex_` 与 `hoverIndex_`，避免菜单栏残留半截 hover/打开高亮。
- **标题栏**：`AdvanceFrame` 改用实际 `IsVisible()` 判断自定义标题栏；`SetTitleBarVisible(false)` 立即清标题栏高度并重新布局，修复隐藏标题栏或切回原生标题栏后菜单仍被下压。
- **resize**：`WM_SIZE` 调整交换链后同步提交一帧，拖拽期间 `Present1` 不等 vblank，避免布局已按新尺寸更新但画面仍是旧帧/透明。
- **验证**：x64 Release + ZufyUIDebugger 构建通过；280 项自检通过。

### 2026-10-29 — Win10 背景/边框、Snap、渲染驱动与 API 收敛（v1.27.0）
- **Windows 10 Acrylic**：在创建 `HostBackdropBrush` 前启用 `ACCENT_ENABLE_HOSTBACKDROP`，保留自定义模糊/饱和度/tint/噪点链；Win10 不再写 Win11 专属 DWM 属性，避免灰色半透明和边框阴影丢失。
- **自定义边框 / Snap**：Win10/Win11 都保留 `DwmExtendFrameIntoClientArea({1,1,1,1})`；`WM_SIZE` / `WM_WINDOWPOSCHANGED` / 背景重载后重新挂 frame 状态，修复 Win11 Snap 丢边框/阴影。
- **标题栏**：Win10 三件套字体按 `Segoe MDL2 Assets` 回退；最大化/还原按钮在系统 Snap、双击标题栏、Win+Up 等路径后主动刷新；拖动/缩放期间暂停 UI 动画更新，优先保证低性能设备跟手。
- **渲染驱动**：新增 `RenderDriver`、`SetRenderDriver()`、`GetActiveRenderDriver()`、`GetRenderDeviceName()`；`Auto` 硬件优先回退 WARP，demo 支持 `--warp` / `--gpu` 和首页底部重启切换，状态栏显示实际驱动/适配器。WARP 只改变应用内容渲染，DWM/Compositor 仍可能使用 GPU。
- **破坏性 API 收敛**：删除公开 `WindowCorner`、`SetWindowCorner()`、`GetWindowCorner()` 和 DSL `corner()`；Win10 保持直角，Win11 跟随 DWM，自定义圆角由用户自行调用 Win32 DWM API 并承担风险。
- **验证**：Win10/Win11 普通窗口、Snap 1/2、1/4、最大化/还原；x64 Release 构建通过，280 项自检通过。

### 2026-10-27 — 布局测量契约、UIA 生命周期修复、控件细化（v1.26.0）

- **布局 · 显式尺寸契约**：`GridLayout` 的显式宽高现在同时作为 cell 测量范围，不再出现“对外返回 260、内部按 274+ 排”的溢出；`RowBox/ColumnBox` 在有限主轴下给 Fill 子元素分配剩余空间；`Card/Page/ScrollViewer` 无内容时也尊重显式尺寸；`Button` 即使关闭 autoSize 也测量内容；`Label` 的显式宽度参与 Wrap 折行；`TabView` 的页签 Label 在 Measure 量宽、Arrange/Update 摆放；`ScrollViewer` 不在 Arrange 重测内容。
- **UIA · CFG 崩溃修复**：minidump 确认为 `c0000409` + `Subcode 0xA FAST_FAIL_GUARD_ICALL_CHECK_FAILURE`，不是 Stack Cookie/TDR。`UiaContexts` 改为共享 context，UIA context/provider 缓存统一递归锁；provider 不再保存裸 context；`ReleaseAccessibility`/`ForgetAccessibleElement` 与回调串行化；通知路径保证 provider 存活。用 100 轮 UIA 树遍历 + 300 次 `ElementFromPoint` 压力查询验证。
- **Expander**：初始折叠也测量一次 content；展开状态内容始终在 `childrenView_`，折叠再展开不再丢失；动画不再每帧 `SetHeight`/重复失效；内容裁剪至少留 4px bleed；修复首次展开文字偏右/下拉控件被裁。
- **ToggleSwitch**：点击改为松开时切换；按住左右拖动使 knob 跟随鼠标，按拖动进度切换；鼠标捕获；默认动画时长 0.18s。
- **Slider**：新增 `GetDisplayValue()`；普通拖动立即跟手，点击轨道和吸附才缓动到目标；保留 UIA RangeValue。
- **Demo**：布局压力测试页修复 Grid 高度/输入行宽度/标签折行；新增“全控件总览”页；HwndView 页内浮窗默认隐藏并可开关。
- **文档**：API 中英文同步（Grid/Expander/ToggleSwitch/Slider、UIA）；README 版本历史与功能说明；AGENTS 增加布局/UIA/动画/崩溃码事故教训。
- **验证**：x64 Release 构建通过；ZufyUI 自检 **280** 项通过；UIA 压力查询通过。

### 2026-10-25 — Drawer 侧边抽屉、临时键处理器、信号测试（v1.25.0）

- **新增 · `Drawer` 侧边抽屉**：左/右/上/下四方向 × Overlay / Push / Permanent 三模式。Overlay 使用圆角遮罩；Push 让内容让位；Permanent 常驻、无动画/遮罩、`Close` 无效。面板支持圆角、边框、真实外侧阴影（先画阴影，再用不透明面板背景盖住内层，边框最后绘制）。
- **新增 · `Window::AddKeyHandler / RemoveKeyHandler`**：临时窗口级键处理器，在 `OnWindowKeyDown` 之后、焦点元素之前调用；Drawer 打开时处理 Esc，关闭/detach/析构时移除。
- **新增 · Drawer Demo**：下拉选择左/右/上/下与模式、打开/关闭、面板顶部 X、搜索/类别/只看活动/结果计数/筛选列表；内容含 BarChart、Slider、Toggle、CheckBox、ListView。
- **改进 · `ScrollViewer` 出血**：内容裁剪出血从固定 1px 改为跟随内容 `GetBleed()`（默认 4px），避免抽屉内控件边框/阴影被裁掉。
- **工程 · 测试改名**：`tests/dsl_tests.cpp` → `tests/zufyui_tests.cpp`，`tools/run_dsl_tests.ps1` → `tools/run_tests.ps1`。
- **测试**：新增信号重入/槽异常/`NewThread` 弱引用保活/`UIThread` 取消、Drawer 布局/动画/遮罩/Push/Permanent/上下面；ZufyUI 自检 **213** 项。
- **Demo 默认背景**：启动 `Show()` 后再次应用 Acrylic，避免首次 DWM 应用不生效。
- **验证**：x64 Debug/Release、x86 Release 构建通过；自检 213 项通过。

### 2026-10-25 — 信号生命周期、接收者上下文、ConnectWeak（v1.24.0）

- **破坏性 · `ZSignal` 非移动**：删除 `ZSignal` 的移动构造/赋值；信号作为控件/窗口成员使用，不要放进可移动容器。旧代码若移动 `ZSignal` 会编译失败。
- **破坏性 · 成员函数指针连接**：`elem->Connect(sig, &Class::Method)` 不再支持；改用 `Connect(elem, sig, &Class::Method)`（编译期检查）或 `ConnectWeak(elem, sig, &Class::Method)`。
- **破坏性 · `Connection` 语义**：`disconnect()` 现在会逻辑取消已排队的 `UIThread` / `NewThread` 任务；不会中断已经执行中的槽。
- **修复 · 信号存活竞争**：`ConnectionState::alive` 改为原子；`disconnect` 在状态锁内执行内部移除回调，信号析构先 `kill()` 再释放；修复 `alive` 数据竞争和 check-then-call UAF。
- **修复 · 队列任务**：`UIThread` / `NewThread` 任务捕获连接状态，执行前检查存活；接收者析构或手动断开后不再执行。
- **新增 · 接收者上下文**：`ConnectionOwner` 基类；`UIElement` / `Window` 继承它。`elem->Connect(...)`、自由 `Connect(elem, ...)`、`sig.connect(elem, ...)` 的自动断开跟随接收者，而不是信号拥有者。
- **新增 · `ConnectWeak`**：弱引用接收者，槽第一个参数为 `T*` / `T&` 或成员函数指针；槽执行期间保活，对象已销毁则跳过。适用于 `NewThread` 或无法保证生命周期的场景。
- **改进**：`Window` 的 `ReloadAcrylic` / `ThemeChanged` / `ThemeReapply` 三条全局连接改走 `Window::ConnectionGroup`；删除手工 `Connection` 成员。`ConnectionGroup::size()` 只统计存活连接，并定期清理已断开弱引用。
- **范围**：`Menu` / `MenuItem` / `Timer` 仍使用 `signal.connect`，不自动断开。
- **测试**：ZufyUI 自检 140 → **175** 项；新增接收者析构断开、自由 `Connect`、`ConnectWeak`、`Connection` 拷贝/移动、信号先析构、重入、槽异常、`NewThread` 弱引用保活、`UIThread` 取消等回归。
- **验证**：x64 Debug/Release、x86 Debug 构建通过；DSL 175 项通过。x86 Release 本轮未重跑。

### 2026-10-23 — Button 富文本/下拉、SetBackdrop 修复、ListView 除零（v1.23.3）

- **新增 · Button 富文本 / 自定义内容**：内部 `Label` 现在是真正的子元素，`GetLabel()->AddChild(...)` 会正常布局/合成/绘制；新增 `SetContent(shared_ptr<UIElement>)` / `ClearContent()`，可整体替换按钮内容。
- **新增 · Button 下拉 2×2**：`SetDropWriteBack(bool)` × `SetDropOpenOnClick(bool)`。按钮点击**始终触发 `Clicked`**；开菜单时先回调再弹菜单。菜单为**单选**（上次选中项有标记），选中触发 `DropSelected(index)`，可 `GetDropSelectedIndex/GetDropSelectedText` 读取；`SetDropItems` 建文字列表，`SetDropMenu` 接自定义菜单，`ShowDropMenu()` 可在 `DropOpenOnClick=false` 时手动打开。菜单只在按钮下方弹出，不弹 MessageBox。
- **修复（下拉菜单位置）**：`GetDpiScale()` 返回 96/144（不是 1.0/1.5）；旧乘法会把菜单送到屏幕右下角。除以 96 后菜单会落在按钮下方，demo 的 split 点击也不再弹 MessageBox。
- **修复 · `SetBackdrop`**：未显式设置 tint 时，`SetBackdrop(Acrylic/Mica)` 不再使用不透明白色叠加层（旧默认 `backdropFollowAlpha_=0xFF` 会盖住系统材质）；`None` 仍保持默认不透明白；显式 tint（含 alpha）保持不变。新增 `GetBackdropColor()` 便于诊断。
- **修复 · `ListView`**：`SetItemHeight` 夹到 ≥1px；`Draw` / 命中测试补行高 >0 防御，避免 `SetItemHeight(0)` 的浮点除零与 `int` 转换 UB。
- **文档/清理**：`HwndView` 注释补跨进程 `SetParent` 的输入队列/消息阻止/间歇不稳定风险；删除 `WM_ACTIVATE` 冗余判断；`ZDataViewer.h` 显式包含 `<cstring>`；移除 demo 空 `ScrollChanged` 回调。
- **demo**：按钮页新增富文本按钮与 split button 示例。

### 2026-10-22 — Debug 构建补 `/bigobj`（v1.23.2）

- **构建**：`ZufyUI.vcxproj` / `ZufyUIDebugger.vcxproj` 的 **Debug|Win32** 与 **Debug|x64** 补 `/bigobj`（Release 已有）。全量 Debug 构建此前会在 `ZufyUI.cpp` / `ZufyUIDebugger.cpp` 报 `C1128: 节数超过对象文件格式限制`。
- **验证**：Release / Debug × x64 / x86 的 demo + Debugger + ZufyUI 自检全部通过。
- **文档**：README / AGENTS / API 补充“纯 ASCII 导出”与编码要求；`dist/ascii` 已加入 `.gitignore`，不会提交。

### 2026-10-22 — PageHost 页面测量 + 文档 / 工程整理（v1.23.1）

- **修复（布局 / 命中）**：`PageHost` 此前只 `Arrange` 页面、**从不 `Measure` 页面**，而 `Page::Arrange` 仅在“尺寸变化”时补测。页面内元素由隐藏变为可见（典型：选择下拉后 `SetVisible(true)` 的 `Expander` 卡片）时，脏的 measure 传不到页面 → 新显示元素的 `desiredSize/arrangedRect` 为 0 → 画面能画出来却没有边框、`HitTest` 命中失败，必须手动改变一次窗口大小才恢复。现 `PageHost::MeasureOverride` 测量所有页面；未变脏的页面命中 `Measure` 缓存，不增加重复测量。
- **文档**：README 首屏改为“定位 + 差异点 + Release + 截图 + 单行实验提示”；完整功能总览折叠；新增 Issue/PR 模板；文档源移至 `docs/src/` 并新增 `docs/README.md`；中英文首屏对齐。
- **工程**：`ZufyUIDebugger` 收入本仓库并加入解决方案；`tools/build.ps1` / `run_tests.ps1` 通过 `vswhere` 自动定位 VS（不再写死路径），并修正 x86→Win32 输出路径；新增 `tools/export_ascii.py`（纯 ASCII 分发，无 BOM）、`tools/build_docs.py`（ZufyUI 专用文档包装）、`tools/make_icon.py`（图标生成：`docs/icon.*` + 应用图标 `ZufyUI.ico` / `small.ico`）。
- **文档工具**：通用 `md2html` 移除 ZufyUI 专用版本探测，改为 `--var KEY=VALUE`；新增 `--icon` favicon；ZufyUI 的版本注入/图标改由 `tools/build_docs.py` 负责。
- **仓库卫生**：`TODO.md` 不再随仓库发布（已移出索引并加入 `.gitignore`）；`dist/` 构建产物忽略。

### 2026-10-13 — 原生窗口宿主、外部视觉挂载、浮窗同步/性能、NumberBox 错误态、数据视图填充（v1.23.0）

- **新增**：`ZufyUIHwndView.h`（`HwndView`）——把 WebView2 HWND controller / 摄像头 / 第三方控件 / 进程外窗口嵌进布局。宿主为顶层 owned 弹窗，外部 HWND 以 `WS_CHILD` 嵌入（可跨进程）；移动宿主时子窗口由系统一起走；裁剪 = 宿主客户区 + `SetWindowRgn`（元素矩形 ∩ 主窗口 ∩ 祖先 `GetClipRect`）。
- **新增**：`Window::CreateExternalVisual / SetExternalVisualBounds / RemoveExternalVisual`（WinRT `ContainerVisual` 挂到根视觉，供 WebView2 CompositionController / 视频）；`Window::AddOverlaySync / RemoveOverlaySync / SyncOverlays`（浮窗统一同步）。
- **性能**：浮窗同步改为窗口级单点（`WM_MOVE/WM_SIZE/WM_DPICHANGED` 即时 + 共享 16ms 兜底），去掉每实例定时器；缓存 DPI/客户区；跳过冗余 `SetWindowPos`、按变化带 `SWP_NOSIZE/NOMOVE`；demo 全色图缓存 DIB。
- **修复（NumberBox）**：合法数值清除空文本错误态；`ResetToDefault` 通知后强制清错误；步进/清除按钮按下即触发（不再二次判定矩形）。
- **修复（数据视图）**：`ListView`/`TableView`/`TreeView` 的 `MeasureOverride` 认 `SetFillWidth/SetFillHeight`。
- **demo**：新增「原生HWND」页（GDI 全色图 + 多布局 + 进程外 `--outproc` 窗口托管）。

### 2026-10-13 — Tier 0 修复：布局溢出/对齐、IME、无障碍、外观/工程（v1.22.1）

- **修复（布局）**：`RowBox`/`ColumnBox` 里子元素 `base` 未夹到 min/max → 带 `SetMinWidth/Height` 的子元素把多余空间错误分给拉伸兄弟、整行/列溢出（滑条超出卡片就是这个）。现 `base` 先 `clamp(base,min,max)`。
- **行为**：`ColumnBox`/`RowBox`/`GridLayout` **不再缩小内容**，空间不足即溢出、交给外层 `ScrollViewer`。
- **修复（对齐）**：`GridLayout` 的 `SetHorizontalAlignment/SetVerticalAlignment` 判据写错（`.empty()` 恒假）→ 永不生效；改为“全为 0”判断，`Center/End` 生效。
- **修复（文本/IME）**：`TextBox`/`TextEdit` 合并 **UTF-16 代理对**（emoji/超 BMP）整段插入，光标/退格/删除跨整对；**失焦时**控件清自身组合态 + `Window::ResetImeState()` 取消程序侧 IME 组合。`SetImeEnabled(false)` 也清组合态。
- **修复（无障碍）**：`GetAutomationIdOrAuto()` 改**每窗口**计数（不再跨窗口撞号）；`ElementProviderFromPoint` 先子后父下潜到最深命中。
- **修复**：数据视图项/单元格 `bleedY` 读元素自身 `GetBleed()`；`indicatorY_` 初始化 `-1`（首帧指示条就位）；焦点框用 `ThemeRole::FocusRing` + `Theme::cornerRadius`；`WM_NCHITTEST` 里标题栏按钮优先于缩放边框（Snap Layouts 可弹）。
- **工程**：`pch.h` 不再含库头；新增 `UIElement::MarkUserColor()`；删死代码 `ListView::FindEnabledFrom`。
- **文档**：`docs/API.md`/`API.en.md` 版本摘录、`docs/pitfalls.md`、`AGENTS.md` 同步。


### 2026-10-12 — API 债整理（P0~P3）：`.with` 可用性、无歧义工厂、RAII 主题钩子、整页滚动（v1.22.0）

- **破坏性 · 带默认参数的成员函数拆成无默认参数重载**（让 `.with()` 真正可用）：`TreeView::SetCheckable(bool)` + `SetCheckableShallow(bool)`；`SetNodeCheckable` + `SetNodeCheckableRecursive`；`SetNodeEnabled` + `SetNodeEnabledRecursive`；`SetNodeCheckState` + `SetNodeCheckStateFull`；`ListView::AddItem(text)` 与富项 **`AddItemWidget(shared_ptr<Label>)`**；`RadioGroup::AddItem` / **`AddItemSelected`** / `AddButton` / **`AddButtonSelected`**；`Menu::AddCheckItem` / **`AddCheckItemCb`** / **`AddCheckItemRadio`**。
- **新增 · 同名 dsl 工厂无歧义别名**：`make_slider` / `make_card` / `make_page` / `make_menu` / `make_menu_bar` / `make_status_bar` / `make_radio_group` / `make_scroll_bar` / `make_expander`（避开 `using namespace` 同时命中两类时的 C2872）。
- **新增 · `Page::SetScrollableContent(content)`**：一行把整页内容套进 `ScrollViewer` + 边距。
- **新增 · `ThemeManager::RegisterHook`/`RegisterSubtreeApplier` 返回 RAII `HookHandle`**（析构自动断开）；库内部固定钩子改用 `RegisterHookPermanent`。
- **新增 · `docs/pitfalls.md`**（易错点总表）；`AGENTS.md` 增补「链式构造 / API 约定」。
- **修复**：`MessageBox`（及模态框）**首次点击穿透**（`RunModal` 进入前 `ReleaseCapture`）；`ScrollViewer` **滚动链**（到边界不再吞滚轮）；`SplitView` **展开无缓动 + 小按钮跳侧**。
- **文档**：`docs/API.md`/`API.en.md` 同步（版本摘录、`make_*`、`SetScrollableContent`、`HookHandle`、`AddItemWidget` 等）。


### 2026-10-12 — 反馈批次：SplitView 折叠、一批渲染/布局修复、demo 首页与菜单状态栏（v1.21.0）

- **新增 · SplitView 折叠**：把分隔条拖到**距某侧边缘阈值内**，该侧内容**上方**先浮出半透明强调色覆盖层 + 指向折叠方向的箭头（alpha 渐入渐出，**此时不改内容**）；**松手**才真正折叠（该侧尺寸带缓动变为 0）。折叠后该侧边缘出现小按钮（圆角浅灰 + 指向展开方向的箭头 + 悬停缓动），点击后带缓动展开到**最小极限值**。`SetCollapseEnabled(false)` 可整体关闭；新增 `CollapsedChanged(int)` 信号与 `CollapseFirst/CollapseSecond/Expand/IsFirstCollapsed/IsSecondCollapsed` 等。
- **新增 · 动画口径统一**：`detail::EaseOutCubic`/`EaseInOutCubic`（时长驱动，到点精确结束）。`ToggleSwitch` 改为 ease-in-out（`DefaultAnimationDuration=0.25s`，并修"点击/键盘绕过 `SetOn` 导致动画不启动 = 瞬间开关"）；`ProgressBar` 数值加缓动（`DefaultValueAnimDuration=0.22s`）。
- **修复 · 渲染**：`Card` 悬停闪出蓝色边框（主题给卡片设了 hover 边框色，卡片本无此行为）；`ProgressBar` 拉伸后内填充圆角与外框对不上（轨道/裁剪/边框仍在用构造时的高度）。
- **修复 · 布局**：`Button` 文案有空间却被省略号裁掉（宽度恒为 `DefaultWidth`，现按文案撑开，可用 `AutoSizeToText(false)` 关闭）。
- **修复 · 图表**：`PieChart` 的 `zoom_` 遮蔽了 `ChartBase::zoom_` 导致 **Ctrl+滚轮缩放无效**（现由饼图自己处理）；滚轮平移"画面不动"（平移路径缺 `SyncScrollPositions()`）。语义明确为 **Ctrl+滚轮 = 缩放 / 普通滚轮 = 只平移**。
- **文档**：补充"`ColumnBox` 会把无显式宽度的子元素按可用宽摆（横向不吃拉伸权值）→ 卡片想按内容收窄要放进 `Row`"、"`SettingsList` 放进 `Card` 自带 `GridLayout` 会退化成 0 宽"两条易错点；`ThemeRole::Shadow`（枚举末尾追加）+ `Window::SetBackdrop(Backdrop)` 跟随主题。
- **demo**：新增**首页**（设置卡片式导航，点击跳转对应页）；**多窗口页**改为 7 张可折叠卡片；**菜单栏**扩到 6 个菜单（含跳转页面/背景层/窗口尺寸/帧率上限等真改状态的子菜单）；**状态栏**改为 5 个实时面板（页面/主题/背景/DPI·客户区/窗口状态，随主题切换与窗口信号刷新）；全部 `MessageBoxW` 换成库自带 `MessageBox` 并补齐按钮点击反馈；抽掉重复样板（`section` 14 份、`accent` 7 份、Scroll 包装 14 处 → 3 个共用助手）。
- **自检**：`tests/zufyui_tests.cpp` 62 → **85** 项断言（含本批修复的回归断言）。

### 2026-10-11 — DSL 完善 + 一键构建脚本 + 空值/自洽修复（v1.20.0）

- **DSL**：`root()` 改为接受**任意 `Layout` 子类**（`Row`/`Grid` 原先因 `Ref` → `shared_ptr<Layout>` 需要两次用户定义转换而**编译不过**）；`add()` 按容器真实接口分派；`GridLayout` 新增 `Cell(row,col,child[,rowSpan,colSpan])` 坐标；新增 `apply()`/`Wrap()`、一批布局/尺寸/权重/配色/间距/对齐快捷，以及 `RadioGroup()`/`ScrollBar()`/`Glyph()` 工厂与数据视图、菜单构建糖。
- **DSL**：`WindowApp::run()` 补上 `Show()`（`Window::Create` 本身不显示窗口，原实现会跑一个没有窗口的消息循环）；新增 `hidden/minSize/position/frameRateLimit/theme/useAppTheme/dropTarget/icon/titleBarVisible/showTitleText/menuBarInTitleBar` 与窗口信号 `on<&Window::Closed>`；`WindowApp` 改为可移动。
- **修复**：`ColumnBox`/`RowBox`/`GridLayout::AddChild` 补**空值守卫**（DSL 的 variadic 转发可能送来 `nullptr`）。
- **修复**：`ZufyUIWindowTool.h` 补 `#include "ZufyUIWidgets.h"` —— 它用到 `Label`/`Button` 却一直依赖调用方先包含。
- **工程**：新增 `tools/build.ps1`（一键：**构建前自动补 BOM** → 杀占用进程 → 构建 demo + `ZufyUIDebugger` → 跑自检）、`tools/ensure_bom.ps1`（BOM 守卫）、`tests/zufyui_tests.cpp` + `tools/run_tests.ps1`（47 项断言，不建窗口，可命令行 / CI 直接跑）。

### 2026-10-11 — 主题系统 + 链式构造 DSL + 卡片/拖放控件 + 一批修复（v1.18.1 → v1.19.7）

- **v1.19.0**：图表 `ZufyUICharts.h`（`BarChart`/`LineChart`/`PieChart`）；`TextEdit` 多行编辑器；拖放 `ZufyUIDragDrop.h` + 卡片控件 `Expander`/`SettingsList`；`ComboBox` 旋转箭头。
- **v1.19.1**：`TextEdit` 撤销/重做标准方案（还原选区/光标）；拖放修复（落点光标、保留源选区）；`ScrollViewer` 按视口宽度测量 + 1px 出血；`Label::SetImageFit`（移除独立 `ImageView`）。
- **v1.19.2**：`MenuBar` 顶部菜单栏 + `StatusBar` 底部状态栏（默认叠在自定义标题栏上）。
- **v1.19.3**：**主题系统**（`Theme`/`ThemeRole`/`ThemeManager`；浅/深/高对比度；跟随系统深浅色与强调色；实例显式设色优先）；`UIZSignals::ThemeChanged`/`ThemeReapply`。
- **v1.19.4**：**链式构造 DSL**（`ZufyUIDsl.h`）；修复 `CheckBox` 带标签被裁；`ListView/TableView` 缓存判据收敛为单一签名 `ChildrenSig()`；`ChartBase` fill 回退。
- **v1.19.5**：DSL 增强——`dsl::App()` 窗口构建器 + SFINAE 控件糖 + 图表组合。
- **v1.19.6**：修复 `ListView` 按钮模式勾选框命中偏 4px、`Label` 换行漏算子控件宽度；版本号单一来源（生成器注入 `{{ZUFYUI_VERSION}}`）+ 文档清理。
- **v1.19.7**：审计修复一批（图表滚动条占位、NumberBox 滚轮、动画集合悬垂、`Menu::ShowAt` 异常、布局 spacing、数据视图释放子 Label、IME 关联等）；新增 `TODO.md` 合并原计划文件。

### 2026-10-06 — 文档与配图更新（v1.18.1）

- 重截并更新 README「快速开始」配图（`quickstart` / 背景 / 自定义标题栏 / 总览）。
- README 第 3 步示例补上云母背景（`SetBackdrop(Backdrop::Mica, ...)`），让自定义标题栏更明显。
- 新增 `docs/diagrams/`：截图程序 `screenshots.cpp` + 配图清单（含文字版“示意图”，尽量不画图）。
- 库版本宏更新为 `1.18.1`。

- 版本 **1.18.0 → 1.18.1**。

### 2026-10-05 — 图表控件（BarChart/LineChart/PieChart）+ 多行编辑器 TextEdit + 修复与文档重整（v1.18.0）

**新增：图表（新头文件 `ZufyUICharts.h`）**
- `ChartBase`：数据/多系列、Nice 刻度、类别轴、网格、图例、调色板、内部滚动条、吸附轴、Ctrl 缩放、拖动平移、进场动画、水平/竖直参考线；`UpdateSeriesValues` 实时更新**不重播**进场动画。
- `BarChart`：分组 / 堆叠 / 百分比堆叠 / 重叠、**横向方向**、每柱配色、选中高亮、描边、圆角；`SetFitPlotSize` 让值轴铺满控件。
- `LineChart`：直线 / 平滑 / 虚线、标记点、面积填充（基线夹在可见范围内）、悬停/点击。
- `PieChart`：饼图/环形、标签+引导线、图例、悬停弹出、整圆扫入动画、**滚轮缩放**（`SetZoom`）。
- 详见 API「图表」章。

**新增：多行编辑器 `TextEdit`（`ZufyUIWidgets.h`）**
- `QPlainTextEdit` 风格：行号、换行（`WrapMode`）、Tab 缩进、跨行选择、剪贴板、撤销/重做、查找、只读富文本（`TextRun`）；自动伸缩内部滚动条；IME 候选框定位；`UseCache()=false`。
- 基类新增 `UIElement::AcceptsTab()`（多行编辑器吞 Tab 做缩进，而非切换焦点）。

**修复**
- **高频切页内存抖动增长**：`PageHost` 隐藏页缓存改**延迟释放**（隐藏约 1.2s 后才释放、整棵子树递归；期间切回复用），不再“建位图→删位图”抖动式增长。新增 `UIElement::ReleaseDeviceResourcesRecursive()`。
- **滚动条扩张/收缩时视图不刷新**：`ScrollBar` 动画进度变化时同时重画宿主。
- **空闲 2 秒等待缩小期间折线图不刷新**：不再把“空闲缩小倒计时”当作活跃动画（否则整窗被顶进动画模式、数据重绘不落屏）；空闲缩小改为惰性（到点后由下一帧触发）。
- **`ScrollViewer` 离屏缓存**：改为 `UseCache()=false`（内容常变/可滚动，缓存无益且占大位图）；`SetUseCache(false)` 现在会立即释放已有位图。
- `Snap` 的 DPI 上下文在 UI 线程也设置（`Window::Create` / `WM_DPICHANGED`），修非 100% DPI 下命中测试与渲染吸附不一致。
- `ZSignal::Fire` 异常安全（RAII 守卫）；`TextBox` shift+点击自锚点扩展；`TextEdit::SetCursorImpl` 去重复语句；`Slider` 0 宽 NaN 守卫；`ListView` 池标签宽度变化重测（修省略号错位）。

**文档**
- **API 文档按“使用分类”重整**（中英）：新增「图表」「无障碍与调试通道」「版本变化摘录」「易错点总表」「附录」等；全文加入 **`易错`** 与 **`版本`** 标注。

- 版本 **1.17.0 → 1.18.0**。

### 2026-10-04 — UIA 无障碍 + 外部调试通道 + 布局拉伸权值 + 若干修复（v1.17.0）

**无障碍（UI Automation，`ZufyUIWindowTool.h`，默认开启）**
- `Window::SetAccessibilityEnabled`（默认 true）：窗口经 `WM_GETOBJECT` 暴露 UIA provider（`IRawElementProviderSimple/Fragment/FragmentRoot`）。
- `UIElement` 无障碍 API：`SetAccessibleName/Description/AutomationId/Role`、`GetAccessibleName/Role`、`GetAccessibleChildren`、`IsAccessibilityIgnored`、`GetAutomationIdOrAuto()`（未设时自动 `e{n}`）。
- 控件按角色暴露 Pattern（Invoke / Toggle / Value / RangeValue / ExpandCollapse）；`AccessibilityNotify*` 主动上报；`SetText/SetChecked/SetOn` 已自动上报属性变化。`AccessibleRole` 枚举。
- `Window::GetFocusedElement/GetHoveredElement/GetPressedElement/FocusElement/HitTestElementDIP/ForgetAccessibleElement`。

**外部调试 / 自动化通道（`ZufyUIWindowTool.h`，默认关闭）**
- `ZufyUI::SetDebugEnabled(bool)` / `IsDebugEnabled()`：开启后目标窗口响应 `WM_COPYDATA`（`dwData = 0x5A554631`），回包发回 `wParam`。库**不做文件读写**，只返回当前帧信息。
- 命令：`1 Ping / 2 ListWindows / 3 GetFrameStats / 4 GetElementTree / 5 ForceRepaint / 6 SetElementText / 7 InvokeElement / 8 FocusElement / 9 GetElementInfo / 10 GetElementAt / 11 Highlight / 12 ClearHighlight / 13 GetErrors / 14 ClearErrors / 15~18 Top-N（重绘/布局/缓存/绘制）/ 19 ResetCounters / 20 SetVisible / 21 SetMargin / 22 SetHighlightColor`；高亮框颜色可配（默认绿）。

**布局拉伸权值**
- `ColumnBox` / `RowBox` 按子元素**拉伸权值**分配剩余空间（`SetVerticalStretchWeight` / `SetHorizontalStretchWeight`，或 `SetFillHeight` / `SetFillWidth` 参与）；不再用类型默认权值判定。

**其它**
- 省略文本自动 ToolTip：`Label`（Ellipsis 截断时）悬停显示完整文本，`Button` 委托内部 Label。
- 自定义标题栏：`CaptionButton::Kind::Pin`（客户端可切换按钮，置顶）+ `TitleBar::AddCustomButton`。
- `TreeView`：`TreeNode::bgColor` 行背景色 + `GetScrollOffsetY/SetScrollOffsetY`。
- `Window::DefaultBackdropColor` 默认纯白（`0xFFFFFFFF`）。

- 版本 **1.16.0 → 1.17.0**。

### 2026-10-03 — 渲染线程默认关闭 + 系统对话框（文件/文件夹/颜色）+ 稳定性修复（v1.16.0）

**独立渲染线程改为默认关闭**
- `ZUFYUI_RENDER_THREAD` 默认 **`0`**（单线程 `WM_PAINT`，稳定）；该机制目前**不稳定、bug 较多**（弹窗空白、悬停/hover 与嵌套页面切换延迟、大数据量偶发崩溃等），**不建议开启**；仅在确需 vblank 级顺滑且能承担调试成本时置 `1` 试用。README / API 文档已注明。

**新增系统对话框（`ZufyUIWindowTool.h`）**
- **文件/文件夹**：`FileDialog`（新版 `IFileOpenDialog` / `IFileSaveDialog`）——支持**类型过滤**（`FileFilter` 多组）、**多选**、**选文件夹**、**另存为**、初始目录 / 默认名 / 默认扩展名；`Open` / `OpenFiles` / `PickFolders` / `Save` + `*One` 便捷版 + `FilterLabels`。
- **颜色**：`ColorDialog::Pick(owner, initial, opts)`（`ChooseColor`），支持预置自定义色。
- **可选宏** `ZUFYUI_ENABLE_COMCTL_V6`：定义后本库注入 Common Controls v6 的 manifest 依赖（`ChooseColor` / `MessageBox` 等主题化）；因 manifest 是**应用级**的，**默认不开**，由应用自行决定。

**稳定性 / 正确性修复**
- 渲染线程结构修复：`Present1` 移出 `renderLock_`（`gpuLock_` 护交换链/设备资源）；`PageHost` 过渡态 / `pages_` 变更统一加锁；弹窗首次显示 `RenderNowSync` 同步出帧；新增库内错误信号 `UIZSignals::Error`（菜单/窗口/合成后端创建失败会上报，不再静默）。
- **光标**：新增"期望光标"跟踪，`WM_SETCURSOR` 按悬停元素回设，修控件自设光标被反复重置导致的闪烁。
- **悬停穿透**：有菜单打开或模态屏蔽时，主窗口元素不再悬停。
- **TreeView 首列**：空间不足时依次隐藏 图标 / 勾选 / 三角，并把文字起点压回列内、文本以**省略号**显示（不再整条消失）。
- **TrayIcon**：回调消息号不再与 `WM_RENDER_TICK` 撞号；`MenuWindow` 创建失败不再静默。

- 版本 **1.15.0 → 1.16.0**。

### 2026-10-03 — 数据视图虚拟化 + 跨线程并发收口（v1.15.0）

**数据视图（ListView / TableView / TreeView）虚拟化**
- 改为**按视口虚拟化**：只对可见行创建 / 布局 / 绘制单元格（池化复用 Label），**百万级数据**不再因行数爆炸。`ListView` / `TableView` 新增：
  - **隐藏**：`SetItemHidden` / `IsItemHidden` / `ClearHidden`；
  - **筛选**：`SetFilter(pred)`（谓词按源行号）/ `ClearFilter`；
  - **可见序排序**：`SetViewComparator` + `SortView` / `ClearViewSort`；
  - **两套坐标**：`VisibleCount` / `SourceOfVisible` / `VisibleOfSource` / `TextAtVisible` / `SetSelectedVisible` / `GetSelectedVisible`（可见序），其余既有 API 一律**源行号**。
- `ListView` 数据 API 统一为 **`*Item*`**（`SetItemCount` / `SetItem` / `AddItem` / `SetItemHidden` / `SetItemToolTip` / `GetItemText` 等），移除重复的 `*Row*`。
- `TreeView`：新增 **`BeginUpdate` / `EndUpdate`**（批量重建可见列表，消除逐个 `AddRoot/AddChild` 的 O(N²)）、**`SetNodeText` / `GetNodeText`**（按列写文本，空列自动补 Label）、**`SetNodeTooltip` / `GetNodeTooltip`**。
- **`GetChildren` 纯读化**：所有容器的子元素列表统一在「更新阶段」由 `RefreshChildren()` 重建，`GetChildren()` 只读——render 线程不再于渲染期改元素树。

**跨线程并发收口（独立渲染线程 架构 B）**
- **窗口析构 UAF 根治**：引入脱离 `this` 内存的**生存令牌**（`alive` + `inFlight`）；render 线程批处理前先 pin，析构置 `alive=false` 并**等 `inFlight` 归零**（`condition_variable`，不烧 CPU）后才拆卸。
- `ComboBox` / `TabView` / `TreeView` 等**输入与数据变更**统一持 `renderLock_`；补 `Window::OnMouseUp` 锁（修 `UpdateHover → OnMouseEnter/Leave` 的 hover 动画字段竞态）。
- `g_imageDeviceEpoch` / `frameRateLimit_` / `windowId_` 改**原子**；`AppCore` 窗口注册表加 `shared_mutex`；`WM_SIZE` resize 请求打包成 64 位原子；`~UIElement` 从待重绘集合反注册；字体缓存改**事件驱动**（`GetFontFormat` 快路径无锁，不再每帧拷贝 `wstring`）；`ComboBox::overlayConn_` 断连改由 UI 线程执行。
- **丢帧修复**：`renderRequested_` 在帧处理完后清除，并补偿一次唤醒，消除「去抖窗口丢唤醒 → 多等一帧到 WM_TIMER」。

**ComboBox 修复**
- 下拉**几何统一**（`UpdateListGeometry`，UI 与 render 共用）：命中区 / 箭头方向不再用「上一帧」的值。
- **禁用状态跨过滤持久**（内部按源索引存储）；新增源索引选中 API `SetSelectedSourceIndex` / `GetSelectedSourceIndex` / `SourceIndexOf`。

**其它修复**
- `TreeView`：`Clear()` 清可见索引映射；`GetNodeAtY` 表头不再误判；`VK_UP/DOWN` 首末回绕；列布局改用版本号判断（不再每帧算列签名）；`rootDecorated_=false` 时根节点箭头与命中区保持一致。
- `TabView`：`AddTab/InsertTab/RemoveTab/ClearTabs` 在选中变化时补发 `SelectionChanged`。
- `TextBox::Copy/Paste` 用所属窗口 `HWND` 打开剪贴板。

- 版本 **1.14.2 → 1.15.0**。

### 2026-10-02 — 修复 A1「双驱动」占用翻倍 + A3 帧率上限（v1.14.2）

- **修复（关键）**：A1 的 vblank tick 与旧的 `WM_TIMER → HasRenderWork → InvalidateRect → WM_PAINT` 在动画期间**同时驱动**，各触发一次 `AdvanceFrame + RequestRender` → **每 vblank 可能出两帧 → GPU/CPU 翻倍**（这就是"稳了但更耗"的根因）。现**动画期间 `WM_TIMER` 让位给 tick，不再插 `InvalidateRect`**；非动画期（tooltip / 标题轮询 / 一次性重绘）仍走 `WM_PAINT`。
- **A3 帧率上限**：`Window::SetFrameRateLimit(fps)` / `GetFrameRateLimit()`，静态 `Window::SetDefaultFrameRateLimit(fps)` / `GetDefaultFrameRateLimit()`。**`0` 或未设 = 跟随显示器刷新（默认，不改变现状）**；`>0` 限制动画平均出帧率。实现用 `detail::NowMs()`（QPC 单调毫秒）+ `detail::PreciseSleepMs()`（高精度 waitable timer，不可用退化 `Sleep`），在合成前补齐间隔。demo 加了 `win.SetFrameRateLimit(0);`（改成 `60` 即可测降占用）。
- 版本 **1.14.1 → 1.14.2**。

### 2026-10-02 — A1 帧节拍：动画续帧去 WM_PAINT 往返（消 120/60 抖动）+ 恢复不定态 ProgressRing 演示（v1.14.1）

- **A1 帧节拍（`ZUFYUI_VBLANK_CLOCK`，默认 1）**：动画续帧不再走 `ContinueFrame → InvalidateRect → WM_PAINT`——WM_PAINT 只在队列无更高优先级消息时才合成，会被输入消息推迟，**帧开始时刻方差大 → `120↔60` 抖动**；改为渲染线程直接 `PostMessage(WM_RENDER_TICK)` 让 UI 线程跑 `AdvanceFrame()`（从 `OnPaint` 抽出的「布局 + 动画 + 收集活跃动画」），并用 `frameTickPending_` 去抖防积压。置 0 回退 v1.14.0 行为。
- 抽出 `Window::AdvanceFrame()`，`WM_PAINT` 与新的 tick 共用；`DwmFlush` 节拍不变（present 仍对齐 vblank）。
- **恢复 demo「新控件B」页的不定态 `ProgressRing`（持续旋转）**——v1.14.0 阶段 0 误删（那是功能演示，不是临时诊断件）。
- 版本 **1.14.0 → 1.14.1**。

### 2026-10-02 — 独立渲染线程（架构 B）+ 悬停重绘优化（v1.14.0）

**独立渲染线程（架构 B）**
- **渲染从 UI 线程剥离**：新增进程级 render 线程负责**合成 / `Present1` / `DwmFlush`(vblank) 节拍**；UI 线程只做消息、输入、布局、动画，并用**去抖**的 `RequestRender()` 标脏唤醒 render。
- **共享设备、各用各的上下文**：`ID2D1Device` 与 DComp / 交换链在 UI 线程建；render 线程自建自己的 `ID2D1DeviceContext`；元素缓存从 `ID2D1BitmapRenderTarget` 改为 **device 作用域的 `ID2D1Bitmap1`**（两遍式：先在独立 DC 把脏缓存画好，主帧只 blit），跨 DC 共享成立。
- **跨线程正确性**：DC 操作段用 `renderLock_` 串行（节拍在锁外，UI 不被卡帧）；`WM_SIZE` 只置 pending、由 render 线程锁内 `ResizeBuffers`；`WM_DPICHANGED` 持锁串行重建；device lost 走「render 检测 → 暂停 render → 回 UI 线程重建 → 恢复」；最小化不出帧。
- 编译期开关 **`ZUFYUI_RENDER_THREAD`（默认 `1`）**；设为 `0` 退回原单线程 `WM_PAINT` 路径。

**悬停重绘优化（降 CPU）**
- 修「在按钮列表（`ListView`）空白处移动鼠标也持续占 CPU」：根因是 `ListView::OnMouseMove` **每次移动都无条件 `RequestRepaint()`**（不管悬停项是否变化、是不是空白）→ `pendingRepaint_` 恒非空 → 每帧整窗重合成。
- 同类修复 `ComboBox` 下拉、`DataViewer` 网格、`TreeView`：**只在悬停状态真的变化时**才重绘（悬停高亮行为不变）。

**健壮性**
- `TabView` / `ProgressRing` / `SplitView` 的 `Draw` 增加 `arrangedRect_` 非有限值守卫，避免布局未就绪 / 退化尺寸触发 Direct2D 几何断言。
- 版本 **1.13.0 → 1.14.0**。

### 2026-10-01 — 菜单重构：弹出层继承 Window（根治每次 +90MB）+ 窗口底层开放

**菜单（重要架构重构）**
- 右键 / 独立 / 子菜单的弹出层改为**继承 `Window`**（`MenuWindowBase : Window` + `MenuWindow : MenuWindowBase`），走 **DComp + 进程级共享 D3D/D2D 设备** —— **根治「每弹一次菜单约 +90MB」**（旧实现是 `WS_EX_LAYERED + UpdateLayeredWindow + DIB + 自建 D2D 工厂/DC 渲染目标`，每个菜单一套软件渲染设备）。
- 柔阴影、圆角、渐显、屏幕边缘避让、点外/Esc 关闭、子菜单延时开/收，全部保留。
- 弹出层 `WM_MOUSEACTIVATE → MA_NOACTIVATE`、`WM_NCACTIVATE → FALSE`（拒绝激活），点击它们不再让主窗口收到伪 `WM_KILLFOCUS`（这是「点菜单项不触发、直接关闭」的根因）。
- `MenuWindowBase` 可继承 → 用户可用它做**自定义浮层**（flyout / 面板）。

**窗口底层开放（新）**
- 创建参数可重写：`GetCreateStyle` / `GetCreateExStyle` / `GetCreatePos` / `WantDwmChrome` / `WantBackdrop`。
- 消息拦截：`OnWindowMessage`（万能入口，返回 true 拦截）+ `OnWindowMessageHandled`（旁路观察）+ `OnWindowClosing`。
- 自绘：`RenderContent(ID2D1DeviceContext*)`；`SetContentOpacity`（整窗不透明度，弹窗渐显）。
- `Window` 现为**可继承**（虚析构 + 上述虚函数）。

**其它**
- 菜单键盘：`↑/↓/Home/End`、`Enter`、`Esc`、`←/→` 子菜单、菜单项快捷键（`Ctrl+C` 等）；`Tab` 关菜单。
- ToolTip：修「文字画到框外」（布局宽/高夹到渲染目标范围 + 省略号 + 截断裁剪）。
- **修复崩溃**：菜单项回调里弹模态框（`MessageBox` 等）导致的 use-after-free —— `Window::WndProc` 加**自毁保护**（`HandleMessage` 期间窗口对象可能被析构，之后只按 HWND 判断、不再碰 `self`）；菜单项回调**延迟到本帧消息处理之后**再触发（`detail::PostToUIThread`，`shared_ptr` 保活），彻底避开"在消息栈内被析构"。

**数据视图 / 文档（v1.10.0）**
- 数据视图新增坐标换算辅助 `ContentToLocalX/Y` + `LocalToContentX/Y`（把散落的 `arrangedRect_.x - Snap(scrollOffsetX_)` 收敛到一处）。
- 核对确认：数据变更方法（`SetRowCount` / `SetColumnCount` / 增删行列 / `SetItem` / `AddItem`…）内部均已自动 `InvalidateLayout` + `RequestRepaint`；容器 `AddChild`/`SetParent` 自动标脏——**无需手动 `MarkChildrenDirty`**。
- 文档补充「窗口生命周期与语义」（`Show` / `RunModal` / owned / `shared_ptr`）。
- 版本 **1.9.6 → 1.10.0**。

**内部健壮性 / 性能（v1.10.1）**
- **进程级 DPI 感知**改到静态初始化阶段（早于 `main`、早于任何窗口）——原先放在 `Window::Create` 里、且忽略返回值，若进程先建过别的窗口就会静默失败、全进程坐标皆错。
- `Window::Create` 增加 `x` / `y` 位置参数（默认 `CW_USEDEFAULT`；未传时仍可由 `GetCreatePos` 覆盖）。
- `ListView` 子元素缓存改用**逐字段比较**——原来的浮点 key（`项数×1e6 + 行高×1e5 + …`）字段区间本身就会重叠，上万项时丢精度必撞。
- `TreeView::TreeNode::parent` 改 `std::weak_ptr`（弱引用断环），勾选沿父链直接 `lock()`，去掉每层一次 `FindNode` 的全树搜索（原 O(n·d)）。
- 系统噪点贴图缓存 **module 句柄 + 解码后的 WIC 位图**：DPI 变化不再重复 `LoadLibrary` + WIC 解码。
- `ImageDeviceCache::Get` 把 GPU 上传（`CreateBitmapFromWicBitmap`）移出锁（双检）。
- `ComboBox` 展开列表改**按需连接**全局 `DrawOverlay`：未展开的 ComboBox 不再每帧空跑。
- `Label::Draw` / `Label::MeasureOverride` 走 `FontManager` 布局缓存（缓存 key 增加**对齐 / 行距 / 多行**；Ellipsis 的截断结果按**原文本**缓存，命中即跳过整段截断计算）。最高频控件路径，表格里放大收益。

**稳定性修复（v1.10.2）**
- **文本布局缓存返回值从裸指针改为强引用 `ComPtr`**。`GetRawLayout` / `GetDisplayLayout` / `GetStyledLayout` / `GetStyledDisplayLayout` 之前返回缓存内部的**裸借用指针**，而有界 FIFO（上限 400、一次淘汰 1/4）可能在"取到指针"与"使用"之间把条目释放 → 悬垂（大规模表格 + 高频刷新时表现为 `Label::MeasureOverride` → `GetMetrics` 的访问冲突）。现在调用方持有强引用，条目即使被淘汰、对象也不会失效。
- `FontManager` 的工厂初始化、`formatCache_`、`layoutCache_` / `layoutFifo_` 统一加 `std::mutex` 保护（防御未来可能的跨线程调用）。

**稳定性 / 健壮性修复（v1.10.3）**
- **`MenuWindow` 资源泄漏**：其画笔 / 文本格式 / 描边样式是裸指针成员（不走 `rootElement_` 链），每次打开菜单都会漏一套 D2D/DWrite 资源；新增 `~MenuWindow()` 显式 `Release()` 全部。
- **`UIElement::SetParent`**：解绑到 `nullptr` 时旧父的 `childrenDirty_` 不置脏 → 旧父子元素列表缓存不失效；现在旧父、新父都置脏。
- **`UIElement::AttachWindowRecursive`（基类）**：默认递归 `GetChildren()`，修复普通控件被移动后子树 `windowId_` 不更新的问题（此前只有容器 override 才递归）。
- **`WndProc` 自毁保护**：判据补充 `GWLP_USERDATA == self`，并在 `WM_NCDESTROY` 清空 `GWLP_USERDATA`，覆盖 HWND 号被复用的情形。
- **`TableView` / `TreeView` 子元素缓存**：列宽校验从"列宽总和"改为**顺序敏感哈希**，修复交换两列宽度后缓存不失效（单元格文字停在旧位置）。

**新增控件 / 滚动条抽离（v1.11.0）**
- **图标系统 `FontIcon` + `Icon`**（新头 `ZufyUIIcons.h`）：**枚举值即字体码点**；Win11 `Segoe Fluent Icons` / Win10 `Segoe MDL2 Assets` 运行期自动回退；字形 layout 走 `FontManager` 全局缓存。
- **`TabView` 页签**：顶部横向紧凑页签（文字居中 + 选中浅蓝底 `#D6E8FB` + 下划线指示器 + 悬停 + 圆角边框）；可选关闭 ×（悬停变深色）；内容用内建 **`PageHost`** 托管 → 切换**复用过渡动画**；溢出时出现 **◀/▶ 按钮**（按能否再滚显隐）+ **底部横向滚动条**；滚轮只在页签条上滚动页签；关闭页签时后续页签**平滑移动**。
- **`RadioButton` + `RadioGroup`**：圆形单选；**组内互斥**（显式成组，不靠父容器推断）、**横/纵**两种方向、**组整体键盘导航**（自动跳过禁用项）、选中**整行浅蓝底 + 左侧竖条**；`SelectionChanging` 可否决、`SelectionChanged` 信号 → 支持自定义互斥/联动。
- **`ScrollBar` 抽成独立可复用控件**（从 `ScrollViewer` 提炼）：自带**悬停扩张 + 空闲缩小**（默认 2 秒缩成细线）、**回调式**数值（拖动跟手 / 点轨道平滑）；`ScrollViewer` 与 `TabView` 共用同一个类。

**新增控件 / 体验（v1.12.0）**
- **`ProgressRing` 环形进度**：确定值（弧 + 值变化缓动）/ 不确定值（头部每周期整整 2 圈 + 弧长呼吸，**不跳变、尾端不倒走**）。
- **`NumberBox` 数字输入 / Spinner**：内部 `TextBox` + 字符过滤 + **关闭 IME**；右侧（**框内**）叠上/下步进与**清除 ×**（值 ≠ 默认值时出现，点击恢复默认值）；**空文本 → 错误**（**控件自身行为**）；`ValueChanged`（提交）/ `TextChanged`（实时校验）；超范围提交时夹到 `[min,max]`。
- **`SplitView` 两栏分栏**：可拖动分隔条（圆角 + 悬停高亮）；拖动**只重新标记两栏**（不是重排整个控件）；两栏各自按**出血**裁剪（`SetClipRect(栏矩形 ± bleed)`）；多栏用**嵌套**实现。
- **`TextBox`**：新增**底部蓝色指示器**（替换下边框、与圆角融合）、**错误态**（`SetError`，整体变红、**边框粗细不变**）、**IME 开关**（`SetImeEnabled`）；只读**不显示光标**（仍可选中）。
- **`ScrollBar`**：抽成独立可复用控件；空闲 2 秒缩小、悬停恢复 + 悬停动画。
- **修复**：容器（`LayoutHost` / `SplitView` / `NumberBox`）此前**没有把动画 tick 递归下发给子控件** → 子控件的悬停/翻页等动画不跑；现已补齐。

**帧节奏修复 · 动画丝滑（v1.12.1）**
- **现象**：帧率测着是 60，**肉眼却像 30–40**（"卡卡的"）。
- **根因**：**帧间隔不均匀**（不是帧率低）。`WM_TIMER` 里排队 `InvalidateRect` → `WM_PAINT` 会被鼠标/键盘消息**插队**，帧开始时刻漂移，再被 `Present1(1)` 量化成整 vblank 的错位；叠加定时器（~15.6ms）与 vblank（16.67ms）天生错位 → 周期性微顿。
- **修法（两处，都很小）**：
  1. `WM_TIMER` 里改用 **`RedrawWindow(…, RDW_INVALIDATE | RDW_UPDATENOW)`** —— **同步**触发 WM_PAINT，绕过消息队列被插队；
  2. `OnPaint` **在 `Present1(1)` 返回后立刻排下一帧**（`InvalidateRect`）—— 让节拍由 **vblank** 决定，而不是定时器。
- **效果**：主观帧率显著变顺，动画接近原生 WinUI。

**右键菜单 / CPU 修复（v1.12.2）**
- **修「主窗口有持续动画时右键菜单完全不出现」**：根因是 **`WM_PAINT` 的检索优先级高于 `WM_TIMER`** —— 主窗口 present 循环每帧发一个 `WM_PAINT`，把菜单窗口的**淡入定时器**和它自己的 `WM_PAINT` 一起饿死 → 菜单永远停在透明度 0（看起来"没弹出来"）。改为**显示时立即置为不透明 + `RedrawWindow(RDW_UPDATENOW)` 同步画一帧**，不再依赖被饿死的定时器。（副作用：菜单**不再淡入**，改为即时出现 —— 为了在持续动画下可靠显示。）
- **降 CPU**：`HasRenderWork()` 去掉「鼠标停在任何带 tooltip 的元素上就恒为 true」的判据 —— 它会让定时器**每 16ms 全窗重绘一次**。tooltip 的 500ms 延迟与渐显本来就由定时器里的 `UpdateTooltip()` 推进，不需要靠"重绘"驱动。
- **降 GPU**：不再把整棵「活跃动画集合」（一个转圈圈会带出十几个祖先容器）每帧塞进 `pendingRepaint_` —— 实测那会导致整窗每帧重新合成（约 10% GPU）。
- **帧节奏**：`WM_TIMER` 回到 `InvalidateRect`（去掉上一版的 `RDW_UPDATENOW` 同步画），避免与 present 驱动**叠成"每帧画两遍"**、还堵消息泵；present 驱动下一帧的门控从 `HasRenderWork()` 改为「确有动画在跑」，避免自持死循环饿死 `WM_TIMER`（否则 tooltip 不弹）。
- **菜单**：`MenuWindow` 里 `GetFactory` 的 `AddRef` 未配对 `Release`（每次菜单漏一个 factory 引用）；同一子菜单**已展开时不再重复展开**。
- **控件**：`TabView::LayoutStrip` 加**零尺寸守卫**（避免零宽高下的异常排列）；`ProgressRing` 改 `UseCache()=false`（每帧都变，缓存只会白重建一遍）；`NumberBox::ResetToDefault()` 恢复默认后**清除错误态**并触发 `TextChanged`。
- 版本 **1.12.1 → 1.12.2**。

**框架 Timer / Label 图标 / 页签用 Label（v1.13.0）**
- **框架 `Timer`（信号通知）**：`Window::CreateTimer(ms)` → `std::shared_ptr<Timer>`，`Timer::Tick` 是 `ZSignal<>`；底层仍是 `WM_TIMER`，但 **id 用框架保留段（`0x7F00+`）**，不干扰库内部定时器与应用自定义 id；**窗口先析构自动解绑**、Timer 先析构自动 `Stop`+注销。
- **`Label` 内置字体字形图标**：`SetIcon(Icon[,size])` / `SetIconColor` / `GetIcon`（复用原「图片图标」槽位；`size<=0` 跟随字号；颜色默认取文字色；**只设图标无文字 = 纯图标标签**）；「图标 + 文本(+子控件)」作为**一个整体**做左右对齐（按钮里图标与居中文字贴在一起）。
- **图标系统下沉到核心**：`Icon` / `IconGlyph` / `IconFontFamily` 从 `ZufyUIIcons.h` 移到 **`ZufyUIWidgets.h`**，任何控件都能直接用；`FontIcon` / `MakeFontIcon` 仍在 `ZufyUIIcons.h`。
- **`Button` 转发图标**：`SetIcon` / `GetIcon` / `SetIconColor`（转发给内部 `Label`）。
- **`TabView` 页签标题改为 `Label`**：`AddTab(shared_ptr<Label>, …)` / `SetTabLabel` / `GetTabLabel`（`wstring` 重载保留为便捷写法）→ 页签天然支持图标。
- **`ScrollBar::ShrunkWidthRatio`**（默认 `0.30`）：宿主据此留边；`TabView` 的「标签条 ↔ 内容」间距改为「细线粗细」。
- **帧循环改进**（针对「动画期间定时器/弹窗被饿死」）：present 自续前先**派发到期的 `WM_TIMER`**（修定时轮询不准时）；并新增**让位闸门** `HasSiblingWindowNeedingPaint()`（`EnumThreadWindows` + `GetUpdateRect` 精确判据）——本线程若有其它窗口正等着出画，本轮**不给自己排帧**，避免其重绘被无限期推迟。
- **菜单打开淡入恢复**（`ShowAtPoint`：先同步画一帧把内容渲染出来，再 `SetContentOpacity(0)` + 淡入；WM_TIMER 不再被饿死）。
- 版本 **1.12.2 → 1.13.0**。

### 2026-09-26 — 托盘 / 任务栏 / 菜单增强 + 应用身份自注册

**菜单**
- 重做右键菜单为**分层窗口 + 自绘柔阴影 + 圆角 + 渐显**；修复「第二次弹不出」（根因：勾选对勾的 `ID2D1StrokeStyle` 静态跨工厂复用 → `EndDraw` 报 `D2DERR_WRONG_FACTORY`，改为随实例工厂创建/释放）。
- 菜单项增强：`id` / 勾选 / 单选 / 默认项（加粗 + 回车）/ 危险项（红字）/ 快捷键提示 / 禁用；逐项 `bgColor` / `textColor` / `font`；`Menu::font` / `SetDefaultFont`。
- **动态菜单工厂** `UIElement::SetContextMenuFactory`（每次右键现搭）+ `SetContextMenuEnabled`。
- 独立弹出 `Menu::ShowAt` / `ShowAtCursor`（不绑定窗口，托盘菜单用）；开关菜单互斥。
- 悬停高亮改为半透明叠加（自定义底色上仍可见）。

**托盘 / 任务栏 / 图标**
- `TrayIcon`（`Shell_NotifyIcon` v4）：悬停 / 点击 / 右键 / 双击、徽章（自绘合成）、气泡通知（`ShowBalloon`，`BalloonIcon` 可选 None/Info/Warning/Error/Custom，支持实时 / 静音）；`explorer` 重启自动重加。
- 任务栏：进度（`SetTaskbarProgress`）、覆盖徽章（`SetTaskbarOverlayIcon`）、缩略图工具栏（`SetThumbButtons`，`Image` 版自动建 `HIMAGELIST`）、跳转列表（`SetJumpList`，Tasks + 分类 + 最近）。
- `Window::SetAppIcon`（统一原生大/小 + 类图标 + 自定义标题栏）、`ShowActivate`（四模式）、`Flash`（`FLASHW_ALL`）；`TitleBar` 图标徽章 / 进度。
- `Image::ToHICON` / `CopyPixelsBgra`。

**数据视图**
- `ListView::ItemRightClicked(row)` + `GetContextRow()`；`TableView::CellRightClicked(row,col)` + `GetContextRow()/GetContextColumn()`，支持列表/表格右键菜单。

**应用身份自注册（新）**
- 声明 `AppInfo{ displayName, aumid, icon }` + `RegisterApp(...)`（自由函数 / `Application::RegisterApp` 转发）：统一进程 AUMID，让 toast / 跳转列表 / 任务栏分组归属同一身份。
- **需显式授权宏 `ZUFYUI_ALLOW_APP_REGISTRATION`**；授权后写注册表 `HKCU\...\AppUserModelId\<AUMID>`（DisplayName + IconUri）+ 把图标缓存到 `%LOCALAPPDATA%\ZufyUI\AppReg\<AUMID>\app.ico`，**进程退出清理缓存与注册表项**；未授权则只设 AUMID、零副作用。

**构建**
- 引入预编译头 `pch.h` / `pch.cpp`（改 demo 的编译 ~1.1s）；`Release` 关闭调试信息；`Debug` 补 `/bigobj`。

> 说明（历史）：菜单弹出层早期走「分层窗口 + 软件渲染目标」且每个菜单自建 D2D 工厂 → 每弹一次约 +90MB；**自 v1.8.0 重构（`MenuWindowBase : Window` + DComp + 进程级共享设备）已根治**。保留此条仅作历史记录。

### 2026-09-20 — 性能优化 + 背景 API 收敛（v1.9.6）

- **性能**：切页内存峰值 300–400MB → **~30MB 封顶**；布局机制重构（DesiredSize 缓存 + 两级脏位，去掉"布局失效即全清缓存"、切页不再全量重排）；拖动/缩放期间不再每帧整树命中检测；**全局文本布局缓存**（跨控件共享）+ `Label` 省略号改二分；去每元素 `GetDpi()`。
- **背景 API 收敛为"背景层三选一 + 叠加色"**：`Backdrop` 只有 `None / Acrylic / Mica`；**删除 `BackdropMode`**；删除 `ReloadAcrylic/ReloadMica`；新增 `SetBackgroundParams(层, BackgroundParams/AcrylicPreset)` 与 `AcrylicParams`/`MicaParams`。亚克力/云母一律由 ZufyUI 自己实现，**Win10 与 Win11 效果一致**。
- **数据控件**：`ListView` 新增 `BeginUpdate/EndUpdate` 批量增删。
- **一批修复**：排序补发 `SelectionChanged`、`ComboBox` 过滤保留选中、`TextBox` 撤销栈、`CaptionButton` 按下行为、滚动条除零守卫、图像缓存加设备代次等。

### 2026-09-19 — 1.8.0 后续修复与完善（v1.8.1）

**背景**
- DComp 亚克力背景层改为**可运行时重建**（新增 `UpdateDCompBackdrop()`）：`SetBackdrop` / `SetBackdropMode` 在窗口创建后再切换也会生效；`Acrylic → Mica/其它` 时会正确清除旧背景层（不再露底/发黑）；设备丢失重建后也会重新挂上。

**窗口**
- 新增 `Window::SetTitle(const std::wstring&)` 与 `Window::SetIcon(HICON bigIcon, HICON smallIcon)`（原生标题栏；自定义标题栏请用 `TitleBar::SetTitle`）。
- `SetCustomTitleBar` 会套用当前 `SetTitleBarVisible` 状态，消除"先隐藏再装栏"的不一致。

**信号（连接）**
- `Connection` 改为 **Qt `QMetaObject::Connection` 风格的被动句柄**：可拷贝、**析构不再自动断连**；`UIElement::Connect(...)` 现在**返回 `Connection`**，忽略返回值安全，需要单独断开时 `auto c = elem->Connect(sig, slot); … c.disconnect();`。自动断连仍由元素的 `ConnectionGroup` 负责（`ImageManager` 的 DeviceReset 订阅同样改走 group）。移除冗余的 `autoConnections_`。

**数据视图 / 控件**
- `TableView` 单元格键由 `(long long)row*10000+col` 改为 `(uint64)row<<32 | col`，修列数 ≥ 10000 时键冲突（`cellSel_` / `cellTextColors_` / `cellTips_`）。
- `ListView::MoveItem` 现在会触发 `SelectionChanged`（并 `EnsureVisible`）。
- `ComboBox` 选项宽度加缓存（仅数据变化重算），`SetToolTip` 移出 `Measure`（去每帧测量与副作用）。
- `ScrollViewer` 内容裁到视口（新增 `UIElement::SetClipRect`），不再画到滚动条下面；滚动条本身不受影响。

**其它**
- `PageHost` 新增过渡缓动 `TransitionEasing { Linear, EaseInOut, EaseOut }`，默认 `EaseInOut`（缓入缓出，平滑）；`SetTransitionEasing` 切换。
- 进程 DPI 感知只设置一次；删除 `D2DERR_RECREATE_TARGET` 死判断。
- **修复内存泄漏**：`AppCore::dqController_` 改用 `ComPtr` 持有并释放。
- demo：移除独立的"自定义标题栏窗口"（主窗口已是自定义标题栏）。

### 2026-09-19 — 渲染迁移到 DirectComposition + 背景/信号 API 重整（v1.8.0）

**渲染：迁移到 Direct2D 1.1 + DXGI flip SwapChain + DirectComposition**

- `Window` 不再使用 `ID2D1HwndRenderTarget`，改为 `ID2D1DeviceContext` + `IDXGISwapChain1`（`CreateSwapChainForComposition`）+ DComp 视觉树，窗口加 `WS_EX_NOREDIRECTIONBITMAP`，内容经 DComp 提交、支持逐像素透明。
- `AppCore` 进程级共享 `ID3D11Device → IDXGIDevice → ID2D1Device` 与 WinRT `ICompositor`，多窗口复用。
- 设备丢失/DPI 变化/尺寸变化走统一的资源丢弃与重建（`DiscardDeviceResources` / `ResizeSwapChain`），并新增 `DeviceLost` / `RenderingError` 信号。

**亚克力：改用 DComp `HostBackdropBrush` + 高斯模糊**

- 亚克力由 DComp 背景层（`ICompositor3::CreateHostBackdropBrush`，回退 `ICompositor2::CreateBackdropBrush`，外包高斯模糊效果）采样宿主背景绘制，配合 `DWMWA_USE_HOSTBACKDROPBRUSH` + `AccentState(HOSTBACKDROP)`；不再依赖会随窗口框架失效的 `DWMWA_SYSTEMBACKDROP_TYPE`。
- 附带手写的 `IGraphicsEffect` / `IGraphicsEffectD2D1Interop` 封装（无需 Win2D），依赖新增 `d2d1effects_2.h` 与 `dxguid.lib`。

**背景 API 重整（表示“要什么” vs “用什么 API”）**

- 新增 `Backdrop { None, Normal, Blur, Acrylic, Mica, MicaAlt }`：表示**要什么效果**。
- `BackdropMode { Auto, System, Accent }`：表示**用什么 API 实现**。
- `SetBackdrop(Backdrop, tint = 0)` / `GetBackdrop()`、`SetBackdropMode` / `GetBackdropMode()`。
- 删除旧的 `WindowBackdrop` / `SystemBackdropMaterial`（含义与命名混淆）。

**回调 → 信号（统一用信号槽）**

- `UIElement` 的事件由裸 `std::function` 成员改为信号：`MouseEnter / MouseLeave / MouseMove / MouseDown / MouseUp / KeyDown / KeyUp / Char / Focused / Blurred`。
- `MenuItem::Clicked`、`CaptionButton::Clicked`（默认行为由 `DefaultTitleBar` 接线，自定义标题栏可自行连接/拦截）。
- 新增 `Window::Closing`（`ZSignal<bool*>`，槽可置 `*cancel=true` 取消关闭，用于“关闭前询问保存”）、`Window::BackdropUnsupported` / `Window::DeviceLost` / `Window::RenderingError`。
- 全局 `UIZSignals::DeviceReset`：渲染设备资源被丢弃/重建时触发，供订阅者清理按设备缓存（`ImageManager` 据此清图像位图缓存，修复旧渲染目标指针悬垂与位图泄漏）。
- 删除 `SetBackdropUnsupportedHandler` / `SetDeviceLostHandler` / `SetRenderingErrorHandler`。

**窗口**

- `Window::Create` **不再自动显示**，何时显示由应用 `Show()` 决定。
- 自定义标题栏新增**每个按钮**的启用/可见控制：`TitleBar::GetButton / SetButtonEnabled / IsButtonEnabled / SetButtonVisible / IsButtonVisible`；`DefaultTitleBar` 便捷封装 `SetMinimizeEnabled / SetMaximizeEnabled / SetCloseEnabled` 及对应 `...Visible`。
- `DWMWA_BORDER_COLOR` 默认改为系统默认（不再硬编码灰色）。

**修复与清理**

- 组合框弹出列表的 hover/点击判定改用与绘制一致的宽度（`ListWidth()`），修右侧超出区域点不到。
- `TableView::SortByColumn` 排序后同步重映射 `checkedRows_`。
- 双击判定改用系统 `GetDoubleClickTime()`（三处）。
- `ScrollViewer::Arrange` 用 `SetVisibleNoInvalidate()` 避免布局循环；`DrawTextWithEllipsis` 截断由 O(n²) 改为二分。
- `MenuWindow` 多显示器定位改用 `MonitorFromPoint` + `GetMonitorInfo`。
- 清理多项兜底/临时逻辑（`PageHost` 调试特例、无用的 `animationIdleFrames_` 等）。

**测试程序（`ZufyUI.cpp`）**

- 主窗口改为**自定义标题栏**。
- 移除独立的小工具窗口，多窗口 / owned / 模态演示移入主窗口的**“多窗口”页**。
- 版本号提升到 **1.8.0**（新增 `ZufyUI_VERSION_STRING` 等宏，demo 标题引用）。

### 2026-09-16 — 自定义标题栏（ZufyUIWindowTool）与背景三模式

**新增：自定义标题栏（新文件 `ZufyUIWindowTool.h`）**

- `TitleBar` / `CaptionButton` / `DefaultTitleBar`：窗口级控件，作为“不参与布局”的覆盖控件由 `Window::SetCustomTitleBar` 安装；传 `nullptr` 恢复原生标题栏。
- 三件套用系统图标字体绘制（`Segoe Fluent Icons` / `Segoe MDL2 Assets`，码位 `E921/E922/E923/E8BB`），带 **hover/pressed 渐变**，关闭悬停红 `#C42B1C`；按钮在 `WM_NCHITTEST` 报告为 `HTMINBUTTON/HTMAXBUTTON/HTCLOSE`，从而启用系统 **Snap Layouts**；点击在 `WM_NCLBUTTONUP` 处理；标题栏区域为**拖动区域**（拖动 / Aero Snap / 双击最大化交给系统）。
- 标题栏与按钮**不参与 Tab 焦点**；默认 `DrawAfterLayout`、`UseCache`（仅状态变化重绘）。
- 便捷设置：`SetTitleBarVisible`、`SetButtonsEnabled`、`SetButtonWidth/Height`、`SetRightMargin`、`CaptionButton::SetAnimationSpeed` 等。

**新增：布局参与 / 拖动机制（`UIElement`）**

- `LayoutParticipation { Normal, DrawBeforeLayout, DrawAfterLayout }`：不参与布局的元素由 Window 在正常布局树**之前/之后**单独绘制；布局与 `ComposeImpl` 子递归都会跳过它们。
- 拖动区域：`SetDraggable / SetDragRegion / CollectDragRegions`；Window 每帧收集并交 `WM_NCHITTEST`（返回 `HTCAPTION`）。

**新增：背景三模式**

- `BackdropMode { Auto, Acrylic, SystemBackdrop }` + `SystemBackdropMaterial { Auto, Mica, MicaAlt, Acrylic }` + `SetBackdropUnsupportedHandler`（运行时不受支持的回调）。
- `SystemBackdrop` 走 Win11 `DWMWA_SYSTEMBACKDROP_TYPE`；不支持时回调并回退 `AccentState`。

**窗口 / 边框修复**

- 分屏（Snap）状态保留 DWM 边框与阴影：`WM_NCCALCSIZE` 只内缩**被吸附到工作区边缘**的那几条边（内缩量取 `DWMWA_VISIBLE_FRAME_BORDER_THICKNESS` 的实际厚度），最大化不内缩；最大化/还原/分屏状态变化时发 `SWP_FRAMECHANGED` 重算框架。
- 最大化时贴顶下拖可还原窗口；关闭键位置与原生一致。

**演示**：`ZufyUI.cpp` 新增“自定义标题栏窗口”。

**已知限制（重要）**

- ZufyUI 当前渲染在 `ID2D1HwndRenderTarget`（不透明重定向表面）上，**无法显示 DWM 系统材质**：`BackdropMode::Auto` 目前在 Win10/Win11 都走 `AccentState`；`SystemBackdrop` 模式在渲染目标迁移到 **DirectComposition** 之前**不可见**（会发灰/发黑）。
- `AccentState` 亚克力是未公开 API，会让 DWM **跳过最小化/最大化等窗口过渡动画**（Win10/Win11 均如此）。要同时获得“亚克力 + 原生动画 + Mica”，需把渲染迁移到 DirectComposition（SwapChain / CompositionSurface），属后续规划。

### 2026-09-15 — 图像系统、窗口机制增强与多项根源修复

**图像（新增 `ZufyUIImages.h`）**

- 新增 `Image`：WIC 解码 + Direct2D GPU 绘制/变换。加载：`FromFile / FromMemory / FromBase64 / FromResource(HMODULE,name,type) / FromResource(id,type) / FromHBITMAP / FromHICON`；变换：`Scaled / ScaledToWidth / ScaledToHeight / Rotated / Mirrored / Cropped`（轻量描述符，绘制时 GPU 施加）；绘制：`Draw`（opacity / 插值）、`Bake`；编码：`Save / Encode`（`CreateStreamOnHGlobal` 内存流，**无临时文件**）。
- `ImageManager`：共享 `IWICImagingFactory` 并登记设备缓存；`ImageDeviceCache`：每个渲染目标一张 `ID2D1Bitmap` 缓存，设备丢失统一重建。同一图像同一窗口只上传一次 GPU 位图。
- **根源修复**：`IWICStream::InitializeFromMemory` 不复制内存，而解码/转换是惰性的；改为在解码时用 `WICBitmapCacheOnLoad` 立即把像素拷进独立 WIC 位图，避免 `FromMemory/FromBase64/RT_BITMAP` 在绘制阶段读到已释放内存（此前表现为**图像完全不显示**）。
- **根源修复**：`DrawWithTransform` 的变换矩阵合成顺序写反，导致旋转/镜像后的图像被推出目标矩形（表现为旋转/镜像**什么都看不到**）；改用带 `center` 的 `Rotation/Scale` 重载。
- `Label` 支持**图标与嵌套子控件**：`SetImage/GetImage`、`SetIconSize/GetIconSize`、`SetIconSpacing/GetIconSpacing`、`AddChild/ClearChildren/GetChildCount`（图标 + 文本 + 子控件内联横排）。

**窗口**

- `RunModal` 改为官方机制：`EnableWindow(owner, FALSE)` + 激活模态窗 + `IsDialogMessage` 嵌套循环；**移除了全局低级鼠标钩子**（之前会吞掉其它进程的点击，模态一开整个桌面点击失灵）。
- owned 子窗口：**创建时**即通过 `CreateWindowEx` 的父窗口参数建立所有者关系，因此不再有独立任务栏按钮；父窗口最小化时**无条件**隐藏其 owned 子窗口、还原/激活时恢复（不再依赖系统“最小化分组”，避免父窗口在后台时子窗口不跟随）。
- 新增便捷 API：`Flash(times=5, captionOnly=true)` / `StopFlash()`（`FlashWindowEx`）、`GetOwnedWindows()`、`GetStyle()/GetExStyle()`、`SetWindowStyleFlag/SetWindowExStyleFlag`（如 `WS_EX_TOOLWINDOW`）、`Show()/ShowNoActivate()/Hide()/Raise()`。
- 新增 `OwnedMinimizePolicy { None, Hide, DisableMinimize }` + `SetOwnedMinimizePolicy`：处理 owned 子窗口被单独最小化的方式。
- **修复**：窗口销毁时清除其它窗口对它的裸引用（`owner_` / 隐藏列表），避免地址被复用后牵连不相干的窗口。
- **修复**：`SIZE_RESTORED` 在拖拽改变窗口大小时也会触发，之前会无条件恢复已隐藏的 owned 子窗口（拖一下大小子窗口就冒出来）；改为只在“最小化 → 还原”时恢复。

**控件 / 渲染**

- **根源修复**：元素缓存位图合成到主渲染目标时，目标像素尺寸必须与位图像素尺寸**完全一致**，否则任何插值都会把缓存整体重采样，导致文字发糊；改为用位图实际像素数反推目标尺寸。
- `ComboBox`：折叠框宽度按选项文本**平均宽度**自适应（放不下时省略号截断 + 自动 `ToolTip` 显示完整文本）；下拉列表宽度按**最宽选项**自适应，保证每个选项完整显示；修复“列表比框体宽时滚动条画到中间”的问题。

**文档**

- API 文档新增“**图像**”章节（中英），并补充 `Window`、`Label`、`ComboBox` 的新 API 与要点。

### 2026-09-13 — 大优化：交互状态、阴影 / ToolTip、控件与数据视图增强

**核心框架**

- `UIElement` 新增：启用/禁用（`SetEnabled/IsEnabled/IsEffectivelyEnabled`，禁用状态沿父链继承、拦截鼠标键盘、控件自行置灰）、通用 ToolTip（`SetToolTip/GetToolTip`）、阴影（`SetShadow/SetShadowColor/SetShadowBlur/SetShadowOffset/SetShadowCornerRadius/GetShadowExtent`）、右键菜单钩子 `OnContextMenu`。
- `Window`：元素阴影合成进离屏缓存；统一 ToolTip 浮层（锚定“显示时鼠标位置”上方固定偏移、悬停 0.5s 渐显、白底黑字带柔和阴影、鼠标移动即关闭）；Tab 焦点遍历（焦点环仅在 Tab 导航时显示，鼠标点击不显示）。
- 阴影重写为 **高斯 CDF 分层**（`DrawSoftShadow`）：按高斯分布分配每层 alpha，使叠加结果逼近 `targetA·(1-Φ(d/σ))`；`SetShadowColor` 的 alpha 语义为“边缘可见透明度”，内部约为其 2 倍。
- 帧时间钳制：`OnPaint` 的 `deltaTime` 上限 `0.033s`，修复空闲 / 最小化恢复后“动画一帧跳到终点”的问题。
- `PageHost` 修复切页动画期间同一页面每帧被 `UpdateAnimation` 两次、导致页面内嵌动画速度翻倍的问题。
- 定时器精度：窗口创建 `timeBeginPeriod(1)`、销毁 `timeEndPeriod(1)`，降低动画抖动。
- 调试输出统一由宏 `ZufyUI_DEBUG` 控制（默认关闭，定义后启用），Release 热路径不再有调试字符串构造。
- 性能 / 内存：`GetChildren()` 改为返回 `const&`（复用缓冲，消除每帧每节点分配）；`ZSignal::Fire` 用线程本地快照；`Compose` 增加裁剪剔除（完全在裁剪区外的子树直接跳过）；活跃动画集合复用缓冲；`DrawSoftShadow` 用定长数组避免每帧堆分配。

**基础控件**

- `Button`：禁用态、Enter/Space 键盘触发、可切换（`SetCheckable/SetChecked/IsChecked/Toggled`）、文字对齐 / 内边距、自动重复。
- `CheckBox`：悬停光晕动画、文字标签与颜色、悬停框色、键盘、禁用。
- `ToggleSwitch`：禁用、文字标签、键盘、`SetSize`、不确定态、自定义颜色。
- `Label`：内边距、行距、最大行数（超出省略）、`GetDesiredSize`、禁用色。
- `ProgressBar`：`ValueChanged`、范围、显示百分比文本与文字颜色、禁用。
- `Slider`：`SliderReleased`、步进 / 吸附（`SetStep/SetSnapToStep`）、方向键 / Home / End、禁用。
- `ScrollViewer`：滚动条可见性策略（`Auto/Always/Hidden`）、`ScrollChanged`、`GetScrollOffset`、实例颜色、`ContentMargin`。
- `TextBox`：只读（`SetReadOnly`）、输入过滤（`SetInputFilter`）、`ReturnPressed`、公开选区 / 撤销 / 复制粘贴 / 全选、占位符颜色、密码显隐（`SetRevealPassword`）；修复 Shift 与鼠标拖选“选区不累积”的问题（引入独立锚点）。
- `ComboBox`：数据增删查、占位符、每项禁用、最大可见项、开合信号（`DropDownOpened/DropDownClosed`）、**可编辑 + 输入过滤**（`SetEditable/SetFilterEnabled/SetEditText`，带闪烁光标与点击定位）。

**数据视图**

- `ListView`：选择模式新增 `None`；首字母定位（type-ahead）；排序回调 + 排序指示；每项禁用 / 单独文字色 / ToolTip（**按项目绑定，排序后仍然跟随原项目**）；键盘上下键跳过禁用项。
- `TableView`：按列排序 + 排序指示（排序 / 增删行列时行级元数据随行重映射）；单元格文字色 / ToolTip；按行禁用；列隐藏；列对齐；按行高度；键盘上下键跳过禁用行。
- `TreeView`：过滤 / 搜索、`GetNodePath`、默认展开深度；节点 `tooltip` 接入基础类的统一 ToolTip。

**文档**

- 新增本更新日志；API 文档从“定义罗列”改为更详细的“实现要点 + 易混点”风格；补充信号与对象生命周期的引用环警示。

### 2026-09-13（续）— 多窗口支持（Application）

- 新增 `ZufyUI::Application`：`app.CreateWindow(...)` 创建窗口、`app.Run()` 运行单一共享消息循环，Qt 风格；窗口之间真正独立。
- 重绘 / 布局按所属窗口路由（`UIElement::GetWindow()`）；DPI 缩放改为**线程本地**（每个窗口渲染前设置自己的缩放）；`Window` 新增实例信号 `Activated` / `Deactivated` / `Closed`，全局 `UIZSignals::WindowDeactivated` 与 `GlobalMouseDown` 增加 `Window*` 参数。
- 关闭单个窗口不再退出应用，**最后一个窗口关闭才退出**；`ID2D1Factory` 与 `timeBeginPeriod` 由应用核心共享。
- 所有窗口相关全局信号统一带 `Window*`（含 `DrawOverlay` / `GlobalMouseDown` / `WindowDeactivated` 及捕获、重绘兜底），订阅者用 `GetWindow()` 过滤；修复“A 窗口的下拉弹层被画到 B 窗口 / 点击 B 导致 A 误收起”的串扰。新增 `Window::SetPosition/SetSize/IsValid`。
- 修复“ComboBox 展开后一直持有系统鼠标捕获、导致其它窗口无法使用”：Win32 捕获只在按住鼠标期间持有，松开立即释放（元素级逻辑捕获不受影响）；另处理 `WM_CAPTURECHANGED`。
- 新增模态与 owned 父子窗口：`Window::SetOwner` / `GetOwner`、`Window::RunModal(owner)`、`Application::CreateWindow(..., owner)`；模态期间点击被禁用的父窗口会让模态窗口**闪烁**提示。
- 稳健性：元素改用**窗口 id** 记录所属窗口（替代裸指针），窗口销毁后 `GetWindow()` 返回 nullptr，消除“悬垂窗口指针”导致的崩溃。
- 修复 `PageHost` 过渡结束后**每帧重复**对非当前页 `ReleaseDeviceResources()` 的问题（改为仅在过渡完成的那一帧释放一次）；非当前页会被设为不可见，其中的展开控件（ComboBox）随之自动收起。
- 修复 `UIElement::Connect` 返回被移动过的空 `Connection` 的隐患（改为不返回）；修复 `TreeView::RemoveChildren` 未清理 `checkAnim_` 造成的悬垂节点键。
- 新增 `AGENTS.md`，固化“任何 bug 先定位根源、从根源修复，不用新机制掩盖”的开发原则。
- 向后兼容：单窗口 `Window win; win.Create(...); win.Run();` 仍可用。`#undef CreateWindow` 以避免与 Win32 宏冲突。
