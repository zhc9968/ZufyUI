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