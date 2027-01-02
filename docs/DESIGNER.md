# ZufyUI Designer · zufyui.ui.v1 Runtime Workbench

`src/ZufyUIDesigner/` 已从早期的九节点私有格式改为围绕社区 `zufyui.ui.v1` 与官方声明式运行时的可视化工作台。文档模型、属性约束和组件目录来自社区 `ZufyUIDesigner.h`、`ZufyUIDesign.h`、`Properties.inl` 与 `docs/declarative.md` 的直接适配；实际预览由官方 `ZufyUI::decl::Runtime` 直接挂入设计器主窗中央的 `PreviewDock`（`LayoutHost`），不复用私有控件树，也不创建第二个窗口或 DComp 表面。

## 构建与运行

在 Visual Studio 2022/2026 的 x64 开发者环境中：

```powershell
& 'C:/Program Files/Microsoft Visual Studio/18/Community/MSBuild/Current/Bin/amd64/MSBuild.exe' `
  src/ZufyUIDesigner/ZufyUIDesigner.vcxproj /m /p:Configuration=Release /p:Platform=x64 /v:minimal
.\build\designer\x64\Release\ZufyUIDesigner.exe
```

产物位于 `build/designer/x64/Release/ZufyUIDesigner.exe`。界面全部使用官方 ZufyUI 控件与 Direct2D 自绘，无 Qt、WebView、JSON 库或脚本运行时；唯一上层依赖是仓库自带 header-only 的 `ZufyUIDeclarative.h` / `ZufyUI::decl::Runtime`。

## 工作台

- **左侧组件库**：直接读取 `ZufyUI/declarative/runtime/Registry.h` 的完整官方控件清单（86 类），按布局、基础、输入、反馈、日期、导航、数据、图表、专业组件、绘图、平台宿主和窗口元素分组。点击组件会加入当前选中容器；选中叶控件时自动选择最近可容纳它的父容器。`Page` 只能加入 `PageHost`，单子容器按运行时约束自动补齐内容节点。
- **左侧文档层级**：显示完整文档树、类型、稳定 ID 与选中高亮。增删、上移/下移、缩进到前一个兄弟容器、提级和删除都写入整份 `zufyui.ui.v1` 文档并进入撤销历史。
- **中央 Runtime 预览**：`PreviewDock` 是设计器主窗里的一块真实 `ZufyUI::LayoutHost`。`ZufyUI::decl::Runtime(window_, *previewDock_)` 通过 `LayoutHost::SetContent()` 把同一棵官方控件树挂到主窗的布局和 DirectComposition 绘制链中，因此响应式重排、控件样式、焦点、输入、点击、裁剪和动画均为真实运行时行为，并且始终与其他面板处在同一合成表面。预览提供手机 `390×720`、平板 `720×700`、桌面 `960×680` 三个视口；占位/错误提示是预览区上方的普通行内提示，成功后立即隐藏，从不覆盖真实控件。
- **右侧检查器 / JSON**：
  - **属性页**按组件类型生成全部适用属性编辑器，支持 number / integer / boolean / string / color(`#RRGGBB`/`#AARRGGBB`) / edges(`[left, top, right, bottom]`)。空值或“重置”删除显式覆盖，恢复 `style` 或组件默认值；非法值标红并保留上一个有效文档。`style` 引用、`Button.command` 与 `bind` 摘要直接来自文档。
  - **JSON 页**编辑整份原始 `zufyui.ui.v1` 文档，包括 `window`、`styles`、`materials`、`layout`、`responsive`、`breakpoints`、`bind`、`command` 与任意运行时识别字段。输入停顿后严格解析并经运行时 `Document` 校验；合法候选原子替换模型并更新预览，非法 JSON 或语义错误保留上一版。连续合法输入合并为一步撤销。
- **顶部工具栏**：新建响应式示例、打开 JSON、保存、另存为、导出 C++、撤销、重做、当前文件名与未保存标记。
- **Hot reload**：打开或保存文件后启用 `Hot reload 文件热重载`，Runtime 使用 UI 定时器监听入口及展开后的模块文件。外部保存经连续两次稳定观察后重载；成功后触发 `Runtime::Reloaded`，工作台同步重新读入模型、层级与 JSON 文本。输入法组字与预览指针捕获期间的编辑不会打断输入。未保存的属性/结构/JSON 编辑会先停用磁盘监听，避免旧磁盘版本覆盖新的预览；保存后自动恢复监听。
- **状态栏与运行时徽标**：显示操作结果、属性/Runtime 错误、预览视口、Runtime revision、节点数、degraded 诊断数量及内容哈希提示。

## 文档与模型

`DesignerDocument.h` 的唯一事实源是完整的 `zufyui.ui.v1` `Json` 文档，不再把节点压成私有九字段。

- 保留社区完整字段面：`schema`、`window`、`styles`、`materials`、`root`，节点上的 `id/type/style/props/children/bind/command/range/items/layout/responsive`，以及模块文档的 `include/component/tokens/images/layers`。
- 属性表与运行时 `Properties.inl` 同序同约束：尺寸、权重、填充、间距、颜色、圆角、滚动/滑杆/数值框/下拉框参数、动画秒数等共 68 个显式属性；原始 JSON 可继续携带未来字段。
- 每次属性修改先复制候选文档，经官方运行时 `runtime_detail::Document` 完整校验后才提交；失败不会改变文档、预览或撤销历史。`checked` 等绑定/布尔属性保留在原始 JSON 和绑定摘要中。
- 增删、同父重排、缩进、提级、跨父 `MoveTo` 均验证树约束、单子容器、`PageHost` 子类型和 `relativeTo` 依赖无环。根节点不能删除或移动。历史上限 160 步；同一属性或同一轮 JSON 编辑按合并键合并。
- 支持 `include` / `component` 模块入口文件的打开、原始 JSON 编辑、保存与 Runtime `LoadFile/Watch` 预览；模块展开节点由 Runtime 负责。由于 include 指向外部文件，设计器不会把展开后的节点写回入口文件。

## 真实预览与响应式

`PreviewDocument()` 在内存副本上写入当前预览视口 `window.width/height`、`minWidth/minHeight=1`、`resizable=true` 与 `Live Preview · ...` 标题，再把副本交给 `Runtime::Load()`；嵌入模式下 `Runtime` 不修改主窗尺寸和标题，设计器随后调用 `SetEmbeddedViewport()` 给根布局设置视口宽高并居中到 `PreviewDock`。这些视口覆盖不会写进用户文档。运行时使用社区同规则的 `ResponsiveBox`：

- `layout.base` / `breakpoints` / `portrait` / `landscape`，`minWidth/maxWidth/minHeight/maxHeight`；
- grid、flex、wrap、`justify/align`、gap、百分比尺寸、`calc()`、`anchor`、`x/y`、`relativeTo/side`；
- `fontSize/minFontSize/maxFontSize/textScale`、`scale`、fit-text 与相对定位依赖无环检查；
- Runtime 的键控实例复用、属性 patch、删除属性恢复默认值，以及 `var/text/number/flag` 绑定与命令。

预设在同一个 `LayoutHost` 内修改嵌入根布局的视口宽高，因此切换视口会真实触发 `ResponsiveBox` 重排；示例根布局在 720 DIP 为双栏、小于等于 620 DIP 自动变单栏。整个过程中主窗 HWND、DComp target 和预览控件树都不重建。

## 保存、热重载与 C++ 导出

`DesignerSerialization.h` 提供确定性 UTF-8 JSON 输出：对象键按 map 字典序、固定两空格缩进、无时间戳/路径/进程信息；字符串转义控制字符并保留 Unicode。保存先写同目录临时文件、`FlushFileBuffers`，再以 `MoveFileExW(REPLACE_EXISTING | WRITE_THROUGH)` 原子替换，失败清理临时文件并保留旧文件。

`DesignerCodegen.h` 输出可直接编译的官方 Runtime C++ 头文件：

```cpp
#include "ZufyUIDeclarative.h"

namespace ZufyUI::Generated {
inline constexpr wchar_t kUiDocument[] = LR"ZUFYUI( ...zufyui.ui.v1... )ZUFYUI";

inline bool Apply(::ZufyUI::decl::Runtime& runtime) {
    return runtime.Load(std::wstring_view(kUiDocument));
}
inline bool Watch(::ZufyUI::decl::Runtime& runtime, const std::filesystem::path& path) {
    return runtime.Watch(path);
}
}
```

导出物包含官方 `Runtime` 才能解释文档；它不依赖设计器源码、设计器私有格式或任何第三方库。原始字符串定界符在遇到内容冲突时自动追加下划线。若目标程序要脱离 JSON 做静态发布，应继续使用官方/社区的 `zufyui.ui.v1` 静态生成器路线；本工作台当前交付的是 Runtime 可直接消费的 C++ 头文件与规范 JSON 文件。

## 官方扩展边界与来源对应

| 社区来源 | 官方适配 |
|---|---|
| `ZufyUIDesigner.h` 的 `DesignNode / ControlFactory / DesignerDocument / DesignerCanvas` | 保留“稳定 ID 树 + 工厂组件 + 撤销历史 + 画布预览”职责，但文档改为完整 `zufyui.ui.v1`，预览改为官方 `Runtime` 直接挂载到主窗 `PreviewDock` 的 `LayoutHost` |
| `ZufyUI/detail/declarative/Properties.inl` | `DesignerDocument.h` 的单一 `AllProperties()` 表同时供目录、检查器与类型校验使用 |
| `ZufyUIDeclarative.h` / `Document.inl` / `Responsive.inl` | 直接消费官方 `ZufyUI::decl::Runtime` 与 `runtime_detail::Document / ResponsiveBox`，不修改声明式与渲染核心边界 |
| `tools/ui_edit.py` 的严格候选校验、原子写与可恢复思路 | JSON 合法候选原子替换、失败保留旧版、保存临时文件刷新落盘、Hot reload 连续观察与外部同步 |
| `docs/declarative.md` | 完整保留 `layout/responsive/materials` 等原始字段，示例与说明跟随 `zufyui.ui.v1` |

官方 `Window`、`UIElement`、主题、Provider、布局、输入与绘制核心未因设计器出现任何声明式字段或调试钩子。

## 测试

```powershell
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 `
  -Platform x64 -Configuration Release -Suite designer
```

`src/tests/modules/test_designer.cpp` 覆盖：

- 注册表全部官方组件均进入设计器目录、可添加并通过官方运行时校验；
- `PreviewDock` 在同一 Window 内承载真实根控件，桌面/手机视口重排、命中测试、非法 JSON 保留旧树和键控重载均有行为测试，并静态断言设计器源码不存在 `previewWindow_` / `ShowNoActivate` / 独立停靠流程；
- 完整 `zufyui.ui.v1` 解析、规范序列化、往返确定性、UTF-16/引号/控制字符与坏 schema 拒绝；
- 类型化属性范围/整数/颜色/edges、style 引用、command、binding、重置与合并撤销；
- 添加/删除/同父重排/缩进/提级/跨父移动/循环与单子容器拒绝；
- JSON 页合法候选提交、连续合并、非法候选保留旧版与撤销；
- 原子 JSON 文件保存/读取、Runtime C++ 导出确定性、官方 Runtime include 与宽字符串定界。

## 当前限制

- 可视化拖放尚未加入：结构编辑在层级树与检查器按钮中完成；画布用于真实运行时交互预览，不把屏幕坐标硬写回流式布局。自由定位请编辑 `Responsive` 子项的 `responsive` JSON。
- `layout / responsive / breakpoints / styles / materials / items / bind` 没有专用图形表单，使用随附 JSON 编辑器；属性页覆盖全部 `props`。
- 模块入口支持打开、JSON 编辑、保存与 Runtime 热重载，但展开后的 include/component 实例不会回写为入口文件节点；原始模块文件需在外部编辑后由 Hot reload 同步。
- 当前工作台只处理单窗口 `zufyui.ui.v1`。`zufyui.windows.v1` 多窗口清单、社区 Draw/Native 自绘节点、OpticalGlass/Motion 的未移植字段由 Runtime 明确拒绝或记录 degraded，设计器保留原始 JSON 并显示 Runtime 诊断。
- 属性编辑按单次有效提交合并撤销；不提供多选、复制粘贴、标尺/参考线/吸附或设计 token 专用编辑器。
- 视觉回归以同一主窗内的 `PreviewDock` 实际运行与布局/命中测试为准，本文件不声称已经自动验证 GPU 输出像素金图。
