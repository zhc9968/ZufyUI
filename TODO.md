# ZufyUI 待办清单（TODO）

> 单一权威待办，随主仓库跟踪、评审和发布。基线：`v2.1.0` 社区八层指令式同步与当前工程化整理之后。
> 规则：完成一项删一项；用户明确拒绝的条目也删除，并把约束写进 `AGENTS.md`。不为“看起来丰富”保留已过时审计项。

## v2.2.0（下一版本，最高优先级）：模块化与编译效率

> 用户明确要求：下一版本先不扩功能，优先把当前大型聚合头整理成可独立编译、可缓存、依赖清晰的模块体系；吸收社区版“按职责拆到 detail/模块”的方向，但不引入声明式 UI、ViewModel 或行为回归。模块化完成并验收后，下面的 v2.3.0+ 功能项才进入开发。

> 当前目录基线：根目录内容收口为 `src/`、`build/`、`docs/` 以及 `tools/` 脚本目录，缓存/临时导出放在 gitignore 的 `temp/`。`src/include/` 保存真实公共头，`src/demo/` 保存 Gallery 的源码、PCH、资源与图标，`src/tests/` 使用共享 `test_pch.h` + `modules/test_*.cpp` 多 EXE 测试，`src/ZufyUIDebugger/` 以及解决方案/工程文件全部位于 `src/`；`build/` 只保存分类产物：`build/demo/`、`build/debugger/`、`build/obj/`、`build/tests/{bin,symbols,logs,results,helpers}/`，崩溃转储在 `build/demo/<平台>/<配置>/SystemDump/`，测试缓存位于 `temp/test-cache/`；文档源、资产和生成站统一位于 `docs/`，正式站点为 `docs/site/`。公共头包含路径统一为 `src/include`，后续 v2.2 模块实现落到 `src/include/ZufyUI/<模块>/`，不再向仓库根目录新增源码。

### 目标依赖方向（第 1 步先消除现有反向包含与循环）

```text
core（基础类型 / 信号 / 布局 / 样式与绘制接口 / 平台窗口）
  -> input / images / acrylic / dragdrop / draw / vector
  -> widgets
  -> data / charts / windowtool
  -> professional
  -> 兼容聚合头 + dsl（只转发和提供语法糖，不新增领域逻辑）
```

当前 `ZufyUI.h <-> ZufyUIDragDrop.h` 等循环包含、以及“只改一个控件却迫使包含整个 `ZufyUIWidgets.h` 的调用方全部重编”必须在源码拆分阶段消除；上图为目标方向，不是对现状的描述。默认继续支持 header-only，C++20 named modules 只作为可选加速路线。

| 级别 | 工作项 | 设计与验收 | 落点 |
|---|---|---|---|
| 🔴 | **源码模块边界拆分** | 将 `ZufyUI.h`、`ZufyUIWidgets.h`、`ZDataViewer.h` 等单体拆成职责明确的模块：基础类型/信号、平台与窗口、布局、样式与绘制、输入路由、基础控件、数据视图、图表、专业控件、拖放。保持现有聚合头作为兼容入口，外部 `#include` 与行为不变。 | `src/include/ZufyUI/core/`、`src/include/ZufyUI/widgets/`、`src/include/ZufyUI/detail/`（命名在设计中确定） |
| 🔴 | **C++20 模块接口（可选启用）** | 在源码拆分稳定后提供可选 C++20 named module / module partition 边界：`ZufyUI.Core`、`ZufyUI.Widgets`、`ZufyUI.Data`、`ZufyUI.Professional` 等；默认仍保留 header-only 兼容路线。处理 Windows SDK、宏、全局信号、模板/内联函数与 ODR，不能为了 modules 强迫用户改现有构建。 | `.ixx` 接口 + CMake/MSBuild 模块目标 |
| 🔴 | **依赖方向与最小包含** | 每个模块只依赖必要下层；禁止 widgets 反向包含 professional、core 反向依赖 widgets。提供 include dependency 检查，确保改一个控件不会让所有源文件重新编译全部库。 | CI 静态检查 + `tools/` 依赖报告 |
| 🔴 | **编译单元/多 TU 链接测试** | 增加“core/widgets/data/professional 分别编译再链接”的测试工程，覆盖 inline 变量、信号/主题静态状态、窗口注册、模板实例化，防止拆模块后 ODR 或缺失符号。 | `src/tests/module_*` |
| 🟡 | **MSBuild / CMake 双构建图** | 保持现有 MSBuild 一键构建，同时新增 CMake Presets 与按模块目标；支持只构建 core、core+widgets、全部模块。评估 CMake + Ninja 增量速度，不替换现有发布脚本。 | `src/CMakeLists.txt`、`src/CMakePresets.json`、`src/ZufyUI.vcxproj` |
| 🟡 | **编译缓存与计时基准** | 记录干净构建、单控件修改、单模块修改三种场景的耗时与产物大小；固定一组 benchmark 样例，优化 PCH/头文件单位/模块 BMI 或 `.inl` 粒度，禁止以破坏 header-only 兼容为代价换速度。 | `tools/benchmark_build.ps1`、CI 基线 |
| 🟡 | **API/行为兼容验收** | v2.2 不新增业务控件、不改默认 Fluent 外观；保留全部现有公开签名与信号语义。完整四配置测试、代码示例编译和 demo 验收必须通过；更新迁移/模块使用文档。 | 发布门禁 |

### v2.2.0 实施顺序（不可跳步）

1. 先画模块依赖图并锁定公开头兼容层；只移动实现，不改行为。
2. 拆 core/input/style/widgets/data/professional，让每个模块可独立通过编译与多 TU 链接测试。
3. 接入 CMake Presets 与编译 benchmark，量化单模块修改的增量收益。
4. 在稳定的源码模块上增加可选 C++20 named modules；header-only 路线继续完整支持。
5. 四配置与模块化专项验收通过后，才开启 v2.3.0 功能开发。

## 模块化之后的版本（v2.3.0 起）：用户明确保留 / 延后的项目

| 级别 | 项目 | 目标与边界 | 落点 |
|---|---|---|---|
| 🔴 | **FileExplorer 独立扩展（参考 ZExplorer）** | 用户明确要求放入待办并亲自规划。做成独立扩展头，不进入官方主库头；吸收 ZExplorer 的目录模型、地址栏/面包屑、异步枚举、导航栈、导航历史、拖放、文件过滤/多选回调、常驻置顶文件选择体验与视觉密度。依赖可注入的数据源/文件系统接口，保持纯指令式，不复制私有组合控件。 | 独立扩展头（名称待用户确定） |
| 🟡 | **属性编辑抽象到所有视图** | 把“属性名 / 值 / 校验 / 提交 / 取消 / 错误态”抽成可选指令式能力，可供 List、Table、Tree 及未来属性视图复用。类型编辑器、格式化、校验与提交控制器全部由调用方注入；不引入绑定表达式、ViewModel 或声明式节点。 | 通用属性编辑层（待定） |
| 🟡 | **控件内部 Acrylic 合成** | 用户明确说“后面说”的延后项。目标是为控件/模块内部提供真正的 Acrylic 填充能力，可复用窗口现有 Acrylic 配方与合成，并开放给 StyleProvider/元素填充 API。当前过渡方案是大表面半透明（默认 `surfaceOpacity = 0.40`）+ `StyleFill::Bitmap/Custom`；Custom Brush 不能冒充完整内部 Acrylic。 | 主题/绘制模块（待定） |
| 🟢 | **MarkdownView 行内代码真实嵌入控件** | 当前行内代码仍以样式区分。按用户“太麻烦可延后”的要求保留：评估在 Layout 中嵌入只读单行 TextEdit 或无边框复制控件，保留选择、复制、主题背景，而不是只画强调文字。 | `src/include/ZufyUIProfessional.h` / 文本布局模块 |

### 已落地，不再列为待办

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
| 🟡 | **项目模板工程** | 在 v2.2 的 CMake/MSBuild 双构建图上提供最小指令式应用模板（header-only 与可选 modules 两种），不复制或替代现有发布脚本。 |

## 性能、并发与长尾

| 级别 | 项目 | 说明 |
|---|---|---|
| 🟡 | **RenderHost 设备丢失补偿** | 确认独立渲染路径在设备丢失重建期间是否可能丢在途批次；若现有同步路径已覆盖则删除。 |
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
