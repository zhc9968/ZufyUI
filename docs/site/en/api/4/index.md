Declarative UI, settings storage, the designer and AI/MCP are optional companion layers. They do not enter `Window / UIElement / Measure / Arrange / Draw` and add no third-party runtime dependency to the core. See `docs/DECLARATIVE.md`, `docs/DESIGNER.md`, `docs/SETTINGS.md` and `src/ai/mcp/README.md` for full usage.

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

- The typed layer consists of `Reactive.h / Node.h / Validation.h / Mount.h / Json.h / Export.h`. `zd::mount` lowers to official controls through public setters, child APIs and signals only; destroying `Session` releases reactive connections while leaving the native controls in the window.
- `zd::Runtime` implements the `zufyui.ui.v1` JSON runtime in the independent header-only companion layer: keyed reuse, bindings, commands/events, Responsive layout, module expansion, resources and watched hot reload. `ComponentRegistry::Default()` contains builtins and third-party registrations; `RegisterComponent<T>()` returns a builder. Keep its `Commit()` result, an RAII `RegistrationToken`, alive for the registration lifetime. Scoped overrides apply only to third-party definitions. Create a named variable such as `zd::Var<float> volume("volume", 0.5f)` and keep the returned session alive for the binding.
- Custom `PropertyAdapter` entries of kind `boolean / number / integer / string` can be used by JSON `bind` (model to control). `Event` / `Bind` route public signals into `EventContext`, `Hydrate` handles composite JSON and `Lifecycle` mount/unmount hooks run only on attach/detach.
- Hot reload applies only changed `window` fields; `Load` and a cross-entry `LoadFile` stop the old `Watch`. Changed asset bytes are reapplied to reused `Label` / `ImageViewer` controls. Pure builtin trees get a detached shadow preflight; commit-phase exceptions rebuild the last good document and restore bindings.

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

- `ZufyUIResources.h` supplies synchronous lookup for JSON and UI images. Use `SetResourceRoot`, `AddSearchPath`, `MountDirectory(L"@theme", dir)` or `SetRelativeToRequester(true)` to control resolution. `PutText/PutBytes` own their data. `MountMemory` needs a shared owner. Keep `ResourceData` alive while using its bytes.
- `SetPolicy` accepts a global, exact or `folder/**` rule. Options are `FileFirst` (default), `EmbeddedFirst`, `FileOnly`, `EmbeddedOnly` and `MountOrder`. `SetFileResolver` runs first, `OnResourceMissing` only on a miss. Return `Pass/File/Bytes/Fail`. Signal external changes with `NotifyResourceChanged`. Use the manager on its owning thread and avoid reentry.
- Use `LoadFile/Watch` for multi-file documents including in-memory ones. With `SetWaitForResources(true)`, a successful Watch may still be waiting for the first valid document. Check `Root()` and `LastError()`. `ResourceDigests()` lists committed sources. `decl::LazyPages` loads a complete document per route synchronously on `Navigate`, retaining the current page on failure. Packaging and file extraction belong to the planned ZufyApp project.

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
// MemorySettingsBackend / FileSettingsBackend implement SettingsBackend; the file backend uses same-directory atomic replace and .bak fallback.
```

- `SettingsStore` is a core-independent deterministic JSON settings layer: typed values, schema migration, atomic primary/backup rotation, corrupt-file quarantine and fallback, plus an optional plain-data layout snapshot. It never manipulates windows, themes or file dialogs directly.
- The official designer project is `src/ZufyUIDesigner/ZufyUIDesigner.vcxproj`; its preview mounts into the host window's `LayoutHost` through `Runtime(window, LayoutHost&)` and creates no nested Window or second DirectComposition surface.
- `src/ai/mcp/` is an optional Python standard-library, read-only-first MCP experiment providing workspace/snapshot access, a debugger inspection bridge and transactional design-document editing. It is not a C++ core dependency and is not compiled through `ZufyUI.h`.