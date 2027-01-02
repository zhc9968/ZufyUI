# ZufyUI API 参考

> 本文档覆盖 ZufyUI 框架的全部公开 API，**按“使用分类”组织**（不是按代码/头文件顺序）。
> 配套阅读：[项目说明与构建](https://github.com/zhc9968/ZufyUI/blob/master/README.md)。

> **阅读方式**：本文不是“签名清单”，而是按“它是什么 → 框架内部怎么处理 → 你需要注意什么”来写。
> 每个类先讲整体行为，再逐函数讲副作用、默认值与易混点。**没有读过源码也能据此正确使用。**

> **两个贯穿全文的标记**：
> - **`易错`**：真实踩过的坑 / 反直觉行为，优先看这些。
> - **`版本`**：该 API 或语义发生显著变化的版本（`新增`/`变更`/`废弃`）。当前发布为 **v{{ZUFYUI_VERSION}}**。

###chapter: 颜色与标记

- **普通文字**：说明这个控件/API 是什么、默认行为和语义。第一次读先看普通文字建立概念。
- **绿色块 · 推荐**：不知道从哪写起时先看这里；给出最短的正确起手式、所有权模型和常用配置顺序。
- **橙色块 · 警告**：遇到“不生效、卡住、顺序不对、边界异常”时来这里排查；记录线程、生命周期、布局、裁剪和动画契约。
- **红色块 · 错误 / 易错**：修改底层或 Provider 前必看；这些做法会崩溃、UAF、竞争、越界或破坏既有交互，不是风格偏好。
- **`版本`**：只标记 API 或语义发生显著变化的版本（新增/变更/废弃），不是风险等级。

###chapter: 命名空间与头文件

- 所有内容位于 `namespace ZufyUI`。
- 公共兼容头统一位于 `src/include/`：把该目录加入包含路径即可；完整目录职责、每个 `tools/` 脚本用途以及常用工程命令见独立“工程”文档。
- v2.2.0 起真实实现按层位于 `src/include/ZufyUI/{core,style,platform,drawing,controls,data,charts,services,professional,dsl}/`；旧的聚合头只按依赖顺序转发，全部既有 `#include` 保持兼容，默认仍是纯 header-only。`WindowAccessibility.inl` 由 `src/include/ZufyUI/core/Window.h` 自行包含，不是独立入口。
- 兼容头职责：
  - `ZufyUI.h`：核心——类型 / 信号槽 / 字体 / 元素基类 / 布局 / 菜单 / 窗口。
  - `ZufyUIAcrylic.h`：手写 DComp 合成效果 + 官方亚克力/云母配方（由核心启动层包含）。
  - `ZufyUIWidgets.h`：控件族聚合入口（Label/Button/TextBox/TextEdit/ComboBox/…/ScrollViewer/TabView/图标…）。
  - `ZDataViewer.h`：数据视图（ListView/TableView/TreeView/DataGrid）。
  - `ZufyUICharts.h`：**图表（BarChart/LineChart/PieChart）**。
  - `ZufyUIImages.h`：`Image` / `ImageManager`（图片加载与设备缓存）。
  - `ZufyUIIcons.h`：`FontIcon` 字形控件（`Icon` 枚举本身在 `ZufyUIWidgets.h`）。
  - `ZufyUIWindowTool.h`：窗口周边（标题栏 / MessageBox / 托盘 / 系统对话框 / 主题桥）；UIA 与调试通道实现自 v2.2.0 归回核心 `WindowAccessibility.inl`，不再要求 Core 反向依赖此高层头。
  - `ZufyUIHwndView.h`：原生 HWND 宿主 `HwndView`（WebView2 / 摄像头 / 第三方 / 进程外窗口）。
  - `ZufyUIDragDrop.h`：拖放（由 `ZufyUI.h` 末尾包含）。
  - `ZufyUIInput.h`：`HitShape` 几何/透明位图命中和 `InputLayers` 输入层路由。
  - `ZufyUIProfessional.h`：`DataGrid` 之上的 `LogViewer`、`CodeEditor`、`TerminalView`、`HexView`、`JsonViewer`、Markdown/Editor、`ImageViewer`、停靠、Ribbon、`DiagramCanvas` 与 WebView 宿主适配。
  - `ZufyUIDraw.h`：纯 C++ 指令式多图层 `DrawSurface`；`ZufyUIVector.h`：紧凑归一化矢量路径 `VectorGeometry`。
  - `ZufyUIDsl.h`：可选**链式构造 DSL**（纯附加，不修改任何现有控件）。
- 全部是**纯头文件**；`#pragma comment(lib, ...)` 会自动链接 `d2d1 / dwrite / dwmapi / imm32 / winmm`。
- CMake 目标为 `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All`；`Drawing` 只含低层图片/矢量，`Draw.h` 随依赖放入 `Controls`。可选 C++20 named modules 导出 `ZufyUI.Core / Widgets / Data / Professional`，用 `tools/build_modules.ps1` 启用，不改变默认 header-only 构建。
- **源码编码**：含中文的 `.h` / `.cpp` 必须存为 **UTF-8 带 BOM**（否则 MSVC 按本地代码页解析，报 `C2143/C2259/C2888/C4819`）；`.md` / `.tex` 存为 **UTF-8 无 BOM**。需要无 BOM / 纯 ASCII 副本时，用 `tools/export_ascii.py` 生成 `temp/ascii`（不提交）。

###chapter: 单位

- 所有坐标与尺寸都是 **DIP**（设备无关像素），不是物理像素。
- 框架在绘制前用内部 `Snap()` 吸附到物理像素网格；你写代码时**不需要**自己做 DPI 换算。
- 鼠标事件坐标也是 DIP。屏幕坐标只在系统 API（`Create`、`ShowAt`、`FileDialog`）里出现。

###block_red_start
**易错**

###block_red_end

###chapter: v2.6.0 伴随层与扩展 API（可选，零渲染核心依赖）

声明式、设置存储、设计器与 AI/MCP 都属于可选伴随层：不进入 `Window / UIElement / Measure / Arrange / Draw`，不增加核心第三方运行时依赖。完整用法分别见 `docs/DECLARATIVE.md`、`docs/DESIGNER.md`、`docs/SETTINGS.md` 与 `src/ai/mcp/README.md`。

```cpp
#include "ZufyUIDeclarative.h"
namespace zd = ZufyUI::decl;

zd::Session attachVolume(ZufyUI::Window& window, zd::Var<float> volume) {
    auto panel = zd::Column("root")
        .add(zd::Slider("volume").bindNumber(volume, zd::BindingMode::TwoWay));
    return zd::mount(window, panel);
}

zd::RegistrationToken registerCaption() {
    return zd::RegisterComponent<ZufyUI::Label>(L"AppCaption")
        .Group(L"app").Commit();
}

bool watchPanel(zd::Runtime& runtime, const std::filesystem::path& path) {
    runtime.Action(L"save", [](const zd::EventContext& e) {
        OutputDebugStringW(e.id.c_str());
    });
    return runtime.Watch(path, 125);
}
```

- 类型化声明层由 `Reactive.h / Node.h / Validation.h / Mount.h / Json.h / Export.h` 组成；`zd::mount` 只通过公开 setter、子节点 API 与信号降为官方控件，`Session` 析构卸载响应式连接但保留窗口中的原生控件。
- `zd::Runtime` 是 `zufyui.ui.v1` JSON 运行时：键控复用、绑定、命令/事件、Responsive、模块展开、资源与文件热重载都在独立头文件层完成。`ComponentRegistry::Default()` 同时登记内置与第三方组件；`RegisterComponent<T>()` 返回构建器，调用 `Commit()` 才会注册。持有返回的 RAII `RegistrationToken` 可维持注册，作用域覆盖仅适用于第三方定义。上例可传入具名变量 `zd::Var<float> volume("volume", 0.5f)`，并保留返回的 Session 以维持绑定。
- 自定义 `PropertyAdapter` 的 `boolean / number / integer / string` 属性可直接用于 JSON `bind`（模型到控件）；`Event`/`Bind` 把公开信号写入 `EventContext`，`Hydrate` 处理复合 JSON，`Lifecycle` 的 `mount/unmount` 只在挂载/脱离时触发。
- 热重载按 `window` 块字段差异应用；`Load`/跨入口 `LoadFile` 会停止旧 `Watch`。资产内容变化会重新应用到复用的 `Label` / `ImageViewer`。纯内置节点先做影子预验证；提交期异常回滚到最近成功文档并恢复绑定。

```cpp
#include "ZufyUIDeclarative.h"

bool LoadHome(ZufyUI::decl::Runtime& ui, const std::filesystem::path& directory) {
    using namespace ZufyUI;
    auto& files = ui.Resources();
    files.SetResourceRoot(directory);
    files.SetPolicy(ResourcePolicy::FileFirst);
    files.PutText(L"main.json", R"({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox"}})");
    files.OnResourceMissing([](const ResourceRequest& req) {
        if (req.kind == ResourceKind::Include && req.name == L"help.json")
            return ResolveResult::Bytes(R"({"id":"help","type":"Label"})");
        return ResolveResult::Pass();
    });
    return ui.LoadFile(L"main.json");
}
```

- `ZufyUIResources.h` 提供 JSON 与页面图片的同步查找。用 `SetResourceRoot`、`AddSearchPath`、`MountDirectory(L"@theme", dir)` 或 `SetRelativeToRequester(true)` 配置路径。`PutText/PutBytes` 持有数据，`MountMemory` 需要共享 owner，使用字节视图时应保留 `ResourceData`。
- `SetPolicy` 支持全局、精确路径及 `目录/**`，可选 `FileFirst`（默认）、`EmbeddedFirst`、`FileOnly`、`EmbeddedOnly`、`MountOrder`。`SetFileResolver` 先执行，`OnResourceMissing` 只在未命中时执行，返回 `Pass/File/Bytes/Fail`。外部内容更新用 `NotifyResourceChanged` 通知。管理器仅在所属线程使用，回调避免重入。
- 多文件文档（包括全内存来源）使用 `LoadFile/Watch`。启用 `SetWaitForResources(true)` 后 Watch 启动时首屏可能尚未就绪，检查 `Root()` 与 `LastError()`。`ResourceDigests()` 返回已提交来源。`decl::LazyPages` 在 `Navigate` 时同步加载完整页面文档，失败保留当前页。打包和文件释放归入 ZufyApp 规划。

```cpp
#include "ZufyUISettings.h"
#include "ZufyUI/services/SettingsStore.h"

class SettingsStore {
public:
    using Migration = std::function<bool(std::int64_t from, std::int64_t to, SettingsValues&)>;
    enum class LayoutTheme { System, Light, Dark };
    struct WindowPlacement { int x, y, width, height; bool maximized; };
    struct LayoutState { std::optional<WindowPlacement> window; std::optional<LayoutTheme> theme; std::optional<int> selectedPage; };
    explicit SettingsStore(SettingsBackend&, std::int64_t schemaVersion = 1, Migration = {});
    bool Load();  bool Save();  std::string ExportJson() const;
    std::uint64_t Revision() const;  bool WasRecovered() const;  bool WasMigrated() const;
    bool CaptureLayout(const LayoutState&);  std::optional<LayoutState> RestoreLayout() const;
};
// MemorySettingsBackend / FileSettingsBackend 实现 SettingsBackend；后者使用同目录原子替换与 .bak 回退。
```

- `SettingsStore` 是核心无关的确定性 JSON 设置层：类型化读写、schema 迁移、主/备原子轮换、损坏隔离与回退、可选普通数据布局快照；它不直接操作窗口、主题或文件对话框。
- 官方设计器源码与构建目标为 `src/ZufyUIDesigner/ZufyUIDesigner.vcxproj`；预览通过 `Runtime(window, LayoutHost&)` 挂入主窗 `LayoutHost`，不创建嵌套 Window 或第二张 DirectComposition 表面。
- `src/ai/mcp/` 是标准库 Python 的可选只读优先 MCP 实验服务，提供工作区/快照、调试器只读桥接和事务式设计稿编辑；它不是 C++ 主库依赖，不随 `ZufyUI.h` 编译。

###chapter: 对象模型与生命周期

- 控件一律 `std::shared_ptr<T>` 拥有，用 `std::make_shared<T>()` 创建。
- 通过布局/容器的 `AddChild()` 挂到父容器；父容器保存子元素的 `shared_ptr`，**父容器存活期间子元素不会释放**。
- 脱离布局后若没有其它 `shared_ptr`，元素即回收；元素析构会自动释放自身离屏缓存与已注册连接（内部 `ConnectionGroup`）。
- 一个元素同时最多只能有一个父级。容器会忽略空指针、已挂到其它父级/窗口的元素，以及会形成父子环的挂载；需要迁移时先显式移除旧父级。
- 单内容替换接口先验证新子树是否可被接管，再替换旧子树；接管失败时旧内容保持不变。移除、清空和容器析构都会撤销直接子元素的父级关系，脱离后的子树可再次挂载。

###block_green_start
**推荐的所有权模型**

控件由 `std::shared_ptr` 拥有；父容器通过 `AddChild` 持有子元素。跨层引用用裸指针或 `weak_ptr`，不要反向持有父容器的 `shared_ptr`，也不要让两个容器同时拥有同一个控件。
###block_green_end

###block_red_start
**易错**

- `UIElement::SetParent` 存的是**裸指针**（非拥有）；所有权永远在容器/`Application` 的 `shared_ptr` 上。窗口在元素里只以 **window id** 记录，避免窗口先销毁导致 UAF。
###block_red_end

###chapter: 信号与事件

- 用 `Connect(signal, slot)` 绑定，返回 `Connection`，默认随宿主元素析构自动断开。
- 槽可以是任意可调用对象（lambda / 函数指针 / `std::function`）。

###block_red_start
**易错**

- 不要用“按值捕获宿主自身 `shared_ptr`”的 lambda 连接宿主自己的信号 → 引用环，整棵子树泄漏。详见「事件与信号」章。
###block_red_end

###chapter: 默认值体系

- 每个控件有 `inline static` 的 `Default*` 静态字段（如 `Button::DefaultSize`）。
- `static SetDefault*()` 修改后**只影响之后新建的实例**；实例级 setter 只影响该实例。

###block_red_start
**易错**

- 静态默认字段是**进程全局**的；多窗口若需要不同观感，请在创建前设置或逐实例 setter。
###block_red_end

###chapter: 禁用、焦点、缓存三个通用概念（贯穿所有控件）

- **启用/禁用**：`UIElement::SetEnabled(false)` 让该元素及子树不可交互（鼠标/键盘被拦截），控件需自己用 `IsEffectivelyEnabled()` 决定是否画灰。**禁用不改变布局**（仍占位）。`SetEnabled(false)` ≠ `SetVisible(false)`。
- **焦点**：只有已挂载、整个父链可见且 `IsEffectivelyEnabled()` 为 true 且 `IsFocusable()` 为 true 的元素能拿键盘焦点。窗口按 Tab 遍历聚焦元素；焦点环只在“通过 Tab 获得焦点”时显示，鼠标点击焦点不显示。隐藏或禁用子树会立即释放其中的当前焦点，切换到不可用元素的焦点请求会被拒绝。
- **离屏缓存**：见「元素基类」的“缓存机制”。默认开启；动画频繁/实例极多的控件用 `SetUseCache(false)` 关掉以省显存。

###chapter: 最小程序

```cpp
#include "ZufyUI.h"
#include "ZufyUIWidgets.h"
using namespace ZufyUI;

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {   // Windows 子系统（/SUBSYSTEM:WINDOWS）
    Application app = Application::Instance();
    auto win = app.CreateWindow(900, 600, L"Hello ZufyUI");
    auto root = win->GetRootColumnBox();          // 默认根是 ColumnBox，margin(20)，spacing 10
    auto btn  = std::make_shared<Button>(L"点我");
    btn->Connect(btn->Clicked, [] { /* ... */ });
    root->AddChild(btn);
    win->Show();                                  // Create 不会自动 Show（v1.8.0 起）
    return app.Run();
}
```

###block_red_start
**易错**

- GUI 程序用 `wWinMain` + `/SUBSYSTEM:WINDOWS`。若坚持用 `int main()`，请把子系统设为控制台 `/SUBSYSTEM:CONSOLE`，或加 `#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")`，否则链接会找不到入口。
###block_red_end

###chapter: 事件循环与线程模型

- `Application::Run()` 跑唯一消息循环；**所有窗口/控件必须在同一 UI 线程创建与操作**。
- 后台线程改 UI：用信号的 `ConnectionThread::UIThread`，或 `detail::PostToUIThread`。

###chapter: 组件结构（从外到内）

`Application`（进程）→ `Window`（顶层窗口，可 owned/模态）→ 根 `Layout`（默认 `ColumnBox`）→ 容器（`Card`/`PageHost`/`TabView`/`ScrollViewer`/数据视图…）→ 具体控件。
浮层（菜单/下拉/提示/系统对话框）走独立窗口或全局覆盖层，不放进根树。

###chapter: 阅读路径建议

1. 先读本章与「约定」，建立 DIP / shared_ptr / 信号 / 默认值四个心智模型。
2. 写界面：读「布局系统」+「元素基类」+「基础控件」。
3. 写数据界面：读「数据视图」。
4. 画图表：读「图表」。
5. 窗口周边（标题栏/托盘/对话框/无障碍/调试）：读对应章节。

###chapter: Color

```cpp
struct Color {
    float r, g, b, a;                 // 分量范围 [0,1]，不是 0..255
    Color(float r=0, float g=0, float b=0, float a=1.0f);
    static Color FromArgb(uint8_t a, uint8_t r, uint8_t g, uint8_t b);
    D2D1_COLOR_F ToD2D() const;
    static Color Lerp(const Color& c1, const Color& c2, float t);
};
```

###block_orange_start

###block_red_start
**易错**

- 分量是浮点 **[0,1]**；写 `Color(255,0,0)` 会得到“超亮”的错色。整数入参请用 `Color::FromArgb(255,255,0,0)`。
###block_red_end

###chapter: Rect

```cpp
struct Rect {
    float x, y, width, height;
    Rect(float x=0, float y=0, float w=0, float h=0);
    bool Contains(float px, float py) const;   // 半开区间：x<=px<x+w
    D2D1_RECT_F ToD2D() const;
};
```
- `Contains` 是**左闭右开**。命中测试多处依赖它。

###chapter: Thickness

```cpp
struct Thickness { float left, top, right, bottom; Thickness(float l=0,float t=0,float r=0,float b=0); };
```

###chapter: Size

```cpp
struct Size { float width, height; Size(float w=0, float h=0); };
```

###chapter: 何时用信号

- 控件对外通知（点击、选中、值变化）用内置 `ZSignal`。
- 自定义控件对外事件：自己声明 `ZSignal<...>` 成员并 `Fire`。

###chapter: ConnectionThread

```cpp
enum class ConnectionThread { CurrentThread, NewThread, UIThread };
```
- `CurrentThread`（默认）：槽在 Fire 的线程同步执行。
- `NewThread`：**每次 Fire 起一个 detach 线程**执行槽——不要在槽里碰 UI；已开始执行的槽无法中途取消；**不适合高频信号**，高频场景用 `UIThread` 或自行池化。槽抛出的 C++ 异常会被边界捕获并写入错误日志，不会终止进程。
- `UIThread`：把槽投递到 UI 线程（后台线程改 UI 的唯一正确方式）；`disconnect` / 接收者析构后，已排队任务执行时检查存活并跳过。同步直调与 `WM_UI_TASK` 派发都有异常屏障，槽异常写入 `UIThread` 错误日志，不穿过 `WndProc`。

###block_red_start
**易错**

- `Fire` 默认应在 UI 线程执行；从后台线程 Fire 且槽使用 `CurrentThread` 会直接在后台执行 UI 槽，属于调用方违约。跨线程触发请让槽用 `UIThread`，或自行保证订阅者存活。
- `NewThread` + 捕获裸 `this` + 接收者可能提前析构 = UAF；需要保活用 `ConnectWeak`，或改用 `UIThread`。
###block_red_end

- **`版本`**：`v1.15.0` 起跨线程与锁语义收口；`v1.24.0` 起队列任务带存活检查。

###chapter: Connection（Qt 风格被动句柄）

```cpp
class Connection {
    void disconnect();
    bool isConnected() const;
    explicit operator bool() const;   // 析构不自动断开
};
```
- 默认随接收者的 `ConnectionGroup` 在其析构时断开；**`Connection` 自身析构不断开**。
- `disconnect()` 会让已排队的 `UIThread` / `NewThread` 任务逻辑失效，但**不会中断已经执行中的槽**。

###block_red_start
**易错**

- `Connection` **不是 RAII 守卫**；临时句柄析构不会断开，必须显式 `disconnect()` 或依赖接收者 group。
- 可以忽略 `connect` 的返回值；信号销毁后再 `disconnect` 是安全的（`alive` 为原子标志）。
###block_red_end

- **`版本`**：`v1.8.1` 起为被动句柄语义；`v1.24.0` 起存活标志原子化并取消排队任务。

###chapter: ConnectionGroup

```cpp
class ConnectionGroup : public std::enable_shared_from_this<ConnectionGroup> {
    void disconnectAll(); size_t size() const;
};
```
- `UIElement` / `Window` 内部用它批量断开自己注册的所有连接。
- `size()` 只统计仍存活的连接；已手动断开的连接不计数。

###block_red_start
**易错**

- `ConnectionGroup` 的 `disconnectAll()` 只移除连接，不执行用户槽。
###block_red_end

###chapter: ZSignal

```cpp
template<typename... TArgs> class ZSignal {
    using SlotType = std::function<void(TArgs...)>;
    Connection connect(SlotType slot,
                       ConnectionThread thread = ConnectionThread::CurrentThread,
                       std::shared_ptr<ConnectionGroup> group = nullptr);
    template<class Receiver, class Slot>
    Connection connect(Receiver* receiver, Slot&& slot,
                       ConnectionThread thread = ConnectionThread::CurrentThread);
    void Fire(TArgs... targs) const;    // 触发
    void operator()(TArgs... targs) const;
};
```
- 触发用 `Fire`（**没有 `emit` 宏**）。
- `ZSignal` **不可拷贝、不可移动**；信号是控件/窗口的成员，不要放进可移动容器。
- 信号参数按**左值**传给槽；槽不要写 `T&&` 形参，大对象建议 `const T&`。

###block_red_start
**易错**

- `Fire` 基于**快照**遍历，槽内可以安全 `disconnect`；槽内再次 `Fire` 同一信号会走“重入”分支（局部拷贝），**不要**在重入里做递归深链。
- `Fire` 与 `ZSignal` 析构并发是 UB；信号必须在同一线程完成触发/析构。
- `CurrentThread` 槽仍在调用方线程同步执行，抛异常会直接穿出 `Fire`，后续槽不再执行；不要依赖它在 UI 事件循环外终止进程。
- `NewThread` / `UIThread` 属于跨线程边界：C++ 异常被捕获并调用 `RecordError()`（调试通道 cmd 13 可查），不会终止进程；这不等价于捕获 access violation 等结构化异常。
###block_red_end

- **`版本`**：`v1.18.0` 加 RAII 守卫：槽抛异常也会正确还原重入深度并释放快照；`v1.24.0` 禁止移动。

###chapter: 接收者上下文与 ConnectWeak

- `elem->Connect(sig, slot)`、`Connect(elem, sig, slot)`、`sig.connect(elem, slot)` 都把连接登记到 `elem` 的 `ConnectionGroup`，`elem` 析构时自动断开；`Window` 同样支持。
- `ConnectWeak(self, sig, slot)` 用弱引用；槽第一个参数为 `T*` 或 `T&`，执行期间 `self` 保活；对象已销毁则不调用。
- 成员函数指针只走自由 `Connect` / `ConnectWeak`（有编译期类型检查）；`elem->Connect(sig, &Class::Method)` 不再支持。

```cpp
auto panel = std::make_shared<Panel>();

panel->Connect(btn->Clicked, [this] { Refresh(); });
Connect(panel, btn->Clicked, &Panel::OnClick);
btn->Clicked.connect(panel, [this] { Refresh(); });

ConnectWeak(panel, btn->Clicked, [](Panel* self) { self->Refresh(); });
ConnectWeak(panel, btn->Clicked, &Panel::OnClick);
```

###block_orange_start

###block_red_start
**易错**

- `ConnectWeak` 的槽里不要再按值捕获 `self` 的 `shared_ptr`，否则会形成“信号→槽→self→信号”的强引用环。
###block_red_end

###chapter: 异步任务 / RunAsync

```cpp
enum class AsyncTaskStatus { Pending, Running, Completed, Canceled, Failed };
class AsyncOwner { /* weak owner: callbacks are dropped after it dies */ };
class AsyncCancelToken { bool IsCancellationRequested() const; void ThrowIfCancellationRequested() const; };
class AsyncProgress { void Report(float value, const std::wstring& message = {}); };
template<class T> class AsyncTask { bool Cancel(); bool Wait(); AsyncTaskStatus GetStatus() const; AsyncCancelToken GetCancelToken() const; };
template<class T, class Work> std::shared_ptr<AsyncTask<T>> RunAsync(AsyncOwner, Work&&,
    std::function<void(T)> onCompleted, std::function<void(std::exception_ptr)> onFailed = {},
    std::function<void(float, const std::wstring&)> onProgress = {}, std::function<void()> onCanceled = {});
```

- **v1.27.2 异步：** `RunAsync<T>` 在后台执行，`AsyncCancelToken` 取消，`AsyncProgress::Report` 合并到 UI 线程；完成/失败/取消回调都在 UI 线程发送，`AsyncOwner` 弱引用失效后丢弃回调。

###chapter: ViewCore / virtual view scaffolding

```cpp
struct ScrollAxis { float offset, target, viewport, content, maxOffset;
    void SetMetrics(float viewport, float content);  void ScrollTo(float);  void EnsureVisible(float start, float size);
    Range VisibleRange(float itemExtent, float overscan = 0, int itemCount = -1) const; };
template<class T> class RecyclePool { std::shared_ptr<T> Acquire();  void Release(std::shared_ptr<T>);
    void Trim(size_t maxIdle);  void Clear(); };
template<class Result> class FetchFlow { void Start(AsyncOwner, Work, Ready, Error = {}, Progress = {}, Canceled = {});
    void Cancel();  bool Wait();  FetchState GetState() const; };
```

- ViewCore 只抽象滚动、元素回收和请求生命周期，不定义通用数据源；ListView 已经用 `ScrollAxis` 管理垂直滚动状态。

###chapter: 全局信号 UIZSignals

```cpp
struct OverlayDrawScope {
    void DeclareDamage(const Rect& rect);
    void DeclareNoDamage();
    void DeclareFullWindow();
};
class OverlaySignal {
public:
    template<class Slot> Connection connect(Slot&& slot, ...);
    size_t size() const;
    void Fire(Window*, ID2D1RenderTarget*) const;
};
namespace UIZSignals {
    inline OverlaySignal DrawOverlay;
    inline ZSignal<Window*, float, float> GlobalMouseDown;
    inline ZSignal<Window*> WindowActivated, WindowDeactivated;
    inline ZSignal<Window*, UIElement*> ElementCaptureRequest, ElementCaptureRelease, RepaintRequest;
    inline ZSignal<Window*> LayoutInvalidated;
    inline ZSignal<> DeviceReset, ReloadAcrylic;
    inline ZSignal<const std::wstring&> Error;         // v1.16.0
}
```
- `RepaintRequest`/`LayoutInvalidated`/capture 信号只对**未挂载**元素兜底；已挂载元素直接走 `Window`。
- `DeviceReset`：释放一切与渲染目标/设备绑定的缓存（如 `ImageDeviceCache`）。
- `DrawOverlay` 的范围式回调为 `(Window*, ID2D1RenderTarget*, OverlayDrawScope&)`。窗口先以 `rt == nullptr` 调用一次只做 DamagePlan 预检，正式绘制时再以非空 `rt` 调用；回调每次都要声明当前覆盖范围。库内下拉层也走同一个接口。

###block_red_start
**易错**

- `DrawOverlay` 带 `Window*`，subscriber **必须**按 `GetWindow()` 过滤；无关窗口调用 `DeclareNoDamage()`。回调若未声明、声明范围未覆盖真实绘制，或仍使用旧的两参数签名，窗口会保守回退整窗。
###block_red_end

- **`版本`**：`UIZSignals::Error` = `v1.16.0`；范围式 `OverlaySignal / OverlayDrawScope` 与旧两参数兜底 = `v2.5.0`。

###chapter: FontSpec

```cpp
struct FontSpec {
    std::wstring familyName = L"Segoe UI";
    float size = 14.0f;
    DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL;
    DWRITE_FONT_STYLE  style  = DWRITE_FONT_STYLE_NORMAL;
    DWRITE_FONT_STRETCH stretch = DWRITE_FONT_STRETCH_NORMAL;
    std::wstring locale = L"en-us";
    bool operator==/!=(...) const;
};
```

###chapter: FontManager（单例，文本布局缓存）

```cpp
static FontManager& Instance();
IDWriteFactory* GetFactory();
IDWriteTextFormat* GetFormat(const FontSpec&);
bool SetAppFontCollection(IDWriteFontCollection*);   // install once, before formats
ComPtr<IDWriteTextLayout> GetRawLayout(text, fmt, maxW, maxH, noWrap);
ComPtr<IDWriteTextLayout> GetDisplayLayout(origText, fmt, maxW, maxH, noWrap);   // 带省略号
ComPtr<IDWriteTextLayout> GetStyledLayout(text, fmt, w, h, noWrap, hAlign, vAlign, lineSpacing, maxLines);
ComPtr<IDWriteTextLayout> GetStyledDisplayLayout(...);
void CacheDisplayLayout(...); void CacheStyledDisplayLayout(...);
void SetGlobalFont(const FontSpec&);
ZSignal<> GlobalFontChanged;
```
- `SetAppFontCollection` 必须在任何 format/layout 创建之前调用；已有缓存或已安装时返回 `false`。内部持有集合引用；菜单直接 `CreateTextFormat` 的路径仍用系统字体。
- 布局缓存**有上限**（400 条，FIFO 淘汰 ¼）；返回强引用（`ComPtr`），调用期间不会被淘汰。

###block_red_start
**易错**

- 返回的 layout 是**共享只读**对象，**不要**对它 `SetTextAlignment/SetLineSpacing/SetTrimming`——缓存 key 会与对象不一致。
- `GetFormat` 返回的 `IDWriteTextFormat*` **永不淘汰**，请勿修改它。
- `GetFormat` 的共享 format 把 `ParagraphAlignment` 设成了 `CENTER`。**不要直接拿它画多行自绘文本**，否则会被垂直居中到高盒外（看起来“没字”）；用 `GetStyledLayout(..., vAlign)` 或自建 format 并设 `NEAR`。
###block_red_end

- **`版本`**：`GetStyledLayout` 与全局布局缓存在 `v1.10.1` 强化；有界缓存/强引用契约在 `v1.15.0` 前后定型。

###chapter: 图标 Icon（字体字形）

```cpp
enum class Icon : unsigned short { None=0x0000, Add=0xE710, Remove=0xE738, ..., Pin=0xE718, View=0xE890, ... };
inline const std::wstring& IconFontFamily();   // Segoe Fluent Icons → 回退 Segoe MDL2 Assets
inline std::wstring IconGlyph(Icon);           // 码点 → 单字宽字符串
```

###block_red_start
**易错**

- 枚举值**就是字体码点**（无独立映射表）。字体回退**只在首次静态探测**，运行期换系统字体不会重探；个别 Win11 专有字形在两版字体里缺失会显示方框。
###block_red_end

- **`版本`**：`v1.13.0` 起 `Icon` 下沉到 `ZufyUIWidgets.h`，所有 `Label` 派生控件获得 `SetIcon`。

###chapter: 布局属性

```cpp
virtual Size MeasureOverride(const Size& avail) = 0;
Size Measure(const Size& avail);      Size GetDesiredSize() const;
virtual void ArrangeOverride(const Rect&);   void Arrange(const Rect&);
Rect GetArrangedRect() const;
void InvalidateLayout();      // 冒泡：向根标脏
void InvalidateLayoutSelf();  // 只标自己（池化/虚拟 rebind 用，不冒泡）
void SetWidth/SetHeight(float);  float GetWidth/GetHeight() const;
void SetFillWidth/SetFillHeight(bool);   bool GetFillWidth/GetFillHeight() const;
void SetMargin(const Thickness&);
void SetMinWidth/SetMinHeight/SetMaxWidth/SetMaxHeight(float);
void SetMinSize/SetMaxSize(float,float);
void SetStretchWeights(float h, float v);
void SetHorizontalStretchWeight(float);   void SetVerticalStretchWeight(float);
virtual float GetDefaultHorizontalStretchWeight() const;   // 同理 Vertical
```
- **拉伸权值**：容器（`ColumnBox`/`RowBox`/`GridLayout`）把**剩余空间**按子元素权值分配。`FillWidth/Height` 等价“该轴权值 1”。`GetDefault*` 是类型默认，`Set*` 覆盖它。

###block_red_start
**易错**

- `SetWidth/SetHeight` 是**固定尺寸**；`SetFillWidth/Height` 是**填满父轴**；两者与拉伸权值叠加，行为要分清。
- `MinWidth / MinHeight / MaxWidth / MaxHeight` 在 `Measure()` 末统一夹取 `DesiredSize`；如果某条边由内容自然撑开，父容器拿到的已经是约束后的尺寸，不依赖 `Arrange` 二次修正。
- `GetDesiredSize()` 是上一次 `Measure` 的结果；未测量过/刚改内容时可能是旧值。
###block_red_end

- **`版本`**：`SetStretchWeights`/`GetDefault*` 自初版存在；**`ColumnBox`/`RowBox`/`GridLayout` 真正按显式权值分配剩余空间 = `v1.17.0`**。

###chapter: 绘制 / 子元素 / 裁剪 / 缓存

```cpp
virtual void Draw(ID2D1RenderTarget* rt) = 0;
virtual void RefreshChildren();                       // 更新阶段（UI 线程）重建可见子列表
virtual const std::vector<UIElement*>& GetChildren() const;   // 渲染阶段纯读
virtual bool UseCache() const;   void SetUseCache(bool);      // 默认 true
virtual std::optional<D2D1_RECT_F> GetClipRect() const;
void SetClipRect(const std::optional<Rect>&);
void SetBleed(float);            // 阴影/外发光留边
virtual void ReleaseDeviceResources();        // 只释放自身
void ReleaseDeviceResourcesRecursive();        // 释放整棵子树
virtual D2D1::Matrix3x2F GetChildRenderTransform(UIElement* child) const;
```
- **缓存机制**：`UseCache()==true` 的元素渲染到自身 `ID2D1Bitmap1` 离屏位图；仅当被 `RequestRepaint()` 标记或尺寸变化时重建。出现阴影时自动加 `bleed`。

###block_red_start
**易错**

- **每帧内容在变**（动画、实时文本、旋转）或**实例极多**（上千个）的控件应 `SetUseCache(false)`，否则显存与重建开销爆炸。
- `GetChildren()` 在渲染阶段**必须纯读**；渲染前要保证 `RefreshChildren()` 已调用（窗口在 `AdvanceFrame` 里统一做）。
- `ReleaseDeviceResources()` 只释放自身；释放整棵子树用 `ReleaseDeviceResourcesRecursive()`。
- `SetVisible(false)` 与 `SetEnabled(false)` 不只是停止绘制/命中：它们还会释放该子树当前持有的键盘焦点，避免隐藏页或禁用控件继续接收输入。
###block_red_end

- **`版本`**：`ReleaseDeviceResourcesRecursive()` = `v1.18.0`（用于隐藏页缓存延迟释放）；`SetUseCache(false)` 现在会**立即释放**已有位图。

###chapter: 可见性 / 启用 / 提示 / 光标

```cpp
void SetVisible(bool);  void SetVisibleNoInvalidate(bool);  bool IsVisible() const;
void SetEnabled(bool);  bool IsEnabled() const;  bool IsEffectivelyEnabled() const;  // 沿父链
void SetToolTip(const std::wstring&);   virtual std::wstring GetToolTip() const;
void SetCursor(HCURSOR);   HCURSOR GetDesiredCursor() const;
void SetPointerCursors(HCURSOR normal, HCURSOR pressed, HCURSOR disabled);
HCURSOR GetPointerCursor(bool pressed) const;  virtual HCURSOR GetPointerCursorAt(float x, float y, bool pressed) const;
virtual void OnPointerCancel();   // capture stolen/system cancel
```
- 禁用元素不参与命中/悬停。提示会**向上解析**父级提示（如 Button → Label）。

###block_red_start
**易错**

- `SetCursor` 不直接调 `::SetCursor`，而是延迟到 `WM_SETCURSOR`，避免闪烁。
###block_red_end

###chapter: 右键菜单 / 拖动区 / 布局参与

```cpp
void SetContextMenu(std::shared_ptr<Menu>);
void SetContextMenuFactory(std::function<std::shared_ptr<Menu>()>);
std::shared_ptr<Menu> BuildContextMenu() const;
enum class LayoutParticipation { Normal, DrawBeforeLayout, DrawAfterLayout };
void SetLayoutParticipation(LayoutParticipation);
void SetDraggable(bool); void SetDragRegion(const Rect&); void ClearDragRegion();
virtual int NonClientHitTest(float x, float y) const;
```

###block_red_start
**易错**

- `DrawBeforeLayout`/`DrawAfterLayout` 由独立通道绘制，**不要再放进根树**，否则画两遍。自定义标题栏就是 `DrawBeforeLayout` 且自己管位置。
###block_red_end

###chapter: 事件虚函数与元素信号

```cpp
virtual UIElement* HitTest(float x, float y);
virtual void OnMouseEnter/Leave/Move/Down/Up(...);  virtual bool OnContextMenu(float,float);
virtual bool HoverPaintRequiresProvider() const;
virtual void OnKeyDown/Up(WPARAM,LPARAM);  virtual void OnChar(wchar_t);
virtual void OnFocus()/OnBlur();
virtual void UpdateAnimation(float dt);  virtual bool HasActiveAnimation() const;
void TickAnimation(float dt);  bool IsAnimationTickEligible() const;
virtual bool OnMouseWheel(float dx, float dy);
virtual bool OnMouseWheelAt(float x, float y, float dx, float dy);   // 默认转发旧接口
virtual bool IsTextInput() const;  virtual bool AcceptsTab() const;  virtual bool IsFocusable() const;
virtual Rect GetImeCandidateRect() const;  virtual void SetCompositionText(...);
// 元素内置信号
ZSignal<> MouseEnter, MouseLeave, Focused, Blurred;
ZSignal<float,float> MouseMove, MouseDown, MouseUp;
ZSignal<WPARAM,LPARAM> KeyDown, KeyUp;   ZSignal<wchar_t> Char;
```
- 窗口优先调用 `OnMouseWheelAt` 并传入当前 DIP 坐标；默认实现转发给旧的 `OnMouseWheel`。滚动容器据此保证“指针在滚动条上时强制滚动该轴，到极限后返回 false 冒泡”。
- `Label`、`Layout`、`LayoutHost`、`PageHost` 与 `ScrollViewer` 默认没有根级 hover 外观，故覆写 `HoverPaintRequiresProvider()`；基类只在显式窗口/应用 `StyleProvider` 可能存在根 hover 定制时 `RequestRepaint()`。自定义被动子类若在 `Draw()` 中依赖 `DebugHovered()`，应自行重写 `OnMouseEnter/Leave` 并登记实际范围；有真实 hover 动画或外观的控件继续使用自己的回调。
- 容器向子元素转发动画时必须调用 `TickAnimation(dt)`；窗口会在本帧把被祖先裁剪/滚出视口的子树排除推进与活跃集合。无窗口帧上下文时它等价于直接调用 `UpdateAnimation(dt)`。

###block_red_start
**易错**

- 有动画的控件必须让 `HasActiveAnimation()` 正确返回，否则帧循环停了动画就不走。
- `HasActiveAnimation()` 聚合子元素时需检查 `IsAnimationTickEligible()`；不要用离屏子项的活跃状态反推父容器仍应续帧。
- 多行编辑器要让 `AcceptsTab()` 返回 true 才会吞掉 Tab 做缩进，否则 Tab 切焦点。
###block_red_end

- **`版本`**：`AcceptsTab()` = `v1.18.0`（配合 `TextEdit`）；`TickAnimation` / `IsAnimationTickEligible` = `v2.3.2`；`HoverPaintRequiresProvider()` 与透明被动表面的条件式根 hover 重绘 = `v2.5.1`。

###chapter: 无障碍（UIA）— v1.17.0


###block_green_start
**推荐**

- 每个可交互控件设可访问名和稳定 automation id；动作前框架会复查可见、启用与生命周期。
###block_green_end

###block_orange_start
**警告**

- UIA 回调可来自 COM/RPC 线程；provider/context/元素缓存必须锁保护，窗口释放前 detach。
###block_orange_end

```cpp
void SetAccessibleName(const std::wstring&);  std::wstring GetAccessibleName() const;
void SetAccessibleDescription(const std::wstring&);
void SetAutomationId(const std::wstring&);     std::wstring GetAutomationIdOrAuto() const;  // 自动 e{n}
void SetAccessibleRole(AccessibleRole);  virtual AccessibleRole GetAccessibleRole() const;
virtual std::wstring DefaultAccessibleName() const;  virtual bool IsAccessibilityIgnored() const;
std::vector<UIElement*> GetAccessibleChildren() const;
// Pattern 虚函数（按角色分派）
virtual void AccessibilityInvoke();
virtual std::wstring GetAccessibleValue() const;  virtual void SetAccessibleValue(const std::wstring&);
virtual bool IsAccessibleReadOnly() const;
virtual int  GetAccessibleToggleState() const;  virtual void AccessibilityToggle();
virtual int  GetAccessibleExpandState() const;  virtual void AccessibilityExpand/Collapse();
virtual double GetAccessibleRangeValue() const; virtual void SetAccessibleRangeValue(double);
virtual double GetAccessibleRangeMin/Max/Step() const;
void AccessibilityNotifyFocus/PropertyChanged/StructureChanged();
```

###block_red_start
**易错**

- 角色决定暴露哪些 UIA Pattern：Button/MenuItem→Invoke；Edit/Document→Value；Slider/ProgressBar→RangeValue；toggle 状态 ≥0→Toggle；expand 状态 ≥0→ExpandCollapse。隐藏节点默认不暴露。
- UIA 动作会先校验元素仍在窗口、整条父链可见且有效启用。元素不可用时返回 `UIA_E_ELEMENTNOTAVAILABLE`，禁用时返回 `UIA_E_ELEMENTNOTENABLED`，隐藏、只读写入或元素不具备对应 Toggle/Expand/Collapse 状态时返回 `UIA_E_INVALIDOPERATION`；已处于目标展开状态时是幂等成功，RangeValue 必须是有限值且位于控件范围内，否则返回 `E_INVALIDARG`。
###block_red_end

- **`版本`**：整套 = `v1.17.0`（对应 `Window::SetAccessibilityEnabled`，默认开）。`v1.26.0` 起 UIA provider 缓存/context 生命周期与 COM 回调线程同步，避免 provider 已释放后仍被 UIA 调用。

###chapter: 字体（元素级）

```cpp
static void SetGlobalFont(const FontSpec&);  void SetFont(const FontSpec&);
void SetFontFamily/SetFontSize/SetFontWeight(...);  void ClearFont();
virtual std::optional<FontSpec> GetTypeDefaultFont() const;  FontSpec GetEffectiveFontSpec() const;
```
- 解析链：**实例覆盖 → 类型默认 → 全局**。

###block_red_start
**易错**

- 写 `fontOverride_`（含 `std::wstring`）必须与渲染串行；已挂载元素的 `StoreFontOverride`/`InvalidateFontCache` 内部会取 `renderLock_`。
###block_red_end

###chapter: 阴影


###block_green_start
**推荐**

- 默认只画向外阴影；需要内部层次时显式选择外阴影+内阴影，真实填充模式按 API 开启。
###block_green_end

###block_orange_start
**警告**

- 阴影必须按元素真实 arranged bounds 对齐；不要给未缓存 Card 偷偷降低阴影层级或质量。
###block_orange_end

```cpp
void SetShadow(bool);  bool HasShadow() const;
enum class ShadowMode { Filled, Outer, OuterInner };
void SetShadowMode(ShadowMode);   ShadowMode GetShadowMode() const;
void SetShadowColor(Color); SetShadowBlur(float); SetShadowOffset(float,float); SetShadowCornerRadius(float);
float GetShadowExtent() const;
```
- 未缓存元素在正常合成阶段直接绘制阴影；显式开启缓存的元素会把阴影烘进位图。`Card` 默认不缓存。
- `Filled` 保留旧重填充；`Outer` 挖空对象内部，只保留外阴影；`OuterInner` 再叠加向内渐隐的边缘阴影。所有元素默认 `Outer`，其余模式显式选择。
- `Card` 自己按最终 Provider 圆角和内收后的可见背景边界绘制阴影，Window 不再代画，避免阴影与卡片错位。

###chapter: 调试计数（按元素）

`DebugMeasureCount/ArrangeCount/RepaintCount/DrawCount/CacheValid/CacheBytes/MeasureMs/ArrangeMs/DrawMs/AnimationProgress/ResetCounters` 等。
- **`版本`**：`v1.17.0` 加入的逐元素调试计数，配合调试通道 Top-N 使用。

###chapter: Layout（布局基类）


###block_green_start
**推荐**

- 子类只实现 `MeasureOverride` / `ArrangeOverride`；尺寸和位置都用 DIP，并尊重父容器给的尺寸契约。
###block_green_end

###block_orange_start
**警告**

- 不要在 `ArrangeOverride` 里再次 `Measure` 子元素；需要压缩重测时交给基类 `Arrange` 包装器。
###block_orange_end

```cpp
class Layout : public UIElement { bool UseCache() const override { return false; } };
```
- 布局容器**一律不缓存**。

###chapter: ColumnBox（垂直）/ RowBox（水平）


###block_green_start
**推荐**

- 需要占满父宽用 `SetFillWidth(true)`；需要固定尺寸就显式设置，不要用拉伸权值猜结果。
###block_green_end

###block_orange_start
**警告**

- `RowBox` 默认按自然宽测量，长文本可能把父级横向滚动区撑开；外层有限宽时先约束子项宽度。
###block_orange_end

```cpp
enum class LayoutAlignment { Start, Center, End, Stretch };
enum class Justify { Start, Center, End, SpaceBetween, SpaceAround };
ColumnBox(); RowBox();
void AddChild(std::shared_ptr<UIElement>);  void ClearChildren();
void RemoveChild(std::shared_ptr<UIElement>);  void RemoveChildAt(int);  void InsertChild(int, std::shared_ptr<UIElement>);
void SetSpacing(float);
void SetJustify(Justify);              // 主轴：Start/Center/End/SpaceBetween/SpaceAround
void SetCrossAlign(LayoutAlignment);   // 交叉轴，默认 Stretch（兼容旧行为）
void SetFitToAvailable(bool);          // RowBox：空间不足时按比例压缩，默认 false
```
- `ColumnBox` 默认水平填满、垂直不拉伸；`RowBox` 相反。
- `Justify` 只在没有 flex/拉伸子元素时分配剩余空间；`CrossAlign` 设为 Center/Start/End 时按子元素 desiredSize 摆放，不再强制拉满。
- `RowBox::SetFitToAvailable(true)` 会在有限父宽度内压缩子元素，避免普通单行表单把页面横向撑开；需要保留横向滚动的行应保持 `false`。

###block_red_start
**易错**

- `AddChild` 会 `SetParent(this)`；容器用 `shared_ptr` 拥有子元素。一个仍属于其它父级或窗口的子元素必须先移除再添加，循环挂载会被拒绝。子元素设了显式 `SetHeight` 时，剩余空间按权值**叠加**到该高度上。
###block_red_end

- **`版本`**：`v1.17.0` 起按子元素拉伸权值分配剩余空间。

###chapter: GridLayout（网格）


###block_green_start
**推荐**

- 先 `SetColumnCount/SetRowCount` 或 `SetColumnStretch/SetRowStretch` 建轨道，再把子项放到明确 cell。
###block_green_end

###block_red_start
**错误**

- 不要靠 Label/ColumnBox 占位来补行列；空轨道本身会保留，错误占位会破坏间距和命中。
###block_red_end

```cpp
using Alignment = LayoutAlignment;   // Start / Center / End / Stretch
void AddChild(std::shared_ptr<UIElement>, int row, int col, int rowSpan=1, int colSpan=1,
              Alignment hAlign=Alignment::Stretch, Alignment vAlign=Alignment::Stretch);
void SetColumnCount(int);  void SetRowCount(int);
void SetSpacing(float h, float v);
void SetColumnStretch(int col, float weight);  void SetRowStretch(int row, float weight);
void SetHorizontalAlignment(Alignment);        void SetVerticalAlignment(Alignment);
void SetCellAlignment(int row, int col, Alignment h, Alignment v);
void ClearChildren();
```
- 行/列数由 `SetColumnCount/SetRowCount`（或 `SetColumnStretch/SetRowStretch`）定义；**空轨道仍然存在**，不需要占位元素。
- `SetCellAlignment` 控制子元素在自己的 cell 内如何摆放，默认 `Stretch`；`SetHorizontalAlignment/SetVerticalAlignment` 控制整个 Grid 内容在剩余空间中的位置。
- 1×1 Grid 也可以使用内容对齐；`SetColumnStretch(2, ...)` 会建立第 3 列。
- 未显式设行/列拉伸时，单元格轨道权重取**所跨子元素权值的最大者**。
- **`版本`**：`v1.26.0` 起，Grid 自身的显式 `SetWidth/SetHeight` 同时作为 cell 测量范围；不会再出现“对外返回 260、内部按 274+ 排列”的溢出。

###chapter: LayoutHost / Card / Page


###block_green_start
**推荐**

- 整页滚动直接用 `Page::SetScrollableContent`；Card 默认不缓存，阴影模式按需显式选择。
###block_green_end

###block_orange_start
**警告**

- 布局缓存是逐控件的，不是整页位图；内容或状态变化后按契约调用 `RequestRepaint`，不要期待父缓存替子控件失效。
###block_orange_end

```cpp
class LayoutHost : public UIElement {
    std::shared_ptr<UIElement> GetLayout() const;  void SetLayout(...);
    std::shared_ptr<UIElement> GetContent() const; void SetContent(...);   // 单内容别名
    void SetContentAlignment(LayoutAlignment h, LayoutAlignment v);        // 默认 Stretch
};
class Card  : public LayoutHost { DefaultPadding=12; DefaultCornerRadius=8; ... };
void SetHoverAnimationEnabled(bool);   bool IsHoverAnimationEnabled() const;   // 默认 false
void SetClickEnabled(bool);   bool IsClickEnabled() const;   ZSignal<> Clicked;   // 整卡点击
void SetPressedBackgroundColor(Color);
void SetPressAnimationSpeed(float);
void SetContent(const std::wstring& title, const std::wstring& description, std::shared_ptr<UIElement> action=nullptr);
class Page  : public LayoutHost { DefaultPadding=10; ... };
void Page::SetScrollableContent(std::shared_ptr<UIElement> content);   // 一行套 ScrollViewer(fill)+8px 边距
```
- `LayoutHost` 是“单内容宿主”；`Card` 是带圆角/描边的静态卡片，默认不播放悬停动画；需要悬停效果时显式调用 `SetHoverAnimationEnabled(true)` 或设置悬停颜色/速度。`Page` 是 `TabView`/`PageHost` 的页面容器。
- `LayoutHost::SetLayout` / `SetContent` 以及 `PageHost`、`TabView`、`SplitView`、`Drawer`、`Expander` 等单内容/多内容替换接口都遵守同一归属规则：无效或循环子树不会替换现有内容，失败时旧子树仍有效。
- `SetClickEnabled(true)` 让整张卡片成为点击目标（手型、Hover、Pressed、`Clicked`）；默认颜色取主题 `ControlHover` / `ControlPressed`，按下与松开都有连续动画，适合导航卡与功能卡。
- `SetContentAlignment(Center, Center)` 可让 Page/Card 的内容整体居中；默认 `Stretch` 保持旧行为。
- 空内容时，`Card/Page` 的显式 `SetWidth/SetHeight` 仍然生效；`ScrollViewer` 无内容时也返回显式/有限视口尺寸。
- `Card::UseCache()` 默认 false，阴影不会隐式开启缓存；需要缓存时显式 `SetUseCache(true)`。`Page::UseCache()` = false。

###chapter: PageHost（页面宿主 / 过渡）

```cpp
enum class TransitionDirection { Left, Right, Up, Down };
enum class TransitionEasing { Linear, EaseInOut, EaseOut };
void AddPage(std::shared_ptr<Page>);  void RemovePage(int);  void ClearPages();
void NavigateTo(int index);   void SetCurrentIndexInstant(int index);
void SetTransitionDirection(...);  void SetTransitionEasing(...);  void SetAnimationDuration(float);
int GetCurrentIndex() const;  std::shared_ptr<Page> GetCurrentPage() const;
```
- 过渡期间**同时**把源页与目标页作为可见子元素返回；`UpdateAnimation` 每页只更新一次（否则动画速度翻倍）。
- 切页时页面可见状态会立即与导航目标同步：过渡期间源页和目标页可见，其他页隐藏；源页内焦点会立即撤销。过渡结束后仅目标页保持可见。

###block_red_start
**易错**

- `NavigateTo` 是**异步**的（动画结束才真正切到目标），`GetCurrentPage()`/`GetCurrentIndex()` 在动画期间可能还是旧值。
- 页面内元素显隐请用 `SetVisible()`（会 `InvalidateLayout()`）；不要直接改内部可见标志，否则既不会重测也不会重绘。
###block_red_end

- **`版本`**：缓动 `v1.8.1`；**隐藏页缓存延迟释放（约 1.2s，整棵子树递归）** = `v1.18.0`——解决快速切页内存抖动式增长；`MeasureOverride` **测量全部页面** = `v1.23.1`——页面内元素运行时显隐（如选择下拉后显示的 `Expander` 卡片）会立即重新布局并参与命中，不再需要改变窗口尺寸来触发。

###chapter: TabView（页签）


###block_green_start
**推荐**

- 用 AddTab 添加页签和内容；页签背景、指示器、圆角都走主题 Provider。
###block_green_end

###block_orange_start
**警告**

- 切页/关闭时注意内容 host 与页签子元素的设备资源释放，不能只释放根画刷。
###block_orange_end

见「容器与滚动 / 页签」章。

###chapter: 嵌套公开类型

```cpp
struct BackgroundParams { float blurAmount=30, saturation=1; D2D1_COLOR_F tint, luminosity; float noiseOpacity=0.02f; };
enum class AcrylicPreset { Legacy, Luminosity, Base, Thin };
struct CaptionMetrics { bool valid; float rightMargin, top, height, width; };
enum class TaskbarProgress { None=0, Indeterminate=1, Normal=2, Error=4, Paused=8 };
enum class ThumbButtonId : UINT { Play=0, Pause=1, Prev=2, Next=3, MaxId=4 };
struct JumpListItem { std::wstring title, arguments, target, iconPath; int iconIndex=0; };
enum class ActivateMode { Raise, Activate, Foreground, All };
enum class OwnedMinimizePolicy { None, Hide, DisableMinimize };
```

###chapter: 静态配置

```cpp
inline static Backdrop DefaultBackdrop = Backdrop::None;
inline static DWORD     DefaultBackdropColor = 0xFFFFFFFF;   // 默认纯白，v1.17.0
static void SetDefaultBackdrop(Backdrop, DWORD tint = 0);
static void SetBackgroundParams(Backdrop which, const BackgroundParams&);
static void SetBackgroundParams(Backdrop which, AcrylicPreset);
static void SetDefaultFrameRateLimit(int fps);   // v1.14.2
static void SetDefaultAppIcon(HICON big, HICON small = nullptr);
static void SetProcessAppUserModelID(const std::wstring& id);
```

###chapter: 渲染驱动（v1.27.0）

```cpp
enum class RenderDriver { Auto, Hardware, WARP, Unknown };
void SetRenderDriver(RenderDriver);
RenderDriver GetRequestedRenderDriver();
RenderDriver GetActiveRenderDriver();
bool IsRenderDriverReady();
std::wstring GetRenderDeviceName();
```
- **必须在第一次 `Window::Create` / D3D 设备创建之前调用**；设备创建后再调用只记录错误，不会切换。
- `Auto`：硬件优先，失败回退 WARP；`Hardware`：强制硬件，失败即不可用；`WARP`：强制软件光栅化。
- `GetActiveRenderDriver()` 返回实际创建成功的驱动，`GetRenderDeviceName()` 返回 DXGI 适配器名称。
- **`注意`**：WARP 只改变 ZufyUI 自己的 D3D11/D2D 内容渲染；WinRT Compositor、DWM 合成和 Acrylic 效果仍可能使用 GPU。Win10 无 GPU 虚拟机中 DWM 整体软件化时，GPU 才接近 0。
- demo 支持 `--warp` / `--gpu`，首页底部也有重启进程的切换按钮。
- **`版本`**：`v1.27.0`。

###chapter: 窗口逐元素渲染缓存预算（v2.3.8）

Window 为逐元素离屏位图维护软预算与离屏回收。当前帧可见缓存永不淘汰；Card 默认缓存关闭、阴影质量与所有 Provider 的绘制语义保持不变。

```cpp
struct RenderCachePolicy {
    bool enabled = true;
    uint64_t byteBudget = 64ull * 1024ull * 1024ull;
    uint32_t offscreenGraceMs = 1200;
};
struct RenderCacheStats {
    uint64_t bytes = 0;
    uint64_t visibleBytes = 0;
    uint64_t offscreenBytes = 0;
    uint64_t peakBytes = 0;
    uint64_t evictedBytes = 0;
    size_t entries = 0;
    size_t visibleEntries = 0;
    size_t offscreenEntries = 0;
    size_t evictions = 0;
    size_t bypasses = 0;
};
static void SetDefaultRenderCachePolicy(const RenderCachePolicy& policy);
static RenderCachePolicy GetDefaultRenderCachePolicy();
void SetRenderCachePolicy(const RenderCachePolicy& policy);
void ResetRenderCachePolicy();
bool IsRenderCachePolicyOverridden() const;
RenderCachePolicy GetRenderCachePolicy() const;
RenderCacheStats GetRenderCacheStats() const;
uint64_t TrimRenderCache();
```

###block_green_start
**推荐**

- 应用级用静态 `SetDefaultRenderCachePolicy` 设一次默认值，所有未覆盖的窗口继承它；需要单独调优的窗口调用 `SetRenderCachePolicy`，`ResetRenderCachePolicy` 清除窗口覆盖并重新继承应用默认值。
- 需要限制长页面 GPU/Private 峰值时设置 `byteBudget`；预算不足时只淘汰离屏且最久未使用的缓存，可见工作集超过预算时允许暂时超限，避免每帧重建。
- `offscreenGraceMs` 控制离屏对象保留多久后可回收；`TrimRenderCache()` 可立即强制回收全部离屏缓存并返回释放字节数。统计中的字节数是实际位图像素 `width × height × 4`，包含 bleed/shadow 扩展。
###block_green_end

###block_orange_start
**警告**

- 这是软预算与缓存生命周期管理，不改变 `SetUseCache(false)`、Card 默认不缓存或阴影质量；不要把它理解成“可见内容降质”。
- 应用级默认值作用于没有窗口覆盖的窗口；窗口覆盖存在时应用默认变化不会覆盖它。`IsRenderCachePolicyOverridden()` 可查询当前窗口是否显式覆盖。
- 被淘汰的元素滚回视口时会在同一帧重建缓存；`peakBytes`、`evictedBytes`、`evictions` 只增不减，重新创建 Window 才会清零。
- 隐藏、最小化或 DWM cloaked（如虚拟桌面切换）的窗口暂停帧时钟与动画推进，重新可见后恢复；不要用“失去前台焦点”代替可见性判断。
###block_orange_end

- **`版本`**：`v2.3.8` 新增窗口级缓存策略、统计、强制裁剪与 DWM cloak 感知。

###chapter: 窗口局部呈现与脏矩形（v2.4.1）

Window 在每次正式合成前预遍历完整 PaintPlan，以稳定元素 ID、revision、累计矩阵、裁剪和绘制顺序比较上一帧；内容、尺寸、变换、增删或覆盖顺序变化时生成旧范围 ∪ 新范围的多个候选脏区，再与外部请求、焦点、Tooltip、Overlay 的独立范围一起规划。局部模式会规范化出至多 `maxDirtyRects` 个互不重叠的物理像素矩形，分别恢复背景后单次重放场景，并通过一次 `Present1` 提交全部矩形；没有可见变化时可跳过 Present。

```cpp
enum class PresentDamageMode : uint8_t {
    FullFrame = 0,
    TrackOnly,
    SkipUnchanged,
    PartialWhenSafe
};
struct PresentDamagePolicy {
    PresentDamageMode mode = PresentDamageMode::FullFrame;
    uint32_t maxDirtyRects = 4;
    float fullRepaintAreaRatio = 0.60f;
    bool allowAcrylicContentPartial = false;
};
struct PresentDamageStats {
    uint64_t framesScheduled = 0;
    uint64_t framesSkippedNoDamage = 0;
    uint64_t framesFull = 0;
    uint64_t framesPartialAccepted = 0;
    uint64_t fullFallbacks = 0;
    uint64_t dirtyRectsPredicted = 0;
    uint64_t dirtyRectsSubmitted = 0;
    uint64_t pixelsComposed = 0;
    uint64_t pixelsDeclaredDirty = 0;
    uint64_t presentRetries = 0;
    uint64_t fallbackLayout = 0;
    uint64_t fallbackTheme = 0;
    uint64_t fallbackAnimation = 0;
    uint64_t fallbackFullRequest = 0;
    uint64_t fallbackRetry = 0;
    uint64_t fallbackFocus = 0;
    uint64_t fallbackMode = 0;
    uint64_t fallbackAreaRatio = 0;
    uint64_t fallbackCustomRender = 0;
    uint64_t fallbackNoDamage = 0;
    uint64_t fallbackOverlay = 0;
};
static void SetDefaultPresentDamagePolicy(const PresentDamagePolicy& policy);
static PresentDamagePolicy GetDefaultPresentDamagePolicy();
void SetPresentDamagePolicy(const PresentDamagePolicy& policy);
void ResetPresentDamagePolicy();
bool IsPresentDamagePolicyOverridden() const;
PresentDamagePolicy GetPresentDamagePolicy() const;
PresentDamageStats GetPresentDamageStats() const;
void ResetPresentDamageStats();
void RequestFullRedraw();
void RequestPresentDamage(const Rect& rect);

#ifdef ZUFYUI_EXPERIMENTAL_DIRTY_RECT_OVERLAY
void SetPresentDamageDebugOverlay(bool enabled);
bool GetPresentDamageDebugOverlay() const;
void SetPresentDamageDebugOverlayColor(Color color);
Color GetPresentDamageDebugOverlayColor() const;
#endif
```

###block_green_start
**推荐**

- 默认先用 `FullFrame`；确认全局 Overlay 已按范围声明、Tooltip 几何正常且没有非阻塞 Present 依赖后，为窗口设置 `PartialWhenSafe`。应用级默认用静态 `SetDefaultPresentDamagePolicy`，未设置窗口策略时它直接驱动实际呈现路径；单个窗口可用 `SetPresentDamagePolicy` 覆盖并用 `ResetPresentDamagePolicy` 恢复继承。
- Acrylic 的模糊背景是独立表面；仅当窗口显式设置 `allowAcrylicContentPartial = true` 时，前景内容才允许局部 Present。需要保留强制整窗路径时直接调用 `RequestFullRedraw()`。
- 正常元素树的 `bleed + shadow extent` 不论是否启用离屏缓存都会进入 PaintPlan。重写 `RenderContent()` 并绕过基类元素树时，首帧后会固定整窗并计入 `fallbackCustomRender`；若仍调用基类但额外直接绘制，每次改动都要用 `RequestPresentDamage(Rect)` 报告旧范围 ∪ 新范围的客户区 DIP 区域，范围无界或无法证明完整时调用 `RequestFullRedraw()`。
- 自绘复合控件内的局部变化可调用 `RequestRepaint(Rect)`，坐标与 `GetArrangedRect()` 相同；窗口会映射祖先变换与裁剪，并保留同一元素的不同局部范围。普通控件状态变化继续用无参 `RequestRepaint()`；同帧先发生整元素重绘后，后续局部提示不能把它缩小。`RequestPresentDamage(Rect)` 连续调用也会保留各次独立范围。
- 通过 `GetPresentDamageStats()` 观察 `framesFull / framesPartialAccepted / framesSkippedNoDamage / dirtyRectsPredicted / dirtyRectsSubmitted / pixelsComposed / pixelsDeclaredDirty` 与各 `fallback*` 分项。Demo 的“窗口属性 → 渲染与转场”可直接切换策略与实验紫色叠层；紫色分别标记当前帧的真实更新区域。
###block_green_end

###block_orange_start
**警告**

- `maxDirtyRects` 小于 1 时按 1 处理。每个候选范围转为物理像素并外扩 1px 保护抗锯齿边缘；重叠范围会合并，候选数仍超限时按包含后续相交吸收的最终增面积合并。最终矩形占客户区的总面积达到 `fullRepaintAreaRatio` 时回退整窗；`<= 0` 或非有限值禁用阈值，大于 `1` 按 `1` 处理，命中计入 `fallbackAreaRatio`。单帧超过 64 个独立候选时采用保守包围矩形规划，避免在 UI 线程上执行大规模组合搜索，因此可能更容易触发面积回退。
- `dirtyRectsPredicted` 累计最终真实规划矩形数，`dirtyRectsSubmitted` 累计成功 Present 的矩形数；`pixelsDeclaredDirty` 与 `pixelsComposed` 在成功提交后分别累计声明/合成面积。`framesFull` 与 `framesPartialAccepted` 只统计成功呈现的帧。
- 首帧或交换链重建后的未确认基线、主题切换的首个整窗事务、显式整窗请求、Present 重试/设备状态恢复、非阻塞 Present、窗口拖动/缩放、未声明范围的 `DrawOverlay` 与调试高亮仍会整窗提交；无界 Overlay 退订或变为有界时也会先整窗清除其未知旧像素。主题切换只保留这一帧整窗，后续恢复局部呈现。范围式 `DrawOverlay` 与活动 Tooltip 使用各声明的范围和旧范围做局部 Present。`EnsureSwapBackBuffer`、`EndDraw` 或 `Present1` 失败都会保留“下次成功提交前必须整窗”的需求；重试、遮挡和设备重建不能清掉它，只有成功提交才解除。
- `RequestPresentDamage(Rect)` 只记录客户区 DIP 范围，不代替重绘场景；直接绘制必须服从当前活动裁剪并在该范围内重画完整内容。它只接受之后的视觉变化，已经画在交换链上的旧像素不会被追溯清除，所以提交变化前必须同时报告旧范围和新范围。多个局部矩形通过几何遮罩单次重放，`RenderContent()` 与 `DrawOverlay` 仍每帧各调用一次；自定义自绘若在局部路径主动 `Clear`、读取目标旧像素或使用依赖目标内容的混合模式，应改用完整帧。
- `SkipUnchanged` 仅在 `Backdrop::None` 使用；`PartialWhenSafe` 对 Acrylic 需要显式 opt-in。关闭实验紫色叠层会触发一次整窗重绘，用于清除已写入交换链的紫色像素。
###block_orange_end

- **`版本`**：`v2.4.1` 新增 PaintPlan/DamagePlan 局部 Present、无变化跳过、统计策略、强制整窗与实验脏区叠层 API；`v2.4.2` 补齐应用默认策略生效、面积阈值回退、未缓存阴影/自绘边界、Present 事务失败恢复与 `RequestPresentDamage()`；`v2.5.0` 新增范围式 Overlay、Tooltip/Combo 旧∪新范围、`RequestRepaint(Rect)`、只登记叶子动画末帧与主题单次整窗事务；`v2.5.1` 启用默认 4 个多脏矩形、几何遮罩单次重放、多 RECT `Present1`、最终规划面积阈值与成功提交统计，并补齐交换链基线、缓存失败和透明被动 hover 边界。

###chapter: 创建 / 生命周期

```cpp
bool Create(int w, int h, const std::wstring& title, int x=CW_USEDEFAULT, int y=CW_USEDEFAULT);
bool IsValid() const;   HWND GetHwnd() const;   int GetId() const;
void Show(); void ShowNoActivate(); void Hide(); void Raise(); void Close();
void Run();  int RunModal(Window* owner = nullptr);
void SetInputBlocked(bool);  bool IsInputBlocked() const;
std::unique_lock<std::recursive_mutex> LockRender();  void RenderNowSync();
void SetNonBlockingPresent(bool);   bool GetNonBlockingPresent() const;
void SetDisplayFramePacing(bool);   bool GetDisplayFramePacing() const;
void SetFrameRateLimit(int fps);    int GetFrameRateLimit() const;
void SetAnimationsPaused(bool);     bool AreAnimationsPaused() const;
double GetDisplayRefreshHz() const;
enum class PresentationState { Hidden, Opening, Open, Closing, Closed };
void SetTransitionDurations(int enterMs, int exitMs);
PresentationState GetPresentationState() const;  float GetPresentationProgress() const;  bool IsTransitionActive() const;
inline static std::function<void(Window&)> DefaultWindowSetup;
```
- `SetNonBlockingPresent` / `SetDisplayFramePacing` 默认关，菜单默认开；`SetFrameRateLimit` 独立约束默认阻塞与非阻塞 Present，并支持运行时切回 0 或重新限速。`GetDisplayRefreshHz()` 返回当前显示器刷新率（未知时为 60）。
- `SetAnimationsPaused(true)` 保持所有动画当前相位、停止续帧并清空活跃集合；交互和静态重绘仍可进行。恢复后首帧按正常钳制步长继续，不追赶暂停期间的墙钟。

###block_red_start
**易错**

- `Create` **不自动 `Show`**（v1.8.0 起）。`RunModal` 用 `EnableWindow(FALSE)` 禁用 owner、**不使用** `IsDialogMessage`。
- `Create` 要求当前 UI 线程为 STA；若线程已被初始化为 MTA，会在创建 HWND 前失败并记录错误。布局、绘制、输入、OLE 和 UIA provider 共享这一 STA 契约。
###block_red_end

###chapter: 窗口隐私与无边框全屏（v2.0.1）

```cpp
enum class DisplayAffinity { Allow, ExcludeFromCapture, MonitorOnly };
inline static DisplayAffinity DefaultDisplayAffinity = DisplayAffinity::Allow;
bool Window::SetDisplayAffinity(DisplayAffinity);
Window::DisplayAffinity Window::GetDisplayAffinity() const;
bool Window::IsDisplayAffinityApplied() const;
bool Window::SetApplicationDisplayAffinity(DisplayAffinity);
bool Window::SetFullscreen(bool);   bool Window::EnterFullscreen();   bool Window::ExitFullscreen();
bool Window::ToggleFullscreen();    bool Window::IsFullscreen() const;
ZSignal<DisplayAffinity, bool> Window::DisplayAffinityChanged;
ZSignal<bool> Window::FullscreenChanged;
```
- `ExcludeFromCapture` 对应 `WDA_EXCLUDEFROMCAPTURE`，要求 Windows 10 2004+；`MonitorOnly` 对应兼容的 `WDA_MONITOR` 受保护内容语义。`Allow` 恢复捕获。
- 单窗口设置立即应用到已有 HWND；创建前设置会缓存，并在 `Create` / 首次显示时应用。`SetApplicationDisplayAffinity` 会同时覆盖所有当前窗口，并成为后续窗口默认值。
- `SetDisplayAffinity` 的返回值表示系统是否接受策略；失败不会关闭窗口，可通过 `IsDisplayAffinityApplied()` 与 `DisplayAffinityChanged` 查询实际状态。
- 全屏是当前显示器上的无边框覆盖，不修改显示分辨率、不独占显示设备。进入时保存窗口样式、位置和标题栏状态，退出时恢复；DPI/显示器变化时自动重新贴合。
- 全屏默认隐藏自定义标题栏，不隐藏菜单栏、状态栏或页面内容；这些仍由应用自行控制。

###block_red_start
**易错**

- 截屏保护是 Win32 `SetWindowDisplayAffinity`，不是 DWM 圆角/材质属性；不同 Windows 版本与图形捕获后端支持程度不同，必须检查返回值。
- 全屏 API 需要已创建的 HWND。不要在 `FullscreenChanged` 回调里重复调用同一个方向并假设不会重入；先查询 `IsFullscreen()`。
###block_red_end


###chapter: 临时键处理器（v1.25.0）

```cpp
using KeyHandler = std::function<bool(int)>;
int  AddKeyHandler(KeyHandler handler);
void RemoveKeyHandler(int id);
```
- 在 `OnWindowKeyDown` 之后、焦点元素之前调用；返回 true 表示已处理。
- 按注册顺序调用；`AddKeyHandler` 返回 id，`RemoveKeyHandler(id)` 注销。
- 供抽屉/浮层临时拦截 Esc；组件关闭/detach/析构时必须移除。
- **`版本`**：`v1.25.0`。

###block_red_start
**易错**

- 每次按键会先复制一份 handler 快照；在回调里 `RemoveKeyHandler` 不会取消当前这一轮，已经被移除的 handler 仍可能再执行一次。
- 返回 true 会吞掉按键，焦点元素和后续 handler 都收不到；不要无条件拦截 Tab/Enter/Esc。
- handler 通常捕获裸 `this`；宿主必须在销毁前移除，否则窗口还活着时会回调悬空对象（`Drawer` 已自动处理）。
- 键处理器在 UI 线程调用；不要在 handler 里长时间阻塞，也不要在其他线程增删。
###block_red_end

###chapter: 三种建窗方式（选哪个）

| 方式 | 代码 | 所有权 | 消息循环 | 适用场景 |
|---|---|---|---|---|
| 栈上值 | `Window w; w.Create(...); w.Show(); app.Run();` | 你自己（作用域） | 共享 `Run()` | 单一主窗口、生命周期简单 |
| `shared_ptr` | `auto w = app.CreateWindow(...); w->Show(); app.Run();` | `shared_ptr` 引用计数 | 共享 `Run()` | 多窗口、需动态创建/销毁 |
| 模态 | `int r = w->RunModal(owner);` | 同 `shared_ptr` | **嵌套**循环，阻塞至关闭 | 对话框 / 确认框 |

###block_red_start
**易错**

- `Window` **不可拷贝**；栈上用法要保证它**活得比 `Run()` 久**（否则消息循环仍在引用已析构窗口）。
- `Application::CreateWindow` 返回的 `shared_ptr` **就是所有权**——丢掉指针窗口就销毁；`Create` 也不会自动 `Show`。
###block_red_end

###chapter: 所有权 / 多窗口 / 尺寸

```cpp
void SetOwner(Window*);  Window* GetOwner() const;
std::vector<Window*> GetOwnedWindows() const;
void HideOwnedWindows(); void ShowOwnedWindows();
void SetPosition(int x, int y);  void SetSize(int w, int h);   // DIP
void SetMinSize(int w, int h);
void SetOwnedMinimizePolicy(OwnedMinimizePolicy);
```

###block_red_start
**易错**

- `SetOwner` 要在 `Create` **之前**，否则会自带任务栏按钮、且不随 owner 最小化。
- `SetMinSize` 会**覆盖**基于内容的最小尺寸计算。含长文本/图表的窗口若不设，最小尺寸可能被内容撑大（内部用 `rootElement->Measure(Size(0,0))`，宽度 0 时换行 Label 会按整行宽度上报）。**含图表的调试器窗口已显式 `SetMinSize`。**
###block_red_end

###chapter: 根内容 / 捕获

```cpp
void SetRootLayout(std::shared_ptr<Layout>);
std::shared_ptr<ColumnBox> GetRootColumnBox() const;   // 默认根：ColumnBox margin(20) spacing 10
void SetContextMenu(std::shared_ptr<Menu>);  void CloseContextMenu();
UIElement* HitTestElement(float x, float y);
void CollectDragRegions();  bool PointInDragRegion(float,float) const;
void MarkRepaint(UIElement*);   // 标脏；只记录，不定帧（帧由定时器/动画驱动）
float GetDpiScale() const;  float GetClientWidthDip/HeightDip() const;
```

###block_red_start
**易错**

- `MarkRepaint` 存**裸指针**，元素析构会自动注销；不要跨销毁持有外部指针。
- `RequestRepaint()` → `MarkRepaint` **不会**主动排一帧。帧由 16ms `WM_TIMER`（忙时）或动画续帧驱动。历史教训：曾在这里强制排帧，导致“每次重绘都出一帧”的持续重渲染（严重卡顿），**已回退**。
###block_red_end

###chapter: 外观 / 背景

```cpp
void SetBackdrop(Backdrop, DWORD tint=0);  Backdrop GetBackdrop() const;
void SetBackgroundColor(Color);            // 叠加在背景（空/亚克力/云母）之上的颜色
void SetContentOpacity(float opacity);     // 弹窗淡入
void SetTitleBarColors(COLORREF caption, COLORREF text, COLORREF border);
void SetResizable(bool);   void SetTitle(const std::wstring&);
void SetIcon(HICON big, HICON small);   void SetAppIcon(HICON big, HICON small);
void SetSuspendAnimationsWhileResizing(bool);   bool GetSuspendAnimationsWhileResizing() const;
struct BackdropCacheStats { ... }; static BackdropCacheStats GetBackdropCacheStats();
```
- `SetIcon` 设置本窗口原生图标并同步当前自定义标题栏；`SetAppIcon` 额外更新窗口类图标，供任务栏/原生标题栏使用。两者都只在 `Create` 之后有效。
- 背景是**自绘**：Acrylic = 宿主背景 + 自带效果链；Mica = 缓存壁纸层。改参数用 `SetBackgroundParams` 或 `UIZSignals::ReloadAcrylic`。
- Mica 使用进程级共享：同壁纸路径/时间戳/大小、虚拟屏范围和 Mica 参数相同的窗口共用一份烘焙表面，各窗口只保留 SpriteVisual 与偏移。`GetBackdropCacheStats()` 返回构建、复用、失效计数供诊断。
- 窗口圆角不再提供公开 API：Win10 保持系统直角以保留 DWM 边框/阴影，Win11 跟随系统圆角。需要自定义圆角时请自行调用 Win32 DWM API，并自行处理 Win10/Snap 的边框阴影风险。
- `DefaultBackdropColor` 默认纯白（v1.17.0）。`SetContentOpacity` 需合成后端就绪。
- **`版本`**：四层参数 `v1.8.1`；`SetContentOpacity` `v1.9.6`；进程级 Mica 缓存统计 `v2.3.2`。

###chapter: 自定义标题栏

```cpp
void SetCustomTitleBar(std::shared_ptr<UIElement>);  std::shared_ptr<UIElement> GetCustomTitleBar() const;
bool HasCustomTitleBar() const;   void SetTitleBarVisible(bool);
CaptionMetrics QueryCaptionMetrics() const;
void Minimize(); void Maximize(); void Restore(); void MaximizeRestore();
bool IsMaximizedWindow() const;   void BeginSystemDrag();
// 顶部菜单栏 / 底部状态栏（窗口级 chrome，v1.19.2）
void SetMenuBar(std::shared_ptr<UIElement>);    std::shared_ptr<UIElement> GetMenuBar() const;
void SetStatusBar(std::shared_ptr<UIElement>);  std::shared_ptr<UIElement> GetStatusBar() const;
void SetMenuBarInTitleBar(bool on = true);      bool IsMenuBarInTitleBar() const;
void SetShowTitleText(bool on);                 bool IsShowTitleText() const;
```
- 自定义标题栏默认显示图标和标题文字；菜单栏随后默认位于标题栏下方的客户区顶部。`SetShowTitleText(false)` 隐藏标题，菜单栏可叠在标题栏上；`SetMenuBarInTitleBar(false)` 强制菜单放到客户区顶部。状态栏固定贴底，根内容高度相应收缩。

###block_red_start
**易错**

- 自定义标题栏**不参与布局**——`Window` 把它放 `(0,0)`，并把根内容下移它测量出的高度。别手动 `AddChild`。
###block_red_end

- **`版本`**：`v1.7.0` 起；`CaptionButton::Kind::Pin` = `v1.17.0`。

###chapter: 任务栏 / 缩略图 / 跳转列表

```cpp
void SetTaskbarProgress(TaskbarProgress, ULONGLONG done=0, ULONGLONG total=0);  void ClearTaskbarProgress();
void SetTaskbarOverlayIcon(HICON, const std::wstring& = L"");  void ClearTaskbarOverlayIcon();
ZSignal<ThumbButtonId> ThumbButtonClicked;
void SetThumbButtons(...);   void UpdateThumbButton(ThumbButtonId, bool enabled);
void SetJumpList(...);  void Flash(int times=5, bool alsoTaskbar=true);  void FlashUntilForeground();
void SetAppUserModelID(const std::wstring&);
```
###block_orange_start

- **`版本`**：均 `v1.9.6`。

###chapter: DPI

- 进程级 Per-Monitor-v2 在静态初始化设置（回退 `SetProcessDPIAware`）。
- `WM_DPICHANGED` 会重建整条渲染链并清空所有缓存。

###block_red_start
**易错**

- 元素缓存会在 DPI 变更时被清；但子布局**不需要**你手动重测。
###block_red_end

###chapter: 无障碍 / 信号

```cpp
void SetAccessibilityEnabled(bool);   bool IsAccessibilityEnabled() const;   // 默认开，v1.17.0
UIElement* GetFocusedElement/HoveredElement/PressedElement() const;
void FocusElement(UIElement*);
ZSignal<> Activated, Deactivated;   ZSignal<bool*> Closing;   ZSignal<> Closed;
ZSignal<float, float> SizeChanged;   // client size in DIP
ZSignal<float> DpiChanged;           // DPI scale (96 = 1.0)
ZSignal<> BackdropUnsupported, DeviceLost;   ZSignal<HRESULT> RenderingError;
std::shared_ptr<Timer> CreateTimer(int intervalMs = 1000);
```
- `SizeChanged` 在客户端 DIP 尺寸实际变化时触发（最小化时不触发）；初始尺寸用 `GetClientWidthDip/HeightDip()` 读取。`DpiChanged` 在 DPI 变化时先触发，即使后续设备重建失败；DIP 客户端尺寸变化时会再触发 `SizeChanged`。

###block_orange_start

###block_red_start
**易错**

- `Closing` 里把 `*cancel = true` 可取消关闭。`Closing` 的参数是 `bool*`（不是引用）。
- `FocusElement(e)` 只接受属于该窗口、父链全部可见且有效启用的元素；隐藏或禁用当前焦点所在子树会主动清除焦点。窗口切换、页面切走或控件卸载时不会保留悬在隐藏子树里的焦点指针。
###block_red_end

###chapter: 弹窗窗口行为（v1.27.3）

```cpp
enum class Placement { SystemDefault, CenterOwner, CenterScreen };
enum class MoveBounds { Unrestricted, OwnerClient, MonitorWorkArea };
enum class CloseReason { Programmatic, Caption, Escape, System, Forced };
void SetPlacement(Placement);   Placement GetPlacement() const;
void CenterOnOwner();   void CenterOnScreen();
void SetMovable(bool);   bool IsMovable() const;
void SetCloseEnabled(bool);   bool IsCloseEnabled() const;
void SetCloseOnEscape(bool);   bool GetCloseOnEscape() const;
void SetFollowOwner(bool);   bool GetFollowOwner() const;
void SetMoveBounds(MoveBounds);   MoveBounds GetMoveBounds() const;
void RequestClose(CloseReason = CloseReason::Programmatic);   void ForceClose();
ZSignal<> Opening, Opened, BehaviorChanged;
ZSignal<CloseReason, bool*> CloseRequested;   ZSignal<CloseReason> CloseAccepted, CloseCancelled;
```

- `CenterOwner` 仅在未显式设置初始位置时生效；`SetPosition` 会标记为显式位置。
- `FollowOwner` 让 owned 子窗口在 owner 移动时跟随；`MoveBounds` 同时用于拖动和屏幕/工作区裁剪。
- 关闭优先级：`CloseRequested` 可拦截；`ForceClose` 跳过拦截但仍走正常 HWND 清理。
- 首次 `Show` 前会推进一帧，减少弹窗首帧空白。

###chapter: 基础控件 | Label、Button、TextBox、TextEdit、ComboBox

> 本类控件共享的坑：文本布局按 `(文本, 盒, 格式)` 全局缓存；改内部字符串务必走 setter（否则绕过失效逻辑）；`Color` 分量是 [0,1]；`SetEnabled(false)` ≠ `SetVisible(false)`。

###chapter: Label


###block_green_start
**推荐**

- 只读文字、富文本和图标优先用 Label；加 `SetAlignment` 控制对齐，图片用 `SetImage` + `SetImageFit`。
###block_green_end

###block_orange_start
**警告**

- 自动换行依赖明确可用宽度；先给父容器或 Label 显式宽度，再看高度测量结果。
###block_orange_end

```cpp
enum class TextOverflow { Wrap, Ellipsis };
enum class HAlign { Left, Center, Right };   enum class VAlign { Top, Center, Bottom };
Label(const std::wstring& text = L"");   // 默认空文本；不再自动显示 "Label"
void SetText(const std::wstring&);   std::wstring GetText() const;      // 失效布局 + 重绘
void SetTextFast(const std::wstring&);   // 仅池化 rebind：自身脏、不冒泡、不重绘
struct LabelRun { std::wstring text; std::optional<FontSpec> font; Color color = Color(0,0,0,0); bool underline = false; };
void SetRichText(const std::vector<LabelRun>&);  void ClearRichText();  bool HasRichText() const;
enum class RichTextClip { None, Clip, Ellipsis };  void SetRichTextClip(RichTextClip);  RichTextClip GetRichTextClip() const;
void SetTextColor(Color);   void SetTextOverflow(TextOverflow);
void SetAlignment(HAlign, VAlign);   void SetPadding(const Thickness&);
void SetBackgroundColor(Color);  void SetBackgroundCornerRadius(float);
void SetLineSpacing(float);  void SetMaxLines(int);   // 仅在 Wrap 下有意义
void SetImage(std::shared_ptr<Image>);   void SetIcon(Icon, float size=0);
void AddChild(std::shared_ptr<UIElement>);   // 图标/文本之后的内联子元素
std::wstring GetToolTip() const override;   // 省略时自动全量 tooltip（v1.17.0）
```

###block_red_start
**易错**

- `SetTextFast` 不重绘——池化容器（ListView/TableView）用它 + 容器自己重绘。直接用它设文本可能“看不到更新”。
- 同时设了 image 与 glyph 时 **image 优先**。
- `GetDesiredSize()` 只是上一次 `Measure` 的结果；用 `FLT_MAX` 直接测量得到的是理想尺寸，不代表父容器夹取后的尺寸。
###block_red_end
- 省略号判断与 Arrange 统一使用 0.5 DIP 容差，避免小数字号下可容纳文本被误截断。

- **`版本`**：`SetIcon` 家族 `v1.13.0`；省略自动 tooltip `v1.17.0`。

###chapter: Button


###block_green_start
**推荐**

- 普通点击连接 `Clicked`；文字用 `SetText`，纯图标用 `SetIcon`，可点击卡片用主题悬停/按下色。
###block_green_end

###block_orange_start
**警告**

- `Clicked` 同步触发，槽里可能隐藏、禁用或销毁按钮；回调返回后不要继续假设控件仍可用。
###block_orange_end

```cpp
ZSignal<> Clicked;   ZSignal<bool> Toggled;     // Toggled 需先 SetCheckable(true)
ZSignal<int> DropSelected;   ZSignal<> DropMenuOpened;   // 菜单项索引 / 菜单打开
Button(const std::wstring& text = L"Button");
void SetText/SetIcon/SetIconColor(...);
void SetColors(Color normal, Color hover, Color pressed);   void SetTextColor(Color);
void SetCornerRadius(float);   void SetHoverAnimationSpeed(float);
void SetCheckable(bool);  void SetChecked(bool);  bool IsChecked() const;
void SetAutoRepeat(bool enable, float intervalMs=400);   // 长按重复
void SetAutoSizeToText(bool);   inline static bool AutoSizeToText;   // 默认 true：按文案撑宽
std::shared_ptr<Label> GetLabel();  void SetContent(std::shared_ptr<UIElement>);  void ClearContent();
void SetDropWriteBack(bool);  void SetDropOpenOnClick(bool);   // 两个独立开关（2×2）
void SetDropItems(const std::vector<std::wstring>&, int selected=-1);  void SetDropMenu(std::shared_ptr<Menu>);  void ShowDropMenu();
```
- 默认 `120×36`；按钮按下+抬起都在内部才 `Clicked`（**点击始终回调**）。
- **富文本**：内部 `Label` 已经是真正的子元素，`GetLabel()->AddChild(...)` 的子元素会被合成/布局/绘制；也可 `SetContent` 换成任意 `UIElement`。
- **下拉 2×2**：`SetDropWriteBack` 控制菜单选中是否回写按钮文字；`SetDropOpenOnClick` 控制按钮 `Clicked` 之后是否打开菜单。菜单是**单选**（上次选中项有标记）；选中触发 `DropSelected(index)`，可用 `GetDropSelectedIndex/GetDropSelectedText` 读取。`SetDropItems` 是文字列表快捷方式；自定义菜单用 `SetDropMenu`。
- **主按钮 / 展开区**：主区域点击始终 `Clicked`；右侧展开区（与主区域之间有一条跟随主题的浅色短分隔线）**只打开菜单，不触发 `Clicked`**；点菜单项只触发 `DropSelected`，不会触发 `Clicked`。`DropOpenOnClick=false` 时主区域只回调，菜单仍可由展开区打开。
- 鼠标、键盘与 UIA `Invoke` 共用同一条激活路径；一次按压中的重复 MouseDown 会被忽略。激活或 `Toggled` 回调隐藏、禁用或销毁按钮后，后续逻辑不会继续访问已失效按钮；若按钮仍存活且可用，`DropOpenOnClick` 才继续打开菜单。
- 自动连发会在松键、指针取消、键盘失焦、隐藏或从窗口卸载时停止。下拉选择按 `MenuItem` 对象身份跟踪，不保存易失效的下标：菜单重排后 `GetDropSelectedIndex()` 返回新位置，删除该项后返回 `-1`，且按钮/菜单/菜单项已销毁时不会再派发旧回调。

###block_red_start
**易错**

- 非 checkable 时 `IsChecked()` 无意义；`SetContent` 的内容在扣除 `padding` 和右侧箭头后的矩形内布局。
###block_red_end

- **`版本`**：`v1.21.0` 起按钮**默认按文案自动撑宽**；`v1.23.3` 支持富文本内容与下拉 2×2 组合。

###chapter: TextBox（单行）


###block_green_start
**推荐**

- 用 `SetText/GetText` 读写，`TextChanged` 做实时逻辑；限长、过滤和错误态分别用现成 setter。
###block_green_end

###block_orange_start
**警告**

- 文本回调和拖拽都可能触发窗口/控件生命周期变化；外层持有 weak/窗口 id，回调后先检查仍存活再继续。
###block_orange_end

```cpp
ZSignal<const std::wstring&> TextChanged;   ZSignal<> ReturnPressed;
void SetText(const std::wstring&);   // 会去掉 \r\n、截断到 maxLength、清撤销
void SetPlaceholder(...);  void SetPasswordMode(bool);  void SetMaxLength(int);   // -1 不限
void SetRevealPassword(bool);  bool IsPasswordRevealed() const;  void TogglePasswordReveal();
void SetPasswordRevealButtonVisible(bool);  bool IsPasswordRevealButtonVisible() const;
void SetReadOnly(bool);    void SetInputFilter(std::function<bool(wchar_t)>);
void SetError(bool);   void SetImeEnabled(bool);        // v1.12.0
void SetCursorBlinkInterval(float);  void SetCursorColor(Color);  void SetCursorThickness(float);
void SetFocusedBackgroundColor(Color);  void ClearFocusedBackgroundColor();
void SetFocusedBorderColor(Color);  void ClearFocusedBorderColor();  void SetIndicatorAlwaysVisible(bool);
void SelectAll/Copy/Cut/Paste/Undo/Redo();
int GetSelectionStart/End/CursorPosition() const;  void SetSelection(int,int);
```

###block_red_start
**易错**

- `SetImeEnabled(false)` 会抑制 IME/屏幕键盘（`IsTextInput()` 返回 `imeEnabled_`）。
- 程序化 `SetText` **不产生撤销步**。
- `SetMaxLength` 以 UTF-16 码元计数；限长截断正好切在代理对中间时会回退到高代理项之前，不会把一对拆开。用户键入与粘贴统一经过输入过滤器、限长和完整代理对校验，整次插入被拒绝时文本不变。
- 只读或禁用状态的 `TextBox`/`TextEdit` 不接受拖放插入。从窗口卸载（包括跨窗口迁移时的卸载阶段）会清理焦点、悬停、鼠标捕获、待组合代理项和 IME 组合状态，避免残留输入状态进入另一个窗口。
###block_red_end

- **`版本`**：error/indicator/IME `v1.12.0`；`v1.18.0` 修 shift+点击语义（无选区时也自锚点扩展）。

密码模式默认隐藏；右侧眼睛按钮可切换明文/密文。代码用 `SetRevealPassword` / `TogglePasswordReveal` 控制显示状态，`SetPasswordRevealButtonVisible(false)` 可隐藏按钮。

###chapter: TextEdit（多行编辑器 / 只读查看器）— v1.18.0


###block_green_start
**推荐**

- 交互编辑用 TextEdit，只读日志/查看用只读模式；滚轮先在自身滚动范围消费。
- 长日志优先用 `AppendPlainText()` 或 `ReplaceRange()` 做区间更新；只读扫描/前缀检查用 `GetTextView()`，避免反复 `GetText()` 复制全文。
###block_green_end

###block_orange_start
**警告**

- 到达本地滚动边界后滚轮必须返回 false 给外层 ScrollViewer，否则页面会突然滚不动。
###block_orange_end

> `QPlainTextEdit` 风格：行号、换行、Tab 缩进、跨行选择、剪贴板、撤销/重做、查找、只读富文本。

```cpp
enum class WrapMode { NoWrap, WidgetWidth };
ZSignal<const std::wstring&> TextChanged;   ZSignal<int,int> CursorPositionChanged;  ZSignal<> SelectionChanged;
std::wstring ToPlainText() const;  void SetPlainText(const std::wstring&);   // 清撤销
std::wstring_view GetTextView() const;   // 只读零拷贝视图，下次修改前有效
void SetText(const std::wstring&);  void SetText(std::wstring&&);   // 右值可移动，少一次整文复制
void AppendPlainText(const std::wstring&);  void InsertPlainText(const std::wstring&);
bool ReplaceRange(int start, int length, const std::wstring& replacement);   // 一个撤销步骤
void SetRichText(const std::vector<std::vector<TextRun>>&);   // 强制只读；TextRun{ text, font, color, underline }
void SetReadOnly(bool);  void SetShowLineNumbers(bool);  void SetShowNewlines(bool);
void SetWrapMode(WrapMode);  void SetTabSize(int);  void SetInsertSpaces(bool);
int GetCursorLine/Column() const;  void SetCursorLineColumn(int,int);   // 0 基
void SelectLine(int);  void SelectWordAt(int);  bool Find(const std::wstring&, bool fwd=true, bool matchCase=false);
void EnsureCursorVisible();  float GetScrollOffsetY() const;  void SetScrollOffsetY(float);
bool UseCache() const override { return false; }
bool AcceptsTab() const override { return !readOnly_; }   // 依赖基类新虚函数
```
- 默认 `Consolas 14`、`320×160`、tabSize 4。
- 普通输入、删除、粘贴、拖拽、IME、`AppendPlainText`、Range 编辑和撤销/重做只重建受影响行的 DWrite 布局；`SetPlainText` 用公共前后缀 diff 复用未修改行的缓存。
- **`版本`**：`v2.3.3` 新增 `ReplaceRange` / `GetTextView`、右值设置、增量行缓存和局部撤销记录。
- **`版本`**：`v2.3.4` 起完整历史只保留轻量 `LineMetrics`，DWrite layout 按当前视口懒建并进入 64～1024 容量 LRU；正文、选区、行号和命中也只遍历可视行。未访问行只做不创建 layout 的轻量估算，进入视口后再实测修正。

最小示例：
```cpp
auto edit = std::make_shared<TextEdit>();
edit->SetPlainText(L"hello\nworld");
edit->SetShowLineNumbers(true);
root->AddChild(edit);                 // 记得给尺寸或让它随布局铺满
```

###block_red_start
**易错**

- 换行宽度变化会清空全部行度量与旧 layout 缓存；虚拟视口仍只为当前可见行重新创建 DWrite layout，不会为 10 万行历史一次性建满。
- 字体、换行模式、制表位等全局几何变化会主动清空几何缓存；普通文本编辑不会。
- 富文本**构造即只读**。行/列 API 是 **0 基**。
- 因 `AcceptsTab` 为真，Tab 是**插入缩进**而非切换焦点。
###block_red_end

###chapter: ComboBox


###block_green_start
**推荐**

- 用 `SetDropItems`/索引 API 填选项；悬停和选中由主题统一成整行内缩圆角项。
###block_green_end

###block_orange_start
**警告**

- 本体宽度、下拉宽度和拉伸由同一几何契约决定；有限父宽下先设 FillWidth/显式宽度，避免下拉与布局脱节。
###block_orange_end

```cpp
ZSignal<int> SelectionChanged;   ZSignal<> DropDownOpened, DropDownClosed;
void AddItem/SetItems/InsertItem/RemoveItemAt/ClearItems(...);
void SetSelectedIndex(int);  int GetSelectedIndex() const;   // 过滤后“可见序”
void SetSelectedSourceIndex(int);  int GetSelectedSourceIndex() const;   // v1.15.0：源序
void SetItemDisabled(int visibleIndex, bool);   // 按源索引持久
void SetEditable(bool);  void SetFilterEnabled(bool);  void ApplyFilter();
void SetMaxPopupWidth(float);   float GetMaxPopupWidth() const;   // 下拉弹层宽度上限
void SetAutoSizeToContent(bool);   bool IsAutoSizeToContent() const;   // 默认 false
```

###block_red_start
**易错**

- 下拉画在全局 `DrawOverlay`，可超出控件边界；内置下拉层通过同一 `OverlayDrawScope` 报告展开面板及阴影范围，不能绕过 DamagePlan。
- 弹层默认最大宽度 360px；超长选项单行省略，不会把整个弹层无限撑宽。
- 收起态默认保持控件设定宽度，不随选项文本改变；需要自适应时显式启用 `SetAutoSizeToContent(true)`。
- `GetSelectedIndex()` 是**过滤后可见序**；`SetItemDisabled` 按**源索引**持久（v1.15.0 修）。
- `SetSelectedIndex` 先提交内部选择、文本与收起状态，再发出 `SelectionChanged`；回调可以替换数据或销毁控件，回调返回后不会再访问旧数据。过滤时优先按源索引保留选择（同名项也稳定），插入/删除会同步修正映射，自动选中会跳过禁用项。
###block_red_end

- **`版本`**：下拉几何/状态 `v1.12.0`；源索引 API `v1.15.0`；下拉箭头随展开进度旋转（smoothstep，`v1.19.0`）。自 `v1.31.0` 起，绘制、悬停、点击与宽度限制共用同一份动画几何矩形。

###chapter: 选择与输入 | CheckBox、RadioButton、RadioGroup、ToggleSwitch、Slider、NumberBox

> 本类共性：多个控件会**同时**发“过程信号”和“提交信号”；静态 `DrawBox` 与数据视图共用，改外观会同时影响列表/表格/树的勾选行。

- `CheckBox`、`RadioButton`、`ToggleSwitch`、`Slider`、`ProgressBar` 的状态/数值信号都是同步派发的。对应的状态设置函数与鼠标按下、拖动、抬起路径在回调返回后会检查控件是否已被销毁，若是则停止后续访问；调用方不应假设同步回调之后控件仍然存在。

###chapter: CheckBox


###block_green_start
**推荐**

- 用 `SetChecked/IsChecked` 与状态信号同步业务，不要通过绘制颜色猜状态。
###block_green_end

###block_orange_start
**警告**

- 状态信号同步派发；槽里销毁控件后，控件会停止后续访问，但调用方不应再保存裸指针。
###block_orange_end

```cpp
enum class State { Unchecked, PartiallyChecked, Checked };
ZSignal<bool> Toggled;   ZSignal<State> StateChanged;
void SetChecked(bool);  void SetState(State);  void Toggle();  void SetTriState(bool);
void SetSize(float);  float GetBoxSize() const;  Rect GetBoxRect() const;
static void DrawBox(...);   // 可复用的勾选框绘制（数据视图也用）
```
- `SetSize()` 只设置勾选框本体；带标签时整控件自然宽度为“本体 + 6px + 文本”，需要限制整块外框时使用 `SetWidth / SetHeight`。
- **`版本`**：早期加入（`1d886f5`，v1.6.0 之前）。

###chapter: RadioButton / RadioGroup


###block_green_start
**推荐**

- 互斥选项放进 RadioGroup，用组管理当前项；单体 RadioButton 只表达自身选中。
###block_green_end

###block_orange_start
**警告**

- 切换组时旧项失活和新项激活都属于同一同步调用，监听器不要依赖中间态顺序。
###block_orange_end

```cpp
class RadioButton { ZSignal<bool> CheckedChanged; ZSignal<> Clicked; void SetChecked(bool); ... };
class RadioGroup  { enum class Orientation { Vertical, Horizontal };
                    ZSignal<int> SelectionChanged;
                    std::function<bool(int newIdx, int oldIdx)> SelectionChanging;   // 返回 false 可否决
                    int AddItem(const std::wstring&);   int AddItemSelected(const std::wstring&, bool selected);
                    int AddButton(std::shared_ptr<RadioButton>);   int AddButtonSelected(std::shared_ptr<RadioButton>, bool selected);
                    std::shared_ptr<RadioButton> GetButton(int index) const; int GetItemCount() const; void SetSelectedIndex(int); ... };
```

###block_red_start
**易错**

- 单独一个 `RadioButton` 不做互斥；互斥由 `RadioGroup` 保证。
###block_red_end

- **`版本`**：`v1.11.0`。

###chapter: ToggleSwitch


###block_green_start
**推荐**

- 用 `SetOn/IsOn` 与 Toggled 信号表达二元状态；拖动手势由控件自己处理。
###block_green_end

###block_red_start
**错误**

- 开关轨道和圆形滑块有自己的几何，不应被通用圆角设置改成矩形。
###block_red_end

```cpp
ZSignal<bool> Toggled;   void SetOn(bool);  bool IsOn() const;
void SetIndeterminate(bool);   // 半选外观
void SetSize(float w, float h);  void SetTrackSize(float w, float h);  Rect GetTrackRect() const;
inline static float DefaultAnimationDuration;   // 一次完整动画时长(秒)，默认 0.18
```
- 默认 50×24。
- `SetSize / SetWidth / SetHeight` 定义整个控件外框；轨道默认保持 50×24，需要单独改轨道时用 `SetTrackSize()`。带标签时标签占用轨道右侧剩余宽度。
- 点击在**松开时**切换；按住左右拖动时 knob 跟随鼠标，松开按拖动进度 >= 0.5 决定开/关。拖动期间轨道颜色同步变化。
- **`版本`**：`v1.21.0` 起滑块/底色/悬停改为**时长驱动 ease-in-out**；`v1.26.0` 支持 WinUI3 风格按住拖动，默认时长调为 0.18s。`SetAnimationSpeed` 仍保留"越大越快"（换算成时长倍率）。

###chapter: Slider


###block_green_start
**推荐**

- 先设 min/max/value，再按需要设置步长；宽度交给父布局或用 FillWidth，不要写死小宽度。
###block_green_end

###block_orange_start
**警告**

- 拖动期间的数值信号会连续派发；重计算放到松手回调或自己做节流。
###block_orange_end

```cpp
ZSignal<float> ValueChanged;   ZSignal<> SliderReleased;
void SetRange(float min,float max);  void SetValue(float);  void SetStep(float);  void SetSnapToStep(bool);
float GetDisplayValue() const;   // 动画中的显示值（刻度位置），用于调试/测试
```

###block_red_start
**易错**

- `ValueChanged` 在拖动中**连续**触发；提交用 `SliderReleased`。
- 普通拖动**不做显示缓动**（跟手）；点击轨道和开启 `SetSnapToStep` 时才缓动到目标/吸附点。
###block_red_end

- **`版本`**：`v1.18.0` 修 0 宽时 0/0→NaN 静默把值设成 min/max；`v1.26.0` 区分拖动/点击/吸附缓动并新增 `GetDisplayValue()`。

###chapter: NumberBox（+ 内部 SpinButton）


###block_green_start
**推荐**

- 设置范围和步长后交给 NumberBox 校验；非法/越界输入进入错误态并拒绝提交。
###block_green_end

###block_orange_start
**警告**

- 空文本、非数字和越界不是同一件事；需要允许空值时必须由调用方明确处理分支。
###block_orange_end

```cpp
ZSignal<double> ValueChanged;   ZSignal<const std::wstring&> TextChanged;
void SetValue(double, bool fire=true);  void SetRange(double lo,double hi);
void SetStep(double);  void SetDecimals(int);  void SetWrap(bool);
void SetDefaultValue(double);  void ResetToDefault();
void SetReadOnly(bool);  bool IsReadOnly() const;
```

###block_red_start
**易错**

- 数字文本只接受可选正负号、十进制数字和至多一个小数点；空串、纯符号、多余小数点、空白、指数写法及 `NaN`/`Inf` 都视为非法。输入超过 `[min,max]` 也立即显示错误态；非法或越界文本保持上一次有效值，失焦或回车不会把它静默钳制后提交；`Esc` 恢复当前有效值。
- `SetValue` 只接受有限值并按 `[min,max]` 钳制；`SetRange` 拒绝非有限值或 `lo > hi`，`SetStep` 对非有限/非正值回退为 1，`SetDecimals` 限制到 `0..12`。`SetDefaultValue` 只接受有限值。
- 可编辑时 `Up`/`Down` 步进、`Esc` 撤销未提交文本；只读状态禁止键入、步进、清除键、滚轮和方向键改值，`SetEnabled` 会同步到内部输入框。步进按钮先提交当前合法编辑值；若 `ValueChanged` 回调重入修改值或销毁控件，外层更新会立即停止。
###block_red_end

- **`版本`**：`v1.12.0`；`ResetToDefault` 清错误 `v1.12.2`。

###chapter: ProgressBar

```cpp
ZSignal<float> ValueChanged;
void SetValue(float);          // 归一化到 [0,1]
void SetRange(float min,float max);  void SetRangeValue(float);   // [min,max]
void SetIndeterminate(bool);   void SetIndeterminateBlockWidth(float);  void SetIndeterminateSpeed(float);
inline static float DefaultValueAnimDuration;   // 数值缓动时长(秒)，默认 0.22
```

###block_red_start
**易错**

- `SetValue` 是 `[0,1]`，`SetRangeValue` 是 `[min,max]`，**别混用**。
###block_red_end

- **`版本`**：`v1.21.0` 起数值变化有**缓动**（内部 `displayValue_` 时长驱动，填充条与 `%` 文字同步，到点即停）；同版本修**拉伸后内填充圆角与外框对不上**（轨道/裁剪/边框原用成员 `height_`，改用 `arrangedRect_.height/2`）。

###chapter: ProgressRing


###block_green_start
**推荐**

- 用 Value/范围 API 驱动进度环，尺寸由父布局或显式宽高决定。
###block_green_end

###block_red_start
**错误**

- 圆环和胶囊有自己的几何，不能被通用圆角 token 改成圆角矩形。
###block_red_end

```cpp
void SetValue(float);  void SetIndeterminate(bool);  void SetThickness(float);
bool UseCache() const override { return false; }   // 每帧重绘
```
- **`版本`**：`v1.12.0`；`UseCache=false` `v1.12.2`；NaN/Inf 守卫 `v1.14.0`。

###chapter: ScrollViewer


###block_green_start
**推荐**

- 内容交给 `SetScrollableContent`；优先让 ScrollViewer 管理视口、滚动条、裁剪和滚轮冒泡。
###block_green_end

###block_orange_start
**警告**

- 布局会按视口宽测内容，并在竖向滚动条出现后处理变窄宽度；子项不要用无限宽自然尺寸撑破它。
###block_orange_end

```cpp
enum class ScrollBarVisibility { Auto, Always, Hidden };
ZSignal<float,float> ScrollChanged;   // (offsetX, offsetY)，动画中也发
void SetContent(std::shared_ptr<UIElement>);
void SetVertical/HorizontalScrollEnabled(bool);
void SetVertical/HorizontalScrollBarVisibility(ScrollBarVisibility);
void SetScrollBarWidth(float);  void SetScrollWheelStep(float);  void SetAnimationSpeed(float);
void ScrollTo(float x,float y,bool animated=true);  void ScrollBy(...);
float GetScrollOffsetX/Y() const;
```

###block_red_start
**易错**

- `Hidden` 仍允许程序化/滚轮滚动（只是不显示条）。
- 默认滚轮步长 42 DIP、`animationSpeed = 14`，使用逐帧指数平滑；`SetScrollWheelStep` 调步长，`SetAnimationSpeed` 调逼近速度。高频滚轮/触控板不会反复重置动画起点。
###block_red_end

- **`版本`**：`v1.18.0` 起 `ScrollViewer::UseCache()==false`（内容常变/可滚动，缓存无益且占大位图）。

###chapter: ScrollBar（独立可复用）

```cpp
std::function<void(float value, bool animate)> ValueChanged;
explicit ScrollBar(bool vertical);
void SetRange(float value, float maxValue, float viewportSize);   // 宿主每帧推入
void SetBarWidth(float);  void SetMinLength(float);  void SetHitExtra(float);
void SetColors(D2D1_COLOR_F thumb, D2D1_COLOR_F hoverThumb, D2D1_COLOR_F track);
void SetIdleDelay(float);  void SetAutoShrink(bool);  void MarkActive();
inline static float ShrunkWidthRatio;   // 默认 0.30
```
- 拖动 → `animate=false`（跟手）；点轨道 → `animate=true`。悬停扩张 + 空闲缩小；宿主用 `ShrunkWidthRatio` 预留槽位。

###block_red_start
**易错**

- `ValueChanged` 是 `std::function`（不是 `ZSignal`），签名 `(float, bool)`。
- `ShrinkTarget` 的“空闲等待缩小”倒计时**不再**算作活跃动画——否则会把整窗顶进动画模式导致数据重绘不落屏。代价：空闲缩小变**惰性**（到点后由下一帧触发）。
###block_red_end

- **`版本`**：`v1.11.0` 起独立复用；`ShrunkWidthRatio` `v1.13.0`。

###chapter: SplitView


###block_green_start
**推荐**

- 用 pane 长度 API 配置两侧区域和折叠状态；动画由控件测量进度驱动。
###block_green_end

###block_orange_start
**警告**

- 折叠/展开共享同一侧别状态；调整 pane 时同时考虑最小值和拖动释放后的缓动。
###block_orange_end

```cpp
enum class Orientation { Vertical, Horizontal };   // Vertical = 左右两栏 + 竖直分隔条
ZSignal<float> SplitChanged;   // 新比例 0..1
void SetFirst/SetSecond(std::shared_ptr<UIElement>);
void SetSplitRatio(float);  void SetSplitterWidth(float);  void SetMinFirst/MinSecond(float);
void SetInsufficientSpaceDefaultSide(int);  int GetInsufficientSpaceDefaultSide() const;
void SetAutoCollapseOnInsufficientSpace(bool);  bool GetAutoCollapseOnInsufficientSpace() const;
ZSignal<int> CollapsedChanged;   // 0=未折叠 1=第一栏 2=第二栏
void SetCollapseEnabled(bool);   bool IsCollapseEnabled() const;   void SetCollapseThreshold(float);
void CollapseFirst/CollapseSecond();   void Expand();   bool IsFirstCollapsed/IsSecondCollapsed() const;
void SetExpandButtonColors(Color,Color,Color);   void SetExpandButtonSize(float w,float h);
void SwitchToFirst/SwitchToSecond(bool animate = true);  void SwitchToPane(int side, bool animate = true);
void SetSwitchAnimationDuration(float);  void SetSwitchAnimationEasing(Easing);
bool IsSwitching() const;  float GetSwitchProgress() const;  int GetActivePane() const;
ZSignal<int> ActivePaneChanged;   // 1=first, 2=second
bool UseCache() const override { return false; }
```
- **折叠（`v1.21.0`）**：分隔条拖近边缘时只显示半透明方向预览，松手后才把该侧尺寸缓动到 0。边缘随后出现展开按钮，点击缓动回 `SetMinFirst/MinSecond`（未设则回折叠前比例）；可用 `SetCollapseEnabled(false)` 整体关闭。
- **全屏面板切换（v1.28.0）**：`SwitchToFirst/Second` 从一个完整面板滑动过渡到另一个完整面板（类似 PageHost），不依赖两面板同时容得下；方向/时长/缓动可配置，结束后更新折叠状态并发出 `ActivePaneChanged`。
- 当剩余空间连 `minFirst + minSecond` 都放不下时，展开按钮仍然显示，但会变灰、不可悬停也不可点击；空间恢复后自动重新启用。

###block_red_start
**易错**

- `Orientation` 命名反直觉（`Vertical` 指竖直分隔条、水平排列两栏）。
- 覆盖层与本控件内部的 `Overlay` 子元素有关——它是**最后一个子元素**（框架按子元素顺序绘制），所以天生画在两栏内容**之上**；不要试图在 `SplitView::Draw` 里画这类装饰（会被内容盖住）。
###block_red_end

- **`版本`**：`v1.12.0`；NaN/Inf 守卫 `v1.14.0`；折叠/小按钮 `v1.21.0`。

###chapter: Drawer（v1.25.0）


###block_green_start
**推荐**

- 先选 Overlay/Push/Permanent 与四边方向，再设置面板内容和遮罩；Esc/点外部关闭由控件统一处理。
###block_green_end

###block_orange_start
**警告**

- Overlay 的命中区域必须跟可见带圆角面板一致，透明基座不能挡住底层页面。
###block_orange_end

```cpp
enum class DrawerSide { Left, Right, Top, Bottom };
enum class DrawerMode { Overlay, Push, Permanent };
ZSignal<bool> OpenChanged;  ZSignal<> Opened, Closed, ScrimClicked;
void SetContent/SetPanel(std::shared_ptr<UIElement>);
void SetSide(DrawerSide);  void SetMode(DrawerMode);  void SetPanelSize(float);
void SetPanelPadding(const Thickness&);  void SetPanelCornerRadius(float);
void SetPanelBackgroundColor(Color);  void SetPanelBorderColor(Color);
void SetPanelShadow(bool);  void SetPanelShadowColor(Color);
void SetContentBorder(bool);  void SetContentBorderColor(Color);  void SetContentBorderCornerRadius(float);
void SetScrimColor(Color);  void SetScrimOpacity(float);  void SetModal(bool);
void SetDismissOnScrimClick(bool);  void SetDismissOnEscape(bool);
void SetFocusOnOpen(std::shared_ptr<UIElement>);
void SetAnimationDuration(float);  void SetAnimationEasing(Easing);
void Open/Close/Toggle();  bool IsOpen/IsAnimating() const;  float GetOpenProgress() const;
```
###block_list_start
###block_item_start
**Overlay**

圆角遮罩覆盖内容；点外部或 Esc 关闭。适合导航、筛选等临时面板。
###block_item_end
###block_item_start
**Push**

打开时内容让位，面板参与布局；适合需要同时查看列表和详情的场景。
###block_item_end
###block_item_start
**Permanent**

常驻侧栏，无动画/遮罩，`Close` 无效；适合固定导航或设置入口。
###block_item_end
###block_list_end

###block_green_start
**推荐**

优先把 `Drawer` 当根布局或放进 `GridLayout` 的 cell；普通内容放 Overlay，需要内容缩窄时用 Push，长期导航用 Permanent。面板内容用 `SetPanel`，主内容用 `SetContent`。
###block_green_end

###block_orange_start

###block_red_start
**易错**

- `SetContent` 是主内容（会被抽屉遮住/让位），`SetPanel` 才是抽屉面板。把面板内容塞进 `SetContent` 不会得到面板背景、内边距、圆角和阴影。
- `SetPanelSize` 是面板**外框**尺寸；默认 16px 内边距会先从面板内容中扣除（例如 `200` 的外宽只剩 `168` 给内容）。面板内容需要更宽时，调大 `SetPanelSize` 或减小 `SetPanelPadding`。
- `Drawer` 是布局控件，只覆盖它自己的 arranged rect（根布局或某个 `GridLayout` cell），**不覆盖**窗口标题栏/菜单栏；要压暗整个内容区就放在对应区域的最外层。
- `Open()` 立即把目标状态设为打开并触发 `OpenChanged`；`Opened`/`Closed` 要等动画结束才触发。`IsOpen()` 返回目标状态，不是当前进度；动画中请用 `IsAnimating()` / `GetOpenProgress()`。
- `Permanent` 模式会强制打开、进度直接为 1、无动画/遮罩；`Close()` / `SetOpen(false)` 被忽略。从 Permanent 切回 Overlay/Push **不会自动关闭**，需要再调 `Close()`。
- Scrim 只在 Overlay 模式存在；`SetDismissOnScrimClick` / `ScrimClicked` 只在 `SetModal(true)` 且进度 > 0 时生效。`SetModal(false)` 后点击会落到内容上，`ScrimClicked` 不会触发。
- `SetScrimOpacity(0)` 只是把遮罩画成透明，模态命中仍在（仍拦截点击）；要穿透请用 `SetModal(false)`。
- `SetContentBorder` 只在 Overlay 模式绘制；Push/Permanent 没有内容边框。`SetPanelShadow` 的内层会被不透明面板背景覆盖，只有外侧阴影可见，边框最后绘制。
- Esc 拦截和 `SetFocusOnOpen` 都要求 `Drawer` 已挂到 `Window`；还没 attach 时不会注册 Esc，也不会执行聚焦。
###block_red_end

- **`版本`**：`v1.25.0`。

###chapter: TabView

```cpp
struct Tab { std::shared_ptr<Label> label; std::shared_ptr<Page> page; bool closable; ... };
ZSignal<int> SelectionChanged;   ZSignal<int> TabCloseRequested;
int  AddTab(const std::wstring&, std::shared_ptr<UIElement> content=nullptr, bool closable=false, int id=-1);
int  AddTab(std::shared_ptr<Label>, ...);  int FindTabById(int) const;  int GetTabId(int) const;  bool RemoveTabById(int);
void InsertTab(int, ...);  void RemoveTab(int);  void ClearTabs();
void SetTabTitle(int, ...);  void SetTabLabel(int, std::shared_ptr<Label>);  void SetTabContent(int, ...);
void SetSelectedIndex(int);  int GetSelectedIndex() const;
void SetTransitionDirection(PageHost::TransitionDirection);  void SetAutoTransitionDirection(bool);
```

###block_red_start
**易错**

- 内容由内部 `PageHost` 承载；`AddTab` 首个页签会自动选中并触发 `SelectionChanged`。
- `SetSelectedIndex`/切换是**异步**的（过渡动画结束才定），`GetSelectedContent()`/索引在动画期间可能仍是旧值。
###block_red_end

- **`版本`**：`v1.11.0`；Label 化标题 + `SetTabLabel` `v1.13.0`；加锁 `v1.15.0`。

###chapter: MenuItem


###block_green_start
**推荐**

- 普通项、复选项、单选项、子菜单和横向 Row 用现成工厂；动作放 Clicked 或菜单回调。
###block_green_end

###block_orange_start
**警告**

- 菜单项回调可能打开模态框；框架会排队派发以避免在菜单析构栈上直接重入。
###block_orange_end

```cpp
enum class Type { Normal, Separator, Submenu, Row };
enum class MenuRowLayout { Inline, IconTop };
enum class MenuRowWidth { Equal, ContentFit };
struct MenuRowOptions {
    int columns = 0;   float gap = 4.0f;   float minItemWidth = 72.0f;   float maxItemWidth = 180.0f;
    float inlineHeight = 32.0f;   float iconTopHeight = 64.0f;
    float iconSize = 18.0f;   float iconTopSize = 24.0f;
    MenuRowLayout layout = MenuRowLayout::Inline;   MenuRowWidth width = MenuRowWidth::Equal;
    bool showShortcuts = false;
};
std::wstring text;   ZSignal<> Clicked;   std::shared_ptr<Menu> submenu;
Type type = Normal;   bool enabled = true;   int id = 0;
bool checkable = false, checked = false, radio = false, isDefault = false, danger = false;
std::wstring shortcut;   std::optional<Color> bgColor, textColor;   std::optional<FontSpec> font;
std::shared_ptr<UIElement> icon;
std::vector<std::shared_ptr<MenuItem>> children;   MenuRowOptions rowOptions;
void SetGlyphIcon(Icon, float size = 0.0f);   void SetImageIcon(std::shared_ptr<Image>, float w = 0, float h = 0);
```

###chapter: Menu


###block_green_start
**推荐**

- 用 AddItem/AddCheckItem/AddSubmenu 声明一个短生命周期菜单，再交给按钮、上下文菜单或 `ShowAt`。
- `StatusBar` 的默认 `SurfaceAlt` 背景会乘以当前大表面的 `SurfaceOpacity`（Fluent 默认 0.40），因此始终能透出 Acrylic / Mica；自定义 Provider 不应把状态栏默认设成全透明 `None`，需要更弱或更强时覆盖 `Surface.Opacity`。
###block_green_end

###block_orange_start
**警告**

- 菜单是临时顶层；回调里不要再同步遍历已经关闭的菜单对象，持有 shared_ptr 或依赖框架保活。
###block_orange_end

```cpp
void AddItem(const std::wstring& text, std::function<void()> cb = nullptr, int id = 0);
void AddCheckItem(const std::wstring& text, bool checked);
void AddCheckItemCb(const std::wstring& text, bool checked, std::function<void(bool)> onToggle);
void AddCheckItemRadio(const std::wstring& text, bool checked, std::function<void(bool)> onToggle);
void AddSeparator();   void AddSubmenu(const std::wstring& text, std::shared_ptr<Menu> submenu, int id=0);
static std::shared_ptr<MenuItem> MakeItem(const std::wstring& text, std::function<void()> cb = nullptr, int id = 0);
static std::shared_ptr<MenuItem> MakeSeparator();
void AddRow(std::vector<std::shared_ptr<MenuItem>> children, MenuRowOptions options = {});
std::vector<std::shared_ptr<MenuItem>> items;
std::function<void(Menu&)> onOpening;   ZSignal<int> ItemSelected;
std::function<void()> onClosed;   // 弹出层关闭后回调
void ShowAt(int screenX, int screenY);   void ShowAtCursor();   // 独立弹出（托盘/右键）
```
- `AddRow` 创建一个横向行（`Type::Row`）；子项使用独立图标/文字/禁用/danger/快捷键/子菜单。行内每项拥有独立 hover 区域，Row 本身不是可点击命令。
- `MenuRowLayout::IconTop` 使用图标在上、文字在下；`ContentFit` 按内容测宽后分配，`Equal` 均分；Row 内可用 `Menu::MakeSeparator()` 插入竖向分割线。
- `MenuItem::icon` 是独立 `UIElement`；`SetGlyphIcon` / `SetImageIcon` 会创建自己的 `Label`，不要跨菜单项复用同一可视元素。
- 菜单回调仍然推迟到 UI 帧执行；Row 子项回调只触发一次。
- `AddCheckItemCb` / `AddCheckItemRadio` 用弱引用观察菜单项；菜单项在回调执行前被删除时，旧回调会自动失效，不会访问已销毁对象。

###block_red_start
**易错**

- 菜单项回调会 `PostToUIThread` **推迟到当前消息之后**执行（因为回调常开模态框，若在当前 WndProc 栈上关菜单会触发 UAF）。
###block_red_end

###chapter: MenuWindowBase / MenuWindow


###block_green_start
**推荐**

- 用 AddItem/AddCheckItem/AddSubmenu 声明一个短生命周期菜单，再交给按钮、上下文菜单或 `ShowAt`。
###block_green_end

###block_orange_start
**警告**

- 菜单是临时顶层；回调里不要再同步遍历已经关闭的菜单对象，持有 shared_ptr 或依赖框架保活。
###block_orange_end

```cpp
class MenuWindowBase : public Window {
    bool CreatePopup(int widthDip, int heightDip, int screenX, int screenY);
    void ShowAtPoint(int x, int y);  void Hide();  void CloseAll();
    void SetStandalone(bool);  bool IsPointInPopupTree(POINT ptScreen);
    virtual bool OnMenuKeyDown(int vk);
};
class MenuWindow : public MenuWindowBase {
    MenuWindow(std::shared_ptr<Menu> menu, HWND ownerHwnd, int x, int y);
};
```
- 弹出窗口用 `WS_EX_NOACTIVATE|TOOLWINDOW|TOPMOST`、无 DWM 边框，`WM_MOUSEACTIVATE` 返回 `MA_NOACTIVATE` 不抢焦点。
- 菜单未限宽时按全部项目文字、粗体默认项与快捷键列完整测量宽度，不把可读标签压缩为省略号。

###block_red_start
**易错**

- `CloseAll()` 只销毁 HWND；对象的 `shared_ptr`/`unique_ptr` 在消息处理器**之外**析构。
###block_red_end

###chapter: MenuBar / StatusBar（v1.19.2）


###block_green_start
**推荐**

- 用 AddItem/AddCheckItem/AddSubmenu 声明一个短生命周期菜单，再交给按钮、上下文菜单或 `ShowAt`。
###block_green_end

###block_orange_start
**警告**

- 菜单是临时顶层；回调里不要再同步遍历已经关闭的菜单对象，持有 shared_ptr 或依赖框架保活。
###block_orange_end

```cpp
class MenuBar : public UIElement {
    int AddMenu(const std::wstring& title, std::shared_ptr<Menu> menu = nullptr);   // menu 省略自动建
    std::shared_ptr<Menu> GetMenu(int i) const;   int MenuCount() const;   void CloseMenu();
    void SetFont(const FontSpec&);   void SetTextColor(Color);   void SetHoverColor(Color);   void SetOpenColor(Color);
};
class StatusBar : public UIElement {
    int AddPanel(const std::wstring& text, bool rightAlign = false);
    int AddPanel(Icon, const std::wstring& text, bool rightAlign = false);
    void SetPanelText(int i, const std::wstring&);   void SetPanelIcon(int i, Icon);   int PanelCount() const;
    void SetFont(const FontSpec&);   void SetColors(Color bg, Color border, Color text);
};
```
- `MenuBar` 点击条目弹出该 `Menu`（复用菜单弹层）；**悬停只高亮、不自动展开**；菜单打开期间条目保持“按下”，关闭后复原。
- 用 `Window::SetMenuBar` / `SetStatusBar` 挂到窗口（见「自定义标题栏」）。
- **`版本`**：`v2.5.0` 让 Fluent `SurfaceAlt × Opacity × SurfaceOpacity` 真正进入 `StatusBar::Draw()` 绘制乘数，并由离屏 WIC 像素回归验证既非不透明白底也非全透明。

###block_orange_start

###chapter: MessageBox / FastButton


###block_green_start
**推荐**

- 总是传所属窗口/owner，让弹窗居中、任务栏分组和焦点恢复遵循模态规则。
###block_green_end

###block_orange_start
**警告**

- 进入模态循环前会释放调用窗口的鼠标捕获，保证首次点击不会穿透或丢失。
###block_orange_end

```cpp
enum class FastButton : unsigned { None=0, OK=1<<0, Cancel=1<<1, Apply=1<<2, Close=1<<3, Yes=1<<4, No=1<<5, Help=1<<6 };
bool HasFlag(FastButton set, FastButton flag);
class MessageBox : public Window {
    enum class Icon { None, Info, Warning, Error, Question };
    enum class Lang { English, Chinese };
    MessageBox(Window* parent, const std::wstring& title, const std::wstring& content,
               Icon icon = Icon::None, FastButton buttons = FastButton::OK, bool blocking = true);
    FastButton GetResult() const;   ZSignal<FastButton> ButtonClicked;   void EndDialog(FastButton);
    void SetUserContent(std::shared_ptr<UIElement>);
};
```
- 按钮顺序 Yes/No/OK/Apply/Cancel/Close/Help；**Enter = 最左按钮**，**ESC = Cancel/Close**（否则最左）。

###block_red_start
**易错**

- `ZufyUIWindowTool.h` 里 `#undef` 了 Win32 `MessageBox` 宏——调用 Win32 请用 `MessageBoxW/A`。
- `blocking=true` 会在**构造函数内部**跑模态循环；`SetUserContent` 后没有预设按钮，必须自己 `EndDialog`。
###block_red_end

###chapter: 数据视图 | ListView、TableView、TreeView、TreeNode（虚拟化、隐藏/筛选/可见序）
```cpp
struct ViewLabelData { std::wstring text; std::vector<LabelRun> runs; Icon icon = Icon::None; float iconSize = 0; Color iconColor, textColor; };
struct AsyncLabelBatch { int first = 0; std::vector<ViewLabelData> rows; };
struct AsyncCellBatch { int first = 0; int cols = 0; std::vector<std::vector<ViewLabelData>> rows; };
using AsyncLabelFetcher = std::function<AsyncLabelBatch(int, int, AsyncCancelToken, AsyncProgress)>;
using AsyncCellFetcher = std::function<AsyncCellBatch(int, int, AsyncCancelToken, AsyncProgress)>;
```


###block_red_start
**易错重灾区**

- 自 **v1.15.0** 起三个视图都是**视口虚拟化 + Label 池化**。
- 存在**两套坐标**：**源行号**（稳定，旧 API/信号用它）与**可见序**（隐藏/筛选/排序之后）。**混用是头号 bug 来源。**
- 虚拟模式下每行没有持久 `Label`；`SetTextFast` 是池 rebind 路径。
###block_red_end

###chapter: ListView


###block_green_start
**推荐**

- 大数据优先 `SetItemProvider`；需要按钮式导航行时用主题圆角模式，元数据绑定项目而不是易变下标。
###block_green_end

###block_orange_start
**警告**

- 渲染线程开启时，排序/增删/换项等数据修改用 RenderGuard 串行化。
###block_orange_end

```cpp
enum class SelectionMode { Single, Extended, Multi, None };
ZSignal<int> SelectionChanged, ItemClicked, ItemDoubleClicked, ItemRightClicked;
ZSignal<std::vector<int>> SelectionChangedMulti;   ZSignal<int,bool> ItemCheckStateChanged;
float ContentToLocalX/Y(float) const;   float LocalToContentX/Y(float) const;   // v1.10.0
void AddItem(const std::wstring&);   void AddItemWidget(std::shared_ptr<Label> rich);   void SetItem(int, const std::wstring&);
std::wstring GetItemText(int) const;   int GetItemCount() const;
void SortItems(std::function<bool(const std::wstring&,const std::wstring&)>);   void ScrollToItem(int);
void BeginUpdate();   void EndUpdate();
// 虚拟化（v1.15.0）
void SetItemCount(int n);
void SetItemProvider(int n, std::function<std::wstring(int)>);
using AsyncRowFetcher = std::function<AsyncRowBatch(int first, int count, AsyncCancelToken, AsyncProgress)>;
void SetAsyncItemProvider(int n, AsyncRowFetcher);  void NotifyReset(int n = -1);  void NotifyChanged(int first, int count);
using ItemLabelProvider = std::function<void(int, Label&)>;   void SetItemLabelProvider(int n, ItemLabelProvider);
void SetAsyncLabelProvider(int n, AsyncLabelFetcher);
void SetRichTextClip(Label::RichTextClip);
void SetItemHidden(int src, bool=true);   bool IsItemHidden(int src) const;   void ClearHidden();
void SetFilter(std::function<bool(int)>);  void ClearFilter();
void SetViewComparator(std::function<bool(int,int)>);  void SortView(bool ascending=true);  void ClearViewSort();
int  VisibleCount() const;   int SourceOfVisible(int vi) const;   int VisibleOfSource(int src) const;
std::wstring TextAtVisible(int vi) const;   void SetSelectedVisible(int vi);   int GetSelectedVisible() const;
// 勾选 / 每项元数据
void SetCheckable(bool);  void SetItemChecked(int src,bool);  std::vector<int> GetCheckedIndices() const;
void SetItemDisabled(int src,bool=true);  void SetItemTextColor(int src,Color);  void SetItemToolTip(int src,const std::wstring&);
void SelectAll();  void ClearSelection();  void ClearMultiSelection();
std::vector<int> GetSelectedIndices() const;  std::vector<bool> GetSelectionStates() const;  bool IsIndexSelected(int) const;
```

###block_red_start
**易错**

- `SortItems()` 会重排 `items_` 并**清空多选/勾选**；`SortView` 只改**可见序**。
- 池化下改行文本走 `SetTextFast`，且容器宽度变化必须重测（`v1.18.0` 修：新增 `poolW_`，宽度变也重测，修省略号错位）。
- `SetFilter` / `SetViewComparator` 把 `std::function` **存在控件里**；按引用捕获外部变量会有悬空风险。虚拟模式下比较器每次都会调 `GetItemText`，大表请先快照文本，避免重复哈希查找。
- `SetItemHeight`、`SetRowHeight`、`SetItemHeightAt`、`SetRowHeightAt`、`SetNodeRowHeight` 都会把高度夹到 ≥1；需要按内容自动计算时使用各自 `Auto*` API，不要用 0 代替自动模式。
- `ListView` 的按钮模式把普通/悬停/选中背景都画成内缩圆角矩形；Y 轴指示器按行中心缓动。
###block_red_end

- **`版本`**：`BeginUpdate` `v1.9.6`；坐标转换 `v1.10.0`；虚拟化/隐藏/筛选/可见序 `v1.15.0`。

###chapter: ListView 任意内容（v2.3.0）

ListView 每一行除了普通文本 `Label`，还可以放任意一个尚未挂载父级的 `UIElement`；按钮模式、圆角选中/悬停背景、指示器和勾选框仍由 ListView 绘制，自定义内容放在按钮内部真实内容区。

```cpp
using ItemContentProvider = std::function<std::shared_ptr<UIElement>(int)>;
bool AddItemContent(std::shared_ptr<UIElement> content, const std::wstring& text = {});
bool SetItemContent(int row, std::shared_ptr<UIElement> content);
bool ClearItemContent(int row);
bool SetItemContentProvider(int count, ItemContentProvider provider);
void SetItemContentPadding(const Thickness& padding);
const Thickness& GetItemContentPadding() const;
std::shared_ptr<UIElement> GetItemContent(int row) const;
int GetHoveredIndex() const;
```

###block_green_start
**推荐**

- 固定行内容用 `AddItemContent` / `SetItemContent`；大列表用 `SetItemContentProvider`，仅在行第一次进入可见视口时创建内容。
- 行中按钮、输入框、勾选框等需要交互的控件实现 `IsFocusable()`（或重写 `IsPointerInteractive()`）；点击交互控件由控件消费，点击行内内容空白区域仍选择该行。
- 内容的数据刷新由调用方完成：provider 内容变化后调用 `NotifyChanged(first, count)`，整批重建调用 `NotifyReset()`。
###block_green_end

###block_orange_start
**警告**

- 同一 `UIElement` 不能同时绑定到多行；先 `ClearItemContent` 或替换原行再复用。
- `MoveItem` / 交换 / 排序会同步移动每行内容和普通文本；`RemoveItem` / `Clear` 会解除自定义内容的父级，不会替调用方销毁外部持有的 `shared_ptr`。
- 虚拟 provider 返回的内容由 ListView 缓存并持有；`NotifyChanged` 会使对应范围的缓存失效并解除父级，下一次可见时才重新调用 provider。
###block_orange_end

- **`版本`**：`v2.3.0` 新增任意内容、懒加载 provider、按钮模式统一内容区与交互路由。

###chapter: ListView 自动行高与异步失败（v2.3.7）

ListView 支持固定行高、按源行手动覆盖、按当前宽度自动测量三种模式。自动模式优先服从手动行高覆盖；新行滚入视口时补测，并用首个可见行做滚动锚点补偿。自动列宽与行高缓存不会因滚动位置改变采样集合。

```cpp
inline static float DefaultAutoItemHeightMin = 8.0f;
inline static float DefaultAutoItemHeightMax = 4096.0f;
void SetItemHeightAt(int sourceRow, float height);
bool ClearItemHeightAt(int sourceRow);
float GetItemHeightAt(int sourceRow) const;
void SetAutoItemHeight(bool enable);
bool IsAutoItemHeight() const;
void SetAutoItemHeightLimits(float minimum, float maximum);
float GetAutoItemHeightMin() const;
float GetAutoItemHeightMax() const;
void SetAutoItemHeightPadding(float verticalPadding);
float GetAutoItemHeightPadding() const;
void RecalculateItemHeights();
ZSignal<std::exception_ptr> AsyncLoadFailed;
void SetAsyncPlaceholder(std::wstring loading, std::wstring failed);
bool IsAsyncLoading() const;
bool HasAsyncLoadFailed() const;
const std::wstring& GetAsyncLoadError() const;
bool RetryAsyncLoad();
```

###block_green_start
**推荐**

- 富内容行或需要随可用宽度换行的行启用 `SetAutoItemHeight(true)`，再用 `SetAutoItemHeightLimits` 和 `SetAutoItemHeightPadding` 限定上下界与上下留白。
- 异步 provider 抛异常时，用 `SetAsyncPlaceholder` 给出明确的加载/失败文案，并订阅 `AsyncLoadFailed` 或读取 `GetAsyncLoadError()`；由用户点击后退避调用 `RetryAsyncLoad()`。
###block_green_end

###block_orange_start
**警告**

- 旧的成功缓存行在失败后仍可继续显示；失败状态不会自动无限重试，`RetryAsyncLoad()` 只在失败态返回 `true` 并重新调度缺失范围。
- 手动 `SetItemHeightAt` / `SetAutoItemHeight(false)` 会改变后续行高策略；富内容内容尺寸变化后应调用 `NotifyChanged` 或 `RecalculateItemHeights`，不要依赖滚动触发隐式全量重测。
- 异步 label/row batch 的 `first` 与行数必须严格等于请求范围；响应契约不匹配会进入失败态并发出 `AsyncLoadFailed`，错误响应不会写入缓存，也不会自动重试。
###block_orange_end

- **`版本`**：`v2.3.7` 新增按源行高度覆盖、自动行高与限制、异步加载/失败占位和重试查询。

###chapter: TableView


###block_green_start
**推荐**

- 列、行、单元格数据由 source 或 provider 提供；列宽和可见性变化显式失效缓存。
###block_green_end

###block_orange_start
**警告**

- 富单元格与纯文本单元格是两条路径；排序/删列后必须重映射按行列的元数据。
###block_orange_end

```cpp
enum class SelectionMode { Cell, Row, Column, None };
static long long CellKey(int r,int c); static int CellKeyRow(long long); static int CellKeyCol(long long);
ZSignal<int,int> CellClicked, CellDoubleClicked, CurrentCellChanged, CellRightClicked;
ZSignal<int> HeaderClicked;  ZSignal<std::vector<std::pair<int,int>>> SelectionChangedCells;
void SetRowCount(int);  void SetColumnCount(int);  void BeginUpdate();  void EndUpdate();  void AppendRow/Column(); InsertRow/Column(int); RemoveRow/Column(int);
void SetItem(int row,int col,const std::wstring&);  std::wstring GetItemText(int r,int c) const;
using CellLabelProvider = std::function<void(int,int, Label&)>;   void SetCellLabelProvider(int rows,int cols,CellLabelProvider);
void SetAsyncCellLabelProvider(int rows, int cols, AsyncCellFetcher);
void SetRichTextClip(Label::RichTextClip);
void SetHeaderLabel(int,const std::wstring&);  void SetColumnWidth(int,float);   // 最小 40
void SetColumnAlignment(int, TextHAlign);   void SetRowHeight(float);  void SetRowHeightAt(int,float);
void SetColumnVisible(int,bool);
void SetStretchLastColumn(bool);  bool GetStretchLastColumn() const;   // 默认 true
// 虚拟化（v1.15.0，全部按“源行”）：SetItemHidden/SetFilter/SetViewComparator/SortView/VisibleCount/SourceOfVisible/VisibleOfSource
// 选中 / 勾选 / 元数据
void SetSelectionMode(SelectionMode);  void SetCurrentCell(int,int);  void SelectRow/Column(int);
void SelectRowNoScroll(int);  void SetCurrentCellNoScroll(int,int);
struct CellHit { int row = -1, col = -1; explicit operator bool() const; };
CellHit HitTestCellAt(float x,float y);  float GetScrollOffsetY() const; void SetScrollOffsetY(float);
void SelectAll();  void ClearSelection();  std::vector<std::pair<int,int>> GetSelectedCells() const;  std::vector<int> GetSelectedRows() const;
void SetCheckable(bool);  void SetRowChecked(int,bool);  void SetRowDisabled(int,bool);
void SetCellTextColor(int,int,Color);   void SetCellToolTip(int,int,const std::wstring&);
void SetColumnComparator(int, std::function<bool(const std::wstring&,const std::wstring&)>);  void SortByColumn(int,bool=true);
```

`HitTestCellAt` 与鼠标路由使用同一套表头、滚动条和行高几何。`SelectRowNoScroll` / `SetCurrentCellNoScroll` 用于程序化恢复选择但不移动视口；`GetScrollOffsetY` / `SetScrollOffsetY` 读写当前滚动位置。

`SetStretchLastColumn(true)`（默认）在可见列总宽小于视口时把剩余宽度补给最后一个可见列；`SetStretchLastColumn(false)` 恢复固定列宽。补宽只影响显示宽度与命中几何：`GetColumnWidth` 仍返回配置/自动测量宽度，滚动范围按未拉伸总宽计算，隐藏最后一列时自动改由前一个可见列补宽。`DataGrid` 继承同一策略。

###block_red_start
**易错**

- 默认 `Cell` 选择；行/单元格元数据随插入/删除/排序**重映射**；隐藏列不参与命中。
- `SetRowHeight` 与 `SetRowHeightAt` 都夹到 ≥1；自动行高需显式 `SetAutoRowHeight(true)`，不要靠传 0。
- 自动列宽默认只采样当前视图顺序的前 128 行；滚动不会改变采样集合。需要完整扫描时设 `SetAutoColumnWidthSampleRows(0)`。
###block_red_end

###chapter: TableView 任意内容、自动尺寸与异步失败（v2.3.7）

任意 `UIElement` 可作为单元格内容；自动列宽、自动行高、异步加载失败状态与重试均提供显式 API，provider 内容按需绑定到可见区域并在失效时释放父级。

```cpp
using CellContentProvider = std::function<std::shared_ptr<UIElement>(int row, int col)>;
bool SetCellContent(int row, int col, std::shared_ptr<UIElement> content);
bool ClearCellContent(int row, int col);
std::shared_ptr<UIElement> GetCellContent(int row, int col) const;
bool SetCellContentProvider(int rows, int cols, CellContentProvider provider);
void SetCellContentPadding(const Thickness& padding);
const Thickness& GetCellContentPadding() const;
size_t GetCachedCellContentCount() const;
void SetAutoColumnWidth(bool enable);
bool IsAutoColumnWidth() const;
void SetAutoColumnWidthLimits(float minimum, float maximum);
float GetAutoColumnWidthMin() const;
float GetAutoColumnWidthMax() const;
void SetAutoColumnWidthPadding(const Thickness& padding);
Thickness GetAutoColumnWidthPadding() const;
void SetAutoColumnWidthSampleRows(int maximumRows);
int GetAutoColumnWidthSampleRows() const;
void RecalculateColumnWidths();
void SetAutoRowHeight(bool enable);
bool IsAutoRowHeight() const;
void SetAutoRowHeightLimits(float minimum, float maximum);
float GetAutoRowHeightMin() const;
float GetAutoRowHeightMax() const;
void SetAutoRowHeightPadding(float verticalPadding);
float GetAutoRowHeightPadding() const;
void RecalculateRowHeights();
ZSignal<std::exception_ptr> AsyncLoadFailed;
void SetAsyncPlaceholder(std::wstring loading, std::wstring failed);
bool IsAsyncLoading() const;
bool HasAsyncLoadFailed() const;
bool AsyncCellsFailed() const;
const std::wstring& GetAsyncLoadError() const;
bool RetryAsyncLoad();
bool RetryCells();
```

###block_green_start
**推荐**

- 单元格里放按钮、开关、输入框等交互控件时，控件的点击由自身消费；空白区域仍按表格行/单元格规则命中。大表优先 `SetCellContentProvider`，不要一次性创建所有单元格。
- 自动列宽使用固定采样集合，默认 128 行；如果数据列可能超过采样范围，启动时调用 `SetAutoColumnWidthSampleRows(n)` 或设 `0` 全量扫描，之后滚动不会改变列宽。
- 异步单元格加载失败后显示失败占位并保持最后一次成功缓存，调用者订阅 `AsyncLoadFailed`，读取 `GetAsyncLoadError()`，再显式 `RetryAsyncLoad()` / `RetryCells()`。
###block_green_end

###block_orange_start
**警告**

- 同一个 `UIElement` 不能绑定多个单元格；替换内容会解除旧内容父级但不会销毁调用方仍持有的 `shared_ptr`。
- `SetColumnWidth` 为单列设置手动覆盖；`ClearColumnWidth` 才把该列交还给自动列宽。手动行高覆盖优先于自动行高。
- TableView 没有 `NotifyChanged` / `NotifyReset`；provider 数据变化后调用 `RefreshCells()`，需要刷新自动尺寸时显式 `RecalculateColumnWidths()` / `RecalculateRowHeights()`。View 内滚动或重复选中不会重新调用 provider。
- 异步单元格 batch 的 `first`、总列数 `cols`、行数与每行宽度必须严格匹配请求；不匹配会进入失败态并发出 `AsyncLoadFailed`，不会写到别的行/列，也不会自动无限重试。
###block_orange_end

- **`版本`**：`v2.3.7` 新增任意单元格内容、自动列宽/行高、固定采样集合、异步失败状态与重试。

###chapter: TreeNode（普通结构体）

```cpp
enum class CheckState { Unchecked, PartiallyChecked, Checked };
std::vector<std::shared_ptr<Label>> columns;   // 每列一个真实 Label；col0 = 节点文本
std::weak_ptr<TreeNode> parent;                // 弱引用！用 .lock()
std::vector<std::shared_ptr<TreeNode>> children;
bool expanded;  int depth;  void* userData;
bool hasChildren;  bool hasChildrenHinted;
std::wstring icon;  bool checkable;  CheckState checkState;  bool selected;  bool enabled;
std::wstring tooltip;   Color bgColor = Color(0,0,0,0);   // 行背景，v1.17.0
```

###block_red_start
**易错**

- `parent` 是 `weak_ptr`；行背景用 **`node->bgColor`** 直接字段（**没有** `SetNodeBackgroundColor`）。
###block_red_end

- **`版本`**：`bgColor` `v1.17.0`。

###chapter: TreeView


###block_green_start
**推荐**

- 普通模式保留层级指针和表头；NavigationView 使用单列按钮模式，悬停/选中由行背景统一绘制。
###block_green_end

###block_orange_start
**警告**

- 指示器纵向比例全库一致；同层切换沿 Y 缓动，跨层切换先定 Y 再沿 X 进缓出。
###block_orange_end

```cpp
enum class SelectionMode { Single, Extended, Multi };   enum class CheckMode { Linked, Independent };
ZSignal<std::shared_ptr<TreeNode>> SelectionChanged, NodeClicked, ItemDoubleClicked, ItemRightClicked;
ZSignal<std::shared_ptr<TreeNode>,bool> ExpandChanged;   ZSignal<int> HeaderClicked;
ZSignal<std::shared_ptr<TreeNode>, TreeNode::CheckState> ItemCheckStateChanged;
void SetColumnCount(int);  void SetHeaderLabels(const std::vector<std::wstring>&);  void SetColumnWidth(int,float);
using NodeLabelProvider = std::function<void(const std::shared_ptr<TreeNode>&, int, Label&)>;
void SetNodeLabelProvider(NodeLabelProvider);   void RefreshNodeLabels();
void SetAsyncNodeLabelProvider(AsyncCellFetcher);
void SetRichTextClip(Label::RichTextClip);
void SetStretchLastColumn(bool);  bool GetStretchLastColumn() const;   // v1.27.2
void SetButtonMode(bool);  bool IsButtonMode() const;
void SetButtonSpacing(float);  float GetButtonSpacing() const;
void SetButtonCornerRadius(float);  float GetButtonCornerRadius() const;
std::shared_ptr<TreeNode> AddRoot(const std::wstring&);   std::shared_ptr<TreeNode> AddChild(parent, const std::wstring&);
void RemoveNode(node);  void RemoveChildren(node);  void MoveNode(node, newParent, int index);  void Clear();
void BeginUpdate();  void EndUpdate();                       // v1.15.0：延后 BuildVisibleList（避免 O(N^2)）
void SetLazyLoader(std::function<void(std::shared_ptr<TreeNode>)>);   // called before expanding a node
void SetNodeText(node,int col,const std::wstring&);   void SetNodeTooltip(node, ...);   void SetNodeIcon(node, ...);   void SetNodeHasChildren(node, bool);
void ExpandNode(node,bool);  void ExpandAll();  void CollapseAll();  void ExpandToDepth(int);
void SetExpandAnimationDuration(float seconds);  float GetExpandAnimationDuration() const;
float GetNodeExpandProgress(node) const;  bool HasActiveExpandAnimation() const;
void SetDefaultExpandDepth(int);                             // 只影响之后插入的节点
void SetFilter(std::function<bool(const std::shared_ptr<TreeNode>&)>);   void Search(const std::wstring&);
void SetSelectionMode(SelectionMode);  void SetSelectedNode(node);  std::vector<std::shared_ptr<TreeNode>> GetSelectedNodes() const;
void SetCheckable(bool enable);  void SetCheckableShallow(bool enable);  void SetCheckMode(CheckMode);
void SetNodeCheckable(node, bool);   void SetNodeCheckableRecursive(node, bool);
void SetNodeEnabled(node, bool);     void SetNodeEnabledRecursive(node, bool);
void SetNodeCheckState(node, TreeNode::CheckState);
void SetNodeCheckStateFull(node, TreeNode::CheckState, bool updateChildren, bool updateParent);
float GetScrollOffsetY() const;   void SetScrollOffsetY(float);   void ScrollToNode(node);   // v1.17.0
```

###block_red_start
**易错**

- `Search` 保留命中节点**及其祖先链**；`SetDefaultExpandDepth` 只影响**未来**插入；`CheckMode::Linked` 自动算 `PartiallyChecked`。
- `GetVisibleNodeAt` 按**最新重建**的可见列表索引，不是节点树顺序。
- `MoveNode` 不能把节点移到自己的后代（返回 `false`，树不变）；忽略返回值会误以为移动成功。
- 节点展开/收起默认使用 0.18 秒、可反向中断的连续动画：子树按实际高度逐步展开，子行通过祖先裁剪区逐行揭示，箭头旋转与进度同步；设为 0 可立即切换。
- `SetButtonMode(true)` 面向导航场景：强制单列，隐藏表头和网格线，根表面默认透明且无外围边框，并默认关闭框选；每个节点的普通、悬停、选中背景都是显式内缩圆角按钮，按钮间距与圆角由 `SetButtonSpacing` / `SetButtonCornerRadius` 控制。
- 按钮模式下圆角背景覆盖完整行，展开箭头、文字与圆角指示器都位于按钮命中区内；指示器左缘与按钮可见左边界对齐。`NavigationView` 默认折叠子页，并把 `ExpandChanged` 写回页面状态，重建可见列表时不会重新展开所有页面。
- 原版 TreeView 的指示器独立于行绘制并区分两套转场：新旧节点层级相同（或按钮模式）时 X 固定、仅 Y 按 ListView 的方式缓动；跨层级时 Y 立即到目标行，X 先短暂保持，再匀速移动，末段平滑减速到目标缩进。纵向高度比例继续与 ListView 等控件统一使用 `IndicatorHeightRatio`。
###block_red_end

- **`版本`**：`BeginUpdate`/`SetNodeText`/tooltip + 并发 `v1.15.0`；首列省略号修 `v1.16.0`；`Get/SetScrollOffsetY` + `ScrollToNode` + 节点 `bgColor` `v1.17.0`；`SetStretchLastColumn` 末列补宽 `v1.27.2`。
- **v1.27.2 列宽补充**：`SetStretchLastColumn(true)`（默认）在内容总宽小于视口时把剩余宽度补给最后一列，避免单列树中文标签被 40px 最小列宽截成 `...`；`SetStretchLastColumn(false)` 恢复固定列宽行为。

###chapter: TreeView 任意内容、自动尺寸与异步失败（v2.3.7）

TreeView 可以把任意 `UIElement` 放入节点列，自动测量列宽与节点行高，并对节点标签和按需子节点加载分别提供失败状态、错误文本与重试入口。

```cpp
using NodeContentProvider = std::function<std::shared_ptr<UIElement>(const std::shared_ptr<TreeNode>& node, int column)>;
bool SetNodeContent(const std::shared_ptr<TreeNode>& node, int column, std::shared_ptr<UIElement> content);
bool ClearNodeContent(const std::shared_ptr<TreeNode>& node, int column);
std::shared_ptr<UIElement> GetNodeContent(const std::shared_ptr<TreeNode>& node, int column) const;
void SetNodeContentProvider(NodeContentProvider provider);
void SetNodeContentPadding(const Thickness& padding);
const Thickness& GetNodeContentPadding() const;
size_t GetCachedNodeContentCount() const;
void SetAutoColumnWidth(bool enable);
bool IsAutoColumnWidth() const;
void SetAutoColumnWidthLimits(float minimum, float maximum);
float GetAutoColumnWidthMin() const;
float GetAutoColumnWidthMax() const;
void SetAutoColumnWidthPadding(const Thickness& padding);
Thickness GetAutoColumnWidthPadding() const;
void SetAutoColumnWidthSampleRows(int maximumRows);
int GetAutoColumnWidthSampleRows() const;
void RecalculateColumnWidths();
void SetAutoRowHeight(bool enable);
bool IsAutoRowHeight() const;
void SetAutoRowHeightLimits(float minimum, float maximum);
float GetAutoRowHeightMin() const;
float GetAutoRowHeightMax() const;
void SetAutoRowHeightPadding(float verticalPadding);
float GetAutoRowHeightPadding() const;
void RecalculateRowHeights();
void SetAsyncLazyLoader(AsyncTreeChildrenFetcher fetcher);
bool IsNodeLoading(const std::shared_ptr<TreeNode>& node) const;
bool IsNodeLoadFailed(const std::shared_ptr<TreeNode>& node) const;
bool RetryAsyncNodeLoad(const std::shared_ptr<TreeNode>& node);
ZSignal<std::exception_ptr> AsyncLoadFailed;
void SetAsyncPlaceholder(std::wstring loading, std::wstring failed);
bool IsAsyncLoading() const;
bool HasAsyncLoadFailed() const;
const std::wstring& GetAsyncLoadError() const;
bool RetryAsyncLoad();
```

###block_green_start
**推荐**

- 树节点承载开关、按钮或复合布局时，为 provider 返回的节点内容保持稳定节点身份；虚拟化区域离开视口后 provider 缓存会被裁剪，滚回时按需重建。
- 自动行高适用于中英文换行和自定义内容；自动列宽默认只采样当前视图顺序前 128 行，设 `SetAutoColumnWidthSampleRows(0)` 可改为全量扫描，滚动不会触发隐式重采样。
- 按需子节点加载用 `IsNodeLoading` / `IsNodeLoadFailed` 显示当前节点状态并调用 `RetryAsyncNodeLoad(node)`；节点标签异步加载则用 `AsyncLoadFailed` / `HasAsyncLoadFailed` / `RetryAsyncLoad`。
###block_green_end

###block_orange_start
**警告**

- `SetNodeContent` 的同一元素只能属于一个节点列；替换、清除、折叠虚拟缓存和重置会解除旧父级，但不会替调用方销毁其仍持有的 `shared_ptr`。
- 手动 `SetColumnWidth` / `SetNodeRowHeight` 会覆盖对应列或节点的自动测量；`ClearColumnWidth` / `ClearNodeRowHeight` 恢复自动策略。已绑定的可见内容尺寸变化会在下一次布局中基于已缓存控件重新测量；其他数据/内容变化后仍需显式重算，不要依赖滚动。
- `RetryAsyncLoad()` 只重试节点标签批量加载；单个子节点失败必须调用 `RetryAsyncNodeLoad(node)`。失败不会自动无限重试。
- 节点标签 batch 的 `first`、`cols`、行数与每行宽度必须严格匹配请求，否则进入失败态并发出 `AsyncLoadFailed`，不会把错误数据绑定到其他节点。
###block_orange_end

- **`版本`**：`v2.3.7` 新增 TreeView 任意节点内容、自动列宽/行高、固定采样集合、节点异步加载失败态与重试。

###chapter: 数据控件 Flyout 编辑（v2.3.0）

ListView、TableView、DataGrid、TreeView 的用户编辑统一使用 **独立 Flyout**，不在单元格内塞编辑控件。双击、F2 或配置后的 Enter 打开 Flyout；目标行/单元格/节点只作为锚点。库不修改数据模型，提交回调负责写回。

```cpp
enum class DataEditKind { Text, Number, Choice, Boolean, Custom };
enum class DataEditTriggers : unsigned { None, DoubleClick, F2, Enter, Default };
enum class DataEditLanguage { English, Chinese };
class DataEditController {
public:
    using Lang = DataEditLanguage;
    static void SetLanguage(Lang language);  static Lang GetLanguage();
    // editing / commit / cancel API omitted
};
struct DataEditRequest { /* row, column, TreeNode, text, columnTitle, bounds, view */ };
struct DataEditActions { std::function<void()> commit, cancel; std::function<void(const std::wstring&)> setError; };
struct DataEditorSession {
    std::shared_ptr<UIElement> content;
    std::shared_ptr<UIElement> focusTarget;
    std::function<std::wstring()> readValue;
    std::function<void(const std::wstring&)> setError;
    std::function<void()> activate;
    bool allowEmptyRead = false;
};
using DataEditorFactory = std::function<DataEditorSession(const DataEditRequest&, const DataEditActions&)>;
using DataEditValidator = std::function<DataEditResult(const DataEditRequest&, const std::wstring&)>;
using DataEditCommitter = std::function<DataEditResult(const DataEditRequest&, const std::wstring&)>;
using DataEditFlyoutFactory = std::function<void(Flyout&)>;
// Shared by ListView / TableView / DataGrid / TreeView:
void SetEditor(DataEditKind kind, std::vector<std::wstring> choices = {});
void SetEditorFactory(DataEditorFactory factory);
void SetEditValidator(DataEditValidator validator);
void SetEditCommitter(DataEditCommitter committer);
void SetEditorFlyout(DataEditFlyoutFactory factory);
void SetEditTriggers(DataEditTriggers triggers);
bool BeginEdit(int row, int column = 0);  bool CommitEdit();  void CancelEdit();
bool IsEditing() const;  std::optional<DataEditRequest> CurrentEdit() const;
const std::wstring& GetEditError() const;
```

###block_green_start
**推荐**

- 内置 `Text / Number / Choice / Boolean` 提供统一 Flyout 面板、错误标签、Cancel / Apply 按钮，文案默认英文；应用可调用 `DataEditController::SetLanguage(DataEditController::Lang::Chinese)` 切换为“编辑值 / 编辑条目 / 启用 / 取消 / 应用”等中文文案。同一语言状态也覆盖 TreeView 默认首列、DataGrid 校验/提交错误和异步加载兜底错误。只需要改内容时优先使用 `SetEditorFactory`。
- 工厂返回的 `content` 是完全由用户控制的 `UIElement`（可包含任意按钮、布局、输入控件、预览）。用提供的 `actions.commit()` / `actions.cancel()` / `actions.setError()` 驱动会话；自己提供 `readValue` 或用 `allowEmptyRead` + 自定义提交逻辑。
- 需要改 Flyout 本身（Placement、Alignment、最大尺寸、箭头、阴影、拖动、Pin、背景等）时使用 `SetEditorFlyout`，它在每次打开前收到原始 `Flyout&`。
###block_green_end

###block_orange_start
**警告**

- `DataEditorFactory` 返回的 `content` 必须是新建且未挂载父级/窗口的元素；库把它作为 Flyout 内容拥有并在关闭时释放。
- `DataEditValidator` / `DataEditCommitter` 返回 `DataEditResult::Reject(message)` 时 Flyout 保持打开并显示错误；只有接受后才关闭并发出 `EditCommitted`。
- Esc、点击外部或调用 `CancelEdit()` 会取消并发出 `EditCanceled`，不会调用提交回调。普通列表/表格视图滚动会取消编辑；DataGrid 的结构/数据源变化也会取消。
- `DataGrid::SetEditor(sourceColumn, GridEditor::...)`、`EditCell`、`Undo` / `Redo` 保持兼容；`DataGrid` 的编辑历史仍由它自己维护。
###block_orange_end

- **`版本`**：`v2.3.0` 新增 Flyout 编辑、自定义内容工厂和 Flyout 配置回调；`v2.4.2` 增加 `DataEditController::SetLanguage()` 基础文案切换；`v2.5.0` 将语言状态补齐到列表编辑标题、TreeView 默认首列、DataGrid 校验/提交错误与异步加载兜底错误。

###chapter: 图表 | ChartBase、BarChart、LineChart、PieChart（v1.18.0）

> 头文件 `ZufyUICharts.h`。`ChartBase` 集中处理绘图几何、Nice 刻度、类别轴、网格、图例、调色板、内部滚动条、吸附轴、悬停/命中、Ctrl 缩放、拖动平移、进场动画；`BarChart`/`LineChart` 只实现 `DrawData`。

最小示例：
```cpp
#include "ZufyUICharts.h"
auto chart = std::make_shared<BarChart>();
chart->AddSeries(L"销量");
chart->AddCategory(L"Q1"); chart->AddCategory(L"Q2"); chart->AddCategory(L"Q3");
chart->SetSeriesValues(0, { 12.0, 30.0, 22.0 });
chart->SetWidth(420); chart->SetHeight(260);   // 图表尺寸来自自身，必须显式给或给布局权值
root->AddChild(chart);
```

###chapter: ChartBase

```cpp
enum class AText { Left, Center, Right };   enum class AVert { Top, Center };
struct Series { std::wstring name; std::vector<double> values; Color color; };
inline static std::vector<Color> DefaultPalette;   // 8 色
ZSignal<int,int> PointClicked;    // (series, category)
ZSignal<int> CategoryClicked;     // (category)

// 数据
void AddCategory(const std::wstring&);
void AddSeries(const std::wstring& name, const std::vector<double>& v = {});
void SetValue(int s, int c, double);
void SetSeriesValues(int s, const std::vector<double>&);      // 重置并重播进场动画
void UpdateSeriesValues(int s, const std::vector<double>&);   // 只重绘，不重播动画（实时刷新用）
void ClearData();
int CategoryCount() const;   int SeriesCount() const;

// 配置
void SetPalette(const std::vector<Color>&);   void SetSeriesColor(int s, Color);
void SetValueAxisRange(double min, double max);   void SetValueAxisAutoRange();
void SetValueTickCount(int n);   void SetValueTickStep(double);
void SetValueFormat(int decimals, const std::wstring& prefix=L"", const std::wstring& suffix=L"");
void SetShowGrid(bool);  void SetShowVGrid(bool);  void SetShowLegend(bool);  void SetShowValues(bool);
void SetShowCategoryLabels(bool);  void SetLabelFont(const FontSpec&);   void SetColors(Color axis, Color grid, Color label);
void SetStickyAxes(bool);   // 吸附轴（默认开）
void SetAnimationEnabled(bool);   void SetAnimationDuration(float);
void SetCategoryWidth(float);   void SetPlotHeight(float);   void SetFitPlotSize(bool);
void SetReferenceLine(double value, const std::wstring& label=L"", Color c=...);   void ClearReferenceLine();
void SetVReferenceLine(int category, const std::wstring& label=L"", Color c=...);  void ClearVReferenceLine();

// 扩展点
virtual void DrawData(ID2D1RenderTarget*) = 0;
virtual void ComputeValueRange(double& lo, double& hi);
virtual void UpdateHover(float,float);   virtual void OnDataClick(float,float);
virtual std::wstring HoveredText() const;
```

###block_red_start
**易错**

- 自定义 `ChartBase` 子类**必须调用 `InitScrollBars()`**（`BarChart`/`LineChart` 构造里已调），否则内部滚动条为空。
- 实时数据用 `UpdateSeriesValues`（不重播动画），别用 `SetSeriesValues`（会重置进场动画，配合 250ms 刷新会一直闪）。
- `SetValueAxisRange(min,max)` 仅当 `max>min` 生效；滚轮 `Ctrl`=缩放(0.4..3)、`Shift`=横向滚动、否则纵向；拖动位移 > 4 DIP 才判为平移。
- 折线**面积填充的基线夹在可见轴范围内**（`ValueY(clamp(0, axisMin, axisMax))`），自动量程下不会填满整块。`LineChart` 进场为左→右揭示。
###block_red_end

- **`版本`**：`SetFillWidth/Height(true)` 在父级给出约束时会铺满；无约束（`avail=FLT_MAX`）且未设尺寸时**回退默认 `420×260`**（v1.19.4 起；不再塌成 0）。图表默认拉伸权值为 0，需要它随布局铺满时用 `SetFillWidth/Height(true)` 或权值。

###chapter: BarChart


###block_green_start
**推荐**

- 通过系列/数据 API 填值，再设值轴、网格、图例与标签；动画只作用于视觉进度。
###block_green_end

###block_orange_start
**警告**

- 实时更新值不应重播整段进场动画；固定范围时明确设置 min/max 防止坐标跳动。
###block_orange_end

```cpp
enum class Orientation { Vertical, Horizontal };   // v1.18.0补全 Horizontal 实现
enum class StackMode { Grouped, Stacked, PercentStacked, Overlapped };
void SetOrientation(Orientation);  void SetStackMode(StackMode);
void SetBarGap(float 0..0.9);  void SetStackBarRatio(float 0.1..1);  void SetGroupGap(float 0..0.9);
void SetCornerRadius(float);  void SetBarOutline(float w, Color c=...);
void SetBarColor(int s, int c, Color);  void SetSelectedCategory(int c);
```

###chapter: LineChart


###block_green_start
**推荐**

- 用系列数据、标记、面积填充与坐标轴 API 组合折线图；数据更新和样式更新分开。
###block_green_end

###block_orange_start
**警告**

- 颜色/标记/面积 alpha 都是显式状态，主题切换后不要在绘制内部保留旧颜色。
###block_orange_end

```cpp
enum class Marker { None, Circle, Square };
void SetLineWidth(float);  void SetSmooth(bool);  void SetDashed(bool);
void SetShowMarkers(bool);  void SetMarkerSize(float);  void SetMarker(Marker);
void SetAreaFill(bool on, float alpha=0.25f);
```

###chapter: PieChart（独立 UIElement）


###block_green_start
**推荐**

- PieChart 默认拉伸权为 0，给它显式尺寸或布局权值，再由 `AddSlice` 加数据。
###block_green_end

###block_orange_start
**警告**

- 绘制半径、命中半径与滚轮缩放共用同一 zoom；改缩放不要只改绘制。
###block_orange_end

```cpp
enum class LabelMode { None, Percent, Value, LabelAndPercent };
ZSignal<int> SliceClicked;
void AddSlice(const std::wstring& label, double value, Color = auto);
void Clear();   int SliceCount() const;
void SetDonut(float ratio);   // 0=饼图，0.5=环形
void SetStartAngle(float deg);   void SetClockwise(bool);   void SetSliceGap(float deg);
void SetLabelMode(LabelMode);   void SetShowLegend(bool);   void SetPalette(...);
void SetZoom(float);   float GetZoom() const;   // v1.18.0：滚轮缩放 0.4..4
bool OnMouseWheel(float,float) override;   // 滚轮缩放；绘制半径与命中检测同用 zoom_
void SetAnimationEnabled(bool);
```

###block_red_start
**易错**

- `PieChart` 默认拉伸权值为 0，需要显式尺寸或布局权值。
- 标签带引导线，**右半边文字左对齐接在引线末端右边、左半边右对齐贴在末端左边**。
###block_red_end

###chapter: Image / ImageManager / ImageDeviceCache

```cpp
class Image { int Width() const; int Height() const; bool IsNull() const; ... };
static std::shared_ptr<Image> Image::FromHBITMAP(HBITMAP, bool premultipliedAlpha = true);   // 从文件/资源/HICON/流加载
class ImageDeviceCache { /* 按渲染目标缓存的设备位图 */ };
```
- 设备丢失时（`UIZSignals::DeviceReset`）应释放与渲染目标绑定的位图缓存。
- `Image::FromHBITMAP(hbmp, premultipliedAlpha = true)` 默认按 **HBITMAP 的 alpha 通道处理**；Shell 图标或 GDI+ 生成的 alpha 位图可传 `false`；32bpp 无 alpha 的位图按不透明处理。

###block_red_start
**易错**

###block_red_end

###chapter: TrayIcon

```cpp
bool Add(HICON icon, const std::wstring& tooltip, UINT id=1);
void SetIcon(HICON);  void SetToolTip(const std::wstring&);  void SetMenu(std::shared_ptr<Menu>);
void SetClickImmediate(bool);   bool IsClickImmediate() const;
void SetBadge(Color = ...);   void ClearBadge();
enum class BalloonIcon : DWORD { None, Info, Warning, Error, Custom };
void ShowBalloon(const std::wstring& title, const std::wstring& text, BalloonIcon = BalloonIcon::Custom, HICON = nullptr, ...);
ZSignal<> Clicked, DoubleClicked, RightClicked, HoverEnter, HoverLeave, BalloonClicked, ...;
```
- 相同 `id` 再次 `Add` 变 `NIM_MODIFY`；Explorer 重启后自动重加。

###block_red_start
**易错**

- NOTIFYICON_VERSION_4 下右键以 `WM_CONTEXTMENU` 在回调里到达，**双击需手动计时**（没有 `WM_LBUTTONDBLCLK`）。自定义回调消息 `WM_APP+0x400`。
###block_red_end

- **`版本`**：`v1.16.0` 修回调消息撞号。

###chapter: 系统对话框 — FileDialog / ColorDialog（v1.16.0）


###block_green_start
**推荐**

- 始终调用真实 Windows Shell 文件/颜色对话框，并把 owner、过滤器、文件夹、多选策略交给调用方。
###block_green_end

###block_orange_start
**警告**

- 取消返回空 optional，不代表错误；调用方要区分取消、无选择和路径校验失败。
###block_orange_end

```cpp
struct FileFilter { std::wstring label; std::vector<std::wstring> patterns; };
struct FileDialogOptions {
    std::wstring title, initialDir, defaultFileName, defaultExtension;
    std::vector<FileFilter> filters; int filterIndex = 1;
    bool addAllFiles = true, pickFolders = false, multiSelect = false, save = false, forceFilesystem = true;
};
```
- 基于 `IFileDialog`/`ChooseColor`；`forceFilesystem=true` 强制文件系统路径（否则可能返回虚拟项）。

###chapter: 应用注册 AppInfo / RegisterApp


###block_green_start
**推荐**

- 只有确实需要任务栏身份/通知归属时才注册 AUMID，并显式提供身份信息。
###block_green_end

###block_orange_start
**警告**

- 应用注册涉及用户级注册表和图标缓存；必须尊重显式授权宏，退出时清理自己写入的内容。
###block_orange_end

```cpp
struct AppInfo { std::wstring displayName, aumid; std::shared_ptr<Image> icon; };
bool RegisterApp(const AppInfo&);     // 或 Application::Instance().RegisterApp(info)
```
- 默认只设 AUMID（零文件/注册表副作用）；定义 `ZUFYUI_ALLOW_APP_REGISTRATION` 才会写 `%LOCALAPPDATA%\ZufyUI\AppReg\...` 与 `HKCU\...\AppUserModelId`（让 Win10/11 toast 显示应用名/图标），退出自动清理。

###chapter: 原生窗口宿主 — `HwndView`（v1.23.0）

> 头文件 `ZufyUIHwndView.h`（`ZufyUIWindowTool.h` 末尾会包含）。用于把 WebView2 的 HWND controller、摄像头/采集窗口、第三方原生控件、进程外窗口嵌进 ZufyUI 布局。

```cpp
class HwndView : public UIElement {
public:
    explicit HwndView(HWND owner, bool activate = false);
    HWND GetHostHwnd() const;
    void SetContentHwnd(HWND external, bool own = false);
    HWND GetContentHwnd() const;
    void SetObscured(bool on);
    bool IsObscured() const;
    void SetOnBoundsChanged(std::function<void(HWND, int, int)>);
};
```

- 实现：创建一个**普通 Win32 顶层 owned 弹窗**作为宿主；`SetContentHwnd` 会把外部 HWND `SetParent` 成它的 `WS_CHILD` 并显式显示。移动/缩放宿主时子窗口由系统一起走；宿主客户区负责裁剪，再叠加 `SetWindowRgn`（元素矩形 ∩ 主窗口客户区 ∩ 所有祖先 `GetClipRect`，含 `ScrollViewer` 视口）。
- **`v2.3.5` 生命周期与尺寸修正**：`SetContentHwnd` 在重父化前清理 `WS_POPUP / WS_CAPTION / WS_THICKFRAME / WS_MINIMIZEBOX / WS_MAXIMIZEBOX / WS_SYSMENU` 顶层边框样式，并立即按宿主当前客户区调整外部 HWND；元素脱离窗口时注销 overlay 同步回调，销毁时关闭 owned 内容并清理宿主。`ZufyUIProfessional.h` 的 `WebView` 适配器同步提供 `Close()`、`IsAttached()`，析构时关闭 Controller。
- **`跨进程风险`**：跨进程 `SetParent` 技术合法但不推荐——会串联输入队列（一方卡死拖死另一方）、阻止部分窗口消息、可能出现间歇性不稳定，且目标进程可能不知道窗口被重父化。**优先同进程**；跨进程仅作最后手段。
- **`约定`**：需要“内容进合成、无 airspace”的网页/视频 → 用下面的 `CreateExternalVisual` / WebView2 `CompositionController`。

###block_red_start
**易错**

- 主窗口是 `WS_EX_NOREDIRECTIONBITMAP + DComp`，**子 HWND 不会被合成**，不能用普通子控件；`HwndView` 是 **airspace 浮窗**——永远在主窗口内容之上、窗口内自绘的下拉/ToolTip 压不住它（菜单是独立顶层窗口，不受影响）。
###block_red_end

###chapter: 外部视觉挂载 — `Window::CreateExternalVisual`（v1.23.0）

适合 WebView2 CompositionController、视频/采集等**能渲染进 DComp** 的内容。

```cpp
IUnknown* Window::CreateExternalVisual();
void Window::SetExternalVisualBounds(IUnknown* visual, float x, float y, float w, float h);
void Window::RemoveExternalVisual(IUnknown* visual);
int  Window::AddOverlaySync(std::function<void()>);
void Window::RemoveOverlaySync(int id);
void Window::SyncOverlays();
```

- 返回一个 WinRT `ContainerVisual`（已插到根视觉最上层），交给 `controller->put_RootVisualTarget(visual)`；元素 `Arrange` 时用 `SetExternalVisualBounds` 设位置/尺寸（DIP，内部换算物理像素）。
- `AddOverlaySync/RemoveOverlaySync/SyncOverlays` 供 `HwndView` 等“外部窗口宿主”注册同步回调，一般无需直接调用。

###block_red_start
**易错**

- 设备丢失/重建后视觉树会重建 → 监听 `Window::DeviceLost`，重新 `CreateExternalVisual` 并重挂。
###block_red_end

###chapter: Drag & Drop | 拖放载荷、源端与落点目标


###block_green_start
**推荐**

- 拖放优先元素级 `SetDropTargetEnabled`/`Drag*` 信号；图片可作拖源，Expander 用内容与展开 API。
###block_green_end

###block_orange_start
**警告**

- 拖放更新会重新检查可见、启用、只读与生命周期；回调里隐藏/销毁目标会自动离开并取消效果。
###block_orange_end

###block_red_start
**错误**

- 禁止重新引入 `IDragSourceHelper::InitializeFromWindow`；Shell 在部分系统会在错误路径 `GlobalFree` 造成崩溃。
###block_red_end

> 拖放由 `ZufyUIDragDrop.h` 提供（`ZufyUI.h` 末尾已包含）。应用内默认 MOVE，跨应用 COPY。

- 同控件内文本拖动：源端先删原选区、再按落点插入并左移修正；目标端检测私有格式 `ZufyUI.TextSource` 跳过重复插入。
- `DragData` 按 `GlobalSize` 有界读取 HGLOBAL，不假设载荷已终止；文本在缓冲区中找不到 `L'\0'`、文件列表为空或结构非法、格式/存储介质不匹配时返回空结果，`GetFormatData` 会先清空输出。
- `DragDataBuilder` 会忽略含嵌入 NUL 的文本、空文件列表、含空路径/NUL 的路径列表和无效自定义格式名；没有任何有效载荷时 `Window::BeginDrag` 返回 `DROPEFFECT_NONE`。
- 落点在每次拖动更新时重新检查有效启用、可见、只读和元素生命周期；目标在回调中隐藏、禁用或被销毁时会派发离开并取消效果。窗口在 `IDataObject::SetData(..., fRelease=TRUE)` 的不支持格式、介质不匹配和错误路径上也会释放 `STGMEDIUM`。

###block_red_start
**易错**

- `DragEventArgs.x/y` 是**元素相对 DIP**（不是屏幕像素）。
- 拖放路由不持有会跨回调失效的裸目标；目标/窗口在 `DragEnter`、`DragOver`、`DragLeave` 或 `Drop` 中销毁后，旧悬停与数据对象会立即清理。`BeginDrag` 的已执行效果使用独立 receipt，`DoDragDrop` 期间源窗口销毁也不会在消息循环返回后访问已亡窗口。
- `Expander` 的展开高度由动画进度进入 `Measure`，不再写用户可见的 `height_`；父布局仍会随动画收拢/推开后续元素。
- 初始折叠时也会测量一次 content；展开状态的内容始终留在 `childrenView_` 中，避免折叠再展开后内容不显示。
- 内容裁剪会留 at least 4px bleed（并叠加 content 自身 bleed），避免 ComboBox 边框/阴影/焦点环被切。
###block_red_end

- **`版本`**：折叠/展开用与页面切换相同的 **smoothstep 缓动**；箭头随同一缓动**旋转**（收起向下 → 展开向上）。`v1.26.0` 修复首次展开未测量、折叠再展开内容丢失和内容裁剪。
- **`版本`**：标题条悬停**高亮**（圆角）；`ComboBox` 下拉箭头同样改为随展开**旋转**的 chevron。
- 图片展示用 `Label`：`SetImage` + `SetImageFit(true)`（等比缩放至完整可见）+ `SetDragSource`（拖出）。
- **`版本`**：整窗接收——`Window::SetDropTargetEnabled(true)` + 窗口级 `DragEnter/DragOver/DragLeave/Drop`（`x/y` 为客户区 DIP）。
- **`版本`**：`Expander::SetIcon(Icon, size)` 在标题前加图标；`TextEdit` 撤销/重做改为标准方案（撤销/重做都还原当时的选区与光标）。


###chapter: Expander | 可折叠内容卡片

###block_green_start
**推荐**

- 用 `SetContent` 提供折叠内容，`SetExpanded/Toggle` 控制状态，`ExpandedChanged` 同步业务；标题图标由 `SetIcon` 设置。
###block_green_end

```cpp
// ---- Expander：可折叠卡片 ----
class Expander : public UIElement {
    Expander(const std::wstring& title = L"", const std::wstring& subtitle = L"");
    void SetTitle/SetSubtitle(const std::wstring&);   void SetContent(std::shared_ptr<UIElement>);
    std::shared_ptr<UIElement> GetContent() const;
    void SetExpanded(bool);   bool IsExpanded() const;   void Toggle();
    void SetIcon(Icon, float size = 22.0f);   // 标题前图标（None = 无）
    ZSignal<bool> ExpandedChanged;
};

```

###chapter: SettingsList | 设置行列表

###block_green_start
**推荐**

- 每个设置项通过 `AddRow` 提供图标、标题、副标题与点击回调；需要稳定定位时传显式 id，并连接 `RowClicked`。
###block_green_end

```cpp
// ---- SettingsList：设置行列表 ----
class SettingsList : public UIElement {
    void AddRow(Icon, const std::wstring& text, const std::wstring& subtitle, std::function<void()> onClick, const std::wstring& id = {});
    ZSignal<int> RowClicked;
};
```


###chapter: 主题系统 | Theme（v1.19.0+）


###block_green_start
**推荐**

- 优先通过语义 ThemeRole 取色；大表面保留约 40% 透明度让窗口 Acrylic/Mica 透出。
###block_green_end

###block_orange_start
**警告**

- 显式调用过 `Set*Color` 的控件会锁定颜色，主题切换不再覆盖；想继续换肤就不要提前写死颜色。
###block_orange_end

###block_red_start
**错误**

- `Backdrop` 是窗口基色；显式设置 tint 后主题不会替你改回来，别把它当成控件背景色。
###block_red_end

```cpp
// 语义色角色（按“角色”取色，而不是按控件）
enum class ThemeRole { Text, TextSecondary, TextDisabled, TextOnAccent,
    Surface, SurfaceAlt, SurfaceRaised, Backdrop, Overlay,
    Control, ControlHover, ControlPressed, ControlDisabled,
    Accent, AccentHover, AccentPressed,
    Border, Divider, FocusRing, Selection,
    ScrollTrack, ScrollThumb, ScrollThumbHover,
    Danger, Warning, Success, Info, Shadow, Count };
struct Theme { Color colors[(int)ThemeRole::Count]; FontSpec font, fontCaption, fontMono;
    float cornerRadius; float surfaceOpacity; bool isDark; std::wstring name;
    Color Get(ThemeRole) const;   void Set(ThemeRole, Color);
    static Theme Light();   static Theme Dark();   static Theme HighContrast(); };

// 应用级
void ThemeManager::SetAppTheme(const Theme&);   void ThemeManager::SetLight/DarkAppTheme();
Theme& ThemeManager::AppTheme();   bool ThemeManager::IsDark();
void ThemeManager::SetSurfaceOpacity(float);   float ThemeManager::GetSurfaceOpacity();
// 跟随系统（注册表 AppsUseLightTheme + DWM AccentColor；WM_SETTINGCHANGE 等自动重解析）
void ThemeManager::SetFollowSystem(bool);   bool ThemeManager::IsFollowingSystem();
bool ThemeManager::SystemPrefersDark();   Color ThemeManager::SystemAccent();   Theme ThemeManager::SystemTheme();
// 测试钩子：模拟系统主题（绕过注册表）
void ThemeManager::DebugForceSystemTheme(bool enable, bool dark, bool highContrast);
// 色差重映射：任意硬编码色 → 主题色（精确表，未命中原样返回、保留 alpha）
void ThemeManager::SetColorMap(std::unordered_map<uint32_t, Color>);   Color ThemeManager::Map(Color);
// 钩子注册：返回 RAII HookHandle（析构自动断开）；库内部固定钩子用 RegisterHookPermanent
HookHandle ThemeManager::RegisterHook(std::function<void(const Theme&)>);
HookHandle ThemeManager::RegisterSubtreeApplier(std::function<void(UIElement*, const Theme&)>);
// 调试：主题名 + 各 Role 的 AARRGGBB（调试通道命令 23 GetTheme）
std::wstring ThemeManager::Dump();

// 窗口级
void Window::SetTheme(const Theme&);   const Theme& Window::GetTheme();
void Window::SetUseAppTheme(bool = true);   bool Window::IsUsingAppTheme();   void Window::RefreshTheme();
ZSignal<Window*> UIZSignals::ThemeChanged;   // nullptr=应用级
ZSignal<Window*> UIZSignals::ThemeReapply;   // 页面/标签切换后重套可见子树
```
- 取色优先级：**实例显式设色 > 窗口主题 > 应用主题**。控件只要被显式调用过任何 `Set*Color`，就标记为“用户设色”，主题切换**不再覆盖它**；其余控件跟随主题。
- `Theme::surfaceOpacity` 默认 `0.40`，用于 Card、List/Table/Tree、Tab 内容、Expander、Drawer 等大表面，让窗口 Acrylic/Mica 透出；高对比度默认 `1.0`。可通过 `ThemeManager::SetSurfaceOpacity()` 全局调整，或用元素 `SetSurfaceOpacity()` / `StyleTokens::SurfaceOpacity` 局部覆盖。

###block_red_start
**易错**

- `Backdrop` 是**窗口/背景基色**（浅色白、深色黑）；`SetBackdrop/SetBackgroundColor` 显式指定 tint 后主题不再改它。
###block_red_end

- **`版本`**：`v1.19.0` 引入；窗口周边（标题栏三件套）跟随**系统**主题而非窗口主题；`WM_SETTINGCHANGE/WM_THEMECHANGED/WM_DWMCOLORIZATIONCOLORCHANGED/WM_SYSCOLORCHANGE` 自动重解析。

###chapter: 样式 Provider | 资源、模板、状态与自定义绘制（v2.0.0；v2.1.0 扩充）


###block_green_start
**推荐**

- 先从默认 Fluent 快路径开始，只覆盖需要的 token；复杂视觉再上渐变、位图、Custom Brush 或 PaintOverride。
###block_green_end

###block_orange_start
**警告**

- 级联顺序是默认值 → 应用 Provider → 窗口 Provider → 元素值 → part 值；规则越具体优先，同具体度后加覆盖。
###block_orange_end

###block_red_start
**错误**

- Provider 不能外扩圆角边界、改裁剪边界、改命中/布局，也不能做成“先变亮再变暗”的状态动画。
###block_red_end

> 主题不是重写控件，而是把“已经存在的绘制逻辑”接到可替换的视觉值上。动画、命中、布局、滚动和裁剪仍由控件自己负责；Provider 只决定颜色、填充、圆角、边框、字体和 part 模板。

```cpp
enum class StyleState : uint32_t {
    Normal, Hover, Pressed, Selected, Checked, Focused, Disabled,
    Expanded, Dragging, Indeterminate, Invalid
};
struct StyleFill {
    enum class Kind { Inherit, None, Solid, LinearGradient,
                      RadialGradient, Bitmap, Custom };
    static StyleFill None();
    static StyleFill Solid(Color);
    static StyleFill Linear(float x1, float y1, float x2, float y2,
                            std::vector<StyleGradientStop>);
    static StyleFill Radial(float cx, float cy, float rx, float ry,
                            std::vector<StyleGradientStop>);
    static StyleFill Bitmap(std::function<ComPtr<ID2D1Bitmap>(ID2D1RenderTarget*)>,
                            D2D1_BITMAP_BRUSH_PROPERTIES, D2D1_EXTEND_MODE = D2D1_EXTEND_MODE_CLAMP);
    static StyleFill Custom(std::function<ComPtr<ID2D1Brush>(ID2D1RenderTarget*, const Rect&)>);
};
enum class StylePaintLayer { Background, Content, Overlay };
struct StylePaintContext {
    StyleQuery query;
    ID2D1RenderTarget* renderTarget;
    Rect bounds;
    StyleCorners corners;
};
enum class StyleValueOrigin { Default, Provider, Element, Part };
struct StyleCorners {
    StyleCorners(); explicit StyleCorners(float uniform);
    StyleCorners(float tl, float tr, float br, float bl);
};
using StyleValue = std::variant<Color, float, bool, Thickness,
                                FontSpec, StyleFill, StyleCorners>;

class StyleProvider {
public:
    virtual StyleSnapshot ResolveBase(const StyleQuery&, const StyleSnapshot&);
    virtual StyleSnapshot ResolveResources(const StyleQuery&) const;
    virtual StyleSnapshot ResolveState(const StyleQuery&) const;
    virtual bool PaintOverride(const StylePaintContext&, StylePaintLayer) const;
    virtual std::shared_ptr<const ControlTemplate>
        ResolveTemplate(const TemplateQuery&) const;
};
class StyleSheetProvider : public StyleProvider {
public:
    StyleRule& AddRule(std::wstring controlType = {});
    StyleRule& AddResourceRule(std::wstring controlType = {});
    void Clear();
};
void Window::SetStyleProvider(std::shared_ptr<const StyleProvider>);
void Window::ClearStyleProvider();
void Window::RefreshStyle();
void Window::SetUseAppStyleProvider(bool = true);
void Window::SetStyleCacheCapacity(size_t capacity);
size_t Window::GetStyleCacheCapacity() const;
size_t Window::GetStyleCacheSize() const;
StyleSnapshot Window::ResolveStyle(const UIElement*, std::wstring_view part,
    StyleState, const StyleSnapshot& fluentDefaults, int item = -1,
    int subItem = -1, std::wstring_view controlType = {});
std::shared_ptr<const ControlTemplate> Window::ResolveTemplate(
    const UIElement*, std::wstring_view region, StyleState,
    std::shared_ptr<const ControlTemplate> fluentDefault = nullptr,
    int item = -1, int subItem = -1,
    std::wstring_view controlType = {});
void StyleManager::SetAppProvider(std::shared_ptr<const StyleProvider>);
void StyleManager::ClearAppProvider();   void StyleManager::Invalidate();
void UIElement::AddStyleClass(const std::wstring&);
void UIElement::SetStyleValue(uint64_t, StyleValue);
void UIElement::SetStyleValueForPart(const std::wstring&, uint64_t, StyleValue);
void UIElement::ResetStyle();
StyleValueOrigin StyleSnapshot::GetOrigin(uint64_t key) const;
StyleValueOrigin UIElement::GetStyleValueOrigin(uint64_t key) const;
void UIElement::SetHitShape(HitShape::Test);
void UIElement::SetHitTestVisible(bool);
```

- **级联顺序**：控件原有 Fluent 默认值 → 应用 Provider → 窗口 Provider → 元素值（`SetStyleValue`）→ 元素 part 值（`SetStyleValueForPart`）。后写入者覆盖前写入者；这保证默认 Fluent 始终可原样返回。
- StyleProvider 通用缓存键包含动画进度、背景类型与 DPI；连续动画进度不缓存，静止态进入逐项 LRU（默认 512，可设 0 禁用或调整容量）。
- **规则顺序**：`AddResourceRule` 先于状态规则；同一层中 `controlType`、`part`、class 越多越具体，状态位越多越具体，相同具体度按添加顺序后者覆盖前者。
- `StyleTokens` 提供颜色、填充、字体、边框、圆角、透明度、行/表头/指示器/滚动条等 token。`StyleFill::None()` 可用于让控件透出窗口的 Acrylic/Mica 背景。
- 控件类型和 part 是语义名，例如 `Button/root`、`TextBox/root`、`ListView/row`、`ComboBox/dropdown.item`、`Menu/item`、`Tooltip/root`。Provider 不知道控件内部指针或布局，只接收 `StyleQuery`。
- `ControlTemplate` / `TemplateNode` 负责可替换的 part 结构、间距和指示器尺寸；未提供模板时沿用控件 Fluent 模板。
- 没有 Provider 时窗口走默认 Fluent 快路径，不构造规则查询；自定义 Provider 的视觉效果只改变绘制值，不应修改动画、命中、滚动或裁剪逻辑。
###block_red_start
**易错**

- 不要用 Provider 覆盖圆角的几何边界；圆角填充会向控件矩形内部收，禁止扩大到父容器或下拉框外面。
- 动画禁止“先变暗再变亮”。状态过渡应从当前视觉值直接混合到目标值；按钮、下拉项、标题栏按钮也应遵守。
###block_red_end

- `ResolveResources/ResolveState` 可返回径向渐变、位图或自定义 Brush；`PaintOverride` 在 `Background / Content / Overlay` 三个阶段接管任意 Direct2D 绘制。`Background` 返回 `true` 时完全接管背景，默认控件绘制不会重复。
- 模板的 `measure / arrange / paint` 回调进入实际布局/绘制路径；`StyleSnapshot` 与元素分别记录 `Default / Provider / Element / Part` 来源。解析缓存按 Provider revision、元素稳定身份与样式 revision、class、part、state、item 和默认值指纹失效。
- `DrawSurface` 是独立于 Provider 的纯 C++ 图层表面：矩形、圆角矩形、椭圆、线、折线、多边形、路径、文本、图片和自定义回调共用 state 过渡与命中模型；它不是 JSON 或声明式节点。
- **`版本`**：`v2.0.0` 引入三层 Provider；`v2.1.0` 增加径向/位图/自定义 Brush、三阶段 `PaintOverride`、模板回调、来源追踪与缓存。控件内部 Acrylic 合成可通过 `StyleFill::Bitmap/Custom` 接管，Provider 不修改控件裁剪边界。

###chapter: Flyout / RichToolTip


###block_green_start
**推荐**

- 普通浮层用 `SetContent` + Trigger/Placement；需要常驻就 Pin，RichToolTip 用结构体配置。
###block_green_end

###block_orange_start
**警告**

- Flyout 的窗口和宿主元素可能在不同消息循环中被销毁；调用方用 shared_ptr/weak 管理生命周期。
###block_orange_end

###block_red_start
**错误**

- 不要在按钮回调里假设旧 Flyout 消息栈已经结束；Windows 消息处理场景必须由 Window 消息保活收尾。
###block_red_end

- `Flyout` 是从社区普通窗口路径移植的小型应用浮层，支持 `Hover / Click / RightClick / Manual`、自动翻转、嵌套、拖动、Pin、外部点击、Esc 逐层关闭和焦点恢复。
- `FlyoutFrame` 以 `ThemeRole::Backdrop` 绘制完整不透明表面；`SetBackgroundColor` 可显式覆盖。`RichToolTip` 本身就是被动、点击透明的 Flyout，默认 450 ms 打开、6 s 持续。
- `HoverTick` 是窗口级 16 ms 生命周期节拍；无激活弹出层通过 `WM_WINDOWPOSCHANGED` 补同步定时器，不能依赖 `WM_SHOWWINDOW` 必然送达。

```cpp
enum class FlyoutTrigger { Hover, Click, RightClick, Manual };
enum class FlyoutPlacement { Bottom, Top, Left, Right };
enum class FlyoutAlignment { Start, Center, End };
struct RichToolTip {
    std::wstring title, description, shortcut;
    std::shared_ptr<Image> image;
    float maxWidth = 320.0f, imageSize = 32.0f;
    int openDelay = 450, closeDelay = 120, duration = 6000, fadeDuration = 100;
    FlyoutPlacement placement = FlyoutPlacement::Top;
};
class Flyout {
public:
    void SetContent(std::shared_ptr<UIElement>);
    std::shared_ptr<UIElement> GetContent() const;
    void SetTrigger(FlyoutTrigger);
    void SetOpenOnClick(bool);
    void SetPlacement(FlyoutPlacement);
    void SetAlignment(FlyoutAlignment);
    void SetOpenDelay(int); void SetCloseDelay(int);
    void SetMinSize(float, float); void SetMaxSize(float, float);
    void SetPadding(float, float, float, float);
    void SetCornerRadius(float);
    void SetPinnable(bool); void SetDraggable(bool); void SetSnapDistance(int);
    void SetArrowVisible(bool); void SetShadow(bool);
    void SetBackgroundColor(Color); void SetOpacity(float);
    bool Show(); bool ShowInteractive(); void Hide(); bool IsOpen() const;
    void SetPinned(bool); bool IsPinned() const; HWND GetHwnd() const;
    ZSignal<> Opened, Closed; ZSignal<bool> PinnedChanged;
};
void UIElement::SetFlyout(std::shared_ptr<Flyout>);
void UIElement::SetRichToolTip(const RichToolTip&);
void UIElement::ClearRichToolTip();
```

###chapter: 输入命中与输入层


###block_green_start
**推荐**

- 非矩形区域用 HitShape；自定义绘制表面用 InputLayers 把 Hover/Press/Wheel/触摸走统一栈。
###block_green_end

###block_orange_start
**警告**

- Modal 层在区域外仍返回 blocked；透明背景不等于可以通过下层。
###block_orange_end

###block_red_start
**错误**

- 不可见、禁用或被裁剪掉的部分不能继续命中；绘制形状与命中形状必须是同一份几何。
###block_red_end

- `HitShape` 使用元素局部 DIP：支持圆角矩形、椭圆、多边形、`ID2D1Geometry` 与透明位图 alpha 蒙版。`SetHitShape({})` 恢复普通矩形命中；`SetHitTestVisible(false)` 让元素完全退出命中。
- `InputLayers` 是自绘表面的 UI 线程输入栈，可叠放 `Modal / NonModal / PassThrough / Shared / Observe / Custom` 层，并分别路由 Hover、Press、Wheel、Drag、Capture、Focus、Keyboard 与 Touch。
- `DrawSurface::SetInputLayers` 把输入栈真正接入图层 Hover / Down / Up / Cancel 流程：坐标转换为画布局部 DIP，`Region::id` 与图层 id 对应。`Modal` 层在区域外仍返回 `blocked`，因此不会选中下层图层；`InputRouted` 暴露按下时的路由结果。

```cpp
struct HitShape {
    using Test = std::function<bool(float x, float y, float w, float h)>;
    static Test Rounded(float radius);
    static Test Ellipse(bool circle = false);
    static Test Polygon(std::vector<D2D1_POINT_2F>);
    static Test Geometry(ComPtr<ID2D1Geometry>);
    static Test AlphaMask(UINT width, UINT height, std::vector<BYTE> alpha, BYTE threshold = 1);
};
void UIElement::SetHitShape(HitShape::Test);
void UIElement::SetHitTestVisible(bool);
class InputLayers {
public:
    enum class Policy { Auto, Modal, NonModal, PassThrough, Shared, Observe, Custom };
    enum class Channel { Hover, Press, Wheel, Drag, Capture, Focus, Keyboard, Touch, Count };
    bool Push(Layer); bool Pop(uint64_t layer); bool Replace(uint64_t layer, std::vector<Region>);
    Result Route(Channel, float x, float y) const;
    const Result& Move(float x, float y); void Leave();
    Result Down(float x, float y); Key Up(float x, float y); void Cancel();
    Key Pressed() const; Key Captured() const; Key Focused() const; Key KeyboardTarget() const;
    bool Focus(Key); bool Tab(bool backward = false);
};
void DrawSurface::SetInputLayers(std::shared_ptr<InputLayers>);
ZSignal<InputLayers::Result> DrawSurface::InputRouted;
```

###chapter: DataGrid / ViewDataSource | 同步/异步数据与分页

###block_green_start
**推荐**

- 同步/异步行都通过 ViewDataSource 或显式 provider 注入；列顺序、筛选、编辑历史由数据层组合。
###block_green_end

###block_orange_start
**警告**

- 异步页返回前检查请求 revision/对象生命周期；过期批次不能覆盖新数据。
###block_orange_end

###block_red_start
**错误**

- 这是纯指令式数据源，不绑定 ViewModel，也不解析声明式列定义。
###block_red_end

- 数据层以 `ViewDataSource` 或显式 provider 提供行；DataGrid 提供列顺序、排序筛选、编辑历史、CSV 导入导出与 Flyout 单元格编辑。
- `DataGrid` 继承 `TableView` 的 `SetStretchLastColumn(bool)` / `GetStretchLastColumn()`：默认由最后一个可见显示列吸收剩余视口宽度，固定列宽演示可显式关闭。

```cpp
struct ViewDataSource {
    int rows = 0, columns = 1;
    std::function<std::wstring(int,int)> read;
    std::function<void(int,int,const std::wstring&)> write;
    std::function<int(int)> parent;
    std::function<std::wstring(int)> header;
};
class DataGrid : public TableView {
public:
    void SetSource(std::shared_ptr<ViewDataSource>);
    bool SetServerSource(GridFetcher, GridQuery = {});
    bool LoadPage(GridQuery); void CancelPage(); bool Loading() const;
    int TotalRows() const; int GetCellText(int row, int displayColumn) const;
    bool SetColumnFilter(int, std::function<bool(const std::wstring&)>);
    void SortColumn(int, bool ascending = true); void MoveColumn(int from, int to);
    void SetEditor(int sourceColumn, GridEditor, std::vector<std::wstring> choices = {});
    bool EditCell(int row, int column, const std::wstring&);
    bool BeginEdit(int row, int column); bool Undo(); bool Redo();
    std::wstring Export(wchar_t separator = L',', bool selectedOnly = false) const;
    bool Import(const std::wstring&, int row = 0, int col = 0, wchar_t separator = L',');
};
```

###chapter: 常用表单与导航控件 | 日期、颜色、搜索、标签、导航与输入辅助

###block_green_start
**推荐**

- 按控件名选用对应类并只设置业务需要的属性；所有控件都保持纯指令式 setter/信号。
###block_green_end

###block_orange_start
**警告**

- 网格和通道行服从有限父宽；放进表单前先约束父容器，不能靠横向溢出展示全部项。
###block_orange_end

- 日期时间、颜色、快捷键、搜索、标签、分页、评分、骨架、步骤、导航与表单辅助控件均使用显式属性 setter 和状态信号；不引入绑定表达式。
- `SearchBox::SetPlaceholder` / `GetPlaceholder` 转发内部编辑框；复合控件按分配宽度压缩输入区，提交与清除按钮仍保持在自身 bounds 内。
###chapter: InfoBar / Notification | 消息提示与关闭交互

###block_green_start
**推荐**

- 调用 `ShowMessage` 后才显示内容；需要关闭能力就保留 closable，不需要可关掉。
###block_green_end

###block_orange_start
**警告**

- 关闭按钮是即时按下关闭，不再展示单独按下态；悬停只做无背景到提示色加深。
###block_orange_end

- 默认隐藏，调用 `ShowMessage` 后显示内容和可选关闭叉；关闭按钮由控件统一绘制，不再额外叠第二套外部按钮。
###chapter: Breadcrumb | 不依赖文件系统的路径地址栏

###block_green_start
**推荐**

- 用 `SetPathCodec` 把任意路径语言转成段；文件系统只是其中一种 validator/codec。
###block_green_end

###block_orange_start
**警告**

- 点路径段只导航，点右侧空白才进入编辑；首次编辑应显示完整路径而不是单个字符。
###block_orange_end

###block_red_start
**错误**

- 不要把地址栏焊死在文件系统；不存在路径/非法路径的错误态必须由开放校验接口表达。
###block_red_end

- 由前导图标/文字、路径段、分隔符、溢出菜单和右侧空白编辑区组成；通过 codec 与 validator 连接任意路径语言。

```cpp
class Breadcrumb : public GridLayout {
public:
    using PathParser = std::function<std::vector<std::wstring>(const std::wstring&)>;
    using PathFormatter = std::function<std::wstring(const std::vector<std::wstring>&)>;
    ZSignal<int> Navigate;
    ZSignal<std::wstring> PathChanged, EditCommitted, ValidationFailed;
    void SetPath(const std::vector<std::wstring>&);
    void SetPathText(const std::wstring&);
    void SetPathString(const std::wstring&, wchar_t separator = L'\\');
    const std::wstring& GetPath() const; const std::wstring& GetPathText() const;
    void SetPathCodec(PathParser, PathFormatter);
    void SetLeadingIcon(Icon, float size = 14.0f); void SetLeadingText(std::wstring);
    void SetPathValidator(std::function<bool(const std::wstring&)>);
    void SetEditable(bool); bool IsEditable() const; bool IsEditing() const;
    void BeginEdit(); void CommitEdit(); void CancelEdit();
    bool IsError() const; bool ValidatePath(const std::wstring&) const;
    std::shared_ptr<TextBox> GetEditor() const;
    void NavigateTo(int index);
};
```

###chapter: PathPicker | 路径输入、Shell 选择器与拖放浮层

###block_green_start
**推荐**

- 文件/目录策略通过 Mode、FileDialogOptions、文件过滤与多选控制；某些业务允许空路径时调用 `SetAllowEmpty(true)`。
###block_green_end

###block_orange_start
**警告**

- 校验细分 Empty/InvalidCharacters/NotFound/TypeMismatch/IoError，并显示具体文案；输入防抖 300ms，程序化/Shell 立即校验。
###block_orange_end

###block_red_start
**错误**

- Shell owner 必须是主窗口；打开前隐藏置顶 Flyout，返回后恢复。禁止用假文件选择器替代真实 Shell。
###block_red_end

- 由标题、路径输入框、Shell 选择按钮、错误文案与可选取消/应用组成；支持文件拖入和独立常驻 Flyout。

```cpp
class PathPicker : public Card {
public:
    enum class Mode { OpenFile, SaveFile, Folder };
    enum class ValidationError { None, Empty, InvalidCharacters, NotFound, TypeMismatch, IoError };
    ZSignal<std::wstring> PathChanged, PathApplied; ZSignal<> Cancelled;
    void SetTitle(const std::wstring&); std::wstring GetTitle() const;
    void SetActionsVisible(bool); bool AreActionsVisible() const;
    void SetFilesystemValidation(bool); void SetAllowEmpty(bool); bool AllowsEmpty() const;
    bool IsValid() const;
    ValidationError ValidatePath(const std::wstring&) const;
    std::wstring DescribeValidationError(ValidationError) const;
    ValidationError GetValidationError() const; std::wstring GetValidationMessage() const;
    void SetDropFlyoutPinned(bool);
    void SetMode(Mode); Mode GetMode() const;
    void ShowDropFlyout(); void HideDropFlyout();
    bool IsDropFlyoutOpen() const; std::shared_ptr<Flyout> GetDropFlyout() const;
    bool SetPath(const std::wstring&); const std::wstring& GetPath() const;
    void SetOptions(FileDialogOptions); const FileDialogOptions& GetOptions() const;
    void SetPicker(std::function<std::optional<std::wstring>(HWND, const FileDialogOptions&)>);
    bool Browse(); std::shared_ptr<TextBox> GetEditor() const;
    std::shared_ptr<Button> GetBrowseButton() const;
};
```

###chapter: DatePicker | 三层日期选择、精度与范围

###block_green_start
**推荐**

- 先设 SelectionPrecision 与日期上下限；普通用例只读日期/连接 DateChanged。
###block_green_end

###block_orange_start
**警告**

- 年/月/日三层和年份输入页会裁剪并做独立转场；退场层禁用命中，不能让旧页挡新页。
###block_orange_end

###block_red_start
**错误**

- 不要只检查当前显示文字；边界月份/年份必须同样从可选项和提交路径中拒绝。
###block_red_end

- 默认按钮打开日/月/年三层选择器；点击标题逐层切换，左右按钮翻页，年份页可进入数字输入。
- 通过 `SelectionPrecision` 控制年/月/日提交粒度，通过 `SetDateLimits` 同时约束年、月、日和翻页边界。

```cpp
class DatePicker : public RowBox {
public:
    enum class ViewMode { Days, Months, Years };
    enum class SelectionPrecision { Year, Month, Day };
    void SetDate(int year, int month, int day, bool notify = true);
    SYSTEMTIME GetDate() const;
    void SetSelectionPrecision(SelectionPrecision); SelectionPrecision GetSelectionPrecision() const;
    bool SetDateLimits(int minY, int minM, int minD, int maxY, int maxM, int maxD);
    bool SetMinDate(int year, int month = 1, int day = 1);
    bool SetMaxDate(int year, int month = 12, int day = 31);
    void ClearDateLimits(); bool HasDateLimits() const;
    SYSTEMTIME GetMinDate() const; SYSTEMTIME GetMaxDate() const;
    ViewMode GetViewMode() const; std::wstring GetHeaderText() const;
    void SetViewAnimationDuration(float seconds); float GetViewAnimationDuration() const;
    bool IsViewAnimating() const;
    void ShowMonthView(); void ShowYearView();
    bool ShowPopup(); void HidePopup(); bool IsPopupOpen() const;
    std::shared_ptr<Flyout> GetPopup() const;
};
```

###chapter: TimePicker | 带预览与粒度的时分秒选择

###block_green_start
**推荐**

- 选择 Hour/Minute/Second 精度并设置上下限；无效字段由控件进入错误态并禁用应用。
###block_green_end

###block_orange_start
**警告**

- 错误态下预览明确显示无效时间；修正输入后立即恢复，不保留旧合法值伪装成功。
###block_orange_end

- 默认按钮打开带大号预览和时分秒编辑器的 Flyout；底部“现在 / 取消 / 应用”等宽排列。

```cpp
class TimePicker : public RowBox {
public:
    enum class SelectionPrecision { Hour, Minute, Second };
    void SetTime(int hour, int minute, int second = 0, bool notify = true);
    SYSTEMTIME GetTime() const;
    void SetSelectionPrecision(SelectionPrecision); SelectionPrecision GetSelectionPrecision() const;
    bool SetTimeLimits(int minH, int minM, int minS, int maxH, int maxM, int maxS);
    bool SetMinTime(int hour, int minute = 0, int second = 0);
    bool SetMaxTime(int hour, int minute = 59, int second = 59);
    void ClearTimeLimits(); bool HasTimeLimits() const;
    SYSTEMTIME GetMinTime() const; SYSTEMTIME GetMaxTime() const;
    bool IsDraftValid() const;
    bool ShowPopup(); void HidePopup(); bool IsPopupOpen() const;
    std::wstring GetPreviewText() const;
    std::shared_ptr<Flyout> GetPopup() const;
};
```

###chapter: ColorPicker / TagInput | 颜色与标签输入

###block_green_start
**推荐**

- 颜色选择用 ColorPicker 的色卡/HEX/通道行，标签编辑用 TagInput 的网格；值变化走显式信号。
###block_green_end

###block_orange_start
**警告**

- 两者都必须在有限父宽内测量，不能把表单/滚动区撑出 X 轴。
###block_orange_end

- `ColorPicker` 与 `TagInput` 的网格、HEX 和通道行服从有限父宽，不撑开表单滚动区。
###chapter: TextEdit / CodeEditor | 多行文本与代码编辑的滚动、分色行为

###block_green_start
**推荐**

- 多行编辑与代码展示优先复用 TextEdit/CodeEditor；滚动边界交给外层 ScrollViewer。
###block_green_end

###block_orange_start
**警告**

- CodeEditor 当前行与选区要明显区分，代码语法色刷新时要跟随主题，不能把整块涂成同一种蓝色。
###block_orange_end

- `TextEdit` 到滚动边界后把滚轮交给外层；`CodeEditor` 区分关键字、字符串、数字、注释以及当前行与选区。
###chapter: 专业数据与文档控件 | LogViewer、Hex、JSON、Markdown、Dock 等

###block_green_start
**推荐**

- 从 `ZufyUIProfessional.h` 按需选 LogViewer、CodeEditor、Hex/JsonViewer、Markdown、ImageViewer、Dock、Ribbon 或 Diagram。
###block_green_end

###block_red_start
**错误**

- PropertyGrid、VirtualTreeGrid、Timeline、DiffViewer、CommandPalette、CommandBar 已移出官方 API；FileExplorer 只作为独立扩展规划。
###block_red_end

- `ZufyUIProfessional.h` 提供日志、代码、终端、十六进制、JSON、Markdown、图像、停靠、Ribbon、节点图和 WebView2 宿主适配；私有组合控件不进入主库。
###chapter: MarkdownView / DiagramCanvas | 轻量标记解析与节点图

###block_green_start
**推荐**

- MarkdownView 用标准 setter 更新文本；节点图通过 padding/alignment API 调文字而不改绘制内部。
###block_green_end

###block_orange_start
**警告**

- 行内代码目前是语义分色；真实嵌入只读控件仍是延后项，不要宣称支持复制框。
###block_orange_end

- `MarkdownView` 解析常见行内/块级语法与围栏代码；`DiagramCanvas` 开放节点文字边距和对齐 API。

```cpp
class DiagramCanvas : public UIElement {
public:
    void SetNodeTextPadding(float padding); float GetNodeTextPadding() const;
    void SetNodeTextAlignment(Label::HAlign); Label::HAlign GetNodeTextAlignment() const;
    int AddNode(std::wstring title, float x, float y);
    bool Link(int from, int to); bool Selected(int index) const;
};
```

###chapter: DrawSurface | 纯 C++ 多图层绘制与状态过渡

###block_green_start
**推荐**

- 图层只用 C++ 结构和 Add* 方法创建；颜色/几何状态用 VisualState，交互接 InputLayers。
###block_green_end

###block_orange_start
**警告**

- 命中与绘制必须共用同一形状、局部 DIP 和状态进度。
###block_orange_end

- 图层由 C++ `Add*` API 创建，每个图层维护 `VisualState`，绘制和命中共享同一几何。

```cpp
class DrawSurface : public UIElement {
public:
    uint64_t AddRectangle(const Rect&, StyleFill);
    uint64_t AddRoundedRectangle(const Rect&, float radius, StyleFill);
    uint64_t AddEllipse(const Rect&, StyleFill);
    uint64_t AddLine(D2D1_POINT_2F, D2D1_POINT_2F, Color, float width = 1.0f);
    uint64_t AddPolyline(std::vector<PointF>, Color, float width = 1.0f);
    uint64_t AddPolygon(const Rect&, std::vector<PointF>, StyleFill);
    uint64_t AddPath(const Rect&, std::function<ComPtr<ID2D1PathGeometry>(ID2D1RenderTarget*)>, StyleFill);
    uint64_t AddText(const Rect&, std::wstring, FontSpec, Color);
    uint64_t AddImage(const Rect&, std::shared_ptr<Image>);
    uint64_t AddCustom(const Rect&, std::function<void(ID2D1RenderTarget*, const Rect&)>);
    bool SetLayerFill(uint64_t, VisualState, StyleFill);
    bool SetLayerStroke(uint64_t, Color, float width = 1.0f);
    bool SetLayerHitShape(uint64_t, HitShape::Test);
    std::optional<VisualState> GetLayerVisualState(uint64_t id) const;
    void SetVisualState(VisualState, float durationSeconds = 0.14f);
    ZSignal<uint64_t> LayerClicked; ZSignal<VisualState> VisualStateChanged;
};
ComPtr<ID2D1PathGeometry> VectorGeometry(ID2D1RenderTarget*, std::span<const BYTE>, D2D1_RECT_F);
ComPtr<ID2D1PathGeometry> SvgPathGeometry(ID2D1RenderTarget*, const std::wstring&, D2D1_RECT_F, D2D1_RECT_F);
ComPtr<ID2D1PathGeometry> CombineVectorGeometry(ID2D1RenderTarget*, ID2D1Geometry*, ID2D1Geometry*, D2D1_COMBINE_MODE);
float VectorGeometryLength(ID2D1Geometry*);
```

###chapter: VectorGeometry | 归一化 SVG 路径与几何运算

###block_green_start
**推荐**

- 把 VectorGeometry 当作可缩放矢量图片资源：解析 SVG path data、归一化坐标，再查询几何/长度。
###block_green_end

###block_orange_start
**警告**

- 它不承载界面结构或控件逻辑；不要把路径数据当成声明式 UI 描述。
###block_orange_end

- `ZufyUIVector.h` 提供 SVG path data 解析、归一化路径、几何组合和长度查询，是图片资源而非 UI 树。

###chapter: DSL | 链式构造（ZufyUIDsl.h，v1.19.4；v1.20.0 扩充）

> 这一章先给可直接照抄的写法，再给 API 摘要。`ZufyUIDsl.h` 是可选层，不改变底层控件树；遇到不确定的名字时，以本头文件和本章为准，不要凭 Qt 习惯猜。

###chapter: 最小可运行示例

```cpp
#include "ZufyUI.h"
#include "ZufyUIWidgets.h"
#include "ZufyUIDsl.h"

using namespace ZufyUI;
using namespace ZufyUI::dsl;

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    auto nameBox = ZTxt().placeholder(L"在这里输入...");
    auto greeting = ZLbl(L"你好，等待输入...");
    auto greetBtn = ZBtn(L"打招呼");

    auto root = ZCol(
        ZRow(ZLbl(L"你的名字："), nameBox).spacing(12),
        greeting.vWeight(1),
        ZRow(greetBtn).spacing(12)
    ).spacing(10).margin(Thickness(20));

    greetBtn.on<&Button::Clicked>([nameBox, greeting] {
        auto name = nameBox->GetText();
        greeting->SetText(name.empty() ? L"你好，陌生人。" : L"你好，" + name + L"！");
    });

    return ZApp().title(L"ZufyUI DSL 示例").size(760, 520).root(root).run();
}
```

- `ZTxt()` / `ZLbl()` / `ZBtn()` 返回**已经创建好的控件句柄**；`nameBox` 不是空壳。
- 不需要先写 `Ref<TextBox>()` 再“等它变成控件”。
- `ZApp().run()` 内部已经 `Create → 应用配置 → Show → Run`，不要额外 `win->Show()`。
- 如果项目启用了预编译头，文件第一行需要 `#include "pch.h"`；这是工程配置，不属于 ZufyUI API。

###block_green_start
**推荐写法**

能内联就内联：`ZRow(ZLbl(L"名字"), ZTxt().placeholder(L"..."))`。只有后面还要读取/修改某个控件时，才用 `auto nameBox = ZTxt()` 保存句柄；不要用空 `Ref<T>()` 占位。
###block_green_end

###chapter: 变量、句柄与 `Ref<T>`

- `auto nameBox = ZTxt();` 返回 `Ref<TextBox>`，内部持有真实的 `std::shared_ptr<TextBox>`；`auto` 把类型藏起来，正常使用不需要写出 `Ref`。
- `Ref<T>()` 是**空句柄**，不是工厂：它不会创建控件，`ZRow` / `ZCol` 会忽略它，直接 `->` 访问会得到空指针。普通界面不需要用它。
- 只有“类成员先声明、之后再赋值”或“明确需要可空引用”才用默认空 `Ref`；即使是这种场景，也建议优先用 `std::shared_ptr<T>` + 成员初始化。
- 不想用 `Ref` 的链式糖时，DSL 容器也直接接受 `shared_ptr`，事件改回核心 `Connect` 即可：

```cpp
auto nameBox = std::make_shared<TextBox>();
nameBox->SetPlaceholder(L"在这里输入...");

auto root = ZCol(
    ZRow(ZLbl(L"你的名字："), nameBox).spacing(12)
);

nameBox->Connect(nameBox->TextChanged, [](const std::wstring&) {});
```

- 类成员示例（不推荐把空 Ref 当普通构造）：

```cpp
dsl::Ref<Label> status_;          // 空句柄，等待赋值
status_ = dsl::ZLbl(L"就绪");     // 赋值后才指向真实控件
```

###chapter: 事件绑定

- DSL 推荐语法是信号成员指针：`.on<&Button::Clicked>(...)`、`.on<&ToggleSwitch::Toggled>(...)`。
- 也可以直接用核心信号槽：`btn->Connect(btn->Clicked, ...)`。
- 不存在 `Button::OnClicked`，也不存在链式 `.On(...)`。`Button::Clicked` 只在 `.on<&Button::Clicked>` 这种成员指针位置合法。

###chapter: `WindowApp` 的两种写法

直接链到 `.run()`：

```cpp
return ZApp()
    .title(L"ZufyUI DSL 示例")
    .size(760, 520)
    .root(ZCol(ZLbl(L"你好")))
    .run();
```

需要保存 builder 时，先构造再分步调用：

```cpp
WindowApp app = ZApp();
app.title(L"ZufyUI DSL 示例");
app.size(760, 520);
app.root(ZCol(ZLbl(L"你好")));
return app.run();
```

不要写 `auto app = ZApp().title(...)`：链式方法返回 `WindowApp&`，而 `WindowApp` 拷贝构造被删除，所以这条会编译失败。`WindowApp` 可移动但不可拷贝；直接链到 `.run()`，或先 `WindowApp app = ZApp();` 是正确写法。

###chapter: 常见错误对照

| 容易写成 | 正确写法 | 原因 |
|---|---|---|
| `ZufyUI::Dsl` | `ZufyUI::dsl` | 命名空间是小写 `dsl` |
| `Col(...)` / `Row(...)` | `ZCol(...)` / `ZRow(...)` | 短工厂统一 `Z` 前缀 |
| `Ref<TextBox>()` | `ZTxt()` | 默认 Ref 是空句柄，不是工厂 |
| `SetPlaceholderText(...)` | `SetPlaceholder(...)` / `.placeholder(...)` | 实际 API 名不同 |
| `ToggleSwitch(L"开关")` | `ZToggle(true)` + 旁边 `ZLbl` | `ZToggle` 只接收 bool，不带标签 |
| `Button::OnClicked` / `.On(...)` | `.on<&Button::Clicked>(...)` 或 `Connect` | ZufyUI 使用信号槽 |
| `auto app = ZApp().title(...)` | 直接链 `.run()`，或 `WindowApp app = ZApp()` | 链式返回左值引用，拷贝被删除 |
| `ZApp().root(Col(...))` | `ZApp().root(ZCol(...))` | root 需要 `Ref<Layout>`，短工厂是 `ZCol` |

> 同时 `using namespace ZufyUI;` 和 `using namespace ZufyUI::dsl;` 是允许的：短工厂都有 `Z` 前缀，不会和类名冲突。

###chapter: API 摘要

```cpp
// 头文件：ZufyUIDsl.h（可选，零侵入；不改任何现有控件）
namespace ZufyUI::dsl {
template<class T> class Ref {                      // 包装 shared_ptr<T>
    T* operator->() const;   std::shared_ptr<T> shared() const;
    operator std::shared_ptr<T>() const;           // 兼容 AddChild/SetContent
    template<class C, class R, class...A0, class...A>
    Ref& with(R(C::*fn)(A0...), A&&... a);         // 通用 setter 转发（含继承来的 setter）
    template<class F> Ref& apply(F&& f);           // 逃生口：多步/条件逻辑用 lambda
    template<class Sig, class F> Ref& on(Sig& sig, F&& f);
    template<auto SigMem, class F> Ref& on(F&& f);
    template<class...C> Ref& add(C&&... c);        // 容器加子（按容器真实接口分派）
    Ref& cell(int row, int col, child, int rowSpan=1, int colSpan=1);   // GridLayout 专用
    Ref& width(float); Ref& height(float); Ref& size(float,float); Ref& margin(Thickness);
    Ref& minWidth(float); Ref& minHeight(float); Ref& maxWidth(float); Ref& maxHeight(float);
    Ref& minSize(float,float); Ref& maxSize(float,float);
    Ref& weight(float h,float v); Ref& hWeight(float); Ref& vWeight(float);
    Ref& fill(bool w=true,bool h=true); Ref& visible(bool=true); Ref& enabled(bool=true);
    Ref& tooltip(const std::wstring&); Ref& cache(bool=true); Ref& bleed(float);
    Ref& clipRect(const Rect&); Ref& noClip(); Ref& cursor(HCURSOR);
    Ref& dropTarget(bool=true); Ref& contextMenuEnabled(bool=true); Ref& accessible(const std::wstring&);
    // SFINAE 门控糖：仅当该控件有对应方法时才存在
    Ref& spacing(float); Ref& spacing(float,float); Ref& padding(const Thickness&);
    Ref& background(Color); Ref& textColor(Color); Ref& align(Alignment, Alignment);
    Ref& text(const std::wstring&); Ref& checked(bool=true); Ref& value(float);
    Ref& placeholder(const std::wstring&); Ref& image(std::shared_ptr<Image>); Ref& imageFit(bool=true);
    Ref& items({...}); Ref& rows(int); Ref& cols(int); Ref& header(int, const std::wstring&);
    Ref& cell(int row, int col, const std::wstring&);   // TableView 单元格
    Ref& root(const std::wstring&); Ref& separator(); Ref& submenu(const std::wstring&, Menu);
};
template<class T, class...A> Ref<T> ZMake(A&&... a);          // 通用工厂
template<class T> Ref<T> ZWrap(std::shared_ptr<T> p);         // 把已有 shared_ptr 接进链
Ref<ColumnBox> ZCol(children...);   Ref<RowBox> ZRow(...);
Ref<GridLayout> ZGrid(children...);                          // 也接受 ZCell(row,col,child)
CellSpec ZCell(int row, int col, child, int rowSpan=1, int colSpan=1);
using Align = GridLayout::Alignment;                        // 供 Ref::align 使用
// 短工厂统一 Z 前缀：ZLbl ZBtn ZTxt ZEdit ZCombo ZCheck ZRadio ZToggle
//   ZSlider ZNum ZProgress ZRing ZScroll ZSplit ZTabs ZList ZTable ZTree
//   ZBar ZLine ZPie ZCard ZExpander ZPages ZPage ZMenu ZSettings
//   ZMenuBar ZStatusBar ZRadioGroup ZScrollBar ZGlyph
// 因此与类同名也不会冲突；不需要额外别名。
class WindowApp {                                  // dsl::ZApp()
    WindowApp& size(int,int);   WindowApp& title(const std::wstring&);
    WindowApp& resizable(bool=true);
    WindowApp& backdrop(Backdrop, DWORD tint=0);   WindowApp& hidden(bool=true);
    WindowApp& minSize(int,int);   WindowApp& position(int,int);   WindowApp& frameRateLimit(int);
    WindowApp& theme(const Theme&);   WindowApp& useAppTheme(bool=true);
    WindowApp& dropTarget(bool=true);   WindowApp& titleBarVisible(bool=true);
    WindowApp& showTitleText(bool=true);   WindowApp& menuBarInTitleBar(bool=true);
    WindowApp& icon(HICON, HICON);
    WindowApp& root(Ref<Layout>);   WindowApp& titleBar(Ref<T>);   WindowApp& menuBar(Ref<T>);
    WindowApp& statusBar(Ref<T>);
    template<auto SigMem, class F> WindowApp& on(F&& f);      // 如 on<&Window::Closed>
    Window& window();   int run();                 // run(): Create → 应用配置 → Show() → Run()
};
WindowApp ZApp();
}
```
- 用法：`using namespace ZufyUI::dsl;` 后 `ZRow(ZBtn(L"OK").size(100,36).on<&Button::Clicked>([]{...}), ...)`。所有短工厂统一 `Z` 前缀，因此与 `using namespace ZufyUI;` 同时用时也不会和类名冲突。
- **容器 `add()` 按真实接口分派**：`ColumnBox`/`RowBox`/`Label` → `AddChild`；`PageHost` → `AddPage`（非 `Page` 实参会被跳过）；`GridLayout` 需要坐标，用 `.cell(row,col,child[,rowSpan,colSpan])` 或 `dsl::ZCell(...)`。空元素（`nullptr` / 空 `Ref`）一律被忽略，不会解引用空指针。
- **ZGrid 坐标**：`ZGrid(ZCell(1,2,ZLbl(L"x")), ZCell(0,0,btn,1,2))` 显式定位；也仍接受**裸子元素**（沿用旧行为，按出现顺序排 `(i,0)`，现有代码不受影响）。
- **窗口构建器**：`dsl::ZApp()` → `WindowApp`（链式 `size/title/resizable/corner/backdrop/minSize/position/frameRateLimit/theme/useAppTheme/dropTarget/icon/titleBarVisible/showTitleText/menuBarInTitleBar/fullscreen/displayAffinity/root/titleBar/menuBar/statusBar/hidden`；信号用 `on<&Window::Closed>(...)`）。`root()` 接受**任意 `Layout` 子类**（`ZCol`/`ZRow`/`ZGrid` 都行），`titleBar/menuBar/statusBar` 可直接收 `Ref<T>`。
- **控件专属糖**（**SFINAE 门控**：仅当控件有该方法时才存在）：`text/checked/value/placeholder/padding(float 与 Thickness)/category/series/slice/item/menu/separator/submenu/items/rows/cols/header/cell/root(s)/background/textColor/spacing(f 与 h,v)/align/image/imageFit`；短工厂另有 `ZPage()`/`ZMenu()`/`ZSettings()`/`ZRadioGroup()`/`ZScrollBar()`/`ZGlyph()`。

###block_red_start
**易错**

- `with(&T::Setter, args...)` 传**成员函数指针**；setter 重载需 `static_cast<...>(&T::SetX)` 消歧。**带默认参数的函数不能直接用于 `with`**（成员指针含全部形参 → “参数太少”）；这类函数自 **v1.22.0** 起已拆成**无默认参数的重载**（如 `TreeView::SetCheckable(bool)` / `SetCheckableShallow(bool)`，`ListView::AddItem(text)` / `AddItemWidget(shared_ptr<Label>)`，`RadioGroup::AddItem` / `AddItemSelected`，`Menu::AddCheckItem` / `AddCheckItemCb` / `AddCheckItemRadio`）。
- 不宜用 `with` 表达的（多步、条件、需要迭代）用 `apply(lambda)`，避免链断掉。普通类型转换告警也顺手消掉：`.with(&TextBox::SetWidth, 220)` 传 `int` 会报 `C4244`，直接用 `.width(220.0f)`。
- `Window::Create` **不显示窗口**（何时显示由应用决定），所以 `WindowApp::run()` 内部会补 `Show()`；要隐藏启动就调 `.hidden()`。`WindowApp` 可移动、不可拷贝。`Window::Run()` 返回 `void`；`Window` 无公开 `SetContent`，根内容走 `root(...)`。
- `Image` 不是 `UIElement`（是资源对象），所以没有 `Ref<Image>` 工厂 —— 用 `Label` 上的 `.image(Image::FromFile(...)).imageFit(true)`。
- `Ref<T>()` 是空句柄，不是工厂；它不会自动变成控件，容器会忽略。普通 UI 用 `ZTxt()` / `ZLbl()` / `ZBtn()` / `ZMake<T>()`。
- 事件绑定用 `.on<&Button::Clicked>(...)` 或核心 `Connect`；不存在 `OnClicked` / `OnToggled` / `.On(...)`。
- `auto app = ZApp().title(...)` 会因拷贝构造被删除而失败；直接链到 `.run()`，或先 `WindowApp app = ZApp();` 再分步调用。
- 命名空间是小写 `ZufyUI::dsl`，短工厂是 `ZCol` / `ZRow` / `ZLbl` / `ZBtn` / `ZTxt`；不是 `ZufyUI::Dsl` / `Col` / `Row`。
###block_red_end

###chapter: 无障碍（UIA）


###block_green_start
**推荐**

- 每个可交互控件设可访问名和稳定 automation id；动作前框架会复查可见、启用与生命周期。
###block_green_end

###block_orange_start
**警告**

- Window 只能在 STA UI 线程创建；`ProviderOptions_UseComThreading` 使外部 STA/MTA 客户端调用经 COM 封送回该 STA。嵌套消息循环重入仍发生在同一 UI 线程，不得把 provider 改成依赖任意 RPC 线程直接访问 UIElement。
###block_orange_end

- UI Automation 提供程序实现在核心 `core/WindowAccessibility.inl`；元素侧 API 见「元素基类」。
- 窗口侧：`SetAccessibilityEnabled(bool)`（默认开）、`FocusElement`、`GetFocused/Hovered/PressedElement`。

###block_red_start
**易错**

- 库**不存历史、不读写文件**，提供程序只反映当前帧。`WM_GETOBJECT` 仅在开启时处理。
###block_red_end

###chapter: FrameStats 性能快照（v2.3.2）

```cpp
const detail::FrameStats& DebugStats() const;
std::wstring detail::DumpFrameStats(Window*);

struct detail::FrameStats {
    unsigned long long frame;
    double deltaTimeMs, frameIntervalMs, advanceMs;
    double renderMs, cacheMs, composeMs, presentMs, frameMs;
    int elementCount, visibleCount, pendingRepaint, activeAnims;
};
```
- `deltaTimeMs` 是钳制后的动画步长；`frameIntervalMs` 是相邻 `AdvanceFrame` 的未钳制墙钟间隔。
- `advanceMs` 为布局/动画/收集，`cacheMs` 为缓存预通道，`composeMs` 为交换链目标 `BeginDraw → EndDraw`，`presentMs` 包含阻塞等待，`frameMs` 为整次 `RenderFrame` 墙钟。
- 兼容字段 `renderMs = cacheMs + composeMs`，不再包含 Present 等待；所有计数都是当前帧快照，`visibleCount` 不跨帧累计。
- `DumpFrameStats()` 输出 `interval / dt / advance / render / cache / compose / present / frameWall` 与元素计数。

###chapter: 调试 / 自动化通道

###block_green_start
**推荐**

- 需要外部检查时显式 `SetDebugEnabled(true)`；日志走统一 Error/日志信号，不要静默失败。
###block_green_end

###block_orange_start
**警告**

- 调试通道默认关闭且不做文件 IO；不要把它当作生产遥测或安全边界。
###block_orange_end

```cpp
inline void SetDebugEnabled(bool);   inline bool IsDebugEnabled();
```
- 默认**关闭**；开启后目标窗口处理 `WM_COPYDATA`（`dwData` = 命令号，回包 `0x5A554631`）。
- 命令集（1..23）：

| 命令 | 作用 | 命令 | 作用 |
|---|---|---|---|
| 1 | Ping | 12 | ClearHighlight |
| 2 | ListWindows | 13 | GetErrors（统一日志 E/W/I/D，≤500） |
| 3 | GetFrameStats | 14 | ClearErrors |
| 4 | GetElementTree | 15/16/17 | TopN 重绘/布局/缓存（`all`=全部） |
| 5 | ForceRepaint | 18 | TopN 绘制 |
| 6 | SetElementText("id\ttext") | 19 | ResetCounters |
| 7 | InvokeElement | 20 | SetVisible("id\t0/1") |
| 8 | FocusElement | 21 | SetMargin("id\tx\ty") |
| 9 | GetElementInfo | 22 | SetHighlightColor("RRGGBB") |
| 10 | GetElementAt("x,y" 屏幕→AutomationId) | — | — |
| 11 | Highlight(id) | 23 | GetTheme（主题名 + 各 Role 的 AARRGGBB） |

- 统一日志：`detail::Log(level, tag, msg)`、`LogWarning/LogInfo/DebugLog`、`RecordError`（→ E 级并触发 `UIZSignals::Error`）。

###block_red_start
**易错**

- 调试器侧发命令要带超时（`SendMessageTimeout`，不加 `SMTO_BLOCK`），否则目标忙时会卡死调试器。`ZUFYUI_DEBUG` 是**编译期**开关（日志），`SetDebugEnabled` 是**运行期**开关（通道/统计）——两套语义别混。
###block_red_end
