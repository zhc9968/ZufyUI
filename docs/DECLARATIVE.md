# ZufyUI 声明式伴随层

`ZufyUIDeclarative.h` 是可选的 header-only C++20 伴随层，命名空间为 `ZufyUI::decl`。它同时提供两条互不冲突的作者入口：类型化的 C++ `Node`/`Var`/`mount` 构造 API，以及直接加载社区 `zufyui.ui.v1` JSON 的 `Runtime` 热重载运行时。它不包含在 `ZufyUI.h` 中，也不修改窗口、控件、样式 Provider 或渲染路径。声明式节点最终被降为普通的 `std::shared_ptr<T>` 官方控件；`Session`/`Runtime` 不是 `UIElement`，不参与测量、布局、绘制、命中或输入路由。

只要工程已有 `src/include` 包含路径，就直接包含：

```cpp
#include "ZufyUIDeclarative.h"
```

公共头会按需包含官方 Core、基础控件、组合/开关控件和输入滚动控件头。没有第三方依赖，也没有额外 `.cpp`。

## 节点、值与属性

- `Node` 是普通值对象：`id` 是稳定 ID，`type` 是组件类型，`props` 是类型化的 `Props`，`children` 保持声明顺序，`bindings` 是可移植的绑定描述，`actionName`/`.action()` 保存动作名。
- `Value` 只表示 `null`、布尔、有限浮点、宽字符串、数组和对象。数字统一存为 `double`，整数属性在写入和校验时要求精确整数。
- `Props` 是按键排序的映射；同一个节点中属性名唯一。
- ID 必须匹配 `[A-Za-z_][A-Za-z0-9_.-]{0,127}`，同一根树中不能重复。挂载时 ID 同时写入官方 `AutomationId`，可用 `Session::native<T>(id)` 找回。
- `validateNode(node)` 返回结构化 `Diagnostic`。构建器错误、`requireValid`、`toJson` 和 `exportCpp` 使用 `ZufyUI::decl::Error`。

常用构造：

```cpp
namespace zd = ZufyUI::decl;

auto view = zd::Column("root")
    .spacing(12)
    .margin(16, 12, 16, 12)
    .fillWidth()
    .add(zd::Label("title").text(L"Settings"))
    .add(zd::Card("panel")
        .padding(12)
        .cornerRadius(10)
        .add(zd::TextBox("name").placeholder(L"Your name")))
    .add(zd::Row("actions")
        .spacing(8)
        .add(zd::Button("save").text(L"Save").action("save")));
```

可挂载的类型为 `Column`、`Row`、`Card`、`Label`、`Button`、`TextBox`、`CheckBox`、`ToggleSwitch`、`Slider`、`ComboBox`、`ProgressBar`。根节点必须是 `Column` 或 `Row`。`Column`/`Row` 接受任意数量子节点，`Card` 接受零或一个子节点，其余类型为叶子。

公共属性：

| 属性 | 类型 | 适用范围与约束 |
|---|---|---|
| `width`、`height`、`minWidth`、`minHeight`、`maxWidth`、`maxHeight` | 非负有限数 | 所有类型，0–16384；同时给出下限和上限时下限不得更大 |
| `fillWidth`、`fillHeight`、`visible`、`enabled` | 布尔 | 所有类型 |
| `tooltip` | 字符串 | 所有类型，最多 4096 个 UTF-16 单元，不允许 NUL |
| `margin` | 四元数组 | `[left, top, right, bottom]`，每项 -16384–16384 |

类型专属属性：

| 类型 | 属性 |
|---|---|
| `Column`、`Row` | `spacing`：0–2048 |
| `Card`、`Button` | `padding`：0–2048；`cornerRadius`：0–512 |
| `Label`、`Button`、`TextBox` | `text`：最多 65536 个 UTF-16 单元 |
| `TextBox` | `placeholder`：最多 4096；`readOnly`：布尔 |
| `CheckBox`、`ToggleSwitch` | `label`：最多 4096；`checked`：布尔，`ToggleSwitch` 映射到 `SetOn` |
| `Slider` | `min`、`max`、`value`：-1000000–1000000；`min < max`；`step`：0.0001–1000000；`snap`：布尔 |
| `ComboBox` | `items`：最多 4096 个字符串，每项最多 4096；`selectedIndex`：-1–65535 的整数，非负值必须在 `items` 范围内 |
| `ProgressBar` | `value`：0–1 |

这些属性都映射到公开官方 setter。没有 `Color` 原始属性；主题外观应继续由官方 `ThemeManager`、`Theme`、样式类、`StyleValue` 和 `StyleProvider` 管理，避免实例色把控件从主题管理中锁定出去。

## Var、derived 与绑定

`Var<T>` 是 UI 线程亲和的小型可观察值，复制时共享同一状态：

```cpp
zd::Var<std::wstring> draft("draft", L"");
zd::Var<bool> accepted("accepted", false);
zd::Var<float> level("level", 20.0f);

auto canSave = zd::derived(accepted, draft, [](bool ok, const std::wstring& text) {
    return ok && !text.empty();
});
auto progress = zd::derived(level, [](float value) { return value / 100.0f; });
```

`Set` 忽略相同值和同一状态通知期间的重入写入；订阅返回显式清理函数，通常由 `Session` 持有。`derived` 当前支持一个或两个直接依赖，结果变化才通知下游。所有回调和控件更新应在 UI 线程执行；层内不创建线程、定时器或隐藏的消息泵。

节点绑定方法：

| 构建器 | 目标 | 模式 |
|---|---|---|
| `bindText(Var<std::wstring>, BindingMode)` | `Label`、`Button`、`TextBox` | 默认 `OneWay`；仅 `TextBox` 且源为 `Var` 时允许 `TwoWay` |
| `bindText(Derived<std::wstring>)` | 同上 | 只读单向 |
| `bindChecked(Var<bool>, BindingMode)` | `CheckBox`、`ToggleSwitch` | 默认 `TwoWay` |
| `bindChecked(Derived<bool>)` | 同上 | 只读单向 |
| `bindNumber(Var<float>, BindingMode)` | `Slider`、`ProgressBar` | 默认 `TwoWay`；仅 `Slider` 可双向 |
| `bindNumber(Derived<float>)` | 同上 | 只读单向 |
| `bindEnabled(Var/Derived<bool>)`、`bindVisible(...)` | 任意节点 | 单向布尔标志 |

双向适配器在“模型推送到控件”和“控件信号写回模型”两侧共用一个重入保护；控件 setter 和 `Var::Set` 又都会跳过相同值，因此一次用户输入只写模型一次，一次模型更新也不会被控件信号写回形成环。静态 `text`/`checked`/`value`/`enabled`/`visible` 与同属性绑定同时存在会被校验拒绝。

`ObservableList`、集合差异、任意表达式、字符串路径和把任意控件逻辑脚本化不在当前范围内。

## ActionMap、mount 与生命周期

```cpp
Window window; // 通常已经 Create；mount 只调用公开 SetRootLayout
int saved = 0;
auto session = zd::mount(window, view, zd::ActionMap{
    { "save", [&] { ++saved; } }
});

auto root = session.native<ColumnBox>("root");
auto save = session.native<Button>("save");
auto unknown = session.native<UIElement>("missing"); // nullptr
```

`mount` 先执行完整结构、属性、绑定和类型校验，再创建原生对象、应用属性、按公开 `AddChild`/`SetContent` 连接子节点、安装绑定与动作，最后 `Window::SetRootLayout`。动作只允许出现在 `Button` 上，动作名在挂载时必须存在于 `ActionMap`；按钮 `Clicked` 到达后调用对应 `std::function<void()>`。

`Session` 只能移动，不能复制。析构或显式 `close()` 时：

1. `ConnectionGroup::disconnectAll()` 断开控件信号到模型的连接；
2. 逆序调用 `Var`/`Derived` 订阅清理函数；
3. 释放 `Session` 对原生控件的查找表。

窗口仍拥有已经挂载的布局，因此销毁 `Session` 相当于卸载声明层的响应式连接，不会擦除窗口中的原生控件。需要完全替换界面时再次 `mount` 即可；需要继续使用命令式 API 时，`native<T>(id)` 返回真正的官方 `shared_ptr<T>`，可以调用其全部公开方法。`Session` 不保留一套影子属性，也不在控件与声明描述之间双向反射。

## JSON 文档

`parseJson(string_view)` / `stringify(Value, pretty)` 是通用严格 JSON 入口；`parseNode(string_view)` / `toJson(Node, pretty)` 使用版本化节点文档。通用解析器限制 1 MiB 输入、64 层嵌套和 50000 个值，拒绝重复键、前导零、非有限数、非法 UTF-8、未配对代理项、尾随内容和字符串内未转义控制字符。对象键为 ASCII；字符串值支持完整 UTF-8 与 `\u` 转义。

节点文档格式：

```json
{
  "root": {
    "id": "root",
    "type": "Column",
    "props": { "spacing": 8 },
    "children": [
      {
        "id": "draftBox",
        "type": "TextBox",
        "props": { "placeholder": "Draft" },
        "bindings": [
          {
            "property": "text",
            "source": "draft",
            "sourceType": "var",
            "valueType": "string",
            "mode": "twoWay"
          }
        ],
        "children": [],
        "action": ""
      }
    ],
    "bindings": [],
    "action": ""
  },
  "schema": "zufyui.decl.v1"
}
```

`toJson` 总是输出规范化键顺序、固定缩进和最短整数值表示，因此同一模型重复序列化文本相同。解析后再序列化在语义上往返一致。`parseNode` 返回 `NodeParseResult`：语法失败位于 `error.offset`；结构或属性失败同时带 `diagnostics`，错误码包括 `E_TYPE`、`E_UNKNOWN_PROP`、`E_PROP_RANGE`、`E_DUPLICATE_ID`、`E_CHILDREN`、`E_RANGE_ORDER`、`E_SELECTION`、`E_BINDING_CONFLICT`、`E_BINDING_MODE` 等。

运行时安装绑定需要 C++ 的 `Var`/`Derived` 对象和类型化适配器。JSON 中的 `bindings` 是代码生成用的稳定描述；直接从 JSON 得到的节点可以校验、保存和导出，但 `mount` 会明确拒绝没有运行时安装器的绑定，避免静默忽略。

## 确定性 C++ 导出

```cpp
std::string header = zd::exportCpp(view, "SettingsView");
```

导出器先执行与 JSON/挂载相同的校验，然后生成只包含 `"ZufyUIDeclarative.h"` 的头文件片段。函数位于 `ZufyUI::decl::generated`，声明为 `inline Node SettingsView(...)`。所有绑定源成为函数参数：普通源为 `Var<T>&`，派生源为 `Derived<T>&`；同一名字和类型只声明一次，同名不同类型、保留字函数名和无效参数名会报错。

```cpp
// 由上面的带绑定 view 导出后，在应用代码中：
auto node = generated::SettingsView(draft, accepted, canSave, progress);
auto session = zd::mount(window, node, actions);
```

导出文本固定：属性按名称排序，随后是绑定声明顺序、动作、按原顺序嵌套的子节点；浮点使用最短可往返 `float` 字面量并带 `f`，宽字符串输出为 ASCII C++ 转义，非 BMP 字符用 `\UXXXXXXXX`。动作只导出名称，不序列化可调用对象；应用仍通过 `ActionMap` 注入逻辑。派生计算函数也不序列化，而是作为 `Derived<T>&` 参数由调用方提供。

同进程内可用生成代码调用 `mount`；静态构建可把生成头直接加入工程。它不嵌入 JSON，不依赖设计器、Python、`ZufyUIDsl.h` 或旧社区 `ViewBindings`。

## `zufyui.ui.v1` JSON 运行时与热重载

社区版声明式运行时按 `zufyui.ui.v1` 直接移植到独立伴生层，公共入口为 `ZufyUI::decl::Runtime`（同时提供 `ZufyUI::DeclarativeView` 兼容别名）。运行时把 JSON 展开并降为官方控件树，**不会把 JSON 节点、ViewModel 或绑定逻辑塞进 `Window`、`UIElement` 或渲染核心**。

```cpp
#include "ZufyUIDeclarative.h"

Window window;
window.Create(900, 640, L"Quick note");

ZufyUI::decl::Runtime runtime(window);
runtime.Model().Text(L"draft")->Set(L"");
runtime.Action(L"store", [&] { /* 保存草稿 */ });

// Watch 内部 LoadFile 一次，然后由 Window 的 UI Timer 轮询。
if (!runtime.Watch(L"ui/main.json", 125))
    OutputDebugStringW(runtime.LastError().c_str());
```

公共 API：

| API | 作用 |
|---|---|
| `Load(wstring_view)` / `Apply(wstring_view)` | 解析内存中的完整 `zufyui.ui.v1` 文档；`Apply` 是 `Load` 的别名。调用时先停止文件 `Watch`，即使解析失败也不会继续轮询；安装成功后释放上次文件快照 |
| `Runtime(Window&)` / `Runtime(Window&, LayoutHost&)` | 前者安装为窗口根布局；后者把声明式根直接挂入现有 `LayoutHost`（例如设计器中央预览或 Demo 舞台），共用同一 Window/DirectComposition 树，不创建嵌套窗口、子 HWND 或第二张合成表面 |
| `LoadFile(path)` | 严格读取 UTF-8 JSON，展开本地 Modules，加载根树并记录源文件快照；以绝对路径做词法规范化后比较入口。同一文件名的相对路径及含 `.` 的等价写法保留监听，切换入口先释放旧 Watch |
| `EntryPath()` | 最近成功安装的文件绝对路径。首次加载前或成功安装内存文档后为空 |
| `Watch(path, intervalMs = 125)` | 首次 `LoadFile` 后创建 UI 线程 Timer；空闲轮询先用时间戳/大小签名快速拒绝，定期及存在待处理变化时重算内容哈希，并把引用图片资产纳入同一快照 |
| `StopWatching()` / `PollOnce()` | 停止轮询；`PollOnce` 也可在测试或宿主自定义消息循环中主动调用 |
| `Model()` | 返回 `ViewModel`：`Text/Flag/Number/Tint` 可观察字段与命令表 |
| `Action(name, fn)` / `Action(name)` / `OnCommand` | 注册动作；`fn` 可为无参回调或 `void(const EventContext&)` 回调；单参数查询重载返回可调用 `std::function<void()>` |
| `Find(id)` / `Native<T>(id)` | 用稳定 ID 找回真正的 `std::shared_ptr<UIElement/T>` |
| `Status()` / `Diagnostics()` / `Revision()` / `ContentHash()` | 运行时状态、结构化降级诊断、成功版本号与最近一次内容哈希 |
| `IsEmbedded()` / `SetEmbeddedViewport(w, h)` | 查询是否挂入 `LayoutHost`；嵌入模式下只设置根布局视口宽高并居中，不改变宿主 Window 的尺寸、标题或根布局；视口尺寸在后续热重载和根替换后自动重放 |
| `Reloaded` | `ZSignal<>`，仅在 `Watch` 成功替换后触发，不包含首次加载 |

`ViewModel::Text/Flag/Number` 返回 `std::shared_ptr<Observable<T>>`，支持 `Get()`、`Set(value)`、`Subscribe(fn)`。它按字符串键存储社区版已支持的文本、布尔和数值字段；与 C++ 构造 API 的强类型 `Var<T>`/`Derived<T>` 互不干扰。

### 组件与属性

`Runtime` 的组件清单只有一个事实源：`ZufyUI/declarative/runtime/Registry.h` 的 `runtime_detail::Components()`，当前共 86 个官方内置视觉控件。文档校验、工厂创建、设计器组件库、Demo 与自动覆盖测试全部消费这张表，不能再各自维护白名单。

- 布局与容器：`Responsive`、`ColumnBox`、`RowBox`、`GridLayout`、`LayoutHost`、`Card`、`PageHost`、`Page`、`ScrollViewer`、`Expander`、`ExpanderHeader`、`SplitView`、`Drawer`。
- 基础/输入：`ScrollBar`、`Label`、`Button`、`SplitButton`、`TextBox`、`TextEdit`、`CheckBox`、`ToggleSwitch`、`Slider`、`RangeSlider`、`NumberBox`、`ProgressBar`、`ProgressRing`、`ComboBox`、`AutoCompleteBox`、`RadioButton`、`RadioGroup`、`Breadcrumb`、`SegmentedControl`、`Rating`、`SearchBox`、`ColorPicker`、`ColorPalette`、`HotKeyBox`、`ShortcutRecorder`、`TagInput`、`FormField`、`PathPicker`、`FileDropZone`。
- 日期、导航与反馈：`DatePicker`、`TimePicker`、`DateTimePicker`、`DateRangePicker`、`Calendar`、`MenuBar`、`StatusBar`、`TabView`、`SettingsList`、`NavigationView`、`InfoBar`、`Notification`、`Badge`、`Tag`、`Pagination`、`Skeleton`、`FontIcon`、`EmptyState`、`Stepper`、`ToastStack`。
- 数据、图表与专业控件：`ListView`、`TableView`、`TreeView`、`DataGrid`、`BarChart`、`LineChart`、`PieChart`、`LogViewer`、`CodeEditor`、`TerminalView`、`HexView`、`JsonViewer`、`MarkdownView`、`MarkdownEditor`、`ImageViewer`、`DockingManager`、`RibbonBar`、`DiagramCanvas`、`DrawSurface`、`CaptionButton`、`TitleBar`、`DefaultTitleBar`。
- 原生承载出口：`HwndView`、`WebView` 可以被清单实例化，用于宿主注入外部 HWND；声明式同窗嵌入预览不会为它们创建嵌套窗口，未注入内容时保持空宿主。需要同表面合成的页面仍使用官方 ZufyUI 控件树。

`style` 可引用顶层 `styles` 属性集，`props` 覆盖样式属性；`margin` 为 `[left, top, right, bottom]`，颜色为 `#RRGGBB` 或 `#AARRGGBB`。属性表面从原来的 68 项扩展到几何、排版、颜色、输入范围、文本编辑、日期/时间、列表/表格/树、图表系列、DrawSurface 图形、TabView/导航/抽屉/浮层状态等结构化字段。`items/headers/categories/labels/values/series/rows/columns/nodes/links/bytes/shapes/colors` 通过公开 setter 注入真实控件数据，不把 JSON 对象留在渲染性能热路径。

复合容器不再只是静态数据占位，而是真正承载声明式子节点：

- `GridLayout.children`：任意子节点，子节点可用 `props.gridRow/gridColumn/gridRowSpan/gridColumnSpan/gridHAlign/gridVAlign` 指定格位与跨度；未指定时按 `columns` 自动流式放置。
- `Expander.children`：恰好一个任意内容节点；`SplitView.children`：依次映射为 first/second 两个 pane；`Drawer.children`：依次映射为主内容与侧面板，最多两个。
- `TabView/RibbonBar.children`：每个直接子节点成为真实页签内容；标题取 `props.items[i]`、子节点的 `props.tabTitle` 或文字回退，`props.tabClosable` 控制关闭按钮。
- `NavigationView.children`：每个直接子节点成为真实导航页内容，标题来源同上。
- `Card/Page/ScrollViewer/LayoutHost` 维持单内容语义；`PageHost` 只接收 `Page` 子节点。

`ListView` 可用 `props.buttonMode/buttonSpacing/itemIcons/itemDisabled/itemHeights/itemValues` 还原原版分组导航或富行：这些数组与 `items` 按行对应，`itemDisabled=1` 的组标题行不参与选择，`itemValues` 把源行映射回业务索引（-1 表示组标题）。`selectedIndex` 绑定时 Runtime 自动在“模型业务索引 ↔ 源行号”之间转换，因此分组标题不会把 `pageIndex` 错位。

`TableView`、`DataGrid` 与 `TreeView` 的 `props.stretchLastColumn` 直接映射到公开 `SetStretchLastColumn(bool)`（缺省 `true`）：可见列总宽小于视口时最后一个可见列吸收剩余宽度，隐藏末列时自动回退到前一个可见列；`GetColumnWidth` 仍保留配置值，滚动范围与命中几何使用同一显示度量。`SearchBox.placeholder` 转发到 `SetPlaceholder` 且复合按钮保持在自身 bounds 内。

图片资源字段 `props.src` 可用于 `Label` 与 `ImageViewer`：支持 `data:image/...;base64,...` 内嵌 URI，也支持 `LoadFile/Watch` 文档目录下的 `.png/.jpg/.jpeg/.bmp/.gif/.tif/.tiff` 相对路径。路径同样拒绝绝对路径、盘符、反斜杠、`..`、reparse/symlink，文件上限 8 MiB；`ImageViewer` 可在无原生 C++ 注入的情况下直接显示图像。顶层 `window` 还支持 `theme: light|dark` 与 `backdrop: none|acrylic|mica`。

所有属性最终通过官方公开 setter 写入：

| 领域 | 运行时行为 |
|---|---|
| 几何与状态 | `width/height/min/max/weightX/weightY/fill/visible/enabled/margin/tooltip` 直接映射官方 API |
| 主题与文本 | `fontSize/fontWeight/fontFamily`、`foreground/background/hoverBackground/pressedBackground/borderColor/focusBorder/focusBackground` 映射官方颜色与字体 API；Button 使用 `SetColors` 保持三态一致 |
| 输入范围 | `range` 配置 Slider/NumberBox；`items` 配置 ComboBox；`value`、`selectedIndex` 在每次重载后重新校验 |
| 滚动条 | `barWidth/barMinLength/barHitExtra/barIdleSeconds/barAutoShrink/barShrunkRatio/barThumbInset/barTracks/barThumbs/barHoverSpeed` 经 `ScrollBarStyle` 与公开 setter 应用 |
| 显式降级 | `ProgressBar.animationSeconds`、ScrollViewer `edgeBounce/barHoverScale/barHoverTrack/barDragTrack/barDragThumb` 无官方对应 API，接受文档但记录 `D_DEGRADED_PROPERTY`，不会静默声称生效 |

### 绑定与动作

JSON 节点的 `bind` 对象与社区版一致：

| `bind` 属性 | 目标控件 | 行为 |
|---|---|---|
| `text` | Label、Button、TextBox、TextEdit/CodeEditor/TerminalView/MarkdownView、MarkdownEditor | Label/Button 只读模型；TextBox 与 TextEdit 系列双向；MarkdownEditor 当前为模型单向 |
| `placeholder`、`label`、`tooltip` | 对应公开属性的控件 / 任意控件 | 模型 Text → 控件；适合做动态提示、标题和说明 |
| `checked` | CheckBox、ToggleSwitch、RadioButton | 双向 Flag |
| `value` | Slider、NumberBox、ProgressBar、ProgressRing、Rating | Slider/NumberBox/Rating 双向；进度类单向并夹到合法范围 |
| `low`、`high` | RangeSlider | 两个 Number 字段经同一个原子适配器双向同步区间端点；初始化一次性写入两端，避免原生交换破坏初值 |
| `selectedIndex` | ComboBox、AutoCompleteBox、ListView、TabView/RibbonBar、RadioGroup、SegmentedControl、PageHost | 除 PageHost 单向导航外，其余均把用户选择写回 Number；模型值必须是合法索引或（列表/下拉）允许 -1。PageHost 初始化用瞬时定位，后续变化调用 `NavigateTo()` 播放真实转场动画；ListView 可经 `itemValues` 映射分组行 |
| `expanded`、`open` | Expander、Drawer | Flag 双向驱动展开/抽屉状态 |
| `query`、`path`、`title`、`mode` | SearchBox、Breadcrumb/PathPicker | 查询、路径、标题以及 PathPicker 的 `openFile/saveFile/folder` 模式同步到真实控件 |
| `enabled`、`visible` | 任意控件 | 模型 Flag → 控件 |
| 自定义 `PropertyAdapter` | 通过 `RegisterComponent<T>().Property(...)` 注册的任意组件 | 按 schema 的 `boolean` / `number` / `integer` / `string` 走通用单向模型 → 属性绑定，不依赖内置类型分支；双向通知由组件自行暴露 Event 或后续绑定适配器提供 |

双向桥在模型推送和控件信号回写两侧共用重入保护；重载时先逆序释放 `Observable` 订阅并 `ConnectionGroup::disconnectAll()`，再挂接新绑定，避免重复监听和写回环。同一属性不能同时出现在 `props` 与 `bind` 中：绑定属性的初值由 ViewModel 提供。

`"command":"save"` 保留为 Button 点击的简写。更通用的事件用节点 `events` 对象声明，键是输入事件，值是 C++ 宿主通过 `Runtime::Action(name, fn)` 注册的命令名：

```json
{"id":"level","type":"Slider","bind":{"value":"level"},"events":{"valueChanged":"onLevel"}}
```

支持 `click`/`clicked`、`toggled`、`textChanged`、`returnPressed`、`valueChanged`、`released`、`rangeChanged`、`selectionChanged`、`itemClicked`/`itemDoubleClicked`、`cellClicked`/`cellDoubleClicked`、TreeNode `nodeClicked`/`expandChanged`、`expandedChanged`、Drawer `openChanged/opened/closed`、`splitChanged`、`dropDownOpened/dropDownClosed`、`submitted`、`search/cleared`、`colorChanged`、`chordChanged`、`rejected`、`tagsChanged`、`pageChanged`、`dateChanged/timeChanged`、`scrollChanged`、`rowClicked`。`selectionChanged`/单元格事件同时覆盖 `DataGrid`，`DiagramCanvas.SelectionChanged` 也已接线。命令执行在 UI 线程；结构化参数写入 `EventContext`。

### 公开组件注册与扩展

`RegisterComponent<T>(name, factory)` 把任意官方控件或第三方 `UIElement` 子类注册进同一个 `zufyui.ui.v1` 注册表，无需修改 Runtime、Document 或 Controls 源文件。`T` 必须继承 `UIElement`；工厂返回真正的 `std::shared_ptr<T>`。注册是元数据操作，控件实例化和 setter 仍在 UI 线程执行。

```cpp
using namespace ZufyUI::decl;

auto token = RegisterComponent<MyGauge>(L"MyGauge")
    .Group(L"thirdparty")
    .Property<float>(L"value", &MyGauge::SetValue,
        { L"number", 0.0f, 100.0f }, &MyGauge::GetValue)
    .Event(L"valueChanged", &MyGauge::ValueChanged)
    .Lifecycle([](MyGauge& g) { g.Attach(); },
               [](MyGauge& g) { g.Detach(); })
    .Commit();
```

`token` 是 RAII 注销句柄，必须存活到不再需要该组件定义；移动后旧令牌为空，析构或 `Reset()` 只注销自己注册的那一代，不会误删后来同名的覆盖项。`Components()`、`FindComponent()`、`ComponentNames()` 的旧查询接口仍可用；它们返回借用视图，在注册表发生变更后应重新查询。需要长期持有定义时使用 `ComponentRegistry::Default().Capture()` 获取不可变快照。

`ComponentBuilder<T>` 的显式能力如下：

| 构建器 | 作用 |
|---|---|
| `Property<V>(key, setter, schema, getter, reset, validate)` | 声明一个由 JSON 校验并写入真实控件的属性。`V` 可为 `float/int/bool/std::wstring/Color/Thickness/std::vector<std::wstring>/std::vector<float>/ComponentJson`；`schema.kind` 支持 `number/integer/boolean/string/color/edges/stringList/numberList/json/date/time/dateTime`。`validate` 可添加跨字段或枚举约束。 |
| `Event(key, ZSignal<Args...> T::*)` | 把公开信号接到当前 `ViewModel` 命令；事件参数自动写入 `EventContext`。也可用 `Bind(key, binder)` 适配非标准信号或自定义触发条件。 |
| `Children(policy, attach, clear)` | 声明自定义容器如何附加/清空子节点。`ChildPolicy::Many` 为任意子节点，`OptionalOne/RequiredOne` 为单内容容器，`Leaf` 为叶控件。容器必须同时提供 `attach` 与 `clear`。 |
| `Root()` | 标记派生自 `Layout` 的根容器；JSON 根节点只能使用带此标记的定义。 |
| `Hydrate(fn)` | 对数组、矩阵、节点树等结构化属性做一次性完整水合；Runtime 会先完成标量属性写入。 |
| `Lifecycle(mount, unmount)` | 实例挂载/卸载回调；热重载复用同一实例时不重复 mount，实例重建和 Runtime 销毁时成对调用。 |
| `Group(name)` / `Commit(mode)` | 设置设计器/清单分组并提交；默认 `RegistrationMode::Unique`，同名覆盖只允许第三方定义使用 `ScopedOverride`，内置 86 个名称受保护。 |

事件命令可以继续使用无参 `Runtime::Action(name, []{ ... })`，也可以接收 `EventContext`：

```cpp
runtime.Action(L"gaugeChanged", [](const EventContext& e) {
    // e.id / e.type / e.event / e.command 描述来源；
    // 常见参数：boolean、number、secondNumber、index、text；
    // 结构化参数：dateTime / secondDateTime、chord、nodeText / nodeDepth、tags。
    UseValue(e.number.value_or(0.0));
});
```

`EventContext` 由信号适配器自动填充，不再要求宿主先 `Native<T>(id)` 再猜测参数。命令没有注册时，Runtime 记录 `D_UNBOUND_COMMAND` 诊断；之后通过 `Action`/`OnCommand` 注册或清除命令时会立即刷新该诊断，无需重新加载文档。修改或删除组件属性定义后，文档使用稳定的定义快照；同名定义被替换时，按定义身份强制重建实例并重挂事件和生命周期。自定义控件与容器同样参与键控复用、属性重置、热重载和诊断。

### 键控复用与结构更新

重新 `Load`/`Apply`/`LoadFile` 或热重载时，同一 `id` 且同一 `type` 的控件保留原来的 `std::shared_ptr<T>` 实例；节点按 ID 匹配，不按位置。运行时只对发生变化的属性调用公开 setter，属性被删除时按首次创建时捕获的原生默认值恢复。

结构更新流程：

1. 先完整解析并校验新文档；解析失败不触碰现有控件树。
2. 对纯官方内置节点构建脱离窗口的影子树做属性/资源/结构预验证；第三方注册组件可能带有可观察的工厂副作用，因此不重复调用其工厂，而由提交事务保护。
3. 为每个节点决定复用或新建，并在创建新控件时先捕获 `NativeDefaults` 再应用 JSON 属性。
4. 断开旧绑定，记录 `PageHost` 当前页、Tab/Nav 无显式覆盖时的选中项、旧根与当前焦点。
5. 仅清空子列表/内容发生变化的旧容器；未变化容器的滚动位置、输入状态和子树连接保持不动。Grid 格位、Tab/Nav 标题或 items 变化会使对应复合容器重新挂接真实子树。
6. 按新文档重新挂接子控件，支持增删、同级重排、跨父移动和上述复合容器语义；`PageHost` 若当前页仍存在则恢复该页，Tab/Nav 无显式 `selectedIndex` 时恢复旧选择，显式声明/绑定值优先。
7. 重新启用绑定与命令，复用焦点仍存在且窗口未重新聚焦时恢复焦点。提交阶段若自定义 reset/set/clear/attach 抛异常，Runtime 会摘除半更新根与旧控件、触发已挂旧组件的 `unmount`，再用最近一次成功文档重建并恢复绑定；调用方仍收到本次失败原因，`Revision` 不增加。

`Window::SetRootLayout` 只在根变化时替换旧根；同一根下是受控的边缘重挂与属性 patch。运行时只读取公开 `GetChildren/GetParent/GetArrangedRect` 等接口，不访问核心私有字段。

### Responsive 布局

`Responsive` 是伴生层独立实现的 `ResponsiveBox : public ColumnBox`，不修改官方 `ColumnBox`/`RowBox`。布局规则编译一次为 `Length`/`Rule`，在 `ArrangeOverride` 中应用，支持：

- `base`、`breakpoints`（最多 64 个，按 `minWidth/maxWidth/minHeight/maxHeight` 命中，按声明顺序覆盖）、`portrait`、`landscape`；
- 子项与容器规则中的 `gap/columnGap/rowGap`、百分比 `width/height`、`calc()` 仿射表达式（`w`、`h`、加减乘除与括号，128 字符内、最多 16 层）；
- 容器 `mode: column | grid | flex`、`columns`、`rowHeight`、`justify: start|center|end|spaceBetween`、`align: start|center|end|stretch`、`wrap`；
- 子项 `grow/shrink`、`x/y`、九宫格 `anchor`、`position: flow|absolute`、`relativeTo` + `side: below|right|above|left|overlap`，并校验 sibling 依赖无环；
- `fontSize/minFontSize/maxFontSize/textScale` 以及字号规则移除后恢复子控件原字体。

`fitText` 与 `animateReflow` 被接受但分别记录 `D_DEGRADED_LAYOUT`：官方字体拟合与重排动画由控件/呈现层负责，伴生层不复制这套逻辑。

### Modules、tokens 与组件实例

默认以入口 JSON 所在目录解析引用。C++ 宿主可显式提供额外目录、内存和查找回调。JSON 里的逻辑路径统一用 `/`，不接受绝对路径、盘符、反斜杠、空段、`.`、`..` 或设备名。内置目录查找拒绝根目录以下的重解析点。宿主指定的根目录和回调返回的路径需要可信。

- `"include":"extra.json"`：把完整节点文件插入当前 `children`；循环/重复 include、超过 128 个独立 JSON 来源或源文本累计超过 1,048,576 个 UTF-16 代码单元 均失败。
- `"component":"components/item.json","id":"badge","args":{...},"overrides":{...}`：模板根 id 使用实例 id，模板内稳定 ID 变成 `实例id.局部id`；`args` 写入该实例的 token 作用域，`overrides` 覆盖属性但不能改 `type/id/children/component/include/template` 等结构字段。
- 顶层 `tokens` 可以是对象或外部 JSON 文件；`tokenThemes/tokenTheme` 选择激活主题；`{"$token":"accent"}` 在标量位置展开，循环或缺失 token 直接报错。
- `materials` 可以是对象或外部文件；节点 `material` 合并其 `props/motion/glass/effects`。`motion/glass/effects` 记录 `D_DEGRADED_VISUAL`。

### JSON 查找与混合来源

使用 `ZufyUIDeclarative.h`。单独读取资源可只包含 `ZufyUIResources.h`。`Load(source)` 适合内联文档。多文件 UI 即使全在内存，也用逻辑名调用 `LoadFile` 或 `Watch`。下例中的 `window` 已创建，保持 `ui` 存活至消息循环结束。

```cpp
using namespace ZufyUI;
decl::Runtime ui(window);
auto& files = ui.Resources();
files.SetResourceRoot(L"D:/project/ui");
files.AddSearchPath(L"D:/shared/ui");
files.MountDirectory(L"@theme", L"D:/themes/blue");
files.PutText(L"main.json", R"({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"include":"pages/home.json"}]}})");
files.PutText(L"pages/home.json", R"({"id":"welcome","type":"Label","props":{"text":"Home"}})");
files.SetPolicy(ResourcePolicy::FileFirst);
files.SetPolicy(L"main.json", ResourcePolicy::EmbeddedOnly);
files.SetPolicy(L"@theme/**", ResourcePolicy::FileOnly);
files.OnResourceMissing([](const ResourceRequest& request) {
    if (request.kind == ResourceKind::Include && request.name == L"pages/help.json")
        return ResolveResult::File(L"D:/support/help.json");
    return ResolveResult::Pass();
});
if (!ui.Watch(L"main.json")) OutputDebugStringW(ui.LastError().c_str());
```

- 此例固定使用内存入口。磁盘上的 `pages/home.json` 可覆盖内存页，删除覆盖后恢复内存版本。文件内容损坏或拒绝访问会报告错误。单个 JSON 上限 4 MiB，引用图片上限 8 MiB。
- `SetResourceRoot` 指定相对入口的根目录。没有挂载和内存项时，普通相对入口按进程当前目录固定为绝对路径。绝对入口以父目录为基准。普通引用先尝试入口的逻辑目录，再尝试根下的名称。启用 `SetRelativeToRequester(true)` 会先尝试引用方所在的逻辑目录。使用 `@theme/colors.json` 明确指定别名。
- `SetFileResolver` 在内置查找前执行，`OnResourceMissing` 只处理未命中。两个回调均可查询 `name/kind/entry/requester/baseDirectory/isReload`，返回 `Pass()`、`File(path)`、`Bytes(utf8)` 或 `Fail(message)`。显式返回文件或字节仍受 `FileOnly` / `EmbeddedOnly` 约束。自定义来源变更时调用 `NotifyResourceChanged()`。回调内不可重入或改写管理器。
- 每个候选名先匹配精确规则，再匹配最长的 `目录/**`，最后用全局策略。`FileFirst` 为默认，`EmbeddedFirst` 优先内存，`MountOrder` 先查直接注入项和根，再按挂载顺序。可用 `Remove` 撤销注入、`Unmount` 撤销挂载。
- `PutText/PutBytes` 持有数据。`MountMemory` 需要保持不可变缓冲区有效的共享 owner，`MountEmbedded` 需要静态数据或等效 owner。保留 `Open` 返回的 `ResourceData` 才能继续使用其字节视图。`SetCacheBudget` 默认为零，`Preload/Evict/TrimCache/ClearCache/GetStats` 管理直接读取的文件字节。预算不含内存来源、已返回的数据、控件或解码图片。Runtime 重载强制重新读取并复核文件。
- 管理器与 Runtime 在同一 UI 线程使用。通过 `SharedResources()` 和 `SetResources(...)` 共享配置，在启动 Watch 前接好。应用打包、外部文件释放、DLL 和自定义异步等待页见 [ZufyApp 规划](../app_todo.md)。

### 按需打开完整页面

`LazyPages` 接收已经挂在窗口中的 `LayoutHost`。每个路由指向带 `schema` 和 `root` 的完整文档，拥有独立 Runtime、ID 和 ViewModel。`include` 仍会在加载所属文档时立即展开。

```cpp
using namespace ZufyUI;
auto outlet = std::make_shared<Card>();
window.GetRootColumnBox()->AddChild(outlet);
decl::LazyPages pages(window, outlet);
pages.Resources().SetResourceRoot(L"D:/project/ui");
pages.SetCacheLimit(2);
pages.Add(L"home", L"home.json");
pages.Add(L"detail", L"detail.json", decl::LazyPages::Retention::ReleaseOnLeave,
    [](decl::Runtime& page) { page.Action(L"save", [] { /* save */ }); }, true);
if (!pages.Navigate(L"home")) OutputDebugStringW(pages.LastError().c_str());
```

`Add` 只登记路由。`Navigate` 在 UI 线程同步加载，失败保留当前页面。最后一个参数控制活动页 Watch，离开时停止。默认最多缓存三个非活动页，按最近使用顺序淘汰。设为零或使用 `ReleaseOnLeave` 可在离开时释放。未开启 Watch 的缓存页在资源版本未变化时直接复用，外部文件更新可主动通知或 `Evict` 非活动页。`Current()` 返回借用指针，切页或淘汰后重新获取。路由器应先于窗口析构。

### 声明式组件展厅

[展厅](../src/ZufyUIDeclarativeDemo/README.md) 的入口为 `ui/main.zufyui.json`，主界面由侧栏搜索、分组导航、PageHost 与状态栏组成。默认导航含 10 个分组标题和 30 个可选页面。每页对应一个 `ui/pages/NN_*.json` 模块，通过 `include` 展开。默认构建的 `build/demo/x64/Release/ZufyUI.exe` 直接读取内嵌 JSON 和图片。运行时传入 `src/ZufyUIDeclarativeDemo/ui/main.zufyui.json` 路径可切换到文件热重载。

C++ 宿主只创建唯一主 `Window`、初始化 ViewModel 字段、注册 `Runtime::Action`、按启动参数调用 `LoadFile` 或 `Watch` 并更新声明式状态栏。主页面可见控件树来自 JSON；声明式语法无法直接表达的官方能力由 C++ 宿主调用公开 API 后注入，包括富文本 Button `SetContent`、官方 `FileDialog` / `PathPicker` 配置、同步/异步列表表格树 Provider、自定义 `StyleProvider`、多窗口/托盘/任务栏、同进程 `HwndView` 和真实 WebView2 控制器。宿主注入不会把 JSON 或 ViewModel 放入渲染核心，也不会为设计器预览创建嵌套窗口。

### 热重载

`Watch` 采用以下闭环：

1. 首次加载成功后记录入口、模块、外部 tokens/materials、图片及可能覆盖它们的缺失文件。可通过 `ResourceDigests()` 查询已提交来源与 SHA-256。
2. 窗口定时器默认每 125 ms 检查文件时间、大小与资源管理器版本。遇到 `*.updating` 标记暂缓。每 16 次轮询及有待确认变更时复核内容，可发现时间和长度都没变的编辑。
3. 连续两次变更快照一致才尝试重载。失败保留上一版界面和图片，设置 `LastError()`，500 ms 后可重试。成功更新 `Revision()`、`ContentHash()` 并触发 `Reloaded`。
4. 默认首次失败返回 false。提前调用 `SetWaitForResources(true)` 后，`Watch` 返回 true 只表示已启动监听。检查 `Root()` 和 `LastError()` 判断首屏是否就绪。切换入口或调用 `Load` 会停止旧监听。

`LoadFile` 在安装前再次核对磁盘内容与已解析文本一致，避免“读取过程中文件又变了但仍用旧内容”。资产文件摘要变化时，即使 `props.src` 字符串未变，也会对复用的 `Label`/`ImageViewer` 重新解码应用。顶层 `window` 块按字段差异应用：重载不会重设用户手动调整的尺寸/标题，窗口主题使用窗口级 `SetTheme`，不会改写进程级 `ThemeManager`。`StopWatching`/析构会停止 Timer 并断开连接；`Runtime` 析构会先从窗口或 `LayoutHost` 摘除自己拥有的根，再触发自定义 `unmount`。

### 诊断与明确拒绝项

`Status().diagnostics` 与 `Diagnostics()` 保存最近一次成功加载的结构化诊断，`IsDegraded()` 为真时界面/工具可提示部分能力未完全生效：

- `D_DEGRADED_PROPERTY`：属性被接受但官方控件无对应能力（例如 ProgressBar `animationSeconds`、ScrollViewer `edgeBounce` 等）。
- `D_DEGRADED_VISUAL`：`effects`、`motion`、`glass` 或 material 中的这些组被保留在文档语义中但不绘制。
- `D_DEGRADED_LAYOUT`：Responsive `fitText`、`animateReflow`。
- `D_DEGRADED_WINDOW`：`window` 中除 `title/width/height/minWidth/minHeight/resizable/background/theme/backdrop` 外的社区窗口装饰字段。

以下社区专有能力在官方伴生层没有对应实现时会**明确失败**，不会静默生成空控件或错误画面：

- `Draw`、`Native`、节点 `layers`/`machine`：报 `Unsupported community visual component ...` 或 `Unsupported Draw layers/machine ...`。
- 顶层 `images`：报 `images require Draw layer support ...`。
- 未知字段/属性、重复 ID、非法范围与越界选择、循环 `relativeTo`、缺失组件/token、路径越界：按严格校验失败，保留旧树。

运行时错误同时通过返回值、`LastError()` 和 `Status().lastError` 暴露；失败尝试仍计入 `Attempts()`，但不会推进 `Revision()`。

### 边界与当前限制

- 只在 UI 线程调用 `Runtime`、`Var::Set`、`ViewModel::Set`、`mount`、`Session::close` 和原生控件修改；层内没有跨线程队列。
- 旧 C++ `Node`/`mount` 仍只处理属性更新与显式重建；键控结构更新、响应式布局、ViewModel 绑定和热重载属于 `Runtime` 入口，两条 API 不互相污染。
- 运行时支持官方常用控件与社区 `zufyui.ui.v1` 的布局/输入/绑定子集；`Draw` 视觉图层、SVG/时间线、框效果、物理运动、光学玻璃没有在官方核心中复刻，按上述诊断降级或拒绝。
- 继承自官方控件的命令式能力仍可通过 `Native<T>(id)` 使用；自定义控件需要通过 `RegisterComponent<T>` 显式注册，绘制仍由控件或其 Provider 负责。
- `ConnectionGroup`、`Var`、`Observable` 与控件树均假定 UI 线程串行访问，不是线程安全容器。
- `Runtime` 不接管窗口生命周期；`Watch` 需要有效 `HWND`，调用方应保证 `Runtime` 析构前窗口仍存活（或将 `Runtime` 声明为窗口所有者之后创建的成员）。
- 伴生层只读取公开 API，不访问核心私有字段，不参与离屏缓存、命中、输入路由或设备资源重建。

## 验证

资源专项在 `src/tests/modules/test_resources.cpp` 中，涵盖内存与磁盘覆盖、别名目录、查找回调、引用循环、缓存淘汰、共享缓冲区生命周期、首屏等待、损坏后的恢复、图片回滚和 `LazyPages` 的保留与释放。

另三个模块测试位于 `src/tests/modules/test_declarative.cpp`、`test_declarative_registry.cpp` 与 `test_declarative_runtime.cpp`。`declarative` 覆盖类型化 C++ API 的严格 JSON 往返、绑定、动作、导出与 RAII 断连；`declarative_registry` 覆盖 86 个内置组件清单、公开注册/作用域覆盖、生命周期、属性适配、自定义单向绑定与提交失败回滚；`declarative_runtime` 用真实 `zufyui.ui.v1` JSON 覆盖：

- 全类型控件加载、ViewModel 初始化、单/双向文本/布尔/数值/下拉绑定与命令；
- 键控控件复用、属性 patch 与默认值恢复、同级重排、跨父移动、当前输入与绑定监听器不重复；
- Responsive 的断点、百分比、`calc()`、flex、grid、`anchor`、`relativeTo` 与字号恢复；
- `include`、组件/template、`args` tokenOverrides、外部 tokens、真实文件热重载（含保留时间戳时的内容哈希检测）、非法文档回滚与停止监控；
- 窗口块按字段差异重载、两个 Runtime 的主题隔离、图片资产内容刷新、`Load`/`LoadFile` 释放旧 Watch、Tab/Nav 结构编辑保留选择、迟到命令诊断刷新、嵌入视口跨重载保留；
- `RangeSlider` 双端原子绑定、`Observable` 通知中取消订阅、日期/时间精度与上下限、`HotKeyBox.chord`、`AutoCompleteBox`、日期/快捷键/标签/图表等结构化 `EventContext` 载荷；
- 结构化降级诊断、缺省窗口字段降级、`Draw` 拒绝与失败后旧树/旧 revision 保持。

```powershell
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite resources -Configuration Release -Platform x64
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite declarative_runtime -Configuration Release -Platform x64
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite declarative_registry -Configuration Release -Platform x64
powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1 -Suite declarative -Configuration Release -Platform x64
```

热重载测试创建隐藏窗口并使用真实 UI Timer，等待重载完成；其余测试不需要可见窗口或 GPU。
